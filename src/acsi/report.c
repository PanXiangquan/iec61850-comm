/* 报告缓冲。URCB 未使能不记录，BRCB 未使能也保留。
   多个实例的 RptID 必须不同。总召唤把数据集合成一条。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 预留到期后放开 BRCB。now 是单调毫秒。
   r；now。 */
static void resv_refresh(IecRcb *r, uint32_t now);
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

static void rcb_owner_clear(IecRcb *r) {
  if (!r) return;
  r->owner = 0;
  r->owner_n = 0;
  memset(r->owner_oct, 0, sizeof(r->owner_oct));
}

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
  IecBuf enc;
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
  memset(&enc, 0, sizeof(enc));
  if (iec_encode_data(&enc, node, fc && fc[0] ? fc : (node->fc[0] ? node->fc : "ST"),
                      node->kind == IEC_KIND_STRUCT || !node->fc[0]) != IEC_OK ||
      !enc.data || !enc.len) {
    iec_buf_free(&enc);
    s->incl[index / 8] &= (uint8_t)~(1u << (index % 8));
    return;
  }
  {
    uint8_t *copy = (uint8_t *)malloc(enc.len);
    if (!copy) {
      iec_buf_free(&enc);
      s->incl[index / 8] &= (uint8_t)~(1u << (index % 8));
      return;
    }
    memcpy(copy, enc.data, enc.len);
    free(s->data[index]);
    s->data[index] = copy;
    s->data_len[index] = enc.len;
  }
  iec_buf_free(&enc);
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
  IecRcb *r;
  if (!model || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_REPORT)) return IEC_ERR_STATE; /* SCL Services 没开报告 */
  r = &model->rcbs[index];
  if (enabled && !r->ds) return IEC_ERR_STATE; /* 没有 DatSet 不能 RptEna */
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
  return IEC_OK;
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
  IecRcb *r;
  int next;
  if (!model || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_REPORT)) return IEC_ERR_STATE; /* SCL Services 没开报告 */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_RCB_RESVTMS_EXCL)) return IEC_ERR_STATE;
  r = &model->rcbs[index];
  if (!r->buffered) return IEC_ERR_STATE;
  if (r->enabled) return IEC_ERR_STATE; /* 正在报告时不能改组态独占 */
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
  return IEC_OK;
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
  int rc;
  if (!model || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_REPORT)) return IEC_ERR_STATE; /* SCL Services 没开报告 */
  if (!model->rcbs[index].enabled) return IEC_ERR_STATE; /* 没使能不能总召唤 */
  if ((model->rcbs[index].trg & IEC_TRG_GI) == 0) return IEC_ERR_STATE; /* TrgOps 没开总召唤 */
  rc = queue_members(model, index, IEC_TRG_GI);
  if (rc == IEC_OK) model->rcbs[index].gi_pending = 1;
  return rc;
}

/* 报告实例缓冲槽数。BRCB 为 256，URCB 为 1。越界返回 0。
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
  int i;
  if (!model) return;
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
}

/* 包含位第 i 个成员是否置位。
   s 可见字符串；i。 */
static int slot_has(const IecRptSlot *s, int i) {
  if (!s || !s->incl || i < 0 || i >= s->nmem) return 0;
  return (s->incl[i / 8] & (uint8_t)(1u << (i % 8))) != 0;
}

/* 这一分段要不要带上该成员。未分段时，包含位为 1 的都带。
   s 可见字符串；i；seg；from 本段起始成员；last 最后一条，可空。 */
static int emit_member(const IecRptSlot *s, int i, int seg, int from, int last) {
  if (i < 0 || !slot_has(s, i)) return 0;
  if (!seg) return 1;
  return i >= from && i <= last;
}

/* 编一条报告的内容。顺序按 8-1：RptID、OptFlds，然后只带置了位的可选字段，
   再是包含位、数据引用、值、包含原因。时间用 BinaryTime，不用 UTC。
   dataRef 写成 domain/LN$FC$数据名。
   r；s 可见字符串；from 本段起始成员；last 最后一条，可空；more 还有后续，可空；seg；b BER 缓冲。 */
static int fill_report(IecRcb *r, IecRptSlot *s, int from, int last, int more, int seg, IecBuf *b) {
  size_t at;
  int i;
  int nmem = s->nmem;
  uint16_t opt = r->opt;
  int nbit = 10;
  uint8_t *incl = NULL;
  at = iec_buf_open(b, 0xA2); /* InformationReport 的 listOfAccessResult 一项 */
  iec_buf_vis(b, 0x8A, r->rpt_id);
  if (!iec_edition_has(r->ln && r->ln->owner ? r->ln->owner->scl_edition : 0, IEC_FEAT_RPT_CONFREV)) {
    opt = (uint16_t)(opt & (uint16_t)~IEC_RPT_CONFREV);
    nbit = 9;
  }
  if (!iec_edition_has(r->ln && r->ln->owner ? r->ln->owner->scl_edition : 0, IEC_FEAT_RPT_SEGMENT))
    opt = (uint16_t)(opt & (uint16_t)~IEC_RPT_SEGMENT);
  iec_buf_bitstr(b, 0x84, opt, nbit); /* Ed1 9 位，Ed2 10 位 */
  if (opt & IEC_RPT_SEQ) iec_buf_uint(b, 0x86, r->buffered ? r->sq : (uint16_t)(r->sq & 0xff)); /* 非缓冲 SeqNum 只 8 位 */
  if (opt & IEC_RPT_TIME) iec_buf_btime6(b, 0x8C, s->utc); /* TimeOfEntry 用 BinaryTime */
  if ((opt & IEC_RPT_DATASET) && r->ds && r->ds->name) {
    char ref[IEC_OBJREF_MAX];
    if (iec_ds_mms_ref(r->ds, ref, sizeof(ref)) != 0) return -1; /* 报告 DatSet 与 MMS 相同：domain/LN$名 */
    iec_buf_vis(b, 0x8A, ref);
  }
  if (r->buffered && (opt & IEC_RPT_BUFOVFL)) iec_buf_bool(b, 0x83, s->ovfl); /* BufOvfl 只出现在 BRCB */
  if (r->buffered && (opt & IEC_RPT_ENTRYID)) iec_buf_tlv(b, 0x89, s->entry_id, 8); /* EntryID 只出现在 BRCB */
  if (opt & IEC_RPT_CONFREV) iec_buf_uint(b, 0x86, r->conf_rev);
  if (seg) {
    iec_buf_uint(b, 0x86, s->sub_sq); /* 分段序号 SubSeqNum */
    iec_buf_bool(b, 0x83, more); /* 后面还有分段 MoreSegmentsFollow */
  }
  {
    int nbytes = nmem > 0 ? (nmem + 7) / 8 : 1;
    incl = (uint8_t *)calloc((size_t)nbytes, 1);
    if (incl) {
      for (i = 0; i < nmem; i++)
        if (emit_member(s, i, seg, from, last)) incl[i / 8] |= (uint8_t)(0x80 >> (i % 8));
      iec_buf_bitstr_bytes(b, 0x84, incl, nmem > 0 ? nmem : 1);
      free(incl);
    } else
      iec_buf_bitstr(b, 0x84, 0, 1);
  }
  if (opt & IEC_RPT_DATAREF) {
    for (i = 0; i < nmem; i++) {
      if (!emit_member(s, i, seg, from, last)) continue;
      {
        char ref[IEC_OBJREF_MAX];
        /* 报告 dataRef 与 MMS 相同：domain/LN$FC$数据名 */
        if (!r->ds || iec_ds_mem_mms_ref(r->ds, i, ref, sizeof(ref)) != 0) return -1;
        iec_buf_vis(b, 0x8A, ref);
      }
    }
  }
  for (i = 0; i < nmem; i++) {
    if (!emit_member(s, i, seg, from, last)) continue;
    if (s->data && s->data[i] && s->data_len[i]) iec_buf_bytes(b, s->data[i], s->data_len[i]);
    else if (s->has_bool && s->has_bool[i]) iec_buf_bool(b, 0x83, s->bval[i]);
    else if (s->has_float && s->has_float[i]) iec_buf_float(b, 0x87, s->fval[i]);
  }
  if (opt & IEC_RPT_REASON) {
    for (i = 0; i < nmem; i++) {
      if (!emit_member(s, i, seg, from, last)) continue;
      iec_buf_bitstr(b, 0x84, reason_bits(s->reason[i]), 6);
    }
  }
  iec_buf_close(b, at);
  return 0;
}

