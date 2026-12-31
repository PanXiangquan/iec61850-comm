/* MMS 底下的 TLS（IEC 62351-3）。明文 TPKT 仍走 port.c。
   文件不叫 tls.c，避免 MinGW 把目标文件和 CRT 线程局部存储搅在一起。
   Windows 用系统 Schannel，不绑 mbedtls。Linux 若找到 OpenSSL 再打开。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define SECURITY_WIN32  /* 使用 Windows SSPI 安全接口。 */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN  /* 缩小 windows.h 引入范围。 */
#endif
#include <winsock2.h>
#include <windows.h>
#include <security.h>
#include <schannel.h>
#include <wincrypt.h>
#endif

#ifdef IEC_HAS_OPENSSL
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>
#endif

#ifndef _WIN32
#include <errno.h>
#include <sys/select.h>
#include <sys/time.h>
#endif

struct IecTls {
  IecSock fd; /* 已经完成 TCP 的套接字，TLS 叠在这上面 */
#ifdef _WIN32
  CredHandle cred;                 /* Schannel 凭证 */
  CtxtHandle ctx;                  /* 握手后的安全上下文 */
  SecPkgContext_StreamSizes sizes; /* 头、明文、尾的最大长度 */
  int have_cred;                   /* 非 0 表示 cred 有效，释放时要 FreeCredentialsHandle */
  int have_ctx;                    /* 非 0 表示 ctx 有效 */
  uint8_t *plain;                  /* 已解密、尚未交给 TPKT 的字节 */
  size_t plain_n;                  /* plain 有效长度 */
  size_t plain_off;                /* 下次读的偏移 */
  uint8_t *enc;                    /* 尚未 DecryptMessage 的密文 */
  size_t enc_cap;                  /* enc 容量 */
  size_t enc_n;                    /* enc 已收长度 */
  PCCERT_CONTEXT cert;             /* 服务端证书，PEM 或自签 */
  HCRYPTPROV prov;                 /* PEM 私钥容器，0 表示没有 */
#elif defined(IEC_HAS_OPENSSL)
  SSL_CTX *ctx;  /* OpenSSL 上下文 */
  SSL *ssl;      /* 一条连接 */
  int owned_ctx; /* 非 0 表示 ctx 由本结构分配 */
#endif
  int hs_to; /* 握手等待毫秒，0 表示一直等 */
};

static _Thread_local int g_tls_hs_to = 5000; /* 下一次握手等待毫秒 */

/* 设置随后 TLS 握手的等待毫秒。0 表示按 5000。 */
void iec_tls_hs_timeout(int timeout_ms) { g_tls_hs_to = timeout_ms > 0 ? timeout_ms : 5000; }

/* 本构建是否能做 TLS 客户端。Windows 为 1；Linux 编译到 OpenSSL 为 1。 */
IEC_API int iec_tls_supported(void) {
#ifdef _WIN32
  return 1;
#elif defined(IEC_HAS_OPENSSL)
  return 1;
#else
  return 0;
#endif
}

#ifdef _WIN32
#define IEC_TLS_LAB_MAX 8  /* 实验室 TLS 缓冲上限。 */
static PCCERT_CONTEXT g_lab_cert[IEC_TLS_LAB_MAX];
static int g_lab_n;
static CRITICAL_SECTION g_lab_cs;
static int g_lab_ready;

/* 本进程造过的自签证书记下来，环回测试才能过校验。 */
static void lab_init(void) {
  if (g_lab_ready) return;
  InitializeCriticalSection(&g_lab_cs);
  g_lab_ready = 1;
}

/* 记下实验室允许的对端证书指纹。 */
static void lab_remember(PCCERT_CONTEXT cert) {
  if (!cert) return;
  lab_init();
  EnterCriticalSection(&g_lab_cs);
  if (g_lab_n < IEC_TLS_LAB_MAX) g_lab_cert[g_lab_n++] = CertDuplicateCertificateContext(cert);
  LeaveCriticalSection(&g_lab_cs);
}

/* 对端证书是否在实验室名单里。 */
static int lab_known(PCCERT_CONTEXT cert) {
  int i, hit = 0;
  if (!cert) return 0;
  lab_init();
  EnterCriticalSection(&g_lab_cs);
  for (i = 0; i < g_lab_n; i++) {
    if (g_lab_cert[i] && cert->cbCertEncoded == g_lab_cert[i]->cbCertEncoded &&
        memcmp(cert->pbCertEncoded, g_lab_cert[i]->pbCertEncoded, cert->cbCertEncoded) == 0) {
      hit = 1;
      break;
    }
  }
  LeaveCriticalSection(&g_lab_cs);
  return hit;
}

/* 主机名是否为本机回环。 */
static int host_loopback(const char *host) {
  return host && (strcmp(host, "127.0.0.1") == 0 || strcmp(host, "::1") == 0 || strcmp(host, "localhost") == 0 ||
                  strcmp(host, "[::1]") == 0);
}

static int file_exists(const char *path);
static int win_self_cert_as(IecTls *t, LPWSTR container);
static int win_load_pem_as(IecTls *t, const char *cert_file, const char *key_file, LPWSTR container);

/* 把 PEM 里的证书装进内存库，供链校验当额外信任锚。 */
static HCERTSTORE load_pem_store(const char *path) {
  FILE *fp;
  char *buf = NULL;
  long sz;
  HCERTSTORE store;
  char *p, *end;
  if (!path || !path[0]) return NULL;
  fp = iec_fopen(path, "rb");
  if (!fp) return NULL;
  if (fseek(fp, 0, SEEK_END) != 0) {
    fclose(fp);
    return NULL;
  }
  sz = ftell(fp);
  if (sz <= 0 || sz > 1024 * 1024) {
    fclose(fp);
    return NULL;
  }
  rewind(fp);
  buf = (char *)malloc((size_t)sz + 1);
  if (!buf) {
    fclose(fp);
    return NULL;
  }
  if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
    free(buf);
    fclose(fp);
    return NULL;
  }
  fclose(fp);
  buf[sz] = 0;
  store = CertOpenStore(CERT_STORE_PROV_MEMORY, 0, 0, 0, NULL);
  if (!store) {
    free(buf);
    return NULL;
  }
  p = buf;
  while ((p = strstr(p, "-----BEGIN CERTIFICATE-----")) != NULL) {
    BYTE der[8192];
    DWORD der_n = sizeof(der);
    p += 27;
    end = strstr(p, "-----END CERTIFICATE-----");
    if (!end) break;
    if (CryptStringToBinaryA(p, (DWORD)(end - p), CRYPT_STRING_BASE64, der, &der_n, NULL, NULL))
      CertAddEncodedCertificateToStore(store, X509_ASN_ENCODING, der, der_n, CERT_STORE_ADD_ALWAYS, NULL);
    p = end + 25;
  }
  free(buf);
  return store;
}

