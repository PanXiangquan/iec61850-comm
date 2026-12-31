/* log.c：日志与文件名。 */
/* 进程内日志、文件副本、日志控制块。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 往多行文本缓冲追加一行。 */
static int log_put_line(char *buf, size_t cap, size_t *used, const char *text);
/* 日志所在逻辑设备。 */
static IecLd *lcb_journal_ld(const IecLcb *l);
/* LogRef 里的日志名。 */
static const char *lcb_log_name(const IecLcb *l);
/* MMS LogRef 写成 domain/日志名。 */
static int lcb_mms_logref(const IecLcb *l, char *dst, size_t cap);
/* 写入的 LogRef 若是本日志域的 domain/名，收成日志名，方便对上 Journal。 */
static const char *lcb_norm_logref(const IecLcb *l, const char *ref);

/* SCL Services 没开这一位时装置侧接口失败。没写 Services 时开放。 */
static int svc_off(const IecModel *model, uint32_t bit) {
  return !model || !(model->svc & bit);
}

/* 同一名字在全模型出现几次。 */
static int log_name_hits(const IecModel *model, const char *name) {
  int i, n = 0;
  if (!model || !name) return 0;
  for (i = 0; i < model->nlog; i++)
    if (model->logs[i].name && strcmp(model->logs[i].name, name) == 0) n++;
  return n;
}

/* 按域名和日志名找。domain 空则只按名字。 */
static IecLog *log_find_dom(IecModel *model, const char *domain, const char *name) {
  int i;
  if (!model || !name) return NULL;
  for (i = 0; i < model->nlog; i++) {
    IecLog *lg = &model->logs[i];
    if (!lg->name || strcmp(lg->name, name) != 0) continue;
    if (!domain || !domain[0]) return lg;
    if (lg->domain && strcmp(lg->domain, domain) == 0) return lg;
  }
  return NULL;
}

/* 按日志名查找。重名时须写成 域名/日志名。找不到或重名未写域名返回 NULL。
   model 模型句柄；name 日志名或 域名/日志名。 */
IecLog *iec_log_find(IecModel *model, const char *name) {
  const char *slash;
  char dom[IEC_MMS_DOMAIN_MAX];
  size_t n;
  if (!model || !name || !name[0]) return NULL;
  slash = strchr(name, '/');
  if (slash && slash != name && slash[1]) {
    n = (size_t)(slash - name);
    if (n >= sizeof(dom)) return NULL;
    memcpy(dom, name, n);
    dom[n] = 0;
    return log_find_dom(model, dom, slash + 1);
  }
  if (log_name_hits(model, name) != 1) return NULL; /* 重名必须带域名 */
  return log_find_dom(model, NULL, name);
}

/* 按域名和日志名查找日志，可指定是否创建。 */
const IecLog *iec_log_find_c(const IecModel *model, const char *name) {
  return iec_log_find((IecModel *)model, name);
}

/* 列表用的名字：全模型唯一时用日志名，否则用 域名/日志名。 */
int iec_log_list_name(const IecModel *model, const IecLog *log, char *dst, size_t cap) {
  int w;
  if (!model || !log || !log->name || !dst || cap < 2) return IEC_ERR_ARG;
  if (log_name_hits(model, log->name) <= 1 || !log->domain || !log->domain[0])
    w = snprintf(dst, cap, "%s", log->name);
  else
    w = snprintf(dst, cap, "%s/%s", log->domain, log->name);
  if (w < 0 || (size_t)w >= cap) {
    dst[0] = 0;
    return IEC_ERR_ARG;
  }
  return IEC_OK;
}

/* 在指定逻辑设备上建日志。同一 LD 同名日志共用一份 Journal。
   model；ld 逻辑设备；ln 逻辑节点，可空；name 日志名。 */
