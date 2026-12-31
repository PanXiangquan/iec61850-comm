/* scl.c：从 SCD 装入对端 GOOSE/SV 订阅信息和 ExtRef 通信参数。 */

static XmlEl *scl_find_ied(XmlEl *root, const char *name) {
  XmlEl *ied;
  if (!root || !name || !name[0]) return NULL;
  for (ied = root->child; ied; ied = ied->next) {
    if (strcmp(ied->name, "IED") == 0 && attr(ied, "name") && strcmp(attr(ied, "name"), name) == 0) return ied;
  }
  return NULL;
}

static XmlEl *scl_find_ln0(XmlEl *ied, const char *ld_inst) {
  XmlEl *ap, *server, *ld, *ln;
  if (!ied) return NULL;
  for (ap = ied->child; ap; ap = ap->next) {
    if (strcmp(ap->name, "AccessPoint") != 0) continue;
    server = child_named(ap, "Server");
    if (!server) continue;
    for (ld = server->child; ld; ld = ld->next) {
      if (strcmp(ld->name, "LDevice") != 0) continue;
      if (ld_inst && ld_inst[0] && attr(ld, "inst") && strcmp(attr(ld, "inst"), ld_inst) != 0) continue;
      for (ln = ld->child; ln; ln = ln->next) {
        if (strcmp(ln->name, "LN0") == 0) return ln;
      }
    }
  }
  return NULL;
}

static XmlEl *scl_find_cb(XmlEl *ln0, int is_sv, const char *cb) {
  XmlEl *c;
  const char *want = is_sv ? "SampledValueControl" : "GSEControl";
  if (!ln0 || !cb || !cb[0]) return NULL;
  for (c = ln0->child; c; c = c->next) {
    if (strcmp(c->name, want) == 0 && attr(c, "name") && strcmp(attr(c, "name"), cb) == 0) return c;
  }
  return NULL;
}

static XmlEl *scl_find_ds(XmlEl *ln0, const char *ds) {
  XmlEl *c;
  if (!ln0 || !ds || !ds[0]) return NULL;
  for (c = ln0->child; c; c = c->next) {
    if (strcmp(c->name, "DataSet") == 0 && attr(c, "name") && strcmp(attr(c, "name"), ds) == 0) return c;
  }
  return NULL;
}

