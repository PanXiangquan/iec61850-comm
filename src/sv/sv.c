/* 采样值编码和解码。以太网类型 0x88BA。
   缺省：布尔 1 字节，浮点和整数 4 字节大端。9-2LE：整数通道 4+4。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t sv_opt_of(const IecSvCb *s);
static int sv_use_fixed(const IecModel *model, const IecSvCb *s);
static int svid_taken(const IecModel *model, const IecSvCb *self, const char *id);

/* 读 SvCB 属性要 GetCBValues 或 GSEDir。没写 Services 时开放。 */
static int sv_cb_off(const IecModel *model) {
  return !model || (!(model->svc & IEC_SVC_GETCB) && !(model->svc & IEC_SVC_GSEDIR));
}

/* 别的采样值控制块是否已经用了这个 svID。 */
static int svid_taken(const IecModel *model, const IecSvCb *self, const char *id) {
  int i;
  if (!model || !id) return 0;
  for (i = 0; i < model->nsv; i++) {
    if (&model->svs[i] == self) continue;
    if (strcmp(model->svs[i].sv_id, id) == 0) return 1;
  }
  return 0;
}

/* 大端写 32 位。
   p 当前缓冲；u。 */
static void put32(uint8_t *p, uint32_t u) {
  p[0] = (uint8_t)(u >> 24);
  p[1] = (uint8_t)(u >> 16);
  p[2] = (uint8_t)(u >> 8);
  p[3] = (uint8_t)u;
}

/* 大端读 32 位。
   p 当前缓冲。 */
static uint32_t get32(const uint8_t *p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* 9-2LE：每通道 4 字节大端 INT32 + 4 字节品质（bit0 在第一字节最高位）。
   amp 幅值；q 品质；nch 通道数；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_sv_92le_pack(const int32_t *amp, const uint32_t *q, int nch, uint8_t *dst, size_t cap, size_t *out_len) {
  int i;
  size_t o = 0;
  if (!amp || !dst || nch < 0) return IEC_ERR_ARG;
  for (i = 0; i < nch; i++) {
    uint32_t bits = q ? q[i] : 0;
    int b;
    if (o + 8 > cap) return IEC_ERR_ARG;
    put32(dst + o, (uint32_t)amp[i]); /* 幅值 INT32 大端 */
    o += 4;
    dst[o] = dst[o + 1] = dst[o + 2] = dst[o + 3] = 0;
    /* 品质 13 位，bit0 写在第一字节最高位，和 MMS 位串同一排法。 */
    for (b = 0; b < 13; b++) {
      if (bits & (1u << b)) dst[o + b / 8] |= (uint8_t)(0x80 >> (b % 8));
    }
    o += 4;
  }
  if (out_len) *out_len = o;
  return IEC_OK;
}

/* 取第 ch 通道的幅值和品质。ch 从 0 起。
   sample 采样块；n 长度或个数；ch 通道号；amp 幅值；q 品质。 */
int iec_sv_92le_get(const uint8_t *sample, size_t n, int ch, int32_t *amp, uint32_t *q) {
  size_t o;
  uint32_t bits = 0;
  int b;
  if (!sample || ch < 0) return IEC_ERR_ARG;
  o = (size_t)ch * 8u;
  if (o + 8 > n) return IEC_ERR_ARG;
  if (amp) *amp = (int32_t)get32(sample + o);
  for (b = 0; b < 13; b++) {
    if (sample[o + 4 + b / 8] & (uint8_t)(0x80 >> (b % 8))) bits |= (1u << b);
  }
  if (q) *q = bits;
  return IEC_OK;
}

/* enable 非 0 时该控制块按 9-2LE 打包。
   model 模型句柄；index 下标，从 0 起；enable 非 0 打开。 */
int iec_sv_set_92le(IecModel *model, int index, int enable) {
  if (!model || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  if (model->svs[index].sv_ena) return IEC_ERR_STATE; /* 正在发布不能改 9-2LE 打包 */
  if (model->svs[index].le92 != (enable ? 1 : 0)) {
    model->svs[index].le92 = enable ? 1 : 0;
    model->svs[index].conf_rev++; /* 打包方式变了配置版本加一 */
  }
  return IEC_OK;
}

static int pack_sample(const IecSvCb *s, uint8_t **out, size_t *n);

int iec_sv_enable(IecModel *model, int index, int enabled) {
  if (!model || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  if (enabled && !model->svs[index].ds) return IEC_ERR_STATE; /* 没有 DatSet 不能 SvEna */
  model->svs[index].sv_ena = enabled ? 1 : 0;
  iec_trk_ln(model, model->svs[index].ln, iec_fc_name(model->svs[index].uni ? IEC_FC_US : IEC_FC_MS),
             model->svs[index].name, IEC_TRK_SV);
  return IEC_OK;
}

/* 第 index 个 SvCB 是否正在发布。 */
int iec_sv_enabled(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nsv) return 0;
  if (sv_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  return model->svs[index].sv_ena;
}

/* 读 SvCB 的 IEDName 订阅列表。 */
int iec_sv_ied_names(const IecModel *model, int index, char *buf, size_t cap) {
  if (!model || !buf || cap < 1 || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  if (iec_copy_str_fit(buf, cap, model->svs[index].ied_names ? model->svs[index].ied_names : "") != 0)
    return IEC_ERR_ARG;
  return IEC_OK;
}

/* SampledValueControl/IEDName 订阅方个数。 */
int iec_sv_sub_count(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nsv) return 0;
  return iec_lines_count(model->svs[index].ied_names);
}

/* 第 i 个订阅 IED 名。 */
int iec_sv_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap) {
  if (!model || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  return iec_lines_at(model->svs[index].ied_names, i, buf, cap);
}

/* 第 index 个 SvCB 的 SmpRate。 */
int iec_sv_smp_rate(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nsv) return 0;
  if (sv_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  return (int)model->svs[index].smp_rate;
}

/* 第 index 个 SvCB 的 SmpMod。Ed1 无此属性。 */
int iec_sv_smp_mod(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nsv) return 0;
  if (sv_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  if (!iec_edition_has(iec_model_edition(model), IEC_FEAT_SV_SMPMOD)) return 0;
  return (int)model->svs[index].smp_mod;
}

/* 第 index 个 SvCB 的 noASDU。 */
int iec_sv_noasdu(const IecModel *model, int index) {
  int n;
  if (!model || index < 0 || index >= model->nsv) return 0;
  if (sv_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  n = model->svs[index].no_asdu;
  return n ? n : 1;
}

/* 把可见字符串复制进定长缓冲。超长失败，不截断。 */
static int copy_vis(char *dst, size_t cap, const char *src) {
  return iec_copy_str_fit(dst, cap, src);
}

/* 装置侧读 SvCB 当前各属性。SmpMod/SvCBRef 从 Ed2 起；FixedOffs 从 Ed2.1 起；Resv 仅 USVCB。 */
int iec_sv_info(const IecModel *model, int index, IecSvCbInfo *info) {
  const IecSvCb *s;
  int ed;
  if (!model || !info || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETCB) && !(model->svc & IEC_SVC_GSEDIR))
    return IEC_ERR_STATE; /* GetCBValues 或 GSEDir */
  memset(info, 0, sizeof(*info));
  s = &model->svs[index];
  ed = iec_model_edition(model);
  if (copy_vis(info->sv_id, sizeof(info->sv_id), s->sv_id) != 0) return IEC_ERR_ARG;
  if (s->ds && s->ds->name) {
    char ref[IEC_OBJREF_MAX];
    if (iec_ds_mms_ref(s->ds, ref, sizeof(ref)) != 0 || copy_vis(info->datset, sizeof(info->datset), ref) != 0)
      return IEC_ERR_ARG; /* DatSet 与 MMS 相同：domain/LN$名 */
  }
  info->enabled = s->sv_ena;
  info->conf_rev = s->conf_rev;
  info->smp_rate = s->smp_rate;
  if (iec_edition_has(ed, IEC_FEAT_SV_SMPMOD)) info->smp_mod = s->smp_mod;
  info->smp_synch = s->smp_synch;
  memcpy(info->mac, s->mac, 6);
  info->prio = s->prio;
  info->vlan = s->vlan;
  info->appid = s->appid;
  info->noasdu = s->no_asdu ? s->no_asdu : 1;
  info->optflds = sv_opt_of(s);
  if (s->uni) info->resv = s->resv;
  if (iec_edition_has(ed, IEC_FEAT_SV_FIXED)) info->fixed_offs = sv_use_fixed(model, s);
  if (iec_edition_has(ed, IEC_FEAT_SVCB_REF) &&
      iec_cb_obj_ref(s->ld, s->ln, iec_fc_name(s->uni ? IEC_FC_US : IEC_FC_MS), s->name, info->sv_cb_ref,
                     sizeof(info->sv_cb_ref)) != 0)
    return IEC_ERR_ARG;
  return IEC_OK;
}

/* 读目的地址 PHYCOMADDR。 */
int iec_sv_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid) {
  const IecSvCb *s;
  if (!model || index < 0 || index >= model->nsv || !mac) return IEC_ERR_ARG;
  if (sv_cb_off(model)) return IEC_ERR_STATE; /* GetCBValues 或 GSEDir */
  s = &model->svs[index];
  memcpy(mac, s->mac, 6);
  if (prio) *prio = s->prio;
  if (vlan) *vlan = s->vlan;
  if (appid) *appid = s->appid;
  return IEC_OK;
}

/* 写目的地址。正在发布时不能改。组态变了 ConfRev 加一。 */
int iec_sv_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid) {
  IecSvCb *s;
  if (!model || index < 0 || index >= model->nsv || !mac) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  if (!iec_phyaddr_valid(mac, prio, vlan, appid)) return IEC_ERR_ARG;
  if (appid < 0x4000u || appid > 0x7FFFu) return IEC_ERR_ARG; /* 采样值 APPID 只能 4000–7FFF */
  s = &model->svs[index];
  if (s->uni) {
    if (mac[0] & 0x01) return IEC_ERR_ARG; /* USVCB 目的必须是单播 */
  } else if (!(mac[0] & 0x01))
    return IEC_ERR_ARG; /* MSVCB 目的必须是组播 */
  if (s->sv_ena) return IEC_ERR_STATE;
  if (iec_appid_taken(model, appid, -1, index)) return IEC_ERR_ARG; /* APPID 不能和其他 GOOSE/SV 控制块重复 */
  if (iec_mac_taken(model, mac, -1, index)) return IEC_ERR_ARG; /* 目的 MAC 不能和其他 GOOSE/SV 控制块重复 */
  if (memcmp(s->mac, mac, 6) != 0 || s->prio != prio || s->vlan != vlan || s->appid != appid) {
    memcpy(s->mac, mac, 6);
    s->prio = prio;
    s->vlan = vlan;
    s->appid = appid;
    s->conf_rev++;
  }
  return IEC_OK;
}

/* 一帧 savPdu 的 ASDU 个数，夹在 1～255。正在发布时不能改。 */
int iec_sv_set_noasdu(IecModel *model, int index, int n) {
  IecSvCb *s;
  if (!model || index < 0 || index >= model->nsv || n < 1 || n > 255) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  s = &model->svs[index];
  if (s->sv_ena) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_sv_seen, model->set_sv_asdu, s->sv_ena)) return IEC_ERR_STATE; /* SMVSettings nofASDU */
  if (s->no_asdu != (uint8_t)n) {
    s->no_asdu = (uint8_t)n;
    s->conf_rev++;
  }
  return IEC_OK;
}

