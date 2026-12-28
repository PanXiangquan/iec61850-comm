/* 数据集：查找、CreateDataSet、DeleteDataSet、改预配置成员。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 节点是数据集成员，或成员的子节点时，返回成员下标。
   ds 数据集；node 数据节点。 */
int iec_ds_index(const IecDataSet *ds, const IecNode *node) {
  int i;
  if (!ds || !node) return -1;
  for (i = 0; i < ds->nmem; i++) {
    const IecNode *p;
    if (ds->mem[i] == node) return i;
    for (p = node; p; p = p->parent)
      if (p == ds->mem[i]) return i;
  }
  return -1;
}

/* 节点编成 LN$FC$路径。从叶子往上走到逻辑节点。
   node 数据节点；item MMS 对象名；cap 缓冲容量。 */
int iec_node_mms_item(const IecNode *node, char *item, size_t cap) {
  const IecNode *parts[64];
  const IecNode *p;
  const char *fc = "";
  int n = 0;
  int i;
  int w;
  size_t used;
  if (!node || !item || cap < 8) return IEC_ERR_ARG;
  item[0] = 0;
  /* 从叶子往上走到 LN，嵌套 SDI 加深时仍能拼出完整 MMS 名。 */
  for (p = node; p; p = p->parent) {
    if (n >= 64) return IEC_ERR_ARG;
    parts[n++] = p;
    if (p->fc[0]) fc = p->fc;
  }
  if (n < 2 || !parts[n - 1]->name) return IEC_ERR_ARG;
  w = snprintf(item, cap, "%s$%s", parts[n - 1]->name, fc[0] ? fc : "ST");
  if (w < 0 || (size_t)w >= cap) return IEC_ERR_ARG;
  used = (size_t)w;
  for (i = n - 2; i >= 0; i--) {
    const char *nm = parts[i]->name ? parts[i]->name : "";
    w = snprintf(item + used, cap - used, "$%s", nm);
    if (w < 0 || used + (size_t)w >= cap) return IEC_ERR_ARG;
    used += (size_t)w;
  }
  return IEC_OK;
}

/* 数据集第 i 个成员的功能约束。
   ds 数据集；i 下标，从 0 起。 */
const char *iec_ds_fc_at(const IecDataSet *ds, int i) {
  if (!ds || i < 0 || i >= ds->nmem) return "";
  if (ds->mem && ds->mem[i] && ds->mem[i]->fc[0]) return ds->mem[i]->fc;
  if (ds->mem_fc && ds->mem_fc[i] && ds->mem_fc[i][0]) return ds->mem_fc[i];
  return "ST";
}

/* 数据集第 i 个成员写成 LN$FC$…。整 DO 且节点无 fc 时用 mem_fc。
   ds 数据集；i 下标；item 写出；cap 容量。 */
int iec_ds_item_at(const IecDataSet *ds, int i, char *item, size_t cap) {
  const IecNode *node;
  const char *fc;
  if (!ds || !item || i < 0 || i >= ds->nmem || !ds->mem || !ds->mem[i]) return IEC_ERR_ARG;
  node = ds->mem[i];
  if (node->fc[0]) return iec_node_mms_item(node, item, cap);
  fc = iec_ds_fc_at(ds, i);
  {
    const IecNode *parts[64];
    const IecNode *p;
    int n = 0, k, w;
    size_t used;
    for (p = node; p; p = p->parent) {
      if (n >= 64) return IEC_ERR_ARG;
      parts[n++] = p;
    }
    if (n < 2 || !parts[n - 1]->name) return IEC_ERR_ARG;
    w = snprintf(item, cap, "%s$%s", parts[n - 1]->name, fc && fc[0] ? fc : "ST");
    if (w < 0 || (size_t)w >= cap) return IEC_ERR_ARG;
    used = (size_t)w;
    for (k = n - 2; k >= 0; k--) {
      const char *nm = parts[k]->name ? parts[k]->name : "";
      w = snprintf(item + used, cap - used, "$%s", nm);
      if (w < 0 || used + (size_t)w >= cap) return IEC_ERR_ARG;
      used += (size_t)w;
    }
  }
  return IEC_OK;
}

