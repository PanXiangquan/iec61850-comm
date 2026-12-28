/* MMS 客户端请求编码，以及读/写响应解码。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 8-1 信息报告：未确认 PDU，变量表名 RPT，后面跟一条报告结构。
   b BER 缓冲；report；n 长度或个数。 */
int iec_mms_report(IecBuf *b, const uint8_t *report, size_t n) {
  size_t pdu, info, name, list;
  if (!b || !report || n == 0) return -1;
  pdu = iec_buf_open(b, 0xA3);
  info = iec_buf_open(b, 0xA0);
  name = iec_buf_open(b, 0xA1);
  iec_buf_vis(b, 0x80, "RPT");
  iec_buf_close(b, name);
  list = iec_buf_open(b, 0xA0);
  iec_buf_bytes(b, report, n);
  iec_buf_close(b, list);
  iec_buf_close(b, info);
  iec_buf_close(b, pdu);
  return 0;
}

/* 域特定对象名。
   b BER 缓冲；domain MMS 域名；item MMS 对象名。 */
void iec_mms_put_object_name(IecBuf *b, const char *domain, const char *item) {
  size_t dom = iec_buf_open(b, 0xA1);
  iec_buf_vis(b, IEC_ASN_VISIBLE, domain);
  iec_buf_vis(b, IEC_ASN_VISIBLE, item);
  iec_buf_close(b, dom);
}

/* 编码 domain-specific 变量访问。
   b BER 缓冲；domain MMS 域名；item MMS 对象名。 */
static int read_var_spec(IecBuf *b, const char *domain, const char *item) {
  size_t list = iec_buf_open(b, 0xA0);
  size_t seq = iec_buf_open(b, 0x30);
  size_t name = iec_buf_open(b, 0xA0);
  iec_mms_put_object_name(b, domain, item);
  iec_buf_close(b, name);
  iec_buf_close(b, seq);
  iec_buf_close(b, list);
  return 0;
}

/* 在变量说明里写 AlternateAccess：index<0 表示不选下标，comp 空表示不选成员。
   b；index 数组下标；comp 结构成员名。 */
static int put_alt_access(IecBuf *b, int index, const char *comp) {
  size_t alt, named;
  if (!b) return -1;
  if (index < 0 && (!comp || !comp[0])) return 0;
  alt = iec_buf_open(b, 0xA5);
  if (comp && comp[0]) {
    named = iec_buf_open(b, 0xA5);
    iec_buf_vis(b, 0x80, comp);
    if (index >= 0) iec_buf_uint(b, 0x82, (uint32_t)index);
    iec_buf_close(b, named);
  } else
    iec_buf_uint(b, 0x82, (uint32_t)index);
  iec_buf_close(b, alt);
  return 0;
}

/* 编码带 AlternateAccess 的读请求。
   b；invoke；domain；item；index 数组下标，负数表示不带；comp 结构成员，可空。 */
int iec_mms_read_request_alt(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int index,
                             const char *comp) {
  size_t pdu, rd, list, seq, name;
  if (!b || !domain || !item) return -1;
  pdu = iec_buf_open(b, 0xA0);
  iec_buf_uint(b, 0x02, invoke);
  rd = iec_buf_open(b, 0xA4);
  list = iec_buf_open(b, 0xA0);
  seq = iec_buf_open(b, 0x30);
  name = iec_buf_open(b, 0xA0);
  iec_mms_put_object_name(b, domain, item);
  iec_buf_close(b, name);
  put_alt_access(b, index, comp);
  iec_buf_close(b, seq);
  iec_buf_close(b, list);
  iec_buf_close(b, rd);
  iec_buf_close(b, pdu);
  return 0;
}

/* 编码带 AlternateAccess 的写请求。val 是已经编好的 MMS Data。 */
int iec_mms_write_request_alt(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int index, const char *comp,
                              const uint8_t *val, size_t n) {
  size_t pdu, wr, list, seq, name, data;
  if (!b || !domain || !item) return -1;
  pdu = iec_buf_open(b, 0xA0);
  iec_buf_uint(b, 0x02, invoke);
  wr = iec_buf_open(b, 0xA5);
  list = iec_buf_open(b, 0xA0);
  seq = iec_buf_open(b, 0x30);
  name = iec_buf_open(b, 0xA0);
  iec_mms_put_object_name(b, domain, item);
  iec_buf_close(b, name);
  put_alt_access(b, index, comp);
  iec_buf_close(b, seq);
  iec_buf_close(b, list);
  data = iec_buf_open(b, 0xA0);
  if (val && n) iec_buf_bytes(b, val, n);
  iec_buf_close(b, data);
  iec_buf_close(b, wr);
  iec_buf_close(b, pdu);
  return 0;
}

/* 编码读请求，一份里可含多个条目。
   b BER 缓冲；invoke invokeID；domain MMS 域名；items MMS 名数组；nitem 变量个数。 */
int iec_mms_read_request_n(IecBuf *b, uint32_t invoke, const char *domain, const char *const *items, int nitem) {
  size_t pdu, rd, list;
  int i;
  if (!b || !domain || !items || nitem < 1) return -1;
  pdu = iec_buf_open(b, 0xA0);
  iec_buf_uint(b, 0x02, invoke);
  rd = iec_buf_open(b, 0xA4);
  list = iec_buf_open(b, 0xA0);
  for (i = 0; i < nitem; i++) {
    size_t seq, name;
    if (!items[i]) continue;
    seq = iec_buf_open(b, 0x30);
    name = iec_buf_open(b, 0xA0);
    iec_mms_put_object_name(b, domain, items[i]);
    iec_buf_close(b, name);
    iec_buf_close(b, seq);
  }
  iec_buf_close(b, list);
  iec_buf_close(b, rd);
  iec_buf_close(b, pdu);
  return 0;
}

/* 编码读请求。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名。 */
int iec_mms_read_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item) {
  const char *items[1];
  items[0] = item;
  return iec_mms_read_request_n(b, invoke, domain, items, 1);
}