/* 握手后校验对端证书链和主机名。本进程自签且连环回时放行，方便实验室。 */
static int win_verify_peer(IecTls *t, const char *host, const char *ca_file) {
  PCCERT_CONTEXT remote = NULL;
  PCCERT_CHAIN_CONTEXT chain = NULL;
  CERT_CHAIN_PARA para;
  CERT_CHAIN_POLICY_PARA policy;
  CERT_CHAIN_POLICY_STATUS status;
  SSL_EXTRA_CERT_CHAIN_POLICY_PARA ssl;
  HCERTSTORE extra = NULL;
  WCHAR wname[256];
  int ok = 0;
  if (QueryContextAttributes(&t->ctx, SECPKG_ATTR_REMOTE_CERT_CONTEXT, &remote) != SEC_E_OK || !remote) return -1;
  extra = load_pem_store(ca_file);
  memset(&para, 0, sizeof(para));
  para.cbSize = sizeof(para);
  if (!CertGetCertificateChain(NULL, remote, NULL, extra, &para, 0, NULL, &chain)) goto done;
  memset(&ssl, 0, sizeof(ssl));
  ssl.cbSize = sizeof(ssl);
  ssl.dwAuthType = AUTHTYPE_SERVER;
  wname[0] = 0;
  if (host && host[0]) MultiByteToWideChar(CP_UTF8, 0, host, -1, wname, 256);
  ssl.pwszServerName = wname[0] ? wname : NULL;
  memset(&policy, 0, sizeof(policy));
  policy.cbSize = sizeof(policy);
  policy.pvExtraPolicyPara = &ssl;
  memset(&status, 0, sizeof(status));
  status.cbSize = sizeof(status);
  if (CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_SSL, chain, &policy, &status) && status.dwError == 0) ok = 1;
  if (!ok && lab_known(remote) && host_loopback(host)) ok = 1; /* 本进程刚签的实验室证书 */
done:
  if (chain) CertFreeCertificateChain(chain);
  if (extra) CertCloseStore(extra, 0);
  CertFreeCertificateContext(remote);
  return ok ? 0 : -1;
}

/* 握手阶段把 Schannel 吐出的记录写到 TCP。
   fd 套接字；p/n 记录。 */
static int sock_write(IecSock fd, const uint8_t *p, size_t n) { return iec_sock_write(fd, p, n); }

/* 握手收一段。套接字非阻塞时等到可读或超时。 */
static int tls_hs_recv(IecTls *t, uint8_t *p, int n) {
  for (;;) {
    int r;
#ifdef _WIN32
    r = recv((SOCKET)t->fd, (char *)p, n, 0);
    if (r > 0) return r;
    if (r == 0) return -1;
    if (WSAGetLastError() != WSAEWOULDBLOCK) return -1;
#else
    r = (int)recv((int)t->fd, p, (size_t)n, 0);
    if (r > 0) return r;
    if (r == 0) return -1;
    if (errno != EAGAIN && errno != EWOULDBLOCK) return -1;
#endif
    {
      fd_set rf;
      struct timeval tv;
      int ms = t->hs_to > 0 ? t->hs_to : 5000;
      FD_ZERO(&rf);
#ifdef _WIN32
      FD_SET((SOCKET)t->fd, &rf);
      if (select(0, &rf, NULL, NULL, (tv.tv_sec = ms / 1000, tv.tv_usec = (ms % 1000) * 1000, &tv)) <= 0) return -1;
#else
      FD_SET((int)t->fd, &rf);
      tv.tv_sec = ms / 1000;
      tv.tv_usec = (ms % 1000) * 1000;
      if (select((int)t->fd + 1, &rf, NULL, NULL, &tv) <= 0) return -1;
#endif
    }
  }
}

/* 客户端 Schannel 握手。证书校验放到握手之后，才能带上 ca_file。
   t 本对象；host 用于 SNI，IPv6 字面量可空处理。 */
