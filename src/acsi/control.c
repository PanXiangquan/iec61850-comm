/* IEC 61850-7-2 控制状态机和定值组。
   选择有超时。执行成功后把 ctlVal 映到 stVal 或双点位置。 */
#include "comm/model.h"

#include <stdio.h>
#include <stddef.h>
#include <string.h>

/* 从 8 字节 UTC 取出秒。
   t。 */
static uint32_t utc_sec(const uint8_t t[8]) { return iec_time_to_unix(t); }

/* 读当前激活定值组里的布尔。
   n 长度或个数。 */
static int setting_value(const IecNode *n) {
  if (n->is_setting && n->owner) {
    int g = iec_sg_index(n, 0);
    return n->sg_bool ? n->sg_bool[g] : n->b;
  }
  return n->b;
}

/* SCL Services 没开 ReadWrite 时装置侧控制失败。没写 Services 时开放。 */
static int ctl_rw_off(const IecModel *model) {
  return !model || !(model->svc & IEC_SVC_RW);
}

/* 按对象引用找控制对象。
   model 模型句柄；ref 对象引用 domain/LN.DO。 */
static IecCtl *find_ctl(IecModel *model, const char *ref) {
  int i;
  if (!model || !ref) return NULL;
  for (i = 0; i < model->nctl; i++)
    if (strcmp(model->ctls[i].ref, ref) == 0) return &model->ctls[i];
  return NULL;
}

/* 记下服务跟踪并回写 add_cause。
   model；ref；svc IEC_TRK_*；rc 返回值；cause；cmd 可空；add_cause 可空。 */
static int trk_ret(IecModel *model, const char *ref, int svc, int rc, int cause, const IecCtlCmd *cmd, int *add_cause) {
  if (add_cause) *add_cause = cause;
  iec_trk_note(model, ref, svc, rc != IEC_OK, cause, cmd);
  return rc;
}

/* 读取 ctlModel 整数值。
   c 本对象。 */
static int model_of(const IecCtl *c) {
  if (!c->ctl_model) return IEC_CTL_STATUS_ONLY;
  return c->ctl_model->i32;
}

/* 设置控制回调，用来接入联锁或应用拒绝。
   model 模型句柄；fn 回调，NULL 取消；user 传给回调的指针。 */
void iec_control_set_handler(IecModel *model, IecCtlFn fn, void *user) {
  if (!model) return;
  model->ctl_fn = fn;
  model->ctl_user = user;
}

/* origin.orCat 须为 0～8；orIdent 最长 64，超出拒绝，不截断。 */
static int origin_ok(const IecCtlCmd *cmd);

/* 是否需要先选择。 */
static int sbo(int cm) {
  return cm == IEC_CTL_SBO_NORMAL || cm == IEC_CTL_SBO_ENHANCED;
}
/* 是否允许直接执行。 */
static int direct(int cm) {
  return cm == IEC_CTL_DIRECT_NORMAL || cm == IEC_CTL_DIRECT_ENHANCED;
}

/* 从对象引用取出域名。
   ref 如 DEMOLD0/CSWI1.Pos；out 输出；cap 容量。 */
static void domain_from_ref(const char *ref, char *out, size_t cap) {
  const char *slash;
  size_t n;
  if (!out || cap == 0) return;
  out[0] = 0;
  if (!ref) return;
  slash = strchr(ref, '/');
  n = slash ? (size_t)(slash - ref) : strlen(ref);
  if (n >= cap) {
    out[0] = 0;
    return;
  }
  memcpy(out, ref, n);
  out[n] = 0;
}

/* Ed2 Beh/Mod：off/blocked 拒绝；test 档必须带 Test；on 档拒绝 Test。
   model；ref；test 非 0 试验命令；cause 可空。挡住返回非 0。 */
static int beh_blocks(IecModel *model, const char *ref, int test, int *cause) {
  char dom[IEC_MMS_DOMAIN_MAX];
  int beh;
  if (!model || !iec_edition_has(iec_model_edition(model), IEC_FEAT_TEST_MODE)) return 0;
  domain_from_ref(ref, dom, sizeof(dom));
  beh = iec_model_ld_beh(model, dom);
  if (beh == IEC_BEH_OFF || beh == IEC_BEH_BLOCKED) {
    if (cause) *cause = IEC_CAUSE_BLOCKED_BY_MODE;
    return 1;
  }
  if ((beh == IEC_BEH_TEST || beh == IEC_BEH_TEST_BLOCKED) && !test) {
    if (cause) *cause = IEC_CAUSE_BLOCKED_BY_MODE;
    return 1;
  }
  if (beh == IEC_BEH_ON && test) {
    if (cause) *cause = IEC_CAUSE_BLOCKED_BY_MODE;
    return 1;
  }
  return 0;
}

/* 就地或 Health=Alarm 挡住远方控制。Loc/Health 各版都有，SCL 没有则放行。 */
static int loc_health_blocks(IecModel *model, const char *ref, int *cause) {
  char dom[IEC_MMS_DOMAIN_MAX];
  if (!model) return 0;
  domain_from_ref(ref, dom, sizeof(dom));
  if (iec_model_ld_loc(model, dom)) {
    if (cause) *cause = IEC_CAUSE_BLOCKED_BY_SWITCHING;
    return 1;
  }
  if (iec_model_ld_health(model, dom) == IEC_HEALTH_ALARM) {
    if (cause) *cause = IEC_CAUSE_BLOCKED_BY_HEALTH;
    return 1;
  }
  return 0;
}

/* 读 DO 上的布尔叶子。没有或不是布尔返回 0。 */
static int do_flag(const IecCtl *c, const char *name) {
  IecNode *n;
  int v = 0;
  if (!c || !c->do_node || !name) return 0;
  n = iec_node_child_named(c->do_node, name);
  if (!n || iec_node_get_bool(n, &v) != IEC_OK) return 0;
  return v ? 1 : 0;
}

/* 7-4：CmdBlk/BlkOpn/BlkCls 是 LN 上的 SPC，读 stVal。控制 DO 下若仍有同名叶子也认。 */
static int ln_blk_on(const IecCtl *c, const char *doname) {
  IecNode *ln;
  IecNode *doo;
  IecNode *st;
  int v = 0;
  if (!c || !c->do_node || !doname) return 0;
  if (do_flag(c, doname)) return 1;
  ln = c->do_node->parent;
  if (!ln) return 0;
  doo = iec_node_child_named(ln, doname);
  if (!doo) return 0;
  st = iec_node_child_named(doo, "stVal");
  if (st && iec_node_get_bool(st, &v) == IEC_OK) return v ? 1 : 0;
  if (iec_node_get_bool(doo, &v) == IEC_OK) return v ? 1 : 0;
  return 0;
}

/* CmdBlk 挡住命令。BlkOpn 挡分，BlkCls 挡合。对象没有这些叶子则放行。
   c；cmd 可空（普通 Select 还没有 ctlVal）；cause。挡住返回非 0。 */
static int blk_blocks(const IecCtl *c, const IecCtlCmd *cmd, int *cause) {
  int open_cmd = 0, close_cmd = 0;
  if (!c) return 0;
  if (ln_blk_on(c, "CmdBlk") || do_flag(c, "blkEna")) {
    if (cause) *cause = IEC_CAUSE_BLOCKED_BY_COMMAND;
    return 1;
  }
  if (!cmd) return 0;
  if (cmd->bool_valid) {
    if (cmd->bool_value)
      close_cmd = 1;
    else
      open_cmd = 1;
  } else if (cmd->dbpos_valid) {
    if (cmd->dbpos == 2)
      close_cmd = 1;
    else if (cmd->dbpos == 1)
      open_cmd = 1;
  }
  if (open_cmd && ln_blk_on(c, "BlkOpn")) {
    if (cause) *cause = IEC_CAUSE_BLOCKED_BY_INTERLOCKING;
    return 1;
  }
  if (close_cmd && ln_blk_on(c, "BlkCls")) {
    if (cause) *cause = IEC_CAUSE_BLOCKED_BY_INTERLOCKING;
    return 1;
  }
  return 0;
}
/* 7-3：对象带 stSeld 时，选择置真，解除选择置假。没有该叶子则跳过。 */
static void sel_mark(IecCtl *c, int on) {
  IecNode *n;
  int cur = 0;
  if (!c || !c->do_node) return;
  n = iec_node_child_named(c->do_node, "stSeld");
  if (!n || n->kind != IEC_KIND_BOOL) return;
  if (iec_node_get_bool(n, &cur) == IEC_OK && cur == (on ? 1 : 0)) return;
  iec_node_set_bool(n, on ? 1 : 0);
}

/* 选择。已被别的客户端选中时返回对象已选。
   model 模型句柄；ref 对象引用 domain/LN.DO；client_id 客户端编号；test 非 0 测试；add_cause 附加原因，可空。 */
