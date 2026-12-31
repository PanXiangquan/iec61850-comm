/* mms.c：识别、文件删除获取、日志与类型。 */
/* Identify 响应。
   invoke invokeID；resp 响应缓冲。 */
static int handle_identify(IecModel *model, uint32_t invoke, IecBuf *resp) {
  size_t pdu, svc;
  char revbuf[272];
  const char *vendor = (model && model->vendor[0]) ? model->vendor : "iec61850";
  const char *mdl = (model && model->ident_mdl[0]) ? model->ident_mdl : "libiec61850";
  const char *base = (model && model->revision[0]) ? model->revision : iec_version();
  const char *edname = iec_edition_name(model ? iec_model_edition(model) : 0);
  const char *rev;
  int rn;
  if (edname && edname[0] && !strstr(base, edname))
    rn = snprintf(revbuf, sizeof(revbuf), "%s/%s", base, edname);
  else
    rn = snprintf(revbuf, sizeof(revbuf), "%s", base);
  if (rn < 0 || (size_t)rn >= sizeof(revbuf))
    return confirmed_cls(resp, invoke, IEC_MMS_ERR_RESOURCE, IEC_MMS_RES_MEMORY);
  rev = revbuf;
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_buf_open(resp, 0xA2);
  iec_buf_vis(resp, 0x80, vendor);
  iec_buf_vis(resp, 0x81, mdl);
  iec_buf_vis(resp, 0x82, rev);
  iec_buf_close(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

/* fileDelete。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_file_delete(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp) {
  char name[IEC_MMS_ITEM_MAX];
  {
    static const uint8_t ok[] = {0x30, 0xA0, IEC_ASN_GRAPHIC, IEC_ASN_VISIBLE};
    int nf;
    if (mms_tags_only(body, n, ok, 4) != 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
    nf = mms_count_tag(body, n, 0x30) + mms_count_tag(body, n, 0xA0) + mms_count_tag(body, n, IEC_ASN_GRAPHIC) +
         mms_count_tag(body, n, IEC_ASN_VISIBLE);
    if (nf != 1) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX); /* 文件名只能出现一次。本库客户端用 0x30 */
  }
  if (iec_mms_take_filename(body, n, name, sizeof(name)) != 0 || !name[0])
    return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX); /* 文件名不能空 */
  {
    int rc = iec_file_delete(model, name);
    if (rc != IEC_OK) return confirmed_file_rc(resp, invoke, rc);
  }
  return iec_mms_confirmed_high_ok(resp, invoke, IEC_MMS_FILE_DELETE);
}

static int obtain_begin(IecModel *model, uint32_t invoke, const char *from, const char *to, IecBuf *resp,
                        uint32_t client_id);

/* ObtainFile：源已在本进程则复制；否则向客户端发 FileOpen。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_file_obtain(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp,
                              uint32_t client_id) {
  char from[IEC_MMS_ITEM_MAX], to[IEC_MMS_ITEM_MAX];
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  from[0] = to[0] = 0;
  {
    static const uint8_t ok[] = {0xA0, 0xA1};
    if (mms_tags_only(body, n, ok, 2) != 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
    if (mms_count_tag(body, n, 0xA0) != 1 || mms_count_tag(body, n, 0xA1) != 1)
      return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX); /* 源和目标文件名各只能出现一次 */
  }
  rd.p = body;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA0) {
      if (iec_mms_take_filename(v, l, from, sizeof(from)) != 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
    } else if (tag == 0xA1) {
      if (iec_mms_take_filename(v, l, to, sizeof(to)) != 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
    }
  }
  if (rd.off != rd.n) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
  if (!from[0] || !to[0]) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
  if (model->obtain_phase) {
    if (iec_obtain_q_push(model, client_id, invoke, from, to) == 0) return 0; /* 排队：本轮不回，等当前拉取结束 */
    return confirmed_file(resp, invoke, IEC_MMS_FILE_DENIED); /* 同一时刻只拉一份 */
  }
  return obtain_begin(model, invoke, from, to, resp, client_id);
}

