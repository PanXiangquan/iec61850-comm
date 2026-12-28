/* 装置侧 7-2 目录、定义和数据读写，对应主站 GetNameList / GetDataDirectory / GetAllDataValues。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 域名可空时用第一个逻辑设备。 */
static const char *dom_of(const IecModel *model, const char *domain) {
  if (domain && domain[0]) return domain;
  if (model && model->nld > 0 && model->lds[0].domain) return model->lds[0].domain;
  return NULL;
}

/* 功能约束为空或相等才列出。定值在 SG 和 SE 下都可见。 */
static int fc_ok(const IecNode *node, const char *fc) {
  if (!fc || !fc[0]) return 1;
  if (node->is_setting && (strcmp(fc, "SG") == 0 || strcmp(fc, "SE") == 0)) return 1;
  if (!node->fc[0]) return 1;
  return strcmp(node->fc, fc) == 0;
}

/* 往多行缓冲追加一行。缓冲满返回 IEC_ERR_ARG。 */
static int put_line(char *buf, size_t cap, size_t *used, const char *s) {
  size_t n;
  if (!s) return IEC_OK;
  n = strlen(s);
  if (!buf || cap == 0) return IEC_OK;
  if (*used + n + 2 > cap) return IEC_ERR_ARG;
  memcpy(buf + *used, s, n);
  *used += n;
  buf[(*used)++] = '\n';
  buf[*used] = 0;
  return IEC_OK;
}

/* 可增长的 MMS 名表。空间不够时加倍，避免固定 128 条截断。 */
typedef struct {
  char (*item)[IEC_MMS_ITEM_MAX];
  int n;
  int cap;
  int err;
} NameList;

static void append_name(NameList *L, const char *s);

/* 把控制块名追加进装置侧名字表。 */
static int names_put(void *u, const char *item) {
  NameList *nl = (NameList *)u;
  append_name(nl, item);
  return nl->err ? -1 : 0;
}

