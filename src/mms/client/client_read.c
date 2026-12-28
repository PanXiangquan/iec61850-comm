/* client.c：连接参数与读接口。 */
/* ACSE 口令，写入随后 AARQ。空串表示不认证。
   client 客户端句柄；password 口令，可空。 */
int iec_client_set_password(IecClient *client, const char *password) {
  if (!client) return IEC_ERR_ARG;
  if (password && password[0] && !iec_vis_charset_ok((const uint8_t *)password, strlen(password)))
    return IEC_ERR_ARG; /* ACSE 口令只能 ISO 646 可打印 */
  if (iec_copy_str_fit(client->osi.password, sizeof(client->osi.password), password ? password : "") != 0)
    return IEC_ERR_ARG;
  return IEC_OK;
}

/* 8-1 OSI 选择子。空指针这一项不改。ae_qual 小于 0 表示不发。
   client 客户端；tsel/ssel/psel 十六进制；ap_title 如 1,3,9999,23。 */
int iec_client_set_osi(IecClient *client, const char *tsel, const char *ssel, const char *psel, const char *ap_title,
                       int ae_qual) {
  if (!client) return IEC_ERR_ARG;
  return iec_osi_addr_set(&client->osi, tsel, ssel, psel, ap_title, ae_qual) == 0 ? IEC_OK : IEC_ERR;
}

/* TCP 保活。idle_s 为 0 关闭。已连接则立刻套到套接字上。
   client 客户端；idle_s 空闲秒；interval_s 间隔秒；cnt 探测次数。 */
int iec_client_set_keepalive(IecClient *client, int idle_s, int interval_s, int cnt) {
  if (!client) return IEC_ERR_ARG;
  client->ka_idle = idle_s;
  client->ka_intvl = interval_s;
  client->ka_cnt = cnt;
  if (client->fd != IEC_SOCK_NONE) iec_sock_tune(client->fd, idle_s, interval_s, cnt);
  return IEC_OK;
}

/* 客户端侧文件副本，供对端 ObtainFile 来拉。同名覆盖。
   client 客户端；name 文件名；data/len 内容。 */
