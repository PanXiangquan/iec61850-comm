/* test_main.c：多定值组、报告、日志与认证。 */
/* NumOfSG 大于 8 时，第 9 组仍能编辑、确认和激活。 */
static void test_sg_many(const char *path) {
  FILE *fp;
  char *xml;
  char *hit;
  long sz;
  IecModel *m;
  IecNode *n;
  int v = -1;
  fp = fopen(path, "rb");
  expect(fp != NULL, "sg many open");
  if (!fp) return;
  if (fseek(fp, 0, SEEK_END) != 0) {
    fclose(fp);
    expect(0, "sg many seek");
    return;
  }
  sz = ftell(fp);
  rewind(fp);
  xml = (char *)malloc((size_t)sz + 1);
  expect(xml != NULL && sz > 0, "sg many buf");
  if (!xml || sz <= 0) {
    free(xml);
    fclose(fp);
    return;
  }
  if (fread(xml, 1, (size_t)sz, fp) != (size_t)sz) {
    free(xml);
    fclose(fp);
    expect(0, "sg many read");
    return;
  }
  xml[sz] = 0;
  fclose(fp);
  hit = strstr(xml, "numOfSGs=\"2\"");
  expect(hit != NULL, "sg many attr");
  if (hit) hit[10] = '9';
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, xml, strlen(xml)) == IEC_OK, "load 9 sg");
  free(xml);
  if (!m) return;
  expect(iec_sg_count(m) == 9, "nine groups");
  expect(iec_sg_select_edit(m, 9) == IEC_OK, "edit group 9");
  expect(iec_sg_set_bool(m, "DEMOLD0/LLN0.SetA.setVal", 1) == IEC_OK, "set se group 9");
  expect(iec_sg_confirm(m) == IEC_OK, "confirm group 9");
  expect(iec_sg_select_active(m, 9) == IEC_OK, "active group 9");
  expect(iec_sg_get_bool(m, "DEMOLD0/LLN0.SetA.setVal", &v) == IEC_OK && v == 1, "group 9 value");
  n = iec_model_find(m, "DEMOLD0/LLN0.SetA.setVal");
  expect(n && iec_node_get_bool(n, &v) == IEC_OK && v == 1, "node group 9");
  expect(iec_sg_select_active(m, 1) == IEC_OK, "back group 1");
  expect(iec_sg_get_bool(m, "DEMOLD0/LLN0.SetA.setVal", &v) == IEC_OK && v == 0, "group 1 unchanged");
  expect(iec_sg_select_active(m, 10) != IEC_OK, "group 10 rejected");
  iec_model_destroy(m);
}

#ifdef _WIN32
/* 服务端线程，循环 poll，直到 request_stop。 */
static unsigned __stdcall serve(void *p) {
  IecServer *s = (IecServer *)p;
  while (iec_server_running(s)) iec_server_poll(s, 30);
  return 0;
}
#else
/* 服务端线程，循环 poll，直到 request_stop。 */
static void *serve(void *p) {
  IecServer *s = (IecServer *)p;
  while (iec_server_running(s)) iec_server_poll(s, 30);
  return NULL;
}
#endif

/* 两条缓冲里，同步到最旧的 EntryID 后只剩一条，清空后没有。 */
static void test_report_sync(const char *path) {
  IecModel *m = NULL;
  IecNode *n;
  int i, br = -1;
  uint8_t id[8];
  if (load(path, &m) != IEC_OK) return;
  for (i = 0; i < iec_report_count(m); i++)
    if (iec_report_buffered(m, i)) { br = i; break; }
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  iec_node_set_bool(n, 1);
  iec_node_set_bool(n, 0);
  expect(iec_report_buffered_count(m, br) == 2, "two entries");
  expect(iec_report_head_entry(m, br, id) == IEC_OK, "head entry");
  expect(iec_report_sync(m, br, id) == IEC_OK, "sync");
  expect(iec_report_buffered_count(m, br) == 1, "older entry dropped");
  expect(iec_report_purge(m, br) == IEC_OK, "purge");
  expect(iec_report_buffered_count(m, br) == 0, "buffer empty");
  iec_model_destroy(m);
}