static void names_free(NameList *L) {
  if (!L) return;
  free(L->item);
  L->item = NULL;
  L->n = L->cap = L->err = 0;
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

/* 拼 LN$FC$名。装不下返回 -1，不截断。 */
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

/* 对象名是否控制块路径。 */
static int item_is_cb(const char *item) {
  if (!item) return 0;
  return strstr(item, "$BR$") || strstr(item, "$RP$") || strstr(item, "$GO$") || strstr(item, "$MS$") ||
         strstr(item, "$US$") || strstr(item, "$LG$") || strstr(item, "$SP$SGCB");
}

/* GOOSE/SV 控制块。GSEDir 也能读。 */
static int item_is_gse(const char *item) {
  return item && (strstr(item, "$GO$") || strstr(item, "$MS$") || strstr(item, "$US$"));
}

/* 读这一项是否被 SCL Services 允许。与 MMS 读同一套。 */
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

/* 控制块目录/定义：GetCBValues，GOOSE/SV 也可走 GSEDir。 */
static int svc_can_cb_view(const IecModel *model, const char *item) {
  if (!model || !item) return 0;
  if (model->svc & IEC_SVC_GETCB) return 1;
  return item_is_gse(item) && (model->svc & IEC_SVC_GSEDIR);
}

/* 7-2 数据对象，不要报告/GOOSE/SV/日志/SGCB。 */
static int item_is_data(const char *item) {
  if (!item) return 0;
  if (iec_item_has_fc(item, IEC_FC_BR) || iec_item_has_fc(item, IEC_FC_RP) || iec_item_has_fc(item, IEC_FC_LG) ||
      iec_item_has_fc(item, IEC_FC_GO) || iec_item_has_fc(item, IEC_FC_MS) || iec_item_has_fc(item, IEC_FC_US))
    return 0;
  if (iec_item_has_fc(item, IEC_FC_SP) && strstr(item, "SGCB")) return 0;
  return 1;
}

/* 列出 LN$FC$DO，与服务端 GetNameList 同一套名字。 */
static int collect_var_names(const IecModel *model, const char *domain, NameList *L) {
  const IecLd *ld;
  IecNode *ln;
  ld = iec_ld_of_domain(model, domain);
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
          L->err = 1;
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
  if (iec_cb_list_vars(model, domain, names_put, L) != 0) L->err = 1;
  return L->err ? -1 : L->n;
}

/* 列出 LN$数据集名。 */
static int collect_ds_names(const IecModel *model, const char *domain, NameList *L) {
  const IecLd *ld = iec_ld_of_domain(model, domain);
  int i;
  if (!ld) return 0;
  for (i = 0; i < model->nset; i++) {
    IecDataSet *ds = model->sets[i];
    char item[IEC_MMS_ITEM_MAX];
    if (!ds || ds->ld != ld || !ds->name) continue;
    {
      int w = snprintf(item, sizeof(item), "%s$%s", ds->ln && ds->ln->name ? ds->ln->name : "LLN0", ds->name);
      if (w < 0 || (size_t)w >= sizeof(item)) L->err = 1;
      else append_name(L, item);
    }
  }
  return L->err ? -1 : L->n;
}

/* 把编码缓冲拷到调用方。 */
static int take_buf(IecBuf *b, uint8_t *dst, size_t cap, size_t *out_len) {
  if (out_len) *out_len = 0;
  if (!dst || cap == 0) {
    iec_buf_free(b);
    return IEC_ERR_ARG;
  }
  if (b->len > cap) {
    iec_buf_free(b);
    return IEC_ERR_ARG;
  }
  if (b->len) memcpy(dst, b->data, b->len);
  if (out_len) *out_len = b->len;
  iec_buf_free(b);
  return IEC_OK;
}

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

/* 叶子种类写成 GetDataDefinition 文本。 */
static int fmt_leaf(const IecNode *n, char *dst, size_t cap, size_t *used) {
  char named[24];
  int k = n ? n->kind : IEC_KIND_STRUCT;
  if ((k == IEC_KIND_INT || k == IEC_KIND_UINT || k == IEC_KIND_ENUM) && n &&
      (n->bit_len == 8 || n->bit_len == 16 || n->bit_len == 24 || n->bit_len == 64 || n->bit_len == 128)) {
    snprintf(named, sizeof(named), "%s%u", iec_kind_name(k == IEC_KIND_ENUM ? IEC_KIND_INT : k), (unsigned)n->bit_len);
    return cat_s(dst, cap, used, named);
  }
  if ((k == IEC_KIND_VIS || k == IEC_KIND_UTF8) && n && n->vis_max && n->vis_max != 255) {
    snprintf(named, sizeof(named), "%s%u", iec_kind_name(k), (unsigned)n->vis_max);
    return cat_s(dst, cap, used, named);
  }
  if (k == IEC_KIND_FLOAT && n && n->bit_len == 64) return cat_s(dst, cap, used, "float11");
  return cat_s(dst, cap, used, iec_kind_name(k));
}

/* 节点树写成 GetDataDefinition 文本。filter 非 0 时按 fc 过滤子节点。 */
static int fmt_node(const IecNode *n, const char *fc, int filter, char *dst, size_t cap, size_t *used) {
  IecNode *c;
  int first = 1;
  int cnt = 0;
  if (!n) return cat_s(dst, cap, used, "struct");
  if (n->kind == IEC_KIND_ARRAY) {
    char nb[16];
    for (c = n->child; c; c = c->next) cnt++;
    snprintf(nb, sizeof(nb), "array[%d]:", cnt ? cnt : 1);
    if (cat_s(dst, cap, used, nb) != 0) return -1;
    return fmt_node(n->child, fc, 0, dst, cap, used);
  }
  if (n->kind != IEC_KIND_STRUCT) return fmt_leaf(n, dst, cap, used);
  if (cat_s(dst, cap, used, "struct{") != 0) return -1;
  for (c = n->child; c; c = c->next) {
    if (filter && !fc_ok(c, fc)) continue;
    if (!first && cat_s(dst, cap, used, ",") != 0) return -1;
    first = 0;
    if (cat_s(dst, cap, used, c->name ? c->name : "?") != 0) return -1;
    if (cat_s(dst, cap, used, ":") != 0) return -1;
    if (fmt_node(c, fc, 0, dst, cap, used) != 0) return -1;
  }
  return cat_s(dst, cap, used, "}");
}

/* 装置侧 GetNameList。name_class 见 IEC_NAME_*。 */
int iec_model_names(const IecModel *model, const char *domain, int name_class, char *buf, size_t cap) {
  NameList names;
  int count, i, rc = IEC_OK;
  size_t used = 0;
  const char *dom;
  if (!model) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* SCL Services 没开 GetDirectory */
  if (buf && cap) buf[0] = 0;
  memset(&names, 0, sizeof(names));
  if (name_class == IEC_NAME_LD) {
    for (i = 0; i < model->nld; i++)
      if (model->lds[i].domain) append_name(&names, model->lds[i].domain);
    count = names.err ? -1 : names.n;
  } else if (name_class == IEC_NAME_LOG) {
    const IecLd *ld = (domain && domain[0]) ? iec_ld_of_domain(model, domain) : NULL;
    if (domain && domain[0] && !ld) {
      names_free(&names);
      return IEC_ERR_NOT_FOUND;
    }
    for (i = 0; i < model->nlog; i++) {
      char nm[IEC_OBJREF_MAX];
      if (!model->logs[i].name) continue;
      if (ld && (!model->logs[i].domain || strcmp(model->logs[i].domain, ld->domain) != 0)) continue;
      if (ld)
        append_name(&names, model->logs[i].name);
      else if (iec_log_list_name(model, &model->logs[i], nm, sizeof(nm)) != IEC_OK)
        names.err = 1;
      else
        append_name(&names, nm);
    }
    count = names.err ? -1 : names.n;
  } else {
    dom = dom_of(model, domain);
    if (!dom || !iec_ld_of_domain(model, dom)) return IEC_ERR_NOT_FOUND;
    if (name_class == IEC_NAME_DATASET) count = collect_ds_names(model, dom, &names);
    else if (name_class == IEC_NAME_VAR) count = collect_var_names(model, dom, &names);
    else {
      names_free(&names);
      return IEC_ERR_ARG; /* 未知 GetNameList 对象类 */
    }
  }
  if (count < 0) {
    names_free(&names);
    return IEC_ERR_NOMEM;
  }
  for (i = 0; i < count; i++)
    if (put_line(buf, cap, &used, names.item[i]) != IEC_OK) {
      rc = IEC_ERR_ARG;
      break;
    }
  names_free(&names);
  return rc;
}

/* 装置侧 GetServerDirectory：逻辑设备域名，每行一个。 */
int iec_model_server_dir(const IecModel *model, char *buf, size_t cap) {
  return iec_model_names(model, NULL, IEC_NAME_LD, buf, cap);
}

/* 装置侧 GetLogicalDeviceDirectory：逻辑节点名，每行一个。 */
int iec_model_ln_dir(const IecModel *model, const char *domain, char *buf, size_t cap) {
  const IecLd *ld;
  IecNode *ln;
  size_t used = 0;
  if (!model) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* SCL Services 没开 GetDirectory */
  if (buf && cap) buf[0] = 0;
  ld = iec_ld_of_domain(model, domain);
  if (!ld) return IEC_ERR_NOT_FOUND;
  for (ln = ld->lns; ln; ln = ln->next)
    if (ln->name && put_line(buf, cap, &used, ln->name) != IEC_OK) return IEC_ERR_ARG;
  return IEC_OK;
}

/* 名字是否属于该 LN 的指定 ACSI 类。 */
static int ln_keep(const char *line, const char *ln, int acsi) {
  static const int kDataFc[] = {IEC_FC_ST, IEC_FC_MX, IEC_FC_CF, IEC_FC_DC, IEC_FC_SG, IEC_FC_SE, IEC_FC_CO, IEC_FC_EX,
                                IEC_FC_SR, IEC_FC_OR, IEC_FC_BL, IEC_FC_SV, IEC_FC_XX, -1};
  int i;
  size_t nln = ln ? strlen(ln) : 0;
  if (nln && (strncmp(line, ln, nln) != 0 || (line[nln] && line[nln] != '$'))) return 0;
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
  /* GetLogicalNodeDirectory 只列控制块名 LN$FC$名，属性走 GetDataDirectory。 */
  if (acsi == IEC_LN_BRCB) return iec_item_has_fc(line, IEC_FC_BR) && iec_dollar_count(line) == 2;
  if (acsi == IEC_LN_URCB) return iec_item_has_fc(line, IEC_FC_RP) && iec_dollar_count(line) == 2;
  if (acsi == IEC_LN_LCB) return iec_item_has_fc(line, IEC_FC_LG) && iec_dollar_count(line) == 2;
  if (acsi == IEC_LN_SGCB)
    return iec_item_has_fc(line, IEC_FC_SP) && strstr(line, "SGCB") != NULL && iec_dollar_count(line) == 2;
  if (acsi == IEC_LN_GOCB) return iec_item_has_fc(line, IEC_FC_GO) && iec_dollar_count(line) == 2;
  if (acsi == IEC_LN_MSVCB) return iec_item_has_fc(line, IEC_FC_MS) && iec_dollar_count(line) == 2;
  if (acsi == IEC_LN_USVCB) return iec_item_has_fc(line, IEC_FC_US) && iec_dollar_count(line) == 2;
  return 0;
}

/* 列出该 LN 的指定 ACSI 类。不查 GetDirectory，给 GetDataDirectory 列数据对象用。 */
static int ln_objects_do(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf, size_t cap) {
  NameList names;
  int count, i, cls, rc = IEC_OK;
  size_t used = 0;
  const char *dom;
  if (!model || !ln) return IEC_ERR_ARG;
  if (buf && cap) buf[0] = 0;
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  if (acsi == IEC_LN_LOG) {
    const IecLd *ld = iec_ld_of_domain(model, dom);
    if (!ld) return IEC_ERR_NOT_FOUND;
    for (i = 0; i < model->nlog; i++) {
      const IecLog *lg = &model->logs[i];
      if (!lg->name) continue;
      if (lg->domain && strcmp(lg->domain, ld->domain) != 0) continue;
      if (lg->ln && lg->ln->name && strcmp(lg->ln->name, ln) != 0) continue;
      if (!lg->ln && strcmp(lg->name, ln) != 0) continue;
      if (put_line(buf, cap, &used, lg->name) != IEC_OK) return IEC_ERR_ARG;
    }
    return IEC_OK;
  }
  cls = acsi == IEC_LN_DATASET ? IEC_NAME_DATASET : IEC_NAME_VAR;
  if (!iec_ld_of_domain(model, dom)) return IEC_ERR_NOT_FOUND;
  memset(&names, 0, sizeof(names));
  count = (cls == IEC_NAME_DATASET) ? collect_ds_names(model, dom, &names) : collect_var_names(model, dom, &names);
  if (count < 0) {
    names_free(&names);
    return IEC_ERR_NOMEM;
  }
  for (i = 0; i < count; i++) {
    if (!ln_keep(names.item[i], ln, acsi)) continue;
    if (put_line(buf, cap, &used, names.item[i]) != IEC_OK) {
      rc = IEC_ERR_ARG;
      break;
    }
  }
  names_free(&names);
  return rc;
}

/* 装置侧 GetLogicalNodeDirectory。acsi 见 IEC_LN_*。 */
int iec_model_ln_objects(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf, size_t cap) {
  if (!model || !ln) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* SCL Services 没开 GetDirectory */
  return ln_objects_do(model, domain, ln, acsi, buf, cap);
}

/* 装置侧 GetDataSetDirectory。成员 MMS 名每行一个。 */
int iec_model_dataset_dir(const IecModel *model, const char *domain, const char *item, char *buf, size_t cap) {
  IecDataSet *ds;
  int i;
  size_t used = 0;
  if (!model || !item) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_DSDIR)) return IEC_ERR_STATE; /* SCL Services 没开 DataSetDirectory */
  if (buf && cap) buf[0] = 0;
  ds = iec_ds_by_item((IecModel *)model, domain, item);
  if (!ds) return IEC_ERR_NOT_FOUND;
  for (i = 0; i < ds->nmem; i++) {
    char mem[IEC_MMS_ITEM_MAX];
    /* 成员拼不出 MMS 名时整次目录失败，不能悄悄丢掉一条。 */
    if (!ds->mem[i] || iec_ds_item_at(ds, i, mem, sizeof(mem)) != 0) return IEC_ERR_NOT_FOUND;
    if (put_line(buf, cap, &used, mem) != IEC_OK) return IEC_ERR_ARG;
  }
  return IEC_OK;
}

