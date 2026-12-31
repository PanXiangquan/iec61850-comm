/* report.c：报告缓冲、使能与 tick。 */
/* 报告缓冲。URCB 未使能不记录，BRCB 未使能也保留。
   多个实例的 RptID 必须不同。总召唤把数据集合成一条。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 预留到期后放开 BRCB。now 是单调毫秒。
   r；now。 */
static void resv_refresh(IecRcb *r, uint32_t now);
/* 别的报告实例是否已经用了这个 RptID。 */
static int rptid_taken(const IecModel *model, const IecRcb *self, const char *id);
/* 清预留所有者编号和地址。
   r。 */
static void rcb_owner_clear(IecRcb *r);
/* 读报告控制块属性要 GetCBValues。没写 Services 时开放。 */
static int rpt_cb_off(const IecModel *model) {
  return !model || !(model->svc & IEC_SVC_GETCB);
}

/* 别的报告实例是否已经用了这个 RptID。self 是正在改的实例，可空。
   model 模型；self 当前实例；id 要写入的标识。 */

static int rptid_taken(const IecModel *model, const IecRcb *self, const char *id) {
  int i;
  if (!model || !id) return 0;
  for (i = 0; i < model->nrcb; i++) {
    if (&model->rcbs[i] == self) continue;
    if (strcmp(model->rcbs[i].rpt_id, id) == 0) return 1;
  }
  return 0;
}

/* 清预留所有者编号和地址。 */
static void rcb_owner_clear(IecRcb *r) {
  if (!r) return;
  r->owner = 0;
  r->owner_n = 0;
  memset(r->owner_oct, 0, sizeof(r->owner_oct));
}

/* 把一条报告写入缓冲槽。 */
static void put_entry(uint8_t id[8], uint32_t n) {
  memset(id, 0, 8);
  id[4] = (uint8_t)(n >> 24);
  id[5] = (uint8_t)(n >> 16);
  id[6] = (uint8_t)(n >> 8);
  id[7] = (uint8_t)n;
}

/* 按数据集成员数准备快照数组。已有容量够用则只清零。 */
static int slot_ensure(IecRptSlot *s, int nmem) {
  int cap, old;
  uint8_t *reason, *has_bool, *bval, *has_float, *incl;
  float *fval;
  uint8_t **data;
  size_t *data_len;
  if (!s) return -1;
  if (nmem < 1) nmem = 1;
  if (s->ncap >= nmem && s->reason && s->incl && s->data) {
    s->nmem = nmem;
    return 0;
  }
  cap = nmem;
  old = s->ncap;
  reason = (uint8_t *)calloc((size_t)cap, 1);
  has_bool = (uint8_t *)calloc((size_t)cap, 1);
  bval = (uint8_t *)calloc((size_t)cap, 1);
  has_float = (uint8_t *)calloc((size_t)cap, 1);
  fval = (float *)calloc((size_t)cap, sizeof(float));
  incl = (uint8_t *)calloc((size_t)((cap + 7) / 8), 1);
  data = (uint8_t **)calloc((size_t)cap, sizeof(uint8_t *));
  data_len = (size_t *)calloc((size_t)cap, sizeof(size_t));
  if (!reason || !has_bool || !bval || !has_float || !fval || !incl || !data || !data_len) {
    free(reason);
    free(has_bool);
    free(bval);
    free(has_float);
    free(fval);
    free(incl);
    free(data);
    free(data_len);
    return -1;
  }
  if (old > 0) {
    if (s->reason) memcpy(reason, s->reason, (size_t)old);
    if (s->has_bool) memcpy(has_bool, s->has_bool, (size_t)old);
    if (s->bval) memcpy(bval, s->bval, (size_t)old);
    if (s->has_float) memcpy(has_float, s->has_float, (size_t)old);
    if (s->fval) memcpy(fval, s->fval, (size_t)old * sizeof(float));
    if (s->incl) memcpy(incl, s->incl, (size_t)((old + 7) / 8));
    if (s->data) memcpy(data, s->data, (size_t)old * sizeof(uint8_t *));
    if (s->data_len) memcpy(data_len, s->data_len, (size_t)old * sizeof(size_t));
  }
  free(s->reason);
  free(s->has_bool);
  free(s->bval);
  free(s->has_float);
  free(s->fval);
  free(s->incl);
  free(s->data);
  free(s->data_len);
  s->reason = reason;
  s->has_bool = has_bool;
  s->bval = bval;
  s->has_float = has_float;
  s->fval = fval;
  s->incl = incl;
  s->data = data;
  s->data_len = data_len;
  s->ncap = cap;
  s->nmem = nmem;
  return 0;
}

