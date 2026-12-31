/* test_main.c：GOOSE 与采样值测试。 */
static void test_sub_peer(const char *path);
static void test_gold_frames(const char *path);

/* 短 BER：标签 + 长度 + 内容。长度须小于 128。 */
static int goose_put(uint8_t *dst, size_t cap, size_t *n, uint8_t tag, const void *v, size_t vn) {
  if (!dst || !n || *n + 2 + vn > cap || vn > 127) return -1;
  dst[(*n)++] = tag;
  dst[(*n)++] = (uint8_t)vn;
  if (vn && v) memcpy(dst + *n, v, vn);
  *n += vn;
  return 0;
}

/* 不经过本库发布器，手工组一帧 GOOSE 再解码。 */
static void test_goose_hand(void) {
  uint8_t body[256], apdu[280], frame[320];
  size_t bn = 0, an = 0, flen;
  const char *ref = "IED1/LLN0$GO$gcb1";
  const char *ds = "IED1/LLN0$ds1";
  const char *gid = "gcb1";
  uint8_t tal = 20, st = 1, sq = 0, conf = 1, nds = 0, num = 1, t[8], btrue = 1;
  uint8_t dst[6] = {0x01, 0x0c, 0xcd, 0x01, 0x00, 0x01};
  uint8_t src[6] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55};
  char id[64];
  uint32_t stn = 0, sqn = 0;
  int val = 0, has = 0;
  memset(t, 0, sizeof(t));
  expect(goose_put(body, sizeof(body), &bn, 0x80, ref, strlen(ref)) == 0, "hand gocbref");
  expect(goose_put(body, sizeof(body), &bn, 0x81, &tal, 1) == 0, "hand tal");
  expect(goose_put(body, sizeof(body), &bn, 0x82, ds, strlen(ds)) == 0, "hand datSet");
  expect(goose_put(body, sizeof(body), &bn, 0x83, gid, strlen(gid)) == 0, "hand goID");
  expect(goose_put(body, sizeof(body), &bn, 0x84, t, 8) == 0, "hand t");
  expect(goose_put(body, sizeof(body), &bn, 0x85, &st, 1) == 0, "hand stNum");
  expect(goose_put(body, sizeof(body), &bn, 0x86, &sq, 1) == 0, "hand sqNum");
  expect(goose_put(body, sizeof(body), &bn, 0x88, &conf, 1) == 0, "hand confRev");
  expect(goose_put(body, sizeof(body), &bn, 0x89, &nds, 1) == 0, "hand ndsCom");
  expect(goose_put(body, sizeof(body), &bn, 0x8A, &num, 1) == 0, "hand numDat");
  {
    uint8_t data[8];
    size_t dn = 0;
    expect(goose_put(data, sizeof(data), &dn, 0x83, &btrue, 1) == 0, "hand bool");
    expect(goose_put(body, sizeof(body), &bn, 0xAB, data, dn) == 0, "hand allData");
  }
  expect(goose_put(apdu, sizeof(apdu), &an, 0x61, body, bn) == 0, "hand pdu");
  memcpy(frame, dst, 6);
  memcpy(frame + 6, src, 6);
  frame[12] = 0x88;
  frame[13] = 0xB8;
  frame[14] = 0x00;
  frame[15] = 0x01;
  frame[16] = (uint8_t)((8 + an) >> 8);
  frame[17] = (uint8_t)(8 + an);
  frame[18] = 0;
  frame[19] = 0;
  frame[20] = 0;
  frame[21] = 0;
  memcpy(frame + 22, apdu, an);
  flen = 22 + an;
  expect(iec_goose_decode(frame, flen, id, sizeof(id), &stn, &sqn, &val, &has) == IEC_OK, "hand goose decode");
  expect(strcmp(id, "gcb1") == 0 && stn == 1 && sqn == 0 && has == 1 && val == 1, "hand goose fields");
  /* 现场有的装置会发 confRev=0，解码应收下。 */
  {
    size_t i;
    for (i = 22; i + 2 < flen; i++) {
      if (frame[i] == 0x88 && frame[i + 1] == 1 && frame[i + 2] == 1) {
        frame[i + 2] = 0;
        break;
      }
    }
    expect(iec_goose_decode(frame, flen, id, sizeof(id), &stn, &sqn, &val, &has) == IEC_OK, "hand goose confRev 0");
  }
}

