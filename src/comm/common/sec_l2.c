/* sec.c：IEC 62351-6 GOOSE/SV 以太网扩展。 */
#define IEC_L2_SLOT_MAX 16
#define IEC_L2_SKEW 600
#define IEC_L2_REPLAY 64
static int l2_enc(int alg);

typedef struct {
  uint32_t kid;
  uint8_t mac[32];
  size_t mac_n;
} IecL2Seen;

typedef struct {
  IecModel *m;
  int goose_alg, sv_alg;
  uint8_t goose_key[IEC_SEC_KEY_MAX], sv_key[IEC_SEC_KEY_MAX];
  size_t goose_kn, sv_kn;
  uint32_t goose_kid, sv_kid;
  uint32_t goose_iv, sv_iv;
  uint32_t goose_t0, sv_t0; /* 密钥启用时刻，写入 timeOfCurrentKey */
  int goose_nalg, sv_nalg;
  uint8_t goose_nkey[IEC_SEC_KEY_MAX], sv_nkey[IEC_SEC_KEY_MAX];
  size_t goose_nkn, sv_nkn;
  uint32_t goose_nkid, sv_nkid;
  uint32_t goose_t1, sv_t1; /* 下一把密钥启用时刻，写入 timeOfNextKey */
  int goose_sig, goose_enc, sv_sig, sv_enc; /* SCL McSecurity / GOOSESecurity 要求 */
  IecL2Seen seen[IEC_L2_REPLAY];
  int seen_n;
  uint32_t last_kid;
  uint8_t last_mac[32];
  size_t last_mac_n;
} IecL2Slot;

static IecL2Slot g_l2[IEC_L2_SLOT_MAX];
static void *g_l2_lock;

static void l2_lock(void) { iec_lock_slot(&g_l2_lock); }
static void l2_unlock(void) { iec_lock_leave(g_l2_lock); }

static IecL2Slot *l2_find(IecModel *m) {
  int i;
  if (!m) return NULL;
  for (i = 0; i < IEC_L2_SLOT_MAX; i++)
    if (g_l2[i].m == m) return &g_l2[i];
  return NULL;
}

static IecL2Slot *l2_put(IecModel *m) {
  int i;
  IecL2Slot *s = l2_find(m);
  if (s) return s;
  for (i = 0; i < IEC_L2_SLOT_MAX; i++) {
    if (!g_l2[i].m) {
      g_l2[i].m = m;
      return &g_l2[i];
    }
  }
  return NULL;
}

void iec_l2_drop(IecModel *m) {
  IecL2Slot *s;
  l2_lock();
  s = l2_find(m);
  if (s) memset(s, 0, sizeof(*s));
  l2_unlock();
}

/* SCL 要求的组播签名/加密。sig/enc 非 0 表示必须打开对应密钥。 */
void iec_l2_need(IecModel *m, int is_sv, int sig, int enc) {
  IecL2Slot *s;
  if (!m) return;
  l2_lock();
  s = l2_put(m);
  if (s) {
    if (is_sv) {
      if (sig) s->sv_sig = 1;
      if (enc) s->sv_enc = 1;
    } else {
      if (sig) s->goose_sig = 1;
      if (enc) s->goose_enc = 1;
    }
  }
  l2_unlock();
}

/* 发布或订阅前核对 SCL 安全要求。未要求时返回 IEC_OK。 */
int iec_l2_need_ok(IecModel *m, int is_sv) {
  IecL2Slot *s;
  int alg, sig, enc;
  if (!m) return IEC_ERR_ARG;
  l2_lock();
  s = l2_find(m);
  if (!s) {
    l2_unlock();
    return IEC_OK;
  }
  alg = is_sv ? s->sv_alg : s->goose_alg;
  sig = is_sv ? s->sv_sig : s->goose_sig;
  enc = is_sv ? s->sv_enc : s->goose_enc;
  l2_unlock();
  if ((sig || enc) && !alg) return IEC_ERR_STATE; /* SCL 要求签名或加密，但还没设密钥 */
  if (enc && !l2_enc(alg)) return IEC_ERR_STATE; /* SCL 要求加密，须 AES-GCM */
  return IEC_OK;
}

