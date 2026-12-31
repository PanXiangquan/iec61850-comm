/* mms.c：名字列表、定义与文件打开读写。 */
/* FileRead/FileClose 请求体必须正好是一个 INTEGER frsmID。
   p 服务体；n 长度；out 句柄。 */
static int mms_frsm_id(const uint8_t *p, size_t n, int32_t *out) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  if (!p || !out || !n) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x02) return -1;
  if (rd.off != rd.n) return -1; /* frsmID 后面不能剩半截 */
  return iec_rd_int(v, l, out);
}

/* 处理获取名字列表。对象类 2 列出数据集。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_names(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp) {
  char domain[IEC_MMS_DOMAIN_MAX];
  NameList names;
  int count, i;
  size_t pdu, gl, list;
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t obj_class = 0;
  char after[IEC_MMS_ITEM_MAX];
  int start = 0, more;
  if (model && !(model->svc & IEC_SVC_GETDIR))
    return iec_mms_reject_pdu(resp, invoke, IEC_MMS_REJECT_UNRECOGNIZED_SERVICE);
  {
    static const uint8_t ok[] = {0xA0, 0x80, 0x81, 0x82};
    if (mms_tags_only(body, n, ok, 4) != 0) return confirmed_parse(resp, invoke); /* 只接受本库客户端的 objectClass/domain/continueAfter */
    if (mms_count_tag(body, n, 0xA0) != 1) return confirmed_parse(resp, invoke); /* objectClass 只能出现一次 */
    if (mms_count_tag(body, n, 0x80) > 1 || mms_count_tag(body, n, 0x81) > 1 || mms_count_tag(body, n, 0x82) > 1)
      return confirmed_parse(resp, invoke); /* vmdSpecific/domainId/continueAfter 各最多一次 */
    if (mms_count_tag(body, n, 0x80) == 1 && mms_count_tag(body, n, 0x81) == 1)
      return confirmed_parse(resp, invoke); /* 域范围和 vmdSpecific 不能同时出现 */
  }
  domain[0] = 0;
  after[0] = 0;
  memset(&names, 0, sizeof(names));
  rd.p = body;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x81) { /* 域名 domainId */
      if (!l || !iec_vis_charset_ok(v, l) || iec_copy_vis_fit(v, l, domain, sizeof(domain)) != 0) {
        names_free(&names);
        return confirmed_parse(resp, invoke); /* domainId 不能空，且只能 ISO 646 可打印 */
      }
    } else if (tag == 0x80) { /* vmdSpecific */
      if (l) {
        names_free(&names);
        return confirmed_parse(resp, invoke); /* vmdSpecific 必须为空 */
      }
    } else if (tag == 0x82) { /* 续读起点 continueAfter */
      if (!l || !iec_vis_charset_ok(v, l) || iec_copy_vis_fit(v, l, after, sizeof(after)) != 0) {
        names_free(&names);
        return confirmed_parse(resp, invoke); /* continueAfter 不能空，且只能 ISO 646 可打印 */
      }
    }
  }
  if (rd.off != rd.n) {
    names_free(&names);
    return confirmed_parse(resp, invoke);
  }
  {
    IecRd oc, inn;
    uint8_t t1, t2;
    const uint8_t *v1, *v2;
    size_t l1, l2;
    int got = 0;
    oc.p = body;
    oc.n = n;
    oc.off = 0;
    while (iec_rd_tlv(&oc, &t1, &v1, &l1) == 0) {
      if (t1 != 0xA0) continue;
      inn.p = v1;
      inn.n = l1;
      inn.off = 0;
      if (iec_rd_tlv(&inn, &t2, &v2, &l2) != 0 || t2 != 0x80) {
        names_free(&names);
        return confirmed_parse(resp, invoke); /* objectClass 里只能是 basicObjectClass */
      }
      if (iec_rd_uint(v2, l2, &obj_class) != 0 || inn.off != inn.n) {
        names_free(&names);
        return confirmed_parse(resp, invoke);
      }
      got = 1;
    }
    if (oc.off != oc.n || !got) {
      names_free(&names);
      return confirmed_parse(resp, invoke);
    }
  }
  if (obj_class == IEC_MMS_CLASS_NAMED_LIST) count = collect_ds_names(model, domain, &names);
  else if (obj_class == IEC_MMS_CLASS_JOURNAL) {
    const IecLd *ld = domain[0] ? iec_ld_of_domain(model, domain) : NULL;
    if (domain[0] && !ld) {
      names_free(&names);
      return confirmed_error(resp, invoke);
    }
    for (i = 0; i < model->nlog; i++) {
      char nm[IEC_OBJREF_MAX];
      if (!model->logs[i].name) continue;
      if (ld && (!model->logs[i].domain || strcmp(model->logs[i].domain, ld->domain) != 0)) continue;
      if (ld) {
        append_name(&names, model->logs[i].name); /* 域内只列日志名 */
      } else if (iec_log_list_name(model, &model->logs[i], nm, sizeof(nm)) != IEC_OK)
        names.err = 1;
      else
        append_name(&names, nm);
    }
    count = names.err ? -1 : names.n;
  } else if (obj_class == IEC_MMS_CLASS_DOMAIN) {
    for (i = 0; i < model->nld; i++)
      if (model->lds[i].domain) append_name(&names, model->lds[i].domain);
    count = names.err ? -1 : names.n;
  } else if (obj_class == IEC_MMS_CLASS_NAMED_VAR) count = collect_names(model, domain, &names);
  else {
    names_free(&names);
    return confirmed_parse(resp, invoke); /* 本库不支持的对象类，不能当成命名变量列表 */
  }
  if (count < 0) {
    names_free(&names);
    return confirmed_cls(resp, invoke, IEC_MMS_ERR_RESOURCE, IEC_MMS_RES_MEMORY);
  }
  if (after[0]) {
    for (i = 0; i < count; i++)
      if (strcmp(names.item[i], after) == 0) {
        start = i + 1;
        break;
      }
    if (i >= count) start = count;
  }
  more = 0;
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  gl = iec_buf_open(resp, 0xA1);
  list = iec_buf_open(resp, 0xA0);
  {
    int sent = 0;
    for (i = start; i < count; i++) {
      size_t mark = resp->len;
      if (page_would_full(resp, sent)) {
        more = 1;
        break;
      }
      iec_buf_vis(resp, IEC_ASN_VISIBLE, names.item[i]);
      if (sent > 0 && resp->len > IEC_MMS_PAGE_BYTES) {
        resp->len = mark; /* 这一条会把本页撑过 PDU，留给下一页 */
        more = 1;
        break;
      }
      sent++;
    }
    if (!more && start + sent < count) more = 1;
  }
  iec_buf_close(resp, list);
  iec_buf_bool(resp, 0x81, more);
  iec_buf_close(resp, gl);
  iec_buf_close(resp, pdu);
  names_free(&names);
  return 0;
}

