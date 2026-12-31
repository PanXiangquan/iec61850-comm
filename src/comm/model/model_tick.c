/* model.c：时标、tick 与关联丢失。 */
/* 读八位组。out_n 写出实际长度，可空。
   node 叶子；dst/cap 调用方缓冲。 */
int iec_node_get_octet(const IecNode *node, uint8_t *dst, size_t cap, size_t *out_n) {
  iec_model_lock(node ? node->owner : NULL);

  size_t n;
  const uint8_t *src;
  if (!node || node->kind != IEC_KIND_OCTET) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->sub_on) {
    src = node->sub_oct;
    n = node->sub_oct ? node->sub_oct_len : 0;
  } else if (node->is_setting && node->sg_oct && node->sg_oct_len) {
    int g = sg_idx(node);
    src = node->sg_oct[g];
    n = node->sg_oct_len[g];
  } else {
    src = node->oct;
    n = node->oct ? node->oct_len : 0;
  }
  if (out_n) *out_n = n;
  if (n && dst && src) {
    if (n > cap) n = cap;
    memcpy(dst, src, n);
  }
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 写 8 字节 UTC。不经过 iec_stamp，避免把刚写入的时间盖掉。
   node 叶子；utc 8 字节。 */
int iec_node_set_utc(IecNode *node, const uint8_t utc[8]) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || (node->kind != IEC_KIND_UTC && node->kind != IEC_KIND_BTIME)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (!utc) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  memcpy(node->utc, utc, 8);
  if (node->is_setting && node->sg_utc) memcpy(node->sg_utc[sg_idx(node)], utc, 8);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读 8 字节 UTC。
   node 叶子；utc 调用方 8 字节。 */
int iec_node_get_utc(const IecNode *node, uint8_t utc[8]) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || (node->kind != IEC_KIND_UTC && node->kind != IEC_KIND_BTIME) || !utc) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->sub_on) memcpy(utc, node->sub_utc, 8);
  else if (node->is_setting && node->sg_utc) memcpy(utc, node->sg_utc[sg_idx(node)], 8);
  else if (node->is_setting) memcpy(utc, node->utc, 8);
  else memcpy(utc, node->utc, 8);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 8 字节 UTC 转 6 字节 BinaryTime。与报告 TimeOfEntry 同一套换算。 */
static void utc_to_btime6(const uint8_t utc[8], uint8_t raw[6]) {
  uint32_t sec = 0;
  uint32_t frac = 0;
  uint32_t days;
  uint32_t ms;
  uint16_t day1984;
  int i;
  for (i = 0; i < 4; i++) sec = (sec << 8) | utc[i];
  for (i = 0; i < 3; i++) frac = (frac << 8) | utc[4 + i];
  days = sec / 86400u;
  ms = (sec % 86400u) * 1000u + (uint32_t)(((uint64_t)frac * 1000ull) / 16777216ull);
  day1984 = days >= 5113u ? (uint16_t)(days - 5113u) : 0;
  raw[0] = (uint8_t)(ms >> 24);
  raw[1] = (uint8_t)(ms >> 16);
  raw[2] = (uint8_t)(ms >> 8);
  raw[3] = (uint8_t)ms;
  raw[4] = (uint8_t)(day1984 >> 8);
  raw[5] = (uint8_t)day1984;
}