/* 设置分段上限。0 表示之后按缺省 900 字节切。
   model 模型句柄；index 下标，从 0 起；max_bytes 分段上限。 */
int iec_report_set_segment_max(IecModel *model, int index, int max_bytes) {
  if (!model || index < 0 || index >= model->nrcb || max_bytes < 0) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_REPORT)) return IEC_ERR_STATE; /* SCL Services 没开报告 */
  model->rcbs[index].seg_max = max_bytes;
  return IEC_OK;
}

/* 编码并弹出一条报告。分段位为 1 时，尽量把成员装进上限，装不下的留到下一段。
   model 模型句柄；index 下标，从 0 起；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_report_encode(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len) {
  IecRcb *r;
  IecRptSlot *s;
  IecBuf b;
  int i;
  int nmem;
  int seg;
  int from;
  int last;
  int more;
  int budget;
  if (!model || index < 0 || index >= model->nrcb || !dst) return IEC_ERR_ARG;
  r = &model->rcbs[index];
  if (!r->enabled || r->buf_len <= 0 || !r->slot) return IEC_ERR_STATE;
  s = &r->slot[r->buf_head];
  /* BufTm 还没到，这条先留着，等后续变化并进来。 */
  if (s->hold && r->buf_ms > 0 && (uint32_t)(iec_mono_ms() - s->open_ms) < r->buf_ms) return IEC_ERR_STATE;
  s->hold = 0;
  nmem = s->nmem;
  seg = (r->opt & IEC_RPT_SEGMENT) != 0;
  from = seg ? s->seg_at : 0;
  last = nmem - 1;
  more = 0;
  budget = r->seg_max > 0 ? r->seg_max : 900;
  if (seg) {
    int chosen = -1;
    /* 从 from 起尽量多装成员，试编码超过 budget 就停，单个超限的成员仍整段发出。 */
    for (i = from; i < nmem; i++) {
      IecBuf tryb;
      int over;
      if (!slot_has(s, i)) continue;
      memset(&tryb, 0, sizeof(tryb));
      if (fill_report(r, s, from, i, 1, 1, &tryb) != 0) {
        iec_buf_free(&tryb);
        return IEC_ERR_ARG;
      }
      over = (int)tryb.len > budget;
      iec_buf_free(&tryb);
      if (chosen >= 0 && over) break;
      chosen = i;
      if (over) break;
    }
    last = chosen;
    if (last >= 0) {
      for (i = last + 1; i < nmem; i++) {
        if (slot_has(s, i)) {
          more = 1;
          break;
        }
      }
    }
  }
  memset(&b, 0, sizeof(b));
  if (fill_report(r, s, from, last, more, seg, &b) != 0) {
    iec_buf_free(&b);
    return IEC_ERR_ARG;
  }
  if (b.len > cap) {
    iec_buf_free(&b);
    return IEC_ERR_ARG;
  }
  memcpy(dst, b.data, b.len);
  if (out_len) *out_len = b.len;
  iec_buf_free(&b);
  if (seg && more) {
    s->seg_at = (uint16_t)(last + 1); /* 下一段从下一个成员继续，SubSeqNum 加一，不弹出缓冲 */
    s->sub_sq++;
    r->pending = 1;
    return IEC_OK;
  }
  r->sq++;
  if (!r->buffered) r->sq = (uint16_t)(r->sq & 0xff);
  r->buf_head = (r->buf_head + 1) % r->buf_cap;
  r->buf_len--;
  r->pending = r->buf_len > 0;
  return IEC_OK;
}

/* 把一条报告套进 MMS 信息报告。变量表名固定为 VMD 级的 RPT。
   model 模型句柄；index 下标，从 0 起；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_report_encode_mms(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len) {
  uint8_t *body;
  size_t n = 0;
  IecBuf b;
  int rc;
  body = (uint8_t *)malloc(IEC_MMS_RX_CAP);
  if (!body) return IEC_ERR_NOMEM;
  rc = iec_report_encode(model, index, body, IEC_MMS_RX_CAP, &n);
  if (rc != IEC_OK) {
    free(body);
    return rc;
  }
  memset(&b, 0, sizeof(b));
  if (iec_mms_report(&b, body, n) != 0 || b.len > cap) {
    free(body);
    iec_buf_free(&b);
    return IEC_ERR_ARG;
  }
  memcpy(dst, b.data, b.len);
  if (out_len) *out_len = b.len;
  iec_buf_free(&b);
  free(body);
  return IEC_OK;
}

/* 最旧一条的 EntryID，不取出。
   model 模型句柄；index 下标，从 0 起；id EntryID。 */
