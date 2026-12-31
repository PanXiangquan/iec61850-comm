/* MMS 服务端。用 select 等待连接，Windows 与 Linux 的套接字类型不同，收发逻辑相同。
   running 用原子变量，ARM 上另一个线程调用 request_stop 时，轮询线程能看见。 */
#include "comm/model.h"

#include <stdatomic.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN  /* 缩小 windows.h 引入范围。 */
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define OSFD(fd) ((SOCKET)(fd))  /* 把套接字句柄转成当前系统的套接字类型。 */
#else
#define OSFD(fd) ((int)(fd))  /* 把套接字句柄转成当前系统的套接字类型。 */
#endif

typedef struct IecPend {
  uint8_t *buf;    /* 未处理的确认请求副本 */
  size_t n;        /* 长度 */
  uint32_t invoke; /* invokeID：invokeID。 */
} IecPend;

typedef struct IecConn {
  IecSock fd;    /* 已接受的套接字 */
  IecTls *tls;   /* 非空则 TPKT 加密 */
  int state;     /* 1 等 COTP，2 等关联，3 已关联 */
  uint32_t id;   /* 连接号，用作控制 client_id */
  uint32_t max_pdu; /* 关联协商的 PDU 上限 */
  uint32_t outstanding; /* 该关联未完成确认请求上限 */
  uint32_t last_ms; /* 上次收到载荷的单调毫秒，供 Server timeout */
  uint8_t peer[64]; /* 对端地址八位组，写入 RCB Owner */
  uint8_t peer_n; /* 对端地址有效长度。 */
  IecPend pend[IEC_MMS_OUTSTANDING_MAX]; /* 排队的确认请求 */
  int np; /* 队列长度 */
  int nb; /* 非 0 表示本连接非阻塞收包 */
  uint8_t *rx; /* 非阻塞半截 TPKT */
  size_t rx_n; /* rx 已收长度 */
  uint8_t *acc; /* 非阻塞 COTP 分段拼装 */
  size_t acc_n; /* acc 已拼长度 */
  int assembling; /* 非 0 表示正在拼 COTP 分段 */
} IecConn;

struct IecServer {
  IecModel *model;     /* 绑定的数据模型 */
  IecSock listen_fd;   /* 监听套接字 */
  uint16_t port;       /* 实际端口 */
  atomic_int running;  /* 非 0 表示仍在 poll */
  IecConn conns[IEC_MMS_ASSOC_MAX]; /* 同时 MMS 连接，缺省全开，可再收窄 */
  int max_conn;        /* 实际允许的槽位数，1～IEC_MMS_ASSOC_MAX */
  uint32_t next_id;    /* 下一连接号 */
  IecAssocFn assoc_fn; /* 关联通知 */
  void *assoc_user; /* 关联回调的用户指针。 */
  int ka_idle;         /* TCP keepalive 空闲秒，0 关闭 */
  int ka_intvl; /* keepalive 探测间隔秒。 */
  int ka_cnt; /* keepalive 探测次数。 */
  char tls_cert[IEC_PATH_MAX]; /* 非空则握手 TLS；Windows 可自签，Linux 用 PEM */
  char tls_key[IEC_PATH_MAX]; /* TLS 私钥路径。 */
  char tls_ca[IEC_PATH_MAX]; /* 校验客户端证书的 PEM 信任锚，可空 */
  int tls_require_peer; /* 非 0 表示握手时要客户端证书 */
  char password[IEC_PW_MAX];   /* ACSE 口令，空表示不校验 */
  int nonblock; /* 非 0 表示明文连接非阻塞收包，缺省 0 */
  void *lock; /* 同一句柄上的公开接口串行。递归锁，挂钩里再调本库不会自锁 */
};

/* 进入服务端递归锁。空句柄无效果。 */
static void srv_lock(IecServer *s) {
  if (s) iec_lock_enter(s->lock);
}

/* 离开服务端递归锁。 */
static void srv_unlock(IecServer *s) {
  if (s) iec_lock_leave(s->lock);
}

/* 给 ACSE 等其它编译单元用的服务端加锁。 */
void iec_srv_lock(void *srv) { srv_lock((IecServer *)srv); }

/* 给 ACSE 等其它编译单元用的服务端解锁。 */
void iec_srv_unlock(void *srv) { srv_unlock((IecServer *)srv); }

/* 按连接是否加密选择明文或 TLS 发送 TPKT。
   c 连接；payload 帧内用户数据；n 长度。 */
static int conn_send(IecConn *c, const uint8_t *payload, size_t n) {
  return iec_tpkt_io_send(c->fd, c->tls, payload, n);
}

/* 按连接是否加密选择明文或 TLS 接收 TPKT。
   c 连接；buf/cap 缓冲；n 写出长度。 */
static int conn_recv(IecConn *c, uint8_t *buf, size_t cap, size_t *n) {
  return iec_tpkt_io_recv(c->fd, c->tls, buf, cap, n);
}

/* 非阻塞收满一帧 TPKT。未收齐返回 1，失败返回 -1。 */
static int conn_recv_nb_tpkt(IecConn *c, uint8_t *buf, size_t cap, size_t *n) {
  size_t got = 0, need;
  int rc;
  if (!c->rx) {
    c->rx = (uint8_t *)malloc(IEC_MMS_RX_CAP);
    if (!c->rx) return -1;
  }
  if (c->rx_n < 4) {
    if (c->tls) rc = iec_tls_read_some(c->tls, c->rx + c->rx_n, 4 - c->rx_n, &got);
    else rc = iec_sock_recv_some(c->fd, c->rx + c->rx_n, 4 - c->rx_n, &got);
    if (rc != 0) return rc;
    c->rx_n += got;
    if (c->rx_n < 4) return 1;
  }
  if (c->rx[0] != 3 || c->rx[1] != 0) return -1;
  need = ((size_t)c->rx[2] << 8) | c->rx[3];
  if (need < 7 || need > cap || need > IEC_MMS_RX_CAP) return -1;
  if (c->rx_n < need) {
    if (c->tls) rc = iec_tls_read_some(c->tls, c->rx + c->rx_n, need - c->rx_n, &got);
    else rc = iec_sock_recv_some(c->fd, c->rx + c->rx_n, need - c->rx_n, &got);
    if (rc != 0) return rc;
    c->rx_n += got;
    if (c->rx_n < need) return 1;
  }
  memcpy(buf, c->rx, need);
  *n = need;
  c->rx_n = 0;
  return 0;
}

/* 收一帧 TPKT。关联后若是分段 COTP DT，继续收直到 EOT，拼成一条带 DT 头的载荷。
   非阻塞未收齐返回 1。
   c 连接；buf/cap 缓冲，写出 TPKT；n 写出总长。 */