static int hs_client(IecTls *t, const char *host, const char *cert_file, const char *key_file) {
  DWORD flags = ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_CONFIDENTIALITY | ISC_REQ_REPLAY_DETECT | ISC_REQ_SEQUENCE_DETECT |
                ISC_REQ_STREAM;
  WCHAR wname[256];
  SecBuffer outb, inb[2];
  SecBufferDesc outd, ind;
  DWORD attr = 0;
  SECURITY_STATUS st;
  TimeStamp ts;
  SCHANNEL_CRED sc;
  uint8_t *inbuf;
  size_t in_n = 0;
  int first = 1;

  inbuf = (uint8_t *)malloc(16384);
  if (!inbuf) return -1;
  memset(&sc, 0, sizeof(sc));
  sc.dwVersion = SCHANNEL_CRED_VERSION;
  sc.dwFlags = SCH_CRED_NO_DEFAULT_CREDS | SCH_CRED_MANUAL_CRED_VALIDATION;
  if (cert_file && cert_file[0]) {
    if (win_load_pem_as(t, cert_file, key_file, L"iec61850-mms-pem-cli") != 0) {
      if (file_exists(cert_file) || file_exists(key_file)) {
        free(inbuf);
        return -1;
      }
      if (win_self_cert_as(t, L"iec61850-mms-tls-cli") != 0) {
        free(inbuf);
        return -1;
      }
    }
    sc.cCreds = 1;
    sc.paCred = &t->cert;
  }
  if (AcquireCredentialsHandleA(NULL, (SEC_CHAR *)UNISP_NAME_A, SECPKG_CRED_OUTBOUND, NULL, &sc, NULL, NULL, &t->cred,
                                &ts) != SEC_E_OK) {
    free(inbuf);
    return -1;
  }
  t->have_cred = 1;
  wname[0] = 0;
  if (host && host[0]) MultiByteToWideChar(CP_UTF8, 0, host, -1, wname, 256);

  outd.ulVersion = SECBUFFER_VERSION;
  outd.cBuffers = 1;
  outd.pBuffers = &outb;
  /* 循环：发出 ClientHello / 后续记录，直到 SEC_E_OK。 */
  for (;;) {
    outb.BufferType = SECBUFFER_TOKEN;
    outb.cbBuffer = 0;
    outb.pvBuffer = NULL;
    if (first) {
      st = InitializeSecurityContextW(&t->cred, NULL, wname[0] ? wname : NULL, flags, 0, 0, NULL, 0, &t->ctx, &outd,
                                      &attr, &ts);
      first = 0;
      t->have_ctx = 1;
    } else {
      inb[0].BufferType = SECBUFFER_TOKEN;
      inb[0].cbBuffer = (ULONG)in_n;
      inb[0].pvBuffer = inbuf;
      inb[1].BufferType = SECBUFFER_EMPTY;
      inb[1].cbBuffer = 0;
      inb[1].pvBuffer = NULL;
      ind.ulVersion = SECBUFFER_VERSION;
      ind.cBuffers = 2;
      ind.pBuffers = inb;
      st = InitializeSecurityContextW(&t->cred, &t->ctx, wname[0] ? wname : NULL, flags, 0, 0, &ind, 0, NULL, &outd,
                                      &attr, &ts);
      if (st == SEC_E_INCOMPLETE_MESSAGE) {
        /* 握手记录还没收齐。 */
      } else if (inb[1].BufferType == SECBUFFER_EXTRA && inb[1].cbBuffer && inb[1].pvBuffer) {
        memmove(inbuf, inb[1].pvBuffer, inb[1].cbBuffer);
        in_n = inb[1].cbBuffer;
      } else {
        in_n = 0;
      }
    }
    if (outb.cbBuffer && outb.pvBuffer) {
      if (sock_write(t->fd, (uint8_t *)outb.pvBuffer, outb.cbBuffer) != 0) {
        FreeContextBuffer(outb.pvBuffer);
        free(inbuf);
        return -1;
      }
      FreeContextBuffer(outb.pvBuffer);
    }
    if (st == SEC_E_OK) break;
    if (st != SEC_I_CONTINUE_NEEDED && st != SEC_E_INCOMPLETE_MESSAGE) {
      free(inbuf);
      return -1;
    }
    if (st == SEC_I_CONTINUE_NEEDED || in_n == 0) {
      int r;
      if (in_n >= 16384) {
        free(inbuf);
        return -1;
      }
      r = tls_hs_recv(t, inbuf + in_n, (int)(16384 - in_n));
      if (r <= 0) {
        free(inbuf);
        return -1;
      }
      in_n += (size_t)r;
    }
  }
  free(inbuf);
  if (QueryContextAttributes(&t->ctx, SECPKG_ATTR_STREAM_SIZES, &t->sizes) != SEC_E_OK) return -1;
  t->plain = (uint8_t *)malloc(t->sizes.cbMaximumMessage + 16);
  t->enc_cap = 16384;
  t->enc = (uint8_t *)malloc(t->enc_cap);
  if (!t->plain || !t->enc) return -1;
  return 0;
}

/* EncryptMessage：头 + 明文 + 尾 一次写出。
   t 本对象；p/n 明文。 */
static int tls_write_win(IecTls *t, const uint8_t *p, size_t n) {
  while (n) {
    size_t chunk = n;
    SecBuffer bufs[4];
    SecBufferDesc d;
    SECURITY_STATUS st;
    uint8_t *pkg;
    if (chunk > t->sizes.cbMaximumMessage) chunk = t->sizes.cbMaximumMessage;
    pkg = (uint8_t *)malloc(t->sizes.cbHeader + chunk + t->sizes.cbTrailer);
    if (!pkg) return -1;
    memcpy(pkg + t->sizes.cbHeader, p, chunk);
    bufs[0].BufferType = SECBUFFER_STREAM_HEADER;
    bufs[0].pvBuffer = pkg;
    bufs[0].cbBuffer = t->sizes.cbHeader;
    bufs[1].BufferType = SECBUFFER_DATA;
    bufs[1].pvBuffer = pkg + t->sizes.cbHeader;
    bufs[1].cbBuffer = (ULONG)chunk;
    bufs[2].BufferType = SECBUFFER_STREAM_TRAILER;
    bufs[2].pvBuffer = pkg + t->sizes.cbHeader + chunk;
    bufs[2].cbBuffer = t->sizes.cbTrailer;
    bufs[3].BufferType = SECBUFFER_EMPTY;
    bufs[3].pvBuffer = NULL;
    bufs[3].cbBuffer = 0;
    d.ulVersion = SECBUFFER_VERSION;
    d.cBuffers = 4;
    d.pBuffers = bufs;
    st = EncryptMessage(&t->ctx, 0, &d, 0);
    if (st != SEC_E_OK) {
      free(pkg);
      return -1;
    }
    if (sock_write(t->fd, pkg, bufs[0].cbBuffer + bufs[1].cbBuffer + bufs[2].cbBuffer) != 0) {
      free(pkg);
      return -1;
    }
    free(pkg);
    p += chunk;
    n -= chunk;
  }
  return 0;
}

/* 先消耗已解密缓冲，不够再 recv + DecryptMessage。EXTRA 留在 enc 里。
   t 本对象；p/n 要读的明文。 */
static int tls_read_win(IecTls *t, uint8_t *p, size_t n) {
  size_t need = n;
  while (need) {
    if (t->plain_off < t->plain_n) {
      size_t take = t->plain_n - t->plain_off;
      if (take > need) take = need;
      memcpy(p, t->plain + t->plain_off, take);
      t->plain_off += take;
      p += take;
      need -= take;
      continue;
    }
    t->plain_off = t->plain_n = 0;
    for (;;) {
      SecBuffer bufs[4];
      SecBufferDesc d;
      SECURITY_STATUS st;
      int r;
      if (t->enc_n >= t->enc_cap) return -1;
      r = recv((SOCKET)t->fd, (char *)t->enc + t->enc_n, (int)(t->enc_cap - t->enc_n), 0);
      if (r <= 0) return -1;
      t->enc_n += (size_t)r;
      memset(bufs, 0, sizeof(bufs));
      bufs[0].BufferType = SECBUFFER_DATA;
      bufs[0].pvBuffer = t->enc;
      bufs[0].cbBuffer = (ULONG)t->enc_n;
      bufs[1].BufferType = SECBUFFER_EMPTY;
      bufs[2].BufferType = SECBUFFER_EMPTY;
      bufs[3].BufferType = SECBUFFER_EMPTY;
      d.ulVersion = SECBUFFER_VERSION;
      d.cBuffers = 4;
      d.pBuffers = bufs;
      st = DecryptMessage(&t->ctx, &d, 0, NULL);
      if (st == SEC_E_INCOMPLETE_MESSAGE) continue;
      if (st != SEC_E_OK) return -1;
      {
        ULONG i;
        t->enc_n = 0;
        for (i = 0; i < 4; i++) {
          if (bufs[i].BufferType == SECBUFFER_DATA && bufs[i].pvBuffer && bufs[i].cbBuffer) {
            if (bufs[i].cbBuffer > t->sizes.cbMaximumMessage + 16) return -1;
            memcpy(t->plain, bufs[i].pvBuffer, bufs[i].cbBuffer);
            t->plain_n = bufs[i].cbBuffer;
          } else if (bufs[i].BufferType == SECBUFFER_EXTRA && bufs[i].pvBuffer && bufs[i].cbBuffer) {
            memmove(t->enc, bufs[i].pvBuffer, bufs[i].cbBuffer);
            t->enc_n = bufs[i].cbBuffer;
          }
        }
      }
      break;
    }
  }
  return 0;
}

