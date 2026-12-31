/* model.c：创建、版本与版本号。 */
/* 模型树、arena、叶子读写。
   节点存在 arena 里。定值按激活组存放。取代优先于过程值。 */
#include "comm/model.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 按分隔符切分，替代 strtok，调用方可重入。
   s 可见字符串；del；save。 */
static char *iec_split(char *s, const char *del, char **save) {
  char *start;
  if (s) *save = s;
  if (!*save || **save == 0) return NULL;
  start = *save + strspn(*save, del);
  if (*start == 0) {
    *save = start;
    return NULL;
  }
  *save = start + strcspn(start, del);
  if (**save) {
    **save = 0;
    (*save)++;
  }
  return start;
}

/* 返回库版本字符串。 */
const char *iec_version(void) {
  return "0.1.0";
}
/* 功能约束两字母名。后面加 FC 只改这张表。
   fc 功能约束。 */
const char *iec_fc_name(int fc) {
  static const char *const kName[] = {"ST", "MX", "CO", "SP", "SG", "SE", "CF", "DC", "EX", "SV",
                                      "BR", "RP", "LG", "GO", "MS", "US", "SR", "OR", "BL", "XX"};
  if (fc < 0 || fc >= (int)(sizeof(kName) / sizeof(kName[0]))) return "";
  return kName[fc];
}

/* 数据种类短名。和 GetDataDefinition 写出的字一致。
   kind 种类。 */
const char *iec_kind_name(int kind) {
  static const char *const kName[] = {"struct", "bool", "int", "uint", "float", "bitstr", "vis", "utc", "octet",
                                      "array", "enum", "utf8", "btime"};
  if (kind < 0 || kind >= (int)(sizeof(kName) / sizeof(kName[0]))) return "";
  return kName[kind];
}

/* MMS 路径里是否含 $FC$。后面加 FC 只改 iec_fc_name。
   item MMS 对象名；fc 功能约束。 */
int iec_item_has_fc(const char *item, int fc) {
  char tok[8];
  const char *n = iec_fc_name(fc);
  if (!item || !n[0]) return 0;
  snprintf(tok, sizeof(tok), "$%s$", n);
  return strstr(item, tok) != NULL;
}

/* 把错误码译成短句。
   err 错误码。 */
const char *iec_strerror(int err) {
  static const struct {
    int code;
    const char *text;
  } kErr[] = {{IEC_OK, "ok"},
              {IEC_ERR, "error"},
              {IEC_ERR_ARG, "bad argument"},
              {IEC_ERR_NOMEM, "out of memory"},
              {IEC_ERR_PARSE, "parse error"},
              {IEC_ERR_NOT_FOUND, "not found"},
              {IEC_ERR_TYPE, "type mismatch"},
              {IEC_ERR_STATE, "bad state"},
              {IEC_ERR_TIMEOUT, "timeout"},
              {IEC_ERR_IO, "io error"},
              {IEC_ERR_REJECT, "rejected"}};
  int i;
  for (i = 0; i < (int)(sizeof(kErr) / sizeof(kErr[0])); i++)
    if (kErr[i].code == err) return kErr[i].text;
  return "unknown";
}

/* 从模型的内存块里分配，按 8 字节对齐。块用完就再要 64KB。
   model 模型句柄；n 长度或个数。 */
void *iec_arena_alloc(IecModel *model, size_t n) {
  IecBlock *b;
  uint8_t *data;
  n = (n + 7u) & ~7u;
  b = model->block;
  if (!b || b->used + n > b->cap) {
    size_t cap = n + 4096;
    if (cap < 65536) cap = 65536;
    b = (IecBlock *)malloc(sizeof(IecBlock) + cap);
    if (!b) return NULL;
    b->next = model->block;
    b->used = 0;
    b->cap = cap;
    model->block = b;
  }
  data = (uint8_t *)(b + 1);
  data += b->used;
  b->used += n;
  memset(data, 0, n);
  return data;
}

/* 把字符串复制进 arena，随模型一起释放。
   model 模型句柄；s 可见字符串。 */
char *iec_arena_str(IecModel *model, const char *s) {
  size_t n = s ? strlen(s) : 0;
  char *d = (char *)iec_arena_alloc(model, n + 1);
  if (!d) return NULL;
  if (n) memcpy(d, s, n);
  d[n] = 0;
  return d;
}

