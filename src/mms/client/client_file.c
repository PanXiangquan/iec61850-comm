/* client.c：数据集读写、文件与物理地址。 */
/* SetDataSetValues。values/len 是各成员 MMS Data 依次拼接。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；values MMS Data 拼接；len 字节长度。 */
int iec_client_write_dataset(IecClient *client, const char *domain, const char *item, const uint8_t *values, size_t len) {
  IecBuf req;
  int nt = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !item || !values || !len) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  if (count_data_tlvs(values, len, &nt) != 0 || nt < 1) return IEC_ERR_PARSE; /* 写入 Data 必须刚好是若干条 TLV */
  iec_mms_dataset_write_request(&req, client->invoke++, domain, item, values, len);
  return submit_write_n(client, &req, nt); /* 写结果条数必须等于写入的 Data 条数 */
}

/* 收集 DeleteNamedVariableList 应答里的 matched(0x80) 和 deleted(0x81)。
   p 当前缓冲；n 长度；matched/deleted 写出；saw_m/saw_d 见过则置 1。 */
static int del_ds_counts(const uint8_t *p, size_t n, uint32_t *matched, uint32_t *deleted, int *saw_m, int *saw_d) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (saw_m && *saw_m) return -1; /* numberMatched 只能出现一次 */
      if (iec_rd_uint(v, l, matched) != 0) return -1;
      if (saw_m) *saw_m = 1;
    } else if (tag == 0x81) {
      if (saw_d && *saw_d) return -1; /* numberDeleted 只能出现一次 */
      if (iec_rd_uint(v, l, deleted) != 0) return -1;
      if (saw_d) *saw_d = 1;
    } else if (tag & 0x20) {
      if (del_ds_counts(v, l, matched, deleted, saw_m, saw_d) != 0) return -1;
    } else if (tag != 0x02)
      return -1; /* DeleteDataSet 应答里除 invoke 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* DeleteDataSet。item 是 LN$数据集。没删掉时返回失败。
   client 客户端句柄；domain MMS 域名；item MMS 对象名。 */
int iec_client_delete_dataset(IecClient *client, const char *domain, const char *item) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  uint32_t matched = 0, deleted = 0;
  int saw_m = 0, saw_d = 0;
  if (!client || !client->open || !item) return IEC_ERR_ARG;
  memset(&req, 0, sizeof(req));
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_delete_list_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_DELETE_LIST) != 0) return IEC_ERR_PARSE;
  {
    static const uint8_t ok[] = {0x80, 0x81};
    const uint8_t *body = NULL;
    size_t body_n = 0;
    if (svc_tags_ok(resp, n, IEC_MMS_DELETE_LIST, ok, 2) != 0) return IEC_ERR_PARSE; /* 只能带匹配数和删除数 */
    if (confirmed_svc_body(resp, n, IEC_MMS_DELETE_LIST, &body, &body_n) != 0) return IEC_ERR_PARSE;
    if (cli_count_tag(body, body_n, 0x80) != 1 || cli_count_tag(body, body_n, 0x81) != 1)
      return IEC_ERR_PARSE; /* numberMatched 和 numberDeleted 各必须一次 */
  }
  if (del_ds_counts(resp, n, &matched, &deleted, &saw_m, &saw_d) != 0) return IEC_ERR_PARSE;
  if (!saw_m || !saw_d) return IEC_ERR_PARSE; /* 必须带 numberMatched 和 numberDeleted */
  return matched && deleted ? IEC_OK : IEC_ERR;
}

/* Status 服务体：0x80 逻辑、0x81 物理各一次，可选 0x82 localDetail。
   p 服务内容；n 长度；logical/physical 写出。 */
static int take_status_body(const uint8_t *p, size_t n, uint32_t *logical, uint32_t *physical) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got_l = 0, got_p = 0, got_d = 0;
  uint32_t lg = 0, ph = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (got_l) return -1; /* logical 只能出现一次 */
      if (iec_rd_uint(v, l, &lg) != 0 || lg > 3) return -1; /* vmdLogicalStatus 只能 0 到 3 */
      got_l = 1;
    } else if (tag == 0x81) {
      if (got_p) return -1; /* physical 只能出现一次 */
      if (iec_rd_uint(v, l, &ph) != 0 || ph > 3) return -1; /* vmdPhysicalStatus 只能 0 到 3 */
      got_p = 1;
    } else if (tag == 0x82) {
      if (got_d) return -1; /* localDetail 只能出现一次 */
      got_d = 1; /* ISO 可选 localDetail [2] */
    } else
      return -1; /* Status 里不认识的标签失败 */
  }
  if (rd.off != rd.n) return -1;
  if (!got_l || !got_p) return -1;
  if (logical) *logical = lg;
  if (physical) *physical = ph;
  return 0;
}