/* 写多个变量。values 是各成员 MMS Data 依次拼接。
   b BER 缓冲；invoke invokeID；domain MMS 域名；items MMS 名数组；nitem 变量个数；values MMS Data 拼接；len 字节长度。 */
int iec_mms_write_data_n(IecBuf *b, uint32_t invoke, const char *domain, const char *const *items, int nitem,
                         const uint8_t *values, size_t len) {
  size_t pdu, wr, list, data;
  int i;
  if (!b || !domain || !items || nitem < 1) return -1;
  pdu = iec_buf_open(b, 0xA0);
  iec_buf_uint(b, 0x02, invoke);
  wr = iec_buf_open(b, 0xA5);
  list = iec_buf_open(b, 0xA0);
  for (i = 0; i < nitem; i++) {
    size_t seq, name;
    if (!items[i]) continue;
    seq = iec_buf_open(b, 0x30);
    name = iec_buf_open(b, 0xA0);
    iec_mms_put_object_name(b, domain, items[i]);
    iec_buf_close(b, name);
    iec_buf_close(b, seq);
  }
  iec_buf_close(b, list);
  data = iec_buf_open(b, 0xA0);
  if (values && len) iec_buf_bytes(b, values, len);
  iec_buf_close(b, data);
  iec_buf_close(b, wr);
  iec_buf_close(b, pdu);
  return 0;
}

/* 写请求的公共部分。后面的值由调用方编好。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；val TLV 值；n 长度或个数。 */
static int write_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t *val, size_t n) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t wr, data;
  iec_buf_uint(b, 0x02, invoke);
  wr = iec_buf_open(b, 0xA5);
  read_var_spec(b, domain, item);
  data = iec_buf_open(b, 0xA0);
  if (val && n) iec_buf_bytes(b, val, n);
  iec_buf_close(b, data);
  iec_buf_close(b, wr);
  iec_buf_close(b, pdu);
  return 0;
}

/* 把已经编好的值放进写请求，并释放临时缓冲。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；v 写入值。 */
static int write_value(IecBuf *b, uint32_t invoke, const char *domain, const char *item, IecBuf *v) {
  int rc = write_request(b, invoke, domain, item, v->data, v->len);
  iec_buf_free(v);
  return rc;
}

/* 编码布尔写请求。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_mms_write_bool_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int value) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_bool(&v, 0x83, value);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码浮点写请求。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_mms_write_float_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, float value) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_float(&v, 0x87, value);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码 FLOAT64 写请求。指数宽度 11，后跟 8 字节 IEEE754。 */
int iec_mms_write_float64_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, double value) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_float64(&v, 0x87, value);
  return write_value(b, invoke, domain, item, &v);
}

/* 写 PHYCOMADDR（GoCB/SvCB 的 DstAddress）。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；mac 目的 MAC；prio VLAN 优先级；vlan VLAN；appid APPID。 */
int iec_mms_write_phyaddr_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                  const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_phyaddr(&v, mac, prio, vlan, appid);
  return write_value(b, invoke, domain, item, &v);
}

int iec_mms_write_octets_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                 const uint8_t *data, size_t n) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_tlv(&v, 0x89, data, n);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码 UTC 写请求。utc 是 8 字节时间戳。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；utc 8 字节 UTC。 */
int iec_mms_write_utc_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t utc[8]) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_utc(&v, 0x91, utc);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码无符号写请求。BufTm、IntgPd、定值组号用这个。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_mms_write_uint_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, uint32_t value) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_uint(&v, 0x86, value);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码 INT64U 写请求。按最短 BER 无符号整数写出，可超过 4 字节。 */
int iec_mms_write_uint64_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, uint64_t value) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_uint64(&v, 0x86, value);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码 INT128U 写请求。be 为 16 字节无符号大端。 */
int iec_mms_write_uint128_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t be[16]) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  if (!be) return IEC_ERR_ARG;
  iec_buf_uint128(&v, 0x86, be);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码有符号写请求。ResvTms 用这个。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_mms_write_int_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int32_t value) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_int(&v, 0x85, value);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码 INT64 写请求。按最短 BER 整数写出，可超过 4 字节。 */
int iec_mms_write_int64_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int64_t value) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_int64(&v, 0x85, value);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码 INT128 写请求。be 为 16 字节大端补码，按最短 BER 整数写出。 */
int iec_mms_write_int128_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t be[16]) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  if (!be) return IEC_ERR_ARG;
  iec_buf_int128(&v, 0x85, be);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码控制结构。顺序与 7-3 一致：ctlVal、origin、ctlNum、T、Test、Check。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；ctl_val 控制值；ctl_num 控制序号；test 非 0 测试；check 同期/联锁位；oper_tm 激活时刻 UTC。 */
static int write_control_body(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                              int ctl_val, uint32_t ctl_num, int test, int check, const uint8_t *oper_tm) {
  IecBuf v;
  size_t at, origin;
  uint8_t utc[8];
  uint8_t ident = 1;
  memset(&v, 0, sizeof(v));
  at = iec_buf_open(&v, 0xA2);
  iec_buf_bool(&v, 0x83, ctl_val);
  origin = iec_buf_open(&v, 0xA2);
  iec_buf_int(&v, 0x85, 2);
  iec_buf_tlv(&v, 0x89, &ident, 1);
  iec_buf_close(&v, origin);
  iec_buf_uint(&v, 0x86, ctl_num);
  iec_time_now(utc);
  iec_buf_utc(&v, 0x91, utc);
  iec_buf_bool(&v, 0x83, test);
  iec_buf_bitstr(&v, 0x84, (uint32_t)check, 2);
  if (oper_tm) iec_buf_utc(&v, 0x91, oper_tm);
  iec_buf_close(&v, at);
  return write_value(b, invoke, domain, item, &v);
}

