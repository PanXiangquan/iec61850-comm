/* test_main.c：SCL 触发、valKind 与控制块。 */
/* DA 的 dchg/qchg/dupd 决定报告是否入缓冲。缺省仍按叶子种类触发。 */
static void test_da_trg(void) {
  static const char off_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\">"
      "<FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/>"
      "<FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"q\" fc=\"ST\"/>"
      "</DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\">"
      "<TrgOps dchg=\"true\" qchg=\"true\" dupd=\"true\"/>"
      "<OptFields seqNum=\"true\" reasonCode=\"true\"/>"
      "<RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\">"
      "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" dchg=\"false\"/>"
      "<DA name=\"q\" fc=\"ST\" bType=\"Quality\" qchg=\"true\"/>"
      "<DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType></DataTypeTemplates></SCL>";
  static const char omit_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\">"
      "<TrgOps dchg=\"true\" qchg=\"true\"/>"
      "<OptFields seqNum=\"true\"/>"
      "<RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
      "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char dupd_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\">"
      "<TrgOps dchg=\"false\" qchg=\"false\" dupd=\"true\"/>"
      "<OptFields seqNum=\"true\"/>"
      "<RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\">"
      "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" dchg=\"false\" dupd=\"true\"/>"
      "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType></DataTypeTemplates></SCL>";
  static const char bad_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" dchg=\"maybe\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  IecNode *st;
  IecNode *q;
  expect(m && iec_model_load_memory(m, off_scl, strlen(off_scl)) == IEC_OK, "da trg load");
  st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
  q = m ? iec_model_find(m, "XLD0/LLN0.Mod.q") : NULL;
  expect(st && iec_node_set_bool(st, 1) == IEC_OK, "da dchg off write");
  expect(m && iec_report_buffered_count(m, 0) == 0, "da dchg off no report");
  expect(q && iec_node_set_quality(q, 1) == IEC_OK, "da qchg write");
  expect(m && iec_report_buffered_count(m, 0) >= 1, "da qchg report");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, omit_scl, strlen(omit_scl)) == IEC_OK, "da trg omit load");
  st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
  expect(st && iec_node_set_bool(st, 1) == IEC_OK, "da trg omit write");
  expect(m && iec_report_buffered_count(m, 0) >= 1, "da trg omit report");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, dupd_scl, strlen(dupd_scl)) == IEC_OK, "da dupd load");
  st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
  expect(st && iec_node_set_bool(st, 0) == IEC_OK, "da dupd same write");
  expect(m && iec_report_buffered_count(m, 0) >= 1, "da dupd report");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, bad_scl, strlen(bad_scl)) == IEC_ERR_PARSE, "da trg bad");
  iec_model_destroy(m);
}

/* valKind=RO 拒绝 SetDataValues；DAI 可以改回 Set；非法 valKind 装入失败。 */
static void test_valkind(void) {
  static const char ro_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"V\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"INC_T\"/></LNodeType>"
      "<DOType id=\"INC_T\" cdc=\"INC\">"
      "<DA name=\"stVal\" fc=\"ST\" bType=\"INT32\" valKind=\"RO\"/>"
      "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\" valKind=\"Conf\"/>"
      "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType></DataTypeTemplates></SCL>";
  static const char dai_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"V\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DOI name=\"Mod\"><DAI name=\"stVal\" valKind=\"Set\"/></DOI>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"INC_T\"/></LNodeType>"
      "<DOType id=\"INC_T\" cdc=\"INC\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT32\" valKind=\"RO\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char bad_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"V\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"INC_T\"/></LNodeType>"
      "<DOType id=\"INC_T\" cdc=\"INC\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT32\" valKind=\"Maybe\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  const uint8_t iv[] = {0x85, 0x01, 0x02};
  IecModel *m = iec_model_create();
  IecNode *st;
  expect(m && iec_model_load_memory(m, ro_scl, strlen(ro_scl)) == IEC_OK, "valkind load");
  st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
  expect(m && iec_model_data_write(m, "XLD0", "LLN0$ST$Mod$stVal", iv, sizeof(iv)) != IEC_OK, "valkind ro deny");
  expect(st && iec_node_set_int(st, 7) == IEC_OK, "valkind local write");
  expect(m && iec_model_data_write(m, "XLD0", "LLN0$CF$Mod$ctlModel", iv, sizeof(iv)) == IEC_OK, "valkind conf write");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, dai_scl, strlen(dai_scl)) == IEC_OK, "valkind dai load");
  expect(m && iec_model_data_write(m, "XLD0", "LLN0$ST$Mod$stVal", iv, sizeof(iv)) == IEC_OK, "valkind dai set");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, bad_scl, strlen(bad_scl)) == IEC_ERR_PARSE, "valkind bad");
  iec_model_destroy(m);
}

