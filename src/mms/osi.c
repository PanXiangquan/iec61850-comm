/* TPKT、COTP、会话、表示、ACSE。把 MMS 装进关联和数据传送。
   目标是和本库的对端互通，不宣称已经通过第三方一致性测试。 */
#include "comm/model.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 缺省 TSEL/SSEL 为 00 01；PSEL 为 00 00 00 01，与演示 ICD 和多数 8-1 CID 一致。
   a 写出。 */
void iec_osi_addr_default(IecOsiAddr *a) {
  if (!a) return;
  memset(a, 0, sizeof(*a));
  a->tsel[1] = 1;
  a->tsel_n = 2;
  a->ssel[1] = 1;
  a->ssel_n = 2;
  a->psel[3] = 1;
  a->psel_n = 4;
  a->ae_qual = -1;
}

/* 十六进制文本转字节。空格、横杠可分隔；非法字符、奇数半字节或装不下失败，返回 0。
   s 文本；out 写出；cap 容量。返回字节数，失败 0。 */
int iec_osi_parse_hex(const char *s, uint8_t *out, int cap) {
  int n = 0, hi = -1;
  if (!s || !out || cap <= 0) return 0;
  for (; *s; s++) {
    int v = -1;
    if (*s == ' ' || *s == '\t' || *s == '-' || *s == ':') continue;
    if (*s >= '0' && *s <= '9') v = *s - '0';
    else if (*s >= 'a' && *s <= 'f') v = *s - 'a' + 10;
    else if (*s >= 'A' && *s <= 'F') v = *s - 'A' + 10;
    else return 0; /* 非法字符不能静默丢掉 */
    if (hi < 0) hi = v;
    else {
      if (n >= cap) return 0;
      out[n++] = (uint8_t)((hi << 4) | v);
      hi = -1;
    }
  }
  if (hi >= 0) return 0; /* 半字节不能当成功 */
  return n;
}

/* 点分或逗号分 OID 编成 BER 内容（不含 tag/len）。
   s 如 1,3,9999,23；out/cap 写出。返回字节数。 */
int iec_osi_parse_oid(const char *s, uint8_t *out, int cap) {
  unsigned long arcs[16];
  int narc = 0, i, n = 0;
  const char *p = s;
  if (!s || !out) return 0;
  while (*p) {
    char *e = NULL;
    while (*p == ' ' || *p == '\t' || *p == ',' || *p == '.') p++;
    if (!*p) break;
    if (!isdigit((unsigned char)*p) || narc >= 16) return 0;
    arcs[narc++] = strtoul(p, &e, 10);
    if (!e || e == p) return 0;
    p = e;
  }
  if (narc < 2 || cap < 1) return 0;
  out[n++] = (uint8_t)(40u * arcs[0] + arcs[1]);
  for (i = 2; i < narc; i++) {
    unsigned long v = arcs[i];
    uint8_t tmp[8];
    int k = 0;
    tmp[k++] = (uint8_t)(v & 0x7f);
    v >>= 7;
    while (v) {
      tmp[k++] = (uint8_t)((v & 0x7f) | 0x80);
      v >>= 7;
    }
    while (k--) {
      if (n >= cap) return n;
      out[n++] = tmp[k];
    }
  }
  return n;
}

int iec_osi_addr_set(IecOsiAddr *a, const char *tsel, const char *ssel, const char *psel, const char *ap_title,
                     int ae_qual) {
  int n;
  if (!a) return -1;
  if (tsel) {
    n = iec_osi_parse_hex(tsel, a->tsel, (int)sizeof(a->tsel));
    if (n > 0) a->tsel_n = (uint8_t)n;
  }
  if (ssel) {
    n = iec_osi_parse_hex(ssel, a->ssel, (int)sizeof(a->ssel));
    if (n > 0) a->ssel_n = (uint8_t)n;
  }
  if (psel) {
    n = iec_osi_parse_hex(psel, a->psel, (int)sizeof(a->psel));
    if (n > 0) a->psel_n = (uint8_t)n;
  }
  if (ap_title) {
    n = iec_osi_parse_oid(ap_title, a->ap_title, (int)sizeof(a->ap_title));
    if (n > 0) a->ap_title_n = (uint8_t)n;
  }
  a->ae_qual = ae_qual;
  return 0;
}

int iec_osi_addr_set_p(IecOsiAddr *a, const char *type, const char *text) {
  int n;
  if (!a || !type || !text) return -1;
  if (strcmp(type, "OSI-TSEL") == 0) {
    n = iec_osi_parse_hex(text, a->tsel, (int)sizeof(a->tsel));
    if (n <= 0) return -1;
    a->tsel_n = (uint8_t)n;
  } else if (strcmp(type, "OSI-SSEL") == 0) {
    n = iec_osi_parse_hex(text, a->ssel, (int)sizeof(a->ssel));
    if (n <= 0) return -1;
    a->ssel_n = (uint8_t)n;
  } else if (strcmp(type, "OSI-PSEL") == 0) {
    n = iec_osi_parse_hex(text, a->psel, (int)sizeof(a->psel));
    if (n <= 0) return -1;
    a->psel_n = (uint8_t)n;
  } else if (strcmp(type, "OSI-AP-Title") == 0) {
    n = iec_osi_parse_oid(text, a->ap_title, (int)sizeof(a->ap_title));
    if (n <= 0) return -1;
    a->ap_title_n = (uint8_t)n;
  } else if (strcmp(type, "OSI-AE-Qualifier") == 0) {
    {
      char *end = NULL;
      long q = strtol(text, &end, 10);
      if (!end || *end || q < -1 || q > 65535) return -1;
      a->ae_qual = (int)q;
    }
  } else if (strcmp(type, "OSI-NSAP") == 0) {
    uint8_t tmp[20];
    n = iec_osi_parse_hex(text, tmp, (int)sizeof(tmp));
    if (n <= 0) return -1; /* RFC 1006 走 IP，NSAP 只核对格式 */
  } else if (strcmp(type, "OSI-AP-Invoke") == 0 || strcmp(type, "OSI-AE-Invoke") == 0) {
    char *end = NULL;
    long q = strtol(text, &end, 10);
    if (!end || *end || q < 0 || q > 65535) return -1;
  } else
    return -1;
  return 0;
}

int iec_osi_cr_build(IecBuf *out, uint16_t dst_ref, uint16_t src_ref, const IecOsiAddr *a) {
  uint8_t tmp[80];
  size_t i = 1;
  IecOsiAddr def;
  if (!a) {
    iec_osi_addr_default(&def);
    a = &def;
  }
  tmp[i++] = IEC_COTP_CR;
  tmp[i++] = (uint8_t)(dst_ref >> 8);
  tmp[i++] = (uint8_t)dst_ref;
  tmp[i++] = (uint8_t)(src_ref >> 8);
  tmp[i++] = (uint8_t)src_ref;
  tmp[i++] = 0x00;
  if (a->tsel_n) {
    tmp[i++] = IEC_COTP_TSEL;
    tmp[i++] = a->tsel_n;
    memcpy(tmp + i, a->tsel, a->tsel_n);
    i += a->tsel_n;
    tmp[i++] = 0xC2;
    tmp[i++] = a->tsel_n;
    memcpy(tmp + i, a->tsel, a->tsel_n);
    i += a->tsel_n;
  }
  tmp[0] = (uint8_t)(i - 1);
  return iec_buf_bytes(out, tmp, i);
}

int iec_osi_cc_build(IecBuf *out, uint16_t dst_ref, uint16_t src_ref, const IecOsiAddr *a) {
  return iec_osi_cr_build(out, dst_ref, src_ref, a) == 0 ? (out->data[1] = IEC_COTP_CC, 0) : -1;
}

static const uint8_t OID_MMS_ABSTRACT[] = {0x28, 0xca, 0x22, 0x02, 0x01};
static const uint8_t OID_MMS_CONTEXT[] = {0x28, 0xca, 0x22, 0x02, 0x03};
static const uint8_t OID_ACSE[] = {0x52, 0x01, 0x00, 0x01};
static const uint8_t OID_BER[] = {0x51, 0x01, 0x01};

/* 表示层上下文：MMS 或 ACSE。
   b BER 缓冲；id EntryID；abs；abs_n。 */
static void add_context(IecBuf *b, uint8_t id, const uint8_t *abs, size_t abs_n) {
  size_t ctx = iec_buf_open(b, 0x30);
  iec_buf_uint(b, 0x02, id);
  iec_buf_tlv(b, 0x06, abs, abs_n);
  {
    size_t list = iec_buf_open(b, 0x30);
    iec_buf_tlv(b, 0x06, OID_BER, sizeof(OID_BER));
    iec_buf_close(b, list);
  }
  iec_buf_close(b, ctx);
}

/* 把用户数据装进表示层 PDV。
   b BER 缓冲；mms MMS PDU；n 长度或个数。 */
static void add_pdv(IecBuf *b, const uint8_t *mms, size_t n) {
  size_t full = iec_buf_open(b, 0x61);
  size_t pdv = iec_buf_open(b, 0x30);
  iec_buf_uint(b, 0x02, 3);
  iec_buf_tlv(b, 0xA0, mms, n);
  iec_buf_close(b, pdv);
  iec_buf_close(b, full);
}

/* 编码 CP 型表示连接。
   b BER 缓冲；acse；acse_n。 */