int iec_client_file_add(IecClient *client, const char *name, const void *data, size_t len) {
  char *nm;
  int idx;
  if (!client || !name) return IEC_ERR_ARG;
  if (!name[0] || !iec_vis_charset_ok((const uint8_t *)name, strlen(name)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  idx = iec_blob_index(client->files, client->nfile, name);
  if (idx >= 0) return iec_blob_add(&client->files, &client->nfile, client->files[idx].name, data, len);
  nm = (char *)malloc(strlen(name) + 1);
  if (!nm) return IEC_ERR_NOMEM;
  memcpy(nm, name, strlen(name) + 1);
  {
    int rc = iec_blob_add(&client->files, &client->nfile, nm, data, len);
    if (rc != IEC_OK) {
      free(nm);
      return rc;
    }
  }
  return IEC_OK;
}

/* 最近一次错误文本。 */
const char *iec_client_last_error(const IecClient *client) {
  return client ? client->err : "";
}
/* TCP 连上后做 COTP CR 和 MMS Initiate。
   client 客户端句柄；host 只用于日志。 */
static int client_cotp_mms(IecClient *client, const char *host, uint16_t port) {
  IecBuf cr, assoc;
  uint8_t buf[IEC_MMS_RX_CAP];
  size_t got = 0;
  memset(&cr, 0, sizeof(cr));
  iec_osi_cr_build(&cr, 0, 1, &client->osi);
  if (cli_send(client, cr.data, cr.len) != 0) {
    iec_buf_free(&cr);
    set_err(client, "cotp cr send failed");
    return IEC_ERR_IO;
  }
  iec_buf_free(&cr);
  if (cli_recv(client, buf, sizeof(buf), &got) != 0 || got < 7 || iec_osi_cc_ok(buf + 4, got - 4) != 0) {
    set_err(client, "cotp accept failed");
    return IEC_ERR_IO; /* COTP 连接确认 LI 必须刚好覆盖本 TPDU */
  }
  if ((((uint16_t)buf[6] << 8) | buf[7]) != 1) {
    set_err(client, "cotp dst-ref mismatch");
    return IEC_ERR_PARSE; /* CC 目的引用必须对上本端源引用 1 */
  }
  if (iec_osi_cotp_tsel_ok(buf + 4, got - 4, &client->osi) != 0) {
    set_err(client, "cotp tsel mismatch");
    return IEC_ERR_PARSE; /* 连接确认的被叫 TSEL 必须与本端选择子一致 */
  }
  memset(&assoc, 0, sizeof(assoc));
  if (iec_acse_prepare_cli(client) != 0) {
    set_err(client, "acse cert sign failed");
    return IEC_ERR;
  }
  if (iec_osi_associate_request_addr(&assoc, &client->osi) != 0) {
    set_err(client, "associate encode failed");
    return IEC_ERR;
  }
  if (cli_send(client, assoc.data, assoc.len) != 0) {
    iec_buf_free(&assoc);
    return IEC_ERR_IO;
  }
  iec_buf_free(&assoc);
  {
    int si = 0;
    const uint8_t *user = NULL;
    size_t user_len = 0;
    const uint8_t *mms = NULL;
    size_t mms_len = 0;
    uint32_t pdu = 65000, calling = 5, called = 5;
    uint8_t ses[IEC_MMS_RX_CAP];
    size_t ses_n = 0;
    int srcv = cli_recv_ses(client, ses, sizeof(ses), &ses_n);
    if (srcv != IEC_OK || iec_osi_parse_spdu(ses, ses_n, &si, &user, &user_len) != 0) {
      set_err(client, "associate parse failed");
      return srcv == IEC_ERR_IO ? IEC_ERR_IO : IEC_ERR_PARSE;
    }
    if (si == IEC_SES_ABORT || si == IEC_SES_REFUSE) {
      set_err(client, "associate refused");
      return IEC_ERR_REJECT;
    }
    if (si != IEC_SES_AC) {
      set_err(client, "associate parse failed");
      return IEC_ERR_PARSE; /* 关联应答必须是 ACCEPT SPDU */
    }
    if (iec_osi_ses_cn_ok(ses, ses_n) != 0) {
      set_err(client, "session accept params");
      return IEC_ERR_PARSE; /* ACCEPT 必须带会话版本和用户需求 */
    }
    if (iec_osi_ses_ssel_ok(ses, ses_n, &client->osi) != 0) {
      set_err(client, "session ssel mismatch");
      return IEC_ERR_PARSE; /* 关联应答的被叫 SSEL 必须与本端选择子一致 */
    }
    if (!user || iec_osi_cp_ok(user, user_len) != 0) {
      set_err(client, "associate parse failed");
      return IEC_ERR_PARSE; /* 关联应答用户数据必须是表示层 CPA */
    }
    if (iec_osi_cp_psel_ok(user, user_len, &client->osi) != 0) {
      set_err(client, "presentation psel mismatch");
      return IEC_ERR_PARSE; /* 关联应答的被叫 PSEL 必须与本端选择子一致 */
    }
    if (!user || iec_osi_aare_ok(user, user_len) != 0) {
      set_err(client, "associate refused");
      return IEC_ERR_REJECT; /* AARE result 必须是接受 */
    }
    if (iec_acse_check_aare(client, user, user_len) != 0) {
      set_err(client, "acse cert rejected");
      return IEC_ERR_REJECT; /* 62351-4 对端证书、时间或签名不对 */
    }
    if (!user || iec_osi_extract_mms_assoc(user, user_len, &mms, &mms_len) != 0 || !mms || mms_len < 1 ||
        mms[0] != IEC_MMS_PDU_INITIATE_RESP ||
        iec_mms_initiate_params(mms, mms_len, &pdu, &calling, &called) != 0) {
      set_err(client, "associate parse failed");
      return IEC_ERR_PARSE; /* 关联应答里必须是 Initiate-Response */
    }
    client->max_pdu = pdu ? pdu : 65000;
    client->outstanding = calling ? calling : IEC_MMS_OUTSTANDING_MAX;
    (void)called;
  }
  client->open = 1;
  client->invoke = 0;
  client->inflight = 0;
  client->npend = 0;
  client->err[0] = 0;
  IEC_INFO("associated %s:%u pdu=%u outstanding=%u", host ? host : "", (unsigned)port, client->max_pdu,
           client->outstanding);
  return IEC_OK;
}

/* 打开 TCP（IPv4 或 IPv6）并设超时、keepalive。use_tls 非 0 时立刻握手。
   client 客户端；host 地址或主机名；port 端口；timeout_ms 超时；use_tls 是否 TLS；ca_file 信任锚。 */
static int client_tcp(IecClient *client, const char *host, uint16_t port, int timeout_ms, int use_tls,
                      const char *ca_file) {
  int rc;
  iec_client_close(client);
  rc = iec_sock_connect_host(host, port, timeout_ms, &client->fd);
  if (rc == -2) {
    set_err(client, "bad host");
    return IEC_ERR_ARG;
  }
  if (rc != 0) {
    set_err(client, "connect failed");
    return IEC_ERR_IO;
  }
  iec_sock_tune(client->fd, client->ka_idle, client->ka_intvl, client->ka_cnt);
  if (use_tls) {
    if (!iec_tls_supported()) {
      set_err(client, "tls not in this build");
      return IEC_ERR_STATE;
    }
    client->tls = iec_tls_client_cert(client->fd, host, ca_file, client->tls_cert, client->tls_key);
    if (!client->tls) {
      set_err(client, "tls handshake failed");
      return IEC_ERR_IO;
    }
  }
  return IEC_OK;
}

/* 完成 TCP、COTP 和 MMS 关联。timeout_ms 用作收发超时。
   client 客户端句柄；host IPv4/IPv6/主机名；port 端口；timeout_ms 超时毫秒。 */
int iec_client_connect(IecClient *client, const char *host, uint16_t port, int timeout_ms) {
  int rc;
  if (!client) return IEC_FAIL(IEC_ERR_ARG, "client is null");
  rc = client_tcp(client, host, port, timeout_ms, 0, NULL);
  if (rc != IEC_OK) return rc;
  return client_cotp_mms(client, host, port);
}

/* 客户端证书。随后 connect_tls 会送给对端。Windows 上路径不存在时自签。
   client；cert_file PEM 证书；key_file PEM 私钥。 */
int iec_client_set_tls(IecClient *client, const char *cert_file, const char *key_file) {
  if (!client || !cert_file || !key_file) return IEC_ERR_ARG;
#if defined(_WIN32) || defined(IEC_HAS_OPENSSL)
  if (iec_copy_str_fit(client->tls_cert, sizeof(client->tls_cert), cert_file) != 0) return IEC_ERR_ARG;
  if (iec_copy_str_fit(client->tls_key, sizeof(client->tls_key), key_file) != 0) return IEC_ERR_ARG;
  return IEC_OK;
#else
  return IEC_ERR_STATE;
#endif
}

/* 先 TLS（62351-3）再 COTP/MMS。ca_file 为 PEM 信任锚，Windows 上可空。
   client 客户端；host 地址；port 常见 3782；timeout_ms 收发超时；ca_file 证书。 */
int iec_client_connect_tls(IecClient *client, const char *host, uint16_t port, int timeout_ms, const char *ca_file) {
  int rc;
  if (!client) return IEC_FAIL(IEC_ERR_ARG, "client is null");
  rc = client_tcp(client, host, port, timeout_ms, 1, ca_file);
  if (rc != IEC_OK) return rc;
  return client_cotp_mms(client, host, port);
}

/* 读一条信息报告。超时沿用 connect 时设置的接收超时。
   client 客户端句柄；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_read_report(IecClient *client, uint8_t *dst, size_t cap, size_t *out_len) {
  int rc;
  if (!client || !client->open || !dst) return IEC_ERR_ARG;
  if (client->nrpt > 0) { /* 确认读写期间已经收到的报告先交出去 */
    size_t n = client->rpt_n[0];
    int i;
    if (n > cap) return IEC_ERR_ARG;
    memcpy(dst, client->rpt[0], n);
    free(client->rpt[0]);
    for (i = 1; i < client->nrpt; i++) {
      client->rpt[i - 1] = client->rpt[i];
      client->rpt_n[i - 1] = client->rpt_n[i];
    }
    client->nrpt--;
    client->rpt[client->nrpt] = NULL;
    client->rpt_n[client->nrpt] = 0;
    if (out_len) *out_len = n;
  } else {
    rc = pull_mms(client, dst, cap, out_len);
    if (rc != IEC_OK) return rc;
    rc = cli_serve_file_reqs(client, dst, cap, out_len); /* 等报告时对端也可能来拉文件 */
    if (rc != IEC_OK) return rc;
  }
  if (!out_len || *out_len < 2 || dst[0] != 0xA3 || !ber_complete(dst, *out_len)) {
    set_err(client, "not an information report");
    return IEC_ERR_PARSE;
  }
  {
    IecRd rd;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    rd.p = dst;
    rd.n = *out_len;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0xA3) return IEC_ERR_PARSE;
    if (rd.off != rd.n) return IEC_ERR_PARSE;
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0xA0) {
      set_err(client, "not an information report");
      return IEC_ERR_PARSE; /* Unconfirmed Service 必须是 InformationReport [0] */
    }
    if (rd.off != rd.n) return IEC_ERR_PARSE; /* InformationReport 后面不能剩半截 */
    {
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      int nA0 = 0, nA1 = 0;
      uint8_t first = 0;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
        if (!first) first = t2;
        if (t2 == 0xA1) {
          if (nA1) return IEC_ERR_PARSE; /* 变量表名只能出现一次 */
          nA1++;
        } else if (t2 == 0xA0) {
          if (nA0 >= 2) return IEC_ERR_PARSE;
          nA0++;
        } else
          return IEC_ERR_PARSE; /* InformationReport 只能带变量说明和访问结果 */
      }
      if (in.off != in.n) return IEC_ERR_PARSE;
      /* 报告是 listName+结果；LastApplError / CommandTermination 是变量表+结果。 */
      if (!((nA1 == 1 && nA0 == 1 && first == 0xA1) || (nA1 == 0 && nA0 == 2 && first == 0xA0))) {
        set_err(client, "not an information report");
        return IEC_ERR_PARSE;
      }
    }
  }
  return IEC_OK;
}

