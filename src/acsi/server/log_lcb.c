/* log.c：文件目录、获取与日志控制块。 */
/* 进程内文件目录，每行一个文件名。 */
int iec_file_dir(const IecModel *model, char *buf, size_t cap) {
  size_t used = 0;
  int i;
  if (buf && cap) buf[0] = 0;
  if (!model || !buf || cap < 2) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_FILE)) return IEC_ERR_STATE; /* SCL Services 没开文件 */
  for (i = 0; i < model->nfile; i++) {
    const char *nm = model->files[i].name ? model->files[i].name : "";
    if (log_put_line(buf, cap, &used, nm) != IEC_OK) return IEC_ERR_ARG;
  }
  return IEC_OK;
}

/* 读文件长度和 lastModified。 */
int iec_file_attr(const IecModel *model, const char *name, uint32_t *size, uint32_t *mtime) {
  int i;
  if (!model || !name) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_FILE)) return IEC_ERR_STATE; /* SCL Services 没开文件 */
  i = iec_file_index(model, name);
  if (i < 0) return IEC_ERR_NOT_FOUND;
  if (size) *size = (uint32_t)model->files[i].len;
  if (mtime) *mtime = model->files[i].mtime;
  return IEC_OK;
}

/* 装置侧 ObtainFile。源必须已在本进程，目标不能已存在。 */
int iec_file_obtain(IecModel *model, const char *source, const char *dest) {
  const uint8_t *data = NULL;
  size_t len = 0;
  if (!model || !source || !source[0] || !dest || !dest[0]) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_FILE)) return IEC_ERR_STATE; /* SCL Services 没开文件 */
  if (strcmp(source, dest) == 0) return IEC_ERR_ARG;
  if (iec_file_index(model, dest) >= 0) return IEC_ERR_STATE;
  if (iec_file_get(model, source, &data, &len) != IEC_OK) return IEC_ERR_NOT_FOUND;
  return iec_file_add(model, dest, data, len);
}

/* 日志所在逻辑设备。LogControl 写了 ldInst 时可以不是控制块自己的 LD。 */
static IecLd *lcb_journal_ld(const IecLcb *l) {
  if (!l) return NULL;
  return l->log_ld ? l->log_ld : l->ld;
}

/* LogRef 里的日志名。写成 domain/名时去掉域名。 */
static const char *lcb_log_name(const IecLcb *l) {
  const char *slash;
  if (!l || !l->log_ref[0]) return "";
  slash = strchr(l->log_ref, '/');
  if (slash && slash != l->log_ref && slash[1]) return slash + 1;
  return l->log_ref;
}

/* MMS LogRef 写成 domain/日志名。已经带域名则原样写出。 */
static int lcb_mms_logref(const IecLcb *l, char *dst, size_t cap) {
  IecLd *ld;
  int n;
  if (!dst || cap == 0) return -1;
  dst[0] = 0;
  if (!l || !l->log_ref[0]) return -1;
  if (strchr(l->log_ref, '/'))
    n = snprintf(dst, cap, "%s", l->log_ref);
  else {
    ld = lcb_journal_ld(l);
    if (ld && ld->domain && ld->domain[0])
      n = snprintf(dst, cap, "%s/%s", ld->domain, l->log_ref);
    else
      n = snprintf(dst, cap, "%s", l->log_ref);
  }
  if (n < 0 || (size_t)n >= cap) {
    dst[0] = 0;
    return -1;
  }
  return 0;
}

/* 写入的 LogRef 若是本日志域的 domain/名，收成日志名，方便对上 Journal。 */
static const char *lcb_norm_logref(const IecLcb *l, const char *ref) {
  IecLd *ld;
  const char *slash;
  size_t n;
  if (!ref) return "";
  slash = strchr(ref, '/');
  ld = lcb_journal_ld(l);
  if (slash && slash != ref && slash[1] && ld && ld->domain) {
    n = (size_t)(slash - ref);
    if (strlen(ld->domain) == n && strncmp(ref, ld->domain, n) == 0) return slash + 1;
  }
  return ref;
}