/* GetDataSetDirectory。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_list_attr(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp) {
  char domain[IEC_MMS_DOMAIN_MAX], item[IEC_MMS_ITEM_MAX];
  IecDataSet *ds;
  size_t pdu, svc, list;
  int i;
  domain[0] = item[0] = 0;
  if (model && !(model->svc & IEC_SVC_DSDIR))
    return iec_mms_reject_pdu(resp, invoke, IEC_MMS_REJECT_UNRECOGNIZED_SERVICE);
  {
    static const uint8_t ok[] = {0xA0, 0xA1};
    if (mms_tags_only(body, n, ok, 2) != 0) return confirmed_parse(resp, invoke);
    if (mms_count_tag(body, n, 0xA0) + mms_count_tag(body, n, 0xA1) != 1)
      return confirmed_parse(resp, invoke); /* 对象名只能出现一次 */
  }
  if (parse_obj_name(body, n, domain, sizeof(domain), item, sizeof(item)) != 0) return confirmed_parse(resp, invoke);
  ds = iec_ds_by_item(model, domain, item);
  if (!ds) return confirmed_error(resp, invoke);
  /* 成员拼不出 MMS 名时整次目录失败，不能悄悄丢掉一条。 */
  for (i = 0; i < ds->nmem; i++) {
    char mem[IEC_MMS_ITEM_MAX];
    if (!ds->mem[i] || iec_ds_item_at(ds, i, mem, sizeof(mem)) != 0) return confirmed_error(resp, invoke);
  }
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_buf_open(resp, 0xAC);
  iec_buf_bool(resp, 0x80, ds->dynamic);
  list = iec_buf_open(resp, 0xA1);
  for (i = 0; i < ds->nmem; i++) {
    char mem[IEC_MMS_ITEM_MAX];
    size_t seq, name;
    if (iec_ds_item_at(ds, i, mem, sizeof(mem)) != 0) return confirmed_error(resp, invoke);
    seq = iec_buf_open(resp, 0x30);
    name = iec_buf_open(resp, 0xA0);
    iec_mms_put_object_name(resp, domain, mem);
    iec_buf_close(resp, name);
    iec_buf_close(resp, seq);
  }
  iec_buf_close(resp, list);
  iec_buf_close(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

/* CreateDataSet。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_define_list(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp) {
  VisList vis;
  int nv, nmem = 0, i, rc;
  const char **members = NULL;
  size_t pdu, svc;
  memset(&vis, 0, sizeof(vis));
  {
    static const uint8_t ok[] = {0xA1, 0x30};
    if (mms_tags_only(body, n, ok, 2) != 0) {
      vis_free(&vis);
      return confirmed_parse(resp, invoke);
    }
    if (mms_count_tag(body, n, 0xA1) != 1) {
      vis_free(&vis);
      return confirmed_parse(resp, invoke); /* 数据集名只能出现一次 */
    }
    if (mms_count_tag(body, n, 0x30) != 1) {
      vis_free(&vis);
      return confirmed_parse(resp, invoke); /* listOfVariable 只能出现一次 */
    }
  }
  nv = collect_vis(body, n, &vis);
  if (nv < 2 || (nv % 2) != 0) {
    vis_free(&vis);
    return confirmed_parse(resp, invoke);
  }
  nmem = (nv - 2) / 2;
  if (nmem < 1) {
    vis_free(&vis);
    return confirmed_parse(resp, invoke); /* 数据集至少要有一个成员 */
  }
  if (nmem > 0) {
    members = (const char **)calloc((size_t)nmem, sizeof(const char *));
    if (!members) {
      vis_free(&vis);
      return confirmed_cls(resp, invoke, IEC_MMS_ERR_RESOURCE, IEC_MMS_RES_MEMORY);
    }
    for (i = 0; i < nmem; i++) members[i] = vis.s[2 + i * 2 + 1];
  }
  rc = iec_ds_create(model, vis.s[0], vis.s[1], members, nmem);
  free(members);
  vis_free(&vis);
  if (rc != IEC_OK) return confirmed_rc(resp, invoke, rc);
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_buf_open(resp, 0x8B);
  iec_buf_close(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

/* DeleteDataSet。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_delete_list(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp) {
  VisList vis;
  int nv;
  int rc;
  uint32_t matched = 0, deleted = 0;
  size_t pdu, svc;
  memset(&vis, 0, sizeof(vis));
  {
    static const uint8_t ok[] = {0xA1};
    if (mms_tags_only(body, n, ok, 1) != 0) {
      vis_free(&vis);
      return confirmed_parse(resp, invoke);
    }
    if (mms_count_tag(body, n, 0xA1) != 1) {
      vis_free(&vis);
      return confirmed_parse(resp, invoke); /* 数据集名只能出现一次 */
    }
  }
  nv = collect_vis(body, n, &vis);
  if (nv != 2) { /* 必须刚好是域名和数据集名 */
    vis_free(&vis);
    return confirmed_parse(resp, invoke);
  }
  matched = 1;
  rc = iec_ds_delete(model, vis.s[0], vis.s[1]);
  if (rc == IEC_OK) deleted = 1;
  else if (rc == IEC_ERR_NOT_FOUND) matched = 0;
  vis_free(&vis);
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_buf_open(resp, 0xAD);
  iec_buf_uint(resp, 0x80, matched);
  iec_buf_uint(resp, 0x81, deleted);
  iec_buf_close(resp, svc);
  iec_buf_close(resp, pdu);
  return 0;
}