int iec_report_head_entry(const IecModel *model, int index, uint8_t id[8]) {
  const IecRcb *r;
  if (!model || !id || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  if (rpt_cb_off(model)) return IEC_ERR_STATE; /* SCL Services 没开 GetCBValues */
  r = &model->rcbs[index];
  if (r->buf_len <= 0 || !r->slot) return IEC_ERR_STATE;
  memcpy(id, r->slot[r->buf_head].entry_id, 8);
  return IEC_OK;
}

/* 丢掉 EntryID 不大于 id 的条目。客户端已经收到的就不再发。
   model 模型句柄；index 下标，从 0 起；id EntryID。 */
int iec_report_sync(IecModel *model, int index, const uint8_t id[8]) {
  IecRcb *r;
  if (!model || !id || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  r = &model->rcbs[index];
  while (r->buf_len > 0 && r->slot && memcmp(r->slot[r->buf_head].entry_id, id, 8) <= 0) {
    r->buf_head = (r->buf_head + 1) % r->buf_cap;
    r->buf_len--;
  }
  r->pending = r->buf_len > 0;
  return IEC_OK;
}

/* 清空这个实例的缓冲。
   model 模型句柄；index 下标，从 0 起。 */
int iec_report_purge(IecModel *model, int index) {
  IecRcb *r;
  if (!model || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  r = &model->rcbs[index];
  r->buf_len = 0;
  r->buf_head = 0;
  r->pending = 0;
  return IEC_OK;
}

/* 按 LN、BR/RP、控制块名找报告实例。
   model 模型句柄；ln 逻辑节点名；fc 功能约束；name 名字；index 下标，从 0 起。 */
static IecRcb *find_rcb_ref(IecModel *model, const char *ln, const char *fc, const char *name, int *index) {
  int br = strcmp(fc, "BR") == 0;
  int rp = strcmp(fc, "RP") == 0;
  int i;
  if (!br && !rp) return NULL;
  for (i = 0; i < model->nrcb; i++) {
    IecRcb *r = &model->rcbs[i];
    if (!r->ln || !r->name) continue;
    if (r->buffered != br) continue;
    if (strcmp(r->ln->name, ln) != 0 || strcmp(r->name, name) != 0) continue;
    if (index) *index = i;
    return r;
  }
  return NULL;
}

/* 是否已被其它客户端占用。
   r；client_id 客户端编号。 */
static int owned_by_other(const IecRcb *r, uint32_t client_id) {
  return r->owner && client_id && r->owner != client_id;
}

/* 预留时间到了，且报告没在使能，就放开这个 BRCB。
   r；now。 */
static void resv_refresh(IecRcb *r, uint32_t now) {
  if (!r->buffered || r->resv_excl || !r->resv_until || r->enabled) return;
  if (now >= r->resv_until) {
    r->resv_until = 0;
    r->reserved = 0;
    rcb_owner_clear(r); /* 到期后 Owner 也清空 */
  }
}


/* 使能中，或已被别的客户端预留，配置属性不能改。
   r；client_id 客户端编号；mms_err。 */
/* ReportSettings：Fix 拒绝客户端改；没写 Settings 时仍按使能锁定。 */
static int rcb_cfg_locked(IecModel *model, const IecRcb *r, uint8_t how, uint32_t client_id, int *mms_err) {
  if ((r && r->resv_excl) || owned_by_other(r, client_id) ||
      iec_cbset_locked(model ? model->set_rpt_seen : 0, how, r->enabled)) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return -1; /* 组态独占时主站不能改报告组态 */
  }
  return 0;
}

/* 写出 DatSet 可见字符串。
   b BER 缓冲；r。 */
static int put_datset(IecBuf *b, const IecRcb *r) {
  char ref[IEC_OBJREF_MAX];
  if (!r->ds || !r->ds->name) {
    iec_buf_vis(b, 0x8A, "");
    return 0;
  }
  if (iec_ds_mms_ref(r->ds, ref, sizeof(ref)) != 0) return -1;
  iec_buf_vis(b, 0x8A, ref);
  return 0;
}

/* 读写报告控制块。引用不是 LN$BR|RP$名字$属性 时返回 1，调用方继续按数据节点处理。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；client_id 客户端编号；encoded；mms_err。 */
int iec_rcb_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
                uint32_t client_id, IecBuf *encoded, int *mms_err) {
  char buf[IEC_MMS_ITEM_MAX];
  char *p[4];
  int npart;
  int index = -1;
  IecRcb *r;
  if (!model || !item) return 1;
  if (!iec_item_has_fc(item, IEC_FC_BR) && !iec_item_has_fc(item, IEC_FC_RP)) return 1;
  if (iec_copy_str_fit(buf, sizeof(buf), item) != 0) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  npart = iec_split_dollar(buf, p, 4);
  if (npart != 4) return 1;
  r = find_rcb_ref(model, p[0], p[1], p[2], &index);
  if (!r) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  {
    uint32_t now = model->now_ms ? model->now_ms : iec_mono_ms();
    resv_refresh(r, now); /* 预留到期后放开，别的客户端才能写 */
  }
  if (strcmp(p[3], "RptEna") == 0) {
    int v = 0;
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, r->enabled);
      return 0;
    }
    if (iec_mms_bool(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (r->resv_excl || owned_by_other(r, client_id) || (v && !clientln_ok(model, r, client_id))) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* 组态独占时主站不能改 RptEna */
    }
    if (iec_report_enable(model, index, v, v ? client_id : 0) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    return 0;
  }
  if (strcmp(p[3], "GI") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, 0);
      return 0;
    }
    if (!r->enabled || r->resv_excl || owned_by_other(r, client_id)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* 组态独占时主站不能总召唤 */
    }
    {
      int gv = 0;
      if (iec_mms_bool(data, data_n, &gv) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1; /* GI 必须写成布尔 */
      }
      if (!gv) return 0; /* 写 false 不发总召唤 */
      if (iec_report_gi(model, index) != IEC_OK) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return -1;
      }
      return 0;
    }
  }
  if (strcmp(p[3], "PurgeBuf") == 0) {
    if (!r->buffered) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, 0);
      return 0;
    }
    if (r->resv_excl || owned_by_other(r, client_id) || r->enabled) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* RptEna 为真或组态独占时不能写 PurgeBuf */
    }
    {
      int pv = 0;
      if (iec_mms_bool(data, data_n, &pv) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1; /* PurgeBuf 必须写成布尔 */
      }
      if (!pv) return 0; /* 写 false 不清缓冲 */
      return iec_report_purge(model, index) == IEC_OK ? 0 : -1;
    }
  }
  if (strcmp(p[3], "EntryID") == 0) {
    uint8_t id[8];
    IecRd rd;
    uint8_t tag;
    const uint8_t *val;
    size_t l;
    if (!r->buffered) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (!is_write) {
      memset(id, 0, sizeof(id));
      if (r->buf_len > 0) memcpy(id, r->slot[r->buf_head].entry_id, 8);
      if (encoded) iec_buf_tlv(encoded, 0x89, id, 8);
      return 0;
    }
    if (r->resv_excl || owned_by_other(r, client_id) || r->enabled) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* RptEna 为真或组态独占时不能写 EntryID */
    }
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x89 || l != 8 || rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    return iec_report_sync(model, index, val) == IEC_OK ? 0 : -1;
  }
  if (strcmp(p[3], "RptID") == 0) {
    const uint8_t *val;
    size_t l;
    if (!is_write) {
      if (encoded) iec_buf_vis(encoded, 0x8A, r->rpt_id);
      return 0;
    }
    if (rcb_cfg_locked(model, r, model->set_rptid, client_id, mms_err) != 0) return -1;
    if (iec_rd_want(data, data_n, 0x8A, &val, &l) != 0 || l == 0 || l > 129 ||
        !iec_vis_charset_ok(val, l)) { /* RptID 是 tMessageID，最长 129 */
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (l != strlen(r->rpt_id) || memcmp(r->rpt_id, val, l) != 0) {
      char next[130];
      memcpy(next, val, l);
      next[l] = 0;
      if (rptid_taken(model, r, next)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT; /* 多个实例的 RptID 必须不同 */
        return -1;
      }
      memcpy(r->rpt_id, val, l);
      r->rpt_id[l] = 0;
      r->conf_rev++;
    }
    return 0;
  }
  if (strcmp(p[3], "DatSet") == 0) {
    const uint8_t *val;
    size_t l;
    char name[IEC_OBJREF_MAX];
    if (!is_write) {
      if (encoded && put_datset(encoded, r) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      return 0;
    }
    if (rcb_cfg_locked(model, r, model->set_rpt_ds, client_id, mms_err) != 0) return -1;
    if (iec_rd_want(data, data_n, 0x8A, &val, &l) != 0 || l >= sizeof(name) || !iec_vis_charset_ok(val, l)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT; /* DatSet 只能 ISO 646 可打印 */
      return -1;
    }
    memcpy(name, val, l);
    name[l] = 0;
    if (iec_cb_bind_datset(model, r->ds ? r->ds->ld : NULL, r->ln, name, &r->ds, &r->conf_rev) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
      return -1;
    }
    return 0;
  }
  if (strcmp(p[3], "ConfRev") == 0 || strcmp(p[3], "SqNum") == 0) {
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (encoded) iec_buf_uint(encoded, 0x86, strcmp(p[3], "SqNum") == 0 ? r->sq : r->conf_rev);
    return 0;
  }
  if (strcmp(p[3], "OptFlds") == 0) {
    uint32_t bits = 0;
    int blen = 0;
    const uint8_t *val;
    size_t l;
    if (!is_write) {
      int nbit = iec_edition_has(model->scl_edition, IEC_FEAT_RPT_CONFREV) ? 10 : 9;
      uint16_t opt = r->opt;
      if (nbit == 9) opt = (uint16_t)(opt & (uint16_t)~(IEC_RPT_CONFREV | IEC_RPT_SEGMENT));
      if (encoded) iec_buf_bitstr(encoded, 0x84, opt, nbit);
      return 0;
    }
    if (rcb_cfg_locked(model, r, model->set_opt, client_id, mms_err) != 0) return -1;
    if (iec_rd_want(data, data_n, 0x84, &val, &l) != 0 || iec_rd_bitstr(val, l, &bits, &blen) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if ((blen != 9 && blen != 10) || (bits & ~0x3FEu)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1; /* OptFlds 只能 9 或 10 位，bit0 和更高位不能置 */
    }
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_RPT_CONFREV)) bits &= ~IEC_RPT_CONFREV;
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_RPT_SEGMENT)) bits &= ~IEC_RPT_SEGMENT;
    if (!r->buffered) bits &= ~(IEC_RPT_BUFOVFL | IEC_RPT_ENTRYID); /* URCB 没有 BufOvfl/EntryID */
    {
      uint16_t next = (uint16_t)(bits & 0x3ffu);
      if (r->opt != next) {
        r->opt = next;
        r->conf_rev++;
      }
    }
    return 0;
  }
  if (strcmp(p[3], "TrgOps") == 0) {
    uint32_t bits = 0;
    int blen = 0;
    uint8_t trg = 0;
    const uint8_t *val;
    size_t l;
    if (!is_write) {
      if (encoded) iec_buf_bitstr(encoded, 0x84, reason_bits(r->trg), 6);
      return 0;
    }
    if (rcb_cfg_locked(model, r, model->set_trg, client_id, mms_err) != 0) return -1;
    if (iec_rd_want(data, data_n, 0x84, &val, &l) != 0 || iec_rd_bitstr(val, l, &bits, &blen) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (blen != 6 || (bits & ~0x3Eu)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1; /* TrgOps 必须 6 位，bit0 保留 */
    }
    if (bits & 0x02u) trg |= IEC_TRG_DCHG;
    if (bits & 0x04u) trg |= IEC_TRG_QCHG;
    if (bits & 0x08u) trg |= IEC_TRG_DUPD;
    if (bits & 0x10u) trg |= IEC_TRG_INTEGRITY;
    if (bits & 0x20u) trg |= IEC_TRG_GI;
    if (r->trg != trg) {
      r->trg = trg;
      r->conf_rev++;
    }
    return 0;
  }
  if (strcmp(p[3], "BufTm") == 0 || strcmp(p[3], "IntgPd") == 0) {
    uint32_t v = 0;
    const uint8_t *val;
    size_t l;
    int buftm = strcmp(p[3], "BufTm") == 0;
    if (!is_write) {
      if (encoded) iec_buf_uint(encoded, 0x86, buftm ? r->buf_ms : r->intg_ms);
      return 0;
    }
    if (rcb_cfg_locked(model, r, buftm ? model->set_buf : model->set_intg, client_id, mms_err) != 0) return -1;
    if (iec_rd_want(data, data_n, 0x86, &val, &l) != 0 || iec_rd_uint(val, l, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (buftm) {
      if (r->buf_ms != v) {
        r->buf_ms = v;
        r->conf_rev++;
      }
    } else if (r->intg_ms != v) {
      r->intg_ms = v;
      r->conf_rev++;
    }
    return 0;
  }
  if (strcmp(p[3], "Resv") == 0) {
    int v = 0;
    if (r->buffered) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, r->reserved);
      return 0;
    }
    if (iec_mms_bool(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (owned_by_other(r, client_id) || (r->enabled && !v) || (v && !clientln_ok(model, r, client_id))) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    r->reserved = v ? 1 : 0;
    r->owner = v ? client_id : 0;
    if (v && model->peer_n) {
      r->owner_n = model->peer_n > (uint8_t)sizeof(r->owner_oct) ? (uint8_t)sizeof(r->owner_oct) : model->peer_n;
      memcpy(r->owner_oct, model->peer_oct, r->owner_n);
    } else if (!v) {
      r->owner_n = 0;
      memset(r->owner_oct, 0, sizeof(r->owner_oct));
    }
    return 0;
  }
  if (strcmp(p[3], "ResvTms") == 0) {
    IecRd rd;
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_RCB_RESVTMS)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    uint8_t tag;
    const uint8_t *val;
    size_t l;
    int32_t sec = 0;
    uint32_t now;
    if (!r->buffered) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    now = iec_mono_ms();
    resv_refresh(r, now);
    if (!is_write) {
      int left = 0;
      if (r->resv_excl) left = -1;
      else if (r->resv_until && now < r->resv_until) {
        left = (int)((r->resv_until - now + 999u) / 1000u);
        if (left < 1) left = 1;
      }
      if (encoded) iec_buf_int(encoded, 0x85, left);
      return 0;
    }
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_int(val, l, &sec) != 0 ||
        rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (model->set_rpt_seen && !model->set_rpt_resv) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED; /* ReportSettings resvTms=false */
      return -1;
    }
    if (r->resv_excl || sec < 0 || owned_by_other(r, client_id) || (r->enabled && !sec)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (sec > (int32_t)(0xFFFFFFFFu / 1000u)) {
      if (mms_err) *mms_err = IEC_MMS_DA_VALUE;
      return -1; /* ResvTms 秒数换成毫秒后不能超过 32 位无符号 */
    }
    if (sec == 0) {
      r->resv_until = 0;
      r->reserved = 0;
      rcb_owner_clear(r); /* 释放后 Owner 清空 */
      return 0;
    }
    r->owner = client_id ? client_id : 1;
    if (model->peer_n) {
      r->owner_n = model->peer_n > (uint8_t)sizeof(r->owner_oct) ? (uint8_t)sizeof(r->owner_oct) : model->peer_n;
      memcpy(r->owner_oct, model->peer_oct, r->owner_n);
    }
    r->reserved = 1;
    r->resv_until = now + (uint32_t)sec * 1000u;
    if (r->resv_until == now) r->resv_until += 1000u;
    return 0;
  }
  if (strcmp(p[3], "TimeOfEntry") == 0) {
    uint8_t zero[8];
    const uint8_t *utc;
    if (!r->buffered) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    memset(zero, 0, sizeof(zero));
    utc = (r->buf_len > 0 && r->slot) ? r->slot[r->buf_head].utc : zero;
    if (encoded) iec_buf_btime6(encoded, 0x8C, utc);
    return 0;
  }
  if (strcmp(p[3], "Owner") == 0) {
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_RCB_OWNER) ||
        (model->set_rpt_seen && !model->set_rpt_owner)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (!encoded) return 0;
    /* 8-1 Owner 是 OCTET STRING，内容通常是客户端网络地址，不是内部编号。 */
    if (!r->owner && !r->owner_n) iec_buf_tlv(encoded, IEC_MMS_DATA_OCTET, NULL, 0);
    else if (r->owner_n)
      iec_buf_tlv(encoded, IEC_MMS_DATA_OCTET, r->owner_oct, r->owner_n);
    else {
      uint8_t own[4];
      own[0] = (uint8_t)(r->owner >> 24);
      own[1] = (uint8_t)(r->owner >> 16);
      own[2] = (uint8_t)(r->owner >> 8);
      own[3] = (uint8_t)r->owner;
      iec_buf_tlv(encoded, IEC_MMS_DATA_OCTET, own, 4);
    }
    return 0;
  }
  if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
  return -1;
}

