/* osi.c：COTP 连接与 MMS 提取。 */
/* 识别 COTP 连接请求并取出源引用。
   p 当前缓冲；n 长度或个数；src_ref。 */
int iec_osi_cr(const uint8_t *p, size_t n, uint16_t *src_ref) {
  if (!p || n < 7 || p[1] != IEC_COTP_CR) return -1;
  if ((size_t)p[0] + 1u != n) return -1; /* LI 必须刚好覆盖本 TPDU */
  if (p[2] || p[3]) return -1; /* CR 的目的引用必须是 0 */
  if (!p[4] && !p[5]) return -1; /* CR 的源引用不能是 0 */
  if (p[6] != 0) return -1; /* class 0 */
  if (src_ref) *src_ref = (uint16_t)((p[4] << 8) | p[5]);
  return 0;
}

/* 识别 COTP 连接确认。LI 必须刚好覆盖本 TPDU。
   p TPKT 载荷；n 长度。 */
int iec_osi_cc_ok(const uint8_t *p, size_t n) {
  if (!p || n < 7 || p[1] != IEC_COTP_CC) return -1;
  if ((size_t)p[0] + 1u != n) return -1; /* LI 必须刚好覆盖本 TPDU */
  if (!p[2] && !p[3]) return -1; /* CC 的目的引用不能是 0 */
  if (!p[4] && !p[5]) return -1; /* CC 的源引用不能是 0 */
  if (p[6] != 0) return -1; /* class 0 */
  return 0;
}

/* 识别 COTP 断开。LI 必须刚好覆盖本 TPDU。
   p TPKT 载荷；n 长度。 */
int iec_osi_dr_ok(const uint8_t *p, size_t n) {
  if (!p || n < 7 || p[1] != IEC_COTP_DR) return -1;
  if ((size_t)p[0] + 1u != n) return -1; /* LI 必须刚好覆盖本 TPDU */
  return 0;
}

/* 从 COTP CR/CC 取出被叫 TSEL。主叫和被叫 TSEL 都必须出现且只能出现一次。
   p TPKT 载荷；n 长度；sel/sel_n 写出。 */
int iec_osi_cotp_called_tsel(const uint8_t *p, size_t n, const uint8_t **sel, uint8_t *sel_n) {
  size_t i;
  int saw = 0, saw_c1 = 0, saw_sz = 0;
  if (!p || n < 7 || !sel || !sel_n) return -1;
  if (p[1] != IEC_COTP_CR && p[1] != IEC_COTP_CC) return -1;
  if ((size_t)p[0] + 1u != n) return -1;
  i = 7;
  while (i + 2 <= n) {
    uint8_t code = p[i];
    uint8_t ln = p[i + 1];
    if (i + 2u + ln > n) return -1; /* 参数长度不能超出 TPDU */
    if (code == 0xC0) {
      if (saw_sz || ln != 1) return -1; /* TPDU 长度参数只能出现一次且 1 字节 */
      saw_sz = 1;
    } else if (code == IEC_COTP_TSEL) {
      if (saw_c1 || !ln) return -1; /* 主叫 TSEL 只能出现一次且不能空 */
      saw_c1 = 1;
    } else if (code == 0xC2) {
      if (saw || !ln) return -1; /* 被叫 TSEL 只能出现一次且不能空 */
      *sel = p + i + 2;
      *sel_n = ln;
      saw = 1;
    } else
      return -1; /* class 0 连接不能带未知参数 */
    i += 2u + ln;
  }
  if (i != n) return -1; /* 参数区不能剩半截 */
  return (saw && saw_c1) ? 0 : -1; /* 主叫和被叫 TSEL 都必须带 */
}

/* 被叫 TSEL 必须与本端选择子一致。
   p TPKT 载荷；n 长度；a 本端寻址，空则用缺省 0001。 */
int iec_osi_cotp_tsel_ok(const uint8_t *p, size_t n, const IecOsiAddr *a) {
  const uint8_t *sel = NULL;
  uint8_t sel_n = 0;
  IecOsiAddr def;
  if (!a) {
    iec_osi_addr_default(&def);
    a = &def;
  }
  if (!a->tsel_n) return -1;
  if (iec_osi_cotp_called_tsel(p, n, &sel, &sel_n) != 0) return -1;
  if (sel_n != a->tsel_n || memcmp(sel, a->tsel, sel_n) != 0) return -1; /* 被叫 TSEL 必须对上 */
  return 0;
}

