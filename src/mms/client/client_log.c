/* client.c：日志读取与控制块目录。 */
/* Journal data 形式：可选 eventCondition，必须带 listOfVariables。
   p/n 是 0xA2 内容。 */
static int journal_data_form_ok(const uint8_t *p, size_t n) {
  IecRd rd, one;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  int saw_list = 0, saw_ev = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA0) {
      if (saw_ev) return -1; /* eventCondition 只能出现一次 */
      saw_ev = 1;
    } else if (tag == 0xA1) {
      if (saw_list) return -1; /* listOfVariables 只能出现一次 */
      saw_list = 1;
      one.p = v;
      one.n = l;
      one.off = 0;
      while (iec_rd_tlv(&one, &t2, &v2, &l2) == 0) {
        IecRd var;
        uint8_t t3;
        const uint8_t *v3;
        size_t l3;
        int saw_nm = 0, saw_da = 0;
        if (t2 != 0x30) return -1; /* Journal-Variable 必须是 SEQUENCE */
        var.p = v2;
        var.n = l2;
        var.off = 0;
        while (iec_rd_tlv(&var, &t3, &v3, &l3) == 0) {
          if (!saw_nm && (t3 == IEC_ASN_VISIBLE || t3 == IEC_ASN_GRAPHIC)) {
            if (!l3 || !iec_vis_charset_ok(v3, l3)) return -1;
            saw_nm = 1;
          } else if (saw_nm && mms_data_tag(t3)) {
            if (saw_da) return -1; /* 名字后面只能有一条 Data */
            saw_da = 1;
          } else
            return -1;
        }
        if (var.off != var.n || !saw_nm || !saw_da) return -1;
      }
      if (one.off != one.n) return -1;
    } else
      return -1; /* data 形式只能带 eventCondition 和 listOfVariables */
  }
  if (rd.off != rd.n || !saw_list) return -1;
  return 0;
}

/* 检查日志条目内容是否完整。 */
static int journal_content_ok(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got_t = 0, got_form = 0, got_data = 0, got_ann = 0, got_ad = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (got_t) return -1; /* occurrenceTime 只能出现一次 */
      if (l != 4 && l != 6) return -1; /* occurrenceTime 只能 4 或 6 字节 */
      got_t = 1;
    } else if (tag == 0xA2) {
      if (got_data) return -1; /* data 形式只能出现一次 */
      if (journal_data_form_ok(v, l) != 0) return -1;
      got_data = 1;
      got_form = 1;
    } else if (tag == 0x83) {
      if (got_ann) return -1; /* annotation 只能出现一次 */
      if (l && !iec_vis_charset_ok(v, l)) return -1;
      got_ann = 1;
      got_form = 1; /* 本库同时写 data 和 annotation，收下 */
    } else if (tag == 0xA1) {
      if (got_ad) return -1; /* additionalDetail 只能出现一次 */
      got_ad = 1;
    } else
      return -1; /* JournalEntry 内容里不认识的标签失败 */
  }
  if (rd.off != rd.n) return -1;
  return (got_t && got_form) ? 0 : -1;
}

/* 从 JournalEntry SEQUENCE 取第一条 0x80，当作 EntryID。条目必须带齐时间和内容。
   v/l 是 0x30 内容；id/idn 写出。 */
static int journal_entry_id(const uint8_t *v, size_t l, uint8_t id[8], size_t *idn) {
  IecRd one;
  uint8_t t2;
  const uint8_t *v2;
  size_t l2;
  int got_c = 0, got_app = 0;
  one.p = v;
  one.n = l;
  one.off = 0;
  if (iec_rd_tlv(&one, &t2, &v2, &l2) != 0) return -1;
  if (t2 != 0x80) return -2; /* 不是 JournalEntry，调用方再往里找 */
  if (l2 != 4 && l2 != 8) return -1; /* EntryID 只能 4 或 8 字节 */
  memcpy(id, v2, l2);
  if (idn) *idn = l2;
  while (iec_rd_tlv(&one, &t2, &v2, &l2) == 0) {
    if (t2 == 0xA2) {
      if (got_c) return -1; /* entryContent 只能出现一次 */
      if (journal_content_ok(v2, l2) != 0) return -1;
      got_c = 1;
    } else if (t2 & 0x20) {
      if (got_app) return -1; /* originatingApplication 只能出现一次 */
      got_app = 1;
    } else
      return -1; /* JournalEntry 里不认识的标签失败 */
  }
  if (one.off != one.n) return -1;
  return got_c ? 0 : -1;
}

