/* client.c：挂起请求、版本与连接关闭。 */
/* 在一段访问结果里找 0x80 DataAccessError。成功 Data 的原语标签不当失败码。 */
static int access_result_walk(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  if (!p || n == 0) return IEC_OK;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      uint32_t da = 0;
      if (iec_rd_uint(v, l, &da) != 0) return IEC_ERR_PARSE;
      return da_to_err(da);
    }
    if (tag & 0x20) {
      int er = access_result_walk(v, l);
      if (er != IEC_OK) return er;
    }
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读/写确认应答只在 Read/Write 服务体里找 DataAccessError，不把整帧第一个 0x80 当失败码。 */
static int access_result_err(const uint8_t *p, size_t n) {
  const uint8_t *body = NULL;
  size_t body_n = 0;
  if (!p || n == 0) return IEC_OK;
  if (confirmed_svc_body(p, n, IEC_MMS_READ, &body, &body_n) == 0) return access_result_walk(body, body_n);
  if (confirmed_svc_body(p, n, IEC_MMS_WRITE, &body, &body_n) == 0) return access_result_walk(body, body_n);
  return IEC_ERR_PARSE; /* 不是 Read/Write 确认应答 */
}

/* Reject 里取出 originalInvokeID。没有该字段时 *got 为 0。
   p/n Reject PDU；inv 写出；got 见过则置 1。 */
static int cli_reject_invoke(const uint8_t *p, size_t n, uint32_t *inv, int *got) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int saw_id = 0, saw_rsn = 0;
  if (got) *got = 0;
  if (!p || n < 2) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_REJECT) return -1;
  if (rd.off != rd.n) return -1;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80 || tag == 0x02) {
      if (saw_id) return -1; /* originalInvokeID 只能出现一次 */
      if (!inv || iec_rd_uint(v, l, inv) != 0) return -1;
      saw_id = 1;
    } else if (tag == 0x81 || (tag & 0xE0) == 0x80) {
      if (saw_rsn) return -1; /* rejectReason 只能出现一次 */
      saw_rsn = 1;
    } else
      return -1; /* Reject 里不认识的标签失败 */
  }
  if (rd.off != rd.n || !saw_rsn) return -1; /* Reject 必须带原因 */
  if (got) *got = saw_id;
  return 0;
}

/* 确认/Cancel 应答必须带回本次请求的 invokeID。Conclude 没有调用号，放过。
   req/rn 请求；resp/sn 应答。 */
static int cli_match_invoke(const uint8_t *req, size_t rn, const uint8_t *resp, size_t sn) {
  uint8_t rt = 0, st = 0;
  uint32_t ri = 0, si = 0;
  int got = 0;
  if (!req || rn < 2 || !resp || sn < 2) return 0;
  if (iec_mms_pdu_info(req, rn, &rt, &ri) != 0) return 0;
  if (rt != IEC_MMS_PDU_CONFIRMED_REQ && rt != IEC_MMS_PDU_CANCEL_REQ && rt != IEC_MMS_PDU_CANCEL_REQ_U) return 0;
  st = resp[0];
  if (st == IEC_MMS_PDU_REJECT) {
    if (cli_reject_invoke(resp, sn, &si, &got) != 0) return IEC_ERR_PARSE;
    if (got && si != ri) return IEC_ERR_PARSE; /* Reject 必须对上本次 invoke */
    return 0;
  }
  if (st != IEC_MMS_PDU_CONFIRMED_RESP && st != IEC_MMS_PDU_CONFIRMED_ERR && st != IEC_MMS_PDU_CANCEL_RESP &&
      st != IEC_MMS_PDU_CANCEL_RESP_U && st != IEC_MMS_PDU_CANCEL_ERR)
    return 0;
  if (iec_mms_pdu_info(resp, sn, NULL, &si) != 0) return IEC_ERR_PARSE;
  if (si != ri) return IEC_ERR_PARSE; /* 确认应答 invokeID 必须对上本次请求 */
  return 0;
}

/* 记下 post_read 发出的 invokeID。 */
static void cli_pend_add(IecClient *c, uint32_t inv) {
  if (!c || c->npend >= IEC_MMS_OUTSTANDING_MAX) return;
  c->pend[c->npend++] = inv;
}

