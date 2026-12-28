/* mms_req.c：名字包含、文件应答与控制注释。 */
/* 名字列表里是否包含某个字符串。
   pdu；n 长度或个数；needle。 */
int iec_mms_names_contain(const uint8_t *pdu, size_t n, const char *needle) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = pdu;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == IEC_ASN_VISIBLE && l == strlen(needle) && memcmp(v, needle, l) == 0) return 1;
    if ((tag & 0x20) && iec_mms_names_contain(v, l, needle)) return 1;
  }
  if (rd.off != rd.n) return 0; /* 半截列表不当成找到 */
  return 0;
}

/* 编码服务号大于 30 的确认正响应。 */
int iec_mms_confirmed_high_ok(IecBuf *resp, uint32_t invoke, uint32_t num) {
  size_t pdu, svc;
  pdu = iec_buf_open(resp, IEC_MMS_PDU_CONFIRMED_RESP);
  iec_buf_uint(resp, IEC_ASN_INTEGER, invoke);
  svc = iec_mms_open_high(resp, num);
  iec_mms_close_high(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

/* 编码 FileOpen 正响应。 */
void iec_mms_file_open_resp(IecBuf *resp, uint32_t invoke, int32_t frsm, size_t file_len) {
  size_t pdu, sv, attr;
  pdu = iec_buf_open(resp, IEC_MMS_PDU_CONFIRMED_RESP);
  iec_buf_uint(resp, IEC_ASN_INTEGER, invoke);
  sv = iec_mms_open_high(resp, IEC_MMS_FILE_OPEN);
  iec_buf_int(resp, 0x80, frsm);
  attr = iec_buf_open(resp, IEC_MMS_DATA_ARRAY);
  iec_buf_uint(resp, 0x80, (uint32_t)file_len);
  iec_buf_close(resp, attr);
  iec_mms_close_high(resp, sv);
  iec_buf_close(resp, pdu);
}

/* 在 BER 里找域名专用对象名（A1 + 两个可见字符串）。
   p 当前缓冲；n 长度；domain/item 写出；dcap/icap 容量。 */
static int find_ctl_name(const uint8_t *p, size_t n, char *domain, size_t dcap, char *item, size_t icap) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &val, &l) == 0) {
    if (tag == 0xA1) {
      IecRd in;
      uint8_t t1, t2;
      const uint8_t *v1, *v2;
      size_t l1, l2;
      in.p = val;
      in.n = l;
      in.off = 0;
      if (iec_rd_tlv(&in, &t1, &v1, &l1) == 0 && (t1 == IEC_ASN_VISIBLE || t1 == IEC_MMS_DATA_VIS) &&
          iec_rd_tlv(&in, &t2, &v2, &l2) == 0 && (t2 == IEC_ASN_VISIBLE || t2 == IEC_MMS_DATA_VIS)) {
        if (l1 == 0 || l2 == 0) return -1; /* 域名和对象名不能空 */
        if (!iec_vis_charset_ok(v1, l1) || !iec_vis_charset_ok(v2, l2)) return -1; /* 只能 ISO 646 可打印 */
        if (in.off != in.n) return -1; /* 对象名后面不能剩半截 */
        if (iec_copy_vis_fit(v1, l1, domain, dcap) != 0 || iec_copy_vis_fit(v2, l2, item, icap) != 0) return -1;
        return 0;
      }
    }
    if ((tag & 0x20) && find_ctl_name(val, l, domain, dcap, item, icap) == 0) return 0;
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

/* LastApplError 结构：首字段可见字符串，次字段 INTEGER（区别于报告 OptFlds 位串）。
   p 当前缓冲；n 长度；body/bn 写出结构内容。 */
static int find_ctl_body(const uint8_t *p, size_t n, const uint8_t **body, size_t *bn) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &val, &l) == 0) {
    if (tag == 0xA2 && l >= 4) {
      IecRd in;
      uint8_t t1, t2;
      const uint8_t *v1, *v2;
      size_t l1, l2;
      in.p = val;
      in.n = l;
      in.off = 0;
      if (iec_rd_tlv(&in, &t1, &v1, &l1) == 0 && t1 == IEC_MMS_DATA_VIS &&
          iec_rd_tlv(&in, &t2, &v2, &l2) == 0 && (t2 == 0x85 || t2 == IEC_ASN_INTEGER)) {
        *body = val;
        *bn = l;
        if (rd.off != rd.n) return -1; /* LastApplError 结构后面不能再夹别的项 */
        return 0;
      }
    }
    if ((tag & 0x20) && find_ctl_body(val, l, body, bn) == 0) {
      if (rd.off != rd.n) return -1; /* LastApplError 结构后面不能再夹别的项 */
      return 0;
    }
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

/* 解开 LastApplError / CommandTermination。pdu 可为完整未确认 PDU（0xA3）或内层结构。
   pdu 报文字节；len 长度；out 写出。 */
int iec_parse_control_note(const uint8_t *pdu, size_t len, IecCtlNote *out) {
  const uint8_t *body = NULL;
  size_t bn = 0;
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  int32_t si = 0;
  uint32_t u = 0;
  if (!pdu || !len || !out) return IEC_ERR_ARG;
  memset(out, 0, sizeof(*out));
  (void)find_ctl_name(pdu, len, out->domain, sizeof(out->domain), out->item, sizeof(out->item));
  if (find_ctl_body(pdu, len, &body, &bn) != 0) return IEC_ERR_PARSE;
  rd.p = body;
  rd.n = bn;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != IEC_MMS_DATA_VIS) return IEC_ERR_PARSE;
  if (l == 0 || !iec_vis_charset_ok(val, l)) return IEC_ERR_PARSE; /* 对象引用不能空，且只能 ISO 646 */
  if (iec_copy_vis_fit(val, l, out->obj_ref, sizeof(out->obj_ref)) != 0) return IEC_ERR_PARSE;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != IEC_ASN_INTEGER)) return IEC_ERR_PARSE;
  if (iec_rd_int(val, l, &si) != 0 || si < 0 || si > 3) return IEC_ERR_PARSE; /* Error 只能 0～3 */
  out->error = (int)si;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0xA2) return IEC_ERR_PARSE;
  {
    IecRd origin;
    origin.p = val;
    origin.n = l;
    origin.off = 0;
    if (iec_rd_tlv(&origin, &tag, &val, &l) != 0 || (tag != 0x85 && tag != IEC_ASN_INTEGER)) return IEC_ERR_PARSE;
    if (iec_rd_int(val, l, &si) != 0 || si < 0 || si > IEC_ORCAT_PROCESS) return IEC_ERR_PARSE; /* orCat 只能 0～8 */
    out->or_cat = (int)si;
    if (iec_rd_tlv(&origin, &tag, &val, &l) != 0 || tag != IEC_MMS_DATA_OCTET) return IEC_ERR_PARSE;
    if (l > sizeof(out->or_ident)) return IEC_ERR_PARSE; /* orIdent 装不下失败，不截断 */
    if (l) memcpy(out->or_ident, val, l);
    out->or_len = (int)l;
    if (origin.off != origin.n) return IEC_ERR_PARSE;
  }
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x86 && tag != 0x85 && tag != IEC_ASN_INTEGER))
    return IEC_ERR_PARSE;
  if (iec_rd_uint(val, l, &u) != 0 || u > 255u) return IEC_ERR_PARSE; /* ctlNum 是 INT8U */
  out->ctl_num = (uint8_t)u;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != IEC_ASN_INTEGER)) return IEC_ERR_PARSE;
  if (iec_rd_int(val, l, &si) != 0 || si < 0 || si > IEC_CAUSE_LOCKED_BY_OTHER_CLIENT)
    return IEC_ERR_PARSE; /* AddCause 只能 0～27 */
  out->add_cause = (int)si;
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  if (strstr(out->item, "LastApplError") != NULL || out->error != 0) out->last_appl = 1;
  else out->last_appl = 0;
  return IEC_OK;
}

/* 编码 FileRead 正响应。 */
void iec_mms_file_read_resp(IecBuf *resp, uint32_t invoke, const uint8_t *data, size_t take, int more) {
  size_t pdu, sv;
  pdu = iec_buf_open(resp, IEC_MMS_PDU_CONFIRMED_RESP);
  iec_buf_uint(resp, IEC_ASN_INTEGER, invoke);
  sv = iec_mms_open_high(resp, IEC_MMS_FILE_READ);
  iec_buf_tlv(resp, 0x80, data, take);
  iec_buf_bool(resp, 0x81, more);
  iec_mms_close_high(resp, sv);
  iec_buf_close(resp, pdu);
}