/* AARE 顶层 result 必须是接受 0。本库编 0x82，对端也可以用构造 0xA2。
   不能钻进 user-info，否则会把 Initiate 的 0x82 当成 result。
   p 当前缓冲；n 长度；got 见过则置 1。 */
static int aare_result_walk(const uint8_t *p, size_t n, int *got) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x82) {
      uint32_t u = 0;
      if (*got || iec_rd_uint(v, l, &u) != 0 || u != 0) return -1; /* result 只能出现一次且必须接受 */
      *got = 1;
    } else if (tag == 0xA2) {
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      int inner = 0;
      if (*got) return -1;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
        uint32_t u = 0;
        if (t2 != 0x02 && t2 != 0x80) return -1; /* 构造 result 里只能是结果整数 */
        if (inner || iec_rd_uint(v2, l2, &u) != 0 || u != 0) return -1;
        inner = 1;
      }
      if (in.off != in.n || !inner) return -1;
      *got = 1;
    }
  }
  return rd.off == rd.n ? 0 : -1;
}

/* 关联应答用户数据里必须带 AARE，且 result 为接受。
   user 会话用户数据；n 长度。 */
int iec_osi_aare_ok(const uint8_t *user, size_t n) {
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
    if (tag == 0x61 && aare_tags_ok(v, l) == 0) {
      int got = 0;
      if (saw) return -1; /* AARE 只能出现一次 */
      if (acse_mms_ctx(v, l) != 0) return -1; /* AARE 必须带 MMS 应用上下文 */
      if (acse_user_info(v, l, IEC_MMS_PDU_INITIATE_RESP) != 0) return -1; /* AARE 必须带 Initiate-Response */
      if (aare_result_walk(v, l, &got) != 0 || !got) return -1;
      if (aare_diag_ok(v, l) != 0) return -1; /* AARE 必须带 result-source-diagnostic */
      saw = 1;
    } else if (tag & 0x20) {
      /* 表示层 fully-encoded-data 也是 0x61，不能当成 AARE 直接判失败。 */
      if (iec_osi_aare_ok(v, l) == 0) {
        if (saw) return -1;
        saw = 1;
      }
    }
  }
  if (rd.off != rd.n) return -1;
  return saw ? 0 : -1;
}

/* 套上 COTP DT。ses 是会话 SPDU。
   out 输出；ses 会话字节；n 长度。 */
int iec_cotp_dt_wrap(IecBuf *out, const uint8_t *ses, size_t n) {
  uint8_t h[3];
  if (!out || (!ses && n)) return -1;
  h[0] = 2;
  h[1] = IEC_COTP_DT;
  h[2] = 0x80; /* EOT，一条 TSDU 一次发完 */
  if (iec_buf_bytes(out, h, 3) != 0) return -1;
  return n ? iec_buf_bytes(out, ses, n) : 0;
}

/* 解开一条 COTP DT。头必须是 LI=2、0xF0，后面不能剩半截。
   p TPKT 载荷；n 长度；user/user_n 会话字节；eot 写出。 */
int iec_cotp_dt_split(const uint8_t *p, size_t n, const uint8_t **user, size_t *user_n, int *eot) {
  if (!p || n < 3 || p[0] != 2 || p[1] != IEC_COTP_DT) return -1;
  if (p[2] & 0x7F) return -1; /* class 0 的 TPDU 序号必须是 0 */
  if (user) *user = p + 3;
  if (user_n) *user_n = n - 3;
  if (eot) *eot = (p[2] & 0x80) ? 1 : 0;
  return 0;
}

/* 在已编码的会话缓冲前插入 COTP DT。
   ses 会话缓冲，成功后变成 DT+会话。 */
