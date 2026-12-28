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

static void sg_free_tree(IecNode *n);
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
  model_defaults(m);
  return m;
}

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
  if (!model) return;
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
  model_defaults(model);
}

void iec_model_destroy(IecModel *model) {
  if (!model) return;
  model_free_contents(model);
  free(model);
}

const char *iec_model_ied_name(const IecModel *model) {
  return model && model->ied[0] ? model->ied : "";
}

const char *iec_model_ap_name(const IecModel *model) {
  return model && model->ap[0] ? model->ap : "";
}

/* 把 SCL 装进来的 IPv4 文本拷到调用方缓冲。空模型或缓冲不够失败。 */
static int copy_model_ip(const char *src, char *dst, size_t cap) {
  if (!dst || cap < 1) return IEC_ERR_ARG;
  if (iec_copy_str_fit(dst, cap, src ? src : "") != 0) return IEC_ERR_ARG;
  return IEC_OK;
}

int iec_model_ip(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ip, dst, cap);
}

int iec_model_ip_subnet(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ip_subnet, dst, cap);
}

int iec_model_ip_gateway(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ip_gateway, dst, cap);
}

int iec_model_ipv6(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ipv6, dst, cap);
}

int iec_model_ipv6_subnet(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ipv6_subnet, dst, cap);
}

int iec_model_ipv6_gateway(const IecModel *model, char *dst, size_t cap) {
  if (!model) return IEC_ERR_ARG;
  return copy_model_ip(model->ipv6_gw, dst, cap);
}

uint16_t iec_model_mms_port(const IecModel *model) {
  if (!model || !model->mms_port) return 102;
  return model->mms_port;
}

int iec_model_auth(const IecModel *model) {
  return model ? model->auth : 0;
}

uint32_t iec_model_services(const IecModel *model) {
  return model ? model->svc : 0;
}

int iec_model_set_to_ro(const IecModel *model) {
  return model ? model->set_to_ro : 0;
}

uint32_t iec_model_assoc_max(const IecModel *model) {
  return model ? model->cap_assoc : 0;
}

uint32_t iec_model_server_timeout(const IecModel *model) {
  return model ? model->srv_timeout : 0;
}

uint32_t iec_model_conf_ds_max(const IecModel *model) {
  return model ? model->cap_conf_ds : 0;
}

uint32_t iec_model_conf_ds_attr(const IecModel *model) {
  return model ? model->cap_conf_attr : 0;
}

uint32_t iec_model_dyn_ds_max(const IecModel *model) {
  return model ? model->cap_dyn_ds : 0;
}

uint32_t iec_model_dyn_ds_attr(const IecModel *model) {
  return model ? model->cap_dyn_attr : 0;
}

int iec_model_conf_ds_modify(const IecModel *model) {
  if (!model || model->nld < 1) return 0; /* 空模型 */
  return model->conf_ds_mod;
}

uint32_t iec_model_rpt_max(const IecModel *model) {
  return model ? model->cap_rpt : 0;
}

uint32_t iec_model_rpt_max_buf(const IecModel *model) {
  return model ? model->cap_rpt_buf : 0;
}

int iec_model_rpt_buf_conf(const IecModel *model) {
  return model ? model->rpt_buf_conf : 0;
}

int iec_model_sv_delivery_conf(const IecModel *model) {
  return model ? model->sv_delivery_conf : 0;
}

int iec_model_sg_conf_resv(const IecModel *model) {
  return model ? model->sg_conf_resv : 0;
}

int iec_model_comm_ipv6(const IecModel *model) {
  return model ? model->comm_ipv6 : 0;
}

int iec_model_file_ftp(const IecModel *model) {
  return model ? model->file_ftp : 0;
}

int iec_model_file_ftps(const IecModel *model) {
  return model ? model->file_ftps : 0;
}

uint32_t iec_model_client_services(const IecModel *model) {
  return model ? model->cli_svc : 0;
}

uint32_t iec_model_client_max_attr(const IecModel *model) {
  return model ? model->cli_max_attr : 0;
}

uint32_t iec_model_client_max_reports(const IecModel *model) {
  return model ? model->cli_max_rpt : 0;
}

uint32_t iec_model_client_max_goose(const IecModel *model) {
  return model ? model->cli_max_goose : 0;
}

uint32_t iec_model_client_max_smv(const IecModel *model) {
  return model ? model->cli_max_smv : 0;
}

uint32_t iec_model_sub_goose_max(const IecModel *model) {
  return model ? model->cap_sub_go : 0;
}

uint32_t iec_model_sub_sv_max(const IecModel *model) {
  return model ? model->cap_sub_sv : 0;
}

uint32_t iec_model_sigref_max(const IecModel *model) {
  return model ? model->cap_sigref : 0;
}

uint32_t iec_model_red_prot(const IecModel *model) {
  return model ? model->red_prot : 0;
}

uint32_t iec_model_time_sync(const IecModel *model) {
  return model ? model->time_sync : 0;
}

int iec_model_goose_kda(const IecModel *model) {
  return model ? model->go_kda : 0;
}

int iec_model_sv_kda(const IecModel *model) {
  return model ? model->sv_kda : 0;
}

uint32_t iec_model_log_max(const IecModel *model) {
  return model ? model->cap_log : 0;
}

uint32_t iec_model_goose_max(const IecModel *model) {
  return model ? model->cap_goose : 0;
}

uint32_t iec_model_sv_max(const IecModel *model) {
  return model ? model->cap_sv : 0;
}

uint16_t iec_model_name_length(const IecModel *model) {
  return model ? model->name_len : 0;
}

int iec_model_conf_ln_fix_prefix(const IecModel *model) {
  return model ? model->conf_ln_fix_prefix : 0;
}

int iec_model_conf_ln_fix_inst(const IecModel *model) {
  return model ? model->conf_ln_fix_inst : 0;
}

int iec_model_sv_samples_per_sec(const IecModel *model) {
  return model ? model->sv_sps : 0;
}

int iec_model_sv_pdc_timestamp(const IecModel *model) {
  return model ? model->sv_pdc_ts : 0;
}

int iec_model_sv_synch_src_id(const IecModel *model) {
  return model ? model->sv_synch_src : 0;
}

int iec_model_sv_rate_count(const IecModel *model) {
  return model ? model->n_sv_rate : 0;
}

int iec_model_sv_rate_at(const IecModel *model, int index, uint32_t *rate, int *kind) {
  if (!model || index < 0 || index >= model->n_sv_rate || !rate) return IEC_ERR_ARG;
  *rate = model->sv_rates[index].v;
  if (kind) *kind = (int)model->sv_rates[index].mod;
  return IEC_OK;
}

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

int iec_model_physconn(const IecModel *model, char *type, size_t tcap, char *plug, size_t pcap, char *cable,
                       size_t ccap, char *port, size_t ocap) {
  if (!model) return IEC_ERR_ARG;
  if (copy_opt(type, tcap, model->phys_type) != IEC_OK) return IEC_ERR_ARG;
  if (copy_opt(plug, pcap, model->phys_plug) != IEC_OK) return IEC_ERR_ARG;
  if (copy_opt(cable, ccap, model->phys_cable) != IEC_OK) return IEC_ERR_ARG;
  if (copy_opt(port, ocap, model->phys_port) != IEC_OK) return IEC_ERR_ARG;
  return IEC_OK;
}

int iec_model_scl_edition(const IecModel *model) {
  return model ? model->scl_edition : 0;
}

int iec_model_edition(const IecModel *model) {
  return iec_model_scl_edition(model);
}

const char *iec_model_edition_name(const IecModel *model) {
  return iec_edition_name(iec_model_scl_edition(model));
}

int iec_model_set_edition(IecModel *model, int edition) {
  if (!model) return IEC_ERR_ARG;
  if (edition != IEC_EDITION_UNKNOWN && edition != IEC_EDITION_1 && edition != IEC_EDITION_2 &&
      edition != IEC_EDITION_2_1 && edition != IEC_EDITION_2_2)
    return IEC_ERR_ARG;
  model->scl_edition = edition;
  return IEC_OK;
}

int iec_model_set_edition_name(IecModel *model, const char *name) {
  int ed;
  if (!model || !name) return IEC_ERR_ARG;
  ed = iec_edition_from_name(name);
  if (ed < 0) return IEC_ERR_ARG;
  model->scl_edition = ed;
  return IEC_OK;
}

int iec_model_edition_has(const IecModel *model, int feat) {
  return iec_edition_has(model ? iec_model_edition(model) : 0, feat);
}

/* 拼 LLN0 叶子路径。domain 可空用第一个 LD。找不到返回 NULL。 */
static IecNode *ld_lln0_leaf(const IecModel *model, const char *domain, const char *do_name) {
  char path[IEC_OBJREF_MAX];
  const char *d = domain;
  int pn;
  if (!model || !do_name) return NULL;
  if (!d || !d[0]) d = iec_model_domain_name(model, 0);
  if (!d) return NULL;
  pn = snprintf(path, sizeof(path), "%s/LLN0.%s.stVal", d, do_name);
  if (pn < 0 || (size_t)pn >= sizeof(path)) return NULL;
  return iec_model_find((IecModel *)model, path);
}

/* 读 LLN0 下 INS 的 stVal。找不到或越界当 on。
   model 模型；domain MMS 域名，可空；do_name 如 Beh。 */
static int ld_ins_st(const IecModel *model, const char *domain, const char *do_name) {
  IecNode *n = ld_lln0_leaf(model, domain, do_name);
  int32_t v = IEC_BEH_ON;
  if (n && iec_node_get_int(n, &v) == IEC_OK && v >= IEC_BEH_ON && v <= IEC_BEH_OFF) return (int)v;
  return IEC_BEH_ON;
}

/* 逻辑设备 Beh。domain 可空。 */
int iec_model_ld_beh(const IecModel *model, const char *domain) {
  return ld_ins_st(model, domain, "Beh");
}

/* 逻辑设备 Mod。domain 可空。 */
int iec_model_ld_mod(const IecModel *model, const char *domain) {
  return ld_ins_st(model, domain, "Mod");
}