/* 写出一条日志并推进 NewEntr / NewEntrTm。
   model 模型句柄；l 日志控制块；text 条目文本。 */
static void lcb_emit(IecModel *model, IecLcb *l, const char *text) {
  uint8_t *vars = NULL;
  size_t vn = 0;
  if (!model || !l) return;
  if (log_snap_ds(l->ds, &vars, &vn) != IEC_OK) {
    free(vars);
    return; /* 数据集编不出 Journal 变量时不写半条 */
  }
  if (log_write_vars(model, lcb_journal_ld(l) && lcb_journal_ld(l)->domain ? lcb_journal_ld(l)->domain : NULL,
                     lcb_log_name(l), text && text[0] ? text : "chg", vars, vn) != IEC_OK) {
    free(vars);
    return;
  }
  free(vars);
  lcb_stamp_ids(model, l);
  l->buf_pend = 0;
}

/* 数据集变化且 LogEna 时写入日志。BufTm 大于 0 时先记下，等窗口到再写。
   model 模型句柄；node 数据节点；reason 触发原因。 */
void iec_lcb_on_change(IecModel *model, IecNode *node, int reason) {
  int i;
  if (!model || !node) return;
  for (i = 0; i < model->nlcb; i++) {
    IecLcb *l = &model->lcbs[i];
    const char *nm;
    char line[IEC_OBJREF_MAX];
    if (!l->log_ena || !l->ds || !l->log_ref[0]) continue;
    if (iec_ds_index(l->ds, node) < 0) continue;
    if (!(reason & l->trg)) continue;
    {
      int bv = 0, bl = 0;
      uint32_t bits = 0;
      int32_t iv = 0;
      float fv = 0;
      nm = node->name ? node->name : "chg";
      if (node->kind == IEC_KIND_BOOL && iec_node_get_bool(node, &bv) == IEC_OK)
        snprintf(line, sizeof(line), "%s=%d", nm, bv);
      else if ((node->kind == IEC_KIND_INT || node->kind == IEC_KIND_ENUM) && iec_node_get_int(node, &iv) == IEC_OK)
        snprintf(line, sizeof(line), "%s=%d", nm, (int)iv);
      else if (node->kind == IEC_KIND_FLOAT && iec_node_get_float(node, &fv) == IEC_OK)
        snprintf(line, sizeof(line), "%s=%g", nm, (double)fv);
      else if (node->kind == IEC_KIND_BITSTR && iec_node_get_bitstr(node, &bits, &bl) == IEC_OK)
        snprintf(line, sizeof(line), "%s=%u", nm, (unsigned)bits);
      else if ((node->kind == IEC_KIND_VIS || node->kind == IEC_KIND_UTF8) && iec_node_vis(node))
        snprintf(line, sizeof(line), "%s=%s", nm, iec_node_vis(node));
      else
        snprintf(line, sizeof(line), "%s", nm);
      nm = line;
    }
    if (l->buf_ms) {
      if (!l->buf_pend) {
        l->buf_pend = 1;
        l->buf_open = model->now_ms;
      }
      if (iec_copy_str_fit(l->pend_txt, sizeof(l->pend_txt), nm) != 0) l->pend_txt[0] = 0;
      continue; /* 窗口未到，变化并进同一条待写日志 */
    }
    lcb_emit(model, l, nm);
  }
}