/* 按 IecCtlCmd 写 ctlVal（布尔/双点/整数/浮点）和 origin。 */
int iec_mms_write_control_cmd(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const IecCtlCmd *cmd) {
  IecBuf v;
  size_t at, origin;
  uint8_t utc[8];
  uint8_t ident[64];
  int ident_n;
  int or_cat;
  memset(&v, 0, sizeof(v));
  if (!cmd) return -1;
  or_cat = cmd->or_cat ? cmd->or_cat : 2;
  ident_n = cmd->or_len;
  if (ident_n < 0 || ident_n > 64) return -1; /* orIdent 最长 64，不截断 */
  if (ident_n > 0) memcpy(ident, cmd->or_ident, (size_t)ident_n);
  else {
    ident[0] = 1;
    ident_n = 1;
  }
  at = iec_buf_open(&v, 0xA2);
  if (cmd->float_valid) iec_buf_float(&v, 0x87, cmd->float_value);
  else if (cmd->int_valid) iec_buf_int(&v, 0x85, cmd->int_value);
  else if (cmd->dbpos_valid) iec_buf_bitstr(&v, 0x84, (uint32_t)cmd->dbpos, 2);
  else iec_buf_bool(&v, 0x83, cmd->bool_value);
  origin = iec_buf_open(&v, 0xA2);
  iec_buf_int(&v, 0x85, or_cat);
  iec_buf_tlv(&v, 0x89, ident, (size_t)ident_n);
  iec_buf_close(&v, origin);
  iec_buf_uint(&v, 0x86, cmd->ctl_num);
  if (cmd->t[0] | cmd->t[1] | cmd->t[2] | cmd->t[3]) memcpy(utc, cmd->t, 8);
  else iec_time_now(utc);
  iec_buf_utc(&v, 0x91, utc);
  iec_buf_bool(&v, 0x83, cmd->test);
  iec_buf_bitstr(&v, 0x84, cmd->check_valid ? cmd->check_bits : 0, 2);
  if (cmd->oper_tm_valid) iec_buf_utc(&v, 0x91, cmd->oper_tm);
  iec_buf_close(&v, at);
  return write_value(b, invoke, domain, item, &v);
}

/* 写 Oper。ctl_val 控制值，ctl_num 序号，test 测试，check 同期/联锁。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；ctl_val 控制值；ctl_num 控制序号；test 非 0 测试；check 同期/联锁位。 */
int iec_mms_write_control_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                  int ctl_val, uint32_t ctl_num, int test, int check) {
  return write_control_body(b, invoke, domain, item, ctl_val, ctl_num, test, check, NULL);
}

/* TimeActivatedOperate。oper_tm 是 8 字节 UTC。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；ctl_val 控制值；ctl_num 控制序号；test 非 0 测试；check 同期/联锁位；oper_tm 激活时刻 UTC。 */
int iec_mms_write_control_tm_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                     int ctl_val, uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]) {
  return write_control_body(b, invoke, domain, item, ctl_val, ctl_num, test, check, oper_tm);
}

/* 控制失败的信息报告。结构顺序是对象、错误、来源、序号、附加原因。
   b BER 缓冲；domain MMS 域名；item MMS 对象名；obj；error；or_cat；ident；ident_n；ctl_num 控制序号；add_cause 附加原因，可空。 */
int iec_mms_last_appl(IecBuf *b, const char *domain, const char *item, const char *obj, int error, int or_cat,
                      const uint8_t *ident, int ident_n, uint8_t ctl_num, int add_cause) {
  size_t pdu, info, vars, seq, name, dom, list, st, origin;
  if (!b || !domain || !item || !obj) return -1;
  pdu = iec_buf_open(b, 0xA3);
  info = iec_buf_open(b, 0xA0);
  vars = iec_buf_open(b, 0xA0);
  seq = iec_buf_open(b, 0x30);
  name = iec_buf_open(b, 0xA0);
  dom = iec_buf_open(b, 0xA1);
  iec_buf_vis(b, IEC_ASN_VISIBLE, domain);
  iec_buf_vis(b, IEC_ASN_VISIBLE, item);
  iec_buf_close(b, dom);
  iec_buf_close(b, name);
  iec_buf_close(b, seq);
  iec_buf_close(b, vars);
  list = iec_buf_open(b, 0xA0);
  st = iec_buf_open(b, 0xA2);
  iec_buf_vis(b, 0x8A, obj);
  iec_buf_int(b, 0x85, error);
  origin = iec_buf_open(b, 0xA2);
  iec_buf_int(b, 0x85, or_cat);
  iec_buf_tlv(b, 0x89, ident, ident_n > 0 ? (size_t)ident_n : 0);
  iec_buf_close(b, origin);
  iec_buf_uint(b, 0x86, ctl_num);
  iec_buf_int(b, 0x85, add_cause);
  iec_buf_close(b, st);
  iec_buf_close(b, list);
  iec_buf_close(b, info);
  iec_buf_close(b, pdu);
  return 0;
}

/* 编码位串写请求。OptFlds 是 10 位，TrgOps 是 6 位。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；bits 位串；bit_len 位数。 */
int iec_mms_write_bitstr_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                 uint32_t bits, int bit_len) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_bitstr(&v, 0x84, bits, bit_len);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码任意长度位串写请求。bytes 的 bit0 在第一字节最高位。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；bytes 位内容；bit_len 位数。 */
int iec_mms_write_bitstr_bytes_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                       const uint8_t *bytes, int bit_len) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_bitstr_bytes(&v, 0x84, bytes, bit_len);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码可见字符串写请求。RptID 和 DatSet 用这个。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；text 可见字符串。 */
int iec_mms_write_vis_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const char *text) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_vis(&v, 0x8A, text);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码 Unicode255 写请求。按 MMSString（0x90）写出 UTF-8。 */
int iec_mms_write_utf8_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const char *text) {
  IecBuf v;
  memset(&v, 0, sizeof(v));
  iec_buf_vis(&v, IEC_MMS_DATA_UTF8, text);
  return write_value(b, invoke, domain, item, &v);
}

