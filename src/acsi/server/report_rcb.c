/* report.c：报告解析与 RCB 设置。 */
/* 在 BER 里找唯一一条看起来像报告内容的结构（0xA2 且首字段是可见字符串）。 */
static int find_rpt_body(const uint8_t *p, size_t n, const uint8_t **body, size_t *bn) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  int found = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &val, &l) == 0) {
    if (tag == 0xA2 && l >= 2 && val[0] == 0x8A) {
      if (found) return -1; /* 一份信息报告只能有一条报告体 */
      *body = val;
      *bn = l;
      found = 1;
      if (rd.off != rd.n) return -1; /* 报告体后面不能再夹别的项 */
    } else if (tag & 0x20) {
      if (find_rpt_body(val, l, body, bn) == 0) {
        if (found) return -1; /* 一份信息报告只能有一条报告体 */
        found = 1;
        if (rd.off != rd.n) return -1; /* 报告体后面不能再夹别的项 */
      }
    }
  }
  if (rd.off != rd.n) return -1; /* 半截 TLV 不能当成功 */
  return found ? 0 : -1;
}

/* 报告包含位：第一字节是未用位数，第一位在最高位。 */
static int rpt_incl_on(const uint8_t *val, size_t l, int i) {
  int unused, nbits;
  if (!val || l < 2 || i < 0) return 0;
  unused = val[0];
  nbits = (int)(l - 1) * 8 - unused;
  if (i >= nbits) return 0;
  return (val[1 + i / 8] & (uint8_t)(0x80 >> (i % 8))) != 0;
}

/* 从包含位取出 32 位。 */
static uint32_t rpt_incl_u32(const uint8_t *val, size_t l) {
  uint32_t bits = 0;
  int i;
  for (i = 0; i < 32; i++)
    if (rpt_incl_on(val, l, i)) bits |= (1u << i);
  return bits;
}

/* 把线上触发原因转成本库 IEC_TRG_*。 */
static uint8_t reason_from_wire(uint32_t b) {
  uint8_t t = 0;
  if (b & 0x02u) t |= (uint8_t)IEC_TRG_DCHG;
  if (b & 0x04u) t |= (uint8_t)IEC_TRG_QCHG;
  if (b & 0x08u) t |= (uint8_t)IEC_TRG_DUPD;
  if (b & 0x10u) t |= (uint8_t)IEC_TRG_INTEGRITY;
  if (b & 0x20u) t |= (uint8_t)IEC_TRG_GI;
  return t;
}


/* 解开报告。incl_bits/reason_full 可空，用于成员超过 IecRptPdu 定长字段时。
   pdu/len 报文；out/data/cap/data_len 同 iec_report_parse；
   incl_bits 包含位缓冲；incl_cap 字节容量；nbits 位数，可空；
   reason_full 各成员原因；reason_cap 容量；nmem_out 成员数，可空。 */