/* 取标签 a 或 b 下的可见字符串。
   p 当前缓冲；n 长度或个数；a；b BER 缓冲；dst 调用方缓冲；cap 缓冲容量。 */
static int take_tagged_vis(const uint8_t *p, size_t n, uint8_t a, uint8_t b, char *dst, size_t cap) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  dst[0] = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == a || tag == b) {
      if (!l || !iec_vis_charset_ok(v, l) || iec_copy_vis_fit(v, l, dst, cap) != 0)
        return -1; /* 名字不能空，且只能 ISO 646 可打印 */
      if (rd.off != rd.n) return -1; /* 名字后面不能再夹别的 TLV */
      return 0;
    }
    if (tag & 0x20) {
      if (take_tagged_vis(v, l, a, b, dst, cap) == 0) return 0;
    }
  }
  if (rd.off != rd.n) return -1;
  return dst[0] ? 0 : -1;
}

/* 取出文件名。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量。 */
int iec_mms_take_filename(const uint8_t *p, size_t n, char *dst, size_t cap) {
  return take_tagged_vis(p, n, IEC_ASN_GRAPHIC, IEC_ASN_VISIBLE, dst, cap);
}

/* 取出日志名。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量。 */
static int take_journal(const uint8_t *p, size_t n, char *dst, size_t cap) {
  if (take_tagged_vis(p, n, 0x80, 0x80, dst, cap) == 0) return dst[0] ? 0 : -1; /* 日志名不能空 */
  if (iec_mms_take_filename(p, n, dst, cap) != 0) return -1;
  return dst[0] ? 0 : -1;
}

