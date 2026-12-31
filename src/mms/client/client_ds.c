/* client.c：名字、日志与数据集。 */
/* 扫 moreFollows。saw 记下是否见过 1 字节 0x81。
   p 当前缓冲；n 长度；strict 名单/日志要求 0x81 必须 1 字节；saw/more 写出。 */
static int names_more_walk(const uint8_t *p, size_t n, int strict, int *saw, int *more) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x81) {
      if (l == 1) {
        if (saw && *saw) return -1; /* moreFollows 只能出现一次 */
        *more = v[0] ? 1 : 0; /* moreFollows 是 1 字节 BOOLEAN */
        if (saw) *saw = 1;
      } else if (strict)
        return -1; /* 名单和日志的 moreFollows 不能夹别的长度 */
    } else if (tag & 0x20) {
      int inner_saw = 0, inner_more = 0;
      if (names_more_walk(v, l, strict, &inner_saw, &inner_more) != 0) return -1;
      if (inner_saw) {
        if (saw && *saw) return -1; /* moreFollows 只能出现一次 */
        *more = inner_more;
        if (saw) *saw = 1;
      }
    } else if (tag != 0x02 && tag != 0x80 && tag != IEC_ASN_VISIBLE && tag != IEC_ASN_GRAPHIC)
      return -1; /* 翻页扫描里除 invoke、文件长度和名字外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1; /* moreFollows 扫描不能剩半截 */
  return 0;
}

/* GetNameList / 日志的 moreFollows（服务层 BOOLEAN 0x81）。
   strict 非 0 时，出现长度不是 1 的 0x81 就失败。文件目录里 lastModified 也是 0x81，长度更长，此时 strict 为 0。
   没带 moreFollows 时按 ISO 缺省 TRUE，避免名单被截断。
   p 当前缓冲；n 长度或个数；strict 是否要求 0x81 必须 1 字节。 */
static int names_more(const uint8_t *p, size_t n, int strict) {
  int saw = 0, more = 0;
  if (names_more_walk(p, n, strict, &saw, &more) != 0) return -1;
  if (!saw) return 1; /* ISO GetNameList/FileDirectory/ReadJournal.moreFollows 缺省 TRUE */
  return more;
}

/* ReadJournal 的 moreFollows 只在服务体顶层。条目里的 annotation 0x83 和 MMS Data 不能当翻页标志扫。
   resp/n 确认响应。 */
static int journal_more(const uint8_t *resp, size_t n) {
  const uint8_t *body = NULL;
  size_t body_n = 0;
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int saw = 0, more = 0;
  if (confirmed_svc_body(resp, n, IEC_MMS_READ_JOURNAL, &body, &body_n) != 0) return -1;
  rd.p = body;
  rd.n = body_n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x81) {
      if (l != 1 || saw) return -1; /* moreFollows 必须 1 字节且只出现一次 */
      more = v[0] ? 1 : 0;
      saw = 1;
    }
  }
  if (rd.off != rd.n) return -1;
  if (!saw) return 1; /* ISO ReadJournal.moreFollows 缺省 TRUE */
  return more;
}

/* 跟 continueAfter 直到 moreFollows 为假。
   client 客户端句柄；domain MMS 域名；obj_class GetNameList 对象类；buf 多行名字缓冲；cap 缓冲容量；count 条目数，可空。 */
