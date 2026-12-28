/* data.c：数据编码与控制 MMS。 */
/* 编码结构或叶子。结构按 FC 过滤子节点。
   b BER 缓冲；node 数据节点；fc 功能约束；with_fc_filter。 */
int iec_encode_data(IecBuf *b, IecNode *node, const char *fc, int with_fc_filter) {
  IecNode *c;
  size_t at;
  int any = 0;
  if (!node) return IEC_ERR_ARG;
  if (node->kind == IEC_KIND_ARRAY) {
    at = iec_buf_open(b, IEC_MMS_DATA_ARRAY);
    for (c = node->child; c; c = c->next) {
      if (iec_encode_data(b, c, fc, 0) != IEC_OK) return IEC_ERR;
      any = 1;
    }
    iec_buf_close(b, at);
    (void)any;
    return (b && b->err) ? IEC_ERR : IEC_OK;
  }
  if (node->kind != IEC_KIND_STRUCT) {
    if (with_fc_filter && !fc_ok(node, fc)) return IEC_ERR_NOT_FOUND;
    if (encode_leaf(b, node, fc) != 0 || (b && b->err)) return IEC_ERR;
    return IEC_OK;
  }
  at = iec_buf_open(b, IEC_MMS_DATA_STRUCT);
  for (c = node->child; c; c = c->next) {
    if (with_fc_filter && !fc_ok(c, fc)) continue;
    if (c->kind == IEC_KIND_STRUCT || c->kind == IEC_KIND_ARRAY) {
      if (iec_encode_data(b, c, fc, 0) != IEC_OK) return IEC_ERR;
    } else {
      if (encode_leaf(b, c, fc) != 0) return IEC_ERR;
    }
    any = 1;
  }
  iec_buf_close(b, at);
  (void)any;
  return (b && b->err) ? IEC_ERR : IEC_OK;
}

/* 从控制节点往上找到数据对象，拼成 domain/LN.DO。
   model 模型句柄；node 数据节点；ref 对象引用 domain/LN.DO；cap 缓冲容量。 */
static int object_ref(IecModel *model, IecNode *node, char *ref, size_t cap) {
  IecNode *doo = node;
  IecNode *ln;
  int di;
  while (doo && doo->parent && doo->parent->parent) doo = doo->parent; /* DA→DO：停在数据对象 */
  if (!model || !doo || !doo->parent) return -1;
  ln = doo->parent;
  for (di = 0; di < model->nld; di++) {
    IecNode *scan;
    for (scan = model->lds[di].lns; scan; scan = scan->next) {
      if (scan == ln) {
        {
          int rn = snprintf(ref, cap, "%s/%s.%s", model->lds[di].domain, ln->name, doo->name);
          if (rn < 0 || (size_t)rn >= cap) return -1;
        }
        return 0;
      }
    }
  }
  return -1;
}

/* 拼出 domain/LN.DO.DA。与 iec_model_find 互逆。嵌套超过 64 层或缓冲不够失败，不截断。
   node 数据节点；dst 调用方缓冲；cap 缓冲容量。 */
int iec_node_obj_ref(IecNode *node, char *dst, size_t cap) {
  IecNode *stack[64];
  int n = 0;
  IecNode *p;
  IecLd *ld = NULL;
  int i;
  if (!node || !dst || cap < 8) return IEC_ERR_ARG;
  dst[0] = 0;
  for (p = node; p; p = p->parent) {
    if (n >= 64) return IEC_ERR_ARG;
    stack[n++] = p;
  }
  if (n < 1) return IEC_ERR_ARG;
  if (node->owner) {
    for (i = 0; i < node->owner->nld; i++) {
      IecNode *ln;
      for (ln = node->owner->lds[i].lns; ln; ln = ln->next)
        if (ln == stack[n - 1]) {
          ld = &node->owner->lds[i];
          break;
        }
      if (ld) break;
    }
  }
  if (!ld || !ld->domain || !stack[n - 1]->name) return IEC_ERR_ARG;
  if ((size_t)snprintf(dst, cap, "%s/%s", ld->domain, stack[n - 1]->name) >= cap) return IEC_ERR_ARG;
  for (i = n - 2; i >= 0; i--) {
    size_t used = strlen(dst);
    const char *nm = stack[i]->name ? stack[i]->name : "";
    if (used + 1 + strlen(nm) + 1 > cap) return IEC_ERR_ARG;
    snprintf(dst + used, cap - used, ".%s", nm);
  }
  return IEC_OK;
}