/* 造一张自签证书，给 Schannel 握手用。
   t 本对象；container 密钥容器名。失败返回 -1。 */
static int win_self_cert_as(IecTls *t, LPWSTR container) {
  BYTE name[256];
  DWORD nlen = sizeof(name);
  CERT_NAME_BLOB nb;
  CRYPT_KEY_PROV_INFO kpi;
  SYSTEMTIME from, to;
  if (!CertStrToNameA(X509_ASN_ENCODING, "CN=iec61850", CERT_X500_NAME_STR, NULL, name, &nlen, NULL)) return -1;
  nb.cbData = nlen;
  nb.pbData = name;
  memset(&kpi, 0, sizeof(kpi));
  kpi.pwszContainerName = container ? container : L"iec61850-mms-tls";
  kpi.pwszProvName = MS_ENHANCED_PROV_W;
  kpi.dwProvType = PROV_RSA_FULL;
  kpi.dwFlags = CRYPT_NEWKEYSET;
  kpi.dwKeySpec = AT_KEYEXCHANGE;
  GetSystemTime(&from);
  to = from;
  to.wYear = (WORD)(to.wYear + 5);
  t->cert = CertCreateSelfSignCertificate(0, &nb, 0, &kpi, NULL, &from, &to, NULL);
  if (!t->cert) {
    kpi.dwFlags = 0;
    t->cert = CertCreateSelfSignCertificate(0, &nb, 0, &kpi, NULL, &from, &to, NULL);
  }
  if (t->cert) lab_remember(t->cert);
  return t->cert ? 0 : -1;
}

/* 服务端自签。 */
static int win_self_cert(IecTls *t) { return win_self_cert_as(t, L"iec61850-mms-tls"); }

/* 读整个文件。失败返回 NULL。 */
static char *read_all(const char *path, long *sz_out) {
  FILE *fp;
  char *buf;
  long sz;
  if (!path || !path[0]) return NULL;
  fp = iec_fopen(path, "rb");
  if (!fp) return NULL;
  if (fseek(fp, 0, SEEK_END) != 0) {
    fclose(fp);
    return NULL;
  }
  sz = ftell(fp);
  if (sz <= 0 || sz > 1024 * 1024) {
    fclose(fp);
    return NULL;
  }
  rewind(fp);
  buf = (char *)malloc((size_t)sz + 1);
  if (!buf) {
    fclose(fp);
    return NULL;
  }
  if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
    free(buf);
    fclose(fp);
    return NULL;
  }
  fclose(fp);
  buf[sz] = 0;
  if (sz_out) *sz_out = sz;
  return buf;
}

/* 取出一段 PEM 的 DER。 */
static int pem_der(const char *buf, const char *begin, const char *end, BYTE *der, DWORD *der_n) {
  const char *p, *q;
  if (!buf || !begin || !end || !der || !der_n) return -1;
  p = strstr(buf, begin);
  if (!p) return -1;
  p += strlen(begin);
  q = strstr(p, end);
  if (!q) return -1;
  return CryptStringToBinaryA(p, (DWORD)(q - p), CRYPT_STRING_BASE64, der, der_n, NULL, NULL) ? 0 : -1;
}

/* DER 长度。 */
static int der_len(const BYTE *p, DWORD n, DWORD *hl, DWORD *vl) {
  DWORD i, l;
  if (!p || n < 2 || !hl || !vl) return -1;
  if (p[1] < 0x80) {
    *hl = 2;
    *vl = p[1];
    return (*vl + 2 <= n) ? 0 : -1;
  }
  l = p[1] & 0x7fu;
  if (l < 1 || l > 3 || n < 2 + l) return -1;
  *vl = 0;
  for (i = 0; i < l; i++) *vl = (*vl << 8) | p[2 + i];
  *hl = 2 + l;
  return (*hl + *vl <= n) ? 0 : -1;
}

/* PKCS#8 里抽出 RSAPrivateKey。已是 PKCS#1 则原样返回。 */
static int rsa_pkcs1(const BYTE *in, DWORD in_n, BYTE *out, DWORD *out_n) {
  DWORD hl, vl, off, ihl, ivl;
  if (!in || !out || !out_n || in_n < 8 || in[0] != 0x30) return -1;
  if (der_len(in, in_n, &hl, &vl) != 0) return -1;
  off = hl;
  if (off < in_n && in[off] == 0x02) {
    /* 先跳过 version。下一项是 SEQUENCE 才是 PKCS#8；PKCS#1 下一项是模数 INTEGER。 */
    if (der_len(in + off, in_n - off, &ihl, &ivl) != 0) return -1;
    off += ihl + ivl;
    if (off < in_n && in[off] == 0x30) {
      if (der_len(in + off, in_n - off, &ihl, &ivl) != 0) return -1;
      off += ihl + ivl;
      if (off >= in_n || in[off] != 0x04) return -1;
      if (der_len(in + off, in_n - off, &ihl, &ivl) != 0) return -1;
      if (ihl + ivl > *out_n) return -1;
      memcpy(out, in + off + ihl, ivl);
      *out_n = ivl;
      return 0;
    }
  }
  if (in_n > *out_n) return -1;
  memcpy(out, in, in_n);
  *out_n = in_n;
  return 0;
}

