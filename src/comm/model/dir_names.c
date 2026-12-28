/* dir.c：名字、逻辑节点与数据集目录。 */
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
  char (*item)[IEC_MMS_ITEM_MAX]; /* 各条 MMS 名 */
  int n; /* 个数。 */
  int cap; /* 容量。 */
  int err; /* 错误文本或错误标志。 */
} NameList;

/* 名字去重后追加。 */
static void append_name(NameList *L, const char *s);

/* 把控制块名追加进装置侧名字表。 */
static int names_put(void *u, const char *item) {
  NameList *nl = (NameList *)u;
  append_name(nl, item);
  return nl->err ? -1 : 0;
}

/* 释放名字表。 */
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

/* 把字符串追加到目录缓冲。 */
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

