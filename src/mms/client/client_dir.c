/* client.c：数据目录、定义与按时间读日志。 */
/* 把结构 TypeDescription 0xA2 的第一层分量名写入 buf。
   p 结构内容；n 长度；buf 多行名字缓冲；cap 缓冲容量；used 已用字节。 */
static int take_data_dir_st(const uint8_t *p, size_t n, char *buf, size_t cap, size_t *used) {
  IecRd st;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  st.p = p;
  st.n = n;
  st.off = 0;
  while (iec_rd_tlv(&st, &tag, &v, &l) == 0) {
    if (tag != 0x30) return IEC_ERR_PARSE; /* 结构里只能是分量 SEQUENCE */
    {
      IecRd comp;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      size_t u = used ? *used : 0;
      comp.p = v;
      comp.n = l;
      comp.off = 0;
      if (iec_rd_tlv(&comp, &t2, &v2, &l2) != 0 || t2 != 0x80)
        return IEC_ERR_PARSE; /* 分量必须带名字 */
      if (l2 == 0 || !iec_vis_charset_ok(v2, l2)) return IEC_ERR_PARSE; /* 分量名不能空，且只能 ISO 646 */
      if (!buf || cap == 0 || u + l2 + 2 >= cap) return IEC_ERR_ARG;
      memcpy(buf + u, v2, l2);
      u += l2;
      buf[u++] = '\n';
      buf[u] = 0;
      if (used) *used = u;
      if (iec_rd_tlv(&comp, &t2, &v2, &l2) != 0) return IEC_ERR_PARSE; /* 名字后面必须是类型 */
      if (type_desc_ok(t2, v2, l2) != 0) return IEC_ERR_PARSE;
      if (comp.off != comp.n) return IEC_ERR_PARSE;
    }
  }
  if (st.off != st.n) return IEC_ERR_PARSE;
  return (used && *used) ? IEC_OK : IEC_ERR_PARSE;
}

/* 在 GVAA 应答里找结构分量或叶子类型。嵌套服务标签要一直往里走。
   p 当前缓冲；n 长度；buf/cap/used 同 data_dir；leaf 见过叶子则置 1。 */