/* OptFlds：0 表示恢复缺省（带 datSet/refrTm/smpSynch/smpRate/smpMod）。正在发布时不能改。 */
int iec_sv_set_opt(IecModel *model, int index, uint32_t opt) {
  IecSvCb *s;
  uint8_t next;
  if (!model || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  if (opt & ~0xDEu) return IEC_ERR_ARG; /* 保留位不能置 */
  s = &model->svs[index];
  if (s->sv_ena) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_sv_seen, model->set_sv_opt, s->sv_ena)) return IEC_ERR_STATE; /* SMVSettings optFields */
  next = opt ? (uint8_t)opt : (uint8_t)IEC_SVOPT_DEFAULT;
  if (!iec_edition_has(iec_model_edition(model), IEC_FEAT_SV_SMPMOD)) next = (uint8_t)(next & (uint8_t)~IEC_SVOPT_SMPMOD);
  if (!iec_edition_has(iec_model_edition(model), IEC_FEAT_SV_GMID)) next = (uint8_t)(next & (uint8_t)~IEC_SVOPT_GMID);
  if (s->opt != next) {
    s->opt = next;
    s->conf_rev++;
  }
  return IEC_OK;
}

/* Ed2.1 起写入 gmIdentity。空指针去掉该字段，不再随 ASDU 发出。 */
int iec_sv_set_gmid(IecModel *model, int index, const uint8_t gm_id[8]) {
  IecSvCb *s;
  if (!model || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  if (!iec_edition_has(iec_model_edition(model), IEC_FEAT_SV_GMID)) return IEC_ERR_STATE;
  s = &model->svs[index];
  if (s->sv_ena) return IEC_ERR_STATE; /* 正在发布不能改 gmIdentity */
  if (!gm_id) {
    if (s->has_gm) s->conf_rev++;
    s->has_gm = 0;
    memset(s->gm_id, 0, 8);
    return IEC_OK;
  }
  if (!s->has_gm || memcmp(s->gm_id, gm_id, 8) != 0) s->conf_rev++;
  memcpy(s->gm_id, gm_id, 8);
  s->has_gm = 1;
  s->opt = (uint8_t)(s->opt | IEC_SVOPT_GMID);
  return IEC_OK;
}

int iec_sv_gmid(const IecModel *model, int index, uint8_t gm_id[8]) {
  if (!model || index < 0 || index >= model->nsv || !gm_id) return IEC_ERR_ARG;
  if (sv_cb_off(model)) return IEC_ERR_STATE; /* GetCBValues 或 GSEDir */
  if (!model->svs[index].has_gm) return IEC_ERR_STATE;
  memcpy(gm_id, model->svs[index].gm_id, 8);
  return IEC_OK;
}

int iec_sv_set_qinq(IecModel *model, int index, uint16_t outer) {
  IecSvCb *s;
  if (!model || index < 0 || index >= model->nsv || outer > 4095) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  s = &model->svs[index];
  if (s->sv_ena) return IEC_ERR_STATE; /* 正在发布不能改 QinQ */
  if (s->vlan_outer != outer) {
    s->vlan_outer = outer;
    s->conf_rev++; /* 外层 VLAN 变了配置版本加一 */
  }
  return IEC_OK;
}

/* 读 QinQ 外层 VLAN。没装模型或越界失败。 */
int iec_sv_qinq(const IecModel *model, int index, uint16_t *outer) {
  if (!model || !outer || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  if (sv_cb_off(model)) return IEC_ERR_STATE; /* GetCBValues 或 GSEDir */
  *outer = model->svs[index].vlan_outer;
  return IEC_OK;
}

/* 当前这一路采样是否用定长 INTEGER。跟随版本时 Ed2.1 起为定长。 */
static int sv_use_fixed(const IecModel *model, const IecSvCb *s) {
  if (!model || !s) return 0;
  if (s->fixed_len > 0) return 1;
  if (s->fixed_len < 0) return 0;
  return iec_edition_has(iec_model_edition(model), IEC_FEAT_SV_FIXED);
}

/* enable>0 定长；0 压缩；<0 跟随版本（Ed2.1 起定长）。 */
int iec_sv_set_fixed(IecModel *model, int index, int enable) {
  IecSvCb *s;
  int was, now;
  if (!model || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  s = &model->svs[index];
  if (s->sv_ena) return IEC_ERR_STATE; /* 正在发布不能改定长开关 */
  was = sv_use_fixed(model, s);
  if (enable > 0) s->fixed_len = 1;
  else if (enable == 0) s->fixed_len = -1;
  else s->fixed_len = 0;
  now = sv_use_fixed(model, s);
  if (was != now) s->conf_rev++;
  return IEC_OK;
}

int iec_sv_fixed(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nsv) return 0;
  if (sv_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  return sv_use_fixed(model, &model->svs[index]);
}

/* 定长时按 9-2 宽度写 INTEGER。 */
static void sv_uint(IecBuf *b, uint8_t tag, uint32_t v, int fixed, int width) {
  if (fixed) iec_buf_uint_fixed(b, tag, v, width);
  else iec_buf_uint(b, tag, v);
}

/* 采样历史槽扩到至少 n 条。
   s 控制块；n 槽数。 */
static int sv_hist_ensure(IecSvCb *s, int n) {
  uint8_t **h;
  size_t *hl;
  int i;
  if (!s) return -1;
  if (n < 1) n = 1;
  if (s->hist && s->hist_len && s->hist_cap >= n) return 0;
  h = (uint8_t **)realloc(s->hist, (size_t)n * sizeof(*h));
  if (!h) return -1;
  s->hist = h;
  hl = (size_t *)realloc(s->hist_len, (size_t)n * sizeof(*hl));
  if (!hl) return -1;
  s->hist_len = hl;
  for (i = s->hist_cap; i < n; i++) {
    s->hist[i] = NULL;
    s->hist_len[i] = 0;
  }
  s->hist_cap = n;
  return 0;
}

int iec_sv_capture(IecModel *model, int index) {
  IecSvCb *s;
  uint8_t *sample = NULL;
  size_t sl = 0;
  int cap;
  if (!model || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  s = &model->svs[index];
  cap = s->no_asdu ? s->no_asdu : 1;
  if (sv_hist_ensure(s, cap) != 0) return IEC_ERR_NOMEM;
  if (pack_sample(s, &sample, &sl) != 0) return IEC_ERR;
  free(s->hist[s->hist_i]);
  s->hist[s->hist_i] = sample;
  s->hist_len[s->hist_i] = sl;
  s->hist_i = (s->hist_i + 1) % s->hist_cap;
  if (s->hist_n < s->hist_cap) s->hist_n++;
  return IEC_OK;
}

/* 大端写 64 位。
   p 当前缓冲；u。 */
static void put64(uint8_t *p, uint64_t u) {
  put32(p, (uint32_t)(u >> 32));
  put32(p + 4, (uint32_t)u);
}

/* 大端读 64 位。
   p 当前缓冲。 */
static uint64_t get64(const uint8_t *p) {
  return ((uint64_t)get32(p) << 32) | get32(p + 4);
}

/* 位串按 9-2 品质同一排法写入 seqData：bit0 在第一字节最高位。
   b 缓冲；bytes 位内容；bit_len 位数。 */
static int pack_bits_bytes(IecBuf *b, const uint8_t *bytes, int bit_len) {
  int nbytes, i;
  if (bit_len < 0) bit_len = 0;
  if (bit_len > IEC_BITSTR_MAX) bit_len = IEC_BITSTR_MAX;
  nbytes = (bit_len + 7) / 8;
  for (i = 0; i < nbytes; i++) {
    uint8_t v = bytes ? bytes[i] : 0;
    if (iec_buf_u8(b, v) != 0) return -1;
  }
  return 0;
}

/* 把一个叶子或结构打进 seqData。9-2LE 整数通道带 4 字节品质。
   s 控制块；node 节点；b 缓冲。 */
static int pack_node(const IecSvCb *s, IecNode *node, IecBuf *b, const char *fc) {
  IecNode *c;
  if (!s || !node || !b) return 0;
  if (node->kind == IEC_KIND_STRUCT || node->kind == IEC_KIND_ARRAY) {
    for (c = node->child; c; c = c->next) {
      if (fc && fc[0] && c->fc[0] && strcmp(c->fc, fc) != 0) continue;
      if (pack_node(s, c, b, fc) != 0) return -1;
    }
    return 0;
  }
  if (s->le92 && node->kind == IEC_KIND_INT) {
    int32_t amp = 0;
    uint32_t qv = 0;
    IecNode *q = node->parent ? iec_node_child_named(node->parent, "q") : NULL;
    uint8_t raw[8];
    size_t got = 0;
    iec_node_get_int(node, &amp);
    if (q) qv = iec_q_view(q); /* 取代源和试验位与 GetDataValues 一致 */
    if (iec_sv_92le_pack(&amp, &qv, 1, raw, sizeof(raw), &got) != IEC_OK) return -1;
    return iec_buf_bytes(b, raw, got) == 0 ? 0 : -1;
  }
  if (s->le92 && node->kind == IEC_KIND_BITSTR) return 0;
  if (node->kind == IEC_KIND_BOOL) {
    int v = 0;
    iec_node_get_bool(node, &v);
    return iec_buf_u8(b, (uint8_t)(v ? 1 : 0)) == 0 ? 0 : -1;
  }
  if (node->kind == IEC_KIND_FLOAT && node->bit_len == 64) {
    double d = 0;
    uint64_t u;
    uint8_t raw[8];
    iec_node_get_double(node, &d);
    memcpy(&u, &d, 8);
    put64(raw, u);
    return iec_buf_bytes(b, raw, 8) == 0 ? 0 : -1;
  }
  if (node->kind == IEC_KIND_FLOAT) {
    float f = 0;
    uint32_t u;
    uint8_t raw[4];
    iec_node_get_float(node, &f);
    memcpy(&u, &f, 4);
    put32(raw, u);
    return iec_buf_bytes(b, raw, 4) == 0 ? 0 : -1;
  }
  if (node->kind == IEC_KIND_INT && node->bit_len == 128) {
    uint8_t be[16];
    if (iec_node_get_int128(node, be) != IEC_OK) memset(be, 0, 16);
    return iec_buf_bytes(b, be, 16) == 0 ? 0 : -1;
  }
  if (node->kind == IEC_KIND_INT && node->bit_len == 64) {
    int64_t v = 0;
    uint8_t raw[8];
    iec_node_get_int64(node, &v);
    put64(raw, (uint64_t)v);
    return iec_buf_bytes(b, raw, 8) == 0 ? 0 : -1;
  }
  if (node->kind == IEC_KIND_INT || node->kind == IEC_KIND_ENUM) {
    int32_t v = 0;
    uint8_t raw[4];
    iec_node_get_int(node, &v);
    put32(raw, (uint32_t)v);
    return iec_buf_bytes(b, raw, 4) == 0 ? 0 : -1;
  }
  if (node->kind == IEC_KIND_UINT && node->bit_len == 128) {
    uint8_t be[16];
    if (iec_node_get_uint128(node, be) != IEC_OK) memset(be, 0, 16);
    return iec_buf_bytes(b, be, 16) == 0 ? 0 : -1;
  }
  if (node->kind == IEC_KIND_UINT && node->bit_len == 64) {
    uint64_t v = 0;
    uint8_t raw[8];
    iec_node_get_uint64(node, &v);
    put64(raw, v);
    return iec_buf_bytes(b, raw, 8) == 0 ? 0 : -1;
  }
  if (node->kind == IEC_KIND_UINT) {
    uint32_t v = 0;
    uint8_t raw[4];
    iec_node_get_uint(node, &v);
    put32(raw, v);
    return iec_buf_bytes(b, raw, 4) == 0 ? 0 : -1;
  }
  if (node->kind == IEC_KIND_BITSTR) {
    uint8_t raw[IEC_BITSTR_MAX / 8];
    int bl = 0;
    if (node->name && strcmp(node->name, "q") == 0) {
      uint32_t qv = iec_q_view(node);
      int i;
      bl = node->bit_len ? (int)node->bit_len : 13;
      memset(raw, 0, sizeof(raw));
      for (i = 0; i < bl && i < 32; i++) {
        if (qv & (1u << i)) raw[i / 8] |= (uint8_t)(0x80 >> (i % 8));
      }
      return pack_bits_bytes(b, raw, bl);
    }
    iec_node_get_bitstr_bytes(node, raw, sizeof(raw), &bl);
    if (bl <= 0) bl = node->bit_len;
    return pack_bits_bytes(b, raw, bl);
  }
  if (node->kind == IEC_KIND_UTC) {
    uint8_t utc[8];
    memset(utc, 0, 8);
    iec_node_get_utc(node, utc);
    return iec_buf_bytes(b, utc, 8) == 0 ? 0 : -1;
  }
  if (node->kind == IEC_KIND_BTIME) {
    uint8_t bt[6];
    memset(bt, 0, 6);
    iec_node_get_btime(node, bt);
    return iec_buf_bytes(b, bt, 6) == 0 ? 0 : -1;
  }
  if (node->kind == IEC_KIND_OCTET) {
    size_t on = 0, cap;
    uint8_t *oct;
    uint8_t ln[2];
    iec_node_get_octet(node, NULL, 0, &on);
    cap = on ? on : 1;
    oct = (uint8_t *)malloc(cap);
    if (!oct) return -1;
    if (on) iec_node_get_octet(node, oct, on, &on);
    ln[0] = (uint8_t)((on >> 8) & 0xff);
    ln[1] = (uint8_t)(on & 0xff);
    if (iec_buf_bytes(b, ln, 2) != 0 || (on && iec_buf_bytes(b, oct, on) != 0)) {
      free(oct);
      return -1;
    }
    free(oct);
    return 0;
  }
  if (node->kind == IEC_KIND_VIS || node->kind == IEC_KIND_UTF8) {
    const char *t = NULL;
    char utf[512];
    size_t tn;
    uint8_t ln[2];
    if (node->kind == IEC_KIND_UTF8) {
      utf[0] = 0;
      iec_node_get_utf8(node, utf, sizeof(utf));
      t = utf;
    } else {
      t = iec_node_vis(node);
      if (!t) t = "";
    }
    tn = strlen(t);
    if (tn > 65535) tn = 65535;
    ln[0] = (uint8_t)((tn >> 8) & 0xff);
    ln[1] = (uint8_t)(tn & 0xff);
    if (iec_buf_bytes(b, ln, 2) != 0) return -1;
    if (tn && iec_buf_bytes(b, t, tn) != 0) return -1;
    return 0;
  }
  return 0;
}

/* 按本库约定打包采样。打开 9-2LE 时整数通道带品质。结构和数组展开成叶子。
   s 控制块；out 写出堆缓冲，调用方释放；n 长度。 */
static int pack_sample(const IecSvCb *s, uint8_t **out, size_t *n) {
  IecBuf b;
  int i;
  if (out) *out = NULL;
  if (n) *n = 0;
  if (!s || !out || !n) return -1;
  memset(&b, 0, sizeof(b));
  if (s->ds) {
    for (i = 0; i < s->ds->nmem; i++) {
      /* 空成员不能跳过，否则 seqData 与数据集对不齐。 */
      if (!s->ds->mem[i] || pack_node(s, s->ds->mem[i], &b, iec_ds_fc_at(s->ds, i)) != 0) {
        iec_buf_free(&b);
        return -1;
      }
    }
  }
  *n = b.len;
  *out = b.data;
  b.data = NULL;
  b.len = 0;
  b.cap = 0;
  iec_buf_free(&b);
  return 0;
}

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
  if (!model) return;
  model->sv_fn = fn;
  model->sv_user = user;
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
  /* 9-2：smpSynch 是 ASDU 必选字段。SCL sampleSynchronized 为真或缺省时带上。 */
  if (opt & IEC_SVOPT_SMPSYN) sv_uint(b, IEC_SV_SMPSYNCH, s->smp_synch, fixed, 1);
  if (opt & IEC_SVOPT_SMPRATE) sv_uint(b, IEC_SV_SMPRATE, s->smp_rate, fixed, 2);
  iec_buf_tlv(b, IEC_SV_SEQDATA, sample, sample_len);
  if (opt & IEC_SVOPT_SMPMOD) sv_uint(b, IEC_SV_SMPMOD, s->smp_mod, fixed, 1);
  if ((opt & IEC_SVOPT_GMID) && s->has_gm) iec_buf_tlv(b, IEC_SV_GMID, s->gm_id, 8);
  iec_buf_close(b, asdu);
}

/* 组一帧 0x88BA 并发出，然后 smpCnt 按 noASDU 增加。
   model 模型句柄；index 下标，从 0 起。 */
int iec_sv_publish(IecModel *model, int index) {
  IecSvCb *s;
  IecBuf apdu;
  size_t pdu, seq;
  uint8_t *frame;
  size_t total, cap;
  int no, k;
  if (!model || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  s = &model->svs[index];
  if (!s->sv_ena) return IEC_ERR_STATE;
  no = s->no_asdu ? s->no_asdu : 1;
  if (sv_hist_ensure(s, no) != 0) return IEC_ERR_NOMEM;
  if (s->hist_n == 0) {
    if (iec_sv_capture(model, index) != IEC_OK) return IEC_ERR;
  }
  memset(&apdu, 0, sizeof(apdu));
  pdu = iec_buf_open(&apdu, IEC_SV_PDU);
  sv_uint(&apdu, IEC_SV_NOASDU, (uint32_t)no, iec_sv_fixed(model, index), 2);
  seq = iec_buf_open(&apdu, IEC_SV_SEQASDU);
  for (k = 0; k < no; k++) {
    int hi;
    int hcap = s->hist_cap > 0 ? s->hist_cap : 1;
    if (s->hist_n == 0) break;
    if (k < s->hist_n) hi = (s->hist_i + hcap - s->hist_n + k) % hcap;
    else hi = (s->hist_i + hcap - 1) % hcap;
    put_asdu(&apdu, s, (uint16_t)(s->smp_cnt + k), s->hist[hi], s->hist_len[hi], iec_sv_fixed(model, index));
  }
  iec_buf_close(&apdu, seq);
  iec_buf_close(&apdu, pdu);
  total = 0;
  frame = NULL;
  if (apdu.data) {
    cap = apdu.len + 64;
    frame = (uint8_t *)malloc(cap);
    if (frame)
      total = iec_eth_apdu_qinq(frame, cap, s->mac, s->src, s->vlan != 0 || s->vlan_outer != 0, s->prio, s->vlan,
                               s->vlan_outer, IEC_ETH_SV, s->appid, apdu.data, apdu.len, iec_model_sim_active(model));
  }
  s->hist_n = 0;
  s->hist_i = 0;
  iec_buf_free(&apdu);
  if (!total) {
    free(frame);
    return IEC_ERR;
  }
  if (model->sv_fn) model->sv_fn(model->sv_user, frame, total);
  free(frame);
  s->smp_cnt = (uint16_t)(s->smp_cnt + no);
  return IEC_OK;
}

/* 把一个 ASDU 的标签填进 out。不认识的标签失败。缺 svID/smpCnt/confRev/seqData 或半截失败。
   p/n ASDU 内容；out 输出。 */
static int fill_asdu(const uint8_t *p, size_t n, IecSvAsdu *out) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  uint32_t u;
  int got_id = 0, got_cnt = 0, got_seq = 0, got_conf = 0;
  int got_ds = 0, got_refr = 0, got_syn = 0, got_rate = 0, got_mod = 0, got_gm = 0;
  memset(out, 0, sizeof(*out));
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &val, &l) == 0) {
    if (tag == IEC_SV_SVID) {
      if (got_id) return -1; /* 同一字段只能出现一次 */
      if (!iec_vis_charset_ok(val, l) || iec_copy_vis_fit(val, l, out->svid, sizeof(out->svid)) != 0)
        return -1; /* svID 只能 ISO 646 可打印 */
      got_id = out->svid[0] ? 1 : 0;
      if (!got_id) return -1;
    } else if (tag == IEC_SV_DATSET) {
      if (got_ds) return -1;
      if (!l || !iec_vis_charset_ok(val, l) || iec_copy_vis_fit(val, l, out->datset, sizeof(out->datset)) != 0)
        return -1; /* DatSet 若出现则不能空，且只能 ISO 646 可打印 */
      got_ds = 1;
    } else if (tag == IEC_SV_SMPCNT) {
      if (got_cnt) return -1;
      if (iec_rd_uint(val, l, &u) != 0 || u > 65535u) return -1; /* smpCnt 是 16 位 */
      out->smp_cnt = (uint16_t)u;
      got_cnt = 1;
    } else if (tag == IEC_SV_CONFREV) {
      if (got_conf) return -1;
      if (iec_rd_uint(val, l, &out->conf_rev) != 0 || !out->conf_rev) return -1; /* confRev 不能是 0 */
      got_conf = 1; /* 9-2 ASDU 必选 confRev */
    } else if (tag == IEC_SV_REFRTM) {
      if (got_refr) return -1;
      if (l != 8) return -1; /* RefrTm 是 8 字节 UtcTime */
      memcpy(out->refr_tm, val, 8);
      out->has_refr = 1;
      got_refr = 1;
    } else if (tag == IEC_SV_SMPSYNCH) {
      if (got_syn) return -1;
      if (iec_rd_uint(val, l, &u) != 0 || u > 2) return -1; /* SmpSynch 只能 0/1/2 */
      out->smp_synch = (uint8_t)u;
      got_syn = 1;
    } else if (tag == IEC_SV_SMPRATE) {
      if (got_rate) return -1;
      if (iec_rd_uint(val, l, &u) != 0 || !u || u > 65535u) return -1; /* SmpRate 是 16 位且不能是 0 */
      out->smp_rate = (uint16_t)u;
      out->has_rate = 1;
      got_rate = 1;
    } else if (tag == IEC_SV_SEQDATA) {
      if (got_seq) return -1;
      if (!l) return -1; /* seqData 不能空 */
      out->sample = val;
      out->sample_len = l;
      got_seq = 1;
    } else if (tag == IEC_SV_SMPMOD) {
      if (got_mod) return -1;
      if (iec_rd_uint(val, l, &u) != 0 || u > 2) return -1; /* SmpMod 只能 0/1/2 */
      out->smp_mod = (uint16_t)u;
      out->has_mod = 1;
      got_mod = 1;
    } else if (tag == IEC_SV_GMID) {
      if (got_gm) return -1;
      if (l != 8) return -1; /* gmIdentity 是 8 字节 */
      memcpy(out->gm_id, val, 8);
      out->has_gm = 1;
      got_gm = 1;
    } else {
      return -1; /* ASDU 里不认识的标签失败 */
    }
  }
  if (rd.off != rd.n) return -1; /* ASDU 里半截 TLV */
  if (!got_id || !got_cnt || !got_seq || !got_conf) return -1; /* svID/smpCnt/confRev/seqData 缺一不可 */
  return 0;
}

/* 解开 savPdu 里全部 ASDU。asdu/max 可只取前几个；out_n 写实际个数。 */
int iec_sv_decode_n(const uint8_t *frame, size_t len, IecSvAsdu *asdu, int max, int *out_n) {
  const uint8_t *apdu;
  size_t apdu_len;
  IecRd rd, seq;
  uint8_t tag;
  const uint8_t *val;
  size_t n;
  int got = 0, noasdu = -1, saw_seq = 0, saw_no = 0, saw_sec = 0;
  IecSvAsdu tmp;
  if (out_n) *out_n = 0;
  if (iec_eth_apdu_body(frame, len, IEC_ETH_SV, &apdu, &apdu_len) != 0) return IEC_ERR_PARSE;
  rd.p = apdu;
  rd.n = apdu_len;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &n) != 0 || tag != IEC_SV_PDU) return IEC_ERR_PARSE;
  if (rd.off != rd.n) return IEC_ERR_PARSE; /* savPdu 后面不能剩半截 */
  rd.p = val;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &val, &n) == 0) {
    if (tag == IEC_SV_NOASDU) {
      uint32_t u = 0;
      if (saw_no) return IEC_ERR_PARSE; /* noASDU 只能出现一次 */
      if (iec_rd_uint(val, n, &u) != 0 || u < 1 || u > 255) return IEC_ERR_PARSE;
      noasdu = (int)u;
      saw_no = 1;
      continue;
    }
    if (tag == 0x81 || tag == 0xA1) {
      if (saw_sec) return IEC_ERR_PARSE; /* security [1] 只能出现一次 */
      saw_sec = 1;
      continue; /* security [1] 本库不解析 */
    }
    if (tag != IEC_SV_SEQASDU) return IEC_ERR_PARSE; /* savPdu 里不认识的标签失败 */
    if (saw_seq) return IEC_ERR_PARSE; /* sequence-of-ASDU 只能出现一次 */
    seq.p = val;
    seq.n = n;
    seq.off = 0;
    while (iec_rd_tlv(&seq, &tag, &val, &n) == 0) {
      if (asdu && got >= max) {
        if (out_n) *out_n = got + 1;
        return IEC_ERR_ARG; /* 调用方缓冲装不下全部 ASDU */
      }
      if (fill_asdu(val, n, asdu ? &asdu[got] : &tmp) != 0) return IEC_ERR_PARSE;
      got++;
    }
    if (seq.off != seq.n) return IEC_ERR_PARSE; /* sequence-of-ASDU 半截 */
    saw_seq = 1;
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  if (!saw_seq || got < 1) return IEC_ERR_PARSE;
  if (noasdu < 1) return IEC_ERR_PARSE; /* savPdu 必须带 noASDU */
  if (noasdu != got) return IEC_ERR_PARSE; /* noASDU 必须等于实际 ASDU 数 */
  if (out_n) *out_n = got;
  return IEC_OK;
}

