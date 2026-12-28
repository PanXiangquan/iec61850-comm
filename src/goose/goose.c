/* GOOSE 编码、重传和解码。以太网类型 0x88B8。
   变化后状态号加一，重传间隔从 T1 加倍到 T0。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int gse_use_fixed(const IecModel *model, const IecGse *g);
static int goid_taken(const IecModel *model, const IecGse *self, const char *id);
static void send_one(IecModel *model, IecGse *g);

/* 读 GoCB 属性要 GetCBValues 或 GSEDir。没写 Services 时开放。 */
static int gse_cb_off(const IecModel *model) {
  return !model || (!(model->svc & IEC_SVC_GETCB) && !(model->svc & IEC_SVC_GSEDIR));
}

/* 别的 GOOSE 控制块是否已经用了这个 GoID。 */
static int goid_taken(const IecModel *model, const IecGse *self, const char *id) {
  int i;
  if (!model || !id) return 0;
  for (i = 0; i < model->ngse; i++) {
    if (&model->gses[i] == self) continue;
    if (strcmp(model->gses[i].go_id, id) == 0) return 1;
  }
  return 0;
}

/* 8-1 GOOSE PDU 标签：0x80～0x8A、allData 0xAB；security [12] 跳过。 */
static int goose_tag_ok(uint8_t tag) {
  return (tag >= IEC_GOOSE_GOCBREF && tag <= IEC_GOOSE_NUMDAT) || tag == IEC_GOOSE_ALLDATA || tag == 0x8C ||
         tag == 0xAC;
}

/* allData 成员必须是 MMS Data。ENUMERATED 0x0A 也收下。 */
static int goose_data_tag(uint8_t tag) {
  return tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_BITSTR || tag == IEC_MMS_DATA_INT ||
         tag == IEC_MMS_DATA_UINT || tag == IEC_MMS_DATA_FLOAT || tag == IEC_MMS_DATA_OCTET ||
         tag == IEC_MMS_DATA_VIS || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_UTC ||
         tag == IEC_MMS_DATA_BTIME || tag == IEC_MMS_DATA_ARRAY || tag == IEC_MMS_DATA_STRUCT ||
         tag == IEC_ASN_ENUMERATED;
}

/* 解开以太网头后定位 GOOSE PDU 内容。
   frame/len 整帧；rd 写出 APDU 内部游标。 */
static int goose_pdu_rd(const uint8_t *frame, size_t len, IecRd *rd) {
  const uint8_t *apdu;
  size_t apdu_len;
  uint8_t tag;
  const uint8_t *val;
  size_t n;
  if (!frame || len < 6 || !(frame[0] & 0x01)) return IEC_ERR_PARSE; /* GOOSE 目的 MAC 必须是组播 */
  if (iec_eth_apdu_body(frame, len, IEC_ETH_GOOSE, &apdu, &apdu_len) != 0) return IEC_ERR_PARSE;
  rd->p = apdu;
  rd->n = apdu_len;
  rd->off = 0;
  if (iec_rd_tlv(rd, &tag, &val, &n) != 0 || tag != IEC_GOOSE_PDU) return IEC_ERR_PARSE;
  if (rd->off != rd->n) return IEC_ERR_PARSE; /* PDU 后面不能剩半截 */
  rd->p = val;
  rd->n = n;
  rd->off = 0;
  return IEC_OK;
}

/* allData 里完整 MMS Data 的个数。半截 TLV 失败。
   p/n allData 内容；count 写出个数。 */
static int goose_alldata_n(const uint8_t *p, size_t n, int *count) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  int c = 0;
  if (count) *count = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &val, &l) == 0) {
    if (!goose_data_tag(tag)) return -1; /* allData 成员必须是 MMS Data */
    c++;
  }
  if (rd.off != rd.n) return -1;
  if (count) *count = c;
  return 0;
}

/* 配置改了才加 ConfRev（8-1 GoCB 组态属性）。 */
static void gocb_cfg(IecGse *g, int changed) {
  if (g && changed) g->conf_rev++;
}

static int goose_set_ena(IecModel *model, IecGse *g, int ena) {
  if (ena && (!g || !g->ds)) return IEC_ERR_STATE; /* 没有 DatSet 不能 GoEna */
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

int iec_goose_enable(IecModel *model, int index, int enabled) {
  if (!model || index < 0 || index >= model->ngse) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GOOSE)) return IEC_ERR_STATE; /* SCL Services 没开 GOOSE */
  return goose_set_ena(model, &model->gses[index], enabled);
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
  IecGse *g;
  if (!model || index < 0 || index >= model->ngse || !mac) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GOOSE)) return IEC_ERR_STATE; /* SCL Services 没开 GOOSE */
  if (!iec_phyaddr_valid(mac, prio, vlan, appid) || !(mac[0] & 0x01)) return IEC_ERR_ARG; /* GOOSE 目的必须是组播 */
  if (appid > 0x3FFFu) return IEC_ERR_ARG; /* GOOSE APPID 只能 0000–3FFF */
  g = &model->gses[index];
  if (g->go_ena) return IEC_ERR_STATE;
  if (iec_appid_taken(model, appid, index, -1)) return IEC_ERR_ARG; /* APPID 不能和其他 GOOSE/SV 控制块重复 */
  if (iec_mac_taken(model, mac, index, -1)) return IEC_ERR_ARG; /* 目的 MAC 不能和其他 GOOSE/SV 控制块重复 */
  gocb_cfg(g, memcmp(g->mac, mac, 6) != 0 || g->prio != prio || g->vlan != vlan || g->appid != appid);
  memcpy(g->mac, mac, 6);
  g->prio = prio;
  g->vlan = vlan;
  g->appid = appid;
  return IEC_OK;
}

