/* data.c：数据写入与取代 MMS。 */
/* 对一个节点应用 MMS Data。Oper、SBOw、Cancel 按控制结构处理。
   model 模型句柄；node 数据节点；p 当前缓冲；n 长度或个数；fc 功能约束；client_id 客户端编号；mms_err。 */
int iec_apply_data(IecModel *model, IecNode *node, const uint8_t *p, size_t n, const char *fc,
                   uint32_t client_id, int *mms_err) {
  if (!node || !p || n == 0) return IEC_ERR_ARG;
  if (fc && strcmp(fc, iec_fc_name(IEC_FC_SR)) == 0) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_STATE;
  }
  /* 结构或数组自己标了 RO 或 Spec，整段写入都拒绝。Oper 走控制，不看 valKind。 */
  if ((node->val_kind == 1 || node->val_kind == 3) &&
      !(node->kind == IEC_KIND_STRUCT && node->name &&
        (strcmp(node->name, "Oper") == 0 || strcmp(node->name, "SBOw") == 0 ||
         strcmp(node->name, "Cancel") == 0 || strcmp(node->name, "SBO") == 0))) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  if (node->kind == IEC_KIND_STRUCT && node->name &&
      (strcmp(node->name, "Oper") == 0 || strcmp(node->name, "SBOw") == 0 || strcmp(node->name, "Cancel") == 0 ||
       strcmp(node->name, "SBO") == 0))
    return apply_control(model, node, p, n, client_id, mms_err);
  if (node->kind != IEC_KIND_STRUCT && node->kind != IEC_KIND_ARRAY) {
    int rc = apply_leaf(model, node, p, n, fc, client_id, mms_err);
    if (rc == IEC_OK && node->name &&
        (strcmp(node->name, "sboTimeout") == 0 || strcmp(node->name, "sboClass") == 0 ||
         strcmp(node->name, "operTimeout") == 0)) {
      char ref[IEC_OBJREF_MAX];
      if (object_ref(model, node, ref, sizeof(ref)) == 0) iec_ctl_refresh(model, ref);
    }
    return rc;
  }
  {
    IecRd rd;
    uint8_t tag;
    const uint8_t *val;
    size_t len;
    IecNode *c;
    rd.p = p;
    rd.n = n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &len) != 0) return IEC_ERR_PARSE;
    if (rd.off != rd.n) return IEC_ERR_PARSE; /* 结构/数组外壳后面不能剩半截 */
    if (node->kind == IEC_KIND_ARRAY && tag != 0xA1) {
      if (mms_err) *mms_err = IEC_MMS_DA_TYPE;
      return IEC_ERR_TYPE;
    }
    if (node->kind == IEC_KIND_STRUCT && tag != 0xA2) {
      if (mms_err) *mms_err = IEC_MMS_DA_TYPE;
      return IEC_ERR_TYPE;
    }
    rd.p = val;
    rd.n = len;
    rd.off = 0;
    c = node->child;
    while (c) {
      size_t start;
      uint8_t t2;
      const uint8_t *v2;
      size_t n2;
      int rc;
      /* 写 DO 时按 MMS 名里的 FC 跳过其它约束的子节点，与读结构过滤一致。 */
      if (node->kind == IEC_KIND_STRUCT && fc && fc[0] && !fc_ok(c, fc)) {
        c = c->next;
        continue;
      }
      if (rd.off >= rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      start = rd.off;
      if (iec_rd_tlv(&rd, &t2, &v2, &n2) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      rc = iec_apply_data(model, c, rd.p + start, rd.off - start, fc, client_id, mms_err);
      if (rc != IEC_OK) return rc;
      c = c->next;
    }
    if (rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_PARSE; /* 多出来的 Data 不能悄悄丢掉 */
    }
    return IEC_OK;
  }
}

/* 把一段 MMS Data 写进节点，不走控制。
   model 模型句柄；node 数据节点；p/n Data 字节。 */