/* 解开一帧采样值（第一 ASDU）。svid、smp_cnt、sample 均可空。 */
int iec_sv_decode(const uint8_t *frame, size_t len, char *svid, size_t svid_cap, uint16_t *smp_cnt,
                  const uint8_t **sample, size_t *sample_len) {
  IecSvAsdu *as = NULL;
  int nall = 0, n = 0;
  IecSvAsdu a;
  if (iec_sv_decode_n(frame, len, NULL, 0, &nall) != IEC_OK || nall < 1) return IEC_ERR_PARSE;
  as = (IecSvAsdu *)calloc((size_t)nall, sizeof(IecSvAsdu));
  if (!as) return IEC_ERR_NOMEM;
  if (iec_sv_decode_n(frame, len, as, nall, &n) != IEC_OK || n < 1) {
    free(as);
    return IEC_ERR_PARSE;
  }
  a = as[0];
  free(as);
  if (svid && svid_cap && iec_copy_str_fit(svid, svid_cap, a.svid) != 0) return IEC_ERR_ARG;
  if (smp_cnt) *smp_cnt = a.smp_cnt;
  if (sample) *sample = a.sample;
  if (sample_len) *sample_len = a.sample_len;
  return IEC_OK;
}

/* 从 seqData 按位串排法还原 bit0 在最高位。
   p 字节；bit_len 位数。 */