int iec_goose_set_qinq(IecModel *model, int index, uint16_t outer) {
  IecGse *g;
  if (!model || index < 0 || index >= model->ngse || outer > 4095) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GOOSE)) return IEC_ERR_STATE; /* SCL Services 没开 GOOSE */
  g = &model->gses[index];
  if (g->go_ena) return IEC_ERR_STATE; /* 正在发布不能改 QinQ */
  gocb_cfg(g, g->vlan_outer != outer); /* 外层 VLAN 变了配置版本加一 */
  g->vlan_outer = outer;
  return IEC_OK;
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
  IecGse *g;
  int was, now;
  if (!model || index < 0 || index >= model->ngse) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GOOSE)) return IEC_ERR_STATE; /* SCL Services 没开 GOOSE */
  g = &model->gses[index];
  if (g->go_ena) return IEC_ERR_STATE; /* 正在发布不能改定长开关 */
  was = gse_use_fixed(model, g);
  if (enable > 0) g->fixed_len = 1;
  else if (enable == 0) g->fixed_len = -1;
  else g->fixed_len = 0;
  now = gse_use_fixed(model, g);
  gocb_cfg(g, was != now);
  return IEC_OK;
}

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

/* 编码 GOOSE APDU 并套上以太网头。帧按 APDU 长度堆分配，调用方释放。
   model 模型句柄；g GOOSE 控制块；out_frame 写出整帧；out_len 实际长度，可空。 */
static int encode_goose(const IecModel *model, const IecGse *g, uint8_t **out_frame, size_t *out_len) {
  IecBuf apdu;
  size_t at, data_at;
  int i;
  memset(&apdu, 0, sizeof(apdu));
  at = iec_buf_open(&apdu, IEC_GOOSE_PDU);
  {
    char gocb[IEC_OBJREF_MAX];
    int nref;
    if (g->ld && g->ld->domain && g->ln && g->ln->name && g->name)
      nref = snprintf(gocb, sizeof(gocb), "%s/%s$GO$%s", g->ld->domain, g->ln->name, g->name);
    else
      nref = snprintf(gocb, sizeof(gocb), "%s", g->name ? g->name : "");
    if (nref < 0 || (size_t)nref >= sizeof(gocb)) {
      iec_buf_free(&apdu);
      return IEC_ERR_ARG;
    }
    iec_buf_vis(&apdu, IEC_GOOSE_GOCBREF, gocb); /* 8-1 控制块引用：逻辑设备/逻辑节点$GO$控制块名 */
  }
  goose_uint(model, g, &apdu, IEC_GOOSE_TAL, g->tal_ms);
  {
    char dsref[IEC_OBJREF_MAX];
    dsref[0] = 0;
    if (g->ds && iec_ds_mms_ref(g->ds, dsref, sizeof(dsref)) != 0) {
      iec_buf_free(&apdu);
      return IEC_ERR_ARG; /* GOOSE DatSet 写成 domain/LN$名 */
    }
    iec_buf_vis(&apdu, IEC_GOOSE_DATSET, dsref);
  }
  iec_buf_vis(&apdu, IEC_GOOSE_GOID, g->go_id);
  {
    uint8_t utc[8];
    iec_time_now(utc);
    iec_buf_utc(&apdu, IEC_GOOSE_T, utc);
  }
  goose_uint(model, g, &apdu, IEC_GOOSE_STNUM, g->st_num);
  goose_uint(model, g, &apdu, IEC_GOOSE_SQNUM, g->sq_num);
  iec_buf_bool(&apdu, IEC_GOOSE_SIMULATION, iec_model_sim_active(model));
  goose_uint(model, g, &apdu, IEC_GOOSE_CONFREV, g->conf_rev);
  iec_buf_bool(&apdu, IEC_GOOSE_NDSCOM, g->nds_com);
  goose_uint(model, g, &apdu, IEC_GOOSE_NUMDAT, (uint32_t)(g->ds ? g->ds->nmem : 0));
  data_at = iec_buf_open(&apdu, IEC_GOOSE_ALLDATA);
  if (g->ds) {
    for (i = 0; i < g->ds->nmem; i++) {
      IecNode *n = g->ds->mem[i];
      const char *fc = iec_ds_fc_at(g->ds, i);
      if (!n || iec_encode_data(&apdu, n, fc, n->kind == IEC_KIND_STRUCT || !n->fc[0]) != IEC_OK) {
        iec_buf_free(&apdu);
        return IEC_ERR;
      }
    }
  }
  iec_buf_close(&apdu, data_at);
  iec_buf_close(&apdu, at);
  {
    size_t n = 0, cap;
    uint8_t *frame = NULL;
    if (out_frame) *out_frame = NULL;
    if (apdu.data) {
      cap = apdu.len + 64;
      frame = (uint8_t *)malloc(cap);
      if (frame)
        n = iec_eth_apdu_qinq(frame, cap, g->mac, g->src, g->vlan != 0 || g->vlan_outer != 0, g->prio, g->vlan,
                              g->vlan_outer, IEC_ETH_GOOSE, g->appid, apdu.data, apdu.len, iec_model_sim_active(model));
    }
    iec_buf_free(&apdu);
    if (!n) {
      free(frame);
      return IEC_ERR_ARG;
    }
    if (out_frame) *out_frame = frame;
    else free(frame);
    if (out_len) *out_len = n;
  }
  return IEC_OK;
}

