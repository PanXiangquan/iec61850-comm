/* osi.c：地址、连接请求与 ACSE 辅助。 */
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

/* 空指针该项不改。 */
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

/* SCL P@type：OSI-TSEL 等。 */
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

/* 编码 COTP 连接请求 CR。 */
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

/* 编码 COTP 连接确认 CC。 */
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
  if (iec_acse_write_aarq(b)) {
    /* 62351-4 证书认证优先于口令。 */
  } else if (a && a->password[0]) {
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
  iec_acse_write_aare(b); /* 62351-4：有证书时回 responding-authentication-value */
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

/* 把无符号值限制在上限内。 */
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

/* 编码 MMS Initiate 请求或响应。 */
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

/* 按指定 OSI 地址编码关联请求。 */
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

/* 编码缺省 OSI 地址的关联请求。 */
int iec_osi_associate_request(IecBuf *out) { return iec_osi_associate_request_addr(out, NULL); }

/* 按指定 OSI 地址编码关联响应。 */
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

/* 编码缺省 OSI 地址的关联响应。 */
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

