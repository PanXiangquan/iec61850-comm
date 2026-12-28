/* MMS 服务端：确认请求分发。读、写、名字列表、文件、日志。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IEC_MMS_PAGE_BYTES 62000 /* 一页应答给 moreFollows 和外层长度留余量，避免超过协商 PDU */

static int mms_tags_only(const uint8_t *p, size_t n, const uint8_t *ok, int nok);
static int mms_count_tag(const uint8_t *p, size_t n, uint8_t want);
static int mms_data_tag(uint8_t tag);
static int mms_write_data_ok(const uint8_t *p, size_t n);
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
  char (*s)[IEC_MMS_ITEM_MAX];
  int n;
  int cap;
  int err;
} VisList;

static void vis_free(VisList *L) {
  if (!L) return;
  free(L->s);
  L->s = NULL;
  L->n = L->cap = L->err = 0;
}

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
  char (*item)[IEC_MMS_ITEM_MAX];
  int n;
  int cap;
  int err;
} NameList;

static void names_free(NameList *L) {
  if (!L) return;
  free(L->item);
  L->item = NULL;
  L->n = L->cap = L->err = 0;
}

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
static int cb_rcb(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  return iec_rcb_mms(m, item, w, d, n, cid, e, err);
}
static int cb_sg(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  return iec_sg_mms(m, item, w, d, n, e, err, cid);
}
static int cb_goose(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  (void)cid;
  return iec_goose_mms(m, item, w, d, n, e, err);
}
static int cb_sv(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  return iec_sv_mms(m, item, w, d, n, cid, e, err);
}
static int cb_lcb(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  (void)cid;
  return iec_lcb_mms(m, item, w, d, n, e, err);
}
static int cb_sub(IecModel *m, const char *item, int w, const uint8_t *d, size_t n, IecBuf *e, int *err, uint32_t cid) {
  (void)cid;
  return iec_sub_mms(m, item, w, d, n, e, err);
}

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

#define IEC_ALT_MAX 8
#define IEC_ALT_INDEX 1 /* 数组下标 */
#define IEC_ALT_RANGE 2 /* 数组区间 */
#define IEC_ALT_ALL 3   /* 整个数组 */
#define IEC_ALT_COMP 4  /* 结构成员 */

typedef struct {
  int kind;
  uint32_t index;
  uint32_t count;
  char comp[65];
} IecAltSel;

typedef struct {
  char domain[IEC_MMS_DOMAIN_MAX];
  char item[IEC_MMS_ITEM_MAX];
  int nalt;
  IecAltSel alt[IEC_ALT_MAX];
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

/* 解析 indexRange。lowIndex / numberOfElements 可以是上下文标签或 INTEGER。 */
static int parse_index_range(const uint8_t *p, size_t n, uint32_t *low, uint32_t *cnt) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int gotl = 0, gotn = 0;
  if (!p || !low || !cnt) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    uint32_t u = 0;
    if (iec_rd_uint(v, l, &u) != 0) return -1;
    if (!gotl && (tag == 0x80 || tag == 0x02)) {
      *low = u;
      gotl = 1;
    } else if (!gotn && (tag == 0x81 || tag == 0x02)) {
      *cnt = u;
      gotn = 1;
    } else
      return -1;
  }
  if (rd.off != rd.n || !gotl || !gotn) return -1;
  return 0;
}