/* 编码获取名字列表。obj_class 见 IEC_MMS_CLASS_* / IEC_NAME_*。after 是 continueAfter，可空。
   b BER 缓冲；invoke invokeID；domain MMS 域名；obj_class GetNameList 对象类；after continueAfter。 */
int iec_mms_names_request(IecBuf *b, uint32_t invoke, const char *domain, int obj_class, const char *after) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t gl, cls;
  iec_buf_uint(b, 0x02, invoke);
  gl = iec_buf_open(b, 0xA1);
  cls = iec_buf_open(b, 0xA0);
  iec_buf_uint(b, 0x80, (uint32_t)obj_class);
  iec_buf_close(b, cls);
  if (domain && domain[0]) iec_buf_vis(b, 0x81, domain);
  else iec_buf_tlv(b, 0x80, NULL, 0);
  if (after && after[0]) iec_buf_vis(b, 0x82, after);
  iec_buf_close(b, gl);
  iec_buf_close(b, pdu);
  return 0;
}

/* MMS Cancel：Unsigned32 是要取消的 invoke。
   b BER 缓冲；invoke invokeID。 */
int iec_mms_cancel_request(IecBuf *b, uint32_t invoke) {
  iec_buf_uint(b, 0x85, invoke);
  return 0;
}

/* Cancel-Response：隐式 Unsigned32 是被取消的 invoke。 */
int iec_mms_cancel_response(IecBuf *b, uint32_t invoke) {
  iec_buf_uint(b, IEC_MMS_PDU_CANCEL_RESP_U, invoke);
  return 0;
}

/* Cancel-Error：invoke 已完成或不在未完成队列。 */
int iec_mms_cancel_error(IecBuf *b, uint32_t invoke) {
  size_t pdu, se;
  pdu = iec_buf_open(b, IEC_MMS_PDU_CANCEL_ERR);
  iec_buf_uint(b, 0x02, invoke);
  se = iec_buf_open(b, 0x30);
  iec_buf_uint(b, (uint8_t)(0x80 | IEC_MMS_ERR_SERVICE), 1);
  iec_buf_close(b, se);
  iec_buf_close(b, pdu);
  return 0;
}

/* 确认错误。err_class 见 IEC_MMS_ERR_*，code 是该类的整数。 */
int iec_mms_confirmed_error(IecBuf *b, uint32_t invoke, uint32_t err_class, uint32_t code) {
  size_t pdu, se;
  pdu = iec_buf_open(b, IEC_MMS_PDU_CONFIRMED_ERR);
  iec_buf_uint(b, 0x02, invoke);
  se = iec_buf_open(b, 0x30);
  iec_buf_uint(b, (uint8_t)(0x80 | (err_class & 0x1Fu)), code);
  iec_buf_close(b, se);
  iec_buf_close(b, pdu);
  return 0;
}

/* 取出 PDU 标签和 invoke。Cancel 的 invoke 就是要取消的号。
   req/n 一条 MMS；tag/invoke 可空。 */
int iec_mms_pdu_info(const uint8_t *req, size_t n, uint8_t *tag, uint32_t *invoke) {
  IecRd rd;
  uint8_t t;
  const uint8_t *v;
  size_t l;
  uint32_t inv = 0;
  if (!req || n < 2) return -1;
  rd.p = req;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &t, &v, &l) != 0) return -1;
  if (rd.off != rd.n) return -1;
  if (tag) *tag = t;
  if (t == IEC_MMS_PDU_CANCEL_REQ_U || t == IEC_MMS_PDU_CANCEL_RESP_U) {
    if (iec_rd_uint(v, l, &inv) != 0) return -1;
  } else if (t == IEC_MMS_PDU_CANCEL_REQ || t == IEC_MMS_PDU_CANCEL_RESP || t == IEC_MMS_PDU_CANCEL_ERR ||
           t == IEC_MMS_PDU_CONFIRMED_REQ || t == IEC_MMS_PDU_CONFIRMED_RESP || t == IEC_MMS_PDU_CONFIRMED_ERR) {
    IecRd inner;
    uint8_t t2;
    const uint8_t *v2;
    size_t l2;
    inner.p = v;
    inner.n = l;
    inner.off = 0;
    if (iec_rd_tlv(&inner, &t2, &v2, &l2) != 0 || (t2 != 0x02 && t2 != 0x80)) return -1;
    if (iec_rd_uint(v2, l2, &inv) != 0) return -1;
    if ((t == IEC_MMS_PDU_CANCEL_REQ || t == IEC_MMS_PDU_CANCEL_RESP) && inner.off != inner.n)
      return -1; /* Cancel 请求/应答后面不能剩半截 */
  }
  if (invoke) *invoke = inv;
  return 0;
}

/* Identify 请求。invoke 是序号。
   b BER 缓冲；invoke invokeID。 */
int iec_mms_identify_request(IecBuf *b, uint32_t invoke) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_buf_open(b, 0xA2);
  iec_buf_close(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* GetServerStatus 请求。
   b BER 缓冲；invoke invokeID。 */
int iec_mms_status_request(IecBuf *b, uint32_t invoke) {
  size_t pdu = iec_buf_open(b, 0xA0);
  iec_buf_uint(b, 0x02, invoke);
  iec_buf_bool(b, 0x80, 0);
  iec_buf_close(b, pdu);
  return 0;
}

/* GetVariableAccessAttributes。domain/item 是对象名。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名。 */
int iec_mms_type_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_buf_open(b, 0xA6);
  iec_mms_put_object_name(b, domain, item);
  iec_buf_close(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* GetDataSetValues：Read 的访问说明是变量表名。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名。 */
int iec_mms_dataset_read_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t rd, name;
  iec_buf_uint(b, 0x02, invoke);
  rd = iec_buf_open(b, 0xA4);
  name = iec_buf_open(b, 0xA1);
  iec_mms_put_object_name(b, domain, item);
  iec_buf_close(b, name);
  iec_buf_close(b, rd);
  iec_buf_close(b, pdu);
  return 0;
}

/* SetDataSetValues：Write 的访问说明是变量表名。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；values MMS Data 拼接；n 长度或个数。 */
int iec_mms_dataset_write_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                  const uint8_t *values, size_t n) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t wr, name, data;
  iec_buf_uint(b, 0x02, invoke);
  wr = iec_buf_open(b, 0xA5);
  name = iec_buf_open(b, 0xA1);
  iec_mms_put_object_name(b, domain, item);
  iec_buf_close(b, name);
  data = iec_buf_open(b, 0xA0);
  if (values && n) iec_buf_bytes(b, values, n);
  iec_buf_close(b, data);
  iec_buf_close(b, wr);
  iec_buf_close(b, pdu);
  return 0;
}