/* 状态号加一，序号清零，按 T1 开始重传。
   model 模型句柄；node 数据节点。 */
void iec_goose_on_change(IecModel *model, IecNode *node) {
  int i;
  if (!model) return;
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
}

/* 设置 GOOSE 发送回调。
   model 模型句柄；fn 回调，NULL 取消；user 传给回调的指针。 */
void iec_goose_set_hook(IecModel *model, IecFrameFn fn, void *user) {
  if (!model) return;
  model->goose_fn = fn;
  model->goose_user = user;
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
  free(frame);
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
  int i;
  if (!model) return;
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
  iec_watch_refresh(model);
}

/* 解开一帧 GOOSE。goid、st_num、sq_num、第一个布尔均可空。
   frame 以太网帧；len 字节长度；goid 写出 goID，可空；goid_cap goid 容量；st_num stNum，可空；sq_num sqNum，可空；bool_value 首个布尔，可空；has_bool 是否有布尔，可空。 */
int iec_goose_decode(const uint8_t *frame, size_t len, char *goid, size_t goid_cap, uint32_t *st_num,
                     uint32_t *sq_num, int *bool_value, int *has_bool) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t n;
  uint32_t st = 0, sq = 0, tal = 0, conf = 0, numdat = 0;
  char idbuf[IEC_VISID_MAX];
  int got_ref = 0, got_tal = 0, got_ds = 0, got_id = 0, got_t = 0, got_st = 0, got_sq = 0;
  int got_conf = 0, got_nds = 0, got_num = 0, got_data = 0, got_sim = 0, got_sec = 0;
  if (has_bool) *has_bool = 0;
  idbuf[0] = 0;
  if (goose_pdu_rd(frame, len, &rd) != IEC_OK) return IEC_ERR_PARSE;
  while (iec_rd_tlv(&rd, &tag, &val, &n) == 0) {
    if (tag == IEC_GOOSE_GOCBREF) {
      if (got_ref) return IEC_ERR_PARSE; /* 同一字段只能出现一次 */
      if (n == 0 || !iec_vis_charset_ok(val, n)) return IEC_ERR_PARSE; /* GoCBRef 只能 ISO 646 可打印 */
      got_ref = 1;
    } else if (tag == IEC_GOOSE_TAL) {
      if (got_tal) return IEC_ERR_PARSE;
      if (iec_rd_uint(val, n, &tal) != 0 || !tal) return IEC_ERR_PARSE; /* TAL 不能是 0 */
      got_tal = 1;
    } else if (tag == IEC_GOOSE_DATSET) {
      if (got_ds) return IEC_ERR_PARSE;
      if (!n || !iec_vis_charset_ok(val, n)) return IEC_ERR_PARSE; /* DatSet 不能空，且只能 ISO 646 可打印 */
      got_ds = 1;
    } else if (tag == IEC_GOOSE_GOID) {
      if (got_id) return IEC_ERR_PARSE;
      if (!n || !iec_vis_charset_ok(val, n) || iec_copy_vis_fit(val, n, idbuf, sizeof(idbuf)) != 0)
        return IEC_ERR_PARSE; /* GoID 不能空，且只能 ISO 646 可打印 */
      got_id = 1;
      if (goid && goid_cap) {
        if (iec_copy_vis_fit(val, n, goid, goid_cap) != 0) return IEC_ERR_ARG;
      }
    } else if (tag == IEC_GOOSE_T) {
      if (got_t) return IEC_ERR_PARSE;
      if (n != 8) return IEC_ERR_PARSE;
      got_t = 1;
    } else if (tag == IEC_GOOSE_STNUM) {
      if (got_st) return IEC_ERR_PARSE;
      if (iec_rd_uint(val, n, &st) != 0 || !st) return IEC_ERR_PARSE; /* stNum 从 1 起，不能是 0 */
      got_st = 1;
    } else if (tag == IEC_GOOSE_SQNUM) {
      if (got_sq) return IEC_ERR_PARSE;
      if (iec_rd_uint(val, n, &sq) != 0) return IEC_ERR_PARSE;
      got_sq = 1;
    } else if (tag == IEC_GOOSE_SIMULATION) {
      if (got_sim) return IEC_ERR_PARSE;
      if (n != 1) return IEC_ERR_PARSE;
      got_sim = 1;
    } else if (tag == IEC_GOOSE_CONFREV) {
      if (got_conf) return IEC_ERR_PARSE;
      if (iec_rd_uint(val, n, &conf) != 0 || !conf) return IEC_ERR_PARSE; /* confRev 不能是 0 */
      got_conf = 1;
    } else if (tag == IEC_GOOSE_NDSCOM) {
      if (got_nds) return IEC_ERR_PARSE;
      if (n != 1) return IEC_ERR_PARSE;
      got_nds = 1;
    } else if (tag == IEC_GOOSE_NUMDAT) {
      if (got_num) return IEC_ERR_PARSE;
      if (iec_rd_uint(val, n, &numdat) != 0 || !numdat) return IEC_ERR_PARSE; /* numDatSetEntries 不能是 0 */
      got_num = 1;
    } else if (tag == IEC_GOOSE_ALLDATA) {
      IecRd inner;
      uint8_t t2;
      const uint8_t *v2;
      size_t n2;
      int nd = 0;
      if (got_data) return IEC_ERR_PARSE;
      inner.p = val;
      inner.n = n;
      inner.off = 0;
      while (iec_rd_tlv(&inner, &t2, &v2, &n2) == 0) {
        if (!goose_data_tag(t2)) return IEC_ERR_PARSE; /* allData 成员必须是 MMS Data */
        nd++;
        if (bool_value && has_bool && !*has_bool && t2 == IEC_MMS_DATA_BOOL && n2 == 1) {
          *bool_value = v2[0] ? 1 : 0;
          *has_bool = 1;
        }
      }
      if (inner.off != inner.n) return IEC_ERR_PARSE;
      got_data = 1;
      if (got_num && nd != (int)numdat) return IEC_ERR_PARSE;
    } else if (tag == 0x8C || tag == 0xAC) {
      if (got_sec) return IEC_ERR_PARSE; /* security [12] 只能出现一次 */
      got_sec = 1;
    } else if (!goose_tag_ok(tag)) {
      return IEC_ERR_PARSE; /* 不认识的 GOOSE 标签失败 */
    }
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE; /* PDU 内容必须刚好走完 */
  if (!got_ref || !got_tal || !got_ds || !got_id || !got_t || !got_st || !got_sq || !got_conf || !got_nds ||
      !got_num || !got_data)
    return IEC_ERR_PARSE; /* 8-1 必选字段缺一不可 */
  if (st_num) *st_num = st;
  if (sq_num) *sq_num = sq;
  (void)tal;
  (void)conf;
  return IEC_OK;
}

