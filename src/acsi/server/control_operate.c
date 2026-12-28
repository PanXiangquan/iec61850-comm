/* control.c：控制状态机与 operate。 */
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
  iec_model_lock(model);

  if (!model) {
    iec_model_unlock(model);
    return;
  }

  model->ctl_fn = fn;
  model->ctl_user = user;
  iec_model_unlock(model);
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
  /* Check 带了联锁位才做联锁；没带 Check 时仍按模型叶子判定。 */
  if (cmd->check_valid && !(cmd->check_bits & IEC_CHK_INTERLOCK)) return 0;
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

/* Check 同期位：LN 或对象上有 SynChk 时，stVal 为假则拒绝。没有该叶子则交给 IecCtlFn。 */
static int synchro_blocks(const IecCtl *c, const IecCtlCmd *cmd, int *cause) {
  IecNode *ln;
  IecNode *doo;
  IecNode *st;
  int v = 1;
  if (!c || !cmd || !cmd->check_valid || !(cmd->check_bits & IEC_CHK_SYNCHRO)) return 0;
  doo = c->do_node ? iec_node_child_named(c->do_node, "SynChk") : NULL;
  if (!doo && c->do_node) {
    ln = c->do_node->parent;
    doo = ln ? iec_node_child_named(ln, "SynChk") : NULL;
  }
  if (!doo) return 0;
  st = iec_node_child_named(doo, "stVal");
  if (st && iec_node_get_bool(st, &v) == IEC_OK && !v) {
    if (cause) *cause = IEC_CAUSE_BLOCKED_BY_SYNCHROCHECK;
    return 1;
  }
  if (!st && iec_node_get_bool(doo, &v) == IEC_OK && !v) {
    if (cause) *cause = IEC_CAUSE_BLOCKED_BY_SYNCHROCHECK;
    return 1;
  }
  return 0;
}

/* 同一 LN 上是否已有别的对象处于选择。7-2 1-of-n。 */
static int one_of_n_busy(const IecModel *model, const IecCtl *c) {
  int i;
  IecNode *ln;
  if (!model || !c || !c->do_node) return 0;
  ln = c->do_node->parent;
  if (!ln) return 0;
  for (i = 0; i < model->nctl; i++) {
    const IecCtl *o = &model->ctls[i];
    if (o == c || o->state != 1 || !o->do_node) continue;
    if (o->do_node->parent == ln) return 1;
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
  iec_model_lock(model);

  IecCtl *c = find_ctl(model, ref);
  int cm;
  int mode_cause = IEC_CAUSE_NONE;
  if (model && ctl_rw_off(model))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_SELECT, IEC_ERR_STATE, IEC_CAUSE_NOT_SUPPORTED, NULL, add_cause);
    }

  if (!c) {
   iec_model_unlock(model);
   return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_NOT_FOUND, "select %s", ref ? ref : ""),
                         IEC_CAUSE_NOT_SUPPORTED, NULL, add_cause);
 }

  if (beh_blocks(model, ref, test, &mode_cause))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_REJECT, "beh blocks select %s", ref), mode_cause, NULL,
                   add_cause);
    }

  if (loc_health_blocks(model, ref, &mode_cause))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_REJECT, "loc/health blocks select %s", ref), mode_cause,
                   NULL, add_cause);
    }

  if (blk_blocks(c, NULL, &mode_cause))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_REJECT, "CmdBlk blocks select %s", ref), mode_cause,
                   NULL, add_cause);
    }

  cm = model_of(c);
  if (c->timed || c->oper_wait)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_STATE, "command in execution %s", ref),
                   IEC_CAUSE_COMMAND_IN_EXECUTION, NULL, add_cause);
    }

  if (!sbo(cm))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_STATE, "select not SBO %s", ref),
                   IEC_CAUSE_NOT_SUPPORTED, NULL, add_cause);
    }

  if (c->state == 1 && c->owner && c->owner != client_id)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_STATE, "already selected %s owner=%u", ref, c->owner),
                   IEC_CAUSE_OBJECT_ALREADY_SELECTED, NULL, add_cause);
    }

  if (one_of_n_busy(model, c))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_STATE, "1-of-n %s", ref), IEC_CAUSE_1_OF_N, NULL,
                   add_cause);
    }

  c->state = 1;
  c->owner = client_id ? client_id : 1;
  c->deadline = model->now_ms + (uint32_t)c->sbo_ms;
  if (c->deadline == model->now_ms) c->deadline += (uint32_t)c->sbo_ms;
  c->sel_val_set = 0;
  c->sel_bool_ok = 0;
  c->sel_dbpos_ok = 0;
  c->sel_int_ok = 0;
  c->sel_float_ok = 0;
  c->sel_ctl_num = 0;
  c->sel_test = 0;
  c->sel_or_cat = 0;
  c->sel_or_len = 0;
  memset(c->sel_or_ident, 0, sizeof(c->sel_or_ident));
  sel_mark(c, 1);
  {
    iec_model_unlock(model);
    return trk_ret(model, ref, IEC_TRK_SELECT, IEC_OK, IEC_CAUSE_NONE, NULL, add_cause);
  }

}