int iec_control_select(IecModel *model, const char *ref, uint32_t client_id, int test, int *add_cause) {
  IecCtl *c = find_ctl(model, ref);
  int cm;
  int mode_cause = IEC_CAUSE_NONE;
  if (model && ctl_rw_off(model))
    return trk_ret(model, ref, IEC_TRK_SELECT, IEC_ERR_STATE, IEC_CAUSE_NOT_SUPPORTED, NULL, add_cause);
  if (!c) return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_NOT_FOUND, "select %s", ref ? ref : ""),
                         IEC_CAUSE_NOT_SUPPORTED, NULL, add_cause);
  if (beh_blocks(model, ref, test, &mode_cause))
    return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_REJECT, "beh blocks select %s", ref), mode_cause, NULL,
                   add_cause);
  if (loc_health_blocks(model, ref, &mode_cause))
    return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_REJECT, "loc/health blocks select %s", ref), mode_cause,
                   NULL, add_cause);
  if (blk_blocks(c, NULL, &mode_cause))
    return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_REJECT, "CmdBlk blocks select %s", ref), mode_cause,
                   NULL, add_cause);
  cm = model_of(c);
  if (c->timed || c->oper_wait)
    return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_STATE, "command in execution %s", ref),
                   IEC_CAUSE_COMMAND_IN_EXECUTION, NULL, add_cause);
  if (!sbo(cm))
    return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_STATE, "select not SBO %s", ref),
                   IEC_CAUSE_NOT_SUPPORTED, NULL, add_cause);
  if (c->state == 1 && c->owner && c->owner != client_id)
    return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_STATE, "already selected %s owner=%u", ref, c->owner),
                   IEC_CAUSE_OBJECT_ALREADY_SELECTED, NULL, add_cause);
  c->state = 1;
  c->owner = client_id ? client_id : 1;
  c->deadline = model->now_ms + (uint32_t)c->sbo_ms;
  if (c->deadline == model->now_ms) c->deadline += (uint32_t)c->sbo_ms;
  c->sel_val_set = 0;
  c->sel_ctl_num = 0;
  c->sel_test = 0;
  c->sel_or_cat = 0;
  c->sel_or_len = 0;
  memset(c->sel_or_ident, 0, sizeof(c->sel_or_ident));
  sel_mark(c, 1);
  return trk_ret(model, ref, IEC_TRK_SELECT, IEC_OK, IEC_CAUSE_NONE, NULL, add_cause);
}

/* 把当前选择还原成 LastApplError 用的命令。 */
static void sel_cmd(const IecCtl *c, IecCtlCmd *cmd) {
  memset(cmd, 0, sizeof(*cmd));
  cmd->client_id = c->owner;
  cmd->ctl_num = c->sel_ctl_num;
  cmd->test = c->sel_test;
  cmd->or_cat = c->sel_or_cat;
  cmd->or_len = c->sel_or_len;
  if (c->sel_or_len > 0) memcpy(cmd->or_ident, c->sel_or_ident, (size_t)c->sel_or_len);
  cmd->bool_valid = 1;
  cmd->bool_value = c->sel_bool;
}

/* 清掉选择和 SBOw 记下的参数。有 stSeld 时一并清掉。 */
static void sel_drop(IecCtl *c) {
  sel_mark(c, 0);
  c->state = 0;
  c->owner = 0;
  c->sel_val_set = 0;
  c->sel_ctl_num = 0;
  c->sel_test = 0;
  c->sel_or_cat = 0;
  c->sel_or_len = 0;
  memset(c->sel_or_ident, 0, sizeof(c->sel_or_ident));
}

/* SelectWithValue。SBOw 把 ctlVal 记下，后面 Operate 必须同一值。
   model 模型；ref 如 domain/LN.DO；cmd 含 client_id 和 ctlVal；add_cause 可空。 */
int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause) {
  IecCtl *c;
  int rc;
  if (!cmd) {
    if (add_cause) *add_cause = IEC_CAUSE_NOT_SUPPORTED;
    return IEC_ERR_ARG;
  }
  if (!origin_ok(cmd)) {
    if (add_cause) *add_cause = IEC_CAUSE_NOT_SUPPORTED;
    return IEC_FAIL(IEC_ERR_ARG, "origin %s", ref ? ref : "");
  }
  rc = iec_control_select(model, ref, cmd->client_id, cmd->test, add_cause);
  if (rc != IEC_OK) return rc;
  c = find_ctl(model, ref);
  if (!c) return IEC_ERR_NOT_FOUND;
  {
    int blk_cause = IEC_CAUSE_NONE;
    if (blk_blocks(c, cmd, &blk_cause)) {
      sel_drop(c);
      return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_REJECT, "block select %s", ref), blk_cause, cmd,
                     add_cause);
    }
  }
  c->sel_val_set = 1;
  c->sel_bool = cmd->bool_valid ? (cmd->bool_value ? 1 : 0) : 0;
  c->sel_dbpos = cmd->dbpos_valid ? cmd->dbpos : 0;
  c->sel_i32 = cmd->int_valid ? cmd->int_value : 0;
  c->sel_f = cmd->float_valid ? cmd->float_value : 0;
  c->sel_ctl_num = cmd->ctl_num;
  c->sel_test = cmd->test ? 1 : 0;
  c->sel_or_cat = cmd->or_cat;
  c->sel_or_len = cmd->or_len;
  memset(c->sel_or_ident, 0, sizeof(c->sel_or_ident));
  if (c->sel_or_len) memcpy(c->sel_or_ident, cmd->or_ident, (size_t)c->sel_or_len);
  return IEC_OK;
}

/* origin.orCat 须为 0～8；orIdent 最长 64，超出拒绝，不截断。
   Check 只能两位；双点 ctlVal 只能 0～3。 */
static int origin_ok(const IecCtlCmd *cmd) {
  if (!cmd) return 0;
  if (cmd->or_cat < 0 || cmd->or_cat > IEC_ORCAT_PROCESS) return 0;
  if (cmd->or_len < 0 || cmd->or_len > 64) return 0;
  if (cmd->check_valid && cmd->check_bits > 3u) return 0;
  if (cmd->dbpos_valid && (cmd->dbpos < 0 || cmd->dbpos > 3)) return 0;
  return 1;
}

/* 7-2：Operate / TimeActivatedOperate 的控制参数必须和 SBOw 一致。 */
static int sel_match(const IecCtl *c, const IecCtlCmd *cmd) {
  if (!c->sel_val_set) return 1;
  if (cmd->ctl_num != c->sel_ctl_num) return 0;
  if ((cmd->test ? 1 : 0) != c->sel_test) return 0;
  if (cmd->or_cat != c->sel_or_cat) return 0;
  if (cmd->or_len != c->sel_or_len) return 0;
  if (c->sel_or_len && memcmp(cmd->or_ident, c->sel_or_ident, (size_t)c->sel_or_len) != 0) return 0;
  if (cmd->bool_valid) return (cmd->bool_value ? 1 : 0) == c->sel_bool;
  if (cmd->dbpos_valid) return cmd->dbpos == c->sel_dbpos;
  if (cmd->int_valid) return cmd->int_value == c->sel_i32;
  if (cmd->float_valid) return cmd->float_value == c->sel_f;
  return 1;
}

/* Cancel 必须带上与挂起命令相同的 ctlVal、ctlNum、Test、origin。 */
static int cmd_same(const IecCtlCmd *a, const IecCtlCmd *b) {
  if (!a || !b) return 0;
  if (a->ctl_num != b->ctl_num) return 0;
  if ((a->test ? 1 : 0) != (b->test ? 1 : 0)) return 0;
  if (a->or_cat != b->or_cat) return 0;
  if (a->or_len != b->or_len) return 0;
  if (a->or_len && memcmp(a->or_ident, b->or_ident, (size_t)a->or_len) != 0) return 0;
  if (a->bool_valid || b->bool_valid) return a->bool_valid && b->bool_valid && ((a->bool_value ? 1 : 0) == (b->bool_value ? 1 : 0));
  if (a->dbpos_valid || b->dbpos_valid) return a->dbpos_valid && b->dbpos_valid && a->dbpos == b->dbpos;
  if (a->int_valid || b->int_valid) return a->int_valid && b->int_valid && a->int_value == b->int_value;
  if (a->float_valid || b->float_valid) return a->float_valid && b->float_valid && a->float_value == b->float_value;
  return 1;
}

static void apply_status(IecCtl *c, const IecCtlCmd *cmd);

/* 读叶子上的无符号毫秒或次数。 */
static uint32_t node_u32(const IecNode *n) {
  if (!n) return 0;
  if (n->kind == IEC_KIND_UINT) return n->u32;
  if (n->kind == IEC_KIND_INT || n->kind == IEC_KIND_ENUM) return n->i32 > 0 ? (uint32_t)n->i32 : 0;
  return 0;
}

/* pulseConfig.cmdQual=0 且 onDur>0 时按脉冲输出。 */
static int pulse_wanted(const IecCtl *c, uint32_t *on, uint32_t *off, uint32_t *npls) {
  IecNode *pc, *q;
  int qual = 1;
  if (!c || !c->do_node) return 0;
  pc = iec_node_child_named(c->do_node, "pulseConfig");
  if (!pc) return 0;
  q = iec_node_child_named(pc, "cmdQual");
  if (q) {
    if (q->kind == IEC_KIND_UINT) qual = (int)q->u32;
    else qual = q->i32;
  }
  if (qual != 0) return 0; /* 1 = persistent */
  *on = node_u32(iec_node_child_named(pc, "onDur"));
  *off = node_u32(iec_node_child_named(pc, "offDur"));
  *npls = node_u32(iec_node_child_named(pc, "numPls"));
  if (*npls < 1) *npls = 1;
  return *on > 0;
}