/* 开始一次 ObtainFile：本地有源则复制，否则向该连接发 FileOpen。
   model；invoke；from/to 文件名；resp；client_id。 */
static int obtain_begin(IecModel *model, uint32_t invoke, const char *from, const char *to, IecBuf *resp,
                        uint32_t client_id) {
  const uint8_t *data = NULL;
  size_t len = 0;
  if (iec_file_index(model, to) >= 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_DUPLICATE);
  if (iec_file_get(model, from, &data, &len) == IEC_OK) {
    int rc = iec_file_add(model, to, data, len);
    return rc == IEC_OK ? iec_mms_confirmed_high_ok(resp, invoke, IEC_MMS_OBTAIN_FILE)
                        : confirmed_file_rc(resp, invoke, rc);
  }
  /* 8-1 SetFile：服务端对客户端 FileOpen 拉源文件。called outstanding 至少为 1。 */
  if (iec_mms_called_get(client_id) < 1) return confirmed_file(resp, invoke, IEC_MMS_FILE_DENIED);
  if (iec_copy_str_fit(model->obtain_src, sizeof(model->obtain_src), from) != 0)
    return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
  if (iec_copy_str_fit(model->obtain_dst, sizeof(model->obtain_dst), to) != 0)
    return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
  model->obtain_invoke = invoke;
  model->obtain_n = 0;
  free(model->obtain_buf);
  model->obtain_buf = NULL;
  model->obtain_cap = 0;
  model->obtain_req_inv = model->frsm_seq ? model->frsm_seq + 1 : 1;
  model->frsm_seq = (int)model->obtain_req_inv;
  model->obtain_phase = 2;
  model->obtain_owner = client_id;
  iec_mms_file_open_request(resp, model->obtain_req_inv, from);
  return 0;
}

/* 当前拉取空闲时取出下一条排队 ObtainFile，写出应发给 owner 的应答或 FileOpen。
   没有排队返回 0；写出一条返回 1。 */
int iec_obtain_flush_one(IecModel *model, uint32_t *owner, IecBuf *resp) {
  uint32_t inv = 0, who = 0;
  char src[IEC_MMS_ITEM_MAX], dst[IEC_MMS_ITEM_MAX];
  if (!model || model->obtain_phase || !owner || !resp) return 0;
  if (iec_obtain_q_take(model, &who, &inv, src, dst) != 0) return 0;
  *owner = who;
  obtain_begin(model, inv, src, dst, resp, who);
  return 1;
}

/* ObtainFile 拉文件时，FileOpen 应答必须带 frsmID 和 sizeOfFile。
   p 当前缓冲；n 长度；frsm/sz 写出；got_frsm/got_sz 见过则置 1。 */
static int obtain_open_ids(const uint8_t *p, size_t n, int32_t *frsm, uint32_t *sz, int *got_frsm, int *got_sz) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80 || tag == 0x02) {
      if (got_frsm && !*got_frsm) {
        if (iec_rd_int(v, l, frsm) != 0) return -1;
        *got_frsm = 1;
      } else if (got_sz && !*got_sz) {
        if (iec_rd_uint(v, l, sz) != 0) return -1;
        *got_sz = 1;
      } else
        return -1; /* FileOpen 只能有 frsmID 和 sizeOfFile */
    } else if (tag & 0x20) {
      if (obtain_open_ids(v, l, frsm, sz, got_frsm, got_sz) != 0) return -1;
    } else if (tag == 0x81) {
      if (l < 14) return -1; /* lastModified 必须是 GeneralizedTime */
    } else
      return -1; /* FileOpen 应答里不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* 处理客户端对 FileOpen/Read/Close 的确认响应，继续拉文件。
   model；req 整条 MMS；req_len；resp 下一条要发的 PDU。 */