static int report_parse_ex(const uint8_t *pdu, size_t len, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len,
                           uint8_t *incl_bits, size_t incl_cap, int *nbits, uint8_t *reason_full, size_t reason_cap,
                           int *nmem_out) {
  const uint8_t *body = NULL;
  size_t bn = 0;
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  uint16_t opt = 0;
  int nmem = 0, i, nset;
  uint32_t bits = 0;
  int blen = 0;
  const uint8_t *incl = NULL;
  size_t incl_n = 0;
  size_t dused = 0;
  if (data_len) *data_len = 0;
  if (nbits) *nbits = 0;
  if (nmem_out) *nmem_out = 0;
  if (!pdu || !len) return IEC_ERR_ARG;
  if (out) memset(out, 0, sizeof(*out));
  if (find_rpt_body(pdu, len, &body, &bn) != 0) return IEC_ERR_PARSE;
  rd.p = body;
  rd.n = bn;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8A) return IEC_ERR_PARSE;
  if (!l || !iec_vis_charset_ok(val, l)) return IEC_ERR_PARSE; /* RptID 不能空，且只能 ISO 646 可打印 */
  if (out && iec_copy_vis_fit(val, l, out->rpt_id, sizeof(out->rpt_id)) != 0) return IEC_ERR_PARSE;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x84) return IEC_ERR_PARSE;
  if (iec_rd_bitstr(val, l, &bits, &blen) != 0) return IEC_ERR_PARSE;
  if (blen != 9 && blen != 10) return IEC_ERR_PARSE; /* OptFlds 第 1 版 9 位，之后 10 位 */
  if (bits & ~0x3FEu) return IEC_ERR_PARSE; /* bit0 保留，第 10 位以后未定义 */
  opt = (uint16_t)bits;
  if (out) out->optflds = opt;
  if (opt & IEC_RPT_SEQ) {
    uint32_t u = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0 ||
        u > 65535u)
      return IEC_ERR_PARSE; /* SqNum 是 16 位 */
    if (out) out->sq_num = (uint16_t)u;
  }
  if (opt & IEC_RPT_TIME) {
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8C || l != 6) return IEC_ERR_PARSE; /* TimeOfEntry 是 6 字节 BinaryTime */
    if (out) {
      iec_btime6_to_utc(val, l, out->entry_time);
      out->has_time = 1;
    }
  }
  if (opt & IEC_RPT_DATASET) {
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8A) return IEC_ERR_PARSE;
    if (!l || !iec_vis_charset_ok(val, l)) return IEC_ERR_PARSE; /* DatSet 不能空，且只能 ISO 646 可打印 */
    if (out && iec_copy_vis_fit(val, l, out->datset, sizeof(out->datset)) != 0) return IEC_ERR_PARSE;
  }
  if (opt & IEC_RPT_BUFOVFL) {
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x83 || l != 1) return IEC_ERR_PARSE;
    if (out) out->buf_ovfl = val[0] ? 1 : 0;
  }
  if (opt & IEC_RPT_ENTRYID) {
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x89 || l != 8) return IEC_ERR_PARSE;
    if (out) {
      memcpy(out->entry_id, val, 8);
      out->has_entry = 1;
    }
  }
  if (opt & IEC_RPT_CONFREV) {
    uint32_t u = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0)
      return IEC_ERR_PARSE;
    if (out) out->conf_rev = u;
  }
  if (opt & IEC_RPT_SEGMENT) {
    uint32_t u = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0 ||
        u > 65535u)
      return IEC_ERR_PARSE; /* SubSeqNum 是 16 位 */
    if (out) out->sub_sq = (uint16_t)u;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x83 || l != 1) return IEC_ERR_PARSE;
    if (out) out->more_seg = val[0] ? 1 : 0;
  }
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x84 || l < 1 || val[0] > 7) return IEC_ERR_PARSE;
  incl = val;
  incl_n = l;
  if (l >= 2) {
    int unused = val[0];
    blen = (int)(l - 1) * 8 - unused;
    if (blen < 0) return IEC_ERR_PARSE;
    if (unused && (val[l - 1] & (uint8_t)((1u << unused) - 1u))) return IEC_ERR_PARSE; /* 未用位必须为 0 */
  } else if (val[0] != 0)
    return IEC_ERR_PARSE; /* 只有 unused 字节时位宽必须为 0 */
  bits = rpt_incl_u32(val, l);
  nmem = blen;
  if (out) {
    out->inclusion = bits;
    out->nmem = nmem;
  }
  if (nbits) *nbits = nmem;
  if (nmem_out) *nmem_out = nmem;
  if (incl_bits) {
    int nbytes = nmem > 0 ? (nmem + 7) / 8 : 0;
    int bi;
    if ((size_t)nbytes > incl_cap) return IEC_ERR_ARG;
    if (nbytes) memset(incl_bits, 0, (size_t)nbytes);
    for (bi = 0; bi < nmem; bi++) {
      if (rpt_incl_on(incl, incl_n, bi)) incl_bits[bi / 8] |= (uint8_t)(1u << (bi % 8));
    }
  }
  if (reason_full && nmem > 0) {
    if ((size_t)nmem > reason_cap) return IEC_ERR_ARG;
    memset(reason_full, 0, (size_t)nmem);
  }
  nset = 0;
  for (i = 0; i < nmem; i++)
    if (rpt_incl_on(incl, incl_n, i)) nset++;
  if (opt & IEC_RPT_DATAREF) {
    for (i = 0; i < nset; i++) {
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8A) return IEC_ERR_PARSE;
      if (!l || !iec_vis_charset_ok(val, l)) return IEC_ERR_PARSE; /* dataRef 不能空，且只能 ISO 646 可打印 */
    }
  }
  for (i = 0; i < nset; i++) {
    size_t start = rd.off;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0) return IEC_ERR_PARSE;
    if (tag != IEC_MMS_DATA_BOOL && tag != IEC_MMS_DATA_BITSTR && tag != IEC_MMS_DATA_INT &&
        tag != IEC_MMS_DATA_UINT && tag != IEC_MMS_DATA_FLOAT && tag != IEC_MMS_DATA_OCTET &&
        tag != IEC_MMS_DATA_VIS && tag != IEC_MMS_DATA_UTF8 && tag != IEC_MMS_DATA_UTC &&
        tag != IEC_MMS_DATA_BTIME && tag != IEC_MMS_DATA_ARRAY && tag != IEC_MMS_DATA_STRUCT &&
        tag != IEC_ASN_ENUMERATED)
      return IEC_ERR_PARSE; /* 报告成员必须是 MMS Data */
    {
      size_t tl = rd.off - start;
      if (data && dused + tl <= cap) {
        memcpy(data + dused, rd.p + start, tl);
        dused += tl;
      } else if (data && tl > cap - dused) {
        return IEC_ERR_ARG;
      }
    }
  }
  if (opt & IEC_RPT_REASON) {
    for (i = 0; i < nset; i++) {
      uint32_t rb = 0;
      int rbl = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || iec_rd_bitstr(val, l, &rb, &rbl) != 0) return IEC_ERR_PARSE;
      if (rbl != 6 || (rb & ~0x3Eu)) return IEC_ERR_PARSE; /* ReasonCode 必须 6 位，bit0 保留 */
      if (out || reason_full) {
        int mi, seen = 0;
        for (mi = 0; mi < nmem; mi++) {
          if (!rpt_incl_on(incl, incl_n, mi)) continue;
          if (seen == i) {
            uint8_t rc = reason_from_wire(rb);
            if (out && mi < (int)sizeof(out->reason)) out->reason[mi] = rc;
            if (reason_full && mi >= 0 && (size_t)mi < reason_cap) reason_full[mi] = rc;
            break;
          }
          seen++;
        }
      }
    }
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE; /* 报告体必须刚好走完 */
  if (data_len) *data_len = dused;
  return IEC_OK;
}

