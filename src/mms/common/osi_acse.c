/* osi.c：AARQ/AARE、数据与 TPKT。 */
/* AARQ 顶层只能带 ISO 8650 规定的字段。
   p 当前缓冲；n 长度。 */
static int aarq_tags_ok(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint8_t seen[256];
  memset(seen, 0, sizeof(seen));
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag != 0x80 && tag != 0xA1 && tag != 0xA2 && tag != 0xA3 && tag != 0xA4 && tag != 0xA5 && tag != 0xA6 &&
        tag != 0xA7 && tag != 0xA8 && tag != 0xA9 && tag != 0x8A && tag != 0x8B && tag != 0xAC && tag != 0xBE)
      return -1; /* AARQ 不能带未知字段 */
    if (seen[tag]) return -1; /* AARQ 字段只能出现一次 */
    seen[tag] = 1;
  }
  return rd.off == rd.n ? 0 : -1;
}

/* AARE 顶层只能带 ISO 8650 规定的字段。
   p 当前缓冲；n 长度。 */
static int aare_tags_ok(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint8_t seen[256];
  memset(seen, 0, sizeof(seen));
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag != 0x80 && tag != 0xA1 && tag != 0x82 && tag != 0xA2 && tag != 0x83 && tag != 0xA3 && tag != 0xA4 &&
        tag != 0xA5 && tag != 0xA6 && tag != 0xA7 && tag != 0x88 && tag != 0x89 && tag != 0x8A && tag != 0x8B &&
        tag != 0xAA && tag != 0xAC && tag != 0xBE)
      return -1; /* AARE 不能带未知字段 */
    if (tag == 0x82 || tag == 0xA2) {
      if (seen[0x82] || seen[0xA2]) return -1; /* result 只能出现一种写法 */
    } else if (tag == 0x83 || tag == 0xA3) {
      if (seen[0x83] || seen[0xA3]) return -1; /* result-source-diagnostic 只能出现一种写法 */
    }
    if (seen[tag]) return -1; /* AARE 字段只能出现一次 */
    seen[tag] = 1;
  }
  return rd.off == rd.n ? 0 : -1;
}

/* user-information 必须是 EXTERNAL，里面一条 single-ASN1-type 的 Initiate。
   p AARQ/AARE 体；n 长度；want Initiate 标签。 */
static int acse_user_info(const uint8_t *p, size_t n, uint8_t want) {
  IecRd rd, ext, enc;
  uint8_t tag, t2, t3;
  const uint8_t *v, *v2, *v3;
  size_t l, l2, l3;
  int got = 0, saw_oid = 0, saw_ref = 0, saw_data = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag != 0xBE) continue;
    if (got) return -1; /* user-information 只能出现一次 */
    ext.p = v;
    ext.n = l;
    ext.off = 0;
    if (iec_rd_tlv(&ext, &t2, &v2, &l2) != 0 || t2 != 0x28) return -1; /* 必须是 EXTERNAL */
    if (ext.off != ext.n) return -1;
    enc.p = v2;
    enc.n = l2;
    enc.off = 0;
    while (iec_rd_tlv(&enc, &t3, &v3, &l3) == 0) {
      if (t3 == 0x06) {
        if (saw_oid || !l3) return -1; /* direct-reference 只能出现一次且不能空 */
        saw_oid = 1;
      } else if (t3 == 0x02) {
        if (saw_ref) return -1; /* indirect-reference 只能出现一次 */
        saw_ref = 1;
      } else if (t3 == 0xA0) {
        IecRd one;
        uint8_t t4;
        const uint8_t *v4;
        size_t l4;
        if (saw_data) return -1;
        one.p = v3;
        one.n = l3;
        one.off = 0;
        if (iec_rd_tlv(&one, &t4, &v4, &l4) != 0 || t4 != want) return -1; /* 必须是 Initiate */
        if (one.off != one.n) return -1;
        saw_data = 1;
      } else
        return -1; /* EXTERNAL 只能带引用和 single-ASN1-type */
    }
    if (enc.off != enc.n || !saw_data) return -1;
    got = 1;
  }
  if (rd.off != rd.n) return -1;
  return got ? 0 : -1;
}