/* SCL 装入 GSE MinTime/MaxTime、ReportControl indexed、GSEControl fixedOffs。 */
static void test_scl_cb_opts(void) {
  static const char ok_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\" indexed=\"false\">"
      "<TrgOps dchg=\"true\"/><OptFields seqNum=\"true\"/><RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\" type=\"GOOSE\" fixedOffs=\"true\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
      "</Address>"
      "<MinTime unit=\"s\" multiplier=\"m\">4</MinTime>"
      "<MaxTime unit=\"s\" multiplier=\"m\">2000</MaxTime>"
      "</GSE></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char bad_time[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
      "</Address>"
      "<MinTime unit=\"s\" multiplier=\"m\">40</MinTime>"
      "<MaxTime unit=\"s\" multiplier=\"m\">10</MaxTime>"
      "</GSE></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char bad_idx[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\" indexed=\"false\">"
      "<TrgOps dchg=\"true\"/><OptFields seqNum=\"true\"/><RptEnabled max=\"2\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  IecGoCbInfo gi;
  char item[64];
  memset(&gi, 0, sizeof(gi));
  expect(m && iec_model_load_memory(m, ok_scl, strlen(ok_scl)) == IEC_OK, "scl cb opts load");
  expect(m && iec_goose_info(m, 0, &gi) == IEC_OK && gi.min_ms == 4 && gi.max_ms == 2000 && gi.fixed_offs == 1,
         "scl goose times");
  expect(m && iec_report_count(m) == 1 && iec_report_item(m, 0, item, sizeof(item)) == IEC_OK &&
             strcmp(item, "LLN0$BR$br") == 0,
         "scl rcb indexed false");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, bad_time, strlen(bad_time)) == IEC_ERR_PARSE, "scl goose min gt max");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, bad_idx, strlen(bad_idx)) == IEC_ERR_PARSE, "scl rcb indexed max");
  iec_model_destroy(m);
}

/* DA 必须带合法 fc；SettingControl resvTms 在选编辑组时生效。 */
static void test_scl_fc_sg(void) {
  static const char nofc[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"F\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badfc[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"F\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ZZ\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char sg_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"F\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<SettingControl numOfSGs=\"2\" actSG=\"1\" resvTms=\"30\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  expect(m && iec_model_load_memory(m, nofc, strlen(nofc)) == IEC_ERR_PARSE, "scl da no fc");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badfc, strlen(badfc)) == IEC_ERR_PARSE, "scl da bad fc");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, sg_scl, strlen(sg_scl)) == IEC_OK, "scl sg resv load");
  expect(m && iec_sg_select_edit(m, 1) == IEC_OK && iec_sg_resv_tms(m) >= 29, "scl sg resv tms");
  expect(m && iec_sg_select_edit(m, 0) == IEC_OK && iec_sg_resv_tms(m) == 0, "scl sg resv release");
  iec_model_destroy(m);
  m = iec_model_create();
  {
    static const char badresv[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"F\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<SettingControl numOfSGs=\"2\" actSG=\"1\" resvTms=\"4294968\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(m && iec_model_load_memory(m, badresv, strlen(badresv)) == IEC_ERR_PARSE, "scl sg resv range");
  }
  iec_model_destroy(m);
}

/* 控制块必须带 confRev；嵌套 SDO 的 ctlModel 也登记；DAI sAddr 装入。 */
static void test_scl_conf_sdo(void) {
  static const char noconf[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"N\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\">"
      "<TrgOps dchg=\"true\"/><OptFields seqNum=\"true\"/><RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char sdo_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"N\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DOI name=\"Mod\"><SDI name=\"sub\">"
      "<DAI name=\"ctlModel\"><Val>1</Val></DAI>"
      "<DAI name=\"stVal\" sAddr=\"io.1\"/>"
      "</SDI></DOI>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"PARENT_T\"/></LNodeType>"
      "<DOType id=\"PARENT_T\" cdc=\"SPC\"><SDO name=\"sub\" type=\"SPC_T\" fc=\"ST\"/><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "<DOType id=\"SPC_T\" cdc=\"SPC\">"
      "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
      "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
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
      "<DAType id=\"Originator\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  IecNode *st;
  IecCtlCmd cmd;
  expect(m && iec_model_load_memory(m, noconf, strlen(noconf)) == IEC_ERR_PARSE, "scl rcb no confrev");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, sdo_scl, strlen(sdo_scl)) == IEC_OK, "scl sdo load");
  st = m ? iec_model_find(m, "XLD0/LLN0.Mod.sub.stVal") : NULL;
  expect(st && strcmp(iec_node_saddr(st), "io.1") == 0, "scl saddr");
  {
    int cm = 0;
    expect(m && iec_control_model(m, "XLD0/LLN0.Mod.sub", &cm) == IEC_OK && cm == IEC_CTL_DIRECT_NORMAL,
           "scl sdo ctlModel");
  }
  memset(&cmd, 0, sizeof(cmd));
  cmd.service = IEC_CTL_OPERATE;
  cmd.bool_valid = 1;
  cmd.bool_value = 1;
  expect(m && iec_control_operate(m, "XLD0/LLN0.Mod.sub", &cmd, NULL) == IEC_OK, "scl sdo operate");
  {
    int bv = 0;
    expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 1, "sdo st after operate");
  }
  iec_model_destroy(m);
}

