/* sv.c：发布使能、查询与采样打包。 */
/* 装置侧打开或关闭某一路采样值发布。 */
int iec_sv_enable(IecModel *model, int index, int enabled) {
  iec_model_lock(model);

  if (!model || index < 0 || index >= model->nsv) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  if (enabled && !model->svs[index].ds) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 没有 DatSet 不能 SvEna */
  if (enabled && iec_l2_need_ok(model, 1) != IEC_OK) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL 要求签名/加密时须先设密钥 */
  model->svs[index].sv_ena = enabled ? 1 : 0;
  iec_trk_ln(model, model->svs[index].ln, iec_fc_name(model->svs[index].uni ? IEC_FC_US : IEC_FC_MS),
             model->svs[index].name, IEC_TRK_SV);
  iec_model_unlock(model); return IEC_OK;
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
  iec_model_lock(model);

  IecSvCb *s;
  if (!model || index < 0 || index >= model->nsv || !mac) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  if (!iec_phyaddr_valid(mac, prio, vlan, appid)) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (appid < 0x4000u || appid > 0x7FFFu) { iec_model_unlock(model); return IEC_ERR_ARG; } /* 采样值 APPID 只能 4000–7FFF */
  s = &model->svs[index];
  if (s->uni) {
    if (mac[0] & 0x01) { iec_model_unlock(model); return IEC_ERR_ARG; } /* USVCB 目的必须是单播 */
  } else if (!(mac[0] & 0x01)) {
    iec_model_unlock(model);
    return IEC_ERR_ARG; /* MSVCB 目的必须是组播 */
  }
  if (s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_appid_taken(model, appid, -1, index)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* APPID 不能和其他 GOOSE/SV 控制块重复 */
  if (iec_mac_taken(model, mac, -1, index)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* 目的 MAC 不能和其他 GOOSE/SV 控制块重复 */
  if (memcmp(s->mac, mac, 6) != 0 || s->prio != prio || s->vlan != vlan || s->appid != appid) {
    memcpy(s->mac, mac, 6);
    s->prio = prio;
    s->vlan = vlan;
    s->appid = appid;
    s->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 一帧 savPdu 的 ASDU 个数，夹在 1～255。正在发布时不能改。 */
int iec_sv_set_noasdu(IecModel *model, int index, int n) {
  iec_model_lock(model);

  IecSvCb *s;
  if (!model || index < 0 || index >= model->nsv || n < 1 || n > 255) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  s = &model->svs[index];
  if (s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_sv_seen, model->set_sv_asdu, s->sv_ena)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SMVSettings nofASDU */
  if (s->no_asdu != (uint8_t)n) {
    s->no_asdu = (uint8_t)n;
    s->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* OptFlds：0 表示恢复缺省（带 datSet/refrTm/smpSynch/smpRate/smpMod）。正在发布时不能改。 */
int iec_sv_set_opt(IecModel *model, int index, uint32_t opt) {
  iec_model_lock(model);

  IecSvCb *s;
  uint8_t next;
  if (!model || index < 0 || index >= model->nsv) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  if (opt & ~0xDEu) { iec_model_unlock(model); return IEC_ERR_ARG; } /* 保留位不能置 */
  s = &model->svs[index];
  if (s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_sv_seen, model->set_sv_opt, s->sv_ena)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SMVSettings optFields */
  next = opt ? (uint8_t)opt : (uint8_t)IEC_SVOPT_DEFAULT;
  if (!iec_edition_has(iec_model_edition(model), IEC_FEAT_SV_SMPMOD)) next = (uint8_t)(next & (uint8_t)~IEC_SVOPT_SMPMOD);
  if (!iec_edition_has(iec_model_edition(model), IEC_FEAT_SV_GMID)) next = (uint8_t)(next & (uint8_t)~IEC_SVOPT_GMID);
  if (s->opt != next) {
    s->opt = next;
    s->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* Ed2.1 起写入 gmIdentity。空指针去掉该字段，不再随 ASDU 发出。 */
int iec_sv_set_gmid(IecModel *model, int index, const uint8_t gm_id[8]) {
  iec_model_lock(model);

  IecSvCb *s;
  if (!model || index < 0 || index >= model->nsv) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  if (!iec_edition_has(iec_model_edition(model), IEC_FEAT_SV_GMID)) { iec_model_unlock(model); return IEC_ERR_STATE; }
  s = &model->svs[index];
  if (s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 正在发布不能改 gmIdentity */
  if (!gm_id) {
    if (s->has_gm) s->conf_rev++;
    s->has_gm = 0;
    memset(s->gm_id, 0, 8);
    iec_model_unlock(model); return IEC_OK;
  }
  if (!s->has_gm || memcmp(s->gm_id, gm_id, 8) != 0) s->conf_rev++;
  memcpy(s->gm_id, gm_id, 8);
  s->has_gm = 1;
  s->opt = (uint8_t)(s->opt | IEC_SVOPT_GMID);
  iec_model_unlock(model); return IEC_OK;
}

/* 读出当前 SvCB 的 gmIdentity。 */
int iec_sv_gmid(const IecModel *model, int index, uint8_t gm_id[8]) {
  if (!model || index < 0 || index >= model->nsv || !gm_id) return IEC_ERR_ARG;
  if (sv_cb_off(model)) return IEC_ERR_STATE; /* GetCBValues 或 GSEDir */
  if (!model->svs[index].has_gm) return IEC_ERR_STATE;
  memcpy(gm_id, model->svs[index].gm_id, 8);
  return IEC_OK;
}

/* 外层 VLAN（QinQ）。outer 为 0 表示只打一层。 */
int iec_sv_set_qinq(IecModel *model, int index, uint16_t outer) {
  iec_model_lock(model);

  IecSvCb *s;
  if (!model || index < 0 || index >= model->nsv || outer > 4095) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  s = &model->svs[index];
  if (s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 正在发布不能改 QinQ */
  if (s->vlan_outer != outer) {
    s->vlan_outer = outer;
    s->conf_rev++; /* 外层 VLAN 变了配置版本加一 */
  }
  iec_model_unlock(model); return IEC_OK;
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
  iec_model_lock(model);

  IecSvCb *s;
  int was, now;
  if (!model || index < 0 || index >= model->nsv) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  s = &model->svs[index];
  if (s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 正在发布不能改定长开关 */
  was = sv_use_fixed(model, s);
  if (enable > 0) s->fixed_len = 1;
  else if (enable == 0) s->fixed_len = -1;
  else s->fixed_len = 0;
  now = sv_use_fixed(model, s);
  if (was != now) s->conf_rev++;
  iec_model_unlock(model); return IEC_OK;
}

/* 该采样值控制块是否按 Ed2.1 定长编码。 */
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

/* 把当前数据集打进采样队列。noASDU>1 时先多次 capture 再 publish，各 ASDU seqData 不同。 */
int iec_sv_capture(IecModel *model, int index) {
  iec_model_lock(model);

  IecSvCb *s;
  uint8_t *sample = NULL;
  size_t sl = 0;
  int cap;
  if (!model || index < 0 || index >= model->nsv) { iec_model_unlock(model); return IEC_ERR_ARG; }
  s = &model->svs[index];
  cap = s->no_asdu ? s->no_asdu : 1;
  if (sv_hist_ensure(s, cap) != 0) { iec_model_unlock(model); return IEC_ERR_NOMEM; }
  if (pack_sample(s, &sample, &sl) != 0) { iec_model_unlock(model); return IEC_ERR; }
  {
    uint8_t *slot = (uint8_t *)realloc(s->hist[s->hist_i], sl ? sl : 1);
    if (!slot) { iec_model_unlock(model); return IEC_ERR_NOMEM; }
    if (sl && sample) memcpy(slot, sample, sl);
    s->hist[s->hist_i] = slot;
  }
  s->hist_len[s->hist_i] = sl;
  s->hist_i = (s->hist_i + 1) % s->hist_cap;
  if (s->hist_n < s->hist_cap) s->hist_n++;
  iec_model_unlock(model); return IEC_OK;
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
    static _Thread_local uint8_t *oct;
    static _Thread_local size_t oct_cap;
    size_t on = 0, cap;
    uint8_t *p;
    uint8_t ln[2];
    iec_node_get_octet(node, NULL, 0, &on);
    cap = on ? on : 1;
    if (cap > oct_cap || !oct) {
      p = (uint8_t *)realloc(oct, cap);
      if (!p) return -1;
      oct = p;
      oct_cap = cap;
    }
    if (on) iec_node_get_octet(node, oct, on, &on);
    ln[0] = (uint8_t)((on >> 8) & 0xff);
    ln[1] = (uint8_t)(on & 0xff);
    if (iec_buf_bytes(b, ln, 2) != 0 || (on && iec_buf_bytes(b, oct, on) != 0)) return -1;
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

/* 本线程复用的采样打包缓冲。指针只在下一次同线程打包前有效。 */
static _Thread_local IecBuf g_sv_pack;

/* 按本库约定打包采样。打开 9-2LE 时整数通道带品质。结构和数组展开成叶子。
   s 控制块；out 写出本线程缓冲，调用方须立刻拷走；n 长度。 */
static int pack_sample(const IecSvCb *s, uint8_t **out, size_t *n) {
  int i;
  if (out) *out = NULL;
  if (n) *n = 0;
  if (!s || !out || !n) return -1;
  g_sv_pack.len = 0;
  g_sv_pack.err = 0;
  if (s->ds) {
    for (i = 0; i < s->ds->nmem; i++) {
      /* 空成员不能跳过，否则 seqData 与数据集对不齐。 */
      if (!s->ds->mem[i] || pack_node(s, s->ds->mem[i], &g_sv_pack, iec_ds_fc_at(s->ds, i)) != 0) {
        g_sv_pack.len = 0;
        g_sv_pack.err = 0;
        return -1;
      }
    }
  }
  *n = g_sv_pack.len;
  *out = g_sv_pack.data;
  return 0;
}