/* 检查 GOOSE 重传间隔和采样值往返。 */
static void test_goose_sv(const char *path) {
  IecModel *m = NULL;
  IecNode *n;
  char id[128];
  uint32_t st = 0, sq = 0;
  int val = 0, has = 0;
  uint16_t smp = 99;
  const uint8_t *sample = NULL;
  size_t sl = 0;
  if (load(path, &m) != IEC_OK) return;
  expect(iec_model_scl_edition(m) == IEC_EDITION_2_1, "scl edition 2007B4");
  expect(strcmp(iec_model_edition_name(m), "Ed2.1") == 0, "edition name Ed2.1");
  expect(strcmp(iec_edition_ns(IEC_EDITION_2_1), "IEC 61850-6:2007B4") == 0, "edition ns");
  expect(iec_edition_from_name("Ed2.1") == IEC_EDITION_2_1, "from name Ed2.1");
  expect(iec_edition_from_name("2007B4") == IEC_EDITION_2_1, "from name 2007B4");
  expect(iec_edition_from_scl("2007", "B", "4") == IEC_EDITION_2_1, "from scl 2007B4");
  expect(iec_edition_from_scl("2007", "B", NULL) == IEC_EDITION_2, "from scl 2007B");
  expect(iec_edition_from_scl("2003", "A", NULL) == IEC_EDITION_1, "from scl 2003");
  expect(strcmp(iec_model_scl_ns_version(m), "2007") == 0, "scl ns version");
  expect(strcmp(iec_model_scl_ns_release(m), "4") == 0, "scl ns release");
  expect(strcmp(iec_model_scl_version(m), "1") == 0, "scl header version");
  expect(strcmp(iec_model_header_id(m), "DEMO") == 0, "scl header id");
  expect(strcmp(iec_model_scl_revision(m), "A") == 0, "scl header revision");
  expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK && iec_model_edition(m) == IEC_EDITION_1, "set Ed1");
  expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK && iec_model_edition(m) == IEC_EDITION_2_1, "restore Ed2.1");
  expect(iec_edition_allows(IEC_EDITION_2, IEC_EDITION_2_1) == 0, "Ed2 no SGCB ResvTms");
  expect(iec_edition_allows(IEC_EDITION_2_1, IEC_EDITION_2) != 0, "Ed2.1 has Owner");
  expect(iec_edition_has(IEC_EDITION_1, IEC_FEAT_SIM) == 0, "Ed1 no Sim");
  expect(iec_edition_has(IEC_EDITION_2, IEC_FEAT_SUBMON) != 0, "Ed2 SubMon");
  expect(iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SGCB_RESVTMS) != 0, "Ed2.1 SgcbResvTms");
  expect(strstr(iec_edition_features(IEC_EDITION_2_1), "SgcbResvTms") != NULL, "features list");
  expect(strcmp(iec_edition_feat_name(IEC_FEAT_SIM), "Sim") == 0, "feat name Sim");
  expect(iec_edition_has(IEC_EDITION_2, IEC_FEAT_TEST_MODE) != 0, "Ed2 TestMode");
  expect(iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_GOOSE_FIXED) != 0, "Ed2.1 GooseFixed");
  expect(iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SV_FIXED) != 0, "Ed2.1 SvFixed");
  expect(iec_edition_has(IEC_EDITION_2, IEC_FEAT_GOOSE_FIXED) == 0, "Ed2 no GooseFixed");
  expect(iec_model_edition_has(m, IEC_FEAT_GOOSE_FIXED) != 0, "model has GooseFixed");
  expect(iec_comm_ready() == IEC_OK, "comm ready");
  expect(iec_edition_latest() == IEC_EDITION_2_2, "latest Ed2.2");
  expect(iec_edition_from_name("latest") == IEC_EDITION_LATEST, "from name latest");
  expect(iec_edition_count() == 4, "four named editions");
  expect(iec_edition_at(0) == IEC_EDITION_1 && iec_edition_at(3) == IEC_EDITION_2_2, "edition at");
  expect(strcmp(iec_edition_names(), "Ed1,Ed2,Ed2.1,Ed2.2") == 0, "edition names");
  expect(strcmp(iec_edition_name(iec_edition_at(1)), "Ed2") == 0, "name of Ed2");
  expect(iec_edition_backward_ok() == 0, "not backward compatible");
  expect(iec_edition_mms_superset(IEC_EDITION_2_2, IEC_EDITION_2) != 0, "mms superset");
  expect(iec_edition_wire_compat(IEC_EDITION_2_1, IEC_EDITION_2_2) != 0, "wire 2.1=2.2");
  expect(iec_edition_wire_compat(IEC_EDITION_1, IEC_EDITION_2_1) == 0, "wire ed1!=ed2.1");
  expect(strcmp(iec_edition_ns(IEC_EDITION_2_2), "IEC 61850-6:2007C5") == 0, "edition ns Ed2.2");
  expect(iec_edition_from_name("2007C5") == IEC_EDITION_2_2, "from name 2007C5");
  expect(iec_edition_from_name("2007B5") == IEC_EDITION_2_2, "from name 2007B5");
  {
    FILE *fp = fopen(path, "rb");
    char *xml = NULL;
    long sz = 0;
    IecModel *ed = iec_model_create();
    expect(fp != NULL && ed != NULL, "ed22 open");
    if (fp && ed) {
      fseek(fp, 0, SEEK_END);
      sz = ftell(fp);
      fseek(fp, 0, SEEK_SET);
      xml = (char *)malloc((size_t)sz + 1);
      expect(xml && fread(xml, 1, (size_t)sz, fp) == (size_t)sz, "ed22 read");
      if (xml) {
        char *rel, *scl;
        xml[sz] = 0;
        rel = strstr(xml, "release=\"4\"");
        if (rel) memcpy(rel, "release=\"5\"", 11);
        scl = strstr(xml, "<SCL ");
        if (scl) {
          /* 在根元素插入 uuid，验证 Ed2.2 属性可装入 */
          char *ins = (char *)malloc((size_t)sz + 64);
          if (ins) {
            size_t off = (size_t)(scl - xml) + 5;
            memcpy(ins, xml, off);
            memcpy(ins + off, "uuid=\"ed22-demo\" ", 17);
            memcpy(ins + off + 17, xml + off, (size_t)sz - off + 1);
            expect(iec_model_load_memory(ed, ins, strlen(ins)) == IEC_OK, "ed22 uuid load");
            expect(iec_model_scl_edition(ed) == IEC_EDITION_2_2, "ed22 scl edition");
            free(ins);
          }
        }
        free(xml);
      }
      fclose(fp);
    }
    iec_model_destroy(ed);
  }
  {
    char longv[80], got[80], too[260];
    memset(longv, 'V', 70);
    longv[70] = 0;
    memset(too, 'X', 256);
    too[256] = 0;
    expect(iec_model_set_identify(m, longv, "libiec61850", "1.0") == IEC_OK, "identify vendor 70");
    expect(iec_model_identify(m, got, sizeof(got), NULL, 0, NULL, 0) == IEC_OK && strcmp(got, longv) == 0,
           "identify keeps vendor 70");
    expect(iec_model_set_identify(m, too, NULL, NULL) != IEC_OK, "identify vendor too long");
    expect(iec_model_set_identify(m, "iec61850", "libiec61850", NULL) == IEC_OK, "restore identify");
  }
  {
    char longr[100], gotr[128], toor[260];
    memset(longr, 'R', 90);
    longr[90] = 0;
    memset(toor, 'Y', 256);
    toor[256] = 0;
    expect(iec_model_set_identify(m, NULL, NULL, longr) == IEC_OK, "identify revision 90");
    expect(iec_model_identify(m, NULL, 0, NULL, 0, gotr, sizeof(gotr)) == IEC_OK && strstr(gotr, longr) != NULL,
           "identify keeps revision 90");
    expect(iec_model_set_identify(m, NULL, NULL, toor) != IEC_OK, "identify revision too long");
    expect(iec_model_set_identify(m, NULL, NULL, "1") == IEC_OK, "restore revision");
  }
  {
    char tiny[4];
    expect(iec_model_ln_objects(m, "DEMOLD0", "GGIO1", IEC_LN_DATA, tiny, sizeof(tiny)) != IEC_OK,
           "ln objects dest too small");
    expect(iec_model_dataset_dir(m, "DEMOLD0", "LLN0$dsMeas", tiny, sizeof(tiny)) != IEC_OK,
           "dataset dir dest too small");
  }
  {
    IecServer *srv = iec_server_create(m);
    IecClient *cli = iec_client_create();
    char pw70[80], pwtoo[260];
    memset(pw70, 'P', 70);
    pw70[70] = 0;
    memset(pwtoo, 'Q', 256);
    pwtoo[256] = 0;
    expect(srv && iec_server_set_password(srv, pw70) == IEC_OK, "password 70");
    expect(srv && iec_server_set_password(srv, pwtoo) != IEC_OK, "server password too long");
    expect(cli && iec_client_set_password(cli, pw70) == IEC_OK, "client password 70");
    expect(cli && iec_client_set_password(cli, pwtoo) != IEC_OK, "client password too long");
    {
      char badpw[4];
      badpw[0] = 's';
      badpw[1] = 0x01;
      badpw[2] = 0;
      expect(srv && iec_server_set_password(srv, badpw) != IEC_OK, "server password control");
      expect(cli && iec_client_set_password(cli, badpw) != IEC_OK, "client password control");
    }
    expect(srv && iec_server_set_password(srv, "secret") == IEC_OK, "restore password");
#ifdef _WIN32
    {
      char p300[320], ptoo[IEC_PATH_MAX + 8];
      memset(p300, 'a', 300);
      p300[300] = 0;
      memset(ptoo, 'b', IEC_PATH_MAX);
      ptoo[IEC_PATH_MAX] = 0;
      expect(srv && iec_server_set_tls(srv, p300, p300) == IEC_OK, "tls path 300");
      expect(srv && iec_server_set_tls(srv, ptoo, "k.pem") != IEC_OK, "tls path too long");
    }
#endif
    iec_server_destroy(srv);
    iec_client_destroy(cli);
  }
  {
    IecClient *tmp = iec_client_create();
    IecModel *empty = iec_model_create();
    expect(tmp && iec_client_edition(tmp) == IEC_EDITION_LATEST, "client default latest");
    expect(tmp && strcmp(iec_client_edition_name(tmp), "Ed2.2") == 0, "client default name");
    expect(empty && iec_model_edition(empty) == IEC_EDITION_LATEST, "empty model latest");
    iec_client_destroy(tmp);
    iec_model_destroy(empty);
  }
  expect(iec_edition_has(IEC_EDITION_2, IEC_FEAT_SV_SMPMOD) != 0, "Ed2 SmpMod");
  expect(iec_edition_has(IEC_EDITION_1, IEC_FEAT_SV_SMPMOD) == 0, "Ed1 no SmpMod");
  expect(iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SV_GMID) != 0, "Ed2.1 gmId");
  {
    uint8_t tq[8];
    iec_time_from_unix(1, 0, 0, tq);
    expect(iec_time_accuracy(tq) == 10, "utc acc default");
    expect(iec_time_not_sync(tq) == 0, "utc sync");
    iec_time_set_quality(tq, 1, 0, 1, 24);
    expect(iec_time_accuracy(tq) == 24, "utc acc 24");
    expect(iec_time_not_sync(tq) == 1, "utc unsync");
    expect(iec_time_to_unix(tq) == 1, "utc to unix");
    expect(iec_time_to_unix(NULL) == 0, "utc null");
  }
  expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "tmp Ed1");
  iec_model_set_sim(m, 1);
  expect(iec_model_sim(m) == 1 && iec_model_sim_active(m) == 0, "Ed1 sim not active");
  iec_model_set_sim(m, 0);
  expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "back Ed2.1");
  expect(IEC_ETH_VLAN == 0x8100, "vlan ethertype");
  {
    uint8_t mac[6];
    expect(iec_parse_mac("01-0C-CD-01-00-01", mac) == 0 && mac[0] == 0x01 && mac[5] == 1, "parse mac");
  }
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  iec_goose_set_hook(m, on_frame, NULL);
  expect(IEC_ASN_VISIBLE == 0x1A && IEC_ASN_GRAPHIC == 0x19, "asn string tags");
  expect(IEC_ETH_GOOSE == 0x88B8 && IEC_ETH_SV == 0x88BA, "eth types");
  expect(iec_goose_count(m) == 1, "goose count");
  expect(iec_goose_id(NULL, 0) == NULL, "goose id null");
  expect(iec_goose_id(m, -1) == NULL, "goose id neg");
  expect(iec_goose_id(m, 1) == NULL, "goose id oob");
  expect(iec_goose_id(m, 0) && strcmp(iec_goose_id(m, 0), "DEMO/LLN0.gcb") == 0, "goose id");
  {
    char gitem[64];
    char tiny[4];
    expect(iec_goose_item(NULL, 0, gitem, sizeof(gitem)) == IEC_ERR_ARG, "goose item null");
    expect(iec_goose_item(m, 0, NULL, sizeof(gitem)) == IEC_ERR_ARG, "goose item dst");
    expect(iec_goose_item(m, 0, tiny, sizeof(tiny)) == IEC_ERR_ARG, "goose item tiny");
    expect(iec_goose_item(m, -1, gitem, sizeof(gitem)) == IEC_ERR_ARG, "goose item neg");
    expect(iec_goose_item(m, 1, gitem, sizeof(gitem)) == IEC_ERR_NOT_FOUND, "goose item oob");
    expect(iec_goose_item(m, 0, gitem, sizeof(gitem)) == IEC_OK && strcmp(gitem, "LLN0$GO$gcb") == 0, "goose item");
  }
  expect(iec_goose_datset(NULL, 0) == NULL, "goose datset null");
  expect(iec_goose_datset(m, -1) == NULL, "goose datset neg");
  expect(iec_goose_datset(m, 1) == NULL, "goose datset oob");
  expect(iec_goose_datset(m, 0) && strcmp(iec_goose_datset(m, 0), "dsMeas") == 0, "goose datset");
  expect(iec_goose_conf_rev(NULL, 0) == 0, "goose conf_rev null");
  expect(iec_goose_conf_rev(m, -1) == 0, "goose conf_rev neg");
  expect(iec_goose_conf_rev(m, 1) == 0, "goose conf_rev oob");
  expect(iec_goose_conf_rev(m, 0) == 1, "goose conf_rev");
  expect(iec_goose_enabled(NULL, 0) == 0, "goose enabled null");
  expect(iec_goose_enabled(m, -1) == 0, "goose enabled neg");
  expect(iec_goose_enabled(m, 1) == 0, "goose enabled oob");
  expect(iec_goose_enabled(m, 0) == 1, "goose enabled");
  expect(iec_goose_st_num(NULL, 0) == 0, "goose st null");
  expect(iec_goose_st_num(m, -1) == 0, "goose st neg");
  expect(iec_goose_st_num(m, 1) == 0, "goose st oob");
  expect(iec_goose_sq_num(NULL, 0) == 0, "goose sq null");
  expect(iec_goose_sq_num(m, -1) == 0, "goose sq neg");
  expect(iec_goose_sq_num(m, 1) == 0, "goose sq oob");
  expect(iec_sv_count(m) == 2, "sv count");
  expect(iec_sv_id(NULL, 0) == NULL, "sv id null");
  expect(iec_sv_id(m, -1) == NULL, "sv id neg");
  expect(iec_sv_id(m, 2) == NULL, "sv id oob");
  expect(iec_sv_id(m, 0) && strcmp(iec_sv_id(m, 0), "DEMO/LLN0.svcb") == 0, "sv id 0");
  expect(iec_sv_id(m, 1) && strcmp(iec_sv_id(m, 1), "DEMO/LLN0.usvcb") == 0, "sv id 1");
  {
    char sitem[64];
    char tiny[4];
    expect(iec_sv_item(NULL, 0, sitem, sizeof(sitem)) == IEC_ERR_ARG, "sv item null");
    expect(iec_sv_item(m, 0, NULL, sizeof(sitem)) == IEC_ERR_ARG, "sv item dst");
    expect(iec_sv_item(m, 0, tiny, sizeof(tiny)) == IEC_ERR_ARG, "sv item tiny");
    expect(iec_sv_item(m, -1, sitem, sizeof(sitem)) == IEC_ERR_ARG, "sv item neg");
    expect(iec_sv_item(m, 2, sitem, sizeof(sitem)) == IEC_ERR_NOT_FOUND, "sv item oob");
    expect(iec_sv_item(m, 0, sitem, sizeof(sitem)) == IEC_OK && strcmp(sitem, "LLN0$MS$svcb") == 0, "sv item ms");
    expect(iec_sv_item(m, 1, sitem, sizeof(sitem)) == IEC_OK && strcmp(sitem, "LLN0$US$usvcb") == 0, "sv item us");
  }
  expect(iec_sv_datset(NULL, 0) == NULL, "sv datset null");
  expect(iec_sv_datset(m, -1) == NULL, "sv datset neg");
  expect(iec_sv_datset(m, 2) == NULL, "sv datset oob");
  expect(iec_sv_datset(m, 0) && strcmp(iec_sv_datset(m, 0), "dsMeas") == 0, "sv datset 0");
  expect(iec_sv_datset(m, 1) && strcmp(iec_sv_datset(m, 1), "dsMeas") == 0, "sv datset 1");
  expect(iec_sv_conf_rev(NULL, 0) == 0, "sv conf_rev null");
  expect(iec_sv_conf_rev(m, -1) == 0, "sv conf_rev neg");
  expect(iec_sv_conf_rev(m, 2) == 0, "sv conf_rev oob");
  expect(iec_sv_conf_rev(m, 0) == 1, "sv conf_rev 0");
  expect(iec_sv_conf_rev(m, 1) == 1, "sv conf_rev 1");
  expect(iec_sv_enabled(NULL, 0) == 0, "sv enabled null");
  expect(iec_sv_enabled(m, -1) == 0, "sv enabled neg");
  expect(iec_sv_enabled(m, 2) == 0, "sv enabled oob");
  expect(iec_sv_enabled(m, 0) == 1, "sv enabled 0");
  expect(iec_sv_enabled(m, 1) == 1, "sv enabled 1");
  expect(iec_sv_smp_cnt(NULL, 0) == 0, "sv smp_cnt null");
  expect(iec_sv_smp_cnt(m, -1) == 0, "sv smp_cnt neg");
  expect(iec_sv_smp_cnt(m, 2) == 0, "sv smp_cnt oob");
  expect(iec_sv_smp_cnt(m, 0) == 0, "sv smp_cnt idle");
  expect(iec_sv_smp_rate(NULL, 0) == 0, "sv smp_rate null");
  expect(iec_sv_smp_rate(m, -1) == 0, "sv smp_rate neg");
  expect(iec_sv_smp_rate(m, 2) == 0, "sv smp_rate oob");
  expect(iec_sv_smp_rate(m, 0) == 80, "sv smp_rate 0");
  expect(iec_sv_smp_rate(m, 1) == 80, "sv smp_rate 1");
  expect(iec_sv_smp_mod(NULL, 0) == 0, "sv smp_mod null");
  expect(iec_sv_smp_mod(m, -1) == 0, "sv smp_mod neg");
  expect(iec_sv_smp_mod(m, 2) == 0, "sv smp_mod oob");
  expect(iec_sv_smp_mod(m, 0) == 0, "sv smp_mod 0");
  expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "ed1 for smpmod");
  expect(iec_sv_smp_mod(m, 0) == 0, "ed1 smp_mod absent");
  expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "back ed2.1 smpmod");
  expect(iec_sv_noasdu(NULL, 0) == 0, "sv noasdu null");
  expect(iec_sv_noasdu(m, -1) == 0, "sv noasdu neg");
  expect(iec_sv_noasdu(m, 2) == 0, "sv noasdu oob");
  expect(iec_sv_noasdu(m, 0) == 1, "sv noasdu 0");
  expect(iec_sv_set_92le(m, 0, 1) == IEC_ERR_STATE, "sv 92le locked");
  expect(iec_sv_set_noasdu(m, 0, 2) == IEC_ERR_STATE, "sv noasdu locked");
  expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop 92le");
  {
    uint32_t cr = iec_sv_conf_rev(m, 0);
    expect(iec_sv_set_92le(m, 0, 1) == IEC_OK, "sv 92le set");
    expect(iec_sv_conf_rev(m, 0) == cr + 1, "sv 92le confrev");
    expect(iec_sv_set_92le(m, 0, 0) == IEC_OK, "sv 92le restore");
    expect(iec_sv_conf_rev(m, 0) == cr + 2, "sv 92le confrev restore");
  }
  expect(iec_sv_set_noasdu(m, 0, 2) == IEC_OK, "sv set noasdu");
  expect(iec_sv_noasdu(m, 0) == 2, "sv noasdu 2");
  expect(iec_sv_set_noasdu(m, 0, 1) == IEC_OK, "sv noasdu restore");
  expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena noasdu");
  expect(iec_lcb_count(NULL) == 0, "lcb count null");
  expect(iec_lcb_count(m) == 1, "lcb count");
  expect(iec_lcb_id(NULL, 0) == NULL, "lcb id null");
  expect(iec_lcb_id(m, -1) == NULL, "lcb id neg");
  expect(iec_lcb_id(m, 1) == NULL, "lcb id oob");
  expect(iec_lcb_id(m, 0) && strcmp(iec_lcb_id(m, 0), "LLN0") == 0, "lcb id");
  {
    char litem[64];
    char tiny[4];
    expect(iec_lcb_item(NULL, 0, litem, sizeof(litem)) == IEC_ERR_ARG, "lcb item null");
    expect(iec_lcb_item(m, 0, NULL, sizeof(litem)) == IEC_ERR_ARG, "lcb item dst");
    expect(iec_lcb_item(m, 0, tiny, sizeof(tiny)) == IEC_ERR_ARG, "lcb item tiny");
    expect(iec_lcb_item(m, -1, litem, sizeof(litem)) == IEC_ERR_ARG, "lcb item neg");
    expect(iec_lcb_item(m, 1, litem, sizeof(litem)) == IEC_ERR_NOT_FOUND, "lcb item oob");
    expect(iec_lcb_item(m, 0, litem, sizeof(litem)) == IEC_OK && strcmp(litem, "LLN0$LG$lcb") == 0, "lcb item");
  }
  expect(iec_lcb_datset(NULL, 0) == NULL, "lcb datset null");
  expect(iec_lcb_datset(m, -1) == NULL, "lcb datset neg");
  expect(iec_lcb_datset(m, 1) == NULL, "lcb datset oob");
  expect(iec_lcb_datset(m, 0) && strcmp(iec_lcb_datset(m, 0), "dsMeas") == 0, "lcb datset");
  expect(iec_lcb_enabled(NULL, 0) == 0, "lcb enabled null");
  expect(iec_lcb_enabled(m, -1) == 0, "lcb enabled neg");
  expect(iec_lcb_enabled(m, 1) == 0, "lcb enabled oob");
  expect(iec_lcb_enabled(m, 0) == 1, "lcb enabled");
  expect(iec_lcb_enable(NULL, 0, 0) == IEC_ERR_ARG, "lcb enable null");
  expect(iec_lcb_enable(m, -1, 0) == IEC_ERR_ARG, "lcb enable neg");
  expect(iec_lcb_enable(m, 1, 0) == IEC_ERR_ARG, "lcb enable oob");
  expect(iec_lcb_enable(m, 0, 0) == IEC_OK, "lcb enable off");
  expect(iec_lcb_enabled(m, 0) == 0, "lcb enabled off");
  expect(iec_lcb_id(m, 0) && iec_lcb_id(m, 0)[0], "lcb logref present");
  expect(iec_lcb_enable(m, 0, 1) == IEC_OK, "lcb enable on"); /* 没有 LogRef 时不能打开 */
  expect(iec_lcb_enabled(m, 0) == 1, "lcb enabled on");
  {
    char ritem[64];
    char tiny[4];
    expect(iec_report_item(NULL, 0, ritem, sizeof(ritem)) == IEC_ERR_ARG, "rpt item null");
    expect(iec_report_item(m, 0, NULL, sizeof(ritem)) == IEC_ERR_ARG, "rpt item dst");
    expect(iec_report_item(m, 0, tiny, sizeof(tiny)) == IEC_ERR_ARG, "rpt item tiny");
    expect(iec_report_item(m, -1, ritem, sizeof(ritem)) == IEC_ERR_ARG, "rpt item neg");
    expect(iec_report_item(m, 5, ritem, sizeof(ritem)) == IEC_ERR_NOT_FOUND, "rpt item oob");
    expect(iec_report_item(m, 0, ritem, sizeof(ritem)) == IEC_OK && strcmp(ritem, "LLN0$RP$urcb01") == 0, "rpt item ur");
    expect(iec_report_item(m, 2, ritem, sizeof(ritem)) == IEC_OK && strcmp(ritem, "LLN0$BR$brcb01") == 0, "rpt item br");
    expect(iec_report_item(m, 4, ritem, sizeof(ritem)) == IEC_OK && strcmp(ritem, "LLN0$RP$seg") == 0, "rpt item seg");
  }
  expect(iec_report_datset(NULL, 0) == NULL, "rpt datset null");
  expect(iec_report_datset(m, -1) == NULL, "rpt datset neg");
  expect(iec_report_datset(m, 5) == NULL, "rpt datset oob");
  expect(iec_report_datset(m, 0) && strcmp(iec_report_datset(m, 0), "dsMeas") == 0, "rpt datset");
  expect(iec_report_conf_rev(NULL, 0) == 0, "rpt conf_rev null");
  expect(iec_report_conf_rev(m, -1) == 0, "rpt conf_rev neg");
  expect(iec_report_conf_rev(m, 5) == 0, "rpt conf_rev oob");
  expect(iec_report_conf_rev(m, 0) == 1, "rpt conf_rev 0");
  expect(iec_report_conf_rev(m, 2) == 1, "rpt conf_rev br");
  expect(iec_report_conf_rev(m, 4) == 1, "rpt conf_rev seg");
  expect(iec_report_enabled(NULL, 0) == 0, "rpt enabled null");
  expect(iec_report_enabled(m, -1) == 0, "rpt enabled neg");
  expect(iec_report_enabled(m, 5) == 0, "rpt enabled oob");
  expect(iec_report_enabled(m, 0) == 0, "rpt enabled off");
  expect(iec_report_enable(m, 0, 1, 1) == IEC_OK, "rpt enable on");
  expect(iec_report_enabled(m, 0) == 1, "rpt enabled on");
  expect(iec_report_enable(m, 0, 0, 1) == IEC_OK, "rpt enable off");
  expect(iec_report_enabled(m, 0) == 0, "rpt enabled off2");
  {
    uint32_t cr = iec_report_conf_rev(m, 2);
    int32_t rs = 0;
    expect(iec_report_set_resv_excl(m, 0, 1) == IEC_ERR_STATE, "urcb no excl");
    expect(iec_report_enable(m, 2, 1, 1) == IEC_OK, "br ena excl");
    expect(iec_report_set_resv_excl(m, 2, 1) == IEC_ERR_STATE, "excl locked");
    expect(iec_report_enable(m, 2, 0, 1) == IEC_OK, "br stop excl");
    expect(iec_report_set_resv_excl(m, 2, 1) == IEC_OK, "excl on");
    expect(iec_report_reserved(m, 2, &rs) == IEC_OK && rs == -1, "excl reserved");
    expect(iec_report_conf_rev(m, 2) == cr + 1, "excl confrev");
    expect(iec_report_set_resv_excl(m, 2, 0) == IEC_OK, "excl off");
    expect(iec_report_reserved(m, 2, &rs) == IEC_OK && rs == 0, "excl reserved off");
    expect(iec_report_conf_rev(m, 2) == cr + 2, "excl confrev off");
  }
  {
    IecRcbInfo ri;
    IecGoCbInfo gi;
    IecSvCbInfo si;
    IecLcbInfo lb;
    IecSgCbInfo sg;
    memset(&ri, 0, sizeof(ri));
    memset(&gi, 0, sizeof(gi));
    memset(&si, 0, sizeof(si));
    memset(&lb, 0, sizeof(lb));
    memset(&sg, 0, sizeof(sg));
    expect(iec_report_info(NULL, 0, &ri) == IEC_ERR_ARG, "rpt info null");
    expect(iec_report_info(m, 0, NULL) == IEC_ERR_ARG, "rpt info out");
    expect(iec_report_info(m, -1, &ri) == IEC_ERR_ARG, "rpt info neg");
    expect(iec_report_info(m, 5, &ri) == IEC_ERR_ARG, "rpt info oob");
    expect(iec_report_info(m, 0, &ri) == IEC_OK && !ri.buffered && ri.conf_rev == 1, "rpt info ur");
    expect(ri.trgops == 0x26u, "rpt info trg");
    expect(strstr(ri.datset, "dsMeas") != NULL, "rpt info datset");
    expect(iec_report_info(m, 2, &ri) == IEC_OK && ri.buffered && (ri.optflds & IEC_RPT_ENTRYID), "rpt info br");
    expect(iec_goose_info(NULL, 0, &gi) == IEC_ERR_ARG, "goose info null");
    expect(iec_goose_info(m, 1, &gi) == IEC_ERR_ARG, "goose info oob");
    expect(iec_goose_info(m, 0, &gi) == IEC_OK && gi.enabled && gi.min_ms == 10 && gi.max_ms == 1000, "goose info");
    expect(gi.fixed_offs != 0 && strstr(gi.go_cb_ref, "$GO$") != NULL, "goose info ref");
    expect(strcmp(gi.datset, "DEMOLD0/LLN0$dsMeas") == 0, "goose info datset mms");
    expect(sizeof(gi.go_cb_ref) == IEC_OBJREF_MAX && sizeof(ri.datset) == IEC_OBJREF_MAX, "cb ref width");
    expect(gi.mac[0] == 0x01 && gi.mac[1] == 0x0c && gi.mac[2] == 0xcd && gi.mac[3] == 0x01, "goose info mac");
    expect(iec_sv_info(NULL, 0, &si) == IEC_ERR_ARG, "sv info null");
    expect(iec_sv_info(m, 2, &si) == IEC_ERR_ARG, "sv info oob");
    expect(iec_sv_info(m, 0, &si) == IEC_OK && si.enabled && si.smp_rate == 80 && si.noasdu == 1, "sv info");
    expect(si.smp_mod == 0 && si.resv == 0 && si.fixed_offs != 0, "sv info msvcb");
    expect(strcmp(si.datset, "DEMOLD0/LLN0$dsMeas") == 0, "sv info datset mms");
    expect(strstr(si.sv_cb_ref, "$MS$") != NULL, "sv info ref");
    expect(si.mac[0] == 0x01 && si.mac[1] == 0x0c && si.mac[2] == 0xcd && si.mac[3] == 0x04, "sv info mac");
    expect(iec_sv_info(m, 1, &si) == IEC_OK && strstr(si.sv_id, "usvcb") != NULL && si.resv == 0, "sv info us");
    expect(iec_lcb_info(NULL, 0, &lb) == IEC_ERR_ARG, "lcb info null");
    expect(iec_lcb_info(m, 1, &lb) == IEC_ERR_ARG, "lcb info oob");
    expect(iec_lcb_info(m, 0, &lb) == IEC_OK && lb.enabled && lb.trgops == 0x26u && lb.optflds == 1u,
           "lcb info");
    expect(strcmp(lb.datset, "DEMOLD0/LLN0$dsMeas") == 0 && strcmp(lb.log_ref, "DEMOLD0/LLN0") == 0, "lcb info names");
    expect(iec_sgcb_info(NULL, &sg) == IEC_ERR_ARG, "sgcb info null");
    expect(iec_sgcb_info(m, NULL) == IEC_ERR_ARG, "sgcb info out");
    expect(iec_sgcb_info(m, &sg) == IEC_OK && sg.num == 2 && sg.act == 1, "sgcb info");
    expect(sg.cnf_edit == 0, "sgcb cnf");
    expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "ed1 for cb info");
    expect(iec_goose_info(m, 0, &gi) == IEC_OK && gi.nds_com == 0 && gi.go_cb_ref[0] == 0 && gi.fixed_offs == 0,
           "ed1 goose info");
    expect(iec_sv_info(m, 0, &si) == IEC_OK && si.smp_mod == 0 && si.fixed_offs == 0 && si.sv_cb_ref[0] == 0, "ed1 sv info");
    expect(iec_report_info(m, 2, &ri) == IEC_OK && ri.resv_tms == 0 && ri.owner_n == 0, "ed1 rcb info");
    expect(iec_sgcb_info(m, &sg) == IEC_OK && sg.resv_tms == 0, "ed1 sgcb info");
    expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "back ed2.1 cb info");
  }
  {
    IecRcbInfo ri;
    IecGoCbInfo gi;
    IecSvCbInfo si;
    IecLcbInfo lb;
    int32_t rv = 0;
    int on = 0;
    char old_id[160];
    uint32_t old_opt, old_trg, old_buf, old_intg, old_min, old_max, old_rate;
    uint16_t old_mod;
    uint8_t old_syn;
    memset(&ri, 0, sizeof(ri));
    memset(&gi, 0, sizeof(gi));
    memset(&si, 0, sizeof(si));
    memset(&lb, 0, sizeof(lb));
    expect(iec_report_info(m, 0, &ri) == IEC_OK, "rpt set prep");
    old_opt = ri.optflds;
    old_trg = ri.trgops;
    old_buf = ri.buf_tm;
    old_intg = ri.intg_pd;
    snprintf(old_id, sizeof(old_id), "%s", iec_report_id(m, 0) ? iec_report_id(m, 0) : "");
    expect(iec_report_set_optflds(NULL, 0, old_opt) == IEC_ERR_ARG, "rpt opt null");
    expect(iec_report_set_optflds(m, 5, old_opt) == IEC_ERR_ARG, "rpt opt oob");
    expect(iec_report_set_optflds(m, 0, old_opt | IEC_RPT_SEQ) == IEC_OK, "rpt set opt");
    expect(iec_report_info(m, 0, &ri) == IEC_OK && (ri.optflds & IEC_RPT_SEQ), "rpt opt after");
    expect(iec_report_set_trgops(m, 0, 0x16u) == IEC_OK, "rpt set trg");
    expect(iec_report_set_trgops(m, 0, 0x06u) == IEC_OK, "rpt trg no gi");
    expect(iec_report_enable(m, 0, 1, 1) == IEC_OK, "rpt ena gi test");
    expect(iec_report_gi(m, 0) != IEC_OK, "gi without trg");
    expect(iec_report_enable(m, 0, 0, 1) == IEC_OK, "rpt dis gi trg");
    expect(iec_report_set_trgops(m, 0, 0x26u) == IEC_OK, "rpt trg gi on");
    expect(iec_report_enable(m, 0, 1, 1) == IEC_OK, "rpt ena gi on");
    expect(iec_report_gi(m, 0) == IEC_OK, "gi with trg");
    expect(iec_report_enable(m, 0, 0, 1) == IEC_OK, "rpt dis after gi");
    expect(iec_report_set_trgops(m, 0, 0x16u) == IEC_OK, "rpt trg restore gi test");
    expect(iec_report_info(m, 0, &ri) == IEC_OK && ri.trgops == 0x16u, "rpt trg after");
    expect(iec_report_set_buftm(m, 0, 50) == IEC_OK, "rpt set buftm");
    expect(iec_report_set_intgpd(m, 0, 2000) == IEC_OK, "rpt set intgpd");
    expect(iec_report_info(m, 0, &ri) == IEC_OK && ri.buf_tm == 50 && ri.intg_pd == 2000, "rpt tm after");
    expect(iec_report_set_rptid(m, 0, "") == IEC_ERR_ARG, "rpt id empty");
    expect(iec_report_set_rptid(m, 0, "urcbSet") == IEC_OK, "rpt set id");
    expect(iec_report_id(m, 0) && strcmp(iec_report_id(m, 0), "urcbSet") == 0, "rpt id after");
    expect(iec_report_set_datset(m, 0, "nope") == IEC_ERR_NOT_FOUND, "rpt ds miss");
    expect(iec_report_set_datset(m, 0, "dsMeas") == IEC_OK, "rpt set ds");
    expect(iec_report_enable(m, 0, 1, 1) == IEC_OK, "rpt lock on");
    expect(iec_report_set_buftm(m, 0, 1) == IEC_ERR_STATE, "rpt tm locked");
    expect(iec_report_enable(m, 0, 0, 1) == IEC_OK, "rpt lock off");
    expect(iec_report_set_optflds(m, 0, 0x01u) == IEC_ERR_ARG, "rpt opt reserved");
    expect(iec_report_set_trgops(m, 0, 0x01u) == IEC_ERR_ARG, "rpt trg reserved");
    expect(iec_report_set_rptid(m, 0, "\x01id") == IEC_ERR_ARG, "rpt id charset");
    {
      char id130[131];
      memset(id130, 'R', 130);
      id130[130] = 0;
      expect(iec_report_set_rptid(m, 0, id130) == IEC_ERR_ARG, "rpt id 130");
    }
    expect(iec_report_id(m, 1) && iec_report_set_rptid(m, 0, iec_report_id(m, 1)) == IEC_ERR_ARG, "rpt id dup");
    expect(iec_report_set_optflds(m, 0, old_opt) == IEC_OK, "rpt opt restore");
    expect(iec_report_set_trgops(m, 0, old_trg) == IEC_OK, "rpt trg restore");
    expect(iec_report_set_buftm(m, 0, old_buf) == IEC_OK, "rpt buftm restore");
    expect(iec_report_set_intgpd(m, 0, old_intg) == IEC_OK, "rpt intgpd restore");
    expect(old_id[0] && iec_report_set_rptid(m, 0, old_id) == IEC_OK, "rpt id restore");
    expect(iec_report_reserved(NULL, 0, &rv) == IEC_ERR_ARG, "rpt resv null");
    expect(iec_report_reserve(m, 0, 1, 7) == IEC_OK, "rpt ur resv");
    expect(iec_report_reserved(m, 0, &rv) == IEC_OK && rv == 1, "rpt ur reserved");
    expect(iec_report_reserve(m, 0, 0, 7) == IEC_OK, "rpt ur release");
    expect(iec_report_reserved(m, 0, &rv) == IEC_OK && rv == 0, "rpt ur released");
    expect(iec_report_reserve(m, 2, 5, 7) == IEC_OK, "rpt br resv");
    expect(iec_report_reserve(m, 2, 4294968, 7) == IEC_ERR_ARG, "rpt br resv range");
    expect(iec_report_reserved(m, 2, &rv) == IEC_OK && rv >= 1, "rpt br reserved");
    expect(iec_report_enable(m, 2, 1, 7) == IEC_OK, "rpt br ena while resv");
    expect(iec_report_enable(m, 2, 0, 7) == IEC_OK, "rpt br dis keep resv");
    expect(iec_report_reserved(m, 2, &rv) == IEC_OK && rv >= 1, "rpt br reserved after dis");
    expect(iec_report_reserve(m, 2, 0, 7) == IEC_OK, "rpt br release");
    expect(iec_goose_info(m, 0, &gi) == IEC_OK, "goose set prep");
    old_min = gi.min_ms;
    old_max = gi.max_ms;
    snprintf(old_id, sizeof(old_id), "%s", iec_goose_id(m, 0) ? iec_goose_id(m, 0) : "");
    expect(iec_goose_set_min_ms(m, 0, 20) == IEC_ERR_STATE, "goose min locked");
    expect(iec_goose_enable(m, 0, 0) == IEC_OK, "goose stop set");
    expect(iec_goose_set_min_ms(m, 0, 20) == IEC_OK, "goose set min");
    expect(iec_goose_set_max_ms(m, 0, 2000) == IEC_OK, "goose set max");
    expect(iec_goose_info(m, 0, &gi) == IEC_OK && gi.min_ms == 20 && gi.max_ms == 2000, "goose tm after");
    expect(iec_goose_set_id(m, 0, "") == IEC_ERR_ARG, "goose id empty");
    expect(iec_goose_set_id(m, 0, "\x01go") == IEC_ERR_ARG, "goose id charset");
    expect(iec_goose_set_id(m, 0, "goidSet") == IEC_OK, "goose set id");
    expect(iec_goose_id(m, 0) && strcmp(iec_goose_id(m, 0), "goidSet") == 0, "goose id after");
    expect(iec_goose_set_datset(m, 0, "nope") == IEC_ERR_NOT_FOUND, "goose ds miss");
    expect(iec_goose_set_datset(m, 0, "dsMeas") == IEC_OK, "goose set ds");
    expect(iec_goose_set_min_ms(m, 0, old_min) == IEC_OK, "goose min restore");
    expect(iec_goose_set_max_ms(m, 0, old_max) == IEC_OK, "goose max restore");
    expect(old_id[0] && iec_goose_set_id(m, 0, old_id) == IEC_OK, "goose id restore");
    expect(iec_goose_enable(m, 0, 1) == IEC_OK, "goose enable restore");
    expect(iec_sv_info(m, 0, &si) == IEC_OK, "sv set prep");
    old_rate = si.smp_rate;
    old_mod = si.smp_mod;
    old_syn = si.smp_synch;
    snprintf(old_id, sizeof(old_id), "%s", iec_sv_id(m, 0) ? iec_sv_id(m, 0) : "");
    expect(iec_sv_set_smp_rate(m, 0, 4000) == IEC_ERR_STATE, "sv rate locked");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop set");
    expect(iec_sv_set_smp_rate(m, 0, 4000) == IEC_OK, "sv set rate");
    expect(iec_sv_set_smp_rate(m, 0, 65536u) != IEC_OK, "sv rate range");
    expect(iec_sv_smp_rate(m, 0) == 4000, "sv rate after");
    expect(iec_sv_set_smp_mod(m, 0, 1) == IEC_OK, "sv set mod");
    expect(iec_sv_smp_mod(m, 0) == 1, "sv mod after");
    expect(iec_sv_set_smp_synch(m, 0, 2) == IEC_OK, "sv set syn");
    expect(iec_sv_info(m, 0, &si) == IEC_OK && si.smp_synch == 2, "sv syn after");
    expect(iec_sv_set_smp_synch(m, 0, 3) != IEC_OK, "sv syn range");
    expect(iec_sv_set_smp_mod(m, 0, 3) != IEC_OK, "sv mod range");
    expect(iec_sv_set_id(m, 0, "") == IEC_ERR_ARG, "sv id empty");
    expect(iec_sv_set_id(m, 0, "\x01sv") == IEC_ERR_ARG, "sv id charset");
    expect(iec_sv_set_id(m, 0, "svidSet") == IEC_OK, "sv set id");
    expect(iec_sv_id(m, 1) && iec_sv_set_id(m, 0, iec_sv_id(m, 1)) == IEC_ERR_ARG, "sv id dup");
    expect(iec_sv_id(m, 0) && strcmp(iec_sv_id(m, 0), "svidSet") == 0, "sv id after");
    expect(iec_sv_set_datset(m, 0, "nope") == IEC_ERR_NOT_FOUND, "sv ds miss");
    expect(iec_sv_set_datset(m, 0, "dsMeas") == IEC_OK, "sv set ds");
    expect(iec_sv_set_smp_rate(m, 0, old_rate) == IEC_OK, "sv rate restore");
    expect(iec_sv_set_smp_mod(m, 0, old_mod) == IEC_OK, "sv mod restore");
    expect(iec_sv_set_smp_synch(m, 0, old_syn) == IEC_OK, "sv syn restore");
    expect(old_id[0] && iec_sv_set_id(m, 0, old_id) == IEC_OK, "sv id restore");
    expect(iec_sv_reserve(m, 0, 1, 3) == IEC_ERR_STATE, "sv msvcb resv");
    expect(iec_sv_reserved(m, 0, &on) == IEC_OK && on == 0, "sv msvcb reserved");
    expect(iec_sv_reserve(m, 1, 1, 3) == IEC_OK, "sv us resv");
    expect(iec_sv_reserved(m, 1, &on) == IEC_OK && on == 1, "sv us reserved");
    expect(iec_sv_enable(m, 1, 0) == IEC_OK, "sv us stop");
    expect(iec_sv_reserve(m, 1, 0, 3) == IEC_OK, "sv us release");
    expect(iec_sv_enable(m, 1, 1) == IEC_OK, "sv us enable");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv enable restore");
    expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "ed1 for sv mod");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop ed1");
    expect(iec_sv_set_smp_mod(m, 0, 1) == IEC_ERR_STATE, "ed1 sv mod");
    expect(iec_report_reserve(m, 2, 5, 1) == IEC_ERR_STATE, "ed1 br resv");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ed1 restore");
    expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "back ed2.1 cb set");
    expect(iec_lcb_info(m, 0, &lb) == IEC_OK, "lcb set prep");
    old_trg = lb.trgops;
    old_intg = lb.intg_pd;
    old_buf = lb.buf_tm;
    old_opt = lb.optflds;
    snprintf(old_id, sizeof(old_id), "%s", iec_lcb_id(m, 0) ? iec_lcb_id(m, 0) : "");
    expect(iec_lcb_set_intgpd(m, 0, 3000) == IEC_ERR_STATE, "lcb intg locked");
    expect(iec_lcb_enable(m, 0, 0) == IEC_OK, "lcb stop set");
    expect(iec_lcb_set_trgops(m, 0, 0x06u) == IEC_OK, "lcb trg no period");
    expect(iec_lcb_set_intgpd(m, 0, 3000) == IEC_OK, "lcb set intg");
    expect(iec_lcb_enable(m, 0, 1) == IEC_OK, "lcb ena intg");
    {
      int before = iec_log_count(m, "LLN0");
      iec_runtime_tick(m, 1000);
      iec_runtime_tick(m, 1000 + 4000);
      expect(iec_log_count(m, "LLN0") == before, "lcb intg without period");
      expect(iec_lcb_enable(m, 0, 0) == IEC_OK, "lcb stop period");
      expect(iec_lcb_set_trgops(m, 0, 0x16u) == IEC_OK, "lcb set trg");
      expect(iec_lcb_enable(m, 0, 1) == IEC_OK, "lcb ena period");
      iec_runtime_tick(m, 20000);
      iec_runtime_tick(m, 20000 + 4000);
      expect(iec_log_count(m, "LLN0") > before, "lcb intg with period");
      expect(iec_lcb_enable(m, 0, 0) == IEC_OK, "lcb stop after intg");
    }
    expect(iec_lcb_set_buftm(m, 0, 40) == IEC_OK, "lcb set buftm");
    expect(iec_lcb_set_optflds(m, 0, 0x0fu) == IEC_OK, "lcb set opt");
    expect(iec_lcb_set_logref(m, 0, "") == IEC_ERR_ARG, "lcb ref empty");
    expect(iec_lcb_set_logref(m, 0, "\x01lg") == IEC_ERR_ARG, "lcb ref charset");
    expect(iec_lcb_set_trgops(m, 0, 0x01u) == IEC_ERR_ARG, "lcb trg reserved");
    expect(iec_lcb_set_optflds(m, 0, 0x100u) == IEC_ERR_ARG, "lcb opt 9 bits");
    expect(iec_lcb_set_logref(m, 0, "LLN0$LG$x") == IEC_OK, "lcb set ref");
    expect(iec_lcb_set_datset(m, 0, "nope") == IEC_ERR_NOT_FOUND, "lcb ds miss");
    expect(iec_lcb_set_datset(m, 0, "dsMeas") == IEC_OK, "lcb set ds");
    expect(iec_lcb_info(m, 0, &lb) == IEC_OK && lb.trgops == 0x16u && lb.intg_pd == 3000, "lcb after");
    expect(iec_lcb_set_trgops(m, 0, old_trg) == IEC_OK, "lcb trg restore");
    expect(iec_lcb_set_intgpd(m, 0, old_intg) == IEC_OK, "lcb intg restore");
    expect(iec_lcb_set_buftm(m, 0, old_buf) == IEC_OK, "lcb buftm restore");
    expect(iec_lcb_set_optflds(m, 0, old_opt) == IEC_OK, "lcb opt restore");
    expect(old_id[0] && iec_lcb_set_logref(m, 0, old_id) == IEC_OK, "lcb ref restore");
    expect(iec_lcb_enable(m, 0, 1) == IEC_OK, "lcb enable restore");
  }
  {
    uint8_t mac[6];
    uint8_t prio = 0;
    uint16_t vlan = 0, appid = 0;
    expect(iec_goose_phyaddr(NULL, 0, mac, NULL, NULL, NULL) == IEC_ERR_ARG, "goose phy null");
    expect(iec_goose_phyaddr(m, 0, mac, &prio, &vlan, &appid) == IEC_OK, "goose phy get");
    expect(mac[0] == 0x01 && mac[5] == 0x10 && prio == 4 && vlan == 1 && appid == 0x1001, "goose phy scl");
    expect(iec_goose_set_phyaddr(m, 0, mac, 8, vlan, appid) == IEC_ERR_ARG, "goose phy prio");
    expect(iec_goose_set_phyaddr(m, 0, mac, prio, 4096, appid) == IEC_ERR_ARG, "goose phy vlan");
    expect(iec_goose_set_phyaddr(m, 0, mac, prio, vlan, 0x1002) == IEC_ERR_STATE, "goose phy locked");
    expect(iec_goose_enable(m, 0, 0) == IEC_OK, "goose stop phy");
    {
      uint32_t cr = iec_goose_conf_rev(m, 0);
      uint16_t outer = 0;
      expect(iec_goose_set_qinq(m, 0, 4096) == IEC_ERR_ARG, "goose qinq range");
      expect(iec_goose_set_qinq(m, 0, 100) == IEC_OK, "goose qinq set");
      expect(iec_goose_qinq(m, 0, &outer) == IEC_OK && outer == 100, "goose qinq 100");
      expect(iec_goose_conf_rev(m, 0) == cr + 1, "goose qinq confrev");
      expect(iec_goose_set_qinq(m, 0, 0) == IEC_OK, "goose qinq restore");
      expect(iec_goose_conf_rev(m, 0) == cr + 2, "goose qinq confrev restore");
    }
    expect(iec_goose_set_phyaddr(m, 0, mac, prio, vlan, 0x4001) == IEC_ERR_ARG, "goose appid dup sv");
    expect(iec_goose_set_phyaddr(m, 0, mac, prio, vlan, 0x4000) == IEC_ERR_ARG, "goose appid range");
    expect(iec_goose_set_phyaddr(m, 0, mac, prio, vlan, 0x8000) == IEC_ERR_ARG, "goose appid high");
    {
      uint8_t svmac[6];
      uint8_t sp = 0;
      uint16_t svlan = 0, sapp = 0;
      expect(iec_sv_phyaddr(m, 0, svmac, &sp, &svlan, &sapp) == IEC_OK, "sv phy for goose dup mac");
      expect(iec_goose_set_phyaddr(m, 0, svmac, prio, vlan, appid) == IEC_ERR_ARG, "goose dest mac dup sv");
    }
    expect(iec_goose_set_phyaddr(m, 0, mac, 7, 4095, 0x1002) == IEC_OK, "goose phy set");
    expect(iec_goose_phyaddr(m, 0, mac, &prio, &vlan, &appid) == IEC_OK && appid == 0x1002 && prio == 7 && vlan == 4095,
           "goose phy after");
    expect(iec_goose_set_phyaddr(m, 0, mac, 4, 1, 0x1001) == IEC_OK, "goose phy restore");
    expect(iec_sv_phyaddr(NULL, 0, mac, NULL, NULL, NULL) == IEC_ERR_ARG, "sv phy null");
    expect(iec_sv_phyaddr(m, 0, mac, &prio, &vlan, &appid) == IEC_OK, "sv phy get");
    expect(mac[0] == 0x01 && mac[5] == 0x10 && prio == 4 && vlan == 1 && appid == 0x4001, "sv phy scl");
    expect(iec_sv_set_phyaddr(m, 0, mac, 8, vlan, appid) == IEC_ERR_ARG, "sv phy prio");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, 4096, appid) == IEC_ERR_ARG, "sv phy vlan");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, vlan, 0x4002) == IEC_ERR_STATE, "sv phy locked");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop phy");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, vlan, 0x1001) == IEC_ERR_ARG, "sv appid dup goose");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, vlan, 0x3FFF) == IEC_ERR_ARG, "sv appid range");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, vlan, 0x8000) == IEC_ERR_ARG, "sv appid high");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, vlan, 0x4000) == IEC_ERR_ARG, "sv appid dup usv");
    expect(iec_sv_set_phyaddr(m, 0, mac, 7, 4095, 0x4002) == IEC_OK, "sv phy set");
    expect(iec_sv_phyaddr(m, 0, mac, &prio, &vlan, &appid) == IEC_OK && appid == 0x4002 && prio == 7 && vlan == 4095,
           "sv phy after");
    expect(iec_sv_set_phyaddr(m, 0, mac, 4, 1, 0x4001) == IEC_OK, "sv phy restore");
  }
  expect(iec_goose_enable(m, 0, 1) == IEC_OK, "goose enable");
  expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv enable");
  g_frames = 0;
  iec_node_set_bool(n, 1);
  iec_goose_tick(m, 24000); /* 前面 runtime_tick 已到 24000，单调时间不能回退 */
  expect(g_frames == 1, "goose sent on change");
  expect(iec_goose_decode(g_frame, g_flen, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "goose decode");
  expect(has == 1 && val == 1, "goose bool");
  {
    uint8_t bare[2048];
    size_t blen = g_flen;
    expect(g_flen > 0 && g_flen <= sizeof(bare), "goose bare cap");
    memcpy(bare, g_frame, g_flen);
    expect(goose_strip_tag(bare, &blen, 0x89) == 0, "goose strip ndsCom");
    expect(iec_goose_decode(bare, blen, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "goose decode no ndsCom");
    memcpy(bare, g_frame, g_flen);
    blen = g_flen;
    expect(goose_strip_tag(bare, &blen, 0x83) == 0, "goose strip goID");
    expect(iec_goose_decode(bare, blen, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "goose decode no goID");
  }
  expect(find_pat(g_frame, g_flen, (const uint8_t *)"DEMOLD0/LLN0$dsMeas", 19), "goose datSet mms");
  expect(g_flen > 1 && iec_goose_decode(g_frame, g_flen - 1, id, sizeof(id), &st, &sq, &val, &has) == IEC_ERR_PARSE,
         "goose truncated");
  {
    uint8_t extra[2048];
    size_t el = 0;
    expect(frame_append_empty(g_frame, g_flen, 0x88, 0xB8, 0x61, 0x8D, extra, sizeof(extra), &el) == 0 &&
               iec_goose_decode(extra, el, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK,
           "goose unknown tag");
  }
  {
    uint8_t extra[2048];
    size_t i;
    int hit = 0;
    expect(g_flen > 2 && g_flen <= sizeof(extra), "goose frame cap");
    memcpy(extra, g_frame, g_flen);
    for (i = 0; i + 2 < g_flen; i++) {
      if (extra[i] == IEC_GOOSE_GOCBREF && extra[i + 1] > 0 && extra[i + 1] < 128 && extra[i + 2] >= 0x20) {
        extra[i + 2] = 0x01;
        hit = 1;
        break;
      }
    }
    expect(hit && iec_goose_decode(extra, g_flen, id, sizeof(id), &st, &sq, &val, &has) != IEC_OK,
           "goose gocbref control");
  }
  expect(iec_goose_fixed(m, 0) != 0, "Ed2.1 goose fixed");
  {
    const uint8_t st4[] = {0x85, 0x82, 0x00, 0x04};
    expect(find_pat(g_frame, g_flen, st4, sizeof(st4)), "stNum 4-byte");
  }
  expect(iec_goose_set_fixed(m, 0, 0) == IEC_ERR_STATE, "goose fixed locked");
  expect(iec_goose_enable(m, 0, 0) == IEC_OK, "goose stop fixed");
  expect(iec_goose_set_fixed(m, 0, 0) == IEC_OK && iec_goose_fixed(m, 0) == 0, "force compact");
  expect(iec_goose_set_fixed(m, 0, -1) == IEC_OK && iec_goose_fixed(m, 0) != 0, "auto fixed");
  expect(iec_goose_enable(m, 0, 1) == IEC_OK, "goose ena fixed");
  {
    IecNode *dst = iec_model_find(m, "DEMOLD0/GGIO1.Ind2.stVal");
    int v2 = 1;
    expect(g_flen > 0, "goose frame after re-enable"); /* 定长切换后 ConfRev 已变，要用新帧 */
    expect(dst && iec_node_set_bool(dst, 0) == IEC_OK, "clear Ind2");
    expect(iec_goose_apply(m, g_frame, g_flen) == IEC_OK, "goose apply");
    expect(iec_node_get_bool(dst, &v2) == IEC_OK && v2 == 1, "extref from goose");
    expect(iec_goose_live(m, 0) == 1, "goose live after apply");
    expect(dst && iec_node_set_bool(dst, 0) == IEC_OK, "clear Ind2 before dup");
    expect(iec_goose_apply(m, g_frame, g_flen) == IEC_OK, "goose dup apply");
    expect(iec_node_get_bool(dst, &v2) == IEC_OK && v2 == 0, "goose dup skips extref");
    expect(iec_goose_live(m, 0) == 1, "goose dup keeps live");
    {
      IecNode *gref = iec_model_find(m, "DEMOLD0/LGOS1.GoCBRef.setSrcRef");
      IecNode *stn = iec_model_find(m, "DEMOLD0/LGOS1.St.stVal");
      IecNode *crn = iec_model_find(m, "DEMOLD0/LGOS1.ConfRevNum.stVal");
      IecGoCbInfo gi;
      int live = 0;
      int32_t cr = 0;
      expect(gref && iec_node_set_vis(gref, "DEMOLD0/LLN0$GO$gcb2") == IEC_OK, "lgos gocbref gcb2");
      iec_watch_refresh(m);
      expect(stn && iec_node_get_bool(stn, &live) == IEC_OK && live == 0, "lgos gcb2 does not match gcb");
      expect(gref && iec_node_set_vis(gref, "DEMOLD0/LLN0$GO$gcb") == IEC_OK, "lgos gocbref");
      iec_watch_refresh(m);
      expect(stn && iec_node_get_bool(stn, &live) == IEC_OK && live == 1, "lgos St after goose");
      expect(iec_goose_info(m, 0, &gi) == IEC_OK, "gocb info");
      expect(crn && iec_node_get_int(crn, &cr) == IEC_OK && (uint32_t)cr == gi.conf_rev, "lgos ConfRevNum rx");
    }
  }
  expect(memmem_id(g_frame, g_flen, "$GO$"), "gocbRef");
  {
    uint8_t ad[256];
    size_t an = 0;
    const uint8_t onv[] = {0x83, 0x82, 0x00, 0x01, 0x01};
    expect(iec_goose_alldata(g_frame, g_flen, ad, sizeof(ad), &an) == IEC_OK && an > 0, "goose alldata");
    expect(find_pat(ad, an, onv, sizeof(onv)), "alldata bool");
    {
      uint8_t badg[2048];
      size_t i;
      int hit = 0;
      expect(g_flen > 0 && g_flen <= sizeof(badg), "goose frame cap");
      memcpy(badg, g_frame, g_flen);
      for (i = 0; i + sizeof(onv) <= g_flen; i++) {
        if (memcmp(badg + i, onv, sizeof(onv)) == 0) {
          badg[i] = 0x81; /* allData 成员必须是 MMS Data */
          hit = 1;
          break;
        }
      }
      expect(hit && iec_goose_decode(badg, g_flen, id, sizeof(id), &st, &sq, &val, &has) != IEC_OK,
             "goose alldata data tag");
    }
  }
  expect(st == 2 && sq == 0, "stNum sqNum"); /* GoEna 先发 stNum=1，变位后再加一 */
  expect(iec_goose_st_num(m, 0) == st, "goose st_num");
  expect(iec_goose_sq_num(m, 0) == sq, "goose sq_num");
  expect(g_flen >= 4 && g_frame[0] == 0x01 && g_frame[1] == 0x0c && g_frame[2] == 0xcd && g_frame[3] == 0x01,
         "goose mac");
  {
    int before = g_frames;
    iec_goose_tick(m, 24001);
    expect(g_frames == before, "no retransmit before interval");
    iec_goose_tick(m, 24020);
    expect(g_frames == before + 1, "retransmit");
  }
  {
    IecNode *crn = iec_model_find(m, "DEMOLD0/LGOS1.ConfRevNum.stVal");
    IecGoCbInfo gi;
    int32_t cr = 0;
    uint32_t rx = 0;
    expect(iec_goose_info(m, 0, &gi) == IEC_OK, "gocb info conf");
    rx = gi.conf_rev;
    expect(crn && iec_node_get_int(crn, &cr) == IEC_OK && (uint32_t)cr == rx, "lgos ConfRevNum before bump");
    expect(iec_goose_enable(m, 0, 0) == IEC_OK, "goose stop for conf");
    expect(iec_goose_set_id(m, 0, "DEMO/LLN0.gcb2") == IEC_OK, "goose id bump conf");
    iec_watch_refresh(m);
    expect(iec_goose_info(m, 0, &gi) == IEC_OK && gi.conf_rev != rx, "local conf bumped");
    expect(crn && iec_node_get_int(crn, &cr) == IEC_OK && (uint32_t)cr == rx, "lgos ConfRevNum stays rx");
    expect(iec_goose_set_id(m, 0, "DEMO/LLN0.gcb") == IEC_OK, "goose id restore");
    expect(iec_goose_enable(m, 0, 1) == IEC_OK, "goose ena restore");
  }
  iec_model_set_sim(m, 1);
  {
    IecNode *simn = iec_model_find(m, "DEMOLD0/LLN0.Sim.stVal");
    int sv = 0;
    expect(iec_model_sim_active(m) == 1, "sim active Ed2.1");
    expect(simn && iec_node_get_bool(simn, &sv) == IEC_OK && sv == 1, "Sim leaf");
  }
  iec_goose_tick(m, 25000);
  expect(g_frames >= 3 && g_flen > 22 && (g_frame[22] & 0x01), "goose sim");
  {
    IecNode *dst = iec_model_find(m, "DEMOLD0/GGIO1.Ind2.stVal");
    int v2 = 1;
    expect(dst && iec_node_set_bool(dst, 0) == IEC_OK, "clear Ind2 before sim drop");
    iec_model_set_sim(m, 0);
    expect(iec_goose_apply(m, g_frame, g_flen) == IEC_OK, "apply sim frame while not sim");
    expect(iec_node_get_bool(dst, &v2) == IEC_OK && v2 == 0, "goose sim filtered");
  }
  iec_model_set_sim(m, 0);
  iec_sv_set_hook(m, on_frame, NULL);
  g_frames = 0;
  n = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
  iec_node_set_float(n, 1.0f);
  expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish");
  expect(iec_sv_decode(g_frame, g_flen, id, sizeof(id), &smp, &sample, &sl) == IEC_OK, "sv decode");
  expect(g_flen > 1 && iec_sv_decode(g_frame, g_flen - 1, id, sizeof(id), &smp, &sample, &sl) == IEC_ERR_PARSE,
         "sv truncated");
  {
    uint8_t extra[2048];
    size_t el = 0;
    expect(frame_append_empty(g_frame, g_flen, 0x88, 0xBA, 0x60, 0xA3, extra, sizeof(extra), &el) == 0 &&
               iec_sv_decode(extra, el, id, sizeof(id), &smp, &sample, &sl) == IEC_OK,
           "sv unknown tag");
  }
  {
    uint8_t extra[2048];
    size_t i;
    int hit = 0;
    expect(g_flen > 2 && g_flen <= sizeof(extra), "sv frame cap");
    memcpy(extra, g_frame, g_flen);
    for (i = 0; i + 2 < g_flen; i++) {
      if (extra[i] == IEC_SV_SVID && extra[i + 1] > 0 && extra[i + 1] < 128 && extra[i + 2] >= 0x20) {
        extra[i + 2] = 0x01;
        hit = 1;
        break;
      }
    }
    expect(hit && iec_sv_decode(extra, g_flen, id, sizeof(id), &smp, &sample, &sl) != IEC_OK, "sv svid control");
  }
  expect(iec_sv_smp_cnt(m, 0) == (int)smp + iec_sv_noasdu(m, 0), "sv smp_cnt after publish");
  expect(iec_sv_fixed(m, 0) != 0, "Ed2.1 sv fixed");
  expect(iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SV_FIXED) != 0, "feat SvFixed");
  {
    const uint8_t cnt2[] = {0x82, 0x82, 0x00, 0x02};
    expect(find_pat(g_frame, g_flen, cnt2, sizeof(cnt2)), "smpCnt 2-byte");
  }
  {
    IecSvAsdu as[4];
    int na = 0;
    expect(iec_sv_decode_n(g_frame, g_flen, as, 4, &na) == IEC_OK && na == 1, "sv one asdu");
    expect(as[0].has_rate && as[0].smp_rate == 80, "sv asdu smpRate");
    expect(as[0].has_mod, "sv asdu smpMod");
    {
      const uint8_t gm[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
      uint8_t got[8];
      IecSvAsdu asg[4];
      int ng = 0;
      expect(iec_sv_set_gmid(m, 0, gm) == IEC_ERR_STATE, "sv gmid locked");
      expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop gmid");
      expect(iec_sv_set_gmid(m, 0, gm) == IEC_OK, "sv set gmid");
      expect(iec_sv_gmid(m, 0, got) == IEC_OK && memcmp(got, gm, 8) == 0, "sv get gmid");
      expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena gmid");
      expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish gmid");
      expect(iec_sv_decode_n(g_frame, g_flen, asg, 4, &ng) == IEC_OK && ng == 1, "sv gmid asdu");
      expect(asg[0].has_gm && memcmp(asg[0].gm_id, gm, 8) == 0, "sv asdu gmIdentity");
      expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop gmid clear");
      expect(iec_sv_set_gmid(m, 0, NULL) == IEC_OK, "sv clear gmid");
      expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena gmid clear");
      expect(iec_sv_gmid(m, 0, got) != IEC_OK, "sv gmid empty");
    }
    {
      IecSvAsdu as1[4];
      int n1 = 0;
      const uint8_t gm[8] = {0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x11, 0x22};
      expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "sv ed1");
      expect(iec_sv_set_gmid(m, 0, gm) != IEC_OK, "ed1 no gmid");
      expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish ed1");
      expect(iec_sv_decode_n(g_frame, g_flen, as1, 4, &n1) == IEC_OK && n1 == 1, "sv ed1 asdu");
      expect(as1[0].has_mod == 0, "ed1 no smpMod");
      expect(as1[0].has_gm == 0, "ed1 no gmIdentity");
      expect(as1[0].smp_synch <= 2, "ed1 smpSynch");
      expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "sv back ed2.1");
    }
    {
      uint8_t simtlv[] = {0x87, 0x01};
      uint8_t ndstlv[] = {0x89, 0x01};
      uint16_t smp0 = smp;
      size_t sl0 = sl;
      expect(iec_goose_enable(m, 0, 0) == IEC_OK, "goose stop ed1");
      expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "goose ed1");
      expect(iec_goose_enable(m, 0, 1) == IEC_OK, "goose ena ed1");
      g_frames = 0;
      iec_node_set_bool(iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal"), 0);
      iec_goose_tick(m, 25000);
      expect(g_frames >= 1, "goose ed1 sent");
      expect(!find_pat(g_frame, g_flen, simtlv, sizeof(simtlv)), "ed1 no simulation");
      expect(!find_pat(g_frame, g_flen, ndstlv, sizeof(ndstlv)), "ed1 no ndsCom");
      expect(iec_goose_decode(g_frame, g_flen, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "ed1 goose decode");
      expect(iec_goose_enable(m, 0, 0) == IEC_OK, "goose stop ed1 back");
      expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "goose back ed2.1");
      expect(iec_goose_enable(m, 0, 1) == IEC_OK, "goose ena ed2.1");
      expect(iec_sv_publish(m, 0) == IEC_OK, "sv republish after goose ed1");
      expect(iec_sv_decode(g_frame, g_flen, id, sizeof(id), &smp, &sample, &sl) == IEC_OK, "sv decode after goose ed1");
      smp = smp0;
      sl = sl0;
    }
    expect(as[0].has_refr, "sv asdu refrTm");
    expect(strcmp(as[0].datset, "DEMOLD0/LLN0$dsMeas") == 0, "sv asdu datSet mms");
  }
  expect(strcmp(id, "DEMO/LLN0.svcb") == 0, "svid");
  expect(g_flen >= 4 && g_frame[0] == 0x01 && g_frame[1] == 0x0c && g_frame[2] == 0xcd && g_frame[3] == 0x04, "sv mac");
  expect(smp == 0 && sl >= 5, "sample packed");
  {
    uint8_t svf[1500];
    size_t svl = g_flen;
    IecNode *an = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
    IecNode *dst = iec_model_find(m, "DEMOLD0/GGIO1.Ind2.stVal");
    int v2 = 1;
    float f = 0;
    memcpy(svf, g_frame, g_flen);
    expect(an && iec_node_set_float(an, 0.0f) == IEC_OK, "clear analog before sv apply");
    expect(dst && iec_node_set_bool(dst, 0) == IEC_OK, "clear Ind2 before sv apply");
    expect(iec_sv_apply(m, svf, svl) == IEC_OK, "sv apply");
    expect(iec_node_get_float(an, &f) == IEC_OK && f == 1.0f, "sv apply dataset");
    {
      uint8_t cut[1500];
      size_t i, hit = 0;
      memcpy(cut, svf, svl);
      for (i = 0; i + 3 < svl; i++) {
        if (cut[i] == 0x87 && cut[i + 1] == 0x82 && cut[i + 2] == 0x00 && sl < 256 &&
            cut[i + 3] == (uint8_t)sl) {
          cut[i + 3] = (uint8_t)(sl - 1); /* seqData 少一字节，成员对不齐 */
          hit++;
        }
      }
      expect(hit == 1, "sv seqData tag");
      expect(an && iec_node_set_float(an, 0.0f) == IEC_OK, "clear analog before sv short");
      expect(iec_sv_apply(m, cut, svl) != IEC_OK, "sv short sample");
      expect(iec_node_get_float(an, &f) == IEC_OK && f == 0.0f, "sv short does not apply");
    }
    expect(iec_node_get_bool(dst, &v2) == IEC_OK && v2 == 0, "sv apply skips goose extref");
    expect(iec_sv_live(m, 0) == 1, "sv live after apply");
    {
      IecNode *sref = iec_model_find(m, "DEMOLD0/LSVS1.SvCBRef.setSrcRef");
      IecNode *crn = iec_model_find(m, "DEMOLD0/LSVS1.ConfRevNum.stVal");
      int32_t cr = 0;
      uint32_t rx = iec_sv_conf_rev(m, 0);
      expect(sref && iec_node_set_vis(sref, "DEMOLD0/LLN0$MS$svcb") == IEC_OK, "lsvs svcbrref");
      iec_watch_refresh(m);
      expect(crn && iec_node_get_int(crn, &cr) == IEC_OK && (uint32_t)cr == rx, "lsvs ConfRevNum rx");
    }
    iec_runtime_tick(m, 26000);
    expect(iec_sv_live(m, 0) == 0, "sv live expire");
    expect(an && iec_node_set_float(an, 0.0f) == IEC_OK, "clear analog before sv sim");
    iec_model_set_sim(m, 1);
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish sim");
    iec_model_set_sim(m, 0);
    expect(iec_sv_apply(m, g_frame, g_flen) == IEC_OK, "sv apply sim drop");
    expect(iec_node_get_float(an, &f) == IEC_OK && f == 0.0f, "sv sim filtered");
  }
  {
    uint8_t sad[256];
    size_t san = 0;
    expect(iec_sv_alldata(g_frame, g_flen, sad, sizeof(sad), &san) == IEC_OK && san == sl, "sv alldata");
  }
  {
    uint8_t umac0;
    expect(iec_sv_publish(m, 1) == IEC_OK, "usv publish");
    umac0 = g_frame[0];
    expect((umac0 & 0x01) == 0, "usv unicast dest");
  }
  expect(iec_sv_publish(m, 0) == IEC_OK, "sv second");
  {
    int32_t amp[2] = {1000, -20};
    uint32_t q[2] = {0, 0x0400};
    uint8_t raw[32];
    size_t nle = 0;
    int32_t a = 0;
    uint32_t qq = 0;
    expect(iec_sv_92le_pack(amp, q, 2, raw, sizeof(raw), &nle) == IEC_OK && nle == 16, "92le pack");
    expect(iec_sv_92le_get(raw, nle, 0, &a, &qq) == IEC_OK && a == 1000 && qq == 0, "92le ch0");
    expect(iec_sv_92le_get(raw, nle, 1, &a, &qq) == IEC_OK && a == -20 && qq == 0x0400, "92le ch1");
  }
  {
    IecSvAsdu as[8];
    int na = 0;
    uint8_t qinq[1600];
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop noasdu two");
    expect(iec_sv_set_noasdu(m, 0, 2) == IEC_OK, "sv noasdu");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena noasdu two");
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv two asdu");
    expect(iec_sv_decode_n(g_frame, g_flen, as, 8, &na) == IEC_OK && na == 2, "sv two decoded");
    expect(as[1].smp_cnt == (uint16_t)(as[0].smp_cnt + 1), "sv asdu smpCnt step");
    memcpy(qinq, g_frame, 12);
    qinq[12] = 0x81;
    qinq[13] = 0x00;
    qinq[14] = 0x00;
    qinq[15] = 0x00;
    memcpy(qinq + 16, g_frame + 12, g_flen - 12);
    expect(iec_sv_decode(qinq, g_flen + 4, id, sizeof(id), &smp, &sample, &sl) == IEC_OK, "sv qinq");
  }
  {
    IecSvAsdu as[8];
    int na = 0;
    IecNode *an = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop noasdu cap");
    expect(iec_sv_set_noasdu(m, 0, 2) == IEC_OK, "sv noasdu cap");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena noasdu cap");
    expect(an && iec_node_set_float(an, 1.0f) == IEC_OK, "sv cap 1");
    expect(iec_sv_capture(m, 0) == IEC_OK, "sv capture 1");
    expect(an && iec_node_set_float(an, 2.0f) == IEC_OK, "sv cap 2");
    expect(iec_sv_capture(m, 0) == IEC_OK, "sv capture 2");
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish captured");
    expect(iec_sv_decode_n(g_frame, g_flen, as, 8, &na) == IEC_OK && na == 2, "sv captured n");
    expect(as[0].sample_len == as[1].sample_len && as[0].sample_len >= 4, "sv captured len");
    expect(memcmp(as[0].sample, as[1].sample, as[0].sample_len) != 0, "sv consecutive samples");
  }
  {
    IecSvAsdu as9[16];
    int na = 0;
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop noasdu 9");
    expect(iec_sv_set_noasdu(m, 0, 9) == IEC_OK, "sv noasdu 9");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena noasdu 9");
    expect(iec_sv_noasdu(m, 0) == 9, "sv noasdu read 9");
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv nine asdu");
    expect(iec_sv_decode_n(g_frame, g_flen, as9, 16, &na) == IEC_OK && na == 9, "sv nine decoded");
    expect(as9[8].smp_cnt == (uint16_t)(as9[0].smp_cnt + 8), "sv asdu9 smpCnt");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop noasdu back");
    expect(iec_sv_set_noasdu(m, 0, 1) == IEC_OK, "sv noasdu back 1");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena noasdu back");
  }
  {
    expect(iec_sv_set_qinq(m, 0, 100) == IEC_ERR_STATE, "sv qinq locked");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop qinq");
    expect(iec_sv_set_qinq(m, 0, 4096) == IEC_ERR_ARG, "sv qinq range");
    {
      uint32_t cr = iec_sv_conf_rev(m, 0);
      expect(iec_sv_set_qinq(m, 0, 100) == IEC_OK, "sv qinq set");
      expect(iec_sv_conf_rev(m, 0) == cr + 1, "sv qinq confrev");
    }
    expect(iec_sv_set_noasdu(m, 0, 1) == IEC_OK, "sv noasdu 1");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena qinq");
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv qinq send");
    expect(g_frame[12] == 0x81 && g_frame[13] == 0x00, "sv qinq outer");
    expect(g_frame[16] == 0x81 && g_frame[17] == 0x00, "sv qinq inner");
    {
      uint16_t vo = 0, vi = 0, ot = 0, it = 0, app = 0;
      uint8_t pr = 0, dstm[6], srcm[6];
      expect(iec_eth_vlans(g_frame, g_flen, &vo, &vi, &pr) == 2 && vo == 100, "eth vlans qinq");
      expect(iec_eth_tci(g_frame, g_flen, &ot, &it) == 2 && (ot & 0x0fffu) == 100, "eth tci qinq");
      expect(iec_eth_macs(g_frame, g_flen, dstm, srcm) == 0, "eth macs");
      expect(iec_parse_appid("0x4000", &app) == 0 && app == 0x4000, "parse appid");
      expect(iec_parse_appid("4001", &app) == 0 && app == 0x4001, "parse appid 4001");
    }
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop qinq off");
    expect(iec_sv_set_qinq(m, 0, 0) == IEC_OK, "sv qinq off");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena qinq off");
  }
  {
    IecSvAsdu as[2];
    int na = 0;
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop opt");
    expect(iec_sv_set_opt(m, 0, IEC_SVOPT_REFRTM | IEC_SVOPT_SMPSYN | IEC_SVOPT_SMPRATE | IEC_SVOPT_SMPMOD) == IEC_OK,
           "sv opt");
    expect(iec_sv_set_noasdu(m, 0, 1) == IEC_OK, "sv noasdu one");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena opt");
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish no datset");
    expect(iec_sv_decode_n(g_frame, g_flen, as, 2, &na) == IEC_OK && na == 1, "sv opt n");
    expect(as[0].datset[0] == 0, "sv opt omits datSet");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop opt default");
    expect(iec_sv_set_opt(m, 0, 0) == IEC_OK, "sv opt default");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena opt default");
  }
  iec_goose_tick(m, 28000);
  expect(iec_goose_live(m, 0) == 0, "goose tal expire");
  iec_model_destroy(m);
  test_gold_frames(path);
  test_sub_peer(path);
}

/* 黄金 GOOSE/SV 帧：不经过本库发布器，按固定字节解码。 */
static void test_gold_frames(const char *path) {
  char p[512];
  uint8_t frame[256];
  size_t n = 0;
  char id[64];
  uint32_t st = 0, sq = 0;
  int val = 0, has = 0;
  uint16_t smp = 0;
  const uint8_t *sample = NULL;
  size_t sl = 0;
  if (!path || sib_path(path, "gold/goose.hex", p, sizeof(p)) != 0) return;
  expect(load_hex(p, frame, sizeof(frame), &n) == 0, "gold goose hex");
  expect(n > 22 && frame[12] == 0x88 && frame[13] == 0xB8, "gold goose ethertype");
  expect(iec_goose_decode(frame, n, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "gold goose decode");
  expect(strcmp(id, "gcb1") == 0 && st == 1 && sq == 0 && has == 1 && val == 1, "gold goose fields");
  expect(n > 1 && iec_goose_decode(frame, n - 1, id, sizeof(id), &st, &sq, &val, &has) == IEC_ERR_PARSE,
         "gold goose truncated");
  if (sib_path(path, "gold/sv.hex", p, sizeof(p)) != 0) return;
  expect(load_hex(p, frame, sizeof(frame), &n) == 0, "gold sv hex");
  expect(n > 22 && frame[12] == 0x88 && frame[13] == 0xBA, "gold sv ethertype");
  expect(iec_sv_decode(frame, n, id, sizeof(id), &smp, &sample, &sl) == IEC_OK, "gold sv decode");
  expect(strcmp(id, "sv1") == 0 && smp == 1 && sl == 4, "gold sv fields");
  expect(n > 1 && iec_sv_decode(frame, n - 1, id, sizeof(id), &smp, &sample, &sl) == IEC_ERR_PARSE,
         "gold sv truncated");
}

/* 订阅侧只装 SUB 时，按对端数据集 doName/daName 写 ExtRef，并核对 APPID。 */
static void test_sub_peer(const char *path) {
  char scd[512];
  const char *slash, *bslash, *base;
  IecModel *pub = NULL, *sub = NULL;
  IecNode *n, *dst;
  uint8_t goose_fr[2048], sv_fr[2048];
  size_t goose_n = 0, sv_n = 0;
  int v = 0;
  float f = 0;
  if (!path) return;
  slash = strrchr(path, '/');
  bslash = strrchr(path, '\\');
  base = slash;
  if (bslash && (!base || bslash > base)) base = bslash;
  if (base) {
    size_t dir_n = (size_t)(base - path + 1);
    if (dir_n + 8 >= sizeof(scd)) return;
    memcpy(scd, path, dir_n);
    memcpy(scd + dir_n, "sub.scd", 8);
  } else {
    snprintf(scd, sizeof(scd), "sub.scd");
  }
  pub = iec_model_create();
  sub = iec_model_create();
  expect(pub && sub, "sub models");
  expect(iec_model_load_file_ied(pub, scd, "PUB", NULL) == IEC_OK, "load pub scd");
  expect(iec_model_load_file_ied(sub, scd, "SUB", NULL) == IEC_OK, "load sub scd");
  expect(iec_goose_count(sub) == 0 && iec_sv_count(sub) == 0, "sub has no local cb");
  iec_goose_set_hook(pub, on_frame, NULL);
  iec_sv_set_hook(pub, on_frame, NULL);
  expect(iec_goose_enable(pub, 0, 1) == IEC_OK, "pub goose ena");
  expect(iec_sv_enable(pub, 0, 1) == IEC_OK, "pub sv ena");
  n = iec_model_find(pub, "PUBLD0/GGIO1.Ind1.stVal");
  expect(n && iec_node_set_bool(n, 1) == IEC_OK, "pub Ind1");
  g_frames = 0;
  iec_goose_tick(pub, 1000);
  expect(g_frames >= 1 && g_flen > 22 && g_flen <= sizeof(goose_fr), "pub goose frame");
  memcpy(goose_fr, g_frame, g_flen);
  goose_n = g_flen;
  n = iec_model_find(pub, "PUBLD0/GGIO1.AnIn1.mag.f");
  expect(n && iec_node_set_float(n, 1.5f) == IEC_OK, "pub AnIn1");
  g_frames = 0;
  expect(iec_sv_publish(pub, 0) == IEC_OK, "pub sv publish");
  expect(g_frames == 1 && g_flen <= sizeof(sv_fr), "pub sv frame");
  memcpy(sv_fr, g_frame, g_flen);
  sv_n = g_flen;
  dst = iec_model_find(sub, "SUBLD0/GGIO1.Ind2.stVal");
  expect(dst && iec_node_set_bool(dst, 0) == IEC_OK, "clear sub Ind2");
  expect(iec_goose_apply(sub, goose_fr, goose_n) == IEC_OK, "sub goose apply");
  expect(dst && iec_node_get_bool(dst, &v) == IEC_OK && v == 1, "sub extref goose");
  dst = iec_model_find(sub, "SUBLD0/GGIO1.AnIn2.mag.f");
  expect(dst && iec_node_set_float(dst, 0) == IEC_OK, "clear sub AnIn2");
  expect(iec_sv_apply(sub, sv_fr, sv_n) == IEC_OK, "sub sv apply");
  expect(dst && iec_node_get_float(dst, &f) == IEC_OK && f > 1.4f && f < 1.6f, "sub extref sv");
  iec_model_destroy(pub);
  iec_model_destroy(sub);
}