/* LN 要有 class/inst，数据集不能重名；SmvOpts 按 SCL 装入。 */
static void test_scl_ln_svopt(void) {
  static const char dupln[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"L\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\">"
      "<LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
      "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\"/>"
      "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\"/>"
      "</LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates>"
      "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Ind1\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char noinst[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"L\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
      "<LN lnClass=\"GGIO\" lnType=\"GGIO_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates>"
      "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Ind1\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char svopt[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"L\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
      "<SmvOpts refreshTime=\"false\" sampleSynchronized=\"true\" sampleRate=\"false\" dataSet=\"true\" sampleMode=\"false\"/>"
      "</SampledValueControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  IecSvCbInfo si;
  expect(m && iec_model_load_memory(m, dupln, strlen(dupln)) == IEC_ERR_PARSE, "scl dup ln");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, noinst, strlen(noinst)) == IEC_ERR_PARSE, "scl ln no inst");
  iec_model_destroy(m);
  m = iec_model_create();
  memset(&si, 0, sizeof(si));
  expect(m && iec_model_load_memory(m, svopt, strlen(svopt)) == IEC_OK, "scl smvopts load");
  expect(m && iec_sv_info(m, 0, &si) == IEC_OK && si.optflds == (IEC_SVOPT_SMPSYN | IEC_SVOPT_DATSET),
         "scl smvopts");
  iec_model_destroy(m);
  {
    static const char svempty[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"L\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts/>"
        "</SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char svsec[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"L\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts security=\"true\"/>"
        "</SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char svgmid[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"L\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts synchSourceId=\"true\" timestamp=\"true\"/>"
        "</SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char svfalse[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"L\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts sampleSynchronized=\"false\"/>"
        "</SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    memset(&si, 0, sizeof(si));
    expect(m && iec_model_load_memory(m, svempty, strlen(svempty)) == IEC_OK, "scl smvopts empty");
    expect(m && iec_sv_info(m, 0, &si) == IEC_OK && si.optflds == IEC_SVOPT_SMPSYN, "scl smvopts sync default");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, svsec, strlen(svsec)) == IEC_ERR_PARSE, "scl smvopts security");
    iec_model_destroy(m);
    m = iec_model_create();
    memset(&si, 0, sizeof(si));
    expect(m && iec_model_load_memory(m, svgmid, strlen(svgmid)) == IEC_OK, "scl smvopts gmid");
    expect(m && iec_sv_info(m, 0, &si) == IEC_OK &&
               si.optflds == (IEC_SVOPT_SMPSYN | IEC_SVOPT_REFRTM | IEC_SVOPT_GMID),
           "scl smvopts synchSourceId");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, svfalse, strlen(svfalse)) == IEC_ERR_PARSE, "scl smvopts sync false");
    iec_model_destroy(m);
  }
}

