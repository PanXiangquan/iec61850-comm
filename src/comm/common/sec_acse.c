/* sec.c：IEC 62351-4 AARQ/AARE 证书交换。 */
typedef struct IecServer IecServer;
typedef struct IecClient IecClient;
#define IEC_ACSE_SLOT_MAX 32
#define IEC_ACSE_SKEW 600
#define IEC_ACSE_REPLAY 64

static const uint8_t kAcseMech[] = {0x28, 0x83, 0xe7, 0x0f, 0x04, 0x03, 0x01}; /* 1.0.62351.4.3.1 */

typedef struct {
  void *who;
  IecSecCred cred;
  int on;
} IecAcseSlot;

static IecAcseSlot g_acse_cli[IEC_ACSE_SLOT_MAX];
static IecAcseSlot g_acse_srv[IEC_ACSE_SLOT_MAX];
static void *g_acse_lock;

static uint8_t g_enc_auth[IEC_SEC_CERT_MAX + 256];
static size_t g_enc_auth_n;
static int g_enc_on;
#ifdef _WIN32
static DWORD g_enc_tid;
#else
#include <pthread.h>
static pthread_t g_enc_tid;
#endif

typedef struct {
  uint8_t fp[32];
  char tm[20];
  time_t at;
} IecAcseSeen;
static IecAcseSeen g_seen[IEC_ACSE_REPLAY];

static void acse_lock(void) {
  if (!g_acse_lock) g_acse_lock = iec_lock_new();
  iec_lock_enter(g_acse_lock);
}
static void acse_unlock(void) { iec_lock_leave(g_acse_lock); }

static IecAcseSlot *acse_find(IecAcseSlot *tab, void *who) {
  int i;
  if (!who) return NULL;
  for (i = 0; i < IEC_ACSE_SLOT_MAX; i++)
    if (tab[i].on && tab[i].who == who) return &tab[i];
  return NULL;
}

static IecAcseSlot *acse_put(IecAcseSlot *tab, void *who) {
  int i;
  IecAcseSlot *s = acse_find(tab, who);
  if (s) return s;
  for (i = 0; i < IEC_ACSE_SLOT_MAX; i++) {
    if (!tab[i].on) {
      tab[i].who = who;
      tab[i].on = 1;
      return &tab[i];
    }
  }
  return NULL;
}

/* 本端是否已配置 ACSE 证书。 */
int iec_acse_cli_on(const void *cli) {
  int on;
  acse_lock();
  on = acse_find(g_acse_cli, (void *)cli) != NULL;
  acse_unlock();
  return on;
}
int iec_acse_srv_on(const void *srv) {
  int on;
  acse_lock();
  on = acse_find(g_acse_srv, (void *)srv) != NULL;
  acse_unlock();
  return on;
}

void iec_acse_cli_drop(void *cli) {
  IecAcseSlot *s;
  acse_lock();
  s = acse_find(g_acse_cli, cli);
  if (s) {
    sec_cred_free(&s->cred);
    memset(s, 0, sizeof(*s));
  }
  acse_unlock();
}
void iec_acse_srv_drop(void *srv) {
  IecAcseSlot *s;
  acse_lock();
  s = acse_find(g_acse_srv, srv);
  if (s) {
    sec_cred_free(&s->cred);
    memset(s, 0, sizeof(*s));
  }
  acse_unlock();
}

static int acse_set(IecAcseSlot *tab, void *who, const char *cert, const char *key, const char *ca, int slot0) {
  IecAcseSlot *s;
  int i, slot = slot0;
  if (!who || !cert) return IEC_ERR_ARG;
  if ((cert[0] && strlen(cert) >= IEC_PATH_MAX) || (key && strlen(key) >= IEC_PATH_MAX) ||
      (ca && strlen(ca) >= IEC_PATH_MAX))
    return IEC_ERR_ARG;
  if (!iec_sec_crypto_rsa()) return IEC_ERR_STATE;
  acse_lock();
  s = acse_put(tab, who);
  if (!s) {
    acse_unlock();
    return IEC_ERR_NOMEM;
  }
  for (i = 0; i < IEC_ACSE_SLOT_MAX; i++)
    if (tab[i].on && tab[i].who == who) slot = slot0 + i;
  sec_cred_free(&s->cred);
  if (iec_sec_cred_load(&s->cred, cert, key ? key : "", ca, slot) != 0) {
    memset(s, 0, sizeof(*s));
    acse_unlock();
    return IEC_ERR_IO;
  }
  acse_unlock();
  return IEC_OK;
}