/* 分段报告：两个成员分成两段，第一段不把整条从缓冲里拿掉。 */
static void test_report_segment(const char *path) {
  IecModel *m = NULL;
  int i, seg = -1;
  uint8_t buf[1024];
  size_t len = 0;
  if (load(path, &m) != IEC_OK) return;
  for (i = 0; i < iec_report_count(m); i++) {
    const char *id = iec_report_id(m, i);
    if (id && strstr(id, "$RP$seg")) seg = i;
  }
  expect(seg >= 0, "seg report");
  expect(iec_report_enable(m, seg, 1, 1) == IEC_OK, "enable seg");
  expect(iec_report_set_segment_max(m, seg, 1) == IEC_OK, "tiny segment");
  expect(iec_report_gi(m, seg) == IEC_OK, "gi seg");
  expect(iec_report_buffered_count(m, seg) == 1, "one entry");
  expect(iec_report_encode(m, seg, buf, sizeof(buf), &len) == IEC_OK, "first segment");
  {
    IecRptPdu rp;
    uint8_t data[256];
    size_t dn = 0;
    memset(&rp, 0, sizeof(rp));
    expect(iec_report_parse(buf, len, &rp, data, sizeof(data), &dn) == IEC_OK, "parse seg0");
    expect((rp.optflds & IEC_RPT_SEGMENT) != 0 && rp.sub_sq == 0 && rp.more_seg, "subseq 0 more");
  }
  {
    IecRptPdu acc;
    uint8_t all[512];
    size_t an = 0;
    uint8_t first[1024];
    size_t flen = len;
    memcpy(first, buf, len);
    memset(&acc, 0, sizeof(acc));
    expect(iec_report_reasm(&acc, all, sizeof(all), &an, first, flen) == IEC_OK && acc.sub_sq == 0 && acc.more_seg,
           "reasm seg0");
    expect(iec_report_buffered_count(m, seg) == 1, "rest stays");
    expect(iec_report_encode(m, seg, buf, sizeof(buf), &len) == IEC_OK, "second segment");
    {
      IecRptPdu rp;
      uint8_t data[256];
      size_t dn = 0;
      memset(&rp, 0, sizeof(rp));
      expect(iec_report_parse(buf, len, &rp, data, sizeof(data), &dn) == IEC_OK, "parse seg1");
      expect((rp.optflds & IEC_RPT_SEGMENT) != 0 && rp.sub_sq == 1 && !rp.more_seg, "subseq 1 last");
    }
    expect(iec_report_reasm(&acc, all, sizeof(all), &an, buf, len) == IEC_OK && acc.sub_sq == 1 && !acc.more_seg &&
               an > 0,
           "reasm seg1");
  }
  expect(iec_report_buffered_count(m, seg) == 0, "entry done");
  expect(iec_report_set_segment_max(m, seg, 0) == IEC_OK, "default segment");
  expect(iec_report_gi(m, seg) == IEC_OK, "gi fits");
  expect(iec_report_encode(m, seg, buf, sizeof(buf), &len) == IEC_OK, "one segment");
  expect(iec_report_buffered_count(m, seg) == 0, "no remainder");
  iec_model_destroy(m);
}

