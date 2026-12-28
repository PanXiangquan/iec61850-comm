/* mms.c：标签、名字与替代访问解析。 */
/* MMS 服务端：确认请求分发。读、写、名字列表、文件、日志。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IEC_MMS_PAGE_BYTES 62000 /* 一页应答给 moreFollows 和外层长度留余量，避免超过协商 PDU */

static int mms_tags_only(const uint8_t *p, size_t n, const uint8_t *ok, int nok);
/* 统计顶层某个标签出现几次。 */
static int mms_count_tag(const uint8_t *p, size_t n, uint8_t want);
/* 成功 AccessResult 必须是 MMS Data 标签。 */
static int mms_data_tag(uint8_t tag);
/* 写请求 Data 必须刚好是若干条 MMS Data TLV。 */
static int mms_write_data_ok(const uint8_t *p, size_t n);
/* FileRead/FileClose 请求体必须正好是一个 INTEGER frsmID。 */
static int mms_frsm_id(const uint8_t *p, size_t n, int32_t *out);

/* 本页再塞一条会超过条数或长度时停，moreFollows 让客户端继续。 */
static int page_would_full(const IecBuf *resp, int sent) {
  if (sent >= IEC_MMS_PAGE) return 1;
  if (sent > 0 && resp && resp->len > IEC_MMS_PAGE_BYTES) return 1;
  return 0;
}

/* 从写请求里取出 Data。变量表名时第一段 A0 就是值，变量列表时第二段才是。
   spec；n 长度或个数；data 字节内容；data_n data 长度。 */
static int parse_write_data(const uint8_t *spec, size_t n, const uint8_t **data, size_t *data_n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int a0 = 0;
  int list_name = 0;
  rd.p = spec;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA1 && a0 == 0) list_name = 1; /* 先看到 listName，后面第一个 A0 才是 Data */
    if (tag == 0xA0) {
      a0++;
      if (!*data && ((list_name && a0 == 1) || (!list_name && a0 == 2))) {
        *data = v;
        *data_n = l;
      }
    }
  }
  if (rd.off != rd.n) return -1;
  if (!*data) return -1;
  return mms_write_data_ok(*data, *data_n); /* 写入 Data 必须是若干条 MMS Data */
}

/* 成功写入的 Data 标签。ENUMERATED 0x0A 也收下。 */
static int mms_data_tag(uint8_t tag) {
  return tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_BITSTR || tag == IEC_MMS_DATA_INT ||
         tag == IEC_MMS_DATA_UINT || tag == IEC_MMS_DATA_FLOAT || tag == IEC_MMS_DATA_OCTET ||
         tag == IEC_MMS_DATA_VIS || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_UTC ||
         tag == IEC_MMS_DATA_BTIME || tag == IEC_MMS_DATA_ARRAY || tag == IEC_MMS_DATA_STRUCT ||
         tag == IEC_ASN_ENUMERATED;
}

/* 写请求 Data 必须刚好是若干条 MMS Data TLV。
   p/n Data 内容。 */
static int mms_write_data_ok(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int c = 0;
  if (!p && n) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (!mms_data_tag(tag)) return -1;
    c++;
  }
  if (rd.off != rd.n || c < 1) return -1;
  return 0;
}

/* 可增长的可见字符串表。CreateDataSet / 多变量读写不能截在固定条数。 */
typedef struct {
  char (*s)[IEC_MMS_ITEM_MAX]; /* 各条可见字符串 */
  int n; /* 个数。 */
  int cap; /* 容量。 */
  int err; /* 错误文本或错误标志。 */
} VisList;

/* 释放可见字符串表。 */
static void vis_free(VisList *L) {
  if (!L) return;
  free(L->s);
  L->s = NULL;
  L->n = L->cap = L->err = 0;
}

