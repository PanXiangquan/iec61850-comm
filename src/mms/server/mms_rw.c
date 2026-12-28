/* mms.c：读写下发处理。 */
/* 解析 indexRange。lowIndex / numberOfElements 可以是上下文标签或 INTEGER。 */
static int parse_index_range(const uint8_t *p, size_t n, uint32_t *low, uint32_t *cnt) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int gotl = 0, gotn = 0;
  if (!p || !low || !cnt) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    uint32_t u = 0;
    if (iec_rd_uint(v, l, &u) != 0) return -1;
    if (!gotl && (tag == 0x80 || tag == 0x02)) {
      *low = u;
      gotl = 1;
    } else if (!gotn && (tag == 0x81 || tag == 0x02)) {
      *cnt = u;
      gotn = 1;
    } else
      return -1;
  }
  if (rd.off != rd.n || !gotl || !gotn) return -1;
  return 0;
}

/* 解析一条 AlternateAccess CHOICE。 */
static int parse_alt_choice(uint8_t tag, const uint8_t *v, size_t l, IecVarAcc *va) {
  IecRd rd;
  uint8_t t2;
  const uint8_t *v2;
  size_t l2;
  uint32_t u = 0, low = 0, cnt = 0;
  char comp[65];
  if (!va) return -1;
  if (tag == 0x82 || tag == 0x02) { /* index */
    if (iec_rd_uint(v, l, &u) != 0) return -1;
    return alt_push(va, IEC_ALT_INDEX, u, 0, NULL);
  }
  if (tag == 0xA3) { /* indexRange */
    if (parse_index_range(v, l, &low, &cnt) != 0) return -1;
    return alt_push(va, IEC_ALT_RANGE, low, cnt, NULL);
  }
  if (tag == 0x84) {
    if (l) return -1; /* allElements 内容应为空 */
    return alt_push(va, IEC_ALT_ALL, 0, 0, NULL);
  }
  if (tag == 0xA5) { /* named component */
    int got = 0;
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    comp[0] = 0;
    while (iec_rd_tlv(&rd, &t2, &v2, &l2) == 0) {
      if (!got && (t2 == 0x80 || t2 == IEC_ASN_VISIBLE)) {
        if (!l2 || !iec_vis_charset_ok(v2, l2) || iec_copy_vis_fit(v2, l2, comp, sizeof(comp)) != 0)
          return -1; /* 结构成员名不能空，且只能 ISO 646 可打印 */
        got = 1;
      } else if (parse_alt_choice(t2, v2, l2, va) != 0)
        return -1;
    }
    if (rd.off != rd.n || !got) return -1;
    /* 先记下成员，再处理后面的 access。上面 access 已经推进去了，成员要插到它们前面。 */
    if (va->nalt >= IEC_ALT_MAX) return -1;
    {
      int i;
      for (i = va->nalt; i > 0; i--) va->alt[i] = va->alt[i - 1];
      memset(&va->alt[0], 0, sizeof(va->alt[0]));
      va->alt[0].kind = IEC_ALT_COMP;
      if (iec_copy_str_fit(va->alt[0].comp, sizeof(va->alt[0].comp), comp) != 0) return -1;
      va->nalt++;
    }
    return 0;
  }
  if (tag == 0xA1) { /* selectAccess */
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &t2, &v2, &l2) != 0 || rd.off != rd.n) return -1;
    if (t2 == 0x80 || t2 == IEC_ASN_VISIBLE) {
      if (!l2 || !iec_vis_charset_ok(v2, l2) || iec_copy_vis_fit(v2, l2, comp, sizeof(comp)) != 0)
        return -1; /* 结构成员名不能空，且只能 ISO 646 可打印 */
      return alt_push(va, IEC_ALT_COMP, 0, 0, comp);
    }
    if (t2 == 0x81) {
      if (iec_rd_uint(v2, l2, &u) != 0) return -1;
      return alt_push(va, IEC_ALT_INDEX, u, 0, NULL);
    }
    if (t2 == 0xA2) {
      if (parse_index_range(v2, l2, &low, &cnt) != 0) return -1;
      return alt_push(va, IEC_ALT_RANGE, low, cnt, NULL);
    }
    if (t2 == 0x83) {
      if (l2) return -1; /* allElements 内容应为空 */
      return alt_push(va, IEC_ALT_ALL, 0, 0, NULL);
    }
    return -1;
  }
  if (tag == 0xA0) { /* selectAlternateAccess */
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    while (iec_rd_tlv(&rd, &t2, &v2, &l2) == 0) {
      if (t2 & 0x20 && t2 != 0xA0 && t2 != 0xA1 && t2 != 0xA3 && t2 != 0xA5) {
        if (parse_alt_list(v2, l2, va) != 0) return -1;
      } else if (parse_alt_choice(t2, v2, l2, va) != 0)
        return -1;
    }
    if (rd.off != rd.n) return -1;
    return 0;
  }
  return -1;
}