/* 条目名是 LN$数据集。domain 可空用第一个 LD。 */
static IecDataSet *ds_of_item(const IecModel *model, const char *domain, const char *item) {
  const IecLd *ld;
  const char *cut;
  char ln[IEC_LN_NAME_MAX];
  size_t n;
  int i;
  if (!model || !item) return NULL;
  ld = iec_ld_of_domain(model, domain);
  if (!ld) return NULL;
  /* MMS DatSet 是 domain/LN$名；目录请求仍用 LN$名。两种都认。 */
  if (domain && domain[0]) {
    size_t dn = strlen(domain);
    if (strncmp(item, domain, dn) == 0 && item[dn] == '/') item += dn + 1;
  }
  cut = strchr(item, '$');
  if (!cut || cut == item || strchr(cut + 1, '$')) return NULL;
  n = (size_t)(cut - item);
  if (n >= sizeof(ln)) return NULL;
  memcpy(ln, item, n);
  ln[n] = 0;
  for (i = 0; i < model->nset; i++) {
    IecDataSet *ds = model->sets[i];
    if (ds->ld == ld && ds->name && strcmp(ds->name, cut + 1) == 0) {
      if (!ds->ln || (ds->ln->name && strcmp(ds->ln->name, ln) == 0)) return ds;
    }
  }
  return NULL;
}

/* 条目名是 LN$数据集。
   model 模型句柄；domain MMS 域名；item MMS 对象名。 */
IecDataSet *iec_ds_by_item(IecModel *model, const char *domain, const char *item) {
  return ds_of_item(model, domain, item);
}

/* 从 MMS Data 取出可见字符串。标签须为 0x8A。 */
int iec_mms_take_vis(const uint8_t *p, size_t n, char *dst, size_t cap) {
  const uint8_t *val;
  size_t l;
  if (!dst || cap == 0) return -1;
  dst[0] = 0;
  if (iec_rd_want(p, n, IEC_MMS_DATA_VIS, &val, &l) != 0 || l >= cap) return -1;
  if (!iec_vis_charset_ok(val, l)) return -1; /* VisibleString 只能 ISO 646 可打印 */
  memcpy(dst, val, l);
  dst[l] = 0;
  return 0;
}

/* 控制块 DatSet：空串清空；找不到返回 -1；换数据集则 ConfRev++。 */
int iec_cb_bind_datset(IecModel *model, IecLd *ld, IecNode *ln, const char *text, IecDataSet **dsp, uint32_t *conf_rev) {
  IecDataSet *ds;
  if (!model || !dsp) return -1;
  if (!text || !text[0]) {
    if (*dsp) {
      *dsp = NULL;
      if (conf_rev) (*conf_rev)++;
    }
    return 0;
  }
  ds = iec_ds_find_ref(model, ld, ln, text);
  if (!ds) return -1;
  if (ds != *dsp) {
    *dsp = ds;
    if (conf_rev) (*conf_rev)++;
  }
  return 0;
}

/* 8-1 对象引用，如 DEMOLD0/LLN0$GO$gcb。装不下失败，不截断。 */
int iec_cb_obj_ref(const IecLd *ld, const IecNode *ln, const char *fc, const char *name, char *dst, size_t cap) {
  int n;
  if (!dst || cap == 0) return -1;
  n = snprintf(dst, cap, "%s/%s$%s$%s", ld && ld->domain ? ld->domain : "", ln && ln->name ? ln->name : "",
               fc ? fc : "", name ? name : "");
  if (n < 0 || (size_t)n >= cap) {
    dst[0] = 0;
    return -1;
  }
  return 0;
}

/* 数据集写成 8-1 MMS 引用 domain/LN$名。装不下失败，不截断。 */
int iec_ds_mms_ref(const IecDataSet *ds, char *dst, size_t cap) {
  int n;
  if (!dst || cap == 0) return -1;
  dst[0] = 0;
  if (!ds || !ds->name) return -1;
  if (ds->ld && ds->ld->domain && ds->ln && ds->ln->name)
    n = snprintf(dst, cap, "%s/%s$%s", ds->ld->domain, ds->ln->name, ds->name);
  else
    n = snprintf(dst, cap, "%s", ds->name);
  if (n < 0 || (size_t)n >= cap) {
    dst[0] = 0;
    return -1;
  }
  return 0;
}

