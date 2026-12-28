/* 手写的 SCL 读取。去掉命名空间前缀，按 DataTypeTemplates 实例化。
   7-4、7-410、7-420 的逻辑节点都从文件来，这里不按行业分叉。 */
#include "comm/model.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct XmlAttr {
  char *k;               /* 属性名 */
  char *v;               /* 属性值 */
  struct XmlAttr *next;  /* 下一属性 */
} XmlAttr;

typedef struct XmlEl {
  char *name;            /* 元素本地名 */
  XmlAttr *attr;         /* 属性链表 */
  char *text;            /* 直接文本，可空 */
  struct XmlEl *child;   /* 第一个子元素 */
  struct XmlEl *next;    /* 下一兄弟 */
} XmlEl;

static int bind_clients(IecModel *m, XmlEl *en, char **dst);
static int bind_ied_names(IecModel *m, XmlEl *cb, char **dst);
static IecNode *node_ix(IecNode *n, const char *ixs);
static int apply_vals(IecModel *m, IecNode *da, XmlEl *el);
static int bind_vi(XmlEl *el, IecNode *n);
static int name_over(const char *s, size_t cap);
static int name_acsi_ok(const char *s);
static int name_ied_ok(const char *s);
static int scl_ipv4(const char *text, char *dst, size_t cap);
static int scl_ipv6(const char *text, char *dst, size_t cap);
static int scl_ipv6_subnet(const char *text, char *dst, size_t cap);
static int name_do_ok(const char *s);
static int name_attr_ok(const char *s);
static int name_sdo_ok(const char *s);
static int name_ldinst_ok(const char *s);
static int name_ldname_ok(const char *s);
static int name_ap_ok(const char *s);
static int name_prefix_ok(const char *s);
static int name_lnclass_ok(const char *s);
static int name_lninst_ok(const char *s);
static int name_fulldo_ok(const char *s);
static int name_fullattr_ok(const char *s);
static int name_associd_ok(const char *s);
static int name_arr_ix(const char *s);
static int ix_attr_ok(const char *ixs);
static int ix_same(const char *a, const char *b);
static IecNode *walk_full_name(IecNode *n, const char *path);
static int fc_scl(const char *fc);
static int cdc_ok(const char *cdc);
static int fill_phycom(IecModel *m, IecNode *parent, const char *fc);
static int templates_schema_ok(IecModel *m, XmlEl *templates);
static int msg_id_ok(const char *s);
static int t_id_ok(const char *s);
static int ied_struct_ok(IecModel *m, XmlEl *ied);
static int xml_schema_kids(XmlEl *el, int ln0);
static int xml_schema_attrs(XmlEl *el);
static int xml_name_in(const char *nm, const char *const *ok);
static int xml_ns_attr(const char *k);
static int scl_root_once(XmlEl *root, const char *name);
static int xml_at_most(XmlEl *el, const char *name, int maxn);
static int private_ok(XmlEl *e);

/* 复制一段 XML 文本，调用方负责释放。
   s 可见字符串；n 长度或个数。 */
static char *xdup(const char *s, size_t n) {
  char *d = (char *)malloc(n + 1);
  if (!d) return NULL;
  if (n) memcpy(d, s, n);
  d[n] = 0;
  return d;
}

/* 功能约束写入节点。超过 3 个字符失败，不截断。 */
static int copy_fc(char dst[4], const char *fc) {
  const char *s = fc ? fc : "";
  if (strlen(s) > 3) return IEC_ERR_PARSE;
  memcpy(dst, s, strlen(s) + 1);
  return IEC_OK;
}

/* SCL 属性写入定长缓冲。超长失败，不截断。
   dst 目标；cap 容量；src 属性值，空写成空串。 */
static int scl_copy(char *dst, size_t cap, const char *src) {
  return iec_copy_str_fit(dst, cap, src ? src : "");
}

/* 递归释放 XML 树。
   e XML 元素。 */
static void xml_free(XmlEl *e) {
  while (e) {
    XmlEl *n = e->next;
    XmlAttr *a = e->attr;
    xml_free(e->child);
    while (a) {
      XmlAttr *an = a->next;
      free(a->k);
      free(a->v);
      free(a);
      a = an;
    }
    free(e->name);
    free(e->text);
    free(e);
    e = n;
  }
}

/* 跳过空白。
   p 当前缓冲。 */
static const char *skip_ws(const char *p) {
  while (*p && isspace((unsigned char)*p)) p++;
  return p;
}

/* 还原 lt、gt、amp、quot、apos。
   s 可见字符串；n 长度或个数；out 输出。 */
static int unescape(const char *s, size_t n, char **out) {
  char *d = (char *)malloc(n + 1);
  size_t i = 0, j = 0;
  if (!d) return -1;
  while (i < n) {
    if (s[i] == '&') {
      if (strncmp(s + i, "&lt;", 4) == 0) {
  d[j++] = '<'; i += 4; continue; }
      if (strncmp(s + i, "&gt;", 4) == 0) {
  d[j++] = '>'; i += 4; continue; }
      if (strncmp(s + i, "&amp;", 5) == 0) {
  d[j++] = '&'; i += 5; continue; }
      if (strncmp(s + i, "&quot;", 6) == 0) {
  d[j++] = '"'; i += 6; continue; }
      if (strncmp(s + i, "&apos;", 6) == 0) {
  d[j++] = '\''; i += 6; continue; }
    }
    d[j++] = s[i++];
  }
  d[j] = 0;
  *out = d;
  return 0;
}

/* 去掉命名空间前缀，只留本地名。
   tag 元素名。 */
static const char *local_name(const char *tag) {
  const char *c = strchr(tag, ':');
  return c ? c + 1 : tag;
}

static const char *parse_el(const char *p, XmlEl **out);

/* 递归解析一个元素。属性按名字查找，顺序不重要。
   p 当前缓冲；out 输出。 */
static const char *parse_el(const char *p, XmlEl **out) {
  XmlEl *e;
  const char *name_b;
  char *raw;
  p = skip_ws(p);
  if (*p != '<') return NULL;
  if (strncmp(p, "<?", 2) == 0) { /* 跳过 <?xml ...?> */
    p = strstr(p, "?>");
    if (!p) return NULL;
    return parse_el(p + 2, out);
  }
  if (strncmp(p, "<!--", 4) == 0) { /* 跳过注释 */
    p = strstr(p, "-->");
    if (!p) return NULL;
    return parse_el(p + 3, out);
  }
  if (p[1] == '/') return NULL;
  p++;
  name_b = p;
  while (*p && !isspace((unsigned char)*p) && *p != '>' && *p != '/') p++;
  e = (XmlEl *)calloc(1, sizeof(XmlEl));
  if (!e) return NULL;
  raw = xdup(name_b, (size_t)(p - name_b));
  e->name = xdup(local_name(raw), strlen(local_name(raw)));
  free(raw);
  while (1) {
    p = skip_ws(p);
    if (*p == '>' || *p == '/' || *p == 0) break;
    {
      const char *kb = p;
      XmlAttr *a;
      char quote;
      const char *vb;
      while (*p && *p != '=' && !isspace((unsigned char)*p)) p++;
      a = (XmlAttr *)calloc(1, sizeof(XmlAttr));
      raw = xdup(kb, (size_t)(p - kb));
      a->k = xdup(local_name(raw), strlen(local_name(raw)));
      free(raw);
      p = skip_ws(p);
      if (*p != '=') {
        xml_free(e);
        return NULL;
      }
      p++;
      p = skip_ws(p);
      quote = *p;
      if (quote == '"' || quote == '\'') {
        p++;
        vb = p;
        while (*p && *p != quote) p++;
        if (*p != quote) {
          xml_free(e);
          return NULL; /* 属性引号没闭合 */
        }
        unescape(vb, (size_t)(p - vb), &a->v);
        p++;
      } else {
        xml_free(e);
        return NULL; /* 属性必须带引号 */
      }
      a->next = e->attr;
      e->attr = a;
    }
  }
  if (*p == '/' && p[1] == '>') {
    *out = e;
    return p + 2;
  }
  if (*p == '>') p++;
  while (1) {
    const char *q;
    p = skip_ws(p);
    if (strncmp(p, "</", 2) == 0) {
      p += 2;
      while (*p && *p != '>') p++;
      if (*p == '>') p++;
      break;
    }
    if (*p == '<') {
      XmlEl *child = NULL;
      XmlEl **tail = &e->child;
      q = parse_el(p, &child);
      if (!q || !child) {
        xml_free(e);
        return NULL;
      }
      while (*tail) tail = &(*tail)->next;
      *tail = child;
      p = q;
      continue;
    }
    if (*p == 0) {
      xml_free(e);
      return NULL; /* 元素没闭合 */
    }
    {
      const char *tb = p;
      while (*p && *p != '<') p++;
      if (p > tb) {
        char *piece = NULL;
        unescape(tb, (size_t)(p - tb), &piece);
        if (piece && piece[0]) {
          size_t ol = e->text ? strlen(e->text) : 0;
          char *nt = (char *)realloc(e->text, ol + strlen(piece) + 1);
          if (nt) {
            memcpy(nt + ol, piece, strlen(piece) + 1);
            e->text = nt;
          }
        }
        free(piece);
      }
    }
  }
  *out = e;
  return p;
}

/* 取属性值。
   e XML 元素；k 属性名。 */
static const char *attr(XmlEl *e, const char *k) {
  XmlAttr *a;
  if (!e) return NULL;
  for (a = e->attr; a; a = a->next)
    if (strcmp(a->k, k) == 0) return a->v;
  return NULL;
}

/* 找第一个同名子元素。
   e XML 元素；name 名字。 */
static XmlEl *child_named(XmlEl *e, const char *name) {
  XmlEl *c;
  if (!e) return NULL;
  for (c = e->child; c; c = c->next)
    if (strcmp(c->name, name) == 0) return c;
  return NULL;
}

/* 模板 iedType，没写当作空串。 */
static const char *tpl_ied_type(XmlEl *t) {
  const char *v = t ? attr(t, "iedType") : NULL;
  return v ? v : "";
}

/* 在 DataTypeTemplates 里按 id 和 IED type 找类型。先找 iedType 对上的，没有再用空 iedType。
   templates 类型模板；el；id 类型 id；ied_type 当前 IED 的 type，可空。 */
static XmlEl *find_id(XmlEl *templates, const char *el, const char *id, const char *ied_type) {
  XmlEl *c, *fallback = NULL;
  const char *v, *want;
  if (!templates || !id) return NULL;
  want = ied_type ? ied_type : "";
  for (c = templates->child; c; c = c->next) {
    if (strcmp(c->name, el) != 0) continue;
    v = attr(c, "id");
    if (!v || strcmp(v, id) != 0) continue;
    if (strcmp(tpl_ied_type(c), want) == 0) return c;
    if (!tpl_ied_type(c)[0] && !fallback) fallback = c;
  }
  return fallback;
}

/* 同一类类型的 (id, iedType) 不能重复。缺 id 也失败。
   templates DataTypeTemplates；el 类型元素名。 */
static int templates_ids_unique(XmlEl *templates, const char *el) {
  XmlEl *a, *b;
  if (!templates || !el) return IEC_ERR_PARSE;
  for (a = templates->child; a; a = a->next) {
    const char *ida;
    if (strcmp(a->name, el) != 0) continue;
    ida = attr(a, "id");
    if (!t_id_ok(ida)) return IEC_ERR_PARSE; /* tID：1 到 255 且不能有空白 */
    if (attr(a, "iedType") && name_over(attr(a, "iedType"), 64)) return IEC_ERR_PARSE;
    for (b = a->next; b; b = b->next) {
      const char *idb;
      if (strcmp(b->name, el) != 0) continue;
      idb = attr(b, "id");
      if (idb && strcmp(ida, idb) == 0 && strcmp(tpl_ied_type(a), tpl_ied_type(b)) == 0) return IEC_ERR_PARSE;
    }
  }
  return IEC_OK;
}

/* 按 type_id 展开 DAType / DOType。fc 是功能约束。缺类型或节点失败时返回负数。
   m；templates 类型模板；parent 父节点；type_id 类型 id；fc 功能约束。 */
static int build_datype(IecModel *m, XmlEl *templates, IecNode *parent, const char *type_id, const char *fc,
                       XmlEl *inst);
static int build_dotype(IecModel *m, XmlEl *templates, IecNode *parent, const char *name, const char *type_id,
                       const char *fc, XmlEl *inst);

/* 给 Enum 叶子记下 EnumType。缺 type 或找不到模板则失败。 */
static int bind_enum(IecModel *m, XmlEl *templates, IecNode *n, int kind, const char *type) {
  if (kind != IEC_KIND_ENUM) return IEC_OK;
  if (!type || !type[0]) return IEC_ERR_PARSE; /* Enum 必须带 type，指向 EnumType */
  if (!find_id(templates, "EnumType", type, m ? m->ident_mdl : "")) return IEC_ERR_PARSE;
  n->enum_id = iec_arena_str(m, type);
  return n->enum_id ? IEC_OK : IEC_ERR_NOMEM;
}

/* 叶子的位数、FLOAT64、八位组缓冲。八位组缓冲失败返回 NOMEM。
   m 模型；n 节点；btype SCL bType；kind 种类。 */
static int finish_leaf(IecModel *m, IecNode *n, const char *btype, int kind, int bit_count) {
  int ol;
  if (!n) return IEC_ERR_NOMEM;
  if (kind == IEC_KIND_BITSTR) {
    int w = iec_kind_bit_len(btype);
    /* SCL 里 BitString 的 count 是位数，不是数组长度。超过上限装入失败，不截成更短。 */
    if (w < 1 && bit_count > 0) w = bit_count;
    if (w < 1) return IEC_ERR_PARSE; /* 0 位位串写不进，装入失败 */
    if (w > IEC_BITSTR_MAX) return IEC_ERR_PARSE;
    n->bit_len = (uint16_t)w;
  }
  if (kind == IEC_KIND_FLOAT && btype && strcmp(btype, "FLOAT64") == 0) n->bit_len = 64;
  if (kind == IEC_KIND_BTIME) n->bit_len = 6;
  if (kind == IEC_KIND_INT || kind == IEC_KIND_UINT || kind == IEC_KIND_ENUM) {
    int w = iec_kind_int_bits(btype);
    if (w > 0) n->bit_len = (uint8_t)w;
  }
  if (kind == IEC_KIND_VIS || kind == IEC_KIND_UTF8) {
    int mx = iec_kind_vis_max(btype);
    if (mx < 1) return IEC_ERR_PARSE;
    n->vis_max = (uint16_t)mx;
  }
  if (kind != IEC_KIND_OCTET) return IEC_OK;
  ol = iec_kind_octet_len(btype);
  if (ol < 1) return IEC_ERR_PARSE;
  n->oct = (uint8_t *)iec_arena_alloc(m, (size_t)ol);
  n->oct_len = (uint16_t)ol;
  n->oct_max = (uint16_t)ol;
  n->oct_fixed = 0;
  if (btype && (strcmp(btype, "MAC") == 0 || strcmp(btype, "EntryID") == 0 || strcmp(btype, "Octet6") == 0))
    n->oct_fixed = 1; /* MAC/EntryID/Octet6 写入必须刚好定长 */
  if (!n->oct) return IEC_ERR_NOMEM;
  memset(n->oct, 0, (size_t)ol);
  return IEC_OK;
}

/* 读十进制无符号。整串必须是数字，否则失败。
   s 文本；out 写出。 */
static int scl_u32(const char *s, uint32_t *out) {
  char *end = NULL;
  unsigned long long v;
  if (!s || !s[0] || !out) return -1;
  if (s[0] == '-' || s[0] == '+') return -1;
  v = strtoull(s, &end, 10);
  if (!end || *end || v > 0xffffffffull) return -1;
  *out = (uint32_t)v;
  return 0;
}

/* 在实例 DOI/SDI 下找同名 DAI 或 SDI。ix 空则不要带 ix 的元素。 */
static XmlEl *inst_named(XmlEl *inst, const char *el, const char *nm, const char *ixs) {
  XmlEl *c;
  if (!inst || !el || !nm) return NULL;
  for (c = inst->child; c; c = c->next) {
    const char *n, *ix;
    if (strcmp(c->name, el) != 0) continue;
    n = attr(c, "name");
    if (!n || strcmp(n, nm) != 0) continue;
    ix = attr(c, "ix");
    if (ixs && ixs[0]) {
      if (!ix || strcmp(ix, ixs) != 0) continue;
    } else if (ix && ix[0])
      continue;
    return c;
  }
  return NULL;
}

/* 读 Val 文本成无符号整数。没有 Val 时 *have 保持原值。 */
static int val_u32(XmlEl *el, uint32_t *out, int *have) {
  XmlEl *v;
  if (!el || !out || !have) return IEC_ERR_PARSE;
  v = child_named(el, "Val");
  if (!v || !v->text || !v->text[0]) return IEC_OK;
  if (scl_u32(v->text, out) != 0) return IEC_ERR_PARSE;
  *have = 1;
  return IEC_OK;
}

/* count 写成属性名时，取同级整数 DA/BDA 的模板 Val，实例 DAI 可覆盖。max 是允许的上限。 */
static int count_from_name(XmlEl *type, XmlEl *inst, const char *nm, uint32_t *out, uint32_t max) {
  XmlEl *sib = NULL, *c, *dai;
  const char *bt;
  int kind, have = 0;
  uint32_t v = 0;
  if (!type || !nm || !nm[0] || !out) return IEC_ERR_PARSE;
  for (c = type->child; c; c = c->next) {
    const char *sn;
    if (strcmp(c->name, "DA") != 0 && strcmp(c->name, "BDA") != 0) continue;
    sn = attr(c, "name");
    if (sn && strcmp(sn, nm) == 0) {
      sib = c;
      break;
    }
  }
  if (!sib) return IEC_ERR_PARSE; /* count 指向的属性不存在 */
  if (attr(sib, "count") && attr(sib, "count")[0] && strcmp(attr(sib, "count"), "0") != 0 &&
      strcmp(attr(sib, "count"), "1") != 0)
    return IEC_ERR_PARSE; /* 计数属性本身不能是数组 */
  bt = attr(sib, "bType");
  kind = iec_kind_from_btype(bt);
  if (kind != IEC_KIND_INT && kind != IEC_KIND_UINT) return IEC_ERR_PARSE;
  if (val_u32(sib, &v, &have) != IEC_OK) return IEC_ERR_PARSE;
  dai = inst_named(inst, "DAI", nm, NULL);
  if (dai && val_u32(dai, &v, &have) != IEC_OK) return IEC_ERR_PARSE;
  (void)have;
  if (v > max) return IEC_ERR_PARSE;
  *out = v;
  return IEC_OK;
}

/* 数组长度。count 缺省或 1 当标量；超过 4096 失败。名字则按同级整数属性求值。 */
static int arr_count(const char *cs, int kind, const char *btype, XmlEl *type, XmlEl *inst) {
  uint32_t cnt = 0;
  /* BitString 的 count 是位数，不能当成数组。 */
  if (kind == IEC_KIND_BITSTR && btype && strcmp(btype, "BitString") == 0) return 0;
  if (!cs || !cs[0]) return 0;
  if (scl_u32(cs, &cnt) == 0) {
    if (cnt > 4096u) return -1;
    return (int)cnt;
  }
  if (count_from_name(type, inst, cs, &cnt, 4096u) != IEC_OK) return -1;
  return (int)cnt;
}

/* 把 sAddr 写到节点。空串失败。没写则不动。 */
static int apply_saddr(IecModel *m, IecNode *n, const char *sa) {
  if (!sa) return IEC_OK;
  if (!sa[0] || !n) return IEC_ERR_PARSE;
  n->saddr = iec_arena_str(m, sa);
  return n->saddr ? IEC_OK : IEC_ERR_NOMEM;
}

/* BitString 的 count 是位数，可以是数字或同级整数属性名。缺省、0 或超过上限装入失败。 */
static int bitstr_bits(const char *btype, const char *cs, XmlEl *type, XmlEl *inst, int *out) {
  uint32_t v = 0;
  if (out) *out = 0;
  if (!btype || strcmp(btype, "BitString") != 0) return IEC_OK;
  if (!cs || !cs[0]) return IEC_ERR_PARSE;
  if (scl_u32(cs, &v) != 0) {
    if (count_from_name(type, inst, cs, &v, (uint32_t)IEC_BITSTR_MAX) != IEC_OK) return IEC_ERR_PARSE;
  }
  if (v < 1u || v > (uint32_t)IEC_BITSTR_MAX) return IEC_ERR_PARSE;
  if (out) *out = (int)v;
  return IEC_OK;
}

/* SCL 布尔属性：缺省返回 0，true/1 和 false/0 写出值，其它文本返回 -1。 */
static int scl_bool_attr(const char *s, int *out) {
  if (!s || !s[0]) return 0;
  if (strcmp(s, "true") == 0 || strcmp(s, "1") == 0) {
    *out = 1;
    return 1;
  }
  if (strcmp(s, "false") == 0 || strcmp(s, "0") == 0) {
    *out = 0;
    return 1;
  }
  return -1;
}

/* 把 DA/BDA 的 dchg、qchg、dupd 写到节点。没写时继承父节点已写过的选项。
   el DA 或 BDA；n 对应节点。 */
static int bind_trg(XmlEl *el, IecNode *n) {
  int dv = 0, qv = 0, uv = 0;
  int hd, hq, hu;
  if (!n) return IEC_ERR_NOMEM;
  hd = scl_bool_attr(attr(el, "dchg"), &dv);
  hq = scl_bool_attr(attr(el, "qchg"), &qv);
  hu = scl_bool_attr(attr(el, "dupd"), &uv);
  if (hd < 0 || hq < 0 || hu < 0) return IEC_ERR_PARSE;
  if (hd || hq || hu) {
    n->trg = 0;
    if (hd && dv) n->trg |= (uint8_t)IEC_TRG_DCHG;
    if (hq && qv) n->trg |= (uint8_t)IEC_TRG_QCHG;
    if (hu && uv) n->trg |= (uint8_t)IEC_TRG_DUPD;
    n->trg_set = 1;
    return IEC_OK;
  }
  if (n->parent && n->parent->trg_set) {
    n->trg = n->parent->trg;
    n->trg_set = 1;
  }
  return IEC_OK;
}

/* 把 DA/BDA 的 valKind 写到节点。没写时继承父节点。RO 和 Spec 之后不许 MMS 写。
   el DA 或 BDA；n 对应节点。 */
static int bind_vk(XmlEl *el, IecNode *n) {
  const char *vk;
  if (!n) return IEC_ERR_NOMEM;
  vk = attr(el, "valKind");
  if (!vk || !vk[0]) {
    if (n->parent) n->val_kind = n->parent->val_kind;
    return bind_vi(el, n);
  }
  if (strcmp(vk, "Set") == 0) n->val_kind = 0;
  else if (strcmp(vk, "RO") == 0) n->val_kind = 1;
  else if (strcmp(vk, "Conf") == 0) n->val_kind = 2;
  else if (strcmp(vk, "Spec") == 0) n->val_kind = 3;
  else return IEC_ERR_PARSE;
  return bind_vi(el, n);
}

/* 记下 valImport。没写则保持原值；DAI 可以覆盖模板。 */
static int bind_vi(XmlEl *el, IecNode *n) {
  const char *vi;
  int v = 0;
  int hv;
  if (!n) return IEC_ERR_NOMEM;
  vi = attr(el, "valImport");
  if (!vi || !vi[0]) return IEC_OK;
  hv = scl_bool_attr(vi, &v);
  if (hv != 1) return IEC_ERR_PARSE;
  n->val_import = v ? 1 : 0;
  return IEC_OK;
}

/* 展开一个 BDA。缺名、缺类型、加节点失败都返回负数。
   m；templates 类型模板；parent 父节点；bda BDA 元素；fc 功能约束。 */
static int build_bda(IecModel *m, XmlEl *templates, IecNode *parent, XmlEl *bda, const char *fc, XmlEl *dtype,
                     XmlEl *inst) {
  const char *btype = attr(bda, "bType");
  const char *name = attr(bda, "name");
  const char *type = attr(bda, "type");
  const char *cs = attr(bda, "count");
  int kind, cnt, i, rc;
  IecNode *n;
  XmlEl *sub;
  if (!name || !name[0]) return IEC_ERR_PARSE;
  if (iec_node_child_named(parent, name)) return IEC_ERR_PARSE; /* 同名 BDA 装入失败 */
  kind = iec_kind_from_btype(btype);
  if (kind < 0) return IEC_ERR_PARSE;
  cnt = arr_count(cs, kind, btype, dtype, inst);
  if (cnt < 0) return IEC_ERR_PARSE;
  if (cnt > 1) {
    IecNode *arr = iec_node_add(m, parent, name, fc, IEC_KIND_ARRAY);
    if (!arr) return IEC_ERR_NOMEM;
    rc = apply_saddr(m, arr, attr(bda, "sAddr"));
    if (rc != IEC_OK) return rc;
    rc = bind_trg(bda, arr);
    if (rc != IEC_OK) return rc;
    rc = bind_vk(bda, arr);
    if (rc != IEC_OK) return rc;
    if (kind == IEC_KIND_STRUCT && (!type || !type[0]) && !(btype && strcmp(btype, "PhyComAddr") == 0))
      return IEC_ERR_PARSE;
    for (i = 0; i < cnt; i++) {
      char ix[16];
      IecNode *el;
      snprintf(ix, sizeof(ix), "%d", i);
      if (kind == IEC_KIND_STRUCT) {
        el = iec_node_add(m, arr, ix, fc, IEC_KIND_STRUCT);
        if (!el) return IEC_ERR_NOMEM;
        rc = bind_trg(bda, el);
        if (rc != IEC_OK) return rc;
        rc = bind_vk(bda, el);
        if (rc != IEC_OK) return rc;
        if (btype && strcmp(btype, "PhyComAddr") == 0 && (!type || !type[0])) {
          rc = fill_phycom(m, el, fc);
          if (rc != IEC_OK) return rc;
          continue;
        }
        sub = inst_named(inst, "SDI", name, ix);
        if (!sub) sub = inst_named(inst, "DAI", name, ix);
        rc = build_datype(m, templates, el, type, fc, sub);
        if (rc != IEC_OK) return rc;
      } else {
        el = iec_node_add(m, arr, ix, fc, kind);
        rc = finish_leaf(m, el, btype, kind, 0);
        if (rc != IEC_OK) return rc;
        rc = bind_enum(m, templates, el, kind, type);
        if (rc != IEC_OK) return rc;
        rc = bind_trg(bda, el);
        if (rc != IEC_OK) return rc;
        rc = bind_vk(bda, el);
        if (rc != IEC_OK) return rc;
        rc = apply_vals(m, el, bda);
        if (rc != IEC_OK) return rc;
      }
    }
    return IEC_OK;
  }
  if (kind == IEC_KIND_STRUCT) {
    n = iec_node_add(m, parent, name, fc, IEC_KIND_STRUCT);
    if (!n) return IEC_ERR_NOMEM;
    rc = apply_saddr(m, n, attr(bda, "sAddr"));
    if (rc != IEC_OK) return rc;
    rc = bind_trg(bda, n);
    if (rc != IEC_OK) return rc;
    rc = bind_vk(bda, n);
    if (rc != IEC_OK) return rc;
    if (btype && strcmp(btype, "PhyComAddr") == 0 && (!type || !type[0]))
      return fill_phycom(m, n, fc); /* 没写 type 也按 PhyComAddr 展开 */
    if (!type || !type[0]) return IEC_ERR_PARSE;
    sub = inst_named(inst, "SDI", name, NULL);
    if (!sub) sub = inst_named(inst, "DAI", name, NULL);
    return build_datype(m, templates, n, type, fc, sub);
  }
  n = iec_node_add(m, parent, name, fc, kind);
  if (!n) return IEC_ERR_NOMEM;
  {
    int bits = 0;
    int fr;
    fr = apply_saddr(m, n, attr(bda, "sAddr"));
    if (fr != IEC_OK) return fr;
    fr = bitstr_bits(btype, cs, dtype, inst, &bits);
    if (fr != IEC_OK) return fr;
    fr = finish_leaf(m, n, btype, kind, bits);
    if (fr != IEC_OK) return fr;
    fr = bind_enum(m, templates, n, kind, type);
    if (fr != IEC_OK) return fr;
    fr = bind_trg(bda, n);
    if (fr != IEC_OK) return fr;
    fr = bind_vk(bda, n);
    if (fr != IEC_OK) return fr;
    return apply_vals(m, n, bda);
  }
}

/* 按 DAType 展开结构成员，功能约束沿用父节点。找不到类型失败。
   m；templates 类型模板；parent 父节点；type_id 类型 id；fc 功能约束。 */
static int build_datype(IecModel *m, XmlEl *templates, IecNode *parent, const char *type_id, const char *fc,
                       XmlEl *inst) {
  XmlEl *t;
  XmlEl *c;
  int rc;
  if (!parent || !type_id || !type_id[0]) return IEC_ERR_PARSE;
  t = find_id(templates, "DAType", type_id, m ? m->ident_mdl : "");
  if (!t) return IEC_ERR_PARSE;
  for (c = t->child; c; c = c->next) {
    if (strcmp(c->name, "BDA") != 0) continue;
    rc = build_bda(m, templates, parent, c, fc, t, inst);
    if (rc != IEC_OK) return rc;
  }
  return IEC_OK;
}

/* SCL tFCEnum。DA/SDO 不能写成 BR、GO 这类 MMS 功能约束。 */
static int fc_scl(const char *fc) {
  static const char *const k[] = {"ST", "MX", "CO", "SP", "SG", "SE", "SV", "CF", "DC", "EX", "SR", "BL", "OR"};
  int i;
  if (!fc || !fc[0]) return 0;
  for (i = 0; i < (int)(sizeof(k) / sizeof(k[0])); i++)
    if (strcmp(k[i], fc) == 0) return 1;
  return 0;
}

/* DOType cdc：1 到 5 个字母。预定义 CDC 和 demo 里的 STG/OSG 都落在这个范围。 */
static int cdc_ok(const char *cdc) {
  size_t n, i;
  if (!cdc || !cdc[0]) return 0;
  n = strlen(cdc);
  if (n < 1 || n > 5) return 0;
  for (i = 0; i < n; i++) {
    char c = cdc[i];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) return 0;
  }
  return 1;
}

/* bType=PhyComAddr 且没写 type 时，按 8-1 展开 Addr/PRIORITY/VID/APPID。 */
static int fill_phycom(IecModel *m, IecNode *parent, const char *fc) {
  IecNode *n;
  int rc;
  if (!m || !parent) return IEC_ERR_ARG;
  n = iec_node_add(m, parent, "Addr", fc, IEC_KIND_OCTET);
  if (!n) return IEC_ERR_NOMEM;
  rc = finish_leaf(m, n, "Octet6", IEC_KIND_OCTET, 0);
  if (rc != IEC_OK) return rc;
  n = iec_node_add(m, parent, "PRIORITY", fc, IEC_KIND_UINT);
  if (!n) return IEC_ERR_NOMEM;
  rc = finish_leaf(m, n, "INT8U", IEC_KIND_UINT, 0);
  if (rc != IEC_OK) return rc;
  n = iec_node_add(m, parent, "VID", fc, IEC_KIND_UINT);
  if (!n) return IEC_ERR_NOMEM;
  rc = finish_leaf(m, n, "INT16U", IEC_KIND_UINT, 0);
  if (rc != IEC_OK) return rc;
  n = iec_node_add(m, parent, "APPID", fc, IEC_KIND_UINT);
  if (!n) return IEC_ERR_NOMEM;
  return finish_leaf(m, n, "INT16U", IEC_KIND_UINT, 0);
}

/* 按 DA 建立数据属性。
   m；templates 类型模板；parent 父节点；da DA 元素。 */
static int build_da(IecModel *m, XmlEl *templates, IecNode *parent, XmlEl *da, XmlEl *dotype, XmlEl *doi) {
  const char *fc = attr(da, "fc");
  const char *btype = attr(da, "bType");
  const char *name = attr(da, "name");
  const char *type = attr(da, "type");
  const char *cs = attr(da, "count");
  int kind, cnt, i, rc;
  IecNode *n;
  XmlEl *sub;
  if (!name || !name[0]) return IEC_ERR_PARSE;
  if (iec_node_child_named(parent, name)) return IEC_ERR_PARSE; /* 同名 DA 装入失败 */
  if (!fc_scl(fc)) return IEC_ERR_PARSE; /* DA 必须带 SCL tFCEnum */
  kind = iec_kind_from_btype(btype);
  if (kind < 0) return IEC_ERR_PARSE;
  cnt = arr_count(cs, kind, btype, dotype, doi);
  if (cnt < 0) return IEC_ERR_PARSE;
  if (cnt > 1) {
    IecNode *arr = iec_node_add(m, parent, name, fc, IEC_KIND_ARRAY);
    if (!arr) return IEC_ERR_NOMEM;
    if (copy_fc(arr->fc, fc) != IEC_OK) return IEC_ERR_PARSE;
    rc = apply_saddr(m, arr, attr(da, "sAddr"));
    if (rc != IEC_OK) return rc;
    rc = bind_trg(da, arr);
    if (rc != IEC_OK) return rc;
    rc = bind_vk(da, arr);
    if (rc != IEC_OK) return rc;
    if (kind == IEC_KIND_STRUCT && (!type || !type[0]) && !(btype && strcmp(btype, "PhyComAddr") == 0))
      return IEC_ERR_PARSE;
    for (i = 0; i < cnt; i++) {
      char ix[16];
      IecNode *el;
      snprintf(ix, sizeof(ix), "%d", i);
      if (kind == IEC_KIND_STRUCT) {
        el = iec_node_add(m, arr, ix, fc, IEC_KIND_STRUCT);
        if (!el) return IEC_ERR_NOMEM;
        if (copy_fc(el->fc, fc) != IEC_OK) return IEC_ERR_PARSE;
        rc = bind_trg(da, el);
        if (rc != IEC_OK) return rc;
        rc = bind_vk(da, el);
        if (rc != IEC_OK) return rc;
        if (btype && strcmp(btype, "PhyComAddr") == 0 && (!type || !type[0])) {
          rc = fill_phycom(m, el, fc);
          if (rc != IEC_OK) return rc;
          continue;
        }
        sub = inst_named(doi, "SDI", name, ix);
        if (!sub) sub = inst_named(doi, "DAI", name, ix);
        rc = build_datype(m, templates, el, type, fc, sub);
        if (rc != IEC_OK) return rc;
      } else {
        el = iec_node_add(m, arr, ix, fc, kind);
        rc = finish_leaf(m, el, btype, kind, 0);
        if (rc != IEC_OK) return rc;
        rc = bind_enum(m, templates, el, kind, type);
        if (rc != IEC_OK) return rc;
        rc = bind_trg(da, el);
        if (rc != IEC_OK) return rc;
        rc = bind_vk(da, el);
        if (rc != IEC_OK) return rc;
        rc = apply_vals(m, el, da);
        if (rc != IEC_OK) return rc;
      }
    }
    return IEC_OK;
  }
  if (kind == IEC_KIND_STRUCT) {
    n = iec_node_add(m, parent, name, fc, IEC_KIND_STRUCT);
    if (!n) return IEC_ERR_NOMEM;
    if (copy_fc(n->fc, fc) != IEC_OK) return IEC_ERR_PARSE;
    rc = apply_saddr(m, n, attr(da, "sAddr"));
    if (rc != IEC_OK) return rc;
    rc = bind_trg(da, n);
    if (rc != IEC_OK) return rc;
    rc = bind_vk(da, n);
    if (rc != IEC_OK) return rc;
    if (btype && strcmp(btype, "PhyComAddr") == 0 && (!type || !type[0]))
      return fill_phycom(m, n, fc); /* 没写 type 也按 PhyComAddr 展开 */
    if (!type || !type[0]) return IEC_ERR_PARSE;
    sub = inst_named(doi, "SDI", name, NULL);
    if (!sub) sub = inst_named(doi, "DAI", name, NULL);
    return build_datype(m, templates, n, type, fc, sub);
  }
  n = iec_node_add(m, parent, name, fc, kind);
  if (!n) return IEC_ERR_NOMEM;
  {
    int bits = 0;
    int fr;
    fr = apply_saddr(m, n, attr(da, "sAddr"));
    if (fr != IEC_OK) return fr;
    fr = bitstr_bits(btype, cs, dotype, doi, &bits);
    if (fr != IEC_OK) return fr;
    fr = finish_leaf(m, n, btype, kind, bits);
    if (fr != IEC_OK) return fr;
    fr = bind_enum(m, templates, n, kind, type);
    if (fr != IEC_OK) return fr;
    fr = bind_trg(da, n);
    if (fr != IEC_OK) return fr;
    fr = bind_vk(da, n);
    if (fr != IEC_OK) return fr;
    return apply_vals(m, n, da);
  }
}

/* 按 DOType 建立数据对象。缺名或找不到类型失败。
   m；templates 类型模板；parent 父节点；name 名字；type_id 类型 id；fc 功能约束。 */