/* 解析一条变量说明：名字加可选 AlternateAccess。
   p SEQUENCE 内容；n；va。 */
static int parse_one_var(const uint8_t *p, size_t n, IecVarAcc *va) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int named = 0;
  if (!p || !va) return -1;
  memset(va, 0, sizeof(*va));
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA0) {
      if (named) return -1; /* 一条变量说明只能有一个名字 */
      if (parse_obj_name(v, l, va->domain, sizeof(va->domain), va->item, sizeof(va->item)) != 0) return -1;
      named = 1;
      continue;
    }
    if (tag == 0xA5) {
      if (parse_alt_list(v, l, va) != 0) return -1;
      continue;
    }
    return -1; /* 变量说明里不能夹其它标签 */
  }
  if (rd.off != rd.n || !named) return -1;
  return 0;
}

/* 解析 Read/Write 的 variableAccessSpecification。listName 时只有一条。
   body；n；out 堆上数组，调用方 free；nv 条数。 */
static int parse_var_access(const uint8_t *body, size_t n, IecVarAcc **out, int *nv) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  IecVarAcc *va = NULL;
  int cap = 0, count = 0;
  if (out) *out = NULL;
  if (nv) *nv = 0;
  if (!body || !out || !nv) return -1;
  rd.p = body;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (l != 1) return -1; /* specificationWithResult 必须是 1 字节 BOOLEAN */
      continue;
    }
    if (tag == 0xA1 && count == 0 && !va) { /* variableListName */
      va = (IecVarAcc *)calloc(1, sizeof(IecVarAcc));
      if (!va) return -1;
      if (parse_obj_name(v, l, va[0].domain, sizeof(va[0].domain), va[0].item, sizeof(va[0].item)) != 0) {
        free(va);
        return -1;
      }
      count = 1;
      continue; /* 后面还要走完请求体，半截不能当成功 */
    }
    if (tag == 0xA0 && count == 0 && !va) { /* listOfVariable */
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
        IecVarAcc one;
        IecVarAcc *p;
        if (t2 != 0x30) {
          free(va);
          return -1;
        }
        if (parse_one_var(v2, l2, &one) != 0) {
          free(va);
          return -1;
        }
        if (count >= cap) {
          cap = cap ? cap * 2 : 4;
          p = (IecVarAcc *)realloc(va, (size_t)cap * sizeof(IecVarAcc));
          if (!p) {
            free(va);
            return -1;
          }
          va = p;
        }
        va[count++] = one;
      }
      if (in.off != in.n) {
        free(va);
        return -1;
      }
    }
  }
  if (rd.off != rd.n || count < 1) {
    free(va);
    return -1;
  }
  *out = va;
  *nv = count;
  return 0;
}

/* 数组第 index 个子节点。 */
static IecNode *node_at(IecNode *n, uint32_t index) {
  IecNode *c;
  uint32_t i = 0;
  if (!n) return NULL;
  for (c = n->child; c; c = c->next, i++)
    if (i == index) return c;
  return NULL;
}

/* 数组子节点个数。 */
static uint32_t node_kids(const IecNode *n) {
  uint32_t k = 0;
  const IecNode *c;
  if (!n) return 0;
  for (c = n->child; c; c = c->next) k++;
  return k;
}