static uint32_t unpack_bits(const uint8_t *p, int bit_len) {
  uint32_t bits = 0;
  int b;
  if (!p || bit_len < 0) return 0;
  if (bit_len > 32) bit_len = 32;
  for (b = 0; b < bit_len; b++) {
    if (p[b / 8] & (uint8_t)(0x80 >> (b % 8))) bits |= (1u << b);
  }
  return bits;
}

/* 按节点种类从 seqData 吃掉若干字节。write 非 0 才写入叶子。used 写出消耗长度。 */
static void unpack_node(const IecSvCb *s, IecNode *n, const uint8_t *p, size_t nleft, size_t *used, int write,
                        const char *fc) {
  IecNode *c;
  size_t o = 0, u;
  int le92 = s && s->le92;
  if (used) *used = 0;
  if (!n || !p) return;
  if (n->kind == IEC_KIND_STRUCT || n->kind == IEC_KIND_ARRAY) {
    for (c = n->child; c && o < nleft; c = c->next) {
      u = 0;
      if (fc && fc[0] && c->fc[0] && strcmp(c->fc, fc) != 0) continue;
      unpack_node(s, c, p + o, nleft - o, &u, write, fc);
      if (!u && c->kind != IEC_KIND_STRUCT && c->kind != IEC_KIND_ARRAY && !(le92 && c->kind == IEC_KIND_BITSTR)) break;
      o += u;
    }
    if (used) *used = o;
    return;
  }
  if (le92 && n->kind == IEC_KIND_BITSTR) return;
  if (n->kind == IEC_KIND_BOOL && nleft >= 1) {
    if (write) iec_node_set_bool(n, p[0] ? 1 : 0);
    if (used) *used = 1;
    return;
  }
  if (n->kind == IEC_KIND_FLOAT && n->bit_len == 64 && nleft >= 8) {
    uint64_t u64 = get64(p);
    double d;
    memcpy(&d, &u64, 8);
    if (write) iec_node_set_double(n, d);
    if (used) *used = 8;
    return;
  }
  if (n->kind == IEC_KIND_FLOAT && nleft >= 4) {
    uint32_t u32 = get32(p);
    float f;
    memcpy(&f, &u32, 4);
    if (write) iec_node_set_float(n, f);
    if (used) *used = 4;
    return;
  }
  if (n->kind == IEC_KIND_INT && le92 && nleft >= 8) {
    IecNode *q = n->parent ? iec_node_child_named(n->parent, "q") : NULL;
    if (write) {
      iec_node_set_int(n, (int32_t)get32(p));
      if (q) iec_node_set_bitstr(q, unpack_bits(p + 4, 13), 13);
    }
    if (used) *used = 8;
    return;
  }
  if ((n->kind == IEC_KIND_INT || n->kind == IEC_KIND_ENUM) && n->bit_len == 128 && nleft >= 16) {
    if (write) iec_node_set_int128(n, p);
    if (used) *used = 16;
    return;
  }
  if ((n->kind == IEC_KIND_INT || n->kind == IEC_KIND_ENUM) && n->bit_len == 64 && nleft >= 8) {
    if (write) iec_node_set_int64(n, (int64_t)get64(p));
    if (used) *used = 8;
    return;
  }
  if ((n->kind == IEC_KIND_INT || n->kind == IEC_KIND_ENUM) && nleft >= 4) {
    if (write) iec_node_set_int(n, (int32_t)get32(p));
    if (used) *used = 4;
    return;
  }
  if (n->kind == IEC_KIND_UINT && n->bit_len == 128 && nleft >= 16) {
    if (write) iec_node_set_uint128(n, p);
    if (used) *used = 16;
    return;
  }
  if (n->kind == IEC_KIND_UINT && n->bit_len == 64 && nleft >= 8) {
    if (write) iec_node_set_uint64(n, get64(p));
    if (used) *used = 8;
    return;
  }
  if (n->kind == IEC_KIND_UINT && nleft >= 4) {
    if (write) iec_node_set_uint(n, get32(p));
    if (used) *used = 4;
    return;
  }
  if (n->kind == IEC_KIND_BITSTR) {
    int bl = n->bit_len > 0 ? n->bit_len : 0;
    int nbytes = (bl + 7) / 8;
    if (nbytes < 1) nbytes = 1;
    if ((size_t)nbytes <= nleft) {
      if (write && bl > 32) iec_node_set_bitstr_bytes(n, p, bl);
      else if (write && bl > 0) iec_node_set_bitstr(n, unpack_bits(p, bl), bl);
      if (used) *used = (size_t)nbytes;
    }
    return;
  }
  if (n->kind == IEC_KIND_UTC && nleft >= 8) {
    if (write) iec_node_set_utc(n, p);
    if (used) *used = 8;
    return;
  }
  if (n->kind == IEC_KIND_BTIME && nleft >= 6) {
    if (write) iec_node_set_btime(n, p);
    if (used) *used = 6;
    return;
  }
  if (n->kind == IEC_KIND_OCTET && nleft >= 2) {
    size_t on = ((size_t)p[0] << 8) | p[1];
    if (2 + on <= nleft) {
      if (write) iec_node_set_octet(n, p + 2, on);
      if (used) *used = 2 + on;
    }
    return;
  }
  if ((n->kind == IEC_KIND_VIS || n->kind == IEC_KIND_UTF8) && nleft >= 2) {
    size_t tn = ((size_t)p[0] << 8) | p[1];
    if (2 + tn <= nleft) {
      if (n->kind == IEC_KIND_UTF8) {
        if (!iec_utf8_ok(p + 2, tn)) return; /* 非法 UTF-8 整段采样失败 */
      } else if (!iec_vis_charset_ok(p + 2, tn))
        return; /* VisibleString 只能 ISO 646 可打印 */
      if (write) {
        char *tmp = (char *)malloc(tn + 1);
        if (!tmp) return;
        if (tn) memcpy(tmp, p + 2, tn);
        tmp[tn] = 0;
        if (n->kind == IEC_KIND_UTF8) iec_node_set_utf8(n, tmp);
        else iec_node_set_vis(n, tmp);
        free(tmp);
      }
      if (used) *used = 2 + tn;
    }
  }
}