static int l2_mac_len(int alg) {
  if (alg == IEC_SEC_HMAC_SHA256_128) return 16;
  if (alg == IEC_SEC_HMAC_SHA256) return 32;
  if (alg == IEC_SEC_AES_GMAC_128) return 16;
  if (alg == IEC_SEC_AES_GCM_128) return 16;
  return 0;
}

static int l2_enc(int alg) { return alg == IEC_SEC_AES_GCM_128; }

static int l2_need_iv(int alg) { return alg == IEC_SEC_AES_GMAC_128 || alg == IEC_SEC_AES_GCM_128; }

static int l2_key_n(int alg) {
  if (alg == IEC_SEC_AES_GMAC_128 || alg == IEC_SEC_AES_GCM_128) return 16;
  if (alg == IEC_SEC_HMAC_SHA256_128 || alg == IEC_SEC_HMAC_SHA256) return 32;
  return 0;
}

static int l2_set(IecModel *model, int is_sv, int alg, const uint8_t *key, size_t key_n, uint32_t key_id) {
  IecL2Slot *s;
  int need;
  if (!model) return IEC_ERR_ARG;
  if (alg == 0) {
    l2_lock();
    s = l2_find(model);
    if (s) {
      if (is_sv) {
        s->sv_alg = 0;
        s->sv_kn = 0;
        s->sv_nalg = 0;
        s->sv_nkn = 0;
        s->sv_nkid = 0;
      } else {
        s->goose_alg = 0;
        s->goose_kn = 0;
        s->goose_nalg = 0;
        s->goose_nkn = 0;
        s->goose_nkid = 0;
      }
    }
    l2_unlock();
    return IEC_OK;
  }
  need = l2_key_n(alg);
  if (!key || key_n != (size_t)need || !l2_mac_len(alg) || !key_id) return IEC_ERR_ARG;
  l2_lock();
  s = l2_put(model);
  if (!s) {
    l2_unlock();
    return IEC_ERR_NOMEM;
  }
  if (is_sv) {
    s->sv_alg = alg;
    memcpy(s->sv_key, key, key_n);
    s->sv_kn = key_n;
    s->sv_kid = key_id;
    s->sv_t0 = (uint32_t)time(NULL); /* 本次密钥启用时刻 */
  } else {
    s->goose_alg = alg;
    memcpy(s->goose_key, key, key_n);
    s->goose_kn = key_n;
    s->goose_kid = key_id;
    s->goose_t0 = (uint32_t)time(NULL);
  }
  l2_unlock();
  return IEC_OK;
}

int iec_goose_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id) {
  return l2_set(model, 0, alg, key, key_n, key_id);
}
int iec_sv_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id) {
  return l2_set(model, 1, alg, key, key_n, key_id);
}

/* 登记下一把 62351-6 密钥。alg 为 0 清除。当前密钥仍由 set_sec 替换。 */
static int l2_set_next(IecModel *model, int is_sv, int alg, const uint8_t *key, size_t key_n, uint32_t key_id) {
  IecL2Slot *s;
  int need;
  if (!model) return IEC_ERR_ARG;
  if (alg == 0) {
    l2_lock();
    s = l2_find(model);
    if (s) {
      if (is_sv) {
        s->sv_nalg = 0;
        s->sv_nkn = 0;
        s->sv_nkid = 0;
        s->sv_t1 = 0;
      } else {
        s->goose_nalg = 0;
        s->goose_nkn = 0;
        s->goose_nkid = 0;
        s->goose_t1 = 0;
      }
    }
    l2_unlock();
    return IEC_OK;
  }
  need = l2_key_n(alg);
  if (!key || key_n != (size_t)need || !l2_mac_len(alg) || !key_id) return IEC_ERR_ARG;
  l2_lock();
  s = l2_put(model);
  if (!s) {
    l2_unlock();
    return IEC_ERR_NOMEM;
  }
  if (is_sv) {
    s->sv_nalg = alg;
    memcpy(s->sv_nkey, key, key_n);
    s->sv_nkn = key_n;
    s->sv_nkid = key_id;
    s->sv_t1 = (uint32_t)time(NULL);
  } else {
    s->goose_nalg = alg;
    memcpy(s->goose_nkey, key, key_n);
    s->goose_nkn = key_n;
    s->goose_nkid = key_id;
    s->goose_t1 = (uint32_t)time(NULL);
  }
  l2_unlock();
  return IEC_OK;
}