/* 在确认响应里找 Status 服务 0xA0。
   p PDU；n 长度。 */
static int take_status(const uint8_t *p, size_t n, uint32_t *logical, uint32_t *physical) {
  IecRd rd, inner;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_CONFIRMED_RESP) return -1;
  if (rd.off != rd.n) return -1;
  inner.p = v;
  inner.n = l;
  inner.off = 0;
  if (iec_rd_tlv(&inner, &tag, &v, &l) != 0 || tag != 0x02) return -1;
  if (iec_rd_tlv(&inner, &tag, &v, &l) != 0 || tag != 0xA0) return -1;
  if (inner.off != inner.n) return -1; /* Status 服务后面不能剩半截 */
  return take_status_body(v, l, logical, physical);
}

/* 收集上下文标签 0x80 的无符号数。max 是 vals 容量。
   p 当前缓冲；n 长度或个数；vals 无符号数组；nv 已填个数；max 数组容量。 */
static int walk_ctx_uint(const uint8_t *p, size_t n, uint32_t *vals, int *nv, int max) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (*nv >= max) return -1; /* 0x80 个数不能超过调用方上限 */
      if (iec_rd_uint(v, l, &vals[*nv]) != 0) return -1;
      (*nv)++;
    } else if (tag & 0x20) {
      if (walk_ctx_uint(v, l, vals, nv, max) != 0) return -1;
    } else if (tag != 0x02 && tag != 0x81)
      return -1; /* 除 invoke 和 moreFollows/lastModified 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* fileOpen。name 是文件名；frsm 写出句柄；size 写出长度，可空。应答必须带 frsmID 和 sizeOfFile。
   client 客户端句柄；name 名字；frsm 文件句柄；size 文件长度，可空。 */
int iec_client_file_open(IecClient *client, const char *name, int32_t *frsm, uint32_t *size) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  uint32_t vals[4];
  int nv = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !name) return IEC_ERR_ARG;
  if (!name[0] || !iec_vis_charset_ok((const uint8_t *)name, strlen(name)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  iec_mms_file_open_request(&req, client->invoke++, name);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_FILE_OPEN) != 0) return IEC_ERR_PARSE;
  {
    static const uint8_t ok[] = {0x80, 0xA1};
    if (svc_tags_ok(resp, n, IEC_MMS_FILE_OPEN, ok, 2) != 0) return IEC_ERR_PARSE; /* 只能带 frsmID 和文件属性 */
    {
      const uint8_t *body = NULL;
      size_t body_n = 0;
      if (confirmed_svc_body(resp, n, IEC_MMS_FILE_OPEN, &body, &body_n) != 0) return IEC_ERR_PARSE;
      if (cli_count_tag(body, body_n, 0x80) != 1) return IEC_ERR_PARSE; /* frsmID 必须出现一次 */
      if (cli_count_tag(body, body_n, 0xA1) != 1) return IEC_ERR_PARSE; /* FileAttributes 必须出现一次 */
    }
  }
  if (walk_ctx_uint(resp, n, vals, &nv, 4) != 0) return IEC_ERR_PARSE;
  if (nv != 2) return IEC_ERR_PARSE; /* FileOpen 应答只能有 frsmID 和 sizeOfFile 两个 0x80 */
  {
    const uint8_t *body = NULL;
    size_t body_n = 0;
    IecRd rd;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    int saw_attr = 0;
    if (confirmed_svc_body(resp, n, IEC_MMS_FILE_OPEN, &body, &body_n) != 0) return IEC_ERR_PARSE;
    rd.p = body;
    rd.n = body_n;
    rd.off = 0;
    while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
      if (tag == 0xA1) {
        if (saw_attr) return IEC_ERR_PARSE; /* FileAttributes 只能出现一次 */
        if (file_attr_has_size(v, l) != 0) return IEC_ERR_PARSE; /* 文件属性必须带 sizeOfFile */
        saw_attr = 1;
      }
    }
    if (rd.off != rd.n || !saw_attr) return IEC_ERR_PARSE;
  }
  if (frsm) *frsm = (int32_t)vals[0];
  if (size) *size = vals[1];
  return IEC_OK;
}