/* 解析一条 AlternateAccess CHOICE。 */
static int parse_alt_choice(uint8_t tag, const uint8_t *v, size_t l, IecVarAcc *va) {
  IecRd rd;
  uint8_t t2;
  const uint8_t *v2;
  size_t l2;
  uint32_t u = 0, low = 0, cnt = 0;
  char comp[65];
  if (!va) return -1;
  if (tag == 0x82 || tag == 0x02) { /* index */
    if (iec_rd_uint(v, l, &u) != 0) return -1;
    return alt_push(va, IEC_ALT_INDEX, u, 0, NULL);
  }
  if (tag == 0xA3) { /* indexRange */
    if (parse_index_range(v, l, &low, &cnt) != 0) return -1;
    return alt_push(va, IEC_ALT_RANGE, low, cnt, NULL);
  }
  if (tag == 0x84) {
    if (l) return -1; /* allElements 内容应为空 */
    return alt_push(va, IEC_ALT_ALL, 0, 0, NULL);
  }
  if (tag == 0xA5) { /* named component */
    int got = 0;
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    comp[0] = 0;
    while (iec_rd_tlv(&rd, &t2, &v2, &l2) == 0) {
      if (!got && (t2 == 0x80 || t2 == IEC_ASN_VISIBLE)) {
        if (!l2 || !iec_vis_charset_ok(v2, l2) || iec_copy_vis_fit(v2, l2, comp, sizeof(comp)) != 0)
          return -1; /* 结构成员名不能空，且只能 ISO 646 可打印 */
        got = 1;
      } else if (parse_alt_choice(t2, v2, l2, va) != 0)
        return -1;
    }
    if (rd.off != rd.n || !got) return -1;
    /* 先记下成员，再处理后面的 access。上面 access 已经推进去了，成员要插到它们前面。 */
    if (va->nalt >= IEC_ALT_MAX) return -1;
    {
      int i;
      for (i = va->nalt; i > 0; i--) va->alt[i] = va->alt[i - 1];
      memset(&va->alt[0], 0, sizeof(va->alt[0]));
      va->alt[0].kind = IEC_ALT_COMP;
      if (iec_copy_str_fit(va->alt[0].comp, sizeof(va->alt[0].comp), comp) != 0) return -1;
      va->nalt++;
    }
    return 0;
  }
  if (tag == 0xA1) { /* selectAccess */
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &t2, &v2, &l2) != 0 || rd.off != rd.n) return -1;
    if (t2 == 0x80 || t2 == IEC_ASN_VISIBLE) {
      if (!l2 || !iec_vis_charset_ok(v2, l2) || iec_copy_vis_fit(v2, l2, comp, sizeof(comp)) != 0)
        return -1; /* 结构成员名不能空，且只能 ISO 646 可打印 */
      return alt_push(va, IEC_ALT_COMP, 0, 0, comp);
    }
    if (t2 == 0x81) {
      if (iec_rd_uint(v2, l2, &u) != 0) return -1;
      return alt_push(va, IEC_ALT_INDEX, u, 0, NULL);
    }
    if (t2 == 0xA2) {
      if (parse_index_range(v2, l2, &low, &cnt) != 0) return -1;
      return alt_push(va, IEC_ALT_RANGE, low, cnt, NULL);
    }
    if (t2 == 0x83) {
      if (l2) return -1; /* allElements 内容应为空 */
      return alt_push(va, IEC_ALT_ALL, 0, 0, NULL);
    }
    return -1;
  }
  if (tag == 0xA0) { /* selectAlternateAccess */
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    while (iec_rd_tlv(&rd, &t2, &v2, &l2) == 0) {
      if (t2 & 0x20 && t2 != 0xA0 && t2 != 0xA1 && t2 != 0xA3 && t2 != 0xA5) {
        if (parse_alt_list(v2, l2, va) != 0) return -1;
      } else if (parse_alt_choice(t2, v2, l2, va) != 0)
        return -1;
    }
    if (rd.off != rd.n) return -1;
    return 0;
  }
  return -1;
}

/* 解析一条变量说明：名字加可选 AlternateAccess。
   p SEQUENCE 内容；n；va。 */
static int parse_one_var(const uint8_t *p, size_t n, IecVarAcc *va) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int named = 0;
  if (!p || !va) return -1;
  memset(va, 0, sizeof(*va));
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA0) {
      if (named) return -1; /* 一条变量说明只能有一个名字 */
      if (parse_obj_name(v, l, va->domain, sizeof(va->domain), va->item, sizeof(va->item)) != 0) return -1;
      named = 1;
      continue;
    }
    if (tag == 0xA5) {
      if (parse_alt_list(v, l, va) != 0) return -1;
      continue;
    }
    return -1; /* 变量说明里不能夹其它标签 */
  }
  if (rd.off != rd.n || !named) return -1;
  return 0;
}