/* 读写 LN$LG$控制块。is_write 非 0 为写。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；encoded；mms_err。 */
int iec_lcb_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
                IecBuf *encoded, int *mms_err) {
  char ln[IEC_LN_NAME_MAX], name[IEC_MMS_ITEM_MAX];
  const char *attr = NULL;
  IecLcb *l = NULL;
  int i, v = 0;
  if (!model || !item || !iec_item_has_fc(item, IEC_FC_LG)) return 1;
  if (iec_mms_attr(item, iec_fc_name(IEC_FC_LG), ln, sizeof(ln), name, sizeof(name), &attr) != 0) return 1;
  for (i = 0; i < model->nlcb; i++) {
    IecLcb *c = &model->lcbs[i];
    if (c->name && c->ln && c->ln->name && strcmp(c->ln->name, ln) == 0 && strcmp(c->name, name) == 0) l = c;
  }
  if (!l) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  if (strcmp(attr, "LogEna") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, l->log_ena);
      return 0;
    }
    if (iec_mms_bool(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (!(model->svc & IEC_SVC_LOG)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (model->set_log_seen && model->set_log_ena >= 2) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED; /* LogSettings logEna=Fix */
      return -1;
    }
    if (v && !l->ds) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED; /* 没有 DatSet 不能 LogEna */
      return -1;
    }
    if (v && !l->log_ref[0]) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED; /* 没有 LogRef 不能 LogEna */
      return -1;
    }
    l->log_ena = v ? 1 : 0;
    return 0;
  }
  if (strcmp(attr, "LogRef") == 0) {
    char ref[IEC_OBJREF_MAX];
    if (!is_write) {
      if (encoded) {
        if (lcb_mms_logref(l, ref, sizeof(ref)) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        iec_buf_vis(encoded, 0x8A, ref); /* 8-1 LogRef：domain/日志名 */
      }
      return 0;
    }
    if (l->log_ena) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (iec_mms_take_vis(data, data_n, ref, sizeof(ref)) != 0 || !ref[0]) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (iec_copy_str_fit(l->log_ref, sizeof(l->log_ref), lcb_norm_logref(l, ref)) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    iec_log_ensure_ld(model, lcb_journal_ld(l), l->log_ln ? l->log_ln : l->ln, lcb_log_name(l));
    return 0;
  }
  if (strcmp(attr, "DatSet") == 0) {
    char name[IEC_OBJREF_MAX];
    if (!is_write) {
      if (encoded) {
        char ref[IEC_OBJREF_MAX];
        ref[0] = 0;
        if (l->ds && iec_ds_mms_ref(l->ds, ref, sizeof(ref)) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        iec_buf_vis(encoded, 0x8A, ref);
      }
      return 0;
    }
    if (iec_cbset_locked(model->set_log_seen, model->set_log_ds, l->log_ena)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (iec_mms_take_vis(data, data_n, name, sizeof(name)) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (iec_cb_bind_datset(model, l->ld, l->ln, name, &l->ds, NULL) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
      return -1;
    }
    return 0;
  }
  if (strcmp(attr, "OldEntr") == 0 || strcmp(attr, "NewEntr") == 0) {
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (encoded)
      iec_buf_tlv(encoded, 0x89, strcmp(attr, "OldEntr") == 0 ? l->old_id : l->new_id, 8);
    return 0;
  }
  if (strcmp(attr, "OldEntrTm") == 0 || strcmp(attr, "NewEntrTm") == 0) {
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (encoded) iec_buf_utc(encoded, 0x91, strcmp(attr, "OldEntrTm") == 0 ? l->old_tm : l->new_tm);
    return 0;
  }
  if (strcmp(attr, "TrgOps") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_bitstr(encoded, 0x84, lcb_trg_bits(l->trg), 6);
      return 0;
    }
    if (iec_cbset_locked(model->set_log_seen, model->set_log_trg, l->log_ena)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    {
      uint32_t bits = 0;
      int blen = 0;
      const uint8_t *val;
      size_t ln = 0;
      IecRd rd;
      uint8_t tag;
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &ln) != 0 || tag != 0x84 || iec_rd_bitstr(val, ln, &bits, &blen) != 0 ||
          rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (blen != 6 || (bits & ~0x3Eu)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1; /* TrgOps 必须 6 位，bit0 保留 */
      }
      l->trg = lcb_trg_from_wire(bits);
    }
    return 0;
  }
  if (strcmp(attr, "OptFlds") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_bitstr(encoded, 0x84, l->opt, 8);
      return 0;
    }
    if (l->log_ena) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    {
      uint32_t bits = 0;
      int blen = 0;
      const uint8_t *val;
      size_t ln = 0;
      IecRd rd;
      uint8_t tag;
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &ln) != 0 || tag != 0x84 || iec_rd_bitstr(val, ln, &bits, &blen) != 0 ||
          rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (blen != 8) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1; /* LCB OptFlds 必须 8 位 */
      }
      l->opt = (uint8_t)bits;
    }
    return 0;
  }
  if (strcmp(attr, "IntgPd") == 0 || strcmp(attr, "BufTm") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_uint(encoded, 0x86, strcmp(attr, "IntgPd") == 0 ? l->intg_ms : l->buf_ms);
      return 0;
    }
    if (strcmp(attr, "IntgPd") == 0
            ? iec_cbset_locked(model->set_log_seen, model->set_log_intg, l->log_ena)
            : l->log_ena) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    {
      uint32_t u = 0;
      const uint8_t *val;
      size_t ln = 0;
      IecRd rd;
      uint8_t tag;
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &ln) != 0 || (tag != 0x86 && tag != 0x85) || iec_rd_uint(val, ln, &u) != 0 ||
          rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (strcmp(attr, "IntgPd") == 0) l->intg_ms = u;
      else l->buf_ms = u;
    }
    return 0;
  }
  if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
  return -1;
}