/* 类型 id、控制块名不能重复。 */
static void test_scl_dup_ids(void) {
  static const char dupid[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"D\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates>"
      "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char dupcb[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"D\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/><RptEnabled max=\"1\"/></ReportControl>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/><RptEnabled max=\"1\"/></ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  expect(m && iec_model_load_memory(m, dupid, strlen(dupid)) == IEC_ERR_PARSE, "scl dup dotype");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, dupcb, strlen(dupcb)) == IEC_ERR_PARSE, "scl dup rcb");
  iec_model_destroy(m);
  {
    static const char dupfcda[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"D\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\">"
        "<FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/>"
        "<FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/>"
        "</DataSet></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupfcda, strlen(dupfcda)) == IEC_ERR_PARSE, "scl dup fcda");
    iec_model_destroy(m);
  }
  {
    static const char dupmac[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"D\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
        "<GSEControl name=\"gcb2\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb2\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
        "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
        "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
        "</Address></GSE>"
        "<GSE ldInst=\"LD0\" cbName=\"gcb2\"><Address>"
        "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0002</P>"
        "</Address></GSE>"
        "</ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupmac, strlen(dupmac)) == IEC_ERR_PARSE, "scl dup dest mac");
    iec_model_destroy(m);
  }
}

/* Communication 的 IP、QinQ、非法布尔和同名 LDevice。 */
static void test_scl_comm(void) {
  static const char ok[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"false\" password=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"ur\" datSet=\"ds\" buffered=\"false\" confRev=\"1\">"
      "<TrgOps dchg=\"true\" gi=\"false\"/><OptFields seqNum=\"true\" bufOvfl=\"false\"/><RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<Address><P type=\"IP\">10.0.0.8</P><P type=\"IP-TCP-PORT\">8102</P></Address>"
      "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
      "<P type=\"VLAN-ID\">00A</P><P type=\"VLAN-OUTER\">064</P><P type=\"VLAN-PRIORITY\">4</P>"
      "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badip[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<Address><P type=\"IP\">10.0.0.999</P></Address>"
      "</ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char dupld[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badtrg[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"ur\" datSet=\"ds\" confRev=\"1\">"
      "<TrgOps dchg=\"yes\"/><OptFields/><RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  IecRcbInfo ri;
  char ip[16];
  uint16_t outer = 0;
  memset(&ri, 0, sizeof(ri));
  expect(m && iec_model_load_memory(m, ok, strlen(ok)) == IEC_OK, "scl comm load");
  expect(m && iec_model_ip(m, ip, sizeof(ip)) == IEC_OK && strcmp(ip, "10.0.0.8") == 0, "scl comm ip");
  expect(m && iec_model_mms_port(m) == 8102, "scl comm port");
  expect(m && (iec_model_auth(m) & IEC_AUTH_PASSWORD) != 0, "scl comm auth");
  expect(m && iec_goose_qinq(m, 0, &outer) == IEC_OK && outer == 0x64, "scl comm qinq");
  expect(m && iec_report_info(m, 0, &ri) == IEC_OK && ri.trgops == 0x02u && (ri.optflds & IEC_RPT_SEQ) &&
             (ri.optflds & IEC_RPT_BUFOVFL) == 0,
         "scl comm trg opt");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badip, strlen(badip)) == IEC_ERR_PARSE, "scl comm bad ip");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, dupld, strlen(dupld)) == IEC_ERR_PARSE, "scl dup ld");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badtrg, strlen(badtrg)) == IEC_ERR_PARSE, "scl bad trg");
  iec_model_destroy(m);
}

/* GSE/SV 必填属性、每个 LDevice 恰好一个 LN0、拒绝 R-GOOSE。 */
static void test_scl_cb_required(void) {
  static const char noapp[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"R\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char rgoose[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"R\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\">"
      "<Protocol mustUnderstand=\"true\">R-GOOSE</Protocol>"
      "</GSEControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char noln0[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"R\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN lnClass=\"GGIO\" inst=\"1\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char nosv[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"R\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" confRev=\"1\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  expect(m && iec_model_load_memory(m, noapp, strlen(noapp)) == IEC_ERR_PARSE, "scl gse no appID");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, rgoose, strlen(rgoose)) == IEC_ERR_PARSE, "scl r-goose");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, noln0, strlen(noln0)) == IEC_ERR_PARSE, "scl no ln0");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, nosv, strlen(nosv)) == IEC_ERR_PARSE, "scl sv no nofASDU");
  iec_model_destroy(m);
}

