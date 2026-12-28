/* control.c：定值组读取与组号。 */
/* 读激活组的值。
   model 模型句柄；ref 对象引用 domain/LN.DO；value 写入值或读出地址。 */
int iec_sg_get_bool(const IecModel *model, const char *ref, int *value) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  if (!model || !value) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  *value = setting_value(n);
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组整数定值。 */
int iec_sg_get_int(const IecModel *model, const char *ref, int32_t *value) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  if (!model || !value) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  g = iec_sg_index(n, 0);
  *value = (n->is_setting && n->sg_i32) ? n->sg_i32[g] : n->i32;
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组浮点定值。 */
int iec_sg_get_float(const IecModel *model, const char *ref, float *value) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  if (!model || !value) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  g = iec_sg_index(n, 0);
  *value = (n->is_setting && n->sg_f) ? n->sg_f[g] : n->f;
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组无符号定值。 */
int iec_sg_get_uint(const IecModel *model, const char *ref, uint32_t *value) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  if (!model || !value) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  g = iec_sg_index(n, 0);
  *value = (n->is_setting && n->sg_u32) ? n->sg_u32[g] : n->u32;
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组 INT64 定值。 */
int iec_sg_get_int64(const IecModel *model, const char *ref, int64_t *value) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  if (!model || !value) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  g = iec_sg_index(n, 0);
  if (n->bit_len == 64) *value = (n->is_setting && n->sg_i64) ? n->sg_i64[g] : n->i64;
  else *value = (n->is_setting && n->sg_i32) ? n->sg_i32[g] : n->i32;
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组 INT64U 定值。 */
int iec_sg_get_uint64(const IecModel *model, const char *ref, uint64_t *value) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  if (!model || !value) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  g = iec_sg_index(n, 0);
  if (n->bit_len == 64) *value = (n->is_setting && n->sg_u64) ? n->sg_u64[g] : n->u64;
  else *value = (n->is_setting && n->sg_u32) ? n->sg_u32[g] : n->u32;
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组 FLOAT64 定值。 */
int iec_sg_get_double(const IecModel *model, const char *ref, double *value) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  if (!model || !value) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  g = iec_sg_index(n, 0);
  if (n->bit_len == 64) *value = (n->is_setting && n->sg_d) ? n->sg_d[g] : n->d;
  else *value = (n->is_setting && n->sg_f) ? (double)n->sg_f[g] : (double)n->f;
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组可见字符串定值。 */
int iec_sg_get_vis(const IecModel *model, const char *ref, char *dst, size_t cap) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  const char *s;
  if (!model || !dst || cap == 0) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  g = iec_sg_index(n, 0);
  s = (n->is_setting && n->sg_vis) ? n->sg_vis[g] : n->vis;
  if (!s) s = "";
  if (iec_copy_str_fit(dst, cap, s) != 0) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组 Unicode 定值。 */
int iec_sg_get_utf8(const IecModel *model, const char *ref, char *dst, size_t cap) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  const char *s;
  if (!model || !dst || cap == 0) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_UTF8) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_TYPE;
 }

  g = iec_sg_index(n, 0);
  s = (n->is_setting && n->sg_vis) ? n->sg_vis[g] : n->vis;
  if (!s) s = "";
  if (iec_copy_str_fit(dst, cap, s) != 0) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组时间定值。 */