/* 设置服务端 ACSE 证书。随后关联校验对端并在 AARE 回证书。 */
int iec_server_set_acse_cert(IecServer *server, const char *cert_file, const char *key_file, const char *ca_file) {
  return acse_set(g_acse_srv, server, cert_file, key_file, ca_file, 1);
}
/* 设置客户端 ACSE 证书。随后 AARQ 带证书，并校验 AARE。 */
int iec_client_set_acse_cert(IecClient *client, const char *cert_file, const char *key_file, const char *ca_file) {
  return acse_set(g_acse_cli, client, cert_file, key_file, ca_file, 101);
}

/* 把证书、时间和签名编成 Authentication-value 的 external 选项。 */
static int acse_build_value(IecSecCred *cred, uint8_t *dst, size_t cap, size_t *n) {
  IecBuf b, body, cb, ext;
  char tm[20];
  uint8_t sig[IEC_SEC_SIG_MAX];
  size_t sig_n = sizeof(sig);
  uint32_t now = (uint32_t)time(NULL);
  memset(&b, 0, sizeof(b));
  memset(&body, 0, sizeof(body));
  memset(&cb, 0, sizeof(cb));
  memset(&ext, 0, sizeof(ext));
  iec_time_gentime(now, tm, sizeof(tm));
  if (iec_sec_sign_time(cred, (const uint8_t *)tm, strlen(tm), sig, &sig_n) != 0) return -1;
  iec_buf_tlv(&cb, 0x80, cred->cert, cred->cert_n);
  iec_buf_tlv(&cb, 0x81, tm, strlen(tm));
  iec_buf_tlv(&cb, 0x82, sig, sig_n);
  {
    size_t at = iec_buf_open(&body, 0xA0);
    iec_buf_bytes(&body, cb.data, cb.len);
    iec_buf_close(&body, at);
  }
  {
    size_t at = iec_buf_open(&ext, 0xA0);
    iec_buf_bytes(&ext, body.data, body.len);
    iec_buf_close(&ext, at);
  }
  {
    size_t at = iec_buf_open(&b, 0xA2);
    iec_buf_bytes(&b, ext.data, ext.len);
    iec_buf_close(&b, at);
  }
  iec_buf_free(&cb);
  iec_buf_free(&body);
  iec_buf_free(&ext);
  if (!b.data || b.len > cap) {
    iec_buf_free(&b);
    return -1;
  }
  memcpy(dst, b.data, b.len);
  *n = b.len;
  iec_buf_free(&b);
  return 0;
}

/* 编码前记下本线程要写入 AARQ/AARE 的认证值。 */
static int acse_prepare(IecAcseSlot *s) {
  if (!s) {
    g_enc_on = 0;
    g_enc_auth_n = 0;
    return 0;
  }
  if (acse_build_value(&s->cred, g_enc_auth, sizeof(g_enc_auth), &g_enc_auth_n) != 0) return -1;
  g_enc_on = 1;
#ifdef _WIN32
  g_enc_tid = GetCurrentThreadId();
#else
  g_enc_tid = pthread_self();
#endif
  return 0;
}

int iec_acse_prepare_cli(void *cli) {
  IecAcseSlot *s;
  int rc;
  acse_lock();
  s = acse_find(g_acse_cli, cli);
  rc = acse_prepare(s);
  acse_unlock();
  return rc;
}
int iec_acse_prepare_srv(void *srv) {
  IecAcseSlot *s;
  int rc;
  acse_lock();
  s = acse_find(g_acse_srv, srv);
  rc = acse_prepare(s);
  acse_unlock();
  return rc;
}

static int acse_enc_ready(void) {
  if (!g_enc_on) return 0;
#ifdef _WIN32
  return g_enc_tid == GetCurrentThreadId();
#else
  return pthread_equal(g_enc_tid, pthread_self());
#endif
}

