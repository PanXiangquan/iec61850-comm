/* scl.c：模式、私有属性与模板检查。 */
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
    if (strcmp(a->k, "uuid") == 0) continue; /* Ed2.2：各元素可带 UUID，不参与通讯 */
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