/* 从 FileRead 应答取出 fileData(0x80) 和 moreFollows(0x81)。高位服务标签要一直往里走。
   p 当前缓冲；n 长度；dst/cap/out_len/more 同 file_read；got/saw_more 写出。 */
static int take_file_read(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *out_len, int *more, int *got,
                          int *saw_more) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (got && *got) return IEC_ERR_PARSE; /* fileData 只能出现一次 */
      if (dst && l > cap) return IEC_ERR_ARG;
      if (dst && l) memcpy(dst, v, l);
      if (out_len) *out_len = l;
      if (got) *got = 1;
    } else if (tag == 0x81) {
      if (l != 1) return IEC_ERR_PARSE; /* fileRead moreFollows 必须 1 字节 */
      if (saw_more && *saw_more) return IEC_ERR_PARSE; /* moreFollows 只能出现一次 */
      if (more) *more = v[0] ? 1 : 0;
      if (saw_more) *saw_more = 1;
    } else if (tag & 0x20) {
      int rc = take_file_read(v, l, dst, cap, out_len, more, got, saw_more);
      if (rc != IEC_OK) return rc;
    } else if (tag != 0x02)
      return IEC_ERR_PARSE; /* 确认 PDU 里除 invoke 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* fileRead。frsm 是打开句柄；more 非 0 表示还有后续块。moreFollows 没带时按 ISO 缺省 TRUE。
   client 客户端句柄；frsm 文件句柄；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空；more 还有后续，可空。 */
int iec_client_file_read(IecClient *client, int32_t frsm, uint8_t *dst, size_t cap, size_t *out_len, int *more) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  int got = 0, saw_more = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) return IEC_ERR_ARG;
  iec_mms_file_read_request(&req, client->invoke++, frsm);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_FILE_READ) != 0) return IEC_ERR_PARSE;
  {
    const uint8_t *body = NULL;
    size_t body_n = 0;
    static const uint8_t ok[] = {0x80, 0x81};
    if (confirmed_svc_body(resp, n, IEC_MMS_FILE_READ, &body, &body_n) != 0) return IEC_ERR_PARSE;
    if (cli_tags_only(body, body_n, ok, 2) != 0) return IEC_ERR_PARSE; /* FileRead 应答只能带 fileData 和 moreFollows */
    if (cli_count_tag(body, body_n, 0x80) != 1) return IEC_ERR_PARSE; /* fileData 必须出现一次 */
    if (cli_count_tag(body, body_n, 0x81) > 1) return IEC_ERR_PARSE; /* moreFollows 最多一次 */
  }
  if (out_len) *out_len = 0;
  if (more) *more = 0;
  rc = take_file_read(resp, n, dst, cap, out_len, more, &got, &saw_more);
  if (rc != IEC_OK) return rc;
  if (!got) return IEC_ERR_PARSE;
  if (!saw_more && more) *more = 1; /* ISO FileRead-Response.moreFollows 缺省 TRUE */
  return IEC_OK;
}

/* fileClose。frsm 是打开句柄。请求必须带 frsmID。
   client 客户端句柄；frsm 文件句柄。 */
int iec_client_file_close(IecClient *client, int32_t frsm) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) return IEC_ERR_ARG;
  iec_mms_file_close_request(&req, client->invoke++, frsm);
  return submit_confirmed_null(client, &req, IEC_MMS_FILE_CLOSE); /* FileClose 成功是空响应 */
}

/* fileDelete。name 是文件名。
   client 客户端句柄；name 名字。 */