/* 装置侧 GetDataDirectory。item 无 $ 时列出该 LN 的数据对象；否则列出第一层分量名。 */
int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap) {
  IecNode *node = NULL;
  IecNode *c;
  char fc[4];
  const char *dom;
  size_t used = 0;
  if (!model || !item) return IEC_ERR_ARG;
  if (buf && cap) buf[0] = 0;
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  if (!strchr(item, '$')) {
    if (!(model->svc & IEC_SVC_DODIR)) return IEC_ERR_STATE; /* SCL Services 没开 DataObjectDirectory */
    return ln_objects_do(model, dom, item, IEC_LN_DATA, buf, cap);
  }
  if (iec_dollar_count(item) == 1) return iec_model_dataset_dir(model, dom, item, buf, cap);
  if (item_is_cb(item) && !svc_can_cb_view(model, item)) return IEC_ERR_STATE;
  if (!item_is_cb(item) && !(model->svc & IEC_SVC_DODIR)) return IEC_ERR_STATE;
  {
    int cr = iec_cb_dir(model, dom, item, buf, cap);
    if (cr != 1) return cr;
  }
  if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK || !node) return IEC_ERR_NOT_FOUND;
  for (c = node->child; c; c = c->next) {
    if (!fc_ok(c, fc)) continue;
    if (c->name && put_line(buf, cap, &used, c->name) != IEC_OK) return IEC_ERR_ARG;
  }
  return IEC_OK;
}