static int find_data_dir(const uint8_t *p, size_t n, char *buf, size_t cap, size_t *used, int *leaf) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA2) {
      int rc = take_data_dir_st(v, l, buf, cap, used);
      if (rc != IEC_OK) return rc;
      if (leaf) *leaf = 2; /* 2 表示结构分量已取出 */
      if (rd.off != rd.n) return IEC_ERR_PARSE; /* 结构 TypeDescription 后面不能再夹别的项 */
      return IEC_OK;
    }
    if (tag & 0x20) {
      int rc = find_data_dir(v, l, buf, cap, used, leaf);
      if (rc != IEC_OK) return rc;
      if (leaf && *leaf) {
        if (rd.off != rd.n) return IEC_ERR_PARSE; /* 数据目录后面不能再夹别的项 */
        return IEC_OK;
      }
    } else if (tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_INT || tag == IEC_MMS_DATA_UINT ||
               tag == IEC_MMS_DATA_FLOAT || tag == IEC_MMS_DATA_BITSTR || tag == IEC_MMS_DATA_VIS ||
               tag == IEC_MMS_DATA_OCTET || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_UTC ||
               tag == IEC_MMS_DATA_BTIME || tag == IEC_ASN_ENUMERATED) {
      if (leaf) *leaf = 1; /* 叶子没有分量 */
    } else if (tag != 0x02 && tag != 0x80)
      return IEC_ERR_PARSE; /* 数据目录里除 invoke 和 mmsDeletable/数组长度外不能夹未知原语 */
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* GetDataDirectory：结构 TypeDescription 里第一层分量名。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_data_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  size_t used = 0;
  int leaf = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (buf && cap) buf[0] = 0;
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_type_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) { cli_unlock((IecClient *)client); return er; }
  }
  if (!ber_complete(resp, n)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (confirmed_has_svc(resp, n, IEC_MMS_GET_VAR_ATTR) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (gvaa_mms_del(resp, n) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* GVAA 必须带 mmsDeletable 和类型描述 */
  rc = find_data_dir(resp, n, buf, cap, &used, &leaf);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (leaf == 2) { cli_unlock((IecClient *)client); return IEC_OK; }
  if (leaf == 1) { cli_unlock((IecClient *)client); return IEC_OK; } /* 叶子没有分量 */
  { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
}

/* GetAllDataValues。ln 是逻辑节点名。
   client 客户端句柄；domain MMS 域名；ln 逻辑节点名；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_read_all(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap,
                        size_t *out_len) {
  cli_lock((IecClient *)client);

  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!client || !client->open || !ln) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!cli_obj_ok(domain, ln)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和逻辑节点名只能 ISO 646 可打印 */
  memset(&req, 0, sizeof(req));
  iec_mms_read_request(&req, client->invoke++, domain, ln);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  rc = mms_resp_err(resp, n);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (!ber_complete(resp, n)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (confirmed_has_svc(resp, n, IEC_MMS_READ) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (read_svc_ok(resp, n) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 读应答服务体只能带访问结果列表 */
  /* 逻辑节点读回每个数据对象一条 AccessResult，不能按单变量要求正好一条。 */
  { cli_unlock((IecClient *)client); return take_read_list(resp, n, dst, cap, out_len); }
}

/* QueryLogByTime。start_ms/stop_ms 对应条目时间前 4 字节。
   client 客户端句柄；journal 日志名；start_ms 时间起点；stop_ms 时间终点；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_log_by_time(IecClient *client, const char *journal, uint32_t start_ms, uint32_t stop_ms, char *buf,
                           size_t cap) {
  cli_lock((IecClient *)client);

  uint8_t after[8], prev[8];
  size_t after_n = 0, prev_n = 0;
  int have = 0, pages = 0, more = 0;
  size_t used = 0;
  if (!client || !client->open || !journal) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!journal[0] || !iec_vis_charset_ok((const uint8_t *)journal, strlen(journal)))
  { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (buf && cap) buf[0] = 0;
  do {
    IecBuf req;
    uint8_t resp[IEC_MMS_RX_CAP];
    size_t n = 0;
    int rc;
    memset(&req, 0, sizeof(req));
    iec_mms_journal_read_time_request(&req, client->invoke++, journal, start_ms, stop_ms, have ? after : NULL,
                                      have ? after_n : 0);
    rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
    iec_buf_free(&req);
    if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
    {
      int er = mms_resp_err(resp, n);
      if (er != IEC_OK) { cli_unlock((IecClient *)client); return er; }
    }
    if (!ber_complete(resp, n)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    if (confirmed_has_svc(resp, n, IEC_MMS_READ_JOURNAL) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    if (journal_svc_ok(resp, n) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 日志条目必须是 JournalEntry SEQUENCE */
    if (walk_ann(resp, n, buf, cap, &used) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
    more = journal_more(resp, n);
    if (more < 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 日志 moreFollows 必须 1 字节 */
    have = last_journal_id(resp, n, after, &after_n) == 0;
    if (journal_page_stall(more, have, after, after_n, prev, &prev_n)) { cli_unlock((IecClient *)client); return IEC_ERR_STATE; }
    pages++;
  } while (more && have && pages < 4096);
  if (more) { cli_unlock((IecClient *)client); return IEC_ERR_STATE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 读控制块 DatSet，拼成 LN$数据集。GoCB / SVCB / LCB 共用。
   client 客户端句柄；domain MMS 域名；cb 控制块名；item MMS 对象名；cap 缓冲容量。 */
static int cb_dataset_item(IecClient *client, const char *domain, const char *cb, char *item, size_t cap) {
  char vis[IEC_MMS_ITEM_MAX];
  char attr[IEC_MMS_ITEM_MAX + 24];
  const char *dollar;
  size_t nln;
  if (!cb || !item || !cap) return IEC_ERR_ARG;
  if (cb_attr(attr, sizeof(attr), cb, "DatSet") != 0) return IEC_ERR_ARG;
  vis[0] = 0;
  if (iec_client_read_vis(client, domain, attr, vis, sizeof(vis)) != IEC_OK || !vis[0]) return IEC_ERR;
  if (strchr(vis, '$')) {
    const char *use = vis;
    /* DatSet 在线上是 domain/LN$名，GetDataSetDirectory 只要 LN$名。 */
    if (domain && domain[0]) {
      size_t dn = strlen(domain);
      if (strncmp(vis, domain, dn) == 0 && vis[dn] == '/') use = vis + dn + 1;
    } else {
      const char *slash = strchr(vis, '/');
      if (slash && slash[1]) use = slash + 1;
    }
    if (iec_copy_str_fit(item, cap, use) != 0) return IEC_ERR_ARG;
    return IEC_OK;
  }
  dollar = strchr(cb, '$');
  nln = dollar ? (size_t)(dollar - cb) : strlen(cb);
  if (nln + 1 + strlen(vis) + 1 > cap) return IEC_ERR_ARG;
  memcpy(item, cb, nln);
  item[nln] = '$';
  if (iec_copy_str_fit(item + nln + 1, cap - nln - 1, vis) != 0) return IEC_ERR_ARG;
  return IEC_OK;
}

/* GetGoReference / GetMSVReference。index 从 0 起。
   client 客户端句柄；domain MMS 域名；cb 控制块名；index 下标，从 0 起；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_ds_ref(IecClient *client, const char *domain, const char *cb, int index, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  char ds[IEC_MMS_ITEM_MAX];
  char dir[IEC_MMS_RX_CAP];
  const char *p;
  int i = 0;
  if (!buf || !cap || index < 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  buf[0] = 0;
  if (cb_dataset_item(client, domain, cb, ds, sizeof(ds)) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  dir[0] = 0;
  if (iec_client_dataset_dir(client, domain, ds, dir, sizeof(dir)) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  p = dir;
  while (*p) {
    const char *nl = strchr(p, '\n');
    size_t w = nl ? (size_t)(nl - p) : strlen(p);
    if (i == index) {
      if (w >= cap) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
      memcpy(buf, p, w);
      buf[w] = 0;
  { cli_unlock((IecClient *)client); return IEC_OK; }
    }
    i++;
    p = nl ? nl + 1 : p + w;
    if (!nl) break;
  }
  { cli_unlock((IecClient *)client); return IEC_ERR_NOT_FOUND; }
}

/* GetGOOSEElementNumber / GetMSVElementNumber。
   client 客户端句柄；domain MMS 域名；cb 控制块名；member 数据集成员；index 下标，从 0 起。 */
int iec_client_ds_element(IecClient *client, const char *domain, const char *cb, const char *member, int *index) {
  cli_lock((IecClient *)client);

  char ds[IEC_MMS_ITEM_MAX];
  char dir[IEC_MMS_RX_CAP];
  const char *p;
  int i = 0;
  if (!member || !index) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (cb_dataset_item(client, domain, cb, ds, sizeof(ds)) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  dir[0] = 0;
  if (iec_client_dataset_dir(client, domain, ds, dir, sizeof(dir)) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  p = dir;
  while (*p) {
    const char *nl = strchr(p, '\n');
    size_t w = nl ? (size_t)(nl - p) : strlen(p);
    if (w == strlen(member) && strncmp(p, member, w) == 0) {
      *index = i;
  { cli_unlock((IecClient *)client); return IEC_OK; }
    }
    i++;
    p = nl ? nl + 1 : p + w;
    if (!nl) break;
  }
  { cli_unlock((IecClient *)client); return IEC_ERR_NOT_FOUND; }
}

/* 读 GOOSE 所挂数据集的第 index 个成员名。 */
int iec_client_goose_ref(IecClient *client, const char *domain, const char *gocb, int index, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  { cli_unlock((IecClient *)client); return iec_client_ds_ref(client, domain, gocb, index, buf, cap); }
}

/* 查某成员在 GOOSE 数据集里的序号。 */
int iec_client_goose_element(IecClient *client, const char *domain, const char *gocb, const char *member, int *index) {
  cli_lock((IecClient *)client);

  { cli_unlock((IecClient *)client); return iec_client_ds_element(client, domain, gocb, member, index); }
}

/* 读采样值所挂数据集的第 index 个成员名。 */
int iec_client_sv_ref(IecClient *client, const char *domain, const char *svcb, int index, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  { cli_unlock((IecClient *)client); return iec_client_ds_ref(client, domain, svcb, index, buf, cap); }
}

/* 查某成员在采样值数据集里的序号。 */
int iec_client_sv_element(IecClient *client, const char *domain, const char *svcb, const char *member, int *index) {
  cli_lock((IecClient *)client);

  { cli_unlock((IecClient *)client); return iec_client_ds_element(client, domain, svcb, member, index); }
}

/* MMS Cancel。invoke 用最近一次请求号。
   client 客户端句柄。 */
int iec_client_cancel(IecClient *client) {
  cli_lock((IecClient *)client);

  if (!client || !client->open) { cli_unlock((IecClient *)client); return IEC_FAIL(IEC_ERR_ARG, "not associated"); }
  {
    uint32_t inv = client->invoke ? client->invoke - 1 : 0;
    cli_unlock((IecClient *)client);
    return iec_client_cancel_invoke(client, inv);
  }
}

/* MMS Abort，会话 SI=25。
   client 客户端句柄。 */
int iec_client_abort(IecClient *client) {
  cli_lock((IecClient *)client);

  IecBuf req;
  int si = 0;
  const uint8_t *user = NULL;
  size_t user_len = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) { cli_unlock((IecClient *)client); return IEC_FAIL(IEC_ERR_ARG, "not associated"); }
  iec_osi_abort(&req);
  if (iec_cotp_dt_prefix(&req) != 0 || cli_send(client, req.data, req.len) != 0) {
    iec_buf_free(&req);
    iec_client_close(client);
    set_err(client, "abort send failed");
  { cli_unlock((IecClient *)client); return IEC_ERR_IO; }
  }
  iec_buf_free(&req);
  {
    uint8_t ses[IEC_MMS_RX_CAP];
    size_t ses_n = 0;
    if (cli_recv_ses(client, ses, sizeof(ses), &ses_n) != IEC_OK ||
        iec_osi_parse_spdu(ses, ses_n, &si, &user, &user_len) != 0 || si != IEC_SES_ABORT_AC || user_len) {
      iec_client_close(client);
      set_err(client, "abort accept failed");
  { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    }
  }
  iec_client_close(client);
  IEC_INFO("aborted");
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* MMS Conclude，对应 ACSI Release。
   client 客户端句柄。 */
int iec_client_release(IecClient *client) {
  cli_lock((IecClient *)client);

  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) { cli_unlock((IecClient *)client); return IEC_FAIL(IEC_ERR_ARG, "not associated"); }
  iec_mms_conclude_request(&req);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (n == 0 || resp[0] != IEC_MMS_PDU_CONCLUDE_RESP || !ber_complete(resp, n))
  { cli_unlock((IecClient *)client); return IEC_FAIL(IEC_ERR, "conclude pdu"); }
  {
    IecRd rd;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    rd.p = resp;
    rd.n = n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_CONCLUDE_RESP) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    if (l) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* Conclude-Response 应为空 */
    if (rd.off != rd.n) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  }
  iec_client_close(client);
  IEC_INFO("released");
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* GetServerStatus。logical 0 允许改状态，physical 0 运行。均可空。
   client 客户端句柄；logical 逻辑状态，可空；physical 物理状态，可空。 */
int iec_client_status(IecClient *client, uint32_t *logical, uint32_t *physical) {
  cli_lock((IecClient *)client);

  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  iec_mms_status_request(&req, client->invoke++);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) { cli_unlock((IecClient *)client); return er; }
  }
  if (!ber_complete(resp, n)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (confirmed_has_svc(resp, n, IEC_MMS_STATUS) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (take_status(resp, n, logical, physical) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* TypeDescription 叶子必须带规定宽度；布尔、UtcTime、BinaryTime 内容应为空。
   tag 类型标签；v 内容；l 长度。 */
static int type_desc_ok(uint8_t tag, const uint8_t *v, size_t l) {
  uint32_t w = 0;
  if (tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_UTC || tag == IEC_MMS_DATA_BTIME)
    return l == 0 ? 0 : -1;
  if (tag == IEC_MMS_DATA_INT || tag == IEC_MMS_DATA_UINT) {
    if (iec_rd_uint(v, l, &w) != 0) return -1;
    if (w == 8 || w == 16 || w == 24 || w == 32 || w == 64 || w == 128) return 0;
    return -1; /* 整数宽度只能是这些位 */
  }
  if (tag == IEC_MMS_DATA_FLOAT) {
    if (iec_rd_uint(v, l, &w) != 0) return -1;
    return (w == 8 || w == 11) ? 0 : -1; /* 本库 float 写指数宽度 8 或 11 */
  }
  if (tag == IEC_MMS_DATA_BITSTR) {
    if (iec_rd_uint(v, l, &w) != 0 || w < 1 || w > IEC_BITSTR_MAX) return -1;
    return 0;
  }
  if (tag == IEC_MMS_DATA_VIS || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_OCTET) {
    if (iec_rd_uint(v, l, &w) != 0) return -1;
    return 0;
  }
  if (tag == IEC_MMS_DATA_ARRAY) {
    IecRd rd;
    uint8_t t2, t3;
    const uint8_t *v2, *v3;
    size_t l2, l3;
    uint32_t cnt = 0;
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &t2, &v2, &l2) != 0 || t2 != 0x80 || iec_rd_uint(v2, l2, &cnt) != 0 || cnt < 1)
      return -1; /* numberOfElements 必须至少 1 */
    if (iec_rd_tlv(&rd, &t3, &v3, &l3) != 0) return -1; /* 数组后面必须是元素类型 */
    if (type_desc_ok(t3, v3, l3) != 0) return -1;
    if (rd.off != rd.n) return -1; /* 数组类型后面不能剩半截 */
    return 0;
  }
  if (tag == IEC_MMS_DATA_STRUCT) {
    IecRd rd, comp;
    uint8_t t2, t3, t4;
    const uint8_t *v2, *v3, *v4;
    size_t l2, l3, l4;
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    while (iec_rd_tlv(&rd, &t2, &v2, &l2) == 0) {
      if (t2 != 0x30) return -1; /* 结构分量必须是 SEQUENCE */
      comp.p = v2;
      comp.n = l2;
      comp.off = 0;
      if (iec_rd_tlv(&comp, &t3, &v3, &l3) != 0 || t3 != 0x80) return -1;
      if (!l3 || !iec_vis_charset_ok(v3, l3)) return -1; /* 分量名不能空，且只能 ISO 646 */
      if (iec_rd_tlv(&comp, &t4, &v4, &l4) != 0) return -1; /* 名字后面必须是类型 */
      if (type_desc_ok(t4, v4, l4) != 0) return -1;
      if (comp.off != comp.n) return -1;
    }
    if (rd.off != rd.n) return -1;
    return 0;
  }
  if (tag == IEC_ASN_ENUMERATED) return 0;
  return -1; /* 不认识的 TypeDescription 标签失败 */
}

/* 从 TypeDescription 写出 bool/int/uint/float 等短名。
   p 当前缓冲；n 长度或个数；kind 种类；cap 缓冲容量。 */
static int type_kind(const uint8_t *p, size_t n, char *kind, size_t cap) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  const char *name = NULL;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    int k = -1;
    /* TypeDescription 上下文标签与 MMS Data 相同：83 布尔 … A2 结构。 */
    if (tag == IEC_MMS_DATA_BOOL) k = IEC_KIND_BOOL;
    else if (tag == IEC_MMS_DATA_INT) k = IEC_KIND_INT;
    else if (tag == IEC_MMS_DATA_UINT) k = IEC_KIND_UINT;
    else if (tag == IEC_MMS_DATA_FLOAT) k = IEC_KIND_FLOAT;
    else if (tag == IEC_MMS_DATA_BITSTR) k = IEC_KIND_BITSTR;
    else if (tag == IEC_MMS_DATA_VIS) k = IEC_KIND_VIS;
    else if (tag == IEC_MMS_DATA_UTF8) k = IEC_KIND_UTF8;
    else if (tag == IEC_MMS_DATA_OCTET) k = IEC_KIND_OCTET;
    else if (tag == IEC_MMS_DATA_STRUCT) k = IEC_KIND_STRUCT;
    else if (tag == IEC_MMS_DATA_ARRAY && l && v[0] == 0x80) k = IEC_KIND_ARRAY;
    else if (tag == IEC_ASN_ENUMERATED) k = IEC_KIND_ENUM;
    else if (tag == IEC_MMS_DATA_UTC) k = IEC_KIND_UTC;
    else if (tag == IEC_MMS_DATA_BTIME) k = IEC_KIND_BTIME;
    if (k >= 0) name = iec_kind_name(k);
    if (name) {
      if (type_desc_ok(tag, v, l) != 0) return -1; /* 结构和数组也要走完分量 */
      if (kind && cap) {
        if (iec_copy_str_fit(kind, cap, name) != 0) return -1;
      }
      return rd.off == rd.n ? 0 : -1; /* 类型描述后面不能剩半截 */
    }
    if (tag & 0x20) {
      if (type_kind(v, l, kind, cap) == 0) return rd.off == rd.n ? 0 : -1;
    } else if (tag != 0x02 && tag != 0x80)
      return -1; /* 类型扫描里除 invoke 和 mmsDeletable 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

/* 从 GVAA 类型描述取出 VisString/Unicode 宽度并写入客户端缓存。 */
static void vis_cache_from_gvaa(IecClient *client, const char *domain, const char *item, const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t w = 0;
  if (!client || !p) return;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if ((tag == IEC_MMS_DATA_VIS || tag == IEC_MMS_DATA_UTF8) && iec_rd_uint(v, l, &w) == 0 && w >= 1 && w <= 255) {
      vis_cache_put(client, domain, item, (int)w);
      return;
    }
    if (tag & 0x20) vis_cache_from_gvaa(client, domain, item, v, l);
  }
}

/* GetVariableAccessAttributes。kind 写出 bool/int/uint/float/bitstr/vis/utf8/utc/octet/struct。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；kind 种类；cap 缓冲容量。 */
int iec_client_data_def(IecClient *client, const char *domain, const char *item, char *kind, size_t cap) {
  cli_lock((IecClient *)client);

  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !domain || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (kind && cap) kind[0] = 0;
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_type_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) { cli_unlock((IecClient *)client); return er; }
  }
  if (!ber_complete(resp, n)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (confirmed_has_svc(resp, n, IEC_MMS_GET_VAR_ATTR) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (gvaa_mms_del(resp, n) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* GVAA 必须带 mmsDeletable 和类型描述 */
  rc = type_kind(resp, n, kind, cap) == 0 ? IEC_OK : IEC_ERR_PARSE;
  if (rc == IEC_OK) vis_cache_from_gvaa(client, domain, item, resp, n);
  { cli_unlock((IecClient *)client); return rc; }
}

/* 把字符串追加到目录缓冲。 */
static int cat_s(char *dst, size_t cap, size_t *used, const char *s) {
  size_t n;
  if (!s) return 0;
  n = strlen(s);
  if (*used + n >= cap) return -1;
  memcpy(dst + *used, s, n);
  *used += n;
  dst[*used] = 0;
  return 0;
}

/* 格式化一条控制块属性。 */
static int fmt_one(uint8_t tag, const uint8_t *v, size_t l, char *dst, size_t cap, size_t *used);

/* 扫描并格式化控制块属性。 */
static int fmt_scan(const uint8_t *p, size_t n, char *dst, size_t cap, size_t *used) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_INT || tag == IEC_MMS_DATA_UINT ||
        tag == IEC_MMS_DATA_FLOAT || tag == IEC_MMS_DATA_BITSTR || tag == IEC_MMS_DATA_VIS ||
        tag == IEC_MMS_DATA_OCTET || tag == IEC_MMS_DATA_STRUCT || tag == IEC_ASN_ENUMERATED ||
        tag == IEC_MMS_DATA_UTC || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_BTIME) {
      if (fmt_one(tag, v, l, dst, cap, used) != 0) return -1;
      return rd.off == rd.n ? 0 : -1; /* 类型描述后面不能剩半截 */
    }
    /* 0xA1 既是确认响应 PDU 也是 array；只有带 numberOfElements(0x80) 才当类型。 */
    if (tag == IEC_MMS_DATA_ARRAY && l && v[0] == 0x80) {
      if (fmt_one(tag, v, l, dst, cap, used) != 0) return -1;
      return rd.off == rd.n ? 0 : -1;
    }
    if ((tag & 0x20) && fmt_scan(v, l, dst, cap, used) == 0) return rd.off == rd.n ? 0 : -1; /* 包在外面的 TLV 后面不能剩半截 */
    if (tag != 0x02 && tag != 0x80 && !(tag & 0x20))
      return -1; /* 类型描述扫描里除 invoke 和 mmsDeletable 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

/* 格式化一条控制块属性。 */
static int fmt_one(uint8_t tag, const uint8_t *v, size_t l, char *dst, size_t cap, size_t *used) {
  if (tag == IEC_MMS_DATA_STRUCT) {
    IecRd rd;
    uint8_t t;
    const uint8_t *val;
    size_t ln;
    int first = 1;
    if (cat_s(dst, cap, used, "struct{") != 0) return -1;
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    while (iec_rd_tlv(&rd, &t, &val, &ln) == 0) {
      IecRd c;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      char nm[IEC_MMS_ITEM_MAX];
      if (t != 0x30) return -1; /* 结构分量必须是 SEQUENCE */
      if (!first && cat_s(dst, cap, used, ",") != 0) return -1;
      first = 0;
      c.p = val;
      c.n = ln;
      c.off = 0;
      nm[0] = 0;
      if (iec_rd_tlv(&c, &t2, &v2, &l2) != 0 || t2 != 0x80) return -1;
      if (l2 == 0 || !iec_vis_charset_ok(v2, l2)) return -1; /* 分量名不能空，且只能 ISO 646 */
      if (iec_copy_vis_fit(v2, l2, nm, sizeof(nm)) != 0) return -1;
      if (cat_s(dst, cap, used, nm) != 0) return -1;
      if (cat_s(dst, cap, used, ":") != 0) return -1;
      if (fmt_scan(c.p + c.off, c.n - c.off, dst, cap, used) != 0) return -1;
      c.off = c.n; /* 类型已由 fmt_scan 扫完，游标要落到分量末尾 */
    }
    if (rd.off != rd.n) return -1;
    return cat_s(dst, cap, used, "}");
  }
  if (tag == IEC_MMS_DATA_ARRAY) {
    IecRd rd;
    uint8_t t;
    const uint8_t *val;
    size_t ln;
    uint32_t cnt = 0;
    char nb[16];
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &t, &val, &ln) != 0 || t != 0x80 || iec_rd_uint(val, ln, &cnt) != 0) return -1;
    snprintf(nb, sizeof(nb), "array[%u]:", (unsigned)cnt);
    if (cat_s(dst, cap, used, nb) != 0) return -1;
    return fmt_scan(rd.p + rd.off, rd.n - rd.off, dst, cap, used);
  }
  {
    int k = IEC_KIND_STRUCT;
    uint32_t w = 0;
    char named[16];
    if (tag == IEC_MMS_DATA_BOOL) k = IEC_KIND_BOOL;
    else if (tag == IEC_MMS_DATA_INT) k = IEC_KIND_INT;
    else if (tag == IEC_MMS_DATA_UINT) k = IEC_KIND_UINT;
    else if (tag == IEC_MMS_DATA_FLOAT) k = IEC_KIND_FLOAT;
    else if (tag == IEC_MMS_DATA_BITSTR) k = IEC_KIND_BITSTR;
    else if (tag == IEC_MMS_DATA_VIS) k = IEC_KIND_VIS;
    else if (tag == IEC_MMS_DATA_UTF8) k = IEC_KIND_UTF8;
    else if (tag == IEC_MMS_DATA_OCTET) k = IEC_KIND_OCTET;
    else if (tag == IEC_ASN_ENUMERATED) k = IEC_KIND_ENUM;
    else if (tag == IEC_MMS_DATA_UTC) k = IEC_KIND_UTC;
    else if (tag == IEC_MMS_DATA_BTIME) k = IEC_KIND_BTIME;
    if (type_desc_ok(tag, v, l) != 0) return -1; /* 叶子类型必须带宽度 */
    if ((tag == IEC_MMS_DATA_INT || tag == IEC_MMS_DATA_UINT) && iec_rd_uint(v, l, &w) == 0 &&
        (w == 8 || w == 16 || w == 24 || w == 64 || w == 128)) {
      snprintf(named, sizeof(named), "%s%u", iec_kind_name(k), (unsigned)w);
      return cat_s(dst, cap, used, named);
    }
    if ((tag == IEC_MMS_DATA_VIS || tag == IEC_MMS_DATA_UTF8) && iec_rd_uint(v, l, &w) == 0 && w && w != 255) {
      snprintf(named, sizeof(named), "%s%u", iec_kind_name(k), (unsigned)w);
      return cat_s(dst, cap, used, named);
    }
    if (tag == IEC_MMS_DATA_FLOAT && iec_rd_uint(v, l, &w) == 0 && w == 11) {
      snprintf(named, sizeof(named), "float11");
      return cat_s(dst, cap, used, named);
    }
    return cat_s(dst, cap, used, iec_kind_name(k));
  }
}

/* GetDataDefinition 嵌套文本，如 struct{stVal:bool,q:bitstr} 或 array[4]:float。 */
int iec_client_data_def_text(IecClient *client, const char *domain, const char *item, char *text, size_t cap) {
  cli_lock((IecClient *)client);

  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0, used = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !domain || !item || !text || cap == 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  text[0] = 0;
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_type_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) { cli_unlock((IecClient *)client); return er; }
  }
  if (!ber_complete(resp, n)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (confirmed_has_svc(resp, n, IEC_MMS_GET_VAR_ATTR) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (gvaa_mms_del(resp, n) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* GVAA 必须带 mmsDeletable 和类型描述 */
  rc = fmt_scan(resp, n, text, cap, &used) == 0 ? IEC_OK : IEC_ERR_PARSE;
  if (rc == IEC_OK) vis_cache_from_gvaa(client, domain, item, resp, n);
  { cli_unlock((IecClient *)client); return rc; }
}
