/* scl.c：Services、客户端绑定与物理连接。 */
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
    {
      XmlEl *mc = child_named(el, "McSecurity");
      if (mc) {
        int sig = 0, enc = 0;
        if (scl_bool_def(attr(mc, "signature"), 0, &sig) != 0) return IEC_ERR_PARSE;
        if (scl_bool_def(attr(mc, "encryption"), 0, &enc) != 0) return IEC_ERR_PARSE;
        iec_l2_need(m, 0, sig, enc); /* 密钥仍由 iec_goose_set_sec 提供 */
      }
    }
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
        if (strcmp(ch->name, "McSecurity") == 0) {
          int sig = 0, enc = 0;
          if (scl_bool_def(attr(ch, "signature"), 0, &sig) != 0) return IEC_ERR_PARSE;
          if (scl_bool_def(attr(ch, "encryption"), 0, &enc) != 0) return IEC_ERR_PARSE;
          iec_l2_need(m, 1, sig, enc); /* 密钥仍由 iec_sv_set_sec 提供 */
          continue;
        }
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
      iec_l2_need(m, 0, sig, enc);
      iec_l2_need(m, 1, sig, enc); /* 客户端订阅同样要密钥 */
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