int iec_log_ensure_ld(IecModel *model, IecLd *ld, IecNode *ln, const char *name) {
  IecLog *p, *hit;
  const char *dom;
  if (!model || !name || !name[0]) return IEC_ERR_ARG;
  dom = ld && ld->domain ? ld->domain : NULL;
  hit = log_find_dom(model, dom, name);
  if (hit) {
    if (!hit->ln && ln) hit->ln = ln;
    return IEC_OK;
  }
  if (model->nlog >= IEC_LOG_MAX) return IEC_ERR_STATE; /* Journal 份数满了 */
  p = (IecLog *)realloc(model->logs, (size_t)(model->nlog + 1) * sizeof(IecLog));
  if (!p) return IEC_ERR_NOMEM;
  model->logs = p;
  memset(&model->logs[model->nlog], 0, sizeof(IecLog));
  model->logs[model->nlog].name = iec_arena_str(model, name);
  if (!model->logs[model->nlog].name) return IEC_ERR_NOMEM;
  if (dom) {
    model->logs[model->nlog].domain = iec_arena_str(model, dom);
    if (!model->logs[model->nlog].domain) return IEC_ERR_NOMEM;
  }
  model->logs[model->nlog].ln = ln;
  model->nlog++;
  return IEC_OK;
}

/* 没有这份日志就建一个空 Journal，条数为 0。已有同名且唯一则直接成功。
   model 模型句柄；name 日志名。 */
int iec_log_ensure(IecModel *model, const char *name) {
  if (!model || !name || !name[0]) return IEC_ERR_ARG;
  if (iec_log_find(model, name)) return IEC_OK;
  if (log_name_hits(model, name) > 1) return IEC_ERR_STATE; /* 重名不能再建一份无名日志 */
  return iec_log_ensure_ld(model, NULL, NULL, name);
}

/* 把数据集各成员编成 Journal-Variable 序列：VisibleString 名 + MMS Data。
   ds 数据集；out 堆缓冲，调用方释放；n 长度。没有数据集时 out 为空、n 为 0。 */
static int log_snap_ds(IecDataSet *ds, uint8_t **out, size_t *n) {
  IecBuf b;
  int i;
  if (out) *out = NULL;
  if (n) *n = 0;
  if (!out || !n) return IEC_ERR_ARG;
  if (!ds) return IEC_OK;
  memset(&b, 0, sizeof(b));
  for (i = 0; i < ds->nmem; i++) {
    IecNode *node = ds->mem ? ds->mem[i] : NULL;
    char item[IEC_OBJREF_MAX];
    size_t seq;
    /* Journal-Variable 名写成 8-1 对象引用 domain/LN$FC$… */
    if (!node || iec_ds_mem_mms_ref(ds, i, item, sizeof(item)) != 0) {
      iec_buf_free(&b);
      return IEC_ERR_PARSE;
    }
    seq = iec_buf_open(&b, 0x30);
    iec_buf_vis(&b, IEC_ASN_VISIBLE, item);
    if (iec_encode_data(&b, node, iec_ds_fc_at(ds, i), node->kind == IEC_KIND_STRUCT || !node->fc[0]) != IEC_OK) {
      iec_buf_free(&b);
      return IEC_ERR;
    }
    iec_buf_close(&b, seq);
    if (b.err) {
      iec_buf_free(&b);
      return IEC_ERR;
    }
  }
  *n = b.len;
  *out = b.data;
  b.data = NULL;
  b.len = 0;
  b.cap = 0;
  iec_buf_free(&b);
  return IEC_OK;
}

/* 日志名是否对上这个 Journal。 */
static int log_lcb_hit(const IecLcb *l, const IecLog *log) {
  char pub[IEC_OBJREF_MAX];
  if (!l || !log || !l->log_ref[0] || !log->name) return 0;
  if (log->domain && lcb_journal_ld(l) && lcb_journal_ld(l)->domain &&
      strcmp(lcb_journal_ld(l)->domain, log->domain) != 0)
    return 0;
  if (strcmp(l->log_ref, log->name) == 0) return 1;
  if (strcmp(lcb_log_name(l), log->name) == 0) return 1; /* 写成 domain/日志名也对上 */
  snprintf(pub, sizeof(pub), "%s/%s", log->domain ? log->domain : "", log->name);
  return strcmp(l->log_ref, pub) == 0;
}

/* 第 i 条的 EntryID，序号放在最后 4 字节。 */
static uint32_t log_eid(const IecLog *log, int i) {
  if (!log || i < 0) return 0;
  return log->seq0 + (uint32_t)i;
}

