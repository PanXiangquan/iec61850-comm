/* model.c：订阅侧对端 GOOSE/SV 控制块旁表。不改 IecModel 布局。 */
#define IEC_SUB_SLOT_MAX 16
#define IEC_SUB_CB_MAX 64

typedef struct {
  IecModel *m;
  IecSubCb *cb;
  int n;
} IecSubSlot;

static IecSubSlot g_sub[IEC_SUB_SLOT_MAX];
static void *g_sub_lock;

/* 订阅旁表跨模型共用。 */
static void sub_lock(void) { iec_lock_slot(&g_sub_lock); }

static void sub_unlock(void) { iec_lock_leave(g_sub_lock); }

static IecSubSlot *sub_find_slot(IecModel *m) {
  int i;
  if (!m) return NULL;
  for (i = 0; i < IEC_SUB_SLOT_MAX; i++)
    if (g_sub[i].m == m) return &g_sub[i];
  return NULL;
}

static IecSubSlot *sub_put_slot(IecModel *m) {
  int i;
  IecSubSlot *s = sub_find_slot(m);
  if (s) return s;
  for (i = 0; i < IEC_SUB_SLOT_MAX; i++) {
    if (!g_sub[i].m) {
      g_sub[i].m = m;
      g_sub[i].cb = NULL;
      g_sub[i].n = 0;
      return &g_sub[i];
    }
  }
  return NULL;
}

void iec_sub_drop(IecModel *m) {
  IecSubSlot *s;
  int i;
  sub_lock();
  s = sub_find_slot(m);
  if (!s) {
    sub_unlock();
    return;
  }
  for (i = 0; i < s->n; i++) free(s->cb[i].mem);
  free(s->cb);
  s->m = NULL;
  s->cb = NULL;
  s->n = 0;
  sub_unlock();
}

int iec_sub_add(IecModel *m, const IecSubCb *src) {
  IecSubSlot *s;
  IecSubCb *arr, *d;
  int i, rc;
  if (!m || !src) return IEC_ERR_ARG;
  sub_lock();
  s = sub_put_slot(m);
  if (!s) {
    sub_unlock();
    return IEC_ERR_NOMEM;
  }
  for (i = 0; i < s->n; i++) {
    if (s->cb[i].is_sv == src->is_sv && strcmp(s->cb[i].ied, src->ied) == 0 && strcmp(s->cb[i].cb, src->cb) == 0) {
      sub_unlock();
      return IEC_OK; /* 同一对端控制块只登记一次 */
    }
  }
  if (s->n >= IEC_SUB_CB_MAX) {
    sub_unlock();
    return IEC_ERR_NOMEM;
  }
  arr = (IecSubCb *)realloc(s->cb, (size_t)(s->n + 1) * sizeof(IecSubCb));
  if (!arr) {
    sub_unlock();
    return IEC_ERR_NOMEM;
  }
  s->cb = arr;
  d = &s->cb[s->n];
  memset(d, 0, sizeof(*d));
  *d = *src;
  d->mem = NULL;
  d->nmem = 0;
  rc = IEC_OK;
  if (src->nmem > 0 && src->mem) {
    d->mem = (IecSubMem *)malloc((size_t)src->nmem * sizeof(IecSubMem));
    if (!d->mem) rc = IEC_ERR_NOMEM;
    else {
      memcpy(d->mem, src->mem, (size_t)src->nmem * sizeof(IecSubMem));
      d->nmem = src->nmem;
    }
  }
  if (rc == IEC_OK) s->n++;
  sub_unlock();
  return rc;
}

IecSubCb *iec_sub_find(IecModel *m, int is_sv, const char *id, uint16_t appid, uint32_t conf_rev) {
  IecSubSlot *s;
  IecSubCb *hit = NULL;
  int i;
  sub_lock();
  s = sub_find_slot(m);
  if (s) {
    for (i = 0; i < s->n; i++) {
      IecSubCb *c = &s->cb[i];
      if (c->is_sv != is_sv) continue;
      if (id && id[0] && c->id[0] && strcmp(c->id, id) != 0) continue;
      if (c->appid && appid && c->appid != appid) continue;
      if (c->conf_rev && conf_rev && c->conf_rev != conf_rev) continue;
      hit = c;
      break;
    }
  }
  sub_unlock();
  return hit;
}

