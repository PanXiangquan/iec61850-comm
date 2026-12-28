/* sv.c：SvCB 的 MMS 读写与设置。 */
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
  iec_model_lock(model);

  IecSvCb *s = sv_mut(model, index);
  if (!s || !rate || rate > 0xFFFFu) { iec_model_unlock(model); return IEC_ERR_ARG; } /* 采样率不能是 0 */
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  if (s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_sv_seen, model->set_sv_rate, s->sv_ena)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SMVSettings smpRate */
  if (s->smp_rate != (uint16_t)rate) {
    s->smp_rate = (uint16_t)rate;
    s->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 svID。空串失败。 */
int iec_sv_set_id(IecModel *model, int index, const char *svid) {
  iec_model_lock(model);

  IecSvCb *s = sv_mut(model, index);
  if (!s || !svid || !svid[0]) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  if (strlen(svid) > 129 || !iec_vis_charset_ok((const uint8_t *)svid, strlen(svid))) { iec_model_unlock(model); return IEC_ERR_ARG; } /* tMessageID */
  if (s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_sv_seen, model->set_sv_id, s->sv_ena)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SMVSettings svID */
  if (strcmp(s->sv_id, svid) != 0) {
    if (svid_taken(model, s, svid)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* 多个 SvCB 的 svID 必须不同 */
    if (iec_copy_str_fit(s->sv_id, sizeof(s->sv_id), svid) != 0) { iec_model_unlock(model); return IEC_ERR_ARG; }
    s->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 SmpMod。只能 0/1/2。Ed1 没有这项。 */
int iec_sv_set_smp_mod(IecModel *model, int index, uint32_t mod) {
  iec_model_lock(model);

  IecSvCb *s = sv_mut(model, index);
  if (!s || mod > 2u) { iec_model_unlock(model); return IEC_ERR_ARG; } /* SmpMod 只能 0/1/2 */
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_SV_SMPMOD)) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (s->smp_mod != (uint16_t)mod) {
    s->smp_mod = (uint16_t)mod;
    s->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧写 SmpSynch。只能 0/1/2。 */
int iec_sv_set_smp_synch(IecModel *model, int index, uint32_t synch) {
  iec_model_lock(model);

  IecSvCb *s = sv_mut(model, index);
  if (!s || synch > 2u) { iec_model_unlock(model); return IEC_ERR_ARG; } /* SmpSynch 只能 0/1/2 */
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  if (s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (s->smp_synch != (uint8_t)synch) {
    s->smp_synch = (uint8_t)synch;
    s->conf_rev++;
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧改 DatSet。空串解绑。 */
int iec_sv_set_datset(IecModel *model, int index, const char *datset) {
  iec_model_lock(model);

  IecSvCb *s = sv_mut(model, index);
  if (!s) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  if (s->sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (iec_cbset_locked(model->set_sv_seen, model->set_sv_ds, s->sv_ena)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SMVSettings datSet */
  if (iec_cb_bind_datset(model, s->ld, s->ln, datset, &s->ds, &s->conf_rev) != 0) { iec_model_unlock(model); return IEC_ERR_NOT_FOUND; }
  iec_model_unlock(model); return IEC_OK;
}

/* 装置侧预留 USVCB。MSVCB 没有 Resv。 */
int iec_sv_reserve(IecModel *model, int index, int on, uint32_t client_id) {
  iec_model_lock(model);

  IecSvCb *s = sv_mut(model, index);
  if (!s) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  if (!s->uni) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (s->sv_ena && !on) { iec_model_unlock(model); return IEC_ERR_STATE; }
  s->resv = on ? 1 : 0;
  s->resv_owner = on ? (client_id ? client_id : 1) : 0;
  iec_model_unlock(model); return IEC_OK;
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