/* 取出 GOOSE APDU 里 allData 的原始 MMS Data。
   frame 以太网帧；len 字节长度；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_goose_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t n;
  int found = 0;
  if (out_len) *out_len = 0;
  if (iec_goose_decode(frame, len, NULL, 0, NULL, NULL, NULL, NULL) != IEC_OK)
    return IEC_ERR_PARSE; /* 必选字段和 DatSet/goID 与 decode 同一套 */
  if (goose_pdu_rd(frame, len, &rd) != IEC_OK) return IEC_ERR_PARSE;
  while (iec_rd_tlv(&rd, &tag, &val, &n) == 0) {
    if (tag == IEC_GOOSE_ALLDATA) {
      if (dst && n > cap) return IEC_ERR_ARG;
      if (dst && n) memcpy(dst, val, n);
      if (out_len) *out_len = n;
      found = 1;
    }
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE; /* PDU 内容必须刚好走完 */
  return found ? IEC_OK : IEC_ERR_PARSE;
}

/* 本条 ExtRef 是否对上这一帧：srcCBName / APPID / confRev，没有过滤条件时跟已匹配的 GoCB。
   e ExtRef；goid goID；appid APPID；conf_rev ConfRev；gse 已匹配的本地控制块，可空。 */
static int ext_match(const IecExtRef *e, const char *goid, uint16_t appid, uint32_t conf_rev, const IecGse *gse) {
  if (!e) return 0;
  /* serviceType 标明 SMV 的虚端子不吃 GOOSE。空则按 GOOSE 处理（老 SCD 常见）。 */
  if (e->svc[0] && strcmp(e->svc, "GOOSE") != 0) return 0;
  if (e->cb[0]) {
    if (!goid || (!strstr(goid, e->cb) && strcmp(goid, e->cb) != 0)) {
      if (!gse || !gse->name || strcmp(gse->name, e->cb) != 0) return 0;
    }
  }
  if (e->appid && e->appid != appid) return 0;
  if (e->conf_rev && e->conf_rev != conf_rev) return 0;
  if (!e->cb[0] && !e->appid && !e->conf_rev && !gse) return 0;
  return 1;
}

/* 按 APPID / goID / confRev 对上控制块，丢掉检修/仿真帧，再按匹配的 ExtRef 写入。
   model 模型句柄；frame 以太网帧；len 字节长度。 */