/* dst 是否就是该成员或落在该成员下面。
   dst 本地叶子；mem 数据集成员。 */
static int sv_node_hits(const IecNode *dst, const IecNode *mem) {
  const IecNode *p;
  if (!dst || !mem) return 0;
  for (p = dst; p; p = p->parent) {
    if (p == mem) return 1;
  }
  return 0;
}

/* ExtRef 的 doName/daName 是否对上这个数据集成员。
   e 虚端子；mem 成员。 */
static int sv_ext_src(const IecExtRef *e, IecNode *mem) {
  char ref[IEC_OBJREF_MAX];
  const IecNode *p;
  const char *tail;
  if (!e || !mem) return 0;
  if (sv_node_hits(e->dst, mem)) return 1;
  if (!e->don[0] && !e->dan[0]) return 0;
  for (p = mem; p; p = p->parent) {
    if (e->don[0] && p->name && strcmp(p->name, e->don) == 0) break;
  }
  if (e->don[0] && !p) return 0;
  if (!e->dan[0]) return 1;
  tail = strrchr(e->dan, '.');
  tail = tail ? tail + 1 : e->dan;
  if (mem->name && strcmp(mem->name, tail) == 0) return 1;
  if (iec_node_obj_ref(mem, ref, sizeof(ref)) == IEC_OK && strstr(ref, e->dan)) return 1;
  return 0;
}

