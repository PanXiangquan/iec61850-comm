/* MMS Data 编解码、SBO、Oper 结构、取代。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 打开或关闭布尔取代。
   node 数据节点；enabled 非 0 使能；value 写入值或读出地址；quality 13 位品质。 */
/* 取代是否生效。空节点返回 0。 */
int iec_node_sub_on(const IecNode *node) {
  return node && node->sub_on ? 1 : 0;
}

/* 读取代品质。未取代时仍返回上次写入的 subQ。 */
int iec_node_sub_quality(const IecNode *node, uint16_t *quality) {
  if (!node || !quality) return IEC_ERR_ARG;
  *quality = node->sub_q;
  return IEC_OK;
}

int iec_node_substitute_bool(IecNode *node, int enabled, int value, uint16_t quality) {
  if (!node || node->kind != IEC_KIND_BOOL) return IEC_ERR_TYPE;
  node->sub_on = enabled ? 1 : 0;
  node->sub_bool = value ? 1 : 0;
  node->sub_q = quality;
  return IEC_OK;
}

int iec_node_substitute_int(IecNode *node, int enabled, int32_t value, uint16_t quality) {
  if (!node || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) return IEC_ERR_TYPE;
  if (enabled && !iec_int_fits(value, node->bit_len)) return IEC_ERR_TYPE;
  node->sub_on = enabled ? 1 : 0;
  node->sub_i32 = value;
  if (node->bit_len == 64) node->sub_i64 = value;
  if (node->bit_len == 128) iec_i128_from_i64(node->sub_i128, value);
  node->sub_q = quality;
  return IEC_OK;
}

int iec_node_substitute_float(IecNode *node, int enabled, float value, uint16_t quality) {
  if (!node || node->kind != IEC_KIND_FLOAT) return IEC_ERR_TYPE;
  node->sub_on = enabled ? 1 : 0;
  node->sub_f = value;
  if (node->bit_len == 64) node->sub_d = (double)value;
  node->sub_q = quality;
  return IEC_OK;
}

/* 打开或关闭 FLOAT64 取代。非 64 位叶子按 float 存取代值。
   node 浮点叶子；enabled 非 0 使能；value 取代值；quality 13 位品质。 */
int iec_node_substitute_double(IecNode *node, int enabled, double value, uint16_t quality) {
  if (!node || node->kind != IEC_KIND_FLOAT) return IEC_ERR_TYPE;
  node->sub_on = enabled ? 1 : 0;
  node->sub_d = value;
  node->sub_f = (float)value;
  node->sub_q = quality;
  return IEC_OK;
}

int iec_node_substitute_vis(IecNode *node, int enabled, const char *text, uint16_t quality) {
  if (!node || (node->kind != IEC_KIND_VIS && node->kind != IEC_KIND_UTF8)) return IEC_ERR_TYPE;
  if (enabled && (int)strlen(text ? text : "") > iec_vis_cap(node)) return IEC_ERR_TYPE;
  node->sub_on = enabled ? 1 : 0;
  node->sub_vis = (char *)(text ? text : "");
  node->sub_q = quality;
  return IEC_OK;
}

/* 打开或关闭 Unicode255 取代。只接受 UTF8 叶子，VisibleString 请用 substitute_vis。
   node Unicode 叶子；enabled 非 0 使能；text UTF-8；quality 13 位品质。 */
int iec_node_substitute_utf8(IecNode *node, int enabled, const char *text, uint16_t quality) {
  if (!node || node->kind != IEC_KIND_UTF8) return IEC_ERR_TYPE;
  return iec_node_substitute_vis(node, enabled, text, quality);
}

int iec_node_substitute_uint(IecNode *node, int enabled, uint32_t value, uint16_t quality) {
  if (!node || node->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (enabled && !iec_uint_fits(value, node->bit_len)) return IEC_ERR_TYPE;
  node->sub_on = enabled ? 1 : 0;
  node->sub_u32 = value;
  if (node->bit_len == 64) node->sub_u64 = value;
  if (node->bit_len == 128) iec_u128_from_u64(node->sub_u128, value);
  node->sub_q = quality;
  return IEC_OK;
}

/* 打开或关闭 INT64 取代。非 64 位叶子时值须落在该宽度内。
   node 整数叶子；enabled 非 0 使能；value 取代值；quality 13 位品质。 */
int iec_node_substitute_int64(IecNode *node, int enabled, int64_t value, uint16_t quality) {
  if (!node || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) return IEC_ERR_TYPE;
  if (enabled && node->bit_len != 64 && !iec_int_fits(value, node->bit_len)) return IEC_ERR_TYPE;
  node->sub_on = enabled ? 1 : 0;
  node->sub_i64 = value;
  node->sub_i32 = (int32_t)value;
  if (node->bit_len == 128) iec_i128_from_i64(node->sub_i128, value);
  node->sub_q = quality;
  return IEC_OK;
}

/* 打开或关闭 INT128 取代。过程值不变；get/MMS 读走取代值。关闭时可空 be。
   node 整数叶子；enabled 非 0 使能；be 16 字节大端补码；quality 13 位品质。 */
int iec_node_substitute_int128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality) {
  int64_t v64 = 0;
  if (!node || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) return IEC_ERR_TYPE;
  if (node->bit_len != 128) return IEC_ERR_TYPE;
  if (enabled && !be) return IEC_ERR_ARG;
  node->sub_on = enabled ? 1 : 0;
  if (enabled) {
    memcpy(node->sub_i128, be, 16);
    if (iec_i128_to_i64(be, &v64) == 0) {
      node->sub_i64 = v64;
      node->sub_i32 = (int32_t)v64;
    }
  }
  node->sub_q = quality;
  return IEC_OK;
}

/* 打开或关闭 INT64U 取代。非 64 位叶子时值须落在该宽度内。
   node 无符号叶子；enabled 非 0 使能；value 取代值；quality 13 位品质。 */