/* 满了丢掉最旧一条，后面的 EntryID 保持不变。 */
static void log_drop_oldest(IecModel *model, IecLog *log) {
  int i;
  uint32_t old;
  uint8_t id[8];
  if (!model || !log || log->n <= 0) return;
  if (log->vars && log->vars[0]) free(log->vars[0]);
  if (log->n > 1) {
    if (log->text) memmove(log->text, log->text + 1, (size_t)(log->n - 1) * sizeof(char *));
    if (log->ms) memmove(log->ms, log->ms + 1, (size_t)(log->n - 1) * sizeof(uint32_t));
    if (log->vars) memmove(log->vars, log->vars + 1, (size_t)(log->n - 1) * sizeof(uint8_t *));
    if (log->vars_n) memmove(log->vars_n, log->vars_n + 1, (size_t)(log->n - 1) * sizeof(size_t));
  }
  if (log->text) log->text[log->n - 1] = NULL;
  if (log->vars) log->vars[log->n - 1] = NULL;
  if (log->vars_n) log->vars_n[log->n - 1] = 0;
  log->n--;
  log->seq0++;
  old = log->n ? log_eid(log, 0) : log->seq0;
  memset(id, 0, sizeof(id));
  id[4] = (uint8_t)(old >> 24);
  id[5] = (uint8_t)(old >> 16);
  id[6] = (uint8_t)(old >> 8);
  id[7] = (uint8_t)old;
  for (i = 0; i < model->nlcb; i++) {
    IecLcb *lb = &model->lcbs[i];
    if (!log_lcb_hit(lb, log)) continue;
    memcpy(lb->old_id, id, 8);
    if (log->n && log->ms) iec_time_from_unix(log->ms[0], 0, 0, lb->old_tm);
  }
}

/* 按 Journal 现存最旧/最新条目刷新 LCB 的 OldEntr / NewEntr。 */
static void lcb_stamp_ids(IecModel *model, IecLcb *l) {
  IecLog *lg;
  uint32_t n;
  const char *dom;
  if (!model || !l) return;
  dom = lcb_journal_ld(l) && lcb_journal_ld(l)->domain ? lcb_journal_ld(l)->domain : NULL;
  lg = log_find_dom(model, dom, lcb_log_name(l));
  if (!lg || lg->n <= 0) return;
  n = log_eid(lg, 0);
  memset(l->old_id, 0, 8);
  l->old_id[4] = (uint8_t)(n >> 24);
  l->old_id[5] = (uint8_t)(n >> 16);
  l->old_id[6] = (uint8_t)(n >> 8);
  l->old_id[7] = (uint8_t)n;
  n = log_eid(lg, lg->n - 1);
  memset(l->new_id, 0, 8);
  l->new_id[4] = (uint8_t)(n >> 24);
  l->new_id[5] = (uint8_t)(n >> 16);
  l->new_id[6] = (uint8_t)(n >> 8);
  l->new_id[7] = (uint8_t)n;
  iec_time_now(l->new_tm);
  if (lg->n == 1) memcpy(l->old_tm, l->new_tm, 8);
  else if (lg->ms) iec_time_from_unix(lg->ms[0], 0, 0, l->old_tm);
  l->nentry++;
}

/* 进程内追加一条日志。vars 可空。
   model 模型句柄；name 名字；text 可见字符串；vars Journal 变量；vn 变量字节数。 */
