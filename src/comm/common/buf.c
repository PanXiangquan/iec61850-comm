/* BER 编解码。长度固定占两个字节，方便先写后回填。
   多字节数按数值移位组成大端，x86、ARM、大端机结果一致。 */
#include "comm/model.h"

#include <stdlib.h>
#include <string.h>

/* 保证缓冲区还能再写入 n 字节，空间不够就按两倍扩容。
   b BER 缓冲；n 长度或个数。 */
int iec_buf_reserve(IecBuf *b, size_t n) {
  size_t cap;
  uint8_t *p;
  if (b->err) return -1;
  if (b->len + n <= b->cap) return 0;
  cap = b->cap ? b->cap : 256;
  while (b->len + n > cap) {
    if (cap > 1024 * 1024) return -1;
    cap *= 2;
  }
  p = (uint8_t *)realloc(b->data, cap);
  if (!p) return -1;
  b->data = p;
  b->cap = cap;
  return 0;
}

/* 释放缓冲区本身，不释放 IecBuf 结构。
   b BER 缓冲。 */
void iec_buf_free(IecBuf *b) {
  free(b->data);
  b->data = NULL;
  b->len = 0;
  b->cap = 0;
  b->err = 0;
}

/* 追加一个字节。
   b BER 缓冲；v 写入值。 */
int iec_buf_u8(IecBuf *b, uint8_t v) {
  if (iec_buf_reserve(b, 1) != 0) return -1;
  b->data[b->len++] = v;
  return 0;
}

/* 追加一段原始字节。
   b BER 缓冲；p 当前缓冲；n 长度或个数。 */
int iec_buf_bytes(IecBuf *b, const void *p, size_t n) {
  if (iec_buf_reserve(b, n) != 0) return -1;
  if (n) memcpy(b->data + b->len, p, n);
  b->len += n;
  return 0;
}

/* 写下标签和两字节长度占位，返回长度字段的位置，供 close 回填。
   b BER 缓冲；tag 元素名。 */
size_t iec_buf_open(IecBuf *b, uint8_t tag) {
  size_t at = b->len;
  if (iec_buf_u8(b, tag) != 0) return (size_t)-1;
  /* 0x82 = 长形式、后面固定 2 字节长度，先写 0 再由 close 回填。 */
  if (iec_buf_u8(b, 0x82) != 0) return (size_t)-1;
  if (iec_buf_u8(b, 0) != 0) return (size_t)-1;
  if (iec_buf_u8(b, 0) != 0) return (size_t)-1;
  return at;
}

/* 按实际内容回填长度。长度不超过 65535。
   b BER 缓冲；at 长度占位位置。 */
void iec_buf_close(IecBuf *b, size_t at) {
  size_t content;
  if (!b || at == (size_t)-1) return;
  if (!b->data || b->len < at + 4) {
    b->err = 1;
    return;
  }
  content = b->len - (at + 4); /* 跳过 tag + 0x82 + 两字节长度 */
  if (content > 65535) {
    b->err = 1; /* 两字节长度装不下，整次编码作废 */
    return;
  }
  b->data[at + 2] = (uint8_t)((content >> 8) & 0xff);
  b->data[at + 3] = (uint8_t)(content & 0xff);
}

/* 写一个定长 TLV。
   b BER 缓冲；tag BER 标签；p 当前缓冲；n 长度或个数。 */
int iec_buf_tlv(IecBuf *b, uint8_t tag, const void *p, size_t n) {
  size_t at = iec_buf_open(b, tag);
  if (at == (size_t)-1) return -1;
  if (iec_buf_bytes(b, p, n) != 0) return -1;
  iec_buf_close(b, at);
  return 0;
}

/* 无符号整数按大端压缩编码，去掉前导 0。
   b BER 缓冲；tag BER 标签；v 写入值。 */
int iec_buf_uint(IecBuf *b, uint8_t tag, uint32_t v) {
  uint8_t tmp[5];
  int n = 0;
  int i;
  if (v == 0) {
    tmp[0] = 0;
    return iec_buf_tlv(b, tag, tmp, 1);
  }
  for (i = 3; i >= 0; i--) {
    uint8_t byte = (uint8_t)((v >> (i * 8)) & 0xff);
    if (n == 0 && byte == 0) continue; /* 去掉前导 0 */
    if (n == 0 && (byte & 0x80)) tmp[n++] = 0; /* 最高位为 1 时前面垫 0，避免被当成负数 */
    tmp[n++] = byte;
  }
  return iec_buf_tlv(b, tag, tmp, (size_t)n);
}

