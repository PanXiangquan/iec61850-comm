/* goose.c：发布、编码、重传与控制块查询。 */
/* 改 GoCB 使能并按需要发第一帧。 */
static int goose_set_ena(IecModel *model, IecGse *g, int ena) {
  if (ena && (!g || !g->ds)) return IEC_ERR_STATE; /* 没有 DatSet 不能 GoEna */
  if (ena && iec_l2_need_ok(model, 0) != IEC_OK) return IEC_ERR_STATE; /* SCL 要求签名/加密时须先设密钥 */
  g->go_ena = ena ? 1 : 0;
  if (!g->go_ena) g->armed = 0;
  else {
    g->armed = 1;
    if (!g->st_num) g->st_num = 1; /* stNum 从 1 起 */
    g->sq_num = 0;
    g->interval = g->t1_ms ? g->t1_ms : 10;
    send_one(model, g); /* 7-2：GoEna 后立刻发布，ConfRev 用当前组态 */
  }
  iec_trk_ln(model, g->ln, iec_fc_name(IEC_FC_GO), g->name, IEC_TRK_GOOSE);
  return IEC_OK;
}

/* 装置侧打开或关闭某一路 GOOSE 发布。 */
int iec_goose_enable(IecModel *model, int index, int enabled) {
  iec_model_lock(model);

  if (!model || index < 0 || index >= model->ngse) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_GOOSE)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开 GOOSE */
  iec_model_unlock(model); return goose_set_ena(model, &model->gses[index], enabled);
}

/* 读 GoCB 的 IEDName 订阅列表。 */
int iec_goose_ied_names(const IecModel *model, int index, char *buf, size_t cap) {
  if (!model || !buf || cap < 1 || index < 0 || index >= model->ngse) return IEC_ERR_ARG;
  if (iec_copy_str_fit(buf, cap, model->gses[index].ied_names ? model->gses[index].ied_names : "") != 0)
    return IEC_ERR_ARG;
  return IEC_OK;
}

/* GSEControl/IEDName 订阅方个数。 */
int iec_goose_sub_count(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return 0;
  return iec_lines_count(model->gses[index].ied_names);
}

/* 第 i 个订阅 IED 名。 */
int iec_goose_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap) {
  if (!model || index < 0 || index >= model->ngse) return IEC_ERR_ARG;
  return iec_lines_at(model->gses[index].ied_names, i, buf, cap);
}

/* 第 index 个 GoCB 是否正在发布。 */
int iec_goose_enabled(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return 0;
  if (gse_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  return model->gses[index].go_ena;
}

/* 把可见字符串复制进定长缓冲。超长失败，不截断。 */
static int copy_vis(char *dst, size_t cap, const char *src) {
  return iec_copy_str_fit(dst, cap, src);
}

/* 装置侧读 GoCB 当前各属性。NdsCom/GoCBRef 从 Ed2 起；FixedOffs 从 Ed2.1 起。 */
int iec_goose_info(const IecModel *model, int index, IecGoCbInfo *info) {
  const IecGse *g;
  int ed;
  if (!model || !info || index < 0 || index >= model->ngse) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETCB) && !(model->svc & IEC_SVC_GSEDIR))
    return IEC_ERR_STATE; /* GetCBValues 或 GSEDir */
  memset(info, 0, sizeof(*info));
  g = &model->gses[index];
  ed = iec_model_edition(model);
  if (copy_vis(info->go_id, sizeof(info->go_id), g->go_id) != 0) return IEC_ERR_ARG;
  if (g->ds && g->ds->name) {
    char ref[IEC_OBJREF_MAX];
    if (iec_ds_mms_ref(g->ds, ref, sizeof(ref)) != 0 || copy_vis(info->datset, sizeof(info->datset), ref) != 0)
      return IEC_ERR_ARG; /* DatSet 与 MMS 相同：domain/LN$名 */
  }
  info->enabled = g->go_ena;
  info->conf_rev = g->conf_rev;
  info->min_ms = g->t1_ms;
  info->max_ms = g->t0_ms;
  memcpy(info->mac, g->mac, 6);
  info->prio = g->prio;
  info->vlan = g->vlan;
  info->appid = g->appid;
  if (iec_edition_has(ed, IEC_FEAT_GOCB_NDSCOM)) info->nds_com = g->nds_com;
  if (iec_edition_has(ed, IEC_FEAT_GOCB_REF) &&
      iec_cb_obj_ref(g->ld, g->ln, iec_fc_name(IEC_FC_GO), g->name, info->go_cb_ref, sizeof(info->go_cb_ref)) != 0)
    return IEC_ERR_ARG;
  if (iec_edition_has(ed, IEC_FEAT_GOOSE_FIXED)) info->fixed_offs = gse_use_fixed(model, g);
  return IEC_OK;
}

