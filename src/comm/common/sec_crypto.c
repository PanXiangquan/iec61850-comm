/* sec.c：SHA-256、HMAC、AES-GMAC、CRC 与证书装卸。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <wincrypt.h>
#include <bcrypt.h>
#include <wchar.h>
#endif

#ifdef IEC_HAS_OPENSSL
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/pem.h>
#include <openssl/rsa.h>
#include <openssl/sha.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>
#endif

#define IEC_SEC_CERT_MAX 4096
#define IEC_SEC_SIG_MAX 512
#define IEC_SEC_KEY_MAX 32

/* 本构建能否做 ACSE 证书和 GOOSE/SV MAC。Windows 为 1；Linux 有 OpenSSL 为 1。HMAC 用内置 SHA-256，到处都能算。 */
int iec_sec_crypto_rsa(void) {
#ifdef _WIN32
  return 1;
#elif defined(IEC_HAS_OPENSSL)
  return 1;
#else
  return 0;
#endif
}

/* 读整个文件。失败返回 NULL。 */
static char *sec_read_all(const char *path, long *sz_out) {
  FILE *fp;
  char *buf;
  long sz;
  if (!path || !path[0]) return NULL;
  fp = iec_fopen(path, "rb");
  if (!fp) return NULL;
  if (fseek(fp, 0, SEEK_END) != 0) {
    fclose(fp);
    return NULL;
  }
  sz = ftell(fp);
  if (sz < 0 || sz > 1024 * 1024) {
    fclose(fp);
    return NULL;
  }
  if (fseek(fp, 0, SEEK_SET) != 0) {
    fclose(fp);
    return NULL;
  }
  buf = (char *)malloc((size_t)sz + 1);
  if (!buf) {
    fclose(fp);
    return NULL;
  }
  if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
    free(buf);
    fclose(fp);
    return NULL;
  }
  fclose(fp);
  buf[sz] = 0;
  if (sz_out) *sz_out = sz;
  return buf;
}

/* PEM 里取出第一段 DER。成功返回 0。 */
static int sec_pem_der(const char *pem, const char *beg, const char *end, uint8_t *der, size_t *n) {
  const char *a, *b;
  size_t o = 0, cap;
  int val = 0, bits = 0;
  if (!pem || !beg || !end || !der || !n) return -1;
  cap = *n;
  a = strstr(pem, beg);
  if (!a) return -1;
  a += strlen(beg);
  b = strstr(a, end);
  if (!b) return -1;
  for (; a < b; a++) {
    int c = (unsigned char)*a, d;
    if (c == ' ' || c == '\r' || c == '\n' || c == '\t') continue;
    if (c == '=') break;
    if (c >= 'A' && c <= 'Z') d = c - 'A';
    else if (c >= 'a' && c <= 'z') d = c - 'a' + 26;
    else if (c >= '0' && c <= '9') d = c - '0' + 52;
    else if (c == '+') d = 62;
    else if (c == '/') d = 63;
    else return -1;
    val = (val << 6) | d;
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      if (o >= cap) return -1;
      der[o++] = (uint8_t)((val >> bits) & 0xff);
    }
  }
  *n = o;
  return o ? 0 : -1;
}

/* 紧凑 SHA-256。给 HMAC 和证书指纹用。 */
typedef struct {
  uint32_t s[8];
  uint64_t n;
  uint8_t b[64];
  size_t bn;
} SecSha;