int iec_goose_apply(IecModel *model, const uint8_t *frame, size_t len) {
  char goid[IEC_VISID_MAX];
  uint8_t *ad = NULL;
  size_t an = 0;
  IecRd rd, pdu;
  uint8_t tag;
  const uint8_t *val;
  size_t n;
  uint16_t appid = 0;
  uint32_t conf_rev = 0, tal = 0, st_num = 0, numdat = 0;
  int sim_apdu = 0, sim_hdr = 0, has_num = 0, ndata = 0;
  int got_ref = 0, got_tal = 0, got_ds = 0, got_id = 0, got_t = 0, got_st = 0, got_sq = 0;
  int got_conf = 0, got_nds = 0, got_sim = 0, got_data = 0, got_sec = 0;
  IecGse *gse = NULL;
  int i, ei = 0;
  if (!model || !frame) return IEC_ERR_ARG;
  if (model->cli_svc_seen && !(model->cli_svc & IEC_CLI_GOOSE))
    return IEC_ERR_STATE; /* ClientServices 没开 goose，不能订阅 */
  goid[0] = 0;
  if (iec_goose_decode(frame, len, goid, sizeof(goid), &st_num, NULL, NULL, NULL) != IEC_OK)
    return IEC_ERR_PARSE; /* apply 与 decode 同一套必选字段和一次性检查 */
  if (iec_eth_92hdr(frame, len, IEC_ETH_GOOSE, &appid, &sim_hdr) != 0) return IEC_ERR_PARSE;
  if (goose_pdu_rd(frame, len, &pdu) != IEC_OK) return IEC_ERR_PARSE;
  while (iec_rd_tlv(&pdu, &tag, &val, &n) == 0) {
    if (tag == IEC_GOOSE_GOCBREF) {
      if (got_ref) return IEC_ERR_PARSE;
      if (n == 0 || !iec_vis_charset_ok(val, n)) return IEC_ERR_PARSE; /* GoCBRef 只能 ISO 646 可打印 */
      got_ref = 1;
    } else if (tag == IEC_GOOSE_TAL) {
      if (got_tal) return IEC_ERR_PARSE;
      if (iec_rd_uint(val, n, &tal) != 0 || !tal) return IEC_ERR_PARSE; /* TAL 不能是 0 */
      got_tal = 1;
    } else if (tag == IEC_GOOSE_DATSET) {
      if (got_ds) return IEC_ERR_PARSE;
      if (!n || !iec_vis_charset_ok(val, n)) return IEC_ERR_PARSE; /* DatSet 不能空，且只能 ISO 646 可打印 */
      got_ds = 1;
    } else if (tag == IEC_GOOSE_GOID) {
      if (got_id) return IEC_ERR_PARSE;
      if (!n || !iec_vis_charset_ok(val, n) || iec_copy_vis_fit(val, n, goid, sizeof(goid)) != 0)
        return IEC_ERR_PARSE; /* GoID 不能空，且只能 ISO 646 可打印 */
      got_id = 1;
    } else if (tag == IEC_GOOSE_T) {
      if (got_t) return IEC_ERR_PARSE;
      if (n != 8) return IEC_ERR_PARSE;
      got_t = 1;
    } else if (tag == IEC_GOOSE_STNUM) {
      if (got_st) return IEC_ERR_PARSE;
      if (iec_rd_uint(val, n, &st_num) != 0 || !st_num) return IEC_ERR_PARSE; /* stNum 从 1 起，不能是 0 */
      got_st = 1;
    } else if (tag == IEC_GOOSE_SQNUM) {
      uint32_t sq = 0;
      if (got_sq) return IEC_ERR_PARSE;
      if (iec_rd_uint(val, n, &sq) != 0) return IEC_ERR_PARSE;
      got_sq = 1;
      (void)sq;
    } else if (tag == IEC_GOOSE_CONFREV) {
      if (got_conf) return IEC_ERR_PARSE;
      if (iec_rd_uint(val, n, &conf_rev) != 0 || !conf_rev) return IEC_ERR_PARSE; /* confRev 不能是 0 */
      got_conf = 1;
    } else if (tag == IEC_GOOSE_SIMULATION) {
      if (got_sim) return IEC_ERR_PARSE;
      if (n != 1) return IEC_ERR_PARSE;
      sim_apdu = val[0] ? 1 : 0;
      got_sim = 1;
    } else if (tag == IEC_GOOSE_NDSCOM) {
      if (got_nds) return IEC_ERR_PARSE;
      if (n != 1) return IEC_ERR_PARSE;
      got_nds = 1;
    } else if (tag == IEC_GOOSE_NUMDAT) {
      if (has_num) return IEC_ERR_PARSE;
      if (iec_rd_uint(val, n, &numdat) != 0 || !numdat) return IEC_ERR_PARSE; /* numDatSetEntries 不能是 0 */
      has_num = 1;
    } else if (tag == IEC_GOOSE_ALLDATA) {
      if (got_data) return IEC_ERR_PARSE;
      got_data = 1; /* apply 从整帧再取 allData */
    } else if (tag == 0x8C || tag == 0xAC) {
      if (got_sec) return IEC_ERR_PARSE; /* security [12] 只能出现一次 */
      got_sec = 1;
    } else if (!goose_tag_ok(tag)) {
      return IEC_ERR_PARSE; /* 不认识的 GOOSE 标签失败 */
    }
  }
  if (pdu.off != pdu.n) return IEC_ERR_PARSE;
  if (!got_ref || !got_tal || !got_ds || !got_id || !got_t || !got_st || !got_sq || !got_conf || !got_nds || !has_num ||
      !got_data)
    return IEC_ERR_PARSE; /* 8-1 必选字段缺一不可 */
  /* Ed2：仿真位置位且本装置未进仿真，整帧丢掉。Ed1 不接收仿真帧。 */
  if ((sim_apdu || sim_hdr) && !iec_model_sim_active(model)) return IEC_OK;
  for (i = 0; i < model->ngse; i++) {
    IecGse *g = &model->gses[i];
    if (goid[0] && g->go_id[0] && strcmp(g->go_id, goid) != 0) continue;
    if (g->appid && appid && g->appid != appid) continue;
    if (g->conf_rev && conf_rev && g->conf_rev != conf_rev) continue;
    gse = g;
    g->rx_ms = model->now_ms;
    g->rx_tal = tal;
    g->rx_live = 1;
    g->rx_sim = (sim_apdu || sim_hdr) ? 1 : 0;
    g->rx_st = st_num;
    break;
  }
  if (iec_goose_alldata(frame, len, NULL, 0, &an) != IEC_OK) return IEC_ERR_PARSE;
  ad = (uint8_t *)malloc(an ? an : 1);
  if (!ad) return IEC_ERR_NOMEM;
  if (iec_goose_alldata(frame, len, ad, an, &an) != IEC_OK) {
    free(ad);
    return IEC_ERR_PARSE;
  }
  rd.p = ad;
  rd.n = an;
  rd.off = 0;
  if (goose_alldata_n(ad, an, &ndata) != 0) {
    free(ad);
    return IEC_ERR_PARSE;
  }
  if (has_num && ndata != (int)numdat) {
    free(ad);
    return IEC_ERR_PARSE; /* numDatSetEntries 必须等于 allData 个数 */
  }
  if (gse && gse->ds && ndata != gse->ds->nmem) {
    free(ad);
    return IEC_ERR_PARSE; /* 对上本地数据集时成员个数必须一致 */
  }
  while (rd.off < rd.n) {
    size_t start = rd.off;
    IecExtRef *e = NULL;
    if (iec_rd_tlv(&rd, &tag, &val, &n) != 0) {
      free(ad);
      return IEC_ERR_PARSE; /* allData 半截 TLV 不能当成功 */
    }
    while (ei < model->nref) {
      if (ext_match(&model->ext[ei], goid, appid, conf_rev, gse)) {
        e = &model->ext[ei++];
        break;
      }
      ei++;
    }
    if (e && e->dst) {
      if (iec_data_apply(model, e->dst, rd.p + start, rd.off - start) != IEC_OK) {
        free(ad);
        return IEC_ERR;
      }
      e->last_ms = model->now_ms;
      e->tal_ms = tal;
      e->live = 1;
    }
  }
  free(ad);
  iec_watch_refresh(model);
  return IEC_OK;
}