/* 在 BER 里找唯一一条看起来像报告内容的结构（0xA2 且首字段是可见字符串）。 */
static int find_rpt_body(const uint8_t *p, size_t n, const uint8_t **body, size_t *bn) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  int found = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &val, &l) == 0) {
    if (tag == 0xA2 && l >= 2 && val[0] == 0x8A) {
      if (found) return -1; /* 一份信息报告只能有一条报告体 */
      *body = val;
      *bn = l;
      found = 1;
      if (rd.off != rd.n) return -1; /* 报告体后面不能再夹别的项 */
    } else if (tag & 0x20) {
      if (find_rpt_body(val, l, body, bn) == 0) {
        if (found) return -1; /* 一份信息报告只能有一条报告体 */
        found = 1;
        if (rd.off != rd.n) return -1; /* 报告体后面不能再夹别的项 */
      }
    }
  }
  if (rd.off != rd.n) return -1; /* 半截 TLV 不能当成功 */
  return found ? 0 : -1;
}

/* 报告包含位：第一字节是未用位数，第一位在最高位。 */
static int rpt_incl_on(const uint8_t *val, size_t l, int i) {
  int unused, nbits;
  if (!val || l < 2 || i < 0) return 0;
  unused = val[0];
  nbits = (int)(l - 1) * 8 - unused;
  if (i >= nbits) return 0;
  return (val[1 + i / 8] & (uint8_t)(0x80 >> (i % 8))) != 0;
}