static int build_dotype(IecModel *m, XmlEl *templates, IecNode *parent, const char *name, const char *type_id,
                       const char *fc, XmlEl *doi) {
  XmlEl *t;
  XmlEl *c;
  IecNode *n;
  int rc;
  if (!name || !name[0] || !type_id || !type_id[0]) return IEC_ERR_PARSE;
  if (iec_node_child_named(parent, name)) return IEC_ERR_PARSE; /* 同名 DO/SDO 装入失败 */
  t = find_id(templates, "DOType", type_id, m ? m->ident_mdl : "");
  if (!t) return IEC_ERR_PARSE;
  if (!cdc_ok(attr(t, "cdc"))) return IEC_ERR_PARSE; /* DOType 必须带 1 到 5 个字母的 cdc */
  n = iec_node_add(m, parent, name, fc ? fc : "", IEC_KIND_STRUCT);
  if (!n) return IEC_ERR_NOMEM;
  for (c = t->child; c; c = c->next) {
    if (strcmp(c->name, "SDO") == 0) {
      const char *sfc = attr(c, "fc");
      const char *sn = attr(c, "name");
      const char *st = attr(c, "type");
      const char *cs = attr(c, "count");
      int cnt = 0, i;
      if (sfc && sfc[0] && !fc_scl(sfc)) return IEC_ERR_PARSE; /* 写了 fc 就必须是 tFCEnum */
      if (!sn || !sn[0] || !st || !st[0]) return IEC_ERR_PARSE;
      if (cs && cs[0]) {
        uint32_t v = 0;
        if (scl_u32(cs, &v) == 0) {
          if (v > 4096u) return IEC_ERR_PARSE;
          cnt = (int)v;
        } else if (count_from_name(t, doi, cs, &v, 4096u) != IEC_OK)
          return IEC_ERR_PARSE; /* SDO count 可以是同级整数 DA 名 */
        else
          cnt = (int)v;
      }
      if (cnt > 1) {
        IecNode *arr;
        if (iec_node_child_named(n, sn)) return IEC_ERR_PARSE;
        arr = iec_node_add(m, n, sn, sfc ? sfc : "", IEC_KIND_ARRAY);
        if (!arr) return IEC_ERR_NOMEM;
        for (i = 0; i < cnt; i++) {
          char ix[16];
          XmlEl *sdi;
          snprintf(ix, sizeof(ix), "%d", i);
          sdi = inst_named(doi, "SDI", sn, ix);
          rc = build_dotype(m, templates, arr, ix, st, sfc ? sfc : "", sdi);
          if (rc != IEC_OK) return rc;
        }
      } else {
        XmlEl *sdi = inst_named(doi, "SDI", sn, NULL);
        rc = build_dotype(m, templates, n, sn, st, sfc ? sfc : "", sdi);
        if (rc != IEC_OK) return rc;
      }
    } else if (strcmp(c->name, "DA") == 0) {
      rc = build_da(m, templates, n, c, t, doi);
      if (rc != IEC_OK) return rc;
    }
  }
  return IEC_OK;
}

/* 把十六进制文本收成字节。奇数位或非法字符失败。
   text 文本；dst 目标；cap 容量；n 写出长度。 */
static int scl_hex(const char *text, uint8_t *dst, size_t cap, size_t *n) {
  size_t i, o = 0;
  if (n) *n = 0;
  if (!text) return -1;
  while (*text == ' ' || *text == '\t') text++;
  if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) text += 2;
  for (i = 0; text[i]; i++) {
    int hi, lo;
    char a = text[i];
    if (a == ' ' || a == '\t') continue;
    if (!isxdigit((unsigned char)a) || !text[i + 1] || !isxdigit((unsigned char)text[i + 1])) return -1;
    hi = isdigit((unsigned char)a) ? a - '0' : (tolower((unsigned char)a) - 'a' + 10);
    lo = isdigit((unsigned char)text[i + 1]) ? text[i + 1] - '0' : (tolower((unsigned char)text[i + 1]) - 'a' + 10);
    if (o >= cap) return -1;
    dst[o++] = (uint8_t)((hi << 4) | lo);
    i++;
  }
  if (n) *n = o;
  return 0;
}

/* 把过程值抄进定值组。only_g < 0 时写入全部组。 */
static int sg_copy_leaf(IecModel *m, IecNode *da, int only_g) {
  int g, a, b, nb;
  if (!da || !da->is_setting) return IEC_OK;
  if (iec_sg_ensure(da) != 0) return IEC_ERR_NOMEM;
  a = only_g < 0 ? 0 : only_g;
  b = only_g < 0 ? da->sg_n : only_g + 1;
  if (a < 0 || b > da->sg_n) return IEC_ERR_PARSE;
  for (g = a; g < b; g++) {
    if (da->sg_bool) da->sg_bool[g] = da->b;
    if (da->sg_i32) da->sg_i32[g] = da->i32;
    if (da->sg_i64) da->sg_i64[g] = da->i64;
    if (da->sg_i128) memcpy(da->sg_i128[g], da->i128, 16);
    if (da->sg_u32) da->sg_u32[g] = da->u32;
    if (da->sg_u64) da->sg_u64[g] = da->u64;
    if (da->sg_u128) memcpy(da->sg_u128[g], da->u128, 16);
    if (da->sg_f) da->sg_f[g] = da->f;
    if (da->sg_d) da->sg_d[g] = da->d;
    if (da->sg_vis) {
      da->sg_vis[g] = da->vis ? iec_arena_str(m, da->vis) : NULL;
      if (da->vis && !da->sg_vis[g]) return IEC_ERR_NOMEM;
    }
    if (da->sg_utc) memcpy(da->sg_utc[g], da->utc, 8);
    if (da->sg_oct && da->oct) {
      nb = da->oct_len;
      da->sg_oct[g] = (uint8_t *)iec_arena_alloc(m, (size_t)(nb > 0 ? nb : 1));
      if (!da->sg_oct[g]) return IEC_ERR_NOMEM;
      memcpy(da->sg_oct[g], da->oct, (size_t)nb);
      if (da->sg_oct_len) da->sg_oct_len[g] = da->oct_len;
    }
    if (da->sg_bits) da->sg_bits[g] = da->bits;
    if (da->sg_bitb && da->bitb) {
      nb = iec_bit_nbytes(da->bit_len);
      da->sg_bitb[g] = (uint8_t *)iec_arena_alloc(m, (size_t)(nb > 0 ? nb : 1));
      if (!da->sg_bitb[g]) return IEC_ERR_NOMEM;
      memcpy(da->sg_bitb[g], da->bitb, (size_t)nb);
    }
  }
  return IEC_OK;
}

/* 读 n 位十进制。不够位数失败。 */
static int scl_dec_n(const char **p, int n, int *out) {
  int v = 0, i;
  if (!p || !*p || !out) return -1;
  for (i = 0; i < n; i++) {
    if ((*p)[i] < '0' || (*p)[i] > '9') return -1;
    v = v * 10 + ((*p)[i] - '0');
  }
  *p += n;
  *out = v;
  return 0;
}

/* 公历某月天数。闰年 2 月 29 天。非法月返回 0。 */
static int scl_month_days(int y, int m) {
  static const int d[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m < 1 || m > 12) return 0;
  if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
  return d[m];
}