/* 释放 arena 链表。
   b BER 缓冲。 */
static void free_blocks(IecBlock *b) {
  while (b) {
    IecBlock *n = b->next;
    free(b);
    b = n;
  }
}

/* 释放一棵树上的定值组缓冲。 */
static void sg_free_tree(IecNode *n);
/* 释放一个节点上的定值组缓冲。 */
static void sg_free_node(IecNode *n);

/* 空模型缺省：最新档、一组定值、全部已实现服务。 */
static void model_defaults(IecModel *m) {
  m->act_sg = 1;
  m->edit_sg = 1;
  m->num_sg = 1;
  m->sg_ld_i = -1;
  iec_osi_addr_default(&m->osi);
  m->scl_edition = IEC_EDITION_LATEST; /* 空模型默认最新档；装 SCL 后改成装置声明 */
  m->svc = IEC_SVC_ALL; /* 没写 Services 时开放本库已实现的服务 */
  m->cap_assoc = 0xffffffffu;
  m->sv_delivery = 2;
  m->cap_conf_ds = 0xffffffffu;
  m->cap_conf_attr = 0xffffffffu;
  m->cap_dyn_ds = 0xffffffffu;
  m->cap_dyn_attr = 0xffffffffu;
  m->cap_rpt = 0xffffffffu;
  m->cap_rpt_buf = 0xffffffffu;
  m->cap_log = 0xffffffffu;
  m->cap_goose = 0xffffffffu;
  m->cap_sv = 0xffffffffu;
  m->conf_ds_mod = 1;
  m->cli_max_attr = m->cli_max_rpt = m->cli_max_goose = m->cli_max_smv = 0xffffffffu;
  m->cap_sub_go = m->cap_sub_sv = 0xffffffffu;
  m->cap_sigref = 0xffffffffu;
}

/* 创建空模型，激活定值组默认为 1。 */
IecModel *iec_model_create(void) {
  IecModel *m = (IecModel *)calloc(1, sizeof(IecModel));
  if (!m) return NULL;
  m->lock = iec_lock_new();
  if (!m->lock) {
    free(m);
    return NULL;
  }
  model_defaults(m);
  return m;
}

/* SCL *Settings：seen 为 0 时按使能锁定；Fix 拒绝；Conf 使能时拒绝；Dyn 允许在线改。 */
int iec_cbset_locked(int seen, uint8_t how, int enabled) {
  if (!seen) return enabled ? 1 : 0;
  if (how >= 2) return 1; /* Fix */
  if (how == 1) return enabled ? 1 : 0; /* Conf */
  return 0; /* Dyn */
}

/* 释放模型拥有的全部堆内存。
   model 模型句柄。 */
/* 释放模型里动态分配的树和控制块。不释放句柄本身。 */
static void model_free_contents(IecModel *model) {
  int i;
  if (model->rcbs)
  for (i = 0; i < model->nrcb; i++) {
    IecRptSlot *slot = model->rcbs[i].slot;
    int j;
    if (slot) {
      for (j = 0; j < model->rcbs[i].buf_cap; j++) {
        free(slot[j].reason);
        free(slot[j].has_bool);
        free(slot[j].bval);
        free(slot[j].has_float);
        free(slot[j].fval);
        free(slot[j].incl);
        if (slot[j].data) {
          int k;
          for (k = 0; k < slot[j].ncap; k++) free(slot[j].data[k]);
        }
        free(slot[j].data);
        free(slot[j].data_len);
      }
    }
    free(slot);
  }
  if (model->sets)
  for (i = 0; i < model->nset; i++) {
    if (!model->sets[i]) continue;
    free(model->sets[i]->mem);
    free(model->sets[i]->mem_fc);
    free(model->sets[i]);
  }
  if (model->logs)
  for (i = 0; i < model->nlog; i++) {
    int j;
    free(model->logs[i].text);
    free(model->logs[i].ms);
    if (model->logs[i].vars) {
      for (j = 0; j < model->logs[i].n; j++) free(model->logs[i].vars[j]);
    }
    free(model->logs[i].vars);
    free(model->logs[i].vars_n);
  }
  if (model->files)
  for (i = 0; i < model->nfile; i++) free(model->files[i].data);
  if (model->lds)
  for (i = 0; i < model->nld; i++) {
    IecNode *ln;
    for (ln = model->lds[i].lns; ln; ln = ln->next) sg_free_tree(ln);
  }
  free(model->lds);
  free(model->sets);
  free(model->rcbs);
  free(model->gses);
  if (model->svs)
  for (i = 0; i < model->nsv; i++) {
    IecSvCb *s = &model->svs[i];
    int j;
    if (s->hist) {
      for (j = 0; j < s->hist_cap; j++) free(s->hist[j]);
    }
    free(s->hist);
    free(s->hist_len);
  }
  free(model->svs);
  free(model->ctls);
  free(model->logs);
  free(model->lcbs);
  free(model->files);
  free(model->frsm);
  free(model->ext);
  free(model->aps);
  free(model->sv_rates);
  model->assoc_ieds = NULL; /* Association 名单在 arena 里，不能 free */
  free(model->obtain_buf);
  iec_file_chunk_drop(model);
  iec_obtain_q_drop(model);
  free_blocks(model->block);
}