/* 装置侧 GetDataDefinition 种类短名。 */
int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap) {
  IecNode *node = NULL;
  char fc[4];
  const char *dom;
  const char *nm;
  if (kind && cap) kind[0] = 0;
  if (!model || !item || !kind || cap == 0) return IEC_ERR_ARG;
  if (item_is_cb(item)) {
    if (!svc_can_cb_view(model, item)) return IEC_ERR_STATE;
  } else if (!(model->svc & IEC_SVC_GETDEF))
    return IEC_ERR_STATE; /* SCL Services 没开 GetDataObjectDefinition */
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  if (!strchr(item, '$') || iec_dollar_count(item) == 1) {
    if (!strchr(item, '$')) {
      if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK) return IEC_ERR_NOT_FOUND;
    } else if (!iec_ds_by_item(model, dom, item))
      return IEC_ERR_NOT_FOUND;
    nm = "struct";
  } else {
    int cr = iec_cb_kind(model, dom, item, kind, cap);
    if (cr != 1) return cr;
    if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK || !node) return IEC_ERR_NOT_FOUND;
    nm = iec_kind_name(node->kind);
  }
  if (strlen(nm) >= cap) return IEC_ERR_ARG;
  memcpy(kind, nm, strlen(nm) + 1);
  return IEC_OK;
}