int iec_goose_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id) {
  return l2_set_next(model, 0, alg, key, key_n, key_id);
}
int iec_sv_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id) {
  return l2_set_next(model, 1, alg, key, key_n, key_id);
}

/* 本模型是否已打开 GOOSE 或 SV 的 62351-6 密钥。 */
int iec_sec_l2_on(IecModel *model, int is_sv) {
  IecL2Slot *s;
  int on;
  if (!model) return 0;
  l2_lock();
  s = l2_find(model);
  on = s && (is_sv ? s->sv_alg : s->goose_alg);
  l2_unlock();
  return on ? 1 : 0;
}

/* Length 之后若 Reserved1 低 12 位或 Reserved2 非 0，按 62351-6 扩展解析。
   无签名帧后面的以太网填充仍走原来的 Reserved 规则。 */
int iec_sec_l2_ext(const uint8_t *frame, size_t len, uint16_t etype, size_t *hdr_off, size_t *apdu_end, size_t *ext_n) {
  size_t off = 0, n, end, i, used = 0;
  uint16_t r1, r2;
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  if (iec_eth_find(frame, len, etype, &off) != 0 || off + 8 > len) return 0;
  n = (size_t)((frame[off + 2] << 8) | frame[off + 3]);
  if (n < 8 || off + n > len) return 0;
  end = off + n;
  r1 = (uint16_t)((frame[off + 4] << 8) | frame[off + 5]);
  r2 = (uint16_t)((frame[off + 6] << 8) | frame[off + 7]);
  if (end >= len) return 0; /* 无后续字节，含仿真位 0x0100 的无签名帧 */
  if (frame[end] != 0xA0) {
    if (r2 == 0 && (r1 == 0 || r1 == 0x0100 || r1 == 0x8000)) return 0; /* 填充 */
    return -1;
  }
  rd.p = frame + end;
  rd.n = len - end;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0xA0) return -1;
  used = rd.off;
  for (i = end + used; i < len; i++)
    if (frame[i]) return -1; /* 扩展后面只允许 0 填充 */
  if ((r1 & 0x0fffu) != used) return -1;
  if (hdr_off) *hdr_off = off;
  if (apdu_end) *apdu_end = end;
  if (ext_n) *ext_n = used;
  return 1;
}

/* 带扩展时核对 Reserved2 CRC。无扩展走原来的 Reserved1/Reserved2 规则。 */
int iec_sec_l2_hdr_ok(const uint8_t *frame, size_t len, uint16_t etype) {
  size_t off = 0, end = 0, ext = 0;
  uint16_t crc, got;
  int has = iec_sec_l2_ext(frame, len, etype, &off, &end, &ext);
  if (has <= 0) return has;
  if (off < 2) return -1;
  crc = iec_sec_crc16(frame + off - 2, 8); /* EtherType 起 8 字节，不含 Reserved2 */
  got = (uint16_t)((frame[off + 6] << 8) | frame[off + 7]);
  if (got != crc) return -1;
  if (ext < 8 || ext > 0x0fff) return -1;
  return 1;
}