/* 把模型恢复成刚创建时的空状态。控制/数据/GOOSE/SV 钩子保留。
   model 模型句柄。 */
void iec_model_reset(IecModel *model) {
  IecCtlFn ctl_fn;
  void *ctl_user;
  IecDataFn data_fn;
  void *data_user;
  IecFrameFn goose_fn;
  void *goose_user;
  IecFrameFn sv_fn;
  void *sv_user;
  void *lock;
  if (!model) { iec_model_unlock(model); return; }
  iec_model_lock(model);
  lock = model->lock;
  ctl_fn = model->ctl_fn;
  ctl_user = model->ctl_user;
  data_fn = model->data_fn;
  data_user = model->data_user;
  goose_fn = model->goose_fn;
  goose_user = model->goose_user;
  sv_fn = model->sv_fn;
  sv_user = model->sv_user;
  model_free_contents(model);
  memset(model, 0, sizeof(*model));
  model->ctl_fn = ctl_fn;
  model->ctl_user = ctl_user;
  model->data_fn = data_fn;
  model->data_user = data_user;
  model->goose_fn = goose_fn;
  model->goose_user = goose_user;
  model->sv_fn = sv_fn;
  model->sv_user = sv_user;
  model->lock = lock;
  model_defaults(model);
  iec_l2_drop(model); /* 复位后不再沿用旧的 62351-6 密钥 */
  iec_sub_drop(model);
  iec_file_chunk_drop(model);
  iec_obtain_q_drop(model);
  iec_model_unlock(model);
}

/* 释放模型以及它拥有的报告缓冲、日志和文件副本。 */
void iec_model_destroy(IecModel *model) {
  void *lock;
  if (!model) return;
  iec_model_lock(model);
  lock = model->lock;
  model->lock = NULL;
  model_free_contents(model);
  iec_l2_drop(model);
  iec_sub_drop(model);
  iec_file_chunk_drop(model);
  iec_obtain_q_drop(model);
  iec_lock_leave(lock);
  iec_lock_free(lock);
  free(model);
}

/* SCL 的 IED 名、AccessPoint 名。没装模型时为空串。 */
const char *iec_model_ied_name(const IecModel *model) {
  return model && model->ied[0] ? model->ied : "";
}

/* 读 SCL AccessPoint 名。 */
const char *iec_model_ap_name(const IecModel *model) {
  return model && model->ap[0] ? model->ap : "";
}

/* 把 SCL 装进来的 IPv4 文本拷到调用方缓冲。空模型或缓冲不够失败。 */
static int copy_model_ip(const char *src, char *dst, size_t cap) {
  if (!dst || cap < 1) return IEC_ERR_ARG;
  if (iec_copy_str_fit(dst, cap, src ? src : "") != 0) return IEC_ERR_ARG;
  return IEC_OK;
}

/* 读 ConnectedAP 的 IPv4。没写过则空串。缓冲不够失败，不截断。 */
int iec_model_ip(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ip, dst, cap);
}

/* 读 ConnectedAP 的 IP-SUBNET。 */
int iec_model_ip_subnet(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ip_subnet, dst, cap);
}

/* 读 ConnectedAP 的 IP-GATEWAY。 */
int iec_model_ip_gateway(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ip_gateway, dst, cap);
}

/* 读 ConnectedAP 的 IPv6。没写过则空串。 */
int iec_model_ipv6(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ipv6, dst, cap);
}