/* 向可见字符串表追加一项。 */
static int vis_add(VisList *L, const uint8_t *v, size_t l) {
  char (*p)[IEC_MMS_ITEM_MAX];
  if (!L || L->err) return -1;
  if (!v || l >= IEC_MMS_ITEM_MAX) {
    L->err = 1;
    return -1;
  }
  if (L->n >= L->cap) {
    int cap = L->cap ? L->cap * 2 : 32;
    p = (char (*)[IEC_MMS_ITEM_MAX])realloc(L->s, (size_t)cap * sizeof(*p));
    if (!p) {
      L->err = 1;
      return -1;
    }
    L->s = p;
    L->cap = cap;
  }
  if (!l || !iec_vis_charset_ok(v, l) || iec_copy_vis_fit(v, l, L->s[L->n], IEC_MMS_ITEM_MAX) != 0) {
    L->err = 1; /* 数据集名和成员名不能空，且只能 ISO 646 可打印 */
    return -1;
  }
  L->n++;
  return 0;
}

/* 收集可见字符串，深度优先。
   p 当前缓冲；n 长度或个数；L 输出表。 */
static int collect_vis(const uint8_t *p, size_t n, VisList *L) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == IEC_ASN_VISIBLE || tag == IEC_ASN_GRAPHIC) {
      if (vis_add(L, v, l) != 0) return -1;
    } else if (tag & 0x20) {
      if (collect_vis(v, l, L) < 0) return -1; /* 成功时返回已收集条数，不能当成失败 */
    } else {
      return -1; /* 数据集名和成员名只能是可见/图形字符串 */
    }
  }
  if (rd.off != rd.n) return -1;
  return L->err ? -1 : L->n;
}

/* 确认错误 PDU。invoke 是请求序号；cls/code 见 IEC_MMS_ERR_* 与各类码。 */
static int confirmed_cls(IecBuf *resp, uint32_t invoke, uint32_t cls, uint32_t code) {
  return iec_mms_confirmed_error(resp, invoke, cls, code);
}

/* 找不到命名对象、数据集或日志。 */
static int confirmed_error(IecBuf *resp, uint32_t invoke) {
  return confirmed_cls(resp, invoke, IEC_MMS_ERR_ACCESS, IEC_MMS_ACCESS_OBJ_NON_EXISTENT);
}

/* 请求体或缺名字，按 definition/invalid-address。 */
static int confirmed_parse(IecBuf *resp, uint32_t invoke) {
  return confirmed_cls(resp, invoke, IEC_MMS_ERR_DEFINITION, IEC_MMS_DEF_INVALID_ADDRESS);
}

/* 装置侧 IEC_ERR_* 映到 ConfirmedError 类/码。 */
static int confirmed_rc(IecBuf *resp, uint32_t invoke, int rc) {
  if (rc == IEC_ERR_NOMEM) return confirmed_cls(resp, invoke, IEC_MMS_ERR_RESOURCE, IEC_MMS_RES_MEMORY);
  if (rc == IEC_ERR_STATE) return confirmed_cls(resp, invoke, IEC_MMS_ERR_DEFINITION, IEC_MMS_DEF_OBJ_EXISTS);
  if (rc == IEC_ERR_ARG || rc == IEC_ERR_PARSE) return confirmed_parse(resp, invoke);
  if (rc == IEC_ERR_NOT_FOUND) return confirmed_error(resp, invoke);
  return confirmed_cls(resp, invoke, IEC_MMS_ERR_SERVICE, IEC_MMS_SVC_STATE_CONFLICT);
}

/* 文件服务错误。 */
static int confirmed_file(IecBuf *resp, uint32_t invoke, uint32_t code) {
  return confirmed_cls(resp, invoke, IEC_MMS_ERR_FILE, code);
}