/* 本地控制引用 domain/LN.DO 写成 8-1 CntrlObj：domain/LN$CO$DO。装不下失败。 */
static int ctl_mms_obj(const char *ref, char *dst, size_t cap) {
  const char *sl;
  const char *dot;
  char path[IEC_OBJREF_MAX];
  size_t i, n;
  int w;
  if (!ref || !dst || cap == 0) return -1;
  dst[0] = 0;
  sl = strchr(ref, '/');
  dot = sl ? strchr(sl + 1, '.') : NULL;
  if (!sl || !dot || sl == ref || !dot[1]) return -1;
  n = (size_t)(dot - ref);
  if (n + 4 >= sizeof(path)) return -1;
  memcpy(path, ref, n);
  path[n++] = '$';
  path[n++] = 'C';
  path[n++] = 'O';
  path[n++] = '$';
  for (i = 0; dot[1 + i]; i++) {
    if (n + 1 >= sizeof(path)) return -1;
    path[n++] = dot[1 + i] == '.' ? '$' : dot[1 + i];
  }
  path[n] = 0;
  w = snprintf(dst, cap, "%s", path);
  if (w < 0 || (size_t)w >= cap) {
    dst[0] = 0;
    return -1;
  }
  return 0;
}

/* 记下控制信息报告。失败用 LastApplError，增强安全成功用 Oper。
   model 模型句柄；ref 对象引用 domain/LN.DO；cmd 控制命令；cause；error；attr 属性名。 */
static void note_ctl(IecModel *model, const char *ref, const IecCtlCmd *cmd, int cause, int error, const char *attr) {
  const char *sl;
  const char *dot;
  char ln[IEC_LN_NAME_MAX];
  char obj[IEC_OBJREF_MAX];
  size_t n;
  if (!model || !ref || !cmd || !attr) return;
  sl = strchr(ref, '/');
  dot = sl ? strchr(sl + 1, '.') : NULL;
  if (!sl || !dot || sl == ref) return;
  n = (size_t)(sl - ref);
  if (n >= sizeof(model->ctl_domain)) return;
  memcpy(model->ctl_domain, ref, n);
  model->ctl_domain[n] = 0;
  n = (size_t)(dot - (sl + 1));
  if (n == 0 || n >= sizeof(ln)) return;
  memcpy(ln, sl + 1, n);
  ln[n] = 0;
  {
    int w = snprintf(model->ctl_item, sizeof(model->ctl_item), "%s$CO$%s$%s", ln, dot + 1, attr);
    if (w < 0 || (size_t)w >= sizeof(model->ctl_item)) return;
  }
  if (ctl_mms_obj(ref, obj, sizeof(obj)) != 0) return; /* CntrlObj 与 MMS 相同：domain/LN$CO$DO */
  if (iec_copy_str_fit(model->ctl_obj, sizeof(model->ctl_obj), obj) != 0) return;
  model->ctl_error = error;
  model->ctl_cause = cause;
  model->ctl_or_cat = cmd->or_cat;
  if (cmd->or_len < 0 || cmd->or_len > 64) return; /* orIdent 最长 64，不截断 */
  model->ctl_ident_n = cmd->or_len;
  if (model->ctl_ident_n > 0) memcpy(model->ctl_ident, cmd->or_ident, (size_t)model->ctl_ident_n);
  model->ctl_num = cmd->ctl_num;
  model->ctl_owner = cmd->client_id;
  model->ctl_err = 1;
}

/* 记下控制失败的 LastApplError。cause 是附加原因。
   model 模型句柄；ref 对象引用 domain/LN.DO；cmd 控制命令；cause。 */
static void note_fail(IecModel *model, const char *ref, const IecCtlCmd *cmd, int cause) {
  note_ctl(model, ref, cmd, cause, 1, "LastApplError");
}

/* 到点执行 TimeActivatedOperate 之后补发控制信息报告。
   model；ref；cmd；rc 执行结果；cause 附加原因。 */
