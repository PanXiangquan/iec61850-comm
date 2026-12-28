/* model.c：逻辑设备 Beh/Mod/Loc 与字节辅助。 */
int iec_model_edition_has(const IecModel *model, int feat) {
  return iec_edition_has(model ? iec_model_edition(model) : 0, feat);
}

/* 拼 LLN0 叶子路径。domain 可空用第一个 LD。找不到返回 NULL。 */
static IecNode *ld_lln0_leaf(const IecModel *model, const char *domain, const char *do_name) {
  char path[IEC_OBJREF_MAX];
  const char *d = domain;
  int pn;
  if (!model || !do_name) return NULL;
  if (!d || !d[0]) d = iec_model_domain_name(model, 0);
  if (!d) return NULL;
  pn = snprintf(path, sizeof(path), "%s/LLN0.%s.stVal", d, do_name);
  if (pn < 0 || (size_t)pn >= sizeof(path)) return NULL;
  return iec_model_find((IecModel *)model, path);
}

/* 读 LLN0 下 INS 的 stVal。找不到或越界当 on。
   model 模型；domain MMS 域名，可空；do_name 如 Beh。 */
static int ld_ins_st(const IecModel *model, const char *domain, const char *do_name) {
  IecNode *n = ld_lln0_leaf(model, domain, do_name);
  int32_t v = IEC_BEH_ON;
  if (n && iec_node_get_int(n, &v) == IEC_OK && v >= IEC_BEH_ON && v <= IEC_BEH_OFF) return (int)v;
  return IEC_BEH_ON;
}

/* 逻辑设备 Beh。domain 可空。 */
int iec_model_ld_beh(const IecModel *model, const char *domain) {
  return ld_ins_st(model, domain, "Beh");
}

/* 逻辑设备 Mod。domain 可空。 */
int iec_model_ld_mod(const IecModel *model, const char *domain) {
  return ld_ins_st(model, domain, "Mod");
}

/* 就地/远方。找不到当远方 0。 */
int iec_model_ld_loc(const IecModel *model, const char *domain) {
  IecNode *n = ld_lln0_leaf(model, domain, "Loc");
  int b = 0;
  if (n && iec_node_get_bool(n, &b) == IEC_OK) return b ? 1 : 0;
  return 0;
}

/* 健康状态。找不到或非法当 Ok。 */
int iec_model_ld_health(const IecModel *model, const char *domain) {
  IecNode *n = ld_lln0_leaf(model, domain, "Health");
  int32_t v = IEC_HEALTH_OK;
  if (n && iec_node_get_int(n, &v) == IEC_OK && v >= IEC_HEALTH_OK && v <= IEC_HEALTH_ALARM) return (int)v;
  return IEC_HEALTH_OK;
}

/* Header 文档标识（工程文件版本），不是 SCL schema。可空串。 */
const char *iec_model_scl_version(const IecModel *model) {
  return model && model->scl_version[0] ? model->scl_version : "";
}

/* 读 Header revision。 */
const char *iec_model_scl_revision(const IecModel *model) {
  return model && model->scl_revision[0] ? model->scl_revision : "";
}

/* 读 Header release。 */
const char *iec_model_scl_release(const IecModel *model) {
  return model && model->scl_release[0] ? model->scl_release : "";
}

/* Header@id。没装或空模型返回空串。 */
const char *iec_model_header_id(const IecModel *model) {
  return model && model->scl_header_id[0] ? model->scl_header_id : "";
}

/* SCL 根上的 schema：如 2007 / B / 4。与 Header 文档版本不是一回事。可空串。 */
const char *iec_model_scl_ns_version(const IecModel *model) {
  return model && model->scl_ns_version[0] ? model->scl_ns_version : "";
}

/* 读 SCL 根元素 revision。 */
const char *iec_model_scl_ns_revision(const IecModel *model) {
  return model && model->scl_ns_revision[0] ? model->scl_ns_revision : "";
}

/* 读 SCL 根元素 release。 */
const char *iec_model_scl_ns_release(const IecModel *model) {
  return model && model->scl_ns_release[0] ? model->scl_ns_release : "";
}

