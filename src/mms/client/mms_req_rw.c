/* mms_req.c：报告、读写、状态与数据集请求。 */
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

/* 编码一条已编好的 MMS Data 写请求。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；val 一条 Data；n 长度。 */
int iec_mms_write_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t *val, size_t n) {
  if (!b || !domain || !item || !val || n == 0) return -1;
  return write_request(b, invoke, domain, item, val, n);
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

/* 编码写八位组的 MMS 请求。 */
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