int iec_goose_live(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return 0;
  return model->gses[index].rx_live ? 1 : 0;
}

/* 按逻辑节点和控制块名找 GOOSE。装置发布与主站读 GoCB 共用。
   model 模型句柄；ln 逻辑节点名；name 名字。 */
IecGse *iec_gse_find(IecModel *model, const char *ln, const char *name) {
  int i;
  if (!model || !ln || !name) return NULL;
  for (i = 0; i < model->ngse; i++) {
    IecGse *g = &model->gses[i];
    if (!g->name || !g->ln || !g->ln->name) continue;
    if (strcmp(g->ln->name, ln) == 0 && strcmp(g->name, name) == 0) return g;
  }
  return NULL;
}

/* 读写 GOOSE 控制块。GoEna 为 0 时不再发布。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；encoded；mms_err。 */
int iec_goose_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
                  IecBuf *encoded, int *mms_err) {
  char ln[IEC_LN_NAME_MAX], name[IEC_MMS_ITEM_MAX];
  const char *attr = NULL;
  IecGse *g;
  int v = 0;
  if (!model || !item || !iec_item_has_fc(item, IEC_FC_GO)) return 1;
  if (iec_mms_attr(item, iec_fc_name(IEC_FC_GO), ln, sizeof(ln), name, sizeof(name), &attr) != 0) return 1;
  if (strchr(attr, '$')) return 1; /* DstAddress$分量交给控制块结构读写 */
  g = iec_gse_find(model, ln, name);
  if (!g) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  if (strcmp(attr, "GoEna") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, IEC_MMS_DATA_BOOL, g->go_ena);
      return 0;
    }
    if (iec_mms_bool(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (!(model->svc & IEC_SVC_GOOSE)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (goose_set_ena(model, g, v) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED; /* 没有 DatSet 不能 GoEna */
      return -1;
    }
    return 0;
  }
  if (strcmp(attr, "GoID") == 0) {
    IecRd rd;
    uint8_t tag;
    const uint8_t *val;
    size_t l;
    if (!is_write) {
      if (encoded) iec_buf_vis(encoded, IEC_MMS_DATA_VIS, g->go_id);
      return 0;
    }
    if (iec_cbset_locked(model->set_gse_seen, model->set_go_id, g->go_ena)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != IEC_MMS_DATA_VIS || l == 0 || l > 129 ||
        rd.off != rd.n || !iec_vis_charset_ok(val, l)) { /* GoID 是 tMessageID，最长 129 */
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (l != strlen(g->go_id) || memcmp(g->go_id, val, l) != 0) {
      char next[130];
      memcpy(next, val, l);
      next[l] = 0;
      if (goid_taken(model, g, next)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT; /* 多个 GoCB 的 GoID 必须不同 */
        return -1;
      }
      memcpy(g->go_id, val, l);
      g->go_id[l] = 0;
      gocb_cfg(g, 1);
    }
    return 0;
  }
  if (strcmp(attr, "DatSet") == 0) {
    char name[IEC_OBJREF_MAX];
    if (!is_write) {
      if (encoded) {
        char ref[IEC_OBJREF_MAX];
        ref[0] = 0;
        if (g->ds && iec_ds_mms_ref(g->ds, ref, sizeof(ref)) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        iec_buf_vis(encoded, IEC_MMS_DATA_VIS, ref);
      }
      return 0;
    }
    if (iec_cbset_locked(model->set_gse_seen, model->set_go_ds, g->go_ena)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (iec_mms_take_vis(data, data_n, name, sizeof(name)) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (iec_cb_bind_datset(model, g->ld, g->ln, name, &g->ds, &g->conf_rev) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
      return -1;
    }
    g->nds_com = g->ds ? 0 : 1;
    return 0;
  }
  if (strcmp(attr, "ConfRev") == 0 || strcmp(attr, "NdsCom") == 0) {
    if (strcmp(attr, "NdsCom") == 0 && !iec_edition_has(model->scl_edition, IEC_FEAT_GOCB_NDSCOM)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (!encoded) return 0;
    if (strcmp(attr, "ConfRev") == 0) iec_buf_uint(encoded, IEC_MMS_DATA_UINT, g->conf_rev);
    else iec_buf_bool(encoded, IEC_MMS_DATA_BOOL, g->nds_com);
    return 0;
  }
  if (strcmp(attr, "GoCBRef") == 0) {
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_GOCB_REF)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (encoded) {
      char ref[IEC_OBJREF_MAX];
      if (iec_cb_obj_ref(g->ld, g->ln, iec_fc_name(IEC_FC_GO), g->name, ref, sizeof(ref)) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      iec_buf_vis(encoded, IEC_MMS_DATA_VIS, ref);
    }
    return 0;
  }
  if (strcmp(attr, "FixedOffs") == 0) {
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_GOOSE_FIXED)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, IEC_MMS_DATA_BOOL, gse_use_fixed(model, g));
      return 0;
    }
    if (g->go_ena) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (iec_mms_bool(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    {
      int was = gse_use_fixed(model, g);
      int now = v ? 1 : 0;
      g->fixed_len = now ? 1 : -1;
      gocb_cfg(g, was != now);
    }
    return 0;
  }
  if (strcmp(attr, "MinTime") == 0 || strcmp(attr, "MaxTime") == 0) {
    if (is_write) {
      uint32_t u = 0;
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      if (g->go_ena) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return -1;
      }
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0 ||
          rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (strcmp(attr, "MinTime") == 0) {
        if (!u || (g->t0_ms && u > g->t0_ms)) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1; /* MinTime 不能是 0，也不能大于 MaxTime */
        }
        gocb_cfg(g, g->t1_ms != u);
        g->t1_ms = u;
        g->interval = u;
      } else {
        uint64_t tal;
        if (!u || (g->t1_ms && u < g->t1_ms)) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1; /* MaxTime 不能是 0，也不能小于 MinTime */
        }
        gocb_cfg(g, g->t0_ms != u);
        g->t0_ms = u;
        tal = (uint64_t)u * 2ull;
        g->tal_ms = tal > 0xffffffffull ? 0xffffffffu : (uint32_t)tal;
      }
      return 0;
    }
    if (encoded) iec_buf_uint(encoded, IEC_MMS_DATA_UINT, strcmp(attr, "MinTime") == 0 ? g->t1_ms : g->t0_ms);
    return 0;
  }
  if (strcmp(attr, "DstAddress") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_phyaddr(encoded, g->mac, g->prio, g->vlan, g->appid);
      return 0;
    }
    if (g->go_ena) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    {
      uint8_t mac[6];
      uint8_t prio = 0;
      uint16_t vlan = 0, appid = 0;
      int gi = 0;
      if (iec_rd_phyaddr(data, data_n, mac, &prio, &vlan, &appid) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      for (gi = 0; gi < model->ngse; gi++)
        if (&model->gses[gi] == g) break;
      if (iec_goose_set_phyaddr(model, gi, mac, prio, vlan, appid) != IEC_OK) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
    }
    return 0;
  }
  if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
  return -1;
}

/* 在节点下按名找子节点。 */
static IecNode *watch_child(IecNode *n, const char *name) {
  IecNode *c;
  if (!n || !name) return NULL;
  for (c = n->child; c; c = c->next)
    if (c->name && strcmp(c->name, name) == 0) return c;
  return NULL;
}

static IecNode *watch_stval(IecNode *n) {
  IecNode *s = watch_child(n, "stVal");
  return s ? s : n;
}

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

static void watch_set_bool(IecNode *n, int v) {
  IecNode *s = watch_stval(n);
  if (s && s->kind == IEC_KIND_BOOL) s->b = v ? 1 : 0;
}

static void watch_set_uint(IecNode *n, uint32_t v) {
  IecNode *s = watch_stval(n);
  if (!s) return;
  if (s->kind == IEC_KIND_UINT) s->u32 = v;
  else if (s->kind == IEC_KIND_INT || s->kind == IEC_KIND_ENUM) s->i32 = (int32_t)v;
}

static int watch_ref_ok(const char *vis, const char *name, const char *id, const char *full) {
  if (!vis || !vis[0]) return 0;
  if (full && full[0] && strstr(vis, full)) return 1;
  if (name && strstr(vis, name)) return 1;
  if (id && id[0] && strstr(vis, id)) return 1;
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
      watch_set_uint(watch_child(ln, "ConfRevNum"), g->conf_rev);
      break;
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
      watch_set_uint(watch_child(ln, "ConfRevNum"), s->conf_rev);
      break;
    }
  }
  for (c = ln->child; c; c = c->next) watch_ln(c, m);
}