/* 解开收到的报告报文（可带 MMS 外壳或仅报告结构）。写出报告标识、可选字段、分段序号等；data 写成员数据。 */
int iec_report_parse(const uint8_t *pdu, size_t len, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len) {
  return report_parse_ex(pdu, len, out, data, cap, data_len, NULL, 0, NULL, NULL, 0, NULL);
}

/* 解开包含位。bits 按 bit0 对应成员 0 打包。
   pdu/len 报告；bits 输出；cap 容量；nbits 位数，可空。 */
int iec_report_inclusion(const uint8_t *pdu, size_t len, uint8_t *bits, size_t cap, int *nbits) {
  return report_parse_ex(pdu, len, NULL, NULL, 0, NULL, bits, cap, nbits, NULL, 0, NULL);
}

/* 解开各成员触发原因。没有 ReasonCode 时全 0。
   pdu/len 报告；reason 输出；cap 容量；nmem 成员数，可空。 */
int iec_report_reason(const uint8_t *pdu, size_t len, uint8_t *reason, size_t cap, int *nmem) {
  return report_parse_ex(pdu, len, NULL, NULL, 0, NULL, NULL, 0, NULL, reason, cap, nmem);
}

/* 把一段报告拼进调用方缓冲。第一段 acc 须先清零。后续段 RptID 必须相同，SubSeqNum 必须加一。
   acc/data/cap/data_len 累计结果；pdu/len 本段报文。 */