static int scl_da_kind(XmlEl *tpl, XmlEl *ied, XmlEl *fcda, IecSubMem *mem) {
  XmlEl *ap, *server, *ld, *ln, *lnt, *doo, *dot, *da, *bda;
  const char *ln_class, *ln_inst, *prefix, *ld_inst, *don, *dan, *ln_type, *do_type, *da_type, *btype;
  char first[65];
  const char *dotp;
  if (!tpl || !ied || !fcda || !mem) return IEC_ERR_PARSE;
  ln_class = attr(fcda, "lnClass");
  ln_inst = attr(fcda, "lnInst");
  prefix = attr(fcda, "prefix");
  ld_inst = attr(fcda, "ldInst");
  don = attr(fcda, "doName");
  dan = attr(fcda, "daName");
  mem->kind = IEC_KIND_BOOL;
  mem->bit_len = 0;
  if (!ln_class || !don) return IEC_OK;
  ln_type = NULL;
  for (ap = ied->child; ap; ap = ap->next) {
    if (strcmp(ap->name, "AccessPoint") != 0) continue;
    server = child_named(ap, "Server");
    if (!server) continue;
    for (ld = server->child; ld; ld = ld->next) {
      if (strcmp(ld->name, "LDevice") != 0) continue;
      if (ld_inst && attr(ld, "inst") && strcmp(attr(ld, "inst"), ld_inst) != 0) continue;
      for (ln = ld->child; ln; ln = ln->next) {
        const char *cls = attr(ln, "lnClass");
        const char *inst = attr(ln, "inst");
        const char *pre = attr(ln, "prefix");
        if (strcmp(ln->name, "LN0") != 0 && strcmp(ln->name, "LN") != 0) continue;
        if (!cls || strcmp(cls, ln_class) != 0) continue;
        if ((ln_inst ? ln_inst : "")[0] && inst && strcmp(inst, ln_inst) != 0) continue;
        if ((prefix ? prefix : "")[0] && pre && strcmp(pre, prefix) != 0) continue;
        ln_type = attr(ln, "lnType");
        break;
      }
      if (ln_type) break;
    }
    if (ln_type) break;
  }
  if (!ln_type) return IEC_OK;
  lnt = NULL;
  for (doo = tpl->child; doo; doo = doo->next) {
    if (strcmp(doo->name, "LNodeType") == 0 && attr(doo, "id") && strcmp(attr(doo, "id"), ln_type) == 0) {
      lnt = doo;
      break;
    }
  }
  if (!lnt) return IEC_OK;
  dotp = strchr(don, '.');
  if (dotp) {
    size_t n = (size_t)(dotp - don);
    if (n >= sizeof(first)) n = sizeof(first) - 1;
    memcpy(first, don, n);
    first[n] = 0;
  } else {
    snprintf(first, sizeof(first), "%s", don);
  }
  do_type = NULL;
  for (doo = lnt->child; doo; doo = doo->next) {
    if (strcmp(doo->name, "DO") == 0 && attr(doo, "name") && strcmp(attr(doo, "name"), first) == 0) {
      do_type = attr(doo, "type");
      break;
    }
  }
  if (!do_type) return IEC_OK;
  dot = NULL;
  for (da = tpl->child; da; da = da->next) {
    if (strcmp(da->name, "DOType") == 0 && attr(da, "id") && strcmp(attr(da, "id"), do_type) == 0) {
      dot = da;
      break;
    }
  }
  if (!dot || !dan || !dan[0]) {
    mem->kind = IEC_KIND_STRUCT;
    return IEC_OK;
  }
  da_type = NULL;
  btype = NULL;
  {
    char rest[65];
    const char *p = dan;
    snprintf(rest, sizeof(rest), "%s", dan);
    p = rest;
    while (p && *p && dot) {
      char piece[65];
      const char *nx = strchr(p, '.');
      size_t n = nx ? (size_t)(nx - p) : strlen(p);
      XmlEl *ch;
      if (n >= sizeof(piece)) n = sizeof(piece) - 1;
      memcpy(piece, p, n);
      piece[n] = 0;
      btype = NULL;
      da_type = NULL;
      for (ch = dot->child; ch; ch = ch->next) {
        if ((strcmp(ch->name, "DA") == 0 || strcmp(ch->name, "BDA") == 0 || strcmp(ch->name, "SDO") == 0) &&
            attr(ch, "name") && strcmp(attr(ch, "name"), piece) == 0) {
          btype = attr(ch, "bType");
          da_type = attr(ch, "type");
          break;
        }
      }
      if (!btype) break;
      if (!nx) break;
      if (strcmp(btype, "Struct") == 0 && da_type) {
        XmlEl *nt = NULL;
        for (bda = tpl->child; bda; bda = bda->next) {
          if (strcmp(bda->name, "DAType") == 0 && attr(bda, "id") && strcmp(attr(bda, "id"), da_type) == 0) {
            nt = bda;
            break;
          }
        }
        dot = nt;
        p = nx + 1;
      } else
        break;
    }
  }
  if (btype) {
    int k = iec_kind_from_btype(btype);
    if (k >= 0) mem->kind = k;
    if (strcmp(btype, "FLOAT64") == 0) mem->bit_len = 64;
    else if (strcmp(btype, "INT64") == 0 || strcmp(btype, "INT64U") == 0) mem->bit_len = 64;
    else if (strcmp(btype, "Quality") == 0) mem->bit_len = 13;
    else if (strcmp(btype, "Dbpos") == 0 || strcmp(btype, "Tcmd") == 0) mem->bit_len = 2;
  }
  return IEC_OK;
}

static uint16_t scl_peer_appid(XmlEl *root, const char *ied, const char *ld, const char *cb, int is_sv) {
  XmlEl *comm, *sub, *cap, *g;
  uint8_t mac[6];
  uint16_t appid = 0, vlan = 0, outer = 0;
  uint8_t prio = 0;
  if (!root || !ied || !cb) return 0;
  comm = child_named(root, "Communication");
  if (!comm) return 0;
  for (sub = comm->child; sub; sub = sub->next) {
    if (strcmp(sub->name, "SubNetwork") != 0) continue;
    for (cap = sub->child; cap; cap = cap->next) {
      if (strcmp(cap->name, "ConnectedAP") != 0) continue;
      if (!attr(cap, "iedName") || strcmp(attr(cap, "iedName"), ied) != 0) continue;
      for (g = cap->child; g; g = g->next) {
        if (is_sv) {
          if (strcmp(g->name, "SMV") != 0) continue;
        } else if (strcmp(g->name, "GSE") != 0)
          continue;
        if (!attr(g, "cbName") || strcmp(attr(g, "cbName"), cb) != 0) continue;
        if (ld && ld[0] && attr(g, "ldInst") && strcmp(attr(g, "ldInst"), ld) != 0) continue;
        if (apply_address(child_named(g, "Address"), mac, &appid, &vlan, &prio, &outer) == IEC_OK) return appid;
      }
    }
  }
  return 0;
}