/* 按 AlternateAccess 走到目标节点。区间选择停在数组上，range/low/cnt 写出。 */
static int walk_alt(IecNode **node, const IecVarAcc *va, int *range, uint32_t *low, uint32_t *cnt) {
  int i;
  if (range) *range = 0;
  if (low) *low = 0;
  if (cnt) *cnt = 0;
  if (!node || !*node || !va) return -1;
  for (i = 0; i < va->nalt; i++) {
    const IecAltSel *s = &va->alt[i];
    if (s->kind == IEC_ALT_COMP) {
      *node = iec_node_child_named(*node, s->comp);
      if (!*node) return -1;
    } else if (s->kind == IEC_ALT_INDEX) {
      if ((*node)->kind != IEC_KIND_ARRAY) return -1;
      *node = node_at(*node, s->index);
      if (!*node) return -1;
    } else if (s->kind == IEC_ALT_ALL) {
      if ((*node)->kind != IEC_KIND_ARRAY) return -1;
    } else if (s->kind == IEC_ALT_RANGE) {
      uint32_t kids;
      if ((*node)->kind != IEC_KIND_ARRAY) return -1;
      kids = node_kids(*node);
      if (s->count && (s->index >= kids || s->index + s->count < s->index || s->index + s->count > kids)) return -1;
      if (range) *range = 1;
      if (low) *low = s->index;
      if (cnt) *cnt = s->count;
      if (i + 1 != va->nalt) return -1; /* 区间后面不能再选 */
    } else
      return -1;
  }
  return 0;
}

