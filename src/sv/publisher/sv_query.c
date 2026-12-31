/* sv.c：控制块查询与发布。 */
/* sv.c：控制块查询、解码与应用。 */
/* 采样值控制块个数。 */
int iec_sv_count(const IecModel *model) {
  if (!model || !(model->svc & IEC_SVC_GETDIR)) return 0; /* SCL Services 没开 GetDirectory */
  return model->nsv;
}

/* 第 index 个 svID（SCL smvID）。 */
const char *iec_sv_id(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nsv) return NULL;
  if (sv_cb_off(model)) return NULL; /* GetCBValues 或 GSEDir */
  return model->svs[index].sv_id;
}

/* 第 index 个 SvCB 写成 LN$MS$name 或 LN$US$name。 */
int iec_sv_item(const IecModel *model, int index, char *item, size_t cap) {
  const IecSvCb *s;
  const char *ln;
  const char *nm;
  int w;
  if (item && cap > 0) item[0] = 0;
  if (!model || !item || cap < 2 || index < 0) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* SCL Services 没开 GetDirectory */
  if (index >= model->nsv) return IEC_ERR_NOT_FOUND;
  s = &model->svs[index];
  ln = s->ln && s->ln->name ? s->ln->name : "";
  nm = s->name ? s->name : "";
  w = snprintf(item, cap, "%s$%s$%s", ln, iec_fc_name(s->uni ? IEC_FC_US : IEC_FC_MS), nm);
  if (w < 0 || (size_t)w >= cap) {
    item[0] = 0;
    return IEC_ERR_ARG;
  }
  return IEC_OK;
}

/* 第 index 个 SvCB 的 DatSet（SCL datSet 名）。 */
const char *iec_sv_datset(const IecModel *model, int index) {
  IecDataSet *ds;
  if (!model || index < 0 || index >= model->nsv) return NULL;
  if (sv_cb_off(model)) return NULL; /* GetCBValues 或 GSEDir */
  ds = model->svs[index].ds;
  return ds && ds->name ? ds->name : NULL;
}

/* 第 index 个 SvCB 的 ConfRev。 */
uint32_t iec_sv_conf_rev(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nsv) return 0;
  if (sv_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  return model->svs[index].conf_rev;
}

/* 设置采样值发送回调。
   model 模型句柄；fn 回调，NULL 取消；user 传给回调的指针。 */
void iec_sv_set_hook(IecModel *model, IecFrameFn fn, void *user) {
  iec_model_lock(model);

  if (!model) { iec_model_unlock(model); return; }
  model->sv_fn = fn;
  model->sv_user = user;
  iec_model_unlock(model);
}

/* 按版本去掉 Ed1 没有的 SmpMod、Ed2 没有的 gmIdentity。 */
static uint8_t sv_opt_of(const IecSvCb *s) {
  uint8_t opt = s ? s->opt : (uint8_t)IEC_SVOPT_DEFAULT;
  IecModel *m = s && s->ln ? s->ln->owner : NULL;
  int ed = m ? iec_model_edition(m) : 0;
  if (!iec_edition_has(ed, IEC_FEAT_SV_SMPMOD)) opt = (uint8_t)(opt & (uint8_t)~IEC_SVOPT_SMPMOD);
  if (!iec_edition_has(ed, IEC_FEAT_SV_GMID)) opt = (uint8_t)(opt & (uint8_t)~IEC_SVOPT_GMID);
  return opt;
}

/* 编一个 ASDU：顺序按 9-2（可选字段有值才带）。
   b BER 缓冲；s 控制块；smp_cnt 本 ASDU 计数；sample/sample_len seqData。 */
static void put_asdu(IecBuf *b, IecSvCb *s, uint16_t smp_cnt, const uint8_t *sample, size_t sample_len, int fixed) {
  uint8_t opt = sv_opt_of(s);
  size_t asdu = iec_buf_open(b, IEC_ASN_SEQUENCE);
  iec_buf_vis(b, IEC_SV_SVID, s->sv_id);
  if ((opt & IEC_SVOPT_DATSET) && s->ds && s->ds->name) {
    char dsref[IEC_OBJREF_MAX];
    if (iec_ds_mms_ref(s->ds, dsref, sizeof(dsref)) != 0) dsref[0] = 0;
    iec_buf_vis(b, IEC_SV_DATSET, dsref);
  }
  sv_uint(b, IEC_SV_SMPCNT, smp_cnt, fixed, 2);
  sv_uint(b, IEC_SV_CONFREV, s->conf_rev, fixed, 4);
  iec_time_now(s->refr_tm);
  if (opt & IEC_SVOPT_REFRTM) iec_buf_utc(b, IEC_SV_REFRTM, s->refr_tm);
  /* 9-2：smpSynch 是 ASDU 必选字段，线上始终带上。 */
  sv_uint(b, IEC_SV_SMPSYNCH, s->smp_synch, fixed, 1);
  if (opt & IEC_SVOPT_SMPRATE) sv_uint(b, IEC_SV_SMPRATE, s->smp_rate, fixed, 2);
  iec_buf_tlv(b, IEC_SV_SEQDATA, sample, sample_len);
  if (opt & IEC_SVOPT_SMPMOD) sv_uint(b, IEC_SV_SMPMOD, s->smp_mod, fixed, 1);
  if ((opt & IEC_SVOPT_GMID) && s->has_gm) iec_buf_tlv(b, IEC_SV_GMID, s->gm_id, 8);
  iec_buf_close(b, asdu);
}