void iec_ctl_finish(IecModel *model, const char *ref, const IecCtlCmd *cmd, int rc, int cause) {
  int cm = 0;
  if (!model || !ref || !cmd) return;
  if (rc != IEC_OK) {
    note_fail(model, ref, cmd, cause);
    return;
  }
  {
    int waiting = 0;
    if (iec_control_oper_waiting(model, ref, &waiting) == IEC_OK && waiting) return; /* 还在等过程值 */
  }
  if (iec_control_model(model, ref, &cm) != IEC_OK) return;
  if (cm == IEC_CTL_DIRECT_ENHANCED || cm == IEC_CTL_SBO_ENHANCED)
    note_ctl(model, ref, cmd, IEC_CAUSE_NONE, 0, "Oper");
}

/* 数据对象上的 ctlModel 数值。
   node 数据节点。 */
static int doi_ctl_model(IecNode *node) {
  IecNode *doo = node;
  IecNode *cm;
  while (doo && doo->parent && doo->parent->parent) doo = doo->parent; /* 叶子爬到 DOI */
  cm = doo ? iec_node_child_named(doo, "ctlModel") : NULL;
  return cm ? cm->i32 : 0;
}

/* 读 SBO。普通选择和增强选择都选中对象，失败时记下 LastApplError 并返回空引用。
   成功时 ref 写成 8-1 对象引用 domain/LN$CO$DO。
   model 模型句柄；node 数据节点；client_id 客户端编号；ref 对象引用；cap 缓冲容量。 */
int iec_sbo_take(IecModel *model, IecNode *node, uint32_t client_id, char *ref, size_t cap) {
  iec_model_lock(model);

  IecNode *cm;
  IecCtlCmd cmd;
  char acsi[IEC_OBJREF_MAX];
  int cause = IEC_CAUSE_NOT_SUPPORTED;
  if (!model || !node || !ref || cap == 0) {
   iec_model_unlock(model);
   return -1;
 }

  memset(&cmd, 0, sizeof(cmd));
  cmd.client_id = client_id;
  if (object_ref(model, node, acsi, sizeof(acsi)) != 0) {
   iec_model_unlock(model);
   return -1;
 }

  cm = node->parent ? iec_node_child_named(node->parent, "ctlModel") : NULL;
  if (!cm || (cm->i32 != IEC_CTL_SBO_NORMAL && cm->i32 != IEC_CTL_SBO_ENHANCED)) {
    note_fail(model, acsi, &cmd, IEC_CAUSE_NOT_SUPPORTED);
    ref[0] = 0;
    { iec_model_unlock(model); return 0; }
  }
  if (iec_control_select(model, acsi, client_id, 0, &cause) != IEC_OK) {
    note_fail(model, acsi, &cmd, cause);
    ref[0] = 0;
    { iec_model_unlock(model); return 0; }
  }
  if (ctl_mms_obj(acsi, ref, cap) != 0) { /* SBO 引用与 MMS 相同：domain/LN$CO$DO */
    ref[0] = 0;
    { iec_model_unlock(model); return -1; }
  }
  {
    iec_model_unlock(model);
    return 0;
  }

}

/* 写 Oper、SBOw 或 Cancel 结构。子节点和值按模型顺序一一对应。
   model 模型句柄；node 数据节点；p 当前缓冲；n 长度或个数；client_id 客户端编号；mms_err。 */