/* 完整性周期到点记一条日志。now_ms 是单调毫秒。
   model 模型句柄；now_ms 单调毫秒。 */
void iec_lcb_tick(IecModel *model, uint32_t now_ms) {
  int i;
  if (!model) return;
  for (i = 0; i < model->nlcb; i++) {
    IecLcb *l = &model->lcbs[i];
    if (!l->log_ena || !l->intg_ms || !l->log_ref[0]) continue;
    if ((l->trg & IEC_TRG_INTEGRITY) == 0) continue; /* TrgOps 没开周期就不记完整性 */
    if (!l->last_intg) {
      l->last_intg = now_ms;
      continue;
    }
    if (now_ms - l->last_intg < l->intg_ms) continue;
    l->last_intg = now_ms;
    {
      uint8_t *vars = NULL;
      size_t vn = 0;
      if (log_snap_ds(l->ds, &vars, &vn) == IEC_OK &&
          log_write_vars(model, lcb_journal_ld(l) && lcb_journal_ld(l)->domain ? lcb_journal_ld(l)->domain : NULL,
                         lcb_log_name(l), "intg", vars, vn) == IEC_OK)
        lcb_stamp_ids(model, l); /* 完整性条目也推进 OldEntr/NewEntr */
      free(vars);
    }
  }
  for (i = 0; i < model->nlcb; i++) {
    IecLcb *l = &model->lcbs[i];
    if (!l->log_ena || !l->buf_pend || !l->buf_ms || !l->log_ref[0]) continue;
    if (now_ms - l->buf_open < l->buf_ms) continue;
    lcb_emit(model, l, l->pend_txt[0] ? l->pend_txt : "chg");
  }
}

/* 按名字找进程内日志。找不到返回 NULL。 */
static const IecLog *log_of(const IecModel *model, const char *name) {
  return iec_log_find_c(model, name);
}

/* 往多行文本缓冲追加一行。 */
static int log_put_line(char *buf, size_t cap, size_t *used, const char *text) {
  size_t n = text ? strlen(text) : 0;
  if (!buf || !used || cap < 2) return IEC_ERR_ARG;
  if (*used + n + 2 > cap) return IEC_ERR_ARG;
  if (n) memcpy(buf + *used, text, n);
  *used += n;
  buf[(*used)++] = '\n';
  buf[*used] = 0;
  return IEC_OK;
}