int iec_report_reasm(IecRptPdu *acc, uint8_t *data, size_t cap, size_t *data_len, const uint8_t *pdu, size_t len) {
  IecRptPdu rp;
  uint8_t *tmp;
  size_t dn = 0, used;
  int rc;
  if (!acc || !data_len || !pdu) return IEC_ERR_ARG;
  if (cap && !data) return IEC_ERR_ARG;
  tmp = (uint8_t *)malloc(cap ? cap : 1);
  if (!tmp) return IEC_ERR_NOMEM;
  memset(&rp, 0, sizeof(rp));
  rc = iec_report_parse(pdu, len, &rp, tmp, cap, &dn);
  if (rc != IEC_OK) {
    free(tmp);
    return rc;
  }
  used = *data_len;
  if (!acc->rpt_id[0] && used == 0) {
    *acc = rp;
    if (dn) memcpy(data, tmp, dn);
    *data_len = dn;
    free(tmp);
    return IEC_OK;
  }
  if (strcmp(acc->rpt_id, rp.rpt_id) != 0) {
    free(tmp);
    return IEC_ERR_PARSE;
  }
  if (rp.sub_sq != (uint16_t)(acc->sub_sq + 1)) {
    free(tmp);
    return IEC_ERR_PARSE;
  }
  if (used + dn > cap) {
    free(tmp);
    return IEC_ERR_NOMEM;
  }
  if (dn) memcpy(data + used, tmp, dn);
  *data_len = used + dn;
  acc->sub_sq = rp.sub_sq;
  acc->more_seg = rp.more_seg;
  acc->inclusion |= rp.inclusion;
  if (rp.nmem > acc->nmem) acc->nmem = rp.nmem;
  free(tmp);
  return IEC_OK;
}

/* 取报告实例。空指针或越界返回 NULL。 */
static IecRcb *rcb_mut(IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nrcb) return NULL;
  return &model->rcbs[index];
}