static int conn_recv_ready(IecConn *c, uint8_t *buf, size_t cap, size_t *n) {
  uint8_t acc[IEC_MMS_RX_CAP];
  size_t used = 0;
  int rc;
  if (c && c->nb) {
    if (!c->acc) {
      c->acc = (uint8_t *)malloc(IEC_MMS_RX_CAP);
      if (!c->acc) return -1;
    }
    if (c->assembling) used = c->acc_n;
    else {
      rc = conn_recv_nb_tpkt(c, buf, cap, n);
      if (rc != 0) return rc;
      if (!c || c->state < 2 || *n < 5) return 0;
      if (buf[5] == IEC_COTP_DR) return 0;
    }
    for (;;) {
      const uint8_t *user = NULL;
      size_t un = 0;
      int eot = 0;
      if (!c->assembling) {
        if (*n < 7 || iec_cotp_dt_split(buf + 4, *n - 4, &user, &un, &eot) != 0) return -1;
        if (used + un > IEC_MMS_RX_CAP) return -1;
        if (un) memcpy(c->acc + used, user, un);
        used += un;
        c->acc_n = used;
        if (eot) break;
        c->assembling = 1;
      }
      rc = conn_recv_nb_tpkt(c, buf, cap, n);
      if (rc != 0) return rc;
      c->assembling = 0;
    }
    {
      IecBuf dt;
      memset(&dt, 0, sizeof(dt));
      if (iec_cotp_dt_wrap(&dt, c->acc, used) != 0) {
        iec_buf_free(&dt);
        return -1;
      }
      if (dt.len + 4 > cap) {
        iec_buf_free(&dt);
        return -1;
      }
      buf[0] = 3;
      buf[1] = 0;
      buf[2] = (uint8_t)((dt.len + 4) >> 8);
      buf[3] = (uint8_t)(dt.len + 4);
      memcpy(buf + 4, dt.data, dt.len);
      *n = dt.len + 4;
      iec_buf_free(&dt);
    }
    c->acc_n = 0;
    c->assembling = 0;
    return 0;
  }
  if (conn_recv(c, buf, cap, n) != 0) return -1;
  if (!c || c->state < 2 || *n < 5) return 0;
  if (buf[5] == IEC_COTP_DR) return 0;
  for (;;) {
    const uint8_t *user = NULL;
    size_t un = 0;
    int eot = 0;
    if (*n < 7 || iec_cotp_dt_split(buf + 4, *n - 4, &user, &un, &eot) != 0) return -1;
    if (used + un > sizeof(acc)) return -1;
    if (un) memcpy(acc + used, user, un);
    used += un;
    if (eot) break;
    if (conn_recv(c, buf, cap, n) != 0) return -1;
  }
  {
    IecBuf dt;
    memset(&dt, 0, sizeof(dt));
    if (iec_cotp_dt_wrap(&dt, acc, used) != 0) {
      iec_buf_free(&dt);
      return -1;
    }
    if (dt.len + 4 > cap) {
      iec_buf_free(&dt);
      return -1;
    }
    buf[0] = 3;
    buf[1] = 0;
    buf[2] = (uint8_t)((dt.len + 4) >> 8);
    buf[3] = (uint8_t)(dt.len + 4);
    memcpy(buf + 4, dt.data, dt.len);
    *n = dt.len + 4;
    iec_buf_free(&dt);
  }
  return 0;
}

/* 释放未完成确认请求队列。 */
/* 释放该连接上尚未处理的确认请求。
   c 连接。 */
static void pend_clear(IecConn *c) {
  int i;
  if (!c) return;
  for (i = 0; i < c->np; i++) {
    free(c->pend[i].buf);
    c->pend[i].buf = NULL;
  }
  c->np = 0;
}

/* 关闭一条连接并清状态。
   c 本对象。 */
static void close_conn(IecServer *server, IecConn *c) {
  if (c && c->state == 3) {
    if (server && server->model) iec_model_assoc_lost(server->model, c->id); /* 关联断开放开报告和控制 */
    if (server && server->assoc_fn) server->assoc_fn(server->assoc_user, c->id, 0);
  }
  iec_tls_free(c->tls);
  c->tls = NULL;
  iec_sock_close(c->fd);
  c->fd = IEC_SOCK_NONE;
  c->state = 0;
  c->max_pdu = 0;
  c->outstanding = 0;
  c->nb = 0;
  c->rx_n = 0;
  c->acc_n = 0;
  c->assembling = 0;
  free(c->rx);
  free(c->acc);
  c->rx = NULL;
  c->acc = NULL;
  iec_mms_called_drop(c->id);
  pend_clear(c);
}

/* 按连接号记下关联协商的 called outstanding。ObtainFile 向客户端发 FileOpen 时用。 */
static uint32_t g_called_id[IEC_MMS_ASSOC_MAX];
static uint32_t g_called_n[IEC_MMS_ASSOC_MAX];

void iec_mms_called_set(uint32_t client_id, uint32_t called) {
  int i, slot = -1;
  if (!client_id) return;
  for (i = 0; i < IEC_MMS_ASSOC_MAX; i++) {
    if (g_called_id[i] == client_id) {
      g_called_n[i] = called;
      return;
    }
    if (!g_called_id[i] && slot < 0) slot = i;
  }
  if (slot >= 0) {
    g_called_id[slot] = client_id;
    g_called_n[slot] = called;
  }
}

void iec_mms_called_drop(uint32_t client_id) {
  int i;
  if (!client_id) return;
  for (i = 0; i < IEC_MMS_ASSOC_MAX; i++) {
    if (g_called_id[i] == client_id) {
      g_called_id[i] = 0;
      g_called_n[i] = 0;
      return;
    }
  }
}

uint32_t iec_mms_called_get(uint32_t client_id) {
  int i;
  if (!client_id) return IEC_MMS_OUTSTANDING_MAX;
  for (i = 0; i < IEC_MMS_ASSOC_MAX; i++)
    if (g_called_id[i] == client_id) return g_called_n[i];
  return IEC_MMS_OUTSTANDING_MAX; /* 没走过关联时按上限，本机 ObtainFile 仍可拉 */
}

/* 把待发的 LastApplError / CommandTermination 发给这条连接。发出后清掉。
   c 连接；m 模型。 */