/* 脉冲结束时把过程值拉回分/假。 */
static void pulse_off_status(IecCtl *c) {
  IecCtlCmd off;
  if (!c) return;
  memset(&off, 0, sizeof(off));
  if (c->pulse_bool_ok) {
    off.bool_valid = 1;
    off.bool_value = 0;
  }
  if (c->pulse_dbpos_ok) {
    off.dbpos_valid = 1;
    off.dbpos = 1; /* 双点分 */
  }
  apply_status(c, &off);
}

/* 过程值是否已经跟上这次 ctlVal。没有 stVal 或测试命令当作已经跟上。 */
static int status_follows(const IecCtl *c, const IecCtlCmd *cmd) {
  const IecNode *st;
  if (!c || !cmd || cmd->test || !c->st_val) return 1;
  st = c->st_val;
  if (st->kind == IEC_KIND_BOOL && cmd->bool_valid) return (st->b ? 1 : 0) == (cmd->bool_value ? 1 : 0);
  if (st->kind == IEC_KIND_BITSTR && cmd->bool_valid) {
    int bl = 0;
    const uint8_t *src = iec_node_bit_src(st, &bl);
    uint32_t bits = src ? iec_bits_to_u32(src, bl) : 0;
    return bits == (cmd->bool_value ? 2u : 1u);
  }
  if (st->kind == IEC_KIND_BITSTR && cmd->dbpos_valid) {
    int bl = 0;
    const uint8_t *src = iec_node_bit_src(st, &bl);
    uint32_t bits = src ? iec_bits_to_u32(src, bl) : 0;
    return bits == (uint32_t)cmd->dbpos;
  }
  if ((st->kind == IEC_KIND_INT || st->kind == IEC_KIND_ENUM) && cmd->int_valid) return st->i32 == cmd->int_value;
  if (st->kind == IEC_KIND_FLOAT && cmd->float_valid) return st->f == cmd->float_value;
  /* 有过程值、命令也带了 ctlVal，但对不上类型时还不算跟上。 */
  if (cmd->bool_valid || cmd->dbpos_valid || cmd->int_valid || cmd->float_valid) return 0;
  return 1;
}

/* 执行成功后把 ctlVal 映射到 stVal。测试标志不改状态。
   c 本对象；cmd 控制命令。 */
static void apply_status(IecCtl *c, const IecCtlCmd *cmd) {
  if (!c->st_val || !cmd || cmd->test) return;
  if (c->st_val->kind == IEC_KIND_BOOL && cmd->bool_valid) c->st_val->b = cmd->bool_value ? 1 : 0;
  if (c->st_val->kind == IEC_KIND_BITSTR && cmd->bool_valid) {
    uint8_t raw[1];
    iec_bits_from_u32(raw, cmd->bool_value ? 2u : 1u, 2);
    if (!c->st_val->bit_len) c->st_val->bit_len = 2;
    iec_node_put_bits(c->st_val, raw, 2);
  }
  if (c->st_val->kind == IEC_KIND_BITSTR && cmd->dbpos_valid) {
    uint8_t raw[1];
    iec_bits_from_u32(raw, (uint32_t)cmd->dbpos, 2);
    if (!c->st_val->bit_len) c->st_val->bit_len = 2;
    iec_node_put_bits(c->st_val, raw, 2);
  }
  if ((c->st_val->kind == IEC_KIND_INT || c->st_val->kind == IEC_KIND_ENUM) && cmd->int_valid)
    c->st_val->i32 = cmd->int_value;
  if (c->st_val->kind == IEC_KIND_FLOAT && cmd->float_valid) c->st_val->f = cmd->float_value;
  if (c->st_val->owner) iec_node_note_change(c->st_val->owner, c->st_val, IEC_TRG_DCHG);
}

/* 7-2：过程值已经等于这次 ctlVal 时拒绝，附加原因 Position-reached。 */
static int pos_reached(const IecCtl *c, const IecCtlCmd *cmd) {
  IecCtlCmd local;
  if (!c || !cmd || !c->st_val) return 0;
  if (!cmd->bool_valid && !cmd->dbpos_valid && !cmd->int_valid && !cmd->float_valid) return 0;
  local = *cmd;
  local.test = 0; /* Test 命令也要看当前位置 */
  return status_follows(c, &local);
}

/* 执行。选择控制必须是同一客户端且未超时。
   model 模型句柄；ref 对象引用 domain/LN.DO；cmd 控制命令；add_cause 附加原因，可空。 */
int iec_control_operate(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause) {
  IecCtl *c = find_ctl(model, ref);
  int cm;
  int cause = IEC_CAUSE_NONE;
  if (model && ctl_rw_off(model))
    return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_ERR_STATE, IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
  if (!c || !cmd) {
    return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_NOT_FOUND, "operate %s", ref ? ref : ""),
                   IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
  }
  if (!origin_ok(cmd))
    return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_ARG, "origin %s", ref), IEC_CAUSE_NOT_SUPPORTED, cmd,
                   add_cause);
  cm = model_of(c);
  if (beh_blocks(model, ref, cmd->test, &cause))
    return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_REJECT, "beh blocks operate %s", ref), cause, cmd,
                   add_cause);
  if (loc_health_blocks(model, ref, &cause))
    return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_REJECT, "loc/health blocks operate %s", ref), cause,
                   cmd, add_cause);
  if (blk_blocks(c, cmd, &cause))
    return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_REJECT, "block operate %s", ref), cause, cmd,
                   add_cause);
  if (cm == IEC_CTL_STATUS_ONLY)
    return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_STATE, "status-only %s", ref), IEC_CAUSE_NOT_SUPPORTED,
                   cmd, add_cause);
  if (c->timed || c->oper_wait)
    return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_STATE, "command in execution %s", ref),
                   IEC_CAUSE_COMMAND_IN_EXECUTION, cmd, add_cause);
  if (sbo(cm)) {
    if (c->state != 1 || c->owner != cmd->client_id)
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_STATE, "not selected %s", ref),
                     IEC_CAUSE_OBJECT_NOT_SELECTED, cmd, add_cause);
    if (model->now_ms && c->deadline && model->now_ms > c->deadline) {
      sel_drop(c);
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_TIMEOUT, "sbo timeout %s", ref),
                     IEC_CAUSE_TIME_LIMIT_OVER, cmd, add_cause);
    }
    /* 7-2 SelectWithValue：Operate 的 ctlVal 必须和 SBOw 一致。 */
    if (!sel_match(c, cmd))
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_STATE, "select value mismatch %s", ref),
                     IEC_CAUSE_INCONSISTENT_PARAMETERS, cmd, add_cause);
  } else if (!direct(cm))
    return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_ERR_STATE, IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
  if (!cmd->test && pos_reached(c, cmd))
    return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_REJECT, "position reached %s", ref),
                   IEC_CAUSE_POSITION_REACHED, cmd, add_cause);
  if (cmd->oper_tm_valid) {
    uint8_t now[8];
    if (model->svc_seen && !(model->svc & IEC_SVC_TIMER))
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_STATE, "no TimerActivatedControl %s", ref),
                     IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
    iec_time_now(now);
    if (utc_sec(cmd->oper_tm) > utc_sec(now)) { /* 执行时间还没到：先挂起，tick 里再真正操作 */
      c->timed = 1;
      c->pending = *cmd;
      c->pending.ref = c->ref;
      return trk_ret(model, ref, IEC_TRK_TIME_OPERATE, IEC_OK, IEC_CAUSE_NONE, cmd, add_cause);
    }
  }
  if (model->ctl_fn) {
    IecCtlCmd local = *cmd;
    local.ref = c->ref;
    if (model->ctl_fn(model->ctl_user, &local, &cause) != 0)
      return trk_ret(model, ref, IEC_TRK_OPERATE,
                     IEC_FAIL(IEC_ERR_REJECT, "handler rejected %s cause=%d", ref, cause),
                     cause ? cause : IEC_CAUSE_BLOCKED_BY_PROCESS, cmd, add_cause);
  }
  /* 增强安全写了 operTimeout：过程值等过程写回，不立刻改 stVal。 */
  if (!((cm == IEC_CTL_DIRECT_ENHANCED || cm == IEC_CTL_SBO_ENHANCED) && c->oper_ms > 0 && !cmd->test))
    apply_status(c, cmd);
  {
    uint32_t on = 0, off = 0, npls = 0;
    uint32_t now = model->now_ms ? model->now_ms : iec_mono_ms();
    c->pulse_until = 0;
    c->pulse_left = 0;
    if (!cmd->test && pulse_wanted(c, &on, &off, &npls)) {
      c->pulse_on = on;
      c->pulse_off = off;
      c->pulse_left = npls;
      c->pulse_phase = 1;
      c->pulse_bool_ok = cmd->bool_valid;
      c->pulse_bool = cmd->bool_value ? 1 : 0;
      c->pulse_dbpos_ok = cmd->dbpos_valid;
      c->pulse_dbpos = cmd->dbpos;
      c->pulse_until = now + on;
      if (c->pulse_until == now) c->pulse_until += on;
      if (!(c->oper_ms > 0)) apply_status(c, cmd); /* 没写 operTimeout 时脉冲立刻落到过程值 */
    }
  }
  if (sbo(cm) && c->sbo_many) {
    /* operate-many：执行后仍保持选择，并按 sboTimeout 重新计时。 */
    c->deadline = model->now_ms + (uint32_t)c->sbo_ms;
    if (c->deadline == model->now_ms) c->deadline += (uint32_t)c->sbo_ms;
  } else {
    sel_drop(c);
  }
  if ((cm == IEC_CTL_DIRECT_ENHANCED || cm == IEC_CTL_SBO_ENHANCED) && c->oper_ms > 0 && !status_follows(c, cmd)) {
    uint32_t now = model->now_ms ? model->now_ms : iec_mono_ms();
    c->oper_wait = 1;
    c->oper_cmd = *cmd;
    c->oper_cmd.ref = c->ref;
    c->oper_until = now + (uint32_t)c->oper_ms;
    if (c->oper_until == now) c->oper_until += (uint32_t)c->oper_ms;
  } else
    c->oper_wait = 0;
  return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_OK, IEC_CAUSE_NONE, cmd, add_cause);
}