/* 把日志里符合条件的条目标成多行文本。after 非空时跳过 EntryID 小于等于 after 的条目。 */
static int log_dump(const IecModel *model, const char *name, int has_after, uint32_t after, int has_time,
                    uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap) {
  const IecLog *log;
  size_t used = 0;
  int i;
  if (buf && cap) buf[0] = 0;
  if (!model || !name || !buf || cap < 2) return IEC_ERR_ARG;
  log = log_of(model, name);
  if (!log) return IEC_ERR_NOT_FOUND;
  for (i = 0; i < log->n; i++) {
    uint32_t ms = log->ms ? log->ms[i] : 0;
    if (has_after && log_eid(log, i) <= after) continue;
    if (has_time && (ms < start_ms || ms > stop_ms)) continue;
    if (log_put_line(buf, cap, &used, log->text && log->text[i] ? log->text[i] : "") != IEC_OK) return IEC_ERR_ARG;
  }
  return IEC_OK;
}

/* 装置侧读全部日志注解。 */
int iec_log_read(const IecModel *model, const char *name, char *buf, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_LOG)) return IEC_ERR_STATE; /* SCL Services 没开日志 */
  return log_dump(model, name, 0, 0, 0, 0, 0, buf, cap);
}

/* 从一条 Journal-Variable 序列里抽出 MMS Data，拼进 dst。 */
static int log_copy_var_data(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *used) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    IecRd one;
    uint8_t t2;
    const uint8_t *v2;
    size_t l2;
    int saw = 0, ndata = 0;
    if (tag != 0x30) return IEC_ERR_PARSE;
    one.p = v;
    one.n = l;
    one.off = 0;
    while (one.off < one.n) {
      size_t start = one.off;
      size_t tlv_n;
      if (iec_rd_tlv(&one, &t2, &v2, &l2) != 0) return IEC_ERR_PARSE;
      if (!saw && (t2 == IEC_ASN_VISIBLE || t2 == IEC_ASN_GRAPHIC)) {
        if (!l2 || !iec_vis_charset_ok(v2, l2)) return IEC_ERR_PARSE; /* 变量名不能空，且只能 ISO 646 */
        saw = 1;
        continue;
      }
      if (!saw) return IEC_ERR_PARSE;
      if (ndata) return IEC_ERR_PARSE; /* Journal-Variable 名字后面只能有一条 Data */
      if (t2 != IEC_MMS_DATA_BOOL && t2 != IEC_MMS_DATA_BITSTR && t2 != IEC_MMS_DATA_INT && t2 != IEC_MMS_DATA_UINT &&
          t2 != IEC_MMS_DATA_FLOAT && t2 != IEC_MMS_DATA_OCTET && t2 != IEC_MMS_DATA_VIS && t2 != IEC_MMS_DATA_UTF8 &&
          t2 != IEC_MMS_DATA_UTC && t2 != IEC_MMS_DATA_BTIME && t2 != IEC_MMS_DATA_ARRAY && t2 != IEC_MMS_DATA_STRUCT &&
          t2 != IEC_ASN_ENUMERATED)
        return IEC_ERR_PARSE; /* 名字后面必须是 MMS Data */
      tlv_n = one.off - start;
      if (!used || *used + tlv_n > cap) return IEC_ERR_ARG;
      if (dst && tlv_n) memcpy(dst + *used, one.p + start, tlv_n);
      *used += tlv_n;
      ndata = 1;
    }
    if (!saw || !ndata) return IEC_ERR_PARSE;
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 把各条 Journal-Variable 里的 MMS Data 拼进 dst。没有变量的条目跳过。 */
int iec_log_vars(const IecModel *model, const char *name, uint8_t *dst, size_t cap, size_t *out_len) {
  const IecLog *log;
  size_t used = 0;
  int i, rc;
  if (out_len) *out_len = 0;
  if (!model || !name || !dst || cap == 0) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_LOG)) return IEC_ERR_STATE; /* SCL Services 没开日志 */
  log = log_of(model, name);
  if (!log) return IEC_ERR_NOT_FOUND;
  for (i = 0; i < log->n; i++) {
    if (!log->vars || !log->vars[i] || !log->vars_n || !log->vars_n[i]) continue;
    rc = log_copy_var_data(log->vars[i], log->vars_n[i], dst, cap, &used);
    if (rc != IEC_OK) return rc;
  }
  if (out_len) *out_len = used;
  return IEC_OK;
}