/* wait_mms 的应答必须对上尚未完成的 post_read。对上则摘掉。 */
static int cli_pend_take(IecClient *c, uint32_t inv) {
  int i;
  if (!c) return -1;
  for (i = 0; i < c->npend; i++) {
    if (c->pend[i] == inv) {
      c->pend[i] = c->pend[c->npend - 1];
      c->npend--;
      return 0;
    }
  }
  return -1;
}

/* 确认错误或拒识。后面加 PDU 只改这里。
   resp 响应缓冲；n 长度或个数。 */
static int mms_resp_err(const uint8_t *resp, size_t n) {
  if (n > 0 && resp[0] == IEC_MMS_PDU_CONFIRMED_ERR) return confirmed_to_err(resp, n);
  if (n > 0 && resp[0] == IEC_MMS_PDU_REJECT) {
    uint32_t dummy = 0;
    int got = 0;
    if (!ber_complete(resp, n) || cli_reject_invoke(resp, n, &dummy, &got) != 0) return IEC_ERR_PARSE; /* Reject 后面不能剩半截，且必须带原因 */
    return IEC_ERR_REJECT;
  }
  if (n > 0 && resp[0] == IEC_MMS_PDU_CANCEL_ERR) {
    if (!ber_complete(resp, n)) return IEC_ERR_PARSE; /* Cancel-Error 后面不能剩半截 */
    return IEC_ERR_STATE;
  }
  return IEC_OK;
}

/* 跟 continueAfter 拉完 GetNameList。
   client 客户端句柄；domain MMS 域名；obj_class GetNameList 对象类；buf 多行名字缓冲；cap 容量；count 写出条数，可空。 */
static int pull_names(IecClient *client, const char *domain, int obj_class, char *buf, size_t cap, int *count);
/* 从读响应取出访问结果列表。
   p/n 响应；dst/cap 装 MMS Data；out_len 写出长度，可空。 */
static int take_read_list(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *out_len);
/* 访问结果条数必须等于 want；want 为 0 时至少一条。 */
static int take_read_list_n(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *out_len, int want);
/* 发出写请求，访问错误按失败返回。nwant 为 0 时至少一条结果。
   client 客户端句柄；req 已编码请求，用完释放；nwant 期望结果条数。 */
static int submit_write_n(IecClient *client, IecBuf *req, int nwant);
/* 发出写请求。单变量写的结果只能有一条。
   client 客户端句柄；req 已编码请求，用完释放。 */
static int submit_write(IecClient *client, IecBuf *req);

/* 域名和对象名不能空，且必须是 ISO 646 可打印。空指针算失败。 */
static int cli_obj_ok(const char *domain, const char *item) {
  if (!domain || !item || !domain[0] || !item[0]) return 0;
  return iec_vis_charset_ok((const uint8_t *)domain, strlen(domain)) &&
         iec_vis_charset_ok((const uint8_t *)item, strlen(item));
}



/* 收齐一条 COTP DT TSDU（可分段），写出里面的会话字节。
   c 本对象；ses/cap 会话缓冲；ses_n 写出长度。 */
static int cli_recv_ses(IecClient *c, uint8_t *ses, size_t cap, size_t *ses_n) {
  size_t used = 0;
  if (!c || !ses || !ses_n) return IEC_ERR_ARG;
  *ses_n = 0;
  if (c->nb && c->assembling && c->ses && c->ses_n) {
    if (c->ses_n > cap) return IEC_ERR_ARG;
    memcpy(ses, c->ses, c->ses_n);
    used = c->ses_n;
  }
  for (;;) {
    uint8_t buf[IEC_MMS_RX_CAP];
    size_t got = 0;
    const uint8_t *user = NULL;
    size_t un = 0;
    int eot = 0;
    int rr = cli_recv(c, buf, sizeof(buf), &got);
    if (rr == 1) {
      if (c->nb) {
        if (!c->ses) {
          c->ses = (uint8_t *)malloc(IEC_MMS_RX_CAP);
          if (!c->ses) return IEC_ERR_NOMEM;
        }
        if (used) {
          memcpy(c->ses, ses, used);
          c->ses_n = used;
          c->assembling = 1;
        }
      }
      return IEC_ERR_TIMEOUT; /* 非阻塞半截 TPKT，下一轮再收 */
    }
    if (rr != 0) return IEC_ERR_IO;
    if (got >= 6 && buf[5] == IEC_COTP_DR) {
      iec_client_close(c);
      if (iec_osi_dr_ok(buf + 4, got - 4) != 0) return IEC_ERR_PARSE; /* COTP 断开 LI 必须刚好覆盖本 TPDU */
      return IEC_ERR_IO; /* 对端 COTP 断开 */
    }
    if (got < 7 || iec_cotp_dt_split(buf + 4, got - 4, &user, &un, &eot) != 0) return IEC_ERR_PARSE;
    if (used + un > cap) return IEC_ERR_ARG;
    if (un) memcpy(ses + used, user, un);
    used += un;
    if (c->nb) {
      c->assembling = eot ? 0 : 1;
      c->ses_n = eot ? 0 : used;
    }
    if (eot) break;
  }
  *ses_n = used;
  return IEC_OK;
}

