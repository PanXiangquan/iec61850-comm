/* mms_req.c：列表、定义、文件与时标编码。 */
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