int iec_client_file_delete(IecClient *client, const char *name) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !name) return IEC_ERR_ARG;
  if (!name[0] || !iec_vis_charset_ok((const uint8_t *)name, strlen(name)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  iec_mms_file_delete_request(&req, client->invoke++, name);
  return submit_confirmed_null(client, &req, IEC_MMS_FILE_DELETE); /* FileDelete 成功是空响应 */
}

/* fileRename。from 本段起始成员，to 新名。
   client 客户端句柄；from 本段起始成员；to 新名。 */
int iec_client_file_rename(IecClient *client, const char *from, const char *to) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !from || !to) return IEC_ERR_ARG;
  if (!from[0] || !to[0] || !iec_vis_charset_ok((const uint8_t *)from, strlen(from)) ||
      !iec_vis_charset_ok((const uint8_t *)to, strlen(to)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  iec_mms_file_rename_request(&req, client->invoke++, from, to);
  return submit_confirmed_null(client, &req, IEC_MMS_FILE_RENAME); /* FileRename 成功是空响应 */
}

/* fileDirectory。buf 每行一个文件名。会跟 continueAfter 直到 moreFollows 为假。
   client 客户端句柄；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_file_dir(IecClient *client, char *buf, size_t cap) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  size_t used = 0;
  int idx = 0;
  char after[IEC_MMS_ITEM_MAX];
  int pages = 0, more = 0;
  after[0] = 0;
  if (!client || !client->open) return IEC_ERR_ARG;
  if (buf && cap) buf[0] = 0;
  do {
    memset(&req, 0, sizeof(req));
    iec_mms_file_dir_request(&req, client->invoke++, NULL, after[0] ? after : NULL);
    rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
    iec_buf_free(&req);
    if (rc != IEC_OK) return rc;
    {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
    if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
    if (confirmed_has_svc(resp, n, IEC_MMS_FILE_DIR) != 0) return IEC_ERR_PARSE;
    {
      const uint8_t *body = NULL;
      size_t body_n = 0;
      static const uint8_t ok[] = {0xA0, 0x81};
      if (confirmed_svc_body(resp, n, IEC_MMS_FILE_DIR, &body, &body_n) != 0) return IEC_ERR_PARSE;
      if (cli_tags_only(body, body_n, ok, 2) != 0) return IEC_ERR_PARSE; /* 文件目录只能带条目表和 moreFollows */
      if (cli_count_tag(body, body_n, 0x81) > 1) return IEC_ERR_PARSE; /* moreFollows 最多一次 */
      if (file_dir_list_ok(body, body_n) != 0) return IEC_ERR_PARSE; /* 文件目录条目必须带文件名和 FileAttributes */
    }
    {
      int wr = walk_vis_ex(resp, n, buf, cap, &used, &idx, 0, after, sizeof(after));
      if (wr == -2) return IEC_ERR_PARSE;
      if (wr != 0) return IEC_ERR_ARG;
    }
    more = names_more(resp, n, 0); /* 文件目录 lastModified 也是 0x81，只认 1 字节 moreFollows */
    if (more < 0) return IEC_ERR_PARSE;
    if (more && idx < 1) return IEC_ERR_STATE; /* 页没有推进，后面的文件不能丢 */
    pages++;
  } while (more && pages < 4096);
  if (more) return IEC_ERR_STATE;
  return IEC_OK;
}

/* GetServerDirectory / 文件目录。kind 见 IEC_DIR_*。
   client 客户端句柄；kind 种类；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_directory(IecClient *client, int kind, char *buf, size_t cap) {
  if (!client || !client->open) return IEC_ERR_ARG;
  if (kind == IEC_DIR_FILE) return iec_client_file_dir(client, buf, cap);
  if (kind == IEC_DIR_LOG) return iec_client_names_of(client, NULL, IEC_NAME_LOG, buf, cap);
  if (kind == IEC_DIR_LD) return iec_client_names_of(client, NULL, IEC_NAME_LD, buf, cap);
  return IEC_ERR_ARG;
}

/* 在 fileDirectory 的 FileAttributes 序列里取 size(0x80) 和 lastModified(0x81)。
   p 当前缓冲；n 长度或个数；size 文件长度，可空；mtime 修改时间，可空。 */
static int take_file_attr(const uint8_t *p, size_t n, uint32_t *size, uint32_t *mtime) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t sz = 0, mt = 0;
  int got_sz = 0, got_mt = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (got_sz) return -1; /* sizeOfFile 只能出现一次 */
      if (iec_rd_uint(v, l, &sz) != 0) return -1;
      got_sz = 1;
    } else if (tag == 0x81 && l == 1) {
      continue; /* 文件目录 moreFollows 不当 lastModified */
    } else if (tag == 0x81) {
      /* lastModified 必须是 GeneralizedTime YYYYMMDDHHMMSSZ，不截断。 */
      unsigned y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0;
      char tmp[32];
      size_t i;
      if (got_mt) return -1; /* lastModified 只能出现一次 */
      if (l < 15 || l >= sizeof(tmp) || v[l - 1] != 'Z') return -1;
      for (i = 0; i + 1 < l; i++)
        if (v[i] < '0' || v[i] > '9') return -1;
      memcpy(tmp, v, l);
      tmp[l] = 0;
      if (sscanf(tmp, "%4u%2u%2u%2u%2u%2u", &y, &mo, &d, &h, &mi, &s) < 6 || y < 1970) return -1;
      if (mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || s > 60) return -1;
      mt = ((y - 1970u) * 365u + (mo - 1) * 30u + (d - 1)) * 86400u + h * 3600u + mi * 60u + s;
      if (!mt) mt = 1;
      got_mt = 1;
    }
    else if (tag == 0x02 || tag == IEC_ASN_VISIBLE || tag == IEC_ASN_GRAPHIC) {
      continue; /* invoke 和文件名 */
    } else if (tag & 0x20) {
      if (take_file_attr(v, l, size, mtime) == 0) return 0;
    } else
      return -1; /* FileAttributes 里不认识的标签失败 */
  }
  if (rd.off != rd.n) return -1;
  if (!got_sz) return -1;
  if (size) *size = sz;
  if (mtime) *mtime = mt;
  return 0;
}