/* 在成员 seqData 里定位 dst 叶子并写入。used 写出整段成员长度。 */
static void unpack_dst(const IecSvCb *s, IecNode *n, IecNode *dst, const uint8_t *p, size_t nleft, size_t *used,
                       const char *fc) {
  IecNode *c;
  size_t o = 0, u;
  int le92 = s && s->le92;
  if (used) *used = 0;
  if (!n || !p) return;
  if (!dst || n == dst || !sv_node_hits(dst, n)) {
    unpack_node(s, n == dst && dst ? dst : n, p, nleft, used, (dst && n == dst) ? 1 : 0, fc);
    return;
  }
  for (c = n->child; c && o < nleft; c = c->next) {
    u = 0;
    if (fc && fc[0] && c->fc[0] && strcmp(c->fc, fc) != 0) continue;
    unpack_dst(s, c, dst, p + o, nleft - o, &u, fc);
    o += u;
    if (!u && c->kind != IEC_KIND_STRUCT && c->kind != IEC_KIND_ARRAY && !(le92 && c->kind == IEC_KIND_BITSTR)) break;
  }
  if (used) *used = o;
}

/* 把 seqData 按数据集成员顺序写回。长度必须刚好用完，多出来或少一截都失败。
   s 控制块；p/n 采样块。成功 0，失败 -1。 */
static int unpack_sample(IecSvCb *s, const uint8_t *p, size_t n) {
  size_t o = 0;
  int i;
  if (!s || !s->ds) return -1;
  if (s->ds->nmem > 0 && (!p || n == 0)) return -1;
  if (s->ds->nmem == 0) return n == 0 ? 0 : -1;
  for (i = 0; i < s->ds->nmem; i++) {
    IecNode *node = s->ds->mem[i];
    size_t used = 0;
    if (!node) return -1; /* 空成员对不上长度，整段采样失败 */
    if (o > n) return -1;
    unpack_node(s, node, p + o, n - o, &used, 1, iec_ds_fc_at(s->ds, i));
    if (!used && node->kind != IEC_KIND_STRUCT && node->kind != IEC_KIND_ARRAY &&
        !(s->le92 && node->kind == IEC_KIND_BITSTR))
      return -1;
    o += used;
  }
  if (o != n) return -1; /* 成员吃完后还剩字节，或没用完，都不能当成功 */
  return 0;
}

/* ExtRef 是否按采样值订阅这一帧。无 serviceType 时必须 srcCBName 对上 SvCB，以免 GOOSE 虚端子被写坏。 */
static int ext_sv_match(const IecExtRef *e, const char *svid, uint16_t appid, uint32_t conf_rev, const IecSvCb *sv) {
  if (!e) return 0;
  if (e->svc[0]) {
    if (strcmp(e->svc, "SMV") != 0) return 0;
  } else {
    if (!e->cb[0] || !sv || !sv->name || strcmp(sv->name, e->cb) != 0) return 0;
  }
  if (e->cb[0]) {
    if (!svid || (!strstr(svid, e->cb) && strcmp(svid, e->cb) != 0)) {
      if (!sv || !sv->name || strcmp(sv->name, e->cb) != 0) return 0;
    }
  }
  if (e->appid && e->appid != appid) return 0;
  if (e->conf_rev && e->conf_rev != conf_rev) return 0;
  return 1;
}

int iec_sv_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len) {
  const uint8_t *sample = NULL;
  size_t sl = 0;
  if (out_len) *out_len = 0;
  if (iec_sv_decode(frame, len, NULL, 0, NULL, &sample, &sl) != IEC_OK) return IEC_ERR_PARSE;
  if (dst && sl > cap) return IEC_ERR_ARG;
  if (dst && sl) memcpy(dst, sample, sl);
  if (out_len) *out_len = sl;
  return IEC_OK;
}

int iec_sv_apply(IecModel *model, const uint8_t *frame, size_t len) {
  IecSvAsdu *asdu = NULL;
  int nall = 0, nasdu = 0, ai, i, ei, mi;
  uint16_t appid = 0;
  int sim_hdr = 0;
  IecSvCb *sv = NULL;
  if (!model || !frame) return IEC_ERR_ARG;
  if (model->cli_svc_seen && !(model->cli_svc & IEC_CLI_SV))
    return IEC_ERR_STATE; /* ClientServices 没开 sv，不能订阅 */
  if (iec_eth_92hdr(frame, len, IEC_ETH_SV, &appid, &sim_hdr) != 0) return IEC_ERR_PARSE;
  if (sim_hdr && !iec_model_sim_active(model)) return IEC_OK;
  if (iec_sv_decode_n(frame, len, NULL, 0, &nall) != IEC_OK || nall < 1) return IEC_ERR_PARSE;
  asdu = (IecSvAsdu *)calloc((size_t)nall, sizeof(IecSvAsdu));
  if (!asdu) return IEC_ERR_NOMEM;
  if (iec_sv_decode_n(frame, len, asdu, nall, &nasdu) != IEC_OK || nasdu < 1) {
    free(asdu);
    return IEC_ERR_PARSE;
  }
  for (ai = 0; ai < nasdu; ai++) {
    IecSvAsdu *a = &asdu[ai];
    sv = NULL;
    for (i = 0; i < model->nsv; i++) {
      IecSvCb *s = &model->svs[i];
      if (a->svid[0] && s->sv_id[0] && strcmp(s->sv_id, a->svid) != 0) continue;
      if (s->appid && appid && s->appid != appid) continue;
      if (s->conf_rev && a->conf_rev && s->conf_rev != a->conf_rev) continue;
      sv = s;
      s->rx_ms = model->now_ms;
      s->rx_live = 1;
      s->rx_sim = sim_hdr ? 1 : 0;
      if (unpack_sample(s, a->sample, a->sample_len) != 0) {
        free(asdu);
        return IEC_ERR_PARSE;
      }
      break;
    }
    for (ei = 0; ei < model->nref; ei++) {
      IecExtRef *e = &model->ext[ei];
      if (!ext_sv_match(e, a->svid, appid, a->conf_rev, sv) || !e->dst || !a->sample) continue;
      if (sv && sv->ds) {
        size_t o = 0;
        for (mi = 0; mi < sv->ds->nmem; mi++) {
          IecNode *mem = sv->ds->mem[mi];
          size_t used = 0;
          if (!mem || o > a->sample_len) {
            free(asdu);
            return IEC_ERR_PARSE;
          }
          unpack_node(sv, mem, a->sample + o, a->sample_len - o, &used, 0, iec_ds_fc_at(sv->ds, mi));
          if (sv_ext_src(e, mem)) {
            size_t w = 0;
            unpack_dst(sv, mem, e->dst, a->sample + o, a->sample_len - o, &w, iec_ds_fc_at(sv->ds, mi));
            e->last_ms = model->now_ms;
            e->live = 1;
            break;
          }
          if (!used && mem->kind != IEC_KIND_STRUCT && mem->kind != IEC_KIND_ARRAY &&
              !(sv->le92 && mem->kind == IEC_KIND_BITSTR)) {
            free(asdu);
            return IEC_ERR_PARSE;
          }
          o += used;
        }
        if (mi >= sv->ds->nmem && o != a->sample_len) {
          free(asdu);
          return IEC_ERR_PARSE; /* 没对上虚端子时采样块也必须和数据集对齐 */
        }
      } else {
        size_t used = 0;
        unpack_node(sv, e->dst, a->sample, a->sample_len, &used, 1, e->dst && e->dst->fc[0] ? e->dst->fc : NULL);
        if (used) {
          e->last_ms = model->now_ms;
          e->live = 1;
        }
      }
    }
  }
  free(asdu);
  iec_watch_refresh(model);
  return IEC_OK;
}