/* 清空报告槽里的成员快照。 */
static void slot_clear_payload(IecRptSlot *s) {
  int i;
  if (!s) return;
  if (s->data) {
    for (i = 0; i < s->ncap; i++) {
      free(s->data[i]);
      s->data[i] = NULL;
      if (s->data_len) s->data_len[i] = 0;
    }
  }
  if (s->reason && s->ncap) memset(s->reason, 0, (size_t)s->ncap);
  if (s->has_bool && s->ncap) memset(s->has_bool, 0, (size_t)s->ncap);
  if (s->bval && s->ncap) memset(s->bval, 0, (size_t)s->ncap);
  if (s->has_float && s->ncap) memset(s->has_float, 0, (size_t)s->ncap);
  if (s->fval && s->ncap) memset(s->fval, 0, (size_t)s->ncap * sizeof(float));
  if (s->incl && s->ncap) memset(s->incl, 0, (size_t)((s->ncap + 7) / 8));
}

/* 占一条新报告。环满了丢掉最旧的，并在新条上记下溢出。
   r。 */
static IecRptSlot *claim_slot(IecRcb *r) {
  IecRptSlot *s;
  int pos;
  int dropped = 0;
  int nmem;
  if (!r->slot || r->buf_cap <= 0) return NULL;
  if (r->buf_len < r->buf_cap) {
    pos = (r->buf_head + r->buf_len) % r->buf_cap; /* 环形缓冲：尾部下标 */
    r->buf_len++;
  } else {
    pos = r->buf_head; /* 满了覆盖最旧一条，并记溢出 */
    r->buf_head = (r->buf_head + 1) % r->buf_cap;
    dropped = 1;
  }
  s = &r->slot[pos];
  nmem = r->ds ? r->ds->nmem : 0;
  if (slot_ensure(s, nmem) != 0) return NULL;
  slot_clear_payload(s);
  s->nmem = nmem > 0 ? nmem : 0;
  s->ovfl = (uint8_t)dropped;
  s->seg_at = 0;
  s->sub_sq = 0;
  s->hold = 0;
  s->open_ms = 0;
  iec_time_now(s->utc);
  r->entry_n++;
  if (!r->entry_n) r->entry_n = 1; /* EntryID 序号绕回时跳过 0 */
  put_entry(s->entry_id, r->entry_n);
  r->pending = 1;
  return s;
}

/* 把一个成员的当前值记进这条报告。同一成员再次变化时原因按位或，值用最新的。
   s 可见字符串；node 数据节点；index 下标，从 0 起；reason 触发原因。 */