/* 读 ConnectedAP 的 IPv6-SUBNET。 */
int iec_model_ipv6_subnet(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ipv6_subnet, dst, cap);
}

/* 读 ConnectedAP 的 IPv6-GATEWAY。 */
int iec_model_ipv6_gateway(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ipv6_gw, dst, cap);
}

/* 读 MMS-Port 或 IP-TCP-PORT。没写过返回 102。 */
uint16_t iec_model_mms_port(const IecModel *model) {
  if (!model || !model->mms_port) return 102;
  return model->mms_port;
}

/* 读 Server Authentication 位，见 IEC_AUTH_*。 */
int iec_model_auth(const IecModel *model) {
  return model ? model->auth : 0;
}

/* 读 SCL Services 能力位，见 IEC_SVC_*。没写 Services 时为 IEC_SVC_ALL。 */
uint32_t iec_model_services(const IecModel *model) {
  return model ? model->svc : 0;
}

/* 读 ValueHandling setToRO。 */
int iec_model_set_to_ro(const IecModel *model) {
  return model ? model->set_to_ro : 0;
}

/* 读 DynAssociation max。没写时为 0xffffffff。 */
uint32_t iec_model_assoc_max(const IecModel *model) {
  return model ? model->cap_assoc : 0;
}

/* 读 Server timeout 秒。没装 Server 时为 0。 */
uint32_t iec_model_server_timeout(const IecModel *model) {
  return model ? model->srv_timeout : 0;
}

/* 读 ConfDataSet max。未声明时为 0xffffffff。 */
uint32_t iec_model_conf_ds_max(const IecModel *model) {
  return model ? model->cap_conf_ds : 0;
}

/* 读 ConfDataSet maxAttributes。未声明时为 0xffffffff。 */
uint32_t iec_model_conf_ds_attr(const IecModel *model) {
  return model ? model->cap_conf_attr : 0;
}

/* 读 DynDataSet max。未声明时为 0xffffffff。 */
uint32_t iec_model_dyn_ds_max(const IecModel *model) {
  return model ? model->cap_dyn_ds : 0;
}

/* 读 DynDataSet maxAttributes。未声明时为 0xffffffff。 */
uint32_t iec_model_dyn_ds_attr(const IecModel *model) {
  return model ? model->cap_dyn_attr : 0;
}

/* 读 ConfDataSet modify。没写 Services 时为 1。 */
int iec_model_conf_ds_modify(const IecModel *model) {
  if (!model || model->nld < 1) return 0; /* 空模型 */
  return model->conf_ds_mod;
}

/* 读 ConfReportControl max。未声明时为 0xffffffff。 */
uint32_t iec_model_rpt_max(const IecModel *model) {
  return model ? model->cap_rpt : 0;
}

/* 读 ConfReportControl maxBuf。没写时为 0xffffffff。 */
uint32_t iec_model_rpt_max_buf(const IecModel *model) {
  return model ? model->cap_rpt_buf : 0;
}

/* 读 ConfReportControl bufConf。 */
int iec_model_rpt_buf_conf(const IecModel *model) {
  return model ? model->rpt_buf_conf : 0;
}

/* 读 SMVsc deliveryConf。 */
int iec_model_sv_delivery_conf(const IecModel *model) {
  return model ? model->sv_delivery_conf : 0;
}

/* 读 ConfSG resvTms。 */
int iec_model_sg_conf_resv(const IecModel *model) {
  return model ? model->sg_conf_resv : 0;
}

/* 读 CommProt ipv6。 */
int iec_model_comm_ipv6(const IecModel *model) {
  return model ? model->comm_ipv6 : 0;
}

/* 读 FileHandling ftp。 */
int iec_model_file_ftp(const IecModel *model) {
  return model ? model->file_ftp : 0;
}

/* 读 FileHandling ftps。 */
int iec_model_file_ftps(const IecModel *model) {
  return model ? model->file_ftps : 0;
}

/* 读 ClientServices 能力位。 */
uint32_t iec_model_client_services(const IecModel *model) {
  return model ? model->cli_svc : 0;
}

/* 读 ClientServices maxAttributes。 */
uint32_t iec_model_client_max_attr(const IecModel *model) {
  return model ? model->cli_max_attr : 0;
}

/* 读 ClientServices maxReports。 */
uint32_t iec_model_client_max_reports(const IecModel *model) {
  return model ? model->cli_max_rpt : 0;
}