/* 无符号 64 位整数，去掉前导 0；最高位为 1 时垫 0x00。 */
int iec_buf_uint64(IecBuf *b, uint8_t tag, uint64_t v) {
  uint8_t tmp[9];
  int n = 0;
  int i;
  if (v == 0) {
    tmp[0] = 0;
    return iec_buf_tlv(b, tag, tmp, 1);
  }
  for (i = 7; i >= 0; i--) {
    uint8_t byte = (uint8_t)((v >> (i * 8)) & 0xff);
    if (n == 0 && byte == 0) continue;
    if (n == 0 && (byte & 0x80)) tmp[n++] = 0;
    tmp[n++] = byte;
  }
  return iec_buf_tlv(b, tag, tmp, (size_t)n);
}

/* 无符号 128 位整数。be 为 16 字节大端；去掉前导 0，最高位为 1 时垫 0x00。 */
int iec_buf_uint128(IecBuf *b, uint8_t tag, const uint8_t be[16]) {
  uint8_t tmp[17];
  int i, n = 0;
  if (!be) return IEC_ERR_ARG;
  for (i = 0; i < 16; i++) {
    if (n == 0 && be[i] == 0) continue;
    if (n == 0 && (be[i] & 0x80)) tmp[n++] = 0;
    tmp[n++] = be[i];
  }
  if (n == 0) {
    tmp[0] = 0;
    n = 1;
  }
  return iec_buf_tlv(b, tag, tmp, (size_t)n);
}

/* 把 UINT64 扩成 16 字节大端 INT128U。 */
void iec_u128_from_u64(uint8_t be[16], uint64_t v) {
  int i;
  if (!be) return;
  memset(be, 0, 8);
  for (i = 0; i < 8; i++) be[8 + i] = (uint8_t)(v >> (56 - i * 8));
}

/* 16 字节大端 INT128U 收成 UINT64，超出则失败。 */
int iec_u128_to_u64(const uint8_t be[16], uint64_t *out) {
  uint64_t u = 0;
  int i;
  if (!be || !out) return -1;
  for (i = 0; i < 8; i++) {
    if (be[i] != 0) return -1;
  }
  for (i = 0; i < 8; i++) u = (u << 8) | be[8 + i];
  *out = u;
  return 0;
}

/* 定长无符号 INTEGER。width 常用 4（Ed2.1 GOOSE）。
   b 缓冲；tag；v；width 字节数 1–4。 */
int iec_buf_uint_fixed(IecBuf *b, uint8_t tag, uint32_t v, int width) {
  uint8_t tmp[5];
  int n;
  int i;
  if (width < 1) width = 1;
  if (width > 4) width = 4;
  n = 0;
  if ((v >> ((width - 1) * 8)) & 0x80u) tmp[n++] = 0;
  for (i = width - 1; i >= 0; i--) tmp[n++] = (uint8_t)((v >> (i * 8)) & 0xff);
  return iec_buf_tlv(b, tag, tmp, (size_t)n);
}

/* 有符号整数按大端编码，保留符号位。
   b BER 缓冲；tag BER 标签；v 写入值。 */
int iec_buf_int(IecBuf *b, uint8_t tag, int32_t v) {
  uint32_t u = (uint32_t)v;
  uint8_t tmp[4];
  int n = 4;
  int i;
  tmp[0] = (uint8_t)(u >> 24);
  tmp[1] = (uint8_t)(u >> 16);
  tmp[2] = (uint8_t)(u >> 8);
  tmp[3] = (uint8_t)u;
  /* 正数去前导 0x00、负数去前导 0xFF，但必须留下符号位所在字节。 */
  for (i = 0; i < 3; i++) {
    if (tmp[0] == 0x00 && (tmp[1] & 0x80) == 0) {
      memmove(tmp, tmp + 1, 3);
      n--;
    } else if (tmp[0] == 0xff && (tmp[1] & 0x80) != 0) {
      memmove(tmp, tmp + 1, 3);
      n--;
    } else break;
  }
  return iec_buf_tlv(b, tag, tmp, (size_t)n);
}

/* 有符号 64 位整数，BER 最短大端，保留符号位。 */
int iec_buf_int64(IecBuf *b, uint8_t tag, int64_t v) {
  uint64_t u = (uint64_t)v;
  uint8_t tmp[8];
  int n = 8;
  int i;
  for (i = 0; i < 8; i++) tmp[i] = (uint8_t)(u >> (56 - i * 8));
  while (n > 1) {
    if (tmp[0] == 0x00 && (tmp[1] & 0x80) == 0) {
      memmove(tmp, tmp + 1, (size_t)(n - 1));
      n--;
    } else if (tmp[0] == 0xff && (tmp[1] & 0x80) != 0) {
      memmove(tmp, tmp + 1, (size_t)(n - 1));
      n--;
    } else
      break;
  }
  return iec_buf_tlv(b, tag, tmp, (size_t)n);
}