/* 数据集第 i 个成员写成 8-1 对象引用 domain/LN$FC$…。装不下失败，不截断。 */
int iec_ds_mem_mms_ref(const IecDataSet *ds, int i, char *dst, size_t cap) {
  char item[IEC_MMS_ITEM_MAX];
  int n;
  if (!dst || cap == 0) return -1;
  dst[0] = 0;
  if (iec_ds_item_at(ds, i, item, sizeof(item)) != IEC_OK) return -1;
  if (ds && ds->ld && ds->ld->domain)
    n = snprintf(dst, cap, "%s/%s", ds->ld->domain, item);
  else
    n = snprintf(dst, cap, "%s", item);
  if (n < 0 || (size_t)n >= cap) {
    dst[0] = 0;
    return -1;
  }
  return 0;
}

/* 按逻辑设备和名字找数据集。 */
IecDataSet *iec_ds_find(IecModel *model, IecLd *ld, const char *name) {
  int i;
  if (!model || !name) return NULL;
  for (i = 0; i < model->nset; i++) {
    IecDataSet *ds = model->sets[i];
    if (ld && ds->ld != ld) continue;
    if (ds->name && strcmp(ds->name, name) == 0) return ds;
  }
  return NULL;
}

/* 按引用文本找数据集。 */
IecDataSet *iec_ds_find_ref(IecModel *model, IecLd *ld, IecNode *ln, const char *text) {
  const char *base = text;
  const char *d;
  if (!model || !text || !text[0]) return NULL;
  d = strrchr(text, '$');
  if (!d) d = strrchr(text, '.');
  if (d && d[1]) base = d + 1;
  {
    int i;
    for (i = 0; i < model->nset; i++) {
      IecDataSet *ds = model->sets[i];
      if (!ds->name || strcmp(ds->name, base) != 0) continue;
      if (ld && ds->ld != ld) continue;
      if (ln && ds->ln && ds->ln != ln) continue;
      return ds;
    }
  }
  return NULL;
}

/* 报告、GOOSE、采样值或日志还引用着这个数据集。
   model 模型句柄；ds 数据集。 */
static int ds_used(const IecModel *model, const IecDataSet *ds) {
  int i;
  if (!model || !ds) return 0;
  for (i = 0; i < model->nrcb; i++)
    if (model->rcbs[i].ds == ds) return 1;
  for (i = 0; i < model->ngse; i++)
    if (model->gses[i].ds == ds) return 1;
  for (i = 0; i < model->nsv; i++)
    if (model->svs[i].ds == ds) return 1;
  for (i = 0; i < model->nlcb; i++)
    if (model->lcbs[i].ds == ds) return 1;
  return 0;
}

/* CreateDataSet 的数据集名：Ed2 起要守 tDataSetName 字符。 */
static int ds_name_acsi(const char *s) {
  const unsigned char *p;
  if (!s || !s[0]) return 0;
  if (!((s[0] >= 'A' && s[0] <= 'Z') || (s[0] >= 'a' && s[0] <= 'z'))) return 0;
  for (p = (const unsigned char *)s + 1; *p; p++) {
    if (*p >= '0' && *p <= '9') continue;
    if (*p >= 'A' && *p <= 'Z') continue;
    if (*p >= 'a' && *p <= 'z') continue;
    if (*p == '_') continue;
    return 0;
  }
  return 1;
}

/* 按 CreateDataSet 建一个可删除的数据集。
   model 模型句柄；domain MMS 域名；item MMS 对象名；members 数据集成员名；nmem 成员个数。 */