/* 装置侧 QueryLogAfter。entry 是大端 EntryID。 */
int iec_log_after(const IecModel *model, const char *name, const uint8_t *entry, size_t n, char *buf, size_t cap) {
  uint32_t after = 0;
  size_t i, w;
  if (!model) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_LOG)) return IEC_ERR_STATE; /* SCL Services 没开日志 */
  if (n && !entry) return IEC_ERR_ARG;
  if (!n) return log_dump(model, name, 0, 0, 0, 0, 0, buf, cap);
  if (n != 4 && n != 8) return IEC_ERR_ARG; /* EntryID 只能 4 或 8 字节 */
  w = 4;
  for (i = 0; i < w; i++) after = (after << 8) | entry[n - w + i];
  return log_dump(model, name, 1, after, 0, 0, 0, buf, cap);
}

/* 装置侧 QueryLogByTime。 */
int iec_log_by_time(const IecModel *model, const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf,
                    size_t cap) {
  if (!model) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_LOG)) return IEC_ERR_STATE; /* SCL Services 没开日志 */
  return log_dump(model, name, 0, 0, 1, start_ms, stop_ms, buf, cap);
}

/* 进程内日志名列表。 */
int iec_log_names(const IecModel *model, char *buf, size_t cap) {
  size_t used = 0;
  int i;
  if (buf && cap) buf[0] = 0;
  if (!model || !buf || cap < 2) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* 列日志名是 GetDirectory */
  for (i = 0; i < model->nlog; i++) {
    char nm[IEC_OBJREF_MAX];
    if (!model->logs[i].name) continue;
    if (iec_log_list_name(model, &model->logs[i], nm, sizeof(nm)) != IEC_OK) return IEC_ERR_ARG;
    if (log_put_line(buf, cap, &used, nm) != IEC_OK) return IEC_ERR_ARG;
  }
  return IEC_OK;
}

/* 清空日志。name 是日志名。
   model 模型句柄；name 名字。 */
int iec_log_clear(IecModel *model, const char *name) {
  IecLog *log;
  int j;
  if (!model || !name) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_LOG)) return IEC_ERR_STATE; /* SCL Services 没开日志 */
  log = iec_log_find(model, name);
  if (!log) return IEC_ERR_NOT_FOUND;
  if (log->vars) {
    for (j = 0; j < log->n; j++) {
      free(log->vars[j]);
      log->vars[j] = NULL;
    }
  }
  log->n = 0;
  log->seq0 = 0; /* 清空后 EntryID 再从 0 起 */
  /* 对应 LCB 的 OldEntr/NewEntr 一并清掉，避免清空后仍指向旧条目。 */
  for (j = 0; j < model->nlcb; j++) {
    IecLcb *l = &model->lcbs[j];
    char pub[IEC_OBJREF_MAX];
    if (!l->log_ref[0] || !log->name) continue;
    if (log->domain && lcb_journal_ld(l) && lcb_journal_ld(l)->domain &&
        strcmp(lcb_journal_ld(l)->domain, log->domain) != 0)
      continue;
    if (strcmp(l->log_ref, log->name) == 0 || strcmp(lcb_log_name(l), log->name) == 0) {
      /* SCL logName 或 domain/日志名 */
    } else {
      snprintf(pub, sizeof(pub), "%s/%s", log->domain ? log->domain : "", log->name);
      if (strcmp(l->log_ref, pub) != 0) continue;
    }
    l->nentry = 0;
    memset(l->old_id, 0, 8);
    memset(l->new_id, 0, 8);
    iec_time_now(l->old_tm);
    memcpy(l->new_tm, l->old_tm, 8);
    l->buf_pend = 0;
  }
  return IEC_OK;
}

