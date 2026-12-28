/* model.c：域名、逻辑节点与整型读写。 */
/* 取出 MMS 布尔。
   p 当前缓冲；n 长度或个数；v 写入值。 */
int iec_mms_bool(const uint8_t *p, size_t n, int *v) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (!v || iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x83 || l != 1) return -1; /* BOOLEAN 内容必须 1 字节 */
  if (rd.off != rd.n) return -1; /* Data 后面不能剩半截 */
  *v = val[0] ? 1 : 0;
  return 0;
}

/* 逻辑设备个数。 */
int iec_model_domain_count(const IecModel *model) {
  if (!model || !(model->svc & IEC_SVC_GETDIR)) return 0; /* SCL Services 没开 GetDirectory */
  return model->nld;
}
/* 第 index 个域名。
   model 模型句柄；index 下标，从 0 起。 */
const char *iec_model_domain_name(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nld) return NULL;
  if (!(model->svc & IEC_SVC_GETDIR)) return NULL; /* SCL Services 没开 GetDirectory */
  return model->lds[index].domain;
}

/* 按域名或 inst 取 LD。domain 可空用第一个。 */
const IecLd *iec_ld_of_domain(const IecModel *model, const char *domain) {
  int i;
  if (!model) return NULL;
  if (!domain || !domain[0]) return model->nld > 0 ? &model->lds[0] : NULL;
  for (i = 0; i < model->nld; i++) {
    if (strcmp(model->lds[i].domain, domain) == 0) return &model->lds[i];
    if (strcmp(model->lds[i].inst, domain) == 0) return &model->lds[i];
  }
  return NULL;
}

/* 该逻辑设备是否应露出 SGCB。空模型仍按 num_sg；装了 SCL 后只在 SettingControl 所在 LD。 */
int iec_ld_has_sgcb(const IecModel *model, const IecLd *ld) {
  if (!model || !ld || model->num_sg < 1) return 0;
  if (!iec_ld_find_ln((IecLd *)ld, "LLN0")) return 0;
  if (!model->ied[0]) return 1; /* 空模型没有 SCL，仍露出缺省 SGCB */
  if (!model->sg_seen || model->sg_ld_i < 0 || model->sg_ld_i >= model->nld) return 0;
  return &model->lds[model->sg_ld_i] == ld; /* 用下标，避免后来加 LD 时 realloc 把指针挪走 */
}

/* 逻辑节点个数。domain 可空。找不到 0。 */
int iec_model_ln_count(const IecModel *model, const char *domain) {
  const IecLd *ld;
  const IecNode *n;
  int c = 0;
  if (!model || !(model->svc & IEC_SVC_GETDIR)) return 0; /* SCL Services 没开 GetDirectory */
  ld = iec_ld_of_domain(model, domain);
  if (!ld) return 0;
  for (n = ld->lns; n; n = n->next) c++;
  return c;
}

/* 第 index 个逻辑节点。domain 可空。越界 NULL。 */
IecNode *iec_model_ln_at(IecModel *model, const char *domain, int index) {
  const IecLd *ld;
  IecNode *n;
  if (!model || index < 0) return NULL;
  if (!(model->svc & IEC_SVC_GETDIR)) return NULL; /* SCL Services 没开 GetDirectory */
  ld = iec_ld_of_domain(model, domain);
  if (!ld) return NULL;
  for (n = ld->lns; n; n = n->next) {
    if (index == 0) return n;
    index--;
  }
  return NULL;
}

/* 节点名。 */
const char *iec_node_name(const IecNode *node) {
  return node ? node->name : NULL;
}

/* DAI、SDI 或模板 DA/BDA 的 sAddr。没写过返回空串。 */
const char *iec_node_saddr(const IecNode *node) {
  return node && node->saddr ? node->saddr : "";
}

/* 节点或其祖先数据对象是否标了 SCL transient。 */
int iec_node_transient(const IecNode *node) {
  for (; node; node = node->parent) {
    if (node->transient) return 1;
  }
  return 0;
}

/* 把脉冲叶子的过程值清回缺省，不通知报告。 */
static void pulse_zero(IecNode *n) {
  if (!n) return;
  n->b = 0;
  n->i32 = 0;
  n->i64 = 0;
  memset(n->i128, 0, sizeof(n->i128));
  n->u32 = 0;
  n->u64 = 0;
  memset(n->u128, 0, sizeof(n->u128));
  n->f = 0;
  n->d = 0;
  n->bits = 0;
  if (n->bitb && n->bit_len) memset(n->bitb, 0, (size_t)((n->bit_len + 7) / 8));
}