static int log_write_vars(IecModel *model, const char *domain, const char *name, const char *text, const uint8_t *vars,
                         size_t vn) {
  IecLog *log = NULL;
  char **nt;
  uint8_t **nv;
  size_t *nn;
  uint8_t *copy = NULL;
  if (!model || !name || !text) return IEC_ERR_ARG;
  if (domain && domain[0]) {
    IecLd *ld = (IecLd *)iec_ld_of_domain(model, domain);
    if (!ld) return IEC_ERR_NOT_FOUND;
    {
      int erc = iec_log_ensure_ld(model, ld, NULL, name);
      if (erc != IEC_OK) return erc;
    }
    log = log_find_dom(model, domain, name);
  } else {
    int erc = iec_log_ensure(model, name);
    if (erc != IEC_OK) return erc;
    log = iec_log_find(model, name);
  }
  if (!log) return IEC_ERR_NOMEM;
  if (log->n >= IEC_LOG_ENTRY_MAX) log_drop_oldest(model, log); /* 满了丢掉最旧一条 */
  nt = (char **)realloc(log->text, (size_t)(log->n + 1) * sizeof(char *));
  if (!nt) return IEC_ERR_NOMEM;
  log->text = nt;
  {
    uint32_t *ms = (uint32_t *)realloc(log->ms, (size_t)(log->n + 1) * sizeof(uint32_t));
    if (!ms) return IEC_ERR_NOMEM;
    log->ms = ms;
    {
      uint8_t utc[8];
      iec_time_now(utc);
      log->ms[log->n] = iec_time_to_unix(utc); /* QueryLogByTime 用 Unix 秒，与条目 BinaryTime 转成的秒同一套 */
    }
  }
  nv = (uint8_t **)realloc(log->vars, (size_t)(log->n + 1) * sizeof(uint8_t *));
  if (!nv) return IEC_ERR_NOMEM;
  log->vars = nv;
  nn = (size_t *)realloc(log->vars_n, (size_t)(log->n + 1) * sizeof(size_t));
  if (!nn) return IEC_ERR_NOMEM;
  log->vars_n = nn;
  if (vars && vn) {
    copy = (uint8_t *)malloc(vn);
    if (!copy) return IEC_ERR_NOMEM;
    memcpy(copy, vars, vn);
  }
  log->vars[log->n] = copy;
  log->vars_n[log->n] = copy ? vn : 0;
  log->text[log->n] = iec_arena_str(model, text);
  if (!log->text[log->n]) {
    free(copy);
    log->vars[log->n] = NULL;
    return IEC_ERR_NOMEM;
  }
  log->n++;
  return IEC_OK;
}

/* 进程内追加一条日志。
   model 模型句柄；name 名字；text 可见字符串。 */
int iec_log_write(IecModel *model, const char *name, const char *text) {
  if (!model) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_LOG)) return IEC_ERR_STATE; /* SCL Services 没开日志 */
  if (!text || !text[0] || !iec_vis_charset_ok((const uint8_t *)text, strlen(text)))
    return IEC_ERR_ARG; /* Journal annotation 不能空，且只能 ISO 646 可打印 */
  return log_write_vars(model, NULL, name, text, NULL, 0);
}

/* 取 LCB。空指针或越界返回 NULL。 */
static IecLcb *lcb_mut(IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nlcb) return NULL;
  return &model->lcbs[index];
}

/* 某个日志的条数。
   model 模型句柄；name 名字。 */
int iec_log_count(const IecModel *model, const char *name) {
  const IecLog *log;
  if (!model || !name || svc_off(model, IEC_SVC_LOG)) return 0;
  log = iec_log_find_c(model, name);
  return log ? log->n : 0;
}

/* 装置侧 Journal 状态：条目数。找不到日志返回 IEC_ERR_NOT_FOUND。 */
int iec_log_status(const IecModel *model, const char *name, uint32_t *entries) {
  if (entries) *entries = 0;
  if (!model || !name) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_LOG)) return IEC_ERR_STATE; /* SCL Services 没开日志 */
  {
    const IecLog *log = iec_log_find_c(model, name);
    if (!log) return IEC_ERR_NOT_FOUND;
    if (entries) *entries = (uint32_t)log->n;
    return IEC_OK;
  }
}

/* 日志控制块个数。 */
int iec_lcb_count(const IecModel *model) {
  if (!model || !(model->svc & IEC_SVC_GETDIR)) return 0; /* SCL Services 没开 GetDirectory */
  return model->nlcb;
}

/* 第 index 个 LCB 的 LogRef（SCL logName）。 */
const char *iec_lcb_id(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nlcb) return NULL;
  if (!(model->svc & IEC_SVC_GETCB)) return NULL; /* SCL Services 没开 GetCBValues */
  return model->lcbs[index].log_ref;
}

