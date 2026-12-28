/* dir.c：数据目录、定义与读写。 */
/* 装置侧 GetDataDirectory。item 无 $ 时列出该 LN 的数据对象；否则列出第一层分量名。 */
int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap) {
  IecNode *node = NULL;
  IecNode *c;
  char fc[4];
  const char *dom;
  size_t used = 0;
  if (!model || !item) return IEC_ERR_ARG;
  if (buf && cap) buf[0] = 0;
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  if (!strchr(item, '$')) {
    if (!(model->svc & IEC_SVC_DODIR)) return IEC_ERR_STATE; /* SCL Services 没开 DataObjectDirectory */
    return ln_objects_do(model, dom, item, IEC_LN_DATA, buf, cap);
  }
  if (iec_dollar_count(item) == 1) return iec_model_dataset_dir(model, dom, item, buf, cap);
  if (item_is_cb(item) && !svc_can_cb_view(model, item)) return IEC_ERR_STATE;
  if (!item_is_cb(item) && !(model->svc & IEC_SVC_DODIR)) return IEC_ERR_STATE;
  {
    int cr = iec_cb_dir(model, dom, item, buf, cap);
    if (cr != 1) return cr;
  }
  if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK || !node) return IEC_ERR_NOT_FOUND;
  for (c = node->child; c; c = c->next) {
    if (!fc_ok(c, fc)) continue;
    if (c->name && put_line(buf, cap, &used, c->name) != IEC_OK) return IEC_ERR_ARG;
  }
  return IEC_OK;
}

/* 装置侧 GetDataDefinition 种类短名。 */
int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap) {
  IecNode *node = NULL;
  char fc[4];
  const char *dom;
  const char *nm;
  if (kind && cap) kind[0] = 0;
  if (!model || !item || !kind || cap == 0) return IEC_ERR_ARG;
  if (item_is_cb(item)) {
    if (!svc_can_cb_view(model, item)) return IEC_ERR_STATE;
  } else if (!(model->svc & IEC_SVC_GETDEF))
    return IEC_ERR_STATE; /* SCL Services 没开 GetDataObjectDefinition */
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  if (!strchr(item, '$') || iec_dollar_count(item) == 1) {
    if (!strchr(item, '$')) {
      if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK) return IEC_ERR_NOT_FOUND;
    } else if (!iec_ds_by_item(model, dom, item))
      return IEC_ERR_NOT_FOUND;
    nm = "struct";
  } else {
    int cr = iec_cb_kind(model, dom, item, kind, cap);
    if (cr != 1) return cr;
    if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK || !node) return IEC_ERR_NOT_FOUND;
    nm = iec_kind_name(node->kind);
  }
  if (strlen(nm) >= cap) return IEC_ERR_ARG;
  memcpy(kind, nm, strlen(nm) + 1);
  return IEC_OK;
}

/* 装置侧 GetDataDefinition 文本。 */
int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap) {
  IecNode *node = NULL;
  char fc[4];
  const char *dom;
  size_t used = 0;
  NameList names;
  int count, i, first = 1, rc;
  if (!model || !item || !text || cap == 0) return IEC_ERR_ARG;
  if (item_is_cb(item)) {
    if (!svc_can_cb_view(model, item)) return IEC_ERR_STATE;
  } else if (!(model->svc & IEC_SVC_GETDEF))
    return IEC_ERR_STATE; /* SCL Services 没开 GetDataObjectDefinition */
  text[0] = 0;
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  if (!strchr(item, '$')) {
    size_t nln = strlen(item);
    if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK) return IEC_ERR_NOT_FOUND;
    memset(&names, 0, sizeof(names));
    count = collect_var_names(model, dom, &names);
    if (count < 0) {
      names_free(&names);
      return IEC_ERR_NOMEM;
    }
    if (cat_s(text, cap, &used, "struct{") != 0) {
      names_free(&names);
      return IEC_ERR_ARG;
    }
    for (i = 0; i < count; i++) {
      IecNode *nd = NULL;
      char fci[4];
      if (strncmp(names.item[i], item, nln) != 0 || names.item[i][nln] != '$') continue;
      if (!item_is_data(names.item[i])) continue;
      if (!first && cat_s(text, cap, &used, ",") != 0) {
        names_free(&names);
        return IEC_ERR_ARG;
      }
      first = 0;
      if (cat_s(text, cap, &used, names.item[i]) != 0) {
        names_free(&names);
        return IEC_ERR_ARG;
      }
      if (cat_s(text, cap, &used, ":") != 0) {
        names_free(&names);
        return IEC_ERR_ARG;
      }
      if (iec_model_lookup_mms(model, dom, names.item[i], &nd, fci, sizeof(fci)) != IEC_OK || !nd) {
        names_free(&names);
        return IEC_ERR_NOT_FOUND;
      }
      if (fmt_node(nd, fci, 1, text, cap, &used) != 0) {
        names_free(&names);
        return IEC_ERR_ARG;
      }
    }
    names_free(&names);
    rc = cat_s(text, cap, &used, "}") == 0 ? IEC_OK : IEC_ERR_ARG;
    return rc;
  }
  if (iec_dollar_count(item) == 1) {
    if (!iec_ds_by_item(model, dom, item)) return IEC_ERR_NOT_FOUND;
    return cat_s(text, cap, &used, "struct") == 0 ? IEC_OK : IEC_ERR_ARG;
  }
  {
    int cr = iec_cb_def_text(model, dom, item, text, cap);
    if (cr != 1) return cr;
  }
  if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK || !node) return IEC_ERR_NOT_FOUND;
  return fmt_node(node, fc, 1, text, cap, &used) == 0 ? IEC_OK : IEC_ERR_ARG;
}