/* 写入 Identify 三字符串。超长失败，不截断。
   model 模型；vendor 厂家；mdl 型号；revision 版本。空指针该项不改。 */
int iec_model_set_identify(IecModel *model, const char *vendor, const char *mdl, const char *revision) {
  if (!model) return IEC_ERR_ARG;
  if (vendor && strlen(vendor) >= sizeof(model->vendor)) return IEC_ERR_ARG;
  if (mdl && strlen(mdl) >= sizeof(model->ident_mdl)) return IEC_ERR_ARG;
  if (revision && strlen(revision) >= sizeof(model->revision)) return IEC_ERR_ARG;
  if (vendor) snprintf(model->vendor, sizeof(model->vendor), "%s", vendor);
  if (mdl) snprintf(model->ident_mdl, sizeof(model->ident_mdl), "%s", mdl);
  if (revision) snprintf(model->revision, sizeof(model->revision), "%s", revision);
  return IEC_OK;
}

/* 预先留下 n 个逻辑设备槽。已有指针在这次分配后不再搬家。
   model 模型句柄；n 槽位数。 */
int iec_ld_reserve(IecModel *model, int n) {
  IecLd *p;
  if (!model || n < 0) return IEC_ERR_ARG;
  if (n <= model->ld_cap) return IEC_OK;
  p = (IecLd *)realloc(model->lds, (size_t)n * sizeof(IecLd));
  if (!p) return IEC_ERR_NOMEM;
  model->lds = p;
  if (n > model->nld) memset(model->lds + model->nld, 0, (size_t)(n - model->nld) * sizeof(IecLd));
  model->ld_cap = n;
  return IEC_OK;
}

/* 增加一个逻辑设备。domain 是 MMS 域名。已预留时不再 realloc。
   model 模型句柄；domain MMS 域名；inst。 */
IecLd *iec_ld_add(IecModel *model, const char *domain, const char *inst) {
  IecLd *ld;
  if (!model) return NULL;
  if (model->nld >= model->ld_cap) {
    int cap = model->ld_cap > 0 ? model->ld_cap * 2 : 4;
    if (iec_ld_reserve(model, cap) != IEC_OK) return NULL;
  }
  ld = &model->lds[model->nld++];
  memset(ld, 0, sizeof(*ld));
  ld->domain = iec_arena_str(model, domain);
  ld->inst = iec_arena_str(model, inst);
  return ld;
}

/* 在逻辑设备下增加逻辑节点，并记下所属模型。
   model 模型句柄；ld 逻辑设备；name 名字。 */
IecNode *iec_ln_add(IecModel *model, IecLd *ld, const char *name) {
  IecNode *n = (IecNode *)iec_arena_alloc(model, sizeof(IecNode));
  IecNode **tail;
  if (!n) return NULL;
  n->name = iec_arena_str(model, name);
  n->kind = IEC_KIND_STRUCT;
  n->owner = model;
  tail = &ld->lns;
  while (*tail) tail = &(*tail)->next;
  *tail = n;
  return n;
}

/* 在父节点下增加子节点。fc 最长 3 个字符。
   model 模型句柄；parent 父节点；name 名字；fc 功能约束；kind 种类。 */
IecNode *iec_node_add(IecModel *model, IecNode *parent, const char *name, const char *fc, int kind) {
  IecNode *n = (IecNode *)iec_arena_alloc(model, sizeof(IecNode));
  IecNode **tail;
  if (!n || !parent) return NULL;
  n->name = iec_arena_str(model, name);
  n->kind = kind;
  n->parent = parent;
  n->owner = model;
  if (fc && fc[0]) {
    n->fc[0] = fc[0];
    n->fc[1] = fc[1];
    n->fc[2] = fc[2];
  }
  /* 缺省触发：品质走 qchg，其余叶子走 dchg。结构先空着，装 SCL 时再写。 */
  if (kind != IEC_KIND_STRUCT && kind != IEC_KIND_ARRAY) {
    if (name && strcmp(name, "q") == 0) n->trg = (uint8_t)IEC_TRG_QCHG;
    else n->trg = (uint8_t)IEC_TRG_DCHG;
  }
  if (fc && strcmp(fc, "SG") == 0) {
    n->is_setting = 1;
    /* 节点先按当前 NumOfSG 分配。SettingControl 往往在建树之后才读到，装完再扩。 */
    if (iec_sg_ensure(n) != 0) {
      sg_free_node(n);
      return NULL;
    }
  }
  tail = &parent->child;
  while (*tail) tail = &(*tail)->next;
  *tail = n;
  return n;
}