/* GetDataSetDirectory。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名。 */
int iec_mms_list_attr_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_buf_open(b, 0xAC);
  iec_mms_put_object_name(b, domain, item);
  iec_buf_close(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* CreateDataSet。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；members 数据集成员名；nmem 成员个数。 */
int iec_mms_define_list_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                const char *const *members, int nmem) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc, list;
  int i;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_buf_open(b, 0xAB);
  iec_mms_put_object_name(b, domain, item);
  list = iec_buf_open(b, 0x30);
  for (i = 0; i < nmem; i++) {
    size_t seq = iec_buf_open(b, 0x30);
    size_t name = iec_buf_open(b, 0xA0);
    iec_mms_put_object_name(b, domain, members[i]);
    iec_buf_close(b, name);
    iec_buf_close(b, seq);
  }
  iec_buf_close(b, list);
  iec_buf_close(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* DeleteDataSet。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名。 */
int iec_mms_delete_list_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc, list;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_buf_open(b, 0xAD);
  list = iec_buf_open(b, 0xA1);
  iec_mms_put_object_name(b, domain, item);
  iec_buf_close(b, list);
  iec_buf_close(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* ISO 9506-2 服务号大于 30 时用高位标签 0xBF。
   b BER 缓冲；num。 */
size_t iec_mms_open_high(IecBuf *b, uint32_t num) {
  size_t at = b->len;
  iec_buf_u8(b, 0xBF); /* constructed + 高位标签 */
  iec_buf_u8(b, (uint8_t)num); /* 服务编号，例如 fileOpen=72 */
  iec_buf_u8(b, 0x82); /* 两字节长度占位，close_high 回填 at+3/at+4 */
  iec_buf_u8(b, 0);
  iec_buf_u8(b, 0);
  return at;
}

/* 合上高位标签。at 是 iec_mms_open_high 的返回值。
   b BER 缓冲；at 长度占位位置。 */
void iec_mms_close_high(IecBuf *b, size_t at) {
  size_t content;
  if (!b || !b->data || at == (size_t)-1) return;
  content = b->len - (at + 5);
  b->data[at + 3] = (uint8_t)((content >> 8) & 0xff);
  b->data[at + 4] = (uint8_t)(content & 0xff);
}

/* 文件名，可见字符串标签 0x19。 */
void iec_mms_put_filename(IecBuf *b, const char *name) {
  iec_buf_vis(b, 0x19, name ? name : ""); }

/* fileOpen。name 是文件名。
   b BER 缓冲；invoke invokeID；name 名字。 */
int iec_mms_file_open_request(IecBuf *b, uint32_t invoke, const char *name) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc, fn;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 72);
  fn = iec_buf_open(b, 0xA0);
  iec_mms_put_filename(b, name);
  iec_buf_close(b, fn);
  iec_buf_uint(b, 0x81, 0);
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* fileRead。frsm 是打开句柄。
   b BER 缓冲；invoke invokeID；frsm 文件句柄。 */
int iec_mms_file_read_request(IecBuf *b, uint32_t invoke, int32_t frsm) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 73);
  iec_buf_int(b, 0x02, frsm);
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* fileClose。
   b BER 缓冲；invoke invokeID；frsm 文件句柄。 */
int iec_mms_file_close_request(IecBuf *b, uint32_t invoke, int32_t frsm) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 74);
  iec_buf_int(b, 0x02, frsm);
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* fileRename。from 本段起始成员，to 新名。
   b BER 缓冲；invoke invokeID；from 本段起始成员；to 新名。 */
int iec_mms_file_rename_request(IecBuf *b, uint32_t invoke, const char *from, const char *to) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc, a, c;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 75);
  a = iec_buf_open(b, 0xA0);
  iec_mms_put_filename(b, from);
  iec_buf_close(b, a);
  c = iec_buf_open(b, 0xA1);
  iec_mms_put_filename(b, to);
  iec_buf_close(b, c);
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* fileDelete。
   b BER 缓冲；invoke invokeID；name 名字。 */
int iec_mms_file_delete_request(IecBuf *b, uint32_t invoke, const char *name) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc, fn;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 76);
  fn = iec_buf_open(b, 0x30);
  iec_mms_put_filename(b, name);
  iec_buf_close(b, fn);
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* fileDirectory。name 非空时只查该文件；after 是 continueAfter，可空。
   b BER 缓冲；invoke invokeID；name 名字；after continueAfter。 */
int iec_mms_file_dir_request(IecBuf *b, uint32_t invoke, const char *name, const char *after) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc, fn;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 77);
  if (name && name[0]) {
    fn = iec_buf_open(b, 0xA0);
    iec_mms_put_filename(b, name);
    iec_buf_close(b, fn);
  }
  if (after && after[0]) {
    fn = iec_buf_open(b, 0xA1);
    iec_mms_put_filename(b, after);
    iec_buf_close(b, fn);
  }
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* ObtainFile。source 源文件，dest 目标文件。
   b BER 缓冲；invoke invokeID；source 源文件名；dest 目标文件名。 */
