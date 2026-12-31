/* test_main.c：SCL 索引、类型与报告缓冲。 */
/* FCDA ix/ldInst、DAI ix、IPv6、smpMod 枚举、LN0 约束。 */
static void test_scl_ix(void) {
  static const char ok[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"I\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\">"
      "<FCDA ldInst=\"LD1\" lnClass=\"GGIO\" lnInst=\"1\" doName=\"Arr\" daName=\"stVal\" fc=\"ST\" ix=\"1\"/>"
      "</DataSet>"
      "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" "
      "confRev=\"1\" smpMod=\"SmpPerSec\"><SmvOpts/></SampledValueControl>"
      "</LN0></LDevice>"
      "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
      "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\">"
      "<DOI name=\"Arr\"><DAI name=\"stVal\" ix=\"1\"><Val>true</Val></DAI></DOI>"
      "</LN></LDevice>"
      "</Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<Address>"
      "<P type=\"IPv6\">2001:0db8:0000:0000:0000:0000:0000:0001</P>"
      "<P type=\"IPv6-SUBNET\">/64</P>"
      "<P type=\"IPv6-GATEWAY\">2001:0db8:0000:0000:0000:0000:0000:00fe</P>"
      "</Address></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates>"
      "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Arr\" type=\"SPSA_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "<DOType id=\"SPSA_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" count=\"2\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char ln0inst[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"I\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"1\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char gse_ln[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"I\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
      "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"GGIO\" lnInst=\"1\" doName=\"Arr\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/GGIO1.gcb\"/>"
      "</LN></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates>"
      "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Arr\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char bad6[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"I\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<Address><P type=\"IPv6\">2001:db8::1</P></Address>"
      "</ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badmod[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"I\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" "
      "confRev=\"1\" smpMod=\"1\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m;
  IecNode *n;
  char v6[48], sub[8], gw[48];
  int b = 0;
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, ok, strlen(ok)) == IEC_OK, "scl ix ok");
  n = m ? iec_model_find(m, "XLD1/GGIO1.Arr.stVal(1)") : NULL;
  expect(n && iec_node_get_bool(n, &b) == IEC_OK && b == 1, "dai ix val");
  expect(m && iec_sv_smp_mod(m, 0) == 1, "smpMod SmpPerSec");
  expect(m && iec_model_ipv6(m, v6, sizeof(v6)) == IEC_OK && strstr(v6, "2001:0db8") &&
             iec_model_ipv6_subnet(m, sub, sizeof(sub)) == IEC_OK && strcmp(sub, "/64") == 0 &&
             iec_model_ipv6_gateway(m, gw, sizeof(gw)) == IEC_OK && strstr(gw, "00fe"),
         "scl ipv6");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, ln0inst, strlen(ln0inst)) == IEC_ERR_PARSE, "ln0 inst");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, gse_ln, strlen(gse_ln)) == IEC_ERR_PARSE, "gse on ln");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, bad6, strlen(bad6)) == IEC_ERR_PARSE, "ipv6 compressed");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badmod, strlen(badmod)) == IEC_ERR_PARSE, "smpMod numeric");
  iec_model_destroy(m);
}