/* 把当前选择还原成 LastApplError / 跟踪用的命令。ctlVal 按 SBOw 记下的类型回填。 */
static void sel_cmd(const IecCtl *c, IecCtlCmd *cmd) {
  memset(cmd, 0, sizeof(*cmd));
  cmd->client_id = c->owner;
  cmd->ctl_num = c->sel_ctl_num;
  cmd->test = c->sel_test;
  cmd->or_cat = c->sel_or_cat;
  cmd->or_len = c->sel_or_len;
  if (c->sel_or_len > 0) memcpy(cmd->or_ident, c->sel_or_ident, (size_t)c->sel_or_len);
  if (!c->sel_val_set) return;
  cmd->bool_valid = c->sel_bool_ok;
  cmd->bool_value = c->sel_bool;
  cmd->dbpos_valid = c->sel_dbpos_ok;
  cmd->dbpos = c->sel_dbpos;
  cmd->int_valid = c->sel_int_ok;
  cmd->int_value = c->sel_i32;
  cmd->float_valid = c->sel_float_ok;
  cmd->float_value = c->sel_f;
}

/* 清掉选择和 SBOw 记下的参数。有 stSeld 时一并清掉。 */
static void sel_drop(IecCtl *c) {
  sel_mark(c, 0);
  c->state = 0;
  c->owner = 0;
  c->sel_val_set = 0;
  c->sel_bool_ok = 0;
  c->sel_dbpos_ok = 0;
  c->sel_int_ok = 0;
  c->sel_float_ok = 0;
  c->sel_ctl_num = 0;
  c->sel_test = 0;
  c->sel_or_cat = 0;
  c->sel_or_len = 0;
  memset(c->sel_or_ident, 0, sizeof(c->sel_or_ident));
}

/* SelectWithValue。SBOw 把 ctlVal 记下，后面 Operate 必须同一值。
   model 模型；ref 如 domain/LN.DO；cmd 含 client_id 和 ctlVal；add_cause 可空。 */