/* 服务端把使能后的报告放进 MMS 信息报告。使能、EntryID 和清空走写请求。 */
static void test_report_wire(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  IecNode *n;
  int i, br = -1;
  uint8_t buf[2048];
  uint8_t id[8];
  size_t len = 0;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  for (i = 0; i < iec_report_count(m); i++)
    if (iec_report_buffered(m, i)) { br = i; break; }
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  iec_node_set_bool(n, 1);
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "report listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "report thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "report thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_set_osi(c, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "report client osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "report associate");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 1) == IEC_OK, "mms rptena");
  {
    uint8_t own[64];
    size_t on = 0;
    memset(own, 0, sizeof(own));
    expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$BR$brcb01$Owner", own, sizeof(own), &on) == IEC_OK &&
               (on == 4 || on == 16),
           "mms owner ipv4/ipv6");
  }
  expect(iec_client_read_report(c, buf, sizeof(buf), &len) == IEC_OK, "information report");
  if (c && iec_client_last_error(c)[0] && len == 0) fprintf(stderr, "report: %s\n", iec_client_last_error(c));
  expect(len > 4 && buf[0] == 0xA3, "unconfirmed tag");
  expect(memmem_id(buf, len, "RPT"), "list name RPT");
  expect(memmem_id(buf, len, iec_report_id(m, br)), "rpt id on wire");
  expect(iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01", 0xdeu) == IEC_ERR_REJECT, "optflds locked");
  expect(iec_client_report_purge(c, "DEMOLD0", "LLN0$BR$brcb01") != IEC_OK, "purge locked");
  {
    uint8_t zid[8];
    memset(zid, 0, sizeof(zid));
    expect(iec_client_report_sync(c, "DEMOLD0", "LLN0$BR$brcb01", zid) != IEC_OK, "entry locked");
  }
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 0) == IEC_OK, "mms disable");
  expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", 0) == IEC_OK, "mms set 0");
  expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", 1) == IEC_OK, "mms set 1");
  expect(iec_report_buffered_count(m, br) == 2, "two while disabled");
  expect(iec_report_head_entry(m, br, id) == IEC_OK, "head entry");
  expect(iec_client_report_sync(c, "DEMOLD0", "LLN0$BR$brcb01", id) == IEC_OK, "mms entry");
  expect(iec_report_buffered_count(m, br) == 1, "synced over mms");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$PurgeBuf", 1) == IEC_OK, "mms purge");
  expect(iec_report_buffered_count(m, br) == 0, "purged over mms");
  {
    uint32_t u = 0, bits = 0;
    int rv = 0;
    char text[160];
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$BR$brcb01$ConfRev", &u) == IEC_OK && u == 1, "conf rev");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$BR$brcb01$OptFlds", &bits) == IEC_OK && bits == 0xdeu, "optflds");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$BR$brcb01$TrgOps", &bits) == IEC_OK && bits == 0x26u, "trgops");
    expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$BR$brcb01$DatSet", text, sizeof(text)) == IEC_OK &&
               strstr(text, "dsMeas") != NULL,
           "datset");
    expect(iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01", 0x8eu) == IEC_OK, "write opt");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$BR$brcb01$OptFlds", &bits) == IEC_OK && bits == 0x8eu, "opt stored");
    expect(iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01$OptFlds", 0xdeu) == IEC_OK, "restore opt");
    expect(iec_client_report_buftm(c, "DEMOLD0", "LLN0$BR$brcb01", 60000) == IEC_OK, "write buftm");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$BR$brcb01$BufTm", &u) == IEC_OK && u == 60000u, "buftm");
    expect(iec_client_report_rptid(c, "DEMOLD0", "LLN0$BR$brcb01", "BR1") == IEC_OK, "write rptid");
    expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$BR$brcb01$RptID", text, sizeof(text)) == IEC_OK &&
               strcmp(text, "BR1") == 0,
           "rptid");
    {
      char long_id[130];
      IecRcbInfo ri;
      memset(long_id, 'R', 129);
      long_id[129] = 0;
      memset(&ri, 0, sizeof(ri));
      expect(iec_client_report_rptid(c, "DEMOLD0", "LLN0$BR$brcb01", long_id) == IEC_OK, "write rptid 129");
      expect(iec_client_get_rcb(c, "DEMOLD0", "LLN0$BR$brcb01", &ri) == IEC_OK && strcmp(ri.rpt_id, long_id) == 0,
             "get rcb rptid 129");
      expect(iec_client_report_rptid(c, "DEMOLD0", "LLN0$BR$brcb01", "BR1") == IEC_OK, "restore rptid");
    }
    {
      char id130[131];
      memset(id130, 'R', 130);
      id130[130] = 0;
      expect(iec_client_report_rptid(c, "DEMOLD0", "LLN0$BR$brcb01", id130) == IEC_ERR_ARG, "rptid 130");
    }
    expect(iec_client_report_datset(c, "DEMOLD0", "LLN0$BR$brcb01", "none") != IEC_OK, "bad datset");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$RP$urcb01$Resv", 1) == IEC_OK, "reserve");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$RP$urcb01$Resv", &rv) == IEC_OK && rv == 1, "reserved");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$RP$urcb01$Resv", 0) == IEC_OK, "release");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 1) == IEC_OK, "enable again");
    expect(iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01", 0xdeu) != IEC_OK, "opt locked");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 0) == IEC_OK, "disable again");
    expect(iec_client_report_trgops(c, "DEMOLD0", "LLN0$BR$brcb01", 0x16u) == IEC_OK, "write trg");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$BR$brcb01$TrgOps", &bits) == IEC_OK && bits == 0x16u, "trg stored");
    expect(iec_client_report_trgops(c, "DEMOLD0", "LLN0$GO$gcb", 0x16u) != IEC_OK, "trg not goose");
    expect(iec_client_report_buftm(c, "DEMOLD0", "LLN0$GO$gcb", 1) != IEC_OK, "buftm not goose");
    expect(iec_client_report_intgpd(c, "DEMOLD0", "LLN0$BR$brcb01", 20) == IEC_OK, "write intg");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$BR$brcb01$IntgPd", &u) == IEC_OK && u == 20u, "intg");
    expect(iec_client_report_intgpd(c, "DEMOLD0", "LLN0$BR$brcb01$IntgPd", 20) == IEC_OK, "intg path");
  }
  iec_client_destroy(c);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_node_set_bool(n, 0);
  iec_node_set_bool(n, 1);
  expect(iec_report_buffered_count(m, br) == 1, "buftm merges");
  expect(iec_report_purge(m, br) == IEC_OK, "purge merged");
  expect(iec_report_enable(m, br, 1, 1) == IEC_OK, "enable for integrity");
  iec_report_tick(m, 0);
  iec_report_tick(m, 50);
  expect(iec_report_buffered_count(m, br) == 1, "integrity report");
  expect(iec_report_encode(m, br, buf, sizeof(buf), &len) == IEC_OK, "encode integrity");
  {
    const uint8_t reason[] = {0x84, 0x82, 0x00, 0x02, 0x02, 0x08};
    expect(find_pat(buf, len, reason, sizeof(reason)), "integrity reason");
  }
  iec_model_destroy(m);
}