/* 文件操作的 IEC_ERR_*。 */
static int confirmed_file_rc(IecBuf *resp, uint32_t invoke, int rc) {
  if (rc == IEC_ERR_NOT_FOUND) return confirmed_file(resp, invoke, IEC_MMS_FILE_NON_EXISTENT);
  if (rc == IEC_ERR_STATE) return confirmed_file(resp, invoke, IEC_MMS_FILE_DUPLICATE);
  if (rc == IEC_ERR_NOMEM) return confirmed_file(resp, invoke, IEC_MMS_FILE_NO_SPACE);
  if (rc == IEC_ERR_ARG) return confirmed_file(resp, invoke, IEC_MMS_FILE_SYNTAX);
  return confirmed_file(resp, invoke, IEC_MMS_FILE_DENIED);
}

/* MMS Reject。reason 见 IEC_MMS_REJECT_*。
   resp 响应缓冲；invoke invokeID；reason 触发原因。 */
int iec_mms_reject_pdu(IecBuf *resp, uint32_t invoke, uint32_t reason) {
  size_t pdu = iec_buf_open(resp, IEC_MMS_PDU_REJECT);
  iec_buf_uint(resp, 0x80, invoke);
  iec_buf_uint(resp, 0x81, reason);
  iec_buf_close(resp, pdu);
  return 0;
}

/* 可增长的 MMS 名表。GetNameList 不能在 128 条处静默丢掉。 */
typedef struct {
  char (*item)[IEC_MMS_ITEM_MAX]; /* 各条 MMS 名 */
  int n; /* 个数。 */
  int cap; /* 容量。 */
  int err; /* 错误文本或错误标志。 */
} NameList;

/* 释放名字表。 */
static void names_free(NameList *L) {
  if (!L) return;
  free(L->item);
  L->item = NULL;
  L->n = L->cap = L->err = 0;
}

/* 名字去重后追加。 */
static void append_name(NameList *L, const char *s);

/* 把控制块名追加进 GetNameList 表。 */
static int names_put(void *u, const char *item) {
  NameList *nl = (NameList *)u;
  append_name(nl, item);
  return nl->err ? -1 : 0;
}

/* 名字去重后追加。超长或 malloc 失败记下 err，不截断。 */
static void append_name(NameList *L, const char *s) {
  int i;
  char (*p)[IEC_MMS_ITEM_MAX];
  if (!L || !s || L->err) return;
  for (i = 0; i < L->n; i++)
    if (strcmp(L->item[i], s) == 0) return;
  if (L->n >= L->cap) {
    int cap = L->cap ? L->cap * 2 : 64;
    p = (char (*)[IEC_MMS_ITEM_MAX])realloc(L->item, (size_t)cap * sizeof(*p));
    if (!p) {
      L->err = 1;
      return;
    }
    L->item = p;
    L->cap = cap;
  }
  if (iec_copy_str_fit(L->item[L->n], IEC_MMS_ITEM_MAX, s) != 0) {
    L->err = 1;
    return;
  }
  L->n++;
}

/* 拼 LN$FC$名。装不下返回 -1，不截断。
   dst 调用方缓冲；cap 缓冲容量；ln 逻辑节点名；fc 功能约束；name 名字。 */
static int mms_path(char *dst, size_t cap, const char *ln, int fc, const char *name) {
  int w;
  if (!dst || cap == 0) return -1;
  w = snprintf(dst, cap, "%s$%s$%s", ln ? ln : "", iec_fc_name(fc), name ? name : "");
  if (w < 0 || (size_t)w >= cap) {
    dst[0] = 0;
    return -1;
  }
  return 0;
}

/* 7-2 GetAllDataValues / GetAllDataDefinition 只要数据对象，不要报告/GOOSE/SV/日志/SGCB。 */
static int mms_item_is_data(const char *item) {
  if (!item) return 0;
  if (iec_item_has_fc(item, IEC_FC_BR) || iec_item_has_fc(item, IEC_FC_RP) || iec_item_has_fc(item, IEC_FC_LG) ||
      iec_item_has_fc(item, IEC_FC_GO) || iec_item_has_fc(item, IEC_FC_MS) || iec_item_has_fc(item, IEC_FC_US))
    return 0;
  if (iec_item_has_fc(item, IEC_FC_SP) && strstr(item, "SGCB")) return 0;
  return 1;
}