/* 带完整控制参数的取消。SBOw 或挂起的 Operate 之后参数必须一致。
   model 模型句柄；ref 对象引用 domain/LN.DO；cmd 完整 Cancel 参数；add_cause 附加原因，可空。 */
int iec_control_cancel_cmd(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause) {
  uint32_t client_id = cmd && cmd->client_id ? cmd->client_id : 0;
  IecCtl *c = find_ctl(model, ref);
  IecCtlCmd aborted;
  int abort_op = 0;
  if (!cmd) return IEC_ERR_ARG;
  if (model && ctl_rw_off(model))
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
  if (!origin_ok(cmd))
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_FAIL(IEC_ERR_ARG, "origin %s", ref ? ref : ""),
                   IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
  if (!c) return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_NOT_FOUND, IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
  if (c->state == 1 && c->owner != client_id)
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, cmd, add_cause);
  if (c->timed && c->pending.client_id && c->pending.client_id != client_id)
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, cmd, add_cause);
  if (c->oper_wait && c->oper_cmd.client_id && c->oper_cmd.client_id != client_id)
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, cmd, add_cause);
  if (c->sel_val_set && !sel_match(c, cmd))
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_FAIL(IEC_ERR_STATE, "cancel mismatch %s", ref),
                   IEC_CAUSE_INCONSISTENT_PARAMETERS, cmd, add_cause);
  if (c->timed && !cmd_same(&c->pending, cmd))
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_FAIL(IEC_ERR_STATE, "cancel timed mismatch %s", ref),
                   IEC_CAUSE_INCONSISTENT_PARAMETERS, cmd, add_cause);
  if (c->oper_wait && !cmd_same(&c->oper_cmd, cmd))
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_FAIL(IEC_ERR_STATE, "cancel wait mismatch %s", ref),
                   IEC_CAUSE_INCONSISTENT_PARAMETERS, cmd, add_cause);
  memset(&aborted, 0, sizeof(aborted));
  if (c->timed) {
    aborted = c->pending;
    aborted.ref = c->ref;
    abort_op = 1;
  } else if (c->oper_wait) {
    aborted = c->oper_cmd;
    aborted.ref = c->ref;
    abort_op = 1;
  }
  sel_drop(c);
  c->timed = 0;
  c->oper_wait = 0;
  if (c->pulse_until) {
    pulse_off_status(c); /* 取消时结束未完成的脉冲 */
    c->pulse_until = 0;
    c->pulse_left = 0;
  }
  if (abort_op) iec_ctl_finish(model, ref, &aborted, IEC_ERR_REJECT, IEC_CAUSE_ABORTION_BY_CANCEL);
  return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_OK, IEC_CAUSE_ABORTION_BY_CANCEL, cmd, add_cause);
}

/* 取消选择。
   model 模型句柄；ref 对象引用 domain/LN.DO；client_id 客户端编号；add_cause 附加原因，可空。 */
int iec_control_cancel(IecModel *model, const char *ref, uint32_t client_id, int *add_cause) {
  IecCtl *c = find_ctl(model, ref);
  IecCtlCmd aborted;
  int abort_op = 0;
  /* 本地 Cancel 不带控制参数，跳过 SBOw / 挂起命令一致性。 */
  if (model && ctl_rw_off(model))
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_NOT_SUPPORTED, NULL, add_cause);
  if (!c) return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_NOT_FOUND, IEC_CAUSE_NOT_SUPPORTED, NULL, add_cause);
  if (c->state == 1 && c->owner != client_id)
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, NULL, add_cause);
  if (c->timed && c->pending.client_id && c->pending.client_id != client_id)
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, NULL, add_cause);
  if (c->oper_wait && c->oper_cmd.client_id && c->oper_cmd.client_id != client_id)
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, NULL, add_cause);
  memset(&aborted, 0, sizeof(aborted));
  if (c->timed) {
    aborted = c->pending;
    aborted.ref = c->ref;
    abort_op = 1;
  } else if (c->oper_wait) {
    aborted = c->oper_cmd;
    aborted.ref = c->ref;
    abort_op = 1;
  }
  sel_drop(c);
  c->timed = 0;
  c->oper_wait = 0;
  if (c->pulse_until) {
    pulse_off_status(c);
    c->pulse_until = 0;
    c->pulse_left = 0;
  }
  if (abort_op) iec_ctl_finish(model, ref, &aborted, IEC_ERR_REJECT, IEC_CAUSE_ABORTION_BY_CANCEL);
  return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_OK, IEC_CAUSE_ABORTION_BY_CANCEL, NULL, add_cause);
}

/* 按引用找可控对象。const 模型也能读选择状态。 */
static const IecCtl *find_ctl_c(const IecModel *model, const char *ref) {
  int i;
  if (!model || !ref) return NULL;
  for (i = 0; i < model->nctl; i++)
    if (model->ctls[i].ref && strcmp(model->ctls[i].ref, ref) == 0) return &model->ctls[i];
  return NULL;
}

/* 选择是否仍有效。过期不改内部状态。 */
static int ctl_live(const IecModel *model, const IecCtl *c) {
  if (!model || !c || c->state != 1) return 0;
  if (model->now_ms && c->deadline && model->now_ms > c->deadline) return 0;
  return 1;
}

/* 可控对象个数。列名字是 GetDirectory。 */
int iec_control_count(const IecModel *model) {
  if (!model || !(model->svc & IEC_SVC_GETDIR)) return 0; /* SCL Services 没开 GetDirectory */
  return model->nctl;
}

/* 第 index 个可控对象引用。 */
int iec_control_ref(const IecModel *model, int index, char *ref, size_t cap) {
  if (ref && cap) ref[0] = 0;
  if (!model || !ref || cap < 2 || index < 0) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETDIR)) return IEC_ERR_STATE; /* SCL Services 没开 GetDirectory */
  if (index >= model->nctl || !model->ctls[index].ref) return IEC_ERR_NOT_FOUND;
  if (strlen(model->ctls[index].ref) >= cap) return IEC_ERR_ARG;
  memcpy(ref, model->ctls[index].ref, strlen(model->ctls[index].ref) + 1);
  return IEC_OK;
}

/* 读选择状态。selected 和 owner 可分别可空，但至少一个要写出。 */
int iec_control_selected(const IecModel *model, const char *ref, int *selected, uint32_t *owner) {
  const IecCtl *c;
  int on;
  if (selected) *selected = 0;
  if (owner) *owner = 0;
  if (!model || !ref) return IEC_ERR_ARG;
  if (ctl_rw_off(model)) return IEC_ERR_STATE; /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) return IEC_ERR_NOT_FOUND;
  on = ctl_live(model, c);
  if (selected) *selected = on;
  if (owner) *owner = on ? c->owner : 0;
  return IEC_OK;
}

/* 选择剩余毫秒。未选或已过期为 0。 */
int iec_control_remain_ms(const IecModel *model, const char *ref) {
  const IecCtl *c;
  if (!model || !ref) return IEC_ERR_ARG;
  if (ctl_rw_off(model)) return IEC_ERR_STATE; /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) return IEC_ERR_NOT_FOUND;
  if (!ctl_live(model, c) || !c->deadline) return 0;
  if (!model->now_ms) return (int)c->deadline;
  if (c->deadline <= model->now_ms) return 0;
  return (int)(c->deadline - model->now_ms);
}

/* TimeActivatedOperate 是否还在等 operTm。 */
int iec_control_timed(const IecModel *model, const char *ref, int *pending) {
  const IecCtl *c;
  if (pending) *pending = 0;
  if (!model || !ref) return IEC_ERR_ARG;
  if (ctl_rw_off(model)) return IEC_ERR_STATE; /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) return IEC_ERR_NOT_FOUND;
  if (pending) *pending = c->timed ? 1 : 0;
  return IEC_OK;
}