/* 有符号 128 位整数，BER 最短大端，保留符号位。be 为大端 16 字节。 */
int iec_buf_int128(IecBuf *b, uint8_t tag, const uint8_t be[16]) {
  uint8_t tmp[16];
  int n = 16;
  if (!be) return IEC_ERR_ARG;
  memcpy(tmp, be, 16);
  while (n > 1) {
    if (tmp[0] == 0x00 && (tmp[1] & 0x80) == 0) {
      memmove(tmp, tmp + 1, (size_t)(n - 1));
      n--;
    } else if (tmp[0] == 0xff && (tmp[1] & 0x80) != 0) {
      memmove(tmp, tmp + 1, (size_t)(n - 1));
      n--;
    } else
      break;
  }
  return iec_buf_tlv(b, tag, tmp, (size_t)n);
}

/* 把 INT64 扩成 16 字节大端补码。 */
void iec_i128_from_i64(uint8_t be[16], int64_t v) {
  uint64_t u = (uint64_t)v;
  int i;
  if (!be) return;
  memset(be, (v < 0) ? 0xff : 0, 8);
  for (i = 0; i < 8; i++) be[8 + i] = (uint8_t)(u >> (56 - i * 8));
}

/* 16 字节大端补码收成 INT64，超出则失败。 */
int iec_i128_to_i64(const uint8_t be[16], int64_t *out) {
  uint64_t u = 0;
  int i;
  uint8_t fill;
  if (!be || !out) return -1;
  fill = (be[8] & 0x80) ? 0xff : 0;
  for (i = 0; i < 8; i++) {
    if (be[i] != fill) return -1;
  }
  for (i = 0; i < 8; i++) u = (u << 8) | be[8 + i];
  *out = (int64_t)u;
  return 0;
}

/* 把大端字节还原成 16 字节 INT128。1～16 字节，按符号位扩展。 */
int iec_rd_int128(const uint8_t *p, size_t n, uint8_t be[16]) {
  if (!p || !be || n == 0 || n > 16) return -1;
  memset(be, (p[0] & 0x80) ? 0xff : 0, 16);
  memcpy(be + (16 - n), p, n);
  return 0;
}

/* 布尔值编成一个字节。
   b BER 缓冲；tag BER 标签；v 写入值。 */
int iec_buf_bool(IecBuf *b, uint8_t tag, int v) {
  uint8_t x = v ? 1 : 0;
  return iec_buf_tlv(b, tag, &x, 1);
}

/* 可见字符串，不含结尾 0。
   b BER 缓冲；tag BER 标签；s 可见字符串。 */
int iec_buf_vis(IecBuf *b, uint8_t tag, const char *s) {
  size_t n = s ? strlen(s) : 0;
  return iec_buf_tlv(b, tag, s ? s : "", n);
}

/* MMS 浮点：先写指数宽度 8，再写 IEEE754 大端。移位按数值进行，不依赖 CPU 字节序。
   b BER 缓冲；tag BER 标签；v 写入值。 */
int iec_buf_float(IecBuf *b, uint8_t tag, float v) {
  uint8_t raw[5];
  uint32_t u;
  memcpy(&u, &v, 4); /* 本机 float 位型，再按数值右移写成大端，不依赖 CPU 字节序 */
  raw[0] = 8; /* 指数宽度 8 位，后面 4 字节是 IEEE754 */
  raw[1] = (uint8_t)(u >> 24);
  raw[2] = (uint8_t)(u >> 16);
  raw[3] = (uint8_t)(u >> 8);
  raw[4] = (uint8_t)u;
  return iec_buf_tlv(b, tag, raw, 5);
}

/* MMS FLOAT64：指数宽度 11，再 8 字节 IEEE754 大端。 */
int iec_buf_float64(IecBuf *b, uint8_t tag, double v) {
  uint8_t raw[9];
  uint64_t u;
  memcpy(&u, &v, 8);
  raw[0] = 11;
  raw[1] = (uint8_t)(u >> 56);
  raw[2] = (uint8_t)(u >> 48);
  raw[3] = (uint8_t)(u >> 40);
  raw[4] = (uint8_t)(u >> 32);
  raw[5] = (uint8_t)(u >> 24);
  raw[6] = (uint8_t)(u >> 16);
  raw[7] = (uint8_t)(u >> 8);
  raw[8] = (uint8_t)u;
  return iec_buf_tlv(b, tag, raw, 9);
}