int iec_data_apply(IecModel *model, IecNode *node, const uint8_t *p, size_t n) {
  return iec_apply_data(model, node, p, n, NULL, 0, NULL);
}

/* 找到可取代的值：布尔 stVal，或数据对象下的浮点。
   doo 数据对象。 */
static IecNode *sub_leaf(IecNode *doo) {
  IecNode *c;
  IecNode *g;
  IecNode *flt = NULL;
  if (!doo) return NULL;
  for (c = doo->child; c; c = c->next) {
    if (c->kind == IEC_KIND_BOOL && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_INT && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_UINT && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_VIS && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_UTF8 && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_UTC && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_BTIME && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_OCTET && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_BITSTR && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_FLOAT) flt = c;
    for (g = c->child; g && !flt; g = g->next)
      if (g->kind == IEC_KIND_FLOAT) flt = g;
  }
  return flt;
}

/* 数据对象能否被取代。 */
int iec_can_substitute(const IecNode *doo) {
  return sub_leaf((IecNode *)doo) != NULL;
}
/* 品质节点。浮点在 mag 下面时，q 在数据对象上。
   leaf。 */
static IecNode *quality_of(IecNode *leaf) {
  IecNode *p;
  IecNode *c;
  if (!leaf) return NULL;
  for (p = leaf->parent; p; p = p->parent) {
    for (c = p->child; c; c = c->next)
      if (c->name && strcmp(c->name, "q") == 0) return c;
  }
  return NULL;
}

/* 取代开关或取代值变了，通知值和品质。
   leaf。 */
static void sub_notify(IecNode *leaf) {
  IecNode *q;
  if (!leaf || !leaf->owner) return;
  iec_node_note_change(leaf->owner, leaf, IEC_TRG_DCHG);
  q = quality_of(leaf);
  if (q) iec_node_note_change(leaf->owner, q, IEC_TRG_QCHG);
}

/* 从布尔、浮点或包着浮点的结构里取出浮点。
   p 当前缓冲；n 长度或个数；out 输出。 */
static int take_sub_float(const uint8_t *p, size_t n, float *out) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0) return -1;
  if (rd.off != rd.n && !(tag & 0x20)) return -1;
  if ((tag & 0x20) && l) {
    if (rd.off != rd.n) return -1;
    rd.p = val;
    rd.n = l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || rd.off != rd.n) return -1;
  }
  if (tag != 0x87 || l < 5) return -1;
  {
    uint32_t u = ((uint32_t)val[1] << 24) | ((uint32_t)val[2] << 16) | ((uint32_t)val[3] << 8) | val[4];
    memcpy(out, &u, 4);
  }
  return 0;
}

/* 写请求里的 data 是一条 MMS Data TLV。结构则再剥一层。 */
static int take_data_tlv(const uint8_t *p, size_t n, uint8_t *tag, const uint8_t **val, size_t *l) {
  IecRd rd;
  if (!p || !tag || !val || !l) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, tag, val, l) != 0) return -1;
  if (*tag & 0x20) {
    if (rd.off != rd.n || !*l) return -1;
    rd.p = *val;
    rd.n = *l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, tag, val, l) != 0 || rd.off != rd.n) return -1;
    return 0;
  }
  return rd.off == rd.n ? 0 : -1;
}

/* 从写请求 Data TLV 取出 FLOAT64。 */
static int take_sub_double(const uint8_t *p, size_t n, double *out) {
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  uint64_t u;
  if (!out || take_data_tlv(p, n, &tag, &val, &l) != 0 || tag != 0x87 || l != 9 || val[0] != 11) return -1;
  u = ((uint64_t)val[1] << 56) | ((uint64_t)val[2] << 48) | ((uint64_t)val[3] << 40) | ((uint64_t)val[4] << 32) |
      ((uint64_t)val[5] << 24) | ((uint64_t)val[6] << 16) | ((uint64_t)val[7] << 8) | val[8];
  memcpy(out, &u, 8);
  return 0;
}

