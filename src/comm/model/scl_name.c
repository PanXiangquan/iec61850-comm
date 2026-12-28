/* scl.c：名字、Header 与定值唯一性。 */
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