/* LNodeType lnClass、DOType cdc、SDO 无 fc、SDO 数组。 */
static void test_scl_type(void) {
  static const char ok[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"PARENT_T\"/></LNodeType>"
      "<DOType id=\"PARENT_T\" cdc=\"WYE\"><SDO name=\"phsA\" type=\"CMV_T\" count=\"2\"/></DOType>"
      "<DOType id=\"CMV_T\" cdc=\"CMV\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"cVal\" fc=\"MX\" bType=\"FLOAT32\"/><DA name=\"q\" fc=\"MX\" bType=\"Quality\"/><DA name=\"t\" fc=\"MX\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badcls[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"GGIO_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"GGIO_T\" lnClass=\"GGIO\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char nocdc[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  expect(m && iec_model_load_memory(m, ok, strlen(ok)) == IEC_OK, "scl sdo array");
  expect(m && iec_model_find(m, "XLD0/LLN0.Mod.phsA(1).stVal") != NULL, "sdo count ix");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badcls, strlen(badcls)) == IEC_ERR_PARSE, "lntype lnClass");
  iec_model_destroy(m);
  m = iec_model_create();
  {
    static const char badlncls[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
        "<LN lnClass=\"LLN1\" inst=\"1\" lnType=\"GGIO_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"GGIO_T\" lnClass=\"LLN1\">"
        "<DO name=\"Ind1\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(m && iec_model_load_memory(m, badlncls, strlen(badlncls)) == IEC_ERR_PARSE, "lnClass LLN1");
  }
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, nocdc, strlen(nocdc)) == IEC_ERR_PARSE, "dotype no cdc");
  iec_model_destroy(m);
  {
    static const char named[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DOI name=\"Hst\"><DAI name=\"hstCnt\"><Val>3</Val></DAI></DOI>"
        "<DOI name=\"Wye\"><DAI name=\"nphs\"><Val>2</Val></DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Hst\" type=\"HST_T\"/><DO name=\"Wye\" type=\"WYE_T\"/></LNodeType>"
        "<DOType id=\"HST_T\" cdc=\"HST\">"
        "<DA name=\"hstCnt\" fc=\"CF\" bType=\"INT16U\"/>"
        "<DA name=\"hist\" fc=\"MX\" bType=\"FLOAT32\" count=\"hstCnt\"/>"
        "<DA name=\"stVal\" fc=\"ST\" bType=\"INT32\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<DOType id=\"WYE_T\" cdc=\"WYE\">"
        "<DA name=\"nphs\" fc=\"CF\" bType=\"INT16U\"/>"
        "<SDO name=\"phsA\" type=\"CMV_T\" count=\"nphs\"/>"
        "</DOType>"
        "<DOType id=\"CMV_T\" cdc=\"CMV\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"cVal\" fc=\"MX\" bType=\"FLOAT32\"/><DA name=\"q\" fc=\"MX\" bType=\"Quality\"/><DA name=\"t\" fc=\"MX\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badnm[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Hst\" type=\"HST_T\"/></LNodeType>"
        "<DOType id=\"HST_T\" cdc=\"HST\">"
        "<DA name=\"hist\" fc=\"MX\" bType=\"FLOAT32\" count=\"missing\"/>"
        "<DA name=\"stVal\" fc=\"ST\" bType=\"INT32\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, named, strlen(named)) == IEC_OK, "scl count name");
    expect(m && iec_model_find(m, "XLD0/LLN0.Hst.hist(2)") != NULL, "da count from dai");
    expect(m && iec_model_find(m, "XLD0/LLN0.Hst.hist(3)") == NULL, "da count cap");
    expect(m && iec_model_find(m, "XLD0/LLN0.Wye.phsA(1).stVal") != NULL, "sdo count from dai");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badnm, strlen(badnm)) == IEC_ERR_PARSE, "scl count name missing");
    iec_model_destroy(m);
  }
  {
    static const char tval[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
        "<Log name=\"Hist\"/>"
        "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"Hist\"/>"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<DOI name=\"SetI\"><DAI name=\"setVal\">"
        "<Val sGroup=\"1\">7</Val><Val sGroup=\"2\">9</Val>"
        "</DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"SetI\" type=\"ING_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"><Val>true</Val></DA><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<DOType id=\"ING_T\" cdc=\"ING\"><DA name=\"setVal\" fc=\"SG\" bType=\"INT32\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char duplog[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Log name=\"A\"/><Log name=\"A\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    IecNode *st, *sg;
    int bv = 0, iv = 0;
    char logs[64];
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, tval, strlen(tval)) == IEC_OK, "scl template val");
    st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
    expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 1, "template val true");
    sg = m ? iec_model_find(m, "XLD0/LLN0.SetI.setVal") : NULL;
    expect(sg && iec_node_get_int(sg, &iv) == IEC_OK && iv == 7, "sgroup 1");
    expect(m && iec_log_names(m, logs, sizeof(logs)) == IEC_OK && strstr(logs, "Hist") != NULL, "scl log element");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, duplog, strlen(duplog)) == IEC_ERR_PARSE, "scl dup log");
    iec_model_destroy(m);
  }
}