/* 列出 LN$FC$DO，不是每一个叶子。
   model 模型句柄；domain MMS 域名；L 输出表。 */
static int collect_names(IecModel *model, const char *domain, NameList *L) {
  IecLd *ld = NULL;
  IecNode *ln;
  int i;
  for (i = 0; i < model->nld; i++) {
    if (strcmp(model->lds[i].domain, domain) == 0 || strcmp(model->lds[i].inst, domain) == 0) ld = &model->lds[i];
  }
  if (!ld) return 0;
  for (ln = ld->lns; ln; ln = ln->next) {
    IecNode *d;
    for (d = ln->child; d; d = d->next) {
      IecNode *c;
      char seen[32][4];
      int ns = 0;
      for (c = d->child; c; c = c->next) {
        int k, already = 0;
        if (!c->fc[0]) continue;
        if (strlen(c->fc) >= sizeof(seen[0])) {
          L->err = 1;
          continue;
        }
        for (k = 0; k < ns; k++)
          if (strcmp(seen[k], c->fc) == 0) already = 1;
        if (already) continue;
        if (ns >= 32) {
          L->err = 1; /* 同一 DO 的 FC 种类超过去重表，整次列表失败 */
          continue;
        }
        snprintf(seen[ns++], 4, "%s", c->fc);
        {
          char item[IEC_MMS_ITEM_MAX];
          int w = snprintf(item, sizeof(item), "%s$%s$%s", ln->name, c->fc, d->name);
          if (w < 0 || (size_t)w >= sizeof(item)) L->err = 1;
          else append_name(L, item);
        }
      }
      if (iec_can_substitute(d)) {
        char item[IEC_MMS_ITEM_MAX];
        if (mms_path(item, sizeof(item), ln->name, IEC_FC_SV, d->name) != 0) L->err = 1;
        else append_name(L, item);
      }
    }
  }
  if (iec_cb_list_vars(model, domain, names_put, L) != 0) L->err = 1; /* 控制块名和当前版本属性 */
  return L->err ? -1 : L->n;
}

/* 列出 LN$数据集名。
   model 模型句柄；domain MMS 域名；L 输出表。 */
static int collect_ds_names(IecModel *model, const char *domain, NameList *L) {
  IecLd *ld = NULL;
  int i;
  for (i = 0; i < model->nld; i++) {
    if (strcmp(model->lds[i].domain, domain) == 0 || strcmp(model->lds[i].inst, domain) == 0) ld = &model->lds[i];
  }
  if (!ld) return 0;
  for (i = 0; i < model->nset; i++) {
    IecDataSet *ds = model->sets[i];
    char item[IEC_MMS_ITEM_MAX];
    if (ds->ld != ld || !ds->name) continue;
    {
      int w = snprintf(item, sizeof(item), "%s$%s", ds->ln && ds->ln->name ? ds->ln->name : "LLN0", ds->name);
      if (w < 0 || (size_t)w >= sizeof(item)) L->err = 1;
      else append_name(L, item);
    }
  }
  return L->err ? -1 : L->n;
}

/* 把数据集各成员编进访问结果列表。
   model 模型句柄；ds 数据集；out 输出。 */
static int encode_dataset(IecModel *model, IecDataSet *ds, IecBuf *out) {
  int i;
  (void)model;
  if (!ds) return -1;
  for (i = 0; i < ds->nmem; i++) {
    IecNode *n = ds->mem[i];
    const char *fc = iec_ds_fc_at(ds, i);
    if (!n || iec_encode_data(out, n, fc, n->kind == IEC_KIND_STRUCT || !n->fc[0]) != IEC_OK) return -1;
  }
  for (i = 0; i < ds->nmem; i++)
    if (ds->mem[i]) iec_node_consume_transient(ds->mem[i]); /* 读完脉冲对象回到缺省 */
  return 0;
}