/* 从 AARQ/AARE 的 user-information 取出 Initiate。
   ACSE 标签会和 MMS PDU 撞号，不能在 AARQ 里按 MMS 外形搜索。
   p AARQ 或 AARE 内容；n 长度；mms/mms_len 写出 Initiate PDU。 */
static int acse_take_mms(const uint8_t *p, size_t n, const uint8_t **mms, size_t *mms_len) {
  IecRd rd, ext, enc, one;
  uint8_t tag, t2, t3, t4;
  const uint8_t *v, *v2, *v3, *v4;
  size_t l, l2, l3, l4;
  int got = 0;
  if (!p || !n || !mms || !mms_len) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    int saw_data = 0;
    if (tag != 0xBE) continue;
    if (got) return -1; /* user-information 只能出现一次 */
    ext.p = v;
    ext.n = l;
    ext.off = 0;
    if (iec_rd_tlv(&ext, &t2, &v2, &l2) != 0 || t2 != 0x28) return -1; /* 必须是 EXTERNAL */
    if (ext.off != ext.n) return -1;
    enc.p = v2;
    enc.n = l2;
    enc.off = 0;
    while (iec_rd_tlv(&enc, &t3, &v3, &l3) == 0) {
      if (t3 == 0x06 || t3 == 0x02) continue; /* 引用字段，Initiate 在 single-ASN1-type */
      if (t3 != 0xA0 || saw_data) return -1;
      one.p = v3;
      one.n = l3;
      one.off = 0;
      if (iec_rd_tlv(&one, &t4, &v4, &l4) != 0 || one.off != one.n) return -1;
      if (t4 != IEC_MMS_PDU_INITIATE_REQ && t4 != IEC_MMS_PDU_INITIATE_RESP) return -1;
      *mms = v3;
      *mms_len = l3;
      saw_data = 1;
    }
    if (enc.off != enc.n || !saw_data) return -1;
    got = 1;
  }
  if (rd.off != rd.n) return -1;
  return got ? 0 : -1;
}

/* 关联请求用户数据里必须带且只能带一份 AARQ。
   user 会话用户数据；n 长度。 */
int iec_osi_aarq_ok(const uint8_t *user, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int saw = 0;
  if (!user || !n) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x60) {
      if (saw) return -1; /* AARQ 只能出现一次 */
      if (aarq_tags_ok(v, l) != 0) return -1; /* AARQ 不能带未知字段 */
      if (acse_top_once(v, l, 0x80) != 0) return -1; /* AARQ 必须带协议版本 */
      if (aarq_ver_bits_ok(v, l) != 0) return -1; /* 协议版本必须含 version1 */
      if (acse_mms_ctx(v, l) != 0) return -1; /* AARQ 必须带 MMS 应用上下文 */
      if (acse_user_info(v, l, IEC_MMS_PDU_INITIATE_REQ) != 0) return -1; /* AARQ 必须带 Initiate-Request */
      saw = 1;
    } else if (tag & 0x20) {
      if (iec_osi_aarq_ok(v, l) == 0) {
        if (saw) return -1;
        saw = 1;
      }
    }
  }
  if (rd.off != rd.n) return -1;
  return saw ? 0 : -1;
}

/* 在关联用户数据里找到唯一一份 AARQ。
   user 会话用户数据；n 长度；body/body_n 写出 AARQ 内容。 */
static int find_aarq(const uint8_t *user, size_t n, const uint8_t **body, size_t *body_n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int saw = 0;
  if (!user || !n || !body || !body_n) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x60) {
      if (saw) return -1;
      *body = v;
      *body_n = l;
      saw = 1;
    } else if (tag & 0x20) {
      if (find_aarq(v, l, body, body_n) == 0) {
        if (saw) return -1;
        saw = 1;
      }
    }
  }
  if (rd.off != rd.n) return -1;
  return saw ? 0 : -1;
}

