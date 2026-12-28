/* goose.c：GoCB 的 MMS 读写。 */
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

