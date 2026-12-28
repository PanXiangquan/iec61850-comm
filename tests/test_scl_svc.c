/* test_main.c：SCL Services 测试。 */

/* Services / PhysConn / ClientLN / IEDName / 必填 logName。 */
static void test_scl_svc(const char *path) {
  static const char ok[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><Services><GOOSE max=\"1\"/><ConfReportControl max=\"1\"/><FileHandling/>"
      "<DynDataSet max=\"4\" maxAttributes=\"8\"/></Services>"
      "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\">"
      "<TrgOps dchg=\"true\"/><OptFields seqNum=\"true\"/>"
      "<RptEnabled max=\"1\"><ClientLN iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/></RptEnabled>"
      "</ReportControl>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\">"
      "<IEDName>SUB1</IEDName><IEDName apRef=\"S1\">SUB2</IEDName>"
      "</GSEControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<Address><P type=\"IP\">10.0.0.1</P></Address>"
      "<PhysConn type=\"Connection\"><P type=\"Type\">FOC</P><P type=\"Plug\">ST</P>"
      "<P type=\"Cable\">FO</P><P type=\"Port\">1</P><P type=\"EVendor\">x</P></PhysConn>"
      "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
      "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char nosvcgse[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><Services><FileHandling/></Services>"
      "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badphys[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<PhysConn type=\"Connection\"><P type=\"Port\">1</P><P type=\"Port\">2</P></PhysConn>"
      "</ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badcli[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\">"
      "<TrgOps dchg=\"true\"/><OptFields seqNum=\"true\"/>"
      "<RptEnabled max=\"1\"><ClientLN iedName=\"CLI\" lnClass=\"IHMI\" lnInst=\"1\"/></RptEnabled>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char dupidn[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><Services><GOOSE max=\"1\"/></Services>"
      "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\">"
      "<IEDName>SUB1</IEDName><IEDName>SUB1</IEDName>"
      "</GSEControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char gseapp[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">4001</P>"
      "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char svapp[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
      "<SmvOpts sampleRate=\"true\"/>"
      "</SampledValueControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<SMV ldInst=\"LD0\" cbName=\"svcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-04-00-01</P><P type=\"APPID\">1001</P>"
      "</Address></SMV></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char nolog[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<LogControl name=\"lcb\" datSet=\"ds\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char duplexg[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
      "<SettingControl numOfSGs=\"3\" actSG=\"1\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = NULL;
  char type[16], plug[32], cable[64], port[32], buf[256];
  uint32_t svc;
  if (load(path, &m) == IEC_OK) {
    expect(iec_model_services(m) == IEC_SVC_ALL, "demo services all");
    expect(iec_model_physconn(m, type, sizeof(type), plug, sizeof(plug), cable, sizeof(cable), port, sizeof(port)) ==
               IEC_OK &&
               type[0] == 0,
           "demo phys empty");
    expect(iec_report_count(m) > 0 && iec_report_clients(m, 0, buf, sizeof(buf)) == IEC_OK && buf[0] == 0,
           "demo clients empty");
    iec_model_destroy(m);
    m = NULL;
  }
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, ok, strlen(ok)) == IEC_OK, "scl svc ok");
  svc = m ? iec_model_services(m) : 0;
  expect(svc == (IEC_SVC_GOOSE | IEC_SVC_REPORT | IEC_SVC_FILE | IEC_SVC_DYNSET), "scl svc bits");
  expect(m && iec_model_physconn(m, type, sizeof(type), plug, sizeof(plug), cable, sizeof(cable), port, sizeof(port)) ==
                  IEC_OK &&
              strcmp(type, "Connection") == 0 && strcmp(plug, "ST") == 0 && strcmp(cable, "FO") == 0 &&
              strcmp(port, "1") == 0,
         "scl phys");
  expect(m && iec_report_clients(m, 0, buf, sizeof(buf)) == IEC_OK && strcmp(buf, "CLI/LD0/IHMI1") == 0, "scl clientln");
  expect(m && iec_report_client_count(m, 0) == 1 && iec_report_client_at(m, 0, 0, buf, sizeof(buf)) == IEC_OK &&
             strcmp(buf, "CLI/LD0/IHMI1") == 0,
         "scl client at");
  expect(m && iec_goose_ied_names(m, 0, buf, sizeof(buf)) == IEC_OK && strstr(buf, "SUB1") && strstr(buf, "SUB2"),
         "scl iedname");
  expect(m && iec_goose_sub_count(m, 0) == 2 && iec_goose_sub_at(m, 0, 1, buf, sizeof(buf)) == IEC_OK &&
             strcmp(buf, "SUB2") == 0,
         "scl goose sub at");
  expect(m && iec_goose_enable(m, 0, 1) == IEC_OK, "goose svc on");
  expect(m && iec_report_enable(m, 0, 1, 1) == IEC_OK, "report svc on");
  expect(m && iec_sg_select_active(m, 1) == IEC_ERR_STATE, "sg svc off");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, nosvcgse, strlen(nosvcgse)) == IEC_ERR_PARSE, "scl gse without GOOSE");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badphys, strlen(badphys)) == IEC_ERR_PARSE, "scl phys dup port");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badcli, strlen(badcli)) == IEC_ERR_PARSE, "scl clientln no ldInst");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, nolog, strlen(nolog)) == IEC_ERR_PARSE, "scl lcb no logName");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, duplexg, strlen(duplexg)) == IEC_ERR_PARSE, "scl dup setting");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, dupidn, strlen(dupidn)) == IEC_ERR_PARSE, "scl dup IEDName");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, gseapp, strlen(gseapp)) == IEC_ERR_PARSE, "scl goose appid range");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, svapp, strlen(svapp)) == IEC_ERR_PARSE, "scl sv appid range");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_services(m) == IEC_SVC_ALL, "empty model services");
  expect(m && iec_model_conf_ds_max(m) == 0xffffffffu && iec_model_dyn_ds_max(m) == 0xffffffffu, "empty ds caps");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, ok, strlen(ok)) == IEC_OK, "scl svc reload");
  expect(m && iec_model_dyn_ds_max(m) == 4 && iec_model_dyn_ds_attr(m) == 8, "dyn ds caps");
  expect(m && iec_model_conf_ds_max(m) == 0xffffffffu, "conf ds undeclared");
  {
    const char *mems[] = {"LLN0$ST$Mod$stVal"};
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d1", mems, 1) == IEC_OK, "dyn ds 1");
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d2", mems, 1) == IEC_OK, "dyn ds 2");
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d3", mems, 1) == IEC_OK, "dyn ds 3");
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d4", mems, 1) == IEC_OK, "dyn ds 4");
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d5", mems, 1) == IEC_ERR_STATE, "dyn ds over max");
    expect(m && iec_model_dataset_delete(m, "XLD0", "LLN0$d4") == IEC_OK, "dyn ds del");
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d5", mems, 1) == IEC_OK, "dyn ds reuse");
  }
  iec_model_destroy(m);
  {
    static const char nomax[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GOOSE/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dsmax[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfDataSet max=\"1\" maxAttributes=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds1\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<DataSet name=\"ds2\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char rptmax[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br1\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "<ReportControl name=\"br2\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char svied[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SMVsc max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<IEDName>SUBA</IEDName><IEDName>SUBB</IEDName>"
        "<SmvOpts/>"
        "</SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nomax, strlen(nomax)) == IEC_ERR_PARSE, "scl goose no max");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dsmax, strlen(dsmax)) == IEC_ERR_PARSE, "scl conf dataset over max");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, rptmax, strlen(rptmax)) == IEC_ERR_PARSE, "scl report over max");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, svied, strlen(svied)) == IEC_OK, "scl sv iedname");
    expect(m && iec_sv_sub_count(m, 0) == 2 && iec_sv_sub_at(m, 0, 1, buf, sizeof(buf)) == IEC_OK &&
               strcmp(buf, "SUBB") == 0,
           "sv sub at");
    iec_model_destroy(m);
  }
  {
    static const char setok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/><ReportSettings rptID=\"Dyn\" datSet=\"Conf\" "
        "optFields=\"Fix\" bufTime=\"Dyn\" trgOps=\"Conf\" intgPd=\"Fix\" resvTms=\"true\" owner=\"true\"/>"
        "<ConfLogControl max=\"1\"/><LogSettings logEna=\"Conf\" datSet=\"Dyn\" trgOps=\"Fix\" intgPd=\"Conf\"/>"
        "<GOOSE max=\"1\"/><GSESettings appID=\"Dyn\" datSet=\"Conf\" dataLabel=\"Fix\"/>"
        "<SMVsc max=\"1\"/><SMVSettings svID=\"Dyn\" datSet=\"Conf\" optFields=\"Fix\" smpRate=\"Dyn\" nofASDU=\"Conf\">"
        "<SmpRate>80</SmpRate></SMVSettings></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts/></SampledValueControl>"
        "<Log name=\"LLN0\"/>"
        "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char setbad[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/><ReportSettings rptID=\"Bad\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char setdyn[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/><ReportSettings cbName=\"Dyn\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char fixmax[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"2\"/><ReportSettings optFields=\"Fix\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_cb_setting(m, IEC_CBSET_RPT_DS) == -1, "empty cb setting");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, setok, strlen(setok)) == IEC_OK, "scl settings ok");
    expect(m && iec_model_cb_setting(m, IEC_CBSET_RPT_ID) == IEC_CBSET_DYN &&
               iec_model_cb_setting(m, IEC_CBSET_RPT_DS) == IEC_CBSET_CONF &&
               iec_model_cb_setting(m, IEC_CBSET_RPT_OPT) == IEC_CBSET_FIX &&
               iec_model_cb_setting(m, IEC_CBSET_LOG_ENA) == IEC_CBSET_CONF &&
               iec_model_cb_setting(m, IEC_CBSET_GO_ID) == IEC_CBSET_DYN &&
               iec_model_cb_setting(m, IEC_CBSET_SV_ASDU) == IEC_CBSET_CONF,
           "scl settings kinds");
    expect(m && iec_goose_enable(m, 0, 0) == IEC_OK && iec_sv_enable(m, 0, 0) == IEC_OK &&
               iec_lcb_enable(m, 0, 0) == IEC_OK,
           "settings cb off");
    expect(m && iec_report_set_optflds(m, 0, IEC_RPT_SEQ) == IEC_ERR_STATE, "rpt opt fix");
    expect(m && iec_report_set_intgpd(m, 0, 1000) == IEC_ERR_STATE, "rpt intg fix");
    expect(m && iec_report_set_rptid(m, 0, "ridDyn") == IEC_OK, "rpt id dyn");
    expect(m && iec_report_set_datset(m, 0, "ds") == IEC_OK, "rpt ds conf");
    expect(m && iec_lcb_set_trgops(m, 0, 0x02) == IEC_ERR_STATE, "lcb trg fix");
    expect(m && iec_lcb_set_datset(m, 0, "ds") == IEC_OK, "lcb ds dyn");
    expect(m && iec_goose_set_id(m, 0, "gidDyn") == IEC_OK, "goose id dyn");
    expect(m && iec_goose_set_datset(m, 0, "ds") == IEC_OK, "goose ds conf");
    expect(m && iec_sv_set_opt(m, 0, 0) == IEC_ERR_STATE, "sv opt fix");
    expect(m && iec_sv_set_id(m, 0, "sidDyn") == IEC_OK, "sv id dyn");
    expect(m && iec_sv_set_datset(m, 0, "ds") == IEC_OK, "sv ds conf");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, setbad, strlen(setbad)) == IEC_ERR_PARSE, "scl settings bad enum");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, fixmax, strlen(fixmax)) == IEC_ERR_PARSE, "scl settings fix max mismatch");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, setdyn, strlen(setdyn)) == IEC_ERR_PARSE, "scl cbName dyn");
    iec_model_destroy(m);
    {
      static const char logfix[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetCBValues/><ConfLogControl max=\"1\"/><LogSettings logEna=\"Fix\"/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<Log name=\"LLN0\"/>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, logfix, strlen(logfix)) == IEC_OK, "scl logEna fix");
      expect(m && iec_lcb_enabled(m, 0) == 1, "logEna fix on");
      expect(m && iec_lcb_enable(m, 0, 0) == IEC_ERR_STATE, "logEna fix lock");
      expect(m && iec_lcb_enabled(m, 0) == 1, "logEna fix keep");
      iec_model_destroy(m);
    }
  }
  {
    static const char capok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"64\"><ConfDataSet max=\"2\" modify=\"false\"/>"
        "<ConfReportControl max=\"3\"/><ConfLogControl max=\"1\"/><GOOSE max=\"1\"/><SMVsc max=\"1\"/>"
        "<ConfLNs fixPrefix=\"true\" fixLnInst=\"true\"/>"
        "<SMVSettings samplesPerSec=\"true\" pdcTimeStamp=\"true\" synchSrcId=\"true\">"
        "<SmpRate>80</SmpRate><SamplesPerSec>4000</SamplesPerSec></SMVSettings></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts synchSourceId=\"true\"/></SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badsps[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SMVsc max=\"1\"/><SMVSettings>"
        "<SamplesPerSec>4000</SamplesPerSec></SMVSettings></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badgmid[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SMVsc max=\"1\"/><SMVSettings><SmpRate>80</SmpRate></SMVSettings></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts synchSourceId=\"true\"/></SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    uint32_t rate = 0;
    int kind = -1;
    m = iec_model_create();
    expect(m && iec_model_name_length(m) == 0 && iec_model_sv_rate_count(m) == 0, "empty svc caps");
    expect(m && iec_model_conf_ds_modify(m) == 0, "empty modify");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, capok, strlen(capok)) == IEC_OK, "scl svc caps");
    expect(m && iec_model_name_length(m) == 64 && iec_model_conf_ds_modify(m) == 0, "nameLength modify");
    {
      const char *one[] = {"LLN0$ST$Mod$stVal"};
      expect(m && iec_sv_enable(m, 0, 0) == IEC_OK, "sv off modify false");
      expect(m && iec_model_dataset_modify(m, "XLD0", "LLN0$ds", one, 1) == IEC_ERR_STATE, "ds modify false");
    }
    expect(m && iec_model_rpt_max(m) == 3 && iec_model_log_max(m) == 1 && iec_model_goose_max(m) == 1 &&
               iec_model_sv_max(m) == 1,
           "cb max");
    expect(m && iec_model_conf_ln_fix_prefix(m) && iec_model_conf_ln_fix_inst(m), "ConfLNs");
    expect(m && iec_model_sv_samples_per_sec(m) && iec_model_sv_pdc_timestamp(m) && iec_model_sv_synch_src_id(m),
           "SMVSettings flags");
    expect(m && iec_model_sv_rate_count(m) == 2 && iec_model_sv_rate_at(m, 0, &rate, &kind) == IEC_OK && rate == 80 &&
               kind == 0,
           "sv rate 0");
    expect(m && iec_model_sv_rate_at(m, 1, &rate, &kind) == IEC_OK && rate == 4000 && kind == 1, "sv rate 1");
    iec_model_destroy(m);
    {
      static const char nods[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetDirectory/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      const char *one[] = {"LLN0$ST$Mod$stVal"};
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, nods, strlen(nods)) == IEC_OK, "scl no ConfDataSet");
      expect(m && iec_model_conf_ds_modify(m) == 0, "no ConfDataSet modify");
      expect(m && iec_model_dataset_modify(m, "XLD0", "LLN0$ds", one, 1) == IEC_ERR_STATE, "ds modify no ConfDataSet");
      {
        char nbuf[256], kbuf[32], tbuf[128];
        uint8_t rbuf[64];
        size_t rn = 0;
        expect(m && iec_model_names(m, "XLD0", IEC_NAME_VAR, nbuf, sizeof(nbuf)) == IEC_OK, "svc dir names");
        expect(m && iec_model_data_read(m, "XLD0", "LLN0$ST$Mod$stVal", rbuf, sizeof(rbuf), &rn) == IEC_ERR_STATE,
               "svc dir no read");
        expect(m && iec_model_data_dir(m, "XLD0", "LLN0$ST$Mod", nbuf, sizeof(nbuf)) == IEC_ERR_STATE, "svc dir no dodir");
        expect(m && iec_model_data_def(m, "XLD0", "LLN0$ST$Mod$stVal", kbuf, sizeof(kbuf)) == IEC_ERR_STATE,
               "svc dir no getdef");
        expect(m && iec_model_data_def_text(m, "XLD0", "LLN0$ST$Mod$stVal", tbuf, sizeof(tbuf)) == IEC_ERR_STATE,
               "svc dir no getdef text");
        expect(m && iec_model_dataset_dir(m, "XLD0", "LLN0$ds", nbuf, sizeof(nbuf)) == IEC_ERR_STATE, "svc dir no dsdir");
        expect(m && iec_model_dataset_read(m, "XLD0", "LLN0$ds", rbuf, sizeof(rbuf), &rn) == IEC_ERR_STATE,
               "svc dir no getds");
        expect(m && iec_model_dataset_count(m, "XLD0") == 1, "svc dir ds count");
        expect(m && iec_model_dataset_member_count(m, "XLD0", "LLN0$ds") == 0, "svc dir no dsdir mem");
      }
      iec_model_destroy(m);
    }
    {
      static const char svcall[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetDirectory/><GetDataObjectDefinition/><DataObjectDirectory/>"
          "<ReadWrite/><GetDataSetValue/><SetDataSetValue/><DataSetDirectory/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      char nbuf[256], kbuf[32];
      uint8_t rbuf[64];
      size_t rn = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, svcall, strlen(svcall)) == IEC_OK, "scl svc data");
      expect(m && iec_model_data_dir(m, "XLD0", "LLN0$ST$Mod", nbuf, sizeof(nbuf)) == IEC_OK && strstr(nbuf, "stVal"),
             "svc dodir");
      expect(m && iec_model_data_def(m, "XLD0", "LLN0$ST$Mod$stVal", kbuf, sizeof(kbuf)) == IEC_OK &&
                 strcmp(kbuf, "bool") == 0,
             "svc getdef");
      expect(m && iec_model_data_read(m, "XLD0", "LLN0$ST$Mod$stVal", rbuf, sizeof(rbuf), &rn) == IEC_OK && rn > 0,
             "svc read");
      expect(m && iec_model_dataset_dir(m, "XLD0", "LLN0$ds", nbuf, sizeof(nbuf)) == IEC_OK && nbuf[0], "svc dsdir");
      expect(m && iec_model_dataset_read(m, "XLD0", "LLN0$ds", rbuf, sizeof(rbuf), &rn) == IEC_OK && rn > 0, "svc getds");
      expect(m && iec_model_dataset_count(m, "XLD0") == 1 && iec_model_dataset_member_count(m, "XLD0", "LLN0$ds") == 1,
             "svc ds list");
      iec_model_destroy(m);
    }
    {
      static const char nofile[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetDirectory/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char fileok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><FileHandling/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char logok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><ConfLogControl max=\"1\"/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<Log name=\"LLN0\"/>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      char lbuf[64];
      uint32_t nent = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, nofile, strlen(nofile)) == IEC_OK, "scl no file log");
      expect(m && iec_file_add(m, "a.cfg", "x", 1) == IEC_ERR_STATE, "svc no file");
      expect(m && iec_log_status(m, "LLN0", &nent) == IEC_ERR_STATE, "svc no log");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, fileok, strlen(fileok)) == IEC_OK, "scl filehandling");
      expect(m && iec_file_add(m, "a.cfg", "x", 1) == IEC_OK, "svc file add");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, logok, strlen(logok)) == IEC_OK, "scl conflog");
      expect(m && iec_log_write(m, "LLN0", "trip") == IEC_OK, "svc log write");
      expect(m && iec_log_status(m, "LLN0", &nent) == IEC_OK && nent == 1, "svc log status");
      expect(m && iec_log_read(m, "LLN0", lbuf, sizeof(lbuf)) == IEC_OK && strstr(lbuf, "trip"), "svc log read");
      expect(m && iec_log_names(m, lbuf, sizeof(lbuf)) == IEC_ERR_STATE, "svc log names no dir");
      expect(m && iec_lcb_enable(m, 0, 0) == IEC_OK && iec_lcb_set_buftm(m, 0, 10) == IEC_OK, "svc lcb set");
      iec_model_destroy(m);
    }
    {
      static const char norw[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetDirectory/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"ctlModel\"><Val>1</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPC_T\"/></LNodeType>"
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
      static const char rwok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetDirectory/><ReadWrite/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"ctlModel\"><Val>1</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPC_T\"/></LNodeType>"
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
      IecCtlCmd cmd;
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, norw, strlen(norw)) == IEC_OK, "scl no readwrite");
      expect(m && iec_control_operate(m, "XLD0/LLN0.Mod", &cmd, NULL) == IEC_ERR_STATE, "svc no operate");
      {
        int sel = 1, cm = 0, pending = 1;
        uint8_t otm[8];
        expect(m && iec_control_selected(m, "XLD0/LLN0.Mod", &sel, NULL) == IEC_ERR_STATE, "svc no ctl selected");
        expect(m && iec_control_remain_ms(m, "XLD0/LLN0.Mod") == IEC_ERR_STATE, "svc no ctl remain");
        expect(m && iec_control_timed(m, "XLD0/LLN0.Mod", &pending) == IEC_ERR_STATE, "svc no ctl timed");
        expect(m && iec_control_oper_tm(m, "XLD0/LLN0.Mod", otm) == IEC_ERR_STATE, "svc no ctl opertm");
        expect(m && iec_control_timed_remain_s(m, "XLD0/LLN0.Mod") == IEC_ERR_STATE, "svc no ctl timed remain");
        expect(m && iec_control_model(m, "XLD0/LLN0.Mod", &cm) == IEC_ERR_STATE, "svc no ctl model");
      }
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, rwok, strlen(rwok)) == IEC_OK, "scl readwrite");
      expect(m && iec_control_operate(m, "XLD0/LLN0.Mod", &cmd, NULL) == IEC_OK, "svc operate");
      {
        int sel = 1, cm = 0;
        expect(m && iec_control_selected(m, "XLD0/LLN0.Mod", &sel, NULL) == IEC_OK && sel == 0, "svc ctl selected");
        expect(m && iec_control_model(m, "XLD0/LLN0.Mod", &cm) == IEC_OK && cm == IEC_CTL_DIRECT_NORMAL, "svc ctl model");
      }
      iec_model_destroy(m);
    }
    {
      static const char nocb[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/><GOOSE max=\"1\"/><SMVsc max=\"1\"/>"
          "<ConfLogControl max=\"1\"/><SettingGroups/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
          "<SmvOpts/></SampledValueControl>"
          "<Log name=\"LLN0\"/>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
          "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char cbok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetCBValues/><ConfReportControl max=\"1\"/><GOOSE max=\"1\"/><SMVsc max=\"1\"/>"
          "<ConfLogControl max=\"1\"/><SettingGroups/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
          "<SmvOpts/></SampledValueControl>"
          "<Log name=\"LLN0\"/>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
          "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char gsedir[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GSEDir/><GOOSE max=\"1\"/><SMVsc max=\"1\"/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
          "<SmvOpts/></SampledValueControl>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char confsg[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><SettingGroups><ConfSG/></SettingGroups><ReadWrite/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
          "<DOI name=\"SetI\"><DAI name=\"setVal\"><Val sGroup=\"1\">7</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"SetI\" type=\"ING_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DOType id=\"ING_T\" cdc=\"ING\"><DA name=\"setVal\" fc=\"SG\" bType=\"INT32\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char sgedit[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><SettingGroups><SGEdit/></SettingGroups><ReadWrite/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
          "<DOI name=\"SetI\"><DAI name=\"setVal\"><Val sGroup=\"1\">7</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"SetI\" type=\"ING_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DOType id=\"ING_T\" cdc=\"ING\"><DA name=\"setVal\" fc=\"SG\" bType=\"INT32\"/></DOType>"
          "</DataTypeTemplates></SCL>";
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
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, nocb, strlen(nocb)) == IEC_OK, "scl no getcb");
      expect(m && iec_report_info(m, 0, &ri) == IEC_ERR_STATE, "svc no rcb info");
      expect(m && iec_goose_info(m, 0, &gi) == IEC_ERR_STATE, "svc no gocb info");
      expect(m && iec_sv_info(m, 0, &si) == IEC_ERR_STATE, "svc no svcb info");
      expect(m && iec_lcb_info(m, 0, &lb) == IEC_ERR_STATE, "svc no lcb info");
      expect(m && iec_sgcb_info(m, &sg) == IEC_ERR_STATE, "svc no sgcb info");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, cbok, strlen(cbok)) == IEC_OK, "scl getcb");
      expect(m && iec_report_info(m, 0, &ri) == IEC_OK, "svc rcb info");
      expect(m && iec_goose_info(m, 0, &gi) == IEC_OK, "svc gocb info");
      expect(m && iec_sv_info(m, 0, &si) == IEC_OK, "svc svcb info");
      expect(m && iec_lcb_info(m, 0, &lb) == IEC_OK, "svc lcb info");
      expect(m && iec_sgcb_info(m, &sg) == IEC_OK && sg.num == 2, "svc sgcb info");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, gsedir, strlen(gsedir)) == IEC_OK, "scl gsedir");
      expect(m && iec_goose_info(m, 0, &gi) == IEC_OK, "svc gsedir goose");
      expect(m && iec_sv_info(m, 0, &si) == IEC_OK, "svc gsedir sv");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, confsg, strlen(confsg)) == IEC_OK, "scl confsg only");
      expect(m && iec_sg_select_edit(m, 1) == IEC_ERR_STATE, "svc no sgedit");
      expect(m && iec_sg_set_int(m, "XLD0/LLN0.SetI.setVal", 8) == IEC_ERR_STATE, "svc no se set");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, sgedit, strlen(sgedit)) == IEC_OK, "scl sgedit");
      expect(m && iec_sg_select_edit(m, 1) == IEC_OK && iec_sg_set_int(m, "XLD0/LLN0.SetI.setVal", 8) == IEC_OK,
             "svc sgedit set");
      iec_model_destroy(m);
      {
        static const char sgnowr[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"S\"/>"
            "<IED name=\"X\"><Services><SettingGroups/></Services>"
            "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
            "<DOI name=\"SetI\"><DAI name=\"setVal\"><Val sGroup=\"1\">7</Val></DAI></DOI>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"SetI\" type=\"ING_T\"/></LNodeType>"
            "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
            "<DOType id=\"ING_T\" cdc=\"ING\"><DA name=\"setVal\" fc=\"SG\" bType=\"INT32\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        int iv = 0;
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, sgnowr, strlen(sgnowr)) == IEC_OK, "scl sg no readwrite");
        expect(m && iec_sg_get_int(m, "XLD0/LLN0.SetI.setVal", &iv) == IEC_ERR_STATE, "svc no sg get");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, confsg, strlen(confsg)) == IEC_OK, "scl sg readwrite");
        expect(m && iec_sg_get_int(m, "XLD0/LLN0.SetI.setVal", &iv) == IEC_OK && iv == 7, "svc sg get");
        iec_model_destroy(m);
      }
      {
        static const char dsonly[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"S\"/>"
            "<IED name=\"X\"><Services><GetDirectory/></Services>"
            "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
            "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        static const char dsdir[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"S\"/>"
            "<IED name=\"X\"><Services><DataSetDirectory/></Services>"
            "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
            "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        static const char dsboth[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"S\"/>"
            "<IED name=\"X\"><Services><GetDirectory/><DataSetDirectory/></Services>"
            "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
            "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        char item[64], mem[64];
        int32_t rv = 0;
        memset(item, 0, sizeof(item));
        memset(mem, 0, sizeof(mem));
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, nocb, strlen(nocb)) == IEC_OK, "scl no getcb read");
        expect(m && iec_report_enabled(m, 0) == 0 && iec_report_conf_rev(m, 0) == 0 && iec_report_buf_cap(m, 0) == 0,
               "svc no rcb read");
        expect(m && iec_report_reserved(m, 0, &rv) == IEC_ERR_STATE, "svc no rcb resv");
        expect(m && iec_goose_enabled(m, 0) == 0 && iec_goose_conf_rev(m, 0) == 0, "svc no gocb read");
        expect(m && iec_sv_enabled(m, 0) == 0 && iec_sv_smp_rate(m, 0) == 0, "svc no svcb read");
        expect(m && iec_lcb_enabled(m, 0) == 0, "svc no lcb read");
        expect(m && iec_sg_count(m) == 0 && iec_sg_active(m) == 0, "svc no sgcb read");
        expect(m && iec_model_ds_ref(m, "XLD0", "LLN0$BR$br", 0, mem, sizeof(mem)) == IEC_ERR_STATE, "svc no rcb ds ref");
        expect(m && iec_goose_ref(m, "XLD0", "LLN0$GO$gcb", 0, mem, sizeof(mem)) == IEC_ERR_STATE, "svc no goose ref");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, cbok, strlen(cbok)) == IEC_OK, "scl getcb read");
        expect(m && iec_report_conf_rev(m, 0) == 1 && iec_report_buf_cap(m, 0) == 1024, "svc rcb read");
        expect(m && iec_report_reserved(m, 0, &rv) == IEC_OK, "svc rcb resv");
        expect(m && iec_goose_conf_rev(m, 0) == 1 && iec_sv_smp_rate(m, 0) == 80, "svc gse sv read");
        expect(m && iec_lcb_enabled(m, 0) == 1 && iec_sg_count(m) == 2, "svc lcb sg read");
        expect(m && iec_model_ds_ref(m, "XLD0", "LLN0$BR$br", 0, mem, sizeof(mem)) == IEC_OK && strstr(mem, "stVal"),
               "svc rcb ds ref");
        expect(m && iec_goose_ref(m, "XLD0", "LLN0$GO$gcb", 0, mem, sizeof(mem)) == IEC_OK && strstr(mem, "stVal"),
               "svc goose ref");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, gsedir, strlen(gsedir)) == IEC_OK, "scl gsedir read");
        expect(m && iec_goose_conf_rev(m, 0) == 1 && iec_sv_smp_rate(m, 0) == 80, "svc gsedir cb read");
        expect(m && iec_goose_ref(m, "XLD0", "LLN0$GO$gcb", 0, mem, sizeof(mem)) == IEC_OK, "svc gsedir goose ref");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, dsonly, strlen(dsonly)) == IEC_OK, "scl ds getdir");
        expect(m && iec_model_dataset_count(m, "XLD0") == 1, "svc ds count");
        expect(m && iec_model_dataset_item(m, "XLD0", 0, item, sizeof(item)) == IEC_OK && strcmp(item, "LLN0$ds") == 0,
               "svc ds item");
        expect(m && iec_model_dataset_member_count(m, "XLD0", "LLN0$ds") == 0, "svc no dsdir mem");
        expect(m && iec_model_dataset_member_at(m, "XLD0", "LLN0$ds", 0) == NULL, "svc no dsdir at");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, dsdir, strlen(dsdir)) == IEC_OK, "scl dsdir only");
        expect(m && iec_model_dataset_count(m, "XLD0") == 0, "svc no getdir count");
        expect(m && iec_model_dataset_item(m, "XLD0", 0, item, sizeof(item)) == IEC_ERR_STATE, "svc no getdir item");
        expect(m && iec_model_dataset_member_count(m, "XLD0", "LLN0$ds") == 1, "svc dsdir mem");
        expect(m && iec_model_dataset_member_at(m, "XLD0", "LLN0$ds", 0) != NULL, "svc dsdir at");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, dsboth, strlen(dsboth)) == IEC_OK, "scl ds both");
        expect(m && iec_model_dataset_count(m, "XLD0") == 1 &&
                   iec_model_dataset_member_count(m, "XLD0", "LLN0$ds") == 1,
               "svc ds list");
        iec_model_destroy(m);
      }
      {
        static const char dironly[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"S\"/>"
            "<IED name=\"X\"><Services><GetDirectory/><ConfReportControl max=\"1\"/><GOOSE max=\"1\"/><SMVsc max=\"1\"/>"
            "<ConfLogControl max=\"1\"/></Services>"
            "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
            "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
            "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
            "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
            "<SmvOpts/></SampledValueControl>"
            "<Log name=\"LLN0\"/>"
            "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
            "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        char item[64];
        memset(item, 0, sizeof(item));
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, nocb, strlen(nocb)) == IEC_OK, "scl no getdir list");
        expect(m && iec_model_domain_count(m) == 0 && iec_model_ln_count(m, "XLD0") == 0, "svc no dir ld");
        expect(m && iec_model_domain_name(m, 0) == NULL && iec_model_ln_at(m, "XLD0", 0) == NULL, "svc no dir name");
        expect(m && iec_report_count(m) == 0 && iec_goose_count(m) == 0 && iec_sv_count(m) == 0 && iec_lcb_count(m) == 0,
               "svc no dir cb count");
        expect(m && iec_report_item(m, 0, item, sizeof(item)) == IEC_ERR_STATE, "svc no dir rcb item");
        expect(m && iec_goose_item(m, 0, item, sizeof(item)) == IEC_ERR_STATE, "svc no dir gocb item");
        expect(m && iec_sv_item(m, 0, item, sizeof(item)) == IEC_ERR_STATE, "svc no dir sv item");
        expect(m && iec_lcb_item(m, 0, item, sizeof(item)) == IEC_ERR_STATE, "svc no dir lcb item");
        expect(m && iec_report_id(m, 0) == NULL && iec_report_datset(m, 0) == NULL, "svc no getcb rcb id");
        expect(m && iec_goose_id(m, 0) == NULL && iec_goose_datset(m, 0) == NULL, "svc no getcb gocb id");
        expect(m && iec_sv_id(m, 0) == NULL && iec_sv_datset(m, 0) == NULL, "svc no getcb sv id");
        expect(m && iec_lcb_id(m, 0) == NULL && iec_lcb_datset(m, 0) == NULL, "svc no getcb lcb id");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, dironly, strlen(dironly)) == IEC_OK, "scl getdir list");
        expect(m && iec_model_domain_count(m) == 1 && iec_model_ln_count(m, "XLD0") == 1, "svc dir ld");
        expect(m && iec_model_domain_name(m, 0) && strcmp(iec_model_domain_name(m, 0), "XLD0") == 0, "svc dir domain");
        expect(m && iec_report_count(m) == 1 && iec_goose_count(m) == 1 && iec_sv_count(m) == 1 && iec_lcb_count(m) == 1,
               "svc dir cb count");
        expect(m && iec_report_item(m, 0, item, sizeof(item)) == IEC_OK && strcmp(item, "LLN0$BR$br") == 0,
               "svc dir rcb item");
        expect(m && iec_goose_item(m, 0, item, sizeof(item)) == IEC_OK && strcmp(item, "LLN0$GO$gcb") == 0,
               "svc dir gocb item");
        expect(m && iec_report_id(m, 0) == NULL && iec_goose_id(m, 0) == NULL, "svc dir no getcb id");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, cbok, strlen(cbok)) == IEC_OK, "scl getcb id");
        expect(m && iec_report_id(m, 0) && iec_report_datset(m, 0) && strcmp(iec_report_datset(m, 0), "ds") == 0,
               "svc getcb rcb id");
        expect(m && iec_goose_id(m, 0) && iec_goose_datset(m, 0) && strcmp(iec_goose_datset(m, 0), "ds") == 0,
               "svc getcb gocb id");
        expect(m && iec_sv_id(m, 0) && iec_sv_datset(m, 0) && strcmp(iec_sv_datset(m, 0), "ds") == 0, "svc getcb sv id");
        expect(m && iec_lcb_id(m, 0) && strcmp(iec_lcb_id(m, 0), "LLN0") == 0 && iec_lcb_datset(m, 0) &&
                   strcmp(iec_lcb_datset(m, 0), "ds") == 0,
               "svc getcb lcb id");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, gsedir, strlen(gsedir)) == IEC_OK, "scl gsedir id");
        expect(m && iec_goose_id(m, 0) && iec_sv_id(m, 0), "svc gsedir cb id");
        iec_model_destroy(m);
        {
          static const char ctlnodir[] =
              "<?xml version=\"1.0\"?>"
              "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
              "<Header id=\"S\"/>"
              "<IED name=\"X\"><Services><ReadWrite/></Services>"
              "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
              "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
              "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
              "<DO name=\"Mod\" type=\"SPC_T\"/></LNodeType>"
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
          static const char ctldir[] =
              "<?xml version=\"1.0\"?>"
              "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
              "<Header id=\"S\"/>"
              "<IED name=\"X\"><Services><GetDirectory/><ReadWrite/></Services>"
              "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
              "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
              "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
              "<DO name=\"Mod\" type=\"SPC_T\"/></LNodeType>"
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
          char cref[64];
          memset(cref, 0, sizeof(cref));
          m = iec_model_create();
          expect(m && iec_model_load_memory(m, ctlnodir, strlen(ctlnodir)) == IEC_OK, "scl ctl no dir");
          expect(m && iec_control_count(m) == 0, "svc no dir ctl count");
          expect(m && iec_control_ref(m, 0, cref, sizeof(cref)) == IEC_ERR_STATE, "svc no dir ctl ref");
          iec_model_destroy(m);
          m = iec_model_create();
          expect(m && iec_model_load_memory(m, ctldir, strlen(ctldir)) == IEC_OK, "scl ctl dir");
          expect(m && iec_control_count(m) >= 1, "svc dir ctl count");
          expect(m && iec_control_ref(m, 0, cref, sizeof(cref)) == IEC_OK && strstr(cref, "LLN0.Mod"),
                 "svc dir ctl ref");
          iec_model_destroy(m);
        }
      }
    }
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badsps, strlen(badsps)) == IEC_ERR_PARSE, "scl SamplesPerSec undeclared");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badgmid, strlen(badgmid)) == IEC_ERR_PARSE, "scl gmIdentity undeclared");
    iec_model_destroy(m);
  }
  {
    static const char bufok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GetCBValues/><ConfReportControl max=\"2\" bufConf=\"true\" maxBuf=\"1\"/>"
        "<SMVsc max=\"1\" deliveryConf=\"true\"/>"
        "<SettingGroups><ConfSG resvTms=\"true\"/></SettingGroups></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "<ReportControl name=\"ur\" datSet=\"ds\" buffered=\"false\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badbuf[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\" maxBuf=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char maxbufgt[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"2\" maxBuf=\"8\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char rptinst[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/><RptEnabled max=\"2\"/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bufok, strlen(bufok)) == IEC_OK, "scl maxBuf");
    expect(m && iec_model_rpt_max_buf(m) == 1 && iec_model_rpt_buf_conf(m) && iec_model_sv_delivery_conf(m) &&
               iec_model_sg_conf_resv(m),
           "bufConf deliveryConf ConfSG");
    expect(m && iec_report_buf_cap(m, 0) == 1024 && iec_report_buf_cap(m, 1) == 1, "brcb urcb buf cap");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badbuf, strlen(badbuf)) == IEC_ERR_PARSE, "scl maxBuf 0 with brcb");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, maxbufgt, strlen(maxbufgt)) == IEC_ERR_PARSE, "scl maxBuf over max");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, rptinst, strlen(rptinst)) == IEC_ERR_PARSE, "scl rpt instances over max");
    iec_model_destroy(m);
  }
  {
    static const char v6ok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><CommProt ipv6=\"true\"/>"
        "<ClientServices goose=\"true\" bufReport=\"true\" unbufReport=\"true\" readLog=\"true\" sv=\"true\" "
        "supportsLdName=\"true\" maxReports=\"4\" maxGOOSE=\"2\" maxSMV=\"1\" maxAttributes=\"16\"/>"
        "<SupSubscription maxGo=\"3\" maxSv=\"2\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\"><Address>"
        "<P type=\"IPv6\">2001:0db8:0000:0000:0000:0000:0000:0001</P>"
        "</Address></ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char v6bad[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GetDirectory/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\"><Address>"
        "<P type=\"IPv6\">2001:0db8:0000:0000:0000:0000:0000:0001</P>"
        "</Address></ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char ftponly[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><FileHandling mms=\"false\" ftp=\"true\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char cligsse[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices gsse=\"true\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, v6ok, strlen(v6ok)) == IEC_OK, "scl comm ipv6");
    expect(m && iec_model_comm_ipv6(m) &&
               iec_model_client_services(m) == (IEC_CLI_GOOSE | IEC_CLI_BUF_RPT | IEC_CLI_UNBUF_RPT | IEC_CLI_READ_LOG |
                                                IEC_CLI_SV | IEC_CLI_LDNAME) &&
               iec_model_client_max_reports(m) == 4 && iec_model_client_max_goose(m) == 2 &&
               iec_model_client_max_smv(m) == 1 && iec_model_client_max_attr(m) == 16 &&
               iec_model_sub_goose_max(m) == 3 && iec_model_sub_sv_max(m) == 2,
           "client services");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, v6bad, strlen(v6bad)) == IEC_ERR_PARSE, "scl ipv6 no CommProt");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, ftponly, strlen(ftponly)) == IEC_ERR_PARSE, "scl ftp only");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, cligsse, strlen(cligsse)) == IEC_ERR_PARSE, "scl client gsse");
    iec_model_destroy(m);
  }
  {
    static const char nogoose[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"false\" sv=\"true\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char maxgo0[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"true\" maxGOOSE=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\" "
        "serviceType=\"GOOSE\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char maxattr0[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"true\" maxAttributes=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nosvref[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"true\" sv=\"false\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\" "
        "serviceType=\"SMV\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char applyoff[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"false\" sv=\"false\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char applyok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"true\" sv=\"true\" maxGOOSE=\"1\" maxSMV=\"1\" maxAttributes=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    uint8_t dummy[8];
    memset(dummy, 0, sizeof(dummy));
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nogoose, strlen(nogoose)) == IEC_ERR_PARSE, "scl client no goose extref");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, maxgo0, strlen(maxgo0)) == IEC_ERR_PARSE, "scl client maxGOOSE 0");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, maxattr0, strlen(maxattr0)) == IEC_ERR_PARSE, "scl client maxAttributes 0");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nosvref, strlen(nosvref)) == IEC_ERR_PARSE, "scl client no sv extref");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, applyok, strlen(applyok)) == IEC_OK, "scl client goose cap ok");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, applyoff, strlen(applyoff)) == IEC_OK, "scl client apply off load");
    expect(m && iec_goose_apply(m, dummy, sizeof(dummy)) == IEC_ERR_STATE, "goose apply client off");
    expect(m && iec_sv_apply(m, dummy, sizeof(dummy)) == IEC_ERR_STATE, "sv apply client off");
    iec_model_destroy(m);
  }
  {
    static const char extraok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"64\">"
        "<ConfSigRef max=\"4\"/>"
        "<RedProt hsr=\"true\" prp=\"true\"/>"
        "<TimeSyncProt iec61850_9_3=\"true\" c37_238=\"true\"/>"
        "<GSESettings kdaParticipant=\"true\"/>"
        "<SMVSettings kdaParticipant=\"true\"><SmpRate>80</SmpRate></SMVSettings>"
        "</Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nl40[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"40\"/>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nl32[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"32\"/>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char tsonly[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><TimeSyncProt sntp=\"false\" other=\"true\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char sig0[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfSigRef max=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_sigref_max(m) == 0xffffffffu && iec_model_red_prot(m) == 0 &&
               iec_model_time_sync(m) == 0 && iec_model_goose_kda(m) == 0 && iec_model_sv_kda(m) == 0,
           "empty sigref");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, extraok, strlen(extraok)) == IEC_OK, "scl confsig red time");
    expect(m && iec_model_sigref_max(m) == 4 &&
               iec_model_red_prot(m) == (IEC_RED_HSR | IEC_RED_PRP) &&
               iec_model_time_sync(m) == (IEC_TSYNC_SNTP | IEC_TSYNC_PTP | IEC_TSYNC_C37) &&
               iec_model_goose_kda(m) && iec_model_sv_kda(m),
           "sigref red time kda");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nl40, strlen(nl40)) == IEC_ERR_PARSE, "scl nameLength 40");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nl32, strlen(nl32)) == IEC_OK && iec_model_name_length(m) == 32,
           "scl nameLength 32");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, tsonly, strlen(tsonly)) == IEC_OK &&
               iec_model_time_sync(m) == IEC_TSYNC_OTHER,
           "scl TimeSyncProt other");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, sig0, strlen(sig0)) == IEC_ERR_PARSE, "scl ConfSigRef max 0");
    iec_model_destroy(m);
  }
  {
    static const char nameok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ValueHandling setToRO=\"true\"/><DynAssociation max=\"2\"/>"
        "<ConfSigRef max=\"2\"/><SupSubscription maxGo=\"2\" maxSv=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
        "<DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/><DA name=\"T\" fc=\"ST\" bType=\"Timestamp\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_do[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_ied[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"None\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_da[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"StVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_sdo[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"PARENT_T\"/></LNodeType>"
        "<DOType id=\"PARENT_T\" cdc=\"SPC\"><SDO name=\"Sub\" type=\"SPC_T\" fc=\"ST\"/><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<DOType id=\"SPC_T\" cdc=\"SPC\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_ds[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"1ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_sig[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfSigRef max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_set_to_ro(m) == 0 && iec_model_assoc_max(m) == 0xffffffffu, "empty setToRO assoc");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nameok, strlen(nameok)) == IEC_OK, "scl charset ok");
    expect(m && iec_model_set_to_ro(m) && iec_model_assoc_max(m) == 2 && iec_model_sigref_max(m) == 2,
           "setToRO assoc sigref");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_do, strlen(bad_do)) == IEC_ERR_PARSE, "scl DO charset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_ied, strlen(bad_ied)) == IEC_ERR_PARSE, "scl IED None");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_da, strlen(bad_da)) == IEC_ERR_PARSE, "scl DA charset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_sdo, strlen(bad_sdo)) == IEC_ERR_PARSE, "scl SDO charset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_ds, strlen(bad_ds)) == IEC_ERR_PARSE, "scl DS charset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_sig, strlen(bad_sig)) == IEC_ERR_PARSE, "scl ConfSigRef over");
    iec_model_destroy(m);
  }
  {
    static const char phyok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"OSG\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
        "<DA name=\"addr\" fc=\"SP\" bType=\"PhyComAddr\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_fc[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"BR\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_cdc[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS1\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_sub[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SupSubscription maxGo=\"1\" maxSv=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\" serviceType=\"GOOSE\"/>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\" serviceType=\"GOOSE\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    IecNode *phy;
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, phyok, strlen(phyok)) == IEC_OK, "scl PhyComAddr OSG");
    phy = m ? iec_model_find(m, "XLD0/LLN0.Mod.addr.Addr") : NULL;
    expect(phy && iec_node_kind(phy) == IEC_KIND_OCTET, "PhyComAddr Addr");
    {
      const uint8_t shorta[] = {0x89, 0x05, 0x01, 0x0C, 0xCD, 0x01, 0x00};
      const uint8_t ok6[] = {0x89, 0x06, 0x01, 0x0C, 0xCD, 0x01, 0x00, 0x01};
      expect(iec_model_data_write(m, "XLD0", "LLN0$SP$Mod$addr$Addr", shorta, sizeof(shorta)) != IEC_OK,
             "octet6 short write");
      expect(iec_model_data_write(m, "XLD0", "LLN0$SP$Mod$addr$Addr", ok6, sizeof(ok6)) == IEC_OK, "octet6 exact write");
      expect(phy && iec_node_set_octet(phy, shorta + 2, 5) == IEC_OK, "local octet6 stays ungated");
    }
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_fc, strlen(bad_fc)) == IEC_ERR_PARSE, "scl DA fc BR");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_cdc, strlen(bad_cdc)) == IEC_ERR_PARSE, "scl cdc digit");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_sub, strlen(bad_sub)) == IEC_ERR_PARSE, "scl SupSubscription over");
    iec_model_destroy(m);
  }
  {
    static const char bad_fcda[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"BR\"/></DataSet>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_cln[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"urcb\" datSet=\"ds\" confRev=\"1\">"
        "<OptFields/><RptEnabled max=\"1\">"
        "<ClientLN iedName=\"None\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "</RptEnabled></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_fcda, strlen(bad_fcda)) == IEC_ERR_PARSE, "scl FCDA fc BR");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_cln, strlen(bad_cln)) == IEC_ERR_PARSE, "scl ClientLN None");
    iec_model_destroy(m);
  }
  {
    static const char fullok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"FULL\" nameStructure=\"IEDName\"/>"
        "<IED name=\"X\"><Services><FileHandling ftp=\"true\" ftps=\"true\"/><GOOSE max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"mag.f\" fc=\"MX\"/></DataSet>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"><IEDName>SUB1</IEDName></GSEControl>"
        "</LN0></LDevice>"
        "<Association kind=\"predefined\" associationID=\"A1\" iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"MV_T\"/></LNodeType>"
        "<DOType id=\"MV_T\" cdc=\"MV\"><DA name=\"mag\" fc=\"MX\" bType=\"Struct\" type=\"AV_T\"/><DA name=\"q\" fc=\"MX\" bType=\"Quality\"/><DA name=\"t\" fc=\"MX\" bType=\"Timestamp\"/></DOType>"
        "<DAType id=\"AV_T\"><BDA name=\"f\" bType=\"FLOAT32\"/></DAType>"
        "</DataTypeTemplates></SCL>";
    static const char nohdr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_don[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_iedn[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"><IEDName>None</IEDName></GSEControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char gosec[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server>"
        "<GOOSESecurity name=\"c1\" serialNumber=\"1\"><Subject commonName=\"none\" idHierarchy=\"1\"/>"
        "<IssuerName commonName=\"none\" idHierarchy=\"1\"/></GOOSESecurity></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char associd[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "<Association kind=\"predefined\" associationID=\"A-1\" iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(strcmp(iec_model_header_id(NULL), "") == 0 && iec_model_file_ftp(NULL) == 0 && iec_model_file_ftps(NULL) == 0,
           "empty header ftp");
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, fullok, strlen(fullok)) == IEC_OK, "scl full names ok");
    expect(m && strcmp(iec_model_header_id(m), "FULL") == 0 && iec_model_file_ftp(m) && iec_model_file_ftps(m),
           "header id ftp");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nohdr, strlen(nohdr)) == IEC_ERR_PARSE, "scl no Header");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_don, strlen(bad_don)) == IEC_ERR_PARSE, "scl FCDA doName");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_iedn, strlen(bad_iedn)) == IEC_ERR_PARSE, "scl IEDName None");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, gosec, strlen(gosec)) == IEC_OK, "scl GOOSESecurity");
    iec_model_destroy(m);
    m = iec_model_create();
    {
      static const char mcsec[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services>"
          "<GSESettings><McSecurity signature=\"true\" encryption=\"false\"/></GSESettings>"
          "<SMVSettings><McSecurity signature=\"true\"/><SmpRate>80</SmpRate></SMVSettings>"
          "<ClientServices goose=\"true\" sv=\"true\"><McSecurity signature=\"true\"/></ClientServices>"
          "</Services><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server><SMVSecurity name=\"s1\" serialNumber=\"1\"><Subject commonName=\"none\" idHierarchy=\"1\"/>"
          "<IssuerName commonName=\"none\" idHierarchy=\"1\"/></SMVSecurity></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(m && iec_model_load_memory(m, mcsec, strlen(mcsec)) == IEC_OK, "scl McSecurity");
    }
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, associd, strlen(associd)) == IEC_ERR_PARSE, "scl associationID");
    iec_model_destroy(m);
  }
  {
    static const char dupdoi[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>true</Val></DAI></DOI>"
        "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>false</Val></DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char baddoi[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DOI name=\"mod\"><DAI name=\"stVal\"><Val>true</Val></DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupdai[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>true</Val></DAI>"
        "<DAI name=\"stVal\"><Val>false</Val></DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupsg[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
        "<DOI name=\"SetI\"><DAI name=\"setVal\">"
        "<Val sGroup=\"1\">7</Val><Val sGroup=\"1\">8</Val>"
        "</DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"SetI\" type=\"ING_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<DOType id=\"ING_T\" cdc=\"ING\"><DA name=\"setVal\" fc=\"SG\" bType=\"INT32\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupsub[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"/><SubNetwork name=\"S\"/></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupcap[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\">"
        "<ConnectedAP iedName=\"X\" apName=\"S1\"/><ConnectedAP iedName=\"X\" apName=\"S1\"/>"
        "</SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupord[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"ENUM\" type=\"ModE\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<EnumType id=\"ModE\"><EnumVal ord=\"1\">on</EnumVal><EnumVal ord=\"1\">off</EnumVal></EnumType>"
        "</DataTypeTemplates></SCL>";
    static const char bigord[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"ENUM\" type=\"ModE\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<EnumType id=\"ModE\"><EnumVal ord=\"2147483648\">on</EnumVal></EnumType>"
        "</DataTypeTemplates></SCL>";
    static const char badhist[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"><History/></Header>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupdoi, strlen(dupdoi)) == IEC_ERR_PARSE, "scl duplicate DOI");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, baddoi, strlen(baddoi)) == IEC_ERR_PARSE, "scl DOI charset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupdai, strlen(dupdai)) == IEC_ERR_PARSE, "scl duplicate DAI");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupsg, strlen(dupsg)) == IEC_ERR_PARSE, "scl duplicate sGroup");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupsub, strlen(dupsub)) == IEC_ERR_PARSE, "scl duplicate SubNetwork");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupcap, strlen(dupcap)) == IEC_ERR_PARSE, "scl duplicate ConnectedAP");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupord, strlen(dupord)) == IEC_ERR_PARSE, "scl duplicate EnumVal ord");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bigord, strlen(bigord)) == IEC_ERR_PARSE, "scl EnumVal ord range");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badhist, strlen(badhist)) == IEC_ERR_PARSE, "scl History no Hitem");
    iec_model_destroy(m);
  }
  {
    static const char dupdo[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char emptyln[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"/></DataTypeTemplates></SCL>";
    static const char dupda[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
        "<DA name=\"stVal\" fc=\"ST\" bType=\"Quality\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char emptydt[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<DAType id=\"Unused\"/></DataTypeTemplates></SCL>";
    static const char emptyen[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "<EnumType id=\"Empty\"/></DataTypeTemplates></SCL>";
    static const char badright[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\" engRight=\"bogus\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badrouter[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\" router=\"maybe\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char noservat[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint>"
        "<AccessPoint name=\"S2\"><ServerAt/></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupdo, strlen(dupdo)) == IEC_ERR_PARSE, "scl duplicate DO");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptyln, strlen(emptyln)) == IEC_ERR_PARSE, "scl empty LNodeType");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupda, strlen(dupda)) == IEC_ERR_PARSE, "scl duplicate DA");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptydt, strlen(emptydt)) == IEC_ERR_PARSE, "scl empty DAType");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptyen, strlen(emptyen)) == IEC_ERR_PARSE, "scl empty EnumType");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badright, strlen(badright)) == IEC_ERR_PARSE, "scl engRight");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badrouter, strlen(badrouter)) == IEC_ERR_PARSE, "scl AP router");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, noservat, strlen(noservat)) == IEC_ERR_PARSE, "scl ServerAt apName");
    iec_model_destroy(m);
  }
  {
    static const char dupsvc[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GetDirectory/><GetDirectory/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char attr0[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfDataSet max=\"1\" maxAttributes=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char missat[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint>"
        "<AccessPoint name=\"S2\"><ServerAt apName=\"NOPE\"/></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badid[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0 T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badkdc[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint><KDC iedName=\"X\"/></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char noap[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"/>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char satok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint>"
        "<AccessPoint name=\"S2\"><ServerAt apName=\"S1\"/></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupsvc, strlen(dupsvc)) == IEC_ERR_PARSE, "scl duplicate Services");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, attr0, strlen(attr0)) == IEC_ERR_PARSE, "scl maxAttributes 0");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, missat, strlen(missat)) == IEC_ERR_PARSE, "scl ServerAt miss AP");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badid, strlen(badid)) == IEC_ERR_PARSE, "scl tID space");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badkdc, strlen(badkdc)) == IEC_ERR_PARSE, "scl KDC apName");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, noap, strlen(noap)) == IEC_ERR_PARSE, "scl IED no AccessPoint");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, satok, strlen(satok)) == IEC_OK, "scl ServerAt ok");
    iec_model_destroy(m);
    {
      static const char satfirst[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S2\"><ServerAt apName=\"S1\"/></AccessPoint>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, satfirst, strlen(satfirst)) == IEC_OK &&
                 iec_model_find(m, "XLD0/LLN0.Mod.stVal") != NULL,
             "scl ServerAt first AP");
      iec_model_destroy(m);
    }
  }
  {
    static const char badict[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices noIctBinding=\"maybe\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badts[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices>"
        "<TimeSyncProt sntp=\"maybe\"/></ClientServices></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dyn0[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><DynDataSet max=\"1\" maxAttributes=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badict, strlen(badict)) == IEC_ERR_PARSE, "scl noIctBinding");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badts, strlen(badts)) == IEC_ERR_PARSE, "scl ClientServices TimeSyncProt");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dyn0, strlen(dyn0)) == IEC_ERR_PARSE, "scl DynDataSet maxAttributes 0");
    iec_model_destroy(m);
  }
  {
    static const char bothch[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server><ServerAt apName=\"S1\"/></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupsg[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SettingGroups><SGEdit/><SGEdit/></SettingGroups></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupts[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices>"
        "<TimeSyncProt/><TimeSyncProt/></ClientServices></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char otheried[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<IED name=\"1bad\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupiedsvc[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GetDirectory/></Services><Services><GetCBValues/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bothch, strlen(bothch)) == IEC_ERR_PARSE, "scl Server and ServerAt");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupsg, strlen(dupsg)) == IEC_ERR_PARSE, "scl duplicate SGEdit");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupts, strlen(dupts)) == IEC_ERR_PARSE, "scl duplicate TimeSyncProt");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, otheried, strlen(otheried)) == IEC_ERR_PARSE, "scl other IED name");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupiedsvc, strlen(dupiedsvc)) == IEC_ERR_PARSE, "scl two IED Services");
    iec_model_destroy(m);
  }
  {
    static const char duphdr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/><Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupauth[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server>"
        "<Authentication none=\"true\"/><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badcap[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"NOPE\" apName=\"S1\"/></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badorig[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\" originalSclVersion=\"1999\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, duphdr, strlen(duphdr)) == IEC_ERR_PARSE, "scl duplicate Header");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupauth, strlen(dupauth)) == IEC_ERR_PARSE, "scl duplicate Authentication");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badcap, strlen(badcap)) == IEC_ERR_PARSE, "scl ConnectedAP keyref");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badorig, strlen(badorig)) == IEC_ERR_PARSE, "scl originalSclVersion");
    iec_model_destroy(m);
  }
  {
    static const char dupen[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<ReportControl name=\"r1\" confRev=\"1\"><OptFields/><RptEnabled max=\"1\"/><RptEnabled max=\"1\"/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupbr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><BitRate>10</BitRate><BitRate>100</BitRate>"
        "<ConnectedAP iedName=\"X\" apName=\"S1\"/></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nosgcb[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<SettingControl numOfSGs=\"2\" actSG=\"1\"/></LN0></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    char names[1024];
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupen, strlen(dupen)) == IEC_ERR_PARSE, "scl duplicate RptEnabled");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupbr, strlen(dupbr)) == IEC_ERR_PARSE, "scl duplicate BitRate");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nosgcb, strlen(nosgcb)) == IEC_OK, "scl sg on LD1");
    names[0] = 0;
    expect(m && iec_model_ln_objects(m, "XLD0", "LLN0", IEC_LN_SGCB, names, sizeof(names)) == IEC_OK && !names[0],
           "LD0 no SGCB");
    names[0] = 0;
    expect(m && iec_model_ln_objects(m, "XLD1", "LLN0", IEC_LN_SGCB, names, sizeof(names)) == IEC_OK &&
               strstr(names, "LLN0$SP$SGCB"),
           "LD1 has SGCB");
    iec_model_destroy(m);
    {
      static const char nosg[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char sgfirst[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<SettingControl numOfSGs=\"2\" actSG=\"1\"/></LN0></LDevice>"
          "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, nosg, strlen(nosg)) == IEC_OK, "scl no SettingControl");
      names[0] = 0;
      expect(m && iec_model_ln_objects(m, "XLD0", "LLN0", IEC_LN_SGCB, names, sizeof(names)) == IEC_OK && !names[0],
             "no SettingControl no SGCB");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, sgfirst, strlen(sgfirst)) == IEC_OK, "scl sg on LD0");
      names[0] = 0;
      expect(m && iec_model_ln_objects(m, "XLD0", "LLN0", IEC_LN_SGCB, names, sizeof(names)) == IEC_OK &&
                 strstr(names, "LLN0$SP$SGCB"),
             "LD0 keeps SGCB after LD1");
      names[0] = 0;
      expect(m && iec_model_ln_objects(m, "XLD1", "LLN0", IEC_LN_SGCB, names, sizeof(names)) == IEC_OK && !names[0],
             "LD1 still no SGCB");
      iec_model_destroy(m);
    }
    {
      static const char ln0pre[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" prefix=\"A\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char okld[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, ln0pre, strlen(ln0pre)) == IEC_ERR_PARSE, "scl LN0 prefix");
      expect(m && iec_model_ied_name(m) && !iec_model_ied_name(m)[0], "failed load empty");
      expect(m && iec_model_load_memory(m, okld, strlen(okld)) == IEC_OK, "load after failed");
      expect(m && iec_model_load_memory(m, okld, strlen(okld)) == IEC_ERR_STATE, "reload rejected");
      iec_model_destroy(m);
    }
    {
      static const char dur_ms[] =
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
          "<MinTime>4</MinTime>"
          "<MaxTime unit=\"s\">2000</MaxTime>"
          "</GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char dur_k[] =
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
          "<MinTime unit=\"s\" multiplier=\"k\">4</MinTime>"
          "<MaxTime unit=\"s\" multiplier=\"m\">2000</MaxTime>"
          "</GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char ed2b[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char norev[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char badver[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"1999\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecGoCbInfo gi;
      memset(&gi, 0, sizeof(gi));
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, dur_ms, strlen(dur_ms)) == IEC_OK, "scl duration ms load");
      expect(m && iec_goose_info(m, 0, &gi) == IEC_OK && gi.min_ms == 4 && gi.max_ms == 2000, "duration already ms");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, dur_k, strlen(dur_k)) == IEC_ERR_PARSE, "scl duration k");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, ed2b, strlen(ed2b)) == IEC_OK && iec_model_scl_edition(m) == IEC_EDITION_2,
             "scl 2007B no release");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, norev, strlen(norev)) == IEC_ERR_PARSE, "scl 2007 no revision");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, badver, strlen(badver)) == IEC_ERR_PARSE, "scl bad version");
      iec_model_destroy(m);
    }
    {
      static const char twold[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<Log/>"
          "</LN0></LDevice>"
          "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<Log/>"
          "</LN0></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      char logs[128];
      IecNode *st;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, twold, strlen(twold)) == IEC_OK, "scl two LD logs");
      st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
      expect(st != NULL, "LD0 node after LD1");
      logs[0] = 0;
      expect(m && iec_log_names(m, logs, sizeof(logs)) == IEC_OK && strstr(logs, "XLD0/LLN0") && strstr(logs, "XLD1/LLN0"),
             "two LD log names");
      expect(m && iec_log_read(m, "LLN0", logs, sizeof(logs)) == IEC_ERR_NOT_FOUND, "ambiguous log name");
      expect(m && iec_log_write(m, "XLD0/LLN0", "trip0") == IEC_OK, "write LD0 log");
      expect(m && iec_log_count(m, "XLD0/LLN0") == 1 && iec_log_count(m, "XLD1/LLN0") == 0, "LD logs stay apart");
      iec_model_destroy(m);
    }
    {
      static const char pvlan[] =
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
          "<P type=\"VLAN-ID\">1</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char pcolon[] =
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
          "<P type=\"MAC-Address\">01:0C:CD:01:00:01</P><P type=\"APPID\">0001</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char papp[] =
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
          "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">1</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char ptype[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"C\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<Address><P type=\"ip\">10.0.0.8</P></Address>"
          "</ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char pok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"C\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<Address><P type=\"IP\">10.0.0.8</P><P type=\"DNSName\">ied.example</P></Address>"
          "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
          "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
          "<P type=\"VLAN-ID\">001</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, pvlan, strlen(pvlan)) == IEC_ERR_PARSE, "vlan id schema");
      expect(m && iec_model_load_memory(m, pcolon, strlen(pcolon)) == IEC_ERR_PARSE, "mac colon schema");
      expect(m && iec_model_load_memory(m, papp, strlen(papp)) == IEC_ERR_PARSE, "appid schema");
      expect(m && iec_model_load_memory(m, ptype, strlen(ptype)) == IEC_ERR_PARSE, "p type charset");
      expect(m && iec_model_load_memory(m, pok, strlen(pok)) == IEC_OK, "p type schema ok");
      iec_model_destroy(m);
    }
    {
      static const char optb[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SVO_T\"/></LNodeType>"
          "<DOType id=\"SVO_T\" cdc=\"ORG\">"
          "<DA name=\"svOpt\" fc=\"CF\" bType=\"SvOptFlds\"/>"
          "<DA name=\"logOpt\" fc=\"SR\" bType=\"LogOptFlds\"/>"
          "<DA name=\"specV\" fc=\"ST\" bType=\"INT32\" valKind=\"Spec\"/>"
          "<DA name=\"setSrcRef\" fc=\"SP\" bType=\"VisString129\"/></DOType></DataTypeTemplates></SCL>";
      const uint8_t iv[] = {0x85, 0x01, 0x02};
      IecNode *sv, *lg, *sp;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, optb, strlen(optb)) == IEC_OK, "sv log optflds load");
      sv = m ? iec_model_find(m, "XLD0/LLN0.Mod.svOpt") : NULL;
      lg = m ? iec_model_find(m, "XLD0/LLN0.Mod.logOpt") : NULL;
      sp = m ? iec_model_find(m, "XLD0/LLN0.Mod.specV") : NULL;
      expect(sv && iec_node_bit_len(sv) == 8, "SvOptFlds 8 bit");
      expect(lg && iec_node_bit_len(lg) == 8, "LogOptFlds 8 bit");
      expect(m && iec_model_data_write(m, "XLD0", "LLN0$ST$Mod$specV", iv, sizeof(iv)) != IEC_OK, "valkind spec deny");
      expect(sp && iec_node_set_int(sp, 7) == IEC_OK, "valkind spec local");
      iec_model_destroy(m);
    }
    {
      static const char sdiok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"AnIn\"><SDI name=\"mag\" sAddr=\"io.sdi\"><DAI name=\"f\"/></SDI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"AnIn\" type=\"MV_T\"/></LNodeType>"
          "<DOType id=\"MV_T\" cdc=\"MV\"><DA name=\"mag\" fc=\"MX\" bType=\"Struct\" type=\"AV_T\" sAddr=\"io.tpl\"/><DA name=\"q\" fc=\"MX\" bType=\"Quality\"/><DA name=\"t\" fc=\"MX\" bType=\"Timestamp\"/></DOType>"
          "<DAType id=\"AV_T\"><BDA name=\"f\" bType=\"FLOAT32\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      static const char daok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\" sAddr=\"io.dai\"/></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" sAddr=\"io.tpl\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char bits0[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BitString\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char bitsn[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"ORG_T\"/></LNodeType>"
          "<DOType id=\"ORG_T\" cdc=\"ORG\">"
          "<DA name=\"nBits\" fc=\"CF\" bType=\"INT32\"><Val>16</Val></DA>"
          "<DA name=\"bits\" fc=\"ST\" bType=\"BitString\" count=\"nBits\"/>"
          "<DA name=\"setSrcRef\" fc=\"SP\" bType=\"VisString129\"/></DOType></DataTypeTemplates></SCL>";
      static const char noneext[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<Inputs><ExtRef iedName=\"None\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" "
          "intAddr=\"XLD0/LLN0.Mod.stVal\"/></Inputs>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *sd, *st, *bs;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, sdiok, strlen(sdiok)) == IEC_OK, "sdi saddr load");
      sd = m ? iec_model_find(m, "XLD0/LLN0.AnIn.mag") : NULL;
      expect(sd && strcmp(iec_node_saddr(sd), "io.sdi") == 0, "sdi saddr");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, daok, strlen(daok)) == IEC_OK, "dai override saddr");
      st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
      expect(st && strcmp(iec_node_saddr(st), "io.dai") == 0, "dai saddr override");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, bits0, strlen(bits0)) == IEC_ERR_PARSE, "bitstring no count");
      expect(m && iec_model_load_memory(m, bitsn, strlen(bitsn)) == IEC_OK, "bitstring named count");
      bs = m ? iec_model_find(m, "XLD0/LLN0.Mod.bits") : NULL;
      expect(bs && iec_node_bit_len(bs) == 16, "bitstring named width");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, noneext, strlen(noneext)) == IEC_ERR_PARSE, "extref none");
      iec_model_destroy(m);
    }
    {
      static const char tsiso[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"t\"><Val>1970-01-02T00:00:00.5Z</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char tsbad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"t\"><Val>1970-13-01T00:00:00Z</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char pempty[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<PhysConn type=\"Connection\"><P type=\"Port\"></P></PhysConn>"
          "</ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char gsenocb[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<IED name=\"Y\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\">"
          "<ConnectedAP iedName=\"X\" apName=\"S1\"><Address><P type=\"IP\">10.0.0.1</P></Address></ConnectedAP>"
          "<ConnectedAP iedName=\"Y\" apName=\"S1\"><GSE ldInst=\"LD0\"><Address>"
          "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *tn;
      uint8_t utc[8];
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, tsiso, strlen(tsiso)) == IEC_OK, "timestamp iso load");
      tn = m ? iec_model_find(m, "XLD0/LLN0.Mod.t") : NULL;
      memset(utc, 0, sizeof(utc));
      expect(tn && iec_node_get_utc(tn, utc) == IEC_OK && iec_time_to_unix(utc) == 86400u, "timestamp iso unix");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, tsbad, strlen(tsbad)) == IEC_ERR_PARSE, "timestamp iso bad");
      expect(m && iec_model_load_memory(m, pempty, strlen(pempty)) == IEC_ERR_PARSE, "physconn empty p");
      expect(m && iec_model_load_memory(m, gsenocb, strlen(gsenocb)) == IEC_ERR_PARSE, "gse missing cbName");
      iec_model_destroy(m);
    }
    {
      static const char i8ok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>12</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"INS_T\"/></LNodeType>"
          "<DOType id=\"INS_T\" cdc=\"INS\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT8\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char i8bad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>200</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"INS_T\"/></LNodeType>"
          "<DOType id=\"INS_T\" cdc=\"INS\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT8\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char u8bad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>300</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"INS_T\"/></LNodeType>"
          "<DOType id=\"INS_T\" cdc=\"INS\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT8U\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *iv;
      int32_t got = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, i8ok, strlen(i8ok)) == IEC_OK, "int8 val load");
      iv = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
      expect(iv && iec_node_get_int(iv, &got) == IEC_OK && got == 12, "int8 val");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, i8bad, strlen(i8bad)) == IEC_ERR_PARSE, "int8 val range");
      expect(m && iec_model_load_memory(m, u8bad, strlen(u8bad)) == IEC_ERR_PARSE, "int8u val range");
      iec_model_destroy(m);
    }
    {
      static const char i128[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>1180591620717411303424</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"INS_T\"/></LNodeType>"
          "<DOType id=\"INS_T\" cdc=\"INS\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT128\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char f32bad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"AnIn\"><DAI name=\"mag\"><Val>1e40</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"AnIn\" type=\"MV_T\"/></LNodeType>"
          "<DOType id=\"MV_T\" cdc=\"MV\"><DA name=\"mag\" fc=\"MX\" bType=\"FLOAT32\"/><DA name=\"q\" fc=\"MX\" bType=\"Quality\"/><DA name=\"t\" fc=\"MX\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *n128;
      uint8_t be[16];
      int i, hi = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, i128, strlen(i128)) == IEC_OK, "int128 dec load");
      n128 = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
      memset(be, 0, sizeof(be));
      expect(n128 && iec_node_get_int128(n128, be) == IEC_OK && be[7] == 0x40, "int128 2^70");
      for (i = 0; i < 16; i++)
        if (i != 7 && be[i]) hi = 1;
      expect(hi == 0, "int128 2^70 rest");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, f32bad, strlen(f32bad)) == IEC_ERR_PARSE, "float32 overflow");
      iec_model_destroy(m);
    }
    {
      static const char privbad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Private>x</Private><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char etiso[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"t\"><Val>1970-01-02T00:00:00Z</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"t\" fc=\"ST\" bType=\"EntryTime\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *et;
      uint8_t utc[8];
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, privbad, strlen(privbad)) == IEC_ERR_PARSE, "private missing type");
      expect(m && iec_model_load_memory(m, etiso, strlen(etiso)) == IEC_OK, "entrytime iso load");
      et = m ? iec_model_find(m, "XLD0/LLN0.Mod.t") : NULL;
      memset(utc, 0, sizeof(utc));
      expect(et && iec_node_get_utc(et, utc) == IEC_OK && iec_time_to_unix(utc) == 86400u, "entrytime iso unix");
      iec_model_destroy(m);
    }
    {
      static const char sbomany[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>2</Val></DAI>"
          "<DAI name=\"sboClass\"><Val>1</Val></DAI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"sboClass\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"SBO\" fc=\"CO\" bType=\"VisString129\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      int cause = 0, sel = 0;
      uint32_t owner = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, sbomany, strlen(sbomany)) == IEC_OK, "sboClass load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 3;
      expect(iec_control_select(m, "XLD0/CSWI1.Pos", 3, 0, &cause) == IEC_OK, "sboClass select");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "sboClass operate");
      expect(iec_control_selected(m, "XLD0/CSWI1.Pos", &sel, &owner) == IEC_OK && sel && owner == 3, "operate-many stays");
      cmd.bool_value = 0;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "operate-many again");
      iec_model_destroy(m);
    }
    {
      static const char pulse[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>1</Val></DAI>"
          "<SDI name=\"pulseConfig\"><DAI name=\"cmdQual\"><Val>0</Val></DAI>"
          "<DAI name=\"onDur\"><Val>50</Val></DAI>"
          "<DAI name=\"offDur\"><Val>10</Val></DAI>"
          "<DAI name=\"numPls\"><Val>1</Val></DAI></SDI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"pulseConfig\" fc=\"CF\" bType=\"Struct\" type=\"Pulse_T\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DAType id=\"Pulse_T\">"
          "<BDA name=\"cmdQual\" bType=\"INT32\"/>"
          "<BDA name=\"onDur\" bType=\"INT32U\"/>"
          "<BDA name=\"offDur\" bType=\"INT32U\"/>"
          "<BDA name=\"numPls\" bType=\"INT32U\"/>"
          "</DAType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      IecNode *st;
      int cause = 0, bv = -1;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, pulse, strlen(pulse)) == IEC_OK, "pulseConfig load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "pulse operate");
      st = m ? iec_model_find(m, "XLD0/CSWI1.Pos.stVal") : NULL;
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 1, "pulse on");
      iec_control_tick(m, iec_mono_ms() + 60);
      bv = -1;
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "pulse off");
      iec_model_destroy(m);
    }
    {
      uint32_t nent = 99;
      m = iec_model_create();
      expect(m && iec_log_write(m, "LLN0", "one") == IEC_OK, "log write");
      expect(m && iec_log_status(m, "LLN0", &nent) == IEC_OK && nent == 1, "log status 1");
      expect(m && iec_log_clear(m, "LLN0") == IEC_OK, "log clear");
      nent = 99;
      expect(m && iec_log_status(m, "LLN0", &nent) == IEC_OK && nent == 0, "log status 0");
      iec_model_destroy(m);
    }
    {
      static const char tmo[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>3</Val></DAI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Origin_T\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "<BDA name=\"operTm\" bType=\"Timestamp\"/>"
          "</DAType>"
          "<DAType id=\"Origin_T\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      IecNode *st;
      int pending = 0, bv = 1, cause = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, tmo, strlen(tmo)) == IEC_OK, "time operate load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      cmd.oper_tm_valid = 1;
      iec_time_from_unix(0x7fffffffu, 0, 0, cmd.oper_tm);
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "time operate queue");
      expect(iec_control_timed(m, "XLD0/CSWI1.Pos", &pending) == IEC_OK && pending == 1, "time operate pending");
      st = m ? iec_model_find(m, "XLD0/CSWI1.Pos.stVal") : NULL;
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "time operate not yet");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_COMMAND_IN_EXECUTION,
             "time operate busy");
      expect(iec_control_cancel(m, "XLD0/CSWI1.Pos", 1, &cause) == IEC_OK, "time operate cancel");
      expect(iec_control_timed(m, "XLD0/CSWI1.Pos", &pending) == IEC_OK && pending == 0, "time operate aborted");
      iec_model_destroy(m);
    }
    {
      static const char notimer[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><ReadWrite/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>1</Val></DAI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Origin_T\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "<BDA name=\"operTm\" bType=\"Timestamp\"/>"
          "</DAType>"
          "<DAType id=\"Origin_T\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      int cause = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, notimer, strlen(notimer)) == IEC_OK, "no timer load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      cmd.oper_tm_valid = 1;
      iec_time_from_unix(0x7fffffffu, 0, 0, cmd.oper_tm);
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK && cause == IEC_CAUSE_NOT_SUPPORTED,
             "no TimerActivatedControl");
      iec_model_destroy(m);
    }
    {
      static const char vimp[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Ind\"><DAI name=\"stVal\" valImport=\"true\"><Val>true</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Ind\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" valImport=\"true\">"
          "<Val>true</Val></DA><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char vimpbad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Ind\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" valImport=\"maybe\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *st;
      int bv = 1;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, vimp, strlen(vimp)) == IEC_OK, "valImport load");
      st = m ? iec_model_find(m, "XLD0/LLN0.Ind.stVal") : NULL;
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "valImport ignores Val");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, vimpbad, strlen(vimpbad)) == IEC_ERR_PARSE, "valImport bad");
      iec_model_destroy(m);
    }
    {
      static const char opto[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\">"
          "<DAI name=\"ctlModel\"><Val>3</Val></DAI>"
          "<DAI name=\"operTimeout\"><Val>50</Val></DAI>"
          "</DOI></LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"operTimeout\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Origin_T\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "<DAType id=\"Origin_T\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      IecNode *st;
      int bv = 9;
      int cause = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, opto, strlen(opto)) == IEC_OK, "operTimeout load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "operTimeout operate");
      st = m ? iec_model_find(m, "XLD0/CSWI1.Pos.stVal") : NULL;
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "operTimeout stVal stays");
      expect(st && iec_node_set_bool(st, 1) == IEC_OK, "operTimeout process follows");
      iec_control_tick(m, iec_mono_ms() + 1); /* 过程值跟上后结束等待 */
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 0;
      cmd.client_id = 1;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "operTimeout operate again");
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 1, "operTimeout wait still");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_COMMAND_IN_EXECUTION,
             "operTimeout busy");
      expect(iec_control_cancel(m, "XLD0/CSWI1.Pos", 1, &cause) == IEC_OK, "operTimeout cancel");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "operTimeout after cancel");
      iec_control_tick(m, iec_mono_ms() + 60); /* 超时发 LastApplError */
      iec_model_destroy(m);
    }
    {
      static const char lcbld[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" fc=\"ST\"/></DataSet>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"Hist\" ldInst=\"LD1\" lnClass=\"LLN0\"/>"
          "</LN0></LDevice>"
          "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<Log name=\"Hist\"/>"
          "</LN0></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char lcbmiss[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" fc=\"ST\"/></DataSet>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"Hist\" ldInst=\"LD9\" lnClass=\"LLN0\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      uint32_t nent = 9;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, lcbld, strlen(lcbld)) == IEC_OK, "lcb ldInst load");
      expect(m && iec_log_status(m, "XLD1/Hist", &nent) == IEC_OK && nent == 0, "lcb log on LD1");
      expect(m && iec_log_status(m, "XLD0/Hist", &nent) != IEC_OK, "lcb log not on LD0");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, lcbmiss, strlen(lcbmiss)) == IEC_ERR_PARSE, "lcb ldInst missing");
      iec_model_destroy(m);
    }
    {
      static const char blk[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>1</Val></DAI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\">"
          "<DO name=\"Pos\" type=\"SPC_T\"/>"
          "<DO name=\"CmdBlk\" type=\"SPCST_T\"/>"
          "<DO name=\"BlkOpn\" type=\"SPCST_T\"/>"
          "<DO name=\"BlkCls\" type=\"SPCST_T\"/>"
          "</LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DOType id=\"SPCST_T\" cdc=\"SPC\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"blkEna\" fc=\"BL\" bType=\"BOOLEAN\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Origin_T\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "<DAType id=\"Origin_T\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      IecNode *n;
      int cause = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, blk, strlen(blk)) == IEC_OK, "ctl block load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      n = m ? iec_model_find(m, "XLD0/CSWI1.CmdBlk.stVal") : NULL;
      expect(n && iec_node_set_bool(n, 1) == IEC_OK, "CmdBlk on");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_BLOCKED_BY_COMMAND,
             "CmdBlk operate");
      expect(n && iec_node_set_bool(n, 0) == IEC_OK, "CmdBlk off");
      n = m ? iec_model_find(m, "XLD0/CSWI1.BlkCls.stVal") : NULL;
      expect(n && iec_node_set_bool(n, 1) == IEC_OK, "BlkCls on");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_BLOCKED_BY_INTERLOCKING,
             "BlkCls close");
      n = m ? iec_model_find(m, "XLD0/CSWI1.Pos.stVal") : NULL;
      expect(n && iec_node_set_bool(n, 1) == IEC_OK, "pos closed before open");
      cmd.bool_value = 0;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "BlkCls still opens");
      n = m ? iec_model_find(m, "XLD0/CSWI1.BlkOpn.stVal") : NULL;
      expect(n && iec_node_set_bool(n, 1) == IEC_OK, "BlkOpn on");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_BLOCKED_BY_INTERLOCKING,
             "BlkOpn open");
      expect(n && iec_node_set_bool(n, 0) == IEC_OK, "BlkOpn off");
      n = m ? iec_model_find(m, "XLD0/CSWI1.Pos.blkEna") : NULL;
      expect(n && iec_node_set_bool(n, 1) == IEC_OK, "blkEna on");
      cmd.bool_value = 1;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_BLOCKED_BY_COMMAND,
             "blkEna operate");
      iec_model_destroy(m);
    }
    {
      static const char sbow[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>4</Val></DAI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"SBOw\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Origin_T\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "<DAType id=\"Origin_T\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      int cause = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, sbow, strlen(sbow)) == IEC_OK, "ctlNum load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_SELECT;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      cmd.ctl_num = 7;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "ctlNum select");
      cmd.service = IEC_CTL_OPERATE;
      cmd.ctl_num = 8;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_INCONSISTENT_PARAMETERS,
             "ctlNum mismatch");
      cmd.ctl_num = 7;
      cmd.test = 1;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_BLOCKED_BY_MODE,
             "ctlNum test mismatch");
      cmd.test = 0;
      cmd.or_cat = 2;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_INCONSISTENT_PARAMETERS,
             "origin mismatch");
      cmd.or_cat = 0;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "ctlNum operate");
      cmd.service = IEC_CTL_SELECT;
      cmd.ctl_num = 7;
      cmd.test = 0;
      cmd.or_cat = 0;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "cancel select");
      cmd.service = IEC_CTL_CANCEL;
      cmd.ctl_num = 9;
      expect(iec_control_cancel_cmd(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_INCONSISTENT_PARAMETERS,
             "cancel ctlNum mismatch");
      cmd.ctl_num = 7;
      cmd.bool_value = 0;
      expect(iec_control_cancel_cmd(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_INCONSISTENT_PARAMETERS,
             "cancel ctlVal mismatch");
      cmd.bool_value = 1;
      expect(iec_control_cancel_cmd(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "cancel match");
      cmd.service = IEC_CTL_SELECT;
      cmd.or_cat = 9;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK, "orCat range");
      cmd.or_cat = 0;
      cmd.or_len = 65;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK, "orIdent cap");
      cmd.or_len = 0;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "origin ok");
      cmd.service = IEC_CTL_CANCEL;
      expect(iec_control_cancel_cmd(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "origin cancel");
      cmd.service = IEC_CTL_SELECT;
      cmd.ctl_num = 7;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "sboTimeout select");
      iec_control_tick(m, iec_mono_ms());
      iec_control_tick(m, iec_mono_ms() + 40000);
      {
        int sel = 1;
        IecTrk trk;
        expect(iec_control_selected(m, "XLD0/CSWI1.Pos", &sel, NULL) == IEC_OK && sel == 0, "sboTimeout deselect");
        expect(iec_trk_last(m, &trk) == IEC_OK && trk.error && trk.add_cause == IEC_CAUSE_TIME_LIMIT_OVER,
               "sboTimeout trk");
        expect(trk.bool_valid && trk.bool_value == 1 && trk.ctl_num == 7, "sboTimeout ctlVal");
      }
      cmd.service = IEC_CTL_OPERATE;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_OBJECT_NOT_SELECTED,
             "sboTimeout operate");
      iec_model_destroy(m);
    }
    {
      static const char nods[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<GSEControl name=\"gcb\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, nods, strlen(nods)) == IEC_OK, "gse no datSet load");
      expect(m && iec_goose_enabled(m, 0) == 0, "gse no datSet off");
      expect(m && iec_goose_enable(m, 0, 1) == IEC_ERR_STATE, "gse no datSet enable");
      iec_model_destroy(m);
    }
  }
  {
    static const char emptyds[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupip[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
        "<Address><P type=\"IP\">10.0.0.1</P><P type=\"IP\">10.0.0.2</P></Address>"
        "</ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char emptyaddr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
        "<Address/></ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupcli[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"ur\" datSet=\"ds\" confRev=\"1\"><OptFields/>"
        "<RptEnabled max=\"1\">"
        "<ClientLN iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "<ClientLN iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "</RptEnabled></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char twoin[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs/><Inputs/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badred[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\" redProt=\"bogus\"/>"
        "</SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badpct[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
        "<PhysConn type=\"connection\"/>"
        "</ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char otherds[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<ReportControl name=\"ur\" datSet=\"ds\" confRev=\"1\"><OptFields/><RptEnabled max=\"1\"/></ReportControl>"
        "</LN0>"
        "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"GGIO\" lnInst=\"1\" doName=\"Ind1\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Ind1\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char sameds[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN0>"
        "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"GGIO\" lnInst=\"1\" doName=\"Ind1\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Ind1\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptyds, strlen(emptyds)) == IEC_ERR_PARSE, "scl empty DataSet");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupip, strlen(dupip)) == IEC_ERR_PARSE, "scl duplicate Address P");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptyaddr, strlen(emptyaddr)) == IEC_ERR_PARSE, "scl empty Address");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupcli, strlen(dupcli)) == IEC_ERR_PARSE, "scl duplicate ClientLN");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, twoin, strlen(twoin)) == IEC_ERR_PARSE, "scl two Inputs");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badred, strlen(badred)) == IEC_ERR_PARSE, "scl redProt");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badpct, strlen(badpct)) == IEC_ERR_PARSE, "scl PhysConn type");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, otherds, strlen(otherds)) == IEC_ERR_PARSE, "scl datSet other LN");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, sameds, strlen(sameds)) == IEC_OK, "scl same ds two LN");
    iec_model_destroy(m);
  }
  {
    static const char nosmv[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char emptyin[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char longid[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" "
        "appID=\"XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badiedn[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\">"
        "<IEDName ldInst=\"bad-ld\">SUB1</IEDName></GSEControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char lcbdef[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<Log name=\"LLN0\"/>"
        "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char lcboff[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<Log name=\"LLN0\"/>"
        "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\" reasonCode=\"false\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badlcb[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<Log name=\"LLN0\"/>"
        "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\" lnClass=\"lln0\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    IecLcbInfo lb;
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nosmv, strlen(nosmv)) == IEC_ERR_PARSE, "scl sv no SmvOpts");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptyin, strlen(emptyin)) == IEC_ERR_PARSE, "scl empty Inputs");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, longid, strlen(longid)) == IEC_ERR_PARSE, "scl appID long");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badiedn, strlen(badiedn)) == IEC_ERR_PARSE, "scl IEDName ldInst");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, lcbdef, strlen(lcbdef)) == IEC_OK &&
               iec_lcb_info(m, 0, &lb) == IEC_OK && lb.optflds == 1u,
           "scl lcb reasonCode default");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, lcboff, strlen(lcboff)) == IEC_OK &&
               iec_lcb_info(m, 0, &lb) == IEC_OK && lb.optflds == 0u,
           "scl lcb reasonCode off");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badlcb, strlen(badlcb)) == IEC_ERR_PARSE, "scl lcb lnClass");
    iec_model_destroy(m);
  }
  {
    static const char nosg[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<SettingControl actSG=\"1\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nocl[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char noinst[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nold[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nocomm[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication/>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nocap[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"/></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nodot[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nosg, strlen(nosg)) == IEC_ERR_PARSE, "scl SettingControl no numOfSGs");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nocl, strlen(nocl)) == IEC_ERR_PARSE, "scl LN0 no lnClass");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, noinst, strlen(noinst)) == IEC_ERR_PARSE, "scl LN0 no inst");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nold, strlen(nold)) == IEC_ERR_PARSE, "scl Server no LDevice");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nocomm, strlen(nocomm)) == IEC_ERR_PARSE, "scl Communication empty");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nocap, strlen(nocap)) == IEC_ERR_PARSE, "scl SubNetwork no ConnectedAP");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nodot, strlen(nodot)) == IEC_ERR_PARSE, "scl templates no DOType");
    iec_model_destroy(m);
  }
  {
    static const char gsse[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GSSE max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char yesno[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GetDirectory/><ReadWrite/><GetCBValues/><ConfReportControl max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"ur\" datSet=\"ds\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bufbad[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\" bufMode=\"unbuffered\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, gsse, strlen(gsse)) == IEC_ERR_PARSE, "scl gsse");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, yesno, strlen(yesno)) == IEC_OK, "scl yesno");
    expect(m && (iec_model_services(m) & IEC_SVC_GETDIR) && (iec_model_services(m) & IEC_SVC_RW) &&
               (iec_model_services(m) & IEC_SVC_GETCB) && !(iec_model_services(m) & IEC_SVC_TIMER),
           "scl yesno bits");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bufbad, strlen(bufbad)) == IEC_ERR_PARSE, "scl bufMode unbuffered");
    iec_model_destroy(m);
  }
  {
    static const char longln[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"32\"/>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
        "<LN lnClass=\"GGIO\" inst=\"123456789012345678901234567890\" lnType=\"GGIO_T\" prefix=\"ABCDEFGHIJ\"/>"
        "</LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badrate[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SMVsc max=\"1\"/><SMVSettings><SmpRate>80</SmpRate></SMVSettings></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"96\" nofASDU=\"1\" confRev=\"1\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char longdo[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"32\"/>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod012345678901234567890123456789\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, longln, strlen(longln)) == IEC_ERR_PARSE, "scl nameLength");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, longdo, strlen(longdo)) == IEC_ERR_PARSE, "scl nameLength do");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badrate, strlen(badrate)) == IEC_ERR_PARSE, "scl smpRate not listed");
    iec_model_destroy(m);
  }
  {
    static const char okdo[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod012345678\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char schemado[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod0123456789\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char schemads[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds0123456789012345678901234567890\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char schemacb[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"rcb012345678901234567890123456789\" datSet=\"ds\" confRev=\"1\" buffered=\"false\">"
        "<TrgOps dchg=\"true\"/><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char schemalog[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Log name=\"log012345678901234567890123456789\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char schemaap[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S01234567890123456789012345678901\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, okdo, strlen(okdo)) == IEC_OK, "scl schema do 12");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, schemado, strlen(schemado)) == IEC_ERR_PARSE, "scl schema do 13");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, schemads, strlen(schemads)) == IEC_ERR_PARSE, "scl schema dataset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, schemacb, strlen(schemacb)) == IEC_ERR_PARSE, "scl schema cb");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, schemalog, strlen(schemalog)) == IEC_ERR_PARSE, "scl schema log");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, schemaap, strlen(schemaap)) == IEC_ERR_PARSE, "scl schema ap");
    iec_model_destroy(m);
  }
  {
    static const char badass[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "<Association kind=\"other\" iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badbr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><BitRate>0</BitRate>"
        "<ConnectedAP iedName=\"X\" apName=\"S1\"><Address><P type=\"IP\">10.0.0.1</P></Address></ConnectedAP>"
        "</SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badass, strlen(badass)) == IEC_ERR_PARSE, "scl association kind");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badbr, strlen(badbr)) == IEC_ERR_PARSE, "scl bitrate 0");
    iec_model_destroy(m);
  }
}