/* 第 index 个 LCB 写成 LN$LG$name。 */
int iec_lcb_item(const IecModel *model, int index, char *item, size_t cap) {
  const IecLcb *l;
  const char *ln;
  const char *nm;
  int w;
  if (item && cap > 0) item[0] = 0;
  if (!model || !item || cap < 2 || index < 0) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* SCL Services 没开 GetDirectory */
  if (index >= model->nlcb) return IEC_ERR_NOT_FOUND;
  l = &model->lcbs[index];
  ln = l->ln && l->ln->name ? l->ln->name : "";
  nm = l->name ? l->name : "";
  w = snprintf(item, cap, "%s$%s$%s", ln, iec_fc_name(IEC_FC_LG), nm);
  if (w < 0 || (size_t)w >= cap) {
    item[0] = 0;
    return IEC_ERR_ARG;
  }
  return IEC_OK;
}

/* 第 index 个 LCB 的 DatSet（SCL datSet 名）。 */
const char *iec_lcb_datset(const IecModel *model, int index) {
  IecDataSet *ds;
  if (!model || index < 0 || index >= model->nlcb) return NULL;
  if (!(model->svc & IEC_SVC_GETCB)) return NULL; /* SCL Services 没开 GetCBValues */
  ds = model->lcbs[index].ds;
  return ds && ds->name ? ds->name : NULL;
}

/* 第 index 个 LCB 是否记日志。 */
int iec_lcb_enabled(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nlcb) return 0;
  if (!(model->svc & IEC_SVC_GETCB)) return 0; /* SCL Services 没开 GetCBValues */
  return model->lcbs[index].log_ena;
}

/* 装置侧打开或关闭日志记录。 */
int iec_lcb_enable(IecModel *model, int index, int enabled) {
  iec_model_lock(model);

  if (!model || index < 0 || index >= model->nlcb) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_LOG)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开日志 */
  if (model->set_log_seen && model->set_log_ena >= 2) { iec_model_unlock(model); return IEC_ERR_STATE; } /* LogSettings logEna=Fix */
  if (enabled && !model->lcbs[index].ds) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 没有 DatSet 不能 LogEna */
  if (enabled && !model->lcbs[index].log_ref[0]) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 没有 LogRef 不能 LogEna */
  model->lcbs[index].log_ena = enabled ? 1 : 0;
  iec_model_unlock(model); return IEC_OK;
}

/* 内部触发位换成 8-1 TrgOps。bit0 保留。 */
static uint32_t lcb_trg_bits(uint8_t trg) {
  uint32_t b = 0;
  if (trg & IEC_TRG_DCHG) b |= 0x02u;
  if (trg & IEC_TRG_QCHG) b |= 0x04u;
  if (trg & IEC_TRG_DUPD) b |= 0x08u;
  if (trg & IEC_TRG_INTEGRITY) b |= 0x10u;
  if (trg & IEC_TRG_GI) b |= 0x20u;
  return b;
}

/* 8-1 TrgOps 换成内部 IEC_TRG_*。 */
static uint8_t lcb_trg_from_wire(uint32_t bits) {
  uint8_t t = 0;
  if (bits & 0x02u) t |= (uint8_t)IEC_TRG_DCHG;
  if (bits & 0x04u) t |= (uint8_t)IEC_TRG_QCHG;
  if (bits & 0x08u) t |= (uint8_t)IEC_TRG_DUPD;
  if (bits & 0x10u) t |= (uint8_t)IEC_TRG_INTEGRITY;
  if (bits & 0x20u) t |= (uint8_t)IEC_TRG_GI;
  return t;
}

/* 把可见字符串复制进定长缓冲。超长失败，不截断。 */
static int copy_vis(char *dst, size_t cap, const char *src) {
  return iec_copy_str_fit(dst, cap, src);
}