/* 其余预定义 CDC、Ed2.2 夹具和缺相 WYE 负向装载。 */
static void test_cdc_files(const char *path) {
  char p[512];
  IecModel *m;
  static const char wye_ok[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"A\" type=\"WYE_T\"/></LNodeType>"
      "<DOType id=\"WYE_T\" cdc=\"WYE\"><SDO name=\"phsA\" type=\"CMV_T\"/></DOType>"
      "<DOType id=\"CMV_T\" cdc=\"CMV\"><DA name=\"cVal\" fc=\"MX\" bType=\"FLOAT32\"/>"
      "<DA name=\"q\" fc=\"MX\" bType=\"Quality\"/><DA name=\"t\" fc=\"MX\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char cts_bad[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"SpcTrk\" type=\"CTS_T\"/></LNodeType>"
      "<DOType id=\"CTS_T\" cdc=\"CTS\"><DA name=\"objRef\" fc=\"SR\" bType=\"VisString129\"/>"
      "<DA name=\"serviceType\" fc=\"SR\" bType=\"INT32\"/><DA name=\"errorCode\" fc=\"SR\" bType=\"INT32\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char stg_bad[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"SetS\" type=\"STG_T\"/></LNodeType>"
      "<DOType id=\"STG_T\" cdc=\"STG\"><DA name=\"q\" fc=\"SP\" bType=\"Quality\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char csd_bad[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Crv\" type=\"CSD_T\"/></LNodeType>"
      "<DOType id=\"CSD_T\" cdc=\"CSD\"><DA name=\"xUnits\" fc=\"CF\" bType=\"INT32\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, wye_ok, strlen(wye_ok)) == IEC_OK, "cdc wye one phase");
  expect(m && iec_model_find(m, "XLD0/LLN0.A.phsA.cVal") != NULL, "cdc wye phsA");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, cts_bad, strlen(cts_bad)) == IEC_ERR_PARSE, "cdc cts missing t");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, stg_bad, strlen(stg_bad)) == IEC_ERR_PARSE, "cdc stg missing setVal");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, csd_bad, strlen(csd_bad)) == IEC_ERR_PARSE, "cdc csd missing crvPts");
  iec_model_destroy(m);
  if (!path || sib_path(path, "cdc.icd", p, sizeof(p)) != 0) return;
  m = iec_model_create();
  expect(m && iec_model_load_file(m, p) == IEC_OK, "load cdc.icd");
  expect(m && iec_model_find(m, "CDCLD0/MMXU1.A.phsA.cVal.mag.f") != NULL, "cdc.icd wye");
  expect(m && iec_model_find(m, "CDCLD0/MMXU1.SpcTrk.t") != NULL, "cdc.icd cts");
  iec_model_destroy(m);
  if (sib_path(path, "bad_wye.icd", p, sizeof(p)) != 0) return;
  m = iec_model_create();
  expect(m && iec_model_load_file(m, p) == IEC_ERR_PARSE, "load bad_wye.icd");
  iec_model_destroy(m);
  if (sib_path(path, "ed22.icd", p, sizeof(p)) != 0) return;
  m = iec_model_create();
  expect(m && iec_model_load_file(m, p) == IEC_OK, "load ed22.icd");
  expect(m && iec_model_scl_edition(m) == IEC_EDITION_2_2, "ed22 scl edition");
  expect(m && iec_model_find(m, "ED22LD0/LLN0.Mod.stVal") != NULL, "ed22 uuid icd");
  iec_model_destroy(m);
}