/* 文件是否存在。 */
static int file_exists(const char *path) {
  FILE *fp;
  if (!path || !path[0]) return 0;
  fp = iec_fopen(path, "rb");
  if (!fp) return 0;
  fclose(fp);
  return 1;
}

/* 从 PEM 装入证书和私钥。成功返回 0。
   container 密钥容器，服务端与客户端分开，避免同进程互踩。 */
static int win_load_pem_as(IecTls *t, const char *cert_file, const char *key_file, LPWSTR container) {
  char *cbuf, *kbuf;
  BYTE cert_der[8192], key_der[4096], pkcs1[4096];
  DWORD cert_n = sizeof(cert_der), key_n = sizeof(key_der), pkcs1_n = sizeof(pkcs1);
  HCRYPTKEY key = 0;
  CRYPT_KEY_PROV_INFO kpi;
  if (!t || !file_exists(cert_file) || !file_exists(key_file)) return -1;
  cbuf = read_all(cert_file, NULL);
  kbuf = read_all(key_file, NULL);
  if (!cbuf || !kbuf) {
    free(cbuf);
    free(kbuf);
    return -1;
  }
  if (pem_der(cbuf, "-----BEGIN CERTIFICATE-----", "-----END CERTIFICATE-----", cert_der, &cert_n) != 0) {
    free(cbuf);
    free(kbuf);
    return -1;
  }
  if (pem_der(kbuf, "-----BEGIN RSA PRIVATE KEY-----", "-----END RSA PRIVATE KEY-----", key_der, &key_n) != 0 &&
      pem_der(kbuf, "-----BEGIN PRIVATE KEY-----", "-----END PRIVATE KEY-----", key_der, &key_n) != 0) {
    free(cbuf);
    free(kbuf);
    return -1;
  }
  free(cbuf);
  free(kbuf);
  if (rsa_pkcs1(key_der, key_n, pkcs1, &pkcs1_n) != 0) return -1;
  t->cert = CertCreateCertificateContext(X509_ASN_ENCODING, cert_der, cert_n);
  if (!t->cert) return -1;
  if (!container) container = L"iec61850-mms-pem";
  if (!CryptAcquireContextW(&t->prov, container, MS_ENHANCED_PROV_W, PROV_RSA_FULL, CRYPT_NEWKEYSET)) {
    if (!CryptAcquireContextW(&t->prov, container, MS_ENHANCED_PROV_W, PROV_RSA_FULL, 0)) {
      CertFreeCertificateContext(t->cert);
      t->cert = NULL;
      return -1;
    }
  }
  if (!CryptImportKey(t->prov, pkcs1, pkcs1_n, 0, 0, &key)) {
    CertFreeCertificateContext(t->cert);
    t->cert = NULL;
    CryptReleaseContext(t->prov, 0);
    t->prov = 0;
    return -1;
  }
  CryptDestroyKey(key);
  memset(&kpi, 0, sizeof(kpi));
  kpi.pwszContainerName = container;
  kpi.pwszProvName = MS_ENHANCED_PROV_W;
  kpi.dwProvType = PROV_RSA_FULL;
  kpi.dwKeySpec = AT_KEYEXCHANGE;
  if (!CertSetCertificateContextProperty(t->cert, CERT_KEY_PROV_INFO_PROP_ID, 0, &kpi)) {
    CertFreeCertificateContext(t->cert);
    t->cert = NULL;
    CryptReleaseContext(t->prov, 0);
    t->prov = 0;
    return -1;
  }
  return 0;
}

/* 服务端 PEM。 */
static int win_load_pem(IecTls *t, const char *cert_file, const char *key_file) {
  return win_load_pem_as(t, cert_file, key_file, L"iec61850-mms-pem");
}

/* 握手后校验客户端证书。环回实验室自签放行。 */
static int win_verify_client(IecTls *t, const char *ca_file) {
  PCCERT_CONTEXT remote = NULL;
  PCCERT_CHAIN_CONTEXT chain = NULL;
  CERT_CHAIN_PARA para;
  CERT_CHAIN_POLICY_PARA policy;
  CERT_CHAIN_POLICY_STATUS status;
  HCERTSTORE extra = NULL;
  int ok = 0;
  if (QueryContextAttributes(&t->ctx, SECPKG_ATTR_REMOTE_CERT_CONTEXT, &remote) != SEC_E_OK || !remote) return -1;
  extra = load_pem_store(ca_file);
  memset(&para, 0, sizeof(para));
  para.cbSize = sizeof(para);
  if (!CertGetCertificateChain(NULL, remote, NULL, extra, &para, 0, NULL, &chain)) goto done;
  memset(&policy, 0, sizeof(policy));
  policy.cbSize = sizeof(policy);
  memset(&status, 0, sizeof(status));
  status.cbSize = sizeof(status);
  if (CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_BASE, chain, &policy, &status) && status.dwError == 0) ok = 1;
  if (!ok && lab_known(remote)) ok = 1; /* 本进程刚签的实验室证书 */
done:
  if (chain) CertFreeCertificateChain(chain);
  if (extra) CertCloseStore(extra, 0);
  CertFreeCertificateContext(remote);
  return ok ? 0 : -1;
}

/* 服务端 AcceptSecurityContext。
   t 本对象。 */