/* 装置侧写 OptFlds。使能中不能改；改了 ConfRev 加一。 */
int iec_report_set_optflds(IecModel *model, int index, uint32_t bits) {
  iec_model_lock(model);

  IecRcb *r = rcb_mut(model, index);
  uint16_t next;
  if (!r) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_REPORT)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开报告 */
  if (r->enabled) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_rpt_seen, model->set_opt, r->enabled)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* ReportSettings optFields */
  if (bits & ~0x3FEu) { iec_model_unlock(model); return IEC_ERR_ARG; } /* bit0 保留，第 10 位以后未定义 */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_RPT_CONFREV)) bits &= ~IEC_RPT_CONFREV;
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_RPT_SEGMENT)) bits &= ~IEC_RPT_SEGMENT;
  if (!r->buffered) bits &= ~(IEC_RPT_BUFOVFL | IEC_RPT_ENTRYID); /* URCB 没有 BufOvfl/EntryID */
  next = (uint16_t)(bits & 0x3ffu);
  if (r->opt != next) {
    r->opt = next;
    r->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 TrgOps。bits 是 8-1 位串。使能中不能改；改了 ConfRev 加一。 */
int iec_report_set_trgops(IecModel *model, int index, uint32_t bits) {
  iec_model_lock(model);

  IecRcb *r = rcb_mut(model, index);
  uint8_t trg;
  if (!r) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_REPORT)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开报告 */
  if (r->enabled) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_rpt_seen, model->set_trg, r->enabled)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* ReportSettings trgOps */
  if (bits & ~0x3Eu) { iec_model_unlock(model); return IEC_ERR_ARG; } /* TrgOps 必须 6 位，bit0 保留 */
  trg = reason_from_wire(bits);
  if (r->trg != trg) {
    r->trg = trg;
    r->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 BufTm，毫秒。 */
int iec_report_set_buftm(IecModel *model, int index, uint32_t ms) {
  iec_model_lock(model);

  IecRcb *r = rcb_mut(model, index);
  if (!r) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_REPORT)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开报告 */
  if (r->enabled) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_rpt_seen, model->set_buf, r->enabled)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* ReportSettings bufTime */
  if (r->buf_ms != ms) {
    r->buf_ms = ms;
    r->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 IntgPd，毫秒；0 表示没有完整性周期。 */
int iec_report_set_intgpd(IecModel *model, int index, uint32_t ms) {
  iec_model_lock(model);

  IecRcb *r = rcb_mut(model, index);
  if (!r) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_REPORT)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开报告 */
  if (r->enabled) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_rpt_seen, model->set_intg, r->enabled)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* ReportSettings intgPd */
  if (r->intg_ms != ms) {
    r->intg_ms = ms;
    r->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 RptID。空串或超过 129 字节失败。 */
int iec_report_set_rptid(IecModel *model, int index, const char *rptid) {
  iec_model_lock(model);

  IecRcb *r = rcb_mut(model, index);
  size_t n;
  if (!r || !rptid || !rptid[0]) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_REPORT)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开报告 */
  if (r->enabled) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_rpt_seen, model->set_rptid, r->enabled)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* ReportSettings rptID */
  n = strlen(rptid);
  if (n > 129 || !iec_vis_charset_ok((const uint8_t *)rptid, n)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* tMessageID */
  if (strcmp(r->rpt_id, rptid) != 0) {
    if (rptid_taken(model, r, rptid)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* 多个实例的 RptID 必须不同 */
    memcpy(r->rpt_id, rptid, n);
    r->rpt_id[n] = 0;
    r->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧改 DatSet。空指针或空串解绑。 */
int iec_report_set_datset(IecModel *model, int index, const char *datset) {
  iec_model_lock(model);

  IecRcb *r = rcb_mut(model, index);
  if (!r) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_REPORT)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开报告 */
  if (r->enabled) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_rpt_seen, model->set_rpt_ds, r->enabled)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* ReportSettings datSet */
  if (iec_cb_bind_datset(model, r->ds ? r->ds->ld : NULL, r->ln, datset, &r->ds, &r->conf_rev) != 0) {
    iec_model_unlock(model);
    return IEC_ERR_NOT_FOUND;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧预留。URCB 写 Resv；BRCB 从 Ed2 起写 ResvTms 秒数。 */
int iec_report_reserve(IecModel *model, int index, int32_t resv_tms, uint32_t client_id) {
  iec_model_lock(model);

  IecRcb *r = rcb_mut(model, index);
  uint32_t now;
  if (!r) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_REPORT)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开报告 */
  now = iec_mono_ms();
  if (!r->buffered) {
    if (r->enabled && resv_tms == 0) { iec_model_unlock(model); return IEC_ERR_STATE; }
    r->reserved = resv_tms ? 1 : 0;
    r->owner = resv_tms ? (client_id ? client_id : 1) : 0;
    if (resv_tms && model->peer_n) {
      r->owner_n = model->peer_n > (uint8_t)sizeof(r->owner_oct) ? (uint8_t)sizeof(r->owner_oct) : model->peer_n;
      memcpy(r->owner_oct, model->peer_oct, r->owner_n);
    } else if (!resv_tms) {
      r->owner_n = 0;
      memset(r->owner_oct, 0, sizeof(r->owner_oct));
    }
    iec_model_unlock(model); return IEC_OK;
  }
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_RCB_RESVTMS)) { iec_model_unlock(model); return IEC_ERR_STATE; }
  resv_refresh(r, now);
  if (resv_tms > (int32_t)(0xFFFFFFFFu / 1000u)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* 秒数换成毫秒不能溢出 */
  if (r->resv_excl || resv_tms < 0) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (r->enabled && resv_tms == 0) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (resv_tms == 0) {
    r->resv_until = 0;
    r->owner = 0;
    r->reserved = 0;
    r->owner_n = 0;
    memset(r->owner_oct, 0, sizeof(r->owner_oct));
    iec_model_unlock(model); return IEC_OK;
  }
  r->owner = client_id ? client_id : 1;
  if (model->peer_n) {
    r->owner_n = model->peer_n > (uint8_t)sizeof(r->owner_oct) ? (uint8_t)sizeof(r->owner_oct) : model->peer_n;
    memcpy(r->owner_oct, model->peer_oct, r->owner_n);
  }
  r->reserved = 1;
  r->resv_until = now + (uint32_t)resv_tms * 1000u;
  if (r->resv_until == now) r->resv_until += 1000u;
  iec_model_unlock(model); return IEC_OK;
}

/* 读预留。到期且未使能时按未预留写出，不改模型。 */
int iec_report_reserved(const IecModel *model, int index, int32_t *resv_tms) {
  const IecRcb *r;
  uint32_t now;
  int expired;
  if (!model || !resv_tms || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  if (rpt_cb_off(model)) return IEC_ERR_STATE; /* SCL Services 没开 GetCBValues */
  r = &model->rcbs[index];
  now = model->now_ms ? model->now_ms : iec_mono_ms();
  expired = r->buffered && !r->resv_excl && r->resv_until && now >= r->resv_until && !r->enabled;
  if (!r->buffered) {
    *resv_tms = expired ? 0 : (r->reserved ? 1 : 0);
    return IEC_OK;
  }
  *resv_tms = 0;
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_RCB_RESVTMS)) return IEC_OK;
  if (r->resv_excl)
    *resv_tms = -1;
  else if (!expired && r->resv_until && now < r->resv_until) {
    int left = (int)((r->resv_until - now + 999u) / 1000u);
    *resv_tms = left < 1 ? 1 : left;
  }
  return IEC_OK;
}