static int build_cp(IecBuf *b, const uint8_t *acse, size_t acse_n, const IecOsiAddr *a) {
  size_t top = iec_buf_open(b, 0x31);
  size_t mode = iec_buf_open(b, 0xA0);
  const uint8_t *psel = a && a->psel_n ? a->psel : (const uint8_t *)"\x00\x00\x00\x01";
  uint8_t psel_n = a && a->psel_n ? a->psel_n : 4;
  iec_buf_uint(b, 0x80, 1);
  iec_buf_close(b, mode);
  {
    size_t normal = iec_buf_open(b, 0xA2);
    size_t contexts;
    iec_buf_tlv(b, 0x81, psel, psel_n); /* 主叫表示层选择子 calling PSEL */
    iec_buf_tlv(b, 0x82, psel, psel_n); /* 被叫表示层选择子 called PSEL */
    contexts = iec_buf_open(b, 0xA4);
    add_context(b, 1, OID_MMS_ABSTRACT, sizeof(OID_MMS_ABSTRACT));
    add_context(b, 3, OID_ACSE, sizeof(OID_ACSE));
    iec_buf_close(b, contexts);
    add_pdv(b, acse, acse_n);
    iec_buf_close(b, normal);
  }
  iec_buf_close(b, top);
  return 0;
}

/* 编码 ACSE 关联请求。口令写 calling-authentication-value。
   b BER 缓冲；initiate；n 长度；a 寻址和口令，可空。 */
static int build_aarq(IecBuf *b, const uint8_t *initiate, size_t n, const IecOsiAddr *a) {
  size_t aarq = iec_buf_open(b, 0x60);
  static const uint8_t ver[] = {0x07, 0x80};
  static const uint8_t mech[] = {0x52, 0x03, 0x01}; /* ACSE 口令机制 OID 2.2.3.1 */
  size_t ctx, info, ext, any, auth;
  iec_buf_tlv(b, 0x80, ver, sizeof(ver));
  ctx = iec_buf_open(b, 0xA1);
  iec_buf_tlv(b, 0x06, OID_MMS_CONTEXT, sizeof(OID_MMS_CONTEXT));
  iec_buf_close(b, ctx);
  if (a && a->ap_title_n) {
    size_t t = iec_buf_open(b, 0xA2); /* 被叫应用进程标题 called AP-title */
    iec_buf_tlv(b, 0x06, a->ap_title, a->ap_title_n);
    iec_buf_close(b, t);
  }
  if (a && a->ae_qual >= 0) {
    size_t q = iec_buf_open(b, 0xA3);
    iec_buf_uint(b, 0x02, (uint32_t)a->ae_qual);
    iec_buf_close(b, q);
  }
  if (a && a->password[0]) {
    static const uint8_t req[] = {0x07, 0x80}; /* 认证要求位 authentication */
    iec_buf_tlv(b, 0x8A, req, 2);              /* 发送方 ACSE 要求 sender-acse-requirements */
    iec_buf_tlv(b, 0x8B, mech, sizeof(mech));
    auth = iec_buf_open(b, 0xAC);
    iec_buf_vis(b, 0x80, a->password); /* 口令，GraphicString */
    iec_buf_close(b, auth);
  }
  info = iec_buf_open(b, 0xBE);
  ext = iec_buf_open(b, 0x28);
  iec_buf_uint(b, 0x02, 3);
  any = iec_buf_open(b, 0xA0);
  iec_buf_bytes(b, initiate, n);
  iec_buf_close(b, any);
  iec_buf_close(b, ext);
  iec_buf_close(b, info);
  iec_buf_close(b, aarq);
  return 0;
}

/* 编码 ACSE 关联响应。
   b BER 缓冲；initiate；n 长度或个数。 */
static int build_aare(IecBuf *b, const uint8_t *initiate, size_t n) {
  size_t aare = iec_buf_open(b, 0x61);
  size_t ctx, info, ext, any;
  ctx = iec_buf_open(b, 0xA1);
  iec_buf_tlv(b, 0x06, OID_MMS_CONTEXT, sizeof(OID_MMS_CONTEXT));
  iec_buf_close(b, ctx);
  iec_buf_uint(b, 0x82, 0);
  iec_buf_uint(b, 0x83, 0);
  info = iec_buf_open(b, 0xBE);
  ext = iec_buf_open(b, 0x28);
  iec_buf_uint(b, 0x02, 3);
  any = iec_buf_open(b, 0xA0);
  iec_buf_bytes(b, initiate, n);
  iec_buf_close(b, any);
  iec_buf_close(b, ext);
  iec_buf_close(b, info);
  iec_buf_close(b, aare);
  return 0;
}

/* ISO 9506-2 ServiceSupportOptions：bit0=status。置位表示本库确实实现了该服务。
   对端常按此位串决定要不要发 FileOpen / Identify。
   b BER 缓冲；tag 元素名。 */
static void services_bits(IecBuf *b, uint8_t tag) {
  uint8_t bits[(IEC_MMS_SVC_BITS + 7) / 8];
  memset(bits, 0, sizeof(bits));
#define IEC_SVC_BIT(n) bits[(n) / 8] |= (uint8_t)(0x80 >> ((n) % 8))
  IEC_SVC_BIT(IEC_MMS_STATUS);
  IEC_SVC_BIT(IEC_MMS_GET_NAME_LIST);
  IEC_SVC_BIT(IEC_MMS_IDENTIFY);
  IEC_SVC_BIT(IEC_MMS_READ);
  IEC_SVC_BIT(IEC_MMS_WRITE);
  IEC_SVC_BIT(IEC_MMS_GET_VAR_ATTR);
  IEC_SVC_BIT(IEC_MMS_DEFINE_LIST);
  IEC_SVC_BIT(IEC_MMS_GET_LIST_ATTR);
  IEC_SVC_BIT(IEC_MMS_DELETE_LIST);
  IEC_SVC_BIT(IEC_MMS_OBTAIN_FILE);
  IEC_SVC_BIT(IEC_MMS_READ_JOURNAL);
  IEC_SVC_BIT(IEC_MMS_INIT_JOURNAL);
  IEC_SVC_BIT(IEC_MMS_REPORT_JOURNAL_STATUS);
  IEC_SVC_BIT(IEC_MMS_FILE_OPEN);
  IEC_SVC_BIT(IEC_MMS_FILE_READ);
  IEC_SVC_BIT(IEC_MMS_FILE_CLOSE);
  IEC_SVC_BIT(IEC_MMS_FILE_RENAME);
  IEC_SVC_BIT(IEC_MMS_FILE_DELETE);
  IEC_SVC_BIT(IEC_MMS_FILE_DIR);
  IEC_SVC_BIT(IEC_MMS_INFORMATION_REPORT);
  IEC_SVC_BIT(IEC_MMS_CONCLUDE);
  IEC_SVC_BIT(IEC_MMS_CANCEL);
#undef IEC_SVC_BIT
  iec_buf_bitstr_bytes(b, tag, bits, IEC_MMS_SVC_BITS);
}

static uint32_t clamp_u(uint32_t v, uint32_t lo, uint32_t hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

/* 从 Initiate 请求或响应取出协商参数。只看本层的 0x80/0x81/0x82。
   p 当前缓冲；n 长度或个数；pdu；calling；called。 */
int iec_mms_initiate_params(const uint8_t *p, size_t n, uint32_t *pdu, uint32_t *calling, uint32_t *called) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  if (!p || n < 2) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) == 0 && (tag == 0xA8 || tag == 0xA9)) {
    if (rd.off != rd.n) return -1; /* Initiate PDU 后面不能剩半截 */
    rd.p = v;
    rd.n = l;
    rd.off = 0;
  } else {
    rd.p = p;
    rd.n = n;
    rd.off = 0;
  }
  {
    int got_pdu = 0, got_calling = 0, got_called = 0, got_nest = 0, got_detail = 0;
    while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
      uint32_t u = 0;
      if (tag == 0x80) {
        if (got_pdu || !pdu || iec_rd_uint(v, l, &u) != 0 || !u) return -1; /* localDetailCalling 只能出现一次且不能是 0 */
        *pdu = u;
        got_pdu = 1;
      } else if (tag == 0x81) {
        if (got_calling || !calling || iec_rd_uint(v, l, &u) != 0 || !u) return -1; /* 未完成请求上限不能是 0 */
        *calling = u;
        got_calling = 1;
      } else if (tag == 0x82) {
        if (got_called || !called || iec_rd_uint(v, l, &u) != 0 || !u) return -1;
        *called = u;
        got_called = 1;
      } else if (tag == 0x83) {
        uint32_t nest = 0;
        if (got_nest || iec_rd_uint(v, l, &nest) != 0 || !nest) return -1; /* 嵌套层只能出现一次且不能是 0 */
        got_nest = 1;
      } else if (tag == 0xA4) {
        IecRd inn;
        uint8_t t2;
        const uint8_t *v2;
        size_t l2;
        int n80 = 0, n81 = 0, n82 = 0;
        if (got_detail) return -1; /* initRequestDetail 只能出现一次 */
        inn.p = v;
        inn.n = l;
        inn.off = 0;
        while (iec_rd_tlv(&inn, &t2, &v2, &l2) == 0) {
          if (t2 == 0x80) {
            uint32_t ver = 0;
            if (n80++ || iec_rd_uint(v2, l2, &ver) != 0 || ver != 1) return -1; /* MMS 版本必须是 1 */
          } else if (t2 == 0x81) {
            if (n81++ || !l2) return -1;
          } else if (t2 == 0x82) {
            if (n82++ || !l2) return -1;
          } else
            return -1; /* initRequestDetail 只能带版本和 CBB/服务位串 */
        }
        if (inn.off != inn.n || !n80 || !n81 || !n82) return -1; /* 版本、CBB、服务位串都必须带 */
        got_detail = 1;
      } else
        return -1; /* Initiate 不能带未知标签 */
    }
    if (rd.off != rd.n) return -1;
    if (!got_pdu || !got_calling || !got_called || !got_nest || !got_detail)
      return -1; /* Initiate 必有 PDU、未完成请求上限、嵌套层和 initRequestDetail */
  }
  return 0;
}