static int pull_names(IecClient *client, const char *domain, int obj_class, char *buf, size_t cap, int *count) {
  char after[IEC_MMS_ITEM_MAX];
  size_t used = 0;
  int pages = 0, total = 0, more = 0;
  after[0] = 0;
  if (buf && cap) buf[0] = 0;
  if (count) *count = 0;
  do {
    IecBuf req;
    uint8_t resp[IEC_MMS_RX_CAP];
    size_t n = 0;
    int rc, idx = 0;
    size_t before = used;
    memset(&req, 0, sizeof(req));
    iec_mms_names_request(&req, client->invoke++, domain, obj_class, after[0] ? after : NULL);
    rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
    iec_buf_free(&req);
    if (rc != IEC_OK) return rc;
    {
      int er = mms_resp_err(resp, n);
      if (er != IEC_OK) return er;
    }
    more = 0;
    if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
    if (confirmed_has_svc(resp, n, IEC_MMS_GET_NAME_LIST) != 0) return IEC_ERR_PARSE;
    {
      const uint8_t *body = NULL;
      size_t body_n = 0;
      static const uint8_t ok[] = {0xA0, 0x81};
      if (confirmed_svc_body(resp, n, IEC_MMS_GET_NAME_LIST, &body, &body_n) != 0) return IEC_ERR_PARSE;
      if (cli_tags_only(body, body_n, ok, 2) != 0) return IEC_ERR_PARSE; /* GetNameList 应答只能带名单和 moreFollows */
      if (cli_count_tag(body, body_n, 0x81) > 1) return IEC_ERR_PARSE; /* moreFollows 最多一次 */
      if (names_list_ok(body, body_n) != 0) return IEC_ERR_PARSE; /* 名单里只能是名字 */
    }
    {
      int wr = walk_vis_ex(resp, n, buf, cap, &used, &idx, 0, after, sizeof(after));
      if (wr == -2) return IEC_ERR_PARSE;
      if (wr != 0) return IEC_ERR_ARG;
    }
    more = names_more(resp, n, 1);
    if (more < 0) return IEC_ERR_PARSE; /* GetNameList moreFollows 必须 1 字节 */
    total += idx;
    if (used == before && more) return IEC_ERR_STATE; /* 页没有推进，后面的名字不能丢 */
    pages++;
  } while (more && pages < 4096);
  if (more) return IEC_ERR_STATE;
  if (count) *count = total;
  return IEC_OK;
}

/* 收集 Journal-Variable 里的 MMS Data。SEQUENCE 第一项必须是 VisibleString 名。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；used 已写入。 */
static int walk_jvars(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *used) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x30) {
      IecRd one;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      int saw = 0, ndata = 0;
      uint8_t id[8];
      size_t idn = 0;
      int je;
      one.p = v;
      one.n = l;
      one.off = 0;
      if (iec_rd_tlv(&one, &t2, &v2, &l2) != 0) return -1;
      if (t2 == 0x80) {
        je = journal_entry_id(v, l, id, &idn);
        if (je != 0) return -1; /* JournalEntry 必须带齐时间和内容 */
        if (walk_jvars(v, l, dst, cap, used) != 0) return -1; /* 进条目里找 listOfVariables */
        continue;
      }
      one.off = 0;
      while (one.off < one.n) {
        size_t start = one.off;
        size_t tlv_n;
        if (iec_rd_tlv(&one, &t2, &v2, &l2) != 0) return -1;
        if (!saw && (t2 == IEC_ASN_VISIBLE || t2 == IEC_ASN_GRAPHIC)) {
          if (l2 == 0 || !iec_vis_charset_ok(v2, l2)) return -1; /* 变量名不能空，且只能 ISO 646 */
          saw = 1;
          continue;
        }
        if (!saw) return -1;
        if (ndata) return -1; /* Journal-Variable 名字后面只能有一条 Data */
        if (!mms_data_tag(t2)) return -1; /* 名字后面必须是 MMS Data */
        tlv_n = one.off - start;
        if (!used || *used + tlv_n > cap) return -1;
        if (dst && tlv_n) memcpy(dst + *used, one.p + start, tlv_n);
        *used += tlv_n;
        ndata = 1;
      }
      if (!saw || !ndata) return -1;
      continue;
    }
    if (tag & 0x20) {
      if (walk_jvars(v, l, dst, cap, used) != 0) return -1;
    } else if (tag != 0x02 && tag != 0x80 && tag != 0x81 && tag != 0x83)
      return -1; /* 日志变量扫描里除 invoke、时间和注解外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* 收集日志 annotation（标签 0x83）。
   p 当前缓冲；n 长度或个数；buf 多行名字缓冲；cap 缓冲容量；used 已用字节。 */