/* 就地/远方。找不到当远方 0。 */
int iec_model_ld_loc(const IecModel *model, const char *domain) {
  IecNode *n = ld_lln0_leaf(model, domain, "Loc");
  int b = 0;
  if (n && iec_node_get_bool(n, &b) == IEC_OK) return b ? 1 : 0;
  return 0;
}

/* 健康状态。找不到或非法当 Ok。 */
int iec_model_ld_health(const IecModel *model, const char *domain) {
  IecNode *n = ld_lln0_leaf(model, domain, "Health");
  int32_t v = IEC_HEALTH_OK;
  if (n && iec_node_get_int(n, &v) == IEC_OK && v >= IEC_HEALTH_OK && v <= IEC_HEALTH_ALARM) return (int)v;
  return IEC_HEALTH_OK;
}

const char *iec_model_scl_version(const IecModel *model) {
  return model && model->scl_version[0] ? model->scl_version : "";
}

const char *iec_model_scl_revision(const IecModel *model) {
  return model && model->scl_revision[0] ? model->scl_revision : "";
}

const char *iec_model_scl_release(const IecModel *model) {
  return model && model->scl_release[0] ? model->scl_release : "";
}

/* Header@id。没装或空模型返回空串。 */
const char *iec_model_header_id(const IecModel *model) {
  return model && model->scl_header_id[0] ? model->scl_header_id : "";
}

const char *iec_model_scl_ns_version(const IecModel *model) {
  return model && model->scl_ns_version[0] ? model->scl_ns_version : "";
}

const char *iec_model_scl_ns_revision(const IecModel *model) {
  return model && model->scl_ns_revision[0] ? model->scl_ns_revision : "";
}

const char *iec_model_scl_ns_release(const IecModel *model) {
  return model && model->scl_ns_release[0] ? model->scl_ns_release : "";
}

/* 写入 Identify 三字符串。超长失败，不截断。
   model 模型；vendor 厂家；mdl 型号；revision 版本。空指针该项不改。 */
int iec_model_set_identify(IecModel *model, const char *vendor, const char *mdl, const char *revision) {
  if (!model) return IEC_ERR_ARG;
  if (vendor && strlen(vendor) >= sizeof(model->vendor)) return IEC_ERR_ARG;
  if (mdl && strlen(mdl) >= sizeof(model->ident_mdl)) return IEC_ERR_ARG;
  if (revision && strlen(revision) >= sizeof(model->revision)) return IEC_ERR_ARG;
  if (vendor) snprintf(model->vendor, sizeof(model->vendor), "%s", vendor);
  if (mdl) snprintf(model->ident_mdl, sizeof(model->ident_mdl), "%s", mdl);
  if (revision) snprintf(model->revision, sizeof(model->revision), "%s", revision);
  return IEC_OK;
}

/* 预先留下 n 个逻辑设备槽。已有指针在这次分配后不再搬家。
   model 模型句柄；n 槽位数。 */
int iec_ld_reserve(IecModel *model, int n) {
  IecLd *p;
  if (!model || n < 0) return IEC_ERR_ARG;
  if (n <= model->ld_cap) return IEC_OK;
  p = (IecLd *)realloc(model->lds, (size_t)n * sizeof(IecLd));
  if (!p) return IEC_ERR_NOMEM;
  model->lds = p;
  if (n > model->nld) memset(model->lds + model->nld, 0, (size_t)(n - model->nld) * sizeof(IecLd));
  model->ld_cap = n;
  return IEC_OK;
}

/* 增加一个逻辑设备。domain 是 MMS 域名。已预留时不再 realloc。
   model 模型句柄；domain MMS 域名；inst。 */
IecLd *iec_ld_add(IecModel *model, const char *domain, const char *inst) {
  IecLd *ld;
  if (!model) return NULL;
  if (model->nld >= model->ld_cap) {
    int cap = model->ld_cap > 0 ? model->ld_cap * 2 : 4;
    if (iec_ld_reserve(model, cap) != IEC_OK) return NULL;
  }
  ld = &model->lds[model->nld++];
  memset(ld, 0, sizeof(*ld));
  ld->domain = iec_arena_str(model, domain);
  ld->inst = iec_arena_str(model, inst);
  return ld;
}

/* 在逻辑设备下增加逻辑节点，并记下所属模型。
   model 模型句柄；ld 逻辑设备；name 名字。 */
IecNode *iec_ln_add(IecModel *model, IecLd *ld, const char *name) {
  IecNode *n = (IecNode *)iec_arena_alloc(model, sizeof(IecNode));
  IecNode **tail;
  if (!n) return NULL;
  n->name = iec_arena_str(model, name);
  n->kind = IEC_KIND_STRUCT;
  n->owner = model;
  tail = &ld->lns;
  while (*tail) tail = &(*tail)->next;
  *tail = n;
  return n;
}

/* 在父节点下增加子节点。fc 最长 3 个字符。
   model 模型句柄；parent 父节点；name 名字；fc 功能约束；kind 种类。 */
IecNode *iec_node_add(IecModel *model, IecNode *parent, const char *name, const char *fc, int kind) {
  IecNode *n = (IecNode *)iec_arena_alloc(model, sizeof(IecNode));
  IecNode **tail;
  if (!n || !parent) return NULL;
  n->name = iec_arena_str(model, name);
  n->kind = kind;
  n->parent = parent;
  n->owner = model;
  if (fc && fc[0]) {
    n->fc[0] = fc[0];
    n->fc[1] = fc[1];
    n->fc[2] = fc[2];
  }
  /* 缺省触发：品质走 qchg，其余叶子走 dchg。结构先空着，装 SCL 时再写。 */
  if (kind != IEC_KIND_STRUCT && kind != IEC_KIND_ARRAY) {
    if (name && strcmp(name, "q") == 0) n->trg = (uint8_t)IEC_TRG_QCHG;
    else n->trg = (uint8_t)IEC_TRG_DCHG;
  }
  if (fc && strcmp(fc, "SG") == 0) {
    n->is_setting = 1;
    /* 节点先按当前 NumOfSG 分配。SettingControl 往往在建树之后才读到，装完再扩。 */
    if (iec_sg_ensure(n) != 0) {
      sg_free_node(n);
      return NULL;
    }
  }
  tail = &parent->child;
  while (*tail) tail = &(*tail)->next;
  *tail = n;
  return n;
}

/* 把一块定值数组扩到 want 组。旧组保留，新组清零。 */
static int sg_grow(void **p, int oldn, int want, size_t esz) {
  void *q;
  if (want <= 0) return -1;
  if (*p && oldn >= want) return 0;
  q = realloc(*p, (size_t)want * esz);
  if (!q) return -1;
  if (want > oldn) memset((char *)q + (size_t)oldn * esz, 0, (size_t)(want - oldn) * esz);
  *p = q;
  return 0;
}