static int encode_initiate(IecBuf *b, uint8_t tag, uint32_t pdu_sz, uint32_t calling, uint32_t called) {
  size_t pdu, detail;
  pdu = iec_buf_open(b, tag);
  iec_buf_uint(b, 0x80, pdu_sz);
  iec_buf_uint(b, 0x81, calling);
  iec_buf_uint(b, 0x82, called);
  iec_buf_uint(b, 0x83, 10);
  detail = iec_buf_open(b, 0xA4);
  iec_buf_uint(b, 0x80, 1);
  services_bits(b, 0x81);
  services_bits(b, 0x82);
  iec_buf_close(b, detail);
  iec_buf_close(b, pdu);
  return 0;
}

/* 编码 MMS Initiate 请求。 */
int iec_mms_initiate_request(IecBuf *b) {
  return encode_initiate(b, 0xA8, 65000, IEC_MMS_OUTSTANDING_MAX, IEC_MMS_OUTSTANDING_MAX);
}
/* 编码 MMS Initiate 响应。按对端提议与本库上限取较小值。
   b BER 缓冲；req 请求缓冲，用完释放；n 长度或个数。 */
int iec_mms_initiate_response(IecBuf *b, const uint8_t *req, size_t n) {
  uint32_t pdu = 65000, calling = IEC_MMS_OUTSTANDING_MAX, called = IEC_MMS_OUTSTANDING_MAX;
  if (req && n && iec_mms_initiate_params(req, n, &pdu, &calling, &called) != 0) return -1;
  pdu = clamp_u(pdu, 1024, 65000);
  calling = clamp_u(calling, 1, IEC_MMS_OUTSTANDING_MAX);
  called = clamp_u(called, 1, IEC_MMS_OUTSTANDING_MAX);
  return encode_initiate(b, 0xA9, pdu, calling, called);
}

/* 套上会话层。ISO 8327：SPDU LI 与用户数据 PI 都可以用 0xFF+两字节长度，以承载大于 254 的 MMS PDU。
   out 输出；si；user 传给回调的指针；user_n。 */
static int session_wrap(IecBuf *out, uint8_t si, const uint8_t *user, size_t user_n, const IecOsiAddr *a) {
  uint8_t head[64];
  uint8_t fixed[64]; /* 固定头 12 + 主叫/被叫 SSEL，各最多 16 字节 */
  size_t h = 0, f = 0, total, pi_over;
  const uint8_t *ssel = a && a->ssel_n ? a->ssel : (const uint8_t *)"\x00\x01";
  uint8_t sn = a && a->ssel_n ? a->ssel_n : 2;
  if (sn > 16) sn = 16;
  memcpy(fixed + f, "\x05\x06\x13\x01\x00\x16\x01\x02\x14\x02\x00\x02", 12);
  f += 12;
  fixed[f++] = 0x33;
  fixed[f++] = sn;
  memcpy(fixed + f, ssel, sn);
  f += sn;
  fixed[f++] = 0x34;
  fixed[f++] = sn;
  memcpy(fixed + f, ssel, sn);
  f += sn;
  head[h++] = si;
  /* 用户数据 PI：短长度 1+1，长长度 1+1+2。 */
  pi_over = user_n < 255 ? 2u : 4u;
  total = f + pi_over + user_n;
  if (total < 255) {
    head[h++] = (uint8_t)total;
  } else {
    head[h++] = IEC_SES_LI_EXT;
    head[h++] = (uint8_t)(total >> 8);
    head[h++] = (uint8_t)total;
  }
  iec_buf_bytes(out, head, h);
  iec_buf_bytes(out, fixed, f);
  iec_buf_u8(out, IEC_SES_UDATA);
  if (user_n < 255) iec_buf_u8(out, (uint8_t)user_n);
  else {
    iec_buf_u8(out, IEC_SES_LI_EXT);
    iec_buf_u8(out, (uint8_t)(user_n >> 8));
    iec_buf_u8(out, (uint8_t)user_n);
  }
  iec_buf_bytes(out, user, user_n);
  return 0;
}

int iec_osi_associate_request_addr(IecBuf *out, const IecOsiAddr *a) {
  IecBuf init, aarq, cp;
  int rc;
  memset(&init, 0, sizeof(init));
  memset(&aarq, 0, sizeof(aarq));
  memset(&cp, 0, sizeof(cp));
  iec_mms_initiate_request(&init);
  build_aarq(&aarq, init.data, init.len, a);
  build_cp(&cp, aarq.data, aarq.len, a);
  rc = session_wrap(out, 0x0d, cp.data, cp.len, a);
  iec_buf_free(&init);
  iec_buf_free(&aarq);
  iec_buf_free(&cp);
  if (rc != 0) return rc;
  return iec_cotp_dt_prefix(out); /* 关联请求走 COTP DT */
}

int iec_osi_associate_request(IecBuf *out) { return iec_osi_associate_request_addr(out, NULL); }

int iec_osi_associate_response_addr(IecBuf *out, const uint8_t *initiate, size_t initiate_len, const IecOsiAddr *a) {
  IecBuf init, aare, cp;
  int rc;
  memset(&init, 0, sizeof(init));
  memset(&aare, 0, sizeof(aare));
  memset(&cp, 0, sizeof(cp));
  if (iec_mms_initiate_response(&init, initiate, initiate_len) != 0) {
    iec_buf_free(&init);
    return -1;
  }
  build_aare(&aare, init.data, init.len);
  build_cp(&cp, aare.data, aare.len, a);
  rc = session_wrap(out, 0x0e, cp.data, cp.len, a);
  iec_buf_free(&init);
  iec_buf_free(&aare);
  iec_buf_free(&cp);
  if (rc != 0) return rc;
  return iec_cotp_dt_prefix(out); /* 关联响应走 COTP DT */
}

int iec_osi_associate_response(IecBuf *out, const uint8_t *initiate, size_t initiate_len) {
  return iec_osi_associate_response_addr(out, initiate, initiate_len, NULL);
}

/* AARQ 协议版本必须是 2 字节 BIT STRING，unused 7，且带 version1。
   p AARQ 内容；n 长度。 */
static int aarq_ver_bits_ok(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (got || l != 2 || v[0] != 0x07 || !(v[1] & 0x80)) return -1;
      got = 1;
    }
  }
  if (rd.off != rd.n) return -1;
  return got ? 0 : -1;
}

/* AARQ/AARE 顶层某个字段必须出现且只能出现一次，内容不能空。
   p 当前缓冲；n 长度；want 标签。 */
static int acse_top_once(const uint8_t *p, size_t n, uint8_t want) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == want) {
      if (got || !l) return -1;
      got = 1;
    }
  }
  if (rd.off != rd.n) return -1;
  return got ? 0 : -1;
}

/* AARE 顶层必须带 result-source-diagnostic。本库编 0x83，对端也可以用构造 0xA3。
   不能钻进 user-info。
   p AARE 体；n 长度。 */
static int aare_diag_ok(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x83 || tag == 0xA3) {
      if (got || !l) return -1; /* diagnostic 只能出现一次且不能空 */
      got = 1;
    }
  }
  if (rd.off != rd.n) return -1;
  return got ? 0 : -1;
}

/* AARQ/AARE 顶层 application-context-name 必须是 MMS 上下文 1.0.9506.2.3。
   p 当前缓冲；n 长度。 */
static int acse_mms_ctx(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA1) {
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      int oid = 0;
      if (got) return -1; /* 上下文名只能出现一次 */
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
        if (t2 != 0x06) return -1; /* 上下文名里只能是 OID */
        if (oid || l2 != sizeof(OID_MMS_CONTEXT) || memcmp(v2, OID_MMS_CONTEXT, sizeof(OID_MMS_CONTEXT)) != 0)
          return -1; /* 必须是 MMS 应用上下文 */
        oid = 1;
      }
      if (in.off != in.n || !oid) return -1;
      got = 1;
    }
  }
  if (rd.off != rd.n) return -1;
  return got ? 0 : -1;
}

/* AARQ 顶层只能带 ISO 8650 规定的字段。
   p 当前缓冲；n 长度。 */
static int aarq_tags_ok(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint8_t seen[256];
  memset(seen, 0, sizeof(seen));
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag != 0x80 && tag != 0xA1 && tag != 0xA2 && tag != 0xA3 && tag != 0xA4 && tag != 0xA5 && tag != 0xA6 &&
        tag != 0xA7 && tag != 0xA8 && tag != 0xA9 && tag != 0x8A && tag != 0x8B && tag != 0xAC && tag != 0xBE)
      return -1; /* AARQ 不能带未知字段 */
    if (seen[tag]) return -1; /* AARQ 字段只能出现一次 */
    seen[tag] = 1;
  }
  return rd.off == rd.n ? 0 : -1;
}