int iec_node_substitute_uint64(IecNode *node, int enabled, uint64_t value, uint16_t quality) {
  if (!node || node->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (enabled && node->bit_len != 64 && !iec_uint_fits(value, node->bit_len)) return IEC_ERR_TYPE;
  node->sub_on = enabled ? 1 : 0;
  node->sub_u64 = value;
  node->sub_u32 = (uint32_t)value;
  if (node->bit_len == 128) iec_u128_from_u64(node->sub_u128, value);
  node->sub_q = quality;
  return IEC_OK;
}

/* 打开或关闭 INT128U 取代。过程值不变；get/MMS 读走取代值。关闭时可空 be。
   node 无符号叶子；enabled 非 0 使能；be 16 字节无符号大端；quality 13 位品质。 */
int iec_node_substitute_uint128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality) {
  uint64_t v64 = 0;
  if (!node || node->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (node->bit_len != 128) return IEC_ERR_TYPE;
  if (enabled && !be) return IEC_ERR_ARG;
  node->sub_on = enabled ? 1 : 0;
  if (enabled) {
    memcpy(node->sub_u128, be, 16);
    if (iec_u128_to_u64(be, &v64) == 0) {
      node->sub_u64 = v64;
      node->sub_u32 = (uint32_t)v64;
    }
  }
  node->sub_q = quality;
  return IEC_OK;
}

/* 打开或关闭 Timestamp / EntryTime 取代。内部 8 字节同 iec_time_from_unix。
   node 时间叶子；enabled 非 0 使能；utc 8 字节；quality 13 位品质。 */
int iec_node_substitute_utc(IecNode *node, int enabled, const uint8_t utc[8], uint16_t quality) {
  if (!node || (node->kind != IEC_KIND_UTC && node->kind != IEC_KIND_BTIME)) return IEC_ERR_TYPE;
  if (enabled && !utc) return IEC_ERR_ARG;
  node->sub_on = enabled ? 1 : 0;
  if (utc) memcpy(node->sub_utc, utc, 8);
  node->sub_q = quality;
  return IEC_OK;
}

/* 打开或关闭八位组取代。使能时 n 不能超过 SCL OctetN。
   node 八位组叶子；enabled 非 0 使能；data/n 内容；quality 13 位品质。 */
int iec_node_substitute_octet(IecNode *node, int enabled, const uint8_t *data, size_t n, uint16_t quality) {
  if (!node || node->kind != IEC_KIND_OCTET) return IEC_ERR_TYPE;
  if (enabled) {
    if (n && !data) return IEC_ERR_ARG;
    if (iec_oct_cap(node) && n > (size_t)iec_oct_cap(node)) return IEC_ERR_TYPE;
  }
  node->sub_on = enabled ? 1 : 0;
  node->sub_oct = (uint8_t *)data;
  node->sub_oct_len = (uint16_t)n;
  node->sub_q = quality;
  return IEC_OK;
}

/* 打开或关闭位串取代（Dbpos、Check、Tcmd、一般 BITSTRING）。
   node 位串叶子；enabled 非 0 使能；bits 位串；bit_len 位数；quality 13 位品质。 */
int iec_node_substitute_bitstr(IecNode *node, int enabled, uint32_t bits, int bit_len, uint16_t quality) {
  uint8_t raw[4];
  if (!node || node->kind != IEC_KIND_BITSTR) return IEC_ERR_TYPE;
  if (enabled) {
    if (bit_len < 1 || bit_len > 32) return IEC_ERR_TYPE;
    if (node->bit_len && bit_len != (int)node->bit_len) return IEC_ERR_TYPE;
    iec_bits_from_u32(raw, bits, bit_len);
    return iec_node_substitute_bitstr_bytes(node, 1, raw, bit_len, quality);
  }
  return iec_node_substitute_bitstr_bytes(node, 0, NULL, 0, quality);
}

int iec_node_substitute_bitstr_bytes(IecNode *node, int enabled, const uint8_t *bytes, int bit_len, uint16_t quality) {
  int nb;
  uint8_t *p;
  if (!node || node->kind != IEC_KIND_BITSTR) return IEC_ERR_TYPE;
  if (enabled) {
    if (bit_len < 1 || bit_len > IEC_BITSTR_MAX) return IEC_ERR_TYPE;
    if (!bytes) return IEC_ERR_ARG;
    if (node->bit_len && bit_len != (int)node->bit_len) return IEC_ERR_TYPE;
    nb = iec_bit_nbytes(bit_len);
    if (!node->owner) return IEC_ERR_STATE;
    p = (uint8_t *)iec_arena_alloc(node->owner, (size_t)nb);
    if (!p) return IEC_ERR_NOMEM;
    memcpy(p, bytes, (size_t)nb);
    node->sub_bitb = p;
    node->sub_bits = iec_bits_to_u32(p, bit_len);
    if (!node->bit_len) node->bit_len = (uint16_t)bit_len;
  }
  node->sub_on = enabled ? 1 : 0;
  node->sub_q = quality;
  return IEC_OK;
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

static int edit_g(const IecNode *node) {
  return sg_g(node, 1);
}

static int edit_bool(const IecNode *node) {
  if (node->se_valid) return node->se_bool;
  return node->sg_bool ? node->sg_bool[edit_g(node)] : node->b;
}

static int32_t edit_i32(const IecNode *node) {
  if (node->se_valid) return node->se_i32;
  return node->sg_i32 ? node->sg_i32[edit_g(node)] : node->i32;
}

static int64_t edit_i64(const IecNode *node) {
  if (node->se_valid) return node->se_i64;
  return node->sg_i64 ? node->sg_i64[edit_g(node)] : node->i64;
}

static float edit_f(const IecNode *node) {
  if (node->se_valid) return node->se_f;
  return node->sg_f ? node->sg_f[edit_g(node)] : node->f;
}

static double edit_d(const IecNode *node) {
  if (node->se_valid) return node->se_d;
  return node->sg_d ? node->sg_d[edit_g(node)] : node->d;
}

static const char *edit_vis(const IecNode *node) {
  const char *s;
  if (node->se_valid) s = node->se_vis;
  else if (node->sg_vis) s = node->sg_vis[edit_g(node)];
  else s = node->vis;
  return s ? s : "";
}

static uint32_t edit_u32(const IecNode *node) {
  if (node->se_valid) return node->se_u32;
  return node->sg_u32 ? node->sg_u32[edit_g(node)] : node->u32;
}

static uint64_t edit_u64(const IecNode *node) {
  if (node->se_valid) return node->se_u64;
  return node->sg_u64 ? node->sg_u64[edit_g(node)] : node->u64;
}

static const uint8_t *edit_utc(const IecNode *node) {
  if (node->se_valid) return node->se_utc;
  return node->sg_utc ? node->sg_utc[edit_g(node)] : node->utc;
}

static const uint8_t *edit_i128(const IecNode *node) {
  if (node->se_valid) return node->se_i128;
  return node->sg_i128 ? node->sg_i128[edit_g(node)] : node->i128;
}

static const uint8_t *edit_u128(const IecNode *node) {
  if (node->se_valid) return node->se_u128;
  return node->sg_u128 ? node->sg_u128[edit_g(node)] : node->u128;
}

static uint32_t edit_bits(const IecNode *node) {
  if (node->se_valid) return node->se_bits;
  return node->sg_bits ? node->sg_bits[edit_g(node)] : node->bits;
}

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

/* 编码结构或叶子。结构按 FC 过滤子节点。
   b BER 缓冲；node 数据节点；fc 功能约束；with_fc_filter。 */
int iec_encode_data(IecBuf *b, IecNode *node, const char *fc, int with_fc_filter) {
  IecNode *c;
  size_t at;
  int any = 0;
  if (!node) return IEC_ERR_ARG;
  if (node->kind == IEC_KIND_ARRAY) {
    at = iec_buf_open(b, IEC_MMS_DATA_ARRAY);
    for (c = node->child; c; c = c->next) {
      if (iec_encode_data(b, c, fc, 0) != IEC_OK) return IEC_ERR;
      any = 1;
    }
    iec_buf_close(b, at);
    (void)any;
    return (b && b->err) ? IEC_ERR : IEC_OK;
  }
  if (node->kind != IEC_KIND_STRUCT) {
    if (with_fc_filter && !fc_ok(node, fc)) return IEC_ERR_NOT_FOUND;
    if (encode_leaf(b, node, fc) != 0 || (b && b->err)) return IEC_ERR;
    return IEC_OK;
  }
  at = iec_buf_open(b, IEC_MMS_DATA_STRUCT);
  for (c = node->child; c; c = c->next) {
    if (with_fc_filter && !fc_ok(c, fc)) continue;
    if (c->kind == IEC_KIND_STRUCT || c->kind == IEC_KIND_ARRAY) {
      if (iec_encode_data(b, c, fc, 0) != IEC_OK) return IEC_ERR;
    } else {
      if (encode_leaf(b, c, fc) != 0) return IEC_ERR;
    }
    any = 1;
  }
  iec_buf_close(b, at);
  (void)any;
  return (b && b->err) ? IEC_ERR : IEC_OK;
}

/* 从控制节点往上找到数据对象，拼成 domain/LN.DO。
   model 模型句柄；node 数据节点；ref 对象引用 domain/LN.DO；cap 缓冲容量。 */
static int object_ref(IecModel *model, IecNode *node, char *ref, size_t cap) {
  IecNode *doo = node;
  IecNode *ln;
  int di;
  while (doo && doo->parent && doo->parent->parent) doo = doo->parent; /* DA→DO：停在数据对象 */
  if (!model || !doo || !doo->parent) return -1;
  ln = doo->parent;
  for (di = 0; di < model->nld; di++) {
    IecNode *scan;
    for (scan = model->lds[di].lns; scan; scan = scan->next) {
      if (scan == ln) {
        {
          int rn = snprintf(ref, cap, "%s/%s.%s", model->lds[di].domain, ln->name, doo->name);
          if (rn < 0 || (size_t)rn >= cap) return -1;
        }
        return 0;
      }
    }
  }
  return -1;
}

/* 拼出 domain/LN.DO.DA。与 iec_model_find 互逆。嵌套超过 64 层或缓冲不够失败，不截断。
   node 数据节点；dst 调用方缓冲；cap 缓冲容量。 */
int iec_node_obj_ref(IecNode *node, char *dst, size_t cap) {
  IecNode *stack[64];
  int n = 0;
  IecNode *p;
  IecLd *ld = NULL;
  int i;
  if (!node || !dst || cap < 8) return IEC_ERR_ARG;
  dst[0] = 0;
  for (p = node; p; p = p->parent) {
    if (n >= 64) return IEC_ERR_ARG;
    stack[n++] = p;
  }
  if (n < 1) return IEC_ERR_ARG;
  if (node->owner) {
    for (i = 0; i < node->owner->nld; i++) {
      IecNode *ln;
      for (ln = node->owner->lds[i].lns; ln; ln = ln->next)
        if (ln == stack[n - 1]) {
          ld = &node->owner->lds[i];
          break;
        }
      if (ld) break;
    }
  }
  if (!ld || !ld->domain || !stack[n - 1]->name) return IEC_ERR_ARG;
  if ((size_t)snprintf(dst, cap, "%s/%s", ld->domain, stack[n - 1]->name) >= cap) return IEC_ERR_ARG;
  for (i = n - 2; i >= 0; i--) {
    size_t used = strlen(dst);
    const char *nm = stack[i]->name ? stack[i]->name : "";
    if (used + 1 + strlen(nm) + 1 > cap) return IEC_ERR_ARG;
    snprintf(dst + used, cap - used, ".%s", nm);
  }
  return IEC_OK;
}

/* 本地控制引用 domain/LN.DO 写成 8-1 CntrlObj：domain/LN$CO$DO。装不下失败。 */
static int ctl_mms_obj(const char *ref, char *dst, size_t cap) {
  const char *sl;
  const char *dot;
  char path[IEC_OBJREF_MAX];
  size_t i, n;
  int w;
  if (!ref || !dst || cap == 0) return -1;
  dst[0] = 0;
  sl = strchr(ref, '/');
  dot = sl ? strchr(sl + 1, '.') : NULL;
  if (!sl || !dot || sl == ref || !dot[1]) return -1;
  n = (size_t)(dot - ref);
  if (n + 4 >= sizeof(path)) return -1;
  memcpy(path, ref, n);
  path[n++] = '$';
  path[n++] = 'C';
  path[n++] = 'O';
  path[n++] = '$';
  for (i = 0; dot[1 + i]; i++) {
    if (n + 1 >= sizeof(path)) return -1;
    path[n++] = dot[1 + i] == '.' ? '$' : dot[1 + i];
  }
  path[n] = 0;
  w = snprintf(dst, cap, "%s", path);
  if (w < 0 || (size_t)w >= cap) {
    dst[0] = 0;
    return -1;
  }
  return 0;
}

/* 记下控制信息报告。失败用 LastApplError，增强安全成功用 Oper。
   model 模型句柄；ref 对象引用 domain/LN.DO；cmd 控制命令；cause；error；attr 属性名。 */
static void note_ctl(IecModel *model, const char *ref, const IecCtlCmd *cmd, int cause, int error, const char *attr) {
  const char *sl;
  const char *dot;
  char ln[IEC_LN_NAME_MAX];
  char obj[IEC_OBJREF_MAX];
  size_t n;
  if (!model || !ref || !cmd || !attr) return;
  sl = strchr(ref, '/');
  dot = sl ? strchr(sl + 1, '.') : NULL;
  if (!sl || !dot || sl == ref) return;
  n = (size_t)(sl - ref);
  if (n >= sizeof(model->ctl_domain)) return;
  memcpy(model->ctl_domain, ref, n);
  model->ctl_domain[n] = 0;
  n = (size_t)(dot - (sl + 1));
  if (n == 0 || n >= sizeof(ln)) return;
  memcpy(ln, sl + 1, n);
  ln[n] = 0;
  {
    int w = snprintf(model->ctl_item, sizeof(model->ctl_item), "%s$CO$%s$%s", ln, dot + 1, attr);
    if (w < 0 || (size_t)w >= sizeof(model->ctl_item)) return;
  }
  if (ctl_mms_obj(ref, obj, sizeof(obj)) != 0) return; /* CntrlObj 与 MMS 相同：domain/LN$CO$DO */
  if (iec_copy_str_fit(model->ctl_obj, sizeof(model->ctl_obj), obj) != 0) return;
  model->ctl_error = error;
  model->ctl_cause = cause;
  model->ctl_or_cat = cmd->or_cat;
  if (cmd->or_len < 0 || cmd->or_len > 64) return; /* orIdent 最长 64，不截断 */
  model->ctl_ident_n = cmd->or_len;
  if (model->ctl_ident_n > 0) memcpy(model->ctl_ident, cmd->or_ident, (size_t)model->ctl_ident_n);
  model->ctl_num = cmd->ctl_num;
  model->ctl_owner = cmd->client_id;
  model->ctl_err = 1;
}

/* 记下控制失败的 LastApplError。cause 是附加原因。
   model 模型句柄；ref 对象引用 domain/LN.DO；cmd 控制命令；cause。 */
static void note_fail(IecModel *model, const char *ref, const IecCtlCmd *cmd, int cause) {
  note_ctl(model, ref, cmd, cause, 1, "LastApplError");
}

/* 到点执行 TimeActivatedOperate 之后补发控制信息报告。
   model；ref；cmd；rc 执行结果；cause 附加原因。 */
void iec_ctl_finish(IecModel *model, const char *ref, const IecCtlCmd *cmd, int rc, int cause) {
  int cm = 0;
  if (!model || !ref || !cmd) return;
  if (rc != IEC_OK) {
    note_fail(model, ref, cmd, cause);
    return;
  }
  {
    int waiting = 0;
    if (iec_control_oper_waiting(model, ref, &waiting) == IEC_OK && waiting) return; /* 还在等过程值 */
  }
  if (iec_control_model(model, ref, &cm) != IEC_OK) return;
  if (cm == IEC_CTL_DIRECT_ENHANCED || cm == IEC_CTL_SBO_ENHANCED)
    note_ctl(model, ref, cmd, IEC_CAUSE_NONE, 0, "Oper");
}

/* 数据对象上的 ctlModel 数值。
   node 数据节点。 */
static int doi_ctl_model(IecNode *node) {
  IecNode *doo = node;
  IecNode *cm;
  while (doo && doo->parent && doo->parent->parent) doo = doo->parent; /* 叶子爬到 DOI */
  cm = doo ? iec_node_child_named(doo, "ctlModel") : NULL;
  return cm ? cm->i32 : 0;
}

/* 读 SBO。只有普通选择模型才选中对象，失败时记下 LastApplError 并返回空引用。
   成功时 ref 写成 8-1 对象引用 domain/LN$CO$DO。
   model 模型句柄；node 数据节点；client_id 客户端编号；ref 对象引用；cap 缓冲容量。 */
int iec_sbo_take(IecModel *model, IecNode *node, uint32_t client_id, char *ref, size_t cap) {
  IecNode *cm;
  IecCtlCmd cmd;
  char acsi[IEC_OBJREF_MAX];
  int cause = IEC_CAUSE_NOT_SUPPORTED;
  if (!model || !node || !ref || cap == 0) return -1;
  memset(&cmd, 0, sizeof(cmd));
  cmd.client_id = client_id;
  if (object_ref(model, node, acsi, sizeof(acsi)) != 0) return -1;
  cm = node->parent ? iec_node_child_named(node->parent, "ctlModel") : NULL;
  if (!cm || cm->i32 != IEC_CTL_SBO_NORMAL) {
    note_fail(model, acsi, &cmd, IEC_CAUSE_NOT_SUPPORTED);
    ref[0] = 0;
    return 0;
  }
  if (iec_control_select(model, acsi, client_id, 0, &cause) != IEC_OK) {
    note_fail(model, acsi, &cmd, cause);
    ref[0] = 0;
    return 0;
  }
  if (ctl_mms_obj(acsi, ref, cap) != 0) { /* SBO 引用与 MMS 相同：domain/LN$CO$DO */
    ref[0] = 0;
    return -1;
  }
  return 0;
}

/* 写 Oper、SBOw 或 Cancel 结构。子节点和值按模型顺序一一对应。
   model 模型句柄；node 数据节点；p 当前缓冲；n 长度或个数；client_id 客户端编号；mms_err。 */
static int apply_control(IecModel *model, IecNode *node, const uint8_t *p, size_t n, uint32_t client_id, int *mms_err) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  IecNode *child;
  IecCtlCmd cmd;
  char ref[IEC_OBJREF_MAX];
  int cause = 0;
  int rc;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != IEC_MMS_DATA_STRUCT) {
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return IEC_ERR_TYPE;
  }
  if (rd.off != rd.n) {
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return IEC_ERR_PARSE; /* 控制结构后面不能剩半截 */
  }
  rd.p = val;
  rd.n = l;
  rd.off = 0;
  memset(&cmd, 0, sizeof(cmd));
  cmd.client_id = client_id;
  /* 按模型里 Oper/SBOw 子节点顺序吃 MMS 结构，不能按标签乱序找。
     operTm 是 TimeActivatedOperate 的可选尾字段；其它成员缺失或类型不对失败。 */
  for (child = node->child; child; child = child->next) {
    if (rd.off >= rd.n) {
      if (child->name && strcmp(child->name, "operTm") == 0) continue;
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_PARSE; /* 控制结构成员必须齐全 */
    }
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_PARSE;
    }
    if (strcmp(child->name, "ctlVal") == 0) {
      if (tag == IEC_MMS_DATA_BOOL && l == 1) {
        cmd.bool_valid = 1;
        cmd.bool_value = val[0] ? 1 : 0;
      } else if (tag == IEC_MMS_DATA_BITSTR) {
        uint32_t bits = 0;
        if (iec_rd_bitstr(val, l, &bits, NULL) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return IEC_ERR_PARSE;
        }
        cmd.dbpos_valid = 1;
        cmd.dbpos = (int)bits;
      } else if (tag == 0x85 || tag == 0x86) {
        int32_t iv = 0;
        if (iec_rd_int(val, l, &iv) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return IEC_ERR_PARSE;
        }
        cmd.int_valid = 1;
        cmd.int_value = iv;
      } else if (tag == 0x87 && l == 5 && val[0] == 8) { /* FLOAT32：指数宽度 8，内容 5 字节 */
        uint32_t u = ((uint32_t)val[1] << 24) | ((uint32_t)val[2] << 16) | ((uint32_t)val[3] << 8) | val[4];
        float f;
        memcpy(&f, &u, 4);
        cmd.float_valid = 1;
        cmd.float_value = f;
      } else {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
    } else if (strcmp(child->name, "origin") == 0) {
      IecRd in;
      IecNode *part;
      uint8_t tag2;
      const uint8_t *v2;
      size_t l2;
      if (tag != IEC_MMS_DATA_STRUCT) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      in.p = val;
      in.n = l;
      in.off = 0;
      for (part = child->child; part; part = part->next) {
        if (iec_rd_tlv(&in, &tag2, &v2, &l2) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return IEC_ERR_PARSE;
        }
        if (strcmp(part->name, "orCat") == 0 && (tag2 == 0x85 || tag2 == 0x86)) {
          int32_t cat = 0;
          if (iec_rd_int(v2, l2, &cat) != 0 || cat < 0 || cat > IEC_ORCAT_PROCESS) {
            if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
            return IEC_ERR_PARSE; /* orCat 只能是 0～8 */
          }
          cmd.or_cat = (int)cat;
        } else if (strcmp(part->name, "orIdent") == 0 && tag2 == 0x89) {
          if (l2 > sizeof(cmd.or_ident)) {
            if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
            return IEC_ERR_PARSE; /* orIdent 超过 64 字节失败，不截断 */
          }
          cmd.or_len = (int)l2;
          if (cmd.or_len > 0) memcpy(cmd.or_ident, v2, (size_t)cmd.or_len);
        } else {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return IEC_ERR_PARSE;
        }
      }
      if (in.off != in.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
    } else if (strcmp(child->name, "Test") == 0) {
      if (tag != 0x83 || l != 1) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      cmd.test = val[0] ? 1 : 0;
    } else if (strcmp(child->name, "ctlNum") == 0) {
      int32_t v = 0;
      if ((tag != 0x85 && tag != 0x86) || l < 1 || iec_rd_int(val, l, &v) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      if (v < 0 || v > 255) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE; /* ctlNum 是 INT8U */
      }
      cmd.ctl_num = (uint8_t)v;
    } else if (strcmp(child->name, "T") == 0) {
      if (tag != 0x91 || l != 8) { /* UtcTime 必须 8 字节 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      memcpy(cmd.t, val, 8);
    } else if (strcmp(child->name, "Check") == 0) {
      uint32_t bits = 0;
      int nbits = 0;
      if (tag != 0x84 || iec_rd_bitstr(val, l, &bits, &nbits) != 0 || nbits != 2) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE; /* Check 是 2 位 */
      }
      cmd.check_valid = 1;
      cmd.check_bits = bits;
    } else if (strcmp(child->name, "operTm") == 0) {
      if (tag != 0x91 || l != 8) { /* operTm 的 UtcTime 必须 8 字节 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      cmd.oper_tm_valid = 1;
      memcpy(cmd.oper_tm, val, 8);
    } else {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_PARSE; /* 不认识的控制成员不能悄悄跳过 */
    }
  }
  if (rd.off != rd.n) {
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return IEC_ERR_PARSE; /* 控制结构多出来的 Data 不能丢掉 */
  }
  if (object_ref(model, node, ref, sizeof(ref)) != 0) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return IEC_ERR_NOT_FOUND;
  }
  cmd.ref = ref;
  if (blocked_by_bl(node) && strcmp(node->name, "Cancel") != 0) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* Check 只随命令交给应用回调，通讯栈自己不判同期/联锁。 */
  if (strcmp(node->name, "Cancel") == 0) {
    cmd.client_id = client_id;
    cmd.service = IEC_CTL_CANCEL;
    rc = iec_control_cancel_cmd(model, ref, &cmd, &cause);
  }
  else if (strcmp(node->name, "SBOw") == 0)
    rc = iec_control_select_value(model, ref, &cmd, &cause);
  else if (strcmp(node->name, "SBO") == 0)
    rc = iec_control_select(model, ref, client_id, cmd.test, &cause);
  else {
    cmd.service = IEC_CTL_OPERATE;
    if (cmd.oper_tm_valid && model->svc_seen && !(model->svc & IEC_SVC_TIMER)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED; /* 没声明 TimerActivatedControl */
      return IEC_ERR_STATE;
    }
    rc = iec_control_operate(model, ref, &cmd, &cause);
  }
  if (rc != IEC_OK) {
    note_fail(model, ref, &cmd, cause);
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* 增强安全：真正执行成功后才发 CommandTermination。TimeActivatedOperate 挂起时等到点再发。 */
  if (cmd.service == IEC_CTL_OPERATE) {
    int pending = 0;
    int cm = doi_ctl_model(node);
    if (iec_control_timed(model, ref, &pending) == IEC_OK && pending) return IEC_OK;
    if (iec_control_oper_waiting(model, ref, &pending) == IEC_OK && pending) return IEC_OK;
    if (cm == IEC_CTL_DIRECT_ENHANCED || cm == IEC_CTL_SBO_ENHANCED)
      note_ctl(model, ref, &cmd, IEC_CAUSE_NONE, 0, "Oper");
  }
  return IEC_OK;
}

/* 叶子或祖先是否是控制配置。pulseConfig 子叶子也算。 */
static int ctl_cfg_node(const IecNode *node) {
  const IecNode *p;
  for (p = node; p; p = p->parent) {
    if (!p->name) continue;
    if (strcmp(p->name, "ctlModel") == 0 || strcmp(p->name, "sboTimeout") == 0 || strcmp(p->name, "sboClass") == 0 ||
        strcmp(p->name, "operTimeout") == 0 || strcmp(p->name, "pulseConfig") == 0)
      return 1;
  }
  return 0;
}

/* ctlModel 只能 0 到 4；sboClass/cmdQual 只能 0 或 1；超时和脉冲时长不能为负。 */
static int ctl_enum_ok(const IecNode *node, int32_t v) {
  if (!node || !node->name) return 1;
  if (strcmp(node->name, "ctlModel") == 0) return v >= 0 && v <= 4;
  if (strcmp(node->name, "sboClass") == 0 || strcmp(node->name, "cmdQual") == 0) return v == 0 || v == 1;
  if (strcmp(node->name, "sboTimeout") == 0 || strcmp(node->name, "operTimeout") == 0 ||
      strcmp(node->name, "onDur") == 0 || strcmp(node->name, "offDur") == 0 || strcmp(node->name, "numPls") == 0)
    return v >= 0;
  return 1;
}

/* 对象已选择或挂起操作。 */
static int ctl_busy(IecModel *model, IecNode *node) {
  char ref[IEC_OBJREF_MAX];
  int sel = 0, timed = 0, wait = 0;
  if (!model || object_ref(model, node, ref, sizeof(ref)) != 0) return 0;
  return (iec_control_selected(model, ref, &sel, NULL) == IEC_OK && sel) ||
         (iec_control_timed(model, ref, &timed) == IEC_OK && timed) ||
         (iec_control_oper_waiting(model, ref, &wait) == IEC_OK && wait);
}

/* 没选编辑组，或 Services 没开定值编辑时，不能写 SE。 */
static int se_edit_off(const IecModel *model) {
  return !model || model->edit_sg < 1 || !(model->svc & IEC_SVC_SG) || !(model->svc & IEC_SVC_SGEDIT);
}

/* 把收到的 MMS Data 写回叶子。CO 下的 ctlVal 转成控制操作。
   model 模型句柄；node 数据节点；p 当前缓冲；n 长度或个数；fc 功能约束；client_id 客户端编号；mms_err。 */
static int apply_leaf(IecModel *model, IecNode *node, const uint8_t *p, size_t n, const char *fc,
                      uint32_t client_id, int *mms_err) {
  uint8_t tag = p[0];
  const uint8_t *val;
  size_t len;
  IecRd rd;
  int reason = IEC_TRG_DCHG;
  /* 品质叶子按 qchg 通知，不能当成普通数据变化。 */
  if (node && node->name && strcmp(node->name, "q") == 0) reason = IEC_TRG_QCHG;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &len) != 0) return IEC_ERR_PARSE;
  if (rd.off != rd.n) return IEC_ERR_PARSE; /* 叶子 Data 后面不能剩半截 */
  if (blocked_by_bl(node)) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* SCL valKind=RO 的叶子不能经 SetDataValues 改。ValueHandling setToRO 时允许。
     valKind=Spec 由规范给定，即使 setToRO 也不能改。装置侧本地写节点仍可以。 */
  if (node->val_kind == 3 || (node->val_kind == 1 && !(model && model->set_to_ro))) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* stSeld 由选择状态机维护，客户端不能改。 */
  if (node->name && strcmp(node->name, "stSeld") == 0) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* 选择中或挂起操作时不能改 ctlModel、sboTimeout、sboClass、operTimeout、pulseConfig。 */
  if (ctl_cfg_node(node) && ctl_busy(model, node)) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* 别的客户端预留了 SGCB 时，不能写编辑组 SE。 */
  if (node->is_setting && fc && strcmp(fc, "SE") == 0) {
    int owner = iec_sg_resv_owner(model);
    if (owner && client_id && (uint32_t)owner != client_id) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return IEC_ERR_REJECT;
    }
  }
  if (node->kind == IEC_KIND_BOOL && tag == 0x83 && len == 1) { /* BOOLEAN 内容必须 1 字节 */
    int next = val[0] ? 1 : 0;
    if (node->is_setting) {
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      node->se_bool = next;
      node->se_valid = 1;
      return IEC_OK;
    }
    if (node->parent && strcmp(node->name, "ctlVal") == 0) {
      char ref[IEC_OBJREF_MAX];
      IecCtlCmd cmd;
      int cause = 0;
      int rc;
      if (object_ref(model, node, ref, sizeof(ref)) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
        return IEC_ERR_NOT_FOUND;
      }
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = next;
      cmd.client_id = client_id;
      cmd.ref = ref;
      rc = iec_control_operate(model, ref, &cmd, &cause);
      if (rc != IEC_OK) {
        note_fail(model, ref, &cmd, cause);
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      return IEC_OK;
    }
    if (node->b == next) reason = 0;
    node->b = next;
    if (node->is_setting && model) {
      int g;
      if (iec_sg_ensure(node) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_NOMEM;
      }
      g = iec_sg_index(node, 0);
      if (node->sg_bool) node->sg_bool[g] = next;
    }
  } else if (node->kind == IEC_KIND_FLOAT && tag == 0x87) {
    if (node->bit_len == 64) {
      uint64_t u;
      double dv;
      if (len != 9 || val[0] != 11) { /* FLOAT64：指数宽度 11，内容 9 字节 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      u = ((uint64_t)val[1] << 56) | ((uint64_t)val[2] << 48) | ((uint64_t)val[3] << 40) |
          ((uint64_t)val[4] << 32) | ((uint64_t)val[5] << 24) | ((uint64_t)val[6] << 16) |
          ((uint64_t)val[7] << 8) | val[8];
      memcpy(&dv, &u, 8);
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_d = dv;
        node->se_f = (float)dv;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->d = dv;
      node->f = (float)dv;
    } else {
      uint32_t u;
      float f;
      if (len != 5 || val[0] != 8) { /* FLOAT32：指数宽度 8，内容 5 字节 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      u = ((uint32_t)val[1] << 24) | ((uint32_t)val[2] << 16) | ((uint32_t)val[3] << 8) | val[4];
      memcpy(&f, &u, 4);
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_f = f;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->f = f;
    }
  } else if (node->kind == IEC_KIND_UINT && (tag == 0x85 || tag == 0x86)) {
    uint64_t uv64 = 0;
    if (node->bit_len == 128) {
      uint8_t be[16];
      if (iec_rd_uint128(val, len, be) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        memcpy(node->se_u128, be, 16);
        if (iec_u128_to_u64(be, &uv64) == 0) {
          node->se_u64 = uv64;
          node->se_u32 = (uint32_t)uv64;
        }
        node->se_valid = 1;
        return IEC_OK;
      }
      memcpy(node->u128, be, 16);
      if (iec_u128_to_u64(be, &uv64) == 0) {
        node->u64 = uv64;
        node->u32 = (uint32_t)uv64;
      }
    } else if (iec_rd_uint64(val, len, &uv64) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    } else if (node->bit_len == 64) {
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_u64 = uv64;
        node->se_u32 = (uint32_t)uv64;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->u64 = uv64;
      node->u32 = (uint32_t)uv64;
    } else {
      uint32_t uv;
      if (!iec_uint_fits(uv64, node->bit_len)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      uv = (uint32_t)uv64;
      if (uv <= 0x7fffffffu && !ctl_enum_ok(node, (int32_t)uv)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      if (uv > 0x7fffffffu && node->name &&
          (strcmp(node->name, "ctlModel") == 0 || strcmp(node->name, "sboClass") == 0 ||
           strcmp(node->name, "cmdQual") == 0)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_u32 = uv;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->u32 = uv;
    }
  } else if ((node->kind == IEC_KIND_INT || node->kind == IEC_KIND_ENUM) &&
             (tag == 0x85 || tag == 0x86 || tag == 0x0A)) {
    int64_t v64 = 0;
    if (node->bit_len == 128) {
      uint8_t be[16];
      if (iec_rd_int128(val, len, be) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        memcpy(node->se_i128, be, 16);
        if (iec_i128_to_i64(be, &v64) == 0) {
          node->se_i64 = v64;
          node->se_i32 = (int32_t)v64;
        }
        node->se_valid = 1;
        return IEC_OK;
      }
      memcpy(node->i128, be, 16);
      if (iec_i128_to_i64(be, &v64) == 0) {
        node->i64 = v64;
        node->i32 = (int32_t)v64;
      }
    } else if (iec_rd_int64(val, len, &v64) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    } else if (node->bit_len == 64) {
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_i64 = v64;
        node->se_i32 = (int32_t)v64;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->i64 = v64;
      node->i32 = (int32_t)v64;
    } else {
      int32_t v;
      if (!iec_int_fits(v64, node->bit_len)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      v = (int32_t)v64;
      if (!ctl_enum_ok(node, v)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_i32 = v;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->i32 = v;
    }
  } else if ((node->kind == IEC_KIND_VIS && tag == IEC_MMS_DATA_VIS) ||
             (node->kind == IEC_KIND_UTF8 && tag == IEC_MMS_DATA_UTF8)) {
    char *s = model ? iec_arena_str(model, "") : NULL;
    if ((int)len > iec_vis_cap(node)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (node->kind == IEC_KIND_UTF8 && !iec_utf8_ok(val, len)) { /* Unicode 必须是合法 UTF-8 */
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (node->kind == IEC_KIND_VIS && !iec_vis_charset_ok(val, len)) { /* VisibleString 只能 ISO 646 可打印 */
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (!model) return IEC_ERR_ARG;
    s = (char *)iec_arena_alloc(model, len + 1);
    if (!s) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return IEC_ERR_NOMEM;
    }
    memcpy(s, val, len);
    s[len] = 0;
    if (node->is_setting) {
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      node->se_vis = s;
      node->se_valid = 1;
      return IEC_OK;
    }
    node->vis = s;
  } else if (node->kind == IEC_KIND_UTC && tag == IEC_MMS_DATA_UTC && len == 8) { /* UtcTime 必须 8 字节 */
    if (node->is_setting) {
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      memcpy(node->se_utc, val, 8);
      node->se_valid = 1;
      return IEC_OK;
    }
    memcpy(node->utc, val, 8);
  } else if (node->kind == IEC_KIND_BTIME && (tag == IEC_MMS_DATA_BTIME || tag == IEC_MMS_DATA_UTC)) {
    uint8_t tmp[8];
    memset(tmp, 0, 8);
    if (tag == IEC_MMS_DATA_BTIME) {
      if (len != 4 && len != 6) { /* BinaryTime 只能 4 或 6 字节 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      iec_btime6_to_utc(val, len, tmp);
    } else if (len == 8) {
      memcpy(tmp, val, 8);
    } else {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (node->is_setting) {
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      memcpy(node->se_utc, tmp, 8);
      node->se_valid = 1;
      return IEC_OK;
    }
    memcpy(node->utc, tmp, 8);
  } else if (node->kind == IEC_KIND_OCTET && tag == IEC_MMS_DATA_OCTET) {
    if (iec_oct_cap(node) && len > (size_t)iec_oct_cap(node)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (iec_oct_fixed(node) && len != (size_t)iec_oct_cap(node)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE; /* MAC/EntryID/Octet6 必须刚好定长 */
    }
    if (node->is_setting) {
      uint8_t *s;
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      s = (uint8_t *)iec_arena_alloc(model, len ? len : 1);
      if (!s) return IEC_ERR_NOMEM;
      if (len) memcpy(s, val, len);
      node->se_oct = s;
      node->se_oct_len = (uint16_t)len;
      node->se_valid = 1;
      return IEC_OK;
    }
    if (!node->oct || len > node->oct_len) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    memcpy(node->oct, val, len);
    if (len < node->oct_len) memset(node->oct + len, 0, (size_t)(node->oct_len - len));
  } else if (node->kind == IEC_KIND_BITSTR && tag == IEC_MMS_DATA_BITSTR) {
    uint8_t raw[IEC_BITSTR_MAX / 8];
    int bl = 0;
    int nb;
    if (iec_rd_bitstr_bytes(val, len, raw, sizeof(raw), &bl) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (bl < 1 || bl > IEC_BITSTR_MAX) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (node->bit_len && bl && bl != (int)node->bit_len) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    nb = iec_bit_nbytes(bl);
    if (node->is_setting) {
      uint8_t *p;
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      p = (uint8_t *)iec_arena_alloc(model, (size_t)nb);
      if (!p) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_NOMEM;
      }
      memcpy(p, raw, (size_t)nb);
      node->se_bitb = p;
      node->se_bits = iec_bits_to_u32(p, bl);
      if (!node->bit_len) node->bit_len = (uint16_t)bl;
      node->se_valid = 1;
      return IEC_OK;
    }
    if (iec_node_put_bits(node, raw, bl) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
  } else {
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return IEC_ERR_TYPE;
  }
  iec_stamp(node);
  if (!reason && (iec_node_da_trg(node) & IEC_TRG_DUPD)) reason = IEC_TRG_DUPD;
  if (reason) iec_node_note_change(model, node, reason);
  return IEC_OK;
}

/* 对一个节点应用 MMS Data。Oper、SBOw、Cancel 按控制结构处理。
   model 模型句柄；node 数据节点；p 当前缓冲；n 长度或个数；fc 功能约束；client_id 客户端编号；mms_err。 */
int iec_apply_data(IecModel *model, IecNode *node, const uint8_t *p, size_t n, const char *fc,
                   uint32_t client_id, int *mms_err) {
  if (!node || !p || n == 0) return IEC_ERR_ARG;
  if (fc && strcmp(fc, iec_fc_name(IEC_FC_SR)) == 0) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_STATE;
  }
  /* 结构或数组自己标了 RO 或 Spec，整段写入都拒绝。Oper 走控制，不看 valKind。 */
  if ((node->val_kind == 1 || node->val_kind == 3) &&
      !(node->kind == IEC_KIND_STRUCT && node->name &&
        (strcmp(node->name, "Oper") == 0 || strcmp(node->name, "SBOw") == 0 ||
         strcmp(node->name, "Cancel") == 0 || strcmp(node->name, "SBO") == 0))) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  if (node->kind == IEC_KIND_STRUCT && node->name &&
      (strcmp(node->name, "Oper") == 0 || strcmp(node->name, "SBOw") == 0 || strcmp(node->name, "Cancel") == 0 ||
       strcmp(node->name, "SBO") == 0))
    return apply_control(model, node, p, n, client_id, mms_err);
  if (node->kind != IEC_KIND_STRUCT && node->kind != IEC_KIND_ARRAY) {
    int rc = apply_leaf(model, node, p, n, fc, client_id, mms_err);
    if (rc == IEC_OK && node->name &&
        (strcmp(node->name, "sboTimeout") == 0 || strcmp(node->name, "sboClass") == 0 ||
         strcmp(node->name, "operTimeout") == 0)) {
      char ref[IEC_OBJREF_MAX];
      if (object_ref(model, node, ref, sizeof(ref)) == 0) iec_ctl_refresh(model, ref);
    }
    return rc;
  }
  {
    IecRd rd;
    uint8_t tag;
    const uint8_t *val;
    size_t len;
    IecNode *c;
    rd.p = p;
    rd.n = n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &len) != 0) return IEC_ERR_PARSE;
    if (rd.off != rd.n) return IEC_ERR_PARSE; /* 结构/数组外壳后面不能剩半截 */
    if (node->kind == IEC_KIND_ARRAY && tag != 0xA1) {
      if (mms_err) *mms_err = IEC_MMS_DA_TYPE;
      return IEC_ERR_TYPE;
    }
    if (node->kind == IEC_KIND_STRUCT && tag != 0xA2) {
      if (mms_err) *mms_err = IEC_MMS_DA_TYPE;
      return IEC_ERR_TYPE;
    }
    rd.p = val;
    rd.n = len;
    rd.off = 0;
    c = node->child;
    while (c) {
      size_t start;
      uint8_t t2;
      const uint8_t *v2;
      size_t n2;
      int rc;
      /* 写 DO 时按 MMS 名里的 FC 跳过其它约束的子节点，与读结构过滤一致。 */
      if (node->kind == IEC_KIND_STRUCT && fc && fc[0] && !fc_ok(c, fc)) {
        c = c->next;
        continue;
      }
      if (rd.off >= rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      start = rd.off;
      if (iec_rd_tlv(&rd, &t2, &v2, &n2) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      rc = iec_apply_data(model, c, rd.p + start, rd.off - start, fc, client_id, mms_err);
      if (rc != IEC_OK) return rc;
      c = c->next;
    }
    if (rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_PARSE; /* 多出来的 Data 不能悄悄丢掉 */
    }
    return IEC_OK;
  }
}

/* 把一段 MMS Data 写进节点，不走控制。
   model 模型句柄；node 数据节点；p/n Data 字节。 */
int iec_data_apply(IecModel *model, IecNode *node, const uint8_t *p, size_t n) {
  return iec_apply_data(model, node, p, n, NULL, 0, NULL);
}

/* 找到可取代的值：布尔 stVal，或数据对象下的浮点。
   doo 数据对象。 */
static IecNode *sub_leaf(IecNode *doo) {
  IecNode *c;
  IecNode *g;
  IecNode *flt = NULL;
  if (!doo) return NULL;
  for (c = doo->child; c; c = c->next) {
    if (c->kind == IEC_KIND_BOOL && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_INT && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_UINT && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_VIS && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_UTF8 && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_UTC && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_BTIME && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_OCTET && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_BITSTR && c->name && strcmp(c->name, "stVal") == 0) return c;
    if (c->kind == IEC_KIND_FLOAT) flt = c;
    for (g = c->child; g && !flt; g = g->next)
      if (g->kind == IEC_KIND_FLOAT) flt = g;
  }
  return flt;
}

/* 数据对象能否被取代。 */
int iec_can_substitute(const IecNode *doo) {
  return sub_leaf((IecNode *)doo) != NULL;
}
/* 品质节点。浮点在 mag 下面时，q 在数据对象上。
   leaf。 */
static IecNode *quality_of(IecNode *leaf) {
  IecNode *p;
  IecNode *c;
  if (!leaf) return NULL;
  for (p = leaf->parent; p; p = p->parent) {
    for (c = p->child; c; c = c->next)
      if (c->name && strcmp(c->name, "q") == 0) return c;
  }
  return NULL;
}

/* 取代开关或取代值变了，通知值和品质。
   leaf。 */
static void sub_notify(IecNode *leaf) {
  IecNode *q;
  if (!leaf || !leaf->owner) return;
  iec_node_note_change(leaf->owner, leaf, IEC_TRG_DCHG);
  q = quality_of(leaf);
  if (q) iec_node_note_change(leaf->owner, q, IEC_TRG_QCHG);
}

/* 从布尔、浮点或包着浮点的结构里取出浮点。
   p 当前缓冲；n 长度或个数；out 输出。 */
static int take_sub_float(const uint8_t *p, size_t n, float *out) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0) return -1;
  if (rd.off != rd.n && !(tag & 0x20)) return -1;
  if ((tag & 0x20) && l) {
    if (rd.off != rd.n) return -1;
    rd.p = val;
    rd.n = l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || rd.off != rd.n) return -1;
  }
  if (tag != 0x87 || l < 5) return -1;
  {
    uint32_t u = ((uint32_t)val[1] << 24) | ((uint32_t)val[2] << 16) | ((uint32_t)val[3] << 8) | val[4];
    memcpy(out, &u, 4);
  }
  return 0;
}