/* 从写请求 Data TLV 取出 UTC。BinaryTime 4/6 字节也收下。 */
static int take_sub_utc(const uint8_t *p, size_t n, uint8_t out[8]) {
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  if (!out || take_data_tlv(p, n, &tag, &val, &l) != 0) return -1;
  if (tag == 0x91 && l == 8) {
    memcpy(out, val, 8);
    return 0;
  }
  if (tag == 0x8C && (l == 4 || l == 6)) {
    iec_btime6_to_utc(val, l, out);
    return 0;
  }
  return -1;
}

/* 从写请求 Data TLV 取出 OCTET STRING。dst 可空，只量长度。 */
static int take_sub_octets(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *ln) {
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  if (!ln || take_data_tlv(p, n, &tag, &val, &l) != 0 || tag != 0x89) return -1;
  *ln = l;
  if (!dst) return 0;
  if (l > cap) return -1;
  if (l) memcpy(dst, val, l);
  return 0;
}

/* 按名字找逻辑节点。多个逻辑设备同名时用先找到的。
   model 模型句柄；name 名字。 */
static IecNode *find_ln_named(IecModel *model, const char *name) {
  int i;
  for (i = 0; i < model->nld; i++) {
    IecNode *n = iec_ld_find_ln(&model->lds[i], name);
    if (n) return n;
  }
  return NULL;
}