/* 清 transient 对象里除品质、时标、选择状态以外的 ST 叶子。 */
static void pulse_reset(IecNode *n, const char *fc) {
  IecNode *c;
  const char *use;
  if (!n) return;
  use = n->fc[0] ? n->fc : fc;
  if (n->kind == IEC_KIND_STRUCT || n->kind == IEC_KIND_ARRAY) {
    for (c = n->child; c; c = c->next) pulse_reset(c, use);
    return;
  }
  if (!use || strcmp(use, "ST") != 0 || !n->name) return;
  if (strcmp(n->name, "q") == 0 || strcmp(n->name, "t") == 0 || strcmp(n->name, "stSeld") == 0) return;
  pulse_zero(n);
}

/* GetDataValues 读完后，transient 数据对象的脉冲状态回到缺省。 */
void iec_node_consume_transient(IecNode *node) {
  IecNode *d;
  for (d = node; d; d = d->parent) {
    if (d->transient) {
      pulse_reset(d, d->fc);
      return;
    }
  }
}

/* 换行分隔的名单有几行。空串为 0。 */
int iec_lines_count(const char *s) {
  int n = 0;
  if (!s || !s[0]) return 0;
  n = 1;
  for (; *s; s++)
    if (*s == '\n' && s[1]) n++;
  return n;
}

/* 取第 i 行，从 0 起。越界或缓冲不够失败。 */
int iec_lines_at(const char *s, int i, char *buf, size_t cap) {
  int n = 0;
  const char *p, *e;
  size_t len;
  if (!buf || cap < 1 || i < 0) return IEC_ERR_ARG;
  if (!s) s = "";
  p = s;
  while (*p) {
    e = strchr(p, '\n');
    if (!e) e = p + strlen(p);
    if (n == i) {
      len = (size_t)(e - p);
      if (len + 1 > cap) return IEC_ERR_ARG;
      memcpy(buf, p, len);
      buf[len] = 0;
      return IEC_OK;
    }
    n++;
    p = *e ? e + 1 : e;
  }
  return IEC_ERR_ARG;
}
/* 节点种类。 */
int iec_node_kind(const IecNode *node) {
  return node ? node->kind : 0;
}

/* 读叶子宽度：整数 SCL 位数，FLOAT64 为 64，位串为位数。 */
int iec_node_bit_len(const IecNode *node) {
  return node ? (int)node->bit_len : 0;
}
/* 功能约束。 */
const char *iec_node_fc(const IecNode *node) {
  return node ? node->fc : "";
}
/* 第一个子节点。 */
IecNode *iec_node_child(IecNode *node) {
  return node ? node->child : NULL;
}

/* 直接子节点个数。 */
int iec_node_child_count(const IecNode *node) {
  const IecNode *c;
  int n = 0;
  if (!node) return 0;
  for (c = node->child; c; c = c->next) n++;
  return n;
}

/* 第 index 个子节点，从 0 起。 */
IecNode *iec_node_child_at(IecNode *node, int index) {
  IecNode *c;
  if (!node || index < 0) return NULL;
  for (c = node->child; c; c = c->next) {
    if (index == 0) return c;
    index--;
  }
  return NULL;
}
/* 下一个兄弟节点。 */
IecNode *iec_node_next(IecNode *node) {
  return node ? node->next : NULL;
}
/* 父节点。 */
IecNode *iec_node_parent(IecNode *node) {
  return node ? node->parent : NULL;
}
/* 读布尔时先看取代，再看当前定值组。
   node 数据节点。 */
static int sg_idx(const IecNode *node) {
  return iec_sg_index(node, 0);
}

/* 写定值前保证各组缓冲已经按 NumOfSG 分好。 */
static int sg_write_ready(IecNode *node) {
  if (!node || !node->is_setting) return IEC_OK;
  return iec_sg_ensure(node) == 0 ? IEC_OK : IEC_ERR_NOMEM;
}

/* 给定位数需要的字节数。 */
int iec_bit_nbytes(int bit_len) {
  if (bit_len < 1) return 0;
  return (bit_len + 7) / 8;
}

/* 把低 32 位展开成位串字节。 */
void iec_bits_from_u32(uint8_t *dst, uint32_t bits, int bit_len) {
  int i, nb = iec_bit_nbytes(bit_len);
  if (!dst || nb < 1) return;
  memset(dst, 0, (size_t)nb);
  if (bit_len > 32) bit_len = 32;
  for (i = 0; i < bit_len; i++) {
    if (bits & (1u << i)) dst[i / 8] |= (uint8_t)(0x80 >> (i % 8));
  }
}

/* 位串字节收成低 32 位。 */
uint32_t iec_bits_to_u32(const uint8_t *src, int bit_len) {
  uint32_t bits = 0;
  int i;
  if (!src) return 0;
  if (bit_len > 32) bit_len = 32;
  for (i = 0; i < bit_len; i++) {
    if (src[i / 8] & (uint8_t)(0x80 >> (i % 8))) bits |= (1u << i);
  }
  return bits;
}