static uint32_t rpt_incl_u32(const uint8_t *val, size_t l) {
  uint32_t bits = 0;
  int i;
  for (i = 0; i < 32; i++)
    if (rpt_incl_on(val, l, i)) bits |= (1u << i);
  return bits;
}

static uint8_t reason_from_wire(uint32_t b) {
  uint8_t t = 0;
  if (b & 0x02u) t |= (uint8_t)IEC_TRG_DCHG;
  if (b & 0x04u) t |= (uint8_t)IEC_TRG_QCHG;
  if (b & 0x08u) t |= (uint8_t)IEC_TRG_DUPD;
  if (b & 0x10u) t |= (uint8_t)IEC_TRG_INTEGRITY;
  if (b & 0x20u) t |= (uint8_t)IEC_TRG_GI;
  return t;
}


/* 解开报告。incl_bits/reason_full 可空，用于成员超过 IecRptPdu 定长字段时。
   pdu/len 报文；out/data/cap/data_len 同 iec_report_parse；
   incl_bits 包含位缓冲；incl_cap 字节容量；nbits 位数，可空；
   reason_full 各成员原因；reason_cap 容量；nmem_out 成员数，可空。 */
static int report_parse_ex(const uint8_t *pdu, size_t len, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len,
                           uint8_t *incl_bits, size_t incl_cap, int *nbits, uint8_t *reason_full, size_t reason_cap,
                           int *nmem_out) {
  const uint8_t *body = NULL;
  size_t bn = 0;
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  uint16_t opt = 0;
  int nmem = 0, i, nset;
  uint32_t bits = 0;
  int blen = 0;
  const uint8_t *incl = NULL;
  size_t incl_n = 0;
  size_t dused = 0;
  if (data_len) *data_len = 0;
  if (nbits) *nbits = 0;
  if (nmem_out) *nmem_out = 0;
  if (!pdu || !len) return IEC_ERR_ARG;
  if (out) memset(out, 0, sizeof(*out));
  if (find_rpt_body(pdu, len, &body, &bn) != 0) return IEC_ERR_PARSE;
  rd.p = body;
  rd.n = bn;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8A) return IEC_ERR_PARSE;
  if (!l || !iec_vis_charset_ok(val, l)) return IEC_ERR_PARSE; /* RptID 不能空，且只能 ISO 646 可打印 */
  if (out && iec_copy_vis_fit(val, l, out->rpt_id, sizeof(out->rpt_id)) != 0) return IEC_ERR_PARSE;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x84) return IEC_ERR_PARSE;
  if (iec_rd_bitstr(val, l, &bits, &blen) != 0) return IEC_ERR_PARSE;
  if (blen != 9 && blen != 10) return IEC_ERR_PARSE; /* OptFlds 第 1 版 9 位，之后 10 位 */
  if (bits & ~0x3FEu) return IEC_ERR_PARSE; /* bit0 保留，第 10 位以后未定义 */
  opt = (uint16_t)bits;
  if (out) out->optflds = opt;
  if (opt & IEC_RPT_SEQ) {
    uint32_t u = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0 ||
        u > 65535u)
      return IEC_ERR_PARSE; /* SqNum 是 16 位 */
    if (out) out->sq_num = (uint16_t)u;
  }
  if (opt & IEC_RPT_TIME) {
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8C || l != 6) return IEC_ERR_PARSE; /* TimeOfEntry 是 6 字节 BinaryTime */
    if (out) {
      iec_btime6_to_utc(val, l, out->entry_time);
      out->has_time = 1;
    }
  }
  if (opt & IEC_RPT_DATASET) {
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8A) return IEC_ERR_PARSE;
    if (!l || !iec_vis_charset_ok(val, l)) return IEC_ERR_PARSE; /* DatSet 不能空，且只能 ISO 646 可打印 */
    if (out && iec_copy_vis_fit(val, l, out->datset, sizeof(out->datset)) != 0) return IEC_ERR_PARSE;
  }
  if (opt & IEC_RPT_BUFOVFL) {
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x83 || l != 1) return IEC_ERR_PARSE;
    if (out) out->buf_ovfl = val[0] ? 1 : 0;
  }
  if (opt & IEC_RPT_ENTRYID) {
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x89 || l != 8) return IEC_ERR_PARSE;
    if (out) {
      memcpy(out->entry_id, val, 8);
      out->has_entry = 1;
    }
  }
  if (opt & IEC_RPT_CONFREV) {
    uint32_t u = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0)
      return IEC_ERR_PARSE;
    if (out) out->conf_rev = u;
  }
  if (opt & IEC_RPT_SEGMENT) {
    uint32_t u = 0;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86) || iec_rd_uint(val, l, &u) != 0 ||
        u > 65535u)
      return IEC_ERR_PARSE; /* SubSeqNum 是 16 位 */
    if (out) out->sub_sq = (uint16_t)u;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x83 || l != 1) return IEC_ERR_PARSE;
    if (out) out->more_seg = val[0] ? 1 : 0;
  }
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x84 || l < 1 || val[0] > 7) return IEC_ERR_PARSE;
  incl = val;
  incl_n = l;
  if (l >= 2) {
    int unused = val[0];
    blen = (int)(l - 1) * 8 - unused;
    if (blen < 0) return IEC_ERR_PARSE;
    if (unused && (val[l - 1] & (uint8_t)((1u << unused) - 1u))) return IEC_ERR_PARSE; /* 未用位必须为 0 */
  } else if (val[0] != 0)
    return IEC_ERR_PARSE; /* 只有 unused 字节时位宽必须为 0 */
  bits = rpt_incl_u32(val, l);
  nmem = blen;
  if (out) {
    out->inclusion = bits;
    out->nmem = nmem;
  }
  if (nbits) *nbits = nmem;
  if (nmem_out) *nmem_out = nmem;
  if (incl_bits) {
    int nbytes = nmem > 0 ? (nmem + 7) / 8 : 0;
    int bi;
    if ((size_t)nbytes > incl_cap) return IEC_ERR_ARG;
    if (nbytes) memset(incl_bits, 0, (size_t)nbytes);
    for (bi = 0; bi < nmem; bi++) {
      if (rpt_incl_on(incl, incl_n, bi)) incl_bits[bi / 8] |= (uint8_t)(1u << (bi % 8));
    }
  }
  if (reason_full && nmem > 0) {
    if ((size_t)nmem > reason_cap) return IEC_ERR_ARG;
    memset(reason_full, 0, (size_t)nmem);
  }
  nset = 0;
  for (i = 0; i < nmem; i++)
    if (rpt_incl_on(incl, incl_n, i)) nset++;
  if (opt & IEC_RPT_DATAREF) {
    for (i = 0; i < nset; i++) {
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x8A) return IEC_ERR_PARSE;
      if (!l || !iec_vis_charset_ok(val, l)) return IEC_ERR_PARSE; /* dataRef 不能空，且只能 ISO 646 可打印 */
    }
  }
  for (i = 0; i < nset; i++) {
    size_t start = rd.off;
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0) return IEC_ERR_PARSE;
    if (tag != IEC_MMS_DATA_BOOL && tag != IEC_MMS_DATA_BITSTR && tag != IEC_MMS_DATA_INT &&
        tag != IEC_MMS_DATA_UINT && tag != IEC_MMS_DATA_FLOAT && tag != IEC_MMS_DATA_OCTET &&
        tag != IEC_MMS_DATA_VIS && tag != IEC_MMS_DATA_UTF8 && tag != IEC_MMS_DATA_UTC &&
        tag != IEC_MMS_DATA_BTIME && tag != IEC_MMS_DATA_ARRAY && tag != IEC_MMS_DATA_STRUCT &&
        tag != IEC_ASN_ENUMERATED)
      return IEC_ERR_PARSE; /* 报告成员必须是 MMS Data */
    {
      size_t tl = rd.off - start;
      if (data && dused + tl <= cap) {
        memcpy(data + dused, rd.p + start, tl);
        dused += tl;
      } else if (data && tl > cap - dused) {
        return IEC_ERR_ARG;
      }
    }
  }
  if (opt & IEC_RPT_REASON) {
    for (i = 0; i < nset; i++) {
      uint32_t rb = 0;
      int rbl = 0;
      if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || iec_rd_bitstr(val, l, &rb, &rbl) != 0) return IEC_ERR_PARSE;
      if (rbl != 6 || (rb & ~0x3Eu)) return IEC_ERR_PARSE; /* ReasonCode 必须 6 位，bit0 保留 */
      if (out || reason_full) {
        int mi, seen = 0;
        for (mi = 0; mi < nmem; mi++) {
          if (!rpt_incl_on(incl, incl_n, mi)) continue;
          if (seen == i) {
            uint8_t rc = reason_from_wire(rb);
            if (out && mi < (int)sizeof(out->reason)) out->reason[mi] = rc;
            if (reason_full && mi >= 0 && (size_t)mi < reason_cap) reason_full[mi] = rc;
            break;
          }
          seen++;
        }
      }
    }
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE; /* 报告体必须刚好走完 */
  if (data_len) *data_len = dused;
  return IEC_OK;
}

