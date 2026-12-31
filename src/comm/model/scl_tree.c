/* scl.c：SCL 树装载。 */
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
      if (!server) {
        XmlEl *sat = child_named(ap, "ServerAt");
        const char *sap = sat ? attr(sat, "apName") : NULL;
        XmlEl *ref;
        if (!sap || !sap[0]) continue;
        for (ref = ied->child; ref; ref = ref->next) {
          if (strcmp(ref->name, "AccessPoint") == 0 && attr(ref, "name") && strcmp(attr(ref, "name"), sap) == 0) {
            server = child_named(ref, "Server"); /* ServerAt 装入所指向 AP 的 Server */
            break;
          }
        }
      }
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
      if (child_named(ap, "GOOSESecurity")) iec_l2_need(m, 0, 1, 0); /* 出现证书段即要求 GOOSE 签名 */
      if (child_named(ap, "SMVSecurity")) iec_l2_need(m, 1, 1, 0);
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