int iec_sv_live(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nsv) return 0;
  return model->svs[index].rx_live ? 1 : 0;
}

void iec_sv_tick(IecModel *model, uint32_t now_ms) {
  int i;
  if (!model) return;
  model->now_ms = now_ms;
  for (i = 0; i < model->nsv; i++) {
    IecSvCb *s = &model->svs[i];
    /* 9-2 没有 TAL，订阅有效期按 1 秒；装置可用 smpRate 自行判断。 */
    if (s->rx_live && now_ms - s->rx_ms >= 1000) s->rx_live = 0;
  }
  iec_watch_refresh(model);
}

/* 按逻辑节点和控制块名找采样值。
   model 模型句柄；ln 逻辑节点名；name 名字。 */
IecSvCb *iec_sv_find(IecModel *model, const char *ln, const char *name) {
  int i;
  if (!model || !ln || !name) return NULL;
  for (i = 0; i < model->nsv; i++) {
    IecSvCb *s = &model->svs[i];
    if (!s->name || !s->ln || !s->ln->name) continue;
    if (strcmp(s->ln->name, ln) == 0 && strcmp(s->name, name) == 0) return s;
  }
  return NULL;
}

/* USVCB 已被他人预留时拒绝改组态。MSVCB 或未预留返回 0。
   s 控制块；client_id 客户端编号；mms_err 出参。 */
static int usvcb_locked(const IecSvCb *s, uint32_t client_id, int *mms_err) {
  if (!s || !s->uni || !s->resv) return 0;
  if (s->resv_owner && client_id && s->resv_owner != client_id) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return -1;
  }
  return 0;
}

/* 读写采样值控制块。SvEna 为 0 时 publish 失败。USVCB 另有 Resv。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；
   client_id 客户端编号；encoded；mms_err。 */
int iec_sv_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
               uint32_t client_id, IecBuf *encoded, int *mms_err) {
  char ln[IEC_LN_NAME_MAX], name[IEC_MMS_ITEM_MAX];
  const char *attr = NULL;
  IecSvCb *s;
  int v = 0;
  if (!model || !item || (!iec_item_has_fc(item, IEC_FC_MS) && !iec_item_has_fc(item, IEC_FC_US))) return 1;
  {
    const char *fc = iec_fc_name(iec_item_has_fc(item, IEC_FC_US) ? IEC_FC_US : IEC_FC_MS);
    if (iec_mms_attr(item, fc, ln, sizeof(ln), name, sizeof(name), &attr) != 0) return 1;
  }
  if (strchr(attr, '$')) return 1; /* DstAddress$分量交给控制块结构读写 */
  s = iec_sv_find(model, ln, name);
  if (!s) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  if (strcmp(attr, "SvEna") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, IEC_MMS_DATA_BOOL, s->sv_ena);
      return 0;
    }
    if (usvcb_locked(s, client_id, mms_err) != 0) return -1;
    if (iec_mms_bool(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (!(model->svc & IEC_SVC_SV)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (v && !s->ds) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED; /* 没有 DatSet 不能 SvEna */
      return -1;
    }
    s->sv_ena = v ? 1 : 0;
    iec_trk_ln(model, s->ln, iec_fc_name(s->uni ? IEC_FC_US : IEC_FC_MS), s->name, IEC_TRK_SV);
    return 0;
  }
  if (strcmp(attr, "MsvID") == 0 || strcmp(attr, "UsvID") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_vis(encoded, 0x8A, s->sv_id);
      return 0;
    }
    if (iec_cbset_locked(model->set_sv_seen, model->set_sv_id, s->sv_ena)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (usvcb_locked(s, client_id, mms_err) != 0) return -1;
    {
      char id[IEC_MMS_ITEM_MAX];
      if (iec_mms_take_vis(data, data_n, id, sizeof(id)) != 0 || !id[0] || strlen(id) > 129) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT; /* MsvID/UsvID 最长 129 */
        return -1;
      }
      if (strcmp(s->sv_id, id) != 0) {
        if (svid_taken(model, s, id)) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT; /* 多个 SvCB 的 svID 必须不同 */
          return -1;
        }
        if (iec_copy_str_fit(s->sv_id, sizeof(s->sv_id), id) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        s->conf_rev++;
      }
    }
    return 0;
  }
  if (strcmp(attr, "ConfRev") == 0) {
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (encoded) iec_buf_uint(encoded, 0x86, s->conf_rev);
    return 0;
  }
  if (strcmp(attr, "SmpRate") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_uint(encoded, 0x86, s->smp_rate);
      return 0;
    }
    if (iec_cbset_locked(model->set_sv_seen, model->set_sv_rate, s->sv_ena)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (usvcb_locked(s, client_id, mms_err) != 0) return -1;
    {
      uint32_t u = 0;
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0 ||
          !u || u > 0xFFFFu || rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1; /* SmpRate 不能是 0 */
      }
      if (s->smp_rate != (uint16_t)u) {
        s->smp_rate = (uint16_t)u;
        s->conf_rev++;
      }
    }
    return 0;
  }
  if (strcmp(attr, "noASDU") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_uint(encoded, 0x86, s->no_asdu ? s->no_asdu : 1);
      return 0;
    }
    if (iec_cbset_locked(model->set_sv_seen, model->set_sv_asdu, s->sv_ena)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (usvcb_locked(s, client_id, mms_err) != 0) return -1;
    {
      uint32_t u = 0;
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0 ||
          u < 1 || u > 255 || rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (s->no_asdu != (uint8_t)u) {
        s->no_asdu = (uint8_t)u;
        s->conf_rev++;
      }
    }
    return 0;
  }
  if (strcmp(attr, "OptFlds") == 0) {
    uint32_t bits = 0;
    int blen = 0;
    const uint8_t *val;
    size_t l;
    if (!is_write) {
      if (encoded) iec_buf_bitstr(encoded, 0x84, sv_opt_of(s), 8);
      return 0;
    }
    if (iec_cbset_locked(model->set_sv_seen, model->set_sv_opt, s->sv_ena)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (usvcb_locked(s, client_id, mms_err) != 0) return -1;
    if (iec_rd_want(data, data_n, 0x84, &val, &l) != 0 || iec_rd_bitstr(val, l, &bits, &blen) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (blen != 8) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1; /* SV OptFlds 必须 8 位 */
    }
    if (bits & ~0xDEu) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1; /* 保留位不能置 */
    }
    {
      uint8_t next = (uint8_t)bits;
      if (!next) next = (uint8_t)IEC_SVOPT_DEFAULT;
      if (!iec_edition_has(model->scl_edition, IEC_FEAT_SV_SMPMOD)) next = (uint8_t)(next & (uint8_t)~IEC_SVOPT_SMPMOD);
      if (!iec_edition_has(model->scl_edition, IEC_FEAT_SV_GMID)) next = (uint8_t)(next & (uint8_t)~IEC_SVOPT_GMID);
      if (s->opt != next) {
        s->opt = next;
        s->conf_rev++;
      }
    }
    return 0;
  }
  if (strcmp(attr, "DatSet") == 0) {
    char name[IEC_MMS_ITEM_MAX];
    if (!is_write) {
      if (encoded) {
        char ref[IEC_OBJREF_MAX];
        ref[0] = 0;
        if (s->ds && iec_ds_mms_ref(s->ds, ref, sizeof(ref)) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        iec_buf_vis(encoded, 0x8A, ref);
      }
      return 0;
    }
    if (iec_cbset_locked(model->set_sv_seen, model->set_sv_ds, s->sv_ena)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (usvcb_locked(s, client_id, mms_err) != 0) return -1;
    if (iec_mms_take_vis(data, data_n, name, sizeof(name)) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (iec_cb_bind_datset(model, s->ld, s->ln, name, &s->ds, &s->conf_rev) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
      return -1;
    }
    return 0;
  }
  if (strcmp(attr, "SmpMod") == 0 || strcmp(attr, "SmpSynch") == 0) {
    if (strcmp(attr, "SmpMod") == 0 && !iec_edition_has(model->scl_edition, IEC_FEAT_SV_SMPMOD)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (!is_write) {
      if (encoded) iec_buf_uint(encoded, 0x86, strcmp(attr, "SmpMod") == 0 ? s->smp_mod : s->smp_synch);
      return 0;
    }
    if (s->sv_ena) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (usvcb_locked(s, client_id, mms_err) != 0) return -1;
    {
      uint32_t u = 0;
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0 ||
          rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (u > 2) {
        if (mms_err) *mms_err = IEC_MMS_DA_VALUE;
        return -1; /* SmpMod / SmpSynch 只能 0/1/2 */
      }
      if (strcmp(attr, "SmpMod") == 0) {
        if (s->smp_mod != (uint16_t)u) {
          s->smp_mod = (uint16_t)u;
          s->conf_rev++;
        }
      } else if (s->smp_synch != (uint8_t)u) {
        s->smp_synch = (uint8_t)u;
        s->conf_rev++;
      }
    }
    return 0;
  }
  if (strcmp(attr, "DstAddress") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_phyaddr(encoded, s->mac, s->prio, s->vlan, s->appid);
      return 0;
    }
    if (s->sv_ena) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (usvcb_locked(s, client_id, mms_err) != 0) return -1;
    {
      uint8_t mac[6];
      uint8_t prio = 0;
      uint16_t vlan = 0, appid = 0;
      int si = 0;
      if (iec_rd_phyaddr(data, data_n, mac, &prio, &vlan, &appid) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      for (si = 0; si < model->nsv; si++)
        if (&model->svs[si] == s) break;
      if (iec_sv_set_phyaddr(model, si, mac, prio, vlan, appid) != IEC_OK) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
    }
    return 0;
  }
  if (strcmp(attr, "Resv") == 0) {
    int on = 0;
    if (!s->uni) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, IEC_MMS_DATA_BOOL, s->resv);
      return 0;
    }
    if (iec_mms_bool(data, data_n, &on) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if ((s->resv_owner && client_id && s->resv_owner != client_id) || (s->sv_ena && !on)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    s->resv = on ? 1 : 0;
    s->resv_owner = on ? client_id : 0;
    return 0;
  }
  if (strcmp(attr, "SvCBRef") == 0) {
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_SVCB_REF)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (encoded) {
      char ref[IEC_OBJREF_MAX];
      if (iec_cb_obj_ref(s->ld, s->ln, iec_fc_name(s->uni ? IEC_FC_US : IEC_FC_MS), s->name, ref, sizeof(ref)) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      iec_buf_vis(encoded, IEC_MMS_DATA_VIS, ref);
    }
    return 0;
  }
  if (strcmp(attr, "FixedOffs") == 0) {
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_SV_FIXED)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, IEC_MMS_DATA_BOOL, sv_use_fixed(model, s));
      return 0;
    }
    if (s->sv_ena) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (usvcb_locked(s, client_id, mms_err) != 0) return -1;
    if (iec_mms_bool(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    {
      int was = sv_use_fixed(model, s);
      int now = v ? 1 : 0;
      s->fixed_len = now ? 1 : -1;
      if (was != now) s->conf_rev++;
    }
    return 0;
  }
  if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
  return -1;
}

/* 取 SvCB。空指针或越界返回 NULL。 */
static IecSvCb *sv_mut(IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nsv) return NULL;
  return &model->svs[index];
}

/* 装置侧写 SmpRate。正在发布时不能改。 */
int iec_sv_set_smp_rate(IecModel *model, int index, uint32_t rate) {
  IecSvCb *s = sv_mut(model, index);
  if (!s || !rate || rate > 0xFFFFu) return IEC_ERR_ARG; /* 采样率不能是 0 */
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  if (s->sv_ena) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_sv_seen, model->set_sv_rate, s->sv_ena)) return IEC_ERR_STATE; /* SMVSettings smpRate */
  if (s->smp_rate != (uint16_t)rate) {
    s->smp_rate = (uint16_t)rate;
    s->conf_rev++;
  }
  return IEC_OK;
}

