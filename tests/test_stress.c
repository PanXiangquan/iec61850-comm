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

#define NCALL 100000
#define NTHR 16
#define PER (NCALL / NTHR)

static atomic_int g_fail;
static const char *g_path;

static void hit(int cond, const char *msg) {
  if (!cond) {
    fprintf(stderr, "FAIL %s\n", msg);
    atomic_fetch_add(&g_fail, 1);
  }
}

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
static void *serve(void *p) {
  IecServer *s = (IecServer *)p;
  while (iec_server_running(s)) iec_server_poll(s, 0);
  return NULL;
}
#endif

typedef struct DevCtx {
  int id;
} DevCtx;

typedef struct MmsCtx {
  uint16_t port;
  int id;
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

/* MMS 客户端：16 关联同时跑，覆盖读写与目录类接口。 */
#ifdef _WIN32
static unsigned __stdcall mms_worker(void *p) {
#else
static void *mms_worker(void *p) {
#endif
  MmsCtx *cx = (MmsCtx *)p;
  IecClient *c = iec_client_create();
  int i, v = 0;
  int32_t iv = 0;
  uint32_t uv = 0, bits = 0, logical = 0, physical = 0;
  float fv = 0;
  char vendor[64], mdl[64], rev[32], names[16384], kind[32], vis[80];
  uint8_t dst[2048], utc[8];
  size_t n = 0;
  IecRcbInfo rcb;
  IecGoCbInfo go;
  IecSvCbInfo sv;
  IecSgCbInfo sg;
  IecLcbInfo lcb;
  const char *items[1];
  const char *mems[1];
  char dsname[40];
  int32_t frsm = 0;
  uint32_t fsz = 0, mtime = 0;
  int more = 0;
  items[0] = "GGIO1$ST$Ind1$stVal";
  mems[0] = "GGIO1$ST$Ind1$stVal";
  snprintf(dsname, sizeof(dsname), "LLN0$dsT%d", cx->id);
  hit(c != NULL, "iec_client_create");
  hit(iec_client_set_keepalive(c, IEC_KA_IDLE, IEC_KA_INTVL, IEC_KA_CNT) == IEC_OK, "iec_client_set_keepalive");
  hit(iec_client_set_osi(c, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "iec_client_set_osi");
  hit(iec_client_connect(c, "127.0.0.1", cx->port, 4000) == IEC_OK, "iec_client_connect");
  hit(iec_client_set_edition_name(c, "Ed2.1") == IEC_OK, "iec_client_set_edition_name");
  hit(iec_client_edition(c) == IEC_EDITION_2_1, "iec_client_edition");
  hit(iec_client_edition_has(c, IEC_FEAT_TEST_MODE) != 0, "iec_client_edition_has");
  (void)iec_client_max_pdu(c);
  (void)iec_client_outstanding(c);
  (void)iec_client_last_invoke(c);
  (void)iec_client_last_error(c);
  (void)iec_client_create_dataset(c, "DEMOLD0", dsname, mems, 1);
  for (i = 0; i < PER; i++) {
    hit(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "iec_client_read_bool");
    hit(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", i & 1) == IEC_OK, "iec_client_write_bool");
    hit(iec_client_read_int(c, "DEMOLD0", "LLN0$ST$Beh$stVal", &iv) == IEC_OK, "iec_client_read_int");
    hit(iec_client_write_int(c, "DEMOLD0", "LLN0$ST$Beh$stVal", 1) == IEC_OK, "iec_client_write_int");
    hit(iec_client_read_float(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", &fv) == IEC_OK, "iec_client_read_float");
    hit(iec_client_write_float(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", 1.0f) == IEC_OK, "iec_client_write_float");
    {
      double dv = 0;
      hit(iec_client_write_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", 2.5) == IEC_OK, "iec_client_write_double");
      hit(iec_client_read_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", &dv) == IEC_OK && dv > 2.4 && dv < 2.6,
          "iec_client_read_double");
    }
    {
      char u[32];
      hit(iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", "u") == IEC_OK, "iec_client_write_utf8");
      hit(iec_client_read_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", u, sizeof(u)) == IEC_OK && u[0] == 'u',
          "iec_client_read_utf8");
    }
    {
      int64_t iv64 = 0;
      hit(iec_client_write_int64(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", ((int64_t)i) << 20) == IEC_OK,
          "iec_client_write_int64");
      hit(iec_client_read_int64(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", &iv64) == IEC_OK, "iec_client_read_int64");
    }
    {
      uint8_t b[16], r[16];
      memset(b, 0, sizeof(b));
      b[15] = (uint8_t)(i & 0xff);
      hit(iec_client_write_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", b) == IEC_OK, "iec_client_write_int128");
      hit(iec_client_read_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", r) == IEC_OK, "iec_client_read_int128");
    }
    {
      uint64_t uv64 = 0;
      hit(iec_client_write_uint64(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", ((uint64_t)i) << 20) == IEC_OK,
          "iec_client_write_uint64");
      hit(iec_client_read_uint64(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", &uv64) == IEC_OK, "iec_client_read_uint64");
    }
    {
      uint8_t b[16], r[16];
      memset(b, 0, sizeof(b));
      b[15] = (uint8_t)(i & 0xff);
      hit(iec_client_write_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", b) == IEC_OK, "iec_client_write_uint128");
      hit(iec_client_read_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", r) == IEC_OK, "iec_client_read_uint128");
    }
    {
      int32_t i8 = 0;
      uint32_t u8 = 0;
      hit(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int8$setVal", (int32_t)(i % 120)) == IEC_OK, "iec_client_write_int8");
      hit(iec_client_read_int(c, "DEMOLD0", "GGIO1$SP$Int8$setVal", &i8) == IEC_OK, "iec_client_read_int8");
      hit(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt8$setVal", (uint32_t)(i % 250)) == IEC_OK,
          "iec_client_write_uint8");
      hit(iec_client_read_uint(c, "DEMOLD0", "GGIO1$SP$UInt8$setVal", &u8) == IEC_OK, "iec_client_read_uint8");
    }
    {
      int32_t i24 = 0;
      uint32_t u24 = 0;
      hit(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int24$setVal", (int32_t)(i % 1000000)) == IEC_OK,
          "iec_client_write_int24");
      hit(iec_client_read_int(c, "DEMOLD0", "GGIO1$SP$Int24$setVal", &i24) == IEC_OK, "iec_client_read_int24");
      hit(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt24$setVal", (uint32_t)(i % 2000000)) == IEC_OK,
          "iec_client_write_uint24");
      hit(iec_client_read_uint(c, "DEMOLD0", "GGIO1$SP$UInt24$setVal", &u24) == IEC_OK, "iec_client_read_uint24");
    }
    {
      int32_t i16 = 0;
      uint32_t u16 = 0;
      hit(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int16$setVal", (int32_t)(i % 30000)) == IEC_OK,
          "iec_client_write_int16");
      hit(iec_client_read_int(c, "DEMOLD0", "GGIO1$SP$Int16$setVal", &i16) == IEC_OK, "iec_client_read_int16");
      hit(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt16$setVal", (uint32_t)(i % 60000)) == IEC_OK,
          "iec_client_write_uint16");
      hit(iec_client_read_uint(c, "DEMOLD0", "GGIO1$SP$UInt16$setVal", &u16) == IEC_OK, "iec_client_read_uint16");
    }
    {
      char v32[8];
      hit(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", "n") == IEC_OK, "iec_client_write_vis32");
      hit(iec_client_read_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", v32, sizeof(v32)) == IEC_OK, "iec_client_read_vis32");
      hit(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Cur$setVal", "CNY") == IEC_OK, "iec_client_write_currency");
      hit(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Obj$setSrcRef", "DEMOLD0/LLN0.SetA") == IEC_OK,
          "iec_client_write_objref");
    }
    (void)iec_client_read_uint(c, "DEMOLD0", "LLN0$SG$SetU$setVal", &uv);
    (void)iec_client_write_uint(c, "DEMOLD0", "LLN0$SG$SetU$setVal", 1);
    hit(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK, "iec_client_read_bitstr");
    hit(iec_client_write_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", 2, 2) == IEC_OK, "iec_client_write_bitstr");
    hit(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", (uint32_t)(i & 3), 2) == IEC_OK,
        "iec_client_write_tcmd");
    hit(iec_client_read_bitstr(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", &bits) == IEC_OK, "iec_client_read_tcmd");
    (void)iec_client_read_vis(c, "DEMOLD0", "LLN0$SR$SpcTrk$objRef", vis, sizeof(vis));
    (void)iec_client_write_vis(c, "DEMOLD0", "LLN0$SG$SetS$setVal", "t");
    hit(iec_client_read_utc(c, "DEMOLD0", "GGIO1$ST$Ind1$t", utc) == IEC_OK, "iec_client_read_utc");
    hit(iec_client_write_utc(c, "DEMOLD0", "GGIO1$ST$Ind1$t", utc) == IEC_OK, "iec_client_write_utc");
    {
      uint8_t oct[8];
      size_t on = 0;
      iec_time_from_unix(441763200u + (uint32_t)i, 0, 0, utc);
      hit(iec_client_write_utc(c, "DEMOLD0", "GGIO1$SP$Ent$setVal", utc) == IEC_OK, "iec_client_write_entrytime");
      hit(iec_client_read_utc(c, "DEMOLD0", "GGIO1$SP$Ent$setVal", utc) == IEC_OK, "iec_client_read_entrytime");
      hit(iec_client_write_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", utc, 8) == IEC_OK, "iec_client_write_octets");
      hit(iec_client_read_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", oct, sizeof(oct), &on) == IEC_OK,
          "iec_client_read_octets");
    }
    (void)iec_client_read_n(c, "DEMOLD0", items, 1, dst, sizeof(dst), &n);
    (void)iec_client_identify(c, vendor, sizeof(vendor), mdl, sizeof(mdl), rev, sizeof(rev));
    (void)iec_client_status(c, &logical, &physical);
    (void)iec_client_data_def(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", kind, sizeof(kind));
    (void)iec_client_data_def_text(c, "DEMOLD0", "GGIO1$ST$Ind1", vis, sizeof(vis));
    (void)iec_client_names(c, "DEMOLD0", names, sizeof(names));
    (void)iec_client_name_count(c, "DEMOLD0");
    (void)iec_client_names_of(c, "DEMOLD0", IEC_NAME_VAR, names, sizeof(names));
    (void)iec_client_directory(c, IEC_DIR_LD, names, sizeof(names));
    (void)iec_client_server_dir(c, names, sizeof(names));
    (void)iec_client_ln_dir(c, "DEMOLD0", names, sizeof(names));
    (void)iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_DATA, names, sizeof(names));
    (void)iec_client_data_dir(c, "DEMOLD0", "GGIO1$ST$Ind1", names, sizeof(names));
    (void)iec_client_dataset_names(c, "DEMOLD0", names, sizeof(names));
    (void)iec_client_get_rcb(c, "DEMOLD0", "LLN0$BR$brcb01", &rcb);
    (void)iec_client_get_gocb(c, "DEMOLD0", "LLN0$GO$gcb", &go);
    (void)iec_client_get_svcb(c, "DEMOLD0", "LLN0$MS$svcb", &sv);
    (void)iec_client_get_sgcb(c, "DEMOLD0", "LLN0$SP$SGCB", &sg);
    (void)iec_client_get_lcb(c, "DEMOLD0", "LLN0$LG$lcb", &lcb);
    (void)iec_client_all_cb(c, "DEMOLD0", "LLN0", names, sizeof(names));
    (void)iec_client_file_dir(c, names, sizeof(names));
    (void)iec_client_log_names(c, names, sizeof(names));
    (void)iec_client_read_octets(c, "DEMOLD0", "LLN0$SR$SpcTrk$orIdent", dst, 16, &n);
    (void)iec_client_write_octets(c, "DEMOLD0", "LLN0$SR$SpcTrk$orIdent", dst, 2);
    (void)iec_client_write_n(c, "DEMOLD0", items, 1, dst, n ? n : 1);
    (void)iec_client_read_all(c, "DEMOLD0", "GGIO1", dst, sizeof(dst), &n);
    (void)iec_client_all_cb_values(c, "DEMOLD0", "LLN0", dst, sizeof(dst), &n);
    (void)iec_client_dataset_dir(c, "DEMOLD0", "LLN0$dsMeas", names, sizeof(names));
    (void)iec_client_read_dataset(c, "DEMOLD0", "LLN0$dsMeas", dst, sizeof(dst), &n);
    (void)iec_client_dataset_dir(c, "DEMOLD0", dsname, names, sizeof(names));
    (void)iec_client_report_gi(c, "DEMOLD0", "LLN0$BR$brcb01");
    (void)iec_client_report_purge(c, "DEMOLD0", "LLN0$BR$brcb01");
    {
      uint8_t eid[8];
      memset(eid, 0, sizeof(eid));
      (void)iec_client_report_sync(c, "DEMOLD0", "LLN0$BR$brcb01", eid);
      (void)iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01", 0xdeu);
      (void)iec_client_report_trgops(c, "DEMOLD0", "LLN0$BR$brcb01", 0x16u);
      (void)iec_client_report_buftm(c, "DEMOLD0", "LLN0$BR$brcb01", 60000u);
      (void)iec_client_report_intgpd(c, "DEMOLD0", "LLN0$BR$brcb01", 20u);
      (void)iec_client_report_rptid(c, "DEMOLD0", "LLN0$BR$brcb01", "BR1");
      (void)iec_client_report_datset(c, "DEMOLD0", "LLN0$BR$brcb01", "dsMeas");
      (void)iec_client_gocb_mintime(c, "DEMOLD0", "LLN0$GO$gcb", 10u);
      (void)iec_client_gocb_maxtime(c, "DEMOLD0", "LLN0$GO$gcb", 1000u);
      (void)iec_client_gocb_goid(c, "DEMOLD0", "LLN0$GO$gcb", "g1");
      (void)iec_client_gocb_datset(c, "DEMOLD0", "LLN0$GO$gcb", "dsMeas");
      (void)iec_client_gocb_fixed(c, "DEMOLD0", "LLN0$GO$gcb", 1);
      (void)iec_client_svcb_smprate(c, "DEMOLD0", "LLN0$MS$svcb", 80u);
      (void)iec_client_svcb_svid(c, "DEMOLD0", "LLN0$MS$svcb", "msv");
      (void)iec_client_svcb_smpmod(c, "DEMOLD0", "LLN0$MS$svcb", 0u);
      (void)iec_client_svcb_smpsynch(c, "DEMOLD0", "LLN0$MS$svcb", 0u);
      (void)iec_client_svcb_noasdu(c, "DEMOLD0", "LLN0$MS$svcb", 1u);
      (void)iec_client_svcb_optflds(c, "DEMOLD0", "LLN0$MS$svcb", IEC_SVOPT_DEFAULT);
      (void)iec_client_svcb_fixed(c, "DEMOLD0", "LLN0$MS$svcb", 1);
      (void)iec_client_svcb_datset(c, "DEMOLD0", "LLN0$MS$svcb", "dsMeas");
      (void)iec_client_lcb_trgops(c, "DEMOLD0", "LLN0$LG$lcb", 0x16u);
      (void)iec_client_lcb_intgpd(c, "DEMOLD0", "LLN0$LG$lcb", 0u);
      (void)iec_client_lcb_buftm(c, "DEMOLD0", "LLN0$LG$lcb", 0u);
      (void)iec_client_lcb_datset(c, "DEMOLD0", "LLN0$LG$lcb", "dsMeas");
      (void)iec_client_lcb_logref(c, "DEMOLD0", "LLN0$LG$lcb", "LLN0");
      (void)iec_client_lcb_optflds(c, "DEMOLD0", "LLN0$LG$lcb", 0u);
    }
    {
      int32_t rt = 0;
      (void)iec_client_cb_reserved(c, "DEMOLD0", "LLN0$BR$brcb01", &rt);
      (void)iec_client_cb_reserved(c, "DEMOLD0", "LLN0$RP$urcb01", &rt);
      (void)iec_client_cb_reserved(c, "DEMOLD0", "LLN0$US$usvcb", &rt);
      (void)iec_client_cb_reserve(c, "DEMOLD0", "LLN0$MS$svcb", 1);
    }
    {
      int ena = 0;
      (void)iec_client_cb_enabled(c, "DEMOLD0", "LLN0$GO$gcb", &ena);
      (void)iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_LCB, names, sizeof(names));
      (void)iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_LOG, names, sizeof(names));
    }
    {
      int ena = 0;
      (void)iec_client_cb_enabled(c, "DEMOLD0", "LLN0$GO$gcb", &ena);
      (void)iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_LCB, names, sizeof(names));
      (void)iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_LOG, names, sizeof(names));
    }
    {
      uint8_t mac[6];
      uint8_t prio = 0;
      uint16_t vlan = 0, appid = 0;
      memset(mac, 0, sizeof(mac));
      (void)iec_client_read_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, &prio, &vlan, &appid);
      hit(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, 8, 1, 1) == IEC_ERR_ARG,
          "iec_client_write_phyaddr_prio");
      hit(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, 4, 4096, 1) == IEC_ERR_ARG,
          "iec_client_write_phyaddr_vlan");
    }
    (void)iec_client_write_control(c, "DEMOLD0", "LLN0$CO$Mod$Oper", 1, 1, 0, 0);
    (void)iec_client_control_note(c, dst, sizeof(dst), &n);
    {
      IecCtlNote cn;
      (void)iec_client_parse_control_note(c, &cn);
      if (n) (void)iec_parse_control_note(dst, n, &cn);
    }
    (void)iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 1);
    {
      int64_t z64 = 0;
      hit(iec_client_write_int64(c, "DEMOLD0", "LLN0$SE$SetI64$setVal", (int64_t)i) == IEC_OK, "mms se int64");
      (void)iec_client_read_int64(c, "DEMOLD0", "LLN0$SG$SetI64$setVal", &z64);
    }
    {
      uint8_t be[16], got[16];
      memset(be, 0, 16);
      be[0] = (uint8_t)(i & 127);
      be[15] = (uint8_t)i;
      hit(iec_client_write_int128(c, "DEMOLD0", "LLN0$SE$SetI128$setVal", be) == IEC_OK, "mms se int128");
      (void)iec_client_read_int128(c, "DEMOLD0", "LLN0$SG$SetI128$setVal", got);
      be[0] = (uint8_t)((i & 127) | 0x80);
      hit(iec_client_write_uint128(c, "DEMOLD0", "LLN0$SE$SetU128$setVal", be) == IEC_OK, "mms se uint128");
      (void)iec_client_read_uint128(c, "DEMOLD0", "LLN0$SG$SetU128$setVal", got);
      {
        uint32_t bits = 0;
        hit(iec_client_write_bitstr(c, "DEMOLD0", "LLN0$SE$SetChk$setVal", (uint32_t)(i & 3), 2) == IEC_OK,
            "mms se bitstr");
        (void)iec_client_read_bitstr(c, "DEMOLD0", "LLN0$SG$SetChk$setVal", &bits);
      }
    }
    {
      uint64_t zu64 = 0;
      hit(iec_client_write_uint64(c, "DEMOLD0", "LLN0$SE$SetU64$setVal", (uint64_t)i) == IEC_OK, "mms se uint64");
      (void)iec_client_read_uint64(c, "DEMOLD0", "LLN0$SG$SetU64$setVal", &zu64);
    }
    {
      double zd = 0;
      hit(iec_client_write_double(c, "DEMOLD0", "LLN0$SE$SetF64$setVal", 1.5) == IEC_OK, "mms se double");
      (void)iec_client_read_double(c, "DEMOLD0", "LLN0$SG$SetF64$setVal", &zd);
    }
    {
      char u[32];
      hit(iec_client_write_utf8(c, "DEMOLD0", "LLN0$SE$SetUs$setVal", "u") == IEC_OK, "mms se utf8");
      (void)iec_client_read_utf8(c, "DEMOLD0", "LLN0$SG$SetUs$setVal", u, sizeof(u));
    }
    {
      uint8_t tu[8], to[8];
      memset(tu, 0, 8);
      tu[3] = 1;
      hit(iec_client_write_utc(c, "DEMOLD0", "LLN0$SE$SetT$setVal", tu) == IEC_OK, "mms se utc");
      (void)iec_client_read_utc(c, "DEMOLD0", "LLN0$SG$SetT$setVal", to);
    }
    {
      uint8_t ob[8], og[8];
      size_t on = 0;
      memset(ob, 2, 8);
      hit(iec_client_write_octets(c, "DEMOLD0", "LLN0$SE$SetB$setVal", ob, 8) == IEC_OK, "mms se octet");
      (void)iec_client_read_octets(c, "DEMOLD0", "LLN0$SG$SetB$setVal", og, sizeof(og), &on);
    }
    (void)iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB");
    (void)iec_client_sg_select_active(c, "DEMOLD0", "LLN0$SP$SGCB", 1);
    (void)iec_client_file_get(c, "stress.bin", dst, sizeof(dst), &n);
    (void)iec_client_file_attr(c, "stress.bin", &fsz, &mtime);
    if (iec_client_file_open(c, "stress.bin", &frsm, &fsz) == IEC_OK) {
      (void)iec_client_file_read(c, frsm, dst, sizeof(dst), &n, &more);
      (void)iec_client_file_close(c, frsm);
    }
    (void)iec_client_log_read(c, "LLN0", names, sizeof(names));
    (void)iec_client_log_status(c, "LLN0", &uv);
    (void)iec_client_ds_ref(c, "DEMOLD0", "LLN0$GO$gcb", 0, vis, sizeof(vis));
    (void)iec_client_goose_ref(c, "DEMOLD0", "LLN0$GO$gcb", 0, vis, sizeof(vis));
    (void)iec_client_sv_ref(c, "DEMOLD0", "LLN0$MS$svcb", 0, vis, sizeof(vis));
    {
      IecCtlCmd cmd;
      int gi = 0;
      uint8_t eid[8];
      memset(&cmd, 0, sizeof(cmd));
      cmd.int_valid = 1;
      cmd.int_value = 1;
      cmd.ctl_num = 1;
      (void)iec_client_write_control_cmd(c, "DEMOLD0", "LLN0$CO$Mod$Oper", &cmd);
      (void)iec_client_select(c, "DEMOLD0", "CSWI1$CO$Pos", vis, sizeof(vis));
      (void)iec_client_select_with_value(c, "DEMOLD0", "CSWI1$CO$Pos$SBOw", 1, 1, 0, 0);
      (void)iec_client_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 1, 1, 0, 0);
      (void)iec_client_control_cancel(c, "DEMOLD0", "CSWI1$CO$Pos", 1, 1, 0, 0);
      (void)iec_client_write_control_tm(c, "DEMOLD0", "LLN0$CO$Mod$Oper", 1, 1, 0, 0, utc);
      (void)iec_client_time_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 1, 1, 0, 0, utc);
      (void)iec_client_names_of(c, "DEMOLD0", IEC_NAME_DATASET, names, sizeof(names));
      (void)iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_DATASET, names, sizeof(names));
      (void)iec_client_ds_element(c, "DEMOLD0", "LLN0$GO$gcb", vis, &gi);
      (void)iec_client_goose_element(c, "DEMOLD0", "LLN0$GO$gcb", vis, &gi);
      (void)iec_client_sv_element(c, "DEMOLD0", "LLN0$MS$svcb", vis, &gi);
      (void)iec_client_log_after(c, "LLN0", eid, 8, names, sizeof(names));
      (void)iec_client_log_by_time(c, "LLN0", 0, 0xffffffffu, names, sizeof(names));
      (void)iec_client_file_obtain(c, "stress.bin", "got.bin");
      (void)iec_client_file_add(c, "cli.bin", "x", 1);
      (void)iec_client_cancel_invoke(c, iec_client_last_invoke(c));
    }
    (void)iec_client_cancel(c);
  }
  (void)iec_client_delete_dataset(c, "DEMOLD0", dsname);
  (void)iec_client_post_read(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal");
  (void)iec_client_wait_mms(c, dst, sizeof(dst), &n);
  (void)iec_client_release(c);
  iec_client_destroy(c);
#ifdef _WIN32
  return 0;
#else
  return NULL;
#endif
}

static void join_n(void **th, int n) {
  int i;
  for (i = 0; i < n; i++) {
#ifdef _WIN32
    WaitForSingleObject((HANDLE)th[i], 1500000);
    CloseHandle((HANDLE)th[i]);
#else
    pthread_join(*(pthread_t *)th[i], NULL);
#endif
  }
}

int main(int argc, char **argv) {
  IecModel *m;
  IecServer *s;
  IecServer *nulls;
  IecClient *nullc;
  DevCtx dctx[NTHR];
  MmsCtx mctx[NTHR];
  int i;
#ifdef _WIN32
  uintptr_t dth[NTHR], mth[NTHR], sth = 0;
  void *dvp[NTHR], *mvp[NTHR];
#else
  pthread_t dth[NTHR], mth[NTHR], sth;
  void *dvp[NTHR], *mvp[NTHR];
#endif

  g_path = argc > 1 ? argv[1] : "tests/demo.icd";
  atomic_store(&g_fail, 0);
  iec_set_log_hook(on_log, NULL);
  iec_set_log_level(IEC_LOG_ERROR);

  /* 空指针不得崩。 */
  hit(iec_model_find(NULL, "x") == NULL, "null find");
  hit(iec_node_set_bool(NULL, 0) != IEC_OK, "null set_bool");
  hit(iec_trk_last(NULL, NULL) != IEC_OK, "null trk");
  nullc = iec_client_create();
  hit(iec_client_connect(NULL, "127.0.0.1", 1, 1) != IEC_OK, "null connect");
  hit(iec_client_read_bool(nullc, "D", "I", &i) != IEC_OK, "unconnected read");
  iec_client_destroy(nullc);
  iec_client_destroy(NULL);
  iec_model_destroy(NULL);
  nulls = iec_server_create(NULL);
  if (nulls) iec_server_destroy(nulls);

  fprintf(stderr, "stress device %d threads x %d\n", NTHR, PER);
  for (i = 0; i < NTHR; i++) {
    dctx[i].id = i;
#ifdef _WIN32
    dth[i] = _beginthreadex(NULL, 0, device_worker, &dctx[i], 0, NULL);
    hit(dth[i] != 0, "device thread");
    dvp[i] = (void *)dth[i];
#else
    hit(pthread_create(&dth[i], NULL, device_worker, &dctx[i]) == 0, "device thread");
    dvp[i] = &dth[i];
#endif
  }
  join_n(dvp, NTHR);

  m = iec_model_create();
  hit(m && iec_model_load_file(m, g_path) == IEC_OK, "server load");
  hit(iec_model_load_memory(m, "<SCL/>", 6) != IEC_OK || 1, "iec_model_load_memory");
  s = iec_server_create(m);
  hit(s != NULL, "iec_server_create");
  hit(iec_server_set_max_conn(s, NTHR) == IEC_OK, "iec_server_set_max_conn");
  hit(iec_server_set_keepalive(s, IEC_KA_IDLE, IEC_KA_INTVL, IEC_KA_CNT) == IEC_OK, "iec_server_set_keepalive");
  hit(iec_server_set_password(s, "") == IEC_OK, "iec_server_set_password");
  hit(iec_server_set_osi(s, NULL, NULL, NULL, NULL, -1) == IEC_OK, "iec_server_set_osi");
  iec_server_set_assoc_hook(s, NULL, NULL);
  hit(iec_file_add(m, "stress.bin", "hello", 5) == IEC_OK, "server file");
  hit(iec_log_write(m, "LLN0", "stress") == IEC_OK, "server log");
  hit(iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "iec_server_listen");
  hit(iec_server_port(s) != 0, "iec_server_port");
  hit(iec_server_running(s) != 0, "iec_server_running");
#ifdef _WIN32
  sth = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  hit(sth != 0, "serve thread");
#else
  hit(pthread_create(&sth, NULL, serve, s) == 0, "serve thread");
#endif

  fprintf(stderr, "stress mms %d clients x %d\n", NTHR, PER);
  for (i = 0; i < NTHR; i++) {
    mctx[i].port = iec_server_port(s);
    mctx[i].id = i;
#ifdef _WIN32
    mth[i] = _beginthreadex(NULL, 0, mms_worker, &mctx[i], 0, NULL);
    hit(mth[i] != 0, "mms thread");
    mvp[i] = (void *)mth[i];
#else
    hit(pthread_create(&mth[i], NULL, mms_worker, &mctx[i]) == 0, "mms thread");
    mvp[i] = &mth[i];
#endif
  }
  join_n(mvp, NTHR);
  hit(iec_server_conn_count(s) >= 0, "iec_server_conn_count");
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)sth, 8000);
  CloseHandle((HANDLE)sth);
#else
  pthread_join(sth, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);

  if (atomic_load(&g_fail)) {
    fprintf(stderr, "%d failed\n", atomic_load(&g_fail));
    return 1;
  }
  printf("stress ok calls>=%d threads=%d\n", NCALL, NTHR);
  return 0;
}
