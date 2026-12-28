/* control.c：定值组预留与 MMS。 */
/* 最近一次切换激活组的 UTC（SGCB.LActTm）。未切换过则全 0。 */
int iec_sg_last_act(const IecModel *model, uint8_t utc[8]) {
  iec_model_lock((IecModel *)model);

  if (!model || !utc) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (!(model->svc & IEC_SVC_GETCB)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开 GetCBValues */
  memcpy(utc, model->sg_time, 8);
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* SGCB.ResvTms 剩余秒。 */
static int32_t sg_resv_left(const IecModel *model) {
  uint32_t now;
  if (!model || !model->sg_resv_until) return 0;
  now = model->now_ms ? model->now_ms : iec_mono_ms();
  if (model->sg_resv_until <= now) return 0;
  return (int32_t)((model->sg_resv_until - now + 999u) / 1000u);
}

/* Ed2.1 起预留定值组控制块。seconds<=0 释放。 */
int iec_sg_reserve(IecModel *model, int32_t seconds, uint32_t client_id) {
  iec_model_lock(model);

  uint32_t now;
  if (!model) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  if (!(model->svc & IEC_SVC_SG)) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组 */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_SGCB_RESVTMS)) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (seconds <= 0) {
    model->sg_resv_until = 0;
    model->sg_resv_owner = 0;
    { iec_model_unlock(model); return IEC_OK; }
  }
  if (seconds > (int32_t)(0xFFFFFFFFu / 1000u)) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }
 /* 秒数换成毫秒不能溢出 */
  now = model->now_ms ? model->now_ms : iec_mono_ms();
  model->now_ms = now;
  model->sg_resv_until = now + (uint32_t)seconds * 1000u;
  model->sg_resv_owner = client_id ? client_id : 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 读 SGCB.ResvTms 剩余秒。 */
int iec_sg_resv_tms(const IecModel *model) {
  iec_model_lock((IecModel *)model);

  if (!model) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }

  if (!(model->svc & IEC_SVC_GETCB)) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }
 /* SCL Services 没开 GetCBValues */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_SGCB_RESVTMS)) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }

  {
    iec_model_unlock((IecModel *)model);
    return (int)sg_resv_left(model);
  }

}

/* 装置侧读定值组控制块当前各属性。ResvTms 从 Ed2.1 起；CnfEdit 读恒为 0。 */
int iec_sgcb_info(const IecModel *model, IecSgCbInfo *info) {
  if (!model || !info) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETCB)) return IEC_ERR_STATE; /* SCL Services 没开 GetCBValues */
  memset(info, 0, sizeof(*info));
  info->num = (uint32_t)model->num_sg;
  info->act = (uint32_t)model->act_sg;
  info->edit = (uint32_t)model->edit_sg;
  memcpy(info->lact_tm, model->sg_time, 8);
  info->cnf_edit = 0;
  if (iec_edition_has(iec_model_edition(model), IEC_FEAT_SGCB_RESVTMS)) info->resv_tms = sg_resv_left(model);
  return IEC_OK;
}

/* 预留 SGCB 的客户端编号。未预留或已到期为 0。 */
int iec_sg_resv_owner(const IecModel *model) {
  iec_model_lock((IecModel *)model);

  if (!model) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }

  if (!(model->svc & IEC_SVC_GETCB)) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }
 /* SCL Services 没开 GetCBValues */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_SGCB_RESVTMS)) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }

  if (sg_resv_left(model) <= 0) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }

  {
    iec_model_unlock((IecModel *)model);
    return (int)model->sg_resv_owner;
  }

}
/* 别的客户端正预留 SGCB 时返回 1。装置侧 client_id 0 不拦。
   model 模型；client_id 客户端编号。 */
static int sg_resv_other(const IecModel *model, uint32_t client_id) {
  int owner = iec_sg_resv_owner(model);
  if (!owner || !client_id) return 0;
  return (uint32_t)owner != client_id;
}

/* 取出一个整数。无符号和有符号都接受。
   p 当前缓冲；n 长度或个数；v 写入值。 */
static int take_sg_int(const uint8_t *p, size_t n, int32_t *v) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86)) return -1;
  if (rd.off != rd.n) return -1; /* Data 后面不能剩半截 */
  return iec_rd_int(val, l, v);
}