int iec_cotp_dt_prefix(IecBuf *ses) {
  IecBuf tmp;
  int rc;
  if (!ses) return -1;
  memset(&tmp, 0, sizeof(tmp));
  rc = iec_cotp_dt_wrap(&tmp, ses->data, ses->len);
  iec_buf_free(ses);
  if (rc != 0) {
    iec_buf_free(&tmp);
    return -1;
  }
  *ses = tmp;
  return 0;
}

/* 编码 COTP 连接确认。
   out 输出；dst_ref；src_ref。 */
int iec_osi_cc(IecBuf *out, uint16_t dst_ref, uint16_t src_ref) {
  return iec_osi_cc_build(out, dst_ref, src_ref, NULL);
}

/* 解析会话 SPDU，取出用户数据。
   p 当前缓冲；n 长度或个数；si；user 传给回调的指针；user_len。 */
int iec_osi_parse_spdu(const uint8_t *p, size_t n, int *si, const uint8_t **user, size_t *user_len) {
  size_t i, li, end;
  if (!p || n < 2) return -1;
  *si = p[0];
  if (p[1] == IEC_SES_LI_EXT) { /* 扩展长度：LI=0xFF 后跟两字节 */
    if (n < 4) return -1;
    li = ((size_t)p[2] << 8) | p[3];
    i = 4;
  } else {
    li = p[1];
    i = 2;
  }
  if (*si == 1 && li == 0) { /* 数据传送：参数区为空，后面全是表示层 */
    *user = p + i;
    *user_len = n - i;
    return 0;
  }
  end = i + li;
  if (end > n) return -1; /* LI 超出缓冲不能截短当成功 */
  if (end != n) return -1; /* LI 之后不能再夹字节 */
  while (i + 2 <= end) {
    uint8_t pi = p[i];
    size_t pl;
    size_t hdr = 2;
    /* 参数 PI 同样允许 0xFF 扩展长度，否则大 MMS 读响应解不开。 */
    if (p[i + 1] == IEC_SES_LI_EXT) {
      if (i + 4 > end) return -1;
      pl = ((size_t)p[i + 2] << 8) | p[i + 3];
      hdr = 4;
    } else {
      pl = p[i + 1];
    }
    if (i + hdr + pl > end) return -1; /* PI 长度不能超出 LI */
    if (pi == IEC_SES_UDATA) {
      *user = p + i + hdr;
      *user_len = pl;
      if (i + hdr + pl != end) return -1; /* 用户数据 PI 后面不能再夹参数 */
      return 0;
    }
    i += hdr + pl;
  }
  if (i != end) return -1; /* 参数区不能剩半截 PI */
  *user = NULL;
  *user_len = 0;
  return 0;
}

/* CONNECT/ACCEPT 必须带主叫 SSEL；被叫 SSEL 必须与本端选择子一致。
   p 会话 SPDU；n 长度；a 本端寻址，空则用缺省 0001。 */
int iec_osi_ses_ssel_ok(const uint8_t *p, size_t n, const IecOsiAddr *a) {
  size_t i, li, end;
  const uint8_t *sel = NULL;
  uint8_t sel_n = 0;
  int saw = 0, saw_c1 = 0, saw_pgi = 0, saw_req = 0, saw_ud = 0;
  IecOsiAddr def;
  if (!p || n < 2) return -1;
  if (p[0] != IEC_SES_CN && p[0] != IEC_SES_AC) return -1;
  if (!a) {
    iec_osi_addr_default(&def);
    a = &def;
  }
  if (!a->ssel_n) return -1;
  if (p[1] == IEC_SES_LI_EXT) {
    if (n < 4) return -1;
    li = ((size_t)p[2] << 8) | p[3];
    i = 4;
  } else {
    li = p[1];
    i = 2;
  }
  end = i + li;
  if (end > n || end != n) return -1;
  while (i + 2 <= end) {
    uint8_t pi = p[i];
    size_t pl;
    size_t hdr = 2;
    if (p[i + 1] == IEC_SES_LI_EXT) {
      if (i + 4 > end) return -1;
      pl = ((size_t)p[i + 2] << 8) | p[i + 3];
      hdr = 4;
    } else {
      pl = p[i + 1];
    }
    if (i + hdr + pl > end) return -1;
    if (pi == 0x05) {
      if (saw_pgi) return -1; /* Connect/Accept Item 只能出现一次 */
      saw_pgi = 1;
    } else if (pi == 0x14) {
      if (saw_req) return -1; /* 用户需求只能出现一次 */
      saw_req = 1;
    } else if (pi == IEC_SES_UDATA) {
      if (saw_ud || !pl) return -1; /* 用户数据只能出现一次且不能空 */
      saw_ud = 1;
    } else if (pi == 0x33) {
      if (saw_c1 || !pl || pl > 16) return -1; /* 主叫 SSEL 只能出现一次且不能空 */
      saw_c1 = 1;
    } else if (pi == 0x34) {
      if (saw || !pl || pl > 16) return -1; /* 被叫 SSEL 只能出现一次且不能空 */
      sel = p + i + hdr;
      sel_n = (uint8_t)pl;
      saw = 1;
    } else
      return -1; /* CONNECT/ACCEPT 不能带未知参数 */
    i += hdr + pl;
  }
  if (i != end || !saw || !saw_c1 || !saw_pgi || !saw_req || !saw_ud)
    return -1; /* 必须带连接项、用户需求、选择子和用户数据 */
  if (sel_n != a->ssel_n || memcmp(sel, a->ssel, sel_n) != 0) return -1; /* 被叫 SSEL 必须对上 */
  return 0;
}