/* 一份 Journal 满 4096 条后丢掉最旧一条，剩下的 EntryID 不变。 */
static void test_log_wrap(void) {
  IecModel *m;
  char t[16];
  char *buf;
  int i;
  uint8_t after2[4] = {0, 0, 0, 2};
  m = iec_model_create();
  expect(m != NULL, "wrap model");
  if (!m) return;
  buf = (char *)malloc(65536);
  expect(buf != NULL, "wrap buf");
  if (!buf) {
    iec_model_destroy(m);
    return;
  }
  for (i = 0; i < 4098; i++) {
    snprintf(t, sizeof(t), "e%d", i);
    if (iec_log_write(m, "WRAP", t) != IEC_OK) {
      expect(0, "wrap write");
      break;
    }
  }
  expect(iec_log_count(m, "WRAP") == 4096, "wrap cap");
  expect(iec_log_read(m, "WRAP", buf, 65536) == IEC_OK, "wrap read");
  expect(strncmp(buf, "e2\n", 3) == 0, "wrap drop first");
  expect(strstr(buf, "e4097") != NULL, "wrap last");
  expect(iec_log_after(m, "WRAP", after2, 4, buf, 65536) == IEC_OK && strncmp(buf, "e3\n", 3) == 0,
         "wrap after eid 2");
  expect(iec_log_clear(m, "WRAP") == IEC_OK && iec_log_count(m, "WRAP") == 0, "wrap clear");
  expect(iec_log_write(m, "WRAP", "again") == IEC_OK, "wrap again");
  expect(iec_log_after(m, "WRAP", after2, 4, buf, 65536) == IEC_OK && buf[0] == 0, "wrap after clear");
  free(buf);
  iec_model_destroy(m);
}

/* 文件和 Journal 份数到上限后，新名字失败；同名文件仍可覆盖。 */
static void test_store_cap(void) {
  IecModel *m;
  char nm[16];
  int i;
  m = iec_model_create();
  expect(m != NULL, "cap model");
  if (!m) return;
  for (i = 0; i < 256; i++) {
    snprintf(nm, sizeof(nm), "f%d", i);
    if (iec_file_add(m, nm, "x", 1) != IEC_OK) {
      expect(0, "cap file fill");
      break;
    }
  }
  expect(iec_file_count(m) == 256, "cap file count");
  expect(iec_file_add(m, "f256", "x", 1) == IEC_ERR_NOMEM, "cap file full");
  expect(iec_file_add(m, "f0", "yy", 2) == IEC_OK, "cap file overwrite");
  for (i = 0; i < 256; i++) {
    snprintf(nm, sizeof(nm), "L%d", i);
    if (iec_log_write(m, nm, "a") != IEC_OK) {
      expect(0, "cap log fill");
      break;
    }
  }
  expect(iec_log_write(m, "L256", "a") == IEC_ERR_STATE, "cap log full");
  expect(iec_log_write(m, "L0", "b") == IEC_OK, "cap log append");
  iec_model_destroy(m);
}