/* 位串。内容第一字节是未使用的位数，bit 0 放在第一个数据字节的最高位。
   b BER 缓冲；tag BER 标签；bits 位串；bit_len 位数。 */
int iec_buf_bitstr(IecBuf *b, uint8_t tag, uint32_t bits, int bit_len) {
  int nbytes;
  int unused;
  uint8_t raw[8];
  int i;
  if (bit_len < 0) bit_len = 0;
  if (bit_len > 32) bit_len = 32;
  nbytes = (bit_len + 7) / 8;
  unused = nbytes * 8 - bit_len;
  raw[0] = (uint8_t)unused; /* BER 位串：第一字节是最后一个字节里未用的位数 */
  for (i = 0; i < nbytes; i++) raw[1 + i] = 0;
  /* 库内部 bit0 对应报文第一位，所以写到数据字节的最高位再往右排。 */
  for (i = 0; i < bit_len; i++) {
    if (bits & (1u << i)) raw[1 + (i / 8)] |= (uint8_t)(0x80 >> (i % 8));
  }
  return iec_buf_tlv(b, tag, raw, (size_t)(1 + nbytes));
}

/* 任意长度位串。bytes 已按“第一位在最高位”排好。
   b BER 缓冲；tag BER 标签；bytes 位内容；bit_len 位数。 */
int iec_buf_bitstr_bytes(IecBuf *b, uint8_t tag, const uint8_t *bytes, int bit_len) {
  int nbytes;
  int unused;
  uint8_t *raw;
  int rc;
  if (bit_len < 0) bit_len = 0;
  nbytes = (bit_len + 7) / 8;
  raw = (uint8_t *)malloc((size_t)nbytes + 1);
  if (!raw) return -1;
  unused = nbytes * 8 - bit_len;
  raw[0] = (uint8_t)unused;
  memset(raw + 1, 0, (size_t)nbytes);
  if (bytes && nbytes) memcpy(raw + 1, bytes, (size_t)nbytes);
  if (nbytes && unused) raw[nbytes] &= (uint8_t)~((1u << unused) - 1u); /* 未用位清零 */
  rc = iec_buf_tlv(b, tag, raw, (size_t)(1 + nbytes));
  free(raw);
  return rc;
}

/* 写入 8 字节 UTC。
   b BER 缓冲；tag BER 标签；utc 8 字节 UTC。 */
int iec_buf_utc(IecBuf *b, uint8_t tag, const uint8_t utc[8]) {
  return iec_buf_tlv(b, tag, utc, 8);
}

/* PHYCOMADDR 结构。
   b BER 缓冲；mac 目的 MAC；prio VLAN 优先级；vlan VLAN；appid APPID。 */
int iec_buf_phyaddr(IecBuf *b, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid) {
  size_t st;
  uint8_t z[6];
  memset(z, 0, sizeof(z));
  st = iec_buf_open(b, 0xA2);
  iec_buf_tlv(b, 0x89, mac ? mac : z, 6);
  iec_buf_uint(b, 0x86, prio);
  iec_buf_uint(b, 0x86, vlan);
  iec_buf_uint(b, 0x86, appid);
  iec_buf_close(b, st);
  return 0;
}

/* PRIORITY 0–7，VLAN-ID 0–4095。 */
int iec_phyaddr_valid(const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid) {
  (void)appid;
  if (!mac) return 0;
  if (prio > 7) return 0;     /* 802.1Q PCP */
  if (vlan > 4095) return 0; /* 12 位 VLAN-ID */
  return 1;
}

/* 从 MMS Data 里解开 PHYCOMADDR。须有 6 字节 Addr 和三个无符号整数；PRIORITY>7 或 VLAN-ID>4095 失败。
   p 当前缓冲；n 长度或个数；mac 目的 MAC；prio VLAN 优先级；vlan VLAN；appid APPID。 */
int iec_rd_phyaddr(const uint8_t *p, size_t n, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  uint32_t u = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0xA2) return -1;
  if (rd.off != rd.n) return -1; /* PHYCOMADDR 后面不能剩半截 */
  rd.p = val;
  rd.n = l;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x89 || l != 6) return -1;
  if (mac) memcpy(mac, val, 6);
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0 || u > 7)
    return -1;
  if (prio) *prio = (uint8_t)u;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0 || u > 4095)
    return -1;
  if (vlan) *vlan = (uint16_t)u;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0 ||
      u > 0xffffu)
    return -1;
  if (appid) *appid = (uint16_t)u;
  if (rd.off != rd.n) return -1;
  return 0;
}