static int apply_control(IecModel *model, IecNode *node, const uint8_t *p, size_t n, uint32_t client_id, int *mms_err) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  IecNode *child;
  IecCtlCmd cmd;
  char ref[IEC_OBJREF_MAX];
  int cause = 0;
  int rc;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &l) != 0 || tag != IEC_MMS_DATA_STRUCT) {
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return IEC_ERR_TYPE;
  }
  if (rd.off != rd.n) {
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return IEC_ERR_PARSE; /* 控制结构后面不能剩半截 */
  }
  rd.p = val;
  rd.n = l;
  rd.off = 0;
  memset(&cmd, 0, sizeof(cmd));
  cmd.client_id = client_id;
  /* 按模型里 Oper/SBOw 子节点顺序吃 MMS 结构，不能按标签乱序找。
     operTm 是 TimeActivatedOperate 的可选尾字段；其它成员缺失或类型不对失败。 */
  for (child = node->child; child; child = child->next) {
    if (rd.off >= rd.n) {
      if (child->name && strcmp(child->name, "operTm") == 0) continue;
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_PARSE; /* 控制结构成员必须齐全 */
    }
    if (iec_rd_tlv(&rd, &tag, &val, &l) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_PARSE;
    }
    if (strcmp(child->name, "ctlVal") == 0) {
      if (tag == IEC_MMS_DATA_BOOL && l == 1) {
        cmd.bool_valid = 1;
        cmd.bool_value = val[0] ? 1 : 0;
      } else if (tag == IEC_MMS_DATA_BITSTR) {
        uint32_t bits = 0;
        if (iec_rd_bitstr(val, l, &bits, NULL) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return IEC_ERR_PARSE;
        }
        cmd.dbpos_valid = 1;
        cmd.dbpos = (int)bits;
      } else if (tag == 0x85 || tag == 0x86) {
        int32_t iv = 0;
        if (iec_rd_int(val, l, &iv) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return IEC_ERR_PARSE;
        }
        cmd.int_valid = 1;
        cmd.int_value = iv;
      } else if (tag == 0x87 && l == 5 && val[0] == 8) { /* FLOAT32：指数宽度 8，内容 5 字节 */
        uint32_t u = ((uint32_t)val[1] << 24) | ((uint32_t)val[2] << 16) | ((uint32_t)val[3] << 8) | val[4];
        float f;
        memcpy(&f, &u, 4);
        cmd.float_valid = 1;
        cmd.float_value = f;
      } else {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
    } else if (strcmp(child->name, "origin") == 0) {
      IecRd in;
      IecNode *part;
      uint8_t tag2;
      const uint8_t *v2;
      size_t l2;
      if (tag != IEC_MMS_DATA_STRUCT) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      in.p = val;
      in.n = l;
      in.off = 0;
      for (part = child->child; part; part = part->next) {
        if (iec_rd_tlv(&in, &tag2, &v2, &l2) != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return IEC_ERR_PARSE;
        }
        if (strcmp(part->name, "orCat") == 0 && (tag2 == 0x85 || tag2 == 0x86)) {
          int32_t cat = 0;
          if (iec_rd_int(v2, l2, &cat) != 0 || cat < 0 || cat > IEC_ORCAT_PROCESS) {
            if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
            return IEC_ERR_PARSE; /* orCat 只能是 0～8 */
          }
          cmd.or_cat = (int)cat;
        } else if (strcmp(part->name, "orIdent") == 0 && tag2 == 0x89) {
          if (l2 > sizeof(cmd.or_ident)) {
            if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
            return IEC_ERR_PARSE; /* orIdent 超过 64 字节失败，不截断 */
          }
          cmd.or_len = (int)l2;
          if (cmd.or_len > 0) memcpy(cmd.or_ident, v2, (size_t)cmd.or_len);
        } else {
          if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
          return IEC_ERR_PARSE;
        }
      }
      if (in.off != in.n) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
    } else if (strcmp(child->name, "Test") == 0) {
      if (tag != 0x83 || l != 1) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      cmd.test = val[0] ? 1 : 0;
    } else if (strcmp(child->name, "ctlNum") == 0) {
      int32_t v = 0;
      if ((tag != 0x85 && tag != 0x86) || l < 1 || iec_rd_int(val, l, &v) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      if (v < 0 || v > 255) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE; /* ctlNum 是 INT8U */
      }
      cmd.ctl_num = (uint8_t)v;
    } else if (strcmp(child->name, "T") == 0) {
      if (tag != 0x91 || l != 8) { /* UtcTime 必须 8 字节 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      memcpy(cmd.t, val, 8);
    } else if (strcmp(child->name, "Check") == 0) {
      uint32_t bits = 0;
      int nbits = 0;
      if (tag != 0x84 || iec_rd_bitstr(val, l, &bits, &nbits) != 0 || nbits != 2) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE; /* Check 是 2 位 */
      }
      cmd.check_valid = 1;
      cmd.check_bits = bits;
    } else if (strcmp(child->name, "operTm") == 0) {
      if (tag != 0x91 || l != 8) { /* operTm 的 UtcTime 必须 8 字节 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_PARSE;
      }
      cmd.oper_tm_valid = 1;
      memcpy(cmd.oper_tm, val, 8);
    } else {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_PARSE; /* 不认识的控制成员不能悄悄跳过 */
    }
  }
  if (rd.off != rd.n) {
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return IEC_ERR_PARSE; /* 控制结构多出来的 Data 不能丢掉 */
  }
  if (object_ref(model, node, ref, sizeof(ref)) != 0) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return IEC_ERR_NOT_FOUND;
  }
  cmd.ref = ref;
  if (blocked_by_bl(node) && strcmp(node->name, "Cancel") != 0) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* Check 只随命令交给应用回调，通讯栈自己不判同期/联锁。 */
  if (strcmp(node->name, "Cancel") == 0) {
    cmd.client_id = client_id;
    cmd.service = IEC_CTL_CANCEL;
    rc = iec_control_cancel_cmd(model, ref, &cmd, &cause);
  }
  else if (strcmp(node->name, "SBOw") == 0)
    rc = iec_control_select_value(model, ref, &cmd, &cause);
  else if (strcmp(node->name, "SBO") == 0)
    rc = iec_control_select(model, ref, client_id, cmd.test, &cause);
  else {
    cmd.service = IEC_CTL_OPERATE;
    if (cmd.oper_tm_valid && model->svc_seen && !(model->svc & IEC_SVC_TIMER)) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED; /* 没声明 TimerActivatedControl */
      return IEC_ERR_STATE;
    }
    rc = iec_control_operate(model, ref, &cmd, &cause);
  }
  if (rc != IEC_OK) {
    note_fail(model, ref, &cmd, cause);
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* 增强安全：真正执行成功后才发 CommandTermination。TimeActivatedOperate 挂起时等到点再发。 */
  if (cmd.service == IEC_CTL_OPERATE) {
    int pending = 0;
    int cm = doi_ctl_model(node);
    if (iec_control_timed(model, ref, &pending) == IEC_OK && pending) return IEC_OK;
    if (iec_control_oper_waiting(model, ref, &pending) == IEC_OK && pending) return IEC_OK;
    if (cm == IEC_CTL_DIRECT_ENHANCED || cm == IEC_CTL_SBO_ENHANCED)
      note_ctl(model, ref, &cmd, IEC_CAUSE_NONE, 0, "Oper");
  }
  return IEC_OK;
}