/* 若本线程已准备证书认证，写入 sender-acse-requirements、mechanism 和 authentication-value。 */
int iec_acse_write_aarq(IecBuf *b) {
  static const uint8_t req[] = {0x07, 0x80};
  size_t auth;
  if (!acse_enc_ready() || !b) return 0;
  iec_buf_tlv(b, 0x8A, req, 2);
  iec_buf_tlv(b, 0x8B, kAcseMech, sizeof(kAcseMech));
  auth = iec_buf_open(b, 0xAC);
  iec_buf_bytes(b, g_enc_auth, g_enc_auth_n);
  iec_buf_close(b, auth);
  g_enc_on = 0;
  return 1;
}

/* AARE 用 ISO 8650 的 responder 标签。 */
int iec_acse_write_aare(IecBuf *b) {
  static const uint8_t req[] = {0x07, 0x80};
  size_t auth;
  if (!acse_enc_ready() || !b) return 0;
  iec_buf_tlv(b, 0x88, req, 2);
  iec_buf_tlv(b, 0x89, kAcseMech, sizeof(kAcseMech));
  auth = iec_buf_open(b, 0xAA);
  iec_buf_bytes(b, g_enc_auth, g_enc_auth_n);
  iec_buf_close(b, auth);
  g_enc_on = 0;
  return 1;
}

/* 从 Authentication-value 取出证书、时间和签名。 */
static int acse_parse_value(const uint8_t *p, size_t n, const uint8_t **cert, size_t *cert_n, const uint8_t **tm,
                            size_t *tm_n, const uint8_t **sig, size_t *sig_n) {
  IecRd rd, ext, one, cb;
  uint8_t tag, t2, t3, t4;
  const uint8_t *v, *v2, *v3, *v4;
  size_t l, l2, l3, l4;
  int got_c = 0, got_t = 0, got_s = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) return -1;
  if (tag != 0xA2) return -1;
  ext.p = v;
  ext.n = l;
  ext.off = 0;
  if (iec_rd_tlv(&ext, &t2, &v2, &l2) != 0) return -1;
  if (t2 == 0x02) {
    if (iec_rd_tlv(&ext, &t2, &v2, &l2) != 0) return -1;
  }
  if (t2 != 0xA0) return -1;
  one.p = v2;
  one.n = l2;
  one.off = 0;
  if (iec_rd_tlv(&one, &t3, &v3, &l3) != 0) return -1;
  if (t3 == 0xA0) {
    cb.p = v3;
    cb.n = l3;
    cb.off = 0;
  } else {
    cb.p = v2;
    cb.n = l2;
    cb.off = 0;
    t3 = t2;
  }
  while (iec_rd_tlv(&cb, &t4, &v4, &l4) == 0) {
    if (t4 == 0x80) {
      *cert = v4;
      *cert_n = l4;
      got_c = 1;
    } else if (t4 == 0x81) {
      *tm = v4;
      *tm_n = l4;
      got_t = 1;
    } else if (t4 == 0x82) {
      *sig = v4;
      *sig_n = l4;
      got_s = 1;
    }
  }
  return (got_c && got_t && got_s) ? 0 : -1;
}

static int acse_time_ok(const uint8_t *tm, size_t n) {
  char buf[20];
  time_t now = time(NULL), t;
  struct tm g;
  if (n < 15 || n >= sizeof(buf)) return -1;
  memcpy(buf, tm, n);
  buf[n] = 0;
  memset(&g, 0, sizeof(g));
  if (sscanf(buf, "%4d%2d%2d%2d%2d%2dZ", &g.tm_year, &g.tm_mon, &g.tm_mday, &g.tm_hour, &g.tm_min, &g.tm_sec) != 6)
    return -1;
  g.tm_year -= 1900;
  g.tm_mon -= 1;
#ifdef _WIN32
  t = _mkgmtime(&g);
#else
  t = timegm(&g);
#endif
  if (t == (time_t)-1) return -1;
  if (now > t + IEC_ACSE_SKEW || t > now + IEC_ACSE_SKEW) return -1;
  return 0;
}