int iec_ds_create(IecModel *model, const char *domain, const char *item, const char *const *members, int nmem) {
  iec_model_lock(model);

  IecLd *ld;
  IecDataSet *ds;
  IecDataSet **arr;
  const char *cut;
  char ln[IEC_LN_NAME_MAX];
  size_t n;
  int i;
  if (!model || !item || nmem < 1 || !members) { iec_model_unlock(model); return IEC_ERR_ARG; } /* CreateDataSet 至少要有一个成员 */
  if (!(model->svc & IEC_SVC_DYNSET)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开动态数据集 */
  {
    uint32_t attr_cap = model->cap_dyn_attr != 0xffffffffu ? model->cap_dyn_attr : IEC_DYN_DS_ATTR;
    uint32_t ds_cap = model->cap_dyn_ds != 0xffffffffu ? model->cap_dyn_ds : IEC_DYN_DS_MAX;
    if ((uint32_t)nmem > attr_cap) { iec_model_unlock(model); return IEC_ERR_ARG; } /* DynDataSet maxAttributes；没写则 256 */
    {
      int k, ndyn = 0;
      for (k = 0; k < model->nset; k++)
        if (model->sets[k] && model->sets[k]->dynamic) ndyn++;
      if ((uint32_t)ndyn >= ds_cap) { iec_model_unlock(model); return IEC_ERR_STATE; } /* DynDataSet max；没写则 256 */
    }
  }
  if (iec_ds_by_item(model, domain, item)) { iec_model_unlock(model); return IEC_ERR_STATE; }
  ld = iec_ld_by_name(model, domain);
  if (!ld) { iec_model_unlock(model); return IEC_ERR_NOT_FOUND; }
  cut = strchr(item, '$');
  if (!cut || cut == item || strchr(cut + 1, '$')) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (model->scl_edition >= IEC_EDITION_2 && strlen(cut + 1) > 32) { iec_model_unlock(model); return IEC_ERR_ARG; } /* tDataSetName */
  if (model->scl_edition >= IEC_EDITION_2 && !ds_name_acsi(cut + 1)) { iec_model_unlock(model); return IEC_ERR_ARG; } /* tDataSetName 字符 */
  if (model->name_len && strlen(cut + 1) > model->name_len) { iec_model_unlock(model); return IEC_ERR_ARG; } /* Services nameLength */
  n = (size_t)(cut - item);
  if (n >= sizeof(ln)) { iec_model_unlock(model); return IEC_ERR_ARG; }
  memcpy(ln, item, n);
  ln[n] = 0;
  ds = (IecDataSet *)calloc(1, sizeof(IecDataSet));
  if (!ds) { iec_model_unlock(model); return IEC_ERR_NOMEM; }
  ds->name = iec_arena_str(model, cut + 1);
  ds->ld = ld;
  ds->ln = iec_ld_find_ln(ld, ln);
  ds->dynamic = 1;
  if (!ds->ln || !ds->name) {
    free(ds);
    iec_model_unlock(model); return IEC_ERR_NOT_FOUND;
  }
  if (nmem > 0) {
    ds->mem = (IecNode **)calloc((size_t)nmem, sizeof(IecNode *));
    ds->mem_fc = (char **)calloc((size_t)nmem, sizeof(char *));
    if (!ds->mem || !ds->mem_fc) {
      free(ds->mem);
      free(ds->mem_fc);
      free(ds);
      iec_model_unlock(model); return IEC_ERR_NOMEM;
    }
    for (i = 0; i < nmem; i++) {
      IecNode *node = NULL;
      char fc[4];
      if (iec_model_lookup_mms(model, domain, members[i], &node, fc, sizeof(fc)) != IEC_OK || !node) {
        free(ds->mem);
        free(ds->mem_fc);
        free(ds);
        iec_model_unlock(model); return IEC_ERR_NOT_FOUND;
      }
      {
        int j;
        for (j = 0; j < i; j++)
          if (ds->mem[j] == node) {
            free(ds->mem);
            free(ds->mem_fc);
            free(ds);
            iec_model_unlock(model); return IEC_ERR_ARG; /* CreateDataSet 成员不能重复 */
          }
      }
      ds->mem[i] = node;
      ds->mem_fc[i] = iec_arena_str(model, fc);
      if (!ds->mem_fc[i]) {
        free(ds->mem);
        free(ds->mem_fc);
        free(ds);
        iec_model_unlock(model); return IEC_ERR_NOMEM;
      }
    }
    ds->nmem = nmem;
  }
  arr = (IecDataSet **)realloc(model->sets, (size_t)(model->nset + 1) * sizeof(IecDataSet *));
  if (!arr) {
    free(ds->mem);
    free(ds->mem_fc);
    free(ds);
    iec_model_unlock(model); return IEC_ERR_NOMEM;
  }
  model->sets = arr;
  model->sets[model->nset++] = ds;
  iec_model_unlock(model); return IEC_OK;
}

/* 引用该数据集的报告、GOOSE、采样值或日志是否正在使能。 */
static int ds_cb_enabled(const IecModel *model, const IecDataSet *ds) {
  int i;
  if (!model || !ds) return 0;
  for (i = 0; i < model->nrcb; i++)
    if (model->rcbs[i].ds == ds && model->rcbs[i].enabled) return 1;
  for (i = 0; i < model->ngse; i++)
    if (model->gses[i].ds == ds && model->gses[i].go_ena) return 1;
  for (i = 0; i < model->nsv; i++)
    if (model->svs[i].ds == ds && model->svs[i].sv_ena) return 1;
  for (i = 0; i < model->nlcb; i++)
    if (model->lcbs[i].ds == ds && model->lcbs[i].log_ena) return 1;
  return 0;
}

/* 成员改完后清掉旧报告缓冲，并给引用它的报告/GOOSE/SV 把 ConfRev 加一。 */
static void ds_after_modify(IecModel *model, const IecDataSet *ds, int changed) {
  int i;
  if (!model || !ds || !changed) return;
  for (i = 0; i < model->nrcb; i++) {
    if (model->rcbs[i].ds != ds) continue;
    model->rcbs[i].buf_len = 0;
    model->rcbs[i].buf_head = 0;
    model->rcbs[i].conf_rev++;
  }
  for (i = 0; i < model->ngse; i++)
    if (model->gses[i].ds == ds) model->gses[i].conf_rev++;
  for (i = 0; i < model->nsv; i++)
    if (model->svs[i].ds == ds) model->svs[i].conf_rev++;
}

/* 改 SCL 装入的预配置数据集。ConfDataSet modify 为 false 时拒绝。
   model 模型句柄；domain MMS 域名；item MMS 对象名；members 新成员；nmem 个数。 */
int iec_ds_modify(IecModel *model, const char *domain, const char *item, const char *const *members, int nmem) {
  iec_model_lock(model);

  IecDataSet *ds;
  IecNode **mem;
  char **mem_fc;
  int i, changed = 0;
  if (!model || !item || nmem < 1 || !members) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!model->conf_ds_mod) { iec_model_unlock(model); return IEC_ERR_STATE; } /* ConfDataSet modify=false，不能改预配置成员 */
  ds = ds_of_item(model, domain, item);
  if (!ds) { iec_model_unlock(model); return IEC_ERR_NOT_FOUND; }
  if (ds->dynamic) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 动态数据集请删再建 */
  if (ds_cb_enabled(model, ds)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 引用它的控制块还开着 */
  if (model->cap_conf_attr != 0xffffffffu && (uint32_t)nmem > model->cap_conf_attr)
    { iec_model_unlock(model); return IEC_ERR_ARG; } /* ConfDataSet maxAttributes */
  mem = (IecNode **)calloc((size_t)nmem, sizeof(IecNode *));
  mem_fc = (char **)calloc((size_t)nmem, sizeof(char *));
  if (!mem || !mem_fc) {
    free(mem);
    free(mem_fc);
    { iec_model_unlock(model); return IEC_ERR_NOMEM; }
  }
  for (i = 0; i < nmem; i++) {
    IecNode *node = NULL;
    char fc[4];
    int j;
    if (!members[i] || iec_model_lookup_mms(model, domain, members[i], &node, fc, sizeof(fc)) != IEC_OK || !node) {
      free(mem);
      free(mem_fc);
      { iec_model_unlock(model); return IEC_ERR_NOT_FOUND; }
    }
    for (j = 0; j < i; j++)
      if (mem[j] == node) {
        free(mem);
        free(mem_fc);
        { iec_model_unlock(model); return IEC_ERR_ARG; } /* 成员不能重复 */
      }
    mem[i] = node;
    mem_fc[i] = iec_arena_str(model, fc);
    if (!mem_fc[i]) {
      free(mem);
      free(mem_fc);
      { iec_model_unlock(model); return IEC_ERR_NOMEM; }
    }
  }
  if (ds->nmem != nmem) changed = 1;
  else {
    for (i = 0; i < nmem; i++)
      if (ds->mem[i] != mem[i]) changed = 1;
  }
  free(ds->mem);
  free(ds->mem_fc);
  ds->mem = mem;
  ds->mem_fc = mem_fc;
  ds->nmem = nmem;
  ds_after_modify(model, ds, changed);
  { iec_model_unlock(model); return IEC_OK; }
}

/* 只能删动态数据集，还被控制块引用时不删。
   model 模型句柄；domain MMS 域名；item MMS 对象名。 */
int iec_ds_delete(IecModel *model, const char *domain, const char *item) {
  iec_model_lock(model);

  IecDataSet *ds;
  int i;
  if (!model) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_DYNSET)) { iec_model_unlock(model); return IEC_ERR_STATE; }
  ds = iec_ds_by_item(model, domain, item);
  if (!ds) { iec_model_unlock(model); return IEC_ERR_NOT_FOUND; }
  if (!ds->dynamic || ds_used(model, ds)) { iec_model_unlock(model); return IEC_ERR_STATE; }
  for (i = 0; i < model->nset; i++)
    if (model->sets[i] == ds) break;
  free(ds->mem);
  free(ds->mem_fc);
  free(ds);
  if (i + 1 < model->nset)
    memmove(&model->sets[i], &model->sets[i + 1], (size_t)(model->nset - i - 1) * sizeof(IecDataSet *));
  model->nset--;
  iec_model_unlock(model); return IEC_OK;
}