/* 控制块 MMS 读写。不是该控制块时返回 1，这样可以按表往下试，后面加 USVCB 以外的块只加一行。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；encoded；mms_err；client_id 客户端编号。 */
typedef int (*IecCbMmsFn)(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
                          IecBuf *encoded, int *mms_err, uint32_t client_id);
/* 处理报告控制块的 MMS 读写。 */
static int cb_rcb(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  return iec_rcb_mms(m, item, w, d, n, cid, e, err);
}
/* 处理定值组控制块的 MMS 读写。 */
static int cb_sg(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  return iec_sg_mms(m, item, w, d, n, e, err, cid);
}
/* 处理 GOOSE 控制块的 MMS 读写。 */
static int cb_goose(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  (void)cid;
  return iec_goose_mms(m, item, w, d, n, e, err);
}
/* 处理采样值控制块的 MMS 读写。 */
static int cb_sv(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  return iec_sv_mms(m, item, w, d, n, cid, e, err);
}
/* 处理日志控制块的 MMS 读写。 */
static int cb_lcb(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  (void)cid;
  return iec_lcb_mms(m, item, w, d, n, e, err);
}
/* 处理取代相关的 MMS 读写。 */
static int cb_sub(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  (void)cid;
  return iec_sub_mms(m, item, w, d, n, e, err);
}

/* 按对象名分派控制块 MMS 访问。 */
static int run_cb_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n, IecBuf *encoded,
                      int *mms_err, uint32_t client_id) {
  static const IecCbMmsFn kFn[] = {cb_rcb, cb_sg, cb_goose, cb_sv, cb_lcb, cb_sub};
  int i, hit = 1;
  for (i = 0; i < (int)(sizeof(kFn) / sizeof(kFn[0])) && hit == 1; i++)
    hit = kFn[i](model, item, is_write, data, data_n, encoded, mms_err, client_id);
  return hit;
}

/* 这一域上是否真有 SGCB。不是 SGCB 路径时为真。
   model 模型句柄；domain MMS 域名；item MMS 对象名。 */
static int sgcb_ok(IecModel *model, const char *domain, const char *item) {
  if (!item || !strstr(item, "$SP$SGCB")) return 1;
  return iec_ld_has_sgcb(model, iec_ld_of_domain(model, domain));
}

/* 对象名是否控制块路径。 */
static int item_is_cb(const char *item) {
  if (!item) return 0;
  return strstr(item, "$BR$") || strstr(item, "$RP$") || strstr(item, "$GO$") || strstr(item, "$MS$") ||
         strstr(item, "$US$") || strstr(item, "$LG$") || strstr(item, "$SP$SGCB");
}

/* GOOSE/SV 控制块。GSEDir 也能读 GOOSE。 */
static int item_is_gse(const char *item) {
  return item && (strstr(item, "$GO$") || strstr(item, "$MS$") || strstr(item, "$US$"));
}

/* 读这一项是否被 SCL Services 允许。 */
static int svc_can_read(IecModel *model, const char *domain, const char *item) {
  if (!model || !item) return 0;
  if (iec_dollar_count(item) == 1 && iec_ds_by_item(model, domain, item)) return (model->svc & IEC_SVC_GETDS) != 0;
  if (item_is_cb(item)) {
    if (model->svc & IEC_SVC_GETCB) return 1;
    return item_is_gse(item) && (model->svc & IEC_SVC_GSEDIR);
  }
  return (model->svc & IEC_SVC_RW) != 0;
}