/* 读一个 TPKT，抽出里面的 MMS。
   c 本对象；resp 响应缓冲；cap 缓冲容量；resp_len 响应长度，可空。 */
static int pull_mms(IecClient *c, uint8_t *resp, size_t cap, size_t *resp_len) {
  uint8_t ses[IEC_MMS_RX_CAP];
  size_t ses_n = 0;
  int si = 0;
  const uint8_t *user = NULL;
  size_t user_len = 0;
  const uint8_t *out = NULL;
  size_t out_len = 0;
  if (c && c->held && c->held_n) {
    if (c->held_n > cap) return IEC_ERR_ARG;
    memcpy(resp, c->held, c->held_n);
    if (resp_len) *resp_len = c->held_n;
    free(c->held);
    c->held = NULL;
    c->held_n = 0;
    return IEC_OK;
  }
  {
    int rc = cli_recv_ses(c, ses, sizeof(ses), &ses_n);
    if (rc != IEC_OK) {
      if (rc != IEC_ERR_TIMEOUT) set_err(c, rc == IEC_ERR_IO ? "recv failed" : "cotp dt failed");
      return rc;
    }
  }
  if (iec_osi_parse_spdu(ses, ses_n, &si, &user, &user_len) != 0) {
    set_err(c, "session parse failed");
    return IEC_ERR_PARSE;
  }
  if (si == IEC_SES_ABORT || si == IEC_SES_REFUSE) {
    set_err(c, "association aborted");
    iec_client_close(c);
    return IEC_ERR_IO; /* 关联后对端 Abort/Refuse 必须断开 */
  }
  if (!user || si != 1) {
    set_err(c, "session parse failed");
    return IEC_ERR_PARSE; /* 关联后只能收会话数据传送 SI=1 */
  }
  if (iec_osi_extract_mms_data(user, user_len, &out, &out_len) != 0) {
    set_err(c, "mms extract failed");
    return IEC_ERR_PARSE; /* 关联后数据传送必须是上下文 3 的一条 MMS */
  }
  if (out_len > cap) return IEC_ERR_ARG;
  if (c->max_pdu && out_len > c->max_pdu) {
    set_err(c, "mms pdu too large");
    return IEC_ERR_PARSE; /* 对端超过协商 PDU */
  }
  memcpy(resp, out, out_len);
  if (resp_len) *resp_len = out_len;
  return IEC_OK;
}

/* 客户端当文件服务端时，用 ConfirmedError 回文件类错误，不断开本端正在等的请求。 */
static int cli_file_err(IecBuf *ans, uint32_t invoke, uint32_t code) {
  return iec_mms_confirmed_error(ans, invoke, IEC_MMS_ERR_FILE, code);
}

/* 句柄编号回绕后跳过 0 和仍打开的号。 */
static int cli_frsm_id_busy(const IecClient *c, int32_t id) {
  int i;
  if (!c || !id) return 1;
  for (i = 0; i < c->nfrsm; i++)
    if (c->frsm[i].id == id) return 1;
  return 0;
}

/* 对端 FileOpen/Read/Close：本客户端当文件服务端。
   c；req/n 确认请求；ans 确认响应。能处理返回 0。 */