/* 解析 Read/Write 的 variableAccessSpecification。listName 时只有一条。
   body；n；out 堆上数组，调用方 free；nv 条数。 */
static int parse_var_access(const uint8_t *body, size_t n, IecVarAcc **out, int *nv) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  IecVarAcc *va = NULL;
  int cap = 0, count = 0;
  if (out) *out = NULL;
  if (nv) *nv = 0;
  if (!body || !out || !nv) return -1;
  rd.p = body;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (l != 1) return -1; /* specificationWithResult 必须是 1 字节 BOOLEAN */
      continue;
    }
    if (tag == 0xA1 && count == 0 && !va) { /* variableListName */
      va = (IecVarAcc *)calloc(1, sizeof(IecVarAcc));
      if (!va) return -1;
      if (parse_obj_name(v, l, va[0].domain, sizeof(va[0].domain), va[0].item, sizeof(va[0].item)) != 0) {
        free(va);
        return -1;
      }
      count = 1;
      continue; /* 后面还要走完请求体，半截不能当成功 */
    }
    if (tag == 0xA0 && count == 0 && !va) { /* listOfVariable */
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
        IecVarAcc one;
        IecVarAcc *p;
        if (t2 != 0x30) {
          free(va);
          return -1;
        }
        if (parse_one_var(v2, l2, &one) != 0) {
          free(va);
          return -1;
        }
        if (count >= cap) {
          cap = cap ? cap * 2 : 4;
          p = (IecVarAcc *)realloc(va, (size_t)cap * sizeof(IecVarAcc));
          if (!p) {
            free(va);
            return -1;
          }
          va = p;
        }
        va[count++] = one;
      }
      if (in.off != in.n) {
        free(va);
        return -1;
      }
    }
  }
  if (rd.off != rd.n || count < 1) {
    free(va);
    return -1;
  }
  *out = va;
  *nv = count;
  return 0;
}

/* 数组第 index 个子节点。 */
static IecNode *node_at(IecNode *n, uint32_t index) {
  IecNode *c;
  uint32_t i = 0;
  if (!n) return NULL;
  for (c = n->child; c; c = c->next, i++)
    if (i == index) return c;
  return NULL;
}

/* 数组子节点个数。 */
static uint32_t node_kids(const IecNode *n) {
  uint32_t k = 0;
  const IecNode *c;
  if (!n) return 0;
  for (c = n->child; c; c = c->next) k++;
  return k;
}

/* 按 AlternateAccess 走到目标节点。区间选择停在数组上，range/low/cnt 写出。 */
static int walk_alt(IecNode **node, const IecVarAcc *va, int *range, uint32_t *low, uint32_t *cnt) {
  int i;
  if (range) *range = 0;
  if (low) *low = 0;
  if (cnt) *cnt = 0;
  if (!node || !*node || !va) return -1;
  for (i = 0; i < va->nalt; i++) {
    const IecAltSel *s = &va->alt[i];
    if (s->kind == IEC_ALT_COMP) {
      *node = iec_node_child_named(*node, s->comp);
      if (!*node) return -1;
    } else if (s->kind == IEC_ALT_INDEX) {
      if ((*node)->kind != IEC_KIND_ARRAY) return -1;
      *node = node_at(*node, s->index);
      if (!*node) return -1;
    } else if (s->kind == IEC_ALT_ALL) {
      if ((*node)->kind != IEC_KIND_ARRAY) return -1;
    } else if (s->kind == IEC_ALT_RANGE) {
      uint32_t kids;
      if ((*node)->kind != IEC_KIND_ARRAY) return -1;
      kids = node_kids(*node);
      if (s->count && (s->index >= kids || s->index + s->count < s->index || s->index + s->count > kids)) return -1;
      if (range) *range = 1;
      if (low) *low = s->index;
      if (cnt) *cnt = s->count;
      if (i + 1 != va->nalt) return -1; /* 区间后面不能再选 */
    } else
      return -1;
  }
  return 0;
}

