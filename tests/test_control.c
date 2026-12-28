/* test_main.c：控制、定值组、日志与文件。 */
/* 检查选择执行、超时、定值组、日志和文件。 */
static void test_control_sg(const char *path) {
  IecModel *m = NULL;
  IecNode *cm, *st, *n;
  IecCtlCmd cmd;
  int cause = -1;
  uint32_t bits = 0;
  int bl = 0;
  int v = 0;
  int32_t cmv = 0;
  if (load(path, &m) != IEC_OK) return;
  cm = iec_model_find(m, "DEMOLD0/CSWI1.Pos.ctlModel");
  expect(cm && iec_node_get_int(cm, &cmv) == IEC_OK && cmv >= 0 && cmv <= 4, "ctlModel range");
  {
    int got = -1;
    expect(iec_control_model(m, "DEMOLD0/CSWI1.Pos", &got) == IEC_OK && got == cmv, "control model");
  }
  iec_node_set_int(cm, IEC_CTL_SBO_ENHANCED);
  memset(&cmd, 0, sizeof(cmd));
  cmd.service = IEC_CTL_OPERATE;
  cmd.bool_valid = 1;
  cmd.bool_value = 1;
  cmd.client_id = 2;
  expect(iec_control_operate(m, "DEMOLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK, "operate without select");
  expect(cause == IEC_CAUSE_OBJECT_NOT_SELECTED, "not selected");
  expect(iec_control_select(m, "DEMOLD0/CSWI1.Pos", 1, 0, &cause) == IEC_OK, "select");
  {
    int sel = 0;
    uint32_t owner = 0;
    char cref[160];
    expect(iec_control_count(NULL) == 0, "ctl count null");
    expect(iec_control_count(m) >= 1, "ctl count");
    expect(iec_control_ref(m, 0, cref, sizeof(cref)) == IEC_OK && cref[0] != 0, "ctl ref");
    expect(iec_control_selected(m, "DEMOLD0/CSWI1.Pos", &sel, &owner) == IEC_OK && sel == 1 && owner == 1, "ctl selected");
    expect(iec_control_remain_ms(m, "DEMOLD0/CSWI1.Pos") > 0, "ctl remain");
  }
  expect(iec_control_select(m, "DEMOLD0/CSWI1.Pos", 2, 0, &cause) != IEC_OK, "second client");
  cmd.client_id = 1;
  cmd.or_len = 2;
  cmd.or_ident[0] = 0xA1;
  cmd.or_ident[1] = 0xB2;
  cmd.or_cat = IEC_ORCAT_STATION_CONTROL;
  cmd.test = 0;
  cmd.check_valid = 1;
  cmd.check_bits = 4;
  expect(iec_control_operate(m, "DEMOLD0/CSWI1.Pos", &cmd, &cause) == IEC_ERR_ARG, "check bits range");
  cmd.check_bits = IEC_CHK_INTERLOCK;
  expect(iec_control_operate(m, "DEMOLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "operate owner");
  {
    IecTrk trk;
    const char *oref;
    expect(iec_trk_last(m, &trk) == IEC_OK && trk.service == IEC_TRK_OPERATE && trk.error == 0, "trk operate");
    expect(trk.or_len == 2 && trk.or_ident[0] == 0xA1, "trk orIdent");
    expect(strstr(trk.obj_ref, "CSWI1.Pos") != NULL, "trk ref");
    oref = iec_node_vis(iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.objRef"));
    expect(oref && strstr(oref, "CSWI1.Pos"), "sr objRef");
    {
      int tb = 0, oc = 0, cv = 0, cbl = 0;
      uint32_t chk = 0;
      expect(iec_node_get_bool(iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.Test"), &tb) == IEC_OK && tb == 0, "sr Test");
      expect(iec_node_get_int(iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.orCat"), &oc) == IEC_OK && oc == IEC_ORCAT_STATION_CONTROL,
             "sr orCat");
      expect(iec_node_get_bool(iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.ctlVal"), &cv) == IEC_OK && cv == 1, "sr ctlVal");
      expect(iec_node_get_bitstr(iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.Check"), &chk, &cbl) == IEC_OK &&
                 (chk & IEC_CHK_INTERLOCK) != 0,
             "sr Check");
      expect(trk.test == 0 && trk.or_cat == IEC_ORCAT_STATION_CONTROL, "trk orCat");
    }
    {
      IecNode *oid = iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.orIdent");
      IecNode *tm = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.t");
      uint8_t o[8], u[8];
      size_t on = 0;
      expect(oid && iec_node_get_octet(oid, o, sizeof(o), &on) == IEC_OK && on >= 2 && o[0] == 0xA1, "node octet");
      iec_time_now(u);
      expect(tm && iec_node_set_utc(tm, u) == IEC_OK && iec_node_get_utc(tm, o) == IEC_OK, "node utc");
      {
        uint8_t su[8];
        memcpy(su, u, 8);
        su[3] ^= 0xff;
        expect(iec_node_substitute_utc(tm, 1, su, 0) == IEC_OK, "sub utc on");
        expect(iec_node_get_utc(tm, o) == IEC_OK && memcmp(o, su, 8) == 0, "get sub utc");
        expect(iec_node_substitute_utc(tm, 0, NULL, 0) == IEC_OK, "sub utc off");
        expect(iec_node_get_utc(tm, o) == IEC_OK && memcmp(o, u, 8) == 0, "utc restored");
      }
    }
  }
  st = iec_model_find(m, "DEMOLD0/CSWI1.Pos.stVal");
  expect(iec_node_get_bitstr(st, &bits, &bl) == IEC_OK && bits == 2, "dbpos on");
  expect(iec_node_substitute_bitstr(st, 1, 1, 2, 0) == IEC_OK, "sub bitstr on");
  expect(iec_node_get_bitstr(st, &bits, &bl) == IEC_OK && bits == 1, "get sub bitstr");
  expect(iec_node_substitute_bitstr(st, 0, 0, 2, 0) == IEC_OK, "sub bitstr off");
  expect(iec_node_get_bitstr(st, &bits, &bl) == IEC_OK && bits == 2, "bitstr restored");
  expect(iec_node_substitute_bitstr(st, 1, 1, 13, 0) != IEC_OK, "sub bitstr width");
  iec_control_tick(m, 1000);
  expect(iec_control_select(m, "DEMOLD0/CSWI1.Pos", 1, 0, &cause) == IEC_OK, "select again");
  iec_control_tick(m, 1000 + 40000);
  cmd.client_id = 1;
  expect(iec_control_operate(m, "DEMOLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK, "sbo timeout");
  expect(iec_sg_edit(NULL) == 0, "edit null");
  expect(iec_sg_count(NULL) == 0, "count null");
  expect(iec_sg_count(m) == 2, "num of sg");
  expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg");
  expect(iec_sg_edit(m) == 2, "edit sg num");
  expect(iec_sg_select_edit(m, 0) == IEC_OK, "clear edit sg");
  expect(iec_sg_edit(m) == 0, "edit sg zero");
  expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg again");
  expect(iec_sg_set_bool(m, "DEMOLD0/LLN0.SetA.setVal", 1) == IEC_OK, "set se");
  expect(iec_sg_select_active(m, 2) == IEC_OK, "active before confirm");
  expect(iec_sg_get_bool(m, "DEMOLD0/LLN0.SetA.setVal", &v) == IEC_OK && v == 0, "edit not in group yet");
  expect(iec_sg_select_active(m, 1) == IEC_OK, "back to group 1");
  expect(iec_sg_confirm(m) == IEC_OK, "confirm");
  expect(iec_sg_get_bool(m, "DEMOLD0/LLN0.SetA.setVal", &v) == IEC_OK && v == 0, "active group unchanged");
  expect(iec_sg_select_active(m, 2) == IEC_OK, "active sg");
  {
    uint8_t lt[8];
    memset(lt, 0, sizeof(lt));
    expect(iec_sg_last_act(NULL, lt) == IEC_ERR_ARG, "lact null");
    expect(iec_sg_last_act(m, NULL) == IEC_ERR_ARG, "lact utc null");
    expect(iec_sg_last_act(m, lt) == IEC_OK, "lact ok");
    expect(lt[0] || lt[1] || lt[2] || lt[3], "lact tm");
  }
  expect(iec_sg_resv_tms(NULL) == 0, "resv null");
  expect(iec_sg_resv_tms(m) == 0, "resv idle");
  expect(iec_sg_resv_owner(NULL) == 0, "owner null");
  expect(iec_sg_resv_owner(m) == 0, "owner idle");
  expect(iec_sg_reserve(NULL, 5, 1) == IEC_ERR_ARG, "reserve null");
  expect(iec_sg_reserve(m, 4294968, 7) == IEC_ERR_ARG, "sg reserve range");
  expect(iec_sg_reserve(m, 5, 7) == IEC_OK, "sg reserve");
  expect(iec_sg_resv_tms(m) >= 1 && iec_sg_resv_tms(m) <= 5, "sg resv left");
  expect(iec_sg_resv_owner(m) == 7, "sg resv owner");
  expect(iec_sg_reserve(m, 0, 1) == IEC_OK, "sg release");
  expect(iec_sg_resv_tms(m) == 0, "sg resv cleared");
  expect(iec_sg_resv_owner(m) == 0, "sg owner cleared");
  {
    IecTrk sgtrk;
    expect(iec_trk_last(m, &sgtrk) == IEC_OK && sgtrk.service == IEC_TRK_SG_ACT, "trk sg");
    expect(strstr(sgtrk.obj_ref, "SGCB") != NULL, "trk sgcb ref");
  }
  expect(iec_sg_get_bool(m, "DEMOLD0/LLN0.SetA.setVal", &v) == IEC_OK && v == 1, "group 2 value");
  {
    int32_t iv = 0;
    float fv = 0;
    char sv[32];
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg types");
    expect(iec_sg_set_int(m, "DEMOLD0/LLN0.SetI.setVal", 42) == IEC_OK, "set se int");
    expect(iec_sg_set_float(m, "DEMOLD0/LLN0.SetF.setVal", 3.5f) == IEC_OK, "set se float");
    expect(iec_sg_set_vis(m, "DEMOLD0/LLN0.SetS.setVal", "grp2") == IEC_OK, "set se vis");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm types");
    expect(iec_sg_get_int(m, "DEMOLD0/LLN0.SetI.setVal", &iv) == IEC_OK && iv == 42, "group 2 int");
    expect(iec_sg_get_float(m, "DEMOLD0/LLN0.SetF.setVal", &fv) == IEC_OK && fv > 3.4f && fv < 3.6f, "group 2 float");
    expect(iec_sg_get_vis(m, "DEMOLD0/LLN0.SetS.setVal", sv, sizeof(sv)) == IEC_OK && strcmp(sv, "grp2") == 0,
           "group 2 vis");
    {
      char tiny[2];
      expect(iec_sg_get_vis(m, "DEMOLD0/LLN0.SetS.setVal", tiny, sizeof(tiny)) == IEC_ERR_ARG, "sg vis dest");
    }
  }
  {
    int32_t iv = 0;
    float fv = 0;
    char sv[32];
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg typed");
    expect(iec_sg_set_int(m, "DEMOLD0/LLN0.SetI.setVal", 42) == IEC_OK, "set se int");
    expect(iec_sg_set_float(m, "DEMOLD0/LLN0.SetF.setVal", 3.5f) == IEC_OK, "set se float");
    expect(iec_sg_set_vis(m, "DEMOLD0/LLN0.SetS.setVal", "grp2") == IEC_OK, "set se vis");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm typed");
    expect(iec_sg_get_int(m, "DEMOLD0/LLN0.SetI.setVal", &iv) == IEC_OK && iv == 42, "group 2 int");
    expect(iec_sg_get_float(m, "DEMOLD0/LLN0.SetF.setVal", &fv) == IEC_OK && fv > 3.4f && fv < 3.6f, "group 2 float");
    expect(iec_sg_get_vis(m, "DEMOLD0/LLN0.SetS.setVal", sv, sizeof(sv)) == IEC_OK && strcmp(sv, "grp2") == 0,
           "group 2 vis");
  }
  {
    uint32_t uv = 0;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg uint");
    expect(iec_sg_set_uint(m, "DEMOLD0/LLN0.SetU.setVal", 7) == IEC_OK, "set se uint");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm uint");
    expect(iec_sg_get_uint(m, "DEMOLD0/LLN0.SetU.setVal", &uv) == IEC_OK && uv == 7, "group 2 uint");
  }
  {
    int64_t z = 0;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg int64");
    expect(iec_sg_set_int64(m, "DEMOLD0/LLN0.SetI64.setVal", ((int64_t)1) << 40) == IEC_OK, "set se int64");
    expect(iec_sg_set_int64(m, "DEMOLD0/LLN0.SetS.setVal", 1) != IEC_OK, "int64 not vis");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm int64");
    expect(iec_sg_get_int64(m, "DEMOLD0/LLN0.SetI64.setVal", &z) == IEC_OK && z == (((int64_t)1) << 40),
           "group 2 int64");
    {
      IecNode *n64 = iec_model_find(m, "DEMOLD0/LLN0.SetI64.setVal");
      int64_t z2 = 0;
      expect(n64 && iec_node_get_int64(n64, &z2) == IEC_OK && z2 == (((int64_t)1) << 40), "node get sg int64");
    }
  }
  {
    uint64_t z = 0;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg uint64");
    expect(iec_sg_set_uint64(m, "DEMOLD0/LLN0.SetU64.setVal", ((uint64_t)1) << 40) == IEC_OK, "set se uint64");
    expect(iec_sg_set_uint64(m, "DEMOLD0/LLN0.SetS.setVal", 1) != IEC_OK, "uint64 not vis");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm uint64");
    expect(iec_sg_get_uint64(m, "DEMOLD0/LLN0.SetU64.setVal", &z) == IEC_OK && z == (((uint64_t)1) << 40),
           "group 2 uint64");
    {
      IecNode *n64 = iec_model_find(m, "DEMOLD0/LLN0.SetU64.setVal");
      uint64_t z2 = 0;
      expect(n64 && iec_node_get_uint64(n64, &z2) == IEC_OK && z2 == (((uint64_t)1) << 40), "node get sg uint64");
    }
  }
  {
    double z = 0;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg double");
    expect(iec_sg_set_double(m, "DEMOLD0/LLN0.SetF64.setVal", 2.718281828) == IEC_OK, "set se double");
    expect(iec_sg_set_double(m, "DEMOLD0/LLN0.SetS.setVal", 1) != IEC_OK, "double not vis");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm double");
    expect(iec_sg_get_double(m, "DEMOLD0/LLN0.SetF64.setVal", &z) == IEC_OK && z > 2.718 && z < 2.719,
           "group 2 double");
    {
      IecNode *n64 = iec_model_find(m, "DEMOLD0/LLN0.SetF64.setVal");
      double z2 = 0;
      expect(n64 && iec_node_get_double(n64, &z2) == IEC_OK && z2 > 2.718 && z2 < 2.719, "node get sg double");
    }
  }
  {
    char u[16];
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg utf8");
    expect(iec_sg_set_utf8(m, "DEMOLD0/LLN0.SetUs.setVal", "\xCE\xB1") == IEC_OK, "set se utf8");
    expect(iec_sg_set_utf8(m, "DEMOLD0/LLN0.SetS.setVal", "x") != IEC_OK, "utf8 not vis sg");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm utf8");
    expect(iec_sg_get_utf8(m, "DEMOLD0/LLN0.SetUs.setVal", u, sizeof(u)) == IEC_OK && strcmp(u, "\xCE\xB1") == 0,
           "group 2 utf8");
    expect(iec_sg_get_utf8(m, "DEMOLD0/LLN0.SetS.setVal", u, sizeof(u)) != IEC_OK, "get utf8 not vis");
    {
      char tiny[2];
      expect(iec_sg_get_utf8(m, "DEMOLD0/LLN0.SetUs.setVal", tiny, sizeof(tiny)) == IEC_ERR_ARG, "sg utf8 dest");
    }
  }
  {
    uint8_t tu[8], to[8];
    memset(tu, 0, 8);
    tu[3] = 9;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg utc");
    expect(iec_sg_set_utc(m, "DEMOLD0/LLN0.SetT.setVal", tu) == IEC_OK, "set se utc");
    expect(iec_sg_set_utc(m, "DEMOLD0/LLN0.SetS.setVal", tu) != IEC_OK, "utc not vis sg");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm utc");
    memset(to, 0, 8);
    expect(iec_sg_get_utc(m, "DEMOLD0/LLN0.SetT.setVal", to) == IEC_OK && to[3] == 9, "group 2 utc");
  }
  {
    uint8_t ob[8], og[8];
    size_t on = 0;
    memset(ob, 0xab, 8);
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg octet");
    expect(iec_sg_set_octet(m, "DEMOLD0/LLN0.SetB.setVal", ob, 8) == IEC_OK, "set se octet");
    expect(iec_sg_set_octet(m, "DEMOLD0/LLN0.SetS.setVal", ob, 8) != IEC_OK, "octet not vis sg");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm octet");
    memset(og, 0, 8);
    expect(iec_sg_get_octet(m, "DEMOLD0/LLN0.SetB.setVal", og, sizeof(og), &on) == IEC_OK && on == 8 && og[0] == 0xab,
           "group 2 octet");
  }
  {
    uint8_t be[16], got[16];
    memset(be, 0, 16);
    be[0] = 0x12;
    be[15] = 0x34;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg int128");
    expect(iec_sg_set_int128(m, "DEMOLD0/LLN0.SetI128.setVal", be) == IEC_OK, "set se int128");
    expect(iec_sg_set_int128(m, "DEMOLD0/LLN0.SetS.setVal", be) != IEC_OK, "int128 not vis");
    expect(iec_sg_set_int128(m, "DEMOLD0/LLN0.SetI128.setVal", NULL) == IEC_ERR_ARG, "int128 null");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm int128");
    memset(got, 0, 16);
    expect(iec_sg_get_int128(m, "DEMOLD0/LLN0.SetI128.setVal", got) == IEC_OK && memcmp(got, be, 16) == 0,
           "group 2 int128");
    expect(iec_sg_get_int128(m, "DEMOLD0/LLN0.SetI64.setVal", got) != IEC_OK, "get int128 not 64");
    {
      IecNode *n128 = iec_model_find(m, "DEMOLD0/LLN0.SetI128.setVal");
      uint8_t g2[16];
      memset(g2, 0, 16);
      expect(n128 && iec_node_get_int128(n128, g2) == IEC_OK && memcmp(g2, be, 16) == 0, "node get sg int128");
    }
  }
  {
    uint8_t be[16], got[16];
    memset(be, 0, 16);
    be[0] = 0x80;
    be[15] = 0x56;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg uint128");
    expect(iec_sg_set_uint128(m, "DEMOLD0/LLN0.SetU128.setVal", be) == IEC_OK, "set se uint128");
    expect(iec_sg_set_uint128(m, "DEMOLD0/LLN0.SetS.setVal", be) != IEC_OK, "uint128 not vis");
    expect(iec_sg_set_uint128(m, "DEMOLD0/LLN0.SetU128.setVal", NULL) == IEC_ERR_ARG, "uint128 null");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm uint128");
    memset(got, 0, 16);
    expect(iec_sg_get_uint128(m, "DEMOLD0/LLN0.SetU128.setVal", got) == IEC_OK && memcmp(got, be, 16) == 0,
           "group 2 uint128");
    expect(iec_sg_get_uint128(m, "DEMOLD0/LLN0.SetU64.setVal", got) != IEC_OK, "get uint128 not 64");
    {
      IecNode *n128 = iec_model_find(m, "DEMOLD0/LLN0.SetU128.setVal");
      uint8_t g2[16];
      memset(g2, 0, 16);
      expect(n128 && iec_node_get_uint128(n128, g2) == IEC_OK && memcmp(g2, be, 16) == 0, "node get sg uint128");
    }
  }
  {
    uint32_t bits = 0;
    int bl = 0;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg bitstr");
    expect(iec_sg_set_bitstr(m, "DEMOLD0/LLN0.SetChk.setVal", 3, 2) == IEC_OK, "set se bitstr");
    expect(iec_sg_set_bitstr(m, "DEMOLD0/LLN0.SetS.setVal", 3, 2) != IEC_OK, "bitstr not vis");
    expect(iec_sg_set_bitstr(m, "DEMOLD0/LLN0.SetChk.setVal", 3, 13) != IEC_OK, "bitstr width");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm bitstr");
    expect(iec_sg_get_bitstr(m, "DEMOLD0/LLN0.SetChk.setVal", &bits, &bl) == IEC_OK && bits == 3 && bl == 2,
           "group 2 bitstr");
    {
      uint8_t wr[5] = {0x40, 0, 0, 0, 0x02};
      uint8_t rd[8];
      int nbit = 0;
      memset(rd, 0, sizeof(rd));
      expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg long bitstr");
      expect(iec_sg_set_bitstr_bytes(m, "DEMOLD0/LLN0.SetBits.setVal", wr, 40) == IEC_OK, "set se bitstr 40");
      expect(iec_sg_confirm(m) == IEC_OK, "confirm bitstr 40");
      expect(iec_sg_get_bitstr_bytes(m, "DEMOLD0/LLN0.SetBits.setVal", rd, sizeof(rd), &nbit) == IEC_OK &&
                 nbit == 40 && rd[0] == 0x40 && rd[4] == 0x02,
             "group 2 bitstr 40");
    }
    expect(iec_sg_get_bitstr(m, "DEMOLD0/LLN0.SetI.setVal", &bits, &bl) != IEC_OK, "get bitstr not int");
    {
      IecNode *nchk = iec_model_find(m, "DEMOLD0/LLN0.SetChk.setVal");
      uint32_t b2 = 0;
      int l2 = 0;
      expect(nchk && iec_node_get_bitstr(nchk, &b2, &l2) == IEC_OK && b2 == 3 && l2 == 2, "node get sg bitstr");
    }
    {
      IecNode *un = iec_model_find(m, "DEMOLD0/LLN0.SetU.setVal");
      uint32_t u2 = 0;
      expect(un && iec_node_set_uint(un, 9) == IEC_OK, "node set uint");
      expect(iec_node_get_uint(un, &u2) == IEC_OK && u2 == 9, "node get uint");
    }
  }
  {
    IecNode *f64 = iec_model_find(m, "DEMOLD0/GGIO1.AnIn3.mag");
    double d = 0;
    expect(f64 && iec_node_set_double(f64, 3.1415926535) == IEC_OK, "set float64");
    expect(iec_node_get_double(f64, &d) == IEC_OK && d > 3.14 && d < 3.15, "get float64");
    expect(iec_node_substitute_double(f64, 1, 2.718281828, 0) == IEC_OK, "sub double on");
    expect(iec_node_get_double(f64, &d) == IEC_OK && d > 2.718 && d < 2.719, "get sub double");
    expect(iec_node_substitute_double(f64, 0, 0, 0) == IEC_OK, "sub double off");
    expect(iec_node_get_double(f64, &d) == IEC_OK && d > 3.14 && d < 3.15, "double restored");
  }
  {
    IecNode *u8 = iec_model_find(m, "DEMOLD0/GGIO1.NamU.setVal");
    expect(u8 && iec_node_set_vis(u8, "\xCE\xB1") == IEC_OK, "set unicode");
    expect(iec_node_vis(u8) && strcmp(iec_node_vis(u8), "\xCE\xB1") == 0, "get unicode");
    expect(iec_node_substitute_utf8(u8, 1, "\xCE\xB2", 0) == IEC_OK, "sub utf8 on");
    expect(iec_node_vis(u8) && strcmp(iec_node_vis(u8), "\xCE\xB2") == 0, "get sub utf8");
    expect(iec_node_substitute_utf8(u8, 0, NULL, 0) == IEC_OK, "sub utf8 off");
    expect(iec_node_vis(u8) && strcmp(iec_node_vis(u8), "\xCE\xB1") == 0, "utf8 restored");
    expect(iec_node_substitute_utf8(iec_model_find(m, "DEMOLD0/GGIO1.Nam32.setVal"), 1, "x", 0) != IEC_OK,
           "utf8 not vis");
    {
      char u[32];
      uint8_t bt[6], utc[8], utc2[8];
      IecNode *ent = iec_model_find(m, "DEMOLD0/GGIO1.Ent.setVal");
      expect(iec_node_set_utf8(NULL, "x") == IEC_ERR_TYPE, "utf8 null");
      expect(iec_node_set_utf8(iec_model_find(m, "DEMOLD0/GGIO1.Nam32.setVal"), "x") == IEC_ERR_TYPE, "utf8 not vis set");
      expect(u8 && iec_node_set_utf8(u8, "\xCE\xB3") == IEC_OK, "set utf8");
      expect(iec_node_get_utf8(u8, u, sizeof(u)) == IEC_OK && strcmp(u, "\xCE\xB3") == 0, "get utf8");
      expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$SP$NamU$setVal",
                                 (const uint8_t *)"\x90\x82\x00\x01\xff", 5) != IEC_OK,
             "utf8 bad byte");
      expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$SP$NamU$setVal",
                                 (const uint8_t *)"\x90\x82\x00\x02\xce\xb1", 6) == IEC_OK,
             "utf8 good write");
      expect(ent && iec_node_kind(ent) == IEC_KIND_BTIME, "ent btime");
      iec_time_from_unix(441763200u + 100, 0, 0, utc);
      expect(iec_node_set_utc(ent, utc) == IEC_OK, "ent utc");
      expect(iec_node_get_btime(ent, bt) == IEC_OK, "get btime");
      expect(iec_node_set_btime(ent, bt) == IEC_OK, "set btime");
      expect(iec_node_get_utc(ent, utc2) == IEC_OK && iec_time_to_unix(utc2) == 441763200u + 100, "btime roundtrip");
      expect(iec_node_set_btime(iec_model_find(m, "DEMOLD0/GGIO1.Ind1.t"), bt) == IEC_ERR_TYPE, "btime not utc");
  expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$ST$Ind1$t",
                             (const uint8_t *)"\x91\x82\x00\x09\x00\x00\x00\x00\x00\x00\x00\x00\x00", 13) != IEC_OK,
         "utc extra byte");
    }
  }
  {
    IecNode *i64 = iec_model_find(m, "DEMOLD0/GGIO1.Int64.setVal");
    int64_t v = 0;
    expect(i64 && iec_node_set_int64(i64, ((int64_t)1) << 40) == IEC_OK, "set int64");
    expect(iec_node_get_int64(i64, &v) == IEC_OK && v == (((int64_t)1) << 40), "get int64");
    expect(iec_node_substitute_int64(i64, 1, ((int64_t)1) << 41, 0) == IEC_OK, "sub int64 on");
    expect(iec_node_get_int64(i64, &v) == IEC_OK && v == (((int64_t)1) << 41), "get sub int64");
    expect(iec_node_substitute_int64(i64, 0, 0, 0) == IEC_OK, "sub int64 off");
    expect(iec_node_get_int64(i64, &v) == IEC_OK && v == (((int64_t)1) << 40), "int64 restored");
  }
  {
    IecNode *i128 = iec_model_find(m, "DEMOLD0/GGIO1.Int128.setVal");
    uint8_t w[16], r[16];
    int64_t v64 = 0;
    memset(w, 0, sizeof(w));
    w[5] = 1;
    expect(i128 && iec_node_bit_len(i128) == 128, "int128 width");
    expect(iec_node_set_int128(i128, w) == IEC_OK, "set int128");
    expect(iec_node_get_int128(i128, r) == IEC_OK && memcmp(r, w, 16) == 0, "get int128");
    expect(iec_node_get_int64(i128, &v64) != IEC_OK, "int128 not int64");
    expect(iec_node_set_int64(i128, ((int64_t)1) << 40) == IEC_OK, "set int128 from i64");
    expect(iec_node_get_int64(i128, &v64) == IEC_OK && v64 == (((int64_t)1) << 40), "get int128 as i64");
    expect(iec_node_set_int128(iec_model_find(m, "DEMOLD0/GGIO1.Int64.setVal"), w) != IEC_OK, "int128 not int64 leaf");
    {
      uint8_t sub[16], g[16], orig[16];
      memset(orig, 0, 16);
      expect(iec_node_get_int128(i128, orig) == IEC_OK, "int128 orig");
      memset(sub, 0, 16);
      sub[0] = 0x11;
      sub[15] = 0x22;
      expect(iec_node_substitute_int128(i128, 1, sub, 0) == IEC_OK, "sub int128 on");
      expect(iec_node_get_int128(i128, g) == IEC_OK && memcmp(g, sub, 16) == 0, "get sub int128");
      expect(iec_node_substitute_int128(i128, 1, NULL, 0) == IEC_ERR_ARG, "sub int128 null");
      expect(iec_node_substitute_int128(iec_model_find(m, "DEMOLD0/GGIO1.Int64.setVal"), 1, sub, 0) != IEC_OK,
             "sub int128 not 64");
      expect(iec_node_substitute_int128(i128, 0, NULL, 0) == IEC_OK, "sub int128 off");
      expect(iec_node_get_int128(i128, g) == IEC_OK && memcmp(g, orig, 16) == 0, "int128 restored");
    }
  }
  {
    IecNode *u64 = iec_model_find(m, "DEMOLD0/GGIO1.UInt64.setVal");
    uint64_t v = 0;
    expect(u64 && iec_node_set_uint64(u64, ((uint64_t)1) << 40) == IEC_OK, "set uint64");
    expect(iec_node_get_uint64(u64, &v) == IEC_OK && v == (((uint64_t)1) << 40), "get uint64");
    expect(iec_node_substitute_uint64(u64, 1, ((uint64_t)1) << 41, 0) == IEC_OK, "sub uint64 on");
    expect(iec_node_get_uint64(u64, &v) == IEC_OK && v == (((uint64_t)1) << 41), "get sub uint64");
    expect(iec_node_substitute_uint64(u64, 0, 0, 0) == IEC_OK, "sub uint64 off");
    expect(iec_node_get_uint64(u64, &v) == IEC_OK && v == (((uint64_t)1) << 40), "uint64 restored");
  }
  {
    IecNode *u128 = iec_model_find(m, "DEMOLD0/GGIO1.UInt128.setVal");
    uint8_t w[16], r[16];
    uint64_t v64 = 0;
    memset(w, 0, sizeof(w));
    w[5] = 1;
    expect(u128 && iec_node_bit_len(u128) == 128, "uint128 width");
    expect(iec_node_set_uint128(u128, w) == IEC_OK, "set uint128");
    expect(iec_node_get_uint128(u128, r) == IEC_OK && memcmp(r, w, 16) == 0, "get uint128");
    expect(iec_node_get_uint64(u128, &v64) != IEC_OK, "uint128 not uint64");
    expect(iec_node_set_uint64(u128, ((uint64_t)1) << 40) == IEC_OK, "set uint128 from u64");
    expect(iec_node_get_uint64(u128, &v64) == IEC_OK && v64 == (((uint64_t)1) << 40), "get uint128 as u64");
    expect(iec_node_set_uint128(iec_model_find(m, "DEMOLD0/GGIO1.UInt64.setVal"), w) != IEC_OK,
           "uint128 not uint64 leaf");
    {
      uint8_t sub[16], g[16], orig[16];
      memset(orig, 0, 16);
      expect(iec_node_get_uint128(u128, orig) == IEC_OK, "uint128 orig");
      memset(sub, 0, 16);
      sub[0] = 0x80;
      sub[15] = 0x22;
      expect(iec_node_substitute_uint128(u128, 1, sub, 0) == IEC_OK, "sub uint128 on");
      expect(iec_node_get_uint128(u128, g) == IEC_OK && memcmp(g, sub, 16) == 0, "get sub uint128");
      expect(iec_node_substitute_uint128(u128, 1, NULL, 0) == IEC_ERR_ARG, "sub uint128 null");
      expect(iec_node_substitute_uint128(iec_model_find(m, "DEMOLD0/GGIO1.UInt64.setVal"), 1, sub, 0) != IEC_OK,
             "sub uint128 not 64");
      expect(iec_node_substitute_uint128(u128, 0, NULL, 0) == IEC_OK, "sub uint128 off");
      expect(iec_node_get_uint128(u128, g) == IEC_OK && memcmp(g, orig, 16) == 0, "uint128 restored");
    }
  }
  {
    IecNode *i8 = iec_model_find(m, "DEMOLD0/GGIO1.Int8.setVal");
    IecNode *u8 = iec_model_find(m, "DEMOLD0/GGIO1.UInt8.setVal");
    int32_t iv = 0;
    uint32_t uv = 0;
    expect(i8 && iec_node_bit_len(i8) == 8, "int8 width");
    expect(u8 && iec_node_bit_len(u8) == 8, "uint8 width");
    expect(iec_node_set_int(i8, 127) == IEC_OK, "set int8 max");
    expect(iec_node_set_int(i8, 128) != IEC_OK, "int8 overflow");
    expect(iec_node_get_int(i8, &iv) == IEC_OK && iv == 127, "get int8");
    expect(iec_node_set_uint(u8, 255) == IEC_OK, "set uint8 max");
    expect(iec_node_set_uint(u8, 256) != IEC_OK, "uint8 overflow");
    expect(iec_node_get_uint(u8, &uv) == IEC_OK && uv == 255, "get uint8");
  }
  {
    IecNode *i24 = iec_model_find(m, "DEMOLD0/GGIO1.Int24.setVal");
    IecNode *u24 = iec_model_find(m, "DEMOLD0/GGIO1.UInt24.setVal");
    int32_t iv = 0;
    uint32_t uv = 0;
    expect(i24 && iec_node_bit_len(i24) == 24, "int24 width");
    expect(u24 && iec_node_bit_len(u24) == 24, "uint24 width");
    expect(iec_node_set_int(i24, 8388607) == IEC_OK, "set int24 max");
    expect(iec_node_set_int(i24, 8388608) != IEC_OK, "int24 overflow");
    expect(iec_node_set_int(i24, -8388608) == IEC_OK, "set int24 min");
    expect(iec_node_set_int(i24, -8388609) != IEC_OK, "int24 underflow");
    expect(iec_node_get_int(i24, &iv) == IEC_OK && iv == -8388608, "get int24");
    expect(iec_node_set_uint(u24, 16777215u) == IEC_OK, "set uint24 max");
    expect(iec_node_set_uint(u24, 16777216u) != IEC_OK, "uint24 overflow");
    expect(iec_node_get_uint(u24, &uv) == IEC_OK && uv == 16777215u, "get uint24");
  }
  {
    IecNode *i16 = iec_model_find(m, "DEMOLD0/GGIO1.Int16.setVal");
    IecNode *u16 = iec_model_find(m, "DEMOLD0/GGIO1.UInt16.setVal");
    int32_t iv = 0;
    uint32_t uv = 0;
    expect(i16 && iec_node_bit_len(i16) == 16, "int16 width");
    expect(u16 && iec_node_bit_len(u16) == 16, "uint16 width");
    expect(iec_node_set_int(i16, 32767) == IEC_OK, "set int16 max");
    expect(iec_node_set_int(i16, 32768) != IEC_OK, "int16 overflow");
    expect(iec_node_set_int(i16, -32768) == IEC_OK, "set int16 min");
    expect(iec_node_set_int(i16, -32769) != IEC_OK, "int16 underflow");
    expect(iec_node_get_int(i16, &iv) == IEC_OK && iv == -32768, "get int16");
    expect(iec_node_set_uint(u16, 65535u) == IEC_OK, "set uint16 max");
    expect(iec_node_set_uint(u16, 65536u) != IEC_OK, "uint16 overflow");
    expect(iec_node_get_uint(u16, &uv) == IEC_OK && uv == 65535u, "get uint16");
  }
  {
    IecNode *tc = iec_model_find(m, "DEMOLD0/GGIO1.Tap.setVal");
    uint32_t bits = 0;
    int bl = 0;
    expect(tc && iec_node_kind(tc) == IEC_KIND_BITSTR, "tcmd kind");
    expect(iec_node_bit_len(tc) == 2, "tcmd width");
    expect(iec_node_set_bitstr(tc, 0, 2) == IEC_OK, "tcmd stop");
    expect(iec_node_set_bitstr(tc, 1, 2) == IEC_OK, "tcmd higher");
    expect(iec_node_set_bitstr(tc, 2, 2) == IEC_OK, "tcmd lower");
    expect(iec_node_set_bitstr(tc, 3, 2) == IEC_OK, "tcmd reserved");
    expect(iec_node_get_bitstr(tc, &bits, &bl) == IEC_OK && bits == 3 && bl == 2, "get tcmd");
    expect(iec_node_set_bitstr(tc, 1, 13) != IEC_OK, "tcmd width");
    expect(iec_node_substitute_bitstr(tc, 1, 1, 2, 0) == IEC_OK, "sub tcmd on");
    expect(iec_node_get_bitstr(tc, &bits, &bl) == IEC_OK && bits == 1, "get sub tcmd");
    expect(iec_node_substitute_bitstr(tc, 0, 0, 2, 0) == IEC_OK, "sub tcmd off");
    expect(iec_node_get_bitstr(tc, &bits, &bl) == IEC_OK && bits == 3, "tcmd restored");
  }
  {
    IecNode *bs = iec_model_find(m, "DEMOLD0/GGIO1.Bits.stVal");
    uint8_t wr[5] = {0x80, 0x00, 0x00, 0x00, 0x01};
    uint8_t rd[8];
    int bl = 0;
    memset(rd, 0, sizeof(rd));
    expect(bs && iec_node_kind(bs) == IEC_KIND_BITSTR, "bitstr kind");
    expect(iec_node_bit_len(bs) == 40, "bitstr width 40");
    expect(iec_node_set_bitstr(bs, 1, 40) != IEC_OK, "uint32 bitstr over 32");
    expect(iec_node_set_bitstr_bytes(bs, wr, 40) == IEC_OK, "set bitstr 40");
    expect(iec_node_get_bitstr_bytes(bs, rd, sizeof(rd), &bl) == IEC_OK && bl == 40 &&
               rd[0] == 0x80 && rd[4] == 0x01,
           "get bitstr 40");
    expect(iec_node_set_bitstr_bytes(bs, wr, 39) != IEC_OK, "bitstr width mismatch");
    expect(iec_node_substitute_bitstr_bytes(bs, 1, wr, 40, 0) == IEC_OK, "sub bitstr 40");
    memset(rd, 0, sizeof(rd));
    expect(iec_node_get_bitstr_bytes(bs, rd, sizeof(rd), &bl) == IEC_OK && rd[0] == 0x80, "get sub bitstr 40");
    expect(iec_node_substitute_bitstr_bytes(bs, 0, NULL, 0, 0) == IEC_OK, "sub bitstr 40 off");
  }
  {
    IecNode *vs = iec_model_find(m, "DEMOLD0/LLN0.SetS.setVal");
    IecNode *u8 = iec_model_find(m, "DEMOLD0/GGIO1.NamU.setVal");
    char stack[8];
    memcpy(stack, "copied", 7);
    stack[7] = 0;
    expect(vs && iec_node_vis_max(vs) == 64, "vis64 max");
    expect(u8 && iec_node_vis_max(u8) == 255, "unicode255 max");
    expect(vs && iec_node_set_vis(vs, stack) == IEC_OK, "set vis copy");
    stack[0] = 'X';
    expect(iec_node_vis(vs) && strcmp(iec_node_vis(vs), "copied") == 0, "vis arena");
  }
  {
    IecNode *v32 = iec_model_find(m, "DEMOLD0/GGIO1.Nam32.setVal");
    IecNode *cur = iec_model_find(m, "DEMOLD0/GGIO1.Cur.setVal");
    char long32[34];
    memset(long32, 'a', 32);
    long32[32] = 0;
    expect(v32 && iec_node_vis_max(v32) == 32, "vis32 max");
    expect(iec_node_set_vis(v32, long32) == IEC_OK, "set vis32");
    long32[32] = 'x';
    long32[33] = 0;
    expect(iec_node_set_vis(v32, long32) != IEC_OK, "vis32 overflow");
    expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$SP$Nam32$setVal",
                               (const uint8_t *)"\x8a\x82\x00\x01\x01", 5) != IEC_OK,
           "vis control byte");
    expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$SP$Nam32$setVal",
                               (const uint8_t *)"\x8a\x82\x00\x01n", 5) == IEC_OK,
           "vis good write");
    expect(iec_model_data_write(m, "DEMOLD0", "LLN0$BR$brcb01$RptID",
                               (const uint8_t *)"\x8a\x82\x00\x01\x01", 5) != IEC_OK,
           "rptid control byte");
    expect(cur && iec_node_vis_max(cur) == 3, "currency max");
    expect(iec_node_set_vis(cur, "CNY") == IEC_OK, "set currency");
    expect(iec_node_set_vis(cur, "CNYX") != IEC_OK, "currency overflow");
  }
  {
    IecNode *obj = iec_model_find(m, "DEMOLD0/GGIO1.Obj.setSrcRef");
    char r129[131];
    memset(r129, 'A', 129);
    r129[129] = 0;
    expect(obj && iec_node_kind(obj) == IEC_KIND_VIS, "objref kind");
    expect(iec_node_vis_max(obj) == 129, "objref max");
    expect(iec_node_set_vis(obj, r129) == IEC_OK, "set objref 129");
    r129[129] = 'B';
    r129[130] = 0;
    expect(iec_node_set_vis(obj, r129) != IEC_OK, "objref overflow");
    expect(iec_node_set_vis(obj, "DEMOLD0/LLN0.SetA") == IEC_OK, "set objref");
    expect(iec_node_vis(obj) && strcmp(iec_node_vis(obj), "DEMOLD0/LLN0.SetA") == 0, "get objref");
  }
  {
    IecNode *ent = iec_model_find(m, "DEMOLD0/GGIO1.Ent.setVal");
    IecNode *bin = iec_model_find(m, "DEMOLD0/GGIO1.Bin.setVal");
    uint8_t utc[8];
    uint8_t oct[8];
    size_t on = 0;
    memset(utc, 0, 8);
    utc[3] = 42;
    expect(ent && iec_node_kind(ent) == IEC_KIND_BTIME, "entrytime kind");
    expect(iec_node_set_utc(ent, utc) == IEC_OK, "set entrytime");
    expect(iec_node_get_utc(ent, utc) == IEC_OK && utc[3] == 42, "get entrytime");
    expect(bin && iec_node_set_octet(bin, utc, 8) == IEC_OK, "set octet8");
    expect(iec_node_get_octet(bin, oct, sizeof(oct), &on) == IEC_OK && on == 8 && oct[3] == 42, "get octet8");
    expect(iec_node_octet_max(NULL) == 0, "octet max null");
    expect(iec_node_octet_max(bin) == 8, "octet8 max");
    {
      uint8_t over[9];
      memset(over, 1, 9);
      expect(iec_node_set_octet(bin, over, 9) != IEC_OK, "octet8 overflow");
    }
    {
      IecNode *oid = iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.orIdent");
      uint8_t b64[65];
      memset(b64, 0x5A, 65);
      expect(oid && iec_node_octet_max(oid) == 64, "octet64 max");
      expect(iec_node_set_octet(oid, b64, 64) == IEC_OK, "set octet64");
      expect(iec_node_set_octet(oid, b64, 65) != IEC_OK, "octet64 overflow");
    }
    {
      uint8_t su[8];
      memset(su, 7, 8);
      expect(iec_node_substitute_octet(bin, 1, su, 8, 0) == IEC_OK, "sub octet on");
      expect(iec_node_get_octet(bin, oct, sizeof(oct), &on) == IEC_OK && on == 8 && oct[0] == 7, "get sub octet");
      expect(iec_node_substitute_octet(bin, 0, NULL, 0, 0) == IEC_OK, "sub octet off");
      expect(iec_node_get_octet(bin, oct, sizeof(oct), &on) == IEC_OK && on == 8 && oct[3] == 42, "octet restored");
      expect(iec_node_substitute_octet(bin, 1, su, 9, 0) != IEC_OK, "sub octet overflow");
    }
  }
  {
    IecNode *cm_mod = iec_model_find(m, "DEMOLD0/LLN0.Mod.ctlModel");
    IecNode *st = iec_model_find(m, "DEMOLD0/LLN0.Mod.stVal");
    IecCtlCmd ic;
    int32_t iv = 0;
    memset(&ic, 0, sizeof(ic));
    ic.int_valid = 1;
    ic.int_value = 3;
    ic.client_id = 1;
    ic.or_cat = 3;
    ic.or_ident[0] = 9;
    ic.or_len = 1;
    expect(cm_mod && iec_node_set_int(cm_mod, IEC_CTL_DIRECT_NORMAL) == IEC_OK, "mod direct");
    expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) == IEC_OK, "operate int");
    expect(st && iec_node_get_int(st, &iv) == IEC_OK && iv == 3, "inc stVal");
    {
      IecNode *beh = iec_model_find(m, "DEMOLD0/LLN0.Beh.stVal");
      expect(beh && iec_node_set_int(beh, IEC_BEH_OFF) == IEC_OK, "beh off");
      expect(iec_model_ld_beh(m, "DEMOLD0") == IEC_BEH_OFF, "ld beh off");
      cause = 0;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK, "off blocks");
      expect(cause == IEC_CAUSE_BLOCKED_BY_MODE, "cause mode");
      expect(iec_node_set_int(beh, IEC_BEH_TEST) == IEC_OK, "beh test");
      ic.test = 0;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK, "test needs Test");
      ic.test = 1;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) == IEC_OK, "test operate");
      expect(iec_node_set_int(beh, IEC_BEH_ON) == IEC_OK, "beh on");
      ic.test = 1;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK, "on rejects Test");
      ic.test = 0;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_POSITION_REACHED,
             "position reached");
      ic.int_value = 4;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) == IEC_OK, "on operate");
      expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "ed1 no testmode");
      expect(iec_node_set_int(beh, IEC_BEH_OFF) == IEC_OK, "ed1 beh off");
      ic.int_value = 5;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) == IEC_OK, "ed1 ignore beh");
      expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "back ed2.1");
      expect(iec_node_set_int(beh, IEC_BEH_ON) == IEC_OK, "beh restore on");
      {
        IecNode *loc = iec_model_find(m, "DEMOLD0/LLN0.Loc.stVal");
        IecNode *hl = iec_model_find(m, "DEMOLD0/LLN0.Health.stVal");
        expect(loc && hl, "loc health leaves");
        expect(iec_model_ld_loc(m, "DEMOLD0") == 0, "ld loc remote");
        expect(iec_model_ld_health(m, "DEMOLD0") == IEC_HEALTH_OK, "ld health ok");
        expect(iec_node_set_bool(loc, 1) == IEC_OK, "loc local");
        cause = 0;
        expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK, "loc blocks");
        expect(cause == IEC_CAUSE_BLOCKED_BY_SWITCHING, "cause loc");
        expect(iec_node_set_bool(loc, 0) == IEC_OK, "loc remote");
        expect(iec_node_set_int(hl, IEC_HEALTH_ALARM) == IEC_OK, "health alarm");
        cause = 0;
        expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK, "health blocks");
        expect(cause == IEC_CAUSE_BLOCKED_BY_HEALTH, "cause health");
        expect(iec_node_set_int(hl, IEC_HEALTH_OK) == IEC_OK, "health ok");
        ic.int_value = 1;
        expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) == IEC_OK, "after loc health");
      }
    }
  }
  expect(iec_log_write(m, "LLN0", "trip") == IEC_OK && iec_log_count(m, "LLN0") == 1, "log");
  {
    char logbuf[256];
    char names[128];
    uint8_t after0[4] = {0, 0, 0, 0};
    expect(iec_log_read(NULL, "LLN0", logbuf, sizeof(logbuf)) == IEC_ERR_ARG, "log read null");
    expect(iec_log_read(m, "NOLOG", logbuf, sizeof(logbuf)) == IEC_ERR_NOT_FOUND, "log read missing");
    expect(iec_log_read(m, "LLN0", logbuf, sizeof(logbuf)) == IEC_OK && strstr(logbuf, "trip") != NULL, "log read");
    expect(iec_log_after(m, "LLN0", after0, 4, logbuf, sizeof(logbuf)) == IEC_OK && logbuf[0] == 0, "log after first");
    expect(iec_log_after(m, "LLN0", after0, 3, logbuf, sizeof(logbuf)) == IEC_ERR_ARG, "log after bad id");
    expect(iec_log_names(m, names, sizeof(names)) == IEC_OK && strstr(names, "LLN0") != NULL, "log names");
    expect(iec_log_by_time(m, "LLN0", 0, 0xffffffffu, logbuf, sizeof(logbuf)) == IEC_OK && strstr(logbuf, "trip") != NULL,
           "log by time");
    {
      uint8_t vars[1024];
      size_t vn = 99;
      IecNode *ind = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
      int bv = 0;
      expect(iec_log_vars(NULL, "LLN0", vars, sizeof(vars), &vn) == IEC_ERR_ARG, "log vars null");
      expect(iec_log_vars(m, "LLN0", vars, sizeof(vars), &vn) == IEC_OK && vn == 0, "log vars empty write");
      expect(ind && iec_node_get_bool(ind, &bv) == IEC_OK, "ind before log vars");
      expect(iec_node_set_bool(ind, bv ? 0 : 1) == IEC_OK, "ind change logs");
      expect(iec_log_vars(m, "LLN0", vars, sizeof(vars), &vn) == IEC_OK && vn > 0, "log vars after change");
      expect(iec_node_set_bool(ind, bv) == IEC_OK, "ind restore after log vars");
    }
  }
  expect(iec_file_add(m, "wave.cfg", "abc", 3) == IEC_OK, "file");
  {
    char badn[8];
    badn[0] = 'w';
    badn[1] = 0x01;
    badn[2] = 0;
    expect(iec_file_add(m, badn, "abc", 3) != IEC_OK, "file name control");
    expect(iec_file_add(m, "", "abc", 3) != IEC_OK, "file empty name");
  }
  expect(iec_file_rename(m, "wave.cfg", "wave2.cfg") == IEC_OK, "rename");
  {
    const uint8_t *p = NULL;
    size_t ln = 0;
    char fname[64];
    char fdir[128];
    uint32_t sz = 0, mt = 0;
    expect(iec_file_get(m, "wave2.cfg", &p, &ln) == IEC_OK && ln == 3, "renamed");
    expect(iec_file_count(NULL) == 0, "file count null");
    expect(iec_file_count(m) >= 1, "file count");
    expect(iec_file_name(m, 0, fname, sizeof(fname)) == IEC_OK && fname[0] != 0, "file name");
    expect(iec_file_dir(m, fdir, sizeof(fdir)) == IEC_OK && strstr(fdir, "wave2.cfg") != NULL, "file dir");
    expect(iec_file_attr(m, "wave2.cfg", &sz, &mt) == IEC_OK && sz == 3, "file attr");
    expect(iec_file_obtain(NULL, "wave2.cfg", "wave3.cfg") == IEC_ERR_ARG, "file obtain null");
    expect(iec_file_obtain(m, "missing.cfg", "wave3.cfg") == IEC_ERR_NOT_FOUND, "file obtain missing");
    expect(iec_file_obtain(m, "wave2.cfg", "wave2.cfg") == IEC_ERR_ARG, "file obtain same");
    expect(iec_file_obtain(m, "wave2.cfg", "wave3.cfg") == IEC_OK, "file obtain");
    expect(iec_file_obtain(m, "wave2.cfg", "wave3.cfg") == IEC_ERR_STATE, "file obtain dest exists");
    expect(iec_file_get(m, "wave3.cfg", &p, &ln) == IEC_OK && ln == 3, "file obtain copy");
  }
  iec_node_set_int(cm, IEC_CTL_DIRECT_NORMAL);
  memset(&cmd, 0, sizeof(cmd));
  cmd.bool_valid = 1;
  cmd.bool_value = 0;
  cmd.client_id = 1;
  cmd.oper_tm_valid = 1;
  iec_time_from_unix(0x7fffffffu, 0, 0, cmd.oper_tm);
  expect(iec_control_operate(m, "DEMOLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "time activate");
  {
    int pending = 0;
    uint8_t otm[8];
    expect(iec_control_timed(m, "DEMOLD0/CSWI1.Pos", &pending) == IEC_OK && pending == 1, "ctl timed");
    expect(iec_control_oper_tm(m, "DEMOLD0/CSWI1.Pos", otm) == IEC_OK && memcmp(otm, cmd.oper_tm, 8) == 0, "ctl oper tm");
    expect(iec_control_timed_remain_s(m, "DEMOLD0/CSWI1.Pos") > 0, "ctl timed remain");
  }
  expect(iec_node_get_bitstr(st, &bits, &bl) == IEC_OK && bits == 2, "not yet applied");
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  expect(n && iec_node_set_bool(n, 1) == IEC_OK, "lcb trigger");
  expect(iec_log_count(m, "LLN0") >= 2, "lcb logged");
  iec_model_destroy(m);
}