/* 本端配置了被叫 AP-title 或 AE-qualifier 时，AARQ 必须带上相同值。
   user 会话用户数据；n 长度；a 本端 OSI，可空。 */
int iec_osi_aarq_ap_ok(const uint8_t *user, size_t n, const IecOsiAddr *a) {
  const uint8_t *body = NULL;
  size_t body_n = 0;
  IecRd rd, inner;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  int saw_ap = 0, saw_ae = 0, ae = -1;
  const uint8_t *oid = NULL;
  size_t oid_n = 0;
  if (!a) return 0;
  if (!a->ap_title_n && a->ae_qual < 0) return 0; /* 本端没配这两项就不核对 */
  if (find_aarq(user, n, &body, &body_n) != 0) return -1;
  rd.p = body;
  rd.n = body_n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA2) {
      if (saw_ap) return -1;
      inner.p = v;
      inner.n = l;
      inner.off = 0;
      if (iec_rd_tlv(&inner, &t2, &v2, &l2) != 0 || t2 != 0x06 || !l2) return -1;
      if (inner.off != inner.n) return -1; /* AP-title 里只能有一条 OID */
      oid = v2;
      oid_n = l2;
      saw_ap = 1;
    } else if (tag == 0xA3) {
      uint32_t q = 0;
      if (saw_ae) return -1;
      inner.p = v;
      inner.n = l;
      inner.off = 0;
      if (iec_rd_tlv(&inner, &t2, &v2, &l2) != 0 || t2 != 0x02) return -1;
      if (iec_rd_uint(v2, l2, &q) != 0 || q > 65535) return -1;
      if (inner.off != inner.n) return -1;
      ae = (int)q;
      saw_ae = 1;
    }
  }
  if (rd.off != rd.n) return -1;
  if (a->ap_title_n) {
    if (!saw_ap || oid_n != a->ap_title_n || memcmp(oid, a->ap_title, oid_n) != 0) return -1;
  }
  if (a->ae_qual >= 0) {
    if (!saw_ae || ae != a->ae_qual) return -1;
  }
  return 0;
}

/* 从 AARQ 取出 GraphicString 口令。
   user 会话用户数据；n 长度；dst/cap 写出。找到返回 0。 */
int iec_osi_aarq_password(const uint8_t *user, size_t n, char *dst, size_t cap) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  if (!user || !dst || cap == 0) return -1;
  dst[0] = 0;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xAC) {
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t n2;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &n2) == 0) {
        if ((t2 == 0x80 || t2 == 0x8A || t2 == 0x13) && n2) {
          /* 装不下失败，不截断，避免和错误口令误比。口令只能 ISO 646 可打印。 */
          if (dst[0]) return -1; /* 口令只能出现一次 */
          if (!iec_vis_charset_ok(v2, n2) || iec_copy_vis_fit(v2, n2, dst, cap) != 0) return -1;
          if (in.off != in.n) return -1; /* 口令后面不能再夹别的 TLV */
          return 0;
        }
        if ((t2 & 0x20) && iec_osi_aarq_password(v2, n2, dst, cap) == 0) {
          if (in.off != in.n) return -1;
          return 0;
        }
      }
      if (in.off != in.n) return -1;
    }
    if ((tag & 0x20) && iec_osi_aarq_password(v, l, dst, cap) == 0) {
      if (rd.off != rd.n) return -1; /* 装口令的结构后面不能再夹别的 TLV */
      return 0;
    }
  }
  if (rd.off != rd.n) return -1;
  return dst[0] ? 0 : -1;
}

/* 会话 Abort，SI=25。 */
int iec_osi_abort(IecBuf *out) {
  return iec_buf_bytes(out, "\x19\x00", 2);
}
/* 会话 Abort Accept，SI=26。 */
int iec_osi_abort_accept(IecBuf *out) {
  return iec_buf_bytes(out, "\x1a\x00", 2);
}