/* 把 AlternateAccess 选中的节点编进 AccessResult。 */
static void encode_read_var(IecModel *model, const IecVarAcc *va, uint32_t client_id, IecBuf *resp) {
  IecNode *node = NULL;
  char fc[4];
  IecBuf data;
  int range = 0;
  uint32_t low = 0, cnt = 0, i;
  if (!va) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (va->nalt == 0) {
    encode_read_result(model, va->domain, va->item, client_id, resp);
    return;
  }
  if (!svc_can_read(model, va->domain, va->item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  if (!strchr(va->item, '$') || iec_dollar_count(va->item) == 1 || item_is_cb(va->item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST); /* AlternateAccess 只用于数据树 */
    return;
  }
  if (iec_model_lookup_mms(model, va->domain, va->item, &node, fc, sizeof(fc)) != IEC_OK || !node) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (walk_alt(&node, va, &range, &low, &cnt) != 0 || !node) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  memset(&data, 0, sizeof(data));
  if (range) {
    size_t at = iec_buf_open(&data, IEC_MMS_DATA_ARRAY);
    for (i = 0; i < cnt; i++) {
      IecNode *c = node_at(node, low + i);
      if (!c || iec_encode_data(&data, c, fc, c->kind == IEC_KIND_STRUCT) != IEC_OK) {
        iec_buf_free(&data);
        iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
        return;
      }
    }
    iec_buf_close(&data, at);
    if (data.len) iec_buf_bytes(resp, data.data, data.len);
    for (i = 0; i < cnt; i++) {
      IecNode *c = node_at(node, low + i);
      if (c) iec_node_consume_transient(c);
    }
    iec_buf_free(&data);
    return;
  } else if (iec_encode_data(&data, node, fc, node->kind == IEC_KIND_STRUCT) != IEC_OK) {
    iec_buf_free(&data);
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_TYPE);
    return;
  }
  if (data.len) iec_buf_bytes(resp, data.data, data.len);
  iec_node_consume_transient(node); /* 读完脉冲对象回到缺省 */
  iec_buf_free(&data);
}

/* 处理读请求。一份请求可含多个变量。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲；client_id 客户端编号。 */
static int handle_read(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp, uint32_t client_id) {
  IecVarAcc *vars = NULL;
  int np = 0, i;
  size_t pdu, svc, list;
  {
    static const uint8_t ok[] = {0x80, 0xA0, 0xA1};
    if (mms_tags_only(body, n, ok, 3) != 0) return confirmed_parse(resp, invoke); /* 读请求只能带结果开关、变量表或变量表名 */
    if (mms_count_tag(body, n, 0x80) > 1 || mms_count_tag(body, n, 0x80) < 0) return confirmed_parse(resp, invoke);
    {
      IecRd rd0;
      uint8_t t0;
      const uint8_t *v0;
      size_t l0;
      rd0.p = body;
      rd0.n = n;
      rd0.off = 0;
      while (iec_rd_tlv(&rd0, &t0, &v0, &l0) == 0) {
        if (t0 == 0x80 && l0 != 1) return confirmed_parse(resp, invoke); /* specificationWithResult 必须 1 字节 */
      }
    }
    if (mms_count_tag(body, n, 0xA0) < 0 || mms_count_tag(body, n, 0xA1) < 0 ||
        mms_count_tag(body, n, 0xA0) + mms_count_tag(body, n, 0xA1) != 1)
      return confirmed_parse(resp, invoke); /* 变量表和变量表名只能选一种 */
  }
  if (parse_var_access(body, n, &vars, &np) != 0 || np < 1) {
    free(vars);
    return confirmed_parse(resp, invoke);
  }
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_buf_open(resp, 0xA4);
  list = iec_buf_open(resp, 0xA0);
  for (i = 0; i < np; i++) encode_read_var(model, &vars[i], client_id, resp);
  iec_buf_close(resp, list);
  iec_buf_close(resp, svc);
  iec_buf_close(resp, pdu);
  free(vars);
  return 0;
}

/* 写一个变量，结果 0x81 成功或 0x80 错误。
   model 模型句柄；domain MMS 域名；item MMS 对象名；data 字节内容；data_n data 长度；client_id 客户端编号；resp 响应缓冲。 */
static void encode_write_result(IecModel *model, const char *domain, const char *item, const uint8_t *data, size_t data_n,
                                uint32_t client_id, IecBuf *resp) {
  IecNode *node = NULL;
  char fc[4];
  int mms_err = 0;
  int rc;
  if (!svc_can_write(model, domain, item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  if (!sgcb_ok(model, domain, item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST); /* 没有 SettingControl 的 LD 上没有 SGCB */
    return;
  }
  if (model && model->logical_st == 1) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED); /* no-state-changes-allowed */
    return;
  }
  rc = run_cb_mms(model, item, 1, data, data_n, NULL, &mms_err, client_id);
  if (rc == 1) rc = iec_cb_mms(model, domain, item, 1, data, data_n, NULL, &mms_err, client_id);
  if (rc == 0) iec_buf_uint(resp, 0x81, 0);
  else if (rc < 0) iec_buf_uint(resp, 0x80, mms_err ? (uint32_t)mms_err : IEC_MMS_DA_DENIED);
  else {
    rc = iec_model_lookup_mms(model, domain, item, &node, fc, sizeof(fc));
    if (rc != IEC_OK || !node) iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    else if (strcmp(fc, iec_fc_name(IEC_FC_SR)) == 0)
      iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    else if (iec_apply_data(model, node, data, data_n, fc, client_id, &mms_err) != IEC_OK)
      iec_buf_uint(resp, 0x80, mms_err ? (uint32_t)mms_err : IEC_MMS_DA_DENIED);
    else
      iec_buf_uint(resp, 0x81, 0);
  }
}

/* 写数据集各成员。
   model 模型句柄；domain MMS 域名；item MMS 对象名；data 字节内容；data_n data 长度；client_id 客户端编号；resp 响应缓冲。 */
static void encode_write_dataset(IecModel *model, const char *domain, const char *item, const uint8_t *data, size_t data_n,
                                 uint32_t client_id, IecBuf *resp) {
  IecDataSet *ds = iec_ds_by_item(model, domain, item);
  IecRd rd;
  int i, mms_err = 0;
  if (model && !(model->svc & IEC_SVC_SETDS)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  if (!ds) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (model && model->logical_st == 1) {
    for (i = 0; i < ds->nmem; i++) iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  rd.p = data;
  rd.n = data_n;
  rd.off = 0;
  {
    int nt = 0;
    IecRd cnt = rd;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    while (iec_rd_tlv(&cnt, &tag, &v, &l) == 0) nt++;
    if (cnt.off != cnt.n || nt != ds->nmem) {
      for (i = 0; i < ds->nmem; i++) iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
      return; /* Data 条数必须等于成员数，多了少了或半截都不写 */
    }
  }
  for (i = 0; i < ds->nmem; i++) {
    size_t start = rd.off;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) {
      iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
      break;
    }
    if (!ds->mem[i]) iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    else if (iec_apply_data(model, ds->mem[i], data + start, rd.off - start, iec_ds_fc_at(ds, i), client_id, &mms_err) !=
             IEC_OK)
      iec_buf_uint(resp, 0x80, mms_err ? (uint32_t)mms_err : IEC_MMS_DA_DENIED);
    else
      iec_buf_uint(resp, 0x81, 0);
  }
}

/* 按 AlternateAccess 写入选中的节点或数组区间。 */
static void encode_write_var(IecModel *model, const IecVarAcc *va, const uint8_t *data, size_t data_n, uint32_t client_id,
                             IecBuf *resp) {
  IecNode *node = NULL;
  char fc[4];
  int mms_err = 0, range = 0, rc;
  uint32_t low = 0, cnt = 0, i;
  if (!va) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (va->nalt == 0) {
    encode_write_result(model, va->domain, va->item, data, data_n, client_id, resp);
    return;
  }
  if (!svc_can_write(model, va->domain, va->item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  if (model && model->logical_st == 1) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_DENIED);
    return;
  }
  if (!strchr(va->item, '$') || iec_dollar_count(va->item) == 1 || item_is_cb(va->item)) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (iec_model_lookup_mms(model, va->domain, va->item, &node, fc, sizeof(fc)) != IEC_OK || !node) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (walk_alt(&node, va, &range, &low, &cnt) != 0 || !node) {
    iec_buf_uint(resp, 0x80, IEC_MMS_DA_NONEXIST);
    return;
  }
  if (range) {
    IecRd rd;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0xA1 || rd.off != rd.n) {
      iec_buf_uint(resp, 0x80, IEC_MMS_DA_TYPE);
      return;
    }
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    for (i = 0; i < cnt; i++) {
      size_t start = rd.off;
      IecNode *c;
      if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) {
        iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
        return;
      }
      c = node_at(node, low + i);
      if (!c || iec_apply_data(model, c, rd.p + start, rd.off - start, fc, client_id, &mms_err) != IEC_OK) {
        iec_buf_uint(resp, 0x80, mms_err ? (uint32_t)mms_err : IEC_MMS_DA_DENIED);
        return;
      }
    }
    if (rd.off != rd.n) {
      iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
      return;
    }
    iec_buf_uint(resp, 0x81, 0);
    return;
  }
  rc = iec_apply_data(model, node, data, data_n, fc, client_id, &mms_err);
  if (rc != IEC_OK) iec_buf_uint(resp, 0x80, mms_err ? (uint32_t)mms_err : IEC_MMS_DA_DENIED);
  else iec_buf_uint(resp, 0x81, 0);
}