/* 读写取代。使能后过程值读数改为 subVal，品质带来源取代位。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；encoded；mms_err。 */
int iec_sub_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
                IecBuf *encoded, int *mms_err) {
  char ln[IEC_LN_NAME_MAX], name[IEC_MMS_ITEM_MAX];
  const char *attr = NULL;
  IecNode *doo;
  IecNode *leaf;
  int v = 0;
  if (!model || !item || !iec_item_has_fc(item, IEC_FC_SV)) return 1;
  if (iec_mms_attr(item, iec_fc_name(IEC_FC_SV), ln, sizeof(ln), name, sizeof(name), &attr) != 0) return 1;
  doo = iec_node_child_named(find_ln_named(model, ln), name);
  leaf = sub_leaf(doo);
  if (!leaf) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  if (strcmp(attr, "subEna") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, leaf->sub_on);
      return 0;
    }
    if (iec_mms_bool(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (leaf->sub_on != (v ? 1 : 0)) {
      leaf->sub_on = v ? 1 : 0;
      sub_notify(leaf);
    }
    return 0;
  }
  if (strcmp(attr, "subVal") == 0) {
    if (leaf->kind == IEC_KIND_BOOL) {
      if (!is_write) {
        if (encoded) iec_buf_bool(encoded, 0x83, leaf->sub_bool);
        return 0;
      }
      if (iec_mms_bool(data, data_n, &v) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      leaf->sub_bool = v ? 1 : 0;
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_FLOAT) {
      float f = 0;
      double d = 0;
      if (!is_write) {
        if (encoded) {
          if (leaf->bit_len == 64) iec_buf_float64(encoded, 0x87, leaf->sub_d);
          else {
            size_t at = iec_buf_open(encoded, 0xA2);
            iec_buf_float(encoded, 0x87, leaf->sub_f);
            iec_buf_close(encoded, at);
          }
        }
        return 0;
      }
      if (leaf->bit_len == 64) {
        if (take_sub_double(data, data_n, &d) != 0) { /* 写请求是 Data TLV，不是 Read 响应 */
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        leaf->sub_d = d;
        leaf->sub_f = (float)d;
      } else {
        if (take_sub_float(data, data_n, &f) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        leaf->sub_f = f;
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_INT || leaf->kind == IEC_KIND_ENUM) {
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      int64_t iv64 = 0;
      if (!is_write) {
        if (encoded) {
          if (leaf->bit_len == 128) iec_buf_int128(encoded, 0x85, leaf->sub_i128);
          else if (leaf->bit_len == 64) iec_buf_int64(encoded, 0x85, leaf->sub_i64);
          else iec_buf_int(encoded, 0x85, leaf->sub_i32);
        }
        return 0;
      }
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (leaf->bit_len == 128) {
        if (iec_rd_int128(val, l, leaf->sub_i128) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        if (iec_i128_to_i64(leaf->sub_i128, &iv64) == 0) {
          leaf->sub_i64 = iv64;
          leaf->sub_i32 = (int32_t)iv64;
        }
        if (leaf->sub_on) sub_notify(leaf);
        return 0;
      }
      if (iec_rd_int64(val, l, &iv64) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (leaf->bit_len == 64) {
        leaf->sub_i64 = iv64;
        leaf->sub_i32 = (int32_t)iv64;
      } else {
        if (!iec_int_fits(iv64, leaf->bit_len)) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        leaf->sub_i32 = (int32_t)iv64;
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_UINT) {
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      uint64_t uv64 = 0;
      if (!is_write) {
        if (encoded) {
          if (leaf->bit_len == 128) iec_buf_uint128(encoded, 0x86, leaf->sub_u128);
          else if (leaf->bit_len == 64) iec_buf_uint64(encoded, 0x86, leaf->sub_u64);
          else iec_buf_uint(encoded, 0x86, leaf->sub_u32);
        }
        return 0;
      }
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (leaf->bit_len == 128) {
        if (iec_rd_uint128(val, l, leaf->sub_u128) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        if (iec_u128_to_u64(leaf->sub_u128, &uv64) == 0) {
          leaf->sub_u64 = uv64;
          leaf->sub_u32 = (uint32_t)uv64;
        }
        if (leaf->sub_on) sub_notify(leaf);
        return 0;
      }
      if (iec_rd_uint64(val, l, &uv64) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (leaf->bit_len == 64) {
        leaf->sub_u64 = uv64;
        leaf->sub_u32 = (uint32_t)uv64;
      } else {
        if (!iec_uint_fits(uv64, leaf->bit_len)) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        leaf->sub_u32 = (uint32_t)uv64;
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_UTC || leaf->kind == IEC_KIND_BTIME) {
      uint8_t u[8];
      if (!is_write) {
        if (encoded) {
          if (leaf->kind == IEC_KIND_BTIME) iec_buf_btime6(encoded, IEC_MMS_DATA_BTIME, leaf->sub_utc);
          else iec_buf_utc(encoded, IEC_MMS_DATA_UTC, leaf->sub_utc);
        }
        return 0;
      }
      if (take_sub_utc(data, data_n, u) != 0) { /* 写请求是 Data TLV，不是 Read 响应 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      memcpy(leaf->sub_utc, u, 8);
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_OCTET) {
      uint8_t *tmp = NULL;
      size_t ln = 0;
      if (!is_write) {
        if (encoded)
          iec_buf_tlv(encoded, IEC_MMS_DATA_OCTET, leaf->sub_oct, leaf->sub_oct ? leaf->sub_oct_len : 0);
        return 0;
      }
      if (take_sub_octets(data, data_n, NULL, 0, &ln) != 0) { /* 写请求是 Data TLV，不是 Read 响应 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      tmp = (uint8_t *)malloc(ln ? ln : 1);
      if (!tmp) return -1;
      if (ln && take_sub_octets(data, data_n, tmp, ln, &ln) != 0) {
        free(tmp);
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if ((iec_oct_cap(leaf) && ln > (size_t)iec_oct_cap(leaf)) || ln > 65535u) {
        free(tmp);
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (iec_oct_fixed(leaf) && ln != (size_t)iec_oct_cap(leaf)) {
        free(tmp);
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1; /* MAC/EntryID/Octet6 取代也必须定长 */
      }
      {
        uint8_t *s = (uint8_t *)iec_arena_alloc(leaf->owner, ln ? ln : 1);
        if (!s) {
          free(tmp);
          return -1;
        }
        if (ln) memcpy(s, tmp, ln);
        leaf->sub_oct = s;
        leaf->sub_oct_len = (uint16_t)ln;
      }
      free(tmp);
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_BITSTR) {
      uint32_t bits = 0;
      int nbit = leaf->bit_len ? leaf->bit_len : 2;
      if (!is_write) {
        if (nbit > 32 && leaf->sub_bitb) iec_buf_bitstr_bytes(encoded, IEC_MMS_DATA_BITSTR, leaf->sub_bitb, nbit);
        else if (encoded) iec_buf_bitstr(encoded, IEC_MMS_DATA_BITSTR, leaf->sub_bits, nbit);
        return 0;
      }
      {
        uint8_t raw[IEC_BITSTR_MAX / 8];
        int bl = 0;
        uint8_t tag;
        const uint8_t *val;
        size_t l;
        /* data 是一条 MMS Data TLV，直接解开位串。 */
        if (take_data_tlv(data, data_n, &tag, &val, &l) != 0 || tag != 0x84) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        if (iec_rd_bitstr_bytes(val, l, raw, sizeof(raw), &bl) != 0 || bl < 1) {
          if (iec_rd_bitstr(val, l, &bits, NULL) != 0) {
            if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
            return -1;
          }
          bl = leaf->bit_len ? (int)leaf->bit_len : 2;
          iec_bits_from_u32(raw, bits, bl > 32 ? 32 : bl);
        }
        if (iec_node_substitute_bitstr_bytes(leaf, leaf->sub_on, raw, bl, leaf->sub_q) != IEC_OK) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_VIS) {
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      if (!is_write) {
        if (encoded) iec_buf_vis(encoded, 0x8A, leaf->sub_vis ? leaf->sub_vis : "");
        return 0;
      }
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8A || rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if ((int)l > iec_vis_cap(leaf)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      {
        char *s = (char *)iec_arena_alloc(leaf->owner, l + 1);
        if (!s) return -1;
        memcpy(s, val, l);
        s[l] = 0;
        leaf->sub_vis = s;
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_UTF8) {
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      if (!is_write) {
        if (encoded) iec_buf_vis(encoded, IEC_MMS_DATA_UTF8, leaf->sub_vis ? leaf->sub_vis : "");
        return 0;
      }
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != IEC_MMS_DATA_UTF8 && tag != IEC_MMS_DATA_VIS) ||
          rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if ((int)l > iec_vis_cap(leaf)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      {
        char *s = (char *)iec_arena_alloc(leaf->owner, l + 1);
        if (!s) return -1;
        memcpy(s, val, l);
        s[l] = 0;
        leaf->sub_vis = s;
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return -1;
  }
  if (strcmp(attr, "subQ") == 0) {
    IecRd rd;
    uint8_t tag;
    const uint8_t *val;
    size_t l;
    uint32_t bits = 0;
    if (!is_write) {
      if (encoded) iec_buf_bitstr(encoded, 0x84, leaf->sub_q, 13);
      return 0;
    }
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x84 || iec_rd_bitstr(val, l, &bits, NULL) != 0 ||
        rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    leaf->sub_q = (uint16_t)bits;
    if (leaf->sub_on) sub_notify(leaf);
    return 0;
  }
  if (strcmp(attr, "subID") == 0) {
    IecRd rd;
    uint8_t tag;
    const uint8_t *val;
    size_t l;
    char *s;
    if (!is_write) {
      if (encoded) iec_buf_vis(encoded, 0x8A, leaf->sub_id ? leaf->sub_id : "");
      return 0;
    }
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8A || l > 64 || rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    s = (char *)iec_arena_alloc(leaf->owner, l + 1);
    if (!s) return -1;
    memcpy(s, val, l);
    s[l] = 0;
    leaf->sub_id = s;
    return 0;
  }
  if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
  return -1;
}