int iec_report_parse(const uint8_t *pdu, size_t len, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len) {
  return report_parse_ex(pdu, len, out, data, cap, data_len, NULL, 0, NULL, NULL, 0, NULL);
}

/* 解开包含位。bits 按 bit0 对应成员 0 打包。
   pdu/len 报告；bits 输出；cap 容量；nbits 位数，可空。 */
int iec_report_inclusion(const uint8_t *pdu, size_t len, uint8_t *bits, size_t cap, int *nbits) {
  return report_parse_ex(pdu, len, NULL, NULL, 0, NULL, bits, cap, nbits, NULL, 0, NULL);
}

/* 解开各成员触发原因。没有 ReasonCode 时全 0。
   pdu/len 报告；reason 输出；cap 容量；nmem 成员数，可空。 */
int iec_report_reason(const uint8_t *pdu, size_t len, uint8_t *reason, size_t cap, int *nmem) {
  return report_parse_ex(pdu, len, NULL, NULL, 0, NULL, NULL, 0, NULL, reason, cap, nmem);
}

/* 取报告实例。空指针或越界返回 NULL。 */
static IecRcb *rcb_mut(IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nrcb) return NULL;
  return &model->rcbs[index];
}

/* 装置侧写 OptFlds。使能中不能改；改了 ConfRev 加一。 */
int iec_report_set_optflds(IecModel *model, int index, uint32_t bits) {
  IecRcb *r = rcb_mut(model, index);
  uint16_t next;
  if (!r) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_REPORT)) return IEC_ERR_STATE; /* SCL Services 没开报告 */
  if (r->enabled) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_rpt_seen, model->set_opt, r->enabled)) return IEC_ERR_STATE; /* ReportSettings optFields */
  if (bits & ~0x3FEu) return IEC_ERR_ARG; /* bit0 保留，第 10 位以后未定义 */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_RPT_CONFREV)) bits &= ~IEC_RPT_CONFREV;
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_RPT_SEGMENT)) bits &= ~IEC_RPT_SEGMENT;
  if (!r->buffered) bits &= ~(IEC_RPT_BUFOVFL | IEC_RPT_ENTRYID); /* URCB 没有 BufOvfl/EntryID */
  next = (uint16_t)(bits & 0x3ffu);
  if (r->opt != next) {
    r->opt = next;
    r->conf_rev++;
  }
  return IEC_OK;
}