/* 装完本 IED 后，按 ExtRef 把对端控制块、数据集和 APPID/confRev 记到旁表。 */
static int bind_sub_refs(IecModel *m, XmlEl *root) {
  int i;
  XmlEl *tpl;
  if (!m || !root) return IEC_ERR_ARG;
  tpl = child_named(root, "DataTypeTemplates");
  iec_sub_drop(m);
  for (i = 0; i < m->nref; i++) {
    IecExtRef *e = &m->ext[i];
    XmlEl *ied, *ln0, *cb, *ds, *fc;
    IecSubCb slot;
    IecSubMem tmp[256];
    int nmem = 0, is_sv;
    const char *cbn, *idn;
    uint32_t conf = 0;
    if (!e->ied[0] || strcmp(e->ied, "@") == 0) continue;
    if (m->ied[0] && strcmp(e->ied, m->ied) == 0) continue; /* 本 IED 回环仍走本地控制块，避免运行中改 APPID/ConfRev 后对不上 */
    is_sv = (e->svc[0] && strcmp(e->svc, "SMV") == 0) ? 1 : 0;
    if (e->svc[0] && strcmp(e->svc, "GOOSE") != 0 && strcmp(e->svc, "SMV") != 0) continue;
    ied = scl_find_ied(root, e->ied);
    if (!ied) continue; /* ICD 里没有对端 IED 时保持原顺序配对 */
    ln0 = scl_find_ln0(ied, e->ld);
    cbn = e->cb;
    cb = scl_find_cb(ln0, is_sv, cbn);
    if (!cb && !is_sv) {
      cb = scl_find_cb(ln0, 1, cbn);
      if (cb) is_sv = 1;
    }
    if (!cb) continue;
    if (is_sv) {
      idn = attr(cb, "smvID");
      if (attr(cb, "confRev")) scl_u32(attr(cb, "confRev"), &conf);
    } else {
      idn = attr(cb, "appID");
      if (attr(cb, "confRev")) scl_u32(attr(cb, "confRev"), &conf);
    }
    e->appid = scl_peer_appid(root, e->ied, e->ld, cbn, is_sv);
    e->conf_rev = conf;
    memset(&slot, 0, sizeof(slot));
    slot.is_sv = is_sv;
    scl_copy(slot.ied, sizeof(slot.ied), e->ied);
    scl_copy(slot.ld, sizeof(slot.ld), e->ld);
    scl_copy(slot.cb, sizeof(slot.cb), cbn ? cbn : "");
    if (idn) scl_copy(slot.id, sizeof(slot.id), idn);
    slot.appid = e->appid;
    slot.conf_rev = conf;
    ds = scl_find_ds(ln0, attr(cb, "datSet"));
    if (ds) {
      for (fc = ds->child; fc && nmem < 256; fc = fc->next) {
        if (strcmp(fc->name, "FCDA") != 0) continue;
        memset(&tmp[nmem], 0, sizeof(tmp[nmem]));
        if (attr(fc, "doName")) scl_copy(tmp[nmem].don, sizeof(tmp[nmem].don), attr(fc, "doName"));
        if (attr(fc, "daName")) scl_copy(tmp[nmem].dan, sizeof(tmp[nmem].dan), attr(fc, "daName"));
        if (attr(fc, "fc")) scl_copy(tmp[nmem].fc, sizeof(tmp[nmem].fc), attr(fc, "fc"));
        scl_da_kind(tpl, ied, fc, &tmp[nmem]);
        nmem++;
      }
    }
    slot.mem = tmp;
    slot.nmem = nmem;
    if (iec_sub_add(m, &slot) != IEC_OK) return IEC_ERR_NOMEM;
  }
  return IEC_OK;
}