/* 读一条信息报告并按 OptFlds 拆开。out/data 均可空。
   client 客户端；out 报告头；data/cap 成员 Data；data_len 写出长度。 */
int iec_client_parse_report(IecClient *client, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len) {
  uint8_t buf[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!client) return IEC_ERR_ARG;
  rc = iec_client_read_report(client, buf, sizeof(buf), &n);
  if (rc != IEC_OK) return rc;
  return iec_report_parse(buf, n, out, data, cap, data_len);
}

/* 发出读请求，响应留给各个解码函数。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；resp 响应缓冲；cap 缓冲容量；n 长度或个数。 */
static int submit_read(IecClient *client, const char *domain, const char *item, uint8_t *resp, size_t cap, size_t *n) {
  IecBuf req;
  int rc;
  if (!client || !client->open) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item))
    return IEC_ERR_TYPE; /* 域名和对象名不能空，且只能 ISO 646 可打印 */
  memset(&req, 0, sizeof(req));
  iec_mms_read_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, cap, n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  rc = mms_resp_err(resp, n ? *n : 0);
  if (rc != IEC_OK) return rc;
  if (!n || !ber_complete(resp, *n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, *n, IEC_MMS_READ) != 0) return IEC_ERR_PARSE; /* 读应答服务号必须是 Read */
  if (read_svc_ok(resp, *n) != 0) return IEC_ERR_PARSE; /* 读应答服务体只能带访问结果列表 */
  rc = access_result_err(resp, *n);
  if (rc != IEC_OK) return rc;
  return take_read_list_n(resp, *n, NULL, 0, NULL, 1); /* 单变量读只能有一条结果 */
}