static void send_ctl_note(IecConn *c, IecModel *m) {
  IecBuf note, dt;
  if (!c || !m || !m->ctl_err) return;
  memset(&note, 0, sizeof(note));
  if (iec_mms_last_appl(&note, m->ctl_domain, m->ctl_item, m->ctl_obj, m->ctl_error, m->ctl_or_cat, m->ctl_ident,
                        m->ctl_ident_n, m->ctl_num, m->ctl_cause) == 0) {
    memset(&dt, 0, sizeof(dt));
    iec_osi_data(&dt, note.data, note.len);
    conn_send(c, dt.data, dt.len);
    iec_buf_free(&dt);
  }
  iec_buf_free(&note);
  m->ctl_err = 0;
}

/* 把一条 MMS 应答套会话发出。含 LastApplError / CommandTermination。
   server；c 连接；resp 已编码 MMS。 */
static void send_mms_resp(IecServer *server, IecConn *c, IecBuf *resp) {
  IecBuf dt;
  IecModel *m = server->model;
  if (!resp || !resp->len) return;
  /* 确认应答超过协商 PDU 时改成 ConfirmedError，不能把超长帧发出去。 */
  if (c && c->max_pdu && resp->len > c->max_pdu) {
    uint8_t tag = 0;
    uint32_t invoke = 0;
    iec_mms_pdu_info(resp->data, resp->len, &tag, &invoke);
    iec_buf_free(resp);
    memset(resp, 0, sizeof(*resp));
    if (tag == IEC_MMS_PDU_CONFIRMED_RESP || tag == IEC_MMS_PDU_CONFIRMED_ERR) {
      iec_mms_confirmed_error(resp, invoke, IEC_MMS_ERR_RESOURCE, IEC_MMS_RES_OTHER);
      if (c->max_pdu && resp->len > c->max_pdu) return;
    } else
      return; /* 未确认报告超长则丢弃，不能截断 */
  }
  if (m && m->ctl_err && m->ctl_error) send_ctl_note(c, m); /* 失败报告在确认应答前面 */
  memset(&dt, 0, sizeof(dt));
  iec_osi_data(&dt, resp->data, resp->len);
  conn_send(c, dt.data, dt.len);
  iec_buf_free(&dt);
  if (m && m->ctl_err && !m->ctl_error) send_ctl_note(c, m); /* 成功结束在确认应答后面 */
}

/* tick 到点后补发的控制信息报告。没有对应连接就丢掉。
   server 服务端句柄。 */
static void flush_ctl_note(IecServer *server) {
  int i;
  IecModel *m;
  if (!server || !server->model || !server->model->ctl_err) return;
  m = server->model;
  for (i = 0; i < server->max_conn; i++) {
    IecConn *c = &server->conns[i];
    if (c->fd == IEC_SOCK_NONE || c->state != 3) continue;
    if (m->ctl_owner && c->id != m->ctl_owner) continue;
    send_ctl_note(c, m);
    return;
  }
  m->ctl_err = 0;
}

/* 从队列里去掉指定 invoke。找到返回 0。 */
static int pend_drop(IecConn *c, uint32_t invoke) {
  int i;
  for (i = 0; i < c->np; i++) {
    if (c->pend[i].invoke != invoke) continue;
    free(c->pend[i].buf);
    if (i + 1 < c->np) memmove(&c->pend[i], &c->pend[i + 1], (size_t)(c->np - i - 1) * sizeof(c->pend[0]));
    c->np--;
    return 0;
  }
  return -1;
}

/* 确认请求入队。满则拒绝。 */
static int pend_push(IecConn *c, const uint8_t *mms, size_t n, uint32_t invoke) {
  uint8_t *copy;
  uint32_t cap = c->outstanding ? c->outstanding : IEC_MMS_OUTSTANDING_MAX;
  if (c->np >= (int)cap || c->np >= IEC_MMS_OUTSTANDING_MAX) return -1;
  copy = (uint8_t *)malloc(n ? n : 1);
  if (!copy) return -1;
  memcpy(copy, mms, n);
  c->pend[c->np].buf = copy;
  c->pend[c->np].n = n;
  c->pend[c->np].invoke = invoke;
  c->np++;
  return 0;
}

/* 本轮收完后再执行队列。同一轮里后到的 Cancel 可以先把请求拿掉。 */
static void drain_pend(IecServer *server, IecConn *c) {
  IecBuf resp;
  if (!c || c->state != 3) return;
  while (c->np > 0) {
    IecPend one = c->pend[0];
    if (c->np > 1) memmove(&c->pend[0], &c->pend[1], (size_t)(c->np - 1) * sizeof(c->pend[0]));
    c->np--;
    memset(&resp, 0, sizeof(resp));
    if (server->model) {
      memcpy(server->model->peer_oct, c->peer, c->peer_n);
      server->model->peer_n = c->peer_n;
    }
    if (iec_mms_handle(server->model, one.buf, one.n, &resp, c->id) == 0) send_mms_resp(server, c, &resp);
    else {
      uint32_t invoke = 0;
      iec_mms_pdu_info(one.buf, one.n, NULL, &invoke);
      iec_buf_free(&resp);
      memset(&resp, 0, sizeof(resp));
      iec_mms_reject_pdu(&resp, invoke, IEC_MMS_REJECT_OTHER);
      send_mms_resp(server, c, &resp);
    }
    iec_buf_free(&resp);
    free(one.buf);
  }
}

/* 套接字上是否还有可读数据。timeout 0，不阻塞。 */
static int conn_readable(IecConn *c) {
  fd_set r;
  struct timeval tv;
  if (!c || c->fd == IEC_SOCK_NONE) return 0;
  if (c->nb && (c->rx_n || c->assembling || (c->tls && iec_tls_pending(c->tls)))) return 1;
  FD_ZERO(&r);
  FD_SET(OSFD(c->fd), &r);
  tv.tv_sec = 0;
  tv.tv_usec = 0;
  return select((int)c->fd + 1, &r, NULL, NULL, &tv) > 0;
}

/* 按连接状态处理 COTP、关联和 MMS。
   server 服务端句柄；c 本对象；payload 帧内用户数据；n 长度或个数。 */