/* 装置侧 GetDataDefinition 文本。 */
int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap) {
  IecNode *node = NULL;
  char fc[4];
  const char *dom;
  size_t used = 0;
  NameList names;
  int count, i, first = 1, rc;
  if (!model || !item || !text || cap == 0) return IEC_ERR_ARG;
  if (item_is_cb(item)) {
    if (!svc_can_cb_view(model, item)) return IEC_ERR_STATE;
  } else if (!(model->svc & IEC_SVC_GETDEF))
    return IEC_ERR_STATE; /* SCL Services 没开 GetDataObjectDefinition */
  text[0] = 0;
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  if (!strchr(item, '$')) {
    size_t nln = strlen(item);
    if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK) return IEC_ERR_NOT_FOUND;
    memset(&names, 0, sizeof(names));
    count = collect_var_names(model, dom, &names);
    if (count < 0) {
      names_free(&names);
      return IEC_ERR_NOMEM;
    }
    if (cat_s(text, cap, &used, "struct{") != 0) {
      names_free(&names);
      return IEC_ERR_ARG;
    }
    for (i = 0; i < count; i++) {
      IecNode *nd = NULL;
      char fci[4];
      if (strncmp(names.item[i], item, nln) != 0 || names.item[i][nln] != '$') continue;
      if (!item_is_data(names.item[i])) continue;
      if (!first && cat_s(text, cap, &used, ",") != 0) {
        names_free(&names);
        return IEC_ERR_ARG;
      }
      first = 0;
      if (cat_s(text, cap, &used, names.item[i]) != 0) {
        names_free(&names);
        return IEC_ERR_ARG;
      }
      if (cat_s(text, cap, &used, ":") != 0) {
        names_free(&names);
        return IEC_ERR_ARG;
      }
      if (iec_model_lookup_mms(model, dom, names.item[i], &nd, fci, sizeof(fci)) != IEC_OK || !nd) {
        names_free(&names);
        return IEC_ERR_NOT_FOUND;
      }
      if (fmt_node(nd, fci, 1, text, cap, &used) != 0) {
        names_free(&names);
        return IEC_ERR_ARG;
      }
    }
    names_free(&names);
    rc = cat_s(text, cap, &used, "}") == 0 ? IEC_OK : IEC_ERR_ARG;
    return rc;
  }
  if (iec_dollar_count(item) == 1) {
    if (!iec_ds_by_item(model, dom, item)) return IEC_ERR_NOT_FOUND;
    return cat_s(text, cap, &used, "struct") == 0 ? IEC_OK : IEC_ERR_ARG;
  }
  {
    int cr = iec_cb_def_text(model, dom, item, text, cap);
    if (cr != 1) return cr;
  }
  if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK || !node) return IEC_ERR_NOT_FOUND;
  return fmt_node(node, fc, 1, text, cap, &used) == 0 ? IEC_OK : IEC_ERR_ARG;
}

/* 装置侧 GetAllDataValues：该 LN 全部数据对象 MMS Data。 */
int iec_model_read_all(IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len) {
  NameList names;
  const char *dom;
  int count, i, rc;
  IecBuf data;
  size_t nln;
  if (out_len) *out_len = 0;
  if (!model || !ln || !dst || cap == 0) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_RW)) return IEC_ERR_STATE; /* SCL Services 没开 ReadWrite */
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  {
    IecNode *nd = NULL;
    char fc[4];
    if (iec_model_lookup_mms(model, dom, ln, &nd, fc, sizeof(fc)) != IEC_OK) return IEC_ERR_NOT_FOUND;
  }
  memset(&data, 0, sizeof(data));
  memset(&names, 0, sizeof(names));
  count = collect_var_names(model, dom, &names);
  if (count < 0) {
    names_free(&names);
    return IEC_ERR_NOMEM;
  }
  nln = strlen(ln);
  for (i = 0; i < count; i++) {
    IecNode *nd = NULL;
    char fci[4];
    if (strncmp(names.item[i], ln, nln) != 0 || names.item[i][nln] != '$') continue;
    if (!item_is_data(names.item[i])) continue;
    if (iec_model_lookup_mms(model, dom, names.item[i], &nd, fci, sizeof(fci)) != IEC_OK || !nd) {
      iec_buf_free(&data);
      names_free(&names);
      return IEC_ERR_NOT_FOUND;
    }
    if (iec_encode_data(&data, nd, fci, nd->kind == IEC_KIND_STRUCT) != IEC_OK) {
      iec_buf_free(&data);
      names_free(&names);
      return IEC_ERR;
    }
  }
  rc = take_buf(&data, dst, cap, out_len);
  if (rc == IEC_OK) {
    for (i = 0; i < count; i++) {
      IecNode *nd = NULL;
      char fci[4];
      if (strncmp(names.item[i], ln, nln) != 0 || names.item[i][nln] != '$') continue;
      if (!item_is_data(names.item[i])) continue;
      if (iec_model_lookup_mms(model, dom, names.item[i], &nd, fci, sizeof(fci)) == IEC_OK && nd)
        iec_node_consume_transient(nd);
    }
  }
  names_free(&names);
  return rc;
}

/* 装置侧 GetDataValues。无 $ 读整 LN；一个 $ 读数据集；否则读该对象。 */
int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap,
                        size_t *out_len) {
  IecNode *node = NULL;
  char fc[4];
  const char *dom;
  IecBuf data;
  if (out_len) *out_len = 0;
  if (!model || !item || !dst || cap == 0) return IEC_ERR_ARG;
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  if (!svc_can_read(model, dom, item)) return IEC_ERR_STATE;
  if (!strchr(item, '$')) return iec_model_read_all(model, dom, item, dst, cap, out_len);
  if (iec_dollar_count(item) == 1) return iec_model_dataset_read(model, dom, item, dst, cap, out_len);
  {
    IecBuf cb;
    int cr, mms_err = 0;
    memset(&cb, 0, sizeof(cb));
    cr = iec_cb_mms(model, dom, item, 0, NULL, 0, &cb, &mms_err, 0);
    if (cr == 0) return take_buf(&cb, dst, cap, out_len);
    iec_buf_free(&cb);
    if (cr < 0) return mms_err == IEC_MMS_DA_MISSING ? IEC_ERR_NOT_FOUND : IEC_ERR;
  }
  if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK || !node) return IEC_ERR_NOT_FOUND;
  memset(&data, 0, sizeof(data));
  if (iec_encode_data(&data, node, fc, node->kind == IEC_KIND_STRUCT) != IEC_OK) {
    iec_buf_free(&data);
    return IEC_ERR;
  }
  {
    int rc = take_buf(&data, dst, cap, out_len);
    if (rc == IEC_OK) iec_node_consume_transient(node); /* 读完脉冲对象回到缺省 */
    return rc;
  }
}