/* 把一块定值数组扩到 want 组。旧组保留，新组清零。 */
static int sg_grow(void **p, int oldn, int want, size_t esz) {
  void *q;
  if (want <= 0) return -1;
  if (*p && oldn >= want) return 0;
  q = realloc(*p, (size_t)want * esz);
  if (!q) return -1;
  if (want > oldn) memset((char *)q + (size_t)oldn * esz, 0, (size_t)(want - oldn) * esz);
  *p = q;
  return 0;
}

/* 按 NumOfSG 给设定节点分配各组缓冲。 */
int iec_sg_ensure(IecNode *node) {
  int want;
  int oldn;
  if (!node || !node->is_setting) return 0;
  want = (node->owner && node->owner->num_sg > 0) ? node->owner->num_sg : 1;
  if (want > 255) want = 255;
  oldn = node->sg_n;
  if (oldn < 0) oldn = 0;
  if (node->sg_bool && oldn >= want) return 0;
  if (sg_grow((void **)&node->sg_bool, oldn, want, sizeof(int)) != 0) return -1;
  if (sg_grow((void **)&node->sg_i32, oldn, want, sizeof(int32_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_i64, oldn, want, sizeof(int64_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_i128, oldn, want, 16) != 0) return -1;
  if (sg_grow((void **)&node->sg_u32, oldn, want, sizeof(uint32_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_u64, oldn, want, sizeof(uint64_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_u128, oldn, want, 16) != 0) return -1;
  if (sg_grow((void **)&node->sg_f, oldn, want, sizeof(float)) != 0) return -1;
  if (sg_grow((void **)&node->sg_d, oldn, want, sizeof(double)) != 0) return -1;
  if (sg_grow((void **)&node->sg_vis, oldn, want, sizeof(char *)) != 0) return -1;
  if (sg_grow((void **)&node->sg_utc, oldn, want, 8) != 0) return -1;
  if (sg_grow((void **)&node->sg_oct, oldn, want, sizeof(uint8_t *)) != 0) return -1;
  if (sg_grow((void **)&node->sg_oct_len, oldn, want, sizeof(uint16_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_bits, oldn, want, sizeof(uint32_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_bitb, oldn, want, sizeof(uint8_t *)) != 0) return -1;
  node->sg_n = want;
  return 0;
}

/* 释放一个节点上的定值组缓冲。 */
static void sg_free_node(IecNode *n) {
  free(n->sg_bool);
  free(n->sg_i32);
  free(n->sg_i64);
  free(n->sg_i128);
  free(n->sg_u32);
  free(n->sg_u64);
  free(n->sg_u128);
  free(n->sg_f);
  free(n->sg_d);
  free(n->sg_vis);
  free(n->sg_utc);
  free(n->sg_oct);
  free(n->sg_oct_len);
  free(n->sg_bits);
  free(n->sg_bitb);
  n->sg_bool = NULL;
  n->sg_i32 = NULL;
  n->sg_i64 = NULL;
  n->sg_i128 = NULL;
  n->sg_u32 = NULL;
  n->sg_u64 = NULL;
  n->sg_u128 = NULL;
  n->sg_f = NULL;
  n->sg_d = NULL;
  n->sg_vis = NULL;
  n->sg_utc = NULL;
  n->sg_oct = NULL;
  n->sg_oct_len = NULL;
  n->sg_bits = NULL;
  n->sg_bitb = NULL;
  n->sg_n = 0;
}

/* 释放一棵树上的定值组缓冲。 */
static void sg_free_tree(IecNode *n) {
  for (; n; n = n->next) {
    if (n->child) sg_free_tree(n->child);
    sg_free_node(n);
  }
}

/* 按 NumOfSG 给树上定值节点分配组缓冲。 */
static void sg_fit_tree(IecNode *n) {
  for (; n; n = n->next) {
    if (n->is_setting) iec_sg_ensure(n);
    if (n->child) sg_fit_tree(n->child);
  }
}

/* 装 SCL 后按模型 NumOfSG 扩全部定值节点。 */
void iec_sg_fit_model(IecModel *model) {
  int i;
  if (!model) return;
  if (model->num_sg < 1) model->num_sg = 1;
  if (model->num_sg > 255) model->num_sg = 255;
  for (i = 0; i < model->nld; i++) {
    IecNode *ln;
    for (ln = model->lds[i].lns; ln; ln = ln->next) sg_fit_tree(ln);
  }
}

/* 激活组或编辑组的 0 基下标，夹在已分配组数内。 */
int iec_sg_index(const IecNode *node, int edit) {
  int sg = 1;
  int g;
  int cap;
  if (node && node->owner) sg = edit ? node->owner->edit_sg : node->owner->act_sg;
  g = sg >= 1 ? sg - 1 : 0;
  cap = (node && node->sg_n > 0) ? node->sg_n : 1;
  if (node && node->owner && node->owner->num_sg > cap) cap = node->owner->num_sg;
  if (g < 0) g = 0;
  if (g >= cap) g = cap - 1;
  return g;
}

/* 按名字查找逻辑节点。
   ld 逻辑设备；name 名字。 */
IecNode *iec_ld_find_ln(IecLd *ld, const char *name) {
  IecNode *n;
  for (n = ld->lns; n; n = n->next)
    if (strcmp(n->name, name) == 0) return n;
  return NULL;
}

/* 在直接子节点里按名字查找。
   parent 父节点；name 名字。 */
IecNode *iec_node_child_named(IecNode *parent, const char *name) {
  IecNode *n;
  if (!parent || !name) return NULL;
  for (n = parent->child; n; n = n->next)
    if (n->name && strcmp(n->name, name) == 0) return n;
  return NULL;
}

/* 域名或 inst 都能匹配。
   model 模型句柄；domain MMS 域名。 */
IecLd *iec_ld_by_name(IecModel *model, const char *domain) {
  int i;
  for (i = 0; i < model->nld; i++) {
    if (strcmp(model->lds[i].domain, domain) == 0) return &model->lds[i];
    if (strcmp(model->lds[i].inst, domain) == 0) return &model->lds[i];
  }
  return NULL;
}

/* 8-1 数组下标：cVal(0) 或数组下名为 "0" 的子节点。
   parent 父节点；tok 一段名字。 */
static IecNode *child_tok(IecNode *parent, const char *tok) {
  char name[IEC_MMS_ITEM_MAX];
  const char *p;
  int idx;
  IecNode *n;
  if (!parent || !tok || !tok[0]) return NULL;
  p = strchr(tok, '(');
  if (p && p > tok && p[1]) {
    size_t nl = (size_t)(p - tok);
    if (nl >= sizeof(name)) return NULL;
    memcpy(name, tok, nl);
    name[nl] = 0;
    idx = atoi(p + 1);
    n = iec_node_child_named(parent, name);
    if (!n) return NULL;
    if (n->kind == IEC_KIND_ARRAY) {
      char ix[16];
      snprintf(ix, sizeof(ix), "%d", idx);
      return iec_node_child_named(n, ix);
    }
    return n;
  }
  if (parent->kind == IEC_KIND_ARRAY && tok[0] >= '0' && tok[0] <= '9')
    return iec_node_child_named(parent, tok);
  return iec_node_child_named(parent, tok);
}

/* 沿着 a.b.c 或 a.b(0) 往下走。
   n 起点；path SCL 点路径。 */
static IecNode *walk_dot(IecNode *n, const char *path) {
  char buf[IEC_OBJREF_MAX];
  char *save = NULL;
  char *tok;
  size_t len = strlen(path);
  if (len >= sizeof(buf)) return NULL;
  memcpy(buf, path, len + 1);
  for (tok = iec_split(buf, ".", &save); tok && n; tok = iec_split(NULL, ".", &save))
    n = child_tok(n, tok);
  return n;
}

/* 解析 domain/LN.DO.DA。
   model 模型句柄；ref 对象引用 domain/LN.DO。 */
IecNode *iec_model_find(IecModel *model, const char *ref) {
  char buf[IEC_OBJREF_MAX];
  char *slash;
  char *dot;
  IecLd *ld;
  IecNode *ln;
  size_t n;
  IecNode *found = NULL;
  iec_model_lock(model);
  if (!model || !ref) {
    iec_model_unlock(model);
    return NULL;
  }
  n = strlen(ref);
  if (n >= sizeof(buf)) {
    iec_model_unlock(model);
    return NULL;
  }
  memcpy(buf, ref, n + 1);
  slash = strchr(buf, '/');
  if (!slash) {
    iec_model_unlock(model);
    return NULL;
  }
  *slash = 0;
  dot = strchr(slash + 1, '.');
  ld = iec_ld_by_name(model, buf);
  if (!ld) {
    iec_model_unlock(model);
    return NULL;
  }
  if (!dot) {
    found = iec_ld_find_ln(ld, slash + 1);
    iec_model_unlock(model);
    return found;
  }
  *dot = 0;
  ln = iec_ld_find_ln(ld, slash + 1);
  if (!ln) {
    iec_model_unlock(model);
    return NULL;
  }
  found = walk_dot(ln, dot + 1);
  iec_model_unlock(model);
  return found;
}

/* 解析 LN$FC$DO$DA。FC 不是节点，只用来过滤。
   model 模型句柄；domain MMS 域名；item MMS 对象名；out 输出；fc 功能约束；fc_cap。 */
int iec_model_lookup_mms(IecModel *model, const char *domain, const char *item, IecNode **out, char *fc, size_t fc_cap) {
  iec_model_lock(model);

  char buf[IEC_MMS_ITEM_MAX];
  char *save = NULL;
  char *tok;
  IecLd *ld;
  IecNode *n;
  int part = 0;
  if (fc && fc_cap) fc[0] = 0;
  if (out) *out = NULL;
  if (!model || !domain || !item || !out) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  ld = iec_ld_by_name(model, domain);
  if (!ld) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (strlen(item) >= sizeof(buf)) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  memcpy(buf, item, strlen(item) + 1);
  n = NULL;
  for (tok = iec_split(buf, "$", &save); tok; tok = iec_split(NULL, "$", &save), part++) {
    if (part == 0) { /* 第一段是 LN 名 */
      n = iec_ld_find_ln(ld, tok);
      if (!n) { iec_model_unlock(model); return IEC_ERR_NOT_FOUND; }
    } else if (part == 1) { /* 第二段是 FC，树上没有对应节点 */
      if (fc && fc_cap) {
        if (iec_copy_str_fit(fc, fc_cap, tok) != 0) { iec_model_unlock(model); return IEC_ERR_ARG; }
      }
    } else { /* 之后是 DO/DA，认 cVal(0) 这种 8-1 数组下标 */
      n = child_tok(n, tok);
      if (!n) { iec_model_unlock(model); return IEC_ERR_NOT_FOUND; }
    }
  }
  *out = n;
  {
    iec_model_unlock(model);
    return n ? IEC_OK : IEC_ERR_NOT_FOUND;
  }

}

/* 拆开 LN$FC$名字$属性。
   item MMS 对象名；fc 功能约束；ln 逻辑节点名；ln_cap；name 名字；name_cap；attr 属性名。 */
int iec_mms_attr(const char *item, const char *fc, char *ln, size_t ln_cap, char *name, size_t name_cap,
                 const char **attr) {
  char key[8];
  const char *mark;
  const char *last;
  size_t n;
  if (!item || !fc || !ln || !name || !attr) return -1;
  snprintf(key, sizeof(key), "$%s$", fc); /* 例如 $CO$、 $ST$ */
  mark = strstr(item, key);
  if (!mark || mark == item) return -1;
  n = (size_t)(mark - item);
  if (n == 0 || n >= ln_cap) return -1;
  memcpy(ln, item, n); /* FC 前面是 LN */
  ln[n] = 0;
  mark += strlen(key);
  last = strchr(mark, '$'); /* FC 后面第一段是 DO 名，再往后是属性 */
  if (!last || last == mark) return -1;
  n = (size_t)(last - mark);
  if (n >= name_cap) return -1;
  memcpy(name, mark, n);
  name[n] = 0;
  *attr = last + 1;
  return **attr ? 0 : -1;
}

/* SCL bType → IEC_KIND_*。装置/主站同一套类型。
   btype SCL 基本类型名。 */
int iec_kind_from_btype(const char *btype) {
  if (!btype || !btype[0]) return -1;
  if (strcmp(btype, "BOOLEAN") == 0) return IEC_KIND_BOOL;
  if (strcmp(btype, "FLOAT32") == 0 || strcmp(btype, "FLOAT64") == 0) return IEC_KIND_FLOAT;
  if (strcmp(btype, "Quality") == 0 || strcmp(btype, "Dbpos") == 0 || strcmp(btype, "Check") == 0 ||
      strcmp(btype, "Tcmd") == 0 || strcmp(btype, "BitString") == 0 || strcmp(btype, "OptFlds") == 0 ||
      strcmp(btype, "TrgOps") == 0 || strcmp(btype, "SvOptFlds") == 0 || strcmp(btype, "LogOptFlds") == 0)
    return IEC_KIND_BITSTR;
  if (strcmp(btype, "Timestamp") == 0) return IEC_KIND_UTC;
  if (strcmp(btype, "EntryTime") == 0) return IEC_KIND_BTIME;
  if (strncmp(btype, "VisString", 9) == 0 || strcmp(btype, "Currency") == 0 || strcmp(btype, "ObjRef") == 0)
    return IEC_KIND_VIS;
  if (strncmp(btype, "Unicode", 7) == 0) return IEC_KIND_UTF8;
  if (strncmp(btype, "Octet", 5) == 0 || strcmp(btype, "MAC") == 0 || strcmp(btype, "EntryID") == 0)
    return IEC_KIND_OCTET;
  if (strcmp(btype, "Struct") == 0 || strcmp(btype, "PhyComAddr") == 0) return IEC_KIND_STRUCT;
  if (strcmp(btype, "Enum") == 0) return IEC_KIND_ENUM;
  if (strcmp(btype, "INT8U") == 0 || strcmp(btype, "INT16U") == 0 || strcmp(btype, "INT24U") == 0 ||
      strcmp(btype, "INT32U") == 0 || strcmp(btype, "INT64U") == 0 || strcmp(btype, "INT128U") == 0)
    return IEC_KIND_UINT;
  if (strcmp(btype, "INT8") == 0 || strcmp(btype, "INT16") == 0 || strcmp(btype, "INT24") == 0 ||
      strcmp(btype, "INT32") == 0 || strcmp(btype, "INT64") == 0 || strcmp(btype, "INT128") == 0)
    return IEC_KIND_INT;
  return -1; /* 未知 bType 不能当成可见字符串 */
}

/* 由 SCL bType 得到位宽；不是位串或整数时返回 0。 */
int iec_kind_bit_len(const char *btype) {
  if (!btype) return 0;
  if (strcmp(btype, "Quality") == 0) return 13;
  if (strcmp(btype, "Dbpos") == 0 || strcmp(btype, "Check") == 0 || strcmp(btype, "Tcmd") == 0) return 2;
  if (strcmp(btype, "TrgOps") == 0) return 6;
  if (strcmp(btype, "OptFlds") == 0) return 10;
  if (strcmp(btype, "SvOptFlds") == 0 || strcmp(btype, "LogOptFlds") == 0) return 8; /* 与控制块 MMS 位串同宽 */
  return 0;
}

/* SCL 整数/无符号宽度。8-1 TypeDescription 用这个位数。 */
int iec_kind_int_bits(const char *btype) {
  if (!btype) return 0;
  if (strcmp(btype, "Enum") == 0) return 8;
  if (strncmp(btype, "INT", 3) != 0) return 0;
  if (strstr(btype, "128")) return 128;
  if (strstr(btype, "64")) return 64;
  if (strstr(btype, "32")) return 32;
  if (strstr(btype, "24")) return 24;
  if (strstr(btype, "16")) return 16;
  if (strstr(btype, "8")) return 8;
  return 32;
}

/* 有符号整数是否落在给定位宽内。 */
int iec_int_fits(int64_t v, int bits) {
  int64_t maxv, minv;
  if (bits == 128 || bits == 64) return 1;
  if (bits <= 0) return v >= (int64_t)INT32_MIN && v <= (int64_t)INT32_MAX;
  if (bits >= 32) return v >= (int64_t)INT32_MIN && v <= (int64_t)INT32_MAX;
  maxv = ((int64_t)1 << (bits - 1)) - 1;
  minv = -((int64_t)1 << (bits - 1));
  return v >= minv && v <= maxv;
}

/* 无符号整数是否落在给定位宽内。 */
int iec_uint_fits(uint64_t v, int bits) {
  if (bits == 128 || bits == 64) return 1;
  if (bits <= 0 || bits >= 32) return v <= 0xffffffffu;
  return v < ((uint64_t)1 << bits);
}

/* SCL 可见字符串最大长度。Currency 为 3，ObjRef 为 129。 */
int iec_kind_vis_max(const char *btype) {
  int n;
  if (!btype) return 255;
  if (strcmp(btype, "Currency") == 0) return 3;
  if (strcmp(btype, "ObjRef") == 0) return 129;
  if (strncmp(btype, "VisString", 9) == 0) {
    char *end = NULL;
    n = (int)strtol(btype + 9, &end, 10);
    if (!end || *end || n < 1 || n > 255) return 0;
    return n;
  }
  if (strncmp(btype, "Unicode", 7) == 0) {
    char *end = NULL;
    n = (int)strtol(btype + 7, &end, 10);
    if (!end || *end || n < 1 || n > 255) return 0;
    return n;
  }
  return 255;
}

/* 节点可见字符串容量。 */
int iec_vis_cap(const IecNode *node) {
  if (!node) return 0;
  if (node->vis_max) return (int)node->vis_max;
  return 255;
}

/* 读可见字符串/Unicode 最大字节数。 */
int iec_node_vis_max(const IecNode *node) {
  if (!node || (node->kind != IEC_KIND_VIS && node->kind != IEC_KIND_UTF8)) return 0;
  return iec_vis_cap(node);
}

/* SCL OctetN 上限。未给出时沿用当前缓冲长度。 */
int iec_oct_cap(const IecNode *node) {
  if (!node || node->kind != IEC_KIND_OCTET) return 0;
  if (node->oct_max) return (int)node->oct_max;
  return node->oct_len ? (int)node->oct_len : 255;
}

/* 读八位组最大字节数（Octet64 为 64）。 */
int iec_node_octet_max(const IecNode *node) {
  if (!node || node->kind != IEC_KIND_OCTET) return 0;
  return iec_oct_cap(node);
}

/* MAC、EntryID、Octet6 必须按 SCL 长度写。 */
int iec_oct_fixed(const IecNode *node) {
  return node && node->kind == IEC_KIND_OCTET && node->oct_fixed ? 1 : 0;
}

/* SCL bType Octet64 → 64。不是八位组时返回 0。 */
int iec_kind_octet_len(const char *btype) {
  char *end = NULL;
  long n;
  if (!btype) return 0;
  if (strcmp(btype, "MAC") == 0) return 6;
  if (strcmp(btype, "EntryID") == 0) return 8;
  if (strncmp(btype, "Octet", 5) != 0) return 0;
  n = strtol(btype + 5, &end, 10);
  if (!end || *end || n < 1 || n > 255) return 0;
  return (int)n;
}