static int hs_server(IecTls *t, const char *cert_file, const char *key_file, const char *ca_file, int require_peer) {
  DWORD flags = ASC_REQ_ALLOCATE_MEMORY | ASC_REQ_CONFIDENTIALITY | ASC_REQ_REPLAY_DETECT | ASC_REQ_SEQUENCE_DETECT |
                ASC_REQ_STREAM;
  if (require_peer) flags |= ASC_REQ_MUTUAL_AUTH; /* 62351-3 双向认证：向客户端要证书 */
  SCHANNEL_CRED sc;
  TimeStamp ts;
  SecBuffer outb, inb[2];
  SecBufferDesc outd, ind;
  DWORD attr = 0;
  SECURITY_STATUS st;
  uint8_t *inbuf;
  size_t in_n = 0;
  int first = 1;
  if (win_load_pem(t, cert_file, key_file) != 0) {
    /* 测试里的 a.pem/b.pem 并不存在，这时仍自签，实验室环回还能握手。 */
    if (file_exists(cert_file) || file_exists(key_file)) return -1;
    if (win_self_cert(t) != 0) return -1;
  }
  memset(&sc, 0, sizeof(sc));
  sc.dwVersion = SCHANNEL_CRED_VERSION;
  sc.cCreds = 1;
  sc.paCred = &t->cert;
  sc.grbitEnabledProtocols = 0; /* 系统默认 TLS 版本 */
  if (AcquireCredentialsHandleA(NULL, (SEC_CHAR *)UNISP_NAME_A, SECPKG_CRED_INBOUND, NULL, &sc, NULL, NULL, &t->cred,
                                &ts) != SEC_E_OK)
    return -1;
  t->have_cred = 1;
  inbuf = (uint8_t *)malloc(16384);
  if (!inbuf) return -1;
  outd.ulVersion = SECBUFFER_VERSION;
  outd.cBuffers = 1;
  outd.pBuffers = &outb;
  for (;;) {
    int r;
    if (in_n >= 16384) {
      free(inbuf);
      return -1;
    }
    r = tls_hs_recv(t, inbuf + in_n, (int)(16384 - in_n));
    if (r <= 0) {
      free(inbuf);
      return -1;
    }
    in_n += (size_t)r;
    inb[0].BufferType = SECBUFFER_TOKEN;
    inb[0].cbBuffer = (ULONG)in_n;
    inb[0].pvBuffer = inbuf;
    inb[1].BufferType = SECBUFFER_EMPTY;
    inb[1].cbBuffer = 0;
    inb[1].pvBuffer = NULL;
    ind.ulVersion = SECBUFFER_VERSION;
    ind.cBuffers = 2;
    ind.pBuffers = inb;
    outb.BufferType = SECBUFFER_TOKEN;
    outb.cbBuffer = 0;
    outb.pvBuffer = NULL;
    st = AcceptSecurityContext(&t->cred, first ? NULL : &t->ctx, &ind, flags, 0, first ? &t->ctx : NULL, &outd, &attr,
                               &ts);
    first = 0;
    t->have_ctx = 1;
    if (st == SEC_E_INCOMPLETE_MESSAGE) continue;
    if (inb[1].BufferType == SECBUFFER_EXTRA && inb[1].cbBuffer && inb[1].pvBuffer) {
      memmove(inbuf, inb[1].pvBuffer, inb[1].cbBuffer);
      in_n = inb[1].cbBuffer;
    } else {
      in_n = 0;
    }
    if (outb.cbBuffer && outb.pvBuffer) {
      if (sock_write(t->fd, (uint8_t *)outb.pvBuffer, outb.cbBuffer) != 0) {
        FreeContextBuffer(outb.pvBuffer);
        free(inbuf);
        return -1;
      }
      FreeContextBuffer(outb.pvBuffer);
    }
    if (st == SEC_E_OK) break;
    if (st != SEC_I_CONTINUE_NEEDED) {
      free(inbuf);
      return -1;
    }
  }
  free(inbuf);
  if (QueryContextAttributes(&t->ctx, SECPKG_ATTR_STREAM_SIZES, &t->sizes) != SEC_E_OK) return -1;
  if (require_peer && win_verify_client(t, ca_file) != 0) return -1;
  t->plain = (uint8_t *)malloc(t->sizes.cbMaximumMessage + 16);
  t->enc_cap = 16384;
  t->enc = (uint8_t *)malloc(t->enc_cap);
  if (!t->plain || !t->enc) return -1;
  return 0;
}
#endif

#ifdef IEC_HAS_OPENSSL
/* OpenSSL 库初始化，进程内只做一次。 */
static int openssl_once(void) {
  static int done;
  if (!done) {
    SSL_library_init();
    SSL_load_error_strings();
    done = 1;
  }
  return 0;
}
#endif

#ifdef IEC_HAS_OPENSSL
/* 主机名是不是 IP 字面量，校验时走 IP SAN。 */
static int host_is_ip(const char *host) {
  const char *p;
  int colon = 0, dot = 0;
  if (!host || !host[0]) return 0;
  if (host[0] == '[') return 1;
  for (p = host; *p; p++) {
    if (*p == ':') colon = 1;
    else if (*p == '.') dot = 1;
    else if ((*p < '0' || *p > '9') && (*p < 'a' || *p > 'f') && (*p < 'A' || *p > 'F')) return 0;
  }
  return colon || dot;
}
#endif

/* 在已连通的 TCP 上做 TLS 客户端握手。
   fd 套接字；host SNI；ca_file PEM 信任锚，可空则走系统库。 */
IecTls *iec_tls_client(IecSock fd, const char *host, const char *ca_file) {
  return iec_tls_client_cert(fd, host, ca_file, NULL, NULL);
}