/* 装置侧写 svID。空串失败。 */
int iec_sv_set_id(IecModel *model, int index, const char *svid) {
  IecSvCb *s = sv_mut(model, index);
  if (!s || !svid || !svid[0]) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  if (strlen(svid) > 129 || !iec_vis_charset_ok((const uint8_t *)svid, strlen(svid))) return IEC_ERR_ARG; /* tMessageID */
  if (s->sv_ena) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_sv_seen, model->set_sv_id, s->sv_ena)) return IEC_ERR_STATE; /* SMVSettings svID */
  if (strcmp(s->sv_id, svid) != 0) {
    if (svid_taken(model, s, svid)) return IEC_ERR_ARG; /* 多个 SvCB 的 svID 必须不同 */
    if (iec_copy_str_fit(s->sv_id, sizeof(s->sv_id), svid) != 0) return IEC_ERR_ARG;
    s->conf_rev++;
  }
  return IEC_OK;
}

/* 装置侧写 SmpMod。只能 0/1/2。Ed1 没有这项。 */
int iec_sv_set_smp_mod(IecModel *model, int index, uint32_t mod) {
  IecSvCb *s = sv_mut(model, index);
  if (!s || mod > 2u) return IEC_ERR_ARG; /* SmpMod 只能 0/1/2 */
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_SV_SMPMOD)) return IEC_ERR_STATE;
  if (s->sv_ena) return IEC_ERR_STATE;
  if (s->smp_mod != (uint16_t)mod) {
    s->smp_mod = (uint16_t)mod;
    s->conf_rev++;
  }
  return IEC_OK;
}

/* 装置侧写 SmpSynch。只能 0/1/2。 */
int iec_sv_set_smp_synch(IecModel *model, int index, uint32_t synch) {
  IecSvCb *s = sv_mut(model, index);
  if (!s || synch > 2u) return IEC_ERR_ARG; /* SmpSynch 只能 0/1/2 */
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  if (s->sv_ena) return IEC_ERR_STATE;
  if (s->smp_synch != (uint8_t)synch) {
    s->smp_synch = (uint8_t)synch;
    s->conf_rev++;
  }
  return IEC_OK;
}

/* 装置侧改 DatSet。空串解绑。 */
int iec_sv_set_datset(IecModel *model, int index, const char *datset) {
  IecSvCb *s = sv_mut(model, index);
  if (!s) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  if (s->sv_ena) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_sv_seen, model->set_sv_ds, s->sv_ena)) return IEC_ERR_STATE; /* SMVSettings datSet */
  if (iec_cb_bind_datset(model, s->ld, s->ln, datset, &s->ds, &s->conf_rev) != 0) return IEC_ERR_NOT_FOUND;
  return IEC_OK;
}

/* 装置侧预留 USVCB。MSVCB 没有 Resv。 */
int iec_sv_reserve(IecModel *model, int index, int on, uint32_t client_id) {
  IecSvCb *s = sv_mut(model, index);
  if (!s) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SV)) return IEC_ERR_STATE; /* SCL Services 没开采样值 */
  if (!s->uni) return IEC_ERR_STATE;
  if (s->sv_ena && !on) return IEC_ERR_STATE;
  s->resv = on ? 1 : 0;
  s->resv_owner = on ? (client_id ? client_id : 1) : 0;
  return IEC_OK;
}

/* 读 USVCB.Resv。MSVCB 写出 0。 */
int iec_sv_reserved(const IecModel *model, int index, int *on) {
  if (!model || !on || index < 0 || index >= model->nsv) return IEC_ERR_ARG;
  if (sv_cb_off(model)) return IEC_ERR_STATE; /* GetCBValues 或 GSEDir */
  *on = model->svs[index].uni ? model->svs[index].resv : 0;
  return IEC_OK;
}

/* 第 index 个 SvCB 的 smpCnt。 */
int iec_sv_smp_cnt(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nsv) return 0;
  if (sv_cb_off(model)) return 0; /* GetCBValues 或 GSEDir */
  return (int)model->svs[index].smp_cnt;
}