/* 读 ClientServices maxGOOSE。 */
uint32_t iec_model_client_max_goose(const IecModel *model) {
  return model ? model->cli_max_goose : 0;
}

/* 读 ClientServices maxSMV。 */
uint32_t iec_model_client_max_smv(const IecModel *model) {
  return model ? model->cli_max_smv : 0;
}

/* 读 SupSubscription maxGo。 */
uint32_t iec_model_sub_goose_max(const IecModel *model) {
  return model ? model->cap_sub_go : 0;
}

/* 读 SupSubscription maxSv。 */
uint32_t iec_model_sub_sv_max(const IecModel *model) {
  return model ? model->cap_sub_sv : 0;
}

/* 读 ConfSigRef max。没写时为 0xffffffff。 */
uint32_t iec_model_sigref_max(const IecModel *model) {
  return model ? model->cap_sigref : 0;
}

/* 读 RedProt 位。 */
uint32_t iec_model_red_prot(const IecModel *model) {
  return model ? model->red_prot : 0;
}

/* 读 TimeSyncProt 位。 */
uint32_t iec_model_time_sync(const IecModel *model) {
  return model ? model->time_sync : 0;
}

/* 读 GSESettings kdaParticipant。 */
int iec_model_goose_kda(const IecModel *model) {
  return model ? model->go_kda : 0;
}

/* 读 SMVSettings kdaParticipant。 */
int iec_model_sv_kda(const IecModel *model) {
  return model ? model->sv_kda : 0;
}

/* 读 ConfLogControl max。未声明时为 0xffffffff。 */
uint32_t iec_model_log_max(const IecModel *model) {
  return model ? model->cap_log : 0;
}

/* 读 GOOSE max。未声明时为 0xffffffff。 */
uint32_t iec_model_goose_max(const IecModel *model) {
  return model ? model->cap_goose : 0;
}

/* 读 SMVsc max。未声明时为 0xffffffff。 */
uint32_t iec_model_sv_max(const IecModel *model) {
  return model ? model->cap_sv : 0;
}

/* 读 Services nameLength。没写 Services 时为 0。 */
uint16_t iec_model_name_length(const IecModel *model) {
  return model ? model->name_len : 0;
}

/* 读 ConfLNs fixPrefix。 */
int iec_model_conf_ln_fix_prefix(const IecModel *model) {
  return model ? model->conf_ln_fix_prefix : 0;
}

/* 读 ConfLNs fixLnInst。 */
int iec_model_conf_ln_fix_inst(const IecModel *model) {
  return model ? model->conf_ln_fix_inst : 0;
}

/* 读 SMVSettings samplesPerSec。 */
int iec_model_sv_samples_per_sec(const IecModel *model) {
  return model ? model->sv_sps : 0;
}

/* 读 SMVSettings pdcTimeStamp。 */
int iec_model_sv_pdc_timestamp(const IecModel *model) {
  return model ? model->sv_pdc_ts : 0;
}

/* 读 SMVSettings synchSrcId。 */
int iec_model_sv_synch_src_id(const IecModel *model) {
  return model ? model->sv_synch_src : 0;
}

/* SMVSettings 采样率条数。 */
int iec_model_sv_rate_count(const IecModel *model) {
  return model ? model->n_sv_rate : 0;
}

/* 第 index 条采样率及其种类。 */
int iec_model_sv_rate_at(const IecModel *model, int index, uint32_t *rate, int *kind) {
  if (!model || index < 0 || index >= model->n_sv_rate || !rate) return IEC_ERR_ARG;
  *rate = model->sv_rates[index].v;
  if (kind) *kind = (int)model->sv_rates[index].mod;
  return IEC_OK;
}