int iec_mms_file_obtain_request(IecBuf *b, uint32_t invoke, const char *source, const char *dest) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc, src, dst;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 46);
  src = iec_buf_open(b, 0xA0);
  iec_mms_put_filename(b, source);
  iec_buf_close(b, src);
  dst = iec_buf_open(b, 0xA1);
  iec_mms_put_filename(b, dest);
  iec_buf_close(b, dst);
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* 日志名。journal 是可见字符串。
   b BER 缓冲；journal 日志名。 */
static void put_journal_name(IecBuf *b, const char *journal) {
  size_t j = iec_buf_open(b, 0xA0);
  iec_buf_vis(b, 0x80, journal ? journal : "");
  iec_buf_close(b, j);
}

/* readJournal。
   b BER 缓冲；invoke invokeID；journal 日志名。 */
int iec_mms_journal_read_request(IecBuf *b, uint32_t invoke, const char *journal) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 65);
  put_journal_name(b, journal);
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* QueryLogAfter：readJournal 带 startingEntry。
   b BER 缓冲；invoke invokeID；journal 日志名；entry EntryID；n 长度或个数。 */
int iec_mms_journal_read_after_request(IecBuf *b, uint32_t invoke, const char *journal, const uint8_t *entry,
                                       size_t n) {
  size_t pdu, svc, spec;
  if (n && n != 4 && n != 8) return -1; /* EntryID 只能 4 或 8 字节 */
  pdu = iec_buf_open(b, 0xA0);
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 65);
  put_journal_name(b, journal);
  spec = iec_buf_open(b, 0xA1);
  iec_buf_tlv(b, 0x81, entry, n);
  iec_buf_close(b, spec);
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* QueryLogByTime：rangeStart/rangeStop 各带 6 字节 BinaryTime。
   b BER 缓冲；invoke invokeID；journal 日志名；start_ms 时间起点；stop_ms 时间终点；entry EntryID；n 长度或个数。 */
int iec_mms_journal_read_time_request(IecBuf *b, uint32_t invoke, const char *journal, uint32_t start_ms,
                                      uint32_t stop_ms, const uint8_t *entry, size_t n) {
  size_t pdu, svc, a, c;
  uint8_t t0[6], t1[6];
  if (n && n != 4 && n != 8) return -1; /* EntryID 只能 4 或 8 字节 */
  pdu = iec_buf_open(b, 0xA0);
  {
    uint32_t days, dayms;
    uint16_t day1984;
    memset(t0, 0, sizeof(t0));
    memset(t1, 0, sizeof(t1));
    days = start_ms / 86400u;
    dayms = (start_ms % 86400u) * 1000u;
    day1984 = days >= 5113u ? (uint16_t)(days - 5113u) : 0;
    t0[0] = (uint8_t)(dayms >> 24);
    t0[1] = (uint8_t)(dayms >> 16);
    t0[2] = (uint8_t)(dayms >> 8);
    t0[3] = (uint8_t)dayms;
    t0[4] = (uint8_t)(day1984 >> 8);
    t0[5] = (uint8_t)day1984;
    days = stop_ms / 86400u;
    dayms = (stop_ms % 86400u) * 1000u;
    day1984 = days >= 5113u ? (uint16_t)(days - 5113u) : 0;
    t1[0] = (uint8_t)(dayms >> 24);
    t1[1] = (uint8_t)(dayms >> 16);
    t1[2] = (uint8_t)(dayms >> 8);
    t1[3] = (uint8_t)dayms;
    t1[4] = (uint8_t)(day1984 >> 8);
    t1[5] = (uint8_t)day1984;
  }
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 65);
  put_journal_name(b, journal);
  a = iec_buf_open(b, 0xA0);
  iec_buf_tlv(b, 0x80, t0, 6);
  iec_buf_close(b, a);
  c = iec_buf_open(b, 0xA1);
  iec_buf_tlv(b, 0x80, t1, 6);
  iec_buf_close(b, c);
  if (entry && n) {
    size_t spec = iec_buf_open(b, 0xA1);
    iec_buf_tlv(b, 0x81, entry, n);
    iec_buf_close(b, spec);
  }
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* initializeJournal，清空日志。
   b BER 缓冲；invoke invokeID；journal 日志名。 */
int iec_mms_journal_init_request(IecBuf *b, uint32_t invoke, const char *journal) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 67);
  put_journal_name(b, journal);
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* reportJournalStatus，ISO 9506-2 服务号 68。
   b BER 缓冲；invoke invokeID；journal 日志名。 */
int iec_mms_journal_status_request(IecBuf *b, uint32_t invoke, const char *journal) {
  size_t pdu = iec_buf_open(b, 0xA0);
  size_t svc;
  iec_buf_uint(b, 0x02, invoke);
  svc = iec_mms_open_high(b, 68);
  put_journal_name(b, journal);
  iec_mms_close_high(b, svc);
  iec_buf_close(b, pdu);
  return 0;
}

/* MMS Conclude，空请求体。
   b BER 缓冲。 */
int iec_mms_conclude_request(IecBuf *b) {
  size_t pdu = iec_buf_open(b, 0xAB);
  iec_buf_close(b, pdu);
  return 0;
}

/* 成功 AccessResult 必须是 MMS Data 标签。ENUMERATED 0x0A 也收下。 */
static int mms_data_tag(uint8_t tag) {
  return tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_BITSTR || tag == IEC_MMS_DATA_INT ||
         tag == IEC_MMS_DATA_UINT || tag == IEC_MMS_DATA_FLOAT || tag == IEC_MMS_DATA_OCTET ||
         tag == IEC_MMS_DATA_VIS || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_UTC ||
         tag == IEC_MMS_DATA_BTIME || tag == IEC_MMS_DATA_ARRAY || tag == IEC_MMS_DATA_STRUCT ||
         tag == IEC_ASN_ENUMERATED;
}

/* 取出 Read-Response 里第一条 AccessResult 的 Data。失败是 0x80。只认这一条，不能钻进结构里找叶子。
   pdu；n 长度或个数；tag 写出 Data 标签；val 内容；len 长度。 */