static void on_payload(IecServer *server, IecConn *c, const uint8_t *payload, size_t n) {
  IecBuf resp;
  uint16_t src = 0;
  memset(&resp, 0, sizeof(resp));
  c->last_ms = iec_mono_ms();
  if (n >= 2 && payload[1] == IEC_COTP_DR && iec_osi_dr_ok(payload, n) == 0) { /* COTP 断开 */
    close_conn(server, c);
    return;
  }
  if (c->state == 1 && iec_osi_cr(payload, n, &src) == 0) {
    IecBuf cc;
    if (iec_osi_cotp_tsel_ok(payload, n, server->model ? &server->model->osi : NULL) != 0) {
      close_conn(server, c);
      return; /* 被叫 TSEL 必须与装置选择子一致 */
    }
    memset(&cc, 0, sizeof(cc));
    iec_osi_cc_build(&cc, src, 0x0001, server->model ? &server->model->osi : NULL);
    conn_send(c, cc.data, cc.len);
    iec_buf_free(&cc);
    c->state = 2;
    return;
  }
  if (c->state == 1) {
    close_conn(server, c);
    return; /* 等 COTP 时只接受连接请求 */
  }
  if (c->state >= 2) {
    int si = 0;
    const uint8_t *user = NULL;
    size_t user_len = 0;
    const uint8_t *mms = NULL;
    size_t mms_len = 0;
    const uint8_t *ses = NULL;
    size_t ses_n = 0;
    int eot = 0;
    /* 关联之后 TPKT 载荷必须是已经收齐的 COTP DT TSDU。 */
    if (iec_cotp_dt_split(payload, n, &ses, &ses_n, &eot) != 0 || !eot) {
      close_conn(server, c);
      return;
    }
    if (iec_osi_parse_spdu(ses, ses_n, &si, &user, &user_len) != 0) {
      close_conn(server, c);
      return;
    }
    if (si == IEC_SES_CN) {
      if (iec_osi_ses_cn_ok(ses, ses_n) != 0) {
        iec_osi_abort(&resp);
        iec_cotp_dt_prefix(&resp);
        conn_send(c, resp.data, resp.len);
        iec_buf_free(&resp);
        close_conn(server, c);
        return; /* CONNECT 必须带会话版本和用户需求 */
      }
      if (iec_osi_ses_ssel_ok(ses, ses_n, server->model ? &server->model->osi : NULL) != 0) {
        iec_osi_abort(&resp);
        iec_cotp_dt_prefix(&resp);
        conn_send(c, resp.data, resp.len);
        iec_buf_free(&resp);
        close_conn(server, c);
        return; /* 被叫 SSEL 必须与装置选择子一致 */
      }
      if (c->state == 3) {
        iec_osi_abort(&resp);
        iec_cotp_dt_prefix(&resp);
        conn_send(c, resp.data, resp.len);
        iec_buf_free(&resp);
        close_conn(server, c);
        return; /* 已关联不能再收 CONNECT */
      }
      const uint8_t *init = NULL;
      size_t init_n = 0;
      char pw[IEC_PW_MAX];
      pw[0] = 0;
      if (server->model && server->model->cap_assoc != 0xffffffffu) {
        int na = 0, j;
        for (j = 0; j < IEC_MMS_ASSOC_MAX; j++)
          if (server->conns[j].state == 3) na++;
        if ((uint32_t)na >= server->model->cap_assoc) {
          iec_osi_abort(&resp);
          iec_cotp_dt_prefix(&resp);
          conn_send(c, resp.data, resp.len);
          iec_buf_free(&resp);
          close_conn(server, c);
          return;
        }
      }
      if (server->model && server->model->assoc_ieds && server->model->assoc_ieds[0]) {
        char ip[48], line[80];
        const char *ied = NULL;
        int i, n, w, ok = 0;
        ip[0] = 0;
        if (c->peer_n == 4)
          w = snprintf(ip, sizeof(ip), "%u.%u.%u.%u", c->peer[0], c->peer[1], c->peer[2], c->peer[3]);
        else if (c->peer_n == 16 && c->peer[10] == 0xff && c->peer[11] == 0xff)
          w = snprintf(ip, sizeof(ip), "%u.%u.%u.%u", c->peer[12], c->peer[13], c->peer[14], c->peer[15]);
        else if (c->peer_n == 16) {
          int g;
          w = 0;
          for (g = 0; g < 8; g++) {
            int k = snprintf(ip + w, sizeof(ip) - (size_t)w, "%s%04x", g ? ":" : "",
                             (unsigned)((c->peer[g * 2] << 8) | c->peer[g * 2 + 1]));
            if (k < 0) {
              w = -1;
              break;
            }
            w += k;
          }
        } else
          w = -1;
        if (w > 0) {
          for (i = 0; i < server->model->nap; i++)
            if (strcmp(server->model->aps[i].ip, ip) == 0) ied = server->model->aps[i].ied;
        }
        n = iec_lines_count(server->model->assoc_ieds);
        for (i = 0; ied && i < n; i++) {
          if (iec_lines_at(server->model->assoc_ieds, i, line, sizeof(line)) == IEC_OK && strcmp(line, ied) == 0)
            ok = 1;
        }
        if (!ok) {
          iec_osi_abort(&resp);
          iec_cotp_dt_prefix(&resp);
          conn_send(c, resp.data, resp.len);
          iec_buf_free(&resp);
          close_conn(server, c);
          return;
        }
      }
      {
        int need_pw = server->password[0] ||
                      (server->model && (server->model->auth & (IEC_AUTH_PASSWORD | IEC_AUTH_WEAK)));
        if (need_pw) {
          /* SCL 要求口令时，服务端必须先 iec_server_set_password；客户端没带或对不上都断开。 */
          if (!server->password[0] || !user || iec_osi_aarq_password(user, user_len, pw, sizeof(pw)) != 0 ||
              strcmp(pw, server->password) != 0) {
            iec_osi_abort(&resp);
            iec_cotp_dt_prefix(&resp);
            conn_send(c, resp.data, resp.len);
            iec_buf_free(&resp);
            close_conn(server, c);
            return;
          }
        }
        if (iec_acse_check_aarq(server, user, user_len) != 0) {
          iec_osi_abort(&resp);
          iec_cotp_dt_prefix(&resp);
          conn_send(c, resp.data, resp.len);
          iec_buf_free(&resp);
          close_conn(server, c);
          return; /* 62351-4 证书、时间或签名不对 */
        }
        if (server->model && server->model->auth && !(server->model->auth & IEC_AUTH_NONE) &&
            !(server->model->auth & (IEC_AUTH_PASSWORD | IEC_AUTH_WEAK))) {
          /* SCL 要求证书或强认证时，TLS 关联视为已完成对端认证；明文仍拒绝。 */
          if (!c->tls) {
            iec_osi_abort(&resp);
            iec_cotp_dt_prefix(&resp);
            conn_send(c, resp.data, resp.len);
            iec_buf_free(&resp);
            close_conn(server, c);
            return;
          }
        }
      }
      if (!user || iec_osi_cp_ok(user, user_len) != 0 ||
          iec_osi_cp_psel_ok(user, user_len, server->model ? &server->model->osi : NULL) != 0 ||
          iec_osi_aarq_ok(user, user_len) != 0 ||
          iec_osi_aarq_ap_ok(user, user_len, server->model ? &server->model->osi : NULL) != 0 ||
          iec_osi_extract_mms_assoc(user, user_len, &init, &init_n) != 0 || !init || init_n < 1 ||
          init[0] != IEC_MMS_PDU_INITIATE_REQ) {
        iec_osi_abort(&resp);
        iec_cotp_dt_prefix(&resp);
        conn_send(c, resp.data, resp.len);
        iec_buf_free(&resp);
        close_conn(server, c);
        return; /* 关联请求里必须是 Initiate-Request */
      }
      if (iec_acse_prepare_srv(server) != 0 ||
          iec_osi_associate_response_addr(&resp, init, init_n, server->model ? &server->model->osi : NULL) != 0) {
        iec_buf_free(&resp);
        close_conn(server, c);
        return;
      }
      {
        uint32_t pdu = 65000, calling = IEC_MMS_OUTSTANDING_MAX, called = IEC_MMS_OUTSTANDING_MAX;
        if (iec_mms_initiate_params(init, init_n, &pdu, &calling, &called) != 0) {
          iec_buf_free(&resp);
          iec_osi_abort(&resp);
          iec_cotp_dt_prefix(&resp);
          conn_send(c, resp.data, resp.len);
          iec_buf_free(&resp);
          close_conn(server, c);
          return;
        }
        c->max_pdu = pdu ? pdu : 65000;
        if (calling < 1) calling = 1;
        if (calling > IEC_MMS_OUTSTANDING_MAX) calling = IEC_MMS_OUTSTANDING_MAX;
        c->outstanding = calling;
        if (called < 1) called = 1;
        if (called > IEC_MMS_OUTSTANDING_MAX) called = IEC_MMS_OUTSTANDING_MAX;
        iec_mms_called_set(c->id, called); /* 服务端向客户端发确认请求的上限 */
      }
      c->state = 3;
      if (server->assoc_fn) server->assoc_fn(server->assoc_user, c->id, 1);
      conn_send(c, resp.data, resp.len);
      iec_buf_free(&resp);
      return;
    }
    if (si == IEC_SES_ABORT) {
      if (user_len) {
        close_conn(server, c);
        return; /* Abort 不能再带用户数据 */
      }
      iec_osi_abort_accept(&resp);
      iec_cotp_dt_prefix(&resp);
      conn_send(c, resp.data, resp.len);
      iec_buf_free(&resp);
      close_conn(server, c);
      return;
    }
    if (c->state != 3) {
      iec_osi_abort(&resp);
      iec_cotp_dt_prefix(&resp);
      conn_send(c, resp.data, resp.len);
      iec_buf_free(&resp);
      close_conn(server, c);
      return; /* 还没关联不能收数据传送 */
    }
    if (si != 1) {
      iec_osi_abort(&resp);
      iec_cotp_dt_prefix(&resp);
      conn_send(c, resp.data, resp.len);
      iec_buf_free(&resp);
      close_conn(server, c);
      return; /* 关联后只能收会话数据传送 SI=1 */
    }
    if (!user || iec_osi_extract_mms_data(user, user_len, &mms, &mms_len) != 0) {
      iec_osi_abort(&resp);
      iec_cotp_dt_prefix(&resp);
      conn_send(c, resp.data, resp.len);
      iec_buf_free(&resp);
      close_conn(server, c);
      return; /* 数据传送里必须能抽出完整 MMS */
    }
    {
      if (c->max_pdu && mms_len > c->max_pdu) {
        iec_mms_reject_pdu(&resp, 0, IEC_MMS_REJECT_OTHER);
        {
          IecBuf dt;
          memset(&dt, 0, sizeof(dt));
          iec_osi_data(&dt, resp.data, resp.len);
          conn_send(c, dt.data, dt.len);
          iec_buf_free(&dt);
        }
        iec_buf_free(&resp);
        return;
      }
      {
        uint8_t tag = 0;
        uint32_t invoke = 0;
        iec_mms_pdu_info(mms, mms_len, &tag, &invoke);
        if (tag == IEC_MMS_PDU_CANCEL_REQ || tag == IEC_MMS_PDU_CANCEL_REQ_U) {
          if (pend_drop(c, invoke) == 0) iec_mms_cancel_response(&resp, invoke);
          else iec_mms_cancel_error(&resp, invoke);
          send_mms_resp(server, c, &resp);
          iec_buf_free(&resp);
          return;
        }
        if (tag == IEC_MMS_PDU_CONFIRMED_REQ) {
          if (pend_push(c, mms, mms_len, invoke) != 0) {
            iec_mms_confirmed_error(&resp, invoke, IEC_MMS_ERR_RESOURCE, 0);
            send_mms_resp(server, c, &resp);
          }
          iec_buf_free(&resp);
          return;
        }
        if ((tag == IEC_MMS_PDU_CONCLUDE_REQ || tag == IEC_MMS_PDU_CONCLUDE_REQ_U) && c->np > 0) {
          iec_mms_reject_pdu(&resp, 0, IEC_MMS_REJECT_OTHER);
          send_mms_resp(server, c, &resp);
          iec_buf_free(&resp);
          return; /* 还有未完成确认请求时不能 Conclude */
        }
      }
      if (server->model) {
        memcpy(server->model->peer_oct, c->peer, c->peer_n);
        server->model->peer_n = c->peer_n;
      }
      if (iec_mms_handle(server->model, mms, mms_len, &resp, c->id) == 0) {
        uint8_t rtag = 0;
        send_mms_resp(server, c, &resp);
        iec_mms_pdu_info(mms, mms_len, &rtag, NULL);
        iec_buf_free(&resp);
        if (rtag == IEC_MMS_PDU_CONCLUDE_REQ || rtag == IEC_MMS_PDU_CONCLUDE_REQ_U) {
          close_conn(server, c);
          return; /* Conclude-Response 发出后结束关联 */
        }
        return;
      } else {
        uint32_t invoke = 0;
        iec_mms_pdu_info(mms, mms_len, NULL, &invoke);
        iec_buf_free(&resp);
        memset(&resp, 0, sizeof(resp));
        iec_mms_reject_pdu(&resp, invoke, IEC_MMS_REJECT_OTHER);
        send_mms_resp(server, c, &resp);
      }
      iec_buf_free(&resp);
    }
  }
}