/* 装置侧写 TrgOps。bits 是 8-1 位串。使能中不能改；改了 ConfRev 加一。 */
int iec_report_set_trgops(IecModel *model, int index, uint32_t bits) {
  IecRcb *r = rcb_mut(model, index);
  uint8_t trg;
  if (!r) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_REPORT)) return IEC_ERR_STATE; /* SCL Services 没开报告 */
  if (r->enabled) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_rpt_seen, model->set_trg, r->enabled)) return IEC_ERR_STATE; /* ReportSettings trgOps */
  if (bits & ~0x3Eu) return IEC_ERR_ARG; /* TrgOps 必须 6 位，bit0 保留 */
  trg = reason_from_wire(bits);
  if (r->trg != trg) {
    r->trg = trg;
    r->conf_rev++;
  }
  return IEC_OK;
}

/* 装置侧写 BufTm，毫秒。 */
int iec_report_set_buftm(IecModel *model, int index, uint32_t ms) {
  IecRcb *r = rcb_mut(model, index);
  if (!r) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_REPORT)) return IEC_ERR_STATE; /* SCL Services 没开报告 */
  if (r->enabled) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_rpt_seen, model->set_buf, r->enabled)) return IEC_ERR_STATE; /* ReportSettings bufTime */
  if (r->buf_ms != ms) {
    r->buf_ms = ms;
    r->conf_rev++;
  }
  return IEC_OK;
}