/* 引用整串相等，或在 $ / . / 后以该名字结尾。避免 gcb 误中 gcb2。 */
static int sub_ref_tok(const char *vis, const char *tok) {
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

IecSubCb *iec_sub_find_cb(IecModel *m, int is_sv, const char *cb, const char *id) {
  IecSubSlot *s;
  IecSubCb *hit = NULL;
  int i;
  sub_lock();
  s = sub_find_slot(m);
  if (s) {
    for (i = 0; i < s->n; i++) {
      IecSubCb *c = &s->cb[i];
      if (c->is_sv != is_sv) continue;
      if (cb && cb[0] && c->cb[0] && strcmp(c->cb, cb) == 0) {
        hit = c;
        break;
      }
      if (id && id[0] && c->id[0] && (strcmp(c->id, id) == 0 || strstr(id, c->cb))) {
        hit = c;
        break;
      }
    }
  }
  sub_unlock();
  return hit;
}

int iec_sub_mem_hits(const IecExtRef *e, const IecSubMem *mem) {
  const char *tail, *mt;
  if (!e || !mem) return 0;
  if (!e->don[0] && !e->dan[0]) return 0;
  if (e->don[0] && strcmp(e->don, mem->don) != 0) return 0;
  if (!e->dan[0]) return 1;
  if (!mem->dan[0]) return 1;
  if (strcmp(e->dan, mem->dan) == 0) return 1;
  tail = strrchr(e->dan, '.');
  tail = tail ? tail + 1 : e->dan;
  mt = strrchr(mem->dan, '.');
  mt = mt ? mt + 1 : mem->dan;
  return strcmp(tail, mt) == 0;
}

size_t iec_sub_pack_len(const IecSubMem *mem, int le92) {
  int kind, bl;
  if (!mem) return 0;
  kind = mem->kind;
  bl = mem->bit_len;
  if (kind == IEC_KIND_BOOL) return 1;
  if (kind == IEC_KIND_FLOAT && bl == 64) return 8;
  if (kind == IEC_KIND_FLOAT) return 4;
  if ((kind == IEC_KIND_INT || kind == IEC_KIND_ENUM) && le92) return 8;
  if ((kind == IEC_KIND_INT || kind == IEC_KIND_ENUM || kind == IEC_KIND_UINT) && bl == 128) return 16;
  if ((kind == IEC_KIND_INT || kind == IEC_KIND_ENUM || kind == IEC_KIND_UINT) && bl == 64) return 8;
  if (kind == IEC_KIND_INT || kind == IEC_KIND_ENUM || kind == IEC_KIND_UINT) return 4;
  if (kind == IEC_KIND_BITSTR) {
    int nbytes = (bl + 7) / 8;
    if (nbytes < 1) nbytes = 1;
    return (size_t)nbytes;
  }
  if (kind == IEC_KIND_UTC) return 8;
  if (kind == IEC_KIND_BTIME) return 6;
  return 0; /* 可见字符串等变长成员由调用方按叶子再解 */
}

void iec_sub_tick(IecModel *m, uint32_t now_ms) {
  IecSubSlot *s;
  int i;
  sub_lock();
  s = sub_find_slot(m);
  if (!s) {
    sub_unlock();
    return;
  }
  for (i = 0; i < s->n; i++) {
    IecSubCb *c = &s->cb[i];
    uint32_t wait = c->is_sv ? 1000 : c->rx_tal;
    if (c->rx_live && wait && now_ms - c->rx_ms > wait) c->rx_live = 0;
  }
  sub_unlock();
}

int iec_sub_watch(IecModel *m, const char *vis, int is_sv, int *live, int *sim, uint32_t *st, uint32_t *conf) {
  IecSubSlot *s;
  int i, hit = 0;
  if (!vis || !vis[0]) return 0;
  sub_lock();
  s = sub_find_slot(m);
  if (s) {
    for (i = 0; i < s->n; i++) {
      IecSubCb *c = &s->cb[i];
      if (c->is_sv != is_sv) continue;
      if ((c->cb[0] && sub_ref_tok(vis, c->cb)) || (c->id[0] && sub_ref_tok(vis, c->id))) {
        if (live) *live = c->rx_live;
        if (sim) *sim = c->rx_live && c->rx_sim;
        if (st) *st = c->rx_st;
        if (conf) *conf = c->rx_seen ? c->rx_conf_rev : 0;
        hit = 1;
        break;
      }
    }
  }
  sub_unlock();
  return hit;
}