/* 创建服务端。Windows 上会顺带初始化 Winsock。
   model 模型句柄。 */
IecServer *iec_server_create(IecModel *model) {
  IecServer *s;
  int i;
  if (iec_port_wsa() != 0) return NULL;
  s = (IecServer *)calloc(1, sizeof(IecServer));
  if (!s) return NULL;
  s->model = model;
  s->listen_fd = IEC_SOCK_NONE;
  atomic_store(&s->running, 1);
  s->next_id = 1;
  s->ka_idle = IEC_KA_IDLE;
  s->ka_intvl = IEC_KA_INTVL;
  s->ka_cnt = IEC_KA_CNT;
  s->max_conn = IEC_MMS_ASSOC_MAX;
  for (i = 0; i < IEC_MMS_ASSOC_MAX; i++) s->conns[i].fd = IEC_SOCK_NONE;
  s->lock = iec_lock_new();
  if (!s->lock) {
    free(s);
    return NULL;
  }
  return s;
}

/* 关闭监听和已有连接。
   server 服务端句柄。 */
void iec_server_destroy(IecServer *server) {
  int i;
  if (!server) return;
  srv_lock(server);
  atomic_store(&server->running, 0);
  for (i = 0; i < IEC_MMS_ASSOC_MAX; i++) if (server->conns[i].fd != IEC_SOCK_NONE) close_conn(server, &server->conns[i]);
  iec_sock_close(server->listen_fd);
  iec_acse_srv_drop(server);
  srv_unlock(server);
  iec_lock_free(server->lock);
  free(server);
}