static int client_file_answer(IecClient *c, const uint8_t *req, size_t n, IecBuf *ans) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t invoke = 0, svc = 0;
  const uint8_t *body;
  size_t body_n;
  rd.p = req;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_CONFIRMED_REQ) return -1;
  if (rd.off != rd.n) return -1;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_ASN_INTEGER) return -1;
  if (iec_rd_uint(v, l, &invoke) != 0) return -1;
  if (iec_rd_svc(&rd, &svc, &body, &body_n) != 0) return -1;
  if (rd.off != rd.n) return -1;
  if (svc == IEC_MMS_FILE_OPEN) {
    char name[IEC_MMS_ITEM_MAX];
    int idx = -1;
    uint32_t pos = 0;
    IecRd fr;
    uint8_t ft;
    const uint8_t *fv;
    size_t fl;
    name[0] = 0;
    {
      static const uint8_t ok[] = {0xA0, 0x81};
      if (cli_tags_only(body, body_n, ok, 2) != 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX); /* FileOpen 只能带文件名和起始位置 */
      if (cli_count_tag(body, body_n, 0xA0) != 1) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX); /* 文件名只能出现一次 */
      if (cli_count_tag(body, body_n, 0x81) > 1) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX); /* initialPosition 只能出现一次 */
    }
    if (iec_mms_take_filename(body, body_n, name, sizeof(name)) != 0 || !name[0])
      return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX);
    fr.p = body;
    fr.n = body_n;
    fr.off = 0;
    while (iec_rd_tlv(&fr, &ft, &fv, &fl) == 0) {
      if (ft == 0x81 && iec_rd_uint(fv, fl, &pos) != 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX);
    }
    if (fr.off != fr.n) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX);
    idx = iec_blob_index(c->files, c->nfile, name);
    if (idx < 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_NON_EXISTENT);
    if (pos > c->files[idx].len) return cli_file_err(ans, invoke, IEC_MMS_FILE_POSITION); /* 起始位置不能超过文件长度 */
    {
      int slot = -1, i, try;
      IecFrsm *p;
      for (i = 0; i < c->nfrsm; i++)
        if (c->frsm[i].id == 0) {
          slot = i;
          break;
        }
      if (slot < 0) {
        if (c->nfrsm >= IEC_FRSM_MAX)
          return iec_mms_confirmed_error(ans, invoke, IEC_MMS_ERR_RESOURCE, IEC_MMS_RES_CAPABILITY);
        p = (IecFrsm *)realloc(c->frsm, (size_t)(c->nfrsm + 1) * sizeof(IecFrsm));
        if (!p) return iec_mms_confirmed_error(ans, invoke, IEC_MMS_ERR_RESOURCE, IEC_MMS_RES_MEMORY);
        c->frsm = p;
        slot = c->nfrsm++;
        memset(&c->frsm[slot], 0, sizeof(IecFrsm));
      }
      c->frsm_seq = c->frsm_seq ? c->frsm_seq + 1 : 1;
      for (try = 0; try < IEC_FRSM_MAX + 2; try++) {
        if (!cli_frsm_id_busy(c, c->frsm_seq)) break;
        c->frsm_seq++;
        if (!c->frsm_seq) c->frsm_seq = 1;
      }
      c->frsm[slot].id = c->frsm_seq;
      c->frsm[slot].idx = idx;
      c->frsm[slot].off = pos;
      iec_mms_file_open_resp(ans, invoke, c->frsm[slot].id, c->files[idx].len);
    }
    return 0;
  }
  if (svc == IEC_MMS_FILE_READ) {
    int32_t frsm = 0;
    size_t take;
    int more;
    IecBlob *f;
    int slot = -1, i;
    if (cli_frsm_id(body, body_n, &frsm) != 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX); /* FileRead 必须是带 INTEGER 标签的 frsmID */
    for (i = 0; i < c->nfrsm; i++)
      if (c->frsm[i].id == frsm) slot = i;
    if (slot < 0 || c->frsm[slot].idx < 0 || c->frsm[slot].idx >= c->nfile)
      return cli_file_err(ans, invoke, IEC_MMS_FILE_POSITION);
    f = &c->files[c->frsm[slot].idx];
    take = iec_file_next_chunk_n(f->len, c->frsm[slot].off, iec_cli_file_chunk_of(c), &more);
    iec_mms_file_read_resp(ans, invoke, f->data + c->frsm[slot].off, take, more);
    c->frsm[slot].off += take;
    return 0;
  }
  if (svc == IEC_MMS_FILE_CLOSE) {
    int32_t frsm = 0;
    int i, slot = -1;
    if (cli_frsm_id(body, body_n, &frsm) != 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX); /* FileClose 必须是带 INTEGER 标签的 frsmID */
    for (i = 0; i < c->nfrsm; i++)
      if (c->frsm[i].id == frsm) slot = i;
    if (slot < 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_POSITION); /* 未打开的句柄不能关 */
    c->frsm[slot].id = 0;
    iec_mms_confirmed_high_ok(ans, invoke, IEC_MMS_FILE_CLOSE);
    return 0;
  }
  return -1;
}