/* 公历日期距 1970-01-01 的天数。 */
static int64_t scl_days_from_civil(int y, unsigned m, unsigned d) {
  int era;
  unsigned yoe, doy, doe;
  y -= m <= 2;
  era = (y >= 0 ? y : y - 399) / 400;
  yoe = (unsigned)(y - era * 400);
  doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

/* SCL Timestamp 初值：YYYY-MM-DDThh:mm:ss[.frac][Z|±hh:mm]，也允许日期和时间之间用空格。按 UTC 换成 Unix 秒和微秒。 */
static int scl_iso_utc(const char *s, uint32_t *sec, uint32_t *usec) {
  const char *p;
  int y, mo, d, h, mi, se, tz = 0, sign = 1, th, tm;
  uint32_t us = 0;
  int64_t unixs;
  if (!s || !sec || !usec) return -1;
  p = s;
  while (*p == ' ' || *p == '\t') p++;
  if (scl_dec_n(&p, 4, &y) != 0 || *p != '-') return -1;
  p++;
  if (scl_dec_n(&p, 2, &mo) != 0 || *p != '-') return -1;
  p++;
  if (scl_dec_n(&p, 2, &d) != 0) return -1;
  if (*p != 'T' && *p != 't' && *p != ' ') return -1;
  p++;
  if (scl_dec_n(&p, 2, &h) != 0 || *p != ':') return -1;
  p++;
  if (scl_dec_n(&p, 2, &mi) != 0 || *p != ':') return -1;
  p++;
  if (scl_dec_n(&p, 2, &se) != 0) return -1;
  if (*p == '.') {
    int nd = 0;
    p++;
    if (*p < '0' || *p > '9') return -1;
    while (*p >= '0' && *p <= '9') {
      if (nd < 6) us = us * 10u + (uint32_t)(*p - '0');
      nd++;
      p++;
    }
    while (nd < 6) {
      us *= 10u;
      nd++;
    }
  }
  if (*p == 'Z' || *p == 'z')
    p++;
  else if (*p == '+' || *p == '-') {
    sign = (*p == '-') ? -1 : 1;
    p++;
    if (scl_dec_n(&p, 2, &th) != 0) return -1;
    if (*p == ':') p++;
    if (scl_dec_n(&p, 2, &tm) != 0) return -1;
    if (th > 23 || tm > 59) return -1;
    tz = sign * (th * 60 + tm);
  }
  while (*p == ' ' || *p == '\t') p++;
  if (*p) return -1;
  if (y < 1970 || y > 2106 || mo < 1 || d < 1 || d > scl_month_days(y, mo)) return -1;
  if (h > 23 || mi > 59 || se > 59) return -1;
  unixs = scl_days_from_civil(y, (unsigned)mo, (unsigned)d) * 86400 + (int64_t)h * 3600 + (int64_t)mi * 60 + se -
          (int64_t)tz * 60;
  if (unixs < 0 || unixs > 4294967295LL) return -1;
  *sec = (uint32_t)unixs;
  *usec = us;
  return 0;
}

/* 128 位大端乘 10 再加一位。溢出返回 -1。 */
static int u128_mul10_add(uint8_t be[16], unsigned digit) {
  unsigned carry = digit;
  int i;
  for (i = 15; i >= 0; i--) {
    unsigned v = (unsigned)be[i] * 10u + carry;
    be[i] = (uint8_t)(v & 0xffu);
    carry = v >> 8;
  }
  return carry ? -1 : 0;
}

/* 128 位大端取负。INT128_MIN 合法。 */
static int i128_neg(uint8_t be[16]) {
  int i, carry = 1;
  for (i = 0; i < 16; i++) be[i] = (uint8_t)~be[i];
  for (i = 15; i >= 0; i--) {
    unsigned v = (unsigned)be[i] + (unsigned)carry;
    be[i] = (uint8_t)(v & 0xffu);
    carry = (int)(v >> 8);
    if (!carry) break;
  }
  return 0;
}

/* 解析十进制 128 位。is_signed 非 0 时允许负号，且正数不能超过 2^127-1。失败返回 -1。 */
static int scl_dec_128(const char *s, uint8_t be[16], int is_signed) {
  const char *p = s;
  int neg = 0, nd = 0;
  if (!s || !be) return -1;
  memset(be, 0, 16);
  while (*p == ' ' || *p == '\t') p++;
  if (*p == '-') {
    if (!is_signed) return -1;
    neg = 1;
    p++;
  } else if (*p == '+')
    p++;
  if (*p < '0' || *p > '9') return -1;
  while (*p >= '0' && *p <= '9') {
    if (u128_mul10_add(be, (unsigned)(*p - '0')) != 0) return -1;
    nd++;
    p++;
  }
  while (*p == ' ' || *p == '\t') p++;
  if (*p || nd < 1) return -1;
  if (neg) {
    if (i128_neg(be) != 0) return -1;
    if ((be[0] & 0x80u) == 0) {
      int z = 1, i;
      for (i = 0; i < 16; i++)
        if (be[i]) z = 0;
      if (!z) return -1; /* 负零以外，取负后最高位必须为 1 */
    }
  } else if (is_signed && (be[0] & 0x80u))
    return -1; /* 有符号正数不能超过 2^127-1 */
  return 0;
}

/* 控制初值：ctlModel 0～4，sboClass/cmdQual 0 或 1，超时和脉冲时长不能为负。 */
static int scl_ctl_init_ok(const char *name, int64_t v) {
  if (!name) return 1;
  if (strcmp(name, "ctlModel") == 0) return v >= 0 && v <= 4;
  if (strcmp(name, "sboClass") == 0 || strcmp(name, "cmdQual") == 0) return v == 0 || v == 1;
  if (strcmp(name, "sboTimeout") == 0 || strcmp(name, "operTimeout") == 0 || strcmp(name, "onDur") == 0 ||
      strcmp(name, "offDur") == 0 || strcmp(name, "numPls") == 0)
    return v >= 0;
  return 1;
}

/* 把一段 Val 文本写进叶子。格式不对失败。 */
static int write_leaf_val(IecModel *m, IecNode *da, const char *text) {
  if (!m || !da || !text) return IEC_ERR_PARSE;
  if (da->kind == IEC_KIND_BOOL) {
    if (strcmp(text, "true") == 0 || strcmp(text, "1") == 0) da->b = 1;
    else if (strcmp(text, "false") == 0 || strcmp(text, "0") == 0) da->b = 0;
    else return IEC_ERR_PARSE;
  } else if (da->kind == IEC_KIND_INT || da->kind == IEC_KIND_ENUM) {
    char *end = NULL;
    int64_t v;
    errno = 0;
    v = strtoll(text, &end, 10);
    if (da->bit_len != 128 && errno == ERANGE) return IEC_ERR_PARSE; /* 整数初值溢出 */
    if (da->kind == IEC_KIND_ENUM && (!end || *end)) {
      IecEnumOrd *e;
      int hit = 0;
      if (!da->enum_id) return IEC_ERR_PARSE; /* 没有 EnumType 时名字对不上 */
      {
        char key[128];
        size_t kn;
        while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') text++;
        kn = strlen(text);
        while (kn && (text[kn - 1] == ' ' || text[kn - 1] == '\t' || text[kn - 1] == '\r' || text[kn - 1] == '\n')) kn--;
        if (kn == 0 || kn >= sizeof(key)) return IEC_ERR_PARSE;
        memcpy(key, text, kn);
        key[kn] = 0;
        for (e = m->enums; e; e = e->next) {
          if (e->id && e->name && strcmp(e->id, da->enum_id) == 0 && strcmp(e->name, key) == 0) {
            v = e->ord;
            hit = 1;
            break;
          }
        }
      }
      if (!hit) return IEC_ERR_PARSE;
      end = (char *)text + strlen(text);
    }
    if (da->bit_len == 128) {
      if (scl_dec_128(text, da->i128, 1) != 0) {
        size_t nb = 0;
        if (scl_hex(text, da->i128, 16, &nb) != 0 || nb != 16) return IEC_ERR_PARSE;
      }
    } else {
      if (!end || *end) return IEC_ERR_PARSE;
      if (!iec_int_fits(v, da->bit_len)) return IEC_ERR_PARSE; /* 初值必须落在 bType 宽度内 */
      if (!scl_ctl_init_ok(da->name, v)) return IEC_ERR_PARSE;
      if (da->bit_len == 64) da->i64 = v;
      else da->i32 = (int32_t)v;
    }
  } else if (da->kind == IEC_KIND_FLOAT) {
    char *end = NULL;
    double v = strtod(text, &end);
    if (!end || *end) return IEC_ERR_PARSE;
    if (!isfinite(v)) return IEC_ERR_PARSE; /* 初值不能是 Inf/NaN */
    da->f = (float)v;
    if (da->bit_len == 64)
      da->d = v;
    else if (!isfinite(da->f))
      return IEC_ERR_PARSE; /* FLOAT32 装不下 */
  } else if (da->kind == IEC_KIND_UINT) {
    char *end = NULL;
    unsigned long long v;
    if (text[0] == '-') return IEC_ERR_PARSE;
    errno = 0;
    v = strtoull(text, &end, 10);
    if (da->bit_len != 128 && errno == ERANGE) return IEC_ERR_PARSE; /* 无符号初值溢出 */
    if (da->bit_len == 128) {
      if (scl_dec_128(text, da->u128, 0) != 0) {
        size_t nb = 0;
        if (scl_hex(text, da->u128, 16, &nb) != 0 || nb != 16) return IEC_ERR_PARSE;
      }
    } else {
      if (!end || *end) return IEC_ERR_PARSE;
      if (!iec_uint_fits((uint64_t)v, da->bit_len)) return IEC_ERR_PARSE; /* 初值必须落在 bType 宽度内 */
      if (v <= 0x7fffffffffffffffull && !scl_ctl_init_ok(da->name, (int64_t)v)) return IEC_ERR_PARSE;
      if (v > 0x7fffffffffffffffull && da->name &&
          (strcmp(da->name, "ctlModel") == 0 || strcmp(da->name, "sboClass") == 0 || strcmp(da->name, "cmdQual") == 0))
        return IEC_ERR_PARSE;
      if (da->bit_len == 64) da->u64 = v;
      else da->u32 = (uint32_t)v;
    }
  } else if (da->kind == IEC_KIND_VIS || da->kind == IEC_KIND_UTF8) {
    if ((int)strlen(text) > iec_vis_cap(da)) return IEC_ERR_PARSE;
    if (da->kind == IEC_KIND_UTF8 && !iec_utf8_ok((const uint8_t *)text, strlen(text)))
      return IEC_ERR_PARSE; /* Unicode 初值必须是合法 UTF-8 */
    if (da->kind == IEC_KIND_VIS && !iec_vis_charset_ok((const uint8_t *)text, strlen(text)))
      return IEC_ERR_PARSE; /* VisibleString 初值只能 ISO 646 可打印 */
    da->vis = iec_arena_str(m, text);
    if (!da->vis) return IEC_ERR_NOMEM;
  } else if (da->kind == IEC_KIND_BITSTR) {
    uint8_t raw[IEC_BITSTR_MAX / 8];
    int bl = da->bit_len > 0 ? (int)da->bit_len : 0;
    size_t i, nb;
    int only_bits = 1;
    memset(raw, 0, sizeof(raw));
    for (i = 0; text[i]; i++)
      if (text[i] != '0' && text[i] != '1') only_bits = 0;
    if (only_bits) {
      bl = (int)strlen(text);
      if (da->bit_len && bl != (int)da->bit_len) return IEC_ERR_PARSE;
      for (i = 0; text[i]; i++)
        if (text[i] == '1') raw[i / 8] |= (uint8_t)(0x80 >> (i % 8));
    } else {
      if (scl_hex(text, raw, sizeof(raw), &nb) != 0) return IEC_ERR_PARSE;
      if (bl < 1) bl = (int)(nb * 8);
    }
    if (iec_node_put_bits(da, raw, bl) != IEC_OK) return IEC_ERR_PARSE;
  } else if (da->kind == IEC_KIND_OCTET) {
    uint8_t raw[256];
    size_t nb = 0;
    if (!da->oct || scl_hex(text, raw, sizeof(raw), &nb) != 0) return IEC_ERR_PARSE;
    if (nb > da->oct_len) return IEC_ERR_PARSE;
    if (da->oct_fixed && nb != da->oct_len) return IEC_ERR_PARSE; /* MAC/EntryID/Octet6 初值必须定长 */
    memcpy(da->oct, raw, nb);
    if (nb < da->oct_len) memset(da->oct + nb, 0, (size_t)(da->oct_len - nb));
  } else if (da->kind == IEC_KIND_UTC || da->kind == IEC_KIND_BTIME) {
    uint8_t raw[16];
    size_t nb = 0;
    uint32_t sec = 0, usec = 0;
    if (strchr(text, '-')) {
      if (scl_iso_utc(text, &sec, &usec) != 0) return IEC_ERR_PARSE;
      iec_time_from_unix(sec, usec, 0, da->utc); /* Timestamp / EntryTime 的 ISO 初值 */
    } else {
      if (scl_hex(text, raw, sizeof(raw), &nb) != 0 || nb < 6) return IEC_ERR_PARSE;
      if (da->kind == IEC_KIND_UTC) {
        if (nb < 8) return IEC_ERR_PARSE;
        memcpy(da->utc, raw, 8);
      } else if (nb == 6)
        iec_btime6_to_utc(raw, 6, da->utc); /* EntryTime 的 Val 按 6 字节 BinaryTime */
      else if (nb >= 8)
        memcpy(da->utc, raw, 8);
      else
        return IEC_ERR_PARSE;
    }
  } else
    return IEC_ERR_PARSE; /* 有 Val 却对不上种类，装入失败 */
  return IEC_OK;
}

/* 按 Val 的 sGroup 同步定值组。没写 sGroup 时各组都用这个初值。 */
static int apply_val_sg(IecModel *m, IecNode *da, XmlEl *val) {
  const char *sg;
  uint32_t g = 0;
  if (!da || !da->is_setting) {
    if (val && attr(val, "sGroup") && attr(val, "sGroup")[0]) return IEC_ERR_PARSE; /* 非 SG 不能带 sGroup */
    return IEC_OK;
  }
  sg = val ? attr(val, "sGroup") : NULL;
  if (sg && sg[0]) {
    if (scl_u32(sg, &g) != 0 || g < 1 || (int)g > m->num_sg) return IEC_ERR_PARSE;
    return sg_copy_leaf(m, da, (int)g - 1);
  }
  return sg_copy_leaf(m, da, -1);
}

/* 把 DA/BDA/DAI 下的全部 Val 写进叶子。 */
static int apply_vals(IecModel *m, IecNode *da, XmlEl *el) {
  XmlEl *val;
  int rc;
  if (!m || !da || !el) return IEC_ERR_PARSE;
  if (da->val_import) return IEC_OK; /* valImport：过程值由对端导入，SCL Val 不当初值 */
  for (val = el->child; val; val = val->next) {
    const char *text;
    if (strcmp(val->name, "Val") != 0) continue;
    text = val->text ? val->text : "";
    if (!text[0]) continue;
    {
      XmlEl *o;
      const char *sg = attr(val, "sGroup");
      if (sg && sg[0]) {
        for (o = el->child; o && o != val; o = o->next) {
          const char *osg;
          if (strcmp(o->name, "Val") != 0) continue;
          osg = attr(o, "sGroup");
          if (osg && strcmp(osg, sg) == 0) return IEC_ERR_PARSE; /* 同一 DAI 的 sGroup 不能重复 */
        }
      }
    }
    rc = write_leaf_val(m, da, text);
    if (rc != IEC_OK) return rc;
    rc = apply_val_sg(m, da, val);
    if (rc != IEC_OK) return rc;
  }
  return IEC_OK;
}

/* 把 DAI 的 Val 写进叶子。缺叶子、超长或格式不对失败。 */
static int apply_dai(IecModel *m, IecNode *parent, XmlEl *dai) {
  IecNode *da;
  const char *nm;
  if (!parent || !dai) return IEC_ERR_PARSE;
  nm = attr(dai, "name");
  if (!nm || !nm[0]) return IEC_ERR_PARSE;
  if (m->scl_edition >= IEC_EDITION_2 && (name_over(nm, 60) || !name_attr_ok(nm))) return IEC_ERR_PARSE;
  if (!ix_attr_ok(attr(dai, "ix"))) return IEC_ERR_PARSE;
  if (attr(dai, "valImport")) {
    int vi = 0;
    if (scl_bool_attr(attr(dai, "valImport"), &vi) != 1) return IEC_ERR_PARSE;
  }
  da = iec_node_child_named(parent, nm);
  if (!da) return IEC_ERR_PARSE;
  da = node_ix(da, attr(dai, "ix"));
  if (!da) return IEC_ERR_PARSE;
  {
    int sr = apply_saddr(m, da, attr(dai, "sAddr"));
    if (sr != IEC_OK) return sr;
  }
  /* DAI 可以改实例的 valKind。没写 Val 也要收下。 */
  if (attr(dai, "valKind")) {
    int vr = bind_vk(dai, da);
    if (vr != IEC_OK) return vr;
  }
  if (attr(dai, "valImport")) {
    int ir = bind_vi(dai, da);
    if (ir != IEC_OK) return ir;
  }
  return apply_vals(m, da, dai);
}

/* 把 SDI/DOI 下的 DAI 和嵌套 SDI 写进实例。缺节点失败，不跳过。 */
static int apply_sdi(IecModel *m, IecNode *node, XmlEl *sdi) {
  XmlEl *c;
  int rc;
  if (!node || !sdi) return IEC_ERR_PARSE;
  for (c = sdi->child; c; c = c->next) {
    if (strcmp(c->name, "DAI") == 0 || strcmp(c->name, "SDI") == 0) {
      XmlEl *o;
      const char *nm = attr(c, "name");
      const char *ix = attr(c, "ix");
      if (!nm || !nm[0]) return IEC_ERR_PARSE;
      if (m->scl_edition >= IEC_EDITION_2 && (name_over(nm, 60) || !name_attr_ok(nm))) return IEC_ERR_PARSE;
      if (!ix_attr_ok(ix)) return IEC_ERR_PARSE;
      for (o = c->next; o; o = o->next) {
        if (strcmp(o->name, "DAI") != 0 && strcmp(o->name, "SDI") != 0) continue;
        if (attr(o, "name") && strcmp(attr(o, "name"), nm) == 0 && ix_same(ix, attr(o, "ix")))
          return IEC_ERR_PARSE; /* 同层 SDI/DAI 的 name+ix 不能重复 */
      }
    }
    if (strcmp(c->name, "DAI") == 0) {
      rc = apply_dai(m, node, c);
      if (rc != IEC_OK) return rc;
    } else if (strcmp(c->name, "SDI") == 0) {
      const char *nm = attr(c, "name");
      IecNode *sub;
      if (!nm || !nm[0]) return IEC_ERR_PARSE;
      sub = iec_node_child_named(node, nm);
      if (!sub) return IEC_ERR_PARSE;
      sub = node_ix(sub, attr(c, "ix"));
      if (!sub) return IEC_ERR_PARSE;
      rc = apply_saddr(m, sub, attr(c, "sAddr")); /* SDI 的 sAddr 写到子数据对象 */
      if (rc != IEC_OK) return rc;
      rc = apply_sdi(m, sub, c);
      if (rc != IEC_OK) return rc;
    }
  }
  return IEC_OK;
}

/* 把 DOI 里的 Val 写进实例。找不到数据对象失败。
   m；ln 逻辑节点名；doi DOI 元素。 */
static int apply_doi(IecModel *m, IecNode *ln, XmlEl *doi) {
  const char *name = attr(doi, "name");
  IecNode *n;
  if (!name || !name[0]) return IEC_ERR_PARSE;
  if (m->scl_edition >= IEC_EDITION_2 && (name_over(name, 12) || !name_do_ok(name))) return IEC_ERR_PARSE;
  if (!ix_attr_ok(attr(doi, "ix"))) return IEC_ERR_PARSE;
  n = iec_node_child_named(ln, name);
  if (!n) return IEC_ERR_PARSE;
  n = node_ix(n, attr(doi, "ix"));
  if (!n) return IEC_ERR_PARSE;
  return apply_sdi(m, n, doi);
}

/* 按 LNodeType 实例化逻辑节点，名字是 prefix+class+inst。
   m；templates 类型模板；ld 逻辑设备；ln 逻辑节点名；is_ln0 非 0 表示 LN0。 */
static int build_ln(IecModel *m, XmlEl *templates, IecLd *ld, XmlEl *ln, int is_ln0) {
  const char *cls = attr(ln, "lnClass");
  const char *inst = attr(ln, "inst");
  const char *prefix = attr(ln, "prefix");
  const char *type = attr(ln, "lnType");
  char name[IEC_LN_NAME_MAX];
  XmlEl *lnt;
  XmlEl *c;
  IecNode *node;
  if (!cls || !cls[0]) return IEC_ERR_PARSE; /* LN / LN0 必须带 lnClass */
  if (is_ln0 && strcmp(cls, "LLN0") != 0) return IEC_ERR_PARSE; /* LN0 的 lnClass 必须是 LLN0 */
  if (!inst) return IEC_ERR_PARSE; /* LN / LN0 必须带 inst 属性 */
  if (is_ln0 && inst[0]) return IEC_ERR_PARSE; /* LN0 的 inst 必须为空 */
  if (!is_ln0 && !inst[0]) return IEC_ERR_PARSE; /* LN 必须带 inst */
  if (!prefix) prefix = "";
  if (is_ln0 && prefix[0]) return IEC_ERR_PARSE; /* LN0 没有 prefix */
  if (m->scl_edition >= IEC_EDITION_2) {
    const char *p;
    if (name_over(prefix, 11)) return IEC_ERR_PARSE; /* tPrefix 最长 11 */
    if (!name_prefix_ok(prefix)) return IEC_ERR_PARSE; /* tPrefix 字符 */
    if (!name_lnclass_ok(cls)) return IEC_ERR_PARSE; /* tLNClassEnum：四位大写或 LLN0 */
    if (!is_ln0) {
      if (strlen(inst) > 12) return IEC_ERR_PARSE; /* tLNInst 1 到 12 位数字 */
      for (p = inst; *p; p++)
        if (*p < '0' || *p > '9') return IEC_ERR_PARSE;
    }
  }
  {
    int nn = snprintf(name, sizeof(name), "%s%s%s", prefix, cls, inst);
    if (nn < 0 || (size_t)nn >= sizeof(name)) return IEC_ERR_PARSE;
  }
  if (iec_ld_find_ln(ld, name)) return IEC_ERR_PARSE; /* 同名逻辑节点装入失败 */
  node = iec_ln_add(m, ld, name);
  if (!node) return IEC_ERR_NOMEM;
  if (!type || !type[0]) return IEC_ERR_PARSE;
  lnt = find_id(templates, "LNodeType", type, m ? m->ident_mdl : "");
  if (!lnt) return IEC_ERR_PARSE;
  if (!attr(lnt, "lnClass") || !attr(lnt, "lnClass")[0]) return IEC_ERR_PARSE; /* LNodeType 必须带 lnClass */
  if (strcmp(attr(lnt, "lnClass"), cls) != 0) return IEC_ERR_PARSE; /* 实例 lnClass 必须与类型一致 */
  for (c = lnt->child; c; c = c->next) {
    if (strcmp(c->name, "DO") == 0) {
      XmlEl *doi = NULL, *d;
      const char *don = attr(c, "name");
      for (d = ln->child; d; d = d->next) {
        if (strcmp(d->name, "DOI") == 0 && attr(d, "name") && don && strcmp(attr(d, "name"), don) == 0 &&
            !(attr(d, "ix") && attr(d, "ix")[0])) {
          doi = d;
          break;
        }
      }
      {
        int drc = build_dotype(m, templates, node, don, attr(c, "type"), "", doi);
        IecNode *doo;
        int tr = 0;
        if (drc != IEC_OK) return drc;
        doo = don ? iec_node_child_named(node, don) : NULL;
        if (scl_bool_attr(attr(c, "transient"), &tr) < 0) return IEC_ERR_PARSE;
        if (doo) doo->transient = tr ? 1 : 0; /* LNodeType DO 的 transient 记到实例上 */
      }
    }
  }
  for (c = ln->child; c; c = c->next) {
    if (strcmp(c->name, "DOI") == 0) {
      XmlEl *o;
      const char *dn = attr(c, "name");
      int drc;
      if (!dn || !dn[0]) return IEC_ERR_PARSE;
      for (o = c->next; o; o = o->next) {
        if (strcmp(o->name, "DOI") == 0 && attr(o, "name") && strcmp(attr(o, "name"), dn) == 0)
          return IEC_ERR_PARSE; /* 同一 LN 的 DOI 名不能重复 */
      }
      drc = apply_doi(m, node, c);
      if (drc != IEC_OK) return drc;
    }
  }
  return IEC_OK;
}

/* SCL ix 选中数组元素。没写 ix 时返回原节点；写了但不是数组或越界返回 NULL。 */
static IecNode *node_ix(IecNode *n, const char *ixs) {
  uint32_t ix = 0;
  char name[16];
  int nn;
  if (!ixs) return n;
  if (!n || n->kind != IEC_KIND_ARRAY) return NULL;
  if (!ixs[0] || scl_u32(ixs, &ix) != 0) return NULL;
  nn = snprintf(name, sizeof(name), "%u", ix);
  if (nn < 0 || (size_t)nn >= sizeof(name)) return NULL;
  return iec_node_child_named(n, name);
}

/* 按 LDevice inst 找逻辑设备。空 inst 返回 NULL。 */
static IecLd *ld_by_inst(IecModel *m, const char *inst) {
  int i;
  if (!m || !inst || !inst[0]) return NULL;
  for (i = 0; i < m->nld; i++)
    if (m->lds[i].inst && strcmp(m->lds[i].inst, inst) == 0) return &m->lds[i];
  return NULL;
}

/* 把 FCDA 解析成节点指针。daName 里的点表示往下走。必须带 fc，且与叶子功能约束一致。
   ldInst 可指向同一 IED 的其它逻辑设备；ix 选数组元素。
   m；ld 逻辑设备；fcda；fc_out 写出 SCL 的 fc，容量至少 4。 */
static IecNode *find_fcda(IecModel *m, IecLd *ld, XmlEl *fcda, char *fc_out) {
  const char *cls = attr(fcda, "lnClass");
  const char *inst = attr(fcda, "lnInst");
  const char *prefix = attr(fcda, "prefix");
  const char *don = attr(fcda, "doName");
  const char *dan = attr(fcda, "daName");
  const char *fc = attr(fcda, "fc");
  const char *ldi = attr(fcda, "ldInst");
  char lnname[IEC_LN_NAME_MAX];
  char path[IEC_MMS_ITEM_MAX];
  IecNode *ln;
  IecNode *n;
  int pn;
  if (fc_out) fc_out[0] = 0;
  if (attr(fcda, "ix") && attr(fcda, "ix")[0] && !ix_attr_ok(attr(fcda, "ix"))) return NULL; /* ix 须为无符号整数 */
  if (ldi && ldi[0]) {
    IecLd *other = ld_by_inst(m, ldi);
    if (!other) return NULL; /* ldInst 对不上本 IED 的逻辑设备 */
    ld = other;
  }
  if (!cls || !fc || !fc_scl(fc)) return NULL; /* FCDA 必须带 tFCEnum */
  if (fc_out) memcpy(fc_out, fc, strlen(fc) + 1);
  if (!inst) inst = "";
  if (!prefix) prefix = "";
  if (m->scl_edition >= IEC_EDITION_2) {
    if (!name_lnclass_ok(cls) || !name_prefix_ok(prefix)) return NULL;
    if (ldi && ldi[0] && !name_ldinst_ok(ldi)) return NULL;
    if (inst[0] && !name_lninst_ok(inst)) return NULL;
    if (don && !name_fulldo_ok(don)) return NULL; /* tFullDOName */
    if (dan && dan[0] && !name_fullattr_ok(dan)) return NULL; /* tFullAttributeName */
  }
  pn = snprintf(lnname, sizeof(lnname), "%s%s%s", prefix, cls, inst);
  if (pn < 0 || (size_t)pn >= sizeof(lnname)) return NULL;
  ln = iec_ld_find_ln(ld, lnname);
  if (!ln || !don) return NULL;
  if (dan && dan[0]) pn = snprintf(path, sizeof(path), "%s.%s", don, dan);
  else pn = snprintf(path, sizeof(path), "%s", don);
  if (pn < 0 || (size_t)pn >= sizeof(path)) return NULL;
  n = walk_full_name(ln, path);
  if (!n) return NULL;
  n = node_ix(n, attr(fcda, "ix"));
  if (!n) return NULL;
  if (n->fc[0] && strcmp(n->fc, fc) != 0) return NULL;
  return n;
}

/* 读 SCL 布尔，缺省用 def。非法文本返回 -1。 */
static int scl_bool_def(const char *s, int def, int *on) {
  int v = def;
  int h;
  if (!on) return -1;
  h = scl_bool_attr(s, &v);
  if (h < 0) return -1;
  *on = h ? v : def;
  return 0;
}

/* 读取 TrgOps。没写 TrgOps 时仍按数据变化和品质变化。写了则按 schema 缺省：gi 为 true，其余 false。
   非法布尔返回 PARSE。rc 报告或日志控制块；out 写出。 */
static int parse_trg(XmlEl *rc, uint8_t *out) {
  XmlEl *t;
  uint8_t v = 0;
  int on = 0;
  if (!rc || !out) return IEC_ERR_PARSE;
  if (xml_at_most(rc, "TrgOps", 1) != IEC_OK) return IEC_ERR_PARSE; /* TrgOps 至多一次 */
  t = child_named(rc, "TrgOps");
  if (!t) {
    *out = (uint8_t)(IEC_TRG_DCHG | IEC_TRG_QCHG);
    return IEC_OK;
  }
  if (scl_bool_def(attr(t, "dchg"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_TRG_DCHG;
  if (scl_bool_def(attr(t, "qchg"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_TRG_QCHG;
  if (scl_bool_def(attr(t, "dupd"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_TRG_DUPD;
  if (scl_bool_def(attr(t, "period"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_TRG_INTEGRITY;
  if (scl_bool_def(attr(t, "gi"), 1, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_TRG_GI;
  *out = v;
  return IEC_OK;
}

/* 读取 OptFields。报告控制块必须带 OptFields。schema 缺省 bufOvfl 为 true，其余 false。
   rc 报告控制块元素；out 写出。 */
static int parse_opt(XmlEl *rc, uint16_t *out) {
  XmlEl *o;
  uint16_t v = 0;
  int on = 0;
  if (!rc || !out) return IEC_ERR_PARSE;
  if (xml_at_most(rc, "OptFields", 1) != IEC_OK) return IEC_ERR_PARSE; /* OptFields 只能有一个 */
  o = child_named(rc, "OptFields");
  if (!o) return IEC_ERR_PARSE;
  if (scl_bool_def(attr(o, "seqNum"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_RPT_SEQ;
  if (scl_bool_def(attr(o, "timeStamp"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_RPT_TIME;
  if (scl_bool_def(attr(o, "reasonCode"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_RPT_REASON;
  if (scl_bool_def(attr(o, "dataSet"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_RPT_DATASET;
  if (scl_bool_def(attr(o, "dataRef"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_RPT_DATAREF;
  if (scl_bool_def(attr(o, "bufOvfl"), 1, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_RPT_BUFOVFL;
  if (scl_bool_def(attr(o, "entryID"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_RPT_ENTRYID;
  if (scl_bool_def(attr(o, "configRef"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_RPT_CONFREV;
  if (scl_bool_def(attr(o, "segmentation"), 0, &on) != 0) return IEC_ERR_PARSE;
  if (on) v |= IEC_RPT_SEGMENT;
  *out = v;
  return IEC_OK;
}

/* 同一 LN 下按名字找数据集。datSet 不能绑到别的 LN 上的同名数据集。 */
static IecDataSet *ds_on_ln(IecModel *m, IecNode *ln, const char *name) {
  int i;
  if (!m || !ln || !name || !name[0]) return NULL;
  for (i = 0; i < m->nset; i++) {
    IecDataSet *ds = m->sets[i];
    if (ds && ds->ln == ln && ds->name && strcmp(ds->name, name) == 0) return ds;
  }
  return NULL;
}

/* 展开 ReportControl。max 大于 1 时实例名和 RptID 带两位序号。
   m；ld 逻辑设备；ln 逻辑节点名；rc 报告控制块元素。 */
static int add_reports(IecModel *m, IecLd *ld, IecNode *ln, XmlEl *rc) {
  const char *name = attr(rc, "name");
  const char *dsname = attr(rc, "datSet");
  const char *buffered = attr(rc, "buffered");
  const char *rptid = attr(rc, "rptID");
  XmlEl *en = child_named(rc, "RptEnabled");
  int max = 1;
  int buffered_f = 0;
  int i;
  IecDataSet *ds;
  if (!name || !name[0] || !ln) return IEC_ERR_PARSE;
  if (xml_at_most(rc, "RptEnabled", 1) != IEC_OK) return IEC_ERR_PARSE; /* RptEnabled 至多一次 */
  if (m->scl_edition >= IEC_EDITION_2 && strlen(name) > 32) return IEC_ERR_PARSE; /* tCBName */
  if (rptid && rptid[0] && !msg_id_ok(rptid)) return IEC_ERR_PARSE; /* tMessageID */
  {
    int k;
    for (k = 0; k < m->nrcb; k++) {
      const char *rn = m->rcbs[k].name;
      size_t nl;
      if (m->rcbs[k].ln != ln || !rn) continue;
      if (strcmp(rn, name) == 0) return IEC_ERR_PARSE;
      nl = strlen(name);
      if (strncmp(rn, name, nl) == 0 && rn[nl] >= '0' && rn[nl] <= '9') return IEC_ERR_PARSE;
    }
  }
  {
    const char *ix = attr(rc, "indexed");
    int indexed = 1;
    if (ix) {
      int hv = scl_bool_attr(ix, &indexed);
      if (hv != 1) return IEC_ERR_PARSE;
    }
    if (!indexed && en && attr(en, "max")) {
      uint32_t mx = 0;
      if (scl_u32(attr(en, "max"), &mx) != 0 || mx != 1) return IEC_ERR_PARSE; /* indexed=false 只能一个实例 */
    }
  }
  if (en && attr(en, "max")) {
    uint32_t mx = 0;
    if (scl_u32(attr(en, "max"), &mx) != 0 || mx < 1) return IEC_ERR_PARSE;
    max = (int)mx;
  }
  if (max > 256) return IEC_ERR_PARSE; /* RptEnabled max 超出 256 不能静默截断 */
  if (buffered) {
    int hv = scl_bool_attr(buffered, &buffered_f);
    if (hv != 1) return IEC_ERR_PARSE;
  }
  ds = dsname && dsname[0] ? ds_on_ln(m, ln, dsname) : NULL;
  if (dsname && dsname[0] && !ds) return IEC_ERR_PARSE; /* datSet 必须是本 LN 的数据集 */
  for (i = 1; i <= max; i++) {
    IecRcb *arr = (IecRcb *)realloc(m->rcbs, (size_t)(m->nrcb + 1) * sizeof(IecRcb));
    IecRcb *r;
    if (!arr) return IEC_ERR_NOMEM;
    m->rcbs = arr;
    r = &m->rcbs[m->nrcb++];
    memset(r, 0, sizeof(*r));
    {
      char iname[IEC_MMS_ITEM_MAX];
      int nn;
      if (max > 1 && max <= 99) nn = snprintf(iname, sizeof(iname), "%s%02d", name, i);
      else if (max > 99) nn = snprintf(iname, sizeof(iname), "%s%d", name, i);
      else nn = snprintf(iname, sizeof(iname), "%s", name);
      if (nn < 0 || (size_t)nn >= sizeof(iname)) return IEC_ERR_PARSE;
      r->name = iec_arena_str(m, iname);
      if (!r->name) return IEC_ERR_NOMEM;
      {
        int rn;
        if (rptid && rptid[0] && max == 1) rn = snprintf(r->rpt_id, sizeof(r->rpt_id), "%s", rptid);
        else if (rptid && rptid[0] && max > 1 && max <= 99) rn = snprintf(r->rpt_id, sizeof(r->rpt_id), "%s%02d", rptid, i);
        else if (rptid && rptid[0] && max > 99) rn = snprintf(r->rpt_id, sizeof(r->rpt_id), "%s%d", rptid, i);
        else if (iec_cb_obj_ref(ld, ln, buffered_f ? "BR" : "RP", iname, r->rpt_id, sizeof(r->rpt_id)) != 0)
          return IEC_ERR_PARSE; /* 缺省 RptID 写成 8-1 控制块引用 domain/LN$BR|RP$name */
        else
          rn = (int)strlen(r->rpt_id);
        if (rn < 0 || !r->rpt_id[0] || (size_t)rn > 129) return IEC_ERR_PARSE; /* RptID 最长 129 */
      }
    }
    r->buffered = buffered_f;
    r->ds = ds;
    r->ln = ln;
    if (parse_trg(rc, &r->trg) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_opt(rc, &r->opt) != IEC_OK) return IEC_ERR_PARSE;
    if (!buffered_f) r->opt = (uint16_t)(r->opt & (uint16_t)~(IEC_RPT_BUFOVFL | IEC_RPT_ENTRYID)); /* URCB 没有 BufOvfl/EntryID */
    if (attr(rc, "bufTime") && scl_u32(attr(rc, "bufTime"), &r->buf_ms) != 0) return IEC_ERR_PARSE;
    if (attr(rc, "intgPd") && scl_u32(attr(rc, "intgPd"), &r->intg_ms) != 0) return IEC_ERR_PARSE;
    if (!attr(rc, "confRev") || scl_u32(attr(rc, "confRev"), &r->conf_rev) != 0 || r->conf_rev < 1)
      return IEC_ERR_PARSE;
    if (buffered_f)
      r->buf_cap = 256; /* BRCB 缓冲槽固定 256；maxBuf 限制的是实例个数 */
    else
      r->buf_cap = 1;
    r->slot = (IecRptSlot *)calloc((size_t)r->buf_cap, sizeof(IecRptSlot));
    if (!r->slot) return IEC_ERR_NOMEM;
    {
      char *clients = NULL;
      int crc = bind_clients(m, en, &clients);
      if (crc != IEC_OK) return crc;
      r->clients = clients; /* RptEnabled/ClientLN，没写则为空 */
    }
  }
  m->n_rpt_cb++;
  return IEC_OK;
}

/* 建立 GOOSE 控制块，缺省组播地址 01-0C-CD-01-00-00。
   m；ld 逻辑设备；ln 逻辑节点名；g GOOSE 控制块。 */
static int add_gse(IecModel *m, IecLd *ld, IecNode *ln, XmlEl *g) {
  IecGse *arr;
  IecGse *s;
  const char *name = attr(g, "name");
  const char *dsname = attr(g, "datSet");
  if (!name || !name[0] || !ln) return IEC_ERR_PARSE;
  if (m->scl_edition >= IEC_EDITION_2 && strlen(name) > 32) return IEC_ERR_PARSE; /* tCBName */
  {
    int k;
    for (k = 0; k < m->ngse; k++)
      if (m->gses[k].ln == ln && m->gses[k].name && strcmp(m->gses[k].name, name) == 0) return IEC_ERR_PARSE;
  }
  arr = (IecGse *)realloc(m->gses, (size_t)(m->ngse + 1) * sizeof(IecGse));
  if (!arr) return IEC_ERR_NOMEM;
  m->gses = arr;
  s = &m->gses[m->ngse++];
  memset(s, 0, sizeof(*s));
  s->name = iec_arena_str(m, name);
  if (!s->name) return IEC_ERR_NOMEM;
  s->ld = ld;
  s->ln = ln;
  s->ds = dsname && dsname[0] ? ds_on_ln(m, ln, dsname) : NULL;
  if (dsname && dsname[0] && !s->ds) return IEC_ERR_PARSE; /* datSet 必须是本 LN 的数据集 */
  s->go_ena = s->ds ? 1 : 0; /* 没有 DatSet 时不能发布 */
  if (!attr(g, "appID") || !msg_id_ok(attr(g, "appID")) ||
      scl_copy(s->go_id, sizeof(s->go_id), attr(g, "appID")) != 0 || !s->go_id[0])
    return IEC_ERR_PARSE; /* GSEControl 必须带 tMessageID 的 appID */
  if (!attr(g, "confRev") || scl_u32(attr(g, "confRev"), &s->conf_rev) != 0 || s->conf_rev < 1) return IEC_ERR_PARSE;
  if (child_named(g, "Protocol")) return IEC_ERR_PARSE; /* R-GOOSE 不在本库 */
  {
    const char *se = attr(g, "securityEnable");
    if (se && se[0] && strcmp(se, "None") != 0) return IEC_ERR_PARSE; /* GOOSE 签名不在本库 */
  }
  {
    const char *typ = attr(g, "type");
    const char *fo = attr(g, "fixedOffs");
    if (typ && typ[0] && strcmp(typ, "GOOSE") != 0) return IEC_ERR_PARSE; /* 只装 GOOSE，不装 GSSE */
    if (fo) {
      int fv = 0;
      if (scl_bool_attr(fo, &fv) != 1) return IEC_ERR_PARSE;
      s->fixed_len = fv ? 1 : -1;
    }
  }
  s->appid = 1;
  s->tal_ms = 2000;
  s->t0_ms = 1000;
  s->t1_ms = 10;
  s->interval = s->t0_ms;
  s->nds_com = s->ds ? 0 : 1;
  s->mac[0] = 0x01; s->mac[1] = 0x0c; s->mac[2] = 0xcd; s->mac[3] = 0x01;
  {
    unsigned idx = (unsigned)(m->ngse - 1); /* 没写 Communication 时按序号错开缺省组播 MAC */
    s->mac[4] = (uint8_t)(idx >> 8);
    s->mac[5] = (uint8_t)idx;
  }
  s->src[5] = 1;
  return bind_ied_names(m, g, &s->ied_names);
}

/* 建立采样值控制块，缺省组播地址 01-0C-CD-04-00-00。
   m；ld 逻辑设备；ln 逻辑节点名；g GOOSE 控制块。 */
static int add_sv(IecModel *m, IecLd *ld, IecNode *ln, XmlEl *g) {
  IecSvCb *arr;
  IecSvCb *s;
  const char *name = attr(g, "name");
  const char *dsname = attr(g, "datSet");
  if (!name || !name[0] || !ln) return IEC_ERR_PARSE;
  if (m->scl_edition >= IEC_EDITION_2 && strlen(name) > 32) return IEC_ERR_PARSE; /* tCBName */
  {
    int k;
    for (k = 0; k < m->nsv; k++)
      if (m->svs[k].ln == ln && m->svs[k].name && strcmp(m->svs[k].name, name) == 0) return IEC_ERR_PARSE;
  }
  arr = (IecSvCb *)realloc(m->svs, (size_t)(m->nsv + 1) * sizeof(IecSvCb));
  if (!arr) return IEC_ERR_NOMEM;
  m->svs = arr;
  s = &m->svs[m->nsv++];
  memset(s, 0, sizeof(*s));
  s->name = iec_arena_str(m, name);
  if (!s->name) return IEC_ERR_NOMEM;
  s->ld = ld;
  s->ln = ln;
  {
    const char *mc = attr(g, "multicast");
    int mv = 1;
    if (mc && scl_bool_attr(mc, &mv) != 1) return IEC_ERR_PARSE;
    s->uni = mv ? 0 : 1;
  }
  s->ds = dsname && dsname[0] ? ds_on_ln(m, ln, dsname) : NULL;
  if (dsname && dsname[0] && !s->ds) return IEC_ERR_PARSE; /* datSet 必须是本 LN 的数据集 */
  s->sv_ena = s->ds ? 1 : 0; /* 没有 DatSet 时不能发布 */
  if (!attr(g, "smvID") || !msg_id_ok(attr(g, "smvID")) ||
      scl_copy(s->sv_id, sizeof(s->sv_id), attr(g, "smvID")) != 0 || !s->sv_id[0])
    return IEC_ERR_PARSE; /* SampledValueControl 必须带 tMessageID 的 smvID */
  if (!attr(g, "confRev") || scl_u32(attr(g, "confRev"), &s->conf_rev) != 0 || s->conf_rev < 1) return IEC_ERR_PARSE;
  if (child_named(g, "Protocol")) return IEC_ERR_PARSE; /* R-SV 不在本库 */
  {
    const char *se = attr(g, "securityEnable");
    if (se && se[0] && strcmp(se, "None") != 0) return IEC_ERR_PARSE; /* SV 签名不在本库 */
  }
  {
    uint32_t rate = 0;
    if (!attr(g, "smpRate") || scl_u32(attr(g, "smpRate"), &rate) != 0 || !rate || rate > 65535u) return IEC_ERR_PARSE; /* smpRate 不能是 0 */
    s->smp_rate = (uint16_t)rate;
  }
  if (attr(g, "smpMod")) {
    const char *mod = attr(g, "smpMod");
    if (strcmp(mod, "SmpPerPeriod") == 0) s->smp_mod = 0;
    else if (strcmp(mod, "SmpPerSec") == 0) s->smp_mod = 1;
    else if (strcmp(mod, "SecPerSmp") == 0) s->smp_mod = 2;
    else return IEC_ERR_PARSE; /* smpMod 必须是 schema 枚举名 */
  } else
    s->smp_mod = 0;
  {
    uint32_t nas = 0;
    if (!attr(g, "nofASDU") || scl_u32(attr(g, "nofASDU"), &nas) != 0) return IEC_ERR_PARSE;
    if (nas < 1 || nas > 255) return IEC_ERR_PARSE; /* nofASDU 超出 1..255 不能截断 */
    s->no_asdu = (uint8_t)nas;
  }
  s->opt = (uint8_t)IEC_SVOPT_DEFAULT;
  {
    XmlEl *so;
    if (xml_at_most(g, "SmvOpts", 1) != IEC_OK) return IEC_ERR_PARSE; /* SmvOpts 只能有一个 */
    so = child_named(g, "SmvOpts");
    uint8_t opt = 0;
    int bv = 0;
    int hv;
    int ed1 = m->scl_edition == IEC_EDITION_1;
    XmlAttr *at;
    if (!so) return IEC_ERR_PARSE; /* SampledValueControl 必须带 SmvOpts */
    for (at = so->attr; at; at = at->next) {
      if (!at->k || strcmp(at->k, "xmlns") == 0) continue;
      if (strcmp(at->k, "refreshTime") && strcmp(at->k, "sampleSynchronized") && strcmp(at->k, "sampleRate") &&
          strcmp(at->k, "dataSet") && strcmp(at->k, "dataRef") && strcmp(at->k, "security") &&
          strcmp(at->k, "timestamp") && strcmp(at->k, "synchSourceId") && strcmp(at->k, "sampleMode"))
        return IEC_ERR_PARSE; /* SmvOpts 未知属性 */
    }
    hv = scl_bool_attr(attr(so, "refreshTime"), &bv);
    if (hv < 0) return IEC_ERR_PARSE;
    if (hv && bv) opt |= (uint8_t)IEC_SVOPT_REFRTM;
    hv = scl_bool_attr(attr(so, "timestamp"), &bv); /* 已弃用，true 仍当 refrTm */
    if (hv < 0) return IEC_ERR_PARSE;
    if (hv && bv) opt |= (uint8_t)IEC_SVOPT_REFRTM;
    hv = scl_bool_attr(attr(so, "sampleSynchronized"), &bv);
    if (hv < 0) return IEC_ERR_PARSE;
    if (ed1) {
      if (hv && bv) opt |= (uint8_t)IEC_SVOPT_SMPSYN; /* 2003 缺省 false */
    } else {
      if (hv && !bv) return IEC_ERR_PARSE; /* 2007 起 sampleSynchronized 固定 true */
      opt |= (uint8_t)IEC_SVOPT_SMPSYN; /* 没写也按 schema 固定 true */
    }
    hv = scl_bool_attr(attr(so, "sampleRate"), &bv);
    if (hv < 0) return IEC_ERR_PARSE;
    if (hv && bv) opt |= (uint8_t)IEC_SVOPT_SMPRATE;
    hv = scl_bool_attr(attr(so, "dataSet"), &bv);
    if (hv < 0) return IEC_ERR_PARSE;
    if (hv && bv) opt |= (uint8_t)IEC_SVOPT_DATSET;
    hv = scl_bool_attr(attr(so, "dataRef"), &bv); /* Ed1 用 dataRef */
    if (hv < 0) return IEC_ERR_PARSE;
    if (hv && bv) opt |= (uint8_t)IEC_SVOPT_DATSET;
    hv = scl_bool_attr(attr(so, "sampleMode"), &bv);
    if (hv < 0) return IEC_ERR_PARSE;
    if (hv && bv) opt |= (uint8_t)IEC_SVOPT_SMPMOD;
    hv = scl_bool_attr(attr(so, "security"), &bv);
    if (hv < 0) return IEC_ERR_PARSE;
    if (hv && bv) return IEC_ERR_PARSE; /* SV 签名不在本库 */
    hv = scl_bool_attr(attr(so, "synchSourceId"), &bv);
    if (hv < 0) return IEC_ERR_PARSE;
    if (hv && bv) {
      if (!iec_edition_has(m->scl_edition, IEC_FEAT_SV_GMID)) return IEC_ERR_PARSE;
      opt |= (uint8_t)IEC_SVOPT_GMID;
    }
    s->opt = opt; /* 写了 SmvOpts 就按文件 */
  }
  s->appid = 0x4000;
  s->mac[0] = 0x01; s->mac[1] = 0x0c; s->mac[2] = 0xcd; s->mac[3] = 0x04;
  {
    unsigned idx = (unsigned)(m->nsv - 1); /* 没写 Communication 时按序号错开缺省组播 MAC */
    s->mac[4] = (uint8_t)(idx >> 8);
    s->mac[5] = (uint8_t)idx;
  }
  s->src[4] = (uint8_t)((m->nsv - 1) >> 8);
  s->src[5] = (uint8_t)(m->nsv); /* 源 MAC 末字节从 1 起，多路采样值互不相同 */
  /* USVCB：目的 MAC 必须是单播；没有 SCL Address 时用本源地址并清组播位。Ethertype 仍是 0x88BA。 */
  if (s->uni) {
    memcpy(s->mac, s->src, 6);
    s->mac[0] = (uint8_t)(s->mac[0] & (uint8_t)~0x01u);
  }
  return bind_ied_names(m, g, &s->ied_names);
}

/* 日志控制块。LogEna 后数据集变化写入 logName 对应的日志。
   m；ld 逻辑设备；ln 逻辑节点名；g GOOSE 控制块。 */
static int add_lcb(IecModel *m, IecLd *ld, IecNode *ln, XmlEl *g) {
  IecLcb *arr;
  IecLcb *s;
  const char *name = attr(g, "name");
  const char *dsname = attr(g, "datSet");
  const char *logn = attr(g, "logName");
  const char *ena = attr(g, "logEna");
  if (!name || !name[0] || !ln) return IEC_ERR_PARSE;
  if (m->scl_edition >= IEC_EDITION_2 && strlen(name) > 32) return IEC_ERR_PARSE; /* tCBName */
  {
    int k;
    for (k = 0; k < m->nlcb; k++)
      if (m->lcbs[k].ln == ln && m->lcbs[k].name && strcmp(m->lcbs[k].name, name) == 0) return IEC_ERR_PARSE;
  }
  arr = (IecLcb *)realloc(m->lcbs, (size_t)(m->nlcb + 1) * sizeof(IecLcb));
  if (!arr) return IEC_ERR_NOMEM;
  m->lcbs = arr;
  s = &m->lcbs[m->nlcb++];
  memset(s, 0, sizeof(*s));
  s->name = iec_arena_str(m, name);
  if (!s->name) return IEC_ERR_NOMEM;
  s->ld = ld;
  s->ln = ln;
  s->ds = dsname && dsname[0] ? ds_on_ln(m, ln, dsname) : NULL;
  if (dsname && dsname[0] && !s->ds) return IEC_ERR_PARSE; /* datSet 必须是本 LN 的数据集 */
  if (!logn || !logn[0]) return IEC_ERR_PARSE; /* LogControl 必须带 logName */
  if (m->scl_edition >= IEC_EDITION_2 && strlen(logn) > 32) return IEC_ERR_PARSE; /* tLogName */
  if (scl_copy(s->log_ref, sizeof(s->log_ref), logn) != 0 || !s->log_ref[0]) return IEC_ERR_PARSE;
  s->log_ld = ld;
  s->log_ln = ln;
  {
    int ev = 1;
    if (ena && scl_bool_attr(ena, &ev) != 1) return IEC_ERR_PARSE;
    s->log_ena = (ev && s->ds && s->log_ref[0]) ? 1 : 0; /* 没有 DatSet 或 LogRef 时不能记日志 */
  }
  if (parse_trg(g, &s->trg) != IEC_OK) return IEC_ERR_PARSE;
  if (attr(g, "intgPd") && scl_u32(attr(g, "intgPd"), &s->intg_ms) != 0) return IEC_ERR_PARSE;
  if (attr(g, "bufTime") && scl_u32(attr(g, "bufTime"), &s->buf_ms) != 0) return IEC_ERR_PARSE;
  {
    int rv = 1; /* schema 缺省 reasonCode=true */
    if (attr(g, "reasonCode") && scl_bool_attr(attr(g, "reasonCode"), &rv) != 1) return IEC_ERR_PARSE;
    if (rv) s->opt |= 0x01; /* 日志可选字段：带触发原因 */
  }
  {
    const char *ldi = attr(g, "ldInst");
    const char *pre = attr(g, "prefix");
    const char *cls = attr(g, "lnClass");
    const char *lni = attr(g, "lnInst");
    if (m->scl_edition >= IEC_EDITION_2) {
      if (ldi && ldi[0] && !name_ldinst_ok(ldi)) return IEC_ERR_PARSE;
      if (pre && !name_prefix_ok(pre)) return IEC_ERR_PARSE;
      if (cls && cls[0] && !name_lnclass_ok(cls)) return IEC_ERR_PARSE;
      if (lni && lni[0] && !name_lninst_ok(lni)) return IEC_ERR_PARSE;
    }
    if (ldi && ldi[0] && scl_copy(s->log_ldinst, sizeof(s->log_ldinst), ldi) != 0) return IEC_ERR_PARSE;
    if (pre && scl_copy(s->log_prefix, sizeof(s->log_prefix), pre) != 0) return IEC_ERR_PARSE;
    if (cls && cls[0] && scl_copy(s->log_lnclass, sizeof(s->log_lnclass), cls) != 0) return IEC_ERR_PARSE;
    if (lni && lni[0] && scl_copy(s->log_lninst, sizeof(s->log_lninst), lni) != 0) return IEC_ERR_PARSE;
  }
  return IEC_OK;
}

/* 全部逻辑设备装完后，按 LogControl 的 ldInst/lnClass 把日志挂到目标 LN。
   没写这些属性时仍用控制块自己的 LD/LN。 */
static int bind_lcb_logs(IecModel *m) {
  int i;
  if (!m) return IEC_ERR_ARG;
  for (i = 0; i < m->nlcb; i++) {
    IecLcb *s = &m->lcbs[i];
    IecLd *ld = s->ld;
    IecNode *ln = s->ln;
    int di;
    if (s->log_ldinst[0]) {
      ld = NULL;
      for (di = 0; di < m->nld; di++)
        if (m->lds[di].inst && strcmp(m->lds[di].inst, s->log_ldinst) == 0) ld = &m->lds[di];
      if (!ld) return IEC_ERR_PARSE; /* ldInst 对不上本 IED 的逻辑设备 */
    }
    if (s->log_lnclass[0] || s->log_prefix[0] || s->log_lninst[0]) {
      char nm[IEC_LN_NAME_MAX];
      const char *cls = s->log_lnclass[0] ? s->log_lnclass : "LLN0";
      int nn = snprintf(nm, sizeof(nm), "%s%s%s", s->log_prefix, cls, s->log_lninst);
      if (nn < 0 || (size_t)nn >= sizeof(nm)) return IEC_ERR_PARSE;
      ln = iec_ld_find_ln(ld, nm);
      if (!ln) return IEC_ERR_PARSE; /* 目标逻辑节点不存在 */
    } else if (s->log_ldinst[0] && ld) {
      ln = iec_ld_find_ln(ld, "LLN0");
      if (!ln) return IEC_ERR_PARSE;
    }
    s->log_ld = ld;
    s->log_ln = ln;
    if (iec_log_ensure_ld(m, s->log_ld, s->log_ln, s->log_ref) != IEC_OK) return IEC_ERR_NOMEM;
  }
  return IEC_OK;
}

/* 把一个带 ctlModel 的数据对象登记成控制对象。path 是 domain/LN.DO 或更深的 SDO。
   m；d 数据对象；path 对象引用。 */
static int scan_ctl_one(IecModel *m, IecNode *d, const char *path) {
  IecNode *cm = iec_node_child_named(d, "ctlModel");
  IecCtl *arr;
  IecCtl *c;
  if (!cm) return IEC_OK;
  arr = (IecCtl *)realloc(m->ctls, (size_t)(m->nctl + 1) * sizeof(IecCtl));
  if (!arr) return IEC_ERR_NOMEM;
  m->ctls = arr;
  c = &m->ctls[m->nctl++];
  memset(c, 0, sizeof(*c));
  c->do_node = d;
  c->ctl_model = cm;
  c->st_val = iec_node_child_named(d, "stVal");
  c->ref = iec_arena_str(m, path);
  if (!c->ref) return IEC_ERR_NOMEM;
  c->sbo_ms = 30000;
  {
    IecNode *to = iec_node_child_named(d, "sboTimeout");
    if (to) {
      int ms = to->kind == IEC_KIND_UINT ? (int)to->u32 : to->i32;
      if (ms > 0) c->sbo_ms = ms;
    }
  }
  {
    IecNode *sc = iec_node_child_named(d, "sboClass");
    int v = 0;
    if (sc) {
      if (sc->kind == IEC_KIND_UINT) v = (int)sc->u32;
      else v = sc->i32;
      c->sbo_many = v == 1 ? 1 : 0; /* 1 = operate-many，执行后不解除选择 */
    }
  }
  {
    IecNode *ot = iec_node_child_named(d, "operTimeout");
    if (ot) {
      int ms = ot->kind == IEC_KIND_UINT ? (int)ot->u32 : ot->i32;
      if (ms > 0) c->oper_ms = ms;
    }
  }
  return IEC_OK;
}

/* 递归扫描 DO 及其 SDO。Oper 这类控制结构不再往下找。
   m；d 当前节点；path 当前对象引用。 */
static int scan_ctl_tree(IecModel *m, IecNode *d, const char *path) {
  IecNode *c;
  int rc;
  if (!d || !d->name) return IEC_OK;
  if (strcmp(d->name, "Oper") == 0 || strcmp(d->name, "SBOw") == 0 || strcmp(d->name, "Cancel") == 0 ||
      strcmp(d->name, "SBO") == 0)
    return IEC_OK;
  rc = scan_ctl_one(m, d, path);
  if (rc != IEC_OK) return rc;
  for (c = d->child; c; c = c->next) {
    char sub[IEC_OBJREF_MAX];
    int n;
    if (c->kind != IEC_KIND_STRUCT || !c->name) continue;
    n = snprintf(sub, sizeof(sub), "%s.%s", path, c->name);
    if (n < 0 || (size_t)n >= sizeof(sub)) return IEC_ERR_PARSE;
    rc = scan_ctl_tree(m, c, sub);
    if (rc != IEC_OK) return rc;
  }
  return IEC_OK;
}

/* 每个带 ctlModel 的数据对象登记成一个控制对象，含嵌套 SDO。
   m。 */
static int scan_controls(IecModel *m) {
  int i;
  for (i = 0; i < m->nld; i++) {
    IecNode *ln;
    for (ln = m->lds[i].lns; ln; ln = ln->next) {
      IecNode *d;
      for (d = ln->child; d; d = d->next) {
        char path[IEC_OBJREF_MAX];
        int rn, rc;
        rn = snprintf(path, sizeof(path), "%s/%s.%s", m->lds[i].domain, ln->name ? ln->name : "",
                      d->name ? d->name : "");
        if (rn < 0 || (size_t)rn >= sizeof(path)) return IEC_ERR_PARSE;
        rc = scan_ctl_tree(m, d, path);
        if (rc != IEC_OK) return rc;
      }
    }
  }
  return IEC_OK;
}

/* 从十六进制文本读 VLAN-ID。schema 写成三位大写十六进制，值仍是 0～4095。 */
static int scl_vlan_id(const char *text, uint16_t *out) {
  char *end = NULL;
  unsigned long v;
  int i;
  if (!text || !out || strlen(text) != 3) return -1;
  for (i = 0; i < 3; i++) {
    char c = text[i];
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) return -1;
  }
  v = strtoul(text, &end, 16);
  if (!end || *end || v > 4095ul) return -1;
  *out = (uint16_t)v;
  return 0;
}

/* tPTypeEnum：预定义名，或扩展名 [A-Z][0-9A-Za-z\-]*。 */
static int scl_p_type_ok(const char *t, int phys) {
  static const char *const addr[] = {
      "IP",           "IP-SUBNET",      "IP-GATEWAY",     "OSI-NSAP",         "OSI-TSEL",
      "OSI-SSEL",     "OSI-PSEL",       "OSI-AP-Title",   "OSI-AP-Invoke",    "OSI-AE-Qualifier",
      "OSI-AE-Invoke","MAC-Address",    "APPID",          "VLAN-PRIORITY",    "VLAN-ID",
      "SNTP-Port",    "MMS-Port",       "DNSName",        "IPv6FlowLabel",    "IPv6ClassOfTraffic",
      "C37-118-IP-Port", "IP-UDP-PORT", "IP-TCP-PORT",    "IPv6",             "IPv6-SUBNET",
      "IPv6-GATEWAY", "IPv6-IGMPv3Src", "IP-IGMPv3Src",   "IP-ClassOfTraffic"};
  static const char *const phy[] = {"Type", "Plug", "Cable", "Port"};
  int i, n;
  const char *const *tab;
  if (!t || !t[0]) return 0;
  tab = phys ? phy : addr;
  n = phys ? 4 : (int)(sizeof(addr) / sizeof(addr[0]));
  for (i = 0; i < n; i++)
    if (strcmp(t, tab[i]) == 0) return 1;
  if (t[0] < 'A' || t[0] > 'Z') return 0;
  for (i = 1; t[i]; i++) {
    char c = t[i];
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-'))
      return 0;
  }
  return 1;
}

/* 大写十六进制，长度在 minn～maxn，even 非 0 时还要是偶数个字符。 */
static int scl_p_hex_af(const char *s, size_t minn, size_t maxn, int even) {
  size_t n = 0;
  if (!s || !s[0]) return 0;
  for (; s[n]; n++) {
    char c = s[n];
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) return 0;
  }
  if (n < minn || n > maxn) return 0;
  if (even && (n & 1u)) return 0;
  return 1;
}

/* MAC-Address：17 字符，大写十六进制，横杠分隔。 */
static int scl_p_mac_ok(const char *s) {
  int i;
  if (!s || strlen(s) != 17) return 0;
  for (i = 0; i < 17; i++) {
    if ((i % 3) == 2) {
      if (s[i] != '-') return 0;
    } else if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'A' && s[i] <= 'F')))
      return 0;
  }
  return 1;
}

/* 只含数字，长度 1～maxn。 */
static int scl_p_digits(const char *s, size_t maxn) {
  size_t n = 0;
  if (!s || !s[0]) return 0;
  for (; s[n]; n++)
    if (s[n] < '0' || s[n] > '9') return 0;
  return n >= 1 && n <= maxn;
}

/* tP_Port：0，或不带前导 0 的 1～65535。 */
static int scl_p_port_text(const char *s, uint16_t *out, uint16_t minv) {
  size_t n, i;
  uint32_t v = 0;
  if (!s || !out || !s[0]) return -1;
  n = strlen(s);
  if (s[0] == '0' && n > 1) return -1;
  for (i = 0; i < n; i++)
    if (s[i] < '0' || s[i] > '9') return -1;
  if (scl_u32(s, &v) != 0 || v > 65535u || v < (uint32_t)minv) return -1;
  *out = (uint16_t)v;
  return 0;
}

/* DNSName：非空且没有空白。 */
static int scl_p_dns_ok(const char *s) {
  size_t i;
  if (!s || !s[0]) return 0;
  for (i = 0; s[i]; i++)
    if (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n') return 0;
  return 1;
}

/* IPv6FlowLabel：1～5 位十六进制。 */
static int scl_p_flow_ok(const char *s) {
  size_t n = 0;
  if (!s || !s[0]) return 0;
  for (; s[n]; n++) {
    char c = s[n];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return 0;
  }
  return n >= 1 && n <= 5;
}

/* 0～255，不允许前导 0。 */
static int scl_p_u8_text(const char *s) {
  uint32_t v = 0;
  size_t n;
  if (!s || !s[0]) return 0;
  n = strlen(s);
  if (s[0] == '0' && n > 1) return 0;
  if (scl_u32(s, &v) != 0 || v > 255u) return 0;
  return 1;
}

/* 已知 P 类型的文本必须守 schema。扩展类型的值不核对。
   type P@type；text P 文本。 */
static int scl_p_value_ok(const char *type, const char *text) {
  uint16_t port = 0;
  uint16_t vlan = 0;
  char dummy[64];
  if (!type || !text || !text[0]) return IEC_ERR_PARSE;
  if (strcmp(type, "MAC-Address") == 0) return scl_p_mac_ok(text) ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "APPID") == 0) return (strlen(text) == 4 && scl_p_hex_af(text, 4, 4, 0)) ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "VLAN-ID") == 0 || strcmp(type, "VLAN-OUTER") == 0)
    return scl_vlan_id(text, &vlan) == 0 ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "VLAN-PRIORITY") == 0)
    return (text[0] >= '0' && text[0] <= '7' && text[1] == 0) ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "IP") == 0 || strcmp(type, "IP-SUBNET") == 0 || strcmp(type, "IP-GATEWAY") == 0 ||
      strcmp(type, "IP-IGMPv3Src") == 0)
    return scl_ipv4(text, dummy, sizeof(dummy)) == 0 ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "IPv6") == 0 || strcmp(type, "IPv6-GATEWAY") == 0 || strcmp(type, "IPv6-IGMPv3Src") == 0)
    return scl_ipv6(text, dummy, sizeof(dummy)) == 0 ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "IPv6-SUBNET") == 0) return scl_ipv6_subnet(text, dummy, sizeof(dummy)) == 0 ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "OSI-TSEL") == 0) return scl_p_hex_af(text, 2, 8, 1) ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "OSI-SSEL") == 0 || strcmp(type, "OSI-PSEL") == 0)
    return scl_p_hex_af(text, 2, 16, 1) ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "OSI-NSAP") == 0) return scl_p_hex_af(text, 2, 40, 1) ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "OSI-AP-Title") == 0) {
    size_t i;
    for (i = 0; text[i]; i++)
      if (!((text[i] >= '0' && text[i] <= '9') || text[i] == ',')) return IEC_ERR_PARSE;
    return IEC_OK;
  }
  if (strcmp(type, "OSI-AP-Invoke") == 0 || strcmp(type, "OSI-AE-Invoke") == 0 ||
      strcmp(type, "OSI-AE-Qualifier") == 0)
    return scl_p_digits(text, 5) ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "MMS-Port") == 0 || strcmp(type, "IP-TCP-PORT") == 0)
    return scl_p_port_text(text, &port, 1) == 0 ? IEC_OK : IEC_ERR_PARSE; /* 服务端口不能是 0 */
  if (strcmp(type, "SNTP-Port") == 0 || strcmp(type, "IP-UDP-PORT") == 0)
    return scl_p_port_text(text, &port, 0) == 0 ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "C37-118-IP-Port") == 0)
    return scl_p_port_text(text, &port, 1025) == 0 ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "DNSName") == 0) return scl_p_dns_ok(text) ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "IPv6FlowLabel") == 0) return scl_p_flow_ok(text) ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "IPv6ClassOfTraffic") == 0) return scl_p_u8_text(text) ? IEC_OK : IEC_ERR_PARSE;
  if (strcmp(type, "IP-ClassOfTraffic") == 0)
    return (strlen(text) <= 2 && scl_p_hex_af(text, 1, 2, 0)) ? IEC_OK : IEC_ERR_PARSE;
  return IEC_OK; /* 扩展 P 只核对类型名 */
}

/* Address 至少有一个 P；同一 Address 的 P@type 不能重复；类型和已知取值守 schema。 */
static int addr_p_unique(XmlEl *addr) {
  XmlEl *a, *b;
  int np = 0;
  if (!addr) return IEC_OK;
  for (a = addr->child; a; a = a->next) {
    const char *ta;
    if (strcmp(a->name, "P") != 0) continue;
    np++;
    ta = attr(a, "type");
    if (!ta || !ta[0] || !scl_p_type_ok(ta, 0)) return IEC_ERR_PARSE;
    if (!a->text || !a->text[0] || scl_p_value_ok(ta, a->text) != IEC_OK) return IEC_ERR_PARSE;
    for (b = a->next; b; b = b->next) {
      const char *tb;
      if (strcmp(b->name, "P") != 0) continue;
      tb = attr(b, "type");
      if (tb && strcmp(ta, tb) == 0) return IEC_ERR_PARSE; /* 同一 Address 的 P type 不能重复 */
    }
  }
  if (np < 1) return IEC_ERR_PARSE; /* tAddress 至少有一个 P */
  return IEC_OK;
}

/* 从 Communication 的 Address 读取 MAC、APPID、VLAN 和 QinQ 外层。非法值装载失败。
   addr 通信地址元素；mac 目的 MAC；appid APPID；vlan 内层 VLAN；prio VLAN 优先级；outer QinQ 外层，可空。 */
static int apply_address(XmlEl *addr, uint8_t mac[6], uint16_t *appid, uint16_t *vlan, uint8_t *prio,
                         uint16_t *outer) {
  XmlEl *p;
  int got_mac = 0, got_appid = 0, got_prio = 0, got_vlan = 0;
  if (!addr) return IEC_ERR_PARSE; /* GSE/SMV 必须带 Address */
  if (addr_p_unique(addr) != IEC_OK) return IEC_ERR_PARSE;
  if (outer) *outer = 0;
  for (p = addr->child; p; p = p->next) {
    const char *t;
    unsigned long v;
    if (strcmp(p->name, "P") != 0) continue;
    t = attr(p, "type");
    if (!t || !t[0] || !p->text || !p->text[0]) return IEC_ERR_PARSE;
    if (strcmp(t, "MAC-Address") == 0) {
      if (iec_parse_mac(p->text, mac) != 0) return IEC_ERR_PARSE;
      got_mac = 1;
    } else if (strcmp(t, "APPID") == 0) {
      if (iec_parse_appid(p->text, appid) != 0) return IEC_ERR_PARSE;
      got_appid = 1;
    } else if (strcmp(t, "VLAN-ID") == 0) {
      if (scl_vlan_id(p->text, vlan) != 0) return IEC_ERR_PARSE;
      got_vlan = 1;
    } else if (strcmp(t, "VLAN-OUTER") == 0) {
      if (!outer || scl_vlan_id(p->text, outer) != 0) return IEC_ERR_PARSE;
    } else if (strcmp(t, "VLAN-PRIORITY") == 0) {
      char *end = NULL;
      v = strtoul(p->text, &end, 10);
      if (!end || *end || v > 7ul) return IEC_ERR_PARSE;
      *prio = (uint8_t)v;
      got_prio = 1;
    }
  }
  if (!got_mac || !got_appid) return IEC_ERR_PARSE; /* MAC 和 APPID 必须都有 */
  if (got_prio && !got_vlan) return IEC_ERR_PARSE; /* 有优先级就必须有 VLAN-ID */
  if (outer && *outer && !got_vlan) return IEC_ERR_PARSE; /* QinQ 外层要配内层 VLAN-ID */
  return IEC_OK;
}

/* SCL DurationInMilliSec：数值本身是毫秒。2007 起 unit 可省略；2003 必须写 s。
   multiplier 没写或写成 m 都按毫秒，不能再乘 1000，也不接受 k。
   m 模型；el MinTime 或 MaxTime；ms 写出毫秒。 */
static int scl_duration_ms(IecModel *m, XmlEl *el, uint32_t *ms) {
  const char *unit;
  const char *mult;
  const char *text;
  char *end = NULL;
  double v;
  uint32_t whole;
  if (!m || !el || !ms) return IEC_ERR_PARSE;
  text = el->text ? el->text : "";
  while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') text++;
  if (!text[0] || *text == '+' || *text == '-' || *text == 'e' || *text == 'E') return IEC_ERR_PARSE;
  {
    const char *p;
    for (p = text; *p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n'; p++)
      if (*p == 'e' || *p == 'E') return IEC_ERR_PARSE; /* xs:decimal 没有指数 */
  }
  v = strtod(text, &end);
  if (!end || end == text) return IEC_ERR_PARSE;
  while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') end++;
  if (*end) return IEC_ERR_PARSE; /* 不接受指数写法 */
  if (v < 0.0 || v > 4294967295.0) return IEC_ERR_PARSE;
  whole = (uint32_t)v;
  if ((double)whole != v) return IEC_ERR_PARSE; /* 运行时按整毫秒存 */
  unit = attr(el, "unit");
  if (m->scl_edition == IEC_EDITION_1) {
    if (!unit || (strcmp(unit, "s") != 0 && strcmp(unit, "S") != 0)) return IEC_ERR_PARSE; /* 2003 unit 必填 */
  } else if (unit && unit[0] && strcmp(unit, "s") != 0 && strcmp(unit, "S") != 0)
    return IEC_ERR_PARSE;
  mult = attr(el, "multiplier");
  if (mult && mult[0] && strcmp(mult, "m") != 0) return IEC_ERR_PARSE; /* 只能是 m */
  *ms = whole;
  return IEC_OK;
}

/* tSclVersion：四位，形如 2[0-2][0-9]{2}。 */
static int scl_schema_ver_ok(const char *v) {
  if (!v || strlen(v) != 4) return 0;
  return v[0] == '2' && v[1] >= '0' && v[1] <= '2' && isdigit((unsigned char)v[2]) &&
         isdigit((unsigned char)v[3]);
}

/* tSclRevision：单个大写字母。 */
static int scl_schema_rev_ok(const char *r) {
  return r && r[0] >= 'A' && r[0] <= 'Z' && r[1] == 0;
}

/* 点分 IPv4。四段 0～255，整串必须用完。 */
static int scl_ipv4(const char *text, char *dst, size_t cap) {
  unsigned a = 0, b = 0, c = 0, d = 0;
  char extra = 0;
  int n;
  if (!text || !dst) return -1;
  n = sscanf(text, "%u.%u.%u.%u%c", &a, &b, &c, &d, &extra);
  if (n != 4 || a > 255u || b > 255u || c > 255u || d > 255u) return -1;
  if (scl_copy(dst, cap, text) != 0) return -1;
  return 0;
}

/* 端口 0～65535。 */
/* SCL IPv6：恰好 8 组 1～4 位小写十六进制，7 个冒号。压缩写法和大写不收。 */
static int scl_ipv6(const char *text, char *dst, size_t cap) {
  int groups = 0, digits = 0, i;
  if (!text || !dst || !text[0]) return -1;
  for (i = 0; text[i]; i++) {
    char ch = text[i];
    if ((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f')) {
      digits++;
      if (digits > 4) return -1;
    } else if (ch == ':') {
      if (digits < 1) return -1;
      groups++;
      digits = 0;
    } else
      return -1;
  }
  if (digits < 1) return -1;
  groups++;
  if (groups != 8) return -1;
  if (scl_copy(dst, cap, text) != 0) return -1;
  return 0;
}

/* IPv6-SUBNET：/1 … /127，与 2007B4 模式一致。不允许前导 0。 */
static int scl_ipv6_subnet(const char *text, char *dst, size_t cap) {
  uint32_t n = 0;
  if (!text || text[0] != '/' || !text[1] || text[1] == '0') return -1;
  if (scl_u32(text + 1, &n) != 0 || n < 1 || n > 127) return -1;
  if (scl_copy(dst, cap, text) != 0) return -1;
  return 0;
}

/* 端口 0～65535。 */
static int scl_port(const char *text, uint16_t *out) {
  uint32_t v = 0;
  if (scl_u32(text, &v) != 0 || v > 65535u) return -1;
  *out = (uint16_t)v;
  return 0;
}

/* 记下一条 ConnectedAP 的 IP，供 ClientLN 对端识别。 */
static int add_ap_addr(IecModel *m, const char *ied, XmlEl *cap) {
  XmlEl *addr, *p;
  IecApAddr *arr;
  char ip[48];
  if (!m || !ied || !ied[0] || !cap) return IEC_OK;
  addr = child_named(cap, "Address");
  if (!addr) return IEC_OK;
  if (addr_p_unique(addr) != IEC_OK) return IEC_ERR_PARSE;
  ip[0] = 0;
  for (p = addr->child; p; p = p->next) {
    const char *t;
    if (strcmp(p->name, "P") != 0) continue;
    t = attr(p, "type");
    if (!t || !p->text || !p->text[0]) continue;
    if (strcmp(t, "IP") == 0) {
      if (scl_ipv4(p->text, ip, sizeof(ip)) != 0) return IEC_ERR_PARSE;
    } else if (strcmp(t, "IPv6") == 0) {
      if (scl_ipv6(p->text, ip, sizeof(ip)) != 0) return IEC_ERR_PARSE;
    }
  }
  if (!ip[0]) return IEC_OK;
  arr = (IecApAddr *)realloc(m->aps, (size_t)(m->nap + 1) * sizeof(IecApAddr));
  if (!arr) return IEC_ERR_NOMEM;
  m->aps = arr;
  if (scl_copy(m->aps[m->nap].ied, sizeof(m->aps[m->nap].ied), ied) != 0) return IEC_ERR_PARSE;
  memcpy(m->aps[m->nap].ip, ip, strlen(ip) + 1);
  m->nap++;
  return IEC_OK;
}

/* ConnectedAP Address：OSI 选择子、IPv4、MMS 端口。已知类型格式不对则装载失败；扩展类型跳过。
   m 模型；addr Address 元素。 */
static int apply_ap_addr(IecModel *m, XmlEl *addr) {
  XmlEl *p;
  if (!m) return IEC_ERR_PARSE;
  if (!addr) return IEC_OK;
  if (addr_p_unique(addr) != IEC_OK) return IEC_ERR_PARSE;
  for (p = addr->child; p; p = p->next) {
    const char *t;
    if (strcmp(p->name, "P") != 0) continue;
    t = attr(p, "type");
    if (!t || !t[0] || !p->text || !p->text[0]) return IEC_ERR_PARSE;
    if (strncmp(t, "OSI-", 4) == 0) {
      if (iec_osi_addr_set_p(&m->osi, t, p->text) != 0) return IEC_ERR_PARSE;
    } else if (strcmp(t, "IP") == 0) {
      if (scl_ipv4(p->text, m->ip, sizeof(m->ip)) != 0) return IEC_ERR_PARSE;
    } else if (strcmp(t, "IP-SUBNET") == 0) {
      if (scl_ipv4(p->text, m->ip_subnet, sizeof(m->ip_subnet)) != 0) return IEC_ERR_PARSE;
    } else if (strcmp(t, "IP-GATEWAY") == 0) {
      if (scl_ipv4(p->text, m->ip_gateway, sizeof(m->ip_gateway)) != 0) return IEC_ERR_PARSE;
    } else if (strcmp(t, "IPv6") == 0) {
      if (scl_ipv6(p->text, m->ipv6, sizeof(m->ipv6)) != 0) return IEC_ERR_PARSE;
    } else if (strcmp(t, "IPv6-SUBNET") == 0) {
      if (scl_ipv6_subnet(p->text, m->ipv6_subnet, sizeof(m->ipv6_subnet)) != 0) return IEC_ERR_PARSE;
    } else if (strcmp(t, "IPv6-GATEWAY") == 0) {
      if (scl_ipv6(p->text, m->ipv6_gw, sizeof(m->ipv6_gw)) != 0) return IEC_ERR_PARSE;
    } else if (strcmp(t, "MMS-Port") == 0 || strcmp(t, "IP-TCP-PORT") == 0) {
      uint16_t port = 0;
      if (scl_port(p->text, &port) != 0 || port == 0) return IEC_ERR_PARSE;
      m->mms_port = port;
    } else if (strcmp(t, "SNTP-Port") == 0 || strcmp(t, "IP-UDP-PORT") == 0 || strcmp(t, "C37-118-IP-Port") == 0) {
      uint16_t port = 0;
      if (scl_port(p->text, &port) != 0) return IEC_ERR_PARSE; /* 本库不做 SNTP，只核对端口 */
    }
  }
  return IEC_OK;
}

/* Server 必须带 Authentication。各布尔非法则失败。 */
static int apply_auth(IecModel *m, XmlEl *server) {
  XmlEl *a;
  int none = 1, pw = 0, weak = 0, strong = 0, cert = 0;
  int bits = 0;
  if (!m || !server) return IEC_ERR_PARSE;
  a = child_named(server, "Authentication");
  if (!a) return IEC_ERR_PARSE;
  {
    XmlEl *a2;
    int na = 0;
    for (a2 = server->child; a2; a2 = a2->next)
      if (strcmp(a2->name, "Authentication") == 0) na++;
    if (na != 1) return IEC_ERR_PARSE; /* Server 只能有一个 Authentication */
  }
  if (scl_bool_def(attr(a, "none"), 1, &none) != 0) return IEC_ERR_PARSE;
  if (scl_bool_def(attr(a, "password"), 0, &pw) != 0) return IEC_ERR_PARSE;
  if (scl_bool_def(attr(a, "weak"), 0, &weak) != 0) return IEC_ERR_PARSE;
  if (scl_bool_def(attr(a, "strong"), 0, &strong) != 0) return IEC_ERR_PARSE;
  if (scl_bool_def(attr(a, "certificate"), 0, &cert) != 0) return IEC_ERR_PARSE;
  if (none) bits |= IEC_AUTH_NONE;
  if (pw) bits |= IEC_AUTH_PASSWORD;
  if (weak) bits |= IEC_AUTH_WEAK;
  if (strong) bits |= IEC_AUTH_STRONG;
  if (cert) bits |= IEC_AUTH_CERT;
  m->auth = bits;
  return IEC_OK;
}

/* 把一行名字追加到 arena 字符串，行间用换行。 */
static int append_line(IecModel *m, char **dst, const char *line) {
  size_t a, b;
  char *n;
  if (!m || !dst || !line || !line[0]) return IEC_ERR_PARSE;
  a = *dst ? strlen(*dst) : 0;
  b = strlen(line);
  n = (char *)iec_arena_alloc(m, a + b + 2);
  if (!n) return IEC_ERR_NOMEM;
  if (a) memcpy(n, *dst, a);
  if (a) n[a++] = '\n';
  memcpy(n + a, line, b + 1);
  *dst = n;
  return IEC_OK;
}

/* 读控制块下的 IEDName。名字空则失败。 */
static int bind_ied_names(IecModel *m, XmlEl *cb, char **dst) {
  XmlEl *e;
  if (!cb) return IEC_OK;
  for (e = cb->child; e; e = e->next) {
    int rc;
    if (strcmp(e->name, "IEDName") != 0) continue;
    if (!e->text || !e->text[0]) return IEC_ERR_PARSE;
    if (m->scl_edition >= IEC_EDITION_2 && !name_ied_ok(e->text)) return IEC_ERR_PARSE; /* tIEDName */
    if (m->scl_edition >= IEC_EDITION_2) {
      const char *ap = attr(e, "apRef");
      const char *ldi = attr(e, "ldInst");
      const char *pre = attr(e, "prefix");
      const char *cls = attr(e, "lnClass");
      const char *lni = attr(e, "lnInst");
      if (ap && ap[0] && !name_ap_ok(ap)) return IEC_ERR_PARSE;
      if (ldi && ldi[0] && !name_ldinst_ok(ldi)) return IEC_ERR_PARSE;
      if (pre && !name_prefix_ok(pre)) return IEC_ERR_PARSE;
      if (cls && cls[0] && !name_lnclass_ok(cls)) return IEC_ERR_PARSE;
      if (lni && lni[0] && !name_lninst_ok(lni)) return IEC_ERR_PARSE;
    }
    {
      XmlEl *o;
      const char *ap = attr(e, "apRef");
      if (!ap) ap = "";
      for (o = cb->child; o && o != e; o = o->next) {
        const char *oap;
        if (strcmp(o->name, "IEDName") != 0 || !o->text) continue;
        oap = attr(o, "apRef");
        if (!oap) oap = "";
        if (strcmp(o->text, e->text) == 0 && strcmp(oap, ap) == 0)
          return IEC_ERR_PARSE; /* 同一控制块的 IEDName 不能重复 */
      }
    }
    rc = append_line(m, dst, e->text);
    if (rc != IEC_OK) return rc;
  }
  return IEC_OK;
}

/* 读 RptEnabled 下的 ClientLN。必填 iedName/ldInst/lnClass/lnInst。 */
static int bind_clients(IecModel *m, XmlEl *en, char **dst) {
  XmlEl *e;
  if (!en) return IEC_OK;
  for (e = en->child; e; e = e->next) {
    const char *ied, *ld, *cls, *inst, *pre;
    char line[IEC_OBJREF_MAX];
    int n, rc;
    if (strcmp(e->name, "ClientLN") != 0) continue;
    ied = attr(e, "iedName");
    ld = attr(e, "ldInst");
    cls = attr(e, "lnClass");
    inst = attr(e, "lnInst");
    pre = attr(e, "prefix");
    if (!ied || !ied[0] || !ld || !ld[0] || !cls || !cls[0] || !inst) return IEC_ERR_PARSE;
    if (!pre) pre = "";
    if (m->scl_edition >= IEC_EDITION_2) {
      const char *p;
      if (!name_ied_ok(ied) || !name_ldinst_ok(ld) || !name_lnclass_ok(cls) || !name_prefix_ok(pre))
        return IEC_ERR_PARSE;
      if (!inst[0] || strlen(inst) > 12) return IEC_ERR_PARSE;
      for (p = inst; *p; p++)
        if (*p < '0' || *p > '9') return IEC_ERR_PARSE;
      if (attr(e, "apRef") && attr(e, "apRef")[0] && !name_ap_ok(attr(e, "apRef"))) return IEC_ERR_PARSE;
    }
    n = snprintf(line, sizeof(line), "%s/%s/%s%s%s", ied, ld, pre, cls, inst);
    if (n < 0 || (size_t)n >= sizeof(line)) return IEC_ERR_PARSE;
    {
      XmlEl *o;
      for (o = en->child; o && o != e; o = o->next) {
        const char *oi, *ol, *oc, *on, *op;
        char other[IEC_OBJREF_MAX];
        int onn;
        if (strcmp(o->name, "ClientLN") != 0) continue;
        oi = attr(o, "iedName");
        ol = attr(o, "ldInst");
        oc = attr(o, "lnClass");
        on = attr(o, "lnInst");
        op = attr(o, "prefix");
        if (!oi || !ol || !oc || !on) continue;
        if (!op) op = "";
        onn = snprintf(other, sizeof(other), "%s/%s/%s%s%s", oi, ol, op, oc, on);
        if (onn > 0 && (size_t)onn < sizeof(other) && strcmp(other, line) == 0)
          return IEC_ERR_PARSE; /* 同一 RptEnabled 的 ClientLN 不能重复 */
      }
    }
    rc = append_line(m, dst, line);
    if (rc != IEC_OK) return rc;
  }
  return IEC_OK;
}

/* Dyn/Conf/Fix。缺省用 def。非法文本失败。 */
static int parse_cbset(const char *s, uint8_t def, uint8_t *out) {
  if (!out) return IEC_ERR_PARSE;
  if (!s || !s[0]) {
    *out = def;
    return IEC_OK;
  }
  if (strcmp(s, "Dyn") == 0) *out = 0;
  else if (strcmp(s, "Conf") == 0) *out = 1;
  else if (strcmp(s, "Fix") == 0) *out = 2;
  else return IEC_ERR_PARSE;
  return IEC_OK;
}

/* Conf/Fix。schema 不允许 Dyn。缺省 Fix。 */
static int parse_cbset_nodyn(const char *s, uint8_t *out) {
  if (parse_cbset(s, 2, out) != IEC_OK) return IEC_ERR_PARSE;
  if (*out == 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* Services 子元素的必填 max。nonzero 非 0 时 max 必须大于 0。 */
static int svc_need_max(XmlEl *el, uint32_t *out, int nonzero) {
  if (scl_u32(attr(el, "max"), out) != 0) return IEC_ERR_PARSE;
  if (nonzero && *out < 1) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* Services 子元素只能带 schema 列出的属性。 */
static int svc_attrs_ok(XmlEl *el) {
  XmlAttr *a;
  const char *const *ok = NULL;
  static const char *const kNone[] = {NULL};
  static const char *const kMax[] = {"max", NULL};
  static const char *const kDynAs[] = {"max", NULL};
  static const char *const kConfDs[] = {"max", "maxAttributes", "modify", NULL};
  static const char *const kDynDs[] = {"max", "maxAttributes", NULL};
  static const char *const kRcb[] = {"max", "bufMode", "bufConf", "maxBuf", NULL};
  static const char *const kRpt[] = {"cbName", "datSet", "rptID", "optFields", "bufTime", "trgOps", "intgPd", "resvTms",
                                     "owner", NULL};
  static const char *const kLog[] = {"cbName", "datSet", "logEna", "trgOps", "intgPd", NULL};
  static const char *const kGse[] = {"cbName", "datSet", "appID", "dataLabel", "kdaParticipant", NULL};
  static const char *const kSmv[] = {"cbName", "datSet", "svID", "optFields", "smpRate", "samplesPerSec", "pdcTimeStamp",
                                     "synchSrcId", "nofASDU", "kdaParticipant", NULL};
  static const char *const kGoose[] = {"max", "fixedOffs", "goose", "rGOOSE", NULL};
  static const char *const kSmvsc[] = {"max", "delivery", "deliveryConf", "sv", "rSV", NULL};
  static const char *const kFile[] = {"mms", "ftp", "ftps", NULL};
  static const char *const kLns[] = {"fixPrefix", "fixLnInst", NULL};
  static const char *const kCli[] = {"goose", "gsse", "bufReport", "unbufReport", "readLog", "sv", "supportsLdName",
                                     "maxAttributes", "maxReports", "maxGOOSE", "maxSMV", "rGOOSE", "rSV", "noIctBinding",
                                     NULL};
  static const char *const kSub[] = {"maxGo", "maxSv", NULL};
  static const char *const kVal[] = {"setToRO", NULL};
  static const char *const kRed[] = {"hsr", "prp", "rstp", NULL};
  static const char *const kTs[] = {"sntp", "iec61850_9_3", "c37_238", "other", NULL};
  static const char *const kComm[] = {"ipv6", NULL};
  static const char *const kSg[] = {"resvTms", NULL};
  static const char *const kMc[] = {"signature", "encryption", NULL};
  XmlEl *c;
  if (!el || !el->name) return IEC_ERR_PARSE;
  if (strcmp(el->name, "DynAssociation") == 0) ok = kDynAs;
  else if (strcmp(el->name, "SettingGroups") == 0 || strcmp(el->name, "GetDirectory") == 0 ||
           strcmp(el->name, "GetDataObjectDefinition") == 0 || strcmp(el->name, "DataObjectDirectory") == 0 ||
           strcmp(el->name, "GetDataSetValue") == 0 || strcmp(el->name, "SetDataSetValue") == 0 ||
           strcmp(el->name, "DataSetDirectory") == 0 || strcmp(el->name, "ReadWrite") == 0 ||
           strcmp(el->name, "TimerActivatedControl") == 0 || strcmp(el->name, "GetCBValues") == 0 ||
           strcmp(el->name, "GSEDir") == 0 || strcmp(el->name, "ConfLdName") == 0)
    ok = kNone;
  else if (strcmp(el->name, "ConfDataSet") == 0) ok = kConfDs;
  else if (strcmp(el->name, "DynDataSet") == 0) ok = kDynDs;
  else if (strcmp(el->name, "ConfReportControl") == 0) ok = kRcb;
  else if (strcmp(el->name, "ConfLogControl") == 0 || strcmp(el->name, "GSSE") == 0 ||
           strcmp(el->name, "ConfSigRef") == 0)
    ok = kMax;
  else if (strcmp(el->name, "ReportSettings") == 0) ok = kRpt;
  else if (strcmp(el->name, "LogSettings") == 0) ok = kLog;
  else if (strcmp(el->name, "GSESettings") == 0) ok = kGse;
  else if (strcmp(el->name, "SMVSettings") == 0) ok = kSmv;
  else if (strcmp(el->name, "GOOSE") == 0) ok = kGoose;
  else if (strcmp(el->name, "SMVsc") == 0) ok = kSmvsc;
  else if (strcmp(el->name, "FileHandling") == 0) ok = kFile;
  else if (strcmp(el->name, "ConfLNs") == 0) ok = kLns;
  else if (strcmp(el->name, "ClientServices") == 0) ok = kCli;
  else if (strcmp(el->name, "SupSubscription") == 0) ok = kSub;
  else if (strcmp(el->name, "ValueHandling") == 0) ok = kVal;
  else if (strcmp(el->name, "RedProt") == 0) ok = kRed;
  else if (strcmp(el->name, "TimeSyncProt") == 0) ok = kTs;
  else if (strcmp(el->name, "CommProt") == 0) ok = kComm;
  else if (strcmp(el->name, "SGEdit") == 0 || strcmp(el->name, "ConfSG") == 0) ok = kSg;
  else if (strcmp(el->name, "McSecurity") == 0) ok = kMc;
  else if (strcmp(el->name, "SmpRate") == 0 || strcmp(el->name, "SamplesPerSec") == 0 ||
           strcmp(el->name, "SecPerSamples") == 0)
    ok = kNone;
  if (!ok) return IEC_ERR_PARSE; /* 未登记的 Services 元素不能跳过属性检查 */
  for (a = el->attr; a; a = a->next) {
    if (!a->k || xml_ns_attr(a->k)) continue;
    if (!xml_name_in(a->k, ok)) return IEC_ERR_PARSE; /* Services 未知属性装入失败 */
  }
  for (c = el->child; c; c = c->next) {
    const char *nm = c->name;
    if (!nm) return IEC_ERR_PARSE;
    if (strcmp(el->name, "SettingGroups") == 0) {
      if (strcmp(nm, "SGEdit") != 0 && strcmp(nm, "ConfSG") != 0) return IEC_ERR_PARSE;
    } else if (strcmp(el->name, "ClientServices") == 0) {
      if (strcmp(nm, "TimeSyncProt") != 0 && strcmp(nm, "McSecurity") != 0) return IEC_ERR_PARSE;
    } else if (strcmp(el->name, "GSESettings") == 0) {
      if (strcmp(nm, "McSecurity") != 0) return IEC_ERR_PARSE;
    } else if (strcmp(el->name, "SMVSettings") == 0) {
      if (strcmp(nm, "SmpRate") != 0 && strcmp(nm, "SamplesPerSec") != 0 && strcmp(nm, "SecPerSamples") != 0 &&
          strcmp(nm, "McSecurity") != 0)
        return IEC_ERR_PARSE;
    } else
      return IEC_ERR_PARSE; /* 其余 Services 子元素不能再带 SCL 子元素 */
    if (svc_attrs_ok(c) != IEC_OK) return IEC_ERR_PARSE;
  }
  return IEC_OK;
}

/* Services 子元素名是否在 2007B4 表里。未知子元素失败。 */
static int svc_known(const char *n) {
  static const char *const k[] = {
      "DynAssociation", "SettingGroups", "GetDirectory", "GetDataObjectDefinition", "DataObjectDirectory",
      "GetDataSetValue", "SetDataSetValue", "DataSetDirectory", "ConfDataSet", "DynDataSet", "ReadWrite",
      "TimerActivatedControl", "ConfReportControl", "GetCBValues", "ConfLogControl", "ReportSettings", "LogSettings",
      "GSESettings", "SMVSettings", "GSEDir", "GOOSE", "GSSE", "SMVsc", "FileHandling", "ConfLNs", "ClientServices",
      "ConfLdName", "SupSubscription", "ConfSigRef", "ValueHandling", "RedProt", "TimeSyncProt", "CommProt"};
  int i;
  if (!n) return 0;
  for (i = 0; i < (int)(sizeof(k) / sizeof(k[0])); i++)
    if (strcmp(n, k[i]) == 0) return 1;
  return 0;
}

/* 读 Services。没写时保持 IEC_SVC_ALL。写了则只开文件里出现的能力。 */
static int apply_services(IecModel *m, XmlEl *svc) {
  uint32_t bits = 0;
  XmlEl *el, *ch;
  if (!m || !svc) return IEC_OK;
  m->svc_seen = 1;
  m->set_to_ro = 0;
  m->conf_ds_mod = 1; /* 随后若没写 ConfDataSet 再关掉 */
  m->name_len = 32; /* schema 缺省 32 */
  if (attr(svc, "nameLength")) {
    uint32_t nl = 0;
    if (scl_u32(attr(svc, "nameLength"), &nl) != 0 || nl > 255) return IEC_ERR_PARSE;
    if (nl != 32 && nl < 64) return IEC_ERR_PARSE; /* 2007 schema：只能 32 或 64 到 255 */
    m->name_len = (uint16_t)nl;
  }
  m->cap_assoc = 0xffffffffu;
  m->rpt_bufmode = 0;
  m->go_fix_svc = 0;
  m->sv_delivery = 2;
  m->sg_edit_resv = 0;
  for (ch = svc->child; ch; ch = ch->next) {
    XmlEl *d;
    if (!svc_known(ch->name)) return IEC_ERR_PARSE;
    if (svc_attrs_ok(ch) != IEC_OK) return IEC_ERR_PARSE; /* 未知属性装入失败 */
    for (d = ch->next; d; d = d->next)
      if (strcmp(d->name, ch->name) == 0) return IEC_ERR_PARSE; /* xs:all 每个服务只能出现一次 */
  }
  m->cap_conf_ds = m->cap_conf_attr = m->cap_dyn_ds = m->cap_dyn_attr = 0xffffffffu;
  m->cap_rpt = m->cap_log = m->cap_goose = m->cap_sv = 0xffffffffu;
  m->cap_rpt_buf = 0xffffffffu;
  m->rpt_buf_conf = 0;
  m->sv_delivery_conf = 0;
  m->sg_conf_resv = 0;
  m->comm_ipv6 = 0;
  m->file_ftp = m->file_ftps = 0;
  m->cli_svc = 0;
  m->cli_svc_seen = 0;
  m->cli_max_attr = m->cli_max_rpt = m->cli_max_goose = m->cli_max_smv = 0xffffffffu;
  m->cap_sub_go = m->cap_sub_sv = 0xffffffffu;
  m->cap_sigref = 0xffffffffu;
  m->red_prot = 0;
  m->time_sync = 0;
  m->conf_ds_mod = 1;
  m->conf_ln_fix_prefix = 0;
  m->conf_ln_fix_inst = 0;
  m->sv_sps = m->sv_pdc_ts = m->sv_synch_src = m->sv_kda = m->go_kda = 0;
  m->set_rpt_seen = m->set_log_seen = m->set_gse_seen = m->set_sv_seen = 0;
  m->set_rpt_cb = m->set_rptid = m->set_rpt_ds = m->set_opt = m->set_buf = m->set_trg = m->set_intg = 0;
  m->set_log_cb = m->set_log_ena = m->set_log_ds = m->set_log_trg = m->set_log_intg = 0;
  m->set_go_cb = m->set_go_id = m->set_go_ds = 0;
  m->set_sv_cb = m->set_sv_id = m->set_sv_ds = m->set_sv_opt = m->set_sv_rate = m->set_sv_asdu = 0;
  m->set_go_label = 0;
  m->set_rpt_resv = m->set_rpt_owner = 0;
  el = child_named(svc, "FileHandling");
  if (el) {
    int mms_on = 1, ftp = 0, ftps = 0;
    if (scl_bool_def(attr(el, "mms"), 1, &mms_on) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "ftp"), 0, &ftp) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "ftps"), 0, &ftps) != 0) return IEC_ERR_PARSE;
    if ((ftp || ftps) && !mms_on) return IEC_ERR_PARSE; /* FTP 不在本库，不能只开 FTP */
    m->file_ftp = ftp;
    m->file_ftps = ftps;
    if (mms_on) bits |= IEC_SVC_FILE;
  }
  el = child_named(svc, "GOOSE");
  if (el) {
    int goose_on = 1, rgo = 0, fo = 0;
    if (scl_bool_def(attr(el, "goose"), 1, &goose_on) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "rGOOSE"), 0, &rgo) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "fixedOffs"), 0, &fo) != 0) return IEC_ERR_PARSE;
    if (rgo) return IEC_ERR_PARSE; /* R-GOOSE 不在本库 */
    if (goose_on) bits |= IEC_SVC_GOOSE;
    m->go_fix_svc = fo;
  }
  el = child_named(svc, "SMVsc");
  if (el) {
    int sv_on = 1, rsv = 0;
    const char *del;
    if (scl_bool_def(attr(el, "sv"), 1, &sv_on) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "rSV"), 0, &rsv) != 0) return IEC_ERR_PARSE;
    if (rsv) return IEC_ERR_PARSE; /* R-SV 不在本库 */
    if (sv_on) bits |= IEC_SVC_SV;
    del = attr(el, "delivery");
    if (!del || !del[0] || strcmp(del, "multicast") == 0) m->sv_delivery = 0;
    else if (strcmp(del, "unicast") == 0) m->sv_delivery = 1;
    else if (strcmp(del, "both") == 0) m->sv_delivery = 2;
    else return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "deliveryConf"), 0, &m->sv_delivery_conf) != 0) return IEC_ERR_PARSE;
  }
  if (child_named(svc, "ConfReportControl") || child_named(svc, "ReportSettings")) bits |= IEC_SVC_REPORT;
  if (child_named(svc, "ConfLogControl") || child_named(svc, "LogSettings")) bits |= IEC_SVC_LOG;
  el = child_named(svc, "SettingGroups");
  if (el) {
    XmlEl *sg;
    int any = 0;
    bits |= IEC_SVC_SG;
    for (sg = el->child; sg; sg = sg->next) {
      XmlEl *o;
      if (strcmp(sg->name, "SGEdit") == 0) {
        bits |= IEC_SVC_SGEDIT;
        if (scl_bool_def(attr(sg, "resvTms"), 0, &m->sg_edit_resv) != 0) return IEC_ERR_PARSE;
        any = 1;
      } else if (strcmp(sg->name, "ConfSG") == 0) {
        bits |= IEC_SVC_CONFSG;
        if (scl_bool_def(attr(sg, "resvTms"), 0, &m->sg_conf_resv) != 0) return IEC_ERR_PARSE;
        any = 1;
      } else
        return IEC_ERR_PARSE;
      for (o = sg->next; o; o = o->next)
        if (strcmp(o->name, sg->name) == 0) return IEC_ERR_PARSE; /* SettingGroups 里 SGEdit/ConfSG 只能各一次 */
    }
    if (!any) bits |= IEC_SVC_SGEDIT | IEC_SVC_CONFSG; /* 只写 SettingGroups 时两种都开 */
  }
  if (child_named(svc, "DynDataSet")) bits |= IEC_SVC_DYNSET;
  if (child_named(svc, "GetDirectory")) bits |= IEC_SVC_GETDIR;
  if (child_named(svc, "GetDataObjectDefinition")) bits |= IEC_SVC_GETDEF;
  if (child_named(svc, "DataObjectDirectory")) bits |= IEC_SVC_DODIR;
  if (child_named(svc, "GetDataSetValue")) bits |= IEC_SVC_GETDS;
  if (child_named(svc, "SetDataSetValue")) bits |= IEC_SVC_SETDS;
  if (child_named(svc, "DataSetDirectory")) bits |= IEC_SVC_DSDIR;
  if (child_named(svc, "ReadWrite")) bits |= IEC_SVC_RW;
  if (child_named(svc, "TimerActivatedControl")) bits |= IEC_SVC_TIMER;
  if (child_named(svc, "GetCBValues")) bits |= IEC_SVC_GETCB;
  if (child_named(svc, "GSEDir")) bits |= IEC_SVC_GSEDIR;
  if (child_named(svc, "ConfLdName")) bits |= IEC_SVC_LDNAME;
  if (child_named(svc, "GSSE")) return IEC_ERR_PARSE; /* GSSE 不在本库 */
  el = child_named(svc, "ValueHandling");
  if (el && scl_bool_def(attr(el, "setToRO"), 0, &m->set_to_ro) != 0) return IEC_ERR_PARSE;
  el = child_named(svc, "DynAssociation");
  if (el && attr(el, "max") && attr(el, "max")[0] && scl_u32(attr(el, "max"), &m->cap_assoc) != 0)
    return IEC_ERR_PARSE;
  el = child_named(svc, "GOOSE");
  if (el && svc_need_max(el, &m->cap_goose, 0) != IEC_OK) return IEC_ERR_PARSE; /* GOOSE 必须带 max */
  el = child_named(svc, "SMVsc");
  if (el && svc_need_max(el, &m->cap_sv, 0) != IEC_OK) return IEC_ERR_PARSE;
  el = child_named(svc, "ConfReportControl");
  if (el) {
    const char *bm;
    if (svc_need_max(el, &m->cap_rpt, 0) != IEC_OK) return IEC_ERR_PARSE;
    bm = attr(el, "bufMode");
    if (!bm || !bm[0] || strcmp(bm, "both") == 0) m->rpt_bufmode = 0;
    else if (strcmp(bm, "unbuffered") == 0) m->rpt_bufmode = 1;
    else if (strcmp(bm, "buffered") == 0) m->rpt_bufmode = 2;
    else return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "bufConf"), 0, &m->rpt_buf_conf) != 0) return IEC_ERR_PARSE;
    if (attr(el, "maxBuf") && attr(el, "maxBuf")[0]) {
      uint32_t mb = 0;
      if (scl_u32(attr(el, "maxBuf"), &mb) != 0) return IEC_ERR_PARSE;
      m->cap_rpt_buf = mb; /* maxBuf 是 BRCB 实例上限，0 表示不能有缓冲报告 */
    }
  }
  el = child_named(svc, "ConfLogControl");
  if (el && svc_need_max(el, &m->cap_log, 1) != IEC_OK) return IEC_ERR_PARSE; /* max 须大于 0 */
  el = child_named(svc, "ConfDataSet");
  if (el) {
    const char *ma;
    int hv;
    if (svc_need_max(el, &m->cap_conf_ds, 0) != IEC_OK) return IEC_ERR_PARSE;
    ma = attr(el, "maxAttributes");
    if (ma) {
      uint32_t mv = 0;
      if (!ma[0] || scl_u32(ma, &mv) != 0 || mv < 1) return IEC_ERR_PARSE; /* maxAttributes 须大于 0 */
      m->cap_conf_attr = mv;
    }
    if (attr(el, "modify")) {
      hv = scl_bool_attr(attr(el, "modify"), &m->conf_ds_mod);
      if (hv != 1) return IEC_ERR_PARSE;
    }
  } else
    m->conf_ds_mod = 0; /* 写了 Services 却没写 ConfDataSet，不能改预配置成员 */
  el = child_named(svc, "DynDataSet");
  if (el) {
    const char *ma;
    if (svc_need_max(el, &m->cap_dyn_ds, 0) != IEC_OK) return IEC_ERR_PARSE;
    ma = attr(el, "maxAttributes");
    if (ma) {
      uint32_t mv = 0;
      if (!ma[0] || scl_u32(ma, &mv) != 0 || mv < 1) return IEC_ERR_PARSE; /* maxAttributes 须大于 0 */
      m->cap_dyn_attr = mv;
    }
  }
  el = child_named(svc, "ReportSettings");
  if (el) {
    m->set_rpt_seen = 1;
    if (parse_cbset_nodyn(attr(el, "cbName"), &m->set_rpt_cb) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "rptID"), 2, &m->set_rptid) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "datSet"), 2, &m->set_rpt_ds) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "optFields"), 2, &m->set_opt) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "bufTime"), 2, &m->set_buf) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "trgOps"), 2, &m->set_trg) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "intgPd"), 2, &m->set_intg) != IEC_OK) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "resvTms"), 0, &m->set_rpt_resv) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "owner"), 0, &m->set_rpt_owner) != 0) return IEC_ERR_PARSE;
  }
  el = child_named(svc, "LogSettings");
  if (el) {
    m->set_log_seen = 1;
    if (parse_cbset_nodyn(attr(el, "cbName"), &m->set_log_cb) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "datSet"), 2, &m->set_log_ds) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "logEna"), 2, &m->set_log_ena) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "trgOps"), 2, &m->set_log_trg) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "intgPd"), 2, &m->set_log_intg) != IEC_OK) return IEC_ERR_PARSE;
  }
  el = child_named(svc, "GSESettings");
  if (el) {
    int kda = 0;
    m->set_gse_seen = 1;
    if (parse_cbset_nodyn(attr(el, "cbName"), &m->set_go_cb) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "datSet"), 2, &m->set_go_ds) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "appID"), 2, &m->set_go_id) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "dataLabel"), 2, &m->set_go_label) != IEC_OK) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "kdaParticipant"), 0, &kda) != 0) return IEC_ERR_PARSE;
    m->go_kda = kda;
    if (child_named(el, "McSecurity")) return IEC_ERR_PARSE; /* GOOSE 签名不在本库 */
  }
  el = child_named(svc, "SMVSettings");
  if (el) {
    XmlEl *ch;
    m->set_sv_seen = 1;
    if (parse_cbset_nodyn(attr(el, "cbName"), &m->set_sv_cb) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "datSet"), 2, &m->set_sv_ds) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "svID"), 2, &m->set_sv_id) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "optFields"), 2, &m->set_sv_opt) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset(attr(el, "smpRate"), 2, &m->set_sv_rate) != IEC_OK) return IEC_ERR_PARSE;
    if (parse_cbset_nodyn(attr(el, "nofASDU"), &m->set_sv_asdu) != IEC_OK) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "samplesPerSec"), 0, &m->sv_sps) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "pdcTimeStamp"), 0, &m->sv_pdc_ts) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "synchSrcId"), 0, &m->sv_synch_src) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "kdaParticipant"), 0, &m->sv_kda) != 0) return IEC_ERR_PARSE;
    {
      int nr = 0;
      for (ch = el->child; ch; ch = ch->next) {
        if (strcmp(ch->name, "McSecurity") == 0) return IEC_ERR_PARSE;
        if (strcmp(ch->name, "SmpRate") == 0 || strcmp(ch->name, "SamplesPerSec") == 0 ||
            strcmp(ch->name, "SecPerSamples") == 0) {
          IecSvRate *nrates;
          uint32_t rv = 0;
          if (!ch->text || !ch->text[0] || scl_u32(ch->text, &rv) != 0 || rv < 1) return IEC_ERR_PARSE;
          nrates = (IecSvRate *)realloc(m->sv_rates, (size_t)(m->n_sv_rate + 1) * sizeof(IecSvRate));
          if (!nrates) return IEC_ERR_NOMEM;
          m->sv_rates = nrates;
          m->sv_rates[m->n_sv_rate].v = rv;
          m->sv_rates[m->n_sv_rate].mod =
              (uint8_t)(strcmp(ch->name, "SamplesPerSec") == 0 ? 1 : strcmp(ch->name, "SecPerSamples") == 0 ? 2 : 0);
          m->n_sv_rate++;
          nr++;
        } else
          return IEC_ERR_PARSE;
      }
      if (nr < 1) return IEC_ERR_PARSE; /* schema 至少一种采样率 */
    }
  }
  el = child_named(svc, "ConfLNs");
  if (el) {
    if (scl_bool_def(attr(el, "fixPrefix"), 0, &m->conf_ln_fix_prefix) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "fixLnInst"), 0, &m->conf_ln_fix_inst) != 0) return IEC_ERR_PARSE;
  }
  el = child_named(svc, "CommProt");
  if (el && scl_bool_def(attr(el, "ipv6"), 0, &m->comm_ipv6) != 0) return IEC_ERR_PARSE;
  el = child_named(svc, "SupSubscription");
  if (el) {
    if (scl_u32(attr(el, "maxGo"), &m->cap_sub_go) != 0) return IEC_ERR_PARSE;
    if (scl_u32(attr(el, "maxSv"), &m->cap_sub_sv) != 0) return IEC_ERR_PARSE;
  }
  el = child_named(svc, "ConfSigRef");
  if (el && svc_need_max(el, &m->cap_sigref, 1) != IEC_OK) return IEC_ERR_PARSE;
  el = child_named(svc, "RedProt");
  if (el) {
    int hsr = 0, prp = 0, rstp = 0;
    if (scl_bool_def(attr(el, "hsr"), 0, &hsr) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "prp"), 0, &prp) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "rstp"), 0, &rstp) != 0) return IEC_ERR_PARSE;
    if (hsr) m->red_prot |= IEC_RED_HSR;
    if (prp) m->red_prot |= IEC_RED_PRP;
    if (rstp) m->red_prot |= IEC_RED_RSTP;
  }
  el = child_named(svc, "TimeSyncProt");
  if (el) {
    int sntp = 1, ptp = 0, c37 = 0, oth = 0;
    if (scl_bool_def(attr(el, "sntp"), 1, &sntp) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "iec61850_9_3"), 0, &ptp) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "c37_238"), 0, &c37) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "other"), 0, &oth) != 0) return IEC_ERR_PARSE;
    if (sntp) m->time_sync |= IEC_TSYNC_SNTP;
    if (ptp) m->time_sync |= IEC_TSYNC_PTP;
    if (c37) m->time_sync |= IEC_TSYNC_C37;
    if (oth) m->time_sync |= IEC_TSYNC_OTHER;
  }
  el = child_named(svc, "ClientServices");
  if (el) {
    m->cli_svc_seen = 1; /* 写了 ClientServices，后面按声明卡订阅 */
    int g = 0, gsse = 0, br = 0, ur = 0, lg = 0, sv = 0, ldn = 0, rgo = 0, rsv = 0;
    XmlEl *mc = child_named(el, "McSecurity");
    {
      XmlEl *c, *d;
      for (c = el->child; c; c = c->next) {
        if (strcmp(c->name, "TimeSyncProt") != 0 && strcmp(c->name, "McSecurity") != 0)
          return IEC_ERR_PARSE; /* ClientServices 只能有 TimeSyncProt / McSecurity */
        for (d = c->next; d; d = d->next)
          if (strcmp(d->name, c->name) == 0) return IEC_ERR_PARSE; /* 这两个子元素各只能一次 */
      }
    }
    if (scl_bool_def(attr(el, "goose"), 0, &g) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "gsse"), 0, &gsse) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "bufReport"), 0, &br) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "unbufReport"), 0, &ur) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "readLog"), 0, &lg) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "sv"), 0, &sv) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "supportsLdName"), 0, &ldn) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "rGOOSE"), 0, &rgo) != 0) return IEC_ERR_PARSE;
    if (scl_bool_def(attr(el, "rSV"), 0, &rsv) != 0) return IEC_ERR_PARSE;
    if (gsse || rgo || rsv) return IEC_ERR_PARSE; /* GSSE、R-GOOSE、R-SV 不在本库 */
    if (mc) {
      int sig = 0, enc = 0;
      if (scl_bool_def(attr(mc, "signature"), 0, &sig) != 0) return IEC_ERR_PARSE;
      if (scl_bool_def(attr(mc, "encryption"), 0, &enc) != 0) return IEC_ERR_PARSE;
      if (sig || enc) return IEC_ERR_PARSE; /* 客户端组播签名不在本库 */
    }
    {
      XmlEl *ts = child_named(el, "TimeSyncProt");
      int ict = 0;
      if (scl_bool_def(attr(el, "noIctBinding"), 0, &ict) != 0) return IEC_ERR_PARSE;
      if (ts) {
        int dummy = 0;
        if (scl_bool_def(attr(ts, "sntp"), 1, &dummy) != 0) return IEC_ERR_PARSE;
        if (scl_bool_def(attr(ts, "iec61850_9_3"), 0, &dummy) != 0) return IEC_ERR_PARSE;
        if (scl_bool_def(attr(ts, "c37_238"), 0, &dummy) != 0) return IEC_ERR_PARSE;
        if (scl_bool_def(attr(ts, "other"), 0, &dummy) != 0) return IEC_ERR_PARSE;
      }
    }
    if (g) m->cli_svc |= IEC_CLI_GOOSE;
    if (br) m->cli_svc |= IEC_CLI_BUF_RPT;
    if (ur) m->cli_svc |= IEC_CLI_UNBUF_RPT;
    if (lg) m->cli_svc |= IEC_CLI_READ_LOG;
    if (sv) m->cli_svc |= IEC_CLI_SV;
    if (ldn) m->cli_svc |= IEC_CLI_LDNAME;
    if (attr(el, "maxAttributes") && scl_u32(attr(el, "maxAttributes"), &m->cli_max_attr) != 0)
      return IEC_ERR_PARSE;
    if (attr(el, "maxReports") && scl_u32(attr(el, "maxReports"), &m->cli_max_rpt) != 0) return IEC_ERR_PARSE;
    if (attr(el, "maxGOOSE") && scl_u32(attr(el, "maxGOOSE"), &m->cli_max_goose) != 0) return IEC_ERR_PARSE;
    if (attr(el, "maxSMV") && scl_u32(attr(el, "maxSMV"), &m->cli_max_smv) != 0) return IEC_ERR_PARSE;
  }
  m->svc = bits;
  return IEC_OK;
}