/* 处理写请求。一份请求可含多个变量。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲；client_id 客户端编号。 */
static int handle_write(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp, uint32_t client_id) {
  IecVarAcc *vars = NULL;
  const uint8_t *data = NULL;
  size_t data_n = 0, pdu, svc, list;
  int np = 0, i;
  {
    static const uint8_t ok[] = {0xA0, 0xA1};
    int n0, n1;
    if (mms_tags_only(body, n, ok, 2) != 0) return confirmed_parse(resp, invoke); /* 写请求只能带变量表/表名和 Data */
    n0 = mms_count_tag(body, n, 0xA0);
    n1 = mms_count_tag(body, n, 0xA1);
    if (n0 < 0 || n1 < 0 || n1 > 1 || (n1 == 1 && n0 != 1) || (n1 == 0 && n0 != 2))
      return confirmed_parse(resp, invoke); /* 写要么变量表+Data，要么表名+Data */
  }
  if (parse_var_access(body, n, &vars, &np) != 0 || np < 1) {
    free(vars);
    return confirmed_parse(resp, invoke);
  }
  if (parse_write_data(body, n, &data, &data_n) != 0) {
    free(vars);
    return confirmed_parse(resp, invoke);
  }
  pdu = iec_buf_open(resp, 0xA1);
  iec_buf_uint(resp, 0x02, invoke);
  svc = iec_buf_open(resp, 0xA5);
  list = iec_buf_open(resp, 0xA0);
  if (np == 1 && vars[0].nalt == 0 && iec_dollar_count(vars[0].item) == 1 &&
      iec_ds_by_item(model, vars[0].domain, vars[0].item))
    encode_write_dataset(model, vars[0].domain, vars[0].item, data, data_n, client_id, resp);
  else if (np <= 1)
    encode_write_var(model, &vars[0], data, data_n, client_id, resp);
  else {
    IecRd rd;
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    {
      int nt = 0;
      IecRd cnt = rd;
      uint8_t tag;
      const uint8_t *v;
      size_t l;
      while (iec_rd_tlv(&cnt, &tag, &v, &l) == 0) nt++;
      if (cnt.off != cnt.n || nt != np) {
        for (i = 0; i < np; i++) iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
        rd.off = rd.n; /* 条数对不上，一项都不写 */
      }
    }
    for (i = 0; i < np && rd.off < rd.n; i++) {
      size_t start = rd.off;
      uint8_t tag;
      const uint8_t *v;
      size_t l;
      if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) {
        for (; i < np; i++) iec_buf_uint(resp, 0x80, IEC_MMS_DA_INCONSISTENT);
        break;
      }
      encode_write_var(model, &vars[i], data + start, rd.off - start, client_id, resp);
    }
  }
  iec_buf_close(resp, list);
  iec_buf_close(resp, svc);
  iec_buf_close(resp, pdu);
  free(vars);
  return 0;
}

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