/* 指定逻辑设备下的数据集个数。domain 可空。 */
int iec_model_dataset_count(const IecModel *model, const char *domain) {
  const IecLd *ld;
  int i, c = 0;
  if (!model || !(model->svc & IEC_SVC_GETDIR)) return 0; /* SCL Services 没开 GetDirectory */
  ld = iec_ld_of_domain(model, domain);
  if (!ld) return 0;
  for (i = 0; i < model->nset; i++)
    if (model->sets[i] && model->sets[i]->ld == ld) c++;
  return c;
}

/* 第 index 个数据集写成 LN$name。domain 可空。 */
int iec_model_dataset_item(const IecModel *model, const char *domain, int index, char *item, size_t cap) {
  const IecLd *ld;
  int i, c = 0;
  if (item && cap > 0) item[0] = 0;
  if (!model || !item || cap < 2 || index < 0) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* SCL Services 没开 GetDirectory */
  ld = iec_ld_of_domain(model, domain);
  if (!ld) return IEC_ERR_NOT_FOUND;
  for (i = 0; i < model->nset; i++) {
    IecDataSet *ds = model->sets[i];
    const char *ln;
    const char *nm;
    int w;
    if (!ds || ds->ld != ld) continue;
    if (c != index) {
      c++;
      continue;
    }
    ln = ds->ln && ds->ln->name ? ds->ln->name : "";
    nm = ds->name ? ds->name : "";
    w = snprintf(item, cap, "%s$%s", ln, nm);
    if (w < 0 || (size_t)w >= cap) {
      item[0] = 0;
      return IEC_ERR_ARG;
    }
    return IEC_OK;
  }
  return IEC_ERR_NOT_FOUND;
}