/* 服务端主动 Abort。conn_id 为 0 时中止全部已关联连接。
   server 服务端句柄；conn_id 连接号。 */
int iec_server_abort(IecServer *server, uint32_t conn_id) {
  int i, hit = 0;
  if (!server) return IEC_FAIL(IEC_ERR_ARG, "server is null");
  srv_lock(server);
  iec_model_lock(server->model);
  for (i = 0; i < server->max_conn; i++) {
    IecConn *c = &server->conns[i];
    IecBuf resp;
    if (c->fd == IEC_SOCK_NONE || c->state != 3) continue;
    if (conn_id && c->id != conn_id) continue;
    memset(&resp, 0, sizeof(resp));
    iec_osi_abort(&resp);
    iec_cotp_dt_prefix(&resp);
    conn_send(c, resp.data, resp.len);
    iec_buf_free(&resp);
    close_conn(server, c);
    hit = 1;
    if (conn_id) break;
  }
  iec_model_unlock(server->model);
  srv_unlock(server);
  if (conn_id && !hit) return IEC_FAIL(IEC_ERR_NOT_FOUND, "no such association");
  return IEC_OK;
}

/* 监听 TCP。bind_ip 支持 IPv4、IPv6 和主机名；port 为 0 时由系统分配。
   server 服务端句柄；bind_ip 绑定地址；port 端口，0 系统分配。 */
int iec_server_listen(IecServer *server, const char *bind_ip, uint16_t port) {
  if (!server) return IEC_FAIL(IEC_ERR_ARG, "server is null");
  srv_lock(server);
  if (iec_sock_listen_host(bind_ip, port, &server->listen_fd, &server->port) != 0) {
    srv_unlock(server);
    return IEC_FAIL(IEC_ERR_IO, "bind %s:%u", bind_ip && bind_ip[0] ? bind_ip : "127.0.0.1", (unsigned)port);
  }
  IEC_INFO("listen %s:%u", bind_ip && bind_ip[0] ? bind_ip : "127.0.0.1", (unsigned)server->port);
  if (server->nonblock) iec_sock_set_nonblock(server->listen_fd, 1);
  srv_unlock(server);
  return IEC_OK;
}

/* 打开或关闭非阻塞收包。缺省关闭。TLS 握手仍等到完成，握手后也可非阻塞收包。
   server 服务端句柄；on 非 0 打开。 */
int iec_server_set_nonblock(IecServer *server, int on) {
  int i;
  if (!server) return IEC_ERR_ARG;
  srv_lock(server);
  server->nonblock = on ? 1 : 0;
  if (server->listen_fd != IEC_SOCK_NONE) iec_sock_set_nonblock(server->listen_fd, server->nonblock);
  for (i = 0; i < server->max_conn; i++) {
    IecConn *c = &server->conns[i];
    if (c->fd == IEC_SOCK_NONE) continue;
    c->nb = server->nonblock;
    iec_sock_set_nonblock(c->fd, c->nb);
  }
  srv_unlock(server);
  return IEC_OK;
}

/* 服务端是否按非阻塞收包。 */
int iec_server_nonblock(const IecServer *server) {
  int on;
  if (!server) return 0;
  srv_lock((IecServer *)server);
  on = server->nonblock;
  srv_unlock((IecServer *)server);
  return on;
}

/* 实际监听端口。 */
uint16_t iec_server_port(const IecServer *server) {
  uint16_t port;
  if (!server) return 0;
  srv_lock((IecServer *)server);
  port = server->port;
  srv_unlock((IecServer *)server);
  return port;
}

/* 当前已接受的连接数。
   server 服务端句柄。 */
int iec_server_conn_count(const IecServer *server) {
  int i, n = 0;
  if (!server) return 0;
  srv_lock((IecServer *)server);
  for (i = 0; i < IEC_MMS_ASSOC_MAX; i++)
    if (server->conns[i].fd != IEC_SOCK_NONE) n++;
  srv_unlock((IecServer *)server);
  return n;
}

/* 同时接受的 MMS 连接上限。
   server 服务端句柄；n 槽位数。 */
int iec_server_set_max_conn(IecServer *server, int n) {
  if (!server) return IEC_ERR_ARG;
  srv_lock(server);
  if (n < 1) n = 1;
  if (n > IEC_MMS_ASSOC_MAX) n = IEC_MMS_ASSOC_MAX;
  server->max_conn = n;
  srv_unlock(server);
  return IEC_OK;
}

/* 关联建立/拆除挂钩。fn 为 NULL 取消。
   server 服务端句柄；fn 回调；user 传给回调。 */
void iec_server_set_assoc_hook(IecServer *server, IecAssocFn fn, void *user) {
  if (!server) return;
  srv_lock(server);
  server->assoc_fn = fn;
  server->assoc_user = user;
  srv_unlock(server);
}

/* TCP keepalive。idle_s 为 0 关闭。
   server；idle_s 空闲秒；interval_s 间隔秒；cnt 探测次数。 */
int iec_server_set_keepalive(IecServer *server, int idle_s, int interval_s, int cnt) {
  if (!server) return IEC_ERR_ARG;
  srv_lock(server);
  server->ka_idle = idle_s;
  server->ka_intvl = interval_s;
  server->ka_cnt = cnt;
  srv_unlock(server);
  return IEC_OK;
}