int iec_sg_get_utc(const IecModel *model, const char *ref, uint8_t utc[8]) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  if (!model || !utc) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_UTC && n->kind != IEC_KIND_BTIME) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_TYPE;
 }

  g = iec_sg_index(n, 0);
  memcpy(utc, (n->is_setting && n->sg_utc) ? n->sg_utc[g] : n->utc, 8);
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组 INT128 定值。 */
int iec_sg_get_int128(const IecModel *model, const char *ref, uint8_t be[16]) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  if (!model || !be) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_INT && n->kind != IEC_KIND_ENUM) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_TYPE;
 }

  if (n->bit_len != 128) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_TYPE;
 }

  g = iec_sg_index(n, 0);
  memcpy(be, (n->is_setting && n->sg_i128) ? n->sg_i128[g] : n->i128, 16);
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组 INT128U 定值。 */
int iec_sg_get_uint128(const IecModel *model, const char *ref, uint8_t be[16]) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  if (!model || !be) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_UINT) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_TYPE;
 }

  if (n->bit_len != 128) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_TYPE;
 }

  g = iec_sg_index(n, 0);
  memcpy(be, (n->is_setting && n->sg_u128) ? n->sg_u128[g] : n->u128, 16);
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组位串定值。 */
int iec_sg_get_bitstr(const IecModel *model, const char *ref, uint32_t *bits, int *bit_len) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  if (!model || !bits) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_BITSTR) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_TYPE;
 }

  g = iec_sg_index(n, 0);
  if (n->is_setting && n->sg_bitb && g >= 0 && g < n->sg_n && n->sg_bitb[g])
    *bits = iec_bits_to_u32(n->sg_bitb[g], n->bit_len);
  else *bits = (n->is_setting && n->sg_bits) ? n->sg_bits[g] : n->bits;
  if (bit_len) *bit_len = n->bit_len;
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读当前激活组的任意长度位串定值。dst 可空，只问位数。
   model 模型句柄；ref 对象引用；dst/cap 调用方缓冲；bit_len 位数。 */
int iec_sg_get_bitstr_bytes(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, int *bit_len) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  int bl;
  int nb;
  const uint8_t *src = NULL;
  uint8_t tmp[4];
  if (!model) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_BITSTR) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_TYPE;
 }

  g = iec_sg_index(n, 0);
  bl = (int)n->bit_len;
  if (n->is_setting && n->sg_bitb && g >= 0 && g < n->sg_n) src = n->sg_bitb[g];
  if (!src) src = n->bitb;
  if (bit_len) *bit_len = bl;
  nb = iec_bit_nbytes(bl);
  if (!dst) {
   iec_model_unlock((IecModel *)model);
   return IEC_OK;
 }

  if (nb < 1) {
   iec_model_unlock((IecModel *)model);
   return IEC_OK;
 }

  if ((size_t)nb > cap) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (src) memcpy(dst, src, (size_t)nb);
  else {
    uint32_t bits = (n->is_setting && n->sg_bits) ? n->sg_bits[g] : n->bits;
    iec_bits_from_u32(tmp, bits, bl > 32 ? 32 : bl);
    memcpy(dst, tmp, (size_t)nb > 4 ? 4 : (size_t)nb);
    if (nb > 4) memset(dst + 4, 0, (size_t)nb - 4);
  }
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读激活组八位组定值。 */
int iec_sg_get_octet(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, size_t *out_n) {
  iec_model_lock((IecModel *)model);

  IecNode *n;
  int g;
  const uint8_t *src;
  size_t nlen;
  if (!model) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (sg_read_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_OCTET) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_TYPE;
 }

  g = iec_sg_index(n, 0);
  if (n->is_setting && n->sg_oct && n->sg_oct_len) {
    src = n->sg_oct[g];
    nlen = n->sg_oct_len[g];
  } else {
    src = n->oct;
    nlen = n->oct ? n->oct_len : 0;
  }
  if (out_n) *out_n = nlen;
  if (nlen && dst && src) {
    if (nlen > cap) nlen = cap;
    memcpy(dst, src, nlen);
  }
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 当前激活组号。 */
int iec_sg_active(const IecModel *model) {
  iec_model_lock((IecModel *)model);

  if (!model || !(model->svc & IEC_SVC_GETCB)) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }
 /* SCL Services 没开 GetCBValues */
  {
    iec_model_unlock((IecModel *)model);
    return model->act_sg;
  }

}

/* 当前编辑组号。0 表示没有选择编辑组（EditSG=0）。 */
int iec_sg_edit(const IecModel *model) {
  iec_model_lock((IecModel *)model);

  if (!model || !(model->svc & IEC_SVC_GETCB)) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }
 /* SCL Services 没开 GetCBValues */
  {
    iec_model_unlock((IecModel *)model);
    return model->edit_sg;
  }

}

/* 定值组个数 NumOfSG。空模型缺省为 1；装 SCL 后以 SettingControl 为准。 */
int iec_sg_count(const IecModel *model) {
  iec_model_lock((IecModel *)model);

  if (!model || !(model->svc & IEC_SVC_GETCB)) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }
 /* SCL Services 没开 GetCBValues */
  {
    iec_model_unlock((IecModel *)model);
    return model->num_sg;
  }

}