/* 叶子或祖先是否是控制配置。pulseConfig 子叶子也算。 */
static int ctl_cfg_node(const IecNode *node) {
  const IecNode *p;
  for (p = node; p; p = p->parent) {
    if (!p->name) continue;
    if (strcmp(p->name, "ctlModel") == 0 || strcmp(p->name, "sboTimeout") == 0 || strcmp(p->name, "sboClass") == 0 ||
        strcmp(p->name, "operTimeout") == 0 || strcmp(p->name, "pulseConfig") == 0)
      return 1;
  }
  return 0;
}

/* ctlModel 只能 0 到 4；sboClass/cmdQual 只能 0 或 1；超时和脉冲时长不能为负。 */
static int ctl_enum_ok(const IecNode *node, int32_t v) {
  if (!node || !node->name) return 1;
  if (strcmp(node->name, "ctlModel") == 0) return v >= 0 && v <= 4;
  if (strcmp(node->name, "sboClass") == 0 || strcmp(node->name, "cmdQual") == 0) return v == 0 || v == 1;
  if (strcmp(node->name, "sboTimeout") == 0 || strcmp(node->name, "operTimeout") == 0 ||
      strcmp(node->name, "onDur") == 0 || strcmp(node->name, "offDur") == 0 || strcmp(node->name, "numPls") == 0)
    return v >= 0;
  return 1;
}