/* 接受连接前做 TLS。Windows 用 Schannel 自签；Linux 需要 OpenSSL 和 PEM。
   server；cert_file PEM 证书；key_file PEM 私钥。Windows 上路径可占位。 */
int iec_server_set_tls(IecServer *server, const char *cert_file, const char *key_file) {
  int rc;
  if (!server || !cert_file || !key_file) return IEC_ERR_ARG;
  srv_lock(server);
#if defined(_WIN32) || defined(IEC_HAS_OPENSSL)
  if (iec_copy_str_fit(server->tls_cert, sizeof(server->tls_cert), cert_file) != 0) rc = IEC_ERR_ARG;
  else if (iec_copy_str_fit(server->tls_key, sizeof(server->tls_key), key_file) != 0) rc = IEC_ERR_ARG;
  else rc = IEC_OK;
#else
  rc = IEC_ERR_STATE;
#endif
  srv_unlock(server);
  return rc;
}

/* 双向 TLS：握手时要客户端证书。ca_file 可空，空则走系统库；本进程自签环回仍放行。
   server；ca_file PEM 信任锚，可空。须先 iec_server_set_tls。 */
int iec_server_set_tls_ca(IecServer *server, const char *ca_file) {
  int rc;
  if (!server) return IEC_ERR_ARG;
  srv_lock(server);
#if defined(_WIN32) || defined(IEC_HAS_OPENSSL)
  if (iec_copy_str_fit(server->tls_ca, sizeof(server->tls_ca), ca_file ? ca_file : "") != 0) rc = IEC_ERR_ARG;
  else {
    server->tls_require_peer = 1;
    rc = IEC_OK;
  }
#else
  (void)ca_file;
  rc = IEC_ERR_STATE;
#endif
  srv_unlock(server);
  return rc;
}

/* ACSE 口令。空串表示不要求。
   server；password 口令。 */
int iec_server_set_password(IecServer *server, const char *password) {
  int rc;
  if (!server) return IEC_ERR_ARG;
  srv_lock(server);
  if (password && password[0] && !iec_vis_charset_ok((const uint8_t *)password, strlen(password)))
    rc = IEC_ERR_ARG; /* ACSE 口令只能 ISO 646 可打印 */
  else if (iec_copy_str_fit(server->password, sizeof(server->password), password ? password : "") != 0) rc = IEC_ERR_ARG;
  else rc = IEC_OK;
  srv_unlock(server);
  return rc;
}

/* 服务端 COTP CC / AARE 用的选择子，写在模型 osi 上。空指针这一项不改。
   server 服务端；tsel/ssel/psel 十六进制；ap_title 对象标识；ae_qual AE-qualifier。 */
int iec_server_set_osi(IecServer *server, const char *tsel, const char *ssel, const char *psel, const char *ap_title,
                       int ae_qual) {
  int rc;
  if (!server || !server->model) return IEC_ERR_ARG;
  srv_lock(server);
  rc = iec_osi_addr_set(&server->model->osi, tsel, ssel, psel, ap_title, ae_qual) == 0 ? IEC_OK : IEC_ERR;
  srv_unlock(server);
  return rc;
}

/* 让轮询循环退出。用原子写，ARM 上对方线程能看见。
   server 服务端句柄。 */
void iec_server_request_stop(IecServer *server) {
  if (server) atomic_store(&server->running, 0);
}
/* 服务端是否还在运行。
   server 服务端句柄。 */
int iec_server_running(const IecServer *server) {
  /* 去掉 const 再读原子变量，C11 的 atomic_load 不接受 const 指针。 */
  return server && atomic_load(&((IecServer *)server)->running);
}

/* 已关联的连接，每次最多发 8 条属于它的报告。
   server 服务端句柄；c 本对象。 */
static void flush_reports(IecServer *server, IecConn *c) {
  int i, sent = 0;
  if (!server->model || c->state != 3 || c->fd == IEC_SOCK_NONE) return;
  for (i = 0; i < server->model->nrcb && sent < 8; i++) {
    IecRcb *r = &server->model->rcbs[i];
    uint8_t body[IEC_MMS_RX_CAP];
    size_t n = 0;
    IecBuf dt;
    if (!r->enabled || r->owner != c->id || r->buf_len <= 0) continue;
    {
      int erc = iec_report_encode_mms(server->model, i, body, sizeof(body), &n);
      if (erc == IEC_ERR_STATE || erc == IEC_ERR_NOMEM) continue; /* BufTm 未到或内存不够，留下一条再试 */
      if (erc != IEC_OK) {
        /* 编不出的最旧一条丢掉，避免 BRCB 卡死；本轮继续扫后面的控制块。 */
        uint8_t id[8];
        IEC_ERROR("report encode %d failed %d", i, erc);
        if (iec_report_head_entry(server->model, i, id) == IEC_OK) iec_report_sync(server->model, i, id);
        continue;
      }
    }
    memset(&dt, 0, sizeof(dt));
    iec_osi_data(&dt, body, n);
    conn_send(c, dt.data, dt.len);
    iec_buf_free(&dt);
    sent++;
  }
}

/* select 一次。timeout_ms 是等待毫秒，0 只扫一遍。超时也会把待发报告推给已关联客户端。
   server 服务端句柄；timeout_ms 超时毫秒。 */