/* 在会话参数区里找协议选项、版本和用户需求。Connect/Accept Item 是 PGI 5。
   p 参数区；n 长度；saw_ver/saw_req/saw_opt 见过则置 1。 */
static int ses_cn_walk(const uint8_t *p, size_t n, int *saw_ver, int *saw_req, int *saw_opt, int *saw_pgi) {
  size_t i = 0;
  while (i + 2 <= n) {
    uint8_t pi = p[i];
    size_t pl;
    size_t hdr = 2;
    if (p[i + 1] == IEC_SES_LI_EXT) {
      if (i + 4 > n) return -1;
      pl = ((size_t)p[i + 2] << 8) | p[i + 3];
      hdr = 4;
    } else {
      pl = p[i + 1];
    }
    if (i + hdr + pl > n) return -1;
    if (pi == 0x05) {
      if (*saw_pgi) return -1; /* Connect/Accept Item 只能出现一次 */
      if (ses_cn_walk(p + i + hdr, pl, saw_ver, saw_req, saw_opt, saw_pgi) != 0) return -1;
      *saw_pgi = 1;
    } else if (pi == 0x13) {
      if (*saw_opt || pl != 1) return -1; /* 协议选项只能出现一次且 1 字节 */
      *saw_opt = 1;
    } else if (pi == 0x16) {
      if (*saw_ver || pl != 1 || !(p[i + hdr] & 0x02)) return -1; /* 版本必须是 1 字节且含第 2 版 */
      *saw_ver = 1;
    } else if (pi == 0x14) {
      if (*saw_req || pl != 2) return -1; /* 会话用户需求只能出现一次且 2 字节 */
      *saw_req = 1;
    } else if (pi == 0x33 || pi == 0x34 || pi == IEC_SES_UDATA)
      ; /* 选择子和用户数据由其它检查处理 */
    else
      return -1; /* CONNECT/ACCEPT 不能带未知参数 */
    i += hdr + pl;
  }
  return i == n ? 0 : -1;
}

/* CONNECT/ACCEPT 必须带协议选项、会话版本和用户需求。版本必须含第 2 版。
   p 会话 SPDU；n 长度。 */
int iec_osi_ses_cn_ok(const uint8_t *p, size_t n) {
  size_t i, li, end;
  int saw_ver = 0, saw_req = 0, saw_opt = 0, saw_pgi = 0;
  if (!p || n < 2) return -1;
  if (p[0] != IEC_SES_CN && p[0] != IEC_SES_AC) return -1;
  if (p[1] == IEC_SES_LI_EXT) {
    if (n < 4) return -1;
    li = ((size_t)p[2] << 8) | p[3];
    i = 4;
  } else {
    li = p[1];
    i = 2;
  }
  end = i + li;
  if (end > n || end != n) return -1;
  if (ses_cn_walk(p + i, end - i, &saw_ver, &saw_req, &saw_opt, &saw_pgi) != 0) return -1;
  return (saw_pgi && saw_ver && saw_req && saw_opt) ? 0 : -1; /* 必须带连接项、协议选项、版本和用户需求 */
}

