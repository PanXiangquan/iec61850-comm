/* sv.c：选项、9-2LE 与打包辅助。 */
/* sv.c：采样值打包与编码。 */
/* 采样值编码和解码。以太网类型 0x88BA。
   缺省：布尔 1 字节，浮点和整数 4 字节大端。9-2LE：整数通道 4+4。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 按版本去掉 Ed1 没有的 SmpMod、Ed2 没有的 gmIdentity。 */
static uint8_t sv_opt_of(const IecSvCb *s);
/* 当前这一路采样是否用定长 INTEGER。 */
static int sv_use_fixed(const IecModel *model, const IecSvCb *s);
/* 别的采样值控制块是否已经用了这个 svID。 */
static int svid_taken(const IecModel *model, const IecSvCb *self, const char *id);

/* 读 SvCB 属性要 GetCBValues 或 GSEDir。没写 Services 时开放。 */
static int sv_cb_off(const IecModel *model) {
  return !model || (!(model->svc & IEC_SVC_GETCB) && !(model->svc & IEC_SVC_GSEDIR));
}

/* 别的采样值控制块是否已经用了这个 svID。 */
static int svid_taken(const IecModel *model, const IecSvCb *self, const char *id) {
  int i;
  if (!model || !id) return 0;
  for (i = 0; i < model->nsv; i++) {
    if (&model->svs[i] == self) continue;
    if (strcmp(model->svs[i].sv_id, id) == 0) return 1;
  }
  return 0;
}

/* 大端写 32 位。
   p 当前缓冲；u。 */
static void put32(uint8_t *p, uint32_t u) {
  p[0] = (uint8_t)(u >> 24);
  p[1] = (uint8_t)(u >> 16);
  p[2] = (uint8_t)(u >> 8);
  p[3] = (uint8_t)u;
}

/* 大端读 32 位。
   p 当前缓冲。 */
static uint32_t get32(const uint8_t *p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* 9-2LE：每通道 4 字节大端 INT32 + 4 字节品质（bit0 在第一字节最高位）。
   amp 幅值；q 品质；nch 通道数；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_sv_92le_pack(const int32_t *amp, const uint32_t *q, int nch, uint8_t *dst, size_t cap, size_t *out_len) {
  int i;
  size_t o = 0;
  if (!amp || !dst || nch < 0) return IEC_ERR_ARG;
  for (i = 0; i < nch; i++) {
    uint32_t bits = q ? q[i] : 0;
    int b;
    if (o + 8 > cap) return IEC_ERR_ARG;
    put32(dst + o, (uint32_t)amp[i]); /* 幅值 INT32 大端 */
    o += 4;
    dst[o] = dst[o + 1] = dst[o + 2] = dst[o + 3] = 0;
    /* 品质 13 位，bit0 写在第一字节最高位，和 MMS 位串同一排法。 */
    for (b = 0; b < 13; b++) {
      if (bits & (1u << b)) dst[o + b / 8] |= (uint8_t)(0x80 >> (b % 8));
    }
    o += 4;
  }
  if (out_len) *out_len = o;
  return IEC_OK;
}

/* 取第 ch 通道的幅值和品质。ch 从 0 起。
   sample 采样块；n 长度或个数；ch 通道号；amp 幅值；q 品质。 */
int iec_sv_92le_get(const uint8_t *sample, size_t n, int ch, int32_t *amp, uint32_t *q) {
  size_t o;
  uint32_t bits = 0;
  int b;
  if (!sample || ch < 0) return IEC_ERR_ARG;
  o = (size_t)ch * 8u;
  if (o + 8 > n) return IEC_ERR_ARG;
  if (amp) *amp = (int32_t)get32(sample + o);
  for (b = 0; b < 13; b++) {
    if (sample[o + 4 + b / 8] & (uint8_t)(0x80 >> (b % 8))) bits |= (1u << b);
  }
  if (q) *q = bits;
  return IEC_OK;
}

/* enable 非 0 时该控制块按 9-2LE 打包。
   model 模型句柄；index 下标，从 0 起；enable 非 0 打开。 */
int iec_sv_set_92le(IecModel *model, int index, int enable) {
  iec_model_lock(model);

  if (!model || index < 0 || index >= model->nsv) { iec_model_unlock(model); return IEC_ERR_ARG; }
  if (!(model->svc & IEC_SVC_SV)) { iec_model_unlock(model); return IEC_ERR_STATE; } /* SCL Services 没开采样值 */
  if (model->svs[index].sv_ena) { iec_model_unlock(model); return IEC_ERR_STATE; } /* 正在发布不能改 9-2LE 打包 */
  if (model->svs[index].le92 != (enable ? 1 : 0)) {
    model->svs[index].le92 = enable ? 1 : 0;
    model->svs[index].conf_rev++; /* 打包方式变了配置版本加一 */
  }
  iec_model_unlock(model); return IEC_OK;
}

/* 按本库约定打包采样。 */
static int pack_sample(const IecSvCb *s, uint8_t **out, size_t *n);