static int first_read_data(const uint8_t *pdu, size_t n, uint8_t *tag, const uint8_t **val, size_t *len) {
  IecRd rd, inner, svc, list, one;
  uint8_t t;
  const uint8_t *v;
  size_t l;
  const uint8_t *body = NULL, *ars = NULL;
  size_t body_n = 0, ars_n = 0;
  int got_inv = 0, got_a4 = 0, a0 = 0, a1 = 0;
  if (!pdu || !tag || !val || !len) return -1;
  rd.p = pdu;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &t, &v, &l) != 0 || t != 0xA1) return -1; /* 必须是确认响应 */
  if (rd.off != rd.n) return -1;
  inner.p = v;
  inner.n = l;
  inner.off = 0;
  while (iec_rd_tlv(&inner, &t, &v, &l) == 0) {
    if (t == 0x02) {
      if (got_inv) return -1; /* invokeID 只能出现一次 */
      got_inv = 1;
    } else if (t == 0xA4) {
      if (got_a4) return -1; /* Read 服务只能出现一次 */
      body = v;
      body_n = l;
      got_a4 = 1;
    } else
      return -1; /* 确认读响应只能带 invoke 和 Read 服务 */
  }
  if (inner.off != inner.n || !got_inv || !got_a4) return -1;
  svc.p = body;
  svc.n = body_n;
  svc.off = 0;
  while (iec_rd_tlv(&svc, &t, &v, &l) == 0) {
    if (t == 0xA1) {
      if (a1) return -1;
      ars = v;
      ars_n = l;
      a1 = 1;
    } else if (t == 0xA0) {
      if (a0) return -1;
      if (!a1) {
        ars = v;
        ars_n = l;
      }
      a0 = 1;
    } else
      return -1; /* Read 应答只能带变量表或访问结果列表 */
  }
  if (svc.off != svc.n || !ars) return -1;
  list.p = ars;
  list.n = ars_n;
  list.off = 0;
  if (iec_rd_tlv(&list, &t, &v, &l) != 0) return -1;
  if (list.off != list.n) return -1; /* 单叶读只能有一条结果 */
  if (t == 0x80) return -1; /* DataAccessError */
  if (t == 0xA0) {
    one.p = v;
    one.n = l;
    one.off = 0;
    if (iec_rd_tlv(&one, &t, &v, &l) != 0 || one.off != one.n) return -1;
    if (t == 0x80) return -1;
  }
  if (!mms_data_tag(t)) return -1; /* 成功结果必须是 MMS Data */
  *tag = t;
  *val = v;
  *len = l;
  return 0;
}

/* 从读响应里取出布尔。
   pdu；n 长度或个数；value 写入值或读出地址。 */
int iec_mms_read_bool(const uint8_t *pdu, size_t n, int *value) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x83 || l != 1) return -1;
  *value = v[0] ? 1 : 0;
  return 0;
}

/* 从读响应里取出浮点。
   pdu；n 长度或个数；value 写入值或读出地址。 */
int iec_mms_read_float(const uint8_t *pdu, size_t n, float *value) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  uint32_t u;
  if (first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x87 || l != 5 || v[0] != 8) return -1; /* FLOAT32 内容 5 字节 */
  u = ((uint32_t)v[1] << 24) | ((uint32_t)v[2] << 16) | ((uint32_t)v[3] << 8) | v[4];
  memcpy(value, &u, 4);
  return 0;
}

/* 从读响应取出 FLOAT64；32 位浮点会提升成 double。 */
int iec_mms_read_double(const uint8_t *pdu, size_t n, double *value) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (!value || first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x87) return -1;
  if (l == 9 && v[0] == 11) {
    uint64_t u = ((uint64_t)v[1] << 56) | ((uint64_t)v[2] << 48) | ((uint64_t)v[3] << 40) | ((uint64_t)v[4] << 32) |
                 ((uint64_t)v[5] << 24) | ((uint64_t)v[6] << 16) | ((uint64_t)v[7] << 8) | v[8];
    memcpy(value, &u, 8);
    return 0;
  }
  if (l == 5 && v[0] == 8) {
    uint32_t u = ((uint32_t)v[1] << 24) | ((uint32_t)v[2] << 16) | ((uint32_t)v[3] << 8) | v[4];
    float f;
    memcpy(&f, &u, 4);
    *value = (double)f;
    return 0;
  }
  return -1;
}

/* 从读响应里取出无符号整数。
   pdu；n 长度或个数；value 写入值或读出地址。 */
int iec_mms_read_uint(const uint8_t *pdu, size_t n, uint32_t *value) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x86) return -1;
  return iec_rd_uint(v, l, value);
}

/* 从读响应取出 INT64U；较短 Unsigned 会提升。 */
int iec_mms_read_uint64(const uint8_t *pdu, size_t n, uint64_t *value) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (!value || first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x86) return -1;
  return iec_rd_uint64(v, l, value);
}

/* 从读响应取出 INT128U；较短 Unsigned 会零扩展到 16 字节。 */
int iec_mms_read_uint128(const uint8_t *pdu, size_t n, uint8_t be[16]) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (!be) return -1;
  if (first_read_data(pdu, n, &tag, &v, &l) != 0 || (tag != 0x86 && tag != 0x85)) return -1;
  return iec_rd_uint128(v, l, be);
}

/* 从读响应里取出有符号整数。
   pdu；n 长度或个数；value 写入值或读出地址。 */
int iec_mms_read_int(const uint8_t *pdu, size_t n, int32_t *value) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x85) return -1;
  return iec_rd_int(v, l, value);
}

/* 从读响应取出 INT64；较短 INTEGER 会提升。 */
int iec_mms_read_int64(const uint8_t *pdu, size_t n, int64_t *value) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (!value || first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x85) return -1;
  return iec_rd_int64(v, l, value);
}

