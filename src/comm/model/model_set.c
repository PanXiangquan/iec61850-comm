/* model.c：无符号、UTF-8 与八位位组写入。 */
int iec_node_get_int128(const IecNode *node, uint8_t be[16]) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || !be || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len != 128) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->sub_on) memcpy(be, node->sub_i128, 16);
  else if (node->is_setting && node->sg_i128) memcpy(be, node->sg_i128[sg_idx(node)], 16);
  else if (node->is_setting) memcpy(be, node->i128, 16);
  else memcpy(be, node->i128, 16);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 写无符号整数。定值进当前激活组。 */
int iec_node_set_uint(IecNode *node, uint32_t value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_UINT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (!iec_uint_fits(value, node->bit_len)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  node->u32 = value;
  if (node->bit_len == 64) node->u64 = value;
  if (node->bit_len == 128) iec_u128_from_u64(node->u128, value);
  if (node->is_setting && node->sg_u32) node->sg_u32[sg_idx(node)] = value;
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读无符号整数叶子。 */
int iec_node_get_uint(const IecNode *node, uint32_t *value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || !value || node->kind != IEC_KIND_UINT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len == 64) {
    uint64_t v = node->sub_on ? node->sub_u64 : node->u64;
    if (v > 0xffffffffu) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
    *value = (uint32_t)v;
    { iec_model_unlock(node ? node->owner : NULL); return IEC_OK; }
  }
  if (node->bit_len == 128) {
    uint64_t v = 0;
    const uint8_t *src = node->sub_on ? node->sub_u128 : node->u128;
    if (iec_u128_to_u64(src, &v) != 0 || v > 0xffffffffu) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
    *value = (uint32_t)v;
    { iec_model_unlock(node ? node->owner : NULL); return IEC_OK; }
  }
  if (node->sub_on) *value = node->sub_u32;
  else if (node->is_setting && node->sg_u32) *value = node->sg_u32[sg_idx(node)];
  else *value = node->u32;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* INT64U。非 64 位叶子时，值必须落在 uint32 范围内。 */
int iec_node_set_uint64(IecNode *node, uint64_t value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_UINT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  if (node->bit_len == 64) {
    node->u64 = value;
    node->u32 = (uint32_t)value;
    if (node->is_setting && node->sg_u64) node->sg_u64[sg_idx(node)] = value;
  } else if (node->bit_len == 128) {
    iec_u128_from_u64(node->u128, value);
    node->u64 = value;
    node->u32 = (uint32_t)value;
  } else {
    if (!iec_uint_fits(value, node->bit_len)) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
    node->u32 = (uint32_t)value;
    if (node->is_setting && node->sg_u32) node->sg_u32[sg_idx(node)] = node->u32;
  }
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读 64 位无符号整数叶子。 */
int iec_node_get_uint64(const IecNode *node, uint64_t *value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || !value || node->kind != IEC_KIND_UINT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len == 64) {
    if (node->sub_on) *value = node->sub_u64;
    else if (node->is_setting && node->sg_u64) *value = node->sg_u64[sg_idx(node)];
    else *value = node->u64; /* 过程值和当前定值组都读 u64 */
  } else if (node->bit_len == 128) {
    const uint8_t *src = node->sub_on ? node->sub_u128 : node->u128;
    if (iec_u128_to_u64(src, value) != 0) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
  } else if (node->sub_on) {
    *value = node->sub_u32;
  } else if (node->is_setting && node->sg_u32) {
    *value = node->sg_u32[sg_idx(node)];
  } else {
    *value = node->u32;
  }
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 写 INT128U 叶子；be 为 16 字节无符号大端。 */
int iec_node_set_uint128(IecNode *node, const uint8_t be[16]) {
  iec_model_lock(node ? node->owner : NULL);

  uint64_t v64 = 0;
  if (!node || !be || node->kind != IEC_KIND_UINT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len != 128) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  memcpy(node->u128, be, 16);
  if (iec_u128_to_u64(be, &v64) == 0) {
    node->u64 = v64;
    node->u32 = (uint32_t)v64;
  }
  if (node->is_setting && node->sg_u128) memcpy(node->sg_u128[sg_idx(node)], be, 16);
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE。 */
int iec_node_get_uint128(const IecNode *node, uint8_t be[16]) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || !be || node->kind != IEC_KIND_UINT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len != 128) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->sub_on) memcpy(be, node->sub_u128, 16);
  else if (node->is_setting && node->sg_u128) memcpy(be, node->sg_u128[sg_idx(node)], 16);
  else if (node->is_setting) memcpy(be, node->u128, 16);
  else memcpy(be, node->u128, 16);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 写浮点并通知变化。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_set_float(IecNode *node, float value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_FLOAT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  node->f = value;
  if (node->is_setting && node->sg_f) node->sg_f[sg_idx(node)] = value;
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读浮点。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_get_float(const IecNode *node, float *value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || !value || node->kind != IEC_KIND_FLOAT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  *value = effective_f(node);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* FLOAT64。非 64 位叶子时按 float 存。 */
int iec_node_set_double(IecNode *node, double value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_FLOAT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  node->d = value;
  node->f = (float)value;
  if (node->bit_len != 64) node->bit_len = 64;
  if (node->is_setting && node->sg_d) node->sg_d[sg_idx(node)] = value;
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读 FLOAT64 叶子。 */
int iec_node_get_double(const IecNode *node, double *value) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || !value || node->kind != IEC_KIND_FLOAT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len == 64) {
    if (node->sub_on) *value = node->sub_d;
    else if (node->is_setting && node->sg_d) *value = node->sg_d[sg_idx(node)];
    else if (node->is_setting) *value = node->d;
    else *value = node->d;
  } else {
    *value = (double)effective_f(node);
  }
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 写位串并通知变化。
   node 数据节点；bits 位串；bit_len 位数。 */
int iec_node_set_bitstr(IecNode *node, uint32_t bits, int bit_len) {
  iec_model_lock(node ? node->owner : NULL);

  uint8_t raw[4];
  int rc;
  if (!node || node->kind != IEC_KIND_BITSTR) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (bit_len < 1 || bit_len > 32) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  /* SCL 已给出宽度时不许改（Tcmd/Check/Dbpos 为 2，品质为 13）。 */
  if (node->bit_len && bit_len != (int)node->bit_len) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  iec_bits_from_u32(raw, bits, bit_len);
  rc = iec_node_put_bits(node, raw, bit_len);
  if (rc != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return rc;
 }

  iec_stamp(node);
  iec_node_note_change(node->owner, node,
                       (node->name && strcmp(node->name, "q") == 0) ? IEC_TRG_QCHG : IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 写任意长度位串。bytes 的 bit0 在第一字节最高位。最长 8192 位。
   node 数据节点；bytes 位内容；bit_len 位数。 */
int iec_node_set_bitstr_bytes(IecNode *node, const uint8_t *bytes, int bit_len) {
  iec_model_lock(node ? node->owner : NULL);

  int rc;
  if (!node || node->kind != IEC_KIND_BITSTR) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (bit_len < 1 || bit_len > IEC_BITSTR_MAX) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (!bytes) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  if (node->bit_len && bit_len != (int)node->bit_len) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  rc = iec_node_put_bits(node, bytes, bit_len);
  if (rc != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return rc;
 }

  iec_stamp(node);
  iec_node_note_change(node->owner, node,
                       (node->name && strcmp(node->name, "q") == 0) ? IEC_TRG_QCHG : IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读位串和位数。
   node 数据节点；bits 位串；bit_len 位数。 */
int iec_node_get_bitstr(const IecNode *node, uint32_t *bits, int *bit_len) {
  iec_model_lock(node ? node->owner : NULL);

  const uint8_t *src;
  int bl = 0;
  if (!node || node->kind != IEC_KIND_BITSTR) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  src = iec_node_bit_src(node, &bl);
  if (bits) {
    if (src) *bits = iec_bits_to_u32(src, bl);
    else if (node->sub_on) *bits = node->sub_bits;
    else if (node->is_setting && node->sg_bits) *bits = node->sg_bits[sg_idx(node)];
    else *bits = node->bits;
  }
  if (bit_len) *bit_len = bl;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 读任意长度位串。dst/cap 装字节；bit_len 写出位数。dst 可空，只问位数。
   node 叶子；dst/cap 调用方缓冲；bit_len 位数。 */
int iec_node_get_bitstr_bytes(const IecNode *node, uint8_t *dst, size_t cap, int *bit_len) {
  iec_model_lock(node ? node->owner : NULL);

  const uint8_t *src;
  int bl = 0;
  int nb;
  uint8_t tmp[4];
  if (!node || node->kind != IEC_KIND_BITSTR) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  src = iec_node_bit_src(node, &bl);
  if (bit_len) *bit_len = bl;
  nb = iec_bit_nbytes(bl > 0 ? bl : 0);
  if (!dst) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_OK;
 }

  if (nb < 1) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_OK;
 }

  if ((size_t)nb > cap) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  if (src) memcpy(dst, src, (size_t)nb);
  else {
    uint32_t bits = 0;
    iec_node_get_bitstr(node, &bits, NULL);
    iec_bits_from_u32(tmp, bits, bl > 32 ? 32 : bl);
    memcpy(dst, tmp, (size_t)nb > 4 ? 4 : (size_t)nb);
    if (nb > 4) memset(dst + 4, 0, (size_t)nb - 4);
  }
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 把可见字符串复制进模型 arena，随模型释放。
   node 数据节点；text 可见字符串。 */
int iec_node_set_vis(IecNode *node, const char *text) {
  iec_model_lock(node ? node->owner : NULL);

  char *copy;
  size_t n;
  if (!node || (node->kind != IEC_KIND_VIS && node->kind != IEC_KIND_UTF8)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  n = text ? strlen(text) : 0;
  if ((int)n > iec_vis_cap(node)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  if (!node->owner) {
    node->vis = (char *)(text ? text : "");
    if (node->is_setting && node->sg_vis) node->sg_vis[sg_idx(node)] = node->vis;
    { iec_model_unlock(node ? node->owner : NULL); return IEC_OK; }
  }
  copy = iec_arena_str(node->owner, text ? text : "");
  if (!copy) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  node->vis = copy;
  if (node->is_setting && node->sg_vis) node->sg_vis[sg_idx(node)] = node->vis;
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 返回可见字符串指针。
   node 数据节点。 */
const char *iec_node_vis(const IecNode *node) {
  const char *s;
  iec_model_lock(node ? node->owner : NULL);
  if (!node || (node->kind != IEC_KIND_VIS && node->kind != IEC_KIND_UTF8)) {
    iec_model_unlock(node ? node->owner : NULL);
    return NULL;
  }
  s = effective_vis(node);
  iec_model_unlock(node ? node->owner : NULL);
  return s;
}

/* 只写 Unicode255 叶子。 */
int iec_node_set_utf8(IecNode *node, const char *text) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_UTF8) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  {
    iec_model_unlock(node ? node->owner : NULL);
    return iec_node_set_vis(node, text);
  }

}

/* 读 Unicode255 到调用方缓冲。 */
int iec_node_get_utf8(const IecNode *node, char *dst, size_t cap) {
  iec_model_lock(node ? node->owner : NULL);

  const char *s;
  if (!node || node->kind != IEC_KIND_UTF8 || !dst || cap == 0) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  s = effective_vis(node);
  if (!s) s = "";
  if (strlen(s) >= cap) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  memcpy(dst, s, strlen(s) + 1);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 写八位组。缓冲从模型 arena 分配，模型销毁时释放。
   node 叶子；data/n 内容。 */
int iec_node_set_octet(IecNode *node, const uint8_t *data, size_t n) {
  iec_model_lock(node ? node->owner : NULL);

  int max;
  if (!node || node->kind != IEC_KIND_OCTET) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (n && !data) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  if (sg_write_ready(node) != IEC_OK) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_NOMEM;
 }

  max = iec_oct_cap(node);
  if (max > 0 && n > (size_t)max) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (n > 65535) n = 65535;
  if (!node->oct || node->oct_len < n) {
    if (!node->owner) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_STATE; }
    node->oct = (uint8_t *)iec_arena_alloc(node->owner, n ? n : 1);
    if (!node->oct) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_NOMEM; }
    node->oct_len = (uint16_t)(n ? n : 1);
  }
  if (n) memcpy(node->oct, data, n);
  if (n < node->oct_len) memset(node->oct + n, 0, node->oct_len - n);
  if (node->is_setting && node->sg_oct && node->sg_oct_len) {
    node->sg_oct[sg_idx(node)] = node->oct;
    node->sg_oct_len[sg_idx(node)] = (uint16_t)n;
  }
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

