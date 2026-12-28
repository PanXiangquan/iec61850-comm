/* dir.c：控制块值、识别与 GOOSE/SV 引用。 */
/* 装置侧列出该 LN 下各类控制块 MMS 名。 */
int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap) {
  static const int kinds[] = {IEC_LN_BRCB, IEC_LN_URCB, IEC_LN_LCB, IEC_LN_SGCB, IEC_LN_GOCB, IEC_LN_MSVCB, IEC_LN_USVCB};
  size_t used = 0;
  int i;
  if (!model || !ln) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* SCL Services 没开 GetDirectory */
  if (buf && cap) buf[0] = 0;
  for (i = 0; i < (int)(sizeof(kinds) / sizeof(kinds[0])); i++) {
    char part[65536];
    const char *p;
    part[0] = 0;
    {
      int lrc = ln_objects_do(model, domain, ln, kinds[i], part, sizeof(part));
      if (lrc != IEC_OK) return lrc;
    }
    p = part;
    while (*p) {
      const char *nl = strchr(p, '\n');
      size_t w = nl ? (size_t)(nl - p) : strlen(p);
      char line[IEC_MMS_ITEM_MAX];
      if (w >= sizeof(line)) return IEC_ERR_ARG;
      memcpy(line, p, w);
      line[w] = 0;
      if (put_line(buf, cap, &used, line) != IEC_OK) return IEC_ERR_ARG;
      if (!nl) break;
      p = nl + 1;
    }
  }
  return IEC_OK;
}

/* 装置侧 GetAllCBValues：每个控制块使能或 ActSG，MMS Data 依次写入 dst。 */
int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap,
                            size_t *out_len) {
  char names[65536];
  const char *p;
  const char *dom;
  IecBuf data;
  int i;
  if (out_len) *out_len = 0;
  if (!model || !ln) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETCB) && !(model->svc & IEC_SVC_GSEDIR)) return IEC_ERR_STATE;
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  names[0] = 0;
  {
    static const int kinds[] = {IEC_LN_BRCB, IEC_LN_URCB, IEC_LN_LCB, IEC_LN_SGCB, IEC_LN_GOCB, IEC_LN_MSVCB,
                                IEC_LN_USVCB};
    size_t used = 0;
    int k;
    for (k = 0; k < (int)(sizeof(kinds) / sizeof(kinds[0])); k++) {
      char part[65536];
      const char *q;
      if (kinds[k] != IEC_LN_GOCB && kinds[k] != IEC_LN_MSVCB && kinds[k] != IEC_LN_USVCB &&
          !(model->svc & IEC_SVC_GETCB))
        continue; /* 只有 GSEDir 时只列 GOOSE/SV */
      part[0] = 0;
      if (ln_objects_do(model, dom, ln, kinds[k], part, sizeof(part)) != IEC_OK) return IEC_ERR;
      q = part;
      while (*q) {
        const char *nl = strchr(q, '\n');
        size_t w = nl ? (size_t)(nl - q) : strlen(q);
        char line[IEC_MMS_ITEM_MAX];
        if (w >= sizeof(line)) return IEC_ERR_ARG;
        memcpy(line, q, w);
        line[w] = 0;
        if (put_line(names, sizeof(names), &used, line) != IEC_OK) return IEC_ERR_ARG;
        if (!nl) break;
        q = nl + 1;
      }
    }
  }
  memset(&data, 0, sizeof(data));
  p = names;
  while (*p) {
    const char *nl = strchr(p, '\n');
    size_t w = nl ? (size_t)(nl - p) : strlen(p);
    char item[IEC_MMS_ITEM_MAX];
    if (w >= sizeof(item)) return IEC_ERR_ARG;
    memcpy(item, p, w);
    item[w] = 0;
    {
      int found = 0;
      if (strstr(item, "$BR$") || strstr(item, "$RP$")) {
        for (i = 0; i < model->nrcb; i++) {
          char one[IEC_MMS_ITEM_MAX];
          const IecRcb *r = &model->rcbs[i];
          if (!r->ln || !r->name) continue;
          if (mms_path(one, sizeof(one), r->ln->name, r->buffered ? IEC_FC_BR : IEC_FC_RP, r->name) != 0) {
            iec_buf_free(&data);
            return IEC_ERR_ARG;
          }
          if (strcmp(one, item) == 0) {
            iec_buf_bool(&data, 0x83, r->enabled);
            found = 1;
          }
        }
      } else if (strstr(item, "$GO$")) {
        for (i = 0; i < model->ngse; i++) {
          char one[IEC_MMS_ITEM_MAX];
          const IecGse *g = &model->gses[i];
          if (!g->ln || !g->name) continue;
          if (mms_path(one, sizeof(one), g->ln->name, IEC_FC_GO, g->name) != 0) {
            iec_buf_free(&data);
            return IEC_ERR_ARG;
          }
          if (strcmp(one, item) == 0) {
            iec_buf_bool(&data, 0x83, g->go_ena);
            found = 1;
          }
        }
      } else if (strstr(item, "$MS$") || strstr(item, "$US$")) {
        for (i = 0; i < model->nsv; i++) {
          char one[IEC_MMS_ITEM_MAX];
          const IecSvCb *sv = &model->svs[i];
          if (!sv->ln || !sv->name) continue;
          if (mms_path(one, sizeof(one), sv->ln->name, sv->uni ? IEC_FC_US : IEC_FC_MS, sv->name) != 0) {
            iec_buf_free(&data);
            return IEC_ERR_ARG;
          }
          if (strcmp(one, item) == 0) {
            iec_buf_bool(&data, 0x83, sv->sv_ena);
            found = 1;
          }
        }
      } else if (strstr(item, "$LG$")) {
        for (i = 0; i < model->nlcb; i++) {
          char one[IEC_MMS_ITEM_MAX];
          const IecLcb *l = &model->lcbs[i];
          if (!l->ln || !l->name) continue;
          if (mms_path(one, sizeof(one), l->ln->name, IEC_FC_LG, l->name) != 0) {
            iec_buf_free(&data);
            return IEC_ERR_ARG;
          }
          if (strcmp(one, item) == 0) {
            iec_buf_bool(&data, 0x83, l->log_ena);
            found = 1;
          }
        }
      } else if (strstr(item, "SGCB")) {
        const IecLd *sld = iec_ld_of_domain(model, dom);
        if (strcmp(ln, "LLN0") == 0 && iec_ld_has_sgcb(model, sld)) {
          iec_buf_uint(&data, 0x86, (uint32_t)model->act_sg);
          found = 1;
        }
      }
      if (!found) {
        iec_buf_free(&data);
        return IEC_ERR_NOT_FOUND;
      }
    }
    if (!nl) break;
    p = nl + 1;
  }
  return take_buf(&data, dst, cap, out_len);
}