static int l2_mac(int alg, const uint8_t *key, size_t kn, const uint8_t iv[16], const uint8_t *p, size_t n, uint8_t *out,
                  size_t out_n) {
  uint8_t full[32];
  if (alg == IEC_SEC_AES_GMAC_128) {
    if (out_n < 16) return -1;
    return iec_sec_aes_gmac(key, kn, iv, p, n, out);
  }
  iec_sec_hmac_sha256(key, kn, p, n, full);
  if (out_n > 32) return -1;
  memcpy(out, full, out_n);
  return 0;
}

/* 加密帧：AAD 为 EtherType 起 10 字节头加上不含 mAC 的扩展，密文是 APDU。 */
static int l2_gcm_tag(const uint8_t *key, size_t kn, const uint8_t iv[16], const uint8_t *frame, size_t off, size_t end,
                      size_t ext_n, size_t mac_n, uint8_t tag[16]) {
  uint8_t aad[10 + 256];
  size_t apdu_n, ext_wo, aad_n;
  if (off < 2 || end < off + 8 || mac_n != 16 || ext_n < mac_n + 2) return -1;
  apdu_n = end - (off + 8);
  ext_wo = ext_n - (2 + mac_n);
  aad_n = 10 + ext_wo;
  if (aad_n > sizeof(aad)) return -1;
  memcpy(aad, frame + off - 2, 10);
  memcpy(aad + 10, frame + end, ext_wo);
  return iec_sec_aes_gcm_tag(key, kn, iv, aad, aad_n, frame + off + 8, apdu_n, tag);
}

static int l2_ber_int(IecBuf *b, uint8_t tag, int64_t v) {
  return iec_buf_int64(b, tag, v);
}

