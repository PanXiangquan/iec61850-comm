/* sv.c：按名字查找 SvCB。 */
/* 按逻辑节点和控制块名找采样值。
   model 模型句柄；ln 逻辑节点名；name 名字。 */
IecSvCb *iec_sv_find(IecModel *model, const char *ln, const char *name) {
  int i;
  if (!model || !ln || !name) return NULL;
  for (i = 0; i < model->nsv; i++) {
    IecSvCb *s = &model->svs[i];
    if (!s->name || !s->ln || !s->ln->name) continue;
    if (strcmp(s->ln->name, ln) == 0 && strcmp(s->name, name) == 0) return s;
  }
  return NULL;
}