/* 判断一个 TLV 是不是 MMS PDU。
   tag BER 标签；v 写入值；n 长度或个数。 */
static int looks_like_mms(uint8_t tag, const uint8_t *v, size_t n) {
  /* Conclude / Initiate / Cancel 允许空内容。0x85/0x86 是 Cancel 的隐式 Unsigned32。 */
  if (tag == IEC_MMS_PDU_INITIATE_REQ || tag == IEC_MMS_PDU_INITIATE_RESP || tag == IEC_MMS_PDU_CONCLUDE_REQ ||
      tag == IEC_MMS_PDU_CONCLUDE_RESP || tag == IEC_MMS_PDU_CONCLUDE_REQ_U || tag == IEC_MMS_PDU_CONCLUDE_RESP_U ||
      tag == IEC_MMS_PDU_CANCEL_REQ || tag == IEC_MMS_PDU_CANCEL_RESP || tag == IEC_MMS_PDU_CANCEL_REQ_U ||
      tag == IEC_MMS_PDU_CANCEL_RESP_U)
    return 1;
  if (!v || n == 0) return 0;
  if (tag == IEC_MMS_PDU_UNCONFIRMED && v[0] == 0xA0) return 1; /* 未确认没有 invokeID；0x02 会把 AE-qualifier 认成报告 */
  if (tag == IEC_MMS_PDU_REJECT && (v[0] == 0x80 || v[0] == 0x02)) return 1;
  /* 确认类 PDU 第一个字段必须是 invokeID INTEGER(0x02)。A2 是 ConfirmedError，A7 是 Cancel-Error，不能漏掉。 */
  if ((tag == IEC_MMS_PDU_CONFIRMED_REQ || tag == IEC_MMS_PDU_CONFIRMED_RESP || tag == IEC_MMS_PDU_CONFIRMED_ERR ||
       tag == IEC_MMS_PDU_CANCEL_ERR) &&
      v[0] == 0x02)
    return 1;
  return 0;
}

/* 在表示层和会话层里找到 MMS PDU。
   p 当前缓冲；n 长度或个数；mms MMS PDU；mms_len。 */
static int walk_mms(const uint8_t *p, size_t n, const uint8_t **mms, size_t *mms_len) {
  IecRd rd;
  int inner;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (rd.off < rd.n) {
    size_t start = rd.off;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) return -1;
    if (looks_like_mms(tag, v, l)) {
      if (rd.off != rd.n) return -2; /* MMS PDU 后面不能剩半截 */
      *mms = p + start;
      *mms_len = rd.off - start;
      return 0;
    }
    if (tag & 0x20) {
      inner = walk_mms(v, l, mms, mms_len);
      if (inner == 0) {
        if (rd.off != rd.n) return -2; /* 装 MMS 的结构后面不能再夹别的 TLV */
        return 0;
      }
      if (inner == -2) return -2; /* 内层 MMS 后面的剩余也算整帧失败 */
    }
  }
  return -1;
}

/* 从会话用户数据里抽出 MMS。
   user 传给回调的指针；n 长度或个数；mms MMS PDU；mms_len。 */
int iec_osi_extract_mms(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len) {
  if (!user || !n) return -1;
  return walk_mms(user, n, mms, mms_len) == 0 ? 0 : -1;
}

/* 关联后的数据传送必须是 fully-encoded-data，PDV 上下文 3，里面一条 MMS。
   user 会话用户数据；n 长度；mms MMS PDU；mms_len。 */