/* 组一帧 0x88BA 并发出，然后 smpCnt 按 noASDU 增加。
   model 模型句柄；index 下标，从 0 起。 */
/* 本线程复用的 SV 发送缓冲。钩子返回后即可覆盖，调用方不要跨回调保存指针。 */
static _Thread_local uint8_t *g_sv_tx;
static _Thread_local size_t g_sv_tx_cap;
/* 本线程复用的 SV APDU 缓冲。只清长度，容量留给下一帧。 */
static _Thread_local IecBuf g_sv_apdu;

/* 把本线程发送缓冲扩到至少 need 字节。失败返回空。 */
static uint8_t *sv_tx_fit(size_t need) {
  uint8_t *p;
  if (need <= g_sv_tx_cap && g_sv_tx) return g_sv_tx;
  p = (uint8_t *)realloc(g_sv_tx, need);
  if (!p) return NULL;
  g_sv_tx = p;
  g_sv_tx_cap = need;
  return p;
}

int iec_sv_publish(IecModel *model, int index) {
  iec_model_lock(model);

  IecSvCb *s;
  size_t pdu, seq;
  uint8_t *frame;
  size_t total, cap;
  int no, k;
  if (!model || index < 0 || index >= model->nsv) { iec_model_unlock(model); return IEC_ERR_ARG; }
  s = &model->svs[index];
  if (!s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  no = s->no_asdu ? s->no_asdu : 1;
  if (sv_hist_ensure(s, no) != 0) { iec_model_unlock(model); return IEC_ERR_NOMEM; }
  if (s->hist_n == 0) {
    if (iec_sv_capture(model, index) != IEC_OK) { iec_model_unlock(model); return IEC_ERR; }
  }
  g_sv_apdu.len = 0;
  g_sv_apdu.err = 0;
  pdu = iec_buf_open(&g_sv_apdu, IEC_SV_PDU);
  sv_uint(&g_sv_apdu, IEC_SV_NOASDU, (uint32_t)no, iec_sv_fixed(model, index), 2);
  seq = iec_buf_open(&g_sv_apdu, IEC_SV_SEQASDU);
  for (k = 0; k < no; k++) {
    int hi;
    int hcap = s->hist_cap > 0 ? s->hist_cap : 1;
    if (s->hist_n == 0) break;
    if (k < s->hist_n) hi = (s->hist_i + hcap - s->hist_n + k) % hcap;
    else hi = (s->hist_i + hcap - 1) % hcap;
    put_asdu(&g_sv_apdu, s, (uint16_t)(s->smp_cnt + k), s->hist[hi], s->hist_len[hi], iec_sv_fixed(model, index));
  }
  iec_buf_close(&g_sv_apdu, seq);
  iec_buf_close(&g_sv_apdu, pdu);
  total = 0;
  frame = NULL;
  cap = 0;
  if (g_sv_apdu.data) {
    cap = g_sv_apdu.len + 64;
    frame = sv_tx_fit(cap);
    if (frame)
      total = iec_eth_apdu_qinq(frame, cap, s->mac, s->src, s->vlan != 0 || s->vlan_outer != 0, s->prio, s->vlan,
                               s->vlan_outer, IEC_ETH_SV, s->appid, g_sv_apdu.data, g_sv_apdu.len,
                               iec_model_sim_active(model));
  }
  s->hist_n = 0;
  s->hist_i = 0;
  g_sv_apdu.len = 0;
  g_sv_apdu.err = 0;
  if (!total) {
    iec_model_unlock(model); return IEC_ERR;
  }
  if (iec_sec_l2_sign(model, 1, &frame, &total, &cap) != IEC_OK) {
    if (frame) { /* 签名失败时 realloc 可能已换缓冲，必须收回 */
      g_sv_tx = frame;
      g_sv_tx_cap = cap;
    }
    iec_model_unlock(model); return IEC_ERR;
  }
  if (frame != g_sv_tx) { /* 62351-6 签名可能 realloc，收回本线程缓冲 */
    g_sv_tx = frame;
    g_sv_tx_cap = cap;
  }
  if (model->sv_fn) model->sv_fn(model->sv_user, frame, total);
  s->smp_cnt = (uint16_t)(s->smp_cnt + no);
  iec_model_unlock(model); return IEC_OK;
}