/* 装置侧读 LCB 当前各属性。TrgOps 与 MMS 相同，按 8-1 位串。 */
int iec_lcb_info(const IecModel *model, int index, IecLcbInfo *info) {
  const IecLcb *l;
  if (!model || !info || index < 0 || index >= model->nlcb) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETCB)) return IEC_ERR_STATE; /* SCL Services 没开 GetCBValues */
  memset(info, 0, sizeof(*info));
  l = &model->lcbs[index];
  if (l->ds && l->ds->name) {
    char ref[IEC_OBJREF_MAX];
    if (iec_ds_mms_ref(l->ds, ref, sizeof(ref)) != 0 || copy_vis(info->datset, sizeof(info->datset), ref) != 0)
      return IEC_ERR_ARG; /* DatSet 与 MMS 相同：domain/LN$名 */
  }
  if (l->log_ref[0]) {
    char ref[IEC_OBJREF_MAX];
    if (lcb_mms_logref(l, ref, sizeof(ref)) != 0 || copy_vis(info->log_ref, sizeof(info->log_ref), ref) != 0)
      return IEC_ERR_ARG; /* LogRef 与 MMS 相同：domain/日志名 */
  }
  info->enabled = l->log_ena;
  info->trgops = lcb_trg_bits(l->trg);
  info->intg_pd = l->intg_ms;
  info->buf_tm = l->buf_ms;
  memcpy(info->old_entr, l->old_id, 8);
  memcpy(info->new_entr, l->new_id, 8);
  memcpy(info->old_tm, l->old_tm, 8);
  memcpy(info->new_tm, l->new_tm, 8);
  info->optflds = l->opt;
  return IEC_OK;
}

/* 按文件名查找副本下标。找不到返回 -1。 */
int iec_blob_index(const IecBlob *files, int n, const char *name) {
  int i;
  if (!files || !name) return -1;
  for (i = 0; i < n; i++)
    if (files[i].name && strcmp(files[i].name, name) == 0) return i;
  return -1;
}

/* 保存一份命名副本。同名则覆盖（ObtainFile/SetFile 不会无限涨）。
   files/n 数组；name 文件名；data/len 内容。 */
int iec_blob_add(IecBlob **files, int *n, char *name, const void *data, size_t len) {
  IecBlob *p;
  uint8_t *copy;
  int idx;
  uint8_t utc[8];
  uint32_t sec = 0;
  int k;
  if (!files || !n || !name || (!data && len)) return IEC_ERR_ARG;
  if (len > IEC_FILE_BYTES_MAX) return IEC_ERR_NOMEM; /* 单份文件不能超过上限 */
  copy = (uint8_t *)malloc(len ? len : 1);
  if (!copy) return IEC_ERR_NOMEM;
  if (len) memcpy(copy, data, len);
  iec_time_now(utc);
  for (k = 0; k < 4; k++) sec = (sec << 8) | utc[k];
  if (!sec) sec = 1;
  idx = iec_blob_index(*files, *n, name);
  if (idx < 0 && *n >= IEC_FILE_MAX) {
    free(copy);
    return IEC_ERR_NOMEM; /* 文件份数满了 */
  }
  if (idx >= 0) {
    free((*files)[idx].data);
    (*files)[idx].data = copy;
    (*files)[idx].len = len;
    (*files)[idx].mtime = sec;
    return IEC_OK;
  }
  p = (IecBlob *)realloc(*files, (size_t)(*n + 1) * sizeof(IecBlob));
  if (!p) {
    free(copy);
    return IEC_ERR_NOMEM;
  }
  *files = p;
  p[*n].name = name;
  p[*n].data = copy;
  p[*n].len = len;
  p[*n].mtime = sec;
  (*n)++;
  return IEC_OK;
}

/* 进程内保存一份文件副本。
   model 模型句柄；name 名字；data 字节内容；len 字节长度。 */