int iec_sg_ensure(IecNode *node) {
  int want;
  int oldn;
  if (!node || !node->is_setting) return 0;
  want = (node->owner && node->owner->num_sg > 0) ? node->owner->num_sg : 1;
  if (want > 255) want = 255;
  oldn = node->sg_n;
  if (oldn < 0) oldn = 0;
  if (node->sg_bool && oldn >= want) return 0;
  if (sg_grow((void **)&node->sg_bool, oldn, want, sizeof(int)) != 0) return -1;
  if (sg_grow((void **)&node->sg_i32, oldn, want, sizeof(int32_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_i64, oldn, want, sizeof(int64_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_i128, oldn, want, 16) != 0) return -1;
  if (sg_grow((void **)&node->sg_u32, oldn, want, sizeof(uint32_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_u64, oldn, want, sizeof(uint64_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_u128, oldn, want, 16) != 0) return -1;
  if (sg_grow((void **)&node->sg_f, oldn, want, sizeof(float)) != 0) return -1;
  if (sg_grow((void **)&node->sg_d, oldn, want, sizeof(double)) != 0) return -1;
  if (sg_grow((void **)&node->sg_vis, oldn, want, sizeof(char *)) != 0) return -1;
  if (sg_grow((void **)&node->sg_utc, oldn, want, 8) != 0) return -1;
  if (sg_grow((void **)&node->sg_oct, oldn, want, sizeof(uint8_t *)) != 0) return -1;
  if (sg_grow((void **)&node->sg_oct_len, oldn, want, sizeof(uint16_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_bits, oldn, want, sizeof(uint32_t)) != 0) return -1;
  if (sg_grow((void **)&node->sg_bitb, oldn, want, sizeof(uint8_t *)) != 0) return -1;
  node->sg_n = want;
  return 0;
}

static void sg_free_node(IecNode *n) {
  free(n->sg_bool);
  free(n->sg_i32);
  free(n->sg_i64);
  free(n->sg_i128);
  free(n->sg_u32);
  free(n->sg_u64);
  free(n->sg_u128);
  free(n->sg_f);
  free(n->sg_d);
  free(n->sg_vis);
  free(n->sg_utc);
  free(n->sg_oct);
  free(n->sg_oct_len);
  free(n->sg_bits);
  free(n->sg_bitb);
  n->sg_bool = NULL;
  n->sg_i32 = NULL;
  n->sg_i64 = NULL;
  n->sg_i128 = NULL;
  n->sg_u32 = NULL;
  n->sg_u64 = NULL;
  n->sg_u128 = NULL;
  n->sg_f = NULL;
  n->sg_d = NULL;
  n->sg_vis = NULL;
  n->sg_utc = NULL;
  n->sg_oct = NULL;
  n->sg_oct_len = NULL;
  n->sg_bits = NULL;
  n->sg_bitb = NULL;
  n->sg_n = 0;
}

static void sg_free_tree(IecNode *n) {
  for (; n; n = n->next) {
    if (n->child) sg_free_tree(n->child);
    sg_free_node(n);
  }
}

static void sg_fit_tree(IecNode *n) {
  for (; n; n = n->next) {
    if (n->is_setting) iec_sg_ensure(n);
    if (n->child) sg_fit_tree(n->child);
  }
}

void iec_sg_fit_model(IecModel *model) {
  int i;
  if (!model) return;
  if (model->num_sg < 1) model->num_sg = 1;
  if (model->num_sg > 255) model->num_sg = 255;
  for (i = 0; i < model->nld; i++) {
    IecNode *ln;
    for (ln = model->lds[i].lns; ln; ln = ln->next) sg_fit_tree(ln);
  }
}

int iec_sg_index(const IecNode *node, int edit) {
  int sg = 1;
  int g;
  int cap;
  if (node && node->owner) sg = edit ? node->owner->edit_sg : node->owner->act_sg;
  g = sg >= 1 ? sg - 1 : 0;
  cap = (node && node->sg_n > 0) ? node->sg_n : 1;
  if (node && node->owner && node->owner->num_sg > cap) cap = node->owner->num_sg;
  if (g < 0) g = 0;
  if (g >= cap) g = cap - 1;
  return g;
}

/* 按名字查找逻辑节点。
   ld 逻辑设备；name 名字。 */
IecNode *iec_ld_find_ln(IecLd *ld, const char *name) {
  IecNode *n;
  for (n = ld->lns; n; n = n->next)
    if (strcmp(n->name, name) == 0) return n;
  return NULL;
}

/* 在直接子节点里按名字查找。
   parent 父节点；name 名字。 */
IecNode *iec_node_child_named(IecNode *parent, const char *name) {
  IecNode *n;
  if (!parent || !name) return NULL;
  for (n = parent->child; n; n = n->next)
    if (n->name && strcmp(n->name, name) == 0) return n;
  return NULL;
}

/* 域名或 inst 都能匹配。
   model 模型句柄；domain MMS 域名。 */
IecLd *iec_ld_by_name(IecModel *model, const char *domain) {
  int i;
  for (i = 0; i < model->nld; i++) {
    if (strcmp(model->lds[i].domain, domain) == 0) return &model->lds[i];
    if (strcmp(model->lds[i].inst, domain) == 0) return &model->lds[i];
  }
  return NULL;
}

/* 8-1 数组下标：cVal(0) 或数组下名为 "0" 的子节点。
   parent 父节点；tok 一段名字。 */
static IecNode *child_tok(IecNode *parent, const char *tok) {
  char name[IEC_MMS_ITEM_MAX];
  const char *p;
  int idx;
  IecNode *n;
  if (!parent || !tok || !tok[0]) return NULL;
  p = strchr(tok, '(');
  if (p && p > tok && p[1]) {
    size_t nl = (size_t)(p - tok);
    if (nl >= sizeof(name)) return NULL;
    memcpy(name, tok, nl);
    name[nl] = 0;
    idx = atoi(p + 1);
    n = iec_node_child_named(parent, name);
    if (!n) return NULL;
    if (n->kind == IEC_KIND_ARRAY) {
      char ix[16];
      snprintf(ix, sizeof(ix), "%d", idx);
      return iec_node_child_named(n, ix);
    }
    return n;
  }
  if (parent->kind == IEC_KIND_ARRAY && tok[0] >= '0' && tok[0] <= '9')
    return iec_node_child_named(parent, tok);
  return iec_node_child_named(parent, tok);
}

/* 沿着 a.b.c 或 a.b(0) 往下走。
   n 起点；path SCL 点路径。 */
static IecNode *walk_dot(IecNode *n, const char *path) {
  char buf[IEC_OBJREF_MAX];
  char *save = NULL;
  char *tok;
  size_t len = strlen(path);
  if (len >= sizeof(buf)) return NULL;
  memcpy(buf, path, len + 1);
  for (tok = iec_split(buf, ".", &save); tok && n; tok = iec_split(NULL, ".", &save))
    n = child_tok(n, tok);
  return n;
}

/* 解析 domain/LN.DO.DA。
   model 模型句柄；ref 对象引用 domain/LN.DO。 */
IecNode *iec_model_find(IecModel *model, const char *ref) {
  char buf[IEC_OBJREF_MAX];
  char *slash;
  char *dot;
  IecLd *ld;
  IecNode *ln;
  size_t n;
  if (!model || !ref) return NULL;
  n = strlen(ref);
  if (n >= sizeof(buf)) return NULL;
  memcpy(buf, ref, n + 1);
  slash = strchr(buf, '/');
  if (!slash) return NULL;
  *slash = 0;
  dot = strchr(slash + 1, '.');
  ld = iec_ld_by_name(model, buf);
  if (!ld) return NULL;
  if (!dot) return iec_ld_find_ln(ld, slash + 1);
  *dot = 0;
  ln = iec_ld_find_ln(ld, slash + 1);
  if (!ln) return NULL;
  return walk_dot(ln, dot + 1);
}

/* 解析 LN$FC$DO$DA。FC 不是节点，只用来过滤。
   model 模型句柄；domain MMS 域名；item MMS 对象名；out 输出；fc 功能约束；fc_cap。 */
int iec_model_lookup_mms(IecModel *model, const char *domain, const char *item, IecNode **out, char *fc, size_t fc_cap) {
  char buf[IEC_MMS_ITEM_MAX];
  char *save = NULL;
  char *tok;
  IecLd *ld;
  IecNode *n;
  int part = 0;
  if (fc && fc_cap) fc[0] = 0;
  if (out) *out = NULL;
  if (!model || !domain || !item || !out) return IEC_ERR_ARG;
  ld = iec_ld_by_name(model, domain);
  if (!ld) return IEC_ERR_NOT_FOUND;
  if (strlen(item) >= sizeof(buf)) return IEC_ERR_ARG;
  memcpy(buf, item, strlen(item) + 1);
  n = NULL;
  for (tok = iec_split(buf, "$", &save); tok; tok = iec_split(NULL, "$", &save), part++) {
    if (part == 0) { /* 第一段是 LN 名 */
      n = iec_ld_find_ln(ld, tok);
      if (!n) return IEC_ERR_NOT_FOUND;
    } else if (part == 1) { /* 第二段是 FC，树上没有对应节点 */
      if (fc && fc_cap) {
        if (iec_copy_str_fit(fc, fc_cap, tok) != 0) return IEC_ERR_ARG;
      }
    } else { /* 之后是 DO/DA，认 cVal(0) 这种 8-1 数组下标 */
      n = child_tok(n, tok);
      if (!n) return IEC_ERR_NOT_FOUND;
    }
  }
  *out = n;
  return n ? IEC_OK : IEC_ERR_NOT_FOUND;
}

/* 拆开 LN$FC$名字$属性。
   item MMS 对象名；fc 功能约束；ln 逻辑节点名；ln_cap；name 名字；name_cap；attr 属性名。 */
int iec_mms_attr(const char *item, const char *fc, char *ln, size_t ln_cap, char *name, size_t name_cap,
                 const char **attr) {
  char key[8];
  const char *mark;
  const char *last;
  size_t n;
  if (!item || !fc || !ln || !name || !attr) return -1;
  snprintf(key, sizeof(key), "$%s$", fc); /* 例如 $CO$、 $ST$ */
  mark = strstr(item, key);
  if (!mark || mark == item) return -1;
  n = (size_t)(mark - item);
  if (n == 0 || n >= ln_cap) return -1;
  memcpy(ln, item, n); /* FC 前面是 LN */
  ln[n] = 0;
  mark += strlen(key);
  last = strchr(mark, '$'); /* FC 后面第一段是 DO 名，再往后是属性 */
  if (!last || last == mark) return -1;
  n = (size_t)(last - mark);
  if (n >= name_cap) return -1;
  memcpy(name, mark, n);
  name[n] = 0;
  *attr = last + 1;
  return **attr ? 0 : -1;
}

/* SCL bType → IEC_KIND_*。装置/主站同一套类型。
   btype SCL 基本类型名。 */
int iec_kind_from_btype(const char *btype) {
  if (!btype || !btype[0]) return -1;
  if (strcmp(btype, "BOOLEAN") == 0) return IEC_KIND_BOOL;
  if (strcmp(btype, "FLOAT32") == 0 || strcmp(btype, "FLOAT64") == 0) return IEC_KIND_FLOAT;
  if (strcmp(btype, "Quality") == 0 || strcmp(btype, "Dbpos") == 0 || strcmp(btype, "Check") == 0 ||
      strcmp(btype, "Tcmd") == 0 || strcmp(btype, "BitString") == 0 || strcmp(btype, "OptFlds") == 0 ||
      strcmp(btype, "TrgOps") == 0 || strcmp(btype, "SvOptFlds") == 0 || strcmp(btype, "LogOptFlds") == 0)
    return IEC_KIND_BITSTR;
  if (strcmp(btype, "Timestamp") == 0) return IEC_KIND_UTC;
  if (strcmp(btype, "EntryTime") == 0) return IEC_KIND_BTIME;
  if (strncmp(btype, "VisString", 9) == 0 || strcmp(btype, "Currency") == 0 || strcmp(btype, "ObjRef") == 0)
    return IEC_KIND_VIS;
  if (strncmp(btype, "Unicode", 7) == 0) return IEC_KIND_UTF8;
  if (strncmp(btype, "Octet", 5) == 0 || strcmp(btype, "MAC") == 0 || strcmp(btype, "EntryID") == 0)
    return IEC_KIND_OCTET;
  if (strcmp(btype, "Struct") == 0 || strcmp(btype, "PhyComAddr") == 0) return IEC_KIND_STRUCT;
  if (strcmp(btype, "Enum") == 0) return IEC_KIND_ENUM;
  if (strcmp(btype, "INT8U") == 0 || strcmp(btype, "INT16U") == 0 || strcmp(btype, "INT24U") == 0 ||
      strcmp(btype, "INT32U") == 0 || strcmp(btype, "INT64U") == 0 || strcmp(btype, "INT128U") == 0)
    return IEC_KIND_UINT;
  if (strcmp(btype, "INT8") == 0 || strcmp(btype, "INT16") == 0 || strcmp(btype, "INT24") == 0 ||
      strcmp(btype, "INT32") == 0 || strcmp(btype, "INT64") == 0 || strcmp(btype, "INT128") == 0)
    return IEC_KIND_INT;
  return -1; /* 未知 bType 不能当成可见字符串 */
}

int iec_kind_bit_len(const char *btype) {
  if (!btype) return 0;
  if (strcmp(btype, "Quality") == 0) return 13;
  if (strcmp(btype, "Dbpos") == 0 || strcmp(btype, "Check") == 0 || strcmp(btype, "Tcmd") == 0) return 2;
  if (strcmp(btype, "TrgOps") == 0) return 6;
  if (strcmp(btype, "OptFlds") == 0) return 10;
  if (strcmp(btype, "SvOptFlds") == 0 || strcmp(btype, "LogOptFlds") == 0) return 8; /* 与控制块 MMS 位串同宽 */
  return 0;
}

/* SCL 整数/无符号宽度。8-1 TypeDescription 用这个位数。 */
int iec_kind_int_bits(const char *btype) {
  if (!btype) return 0;
  if (strcmp(btype, "Enum") == 0) return 8;
  if (strncmp(btype, "INT", 3) != 0) return 0;
  if (strstr(btype, "128")) return 128;
  if (strstr(btype, "64")) return 64;
  if (strstr(btype, "32")) return 32;
  if (strstr(btype, "24")) return 24;
  if (strstr(btype, "16")) return 16;
  if (strstr(btype, "8")) return 8;
  return 32;
}

int iec_int_fits(int64_t v, int bits) {
  int64_t maxv, minv;
  if (bits == 128 || bits == 64) return 1;
  if (bits <= 0) return v >= (int64_t)INT32_MIN && v <= (int64_t)INT32_MAX;
  if (bits >= 32) return v >= (int64_t)INT32_MIN && v <= (int64_t)INT32_MAX;
  maxv = ((int64_t)1 << (bits - 1)) - 1;
  minv = -((int64_t)1 << (bits - 1));
  return v >= minv && v <= maxv;
}

int iec_uint_fits(uint64_t v, int bits) {
  if (bits == 128 || bits == 64) return 1;
  if (bits <= 0 || bits >= 32) return v <= 0xffffffffu;
  return v < ((uint64_t)1 << bits);
}

/* SCL 可见字符串最大长度。Currency 为 3，ObjRef 为 129。 */
int iec_kind_vis_max(const char *btype) {
  int n;
  if (!btype) return 255;
  if (strcmp(btype, "Currency") == 0) return 3;
  if (strcmp(btype, "ObjRef") == 0) return 129;
  if (strncmp(btype, "VisString", 9) == 0) {
    char *end = NULL;
    n = (int)strtol(btype + 9, &end, 10);
    if (!end || *end || n < 1 || n > 255) return 0;
    return n;
  }
  if (strncmp(btype, "Unicode", 7) == 0) {
    char *end = NULL;
    n = (int)strtol(btype + 7, &end, 10);
    if (!end || *end || n < 1 || n > 255) return 0;
    return n;
  }
  return 255;
}

int iec_vis_cap(const IecNode *node) {
  if (!node) return 0;
  if (node->vis_max) return (int)node->vis_max;
  return 255;
}

int iec_node_vis_max(const IecNode *node) {
  if (!node || (node->kind != IEC_KIND_VIS && node->kind != IEC_KIND_UTF8)) return 0;
  return iec_vis_cap(node);
}

/* SCL OctetN 上限。未给出时沿用当前缓冲长度。 */
int iec_oct_cap(const IecNode *node) {
  if (!node || node->kind != IEC_KIND_OCTET) return 0;
  if (node->oct_max) return (int)node->oct_max;
  return node->oct_len ? (int)node->oct_len : 255;
}

int iec_node_octet_max(const IecNode *node) {
  if (!node || node->kind != IEC_KIND_OCTET) return 0;
  return iec_oct_cap(node);
}

/* MAC、EntryID、Octet6 必须按 SCL 长度写。 */
int iec_oct_fixed(const IecNode *node) {
  return node && node->kind == IEC_KIND_OCTET && node->oct_fixed ? 1 : 0;
}

/* SCL bType Octet64 → 64。不是八位组时返回 0。 */
int iec_kind_octet_len(const char *btype) {
  char *end = NULL;
  long n;
  if (!btype) return 0;
  if (strcmp(btype, "MAC") == 0) return 6;
  if (strcmp(btype, "EntryID") == 0) return 8;
  if (strncmp(btype, "Octet", 5) != 0) return 0;
  n = strtol(btype + 5, &end, 10);
  if (!end || *end || n < 1 || n > 255) return 0;
  return (int)n;
}

/* 取出 MMS 布尔。
   p 当前缓冲；n 长度或个数；v 写入值。 */
int iec_mms_bool(const uint8_t *p, size_t n, int *v) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (!v || iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != 0x83 || l != 1) return -1; /* BOOLEAN 内容必须 1 字节 */
  if (rd.off != rd.n) return -1; /* Data 后面不能剩半截 */
  *v = val[0] ? 1 : 0;
  return 0;
}

/* 逻辑设备个数。 */
int iec_model_domain_count(const IecModel *model) {
  if (!model || !(model->svc & IEC_SVC_GETDIR)) return 0; /* SCL Services 没开 GetDirectory */
  return model->nld;
}
/* 第 index 个域名。
   model 模型句柄；index 下标，从 0 起。 */
const char *iec_model_domain_name(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nld) return NULL;
  if (!(model->svc & IEC_SVC_GETDIR)) return NULL; /* SCL Services 没开 GetDirectory */
  return model->lds[index].domain;
}

/* 按域名或 inst 取 LD。domain 可空用第一个。 */
const IecLd *iec_ld_of_domain(const IecModel *model, const char *domain) {
  int i;
  if (!model) return NULL;
  if (!domain || !domain[0]) return model->nld > 0 ? &model->lds[0] : NULL;
  for (i = 0; i < model->nld; i++) {
    if (strcmp(model->lds[i].domain, domain) == 0) return &model->lds[i];
    if (strcmp(model->lds[i].inst, domain) == 0) return &model->lds[i];
  }
  return NULL;
}

/* 该逻辑设备是否应露出 SGCB。空模型仍按 num_sg；装了 SCL 后只在 SettingControl 所在 LD。 */
int iec_ld_has_sgcb(const IecModel *model, const IecLd *ld) {
  if (!model || !ld || model->num_sg < 1) return 0;
  if (!iec_ld_find_ln((IecLd *)ld, "LLN0")) return 0;
  if (!model->ied[0]) return 1; /* 空模型没有 SCL，仍露出缺省 SGCB */
  if (!model->sg_seen || model->sg_ld_i < 0 || model->sg_ld_i >= model->nld) return 0;
  return &model->lds[model->sg_ld_i] == ld; /* 用下标，避免后来加 LD 时 realloc 把指针挪走 */
}

/* 逻辑节点个数。domain 可空。找不到 0。 */
int iec_model_ln_count(const IecModel *model, const char *domain) {
  const IecLd *ld;
  const IecNode *n;
  int c = 0;
  if (!model || !(model->svc & IEC_SVC_GETDIR)) return 0; /* SCL Services 没开 GetDirectory */
  ld = iec_ld_of_domain(model, domain);
  if (!ld) return 0;
  for (n = ld->lns; n; n = n->next) c++;
  return c;
}

/* 第 index 个逻辑节点。domain 可空。越界 NULL。 */
IecNode *iec_model_ln_at(IecModel *model, const char *domain, int index) {
  const IecLd *ld;
  IecNode *n;
  if (!model || index < 0) return NULL;
  if (!(model->svc & IEC_SVC_GETDIR)) return NULL; /* SCL Services 没开 GetDirectory */
  ld = iec_ld_of_domain(model, domain);
  if (!ld) return NULL;
  for (n = ld->lns; n; n = n->next) {
    if (index == 0) return n;
    index--;
  }
  return NULL;
}

/* 节点名。 */
const char *iec_node_name(const IecNode *node) {
  return node ? node->name : NULL;
}

/* DAI、SDI 或模板 DA/BDA 的 sAddr。没写过返回空串。 */
const char *iec_node_saddr(const IecNode *node) {
  return node && node->saddr ? node->saddr : "";
}

/* 节点或其祖先数据对象是否标了 SCL transient。 */
int iec_node_transient(const IecNode *node) {
  for (; node; node = node->parent) {
    if (node->transient) return 1;
  }
  return 0;
}

/* 把脉冲叶子的过程值清回缺省，不通知报告。 */
static void pulse_zero(IecNode *n) {
  if (!n) return;
  n->b = 0;
  n->i32 = 0;
  n->i64 = 0;
  memset(n->i128, 0, sizeof(n->i128));
  n->u32 = 0;
  n->u64 = 0;
  memset(n->u128, 0, sizeof(n->u128));
  n->f = 0;
  n->d = 0;
  n->bits = 0;
  if (n->bitb && n->bit_len) memset(n->bitb, 0, (size_t)((n->bit_len + 7) / 8));
}

/* 清 transient 对象里除品质、时标、选择状态以外的 ST 叶子。 */
static void pulse_reset(IecNode *n, const char *fc) {
  IecNode *c;
  const char *use;
  if (!n) return;
  use = n->fc[0] ? n->fc : fc;
  if (n->kind == IEC_KIND_STRUCT || n->kind == IEC_KIND_ARRAY) {
    for (c = n->child; c; c = c->next) pulse_reset(c, use);
    return;
  }
  if (!use || strcmp(use, "ST") != 0 || !n->name) return;
  if (strcmp(n->name, "q") == 0 || strcmp(n->name, "t") == 0 || strcmp(n->name, "stSeld") == 0) return;
  pulse_zero(n);
}

/* GetDataValues 读完后，transient 数据对象的脉冲状态回到缺省。 */
void iec_node_consume_transient(IecNode *node) {
  IecNode *d;
  for (d = node; d; d = d->parent) {
    if (d->transient) {
      pulse_reset(d, d->fc);
      return;
    }
  }
}

/* 换行分隔的名单有几行。空串为 0。 */
int iec_lines_count(const char *s) {
  int n = 0;
  if (!s || !s[0]) return 0;
  n = 1;
  for (; *s; s++)
    if (*s == '\n' && s[1]) n++;
  return n;
}

/* 取第 i 行，从 0 起。越界或缓冲不够失败。 */
int iec_lines_at(const char *s, int i, char *buf, size_t cap) {
  int n = 0;
  const char *p, *e;
  size_t len;
  if (!buf || cap < 1 || i < 0) return IEC_ERR_ARG;
  if (!s) s = "";
  p = s;
  while (*p) {
    e = strchr(p, '\n');
    if (!e) e = p + strlen(p);
    if (n == i) {
      len = (size_t)(e - p);
      if (len + 1 > cap) return IEC_ERR_ARG;
      memcpy(buf, p, len);
      buf[len] = 0;
      return IEC_OK;
    }
    n++;
    p = *e ? e + 1 : e;
  }
  return IEC_ERR_ARG;
}
/* 节点种类。 */
int iec_node_kind(const IecNode *node) {
  return node ? node->kind : 0;
}

int iec_node_bit_len(const IecNode *node) {
  return node ? (int)node->bit_len : 0;
}
/* 功能约束。 */
const char *iec_node_fc(const IecNode *node) {
  return node ? node->fc : "";
}
/* 第一个子节点。 */
IecNode *iec_node_child(IecNode *node) {
  return node ? node->child : NULL;
}

/* 直接子节点个数。 */
int iec_node_child_count(const IecNode *node) {
  const IecNode *c;
  int n = 0;
  if (!node) return 0;
  for (c = node->child; c; c = c->next) n++;
  return n;
}

/* 第 index 个子节点，从 0 起。 */
IecNode *iec_node_child_at(IecNode *node, int index) {
  IecNode *c;
  if (!node || index < 0) return NULL;
  for (c = node->child; c; c = c->next) {
    if (index == 0) return c;
    index--;
  }
  return NULL;
}
/* 下一个兄弟节点。 */
IecNode *iec_node_next(IecNode *node) {
  return node ? node->next : NULL;
}
/* 父节点。 */
IecNode *iec_node_parent(IecNode *node) {
  return node ? node->parent : NULL;
}
/* 读布尔时先看取代，再看当前定值组。
   node 数据节点。 */
static int sg_idx(const IecNode *node) {
  return iec_sg_index(node, 0);
}

/* 写定值前保证各组缓冲已经按 NumOfSG 分好。 */
static int sg_write_ready(IecNode *node) {
  if (!node || !node->is_setting) return IEC_OK;
  return iec_sg_ensure(node) == 0 ? IEC_OK : IEC_ERR_NOMEM;
}

int iec_bit_nbytes(int bit_len) {
  if (bit_len < 1) return 0;
  return (bit_len + 7) / 8;
}

void iec_bits_from_u32(uint8_t *dst, uint32_t bits, int bit_len) {
  int i, nb = iec_bit_nbytes(bit_len);
  if (!dst || nb < 1) return;
  memset(dst, 0, (size_t)nb);
  if (bit_len > 32) bit_len = 32;
  for (i = 0; i < bit_len; i++) {
    if (bits & (1u << i)) dst[i / 8] |= (uint8_t)(0x80 >> (i % 8));
  }
}

uint32_t iec_bits_to_u32(const uint8_t *src, int bit_len) {
  uint32_t bits = 0;
  int i;
  if (!src) return 0;
  if (bit_len > 32) bit_len = 32;
  for (i = 0; i < bit_len; i++) {
    if (src[i / 8] & (uint8_t)(0x80 >> (i % 8))) bits |= (1u << i);
  }
  return bits;
}

/* 给位串叶子分配一块刚好够用的 arena 缓冲。旧块留在 arena 里随模型释放。 */
static uint8_t *bitb_dup(IecNode *node, const uint8_t *bytes, int bit_len) {
  int nb = iec_bit_nbytes(bit_len);
  uint8_t *p;
  if (!node || !node->owner || nb < 1) return NULL;
  p = (uint8_t *)iec_arena_alloc(node->owner, (size_t)nb);
  if (!p) return NULL;
  memset(p, 0, (size_t)nb);
  if (bytes) memcpy(p, bytes, (size_t)nb);
  return p;
}

int iec_node_put_bits(IecNode *node, const uint8_t *bytes, int bit_len) {
  uint8_t *p;
  if (!node || node->kind != IEC_KIND_BITSTR) return IEC_ERR_TYPE;
  if (bit_len < 1 || bit_len > IEC_BITSTR_MAX) return IEC_ERR_TYPE;
  if (node->bit_len && bit_len != (int)node->bit_len) return IEC_ERR_TYPE;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  p = bitb_dup(node, bytes, bit_len);
  if (!p) return IEC_ERR_NOMEM;
  node->bitb = p;
  node->bit_len = (uint16_t)bit_len;
  node->bits = iec_bits_to_u32(p, bit_len);
  if (node->is_setting && node->sg_bits) {
    int g = iec_sg_index(node, 0);
    node->sg_bits[g] = node->bits;
    if (node->sg_bitb) node->sg_bitb[g] = p;
  }
  return IEC_OK;
}

const uint8_t *iec_node_bit_src(const IecNode *node, int *bit_len) {
  int g;
  if (bit_len) *bit_len = node ? (int)node->bit_len : 0;
  if (!node) return NULL;
  if (node->sub_on) return node->sub_bitb;
  if (node->is_setting) {
    g = iec_sg_index(node, 0);
    if (node->sg_bitb && g >= 0 && g < node->sg_n && node->sg_bitb[g]) return node->sg_bitb[g];
  }
  return node->bitb;
}

int iec_effective_bool(const IecNode *node) {
  if (node->sub_on) return node->sub_bool;
  if (node->is_setting && node->sg_bool) return node->sg_bool[sg_idx(node)];
  if (node->is_setting) return node->b;
  return node->b;
}

static int32_t effective_i32(const IecNode *node) {
  if (node->sub_on) return node->sub_i32;
  if (node->is_setting && node->sg_i32) return node->sg_i32[sg_idx(node)];
  return node->i32;
}

static float effective_f(const IecNode *node) {
  if (node->sub_on) return node->sub_f;
  if (node->is_setting && node->sg_f) return node->sg_f[sg_idx(node)];
  return node->f;
}

static const char *effective_vis(const IecNode *node) {
  if (node->sub_on) return node->sub_vis ? node->sub_vis : "";
  if (node->is_setting && node->sg_vis) {
    const char *s = node->sg_vis[sg_idx(node)];
    return s ? s : "";
  }
  return node->vis ? node->vis : "";
}

/* 给同级的 t 打上当前时间。
   node 数据节点。 */
void iec_stamp(IecNode *node) {
  IecNode *t;
  if (!node->parent) return;
  for (t = node->parent->child; t; t = t->next) {
    if (strcmp(t->name, "t") == 0 && t->kind == IEC_KIND_UTC) {
      if (t == node) return; /* 直接写 t 时不要用当前时间盖掉 */
      iec_time_now(t->utc);
      return;
    }
  }
}

/* 设置数据变化回调。
   model 模型句柄；fn 回调，NULL 取消；user 传给回调的指针。 */
void iec_model_set_data_hook(IecModel *model, IecDataFn fn, void *user) {
  if (!model) return;
  model->data_fn = fn;
  model->data_user = user;
}

/* 节点自己和写过触发选项的祖先。结构 DA 的 dchg 作用到下面的叶子。
   node 数据节点。 */
uint8_t iec_node_da_trg(const IecNode *node) {
  uint8_t t = 0;
  const IecNode *p;
  if (!node) return 0;
  for (p = node; p; p = p->parent) t |= p->trg;
  return t;
}

/* 通知报告、GOOSE 和用户回调。报告和日志只带 DA 允许的原因。
   model 模型句柄；node 数据节点；reason 触发原因。 */
void iec_node_note_change(IecModel *model, IecNode *node, int reason) {
  uint8_t da;
  int rpt;
  if (!model || !node) return;
  da = iec_node_da_trg(node);
  /* 写过值且 DA 开了 dupd 时，原因里补上数据更新。 */
  if ((da & IEC_TRG_DUPD) && (reason & (IEC_TRG_DCHG | IEC_TRG_QCHG | IEC_TRG_DUPD)))
    reason |= IEC_TRG_DUPD;
  rpt = reason & (int)da;
  if (rpt) {
    iec_report_on_change(model, node, rpt);
    iec_lcb_on_change(model, node, rpt);
  }
  iec_goose_on_change(model, node);
  if (model->data_fn) model->data_fn(model->data_user, node, reason);
}

/* 写布尔。定值写进当前激活组。值变了才触发报告。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_set_bool(IecNode *node, int value) {
  int next;
  int reason;
  if (!node || node->kind != IEC_KIND_BOOL) return IEC_ERR_TYPE;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  next = value ? 1 : 0;
  if (node->is_setting && node->sg_bool) node->sg_bool[sg_idx(node)] = next;
  reason = (node->b != next) ? IEC_TRG_DCHG : 0;
  node->b = next;
  iec_stamp(node);
  if (!reason && (iec_node_da_trg(node) & IEC_TRG_DUPD)) reason = IEC_TRG_DUPD;
  if (reason) iec_node_note_change(node->owner, node, reason);
  return IEC_OK;
}

/* 读布尔，含取代和定值组。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_get_bool(const IecNode *node, int *value) {
  if (!node || !value || node->kind != IEC_KIND_BOOL) return IEC_ERR_TYPE;
  *value = iec_effective_bool(node);
  return IEC_OK;
}

/* 写整数并通知变化。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_set_int(IecNode *node, int32_t value) {
  if (!node || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) return IEC_ERR_TYPE;
  if (!iec_int_fits(value, node->bit_len)) return IEC_ERR_TYPE;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  node->i32 = value;
  if (node->bit_len == 64) node->i64 = value;
  if (node->bit_len == 128) iec_i128_from_i64(node->i128, value);
  if (node->is_setting && node->sg_i32) node->sg_i32[sg_idx(node)] = value;
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

/* 读整数。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_get_int(const IecNode *node, int32_t *value) {
  if (!node || !value || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) return IEC_ERR_TYPE;
  if (node->bit_len == 64) {
    int64_t v = node->sub_on ? node->sub_i64 : node->i64;
    if (v < (int64_t)INT32_MIN || v > (int64_t)INT32_MAX) return IEC_ERR_TYPE;
    *value = (int32_t)v;
    return IEC_OK;
  }
  if (node->bit_len == 128) {
    int64_t v = 0;
    const uint8_t *src = node->sub_on ? node->sub_i128 : node->i128;
    if (iec_i128_to_i64(src, &v) != 0 || v < (int64_t)INT32_MIN || v > (int64_t)INT32_MAX) return IEC_ERR_TYPE;
    *value = (int32_t)v;
    return IEC_OK;
  }
  *value = effective_i32(node);
  return IEC_OK;
}

int iec_node_set_int64(IecNode *node, int64_t value) {
  if (!node || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) return IEC_ERR_TYPE;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  if (node->bit_len == 64) {
    node->i64 = value;
    node->i32 = (int32_t)value;
    if (node->is_setting && node->sg_i64) node->sg_i64[sg_idx(node)] = value;
  } else if (node->bit_len == 128) {
    iec_i128_from_i64(node->i128, value);
    node->i64 = value;
    node->i32 = (int32_t)value;
  } else {
    if (!iec_int_fits(value, node->bit_len)) return IEC_ERR_TYPE;
    node->i32 = (int32_t)value;
    if (node->is_setting && node->sg_i32) node->sg_i32[sg_idx(node)] = node->i32;
  }
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

int iec_node_get_int64(const IecNode *node, int64_t *value) {
  if (!node || !value || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) return IEC_ERR_TYPE;
  if (node->bit_len == 64) {
    if (node->sub_on) *value = node->sub_i64;
    else if (node->is_setting && node->sg_i64) *value = node->sg_i64[sg_idx(node)];
    else if (node->is_setting) *value = node->i64;
    else *value = node->i64;
  } else if (node->bit_len == 128) {
    const uint8_t *src = node->sub_on ? node->sub_i128 : node->i128;
    if (iec_i128_to_i64(src, value) != 0) return IEC_ERR_TYPE;
  } else {
    *value = effective_i32(node);
  }
  return IEC_OK;
}

int iec_node_set_int128(IecNode *node, const uint8_t be[16]) {
  int64_t v64 = 0;
  if (!node || !be || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) return IEC_ERR_TYPE;
  if (node->bit_len != 128) return IEC_ERR_TYPE;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  memcpy(node->i128, be, 16);
  if (iec_i128_to_i64(be, &v64) == 0) {
    node->i64 = v64;
    node->i32 = (int32_t)v64;
  }
  if (node->is_setting && node->sg_i128) memcpy(node->sg_i128[sg_idx(node)], be, 16);
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

int iec_node_get_int128(const IecNode *node, uint8_t be[16]) {
  if (!node || !be || (node->kind != IEC_KIND_INT && node->kind != IEC_KIND_ENUM)) return IEC_ERR_TYPE;
  if (node->bit_len != 128) return IEC_ERR_TYPE;
  if (node->sub_on) memcpy(be, node->sub_i128, 16);
  else if (node->is_setting && node->sg_i128) memcpy(be, node->sg_i128[sg_idx(node)], 16);
  else if (node->is_setting) memcpy(be, node->i128, 16);
  else memcpy(be, node->i128, 16);
  return IEC_OK;
}

/* 写无符号整数。定值进当前激活组。 */
int iec_node_set_uint(IecNode *node, uint32_t value) {
  if (!node || node->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (!iec_uint_fits(value, node->bit_len)) return IEC_ERR_TYPE;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  node->u32 = value;
  if (node->bit_len == 64) node->u64 = value;
  if (node->bit_len == 128) iec_u128_from_u64(node->u128, value);
  if (node->is_setting && node->sg_u32) node->sg_u32[sg_idx(node)] = value;
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

int iec_node_get_uint(const IecNode *node, uint32_t *value) {
  if (!node || !value || node->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (node->bit_len == 64) {
    uint64_t v = node->sub_on ? node->sub_u64 : node->u64;
    if (v > 0xffffffffu) return IEC_ERR_TYPE;
    *value = (uint32_t)v;
    return IEC_OK;
  }
  if (node->bit_len == 128) {
    uint64_t v = 0;
    const uint8_t *src = node->sub_on ? node->sub_u128 : node->u128;
    if (iec_u128_to_u64(src, &v) != 0 || v > 0xffffffffu) return IEC_ERR_TYPE;
    *value = (uint32_t)v;
    return IEC_OK;
  }
  if (node->sub_on) *value = node->sub_u32;
  else if (node->is_setting && node->sg_u32) *value = node->sg_u32[sg_idx(node)];
  else *value = node->u32;
  return IEC_OK;
}

int iec_node_set_uint64(IecNode *node, uint64_t value) {
  if (!node || node->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  if (node->bit_len == 64) {
    node->u64 = value;
    node->u32 = (uint32_t)value;
    if (node->is_setting && node->sg_u64) node->sg_u64[sg_idx(node)] = value;
  } else if (node->bit_len == 128) {
    iec_u128_from_u64(node->u128, value);
    node->u64 = value;
    node->u32 = (uint32_t)value;
  } else {
    if (!iec_uint_fits(value, node->bit_len)) return IEC_ERR_TYPE;
    node->u32 = (uint32_t)value;
    if (node->is_setting && node->sg_u32) node->sg_u32[sg_idx(node)] = node->u32;
  }
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

int iec_node_get_uint64(const IecNode *node, uint64_t *value) {
  if (!node || !value || node->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (node->bit_len == 64) {
    if (node->sub_on) *value = node->sub_u64;
    else if (node->is_setting && node->sg_u64) *value = node->sg_u64[sg_idx(node)];
    else *value = node->u64; /* 过程值和当前定值组都读 u64 */
  } else if (node->bit_len == 128) {
    const uint8_t *src = node->sub_on ? node->sub_u128 : node->u128;
    if (iec_u128_to_u64(src, value) != 0) return IEC_ERR_TYPE;
  } else if (node->sub_on) {
    *value = node->sub_u32;
  } else if (node->is_setting && node->sg_u32) {
    *value = node->sg_u32[sg_idx(node)];
  } else {
    *value = node->u32;
  }
  return IEC_OK;
}

int iec_node_set_uint128(IecNode *node, const uint8_t be[16]) {
  uint64_t v64 = 0;
  if (!node || !be || node->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (node->bit_len != 128) return IEC_ERR_TYPE;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  memcpy(node->u128, be, 16);
  if (iec_u128_to_u64(be, &v64) == 0) {
    node->u64 = v64;
    node->u32 = (uint32_t)v64;
  }
  if (node->is_setting && node->sg_u128) memcpy(node->sg_u128[sg_idx(node)], be, 16);
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

int iec_node_get_uint128(const IecNode *node, uint8_t be[16]) {
  if (!node || !be || node->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (node->bit_len != 128) return IEC_ERR_TYPE;
  if (node->sub_on) memcpy(be, node->sub_u128, 16);
  else if (node->is_setting && node->sg_u128) memcpy(be, node->sg_u128[sg_idx(node)], 16);
  else if (node->is_setting) memcpy(be, node->u128, 16);
  else memcpy(be, node->u128, 16);
  return IEC_OK;
}

/* 写浮点并通知变化。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_set_float(IecNode *node, float value) {
  if (!node || node->kind != IEC_KIND_FLOAT) return IEC_ERR_TYPE;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  node->f = value;
  if (node->is_setting && node->sg_f) node->sg_f[sg_idx(node)] = value;
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

/* 读浮点。
   node 数据节点；value 写入值或读出地址。 */
int iec_node_get_float(const IecNode *node, float *value) {
  if (!node || !value || node->kind != IEC_KIND_FLOAT) return IEC_ERR_TYPE;
  *value = effective_f(node);
  return IEC_OK;
}

int iec_node_set_double(IecNode *node, double value) {
  if (!node || node->kind != IEC_KIND_FLOAT) return IEC_ERR_TYPE;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  node->d = value;
  node->f = (float)value;
  if (node->bit_len != 64) node->bit_len = 64;
  if (node->is_setting && node->sg_d) node->sg_d[sg_idx(node)] = value;
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

int iec_node_get_double(const IecNode *node, double *value) {
  if (!node || !value || node->kind != IEC_KIND_FLOAT) return IEC_ERR_TYPE;
  if (node->bit_len == 64) {
    if (node->sub_on) *value = node->sub_d;
    else if (node->is_setting && node->sg_d) *value = node->sg_d[sg_idx(node)];
    else if (node->is_setting) *value = node->d;
    else *value = node->d;
  } else {
    *value = (double)effective_f(node);
  }
  return IEC_OK;
}

/* 写位串并通知变化。
   node 数据节点；bits 位串；bit_len 位数。 */
int iec_node_set_bitstr(IecNode *node, uint32_t bits, int bit_len) {
  uint8_t raw[4];
  int rc;
  if (!node || node->kind != IEC_KIND_BITSTR) return IEC_ERR_TYPE;
  if (bit_len < 1 || bit_len > 32) return IEC_ERR_TYPE;
  /* SCL 已给出宽度时不许改（Tcmd/Check/Dbpos 为 2，品质为 13）。 */
  if (node->bit_len && bit_len != (int)node->bit_len) return IEC_ERR_TYPE;
  iec_bits_from_u32(raw, bits, bit_len);
  rc = iec_node_put_bits(node, raw, bit_len);
  if (rc != IEC_OK) return rc;
  iec_stamp(node);
  iec_node_note_change(node->owner, node,
                       (node->name && strcmp(node->name, "q") == 0) ? IEC_TRG_QCHG : IEC_TRG_DCHG);
  return IEC_OK;
}

/* 写任意长度位串。bytes 的 bit0 在第一字节最高位。最长 8192 位。
   node 数据节点；bytes 位内容；bit_len 位数。 */
int iec_node_set_bitstr_bytes(IecNode *node, const uint8_t *bytes, int bit_len) {
  int rc;
  if (!node || node->kind != IEC_KIND_BITSTR) return IEC_ERR_TYPE;
  if (bit_len < 1 || bit_len > IEC_BITSTR_MAX) return IEC_ERR_TYPE;
  if (!bytes) return IEC_ERR_ARG;
  if (node->bit_len && bit_len != (int)node->bit_len) return IEC_ERR_TYPE;
  rc = iec_node_put_bits(node, bytes, bit_len);
  if (rc != IEC_OK) return rc;
  iec_stamp(node);
  iec_node_note_change(node->owner, node,
                       (node->name && strcmp(node->name, "q") == 0) ? IEC_TRG_QCHG : IEC_TRG_DCHG);
  return IEC_OK;
}

/* 读位串和位数。
   node 数据节点；bits 位串；bit_len 位数。 */
int iec_node_get_bitstr(const IecNode *node, uint32_t *bits, int *bit_len) {
  const uint8_t *src;
  int bl = 0;
  if (!node || node->kind != IEC_KIND_BITSTR) return IEC_ERR_TYPE;
  src = iec_node_bit_src(node, &bl);
  if (bits) {
    if (src) *bits = iec_bits_to_u32(src, bl);
    else if (node->sub_on) *bits = node->sub_bits;
    else if (node->is_setting && node->sg_bits) *bits = node->sg_bits[sg_idx(node)];
    else *bits = node->bits;
  }
  if (bit_len) *bit_len = bl;
  return IEC_OK;
}

/* 读任意长度位串。dst/cap 装字节；bit_len 写出位数。dst 可空，只问位数。
   node 叶子；dst/cap 调用方缓冲；bit_len 位数。 */
int iec_node_get_bitstr_bytes(const IecNode *node, uint8_t *dst, size_t cap, int *bit_len) {
  const uint8_t *src;
  int bl = 0;
  int nb;
  uint8_t tmp[4];
  if (!node || node->kind != IEC_KIND_BITSTR) return IEC_ERR_TYPE;
  src = iec_node_bit_src(node, &bl);
  if (bit_len) *bit_len = bl;
  nb = iec_bit_nbytes(bl > 0 ? bl : 0);
  if (!dst) return IEC_OK;
  if (nb < 1) return IEC_OK;
  if ((size_t)nb > cap) return IEC_ERR_ARG;
  if (src) memcpy(dst, src, (size_t)nb);
  else {
    uint32_t bits = 0;
    iec_node_get_bitstr(node, &bits, NULL);
    iec_bits_from_u32(tmp, bits, bl > 32 ? 32 : bl);
    memcpy(dst, tmp, (size_t)nb > 4 ? 4 : (size_t)nb);
    if (nb > 4) memset(dst + 4, 0, (size_t)nb - 4);
  }
  return IEC_OK;
}

/* 把可见字符串复制进模型 arena，随模型释放。
   node 数据节点；text 可见字符串。 */
int iec_node_set_vis(IecNode *node, const char *text) {
  char *copy;
  size_t n;
  if (!node || (node->kind != IEC_KIND_VIS && node->kind != IEC_KIND_UTF8)) return IEC_ERR_TYPE;
  n = text ? strlen(text) : 0;
  if ((int)n > iec_vis_cap(node)) return IEC_ERR_TYPE;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  if (!node->owner) {
    node->vis = (char *)(text ? text : "");
    if (node->is_setting && node->sg_vis) node->sg_vis[sg_idx(node)] = node->vis;
    return IEC_OK;
  }
  copy = iec_arena_str(node->owner, text ? text : "");
  if (!copy) return IEC_ERR_NOMEM;
  node->vis = copy;
  if (node->is_setting && node->sg_vis) node->sg_vis[sg_idx(node)] = node->vis;
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

/* 返回可见字符串指针。
   node 数据节点。 */
const char *iec_node_vis(const IecNode *node) {
  if (!node || (node->kind != IEC_KIND_VIS && node->kind != IEC_KIND_UTF8)) return NULL;
  return effective_vis(node);
}

/* 只写 Unicode255 叶子。 */
int iec_node_set_utf8(IecNode *node, const char *text) {
  if (!node || node->kind != IEC_KIND_UTF8) return IEC_ERR_TYPE;
  return iec_node_set_vis(node, text);
}

/* 读 Unicode255 到调用方缓冲。 */
int iec_node_get_utf8(const IecNode *node, char *dst, size_t cap) {
  const char *s;
  if (!node || node->kind != IEC_KIND_UTF8 || !dst || cap == 0) return IEC_ERR_TYPE;
  s = effective_vis(node);
  if (!s) s = "";
  if (strlen(s) >= cap) return IEC_ERR_ARG;
  memcpy(dst, s, strlen(s) + 1);
  return IEC_OK;
}

/* 写八位组。缓冲从模型 arena 分配，模型销毁时释放。
   node 叶子；data/n 内容。 */
int iec_node_set_octet(IecNode *node, const uint8_t *data, size_t n) {
  int max;
  if (!node || node->kind != IEC_KIND_OCTET) return IEC_ERR_TYPE;
  if (n && !data) return IEC_ERR_ARG;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  max = iec_oct_cap(node);
  if (max > 0 && n > (size_t)max) return IEC_ERR_TYPE;
  if (n > 65535) n = 65535;
  if (!node->oct || node->oct_len < n) {
    if (!node->owner) return IEC_ERR_STATE;
    node->oct = (uint8_t *)iec_arena_alloc(node->owner, n ? n : 1);
    if (!node->oct) return IEC_ERR_NOMEM;
    node->oct_len = (uint16_t)(n ? n : 1);
  }
  if (n) memcpy(node->oct, data, n);
  if (n < node->oct_len) memset(node->oct + n, 0, node->oct_len - n);
  if (node->is_setting && node->sg_oct && node->sg_oct_len) {
    node->sg_oct[sg_idx(node)] = node->oct;
    node->sg_oct_len[sg_idx(node)] = (uint16_t)n;
  }
  iec_stamp(node);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

/* 读八位组。out_n 写出实际长度，可空。
   node 叶子；dst/cap 调用方缓冲。 */
int iec_node_get_octet(const IecNode *node, uint8_t *dst, size_t cap, size_t *out_n) {
  size_t n;
  const uint8_t *src;
  if (!node || node->kind != IEC_KIND_OCTET) return IEC_ERR_TYPE;
  if (node->sub_on) {
    src = node->sub_oct;
    n = node->sub_oct ? node->sub_oct_len : 0;
  } else if (node->is_setting && node->sg_oct && node->sg_oct_len) {
    int g = sg_idx(node);
    src = node->sg_oct[g];
    n = node->sg_oct_len[g];
  } else {
    src = node->oct;
    n = node->oct ? node->oct_len : 0;
  }
  if (out_n) *out_n = n;
  if (n && dst && src) {
    if (n > cap) n = cap;
    memcpy(dst, src, n);
  }
  return IEC_OK;
}

/* 写 8 字节 UTC。不经过 iec_stamp，避免把刚写入的时间盖掉。
   node 叶子；utc 8 字节。 */
int iec_node_set_utc(IecNode *node, const uint8_t utc[8]) {
  if (!node || (node->kind != IEC_KIND_UTC && node->kind != IEC_KIND_BTIME)) return IEC_ERR_TYPE;
  if (!utc) return IEC_ERR_ARG;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  memcpy(node->utc, utc, 8);
  if (node->is_setting && node->sg_utc) memcpy(node->sg_utc[sg_idx(node)], utc, 8);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

/* 读 8 字节 UTC。
   node 叶子；utc 调用方 8 字节。 */
int iec_node_get_utc(const IecNode *node, uint8_t utc[8]) {
  if (!node || (node->kind != IEC_KIND_UTC && node->kind != IEC_KIND_BTIME) || !utc) return IEC_ERR_TYPE;
  if (node->sub_on) memcpy(utc, node->sub_utc, 8);
  else if (node->is_setting && node->sg_utc) memcpy(utc, node->sg_utc[sg_idx(node)], 8);
  else if (node->is_setting) memcpy(utc, node->utc, 8);
  else memcpy(utc, node->utc, 8);
  return IEC_OK;
}

/* 8 字节 UTC 转 6 字节 BinaryTime。与报告 TimeOfEntry 同一套换算。 */
static void utc_to_btime6(const uint8_t utc[8], uint8_t raw[6]) {
  uint32_t sec = 0;
  uint32_t frac = 0;
  uint32_t days;
  uint32_t ms;
  uint16_t day1984;
  int i;
  for (i = 0; i < 4; i++) sec = (sec << 8) | utc[i];
  for (i = 0; i < 3; i++) frac = (frac << 8) | utc[4 + i];
  days = sec / 86400u;
  ms = (sec % 86400u) * 1000u + (uint32_t)(((uint64_t)frac * 1000ull) / 16777216ull);
  day1984 = days >= 5113u ? (uint16_t)(days - 5113u) : 0;
  raw[0] = (uint8_t)(ms >> 24);
  raw[1] = (uint8_t)(ms >> 16);
  raw[2] = (uint8_t)(ms >> 8);
  raw[3] = (uint8_t)ms;
  raw[4] = (uint8_t)(day1984 >> 8);
  raw[5] = (uint8_t)day1984;
}

/* 写 EntryTime：6 字节 BinaryTime 转成内部 UTC 布局。 */
int iec_node_set_btime(IecNode *node, const uint8_t btime[6]) {
  uint8_t utc[8];
  if (!node || node->kind != IEC_KIND_BTIME) return IEC_ERR_TYPE;
  if (!btime) return IEC_ERR_ARG;
  if (sg_write_ready(node) != IEC_OK) return IEC_ERR_NOMEM;
  iec_btime6_to_utc(btime, 6, utc);
  memcpy(node->utc, utc, 8);
  if (node->is_setting && node->sg_utc) memcpy(node->sg_utc[sg_idx(node)], utc, 8);
  iec_node_note_change(node->owner, node, IEC_TRG_DCHG);
  return IEC_OK;
}

/* 读 EntryTime 为 6 字节 BinaryTime。 */
int iec_node_get_btime(const IecNode *node, uint8_t btime[6]) {
  uint8_t utc[8];
  if (!node || node->kind != IEC_KIND_BTIME || !btime) return IEC_ERR_TYPE;
  if (iec_node_get_utc(node, utc) != IEC_OK) return IEC_ERR_TYPE;
  utc_to_btime6(utc, btime);
  return IEC_OK;
}

/* 写品质，并同步同级 q 位串。
   node 数据节点；quality 13 位品质。 */
int iec_node_set_quality(IecNode *node, uint16_t quality) {
  IecNode *q;
  if (!node) return IEC_ERR_ARG;
  node->quality = quality;
  if (node->kind == IEC_KIND_BITSTR && node->name && strcmp(node->name, "q") == 0) {
    uint8_t raw[2];
    node->bit_len = 0;
    iec_bits_from_u32(raw, quality, 13);
    iec_node_put_bits(node, raw, 13);
    if (node->owner) iec_node_note_change(node->owner, node, IEC_TRG_QCHG);
    return IEC_OK;
  }
  if (!node->parent) return IEC_OK;
  for (q = node->parent->child; q; q = q->next) {
    if (q->name && strcmp(q->name, "q") == 0 && q->kind == IEC_KIND_BITSTR) {
      uint8_t raw[2];
      q->bit_len = 0;
      iec_bits_from_u32(raw, quality, 13);
      iec_node_put_bits(q, raw, 13);
      if (node->owner) iec_node_note_change(node->owner, q, IEC_TRG_QCHG);
    }
  }
  return IEC_OK;
}

/* 节点所属逻辑设备域名。找不到返回 NULL。 */
static const char *node_domain(const IecNode *n) {
  const IecNode *ln;
  int i;
  IecNode *x;
  if (!n || !n->owner) return NULL;
  ln = n;
  while (ln->parent) ln = ln->parent;
  for (i = 0; i < n->owner->nld; i++) {
    for (x = n->owner->lds[i].lns; x; x = x->next) {
      if (x == ln) return n->owner->lds[i].domain;
    }
  }
  return NULL;
}

/* GetDataValues / GOOSE / SV 读 q：同级取代带 SOURCE_SUBSTITUTED；Ed2 试验态带 TEST。
   本地 get_quality / get_bitstr 仍读存盘值，避免 set_qbit 把叠加上去的位写回去。 */
uint16_t iec_q_view(const IecNode *q) {
  const IecNode *s;
  const IecNode *g;
  uint32_t qbits;
  int bl = 0;
  const uint8_t *src;
  if (!q) return 0;
  if (q->sub_on) qbits = q->sub_bits;
  else {
    src = iec_node_bit_src(q, &bl);
    qbits = src ? iec_bits_to_u32(src, bl) : q->bits;
  }
  if (q->parent && !q->sub_on) {
    for (s = q->parent->child; s; s = s->next) {
      if (s == q) continue;
      if (s->sub_on) {
        qbits = (uint32_t)s->sub_q | IEC_Q_SOURCE_SUBSTITUTED;
        break;
      }
      for (g = s->child; g; g = g->next) {
        if (g->sub_on) {
          qbits = (uint32_t)g->sub_q | IEC_Q_SOURCE_SUBSTITUTED;
          s = NULL;
          break;
        }
      }
      if (!s) break;
    }
  }
  if (q->owner && iec_edition_has(iec_model_edition(q->owner), IEC_FEAT_TEST_MODE)) {
    int beh = iec_model_ld_beh(q->owner, node_domain(q));
    if (beh == IEC_BEH_TEST || beh == IEC_BEH_TEST_BLOCKED) qbits |= IEC_Q_TEST;
  }
  return (uint16_t)qbits;
}

/* 读品质。优先同级名为 q 的位串。
   node 数据节点；quality 13 位品质。 */
int iec_node_get_quality(const IecNode *node, uint16_t *quality) {
  const IecNode *q;
  if (!node || !quality) return IEC_ERR_ARG;
  if (node->kind == IEC_KIND_BITSTR && node->name && strcmp(node->name, "q") == 0) {
    *quality = (uint16_t)node->bits;
    return IEC_OK;
  }
  if (node->parent) {
    for (q = node->parent->child; q; q = q->next) {
      if (q->name && strcmp(q->name, "q") == 0 && q->kind == IEC_KIND_BITSTR) {
        *quality = (uint16_t)q->bits;
        return IEC_OK;
      }
    }
  }
  *quality = node->quality;
  return IEC_OK;
}

/* 置或清品质位。mask 如 IEC_Q_TEST；on 非 0 置位。
   node 数据节点；mask 品质掩码；on 非 0 置位。 */
int iec_node_set_qbit(IecNode *node, uint16_t mask, int on) {
  uint16_t q = 0;
  if (iec_node_get_quality(node, &q) != IEC_OK) return IEC_ERR_ARG;
  if (on) q = (uint16_t)(q | mask);
  else q = (uint16_t)(q & (uint16_t)~mask);
  return iec_node_set_quality(node, q);
}

/* 把仿真开关写到 SCL 里名为 Sim 的布尔叶子（不硬编码 LPHD）。 */
static void fill_sim_leaf(IecNode *n, int on) {
  IecNode *c;
  if (!n) return;
  if (n->name && strcmp(n->name, "Sim") == 0) {
    IecNode *s;
    for (s = n->child; s; s = s->next)
      if (s->name && strcmp(s->name, "stVal") == 0 && s->kind == IEC_KIND_BOOL) s->b = on ? 1 : 0;
    if (n->kind == IEC_KIND_BOOL) n->b = on ? 1 : 0;
  }
  for (c = n->child; c; c = c->next) fill_sim_leaf(c, on);
}

/* GOOSE/SV 仿真。enable 非 0 置仿真位。Ed1 只记标志，报文不置位。 */
void iec_model_set_sim(IecModel *model, int enable) {
  int i;
  if (!model) return;
  model->sim = enable ? 1 : 0;
  if (iec_edition_has(model->scl_edition, IEC_FEAT_SIM)) {
    for (i = 0; i < model->nld; i++) {
      IecNode *n;
      for (n = model->lds[i].lns; n; n = n->next) fill_sim_leaf(n, model->sim);
    }
  }
}

/* 当前是否仿真（调用方设置的标志，即使 Ed1 也可读）。 */
int iec_model_sim(const IecModel *model) {
  return model ? model->sim : 0;
}

/* 别的 GOOSE 或采样值控制块是否已经用了这个 APPID。
   skip_gse / skip_sv 为要跳过的下标，没有则 -1。 */
int iec_appid_taken(const IecModel *model, uint16_t appid, int skip_gse, int skip_sv) {
  int i;
  if (!model) return 0;
  for (i = 0; i < model->ngse; i++)
    if (i != skip_gse && model->gses[i].appid == appid) return 1;
  for (i = 0; i < model->nsv; i++)
    if (i != skip_sv && model->svs[i].appid == appid) return 1;
  return 0;
}

/* 别的 GOOSE 或采样值控制块是否已经用了这个目的 MAC。
   skip_gse / skip_sv 为要跳过的下标，没有则 -1。 */
int iec_mac_taken(const IecModel *model, const uint8_t mac[6], int skip_gse, int skip_sv) {
  int i;
  if (!model || !mac) return 0;
  for (i = 0; i < model->ngse; i++)
    if (i != skip_gse && memcmp(model->gses[i].mac, mac, 6) == 0) return 1;
  for (i = 0; i < model->nsv; i++)
    if (i != skip_sv && memcmp(model->svs[i].mac, mac, 6) == 0) return 1;
  return 0;
}

int iec_model_sim_active(const IecModel *model) {
  return model && model->sim && iec_edition_has(model->scl_edition, IEC_FEAT_SIM);
}
/* 推进控制、报告和 GOOSE。采样值不在这里自动发。
   model 模型句柄；now_ms 单调毫秒。 */
void iec_runtime_tick(IecModel *model, uint32_t now_ms) {
  if (!model) return;
  model->now_ms = now_ms;
  iec_control_tick(model, now_ms);
  iec_report_tick(model, now_ms);
  iec_goose_tick(model, now_ms);
  iec_sv_tick(model, now_ms);
  iec_lcb_tick(model, now_ms);
}

/* MMS 关联断开后放开该客户端占用的报告、控制和定值。
   model 模型句柄；client_id 断开的连接号。 */
void iec_model_assoc_lost(IecModel *model, uint32_t client_id) {
  int i;
  if (!model || !client_id) return;
  for (i = 0; i < model->nrcb; i++) {
    IecRcb *r = &model->rcbs[i];
    if (r->owner != client_id) continue;
    if (r->enabled)
      (void)iec_report_enable(model, i, 0, client_id); /* 关联断了停报告 */
    else if (!r->buffered)
      (void)iec_report_reserve(model, i, 0, client_id); /* URCB 只预留未使能也放开 */
  }
  for (i = 0; i < model->nctl; i++) {
    IecCtl *c = &model->ctls[i];
    uint32_t who = 0;
    if (!c->ref) continue;
    if (c->state == 1) who = c->owner;
    else if (c->timed) who = c->pending.client_id;
    else if (c->oper_wait) who = c->oper_cmd.client_id;
    if (who == client_id) (void)iec_control_cancel(model, c->ref, client_id, NULL);
  }
  for (i = 0; i < model->nsv; i++) {
    IecSvCb *s = &model->svs[i];
    if (!s->uni || s->resv_owner != client_id) continue;
    if (s->sv_ena) (void)iec_sv_enable(model, i, 0); /* USVCB 关联断了停发布 */
    (void)iec_sv_reserve(model, i, 0, client_id);
  }
  if (model->sg_resv_owner == client_id) (void)iec_sg_reserve(model, 0, client_id);
  if (model->sg_edit_owner == client_id) {
    model->edit_sg = 0; /* 主站断了编辑组清零 */
    model->sg_edit_owner = 0;
  }
  for (i = 0; i < model->nfrsm; i++) {
    if (model->frsm[i].id && model->frsm[i].owner == client_id) {
      model->frsm[i].id = 0; /* 关联断了关掉该客户端打开的文件 */
      model->frsm[i].owner = 0;
    }
  }
  if (model->obtain_owner == client_id) {
    model->obtain_phase = 0;
    model->obtain_owner = 0;
    free(model->obtain_buf);
    model->obtain_buf = NULL;
    model->obtain_n = 0;
  }
}
