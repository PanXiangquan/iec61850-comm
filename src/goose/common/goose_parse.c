/* goose.c：标签、PDU 定位与 ConfRev 辅助。 */
/* goose.c：发布、编码与解码。 */
/* GOOSE 编码、重传和解码。以太网类型 0x88B8。
   变化后状态号加一，重传间隔从 T1 加倍到 T0。 */
#include "comm/model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 当前这条 GOOSE 是否按定长整数编码。 */
static int gse_use_fixed(const IecModel *model, const IecGse *g);
/* 别的 GOOSE 控制块是否已经用了这个 GoID。 */
static int goid_taken(const IecModel *model, const IecGse *self, const char *id);
/* 发一帧，序号加一，重传间隔加倍直到 T0。 */
static void send_one(IecModel *model, IecGse *g);

/* 读 GoCB 属性要 GetCBValues 或 GSEDir。没写 Services 时开放。 */
static int gse_cb_off(const IecModel *model) {
  return !model || (!(model->svc & IEC_SVC_GETCB) && !(model->svc & IEC_SVC_GSEDIR));
}

/* 别的 GOOSE 控制块是否已经用了这个 GoID。 */
static int goid_taken(const IecModel *model, const IecGse *self, const char *id) {
  int i;
  if (!model || !id) return 0;
  for (i = 0; i < model->ngse; i++) {
    if (&model->gses[i] == self) continue;
    if (strcmp(model->gses[i].go_id, id) == 0) return 1;
  }
  return 0;
}

/* allData 成员必须是 MMS Data。ENUMERATED 0x0A 也收下。 */
static int goose_data_tag(uint8_t tag) {
  return tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_BITSTR || tag == IEC_MMS_DATA_INT ||
         tag == IEC_MMS_DATA_UINT || tag == IEC_MMS_DATA_FLOAT || tag == IEC_MMS_DATA_OCTET ||
         tag == IEC_MMS_DATA_VIS || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_UTC ||
         tag == IEC_MMS_DATA_BTIME || tag == IEC_MMS_DATA_ARRAY || tag == IEC_MMS_DATA_STRUCT ||
         tag == IEC_ASN_ENUMERATED;
}

/* 加密 GOOSE 帧解密到副本。无加密时 *use 仍指向原帧。hold 由调用方释放。 */
static int goose_open(const uint8_t *frame, size_t len, uint8_t **hold, const uint8_t **use, size_t *use_n) {
  int rc;
  if (!hold || !use || !use_n) return IEC_ERR_PARSE;
  *hold = NULL;
  rc = iec_sec_l2_plain(frame, len, IEC_ETH_GOOSE, hold, use_n);
  if (rc < 0) return IEC_ERR_PARSE;
  if (rc > 0) *use = *hold;
  else {
    *use = frame;
    *use_n = len;
  }
  return IEC_OK;
}

/* 解开以太网头后定位 GOOSE PDU 内容。
   frame/len 整帧；rd 写出 APDU 内部游标。 */
static int goose_pdu_rd(const uint8_t *frame, size_t len, IecRd *rd) {
  const uint8_t *apdu;
  size_t apdu_len;
  uint8_t tag;
  const uint8_t *val;
  size_t n;
  if (!frame || len < 6 || !(frame[0] & 0x01)) return IEC_ERR_PARSE; /* GOOSE 目的 MAC 必须是组播 */
  if (iec_eth_apdu_body(frame, len, IEC_ETH_GOOSE, &apdu, &apdu_len) != 0) return IEC_ERR_PARSE;
  rd->p = apdu;
  rd->n = apdu_len;
  rd->off = 0;
  if (iec_rd_tlv(rd, &tag, &val, &n) != 0 || tag != IEC_GOOSE_PDU) return IEC_ERR_PARSE;
  if (rd->off != rd->n) return IEC_ERR_PARSE; /* PDU 后面不能剩半截 */
  rd->p = val;
  rd->n = n;
  rd->off = 0;
  return IEC_OK;
}

/* allData 里完整 MMS Data 的个数。半截 TLV 失败。
   p/n allData 内容；count 写出个数。 */
static int goose_alldata_n(const uint8_t *p, size_t n, int *count) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  int c = 0;
  if (count) *count = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &val, &l) == 0) {
    if (!goose_data_tag(tag)) return -1; /* allData 成员必须是 MMS Data */
    c++;
  }
  if (rd.off != rd.n) return -1;
  if (count) *count = c;
  return 0;
}

/* 配置改了才加 ConfRev（8-1 GoCB 组态属性）。 */
static void gocb_cfg(IecGse *g, int changed) {
  if (g && changed) g->conf_rev++;
}