/* 给位串叶子分配一块刚好够用的 arena 缓冲。旧块留在 arena 里随模型释放。 */
static uint8_t *bitb_dup(IecNode *node, const uint8_t *bytes, int bit_len) {
  int nb = iec_bit_nbytes(bit_len);
  uint8_t *p;
  if (!node || !node->owner || nb < 1) return NULL;
  p = (uint8_t *)iec_arena_alloc(node->owner, (size_t)nb);
  if (!p) return NULL;
  memset(p, 0, (size_t)nb);
  if (bytes) memcpy(p, bytes, (size_t)nb);
  return p;
}

/* 把完整位串写进过程值，并同步低 32 位。 */
int iec_node_put_bits(IecNode *node, const uint8_t *bytes, int bit_len) {
  iec_model_lock(node ? node->owner : NULL);

  uint8_t *p;
  if (!node || node->kind != IEC_KIND_BITSTR) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (bit_len < 1 || bit_len > IEC_BITSTR_MAX) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len && bit_len != (int)node->bit_len) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  p = bitb_dup(node, bytes, bit_len);
  if (!p) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  node->bitb = p;
  node->bit_len = (uint16_t)bit_len;
  node->bits = iec_bits_to_u32(p, bit_len);
  if (node->is_setting && node->sg_bits) {
    int g = iec_sg_index(node, 0);
    node->sg_bits[g] = node->bits;
    if (node->sg_bitb) node->sg_bitb[g] = p;
  }
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 当前生效的位串字节。 */
const uint8_t *iec_node_bit_src(const IecNode *node, int *bit_len) {
  int g;
  if (bit_len) *bit_len = node ? (int)node->bit_len : 0;
  if (!node) return NULL;
  if (node->sub_on) return node->sub_bitb;
  if (node->is_setting) {
    g = iec_sg_index(node, 0);
    if (node->sg_bitb && g >= 0 && g < node->sg_n && node->sg_bitb[g]) return node->sg_bitb[g];
  }
  return node->bitb;
}

/* 读布尔时先看取代，再看当前定值组。 */
int iec_effective_bool(const IecNode *node) {
  if (node->sub_on) return node->sub_bool;
  if (node->is_setting && node->sg_bool) return node->sg_bool[sg_idx(node)];
  if (node->is_setting) return node->b;
  return node->b;
}

/* 取节点当前有效的有符号整数。 */
static int32_t effective_i32(const IecNode *node) {
  if (node->sub_on) return node->sub_i32;
  if (node->is_setting && node->sg_i32) return node->sg_i32[sg_idx(node)];
  return node->i32;
}

/* 取节点当前有效的浮点。 */
static float effective_f(const IecNode *node) {
  if (node->sub_on) return node->sub_f;
  if (node->is_setting && node->sg_f) return node->sg_f[sg_idx(node)];
  return node->f;
}

/* 取节点当前有效的可见字符串。 */
static const char *effective_vis(const IecNode *node) {
  if (node->sub_on) return node->sub_vis ? node->sub_vis : "";
  if (node->is_setting && node->sg_vis) {
    const char *s = node->sg_vis[sg_idx(node)];
    return s ? s : "";
  }
  return node->vis ? node->vis : "";
}

/* 给同级的 t 打上当前时间。
   node 数据节点。 */
void iec_stamp(IecNode *node) {
  IecNode *t;
  if (!node->parent) return;
  for (t = node->parent->child; t; t = t->next) {
    if (strcmp(t->name, "t") == 0 && t->kind == IEC_KIND_UTC) {
      if (t == node) return; /* 直接写 t 时不要用当前时间盖掉 */
      iec_time_now(t->utc);
      return;
    }
  }
}

/* 设置数据变化回调。
   model 模型句柄；fn 回调，NULL 取消；user 传给回调的指针。 */
void iec_model_set_data_hook(IecModel *model, IecDataFn fn, void *user) {
  if (!model) return;
  model->data_fn = fn;
  model->data_user = user;
}

/* 节点自己和写过触发选项的祖先。结构 DA 的 dchg 作用到下面的叶子。
   node 数据节点。 */
uint8_t iec_node_da_trg(const IecNode *node) {
  uint8_t t = 0;
  const IecNode *p;
  if (!node) return 0;
  for (p = node; p; p = p->parent) t |= p->trg;
  return t;
}

/* 通知报告、GOOSE 和用户回调。报告和日志只带 DA 允许的原因。
   model 模型句柄；node 数据节点；reason 触发原因。 */