/* 在已组好的以太帧后追加 62351-6 扩展。frame/n 进出；cap 是当前缓冲容量。成功后 *frame 可能换新缓冲。 */
int iec_sec_l2_sign(IecModel *model, int is_sv, uint8_t **frame, size_t *n, size_t *cap) {
  IecL2Slot *s;
  int alg, mac_n;
  uint8_t *key, iv[16], mac[32], ext[256];
  size_t kn, ext_n = 0, off = 0, end = 0, dummy = 0;
  uint32_t kid, t0;
  int64_t ttnk = -1;
  IecBuf auth, body, wrap;
  uint16_t etype, crc, r1;
  uint8_t *out;
  size_t total;
  uint32_t now;
  if (!model || !frame || !*frame || !n || !cap) return IEC_OK;
  l2_lock();
  s = l2_find(model);
  if (!s || (is_sv ? !s->sv_alg : !s->goose_alg)) {
    l2_unlock();
    return IEC_OK;
  }
  alg = is_sv ? s->sv_alg : s->goose_alg;
  key = is_sv ? s->sv_key : s->goose_key;
  kn = is_sv ? s->sv_kn : s->goose_kn;
  kid = is_sv ? s->sv_kid : s->goose_kid;
  if (is_sv) s->sv_iv++;
  else s->goose_iv++;
  now = is_sv ? s->sv_iv : s->goose_iv;
  t0 = is_sv ? s->sv_t0 : s->goose_t0;
  if (!t0) t0 = (uint32_t)time(NULL);
  if (is_sv) {
    if (s->sv_nkid) ttnk = (int64_t)(s->sv_t1 ? s->sv_t1 : (uint32_t)time(NULL));
  } else if (s->goose_nkid) {
    ttnk = (int64_t)(s->goose_t1 ? s->goose_t1 : (uint32_t)time(NULL));
  }
  l2_unlock();
  etype = is_sv ? IEC_ETH_SV : IEC_ETH_GOOSE;
  if (iec_eth_find(*frame, *n, etype, &off) != 0) return IEC_ERR;
  mac_n = l2_mac_len(alg);
  memset(iv, 0, sizeof(iv));
  if (l2_need_iv(alg)) {
    uint32_t t = (uint32_t)time(NULL);
    iv[0] = (uint8_t)(t >> 24);
    iv[1] = (uint8_t)(t >> 16);
    iv[2] = (uint8_t)(t >> 8);
    iv[3] = (uint8_t)t;
    iv[12] = (uint8_t)(now >> 24);
    iv[13] = (uint8_t)(now >> 16);
    iv[14] = (uint8_t)(now >> 8);
    iv[15] = (uint8_t)now;
  }
  if (l2_enc(alg)) {
    size_t apdu_n;
    if (off + 8 > *n) return IEC_ERR;
    apdu_n = *n - (off + 8);
    if (iec_sec_aes_gcm_crypt(key, kn, iv, *frame + off + 8, apdu_n, *frame + off + 8) != 0) return IEC_ERR;
  }
  memset(&auth, 0, sizeof(auth));
  memset(&body, 0, sizeof(body));
  memset(&wrap, 0, sizeof(wrap));
  l2_ber_int(&auth, 0x80, 1);
  l2_ber_int(&auth, 0x81, (int64_t)t0); /* timeOfCurrentKey：密钥启用时刻 */
  l2_ber_int(&auth, 0x82, ttnk); /* 没有下一把密钥时为 -1 */
  if (l2_need_iv(alg)) iec_buf_tlv(&auth, 0x83, iv, 16);
  l2_ber_int(&auth, 0x84, (int64_t)kid);
  {
    size_t at = iec_buf_open(&body, 0xA4);
    iec_buf_bytes(&body, auth.data, auth.len);
    iec_buf_close(&body, at);
  }
  /* 先占位 MAC，算完再填。 */
  iec_buf_tlv(&body, 0x85, mac, (size_t)mac_n);
  {
    size_t at = iec_buf_open(&wrap, 0xA0);
    iec_buf_bytes(&wrap, body.data, body.len);
    iec_buf_close(&wrap, at);
  }
  if (!wrap.data || wrap.len > sizeof(ext)) {
    iec_buf_free(&auth);
    iec_buf_free(&body);
    iec_buf_free(&wrap);
    return IEC_ERR;
  }
  memcpy(ext, wrap.data, wrap.len);
  ext_n = wrap.len;
  iec_buf_free(&auth);
  iec_buf_free(&body);
  iec_buf_free(&wrap);
  total = *n + ext_n;
  out = (uint8_t *)realloc(*frame, total);
  if (!out) return IEC_ERR_NOMEM;
  *frame = out;
  *cap = total;
  memcpy(out + *n, ext, ext_n);
  r1 = (uint16_t)(((out[off + 4] << 8) | out[off + 5]) & 0x8100);
  if (r1 & 0x0100) r1 = (uint16_t)((r1 & (uint16_t)~0x0100) | 0x8000); /* 签名帧仿真改走 62351-6 S 位，低 12 位留给扩展长度 */
  r1 = (uint16_t)(r1 | (ext_n & 0x0fff));
  out[off + 4] = (uint8_t)(r1 >> 8);
  out[off + 5] = (uint8_t)r1;
  if (off < 2) return IEC_ERR;
  crc = iec_sec_crc16(out + off - 2, 8); /* EtherType 起 8 字节，不含 Reserved2 */
  out[off + 6] = (uint8_t)(crc >> 8);
  out[off + 7] = (uint8_t)crc;
  /* MAC 覆盖 EtherType 到扩展末尾，但不含 MAC 的 TLV。 */
  {
    size_t mac_tlv = 2 + (size_t)mac_n;
    size_t signed_n = (*n - (off - 2)) + ext_n - mac_tlv;
    uint8_t *mac_at = out + *n + ext_n - mac_n;
    size_t length = (size_t)((out[off + 2] << 8) | out[off + 3]);
    if (l2_enc(alg)) {
      if (l2_gcm_tag(key, kn, iv, out, off, off + length, ext_n, (size_t)mac_n, mac) != 0) return IEC_ERR;
    } else if (l2_mac(alg, key, kn, iv, out + off - 2, signed_n, mac, (size_t)mac_n) != 0) {
      return IEC_ERR;
    }
    memcpy(mac_at, mac, (size_t)mac_n);
  }
  *n = total;
  (void)end;
  (void)dummy;
  return IEC_OK;
}

