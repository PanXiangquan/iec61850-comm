/* sv.c：订阅存活与超时。 */
/* sv.c：存活、tick、MMS 与设置。 */
int iec_sv_live(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->nsv) return 0;
  return model->svs[index].rx_live ? 1 : 0;
}

/* 采样值订阅超时。 */
void iec_sv_tick(IecModel *model, uint32_t now_ms) {
  iec_model_lock(model);

  int i;
  if (!model) {
    iec_model_unlock(model);
    return;
  }

  model->now_ms = now_ms;
  for (i = 0; i < model->nsv; i++) {
    IecSvCb *s = &model->svs[i];
    uint32_t wait = 1000; /* 9-2 没有 TAL，缺省 1 秒 */
    if (s->smp_rate) {
      /* smpMod=1：smpRate 为每秒采样数；其它模式按每周波/秒间隔估一拍，再留 3 拍余量。 */
      if (s->smp_mod == 1)
        wait = 3000u / s->smp_rate;
      else if (s->smp_mod == 2)
        wait = (uint32_t)s->smp_rate * 3u;
      else
        wait = 3000u / (s->smp_rate ? s->smp_rate : 1);
      if (wait < 20) wait = 20;
      if (wait > 1000) wait = 1000;
    }
    if (s->rx_live && now_ms - s->rx_ms >= wait) s->rx_live = 0;
  }
  iec_sub_tick(model, now_ms);
  iec_watch_refresh(model);
  iec_model_unlock(model);
}