/* 读 SCL *Settings 的 Dyn/Conf/Fix。未声明返回 -1。 */
int iec_model_cb_setting(const IecModel *model, int kind) {
  if (!model) return -1;
  switch (kind) {
  case IEC_CBSET_RPT_ID:
    return model->set_rpt_seen ? (int)model->set_rptid : -1;
  case IEC_CBSET_RPT_DS:
    return model->set_rpt_seen ? (int)model->set_rpt_ds : -1;
  case IEC_CBSET_RPT_OPT:
    return model->set_rpt_seen ? (int)model->set_opt : -1;
  case IEC_CBSET_RPT_BUF:
    return model->set_rpt_seen ? (int)model->set_buf : -1;
  case IEC_CBSET_RPT_TRG:
    return model->set_rpt_seen ? (int)model->set_trg : -1;
  case IEC_CBSET_RPT_INTG:
    return model->set_rpt_seen ? (int)model->set_intg : -1;
  case IEC_CBSET_LOG_ENA:
    return model->set_log_seen ? (int)model->set_log_ena : -1;
  case IEC_CBSET_LOG_DS:
    return model->set_log_seen ? (int)model->set_log_ds : -1;
  case IEC_CBSET_LOG_TRG:
    return model->set_log_seen ? (int)model->set_log_trg : -1;
  case IEC_CBSET_LOG_INTG:
    return model->set_log_seen ? (int)model->set_log_intg : -1;
  case IEC_CBSET_GO_ID:
    return model->set_gse_seen ? (int)model->set_go_id : -1;
  case IEC_CBSET_GO_DS:
    return model->set_gse_seen ? (int)model->set_go_ds : -1;
  case IEC_CBSET_SV_ID:
    return model->set_sv_seen ? (int)model->set_sv_id : -1;
  case IEC_CBSET_SV_DS:
    return model->set_sv_seen ? (int)model->set_sv_ds : -1;
  case IEC_CBSET_SV_OPT:
    return model->set_sv_seen ? (int)model->set_sv_opt : -1;
  case IEC_CBSET_SV_RATE:
    return model->set_sv_seen ? (int)model->set_sv_rate : -1;
  case IEC_CBSET_SV_ASDU:
    return model->set_sv_seen ? (int)model->set_sv_asdu : -1;
  default:
    return -1;
  }
}

/* 可空缓冲：空指针跳过；容量不够失败。 */
static int copy_opt(char *dst, size_t cap, const char *src) {
  if (!dst) return IEC_OK;
  if (cap < 1) return IEC_ERR_ARG;
  if (iec_copy_str_fit(dst, cap, src ? src : "") != 0) return IEC_ERR_ARG;
  return IEC_OK;
}

/* 读 ConnectedAP 第一条 PhysConn 的 type/Plug/Cable/Port。 */
int iec_model_physconn(const IecModel *model, char *type, size_t tcap, char *plug, size_t pcap, char *cable,
                       size_t ccap, char *port, size_t ocap) {
  if (!model) return IEC_ERR_ARG;
  if (copy_opt(type, tcap, model->phys_type) != IEC_OK) return IEC_ERR_ARG;
  if (copy_opt(plug, pcap, model->phys_plug) != IEC_OK) return IEC_ERR_ARG;
  if (copy_opt(cable, ccap, model->phys_cable) != IEC_OK) return IEC_ERR_ARG;
  if (copy_opt(port, ocap, model->phys_port) != IEC_OK) return IEC_ERR_ARG;
  return IEC_OK;
}

/* 生效的通讯版本，见 IEC_EDITION_*（1=Ed1，2=Ed2，21=Ed2.1，22=Ed2.2=最新）。 装 SCL 时由根元素 version/r。 */
int iec_model_scl_edition(const IecModel *model) {
  return model ? model->scl_edition : 0;
}

/* 读当前模型通讯档数值。 */
int iec_model_edition(const IecModel *model) {
  return iec_model_scl_edition(model);
}

/* 短名 Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat。不要释放。 */
const char *iec_model_edition_name(const IecModel *model) {
  return iec_edition_name(iec_model_scl_edition(model));
}

/* 按 IEC_EDITION_* 或短名覆盖通讯行为。装模型后仍可改。 */
int iec_model_set_edition(IecModel *model, int edition) {
  if (!model) return IEC_ERR_ARG;
  if (edition != IEC_EDITION_UNKNOWN && edition != IEC_EDITION_1 && edition != IEC_EDITION_2 &&
      edition != IEC_EDITION_2_1 && edition != IEC_EDITION_2_2)
    return IEC_ERR_ARG;
  model->scl_edition = edition;
  return IEC_OK;
}

/* 给空模型指定通讯档；装 SCL 后以 SCL 为准。 */
int iec_model_set_edition_name(IecModel *model, const char *name) {
  int ed;
  if (!model || !name) return IEC_ERR_ARG;
  ed = iec_edition_from_name(name);
  if (ed < 0) return IEC_ERR_ARG;
  model->scl_edition = ed;
  return IEC_OK;
}