static int walk_ann(const uint8_t *p, size_t n, char *buf, size_t cap, size_t *used) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x83) {
      if (!buf || !cap || *used + l + 2 >= cap) return -1;
      if (l && !iec_vis_charset_ok(v, l)) return -1; /* Journal annotation 是 VisibleString */
      if (l) memcpy(buf + *used, v, l);
      *used += l;
      buf[(*used)++] = '\n';
      buf[*used] = 0;
    } else if (tag == 0x30) {
      uint8_t id[8];
      size_t idn = 0;
      int je = journal_entry_id(v, l, id, &idn);
      if (je == -1) return -1; /* JournalEntry 必须带齐时间和内容 */
      if (je == 0) {
        if (walk_ann(v, l, buf, cap, used) != 0) return -1;
        continue;
      }
      continue; /* Journal-Variable 里的 BOOLEAN 也是 0x83，不当注解 */
    } else if (tag & 0x20) {
      if (walk_ann(v, l, buf, cap, used) != 0) return -1;
    } else if (tag != 0x02 && tag != 0x80 && tag != 0x81)
      return -1; /* 注解扫描里除 invoke、时间和翻页标志外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* 列出数据集名。buf 每行一个 LN$数据集。
   client 客户端句柄；domain MMS 域名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_dataset_names(IecClient *client, const char *domain, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  { cli_unlock((IecClient *)client); return iec_client_names_of(client, domain, IEC_NAME_DATASET, buf, cap); }
}

/* 成功 AccessResult 必须是 MMS Data 标签。ENUMERATED 0x0A 也收下。 */
static int mms_data_tag(uint8_t tag) {
  return tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_BITSTR || tag == IEC_MMS_DATA_INT ||
         tag == IEC_MMS_DATA_UINT || tag == IEC_MMS_DATA_FLOAT || tag == IEC_MMS_DATA_OCTET ||
         tag == IEC_MMS_DATA_VIS || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_UTC ||
         tag == IEC_MMS_DATA_BTIME || tag == IEC_MMS_DATA_ARRAY || tag == IEC_MMS_DATA_STRUCT ||
         tag == IEC_ASN_ENUMERATED;
}

/* 取出一条备用访问结果。 */
static int take_one_ar(const uint8_t *p, size_t start, size_t end, uint8_t tag, const uint8_t *v, size_t l,
                       uint8_t *dst, size_t cap, size_t *used, int *got) {
  size_t tlv_n;
  if (tag == 0x80) {
    uint32_t da = 0;
    if (iec_rd_uint(v, l, &da) != 0) return IEC_ERR_PARSE;
    return da_to_err(da);
  }
  /* 少数装置把成功 Data 包在 0xA0 里；里面是 Data，不能再当列表拆。 */
  if (tag == 0xA0) {
    IecRd in;
    uint8_t t2;
    const uint8_t *v2;
    size_t l2;
    int da = access_result_walk(v, l); /* 0xA0 包里的失败码，不是整帧服务体 */
    if (da != IEC_OK) return da;
    in.p = v;
    in.n = l;
    in.off = 0;
    while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
      if (!mms_data_tag(t2) && t2 != 0x80) return IEC_ERR_PARSE; /* 包里只能是 Data 或失败码 */
    }
    if (in.off != in.n) return IEC_ERR_PARSE;
    if (!used || *used + l > cap) return IEC_ERR_ARG;
    if (dst && l) memcpy(dst + *used, v, l);
    *used += l;
    if (got) (*got)++;
    return IEC_OK;
  }
  if (!mms_data_tag(tag)) return IEC_ERR_PARSE; /* 成功结果必须是 MMS Data */
  tlv_n = end - start;
  if (!used || *used + tlv_n > cap) return IEC_ERR_ARG;
  if (dst && tlv_n) memcpy(dst + *used, p + start, tlv_n);
  *used += tlv_n;
  if (got) (*got)++;
  return IEC_OK;
}