static int handle_obtain_resp(IecModel *model, const uint8_t *req, size_t req_len, IecBuf *resp, uint32_t client_id) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t invoke = 0;
  const uint8_t *body;
  size_t body_n;
  uint32_t svc = 0;
  if (!model || model->obtain_phase < 2 || model->obtain_owner != client_id) return -1;
  rd.p = req;
  rd.n = req_len;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) return obtain_fail(model, resp);
  if (rd.off != rd.n) return obtain_fail(model, resp);
  if (tag == IEC_MMS_PDU_CONFIRMED_ERR) {
    uint32_t inv = model->obtain_invoke;
    obtain_idle(model);
    return confirmed_file(resp, inv, IEC_MMS_FILE_NON_EXISTENT);
  }
  if (tag != IEC_MMS_PDU_CONFIRMED_RESP) return obtain_fail(model, resp);
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x02) return obtain_fail(model, resp);
  if (iec_rd_uint(v, l, &invoke) != 0) return obtain_fail(model, resp);
  if (invoke != model->obtain_req_inv) return obtain_fail(model, resp);
  if (iec_rd_svc(&rd, &svc, &body, &body_n) != 0) return obtain_fail(model, resp);
  if (rd.off != rd.n) return obtain_fail(model, resp); /* 确认响应服务后面不能剩半截 */
  if (model->obtain_phase == 2 && svc == 72) {
    int32_t frsm = 0;
    uint32_t sz = 0;
    int got_frsm = 0, got_sz = 0;
    {
      static const uint8_t ok[] = {0x80, 0xA1};
      if (mms_tags_only(body, body_n, ok, 2) != 0) return obtain_fail(model, resp); /* FileOpen 应答只能带 frsmID 和文件属性 */
      if (mms_count_tag(body, body_n, 0x80) != 1 || mms_count_tag(body, body_n, 0xA1) != 1)
        return obtain_fail(model, resp); /* frsmID 和 FileAttributes 各必须一次 */
    }
    if (obtain_open_ids(body, body_n, &frsm, &sz, &got_frsm, &got_sz) != 0) return obtain_fail(model, resp);
    if (!got_frsm || !got_sz) return obtain_fail(model, resp); /* FileOpen 应答必须带 frsmID 和 sizeOfFile */
    if (sz > IEC_FILE_BYTES_MAX) {
      uint32_t inv = model->obtain_invoke;
      obtain_idle(model);
      return confirmed_file(resp, inv, IEC_MMS_FILE_NO_SPACE); /* 声明长度超过本库上限 */
    }
    {
      IecRd attr;
      uint8_t ta;
      const uint8_t *va;
      size_t la;
      int saw_attr = 0;
      attr.p = body;
      attr.n = body_n;
      attr.off = 0;
      while (iec_rd_tlv(&attr, &ta, &va, &la) == 0) {
        if (ta == 0xA1) {
          IecRd fa;
          uint8_t tf;
          const uint8_t *vf;
          size_t lf;
          int got_sz = 0;
          saw_attr = 1; /* FileAttributes */
          fa.p = va;
          fa.n = la;
          fa.off = 0;
          while (iec_rd_tlv(&fa, &tf, &vf, &lf) == 0) {
            if (tf == 0x80) {
              uint32_t u = 0;
              if (got_sz) return obtain_fail(model, resp);
              if (iec_rd_uint(vf, lf, &u) != 0) return obtain_fail(model, resp);
              got_sz = 1;
            } else if (tf == 0x81) {
              if (lf < 14) return obtain_fail(model, resp); /* lastModified 必须是 GeneralizedTime */
            } else
              return obtain_fail(model, resp); /* FileAttributes 只能带 size 和 lastModified */
          }
          if (fa.off != fa.n || !got_sz) return obtain_fail(model, resp); /* FileAttributes 必须带 sizeOfFile */
        }
      }
      if (attr.off != attr.n || !saw_attr) return obtain_fail(model, resp); /* FileOpen 应答必须带 FileAttributes */
    }
    (void)sz;
    model->obtain_frsm = frsm;
    model->obtain_phase = 3;
    model->obtain_req_inv++;
    iec_mms_file_read_request(resp, model->obtain_req_inv, frsm);
    return 0;
  }
  if (model->obtain_phase == 3 && svc == 73) {
    int more = 0;
    int saw_more = 0;
    size_t before = model->obtain_n;
    IecRd in;
    {
      static const uint8_t ok[] = {0x80, 0x81};
      if (mms_tags_only(body, body_n, ok, 2) != 0) {
        obtain_idle(model);
        return confirmed_file(resp, model->obtain_invoke, IEC_MMS_FILE_SYNTAX); /* FileRead 应答只能带 fileData 和 moreFollows */
      }
      if (mms_count_tag(body, body_n, 0x80) != 1 || mms_count_tag(body, body_n, 0x81) > 1) {
        obtain_idle(model);
        return confirmed_file(resp, model->obtain_invoke, IEC_MMS_FILE_SYNTAX); /* fileData 必须一次，moreFollows 最多一次 */
      }
    }
    in.p = body;
    in.n = body_n;
    in.off = 0;
    while (iec_rd_tlv(&in, &tag, &v, &l) == 0) {
      if (tag == 0x80) {
        uint8_t *p;
        if (model->obtain_n != before) {
          obtain_idle(model);
          return confirmed_file(resp, model->obtain_invoke, IEC_MMS_FILE_SYNTAX); /* fileData 只能出现一次 */
        }
        if (!l) continue; /* 空块表示读完 */
        if (l > IEC_FILE_BYTES_MAX - model->obtain_n) {
          obtain_idle(model);
          return confirmed_file(resp, model->obtain_invoke, IEC_MMS_FILE_NO_SPACE); /* ObtainFile 内容超过上限 */
        }
        p = (uint8_t *)realloc(model->obtain_buf, model->obtain_n + l);
        if (!p) {
          obtain_idle(model);
          return confirmed_file(resp, model->obtain_invoke, IEC_MMS_FILE_NO_SPACE);
        }
        model->obtain_buf = p;
        memcpy(p + model->obtain_n, v, l);
        model->obtain_n += l;
      } else if (tag == 0x81) {
        if (l != 1) {
          obtain_idle(model);
          return confirmed_file(resp, model->obtain_invoke, IEC_MMS_FILE_SYNTAX); /* moreFollows 必须 1 字节 */
        }
        if (saw_more) {
          obtain_idle(model);
          return confirmed_file(resp, model->obtain_invoke, IEC_MMS_FILE_SYNTAX); /* moreFollows 只能出现一次 */
        }
        more = v[0] ? 1 : 0;
        saw_more = 1;
      }
    }
    if (in.off != in.n) {
      obtain_idle(model);
      return confirmed_file(resp, model->obtain_invoke, IEC_MMS_FILE_SYNTAX);
    }
    if (!saw_more) more = 1; /* ISO FileRead-Response.moreFollows 缺省 TRUE */
    if (more && model->obtain_n == before) more = 0; /* 空块不能一直翻页 */
    model->obtain_req_inv++;
    if (more) {
      iec_mms_file_read_request(resp, model->obtain_req_inv, model->obtain_frsm);
      return 0;
    }
    model->obtain_phase = 4;
    iec_mms_file_close_request(resp, model->obtain_req_inv, model->obtain_frsm);
    return 0;
  }
  if (model->obtain_phase == 4 && svc == 74) {
    int rc;
    uint32_t inv;
    if (body_n) return obtain_fail(model, resp); /* FileClose 应答应为空 */
    rc = iec_file_add(model, model->obtain_dst, model->obtain_buf, model->obtain_n);
    inv = model->obtain_invoke;
    obtain_idle(model);
    if (rc != IEC_OK) return confirmed_file_rc(resp, inv, rc);
    return iec_mms_confirmed_high_ok(resp, inv, IEC_MMS_OBTAIN_FILE);
  }
  {
    uint32_t inv = model->obtain_invoke;
    obtain_idle(model);
    return confirmed_file(resp, inv, IEC_MMS_FILE_NON_EXISTENT);
  }
}