/* AARE 顶层只能带 ISO 8650 规定的字段。
   p 当前缓冲；n 长度。 */
static int aare_tags_ok(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint8_t seen[256];
  memset(seen, 0, sizeof(seen));
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag != 0x80 && tag != 0xA1 && tag != 0x82 && tag != 0xA2 && tag != 0x83 && tag != 0xA3 && tag != 0xA4 &&
        tag != 0xA5 && tag != 0xA6 && tag != 0xA7 && tag != 0x8A && tag != 0x8B && tag != 0xAC && tag != 0xBE)
      return -1; /* AARE 不能带未知字段 */
    if (tag == 0x82 || tag == 0xA2) {
      if (seen[0x82] || seen[0xA2]) return -1; /* result 只能出现一种写法 */
    } else if (tag == 0x83 || tag == 0xA3) {
      if (seen[0x83] || seen[0xA3]) return -1; /* result-source-diagnostic 只能出现一种写法 */
    }
    if (seen[tag]) return -1; /* AARE 字段只能出现一次 */
    seen[tag] = 1;
  }
  return rd.off == rd.n ? 0 : -1;
}

/* user-information 必须是 EXTERNAL，里面一条 single-ASN1-type 的 Initiate。
   p AARQ/AARE 体；n 长度；want Initiate 标签。 */
static int acse_user_info(const uint8_t *p, size_t n, uint8_t want) {
  IecRd rd, ext, enc;
  uint8_t tag, t2, t3;
  const uint8_t *v, *v2, *v3;
  size_t l, l2, l3;
  int got = 0, saw_oid = 0, saw_ref = 0, saw_data = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag != 0xBE) continue;
    if (got) return -1; /* user-information 只能出现一次 */
    ext.p = v;
    ext.n = l;
    ext.off = 0;
    if (iec_rd_tlv(&ext, &t2, &v2, &l2) != 0 || t2 != 0x28) return -1; /* 必须是 EXTERNAL */
    if (ext.off != ext.n) return -1;
    enc.p = v2;
    enc.n = l2;
    enc.off = 0;
    while (iec_rd_tlv(&enc, &t3, &v3, &l3) == 0) {
      if (t3 == 0x06) {
        if (saw_oid || !l3) return -1; /* direct-reference 只能出现一次且不能空 */
        saw_oid = 1;
      } else if (t3 == 0x02) {
        if (saw_ref) return -1; /* indirect-reference 只能出现一次 */
        saw_ref = 1;
      } else if (t3 == 0xA0) {
        IecRd one;
        uint8_t t4;
        const uint8_t *v4;
        size_t l4;
        if (saw_data) return -1;
        one.p = v3;
        one.n = l3;
        one.off = 0;
        if (iec_rd_tlv(&one, &t4, &v4, &l4) != 0 || t4 != want) return -1; /* 必须是 Initiate */
        if (one.off != one.n) return -1;
        saw_data = 1;
      } else
        return -1; /* EXTERNAL 只能带引用和 single-ASN1-type */
    }
    if (enc.off != enc.n || !saw_data) return -1;
    got = 1;
  }
  if (rd.off != rd.n) return -1;
  return got ? 0 : -1;
}

/* 从 AARQ/AARE 的 user-information 取出 Initiate。
   ACSE 标签会和 MMS PDU 撞号，不能在 AARQ 里按 MMS 外形搜索。
   p AARQ 或 AARE 内容；n 长度；mms/mms_len 写出 Initiate PDU。 */
static int acse_take_mms(const uint8_t *p, size_t n, const uint8_t **mms, size_t *mms_len) {
  IecRd rd, ext, enc, one;
  uint8_t tag, t2, t3, t4;
  const uint8_t *v, *v2, *v3, *v4;
  size_t l, l2, l3, l4;
  int got = 0;
  if (!p || !n || !mms || !mms_len) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    int saw_data = 0;
    if (tag != 0xBE) continue;
    if (got) return -1; /* user-information 只能出现一次 */
    ext.p = v;
    ext.n = l;
    ext.off = 0;
    if (iec_rd_tlv(&ext, &t2, &v2, &l2) != 0 || t2 != 0x28) return -1; /* 必须是 EXTERNAL */
    if (ext.off != ext.n) return -1;
    enc.p = v2;
    enc.n = l2;
    enc.off = 0;
    while (iec_rd_tlv(&enc, &t3, &v3, &l3) == 0) {
      if (t3 == 0x06 || t3 == 0x02) continue; /* 引用字段，Initiate 在 single-ASN1-type */
      if (t3 != 0xA0 || saw_data) return -1;
      one.p = v3;
      one.n = l3;
      one.off = 0;
      if (iec_rd_tlv(&one, &t4, &v4, &l4) != 0 || one.off != one.n) return -1;
      if (t4 != IEC_MMS_PDU_INITIATE_REQ && t4 != IEC_MMS_PDU_INITIATE_RESP) return -1;
      *mms = v3;
      *mms_len = l3;
      saw_data = 1;
    }
    if (enc.off != enc.n || !saw_data) return -1;
    got = 1;
  }
  if (rd.off != rd.n) return -1;
  return got ? 0 : -1;
}

/* 关联请求用户数据里必须带且只能带一份 AARQ。
   user 会话用户数据；n 长度。 */
int iec_osi_aarq_ok(const uint8_t *user, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int saw = 0;
  if (!user || !n) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x60) {
      if (saw) return -1; /* AARQ 只能出现一次 */
      if (aarq_tags_ok(v, l) != 0) return -1; /* AARQ 不能带未知字段 */
      if (acse_top_once(v, l, 0x80) != 0) return -1; /* AARQ 必须带协议版本 */
      if (aarq_ver_bits_ok(v, l) != 0) return -1; /* 协议版本必须含 version1 */
      if (acse_mms_ctx(v, l) != 0) return -1; /* AARQ 必须带 MMS 应用上下文 */
      if (acse_user_info(v, l, IEC_MMS_PDU_INITIATE_REQ) != 0) return -1; /* AARQ 必须带 Initiate-Request */
      saw = 1;
    } else if (tag & 0x20) {
      if (iec_osi_aarq_ok(v, l) == 0) {
        if (saw) return -1;
        saw = 1;
      }
    }
  }
  if (rd.off != rd.n) return -1;
  return saw ? 0 : -1;
}

/* 在关联用户数据里找到唯一一份 AARQ。
   user 会话用户数据；n 长度；body/body_n 写出 AARQ 内容。 */
static int find_aarq(const uint8_t *user, size_t n, const uint8_t **body, size_t *body_n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int saw = 0;
  if (!user || !n || !body || !body_n) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x60) {
      if (saw) return -1;
      *body = v;
      *body_n = l;
      saw = 1;
    } else if (tag & 0x20) {
      if (find_aarq(v, l, body, body_n) == 0) {
        if (saw) return -1;
        saw = 1;
      }
    }
  }
  if (rd.off != rd.n) return -1;
  return saw ? 0 : -1;
}

/* 本端配置了被叫 AP-title 或 AE-qualifier 时，AARQ 必须带上相同值。
   user 会话用户数据；n 长度；a 本端 OSI，可空。 */
int iec_osi_aarq_ap_ok(const uint8_t *user, size_t n, const IecOsiAddr *a) {
  const uint8_t *body = NULL;
  size_t body_n = 0;
  IecRd rd, inner;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  int saw_ap = 0, saw_ae = 0, ae = -1;
  const uint8_t *oid = NULL;
  size_t oid_n = 0;
  if (!a) return 0;
  if (!a->ap_title_n && a->ae_qual < 0) return 0; /* 本端没配这两项就不核对 */
  if (find_aarq(user, n, &body, &body_n) != 0) return -1;
  rd.p = body;
  rd.n = body_n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA2) {
      if (saw_ap) return -1;
      inner.p = v;
      inner.n = l;
      inner.off = 0;
      if (iec_rd_tlv(&inner, &t2, &v2, &l2) != 0 || t2 != 0x06 || !l2) return -1;
      if (inner.off != inner.n) return -1; /* AP-title 里只能有一条 OID */
      oid = v2;
      oid_n = l2;
      saw_ap = 1;
    } else if (tag == 0xA3) {
      uint32_t q = 0;
      if (saw_ae) return -1;
      inner.p = v;
      inner.n = l;
      inner.off = 0;
      if (iec_rd_tlv(&inner, &t2, &v2, &l2) != 0 || t2 != 0x02) return -1;
      if (iec_rd_uint(v2, l2, &q) != 0 || q > 65535) return -1;
      if (inner.off != inner.n) return -1;
      ae = (int)q;
      saw_ae = 1;
    }
  }
  if (rd.off != rd.n) return -1;
  if (a->ap_title_n) {
    if (!saw_ap || oid_n != a->ap_title_n || memcmp(oid, a->ap_title, oid_n) != 0) return -1;
  }
  if (a->ae_qual >= 0) {
    if (!saw_ae || ae != a->ae_qual) return -1;
  }
  return 0;
}

/* 从 AARQ 取出 GraphicString 口令。
   user 会话用户数据；n 长度；dst/cap 写出。找到返回 0。 */
