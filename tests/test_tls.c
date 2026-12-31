/* test_main.c：TLS、地址、日志钩子与入口。 */
/* 62351-3 入口。不在 test_mms 里握手，避免和 Schannel 叠在同一深栈。 */
static void test_tls(const char *path) {
  IecClient *c;
  IecServer *st;
  IecModel *m;
  int tls = iec_tls_supported();
  expect(tls == 0 || tls == 1, "tls flag");
  expect(iec_server_set_tls(NULL, "a.pem", "b.pem") == IEC_ERR_ARG, "tls null server");
  expect(iec_server_set_tls_ca(NULL, "ca.pem") == IEC_ERR_ARG, "tls ca null server");
  expect(iec_client_set_tls(NULL, "a.pem", "b.pem") == IEC_ERR_ARG, "tls null client cert");
  m = iec_model_create();
  st = iec_server_create(m);
  {
    int rc = st ? iec_server_set_tls(st, "a.pem", "b.pem") : IEC_ERR;
    expect(rc == IEC_OK || rc == IEC_ERR_STATE, "set tls pem or unsupported");
  }
  iec_server_destroy(st);
  iec_model_destroy(m);
  m = NULL;
  if (tls) {
    c = iec_client_create();
    expect(c != NULL, "tls client");
    expect(iec_client_connect_tls(c, "127.0.0.1", 1, 200, NULL) != IEC_OK, "tls no listener");
    iec_client_destroy(c);
  }
#ifdef _WIN32
  if (tls && path) {
    IecServer *sv;
    IecClient *cl;
    uintptr_t th = 0;
    int bv = 0;
    if (load(path, &m) != IEC_OK) return;
    sv = iec_server_create(m);
    expect(sv && iec_server_set_tls(sv, "a.pem", "b.pem") == IEC_OK, "win server tls");
    expect(iec_server_listen(sv, "127.0.0.1", 0) == IEC_OK, "tls listen");
    th = _beginthreadex(NULL, 0, serve, sv, 0, NULL);
    expect(th != 0, "tls thread");
    cl = iec_client_create();
    expect(cl && iec_client_set_osi(cl, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "tls client osi");
    expect(cl && iec_client_connect_tls(cl, "127.0.0.1", iec_server_port(sv), 3000, NULL) == IEC_OK, "tls associate");
    expect(iec_server_set_nonblock(sv, 1) == IEC_OK && iec_server_nonblock(sv) == 1, "tls nonblock");
    expect(iec_client_read_bool(cl, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK, "tls read");
    iec_client_destroy(cl);
    cl = iec_client_create();
    expect(cl && iec_client_set_osi(cl, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "tls hs osi");
    expect(iec_client_set_nonblock(cl, 1) == IEC_OK, "tls hs nonblock");
    expect(cl && iec_client_connect_tls(cl, "127.0.0.1", iec_server_port(sv), 3000, NULL) == IEC_OK, "tls hs associate");
    expect(iec_client_set_nonblock(cl, 0) == IEC_OK, "tls hs nonblock off");
    expect(iec_client_read_bool(cl, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK, "tls hs read");
    iec_client_destroy(cl);
    iec_server_request_stop(sv);
    WaitForSingleObject((HANDLE)th, 4000);
    CloseHandle((HANDLE)th);
    iec_server_destroy(sv);
    iec_model_destroy(m);
    m = NULL;

    if (load(path, &m) != IEC_OK) return;
    sv = iec_server_create(m);
    expect(sv && iec_server_set_tls(sv, "a.pem", "b.pem") == IEC_OK, "mtls server pem");
    expect(sv && iec_server_set_tls_ca(sv, NULL) == IEC_OK, "mtls require peer");
    expect(iec_server_listen(sv, "127.0.0.1", 0) == IEC_OK, "mtls listen");
    th = _beginthreadex(NULL, 0, serve, sv, 0, NULL);
    expect(th != 0, "mtls thread");
    cl = iec_client_create();
    expect(cl && iec_client_set_osi(cl, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "mtls client osi");
    expect(cl && iec_client_connect_tls(cl, "127.0.0.1", iec_server_port(sv), 800, NULL) != IEC_OK,
           "mtls no client cert");
    iec_client_destroy(cl);
    cl = iec_client_create();
    expect(cl && iec_client_set_osi(cl, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "mtls client osi2");
    expect(cl && iec_client_set_tls(cl, "c.pem", "d.pem") == IEC_OK, "mtls client cert");
    expect(cl && iec_client_connect_tls(cl, "127.0.0.1", iec_server_port(sv), 3000, NULL) == IEC_OK, "mtls associate");
    expect(iec_client_read_bool(cl, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK, "mtls read");
    iec_client_destroy(cl);
    iec_server_request_stop(sv);
    WaitForSingleObject((HANDLE)th, 4000);
    CloseHandle((HANDLE)th);
    iec_server_destroy(sv);
    iec_model_destroy(m);
    m = NULL;
  }
#endif
  if (m) iec_model_destroy(m);
}

/* IPv4 环回仍可用；本机有 IPv6 时再测 ::1 与 [::1]。 */
static void test_ip(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  int v = 0;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  expect(strstr(iec_comm_profiles(), "IPv6") != NULL, "profiles ipv6");
  expect(strstr(iec_comm_profiles(), "0x88B8") != NULL, "profiles goose");
  expect(strstr(iec_comm_profiles(), "62351-3") != NULL, "profiles tls");
  if (load(path, &m) != IEC_OK) return;
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "listen v4");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "ip v4 thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "ip v4 thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_set_osi(c, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "v4 client osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "connect v4");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "read v4");
  iec_client_destroy(c);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);

  s = iec_server_create(m);
  if (s && iec_server_listen(s, "::1", 0) == IEC_OK) {
#ifdef _WIN32
    th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
#else
    expect(pthread_create(&th, NULL, serve, s) == 0, "ip v6 thread");
#endif
    c = iec_client_create();
    expect(c && iec_client_set_osi(c, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "v6 client osi");
    expect(c && iec_client_connect(c, "::1", iec_server_port(s), 1000) == IEC_OK, "connect v6");
    expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "read v6");
    iec_client_close(c);
    expect(iec_client_connect(c, "[::1]", iec_server_port(s), 1000) == IEC_OK, "connect v6 bracket");
    iec_client_destroy(c);
    iec_server_request_stop(s);
#ifdef _WIN32
    WaitForSingleObject((HANDLE)th, 2000);
    CloseHandle((HANDLE)th);
#else
    pthread_join(th, NULL);
#endif
  } else {
    iec_server_request_stop(s);
  }
  iec_server_destroy(s);
  iec_model_destroy(m);
}

/* 挂钩必须带上接口名、源文件和行号；库不自己写文件。 */
static void test_log_hook(void) {
  IecModel *m = iec_model_create();
  iec_set_log_hook(on_log, NULL);
  iec_set_log_level(IEC_LOG_INFO);
  g_logs = 0;
  g_log_api[0] = 0;
  expect(iec_model_load_file(NULL, "x") == IEC_ERR_ARG, "log null model");
  expect(g_logs >= 1, "log emitted");
  expect(strstr(g_log_api, "iec_model_load_file") != NULL, "log api name");
  expect(g_log_line > 0 && g_log_file[0] != 0, "log file:line");
  expect(g_log_level == IEC_LOG_ERROR, "log error level");
  expect(strstr(g_log_msg, "null") != NULL || strstr(g_log_msg, "bad argument") != NULL, "log detail");
  g_logs = 0;
  expect(iec_model_load_file(m, "no_such_file.icd") == IEC_ERR_IO, "missing icd");
  expect(g_logs >= 1 && strstr(g_log_msg, "no_such_file") != NULL, "log path");
  expect(iec_client_connect(NULL, "127.0.0.1", 1, 10) == IEC_ERR_ARG, "log null client");
  expect(strstr(g_log_api, "iec_client_connect") != NULL, "connect api");
  iec_set_log_hook(NULL, NULL);
  g_logs = 0;
  expect(iec_model_load_file(NULL, "x") == IEC_ERR_ARG, "no hook still returns");
  expect(g_logs == 0, "no hook no callback");
  iec_set_log_hook(on_log, NULL);
  iec_model_destroy(m);
}

/* 依次跑模型、报告、GOOSE、采样值、控制和 MMS。 */
int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "tests/demo.icd";
  printf("iec61850 %s\n", iec_version());
  iec_set_log_hook(on_log, NULL);
  iec_set_log_level(IEC_LOG_INFO);
  test_tls(path);
  test_ip(path);
  test_log_hook();
  test_model(path);
  test_da_trg();
  test_valkind();
  test_scl_cb_opts();
  test_scl_fc_sg();
  test_scl_conf_sdo();
  test_scl_ln_svopt();
  test_scl_dup_ids();
  test_scl_comm();
  test_scl_cb_required();
  test_scl_svc(path);
  test_scl_ix();
  test_scl_type();
  test_cdc_files(path);
  test_report_buffer(path);
  test_report_sync(path);
  test_report_segment(path);
  test_goose_hand();
  test_goose_sv(path);
  test_control_sg(path);
  test_sg_many(path);
  test_log_wrap();
  test_store_cap();
  test_assoc_lost(path);
  test_auth_unsup();
  test_mms(path);
  test_nb_poll(path);
  test_cli_nb(path);
  test_cli_hs(path);
  test_cli_lock(path);
  test_mms_neg(path);
  test_vis_cap(path);
  test_srv_lock(path);
  test_clientln_ip();
  test_report_parse_wire(path);
  test_report_seg_wire(path);
  test_obtain_queue(path);
  test_report_wire(path);
  test_sec(path);
  if (g_fail) {
    fprintf(stderr, "%d failed\n", g_fail);
    return 1;
  }
  printf("all checks passed\n");
  return 0;
}