/* GetFileAttributeValues。name 是文件名；size/mtime 可空。
   client 客户端句柄；name 名字；size 文件长度，可空；mtime 修改时间，可空。 */
int iec_client_file_attr(IecClient *client, const char *name, uint32_t *size, uint32_t *mtime) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !name) return IEC_ERR_ARG;
  if (!name[0] || !iec_vis_charset_ok((const uint8_t *)name, strlen(name)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  iec_mms_file_dir_request(&req, client->invoke++, name, NULL);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_FILE_DIR) != 0) return IEC_ERR_PARSE;
  {
    static const uint8_t ok[] = {0xA0, 0x81};
    if (svc_tags_ok(resp, n, IEC_MMS_FILE_DIR, ok, 2) != 0) return IEC_ERR_PARSE; /* 文件属性应答只能带条目表和 moreFollows */
    {
      const uint8_t *body = NULL;
      size_t body_n = 0;
      if (confirmed_svc_body(resp, n, IEC_MMS_FILE_DIR, &body, &body_n) != 0) return IEC_ERR_PARSE;
      if (cli_count_tag(body, body_n, 0x81) > 1) return IEC_ERR_PARSE; /* moreFollows 最多一次 */
      if (file_dir_list_ok(body, body_n) != 0) return IEC_ERR_PARSE; /* 文件目录条目必须带文件名和 FileAttributes */
    }
  }
  if (take_file_attr(resp, n, size, mtime) != 0) return IEC_ERR_NOT_FOUND;
  return IEC_OK;
}

/* ObtainFile。source 源文件，dest 服务端目标名。
   client 客户端句柄；source 源文件名；dest 目标文件名。 */