int iec_osi_aarq_password(const uint8_t *user, size_t n, char *dst, size_t cap) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  if (!user || !dst || cap == 0) return -1;
  dst[0] = 0;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xAC) {
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t n2;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &n2) == 0) {
        if ((t2 == 0x80 || t2 == 0x8A || t2 == 0x13) && n2) {
          /* 装不下失败，不截断，避免和错误口令误比。口令只能 ISO 646 可打印。 */
          if (dst[0]) return -1; /* 口令只能出现一次 */
          if (!iec_vis_charset_ok(v2, n2) || iec_copy_vis_fit(v2, n2, dst, cap) != 0) return -1;
          if (in.off != in.n) return -1; /* 口令后面不能再夹别的 TLV */
          return 0;
        }
        if ((t2 & 0x20) && iec_osi_aarq_password(v2, n2, dst, cap) == 0) {
          if (in.off != in.n) return -1;
          return 0;
        }
      }
      if (in.off != in.n) return -1;
    }
    if ((tag & 0x20) && iec_osi_aarq_password(v, l, dst, cap) == 0) {
      if (rd.off != rd.n) return -1; /* 装口令的结构后面不能再夹别的 TLV */
      return 0;
    }
  }
  if (rd.off != rd.n) return -1;
  return dst[0] ? 0 : -1;
}

/* 会话 Abort，SI=25。 */
int iec_osi_abort(IecBuf *out) {
  return iec_buf_bytes(out, "\x19\x00", 2);
}
/* 会话 Abort Accept，SI=26。 */
int iec_osi_abort_accept(IecBuf *out) {
  return iec_buf_bytes(out, "\x1a\x00", 2);
}

/* CP/CPA 里必须同时出现 ACSE 和 MMS 抽象语法 OID。上下文号可以互换。
   p 当前缓冲；n 长度；acse/mms 见过则置 1。 */
static int cp_oid_walk(const uint8_t *p, size_t n, int *acse, int *mms) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x06) {
      if (l == sizeof(OID_ACSE) && memcmp(v, OID_ACSE, sizeof(OID_ACSE)) == 0) *acse = 1;
      if (l == sizeof(OID_MMS_ABSTRACT) && memcmp(v, OID_MMS_ABSTRACT, sizeof(OID_MMS_ABSTRACT)) == 0) *mms = 1;
    } else if (tag & 0x20) {
      if (cp_oid_walk(v, l, acse, mms) != 0) return -1;
    }
  }
  return rd.off == rd.n ? 0 : -1;
}

/* CP/CPA 里必须有且只能有一份 fully-encoded-data。
   p 当前缓冲；n 长度；saw 见过则置 1。 */
static int cp_fed_walk(const uint8_t *p, size_t n, int *saw) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x61) {
      if (*saw) return -1; /* fully-encoded-data 只能出现一次 */
      *saw = 1;
    } else if (tag & 0x20) {
      if (cp_fed_walk(v, l, saw) != 0) return -1;
    }
  }
  return rd.off == rd.n ? 0 : -1;
}

/* 表示上下文定义必须带上下文号、抽象语法，传送语法必须是 BER。
   p 0xA4 内容；n 长度。 */
static int cp_ctx_list_ok(const uint8_t *p, size_t n) {
  IecRd rd, one, ts;
  uint8_t tag, t2, t3;
  const uint8_t *v, *v2, *v3;
  size_t l, l2, l3;
  int nctx = 0;
  uint32_t ids[16];
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    int saw_id = 0, saw_abs = 0, saw_ber = 0, saw_ts = 0, nts = 0, k;
    uint32_t id = 0;
    if (tag != 0x30) return -1; /* 上下文定义必须是 SEQUENCE */
    one.p = v;
    one.n = l;
    one.off = 0;
    while (iec_rd_tlv(&one, &t2, &v2, &l2) == 0) {
      if (t2 == 0x02) {
        if (saw_id || iec_rd_uint(v2, l2, &id) != 0 || !id) return -1; /* 上下文号不能是 0 */
        for (k = 0; k < nctx; k++)
          if (ids[k] == id) return -1; /* 上下文号不能重复 */
        saw_id = 1;
      } else if (t2 == 0x06) {
        if (saw_abs || !l2) return -1; /* 抽象语法 OID 不能空 */
        saw_abs = 1;
      } else if (t2 == 0x30) {
        if (saw_ts) return -1; /* 传送语法表只能出现一次 */
        saw_ts = 1;
        ts.p = v2;
        ts.n = l2;
        ts.off = 0;
        while (iec_rd_tlv(&ts, &t3, &v3, &l3) == 0) {
          if (t3 != 0x06) return -1;
          nts++;
          if (l3 == sizeof(OID_BER) && memcmp(v3, OID_BER, sizeof(OID_BER)) == 0) saw_ber = 1;
        }
        if (ts.off != ts.n || nts != 1 || !saw_ber) return -1; /* 传送语法只能是一条 BER */
      } else
        return -1;
    }
    if (one.off != one.n || !saw_id || !saw_abs || !saw_ts || !saw_ber) return -1;
    if (nctx >= 16) return -1;
    ids[nctx++] = id;
  }
  if (rd.off != rd.n || nctx < 2) return -1; /* 至少要有 ACSE 和 MMS 两个上下文 */
  return 0;
}

/* CPA 上下文结果表：每条必须接受，传送语法若带则必须是 BER。
   p 0xA5 内容；n 长度。 */
static int cp_res_list_ok(const uint8_t *p, size_t n) {
  IecRd rd, one;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  int nres = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    int saw_res = 0, saw_ts = 0;
    if (tag != 0x30) return -1; /* 结果项必须是 SEQUENCE */
    one.p = v;
    one.n = l;
    one.off = 0;
    while (iec_rd_tlv(&one, &t2, &v2, &l2) == 0) {
      uint32_t u = 0;
      if (t2 == 0x02 || t2 == 0x80) {
        if (saw_res || iec_rd_uint(v2, l2, &u) != 0 || u != 0) return -1; /* 结果必须是接受 0 */
        saw_res = 1;
      } else if (t2 == 0x06) {
        if (saw_ts || l2 != sizeof(OID_BER) || memcmp(v2, OID_BER, sizeof(OID_BER)) != 0) return -1;
        saw_ts = 1;
      } else
        return -1;
    }
    if (one.off != one.n || !saw_res) return -1;
    nres++;
  }
  if (rd.off != rd.n || nres < 2) return -1; /* 至少要有 ACSE 和 MMS 两条结果 */
  return 0;
}

/* CP/CPA 必须是正常模式，带上下文表和 fully-encoded-data。
   p CP/CPA 体；n 长度。 */
static int cp_struct_ok(const uint8_t *p, size_t n) {
  IecRd rd, mode, normal;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  int saw_mode = 0, saw_norm = 0, saw_ctx = 0, saw_fed = 0;
  int saw_ver = 0, saw_cgp = 0, saw_cdp = 0, saw_rgp = 0, saw_res = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA0) {
      uint32_t mv = 0;
      if (saw_mode) return -1;
      mode.p = v;
      mode.n = l;
      mode.off = 0;
      if (iec_rd_tlv(&mode, &t2, &v2, &l2) != 0 || t2 != 0x80) return -1;
      if (iec_rd_uint(v2, l2, &mv) != 0 || mv != 1) return -1; /* 必须是正常模式 */
      if (mode.off != mode.n) return -1;
      saw_mode = 1;
    } else if (tag == 0xA2) {
      if (saw_norm) return -1;
      normal.p = v;
      normal.n = l;
      normal.off = 0;
      while (iec_rd_tlv(&normal, &t2, &v2, &l2) == 0) {
        if (t2 == 0xA4) {
          if (saw_ctx) return -1;
          if (cp_ctx_list_ok(v2, l2) != 0) return -1;
          saw_ctx = 1;
        } else if (t2 == 0xA5) {
          if (saw_res) return -1; /* 上下文结果表只能出现一次 */
          if (cp_res_list_ok(v2, l2) != 0) return -1;
          saw_res = 1;
        } else if (t2 == 0x61) {
          if (saw_fed) return -1;
          saw_fed = 1;
        } else if (t2 == 0x80) {
          if (saw_ver || !l2) return -1; /* 协议版本只能出现一次且不能空 */
          saw_ver = 1;
        } else if (t2 == 0x81) {
          if (saw_cgp || !l2) return -1; /* 主叫 PSEL 只能出现一次且不能空 */
          saw_cgp = 1;
        } else if (t2 == 0x82) {
          if (saw_cdp || !l2) return -1; /* 被叫 PSEL 只能出现一次且不能空 */
          saw_cdp = 1;
        } else if (t2 == 0x83) {
          if (saw_rgp || !l2) return -1; /* 响应 PSEL 只能出现一次且不能空 */
          saw_rgp = 1;
        } else
          return -1; /* 正常模式参数不能带未知字段 */
      }
      if (normal.off != normal.n || !saw_fed) return -1;
      if (!saw_ctx || !saw_cgp || !saw_cdp) return -1; /* 必须带上下文表和主叫/被叫 PSEL */
      saw_norm = 1;
    } else
      return -1; /* CP/CPA 只能带模式选择和正常模式参数 */
  }
  if (rd.off != rd.n || !saw_mode || !saw_norm) return -1;
  return 0;
}

/* 关联会话用户数据必须是一份表示层 CP/CPA（0x31）。
   user 会话用户数据；n 长度。 */