/* 写请求里的 data 是一条 MMS Data TLV。结构则再剥一层。 */
static int take_data_tlv(const uint8_t *p, size_t n, uint8_t *tag, const uint8_t **val, size_t *l) {
  IecRd rd;
  if (!p || !tag || !val || !l) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, tag, val, l) != 0) return -1;
  if (*tag & 0x20) {
    if (rd.off != rd.n || !*l) return -1;
    rd.p = *val;
    rd.n = *l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, tag, val, l) != 0 || rd.off != rd.n) return -1;
    return 0;
  }
  return rd.off == rd.n ? 0 : -1;
}

/* 从写请求 Data TLV 取出 FLOAT64。 */
static int take_sub_double(const uint8_t *p, size_t n, double *out) {
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  uint64_t u;
  if (!out || take_data_tlv(p, n, &tag, &val, &l) != 0 || tag != 0x87 || l != 9 || val[0] != 11) return -1;
  u = ((uint64_t)val[1] << 56) | ((uint64_t)val[2] << 48) | ((uint64_t)val[3] << 40) | ((uint64_t)val[4] << 32) |
      ((uint64_t)val[5] << 24) | ((uint64_t)val[6] << 16) | ((uint64_t)val[7] << 8) | val[8];
  memcpy(out, &u, 8);
  return 0;
}