/* 翻页用本页最后一条 JournalEntry 的 EntryID。occurrenceTime 也是 0x80，不能当标识。
   p 当前缓冲；n 长度；id/idn 写出最后一条。 */
static int last_journal_id(const uint8_t *p, size_t n, uint8_t id[8], size_t *idn) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x30) {
      uint8_t inner[8];
      size_t il = 0;
      int rc = journal_entry_id(v, l, inner, &il);
      if (rc == 0) {
        memcpy(id, inner, il);
        if (idn) *idn = il;
        got = 1;
        continue; /* 这一条的 occurrenceTime 不再当 EntryID */
      }
      if (rc == -1) return -1;
    }
    if (tag & 0x20) {
      uint8_t inner[8];
      size_t il = 0;
      if (last_journal_id(v, l, inner, &il) == 0) {
        memcpy(id, inner, il);
        if (idn) *idn = il;
        got = 1;
      }
    } else if (tag != 0x02 && tag != 0x80 && tag != 0x81 && tag != 0x83)
      return -1; /* 翻页取 EntryID 时除 invoke、时间和注解外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return got ? 0 : -1;
}

/* moreFollows 时 EntryID 必须推进，否则后面的条目会丢。
   more 还有后续；have 是否取到 EntryID；after/after_n 本页最后 ID；prev/prev_n 上一页。 */
static int journal_page_stall(int more, int have, const uint8_t *after, size_t after_n, uint8_t *prev, size_t *prev_n) {
  if (!more) return 0;
  if (!have || !after) return 0;
  if (*prev_n == after_n && after_n && memcmp(prev, after, after_n) == 0) return 1;
  memcpy(prev, after, after_n);
  *prev_n = after_n;
  return 0;
}

