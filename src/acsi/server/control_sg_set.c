/* control.c：定值组写入与确认。 */
/* 查找定值节点。
   model 模型句柄；ref 对象引用 domain/LN.DO。 */
static IecNode *sg_node(IecModel *model, const char *ref) {
  IecNode *n = iec_model_find(model, ref);
  if (!n || !n->is_setting) return NULL;
  return n;
}

/* 编辑组已选，且 Services 开了定值编辑。 */
static int sg_edit_ready(IecModel *model) {
  if (!model || model->edit_sg < 1) return IEC_ERR_STATE;
  if (!(model->svc & IEC_SVC_SG) || !(model->svc & IEC_SVC_SGEDIT)) return IEC_ERR_STATE;
  return IEC_OK;
}

/* 读激活组定值要 SettingGroups 和 ReadWrite。没写 Services 时开放。 */
static int sg_read_off(const IecModel *model) {
  return !model || !(model->svc & IEC_SVC_SG) || !(model->svc & IEC_SVC_RW);
}

/* 写入编辑缓冲。确认之前不进定值组。
   model 模型句柄；ref 对象引用 domain/LN.DO；value 写入值或读出地址。 */
int iec_sg_set_bool(IecModel *model, const char *ref, int value) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_BOOL) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  n->se_bool = value ? 1 : 0;
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写编辑组整数定值。 */
int iec_sg_set_int(IecModel *model, const char *ref, int32_t value) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_INT && n->kind != IEC_KIND_ENUM) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  n->se_i32 = value;
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写编辑组浮点定值。 */
int iec_sg_set_float(IecModel *model, const char *ref, float value) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_FLOAT) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  n->se_f = value;
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写编辑组可见字符串定值。 */
int iec_sg_set_vis(IecModel *model, const char *ref, const char *text) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_VIS) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if ((int)strlen(text ? text : "") > iec_vis_cap(n)) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  n->se_vis = (char *)iec_arena_str(model, text ? text : "");
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写编辑组无符号定值。 */
int iec_sg_set_uint(IecModel *model, const char *ref, uint32_t value) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_UINT) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  n->se_u32 = value;
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写入编辑缓冲的 INT64 定值。宽度不是 64 时须能装进该叶子。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；value 取代值。 */
int iec_sg_set_int64(IecModel *model, const char *ref, int64_t value) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_INT && n->kind != IEC_KIND_ENUM) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if (n->bit_len == 64) {
    n->se_i64 = value;
    n->se_i32 = (int32_t)value;
  } else {
    if (!iec_int_fits(value, n->bit_len)) { iec_model_unlock(model); return IEC_ERR_TYPE; }
    n->se_i32 = (int32_t)value;
    n->se_i64 = value;
  }
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写入编辑缓冲的 INT64U 定值。宽度不是 64 时须能装进该叶子。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；value 写入值。 */
int iec_sg_set_uint64(IecModel *model, const char *ref, uint64_t value) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_UINT) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if (n->bit_len == 64) {
    n->se_u64 = value;
    n->se_u32 = (uint32_t)value;
  } else {
    if (!iec_uint_fits(value, n->bit_len)) { iec_model_unlock(model); return IEC_ERR_TYPE; }
    n->se_u32 = (uint32_t)value;
    n->se_u64 = value;
  }
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写入编辑缓冲的 FLOAT64 定值。32 位叶子写入 se_f。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；value 写入值。 */
int iec_sg_set_double(IecModel *model, const char *ref, double value) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_FLOAT) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  n->se_d = value;
  n->se_f = (float)value;
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写入编辑缓冲的 Unicode255 定值。VisibleString 请用 iec_sg_set_vis。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；text UTF-8。 */
int iec_sg_set_utf8(IecModel *model, const char *ref, const char *text) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_UTF8) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if ((int)strlen(text ? text : "") > iec_vis_cap(n)) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  n->se_vis = (char *)iec_arena_str(model, text ? text : "");
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写入编辑缓冲的 Timestamp / EntryTime 定值。内部 8 字节同 iec_time_from_unix。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；utc 8 字节。 */
int iec_sg_set_utc(IecModel *model, const char *ref, const uint8_t utc[8]) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_UTC && n->kind != IEC_KIND_BTIME) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if (!utc) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  memcpy(n->se_utc, utc, 8);
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写入编辑缓冲的八位组定值。长度不能超过 SCL OctetN。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；data/n 内容。 */
int iec_sg_set_octet(IecModel *model, const char *ref, const uint8_t *data, size_t n) {
  iec_model_lock(model);

  IecNode *nd = sg_node(model, ref);
  uint8_t *copy;
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!nd) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (nd->kind != IEC_KIND_OCTET) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if (n && !data) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  if (nd->oct_len && n > nd->oct_len) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  copy = (uint8_t *)iec_arena_alloc(model, n ? n : 1);
  if (!copy) {
   iec_model_unlock(model);
   return IEC_ERR_NOMEM;
 }

  if (n) memcpy(copy, data, n);
  nd->se_oct = copy;
  nd->se_oct_len = (uint16_t)n;
  nd->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写入编辑缓冲的 INT128 定值。be 为 16 字节大端补码。非 128 位叶子拒绝。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；be 大端补码。 */
