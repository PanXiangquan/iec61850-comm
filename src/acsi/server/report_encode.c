/* report.c：报告编码与 RCB MMS。 */
/* 包含位第 i 个成员是否置位。
   s 可见字符串；i。 */
static int slot_has(const IecRptSlot *s, int i) {
  if (!s || !s->incl || i < 0 || i >= s->nmem) return 0;
  return (s->incl[i / 8] & (uint8_t)(1u << (i % 8))) != 0;
}

/* 这一分段要不要带上该成员。未分段时，包含位为 1 的都带。
   s 可见字符串；i；seg；from 本段起始成员；last 最后一条，可空。 */
static int emit_member(const IecRptSlot *s, int i, int seg, int from, int last) {
  if (i < 0 || !slot_has(s, i)) return 0;
  if (!seg) return 1;
  return i >= from && i <= last;
}

/* 编一条报告的内容。顺序按 8-1：RptID、OptFlds，然后只带置了位的可选字段，
   再是包含位、数据引用、值、包含原因。时间用 BinaryTime，不用 UTC。
   dataRef 写成 domain/LN$FC$数据名。
   r；s 可见字符串；from 本段起始成员；last 最后一条，可空；more 还有后续，可空；seg；b BER 缓冲。 */
static int fill_report(IecRcb *r, IecRptSlot *s, int from, int last, int more, int seg, IecBuf *b) {
  size_t at;
  int i;
  int nmem = s->nmem;
  uint16_t opt = r->opt;
  int nbit = 10;
  uint8_t *incl = NULL;
  at = iec_buf_open(b, 0xA2); /* InformationReport 的 listOfAccessResult 一项 */
  iec_buf_vis(b, 0x8A, r->rpt_id);
  if (!iec_edition_has(r->ln && r->ln->owner ? r->ln->owner->scl_edition : 0, IEC_FEAT_RPT_CONFREV)) {
    opt = (uint16_t)(opt & (uint16_t)~IEC_RPT_CONFREV);
    nbit = 9;
  }
  if (!iec_edition_has(r->ln && r->ln->owner ? r->ln->owner->scl_edition : 0, IEC_FEAT_RPT_SEGMENT))
    opt = (uint16_t)(opt & (uint16_t)~IEC_RPT_SEGMENT);
  iec_buf_bitstr(b, 0x84, opt, nbit); /* Ed1 9 位，Ed2 10 位 */
  if (opt & IEC_RPT_SEQ) iec_buf_uint(b, 0x86, r->buffered ? r->sq : (uint16_t)(r->sq & 0xff)); /* 非缓冲 SeqNum 只 8 位 */
  if (opt & IEC_RPT_TIME) iec_buf_btime6(b, 0x8C, s->utc); /* TimeOfEntry 用 BinaryTime */
  if ((opt & IEC_RPT_DATASET) && r->ds && r->ds->name) {
    char ref[IEC_OBJREF_MAX];
    if (iec_ds_mms_ref(r->ds, ref, sizeof(ref)) != 0) return -1; /* 报告 DatSet 与 MMS 相同：domain/LN$名 */
    iec_buf_vis(b, 0x8A, ref);
  }
  if (r->buffered && (opt & IEC_RPT_BUFOVFL)) iec_buf_bool(b, 0x83, s->ovfl); /* BufOvfl 只出现在 BRCB */
  if (r->buffered && (opt & IEC_RPT_ENTRYID)) iec_buf_tlv(b, 0x89, s->entry_id, 8); /* EntryID 只出现在 BRCB */
  if (opt & IEC_RPT_CONFREV) iec_buf_uint(b, 0x86, r->conf_rev);
  if (seg) {
    iec_buf_uint(b, 0x86, s->sub_sq); /* 分段序号 SubSeqNum */
    iec_buf_bool(b, 0x83, more); /* 后面还有分段 MoreSegmentsFollow */
  }
  {
    int nbytes = nmem > 0 ? (nmem + 7) / 8 : 1;
    incl = (uint8_t *)calloc((size_t)nbytes, 1);
    if (incl) {
      for (i = 0; i < nmem; i++)
        if (emit_member(s, i, seg, from, last)) incl[i / 8] |= (uint8_t)(0x80 >> (i % 8));
      iec_buf_bitstr_bytes(b, 0x84, incl, nmem > 0 ? nmem : 1);
      free(incl);
    } else
      iec_buf_bitstr(b, 0x84, 0, 1);
  }
  if (opt & IEC_RPT_DATAREF) {
    for (i = 0; i < nmem; i++) {
      if (!emit_member(s, i, seg, from, last)) continue;
      {
        char ref[IEC_OBJREF_MAX];
        /* 报告 dataRef 与 MMS 相同：domain/LN$FC$数据名 */
        if (!r->ds || iec_ds_mem_mms_ref(r->ds, i, ref, sizeof(ref)) != 0) return -1;
        iec_buf_vis(b, 0x8A, ref);
      }
    }
  }
  for (i = 0; i < nmem; i++) {
    if (!emit_member(s, i, seg, from, last)) continue;
    if (s->data && s->data[i] && s->data_len[i]) iec_buf_bytes(b, s->data[i], s->data_len[i]);
    else if (s->has_bool && s->has_bool[i]) iec_buf_bool(b, 0x83, s->bval[i]);
    else if (s->has_float && s->has_float[i]) iec_buf_float(b, 0x87, s->fval[i]);
  }
  if (opt & IEC_RPT_REASON) {
    for (i = 0; i < nmem; i++) {
      if (!emit_member(s, i, seg, from, last)) continue;
      iec_buf_bitstr(b, 0x84, reason_bits(s->reason[i]), 6);
    }
  }
  iec_buf_close(b, at);
  return 0;
}