/* 对象已选择或挂起操作。 */
static int ctl_busy(IecModel *model, IecNode *node) {
  char ref[IEC_OBJREF_MAX];
  int sel = 0, timed = 0, wait = 0;
  if (!model || object_ref(model, node, ref, sizeof(ref)) != 0) return 0;
  return (iec_control_selected(model, ref, &sel, NULL) == IEC_OK && sel) ||
         (iec_control_timed(model, ref, &timed) == IEC_OK && timed) ||
         (iec_control_oper_waiting(model, ref, &wait) == IEC_OK && wait);
}

/* 没选编辑组，或 Services 没开定值编辑时，不能写 SE。 */
static int se_edit_off(const IecModel *model) {
  return !model || model->edit_sg < 1 || !(model->svc & IEC_SVC_SG) || !(model->svc & IEC_SVC_SGEDIT);
}

/* 把收到的 MMS Data 写回叶子。CO 下的 ctlVal 转成控制操作。
   model 模型句柄；node 数据节点；p 当前缓冲；n 长度或个数；fc 功能约束；client_id 客户端编号；mms_err。 */
static int apply_leaf(IecModel *model, IecNode *node, const uint8_t *p, size_t n, const char *fc,
                      uint32_t client_id, int *mms_err) {
  uint8_t tag = p[0];
  const uint8_t *val;
  size_t len;
  IecRd rd;
  int reason = IEC_TRG_DCHG;
  /* 品质叶子按 qchg 通知，不能当成普通数据变化。 */
  if (node && node->name && strcmp(node->name, "q") == 0) reason = IEC_TRG_QCHG;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &len) != 0) return IEC_ERR_PARSE;
  if (rd.off != rd.n) return IEC_ERR_PARSE; /* 叶子 Data 后面不能剩半截 */
  if (blocked_by_bl(node)) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* SCL valKind=RO 的叶子不能经 SetDataValues 改。ValueHandling setToRO 时允许。
     valKind=Spec 由规范给定，即使 setToRO 也不能改。装置侧本地写节点仍可以。 */
  if (node->val_kind == 3 || (node->val_kind == 1 && !(model && model->set_to_ro))) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* stSeld 由选择状态机维护，客户端不能改。 */
  if (node->name && strcmp(node->name, "stSeld") == 0) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* 选择中或挂起操作时不能改 ctlModel、sboTimeout、sboClass、operTimeout、pulseConfig。 */
  if (ctl_cfg_node(node) && ctl_busy(model, node)) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return IEC_ERR_REJECT;
  }
  /* 别的客户端预留了 SGCB 时，不能写编辑组 SE。 */
  if (node->is_setting && fc && strcmp(fc, "SE") == 0) {
    int owner = iec_sg_resv_owner(model);
    if (owner && client_id && (uint32_t)owner != client_id) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return IEC_ERR_REJECT;
    }
  }
  if (node->kind == IEC_KIND_BOOL && tag == 0x83 && len == 1) { /* BOOLEAN 内容必须 1 字节 */
    int next = val[0] ? 1 : 0;
    if (node->is_setting) {
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      node->se_bool = next;
      node->se_valid = 1;
      return IEC_OK;
    }
    if (node->parent && strcmp(node->name, "ctlVal") == 0) {
      char ref[IEC_OBJREF_MAX];
      IecCtlCmd cmd;
      int cause = 0;
      int rc;
      if (object_ref(model, node, ref, sizeof(ref)) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
        return IEC_ERR_NOT_FOUND;
      }
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = next;
      cmd.client_id = client_id;
      cmd.ref = ref;
      rc = iec_control_operate(model, ref, &cmd, &cause);
      if (rc != IEC_OK) {
        note_fail(model, ref, &cmd, cause);
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      return IEC_OK;
    }
    if (node->b == next) reason = 0;
    node->b = next;
    if (node->is_setting && model) {
      int g;
      if (iec_sg_ensure(node) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_NOMEM;
      }
      g = iec_sg_index(node, 0);
      if (node->sg_bool) node->sg_bool[g] = next;
    }
  } else if (node->kind == IEC_KIND_FLOAT && tag == 0x87) {
    if (node->bit_len == 64) {
      uint64_t u;
      double dv;
      if (len != 9 || val[0] != 11) { /* FLOAT64：指数宽度 11，内容 9 字节 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      u = ((uint64_t)val[1] << 56) | ((uint64_t)val[2] << 48) | ((uint64_t)val[3] << 40) |
          ((uint64_t)val[4] << 32) | ((uint64_t)val[5] << 24) | ((uint64_t)val[6] << 16) |
          ((uint64_t)val[7] << 8) | val[8];
      memcpy(&dv, &u, 8);
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_d = dv;
        node->se_f = (float)dv;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->d = dv;
      node->f = (float)dv;
    } else {
      uint32_t u;
      float f;
      if (len != 5 || val[0] != 8) { /* FLOAT32：指数宽度 8，内容 5 字节 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      u = ((uint32_t)val[1] << 24) | ((uint32_t)val[2] << 16) | ((uint32_t)val[3] << 8) | val[4];
      memcpy(&f, &u, 4);
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_f = f;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->f = f;
    }
  } else if (node->kind == IEC_KIND_UINT && (tag == 0x85 || tag == 0x86)) {
    uint64_t uv64 = 0;
    if (node->bit_len == 128) {
      uint8_t be[16];
      if (iec_rd_uint128(val, len, be) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        memcpy(node->se_u128, be, 16);
        if (iec_u128_to_u64(be, &uv64) == 0) {
          node->se_u64 = uv64;
          node->se_u32 = (uint32_t)uv64;
        }
        node->se_valid = 1;
        return IEC_OK;
      }
      memcpy(node->u128, be, 16);
      if (iec_u128_to_u64(be, &uv64) == 0) {
        node->u64 = uv64;
        node->u32 = (uint32_t)uv64;
      }
    } else if (iec_rd_uint64(val, len, &uv64) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    } else if (node->bit_len == 64) {
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_u64 = uv64;
        node->se_u32 = (uint32_t)uv64;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->u64 = uv64;
      node->u32 = (uint32_t)uv64;
    } else {
      uint32_t uv;
      if (!iec_uint_fits(uv64, node->bit_len)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      uv = (uint32_t)uv64;
      if (uv <= 0x7fffffffu && !ctl_enum_ok(node, (int32_t)uv)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      if (uv > 0x7fffffffu && node->name &&
          (strcmp(node->name, "ctlModel") == 0 || strcmp(node->name, "sboClass") == 0 ||
           strcmp(node->name, "cmdQual") == 0)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_u32 = uv;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->u32 = uv;
    }
  } else if ((node->kind == IEC_KIND_INT || node->kind == IEC_KIND_ENUM) &&
             (tag == 0x85 || tag == 0x86 || tag == 0x0A)) {
    int64_t v64 = 0;
    if (node->bit_len == 128) {
      uint8_t be[16];
      if (iec_rd_int128(val, len, be) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        memcpy(node->se_i128, be, 16);
        if (iec_i128_to_i64(be, &v64) == 0) {
          node->se_i64 = v64;
          node->se_i32 = (int32_t)v64;
        }
        node->se_valid = 1;
        return IEC_OK;
      }
      memcpy(node->i128, be, 16);
      if (iec_i128_to_i64(be, &v64) == 0) {
        node->i64 = v64;
        node->i32 = (int32_t)v64;
      }
    } else if (iec_rd_int64(val, len, &v64) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    } else if (node->bit_len == 64) {
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_i64 = v64;
        node->se_i32 = (int32_t)v64;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->i64 = v64;
      node->i32 = (int32_t)v64;
    } else {
      int32_t v;
      if (!iec_int_fits(v64, node->bit_len)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      v = (int32_t)v64;
      if (!ctl_enum_ok(node, v)) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      if (node->is_setting) {
        if (!fc || strcmp(fc, "SE") != 0) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_REJECT;
        }
        if (se_edit_off(model)) {
          if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
          return IEC_ERR_STATE;
        }
        node->se_i32 = v;
        node->se_valid = 1;
        return IEC_OK;
      }
      node->i32 = v;
    }
  } else if ((node->kind == IEC_KIND_VIS && tag == IEC_MMS_DATA_VIS) ||
             (node->kind == IEC_KIND_UTF8 && tag == IEC_MMS_DATA_UTF8)) {
    char *s = model ? iec_arena_str(model, "") : NULL;
    if ((int)len > iec_vis_cap(node)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (node->kind == IEC_KIND_UTF8 && !iec_utf8_ok(val, len)) { /* Unicode 必须是合法 UTF-8 */
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (node->kind == IEC_KIND_VIS && !iec_vis_charset_ok(val, len)) { /* VisibleString 只能 ISO 646 可打印 */
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (!model) return IEC_ERR_ARG;
    s = (char *)iec_arena_alloc(model, len + 1);
    if (!s) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return IEC_ERR_NOMEM;
    }
    memcpy(s, val, len);
    s[len] = 0;
    if (node->is_setting) {
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      node->se_vis = s;
      node->se_valid = 1;
      return IEC_OK;
    }
    node->vis = s;
  } else if (node->kind == IEC_KIND_UTC && tag == IEC_MMS_DATA_UTC && len == 8) { /* UtcTime 必须 8 字节 */
    if (node->is_setting) {
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      memcpy(node->se_utc, val, 8);
      node->se_valid = 1;
      return IEC_OK;
    }
    memcpy(node->utc, val, 8);
  } else if (node->kind == IEC_KIND_BTIME && (tag == IEC_MMS_DATA_BTIME || tag == IEC_MMS_DATA_UTC)) {
    uint8_t tmp[8];
    memset(tmp, 0, 8);
    if (tag == IEC_MMS_DATA_BTIME) {
      if (len != 4 && len != 6) { /* BinaryTime 只能 4 或 6 字节 */
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return IEC_ERR_TYPE;
      }
      iec_btime6_to_utc(val, len, tmp);
    } else if (len == 8) {
      memcpy(tmp, val, 8);
    } else {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (node->is_setting) {
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      memcpy(node->se_utc, tmp, 8);
      node->se_valid = 1;
      return IEC_OK;
    }
    memcpy(node->utc, tmp, 8);
  } else if (node->kind == IEC_KIND_OCTET && tag == IEC_MMS_DATA_OCTET) {
    if (iec_oct_cap(node) && len > (size_t)iec_oct_cap(node)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (iec_oct_fixed(node) && len != (size_t)iec_oct_cap(node)) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE; /* MAC/EntryID/Octet6 必须刚好定长 */
    }
    if (node->is_setting) {
      uint8_t *s;
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      s = (uint8_t *)iec_arena_alloc(model, len ? len : 1);
      if (!s) return IEC_ERR_NOMEM;
      if (len) memcpy(s, val, len);
      node->se_oct = s;
      node->se_oct_len = (uint16_t)len;
      node->se_valid = 1;
      return IEC_OK;
    }
    if (!node->oct || len > node->oct_len) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    memcpy(node->oct, val, len);
    if (len < node->oct_len) memset(node->oct + len, 0, (size_t)(node->oct_len - len));
  } else if (node->kind == IEC_KIND_BITSTR && tag == IEC_MMS_DATA_BITSTR) {
    uint8_t raw[IEC_BITSTR_MAX / 8];
    int bl = 0;
    int nb;
    if (iec_rd_bitstr_bytes(val, len, raw, sizeof(raw), &bl) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (bl < 1 || bl > IEC_BITSTR_MAX) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    if (node->bit_len && bl && bl != (int)node->bit_len) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
    nb = iec_bit_nbytes(bl);
    if (node->is_setting) {
      uint8_t *p;
      if (!fc || strcmp(fc, "SE") != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_REJECT;
      }
      if (se_edit_off(model)) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_STATE;
      }
      p = (uint8_t *)iec_arena_alloc(model, (size_t)nb);
      if (!p) {
        if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
        return IEC_ERR_NOMEM;
      }
      memcpy(p, raw, (size_t)nb);
      node->se_bitb = p;
      node->se_bits = iec_bits_to_u32(p, bl);
      if (!node->bit_len) node->bit_len = (uint16_t)bl;
      node->se_valid = 1;
      return IEC_OK;
    }
    if (iec_node_put_bits(node, raw, bl) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return IEC_ERR_TYPE;
    }
  } else {
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return IEC_ERR_TYPE;
  }
  iec_stamp(node);
  if (!reason && (iec_node_da_trg(node) & IEC_TRG_DUPD)) reason = IEC_TRG_DUPD;
  if (reason) iec_node_note_change(model, node, reason);
  return IEC_OK;
}