/* CP/CPA 里必须同时出现 ACSE 和 MMS 抽象语法 OID。上下文号可以互换。
   p 当前缓冲；n 长度；acse/mms 见过则置 1。 */
static int cp_oid_walk(const uint8_t *p, size_t n, int *acse, int *mms) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x06) {
      if (l == sizeof(OID_ACSE) && memcmp(v, OID_ACSE, sizeof(OID_ACSE)) == 0) *acse = 1;
      if (l == sizeof(OID_MMS_ABSTRACT) && memcmp(v, OID_MMS_ABSTRACT, sizeof(OID_MMS_ABSTRACT)) == 0) *mms = 1;
    } else if (tag & 0x20) {
      if (cp_oid_walk(v, l, acse, mms) != 0) return -1;
    }
  }
  return rd.off == rd.n ? 0 : -1;
}

/* CP/CPA 里必须有且只能有一份 fully-encoded-data。
   p 当前缓冲；n 长度；saw 见过则置 1。 */
static int cp_fed_walk(const uint8_t *p, size_t n, int *saw) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x61) {
      if (*saw) return -1; /* fully-encoded-data 只能出现一次 */
      *saw = 1;
    } else if (tag & 0x20) {
      if (cp_fed_walk(v, l, saw) != 0) return -1;
    }
  }
  return rd.off == rd.n ? 0 : -1;
}

/* 表示上下文定义必须带上下文号、抽象语法，传送语法必须是 BER。
   p 0xA4 内容；n 长度。 */
static int cp_ctx_list_ok(const uint8_t *p, size_t n) {
  IecRd rd, one, ts;
  uint8_t tag, t2, t3;
  const uint8_t *v, *v2, *v3;
  size_t l, l2, l3;
  int nctx = 0;
  uint32_t ids[16];
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    int saw_id = 0, saw_abs = 0, saw_ber = 0, saw_ts = 0, nts = 0, k;
    uint32_t id = 0;
    if (tag != 0x30) return -1; /* 上下文定义必须是 SEQUENCE */
    one.p = v;
    one.n = l;
    one.off = 0;
    while (iec_rd_tlv(&one, &t2, &v2, &l2) == 0) {
      if (t2 == 0x02) {
        if (saw_id || iec_rd_uint(v2, l2, &id) != 0 || !id) return -1; /* 上下文号不能是 0 */
        for (k = 0; k < nctx; k++)
          if (ids[k] == id) return -1; /* 上下文号不能重复 */
        saw_id = 1;
      } else if (t2 == 0x06) {
        if (saw_abs || !l2) return -1; /* 抽象语法 OID 不能空 */
        saw_abs = 1;
      } else if (t2 == 0x30) {
        if (saw_ts) return -1; /* 传送语法表只能出现一次 */
        saw_ts = 1;
        ts.p = v2;
        ts.n = l2;
        ts.off = 0;
        while (iec_rd_tlv(&ts, &t3, &v3, &l3) == 0) {
          if (t3 != 0x06) return -1;
          nts++;
          if (l3 == sizeof(OID_BER) && memcmp(v3, OID_BER, sizeof(OID_BER)) == 0) saw_ber = 1;
        }
        if (ts.off != ts.n || nts != 1 || !saw_ber) return -1; /* 传送语法只能是一条 BER */
      } else
        return -1;
    }
    if (one.off != one.n || !saw_id || !saw_abs || !saw_ts || !saw_ber) return -1;
    if (nctx >= 16) return -1;
    ids[nctx++] = id;
  }
  if (rd.off != rd.n || nctx < 2) return -1; /* 至少要有 ACSE 和 MMS 两个上下文 */
  return 0;
}

/* CPA 上下文结果表：每条必须接受，传送语法若带则必须是 BER。
   p 0xA5 内容；n 长度。 */