/* 设置分段上限。0 表示之后按缺省 900 字节切。
   model 模型句柄；index 下标，从 0 起；max_bytes 分段上限。 */
int iec_report_set_segment_max(IecModel *model, int index, int max_bytes) {
  iec_model_lock(model);

  if (!model || index < 0 || index >= model->nrcb || max_bytes < 0) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_REPORT)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开报告 */
  model->rcbs[index].seg_max = max_bytes;
  iec_model_unlock(model); return IEC_OK;
}

/* 编码并弹出一条报告。分段位为 1 时，尽量把成员装进上限，装不下的留到下一段。
   model 模型句柄；index 下标，从 0 起；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_report_encode(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len) {
  iec_model_lock(model);

  IecRcb *r;
  IecRptSlot *s;
  static _Thread_local IecBuf b; /* 本线程复用报告编码缓冲 */
  static _Thread_local IecBuf tryb; /* 分段试编码也复用 */
  int i;
  int nmem;
  int seg;
  int from;
  int last;
  int more;
  int budget;
  if (!model || index < 0 || index >= model->nrcb || !dst) { iec_model_unlock(model); return IEC_ERR_ARG; }
  r = &model->rcbs[index];
  if (!r->enabled || r->buf_len <= 0 || !r->slot) { iec_model_unlock(model); return IEC_ERR_STATE; }
  s = &r->slot[r->buf_head];
  /* BufTm 还没到，这条先留着，等后续变化并进来。 */
  if (s->hold && r->buf_ms > 0 && (uint32_t)(iec_mono_ms() - s->open_ms) < r->buf_ms) { iec_model_unlock(model); return IEC_ERR_STATE; }
  s->hold = 0;
  nmem = s->nmem;
  seg = (r->opt & IEC_RPT_SEGMENT) != 0;
  from = seg ? s->seg_at : 0;
  last = nmem - 1;
  more = 0;
  budget = r->seg_max > 0 ? r->seg_max : 900;
  if (seg) {
    int chosen = -1;
    /* 从 from 起尽量多装成员，试编码超过 budget 就停，单个超限的成员仍整段发出。 */
    for (i = from; i < nmem; i++) {
      int over;
      if (!slot_has(s, i)) continue;
      tryb.len = 0;
      tryb.err = 0;
      if (fill_report(r, s, from, i, 1, 1, &tryb) != 0) {
        tryb.len = 0;
        tryb.err = 0;
        iec_model_unlock(model); return IEC_ERR_ARG;
      }
      over = (int)tryb.len > budget;
      tryb.len = 0;
      tryb.err = 0;
      if (chosen >= 0 && over) break;
      chosen = i;
      if (over) break;
    }
    last = chosen;
    if (last >= 0) {
      for (i = last + 1; i < nmem; i++) {
        if (slot_has(s, i)) {
          more = 1;
          break;
        }
      }
    }
  }
  b.len = 0;
  b.err = 0;
  if (fill_report(r, s, from, last, more, seg, &b) != 0) {
    b.len = 0;
    b.err = 0;
    iec_model_unlock(model); return IEC_ERR_ARG;
  }
  if (b.len > cap) {
    b.len = 0;
    b.err = 0;
    iec_model_unlock(model); return IEC_ERR_ARG;
  }
  memcpy(dst, b.data, b.len);
  if (out_len) *out_len = b.len;
  b.len = 0;
  b.err = 0;
  if (seg && more) {
    s->seg_at = (uint16_t)(last + 1); /* 下一段从下一个成员继续，SubSeqNum 加一，不弹出缓冲 */
    s->sub_sq++;
    r->pending = 1;
    iec_model_unlock(model); return IEC_OK;
  }
  r->sq++;
  if (!r->buffered) r->sq = (uint16_t)(r->sq & 0xff);
  r->buf_head = (r->buf_head + 1) % r->buf_cap;
  r->buf_len--;
  r->pending = r->buf_len > 0;
  iec_model_unlock(model); return IEC_OK;
}