int iec_client_file_obtain(IecClient *client, const char *source, const char *dest) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !source || !dest) return IEC_ERR_ARG;
  if (!source[0] || !dest[0] || !iec_vis_charset_ok((const uint8_t *)source, strlen(source)) ||
      !iec_vis_charset_ok((const uint8_t *)dest, strlen(dest)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  iec_mms_file_obtain_request(&req, client->invoke++, source, dest);
  return submit_confirmed_null(client, &req, IEC_MMS_OBTAIN_FILE); /* ObtainFile 成功是空响应 */
}

/* GetFile：拼 FileOpen/FileRead/FileClose。name 是文件名。
   client 客户端句柄；name 名字；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_file_get(IecClient *client, const char *name, uint8_t *dst, size_t cap, size_t *out_len) {
  int32_t frsm = 0;
  uint32_t sz = 0;
  size_t used = 0;
  int more = 1;
  int rc;
  if (!client || !name || !dst) return IEC_ERR_ARG;
  rc = iec_client_file_open(client, name, &frsm, &sz);
  if (rc != IEC_OK) return rc;
  while (more) {
    size_t n = 0;
    if (used >= cap) {
      iec_client_file_close(client, frsm);
      return IEC_ERR_ARG;
    }
    rc = iec_client_file_read(client, frsm, dst + used, cap - used, &n, &more);
    if (rc != IEC_OK) {
      iec_client_file_close(client, frsm);
      return rc;
    }
    used += n;
    if (!n) more = 0;
  }
  rc = iec_client_file_close(client, frsm);
  if (out_len) *out_len = used;
  return rc;
}

/* 拼 MMS 属性名 LN$FC$CB$DA。
   dst 调用方缓冲；cap 缓冲容量；item MMS 对象名；attr 属性名。 */
static int cb_attr(char *dst, size_t cap, const char *item, const char *attr) {
  int w;
  if (!dst || cap == 0) return -1;
  w = snprintf(dst, cap, "%s$%s", item ? item : "", attr ? attr : "");
  if (w < 0 || (size_t)w >= cap) {
    dst[0] = 0;
    return -1;
  }
  return 0;
}

enum {
  CB_VIS = 0, /* 可见字符串，如 RptID、DatSet */
  CB_BOOL,    /* 布尔，如 RptEna、GoEna */
  CB_UINT,    /* 无符号整数，如 ConfRev、BufTm */
  CB_BIT      /* 位串，如 OptFlds、TrgOps */
};

/* Get*CBValues 字段表。新属性加一行。 */
typedef struct IecCbFld {
  const char *attr; /* DA 短名，如 RptID */
  size_t off;       /* 在 Iec*Info 里的偏移 */
  int kind;         /* 字段种类：可见串 / 布尔 / 无符号整数 / 位串 */
  size_t cap;       /* 可见串缓冲长度，其它种类为 0 */
} IecCbFld;

/* 按字段表逐项读控制块并填进 info。
   client 客户端句柄；domain MMS 域名；item 控制块 MMS 名；info 目标结构；f 字段表；nf 表项数。 */
static int fill_cb(IecClient *client, const char *domain, const char *item, void *info, const IecCbFld *f, int nf) {
  int i;
  char a[IEC_MMS_ITEM_MAX + 24];
  for (i = 0; i < nf; i++) {
    uint8_t *p = (uint8_t *)info + f[i].off;
    int rc = IEC_ERR;
    int bv = 0;
    if (cb_attr(a, sizeof(a), item, f[i].attr) != 0) return IEC_ERR_ARG;
    if (f[i].kind == CB_VIS)
      rc = iec_client_read_vis(client, domain, a, (char *)p, f[i].cap);
    else if (f[i].kind == CB_BOOL) {
      rc = iec_client_read_bool(client, domain, a, &bv);
      if (rc == IEC_OK) *(int *)p = bv;
    } else if (f[i].kind == CB_UINT)
      rc = iec_client_read_uint(client, domain, a, (uint32_t *)p);
    else if (f[i].kind == CB_BIT)
      rc = iec_client_read_bitstr(client, domain, a, (uint32_t *)p);
    if (rc != IEC_OK) return IEC_ERR;
  }
  return IEC_OK;
}

/* 读 PHYCOMADDR。GoCB 和 SVCB 共用。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；mac 目的 MAC；prio VLAN 优先级；vlan VLAN；appid APPID。 */
static int cb_dst(char *dst, size_t cap, const char *item) {
  if (item && strstr(item, "$DstAddress")) return iec_copy_str_fit(dst, cap, item);
  return cb_attr(dst, cap, item, "DstAddress");
}

/* 读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）。 */
int iec_client_read_phyaddr(IecClient *client, const char *domain, const char *item, uint8_t mac[6], uint8_t *prio,
                            uint16_t *vlan, uint16_t *appid) {
  char a[IEC_MMS_ITEM_MAX + 24];
  uint8_t resp[IEC_MMS_RX_CAP], data[256];
  size_t n = 0, dn = 0;
  if (!client || !item) return IEC_ERR_ARG;
  if (cb_dst(a, sizeof(a), item) != 0) return IEC_ERR_ARG;
  {
    int rc = submit_read(client, domain, a, resp, sizeof(resp), &n);
    if (rc != IEC_OK) return rc;
  }
  if (take_read_list(resp, n, data, sizeof(data), &dn) != IEC_OK) return IEC_ERR;
  if (iec_rd_phyaddr(data, dn, mac, prio, vlan, appid) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 写 GOOSE/采样值目的地址；PRIORITY 0–7、VLAN-ID 0–4095；正在发布时不能改。 */
int iec_client_write_phyaddr(IecClient *client, const char *domain, const char *item, const uint8_t mac[6],
                             uint8_t prio, uint16_t vlan, uint16_t appid) {
  IecBuf req;
  char a[IEC_MMS_ITEM_MAX + 24];
  memset(&req, 0, sizeof(req));
  if (!client || !item || !mac) return IEC_ERR_ARG;
  if (!iec_phyaddr_valid(mac, prio, vlan, appid)) return IEC_ERR_ARG;
  if (strstr(item, "$GO$") && appid > 0x3FFFu) return IEC_ERR_ARG; /* GOOSE APPID 只能 0000–3FFF */
  if ((strstr(item, "$MS$") || strstr(item, "$US$")) && (appid < 0x4000u || appid > 0x7FFFu))
    return IEC_ERR_ARG; /* 采样值 APPID 只能 4000–7FFF */
  if (cb_dst(a, sizeof(a), item) != 0) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_phyaddr_request(&req, client->invoke++, domain, a, mac, prio, vlan, appid);
  return submit_write(client, &req);
}