/* 从写请求 Data TLV 取出 UTC。BinaryTime 4/6 字节也收下。 */
static int take_sub_utc(const uint8_t *p, size_t n, uint8_t out[8]) {
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  if (!out || take_data_tlv(p, n, &tag, &val, &l) != 0) return -1;
  if (tag == 0x91 && l == 8) {
    memcpy(out, val, 8);
    return 0;
  }
  if (tag == 0x8C && (l == 4 || l == 6)) {
    iec_btime6_to_utc(val, l, out);
    return 0;
  }
  return -1;
}

/* 从写请求 Data TLV 取出 OCTET STRING。dst 可空，只量长度。 */
static int take_sub_octets(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *ln) {
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  if (!ln || take_data_tlv(p, n, &tag, &val, &l) != 0 || tag != 0x89) return -1;
  *ln = l;
  if (!dst) return 0;
  if (l > cap) return -1;
  if (l) memcpy(dst, val, l);
  return 0;
}

/* 按名字找逻辑节点。多个逻辑设备同名时用先找到的。
   model 模型句柄；name 名字。 */
static IecNode *find_ln_named(IecModel *model, const char *name) {
  int i;
  for (i = 0; i < model->nld; i++) {
    IecNode *n = iec_ld_find_ln(&model->lds[i], name);
    if (n) return n;
  }
  return NULL;
}

