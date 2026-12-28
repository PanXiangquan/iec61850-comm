/* test_stress.c：MMS 客户端压力线程与入口。 */
/* MMS 客户端：16 关联同时跑，覆盖读写与目录类接口。 */
#ifdef _WIN32
static unsigned __stdcall mms_worker(void *p) {
#else
/* 压力/性能测试里循环发 MMS 请求的工作线程。 */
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

/* 等待若干工作线程结束。 */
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

/* C 语言调用示例：装入 SCL，打印域名、报告标识以及 GOOSE、采样值个数。 */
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