static uint32_t sec_ror(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

static void sec_sha_init(SecSha *c) {
  static const uint32_t iv[8] = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                                 0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
  memcpy(c->s, iv, sizeof(iv));
  c->n = 0;
  c->bn = 0;
}

static void sec_sha_block(SecSha *c, const uint8_t *p) {
  static const uint32_t k[64] = {
      0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
      0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
      0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
      0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
      0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
      0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
      0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
      0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};
  uint32_t w[64], a, b, d, e, f, g, h, t1, t2, cc;
  int i;
  for (i = 0; i < 16; i++)
    w[i] = ((uint32_t)p[i * 4] << 24) | ((uint32_t)p[i * 4 + 1] << 16) | ((uint32_t)p[i * 4 + 2] << 8) | p[i * 4 + 3];
  for (i = 16; i < 64; i++) {
    uint32_t s0 = sec_ror(w[i - 15], 7) ^ sec_ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
    uint32_t s1 = sec_ror(w[i - 2], 17) ^ sec_ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }
  a = c->s[0];
  b = c->s[1];
  cc = c->s[2];
  d = c->s[3];
  e = c->s[4];
  f = c->s[5];
  g = c->s[6];
  h = c->s[7];
  for (i = 0; i < 64; i++) {
    t1 = h + (sec_ror(e, 6) ^ sec_ror(e, 11) ^ sec_ror(e, 25)) + ((e & f) ^ ((~e) & g)) + k[i] + w[i];
    t2 = (sec_ror(a, 2) ^ sec_ror(a, 13) ^ sec_ror(a, 22)) + ((a & b) ^ (a & cc) ^ (b & cc));
    h = g;
    g = f;
    f = e;
    e = d + t1;
    d = cc;
    cc = b;
    b = a;
    a = t1 + t2;
  }
  c->s[0] += a;
  c->s[1] += b;
  c->s[2] += cc;
  c->s[3] += d;
  c->s[4] += e;
  c->s[5] += f;
  c->s[6] += g;
  c->s[7] += h;
}

static void sec_sha_update(SecSha *c, const uint8_t *p, size_t n) {
  c->n += n;
  while (n) {
    size_t k = 64 - c->bn;
    if (k > n) k = n;
    memcpy(c->b + c->bn, p, k);
    c->bn += k;
    p += k;
    n -= k;
    if (c->bn == 64) {
      sec_sha_block(c, c->b);
      c->bn = 0;
    }
  }
}

static void sec_sha_final(SecSha *c, uint8_t out[32]) {
  uint64_t bits = c->n * 8;
  size_t i;
  c->b[c->bn++] = 0x80;
  if (c->bn > 56) {
    while (c->bn < 64) c->b[c->bn++] = 0;
    sec_sha_block(c, c->b);
    c->bn = 0;
  }
  while (c->bn < 56) c->b[c->bn++] = 0;
  for (i = 0; i < 8; i++) c->b[63 - i] = (uint8_t)(bits >> (8 * i));
  sec_sha_block(c, c->b);
  for (i = 0; i < 8; i++) {
    out[i * 4] = (uint8_t)(c->s[i] >> 24);
    out[i * 4 + 1] = (uint8_t)(c->s[i] >> 16);
    out[i * 4 + 2] = (uint8_t)(c->s[i] >> 8);
    out[i * 4 + 3] = (uint8_t)c->s[i];
  }
}

/* SHA-256。 */
void iec_sec_sha256(const uint8_t *p, size_t n, uint8_t out[32]) {
  SecSha c;
  sec_sha_init(&c);
  if (p && n) sec_sha_update(&c, p, n);
  sec_sha_final(&c, out);
}

/* HMAC-SHA256。 */
void iec_sec_hmac_sha256(const uint8_t *key, size_t kn, const uint8_t *p, size_t n, uint8_t out[32]) {
  uint8_t k[64], ip[64], op[64], inner[32];
  SecSha c;
  size_t i;
  memset(k, 0, sizeof(k));
  if (kn > 64) iec_sec_sha256(key, kn, k);
  else if (key && kn) memcpy(k, key, kn);
  for (i = 0; i < 64; i++) {
    ip[i] = (uint8_t)(k[i] ^ 0x36);
    op[i] = (uint8_t)(k[i] ^ 0x5c);
  }
  sec_sha_init(&c);
  sec_sha_update(&c, ip, 64);
  if (p && n) sec_sha_update(&c, p, n);
  sec_sha_final(&c, inner);
  sec_sha_init(&c);
  sec_sha_update(&c, op, 64);
  sec_sha_update(&c, inner, 32);
  sec_sha_final(&c, out);
}

/* ISO/IEC 13239 CRC-16，覆盖 9-2 头前 8 字节。 */
uint16_t iec_sec_crc16(const uint8_t *p, size_t n) {
  uint16_t crc = 0xffffu;
  size_t i;
  int b;
  if (!p) return 0;
  for (i = 0; i < n; i++) {
    crc ^= p[i];
    for (b = 0; b < 8; b++) crc = (crc & 1u) ? (uint16_t)((crc >> 1) ^ 0x8408u) : (uint16_t)(crc >> 1);
  }
  return (uint16_t)(crc ^ 0xffffu);
}

/* AES-128/256 与 GMAC。软件实现，不依赖外部库。 */
static const uint8_t kAesS[256] = {
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76, 0xca, 0x82, 0xc9,
    0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0, 0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f,
    0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15, 0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07,
    0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75, 0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3,
    0x29, 0xe3, 0x2f, 0x84, 0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58,
    0xcf, 0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8, 0x51, 0xa3,
    0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2, 0xcd, 0x0c, 0x13, 0xec, 0x5f,
    0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73, 0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88,
    0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb, 0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac,
    0x62, 0x91, 0x95, 0xe4, 0x79, 0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a,
    0xae, 0x08, 0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a, 0x70,
    0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e, 0xe1, 0xf8, 0x98, 0x11,
    0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf, 0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42,
    0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16};

static uint8_t sec_xtime(uint8_t x) { return (uint8_t)((x << 1) ^ ((x & 0x80) ? 0x1b : 0)); }

static void sec_aes_key(const uint8_t *key, int kn, uint8_t *rk, int *nr) {
  int i, nk = kn / 4, nb = 4;
  uint8_t t[4];
  *nr = nk + 6;
  memcpy(rk, key, (size_t)kn);
  for (i = nk; i < nb * (*nr + 1); i++) {
    memcpy(t, rk + (i - 1) * 4, 4);
    if (i % nk == 0) {
      static const uint8_t rcon[11] = {0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36};
      uint8_t s = t[0];
      t[0] = (uint8_t)(kAesS[t[1]] ^ rcon[i / nk]);
      t[1] = kAesS[t[2]];
      t[2] = kAesS[t[3]];
      t[3] = kAesS[s];
    } else if (nk > 6 && i % nk == 4) {
      t[0] = kAesS[t[0]];
      t[1] = kAesS[t[1]];
      t[2] = kAesS[t[2]];
      t[3] = kAesS[t[3]];
    }
    rk[i * 4] = (uint8_t)(rk[(i - nk) * 4] ^ t[0]);
    rk[i * 4 + 1] = (uint8_t)(rk[(i - nk) * 4 + 1] ^ t[1]);
    rk[i * 4 + 2] = (uint8_t)(rk[(i - nk) * 4 + 2] ^ t[2]);
    rk[i * 4 + 3] = (uint8_t)(rk[(i - nk) * 4 + 3] ^ t[3]);
  }
}

static void sec_aes_enc(const uint8_t rk[], int nr, const uint8_t in[16], uint8_t out[16]) {
  uint8_t s[16], t[16];
  int r, i;
  for (i = 0; i < 16; i++) s[i] = (uint8_t)(in[i] ^ rk[i]);
  for (r = 1; r <= nr; r++) {
    for (i = 0; i < 16; i++) t[i] = kAesS[s[i]];
    s[0] = t[0];
    s[1] = t[5];
    s[2] = t[10];
    s[3] = t[15];
    s[4] = t[4];
    s[5] = t[9];
    s[6] = t[14];
    s[7] = t[3];
    s[8] = t[8];
    s[9] = t[13];
    s[10] = t[2];
    s[11] = t[7];
    s[12] = t[12];
    s[13] = t[1];
    s[14] = t[6];
    s[15] = t[11];
    if (r != nr) {
      for (i = 0; i < 4; i++) {
        uint8_t a0 = s[i * 4], a1 = s[i * 4 + 1], a2 = s[i * 4 + 2], a3 = s[i * 4 + 3];
        s[i * 4] = (uint8_t)(sec_xtime(a0) ^ sec_xtime(a1) ^ a1 ^ a2 ^ a3);
        s[i * 4 + 1] = (uint8_t)(a0 ^ sec_xtime(a1) ^ sec_xtime(a2) ^ a2 ^ a3);
        s[i * 4 + 2] = (uint8_t)(a0 ^ a1 ^ sec_xtime(a2) ^ sec_xtime(a3) ^ a3);
        s[i * 4 + 3] = (uint8_t)(sec_xtime(a0) ^ a0 ^ a1 ^ a2 ^ sec_xtime(a3));
      }
    }
    for (i = 0; i < 16; i++) s[i] ^= rk[r * 16 + i];
  }
  memcpy(out, s, 16);
}

static void sec_gf_mul(uint8_t x[16], const uint8_t y[16]) {
  uint8_t z[16], v[16];
  int i, j;
  memset(z, 0, 16);
  memcpy(v, y, 16);
  for (i = 0; i < 16; i++) {
    for (j = 7; j >= 0; j--) {
      if ((x[i] >> j) & 1) {
        int k;
        for (k = 0; k < 16; k++) z[k] ^= v[k];
      }
      {
        int lsb = v[15] & 1, k;
        for (k = 15; k > 0; k--) v[k] = (uint8_t)((v[k] >> 1) | ((v[k - 1] & 1) << 7));
        v[0] >>= 1;
        if (lsb) v[0] ^= 0xe1;
      }
    }
  }
  memcpy(x, z, 16);
}

/* AES-GMAC。iv 16 字节；tag 写出 16 字节。 */
int iec_sec_aes_gmac(const uint8_t *key, size_t kn, const uint8_t iv[16], const uint8_t *aad, size_t an,
                     uint8_t tag[16]) {
  uint8_t rk[240], h[16], y[16], j0[16], e0[16], blk[16];
  int nr, i;
  size_t off = 0;
  if (!key || (kn != 16 && kn != 32) || !iv || !tag) return -1;
  sec_aes_key(key, (int)kn, rk, &nr);
  memset(h, 0, 16);
  sec_aes_enc(rk, nr, h, h);
  memset(y, 0, 16);
  while (off < an) {
    size_t n = an - off;
    memset(blk, 0, 16);
    if (n > 16) n = 16;
    memcpy(blk, aad + off, n);
    for (i = 0; i < 16; i++) y[i] ^= blk[i];
    sec_gf_mul(y, h);
    off += n;
  }
  memset(blk, 0, 16);
  blk[12] = (uint8_t)((an * 8) >> 24);
  blk[13] = (uint8_t)((an * 8) >> 16);
  blk[14] = (uint8_t)((an * 8) >> 8);
  blk[15] = (uint8_t)(an * 8);
  for (i = 0; i < 16; i++) y[i] ^= blk[i];
  sec_gf_mul(y, h);
  /* 16 字节 IV：J0 = GHASH(IV || 0^64 || 128)。 */
  {
    uint8_t t[16];
    memset(j0, 0, 16);
    memcpy(t, iv, 16);
    for (i = 0; i < 16; i++) j0[i] ^= t[i];
    sec_gf_mul(j0, h);
    memset(t, 0, 16);
    t[15] = 128;
    for (i = 0; i < 16; i++) j0[i] ^= t[i];
    sec_gf_mul(j0, h);
  }
  sec_aes_enc(rk, nr, j0, e0);
  for (i = 0; i < 16; i++) tag[i] = (uint8_t)(y[i] ^ e0[i]);
  return 0;
}

/* 16 字节 IV 的 J0：GHASH(IV || 0^64 || 128)。 */
static void sec_gcm_j0(const uint8_t h[16], const uint8_t iv[16], uint8_t j0[16]) {
  uint8_t t[16];
  int i;
  memset(j0, 0, 16);
  memcpy(t, iv, 16);
  for (i = 0; i < 16; i++) j0[i] ^= t[i];
  sec_gf_mul(j0, h);
  memset(t, 0, 16);
  t[15] = 128;
  for (i = 0; i < 16; i++) j0[i] ^= t[i];
  sec_gf_mul(j0, h);
}

static void sec_ghash_feed(uint8_t y[16], const uint8_t h[16], const uint8_t *p, size_t n) {
  size_t off = 0;
  while (off < n) {
    uint8_t blk[16];
    size_t m = n - off;
    int i;
    memset(blk, 0, 16);
    if (m > 16) m = 16;
    memcpy(blk, p + off, m);
    for (i = 0; i < 16; i++) y[i] ^= blk[i];
    sec_gf_mul(y, h);
    off += m;
  }
}

static void sec_inc32(uint8_t ctr[16]) {
  int i;
  for (i = 15; i >= 12; i--) {
    ctr[i]++;
    if (ctr[i]) break;
  }
}

/* AES-GCM 计数器加解密。enc 非 0 加密，0 解密。in/out 可同址。 */
int iec_sec_aes_gcm_crypt(const uint8_t *key, size_t kn, const uint8_t iv[16], const uint8_t *in, size_t n,
                          uint8_t *out) {
  uint8_t rk[240], h[16], j0[16], ctr[16], ks[16];
  int nr, i;
  size_t off = 0;
  if (!key || (kn != 16 && kn != 32) || !iv || (n && (!in || !out))) return -1;
  sec_aes_key(key, (int)kn, rk, &nr);
  memset(h, 0, 16);
  sec_aes_enc(rk, nr, h, h);
  sec_gcm_j0(h, iv, j0);
  memcpy(ctr, j0, 16);
  while (off < n) {
    size_t m = n - off;
    if (m > 16) m = 16;
    sec_inc32(ctr);
    sec_aes_enc(rk, nr, ctr, ks);
    for (i = 0; i < (int)m; i++) out[off + (size_t)i] = (uint8_t)(in[off + (size_t)i] ^ ks[i]);
    off += m;
  }
  return 0;
}

/* AES-GCM 标签。aad 与密文分开送；tag 16 字节。 */
int iec_sec_aes_gcm_tag(const uint8_t *key, size_t kn, const uint8_t iv[16], const uint8_t *aad, size_t an,
                        const uint8_t *ct, size_t cn, uint8_t tag[16]) {
  uint8_t rk[240], h[16], y[16], j0[16], e0[16], blk[16];
  int nr, i;
  if (!key || (kn != 16 && kn != 32) || !iv || !tag) return -1;
  if ((an && !aad) || (cn && !ct)) return -1;
  sec_aes_key(key, (int)kn, rk, &nr);
  memset(h, 0, 16);
  sec_aes_enc(rk, nr, h, h);
  memset(y, 0, 16);
  if (an) sec_ghash_feed(y, h, aad, an);
  if (cn) sec_ghash_feed(y, h, ct, cn);
  memset(blk, 0, 16);
  blk[4] = (uint8_t)((an * 8) >> 24);
  blk[5] = (uint8_t)((an * 8) >> 16);
  blk[6] = (uint8_t)((an * 8) >> 8);
  blk[7] = (uint8_t)(an * 8);
  blk[12] = (uint8_t)((cn * 8) >> 24);
  blk[13] = (uint8_t)((cn * 8) >> 16);
  blk[14] = (uint8_t)((cn * 8) >> 8);
  blk[15] = (uint8_t)(cn * 8);
  for (i = 0; i < 16; i++) y[i] ^= blk[i];
  sec_gf_mul(y, h);
  sec_gcm_j0(h, iv, j0);
  sec_aes_enc(rk, nr, j0, e0);
  for (i = 0; i < 16; i++) tag[i] = (uint8_t)(y[i] ^ e0[i]);
  return 0;
}

/* 证书身份。Windows 用 CryptoAPI，Linux 用 OpenSSL。 */
typedef struct IecSecCred {
  uint8_t cert[IEC_SEC_CERT_MAX];
  size_t cert_n;
  uint8_t ca[IEC_SEC_CERT_MAX];
  size_t ca_n;
#ifdef _WIN32
  HCRYPTPROV prov;
  PCCERT_CONTEXT ctx;
  int own_prov;
#elif defined(IEC_HAS_OPENSSL)
  EVP_PKEY *pkey;
  X509 *x;
  X509 *cax;
#endif
} IecSecCred;

static void sec_cred_free(IecSecCred *c) {
  if (!c) return;
#ifdef _WIN32
  if (c->ctx) CertFreeCertificateContext(c->ctx);
  if (c->own_prov && c->prov) CryptReleaseContext(c->prov, 0);
#elif defined(IEC_HAS_OPENSSL)
  if (c->pkey) EVP_PKEY_free(c->pkey);
  if (c->x) X509_free(c->x);
  if (c->cax) X509_free(c->cax);
#endif
  memset(c, 0, sizeof(*c));
}

#ifdef _WIN32
/* 实验室自签 2048 位 RSA 证书。 */
static int sec_win_self(IecSecCred *c, const wchar_t *container) {
  BYTE name[256];
  DWORD nlen = sizeof(name);
  CERT_NAME_BLOB nb;
  CRYPT_KEY_PROV_INFO kpi;
  SYSTEMTIME from, to;
  HCRYPTKEY key = 0;
  if (!CryptAcquireContextW(&c->prov, container, MS_ENH_RSA_AES_PROV_W, PROV_RSA_AES, CRYPT_NEWKEYSET)) {
    if (!CryptAcquireContextW(&c->prov, container, MS_ENH_RSA_AES_PROV_W, PROV_RSA_AES, 0)) return -1;
  }
  c->own_prov = 1;
  if (CryptGetUserKey(c->prov, AT_KEYEXCHANGE, &key))
    CryptDestroyKey(key);
  else {
    CryptGenKey(c->prov, AT_KEYEXCHANGE, (2048u << 16) | CRYPT_EXPORTABLE, &key);
    if (key) CryptDestroyKey(key);
  }
  if (!CertStrToNameA(X509_ASN_ENCODING, "CN=iec61850-acse", CERT_X500_NAME_STR, NULL, name, &nlen, NULL)) return -1;
  nb.cbData = nlen;
  nb.pbData = name;
  memset(&kpi, 0, sizeof(kpi));
  kpi.pwszContainerName = (LPWSTR)container;
  kpi.pwszProvName = MS_ENH_RSA_AES_PROV_W;
  kpi.dwProvType = PROV_RSA_AES;
  kpi.dwKeySpec = AT_KEYEXCHANGE;
  GetSystemTime(&from);
  to = from;
  to.wYear = (WORD)(to.wYear + 5);
  c->ctx = CertCreateSelfSignCertificate(c->prov, &nb, 0, &kpi, NULL, &from, &to, NULL);
  if (!c->ctx) return -1;
  if (c->ctx->cbCertEncoded > IEC_SEC_CERT_MAX) return -1;
  memcpy(c->cert, c->ctx->pbCertEncoded, c->ctx->cbCertEncoded);
  c->cert_n = c->ctx->cbCertEncoded;
  return 0;
}

/* 读 DER 长度。成功返回 0。 */
static int sec_der_len(const uint8_t *p, size_t n, size_t *hl, size_t *vl) {
  size_t l, i;
  if (!p || n < 2 || !hl || !vl) return -1;
  if (p[1] < 0x80) {
    *hl = 2;
    *vl = p[1];
    return (*vl + 2 <= n) ? 0 : -1;
  }
  l = p[1] & 0x7fu;
  if (l < 1 || l > 3 || n < 2 + l) return -1;
  *vl = 0;
  for (i = 0; i < l; i++) *vl = (*vl << 8) | p[2 + i];
  *hl = 2 + l;
  return (*hl + *vl <= n) ? 0 : -1;
}

/* PKCS#8 里抽出 RSAPrivateKey。已是 PKCS#1 则原样返回。 */
static int sec_rsa_pkcs1(const uint8_t *in, size_t in_n, uint8_t *out, size_t *out_n) {
  size_t hl, vl, off, ihl, ivl;
  if (!in || !out || !out_n || in_n < 8 || in[0] != 0x30) return -1;
  if (sec_der_len(in, in_n, &hl, &vl) != 0) return -1;
  off = hl;
  if (off < in_n && in[off] == 0x02) {
    if (sec_der_len(in + off, in_n - off, &ihl, &ivl) != 0) return -1;
    off += ihl + ivl;
    if (off < in_n && in[off] == 0x30) {
      if (sec_der_len(in + off, in_n - off, &ihl, &ivl) != 0) return -1;
      off += ihl + ivl;
      if (off >= in_n || in[off] != 0x04) return -1;
      if (sec_der_len(in + off, in_n - off, &ihl, &ivl) != 0) return -1;
      if (ihl + ivl > *out_n) return -1;
      memcpy(out, in + off + ihl, ivl);
      *out_n = ivl;
      return 0;
    }
  }
  if (in_n > *out_n) return -1;
  memcpy(out, in, in_n);
  *out_n = in_n;
  return 0;
}

/* 取出 PKCS#1 INTEGER，去掉前导 0，写成固定长度大端。 */
static int sec_der_int(const uint8_t **p, size_t *n, uint8_t *dst, size_t want) {
  size_t hl, vl, skip = 0;
  if (!p || !*p || !n || *n < 2 || (*p)[0] != 0x02) return -1;
  if (sec_der_len(*p, *n, &hl, &vl) != 0) return -1;
  if (vl && (*p)[hl] == 0) skip = 1;
  if (vl - skip > want) return -1;
  memset(dst, 0, want);
  memcpy(dst + want - (vl - skip), *p + hl + skip, vl - skip);
  *p += hl + vl;
  *n -= hl + vl;
  return 0;
}

/* PKCS#1 RSAPrivateKey 转成 CryptoAPI PRIVATEKEYBLOB。 */
static int sec_pkcs1_blob(const uint8_t *der, size_t der_n, uint8_t *blob, size_t *blob_n) {
  const uint8_t *p;
  size_t n, hl, vl, mod, half, i;
  uint8_t nums[8][512];
  DWORD magic = 0x32415352, exp = 0;
  if (!der || der_n < 16 || der[0] != 0x30 || !blob || !blob_n) return -1;
  if (sec_der_len(der, der_n, &hl, &vl) != 0) return -1;
  p = der + hl;
  n = vl;
  if (n < 2 || p[0] != 0x02) return -1;
  if (sec_der_len(p, n, &hl, &vl) != 0) return -1;
  p += hl + vl;
  n -= hl + vl;
  for (i = 0; i < 8; i++) {
    size_t save = n;
    const uint8_t *q = p;
    if (sec_der_int(&p, &n, nums[i], 512) != 0) return -1;
    (void)q;
    (void)save;
  }
  mod = 512;
  while (mod > 1 && nums[0][512 - mod] == 0) mod--;
  if (mod < 64 || (mod & 1)) return -1;
  half = mod / 2;
  for (i = 0; i < 4; i++) exp = (exp << 8) | nums[1][512 - 4 + i];
  if (*blob_n < 20 + mod * 2 + half * 5) return -1;
  blob[0] = PRIVATEKEYBLOB;
  blob[1] = CUR_BLOB_VERSION;
  blob[2] = 0;
  blob[3] = 0;
  blob[4] = 0x00;
  blob[5] = 0xa4;
  blob[6] = 0;
  blob[7] = 0;
  memcpy(blob + 8, &magic, 4);
  {
    DWORD bits = (DWORD)(mod * 8);
    memcpy(blob + 12, &bits, 4);
  }
  memcpy(blob + 16, &exp, 4);
  /* CryptoAPI 整数是小端。 */
  for (i = 0; i < mod; i++) blob[20 + i] = nums[0][511 - i];
  for (i = 0; i < half; i++) blob[20 + mod + i] = nums[3][511 - i];
  for (i = 0; i < half; i++) blob[20 + mod + half + i] = nums[4][511 - i];
  for (i = 0; i < half; i++) blob[20 + mod + half * 2 + i] = nums[5][511 - i];
  for (i = 0; i < half; i++) blob[20 + mod + half * 3 + i] = nums[6][511 - i];
  for (i = 0; i < half; i++) blob[20 + mod + half * 4 + i] = nums[7][511 - i];
  for (i = 0; i < mod; i++) blob[20 + mod + half * 5 + i] = nums[2][511 - i];
  *blob_n = 20 + mod * 2 + half * 5;
  return 0;
}

/* 装入 PEM 证书和 PKCS#1/PKCS#8 RSA 私钥。 */
static int sec_win_pem(IecSecCred *c, const char *cert_file, const char *key_file, const wchar_t *container) {
  char *cbuf, *kbuf;
  uint8_t cert_der[IEC_SEC_CERT_MAX], key_der[4096], pkcs1[4096], blob[4096];
  size_t cert_n = sizeof(cert_der), key_n = sizeof(key_der), pkcs1_n = sizeof(pkcs1), blob_n = sizeof(blob);
  HCRYPTKEY key = 0;
  cbuf = sec_read_all(cert_file, NULL);
  kbuf = sec_read_all(key_file, NULL);
  if (!cbuf || !kbuf) {
    free(cbuf);
    free(kbuf);
    return -1;
  }
  if (sec_pem_der(cbuf, "-----BEGIN CERTIFICATE-----", "-----END CERTIFICATE-----", cert_der, &cert_n) != 0) {
    free(cbuf);
    free(kbuf);
    return -1;
  }
  if (sec_pem_der(kbuf, "-----BEGIN RSA PRIVATE KEY-----", "-----END RSA PRIVATE KEY-----", key_der, &key_n) != 0 &&
      sec_pem_der(kbuf, "-----BEGIN PRIVATE KEY-----", "-----END PRIVATE KEY-----", key_der, &key_n) != 0) {
    free(cbuf);
    free(kbuf);
    return -1;
  }
  free(cbuf);
  free(kbuf);
  c->ctx = CertCreateCertificateContext(X509_ASN_ENCODING, cert_der, (DWORD)cert_n);
  if (!c->ctx) return -1;
  memcpy(c->cert, cert_der, cert_n);
  c->cert_n = cert_n;
  if (!CryptAcquireContextW(&c->prov, container, MS_ENH_RSA_AES_PROV_W, PROV_RSA_AES, CRYPT_NEWKEYSET)) {
    if (!CryptAcquireContextW(&c->prov, container, MS_ENH_RSA_AES_PROV_W, PROV_RSA_AES, 0)) return -1;
  }
  c->own_prov = 1;
  if (sec_rsa_pkcs1(key_der, key_n, pkcs1, &pkcs1_n) != 0) return -1;
  if (sec_pkcs1_blob(pkcs1, pkcs1_n, blob, &blob_n) != 0) return -1;
  if (!CryptImportKey(c->prov, blob, (DWORD)blob_n, 0, CRYPT_EXPORTABLE, &key)) return -1;
  CryptDestroyKey(key);
  return 0;
}
#endif

#ifdef IEC_HAS_OPENSSL
static int sec_ossl_load(IecSecCred *c, const char *cert_file, const char *key_file) {
  FILE *fp;
  fp = iec_fopen(cert_file, "rb");
  if (!fp) return -1;
  c->x = PEM_read_X509(fp, NULL, NULL, NULL);
  fclose(fp);
  fp = iec_fopen(key_file, "rb");
  if (!fp) return -1;
  c->pkey = PEM_read_PrivateKey(fp, NULL, NULL, NULL);
  fclose(fp);
  if (!c->x || !c->pkey) return -1;
  {
    unsigned char *p = NULL;
    int n = i2d_X509(c->x, &p);
    if (n <= 0 || n > IEC_SEC_CERT_MAX) {
      OPENSSL_free(p);
      return -1;
    }
    memcpy(c->cert, p, (size_t)n);
    c->cert_n = (size_t)n;
    OPENSSL_free(p);
  }
  return 0;
}
#endif

/* 装入本端证书。路径不存在时实验室自签。 */
int iec_sec_cred_load(IecSecCred *c, const char *cert_file, const char *key_file, const char *ca_file, int slot) {
  FILE *fp;
  if (!c) return -1;
  memset(c, 0, sizeof(*c));
#ifdef _WIN32
  {
    wchar_t cont[64];
    _snwprintf(cont, 64, L"iec61850-acse-%d", slot);
    fp = cert_file && cert_file[0] ? iec_fopen(cert_file, "rb") : NULL;
    if (fp) {
      fclose(fp);
      if (sec_win_pem(c, cert_file, key_file, cont) != 0) return -1;
    } else if (sec_win_self(c, cont) != 0)
      return -1;
  }
#elif defined(IEC_HAS_OPENSSL)
  if (sec_ossl_load(c, cert_file, key_file) != 0) return -1;
#else
  (void)cert_file;
  (void)key_file;
  (void)slot;
  return -1;
#endif
  if (ca_file && ca_file[0]) {
    char *cab = sec_read_all(ca_file, NULL);
#ifdef _WIN32
    size_t n = sizeof(c->ca);
    if (!cab || sec_pem_der(cab, "-----BEGIN CERTIFICATE-----", "-----END CERTIFICATE-----", c->ca, &n) != 0) {
      free(cab);
      return -1;
    }
    c->ca_n = n;
#elif defined(IEC_HAS_OPENSSL)
    FILE *cf;
    free(cab);
    cf = iec_fopen(ca_file, "rb");
    if (!cf) return -1;
    c->cax = PEM_read_X509(cf, NULL, NULL, NULL);
    fclose(cf);
    if (!c->cax) return -1;
#else
    free(cab);
    return -1;
#endif
    free(cab);
  }
  return 0;
}

/* 用本端私钥对 SHA-256(time) 做 PKCS#1 v1.5 签名。 */
int iec_sec_sign_time(IecSecCred *c, const uint8_t *tm, size_t tn, uint8_t *sig, size_t *sig_n) {
  uint8_t hash[32];
  if (!c || !tm || !sig || !sig_n) return -1;
  iec_sec_sha256(tm, tn, hash);
#ifdef _WIN32
  {
    HCRYPTHASH h = 0;
    DWORD n = (DWORD)*sig_n;
    if (!CryptCreateHash(c->prov, CALG_SHA_256, 0, 0, &h)) return -1;
    if (!CryptHashData(h, tm, (DWORD)tn, 0) || !CryptSignHash(h, AT_KEYEXCHANGE, NULL, 0, sig, &n)) {
      CryptDestroyHash(h);
      return -1;
    }
    CryptDestroyHash(h);
    /* CryptoAPI 签名是小端，62351-4 要大端。 */
    {
      DWORD i;
      for (i = 0; i < n / 2; i++) {
        uint8_t t = sig[i];
        sig[i] = sig[n - 1 - i];
        sig[n - 1 - i] = t;
      }
    }
    *sig_n = n;
    return 0;
  }
#elif defined(IEC_HAS_OPENSSL)
  {
    RSA *rsa = EVP_PKEY_get1_RSA(c->pkey);
    unsigned int n = (unsigned int)*sig_n;
    int ok;
    if (!rsa) return -1;
    ok = RSA_sign(NID_sha256, hash, 32, sig, &n, rsa);
    RSA_free(rsa);
    if (!ok) return -1;
    *sig_n = n;
    return 0;
  }
#else
  (void)hash;
  return -1;
#endif
}

/* 校验对端证书、时间和签名。ca 空时实验室自签放行。 */
int iec_sec_verify_peer(IecSecCred *local, const uint8_t *cert, size_t cert_n, const uint8_t *tm, size_t tn,
                        const uint8_t *sig, size_t sig_n) {
  uint8_t hash[32];
  if (!cert || !cert_n || !tm || !tn || !sig || !sig_n) return -1;
  iec_sec_sha256(tm, tn, hash);
#ifdef _WIN32
  {
    PCCERT_CONTEXT peer = CertCreateCertificateContext(X509_ASN_ENCODING, cert, (DWORD)cert_n);
    HCRYPTPROV prov = 0;
    HCRYPTKEY pub = 0;
    HCRYPTHASH h = 0;
    uint8_t le[IEC_SEC_SIG_MAX];
    DWORD i;
    int ok = 0;
    if (!peer) return -1;
    if (local && local->ca_n) {
      PCCERT_CONTEXT ca = CertCreateCertificateContext(X509_ASN_ENCODING, local->ca, (DWORD)local->ca_n);
      if (!ca) {
        CertFreeCertificateContext(peer);
        return -1;
      }
      /* 有信任锚时要求对端证书能被该锚校验，或对端就是该锚。 */
      if (CertCompareCertificate(X509_ASN_ENCODING, peer->pCertInfo, ca->pCertInfo) ||
          CertVerifySubjectCertificateContext(peer, ca, NULL))
        ok = 1;
      CertFreeCertificateContext(ca);
      if (!ok) {
        CertFreeCertificateContext(peer);
        return -1;
      }
    }
    if (!CryptAcquireContextW(&prov, NULL, MS_ENH_RSA_AES_PROV_W, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) {
      CertFreeCertificateContext(peer);
      return -1;
    }
    if (!CryptImportPublicKeyInfo(prov, X509_ASN_ENCODING, &peer->pCertInfo->SubjectPublicKeyInfo, &pub) ||
        !CryptCreateHash(prov, CALG_SHA_256, 0, 0, &h) || !CryptHashData(h, tm, (DWORD)tn, 0)) {
      if (h) CryptDestroyHash(h);
      if (pub) CryptDestroyKey(pub);
      CryptReleaseContext(prov, 0);
      CertFreeCertificateContext(peer);
      return -1;
    }
    if (sig_n > sizeof(le)) {
      CryptDestroyHash(h);
      CryptDestroyKey(pub);
      CryptReleaseContext(prov, 0);
      CertFreeCertificateContext(peer);
      return -1;
    }
    for (i = 0; i < sig_n; i++) le[i] = sig[sig_n - 1 - i];
    ok = CryptVerifySignature(h, le, (DWORD)sig_n, pub, NULL, 0) ? 0 : -1;
    CryptDestroyHash(h);
    CryptDestroyKey(pub);
    CryptReleaseContext(prov, 0);
    CertFreeCertificateContext(peer);
    return ok;
  }
#elif defined(IEC_HAS_OPENSSL)
  {
    const unsigned char *p = cert;
    X509 *x = d2i_X509(NULL, &p, (long)cert_n);
    EVP_PKEY *pk;
    RSA *rsa;
    int ok;
    if (!x) return -1;
    if (local && local->cax) {
      EVP_PKEY *cak = X509_get_pubkey(local->cax);
      if (!cak || X509_verify(x, cak) != 1) {
        if (cak) EVP_PKEY_free(cak);
        X509_free(x);
        return -1;
      }
      EVP_PKEY_free(cak);
    }
    pk = X509_get_pubkey(x);
    rsa = pk ? EVP_PKEY_get1_RSA(pk) : NULL;
    ok = (rsa && RSA_verify(NID_sha256, hash, 32, sig, (unsigned int)sig_n, rsa)) ? 0 : -1;
    if (rsa) RSA_free(rsa);
    if (pk) EVP_PKEY_free(pk);
    X509_free(x);
    return ok;
  }
#else
  (void)local;
  (void)hash;
  return -1;
#endif
}