/* 写这一项是否被 SCL Services 允许。控制块写跟对应 CB 服务，数据写跟 ReadWrite。 */
static int svc_can_write(IecModel *model, const char *domain, const char *item) {
  if (!model || !item) return 0;
  if (iec_dollar_count(item) == 1 && iec_ds_by_item(model, domain, item)) return (model->svc & IEC_SVC_SETDS) != 0;
  if (item_is_cb(item)) {
    if (strstr(item, "$BR$") || strstr(item, "$RP$")) return (model->svc & IEC_SVC_REPORT) != 0;
    if (strstr(item, "$GO$")) return (model->svc & IEC_SVC_GOOSE) != 0;
    if (strstr(item, "$MS$") || strstr(item, "$US$")) return (model->svc & IEC_SVC_SV) != 0;
    if (strstr(item, "$LG$")) return (model->svc & IEC_SVC_LOG) != 0;
    if (strstr(item, "$SP$SGCB")) return (model->svc & IEC_SVC_SG) != 0;
    return 0;
  }
  return (model->svc & IEC_SVC_RW) != 0;
}

/* 把一份变量访问结果写进已打开的列表。
   model 模型句柄；domain MMS 域名；item MMS 对象名；client_id 客户端编号；resp 响应缓冲。 */
static void encode_read_result(IecModel *model, const char *domain, const char *item, uint32_t client_id, IecBuf *resp) {
  if (!svc_can_read(model, domain, item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  if (!sgcb_ok(model, domain, item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST); /* 没有 SettingControl 的 LD 上没有 SGCB */
    return;
  }
  IecNode *node = NULL;
  char fc[4];
  int mms_err = IEC_MMS_DA_NONEXIST;
  if (!strchr(item, '$')) {
    NameList names;
    int count, i;
    IecBuf data;
    memset(&data, 0, sizeof(data));
    memset(&names, 0, sizeof(names));
    count = collect_names(model, domain, &names);
    if (count < 0) {
      names_free(&names);
      iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
      return;
    }
    for (i = 0; i < count; i++) {
      size_t nln = strlen(item);
      IecNode *nd = NULL;
      char fci[4];
      if (strncmp(names.item[i], item, nln) != 0 || names.item[i][nln] != '$') continue;
      if (!mms_item_is_data(names.item[i])) continue;
      if (iec_model_lookup_mms(model, domain, names.item[i], &nd, fci, sizeof(fci)) != IEC_OK || !nd) {
        iec_buf_free(&data);
        names_free(&names);
        iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
        return;
      }
      if (iec_encode_data(&data, nd, fci, nd->kind == IEC_KIND_STRUCT) != IEC_OK) {
        iec_buf_free(&data);
        names_free(&names);
        iec_buf_uint(resp, 0x80, IEC_MMS_DA_TYPE);
        return;
      }
    }
    for (i = 0; i < count; i++) {
      size_t nln = strlen(item);
      IecNode *nd = NULL;
      char fci[4];
      if (strncmp(names.item[i], item, nln) != 0 || names.item[i][nln] != '$') continue;
      if (!mms_item_is_data(names.item[i])) continue;
      if (iec_model_lookup_mms(model, domain, names.item[i], &nd, fci, sizeof(fci)) == IEC_OK && nd)
        iec_node_consume_transient(nd);
    }
    names_free(&names);
    if (data.len) iec_buf_bytes(resp, data.data, data.len);
    iec_buf_free(&data);
    return;
  }
  if (iec_dollar_count(item) == 1) {
    IecDataSet *ds = iec_ds_by_item(model, domain, item);
    IecBuf data;
    memset(&data, 0, sizeof(data));
    if (!ds) iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    else if (encode_dataset(model, ds, &data) != 0) iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
    else iec_buf_bytes(resp, data.data, data.len);
    iec_buf_free(&data);
    return;
  }
  {
    IecBuf data;
    int hit;
    memset(&data, 0, sizeof(data));
    hit = run_cb_mms(model, item, 0, NULL, 0, &data, &mms_err, 0);
    if (hit == 1) hit = iec_cb_mms(model, domain, item, 0, NULL, 0, &data, &mms_err, client_id);
    if (hit == 0) iec_buf_bytes(resp, data.data, data.len);
    else if (hit < 0) iec_buf_uint(resp, 0x80, (uint32_t)mms_err);
    else if (iec_model_lookup_mms(model, domain, item, &node, fc, sizeof(fc)) == IEC_OK && node) {
      if (node->name && strcmp(node->name, "SBO") == 0 && strcmp(fc, "CO") == 0) {
        char ref[IEC_OBJREF_MAX];
        if (iec_sbo_take(model, node, client_id, ref, sizeof(ref)) != 0) iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
        else iec_buf_vis(&data, 0x8A, ref);
        iec_buf_bytes(resp, data.data, data.len);
      } else if (iec_encode_data(&data, node, fc, node->kind == IEC_KIND_STRUCT) == IEC_OK) {
        iec_buf_bytes(resp, data.data, data.len);
        iec_node_consume_transient(node); /* 读完脉冲对象回到缺省 */
      } else
        iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
    } else {
      iec_buf_uint(resp, 0x80, (uint32_t)mms_err);
    }
    iec_buf_free(&data);
  }
}

#define IEC_ALT_MAX 8  /* 备用访问嵌套上限。 */
#define IEC_ALT_INDEX 1 /* 数组下标 */
#define IEC_ALT_RANGE 2 /* 数组区间 */
#define IEC_ALT_ALL 3   /* 整个数组 */
#define IEC_ALT_COMP 4  /* 结构成员 */

typedef struct {
  int kind; /* 种类。 */
  uint32_t index; /* 下标。 */
  uint32_t count; /* 个数。 */
  char comp[65]; /* 结构成员名。 */
} IecAltSel;

typedef struct {
  char domain[IEC_MMS_DOMAIN_MAX]; /* MMS 域名。 */
  char item[IEC_MMS_ITEM_MAX]; /* MMS 对象名。 */
  int nalt; /* 备用访问层数。 */
  IecAltSel alt[IEC_ALT_MAX]; /* 备用访问选择。 */
} IecVarAcc;

/* 从 ObjectName 取出域名和条目名。
   p；n；domain；dcap；item；icap。 */
static int parse_obj_name(const uint8_t *p, size_t n, char *domain, size_t dcap, char *item, size_t icap) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int gotd = 0, goti = 0;
  if (!p) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag & 0x20) {
      if (gotd || goti) return -1;
      if (parse_obj_name(v, l, domain, dcap, item, icap) != 0) return -1;
      gotd = goti = 1;
    } else if (tag == IEC_ASN_VISIBLE) {
      if (!l || !iec_vis_charset_ok(v, l)) return -1; /* 对象名不能空，且只能 ISO 646 可打印 */
      if (!gotd) {
        if (iec_copy_vis_fit(v, l, domain, dcap) != 0) return -1;
        gotd = 1;
      } else if (!goti) {
        if (iec_copy_vis_fit(v, l, item, icap) != 0) return -1;
        goti = 1;
      } else
        return -1;
    } else
      return -1; /* 对象名里不能夹其它标签 */
  }
  if (rd.off != rd.n) return -1;
  return (gotd && goti) ? 0 : -1;
}

/* 解析一条 AlternateAccess CHOICE。 */
static int parse_alt_choice(uint8_t tag, const uint8_t *v, size_t l, IecVarAcc *va);

/* AlternateAccess 是 CHOICE 序列。named 后面可再跟 access。
   p；n；va 正在填的变量。 */
static int parse_alt_list(const uint8_t *p, size_t n, IecVarAcc *va) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  if (!p || !va) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (parse_alt_choice(tag, v, l, va) != 0) return -1;
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* 记下一条 AlternateAccessSelection。超过 8 层失败。 */
static int alt_push(IecVarAcc *va, int kind, uint32_t index, uint32_t count, const char *comp) {
  IecAltSel *s;
  if (!va || va->nalt >= IEC_ALT_MAX) return -1;
  s = &va->alt[va->nalt];
  memset(s, 0, sizeof(*s));
  s->kind = kind;
  s->index = index;
  s->count = count;
  if (comp && iec_copy_str_fit(s->comp, sizeof(s->comp), comp) != 0) return -1;
  va->nalt++;
  return 0;
}