/* 装置侧写 TrgOps。bits 是 8-1 位串。正在记日志时不能改。 */
int iec_lcb_set_trgops(IecModel *model, int index, uint32_t bits) {
  iec_model_lock(model);

  IecLcb *l = lcb_mut(model, index);
  if (!l) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (svc_off(model, IEC_SVC_LOG)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开日志 */
  if (l->log_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_log_seen, model->set_log_trg, l->log_ena)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* LogSettings trgOps */
  if (bits & ~0x3Eu) { iec_model_unlock(model); return IEC_ERR_ARG; } /* TrgOps 必须 6 位，bit0 保留 */
  l->trg = lcb_trg_from_wire(bits);
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 IntgPd，毫秒；0 表示没有完整性周期。 */
int iec_lcb_set_intgpd(IecModel *model, int index, uint32_t ms) {
  iec_model_lock(model);

  IecLcb *l = lcb_mut(model, index);
  if (!l) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (svc_off(model, IEC_SVC_LOG)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开日志 */
  if (l->log_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_log_seen, model->set_log_intg, l->log_ena)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* LogSettings intgPd */
  l->intg_ms = ms;
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 BufTm，毫秒。 */
int iec_lcb_set_buftm(IecModel *model, int index, uint32_t ms) {
  iec_model_lock(model);

  IecLcb *l = lcb_mut(model, index);
  if (!l) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (svc_off(model, IEC_SVC_LOG)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开日志 */
  if (l->log_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  l->buf_ms = ms;
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧改 DatSet。空串解绑。日志没有 ConfRev。 */
int iec_lcb_set_datset(IecModel *model, int index, const char *datset) {
  iec_model_lock(model);

  IecLcb *l = lcb_mut(model, index);
  if (!l) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (svc_off(model, IEC_SVC_LOG)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开日志 */
  if (l->log_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_log_seen, model->set_log_ds, l->log_ena)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* LogSettings datSet */
  if (iec_cb_bind_datset(model, l->ld, l->ln, datset, &l->ds, NULL) != 0) { iec_model_unlock(model); return IEC_ERR_NOT_FOUND; }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 LogRef。空串失败。 */
int iec_lcb_set_logref(IecModel *model, int index, const char *logref) {
  iec_model_lock(model);

  IecLcb *l = lcb_mut(model, index);
  if (!l || !logref || !logref[0]) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (svc_off(model, IEC_SVC_LOG)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开日志 */
  if (l->log_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (!iec_vis_charset_ok((const uint8_t *)logref, strlen(logref))) { iec_model_unlock(model); return IEC_ERR_ARG; } /* LogRef 只能 ISO 646 */
  if (iec_copy_str_fit(l->log_ref, sizeof(l->log_ref), logref) != 0) { iec_model_unlock(model); return IEC_ERR_ARG; }
  iec_log_ensure_ld(model, l->log_ld ? l->log_ld : l->ld, l->log_ln ? l->log_ln : l->ln, lcb_log_name(l));
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 OptFlds，8 位。 */
int iec_lcb_set_optflds(IecModel *model, int index, uint32_t bits) {
  iec_model_lock(model);

  IecLcb *l = lcb_mut(model, index);
  if (!l) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (svc_off(model, IEC_SVC_LOG)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开日志 */
  if (l->log_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (bits > 0xFFu) { iec_model_unlock(model); return IEC_ERR_ARG; } /* OptFlds 只有 8 位 */
  l->opt = (uint8_t)bits;
  iec_model_unlock(model); return IEC_OK;
}