static int cp_res_list_ok(const uint8_t *p, size_t n) {
  IecRd rd, one;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  int nres = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    int saw_res = 0, saw_ts = 0;
    if (tag != 0x30) return -1; /* 结果项必须是 SEQUENCE */
    one.p = v;
    one.n = l;
    one.off = 0;
    while (iec_rd_tlv(&one, &t2, &v2, &l2) == 0) {
      uint32_t u = 0;
      if (t2 == 0x02 || t2 == 0x80) {
        if (saw_res || iec_rd_uint(v2, l2, &u) != 0 || u != 0) return -1; /* 结果必须是接受 0 */
        saw_res = 1;
      } else if (t2 == 0x06) {
        if (saw_ts || l2 != sizeof(OID_BER) || memcmp(v2, OID_BER, sizeof(OID_BER)) != 0) return -1;
        saw_ts = 1;
      } else
        return -1;
    }
    if (one.off != one.n || !saw_res) return -1;
    nres++;
  }
  if (rd.off != rd.n || nres < 2) return -1; /* 至少要有 ACSE 和 MMS 两条结果 */
  return 0;
}

/* CP/CPA 必须是正常模式，带上下文表和 fully-encoded-data。
   p CP/CPA 体；n 长度。 */
static int cp_struct_ok(const uint8_t *p, size_t n) {
  IecRd rd, mode, normal;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  int saw_mode = 0, saw_norm = 0, saw_ctx = 0, saw_fed = 0;
  int saw_ver = 0, saw_cgp = 0, saw_cdp = 0, saw_rgp = 0, saw_res = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA0) {
      uint32_t mv = 0;
      if (saw_mode) return -1;
      mode.p = v;
      mode.n = l;
      mode.off = 0;
      if (iec_rd_tlv(&mode, &t2, &v2, &l2) != 0 || t2 != 0x80) return -1;
      if (iec_rd_uint(v2, l2, &mv) != 0 || mv != 1) return -1; /* 必须是正常模式 */
      if (mode.off != mode.n) return -1;
      saw_mode = 1;
    } else if (tag == 0xA2) {
      if (saw_norm) return -1;
      normal.p = v;
      normal.n = l;
      normal.off = 0;
      while (iec_rd_tlv(&normal, &t2, &v2, &l2) == 0) {
        if (t2 == 0xA4) {
          if (saw_ctx) return -1;
          if (cp_ctx_list_ok(v2, l2) != 0) return -1;
          saw_ctx = 1;
        } else if (t2 == 0xA5) {
          if (saw_res) return -1; /* 上下文结果表只能出现一次 */
          if (cp_res_list_ok(v2, l2) != 0) return -1;
          saw_res = 1;
        } else if (t2 == 0x61) {
          if (saw_fed) return -1;
          saw_fed = 1;
        } else if (t2 == 0x80) {
          if (saw_ver || !l2) return -1; /* 协议版本只能出现一次且不能空 */
          saw_ver = 1;
        } else if (t2 == 0x81) {
          if (saw_cgp || !l2) return -1; /* 主叫 PSEL 只能出现一次且不能空 */
          saw_cgp = 1;
        } else if (t2 == 0x82) {
          if (saw_cdp || !l2) return -1; /* 被叫 PSEL 只能出现一次且不能空 */
          saw_cdp = 1;
        } else if (t2 == 0x83) {
          if (saw_rgp || !l2) return -1; /* 响应 PSEL 只能出现一次且不能空 */
          saw_rgp = 1;
        } else
          return -1; /* 正常模式参数不能带未知字段 */
      }
      if (normal.off != normal.n || !saw_fed) return -1;
      if (!saw_ctx || !saw_cgp || !saw_cdp) return -1; /* 必须带上下文表和主叫/被叫 PSEL */
      saw_norm = 1;
    } else
      return -1; /* CP/CPA 只能带模式选择和正常模式参数 */
  }
  if (rd.off != rd.n || !saw_mode || !saw_norm) return -1;
  return 0;
}

/* 关联会话用户数据必须是一份表示层 CP/CPA（0x31）。
   user 会话用户数据；n 长度。 */