/* Ed2 订阅监视：SCL 里已有 GoCBRef/SvCBRef 则同步 St/SimSt。不写死 LGOS/LSVS 类名。 */
void iec_watch_refresh(IecModel *model) {
  int i;
  if (!model || !iec_edition_has(model->scl_edition, IEC_FEAT_SUBMON)) return;
  for (i = 0; i < model->nld; i++) {
    IecNode *n;
    for (n = model->lds[i].lns; n; n = n->next) watch_ln(n, model);
  }
}

/* 取 GoCB。空指针或越界返回 NULL。 */
static IecGse *gse_mut(IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return NULL;
  return &model->gses[index];
}

/* 装置侧写 MinTime。正在发布时不能改。 */
int iec_goose_set_min_ms(IecModel *model, int index, uint32_t ms) {
  IecGse *g = gse_mut(model, index);
  if (!g || !ms || (g->t0_ms && ms > g->t0_ms)) return IEC_ERR_ARG; /* MinTime 不能是 0，也不能大于 MaxTime */
  if (!(model->svc & IEC_SVC_GOOSE)) return IEC_ERR_STATE; /* SCL Services 没开 GOOSE */
  if (g->go_ena) return IEC_ERR_STATE;
  gocb_cfg(g, g->t1_ms != ms);
  g->t1_ms = ms;
  g->interval = ms;
  return IEC_OK;
}