/* fileDirectory。指定文件名时只回该文件；列出时按 continueAfter 分页。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_file_dir(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp) {
  size_t pdu, svc, list;
  int i, sent = 0, more = 0, start = 0;
  char want[IEC_MMS_ITEM_MAX], after[IEC_MMS_ITEM_MAX];
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  want[0] = after[0] = 0;
  {
    static const uint8_t ok[] = {0xA0, 0xA1};
    if (mms_tags_only(body, n, ok, 2) != 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX); /* 文件目录只能带 fileSpecification/continueAfter */
    if (mms_count_tag(body, n, 0xA0) > 1 || mms_count_tag(body, n, 0xA1) > 1)
      return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX); /* fileName 和 continueAfter 各最多一次 */
  }
  rd.p = body;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA0) {
      if (iec_mms_take_filename(v, l, want, sizeof(want)) != 0)
        return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
    } else if (tag == 0xA1) {
      if (iec_mms_take_filename(v, l, after, sizeof(after)) != 0)
        return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
    }
  }
  if (rd.off != rd.n) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
  if (want[0] && iec_file_index(model, want) < 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_NON_EXISTENT);
  if (after[0] && !want[0]) {
    for (i = 0; i < model->nfile; i++)
      if (model->files[i].name && strcmp(model->files[i].name, after) == 0) {
        start = i + 1;
        break;
      }
    if (i >= model->nfile) start = model->nfile;
  }
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_mms_open_high(resp, 77);
  list = iec_buf_open(resp, 0xA0);
  for (i = start; i < model->nfile; i++) {
    size_t ent, fn, attr;
    if (want[0] && strcmp(model->files[i].name, want) != 0) continue;
    if (!want[0] && page_would_full(resp, sent)) {
      more = 1;
      break;
    }
    {
      size_t mark = resp->len;
      ent = iec_buf_open(resp, 0x30);
      fn = iec_buf_open(resp, 0x30);
      iec_mms_put_filename(resp, model->files[i].name);
      iec_buf_close(resp, fn);
      attr = iec_buf_open(resp, 0x30);
      iec_buf_uint(resp, 0x80, (uint32_t)model->files[i].len);
      {
        char gt[32];
        uint32_t mt = model->files[i].mtime ? model->files[i].mtime : 1;
        iec_time_gentime(mt, gt, sizeof(gt));
        iec_buf_vis(resp, 0x81, gt); /* ISO 9506 FileAttributes.lastModified：GeneralizedTime，内容是 UTC */
      }
      iec_buf_close(resp, attr);
      iec_buf_close(resp, ent);
      if (!want[0] && sent > 0 && resp->len > IEC_MMS_PAGE_BYTES) {
        resp->len = mark;
        more = 1;
        break;
      }
    }
    sent++;
  }
  iec_buf_close(resp, list);
  iec_buf_bool(resp, 0x81, more);
  iec_mms_close_high(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

/* 按名找进程内日志。
   model 模型句柄；name 名字。 */
static IecLog *find_log(IecModel *model, const char *name) {
  return iec_log_find(model, name);
}

/* readJournal。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_journal_read(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp) {
  char name[IEC_MMS_ITEM_MAX];
  IecLog *log;
  size_t pdu, svc, list;
  int i;
  {
    static const uint8_t ok[] = {0xA0, 0xA1, 0x80};
    int n80, nA0;
    if (mms_tags_only(body, n, ok, 3) != 0) return confirmed_parse(resp, invoke);
    n80 = mms_count_tag(body, n, 0x80);
    nA0 = mms_count_tag(body, n, 0xA0);
    if (n80 != 0) return confirmed_parse(resp, invoke); /* 读日志名用 domainSpecific 0xA0；顶层 0x80 会和后续时间范围撞 leftover */
    if (nA0 < 1 || nA0 > 2)
      return confirmed_parse(resp, invoke); /* 日志名必须有；时间起点最多再一个 A0 */
    if (mms_count_tag(body, n, 0xA1) > 2) return confirmed_parse(resp, invoke); /* rangeStop 和 startingEntry 各最多一次 */
  }
  if (take_journal(body, n, name, sizeof(name)) != 0) return confirmed_parse(resp, invoke);
  log = find_log(model, name);
  if (!log) return confirmed_error(resp, invoke);
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_mms_open_high(resp, IEC_MMS_READ_JOURNAL);
  list = iec_buf_open(resp, 0xA0);
  if (log) {
    uint32_t after = 0, t0 = 0, t1 = 0;
    int ae = take_entry_after(body, n, &after);
    int has_after = ae == 0;
    int has_time = 0;
    int sent = 0, more = 0;
    if (ae == -2) return confirmed_parse(resp, invoke); /* startingEntry 长度不对 */
    {
      int tr = take_time_range(body, n, &t0, &t1);
      if (tr < 0) return confirmed_parse(resp, invoke); /* QueryLogByTime 起止必须是成对的 6 字节 BinaryTime */
      has_time = tr == 0;
    }
    for (i = 0; i < log->n; i++) {
      uint32_t ms;
      size_t ent, content;
      uint8_t id[8];
      uint8_t t[6];
      {
        uint32_t eid = log->seq0 + (uint32_t)i;
        if (has_after && eid <= after) continue;
        memset(id, 0, sizeof(id));
        id[4] = (uint8_t)(eid >> 24);
        id[5] = (uint8_t)(eid >> 16);
        id[6] = (uint8_t)(eid >> 8);
        id[7] = (uint8_t)eid;
      }
      ms = log->ms ? log->ms[i] : 0;
      if (has_time && (ms < t0 || ms > t1)) continue;
      if (page_would_full(resp, sent)) {
        more = 1;
        break;
      }
      {
        uint8_t utc[8];
        uint32_t days, dayms;
        uint16_t day1984;
        iec_time_from_unix(ms, 0, 0, utc);
        days = ms / 86400u;
        dayms = (ms % 86400u) * 1000u;
        day1984 = days >= 5113u ? (uint16_t)(days - 5113u) : 0;
        t[0] = (uint8_t)(dayms >> 24);
        t[1] = (uint8_t)(dayms >> 16);
        t[2] = (uint8_t)(dayms >> 8);
        t[3] = (uint8_t)dayms;
        t[4] = (uint8_t)(day1984 >> 8);
        t[5] = (uint8_t)day1984;
        (void)utc;
      }
      {
        size_t mark = resp->len;
        ent = iec_buf_open(resp, 0x30);
        iec_buf_tlv(resp, 0x80, id, 8);
        content = iec_buf_open(resp, 0xA2);
        iec_buf_tlv(resp, 0x80, t, 6);
        if (log->vars && log->vars[i] && log->vars_n && log->vars_n[i]) {
          size_t dataf, listv;
          dataf = iec_buf_open(resp, 0xA2); /* entryForm data */
          listv = iec_buf_open(resp, 0xA1); /* listOfVariables */
          iec_buf_bytes(resp, log->vars[i], log->vars_n[i]);
          iec_buf_close(resp, listv);
          iec_buf_close(resp, dataf);
        }
        iec_buf_vis(resp, 0x83, log->text[i] ? log->text[i] : "");
        iec_buf_close(resp, content);
        iec_buf_close(resp, ent);
        if (sent > 0 && resp->len > IEC_MMS_PAGE_BYTES) {
          resp->len = mark;
          more = 1;
          break;
        }
      }
      sent++;
    }
    iec_buf_close(resp, list);
    iec_buf_bool(resp, 0x81, more);
  }
  iec_mms_close_high(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

/* 把节点种类编成 TypeDescription。
   b BER 缓冲；n 长度或个数。 */
static void encode_type(IecBuf *b, const IecNode *n) {
  IecNode *c;
  size_t st, comp;
  if (!n) {
    iec_buf_tlv(b, IEC_MMS_DATA_BOOL, NULL, 0);
    return;
  }
  if (n->kind == IEC_KIND_BOOL) iec_buf_tlv(b, IEC_MMS_DATA_BOOL, NULL, 0);
  else if (n->kind == IEC_KIND_INT || n->kind == IEC_KIND_ENUM)
    iec_buf_uint(b, IEC_MMS_DATA_INT,
                 (n->bit_len == 8 || n->bit_len == 16 || n->bit_len == 24 || n->bit_len == 64 || n->bit_len == 128)
                     ? n->bit_len
                     : 32);
  else if (n->kind == IEC_KIND_UINT)
    iec_buf_uint(b, IEC_MMS_DATA_UINT,
                 (n->bit_len == 8 || n->bit_len == 16 || n->bit_len == 24 || n->bit_len == 64 || n->bit_len == 128)
                     ? n->bit_len
                     : 32);
  else if (n->kind == IEC_KIND_FLOAT) iec_buf_uint(b, IEC_MMS_DATA_FLOAT, n->bit_len == 64 ? 11 : 8);
  else if (n->kind == IEC_KIND_BITSTR) iec_buf_uint(b, IEC_MMS_DATA_BITSTR, n->bit_len ? n->bit_len : IEC_BITSTR_MAX);
  else if (n->kind == IEC_KIND_VIS) iec_buf_uint(b, IEC_MMS_DATA_VIS, (uint32_t)iec_vis_cap(n));
  else if (n->kind == IEC_KIND_UTF8) iec_buf_uint(b, IEC_MMS_DATA_UTF8, (uint32_t)iec_vis_cap(n));
  else if (n->kind == IEC_KIND_UTC) iec_buf_tlv(b, IEC_MMS_DATA_UTC, NULL, 0);
  else if (n->kind == IEC_KIND_BTIME) iec_buf_tlv(b, IEC_MMS_DATA_BTIME, NULL, 0);
  else if (n->kind == IEC_KIND_OCTET)
    iec_buf_uint(b, IEC_MMS_DATA_OCTET, n->oct_len ? n->oct_len : 8);
  else if (n->kind == IEC_KIND_ARRAY) {
    int cnt = 0;
    for (c = n->child; c; c = c->next) cnt++;
    st = iec_buf_open(b, IEC_MMS_DATA_ARRAY);
    iec_buf_uint(b, 0x80, (uint32_t)(cnt ? cnt : 1));
    encode_type(b, n->child);
    iec_buf_close(b, st);
  } else {
    st = iec_buf_open(b, IEC_MMS_DATA_STRUCT);
    for (c = n->child; c; c = c->next) {
      if (!c->name || !c->name[0]) continue; /* 分量名不能空 */
      comp = iec_buf_open(b, IEC_ASN_SEQUENCE);
      iec_buf_vis(b, 0x80, c->name);
      encode_type(b, c);
      iec_buf_close(b, comp);
    }
    iec_buf_close(b, st);
  }
}

/* GetServerStatus。写出模型上的逻辑/物理状态。
   model 模型句柄；invoke invokeID；resp 响应缓冲。 */
static int handle_status(IecModel *model, uint32_t invoke, IecBuf *resp) {
  size_t pdu, svc;
  uint32_t logical = 0, physical = 0;
  if (model) iec_model_status(model, &logical, &physical);
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_buf_open(resp, 0xA0);
  iec_buf_uint(resp, 0x80, logical);
  iec_buf_uint(resp, 0x81, physical);
  iec_buf_close(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

/* GetVariableAccessAttributes。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_type(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp) {
  char domain[IEC_MMS_DOMAIN_MAX], item[IEC_MMS_ITEM_MAX], fc[4];
  IecNode *node = NULL;
  size_t pdu, svc;
  domain[0] = item[0] = 0;
  {
    static const uint8_t ok[] = {0xA0, 0xA1};
    if (mms_tags_only(body, n, ok, 2) != 0) return confirmed_parse(resp, invoke);
    if (mms_count_tag(body, n, 0xA0) + mms_count_tag(body, n, 0xA1) != 1)
      return confirmed_parse(resp, invoke); /* 对象名只能出现一次 */
  }
  if (parse_obj_name(body, n, domain, sizeof(domain), item, sizeof(item)) != 0) return confirmed_parse(resp, invoke);
  if (item_is_cb(item)) {
    if (!(model->svc & IEC_SVC_GETCB) && !(item_is_gse(item) && (model->svc & IEC_SVC_GSEDIR)))
      return iec_mms_reject_pdu(resp, invoke, IEC_MMS_REJECT_UNRECOGNIZED_SERVICE);
  } else if (!(model->svc & IEC_SVC_GETDEF) && !(model->svc & IEC_SVC_DODIR))
    return iec_mms_reject_pdu(resp, invoke, IEC_MMS_REJECT_UNRECOGNIZED_SERVICE);
  if (!strchr(item, '$')) {
    NameList names;
    int count, i;
    size_t st, comp;
    memset(&names, 0, sizeof(names));
    count = collect_names(model, domain, &names);
    if (count < 0) {
      names_free(&names);
      return confirmed_cls(resp, invoke, IEC_MMS_ERR_RESOURCE, IEC_MMS_RES_MEMORY);
    }
    {
      IecNode *lnnd = NULL;
      char lnfc[4];
      if (iec_model_lookup_mms(model, domain, item, &lnnd, lnfc, sizeof(lnfc)) != IEC_OK) {
        names_free(&names);
        return confirmed_error(resp, invoke);
      }
    }
    for (i = 0; i < count; i++) {
      size_t nln = strlen(item);
      IecNode *nd = NULL;
      char fci[4];
      if (strncmp(names.item[i], item, nln) != 0 || names.item[i][nln] != '$') continue;
      if (!mms_item_is_data(names.item[i])) continue;
      if (iec_model_lookup_mms(model, domain, names.item[i], &nd, fci, sizeof(fci)) != IEC_OK || !nd) {
        names_free(&names);
        return confirmed_error(resp, invoke);
      }
    }
    pdu = iec_buf_open(resp, 0xA1);
    iec_buf_uint(resp, 0x02, invoke);
    svc = iec_buf_open(resp, 0xA6);
    iec_buf_bool(resp, 0x80, 0);
    st = iec_buf_open(resp, 0xA2);
    for (i = 0; i < count; i++) {
      size_t nln = strlen(item);
      IecNode *nd = NULL;
      char fci[4];
      if (strncmp(names.item[i], item, nln) != 0 || names.item[i][nln] != '$') continue;
      if (!mms_item_is_data(names.item[i])) continue;
      if (iec_model_lookup_mms(model, domain, names.item[i], &nd, fci, sizeof(fci)) != IEC_OK || !nd) {
        names_free(&names);
        /* PDU 已打开，不能再拼 ConfirmedError；丢掉这次编码，由上层拒识。 */
        iec_buf_free(resp);
        memset(resp, 0, sizeof(*resp));
        return -1;
      }
      comp = iec_buf_open(resp, 0x30);
      iec_buf_vis(resp, 0x80, names.item[i]);
      encode_type(resp, nd);
      iec_buf_close(resp, comp);
    }
    iec_buf_close(resp, st);
    iec_buf_close(resp, svc);
    iec_buf_close(resp, pdu);
    names_free(&names);
    return 0;
  }
  {
    IecBuf typed;
    int ct;
    memset(&typed, 0, sizeof(typed));
    ct = iec_cb_type(model, domain, item, &typed);
    if (ct == 0) {
      pdu = iec_buf_open(resp, 0xA1);
      iec_buf_uint(resp, 0x02, invoke);
      svc = iec_buf_open(resp, 0xA6);
      iec_buf_bool(resp, 0x80, 0);
      iec_buf_bytes(resp, typed.data, typed.len);
      iec_buf_close(resp, svc);
      iec_buf_close(resp, pdu);
      iec_buf_free(&typed);
      return 0;
    }
    iec_buf_free(&typed);
    if (ct < 0) return confirmed_error(resp, invoke);
  }
  if (iec_model_lookup_mms(model, domain, item, &node, fc, sizeof(fc)) != IEC_OK || !node)
    return confirmed_error(resp, invoke);
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_buf_open(resp, 0xA6);
  iec_buf_bool(resp, 0x80, 0);
  encode_type(resp, node);
  iec_buf_close(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