/* 对端来拉文件时先回 FileOpen/Read/Close，再继续等本端真正要的 PDU。
   c；resp/cap/resp_len 刚收到的 MMS，若是确认请求会改成下一条。 */
static int cli_serve_file_reqs(IecClient *c, uint8_t *resp, size_t cap, size_t *resp_len) {
  while (resp && resp_len && *resp_len > 0 && resp[0] == IEC_MMS_PDU_CONFIRMED_REQ) {
    IecBuf ans, dt;
    int rc;
    memset(&ans, 0, sizeof(ans));
    if (client_file_answer(c, resp, *resp_len, &ans) != 0) {
      iec_buf_free(&ans);
      return IEC_ERR_PARSE;
    }
    if (c->max_pdu && ans.len > c->max_pdu) {
      iec_buf_free(&ans);
      set_err(c, "mms pdu too large");
      return IEC_ERR_ARG;
    }
    memset(&dt, 0, sizeof(dt));
    iec_osi_data(&dt, ans.data, ans.len);
    iec_buf_free(&ans);
    if (cli_send(c, dt.data, dt.len) != 0) {
      iec_buf_free(&dt);
      return IEC_ERR_IO;
    }
    iec_buf_free(&dt);
    rc = pull_mms(c, resp, cap, resp_len);
    if (rc != IEC_OK) return rc;
  }
  return IEC_OK;
}

/* InformationReport 且变量表名在前，才是报告；变量表在前的是 LastApplError / CommandTermination。
   p/n 未确认 PDU。 */
static int cli_is_report_pdu(const uint8_t *p, size_t n) {
  IecRd rd, in;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  uint8_t first = 0;
  if (!p || n < 2 || p[0] != 0xA3) return 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0xA3 || rd.off != rd.n) return 0;
  in.p = v;
  in.n = l;
  in.off = 0;
  if (iec_rd_tlv(&in, &tag, &v, &l) != 0 || tag != 0xA0) return 0;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &t2, &v2, &l2) == 0) {
    if (!first) first = t2;
  }
  return first == 0xA1;
}

/* 丢掉尚未读走的报告。
   c 客户端。 */
static void cli_rpt_clear(IecClient *c) {
  int i;
  if (!c) return;
  for (i = 0; i < c->nrpt; i++) {
    free(c->rpt[i]);
    c->rpt[i] = NULL;
    c->rpt_n[i] = 0;
  }
  c->nrpt = 0;
}

/* 确认请求期间收到的 0xA3：报告进队列，控制通知进 note。
   c 客户端；p/n 未确认 PDU。 */
static int cli_stash_a3(IecClient *c, const uint8_t *p, size_t n) {
  uint8_t *cp;
  if (!c || !p || !n) return -1;
  if (!cli_is_report_pdu(p, n)) {
    c->note_len = n < sizeof(c->note) ? n : sizeof(c->note);
    memcpy(c->note, p, c->note_len);
    return 0;
  }
  if (c->nrpt >= 32) { /* 队列满时丢掉最旧一条，避免确认读写被报告堵住 */
    free(c->rpt[0]);
    memmove(&c->rpt[0], &c->rpt[1], (size_t)(c->nrpt - 1) * sizeof(c->rpt[0]));
    memmove(&c->rpt_n[0], &c->rpt_n[1], (size_t)(c->nrpt - 1) * sizeof(c->rpt_n[0]));
    c->nrpt--;
  }
  cp = (uint8_t *)malloc(n);
  if (!cp) return -1;
  memcpy(cp, p, n);
  c->rpt[c->nrpt] = cp;
  c->rpt_n[c->nrpt] = n;
  c->nrpt++;
  return 0;
}

