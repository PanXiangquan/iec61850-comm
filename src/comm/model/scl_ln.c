/* scl.c：逻辑节点、DOI 与报告/GOOSE/SV。 */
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
      r->buf_cap = 1024; /* BRCB 缓冲槽 1024；maxBuf 限制的是实例个数 */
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
    if (se && se[0] && strcmp(se, "None") != 0 && strcmp(se, "Signature") != 0 &&
        strcmp(se, "SignatureAndEncryption") != 0)
      return IEC_ERR_PARSE; /* securityEnable 只能是 None / Signature / SignatureAndEncryption */
    /* 签名和 APDU 加密由 iec_goose_set_sec 打开 */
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
    if (se && se[0] && strcmp(se, "None") != 0 && strcmp(se, "Signature") != 0 &&
        strcmp(se, "SignatureAndEncryption") != 0)
      return IEC_ERR_PARSE; /* securityEnable 只能是 None / Signature / SignatureAndEncryption */
    /* 签名和 APDU 加密由 iec_sv_set_sec 打开 */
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
    if (hv && bv) return IEC_ERR_PARSE; /* 9-2 ASDU security 字段不装；62351-6 走以太网扩展 */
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

