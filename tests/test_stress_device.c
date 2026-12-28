/* test_stress.c：装置侧压力线程。 */
/* 压力测试：每个公开接口至少调用 100000 次。
   进程内接口 16 线程同时跑（每线程 6250 次）。
   MMS 接口 16 条并发关联（本库同时关联上限 IEC_MMS_ASSOC_MAX=16），每条 6250 次。
   同一模型不跨线程写；装置侧每线程一份模型。 */
#include "iec61850/iec61850.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <pthread.h>
#endif

#define NCALL 100000  /* 每个接口的调用次数。 */
#define NTHR 16  /* 并发线程数。 */
#define PER (NCALL / NTHR)  /* 每个线程的调用次数。 */

static atomic_int g_fail;
static const char *g_path;

/* 条件不成立时记下失败。 */
static void hit(int cond, const char *msg) {
  if (!cond) {
    fprintf(stderr, "FAIL %s\n", msg);
    atomic_fetch_add(&g_fail, 1);
  }
}

/* 库把日志交给这里，测试程序再决定是否打印。 */
static void on_log(void *u, int level, const char *api, const char *file, int line, const char *msg) {
  (void)u;
  (void)level;
  (void)api;
  (void)file;
  (void)line;
  (void)msg;
}

#ifdef _WIN32
static unsigned __stdcall serve(void *p) {
  IecServer *s = (IecServer *)p;
  while (iec_server_running(s)) iec_server_poll(s, 0);
  return 0;
}
#else
/* 服务端线程，循环 poll，直到 request_stop。 */
static void *serve(void *p) {
  IecServer *s = (IecServer *)p;
  while (iec_server_running(s)) iec_server_poll(s, 0);
  return NULL;
}
#endif

typedef struct DevCtx {
  int id; /* 标识。 */
} DevCtx;

typedef struct MmsCtx {
  uint16_t port; /* TCP 端口。 */
  int id; /* 标识。 */
} MmsCtx;

/* GOOSE/SV 发帧钩子：记下最近一帧供 decode。 */
static void on_frame(void *u, const uint8_t *f, size_t n) {
  uint8_t *dst = (uint8_t *)u;
  size_t cap = 1600;
  if (!dst || !f) return;
  if (n > cap) n = cap;
  memcpy(dst + 2, f, n);
  dst[0] = (uint8_t)(n >> 8);
  dst[1] = (uint8_t)n;
}