int iec_server_poll(IecServer *server, int timeout_ms) {
  fd_set r;
  struct timeval tv;
  IecSock maxfd;
  int i, ready;
  if (!server || !atomic_load(&server->running)) return IEC_ERR_STATE;
  srv_lock(server);
  if (!atomic_load(&server->running)) {
    srv_unlock(server);
    return IEC_ERR_STATE;
  }
  FD_ZERO(&r);
  FD_SET(OSFD(server->listen_fd), &r);
  maxfd = server->listen_fd;
  for (i = 0; i < server->max_conn; i++) {
    if (server->conns[i].fd == IEC_SOCK_NONE) continue;
    FD_SET(OSFD(server->conns[i].fd), &r);
#ifndef _WIN32
    if (server->conns[i].fd > maxfd) maxfd = server->conns[i].fd;
#endif
  }
  tv.tv_sec = timeout_ms / 1000;
  tv.tv_usec = (timeout_ms % 1000) * 1000;
  srv_unlock(server); /* select 等待期间不占服务端锁，abort 仍能进来 */
  ready = select((int)maxfd + 1, &r, NULL, NULL, &tv);
  if (ready < 0) return IEC_ERR_IO;
  srv_lock(server);
  if (!atomic_load(&server->running)) {
    srv_unlock(server);
    return IEC_ERR_STATE;
  }
  iec_model_lock(server->model); /* select 等待期间不占模型锁 */
  if (ready > 0 && FD_ISSET(OSFD(server->listen_fd), &r)) {
    struct sockaddr_storage sa;
    socklen_t slen = (socklen_t)sizeof(sa);
    IecSock fd = (IecSock)accept(OSFD(server->listen_fd), (struct sockaddr *)&sa, &slen);
    if (fd != IEC_SOCK_NONE) {
      iec_sock_set_nonblock(fd, 0); /* 监听口非阻塞时，accept 出来的套接字可能继承非阻塞；握手仍阻塞收满 */
      int slot = -1;
      for (i = 0; i < server->max_conn; i++) if (server->conns[i].fd == IEC_SOCK_NONE) {
  slot = i; break; }
      if (slot < 0) {
        IEC_WARN("connection table full, drop fd");
        iec_sock_close(fd);
      }
      else {
        iec_sock_tune(fd, server->ka_idle, server->ka_intvl, server->ka_cnt);
        server->conns[slot].tls = NULL;
        server->conns[slot].nb = 0;
        server->conns[slot].rx_n = 0;
        server->conns[slot].acc_n = 0;
        server->conns[slot].assembling = 0;
        if (server->tls_cert[0]) {
          int need_peer = server->tls_require_peer;
          if (server->model && server->model->auth && !(server->model->auth & IEC_AUTH_NONE) &&
              !(server->model->auth & (IEC_AUTH_PASSWORD | IEC_AUTH_WEAK)))
            need_peer = 1; /* SCL 只开证书/强认证时，TLS 必须带客户端证书 */
          server->conns[slot].tls =
              iec_tls_accept_peer(fd, server->tls_cert, server->tls_key, server->tls_ca, need_peer);
        }
        if (server->tls_cert[0] && !server->conns[slot].tls)
          iec_sock_close(fd);
        else {
          if (server->nonblock) {
            iec_sock_set_nonblock(fd, 1);
            server->conns[slot].nb = 1;
          }
          server->conns[slot].fd = fd;
          server->conns[slot].state = 1;
          {
            uint32_t id = server->next_id ? server->next_id : 1;
            int k, used;
            for (;;) {
              used = 0;
              for (k = 0; k < server->max_conn; k++)
                if (server->conns[k].fd != IEC_SOCK_NONE && server->conns[k].id == id) used = 1;
              if (!used) break;
              id++;
              if (!id) id = 1;
            }
            server->conns[slot].id = id;
            server->next_id = id + 1;
            if (!server->next_id) server->next_id = 1;
          }
          server->conns[slot].max_pdu = 65000;
          server->conns[slot].outstanding = IEC_MMS_OUTSTANDING_MAX;
          server->conns[slot].np = 0;
          server->conns[slot].last_ms = iec_mono_ms();
          server->conns[slot].peer_n = 0;
          memset(server->conns[slot].peer, 0, sizeof(server->conns[slot].peer));
          if (sa.ss_family == AF_INET && slen >= (socklen_t)sizeof(struct sockaddr_in)) {
            struct sockaddr_in *in4 = (struct sockaddr_in *)&sa;
            memcpy(server->conns[slot].peer, &in4->sin_addr, 4);
            server->conns[slot].peer_n = 4;
          }
#if defined(AF_INET6)
          else if (sa.ss_family == AF_INET6 && slen >= (socklen_t)sizeof(struct sockaddr_in6)) {
            struct sockaddr_in6 *in6 = (struct sockaddr_in6 *)&sa;
            memcpy(server->conns[slot].peer, &in6->sin6_addr, 16);
            server->conns[slot].peer_n = 16;
          }
#endif
        }
      }
    }
  }
  if (ready > 0) {
    for (i = 0; i < server->max_conn; i++) {
      uint8_t buf[IEC_MMS_RX_CAP];
      size_t n = 0;
      if (server->conns[i].fd == IEC_SOCK_NONE) continue;
      if (!FD_ISSET(OSFD(server->conns[i].fd), &r)) continue;
      {
        int rr = conn_recv_ready(&server->conns[i], buf, sizeof(buf), &n);
        if (rr == 1) continue; /* 非阻塞半截 TPKT，下一轮再收 */
        if (rr != 0) {
          close_conn(server, &server->conns[i]);
          continue;
        }
      }
      on_payload(server, &server->conns[i], buf + 4, n - 4);
      while (server->conns[i].fd != IEC_SOCK_NONE && conn_readable(&server->conns[i])) {
        int rr;
        n = 0;
        rr = conn_recv_ready(&server->conns[i], buf, sizeof(buf), &n);
        if (rr == 1) break;
        if (rr != 0) {
          close_conn(server, &server->conns[i]);
          break;
        }
        on_payload(server, &server->conns[i], buf + 4, n - 4);
      }
    }
  }
  if (server->model && server->model->srv_timeout) {
    uint32_t now = iec_mono_ms();
    uint32_t lim = server->model->srv_timeout * 1000u;
    for (i = 0; i < server->max_conn; i++) {
      IecConn *c = &server->conns[i];
      if (c->fd == IEC_SOCK_NONE || c->state < 2) continue;
      if (now - c->last_ms >= lim) close_conn(server, c); /* Server timeout 内没有载荷 */
    }
  }
  for (i = 0; i < server->max_conn; i++) drain_pend(server, &server->conns[i]);
  if (server->model) {
    for (;;) {
      IecBuf resp;
      uint32_t owner = 0;
      int k, hit = 0;
      memset(&resp, 0, sizeof(resp));
      if (iec_obtain_flush_one(server->model, &owner, &resp) != 1) {
        iec_buf_free(&resp);
        break;
      }
      for (k = 0; k < server->max_conn; k++) {
        if (server->conns[k].fd != IEC_SOCK_NONE && server->conns[k].id == owner && server->conns[k].state == 3) {
          send_mms_resp(server, &server->conns[k], &resp);
          hit = 1;
          break;
        }
      }
      iec_buf_free(&resp);
      if (!hit && server->model->obtain_owner == owner) {
        server->model->obtain_phase = 0;
        server->model->obtain_owner = 0;
        free(server->model->obtain_buf);
        server->model->obtain_buf = NULL;
        server->model->obtain_n = 0;
      }
    }
  }
  /* 完整性周期和 GOOSE 重传跟轮询走，不另开线程。 */
  iec_runtime_tick(server->model, iec_mono_ms());
  flush_ctl_note(server); /* TimeActivatedOperate 到点后的 LastApplError / CommandTermination */
  for (i = 0; i < server->max_conn; i++) flush_reports(server, &server->conns[i]);
  iec_model_unlock(server->model);
  srv_unlock(server);
  return IEC_OK;
}