/* 把字符串拷进调用方缓冲。空指针这一项不写。 */
static int copy_out(char *dst, size_t cap, const char *s) {
  if (!dst || cap == 0) return IEC_OK;
  if (!s) s = "";
  if (strlen(s) >= cap) {
    dst[0] = 0;
    return IEC_ERR_ARG;
  }
  memcpy(dst, s, strlen(s) + 1);
  return IEC_OK;
}

/* 装置侧 Identify。字符串与 MMS Identify 相同，版本可带通讯档名。 */
int iec_model_identify(const IecModel *model, char *vendor, size_t vcap, char *mdl, size_t mcap, char *rev,
                       size_t rcap) {
  char revbuf[272];
  const char *v = (model && model->vendor[0]) ? model->vendor : "iec61850";
  const char *m = (model && model->ident_mdl[0]) ? model->ident_mdl : "libiec61850";
  const char *base = (model && model->revision[0]) ? model->revision : iec_version();
  const char *edname = iec_edition_name(model ? iec_model_edition(model) : 0);
  int rc, rn;
  if (!model) return IEC_ERR_ARG;
  if (edname && edname[0] && !strstr(base, edname))
    rn = snprintf(revbuf, sizeof(revbuf), "%s/%s", base, edname);
  else
    rn = snprintf(revbuf, sizeof(revbuf), "%s", base);
  if (rn < 0 || (size_t)rn >= sizeof(revbuf)) return IEC_ERR_ARG;
  rc = copy_out(vendor, vcap, v);
  if (rc != IEC_OK) return rc;
  rc = copy_out(mdl, mcap, m);
  if (rc != IEC_OK) return rc;
  return copy_out(rev, rcap, revbuf);
}

/* 装置侧 GetServerStatus。logical/physical 可空。缺省 0、0。 */
int iec_model_status(const IecModel *model, uint32_t *logical, uint32_t *physical) {
  if (!model) return IEC_ERR_ARG;
  if (logical) *logical = model->logical_st;
  if (physical) *physical = model->physical_st;
  return IEC_OK;
}