/* 装置侧写 IntgPd，毫秒；0 表示没有完整性周期。 */
int iec_report_set_intgpd(IecModel *model, int index, uint32_t ms) {
  IecRcb *r = rcb_mut(model, index);
  if (!r) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_REPORT)) return IEC_ERR_STATE; /* SCL Services 没开报告 */
  if (r->enabled) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_rpt_seen, model->set_intg, r->enabled)) return IEC_ERR_STATE; /* ReportSettings intgPd */
  if (r->intg_ms != ms) {
    r->intg_ms = ms;
    r->conf_rev++;
  }
  return IEC_OK;
}

/* 装置侧写 RptID。空串或超过 129 字节失败。 */
int iec_report_set_rptid(IecModel *model, int index, const char *rptid) {
  IecRcb *r = rcb_mut(model, index);
  size_t n;
  if (!r || !rptid || !rptid[0]) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_REPORT)) return IEC_ERR_STATE; /* SCL Services 没开报告 */
  if (r->enabled) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_rpt_seen, model->set_rptid, r->enabled)) return IEC_ERR_STATE; /* ReportSettings rptID */
  n = strlen(rptid);
  if (n > 129 || !iec_vis_charset_ok((const uint8_t *)rptid, n)) return IEC_ERR_ARG; /* tMessageID */
  if (strcmp(r->rpt_id, rptid) != 0) {
    if (rptid_taken(model, r, rptid)) return IEC_ERR_ARG; /* 多个实例的 RptID 必须不同 */
    memcpy(r->rpt_id, rptid, n);
    r->rpt_id[n] = 0;
    r->conf_rev++;
  }
  return IEC_OK;
}

/* 装置侧改 DatSet。空指针或空串解绑。 */
int iec_report_set_datset(IecModel *model, int index, const char *datset) {
  IecRcb *r = rcb_mut(model, index);
  if (!r) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_REPORT)) return IEC_ERR_STATE; /* SCL Services 没开报告 */
  if (r->enabled) return IEC_ERR_STATE;
  if (iec_cbset_locked(model->set_rpt_seen, model->set_rpt_ds, r->enabled)) return IEC_ERR_STATE; /* ReportSettings datSet */
  if (iec_cb_bind_datset(model, r->ds ? r->ds->ld : NULL, r->ln, datset, &r->ds, &r->conf_rev) != 0)
    return IEC_ERR_NOT_FOUND;
  return IEC_OK;
}

/* 装置侧预留。URCB 写 Resv；BRCB 从 Ed2 起写 ResvTms 秒数。 */
int iec_report_reserve(IecModel *model, int index, int32_t resv_tms, uint32_t client_id) {
  IecRcb *r = rcb_mut(model, index);
  uint32_t now;
  if (!r) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_REPORT)) return IEC_ERR_STATE; /* SCL Services 没开报告 */
  now = iec_mono_ms();
  if (!r->buffered) {
    if (r->enabled && resv_tms == 0) return IEC_ERR_STATE;
    r->reserved = resv_tms ? 1 : 0;
    r->owner = resv_tms ? (client_id ? client_id : 1) : 0;
    if (resv_tms && model->peer_n) {
      r->owner_n = model->peer_n > (uint8_t)sizeof(r->owner_oct) ? (uint8_t)sizeof(r->owner_oct) : model->peer_n;
      memcpy(r->owner_oct, model->peer_oct, r->owner_n);
    } else if (!resv_tms) {
      r->owner_n = 0;
      memset(r->owner_oct, 0, sizeof(r->owner_oct));
    }
    return IEC_OK;
  }
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_RCB_RESVTMS)) return IEC_ERR_STATE;
  resv_refresh(r, now);
  if (resv_tms > (int32_t)(0xFFFFFFFFu / 1000u)) return IEC_ERR_ARG; /* 秒数换成毫秒不能溢出 */
  if (r->resv_excl || resv_tms < 0) return IEC_ERR_STATE;
  if (r->enabled && resv_tms == 0) return IEC_ERR_STATE;
  if (resv_tms == 0) {
    r->resv_until = 0;
    r->owner = 0;
    r->reserved = 0;
    r->owner_n = 0;
    memset(r->owner_oct, 0, sizeof(r->owner_oct));
    return IEC_OK;
  }
  r->owner = client_id ? client_id : 1;
  if (model->peer_n) {
    r->owner_n = model->peer_n > (uint8_t)sizeof(r->owner_oct) ? (uint8_t)sizeof(r->owner_oct) : model->peer_n;
    memcpy(r->owner_oct, model->peer_oct, r->owner_n);
  }
  r->reserved = 1;
  r->resv_until = now + (uint32_t)resv_tms * 1000u;
  if (r->resv_until == now) r->resv_until += 1000u;
  return IEC_OK;
}

/* 读预留。到期且未使能时按未预留写出，不改模型。 */
int iec_report_reserved(const IecModel *model, int index, int32_t *resv_tms) {
  const IecRcb *r;
  uint32_t now;
  int expired;
  if (!model || !resv_tms || index < 0 || index >= model->nrcb) return IEC_ERR_ARG;
  if (rpt_cb_off(model)) return IEC_ERR_STATE; /* SCL Services 没开 GetCBValues */
  r = &model->rcbs[index];
  now = model->now_ms ? model->now_ms : iec_mono_ms();
  expired = r->buffered && !r->resv_excl && r->resv_until && now >= r->resv_until && !r->enabled;
  if (!r->buffered) {
    *resv_tms = expired ? 0 : (r->reserved ? 1 : 0);
    return IEC_OK;
  }
  *resv_tms = 0;
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_RCB_RESVTMS)) return IEC_OK;
  if (r->resv_excl)
    *resv_tms = -1;
  else if (!expired && r->resv_until && now < r->resv_until) {
    int left = (int)((r->resv_until - now + 999u) / 1000u);
    *resv_tms = left < 1 ? 1 : left;
  }
  return IEC_OK;
}