/* 遍历 listOfAccessResult。本库把 Data 直接写进列表；失败是 0x80。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；used 已写入；got 成功条数。 */
static int take_access_list(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *used, int *got) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (rd.off < rd.n) {
    size_t start = rd.off;
    int rc;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) return IEC_ERR_PARSE;
    rc = take_one_ar(p, start, rd.off, tag, v, l, dst, cap, used, got);
    if (rc != IEC_OK) return rc;
  }
  return IEC_OK;
}

/* 在 Read-Response 里找列表。本库用 0xA0；ISO 9506 的 [1] 是 0xA1。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；used 已写入；got 成功条数。 */
static int take_read_a4(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *used, int *got) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  const uint8_t *a0 = NULL, *a1 = NULL;
  size_t a0n = 0, a1n = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA1) {
      if (a1) return IEC_ERR_PARSE; /* 访问结果列表只能出现一次 */
      a1 = v;
      a1n = l;
    } else if (tag == 0xA0) {
      if (a0) return IEC_ERR_PARSE;
      a0 = v;
      a0n = l;
    } else
      return IEC_ERR_PARSE; /* Read 服务体只能带变量表或访问结果列表 */
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  if (a1) return take_access_list(a1, a1n, dst, cap, used, got);
  if (a0) return take_access_list(a0, a0n, dst, cap, used, got);
  return IEC_ERR_PARSE;
}

/* 从确认读响应取出全部访问结果。结构 Data 0xA2 整段拷贝，不当列表拆。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；used 已写入；got 成功条数。 */
static int take_read_walk(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *used, int *got) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int found = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA4) {
      int rc = take_read_a4(v, l, dst, cap, used, got);
      if (rc != IEC_OK) return rc;
      found = 1;
    } else if (tag & 0x20) {
      int rc = take_read_walk(v, l, dst, cap, used, got);
      if (rc != IEC_OK) return rc;
      if (got && *got > 0) found = 1;
    } else if (tag != 0x02)
      return IEC_ERR_PARSE; /* 读应答里除 invoke 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  (void)found;
  return IEC_OK;
}

/* 从读响应取出全部访问结果。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
static int take_read_list_n(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *out_len, int want) {
  size_t used = 0;
  int got = 0;
  int rc;
  uint8_t tmp[IEC_MMS_RX_CAP];
  if (out_len) *out_len = 0;
  if (!dst) {
    dst = tmp;
    cap = sizeof(tmp); /* 只数条数 */
  }
  rc = take_read_walk(p, n, dst, cap, &used, &got);
  if (rc != IEC_OK) return rc;
  if (got < 1) return IEC_ERR_PARSE;
  if (want > 0 && got != want) return IEC_ERR_PARSE; /* 访问结果条数必须对上请求 */
  if (out_len) *out_len = used;
  return IEC_OK;
}

/* 从读响应取出访问结果列表。 */
static int take_read_list(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *out_len) {
  return take_read_list_n(p, n, dst, cap, out_len, 0);
}