/* 读写定值组控制块。引用不是 LN$SP$SGCB$属性 时返回 1。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；encoded；mms_err。 */
int iec_sg_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
               IecBuf *encoded, int *mms_err, uint32_t client_id) {
  iec_model_lock(model);

  const char *mark;
  const char *attr;
  int32_t v = 0;
  char tok[16];
  if (!model || !item) {
   iec_model_unlock(model);
   return 1;
 }

  {
    uint32_t now = model->now_ms ? model->now_ms : iec_mono_ms();
    if (model->sg_resv_until && now >= model->sg_resv_until) {
      model->sg_resv_until = 0;
      model->sg_resv_owner = 0;
    }
  }
  snprintf(tok, sizeof(tok), "$%s$SGCB$", iec_fc_name(IEC_FC_SP));
  mark = strstr(item, tok);
  if (!mark || !mark[strlen(tok)]) {
   iec_model_unlock(model);
   return 1;
 }

  attr = mark + strlen(tok);
  if (strcmp(attr, "NumOfSG") == 0) {
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      { iec_model_unlock(model); return -1; }
    }
    if (encoded) iec_buf_uint(encoded, 0x86, (uint32_t)model->num_sg);
    { iec_model_unlock(model); return 0; }
  }
  if (strcmp(attr, "ActSG") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_uint(encoded, 0x86, (uint32_t)model->act_sg);
      { iec_model_unlock(model); return 0; }
    }
    if (sg_resv_other(model, client_id)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      { iec_model_unlock(model); return -1; } /* 别的客户端预留了 SGCB，不能切激活组 */
    }
    if (take_sg_int(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      { iec_model_unlock(model); return -1; }
    }
    if (iec_sg_select_active(model, (int)v) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_VALUE;
      { iec_model_unlock(model); return -1; }
    }
    iec_time_now(model->sg_time);
    { iec_model_unlock(model); return 0; }
  }
  if (strcmp(attr, "EditSG") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_uint(encoded, 0x86, (uint32_t)model->edit_sg);
      { iec_model_unlock(model); return 0; }
    }
    if (sg_resv_other(model, client_id)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      { iec_model_unlock(model); return -1; } /* 别的客户端预留了 SGCB，不能选编辑组 */
    }
    if (take_sg_int(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      { iec_model_unlock(model); return -1; }
    }
    if (iec_sg_select_edit(model, (int)v) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_VALUE;
      { iec_model_unlock(model); return -1; }
    }
    model->sg_edit_owner = v ? client_id : 0; /* 记下是谁在编辑，关联断开时清掉 */
    if (model->sg_resv_until && client_id) model->sg_resv_owner = client_id; /* 预留记到当前主站 */
    { iec_model_unlock(model); return 0; }
  }
  if (strcmp(attr, "CnfEdit") == 0) {
    int on = 0;
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, 0);
      { iec_model_unlock(model); return 0; }
    }
    if (iec_mms_bool(data, data_n, &on) != 0 || !on) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      { iec_model_unlock(model); return -1; }
    }
    if (sg_resv_other(model, client_id)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      { iec_model_unlock(model); return -1; } /* 别的客户端预留了 SGCB，不能确认编辑 */
    }
    if (iec_sg_confirm(model) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      { iec_model_unlock(model); return -1; }
    }
    { iec_model_unlock(model); return 0; }
  }
  if (strcmp(attr, "LActTm") == 0) {
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      { iec_model_unlock(model); return -1; }
    }
    if (encoded) iec_buf_utc(encoded, 0x91, model->sg_time);
    { iec_model_unlock(model); return 0; }
  }
  if (strcmp(attr, "ResvTms") == 0) {
    int32_t left = 0;
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_SGCB_RESVTMS)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      { iec_model_unlock(model); return -1; }
    }
    if (!is_write) {
      left = sg_resv_left(model);
      if (encoded) iec_buf_int(encoded, 0x85, left);
      { iec_model_unlock(model); return 0; }
    }
    if (take_sg_int(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      { iec_model_unlock(model); return -1; }
    }
    if (sg_resv_other(model, client_id)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      { iec_model_unlock(model); return -1; } /* 别的客户端预留了 SGCB，不能改 ResvTms */
    }
    if (model->svc_seen && !model->sg_edit_resv && !model->sg_conf_resv) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED; /* SGEdit/ConfSG 都没开 resvTms */
      { iec_model_unlock(model); return -1; }
    }
    if (iec_sg_reserve(model, v, client_id) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      { iec_model_unlock(model); return -1; }
    }
    { iec_model_unlock(model); return 0; }
  }
  if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
  {
    iec_model_unlock(model);
    return -1;
  }

}