int iec_sg_set_int128(IecModel *model, const char *ref, const uint8_t be[16]) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  int64_t v64 = 0;
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_INT && n->kind != IEC_KIND_ENUM) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if (n->bit_len != 128) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if (!be) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  memcpy(n->se_i128, be, 16);
  if (iec_i128_to_i64(be, &v64) == 0) {
    n->se_i64 = v64;
    n->se_i32 = (int32_t)v64;
  }
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写入编辑缓冲的 INT128U 定值。be 为 16 字节无符号大端。非 128 位叶子拒绝。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；be 无符号大端。 */
int iec_sg_set_uint128(IecModel *model, const char *ref, const uint8_t be[16]) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  uint64_t v64 = 0;
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_UINT) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if (n->bit_len != 128) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if (!be) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  memcpy(n->se_u128, be, 16);
  if (iec_u128_to_u64(be, &v64) == 0) {
    n->se_u64 = v64;
    n->se_u32 = (uint32_t)v64;
  }
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 写入编辑缓冲的位串定值。bit_len 须与 SCL 宽度一致（Check/Dbpos 为 2）。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；bits 位串；bit_len 位数。 */
int iec_sg_set_bitstr(IecModel *model, const char *ref, uint32_t bits, int bit_len) {
  iec_model_lock(model);

  uint8_t raw[4];
  if (bit_len < 1 || bit_len > 32) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  iec_bits_from_u32(raw, bits, bit_len);
  {
    iec_model_unlock(model);
    return iec_sg_set_bitstr_bytes(model, ref, raw, bit_len);
  }

}

/* 写入编辑缓冲的任意长度位串定值。bytes 的 bit0 在第一字节最高位。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；bytes 位内容；bit_len 位数。 */
int iec_sg_set_bitstr_bytes(IecModel *model, const char *ref, const uint8_t *bytes, int bit_len) {
  iec_model_lock(model);

  IecNode *n = sg_node(model, ref);
  int nb;
  uint8_t *p;
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  if (!n) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  if (n->kind != IEC_KIND_BITSTR) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if (bit_len < 1 || bit_len > IEC_BITSTR_MAX) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  if (!bytes) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  if (n->bit_len && bit_len != (int)n->bit_len) {
   iec_model_unlock(model);
   return IEC_ERR_TYPE;
 }

  nb = iec_bit_nbytes(bit_len);
  p = (uint8_t *)iec_arena_alloc(model, (size_t)nb);
  if (!p) {
   iec_model_unlock(model);
   return IEC_ERR_NOMEM;
 }

  memcpy(p, bytes, (size_t)nb);
  n->se_bitb = p;
  n->se_bits = iec_bits_to_u32(p, bit_len);
  if (!n->bit_len) n->bit_len = (uint16_t)bit_len;
  n->se_valid = 1;
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 把还没确认的编辑值抄进当前编辑组。
   n 长度或个数；g GOOSE 控制块。 */
static void confirm_nodes(IecNode *n, int g) {
  for (; n; n = n->next) {
    if (n->is_setting && n->se_valid && g >= 0 && n->sg_bool && g < n->sg_n) {
      n->sg_bool[g] = n->se_bool;
      n->sg_i32[g] = n->se_i32;
      n->sg_i64[g] = n->se_i64;
      memcpy(n->sg_i128[g], n->se_i128, 16);
      n->sg_u32[g] = n->se_u32;
      n->sg_u64[g] = n->se_u64;
      memcpy(n->sg_u128[g], n->se_u128, 16);
      n->sg_f[g] = n->se_f;
      n->sg_d[g] = n->se_d;
      n->sg_vis[g] = n->se_vis;
      memcpy(n->sg_utc[g], n->se_utc, 8);
      n->sg_oct[g] = n->se_oct;
      n->sg_oct_len[g] = n->se_oct_len;
      n->sg_bits[g] = n->se_bits;
      if (n->sg_bitb) n->sg_bitb[g] = n->se_bitb;
      n->se_valid = 0;
    }
    if (n->child) confirm_nodes(n->child, g);
  }
}

/* 确认编辑组。7-2 的 CnfEdit 只在这一步改组内的值。
   model 模型句柄。 */
int iec_sg_confirm(IecModel *model) {
  iec_model_lock(model);

  int i;
  int g;
  if (sg_edit_ready(model) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  g = model->edit_sg - 1;
  if (g < 0 || g >= model->num_sg) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  iec_sg_fit_model(model);
  for (i = 0; i < model->nld; i++) confirm_nodes(model->lds[i].lns, g);
  sg_trk(model, IEC_TRK_SG_CNF);
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