/* 发出一条 MMS 并取回响应里的 MMS。
   c 本对象；mms MMS PDU；n 长度或个数；resp 响应缓冲；cap 缓冲容量；resp_len 响应长度，可空。 */
static int roundtrip(IecClient *c, const uint8_t *mms, size_t n, uint8_t *resp, size_t cap, size_t *resp_len) {
  IecBuf dt;
  int rc;
  if (c && c->max_pdu && n > c->max_pdu) {
    set_err(c, "mms pdu too large");
    return IEC_ERR_ARG; /* 本端请求也不能超过协商 PDU */
  }
  memset(&dt, 0, sizeof(dt));
  iec_osi_data(&dt, mms, n);
  if (cli_send(c, dt.data, dt.len) != 0) {
    iec_buf_free(&dt);
    set_err(c, "send failed");
    return IEC_ERR_IO;
  }
  iec_buf_free(&dt);
  rc = pull_mms(c, resp, cap, resp_len);
  if (rc != IEC_OK) return rc;
  rc = cli_serve_file_reqs(c, resp, cap, resp_len);
  if (rc != IEC_OK) return rc;
  /* 控制失败：LastApplError 在确认响应前面。增强成功：CommandTermination 在写响应后面。
     报告 InformationReport 不能塞进 note，否则随后的确认读会把它吃掉。 */
  {
    int saw_a3 = 0;
    while (resp && resp_len && *resp_len > 0 && resp[0] == 0xA3) {
      saw_a3 = 1;
      if (cli_stash_a3(c, resp, *resp_len) != 0) return IEC_ERR_NOMEM;
      {
        int rc = pull_mms(c, resp, cap, resp_len);
        if (rc != IEC_OK) return rc;
        rc = cli_serve_file_reqs(c, resp, cap, resp_len); /* LastApplError 后面也可能夹着 FileOpen */
        if (rc != IEC_OK) return rc;
      }
    }
    if (!saw_a3) {
    int want_term = 0;
    size_t k;
    c->note_len = 0;
    for (k = 0; mms && k + 4 < n; k++)
      if (mms[k] == '$' && mms[k + 1] == 'C' && mms[k + 2] == 'O' && mms[k + 3] == '$') {
        want_term = 1;
        break;
      }
    if (want_term && resp && resp_len && *resp_len > 0 && resp[0] == IEC_MMS_PDU_CONFIRMED_RESP &&
        c->fd != IEC_SOCK_NONE) {
      fd_set r;
      struct timeval tv;
      int ready;
      FD_ZERO(&r);
      FD_SET(OSFD(c->fd), &r);
      tv.tv_sec = 0;
      tv.tv_usec = 50000; /* 等服务端把 CommandTermination 紧跟写响应发出 */
      ready = select((int)c->fd + 1, &r, NULL, NULL, &tv);
      if (ready > 0 && FD_ISSET(OSFD(c->fd), &r)) {
        uint8_t extra[IEC_MMS_RX_CAP];
        size_t en = 0;
        if (pull_mms(c, extra, sizeof(extra), &en) == IEC_OK && en > 0) {
          if (cli_serve_file_reqs(c, extra, sizeof(extra), &en) != 0) return IEC_ERR_PARSE;
          if (en > 0 && extra[0] == 0xA3) {
            if (cli_stash_a3(c, extra, en) != 0) return IEC_ERR_NOMEM;
          }
        }
      }
    }
    }
  }
  {
    int ir = cli_match_invoke(mms, n, resp, (resp && resp_len) ? *resp_len : 0);
    if (ir != IEC_OK) {
      set_err(c, "mms invoke mismatch");
      return ir;
    }
  }
  if (resp && resp_len && *resp_len > 0 && resp[0] == 0xA4) {
    set_err(c, "mms reject");
    return IEC_ERR_REJECT;
  }
  return IEC_OK;
}