/* 请求体顶层只能出现列出的标签。空体算通过。
   p 当前缓冲；n 长度或个数；ok 允许的标签；nok 个数。 */
static int mms_tags_only(const uint8_t *p, size_t n, const uint8_t *ok, int nok) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int i, hit;
  if (!p || n == 0) return 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    hit = 0;
    for (i = 0; i < nok; i++)
      if (tag == ok[i]) hit = 1;
    if (!hit) return -1;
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
    take = iec_file_next_chunk(f->len, model->frsm[slot].off, &more);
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

/* ObtainFile：源已在本进程则复制；否则向客户端发 FileOpen。
   model 模型句柄；invoke invokeID；body；n 长度或个数；resp 响应缓冲。 */
static int handle_file_obtain(IecModel *model, uint32_t invoke, const uint8_t *body, size_t n, IecBuf *resp,
                              uint32_t client_id) {
  char from[IEC_MMS_ITEM_MAX], to[IEC_MMS_ITEM_MAX];
  const uint8_t *data = NULL;
  size_t len = 0;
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
  if (model->obtain_phase) return confirmed_file(resp, invoke, IEC_MMS_FILE_DENIED); /* 同一时刻只拉一份 */
  if (iec_file_index(model, to) >= 0) return confirmed_file(resp, invoke, IEC_MMS_FILE_DUPLICATE);
  if (iec_file_get(model, from, &data, &len) == IEC_OK) {
    int rc = iec_file_add(model, to, data, len);
    return rc == IEC_OK ? iec_mms_confirmed_high_ok(resp, invoke, IEC_MMS_OBTAIN_FILE)
                        : confirmed_file_rc(resp, invoke, rc);
  }
  /* 8-1 SetFile：服务端对客户端 FileOpen 拉源文件。 */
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
static int on_status(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  /* ISO Status-Request 是 BOOLEAN。本库编成原语 0x80，服务体是 1 字节内容；空体也收下。 */
  if (n && n != 1) return confirmed_parse(r, inv);
  (void)b;
  return handle_status(m, inv, r);
}
static int on_identify(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  if (n) return confirmed_parse(r, inv); /* Identify-Request 应为空 */
  (void)b;
  return handle_identify(m, inv, r);
}
static int on_names(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_names(m, inv, b, n, r);
}
static int on_read(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_read(m, inv, b, n, r, cid);
}
static int on_write(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_write(m, inv, b, n, r, cid);
}
static int on_type(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_type(m, inv, b, n, r);
}
static int on_define(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_define_list(m, inv, b, n, r);
}
static int on_list_attr(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_list_attr(m, inv, b, n, r);
}
static int on_delete_list(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_delete_list(m, inv, b, n, r);
}
static int on_file_open(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_file_open(m, inv, b, n, r, cid);
}
static int on_file_read(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_file_read(m, inv, b, n, r, cid);
}
static int on_file_close(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_file_close(m, inv, b, n, r, cid);
}
static int on_file_rename(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_file_rename(m, inv, b, n, r);
}
static int on_file_delete(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_file_delete(m, inv, b, n, r);
}
static int on_file_dir(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_file_dir(m, inv, b, n, r);
}
static int on_obtain(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  return handle_file_obtain(m, inv, b, n, r, cid);
}
static int on_journal(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_journal_read(m, inv, b, n, r);
}
static int on_jstat(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_journal_status(m, inv, b, n, r, IEC_MMS_REPORT_JOURNAL_STATUS);
}
static int on_jstat_old(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_journal_status(m, inv, b, n, r, IEC_MMS_REPORT_JOURNAL_STATUS_OLD);
}
static int on_jinit(IecModel *m, uint32_t inv, const uint8_t *b, size_t n, IecBuf *r, uint32_t cid) {
  (void)cid;
  return handle_journal_init(m, inv, b, n, r);
}

static const struct {
  uint32_t svc;
  IecMmsFn fn;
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
    /* 无连接队列时无法判断是否未完成，按成功应答；服务端排队路径另发 Cancel-Error。 */
    return iec_mms_cancel_response(resp, cancel_id);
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
