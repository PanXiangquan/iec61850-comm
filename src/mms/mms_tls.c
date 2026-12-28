/* MMS 底下的 TLS（IEC 62351-3）。明文 TPKT 仍走 port.c。
   文件不叫 tls.c，避免 MinGW 把目标文件和 CRT 线程局部存储搅在一起。
   Windows 用系统 Schannel，不绑 mbedtls。Linux 若找到 OpenSSL 再打开。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define SECURITY_WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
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
  PCCERT_CONTEXT cert;             /* 服务端自签证书 */
#elif defined(IEC_HAS_OPENSSL)
  SSL_CTX *ctx;  /* OpenSSL 上下文 */
  SSL *ssl;      /* 一条连接 */
  int owned_ctx; /* 非 0 表示 ctx 由本结构分配 */
#endif
};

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
/* 握手阶段把 Schannel 吐出的记录写到 TCP。
   fd 套接字；p/n 记录。 */
static int sock_write(IecSock fd, const uint8_t *p, size_t n) { return iec_sock_write(fd, p, n); }

/* 客户端 Schannel 握手。实验室不校验证书（MANUAL_CRED_VALIDATION）。
   t 本对象；host 用于 SNI，IPv6 字面量可空处理。 */
static int hs_client(IecTls *t, const char *host) {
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
      r = recv((SOCKET)t->fd, (char *)inbuf + in_n, (int)(16384 - in_n), 0);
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

/* 造一张自签证书，给 Schannel 入站握手用。
   t 本对象。失败返回 -1。 */
static int win_self_cert(IecTls *t) {
  BYTE name[256];
  DWORD nlen = sizeof(name);
  CERT_NAME_BLOB nb;
  CRYPT_KEY_PROV_INFO kpi;
  SYSTEMTIME from, to;
  if (!CertStrToNameA(X509_ASN_ENCODING, "CN=iec61850", CERT_X500_NAME_STR, NULL, name, &nlen, NULL)) return -1;
  nb.cbData = nlen;
  nb.pbData = name;
  memset(&kpi, 0, sizeof(kpi));
  kpi.pwszContainerName = L"iec61850-mms-tls";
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
  return t->cert ? 0 : -1;
}

/* 服务端 AcceptSecurityContext。
   t 本对象。 */
static int hs_server(IecTls *t) {
  DWORD flags = ASC_REQ_ALLOCATE_MEMORY | ASC_REQ_CONFIDENTIALITY | ASC_REQ_REPLAY_DETECT | ASC_REQ_SEQUENCE_DETECT |
                ASC_REQ_STREAM;
  SCHANNEL_CRED sc;
  TimeStamp ts;
  SecBuffer outb, inb[2];
  SecBufferDesc outd, ind;
  DWORD attr = 0;
  SECURITY_STATUS st;
  uint8_t *inbuf;
  size_t in_n = 0;
  int first = 1;
  if (win_self_cert(t) != 0) return -1;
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
    r = recv((SOCKET)t->fd, (char *)inbuf + in_n, (int)(16384 - in_n), 0);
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

/* 在已连通的 TCP 上做 TLS 客户端握手。
   fd 套接字；host SNI；ca_file PEM 信任锚，Windows 上可空。 */
IecTls *iec_tls_client(IecSock fd, const char *host, const char *ca_file) {
  IecTls *t;
  (void)ca_file;
  t = (IecTls *)calloc(1, sizeof(IecTls));
  if (!t) return NULL;
  t->fd = fd;
#ifdef _WIN32
  if (hs_client(t, host) != 0) {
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
  if (ca_file && ca_file[0]) SSL_CTX_load_verify_locations(t->ctx, ca_file, NULL);
  else SSL_CTX_set_default_verify_paths(t->ctx);
  t->ssl = SSL_new(t->ctx);
  if (!t->ssl) {
    iec_tls_free(t);
    return NULL;
  }
  SSL_set_fd(t->ssl, (int)fd);
  if (host && host[0]) SSL_set_tlsext_host_name(t->ssl, host);
  if (SSL_connect(t->ssl) != 1) {
    iec_tls_free(t);
    return NULL;
  }
  return t;
#else
  (void)host;
  free(t);
  return NULL;
#endif
}

/* 服务端 TLS 握手。Windows 自签 Schannel；Linux+OpenSSL 用 PEM。
   fd 已 accept 的套接字；cert_file/key_file PEM。 */
IecTls *iec_tls_accept(IecSock fd, const char *cert_file, const char *key_file) {
#ifdef _WIN32
  IecTls *t;
  (void)cert_file;
  (void)key_file;
  t = (IecTls *)calloc(1, sizeof(IecTls));
  if (!t) return NULL;
  t->fd = fd;
  if (hs_server(t) != 0) {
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
  t->ctx = SSL_CTX_new(TLS_server_method());
  t->owned_ctx = 1;
  if (!t->ctx || SSL_CTX_use_certificate_file(t->ctx, cert_file, SSL_FILETYPE_PEM) != 1 ||
      SSL_CTX_use_PrivateKey_file(t->ctx, key_file, SSL_FILETYPE_PEM) != 1) {
    iec_tls_free(t);
    return NULL;
  }
  SSL_CTX_set_min_proto_version(t->ctx, TLS1_2_VERSION);
  t->ssl = SSL_new(t->ctx);
  if (!t->ssl) {
    iec_tls_free(t);
    return NULL;
  }
  SSL_set_fd(t->ssl, (int)fd);
  if (SSL_accept(t->ssl) != 1) {
    iec_tls_free(t);
    return NULL;
  }
  return t;
#else
  (void)fd;
  (void)cert_file;
  (void)key_file;
  return NULL;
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