/* 装置侧 SetDataValues。一个 $ 写数据集；否则写该对象。本地写入 client_id 为 0。 */
int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len) {
  IecNode *node = NULL;
  char fc[4];
  const char *dom;
  int mms_err = 0;
  if (!model || !item) return IEC_ERR_ARG;
  if (len > 0 && !values) return IEC_ERR_ARG;
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  if (!svc_can_write(model, dom, item)) return IEC_ERR_STATE;
  if (!strchr(item, '$')) return IEC_ERR_ARG;
  if (iec_dollar_count(item) == 1) return iec_model_dataset_write(model, dom, item, values, len);
  {
    int cr, mms_err = 0;
    cr = iec_cb_mms(model, dom, item, 1, values, len, NULL, &mms_err, 0);
    if (cr == 0) return IEC_OK;
    if (cr < 0) return mms_err == IEC_MMS_DA_MISSING || mms_err == IEC_MMS_DA_NONEXIST ? IEC_ERR_NOT_FOUND : IEC_ERR;
  }
  if (iec_model_lookup_mms(model, dom, item, &node, fc, sizeof(fc)) != IEC_OK || !node) return IEC_ERR_NOT_FOUND;
  return iec_apply_data(model, node, values, len, fc, 0, &mms_err);
}

/* 装置侧列出该 LN 下各类控制块 MMS 名。 */
int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap) {
  static const int kinds[] = {IEC_LN_BRCB, IEC_LN_URCB, IEC_LN_LCB, IEC_LN_SGCB, IEC_LN_GOCB, IEC_LN_MSVCB, IEC_LN_USVCB};
  size_t used = 0;
  int i;
  if (!model || !ln) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* SCL Services 没开 GetDirectory */
  if (buf && cap) buf[0] = 0;
  for (i = 0; i < (int)(sizeof(kinds) / sizeof(kinds[0])); i++) {
    char part[65536];
    const char *p;
    part[0] = 0;
    {
      int lrc = ln_objects_do(model, domain, ln, kinds[i], part, sizeof(part));
      if (lrc != IEC_OK) return lrc;
    }
    p = part;
    while (*p) {
      const char *nl = strchr(p, '\n');
      size_t w = nl ? (size_t)(nl - p) : strlen(p);
      char line[IEC_MMS_ITEM_MAX];
      if (w >= sizeof(line)) return IEC_ERR_ARG;
      memcpy(line, p, w);
      line[w] = 0;
      if (put_line(buf, cap, &used, line) != IEC_OK) return IEC_ERR_ARG;
      if (!nl) break;
      p = nl + 1;
    }
  }
  return IEC_OK;
}