/* 装置侧 GetAllDataValues：该 LN 全部数据对象 MMS Data。 */
int iec_model_read_all(IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len) {
  NameList names;
  const char *dom;
  int count, i, rc;
  IecBuf data;
  size_t nln;
  if (out_len) *out_len = 0;
  if (!model || !ln || !dst || cap == 0) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_RW)) return IEC_ERR_STATE; /* SCL Services 没开 ReadWrite */
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  {
    IecNode *nd = NULL;
    char fc[4];
    if (iec_model_lookup_mms(model, dom, ln, &nd, fc, sizeof(fc)) != IEC_OK) return IEC_ERR_NOT_FOUND;
  }
  memset(&data, 0, sizeof(data));
  memset(&names, 0, sizeof(names));
  count = collect_var_names(model, dom, &names);
  if (count < 0) {
    names_free(&names);
    return IEC_ERR_NOMEM;
  }
  nln = strlen(ln);
  for (i = 0; i < count; i++) {
    IecNode *nd = NULL;
    char fci[4];
    if (strncmp(names.item[i], ln, nln) != 0 || names.item[i][nln] != '$') continue;
    if (!item_is_data(names.item[i])) continue;
    if (iec_model_lookup_mms(model, dom, names.item[i], &nd, fci, sizeof(fci)) != IEC_OK || !nd) {
      iec_buf_free(&data);
      names_free(&names);
      return IEC_ERR_NOT_FOUND;
    }
    if (iec_encode_data(&data, nd, fci, nd->kind == IEC_KIND_STRUCT) != IEC_OK) {
      iec_buf_free(&data);
      names_free(&names);
      return IEC_ERR;
    }
  }
  rc = take_buf(&data, dst, cap, out_len);
  if (rc == IEC_OK) {
    for (i = 0; i < count; i++) {
      IecNode *nd = NULL;
      char fci[4];
      if (strncmp(names.item[i], ln, nln) != 0 || names.item[i][nln] != '$') continue;
      if (!item_is_data(names.item[i])) continue;
      if (iec_model_lookup_mms(model, dom, names.item[i], &nd, fci, sizeof(fci)) == IEC_OK && nd)
        iec_node_consume_transient(nd);
    }
  }
  names_free(&names);
  return rc;
}

/* 装置侧 GetDataValues。无 $ 读整 LN；一个 $ 读数据集；否则读该对象。 */
int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap,
                        size_t *out_len) {
  IecNode *node = NULL;
  char fc[4];
  const char *dom;
  IecBuf data;
  if (out_len) *out_len = 0;
  if (!model || !item || !dst || cap == 0) return IEC_ERR_ARG;
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  if (!svc_can_read(model, dom, item)) return IEC_ERR_STATE;
  if (!strchr(item, '$')) return iec_model_read_all(model, dom, item, dst, cap, out_len);
  if (iec_dollar_count(item) == 1) return iec_model_dataset_read(model, dom, item, dst, cap, out_len);
  {
    IecBuf cb;
    int cr, mms_err = 0;
    memset(&cb, 0, sizeof(cb));
    cr = iec_cb_mms(model, dom, item, 0, NULL, 0, &cb, &mms_err, 0);
    if (cr == 0) return take_buf(&cb, dst, cap, out_len);
    iec_buf_free(&cb);
    if (cr < 0) return mms_err == IEC_MMS_DA_MISSING ? IEC_ERR_NOT_FOUND : IEC_ERR;
  }
  if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK || !node) return IEC_ERR_NOT_FOUND;
  memset(&data, 0, sizeof(data));
  if (iec_encode_data(&data, node, fc, node->kind == IEC_KIND_STRUCT) != IEC_OK) {
    iec_buf_free(&data);
    return IEC_ERR;
  }
  {
    int rc = take_buf(&data, dst, cap, out_len);
    if (rc == IEC_OK) iec_node_consume_transient(node); /* 读完脉冲对象回到缺省 */
    return rc;
  }
}

/* 装置侧 SetDataValues。一个 $ 写数据集；否则写该对象。本地写入 client_id 为 0。 */
int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len) {
  IecNode *node = NULL;
  char fc[4];
  const char *dom;
  int mms_err = 0;
  if (!model || !item) return IEC_ERR_ARG;
  if (len > 0 && !values) return IEC_ERR_ARG;
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  if (!svc_can_write(model, dom, item)) return IEC_ERR_STATE;
  if (!strchr(item, '$')) return IEC_ERR_ARG;
  if (iec_dollar_count(item) == 1) return iec_model_dataset_write(model, dom, item, values, len);
  {
    int cr, mms_err = 0;
    cr = iec_cb_mms(model, dom, item, 1, values, len, NULL, &mms_err, 0);
    if (cr == 0) return IEC_OK;
    if (cr < 0) return mms_err == IEC_MMS_DA_MISSING || mms_err == IEC_MMS_DA_NONEXIST ? IEC_ERR_NOT_FOUND : IEC_ERR;
  }
  if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK || !node) return IEC_ERR_NOT_FOUND;
  return iec_apply_data(model, node, values, len, fc, 0, &mms_err);
}