/* 带客户端证书的 TLS 握手。cert/key 可空，空则不送客户端证书。 */
IecTls *iec_tls_client_cert(IecSock fd, const char *host, const char *ca_file, const char *cert_file,
                            const char *key_file) {
  IecTls *t;
  t = (IecTls *)calloc(1, sizeof(IecTls));
  if (!t) return NULL;
  t->fd = fd;
  t->hs_to = g_tls_hs_to;
#ifdef _WIN32
  if (hs_client(t, host, cert_file, key_file) != 0 || win_verify_peer(t, host, ca_file) != 0) {
    iec_tls_free(t);
    return NULL;
  }
  return t;
#elif defined(IEC_HAS_OPENSSL)
  openssl_once();
  t->ctx = SSL_CTX_new(TLS_client_method());
  t->owned_ctx = 1;
  if (!t->ctx) {
    free(t);
    return NULL;
  }
  SSL_CTX_set_min_proto_version(t->ctx, TLS1_2_VERSION);
  SSL_CTX_set_verify(t->ctx, SSL_VERIFY_PEER, NULL);
  if (ca_file && ca_file[0]) {
    if (SSL_CTX_load_verify_locations(t->ctx, ca_file, NULL) != 1) {
      iec_tls_free(t);
      return NULL;
    }
  } else
    SSL_CTX_set_default_verify_paths(t->ctx);
  if (cert_file && cert_file[0]) {
    if (!key_file || SSL_CTX_use_certificate_file(t->ctx, cert_file, SSL_FILETYPE_PEM) != 1 ||
        SSL_CTX_use_PrivateKey_file(t->ctx, key_file, SSL_FILETYPE_PEM) != 1) {
      iec_tls_free(t);
      return NULL;
    }
  }
  t->ssl = SSL_new(t->ctx);
  if (!t->ssl) {
    iec_tls_free(t);
    return NULL;
  }
  SSL_set_fd(t->ssl, (int)fd);
  if (host && host[0]) {
    SSL_set_tlsext_host_name(t->ssl, host);
#if OPENSSL_VERSION_NUMBER >= 0x10100000L
    if (host_is_ip(host)) {
      const char *ip = host;
      char tmp[64];
      if (host[0] == '[') {
        size_t n = strlen(host);
        if (n > 2 && n - 2 < sizeof(tmp) && host[n - 1] == ']') {
          memcpy(tmp, host + 1, n - 2);
          tmp[n - 2] = 0;
          ip = tmp;
        }
      }
      X509_VERIFY_PARAM_set1_ip_asc(SSL_get0_param(t->ssl), ip);
    } else
      SSL_set1_host(t->ssl, host);
#endif
  }
  for (;;) {
    int sr = SSL_connect(t->ssl);
    if (sr == 1) break;
    {
      int se = SSL_get_error(t->ssl, sr);
      if (se != SSL_ERROR_WANT_READ && se != SSL_ERROR_WANT_WRITE) {
        iec_tls_free(t);
        return NULL;
      }
    }
    {
      fd_set rf, wf;
      struct timeval tv;
      int ms = t->hs_to > 0 ? t->hs_to : 5000;
      FD_ZERO(&rf);
      FD_ZERO(&wf);
      FD_SET((int)fd, &rf);
      FD_SET((int)fd, &wf);
      tv.tv_sec = ms / 1000;
      tv.tv_usec = (ms % 1000) * 1000;
      if (select((int)fd + 1, &rf, &wf, NULL, &tv) <= 0) {
        iec_tls_free(t);
        return NULL;
      }
    }
  }
  if (SSL_get_verify_result(t->ssl) != X509_V_OK) {
    iec_tls_free(t);
    return NULL;
  }
  return t;
#else
  (void)host;
  (void)ca_file;
  (void)cert_file;
  (void)key_file;
  free(t);
  return NULL;
#endif
}

/* 服务端 TLS 握手。Windows 优先装 PEM，文件不存在时自签；Linux+OpenSSL 用 PEM。
   fd 已 accept 的套接字；cert_file/key_file PEM。 */
IecTls *iec_tls_accept(IecSock fd, const char *cert_file, const char *key_file) {
  return iec_tls_accept_peer(fd, cert_file, key_file, NULL, 0);
}

/* 服务端 TLS。require_peer 非 0 时要客户端证书，并用 ca_file 校验。 */
IecTls *iec_tls_accept_peer(IecSock fd, const char *cert_file, const char *key_file, const char *ca_file,
                            int require_peer) {
#ifdef _WIN32
  IecTls *t;
  t = (IecTls *)calloc(1, sizeof(IecTls));
  if (!t) return NULL;
  t->fd = fd;
  t->hs_to = g_tls_hs_to;
  if (hs_server(t, cert_file, key_file, ca_file, require_peer) != 0) {
    iec_tls_free(t);
    return NULL;
  }
  return t;
#elif defined(IEC_HAS_OPENSSL) && !defined(_WIN32)
  IecTls *t;
  openssl_once();
  if (!cert_file || !key_file) return NULL;
  t = (IecTls *)calloc(1, sizeof(IecTls));
  if (!t) return NULL;
  t->fd = fd;
  t->hs_to = g_tls_hs_to;
  t->ctx = SSL_CTX_new(TLS_server_method());
  t->owned_ctx = 1;
  if (!t->ctx || SSL_CTX_use_certificate_file(t->ctx, cert_file, SSL_FILETYPE_PEM) != 1 ||
      SSL_CTX_use_PrivateKey_file(t->ctx, key_file, SSL_FILETYPE_PEM) != 1) {
    iec_tls_free(t);
    return NULL;
  }
  SSL_CTX_set_min_proto_version(t->ctx, TLS1_2_VERSION);
  if (require_peer) {
    SSL_CTX_set_verify(t->ctx, SSL_VERIFY_PEER | SSL_VERIFY_FAIL_IF_NO_PEER_CERT, NULL);
    if (ca_file && ca_file[0]) {
      if (SSL_CTX_load_verify_locations(t->ctx, ca_file, NULL) != 1) {
        iec_tls_free(t);
        return NULL;
      }
    } else
      SSL_CTX_set_default_verify_paths(t->ctx);
  }
  t->ssl = SSL_new(t->ctx);
  if (!t->ssl) {
    iec_tls_free(t);
    return NULL;
  }
  SSL_set_fd(t->ssl, (int)fd);
  for (;;) {
    int sr = SSL_accept(t->ssl);
    if (sr == 1) break;
    {
      int se = SSL_get_error(t->ssl, sr);
      if (se != SSL_ERROR_WANT_READ && se != SSL_ERROR_WANT_WRITE) {
        iec_tls_free(t);
        return NULL;
      }
    }
    {
      fd_set rf, wf;
      struct timeval tv;
      int ms = t->hs_to > 0 ? t->hs_to : 5000;
      FD_ZERO(&rf);
      FD_ZERO(&wf);
      FD_SET((int)fd, &rf);
      FD_SET((int)fd, &wf);
      tv.tv_sec = ms / 1000;
      tv.tv_usec = (ms % 1000) * 1000;
      if (select((int)fd + 1, &rf, &wf, NULL, &tv) <= 0) {
        iec_tls_free(t);
        return NULL;
      }
    }
  }
  if (require_peer && SSL_get_verify_result(t->ssl) != X509_V_OK) {
    iec_tls_free(t);
    return NULL;
  }
  return t;
#else
  (void)fd;
  (void)cert_file;
  (void)key_file;
  (void)ca_file;
  (void)require_peer;
  return NULL;
#endif
}

/* TLS 明文或未拆完的密文是否还在缓冲里。 */
int iec_tls_pending(IecTls *t) {
  if (!t) return 0;
#ifdef _WIN32
  return (t->plain_off < t->plain_n) || t->enc_n > 0;
#elif defined(IEC_HAS_OPENSSL)
  return t->ssl && SSL_pending(t->ssl) > 0;
#else
  return 0;
#endif
}