/* 写 EntryTime：6 字节 BinaryTime 转成内部 UTC 布局。 */
int iec_node_set_btime(IecNode *node, const uint8_t btime[6]) {
  iec_model_lock(node ? node->owner : NULL);

  uint8_t utc[8];
  if (!node || node->kind != IEC_KIND_BTIME) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (!btime) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  iec_btime6_to_utc(btime, 6, utc);
  memcpy(node->utc, utc, 8);
  if (node->is_setting && node->sg_utc) memcpy(node->sg_utc[sg_idx(node)], utc, 8);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读 EntryTime 为 6 字节 BinaryTime。 */
int iec_node_get_btime(const IecNode *node, uint8_t btime[6]) {
  iec_model_lock(node ? node->owner : NULL);

  uint8_t utc[8];
  if (!node || node->kind != IEC_KIND_BTIME || !btime) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (iec_node_get_utc(node, utc) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  utc_to_btime6(utc, btime);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 写品质，并同步同级 q 位串。
   node 数据节点；quality 13 位品质。 */
int iec_node_set_quality(IecNode *node, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  IecNode *q;
  if (!node) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  node->quality = quality;
  if (node->kind == IEC_KIND_BITSTR && node->name && strcmp(node->name, "q") == 0) {
    uint8_t raw[2];
    node->bit_len = 0;
    iec_bits_from_u32(raw, quality, 13);
    iec_node_put_bits(node, raw, 13);
    if (node->owner) iec_node_note_change(node->owner, node, IEC_TRG_QCHG);
    { iec_model_unlock(node ? node->owner : NULL); return IEC_OK; }
  }
  if (!node->parent) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_OK;
 }

  for (q = node->parent->child; q; q = q->next) {
    if (q->name && strcmp(q->name, "q") == 0 && q->kind == IEC_KIND_BITSTR) {
      uint8_t raw[2];
      q->bit_len = 0;
      iec_bits_from_u32(raw, quality, 13);
      iec_node_put_bits(q, raw, 13);
      if (node->owner) iec_node_note_change(node->owner, q, IEC_TRG_QCHG);
    }
  }
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 节点所属逻辑设备域名。找不到返回 NULL。 */
static const char *node_domain(const IecNode *n) {
  const IecNode *ln;
  int i;
  IecNode *x;
  if (!n || !n->owner) return NULL;
  ln = n;
  while (ln->parent) ln = ln->parent;
  for (i = 0; i < n->owner->nld; i++) {
    for (x = n->owner->lds[i].lns; x; x = x->next) {
      if (x == ln) return n->owner->lds[i].domain;
    }
  }
  return NULL;
}

/* GetDataValues / GOOSE / SV 读 q：同级取代带 SOURCE_SUBSTITUTED；Ed2 试验态带 TEST。
   本地 get_quality / get_bitstr 仍读存盘值，避免 set_qbit 把叠加上去的位写回去。 */
uint16_t iec_q_view(const IecNode *q) {
  const IecNode *s;
  const IecNode *g;
  uint32_t qbits;
  int bl = 0;
  const uint8_t *src;
  if (!q) return 0;
  if (q->sub_on) qbits = q->sub_bits;
  else {
    src = iec_node_bit_src(q, &bl);
    qbits = src ? iec_bits_to_u32(src, bl) : q->bits;
  }
  if (q->parent && !q->sub_on) {
    for (s = q->parent->child; s; s = s->next) {
      if (s == q) continue;
      if (s->sub_on) {
        qbits = (uint32_t)s->sub_q | IEC_Q_SOURCE_SUBSTITUTED;
        break;
      }
      for (g = s->child; g; g = g->next) {
        if (g->sub_on) {
          qbits = (uint32_t)g->sub_q | IEC_Q_SOURCE_SUBSTITUTED;
          s = NULL;
          break;
        }
      }
      if (!s) break;
    }
  }
  if (q->owner && iec_edition_has(iec_model_edition(q->owner), IEC_FEAT_TEST_MODE)) {
    int beh = iec_model_ld_beh(q->owner, node_domain(q));
    if (beh == IEC_BEH_TEST || beh == IEC_BEH_TEST_BLOCKED) qbits |= IEC_Q_TEST;
  }
  return (uint16_t)qbits;
}

/* 读品质。优先同级名为 q 的位串。
   node 数据节点；quality 13 位品质。 */
int iec_node_get_quality(const IecNode *node, uint16_t *quality) {
  iec_model_lock(node ? node->owner : NULL);

  const IecNode *q;
  if (!node || !quality) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  if (node->kind == IEC_KIND_BITSTR && node->name && strcmp(node->name, "q") == 0) {
    *quality = (uint16_t)node->bits;
    { iec_model_unlock(node ? node->owner : NULL); return IEC_OK; }
  }
  if (node->parent) {
    for (q = node->parent->child; q; q = q->next) {
      if (q->name && strcmp(q->name, "q") == 0 && q->kind == IEC_KIND_BITSTR) {
        *quality = (uint16_t)q->bits;
        { iec_model_unlock(node ? node->owner : NULL); return IEC_OK; }
      }
    }
  }
  *quality = node->quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 置或清品质位。mask 如 IEC_Q_TEST；on 非 0 置位。
   node 数据节点；mask 品质掩码；on 非 0 置位。 */
int iec_node_set_qbit(IecNode *node, uint16_t mask, int on) {
  iec_model_lock(node ? node->owner : NULL);

  uint16_t q = 0;
  if (iec_node_get_quality(node, &q) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  if (on) q = (uint16_t)(q | mask);
  else q = (uint16_t)(q & (uint16_t)~mask);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return iec_node_set_quality(node, q);
  }

}

/* 把仿真开关写到 SCL 里名为 Sim 的布尔叶子（不硬编码 LPHD）。 */
static void fill_sim_leaf(IecNode *n, int on) {
  IecNode *c;
  if (!n) return;
  if (n->name && strcmp(n->name, "Sim") == 0) {
    IecNode *s;
    for (s = n->child; s; s = s->next)
      if (s->name && strcmp(s->name, "stVal") == 0 && s->kind == IEC_KIND_BOOL) s->b = on ? 1 : 0;
    if (n->kind == IEC_KIND_BOOL) n->b = on ? 1 : 0;
  }
  for (c = n->child; c; c = c->next) fill_sim_leaf(c, on);
}

/* GOOSE/SV 仿真。enable 非 0 置仿真位。Ed1 只记标志，报文不置位。 */
void iec_model_set_sim(IecModel *model, int enable) {
  iec_model_lock(model);

  int i;
  if (!model) {
    iec_model_unlock(model);
    return;
  }

  model->sim = enable ? 1 : 0;
  if (iec_edition_has(model->scl_edition, IEC_FEAT_SIM)) {
    for (i = 0; i < model->nld; i++) {
      IecNode *n;
      for (n = model->lds[i].lns; n; n = n->next) fill_sim_leaf(n, model->sim);
    }
  }
  iec_model_unlock(model);
}

/* 当前是否仿真（调用方设置的标志，即使 Ed1 也可读）。 */
int iec_model_sim(const IecModel *model) {
  return model ? model->sim : 0;
}

/* 别的 GOOSE 或采样值控制块是否已经用了这个 APPID。
   skip_gse / skip_sv 为要跳过的下标，没有则 -1。 */
int iec_appid_taken(const IecModel *model, uint16_t appid, int skip_gse, int skip_sv) {
  int i;
  if (!model) return 0;
  for (i = 0; i < model->ngse; i++)
    if (i != skip_gse && model->gses[i].appid == appid) return 1;
  for (i = 0; i < model->nsv; i++)
    if (i != skip_sv && model->svs[i].appid == appid) return 1;
  return 0;
}

/* 别的 GOOSE 或采样值控制块是否已经用了这个目的 MAC。
   skip_gse / skip_sv 为要跳过的下标，没有则 -1。 */
int iec_mac_taken(const IecModel *model, const uint8_t mac[6], int skip_gse, int skip_sv) {
  int i;
  if (!model || !mac) return 0;
  for (i = 0; i < model->ngse; i++)
    if (i != skip_gse && memcmp(model->gses[i].mac, mac, 6) == 0) return 1;
  for (i = 0; i < model->nsv; i++)
    if (i != skip_sv && memcmp(model->svs[i].mac, mac, 6) == 0) return 1;
  return 0;
}

/* Ed2 仿真是否真正生效（版本允许且已打开）。Ed1 恒为 0。 */
int iec_model_sim_active(const IecModel *model) {
  return model && model->sim && iec_edition_has(model->scl_edition, IEC_FEAT_SIM);
}
/* 推进控制、报告、GOOSE 和采样值超时。
   model 模型句柄；now_ms 单调毫秒。 */
void iec_runtime_tick(IecModel *model, uint32_t now_ms) {
  iec_model_lock(model);

  if (!model) {
    iec_model_unlock(model);
    return;
  }

  model->now_ms = now_ms;
  iec_control_tick(model, now_ms);
  iec_report_tick(model, now_ms);
  iec_goose_tick(model, now_ms);
  iec_sv_tick(model, now_ms);
  iec_lcb_tick(model, now_ms);
  iec_model_unlock(model);
}

/* MMS 关联断开后放开该客户端占用的报告、控制和定值。
   model 模型句柄；client_id 断开的连接号。 */
void iec_model_assoc_lost(IecModel *model, uint32_t client_id) {
  int i;
  if (!model || !client_id) return;
  for (i = 0; i < model->nrcb; i++) {
    IecRcb *r = &model->rcbs[i];
    if (r->owner != client_id) continue;
    if (r->enabled)
      (void)iec_report_enable(model, i, 0, client_id); /* 关联断了停报告 */
    else if (!r->buffered)
      (void)iec_report_reserve(model, i, 0, client_id); /* URCB 只预留未使能也放开 */
  }
  for (i = 0; i < model->nctl; i++) {
    IecCtl *c = &model->ctls[i];
    uint32_t who = 0;
    if (!c->ref) continue;
    if (c->state == 1) who = c->owner;
    else if (c->timed) who = c->pending.client_id;
    else if (c->oper_wait) who = c->oper_cmd.client_id;
    if (who == client_id) (void)iec_control_cancel(model, c->ref, client_id, NULL);
  }
  for (i = 0; i < model->nsv; i++) {
    IecSvCb *s = &model->svs[i];
    if (!s->uni || s->resv_owner != client_id) continue;
    if (s->sv_ena) (void)iec_sv_enable(model, i, 0); /* USVCB 关联断了停发布 */
    (void)iec_sv_reserve(model, i, 0, client_id);
  }
  if (model->sg_resv_owner == client_id) (void)iec_sg_reserve(model, 0, client_id);
  if (model->sg_edit_owner == client_id) {
    model->edit_sg = 0; /* 主站断了编辑组清零 */
    model->sg_edit_owner = 0;
  }
  for (i = 0; i < model->nfrsm; i++) {
    if (model->frsm[i].id && model->frsm[i].owner == client_id) {
      model->frsm[i].id = 0; /* 关联断了关掉该客户端打开的文件 */
      model->frsm[i].owner = 0;
    }
  }
  if (model->obtain_owner == client_id) {
    model->obtain_phase = 0;
    model->obtain_owner = 0;
    free(model->obtain_buf);
    model->obtain_buf = NULL;
    model->obtain_n = 0;
  }
  iec_obtain_q_drop_client(model, client_id);
}