/* 解开扩展并校验 MAC。无扩展返回 0。有扩展但校验失败返回 -1。 */
int iec_sec_l2_check(const uint8_t *frame, size_t len, uint16_t etype) {
  size_t off = 0, end = 0, ext_n = 0;
  IecRd rd, body;
  uint8_t tag, t2;
  const uint8_t *v, *v2, *mac = NULL, *ivp = NULL;
  size_t l, l2, mac_n = 0, iv_n = 0;
  uint32_t kid = 0, ver = 0, tcur = 0;
  int64_t ttnk = 0;
  int i, saw_auth = 0, saw_ver = 0, saw_tcur = 0, saw_ttnk = 0, saw_kid = 0, alg = 0;
  uint8_t iv[16], got[32];
  {
    int has = iec_sec_l2_ext(frame, len, etype, &off, &end, &ext_n);
    if (has < 0) return -1;
    if (has == 0) return 0;
  }
  if (iec_sec_l2_hdr_ok(frame, len, etype) < 0) return -1;
  rd.p = frame + end;
  rd.n = ext_n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0xA0 || rd.off != rd.n) return -1;
  body.p = v;
  body.n = l;
  body.off = 0;
  while (iec_rd_tlv(&body, &t2, &v2, &l2) == 0) {
    if (t2 == 0xA4) {
      IecRd a;
      uint8_t t3;
      const uint8_t *v3;
      size_t l3;
      a.p = v2;
      a.n = l2;
      a.off = 0;
      while (iec_rd_tlv(&a, &t3, &v3, &l3) == 0) {
        if (t3 == 0x80) {
          if (iec_rd_uint(v3, l3, &ver) != 0 || ver != 1) return -1;
          saw_ver = 1;
        } else if (t3 == 0x81) {
          if (iec_rd_uint(v3, l3, &tcur) != 0) return -1;
          saw_tcur = 1;
        } else if (t3 == 0x82) {
          if (iec_rd_int64(v3, l3, &ttnk) != 0) return -1;
          saw_ttnk = 1;
        } else if (t3 == 0x83) {
          ivp = v3;
          iv_n = l3;
        } else if (t3 == 0x84) {
          if (iec_rd_uint(v3, l3, &kid) != 0 || !kid) return -1;
          saw_kid = 1;
        }
      }
      saw_auth = 1;
    } else if (t2 == 0x85) {
      mac = v2;
      mac_n = l2;
    }
  }
  if (!saw_auth || !saw_ver || !saw_tcur || !saw_ttnk || !saw_kid || !mac || mac_n < 8) return -1;
  {
    uint32_t now = (uint32_t)time(NULL);
    if (tcur > now + IEC_L2_SKEW) return -1; /* 当前密钥启用时刻不能远在未来 */
    (void)ttnk; /* 下一把密钥是否可用由 KeyID 匹配决定，过期时刻不单独拒帧 */
  }
  memset(iv, 0, sizeof(iv));
  if (ivp && iv_n == 16) memcpy(iv, ivp, 16);
  l2_lock();
  for (i = 0; i < IEC_L2_SLOT_MAX; i++) {
    int try_alg[4];
    uint8_t *try_key[4];
    size_t try_kn[4];
    uint32_t try_id[4];
    int k;
    try_alg[0] = g_l2[i].goose_alg;
    try_key[0] = g_l2[i].goose_key;
    try_kn[0] = g_l2[i].goose_kn;
    try_id[0] = g_l2[i].goose_kid;
    try_alg[1] = g_l2[i].sv_alg;
    try_key[1] = g_l2[i].sv_key;
    try_kn[1] = g_l2[i].sv_kn;
    try_id[1] = g_l2[i].sv_kid;
    try_alg[2] = g_l2[i].goose_nalg;
    try_key[2] = g_l2[i].goose_nkey;
    try_kn[2] = g_l2[i].goose_nkn;
    try_id[2] = g_l2[i].goose_nkid;
    try_alg[3] = g_l2[i].sv_nalg;
    try_key[3] = g_l2[i].sv_nkey;
    try_kn[3] = g_l2[i].sv_nkn;
    try_id[3] = g_l2[i].sv_nkid;
    for (k = 0; k < 4; k++) {
      size_t mac_tlv, signed_n;
      if (!try_alg[k] || try_id[k] != kid) continue;
      if (l2_mac_len(try_alg[k]) != (int)mac_n) continue;
      mac_tlv = 2 + mac_n;
      if (off < 2) continue;
      signed_n = (end - (off - 2)) + ext_n - mac_tlv;
      if (l2_enc(try_alg[k])) {
        if (l2_gcm_tag(try_key[k], try_kn[k], iv, frame, off, end, ext_n, mac_n, got) != 0) continue;
      } else if (l2_mac(try_alg[k], try_key[k], try_kn[k], iv, frame + off - 2, signed_n, got, mac_n) != 0) {
        continue;
      }
      if (memcmp(got, mac, mac_n) == 0) {
        int r, same_last;
        IecL2Slot *slot = &g_l2[i];
        same_last = slot->last_kid == kid && slot->last_mac_n == mac_n && memcmp(slot->last_mac, mac, mac_n) == 0;
        if (!same_last) {
          for (r = 0; r < slot->seen_n; r++) {
            if (slot->seen[r].kid == kid && slot->seen[r].mac_n == mac_n &&
                memcmp(slot->seen[r].mac, mac, mac_n) == 0) {
              l2_unlock();
              return -1; /* 旧 MAC 再次出现视为重放 */
            }
          }
          if (slot->last_mac_n) {
            int at = slot->seen_n < IEC_L2_REPLAY ? slot->seen_n++ : 0;
            if (slot->seen_n >= IEC_L2_REPLAY) {
              memmove(&slot->seen[0], &slot->seen[1], (IEC_L2_REPLAY - 1) * sizeof(slot->seen[0]));
              at = IEC_L2_REPLAY - 1;
            }
            slot->seen[at].kid = slot->last_kid;
            slot->seen[at].mac_n = slot->last_mac_n;
            memcpy(slot->seen[at].mac, slot->last_mac, slot->last_mac_n);
          }
          slot->last_kid = kid;
          slot->last_mac_n = mac_n;
          memcpy(slot->last_mac, mac, mac_n);
        }
        l2_unlock();
        return 1;
      }
    }
  }
  l2_unlock();
  (void)alg;
  return -1;
}