/* 装置侧改 GetServerStatus。logical/physical 只能是 0～3，与 ISO 9506 一致。 */
int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical) {
  if (!model) return IEC_ERR_ARG;
  if (logical > 3 || physical > 3) return IEC_ERR_ARG;
  model->logical_st = logical;
  model->physical_st = physical;
  return IEC_OK;
}

/* 按控制块 MMS 名找数据集。 */
static IecDataSet *cb_dataset(const IecModel *model, const char *domain, const char *cb) {
  const IecLd *ld = iec_ld_of_domain(model, domain);
  int i;
  char one[IEC_MMS_ITEM_MAX];
  if (!model || !cb || !ld) return NULL;
  for (i = 0; i < model->ngse; i++) {
    const IecGse *g = &model->gses[i];
    if (!g->ln || !g->name || g->ld != ld) continue;
    if (mms_path(one, sizeof(one), g->ln->name, IEC_FC_GO, g->name) != 0) return NULL;
    if (strcmp(one, cb) == 0) return g->ds;
  }
  for (i = 0; i < model->nsv; i++) {
    const IecSvCb *sv = &model->svs[i];
    if (!sv->ln || !sv->name || sv->ld != ld) continue;
    if (mms_path(one, sizeof(one), sv->ln->name, sv->uni ? IEC_FC_US : IEC_FC_MS, sv->name) != 0) return NULL;
    if (strcmp(one, cb) == 0) return sv->ds;
  }
  for (i = 0; i < model->nlcb; i++) {
    const IecLcb *l = &model->lcbs[i];
    if (!l->ln || !l->name || l->ld != ld) continue;
    if (mms_path(one, sizeof(one), l->ln->name, IEC_FC_LG, l->name) != 0) return NULL;
    if (strcmp(one, cb) == 0) return l->ds;
  }
  for (i = 0; i < model->nrcb; i++) {
    const IecRcb *r = &model->rcbs[i];
    if (!r->ln || !r->name || !r->ds || r->ds->ld != ld) continue;
    if (mms_path(one, sizeof(one), r->ln->name, r->buffered ? IEC_FC_BR : IEC_FC_RP, r->name) != 0) return NULL;
    if (strcmp(one, cb) == 0) return r->ds;
  }
  return NULL;
}

/* 控制块 DatSet 第 index 个成员 MMS 名。 */
int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf, size_t cap) {
  IecDataSet *ds;
  if (buf && cap) buf[0] = 0;
  if (!model || !cb || !buf || cap < 2 || index < 0) return IEC_ERR_ARG;
  if (!svc_can_cb_view(model, cb)) return IEC_ERR_STATE; /* 读控制块属性要 GetCBValues 或 GSEDir */
  ds = cb_dataset(model, domain, cb);
  if (!ds || !ds->mem || index >= ds->nmem || !ds->mem[index]) return IEC_ERR_NOT_FOUND;
  return iec_ds_item_at(ds, index, buf, cap);
}

/* 成员在控制块 DatSet 里的序号，从 0 起。 */
int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member, int *index) {
  IecDataSet *ds;
  int i;
  char mem[IEC_MMS_ITEM_MAX];
  if (!model || !cb || !member || !index) return IEC_ERR_ARG;
  if (!svc_can_cb_view(model, cb)) return IEC_ERR_STATE; /* 读控制块属性要 GetCBValues 或 GSEDir */
  ds = cb_dataset(model, domain, cb);
  if (!ds || !ds->mem) return IEC_ERR_NOT_FOUND;
  for (i = 0; i < ds->nmem; i++) {
    /* 成员拼不出 MMS 名时整次查找失败，不能跳过。 */
    if (!ds->mem[i] || iec_ds_item_at(ds, i, mem, sizeof(mem)) != 0) return IEC_ERR_NOT_FOUND;
    if (strcmp(mem, member) == 0) {
      *index = i;
      return IEC_OK;
    }
  }
  return IEC_ERR_NOT_FOUND;
}

/* GetGoReference。 */
int iec_goose_ref(const IecModel *model, const char *domain, const char *gocb, int index, char *buf, size_t cap) {
  return iec_model_ds_ref(model, domain, gocb, index, buf, cap);
}

/* GetGOOSEElementNumber。 */
int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member, int *index) {
  return iec_model_ds_element(model, domain, gocb, member, index);
}

/* GetMSVReference / GetUSVReference。 */
int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap) {
  return iec_model_ds_ref(model, domain, svcb, index, buf, cap);
}

/* GetMSVElementNumber / GetUSVElementNumber。 */
int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index) {
  return iec_model_ds_element(model, domain, svcb, member, index);
}