/* 1970-01-01 到 1984-01-01 是 5113 天。报告的 TimeOfEntry 用这个起点。
   b BER 缓冲；tag BER 标签；utc 8 字节 UTC。 */
int iec_buf_btime6(IecBuf *b, uint8_t tag, const uint8_t utc[8]) {
  uint32_t sec = 0;
  uint32_t frac = 0;
  uint32_t days;
  uint32_t ms;
  uint16_t day1984;
  uint8_t raw[6];
  int i;
  if (!utc) return -1;
  for (i = 0; i < 4; i++) sec = (sec << 8) | utc[i];
  for (i = 0; i < 3; i++) frac = (frac << 8) | utc[4 + i];
  days = sec / 86400u;
  /* UTC 分数是 2^-24 秒，换成当天毫秒。 */
  ms = (sec % 86400u) * 1000u + (uint32_t)(((uint64_t)frac * 1000ull) / 16777216ull);
  day1984 = days >= 5113u ? (uint16_t)(days - 5113u) : 0; /* Unix 日减去到 1984-01-01 的 5113 天 */
  raw[0] = (uint8_t)(ms >> 24);
  raw[1] = (uint8_t)(ms >> 16);
  raw[2] = (uint8_t)(ms >> 8);
  raw[3] = (uint8_t)ms;
  raw[4] = (uint8_t)(day1984 >> 8);
  raw[5] = (uint8_t)day1984;
  return iec_buf_tlv(b, tag, raw, 6);
}

/* BinaryTime 内容（当天毫秒 + 自 1984-01-01 天数）转回 UTC 秒字段。 */
void iec_btime6_to_utc(const uint8_t *raw, size_t n, uint8_t utc[8]) {
  uint32_t ms = 0, sec;
  uint16_t day = 0;
  if (!utc) return;
  memset(utc, 0, 8);
  if (!raw || n < 4) return;
  ms = ((uint32_t)raw[0] << 24) | ((uint32_t)raw[1] << 16) | ((uint32_t)raw[2] << 8) | raw[3];
  if (n >= 6) day = (uint16_t)((raw[4] << 8) | raw[5]);
  sec = (uint32_t)(day + 5113u) * 86400u + ms / 1000u;
  utc[0] = (uint8_t)(sec >> 24);
  utc[1] = (uint8_t)(sec >> 16);
  utc[2] = (uint8_t)(sec >> 8);
  utc[3] = (uint8_t)sec;
}

/* 读长度，短形式或 0x81/0x82 长形式。
   r；n 长度或个数。 */
static int rd_len(IecRd *r, size_t *n) {
  uint8_t l;
  int nbytes;
  int i;
  if (r->off >= r->n) return -1;
  l = r->p[r->off++];
  if (l & 0x80) { /* 最高位置位：后面跟 nbytes 字节的长度 */
    nbytes = l & 0x7f;
    if (nbytes <= 0 || nbytes > 3) return -1;
    if (r->off + (size_t)nbytes > r->n) return -1;
    *n = 0;
    for (i = 0; i < nbytes; i++) *n = (*n << 8) | r->p[r->off++];
  } else {
    *n = l;
  }
  return 0;
}

/* 读取一个 TLV，同时接受短形式和长形式长度。高位标签跳过编号字节。
   r；tag BER 标签；val TLV 值；len 字节长度。 */
void iec_copy_vis(const uint8_t *p, size_t n, char *dst, size_t cap) {
  if (!dst || !cap) return;
  if (!p) {
    dst[0] = 0;
    return;
  }
  if (n >= cap) n = cap - 1;
  memcpy(dst, p, n);
  dst[n] = 0;
}

/* 拷贝可见字符串。装不下或缓冲为空时失败，不截断。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量。 */
int iec_copy_vis_fit(const uint8_t *p, size_t n, char *dst, size_t cap) {
  if (!dst || cap == 0) return -1;
  if (!p) {
    dst[0] = 0;
    return 0;
  }
  if (n >= cap) {
    dst[0] = 0;
    return -1;
  }
  memcpy(dst, p, n);
  dst[n] = 0;
  return 0;
}

/* 拷贝以 0 结尾的可见字符串。装不下失败，不截断。
   dst 调用方缓冲；cap 缓冲容量；src 源串，空则写成空串。 */
int iec_copy_str_fit(char *dst, size_t cap, const char *src) {
  size_t n;
  if (!dst || cap == 0) return -1;
  dst[0] = 0;
  if (!src) return 0;
  n = strlen(src);
  if (n >= cap) return -1;
  memcpy(dst, src, n + 1);
  return 0;
}