/* 从扩展取出 IV 与 KeyID。 */
static int l2_auth_iv(const uint8_t *frame, size_t end, size_t ext_n, uint8_t iv[16], uint32_t *kid) {
  IecRd rd, body;
  uint8_t tag, t2;
  const uint8_t *v, *v2, *ivp = NULL;
  size_t l, l2, iv_n = 0;
  rd.p = frame + end;
  rd.n = ext_n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0xA0) return -1;
  body.p = v;
  body.n = l;
  body.off = 0;
  memset(iv, 0, 16);
  if (kid) *kid = 0;
  while (iec_rd_tlv(&body, &t2, &v2, &l2) == 0) {
    if (t2 == 0xA4) {
      IecRd a;
      uint8_t t3;
      const uint8_t *v3;
      size_t l3;
      a.p = v2;
      a.n = l2;
      a.off = 0;
      while (iec_rd_tlv(&a, &t3, &v3, &l3) == 0) {
        if (t3 == 0x83) {
          ivp = v3;
          iv_n = l3;
        } else if (t3 == 0x84 && kid) {
          if (iec_rd_uint(v3, l3, kid) != 0) return -1;
        }
      }
    }
  }
  if (ivp && iv_n == 16) memcpy(iv, ivp, 16);
  else return -1;
  return 0;
}

