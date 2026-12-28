/* goose.c：发布侧控制块设置。 */
/* 取 GoCB。空指针或越界返回 NULL。 */
static IecGse *gse_mut(IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return NULL;
  return &model->gses[index];
}

/* 装置侧写 MinTime。正在发布时不能改。 */
int iec_goose_set_min_ms(IecModel *model, int index, uint32_t ms) {
  iec_model_lock(model);

  IecGse *g = gse_mut(model, index);
  if (!g || !ms || (g->t0_ms && ms > g->t0_ms)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* MinTime 不能是 0，也不能大于 MaxTime */
  if (!(model->svc & IEC_SVC_GOOSE)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开 GOOSE */
  if (g->go_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  gocb_cfg(g, g->t1_ms != ms);
  g->t1_ms = ms;
  g->interval = ms;
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 MaxTime。正在发布时不能改。 */
int iec_goose_set_max_ms(IecModel *model, int index, uint32_t ms) {
  iec_model_lock(model);

  IecGse *g = gse_mut(model, index);
  if (!g || !ms || (g->t1_ms && ms < g->t1_ms)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* MaxTime 不能是 0，也不能小于 MinTime */
  if (!(model->svc & IEC_SVC_GOOSE)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开 GOOSE */
  if (g->go_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  gocb_cfg(g, g->t0_ms != ms);
  g->t0_ms = ms;
  {
    uint64_t tal = (uint64_t)ms * 2ull;
    g->tal_ms = tal > 0xffffffffull ? 0xffffffffu : (uint32_t)tal;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 GoID。空串失败。 */
int iec_goose_set_id(IecModel *model, int index, const char *goid) {
  iec_model_lock(model);

  IecGse *g = gse_mut(model, index);
  size_t n;
  if (!g || !goid || !goid[0]) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_GOOSE)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开 GOOSE */
  if (g->go_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_gse_seen, model->set_go_id, g->go_ena)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* GSESettings appID */
  n = strlen(goid);
  if (n > 129 || !iec_vis_charset_ok((const uint8_t *)goid, n)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* tMessageID */
  if (strcmp(g->go_id, goid) != 0) {
    if (goid_taken(model, g, goid)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* 多个 GoCB 的 GoID 必须不同 */
    memcpy(g->go_id, goid, n);
    g->go_id[n] = 0;
    gocb_cfg(g, 1);
  }
  iec_model_unlock(model); return IEC_OK;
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
  iec_model_lock(model);

  IecGse *g = gse_mut(model, index);
  if (!g) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_GOOSE)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开 GOOSE */
  if (g->go_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_gse_seen, model->set_go_ds, g->go_ena)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* GSESettings datSet */
  if (iec_cb_bind_datset(model, g->ld, g->ln, datset, &g->ds, &g->conf_rev) != 0) { iec_model_unlock(model); return IEC_ERR_NOT_FOUND; }
  g->nds_com = g->ds ? 0 : 1;
  iec_model_unlock(model); return IEC_OK;
}