/* 读出挂起的 operTm。没有挂起时清零。 */
int iec_control_oper_tm(const IecModel *model, const char *ref, uint8_t oper_tm[8]) {
  const IecCtl *c;
  if (!oper_tm) return IEC_ERR_ARG;
  memset(oper_tm, 0, 8);
  if (!model || !ref) return IEC_ERR_ARG;
  if (ctl_rw_off(model)) return IEC_ERR_STATE; /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) return IEC_ERR_NOT_FOUND;
  if (c->timed) memcpy(oper_tm, c->pending.oper_tm, 8);
  return IEC_OK;
}

/* SetDataValues 改了 CF 控制配置后，重新读超时和 sboClass。
   model 模型句柄；ref 对象引用 domain/LN.DO。 */
void iec_ctl_refresh(IecModel *model, const char *ref) {
  IecCtl *c = find_ctl(model, ref);
  IecNode *to, *sc, *ot;
  if (!c || !c->do_node) return;
  to = iec_node_child_named(c->do_node, "sboTimeout");
  if (to) {
    int ms = to->kind == IEC_KIND_UINT ? (int)to->u32 : to->i32;
    if (ms > 0) c->sbo_ms = ms;
  }
  sc = iec_node_child_named(c->do_node, "sboClass");
  if (sc) {
    int v = sc->kind == IEC_KIND_UINT ? (int)sc->u32 : sc->i32;
    c->sbo_many = v == 1 ? 1 : 0;
  }
  ot = iec_node_child_named(c->do_node, "operTimeout");
  if (ot) {
    int ms = ot->kind == IEC_KIND_UINT ? (int)ot->u32 : ot->i32;
    c->oper_ms = ms > 0 ? ms : 0;
  }
}

/* 读 ctlModel。没有 ctlModel 叶子时按 status-only。 */
int iec_control_model(const IecModel *model, const char *ref, int *ctl_model) {
  const IecCtl *c;
  if (ctl_model) *ctl_model = IEC_CTL_STATUS_ONLY;
  if (!model || !ref || !ctl_model) return IEC_ERR_ARG;
  if (ctl_rw_off(model)) return IEC_ERR_STATE; /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) return IEC_ERR_NOT_FOUND;
  *ctl_model = model_of(c);
  return IEC_OK;
}

/* 距 TimeActivatedOperate 到点还剩多少秒。 */
int iec_control_timed_remain_s(const IecModel *model, const char *ref) {
  const IecCtl *c;
  uint8_t now[8];
  uint32_t due, cur;
  if (!model || !ref) return IEC_ERR_ARG;
  if (ctl_rw_off(model)) return IEC_ERR_STATE; /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) return IEC_ERR_NOT_FOUND;
  if (!c->timed) return 0;
  iec_time_now(now);
  due = utc_sec(c->pending.oper_tm);
  cur = utc_sec(now);
  if (due <= cur) return 0;
  return (int)(due - cur);
}

/* 清除已经超时的选择。
   model 模型句柄；now_ms 单调毫秒。 */
void iec_control_tick(IecModel *model, uint32_t now_ms) {
  int i;
  uint8_t now[8];
  if (!model) return;
  model->now_ms = now_ms;
  iec_time_now(now);
  for (i = 0; i < model->nctl; i++) {
    IecCtl *c = &model->ctls[i];
    if (c->state == 1 && c->deadline && now_ms > c->deadline && !c->timed && !c->oper_wait) {
      IecCtlCmd timedout;
      sel_cmd(c, &timedout);
      sel_drop(c);
      /* 8-1：sboTimeout 到点后给选择者发 LastApplError，附加原因 Time-limit-over。 */
      iec_ctl_finish(model, c->ref, &timedout, IEC_ERR_TIMEOUT, IEC_CAUSE_TIME_LIMIT_OVER);
    }
    if (c->pulse_until && now_ms >= c->pulse_until) {
      if (c->pulse_phase) {
        pulse_off_status(c);
        if (c->pulse_left) c->pulse_left--;
        if (c->pulse_left && c->pulse_off) {
          c->pulse_phase = 0;
          c->pulse_until = now_ms + c->pulse_off;
        } else {
          c->pulse_until = 0;
          c->pulse_left = 0;
        }
      } else {
        IecCtlCmd on;
        memset(&on, 0, sizeof(on));
        on.bool_valid = c->pulse_bool_ok;
        on.bool_value = c->pulse_bool;
        on.dbpos_valid = c->pulse_dbpos_ok;
        on.dbpos = c->pulse_dbpos;
        apply_status(c, &on);
        c->pulse_phase = 1;
        c->pulse_until = now_ms + (c->pulse_on ? c->pulse_on : 1);
      }
    }
    if (c->timed && utc_sec(c->pending.oper_tm) <= utc_sec(now)) {
      IecCtlCmd cmd = c->pending;
      int cause = 0;
      int rc;
      c->timed = 0;
      cmd.oper_tm_valid = 0;
      rc = iec_control_operate(model, c->ref, &cmd, &cause);
      iec_ctl_finish(model, c->ref, &cmd, rc, cause); /* 增强安全到点后才发 CommandTermination */
    }
    if (c->oper_wait) {
      if (status_follows(c, &c->oper_cmd)) {
        c->oper_wait = 0;
        iec_ctl_finish(model, c->ref, &c->oper_cmd, IEC_OK, IEC_CAUSE_NONE);
      } else if (c->oper_until && now_ms > c->oper_until) {
        c->oper_wait = 0;
        iec_ctl_finish(model, c->ref, &c->oper_cmd, IEC_ERR_TIMEOUT, IEC_CAUSE_TIME_LIMIT_OVER);
      }
    }
  }
}

/* 增强安全是否还在等过程值跟上 ctlVal。 */
int iec_control_oper_waiting(const IecModel *model, const char *ref, int *waiting) {
  const IecCtl *c;
  if (waiting) *waiting = 0;
  if (!model || !ref) return IEC_ERR_ARG;
  if (ctl_rw_off(model)) return IEC_ERR_STATE; /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) return IEC_ERR_NOT_FOUND;
  if (waiting) *waiting = c->oper_wait ? 1 : 0;
  return IEC_OK;
}

/* 切换激活定值组。
   model 模型句柄；sg 定值组号，从 1 起。 */
/* 定值组跟踪引用：SettingControl 所在 LD 的 LLN0$SP$SGCB。 */
static void sg_trk(IecModel *model, int svc) {
  char ref[IEC_OBJREF_MAX];
  IecLd *ld = NULL;
  IecNode *ln = NULL;
  if (model && model->sg_seen && model->sg_ld_i >= 0 && model->sg_ld_i < model->nld)
    ld = &model->lds[model->sg_ld_i];
  else if (model && model->nld > 0) ld = &model->lds[0];
  if (ld)
    for (ln = ld->lns; ln; ln = ln->next)
      if (ln->name && strcmp(ln->name, "LLN0") == 0) break;
  if (iec_cb_obj_ref(ld, ln, iec_fc_name(IEC_FC_SP), "SGCB", ref, sizeof(ref)) != 0) return;
  iec_trk_note(model, ref, svc, 0, 0, NULL);
}

int iec_sg_select_active(IecModel *model, int sg) {
  if (!model || sg < 1 || sg > model->num_sg) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SG) || !(model->svc & IEC_SVC_CONFSG)) return IEC_ERR_STATE;
  model->act_sg = sg;
    iec_time_now(model->sg_time); /* 记下切换激活组时刻 LActTm */
  sg_trk(model, IEC_TRK_SG_ACT);
  return IEC_OK;
}

/* 选择编辑组。0 表示不编辑。
   model 模型句柄；sg 定值组号，从 1 起。 */
int iec_sg_select_edit(IecModel *model, int sg) {
  if (!model || sg < 0 || sg > model->num_sg) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SG) || !(model->svc & IEC_SVC_SGEDIT)) return IEC_ERR_STATE;
  /* Ed2.1 起若 SCL 给了 resvTms，选编辑组时按配置秒数预留。 */
  if (sg >= 1 && model->sg_resv_cfg && iec_edition_has(model->scl_edition, IEC_FEAT_SGCB_RESVTMS)) {
    if (model->sg_resv_cfg > 4294967u) return IEC_ERR_STATE; /* 秒数换成毫秒不能溢出 */
    if (iec_sg_reserve(model, (int32_t)model->sg_resv_cfg, 0) != IEC_OK) return IEC_ERR_STATE;
  }
  if (sg == 0 && model->sg_resv_cfg) iec_sg_reserve(model, 0, 0);
  model->edit_sg = sg;
  model->sg_edit_owner = 0; /* 装置侧编辑不记主站，关联断开不抢回来 */
  sg_trk(model, IEC_TRK_SG_EDIT);
  return IEC_OK;
}

/* 查找定值节点。
   model 模型句柄；ref 对象引用 domain/LN.DO。 */
static IecNode *sg_node(IecModel *model, const char *ref) {
  IecNode *n = iec_model_find(model, ref);
  if (!n || !n->is_setting) return NULL;
  return n;
}