/* 按 $ 切开，最多 max 段。 */
int iec_split_dollar(char *s, char **p, int max) {
  int n = 0;
  char *tok = s;
  if (!s || !p || max <= 0) return 0;
  while (n < max && tok && *tok) {
    char *d = strchr(tok, '$');
    p[n++] = tok;
    if (!d) break;
    *d = 0;
    tok = d + 1;
  }
  return n;
}

/* 统计字符串里 $ 的个数。 */
int iec_dollar_count(const char *s) {
  int n = 0;
  if (!s) return 0;
  for (; *s; s++)
    if (*s == '$') n++;
  return n;
}

/* 读第一个 TLV，标签须为 want。 */
int iec_rd_want(const uint8_t *p, size_t n, uint8_t want, const uint8_t **val, size_t *l) {
  IecRd rd;
  uint8_t tag;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, val, l) != 0 || tag != want) return -1;
  if (rd.off != rd.n) return -1; /* Data 后面不能剩半截 */
  return 0;
}

/* 第一个 INTEGER；没有 TLV 时按整段内容解释。 */
int iec_rd_int_body(const uint8_t *p, size_t n, int32_t *out) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) == 0 && tag == IEC_ASN_INTEGER) {
    if (rd.off != rd.n) return -1; /* 整数后面不能剩半截 */
    return iec_rd_int(v, l, out);
  }
  return iec_rd_int(p, n, out);
}

/* 深度优先：可见串 IEC_ASN_VISIBLE / IEC_ASN_GRAPHIC 交给 fn；构造类型继续往里走。 */
void iec_mms_walk_vis(const uint8_t *p, size_t n, void (*fn)(uint8_t tag, const uint8_t *v, size_t l, void *u),
                      void *u) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  if (!fn) return;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == IEC_ASN_VISIBLE || tag == IEC_ASN_GRAPHIC) fn(tag, v, l, u);
    else if (tag & 0x20) iec_mms_walk_vis(v, l, fn, u);
  }
  /* 半截 TLV 由调用方 ber_complete 判定；这里只收集能完整读出的名字。 */
}

/* 每模型可选 FileRead 块长。0 表示缺省 IEC_FILE_CHUNK。不改 IecModel 布局。 */
static const IecModel *g_fchunk_m[16];
static size_t g_fchunk_n[16];
static void *g_fchunk_lock;

/* 旁表跨模型共用，进出都要拿这把锁。 */
static void fchunk_lock(void) { iec_lock_slot(&g_fchunk_lock); }

static void fchunk_unlock(void) { iec_lock_leave(g_fchunk_lock); }

/* 该模型当前 FileRead 块长。未设置时为 4096。 */
size_t iec_file_chunk_of(const IecModel *model) {
  int i;
  size_t n = IEC_FILE_CHUNK;
  if (!model) return IEC_FILE_CHUNK;
  fchunk_lock();
  for (i = 0; i < 16; i++)
    if (g_fchunk_m[i] == model && g_fchunk_n[i]) {
      n = g_fchunk_n[i];
      break;
    }
  fchunk_unlock();
  return n;
}

/* 记下模型的 FileRead 块长。n 为 0 恢复 4096。 */
int iec_file_chunk_set(IecModel *model, size_t n) {
  int i, free_i = -1, rc = IEC_OK;
  if (!model) return IEC_ERR_ARG;
  if (n == 0) n = IEC_FILE_CHUNK;
  if (n > 65000) return IEC_ERR_ARG;
  fchunk_lock();
  for (i = 0; i < 16; i++) {
    if (g_fchunk_m[i] == model) {
      g_fchunk_n[i] = n;
      fchunk_unlock();
      return IEC_OK;
    }
    if (!g_fchunk_m[i] && free_i < 0) free_i = i;
  }
  if (free_i < 0) rc = IEC_ERR_NOMEM;
  else {
    g_fchunk_m[free_i] = model;
    g_fchunk_n[free_i] = n;
  }
  fchunk_unlock();
  return rc;
}

/* 模型销毁时丢掉块长旁表。 */
void iec_file_chunk_drop(IecModel *model) {
  int i;
  if (!model) return;
  fchunk_lock();
  for (i = 0; i < 16; i++)
    if (g_fchunk_m[i] == model) {
      g_fchunk_m[i] = NULL;
      g_fchunk_n[i] = 0;
    }
  fchunk_unlock();
}

/* 计算 FileRead 下一块长度，并写出是否还有后续。chunk 为 0 时用缺省 4096。 */
size_t iec_file_next_chunk(size_t len, size_t off, int *more) {
  return iec_file_next_chunk_n(len, off, IEC_FILE_CHUNK, more);
}

