/* control.c：取消、查询与定值组选择。 */
/* 带完整控制参数的取消。SBOw 或挂起的 Operate 之后参数必须一致。
   model 模型句柄；ref 对象引用 domain/LN.DO；cmd 完整 Cancel 参数；add_cause 附加原因，可空。 */
int iec_control_cancel_cmd(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause) {
  iec_model_lock(model);

  uint32_t client_id = cmd && cmd->client_id ? cmd->client_id : 0;
  IecCtl *c = find_ctl(model, ref);
  IecCtlCmd aborted;
  int abort_op = 0;
  if (!cmd) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  if (model && ctl_rw_off(model))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
    }

  if (!origin_ok(cmd))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_FAIL(IEC_ERR_ARG, "origin %s", ref ? ref : ""),
                   IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
    }

  if (!c) {
   iec_model_unlock(model);
   return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_NOT_FOUND, IEC_CAUSE_NOT_SUPPORTED, cmd, add_cause);
 }

  if (c->state == 1 && c->owner != client_id)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, cmd, add_cause);
    }

  if (c->timed && c->pending.client_id && c->pending.client_id != client_id)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, cmd, add_cause);
    }

  if (c->oper_wait && c->oper_cmd.client_id && c->oper_cmd.client_id != client_id)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, cmd, add_cause);
    }

  if (c->sel_val_set && !sel_match(c, cmd))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_FAIL(IEC_ERR_STATE, "cancel mismatch %s", ref),
                   IEC_CAUSE_INCONSISTENT_PARAMETERS, cmd, add_cause);
    }

  if (c->timed && !cmd_same(&c->pending, cmd))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_FAIL(IEC_ERR_STATE, "cancel timed mismatch %s", ref),
                   IEC_CAUSE_INCONSISTENT_PARAMETERS, cmd, add_cause);
    }

  if (c->oper_wait && !cmd_same(&c->oper_cmd, cmd))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_FAIL(IEC_ERR_STATE, "cancel wait mismatch %s", ref),
                   IEC_CAUSE_INCONSISTENT_PARAMETERS, cmd, add_cause);
    }

  if (c->state != 1 && !c->timed && !c->oper_wait)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_OBJECT_NOT_SELECTED, cmd, add_cause);
    } /* 未选择、也没有挂起执行时不能 Cancel */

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
  {
    iec_model_unlock(model);
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_OK, IEC_CAUSE_ABORTION_BY_CANCEL, cmd, add_cause);
  }

}

/* 取消选择。
   model 模型句柄；ref 对象引用 domain/LN.DO；client_id 客户端编号；add_cause 附加原因，可空。 */
int iec_control_cancel(IecModel *model, const char *ref, uint32_t client_id, int *add_cause) {
  iec_model_lock(model);

  IecCtl *c = find_ctl(model, ref);
  IecCtlCmd aborted;
  int abort_op = 0;
  /* 本地 Cancel 不带控制参数，跳过 SBOw / 挂起命令一致性。 */
  if (model && ctl_rw_off(model))
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_NOT_SUPPORTED, NULL, add_cause);
    }

  if (!c) {
   iec_model_unlock(model);
   return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_NOT_FOUND, IEC_CAUSE_NOT_SUPPORTED, NULL, add_cause);
 }

  if (c->state == 1 && c->owner != client_id)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, NULL, add_cause);
    }

  if (c->timed && c->pending.client_id && c->pending.client_id != client_id)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, NULL, add_cause);
    }

  if (c->oper_wait && c->oper_cmd.client_id && c->oper_cmd.client_id != client_id)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_LOCKED_BY_OTHER_CLIENT, NULL, add_cause);
    }

  if (c->state != 1 && !c->timed && !c->oper_wait)
    {
      iec_model_unlock(model);
      return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_ERR_STATE, IEC_CAUSE_OBJECT_NOT_SELECTED, NULL, add_cause);
    } /* 未选择、也没有挂起执行时不能 Cancel */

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
  {
    iec_model_unlock(model);
    return trk_ret(model, ref, IEC_TRK_CANCEL, IEC_OK, IEC_CAUSE_ABORTION_BY_CANCEL, NULL, add_cause);
  }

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
  iec_model_lock((IecModel *)model);

  if (!model || !(model->svc & IEC_SVC_GETDIR)) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }
 /* SCL Services 没开 GetDirectory */
  {
    iec_model_unlock((IecModel *)model);
    return model->nctl;
  }

}