/* 装置侧：每线程独立模型，覆盖叶子、控制、定值、报告、GOOSE/SV、日志、文件。 */
#ifdef _WIN32
static unsigned __stdcall device_worker(void *p) {
#else
/* 压力测试里装置侧轮询线程。 */
static void *device_worker(void *p) {
#endif
  DevCtx *cx = (DevCtx *)p;
  IecModel *m = iec_model_create();
  IecNode *st, *mx, *sg, *vis, *u, *db, *q;
  IecCtlCmd cmd;
  IecTrk trk;
  IecRptPdu rp;
  uint8_t utc[8], buf[2048], frame[1602], alld[512];
  char visbuf[80], goid[80];
  size_t n = 0;
  int i, v = 0, br = 0, cause = 0, bl = 0;
  int32_t iv = 0, amp = 0;
  uint32_t uv = 0, bits = 0, qv = 0, stn = 0, sq = 0;
  float fv = 0;
  double dv = 0;
  uint16_t q16 = 0;
  (void)cx;
  hit(m && iec_model_load_file(m, g_path) == IEC_OK, "iec_model_load_file");
  st = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  mx = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
  sg = iec_model_find(m, "DEMOLD0/LLN0.SetA.setVal");
  vis = iec_model_find(m, "DEMOLD0/LLN0.SetS.setVal");
  u = iec_model_find(m, "DEMOLD0/LLN0.SetU.setVal");
  db = iec_model_find(m, "DEMOLD0/CSWI1.Pos.stVal");
  q = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.q");
  hit(st && mx && sg, "find leaves");
  for (i = 0; i < iec_report_count(m); i++)
    if (iec_report_buffered(m, i)) br = i;
  iec_goose_set_hook(m, on_frame, frame);
  iec_sv_set_hook(m, on_frame, frame);
  iec_model_set_data_hook(m, NULL, NULL);
  iec_control_set_handler(m, NULL, NULL);
  iec_node_set_int(iec_model_find(m, "DEMOLD0/LLN0.Mod.ctlModel"), IEC_CTL_DIRECT_NORMAL);
  memset(&cmd, 0, sizeof(cmd));
  cmd.service = IEC_CTL_OPERATE;
  cmd.int_valid = 1;
  cmd.int_value = 2;
  cmd.client_id = 1;
  cmd.or_len = 1;
  cmd.or_ident[0] = 7;
  for (i = 0; i < PER; i++) {
    hit(iec_version() != NULL, "iec_version");
    hit(iec_comm_profiles() != NULL, "iec_comm_profiles");
    hit(iec_fc_name(IEC_FC_ST)[0] != 0, "iec_fc_name");
    hit(iec_kind_name(IEC_KIND_BOOL)[0] != 0, "iec_kind_name");
    hit(iec_strerror(IEC_OK) != NULL, "iec_strerror");
    hit(iec_log_level_name(IEC_LOG_ERROR) != NULL, "iec_log_level_name");
    (void)iec_log_level();
    iec_time_now(utc);
    iec_time_from_unix(1, 0, 0, utc);
    (void)iec_time_to_unix(utc);
    iec_time_set_quality(utc, 0, 0, 0, 10);
    (void)iec_time_accuracy(utc);
    (void)iec_time_not_sync(utc);
    (void)iec_mono_ms();
    hit(iec_model_domain_count(m) > 0, "iec_model_domain_count");
    hit(iec_model_domain_name(m, 0) != NULL, "iec_model_domain_name");
    hit(iec_model_ln_count(m, "DEMOLD0") == 5, "iec_model_ln_count");
    hit(iec_model_ln_at(m, "DEMOLD0", 0) != NULL, "iec_model_ln_at");
    (void)iec_model_ln_at(m, "DEMOLD0", 5);
    (void)iec_model_ln_count(m, NULL);
    hit(iec_model_dataset_count(m, "DEMOLD0") == 1, "iec_model_dataset_count");
    {
      char dsitem[64];
      hit(iec_model_dataset_item(m, "DEMOLD0", 0, dsitem, sizeof(dsitem)) == IEC_OK, "iec_model_dataset_item");
      (void)iec_model_dataset_item(m, "DEMOLD0", 1, dsitem, sizeof(dsitem));
      (void)iec_model_dataset_count(m, NULL);
      hit(iec_model_dataset_member_count(m, "DEMOLD0", "LLN0$dsMeas") == 2, "iec_model_dataset_member_count");
      hit(iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$dsMeas", 0) != NULL, "iec_model_dataset_member_at");
      (void)iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$dsMeas", 2);
      (void)iec_model_dataset_member_count(m, NULL, "LLN0$dsMeas");
      hit(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$dsMeas") == 0, "iec_model_dataset_dynamic");
      (void)iec_model_dataset_dynamic(m, NULL, "LLN0$nope");
      (void)iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsMeas", NULL, 0);
      (void)iec_model_dataset_delete(m, "DEMOLD0", "LLN0$dsMeas");
      {
        uint8_t dsbuf[256];
        size_t dsn = 0;
        (void)iec_model_dataset_read(m, "DEMOLD0", "LLN0$dsMeas", dsbuf, sizeof(dsbuf), &dsn);
        (void)iec_model_dataset_write(m, "DEMOLD0", "LLN0$dsMeas", dsbuf, dsn);
        {
          char names[16384], kind[16];
          uint8_t all[1024];
          size_t an = 0;
          (void)iec_model_names(m, "DEMOLD0", IEC_NAME_VAR, names, sizeof(names));
          (void)iec_model_ln_dir(m, "DEMOLD0", names, sizeof(names));
          (void)iec_model_data_def(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal", kind, sizeof(kind));
          (void)iec_model_read_all(m, "DEMOLD0", "GGIO1", all, sizeof(all), &an);
          (void)iec_model_all_cb(m, "DEMOLD0", "LLN0", names, sizeof(names));
          (void)iec_control_count(m);
          (void)iec_control_remain_ms(m, "DEMOLD0/CSWI1.Pos");
          {
            int pending = 0;
            uint8_t otm[8];
            (void)iec_control_timed(m, "DEMOLD0/CSWI1.Pos", &pending);
            (void)iec_control_oper_tm(m, "DEMOLD0/CSWI1.Pos", otm);
            (void)iec_control_timed_remain_s(m, "DEMOLD0/CSWI1.Pos");
            {
              int cm = 0;
              uint16_t sq = 0;
              (void)iec_control_model(m, "DEMOLD0/CSWI1.Pos", &cm);
              (void)iec_node_sub_on(st);
              (void)iec_node_sub_quality(st, &sq);
            }
            (void)iec_file_obtain(m, "no.cfg", "dst.cfg");
          }
          {
            char vendor[32], mdl[32], rev[48], mem[160];
            uint32_t logical = 0, physical = 0, entries = 0;
            int idx = 0;
            (void)iec_model_identify(m, vendor, sizeof(vendor), mdl, sizeof(mdl), rev, sizeof(rev));
            (void)iec_model_status(m, &logical, &physical);
            (void)iec_goose_ref(m, "DEMOLD0", "LLN0$GO$gcb", 0, mem, sizeof(mem));
            (void)iec_goose_element(m, "DEMOLD0", "LLN0$GO$gcb", mem, &idx);
            (void)iec_sv_ref(m, "DEMOLD0", "LLN0$MS$svcb", 0, mem, sizeof(mem));
            (void)iec_sv_element(m, "DEMOLD0", "LLN0$MS$svcb", mem, &idx);
            (void)iec_model_ds_ref(m, "DEMOLD0", "LLN0$RP$urcb01", 0, mem, sizeof(mem));
            (void)iec_model_ds_element(m, "DEMOLD0", "LLN0$RP$urcb01", mem, &idx);
            (void)iec_log_status(m, "LLN0", &entries);
          }
        }
      }
    }
    hit(iec_model_ied_name(m) != NULL, "iec_model_ied_name");
    hit(iec_model_ap_name(m) != NULL, "iec_model_ap_name");
    (void)iec_model_scl_edition(m);
    hit(iec_model_edition_name(m)[0] != 0, "iec_model_edition_name");
    hit(iec_edition_from_name("Ed2.1") == IEC_EDITION_2_1, "iec_edition_from_name");
    hit(iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SUBMON) != 0, "iec_edition_has");
    hit(iec_model_edition_has(m, IEC_FEAT_GOOSE_FIXED) != 0, "iec_model_edition_has");
    (void)iec_model_ld_loc(m, "DEMOLD0");
    (void)iec_model_ld_health(m, "DEMOLD0");
    (void)iec_goose_enable(m, 0, 0);
    (void)iec_goose_set_fixed(m, 0, -1);
    (void)iec_goose_enable(m, 0, 1);
    (void)iec_goose_fixed(m, 0);
    (void)iec_sv_enable(m, 0, 0);
    (void)iec_sv_set_fixed(m, 0, -1);
    (void)iec_sv_enable(m, 0, 1);
    (void)iec_sv_fixed(m, 0);
    hit(iec_edition_features(IEC_EDITION_2)[0] != 0, "iec_edition_features");
    hit(iec_edition_feat_name(IEC_FEAT_SIM)[0] != 0, "iec_edition_feat_name");
    (void)iec_model_sim_active(m);
    (void)iec_report_set_resv_excl(m, 0, 0);
    hit(iec_edition_ns(IEC_EDITION_1)[0] != 0, "iec_edition_ns");
    hit(iec_model_scl_version(m) != NULL, "iec_model_scl_version");
    hit(iec_model_scl_revision(m) != NULL, "iec_model_scl_revision");
    hit(iec_model_scl_ns_version(m) != NULL, "iec_model_scl_ns_version");
    hit(iec_model_set_identify(m, "v", "m", "r") == IEC_OK, "iec_model_set_identify");
    hit(iec_node_name(st) != NULL, "iec_node_name");
    (void)iec_node_kind(st);
    hit(iec_node_fc(st) != NULL, "iec_node_fc");
    (void)iec_node_child(st);
    {
      IecNode *arr = iec_model_find(m, "DEMOLD0/GGIO1.AnIn2.cVal");
      hit(iec_node_child_count(arr) == 4, "iec_node_child_count");
      hit(iec_node_child_at(arr, 0) != NULL, "iec_node_child_at");
      (void)iec_node_child_at(arr, 4);
      hit(iec_node_child_named(arr, "0") != NULL, "iec_node_child_named");
      (void)iec_node_child_named(arr, "nope");
      {
        char ref[160];
        hit(iec_node_obj_ref(st, ref, sizeof(ref)) == IEC_OK, "iec_node_obj_ref");
        (void)iec_node_obj_ref(arr, ref, sizeof(ref));
        hit(iec_node_mms_item(st, ref, sizeof(ref)) == IEC_OK, "iec_node_mms_item");
        (void)iec_node_mms_item(arr, ref, sizeof(ref));
        {
          IecNode *got = NULL;
          char fcs[8];
          hit(iec_model_lookup_mms(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &got, fcs, sizeof(fcs)) == IEC_OK,
              "iec_model_lookup_mms");
          (void)iec_model_lookup_mms(m, "DEMOLD0", "NOPE$ST$x", &got, fcs, sizeof(fcs));
        }
      }
    }
    (void)iec_node_next(st);
    (void)iec_node_parent(st);
    hit(iec_node_set_bool(st, i & 1) == IEC_OK, "iec_node_set_bool");
    hit(iec_node_get_bool(st, &v) == IEC_OK, "iec_node_get_bool");
    hit(iec_comm_ready() == IEC_OK, "iec_comm_ready");
    hit(iec_node_set_int(iec_model_find(m, "DEMOLD0/LLN0.Beh.stVal"), i) == IEC_OK, "iec_node_set_int");
    hit(iec_node_get_int(iec_model_find(m, "DEMOLD0/LLN0.Beh.stVal"), &iv) == IEC_OK, "iec_node_get_int");
    hit(iec_node_set_int(iec_model_find(m, "DEMOLD0/LLN0.Beh.stVal"), IEC_BEH_ON) == IEC_OK, "beh restore on");
    hit(iec_model_ld_beh(m, "DEMOLD0") == IEC_BEH_ON, "iec_model_ld_beh");
    (void)iec_model_ld_mod(m, "DEMOLD0");
    if (u) {
      hit(iec_node_set_uint(u, (uint32_t)i) == IEC_OK, "iec_node_set_uint");
      hit(iec_node_get_uint(u, &uv) == IEC_OK, "iec_node_get_uint");
    }
    hit(iec_node_set_float(mx, (float)i) == IEC_OK, "iec_node_set_float");
    hit(iec_node_get_float(mx, &fv) == IEC_OK, "iec_node_get_float");
    {
      IecNode *d64 = iec_model_find(m, "DEMOLD0/GGIO1.AnIn3.mag");
      if (d64) {
        hit(iec_node_set_double(d64, (double)i) == IEC_OK, "iec_node_set_double");
        hit(iec_node_get_double(d64, &dv) == IEC_OK, "iec_node_get_double");
      }
    }
    if (db) {
      hit(iec_node_set_bitstr(db, 2, 2) == IEC_OK, "iec_node_set_bitstr");
      hit(iec_node_get_bitstr(db, &bits, &bl) == IEC_OK, "iec_node_get_bitstr");
      hit(iec_node_substitute_bitstr(db, 1, 1, 2, 0) == IEC_OK, "iec_node_substitute_bitstr");
      hit(iec_node_substitute_bitstr(db, 0, 0, 2, 0) == IEC_OK, "iec_node_substitute_bitstr_off");
    }
    if (vis) hit(iec_node_set_vis(vis, "s") == IEC_OK, "iec_node_set_vis");
    if (vis) hit(iec_node_vis(vis) != NULL, "iec_node_vis");
    {
      IecNode *oid = iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.orIdent");
      IecNode *tm = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.t");
      uint8_t o[8], u[8];
      size_t on = 0;
      if (oid) {
        hit(iec_node_octet_max(oid) == 64, "iec_node_octet_max");
        hit(iec_node_set_octet(oid, (const uint8_t *)"ab", 2) == IEC_OK, "iec_node_set_octet");
        hit(iec_node_get_octet(oid, o, sizeof(o), &on) == IEC_OK, "iec_node_get_octet");
        hit(iec_node_substitute_octet(oid, 1, (const uint8_t *)"ab", 2, 0) == IEC_OK, "iec_node_substitute_octet");
        hit(iec_node_substitute_octet(oid, 0, NULL, 0, 0) == IEC_OK, "iec_node_substitute_octet_off");
      }
      iec_time_now(u);
      if (tm) {
        hit(iec_node_set_utc(tm, u) == IEC_OK, "iec_node_set_utc");
        hit(iec_node_get_utc(tm, o) == IEC_OK, "iec_node_get_utc");
        hit(iec_node_substitute_utc(tm, 1, u, 0) == IEC_OK, "iec_node_substitute_utc");
        hit(iec_node_substitute_utc(tm, 0, NULL, 0) == IEC_OK, "iec_node_substitute_utc_off");
      }
    }
    (void)iec_control_select_value(m, "DEMOLD0/CSWI1.Pos", &cmd, &cause);
    if (q) {
      hit(iec_node_set_quality(q, 0) == IEC_OK, "iec_node_set_quality");
      hit(iec_node_get_quality(q, &q16) == IEC_OK, "iec_node_get_quality");
      hit(iec_node_set_qbit(q, IEC_Q_TEST, 1) == IEC_OK, "iec_node_set_qbit");
    }
    hit(iec_node_substitute_bool(st, 1, 1, 0) == IEC_OK, "iec_node_substitute_bool");
    hit(iec_node_substitute_bool(st, 0, 0, 0) == IEC_OK, "iec_node_substitute_bool_off");
    hit(iec_node_substitute_int(iec_model_find(m, "DEMOLD0/LLN0.Beh.stVal"), 0, 0, 0) == IEC_OK,
        "iec_node_substitute_int");
    hit(iec_node_substitute_float(mx, 0, 0, 0) == IEC_OK, "iec_node_substitute_float");
    if (vis) hit(iec_node_substitute_vis(vis, 0, "x", 0) == IEC_OK, "iec_node_substitute_vis");
    {
      IecNode *u8 = iec_model_find(m, "DEMOLD0/GGIO1.NamU.setVal");
      if (u8) {
        hit(iec_node_substitute_utf8(u8, 1, "u", 0) == IEC_OK, "iec_node_substitute_utf8");
        hit(iec_node_substitute_utf8(u8, 0, NULL, 0) == IEC_OK, "iec_node_substitute_utf8_off");
      }
    }
    if (u) hit(iec_node_substitute_uint(u, 0, 0, 0) == IEC_OK, "iec_node_substitute_uint");
    {
      IecNode *i64n = iec_model_find(m, "DEMOLD0/GGIO1.Int64.setVal");
      IecNode *i128n = iec_model_find(m, "DEMOLD0/GGIO1.Int128.setVal");
      IecNode *u64n = iec_model_find(m, "DEMOLD0/GGIO1.UInt64.setVal");
      IecNode *u128n = iec_model_find(m, "DEMOLD0/GGIO1.UInt128.setVal");
      if (i64n) {
        hit(iec_node_substitute_int64(i64n, 1, (int64_t)i, 0) == IEC_OK, "iec_node_substitute_int64");
        hit(iec_node_substitute_int64(i64n, 0, 0, 0) == IEC_OK, "iec_node_substitute_int64_off");
      }
      if (i128n) {
        uint8_t b[16];
        memset(b, 0, sizeof(b));
        b[15] = (uint8_t)(i & 0xff);
        hit(iec_node_set_int128(i128n, b) == IEC_OK, "iec_node_set_int128");
        hit(iec_node_get_int128(i128n, b) == IEC_OK, "iec_node_get_int128");
        hit(iec_node_substitute_int128(i128n, 1, b, 0) == IEC_OK, "iec_node_substitute_int128");
        hit(iec_node_substitute_int128(i128n, 0, NULL, 0) == IEC_OK, "iec_node_substitute_int128_off");
      }
      if (u64n) {
        hit(iec_node_substitute_uint64(u64n, 1, (uint64_t)i, 0) == IEC_OK, "iec_node_substitute_uint64");
        hit(iec_node_substitute_uint64(u64n, 0, 0, 0) == IEC_OK, "iec_node_substitute_uint64_off");
      }
      if (u128n) {
        uint8_t b[16];
        memset(b, 0, sizeof(b));
        b[15] = (uint8_t)(i & 0xff);
        hit(iec_node_set_uint128(u128n, b) == IEC_OK, "iec_node_set_uint128");
        hit(iec_node_get_uint128(u128n, b) == IEC_OK, "iec_node_get_uint128");
        hit(iec_node_substitute_uint128(u128n, 1, b, 0) == IEC_OK, "iec_node_substitute_uint128");
        hit(iec_node_substitute_uint128(u128n, 0, NULL, 0) == IEC_OK, "iec_node_substitute_uint128_off");
      }
    }
    {
      IecNode *d64 = iec_model_find(m, "DEMOLD0/GGIO1.AnIn3.mag");
      if (d64) {
        hit(iec_node_substitute_double(d64, 1, (double)i, 0) == IEC_OK, "iec_node_substitute_double");
        hit(iec_node_substitute_double(d64, 0, 0, 0) == IEC_OK, "iec_node_substitute_double_off");
      }
    }
    iec_model_set_sim(m, i & 1);
    (void)iec_model_sim(m);
    cmd.int_value = 1 + (i & 1); /* 交替目标位置，避免 Position-reached */
    hit(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &cmd, &cause) == IEC_OK, "iec_control_operate");
    (void)iec_control_select(m, "DEMOLD0/CSWI1.Pos", 1, 0, &cause);
    (void)iec_control_cancel(m, "DEMOLD0/CSWI1.Pos", 1, &cause);
    iec_control_tick(m, (uint32_t)i);
    hit(iec_trk_last(m, &trk) == IEC_OK, "iec_trk_last");
    hit(iec_sg_select_edit(m, 1) == IEC_OK, "iec_sg_select_edit");
    hit(iec_sg_set_bool(m, "DEMOLD0/LLN0.SetA.setVal", i & 1) == IEC_OK, "iec_sg_set_bool");
    hit(iec_sg_set_int(m, "DEMOLD0/LLN0.SetI.setVal", i) == IEC_OK, "iec_sg_set_int");
    hit(iec_sg_set_float(m, "DEMOLD0/LLN0.SetF.setVal", 1.0f) == IEC_OK, "iec_sg_set_float");
    hit(iec_sg_set_vis(m, "DEMOLD0/LLN0.SetS.setVal", "g") == IEC_OK, "iec_sg_set_vis");
    hit(iec_sg_set_uint(m, "DEMOLD0/LLN0.SetU.setVal", 3) == IEC_OK, "iec_sg_set_uint");
    hit(iec_sg_set_int64(m, "DEMOLD0/LLN0.SetI64.setVal", (int64_t)i) == IEC_OK, "iec_sg_set_int64");
    hit(iec_sg_set_uint64(m, "DEMOLD0/LLN0.SetU64.setVal", (uint64_t)i) == IEC_OK, "iec_sg_set_uint64");
    hit(iec_sg_set_double(m, "DEMOLD0/LLN0.SetF64.setVal", 1.5) == IEC_OK, "iec_sg_set_double");
    hit(iec_sg_set_utf8(m, "DEMOLD0/LLN0.SetUs.setVal", "u") == IEC_OK, "iec_sg_set_utf8");
    {
      uint8_t tu[8];
      memset(tu, 0, 8);
      tu[3] = (uint8_t)(i & 255);
      hit(iec_sg_set_utc(m, "DEMOLD0/LLN0.SetT.setVal", tu) == IEC_OK, "iec_sg_set_utc");
    }
    {
      uint8_t ob[8];
      memset(ob, 1, 8);
      hit(iec_sg_set_octet(m, "DEMOLD0/LLN0.SetB.setVal", ob, 8) == IEC_OK, "iec_sg_set_octet");
    }
    {
      uint8_t be[16];
      memset(be, 0, 16);
      be[0] = (uint8_t)(i & 127);
      be[15] = (uint8_t)i;
      hit(iec_sg_set_int128(m, "DEMOLD0/LLN0.SetI128.setVal", be) == IEC_OK, "iec_sg_set_int128");
      be[0] = (uint8_t)((i & 127) | 0x80);
      hit(iec_sg_set_uint128(m, "DEMOLD0/LLN0.SetU128.setVal", be) == IEC_OK, "iec_sg_set_uint128");
      hit(iec_sg_set_bitstr(m, "DEMOLD0/LLN0.SetChk.setVal", (uint32_t)(i & 3), 2) == IEC_OK, "iec_sg_set_bitstr");
    }
    hit(iec_sg_confirm(m) == IEC_OK, "iec_sg_confirm");
    hit(iec_sg_select_active(m, 1) == IEC_OK, "iec_sg_select_active");
    hit(iec_sg_get_bool(m, "DEMOLD0/LLN0.SetA.setVal", &v) == IEC_OK, "iec_sg_get_bool");
    hit(iec_sg_get_int(m, "DEMOLD0/LLN0.SetI.setVal", &iv) == IEC_OK, "iec_sg_get_int");
    hit(iec_sg_get_float(m, "DEMOLD0/LLN0.SetF.setVal", &fv) == IEC_OK, "iec_sg_get_float");
    hit(iec_sg_get_vis(m, "DEMOLD0/LLN0.SetS.setVal", visbuf, sizeof(visbuf)) == IEC_OK, "iec_sg_get_vis");
    hit(iec_sg_get_uint(m, "DEMOLD0/LLN0.SetU.setVal", &uv) == IEC_OK, "iec_sg_get_uint");
    {
      int64_t z64 = 0;
      hit(iec_sg_get_int64(m, "DEMOLD0/LLN0.SetI64.setVal", &z64) == IEC_OK, "iec_sg_get_int64");
    }
    {
      uint64_t zu64 = 0;
      hit(iec_sg_get_uint64(m, "DEMOLD0/LLN0.SetU64.setVal", &zu64) == IEC_OK, "iec_sg_get_uint64");
    }
    {
      double zd = 0;
      hit(iec_sg_get_double(m, "DEMOLD0/LLN0.SetF64.setVal", &zd) == IEC_OK, "iec_sg_get_double");
    }
    hit(iec_sg_get_utf8(m, "DEMOLD0/LLN0.SetUs.setVal", visbuf, sizeof(visbuf)) == IEC_OK, "iec_sg_get_utf8");
    {
      uint8_t tu[8];
      hit(iec_sg_get_utc(m, "DEMOLD0/LLN0.SetT.setVal", tu) == IEC_OK, "iec_sg_get_utc");
    }
    {
      uint8_t ob[8];
      size_t on = 0;
      hit(iec_sg_get_octet(m, "DEMOLD0/LLN0.SetB.setVal", ob, sizeof(ob), &on) == IEC_OK, "iec_sg_get_octet");
    }
    {
      uint8_t be[16];
      hit(iec_sg_get_int128(m, "DEMOLD0/LLN0.SetI128.setVal", be) == IEC_OK, "iec_sg_get_int128");
      hit(iec_sg_get_uint128(m, "DEMOLD0/LLN0.SetU128.setVal", be) == IEC_OK, "iec_sg_get_uint128");
      {
        uint32_t bits = 0;
        int bl = 0;
        hit(iec_sg_get_bitstr(m, "DEMOLD0/LLN0.SetChk.setVal", &bits, &bl) == IEC_OK, "iec_sg_get_bitstr");
      }
    }
    (void)iec_sg_active(m);
    hit(iec_sg_edit(m) == 1, "iec_sg_edit");
    hit(iec_sg_count(m) == 2, "iec_sg_count");
    {
      uint8_t lt[8];
      hit(iec_sg_last_act(m, lt) == IEC_OK, "iec_sg_last_act");
    }
    hit(iec_sg_reserve(m, 1, 1) == IEC_OK, "iec_sg_reserve");
    hit(iec_sg_resv_tms(m) >= 0, "iec_sg_resv_tms");
    hit(iec_sg_resv_owner(m) == 1, "iec_sg_resv_owner");
    {
      IecSgCbInfo sg;
      hit(iec_sgcb_info(m, &sg) == IEC_OK && sg.num == 2, "iec_sgcb_info");
      (void)iec_sgcb_info(NULL, &sg);
    }
    hit(iec_sg_reserve(m, 0, 1) == IEC_OK, "iec_sg_release");
    hit(iec_sg_resv_owner(m) == 0, "iec_sg_resv_owner_clear");
    hit(iec_report_count(m) > 0, "iec_report_count");
    hit(iec_report_id(m, br) != NULL, "iec_report_id");
    {
      char ritem[64];
      hit(iec_report_item(m, br, ritem, sizeof(ritem)) == IEC_OK, "iec_report_item");
      (void)iec_report_item(m, 5, ritem, sizeof(ritem));
    }
    hit(iec_report_datset(m, br) != NULL, "iec_report_datset");
    (void)iec_report_datset(m, 5);
    hit(iec_report_conf_rev(m, br) != 0, "iec_report_conf_rev");
    (void)iec_report_conf_rev(m, 5);
    (void)iec_report_buffered(m, br);
    hit(iec_report_enable(m, br, 1, 1) == IEC_OK, "iec_report_enable");
    hit(iec_report_enabled(m, br) == 1, "iec_report_enabled");
    (void)iec_report_enabled(m, 5);
    {
      IecRcbInfo ri;
      hit(iec_report_info(m, br, &ri) == IEC_OK && ri.buffered, "iec_report_info");
      (void)iec_report_info(m, 5, &ri);
    }
    {
      int32_t rv = 0;
      (void)iec_report_set_optflds(m, br, IEC_RPT_SEQ);
      (void)iec_report_set_trgops(m, br, 0x26u); /* 含 GI，后面 iec_report_gi 才能成功 */
      (void)iec_report_set_buftm(m, br, 0);
      (void)iec_report_set_intgpd(m, br, 0);
      (void)iec_report_set_rptid(m, br, "x");
      (void)iec_report_set_datset(m, br, "dsMeas");
      (void)iec_report_reserve(m, br, 0, 1);
      (void)iec_report_reserved(m, br, &rv);
    }
    hit(iec_report_set_segment_max(m, br, 900) == IEC_OK, "iec_report_set_segment_max");
    hit(iec_report_gi(m, br) == IEC_OK, "iec_report_gi");
    (void)iec_report_buffered_count(m, br);
    iec_report_tick(m, (uint32_t)i * 10u);
    hit(iec_report_encode(m, br, buf, sizeof(buf), &n) == IEC_OK, "iec_report_encode");
    (void)iec_report_encode_mms(m, br, buf, sizeof(buf), &n);
    (void)iec_report_head_entry(m, br, utc);
    (void)iec_report_sync(m, br, utc);
    (void)iec_report_parse(buf, n, &rp, alld, sizeof(alld), &n);
    {
      uint8_t inclb[32];
      uint8_t rsn[128];
      int nb = 0, nm = 0;
      (void)iec_report_inclusion(buf, n, inclb, sizeof(inclb), &nb);
      (void)iec_report_reason(buf, n, rsn, sizeof(rsn), &nm);
    }
    if ((i & 63) == 0) (void)iec_report_purge(m, br);
    (void)iec_goose_count(m);
    hit(iec_goose_id(m, 0) != NULL, "iec_goose_id");
    (void)iec_goose_id(m, 1);
    {
      char gitem[64];
      hit(iec_goose_item(m, 0, gitem, sizeof(gitem)) == IEC_OK, "iec_goose_item");
      (void)iec_goose_item(m, 1, gitem, sizeof(gitem));
    }
    hit(iec_goose_datset(m, 0) != NULL, "iec_goose_datset");
    (void)iec_goose_datset(m, 1);
    hit(iec_goose_conf_rev(m, 0) != 0, "iec_goose_conf_rev");
    (void)iec_goose_conf_rev(m, 1);
    hit(iec_goose_enable(m, 0, 1) == IEC_OK, "iec_goose_enable");
    hit(iec_goose_enabled(m, 0) == 1, "iec_goose_enabled");
    (void)iec_goose_enabled(m, 1);
    (void)iec_goose_st_num(m, 0);
    (void)iec_goose_sq_num(m, 0);
    (void)iec_goose_st_num(m, 1);
    (void)iec_goose_sq_num(m, 1);
    {
      IecGoCbInfo gi;
      hit(iec_goose_info(m, 0, &gi) == IEC_OK && gi.min_ms == 10, "iec_goose_info");
      (void)iec_goose_info(m, 1, &gi);
    }
    (void)iec_goose_set_min_ms(m, 0, 10);
    (void)iec_goose_set_max_ms(m, 0, 1000);
    (void)iec_goose_set_id(m, 0, "gcb");
    (void)iec_goose_set_datset(m, 0, "dsMeas");
    iec_goose_tick(m, (uint32_t)i * 20u);
    (void)iec_goose_enable(m, 0, 0);
    (void)iec_goose_set_qinq(m, 0, 0);
    (void)iec_goose_enable(m, 0, 1);
    (void)iec_goose_live(m, 0);
    {
      uint8_t mac[6];
      uint8_t prio = 0;
      uint16_t vlan = 0, appid = 0;
      hit(iec_goose_phyaddr(m, 0, mac, &prio, &vlan, &appid) == IEC_OK, "iec_goose_phyaddr");
      hit(iec_goose_set_phyaddr(m, 0, mac, 8, vlan, appid) == IEC_ERR_ARG, "iec_goose_set_phyaddr_prio");
      hit(iec_goose_set_phyaddr(m, 0, mac, prio, vlan, appid) == IEC_ERR_STATE, "iec_goose_set_phyaddr_locked");
    }
    {
      size_t fl = ((size_t)frame[0] << 8) | frame[1];
      if (fl > 14) {
        (void)iec_goose_decode(frame + 2, fl, goid, sizeof(goid), &stn, &sq, &v, &bl);
        (void)iec_goose_alldata(frame + 2, fl, alld, sizeof(alld), &n);
        (void)iec_goose_apply(m, frame + 2, fl);
      }
    }
    (void)iec_sv_count(m);
    hit(iec_sv_id(m, 0) != NULL, "iec_sv_id");
    (void)iec_sv_id(m, 2);
    {
      char sitem[64];
      hit(iec_sv_item(m, 0, sitem, sizeof(sitem)) == IEC_OK, "iec_sv_item");
      (void)iec_sv_item(m, 2, sitem, sizeof(sitem));
    }
    hit(iec_sv_datset(m, 0) != NULL, "iec_sv_datset");
    (void)iec_sv_datset(m, 2);
    hit(iec_sv_conf_rev(m, 0) != 0, "iec_sv_conf_rev");
    (void)iec_sv_conf_rev(m, 2);
    (void)iec_sv_enable(m, 0, 0);
    (void)iec_sv_set_92le(m, 0, 1);
    (void)iec_sv_enable(m, 0, 1);
    (void)iec_sv_92le_pack(&amp, &qv, 1, buf, sizeof(buf), &n);
    (void)iec_sv_92le_get(buf, n, 0, &amp, &qv);
    (void)iec_sv_enable(m, 0, 1);
    hit(iec_sv_enabled(m, 0) == 1, "iec_sv_enabled");
    (void)iec_sv_enabled(m, 2);
    (void)iec_sv_smp_cnt(m, 0);
    (void)iec_sv_smp_cnt(m, 2);
    hit(iec_sv_smp_rate(m, 0) != 0, "iec_sv_smp_rate");
    (void)iec_sv_smp_rate(m, 2);
    (void)iec_sv_smp_mod(m, 0);
    hit(iec_sv_noasdu(m, 0) >= 1, "iec_sv_noasdu");
    (void)iec_sv_noasdu(m, 2);
    {
      IecSvCbInfo si;
      hit(iec_sv_info(m, 0, &si) == IEC_OK && si.smp_rate != 0, "iec_sv_info");
      (void)iec_sv_info(m, 2, &si);
    }
    {
      int on = 0;
      (void)iec_sv_set_smp_rate(m, 0, 80);
      (void)iec_sv_set_id(m, 0, "svcb");
      (void)iec_sv_set_smp_mod(m, 0, 0);
      (void)iec_sv_set_smp_synch(m, 0, 0);
      (void)iec_sv_set_datset(m, 0, "dsMeas");
      (void)iec_sv_reserve(m, 1, 0, 1);
      (void)iec_sv_reserved(m, 1, &on);
    }
    {
      uint8_t mac[6];
      uint8_t prio = 0;
      uint16_t vlan = 0, appid = 0;
      hit(iec_sv_phyaddr(m, 0, mac, &prio, &vlan, &appid) == IEC_OK, "iec_sv_phyaddr");
      hit(iec_sv_set_phyaddr(m, 0, mac, 8, vlan, appid) == IEC_ERR_ARG, "iec_sv_set_phyaddr_prio");
      hit(iec_sv_set_phyaddr(m, 0, mac, prio, vlan, appid) == IEC_ERR_STATE, "iec_sv_set_phyaddr_locked");
    }
    (void)iec_sv_enable(m, 0, 0);
    (void)iec_sv_set_noasdu(m, 0, 1);
    (void)iec_sv_set_opt(m, 0, 0);
    {
      uint8_t gm[8] = {1, 2, 3, 4, 5, 6, 7, 8};
      uint8_t got[8];
      (void)iec_sv_set_gmid(m, 0, gm);
      (void)iec_sv_gmid(m, 0, got);
      (void)iec_sv_set_gmid(m, 0, NULL);
    }
    (void)iec_sv_set_qinq(m, 0, 0);
    (void)iec_sv_enable(m, 0, 1);
    (void)iec_sv_capture(m, 0);
    (void)iec_sv_publish(m, 0);
    {
      size_t fl = ((size_t)frame[0] << 8) | frame[1];
      if (fl > 14) {
        {
          uint16_t smp = 0;
          const uint8_t *sample = NULL;
          size_t sl = 0;
          (void)iec_sv_decode(frame + 2, fl, goid, sizeof(goid), &smp, &sample, &sl);
        }
        (void)iec_sv_decode_n(frame + 2, fl, NULL, 0, &v);
        (void)iec_sv_alldata(frame + 2, fl, alld, sizeof(alld), &n);
        (void)iec_sv_apply(m, frame + 2, fl);
      }
    }
    (void)iec_sv_live(m, 0);
    {
      uint8_t dstm[6], srcm[6], eth[128], apdu[8];
      uint16_t vo = 0, vi = 0, appid = 0;
      uint8_t pr = 0;
      int sim = 0;
      const uint8_t *body = NULL;
      size_t bn = 0, off = 0, elen;
      memset(apdu, 0, sizeof(apdu));
      hit(iec_parse_mac("01-0C-CD-01-00-01", dstm) == 0, "iec_parse_mac");
      hit(iec_parse_mac("00:01:02:03:04:05", srcm) == 0, "iec_parse_mac2");
      hit(iec_parse_appid("0x0001", &appid) == 0, "iec_parse_appid");
      elen = iec_eth_apdu(eth, sizeof(eth), dstm, srcm, 1, 4, 10, IEC_ETH_GOOSE, 0x0001, apdu, sizeof(apdu), 0);
      hit(elen > 0, "iec_eth_apdu");
      hit(iec_eth_vlans(eth, elen, &vo, &vi, &pr) >= 1, "iec_eth_vlans");
      hit(iec_eth_tci(eth, elen, &vo, &vi) >= 1, "iec_eth_tci");
      hit(iec_eth_macs(eth, elen, dstm, srcm) == 0, "iec_eth_macs");
      hit(iec_eth_find(eth, elen, IEC_ETH_GOOSE, &off) == 0, "iec_eth_find");
      hit(iec_eth_apdu_body(eth, elen, IEC_ETH_GOOSE, &body, &bn) == 0, "iec_eth_apdu_body");
      hit(iec_eth_92hdr(eth, elen, IEC_ETH_GOOSE, &appid, &sim) == 0, "iec_eth_92hdr");
      elen = iec_eth_apdu_qinq(eth, sizeof(eth), dstm, srcm, 1, 4, 10, 100, IEC_ETH_SV, 0x4000, apdu, sizeof(apdu), 1);
      hit(elen > 0 && iec_eth_vlans(eth, elen, &vo, &vi, &pr) == 2, "iec_eth_apdu_qinq");
    }
    hit(iec_lcb_count(m) == 1, "iec_lcb_count");
    hit(iec_lcb_id(m, 0) != NULL, "iec_lcb_id");
    (void)iec_lcb_id(m, 1);
    {
      char litem[64];
      hit(iec_lcb_item(m, 0, litem, sizeof(litem)) == IEC_OK, "iec_lcb_item");
      (void)iec_lcb_item(m, 1, litem, sizeof(litem));
    }
    hit(iec_lcb_datset(m, 0) != NULL, "iec_lcb_datset");
    (void)iec_lcb_datset(m, 1);
    hit(iec_lcb_enabled(m, 0) == 1, "iec_lcb_enabled");
    (void)iec_lcb_enabled(m, 1);
    hit(iec_lcb_enable(m, 0, 1) == IEC_OK, "iec_lcb_enable");
    {
      IecLcbInfo lb;
      hit(iec_lcb_info(m, 0, &lb) == IEC_OK && lb.enabled, "iec_lcb_info");
      (void)iec_lcb_info(m, 1, &lb);
    }
    (void)iec_lcb_set_trgops(m, 0, 0x06u);
    (void)iec_lcb_set_intgpd(m, 0, 0);
    (void)iec_lcb_set_buftm(m, 0, 0);
    (void)iec_lcb_set_datset(m, 0, "dsMeas");
    (void)iec_lcb_set_logref(m, 0, "LLN0");
    (void)iec_lcb_set_optflds(m, 0, 0);
    hit(iec_log_write(m, "General", "e") == IEC_OK, "iec_log_write");
    (void)iec_log_count(m, "General");
    {
      char logbuf[128];
      (void)iec_log_read(m, "General", logbuf, sizeof(logbuf));
      (void)iec_log_names(m, logbuf, sizeof(logbuf));
      (void)iec_log_by_time(m, "General", 0, 0xffffffffu, logbuf, sizeof(logbuf));
    }
    hit(iec_file_add(m, "f.bin", "x", 1) == IEC_OK, "iec_file_add");
    {
      char fdir[128];
      uint32_t sz = 0;
      (void)iec_file_count(m);
      (void)iec_file_dir(m, fdir, sizeof(fdir));
      (void)iec_file_attr(m, "f.bin", &sz, NULL);
    }
    {
      const uint8_t *fd = NULL;
      size_t fl = 0;
      hit(iec_file_get(m, "f.bin", &fd, &fl) == IEC_OK, "iec_file_get");
    }
    (void)iec_file_rename(m, "f.bin", "g.bin");
    (void)iec_file_delete(m, "g.bin");
    iec_runtime_tick(m, (uint32_t)i);
    (void)iec_tls_supported();
  }
  iec_report_purge(m, br);
  iec_model_destroy(m);
#ifdef _WIN32
  return 0;
#else
  return NULL;
#endif
}