/* PhysConn type：Connection / RedConn，或扩展 [A-Z][0-9A-Za-z-]*。 */
static int phys_conn_type_ok(const char *t) {
  const unsigned char *p;
  if (!t || !t[0]) return 0;
  if (strcmp(t, "Connection") == 0 || strcmp(t, "RedConn") == 0) return 1;
  if (t[0] < 'A' || t[0] > 'Z') return 0;
  for (p = (const unsigned char *)(t + 1); *p; p++) {
    if ((*p >= '0' && *p <= '9') || (*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') || *p == '-')
      continue;
    return 0;
  }
  return 1;
}

/* 读 PhysConn。type 必填且守枚举；同一 PhysConn 的 P type 不能重复。公开字段取第一条。 */
static int apply_phys(IecModel *m, XmlEl *cap) {
  XmlEl *pc, *p;
  int first = 1;
  if (!m || !cap) return IEC_OK;
  for (pc = cap->child; pc; pc = pc->next) {
    int seen_t = 0, seen_p = 0, seen_c = 0, seen_o = 0;
    XmlEl *q;
    if (strcmp(pc->name, "PhysConn") != 0) continue;
    if (!attr(pc, "type") || !phys_conn_type_ok(attr(pc, "type"))) return IEC_ERR_PARSE;
    if (first) {
      if (scl_copy(m->phys_type, sizeof(m->phys_type), attr(pc, "type")) != 0) return IEC_ERR_PARSE;
    }
    for (p = pc->child; p; p = p->next) {
      const char *t;
      if (strcmp(p->name, "P") != 0) continue;
      t = attr(p, "type");
      if (!t || !t[0] || !p->text || !p->text[0] || !scl_p_type_ok(t, 1)) return IEC_ERR_PARSE; /* tPAddr 不能空 */
      for (q = p->next; q; q = q->next) {
        if (strcmp(q->name, "P") == 0 && attr(q, "type") && strcmp(attr(q, "type"), t) == 0)
          return IEC_ERR_PARSE; /* uniquePTypeInPhysConn */
      }
      if (!first) continue;
      if (strcmp(t, "Type") == 0) {
        if (seen_t) return IEC_ERR_PARSE;
        seen_t = 1;
      } else if (strcmp(t, "Plug") == 0) {
        if (seen_p || scl_copy(m->phys_plug, sizeof(m->phys_plug), p->text) != 0) return IEC_ERR_PARSE;
        seen_p = 1;
      } else if (strcmp(t, "Cable") == 0) {
        if (seen_c || scl_copy(m->phys_cable, sizeof(m->phys_cable), p->text) != 0) return IEC_ERR_PARSE;
        seen_c = 1;
      } else if (strcmp(t, "Port") == 0) {
        if (seen_o || scl_copy(m->phys_port, sizeof(m->phys_port), p->text) != 0) return IEC_ERR_PARSE;
        seen_o = 1;
      } else {
        /* tExtensionPTypeEnum：扩展 P 跳过，不装入公开字段 */
      }
    }
    first = 0;
  }
  return IEC_OK;
}

/* 增加一条 ExtRef。intAddr 用 iec_model_find。
   m；ln 所在 LN；ex ExtRef 元素。 */
static int add_extref(IecModel *m, IecNode *ln, XmlEl *ex) {
  IecExtRef *arr;
  IecExtRef *e;
  const char *intaddr = attr(ex, "intAddr");
  char path[IEC_OBJREF_MAX];
  IecNode *dst = NULL;
  (void)ln;
  if (intaddr && intaddr[0]) {
    dst = iec_model_find(m, intaddr);
    if (!dst && m->nld) {
      {
        int pn = snprintf(path, sizeof(path), "%s/%s", m->lds[0].domain, intaddr);
        if (pn < 0 || (size_t)pn >= sizeof(path)) return IEC_ERR_PARSE;
        dst = iec_model_find(m, path);
      }
    }
    if (!dst) return IEC_ERR_PARSE; /* intAddr 对不上本地对象，装入失败 */
  }
  arr = (IecExtRef *)realloc(m->ext, (size_t)(m->nref + 1) * sizeof(IecExtRef));
  if (!arr) return IEC_ERR_NOMEM;
  m->ext = arr;
  e = &m->ext[m->nref++];
  memset(e, 0, sizeof(*e));
  e->dst = dst;
  if (m->scl_edition >= IEC_EDITION_2) {
    const char *iedn = attr(ex, "iedName");
    const char *ldi = attr(ex, "ldInst");
    const char *pre = attr(ex, "prefix");
    const char *cls = attr(ex, "lnClass");
    const char *inst = attr(ex, "lnInst");
    const char *cbn = attr(ex, "srcCBName");
    if (iedn && iedn[0] && strcmp(iedn, "@") != 0 && !name_ied_ok(iedn))
      return IEC_ERR_PARSE; /* ExtRef 的 iedName 只能是 IED 名或 @，不能是 None */
    if (ldi && ldi[0] && !name_ldinst_ok(ldi)) return IEC_ERR_PARSE;
    if (pre && !name_prefix_ok(pre)) return IEC_ERR_PARSE;
    if (cls && cls[0] && !name_lnclass_ok(cls)) return IEC_ERR_PARSE;
    if (inst && inst[0] && !name_lninst_ok(inst)) return IEC_ERR_PARSE;
    if (cbn && cbn[0] && !name_acsi_ok(cbn)) return IEC_ERR_PARSE;
    {
      const char *don = attr(ex, "doName");
      const char *dan = attr(ex, "daName");
      const char *pdo = attr(ex, "pDO");
      const char *pda = attr(ex, "pDA");
      const char *sldi = attr(ex, "srcLDInst");
      const char *spre = attr(ex, "srcPrefix");
      const char *scls = attr(ex, "srcLNClass");
      const char *sinst = attr(ex, "srcLNInst");
      const char *pln = attr(ex, "pLN");
      const char *pst = attr(ex, "pServT");
      if (don && don[0] && !name_fulldo_ok(don)) return IEC_ERR_PARSE;
      if (dan && dan[0] && !name_fullattr_ok(dan)) return IEC_ERR_PARSE;
      if (pdo && pdo[0] && !name_fulldo_ok(pdo)) return IEC_ERR_PARSE;
      if (pda && pda[0] && !name_fullattr_ok(pda)) return IEC_ERR_PARSE;
      if (sldi && sldi[0] && !name_ldinst_ok(sldi)) return IEC_ERR_PARSE;
      if (spre && !name_prefix_ok(spre)) return IEC_ERR_PARSE;
      if (scls && scls[0] && !name_lnclass_ok(scls)) return IEC_ERR_PARSE;
      if (sinst && sinst[0] && !name_lninst_ok(sinst)) return IEC_ERR_PARSE;
      if (pln && pln[0] && !name_lnclass_ok(pln)) return IEC_ERR_PARSE;
      if (pst && pst[0] && strcmp(pst, "Poll") != 0 && strcmp(pst, "Report") != 0 && strcmp(pst, "GOOSE") != 0 &&
          strcmp(pst, "SMV") != 0)
        return IEC_ERR_PARSE;
    }
  }
  if (scl_copy(e->ied, sizeof(e->ied), attr(ex, "iedName") ? attr(ex, "iedName") : "") != 0) return IEC_ERR_PARSE;
  if (scl_copy(e->ld, sizeof(e->ld), attr(ex, "ldInst") ? attr(ex, "ldInst") : "") != 0) return IEC_ERR_PARSE;
  {
    int nn = snprintf(e->ln, sizeof(e->ln), "%s%s%s", attr(ex, "prefix") ? attr(ex, "prefix") : "",
                      attr(ex, "lnClass") ? attr(ex, "lnClass") : "", attr(ex, "lnInst") ? attr(ex, "lnInst") : "");
    if (nn < 0 || (size_t)nn >= sizeof(e->ln)) return IEC_ERR_PARSE;
  }
  if (scl_copy(e->don, sizeof(e->don), attr(ex, "doName") ? attr(ex, "doName") : "") != 0) return IEC_ERR_PARSE;
  if (scl_copy(e->dan, sizeof(e->dan), attr(ex, "daName") ? attr(ex, "daName") : "") != 0) return IEC_ERR_PARSE;
  if (scl_copy(e->cb, sizeof(e->cb), attr(ex, "srcCBName") ? attr(ex, "srcCBName") : "") != 0) return IEC_ERR_PARSE;
  if (attr(ex, "serviceType") && attr(ex, "serviceType")[0]) {
    const char *st = attr(ex, "serviceType");
    if (strcmp(st, "Poll") != 0 && strcmp(st, "Report") != 0 && strcmp(st, "GOOSE") != 0 && strcmp(st, "SMV") != 0)
      return IEC_ERR_PARSE; /* serviceType 必须是 schema 枚举 */
  }
  if (scl_copy(e->svc, sizeof(e->svc), attr(ex, "serviceType") ? attr(ex, "serviceType") : "") != 0) return IEC_ERR_PARSE;
  if (attr(ex, "srcLDInst") && !e->ld[0] && scl_copy(e->ld, sizeof(e->ld), attr(ex, "srcLDInst")) != 0)
    return IEC_ERR_PARSE;
  return IEC_OK;
}

/* SCL 根 version/revision/release 是 schema（2007B4）；Header 是文档版本。
   xmlns 始终可以是 2003/SCL，不能单靠 xmlns 判断 Ed2。 */
static int load_header(IecModel *m, XmlEl *root) {
  XmlEl *h;
  if (!m || !root) return IEC_ERR_ARG;
  m->scl_edition = 0;
  m->scl_version[0] = 0;
  m->scl_revision[0] = 0;
  m->scl_release[0] = 0;
  m->scl_header_id[0] = 0;
  m->scl_ns_version[0] = 0;
  m->scl_ns_revision[0] = 0;
  m->scl_ns_release[0] = 0;
  if (attr(root, "version") && scl_copy(m->scl_ns_version, sizeof(m->scl_ns_version), attr(root, "version")) != 0)
    return IEC_ERR_PARSE;
  if (attr(root, "revision") && scl_copy(m->scl_ns_revision, sizeof(m->scl_ns_revision), attr(root, "revision")) != 0)
    return IEC_ERR_PARSE;
  if (attr(root, "release") && scl_copy(m->scl_ns_release, sizeof(m->scl_ns_release), attr(root, "release")) != 0)
    return IEC_ERR_PARSE;
  if (m->scl_ns_version[0] && !scl_schema_ver_ok(m->scl_ns_version)) return IEC_ERR_PARSE; /* tSclVersion */
  if (m->scl_ns_revision[0] && !scl_schema_rev_ok(m->scl_ns_revision)) return IEC_ERR_PARSE; /* tSclRevision */
  if (m->scl_ns_release[0]) {
    uint32_t rel = 0;
    if (scl_u32(m->scl_ns_release, &rel) != 0 || rel < 1 || rel > 255) return IEC_ERR_PARSE; /* tSclRelease */
  }
  if (strcmp(m->scl_ns_version, "2007") == 0 && !m->scl_ns_revision[0])
    return IEC_ERR_PARSE; /* 2007B / 2007B4 根上必须带 revision */
  m->scl_edition = iec_edition_from_scl(m->scl_ns_version, m->scl_ns_revision, m->scl_ns_release);
  /* xmlns 经常仍是 2003/SCL，不能当版本。schema 缺失时用最新档，不误判成 Ed1。 */
  if (!m->scl_edition) m->scl_edition = iec_edition_latest();
  if (scl_root_once(root, "Header") != IEC_OK) return IEC_ERR_PARSE; /* Header 必须恰好一个 */
  if (scl_root_once(root, "Communication") != IEC_OK) return IEC_ERR_PARSE;
  if (scl_root_once(root, "DataTypeTemplates") != IEC_OK) return IEC_ERR_PARSE;
  h = child_named(root, "Header");
  if (!h) return IEC_ERR_PARSE; /* schema 要求 Header */
  if (!attr(h, "id") || !attr(h, "id")[0]) return IEC_ERR_PARSE; /* Header 必须带 id */
  if (scl_copy(m->scl_header_id, sizeof(m->scl_header_id), attr(h, "id")) != 0) return IEC_ERR_PARSE;
  if (attr(h, "nameStructure") && attr(h, "nameStructure")[0] && strcmp(attr(h, "nameStructure"), "IEDName") != 0)
    return IEC_ERR_PARSE; /* 2003/2007 只保留 IEDName */
  if (attr(h, "version") && scl_copy(m->scl_version, sizeof(m->scl_version), attr(h, "version")) != 0)
    return IEC_ERR_PARSE;
  if (attr(h, "revision") && scl_copy(m->scl_revision, sizeof(m->scl_revision), attr(h, "revision")) != 0)
    return IEC_ERR_PARSE;
  if (attr(h, "release") && scl_copy(m->scl_release, sizeof(m->scl_release), attr(h, "release")) != 0)
    return IEC_ERR_PARSE;
  {
    XmlEl *hist = child_named(h, "History");
    if (hist) {
      XmlEl *a, *b;
      int any = 0;
      for (a = hist->child; a; a = a->next) {
        const char *ver, *rev, *when;
        if (strcmp(a->name, "Hitem") != 0) continue;
        any = 1;
        ver = attr(a, "version");
        rev = attr(a, "revision");
        when = attr(a, "when");
        if (!ver || !ver[0] || !rev || !when || !when[0]) return IEC_ERR_PARSE; /* Hitem 必填 version/revision/when */
        for (b = a->next; b; b = b->next) {
          const char *v2, *r2;
          if (strcmp(b->name, "Hitem") != 0) continue;
          v2 = attr(b, "version");
          r2 = attr(b, "revision");
          if (v2 && r2 && strcmp(ver, v2) == 0 && strcmp(rev, r2) == 0) return IEC_ERR_PARSE;
        }
      }
      if (!any) return IEC_ERR_PARSE; /* History 必须带 Hitem */
    }
  }
  return IEC_OK;
}

/* 树上任一节点名超过 Services nameLength 则失败。
   n 起始兄弟；cap 上限。 */
static int node_name_long(IecNode *n, uint16_t cap) {
  for (; n; n = n->next) {
    if (n->name && strlen(n->name) > cap) return 1;
    if (node_name_long(n->child, cap)) return 1;
  }
  return 0;
}

/* 名字超过 cap 则非 0。空名不算超长。 */
static int name_over(const char *s, size_t cap) {
  return s && strlen(s) > cap;
}

/* 后续是否全是字母或数字。allow_us 非 0 时还允许下划线。 */
static int name_tail_ok(const char *s, int allow_us) {
  const unsigned char *p;
  if (!s) return 0;
  for (p = (const unsigned char *)s; *p; p++) {
    if (*p >= '0' && *p <= '9') continue;
    if (*p >= 'A' && *p <= 'Z') continue;
    if (*p >= 'a' && *p <= 'z') continue;
    if (allow_us && *p == '_') continue;
    return 0;
  }
  return 1;
}

/* tAcsiName / tDataSetName / tCBName / tLogName：[A-Za-z][0-9A-Za-z_]* */
static int name_acsi_ok(const char *s) {
  if (!s || !s[0]) return 0;
  if (!((s[0] >= 'A' && s[0] <= 'Z') || (s[0] >= 'a' && s[0] <= 'z'))) return 0;
  return name_tail_ok(s + 1, 1);
}

/* tIEDName：字母开头，不能叫 None。 */
static int name_ied_ok(const char *s) {
  if (!name_acsi_ok(s) || name_over(s, 64)) return 0;
  if (strcmp(s, "None") == 0) return 0;
  return 1;
}

/* tDataName：[A-Z][0-9A-Za-z]*，没有下划线。 */
static int name_do_ok(const char *s) {
  if (!s || s[0] < 'A' || s[0] > 'Z') return 0;
  return name_tail_ok(s + 1, 0);
}

/* tAttributeNameEnum：预定义名，或 tRestrName1stL。SDO 走 tSubDataName，也是小写开头。 */
static int name_attr_ok(const char *s) {
  static const char *const pred[] = {"T",          "Test",           "Check",
                                     "SIUnit",     "Oper",           "SBO",
                                     "SBOw",       "Cancel",         "Addr",
                                     "PRIORITY",   "VID",            "APPID",
                                     "TransportInUse", "IPClassOfTraffic", "IPv6FlowLabel",
                                     "IPAddressLength", "IPAddress"};
  int i;
  if (!s || !s[0]) return 0;
  for (i = 0; i < (int)(sizeof(pred) / sizeof(pred[0])); i++)
    if (strcmp(s, pred[i]) == 0) return 1;
  if (s[0] < 'a' || s[0] > 'z') return 0;
  return name_tail_ok(s + 1, 0);
}

/* tSubDataName：小写字母开头，没有下划线。 */
static int name_sdo_ok(const char *s) {
  if (!s || s[0] < 'a' || s[0] > 'z') return 0;
  return name_tail_ok(s + 1, 0);
}

/* tLDInst：[A-Za-z0-9][0-9A-Za-z_]* */
static int name_ldinst_ok(const char *s) {
  if (!s || !s[0]) return 0;
  if (!((s[0] >= 'A' && s[0] <= 'Z') || (s[0] >= 'a' && s[0] <= 'z') || (s[0] >= '0' && s[0] <= '9')))
    return 0;
  return name_tail_ok(s + 1, 1);
}

/* tLDName：[A-Za-z][0-9A-Za-z_]* */
static int name_ldname_ok(const char *s) {
  return name_acsi_ok(s);
}

/* tAccessPointName：[A-Za-z0-9][0-9A-Za-z_]* */
static int name_ap_ok(const char *s) {
  return name_ldinst_ok(s);
}

/* tPrefix：空，或字母开头。 */
static int name_prefix_ok(const char *s) {
  if (!s || !s[0]) return 1;
  return name_acsi_ok(s);
}

/* tID：1 到 255 个非空白字符。 */
static int t_id_ok(const char *s) {
  const unsigned char *p;
  size_t n;
  if (!s || !s[0]) return 0;
  n = strlen(s);
  if (n > 255) return 0;
  for (p = (const unsigned char *)s; *p; p++)
    if (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') return 0;
  return 1;
}

/* tMessageID：1 到 129 个可见 ASCII。 */
static int msg_id_ok(const char *s) {
  const unsigned char *p;
  size_t n;
  if (!s || !s[0]) return 0;
  n = strlen(s);
  if (n > 129) return 0;
  for (p = (const unsigned char *)s; *p; p++)
    if (*p < 0x20 || *p > 0x7e) return 0;
  return 1;
}

/* tLNClassEnum：恰好 4 个大写字母。预定义 LLN0 末位是数字，也算合法。 */
static int name_lnclass_ok(const char *s) {
  int i;
  if (!s || strlen(s) != 4) return 0;
  if (strcmp(s, "LLN0") == 0) return 1;
  for (i = 0; i < 4; i++)
    if (s[i] < 'A' || s[i] > 'Z') return 0;
  return 1;
}

/* tLNInst：1 到 12 位数字。 */
static int name_lninst_ok(const char *s) {
  size_t n;
  const char *p;
  if (!s || !s[0]) return 0;
  n = strlen(s);
  if (n > 12) return 0;
  for (p = s; *p; p++)
    if (*p < '0' || *p > '9') return 0;
  return 1;
}

/* 名字后的 (数字) 下标。成功则把 *pp 移到闭括号后。 */
static int name_ix_suffix(const char **pp) {
  const char *p;
  if (!pp || !*pp) return 0;
  p = *pp;
  if (*p != '(') return 1;
  p++;
  if (*p < '0' || *p > '9') return 0;
  while (*p >= '0' && *p <= '9') p++;
  if (*p != ')') return 0;
  *pp = p + 1;
  return 1;
}

/* tFullDOName：大写 DO，可选一层小写 SDO 及 (ix)。 */
static int name_fulldo_ok(const char *s) {
  const char *p;
  size_t n;
  if (!s || s[0] < 'A' || s[0] > 'Z') return 0;
  p = s + 1;
  n = 1;
  while ((*p >= '0' && *p <= '9') || (*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) {
    n++;
    p++;
  }
  if (n > 12) return 0; /* tDataName 最长 12 */
  if (*p == 0) return 1;
  if (*p != '.') return 0;
  p++;
  if (*p < 'a' || *p > 'z') return 0;
  p++;
  n = 1;
  while ((*p >= '0' && *p <= '9') || (*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) {
    n++;
    p++;
  }
  if (n > 60) return 0; /* tSubDataName 最长 60 */
  if (!name_ix_suffix(&p)) return 0;
  return *p == 0;
}

/* tFullAttributeName：字母开头，可多层，每段可带 (ix)。 */
static int name_fullattr_ok(const char *s) {
  const char *p = s;
  if (!s || !s[0]) return 0;
  while (*p) {
    size_t n = 0;
    if (!((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z'))) return 0;
    p++;
    n = 1;
    while ((*p >= '0' && *p <= '9') || (*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) {
      n++;
      p++;
    }
    if (n > 60) return 0;
    if (!name_ix_suffix(&p)) return 0;
    if (*p == 0) return 1;
    if (*p != '.') return 0;
    p++;
    if (!*p) return 0;
  }
  return 0;
}

/* ix 没写合法；写了必须是无符号整数。 */
static int ix_attr_ok(const char *ixs) {
  uint32_t v = 0;
  if (!ixs) return 1;
  if (!ixs[0] || scl_u32(ixs, &v) != 0) return 0;
  return 1;
}

/* 两个 ix 都空，或文本相同。 */
static int ix_same(const char *a, const char *b) {
  int ae = !a || !a[0];
  int be = !b || !b[0];
  if (ae && be) return 1;
  if (ae || be) return 0;
  return strcmp(a, b) == 0;
}

/* tAssociationID：[0-9A-Za-z]+ */
static int name_associd_ok(const char *s) {
  const unsigned char *p;
  if (!s || !s[0]) return 0;
  for (p = (const unsigned char *)s; *p; p++) {
    if (*p >= '0' && *p <= '9') continue;
    if (*p >= 'A' && *p <= 'Z') continue;
    if (*p >= 'a' && *p <= 'z') continue;
    return 0;
  }
  return 1;
}

/* 按点号往下走。段末 (ix) 选数组元素。装载单线程，不用 strtok。
   n 起点；path 如 Mod.sub 或 Arr.stVal(1)。 */
static IecNode *walk_full_name(IecNode *n, const char *path) {
  const char *p = path;
  if (!n || !path || !path[0]) return NULL;
  while (n && *p) {
    char tok[IEC_MMS_ITEM_MAX];
    char ix[16];
    size_t i = 0, j = 0;
    int has_ix = 0;
    while (*p && *p != '.' && *p != '(') {
      if (i + 1 >= sizeof(tok)) return NULL;
      tok[i++] = *p++;
    }
    tok[i] = 0;
    if (!tok[0]) return NULL;
    if (*p == '(') {
      p++;
      while (*p && *p != ')') {
        if (j + 1 >= sizeof(ix) || *p < '0' || *p > '9') return NULL;
        ix[j++] = *p++;
      }
      if (*p != ')' || j == 0) return NULL;
      ix[j] = 0;
      p++;
      has_ix = 1;
    }
    if (*p == '.') p++;
    else if (*p) return NULL;
    n = iec_node_child_named(n, tok);
    if (has_ix) n = node_ix(n, ix);
  }
  return n;
}

/* 数组元素在树上的名字是十进制下标，不是 tAttributeName。 */
static int name_arr_ix(const char *s) {
  const char *p;
  if (!s || !s[0]) return 0;
  for (p = s; *p; p++)
    if (*p < '0' || *p > '9') return 0;
  return 1;
}

/* 按 SCL 2007 的 tDataName / tSubDataName / tAttributeNameEnum 限制数据树名字。
   LN 的直接子节点是 DO，最长 12 且大写开头；更深的 SDO、DA、BDA 最长 60。
   数组下标节点跳过属性名检查。
   n 起始兄弟；do_level 非 0 表示当前是 DO 层。 */
static int node_schema_long(IecNode *n, int do_level) {
  for (; n; n = n->next) {
    size_t cap = do_level ? 12u : 60u;
    if (name_arr_ix(n->name)) {
      if (node_schema_long(n->child, 0)) return 1;
      continue;
    }
    if (name_over(n->name, cap)) return 1;
    if (do_level) {
      if (!name_do_ok(n->name)) return 1;
    } else if (!name_attr_ok(n->name))
      return 1;
    if (node_schema_long(n->child, 0)) return 1;
  }
  return 0;
}

/* 日志名是否等于某个逻辑节点名。没写 Log@name 时库用 LN 名当日志名。 */
static int log_name_is_ln(IecModel *m, const char *name) {
  int i;
  if (!m || !name) return 0;
  for (i = 0; i < m->nld; i++) {
    IecNode *ln;
    for (ln = m->lds[i].lns; ln; ln = ln->next)
      if (ln->name && strcmp(ln->name, name) == 0) return 1;
  }
  return 0;
}

/* 2007 起的 schema 名长：不写 Services 也要守。Ed1 的 2003 XSD 没有这些上限。
   Ed2.1 起 AccessPoint 最长 32。 */
static int schema_names_ok(IecModel *m) {
  int i, ed;
  if (!m) return IEC_ERR_ARG;
  ed = m->scl_edition;
  if (ed < IEC_EDITION_2) return IEC_OK; /* Ed1 只受缓冲和 Services nameLength 限制 */
  if (name_over(m->ied, 64) || name_over(m->ap, ed >= IEC_EDITION_2_1 ? 32u : 64u)) return IEC_ERR_PARSE;
  if (!name_ied_ok(m->ied) || !name_ap_ok(m->ap)) return IEC_ERR_PARSE;
  for (i = 0; i < m->nld; i++) {
    IecNode *ln;
    char def[IEC_MMS_DOMAIN_MAX];
    int dn;
    if (name_over(m->lds[i].inst, 64) || name_over(m->lds[i].domain, 64)) return IEC_ERR_PARSE;
    if (!name_ldinst_ok(m->lds[i].inst)) return IEC_ERR_PARSE;
    dn = snprintf(def, sizeof(def), "%s%s", m->ied, m->lds[i].inst ? m->lds[i].inst : "");
    if (dn < 0 || (size_t)dn >= sizeof(def)) return IEC_ERR_PARSE;
    if (m->lds[i].domain && strcmp(m->lds[i].domain, def) != 0 && !name_ldname_ok(m->lds[i].domain))
      return IEC_ERR_PARSE; /* 写了 ldName 就要守 tLDName */
    for (ln = m->lds[i].lns; ln; ln = ln->next) {
      if (node_schema_long(ln->child, 1)) return IEC_ERR_PARSE;
    }
  }
  for (i = 0; i < m->nset; i++) {
    const char *nm = m->sets[i] ? m->sets[i]->name : NULL;
    if (nm && name_over(nm, 32)) return IEC_ERR_PARSE; /* tDataSetName */
    if (nm && !name_acsi_ok(nm)) return IEC_ERR_PARSE;
  }
  for (i = 0; i < m->nrcb; i++) {
    const char *rn = m->rcbs[i].name;
    size_t n, base;
    if (!rn) continue;
    if (!name_acsi_ok(rn)) return IEC_ERR_PARSE;
    n = strlen(rn);
    if (n <= 32) continue;
    /* 带序号的实例名是 SCL 名加数字，SCL 名本身仍须不超过 32。 */
    base = n;
    while (base && rn[base - 1] >= '0' && rn[base - 1] <= '9') base--;
    if (base == n || base > 32) return IEC_ERR_PARSE;
  }
  for (i = 0; i < m->ngse; i++) {
    if (name_over(m->gses[i].name, 32)) return IEC_ERR_PARSE;
    if (m->gses[i].name && !name_acsi_ok(m->gses[i].name)) return IEC_ERR_PARSE;
  }
  for (i = 0; i < m->nsv; i++) {
    if (name_over(m->svs[i].name, 32)) return IEC_ERR_PARSE;
    if (m->svs[i].name && !name_acsi_ok(m->svs[i].name)) return IEC_ERR_PARSE;
  }
  for (i = 0; i < m->nlcb; i++) {
    if (name_over(m->lcbs[i].name, 32)) return IEC_ERR_PARSE;
    if (m->lcbs[i].name && !name_acsi_ok(m->lcbs[i].name)) return IEC_ERR_PARSE;
    if (name_over(m->lcbs[i].log_ref, 32)) return IEC_ERR_PARSE; /* tLogName */
    if (m->lcbs[i].log_ref[0] && !log_name_is_ln(m, m->lcbs[i].log_ref) && !name_acsi_ok(m->lcbs[i].log_ref))
      return IEC_ERR_PARSE;
  }
  for (i = 0; i < m->nlog; i++) {
    const char *lnm = m->logs[i].name;
    if (!lnm) continue;
    if (log_name_is_ln(m, lnm)) continue; /* 缺省日志名跟 LN，按 LN 名长 */
    if (name_over(lnm, 32) || !name_acsi_ok(lnm)) return IEC_ERR_PARSE;
  }
  return IEC_OK;
}

/* 写了布尔属性就必须是 true/false/1/0。没写返回成功。 */
static int bool_attr_ok(XmlEl *e, const char *k) {
  int v = 0;
  if (!e || !k) return IEC_ERR_PARSE;
  return scl_bool_attr(attr(e, k), &v) < 0 ? IEC_ERR_PARSE : IEC_OK;
}

/* 同一 DA/BDA 下 Val 的 sGroup 不能重复。没写 sGroup 的 Val 不参与这项检查。 */
static int vals_sg_unique(XmlEl *el) {
  XmlEl *a, *b;
  if (!el) return IEC_ERR_PARSE;
  for (a = el->child; a; a = a->next) {
    const char *sa;
    if (strcmp(a->name, "Val") != 0) continue;
    sa = attr(a, "sGroup");
    if (!sa || !sa[0]) continue;
    for (b = a->next; b; b = b->next) {
      const char *sb;
      if (strcmp(b->name, "Val") != 0) continue;
      sb = attr(b, "sGroup");
      if (sb && strcmp(sa, sb) == 0) return IEC_ERR_PARSE;
    }
  }
  return IEC_OK;
}

/* ProtNs 必须有正文；同一父节点下 type+正文不能重复。没写 type 按 8-MMS。 */
static int protns_unique(XmlEl *el) {
  XmlEl *a, *b;
  if (!el) return IEC_ERR_PARSE;
  for (a = el->child; a; a = a->next) {
    const char *ta, *xa;
    if (strcmp(a->name, "ProtNs") != 0) continue;
    xa = a->text ? a->text : "";
    if (!xa[0]) return IEC_ERR_PARSE;
    ta = attr(a, "type");
    if (!ta || !ta[0]) ta = "8-MMS";
    for (b = a->next; b; b = b->next) {
      const char *tb, *xb;
      if (strcmp(b->name, "ProtNs") != 0) continue;
      xb = b->text ? b->text : "";
      tb = attr(b, "type");
      if (!tb || !tb[0]) tb = "8-MMS";
      if (strcmp(ta, tb) == 0 && strcmp(xa, xb) == 0) return IEC_ERR_PARSE;
    }
  }
  return IEC_OK;
}

/* valKind 没写可以；写了只能是 Set、RO、Conf、Spec。 */
static int valkind_attr_ok(XmlEl *e) {
  const char *vk;
  if (!e) return IEC_ERR_PARSE;
  vk = attr(e, "valKind");
  if (!vk || !vk[0]) return IEC_OK;
  if (strcmp(vk, "Set") == 0 || strcmp(vk, "RO") == 0 || strcmp(vk, "Conf") == 0 || strcmp(vk, "Spec") == 0)
    return IEC_OK;
  return IEC_ERR_PARSE;
}

/* Enum / Struct 必须带 type；PhyComAddr 没写 type 时由库展开。 */
static int attr_type_ok(const char *btype, const char *type) {
  int kind = iec_kind_from_btype(btype);
  if (kind < 0) return IEC_ERR_PARSE;
  if (kind == IEC_KIND_ENUM && (!type || !type[0])) return IEC_ERR_PARSE;
  if (kind == IEC_KIND_STRUCT && (!btype || strcmp(btype, "PhyComAddr") != 0) && (!type || !type[0]))
    return IEC_ERR_PARSE;
  return IEC_OK;
}

/* DataTypeTemplates 的必填子节点、唯一名和 2007 字符。未实例化的类型也检查。
   m；templates DataTypeTemplates。 */
static int templates_schema_ok(IecModel *m, XmlEl *templates) {
  XmlEl *t, *c, *d;
  int ed2, nln = 0, ndot = 0;
  if (!m || !templates) return IEC_ERR_PARSE;
  ed2 = m->scl_edition >= IEC_EDITION_2;
  for (t = templates->child; t; t = t->next) {
    if (strcmp(t->name, "LNodeType") == 0) nln++;
    else if (strcmp(t->name, "DOType") == 0) ndot++;
  }
  if (nln < 1 || ndot < 1) return IEC_ERR_PARSE; /* DataTypeTemplates 至少有 LNodeType 和 DOType */
  for (t = templates->child; t; t = t->next) {
    if (strcmp(t->name, "LNodeType") == 0) {
      int ndo = 0;
      const char *cls = attr(t, "lnClass");
      if (!cls || !cls[0]) return IEC_ERR_PARSE; /* LNodeType 必须带 lnClass */
      if (ed2 && !name_lnclass_ok(cls)) return IEC_ERR_PARSE;
      for (c = t->child; c; c = c->next) {
        const char *nm, *ty;
        if (strcmp(c->name, "DO") != 0) continue;
        ndo++;
        nm = attr(c, "name");
        ty = attr(c, "type");
        if (!nm || !nm[0] || !ty || !ty[0]) return IEC_ERR_PARSE; /* DO 必须带 name 和 type */
        if (ed2 && (name_over(nm, 12) || !name_do_ok(nm))) return IEC_ERR_PARSE;
        if (bool_attr_ok(c, "transient") != IEC_OK) return IEC_ERR_PARSE;
        for (d = c->next; d; d = d->next) {
          if (strcmp(d->name, "DO") == 0 && attr(d, "name") && strcmp(attr(d, "name"), nm) == 0)
            return IEC_ERR_PARSE; /* 同一 LNodeType 的 DO 名不能重复 */
        }
      }
      if (ndo < 1) return IEC_ERR_PARSE; /* LNodeType 至少有一个 DO */
    } else if (strcmp(t->name, "DOType") == 0) {
      if (!cdc_ok(attr(t, "cdc"))) return IEC_ERR_PARSE; /* 未用到的 DOType 也要带 cdc */
      for (c = t->child; c; c = c->next) {
        const char *nm;
        if (strcmp(c->name, "DA") != 0 && strcmp(c->name, "SDO") != 0) continue;
        nm = attr(c, "name");
        if (!nm || !nm[0]) return IEC_ERR_PARSE;
        for (d = c->next; d; d = d->next) {
          if ((strcmp(d->name, "DA") == 0 || strcmp(d->name, "SDO") == 0) && attr(d, "name") &&
              strcmp(attr(d, "name"), nm) == 0)
            return IEC_ERR_PARSE; /* 同一 DOType 的 DA/SDO 名不能重复 */
        }
        if (strcmp(c->name, "SDO") == 0) {
          const char *ty = attr(c, "type");
          const char *sfc = attr(c, "fc");
          if (!ty || !ty[0]) return IEC_ERR_PARSE; /* SDO 必须带 type */
          if (sfc && sfc[0] && !fc_scl(sfc)) return IEC_ERR_PARSE;
          if (ed2 && (name_over(nm, 60) || !name_sdo_ok(nm))) return IEC_ERR_PARSE;
        } else {
          const char *btype = attr(c, "bType");
          const char *ty = attr(c, "type");
          if (!btype || !btype[0] || !fc_scl(attr(c, "fc"))) return IEC_ERR_PARSE; /* DA 必须带 bType 和 fc */
          if (attr_type_ok(btype, ty) != IEC_OK) return IEC_ERR_PARSE;
          if (ed2 && (name_over(nm, 60) || !name_attr_ok(nm))) return IEC_ERR_PARSE;
          if (bool_attr_ok(c, "dchg") != IEC_OK || bool_attr_ok(c, "qchg") != IEC_OK ||
              bool_attr_ok(c, "dupd") != IEC_OK || bool_attr_ok(c, "valImport") != IEC_OK)
            return IEC_ERR_PARSE;
          if (valkind_attr_ok(c) != IEC_OK) return IEC_ERR_PARSE;
          if (vals_sg_unique(c) != IEC_OK) return IEC_ERR_PARSE;
          if (protns_unique(c) != IEC_OK) return IEC_ERR_PARSE;
        }
      }
    } else if (strcmp(t->name, "DAType") == 0) {
      int nbda = 0;
      for (c = t->child; c; c = c->next) {
        const char *nm, *btype, *ty;
        if (strcmp(c->name, "BDA") != 0) continue;
        nbda++;
        nm = attr(c, "name");
        btype = attr(c, "bType");
        ty = attr(c, "type");
        if (!nm || !nm[0] || !btype || !btype[0]) return IEC_ERR_PARSE; /* BDA 必须带 name 和 bType */
        if (attr_type_ok(btype, ty) != IEC_OK) return IEC_ERR_PARSE;
        if (ed2 && (name_over(nm, 60) || !name_attr_ok(nm))) return IEC_ERR_PARSE;
        if (bool_attr_ok(c, "valImport") != IEC_OK) return IEC_ERR_PARSE;
        if (valkind_attr_ok(c) != IEC_OK) return IEC_ERR_PARSE;
        if (vals_sg_unique(c) != IEC_OK) return IEC_ERR_PARSE;
        for (d = c->next; d; d = d->next) {
          if (strcmp(d->name, "BDA") == 0 && attr(d, "name") && strcmp(attr(d, "name"), nm) == 0)
            return IEC_ERR_PARSE; /* 同一 DAType 的 BDA 名不能重复 */
        }
      }
      if (nbda < 1) return IEC_ERR_PARSE; /* DAType 至少有一个 BDA */
      if (protns_unique(t) != IEC_OK) return IEC_ERR_PARSE;
    } else if (strcmp(t->name, "EnumType") == 0) {
      int nev = 0;
      for (c = t->child; c; c = c->next)
        if (strcmp(c->name, "EnumVal") == 0) nev++;
      if (nev < 1) return IEC_ERR_PARSE; /* EnumType 至少有一个 EnumVal */
    }
  }
  return IEC_OK;
}

/* tPrivate 必须带非空 type。整棵 SCL 都查。 */
static int private_ok(XmlEl *e) {
  for (; e; e = e->next) {
    if (strcmp(e->name, "Private") == 0) {
      const char *t = attr(e, "type");
      if (!t || !t[0]) return IEC_ERR_PARSE;
    }
    if (e->child && private_ok(e->child) != IEC_OK) return IEC_ERR_PARSE;
  }
  return IEC_OK;
}

/* 子元素名是否在允许表里。Text/Private 由调用方一并列入。 */
static int xml_name_in(const char *nm, const char *const *ok) {
  int i;
  if (!nm || !ok) return 0;
  for (i = 0; ok[i]; i++)
    if (strcmp(nm, ok[i]) == 0) return 1;
  return 0;
}

/* 命名空间属性和 schemaLocation 允许留下；它们不是 SCL 业务属性。 */
static int xml_ns_attr(const char *k) {
  return k && (strcmp(k, "xmlns") == 0 || strcmp(k, "schemaLocation") == 0 ||
               strcmp(k, "noNamespaceSchemaLocation") == 0);
}

/* 2007B4：该元素不能带 schema 没有的属性。本库已读的 OptFields.segmentation、
   SmvOpts.sampleMode/dataRef、SDO.fc 仍允许。
   el XML 元素。 */
static int xml_schema_attrs(XmlEl *el) {
  XmlAttr *a;
  const char *const *ok = NULL;
  static const char *const kNone[] = {NULL};
  static const char *const kScl[] = {"version", "revision", "release", NULL};
  static const char *const kHeader[] = {"id", "version", "revision", "toolID", "nameStructure", NULL};
  static const char *const kHitem[] = {"version", "revision", "when", "who", "what", "why", NULL};
  static const char *const kText[] = {"source", NULL};
  static const char *const kPriv[] = {"type", "source", NULL};
  static const char *const kIed[] = {"name", "desc", "type", "manufacturer", "configVersion", "originalSclVersion",
                                     "originalSclRevision", "originalSclRelease", "engRight", "owner", NULL};
  static const char *const kSvc[] = {"nameLength", NULL};
  static const char *const kAp[] = {"name", "desc", "router", "clock", "kdc", NULL};
  static const char *const kSrv[] = {"desc", "timeout", NULL};
  static const char *const kAuth[] = {"none", "password", "weak", "strong", "certificate", NULL};
  static const char *const kLd[] = {"desc", "inst", "ldName", NULL};
  static const char *const kLn[] = {"desc", "lnType", "prefix", "lnClass", "inst", NULL};
  static const char *const kLn0[] = {"desc", "lnType", "lnClass", "inst", NULL};
  static const char *const kDoi[] = {"name", "desc", "ix", "accessControl", NULL};
  static const char *const kSdi[] = {"name", "desc", "ix", "sAddr", NULL};
  static const char *const kDai[] = {"name", "desc", "sAddr", "valKind", "ix", "valImport", NULL};
  static const char *const kDs[] = {"name", "desc", NULL};
  static const char *const kFcda[] = {"ldInst", "prefix", "lnClass", "lnInst", "doName", "daName", "fc", "ix", NULL};
  static const char *const kRcb[] = {"name", "desc", "datSet", "intgPd", "rptID", "confRev", "buffered", "bufTime",
                                     "indexed", NULL};
  static const char *const kTrg[] = {"dchg", "qchg", "dupd", "period", "gi", NULL};
  static const char *const kOpt[] = {"seqNum", "timeStamp", "dataSet", "reasonCode", "dataRef", "entryID", "configRef",
                                     "bufOvfl", "segmentation", NULL};
  static const char *const kRptEna[] = {"desc", "max", NULL};
  static const char *const kCln[] = {"desc", "iedName", "ldInst", "prefix", "lnClass", "lnInst", "apRef", NULL};
  static const char *const kGse[] = {"name", "desc", "datSet", "confRev", "type", "appID", "fixedOffs", "securityEnable",
                                     NULL};
  static const char *const kSvcb[] = {"name", "desc", "datSet", "confRev", "smvID", "multicast", "smpRate", "nofASDU",
                                      "smpMod", "securityEnable", NULL};
  static const char *const kSmvOpt[] = {"refreshTime", "sampleSynchronized", "sampleRate", "dataSet", "dataRef",
                                        "security", "timestamp", "synchSourceId", "sampleMode", NULL};
  static const char *const kLcb[] = {"name", "desc", "datSet", "intgPd", "ldInst", "prefix", "lnClass", "lnInst",
                                     "logName", "logEna", "reasonCode", "bufTime", NULL};
  static const char *const kInp[] = {"desc", NULL};
  static const char *const kExt[] = {"desc", "iedName", "ldInst", "prefix", "lnClass", "lnInst", "doName", "daName",
                                     "intAddr", "serviceType", "srcLDInst", "srcPrefix", "srcLNClass", "srcLNInst",
                                     "srcCBName", "pServT", "pLN", "pDO", "pDA", NULL};
  static const char *const kIedNm[] = {"apRef", "ldInst", "prefix", "lnClass", "lnInst", NULL};
  static const char *const kSg[] = {"desc", "numOfSGs", "actSG", "resvTms", NULL};
  static const char *const kLog[] = {"name", "desc", NULL};
  static const char *const kAssoc[] = {"desc", "iedName", "ldInst", "prefix", "lnClass", "lnInst", "kind",
                                       "associationID", NULL};
  static const char *const kSrvAt[] = {"desc", "apName", NULL};
  static const char *const kKdc[] = {"iedName", "apName", NULL};
  static const char *const kProto[] = {"mustUnderstand", NULL};
  static const char *const kVal[] = {"sGroup", NULL};
  static const char *const kProt[] = {"type", NULL};
  static const char *const kComm[] = {"desc", NULL};
  static const char *const kSub[] = {"name", "desc", "type", NULL};
  static const char *const kCap[] = {"desc", "iedName", "apName", "redProt", NULL};
  static const char *const kCbAddr[] = {"desc", "ldInst", "cbName", NULL};
  static const char *const kP[] = {"type", NULL};
  static const char *const kPhy[] = {"desc", "type", NULL};
  static const char *const kDur[] = {"unit", "multiplier", NULL};
  static const char *const kLnt[] = {"id", "desc", "iedType", "lnClass", NULL};
  static const char *const kDo[] = {"name", "desc", "type", "accessControl", "transient", NULL};
  static const char *const kDot[] = {"id", "desc", "iedType", "cdc", NULL};
  static const char *const kSdo[] = {"name", "desc", "type", "count", "fc", NULL};
  static const char *const kDa[] = {"name", "desc", "sAddr", "bType", "valKind", "type", "count", "valImport", "dchg",
                                    "qchg", "dupd", "fc", NULL};
  static const char *const kBda[] = {"name", "desc", "sAddr", "bType", "valKind", "type", "count", "valImport", NULL};
  static const char *const kDat[] = {"id", "desc", "iedType", NULL};
  static const char *const kEnum[] = {"id", "desc", NULL};
  static const char *const kEnumV[] = {"ord", "desc", NULL};
  static const char *const kSs[] = {"name", "desc", NULL};
  static const char *const kVl[] = {"name", "desc", "nomFreq", "numPhases", NULL};
  static const char *const kBayA[] = {"name", "desc", NULL};
  static const char *const kCeA[] = {"name", "desc", "virtual", "type", NULL};
  static const char *const kSubEqA[] = {"name", "desc", "phase", "virtual", NULL};
  static const char *const kPtrA[] = {"name", "desc", "virtual", "type", NULL};
  static const char *const kPtwA[] = {"name", "desc", "virtual", "type", NULL};
  static const char *const kTapA[] = {"name", "desc", "type", "virtual", NULL};
  static const char *const kGeA[] = {"name", "desc", "virtual", "type", NULL};
  static const char *const kFnA[] = {"name", "desc", "type", NULL};
  static const char *const kLndA[] = {"desc", "iedName", "ldInst", "prefix", "lnClass", "lnInst", "lnType", NULL};
  static const char *const kCnodeA[] = {"name", "desc", "pathName", NULL};
  static const char *const kTermA[] = {"desc", "name", "connectivityNode", "substationName", "voltageLevelName",
                                       "bayName", "cNodeName", "lineName", "processName", NULL};
  static const char *const kLineA[] = {"name", "desc", "type", "nomFreq", "numPhases", NULL};
  static const char *const kProcA[] = {"name", "desc", "type", NULL};
  static const char *const kVoltA[] = {"unit", "multiplier", NULL};
  static const char *const kCertA[] = {"name", "desc", "xferNumber", "serialNumber", NULL};
  static const char *const kCertNA[] = {"commonName", "idHierarchy", NULL};
  if (!el || !el->name) return IEC_ERR_PARSE;
  if (strcmp(el->name, "SCL") == 0) ok = kScl;
  else if (strcmp(el->name, "Header") == 0) ok = kHeader;
  else if (strcmp(el->name, "History") == 0) ok = kNone;
  else if (strcmp(el->name, "Hitem") == 0) ok = kHitem;
  else if (strcmp(el->name, "Text") == 0) ok = kText;
  else if (strcmp(el->name, "Private") == 0) ok = kPriv;
  else if (strcmp(el->name, "IED") == 0) ok = kIed;
  else if (strcmp(el->name, "Services") == 0) ok = kSvc;
  else if (strcmp(el->name, "AccessPoint") == 0) ok = kAp;
  else if (strcmp(el->name, "Server") == 0) ok = kSrv;
  else if (strcmp(el->name, "Authentication") == 0) ok = kAuth;
  else if (strcmp(el->name, "LDevice") == 0) ok = kLd;
  else if (strcmp(el->name, "LN") == 0) ok = kLn;
  else if (strcmp(el->name, "LN0") == 0) ok = kLn0;
  else if (strcmp(el->name, "DOI") == 0) ok = kDoi;
  else if (strcmp(el->name, "SDI") == 0) ok = kSdi;
  else if (strcmp(el->name, "DAI") == 0) ok = kDai;
  else if (strcmp(el->name, "DataSet") == 0) ok = kDs;
  else if (strcmp(el->name, "FCDA") == 0) ok = kFcda;
  else if (strcmp(el->name, "ReportControl") == 0) ok = kRcb;
  else if (strcmp(el->name, "TrgOps") == 0) ok = kTrg;
  else if (strcmp(el->name, "OptFields") == 0) ok = kOpt;
  else if (strcmp(el->name, "RptEnabled") == 0) ok = kRptEna;
  else if (strcmp(el->name, "ClientLN") == 0) ok = kCln;
  else if (strcmp(el->name, "GSEControl") == 0) ok = kGse;
  else if (strcmp(el->name, "SampledValueControl") == 0) ok = kSvcb;
  else if (strcmp(el->name, "SmvOpts") == 0) ok = kSmvOpt;
  else if (strcmp(el->name, "LogControl") == 0) ok = kLcb;
  else if (strcmp(el->name, "Inputs") == 0) ok = kInp;
  else if (strcmp(el->name, "ExtRef") == 0) ok = kExt;
  else if (strcmp(el->name, "IEDName") == 0) ok = kIedNm;
  else if (strcmp(el->name, "SettingControl") == 0) ok = kSg;
  else if (strcmp(el->name, "Log") == 0) ok = kLog;
  else if (strcmp(el->name, "Association") == 0) ok = kAssoc;
  else if (strcmp(el->name, "ServerAt") == 0) ok = kSrvAt;
  else if (strcmp(el->name, "KDC") == 0) ok = kKdc;
  else if (strcmp(el->name, "Protocol") == 0) ok = kProto;
  else if (strcmp(el->name, "Val") == 0) ok = kVal;
  else if (strcmp(el->name, "ProtNs") == 0) ok = kProt;
  else if (strcmp(el->name, "AccessControl") == 0) ok = kNone;
  else if (strcmp(el->name, "Communication") == 0) ok = kComm;
  else if (strcmp(el->name, "SubNetwork") == 0) ok = kSub;
  else if (strcmp(el->name, "ConnectedAP") == 0) ok = kCap;
  else if (strcmp(el->name, "Address") == 0) ok = kNone;
  else if (strcmp(el->name, "GSE") == 0 || strcmp(el->name, "SMV") == 0) ok = kCbAddr;
  else if (strcmp(el->name, "P") == 0) ok = kP;
  else if (strcmp(el->name, "PhysConn") == 0) ok = kPhy;
  else if (strcmp(el->name, "MinTime") == 0 || strcmp(el->name, "MaxTime") == 0 || strcmp(el->name, "BitRate") == 0)
    ok = kDur;
  else if (strcmp(el->name, "DataTypeTemplates") == 0) ok = kNone;
  else if (strcmp(el->name, "LNodeType") == 0) ok = kLnt;
  else if (strcmp(el->name, "DO") == 0) ok = kDo;
  else if (strcmp(el->name, "DOType") == 0) ok = kDot;
  else if (strcmp(el->name, "SDO") == 0) ok = kSdo;
  else if (strcmp(el->name, "DA") == 0) ok = kDa;
  else if (strcmp(el->name, "BDA") == 0) ok = kBda;
  else if (strcmp(el->name, "DAType") == 0) ok = kDat;
  else if (strcmp(el->name, "EnumType") == 0) ok = kEnum;
  else if (strcmp(el->name, "EnumVal") == 0) ok = kEnumV;
  else if (strcmp(el->name, "Substation") == 0) ok = kSs;
  else if (strcmp(el->name, "VoltageLevel") == 0) ok = kVl;
  else if (strcmp(el->name, "Bay") == 0) ok = kBayA;
  else if (strcmp(el->name, "ConductingEquipment") == 0) ok = kCeA;
  else if (strcmp(el->name, "SubEquipment") == 0) ok = kSubEqA;
  else if (strcmp(el->name, "PowerTransformer") == 0) ok = kPtrA;
  else if (strcmp(el->name, "TransformerWinding") == 0) ok = kPtwA;
  else if (strcmp(el->name, "TapChanger") == 0) ok = kTapA;
  else if (strcmp(el->name, "GeneralEquipment") == 0) ok = kGeA;
  else if (strcmp(el->name, "Function") == 0 || strcmp(el->name, "SubFunction") == 0 ||
           strcmp(el->name, "EqFunction") == 0 || strcmp(el->name, "EqSubFunction") == 0)
    ok = kFnA;
  else if (strcmp(el->name, "LNode") == 0) ok = kLndA;
  else if (strcmp(el->name, "ConnectivityNode") == 0) ok = kCnodeA;
  else if (strcmp(el->name, "Terminal") == 0 || strcmp(el->name, "NeutralPoint") == 0) ok = kTermA;
  else if (strcmp(el->name, "Line") == 0) ok = kLineA;
  else if (strcmp(el->name, "Process") == 0) ok = kProcA;
  else if (strcmp(el->name, "Voltage") == 0) ok = kVoltA;
  else if (strcmp(el->name, "GOOSESecurity") == 0 || strcmp(el->name, "SMVSecurity") == 0) ok = kCertA;
  else if (strcmp(el->name, "Subject") == 0 || strcmp(el->name, "IssuerName") == 0) ok = kCertNA;
  if (!ok) return IEC_ERR_PARSE; /* 未登记的元素名装入失败 */
  for (a = el->attr; a; a = a->next) {
    if (!a->k || xml_ns_attr(a->k)) continue;
    if (!xml_name_in(a->k, ok)) return IEC_ERR_PARSE; /* 未知属性装入失败 */
  }
  return IEC_OK;
}

/* 2007B4：该元素下不能出现 schema 没有的子元素。ln0 非 0 表示 LN0。
   el；ln0。 */
static int xml_schema_kids(XmlEl *el, int ln0) {
  XmlEl *c;
  const char *const *ok = NULL;
  static const char *const kScl[] = {"Text", "Private", "Header", "Substation", "Communication", "IED",
                                     "DataTypeTemplates", "Line", "Process", NULL};
  static const char *const kHeader[] = {"Text", "Private", "History", NULL};
  static const char *const kHist[] = {"Hitem", NULL};
  static const char *const kIed[] = {"Text", "Private", "Services", "AccessPoint", "KDC", NULL};
  static const char *const kAp[] = {"Text", "Private", "Server", "LN", "ServerAt", "Services", "GOOSESecurity",
                                    "SMVSecurity", NULL};
  static const char *const kSrv[] = {"Text", "Private", "Authentication", "LDevice", "Association", NULL};
  static const char *const kLd[] = {"Text", "Private", "LN0", "LN", "AccessControl", NULL};
  static const char *const kLn[] = {"Text", "Private", "DataSet", "ReportControl", "LogControl", "DOI", "Inputs", "Log",
                                    NULL};
  static const char *const kLn0[] = {"Text",     "Private", "DataSet", "ReportControl", "LogControl", "DOI",
                                     "Inputs",   "Log",     "GSEControl", "SampledValueControl", "SettingControl", NULL};
  static const char *const kDoi[] = {"Text", "Private", "SDI", "DAI", NULL};
  static const char *const kDai[] = {"Text", "Private", "Val", NULL};
  static const char *const kDs[] = {"Text", "Private", "FCDA", NULL};
  static const char *const kRcb[] = {"Text", "Private", "TrgOps", "OptFields", "RptEnabled", NULL};
  static const char *const kRptEna[] = {"Text", "Private", "ClientLN", NULL};
  static const char *const kGse[] = {"Text", "Private", "IEDName", "Protocol", NULL};
  static const char *const kSvcb[] = {"Text", "Private", "IEDName", "SmvOpts", "Protocol", NULL};
  static const char *const kLcb[] = {"Text", "Private", "TrgOps", NULL};
  static const char *const kInp[] = {"Text", "Private", "ExtRef", NULL};
  static const char *const kLeaf[] = {"Text", "Private", NULL};
  static const char *const kComm[] = {"Text", "Private", "SubNetwork", NULL};
  static const char *const kSub[] = {"Text", "Private", "BitRate", "ConnectedAP", NULL};
  static const char *const kCap[] = {"Text", "Private", "Address", "GSE", "SMV", "PhysConn", NULL};
  static const char *const kAddr[] = {"Text", "Private", "P", NULL};
  static const char *const kGseAddr[] = {"Text", "Private", "Address", "MinTime", "MaxTime", NULL};
  static const char *const kTpl[] = {"Text", "Private", "LNodeType", "DOType", "DAType", "EnumType", NULL};
  static const char *const kLnt[] = {"Text", "Private", "DO", NULL};
  static const char *const kDot[] = {"Text", "Private", "SDO", "DA", NULL};
  static const char *const kDa[] = {"Text", "Private", "Val", "ProtNs", NULL};
  static const char *const kDat[] = {"Text", "Private", "BDA", "ProtNs", NULL};
  static const char *const kEnum[] = {"Text", "Private", "EnumVal", NULL};
  static const char *const kSsK[] = {"Text", "Private", "LNode", "PowerTransformer", "GeneralEquipment", "VoltageLevel",
                                     "Function", NULL};
  static const char *const kVlK[] = {"Text", "Private", "LNode", "PowerTransformer", "GeneralEquipment", "Voltage", "Bay",
                                     "Function", NULL};
  static const char *const kBayK[] = {"Text",     "Private", "LNode", "PowerTransformer", "GeneralEquipment",
                                      "ConductingEquipment", "ConnectivityNode", "Function", NULL};
  static const char *const kPtrK[] = {"Text", "Private", "LNode", "TransformerWinding", "SubEquipment", "EqFunction",
                                      NULL};
  static const char *const kPtwK[] = {"Text", "Private", "LNode", "Terminal", "SubEquipment", "TapChanger",
                                      "NeutralPoint", "EqFunction", NULL};
  static const char *const kCeK[] = {"Text", "Private", "LNode", "Terminal", "SubEquipment", "EqFunction", NULL};
  static const char *const kSubEqK[] = {"Text", "Private", "LNode", "EqFunction", NULL};
  static const char *const kTapK[] = {"Text", "Private", "LNode", "SubEquipment", "EqFunction", NULL};
  static const char *const kGeK[] = {"Text", "Private", "LNode", "EqFunction", NULL};
  static const char *const kFnK[] = {"Text", "Private", "LNode", "SubFunction", "GeneralEquipment", "ConductingEquipment",
                                     NULL};
  static const char *const kSubFnK[] = {"Text", "Private", "LNode", "GeneralEquipment", "ConductingEquipment",
                                        "SubFunction", NULL};
  static const char *const kEqFnK[] = {"Text", "Private", "LNode", "GeneralEquipment", "EqSubFunction", NULL};
  static const char *const kCnodeK[] = {"Text", "Private", "LNode", NULL};
  static const char *const kLineK[] = {"Text", "Private", "LNode", "GeneralEquipment", "Function", "Voltage",
                                       "ConductingEquipment", "ConnectivityNode", NULL};
  static const char *const kProcK[] = {"Text", "Private", "LNode", "GeneralEquipment", "Function", "ConductingEquipment",
                                       "Substation", "Line", "Process", NULL};
  static const char *const kCertK[] = {"Text", "Private", "Subject", "IssuerName", NULL};
  if (!el || !el->name) return IEC_ERR_PARSE;
  if (xml_schema_attrs(el) != IEC_OK) return IEC_ERR_PARSE; /* 未知属性装入失败 */
  if (strcmp(el->name, "SCL") == 0) ok = kScl;
  else if (strcmp(el->name, "Header") == 0) ok = kHeader;
  else if (strcmp(el->name, "History") == 0) ok = kHist;
  else if (strcmp(el->name, "IED") == 0) ok = kIed;
  else if (strcmp(el->name, "AccessPoint") == 0) ok = kAp;
  else if (strcmp(el->name, "Server") == 0) ok = kSrv;
  else if (strcmp(el->name, "LDevice") == 0) ok = kLd;
  else if (strcmp(el->name, "LN0") == 0) ok = kLn0;
  else if (strcmp(el->name, "LN") == 0) ok = kLn;
  else if (strcmp(el->name, "DOI") == 0 || strcmp(el->name, "SDI") == 0) ok = kDoi;
  else if (strcmp(el->name, "DAI") == 0) ok = kDai;
  else if (strcmp(el->name, "DataSet") == 0) ok = kDs;
  else if (strcmp(el->name, "ReportControl") == 0) ok = kRcb;
  else if (strcmp(el->name, "RptEnabled") == 0) ok = kRptEna;
  else if (strcmp(el->name, "GSEControl") == 0) ok = kGse;
  else if (strcmp(el->name, "SampledValueControl") == 0) ok = kSvcb;
  else if (strcmp(el->name, "LogControl") == 0) ok = kLcb;
  else if (strcmp(el->name, "Inputs") == 0) ok = kInp;
  else if (strcmp(el->name, "SettingControl") == 0 || strcmp(el->name, "Log") == 0 ||
           strcmp(el->name, "Authentication") == 0 || strcmp(el->name, "Association") == 0 ||
           strcmp(el->name, "ServerAt") == 0 || strcmp(el->name, "KDC") == 0 || strcmp(el->name, "AccessControl") == 0 ||
           strcmp(el->name, "FCDA") == 0 || strcmp(el->name, "ExtRef") == 0 || strcmp(el->name, "ClientLN") == 0 ||
           strcmp(el->name, "TrgOps") == 0 || strcmp(el->name, "OptFields") == 0 || strcmp(el->name, "SmvOpts") == 0 ||
           strcmp(el->name, "IEDName") == 0 || strcmp(el->name, "Protocol") == 0 || strcmp(el->name, "Val") == 0 ||
           strcmp(el->name, "P") == 0 || strcmp(el->name, "BitRate") == 0 || strcmp(el->name, "MinTime") == 0 ||
           strcmp(el->name, "MaxTime") == 0 || strcmp(el->name, "DO") == 0 || strcmp(el->name, "SDO") == 0 ||
           strcmp(el->name, "EnumVal") == 0 || strcmp(el->name, "Hitem") == 0 || strcmp(el->name, "ProtNs") == 0)
    ok = kLeaf;
  else if (strcmp(el->name, "Communication") == 0) ok = kComm;
  else if (strcmp(el->name, "SubNetwork") == 0) ok = kSub;
  else if (strcmp(el->name, "ConnectedAP") == 0) ok = kCap;
  else if (strcmp(el->name, "Address") == 0 || strcmp(el->name, "PhysConn") == 0) ok = kAddr;
  else if (strcmp(el->name, "GSE") == 0 || strcmp(el->name, "SMV") == 0) ok = kGseAddr;
  else if (strcmp(el->name, "DataTypeTemplates") == 0) ok = kTpl;
  else if (strcmp(el->name, "LNodeType") == 0) ok = kLnt;
  else if (strcmp(el->name, "DOType") == 0) ok = kDot;
  else if (strcmp(el->name, "DA") == 0 || strcmp(el->name, "BDA") == 0) ok = kDa;
  else if (strcmp(el->name, "DAType") == 0) ok = kDat;
  else if (strcmp(el->name, "EnumType") == 0) ok = kEnum;
  else if (strcmp(el->name, "Substation") == 0) ok = kSsK;
  else if (strcmp(el->name, "VoltageLevel") == 0) ok = kVlK;
  else if (strcmp(el->name, "Bay") == 0) ok = kBayK;
  else if (strcmp(el->name, "PowerTransformer") == 0) ok = kPtrK;
  else if (strcmp(el->name, "TransformerWinding") == 0) ok = kPtwK;
  else if (strcmp(el->name, "ConductingEquipment") == 0) ok = kCeK;
  else if (strcmp(el->name, "SubEquipment") == 0) ok = kSubEqK;
  else if (strcmp(el->name, "TapChanger") == 0) ok = kTapK;
  else if (strcmp(el->name, "GeneralEquipment") == 0) ok = kGeK;
  else if (strcmp(el->name, "Function") == 0) ok = kFnK;
  else if (strcmp(el->name, "SubFunction") == 0) ok = kSubFnK;
  else if (strcmp(el->name, "EqFunction") == 0 || strcmp(el->name, "EqSubFunction") == 0) ok = kEqFnK;
  else if (strcmp(el->name, "ConnectivityNode") == 0) ok = kCnodeK;
  else if (strcmp(el->name, "LNode") == 0 || strcmp(el->name, "Terminal") == 0 ||
           strcmp(el->name, "NeutralPoint") == 0 || strcmp(el->name, "Voltage") == 0)
    ok = kLeaf;
  else if (strcmp(el->name, "Line") == 0) ok = kLineK;
  else if (strcmp(el->name, "Process") == 0) ok = kProcK;
  else if (strcmp(el->name, "GOOSESecurity") == 0 || strcmp(el->name, "SMVSecurity") == 0) ok = kCertK;
  else if (strcmp(el->name, "Subject") == 0 || strcmp(el->name, "IssuerName") == 0) ok = kLeaf;
  if (!ok) return IEC_ERR_PARSE; /* 未登记的元素名装入失败 */
  for (c = el->child; c; c = c->next)
    if (!xml_name_in(c->name, ok)) return IEC_ERR_PARSE; /* 未知子元素装入失败 */
  for (c = el->child; c; c = c->next) {
    if (strcmp(c->name, "Services") == 0 || strcmp(c->name, "Private") == 0 || strcmp(c->name, "Text") == 0) {
      if (xml_schema_attrs(c) != IEC_OK) return IEC_ERR_PARSE; /* 这些段仍检查本元素属性 */
      continue; /* Services 另有检查；Private/Text 不再往下抠 */
    }
    if (xml_schema_kids(c, strcmp(c->name, "LN0") == 0) != IEC_OK) return IEC_ERR_PARSE;
  }
  (void)ln0;
  return IEC_OK;
}

/* 第二次遍历 SCL，实例化逻辑设备、数据集、报告、GOOSE 和采样值。
   m；root SCL 根。 */
static int load_tree(IecModel *m, XmlEl *root, const char *want_ied, const char *want_ap) {
  XmlEl *tpl = child_named(root, "DataTypeTemplates");
  XmlEl *ied;
  XmlEl *comm;
  int got_ied = 0, got_ap = 0;
  if (!tpl) return IEC_ERR_PARSE;
  if (xml_schema_kids(root, 0) != IEC_OK) return IEC_ERR_PARSE; /* 未知子元素或未知属性装入失败 */
  m->svc = IEC_SVC_ALL; /* 再装 SCL 时先恢复全部服务，随后按 Services 收窄 */
  m->svc_seen = 0;
  m->name_len = 0;
  free(m->aps);
  m->aps = NULL;
  m->nap = 0;
  free(m->sv_rates);
  m->sv_rates = NULL;
  m->n_sv_rate = 0;
  m->srv_timeout = 0;
  m->set_to_ro = 0;
  m->assoc_ieds = NULL; /* 名单在 arena 里，随模型一起释放 */
  m->cap_assoc = 0xffffffffu;
  m->rpt_bufmode = 0;
  m->go_fix_svc = 0;
  m->sv_delivery = 2;
  m->sg_edit_resv = 0;
  m->cap_conf_ds = m->cap_conf_attr = m->cap_dyn_ds = m->cap_dyn_attr = 0xffffffffu;
  m->cap_rpt = m->cap_log = m->cap_goose = m->cap_sv = 0xffffffffu;
  m->cap_rpt_buf = 0xffffffffu;
  m->rpt_buf_conf = 0;
  m->sv_delivery_conf = 0;
  m->sg_conf_resv = 0;
  m->comm_ipv6 = 0;
  m->file_ftp = m->file_ftps = 0;
  m->cli_svc = 0;
  m->cli_svc_seen = 0;
  m->cli_max_attr = m->cli_max_rpt = m->cli_max_goose = m->cli_max_smv = 0xffffffffu;
  m->cap_sub_go = m->cap_sub_sv = 0xffffffffu;
  m->cap_sigref = 0xffffffffu;
  m->red_prot = 0;
  m->time_sync = 0;
  m->n_rpt_cb = 0;
  m->conf_ds_mod = 1;
  m->conf_ln_fix_prefix = 0;
  m->conf_ln_fix_inst = 0;
  m->sv_sps = m->sv_pdc_ts = m->sv_synch_src = m->sv_kda = m->go_kda = 0;
  m->set_rpt_seen = m->set_log_seen = m->set_gse_seen = m->set_sv_seen = 0;
  m->set_rpt_cb = m->set_rptid = m->set_rpt_ds = m->set_opt = m->set_buf = m->set_trg = m->set_intg = 0;
  m->set_log_cb = m->set_log_ena = m->set_log_ds = m->set_log_trg = m->set_log_intg = 0;
  m->set_go_cb = m->set_go_id = m->set_go_ds = 0;
  m->set_sv_cb = m->set_sv_id = m->set_sv_ds = m->set_sv_opt = m->set_sv_rate = m->set_sv_asdu = 0;
  m->set_go_label = 0;
  m->set_rpt_resv = m->set_rpt_owner = 0;
  m->phys_type[0] = 0;
  m->phys_plug[0] = 0;
  m->phys_cable[0] = 0;
  m->phys_port[0] = 0;
  m->ipv6[0] = 0;
  m->ipv6_subnet[0] = 0;
  m->ipv6_gw[0] = 0;
  m->sg_seen = 0;
  m->sg_ld_i = -1;
  m->num_sg = 1;
  m->act_sg = 1;
  m->edit_sg = 1;
  if (load_header(m, root) != IEC_OK) return IEC_ERR_PARSE; /* 先定版本，模板字符检查才用对的档 */
  if (private_ok(root) != IEC_OK) return IEC_ERR_PARSE; /* Private 必须带非空 type */
  if (templates_ids_unique(tpl, "LNodeType") != IEC_OK || templates_ids_unique(tpl, "DOType") != IEC_OK ||
      templates_ids_unique(tpl, "DAType") != IEC_OK || templates_ids_unique(tpl, "EnumType") != IEC_OK)
    return IEC_ERR_PARSE;
  if (templates_schema_ok(m, tpl) != IEC_OK) return IEC_ERR_PARSE; /* 未实例化的类型也要守模板约束 */
  {
    XmlEl *a, *b;
    for (a = root->child; a; a = a->next) {
      const char *na;
      if (strcmp(a->name, "IED") != 0) continue;
      na = attr(a, "name");
      if (!na || !na[0]) return IEC_ERR_PARSE;
      if (m->scl_edition >= IEC_EDITION_2 && (name_over(na, 64) || !name_ied_ok(na)))
        return IEC_ERR_PARSE; /* 所有 IED 名都要守 tIEDName */
      if (ied_struct_ok(m, a) != IEC_OK) return IEC_ERR_PARSE;
      for (b = a->next; b; b = b->next) {
        const char *nb;
        if (strcmp(b->name, "IED") != 0) continue;
        nb = attr(b, "name");
        if (nb && strcmp(na, nb) == 0) return IEC_ERR_PARSE; /* IED 名不能重复 */
      }
    }
  }
  {
    XmlEl *pre;
    m->ident_mdl[0] = 0;
    for (pre = root->child; pre; pre = pre->next) {
      const char *iedn, *ty;
      if (strcmp(pre->name, "IED") != 0) continue;
      iedn = attr(pre, "name");
      if (!iedn || !iedn[0]) continue;
      if (want_ied && want_ied[0] && strcmp(iedn, want_ied) != 0) continue;
      ty = attr(pre, "type");
      if (ty && ty[0] && scl_copy(m->ident_mdl, sizeof(m->ident_mdl), ty) != 0) return IEC_ERR_PARSE;
      break; /* 先记下将要装入的 IED type，后面按 iedType 选模板 */
    }
  }
  {
    XmlEl *et, *ev;
    for (et = tpl->child; et; et = et->next) {
      const char *id;
      if (strcmp(et->name, "EnumType") != 0) continue;
      id = attr(et, "id");
      if (!id || !id[0]) return IEC_ERR_PARSE;
      if (find_id(tpl, "EnumType", id, m->ident_mdl) != et) continue; /* 同 id 只装当前 IED 用的那份 */
      for (ev = et->child; ev; ev = ev->next) {
        IecEnumOrd *e, *p;
        const char *ord, *nm;
        char *end = NULL;
        long v;
        if (strcmp(ev->name, "EnumVal") != 0) continue;
        ord = attr(ev, "ord");
        nm = ev->text ? ev->text : "";
        while (*nm == ' ' || *nm == '\t' || *nm == '\r' || *nm == '\n') nm++;
        if (!ord || !ord[0] || !nm[0]) return IEC_ERR_PARSE;
        errno = 0;
        v = strtol(ord, &end, 10);
        if (!end || *end || errno == ERANGE || v < -2147483647L - 1L || v > 2147483647L)
          return IEC_ERR_PARSE; /* EnumVal ord 必须落在 INT32 内 */
        {
          size_t nlen = strlen(nm);
          char tmp[128];
          while (nlen && (nm[nlen - 1] == ' ' || nm[nlen - 1] == '\t' || nm[nlen - 1] == '\r' || nm[nlen - 1] == '\n'))
            nlen--;
          if (nlen == 0 || nlen >= sizeof(tmp)) return IEC_ERR_PARSE;
          memcpy(tmp, nm, nlen);
          tmp[nlen] = 0;
          for (p = m->enums; p; p = p->next) {
            if (p->id && strcmp(p->id, id) == 0 && p->name && strcmp(p->name, tmp) == 0) return IEC_ERR_PARSE;
            if (p->id && strcmp(p->id, id) == 0 && p->ord == (int32_t)v) return IEC_ERR_PARSE; /* EnumVal ord 不能重复 */
          }
          e = (IecEnumOrd *)iec_arena_alloc(m, sizeof(*e));
          if (!e) return IEC_ERR_NOMEM;
          e->id = iec_arena_str(m, id);
          e->name = iec_arena_str(m, tmp);
          if (!e->id || !e->name) return IEC_ERR_NOMEM;
          e->ord = (int32_t)v;
          e->next = m->enums;
          m->enums = e;
        }
      }
    }
  }
  for (ied = root->child; ied; ied = ied->next) {
    XmlEl *ap;
    const char *iedn;
    if (strcmp(ied->name, "IED") != 0) continue;
    iedn = attr(ied, "name");
    if (!iedn || !iedn[0]) return IEC_ERR_PARSE; /* IED 必须带 name */
    if (want_ied && want_ied[0] && strcmp(iedn, want_ied) != 0) continue;
    got_ied = 1;
    if (scl_copy(m->ied, sizeof(m->ied), iedn) != 0) return IEC_ERR_PARSE;
    if (attr(ied, "manufacturer") && scl_copy(m->vendor, sizeof(m->vendor), attr(ied, "manufacturer")) != 0)
      return IEC_ERR_PARSE;
    if (attr(ied, "type") && scl_copy(m->ident_mdl, sizeof(m->ident_mdl), attr(ied, "type")) != 0) return IEC_ERR_PARSE;
    if (attr(ied, "configVersion") && scl_copy(m->revision, sizeof(m->revision), attr(ied, "configVersion")) != 0)
      return IEC_ERR_PARSE;
    if (attr(ied, "engRight") && attr(ied, "engRight")[0] && strcmp(attr(ied, "engRight"), "full") != 0 &&
        strcmp(attr(ied, "engRight"), "fix") != 0 && strcmp(attr(ied, "engRight"), "dataflow") != 0)
      return IEC_ERR_PARSE; /* tRightEnum */
    if (attr(ied, "originalSclVersion") && attr(ied, "originalSclVersion")[0]) {
      const char *ov = attr(ied, "originalSclVersion");
      if (strlen(ov) != 4 || ov[0] != '2' || ov[1] < '0' || ov[1] > '2' || ov[2] < '0' || ov[2] > '9' ||
          ov[3] < '0' || ov[3] > '9')
        return IEC_ERR_PARSE; /* tSclVersion */
    }
    if (attr(ied, "originalSclRevision") && attr(ied, "originalSclRevision")[0]) {
      const char *orv = attr(ied, "originalSclRevision");
      if (orv[1] || orv[0] < 'A' || orv[0] > 'Z') return IEC_ERR_PARSE; /* tSclRevision */
    }
    if (attr(ied, "originalSclRelease") && attr(ied, "originalSclRelease")[0]) {
      uint32_t rel = 0;
      if (scl_u32(attr(ied, "originalSclRelease"), &rel) != 0 || rel < 1 || rel > 255)
        return IEC_ERR_PARSE; /* tSclRelease 1 到 255 */
    }
    if (apply_services(m, child_named(ied, "Services")) != IEC_OK) return IEC_ERR_PARSE;
    {
      XmlEl *a, *b, *kdc;
      int nap = 0;
      for (a = ied->child; a; a = a->next) {
        const char *na;
        if (strcmp(a->name, "AccessPoint") != 0) continue;
        nap++;
        na = attr(a, "name");
        if (!na || !na[0]) return IEC_ERR_PARSE;
        {
          int bv = 0;
          if (scl_bool_attr(attr(a, "router"), &bv) < 0 || scl_bool_attr(attr(a, "clock"), &bv) < 0 ||
              scl_bool_attr(attr(a, "kdc"), &bv) < 0)
            return IEC_ERR_PARSE; /* AccessPoint router/clock/kdc 必须是布尔 */
        }
        if (child_named(a, "ServerAt")) {
          const char *sap = attr(child_named(a, "ServerAt"), "apName");
          int hit = 0;
          if (!sap || !sap[0]) return IEC_ERR_PARSE; /* ServerAt 必须带 apName */
          if (m->scl_edition >= IEC_EDITION_2 && !name_ap_ok(sap)) return IEC_ERR_PARSE;
          for (b = ied->child; b; b = b->next) {
            if (strcmp(b->name, "AccessPoint") == 0 && attr(b, "name") && strcmp(attr(b, "name"), sap) == 0)
              hit = 1;
          }
          if (!hit) return IEC_ERR_PARSE; /* ServerAt apName 必须指向本 IED 的 AccessPoint */
        }
        if (child_named(a, "GOOSESecurity") || child_named(a, "SMVSecurity"))
          return IEC_ERR_PARSE; /* GOOSE/SV 签名不在本库 */
        for (b = a->next; b; b = b->next) {
          const char *nb;
          if (strcmp(b->name, "AccessPoint") != 0) continue;
          nb = attr(b, "name");
          if (nb && strcmp(na, nb) == 0) return IEC_ERR_PARSE; /* 同一 IED 的 AccessPoint 名不能重复 */
        }
      }
      if (nap < 1) return IEC_ERR_PARSE; /* IED 至少有一个 AccessPoint */
      for (kdc = ied->child; kdc; kdc = kdc->next) {
        const char *ki, *ka;
        if (strcmp(kdc->name, "KDC") != 0) continue;
        ki = attr(kdc, "iedName");
        ka = attr(kdc, "apName");
        if (!ki || !ki[0] || !ka || !ka[0]) return IEC_ERR_PARSE; /* KDC 必须带 iedName 和 apName */
        if (m->scl_edition >= IEC_EDITION_2 && (!name_ied_ok(ki) || !name_ap_ok(ka))) return IEC_ERR_PARSE;
      }
    }
    for (ap = ied->child; ap; ap = ap->next) {
      XmlEl *server;
      const char *apn;
      if (strcmp(ap->name, "AccessPoint") != 0) continue;
      apn = attr(ap, "name");
      if (!apn || !apn[0]) return IEC_ERR_PARSE; /* AccessPoint 必须带 name */
      if (want_ap && want_ap[0] && strcmp(apn, want_ap) != 0) continue;
      if (scl_copy(m->ap, sizeof(m->ap), apn) != 0) return IEC_ERR_PARSE;
      server = child_named(ap, "Server");
      if (!server) continue;
      got_ap = 1; /* 选中这个带 Server 的 AccessPoint */
      if (apply_auth(m, server) != IEC_OK) return IEC_ERR_PARSE;
      {
        const char *to = attr(server, "timeout");
        uint32_t sec = 30; /* schema 缺省 30 秒 */
        if (to && to[0] && scl_u32(to, &sec) != 0) return IEC_ERR_PARSE;
        m->srv_timeout = sec;
      }
      if (child_named(ap, "Services") && apply_services(m, child_named(ap, "Services")) != IEC_OK)
        return IEC_ERR_PARSE; /* AccessPoint Services 覆盖 IED Services */
      {
        XmlEl *as, *as2;
        for (as = server->child; as; as = as->next) {
          const char *kind, *iedn, *ldi, *lnc, *lni;
          if (strcmp(as->name, "Association") != 0) continue;
          if (attr(as, "associationID") && attr(as, "associationID")[0]) {
            for (as2 = as->next; as2; as2 = as2->next) {
              const char *oid;
              if (strcmp(as2->name, "Association") != 0) continue;
              oid = attr(as2, "associationID");
              if (oid && strcmp(oid, attr(as, "associationID")) == 0) return IEC_ERR_PARSE; /* associationID 不能重复 */
            }
          }
          kind = attr(as, "kind");
          iedn = attr(as, "iedName");
          ldi = attr(as, "ldInst");
          lnc = attr(as, "lnClass");
          lni = attr(as, "lnInst");
          if (!kind || (strcmp(kind, "pre-established") != 0 && strcmp(kind, "predefined") != 0))
            return IEC_ERR_PARSE;
          if (!iedn || !iedn[0] || !ldi || !ldi[0] || !lnc || !lnc[0] || !lni) return IEC_ERR_PARSE;
          if (attr(as, "associationID") && !attr(as, "associationID")[0]) return IEC_ERR_PARSE;
          if (m->scl_edition >= IEC_EDITION_2) {
            const char *pre = attr(as, "prefix");
            const char *aid = attr(as, "associationID");
            if (!name_ied_ok(iedn) || !name_ldinst_ok(ldi) || !name_lnclass_ok(lnc) || !name_prefix_ok(pre))
              return IEC_ERR_PARSE;
            if (lni[0] && !name_lninst_ok(lni)) return IEC_ERR_PARSE;
            if (aid && aid[0] && !name_associd_ok(aid)) return IEC_ERR_PARSE;
          }
          if (append_line(m, &m->assoc_ieds, iedn) != IEC_OK) return IEC_ERR_PARSE;
        }
      }

      {
        XmlEl *ldel;
        int nld_need = 0;
        for (ldel = server->child; ldel; ldel = ldel->next)
          if (strcmp(ldel->name, "LDevice") == 0) nld_need++;
        if (nld_need < 1) return IEC_ERR_PARSE; /* Server 至少有一个 LDevice */
        if (iec_ld_reserve(m, nld_need) != IEC_OK) return IEC_ERR_NOMEM; /* 先留够槽，后面 ld 指针才稳定 */
        for (ldel = server->child; ldel; ldel = ldel->next) {
          char domain[IEC_MMS_DOMAIN_MAX];
          const char *inst;
          const char *ldname;
          IecLd *ld;
          XmlEl *ln;
          if (strcmp(ldel->name, "LDevice") != 0) continue;
          inst = attr(ldel, "inst");
          if (!inst || !inst[0]) return IEC_ERR_PARSE; /* LDevice 必须带 inst */
          ldname = attr(ldel, "ldName");
          if (ldname && ldname[0]) {
            if (scl_copy(domain, sizeof(domain), ldname) != 0) return IEC_ERR_PARSE;
          } else {
            int dn = snprintf(domain, sizeof(domain), "%s%s", m->ied, inst);
            if (dn < 0 || (size_t)dn >= sizeof(domain)) return IEC_ERR_PARSE;
          }
          {
            int di;
            for (di = 0; di < m->nld; di++) {
              if (m->lds[di].inst && strcmp(m->lds[di].inst, inst) == 0) return IEC_ERR_PARSE;
              if (m->lds[di].domain && strcmp(m->lds[di].domain, domain) == 0) return IEC_ERR_PARSE;
            }
          }
          ld = iec_ld_add(m, domain, inst);
          if (!ld) return IEC_ERR_NOMEM;
          {
            int nln0 = 0;
            /* SettingControl 要先于 DAI，sGroup 才能对上 NumOfSG。 */
            for (ln = ldel->child; ln; ln = ln->next) {
              XmlEl *c;
              if (strcmp(ln->name, "LN0") != 0 && strcmp(ln->name, "LN") != 0) continue;
              for (c = ln->child; c; c = c->next) {
                uint32_t nsg = 1, asg = 1;
                if (strcmp(c->name, "SettingControl") != 0) continue;
                if (strcmp(ln->name, "LN0") != 0) return IEC_ERR_PARSE; /* SettingControl 只能在 LN0 */
                if (xml_at_most(ln, "SettingControl", 1) != IEC_OK) return IEC_ERR_PARSE;
                if (m->sg_seen) return IEC_ERR_PARSE; /* 一个 IED 只能有一个 SettingControl */
                m->sg_seen = 1;
                m->sg_ld_i = m->nld - 1; /* 刚加入的就是当前 LD；不能存指针，后面再加 LD 会 realloc */
                if (!attr(c, "numOfSGs") || scl_u32(attr(c, "numOfSGs"), &nsg) != 0) return IEC_ERR_PARSE; /* 必须带 numOfSGs */
                if (attr(c, "actSG") && scl_u32(attr(c, "actSG"), &asg) != 0) return IEC_ERR_PARSE;
                m->num_sg = (int)nsg;
                m->act_sg = (int)asg;
                m->edit_sg = m->act_sg;
                if (m->num_sg < 1) return IEC_ERR_PARSE;
                if (m->num_sg > 255) return IEC_ERR_PARSE; /* NumOfSG 是 INT8U */
                if (m->act_sg < 1 || m->act_sg > m->num_sg) return IEC_ERR_PARSE;
                if (attr(c, "resvTms")) {
                  uint32_t rt = 0;
                  if (scl_u32(attr(c, "resvTms"), &rt) != 0) return IEC_ERR_PARSE;
                  if (rt > 4294967u) return IEC_ERR_PARSE; /* 秒数换成毫秒不能超过 32 位 */
                  m->sg_resv_cfg = rt;
                }
              }
            }
            for (ln = ldel->child; ln; ln = ln->next) {
              int brc;
              if (strcmp(ln->name, "LN0") == 0) {
                nln0++;
                brc = build_ln(m, tpl, ld, ln, 1);
              } else if (strcmp(ln->name, "LN") == 0)
                brc = build_ln(m, tpl, ld, ln, 0);
              else
                continue;
              if (brc != IEC_OK) return brc;
            }
            if (nln0 != 1) return IEC_ERR_PARSE; /* 每个 LDevice 必须恰好一个 LN0 */
          }
        }
        if (m->nld < 1) return IEC_ERR_PARSE; /* Server 至少有一个 LDevice */
        /* 全部 LDevice 建完后再装数据集，FCDA ldInst 才能指向其它逻辑设备。 */
        for (ldel = server->child; ldel; ldel = ldel->next) {
          IecLd *ld;
          XmlEl *ln;
          if (strcmp(ldel->name, "LDevice") != 0) continue;
          ld = ld_by_inst(m, attr(ldel, "inst"));
          if (!ld) return IEC_ERR_PARSE;
          for (ln = ldel->child; ln; ln = ln->next) {
            XmlEl *c;
            IecNode *lnnode = NULL;
            const char *cls = attr(ln, "lnClass");
            const char *instn = attr(ln, "inst");
            const char *prefix = attr(ln, "prefix");
            char nm[IEC_LN_NAME_MAX];
            if (strcmp(ln->name, "LN0") != 0 && strcmp(ln->name, "LN") != 0) continue;
            if (!cls) cls = strcmp(ln->name, "LN0") == 0 ? "LLN0" : "";
            if (!instn) instn = "";
            if (!prefix) prefix = "";
            {
              int nn = snprintf(nm, sizeof(nm), "%s%s%s", prefix, cls, instn);
              if (nn < 0 || (size_t)nn >= sizeof(nm)) return IEC_ERR_PARSE;
            }
            lnnode = iec_ld_find_ln(ld, nm);
            for (c = ln->child; c; c = c->next) {
              if (strcmp(c->name, "DataSet") == 0) {
                IecDataSet **arr = (IecDataSet **)realloc(m->sets, (size_t)(m->nset + 1) * sizeof(IecDataSet *));
                IecDataSet *ds;
                XmlEl *f;
                if (!arr) return IEC_ERR_NOMEM;
                m->sets = arr;
                ds = (IecDataSet *)calloc(1, sizeof(IecDataSet));
                if (!ds) return IEC_ERR_NOMEM;
                m->sets[m->nset++] = ds;
                {
                  const char *dsn = attr(c, "name");
                  if (!dsn || !dsn[0]) return IEC_ERR_PARSE;
                  if (m->scl_edition >= IEC_EDITION_2 && strlen(dsn) > 32) return IEC_ERR_PARSE; /* tDataSetName */
                  if (ds_on_ln(m, lnnode, dsn)) return IEC_ERR_PARSE; /* 同一 LN 的数据集名不能重复 */
                  ds->name = iec_arena_str(m, dsn);
                }
                ds->ld = ld;
                ds->ln = lnnode;
                for (f = c->child; f; f = f->next) {
                  if (strcmp(f->name, "FCDA") != 0) continue;
                  {
                    IecNode **mm = (IecNode **)realloc(ds->mem, (size_t)(ds->nmem + 1) * sizeof(IecNode *));
                    char **fm = (char **)realloc(ds->mem_fc, (size_t)(ds->nmem + 1) * sizeof(char *));
                    char fcs[4];
                    if (!mm || !fm) {
                      if (mm) ds->mem = mm;
                      if (fm) ds->mem_fc = fm;
                      return IEC_ERR_NOMEM;
                    }
                    ds->mem = mm;
                    ds->mem_fc = fm;
                    ds->mem[ds->nmem] = find_fcda(m, ld, f, fcs);
                    if (!ds->mem[ds->nmem]) return IEC_ERR_PARSE;
                    {
                      int di;
                      for (di = 0; di < ds->nmem; di++)
                        if (ds->mem[di] == ds->mem[ds->nmem]) return IEC_ERR_PARSE; /* 同一数据集成员不能重复 */
                    }
                    ds->mem_fc[ds->nmem] = iec_arena_str(m, fcs);
                    if (!ds->mem_fc[ds->nmem]) return IEC_ERR_NOMEM;
                    ds->nmem++;
                  }
                }
                if (ds->nmem < 1) return IEC_ERR_PARSE; /* DataSet 至少有一个 FCDA */
              }
            }
          }
          for (ln = ldel->child; ln; ln = ln->next) {
            XmlEl *c;
            IecNode *lnnode;
            const char *cls = attr(ln, "lnClass");
            const char *instn = attr(ln, "inst");
            const char *prefix = attr(ln, "prefix");
            char nm[IEC_LN_NAME_MAX];
            if (strcmp(ln->name, "LN0") != 0 && strcmp(ln->name, "LN") != 0) continue;
            if (!cls) cls = strcmp(ln->name, "LN0") == 0 ? "LLN0" : "";
            if (!instn) instn = "";
            if (!prefix) prefix = "";
            {
              int nn = snprintf(nm, sizeof(nm), "%s%s%s", prefix, cls, instn);
              if (nn < 0 || (size_t)nn >= sizeof(nm)) return IEC_ERR_PARSE;
            }
            lnnode = iec_ld_find_ln(ld, nm);
            for (c = ln->child; c; c = c->next) {
              const char *lnm;
              int li;
              if (strcmp(c->name, "Log") != 0) continue;
              lnm = attr(c, "name");
              if (lnm && lnm[0] && m->scl_edition >= IEC_EDITION_2 && strlen(lnm) > 32) return IEC_ERR_PARSE; /* tLogName */
              if (!lnm || !lnm[0]) lnm = lnnode && lnnode->name ? lnnode->name : "";
              if (!lnm[0]) return IEC_ERR_PARSE;
              for (li = 0; li < m->nlog; li++)
                if (m->logs[li].name && strcmp(m->logs[li].name, lnm) == 0 && m->logs[li].domain && ld->domain &&
                    strcmp(m->logs[li].domain, ld->domain) == 0)
                  return IEC_ERR_PARSE; /* 同一逻辑设备里日志名不能重复 */
              if (iec_log_ensure_ld(m, ld, lnnode, lnm) != IEC_OK) return IEC_ERR_NOMEM;
            }
          }
          for (ln = ldel->child; ln; ln = ln->next) {
            XmlEl *c;
            IecNode *lnnode;
            const char *cls = attr(ln, "lnClass");
            const char *instn = attr(ln, "inst");
            const char *prefix = attr(ln, "prefix");
            char nm[IEC_LN_NAME_MAX];
            if (strcmp(ln->name, "LN0") != 0 && strcmp(ln->name, "LN") != 0) continue;
            if (!cls) cls = "LLN0";
            if (!instn) instn = "";
            if (!prefix) prefix = "";
            {
              int nn = snprintf(nm, sizeof(nm), "%s%s%s", prefix, cls, instn);
              if (nn < 0 || (size_t)nn >= sizeof(nm)) return IEC_ERR_PARSE;
            }
            lnnode = iec_ld_find_ln(ld, nm);
            {
              int ninp = 0;
              XmlEl *ic;
              for (ic = ln->child; ic; ic = ic->next)
                if (strcmp(ic->name, "Inputs") == 0) ninp++;
              if (ninp > 1) return IEC_ERR_PARSE; /* 一个 LN 只能有一个 Inputs */
            }
            for (c = ln->child; c; c = c->next) {
              int crc = IEC_OK;
              if (strcmp(c->name, "ReportControl") == 0) crc = add_reports(m, ld, lnnode, c);
              else if (strcmp(c->name, "GSEControl") == 0) {
                if (strcmp(ln->name, "LN0") != 0) return IEC_ERR_PARSE; /* GSEControl 只能在 LN0 */
                crc = add_gse(m, ld, lnnode, c);
              } else if (strcmp(c->name, "SampledValueControl") == 0) {
                if (strcmp(ln->name, "LN0") != 0) return IEC_ERR_PARSE; /* SampledValueControl 只能在 LN0 */
                crc = add_sv(m, ld, lnnode, c);
              } else if (strcmp(c->name, "LogControl") == 0) crc = add_lcb(m, ld, lnnode, c);
              if (crc != IEC_OK) return crc;
              else if (strcmp(c->name, "Inputs") == 0) {
                XmlEl *ex;
                int nref = 0;
                for (ex = c->child; ex; ex = ex->next) {
                  if (strcmp(ex->name, "ExtRef") != 0) continue;
                  nref++;
                  crc = add_extref(m, lnnode, ex);
                  if (crc != IEC_OK) return crc;
                }
                if (nref < 1) return IEC_ERR_PARSE; /* Inputs 至少有一个 ExtRef */
              }
            }
          }
        }
      }
      break; /* 一份模型只装一个 AccessPoint */
    }
    break; /* 一份模型只装一个 IED；未指定时取第一个 */
  }
  if (!got_ied || !got_ap || !m->ied[0]) return IEC_ERR_PARSE;
  {
    int lrc = bind_lcb_logs(m);
    if (lrc != IEC_OK) return lrc; /* LogControl 指向的日志 LN 必须存在 */
  }
  if (schema_names_ok(m) != IEC_OK) return IEC_ERR_PARSE; /* schema 名长不依赖 Services */
  comm = child_named(root, "Communication");
  if (comm) {
    XmlEl *sub;
    int nsub = 0;
    for (sub = comm->child; sub; sub = sub->next) {
      XmlEl *cap, *sub2;
      int ncap = 0;
      if (strcmp(sub->name, "SubNetwork") != 0) continue;
      nsub++;
      if (!attr(sub, "name") || !attr(sub, "name")[0]) return IEC_ERR_PARSE; /* SubNetwork 必须带 name */
      if (xml_at_most(sub, "BitRate", 1) != IEC_OK) return IEC_ERR_PARSE; /* BitRate 至多一次 */
      if (attr(sub, "type") && !attr(sub, "type")[0]) return IEC_ERR_PARSE; /* SubNetwork type 若写出不能空 */
      for (sub2 = sub->next; sub2; sub2 = sub2->next) {
        if (strcmp(sub2->name, "SubNetwork") == 0 && attr(sub2, "name") &&
            strcmp(attr(sub2, "name"), attr(sub, "name")) == 0)
          return IEC_ERR_PARSE; /* SubNetwork 名不能重复 */
      }
      for (cap = sub->child; cap; cap = cap->next) {
        XmlEl *cap2, *g, *g2;
        const char *iedn, *apn;
        if (strcmp(cap->name, "ConnectedAP") != 0) continue;
        ncap++;
        iedn = attr(cap, "iedName");
        apn = attr(cap, "apName");
        if (!iedn || !iedn[0] || !apn || !apn[0]) return IEC_ERR_PARSE;
        if (xml_at_most(cap, "Address", 1) != IEC_OK) return IEC_ERR_PARSE; /* ConnectedAP Address 至多一次 */
        {
          XmlEl *iedx, *apx;
          int hit_ied = 0, hit_ap = 0;
          for (iedx = root->child; iedx; iedx = iedx->next) {
            if (strcmp(iedx->name, "IED") != 0) continue;
            if (!attr(iedx, "name") || strcmp(attr(iedx, "name"), iedn) != 0) continue;
            hit_ied = 1;
            for (apx = iedx->child; apx; apx = apx->next) {
              if (strcmp(apx->name, "AccessPoint") == 0 && attr(apx, "name") && strcmp(attr(apx, "name"), apn) == 0)
                hit_ap = 1;
            }
          }
          if (!hit_ied || !hit_ap) return IEC_ERR_PARSE; /* ConnectedAP 必须指向文件里的 IED 和 AccessPoint */
        }
        for (cap2 = cap->next; cap2; cap2 = cap2->next) {
          if (strcmp(cap2->name, "ConnectedAP") != 0) continue;
          if (attr(cap2, "iedName") && attr(cap2, "apName") && strcmp(attr(cap2, "iedName"), iedn) == 0 &&
              strcmp(attr(cap2, "apName"), apn) == 0)
            return IEC_ERR_PARSE; /* 同一 SubNetwork 的 ConnectedAP 不能重复 */
        }
        for (g = cap->child; g; g = g->next) {
          const char *cb, *ldi;
          if (strcmp(g->name, "GSE") != 0 && strcmp(g->name, "SMV") != 0) continue;
          if (xml_at_most(g, "Address", 1) != IEC_OK) return IEC_ERR_PARSE;
          if (strcmp(g->name, "GSE") == 0 &&
              (xml_at_most(g, "MinTime", 1) != IEC_OK || xml_at_most(g, "MaxTime", 1) != IEC_OK))
            return IEC_ERR_PARSE; /* GSE MinTime/MaxTime 各至多一次 */
          cb = attr(g, "cbName");
          ldi = attr(g, "ldInst");
          if (!cb || !cb[0] || !ldi || !ldi[0]) return IEC_ERR_PARSE; /* GSE/SMV 必须带 ldInst 和 cbName */
          for (g2 = g->next; g2; g2 = g2->next) {
            if (strcmp(g2->name, g->name) != 0) continue;
            if (attr(g2, "cbName") && attr(g2, "ldInst") && strcmp(attr(g2, "cbName"), cb) == 0 &&
                strcmp(attr(g2, "ldInst"), ldi) == 0)
              return IEC_ERR_PARSE; /* 同一 ConnectedAP 的 GSE/SMV 不能重复 */
          }
        }
      }
      if (ncap < 1) return IEC_ERR_PARSE; /* SubNetwork 至少有一个 ConnectedAP */
      {
        XmlEl *br = child_named(sub, "BitRate");
        if (br) {
          char *end = NULL;
          double v;
          const char *u, *mul;
          if (!br->text || !br->text[0]) return IEC_ERR_PARSE;
          v = strtod(br->text, &end);
          if (!end || *end || v <= 0) return IEC_ERR_PARSE;
          u = attr(br, "unit");
          mul = attr(br, "multiplier");
          if (u && u[0] && strcmp(u, "b/s") != 0) return IEC_ERR_PARSE;
          if (mul && mul[0] && strcmp(mul, "M") != 0) return IEC_ERR_PARSE;
        }
      }
      for (cap = sub->child; cap; cap = cap->next) {
        XmlEl *g;
        if (strcmp(cap->name, "ConnectedAP") != 0) continue;
        {
          const char *iedn = attr(cap, "iedName");
          const char *apn = attr(cap, "apName");
          if (!iedn || !iedn[0] || !apn || !apn[0]) return IEC_ERR_PARSE; /* ConnectedAP 必须带 iedName 和 apName */
          if (m->scl_edition >= IEC_EDITION_2 && (!name_ied_ok(iedn) || !name_ap_ok(apn))) return IEC_ERR_PARSE;
          if (attr(cap, "redProt") && attr(cap, "redProt")[0] && strcmp(attr(cap, "redProt"), "none") != 0 &&
              strcmp(attr(cap, "redProt"), "hsr") != 0 && strcmp(attr(cap, "redProt"), "prp") != 0 &&
              strcmp(attr(cap, "redProt"), "rstp") != 0)
            return IEC_ERR_PARSE; /* tRedProtEnum */
          if (add_ap_addr(m, iedn, cap) != IEC_OK) return IEC_ERR_PARSE;
          if (m->ied[0] && strcmp(iedn, m->ied) != 0) continue;
          if (m->ap[0] && strcmp(apn, m->ap) != 0) continue;
        }
        if (apply_ap_addr(m, child_named(cap, "Address")) != IEC_OK) return IEC_ERR_PARSE;
        if (!m->phys_type[0] && apply_phys(m, cap) != IEC_OK) return IEC_ERR_PARSE;
        for (g = cap->child; g; g = g->next) {
          const char *cb = attr(g, "cbName");
          const char *ldi = attr(g, "ldInst");
          int i, hit = 0;
          if (strcmp(g->name, "GSE") != 0 && strcmp(g->name, "SMV") != 0) continue;
          if (!cb || !cb[0]) return IEC_ERR_PARSE; /* GSE/SMV 必须带控制块名 */
          if (!ldi || !ldi[0]) return IEC_ERR_PARSE; /* GSE/SMV 必须带 ldInst */
          if (m->scl_edition >= IEC_EDITION_2 &&
              (name_over(cb, 32) || !name_acsi_ok(cb) || !name_ldinst_ok(ldi)))
            return IEC_ERR_PARSE;
          if (strcmp(g->name, "GSE") == 0) {
            for (i = 0; i < m->ngse; i++) {
              if (strcmp(m->gses[i].name, cb) == 0 && strcmp(m->gses[i].ld->inst, ldi) == 0) {
                hit = 1;
                if (apply_address(child_named(g, "Address"), m->gses[i].mac, &m->gses[i].appid, &m->gses[i].vlan,
                                  &m->gses[i].prio, &m->gses[i].vlan_outer) != IEC_OK)
                  return IEC_ERR_PARSE;
                if (!(m->gses[i].mac[0] & 0x01)) return IEC_ERR_PARSE; /* GOOSE 目的 MAC 必须是组播 */
                if (m->gses[i].appid > 0x3FFFu) return IEC_ERR_PARSE; /* GOOSE APPID 只能 0000–3FFF */
                {
                  XmlEl *mn = child_named(g, "MinTime");
                  XmlEl *mx = child_named(g, "MaxTime");
                  uint32_t t1 = m->gses[i].t1_ms;
                  uint32_t t0 = m->gses[i].t0_ms;
                  if (mn && scl_duration_ms(m, mn, &t1) != IEC_OK) return IEC_ERR_PARSE;
                  if (mx && scl_duration_ms(m, mx, &t0) != IEC_OK) return IEC_ERR_PARSE;
                  if (t1 > t0) return IEC_ERR_PARSE; /* MinTime 不能大于 MaxTime */
                  if (mn && !t1) return IEC_ERR_PARSE; /* MinTime 不能是 0 */
                  if (mx && !t0) return IEC_ERR_PARSE; /* MaxTime 不能是 0，否则 TAL 为 0 */
                  m->gses[i].t1_ms = t1;
                  m->gses[i].t0_ms = t0;
                  m->gses[i].interval = t0;
                  if (mx) {
                    uint64_t tal = (uint64_t)t0 * 2ull;
                    m->gses[i].tal_ms = tal > 0xffffffffull ? 0xffffffffu : (uint32_t)tal;
                  }
                }
              }
            }
          } else {
            for (i = 0; i < m->nsv; i++) {
              if (m->svs[i].ld && strcmp(m->svs[i].name, cb) == 0 && strcmp(m->svs[i].ld->inst, ldi) == 0) {
                hit = 1;
                if (apply_address(child_named(g, "Address"), m->svs[i].mac, &m->svs[i].appid, &m->svs[i].vlan,
                                  &m->svs[i].prio, &m->svs[i].vlan_outer) != IEC_OK)
                  return IEC_ERR_PARSE;
                if (m->svs[i].uni) {
                  if (m->svs[i].mac[0] & 0x01) return IEC_ERR_PARSE; /* USVCB 目的必须是单播 */
                } else if (!(m->svs[i].mac[0] & 0x01))
                  return IEC_ERR_PARSE; /* MSVCB 目的必须是组播 */
                if (m->svs[i].appid < 0x4000u || m->svs[i].appid > 0x7FFFu)
                  return IEC_ERR_PARSE; /* 采样值 APPID 只能 4000–7FFF */
              }
            }
          }
          if (!hit) return IEC_ERR_PARSE; /* cbName 对不上本模型的 GoCB/SvCB */
        }
      }
    }
    if (nsub < 1) return IEC_ERR_PARSE; /* Communication 至少有一个 SubNetwork */
  }
  /* SettingControl 在 DO 建完之后才读到。按最终 NumOfSG 扩全部嵌套定值。 */
  iec_sg_fit_model(m);
  {
    int crc = scan_controls(m);
    if (crc != IEC_OK) return crc;
  }
  {
    int i;
    for (i = 0; i < m->nrcb; i++) {
      int j;
      if (!m->rcbs[i].rpt_id[0]) return IEC_ERR_PARSE;
      for (j = i + 1; j < m->nrcb; j++)
        if (strcmp(m->rcbs[i].rpt_id, m->rcbs[j].rpt_id) == 0) return IEC_ERR_PARSE; /* 多个实例的 RptID 必须不同 */
    }
    for (i = 0; i < m->ngse; i++) {
      int j;
      if (!m->gses[i].go_id[0]) return IEC_ERR_PARSE;
      for (j = i + 1; j < m->ngse; j++)
        if (strcmp(m->gses[i].go_id, m->gses[j].go_id) == 0) return IEC_ERR_PARSE; /* 多个 GoCB 的 GoID 必须不同 */
    }
    for (i = 0; i < m->nsv; i++) {
      int j;
      if (!m->svs[i].sv_id[0]) return IEC_ERR_PARSE;
      for (j = i + 1; j < m->nsv; j++)
        if (strcmp(m->svs[i].sv_id, m->svs[j].sv_id) == 0) return IEC_ERR_PARSE; /* 多个 SvCB 的 svID 必须不同 */
    }
    for (i = 0; i < m->ngse; i++) {
      int j;
      for (j = i + 1; j < m->ngse; j++)
        if (m->gses[i].appid == m->gses[j].appid) return IEC_ERR_PARSE; /* GOOSE APPID 必须不同 */
      for (j = 0; j < m->nsv; j++)
        if (m->gses[i].appid == m->svs[j].appid) return IEC_ERR_PARSE; /* GOOSE 与采样值 APPID 不能相同 */
    }
    for (i = 0; i < m->nsv; i++) {
      int j;
      for (j = i + 1; j < m->nsv; j++)
        if (m->svs[i].appid == m->svs[j].appid) return IEC_ERR_PARSE; /* 采样值 APPID 必须不同 */
    }
    for (i = 0; i < m->ngse; i++) {
      int j;
      for (j = i + 1; j < m->ngse; j++)
        if (memcmp(m->gses[i].mac, m->gses[j].mac, 6) == 0) return IEC_ERR_PARSE; /* GOOSE 目的 MAC 必须不同 */
      for (j = 0; j < m->nsv; j++)
        if (memcmp(m->gses[i].mac, m->svs[j].mac, 6) == 0)
          return IEC_ERR_PARSE; /* GOOSE 与采样值目的 MAC 不能相同 */
    }
    for (i = 0; i < m->nsv; i++) {
      int j;
      for (j = i + 1; j < m->nsv; j++)
        if (memcmp(m->svs[i].mac, m->svs[j].mac, 6) == 0) return IEC_ERR_PARSE; /* 采样值目的 MAC 必须不同 */
    }
    for (i = 0; i < m->nlcb; i++)
      if (!m->lcbs[i].log_ref[0]) return IEC_ERR_PARSE;
    if (m->nrcb && !(m->svc & IEC_SVC_REPORT)) return IEC_ERR_PARSE; /* Services 没开报告却写了 ReportControl */
    if (m->ngse && !(m->svc & IEC_SVC_GOOSE)) return IEC_ERR_PARSE;
    if (m->nsv && !(m->svc & IEC_SVC_SV)) return IEC_ERR_PARSE;
    if (m->nlcb && !(m->svc & IEC_SVC_LOG)) return IEC_ERR_PARSE;
    if (m->sg_seen && !(m->svc & IEC_SVC_SG)) return IEC_ERR_PARSE;
    if (m->cap_conf_ds != 0xffffffffu && (uint32_t)m->nset > m->cap_conf_ds) return IEC_ERR_PARSE;
    if (m->cap_conf_attr != 0xffffffffu) {
      for (i = 0; i < m->nset; i++)
        if (m->sets[i] && (uint32_t)m->sets[i]->nmem > m->cap_conf_attr) return IEC_ERR_PARSE;
    }
    if (m->cap_rpt != 0xffffffffu && (uint32_t)m->nrcb > m->cap_rpt)
      return IEC_ERR_PARSE; /* ConfReportControl max 按展开后的实例计 */
    if (m->set_rpt_seen && m->cap_rpt != 0xffffffffu &&
        (m->set_rpt_cb == 2 || m->set_rptid == 2 || m->set_rpt_ds == 2 || m->set_opt == 2 || m->set_buf == 2 ||
         m->set_trg == 2 || m->set_intg == 2) &&
        (uint32_t)m->nrcb != m->cap_rpt)
      return IEC_ERR_PARSE; /* ReportSettings 有 Fix 时不能再增删报告实例 */
    if (m->set_log_seen && m->cap_log != 0xffffffffu &&
        (m->set_log_cb == 2 || m->set_log_ena == 2 || m->set_log_ds == 2 || m->set_log_trg == 2 ||
         m->set_log_intg == 2) &&
        (uint32_t)m->nlcb != m->cap_log)
      return IEC_ERR_PARSE; /* LogSettings 有 Fix 时日志控制块个数必须等于 max */
    if (m->set_gse_seen && m->cap_goose != 0xffffffffu &&
        (m->set_go_cb == 2 || m->set_go_id == 2 || m->set_go_ds == 2 || m->set_go_label == 2) &&
        (uint32_t)m->ngse != m->cap_goose)
      return IEC_ERR_PARSE; /* GSESettings 有 Fix 时 GOOSE 个数必须等于 max */
    if (m->set_sv_seen && m->cap_sv != 0xffffffffu &&
        (m->set_sv_cb == 2 || m->set_sv_id == 2 || m->set_sv_ds == 2 || m->set_sv_opt == 2 || m->set_sv_rate == 2 ||
         m->set_sv_asdu == 2) &&
        (uint32_t)m->nsv != m->cap_sv)
      return IEC_ERR_PARSE; /* SMVSettings 有 Fix 时采样值控制块个数必须等于 max */
    if (m->cap_rpt_buf != 0xffffffffu) {
      uint32_t nbr = 0;
      if (m->cap_rpt != 0xffffffffu && m->cap_rpt_buf > m->cap_rpt) return IEC_ERR_PARSE; /* maxBuf 不能大于 max */
      for (i = 0; i < m->nrcb; i++)
        if (m->rcbs[i].buffered) nbr++;
      if (nbr > m->cap_rpt_buf) return IEC_ERR_PARSE; /* BRCB 实例超过 maxBuf */
    }
    if (m->cap_log != 0xffffffffu && (uint32_t)m->nlcb > m->cap_log) return IEC_ERR_PARSE;
    if (m->cap_goose != 0xffffffffu && (uint32_t)m->ngse > m->cap_goose) return IEC_ERR_PARSE;
    if (m->cap_sv != 0xffffffffu && (uint32_t)m->nsv > m->cap_sv) return IEC_ERR_PARSE;
    if (m->cap_sigref != 0xffffffffu && (uint32_t)m->nref > m->cap_sigref) return IEC_ERR_PARSE; /* ConfSigRef max */
    {
      uint32_t ngo = 0, nsv = 0;
      for (i = 0; i < m->nref; i++) {
        const char *st = m->ext[i].svc;
        if (st[0] && strcmp(st, "SMV") == 0) nsv++;
        else if (!st[0] || strcmp(st, "GOOSE") == 0) ngo++; /* 空 serviceType 按 GOOSE 订阅计 */
      }
      if (m->cap_sub_go != 0xffffffffu && ngo > m->cap_sub_go) return IEC_ERR_PARSE; /* SupSubscription maxGo */
      if (m->cap_sub_sv != 0xffffffffu && nsv > m->cap_sub_sv) return IEC_ERR_PARSE; /* maxSv */
      if (m->cli_svc_seen) {
        if (ngo && !(m->cli_svc & IEC_CLI_GOOSE)) return IEC_ERR_PARSE; /* ClientServices 没开 goose 不能订 GOOSE */
        if (nsv && !(m->cli_svc & IEC_CLI_SV)) return IEC_ERR_PARSE; /* ClientServices 没开 sv 不能订采样值 */
        if (m->cli_max_goose != 0xffffffffu && ngo > m->cli_max_goose)
          return IEC_ERR_PARSE; /* ClientServices maxGOOSE */
        if (m->cli_max_smv != 0xffffffffu && nsv > m->cli_max_smv) return IEC_ERR_PARSE; /* maxSMV */
        if (m->cli_max_attr != 0xffffffffu && (uint32_t)m->nref > m->cli_max_attr)
          return IEC_ERR_PARSE; /* ClientServices maxAttributes */
      }
    }
    if (m->svc_seen) {
      for (i = 0; i < m->nrcb; i++) {
        if (m->rpt_bufmode == 1 && m->rcbs[i].buffered) return IEC_ERR_PARSE;
        if (m->rpt_bufmode == 2 && !m->rcbs[i].buffered) return IEC_ERR_PARSE;
      }
      if (!m->go_fix_svc) {
        for (i = 0; i < m->ngse; i++)
          if (m->gses[i].fixed_len == 1) return IEC_ERR_PARSE; /* GOOSE 未声明 fixedOffs */
      }
      for (i = 0; i < m->nsv; i++) {
        if (m->sv_delivery == 0 && m->svs[i].uni) return IEC_ERR_PARSE;
        if (m->sv_delivery == 1 && !m->svs[i].uni) return IEC_ERR_PARSE;
      }
      if (m->name_len) {
        if (strlen(m->ied) > m->name_len || strlen(m->ap) > m->name_len) return IEC_ERR_PARSE;
        for (i = 0; i < m->nld; i++) {
          IecNode *ln;
          if (m->lds[i].inst && strlen(m->lds[i].inst) > m->name_len) return IEC_ERR_PARSE;
          for (ln = m->lds[i].lns; ln; ln = ln->next) {
            if (ln->name && strlen(ln->name) > m->name_len) return IEC_ERR_PARSE;
            if (node_name_long(ln->child, m->name_len)) return IEC_ERR_PARSE;
          }
        }
        for (i = 0; i < m->nset; i++) {
          const char *nm = m->sets[i] ? m->sets[i]->name : NULL;
          if (nm && strlen(nm) > m->name_len) return IEC_ERR_PARSE;
        }
        for (i = 0; i < m->nrcb; i++)
          if (m->rcbs[i].name && strlen(m->rcbs[i].name) > m->name_len) return IEC_ERR_PARSE;
        for (i = 0; i < m->ngse; i++)
          if (m->gses[i].name && strlen(m->gses[i].name) > m->name_len) return IEC_ERR_PARSE;
        for (i = 0; i < m->nsv; i++)
          if (m->svs[i].name && strlen(m->svs[i].name) > m->name_len) return IEC_ERR_PARSE;
        for (i = 0; i < m->nlcb; i++)
          if (m->lcbs[i].name && strlen(m->lcbs[i].name) > m->name_len) return IEC_ERR_PARSE;
        for (i = 0; i < m->nlog; i++)
          if (m->logs[i].name && strlen(m->logs[i].name) > m->name_len) return IEC_ERR_PARSE;
        for (i = 0; i < m->nlcb; i++)
          if (m->lcbs[i].log_ref[0] && strlen(m->lcbs[i].log_ref) > m->name_len) return IEC_ERR_PARSE;
      }
      if (m->n_sv_rate) {
        for (i = 0; i < m->n_sv_rate; i++) {
          if (m->sv_rates[i].mod == 1 && !m->sv_sps) return IEC_ERR_PARSE; /* SamplesPerSec 要 samplesPerSec */
        }
        for (i = 0; i < m->nsv; i++) {
          int k, hit = 0;
          uint8_t mod = (uint8_t)m->svs[i].smp_mod;
          for (k = 0; k < m->n_sv_rate; k++)
            if (m->sv_rates[k].mod == mod && m->sv_rates[k].v == m->svs[i].smp_rate) hit = 1;
          if (!hit) return IEC_ERR_PARSE; /* smpRate 不在 SMVSettings 列表里 */
        }
      }
      if (m->set_sv_seen) {
        for (i = 0; i < m->nsv; i++) {
          if ((m->svs[i].opt & IEC_SVOPT_GMID) && !m->sv_synch_src)
            return IEC_ERR_PARSE; /* gmIdentity 要 SMVSettings synchSrcId */
        }
      }
      if (m->ipv6[0] && !m->comm_ipv6) return IEC_ERR_PARSE; /* 写了 IPv6 地址就要 CommProt ipv6 */
      if (!(m->svc & IEC_SVC_LDNAME)) {
        for (i = 0; i < m->nld; i++) {
          char def[IEC_MMS_DOMAIN_MAX];
          int dn = snprintf(def, sizeof(def), "%s%s", m->ied, m->lds[i].inst ? m->lds[i].inst : "");
          if (dn < 0 || (size_t)dn >= sizeof(def)) return IEC_ERR_PARSE;
          if (m->lds[i].domain && strcmp(m->lds[i].domain, def) != 0) return IEC_ERR_PARSE; /* ldName 要 ConfLdName */
        }
      }
    }
  }
  return m->nld > 0 ? IEC_OK : IEC_ERR_PARSE;
}

/* 读入整个 SCL 文件。调用方释放 *buf。 */
static int scl_read_file(const char *path, char **buf, size_t *n) {
  FILE *f;
  long sz;
  if (!path || !buf || !n) return IEC_ERR_ARG;
  *buf = NULL;
  *n = 0;
  f = fopen(path, "rb");
  if (!f) return IEC_ERR_IO;
  if (fseek(f, 0, SEEK_END) != 0) {
    fclose(f);
    return IEC_ERR_IO;
  }
  sz = ftell(f);
  if (sz < 0) {
    fclose(f);
    return IEC_ERR_IO;
  }
  rewind(f);
  *buf = (char *)malloc((size_t)sz + 1);
  if (!*buf) {
    fclose(f);
    return IEC_ERR_NOMEM;
  }
  *n = fread(*buf, 1, (size_t)sz, f);
  fclose(f);
  (*buf)[*n] = 0;
  return IEC_OK;
}

/* 解析 SCL 根。成功后调用方 xml_free。 */
static int scl_parse_root(const char *xml, size_t len, XmlEl **root_out) {
  char *copy;
  XmlEl *root = NULL;
  const char *p;
  XmlEl *use;
  if (!xml || !root_out) return IEC_ERR_ARG;
  if (!iec_utf8_ok((const uint8_t *)xml, len)) return IEC_ERR_PARSE; /* SCL 正文必须是合法 UTF-8，且不能夹 0 */
  *root_out = NULL;
  copy = (char *)malloc(len + 1);
  if (!copy) return IEC_ERR_NOMEM;
  memcpy(copy, xml, len);
  copy[len] = 0;
  p = copy;
  if (len >= 3 && (unsigned char)p[0] == 0xef) p += 3;
  p = parse_el(p, &root);
  if (p) {
    p = skip_ws(p);
    while (p && (strncmp(p, "<!--", 4) == 0 || strncmp(p, "<?", 2) == 0)) {
      if (strncmp(p, "<!--", 4) == 0) {
        p = strstr(p, "-->");
        if (!p) break;
        p += 3;
      } else {
        p = strstr(p, "?>");
        if (!p) break;
        p += 2;
      }
      p = skip_ws(p);
    }
  }
  if (!root || !p || *p) {
    xml_free(root);
    free(copy);
    return IEC_ERR_PARSE; /* 根后面不能剩半截 */
  }
  free(copy);
  if (!root) return IEC_ERR_PARSE;
  use = root;
  if (strcmp(root->name, "SCL") != 0) {
    use = child_named(root, "SCL");
    if (!use) {
      xml_free(root);
      return IEC_ERR_PARSE;
    }
  }
  *root_out = root;
  (void)use;
  return IEC_OK;
}

/* 从已解析根取出要用的 SCL 节点。 */
static XmlEl *scl_root_el(XmlEl *root) {
  if (!root) return NULL;
  if (strcmp(root->name, "SCL") == 0) return root;
  return child_named(root, "SCL");
}

/* 检查一个 IED 的结构：Services 至多一次，至少一个 AccessPoint，
   Server / ServerAt / LN 互斥，ServerAt 指向本 IED 的 AP，KDC 带必填名。
   没选中装入的 IED 也要过这些检查。 */
static int ied_struct_ok(IecModel *m, XmlEl *ied) {
  XmlEl *a, *b, *kdc, *ch;
  int nap = 0, nsvc = 0;
  if (!m || !ied) return IEC_ERR_PARSE;
  if (attr(ied, "engRight") && attr(ied, "engRight")[0] && strcmp(attr(ied, "engRight"), "full") != 0 &&
      strcmp(attr(ied, "engRight"), "fix") != 0 && strcmp(attr(ied, "engRight"), "dataflow") != 0)
    return IEC_ERR_PARSE;
  if (attr(ied, "originalSclVersion") && attr(ied, "originalSclVersion")[0]) {
    const char *ov = attr(ied, "originalSclVersion");
    if (strlen(ov) != 4 || ov[0] != '2' || ov[1] < '0' || ov[1] > '2' || ov[2] < '0' || ov[2] > '9' ||
        ov[3] < '0' || ov[3] > '9')
      return IEC_ERR_PARSE;
  }
  if (attr(ied, "originalSclRevision") && attr(ied, "originalSclRevision")[0]) {
    const char *orv = attr(ied, "originalSclRevision");
    if (orv[1] || orv[0] < 'A' || orv[0] > 'Z') return IEC_ERR_PARSE;
  }
  if (attr(ied, "originalSclRelease") && attr(ied, "originalSclRelease")[0]) {
    uint32_t rel = 0;
    if (scl_u32(attr(ied, "originalSclRelease"), &rel) != 0 || rel < 1 || rel > 255) return IEC_ERR_PARSE;
  }
  for (ch = ied->child; ch; ch = ch->next)
    if (strcmp(ch->name, "Services") == 0) nsvc++;
  if (nsvc > 1) return IEC_ERR_PARSE; /* IED 的 Services 只能有一个 */
  for (a = ied->child; a; a = a->next) {
    const char *na;
    int nsv = 0, nsat = 0, nln = 0, napsvc = 0;
    int bv = 0;
    if (strcmp(a->name, "AccessPoint") != 0) continue;
    nap++;
    na = attr(a, "name");
    if (!na || !na[0]) return IEC_ERR_PARSE;
    if (m->scl_edition >= IEC_EDITION_2) {
      if (!name_ap_ok(na)) return IEC_ERR_PARSE;
      if (name_over(na, m->scl_edition >= IEC_EDITION_2_1 ? 32u : 64u)) return IEC_ERR_PARSE;
    }
    if (scl_bool_attr(attr(a, "router"), &bv) < 0 || scl_bool_attr(attr(a, "clock"), &bv) < 0 ||
        scl_bool_attr(attr(a, "kdc"), &bv) < 0)
      return IEC_ERR_PARSE;
    for (ch = a->child; ch; ch = ch->next) {
      if (strcmp(ch->name, "Server") == 0) nsv++;
      else if (strcmp(ch->name, "ServerAt") == 0) nsat++;
      else if (strcmp(ch->name, "LN") == 0) nln++;
      else if (strcmp(ch->name, "Services") == 0) napsvc++;
    }
    if (nsv > 1 || nsat > 1 || napsvc > 1) return IEC_ERR_PARSE;
    if ((nsv ? 1 : 0) + (nsat ? 1 : 0) + (nln ? 1 : 0) > 1)
      return IEC_ERR_PARSE; /* AccessPoint 的 Server、ServerAt、LN 只能选一种 */
    if (nsat) {
      const char *sap = attr(child_named(a, "ServerAt"), "apName");
      int hit = 0;
      if (!sap || !sap[0]) return IEC_ERR_PARSE;
      if (m->scl_edition >= IEC_EDITION_2 && !name_ap_ok(sap)) return IEC_ERR_PARSE;
      for (b = ied->child; b; b = b->next) {
        if (strcmp(b->name, "AccessPoint") == 0 && attr(b, "name") && strcmp(attr(b, "name"), sap) == 0) hit = 1;
      }
      if (!hit) return IEC_ERR_PARSE;
    }
    if (child_named(a, "GOOSESecurity") || child_named(a, "SMVSecurity")) return IEC_ERR_PARSE;
    for (b = a->next; b; b = b->next) {
      const char *nb;
      if (strcmp(b->name, "AccessPoint") != 0) continue;
      nb = attr(b, "name");
      if (nb && strcmp(na, nb) == 0) return IEC_ERR_PARSE;
    }
  }
  if (nap < 1) return IEC_ERR_PARSE;
  for (kdc = ied->child; kdc; kdc = kdc->next) {
    const char *ki, *ka;
    if (strcmp(kdc->name, "KDC") != 0) continue;
    ki = attr(kdc, "iedName");
    ka = attr(kdc, "apName");
    if (!ki || !ki[0] || !ka || !ka[0]) return IEC_ERR_PARSE;
    if (m->scl_edition >= IEC_EDITION_2 && (!name_ied_ok(ki) || !name_ap_ok(ka))) return IEC_ERR_PARSE;
  }
  return IEC_OK;
}

/* SCL 根下该元素至多出现一次。没出现也算通过。 */
static int scl_root_once(XmlEl *root, const char *name) {
  XmlEl *c;
  int n = 0;
  if (!root || !name) return IEC_ERR_PARSE;
  for (c = root->child; c; c = c->next)
    if (strcmp(c->name, name) == 0) n++;
  return n > 1 ? IEC_ERR_PARSE : IEC_OK;
}

/* 元素下该子节点至多 maxn 个。 */
static int xml_at_most(XmlEl *el, const char *name, int maxn) {
  XmlEl *c;
  int n = 0;
  if (!el || !name || maxn < 0) return IEC_ERR_PARSE;
  for (c = el->child; c; c = c->next)
    if (strcmp(c->name, name) == 0) n++;
  return n > maxn ? IEC_ERR_PARSE : IEC_OK;
}

/* 解析 SCL 文本并装入指定 IED / AccessPoint。ied/ap 空表示第一个。
   model 模型句柄；xml SCL 文本；len 字节长度；ied IED 名；ap AccessPoint 名。 */
int iec_model_load_memory_ied(IecModel *model, const char *xml, size_t len, const char *ied, const char *ap) {
  XmlEl *root = NULL;
  XmlEl *scl;
  int rc;
  if (!model || !xml) return IEC_FAIL(IEC_ERR_ARG, "model or xml is null");
  if (model->nld > 0 || model->ied[0]) return IEC_FAIL(IEC_ERR_STATE, "model already loaded"); /* 同一模型只能装一次 */
  rc = scl_parse_root(xml, len, &root);
  if (rc != IEC_OK) return IEC_FAIL(rc, "xml has no root");
  scl = scl_root_el(root);
  if (!scl) {
    xml_free(root);
    return IEC_FAIL(IEC_ERR_PARSE, "root is not SCL");
  }
  rc = load_tree(model, scl, ied, ap);
  xml_free(root);
  if (rc != IEC_OK) {
    iec_model_reset(model); /* 失败不留半棵树 */
    return IEC_FAIL(rc, "SCL tree failed, %u bytes", (unsigned)len);
  }
  return IEC_OK;
}

/* 解析 SCL 文本并装入模型。未指定 IED 时取第一个 IED 的第一个带 Server 的 AccessPoint。
   model 模型句柄；xml SCL 文本；len 字节长度。 */
int iec_model_load_memory(IecModel *model, const char *xml, size_t len) {
  return iec_model_load_memory_ied(model, xml, len, NULL, NULL);
}

/* 读入整个文件再调用内存装入。
   model 模型句柄；path SCL 文件路径；ied IED 名，空为第一个；ap AccessPoint 名，空为第一个。 */
int iec_model_load_file_ied(IecModel *model, const char *path, const char *ied, const char *ap) {
  char *buf = NULL;
  size_t n = 0;
  int rc;
  if (!model || !path) return IEC_FAIL(IEC_ERR_ARG, "model or path is null");
  rc = scl_read_file(path, &buf, &n);
  if (rc != IEC_OK) return IEC_FAIL(rc, "cannot open %s", path);
  rc = iec_model_load_memory_ied(model, buf, n, ied, ap);
  free(buf);
  if (rc != IEC_OK) return rc;
  IEC_INFO("loaded %s", path);
  return IEC_OK;
}

/* 读入整个文件再调用内存装入。
   model 模型句柄；path SCL 文件路径。 */
int iec_model_load_file(IecModel *model, const char *path) {
  return iec_model_load_file_ied(model, path, NULL, NULL);
}

/* 往多行缓冲追加一个名字。装不下失败，不截断。 */
static int scl_put_name(char *buf, size_t cap, size_t *used, const char *name) {
  size_t n = name ? strlen(name) : 0;
  if (!buf || !used || cap < 2) return IEC_ERR_ARG;
  if (*used + n + 2 > cap) return IEC_ERR_ARG;
  if (n) memcpy(buf + *used, name, n);
  *used += n;
  buf[(*used)++] = '\n';
  buf[*used] = 0;
  return IEC_OK;
}

/* 列出 SCL 里全部 IED 名，每行一个。 */
int iec_scl_ied_names(const char *xml, size_t len, char *buf, size_t cap) {
  XmlEl *root = NULL, *scl, *ied;
  size_t used = 0;
  int rc;
  if (buf && cap) buf[0] = 0;
  if (!xml || !buf || cap < 2) return IEC_ERR_ARG;
  rc = scl_parse_root(xml, len, &root);
  if (rc != IEC_OK) return rc;
  scl = scl_root_el(root);
  if (!scl) {
    xml_free(root);
    return IEC_ERR_PARSE;
  }
  for (ied = scl->child; ied; ied = ied->next) {
    const char *nm;
    if (strcmp(ied->name, "IED") != 0) continue;
    nm = attr(ied, "name") ? attr(ied, "name") : "";
    if (scl_put_name(buf, cap, &used, nm) != IEC_OK) {
      xml_free(root);
      return IEC_ERR_ARG;
    }
  }
  xml_free(root);
  return IEC_OK;
}

/* 列出某个 IED 的 AccessPoint 名。ied 空表示第一个 IED。 */
int iec_scl_ap_names(const char *xml, size_t len, const char *ied, char *buf, size_t cap) {
  XmlEl *root = NULL, *scl, *el, *hit = NULL;
  size_t used = 0;
  int rc;
  if (buf && cap) buf[0] = 0;
  if (!xml || !buf || cap < 2) return IEC_ERR_ARG;
  rc = scl_parse_root(xml, len, &root);
  if (rc != IEC_OK) return rc;
  scl = scl_root_el(root);
  if (!scl) {
    xml_free(root);
    return IEC_ERR_PARSE;
  }
  for (el = scl->child; el; el = el->next) {
    const char *nm;
    if (strcmp(el->name, "IED") != 0) continue;
    nm = attr(el, "name") ? attr(el, "name") : "";
    if (ied && ied[0]) {
      if (strcmp(nm, ied) == 0) {
        hit = el;
        break;
      }
    } else {
      hit = el;
      break;
    }
  }
  if (!hit) {
    xml_free(root);
    return IEC_ERR_NOT_FOUND;
  }
  for (el = hit->child; el; el = el->next) {
    const char *nm;
    if (strcmp(el->name, "AccessPoint") != 0) continue;
    nm = attr(el, "name") ? attr(el, "name") : "";
    if (scl_put_name(buf, cap, &used, nm) != IEC_OK) {
      xml_free(root);
      return IEC_ERR_ARG;
    }
  }
  xml_free(root);
  return IEC_OK;
}

/* 从文件列出 IED 名。 */
int iec_scl_ied_names_file(const char *path, char *buf, size_t cap) {
  char *xml = NULL;
  size_t n = 0;
  int rc;
  if (!path) return IEC_ERR_ARG;
  rc = scl_read_file(path, &xml, &n);
  if (rc != IEC_OK) return rc;
  rc = iec_scl_ied_names(xml, n, buf, cap);
  free(xml);
  return rc;
}

/* 从文件列出 AccessPoint 名。 */
int iec_scl_ap_names_file(const char *path, const char *ied, char *buf, size_t cap) {
  char *xml = NULL;
  size_t n = 0;
  int rc;
  if (!path) return IEC_ERR_ARG;
  rc = scl_read_file(path, &xml, &n);
  if (rc != IEC_OK) return rc;
  rc = iec_scl_ap_names(xml, n, ied, buf, cap);
  free(xml);
  return rc;
}