/* 从读响应取出 INT128；较短 INTEGER 会符号扩展到 16 字节。 */
int iec_mms_read_int128(const uint8_t *pdu, size_t n, uint8_t be[16]) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (!be || first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x85) return -1;
  return iec_rd_int128(v, l, be);
}

/* 从读响应里取出位串。
   pdu；n 长度或个数；bits 位串。 */
int iec_mms_read_bitstr(const uint8_t *pdu, size_t n, uint32_t *bits) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x84) return -1;
  return iec_rd_bitstr(v, l, bits, NULL);
}

/* 从读响应取出任意长度位串。dst/cap 装数据字节；bit_len 写出位数，可空。 */
int iec_mms_read_bitstr_bytes(const uint8_t *pdu, size_t n, uint8_t *dst, size_t cap, int *bit_len) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x84) return -1;
  return iec_rd_bitstr_bytes(v, l, dst, cap, bit_len);
}

/* 从读响应里取出可见字符串。
   pdu；n 长度或个数；dst 调用方缓冲；cap 缓冲容量。 */
int iec_mms_read_vis(const uint8_t *pdu, size_t n, char *dst, size_t cap) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (!dst || cap == 0 || first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x8A) return -1;
  if (l >= cap) return -1;
  if (!iec_vis_charset_ok(v, l)) return -1; /* VisibleString 只能 ISO 646 可打印 */
  memcpy(dst, v, l);
  dst[l] = 0;
  return 0;
}

/* 从读响应取出 MMSString；没有 0x90 时 VisibleString 按 UTF-8 文本收下。 */
int iec_mms_read_utf8(const uint8_t *pdu, size_t n, char *dst, size_t cap) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (!dst || cap == 0) return -1;
  if (first_read_data(pdu, n, &tag, &v, &l) != 0) return -1;
  if (tag == IEC_MMS_DATA_UTF8) {
    if (!iec_utf8_ok(v, l)) return -1; /* MMSString 必须是合法 UTF-8 */
  } else if (tag == IEC_MMS_DATA_VIS) {
    if (!iec_vis_charset_ok(v, l)) return -1; /* 回退收下的 VisibleString 仍按 ISO 646 */
  } else
    return -1;
  if (l >= cap) return -1;
  memcpy(dst, v, l);
  dst[l] = 0;
  return 0;
}

/* 从读响应里取出八位组。
   pdu；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_mms_read_octets(const uint8_t *pdu, size_t n, uint8_t *dst, size_t cap, size_t *out_len) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (first_read_data(pdu, n, &tag, &v, &l) != 0 || tag != 0x89) return -1;
  if (dst && l > cap) return -1;
  if (dst && l) memcpy(dst, v, l);
  if (out_len) *out_len = l;
  return 0;
}

/* 从读响应里取出 8 字节 UTC。
   pdu；n 长度或个数；utc 8 字节 UTC。 */
int iec_mms_read_utc(const uint8_t *pdu, size_t n, uint8_t utc[8]) {
  const uint8_t *v;
  size_t l;
  uint8_t tag;
  if (!utc) return -1;
  if (first_read_data(pdu, n, &tag, &v, &l) != 0) return -1;
  if (tag == IEC_MMS_DATA_UTC && l == 8) { /* UtcTime 必须 8 字节 */
    memcpy(utc, v, 8);
    return 0;
  }
  if (tag == IEC_MMS_DATA_BTIME && (l == 4 || l == 6)) { /* BinaryTime 只能 4 或 6 字节 */
    iec_btime6_to_utc(v, l, utc);
    return 0;
  }
  return -1;
}

/* 写响应必须是 Write-Response 列表：每项成功 0x81（空或本库写的 0），失败 0x80。
   至少一项，且全部成功才返回 0。nres 写出结果条数，可空。
   pdu；n 长度或个数；nres 结果条数，可空。 */
int iec_mms_write_ok(const uint8_t *pdu, size_t n, int *nres) {
  IecRd rd, svc, list;
  uint8_t t, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  const uint8_t *body = NULL, *ars = NULL;
  size_t body_n = 0, ars_n = 0;
  int count = 0;
  if (nres) *nres = 0;
  if (!pdu) return -1;
  rd.p = pdu;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &t, &v, &l) == 0) {
    if (t == 0xA5) {
      body = v;
      body_n = l;
    } else if (t & 0x20) {
      IecRd inner;
      inner.p = v;
      inner.n = l;
      inner.off = 0;
      while (iec_rd_tlv(&inner, &t2, &v2, &l2) == 0) {
        if (t2 == 0xA5) {
          body = v2;
          body_n = l2;
        }
      }
      if (inner.off != inner.n) return -1;
    }
  }
  if (rd.off != rd.n || !body) return -1;
  svc.p = body;
  svc.n = body_n;
  svc.off = 0;
  while (iec_rd_tlv(&svc, &t, &v, &l) == 0) {
    if (t == 0xA0 || t == 0xA1) {
      ars = v;
      ars_n = l;
    } else if (t == 0x80 || t == 0x81) {
      ars = body; /* 少数装置把结果直接放在服务体里 */
      ars_n = body_n;
      break;
    }
  }
  if (svc.off != svc.n || !ars) return -1;
  list.p = ars;
  list.n = ars_n;
  list.off = 0;
  while (iec_rd_tlv(&list, &t, &v, &l) == 0) {
    if (t == 0x80) return -1;
    if (t != 0x81 || l > 1) return -1; /* 成功是 NULL，本库写成 1 字节 0 */
    count++;
  }
  if (list.off != list.n || count < 1) return -1;
  if (nres) *nres = count;
  return 0;
}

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

int iec_mms_confirmed_high_ok(IecBuf *resp, uint32_t invoke, uint32_t num) {
  size_t pdu, svc;
  pdu = iec_buf_open(resp, IEC_MMS_PDU_CONFIRMED_RESP);
  iec_buf_uint(resp, IEC_ASN_INTEGER, invoke);
  svc = iec_mms_open_high(resp, num);
  iec_mms_close_high(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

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