/* 按指定块长计算 FileRead 下一块。 */
size_t iec_file_next_chunk_n(size_t len, size_t off, size_t chunk, int *more) {
  size_t take = len > off ? len - off : 0;
  if (!chunk) chunk = IEC_FILE_CHUNK;
  if (take > chunk) take = chunk;
  if (more) *more = off + take < len;
  return take;
}

/* 读一个 TLV。 */
int iec_rd_tlv(IecRd *r, uint8_t *tag, const uint8_t **val, size_t *len) {
  uint8_t id;
  size_t n;
  if (r->off >= r->n) return -1;
  id = r->p[r->off++];
  if ((id & 0x1F) == 0x1F) { /* 高位标签：编号在下一字节，调用方仍用第一字节当 tag */
    if (r->off >= r->n) return -1;
    r->off++;
  }
  *tag = id;
  if (rd_len(r, &n) != 0) return -1;
  if (r->off + n > r->n) return -1;
  *val = r->p + r->off;
  *len = n;
  r->off += n;
  return 0;
}

/* 读服务标签。fileOpen 等大于 30 的号用 0xBF 后跟一字节。
   r；svc；val TLV 值；len 字节长度。 */
int iec_rd_svc(IecRd *r, uint32_t *svc, const uint8_t **val, size_t *len) {
  uint8_t id;
  size_t n;
  uint32_t num;
  if (!r || !svc || r->off >= r->n) return -1;
  id = r->p[r->off++];
  if ((id & 0x1F) == 0x1F) { /* 0xBF + 服务号：fileOpen=72 等超过 30 的编号 */
    if (r->off >= r->n) return -1;
    num = r->p[r->off++];
    if (num & 0x80) return -1; /* 不接受多字节编号 */
  } else {
    num = (uint32_t)(id & 0x1F);
  }
  if (rd_len(r, &n) != 0) return -1;
  if (r->off + n > r->n) return -1;
  *svc = num;
  *val = r->p + r->off;
  *len = n;
  r->off += n;
  return 0;
}

/* 把大端字节还原成无符号整数。
   p 当前缓冲；n 长度或个数；out 输出。 */
int iec_rd_uint(const uint8_t *p, size_t n, uint32_t *out) {
  size_t i;
  uint32_t v = 0;
  if (!p || !out || n == 0 || n > 5) return -1;
  if (n == 5 && p[0] != 0) return -1; /* 无符号 32 位最多 5 字节，首字节须为 0，否则会截断 */
  for (i = 0; i < n; i++) v = (v << 8) | p[i];
  *out = v;
  return 0;
}

/* 把大端字节还原成无符号 64 位整数。超过 9 字节失败。 */
int iec_rd_uint64(const uint8_t *p, size_t n, uint64_t *out) {
  size_t i;
  uint64_t v = 0;
  if (!out || n == 0 || n > 9) return -1;
  if (n == 9 && p[0] != 0) return -1;
  for (i = 0; i < n; i++) v = (v << 8) | p[i];
  *out = v;
  return 0;
}

/* 把大端字节还原成 16 字节 INT128U。1～17 字节，高位补 0；17 字节时首字节须为 0。 */
int iec_rd_uint128(const uint8_t *p, size_t n, uint8_t be[16]) {
  const uint8_t *src;
  size_t ncopy;
  if (!p || !be || n == 0 || n > 17) return -1;
  if (n == 17 && p[0] != 0) return -1;
  src = (n == 17) ? p + 1 : p;
  ncopy = (n == 17) ? 16 : n;
  memset(be, 0, 16);
  memcpy(be + (16 - ncopy), src, ncopy);
  return 0;
}

/* BER 位串最后一个数据字节里未用的位必须是 0。
   p 位串内容；n 长度。 */
static int bitstr_unused_ok(const uint8_t *p, size_t n) {
  int unused;
  uint8_t mask;
  if (!p || n < 1) return -1;
  unused = p[0];
  if (unused > 7) return -1;
  if (n == 1) return unused ? -1 : 0;
  if (!unused) return 0;
  mask = (uint8_t)((1u << unused) - 1u);
  return (p[n - 1] & mask) ? -1 : 0;
}

/* 位串。第一字节是未用位数，后面的位从高位往低位读。
   p 当前缓冲；n 长度或个数；bits 位串；bit_len 位数。 */