void iec_node_note_change(IecModel *model, IecNode *node, int reason) {
  uint8_t da;
  int rpt;
  if (!model || !node) return;
  da = iec_node_da_trg(node);
  /* 写过值且 DA 开了 dupd 时，原因里补上数据更新。 */
  if ((da & IEC_TRG_DUPD) && (reason & (IEC_TRG_DCHG | IEC_TRG_QCHG | IEC_TRG_DUPD)))
    reason |= IEC_TRG_DUPD;
  rpt = reason & (int)da;
  if (rpt) {
    iec_report_on_change(model, node, rpt);
    iec_lcb_on_change(model, node, rpt);
  }
  iec_goose_on_change(model, node);
  if (model->data_fn) model->data_fn(model->data_user, node, reason);
}

/* 写布尔。定值写进当前激活组。值变了才触发报告。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_set_bool(IecNode *node, int value) {
  iec_model_lock(node ? node->owner : NULL);

  int next;
  int reason;
  if (!node || node->kind != IEC_KIND_BOOL) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  next = value ? 1 : 0;
  if (node->is_setting && node->sg_bool) node->sg_bool[sg_idx(node)] = next;
  reason = (node->b != next) ? IEC_TRG_DCHG : 0;
  node->b = next;
  iec_stamp(node);
  if (!reason && (iec_node_da_trg(node) & IEC_TRG_DUPD)) reason = IEC_TRG_DUPD;
  if (reason) iec_node_note_change(node->owner, node, reason);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读布尔，含取代和定值组。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_get_bool(const IecNode *node, int *value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || !value || node->kind != IEC_KIND_BOOL) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  *value = iec_effective_bool(node);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 写整数并通知变化。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_set_int(IecNode *node, int32_t value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (!iec_int_fits(value, node->bit_len)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  node->i32 = value;
  if (node->bit_len == 64) node->i64 = value;
  if (node->bit_len == 128) iec_i128_from_i64(node->i128, value);
  if (node->is_setting && node->sg_i32) node->sg_i32[sg_idx(node)] = value;
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读整数。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_get_int(const IecNode *node, int32_t *value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || !value || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len == 64) {
    int64_t v = node->sub_on ? node->sub_i64 : node->i64;
    if (v < (int64_t)INT32_MIN || v > (int64_t)INT32_MAX) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
    *value = (int32_t)v;
    { iec_model_unlock(node ? node->owner : NULL); return IEC_OK; }
  }
  if (node->bit_len == 128) {
    int64_t v = 0;
    const uint8_t *src = node->sub_on ? node->sub_i128 : node->i128;
    if (iec_i128_to_i64(src, &v) != 0 || v < (int64_t)INT32_MIN || v > (int64_t)INT32_MAX) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
    *value = (int32_t)v;
    { iec_model_unlock(node ? node->owner : NULL); return IEC_OK; }
  }
  *value = effective_i32(node);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* INT64。非 64 位叶子时，值必须落在 int32 范围内。 */
int iec_node_set_int64(IecNode *node, int64_t value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  if (node->bit_len == 64) {
    node->i64 = value;
    node->i32 = (int32_t)value;
    if (node->is_setting && node->sg_i64) node->sg_i64[sg_idx(node)] = value;
  } else if (node->bit_len == 128) {
    iec_i128_from_i64(node->i128, value);
    node->i64 = value;
    node->i32 = (int32_t)value;
  } else {
    if (!iec_int_fits(value, node->bit_len)) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
    node->i32 = (int32_t)value;
    if (node->is_setting && node->sg_i32) node->sg_i32[sg_idx(node)] = node->i32;
  }
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读 64 位有符号整数叶子。 */
int iec_node_get_int64(const IecNode *node, int64_t *value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || !value || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len == 64) {
    if (node->sub_on) *value = node->sub_i64;
    else if (node->is_setting && node->sg_i64) *value = node->sg_i64[sg_idx(node)];
    else if (node->is_setting) *value = node->i64;
    else *value = node->i64;
  } else if (node->bit_len == 128) {
    const uint8_t *src = node->sub_on ? node->sub_i128 : node->i128;
    if (iec_i128_to_i64(src, value) != 0) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
  } else {
    *value = effective_i32(node);
  }
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 写 INT128 叶子；be 为 16 字节大端补码。 */
int iec_node_set_int128(IecNode *node, const uint8_t be[16]) {
  iec_model_lock(node ? node->owner : NULL);

  int64_t v64 = 0;
  if (!node || !be || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len != 128) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  memcpy(node->i128, be, 16);
  if (iec_i128_to_i64(be, &v64) == 0) {
    node->i64 = v64;
    node->i32 = (int32_t)v64;
  }
  if (node->is_setting && node->sg_i128) memcpy(node->sg_i128[sg_idx(node)], be, 16);
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