/* 装置侧写 MaxTime。正在发布时不能改。 */
int iec_goose_set_max_ms(IecModel *model, int index, uint32_t ms) {
  IecGse *g = gse_mut(model, index);
  if (!g || !ms || (g->t1_ms && ms < g->t1_ms)) return IEC_ERR_ARG; /* MaxTime 不能是 0，也不能小于 MinTime */
  if (!(model->svc & IEC_SVC_GOOSE)) return IEC_ERR_STATE; /* SCL Services 没开 GOOSE */
  if (g->go_ena) return IEC_ERR_STATE;
  gocb_cfg(g, g->t0_ms != ms);
  g->t0_ms = ms;
  {
    uint64_t tal = (uint64_t)ms * 2ull;
    g->tal_ms = tal > 0xffffffffull ? 0xffffffffu : (uint32_t)tal;
  }
  return IEC_OK;
}

/* 装置侧写 GoID。空串失败。 */
int iec_goose_set_id(IecModel *model, int index, const char *goid) {
  IecGse *g = gse_mut(model, index);
  size_t n;
  if (!g || !goid || !goid[0]) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GOOSE)) return IEC_ERR_STATE; /* SCL Services 没开 GOOSE */
  if (g->go_ena) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_gse_seen, model->set_go_id, g->go_ena)) return IEC_ERR_STATE; /* GSESettings appID */
  n = strlen(goid);
  if (n > 129 || !iec_vis_charset_ok((const uint8_t *)goid, n)) return IEC_ERR_ARG; /* tMessageID */
  if (strcmp(g->go_id, goid) != 0) {
    if (goid_taken(model, g, goid)) return IEC_ERR_ARG; /* 多个 GoCB 的 GoID 必须不同 */
    memcpy(g->go_id, goid, n);
    g->go_id[n] = 0;
    gocb_cfg(g, 1);
  }
  return IEC_OK;
}

/* 第 index 个 GoCB 的 stNum。 */
uint32_t iec_goose_st_num(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return 0;
  if (gse_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  return model->gses[index].st_num;
}

/* 第 index 个 GoCB 的 sqNum。 */
uint32_t iec_goose_sq_num(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return 0;
  if (gse_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  /* 发出后内部序号已加一，对外报上一帧的 sqNum。还没发过则是 0。 */
  return model->gses[index].sq_num ? model->gses[index].sq_num - 1u : 0;
}

/* 装置侧改 DatSet。空串解绑；没有数据集时 NdsCom 为 1。 */
int iec_goose_set_datset(IecModel *model, int index, const char *datset) {
  IecGse *g = gse_mut(model, index);
  if (!g) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GOOSE)) return IEC_ERR_STATE; /* SCL Services 没开 GOOSE */
  if (g->go_ena) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_gse_seen, model->set_go_ds, g->go_ena)) return IEC_ERR_STATE; /* GSESettings datSet */
  if (iec_cb_bind_datset(model, g->ld, g->ln, datset, &g->ds, &g->conf_rev) != 0) return IEC_ERR_NOT_FOUND;
  g->nds_com = g->ds ? 0 : 1;
  return IEC_OK;
}