int iec_rd_bitstr(const uint8_t *p, size_t n, uint32_t *bits, int *bit_len) {
  int unused, nbits, i;
  uint32_t b = 0;
  if (!p || n < 2 || !bits) return -1;
  unused = p[0];
  if (unused > 7) return -1;
  if (bitstr_unused_ok(p, n) != 0) return -1; /* 未用位必须为 0 */
  nbits = (int)(n - 1) * 8 - unused;
  if (nbits < 0) return -1;
  if (bit_len) *bit_len = nbits;
  if (nbits > 32) nbits = 32;
  for (i = 0; i < nbits; i++) { /* 报文 MSB 对应库内 bit0 */
    if (p[1 + i / 8] & (uint8_t)(0x80 >> (i % 8))) b |= (1u << i);
  }
  *bits = b;
  return 0;
}

/* 任意长度位串。dst 装数据字节，不含未用位数那一字节。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；bit_len 位数。 */
int iec_rd_bitstr_bytes(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, int *bit_len) {
  int unused, nbits, nbytes;
  if (!p || n < 1) return -1;
  unused = p[0];
  if (unused > 7) return -1;
  if (bitstr_unused_ok(p, n) != 0) return -1; /* 未用位必须为 0 */
  if (n == 1) {
    if (unused) return -1;
    if (bit_len) *bit_len = 0;
    return 0;
  }
  nbits = (int)(n - 1) * 8 - unused;
  if (nbits < 0) return -1;
  nbytes = (nbits + 7) / 8;
  if (bit_len) *bit_len = nbits;
  if (dst && nbytes) {
    if ((size_t)nbytes > cap) return -1;
    memcpy(dst, p + 1, (size_t)nbytes);
  }
  return 0;
}

/* VisibleString 只能是 ISO 646 可打印字符（空格到 ~）。空串合法。
   p 当前缓冲；n 长度或个数。 */
int iec_vis_charset_ok(const uint8_t *p, size_t n) {
  size_t i;
  if (n && !p) return 0;
  for (i = 0; i < n; i++)
    if (p[i] < 0x20 || p[i] > 0x7e) return 0;
  return 1;
}

/* MMSString / Unicode 必须是合法 UTF-8，且不能夹 0。空串合法。
   p 当前缓冲；n 长度或个数。 */
int iec_utf8_ok(const uint8_t *p, size_t n) {
  size_t i = 0;
  uint8_t c, c1, c2, c3;
  if (n && !p) return 0;
  while (i < n) {
    c = p[i];
    if (c == 0) return 0; /* 内部按 C 串存放，夹 0 会截断 */
    if (c < 0x80) {
      i++;
      continue;
    }
    if ((c & 0xe0) == 0xc0) { /* 两字节，排除过长编码 */
      if (c < 0xc2 || i + 1 >= n || (p[i + 1] & 0xc0) != 0x80) return 0;
      i += 2;
    } else if ((c & 0xf0) == 0xe0) {
      if (i + 2 >= n) return 0;
      c1 = p[i + 1];
      c2 = p[i + 2];
      if ((c1 & 0xc0) != 0x80 || (c2 & 0xc0) != 0x80) return 0;
      if (c == 0xe0 && c1 < 0xa0) return 0; /* 过长 */
      if (c == 0xed && c1 >= 0xa0) return 0; /* 代理区 */
      i += 3;
    } else if ((c & 0xf8) == 0xf0) {
      if (c > 0xf4 || i + 3 >= n) return 0;
      c1 = p[i + 1];
      c2 = p[i + 2];
      c3 = p[i + 3];
      if ((c1 & 0xc0) != 0x80 || (c2 & 0xc0) != 0x80 || (c3 & 0xc0) != 0x80) return 0;
      if (c == 0xf0 && c1 < 0x90) return 0;
      if (c == 0xf4 && c1 >= 0x90) return 0; /* 超过 U+10FFFF */
      i += 4;
    } else
      return 0;
  }
  return 1;
}

/* 把大端字节还原成有符号整数。
   p 当前缓冲；n 长度或个数；out 输出。 */
int iec_rd_int(const uint8_t *p, size_t n, int32_t *out) {
  uint32_t u = 0;
  size_t i;
  if (n == 0 || n > 4) return -1;
  if (p[0] & 0x80) u = 0xffffffffu; /* 符号扩展：最高位为 1 先填满 1 */
  for (i = 0; i < n; i++) u = (u << 8) | p[i];
  *out = (int32_t)u;
  return 0;
}

/* 把大端字节还原成有符号 64 位整数。超过 8 字节失败。 */
int iec_rd_int64(const uint8_t *p, size_t n, int64_t *out) {
  uint64_t u = 0;
  size_t i;
  if (!out || n == 0 || n > 8) return -1;
  if (p[0] & 0x80) u = ~(uint64_t)0;
  for (i = 0; i < n; i++) u = (u << 8) | p[i];
  *out = (int64_t)u;
  return 0;
}