static void fill_member(IecRptSlot *s, IecNode *node, int index, int reason, const char *fc) {
  static _Thread_local IecBuf enc; /* 本线程复用成员编码缓冲 */
  if (!s || !node || index < 0 || index >= s->nmem || !s->incl) return;
  /* 包含位按字节排：成员 i 在 incl[i/8] 的 bit i%8。同一成员再变，原因按位或。 */
  if (s->incl[index / 8] & (uint8_t)(1u << (index % 8))) s->reason[index] |= (uint8_t)reason;
  else s->reason[index] = (uint8_t)reason;
  s->incl[index / 8] |= (uint8_t)(1u << (index % 8));
  if (node->kind == IEC_KIND_BOOL) {
    int v = 0;
    iec_node_get_bool(node, &v);
    s->has_bool[index] = 1;
    s->bval[index] = (uint8_t)v;
  } else if (node->kind == IEC_KIND_FLOAT) {
    s->has_float[index] = 1;
    s->fval[index] = node->f;
  }
  enc.len = 0;
  enc.err = 0;
  if (iec_encode_data(&enc, node, fc && fc[0] ? fc : (node->fc[0] ? node->fc : "ST"),
                      node->kind == IEC_KIND_STRUCT || !node->fc[0]) != IEC_OK ||
      !enc.data || !enc.len) {
    enc.len = 0;
    enc.err = 0;
    s->incl[index / 8] &= (uint8_t)~(1u << (index % 8));
    return;
  }
  {
    uint8_t *copy = (uint8_t *)realloc(s->data[index], enc.len);
    if (!copy) {
      enc.len = 0;
      enc.err = 0;
      s->incl[index / 8] &= (uint8_t)~(1u << (index % 8));
      return;
    }
    memcpy(copy, enc.data, enc.len);
    s->data[index] = copy;
    s->data_len[index] = enc.len;
  }
  enc.len = 0;
  enc.err = 0;
}

/* 缓冲里最新的一条。没有则返回 NULL。
   r。 */
static IecRptSlot *tail_slot(IecRcb *r) {
  if (!r->slot || r->buf_len <= 0 || r->buf_cap <= 0) return NULL;
  return &r->slot[(r->buf_head + r->buf_len - 1) % r->buf_cap];
}

/* BufTm 为 0 时一次变化一条。窗口内的变化并进最新一条，避免环回后带上已发出的旧值。
   r；node 数据节点；index 下标，从 0 起；reason 触发原因。 */
static void push_slot(IecRcb *r, IecNode *node, int index, int reason) {
  IecRptSlot *s = NULL;
  uint32_t now = iec_mono_ms();
  if (!node) return;
  if (r->buf_ms > 0) {
    s = tail_slot(r);
    /* BufTm 窗口还开着：变化并进最新一条，不新开报告。 */
    if (s && s->hold && (uint32_t)(now - s->open_ms) < r->buf_ms) {
      fill_member(s, node, index, reason, r->ds ? iec_ds_fc_at(r->ds, index) : node->fc);
      return;
    }
    if (s) s->hold = 0;
  }
  s = claim_slot(r);
  if (!s) return;
  s->open_ms = now;
  s->hold = r->buf_ms > 0 ? 1 : 0;
  fill_member(s, node, index, reason, r->ds ? iec_ds_fc_at(r->ds, index) : node->fc);
}

/* 按触发选项把变化送进报告。URCB 未使能则忽略。
   model 模型句柄；node 数据节点；reason 触发原因。 */
void iec_report_on_change(IecModel *model, IecNode *node, int reason) {
  int i;
  if (!model) return;
  for (i = 0; i < model->nrcb; i++) {
    IecRcb *r = &model->rcbs[i];
    int idx;
    if ((r->trg & (uint8_t)reason) == 0) continue;
    idx = iec_ds_index(r->ds, node);
    if (idx < 0) continue;
    if (!r->buffered && !r->enabled) continue;
    push_slot(r, node, idx, reason);
  }
}

/* 报告实例个数，含 RptEnabled 展开后的多个实例。 */
int iec_report_count(const IecModel *model) {
  if (!model || !(model->svc & IEC_SVC_GETDIR)) return 0; /* SCL Services 没开 GetDirectory */
  return model->nrcb;
}
/* 报告标识。多个实例的标识不同。
   model 模型句柄；index 下标，从 0 起。 */
const char *iec_report_id(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nrcb) return NULL;
  if (rpt_cb_off(model)) return NULL; /* SCL Services 没开 GetCBValues */
  return model->rcbs[index].rpt_id;
}

