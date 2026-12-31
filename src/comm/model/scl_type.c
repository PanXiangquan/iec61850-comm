/* scl.c：DAType、DOType 与初值。 */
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

/* 模板树上是否已有该名字的 DA/SDO。 */
static int has_da(IecNode *n, const char *name) { return n && name && iec_node_child_named(n, name); }

/* 子节点里是否出现名单中的任一名字。WYE 相别按 7-3 可选，至少要有一相。 */
static int has_any(IecNode *n, const char *const *names, int nn) {
  int i;
  if (!n || !names || nn < 1) return 0;
  for (i = 0; i < nn; i++)
    if (has_da(n, names[i])) return 1;
  return 0;
}

/* IEC 61850-7-3 预定义 CDC 的必备 DA。非预定义名字只做字母检查。
   可控 CDC 只有写出 Oper/SBO 时才要求 ctlModel，避免把只含 stVal 的 SPC 状态对象当成控制。
   OSG 不强制 setVal：PhyComAddr 测试用 cdc=OSG 且没有 setVal。 */
static int cdc_need(const char *cdc, IecNode *n) {
  static const char *const wye[] = {"phsA", "phsB", "phsC", "neut", "net", "res"};
  static const char *const del[] = {"phsAB", "phsBC", "phsCA"};
  static const char *const seq[] = {"c1", "c2", "c3"};
  static const char *const hwye[] = {"phsAHar", "phsBHar", "phsCHar", "neutHar", "netHar", "resHar", "har",
                                     "phsA",   "phsB",    "phsC"};
  static const char *const hdel[] = {"phsABHar", "phsBCHar", "phsCAHar", "har", "phsAB", "phsBC", "phsCA"};
  int ctl;
  if (!cdc || !n) return 0;
  ctl = has_da(n, "Oper") || has_da(n, "SBO") || has_da(n, "SBOw") || has_da(n, "Cancel");
  if (strcmp(cdc, "SPS") == 0 || strcmp(cdc, "DPS") == 0 || strcmp(cdc, "INS") == 0 || strcmp(cdc, "ENS") == 0 ||
      strcmp(cdc, "VSS") == 0 || strcmp(cdc, "HST") == 0)
    return has_da(n, "stVal") && has_da(n, "q") && has_da(n, "t");
  if (strcmp(cdc, "ACT") == 0) return has_da(n, "general") && has_da(n, "q") && has_da(n, "t");
  if (strcmp(cdc, "ACD") == 0)
    return has_da(n, "general") && has_da(n, "dirGeneral") && has_da(n, "q") && has_da(n, "t");
  if (strcmp(cdc, "MV") == 0) return (has_da(n, "mag") || has_da(n, "instMag")) && has_da(n, "q") && has_da(n, "t");
  if (strcmp(cdc, "CMV") == 0) return (has_da(n, "cVal") || has_da(n, "instCVal")) && has_da(n, "q") && has_da(n, "t");
  if (strcmp(cdc, "SAV") == 0) return has_da(n, "instMag") && has_da(n, "q");
  if (strcmp(cdc, "SPC") == 0 || strcmp(cdc, "DPC") == 0 || strcmp(cdc, "INC") == 0 || strcmp(cdc, "ENC") == 0 ||
      strcmp(cdc, "BSC") == 0 || strcmp(cdc, "ISC") == 0 || strcmp(cdc, "APC") == 0 || strcmp(cdc, "BAC") == 0) {
    if (!(has_da(n, "stVal") && has_da(n, "q") && has_da(n, "t"))) return 0;
    if (ctl && !has_da(n, "ctlModel")) return 0;
    return 1;
  }
  if (strcmp(cdc, "SPG") == 0 || strcmp(cdc, "ING") == 0 || strcmp(cdc, "ENG") == 0 || strcmp(cdc, "VSG") == 0 ||
      strcmp(cdc, "TSG") == 0 || strcmp(cdc, "CUG") == 0 || strcmp(cdc, "STG") == 0)
    return has_da(n, "setVal");
  if (strcmp(cdc, "ASG") == 0) return has_da(n, "setMag") || has_da(n, "setVal");
  if (strcmp(cdc, "ORG") == 0) return has_da(n, "setSrcRef");
  if (strcmp(cdc, "DPL") == 0) return has_da(n, "vendor");
  if (strcmp(cdc, "LPL") == 0) return has_da(n, "vendor") && has_da(n, "swRev");
  if (strcmp(cdc, "HMV") == 0) return has_da(n, "har") && has_da(n, "q") && has_da(n, "t");
  if (strcmp(cdc, "BCR") == 0) return has_da(n, "actVal") && has_da(n, "q") && has_da(n, "t");
  if (strcmp(cdc, "SEC") == 0) return has_da(n, "cnt");
  if (strcmp(cdc, "WYE") == 0) return has_any(n, wye, 6);
  if (strcmp(cdc, "DEL") == 0) return has_any(n, del, 3);
  if (strcmp(cdc, "SEQ") == 0) return has_any(n, seq, 3);
  if (strcmp(cdc, "HWYE") == 0) return has_any(n, hwye, 10);
  if (strcmp(cdc, "HDEL") == 0) return has_any(n, hdel, 7);
  if (strcmp(cdc, "CSD") == 0) return has_da(n, "crvPts");
  if (strcmp(cdc, "CURVE") == 0) return has_da(n, "setCharact");
  if (strcmp(cdc, "CSG") == 0) return has_da(n, "crvPts") || has_da(n, "setCharact");
  if (strcmp(cdc, "CTS") == 0 || strcmp(cdc, "CST") == 0 || strcmp(cdc, "BTS") == 0 || strcmp(cdc, "UTS") == 0 ||
      strcmp(cdc, "LTS") == 0 || strcmp(cdc, "GTS") == 0 || strcmp(cdc, "MTS") == 0 || strcmp(cdc, "NTS") == 0 ||
      strcmp(cdc, "STS") == 0)
    return has_da(n, "objRef") && has_da(n, "serviceType") && has_da(n, "errorCode") && has_da(n, "t");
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
  if (!cdc_need(attr(t, "cdc"), n)) return IEC_ERR_PARSE; /* 7-3 必备 DA 缺失 */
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

