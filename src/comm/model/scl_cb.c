/* scl.c：日志控制块、访问点与认证。 */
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