/* 第 index 个报告实例写成 LN$BR$name 或 LN$RP$name。 */
int iec_report_item(const IecModel *model, int index, char *item, size_t cap) {
  const IecRcb *r;
  const char *ln;
  const char *nm;
  int w;
  if (item && cap > 0) item[0] = 0;
  if (!model || !item || cap < 2 || index < 0) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* SCL Services 没开 GetDirectory */
  if (index >= model->nrcb) return IEC_ERR_NOT_FOUND;
  r = &model->rcbs[index];
  ln = r->ln && r->ln->name ? r->ln->name : "";
  nm = r->name ? r->name : "";
  w = snprintf(item, cap, "%s$%s$%s", ln, iec_fc_name(r->buffered ? IEC_FC_BR : IEC_FC_RP), nm);
  if (w < 0 || (size_t)w >= cap) {
    item[0] = 0;
    return IEC_ERR_ARG;
  }
  return IEC_OK;
}

/* 第 index 个报告实例的 DatSet（SCL datSet 名）。 */
const char *iec_report_datset(const IecModel *model, int index) {
  IecDataSet *ds;
  if (!model || index < 0 || index >= model->nrcb) return NULL;
  if (rpt_cb_off(model)) return NULL; /* SCL Services 没开 GetCBValues */
  ds = model->rcbs[index].ds;
  return ds && ds->name ? ds->name : NULL;
}

/* 第 index 个报告实例的 ConfRev。 */
uint32_t iec_report_conf_rev(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nrcb) return 0;
  if (rpt_cb_off(model)) return 0; /* SCL Services 没开 GetCBValues */
  return model->rcbs[index].conf_rev;
}

/* 非 0 表示 BRCB。
   model 模型句柄；index 下标，从 0 起。 */
int iec_report_buffered(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nrcb) return 0;
  if (rpt_cb_off(model)) return 0; /* SCL Services 没开 GetCBValues */
  return model->rcbs[index].buffered;
}

/* 把关联对端地址写成 ConnectedAP 里那种文本。 */
static int peer_ip_text(const IecModel *model, char *dst, size_t cap) {
  const uint8_t *p;
  int n, w;
  if (!model || !dst || cap < 8) return -1;
  dst[0] = 0;
  p = model->peer_oct;
  n = model->peer_n;
  if (n == 4) {
    w = snprintf(dst, cap, "%u.%u.%u.%u", p[0], p[1], p[2], p[3]);
    return (w > 0 && (size_t)w < cap) ? 0 : -1;
  }
  if (n == 16) {
    int i;
    /* IPv4 映射地址 ::ffff:a.b.c.d 按 IPv4 比。 */
    if (p[0] == 0 && p[1] == 0 && p[2] == 0 && p[3] == 0 && p[4] == 0 && p[5] == 0 && p[6] == 0 && p[7] == 0 &&
        p[8] == 0 && p[9] == 0 && p[10] == 0xff && p[11] == 0xff) {
      w = snprintf(dst, cap, "%u.%u.%u.%u", p[12], p[13], p[14], p[15]);
      return (w > 0 && (size_t)w < cap) ? 0 : -1;
    }
    w = 0;
    for (i = 0; i < 8; i++) {
      int k = snprintf(dst + w, cap - (size_t)w, "%s%04x", i ? ":" : "", (unsigned)((p[i * 2] << 8) | p[i * 2 + 1]));
      if (k < 0 || (size_t)(w + k) >= cap) return -1;
      w += k;
    }
    return 0;
  }
  return -1;
}

/* ClientLN 非空时，MMS 使能必须对上 Communication 里该客户端 IED 的 IP。装置侧 client_id 0 不拦。 */
static int clientln_ok(const IecModel *model, const IecRcb *r, uint32_t client_id) {
  char ip[48], line[IEC_OBJREF_MAX];
  int i, n;
  const char *ied = NULL;
  if (!r || !r->clients || !r->clients[0] || !client_id) return 1;
  if (peer_ip_text(model, ip, sizeof(ip)) != 0) return 0;
  for (i = 0; i < model->nap; i++) {
    const char *a = model->aps[i].ip;
    size_t k = 0;
    if (!a[0]) continue;
    while (a[k] && ip[k]) {
      char ca = a[k], cb = ip[k];
      if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
      if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
      if (ca != cb) break;
      k++;
    }
    if (!a[k] && !ip[k]) ied = model->aps[i].ied;
  }
  if (!ied) return 0;
  n = iec_lines_count(r->clients);
  for (i = 0; i < n; i++) {
    size_t ln;
    if (iec_lines_at(r->clients, i, line, sizeof(line)) != IEC_OK) continue;
    ln = strlen(ied);
    if (strncmp(line, ied, ln) == 0 && line[ln] == '/') return 1;
  }
  return 0;
}