/* BRCB 停用时仍缓冲，URCB 不停用则不缓冲，总召唤只占一条。 */
static void test_report_buffer(const char *path) {
  IecModel *m = NULL;
  IecNode *n;
  int i, br = -1, ur = -1;
  uint8_t buf[1024];
  size_t len = 0;
  if (load(path, &m) != IEC_OK) return;
  for (i = 0; i < iec_report_count(m); i++) {
    if (iec_report_buffered(m, i) && br < 0) br = i;
    if (!iec_report_buffered(m, i) && ur < 0) ur = i;
  }
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  iec_node_set_bool(n, 1);
  expect(iec_report_buffered_count(m, br) >= 1, "brcb keeps history while disabled");
  expect(iec_report_buffered_count(m, ur) == 0, "urcb does not buffer while disabled");
  expect(iec_report_gi(m, br) != IEC_OK, "gi disabled");
  expect(iec_report_enable(m, br, 1, 1) == IEC_OK, "enable");
  {
    int before = iec_report_buffered_count(m, br);
    expect(iec_report_gi(m, br) == IEC_OK, "gi");
    expect(iec_report_buffered_count(m, br) == before + 1, "gi is one report");
  }
  {
    char item[80], giitem[96];
    const uint8_t gfalse[] = {0x83, 0x01, 0x00};
    const uint8_t gtrue[] = {0x83, 0x01, 0x01};
    const uint8_t gbad[] = {0x85, 0x01, 0x01};
    int before;
    expect(iec_report_item(m, br, item, sizeof(item)) == IEC_OK, "gi item");
    snprintf(giitem, sizeof(giitem), "%s$GI", item);
    before = iec_report_buffered_count(m, br);
    expect(iec_model_data_write(m, "DEMOLD0", giitem, gfalse, sizeof(gfalse)) == IEC_OK, "gi write false");
    expect(iec_report_buffered_count(m, br) == before, "gi false keeps");
    expect(iec_model_data_write(m, "DEMOLD0", giitem, gbad, sizeof(gbad)) != IEC_OK, "gi write type");
    expect(iec_model_data_write(m, "DEMOLD0", giitem, gtrue, sizeof(gtrue)) == IEC_OK, "gi write true");
    expect(iec_report_buffered_count(m, br) == before + 1, "gi true one report");
  }
  expect(iec_report_encode(m, br, buf, sizeof(buf), &len) == IEC_OK, "encode");
  expect(len > 10, "report pdu");
  expect(memmem_id(buf, len, iec_report_id(m, br)), "pdu contains rpt id");
  {
    IecRptPdu rp;
    uint8_t mms[1200];
    size_t mn = 0, dn = 0;
    uint8_t data[256];
    expect(iec_report_parse(buf, len, &rp, data, sizeof(data), &dn) == IEC_OK, "parse report");
    {
      uint8_t extra[1026];
      memcpy(extra, buf, len);
      extra[len] = 0x00;
      expect(iec_report_parse(extra, len + 1, &rp, data, sizeof(data), &dn) == IEC_ERR_PARSE, "report leftover");
    }
    {
      uint8_t bad[1024];
      size_t i;
      memcpy(bad, buf, len);
      for (i = 0; i + 2 < len; i++) {
        if (bad[i] == 0x84 && bad[i + 1] >= 1) {
          bad[i + 2] = 0x08; /* unused bits 不能大于 7 */
          break;
        }
      }
      expect(i + 2 < len && iec_report_parse(bad, len, &rp, data, sizeof(data), &dn) == IEC_ERR_PARSE,
             "report unused bits");
    }
    {
      uint8_t bad[1024];
      size_t i;
      expect(iec_report_parse(buf, len, &rp, data, sizeof(data), &dn) == IEC_OK, "parse report again");
      memcpy(bad, buf, len);
      for (i = 0; dn && i + dn <= len; i++) {
        if (memcmp(bad + i, data, dn) == 0) {
          bad[i] = 0x81; /* 成员必须是 MMS Data */
          break;
        }
      }
      expect(dn > 0 && i + dn <= len && iec_report_parse(bad, len, &rp, data, sizeof(data), &dn) == IEC_ERR_PARSE,
             "report member data tag");
    }
    expect(iec_report_parse(buf, len, &rp, data, sizeof(data), &dn) == IEC_OK, "parse report after member tag");
    expect(strcmp(rp.rpt_id, iec_report_id(m, br)) == 0, "parsed rpt id");
    expect(rp.optflds & IEC_RPT_SEQ, "parsed seq opt");
    if (rp.optflds & IEC_RPT_DATASET)
      expect(strcmp(rp.datset, "DEMOLD0/LLN0$dsMeas") == 0, "parsed report datset mms");
    {
      uint8_t inclb[16];
      uint8_t rsn[64];
      int nb = 0, nm = 0;
      expect(iec_report_inclusion(buf, len, inclb, sizeof(inclb), &nb) == IEC_OK && nb == rp.nmem, "report inclusion");
      expect(iec_report_reason(buf, len, rsn, sizeof(rsn), &nm) == IEC_OK && nm == rp.nmem, "report reason");
    }
    expect(iec_report_encode_mms(m, br, mms, sizeof(mms), &mn) == IEC_OK || mn == 0, "mms maybe empty after pop");
    (void)mn;
  }
  {
    IecRcbInfo ri;
    uint32_t old_opt;
    uint8_t rbuf[1024];
    size_t rlen = 0;
    const char *r0 = "DEMOLD0/GGIO1$ST$Ind1$stVal";
    const char *r1 = "DEMOLD0/GGIO1$MX$AnIn1$mag$f";
    expect(iec_report_enabled(m, ur) == 0, "urcb idle for dataref");
    expect(iec_report_info(m, ur, &ri) == IEC_OK, "urcb info for dataref");
    old_opt = ri.optflds;
    expect(iec_report_set_optflds(m, ur, old_opt | IEC_RPT_DATAREF) == IEC_OK, "urcb dataref opt");
    expect(iec_report_enable(m, ur, 1, 1) == IEC_OK, "enable urcb dataref");
    expect(iec_report_gi(m, ur) == IEC_OK, "gi dataref");
    expect(iec_report_encode(m, ur, rbuf, sizeof(rbuf), &rlen) == IEC_OK, "encode dataref");
    expect(find_pat(rbuf, rlen, (const uint8_t *)r0, strlen(r0)), "report dataRef mms");
    expect(find_pat(rbuf, rlen, (const uint8_t *)r1, strlen(r1)), "report dataRef mx mms");
    expect(!find_pat(rbuf, rlen, (const uint8_t *)"DEMOLD0/GGIO1.Ind1.stVal", 24), "report dataRef not dotted");
    {
      IecRptPdu rp;
      uint8_t data[256];
      size_t dn = 0;
      expect(iec_report_parse(rbuf, rlen, &rp, data, sizeof(data), &dn) == IEC_OK && (rp.optflds & IEC_RPT_DATAREF),
             "parse dataref");
    }
    expect(iec_report_enable(m, ur, 0, 1) == IEC_OK, "disable urcb dataref");
    expect(iec_report_set_optflds(m, ur, old_opt) == IEC_OK, "restore urcb opt");
  }
  check_brcb_pdu(buf, len);
  expect(iec_report_enable(m, ur, 1, 1) == IEC_OK, "enable urcb");
  iec_node_set_bool(n, 0);
  expect(iec_report_encode(m, ur, buf, sizeof(buf), &len) == IEC_OK, "urcb first");
  {
    const uint8_t offv[] = {0x83, 0x82, 0x00, 0x01, 0x00};
    const uint8_t onv[] = {0x83, 0x82, 0x00, 0x01, 0x01};
    expect(find_pat(buf, len, offv, sizeof(offv)), "urcb value 0");
    iec_node_set_bool(n, 1);
    expect(iec_report_encode(m, ur, buf, sizeof(buf), &len) == IEC_OK, "urcb second");
    expect(find_pat(buf, len, onv, sizeof(onv)), "urcb value 1");
    expect(!find_pat(buf, len, offv, sizeof(offv)), "old value not kept");
  }
  iec_model_destroy(m);
}

