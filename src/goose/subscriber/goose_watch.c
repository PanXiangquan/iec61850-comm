/* goose.c：订阅监视与 LGOS 刷新。 */
/* 在节点下按名找子节点。 */
static IecNode *watch_child(IecNode *n, const char *name) {
  IecNode *c;
  if (!n || !name) return NULL;
  for (c = n->child; c; c = c->next)
    if (c->name && strcmp(c->name, name) == 0) return c;
  return NULL;
}

/* 把监视到的状态值写到 LGOS/LSVS。 */
static IecNode *watch_stval(IecNode *n) {
  IecNode *s = watch_child(n, "stVal");
  return s ? s : n;
}

/* 把监视到的可见字符串写到 LGOS/LSVS。 */
static const char *watch_vis(IecNode *n) {
  IecNode *s;
  if (!n) return "";
  s = watch_child(n, "stVal");
  if (s && s->kind == IEC_KIND_VIS && s->vis) return s->vis;
  s = watch_child(n, "setSrcRef");
  if (s && s->kind == IEC_KIND_VIS && s->vis) return s->vis;
  if (n->kind == IEC_KIND_VIS && n->vis) return n->vis;
  return "";
}

/* 写监视对象的布尔叶子。 */
static void watch_set_bool(IecNode *n, int v) {
  IecNode *s = watch_stval(n);
  if (s && s->kind == IEC_KIND_BOOL) s->b = v ? 1 : 0;
}

/* 写监视对象的无符号叶子。 */
static void watch_set_uint(IecNode *n, uint32_t v) {
  IecNode *s = watch_stval(n);
  if (!s) return;
  if (s->kind == IEC_KIND_UINT) s->u32 = v;
  else if (s->kind == IEC_KIND_INT || s->kind == IEC_KIND_ENUM) s->i32 = (int32_t)v;
}

/* 引用整串相等，或在 $ / . 后以该名字结尾。避免 gcb 误中 gcb2。 */
static int watch_ref_tok(const char *vis, const char *tok) {
  size_t nv, nt;
  if (!vis || !tok || !tok[0]) return 0;
  if (strcmp(vis, tok) == 0) return 1;
  nv = strlen(vis);
  nt = strlen(tok);
  if (nv > nt && (vis[nv - nt - 1] == '$' || vis[nv - nt - 1] == '.' || vis[nv - nt - 1] == '/') &&
      strcmp(vis + nv - nt, tok) == 0)
    return 1;
  return 0;
}

/* 监视引用是否指向本模型对象。 */
static int watch_ref_ok(const char *vis, const char *name, const char *id, const char *full) {
  if (!vis || !vis[0]) return 0;
  if (full && full[0] && watch_ref_tok(vis, full)) return 1;
  if (name && watch_ref_tok(vis, name)) return 1;
  if (id && id[0] && watch_ref_tok(vis, id)) return 1;
  return 0;
}

/* 填写一个 LN 上的订阅监视叶子（GoCBRef/SvCBRef 旁的 St、SimSt）。 */
static void watch_ln(IecNode *ln, IecModel *m) {
  IecNode *gref, *sref, *c;
  int i;
  if (!ln) return;
  gref = watch_child(ln, "GoCBRef");
  sref = watch_child(ln, "SvCBRef");
  if (gref) {
    const char *vis = watch_vis(gref);
    for (i = 0; i < m->ngse; i++) {
      IecGse *g = &m->gses[i];
      char full[IEC_OBJREF_MAX];
      full[0] = 0;
      if (g->ld && g->ld->domain && g->ln && g->ln->name && g->name) {
        int gn = snprintf(full, sizeof(full), "%s/%s$GO$%s", g->ld->domain, g->ln->name, g->name);
        if (gn < 0 || (size_t)gn >= sizeof(full)) continue;
      }
      if (!watch_ref_ok(vis, g->name, g->go_id, full)) continue;
      watch_set_bool(watch_child(ln, "St"), g->rx_live);
      watch_set_bool(watch_child(ln, "SimSt"), g->rx_live && g->rx_sim);
      watch_set_uint(watch_child(ln, "LastStNum"), g->rx_st);
      watch_set_uint(watch_child(ln, "ConfRevNum"), g->rx_seen ? g->rx_conf_rev : 0);
      break;
    }
    if (i >= m->ngse) {
      int live = 0, sim = 0;
      uint32_t st = 0, conf = 0;
      if (iec_sub_watch(m, vis, 0, &live, &sim, &st, &conf)) {
        watch_set_bool(watch_child(ln, "St"), live);
        watch_set_bool(watch_child(ln, "SimSt"), sim);
        watch_set_uint(watch_child(ln, "LastStNum"), st);
        watch_set_uint(watch_child(ln, "ConfRevNum"), conf);
      }
    }
  }
  if (sref) {
    const char *vis = watch_vis(sref);
    for (i = 0; i < m->nsv; i++) {
      IecSvCb *s = &m->svs[i];
      char full[IEC_OBJREF_MAX];
      full[0] = 0;
      if (s->ld && s->ld->domain && s->ln && s->ln->name && s->name) {
        int sn = snprintf(full, sizeof(full), "%s/%s$%s$%s", s->ld->domain, s->ln->name, s->uni ? "US" : "MS", s->name);
        if (sn < 0 || (size_t)sn >= sizeof(full)) continue;
      }
      if (!watch_ref_ok(vis, s->name, s->sv_id, full)) continue;
      watch_set_bool(watch_child(ln, "St"), s->rx_live);
      watch_set_bool(watch_child(ln, "SimSt"), s->rx_live && s->rx_sim);
      watch_set_uint(watch_child(ln, "ConfRevNum"), s->rx_seen ? s->rx_conf_rev : 0);
      break;
    }
    if (i >= m->nsv) {
      int live = 0, sim = 0;
      uint32_t st = 0, conf = 0;
      if (iec_sub_watch(m, vis, 1, &live, &sim, &st, &conf)) {
        watch_set_bool(watch_child(ln, "St"), live);
        watch_set_bool(watch_child(ln, "SimSt"), sim);
        watch_set_uint(watch_child(ln, "ConfRevNum"), conf);
      }
    }
  }
  for (c = ln->child; c; c = c->next) watch_ln(c, m);
}

/* Ed2 订阅监视：SCL 里已有 GoCBRef/SvCBRef 则同步 St/SimSt。不写死 LGOS/LSVS 类名。 */
void iec_watch_refresh(IecModel *model) {
  iec_model_lock(model);

  int i;
  if (!model || !iec_edition_has(model->scl_edition, IEC_FEAT_SUBMON)) {
    iec_model_unlock(model);
    return;
  }

  for (i = 0; i < model->nld; i++) {
    IecNode *n;
    for (n = model->lds[i].lns; n; n = n->next) watch_ln(n, model);
  }
  iec_model_unlock(model);
}