/* readJournal。journal 是日志名；buf 每行一条注解。会跟 moreFollows 翻页。
   client 客户端句柄；journal 日志名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_log_read(IecClient *client, const char *journal, char *buf, size_t cap) {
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
    if (have)
      iec_mms_journal_read_after_request(&req, client->invoke++, journal, after, after_n);
    else
      iec_mms_journal_read_request(&req, client->invoke++, journal);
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

/* QueryLog 的 Journal 变量。跟 moreFollows 翻页，把各条 MMS Data 拼进 dst。
   client 客户端句柄；journal 日志名；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_log_vars(IecClient *client, const char *journal, uint8_t *dst, size_t cap, size_t *out_len) {
  cli_lock((IecClient *)client);

  uint8_t after[8], prev[8];
  size_t after_n = 0, used = 0, prev_n = 0;
  int have = 0, pages = 0, more = 0;
  if (out_len) *out_len = 0;
  if (!client || !client->open || !journal || !dst || cap == 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!journal[0] || !iec_vis_charset_ok((const uint8_t *)journal, strlen(journal)))
  { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  do {
    IecBuf req;
    uint8_t resp[IEC_MMS_RX_CAP];
    size_t n = 0;
    int rc;
    memset(&req, 0, sizeof(req));
    if (have)
      iec_mms_journal_read_after_request(&req, client->invoke++, journal, after, after_n);
    else
      iec_mms_journal_read_request(&req, client->invoke++, journal);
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
    if (walk_jvars(resp, n, dst, cap, &used) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
    more = journal_more(resp, n);
    if (more < 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 日志 moreFollows 必须 1 字节 */
    have = last_journal_id(resp, n, after, &after_n) == 0;
    if (journal_page_stall(more, have, after, after_n, prev, &prev_n)) { cli_unlock((IecClient *)client); return IEC_ERR_STATE; }
    pages++;
  } while (more && have && pages < 4096);
  if (more) { cli_unlock((IecClient *)client); return IEC_ERR_STATE; }
  if (out_len) *out_len = used;
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* QueryLogAfter。entry/n 是起始 EntryID；buf 每行一条注解。
   client 客户端句柄；journal 日志名；entry EntryID；n 长度或个数；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_log_after(IecClient *client, const char *journal, const uint8_t *entry, size_t n, char *buf,
                         size_t cap) {
  cli_lock((IecClient *)client);

  uint8_t after[8], prev[8];
  size_t after_n = 0, prev_n = 0;
  int pages = 0, more = 0, have = 0;
  size_t used = 0;
  if (!client || !client->open || !journal || (!entry && n)) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!journal[0] || !iec_vis_charset_ok((const uint8_t *)journal, strlen(journal)))
  { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (n && n != 4 && n != 8) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* EntryID 只能 4 或 8 字节 */
  if (buf && cap) buf[0] = 0;
  if (entry && n) {
    if (n > sizeof(after)) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
    memcpy(after, entry, n);
    after_n = n;
    memcpy(prev, after, n);
    prev_n = n;
    have = 1;
  }
  do {
    IecBuf req;
    uint8_t resp[IEC_MMS_RX_CAP];
    size_t rn = 0;
    int rc;
    memset(&req, 0, sizeof(req));
    iec_mms_journal_read_after_request(&req, client->invoke++, journal, have ? after : NULL, have ? after_n : 0);
    rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &rn);
    iec_buf_free(&req);
    if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
    {
      int er = mms_resp_err(resp, rn);
      if (er != IEC_OK) { cli_unlock((IecClient *)client); return er; }
    }
    if (!ber_complete(resp, rn)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    if (confirmed_has_svc(resp, rn, IEC_MMS_READ_JOURNAL) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    if (journal_svc_ok(resp, rn) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 日志条目必须是 JournalEntry SEQUENCE */
    if (walk_ann(resp, rn, buf, cap, &used) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
    more = journal_more(resp, rn);
    if (more < 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 日志 moreFollows 必须 1 字节 */
    have = last_journal_id(resp, rn, after, &after_n) == 0;
    if (journal_page_stall(more, have, after, after_n, prev, &prev_n)) { cli_unlock((IecClient *)client); return IEC_ERR_STATE; }
    pages++;
  } while (more && have && pages < 4096);
  if (more) { cli_unlock((IecClient *)client); return IEC_ERR_STATE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* initializeJournal，清空日志。journal 是日志名。应答必须带删除条数。
   client 客户端句柄；journal 日志名。 */
int iec_client_log_clear(IecClient *client, const char *journal) {
  cli_lock((IecClient *)client);

  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  uint32_t vals[4];
  int nv = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !journal) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!journal[0] || !iec_vis_charset_ok((const uint8_t *)journal, strlen(journal)))
  { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  iec_mms_journal_init_request(&req, client->invoke++, journal);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) { cli_unlock((IecClient *)client); return er; }
  }
  if (!ber_complete(resp, n)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (confirmed_has_svc(resp, n, IEC_MMS_INIT_JOURNAL) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  {
    static const uint8_t ok[] = {0x80};
    const uint8_t *body = NULL;
    size_t body_n = 0;
    if (svc_tags_ok(resp, n, IEC_MMS_INIT_JOURNAL, ok, 1) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 只能带删除条数 */
    if (confirmed_svc_body(resp, n, IEC_MMS_INIT_JOURNAL, &body, &body_n) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    if (cli_count_tag(body, body_n, 0x80) != 1) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 删除条数必须出现一次 */
  }
  if (walk_ctx_uint(resp, n, vals, &nv, 4) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (nv != 1) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* initializeJournal 只能带一个删除条数 */
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 日志状态应答里找 1 字节 mmsDeletable(0x81)。高位服务标签要一直往里走。
   p 当前缓冲；n 长度；saw 见过则置 1。 */
static int walk_jstat_del(const uint8_t *p, size_t n, int *saw) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x81) {
      if (l != 1) return -1; /* mmsDeletable 必须 1 字节 BOOLEAN */
      if (saw && *saw) return -1; /* mmsDeletable 只能出现一次 */
      if (saw) *saw = 1;
    } else if (tag & 0x20) {
      if (walk_jstat_del(v, l, saw) != 0) return -1;
    } else if (tag != 0x02 && tag != 0x80)
      return -1; /* 日志状态应答里除 invoke 和条数外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* reportJournalStatus。journal 是日志名；entries 写出当前条数，可空。
   client 客户端句柄；journal 日志名；entries 条数，可空。 */
int iec_client_log_status(IecClient *client, const char *journal, uint32_t *entries) {
  cli_lock((IecClient *)client);

  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  uint32_t vals[4];
  int nv = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !journal) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!journal[0] || !iec_vis_charset_ok((const uint8_t *)journal, strlen(journal)))
  { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  iec_mms_journal_status_request(&req, client->invoke++, journal);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) { cli_unlock((IecClient *)client); return er; }
  }
  if (!ber_complete(resp, n)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  {
    uint32_t jsvc = IEC_MMS_REPORT_JOURNAL_STATUS;
    static const uint8_t ok[] = {0x80, 0x81};
    const uint8_t *body = NULL;
    size_t body_n = 0;
    if (confirmed_has_svc(resp, n, jsvc) != 0) {
      jsvc = IEC_MMS_REPORT_JOURNAL_STATUS_OLD; /* 旧栈把日志状态编成 66 */
      if (confirmed_has_svc(resp, n, jsvc) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    }
    if (svc_tags_ok(resp, n, jsvc, ok, 2) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 只能带条数和 mmsDeletable */
    if (confirmed_svc_body(resp, n, jsvc, &body, &body_n) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    if (cli_count_tag(body, body_n, 0x80) != 1 || cli_count_tag(body, body_n, 0x81) != 1)
  { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  }
  if (walk_ctx_uint(resp, n, vals, &nv, 4) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (nv != 1) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* currentEntries 只能带一个条数 */
  {
    int saw_del = 0;
    if (walk_jstat_del(resp, n, &saw_del) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    if (!saw_del) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* journal status 必须带 mmsDeletable */
  }
  if (entries) *entries = vals[0];
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* GetServerDirectory(LOG)。buf 每行一个日志名。
   client 客户端句柄；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_log_names(IecClient *client, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  { cli_unlock((IecClient *)client); return iec_client_directory(client, IEC_DIR_LOG, buf, cap); }
}

/* GetLogicalDeviceDirectory：从命名变量列表抽出逻辑节点名。
   client 客户端句柄；domain MMS 域名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_ln_dir(IecClient *client, const char *domain, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  char names[IEC_MMS_RX_CAP];
  size_t used = 0;
  const char *p;
  if (!client || !domain) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  names[0] = 0;
  if (iec_client_names(client, domain, names, sizeof(names)) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  if (buf && cap) buf[0] = 0;
  p = names;
  while (*p) {
    const char *nl = strchr(p, '\n');
    const char *dollar = strchr(p, '$');
    size_t ln;
    char one[IEC_MMS_ITEM_MAX];
    int seen = 0;
    const char *q;
    if (!nl) break;
    ln = dollar && dollar < nl ? (size_t)(dollar - p) : (size_t)(nl - p);
    if (ln >= sizeof(one)) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
    memcpy(one, p, ln);
    one[ln] = 0;
    if (buf && cap) {
      q = buf;
      while (*q) {
        const char *n2 = strchr(q, '\n');
        size_t w = n2 ? (size_t)(n2 - q) : strlen(q);
        if (w == ln && strncmp(q, one, ln) == 0) {
          seen = 1;
          break;
        }
        q = n2 ? n2 + 1 : q + w;
      }
      if (!seen) {
        if (used + ln + 2 >= cap) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
        memcpy(buf + used, one, ln);
        used += ln;
        buf[used++] = '\n';
        buf[used] = 0;
      }
    }
    p = nl + 1;
  }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 数据对象用的功能约束。新 FC 加到这张表。 */
static const int kDataFc[] = {IEC_FC_ST, IEC_FC_MX, IEC_FC_CF, IEC_FC_DC, IEC_FC_SG, IEC_FC_SE, IEC_FC_CO, IEC_FC_EX,
                              IEC_FC_SR, IEC_FC_OR, IEC_FC_BL, IEC_FC_SV, IEC_FC_XX, -1};

/* 控制块 / 数据集用 token。新 ACSI 类加一行。 */
static const struct {
  int acsi;
  int fc;
  const char *extra;
} kLnTok[] = {{IEC_LN_BRCB, IEC_FC_BR, NULL},
              {IEC_LN_URCB, IEC_FC_RP, NULL},
              {IEC_LN_LCB, IEC_FC_LG, NULL},
              {IEC_LN_SGCB, IEC_FC_SP, "SGCB"},
              {IEC_LN_GOCB, IEC_FC_GO, NULL},
              {IEC_LN_MSVCB, IEC_FC_MS, NULL},
              {IEC_LN_USVCB, IEC_FC_US, NULL}};

/* 名字是否属于该 LN 的指定 ACSI 类。
   line 一条 MMS 名；ln 逻辑节点名；acsi IEC_LN_*。 */
static int ln_keep(const char *line, const char *ln, int acsi) {
  int i;
  if (acsi == IEC_LN_DATASET) return 1;
  if (acsi == IEC_LN_LOG) return ln && strcmp(line, ln) == 0;
  if (acsi == IEC_LN_DATA) {
    for (i = 0; kDataFc[i] >= 0; i++)
      if (iec_item_has_fc(line, kDataFc[i])) {
        if (kDataFc[i] == IEC_FC_SP && strstr(line, "SGCB")) return 0;
        return 1;
      }
    return (iec_item_has_fc(line, IEC_FC_SP) && !strstr(line, "SGCB")) ? 1 : 0;
  }
  for (i = 0; i < (int)(sizeof(kLnTok) / sizeof(kLnTok[0])); i++)
    if (kLnTok[i].acsi == acsi) {
      /* GetLogicalNodeDirectory 只列 LN$FC$名，不列 $属性。 */
      if (iec_dollar_count(line) != 2) return 0;
      if (!iec_item_has_fc(line, kLnTok[i].fc)) return 0;
      if (kLnTok[i].extra) return strstr(line, kLnTok[i].extra) != NULL;
      return 1;
    }
  return 0;
}

/* 把 src 里符合条件的行抄到 dst。
   src 源文本；ln 逻辑节点名；acsi IEC_LN_*；dst 调用方缓冲；cap 缓冲容量。 */
static int copy_ln_lines(const char *src, const char *ln, int acsi, char *dst, size_t cap) {
  const char *p = src;
  size_t used = 0;
  size_t nln = ln ? strlen(ln) : 0;
  if (dst && cap) dst[0] = 0;
  while (p && *p) {
    const char *nl = strchr(p, '\n');
    size_t w = nl ? (size_t)(nl - p) : strlen(p);
    int keep = 0;
    char line[IEC_MMS_ITEM_MAX];
    if (w >= sizeof(line)) return IEC_ERR_ARG;
    memcpy(line, p, w);
    line[w] = 0;
    if (nln && (strncmp(line, ln, nln) != 0 || (line[nln] && line[nln] != '$' && line[nln] != 0)))
      keep = 0;
    else
      keep = ln_keep(line, ln, acsi);
    if (keep) {
      if (!dst || cap == 0 || used + w + 2 >= cap) return IEC_ERR_ARG;
      memcpy(dst + used, line, w);
      used += w;
      dst[used++] = '\n';
      dst[used] = 0;
    }
    p = nl ? nl + 1 : NULL;
  }
  return IEC_OK;
}

/* GetLogicalNodeDirectory。ln 是逻辑节点；acsi 见 IEC_LN_*。
   client 客户端句柄；domain MMS 域名；ln 逻辑节点名；acsi IEC_LN_*；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_ln_objects(IecClient *client, const char *domain, const char *ln, int acsi, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  char raw[IEC_MMS_RX_CAP];
  int rc;
  if (!client || !ln) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!ln[0] || !iec_vis_charset_ok((const uint8_t *)ln, strlen(ln)))
  { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; }
  raw[0] = 0;
    if (acsi == IEC_LN_DATASET)
    rc = iec_client_names_of(client, domain, IEC_NAME_DATASET, raw, sizeof(raw));
  else if (acsi == IEC_LN_LOG)
    rc = iec_client_names_of(client, NULL, IEC_NAME_LOG, raw, sizeof(raw));
  else
    rc = iec_client_names_of(client, domain, IEC_NAME_VAR, raw, sizeof(raw));
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  { cli_unlock((IecClient *)client); return copy_ln_lines(raw, ln, acsi, buf, cap); }
}

/* 列出该 LN 下各类控制块 MMS 名（目录）。当前值见 iec_client_all_cb_values。
   client 客户端句柄；domain MMS 域名；ln 逻辑节点名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_all_cb(IecClient *client, const char *domain, const char *ln, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  static const int kinds[] = {IEC_LN_BRCB, IEC_LN_URCB, IEC_LN_LCB, IEC_LN_SGCB, IEC_LN_GOCB, IEC_LN_MSVCB,
                              IEC_LN_USVCB};
  size_t used = 0;
  int i;
  if (!client || !ln) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (buf && cap) buf[0] = 0;
  for (i = 0; i < (int)(sizeof(kinds) / sizeof(kinds[0])); i++) {
    char part[IEC_MMS_RX_CAP];
    const char *p;
    part[0] = 0;
    {
      int lrc = iec_client_ln_objects(client, domain, ln, kinds[i], part, sizeof(part));
      if (lrc != IEC_OK) { cli_unlock((IecClient *)client); return lrc; }
    }
    p = part;
    while (*p) {
      const char *nl = strchr(p, '\n');
      size_t w = nl ? (size_t)(nl - p) : strlen(p);
      if (buf && cap) {
        if (used + w + 2 >= cap) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
        memcpy(buf + used, p, w);
        used += w;
        buf[used++] = '\n';
        buf[used] = 0;
      }
      if (!nl) break;
      p = nl + 1;
    }
  }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 7-2 GetAllCBValues：读每个控制块的使能/定值组当前值，MMS Data 依次排在 dst。
   client 客户端句柄；domain MMS 域名；ln 逻辑节点名；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_all_cb_values(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap,
                             size_t *out_len) {
  cli_lock((IecClient *)client);

  char names[IEC_MMS_RX_CAP];
  const char *p;
  size_t used = 0;
  if (out_len) *out_len = 0;
  if (!client || !ln) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  names[0] = 0;
  if (iec_client_all_cb(client, domain, ln, names, sizeof(names)) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  p = names;
  while (*p) {
    const char *nl = strchr(p, '\n');
    size_t w = nl ? (size_t)(nl - p) : strlen(p);
    char item[IEC_MMS_ITEM_MAX];
    char attr[IEC_MMS_ITEM_MAX + 24];
    uint8_t resp[IEC_MMS_RX_CAP];
    size_t n = 0, one = 0;
    uint8_t tmp[IEC_MMS_RX_CAP];
    if (w >= sizeof(item)) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
    memcpy(item, p, w);
    item[w] = 0;
    if (strstr(item, "$BR$") || strstr(item, "$RP$")) {
      if (cb_attr(attr, sizeof(attr), item, "RptEna") != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
    } else if (strstr(item, "$GO$")) {
      if (cb_attr(attr, sizeof(attr), item, "GoEna") != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
    } else if (strstr(item, "$MS$") || strstr(item, "$US$")) {
      if (cb_attr(attr, sizeof(attr), item, "SvEna") != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
    } else if (strstr(item, "$LG$")) {
      if (cb_attr(attr, sizeof(attr), item, "LogEna") != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
    } else if (strstr(item, "SGCB")) {
      if (cb_attr(attr, sizeof(attr), item, "ActSG") != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
    } else {
      if (!nl) break;
      p = nl + 1;
      continue;
    }
    {
      int rrc = submit_read(client, domain, attr, resp, sizeof(resp), &n);
      if (rrc != IEC_OK) { cli_unlock((IecClient *)client); return rrc; }
      rrc = take_read_list(resp, n, tmp, sizeof(tmp), &one);
      if (rrc != IEC_OK) { cli_unlock((IecClient *)client); return rrc; }
      if (!one) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
      if (!dst || used + one > cap) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
      memcpy(dst + used, tmp, one);
      used += one;
    }
    if (!nl) break;
    p = nl + 1;
  }
  if (out_len) *out_len = used;
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