/* 装置侧 GetAllCBValues：每个控制块使能或 ActSG，MMS Data 依次写入 dst。 */
int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap,
                            size_t *out_len) {
  char names[65536];
  const char *p;
  const char *dom;
  IecBuf data;
  int i;
  if (out_len) *out_len = 0;
  if (!model || !ln) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETCB) && !(model->svc & IEC_SVC_GSEDIR)) return IEC_ERR_STATE;
  dom = dom_of(model, domain);
  if (!dom) return IEC_ERR_NOT_FOUND;
  names[0] = 0;
  {
    static const int kinds[] = {IEC_LN_BRCB, IEC_LN_URCB, IEC_LN_LCB, IEC_LN_SGCB, IEC_LN_GOCB, IEC_LN_MSVCB,
                                IEC_LN_USVCB};
    size_t used = 0;
    int k;
    for (k = 0; k < (int)(sizeof(kinds) / sizeof(kinds[0])); k++) {
      char part[65536];
      const char *q;
      if (kinds[k] != IEC_LN_GOCB && kinds[k] != IEC_LN_MSVCB && kinds[k] != IEC_LN_USVCB &&
          !(model->svc & IEC_SVC_GETCB))
        continue; /* 只有 GSEDir 时只列 GOOSE/SV */
      part[0] = 0;
      if (ln_objects_do(model, dom, ln, kinds[k], part, sizeof(part)) != IEC_OK) return IEC_ERR;
      q = part;
      while (*q) {
        const char *nl = strchr(q, '\n');
        size_t w = nl ? (size_t)(nl - q) : strlen(q);
        char line[IEC_MMS_ITEM_MAX];
        if (w >= sizeof(line)) return IEC_ERR_ARG;
        memcpy(line, q, w);
        line[w] = 0;
        if (put_line(names, sizeof(names), &used, line) != IEC_OK) return IEC_ERR_ARG;
        if (!nl) break;
        q = nl + 1;
      }
    }
  }
  memset(&data, 0, sizeof(data));
  p = names;
  while (*p) {
    const char *nl = strchr(p, '\n');
    size_t w = nl ? (size_t)(nl - p) : strlen(p);
    char item[IEC_MMS_ITEM_MAX];
    if (w >= sizeof(item)) return IEC_ERR_ARG;
    memcpy(item, p, w);
    item[w] = 0;
    {
      int found = 0;
      if (strstr(item, "$BR$") || strstr(item, "$RP$")) {
        for (i = 0; i < model->nrcb; i++) {
          char one[IEC_MMS_ITEM_MAX];
          const IecRcb *r = &model->rcbs[i];
          if (!r->ln || !r->name) continue;
          if (mms_path(one, sizeof(one), r->ln->name, r->buffered ? IEC_FC_BR : IEC_FC_RP, r->name) != 0) {
            iec_buf_free(&data);
            return IEC_ERR_ARG;
          }
          if (strcmp(one, item) == 0) {
            iec_buf_bool(&data, 0x83, r->enabled);
            found = 1;
          }
        }
      } else if (strstr(item, "$GO$")) {
        for (i = 0; i < model->ngse; i++) {
          char one[IEC_MMS_ITEM_MAX];
          const IecGse *g = &model->gses[i];
          if (!g->ln || !g->name) continue;
          if (mms_path(one, sizeof(one), g->ln->name, IEC_FC_GO, g->name) != 0) {
            iec_buf_free(&data);
            return IEC_ERR_ARG;
          }
          if (strcmp(one, item) == 0) {
            iec_buf_bool(&data, 0x83, g->go_ena);
            found = 1;
          }
        }
      } else if (strstr(item, "$MS$") || strstr(item, "$US$")) {
        for (i = 0; i < model->nsv; i++) {
          char one[IEC_MMS_ITEM_MAX];
          const IecSvCb *sv = &model->svs[i];
          if (!sv->ln || !sv->name) continue;
          if (mms_path(one, sizeof(one), sv->ln->name, sv->uni ? IEC_FC_US : IEC_FC_MS, sv->name) != 0) {
            iec_buf_free(&data);
            return IEC_ERR_ARG;
          }
          if (strcmp(one, item) == 0) {
            iec_buf_bool(&data, 0x83, sv->sv_ena);
            found = 1;
          }
        }
      } else if (strstr(item, "$LG$")) {
        for (i = 0; i < model->nlcb; i++) {
          char one[IEC_MMS_ITEM_MAX];
          const IecLcb *l = &model->lcbs[i];
          if (!l->ln || !l->name) continue;
          if (mms_path(one, sizeof(one), l->ln->name, IEC_FC_LG, l->name) != 0) {
            iec_buf_free(&data);
            return IEC_ERR_ARG;
          }
          if (strcmp(one, item) == 0) {
            iec_buf_bool(&data, 0x83, l->log_ena);
            found = 1;
          }
        }
      } else if (strstr(item, "SGCB")) {
        const IecLd *sld = iec_ld_of_domain(model, dom);
        if (strcmp(ln, "LLN0") == 0 && iec_ld_has_sgcb(model, sld)) {
          iec_buf_uint(&data, 0x86, (uint32_t)model->act_sg);
          found = 1;
        }
      }
      if (!found) {
        iec_buf_free(&data);
        return IEC_ERR_NOT_FOUND;
      }
    }
    if (!nl) break;
    p = nl + 1;
  }
  return take_buf(&data, dst, cap, out_len);
}

/* 把字符串拷进调用方缓冲。空指针这一项不写。 */
static int copy_out(char *dst, size_t cap, const char *s) {
  if (!dst || cap == 0) return IEC_OK;
  if (!s) s = "";
  if (strlen(s) >= cap) {
    dst[0] = 0;
    return IEC_ERR_ARG;
  }
  memcpy(dst, s, strlen(s) + 1);
  return IEC_OK;
}

/* 装置侧 Identify。字符串与 MMS Identify 相同，版本可带通讯档名。 */
int iec_model_identify(const IecModel *model, char *vendor, size_t vcap, char *mdl, size_t mcap, char *rev,
                       size_t rcap) {
  char revbuf[272];
  const char *v = (model && model->vendor[0]) ? model->vendor : "iec61850";
  const char *m = (model && model->ident_mdl[0]) ? model->ident_mdl : "libiec61850";
  const char *base = (model && model->revision[0]) ? model->revision : iec_version();
  const char *edname = iec_edition_name(model ? iec_model_edition(model) : 0);
  int rc, rn;
  if (!model) return IEC_ERR_ARG;
  if (edname && edname[0] && !strstr(base, edname))
    rn = snprintf(revbuf, sizeof(revbuf), "%s/%s", base, edname);
  else
    rn = snprintf(revbuf, sizeof(revbuf), "%s", base);
  if (rn < 0 || (size_t)rn >= sizeof(revbuf)) return IEC_ERR_ARG;
  rc = copy_out(vendor, vcap, v);
  if (rc != IEC_OK) return rc;
  rc = copy_out(mdl, mcap, m);
  if (rc != IEC_OK) return rc;
  return copy_out(rev, rcap, revbuf);
}