static int acse_replay_ok(const uint8_t *cert, size_t cert_n, const uint8_t *tm, size_t tm_n) {
  uint8_t fp[32];
  time_t now = time(NULL);
  int i, free_i = -1;
  char tms[20];
  if (tm_n >= sizeof(tms)) return -1;
  memcpy(tms, tm, tm_n);
  tms[tm_n] = 0;
  iec_sec_sha256(cert, cert_n, fp);
  for (i = 0; i < IEC_ACSE_REPLAY; i++) {
    if (g_seen[i].at && now - g_seen[i].at > IEC_ACSE_SKEW) memset(&g_seen[i], 0, sizeof(g_seen[i]));
    if (!g_seen[i].at && free_i < 0) free_i = i;
    if (g_seen[i].at && memcmp(g_seen[i].fp, fp, 32) == 0 && strcmp(g_seen[i].tm, tms) == 0) return -1;
  }
  if (free_i < 0) free_i = 0;
  memcpy(g_seen[free_i].fp, fp, 32);
  memcpy(g_seen[free_i].tm, tms, tm_n + 1);
  g_seen[free_i].at = now;
  return 0;
}

static int acse_find_auth(const uint8_t *pdu, size_t n, uint8_t want_app, uint8_t t_a, uint8_t t_b, const uint8_t **auth,
                          size_t *auth_n) {
  IecRd rd, body;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  rd.p = pdu;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == want_app) {
      body.p = v;
      body.n = l;
      body.off = 0;
      while (iec_rd_tlv(&body, &t2, &v2, &l2) == 0) {
        if (t2 == t_a || t2 == t_b) {
          *auth = v2;
          *auth_n = l2;
          return 0;
        }
      }
    }
    /* 表示层 fully-encoded-data 也是 0x61，里面才是 AARE。 */
    if (tag & 0x20) {
      if (acse_find_auth(v, l, want_app, t_a, t_b, auth, auth_n) == 0) return 0;
    }
  }
  return -1;
}

static int acse_verify_auth(IecSecCred *local, const uint8_t *auth, size_t auth_n) {
  const uint8_t *cert = NULL, *tm = NULL, *sig = NULL;
  size_t cn = 0, tn = 0, sn = 0;
  if (acse_parse_value(auth, auth_n, &cert, &cn, &tm, &tn, &sig, &sn) != 0) return -1;
  if (acse_time_ok(tm, tn) != 0) return -1;
  if (iec_sec_verify_peer(local, cert, cn, tm, tn, sig, sn) != 0) return -1;
  if (acse_replay_ok(cert, cn, tm, tn) != 0) return -1;
  return 0;
}

/* 服务端校验 AARQ 证书。未配置且对端没带证书时放行。 */
int iec_acse_check_aarq(void *srv, const uint8_t *user, size_t n) {
  IecAcseSlot *s;
  const uint8_t *auth = NULL;
  size_t an = 0;
  int need;
  acse_lock();
  s = acse_find(g_acse_srv, srv);
  need = s != NULL;
  acse_unlock();
  if (acse_find_auth(user, n, 0x60, 0xAC, 0xAC, &auth, &an) != 0) return need ? -1 : 0;
  if (!need) return 0; /* 对端带了证书但本端没开 ACSE 证书，保持原口令路径 */
  acse_lock();
  s = acse_find(g_acse_srv, srv);
  if (!s || acse_verify_auth(&s->cred, auth, an) != 0) {
    acse_unlock();
    return -1;
  }
  acse_unlock();
  return 0;
}

/* 客户端校验 AARE 证书。 */
int iec_acse_check_aare(void *cli, const uint8_t *user, size_t n) {
  IecAcseSlot *s;
  const uint8_t *auth = NULL;
  size_t an = 0;
  int need;
  acse_lock();
  s = acse_find(g_acse_cli, cli);
  need = s != NULL;
  acse_unlock();
  if (!need) return 0;
  if (acse_find_auth(user, n, 0x61, 0xAA, 0xAC, &auth, &an) != 0) return -1;
  acse_lock();
  s = acse_find(g_acse_cli, cli);
  if (!s || acse_verify_auth(&s->cred, auth, an) != 0) {
    acse_unlock();
    return -1;
  }
  acse_unlock();
  return 0;
}