/* 把一条报告套进 MMS 信息报告。变量表名固定为 VMD 级的 RPT。
   model 模型句柄；index 下标，从 0 起；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_report_encode_mms(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len) {
  iec_model_lock(model);

  static _Thread_local uint8_t body[IEC_MMS_RX_CAP]; /* 本线程复用，避免每条报告 malloc */
  static _Thread_local IecBuf b; /* MMS 外壳也复用本线程容量 */
  size_t n = 0;
  int rc;
  rc = iec_report_encode(model, index, body, IEC_MMS_RX_CAP, &n);
  if (rc != IEC_OK) {
    iec_model_unlock(model); return rc;
  }
  b.len = 0;
  b.err = 0;
  if (iec_mms_report(&b, body, n) != 0 || b.len > cap) {
    b.len = 0;
    b.err = 0;
    iec_model_unlock(model); return IEC_ERR_ARG;
  }
  memcpy(dst, b.data, b.len);
  if (out_len) *out_len = b.len;
  b.len = 0;
  b.err = 0;
  iec_model_unlock(model); return IEC_OK;
}

/* 最旧一条的 EntryID，不取出。
   model 模型句柄；index 下标，从 0 起；id EntryID。 */
int iec_report_head_entry(const IecModel *model, int index, uint8_t id[8]) {
  const IecRcb *r;
  if (!model || !id || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  if (rpt_cb_off(model)) return IEC_ERR_STATE; /* SCL Services 没开 GetCBValues */
  r = &model->rcbs[index];
  if (r->buf_len <= 0 || !r->slot) return IEC_ERR_STATE;
  memcpy(id, r->slot[r->buf_head].entry_id, 8);
  return IEC_OK;
}

/* 丢掉 EntryID 不大于 id 的条目。客户端已经收到的就不再发。
   model 模型句柄；index 下标，从 0 起；id EntryID。 */
int iec_report_sync(IecModel *model, int index, const uint8_t id[8]) {
  iec_model_lock(model);

  IecRcb *r;
  if (!model || !id || index < 0 || index >= model->nrcb) { iec_model_unlock(model); return IEC_ERR_ARG; }
  r = &model->rcbs[index];
  while (r->buf_len > 0 && r->slot && memcmp(r->slot[r->buf_head].entry_id, id, 8) <= 0) {
    r->buf_head = (r->buf_head + 1) % r->buf_cap;
    r->buf_len--;
  }
  r->pending = r->buf_len > 0;
  iec_model_unlock(model); return IEC_OK;
}

/* 清空这个实例的缓冲。
   model 模型句柄；index 下标，从 0 起。 */
int iec_report_purge(IecModel *model, int index) {
  iec_model_lock(model);

  IecRcb *r;
  if (!model || index < 0 || index >= model->nrcb) { iec_model_unlock(model); return IEC_ERR_ARG; }
  r = &model->rcbs[index];
  r->buf_len = 0;
  r->buf_head = 0;
  r->pending = 0;
  iec_model_unlock(model); return IEC_OK;
}

/* 按 LN、BR/RP、控制块名找报告实例。
   model 模型句柄；ln 逻辑节点名；fc 功能约束；name 名字；index 下标，从 0 起。 */
static IecRcb *find_rcb_ref(IecModel *model, const char *ln, const char *fc, const char *name, int *index) {
  int br = strcmp(fc, "BR") == 0;
  int rp = strcmp(fc, "RP") == 0;
  int i;
  if (!br && !rp) return NULL;
  for (i = 0; i < model->nrcb; i++) {
    IecRcb *r = &model->rcbs[i];
    if (!r->ln || !r->name) continue;
    if (r->buffered != br) continue;
    if (strcmp(r->ln->name, ln) != 0 || strcmp(r->name, name) != 0) continue;
    if (index) *index = i;
    return r;
  }
  return NULL;
}

/* 是否已被其它客户端占用。
   r；client_id 客户端编号。 */
static int owned_by_other(const IecRcb *r, uint32_t client_id) {
  return r->owner && client_id && r->owner != client_id;
}

/* 预留时间到了，且报告没在使能，就放开这个 BRCB。
   r；now。 */
static void resv_refresh(IecRcb *r, uint32_t now) {
  if (!r->buffered || r->resv_excl || !r->resv_until || r->enabled) return;
  if (now >= r->resv_until) {
    r->resv_until = 0;
    r->reserved = 0;
    rcb_owner_clear(r); /* 到期后 Owner 也清空 */
  }
}


/* 使能中，或已被别的客户端预留，配置属性不能改。
   r；client_id 客户端编号；mms_err。 */
/* ReportSettings：Fix 拒绝客户端改；没写 Settings 时仍按使能锁定。 */
static int rcb_cfg_locked(IecModel *model, const IecRcb *r, uint8_t how, uint32_t client_id, int *mms_err) {
  if ((r && r->resv_excl) || owned_by_other(r, client_id) ||
      iec_cbset_locked(model ? model->set_rpt_seen : 0, how, r->enabled)) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return -1; /* 组态独占时主站不能改报告组态 */
  }
  return 0;
}

