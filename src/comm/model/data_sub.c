/* data.c：取代与叶子编码。 */
/* MMS Data 编解码、SBO、Oper 结构、取代。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 打开或关闭布尔取代。
   node 数据节点；enabled 非 0 使能；value 写入值或读出地址；quality 13 位品质。 */
/* 取代是否生效。空节点返回 0。 */
int iec_node_sub_on(const IecNode *node) {
  iec_model_lock(node ? node->owner : NULL);

  {
    iec_model_unlock(node ? node->owner : NULL);
    return node && node->sub_on ? 1 : 0;
  }

}

/* 读取代品质。未取代时仍返回上次写入的 subQ。 */
int iec_node_sub_quality(const IecNode *node, uint16_t *quality) {
  if (!node || !quality) return IEC_ERR_ARG;
  *quality = node->sub_q;
  return IEC_OK;
}

/* 用布尔值取代叶子；enabled 非 0 时 get 返回取代值。 */
int iec_node_substitute_bool(IecNode *node, int enabled, int value, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_BOOL) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  node->sub_on = enabled ? 1 : 0;
  node->sub_bool = value ? 1 : 0;
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭整数取代。 */
int iec_node_substitute_int(IecNode *node, int enabled, int32_t value, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (enabled && !iec_int_fits(value, node->bit_len)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  node->sub_on = enabled ? 1 : 0;
  node->sub_i32 = value;
  if (node->bit_len == 64) node->sub_i64 = value;
  if (node->bit_len == 128) iec_i128_from_i64(node->sub_i128, value);
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭浮点取代。 */
int iec_node_substitute_float(IecNode *node, int enabled, float value, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_FLOAT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  node->sub_on = enabled ? 1 : 0;
  node->sub_f = value;
  if (node->bit_len == 64) node->sub_d = (double)value;
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭 FLOAT64 取代。非 64 位叶子按 float 存取代值。
   node 浮点叶子；enabled 非 0 使能；value 取代值；quality 13 位品质。 */
int iec_node_substitute_double(IecNode *node, int enabled, double value, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_FLOAT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  node->sub_on = enabled ? 1 : 0;
  node->sub_d = value;
  node->sub_f = (float)value;
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭可见字符串取代。 */
int iec_node_substitute_vis(IecNode *node, int enabled, const char *text, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || (node->kind != IEC_KIND_VIS && node->kind != IEC_KIND_UTF8)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (enabled && (int)strlen(text ? text : "") > iec_vis_cap(node)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  node->sub_on = enabled ? 1 : 0;
  node->sub_vis = (char *)(text ? text : "");
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭 Unicode255 取代。只接受 UTF8 叶子，VisibleString 请用 substitute_vis。
   node Unicode 叶子；enabled 非 0 使能；text UTF-8；quality 13 位品质。 */
int iec_node_substitute_utf8(IecNode *node, int enabled, const char *text, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_UTF8) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  {
    iec_model_unlock(node ? node->owner : NULL);
    return iec_node_substitute_vis(node, enabled, text, quality);
  }

}

/* 打开或关闭无符号取代。 */
int iec_node_substitute_uint(IecNode *node, int enabled, uint32_t value, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_UINT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (enabled && !iec_uint_fits(value, node->bit_len)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  node->sub_on = enabled ? 1 : 0;
  node->sub_u32 = value;
  if (node->bit_len == 64) node->sub_u64 = value;
  if (node->bit_len == 128) iec_u128_from_u64(node->sub_u128, value);
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭 INT64 取代。非 64 位叶子时值须落在该宽度内。
   node 整数叶子；enabled 非 0 使能；value 取代值；quality 13 位品质。 */
int iec_node_substitute_int64(IecNode *node, int enabled, int64_t value, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (enabled && node->bit_len != 64 && !iec_int_fits(value, node->bit_len)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  node->sub_on = enabled ? 1 : 0;
  node->sub_i64 = value;
  node->sub_i32 = (int32_t)value;
  if (node->bit_len == 128) iec_i128_from_i64(node->sub_i128, value);
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭 INT128 取代。过程值不变；get/MMS 读走取代值。关闭时可空 be。
   node 整数叶子；enabled 非 0 使能；be 16 字节大端补码；quality 13 位品质。 */
int iec_node_substitute_int128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  int64_t v64 = 0;
  if (!node || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len != 128) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (enabled && !be) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  node->sub_on = enabled ? 1 : 0;
  if (enabled) {
    memcpy(node->sub_i128, be, 16);
    if (iec_i128_to_i64(be, &v64) == 0) {
      node->sub_i64 = v64;
      node->sub_i32 = (int32_t)v64;
    }
  }
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭 INT64U 取代。非 64 位叶子时值须落在该宽度内。
   node 无符号叶子；enabled 非 0 使能；value 取代值；quality 13 位品质。 */
int iec_node_substitute_uint64(IecNode *node, int enabled, uint64_t value, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_UINT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (enabled && node->bit_len != 64 && !iec_uint_fits(value, node->bit_len)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  node->sub_on = enabled ? 1 : 0;
  node->sub_u64 = value;
  node->sub_u32 = (uint32_t)value;
  if (node->bit_len == 128) iec_u128_from_u64(node->sub_u128, value);
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭 INT128U 取代。过程值不变；get/MMS 读走取代值。关闭时可空 be。
   node 无符号叶子；enabled 非 0 使能；be 16 字节无符号大端；quality 13 位品质。 */
int iec_node_substitute_uint128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  uint64_t v64 = 0;
  if (!node || node->kind != IEC_KIND_UINT) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (node->bit_len != 128) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (enabled && !be) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  node->sub_on = enabled ? 1 : 0;
  if (enabled) {
    memcpy(node->sub_u128, be, 16);
    if (iec_u128_to_u64(be, &v64) == 0) {
      node->sub_u64 = v64;
      node->sub_u32 = (uint32_t)v64;
    }
  }
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭 Timestamp / EntryTime 取代。内部 8 字节同 iec_time_from_unix。
   node 时间叶子；enabled 非 0 使能；utc 8 字节；quality 13 位品质。 */
int iec_node_substitute_utc(IecNode *node, int enabled, const uint8_t utc[8], uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || (node->kind != IEC_KIND_UTC && node->kind != IEC_KIND_BTIME)) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (enabled && !utc) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_ARG;
 }

  node->sub_on = enabled ? 1 : 0;
  if (utc) memcpy(node->sub_utc, utc, 8);
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭八位组取代。使能时 n 不能超过 SCL OctetN。
   node 八位组叶子；enabled 非 0 使能；data/n 内容；quality 13 位品质。 */
int iec_node_substitute_octet(IecNode *node, int enabled, const uint8_t *data, size_t n, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  if (!node || node->kind != IEC_KIND_OCTET) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (enabled) {
    if (n && !data) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_ARG; }
    if (iec_oct_cap(node) && n > (size_t)iec_oct_cap(node)) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
  }
  node->sub_on = enabled ? 1 : 0;
  node->sub_oct = (uint8_t *)data;
  node->sub_oct_len = (uint16_t)n;
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 打开或关闭位串取代（Dbpos、Check、Tcmd、一般 BITSTRING）。
   node 位串叶子；enabled 非 0 使能；bits 位串；bit_len 位数；quality 13 位品质。 */
int iec_node_substitute_bitstr(IecNode *node, int enabled, uint32_t bits, int bit_len, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  uint8_t raw[4];
  if (!node || node->kind != IEC_KIND_BITSTR) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (enabled) {
    if (bit_len < 1 || bit_len > 32) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
    if (node->bit_len && bit_len != (int)node->bit_len) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
    iec_bits_from_u32(raw, bits, bit_len);
    { iec_model_unlock(node ? node->owner : NULL); return iec_node_substitute_bitstr_bytes(node, 1, raw, bit_len, quality); }
  }
  {
    iec_model_unlock(node ? node->owner : NULL);
    return iec_node_substitute_bitstr_bytes(node, 0, NULL, 0, quality);
  }

}

/* 用任意长度位串取代叶子；get_bitstr_bytes 与 MMS 读走取代值。 */
int iec_node_substitute_bitstr_bytes(IecNode *node, int enabled, const uint8_t *bytes, int bit_len, uint16_t quality) {
  iec_model_lock(node ? node->owner : NULL);

  int nb;
  uint8_t *p;
  if (!node || node->kind != IEC_KIND_BITSTR) {
   iec_model_unlock(node ? node->owner : NULL);
   return IEC_ERR_TYPE;
 }

  if (enabled) {
    if (bit_len < 1 || bit_len > IEC_BITSTR_MAX) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
    if (!bytes) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_ARG; }
    if (node->bit_len && bit_len != (int)node->bit_len) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_TYPE; }
    nb = iec_bit_nbytes(bit_len);
    if (!node->owner) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_STATE; }
    p = (uint8_t *)iec_arena_alloc(node->owner, (size_t)nb);
    if (!p) { iec_model_unlock(node ? node->owner : NULL); return IEC_ERR_NOMEM; }
    memcpy(p, bytes, (size_t)nb);
    node->sub_bitb = p;
    node->sub_bits = iec_bits_to_u32(p, bit_len);
    if (!node->bit_len) node->bit_len = (uint16_t)bit_len;
  }
  node->sub_on = enabled ? 1 : 0;
  node->sub_q = quality;
  {
    iec_model_unlock(node ? node->owner : NULL);
    return IEC_OK;
  }

}

/* 功能约束为空或相等时才编码。定值在 SG 和 SE 下都可见。
   node 数据节点；fc 功能约束。 */
static int fc_ok(const IecNode *node, const char *fc) {
  if (!fc || !fc[0]) return 1;
  if (node->is_setting && (strcmp(fc, "SG") == 0 || strcmp(fc, "SE") == 0)) return 1;
  if (!node->fc[0]) return 1;
  return strcmp(node->fc, fc) == 0;
}

/* SE 读编辑值。还没写过编辑缓冲时，读当前编辑组里的值。
   node 数据节点。 */
static int sg_g(const IecNode *node, int edit) {
  return iec_sg_index(node, edit);
}

/* 当前编辑组下标，从 0 起。 */
static int edit_g(const IecNode *node) {
  return sg_g(node, 1);
}

/* 写编辑组布尔定值。 */
static int edit_bool(const IecNode *node) {
  if (node->se_valid) return node->se_bool;
  return node->sg_bool ? node->sg_bool[edit_g(node)] : node->b;
}

/* 写编辑组整数定值。 */
static int32_t edit_i32(const IecNode *node) {
  if (node->se_valid) return node->se_i32;
  return node->sg_i32 ? node->sg_i32[edit_g(node)] : node->i32;
}

/* 写编辑组 INT64 定值。 */
static int64_t edit_i64(const IecNode *node) {
  if (node->se_valid) return node->se_i64;
  return node->sg_i64 ? node->sg_i64[edit_g(node)] : node->i64;
}

/* 写编辑组浮点定值。 */
static float edit_f(const IecNode *node) {
  if (node->se_valid) return node->se_f;
  return node->sg_f ? node->sg_f[edit_g(node)] : node->f;
}

/* 写编辑组 FLOAT64 定值。 */
static double edit_d(const IecNode *node) {
  if (node->se_valid) return node->se_d;
  return node->sg_d ? node->sg_d[edit_g(node)] : node->d;
}

/* 写编辑组可见字符串定值。 */
static const char *edit_vis(const IecNode *node) {
  const char *s;
  if (node->se_valid) s = node->se_vis;
  else if (node->sg_vis) s = node->sg_vis[edit_g(node)];
  else s = node->vis;
  return s ? s : "";
}

/* 写编辑组无符号定值。 */
static uint32_t edit_u32(const IecNode *node) {
  if (node->se_valid) return node->se_u32;
  return node->sg_u32 ? node->sg_u32[edit_g(node)] : node->u32;
}

/* 写编辑组 INT64U 定值。 */
static uint64_t edit_u64(const IecNode *node) {
  if (node->se_valid) return node->se_u64;
  return node->sg_u64 ? node->sg_u64[edit_g(node)] : node->u64;
}

/* 写编辑组时间定值。 */
static const uint8_t *edit_utc(const IecNode *node) {
  if (node->se_valid) return node->se_utc;
  return node->sg_utc ? node->sg_utc[edit_g(node)] : node->utc;
}

/* 写编辑组 INT128 定值。 */
static const uint8_t *edit_i128(const IecNode *node) {
  if (node->se_valid) return node->se_i128;
  return node->sg_i128 ? node->sg_i128[edit_g(node)] : node->i128;
}

/* 写编辑组 INT128U 定值。 */
static const uint8_t *edit_u128(const IecNode *node) {
  if (node->se_valid) return node->se_u128;
  return node->sg_u128 ? node->sg_u128[edit_g(node)] : node->u128;
}

/* 写编辑组位串定值。 */
static uint32_t edit_bits(const IecNode *node) {
  if (node->se_valid) return node->se_bits;
  return node->sg_bits ? node->sg_bits[edit_g(node)] : node->bits;
}

/* 取节点当前有效的 UTC。 */
static const uint8_t *utc_val(const IecNode *node, const char *fc) {
  if (node->is_setting && fc && strcmp(fc, "SE") == 0) return edit_utc(node);
  if (node->sub_on) return node->sub_utc;
  if (node->is_setting && node->sg_utc) return node->sg_utc[sg_g(node, 0)];
  return node->utc;
}

/* 同对象 blkEna=1 时拒绝写（blkEna 自己除外）。 */
static int blocked_by_bl(IecNode *n) {
  IecNode *p;
  if (!n || (n->name && strcmp(n->name, "blkEna") == 0)) return 0;
  for (p = n; p; p = p->parent) {
    IecNode *c;
    for (c = p->child; c; c = c->next) {
      if (c != n && c->name && strcmp(c->name, "blkEna") == 0 && c->kind == IEC_KIND_BOOL && iec_effective_bool(c))
        return 1;
    }
  }
  return 0;
}

/* 把叶子编成 MMS Data。fc 为 SE 时定值用编辑值，其余用激活组。
   b BER 缓冲；node 数据节点；fc 功能约束。 */
static int encode_leaf(IecBuf *b, const IecNode *node, const char *fc) {
  int v;
  switch (node->kind) {
    case IEC_KIND_BOOL:
      v = (node->is_setting && fc && strcmp(fc, "SE") == 0) ? edit_bool(node) : iec_effective_bool(node);
      return iec_buf_bool(b, IEC_MMS_DATA_BOOL, v);
    case IEC_KIND_INT:
    case IEC_KIND_ENUM:
      {
        if (node->bit_len == 128) {
          const uint8_t *iv = node->i128;
          if (node->is_setting && fc && strcmp(fc, "SE") == 0) iv = edit_i128(node);
          else if (node->sub_on) iv = node->sub_i128;
          else if (node->is_setting && node->sg_i128) iv = node->sg_i128[sg_g(node, 0)];
          return iec_buf_int128(b, IEC_MMS_DATA_INT, iv);
        }
        if (node->bit_len == 64) {
          int64_t iv = node->i64;
          if (node->is_setting && fc && strcmp(fc, "SE") == 0) iv = edit_i64(node);
          else if (node->sub_on) iv = node->sub_i64;
          else if (node->is_setting && node->sg_i64) iv = node->sg_i64[sg_g(node, 0)];
          return iec_buf_int64(b, IEC_MMS_DATA_INT, iv);
        }
        {
          int32_t iv = node->i32;
          if (node->is_setting && fc && strcmp(fc, "SE") == 0) iv = edit_i32(node);
          else if (node->sub_on) iv = node->sub_i32;
          else if (node->is_setting && node->sg_i32) iv = node->sg_i32[sg_g(node, 0)];
          return iec_buf_int(b, IEC_MMS_DATA_INT, iv);
        }
      }
    case IEC_KIND_UINT:
      {
        if (node->bit_len == 128) {
          const uint8_t *uv = node->u128;
          if (node->is_setting && fc && strcmp(fc, "SE") == 0) uv = edit_u128(node);
          else if (node->sub_on) uv = node->sub_u128;
          else if (node->is_setting && node->sg_u128) uv = node->sg_u128[sg_g(node, 0)];
          return iec_buf_uint128(b, IEC_MMS_DATA_UINT, uv);
        }
        if (node->bit_len == 64) {
          uint64_t uv = node->u64;
          if (node->is_setting && fc && strcmp(fc, "SE") == 0) uv = edit_u64(node);
          else if (node->sub_on) uv = node->sub_u64;
          else if (node->is_setting && node->sg_u64) uv = node->sg_u64[sg_g(node, 0)];
          return iec_buf_uint64(b, IEC_MMS_DATA_UINT, uv);
        }
        {
          uint32_t uv = node->u32;
          if (node->is_setting && fc && strcmp(fc, "SE") == 0) uv = edit_u32(node);
          else if (node->sub_on) uv = node->sub_u32;
          else if (node->is_setting && node->sg_u32) uv = node->sg_u32[sg_g(node, 0)];
          return iec_buf_uint(b, IEC_MMS_DATA_UINT, uv);
        }
      }
    case IEC_KIND_FLOAT:
      {
        if (node->bit_len == 64) {
          double dv = node->d;
          if (node->is_setting && fc && strcmp(fc, "SE") == 0) dv = edit_d(node);
          else if (node->sub_on) dv = node->sub_d;
          else if (node->is_setting && node->sg_d) dv = node->sg_d[sg_g(node, 0)];
          return iec_buf_float64(b, IEC_MMS_DATA_FLOAT, dv);
        }
        {
          float fv = node->f;
          if (node->is_setting && fc && strcmp(fc, "SE") == 0) fv = edit_f(node);
          else if (node->sub_on) fv = node->sub_f;
          else if (node->is_setting && node->sg_f) fv = node->sg_f[sg_g(node, 0)];
          return iec_buf_float(b, IEC_MMS_DATA_FLOAT, fv);
        }
      }
    case IEC_KIND_BITSTR:
      /* 读 q 时叠取代源和 Ed2 试验位；Beh 按该节点所在逻辑设备。 */
      if (node->name && strcmp(node->name, "q") == 0 && node->parent)
        return iec_buf_bitstr(b, IEC_MMS_DATA_BITSTR, iec_q_view(node), 13);
      {
        uint32_t bv = node->bits;
        int bl = node->bit_len ? (int)node->bit_len : 13;
        const uint8_t *src = NULL;
        if (node->is_setting && fc && strcmp(fc, "SE") == 0) {
          int g = edit_g(node);
          bv = edit_bits(node);
          if (node->se_valid) src = node->se_bitb;
          else if (node->sg_bitb && g >= 0 && g < node->sg_n) src = node->sg_bitb[g];
        } else if (node->sub_on) {
          bv = node->sub_bits;
          src = node->sub_bitb;
        } else {
          src = iec_node_bit_src(node, &bl);
          if (bl <= 0) bl = node->bit_len ? (int)node->bit_len : 13;
          if (src) bv = iec_bits_to_u32(src, bl);
          else if (node->is_setting && node->sg_bits) bv = node->sg_bits[sg_g(node, 0)];
        }
        if (src && bl > 32) return iec_buf_bitstr_bytes(b, IEC_MMS_DATA_BITSTR, src, bl);
        return iec_buf_bitstr(b, IEC_MMS_DATA_BITSTR, bv, bl);
      }
    case IEC_KIND_VIS:
    case IEC_KIND_UTF8:
      {
        const char *tv = node->vis ? node->vis : "";
        if (node->is_setting && fc && strcmp(fc, "SE") == 0) tv = edit_vis(node);
        else if (node->sub_on) tv = node->sub_vis ? node->sub_vis : "";
        else if (node->is_setting && node->sg_vis) {
          tv = node->sg_vis[sg_g(node, 0)];
          if (!tv) tv = "";
        }
        return iec_buf_vis(b, node->kind == IEC_KIND_UTF8 ? IEC_MMS_DATA_UTF8 : IEC_MMS_DATA_VIS, tv);
      }
    case IEC_KIND_UTC:
      return iec_buf_utc(b, IEC_MMS_DATA_UTC, utc_val(node, fc));
    case IEC_KIND_BTIME:
      return iec_buf_btime6(b, IEC_MMS_DATA_BTIME, utc_val(node, fc));
    case IEC_KIND_OCTET:
      {
        const uint8_t *op = node->oct;
        size_t on = node->oct ? node->oct_len : 0;
        if (node->is_setting && fc && strcmp(fc, "SE") == 0) {
          if (node->se_valid) {
            op = node->se_oct;
            on = node->se_oct_len;
          } else if (node->sg_oct && node->sg_oct_len) {
            int g = edit_g(node);
            op = node->sg_oct[g];
            on = node->sg_oct_len[g];
          }
        } else if (node->sub_on) {
          op = node->sub_oct;
          on = node->sub_oct ? node->sub_oct_len : 0;
        } else if (node->is_setting && node->sg_oct && node->sg_oct_len) {
          int g = sg_g(node, 0);
          op = node->sg_oct[g];
          on = node->sg_oct_len[g];
        }
        return iec_buf_tlv(b, IEC_MMS_DATA_OCTET, op, on);
      }
    default:
      return iec_buf_tlv(b, IEC_MMS_DATA_INT, "\0", 1);
  }
}