/* 编辑组已选，且 Services 开了定值编辑。 */
static int sg_edit_ready(IecModel *model) {
  if (!model || model->edit_sg < 1) return IEC_ERR_STATE;
  if (!(model->svc & IEC_SVC_SG) || !(model->svc & IEC_SVC_SGEDIT)) return IEC_ERR_STATE;
  return IEC_OK;
}

/* 读激活组定值要 SettingGroups 和 ReadWrite。没写 Services 时开放。 */
static int sg_read_off(const IecModel *model) {
  return !model || !(model->svc & IEC_SVC_SG) || !(model->svc & IEC_SVC_RW);
}

/* 写入编辑缓冲。确认之前不进定值组。
   model 模型句柄；ref 对象引用 domain/LN.DO；value 写入值或读出地址。 */
int iec_sg_set_bool(IecModel *model, const char *ref, int value) {
  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_BOOL) return IEC_ERR_TYPE;
  n->se_bool = value ? 1 : 0;
  n->se_valid = 1;
  return IEC_OK;
}

int iec_sg_set_int(IecModel *model, const char *ref, int32_t value) {
  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_INT && n->kind != IEC_KIND_ENUM) return IEC_ERR_TYPE;
  n->se_i32 = value;
  n->se_valid = 1;
  return IEC_OK;
}

int iec_sg_set_float(IecModel *model, const char *ref, float value) {
  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_FLOAT) return IEC_ERR_TYPE;
  n->se_f = value;
  n->se_valid = 1;
  return IEC_OK;
}

int iec_sg_set_vis(IecModel *model, const char *ref, const char *text) {
  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_VIS) return IEC_ERR_TYPE;
  if ((int)strlen(text ? text : "") > iec_vis_cap(n)) return IEC_ERR_TYPE;
  n->se_vis = (char *)iec_arena_str(model, text ? text : "");
  n->se_valid = 1;
  return IEC_OK;
}

int iec_sg_set_uint(IecModel *model, const char *ref, uint32_t value) {
  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  n->se_u32 = value;
  n->se_valid = 1;
  return IEC_OK;
}

/* 写入编辑缓冲的 INT64 定值。宽度不是 64 时须能装进该叶子。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；value 取代值。 */
int iec_sg_set_int64(IecModel *model, const char *ref, int64_t value) {
  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_INT && n->kind != IEC_KIND_ENUM) return IEC_ERR_TYPE;
  if (n->bit_len == 64) {
    n->se_i64 = value;
    n->se_i32 = (int32_t)value;
  } else {
    if (!iec_int_fits(value, n->bit_len)) return IEC_ERR_TYPE;
    n->se_i32 = (int32_t)value;
    n->se_i64 = value;
  }
  n->se_valid = 1;
  return IEC_OK;
}

/* 写入编辑缓冲的 INT64U 定值。宽度不是 64 时须能装进该叶子。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；value 写入值。 */
int iec_sg_set_uint64(IecModel *model, const char *ref, uint64_t value) {
  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (n->bit_len == 64) {
    n->se_u64 = value;
    n->se_u32 = (uint32_t)value;
  } else {
    if (!iec_uint_fits(value, n->bit_len)) return IEC_ERR_TYPE;
    n->se_u32 = (uint32_t)value;
    n->se_u64 = value;
  }
  n->se_valid = 1;
  return IEC_OK;
}

/* 写入编辑缓冲的 FLOAT64 定值。32 位叶子写入 se_f。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；value 写入值。 */
int iec_sg_set_double(IecModel *model, const char *ref, double value) {
  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_FLOAT) return IEC_ERR_TYPE;
  n->se_d = value;
  n->se_f = (float)value;
  n->se_valid = 1;
  return IEC_OK;
}

/* 写入编辑缓冲的 Unicode255 定值。VisibleString 请用 iec_sg_set_vis。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；text UTF-8。 */
int iec_sg_set_utf8(IecModel *model, const char *ref, const char *text) {
  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_UTF8) return IEC_ERR_TYPE;
  if ((int)strlen(text ? text : "") > iec_vis_cap(n)) return IEC_ERR_TYPE;
  n->se_vis = (char *)iec_arena_str(model, text ? text : "");
  n->se_valid = 1;
  return IEC_OK;
}

/* 写入编辑缓冲的 Timestamp / EntryTime 定值。内部 8 字节同 iec_time_from_unix。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；utc 8 字节。 */
int iec_sg_set_utc(IecModel *model, const char *ref, const uint8_t utc[8]) {
  IecNode *n = sg_node(model, ref);
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_UTC && n->kind != IEC_KIND_BTIME) return IEC_ERR_TYPE;
  if (!utc) return IEC_ERR_ARG;
  memcpy(n->se_utc, utc, 8);
  n->se_valid = 1;
  return IEC_OK;
}

/* 写入编辑缓冲的八位组定值。长度不能超过 SCL OctetN。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；data/n 内容。 */
int iec_sg_set_octet(IecModel *model, const char *ref, const uint8_t *data, size_t n) {
  IecNode *nd = sg_node(model, ref);
  uint8_t *copy;
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!nd) return IEC_ERR_NOT_FOUND;
  if (nd->kind != IEC_KIND_OCTET) return IEC_ERR_TYPE;
  if (n && !data) return IEC_ERR_ARG;
  if (nd->oct_len && n > nd->oct_len) return IEC_ERR_TYPE;
  copy = (uint8_t *)iec_arena_alloc(model, n ? n : 1);
  if (!copy) return IEC_ERR_NOMEM;
  if (n) memcpy(copy, data, n);
  nd->se_oct = copy;
  nd->se_oct_len = (uint16_t)n;
  nd->se_valid = 1;
  return IEC_OK;
}

/* 写入编辑缓冲的 INT128 定值。be 为 16 字节大端补码。非 128 位叶子拒绝。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；be 大端补码。 */
int iec_sg_set_int128(IecModel *model, const char *ref, const uint8_t be[16]) {
  IecNode *n = sg_node(model, ref);
  int64_t v64 = 0;
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_INT && n->kind != IEC_KIND_ENUM) return IEC_ERR_TYPE;
  if (n->bit_len != 128) return IEC_ERR_TYPE;
  if (!be) return IEC_ERR_ARG;
  memcpy(n->se_i128, be, 16);
  if (iec_i128_to_i64(be, &v64) == 0) {
    n->se_i64 = v64;
    n->se_i32 = (int32_t)v64;
  }
  n->se_valid = 1;
  return IEC_OK;
}

/* 写入编辑缓冲的 INT128U 定值。be 为 16 字节无符号大端。非 128 位叶子拒绝。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；be 无符号大端。 */
int iec_sg_set_uint128(IecModel *model, const char *ref, const uint8_t be[16]) {
  IecNode *n = sg_node(model, ref);
  uint64_t v64 = 0;
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (n->bit_len != 128) return IEC_ERR_TYPE;
  if (!be) return IEC_ERR_ARG;
  memcpy(n->se_u128, be, 16);
  if (iec_u128_to_u64(be, &v64) == 0) {
    n->se_u64 = v64;
    n->se_u32 = (uint32_t)v64;
  }
  n->se_valid = 1;
  return IEC_OK;
}

/* 写入编辑缓冲的位串定值。bit_len 须与 SCL 宽度一致（Check/Dbpos 为 2）。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；bits 位串；bit_len 位数。 */
int iec_sg_set_bitstr(IecModel *model, const char *ref, uint32_t bits, int bit_len) {
  uint8_t raw[4];
  if (bit_len < 1 || bit_len > 32) return IEC_ERR_TYPE;
  iec_bits_from_u32(raw, bits, bit_len);
  return iec_sg_set_bitstr_bytes(model, ref, raw, bit_len);
}

/* 写入编辑缓冲的任意长度位串定值。bytes 的 bit0 在第一字节最高位。
   model 模型句柄；ref 对象引用 domain/LN.DO.DA；bytes 位内容；bit_len 位数。 */
int iec_sg_set_bitstr_bytes(IecModel *model, const char *ref, const uint8_t *bytes, int bit_len) {
  IecNode *n = sg_node(model, ref);
  int nb;
  uint8_t *p;
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_BITSTR) return IEC_ERR_TYPE;
  if (bit_len < 1 || bit_len > IEC_BITSTR_MAX) return IEC_ERR_TYPE;
  if (!bytes) return IEC_ERR_ARG;
  if (n->bit_len && bit_len != (int)n->bit_len) return IEC_ERR_TYPE;
  nb = iec_bit_nbytes(bit_len);
  p = (uint8_t *)iec_arena_alloc(model, (size_t)nb);
  if (!p) return IEC_ERR_NOMEM;
  memcpy(p, bytes, (size_t)nb);
  n->se_bitb = p;
  n->se_bits = iec_bits_to_u32(p, bit_len);
  if (!n->bit_len) n->bit_len = (uint16_t)bit_len;
  n->se_valid = 1;
  return IEC_OK;
}

/* 把还没确认的编辑值抄进当前编辑组。
   n 长度或个数；g GOOSE 控制块。 */