/* 找到能解开该 KeyID 的加密密钥。 */
static int l2_enc_key(uint32_t kid, uint8_t key[16], size_t *kn) {
  int i;
  l2_lock();
  for (i = 0; i < IEC_L2_SLOT_MAX; i++) {
    if (l2_enc(g_l2[i].goose_alg) && g_l2[i].goose_kid == kid && g_l2[i].goose_kn == 16) {
      memcpy(key, g_l2[i].goose_key, 16);
      if (kn) *kn = 16;
      l2_unlock();
      return 1;
    }
    if (l2_enc(g_l2[i].sv_alg) && g_l2[i].sv_kid == kid && g_l2[i].sv_kn == 16) {
      memcpy(key, g_l2[i].sv_key, 16);
      if (kn) *kn = 16;
      l2_unlock();
      return 1;
    }
    if (l2_enc(g_l2[i].goose_nalg) && g_l2[i].goose_nkid == kid && g_l2[i].goose_nkn == 16) {
      memcpy(key, g_l2[i].goose_nkey, 16);
      if (kn) *kn = 16;
      l2_unlock();
      return 1;
    }
    if (l2_enc(g_l2[i].sv_nalg) && g_l2[i].sv_nkid == kid && g_l2[i].sv_nkn == 16) {
      memcpy(key, g_l2[i].sv_nkey, 16);
      if (kn) *kn = 16;
      l2_unlock();
      return 1;
    }
  }
  l2_unlock();
  return 0;
}

int iec_sec_l2_plain(const uint8_t *frame, size_t len, uint16_t etype, uint8_t **out, size_t *out_n) {
  size_t off = 0, end = 0, ext_n = 0, kn = 0, apdu_n;
  uint8_t iv[16], key[16];
  uint32_t kid = 0;
  uint8_t *copy;
  int has;
  if (out) *out = NULL;
  if (out_n) *out_n = 0;
  if (!frame || !out) return -1;
  has = iec_sec_l2_check(frame, len, etype);
  if (has < 0) return -1;
  if (has == 0) return 0;
  if (iec_sec_l2_ext(frame, len, etype, &off, &end, &ext_n) <= 0) return -1;
  if (l2_auth_iv(frame, end, ext_n, iv, &kid) != 0) return 0; /* 无 IV 的签名帧保持明文 APDU */
  if (!l2_enc_key(kid, key, &kn)) return 0;
  copy = (uint8_t *)malloc(len);
  if (!copy) return -1;
  memcpy(copy, frame, len);
  apdu_n = end - (off + 8);
  if (iec_sec_aes_gcm_crypt(key, kn, iv, copy + off + 8, apdu_n, copy + off + 8) != 0) {
    free(copy);
    return -1;
  }
  *out = copy;
  if (out_n) *out_n = len;
  return 1;
}

static _Thread_local uint8_t *g_sv_plain;
static _Thread_local size_t g_sv_plain_n;

int iec_sec_l2_sv_view(const uint8_t *frame, size_t len, const uint8_t **use, size_t *use_n) {
  uint8_t *hold = NULL;
  size_t n = 0;
  int rc;
  if (!use || !use_n) return -1;
  rc = iec_sec_l2_plain(frame, len, IEC_ETH_SV, &hold, &n);
  if (rc < 0) return -1;
  if (rc == 0) {
    *use = frame;
    *use_n = len;
    return 0;
  }
  free(g_sv_plain);
  g_sv_plain = hold;
  g_sv_plain_n = n;
  *use = g_sv_plain;
  *use_n = g_sv_plain_n;
  return 1;
}