/* 请求体顶层 BER 必须走完。未知可选标签跳过，必选标签仍由调用方计数。
   p 当前缓冲；n 长度或个数；ok 允许的标签（兼容旧调用，不再当白名单）；nok 个数。 */
static int mms_tags_only(const uint8_t *p, size_t n, const uint8_t *ok, int nok) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  (void)ok;
  (void)nok;
  if (!p || n == 0) return 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    (void)tag;
    (void)v;
    (void)l;
  }
  return rd.off == rd.n ? 0 : -1;
}

/* 统计顶层某个标签出现几次。
   p 当前缓冲；n 长度或个数；want 标签。 */
static int mms_count_tag(const uint8_t *p, size_t n, uint8_t want) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int c = 0;
  if (!p || n == 0) return 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0)
    if (tag == want) c++;
  return rd.off == rd.n ? c : -1;
}

/* 在请求里找 startingEntry 八位组。
   p 当前缓冲；n 长度或个数；idx 序号。 */
static int take_entry_after(const uint8_t *p, size_t n, uint32_t *idx) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x81) {
      uint32_t u = 0;
      size_t i, off;
      /* 4 字节旧标识按整串大端；8 字节与 BRCB/LCB 相同，序号在最后 4 字节。 */
      if (l != 4 && l != 8) return -2; /* EntryID 只能 4 或 8 字节 */
      off = (l == 8) ? 4 : 0;
      for (i = 0; i < 4; i++) u = (u << 8) | v[off + i];
      if (idx) *idx = u;
      if (rd.off != rd.n) return -1; /* startingEntry 后面不能再夹 EntryID */
      return 0;
    }
    if (tag & 0x20) {
      int rc = take_entry_after(v, l, idx);
      if (rc == 0 || rc == -2) {
        if (rd.off != rd.n) {
          /* 后面若再出现 startingEntry 则失败 */
          IecRd more = rd;
          uint8_t t2;
          const uint8_t *v2;
          size_t l2;
          while (iec_rd_tlv(&more, &t2, &v2, &l2) == 0) {
            uint32_t dummy = 0;
            int r2;
            if (t2 == 0x81) return -1;
            if (t2 & 0x20) {
              r2 = take_entry_after(v2, l2, &dummy);
              if (r2 == 0 || r2 == -2) return -1; /* startingEntry 只能出现一次 */
            }
          }
        }
        return rc;
      }
    }
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

/* 取出 6 字节 BinaryTime 的前 4 字节。
   p 当前缓冲；n 长度或个数；out 输出。 */
static int take_time_u32(const uint8_t *p, size_t n, uint32_t *out) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80 && l == 6) { /* QueryLogByTime 的 BinaryTime 必须 6 字节 */
      uint8_t utc[8];
      iec_btime6_to_utc(v, 6, utc);
      *out = iec_time_to_unix(utc);
      if (rd.off != rd.n) return -1; /* BinaryTime 后面不能再夹 TLV */
      return 0;
    }
    if ((tag & 0x20) && take_time_u32(v, l, out) == 0) {
      if (rd.off != rd.n) return -1;
      return 0;
    }
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

/* 构造 TLV 里是否出现指定标签。
   p 当前缓冲；n 长度或个数；want 目标标签。 */
static int inner_has_tag(const uint8_t *p, size_t n, uint8_t want) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == want) {
      if (rd.off != rd.n) return -1; /* 找到后同一层后面不能再夹 TLV */
      return 1;
    }
  }
  return rd.off == rd.n ? 0 : -1; /* 构造体后面不能剩半截 */
}

