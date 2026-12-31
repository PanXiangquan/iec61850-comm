/* 平台相关的时间和网络初始化。
   Windows、以及麒麟、统信 UOS、openEuler 等 Linux 走不同系统调用，
   上层看到的是同一组函数。不写汇编，x86 与 ARM 都能编。
   报文里的多字节整数在 buf.c 里按大端写出，不依赖 CPU 字节序。 */
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L  /* 启用 POSIX 接口。 */
#endif

#include "comm/model.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN  /* 缩小 windows.h 引入范围。 */
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mstcpip.h>
#include <windows.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <pthread.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#endif

/* 单调毫秒，用来做控制超时和 GOOSE 重传。会回绕，比较时用无符号差值。 */
uint32_t iec_mono_ms(void) {
#ifdef _WIN32
  return (uint32_t)GetTickCount();
#else
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint32_t)(ts.tv_sec * 1000u + (uint32_t)(ts.tv_nsec / 1000000u));
#endif
}

/* IEC 61850 的 UTC 时间：4 字节秒、3 字节小数、1 字节时间品质。小数按 2^-24 秒。
   seconds Unix 秒；usec 微秒；not_sync 非 0 时钟未同步；utc 8 字节 UTC。 */
/* 从 8 字节 UTC 取出 Unix 秒。utc 可空时返回 0。 */
uint32_t iec_time_to_unix(const uint8_t utc[8]) {
  if (!utc) return 0;
  return ((uint32_t)utc[0] << 24) | ((uint32_t)utc[1] << 16) | ((uint32_t)utc[2] << 8) | utc[3];
}

/* 由 Unix 秒和微秒组装 8 字节 UTC。 */
void iec_time_from_unix(uint32_t seconds, uint32_t usec, int not_sync, uint8_t utc[8]) {
  uint32_t frac = (uint32_t)(((uint64_t)usec * 16777216ull) / 1000000ull);
  utc[0] = (uint8_t)(seconds >> 24);
  utc[1] = (uint8_t)(seconds >> 16);
  utc[2] = (uint8_t)(seconds >> 8);
  utc[3] = (uint8_t)seconds;
  utc[4] = (uint8_t)(frac >> 16);
  utc[5] = (uint8_t)(frac >> 8);
  utc[6] = (uint8_t)frac;
  /* 0x20 表示时钟未同步，低 5 位是时间精度等级（缺省 10）。 */
  utc[7] = (uint8_t)((not_sync ? 0x20 : 0) | 0x0A);
}

/* leap_known 闰秒已知；clock_fail 时钟故障；not_sync 未同步；accuracy 0–31。 */
void iec_time_set_quality(uint8_t utc[8], int leap_known, int clock_fail, int not_sync, int accuracy) {
  uint8_t q = 0;
  if (!utc) return;
  if (accuracy < 0) accuracy = 31;
  if (accuracy > 31) accuracy = 31;
  if (leap_known) q |= 0x80u;
  if (clock_fail) q |= 0x40u;
  if (not_sync) q |= 0x20u;
  q |= (uint8_t)(accuracy & 0x1f);
  utc[7] = q;
}

/* 读时间精度（低 5 位）。utc 可空，返回 31。 */
int iec_time_accuracy(const uint8_t utc[8]) {
  return utc ? (int)(utc[7] & 0x1f) : 31;
}

/* 时钟未同步位。 */
int iec_time_not_sync(const uint8_t utc[8]) {
  return utc && (utc[7] & 0x20) ? 1 : 0;
}

/* 取当前 UTC。Windows 用 FILETIME，Linux 用 CLOCK_REALTIME。
   utc 8 字节 UTC。 */
/* 把 Unix 秒编成 MMS GeneralizedTime（YYYYMMDDHHMMSSZ），给 FileAttributes.lastModified。
   sec Unix 秒；dst/cap 文本缓冲。 */