/* 使能或停用报告实例。
   model 模型句柄；index 下标，从 0 起；enabled 非 0 使能；client_id 客户端编号。 */
int iec_report_enable(IecModel *model, int index, int enabled, uint32_t client_id) {
  iec_model_lock(model);

  IecRcb *r;
  if (!model || index < 0 || index >= model->nrcb) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_REPORT)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开报告 */
  r = &model->rcbs[index];
  if (enabled && !r->ds) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 没有 DatSet 不能 RptEna */
  r->enabled = enabled ? 1 : 0;
  if (enabled) {
    r->owner = client_id;
    if (model->peer_n) {
      r->owner_n = model->peer_n > (uint8_t)sizeof(r->owner_oct) ? (uint8_t)sizeof(r->owner_oct) : model->peer_n;
      memcpy(r->owner_oct, model->peer_oct, r->owner_n);
    } else {
      r->owner_n = 0;
      memset(r->owner_oct, 0, sizeof(r->owner_oct));
    }
    if (!r->buffered) r->reserved = 1; /* URCB 使能即预留 */
    r->pending = r->buf_len > 0;
    r->intg_started = 0;
  } else if (!r->buffered) {
    r->reserved = 0;
    rcb_owner_clear(r); /* URCB 停用后放开预留 */
  } else {
    uint32_t now = model->now_ms ? model->now_ms : iec_mono_ms();
    resv_refresh(r, now);
    if (!r->resv_excl && (!r->resv_until || now >= r->resv_until)) {
      r->reserved = 0;
      rcb_owner_clear(r); /* BRCB 没有 ResvTms 时停用后清所有者 */
    }
  }
  iec_trk_ln(model, r->ln, iec_fc_name(r->buffered ? IEC_FC_BR : IEC_FC_RP), r->name, IEC_TRK_RPT);
  iec_model_unlock(model); return IEC_OK;
}

/* 第 index 个报告实例是否已使能。 */
int iec_report_enabled(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nrcb) return 0;
  if (rpt_cb_off(model)) return 0; /* SCL Services 没开 GetCBValues */
  return model->rcbs[index].enabled;
}

/* 读该报告实例的 ClientLN 列表。 */
int iec_report_clients(const IecModel *model, int index, char *buf, size_t cap) {
  if (!model || !buf || cap < 1 || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  if (iec_copy_str_fit(buf, cap, model->rcbs[index].clients ? model->rcbs[index].clients : "") != 0)
    return IEC_ERR_ARG;
  return IEC_OK;
}

/* 该报告实例预配置的 ClientLN 个数。 */
int iec_report_client_count(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nrcb) return 0;
  return iec_lines_count(model->rcbs[index].clients);
}