int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause) {
  iec_model_lock(model);

  IecCtl *c;
  int rc;
  if (!cmd) {
    if (add_cause) *add_cause = IEC_CAUSE_NOT_SUPPORTED;
    { iec_model_unlock(model); return IEC_ERR_ARG; }
  }
  if (!origin_ok(cmd)) {
    if (add_cause) *add_cause = IEC_CAUSE_NOT_SUPPORTED;
    { iec_model_unlock(model); return IEC_FAIL(IEC_ERR_ARG, "origin %s", ref ? ref : ""); }
  }
  rc = iec_control_select(model, ref, cmd->client_id, cmd->test, add_cause);
  if (rc != IEC_OK) {
   iec_model_unlock(model);
   return rc;
 }

  c = find_ctl(model, ref);
  if (!c) {
   iec_model_unlock(model);
   return IEC_ERR_NOT_FOUND;
 }

  {
    int blk_cause = IEC_CAUSE_NONE;
    if (blk_blocks(c, cmd, &blk_cause) || synchro_blocks(c, cmd, &blk_cause)) {
      sel_drop(c);
      { iec_model_unlock(model); return trk_ret(model, ref, IEC_TRK_SELECT, IEC_FAIL(IEC_ERR_REJECT, "block select %s", ref), blk_cause, cmd,
                     add_cause); }
    }
  }
  c->sel_val_set = 1;
  c->sel_bool_ok = cmd->bool_valid ? 1 : 0;
  c->sel_dbpos_ok = cmd->dbpos_valid ? 1 : 0;
  c->sel_int_ok = cmd->int_valid ? 1 : 0;
  c->sel_float_ok = cmd->float_valid ? 1 : 0;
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
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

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

/* 把控制结果写回状态叶子。 */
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
  iec_model_lock(model);

  IecCtl *c = find_ctl(model, ref);
  int cm;
  int cause = IEC_CAUSE_NONE;
  if (model && ctl_rw_off(model))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_ERR_STATE, IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
    }

  if (!c || !cmd) {
    { iec_model_unlock(model); return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_NOT_FOUND, "operate %s", ref ? ref : ""),
                   IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause); }
  }
  if (!origin_ok(cmd))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_ARG, "origin %s", ref), IEC_CAUSE_NOT_SUPPORTED, cmd,
                   add_cause);
    }

  cm = model_of(c);
  if (beh_blocks(model, ref, cmd->test, &cause))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_REJECT, "beh blocks operate %s", ref), cause, cmd,
                   add_cause);
    }

  if (loc_health_blocks(model, ref, &cause))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_REJECT, "loc/health blocks operate %s", ref), cause,
                   cmd, add_cause);
    }

  if (blk_blocks(c, cmd, &cause) || synchro_blocks(c, cmd, &cause))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_REJECT, "block operate %s", ref), cause, cmd,
                   add_cause);
    }

  if (cm == IEC_CTL_STATUS_ONLY)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_STATE, "status-only %s", ref), IEC_CAUSE_NOT_SUPPORTED,
                   cmd, add_cause);
    }

  if (c->timed || c->oper_wait)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_STATE, "command in execution %s", ref),
                   IEC_CAUSE_COMMAND_IN_EXECUTION, cmd, add_cause);
    }

  if (sbo(cm)) {
    if (c->state != 1 || c->owner != cmd->client_id)
      { iec_model_unlock(model); return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_STATE, "not selected %s", ref),
                     IEC_CAUSE_OBJECT_NOT_SELECTED, cmd, add_cause); }
    if (model->now_ms && c->deadline && model->now_ms > c->deadline) {
      sel_drop(c);
      { iec_model_unlock(model); return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_TIMEOUT, "sbo timeout %s", ref),
                     IEC_CAUSE_TIME_LIMIT_OVER, cmd, add_cause); }
    }
    /* 7-2 SelectWithValue：Operate 的 ctlVal 必须和 SBOw 一致。 */
    if (!sel_match(c, cmd))
      { iec_model_unlock(model); return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_STATE, "select value mismatch %s", ref),
                     IEC_CAUSE_INCONSISTENT_PARAMETERS, cmd, add_cause); }
  } else if (!direct(cm))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_ERR_STATE, IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
    }

  if (!cmd->test && pos_reached(c, cmd))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_REJECT, "position reached %s", ref),
                   IEC_CAUSE_POSITION_REACHED, cmd, add_cause);
    }

  if (cmd->oper_tm_valid) {
    uint8_t now[8];
    if (model->svc_seen && !(model->svc & IEC_SVC_TIMER))
      { iec_model_unlock(model); return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_FAIL(IEC_ERR_STATE, "no TimerActivatedControl %s", ref),
                     IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause); }
    iec_time_now(now);
    if (utc_sec(cmd->oper_tm) > utc_sec(now)) { /* 执行时间还没到：先挂起，tick 里再真正操作 */
      c->timed = 1;
      c->pending = *cmd;
      c->pending.ref = c->ref;
      { iec_model_unlock(model); return trk_ret(model, ref, IEC_TRK_TIME_OPERATE, IEC_OK, IEC_CAUSE_NONE, cmd, add_cause); }
    }
  }
  if (model->ctl_fn) {
    IecCtlCmd local = *cmd;
    local.ref = c->ref;
    if (model->ctl_fn(model->ctl_user, &local, &cause) != 0)
      { iec_model_unlock(model); return trk_ret(model, ref, IEC_TRK_OPERATE,
                     IEC_FAIL(IEC_ERR_REJECT, "handler rejected %s cause=%d", ref, cause),
                     cause ? cause : IEC_CAUSE_BLOCKED_BY_PROCESS, cmd, add_cause); }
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
  {
    iec_model_unlock(model);
    return trk_ret(model, ref, IEC_TRK_OPERATE, IEC_OK, IEC_CAUSE_NONE, cmd, add_cause);
  }

}