static void confirm_nodes(IecNode *n, int g) {
  for (; n; n = n->next) {
    if (n->is_setting && n->se_valid && g >= 0 && n->sg_bool && g < n->sg_n) {
      n->sg_bool[g] = n->se_bool;
      n->sg_i32[g] = n->se_i32;
      n->sg_i64[g] = n->se_i64;
      memcpy(n->sg_i128[g], n->se_i128, 16);
      n->sg_u32[g] = n->se_u32;
      n->sg_u64[g] = n->se_u64;
      memcpy(n->sg_u128[g], n->se_u128, 16);
      n->sg_f[g] = n->se_f;
      n->sg_d[g] = n->se_d;
      n->sg_vis[g] = n->se_vis;
      memcpy(n->sg_utc[g], n->se_utc, 8);
      n->sg_oct[g] = n->se_oct;
      n->sg_oct_len[g] = n->se_oct_len;
      n->sg_bits[g] = n->se_bits;
      if (n->sg_bitb) n->sg_bitb[g] = n->se_bitb;
      n->se_valid = 0;
    }
    if (n->child) confirm_nodes(n->child, g);
  }
}

/* 确认编辑组。7-2 的 CnfEdit 只在这一步改组内的值。
   model 模型句柄。 */
int iec_sg_confirm(IecModel *model) {
  int i;
  int g;
  if (sg_edit_ready(model) != IEC_OK) return IEC_ERR_STATE;
  g = model->edit_sg - 1;
  if (g < 0 || g >= model->num_sg) return IEC_ERR_STATE;
  iec_sg_fit_model(model);
  for (i = 0; i < model->nld; i++) confirm_nodes(model->lds[i].lns, g);
  sg_trk(model, IEC_TRK_SG_CNF);
  return IEC_OK;
}

/* 读激活组的值。
   model 模型句柄；ref 对象引用 domain/LN.DO；value 写入值或读出地址。 */
int iec_sg_get_bool(const IecModel *model, const char *ref, int *value) {
  IecNode *n;
  if (!model || !value) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  *value = setting_value(n);
  return IEC_OK;
}

int iec_sg_get_int(const IecModel *model, const char *ref, int32_t *value) {
  IecNode *n;
  int g;
  if (!model || !value) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  g = iec_sg_index(n, 0);
  *value = (n->is_setting && n->sg_i32) ? n->sg_i32[g] : n->i32;
  return IEC_OK;
}

int iec_sg_get_float(const IecModel *model, const char *ref, float *value) {
  IecNode *n;
  int g;
  if (!model || !value) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  g = iec_sg_index(n, 0);
  *value = (n->is_setting && n->sg_f) ? n->sg_f[g] : n->f;
  return IEC_OK;
}

int iec_sg_get_uint(const IecModel *model, const char *ref, uint32_t *value) {
  IecNode *n;
  int g;
  if (!model || !value) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  g = iec_sg_index(n, 0);
  *value = (n->is_setting && n->sg_u32) ? n->sg_u32[g] : n->u32;
  return IEC_OK;
}

int iec_sg_get_int64(const IecModel *model, const char *ref, int64_t *value) {
  IecNode *n;
  int g;
  if (!model || !value) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  g = iec_sg_index(n, 0);
  if (n->bit_len == 64) *value = (n->is_setting && n->sg_i64) ? n->sg_i64[g] : n->i64;
  else *value = (n->is_setting && n->sg_i32) ? n->sg_i32[g] : n->i32;
  return IEC_OK;
}

int iec_sg_get_uint64(const IecModel *model, const char *ref, uint64_t *value) {
  IecNode *n;
  int g;
  if (!model || !value) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  g = iec_sg_index(n, 0);
  if (n->bit_len == 64) *value = (n->is_setting && n->sg_u64) ? n->sg_u64[g] : n->u64;
  else *value = (n->is_setting && n->sg_u32) ? n->sg_u32[g] : n->u32;
  return IEC_OK;
}

int iec_sg_get_double(const IecModel *model, const char *ref, double *value) {
  IecNode *n;
  int g;
  if (!model || !value) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  g = iec_sg_index(n, 0);
  if (n->bit_len == 64) *value = (n->is_setting && n->sg_d) ? n->sg_d[g] : n->d;
  else *value = (n->is_setting && n->sg_f) ? (double)n->sg_f[g] : (double)n->f;
  return IEC_OK;
}

int iec_sg_get_vis(const IecModel *model, const char *ref, char *dst, size_t cap) {
  IecNode *n;
  int g;
  const char *s;
  if (!model || !dst || cap == 0) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  g = iec_sg_index(n, 0);
  s = (n->is_setting && n->sg_vis) ? n->sg_vis[g] : n->vis;
  if (!s) s = "";
  if (iec_copy_str_fit(dst, cap, s) != 0) return IEC_ERR_ARG;
  return IEC_OK;
}

int iec_sg_get_utf8(const IecModel *model, const char *ref, char *dst, size_t cap) {
  IecNode *n;
  int g;
  const char *s;
  if (!model || !dst || cap == 0) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_UTF8) return IEC_ERR_TYPE;
  g = iec_sg_index(n, 0);
  s = (n->is_setting && n->sg_vis) ? n->sg_vis[g] : n->vis;
  if (!s) s = "";
  if (iec_copy_str_fit(dst, cap, s) != 0) return IEC_ERR_ARG;
  return IEC_OK;
}

int iec_sg_get_utc(const IecModel *model, const char *ref, uint8_t utc[8]) {
  IecNode *n;
  int g;
  if (!model || !utc) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_UTC && n->kind != IEC_KIND_BTIME) return IEC_ERR_TYPE;
  g = iec_sg_index(n, 0);
  memcpy(utc, (n->is_setting && n->sg_utc) ? n->sg_utc[g] : n->utc, 8);
  return IEC_OK;
}

int iec_sg_get_int128(const IecModel *model, const char *ref, uint8_t be[16]) {
  IecNode *n;
  int g;
  if (!model || !be) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_INT && n->kind != IEC_KIND_ENUM) return IEC_ERR_TYPE;
  if (n->bit_len != 128) return IEC_ERR_TYPE;
  g = iec_sg_index(n, 0);
  memcpy(be, (n->is_setting && n->sg_i128) ? n->sg_i128[g] : n->i128, 16);
  return IEC_OK;
}

int iec_sg_get_uint128(const IecModel *model, const char *ref, uint8_t be[16]) {
  IecNode *n;
  int g;
  if (!model || !be) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_UINT) return IEC_ERR_TYPE;
  if (n->bit_len != 128) return IEC_ERR_TYPE;
  g = iec_sg_index(n, 0);
  memcpy(be, (n->is_setting && n->sg_u128) ? n->sg_u128[g] : n->u128, 16);
  return IEC_OK;
}

int iec_sg_get_bitstr(const IecModel *model, const char *ref, uint32_t *bits, int *bit_len) {
  IecNode *n;
  int g;
  if (!model || !bits) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_BITSTR) return IEC_ERR_TYPE;
  g = iec_sg_index(n, 0);
  if (n->is_setting && n->sg_bitb && g >= 0 && g < n->sg_n && n->sg_bitb[g])
    *bits = iec_bits_to_u32(n->sg_bitb[g], n->bit_len);
  else *bits = (n->is_setting && n->sg_bits) ? n->sg_bits[g] : n->bits;
  if (bit_len) *bit_len = n->bit_len;
  return IEC_OK;
}

/* 读当前激活组的任意长度位串定值。dst 可空，只问位数。
   model 模型句柄；ref 对象引用；dst/cap 调用方缓冲；bit_len 位数。 */
int iec_sg_get_bitstr_bytes(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, int *bit_len) {
  IecNode *n;
  int g;
  int bl;
  int nb;
  const uint8_t *src = NULL;
  uint8_t tmp[4];
  if (!model) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_BITSTR) return IEC_ERR_TYPE;
  g = iec_sg_index(n, 0);
  bl = (int)n->bit_len;
  if (n->is_setting && n->sg_bitb && g >= 0 && g < n->sg_n) src = n->sg_bitb[g];
  if (!src) src = n->bitb;
  if (bit_len) *bit_len = bl;
  nb = iec_bit_nbytes(bl);
  if (!dst) return IEC_OK;
  if (nb < 1) return IEC_OK;
  if ((size_t)nb > cap) return IEC_ERR_ARG;
  if (src) memcpy(dst, src, (size_t)nb);
  else {
    uint32_t bits = (n->is_setting && n->sg_bits) ? n->sg_bits[g] : n->bits;
    iec_bits_from_u32(tmp, bits, bl > 32 ? 32 : bl);
    memcpy(dst, tmp, (size_t)nb > 4 ? 4 : (size_t)nb);
    if (nb > 4) memset(dst + 4, 0, (size_t)nb - 4);
  }
  return IEC_OK;
}