/* 数据集成员个数。item 形如 LN$name。找不到 0。 */
int iec_model_dataset_member_count(const IecModel *model, const char *domain, const char *item) {
  const IecDataSet *ds;
  if (!model || !(model->svc & IEC_SVC_DSDIR)) return 0; /* SCL Services 没开 DataSetDirectory */
  ds = ds_of_item(model, domain, item);
  return ds ? ds->nmem : 0;
}

/* 第 index 个数据集成员。越界 NULL。 */
IecNode *iec_model_dataset_member_at(IecModel *model, const char *domain, const char *item, int index) {
  IecDataSet *ds;
  if (!model || index < 0) return NULL;
  if (!(model->svc & IEC_SVC_DSDIR)) return NULL; /* SCL Services 没开 DataSetDirectory */
  ds = ds_of_item(model, domain, item);
  if (!ds || index >= ds->nmem || !ds->mem) return NULL;
  return ds->mem[index];
}

/* 非 0 表示 CreateDataSet 建的可删数据集。找不到 0。 */
int iec_model_dataset_dynamic(const IecModel *model, const char *domain, const char *item) {
  const IecDataSet *ds;
  if (!model || !(model->svc & IEC_SVC_DSDIR)) return 0; /* SCL Services 没开 DataSetDirectory */
  ds = ds_of_item(model, domain, item);
  return ds && ds->dynamic ? 1 : 0;
}

