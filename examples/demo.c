#include "iec61850/iec61850.h"

#include <stdio.h>

static int g_goose_frames;
static int g_sv_frames;

/* 示例挂钩：只统计发出的 GOOSE/SV 帧，网卡发送仍由调用方完成。 */
static void demo_on_frame(void *user, const uint8_t *frame, size_t len) {
  int *n = (int *)user;
  (void)frame;
  (void)len;
  if (n) (*n)++;
}

/* C 语言调用示例：装入 SCL，打印域名、报告标识以及 GOOSE、采样值个数。
   协议全在 libiec61850 里，本文件不编 MMS。默认读 tests/demo.icd。 */
int main(int argc, char **argv) {
  /* 未传路径时相对当前工作目录找示例 ICD。 */
  const char *path = argc > 1 ? argv[1] : "tests/demo.icd";
  IecModel *m = iec_model_create(); /* 空模型，随后装 SCL */
  int i, rc;
  if (!m) {
    fprintf(stderr, "create failed\n");
    return 1;
  }
  rc = iec_model_load_file(m, path); /* 按 SCL schema 建 LN$FC$DO 树 */
  if (rc != IEC_OK) {
    fprintf(stderr, "load %s: %s\n", path, iec_strerror(rc));
    iec_model_destroy(m);
    return 1;
  }
  printf("iec61850 %s\n", iec_version());
  /* 逻辑设备对应 MMS 域名，如 DEMOLD0。 */
  for (i = 0; i < iec_model_domain_count(m); i++) {
    const char *d = iec_model_domain_name(m, i);
    int j;
    printf("domain %s\n", d);
    for (j = 0; j < iec_model_ln_count(m, d); j++)
      printf("  ln %s\n", iec_node_name(iec_model_ln_at(m, d, j)));
    for (j = 0; j < iec_model_dataset_count(m, d); j++) {
      char ds[96];
      int k;
      if (iec_model_dataset_item(m, d, j, ds, sizeof(ds)) != IEC_OK) continue;
      printf("  ds %s %s\n", ds, iec_model_dataset_dynamic(m, d, ds) ? "dyn" : "scl");
      for (k = 0; k < iec_model_dataset_member_count(m, d, ds); k++) {
        IecNode *mem = iec_model_dataset_member_at(m, d, ds, k);
        char ref[160];
        if (mem && iec_node_obj_ref(mem, ref, sizeof(ref)) == IEC_OK)
          printf("    %s\n", ref);
      }
    }
  }
  /* BR 缓冲报告，UR 非缓冲。 */
  for (i = 0; i < iec_report_count(m); i++) {
    char ri[96];
    printf("report %s %s", iec_report_buffered(m, i) ? "BR" : "UR", iec_report_id(m, i));
    if (iec_report_item(m, i, ri, sizeof(ri)) == IEC_OK) printf(" %s", ri);
    if (iec_report_datset(m, i)) printf(" %s", iec_report_datset(m, i));
    printf(" confRev=%u ena=%d", (unsigned)iec_report_conf_rev(m, i), iec_report_enabled(m, i));
    {
      IecRcbInfo ri;
      if (iec_report_info(m, i, &ri) == IEC_OK)
        printf(" bufTm=%u intgPd=%u trg=0x%x", ri.buf_tm, ri.intg_pd, (unsigned)ri.trgops);
    }
    printf("\n");
  }
  for (i = 0; i < iec_goose_count(m); i++) {
    char gi[96];
    printf("goose %s", iec_goose_id(m, i) ? iec_goose_id(m, i) : "");
    if (iec_goose_item(m, i, gi, sizeof(gi)) == IEC_OK) printf(" %s", gi);
    if (iec_goose_datset(m, i)) printf(" %s", iec_goose_datset(m, i));
    printf(" confRev=%u ena=%d", (unsigned)iec_goose_conf_rev(m, i), iec_goose_enabled(m, i));
    {
      IecGoCbInfo gi;
      if (iec_goose_info(m, i, &gi) == IEC_OK) printf(" min=%u max=%u", gi.min_ms, gi.max_ms);
    }
    printf("\n");
  }
  for (i = 0; i < iec_sv_count(m); i++) {
    char si[96];
    printf("sv %s", iec_sv_id(m, i) ? iec_sv_id(m, i) : "");
    if (iec_sv_item(m, i, si, sizeof(si)) == IEC_OK) printf(" %s", si);
    if (iec_sv_datset(m, i)) printf(" %s", iec_sv_datset(m, i));
    printf(" confRev=%u ena=%d smpRate=%u noASDU=%d", (unsigned)iec_sv_conf_rev(m, i), iec_sv_enabled(m, i),
           (unsigned)iec_sv_smp_rate(m, i), iec_sv_noasdu(m, i));
    {
      IecSvCbInfo si;
      if (iec_sv_info(m, i, &si) == IEC_OK) printf(" smpSynch=%u opt=0x%x", si.smp_synch, (unsigned)si.optflds);
    }
    printf("\n");
  }
  for (i = 0; i < iec_lcb_count(m); i++) {
    char li[96];
    printf("lcb %s", iec_lcb_id(m, i) ? iec_lcb_id(m, i) : "");
    if (iec_lcb_item(m, i, li, sizeof(li)) == IEC_OK) printf(" %s", li);
    if (iec_lcb_datset(m, i)) printf(" %s", iec_lcb_datset(m, i));
    printf(" ena=%d", iec_lcb_enabled(m, i));
    {
      IecLcbInfo lb;
      if (iec_lcb_info(m, i, &lb) == IEC_OK) printf(" trg=0x%x intgPd=%u", (unsigned)lb.trgops, lb.intg_pd);
    }
    printf("\n");
  }
  /* 发 GOOSE：挂钩 → 使能 → tick。发采样值：挂钩 → publish。不打开网卡。 */
  if (iec_goose_count(m) > 0) {
    iec_goose_set_hook(m, demo_on_frame, &g_goose_frames);
    if (iec_goose_enable(m, 0, 1) == IEC_OK) iec_goose_tick(m, 1);
    printf("goose frames %d\n", g_goose_frames);
  }
  if (iec_sv_count(m) > 0) {
    iec_sv_set_hook(m, demo_on_frame, &g_sv_frames);
    if (iec_sv_publish(m, 0) == IEC_OK) printf("sv frames %d\n", g_sv_frames);
    else printf("sv publish skipped\n");
  }
  iec_model_destroy(m); /* 释放模型及报告缓冲、日志副本 */
  return 0;
}