/* 读目的地址 PHYCOMADDR。 */
int iec_goose_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid) {
  const IecGse *g;
  if (!model || index < 0 || index >= model->ngse || !mac) return IEC_ERR_ARG;
  if (gse_cb_off(model)) return IEC_ERR_STATE; /* GetCBValues 或 GSEDir */
  g = &model->gses[index];
  memcpy(mac, g->mac, 6);
  if (prio) *prio = g->prio;
  if (vlan) *vlan = g->vlan;
  if (appid) *appid = g->appid;
  return IEC_OK;
}

/* 写目的地址。正在发布时不能改。组态变了 ConfRev 加一。 */
int iec_goose_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid) {
  iec_model_lock(model);

  IecGse *g;
  if (!model || index < 0 || index >= model->ngse || !mac) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_GOOSE)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开 GOOSE */
  if (!iec_phyaddr_valid(mac, prio, vlan, appid) || !(mac[0] & 0x01)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* GOOSE 目的必须是组播 */
  if (appid > 0x3FFFu) { iec_model_unlock(model); return IEC_ERR_ARG; } /* GOOSE APPID 只能 0000–3FFF */
  g = &model->gses[index];
  if (g->go_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_appid_taken(model, appid, index, -1)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* APPID 不能和其他 GOOSE/SV 控制块重复 */
  if (iec_mac_taken(model, mac, index, -1)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* 目的 MAC 不能和其他 GOOSE/SV 控制块重复 */
  gocb_cfg(g, memcmp(g->mac, mac, 6) != 0 || g->prio != prio || g->vlan != vlan || g->appid != appid);
  memcpy(g->mac, mac, 6);
  g->prio = prio;
  g->vlan = vlan;
  g->appid = appid;
  iec_model_unlock(model); return IEC_OK;
}

/* 开关该 GOOSE 控制块的 QinQ 双层 VLAN。 */
int iec_goose_set_qinq(IecModel *model, int index, uint16_t outer) {
  iec_model_lock(model);

  IecGse *g;
  if (!model || index < 0 || index >= model->ngse || outer > 4095) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_GOOSE)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开 GOOSE */
  g = &model->gses[index];
  if (g->go_ena) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 正在发布不能改 QinQ */
  gocb_cfg(g, g->vlan_outer != outer); /* 外层 VLAN 变了配置版本加一 */
  g->vlan_outer = outer;
  iec_model_unlock(model); return IEC_OK;
}

/* 读 QinQ 外层 VLAN。没装模型或越界失败。 */
int iec_goose_qinq(const IecModel *model, int index, uint16_t *outer) {
  if (!model || !outer || index < 0 || index >= model->ngse) return IEC_ERR_ARG;
  if (gse_cb_off(model)) return IEC_ERR_STATE; /* GetCBValues 或 GSEDir */
  *outer = model->gses[index].vlan_outer;
  return IEC_OK;
}

/* 当前这条 GOOSE 是否按定长整数编码。 */
static int gse_use_fixed(const IecModel *model, const IecGse *g) {
  if (!model || !g) return 0;
  if (g->fixed_len > 0) return 1;
  if (g->fixed_len < 0) return 0;
  return iec_edition_has(iec_model_edition(model), IEC_FEAT_GOOSE_FIXED);
}

/* enable>0 定长；0 压缩；<0 跟随版本。 */
int iec_goose_set_fixed(IecModel *model, int index, int enable) {
  iec_model_lock(model);

  IecGse *g;
  int was, now;
  if (!model || index < 0 || index >= model->ngse) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_GOOSE)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开 GOOSE */
  g = &model->gses[index];
  if (g->go_ena) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 正在发布不能改定长开关 */
  was = gse_use_fixed(model, g);
  if (enable > 0) g->fixed_len = 1;
  else if (enable == 0) g->fixed_len = -1;
  else g->fixed_len = 0;
  now = gse_use_fixed(model, g);
  gocb_cfg(g, was != now);
  iec_model_unlock(model); return IEC_OK;
}