/* 读写取代。使能后过程值读数改为 subVal，品质带来源取代位。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；encoded；mms_err。 */
int iec_sub_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
                IecBuf *encoded, int *mms_err) {
  char ln[IEC_LN_NAME_MAX], name[IEC_MMS_ITEM_MAX];
  const char *attr = NULL;
  IecNode *doo;
  IecNode *leaf;
  int v = 0;
  if (!model || !item || !iec_item_has_fc(item, IEC_FC_SV)) return 1;
  if (iec_mms_attr(item, iec_fc_name(IEC_FC_SV), ln, sizeof(ln), name, sizeof(name), &attr) != 0) return 1;
  doo = iec_node_child_named(find_ln_named(model, ln), name);
  leaf = sub_leaf(doo);
  if (!leaf) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  if (strcmp(attr, "subEna") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, leaf->sub_on);
      return 0;
    }
    if (iec_mms_bool(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (leaf->sub_on != (v ? 1 : 0)) {
      leaf->sub_on = v ? 1 : 0;
      sub_notify(leaf);
    }
    return 0;
  }
  if (strcmp(attr, "subVal") == 0) {
    if (leaf->kind == IEC_KIND_BOOL) {
      if (!is_write) {
        if (encoded) iec_buf_bool(encoded, 0x83, leaf->sub_bool);
        return 0;
      }
      if (iec_mms_bool(data, data_n, &v) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      leaf->sub_bool = v ? 1 : 0;
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_FLOAT) {
      float f = 0;
      double d = 0;
      if (!is_write) {
        if (encoded) {
          if (leaf->bit_len == 64) iec_buf_float64(encoded, 0x87, leaf->sub_d);
          else {
            size_t at = iec_buf_open(encoded, 0xA2);
            iec_buf_float(encoded, 0x87, leaf->sub_f);
            iec_buf_close(encoded, at);
          }
        }
        return 0;
      }
      if (leaf->bit_len == 64) {
        if (take_sub_double(data, data_n, &d) != 0) { /* 写请求是 Data TLV，不是 Read 响应 */
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        leaf->sub_d = d;
        leaf->sub_f = (float)d;
      } else {
        if (take_sub_float(data, data_n, &f) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        leaf->sub_f = f;
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_INT || leaf->kind == IEC_KIND_ENUM) {
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      int64_t iv64 = 0;
      if (!is_write) {
        if (encoded) {
          if (leaf->bit_len == 128) iec_buf_int128(encoded, 0x85, leaf->sub_i128);
          else if (leaf->bit_len == 64) iec_buf_int64(encoded, 0x85, leaf->sub_i64);
          else iec_buf_int(encoded, 0x85, leaf->sub_i32);
        }
        return 0;
      }
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (leaf->bit_len == 128) {
        if (iec_rd_int128(val, l, leaf->sub_i128) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        if (iec_i128_to_i64(leaf->sub_i128, &iv64) == 0) {
          leaf->sub_i64 = iv64;
          leaf->sub_i32 = (int32_t)iv64;
        }
        if (leaf->sub_on) sub_notify(leaf);
        return 0;
      }
      if (iec_rd_int64(val, l, &iv64) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (leaf->bit_len == 64) {
        leaf->sub_i64 = iv64;
        leaf->sub_i32 = (int32_t)iv64;
      } else {
        if (!iec_int_fits(iv64, leaf->bit_len)) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        leaf->sub_i32 = (int32_t)iv64;
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_UINT) {
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      uint64_t uv64 = 0;
      if (!is_write) {
        if (encoded) {
          if (leaf->bit_len == 128) iec_buf_uint128(encoded, 0x86, leaf->sub_u128);
          else if (leaf->bit_len == 64) iec_buf_uint64(encoded, 0x86, leaf->sub_u64);
          else iec_buf_uint(encoded, 0x86, leaf->sub_u32);
        }
        return 0;
      }
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (leaf->bit_len == 128) {
        if (iec_rd_uint128(val, l, leaf->sub_u128) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        if (iec_u128_to_u64(leaf->sub_u128, &uv64) == 0) {
          leaf->sub_u64 = uv64;
          leaf->sub_u32 = (uint32_t)uv64;
        }
        if (leaf->sub_on) sub_notify(leaf);
        return 0;
      }
      if (iec_rd_uint64(val, l, &uv64) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (leaf->bit_len == 64) {
        leaf->sub_u64 = uv64;
        leaf->sub_u32 = (uint32_t)uv64;
      } else {
        if (!iec_uint_fits(uv64, leaf->bit_len)) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        leaf->sub_u32 = (uint32_t)uv64;
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_UTC || leaf->kind == IEC_KIND_BTIME) {
      uint8_t u[8];
      if (!is_write) {
        if (encoded) {
          if (leaf->kind == IEC_KIND_BTIME) iec_buf_btime6(encoded, IEC_MMS_DATA_BTIME, leaf->sub_utc);
          else iec_buf_utc(encoded, IEC_MMS_DATA_UTC, leaf->sub_utc);
        }
        return 0;
      }
      if (take_sub_utc(data, data_n, u) != 0) { /* 写请求是 Data TLV，不是 Read 响应 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      memcpy(leaf->sub_utc, u, 8);
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_OCTET) {
      uint8_t *tmp = NULL;
      size_t ln = 0;
      if (!is_write) {
        if (encoded)
          iec_buf_tlv(encoded, IEC_MMS_DATA_OCTET, leaf->sub_oct, leaf->sub_oct ? leaf->sub_oct_len : 0);
        return 0;
      }
      if (take_sub_octets(data, data_n, NULL, 0, &ln) != 0) { /* 写请求是 Data TLV，不是 Read 响应 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      tmp = (uint8_t *)malloc(ln ? ln : 1);
      if (!tmp) return -1;
      if (ln && take_sub_octets(data, data_n, tmp, ln, &ln) != 0) {
        free(tmp);
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if ((iec_oct_cap(leaf) && ln > (size_t)iec_oct_cap(leaf)) || ln > 65535u) {
        free(tmp);
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (iec_oct_fixed(leaf) && ln != (size_t)iec_oct_cap(leaf)) {
        free(tmp);
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1; /* MAC/EntryID/Octet6 取代也必须定长 */
      }
      {
        uint8_t *s = (uint8_t *)iec_arena_alloc(leaf->owner, ln ? ln : 1);
        if (!s) {
          free(tmp);
          return -1;
        }
        if (ln) memcpy(s, tmp, ln);
        leaf->sub_oct = s;
        leaf->sub_oct_len = (uint16_t)ln;
      }
      free(tmp);
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_BITSTR) {
      uint32_t bits = 0;
      int nbit = leaf->bit_len ? leaf->bit_len : 2;
      if (!is_write) {
        if (nbit > 32 && leaf->sub_bitb) iec_buf_bitstr_bytes(encoded, IEC_MMS_DATA_BITSTR, leaf->sub_bitb, nbit);
        else if (encoded) iec_buf_bitstr(encoded, IEC_MMS_DATA_BITSTR, leaf->sub_bits, nbit);
        return 0;
      }
      {
        uint8_t raw[IEC_BITSTR_MAX / 8];
        int bl = 0;
        uint8_t tag;
        const uint8_t *val;
        size_t l;
        /* data 是一条 MMS Data TLV，直接解开位串。 */
        if (take_data_tlv(data, data_n, &tag, &val, &l) != 0 || tag != 0x84) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
        if (iec_rd_bitstr_bytes(val, l, raw, sizeof(raw), &bl) != 0 || bl < 1) {
          if (iec_rd_bitstr(val, l, &bits, NULL) != 0) {
            if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
            return -1;
          }
          bl = leaf->bit_len ? (int)leaf->bit_len : 2;
          iec_bits_from_u32(raw, bits, bl > 32 ? 32 : bl);
        }
        if (iec_node_substitute_bitstr_bytes(leaf, leaf->sub_on, raw, bl, leaf->sub_q) != IEC_OK) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return -1;
        }
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_VIS) {
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      if (!is_write) {
        if (encoded) iec_buf_vis(encoded, 0x8A, leaf->sub_vis ? leaf->sub_vis : "");
        return 0;
      }
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8A || rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if ((int)l > iec_vis_cap(leaf)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      {
        char *s = (char *)iec_arena_alloc(leaf->owner, l + 1);
        if (!s) return -1;
        memcpy(s, val, l);
        s[l] = 0;
        leaf->sub_vis = s;
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (leaf->kind == IEC_KIND_UTF8) {
      IecRd rd;
      uint8_t tag;
      const uint8_t *val;
      size_t l;
      if (!is_write) {
        if (encoded) iec_buf_vis(encoded, IEC_MMS_DATA_UTF8, leaf->sub_vis ? leaf->sub_vis : "");
        return 0;
      }
      rd.p = data;
      rd.n = data_n;
      rd.off = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != IEC_MMS_DATA_UTF8 && tag != IEC_MMS_DATA_VIS) ||
          rd.off != rd.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if ((int)l > iec_vis_cap(leaf)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      {
        char *s = (char *)iec_arena_alloc(leaf->owner, l + 1);
        if (!s) return -1;
        memcpy(s, val, l);
        s[l] = 0;
        leaf->sub_vis = s;
      }
      if (leaf->sub_on) sub_notify(leaf);
      return 0;
    }
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return -1;
  }
  if (strcmp(attr, "subQ") == 0) {
    IecRd rd;
    uint8_t tag;
    const uint8_t *val;
    size_t l;
    uint32_t bits = 0;
    if (!is_write) {
      if (encoded) iec_buf_bitstr(encoded, 0x84, leaf->sub_q, 13);
      return 0;
    }
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x84 || iec_rd_bitstr(val, l, &bits, NULL) != 0 ||
        rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    leaf->sub_q = (uint16_t)bits;
    if (leaf->sub_on) sub_notify(leaf);
    return 0;
  }
  if (strcmp(attr, "subID") == 0) {
    IecRd rd;
    uint8_t tag;
    const uint8_t *val;
    size_t l;
    char *s;
    if (!is_write) {
      if (encoded) iec_buf_vis(encoded, 0x8A, leaf->sub_id ? leaf->sub_id : "");
      return 0;
    }
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8A || l > 64 || rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    s = (char *)iec_arena_alloc(leaf->owner, l + 1);
    if (!s) return -1;
    memcpy(s, val, l);
    s[l] = 0;
    leaf->sub_id = s;
    return 0;
  }
  if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
  return -1;
}