static int g_frames;
static uint8_t *g_frame;
static size_t g_fcap;
static size_t g_flen;

/* 测试用关联回调。 */
static void on_assoc(void *user, uint32_t client_id, int connected) {
  (void)user;
  (void)client_id;
  if (connected) g_assoc++;
}

/* 应用侧同期：Check 位置位则拒绝。通讯栈本身不判同期。 */
static int on_ctl_synchro(void *user, const IecCtlCmd *cmd, int *add_cause) {
  (void)user;
  if (cmd && cmd->check_valid && (cmd->check_bits & IEC_CHK_SYNCHRO)) {
    if (add_cause) *add_cause = IEC_CAUSE_BLOCKED_BY_SYNCHROCHECK;
    return -1;
  }
  return 0;
}

/* 测试用的 GOOSE 和采样值接收钩子。 */
static void on_frame(void *user, const uint8_t *frame, size_t len) {
  (void)user;
  g_frames++;
  if (len > g_fcap) {
    uint8_t *p = (uint8_t *)realloc(g_frame, len);
    if (!p) return;
    g_frame = p;
    g_fcap = len;
  }
  if (g_frame && len) {
    memcpy(g_frame, frame, len);
    g_flen = len;
  }
}

/* 从 GOOSE 帧里去掉一个顶层 APDU 标签，并回填 9-2 长度和 PDU 长度。 */
static int goose_strip_tag(uint8_t *frame, size_t *len, uint8_t drop) {
  size_t i, et = 0, apdu, pdu_len, body, off;
  uint16_t elen;
  if (!frame || !len) return -1;
  for (i = 0; i + 1 < *len; i++) {
    if (frame[i] == 0x88 && frame[i + 1] == 0xB8) {
      et = i;
      break;
    }
  }
  if (!et || et + 10 > *len) return -1;
  elen = (uint16_t)((frame[et + 4] << 8) | frame[et + 5]);
  apdu = et + 10;
  if (apdu + 4 > *len || frame[apdu] != 0x61 || frame[apdu + 1] != 0x82) return -1;
  pdu_len = ((size_t)frame[apdu + 2] << 8) | frame[apdu + 3];
  body = apdu + 4;
  off = body;
  while (off + 2 <= body + pdu_len && off + 2 <= *len) {
    uint8_t tag = frame[off];
    size_t ln, hdr, tlv;
    if (frame[off + 1] == 0x82) {
      if (off + 4 > *len) return -1;
      ln = ((size_t)frame[off + 2] << 8) | frame[off + 3];
      hdr = 4;
    } else if (frame[off + 1] < 0x80) {
      ln = frame[off + 1];
      hdr = 2;
    } else
      return -1;
    tlv = hdr + ln;
    if (off + tlv > *len) return -1;
    if (tag == drop) {
      memmove(frame + off, frame + off + tlv, *len - off - tlv);
      *len -= tlv;
      pdu_len -= tlv;
      frame[apdu + 2] = (uint8_t)(pdu_len >> 8);
      frame[apdu + 3] = (uint8_t)pdu_len;
      elen = (uint16_t)(elen - tlv);
      frame[et + 4] = (uint8_t)(elen >> 8);
      frame[et + 5] = (uint8_t)elen;
      return 0;
    }
    off += tlv;
  }
  return -1;
}