int iec_sg_get_octet(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, size_t *out_n) {
  IecNode *n;
  int g;
  const uint8_t *src;
  size_t nlen;
  if (!model) return IEC_ERR_ARG;
  if (sg_read_off(model)) return IEC_ERR_STATE; /* SCL Services 没开定值组或 ReadWrite */
  n = iec_model_find((IecModel *)model, ref);
  if (!n) return IEC_ERR_NOT_FOUND;
  if (n->kind != IEC_KIND_OCTET) return IEC_ERR_TYPE;
  g = iec_sg_index(n, 0);
  if (n->is_setting && n->sg_oct && n->sg_oct_len) {
    src = n->sg_oct[g];
    nlen = n->sg_oct_len[g];
  } else {
    src = n->oct;
    nlen = n->oct ? n->oct_len : 0;
  }
  if (out_n) *out_n = nlen;
  if (nlen && dst && src) {
    if (nlen > cap) nlen = cap;
    memcpy(dst, src, nlen);
  }
  return IEC_OK;
}

/* 当前激活组号。 */
int iec_sg_active(const IecModel *model) {
  if (!model || !(model->svc & IEC_SVC_GETCB)) return 0; /* SCL Services 没开 GetCBValues */
  return model->act_sg;
}

/* 当前编辑组号。0 表示没有选择编辑组（EditSG=0）。 */
int iec_sg_edit(const IecModel *model) {
  if (!model || !(model->svc & IEC_SVC_GETCB)) return 0; /* SCL Services 没开 GetCBValues */
  return model->edit_sg;
}

/* 定值组个数 NumOfSG。空模型缺省为 1；装 SCL 后以 SettingControl 为准。 */
int iec_sg_count(const IecModel *model) {
  if (!model || !(model->svc & IEC_SVC_GETCB)) return 0; /* SCL Services 没开 GetCBValues */
  return model->num_sg;
}

/* 最近一次切换激活组的 UTC（SGCB.LActTm）。未切换过则全 0。 */
int iec_sg_last_act(const IecModel *model, uint8_t utc[8]) {
  if (!model || !utc) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETCB)) return IEC_ERR_STATE; /* SCL Services 没开 GetCBValues */
  memcpy(utc, model->sg_time, 8);
  return IEC_OK;
}

/* SGCB.ResvTms 剩余秒。 */
static int32_t sg_resv_left(const IecModel *model) {
  uint32_t now;
  if (!model || !model->sg_resv_until) return 0;
  now = model->now_ms ? model->now_ms : iec_mono_ms();
  if (model->sg_resv_until <= now) return 0;
  return (int32_t)((model->sg_resv_until - now + 999u) / 1000u);
}

/* Ed2.1 起预留定值组控制块。seconds<=0 释放。 */
int iec_sg_reserve(IecModel *model, int32_t seconds, uint32_t client_id) {
  uint32_t now;
  if (!model) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_SG)) return IEC_ERR_STATE; /* SCL Services 没开定值组 */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_SGCB_RESVTMS)) return IEC_ERR_STATE;
  if (seconds <= 0) {
    model->sg_resv_until = 0;
    model->sg_resv_owner = 0;
    return IEC_OK;
  }
  if (seconds > (int32_t)(0xFFFFFFFFu / 1000u)) return IEC_ERR_ARG; /* 秒数换成毫秒不能溢出 */
  now = model->now_ms ? model->now_ms : iec_mono_ms();
  model->now_ms = now;
  model->sg_resv_until = now + (uint32_t)seconds * 1000u;
  model->sg_resv_owner = client_id ? client_id : 1;
  return IEC_OK;
}

/* 读 SGCB.ResvTms 剩余秒。 */
int iec_sg_resv_tms(const IecModel *model) {
  if (!model) return 0;
  if (!(model->svc & IEC_SVC_GETCB)) return 0; /* SCL Services 没开 GetCBValues */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_SGCB_RESVTMS)) return 0;
  return (int)sg_resv_left(model);
}

/* 装置侧读定值组控制块当前各属性。ResvTms 从 Ed2.1 起；CnfEdit 读恒为 0。 */
int iec_sgcb_info(const IecModel *model, IecSgCbInfo *info) {
  if (!model || !info) return IEC_ERR_ARG;
  if (!(model->svc & IEC_SVC_GETCB)) return IEC_ERR_STATE; /* SCL Services 没开 GetCBValues */
  memset(info, 0, sizeof(*info));
  info->num = (uint32_t)model->num_sg;
  info->act = (uint32_t)model->act_sg;
  info->edit = (uint32_t)model->edit_sg;
  memcpy(info->lact_tm, model->sg_time, 8);
  info->cnf_edit = 0;
  if (iec_edition_has(iec_model_edition(model), IEC_FEAT_SGCB_RESVTMS)) info->resv_tms = sg_resv_left(model);
  return IEC_OK;
}

/* 预留 SGCB 的客户端编号。未预留或已到期为 0。 */
int iec_sg_resv_owner(const IecModel *model) {
  if (!model) return 0;
  if (!(model->svc & IEC_SVC_GETCB)) return 0; /* SCL Services 没开 GetCBValues */
  if (!iec_edition_has(model->scl_edition, IEC_FEAT_SGCB_RESVTMS)) return 0;
  if (sg_resv_left(model) <= 0) return 0;
  return (int)model->sg_resv_owner;
}
/* 别的客户端正预留 SGCB 时返回 1。装置侧 client_id 0 不拦。
   model 模型；client_id 客户端编号。 */
static int sg_resv_other(const IecModel *model, uint32_t client_id) {
  int owner = iec_sg_resv_owner(model);
  if (!owner || !client_id) return 0;
  return (uint32_t)owner != client_id;
}

/* 取出一个整数。无符号和有符号都接受。
   p 当前缓冲；n 长度或个数；v 写入值。 */
static int take_sg_int(const uint8_t *p, size_t n, int32_t *v) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || (tag != 0x85 && tag != 0x86)) return -1;
  if (rd.off != rd.n) return -1; /* Data 后面不能剩半截 */
  return iec_rd_int(val, l, v);
}


/* 读写定值组控制块。引用不是 LN$SP$SGCB$属性 时返回 1。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；encoded；mms_err。 */
int iec_sg_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
               IecBuf *encoded, int *mms_err, uint32_t client_id) {
  const char *mark;
  const char *attr;
  int32_t v = 0;
  char tok[16];
  if (!model || !item) return 1;
  {
    uint32_t now = model->now_ms ? model->now_ms : iec_mono_ms();
    if (model->sg_resv_until && now >= model->sg_resv_until) {
      model->sg_resv_until = 0;
      model->sg_resv_owner = 0;
    }
  }
  snprintf(tok, sizeof(tok), "$%s$SGCB$", iec_fc_name(IEC_FC_SP));
  mark = strstr(item, tok);
  if (!mark || !mark[strlen(tok)]) return 1;
  attr = mark + strlen(tok);
  if (strcmp(attr, "NumOfSG") == 0) {
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (encoded) iec_buf_uint(encoded, 0x86, (uint32_t)model->num_sg);
    return 0;
  }
  if (strcmp(attr, "ActSG") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_uint(encoded, 0x86, (uint32_t)model->act_sg);
      return 0;
    }
    if (sg_resv_other(model, client_id)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* 别的客户端预留了 SGCB，不能切激活组 */
    }
    if (take_sg_int(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (iec_sg_select_active(model, (int)v) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_VALUE;
      return -1;
    }
    iec_time_now(model->sg_time);
    return 0;
  }
  if (strcmp(attr, "EditSG") == 0) {
    if (!is_write) {
      if (encoded) iec_buf_uint(encoded, 0x86, (uint32_t)model->edit_sg);
      return 0;
    }
    if (sg_resv_other(model, client_id)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* 别的客户端预留了 SGCB，不能选编辑组 */
    }
    if (take_sg_int(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (iec_sg_select_edit(model, (int)v) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_VALUE;
      return -1;
    }
    model->sg_edit_owner = v ? client_id : 0; /* 记下是谁在编辑，关联断开时清掉 */
    if (model->sg_resv_until && client_id) model->sg_resv_owner = client_id; /* 预留记到当前主站 */
    return 0;
  }
  if (strcmp(attr, "CnfEdit") == 0) {
    int on = 0;
    if (!is_write) {
      if (encoded) iec_buf_bool(encoded, 0x83, 0);
      return 0;
    }
    if (iec_mms_bool(data, data_n, &on) != 0 || !on) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (sg_resv_other(model, client_id)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* 别的客户端预留了 SGCB，不能确认编辑 */
    }
    if (iec_sg_confirm(model) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    return 0;
  }
  if (strcmp(attr, "LActTm") == 0) {
    if (is_write) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    if (encoded) iec_buf_utc(encoded, 0x91, model->sg_time);
    return 0;
  }
  if (strcmp(attr, "ResvTms") == 0) {
    int32_t left = 0;
    if (!iec_edition_has(model->scl_edition, IEC_FEAT_SGCB_RESVTMS)) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    if (!is_write) {
      left = sg_resv_left(model);
      if (encoded) iec_buf_int(encoded, 0x85, left);
      return 0;
    }
    if (take_sg_int(data, data_n, &v) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    if (sg_resv_other(model, client_id)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1; /* 别的客户端预留了 SGCB，不能改 ResvTms */
    }
    if (model->svc_seen && !model->sg_edit_resv && !model->sg_conf_resv) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED; /* SGEdit/ConfSG 都没开 resvTms */
      return -1;
    }
    if (iec_sg_reserve(model, v, client_id) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    return 0;
  }
  if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
  return -1;
}