/* 第 index 个可控对象引用。 */
int iec_control_ref(const IecModel *model, int index, char *ref, size_t cap) {
  iec_model_lock((IecModel *)model);

  if (ref && cap) ref[0] = 0;
  if (!model || !ref || cap < 2 || index < 0) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (!(model->svc & IEC_SVC_GETDIR)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开 GetDirectory */
  if (index >= model->nctl || !model->ctls[index].ref) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (strlen(model->ctls[index].ref) >= cap) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  memcpy(ref, model->ctls[index].ref, strlen(model->ctls[index].ref) + 1);
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读选择状态。selected 和 owner 可分别可空，但至少一个要写出。 */
int iec_control_selected(const IecModel *model, const char *ref, int *selected, uint32_t *owner) {
  iec_model_lock((IecModel *)model);

  const IecCtl *c;
  int on;
  if (selected) *selected = 0;
  if (owner) *owner = 0;
  if (!model || !ref) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (ctl_rw_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  on = ctl_live(model, c);
  if (selected) *selected = on;
  if (owner) *owner = on ? c->owner : 0;
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 选择剩余毫秒。未选或已过期为 0。 */
int iec_control_remain_ms(const IecModel *model, const char *ref) {
  iec_model_lock((IecModel *)model);

  const IecCtl *c;
  if (!model || !ref) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (ctl_rw_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (!ctl_live(model, c) || !c->deadline) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }

  if (!model->now_ms) {
   iec_model_unlock((IecModel *)model);
   return (int)c->deadline;
 }

  if (c->deadline <= model->now_ms) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }

  {
    iec_model_unlock((IecModel *)model);
    return (int)(c->deadline - model->now_ms);
  }

}

/* TimeActivatedOperate 是否还在等 operTm。 */
int iec_control_timed(const IecModel *model, const char *ref, int *pending) {
  iec_model_lock((IecModel *)model);

  const IecCtl *c;
  if (pending) *pending = 0;
  if (!model || !ref) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (ctl_rw_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (pending) *pending = c->timed ? 1 : 0;
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 读出挂起的 operTm。没有挂起时清零。 */
int iec_control_oper_tm(const IecModel *model, const char *ref, uint8_t oper_tm[8]) {
  iec_model_lock((IecModel *)model);

  const IecCtl *c;
  if (!oper_tm) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  memset(oper_tm, 0, 8);
  if (!model || !ref) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (ctl_rw_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (c->timed) memcpy(oper_tm, c->pending.oper_tm, 8);
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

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
  iec_model_lock((IecModel *)model);

  const IecCtl *c;
  if (ctl_model) *ctl_model = IEC_CTL_STATUS_ONLY;
  if (!model || !ref || !ctl_model) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (ctl_rw_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  *ctl_model = model_of(c);
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}

/* 距 TimeActivatedOperate 到点还剩多少秒。 */
int iec_control_timed_remain_s(const IecModel *model, const char *ref) {
  iec_model_lock((IecModel *)model);

  const IecCtl *c;
  uint8_t now[8];
  uint32_t due, cur;
  if (!model || !ref) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (ctl_rw_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (!c->timed) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }

  iec_time_now(now);
  due = utc_sec(c->pending.oper_tm);
  cur = utc_sec(now);
  if (due <= cur) {
   iec_model_unlock((IecModel *)model);
   return 0;
 }

  {
    iec_model_unlock((IecModel *)model);
    return (int)(due - cur);
  }

}

/* 清除已经超时的选择。
   model 模型句柄；now_ms 单调毫秒。 */
void iec_control_tick(IecModel *model, uint32_t now_ms) {
  iec_model_lock(model);

  int i;
  uint8_t now[8];
  if (!model) {
    iec_model_unlock(model);
    return;
  }

  model->now_ms = now_ms;
  iec_time_now(now);
  for (i = 0; i < model->nctl; i++) {
    IecCtl *c = &model->ctls[i];
    if (c->state == 1 && c->deadline && now_ms > c->deadline && !c->timed && !c->oper_wait) {
      IecCtlCmd timedout;
      char ref[IEC_OBJREF_MAX];
      sel_cmd(c, &timedout);
      if (c->ref) {
        size_t n = strlen(c->ref);
        if (n >= sizeof(ref)) n = sizeof(ref) - 1;
        memcpy(ref, c->ref, n);
        ref[n] = 0;
      } else
        ref[0] = 0;
      sel_drop(c);
      /* 8-1：sboTimeout 到点后给选择者发 LastApplError，附加原因 Time-limit-over。 */
      iec_ctl_finish(model, ref, &timedout, IEC_ERR_TIMEOUT, IEC_CAUSE_TIME_LIMIT_OVER);
      iec_trk_note(model, ref, IEC_TRK_SELECT, 1, IEC_CAUSE_TIME_LIMIT_OVER, &timedout);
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
  iec_model_unlock(model);
}

/* 增强安全是否还在等过程值跟上 ctlVal。 */
int iec_control_oper_waiting(const IecModel *model, const char *ref, int *waiting) {
  iec_model_lock((IecModel *)model);

  const IecCtl *c;
  if (waiting) *waiting = 0;
  if (!model || !ref) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  if (ctl_rw_off(model)) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_STATE;
 }
 /* SCL Services 没开 ReadWrite */
  c = find_ctl_c(model, ref);
  if (!c) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_NOT_FOUND;
 }

  if (waiting) *waiting = c->oper_wait ? 1 : 0;
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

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

/* 切换激活定值组。 */
int iec_sg_select_active(IecModel *model, int sg) {
  iec_model_lock(model);

  if (!model || sg < 1 || sg > model->num_sg) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  if (!(model->svc & IEC_SVC_SG) || !(model->svc & IEC_SVC_CONFSG)) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  model->act_sg = sg;
    iec_time_now(model->sg_time); /* 记下切换激活组时刻 LActTm */
  sg_trk(model, IEC_TRK_SG_ACT);
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 选择编辑组。0 表示不编辑。
   model 模型句柄；sg 定值组号，从 1 起。 */
int iec_sg_select_edit(IecModel *model, int sg) {
  iec_model_lock(model);

  if (!model || sg < 0 || sg > model->num_sg) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  if (!(model->svc & IEC_SVC_SG) || !(model->svc & IEC_SVC_SGEDIT)) {
   iec_model_unlock(model);
   return IEC_ERR_STATE;
 }

  /* Ed2.1 起若 SCL 给了 resvTms，选编辑组时按配置秒数预留。 */
  if (sg >= 1 && model->sg_resv_cfg && iec_edition_has(model->scl_edition, IEC_FEAT_SGCB_RESVTMS)) {
    if (model->sg_resv_cfg > 4294967u) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 秒数换成毫秒不能溢出 */
    if (iec_sg_reserve(model, (int32_t)model->sg_resv_cfg, 0) != IEC_OK) { iec_model_unlock(model); return IEC_ERR_STATE; }
  }
  if (sg == 0 && model->sg_resv_cfg) iec_sg_reserve(model, 0, 0);
  model->edit_sg = sg;
  model->sg_edit_owner = 0; /* 装置侧编辑不记主站，关联断开不抢回来 */
  sg_trk(model, IEC_TRK_SG_EDIT);
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