/* 关联协商的 PDU 上限。 */
uint32_t iec_client_max_pdu(const IecClient *client) {
  return client ? client->max_pdu : 0;
}
/* 最近一次已发出确认请求的 invokeID。尚未发过则为 0。 */
uint32_t iec_client_last_invoke(const IecClient *client) {
  return client && client->invoke ? client->invoke - 1 : 0;
}

/* 发出一条 MMS，不收响应。占用 outstanding。
   c 客户端；mms/n 已编码 PDU。 */
static int push_mms(IecClient *c, const uint8_t *mms, size_t n) {
  IecBuf dt;
  if (c && c->max_pdu && n > c->max_pdu) {
    set_err(c, "mms pdu too large");
    return IEC_ERR_ARG;
  }
  memset(&dt, 0, sizeof(dt));
  iec_osi_data(&dt, mms, n);
  if (cli_send(c, dt.data, dt.len) != 0) {
    iec_buf_free(&dt);
    set_err(c, "send failed");
    return IEC_ERR_IO;
  }
  iec_buf_free(&dt);
  return IEC_OK;
}

/* 发出读请求但不收。随后用 iec_client_wait_mms 取响应。
   client 客户端；domain MMS 域名；item MMS 对象名。 */
int iec_client_post_read(IecClient *client, const char *domain, const char *item) {
  IecBuf req;
  int rc;
  if (!client || !client->open) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item))
    return IEC_ERR_TYPE; /* 域名和对象名不能空，且只能 ISO 646 可打印 */
  if (client->outstanding && client->inflight >= client->outstanding) return IEC_ERR_STATE;
  memset(&req, 0, sizeof(req));
  iec_mms_read_request(&req, client->invoke++, domain, item);
  rc = push_mms(client, req.data, req.len);
  iec_buf_free(&req);
  if (rc == IEC_OK) {
    client->inflight++;
    cli_pend_add(client, client->invoke - 1); /* 应答必须对上这次 invoke */
  }
  return rc;
}