int iec_osi_cp_ok(const uint8_t *user, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int saw = 0, acse = 0, mms = 0;
  if (!user || n < 2) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x31) return -1;
  if (rd.off != rd.n) return -1; /* CP 后面不能再夹字节 */
  if (cp_struct_ok(v, l) != 0) return -1; /* 必须是正常模式、上下文表和 fully-encoded-data */
  if (cp_fed_walk(v, l, &saw) != 0 || !saw) return -1; /* 必须带 fully-encoded-data */
  if (cp_oid_walk(v, l, &acse, &mms) != 0 || !acse || !mms)
    return -1; /* 表示上下文必须同时有 ACSE 和 MMS */
  return 0;
}

/* 从 CP/CPA 取出被叫 PSEL（正常模式 0x82）。
   user 会话用户数据；n 长度；sel/sel_n 写出。 */
static int cp_called_psel(const uint8_t *user, size_t n, const uint8_t **sel, uint8_t *sel_n) {
  IecRd rd, body, normal;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  if (!user || n < 2 || !sel || !sel_n) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x31 || rd.off != rd.n) return -1;
  body.p = v;
  body.n = l;
  body.off = 0;
  while (iec_rd_tlv(&body, &tag, &v, &l) == 0) {
    if (tag != 0xA2) continue;
    normal.p = v;
    normal.n = l;
    normal.off = 0;
    while (iec_rd_tlv(&normal, &t2, &v2, &l2) == 0) {
      if (t2 != 0x82) continue;
      if (!l2 || l2 > 255) return -1;
      *sel = v2;
      *sel_n = (uint8_t)l2;
      return 0;
    }
  }
  return -1;
}

/* 关联 CP/CPA 的被叫 PSEL 必须与本端选择子一致。
   user 会话用户数据；n 长度；a 本端 OSI，空则按缺省 00 00 00 01。 */
int iec_osi_cp_psel_ok(const uint8_t *user, size_t n, const IecOsiAddr *a) {
  const uint8_t *sel = NULL;
  uint8_t sel_n = 0;
  const uint8_t *want = a && a->psel_n ? a->psel : (const uint8_t *)"\x00\x00\x00\x01";
  uint8_t want_n = a && a->psel_n ? a->psel_n : 4;
  if (cp_called_psel(user, n, &sel, &sel_n) != 0) return -1;
  if (sel_n != want_n || memcmp(sel, want, sel_n) != 0) return -1;
  return 0;
}
/* 把 MMS 放进会话数据传送。
   out 输出；mms MMS PDU；n 长度或个数。 */
int iec_osi_data(IecBuf *out, const uint8_t *mms, size_t n) {
  IecBuf pdv;
  memset(&pdv, 0, sizeof(pdv));
  add_pdv(&pdv, mms, n);
  {
    IecBuf ses;
    memset(&ses, 0, sizeof(ses));
    iec_buf_bytes(&ses, "\x01\x00", 2); /* 会话 SI=1 数据传送，LI=0 表示用户数据跟在后面 */
    iec_buf_bytes(&ses, pdv.data, pdv.len);
    iec_buf_free(&pdv);
    if (iec_cotp_dt_wrap(out, ses.data, ses.len) != 0) {
      iec_buf_free(&ses);
      return -1;
    }
    iec_buf_free(&ses);
  }
  return 0;
}

/* 套上 RFC 1006 TPKT，版本 3。
   dst 调用方缓冲；payload 帧内用户数据；n 长度或个数。 */
int iec_tpkt_wrap(IecBuf *dst, const uint8_t *payload, size_t n) {
  uint8_t h[4];
  uint16_t L = (uint16_t)(n + 4);
  h[0] = 3;
  h[1] = 0;
  h[2] = (uint8_t)(L >> 8);
  h[3] = (uint8_t)L;
  if (iec_buf_bytes(dst, h, 4) != 0) return -1;
  return iec_buf_bytes(dst, payload, n);
}

/* 识别 COTP 连接请求并取出源引用。
   p 当前缓冲；n 长度或个数；src_ref。 */
int iec_osi_cr(const uint8_t *p, size_t n, uint16_t *src_ref) {
  if (!p || n < 7 || p[1] != IEC_COTP_CR) return -1;
  if ((size_t)p[0] + 1u != n) return -1; /* LI 必须刚好覆盖本 TPDU */
  if (p[2] || p[3]) return -1; /* CR 的目的引用必须是 0 */
  if (!p[4] && !p[5]) return -1; /* CR 的源引用不能是 0 */
  if (p[6] != 0) return -1; /* class 0 */
  if (src_ref) *src_ref = (uint16_t)((p[4] << 8) | p[5]);
  return 0;
}

/* 识别 COTP 连接确认。LI 必须刚好覆盖本 TPDU。
   p TPKT 载荷；n 长度。 */
int iec_osi_cc_ok(const uint8_t *p, size_t n) {
  if (!p || n < 7 || p[1] != IEC_COTP_CC) return -1;
  if ((size_t)p[0] + 1u != n) return -1; /* LI 必须刚好覆盖本 TPDU */
  if (!p[2] && !p[3]) return -1; /* CC 的目的引用不能是 0 */
  if (!p[4] && !p[5]) return -1; /* CC 的源引用不能是 0 */
  if (p[6] != 0) return -1; /* class 0 */
  return 0;
}

/* 识别 COTP 断开。LI 必须刚好覆盖本 TPDU。
   p TPKT 载荷；n 长度。 */
int iec_osi_dr_ok(const uint8_t *p, size_t n) {
  if (!p || n < 7 || p[1] != IEC_COTP_DR) return -1;
  if ((size_t)p[0] + 1u != n) return -1; /* LI 必须刚好覆盖本 TPDU */
  return 0;
}

/* 从 COTP CR/CC 取出被叫 TSEL。主叫和被叫 TSEL 都必须出现且只能出现一次。
   p TPKT 载荷；n 长度；sel/sel_n 写出。 */
int iec_osi_cotp_called_tsel(const uint8_t *p, size_t n, const uint8_t **sel, uint8_t *sel_n) {
  size_t i;
  int saw = 0, saw_c1 = 0, saw_sz = 0;
  if (!p || n < 7 || !sel || !sel_n) return -1;
  if (p[1] != IEC_COTP_CR && p[1] != IEC_COTP_CC) return -1;
  if ((size_t)p[0] + 1u != n) return -1;
  i = 7;
  while (i + 2 <= n) {
    uint8_t code = p[i];
    uint8_t ln = p[i + 1];
    if (i + 2u + ln > n) return -1; /* 参数长度不能超出 TPDU */
    if (code == 0xC0) {
      if (saw_sz || ln != 1) return -1; /* TPDU 长度参数只能出现一次且 1 字节 */
      saw_sz = 1;
    } else if (code == IEC_COTP_TSEL) {
      if (saw_c1 || !ln) return -1; /* 主叫 TSEL 只能出现一次且不能空 */
      saw_c1 = 1;
    } else if (code == 0xC2) {
      if (saw || !ln) return -1; /* 被叫 TSEL 只能出现一次且不能空 */
      *sel = p + i + 2;
      *sel_n = ln;
      saw = 1;
    } else
      return -1; /* class 0 连接不能带未知参数 */
    i += 2u + ln;
  }
  if (i != n) return -1; /* 参数区不能剩半截 */
  return (saw && saw_c1) ? 0 : -1; /* 主叫和被叫 TSEL 都必须带 */
}

/* 被叫 TSEL 必须与本端选择子一致。
   p TPKT 载荷；n 长度；a 本端寻址，空则用缺省 0001。 */
int iec_osi_cotp_tsel_ok(const uint8_t *p, size_t n, const IecOsiAddr *a) {
  const uint8_t *sel = NULL;
  uint8_t sel_n = 0;
  IecOsiAddr def;
  if (!a) {
    iec_osi_addr_default(&def);
    a = &def;
  }
  if (!a->tsel_n) return -1;
  if (iec_osi_cotp_called_tsel(p, n, &sel, &sel_n) != 0) return -1;
  if (sel_n != a->tsel_n || memcmp(sel, a->tsel, sel_n) != 0) return -1; /* 被叫 TSEL 必须对上 */
  return 0;
}

/* AARE 顶层 result 必须是接受 0。本库编 0x82，对端也可以用构造 0xA2。
   不能钻进 user-info，否则会把 Initiate 的 0x82 当成 result。
   p 当前缓冲；n 长度；got 见过则置 1。 */
static int aare_result_walk(const uint8_t *p, size_t n, int *got) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x82) {
      uint32_t u = 0;
      if (*got || iec_rd_uint(v, l, &u) != 0 || u != 0) return -1; /* result 只能出现一次且必须接受 */
      *got = 1;
    } else if (tag == 0xA2) {
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      int inner = 0;
      if (*got) return -1;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
        uint32_t u = 0;
        if (t2 != 0x02 && t2 != 0x80) return -1; /* 构造 result 里只能是结果整数 */
        if (inner || iec_rd_uint(v2, l2, &u) != 0 || u != 0) return -1;
        inner = 1;
      }
      if (in.off != in.n || !inner) return -1;
      *got = 1;
    }
  }
  return rd.off == rd.n ? 0 : -1;
}

/* 关联应答用户数据里必须带 AARE，且 result 为接受。
   user 会话用户数据；n 长度。 */
