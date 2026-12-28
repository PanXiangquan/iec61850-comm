/* 7-2 Ed2 服务跟踪：记下最近一次 ACSI 服务，并写入 SCL 中 FC=SR 的叶子。
   不硬编码 LTRK 逻辑节点，有什么跟踪 DO 就填什么。 */
#include "comm/model.h"

#include <stdio.h>
#include <string.h>

/* 把跟踪记录写到所有 SR 叶子。只改值，不触发报告，避免跟踪写自己。
   n 节点；m 模型。 */
static void fill_sr(IecNode *n, IecModel *m) {
  IecNode *c;
  if (!n) return;
  if (n->fc[0] == 'S' && n->fc[1] == 'R' && n->fc[2] == 0) {
    if (n->name && strcmp(n->name, "objRef") == 0 && n->kind == IEC_KIND_VIS)
      iec_node_set_vis(n, m->trk.obj_ref);
    else if (n->name && (strcmp(n->name, "serviceType") == 0 || strcmp(n->name, "errorCode") == 0 ||
                         strcmp(n->name, "respAddCause") == 0 || strcmp(n->name, "addCause") == 0 ||
                         strcmp(n->name, "orCat") == 0) &&
             (n->kind == IEC_KIND_INT || n->kind == IEC_KIND_ENUM)) {
      if (strcmp(n->name, "serviceType") == 0) n->i32 = m->trk.service;
      else if (strcmp(n->name, "errorCode") == 0) n->i32 = m->trk.error;
      else if (strcmp(n->name, "orCat") == 0) n->i32 = m->trk.or_cat;
      else n->i32 = m->trk.add_cause;
    } else if (n->name && strcmp(n->name, "ctlNum") == 0) {
      if (n->kind == IEC_KIND_UINT) n->u32 = m->trk.ctl_num;
      else if (n->kind == IEC_KIND_INT || n->kind == IEC_KIND_ENUM) n->i32 = (int32_t)m->trk.ctl_num;
    } else if (n->name && strcmp(n->name, "t") == 0 && n->kind == IEC_KIND_UTC)
      memcpy(n->utc, m->trk.t, 8);
    else if (n->name && strcmp(n->name, "orIdent") == 0 && n->kind == IEC_KIND_OCTET && n->oct) {
      int k = m->trk.or_len;
      if (k < 0) k = 0;
      if (k > (int)n->oct_len) k = (int)n->oct_len;
      memcpy(n->oct, m->trk.or_ident, (size_t)k);
    } else if (n->name && strcmp(n->name, "Test") == 0 && n->kind == IEC_KIND_BOOL)
      n->b = m->trk.test ? 1 : 0;
    else if (n->name && strcmp(n->name, "Check") == 0 && n->kind == IEC_KIND_BITSTR) {
      uint8_t raw[1];
      uint32_t bits = m->trk.check_valid ? m->trk.check_bits : 0;
      if (!n->bit_len) n->bit_len = 2;
      iec_bits_from_u32(raw, bits, 2);
      iec_node_put_bits(n, raw, 2);
    } else if (n->name && strcmp(n->name, "ctlVal") == 0) {
      if (n->kind == IEC_KIND_BOOL) {
        if (m->trk.bool_valid) n->b = m->trk.bool_value ? 1 : 0;
        else if (m->trk.dbpos_valid) n->b = m->trk.dbpos == 2 ? 1 : 0;
      } else if (n->kind == IEC_KIND_INT || n->kind == IEC_KIND_ENUM) {
        if (m->trk.int_valid) n->i32 = m->trk.int_value;
        else if (m->trk.bool_valid) n->i32 = m->trk.bool_value ? 1 : 0;
      } else if (n->kind == IEC_KIND_UINT && m->trk.int_valid)
        n->u32 = (uint32_t)m->trk.int_value;
      else if (n->kind == IEC_KIND_FLOAT && m->trk.float_valid)
        n->f = m->trk.float_value;
      else if (n->kind == IEC_KIND_BITSTR && m->trk.dbpos_valid) {
        uint8_t raw[1];
        if (!n->bit_len) n->bit_len = 2;
        iec_bits_from_u32(raw, (uint32_t)m->trk.dbpos, 2);
        iec_node_put_bits(n, raw, 2);
      }
    }
  }
  for (c = n->child; c; c = c->next) fill_sr(c, m);
}

