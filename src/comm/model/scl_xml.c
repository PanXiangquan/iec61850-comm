/* scl.c：XML 读取与类型模板。 */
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

/* 读 RptEnabled 下的 ClientLN。 */
static int bind_clients(IecModel *m, XmlEl *en, char **dst);
/* 读控制块下的 IEDName。 */
static int bind_ied_names(IecModel *m, XmlEl *cb, char **dst);
/* SCL ix 选中数组元素。 */
static IecNode *node_ix(IecNode *n, const char *ixs);
/* 把 DA/BDA/DAI 下的全部 Val 写进叶子。 */
static int apply_vals(IecModel *m, IecNode *da, XmlEl *el);
/* 记下 valImport。 */
static int bind_vi(XmlEl *el, IecNode *n);
/* 名字超过 cap 则非 0。 */
static int name_over(const char *s, size_t cap);
/* tAcsiName / tDataSetName / tCBName / tLogName：[A-Za-z][0-9A-Za-z_]*。 */
static int name_acsi_ok(const char *s);
/* tIEDName：字母开头，不能叫 None。 */
static int name_ied_ok(const char *s);
/* 点分 IPv4。 */
static int scl_ipv4(const char *text, char *dst, size_t cap);
/* SCL IPv6：恰好 8 组 1～4 位小写十六进制，7 个冒号。 */
static int scl_ipv6(const char *text, char *dst, size_t cap);
/* IPv6-SUBNET：/1 … /127，与 2007B4 模式一致。 */
static int scl_ipv6_subnet(const char *text, char *dst, size_t cap);
/* tDataName：[A-Z][0-9A-Za-z]*，没有下划线。 */
static int name_do_ok(const char *s);
/* tAttributeNameEnum：预定义名，或 tRestrName1stL。 */
static int name_attr_ok(const char *s);
/* tSubDataName：小写字母开头，没有下划线。 */
static int name_sdo_ok(const char *s);
/* tLDInst：[A-Za-z0-9][0-9A-Za-z_]*。 */
static int name_ldinst_ok(const char *s);
/* tLDName：[A-Za-z][0-9A-Za-z_]*。 */
static int name_ldname_ok(const char *s);
/* tAccessPointName：[A-Za-z0-9][0-9A-Za-z_]*。 */
static int name_ap_ok(const char *s);
/* tPrefix：空，或字母开头。 */
static int name_prefix_ok(const char *s);
/* tLNClassEnum：恰好 4 个大写字母。 */
static int name_lnclass_ok(const char *s);
/* tLNInst：1 到 12 位数字。 */
static int name_lninst_ok(const char *s);
/* tFullDOName：大写 DO，可选一层小写 SDO 及 (ix)。 */
static int name_fulldo_ok(const char *s);
/* tFullAttributeName：字母开头，可多层，每段可带 (ix)。 */
static int name_fullattr_ok(const char *s);
/* tAssociationID：[0-9A-Za-z]+。 */
static int name_associd_ok(const char *s);
/* 数组元素在树上的名字是十进制下标，不是 tAttributeName。 */
static int name_arr_ix(const char *s);
/* ix 没写合法；写了必须是无符号整数。 */
static int ix_attr_ok(const char *ixs);
/* 两个 ix 都空，或文本相同。 */
static int ix_same(const char *a, const char *b);
/* 按点号往下走。 */
static IecNode *walk_full_name(IecNode *n, const char *path);
/* SCL tFCEnum。 */
static int fc_scl(const char *fc);
/* DOType cdc：1 到 5 个字母。 */
static int cdc_ok(const char *cdc);
/* bType=PhyComAddr 且没写 type 时，按 8-1 展开 Addr/PRIORITY/VID/APPID。 */
static int fill_phycom(IecModel *m, IecNode *parent, const char *fc);
/* DataTypeTemplates 的必填子节点、唯一名和 2007 字符。 */
static int templates_schema_ok(IecModel *m, XmlEl *templates);
/* tMessageID：1 到 129 个可见 ASCII。 */
static int msg_id_ok(const char *s);
/* tID：1 到 255 个非空白字符。 */
static int t_id_ok(const char *s);
/* 检查 IED 下 SCL 结构是否可装入。 */
static int ied_struct_ok(IecModel *m, XmlEl *ied);
/* 2007B4：该元素下不能出现 schema 没有的子元素。 */
static int xml_schema_kids(XmlEl *el, int ln0);
/* 读 SCL 根上的 schema 版本属性。 */
static int xml_schema_attrs(XmlEl *el);
/* 子元素名是否在允许表里。 */
static int xml_name_in(const char *nm, const char *const *ok);
/* 命名空间属性和 schemaLocation 允许留下；它们不是 SCL 业务属性。 */
static int xml_ns_attr(const char *k);
/* SCL 根下该元素至多出现一次。 */
static int scl_root_once(XmlEl *root, const char *name);
/* 元素下该子节点至多 maxn 个。 */
static int xml_at_most(XmlEl *el, const char *name, int maxn);
/* tPrivate 必须带非空 type。 */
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

/* 递归解析一个元素。 */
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
/* 按 DOType 建立数据对象。 */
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