/* 当前是否按定长编码。 */
int iec_goose_fixed(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return 0;
  if (gse_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  return gse_use_fixed(model, &model->gses[index]);
}

/* TAL/stNum/sqNum/confRev/numDatSet：Ed2.1 定长 4 字节。 */
static void goose_uint(const IecModel *model, const IecGse *g, IecBuf *apdu, uint8_t tag, uint32_t v) {
  if (gse_use_fixed(model, g)) iec_buf_uint_fixed(apdu, tag, v, 4);
  else iec_buf_uint(apdu, tag, v);
}

/* 本线程复用的 GOOSE 发送缓冲。钩子返回后即可覆盖，调用方不要跨回调保存指针。 */
static _Thread_local uint8_t *g_goose_tx;
static _Thread_local size_t g_goose_tx_cap;

/* 把本线程发送缓冲扩到至少 need 字节。失败返回空。 */
static uint8_t *goose_tx_fit(size_t need) {
  uint8_t *p;
  if (need <= g_goose_tx_cap && g_goose_tx) return g_goose_tx;
  p = (uint8_t *)realloc(g_goose_tx, need);
  if (!p) return NULL;
  g_goose_tx = p;
  g_goose_tx_cap = need;
  return p;
}

/* 本线程复用的 GOOSE APDU 缓冲。只清长度，容量留给下一帧。 */
static _Thread_local IecBuf g_goose_apdu;

/* 丢掉本帧 APDU 内容，保留已扩好的容量。 */
static void goose_apdu_reset(void) {
  g_goose_apdu.len = 0;
  g_goose_apdu.err = 0;
}

/* 编码 GOOSE APDU 并套上以太网头。帧写入本线程复用缓冲，下次同线程编码会覆盖。
   model 模型句柄；g GOOSE 控制块；out_frame 写出整帧；out_len 实际长度，可空。 */
static int encode_goose(const IecModel *model, const IecGse *g, uint8_t **out_frame, size_t *out_len) {
  IecBuf *apdu = &g_goose_apdu;
  size_t at, data_at;
  int i;
  goose_apdu_reset();
  at = iec_buf_open(apdu, IEC_GOOSE_PDU);
  {
    char gocb[IEC_OBJREF_MAX];
    int nref;
    if (g->ld && g->ld->domain && g->ln && g->ln->name && g->name)
      nref = snprintf(gocb, sizeof(gocb), "%s/%s$GO$%s", g->ld->domain, g->ln->name, g->name);
    else
      nref = snprintf(gocb, sizeof(gocb), "%s", g->name ? g->name : "");
    if (nref < 0 || (size_t)nref >= sizeof(gocb)) {
      goose_apdu_reset();
      return IEC_ERR_ARG;
    }
    iec_buf_vis(apdu, IEC_GOOSE_GOCBREF, gocb); /* 8-1 控制块引用：逻辑设备/逻辑节点$GO$控制块名 */
  }
  goose_uint(model, g, apdu, IEC_GOOSE_TAL, g->tal_ms);
  {
    char dsref[IEC_OBJREF_MAX];
    dsref[0] = 0;
    if (g->ds && iec_ds_mms_ref(g->ds, dsref, sizeof(dsref)) != 0) {
      goose_apdu_reset();
      return IEC_ERR_ARG; /* GOOSE DatSet 写成 domain/LN$名 */
    }
    iec_buf_vis(apdu, IEC_GOOSE_DATSET, dsref);
  }
  iec_buf_vis(apdu, IEC_GOOSE_GOID, g->go_id);
  {
    uint8_t utc[8];
    iec_time_now(utc);
    iec_buf_utc(apdu, IEC_GOOSE_T, utc);
  }
  goose_uint(model, g, apdu, IEC_GOOSE_STNUM, g->st_num);
  goose_uint(model, g, apdu, IEC_GOOSE_SQNUM, g->sq_num);
  if (iec_model_edition_has(model, IEC_FEAT_SIM))
    iec_buf_bool(apdu, IEC_GOOSE_SIMULATION, iec_model_sim_active(model)); /* Ed1 线上没有 simulation */
  goose_uint(model, g, apdu, IEC_GOOSE_CONFREV, g->conf_rev);
  if (iec_model_edition_has(model, IEC_FEAT_GOCB_NDSCOM))
    iec_buf_bool(apdu, IEC_GOOSE_NDSCOM, g->nds_com); /* Ed1 线上没有 ndsCom */
  goose_uint(model, g, apdu, IEC_GOOSE_NUMDAT, (uint32_t)(g->ds ? g->ds->nmem : 0));
  data_at = iec_buf_open(apdu, IEC_GOOSE_ALLDATA);
  if (g->ds) {
    for (i = 0; i < g->ds->nmem; i++) {
      IecNode *n = g->ds->mem[i];
      const char *fc = iec_ds_fc_at(g->ds, i);
      if (!n || iec_encode_data(apdu, n, fc, n->kind == IEC_KIND_STRUCT || !n->fc[0]) != IEC_OK) {
        goose_apdu_reset();
        return IEC_ERR;
      }
    }
  }
  iec_buf_close(apdu, data_at);
  iec_buf_close(apdu, at);
  {
    size_t n = 0, cap;
    uint8_t *frame = NULL;
    if (out_frame) *out_frame = NULL;
    if (apdu->data) {
      cap = apdu->len + 64;
      frame = goose_tx_fit(cap);
      if (frame)
        n = iec_eth_apdu_qinq(frame, cap, g->mac, g->src, g->vlan != 0 || g->vlan_outer != 0, g->prio, g->vlan,
                              g->vlan_outer, IEC_ETH_GOOSE, g->appid, apdu->data, apdu->len, iec_model_sim_active(model));
    }
    goose_apdu_reset();
    if (!n) return IEC_ERR_ARG;
    if (iec_sec_l2_sign((IecModel *)model, 0, &frame, &n, &cap) != IEC_OK) {
      if (frame) { /* 签名失败时 realloc 可能已换缓冲，必须收回 */
        g_goose_tx = frame;
        g_goose_tx_cap = cap;
      }
      return IEC_ERR;
    }
    if (frame != g_goose_tx) { /* 62351-6 签名可能 realloc，收回本线程缓冲 */
      g_goose_tx = frame;
      g_goose_tx_cap = cap;
    }
    if (out_frame) *out_frame = frame;
    if (out_len) *out_len = n;
  }
  return IEC_OK;
}

/* 状态号加一，序号清零，按 T1 开始重传。
   model 模型句柄；node 数据节点。 */
void iec_goose_on_change(IecModel *model, IecNode *node) {
  iec_model_lock(model);

  int i;
  if (!model) {
    iec_model_unlock(model);
    return;
  }

  for (i = 0; i < model->ngse; i++) {
    IecGse *g = &model->gses[i];
    if (!g->go_ena || iec_ds_index(g->ds, node) < 0) continue;
    g->st_num++;
    if (g->st_num == 0) g->st_num = 1; /* 0 留给初始态，回绕后从 1 再起 */
    g->sq_num = 0; /* 状态变了序号从 0 重计 */
    g->interval = g->t1_ms ? g->t1_ms : 10;
    g->next_ms = model->now_ms;
    g->armed = 1;
    send_one(model, g); /* 7-2：状态变化立刻发一帧，不等下一次 tick */
  }
  iec_model_unlock(model);
}

/* 设置 GOOSE 发送回调。
   model 模型句柄；fn 回调，NULL 取消；user 传给回调的指针。 */
void iec_goose_set_hook(IecModel *model, IecFrameFn fn, void *user) {
  iec_model_lock(model);

  if (!model) { iec_model_unlock(model); return; }
  model->goose_fn = fn;
  model->goose_user = user;
  iec_model_unlock(model);
}

/* GOOSE 控制块个数。 */
int iec_goose_count(const IecModel *model) {
  if (!model || !(model->svc & IEC_SVC_GETDIR)) return 0; /* SCL Services 没开 GetDirectory */
  return model->ngse;
}

/* 第 index 个 GoID（SCL appID）。 */
const char *iec_goose_id(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return NULL;
  if (gse_cb_off(model)) return NULL; /* GetCBValues 或 GSEDir */
  return model->gses[index].go_id;
}

/* 第 index 个 GoCB 写成 LN$GO$name。 */
int iec_goose_item(const IecModel *model, int index, char *item, size_t cap) {
  const IecGse *g;
  const char *ln;
  const char *nm;
  int w;
  if (item && cap > 0) item[0] = 0;
  if (!model || !item || cap < 2 || index < 0) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* SCL Services 没开 GetDirectory */
  if (index >= model->ngse) return IEC_ERR_NOT_FOUND;
  g = &model->gses[index];
  ln = g->ln && g->ln->name ? g->ln->name : "";
  nm = g->name ? g->name : "";
  w = snprintf(item, cap, "%s$%s$%s", ln, iec_fc_name(IEC_FC_GO), nm);
  if (w < 0 || (size_t)w >= cap) {
    item[0] = 0;
    return IEC_ERR_ARG;
  }
  return IEC_OK;
}

/* 第 index 个 GoCB 的 DatSet（SCL datSet 名）。 */
const char *iec_goose_datset(const IecModel *model, int index) {
  IecDataSet *ds;
  if (!model || index < 0 || index >= model->ngse) return NULL;
  if (gse_cb_off(model)) return NULL; /* GetCBValues 或 GSEDir */
  ds = model->gses[index].ds;
  return ds && ds->name ? ds->name : NULL;
}

/* 第 index 个 GoCB 的 ConfRev。 */
uint32_t iec_goose_conf_rev(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return 0;
  if (gse_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  return model->gses[index].conf_rev;
}

/* 发一帧，序号加一，重传间隔加倍直到 T0。
   model 模型句柄；g GOOSE 控制块。 */
static void send_one(IecModel *model, IecGse *g) {
  uint8_t *frame = NULL;
  size_t n = 0;
  if (encode_goose(model, g, &frame, &n) != IEC_OK) return;
  if (model->goose_fn) model->goose_fn(model->goose_user, frame, n);
  g->sq_num++;
  /* 变位后从 T1 加倍，到 T0 就不再加。 */
  if (g->interval < g->t0_ms) {
    uint32_t next = g->interval * 2;
    g->interval = next > g->t0_ms ? g->t0_ms : next;
  }
  g->next_ms = model->now_ms + g->interval;
}

/* 到点的控制块重传一帧。
   model 模型句柄；now_ms 单调毫秒。 */
void iec_goose_tick(IecModel *model, uint32_t now_ms) {
  iec_model_lock(model);

  int i;
  if (!model) {
    iec_model_unlock(model);
    return;
  }

  model->now_ms = now_ms;
  for (i = 0; i < model->ngse; i++) {
    IecGse *g = &model->gses[i];
    /* 订阅侧：超过 timeAllowedtoLive 视为超时，不再当有效数据。 */
    if (g->rx_live && g->rx_tal && now_ms - g->rx_ms > g->rx_tal) g->rx_live = 0;
    if (!g->go_ena || !g->armed) continue;
    if (g->next_ms != 0 && now_ms < g->next_ms) continue;
    send_one(model, g);
  }
  for (i = 0; i < model->nref; i++) {
    IecExtRef *e = &model->ext[i];
    if (e->live && e->tal_ms && now_ms - e->last_ms > e->tal_ms) e->live = 0;
  }
  iec_sub_tick(model, now_ms);
  iec_watch_refresh(model);
  iec_model_unlock(model);
}