int iec_osi_extract_mms_data(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len) {
  IecRd rd, pdv, one;
  uint8_t tag;
  const uint8_t *v, *pv, *mv;
  size_t l, pl, ml;
  uint32_t ctx = 0;
  int saw_ctx = 0, saw_data = 0;
  if (!user || !n || !mms || !mms_len) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x61) return -1; /* fully-encoded-data */
  if (rd.off != rd.n) return -1;
  pdv.p = v;
  pdv.n = l;
  pdv.off = 0;
  if (iec_rd_tlv(&pdv, &tag, &pv, &pl) != 0 || tag != 0x30) return -1; /* PDV-list 里一条 SEQUENCE */
  if (pdv.off != pdv.n) return -1; /* 数据传送只能有一条 PDV */
  one.p = pv;
  one.n = pl;
  one.off = 0;
  while (iec_rd_tlv(&one, &tag, &mv, &ml) == 0) {
    if (tag == 0x02) {
      if (saw_ctx || iec_rd_uint(mv, ml, &ctx) != 0 || ctx != 3) return -1; /* MMS 表示上下文必须是 3 */
      saw_ctx = 1;
    } else if (tag == 0xA0) {
      if (saw_data) return -1;
      if (walk_mms(mv, ml, mms, mms_len) != 0) return -1;
      saw_data = 1;
    } else
      return -1; /* PDV 只能带上下文号和 single-ASN1-type */
  }
  if (one.off != one.n || !saw_ctx || !saw_data) return -1;
  return 0;
}

/* 在 CP/CPA 里找唯一一份 fully-encoded-data。
   p 当前缓冲；n 长度；fed/fed_n 写出；saw 见过则置 1。 */
static int cp_take_fed(const uint8_t *p, size_t n, const uint8_t **fed, size_t *fed_n, int *saw) {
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
      *fed = v;
      *fed_n = l;
      *saw = 1;
    } else if (tag & 0x20) {
      if (cp_take_fed(v, l, fed, fed_n, saw) != 0) return -1;
    }
  }
  return rd.off == rd.n ? 0 : -1;
}

/* 关联 CP/CPA 必须是一条 PDV，里面一条 ACSE。上下文号可以是 1 或 3。
   user 会话用户数据；n 长度；mms MMS PDU；mms_len。 */
int iec_osi_extract_mms_assoc(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len) {
  IecRd rd, pdv, one;
  uint8_t tag;
  const uint8_t *v, *fed, *pv, *mv;
  size_t l, fed_n, pl, ml;
  uint32_t ctx = 0;
  int saw_fed = 0, saw_ctx = 0, saw_data = 0;
  if (!user || !n || !mms || !mms_len) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x31) {
    return -1; /* 关联用户数据必须是 CP/CPA */
  }
  if (rd.off != rd.n) return -1;
  if (cp_take_fed(v, l, &fed, &fed_n, &saw_fed) != 0 || !saw_fed) return -1;
  pdv.p = fed;
  pdv.n = fed_n;
  pdv.off = 0;
  if (iec_rd_tlv(&pdv, &tag, &pv, &pl) != 0 || tag != 0x30) return -1; /* PDV-list 里一条 SEQUENCE */
  if (pdv.off != pdv.n) return -1; /* 关联只能有一条 PDV */
  one.p = pv;
  one.n = pl;
  one.off = 0;
  while (iec_rd_tlv(&one, &tag, &mv, &ml) == 0) {
    if (tag == 0x02) {
      if (saw_ctx || iec_rd_uint(mv, ml, &ctx) != 0 || (ctx != 1 && ctx != 3))
        return -1; /* 关联表示上下文只能是 1 或 3 */
      saw_ctx = 1;
    } else if (tag == 0xA0) {
      if (saw_data) return -1;
      if (ml >= 2 && (mv[0] == 0x60 || mv[0] == 0x61)) {
        IecRd acse;
        uint8_t atag;
        const uint8_t *abody;
        size_t alen;
        acse.p = mv;
        acse.n = ml;
        acse.off = 0;
        if (iec_rd_tlv(&acse, &atag, &abody, &alen) != 0 || acse.off != acse.n ||
            acse_take_mms(abody, alen, mms, mms_len) != 0)
          return -1; /* 关联 PDV 里是 AARQ/AARE，Initiate 在 user-information */
      } else if (walk_mms(mv, ml, mms, mms_len) != 0)
        return -1;
      saw_data = 1;
    } else {
      return -1; /* PDV 只能带上下文号和 single-ASN1-type */
    }
  }
  if (one.off != one.n || !saw_ctx || !saw_data) return -1;
  return 0;
}