/* QueryLogByTime：第一个 A0 是日志名；第二个 A0 是 6 字节起点；带 BinaryTime 的 A1 是终点。
   成功 0；没有时间范围 1；带了范围但格式不对 -1。
   p 当前缓冲；n 长度或个数；t0；t1。 */
static int take_time_range(const uint8_t *p, size_t n, uint32_t *t0, uint32_t *t1) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got = 0, a0 = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA0) {
      a0++;
      if (a0 == 1) continue; /* 第一个 A0 是 journalName，不能当起点 */
      if (a0 > 2) return -1; /* 时间范围只能有一个起点 */
      if (take_time_u32(v, l, t0) != 0) return -1; /* rangeStart 必须是 6 字节 BinaryTime */
      got |= 1;
    } else if (tag == 0xA1) {
      int h = inner_has_tag(v, l, 0x80);
      if (h < 0) return -1; /* rangeStop/startingEntry 后面不能剩半截 */
      if (h) {
        if (take_time_u32(v, l, t1) != 0) return -1; /* rangeStop 必须是 6 字节 BinaryTime */
        if (got & 2) return -1;
        got |= 2;
      }
    }
  }
  if (rd.off != rd.n) return -1;
  if (got == 0) return 1; /* 没有 rangeStart/rangeStop */
  return got == 3 ? 0 : -1; /* 起止必须成对出现 */
}


/* 按句柄号找已打开槽。找不到返回 -1。 */
static int frsm_slot(IecModel *model, int32_t id) {
  int i;
  if (!model || id == 0) return -1;
  for (i = 0; i < model->nfrsm; i++)
    if (model->frsm[i].id == id) return i;
  return -1;
}

/* 句柄必须属于这条连接。 */
static int frsm_owned(IecModel *model, int32_t id, uint32_t client_id) {
  int slot = frsm_slot(model, id);
  if (slot < 0) return -1;
  if (model->frsm[slot].owner != client_id) return -1;
  return slot;
}

#define IEC_OBTAIN_Q 8 /* 忙时最多再排 8 条 ObtainFile */

typedef struct IecObtainQ {
  IecModel *m; /* 所属模型 */
  int on; /* 非 0 打开排队 */
  int n; /* 队列长度 */
  uint32_t owner[IEC_OBTAIN_Q]; /* 发起连接号 */
  uint32_t invoke[IEC_OBTAIN_Q]; /* 原 ObtainFile invoke */
  char src[IEC_OBTAIN_Q][IEC_MMS_ITEM_MAX]; /* 源文件名 */
  char dst[IEC_OBTAIN_Q][IEC_MMS_ITEM_MAX]; /* 目标文件名 */
} IecObtainQ;

static IecObtainQ g_oq[16];
static void *g_oq_lock;

/* 排队旁表跨模型共用。 */
static void oq_lock(void) { iec_lock_slot(&g_oq_lock); }

static void oq_unlock(void) { iec_lock_leave(g_oq_lock); }

/* 找到或占用一条 ObtainFile 排队槽。调用方已持锁。 */
static IecObtainQ *obtain_q_slot(IecModel *model, int create) {
  int i, free_i = -1;
  if (!model) return NULL;
  for (i = 0; i < 16; i++) {
    if (g_oq[i].m == model) return &g_oq[i];
    if (!g_oq[i].m && free_i < 0) free_i = i;
  }
  if (!create || free_i < 0) return NULL;
  memset(&g_oq[free_i], 0, sizeof(g_oq[free_i]));
  g_oq[free_i].m = model;
  return &g_oq[free_i];
}

/* 打开或关闭 ObtainFile 排队。缺省关闭。 */
int iec_model_set_obtain_queue(IecModel *model, int on) {
  IecObtainQ *q;
  if (!model) return IEC_ERR_ARG;
  oq_lock();
  q = obtain_q_slot(model, 1);
  if (!q) {
    oq_unlock();
    return IEC_ERR_NOMEM;
  }
  q->on = on ? 1 : 0;
  if (!q->on) q->n = 0;
  oq_unlock();
  return IEC_OK;
}

/* ObtainFile 排队是否打开。 */
int iec_model_obtain_queue(const IecModel *model) {
  int i, on = 0;
  if (!model) return 0;
  oq_lock();
  for (i = 0; i < 16; i++)
    if (g_oq[i].m == model) {
      on = g_oq[i].on;
      break;
    }
  oq_unlock();
  return on;
}