/* 关联断开后放开 URCB、选择、USVCB 和编辑组；BRCB 预留仍保留。 */
static void test_assoc_lost(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  int ur = -1, br = -1, i, n, sel = 0, on = 0;
  int32_t left = 0;
  char item[160];
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  for (i = 0; i < iec_report_count(m); i++) {
    item[0] = 0;
    if (iec_report_item(m, i, item, sizeof(item)) != IEC_OK) continue;
    if (strcmp(item, "LLN0$RP$urcb01") == 0) ur = i;
    if (strcmp(item, "LLN0$BR$brcb01") == 0) br = i;
  }
  expect(ur >= 0 && br >= 0, "assoc lost rcb index");
  expect(iec_node_set_int(iec_model_find(m, "DEMOLD0/CSWI1.Pos.ctlModel"), 2) == IEC_OK, "assoc lost sbo");
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "assoc lost listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "assoc lost thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "assoc lost thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "assoc lost osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "assoc lost connect");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$RP$urcb01$RptEna", 1) == IEC_OK, "assoc lost urcb ena");
  expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$BR$brcb01", 5) == IEC_OK, "assoc lost brcb resv");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 1) == IEC_OK, "assoc lost brcb ena");
  expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 2) == IEC_OK, "assoc lost ctl sbo");
  {
    char sbo[160];
    sbo[0] = 0;
    expect(iec_client_select(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", sbo, sizeof(sbo)) == IEC_OK, "assoc lost select");
  }
  expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$US$usvcb", 0) == IEC_OK, "assoc lost usvcb stop");
  expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$US$usvcb", 1) == IEC_OK, "assoc lost usvcb resv");
  expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$US$usvcb", 1) == IEC_OK, "assoc lost usvcb start");
  expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$SP$SGCB", 8) == IEC_OK, "assoc lost sg resv");
  expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "assoc lost edit sg");
  expect(iec_client_release(c) == IEC_OK, "assoc lost conclude");
  iec_client_destroy(c);
  for (n = 0; n < 100; n++) {
    if (ur >= 0 && !iec_report_enabled(m, ur) && br >= 0 && !iec_report_enabled(m, br)) break;
#ifdef _WIN32
    Sleep(20);
#else
    usleep(20000);
#endif
  }
  expect(ur >= 0 && iec_report_enabled(m, ur) == 0, "assoc lost urcb off");
  expect(ur >= 0 && iec_report_reserved(m, ur, &left) == IEC_OK && left == 0, "assoc lost urcb free");
  expect(br >= 0 && iec_report_enabled(m, br) == 0, "assoc lost brcb off");
  expect(br >= 0 && iec_report_reserved(m, br, &left) == IEC_OK && left >= 1, "assoc lost brcb keep");
  expect(iec_control_selected(m, "DEMOLD0/CSWI1.Pos", &sel, NULL) == IEC_OK && sel == 0, "assoc lost deselect");
  expect(iec_sv_enabled(m, 1) == 0, "assoc lost usvcb off");
  expect(iec_sv_reserved(m, 1, &on) == IEC_OK && on == 0, "assoc lost usvcb free");
  expect(iec_sv_enabled(m, 0) == 1, "assoc lost msvcb keep");
  expect(iec_sg_edit(m) == 0, "assoc lost edit clear");
  expect(iec_sg_resv_tms(m) == 0, "assoc lost sg free");
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);
}

/* SCL 关掉 none 且只要求证书或强认证时，本库关联失败。 */
static void test_auth_unsup(void) {
  static const char certonly[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"A\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"false\" certificate=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char strongonly[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"A\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"false\" strong=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/><DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m;
  IecServer *s;
  IecClient *c;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, certonly, strlen(certonly)) == IEC_OK, "scl cert only");
  expect(m && (iec_model_auth(m) & IEC_AUTH_CERT) != 0 && (iec_model_auth(m) & IEC_AUTH_NONE) == 0, "auth cert bits");
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "cert listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "cert thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "cert thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "cert associate");
  iec_client_destroy(c);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, strongonly, strlen(strongonly)) == IEC_OK, "scl strong only");
  expect(m && (iec_model_auth(m) & IEC_AUTH_STRONG) != 0 && (iec_model_auth(m) & IEC_AUTH_NONE) == 0, "auth strong bits");
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "strong listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "strong thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "strong thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "strong associate");
  iec_client_destroy(c);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);