int iec_osi_aare_ok(const uint8_t *user, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int saw = 0;
  if (!user || !n) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x61 && aare_tags_ok(v, l) == 0) {
      int got = 0;
      if (saw) return -1; /* AARE 只能出现一次 */
      if (acse_mms_ctx(v, l) != 0) return -1; /* AARE 必须带 MMS 应用上下文 */
      if (acse_user_info(v, l, IEC_MMS_PDU_INITIATE_RESP) != 0) return -1; /* AARE 必须带 Initiate-Response */
      if (aare_result_walk(v, l, &got) != 0 || !got) return -1;
      if (aare_diag_ok(v, l) != 0) return -1; /* AARE 必须带 result-source-diagnostic */
      saw = 1;
    } else if (tag & 0x20) {
      /* 表示层 fully-encoded-data 也是 0x61，不能当成 AARE 直接判失败。 */
      if (iec_osi_aare_ok(v, l) == 0) {
        if (saw) return -1;
        saw = 1;
      }
    }
  }
  if (rd.off != rd.n) return -1;
  return saw ? 0 : -1;
}

/* 套上 COTP DT。ses 是会话 SPDU。
   out 输出；ses 会话字节；n 长度。 */
int iec_cotp_dt_wrap(IecBuf *out, const uint8_t *ses, size_t n) {
  uint8_t h[3];
  if (!out || (!ses && n)) return -1;
  h[0] = 2;
  h[1] = IEC_COTP_DT;
  h[2] = 0x80; /* EOT，一条 TSDU 一次发完 */
  if (iec_buf_bytes(out, h, 3) != 0) return -1;
  return n ? iec_buf_bytes(out, ses, n) : 0;
}

/* 解开一条 COTP DT。头必须是 LI=2、0xF0，后面不能剩半截。
   p TPKT 载荷；n 长度；user/user_n 会话字节；eot 写出。 */
int iec_cotp_dt_split(const uint8_t *p, size_t n, const uint8_t **user, size_t *user_n, int *eot) {
  if (!p || n < 3 || p[0] != 2 || p[1] != IEC_COTP_DT) return -1;
  if (p[2] & 0x7F) return -1; /* class 0 的 TPDU 序号必须是 0 */
  if (user) *user = p + 3;
  if (user_n) *user_n = n - 3;
  if (eot) *eot = (p[2] & 0x80) ? 1 : 0;
  return 0;
}

/* 在已编码的会话缓冲前插入 COTP DT。
   ses 会话缓冲，成功后变成 DT+会话。 */
int iec_cotp_dt_prefix(IecBuf *ses) {
  IecBuf tmp;
  int rc;
  if (!ses) return -1;
  memset(&tmp, 0, sizeof(tmp));
  rc = iec_cotp_dt_wrap(&tmp, ses->data, ses->len);
  iec_buf_free(ses);
  if (rc != 0) {
    iec_buf_free(&tmp);
    return -1;
  }
  *ses = tmp;
  return 0;
}

/* 编码 COTP 连接确认。
   out 输出；dst_ref；src_ref。 */
int iec_osi_cc(IecBuf *out, uint16_t dst_ref, uint16_t src_ref) {
  return iec_osi_cc_build(out, dst_ref, src_ref, NULL);
}

/* 解析会话 SPDU，取出用户数据。
   p 当前缓冲；n 长度或个数；si；user 传给回调的指针；user_len。 */
int iec_osi_parse_spdu(const uint8_t *p, size_t n, int *si, const uint8_t **user, size_t *user_len) {
  size_t i, li, end;
  if (!p || n < 2) return -1;
  *si = p[0];
  if (p[1] == IEC_SES_LI_EXT) { /* 扩展长度：LI=0xFF 后跟两字节 */
    if (n < 4) return -1;
    li = ((size_t)p[2] << 8) | p[3];
    i = 4;
  } else {
    li = p[1];
    i = 2;
  }
  if (*si == 1 && li == 0) { /* 数据传送：参数区为空，后面全是表示层 */
    *user = p + i;
    *user_len = n - i;
    return 0;
  }
  end = i + li;
  if (end > n) return -1; /* LI 超出缓冲不能截短当成功 */
  if (end != n) return -1; /* LI 之后不能再夹字节 */
  while (i + 2 <= end) {
    uint8_t pi = p[i];
    size_t pl;
    size_t hdr = 2;
    /* 参数 PI 同样允许 0xFF 扩展长度，否则大 MMS 读响应解不开。 */
    if (p[i + 1] == IEC_SES_LI_EXT) {
      if (i + 4 > end) return -1;
      pl = ((size_t)p[i + 2] << 8) | p[i + 3];
      hdr = 4;
    } else {
      pl = p[i + 1];
    }
    if (i + hdr + pl > end) return -1; /* PI 长度不能超出 LI */
    if (pi == IEC_SES_UDATA) {
      *user = p + i + hdr;
      *user_len = pl;
      if (i + hdr + pl != end) return -1; /* 用户数据 PI 后面不能再夹参数 */
      return 0;
    }
    i += hdr + pl;
  }
  if (i != end) return -1; /* 参数区不能剩半截 PI */
  *user = NULL;
  *user_len = 0;
  return 0;
}

/* CONNECT/ACCEPT 必须带主叫 SSEL；被叫 SSEL 必须与本端选择子一致。
   p 会话 SPDU；n 长度；a 本端寻址，空则用缺省 0001。 */
int iec_osi_ses_ssel_ok(const uint8_t *p, size_t n, const IecOsiAddr *a) {
  size_t i, li, end;
  const uint8_t *sel = NULL;
  uint8_t sel_n = 0;
  int saw = 0, saw_c1 = 0, saw_pgi = 0, saw_req = 0, saw_ud = 0;
  IecOsiAddr def;
  if (!p || n < 2) return -1;
  if (p[0] != IEC_SES_CN && p[0] != IEC_SES_AC) return -1;
  if (!a) {
    iec_osi_addr_default(&def);
    a = &def;
  }
  if (!a->ssel_n) return -1;
  if (p[1] == IEC_SES_LI_EXT) {
    if (n < 4) return -1;
    li = ((size_t)p[2] << 8) | p[3];
    i = 4;
  } else {
    li = p[1];
    i = 2;
  }
  end = i + li;
  if (end > n || end != n) return -1;
  while (i + 2 <= end) {
    uint8_t pi = p[i];
    size_t pl;
    size_t hdr = 2;
    if (p[i + 1] == IEC_SES_LI_EXT) {
      if (i + 4 > end) return -1;
      pl = ((size_t)p[i + 2] << 8) | p[i + 3];
      hdr = 4;
    } else {
      pl = p[i + 1];
    }
    if (i + hdr + pl > end) return -1;
    if (pi == 0x05) {
      if (saw_pgi) return -1; /* Connect/Accept Item 只能出现一次 */
      saw_pgi = 1;
    } else if (pi == 0x14) {
      if (saw_req) return -1; /* 用户需求只能出现一次 */
      saw_req = 1;
    } else if (pi == IEC_SES_UDATA) {
      if (saw_ud || !pl) return -1; /* 用户数据只能出现一次且不能空 */
      saw_ud = 1;
    } else if (pi == 0x33) {
      if (saw_c1 || !pl || pl > 16) return -1; /* 主叫 SSEL 只能出现一次且不能空 */
      saw_c1 = 1;
    } else if (pi == 0x34) {
      if (saw || !pl || pl > 16) return -1; /* 被叫 SSEL 只能出现一次且不能空 */
      sel = p + i + hdr;
      sel_n = (uint8_t)pl;
      saw = 1;
    } else
      return -1; /* CONNECT/ACCEPT 不能带未知参数 */
    i += hdr + pl;
  }
  if (i != end || !saw || !saw_c1 || !saw_pgi || !saw_req || !saw_ud)
    return -1; /* 必须带连接项、用户需求、选择子和用户数据 */
  if (sel_n != a->ssel_n || memcmp(sel, a->ssel, sel_n) != 0) return -1; /* 被叫 SSEL 必须对上 */
  return 0;
}

/* 在会话参数区里找协议选项、版本和用户需求。Connect/Accept Item 是 PGI 5。
   p 参数区；n 长度；saw_ver/saw_req/saw_opt 见过则置 1。 */
static int ses_cn_walk(const uint8_t *p, size_t n, int *saw_ver, int *saw_req, int *saw_opt, int *saw_pgi) {
  size_t i = 0;
  while (i + 2 <= n) {
    uint8_t pi = p[i];
    size_t pl;
    size_t hdr = 2;
    if (p[i + 1] == IEC_SES_LI_EXT) {
      if (i + 4 > n) return -1;
      pl = ((size_t)p[i + 2] << 8) | p[i + 3];
      hdr = 4;
    } else {
      pl = p[i + 1];
    }
    if (i + hdr + pl > n) return -1;
    if (pi == 0x05) {
      if (*saw_pgi) return -1; /* Connect/Accept Item 只能出现一次 */
      if (ses_cn_walk(p + i + hdr, pl, saw_ver, saw_req, saw_opt, saw_pgi) != 0) return -1;
      *saw_pgi = 1;
    } else if (pi == 0x13) {
      if (*saw_opt || pl != 1) return -1; /* 协议选项只能出现一次且 1 字节 */
      *saw_opt = 1;
    } else if (pi == 0x16) {
      if (*saw_ver || pl != 1 || !(p[i + hdr] & 0x02)) return -1; /* 版本必须是 1 字节且含第 2 版 */
      *saw_ver = 1;
    } else if (pi == 0x14) {
      if (*saw_req || pl != 2) return -1; /* 会话用户需求只能出现一次且 2 字节 */
      *saw_req = 1;
    } else if (pi == 0x33 || pi == 0x34 || pi == IEC_SES_UDATA)
      ; /* 选择子和用户数据由其它检查处理 */
    else
      return -1; /* CONNECT/ACCEPT 不能带未知参数 */
    i += hdr + pl;
  }
  return i == n ? 0 : -1;
}