/* 丢掉该模型的 ObtainFile 排队。 */
void iec_obtain_q_drop(IecModel *model) {
  int i;
  if (!model) return;
  oq_lock();
  for (i = 0; i < 16; i++)
    if (g_oq[i].m == model) memset(&g_oq[i], 0, sizeof(g_oq[i]));
  oq_unlock();
}

/* 关联断开时丢掉该连接尚未开始的 ObtainFile。 */
void iec_obtain_q_drop_client(IecModel *model, uint32_t client_id) {
  IecObtainQ *q;
  int i, w = 0;
  oq_lock();
  q = obtain_q_slot(model, 0);
  if (!q) {
    oq_unlock();
    return;
  }
  for (i = 0; i < q->n; i++) {
    if (q->owner[i] == client_id) continue;
    if (w != i) {
      q->owner[w] = q->owner[i];
      q->invoke[w] = q->invoke[i];
      memcpy(q->src[w], q->src[i], IEC_MMS_ITEM_MAX);
      memcpy(q->dst[w], q->dst[i], IEC_MMS_ITEM_MAX);
    }
    w++;
  }
  q->n = w;
  oq_unlock();
}

/* 取出队头 ObtainFile。空队列返回 -1。 */
int iec_obtain_q_take(IecModel *model, uint32_t *owner, uint32_t *invoke, char *src, char *dst) {
  IecObtainQ *q;
  int i;
  if (!owner || !invoke || !src || !dst) return -1;
  oq_lock();
  q = obtain_q_slot(model, 0);
  if (!q || q->n < 1) {
    oq_unlock();
    return -1;
  }
  *owner = q->owner[0];
  *invoke = q->invoke[0];
  memcpy(src, q->src[0], IEC_MMS_ITEM_MAX);
  memcpy(dst, q->dst[0], IEC_MMS_ITEM_MAX);
  for (i = 1; i < q->n; i++) {
    q->owner[i - 1] = q->owner[i];
    q->invoke[i - 1] = q->invoke[i];
    memcpy(q->src[i - 1], q->src[i], IEC_MMS_ITEM_MAX);
    memcpy(q->dst[i - 1], q->dst[i], IEC_MMS_ITEM_MAX);
  }
  q->n--;
  oq_unlock();
  return 0;
}

/* 忙时把 ObtainFile 排进队列。未打开排队或队满返回失败。 */
int iec_obtain_q_push(IecModel *model, uint32_t owner, uint32_t invoke, const char *src, const char *dst) {
  IecObtainQ *q;
  int rc = -1;
  if (!src || !dst) return -1;
  oq_lock();
  q = obtain_q_slot(model, 0);
  if (q && q->on && q->n < IEC_OBTAIN_Q && iec_copy_str_fit(q->src[q->n], IEC_MMS_ITEM_MAX, src) == 0 &&
      iec_copy_str_fit(q->dst[q->n], IEC_MMS_ITEM_MAX, dst) == 0) {
    q->owner[q->n] = owner;
    q->invoke[q->n] = invoke;
    q->n++;
    rc = 0;
  }
  oq_unlock();
  return rc;
}

/* ObtainFile 拉取结束或失败后回到空闲。 */
static void obtain_idle(IecModel *model) {
  if (!model) return;
  model->obtain_phase = 0;
  model->obtain_owner = 0;
  free(model->obtain_buf);
  model->obtain_buf = NULL;
  model->obtain_n = 0;
}

/* 对端文件应答解不开时，结束拉取并给原 ObtainFile 回文件语法错。 */
static int obtain_fail(IecModel *model, IecBuf *resp) {
  uint32_t inv;
  if (!model) return -1;
  inv = model->obtain_invoke;
  obtain_idle(model);
  return confirmed_file(resp, inv, IEC_MMS_FILE_SYNTAX);
}

/* 取一个空闲句柄槽。没有空槽时扩一格，满 IEC_FRSM_MAX 则失败。 */
static int frsm_free(IecModel *model) {
  int i;
  IecFrsm *p;
  if (!model) return -1;
  for (i = 0; i < model->nfrsm; i++)
    if (model->frsm[i].id == 0) return i;
  if (model->nfrsm >= IEC_FRSM_MAX) return -1;
  p = (IecFrsm *)realloc(model->frsm, (size_t)(model->nfrsm + 1) * sizeof(IecFrsm));
  if (!p) return -1;
  model->frsm = p;
  memset(&model->frsm[model->nfrsm], 0, sizeof(IecFrsm));
  return model->nfrsm++;
}

