/* test_main.c：模型读写与取代。 */
/* 检查域名、读写、取代和报告标识。 */
static void test_model(const char *path) {
  IecModel *m = NULL;
  IecNode *n;
  int v = 0;
  float f = 0;
  uint32_t bits = 0;
  int bl = 0;
  int i, br = 0, ur = 0;
  const char *a, *b;
  if (load(path, &m) != IEC_OK) return;
  expect(strcmp(iec_fc_name(IEC_FC_ST), "ST") == 0 && strcmp(iec_fc_name(IEC_FC_BR), "BR") == 0 &&
             strcmp(iec_fc_name(IEC_FC_US), "US") == 0 && strcmp(iec_fc_name(IEC_FC_SR), "SR") == 0 &&
             strcmp(iec_fc_name(IEC_FC_XX), "XX") == 0 && iec_fc_name(-1)[0] == 0,
         "fc names");
  expect(strcmp(iec_kind_name(IEC_KIND_BOOL), "bool") == 0 && strcmp(iec_kind_name(IEC_KIND_UTC), "utc") == 0 &&
             strcmp(iec_kind_name(IEC_KIND_ARRAY), "array") == 0 && strcmp(iec_kind_name(IEC_KIND_ENUM), "enum") == 0 &&
             strcmp(iec_kind_name(IEC_KIND_UTF8), "utf8") == 0 && strcmp(iec_kind_name(IEC_KIND_BTIME), "btime") == 0 &&
             iec_kind_name(-1)[0] == 0,
         "kind names");
  expect(iec_model_domain_count(m) == 1, "one domain");
  expect(strcmp(iec_model_domain_name(m, 0), "DEMOLD0") == 0, "domain name");
  expect(iec_model_ln_count(NULL, "DEMOLD0") == 0, "ln count null");
  expect(iec_model_ln_count(m, "NOPE") == 0, "ln count missing");
  expect(iec_model_ln_count(m, "DEMOLD0") == 5, "ln count");
  expect(iec_model_ln_count(m, NULL) == 5, "ln count first ld");
  expect(iec_model_ln_count(m, "") == 5, "ln count empty domain");
  expect(iec_model_ln_at(NULL, "DEMOLD0", 0) == NULL, "ln at null");
  expect(iec_model_ln_at(m, "DEMOLD0", -1) == NULL, "ln at neg");
  expect(iec_model_ln_at(m, "DEMOLD0", 5) == NULL, "ln at oob");
  expect(iec_model_ln_at(m, "NOPE", 0) == NULL, "ln at missing ld");
  {
    IecNode *ln0 = iec_model_ln_at(m, "DEMOLD0", 0);
    int seen_lln0 = 0, seen_ggio = 0, seen_cswi = 0, k;
    expect(ln0 && strcmp(iec_node_name(ln0), "LLN0") == 0, "ln at 0 LLN0");
    for (k = 0; k < iec_model_ln_count(m, "DEMOLD0"); k++) {
      const char *nm = iec_node_name(iec_model_ln_at(m, "DEMOLD0", k));
      if (nm && strcmp(nm, "LLN0") == 0) seen_lln0 = 1;
      if (nm && strcmp(nm, "GGIO1") == 0) seen_ggio = 1;
      if (nm && strcmp(nm, "CSWI1") == 0) seen_cswi = 1;
    }
    expect(seen_lln0 && seen_ggio && seen_cswi, "ln names");
    expect(iec_model_ln_at(m, NULL, 0) == ln0, "ln at first ld");
  }
  {
    IecNode *mag = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
    float fv = 0;
    expect(mag && iec_node_get_float(mag, &fv) == IEC_OK && fv > 0.2f && fv < 0.3f, "nested sdi mag f");
  }
  {
    IecModel *bad = iec_model_create();
    static const char xml[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"X\"/><IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"MISSING\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"OTHER\" lnClass=\"LLN0\"/></DataTypeTemplates></SCL>";
    expect(bad != NULL, "missing type model");
    expect(bad && iec_model_load_memory(bad, xml, strlen(xml)) == IEC_ERR_PARSE, "missing lnodetype");
    iec_model_destroy(bad);
  }
  {
    IecModel *im = iec_model_create();
    static const char iedtype[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\" type=\"T1\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\" iedType=\"T1\"><DO name=\"Mod\" type=\"SPS_T\"/>"
        "<DO name=\"NamPlt\" type=\"LPL_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<DOType id=\"LPL_T\" cdc=\"LPL\"><DA name=\"vendor\" fc=\"DC\" bType=\"VisString255\"/>"
        "<DA name=\"swRev\" fc=\"DC\" bType=\"VisString255\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dup[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\" type=\"T1\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\" iedType=\"T1\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\" iedType=\"T1\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(im && iec_model_load_memory(im, iedtype, strlen(iedtype)) == IEC_OK, "iedType load");
    expect(im && iec_model_find(im, "XLD0/LLN0.NamPlt.vendor") != NULL, "iedType pick");
    iec_model_destroy(im);
    im = iec_model_create();
    expect(im && iec_model_load_memory(im, dup, strlen(dup)) == IEC_ERR_PARSE, "iedType duplicate");
    iec_model_destroy(im);
  }
  {
    IecModel *im = iec_model_create();
    IecNode *op, *ind;
    uint8_t buf[256];
    size_t nout = 0;
    int v = 0;
    static const char xml[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Op\" type=\"SPS_T\" transient=\"true\"/>"
        "<DO name=\"Ind\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(im && iec_model_load_memory(im, xml, strlen(xml)) == IEC_OK, "transient load");
    op = im ? iec_model_find(im, "XLD0/LLN0.Op.stVal") : NULL;
    ind = im ? iec_model_find(im, "XLD0/LLN0.Ind.stVal") : NULL;
    expect(op && iec_node_transient(op) == 1, "transient flag");
    expect(ind && iec_node_transient(ind) == 0, "transient off");
    expect(op && iec_node_set_bool(op, 1) == IEC_OK, "transient set");
    expect(op && iec_node_get_bool(op, &v) == IEC_OK && v == 1, "transient hold");
    expect(im && iec_model_data_read(im, "XLD0", "LLN0$ST$Op", buf, sizeof(buf), &nout) == IEC_OK, "transient read");
    expect(op && iec_node_get_bool(op, &v) == IEC_OK && v == 0, "transient consume");
    expect(ind && iec_node_set_bool(ind, 1) == IEC_OK, "steady set");
    expect(im && iec_model_data_read(im, "XLD0", "LLN0$ST$Ind", buf, sizeof(buf), &nout) == IEC_OK, "steady read");
    expect(ind && iec_node_get_bool(ind, &v) == IEC_OK && v == 1, "steady keep");
    iec_model_destroy(im);
  }
  {
    IecModel *im = iec_model_create();
    IecNode *seld;
    IecCtlCmd cmd;
    int v = 0, cause = 0;
    static const char xml[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
        "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"DPC_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<DOType id=\"DPC_T\" cdc=\"DPC\">"
        "<DA name=\"stVal\" fc=\"ST\" bType=\"Dbpos\"/>"
        "<DA name=\"stSeld\" fc=\"ST\" bType=\"BOOLEAN\"/>"
        "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"><Val>2</Val></DA>"
        "<DA name=\"sboTimeout\" fc=\"CF\" bType=\"INT32\"><Val>30000</Val></DA>"
        "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
        "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<DAType id=\"OperBool\">"
        "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
        "<BDA name=\"origin\" bType=\"Struct\" type=\"Originator\"/>"
        "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
        "<BDA name=\"T\" bType=\"Timestamp\"/>"
        "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
        "<BDA name=\"Check\" bType=\"Check\"/>"
        "</DAType>"
        "<DAType id=\"Originator\">"
        "<BDA name=\"orCat\" bType=\"INT32\"/>"
        "<BDA name=\"orIdent\" bType=\"Octet64\"/>"
        "</DAType>"
        "</DataTypeTemplates></SCL>";
    expect(im && iec_model_load_memory(im, xml, strlen(xml)) == IEC_OK, "stSeld load");
    seld = im ? iec_model_find(im, "XLD0/CSWI1.Pos.stSeld") : NULL;
    expect(seld && iec_node_get_bool(seld, &v) == IEC_OK && v == 0, "stSeld idle");
    expect(im && iec_control_cancel(im, "XLD0/CSWI1.Pos", 1, &cause) != IEC_OK &&
               cause == IEC_CAUSE_OBJECT_NOT_SELECTED,
           "cancel idle");
    {
      static const uint8_t on[] = {0x83, 0x82, 0x00, 0x01, 0x01};
      expect(im && iec_model_data_write(im, "XLD0", "CSWI1$ST$Pos$stSeld", on, sizeof(on)) != IEC_OK, "stSeld write denied");
      expect(seld && iec_node_get_bool(seld, &v) == IEC_OK && v == 0, "stSeld write ignored");
    }
    expect(im && iec_control_select(im, "XLD0/CSWI1.Pos", 1, 0, &cause) == IEC_OK, "stSeld select");
    expect(im && iec_model_data_write(im, "XLD0", "CSWI1$CF$Pos$ctlModel",
                                     (const uint8_t *)"\x85\x82\x00\x01\x01", 5) != IEC_OK,
           "ctlModel locked");
    expect(im && iec_model_data_write(im, "XLD0", "CSWI1$CF$Pos$sboTimeout",
                                     (const uint8_t *)"\x85\x82\x00\x01\x32", 5) != IEC_OK,
           "sboTimeout locked");
    expect(seld && iec_node_get_bool(seld, &v) == IEC_OK && v == 1, "stSeld on");
    expect(im && iec_control_cancel(im, "XLD0/CSWI1.Pos", 1, &cause) == IEC_OK, "stSeld cancel");
    expect(im && iec_model_data_write(im, "XLD0", "CSWI1$CF$Pos$ctlModel",
                                     (const uint8_t *)"\x85\x82\x00\x01\x09", 5) != IEC_OK,
           "ctlModel range");
    expect(im && iec_model_data_write(im, "XLD0", "CSWI1$CF$Pos$sboTimeout",
                                     (const uint8_t *)"\x85\x82\x00\x01\xff", 5) != IEC_OK,
           "sboTimeout negative");
    expect(im && iec_model_data_write(im, "XLD0", "CSWI1$CF$Pos$sboTimeout",
                                     (const uint8_t *)"\x85\x82\x00\x01\x32", 5) == IEC_OK,
           "sboTimeout write");
    expect(im && iec_control_select(im, "XLD0/CSWI1.Pos", 1, 0, &cause) == IEC_OK, "sboTimeout short select");
    iec_control_tick(im, iec_mono_ms());
    iec_control_tick(im, iec_mono_ms() + 200);
    {
      int sel = 1;
      expect(im && iec_control_selected(im, "XLD0/CSWI1.Pos", &sel, NULL) == IEC_OK && sel == 0,
             "sboTimeout refresh");
    }
    expect(seld && iec_node_get_bool(seld, &v) == IEC_OK && v == 0, "stSeld off");
    expect(im && iec_control_select(im, "XLD0/CSWI1.Pos", 1, 0, &cause) == IEC_OK, "stSeld select2");
    memset(&cmd, 0, sizeof(cmd));
    cmd.client_id = 1;
    cmd.bool_valid = 1;
    cmd.bool_value = 1;
    expect(im && iec_control_operate(im, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "stSeld operate");
    expect(seld && iec_node_get_bool(seld, &v) == IEC_OK && v == 0, "stSeld after operate");
    iec_model_destroy(im);
  }
  {
    IecModel *im = iec_model_create();
    static const char badln[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"><Foo/></LN0></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char okpriv[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Private type=\"iec61850\">x</Private></LN0></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badattr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\" foo=\"1\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(im && iec_model_load_memory(im, badln, strlen(badln)) == IEC_ERR_PARSE, "unknown ln child");
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badel[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<Foo/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badel, strlen(badel)) == IEC_ERR_PARSE, "unregistered scl element");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    expect(im && iec_model_load_memory(im, badattr, strlen(badattr)) == IEC_ERR_PARSE, "unknown ied attr");
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badsvc[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><ReadWrite foo=\"1\"/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badsvc, strlen(badsvc)) == IEC_ERR_PARSE, "unknown services attr");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badsk[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><ReadWrite><Foo/></ReadWrite></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badsk, strlen(badsk)) == IEC_ERR_PARSE, "unknown services child");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badss[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<Substation name=\"S1\"><Foo/></Substation>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badss, strlen(badss)) == IEC_ERR_PARSE, "unknown substation child");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badu8[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"NamU\"><DAI name=\"setVal\"><Val>\xff</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"NamU\" type=\"VUD_T\"/></LNodeType>"
          "<DOType id=\"VUD_T\" cdc=\"VSG\"><DA name=\"setVal\" fc=\"SP\" bType=\"Unicode255\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badu8, strlen(badu8)) == IEC_ERR_PARSE, "utf8 scl bad");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char baddesc[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\" desc=\"\xff\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
          "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, baddesc, strlen(baddesc)) == IEC_ERR_PARSE, "utf8 desc bad");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badgs[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server><GOOSESecurity name=\"c1\" serialNumber=\"1\"><Foo/></GOOSESecurity></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badgs, strlen(badgs)) == IEC_ERR_PARSE, "unknown goose security child");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badcm[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"ctlModel\"><Val>9</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"INC_T\"/></LNodeType>"
          "<DOType id=\"INC_T\" cdc=\"INC\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT32\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badcm, strlen(badcm)) == IEC_ERR_PARSE, "ctlModel scl range");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badto[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"sboTimeout\"><Val>-1</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"INC_T\"/></LNodeType>"
          "<DOType id=\"INC_T\" cdc=\"INC\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT32\"/>"
          "<DA name=\"sboTimeout\" fc=\"CF\" bType=\"INT32\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badto, strlen(badto)) == IEC_ERR_PARSE, "sboTimeout scl negative");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    expect(im && iec_model_load_memory(im, okpriv, strlen(okpriv)) == IEC_OK, "ln private child");
    iec_model_destroy(im);
  }
  expect(iec_model_dataset_count(NULL, "DEMOLD0") == 0, "ds count null");
  expect(iec_model_dataset_count(m, "NOPE") == 0, "ds count missing");
  expect(iec_model_dataset_count(m, "DEMOLD0") == 1, "ds count");
  expect(iec_model_dataset_count(m, NULL) == 1, "ds count first ld");
  {
    char dsitem[64];
    char tiny[4];
    expect(iec_model_dataset_item(NULL, "DEMOLD0", 0, dsitem, sizeof(dsitem)) == IEC_ERR_ARG, "ds item null model");
    expect(iec_model_dataset_item(m, "DEMOLD0", 0, NULL, sizeof(dsitem)) == IEC_ERR_ARG, "ds item null dst");
    expect(iec_model_dataset_item(m, "DEMOLD0", 0, tiny, sizeof(tiny)) == IEC_ERR_ARG, "ds item tiny");
    expect(iec_model_dataset_item(m, "DEMOLD0", -1, dsitem, sizeof(dsitem)) == IEC_ERR_ARG, "ds item neg");
    expect(iec_model_dataset_item(m, "DEMOLD0", 1, dsitem, sizeof(dsitem)) == IEC_ERR_NOT_FOUND, "ds item oob");
    expect(iec_model_dataset_item(m, "NOPE", 0, dsitem, sizeof(dsitem)) == IEC_ERR_NOT_FOUND, "ds item missing ld");
    expect(iec_model_dataset_item(m, "DEMOLD0", 0, dsitem, sizeof(dsitem)) == IEC_OK &&
               strcmp(dsitem, "LLN0$dsMeas") == 0,
           "ds item");
    expect(iec_model_dataset_item(m, NULL, 0, dsitem, sizeof(dsitem)) == IEC_OK && strcmp(dsitem, "LLN0$dsMeas") == 0,
           "ds item first ld");
    expect(iec_model_dataset_member_count(NULL, "DEMOLD0", "LLN0$dsMeas") == 0, "ds mem count null");
    expect(iec_model_dataset_member_count(m, "DEMOLD0", "LLN0$nope") == 0, "ds mem count missing");
    expect(iec_model_dataset_member_count(m, "DEMOLD0", "LLN0$dsMeas") == 2, "ds mem count");
    expect(iec_model_dataset_member_count(m, NULL, "LLN0$dsMeas") == 2, "ds mem count first ld");
    expect(iec_model_dataset_member_at(NULL, "DEMOLD0", "LLN0$dsMeas", 0) == NULL, "ds mem at null");
    expect(iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$dsMeas", -1) == NULL, "ds mem at neg");
    expect(iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$dsMeas", 2) == NULL, "ds mem at oob");
    expect(iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$nope", 0) == NULL, "ds mem at missing");
    expect(iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$dsMeas", 0) ==
               iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal"),
           "ds mem 0");
    expect(iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$dsMeas", 1) ==
               iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f"),
           "ds mem 1");
    expect(iec_model_dataset_member_at(m, NULL, "LLN0$dsMeas", 0) == iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal"),
           "ds mem first ld");
    expect(iec_model_dataset_dynamic(NULL, "DEMOLD0", "LLN0$dsMeas") == 0, "ds dyn null");
    expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$nope") == 0, "ds dyn missing");
    expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$dsMeas") == 0, "ds dyn scl");
    expect(iec_model_dataset_dynamic(m, NULL, "LLN0$dsMeas") == 0, "ds dyn first ld");
    {
      const char *tmp_mem[] = {"GGIO1$ST$Ind1$stVal"};
      expect(iec_model_dataset_create(NULL, "DEMOLD0", "LLN0$dsDev", tmp_mem, 1) == IEC_ERR_ARG, "ds create null");
      expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsEmpty", tmp_mem, 0) == IEC_ERR_ARG, "ds create empty");
      expect(iec_model_dataset_create(m, "DEMOLD0", "bad", tmp_mem, 1) == IEC_ERR_ARG, "ds create bad");
      {
        const char *many[257];
        int k;
        for (k = 0; k < 257; k++) many[k] = tmp_mem[0];
        expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsMany", many, 257) == IEC_ERR_ARG,
               "ds attr default"); /* 没写 maxAttributes 时最多 256 个成员 */
      }
      {
        const char *dupm[] = {"GGIO1$ST$Ind1$stVal", "GGIO1$ST$Ind1$stVal"};
        expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsDupM", dupm, 2) == IEC_ERR_ARG, "ds create dup mem");
      }
      expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsDev", tmp_mem, 1) == IEC_OK, "ds create");
      expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$dsDev") == 1, "ds create dyn");
      expect(iec_model_dataset_member_count(m, "DEMOLD0", "LLN0$dsDev") == 1, "ds create mem");
      expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsDev", tmp_mem, 1) == IEC_ERR_STATE, "ds create dup");
      expect(iec_model_dataset_delete(NULL, "DEMOLD0", "LLN0$dsDev") == IEC_ERR_ARG, "ds delete null");
      expect(iec_model_dataset_delete(m, "DEMOLD0", "LLN0$dsMeas") == IEC_ERR_STATE, "ds delete scl");
      expect(iec_model_dataset_delete(m, "DEMOLD0", "LLN0$dsDev") == IEC_OK, "ds delete");
      expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$dsDev") == 0, "ds delete gone");
      expect(iec_model_dataset_delete(m, "DEMOLD0", "LLN0$dsDev") == IEC_ERR_NOT_FOUND, "ds delete missing");
    }
    {
      IecModel *mm = NULL;
      const char *one[] = {"GGIO1$ST$Ind1$stVal"};
      const char *orig[] = {"GGIO1$ST$Ind1$stVal", "GGIO1$MX$AnIn1$mag$f"};
      const char *dupm[] = {"GGIO1$ST$Ind1$stVal", "GGIO1$ST$Ind1$stVal"};
      uint32_t grev, rrev;
      if (load(path, &mm) != IEC_OK) return;
      grev = iec_goose_conf_rev(mm, 0);
      rrev = iec_report_conf_rev(mm, 0);
      expect(iec_model_conf_ds_modify(mm) == 1, "demo modify default");
      expect(iec_model_dataset_modify(NULL, "DEMOLD0", "LLN0$dsMeas", one, 1) == IEC_ERR_ARG, "ds modify null");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsMeas", one, 0) == IEC_ERR_ARG, "ds modify empty");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsMeas", one, 1) == IEC_ERR_STATE, "ds modify enabled");
      expect(iec_goose_enable(mm, 0, 0) == IEC_OK, "goose off modify");
      expect(iec_sv_enable(mm, 0, 0) == IEC_OK && iec_sv_enable(mm, 1, 0) == IEC_OK, "sv off modify");
      expect(iec_lcb_enable(mm, 0, 0) == IEC_OK, "lcb off modify");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsMeas", dupm, 2) == IEC_ERR_ARG, "ds modify dup");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$nope", one, 1) == IEC_ERR_NOT_FOUND, "ds modify missing");
      expect(iec_model_dataset_create(mm, "DEMOLD0", "LLN0$dsDynM", one, 1) == IEC_OK, "ds dyn for modify");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsDynM", one, 1) == IEC_ERR_STATE, "ds modify dyn");
      expect(iec_model_dataset_delete(mm, "DEMOLD0", "LLN0$dsDynM") == IEC_OK, "ds dyn modify gone");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsMeas", one, 1) == IEC_OK, "ds modify");
      expect(iec_model_dataset_member_count(mm, "DEMOLD0", "LLN0$dsMeas") == 1, "ds modify nmem");
      expect(iec_goose_conf_rev(mm, 0) == grev + 1, "ds modify goose confrev");
      expect(iec_report_conf_rev(mm, 0) == rrev + 1, "ds modify rpt confrev");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsMeas", orig, 2) == IEC_OK, "ds modify restore");
      expect(iec_model_dataset_member_count(mm, "DEMOLD0", "LLN0$dsMeas") == 2, "ds modify restore nmem");
      iec_model_destroy(mm);
    }
    {
      const char *rw_mem[] = {"GGIO1$ST$Ind1$stVal"};
      uint8_t dsbuf[64];
      size_t dsn = 0;
      const uint8_t offv[] = {0x83, 0x01, 0x00};
      int bv = 1;
      IecNode *st = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
      expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsRw", rw_mem, 1) == IEC_OK, "ds rw create");
      expect(iec_model_dataset_read(NULL, "DEMOLD0", "LLN0$dsRw", dsbuf, sizeof(dsbuf), &dsn) == IEC_ERR_ARG,
             "ds read null");
      expect(iec_model_dataset_read(m, "DEMOLD0", "LLN0$nope", dsbuf, sizeof(dsbuf), &dsn) == IEC_ERR_NOT_FOUND,
             "ds read missing");
      expect(iec_model_dataset_read(m, "DEMOLD0", "LLN0$dsRw", dsbuf, sizeof(dsbuf), &dsn) == IEC_OK && dsn > 0,
             "ds read");
      expect(iec_model_dataset_write(m, "DEMOLD0", "LLN0$dsRw", offv, sizeof(offv)) == IEC_OK, "ds write 0");
      {
        uint8_t badt[3] = {0x81, 0x01, 0x00};
        expect(iec_model_dataset_write(m, "DEMOLD0", "LLN0$dsRw", badt, sizeof(badt)) == IEC_ERR_PARSE,
               "ds write data tag");
      }
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "ds write applied");
      expect(iec_model_dataset_write(m, "DEMOLD0", "LLN0$dsRw", dsbuf, dsn) == IEC_OK, "ds write restore");
      {
        uint8_t extra[8];
        memcpy(extra, offv, sizeof(offv));
        extra[3] = 0x83;
        extra[4] = 0x01;
        extra[5] = 0x00;
        expect(iec_model_dataset_write(m, "DEMOLD0", "LLN0$dsRw", extra, 6) != IEC_OK, "ds write leftover");
      }
      {
        uint8_t tail[4] = {0x83, 0x01, 0x00, 0x00};
        expect(iec_model_dataset_write(m, "DEMOLD0", "LLN0$dsRw", tail, 4) != IEC_OK, "ds write tail");
      }
      expect(iec_model_dataset_delete(m, "DEMOLD0", "LLN0$dsRw") == IEC_OK, "ds rw delete");
    }
    {
      char names[16384], kind[16], text[512], dir[256];
      uint8_t all[4096], one[256];
      size_t an = 0, on = 0;
      int bv = 0;
      IecNode *st = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
      const uint8_t offv[] = {0x83, 0x01, 0x00};
      expect(iec_model_names(NULL, "DEMOLD0", IEC_NAME_VAR, names, sizeof(names)) == IEC_ERR_ARG, "names null");
      expect(iec_model_names(m, "DEMOLD0", 1, names, sizeof(names)) == IEC_ERR_ARG, "names unknown class");
      expect(iec_model_server_dir(m, names, sizeof(names)) == IEC_OK && strstr(names, "DEMOLD0") != NULL, "server dir");
      expect(iec_model_ln_dir(m, "DEMOLD0", names, sizeof(names)) == IEC_OK && strstr(names, "GGIO1") != NULL, "ln dir");
      expect(iec_model_ln_objects(m, "DEMOLD0", "GGIO1", IEC_LN_DATA, names, sizeof(names)) == IEC_OK &&
                 strstr(names, "GGIO1$ST$Ind1") != NULL,
             "ln objects");
      expect(iec_model_names(m, "DEMOLD0", IEC_NAME_VAR, names, sizeof(names)) == IEC_OK &&
                 strstr(names, "LLN0$GO$gcb$GoEna") != NULL,
             "model names cb attr");
      expect(iec_model_ln_objects(m, "DEMOLD0", "LLN0", IEC_LN_GOCB, names, sizeof(names)) == IEC_OK &&
                 strstr(names, "LLN0$GO$gcb") != NULL && strstr(names, "GoEna") == NULL,
             "ln gocb no attr");
      expect(iec_model_dataset_dir(m, "DEMOLD0", "LLN0$dsMeas", names, sizeof(names)) == IEC_OK && names[0] != 0,
             "ds dir");
      expect(iec_model_data_dir(m, "DEMOLD0", "GGIO1$ST$Ind1", dir, sizeof(dir)) == IEC_OK && strstr(dir, "stVal") != NULL,
             "data dir");
      expect(iec_model_data_dir(m, "DEMOLD0", "LLN0$GO$gcb", dir, sizeof(dir)) == IEC_OK && strstr(dir, "GoEna") != NULL &&
                 strstr(dir, "GoCBRef") != NULL,
             "gocb dir");
      expect(iec_model_data_def(m, "DEMOLD0", "LLN0$GO$gcb", kind, sizeof(kind)) == IEC_OK && strcmp(kind, "struct") == 0,
             "gocb def");
      expect(iec_model_data_dir(m, "DEMOLD0", "LLN0$MS$svcb", dir, sizeof(dir)) == IEC_OK && strstr(dir, "SvCBRef") != NULL,
             "svcb dir");
      expect(iec_model_data_dir(m, "DEMOLD0", "LLN0$GO$gcb$DstAddress", dir, sizeof(dir)) == IEC_OK &&
                 strstr(dir, "Addr") != NULL && strstr(dir, "APPID") != NULL,
             "gocb phy dir");
      expect(iec_model_data_def(m, "DEMOLD0", "LLN0$GO$gcb$DstAddress$Addr", kind, sizeof(kind)) == IEC_OK &&
                 strcmp(kind, "octet") == 0,
             "gocb phy addr def");
      {
        uint8_t phyv[32];
        size_t phyn = 0;
        expect(iec_model_data_read(m, "DEMOLD0", "LLN0$GO$gcb$DstAddress$Addr", phyv, sizeof(phyv), &phyn) == IEC_OK &&
                   phyn >= 8 && phyv[0] == 0x89,
               "gocb phy addr");
      }
      expect(iec_model_data_def(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal", kind, sizeof(kind)) == IEC_OK &&
                 strcmp(kind, "bool") == 0,
             "data def");
      expect(iec_model_data_def_text(m, "DEMOLD0", "GGIO1$ST$Ind1", text, sizeof(text)) == IEC_OK &&
                 strstr(text, "stVal:bool") != NULL,
             "data def text");
      expect(iec_model_data_read(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal", one, sizeof(one), &on) == IEC_OK && on > 0,
             "data read");
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK, "stVal before write");
      expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal", offv, sizeof(offv)) == IEC_OK, "data write");
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "data write applied");
      expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal", one, on) == IEC_OK, "data write restore");
      expect(iec_model_read_all(m, "DEMOLD0", "GGIO1", all, sizeof(all), &an) == IEC_OK && an > 0, "read all");
      expect(iec_model_all_cb(m, "DEMOLD0", "LLN0", names, sizeof(names)) == IEC_OK && strstr(names, "LLN0$") != NULL,
             "all cb");
      expect(iec_model_all_cb_values(m, "DEMOLD0", "LLN0", all, sizeof(all), &an) == IEC_OK && an > 0, "all cb values");
    }
    {
      char vendor[64], mdl[64], rev[80], mem[160];
      uint32_t logical = 1, physical = 1, entries = 99;
      int idx = -1;
      expect(iec_model_identify(NULL, vendor, sizeof(vendor), mdl, sizeof(mdl), rev, sizeof(rev)) == IEC_ERR_ARG,
             "identify null");
      expect(iec_model_identify(m, vendor, sizeof(vendor), mdl, sizeof(mdl), rev, sizeof(rev)) == IEC_OK &&
                 vendor[0] != 0 && mdl[0] != 0 && rev[0] != 0,
             "identify");
      expect(iec_model_status(m, &logical, &physical) == IEC_OK && logical == 0 && physical == 0, "status");
      expect(iec_model_set_status(m, 1, 2) == IEC_OK, "set status");
      expect(iec_model_status(m, &logical, &physical) == IEC_OK && logical == 1 && physical == 2, "status after set");
      expect(iec_model_set_status(m, 4, 0) == IEC_ERR_ARG, "set status range");
      expect(iec_model_set_status(m, 0, 0) == IEC_OK, "status restore");
      expect(iec_goose_ref(m, "DEMOLD0", "LLN0$GO$gcb", 0, mem, sizeof(mem)) == IEC_OK && strstr(mem, "Ind1") != NULL,
             "goose ref");
      expect(iec_goose_element(m, "DEMOLD0", "LLN0$GO$gcb", mem, &idx) == IEC_OK && idx == 0, "goose element");
      expect(iec_sv_ref(m, "DEMOLD0", "LLN0$MS$svcb", 1, mem, sizeof(mem)) == IEC_OK && mem[0] != 0, "sv ref");
      expect(iec_sv_element(m, "DEMOLD0", "LLN0$MS$svcb", mem, &idx) == IEC_OK && idx == 1, "sv element");
      expect(iec_model_ds_ref(m, "DEMOLD0", "LLN0$RP$urcb01", 0, mem, sizeof(mem)) == IEC_OK, "rcb ds ref");
      expect(iec_model_ds_element(m, "DEMOLD0", "LLN0$RP$urcb01", mem, &idx) == IEC_OK && idx == 0, "rcb ds element");
      expect(iec_log_status(m, "LLN0", &entries) == IEC_OK, "log status exists");
      expect(iec_log_status(m, "NOLOG", &entries) == IEC_ERR_NOT_FOUND, "log status missing");
    }
  }
  expect(strcmp(iec_model_ied_name(m), "DEMO") == 0, "ied name");
  expect(strcmp(iec_model_ap_name(m), "S1") == 0, "ap name");
  {
    char ip[16], sub[16], gw[16];
    uint16_t outer = 1;
    expect(iec_model_ip(m, ip, sizeof(ip)) == IEC_OK && strcmp(ip, "192.168.1.10") == 0, "scl ip");
    expect(iec_model_ip_subnet(m, sub, sizeof(sub)) == IEC_OK && strcmp(sub, "255.255.255.0") == 0, "scl subnet");
    expect(iec_model_ip_gateway(m, gw, sizeof(gw)) == IEC_OK && strcmp(gw, "192.168.1.1") == 0, "scl gateway");
    expect(iec_model_mms_port(m) == 102, "scl mms port");
    expect(iec_model_server_timeout(m) == 30, "scl server timeout");
    expect(iec_model_auth(m) == IEC_AUTH_NONE, "scl auth none");
    expect(iec_goose_qinq(m, 0, &outer) == IEC_OK && outer == 0, "goose qinq default");
    expect(iec_sv_qinq(m, 0, &outer) == IEC_OK && outer == 0, "sv qinq default");
  }
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  expect(n != NULL, "find stVal");
  {
    char ref[160];
    char tiny[8];
    expect(iec_node_obj_ref(NULL, ref, sizeof(ref)) == IEC_ERR_ARG, "obj ref null");
    expect(iec_node_obj_ref(n, NULL, sizeof(ref)) == IEC_ERR_ARG, "obj ref dst");
    expect(iec_node_obj_ref(n, tiny, sizeof(tiny)) == IEC_ERR_ARG, "obj ref tiny");
    expect(iec_node_obj_ref(n, ref, sizeof(ref)) == IEC_OK && strcmp(ref, "DEMOLD0/GGIO1.Ind1.stVal") == 0, "obj ref");
    expect(iec_model_find(m, ref) == n, "obj ref roundtrip");
    expect(iec_node_mms_item(NULL, ref, sizeof(ref)) == IEC_ERR_ARG, "mms item null");
    expect(iec_node_mms_item(n, NULL, sizeof(ref)) == IEC_ERR_ARG, "mms item dst");
    expect(iec_node_mms_item(n, tiny, sizeof(tiny)) == IEC_ERR_ARG, "mms item tiny");
    expect(iec_node_mms_item(n, ref, sizeof(ref)) == IEC_OK && strcmp(ref, "GGIO1$ST$Ind1$stVal") == 0, "mms item");
    {
      IecNode *got = NULL;
      char fcs[8];
      expect(iec_model_lookup_mms(NULL, "DEMOLD0", ref, &got, fcs, sizeof(fcs)) == IEC_ERR_ARG, "lookup null model");
      expect(iec_model_lookup_mms(m, NULL, ref, &got, fcs, sizeof(fcs)) == IEC_ERR_ARG, "lookup null domain");
      expect(iec_model_lookup_mms(m, "DEMOLD0", ref, NULL, fcs, sizeof(fcs)) == IEC_ERR_ARG, "lookup null out");
      expect(iec_model_lookup_mms(m, "DEMOLD0", ref, &got, fcs, sizeof(fcs)) == IEC_OK && got == n &&
                 strcmp(fcs, "ST") == 0,
             "lookup mms");
      expect(iec_model_lookup_mms(m, "DEMOLD0", "NOPE$ST$x", &got, fcs, sizeof(fcs)) == IEC_ERR_NOT_FOUND,
             "lookup missing");
      {
        char fctiny[2];
        expect(iec_model_lookup_mms(m, "DEMOLD0", ref, &got, fctiny, sizeof(fctiny)) == IEC_ERR_ARG, "lookup fc tiny");
      }
    }
  }
  {
    IecNode *ind = iec_model_find(m, "DEMOLD0/GGIO1.Ind1");
    expect(ind && iec_node_child_named(ind, "stVal") == n, "named stVal");
    expect(iec_node_child_named(ind, "q") != NULL, "named q");
  }
  {
    IecNode *arr = iec_model_find(m, "DEMOLD0/GGIO1.AnIn2.cVal");
    IecNode *e0 = iec_model_find(m, "DEMOLD0/GGIO1.AnIn2.cVal.0");
    IecNode *en = iec_model_find(m, "DEMOLD0/GGIO1.AnIn2.mod");
    int32_t ev = 0;
    IecNode *e0b = iec_model_find(m, "DEMOLD0/GGIO1.AnIn2.cVal(0)");
    expect(arr && e0, "array node");
    expect(e0b == e0, "array index path");
    expect(iec_node_kind(arr) == IEC_KIND_ARRAY, "array kind");
    expect(iec_node_child_count(NULL) == 0, "child count null");
    expect(iec_node_child_count(arr) == 4, "array count");
    expect(iec_node_child_at(arr, 0) == e0, "array child 0");
    expect(iec_node_child_at(arr, 3) && strcmp(iec_node_name(iec_node_child_at(arr, 3)), "3") == 0, "array child 3");
    expect(iec_node_child_at(arr, 4) == NULL, "array child oob");
    expect(iec_node_child_at(arr, -1) == NULL, "array child neg");
    expect(iec_node_child_named(NULL, "0") == NULL, "named null parent");
    expect(iec_node_child_named(arr, NULL) == NULL, "named null name");
    expect(iec_node_child_named(arr, "0") == e0, "named array 0");
    {
      char aref[160];
      expect(iec_node_obj_ref(e0, aref, sizeof(aref)) == IEC_OK && strcmp(aref, "DEMOLD0/GGIO1.AnIn2.cVal.0") == 0,
             "array obj ref");
      expect(iec_node_mms_item(e0, aref, sizeof(aref)) == IEC_OK && strcmp(aref, "GGIO1$MX$AnIn2$cVal$0") == 0,
             "array mms item");
      {
        IecNode *got = NULL;
        char fcs[8];
        expect(iec_model_lookup_mms(m, "DEMOLD0", aref, &got, fcs, sizeof(fcs)) == IEC_OK && got == e0 &&
                   strcmp(fcs, "MX") == 0,
               "lookup array mms");
        expect(iec_model_lookup_mms(m, "DEMOLD0", "GGIO1$MX$AnIn2$cVal(0)", &got, fcs, sizeof(fcs)) == IEC_OK &&
                   got == e0,
               "lookup array paren");
      }
    }
    expect(iec_node_child_named(arr, "nope") == NULL, "named missing");
    expect(en && iec_node_kind(en) == IEC_KIND_ENUM, "enum kind");
    expect(iec_node_bit_len(en) == 8, "enum bits");
    expect(iec_node_set_int(en, 3) == IEC_OK && iec_node_get_int(en, &ev) == IEC_OK && ev == 3, "enum as int");
    expect(iec_node_set_int(en, 128) != IEC_OK, "enum overflow");
  }
  iec_model_set_data_hook(m, on_data, NULL);
  g_data_changes = 0;
  expect(iec_node_set_bool(n, 1) == IEC_OK, "set bool");
  expect(g_data_changes == 1, "data hook");
  expect(iec_node_get_bool(n, &v) == IEC_OK && v == 1, "get bool");
  expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal",
                             (const uint8_t *)"\x83\x82\x00\x02\x01\x00", 6) != IEC_OK,
         "bool extra byte");
  expect(iec_node_substitute_bool(n, 1, 0, 0) == IEC_OK, "sub");
  expect(iec_node_get_bool(n, &v) == IEC_OK && v == 0, "sub value");
  {
    uint16_t sq = 1;
    expect(iec_node_sub_on(n) == 1, "sub on");
    expect(iec_node_sub_quality(n, &sq) == IEC_OK && sq == 0, "sub quality");
  }
  {
    uint8_t qb[16];
    size_t qn = 0;
    uint32_t qbits = 0;
    int i;
    expect(iec_node_substitute_bool(n, 1, 0, 0) == IEC_OK, "sub again");
    expect(iec_model_data_read(m, "DEMOLD0", "GGIO1$ST$Ind1$q", qb, sizeof(qb), &qn) == IEC_OK && qn >= 7, "sub q read");
    for (i = 0; i < 13; i++) {
      if (qb[5 + i / 8] & (uint8_t)(0x80 >> (i % 8))) qbits |= 1u << i;
    }
    expect((qbits & IEC_Q_SOURCE_SUBSTITUTED) != 0, "sub q source");
  }
  iec_node_substitute_bool(n, 0, 0, 0);
  expect(iec_node_sub_on(n) == 0, "sub off");
  n = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
  expect(n != NULL, "find float");
  expect(iec_node_set_float(n, 50.5f) == IEC_OK, "set float");
  expect(iec_node_get_float(n, &f) == IEC_OK && f > 50.0f && f < 51.0f, "get float");
  expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f",
                             (const uint8_t *)"\x87\x82\x00\x06\x08\x00\x00\x00\x00\x00", 10) != IEC_OK,
         "float extra byte");
  expect(iec_node_substitute_float(n, 1, 1.25f, 0) == IEC_OK, "sub float");
  expect(iec_node_get_float(n, &f) == IEC_OK && f > 1.2f && f < 1.3f, "sub float value");
  iec_node_substitute_float(n, 0, 0, 0);
  n = iec_model_find(m, "DEMOLD0/CSWI1.Pos.stVal");
  expect(n != NULL && iec_node_get_bitstr(n, &bits, &bl) == IEC_OK && bl == 2, "dbpos");
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.q");
  expect(n != NULL && iec_node_get_bitstr(n, &bits, &bl) == IEC_OK && bl == 13, "quality 13 bits");
  expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$ST$Ind1$q",
                             (const uint8_t *)"\x84\x82\x00\x03\x03\x00\x07", 7) != IEC_OK,
         "bitstr unused bits");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$RP$urcb01$IntgPd",
                             (const uint8_t *)"\x86\x82\x00\x05\x01\x00\x00\x00\x00", 9) != IEC_OK,
         "uint32 overflow");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$RP$urcb01$OptFlds",
                             (const uint8_t *)"\x84\x82\x00\x02\x00\xde", 6) != IEC_OK,
         "optflds 8 bits");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$RP$urcb01$OptFlds",
                             (const uint8_t *)"\x84\x82\x00\x03\x06\x80\x00", 7) != IEC_OK,
         "optflds reserved");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$RP$urcb01$TrgOps",
                             (const uint8_t *)"\x84\x82\x00\x02\x00\x16", 6) != IEC_OK,
         "trgops 8 bits");
  expect(iec_lcb_enable(m, 0, 0) == IEC_OK, "lcb stop opt width");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$LG$lcb$OptFlds",
                             (const uint8_t *)"\x84\x82\x00\x02\x04\x10", 6) != IEC_OK,
         "lcb opt 4 bits");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$LG$lcb$TrgOps",
                             (const uint8_t *)"\x84\x82\x00\x02\x00\x16", 6) != IEC_OK,
         "lcb trg 8 bits");
  expect(iec_lcb_enable(m, 0, 1) == IEC_OK, "lcb restore opt width");
  expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop opt width");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$MS$svcb$OptFlds",
                             (const uint8_t *)"\x84\x82\x00\x02\x04\x10", 6) != IEC_OK,
         "sv opt 4 bits");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$MS$svcb$OptFlds",
                             (const uint8_t *)"\x84\x82\x00\x02\x00\x80", 6) != IEC_OK,
         "sv opt reserved");
  expect(iec_sv_set_opt(m, 0, 0x01u) == IEC_ERR_ARG, "sv opt reserved local");
  expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv restore opt width");
  {
    uint16_t q = 0;
    expect(iec_node_set_qbit(n, IEC_Q_TEST, 1) == IEC_OK, "set test");
    expect(iec_node_get_quality(n, &q) == IEC_OK && (q & IEC_Q_TEST), "test bit");
    expect(iec_node_set_qbit(n, IEC_Q_TEST, 0) == IEC_OK, "clear test");
    expect(iec_node_get_quality(n, &q) == IEC_OK && (q & IEC_Q_TEST) == 0, "test off");
  }
  expect(iec_report_count(m) == 5, "5 report instances");
  for (i = 0; i < iec_report_count(m); i++) {
    const char *id = iec_report_id(m, i);
    expect(id && id[0], "rpt id");
    if (iec_report_buffered(m, i)) br++;
    else ur++;
    if (strstr(id, "urcb") || strstr(id, "brcb"))
      expect(strstr(id, "01") || strstr(id, "02"), "instance in rpt id");
    expect(strstr(id, iec_report_buffered(m, i) ? "$BR$" : "$RP$") != NULL, "default rpt id mms");
  }
  expect(br == 2 && ur == 3, "two brcb and three urcb");
  a = iec_report_id(m, 0);
  b = iec_report_id(m, 1);
  expect(a && b && strcmp(a, b) != 0, "rpt ids differ");
  {
    static const char two[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"IEDA\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<IED name=\"IEDB\"><AccessPoint name=\"G1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint><AccessPoint name=\"S2\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD2\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
        "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal></EnumType>"
        "</DataTypeTemplates></SCL>";
    char names[128], aps[64];
    IecModel *a1 = iec_model_create();
    IecModel *b1 = iec_model_create();
    IecModel *b2 = iec_model_create();
    expect(iec_scl_ied_names(two, strlen(two), names, sizeof(names)) == IEC_OK && strstr(names, "IEDA") &&
               strstr(names, "IEDB"),
           "scl ied names");
    expect(iec_scl_ap_names(two, strlen(two), "IEDB", aps, sizeof(aps)) == IEC_OK && strstr(aps, "G1") && strstr(aps, "S2"),
           "scl ap names");
    expect(iec_scl_ied_names_file(path, names, sizeof(names)) == IEC_OK && strstr(names, "DEMO") != NULL, "scl ied file");
    expect(iec_scl_ap_names_file(path, "DEMO", aps, sizeof(aps)) == IEC_OK && strstr(aps, "S1") != NULL, "scl ap file");
    expect(a1 && iec_model_load_memory(a1, two, strlen(two)) == IEC_OK && strcmp(iec_model_ied_name(a1), "IEDA") == 0,
           "load first ied");
    expect(b1 && iec_model_load_memory_ied(b1, two, strlen(two), "IEDB", NULL) == IEC_OK &&
               strcmp(iec_model_ied_name(b1), "IEDB") == 0 && strcmp(iec_model_ap_name(b1), "G1") == 0,
           "load iedb first ap");
    expect(b2 && iec_model_load_memory_ied(b2, two, strlen(two), "IEDB", "S2") == IEC_OK &&
               strcmp(iec_model_ap_name(b2), "S2") == 0 && iec_model_domain_count(b2) == 1,
           "load iedb s2");
    {
      IecModel *miss = iec_model_create();
      expect(miss && iec_model_load_memory_ied(miss, two, strlen(two), "NOPE", NULL) == IEC_ERR_PARSE, "missing ied");
      iec_model_destroy(miss);
    }
    {
      IecModel *em = iec_model_create();
      static const char enum_scl[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"E\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>on</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
          "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal><EnumVal ord=\"5\">off</EnumVal></EnumType>"
          "</DataTypeTemplates></SCL>";
      static const char enum_bad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"E\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>nope</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
          "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal></EnumType>"
          "</DataTypeTemplates></SCL>";
      IecNode *ev;
      int32_t iv = 0;
      expect(em && iec_model_load_memory(em, enum_scl, strlen(enum_scl)) == IEC_OK, "scl enum name");
      ev = em ? iec_model_find(em, "XLD0/LLN0.Mod.stVal") : NULL;
      expect(ev && iec_node_get_int(ev, &iv) == IEC_OK && iv == 1, "enum on is 1");
      {
        IecModel *bad = iec_model_create();
        static const char enum_notype[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"E\"/>"
            "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
            "</Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
            "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        expect(bad && iec_model_load_memory(bad, enum_bad, strlen(enum_bad)) == IEC_ERR_PARSE, "scl enum unknown");
        iec_model_destroy(bad);
        bad = iec_model_create();
        expect(bad && iec_model_load_memory(bad, enum_notype, strlen(enum_notype)) == IEC_ERR_PARSE, "scl enum no type");
        iec_model_destroy(bad);
      }
      iec_model_destroy(em);
    }
    {
      IecModel *bad = iec_model_create();
      static const char macbad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"M\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
          "<P type=\"MAC-Address\">not-a-mac</P><P type=\"APPID\">0001</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
          "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal></EnumType>"
          "</DataTypeTemplates></SCL>";
      static const char cbmiss[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"C\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<GSE ldInst=\"LD0\" cbName=\"nope\"><Address>"
          "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
          "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal></EnumType>"
          "</DataTypeTemplates></SCL>";
      expect(bad != NULL, "scl addr model");
      expect(bad && iec_model_load_memory(bad, macbad, strlen(macbad)) == IEC_ERR_PARSE, "scl bad mac");
      expect(bad && iec_model_load_memory(bad, cbmiss, strlen(cbmiss)) == IEC_ERR_PARSE, "scl gse cb miss");
      {
        static const char addrmiss[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"A\"/>"
            "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
            "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
            "<GSE ldInst=\"LD0\" cbName=\"gcb\"></GSE></ConnectedAP></SubNetwork></Communication>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
            "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal></EnumType>"
            "</DataTypeTemplates></SCL>";
        expect(bad && iec_model_load_memory(bad, addrmiss, strlen(addrmiss)) == IEC_ERR_PARSE, "scl gse no address");
      }
      iec_model_destroy(bad);
    }
    iec_model_destroy(a1);
    iec_model_destroy(b1);
    iec_model_destroy(b2);
  }
  iec_model_destroy(m);
}