/* 收取一条 MMS PDU。配合 post_read。
   client 客户端；resp/cap 缓冲；out_len 实际长度，可空。 */
int iec_client_wait_mms(IecClient *client, uint8_t *resp, size_t cap, size_t *out_len) {
  int rc;
  if (!client || !client->open || !resp) return IEC_ERR_ARG;
  rc = pull_mms(client, resp, cap, out_len);
  if (client->inflight) client->inflight--;
  if (rc != IEC_OK) return rc;
  rc = cli_serve_file_reqs(client, resp, cap, out_len); /* post_read 等待时对端也可能来拉文件 */
  if (rc != IEC_OK) return rc;
  if (out_len && *out_len > 0 && (resp[0] == IEC_MMS_PDU_CONFIRMED_RESP || resp[0] == IEC_MMS_PDU_CONFIRMED_ERR)) {
    uint32_t got = 0;
    if (iec_mms_pdu_info(resp, *out_len, NULL, &got) != 0 || cli_pend_take(client, got) != 0)
      return IEC_ERR_PARSE; /* post_read 应答 invokeID 必须对上尚未完成的请求 */
  } else if (out_len && *out_len > 0 && resp[0] == IEC_MMS_PDU_REJECT) {
    uint32_t got = 0;
    int saw = 0;
    if (cli_reject_invoke(resp, *out_len, &got, &saw) != 0) return IEC_ERR_PARSE;
    if (saw && cli_pend_take(client, got) != 0) return IEC_ERR_PARSE; /* Reject 必须对上尚未完成的 post_read */
  }
  rc = mms_resp_err(resp, out_len ? *out_len : 0);
  if (rc != IEC_OK) return rc;
  if (!out_len || !ber_complete(resp, *out_len)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, *out_len, IEC_MMS_READ) != 0) return IEC_ERR_PARSE; /* post_read 的应答必须是 Read */
  if (read_svc_ok(resp, *out_len) != 0) return IEC_ERR_PARSE; /* 读应答服务体只能带访问结果列表 */
  rc = access_result_err(resp, *out_len);
  if (rc != IEC_OK) return rc;
  return take_read_list_n(resp, *out_len, NULL, 0, NULL, 1);
}

/* 取消指定 invoke 的未完成确认请求。已完成则 Cancel-Error。
   client 客户端；invoke 要取消的调用号。 */
int iec_client_cancel_invoke(IecClient *client, uint32_t invoke) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) return IEC_FAIL(IEC_ERR_ARG, "not associated");
  iec_mms_cancel_request(&req, invoke);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  if (n == 0 || !ber_complete(resp, n)) return IEC_ERR_PARSE; /* 没有 Cancel-Response 不能当成功 */
  if (resp[0] == IEC_MMS_PDU_CANCEL_RESP || resp[0] == IEC_MMS_PDU_CANCEL_RESP_U) {
    uint32_t got = 0;
    if (iec_mms_pdu_info(resp, n, NULL, &got) != 0) return IEC_ERR_PARSE;
    if (got != invoke) return IEC_ERR_PARSE; /* Cancel-Response 必须带回被取消的 invoke */
    if (client->inflight) client->inflight--;
    return IEC_OK;
  }
  if (resp[0] == IEC_MMS_PDU_CANCEL_ERR) {
    uint32_t got = 0;
    if (iec_mms_pdu_info(resp, n, NULL, &got) != 0) return IEC_ERR_PARSE;
    if (got != invoke) return IEC_ERR_PARSE; /* Cancel-Error 必须带回同一 invoke */
    return IEC_ERR_STATE;
  }
  return IEC_ERR;
}