/* 第 i 个 ClientLN。 */
int iec_report_client_at(const IecModel *model, int index, int i, char *buf, size_t cap) {
  if (!model || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  return iec_lines_at(model->rcbs[index].clients, i, buf, cap);
}

/* 内部触发位换成 8-1 ReasonCode。bit0 保留，数据变化从 bit1 开始。
   trg。 */
static uint32_t reason_bits(uint8_t trg) {
  uint32_t b = 0;
  if (trg & IEC_TRG_DCHG) b |= 0x02u;
  if (trg & IEC_TRG_QCHG) b |= 0x04u;
  if (trg & IEC_TRG_DUPD) b |= 0x08u;
  if (trg & IEC_TRG_INTEGRITY) b |= 0x10u;
  if (trg & IEC_TRG_GI) b |= 0x20u;
  return b;
}

/* 把可见字符串复制进定长缓冲。超长失败，不截断。 */
static int copy_vis(char *dst, size_t cap, const char *src) {
  return iec_copy_str_fit(dst, cap, src);
}

/* 装置侧读报告实例当前各属性。DatSet 与 MMS 相同：domain/LN$数据集名。 */
int iec_report_info(const IecModel *model, int index, IecRcbInfo *info) {
  const IecRcb *r;
  int ed;
  uint32_t now;
  int expired;
  uint16_t opt;
  if (!model || !info || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETCB)) return IEC_ERR_STATE; /* SCL Services 没开 GetCBValues */
  memset(info, 0, sizeof(*info));
  r = &model->rcbs[index];
  ed = iec_model_edition(model);
  if (copy_vis(info->rpt_id, sizeof(info->rpt_id), r->rpt_id) != 0) return IEC_ERR_ARG;
  if (r->ds && r->ds->name) {
    char ref[IEC_OBJREF_MAX];
    if (iec_ds_mms_ref(r->ds, ref, sizeof(ref)) != 0 || copy_vis(info->datset, sizeof(info->datset), ref) != 0)
      return IEC_ERR_ARG;
  }
  info->enabled = r->enabled;
  info->buffered = r->buffered;
  info->conf_rev = r->conf_rev;
  info->buf_tm = r->buf_ms;
  info->intg_pd = r->intg_ms;
  opt = r->opt;
  /* Ed1 OptFlds 9 位，没有 confRev 和分段。 */
  if (!iec_edition_has(ed, IEC_FEAT_RPT_CONFREV))
    opt = (uint16_t)(opt & (uint16_t)~(IEC_RPT_CONFREV | IEC_RPT_SEGMENT));
  else if (!iec_edition_has(ed, IEC_FEAT_RPT_SEGMENT))
    opt = (uint16_t)(opt & (uint16_t)~IEC_RPT_SEGMENT);
  info->optflds = opt;
  info->trgops = reason_bits(r->trg);
  info->sq_num = r->sq;
  now = model->now_ms ? model->now_ms : iec_mono_ms();
  expired = r->buffered && !r->resv_excl && r->resv_until && now >= r->resv_until && !r->enabled;
  if (r->buffered && iec_edition_has(ed, IEC_FEAT_RCB_RESVTMS)) {
    if (r->resv_excl)
      info->resv_tms = -1;
    else if (!expired && r->resv_until && now < r->resv_until) {
      int left = (int)((r->resv_until - now + 999u) / 1000u);
      info->resv_tms = left < 1 ? 1 : left;
    }
  }
  if (r->buffered && r->buf_len > 0 && r->slot) {
    memcpy(info->entry_id, r->slot[r->buf_head].entry_id, 8);
    memcpy(info->entry_time, r->slot[r->buf_head].utc, 8);
  }
  if (!r->buffered) info->resv = expired ? 0 : r->reserved;
  if (iec_edition_has(ed, IEC_FEAT_RCB_OWNER) && !expired) {
    if (r->owner_n) {
      uint8_t n = r->owner_n > (uint8_t)sizeof(info->owner) ? (uint8_t)sizeof(info->owner) : r->owner_n;
      memcpy(info->owner, r->owner_oct, n);
      info->owner_n = n;
    } else if (r->owner) {
      info->owner[0] = (uint8_t)(r->owner >> 24);
      info->owner[1] = (uint8_t)(r->owner >> 16);
      info->owner[2] = (uint8_t)(r->owner >> 8);
      info->owner[3] = (uint8_t)r->owner;
      info->owner_n = 4;
    }
  }
  return IEC_OK;
}

/* Ed2 组态独占：ResvTms 读 -1。exclusive 非 0 打开。报告使能中不能改。
   关掉独占时清预留和所有者。 */