/* 把 AlternateAccess 选中的节点编进 AccessResult。 */
static void encode_read_var(IecModel *model, const IecVarAcc *va, uint32_t client_id, IecBuf *resp) {
  IecNode *node = NULL;
  char fc[4];
  IecBuf data;
  int range = 0;
  uint32_t low = 0, cnt = 0, i;
  if (!va) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (va->nalt == 0) {
    encode_read_result(model, va->domain, va->item, client_id, resp);
    return;
  }
  if (!svc_can_read(model, va->domain, va->item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  if (!strchr(va->item, '$') || iec_dollar_count(va->item) == 1 || item_is_cb(va->item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST); /* AlternateAccess 只用于数据树 */
    return;
  }
  if (iec_model_lookup_mms(model, va->domain, va->item, &node, fc, sizeof(fc)) != IEC_OK || !node) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (walk_alt(&node, va, &range, &low, &cnt) != 0 || !node) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  memset(&data, 0, sizeof(data));
  if (range) {
    size_t at = iec_buf_open(&data, IEC_MMS_DATA_ARRAY);
    for (i = 0; i < cnt; i++) {
      IecNode *c = node_at(node, low + i);
      if (!c || iec_encode_data(&data, c, fc, c->kind == IEC_KIND_STRUCT) != IEC_OK) {
        iec_buf_free(&data);
        iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
        return;
      }
    }
    iec_buf_close(&data, at);
    if (data.len) iec_buf_bytes(resp, data.data, data.len);
    for (i = 0; i < cnt; i++) {
      IecNode *c = node_at(node, low + i);
      if (c) iec_node_consume_transient(c);
    }
    iec_buf_free(&data);
    return;
  } else if (iec_encode_data(&data, node, fc, node->kind == IEC_KIND_STRUCT) != IEC_OK) {
    iec_buf_free(&data);
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_TYPE);
    return;
  }
  if (data.len) iec_buf_bytes(resp, data.data, data.len);
  iec_node_consume_transient(node); /* 读完脉冲对象回到缺省 */
  iec_buf_free(&data);
}

/* 处理读请求。一份请求可含多个变量。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲；client_id 客户端编号。 */
static int handle_read(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp, uint32_t client_id) {
  IecVarAcc *vars = NULL;
  int np = 0, i;
  size_t pdu, svc, list;
  {
    static const uint8_t ok[] = {0x80, 0xA0, 0xA1};
    if (mms_tags_only(body, n, ok, 3) != 0) return confirmed_parse(resp, invoke); /* 读请求只能带结果开关、变量表或变量表名 */
    if (mms_count_tag(body, n, 0x80) > 1 || mms_count_tag(body, n, 0x80) < 0) return confirmed_parse(resp, invoke);
    {
      IecRd rd0;
      uint8_t t0;
      const uint8_t *v0;
      size_t l0;
      rd0.p = body;
      rd0.n = n;
      rd0.off = 0;
      while (iec_rd_tlv(&rd0, &t0, &v0, &l0) == 0) {
        if (t0 == 0x80 && l0 != 1) return confirmed_parse(resp, invoke); /* specificationWithResult 必须 1 字节 */
      }
    }
    if (mms_count_tag(body, n, 0xA0) < 0 || mms_count_tag(body, n, 0xA1) < 0 ||
        mms_count_tag(body, n, 0xA0) + mms_count_tag(body, n, 0xA1) != 1)
      return confirmed_parse(resp, invoke); /* 变量表和变量表名只能选一种 */
  }
  if (parse_var_access(body, n, &vars, &np) != 0 || np < 1) {
    free(vars);
    return confirmed_parse(resp, invoke);
  }
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_buf_open(resp, 0xA4);
  list = iec_buf_open(resp, 0xA0);
  for (i = 0; i < np; i++) encode_read_var(model, &vars[i], client_id, resp);
  iec_buf_close(resp, list);
  iec_buf_close(resp, svc);
  iec_buf_close(resp, pdu);
  free(vars);
  return 0;
}

/* 写一个变量，结果 0x81 成功或 0x80 错误。
   model 模型句柄；domain MMS 域名；item MMS 对象名；data 字节内容；data_n data 长度；client_id 客户端编号；resp 响应缓冲。 */
static void encode_write_result(IecModel *model, const char *domain, const char *item, const uint8_t *data, size_t data_n,
                                uint32_t client_id, IecBuf *resp) {
  IecNode *node = NULL;
  char fc[4];
  int mms_err = 0;
  int rc;
  if (!svc_can_write(model, domain, item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  if (!sgcb_ok(model, domain, item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST); /* 没有 SettingControl 的 LD 上没有 SGCB */
    return;
  }
  if (model && model->logical_st == 1) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED); /* no-state-changes-allowed */
    return;
  }
  rc = run_cb_mms(model, item, 1, data, data_n, NULL, &mms_err, client_id);
  if (rc == 1) rc = iec_cb_mms(model, domain, item, 1, data, data_n, NULL, &mms_err, client_id);
  if (rc == 0) iec_buf_uint(resp, 0x81, 0);
  else if (rc < 0) iec_buf_uint(resp, 0x80, mms_err ? (uint32_t)mms_err : IEC_MMS_DA_DENIED);
  else {
    rc = iec_model_lookup_mms(model, domain, item, &node, fc, sizeof(fc));
    if (rc != IEC_OK || !node) iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    else if (strcmp(fc, iec_fc_name(IEC_FC_SR)) == 0)
      iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    else if (iec_apply_data(model, node, data, data_n, fc, client_id, &mms_err) != IEC_OK)
      iec_buf_uint(resp, 0x80, mms_err ? (uint32_t)mms_err : IEC_MMS_DA_DENIED);
    else
      iec_buf_uint(resp, 0x81, 0);
  }
}

/* 写数据集各成员。
   model 模型句柄；domain MMS 域名；item MMS 对象名；data 字节内容；data_n data 长度；client_id 客户端编号；resp 响应缓冲。 */
static void encode_write_dataset(IecModel *model, const char *domain, const char *item, const uint8_t *data, size_t data_n,
                                 uint32_t client_id, IecBuf *resp) {
  IecDataSet *ds = iec_ds_by_item(model, domain, item);
  IecRd rd;
  int i, mms_err = 0;
  if (model && !(model->svc & IEC_SVC_SETDS)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  if (!ds) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (model && model->logical_st == 1) {
    for (i = 0; i < ds->nmem; i++) iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  rd.p = data;
  rd.n = data_n;
  rd.off = 0;
  {
    int nt = 0;
    IecRd cnt = rd;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    while (iec_rd_tlv(&cnt, &tag, &v, &l) == 0) nt++;
    if (cnt.off != cnt.n || nt != ds->nmem) {
      for (i = 0; i < ds->nmem; i++) iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
      return; /* Data 条数必须等于成员数，多了少了或半截都不写 */
    }
  }
  for (i = 0; i < ds->nmem; i++) {
    size_t start = rd.off;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) {
      iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
      break;
    }
    if (!ds->mem[i]) iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    else if (iec_apply_data(model, ds->mem[i], data + start, rd.off - start, iec_ds_fc_at(ds, i), client_id, &mms_err) !=
             IEC_OK)
      iec_buf_uint(resp, 0x80, mms_err ? (uint32_t)mms_err : IEC_MMS_DA_DENIED);
    else
      iec_buf_uint(resp, 0x81, 0);
  }
}

/* 按 AlternateAccess 写入选中的节点或数组区间。 */
static void encode_write_var(IecModel *model, const IecVarAcc *va, const uint8_t *data, size_t data_n, uint32_t client_id,
                             IecBuf *resp) {
  IecNode *node = NULL;
  char fc[4];
  int mms_err = 0, range = 0, rc;
  uint32_t low = 0, cnt = 0, i;
  if (!va) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (va->nalt == 0) {
    encode_write_result(model, va->domain, va->item, data, data_n, client_id, resp);
    return;
  }
  if (!svc_can_write(model, va->domain, va->item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  if (model && model->logical_st == 1) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  if (!strchr(va->item, '$') || iec_dollar_count(va->item) == 1 || item_is_cb(va->item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (iec_model_lookup_mms(model, va->domain, va->item, &node, fc, sizeof(fc)) != IEC_OK || !node) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (walk_alt(&node, va, &range, &low, &cnt) != 0 || !node) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (range) {
    IecRd rd;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0xA1 || rd.off != rd.n) {
      iec_buf_uint(resp, 0x80, IEC_MMS_DA_TYPE);
      return;
    }
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    for (i = 0; i < cnt; i++) {
      size_t start = rd.off;
      IecNode *c;
      if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) {
        iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
        return;
      }
      c = node_at(node, low + i);
      if (!c || iec_apply_data(model, c, rd.p + start, rd.off - start, fc, client_id, &mms_err) != IEC_OK) {
        iec_buf_uint(resp, 0x80, mms_err ? (uint32_t)mms_err : IEC_MMS_DA_DENIED);
        return;
      }
    }
    if (rd.off != rd.n) {
      iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
      return;
    }
    iec_buf_uint(resp, 0x81, 0);
    return;
  }
  rc = iec_apply_data(model, node, data, data_n, fc, client_id, &mms_err);
  if (rc != IEC_OK) iec_buf_uint(resp, 0x80, mms_err ? (uint32_t)mms_err : IEC_MMS_DA_DENIED);
  else iec_buf_uint(resp, 0x81, 0);
}

/* 处理写请求。一份请求可含多个变量。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲；client_id 客户端编号。 */
static int handle_write(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp, uint32_t client_id) {
  IecVarAcc *vars = NULL;
  const uint8_t *data = NULL;
  size_t data_n = 0, pdu, svc, list;
  int np = 0, i;
  {
    static const uint8_t ok[] = {0xA0, 0xA1};
    int n0, n1;
    if (mms_tags_only(body, n, ok, 2) != 0) return confirmed_parse(resp, invoke); /* 写请求只能带变量表/表名和 Data */
    n0 = mms_count_tag(body, n, 0xA0);
    n1 = mms_count_tag(body, n, 0xA1);
    if (n0 < 0 || n1 < 0 || n1 > 1 || (n1 == 1 && n0 != 1) || (n1 == 0 && n0 != 2))
      return confirmed_parse(resp, invoke); /* 写要么变量表+Data，要么表名+Data */
  }
  if (parse_var_access(body, n, &vars, &np) != 0 || np < 1) {
    free(vars);
    return confirmed_parse(resp, invoke);
  }
  if (parse_write_data(body, n, &data, &data_n) != 0) {
    free(vars);
    return confirmed_parse(resp, invoke);
  }
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_buf_open(resp, 0xA5);
  list = iec_buf_open(resp, 0xA0);
  if (np == 1 && vars[0].nalt == 0 && iec_dollar_count(vars[0].item) == 1 &&
      iec_ds_by_item(model, vars[0].domain, vars[0].item))
    encode_write_dataset(model, vars[0].domain, vars[0].item, data, data_n, client_id, resp);
  else if (np <= 1)
    encode_write_var(model, &vars[0], data, data_n, client_id, resp);
  else {
    IecRd rd;
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    {
      int nt = 0;
      IecRd cnt = rd;
      uint8_t tag;
      const uint8_t *v;
      size_t l;
      while (iec_rd_tlv(&cnt, &tag, &v, &l) == 0) nt++;
      if (cnt.off != cnt.n || nt != np) {
        for (i = 0; i < np; i++) iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
        rd.off = rd.n; /* 条数对不上，一项都不写 */
      }
    }
    for (i = 0; i < np && rd.off < rd.n; i++) {
      size_t start = rd.off;
      uint8_t tag;
      const uint8_t *v;
      size_t l;
      if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) {
        for (; i < np; i++) iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
        break;
      }
      encode_write_var(model, &vars[i], data + start, rd.off - start, client_id, resp);
    }
  }
  iec_buf_close(resp, list);
  iec_buf_close(resp, svc);
  iec_buf_close(resp, pdu);
  free(vars);
  return 0;
}