#ifdef _WIN32
  if (iec_tls_supported()) {
    int bv = 0;
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, certonly, strlen(certonly)) == IEC_OK, "scl cert tls");
    s = iec_server_create(m);
    expect(s && iec_server_set_tls(s, "a.pem", "b.pem") == IEC_OK, "cert tls server");
    expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "cert tls listen");
    th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
    expect(th != 0, "cert tls thread");
    c = iec_client_create();
    expect(c && iec_client_connect_tls(c, "127.0.0.1", iec_server_port(s), 800, NULL) != IEC_OK,
           "cert tls no client cert");
    iec_client_destroy(c);
    c = iec_client_create();
    expect(c && iec_client_set_tls(c, "c.pem", "d.pem") == IEC_OK, "cert tls client cert");
    expect(c && iec_client_connect_tls(c, "127.0.0.1", iec_server_port(s), 3000, NULL) == IEC_OK, "cert tls associate");
    expect(iec_client_read_bool(c, "LD0", "LLN0$ST$Mod$stVal", &bv) == IEC_OK, "cert tls read");
    iec_client_destroy(c);
    iec_server_request_stop(s);
    WaitForSingleObject((HANDLE)th, 2000);
    CloseHandle((HANDLE)th);
    iec_server_destroy(s);
    iec_model_destroy(m);
  }
#endif
}

/* 线上报告用 parse_report 拆开。 */
static void test_report_parse_wire(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  IecRptPdu rp;
  uint8_t data[512];
  size_t dn = 0;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "parse listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "parse thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "parse thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_set_osi(c, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "parse osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "parse associate");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 1) == IEC_OK, "parse rptena");
  expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", 1) == IEC_OK, "parse dchg");
  memset(&rp, 0, sizeof(rp));
  expect(iec_client_parse_report(c, &rp, data, sizeof(data), &dn) == IEC_OK, "parse report");
  expect(rp.rpt_id[0] != 0 && dn > 0, "parse fields");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 0) == IEC_OK, "parse disable");
  iec_client_destroy(c);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);
}

/* 分段报告走 MMS，客户端再拼接。 */
static void test_report_seg_wire(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  IecRptPdu acc, rp;
  uint8_t buf[2048], all[1024], data[256];
  size_t len = 0, an = 0, dn = 0;
  int i, seg = -1;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  for (i = 0; i < iec_report_count(m); i++) {
    const char *id = iec_report_id(m, i);
    if (id && strstr(id, "$RP$seg")) seg = i;
  }
  expect(seg >= 0, "seg wire report");
  expect(iec_report_set_segment_max(m, seg, 1) == IEC_OK, "seg wire tiny");
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "seg wire listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "seg wire thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "seg wire thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_set_osi(c, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "seg wire osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "seg wire associate");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$RP$seg$RptEna", 1) == IEC_OK, "seg wire rptena");
  expect(iec_client_report_gi(c, "DEMOLD0", "LLN0$RP$seg") == IEC_OK, "seg wire gi");
  memset(&acc, 0, sizeof(acc));
  expect(iec_client_read_report(c, buf, sizeof(buf), &len) == IEC_OK, "seg wire first");
  expect(iec_report_reasm(&acc, all, sizeof(all), &an, buf, len) == IEC_OK && acc.more_seg, "seg wire reasm0");
  expect(iec_client_read_report(c, buf, sizeof(buf), &len) == IEC_OK, "seg wire second");
  memset(&rp, 0, sizeof(rp));
  expect(iec_report_parse(buf, len, &rp, data, sizeof(data), &dn) == IEC_OK && !rp.more_seg, "seg wire last");
  expect(iec_report_reasm(&acc, all, sizeof(all), &an, buf, len) == IEC_OK && !acc.more_seg && an > 0, "seg wire reasm1");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$RP$seg$RptEna", 0) == IEC_OK, "seg wire disable");
  iec_client_destroy(c);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);
}