/* 写出 DatSet 可见字符串。
   b BER 缓冲；r。 */
static int put_datset(IecBuf *b, const IecRcb *r) {
  char ref[IEC_OBJREF_MAX];
  if (!r->ds || !r->ds->name) {
    iec_buf_vis(b, 0x8A, "");
    return 0;
  }
  if (iec_ds_mms_ref(r->ds, ref, sizeof(ref)) != 0) return -1;
  iec_buf_vis(b, 0x8A, ref);
  return 0;
}

/* 读写报告控制块。引用不是 LN$BR|RP$名字$属性 时返回 1，调用方继续按数据节点处理。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；client_id 客户端编号；encoded；mms_err。 */
int iec_rcb_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
                uint32_t client_id, IecBuf *encoded, int *mms_err) {
  char buf[IEC_MMS_ITEM_MAX];
  char *p[4];
  int npart;
  int index = -1;
  IecRcb *r;
  if (!model || !item) return 1;
  if (!iec_item_has_fc(item, IEC_FC_BR) && !iec_item_has_fc(item, IEC_FC_RP)) return 1;
  if (iec_copy_str_fit(buf, sizeof(buf), item) != 0) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  npart = iec_split_dollar(buf, p, 4);
  if (npart != 4) return 1;
  r = find_rcb_ref(model, p[0], p[1], p[2], &index);
  if (!r) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  {
    uint32_t now = model->now_ms ? model->now_ms : iec_mono_ms();
    resv_refresh(r, now); /* 预留到期后放开，别的客户端才能写 */
  }
  if (strcmp(p[3], "RptEna") == 0) {
    int v = 0;
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, r->enabled);
      return 0;
    }
    if (iec_mms_bool(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (r->resv_excl || owned_by_other(r, client_id) || (v && !clientln_ok(model, r, client_id))) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* 组态独占时主站不能改 RptEna */
    }
    if (iec_report_enable(model, index, v, v ? client_id : 0) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    return 0;
  }
  if (strcmp(p[3], "GI") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, 0);
      return 0;
    }
    if (!r->enabled || r->resv_excl || owned_by_other(r, client_id)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* 组态独占时主站不能总召唤 */
    }
    {
      int gv = 0;
      if (iec_mms_bool(data, data_n, &gv) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1; /* GI 必须写成布尔 */
      }
      if (!gv) return 0; /* 写 false 不发总召唤 */
      if (iec_report_gi(model, index) != IEC_OK) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return -1;
      }
      return 0;
    }
  }
  if (strcmp(p[3], "PurgeBuf") == 0) {
    if (!r->buffered) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, 0);
      return 0;
    }
    if (r->resv_excl || owned_by_other(r, client_id) || r->enabled) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* RptEna 为真或组态独占时不能写 PurgeBuf */
    }
    {
      int pv = 0;
      if (iec_mms_bool(data, data_n, &pv) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1; /* PurgeBuf 必须写成布尔 */
      }
      if (!pv) return 0; /* 写 false 不清缓冲 */
      return iec_report_purge(model, index) == IEC_OK ? 0 : -1;
    }
  }
  if (strcmp(p[3], "EntryID") == 0) {
    uint8_t id[8];
    IecRd rd;
    uint8_t tag;
    const uint8_t *val;
    size_t l;
    if (!r->buffered) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (!is_write) {
      memset(id, 0, sizeof(id));
      if (r->buf_len > 0) memcpy(id, r->slot[r->buf_head].entry_id, 8);
      if (encoded) iec_buf_tlv(encoded, 0x89, id, 8);
      return 0;
    }
    if (r->resv_excl || owned_by_other(r, client_id) || r->enabled) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* RptEna 为真或组态独占时不能写 EntryID */
    }
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x89 || l != 8 || rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    return iec_report_sync(model, index, val) == IEC_OK ? 0 : -1;
  }
  if (strcmp(p[3], "RptID") == 0) {
    const uint8_t *val;
    size_t l;
    if (!is_write) {
      if (encoded) iec_buf_vis(encoded, 0x8A, r->rpt_id);
      return 0;
    }
    if (rcb_cfg_locked(model, r, model->set_rptid, client_id, mms_err) != 0) return -1;
    if (iec_rd_want(data, data_n, 0x8A, &val, &l) != 0 || l == 0 || l > 129 ||
        !iec_vis_charset_ok(val, l)) { /* RptID 是 tMessageID，最长 129 */
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (l != strlen(r->rpt_id) || memcmp(r->rpt_id, val, l) != 0) {
      char next[130];
      memcpy(next, val, l);
      next[l] = 0;
      if (rptid_taken(model, r, next)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT; /* 多个实例的 RptID 必须不同 */
        return -1;
      }
      memcpy(r->rpt_id, val, l);
      r->rpt_id[l] = 0;
      r->conf_rev++;
    }
    return 0;
  }
  if (strcmp(p[3], "DatSet") == 0) {
    const uint8_t *val;
    size_t l;
    char name[IEC_OBJREF_MAX];
    if (!is_write) {
      if (encoded && put_datset(encoded, r) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      return 0;
    }
    if (rcb_cfg_locked(model, r, model->set_rpt_ds, client_id, mms_err) != 0) return -1;
    if (iec_rd_want(data, data_n, 0x8A, &val, &l) != 0 || l >= sizeof(name) || !iec_vis_charset_ok(val, l)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT; /* DatSet 只能 ISO 646 可打印 */
      return -1;
    }
    memcpy(name, val, l);
    name[l] = 0;
    if (iec_cb_bind_datset(model, r->ds ? r->ds->ld : NULL, r->ln, name, &r->ds, &r->conf_rev) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
      return -1;
    }
    return 0;
  }
  if (strcmp(p[3], "ConfRev") == 0 || strcmp(p[3], "SqNum") == 0) {
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (encoded) iec_buf_uint(encoded, 0x86, strcmp(p[3], "SqNum") == 0 ? r->sq : r->conf_rev);
    return 0;
  }
  if (strcmp(p[3], "OptFlds") == 0) {
    uint32_t bits = 0;
    int blen = 0;
    const uint8_t *val;
    size_t l;
    if (!is_write) {
      int nbit = iec_edition_has(model->scl_edition, IEC_FEAT_RPT_CONFREV) ? 10 : 9;
      uint16_t opt = r->opt;
      if (nbit == 9) opt = (uint16_t)(opt & (uint16_t)~(IEC_RPT_CONFREV | IEC_RPT_SEGMENT));
      if (encoded) iec_buf_bitstr(encoded, 0x84, opt, nbit);
      return 0;
    }
    if (rcb_cfg_locked(model, r, model->set_opt, client_id, mms_err) != 0) return -1;
    if (iec_rd_want(data, data_n, 0x84, &val, &l) != 0 || iec_rd_bitstr(val, l, &bits, &blen) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if ((blen != 9 && blen != 10) || (bits & ~0x3FEu)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1; /* OptFlds 只能 9 或 10 位，bit0 和更高位不能置 */
    }
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_RPT_CONFREV)) bits &= ~IEC_RPT_CONFREV;
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_RPT_SEGMENT)) bits &= ~IEC_RPT_SEGMENT;
    if (!r->buffered) bits &= ~(IEC_RPT_BUFOVFL | IEC_RPT_ENTRYID); /* URCB 没有 BufOvfl/EntryID */
    {
      uint16_t next = (uint16_t)(bits & 0x3ffu);
      if (r->opt != next) {
        r->opt = next;
        r->conf_rev++;
      }
    }
    return 0;
  }
  if (strcmp(p[3], "TrgOps") == 0) {
    uint32_t bits = 0;
    int blen = 0;
    uint8_t trg = 0;
    const uint8_t *val;
    size_t l;
    if (!is_write) {
      if (encoded) iec_buf_bitstr(encoded, 0x84, reason_bits(r->trg), 6);
      return 0;
    }
    if (rcb_cfg_locked(model, r, model->set_trg, client_id, mms_err) != 0) return -1;
    if (iec_rd_want(data, data_n, 0x84, &val, &l) != 0 || iec_rd_bitstr(val, l, &bits, &blen) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (blen != 6 || (bits & ~0x3Eu)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1; /* TrgOps 必须 6 位，bit0 保留 */
    }
    if (bits & 0x02u) trg |= IEC_TRG_DCHG;
    if (bits & 0x04u) trg |= IEC_TRG_QCHG;
    if (bits & 0x08u) trg |= IEC_TRG_DUPD;
    if (bits & 0x10u) trg |= IEC_TRG_INTEGRITY;
    if (bits & 0x20u) trg |= IEC_TRG_GI;
    if (r->trg != trg) {
      r->trg = trg;
      r->conf_rev++;
    }
    return 0;
  }
  if (strcmp(p[3], "BufTm") == 0 || strcmp(p[3], "IntgPd") == 0) {
    uint32_t v = 0;
    const uint8_t *val;
    size_t l;
    int buftm = strcmp(p[3], "BufTm") == 0;
    if (!is_write) {
      if (encoded) iec_buf_uint(encoded, 0x86, buftm ? r->buf_ms : r->intg_ms);
      return 0;
    }
    if (rcb_cfg_locked(model, r, buftm ? model->set_buf : model->set_intg, client_id, mms_err) != 0) return -1;
    if (iec_rd_want(data, data_n, 0x86, &val, &l) != 0 || iec_rd_uint(val, l, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (buftm) {
      if (r->buf_ms != v) {
        r->buf_ms = v;
        r->conf_rev++;
      }
    } else if (r->intg_ms != v) {
      r->intg_ms = v;
      r->conf_rev++;
    }
    return 0;
  }
  if (strcmp(p[3], "Resv") == 0) {
    int v = 0;
    if (r->buffered) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, r->reserved);
      return 0;
    }
    if (iec_mms_bool(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (owned_by_other(r, client_id) || (r->enabled && !v) || (v && !clientln_ok(model, r, client_id))) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    r->reserved = v ? 1 : 0;
    r->owner = v ? client_id : 0;
    if (v && model->peer_n) {
      r->owner_n = model->peer_n > (uint8_t)sizeof(r->owner_oct) ? (uint8_t)sizeof(r->owner_oct) : model->peer_n;
      memcpy(r->owner_oct, model->peer_oct, r->owner_n);
    } else if (!v) {
      r->owner_n = 0;
      memset(r->owner_oct, 0, sizeof(r->owner_oct));
    }
    return 0;
  }
  if (strcmp(p[3], "ResvTms") == 0) {
    IecRd rd;
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_RCB_RESVTMS)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    uint8_t tag;
    const uint8_t *val;
    size_t l;
    int32_t sec = 0;
    uint32_t now;
    if (!r->buffered) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    now = iec_mono_ms();
    resv_refresh(r, now);
    if (!is_write) {
      int left = 0;
      if (r->resv_excl) left = -1;
      else if (r->resv_until && now < r->resv_until) {
        left = (int)((r->resv_until - now + 999u) / 1000u);
        if (left < 1) left = 1;
      }
      if (encoded) iec_buf_int(encoded, 0x85, left);
      return 0;
    }
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_int(val, l, &sec) != 0 ||
        rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (model->set_rpt_seen && !model->set_rpt_resv) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED; /* ReportSettings resvTms=false */
      return -1;
    }
    if (r->resv_excl || sec < 0 || owned_by_other(r, client_id) || (r->enabled && !sec)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (sec > (int32_t)(0xFFFFFFFFu / 1000u)) {
      if (mms_err) *mms_err = IEC_MMS_DA_VALUE;
      return -1; /* ResvTms 秒数换成毫秒后不能超过 32 位无符号 */
    }
    if (sec == 0) {
      r->resv_until = 0;
      r->reserved = 0;
      rcb_owner_clear(r); /* 释放后 Owner 清空 */
      return 0;
    }
    r->owner = client_id ? client_id : 1;
    if (model->peer_n) {
      r->owner_n = model->peer_n > (uint8_t)sizeof(r->owner_oct) ? (uint8_t)sizeof(r->owner_oct) : model->peer_n;
      memcpy(r->owner_oct, model->peer_oct, r->owner_n);
    }
    r->reserved = 1;
    r->resv_until = now + (uint32_t)sec * 1000u;
    if (r->resv_until == now) r->resv_until += 1000u;
    return 0;
  }
  if (strcmp(p[3], "TimeOfEntry") == 0) {
    uint8_t zero[8];
    const uint8_t *utc;
    if (!r->buffered) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    memset(zero, 0, sizeof(zero));
    utc = (r->buf_len > 0 && r->slot) ? r->slot[r->buf_head].utc : zero;
    if (encoded) iec_buf_btime6(encoded, 0x8C, utc);
    return 0;
  }
  if (strcmp(p[3], "Owner") == 0) {
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_RCB_OWNER) ||
        (model->set_rpt_seen && !model->set_rpt_owner)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (!encoded) return 0;
    /* 8-1 Owner 是 OCTET STRING，内容通常是客户端网络地址，不是内部编号。 */
    if (!r->owner && !r->owner_n) iec_buf_tlv(encoded, IEC_MMS_DATA_OCTET, NULL, 0);
    else if (r->owner_n)
      iec_buf_tlv(encoded, IEC_MMS_DATA_OCTET, r->owner_oct, r->owner_n);
    else {
      uint8_t own[4];
      own[0] = (uint8_t)(r->owner >> 24);
      own[1] = (uint8_t)(r->owner >> 16);
      own[2] = (uint8_t)(r->owner >> 8);
      own[3] = (uint8_t)r->owner;
      iec_buf_tlv(encoded, IEC_MMS_DATA_OCTET, own, 4);
    }
    return 0;
  }
  if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
  return -1;
}