/* 逻辑节点所属逻辑设备。
   m 模型；ln 逻辑节点。 */
static IecLd *ld_of_ln(IecModel *m, IecNode *ln) {
  IecNode *root = ln;
  int i;
  if (!m || !ln) return NULL;
  while (root->parent) root = root->parent;
  for (i = 0; i < m->nld; i++) {
    IecNode *n;
    for (n = m->lds[i].lns; n; n = n->next)
      if (n == root) return &m->lds[i];
  }
  return NULL;
}

/* 按控制块所在 LN 记下跟踪。
   model；ln；fc 功能约束名；name 控制块名；service IEC_TRK_*。 */
void iec_trk_ln(IecModel *model, IecNode *ln, const char *fc, const char *name, int service) {
  char ref[IEC_OBJREF_MAX];
  if (iec_cb_obj_ref(ld_of_ln(model, ln), ln, fc, name, ref, sizeof(ref)) != 0) return;
  iec_trk_note(model, ref, service, 0, 0, NULL);
}

/* 记下一次服务。cmd 可空。
   model 模型；ref 对象引用；service IEC_TRK_*；error 非 0 失败；cause 附加原因；cmd 控制命令。 */
void iec_trk_note(IecModel *model, const char *ref, int service, int error, int cause, const IecCtlCmd *cmd) {
  iec_model_lock(model);

  int i;
  if (!model) {
    iec_model_unlock(model);
    return;
  }

  memset(&model->trk, 0, sizeof(model->trk));
  if (iec_copy_str_fit(model->trk.obj_ref, sizeof(model->trk.obj_ref), ref ? ref : "") != 0) model->trk.obj_ref[0] = 0;
  model->trk.service = service;
  model->trk.error = error ? 1 : 0;
  model->trk.add_cause = cause;
  if (cmd) {
    model->trk.or_cat = cmd->or_cat;
    model->trk.ctl_num = cmd->ctl_num;
    model->trk.or_len = cmd->or_len;
    if (model->trk.or_len < 0) model->trk.or_len = 0;
    if (model->trk.or_len > 64) model->trk.or_len = 64;
    if (model->trk.or_len) memcpy(model->trk.or_ident, cmd->or_ident, (size_t)model->trk.or_len);
    model->trk.test = cmd->test;
    model->trk.check_valid = cmd->check_valid;
    model->trk.check_bits = cmd->check_bits;
    model->trk.bool_valid = cmd->bool_valid;
    model->trk.bool_value = cmd->bool_value;
    model->trk.int_valid = cmd->int_valid;
    model->trk.int_value = cmd->int_value;
    model->trk.float_valid = cmd->float_valid;
    model->trk.float_value = cmd->float_value;
    model->trk.dbpos_valid = cmd->dbpos_valid;
    model->trk.dbpos = cmd->dbpos;
    if (cmd->t[0] | cmd->t[1] | cmd->t[2] | cmd->t[3]) memcpy(model->trk.t, cmd->t, 8);
    else iec_time_now(model->trk.t);
  } else
    iec_time_now(model->trk.t);
  if (iec_edition_has(model->scl_edition, IEC_FEAT_SERVICE_TRK))
    for (i = 0; i < model->nld; i++) fill_sr(model->lds[i].lns, model);
  iec_model_unlock(model);
}

/* 读出最近一次跟踪。
   model 模型；out 调用方结构。 */
int iec_trk_last(const IecModel *model, IecTrk *out) {
  iec_model_lock((IecModel *)model);

  if (!model || !out) {
   iec_model_unlock((IecModel *)model);
   return IEC_ERR_ARG;
 }

  *out = model->trk;
  {
    iec_model_unlock((IecModel *)model);
    return IEC_OK;
  }

}