int iec_osi_cp_ok(const uint8_t *user, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int saw = 0, acse = 0, mms = 0;
  if (!user || n < 2) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x31) return -1;
  if (rd.off != rd.n) return -1; /* CP 后面不能再夹字节 */
  if (cp_struct_ok(v, l) != 0) return -1; /* 必须是正常模式、上下文表和 fully-encoded-data */
  if (cp_fed_walk(v, l, &saw) != 0 || !saw) return -1; /* 必须带 fully-encoded-data */
  if (cp_oid_walk(v, l, &acse, &mms) != 0 || !acse || !mms)
    return -1; /* 表示上下文必须同时有 ACSE 和 MMS */
  return 0;
}

/* 从 CP/CPA 取出被叫 PSEL（正常模式 0x82）。
   user 会话用户数据；n 长度；sel/sel_n 写出。 */
static int cp_called_psel(const uint8_t *user, size_t n, const uint8_t **sel, uint8_t *sel_n) {
  IecRd rd, body, normal;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  if (!user || n < 2 || !sel || !sel_n) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x31 || rd.off != rd.n) return -1;
  body.p = v;
  body.n = l;
  body.off = 0;
  while (iec_rd_tlv(&body, &tag, &v, &l) == 0) {
    if (tag != 0xA2) continue;
    normal.p = v;
    normal.n = l;
    normal.off = 0;
    while (iec_rd_tlv(&normal, &t2, &v2, &l2) == 0) {
      if (t2 != 0x82) continue;
      if (!l2 || l2 > 255) return -1;
      *sel = v2;
      *sel_n = (uint8_t)l2;
      return 0;
    }
  }
  return -1;
}

/* 关联 CP/CPA 的被叫 PSEL 必须与本端选择子一致。
   user 会话用户数据；n 长度；a 本端 OSI，空则按缺省 00 00 00 01。 */
int iec_osi_cp_psel_ok(const uint8_t *user, size_t n, const IecOsiAddr *a) {
  const uint8_t *sel = NULL;
  uint8_t sel_n = 0;
  const uint8_t *want = a && a->psel_n ? a->psel : (const uint8_t *)"\x00\x00\x00\x01";
  uint8_t want_n = a && a->psel_n ? a->psel_n : 4;
  if (cp_called_psel(user, n, &sel, &sel_n) != 0) return -1;
  if (sel_n != want_n || memcmp(sel, want, sel_n) != 0) return -1;
  return 0;
}
/* 把 MMS 放进会话数据传送。
   out 输出；mms MMS PDU；n 长度或个数。 */
int iec_osi_data(IecBuf *out, const uint8_t *mms, size_t n) {
  IecBuf pdv;
  memset(&pdv, 0, sizeof(pdv));
  add_pdv(&pdv, mms, n);
  {
    IecBuf ses;
    memset(&ses, 0, sizeof(ses));
    iec_buf_bytes(&ses, "\x01\x00", 2); /* 会话 SI=1 数据传送，LI=0 表示用户数据跟在后面 */
    iec_buf_bytes(&ses, pdv.data, pdv.len);
    iec_buf_free(&pdv);
    if (iec_cotp_dt_wrap(out, ses.data, ses.len) != 0) {
      iec_buf_free(&ses);
      return -1;
    }
    iec_buf_free(&ses);
  }
  return 0;
}

/* 套上 RFC 1006 TPKT，版本 3。
   dst 调用方缓冲；payload 帧内用户数据；n 长度或个数。 */
int iec_tpkt_wrap(IecBuf *dst, const uint8_t *payload, size_t n) {
  uint8_t h[4];
  uint16_t L = (uint16_t)(n + 4);
  h[0] = 3;
  h[1] = 0;
  h[2] = (uint8_t)(L >> 8);
  h[3] = (uint8_t)L;
  if (iec_buf_bytes(dst, h, 4) != 0) return -1;
  return iec_buf_bytes(dst, payload, n);
}