/* GetDataSetValues。item 是 LN$数据集；dst 装成员 MMS Data；out_len 写长度。
   先拉目录，访问结果条数必须等于成员数。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_read_dataset(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap,
                            size_t *out_len) {
  cli_lock((IecClient *)client);

  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  char dir[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc, nmem = 0, i;
  if (!client || !client->open || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  rc = iec_client_dataset_dir(client, domain, item, dir, sizeof(dir));
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  for (i = 0; dir[i]; i++)
    if (dir[i] == '\n') nmem++;
  if (nmem < 1) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 数据集至少要有一个成员 */
  memset(&req, 0, sizeof(req));
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_dataset_read_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  rc = mms_resp_err(resp, n);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (!ber_complete(resp, n)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (confirmed_has_svc(resp, n, IEC_MMS_READ) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (read_svc_ok(resp, n) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 读应答服务体只能带访问结果列表 */
  rc = take_read_list_n(resp, n, dst, cap, out_len, nmem); /* 结果条数必须等于成员数 */
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (out_len && *out_len > 0 && dst && dst[0] == 0x80) { cli_unlock((IecClient *)client); return IEC_ERR_NOT_FOUND; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 在 GetNamedVariableListAttributes 应答服务 0xAC 顶层找 1 字节 mmsDeletable。
   不能走进成员 ObjectName，否则 vmdSpecific 名字 0x80 会被当成删除标志。
   p 当前缓冲；n 长度；saw 见过则置 1。 */
static int dsdir_deletable(const uint8_t *p, size_t n, int *saw) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xAC) {
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      int saw80 = 0, saw_list = 0;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
        if (t2 == 0x80) {
          if (l2 != 1) return -1; /* mmsDeletable 必须 1 字节 BOOLEAN */
          if (saw80) return -1; /* mmsDeletable 只能出现一次 */
          saw80 = 1;
        } else if (t2 == 0xA1) {
          if (saw_list) return -1; /* 成员表只能出现一次 */
          saw_list = 1;
        } else
          return -1; /* 数据集目录服务体只能带 mmsDeletable 和成员表 */
      }
      if (in.off != in.n || !saw80 || !saw_list) return -1;
      if (rd.off != rd.n) return -1; /* 数据集目录服务后面不能再夹别的项 */
      if (saw) *saw = 1;
      return 0;
    }
    if (tag & 0x20) {
      if (dsdir_deletable(v, l, saw) == 0) {
        if (rd.off != rd.n) return -1; /* 装数据集目录的结构后面不能再夹别的项 */
        return 0;
      }
    } else if (tag != 0x02)
      return -1; /* 确认 PDU 里除 invoke 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

/* GetVariableAccessAttributes 应答必须带 1 字节 mmsDeletable（服务 0xA6 里的 0x80）。
   p 当前缓冲；n 长度。 */
static int gvaa_mms_del(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA6) {
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      int saw = 0, saw_ty = 0;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
        if (t2 == 0x80) {
          if (l2 != 1) return -1; /* mmsDeletable 必须 1 字节 BOOLEAN */
          if (saw) return -1; /* mmsDeletable 只能出现一次 */
          saw = 1;
        } else if (t2 == IEC_MMS_DATA_BOOL || t2 == IEC_MMS_DATA_BITSTR || t2 == IEC_MMS_DATA_INT ||
                   t2 == IEC_MMS_DATA_UINT || t2 == IEC_MMS_DATA_FLOAT || t2 == IEC_MMS_DATA_OCTET ||
                   t2 == IEC_MMS_DATA_VIS || t2 == IEC_MMS_DATA_UTF8 || t2 == IEC_MMS_DATA_UTC ||
                   t2 == IEC_MMS_DATA_BTIME || t2 == IEC_MMS_DATA_ARRAY || t2 == IEC_MMS_DATA_STRUCT ||
                   t2 == IEC_ASN_ENUMERATED) {
          if (saw_ty) return -1; /* 类型描述只能出现一次 */
          saw_ty = 1;
        } else
          return -1; /* GVAA 服务体只能带 mmsDeletable 和类型描述 */
      }
      if (in.off != in.n || !saw || !saw_ty) return -1;
      if (rd.off != rd.n) return -1; /* GVAA 服务后面不能再夹别的项 */
      return 0;
    }
    if (tag & 0x20) {
      if (gvaa_mms_del(v, l) == 0) {
        if (rd.off != rd.n) return -1; /* 装 GVAA 的结构后面不能再夹别的项 */
        return 0;
      }
    } else if (tag != 0x02)
      return -1; /* 确认 PDU 里除 invoke 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

/* GetDataSetDirectory。item 是 LN$数据集；buf 每行一个成员 MMS 名。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_dataset_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  size_t used = 0;
  int idx = 0;
  if (!client || !client->open || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  memset(&req, 0, sizeof(req));
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_list_attr_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) { cli_unlock((IecClient *)client); return er; }
  }
  if (!ber_complete(resp, n)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (confirmed_has_svc(resp, n, IEC_MMS_GET_LIST_ATTR) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  {
    const uint8_t *body = NULL;
    size_t body_n = 0;
    static const uint8_t ok[] = {0x80, 0xA1};
    if (confirmed_svc_body(resp, n, IEC_MMS_GET_LIST_ATTR, &body, &body_n) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    if (cli_tags_only(body, body_n, ok, 2) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 数据集目录只能带 mmsDeletable 和成员表 */
    if (cli_count_tag(body, body_n, 0x80) != 1) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* mmsDeletable 必须出现一次 */
    if (dsdir_list_ok(body, body_n) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 成员 SEQUENCE 必须带 ObjectName */
  }
  if (buf && cap) buf[0] = 0;
  {
    int wr = walk_vis(resp, n, buf, cap, &used, &idx, 1);
    if (wr == -2) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
    if (wr != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  }
  if (idx & 1) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* 数据集目录必须是域名、成员名成对 */
  {
    int saw_del = 0;
    if (dsdir_deletable(resp, n, &saw_del) != 0 || !saw_del)
  { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 发出确认请求。成功必须是对应服务号的空响应。req 用完释放。
   client 客户端句柄；req 请求缓冲，用完释放；want_svc 期望的服务号。 */
static int submit_confirmed_null(IecClient *client, IecBuf *req, uint32_t want_svc) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t invoke = 0, svc = 0;
  const uint8_t *body = NULL;
  size_t body_n = 0;
  if (!client || !client->open) {
    iec_buf_free(req);
    return IEC_ERR_ARG;
  }
  rc = roundtrip(client, req->data, req->len, resp, sizeof(resp), &n);
  iec_buf_free(req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n) || n < 2 || resp[0] != IEC_MMS_PDU_CONFIRMED_RESP) return IEC_ERR_PARSE;
  rd.p = resp;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_CONFIRMED_RESP) return IEC_ERR_PARSE;
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x02) return IEC_ERR_PARSE;
  if (iec_rd_uint(v, l, &invoke) != 0) return IEC_ERR_PARSE;
  (void)invoke;
  if (iec_rd_svc(&rd, &svc, &body, &body_n) != 0) return IEC_ERR_PARSE;
  if (rd.off != rd.n) return IEC_ERR_PARSE; /* 确认响应服务后面不能剩半截 */
  if (svc != want_svc) return IEC_ERR_PARSE; /* 服务号必须对上本次请求 */
  if (body_n) return IEC_ERR_PARSE; /* ISO 空响应不能再夹内容 */
  return IEC_OK;
}

/* CreateDataSet。members 是 nmem 个成员 MMS 名。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；members 数据集成员名；nmem 成员个数。 */
int iec_client_create_dataset(IecClient *client, const char *domain, const char *item, const char *const *members,
                              int nmem) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !item || nmem < 1 || !members) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* CreateDataSet 至少要有一个成员 */
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  {
    int k;
    for (k = 0; k < nmem; k++)
      if (!members[k] || !members[k][0] ||
          !iec_vis_charset_ok((const uint8_t *)members[k], strlen(members[k])))
  { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; }
  }
  iec_mms_define_list_request(&req, client->invoke++, domain, item, members, nmem);
  { cli_unlock((IecClient *)client); return submit_confirmed_null(client, &req, IEC_MMS_DEFINE_LIST); }
}