/* 创建客户端。 */
IecClient *iec_client_create(void) {
  IecClient *c;
  if (iec_port_wsa() != 0) return NULL;
  c = (IecClient *)calloc(1, sizeof(IecClient));
  if (!c) return NULL;
  c->fd = IEC_SOCK_NONE;
  c->invoke = 1;
  c->ka_idle = IEC_KA_IDLE;
  c->ka_intvl = IEC_KA_INTVL;
  c->ka_cnt = IEC_KA_CNT;
  iec_osi_addr_default(&c->osi);
  c->edition = IEC_EDITION_LATEST; /* 无对端信息时用最新档；Ed1 装置须显式 set_edition */
  c->lock = iec_lock_new();
  if (!c->lock) {
    free(c);
    return NULL;
  }
  return c;
}

/* 对端版本档。缺省最新档 Ed2.2。compat(0) 仍表示可选属性能读就读。
   client 客户端；edition IEC_EDITION_*。 */
int iec_client_set_edition(IecClient *client, int edition) {
  cli_lock((IecClient *)client);

  if (!client) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (edition != IEC_EDITION_UNKNOWN && edition != IEC_EDITION_1 && edition != IEC_EDITION_2 &&
      edition != IEC_EDITION_2_1 && edition != IEC_EDITION_2_2)
    { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  client->edition = edition;
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 主站按短名指定对端档；连 Ed1 装置必须调这个。 */
int iec_client_set_edition_name(IecClient *client, const char *name) {
  cli_lock((IecClient *)client);

  int ed;
  if (!client || !name) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  ed = iec_edition_from_name(name);
  if (ed < 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  client->edition = ed;
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 读当前客户端会话的通讯档数值。 */
int iec_client_edition(const IecClient *client) {
  cli_lock((IecClient *)client);

  { cli_unlock((IecClient *)client); return client ? client->edition : 0; }
}

/* 读当前客户端会话的通讯档短名。 */
const char *iec_client_edition_name(const IecClient *client) {
  cli_lock((IecClient *)client);

  { cli_unlock((IecClient *)client); return iec_edition_name(client ? client->edition : 0); }
}

/* 对端版本档是否具备 feat。compat（0）视为全开。 */
int iec_client_edition_has(const IecClient *client, int feat) {
  cli_lock((IecClient *)client);

  int ed = client ? client->edition : 0;
  if (ed == IEC_EDITION_UNKNOWN) { cli_unlock((IecClient *)client); return 1; }
  { cli_unlock((IecClient *)client); return iec_edition_has(ed, feat); }
}

/* 关闭连接，不释放客户端对象。
   client 客户端句柄。 */
void iec_client_close(IecClient *client) {
  cli_lock((IecClient *)client);

  if (!client) { cli_unlock((IecClient *)client); return; }
  iec_cli_file_rem_drop(client);
  iec_tls_free(client->tls);
  client->tls = NULL;
  iec_sock_close(client->fd);
  client->fd = IEC_SOCK_NONE;
  client->open = 0;
  client->npend = 0;
  client->inflight = 0;
  client->rx_n = 0;
  client->ses_n = 0;
  client->assembling = 0;
  free(client->rx);
  free(client->ses);
  free(client->held);
  client->rx = NULL;
  client->ses = NULL;
  client->held = NULL;
  client->held_n = 0;
  cli_rpt_clear(client);
  {
    int i;
    for (i = 0; i < client->nfrsm; i++) client->frsm[i].id = 0; /* 关联断了关掉对端来拉的文件句柄 */
  }
  cli_unlock((IecClient *)client);
}

/* 关闭并释放客户端。
   client 客户端句柄。 */
void iec_client_destroy(IecClient *client) {
  int i;
  if (!client) return;
  cli_lock(client);
  iec_client_close(client);
  iec_cli_file_chunk_drop(client);
  for (i = 0; i < client->nfile; i++) {
    free(client->files[i].name);
    free(client->files[i].data);
  }
  free(client->files);
  free(client->frsm);
  iec_acse_cli_drop(client);
  free(client->viscap);
  client->viscap = NULL;
  cli_unlock(client);
  iec_lock_free(client->lock);
  free(client);
}

