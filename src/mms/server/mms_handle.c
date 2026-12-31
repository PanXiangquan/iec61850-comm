/* mms.c：日志状态与请求分发。 */
/* reportJournalStatus。svc 是 68，也接受旧的 66。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲；svc_n。 */
static int handle_journal_status(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp,
                                 uint32_t svc_n) {
  char name[IEC_MMS_ITEM_MAX];
  IecLog *log;
  size_t pdu, svc;
  {
    static const uint8_t ok[] = {0xA0, 0x80};
    int n80, nA0;
    if (mms_tags_only(body, n, ok, 2) != 0) return confirmed_parse(resp, invoke);
    n80 = mms_count_tag(body, n, 0x80);
    nA0 = mms_count_tag(body, n, 0xA0);
    if (n80 < 0 || nA0 < 0 || n80 + nA0 != 1)
      return confirmed_parse(resp, invoke); /* 日志名只能是 domainSpecific 或 vmdSpecific 一种 */
  }
  if (take_journal(body, n, name, sizeof(name)) != 0) return confirmed_parse(resp, invoke);
  log = find_log(model, name);
  if (!log) return confirmed_error(resp, invoke);
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_mms_open_high(resp, svc_n);
  iec_buf_uint(resp, 0x80, (uint32_t)log->n);
  iec_buf_bool(resp, 0x81, 1);
  iec_mms_close_high(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

/* initializeJournal。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_journal_init(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp) {
  char name[IEC_MMS_ITEM_MAX];
  IecLog *log;
  int32_t old = 0;
  size_t pdu, svc;
  {
    static const uint8_t ok[] = {0xA0, 0x80};
    int n80, nA0;
    if (mms_tags_only(body, n, ok, 2) != 0) return confirmed_parse(resp, invoke);
    n80 = mms_count_tag(body, n, 0x80);
    nA0 = mms_count_tag(body, n, 0xA0);
    if (n80 < 0 || nA0 < 0 || n80 + nA0 != 1)
      return confirmed_parse(resp, invoke); /* 日志名只能是 domainSpecific 或 vmdSpecific 一种 */
  }
  if (take_journal(body, n, name, sizeof(name)) != 0) return confirmed_parse(resp, invoke);
  log = find_log(model, name);
  if (!log) return confirmed_error(resp, invoke);
  old = log->n;
  if (iec_log_clear(model, name) != IEC_OK) return confirmed_error(resp, invoke);
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_mms_open_high(resp, 67);
  iec_buf_uint(resp, 0x80, (uint32_t)old);
  iec_mms_close_high(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

/* 确认服务入口。client_id 给控制和报告预留用。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲；client_id 客户端编号。 */
typedef int (*IecMmsFn)(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp, uint32_t client_id);
/* 处理 MMS Status。 */
static int on_status(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  /* ISO Status-Request 是 BOOLEAN。本库编成原语 0x80，服务体是 1 字节内容；空体也收下。 */
  if (n && n != 1) return confirmed_parse(r, inv);
  (void)b;
  return handle_status(m, inv, r);
}
/* 处理 MMS Identify。 */
static int on_identify(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  if (n) return confirmed_parse(r, inv); /* Identify-Request 应为空 */
  (void)b;
  return handle_identify(m, inv, r);
}
/* 处理 MMS GetNameList。 */
static int on_names(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_names(m, inv, b, n, r);
}
/* 处理 MMS Read。 */
static int on_read(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_read(m, inv, b, n, r, cid);
}
/* 处理 MMS Write。 */
static int on_write(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_write(m, inv, b, n, r, cid);
}
/* 处理 MMS GetVariableAccessAttributes。 */
static int on_type(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_type(m, inv, b, n, r);
}
/* 处理 MMS DefineNamedVariableList。 */
static int on_define(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_define_list(m, inv, b, n, r);
}
/* 处理 MMS GetNamedVariableListAttributes。 */
static int on_list_attr(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_list_attr(m, inv, b, n, r);
}
/* 处理 MMS DeleteNamedVariableList。 */
static int on_delete_list(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_delete_list(m, inv, b, n, r);
}
/* 处理 MMS FileOpen。 */
static int on_file_open(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_file_open(m, inv, b, n, r, cid);
}
/* 处理 MMS FileRead。 */
static int on_file_read(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_file_read(m, inv, b, n, r, cid);
}
/* 处理 MMS FileClose。 */
static int on_file_close(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_file_close(m, inv, b, n, r, cid);
}
/* 处理 MMS FileRename。 */
static int on_file_rename(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_file_rename(m, inv, b, n, r);
}
/* 处理 MMS FileDelete。 */
static int on_file_delete(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_file_delete(m, inv, b, n, r);
}
/* 处理 MMS FileDirectory。 */
static int on_file_dir(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_file_dir(m, inv, b, n, r);
}
/* 处理 MMS ObtainFile。 */
static int on_obtain(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_file_obtain(m, inv, b, n, r, cid);
}
/* 处理 MMS ReadJournal。 */
static int on_journal(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_journal_read(m, inv, b, n, r);
}
/* 处理 MMS ReportJournalStatus。 */
static int on_jstat(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_journal_status(m, inv, b, n, r, IEC_MMS_REPORT_JOURNAL_STATUS);
}
/* 按旧标签处理 Journal 状态。 */
static int on_jstat_old(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_journal_status(m, inv, b, n, r, IEC_MMS_REPORT_JOURNAL_STATUS_OLD);
}
/* 处理 MMS InitializeJournal。 */
static int on_jinit(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_journal_init(m, inv, b, n, r);
}

static const struct {
  uint32_t svc; /* MMS 服务号 */
  IecMmsFn fn;  /* 对应处理函数 */
} kMmsSvc[] = {
    {IEC_MMS_STATUS, on_status},
    {IEC_MMS_GET_NAME_LIST, on_names},
    {IEC_MMS_IDENTIFY, on_identify},
    {IEC_MMS_READ, on_read},
    {IEC_MMS_WRITE, on_write},
    {IEC_MMS_GET_VAR_ATTR, on_type},
    {IEC_MMS_DEFINE_LIST, on_define},
    {IEC_MMS_GET_LIST_ATTR, on_list_attr},
    {IEC_MMS_DELETE_LIST, on_delete_list},
    {IEC_MMS_OBTAIN_FILE, on_obtain},
    {IEC_MMS_READ_JOURNAL, on_journal},
    {IEC_MMS_REPORT_JOURNAL_STATUS_OLD, on_jstat_old},
    {IEC_MMS_INIT_JOURNAL, on_jinit},
    {IEC_MMS_REPORT_JOURNAL_STATUS, on_jstat},
    {IEC_MMS_FILE_OPEN, on_file_open},
    {IEC_MMS_FILE_READ, on_file_read},
    {IEC_MMS_FILE_CLOSE, on_file_close},
    {IEC_MMS_FILE_RENAME, on_file_rename},
    {IEC_MMS_FILE_DELETE, on_file_delete},
    {IEC_MMS_FILE_DIR, on_file_dir},
};

/* 分发一条 MMS 确认请求。新服务往 kMmsSvc 加一行。
   model 模型句柄；req 请求缓冲，用完释放；req_len；resp 响应缓冲；client_id 客户端编号。 */
int iec_mms_handle(IecModel *model, const uint8_t *req, size_t req_len, IecBuf *resp, uint32_t client_id) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t invoke = 0;
  const uint8_t *body;
  size_t body_n;
  int i;
  if (!req || req_len < 2) return -1;
  rd.p = req;
  rd.n = req_len;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) return -1;
  if (rd.off != rd.n) return -1; /* 请求后面不能剩半截 */
  if (tag == IEC_MMS_PDU_CONFIRMED_RESP || tag == IEC_MMS_PDU_CONFIRMED_ERR) {
    if (model && model->obtain_phase >= 2 && model->obtain_owner == client_id)
      return handle_obtain_resp(model, req, req_len, resp, client_id); /* 只有发起拉取的连接才能回文件确认 */
    return -1;
  }
  if (tag == IEC_MMS_PDU_INITIATE_REQ) return iec_mms_initiate_response(resp, req, req_len);
  if (tag == IEC_MMS_PDU_CONCLUDE_REQ || tag == IEC_MMS_PDU_CONCLUDE_REQ_U) {
    size_t pdu;
    if (l) return -1; /* Conclude-Request 应为空 */
    pdu = iec_buf_open(resp, IEC_MMS_PDU_CONCLUDE_RESP);
    iec_buf_close(resp, pdu);
    return 0;
  }
  if (tag == IEC_MMS_PDU_CANCEL_REQ || tag == IEC_MMS_PDU_CANCEL_REQ_U) {
    uint32_t cancel_id = 0;
    if (iec_mms_pdu_info(req, req_len, NULL, &cancel_id) != 0) return -1; /* Cancel 必须带 invokeID，后面不能剩半截 */
    /* 本入口没有未完成队列，Cancel 按 Cancel-Error 回。TCP 服务端在排队路径上另判。 */
    return iec_mms_cancel_error(resp, cancel_id);
  }
  if (tag != IEC_MMS_PDU_CONFIRMED_REQ) return -1;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x02) return -1; /* 调用号 invokeID */
  if (iec_rd_uint(v, l, &invoke) != 0)
    return iec_mms_reject_pdu(resp, 0, IEC_MMS_REJECT_OTHER);
  {
    uint32_t svc_n = 0;
    if (iec_rd_svc(&rd, &svc_n, &body, &body_n) != 0)
      return iec_mms_reject_pdu(resp, invoke, IEC_MMS_REJECT_UNRECOGNIZED_SERVICE);
    if (rd.off != rd.n) return iec_mms_reject_pdu(resp, invoke, IEC_MMS_REJECT_OTHER);
    for (i = 0; i < (int)(sizeof(kMmsSvc) / sizeof(kMmsSvc[0])); i++) {
      if (kMmsSvc[i].svc == svc_n) {
        if (model) {
          uint32_t need = 0;
          if (svc_n == IEC_MMS_FILE_OPEN || svc_n == IEC_MMS_FILE_READ || svc_n == IEC_MMS_FILE_CLOSE ||
              svc_n == IEC_MMS_FILE_RENAME || svc_n == IEC_MMS_FILE_DELETE || svc_n == IEC_MMS_FILE_DIR ||
              svc_n == IEC_MMS_OBTAIN_FILE)
            need = IEC_SVC_FILE;
          else if (svc_n == IEC_MMS_READ_JOURNAL || svc_n == IEC_MMS_REPORT_JOURNAL_STATUS ||
                   svc_n == IEC_MMS_REPORT_JOURNAL_STATUS_OLD || svc_n == IEC_MMS_INIT_JOURNAL)
            need = IEC_SVC_LOG;
          else if (svc_n == IEC_MMS_DEFINE_LIST || svc_n == IEC_MMS_DELETE_LIST)
            need = IEC_SVC_DYNSET;
          else if (svc_n == IEC_MMS_GET_NAME_LIST) need = IEC_SVC_GETDIR;
          else if (svc_n == IEC_MMS_GET_LIST_ATTR) need = IEC_SVC_DSDIR;
          if (need && !(model->svc & need))
            return iec_mms_reject_pdu(resp, invoke, IEC_MMS_REJECT_UNRECOGNIZED_SERVICE);
        }
        return kMmsSvc[i].fn(model, invoke, body, body_n, resp, client_id);
      }
    }
  }
  return iec_mms_reject_pdu(resp, invoke, IEC_MMS_REJECT_UNRECOGNIZED_SERVICE);
}