int iec_file_add(IecModel *model, const char *name, const void *data, size_t len) {
  char *nm;
  if (!model || !name) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_FILE)) return IEC_ERR_STATE; /* SCL Services 没开文件 */
  if (!name[0] || !iec_vis_charset_ok((const uint8_t *)name, strlen(name)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  nm = iec_arena_str(model, name);
  if (!nm) return IEC_ERR_NOMEM;
  return iec_blob_add(&model->files, &model->nfile, nm, data, len);
}

/* 按名字取回文件副本。
   model 模型句柄；name 名字；data 字节内容；len 字节长度。 */
int iec_file_get(const IecModel *model, const char *name, const uint8_t **data, size_t *len) {
  int i;
  if (!model || !name) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_FILE)) return IEC_ERR_STATE; /* SCL Services 没开文件 */
  if (!name[0] || !iec_vis_charset_ok((const uint8_t *)name, strlen(name)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  i = iec_blob_index(model->files, model->nfile, name);
  if (i < 0) return IEC_ERR_NOT_FOUND;
  if (data) *data = model->files[i].data;
  if (len) *len = model->files[i].len;
  return IEC_OK;
}

/* 按文件名找下标。找不到返回 -1。
   model 模型句柄；name 名字。 */
int iec_file_index(const IecModel *model, const char *name) {
  return model ? iec_blob_index(model->files, model->nfile, name) : -1;
}

/* 进程内改文件名。from 本段起始成员，to 新名。
   model 模型句柄；from 本段起始成员；to 新名。 */
int iec_file_rename(IecModel *model, const char *from, const char *to) {
  int i, j;
  if (!model || !from || !to || !to[0]) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_FILE)) return IEC_ERR_STATE; /* SCL Services 没开文件 */
  if (!from[0] || !to[0] || !iec_vis_charset_ok((const uint8_t *)from, strlen(from)) ||
      !iec_vis_charset_ok((const uint8_t *)to, strlen(to)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  i = iec_file_index(model, from);
  if (i < 0) return IEC_ERR_NOT_FOUND;
  j = iec_file_index(model, to);
  if (j >= 0 && j != i) return IEC_ERR_STATE;
  model->files[i].name = iec_arena_str(model, to);
  return IEC_OK;
}

/* 删进程内文件副本。name 是文件名。
   model 模型句柄；name 名字。 */
int iec_file_delete(IecModel *model, const char *name) {
  int i;
  if (!model || !name) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_FILE)) return IEC_ERR_STATE; /* SCL Services 没开文件 */
  if (!name[0] || !iec_vis_charset_ok((const uint8_t *)name, strlen(name)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  i = iec_file_index(model, name);
  if (i < 0) return IEC_ERR_NOT_FOUND;
  {
    int s;
    for (s = 0; s < model->nfrsm; s++) {
      if (model->frsm[s].id && model->frsm[s].idx == i) {
        model->frsm[s].id = 0;
        model->frsm[s].owner = 0;
      }
      else if (model->frsm[s].idx > i) model->frsm[s].idx--;
    }
  }
  free(model->files[i].data);
  if (i + 1 < model->nfile)
    memmove(&model->files[i], &model->files[i + 1], (size_t)(model->nfile - i - 1) * sizeof(IecBlob));
  model->nfile--;
  return IEC_OK;
}

/* 进程内文件个数。 */
int iec_file_count(const IecModel *model) {
  if (!model || svc_off(model, IEC_SVC_FILE)) return 0;
  return model->nfile;
}

/* 第 index 个进程内文件名。 */
int iec_file_name(const IecModel *model, int index, char *name, size_t cap) {
  const char *nm;
  size_t n;
  if (name && cap) name[0] = 0;
  if (!model || !name || cap < 2 || index < 0) return IEC_ERR_ARG;
  if (svc_off(model, IEC_SVC_FILE)) return IEC_ERR_STATE; /* SCL Services 没开文件 */
  if (index >= model->nfile || !model->files) return IEC_ERR_NOT_FOUND;
  nm = model->files[index].name ? model->files[index].name : "";
  n = strlen(nm);
  if (n + 1 > cap) return IEC_ERR_ARG;
  memcpy(name, nm, n + 1);
  return IEC_OK;
}

/* 设置 FileRead 块长。n 为 0 恢复 4096。
   model 模型句柄；n 字节数。 */
int iec_model_set_file_chunk(IecModel *model, size_t n) {
  int rc;
  if (!model) return IEC_ERR_ARG;
  iec_model_lock(model);
  rc = iec_file_chunk_set(model, n);
  iec_model_unlock(model);
  return rc;
}

/* 当前 FileRead 块长。
   model 模型句柄。 */
size_t iec_model_file_chunk(const IecModel *model) {
  return iec_file_chunk_of(model);
}

