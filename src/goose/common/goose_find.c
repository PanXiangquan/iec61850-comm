/* goose.c：按名字查找 GoCB。 */
/* 按逻辑节点和控制块名找 GOOSE。装置发布与主站读 GoCB 共用。
   model 模型句柄；ln 逻辑节点名；name 名字。 */
IecGse *iec_gse_find(IecModel *model, const char *ln, const char *name) {
  int i;
  if (!model || !ln || !name) return NULL;
  for (i = 0; i < model->ngse; i++) {
    IecGse *g = &model->gses[i];
    if (!g->name || !g->ln || !g->ln->name) continue;
    if (strcmp(g->ln->name, ln) == 0 && strcmp(g->name, name) == 0) return g;
  }
  return NULL;
}

