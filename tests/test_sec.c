/* test_main.c：62351-4 ACSE 证书与 62351-6 GOOSE/SV 签名和 APDU 加密。 */

static void test_sec(const char *path) {
  IecModel *m = NULL;
  IecNode *n;
  uint8_t key[32], gkey[16], bad[2048], pad[80];
  size_t i, ulen = 0, slen = 0;
  uint8_t unsigned_fr[2048], signed_fr[2048];
  char id[128];
  uint32_t st = 0, sq = 0;
  int val = 0, has = 0, bv = 0;
  uint16_t smp = 0;
  const uint8_t *sample = NULL;
  size_t sl = 0;
  for (i = 0; i < sizeof(key); i++) key[i] = (uint8_t)(0xA0 + i);
  for (i = 0; i < sizeof(gkey); i++) gkey[i] = (uint8_t)(0x10 + i);
  expect(iec_goose_set_sec(NULL, IEC_SEC_HMAC_SHA256, key, 32, 1) == IEC_ERR_ARG, "goose sec null");
  expect(iec_sv_set_sec(NULL, IEC_SEC_HMAC_SHA256, key, 32, 1) == IEC_ERR_ARG, "sv sec null");
  expect(iec_server_set_acse_cert(NULL, "a.pem", "b.pem", NULL) == IEC_ERR_ARG, "acse null server");
  expect(iec_client_set_acse_cert(NULL, "a.pem", "b.pem", NULL) == IEC_ERR_ARG, "acse null client");
  if (load(path, &m) != IEC_OK) return;
  expect(iec_goose_set_sec(m, IEC_SEC_HMAC_SHA256, key, 16, 1) == IEC_ERR_ARG, "goose sec short key");
  expect(iec_goose_set_sec(m, IEC_SEC_HMAC_SHA256, key, 32, 0) == IEC_ERR_ARG, "goose sec key id 0");
  iec_goose_set_hook(m, on_frame, NULL);
  expect(iec_goose_enable(m, 0, 1) == IEC_OK, "sec goose enable");
  g_frames = 0;
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  iec_node_set_bool(n, 1);
  iec_goose_tick(m, 30000);
  expect(g_frames >= 1 && g_flen > 22, "sec goose unsigned");
  ulen = g_flen;
  memcpy(unsigned_fr, g_frame, ulen);
  expect(iec_goose_decode(unsigned_fr, ulen, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "sec unsigned decode");
  if (ulen < 60) {
    memcpy(pad, unsigned_fr, ulen);
    memset(pad + ulen, 0, 60 - ulen);
    expect(iec_goose_decode(pad, 60, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "sec unsigned pad");
  }
  expect(iec_goose_set_sec(m, IEC_SEC_HMAC_SHA256_128, key, 32, 7) == IEC_OK, "goose sec hmac128");
  expect(iec_goose_apply(m, unsigned_fr, ulen) != IEC_OK, "goose apply unsigned while keyed");
  g_frames = 0;
  iec_node_set_bool(n, 0);
  iec_goose_tick(m, 31000);
  expect(g_frames >= 1 && g_flen > ulen, "goose signed longer");
  slen = g_flen;
  memcpy(signed_fr, g_frame, slen);
  expect(iec_goose_decode(signed_fr, slen, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "goose signed decode");
  expect(iec_goose_apply(m, signed_fr, slen) == IEC_OK, "goose signed apply");
  memcpy(bad, signed_fr, slen);
  bad[slen - 1] ^= 0xff;
  expect(iec_goose_decode(bad, slen, id, sizeof(id), &st, &sq, &val, &has) != IEC_OK, "goose bad mac");
  expect(iec_goose_set_sec(m, IEC_SEC_HMAC_SHA256, key, 32, 7) == IEC_OK, "goose sec hmac");
  g_frames = 0;
  iec_node_set_bool(n, 1);
  iec_goose_tick(m, 32000);
  expect(g_frames >= 1 && iec_goose_decode(g_frame, g_flen, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK,
         "goose hmac decode");
  expect(iec_goose_set_sec(m, IEC_SEC_AES_GMAC_128, gkey, 16, 7) == IEC_OK, "goose sec gmac");
  g_frames = 0;
  iec_node_set_bool(n, 0);
  iec_goose_tick(m, 33000);
  expect(g_frames >= 1 && iec_goose_decode(g_frame, g_flen, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK,
         "goose gmac decode");
  expect(iec_goose_set_sec(m, IEC_SEC_AES_GCM_128, gkey, 16, 7) == IEC_OK, "goose sec gcm");
  expect(iec_goose_apply(m, unsigned_fr, ulen) != IEC_OK, "goose apply unsigned while gcm");
  g_frames = 0;
  iec_node_set_bool(n, 1);
  iec_goose_tick(m, 34000);
  expect(g_frames >= 1 && g_flen > ulen, "goose gcm longer");
  slen = g_flen;
  memcpy(signed_fr, g_frame, slen);
  {
    const uint8_t *apdu = NULL;
    size_t apdu_n = 0;
    expect(iec_eth_apdu_body(signed_fr, slen, IEC_ETH_GOOSE, &apdu, &apdu_n) == IEC_OK && apdu && apdu_n &&
               apdu[0] != 0x61,
           "goose gcm apdu encrypted");
  }
  expect(iec_goose_decode(signed_fr, slen, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "goose gcm decode");
  expect(iec_goose_apply(m, signed_fr, slen) == IEC_OK, "goose gcm apply");
  memcpy(bad, signed_fr, slen);
  bad[slen - 1] ^= 0xff;
  expect(iec_goose_decode(bad, slen, id, sizeof(id), &st, &sq, &val, &has) != IEC_OK, "goose gcm bad tag");
  expect(iec_goose_set_sec(m, 0, NULL, 0, 0) == IEC_OK, "goose sec off");
  expect(iec_goose_decode(unsigned_fr, ulen, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "goose unsigned again");
  {
    uint8_t nextk[32];
    uint8_t cur_fr[2048], next_fr[2048];
    size_t cur_n = 0, next_n = 0;
    IecModel *peer = NULL;
    for (i = 0; i < sizeof(nextk); i++) nextk[i] = (uint8_t)(0xC0 + i);
    expect(iec_goose_set_sec(m, IEC_SEC_HMAC_SHA256, key, 32, 7) == IEC_OK, "goose sec again");
    expect(iec_goose_set_sec_next(m, IEC_SEC_HMAC_SHA256, nextk, 32, 8) == IEC_OK, "goose next key");
    g_frames = 0;
    iec_node_set_bool(n, 1);
    iec_goose_tick(m, 35000);
    expect(g_frames >= 1, "goose next signed");
    cur_n = g_flen;
    memcpy(cur_fr, g_frame, cur_n);
    expect(iec_goose_decode(cur_fr, cur_n, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "goose current with next");
    expect(iec_goose_set_sec(m, IEC_SEC_HMAC_SHA256, nextk, 32, 8) == IEC_OK, "goose rotate to next");
    g_frames = 0;
    iec_node_set_bool(n, 0);
    iec_goose_tick(m, 36000);
    expect(g_frames >= 1, "goose rotated frame");
    next_n = g_flen;
    memcpy(next_fr, g_frame, next_n);
    expect(iec_goose_set_sec(m, 0, NULL, 0, 0) == IEC_OK, "goose sec off before peer");
    expect(iec_goose_set_sec_next(m, 0, NULL, 0, 0) == IEC_OK, "goose next off before peer");
    peer = iec_model_create();
    expect(peer && iec_model_load_file(peer, path) == IEC_OK, "peer model");
    expect(iec_goose_set_sec(peer, IEC_SEC_HMAC_SHA256, key, 32, 7) == IEC_OK, "peer old current");
    expect(iec_goose_decode(next_fr, next_n, id, sizeof(id), &st, &sq, &val, &has) != IEC_OK, "peer rejects rotated kid");
    expect(iec_goose_set_sec_next(peer, IEC_SEC_HMAC_SHA256, nextk, 32, 8) == IEC_OK, "peer next key");
    expect(iec_goose_decode(next_fr, next_n, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "peer decode via next key");
    iec_model_destroy(peer);
  }

  iec_sv_set_hook(m, on_frame, NULL);
  expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sec sv enable");
  n = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
  iec_node_set_float(n, 2.0f);
  g_frames = 0;
  expect(iec_sv_publish(m, 0) == IEC_OK, "sv unsigned publish");
  expect(g_frames == 1 && iec_sv_decode(g_frame, g_flen, id, sizeof(id), &smp, &sample, &sl) == IEC_OK, "sv unsigned decode");
  ulen = g_flen;
  memcpy(unsigned_fr, g_frame, ulen);
  expect(iec_sv_set_sec(m, IEC_SEC_HMAC_SHA256_128, key, 32, 9) == IEC_OK, "sv sec hmac128");
  expect(iec_sv_apply(m, unsigned_fr, ulen) != IEC_OK, "sv apply unsigned while keyed");
  iec_node_set_float(n, 3.0f);
  g_frames = 0;
  expect(iec_sv_publish(m, 0) == IEC_OK, "sv signed publish");
  expect(g_frames == 1 && g_flen > ulen, "sv signed longer");
  expect(iec_sv_decode(g_frame, g_flen, id, sizeof(id), &smp, &sample, &sl) == IEC_OK, "sv signed decode");
  expect(iec_sv_apply(m, g_frame, g_flen) == IEC_OK, "sv signed apply");
  memcpy(bad, g_frame, g_flen);
  bad[g_flen - 1] ^= 0xff;
  expect(iec_sv_decode(bad, g_flen, id, sizeof(id), &smp, &sample, &sl) != IEC_OK, "sv bad mac");
  expect(iec_sv_set_sec(m, IEC_SEC_AES_GMAC_128, gkey, 16, 9) == IEC_OK, "sv sec gmac");
  iec_node_set_float(n, 4.0f);
  expect(iec_sv_publish(m, 0) == IEC_OK, "sv gmac publish");
  expect(iec_sv_decode(g_frame, g_flen, id, sizeof(id), &smp, &sample, &sl) == IEC_OK, "sv gmac decode");
  expect(iec_sv_set_sec(m, IEC_SEC_AES_GCM_128, gkey, 16, 9) == IEC_OK, "sv sec gcm");
  iec_node_set_float(n, 5.0f);
  expect(iec_sv_publish(m, 0) == IEC_OK, "sv gcm publish");
  {
    const uint8_t *apdu = NULL;
    size_t apdu_n = 0;
    expect(iec_eth_apdu_body(g_frame, g_flen, IEC_ETH_SV, &apdu, &apdu_n) == IEC_OK && apdu && apdu_n && apdu[0] != 0x60,
           "sv gcm apdu encrypted");
  }
  expect(iec_sv_decode(g_frame, g_flen, id, sizeof(id), &smp, &sample, &sl) == IEC_OK, "sv gcm decode");
  expect(iec_sv_apply(m, g_frame, g_flen) == IEC_OK, "sv gcm apply");
  expect(iec_sv_set_sec(m, 0, NULL, 0, 0) == IEC_OK, "sv sec off");
  iec_model_destroy(m);
  m = NULL;

#ifdef _WIN32
  if (path) {
    IecServer *sv;
    IecClient *cl;
    uintptr_t th = 0;
    if (load(path, &m) != IEC_OK) return;
    sv = iec_server_create(m);
    expect(sv && iec_server_set_acse_cert(sv, "no-such-acse.pem", "no-such-acse.key", NULL) == IEC_OK, "server acse self");
    expect(iec_server_listen(sv, "127.0.0.1", 0) == IEC_OK, "acse listen");
    th = _beginthreadex(NULL, 0, serve, sv, 0, NULL);
    expect(th != 0, "acse thread");
    cl = iec_client_create();
    expect(cl && iec_client_set_osi(cl, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "acse client osi");
    expect(cl && iec_client_connect(cl, "127.0.0.1", iec_server_port(sv), 800) != IEC_OK, "acse client missing cert");
    iec_client_destroy(cl);
    Sleep(1100); /* 同一秒同一证书会按重放拒绝 */
    cl = iec_client_create();
    expect(cl && iec_client_set_osi(cl, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "acse client osi2");
    expect(cl && iec_client_set_acse_cert(cl, "no-such-cli.pem", "no-such-cli.key", NULL) == IEC_OK, "client acse self");
    expect(cl && iec_client_connect(cl, "127.0.0.1", iec_server_port(sv), 3000) == IEC_OK, "acse associate");
    expect(iec_client_read_bool(cl, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK, "acse read");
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