/* 装置侧 GetServerStatus。logical/physical 可空。缺省 0、0。 */
int iec_model_status(const IecModel *model, uint32_t *logical, uint32_t *physical) {
  if (!model) return IEC_ERR_ARG;
  if (logical) *logical = model->logical_st;
  if (physical) *physical = model->physical_st;
  return IEC_OK;
}

/* 装置侧改 GetServerStatus。logical/physical 只能是 0～3，与 ISO 9506 一致。 */
int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical) {
  if (!model) return IEC_ERR_ARG;
  if (logical > 3 || physical > 3) return IEC_ERR_ARG;
  model->logical_st = logical;
  model->physical_st = physical;
  return IEC_OK;
}

/* 按控制块 MMS 名找数据集。 */
static IecDataSet *cb_dataset(const IecModel *model, const char *domain, const char *cb) {
  const IecLd *ld = iec_ld_of_domain(model, domain);
  int i;
  char one[IEC_MMS_ITEM_MAX];
  if (!model || !cb || !ld) return NULL;
  for (i = 0; i < model->ngse; i++) {
    const IecGse *g = &model->gses[i];
    if (!g->ln || !g->name || g->ld != ld) continue;
    if (mms_path(one, sizeof(one), g->ln->name, IEC_FC_GO, g->name) != 0) return NULL;
    if (strcmp(one, cb) == 0) return g->ds;
  }
  for (i = 0; i < model->nsv; i++) {
    const IecSvCb *sv = &model->svs[i];
    if (!sv->ln || !sv->name || sv->ld != ld) continue;
    if (mms_path(one, sizeof(one), sv->ln->name, sv->uni ? IEC_FC_US : IEC_FC_MS, sv->name) != 0) return NULL;
    if (strcmp(one, cb) == 0) return sv->ds;
  }
  for (i = 0; i < model->nlcb; i++) {
    const IecLcb *l = &model->lcbs[i];
    if (!l->ln || !l->name || l->ld != ld) continue;
    if (mms_path(one, sizeof(one), l->ln->name, IEC_FC_LG, l->name) != 0) return NULL;
    if (strcmp(one, cb) == 0) return l->ds;
  }
  for (i = 0; i < model->nrcb; i++) {
    const IecRcb *r = &model->rcbs[i];
    if (!r->ln || !r->name || !r->ds || r->ds->ld != ld) continue;
    if (mms_path(one, sizeof(one), r->ln->name, r->buffered ? IEC_FC_BR : IEC_FC_RP, r->name) != 0) return NULL;
    if (strcmp(one, cb) == 0) return r->ds;
  }
  return NULL;
}

/* 控制块 DatSet 第 index 个成员 MMS 名。 */
int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf, size_t cap) {
  IecDataSet *ds;
  if (buf && cap) buf[0] = 0;
  if (!model || !cb || !buf || cap < 2 || index < 0) return IEC_ERR_ARG;
  if (!svc_can_cb_view(model, cb)) return IEC_ERR_STATE; /* 读控制块属性要 GetCBValues 或 GSEDir */
  ds = cb_dataset(model, domain, cb);
  if (!ds || !ds->mem || index >= ds->nmem || !ds->mem[index]) return IEC_ERR_NOT_FOUND;
  return iec_ds_item_at(ds, index, buf, cap);
}

/* 成员在控制块 DatSet 里的序号，从 0 起。 */
int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member, int *index) {
  IecDataSet *ds;
  int i;
  char mem[IEC_MMS_ITEM_MAX];
  if (!model || !cb || !member || !index) return IEC_ERR_ARG;
  if (!svc_can_cb_view(model, cb)) return IEC_ERR_STATE; /* 读控制块属性要 GetCBValues 或 GSEDir */
  ds = cb_dataset(model, domain, cb);
  if (!ds || !ds->mem) return IEC_ERR_NOT_FOUND;
  for (i = 0; i < ds->nmem; i++) {
    /* 成员拼不出 MMS 名时整次查找失败，不能跳过。 */
    if (!ds->mem[i] || iec_ds_item_at(ds, i, mem, sizeof(mem)) != 0) return IEC_ERR_NOT_FOUND;
    if (strcmp(mem, member) == 0) {
      *index = i;
      return IEC_OK;
    }
  }
  return IEC_ERR_NOT_FOUND;
}

/* GetGoReference。 */
int iec_goose_ref(const IecModel *model, const char *domain, const char *gocb, int index, char *buf, size_t cap) {
  return iec_model_ds_ref(model, domain, gocb, index, buf, cap);
}

/* GetGOOSEElementNumber。 */
int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member, int *index) {
  return iec_model_ds_element(model, domain, gocb, member, index);
}

/* GetMSVReference / GetUSVReference。 */
int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap) {
  return iec_model_ds_ref(model, domain, svcb, index, buf, cap);
}

/* GetMSVElementNumber / GetUSVElementNumber。 */
int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index) {
  return iec_model_ds_element(model, domain, svcb, member, index);
}