void iec_time_gentime(uint32_t sec, char *dst, size_t cap) {
#ifdef _WIN32
  ULONGLONG unix100;
  FILETIME ft;
  SYSTEMTIME st;
  ULARGE_INTEGER u;
  if (!dst || cap < 16) return;
  unix100 = (ULONGLONG)sec * 10000000ull + 116444736000000000ull;
  u.QuadPart = unix100;
  ft.dwLowDateTime = u.LowPart;
  ft.dwHighDateTime = (DWORD)u.HighPart;
  if (!FileTimeToSystemTime(&ft, &st)) {
    snprintf(dst, cap, "19840101000000Z");
    return;
  }
  snprintf(dst, cap, "%04u%02u%02u%02u%02u%02uZ", (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay,
           (unsigned)st.wHour, (unsigned)st.wMinute, (unsigned)st.wSecond);
#else
  time_t t = (time_t)sec;
  struct tm tm;
  if (!dst || cap < 16) return;
  if (!gmtime_r(&t, &tm)) {
    snprintf(dst, cap, "19840101000000Z");
    return;
  }
  snprintf(dst, cap, "%04d%02d%02d%02d%02d%02dZ", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour,
           tm.tm_min, tm.tm_sec);
#endif
}

/* 把当前 UTC 写入 8 字节缓冲。 */
void iec_time_now(uint8_t utc[8]) {
#ifdef _WIN32
  FILETIME ft;
  ULARGE_INTEGER u;
  uint64_t unix100;
  GetSystemTimeAsFileTime(&ft);
  u.LowPart = ft.dwLowDateTime;
  u.HighPart = ft.dwHighDateTime;
  unix100 = u.QuadPart / 10ull - 11644473600000000ull;
  iec_time_from_unix((uint32_t)(unix100 / 1000000ull), (uint32_t)(unix100 % 1000000ull), 0, utc);
#else
  struct timespec ts;
  clock_gettime(CLOCK_REALTIME, &ts);
  iec_time_from_unix((uint32_t)ts.tv_sec, (uint32_t)(ts.tv_nsec / 1000), 0, utc);
#endif
}

/* Windows 套接字必须先 WSAStartup，而且整个进程只做一次。Linux 直接返回成功。 */
static int wsa_once(void) {
#ifdef _WIN32
  static int ready = 0;
  WSADATA w;
  if (ready) return 0;
  if (WSAStartup(MAKEWORD(2, 2), &w) != 0) return -1;
  ready = 1;
#endif
  return 0;
}

/* 初始化网络库。Windows 调用 WSAStartup，Linux 什么都不做。 */
int iec_port_wsa(void) {
  return wsa_once();
}
#ifndef _WIN32
#include <sys/socket.h>
#include <unistd.h>
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0  /* 发送时不因 SIGPIPE 终止进程。 */
#endif
#define IEC_SEND_FLAGS MSG_NOSIGNAL  /* send 标志。 */
#define OSFD(fd) ((int)(fd))  /* 把套接字句柄转成当前系统的套接字类型。 */
#else
#define IEC_SEND_FLAGS 0  /* send 标志。 */
#define OSFD(fd) ((SOCKET)(fd))  /* 把套接字句柄转成当前系统的套接字类型。 */
#endif

/* 关闭套接字。无效句柄直接返回。
   fd。 */
void iec_sock_close(IecSock fd) {
  if (fd == IEC_SOCK_NONE) return;
#ifdef _WIN32
  closesocket(OSFD(fd));
#else
  close(OSFD(fd));
#endif
}

/* 套接字改非阻塞或恢复阻塞。on 非 0 为非阻塞。 */
int iec_sock_set_nonblock(IecSock fd, int on) {
  if (fd == IEC_SOCK_NONE) return -1;
#ifdef _WIN32
  {
    u_long nb = on ? 1u : 0u;
    return ioctlsocket(OSFD(fd), FIONBIO, &nb) == 0 ? 0 : -1;
  }
#else
  {
    int fl = fcntl(OSFD(fd), F_GETFL, 0);
    if (fl < 0) return -1;
    if (on) fl |= O_NONBLOCK;
    else fl &= ~O_NONBLOCK;
    return fcntl(OSFD(fd), F_SETFL, fl) == 0 ? 0 : -1;
  }
#endif
}

/* 非阻塞收一段。got 写出本次字节；对端关闭返回 -1；暂时无数据返回 1。 */
int iec_sock_recv_some(IecSock fd, uint8_t *buf, size_t n, size_t *got) {
  int r;
  if (!buf || !n || !got) return -1;
  *got = 0;
  r = recv(OSFD(fd), (char *)buf, (int)n, 0);
  if (r > 0) {
    *got = (size_t)r;
    return 0;
  }
  if (r == 0) return -1;
#ifdef _WIN32
  if (WSAGetLastError() == WSAEWOULDBLOCK) return 1;
#else
  if (errno == EAGAIN || errno == EWOULDBLOCK) return 1;
#endif
  return -1;
}

/* 收满 n 字节。对端关闭或超时都算失败。
   fd；buf 多行名字缓冲；n 长度或个数。 */
int iec_sock_read(IecSock fd, uint8_t *buf, size_t n) {
  size_t got = 0;
  while (got < n) {
    int r = recv(OSFD(fd), (char *)buf + got, (int)(n - got), 0);
    if (r <= 0) return -1;
    got += (size_t)r;
  }
  return 0;
}

/* 读一个 TPKT。版本必须是 3，长度含 4 字节头。
   fd；buf 多行名字缓冲；cap 缓冲容量；out 输出。 */
int iec_sock_recv_tpkt(IecSock fd, uint8_t *buf, size_t cap, size_t *out) {
  uint8_t hdr[4];
  size_t len;
  if (!buf || !out) return -1;
  if (iec_sock_read(fd, hdr, 4) != 0) return -1;
  if (hdr[0] != 3 || hdr[1] != 0) return -1; /* TPKT 版本号固定为 3，保留字节必须是 0 */
  len = ((size_t)hdr[2] << 8) | hdr[3]; /* 大端总长，含这 4 字节 */
  if (len < 7 || len > cap) return -1; /* TPKT 后面至少要有一条 COTP 头 */
  memcpy(buf, hdr, 4);
  if (iec_sock_read(fd, buf + 4, len - 4) != 0) return -1;
  *out = len;
  return 0;
}

/* 发完为止。Linux 带 MSG_NOSIGNAL，避免 SIGPIPE。
   fd；buf 多行名字缓冲；n 长度或个数。 */
int iec_sock_write(IecSock fd, const uint8_t *buf, size_t n) {
  size_t sent = 0;
  while (sent < n) {
    int r = send(OSFD(fd), (const char *)buf + sent, (int)(n - sent), IEC_SEND_FLAGS);
    if (r > 0) {
      sent += (size_t)r;
      continue;
    }
    if (r == 0) return -1;
#ifdef _WIN32
    if (WSAGetLastError() == WSAEWOULDBLOCK) {
#else
    if (errno == EAGAIN || errno == EWOULDBLOCK) {
#endif
      fd_set w;
      struct timeval tv;
      FD_ZERO(&w);
      FD_SET(OSFD(fd), &w);
      tv.tv_sec = 1;
      tv.tv_usec = 0;
      if (select((int)fd + 1, NULL, &w, NULL, &tv) <= 0) return -1;
      continue; /* 非阻塞套接字等可写后再发，缺省阻塞路径走不到这里 */
    }
    return -1;
  }
  return 0;
}

/* 套上 TPKT 再发出。
   fd；payload 帧内用户数据；n 长度或个数。 */
int iec_sock_send_tpkt(IecSock fd, const uint8_t *payload, size_t n) {
  IecBuf pkt;
  int rc;
  memset(&pkt, 0, sizeof(pkt));
  if (iec_tpkt_wrap(&pkt, payload, n) != 0) return -1;
  rc = iec_sock_write(fd, pkt.data, pkt.len);
  iec_buf_free(&pkt);
  return rc;
}

/* 明文或 TLS 收发 TPKT。装置当服务端、主站当客户端共用。
   fd 套接字；tls 非空则加密。 */
int iec_tpkt_io_send(IecSock fd, IecTls *tls, const uint8_t *payload, size_t n) {
  if (tls) return iec_tls_send_tpkt(tls, payload, n);
  return iec_sock_send_tpkt(fd, payload, n);
}

/* 收一帧 TPKT，有 TLS 则先解密。 */
int iec_tpkt_io_recv(IecSock fd, IecTls *tls, uint8_t *buf, size_t cap, size_t *out) {
  if (tls) return iec_tls_recv_tpkt(tls, buf, cap, out);
  return iec_sock_recv_tpkt(fd, buf, cap, out);
}

/* 去掉 IPv6 字面量的方括号，空主机按 IPv4 环回。超长失败，不截断。
   host 调用方字符串；out 规范名；cap 容量。 */
static int iec_host_canon(const char *host, char *out, size_t cap) {
  if (!out || cap < 2) return -1;
  if (!host || !host[0]) {
    if (cap < 10) return -1;
    memcpy(out, "127.0.0.1", 10);
    return 0;
  }
  if (host[0] == '[') {
    const char *e = strchr(host, ']');
    if (e && e > host + 1) {
      size_t n = (size_t)(e - host - 1);
      if (n >= cap) return -1;
      memcpy(out, host + 1, n);
      out[n] = 0;
      return 0;
    }
  }
  if (strlen(host) >= cap) return -1;
  memcpy(out, host, strlen(host) + 1);
  return 0;
}

/* 收发超时。timeout_ms≤0 不改。
   fd；timeout_ms 毫秒。 */
int iec_sock_set_timeout(IecSock fd, int timeout_ms) {
  if (fd == IEC_SOCK_NONE || timeout_ms <= 0) return 0;
#ifdef _WIN32
  {
    DWORD ms = (DWORD)timeout_ms;
    setsockopt(OSFD(fd), SOL_SOCKET, SO_RCVTIMEO, (const char *)&ms, sizeof(ms));
    setsockopt(OSFD(fd), SOL_SOCKET, SO_SNDTIMEO, (const char *)&ms, sizeof(ms));
  }
#else
  {
    struct timeval tv;
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;
    setsockopt(OSFD(fd), SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(OSFD(fd), SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
  }
#endif
  return 0;
}

/* TCP 连上 host:port。host 可以是 IPv4、IPv6（可带 []）、主机名。
   失败：-2 名字解析，-1 套接字或 connect。out 写出句柄。 */
int iec_sock_connect_host(const char *host, uint16_t port, int timeout_ms, IecSock *out) {
  char name[256], pbuf[16];
  struct addrinfo hints, *res = NULL, *rp;
  IecSock fd = IEC_SOCK_NONE;
  if (!out) return -1;
  *out = IEC_SOCK_NONE;
  if (iec_port_wsa() != 0) return -1;
  if (iec_host_canon(host, name, sizeof(name)) != 0) return -2; /* 主机名装不下 */
  snprintf(pbuf, sizeof(pbuf), "%u", (unsigned)port);
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC; /* 同时试 IPv4 与 IPv6 */
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_protocol = IPPROTO_TCP;
  if (getaddrinfo(name, pbuf, &hints, &res) != 0 || !res) return -2;
  for (rp = res; rp; rp = rp->ai_next) {
    fd = (IecSock)socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (fd == IEC_SOCK_NONE) continue;
    iec_sock_set_timeout(fd, timeout_ms);
    if (connect(OSFD(fd), rp->ai_addr, (int)rp->ai_addrlen) == 0) break;
    iec_sock_close(fd);
    fd = IEC_SOCK_NONE;
  }
  freeaddrinfo(res);
  if (fd == IEC_SOCK_NONE) return -1;
  *out = fd;
  return 0;
}

/* 监听 bind_ip:port。空或未传则 127.0.0.1；0.0.0.0 为 IPv4 任意；:: 为 IPv6 任意（尽量双栈）。
   port 为 0 由系统分配，bound_port 写实际端口。 */
int iec_sock_listen_host(const char *bind_ip, uint16_t port, IecSock *out, uint16_t *bound_port) {
  char name[256], pbuf[16];
  struct addrinfo hints, *res = NULL, *rp;
  IecSock fd = IEC_SOCK_NONE;
  int on = 1;
  if (!out) return -1;
  *out = IEC_SOCK_NONE;
  if (iec_port_wsa() != 0) return -1;
  if (iec_host_canon(bind_ip, name, sizeof(name)) != 0) return -1; /* 绑定名装不下 */
  snprintf(pbuf, sizeof(pbuf), "%u", (unsigned)port);
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_protocol = IPPROTO_TCP;
  hints.ai_flags = AI_PASSIVE | AI_NUMERICHOST;
  if (getaddrinfo(name, pbuf, &hints, &res) != 0 || !res) {
    hints.ai_flags = AI_PASSIVE; /* 主机名再解析一次 */
    if (getaddrinfo(name, pbuf, &hints, &res) != 0 || !res) return -1;
  }
  for (rp = res; rp; rp = rp->ai_next) {
    fd = (IecSock)socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (fd == IEC_SOCK_NONE) continue;
    setsockopt(OSFD(fd), SOL_SOCKET, SO_REUSEADDR, (const char *)&on, sizeof(on));
#ifdef IPV6_V6ONLY
    if (rp->ai_family == AF_INET6) {
      /* :: 关掉 V6ONLY，IPv4 映射地址也能进来；::1 保持只收 IPv6。 */
      int v6only = (strcmp(name, "::") == 0) ? 0 : 1;
      setsockopt(OSFD(fd), IPPROTO_IPV6, IPV6_V6ONLY, (const char *)&v6only, sizeof(v6only));
    }
#endif
    if (bind(OSFD(fd), rp->ai_addr, (int)rp->ai_addrlen) == 0 && listen(OSFD(fd), 4) == 0) break;
    iec_sock_close(fd);
    fd = IEC_SOCK_NONE;
  }
  freeaddrinfo(res);
  if (fd == IEC_SOCK_NONE) return -1;
  if (bound_port) {
    struct sockaddr_storage ss;
    socklen_t sl = (socklen_t)sizeof(ss);
    *bound_port = port;
    memset(&ss, 0, sizeof(ss));
    if (getsockname(OSFD(fd), (struct sockaddr *)&ss, &sl) == 0) {
      if (ss.ss_family == AF_INET)
        *bound_port = ntohs(((struct sockaddr_in *)&ss)->sin_port);
      else if (ss.ss_family == AF_INET6)
        *bound_port = ntohs(((struct sockaddr_in6 *)&ss)->sin6_port);
    }
  }
  *out = fd;
  return 0;
}

/* 本库实现的 8-1 通讯剖面说明。静态串，不要 free。 */
IEC_API const char *iec_comm_profiles(void) {
  return "8-1 MMS：TCP/IPv4、TCP/IPv6、可选 TLS（IEC 62351-3，TPKT 外层）。"
         "站内 GOOSE：以太网 0x88B8（SCL 的 MAC/VLAN-ID/VLAN-PRIORITY/APPID）。"
         "采样值：以太网 0x88BA（同上）。"
         "可选 IEC 62351-4 ACSE 证书与 IEC 62351-6 GOOSE/SV 签名和 APDU 加密。"
         "本库不做：R-GOOSE/R-SMV、IEC 61850-8-2、IEC 60870-5-104、SNTP、ISO 8473/CLNP、X.25。";
}

/* TCP_NODELAY，以及可选 keepalive。idle_s 为 0 只关 Nagle。
   fd；idle_s 空闲秒；interval_s 探测间隔秒；cnt 探测次数。 */
int iec_sock_tune(IecSock fd, int idle_s, int interval_s, int cnt) {
  int on = 1;
  if (fd == IEC_SOCK_NONE) return -1;
  setsockopt(OSFD(fd), IPPROTO_TCP, TCP_NODELAY, (const char *)&on, sizeof(on));
  if (idle_s <= 0) return 0;
  on = 1;
  setsockopt(OSFD(fd), SOL_SOCKET, SO_KEEPALIVE, (const char *)&on, sizeof(on));
#ifdef _WIN32
  {
    struct tcp_keepalive ka;
    DWORD n = 0;
    ka.onoff = 1;
    ka.keepalivetime = (ULONG)idle_s * 1000u;
    ka.keepaliveinterval = (ULONG)(interval_s > 0 ? interval_s : 5) * 1000u;
    (void)cnt;
    WSAIoctl(OSFD(fd), SIO_KEEPALIVE_VALS, &ka, sizeof(ka), NULL, 0, &n, NULL, NULL);
  }
#else
#ifdef TCP_KEEPIDLE
  setsockopt(OSFD(fd), IPPROTO_TCP, TCP_KEEPIDLE, &idle_s, sizeof(idle_s));
#endif
#ifdef TCP_KEEPINTVL
  if (interval_s > 0) setsockopt(OSFD(fd), IPPROTO_TCP, TCP_KEEPINTVL, &interval_s, sizeof(interval_s));
#endif
#ifdef TCP_KEEPCNT
  if (cnt > 0) setsockopt(OSFD(fd), IPPROTO_TCP, TCP_KEEPCNT, &cnt, sizeof(cnt));
#endif
#endif
  return 0;
}

/* 递归锁。Windows 临界区本身可重入；POSIX 打开 RECURSIVE。 */
void *iec_lock_new(void) {
#ifdef _WIN32
  CRITICAL_SECTION *cs = (CRITICAL_SECTION *)malloc(sizeof(CRITICAL_SECTION));
  if (!cs) return NULL;
  InitializeCriticalSection(cs);
  return cs;
#else
  pthread_mutex_t *mu = (pthread_mutex_t *)malloc(sizeof(pthread_mutex_t));
  pthread_mutexattr_t attr;
  if (!mu) return NULL;
  pthread_mutexattr_init(&attr);
  pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
  if (pthread_mutex_init(mu, &attr) != 0) {
    pthread_mutexattr_destroy(&attr);
    free(mu);
    return NULL;
  }
  pthread_mutexattr_destroy(&attr);
  return mu;
#endif
}

/* 释放递归锁。 */
void iec_lock_free(void *lk) {
  if (!lk) return;
#ifdef _WIN32
  DeleteCriticalSection((CRITICAL_SECTION *)lk);
#else
  pthread_mutex_destroy((pthread_mutex_t *)lk);
#endif
  free(lk);
}

/* 进入递归锁。 */
void iec_lock_enter(void *lk) {
  if (!lk) return;
#ifdef _WIN32
  EnterCriticalSection((CRITICAL_SECTION *)lk);
#else
  pthread_mutex_lock((pthread_mutex_t *)lk);
#endif
}

/* 离开递归锁。 */
void iec_lock_leave(void *lk) {
  if (!lk) return;
#ifdef _WIN32
  LeaveCriticalSection((CRITICAL_SECTION *)lk);
#else
  pthread_mutex_unlock((pthread_mutex_t *)lk);
#endif
}

/* 旁表锁只创建一次。多线程同时第一次进入时，丢掉多余的那把。 */
void iec_lock_slot(void **slot) {
  void *cur, *nw;
  if (!slot) return;
  cur = *slot;
  if (!cur) {
    nw = iec_lock_new();
    if (!nw) return;
#ifdef _WIN32
    cur = InterlockedCompareExchangePointer(slot, nw, NULL);
#else
    cur = __sync_val_compare_and_swap(slot, (void *)0, nw);
#endif
    if (cur) iec_lock_free(nw);
    else cur = nw;
  }
  iec_lock_enter(cur);
}

/* 打开调用方路径。Windows 上 Java/Go 传入 UTF-8，C# 传入 ANSI；先试 UTF-8 宽字符，失败再 fopen。 */
FILE *iec_fopen(const char *path, const char *mode) {
  if (!path || !mode) return NULL;
#ifdef _WIN32
  {
    wchar_t wpath[IEC_PATH_MAX];
    wchar_t wmode[16];
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wpath, IEC_PATH_MAX);
    int m = MultiByteToWideChar(CP_UTF8, 0, mode, -1, wmode, 16);
    if (n > 0 && m > 0) {
      FILE *f = _wfopen(wpath, wmode);
      if (f) return f;
    }
  }
#endif
  return fopen(path, mode);
}

/* 模型递归锁。 */
void iec_model_lock(IecModel *model) {
  if (model) iec_lock_enter(model->lock);
}

/* 离开模型递归锁。 */
void iec_model_unlock(IecModel *model) {
  if (model) iec_lock_leave(model->lock);
}