int iec_report_set_resv_excl(IecModel *model, int index, int exclusive) {
  iec_model_lock(model);

  IecRcb *r;
  int next;
  if (!model || index < 0 || index >= model->nrcb) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_REPORT)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开报告 */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_RCB_RESVTMS_EXCL)) { iec_model_unlock(model); return IEC_ERR_STATE; }
  r = &model->rcbs[index];
  if (!r->buffered) { iec_model_unlock(model); return IEC_ERR_STATE; }
  if (r->enabled) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 正在报告时不能改组态独占 */
  next = exclusive ? 1 : 0;
  if (r->resv_excl != next) {
    r->resv_excl = next;
    r->conf_rev++;
    if (next) {
      r->reserved = 1;
      r->resv_until = 0;
    } else {
      r->reserved = 0;
      r->owner = 0;
      r->resv_until = 0;
      r->owner_n = 0;
      memset(r->owner_oct, 0, sizeof(r->owner_oct));
    }
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 数据集各成员合成一条。总召唤和完整性周期都走这里，原因由调用方传入。
   model 模型句柄；index 下标，从 0 起；reason 触发原因。 */
static int queue_members(IecModel *model, int index, int reason) {
  IecRcb *r;
  IecRptSlot *s;
  int i;
  if (!model || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  r = &model->rcbs[index];
  if (!r->ds || !r->slot || r->buf_cap <= 0) return IEC_ERR_STATE;
  s = claim_slot(r);
  if (!s) return IEC_ERR_STATE;
  for (i = 0; i < r->ds->nmem; i++) {
    IecNode *node = r->ds->mem[i];
    const char *fc = iec_ds_fc_at(r->ds, i);
    if (!node) return IEC_ERR_NOT_FOUND; /* 成员空则整份报告不入队，不能悄悄丢掉 */
    fill_member(s, node, i, reason, fc);
    if (!s->data[i] || !s->data_len[i]) return IEC_ERR; /* 编不出快照则整条不入队 */
  }
  return IEC_OK;
}

/* 总召唤。数据集各成员合成一条报告。
   model 模型句柄；index 下标，从 0 起。 */
int iec_report_gi(IecModel *model, int index) {
  iec_model_lock(model);

  int rc;
  if (!model || index < 0 || index >= model->nrcb) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_REPORT)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开报告 */
  if (!model->rcbs[index].enabled) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 没使能不能总召唤 */
  if ((model->rcbs[index].trg & IEC_TRG_GI) == 0) { iec_model_unlock(model); return IEC_ERR_STATE; } /* TrgOps 没开总召唤 */
  rc = queue_members(model, index, IEC_TRG_GI);
  if (rc == IEC_OK) model->rcbs[index].gi_pending = 1;
  iec_model_unlock(model); return rc;
}

/* 报告实例缓冲槽数。BRCB 为 1024，URCB 为 1。越界返回 0。
   model 模型句柄；index 下标，从 0 起。 */
int iec_report_buf_cap(const IecModel *model, int index) {
  const IecRcb *r;
  if (!model || index < 0 || index >= model->nrcb) return 0;
  if (rpt_cb_off(model)) return 0; /* SCL Services 没开 GetCBValues */
  r = &model->rcbs[index];
  return r->buf_cap;
}

/* 缓冲里还没取走的条数。
   model 模型句柄；index 下标，从 0 起。 */
int iec_report_buffered_count(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nrcb) return 0;
  if (rpt_cb_off(model)) return 0; /* SCL Services 没开 GetCBValues */
  return model->rcbs[index].buf_len;
}

/* 完整性周期到了就生成一条，原因是完整性，不是总召唤。TrgOps 没开周期则跳过。
   model 模型句柄；now_ms 单调毫秒。 */
void iec_report_tick(IecModel *model, uint32_t now_ms) {
  iec_model_lock(model);

  int i;
  if (!model) {
    iec_model_unlock(model);
    return;
  }

  for (i = 0; i < model->nrcb; i++) {
    IecRcb *r = &model->rcbs[i];
    resv_refresh(r, now_ms);
    if (!r->enabled || r->intg_ms == 0 || !r->ds) continue;
    if ((r->trg & IEC_TRG_INTEGRITY) == 0) continue;
    if (!r->intg_started) {
      r->intg_started = 1;
      r->last_intg = now_ms;
      continue;
    }
    if (now_ms - r->last_intg >= r->intg_ms) {
      queue_members(model, i, IEC_TRG_INTEGRITY);
      r->last_intg = now_ms;
    }
  }
  iec_model_unlock(model);
}