/* 关联协商的未完成确认请求上限。 */
uint32_t iec_client_outstanding(const IecClient *client) {
  return client ? client->outstanding : 0;
}
/* 一次读多个变量。dst 装访问结果列表。
   client 客户端句柄；domain MMS 域名；items MMS 名数组；nitem 变量个数；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_read_n(IecClient *client, const char *domain, const char *const *items, int nitem, uint8_t *dst,
                      size_t cap, size_t *out_len) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !items || nitem < 1 || !dst) return IEC_ERR_ARG;
  if (!domain || !domain[0] || !iec_vis_charset_ok((const uint8_t *)domain, strlen(domain))) return IEC_ERR_TYPE;
  {
    int k;
    for (k = 0; k < nitem; k++)
      if (!items[k] || !items[k][0] || !iec_vis_charset_ok((const uint8_t *)items[k], strlen(items[k])))
        return IEC_ERR_TYPE;
  }
  iec_mms_read_request_n(&req, client->invoke++, domain, items, nitem);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  rc = mms_resp_err(resp, n);
  if (rc != IEC_OK) return rc;
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_READ) != 0) return IEC_ERR_PARSE;
  if (read_svc_ok(resp, n) != 0) return IEC_ERR_PARSE; /* 读应答服务体只能带访问结果列表 */
  return take_read_list_n(resp, n, dst, cap, out_len, nitem);
}

/* 一次写多个变量。
   client 客户端句柄；domain MMS 域名；items MMS 名数组；nitem 变量个数；values MMS Data 拼接；len 字节长度。 */
int iec_client_write_n(IecClient *client, const char *domain, const char *const *items, int nitem,
                       const uint8_t *values, size_t len) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !items || nitem < 1 || !values) return IEC_ERR_ARG;
  if (!domain || !domain[0] || !iec_vis_charset_ok((const uint8_t *)domain, strlen(domain))) return IEC_ERR_TYPE;
  {
    int k;
    for (k = 0; k < nitem; k++)
      if (!items[k] || !items[k][0] || !iec_vis_charset_ok((const uint8_t *)items[k], strlen(items[k])))
        return IEC_ERR_TYPE;
  }
  {
    int nt = 0;
    if (count_data_tlvs(values, len, &nt) != 0 || nt != nitem) return IEC_ERR_PARSE; /* 写入 Data 必须刚好 nitem 条 MMS Data */
  }
  iec_mms_write_data_n(&req, client->invoke++, domain, items, nitem, values, len);
  return submit_write_n(client, &req, nitem);
}

/* 用 AlternateAccess 读数组元素或结构成员。index<0 表示不选下标；comp 空表示不选成员。
   client；domain；item 如 GGIO1$MX$AnIn2$cVal；index；comp；dst；cap；out_len。 */
int iec_client_read_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp,
                        uint8_t *dst, size_t cap, size_t *out_len) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !domain || !item || !dst) return IEC_ERR_ARG;
  if (index < 0 && (!comp || !comp[0])) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  if (comp && comp[0] && !iec_vis_charset_ok((const uint8_t *)comp, strlen(comp)))
    return IEC_ERR_TYPE; /* 成员名只能 ISO 646 可打印 */
  iec_mms_read_request_alt(&req, client->invoke++, domain, item, index, comp);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  rc = mms_resp_err(resp, n);
  if (rc != IEC_OK) return rc;
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_READ) != 0) return IEC_ERR_PARSE;
  if (read_svc_ok(resp, n) != 0) return IEC_ERR_PARSE; /* 读应答服务体只能带访问结果列表 */
  return take_read_list_n(resp, n, dst, cap, out_len, 1);
}