/* 装置侧建动态数据集，与主站 CreateDataSet 同一套内部实现。 */
int iec_model_dataset_create(IecModel *model, const char *domain, const char *item, const char *const *members,
                             int nmem) {
  return iec_ds_create(model, domain, item, members, nmem);
}

/* 装置侧删动态数据集。SCL 装入的或仍被控制块引用时失败。 */
int iec_model_dataset_delete(IecModel *model, const char *domain, const char *item) {
  return iec_ds_delete(model, domain, item);
}

/* 装置侧改预配置数据集的成员。动态数据集、modify=false、或控制块使能时失败。 */
int iec_model_dataset_modify(IecModel *model, const char *domain, const char *item, const char *const *members,
                             int nmem) {
  return iec_ds_modify(model, domain, item, members, nmem);
}

/* 装置侧 GetDataSetValues：各成员编成 MMS Data 依次写入 dst。 */
int iec_model_dataset_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap,
                           size_t *out_len) {
  IecDataSet *ds;
  IecBuf b;
  int i;
  if (out_len) *out_len = 0;
  if (!model || !item || !dst || cap == 0) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDS)) return IEC_ERR_STATE; /* SCL Services 没开 GetDataSetValue */
  ds = iec_ds_by_item(model, domain, item);
  if (!ds) return IEC_ERR_NOT_FOUND;
  memset(&b, 0, sizeof(b));
  for (i = 0; i < ds->nmem; i++) {
    IecNode *n = ds->mem ? ds->mem[i] : NULL;
    if (!n || iec_encode_data(&b, n, iec_ds_fc_at(ds, i), n->kind == IEC_KIND_STRUCT || !n->fc[0]) != IEC_OK) {
      iec_buf_free(&b);
      return n ? IEC_ERR : IEC_ERR_NOT_FOUND;
    }
  }
  if (b.len > cap) {
    iec_buf_free(&b);
    return IEC_ERR_ARG;
  }
  if (b.len) memcpy(dst, b.data, b.len);
  if (out_len) *out_len = b.len;
  iec_buf_free(&b);
  for (i = 0; i < ds->nmem; i++)
    if (ds->mem && ds->mem[i]) iec_node_consume_transient(ds->mem[i]); /* 读完脉冲对象回到缺省 */
  return IEC_OK;
}

/* 装置侧 SetDataSetValues：按成员顺序吃掉拼接的 MMS Data。 */
int iec_model_dataset_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len) {
  IecDataSet *ds;
  IecRd rd;
  int i, mms_err = 0;
  if (!model || !item) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SETDS)) return IEC_ERR_STATE; /* SCL Services 没开 SetDataSetValue */
  if (len > 0 && !values) return IEC_ERR_ARG;
  ds = iec_ds_by_item(model, domain, item);
  if (!ds) return IEC_ERR_NOT_FOUND;
  rd.p = values;
  rd.n = len;
  rd.off = 0;
  for (i = 0; i < ds->nmem; i++) {
    size_t start = rd.off;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    IecNode *n = ds->mem ? ds->mem[i] : NULL;
    int rc;
    if (!n) return IEC_ERR_NOT_FOUND;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) return IEC_ERR_ARG;
    if (tag != IEC_MMS_DATA_BOOL && tag != IEC_MMS_DATA_BITSTR && tag != IEC_MMS_DATA_INT &&
        tag != IEC_MMS_DATA_UINT && tag != IEC_MMS_DATA_FLOAT && tag != IEC_MMS_DATA_OCTET &&
        tag != IEC_MMS_DATA_VIS && tag != IEC_MMS_DATA_UTF8 && tag != IEC_MMS_DATA_UTC &&
        tag != IEC_MMS_DATA_BTIME && tag != IEC_MMS_DATA_ARRAY && tag != IEC_MMS_DATA_STRUCT &&
        tag != IEC_ASN_ENUMERATED)
      return IEC_ERR_PARSE; /* 数据集成员必须是 MMS Data */
    rc = iec_apply_data(model, n, values + start, rd.off - start, iec_ds_fc_at(ds, i), 0, &mms_err);
    if (rc != IEC_OK) return rc;
  }
  if (rd.off != len) return IEC_ERR_ARG;
  return IEC_OK;
}