/* CONNECT/ACCEPT 必须带协议选项、会话版本和用户需求。版本必须含第 2 版。
   p 会话 SPDU；n 长度。 */
int iec_osi_ses_cn_ok(const uint8_t *p, size_t n) {
  size_t i, li, end;
  int saw_ver = 0, saw_req = 0, saw_opt = 0, saw_pgi = 0;
  if (!p || n < 2) return -1;
  if (p[0] != IEC_SES_CN && p[0] != IEC_SES_AC) return -1;
  if (p[1] == IEC_SES_LI_EXT) {
    if (n < 4) return -1;
    li = ((size_t)p[2] << 8) | p[3];
    i = 4;
  } else {
    li = p[1];
    i = 2;
  }
  end = i + li;
  if (end > n || end != n) return -1;
  if (ses_cn_walk(p + i, end - i, &saw_ver, &saw_req, &saw_opt, &saw_pgi) != 0) return -1;
  return (saw_pgi && saw_ver && saw_req && saw_opt) ? 0 : -1; /* 必须带连接项、协议选项、版本和用户需求 */
}

/* 判断一个 TLV 是不是 MMS PDU。
   tag BER 标签；v 写入值；n 长度或个数。 */
static int looks_like_mms(uint8_t tag, const uint8_t *v, size_t n) {
  /* Conclude / Initiate / Cancel 允许空内容。0x85/0x86 是 Cancel 的隐式 Unsigned32。 */
  if (tag == IEC_MMS_PDU_INITIATE_REQ || tag == IEC_MMS_PDU_INITIATE_RESP || tag == IEC_MMS_PDU_CONCLUDE_REQ ||
      tag == IEC_MMS_PDU_CONCLUDE_RESP || tag == IEC_MMS_PDU_CONCLUDE_REQ_U || tag == IEC_MMS_PDU_CONCLUDE_RESP_U ||
      tag == IEC_MMS_PDU_CANCEL_REQ || tag == IEC_MMS_PDU_CANCEL_RESP || tag == IEC_MMS_PDU_CANCEL_REQ_U ||
      tag == IEC_MMS_PDU_CANCEL_RESP_U)
    return 1;
  if (!v || n == 0) return 0;
  if (tag == IEC_MMS_PDU_UNCONFIRMED && v[0] == 0xA0) return 1; /* 未确认没有 invokeID；0x02 会把 AE-qualifier 认成报告 */
  if (tag == IEC_MMS_PDU_REJECT && (v[0] == 0x80 || v[0] == 0x02)) return 1;
  /* 确认类 PDU 第一个字段必须是 invokeID INTEGER(0x02)。A2 是 ConfirmedError，不能漏掉。 */
  if ((tag == IEC_MMS_PDU_CONFIRMED_REQ || tag == IEC_MMS_PDU_CONFIRMED_RESP || tag == IEC_MMS_PDU_CONFIRMED_ERR) &&
      v[0] == 0x02)
    return 1;
  return 0;
}

/* 在表示层和会话层里找到 MMS PDU。
   p 当前缓冲；n 长度或个数；mms MMS PDU；mms_len。 */
static int walk_mms(const uint8_t *p, size_t n, const uint8_t **mms, size_t *mms_len) {
  IecRd rd;
  int inner;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (rd.off < rd.n) {
    size_t start = rd.off;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) return -1;
    if (looks_like_mms(tag, v, l)) {
      if (rd.off != rd.n) return -2; /* MMS PDU 后面不能剩半截 */
      *mms = p + start;
      *mms_len = rd.off - start;
      return 0;
    }
    if (tag & 0x20) {
      inner = walk_mms(v, l, mms, mms_len);
      if (inner == 0) {
        if (rd.off != rd.n) return -2; /* 装 MMS 的结构后面不能再夹别的 TLV */
        return 0;
      }
      if (inner == -2) return -2; /* 内层 MMS 后面的剩余也算整帧失败 */
    }
  }
  return -1;
}

/* 从会话用户数据里抽出 MMS。
   user 传给回调的指针；n 长度或个数；mms MMS PDU；mms_len。 */
int iec_osi_extract_mms(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len) {
  if (!user || !n) return -1;
  return walk_mms(user, n, mms, mms_len) == 0 ? 0 : -1;
}

/* 关联后的数据传送必须是 fully-encoded-data，PDV 上下文 3，里面一条 MMS。
   user 会话用户数据；n 长度；mms MMS PDU；mms_len。 */
int iec_osi_extract_mms_data(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len) {
  IecRd rd, pdv, one;
  uint8_t tag;
  const uint8_t *v, *pv, *mv;
  size_t l, pl, ml;
  uint32_t ctx = 0;
  int saw_ctx = 0, saw_data = 0;
  if (!user || !n || !mms || !mms_len) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x61) return -1; /* fully-encoded-data */
  if (rd.off != rd.n) return -1;
  pdv.p = v;
  pdv.n = l;
  pdv.off = 0;
  if (iec_rd_tlv(&pdv, &tag, &pv, &pl) != 0 || tag != 0x30) return -1; /* PDV-list 里一条 SEQUENCE */
  if (pdv.off != pdv.n) return -1; /* 数据传送只能有一条 PDV */
  one.p = pv;
  one.n = pl;
  one.off = 0;
  while (iec_rd_tlv(&one, &tag, &mv, &ml) == 0) {
    if (tag == 0x02) {
      if (saw_ctx || iec_rd_uint(mv, ml, &ctx) != 0 || ctx != 3) return -1; /* MMS 表示上下文必须是 3 */
      saw_ctx = 1;
    } else if (tag == 0xA0) {
      if (saw_data) return -1;
      if (walk_mms(mv, ml, mms, mms_len) != 0) return -1;
      saw_data = 1;
    } else
      return -1; /* PDV 只能带上下文号和 single-ASN1-type */
  }
  if (one.off != one.n || !saw_ctx || !saw_data) return -1;
  return 0;
}

/* 在 CP/CPA 里找唯一一份 fully-encoded-data。
   p 当前缓冲；n 长度；fed/fed_n 写出；saw 见过则置 1。 */
static int cp_take_fed(const uint8_t *p, size_t n, const uint8_t **fed, size_t *fed_n, int *saw) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x61) {
      if (*saw) return -1; /* fully-encoded-data 只能出现一次 */
      *fed = v;
      *fed_n = l;
      *saw = 1;
    } else if (tag & 0x20) {
      if (cp_take_fed(v, l, fed, fed_n, saw) != 0) return -1;
    }
  }
  return rd.off == rd.n ? 0 : -1;
}

/* 关联 CP/CPA 必须是一条 PDV，里面一条 ACSE。上下文号可以是 1 或 3。
   user 会话用户数据；n 长度；mms MMS PDU；mms_len。 */
int iec_osi_extract_mms_assoc(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len) {
  IecRd rd, pdv, one;
  uint8_t tag;
  const uint8_t *v, *fed, *pv, *mv;
  size_t l, fed_n, pl, ml;
  uint32_t ctx = 0;
  int saw_fed = 0, saw_ctx = 0, saw_data = 0;
  if (!user || !n || !mms || !mms_len) return -1;
  rd.p = user;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x31) {
    return -1; /* 关联用户数据必须是 CP/CPA */
  }
  if (rd.off != rd.n) return -1;
  if (cp_take_fed(v, l, &fed, &fed_n, &saw_fed) != 0 || !saw_fed) return -1;
  pdv.p = fed;
  pdv.n = fed_n;
  pdv.off = 0;
  if (iec_rd_tlv(&pdv, &tag, &pv, &pl) != 0 || tag != 0x30) return -1; /* PDV-list 里一条 SEQUENCE */
  if (pdv.off != pdv.n) return -1; /* 关联只能有一条 PDV */
  one.p = pv;
  one.n = pl;
  one.off = 0;
  while (iec_rd_tlv(&one, &tag, &mv, &ml) == 0) {
    if (tag == 0x02) {
      if (saw_ctx || iec_rd_uint(mv, ml, &ctx) != 0 || (ctx != 1 && ctx != 3))
        return -1; /* 关联表示上下文只能是 1 或 3 */
      saw_ctx = 1;
    } else if (tag == 0xA0) {
      if (saw_data) return -1;
      if (ml >= 2 && (mv[0] == 0x60 || mv[0] == 0x61)) {
        IecRd acse;
        uint8_t atag;
        const uint8_t *abody;
        size_t alen;
        acse.p = mv;
        acse.n = ml;
        acse.off = 0;
        if (iec_rd_tlv(&acse, &atag, &abody, &alen) != 0 || acse.off != acse.n ||
            acse_take_mms(abody, alen, mms, mms_len) != 0)
          return -1; /* 关联 PDV 里是 AARQ/AARE，Initiate 在 user-information */
      } else if (walk_mms(mv, ml, mms, mms_len) != 0)
        return -1;
      saw_data = 1;
    } else {
      return -1; /* PDV 只能带上下文号和 single-ASN1-type */
    }
  }
  if (one.off != one.n || !saw_ctx || !saw_data) return -1;
  return 0;
}