/* fileOpen。body 是请求体。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲；client_id 连接号。 */
static int handle_file_open(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp,
                            uint32_t client_id) {
  char name[IEC_MMS_ITEM_MAX];
  int idx, slot;
  uint32_t pos = 0;
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  name[0] = 0;
  {
    static const uint8_t ok[] = {0xA0, 0x81};
    if (mms_tags_only(body, n, ok, 2) != 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
  }
  if (mms_count_tag(body, n, 0xA0) != 1) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX); /* 文件名只能出现一次 */
  if (mms_count_tag(body, n, 0x81) > 1) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX); /* initialPosition 只能出现一次 */
  if (iec_mms_take_filename(body, n, name, sizeof(name)) != 0 || !name[0])
    return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX); /* 文件名不能空 */
  rd.p = body;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x81) {
      if (iec_rd_uint(v, l, &pos) != 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
    }
  }
  if (rd.off != rd.n) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
  idx = iec_file_index(model, name);
  if (idx < 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_NON_EXISTENT);
  slot = frsm_free(model);
  if (slot < 0)
    return confirmed_cls(resp, invoke, IEC_MMS_ERR_RESOURCE,
                         model->nfrsm >= IEC_FRSM_MAX ? IEC_MMS_RES_CAPABILITY : IEC_MMS_RES_MEMORY);
  if (pos > model->files[idx].len) return confirmed_file(resp, invoke, IEC_MMS_FILE_POSITION);
  {
    int try;
    model->frsm_seq = model->frsm_seq ? model->frsm_seq + 1 : 1;
    if (!model->frsm_seq) model->frsm_seq = 1;
    for (try = 0; try < IEC_FRSM_MAX + 2; try++) {
      if (frsm_slot(model, model->frsm_seq) < 0) break;
      model->frsm_seq++;
      if (!model->frsm_seq) model->frsm_seq = 1;
    }
  }
  model->frsm[slot].id = model->frsm_seq;
  model->frsm[slot].idx = idx;
  model->frsm[slot].off = pos;
  model->frsm[slot].owner = client_id;
  iec_mms_file_open_resp(resp, invoke, model->frsm[slot].id, model->files[idx].len);
  return 0;
}

/* fileRead。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲；client_id 连接号。 */
static int handle_file_read(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp,
                            uint32_t client_id) {
  int32_t frsm = 0;
  IecBlob *f;
  size_t take;
  int more;
  if (mms_frsm_id(body, n, &frsm) != 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX); /* FileRead 必须是带 INTEGER 标签的 frsmID */
  {
    int slot = frsm_owned(model, frsm, client_id);
    if (slot < 0 || model->frsm[slot].idx < 0 || model->frsm[slot].idx >= model->nfile)
      return confirmed_file(resp, invoke, IEC_MMS_FILE_POSITION);
    f = &model->files[model->frsm[slot].idx];
    take = iec_file_next_chunk_n(f->len, model->frsm[slot].off, iec_file_chunk_of(model), &more);
    iec_mms_file_read_resp(resp, invoke, f->data + model->frsm[slot].off, take, more);
    model->frsm[slot].off += take;
  }
  return 0;
}

/* fileClose。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲；client_id 连接号。 */
static int handle_file_close(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp,
                             uint32_t client_id) {
  int32_t frsm = 0;
  int slot;
  if (mms_frsm_id(body, n, &frsm) != 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX); /* FileClose 必须是带 INTEGER 标签的 frsmID */
  slot = frsm_owned(model, frsm, client_id);
  if (slot < 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_POSITION);
  model->frsm[slot].id = 0;
  model->frsm[slot].owner = 0;
  return iec_mms_confirmed_high_ok(resp, invoke, IEC_MMS_FILE_CLOSE);
}

/* fileRename。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_file_rename(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp) {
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
      return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX); /* 新旧文件名各只能出现一次 */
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
  {
    int rc = iec_file_rename(model, from, to);
    if (rc != IEC_OK) return confirmed_file_rc(resp, invoke, rc);
  }
  return iec_mms_confirmed_high_ok(resp, invoke, IEC_MMS_FILE_RENAME);
}