/* 用 AlternateAccess 写数组元素或结构成员。val 是一条 MMS Data。 */
int iec_client_write_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp,
                         const uint8_t *val, size_t n) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !domain || !item || !val || n < 1) return IEC_ERR_ARG;
  if (index < 0 && (!comp || !comp[0])) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  if (comp && comp[0] && !iec_vis_charset_ok((const uint8_t *)comp, strlen(comp)))
    return IEC_ERR_TYPE; /* 成员名只能 ISO 646 可打印 */
  {
    int nt = 0;
    if (count_data_tlvs(val, n, &nt) != 0 || nt != 1) return IEC_ERR_PARSE; /* 写入必须刚好一条 MMS Data */
  }
  iec_mms_write_request_alt(&req, client->invoke++, domain, item, index, comp, val, n);
  return submit_write(client, &req);
}

/* 读布尔。domain 是 MMS 域名，item 是 LN$FC$…，value 写出结果。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_read_bool(IecClient *client, const char *domain, const char *item, int *value) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_bool(resp, n, value) != 0) {
    set_err(client, "bool decode failed");
    return IEC_ERR_PARSE;
  }
  return IEC_OK;
}

/* 发出写请求。访问错误按失败返回。nwant 为 0 时至少一条结果。
   client 客户端句柄；req 请求缓冲，用完释放；nwant 期望结果条数。 */
static int submit_write_n(IecClient *client, IecBuf *req, int nwant) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc, nres = 0;
  if (!client || !client->open) {
    iec_buf_free(req);
    return IEC_ERR_ARG;
  }
  rc = roundtrip(client, req->data, req->len, resp, sizeof(resp), &n);
  iec_buf_free(req);
  if (rc != IEC_OK) return rc;
  rc = mms_resp_err(resp, n);
  if (rc != IEC_OK) return rc;
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_WRITE) != 0) return IEC_ERR_PARSE; /* 写应答服务号必须是 Write */
  if (write_svc_ok(resp, n) != 0) return IEC_ERR_PARSE; /* 写应答服务体只能带写结果 */
  {
    int da = access_result_err(resp, n);
    if (da != IEC_OK) {
      set_err(client, "write rejected");
      return da;
    }
  }
  if (iec_mms_write_ok(resp, n, &nres) != 0) {
    set_err(client, "write rejected");
    return IEC_ERR;
  }
  if (nwant > 0 && nres != nwant) return IEC_ERR_PARSE; /* 写结果条数必须对上请求 */
  return IEC_OK;
}

/* 发出写请求。单变量写的结果只能有一条。
   client 客户端句柄；req 已编码请求，用完释放。 */
static int submit_write(IecClient *client, IecBuf *req) {
  return submit_write_n(client, req, 1);
}

/* 写布尔。value 是要写入的值。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_write_bool(IecClient *client, const char *domain, const char *item, int value) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_bool_request(&req, client->invoke++, domain, item, value);
  return submit_write(client, &req);
}

/* 读浮点。value 写出结果。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_read_float(IecClient *client, const char *domain, const char *item, float *value) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_float(resp, n, value) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读 FLOAT64。32 位浮点叶子会提升成 double。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写出。 */
int iec_client_read_double(IecClient *client, const char *domain, const char *item, double *value) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_double(resp, n, value) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读无符号整数。value 写出结果。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_read_uint(IecClient *client, const char *domain, const char *item, uint32_t *value) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_uint(resp, n, value) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读位串。bit0 是报文里的第一位；bits 写出结果。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；bits 位串。 */
int iec_client_read_bitstr(IecClient *client, const char *domain, const char *item, uint32_t *bits) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!bits) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_bitstr(resp, n, bits) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读任意长度 MMS 位串。dst/cap 装字节；bit_len 写出位数。dst 可空，只问位数。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；dst 调用方缓冲；cap 缓冲容量；bit_len 位数。 */
int iec_client_read_bitstr_bytes(IecClient *client, const char *domain, const char *item, uint8_t *dst,
                                 size_t cap, int *bit_len) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_bitstr_bytes(resp, n, dst, cap, bit_len) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读可见字符串。dst/cap 是调用方缓冲区。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；dst 调用方缓冲；cap 缓冲容量。 */
int iec_client_read_vis(IecClient *client, const char *domain, const char *item, char *dst, size_t cap) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!dst || cap == 0) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_vis(resp, n, dst, cap) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