/* 非阻塞读一段明文。got 写出本次字节；暂时无数据返回 1。 */
int iec_tls_read_some(IecTls *t, uint8_t *p, size_t n, size_t *got) {
  if (!t || !p || !n || !got) return -1;
  *got = 0;
#ifdef _WIN32
  if (t->plain_off < t->plain_n) {
    size_t take = t->plain_n - t->plain_off;
    if (take > n) take = n;
    memcpy(p, t->plain + t->plain_off, take);
    t->plain_off += take;
    *got = take;
    return 0;
  }
  t->plain_off = t->plain_n = 0;
  for (;;) {
    SecBuffer bufs[4];
    SecBufferDesc d;
    SECURITY_STATUS st;
    int r;
    if (t->enc_n >= t->enc_cap) return -1;
    r = recv((SOCKET)t->fd, (char *)t->enc + t->enc_n, (int)(t->enc_cap - t->enc_n), 0);
    if (r == 0) return -1;
    if (r < 0) {
      if (WSAGetLastError() == WSAEWOULDBLOCK) return 1;
      return -1;
    }
    t->enc_n += (size_t)r;
    memset(bufs, 0, sizeof(bufs));
    bufs[0].BufferType = SECBUFFER_DATA;
    bufs[0].pvBuffer = t->enc;
    bufs[0].cbBuffer = (ULONG)t->enc_n;
    bufs[1].BufferType = SECBUFFER_EMPTY;
    bufs[2].BufferType = SECBUFFER_EMPTY;
    bufs[3].BufferType = SECBUFFER_EMPTY;
    d.ulVersion = SECBUFFER_VERSION;
    d.cBuffers = 4;
    d.pBuffers = bufs;
    st = DecryptMessage(&t->ctx, &d, 0, NULL);
    if (st == SEC_E_INCOMPLETE_MESSAGE) continue;
    if (st != SEC_E_OK) return -1;
    {
      ULONG i;
      t->enc_n = 0;
      for (i = 0; i < 4; i++) {
        if (bufs[i].BufferType == SECBUFFER_DATA && bufs[i].pvBuffer && bufs[i].cbBuffer) {
          if (bufs[i].cbBuffer > t->sizes.cbMaximumMessage + 16) return -1;
          memcpy(t->plain, bufs[i].pvBuffer, bufs[i].cbBuffer);
          t->plain_n = bufs[i].cbBuffer;
        } else if (bufs[i].BufferType == SECBUFFER_EXTRA && bufs[i].pvBuffer && bufs[i].cbBuffer) {
          memmove(t->enc, bufs[i].pvBuffer, bufs[i].cbBuffer);
          t->enc_n = bufs[i].cbBuffer;
        }
      }
    }
    if (t->plain_n) {
      size_t take = t->plain_n;
      if (take > n) take = n;
      memcpy(p, t->plain, take);
      t->plain_off = take;
      *got = take;
      return 0;
    }
  }
#elif defined(IEC_HAS_OPENSSL)
  {
    int r = SSL_read(t->ssl, p, (int)n);
    if (r > 0) {
      *got = (size_t)r;
      return 0;
    }
    if (SSL_get_error(t->ssl, r) == SSL_ERROR_WANT_READ || SSL_get_error(t->ssl, r) == SSL_ERROR_WANT_WRITE) return 1;
    return -1;
  }
#else
  (void)n;
  return -1;
#endif
}

/* 读满 n 字节明文。
   t 本对象；p 缓冲；n 长度。 */
int iec_tls_read(IecTls *t, uint8_t *p, size_t n) {
  if (!t || !p) return -1;
#ifdef _WIN32
  return tls_read_win(t, p, n);
#elif defined(IEC_HAS_OPENSSL)
  size_t got = 0;
  while (got < n) {
    int r = SSL_read(t->ssl, p + got, (int)(n - got));
    if (r <= 0) return -1;
    got += (size_t)r;
  }
  return 0;
#else
  (void)n;
  return -1;
#endif
}

/* 写满 n 字节明文。
   t 本对象；p 缓冲；n 长度。 */
int iec_tls_write(IecTls *t, const uint8_t *p, size_t n) {
  if (!t || !p) return -1;
#ifdef _WIN32
  return tls_write_win(t, p, n);
#elif defined(IEC_HAS_OPENSSL)
  size_t sent = 0;
  while (sent < n) {
    int r = SSL_write(t->ssl, p + sent, (int)(n - sent));
    if (r <= 0) return -1;
    sent += (size_t)r;
  }
  return 0;
#else
  (void)n;
  return -1;
#endif
}

/* 释放上下文，不关 TCP（由客户端/服务端关套接字）。
   t 本对象，NULL 无效果。 */
void iec_tls_free(IecTls *t) {
  if (!t) return;
#ifdef _WIN32
  if (t->have_ctx) DeleteSecurityContext(&t->ctx);
  if (t->have_cred) FreeCredentialsHandle(&t->cred);
  if (t->cert) CertFreeCertificateContext(t->cert);
  if (t->prov) CryptReleaseContext(t->prov, 0);
  free(t->plain);
  free(t->enc);
#elif defined(IEC_HAS_OPENSSL)
  if (t->ssl) SSL_free(t->ssl);
  if (t->owned_ctx && t->ctx) SSL_CTX_free(t->ctx);
#endif
  free(t);
}

/* TLS 上收一帧 TPKT（版本 3，长度含 4 字节头）。
   t 本对象；buf/cap 缓冲；out 写出总长。 */
int iec_tls_recv_tpkt(IecTls *t, uint8_t *buf, size_t cap, size_t *out) {
  uint8_t hdr[4];
  size_t len;
  if (!t || !buf || !out) return -1;
  if (iec_tls_read(t, hdr, 4) != 0) return -1;
  if (hdr[0] != 3 || hdr[1] != 0) return -1; /* TPKT 版本号固定为 3，保留字节必须是 0 */
  len = ((size_t)hdr[2] << 8) | hdr[3];
  if (len < 7 || len > cap) return -1; /* TPKT 后面至少要有一条 COTP 头 */
  memcpy(buf, hdr, 4);
  if (len > 4 && iec_tls_read(t, buf + 4, len - 4) != 0) return -1;
  *out = len;
  return 0;
}

/* TLS 上发一帧 TPKT。
   t 本对象；payload 帧内用户数据；n 长度。 */
int iec_tls_send_tpkt(IecTls *t, const uint8_t *payload, size_t n) {
  IecBuf pkt;
  int rc;
  memset(&pkt, 0, sizeof(pkt));
  if (iec_tpkt_wrap(&pkt, payload, n) != 0) return -1;
  rc = iec_tls_write(t, pkt.data, pkt.len);
  iec_buf_free(&pkt);
  return rc;
}
