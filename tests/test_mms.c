/* test_main.c：MMS 客户端测试。 */
#ifndef _WIN32
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

/* 本库客户端连接本库服务端，读写布尔、浮点并取名字。 */
static void test_mms(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  int v = 0;
  float f = 0;
  char names[16384];
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  expect(iec_model_file_chunk(m) == 4096, "file chunk default");
  expect(iec_model_set_file_chunk(m, 8192) == IEC_OK && iec_model_file_chunk(m) == 8192, "file chunk set");
  expect(iec_model_set_file_chunk(m, 0) == IEC_OK && iec_model_file_chunk(m) == 4096, "file chunk reset");
  expect(iec_model_obtain_queue(m) == 0, "obtain queue default");
  expect(iec_model_set_obtain_queue(m, 1) == IEC_OK && iec_model_obtain_queue(m) == 1, "obtain queue on");
  expect(iec_model_set_obtain_queue(m, 0) == IEC_OK && iec_model_obtain_queue(m) == 0, "obtain queue off");
  expect(iec_file_add(m, "wave.cfg", "abc", 3) == IEC_OK, "add file");
  expect(iec_log_write(m, "LLN0", "trip") == IEC_OK, "add log");
  expect(iec_log_write(m, "LLN0", "alarm") == IEC_OK, "add log2");
  expect(iec_log_write(m, "LLN0", "") != IEC_OK, "log empty annotation");
  expect(iec_log_write(m, "LLN0", "bad\n") != IEC_OK, "log annotation charset");
  s = iec_server_create(m);
  g_assoc = 0;
  iec_server_set_assoc_hook(s, on_assoc, NULL);
  expect(iec_server_set_keepalive(s, IEC_KA_IDLE, IEC_KA_INTVL, IEC_KA_CNT) == IEC_OK, "keepalive");
  expect(iec_server_set_password(s, "secret") == IEC_OK, "server password");
  expect(iec_server_set_osi(s, "0001", "0001", "00000001", NULL, 12) == IEC_OK, "server osi");
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_set_keepalive(c, IEC_KA_IDLE, IEC_KA_INTVL, IEC_KA_CNT) == IEC_OK, "client keepalive");
  expect(c && iec_client_set_password(c, "secret") == IEC_OK, "client password");
  expect(iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "client osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "associate");
  expect(g_assoc >= 1, "assoc hook");
  expect(iec_server_conn_count(s) >= 1, "conn count");
  if (c && iec_client_last_error(c)[0]) fprintf(stderr, "client: %s\n", iec_client_last_error(c));
  expect(iec_client_max_pdu(c) >= 1024, "negotiated pdu");
  expect(iec_client_outstanding(c) >= 1, "negotiated outstanding");
  expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", 1) == IEC_OK, "mms write");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK && v == 1, "mms read");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1", &v) != IEC_OK, "bool not struct");
  {
    char badd[8], badi[8];
    badd[0] = 'D';
    badd[1] = 0x01;
    badd[2] = 0;
    badi[0] = 'G';
    badi[1] = 0x01;
    badi[2] = 0;
    expect(iec_client_read_bool(c, badd, "GGIO1$ST$Ind1$stVal", &v) != IEC_OK, "mms domain control");
    expect(iec_client_read_bool(c, "DEMOLD0", badi, &v) != IEC_OK, "mms item control");
    expect(iec_client_write_bool(c, "DEMOLD0", badi, 1) != IEC_OK, "mms write item control");
    expect(iec_client_read_bool(c, "", "GGIO1$ST$Ind1$stVal", &v) != IEC_OK, "mms empty domain");
    expect(iec_client_read_bool(c, "DEMOLD0", "", &v) != IEC_OK, "mms empty item");
    {
      int32_t fr0 = 0;
      uint32_t sz0 = 0;
      expect(iec_client_file_open(c, "", &fr0, &sz0) != IEC_OK, "file empty name");
    }
  }
  {
    const char *its[2] = {"GGIO1$ST$Ind1$stVal", "GGIO1$ST$Ind1$stVal"};
    uint8_t raw[64];
    size_t rn = 0;
    const uint8_t onv[] = {0x83, 0x82, 0x00, 0x01, 0x01};
    const uint8_t onv2[] = {0x83, 0x01, 0x01};
    const uint8_t two[] = {0x83, 0x01, 0x01, 0x83, 0x01, 0x01};
    expect(iec_client_read_n(c, "DEMOLD0", its, 2, raw, sizeof(raw), &rn) == IEC_OK && rn >= 6, "read n");
    expect(find_pat(raw, rn, onv, sizeof(onv)) || find_pat(raw, rn, onv2, sizeof(onv2)), "read n bool");
    expect(iec_client_write_n(c, "DEMOLD0", its, 2, two, sizeof(two)) == IEC_OK, "write n");
  }
  expect(iec_client_write_float(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", 12.5f) == IEC_OK, "mms write float");
  expect(iec_client_read_float(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", &f) == IEC_OK && f > 12.0f && f < 13.0f, "mms read float");
  {
    double d = 0;
    expect(iec_client_write_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", 2.718281828) == IEC_OK, "mms write double");
    expect(iec_client_read_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", &d) == IEC_OK && d > 2.718 && d < 2.719,
           "mms read double");
    expect(iec_client_read_double(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", &d) == IEC_OK && d > 12.0 && d < 13.0,
           "read double from float32");
    expect(iec_client_write_double(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", 1.0) != IEC_OK, "double not float32");
  }
  {
    char u[32];
    char kind[16];
    expect(iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", "\xCE\xB1") == IEC_OK, "mms write utf8");
    expect(iec_client_read_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", u, sizeof(u)) == IEC_OK &&
               strcmp(u, "\xCE\xB1") == 0,
           "mms read utf8");
    expect(iec_client_read_utf8(c, "DEMOLD0", "GGIO1$SV$Ind1$subID", u, sizeof(u)) == IEC_OK, "utf8 from vis");
    expect(iec_client_read_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", u, 2) != IEC_OK, "utf8 dest too small");
    expect(iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SV$Ind1$subID", "x") != IEC_OK, "utf8 not vis");
    expect(iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", "\xff") != IEC_OK, "mms utf8 bad");
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", "x") != IEC_OK, "vis not utf8");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "utf8") == 0,
           "data def utf8");
  }
  {
    int64_t z = 0;
    char kind[16];
    expect(iec_client_write_int64(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", ((int64_t)1) << 40) == IEC_OK,
           "mms write int64");
    expect(iec_client_read_int64(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", &z) == IEC_OK && z == (((int64_t)1) << 40),
           "mms read int64");
    expect(iec_client_read_int64(c, "DEMOLD0", "LLN0$ST$Beh$stVal", &z) == IEC_OK, "int64 from int32");
    expect(iec_client_write_int64(c, "DEMOLD0", "LLN0$ST$Beh$stVal", ((int64_t)1) << 40) != IEC_OK, "int64 not int32");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "int") == 0,
           "data def int64");
  }
  {
    uint8_t w[16], r[16];
    char kind[16];
    char text[32];
    memset(w, 0, sizeof(w));
    w[5] = 1;
    expect(iec_client_write_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", w) == IEC_OK, "mms write int128");
    expect(iec_client_read_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", r) == IEC_OK && memcmp(r, w, 16) == 0,
           "mms read int128");
    {
      IecNode *n = iec_model_find(m, "DEMOLD0/GGIO1.Int128.setVal");
      uint8_t sub[16], got[16];
      memset(sub, 0, 16);
      sub[0] = 0x33;
      sub[15] = 0x44;
      expect(n && iec_node_substitute_int128(n, 1, sub, 0) == IEC_OK, "mms sub int128 on");
      memset(got, 0, 16);
      expect(iec_client_read_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", got) == IEC_OK &&
                 memcmp(got, sub, 16) == 0,
             "mms read sub int128");
      expect(iec_node_substitute_int128(n, 0, NULL, 0) == IEC_OK, "mms sub int128 off");
      memset(got, 0, 16);
      expect(iec_client_read_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", got) == IEC_OK &&
                 memcmp(got, w, 16) == 0,
             "mms int128 restored");
    }
    expect(iec_client_write_int64(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", ((int64_t)1) << 40) == IEC_OK,
           "int64 to int128");
    expect(iec_client_read_int64(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", NULL) != IEC_OK, "int128 read needs buf");
    {
      int64_t z = 0;
      expect(iec_client_read_int64(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", &z) == IEC_OK && z == (((int64_t)1) << 40),
             "int128 as int64");
    }
    expect(iec_client_write_int128(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", w) != IEC_OK, "int128 not int64 mms");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "int") == 0,
           "data def int128");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "int128") != NULL,
           "type int128");
  }
  {
    uint64_t z = 0;
    char kind[16];
    expect(iec_client_write_uint64(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", ((uint64_t)1) << 40) == IEC_OK,
           "mms write uint64");
    expect(iec_client_read_uint64(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", &z) == IEC_OK && z == (((uint64_t)1) << 40),
           "mms read uint64");
    expect(iec_client_read_uint64(c, "DEMOLD0", "LLN0$SG$SetU$setVal", &z) == IEC_OK, "uint64 from uint32");
    expect(iec_client_write_uint64(c, "DEMOLD0", "GGIO1$SP$UInt32$setVal", ((uint64_t)1) << 40) != IEC_OK,
           "uint64 not uint32");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "uint") == 0,
           "data def uint64");
  }
  {
    uint8_t w[16], r[16];
    char kind[16];
    char text[32];
    memset(w, 0, sizeof(w));
    w[5] = 1;
    expect(iec_client_write_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", w) == IEC_OK, "mms write uint128");
    expect(iec_client_read_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", r) == IEC_OK && memcmp(r, w, 16) == 0,
           "mms read uint128");
    {
      IecNode *n = iec_model_find(m, "DEMOLD0/GGIO1.UInt128.setVal");
      uint8_t sub[16], got[16];
      memset(sub, 0, 16);
      sub[0] = 0x80;
      sub[15] = 0x44;
      expect(n && iec_node_substitute_uint128(n, 1, sub, 0) == IEC_OK, "mms sub uint128 on");
      memset(got, 0, 16);
      expect(iec_client_read_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", got) == IEC_OK &&
                 memcmp(got, sub, 16) == 0,
             "mms read sub uint128");
      expect(iec_node_substitute_uint128(n, 0, NULL, 0) == IEC_OK, "mms sub uint128 off");
      memset(got, 0, 16);
      expect(iec_client_read_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", got) == IEC_OK &&
                 memcmp(got, w, 16) == 0,
             "mms uint128 restored");
    }
    expect(iec_client_write_uint64(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", ((uint64_t)1) << 40) == IEC_OK,
           "uint64 to uint128");
    {
      uint64_t z = 0;
      expect(iec_client_read_uint64(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", &z) == IEC_OK &&
                 z == (((uint64_t)1) << 40),
             "uint128 as uint64");
    }
    expect(iec_client_write_uint128(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", w) != IEC_OK, "uint128 not uint64 mms");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "uint") == 0,
           "data def uint128");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "uint128") != NULL,
           "type uint128");
  }
  {
    int32_t z = 0;
    uint32_t u = 0;
    char text[32];
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int8$setVal", 100) == IEC_OK, "mms write int8");
    expect(iec_client_read_int(c, "DEMOLD0", "GGIO1$SP$Int8$setVal", &z) == IEC_OK && z == 100, "mms read int8");
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int8$setVal", 128) != IEC_OK, "int8 not int32");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt8$setVal", 200) == IEC_OK, "mms write uint8");
    expect(iec_client_read_uint(c, "DEMOLD0", "GGIO1$SP$UInt8$setVal", &u) == IEC_OK && u == 200, "mms read uint8");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt8$setVal", 256) != IEC_OK, "uint8 not uint32");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Int8$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "int8") != NULL,
           "type int8");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$UInt8$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "uint8") != NULL,
           "type uint8");
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int24$setVal", 1000000) == IEC_OK, "mms write int24");
    expect(iec_client_read_int(c, "DEMOLD0", "GGIO1$SP$Int24$setVal", &z) == IEC_OK && z == 1000000, "mms read int24");
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int24$setVal", 8388608) != IEC_OK, "int24 not int32");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt24$setVal", 2000000u) == IEC_OK, "mms write uint24");
    expect(iec_client_read_uint(c, "DEMOLD0", "GGIO1$SP$UInt24$setVal", &u) == IEC_OK && u == 2000000u, "mms read uint24");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt24$setVal", 16777216u) != IEC_OK, "uint24 not uint32");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Int24$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "int24") != NULL,
           "type int24");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$UInt24$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "uint24") != NULL,
           "type uint24");
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int16$setVal", 20000) == IEC_OK, "mms write int16");
    expect(iec_client_read_int(c, "DEMOLD0", "GGIO1$SP$Int16$setVal", &z) == IEC_OK && z == 20000, "mms read int16");
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int16$setVal", 32768) != IEC_OK, "int16 not int32");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt16$setVal", 40000u) == IEC_OK, "mms write uint16");
    expect(iec_client_read_uint(c, "DEMOLD0", "GGIO1$SP$UInt16$setVal", &u) == IEC_OK && u == 40000u, "mms read uint16");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt16$setVal", 65536u) != IEC_OK, "uint16 not uint32");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Int16$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "int16") != NULL,
           "type int16");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$UInt16$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "uint16") != NULL,
           "type uint16");
  }
  {
    char v[40];
    char text[32];
    memset(v, 'b', 32);
    v[32] = 0;
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", v) == IEC_OK, "mms write vis32");
    expect(iec_client_read_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", v, sizeof(v)) == IEC_OK && v[0] == 'b',
           "mms read vis32");
    expect(iec_client_read_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", v, 8) != IEC_OK, "vis dest too small");
    memset(v, 'c', 33);
    v[33] = 0;
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", v) != IEC_OK, "vis32 too long");
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", "\x01") != IEC_OK, "mms vis control");
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Cur$setVal", "EUR") == IEC_OK, "mms write currency");
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Cur$setVal", "EURO") != IEC_OK, "currency too long");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "vis32") != NULL,
           "type vis32");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Cur$setVal", text, sizeof(text)) == IEC_OK &&
               strcmp(text, "vis3") == 0,
           "type currency");
    memset(v, 'd', 33);
    v[33] = 0;
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", v) == IEC_ERR_TYPE, "vis32 cache precheck");
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Cur$setVal", "EURO") == IEC_ERR_TYPE, "currency cache precheck");
    {
      char big[257];
      memset(big, 'e', 256);
      big[256] = 0;
      expect(iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", big) == IEC_ERR_TYPE, "utf8 256 precheck");
    }
    {
      char ref[140];
      memset(ref, 'A', 129);
      ref[129] = 0;
      expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Obj$setSrcRef", ref) == IEC_OK, "mms write objref 129");
      expect(iec_client_read_vis(c, "DEMOLD0", "GGIO1$SP$Obj$setSrcRef", ref, sizeof(ref)) == IEC_OK &&
                 strlen(ref) == 129,
             "mms read objref 129");
      memset(ref, 'B', 130);
      ref[130] = 0;
      expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Obj$setSrcRef", ref) != IEC_OK, "objref too long");
      expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Obj$setSrcRef", "DEMOLD0/LLN0.SetA") == IEC_OK,
             "mms write objref");
      expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Obj$setSrcRef", text, sizeof(text)) == IEC_OK &&
                 strstr(text, "vis129") != NULL,
             "type objref");
    }
  }
  {
    uint8_t utc[8], utc2[8];
    uint8_t oct[8];
    size_t on = 0;
    char kind[16];
    char text[32];
    uint32_t bits = 0;
    memset(utc, 0, 8);
    utc[3] = 7;
    expect(iec_client_write_utc(c, "DEMOLD0", "GGIO1$ST$Ind1$t", utc) == IEC_OK, "mms write utc");
    expect(iec_client_read_utc(c, "DEMOLD0", "GGIO1$ST$Ind1$t", utc2) == IEC_OK && utc2[3] == 7, "mms read utc");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$ST$Ind1$t", kind, sizeof(kind)) == IEC_OK && strcmp(kind, "utc") == 0,
           "data def utc");
    iec_time_from_unix(441763200u + 100, 0, 0, utc);
    expect(iec_client_write_utc(c, "DEMOLD0", "GGIO1$SP$Ent$setVal", utc) == IEC_OK, "mms write entrytime");
    expect(iec_client_read_utc(c, "DEMOLD0", "GGIO1$SP$Ent$setVal", utc2) == IEC_OK && iec_time_to_unix(utc2) == 441763200u + 100,
           "mms read entrytime");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$Ent$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "btime") == 0,
           "data def btime");
    expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", utc, 8) == IEC_OK, "mms write octet");
    {
      uint8_t over[9];
      memset(over, 1, 9);
      expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", over, 9) != IEC_OK, "mms octet overflow");
    }
    expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", utc, 2) == IEC_OK, "octet8 short still ok");
    expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", utc, 8) == IEC_OK, "mms write octet restore");
    expect(iec_client_read_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", oct, sizeof(oct), &on) == IEC_OK && on == 8,
           "mms read octet");
    expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$ST$Ind1$q", 5, 13) == IEC_OK, "mms write q");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "GGIO1$ST$Ind1$q", &bits) == IEC_OK && bits == 5, "mms read q");
    expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", 2, 2) == IEC_OK, "mms write tcmd");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", &bits) == IEC_OK && bits == 2, "mms read tcmd");
    expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", 1, 13) != IEC_OK, "tcmd not quality");
    expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", 4, 2) != IEC_OK, "bitstr bits overflow");
    {
      uint8_t wr[5] = {0x20, 0x00, 0x00, 0x00, 0x04};
      uint8_t rd[8];
      int nbit = 0;
      memset(rd, 0, sizeof(rd));
      expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$ST$Bits$stVal", 1, 40) != IEC_OK, "mms uint32 bitstr over 32");
      expect(iec_client_write_bitstr_bytes(c, "DEMOLD0", "GGIO1$ST$Bits$stVal", wr, 40) == IEC_OK, "mms write bitstr 40");
      expect(iec_client_read_bitstr_bytes(c, "DEMOLD0", "GGIO1$ST$Bits$stVal", rd, sizeof(rd), &nbit) == IEC_OK &&
                 nbit == 40 && rd[0] == 0x20 && rd[4] == 0x04,
             "mms read bitstr 40");
    }
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "bitstr") == 0,
           "data def tcmd");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$ST$Bits$stVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "bitstr") == 0,
           "data def bitstr");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", text, sizeof(text)) == IEC_OK &&
               strstr(text, "float11") != NULL,
           "type float64");
    expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$ST$Ind1$t", utc, 8) != IEC_OK, "octet not utc");
  }
  expect(iec_client_names(c, "DEMOLD0", names, sizeof(names)) == IEC_OK, "names");
  expect(strstr(names, "GGIO1$ST$Ind1") != NULL, "name list has Ind1");
  expect(strstr(names, "LLN0$GO$gcb$GoEna") != NULL, "name list has gocb attr");
  expect(strstr(names, "LLN0$MS$svcb$SvCBRef") != NULL, "name list has svcb ref");
  {
    char dir[512];
    expect(iec_client_directory(c, IEC_DIR_LD, dir, sizeof(dir)) == IEC_OK && strstr(dir, "DEMOLD0"), "dir ld");
    expect(iec_client_names_of(c, "DEMOLD0", IEC_NAME_DATASET, dir, sizeof(dir)) == IEC_OK &&
               strstr(dir, "dsMeas"),
           "names of dataset");
  }
  {
    char lnd[4096];
    char kind[16];
    expect(iec_client_ln_dir(c, "DEMOLD0", lnd, sizeof(lnd)) == IEC_OK, "ln dir");
    {
      char tiny[2];
      expect(iec_client_ln_dir(c, "DEMOLD0", tiny, sizeof(tiny)) == IEC_ERR_ARG, "ln dir tiny");
    }
    expect(strstr(lnd, "LLN0") != NULL, "ln LLN0");
    expect(strstr(lnd, "GGIO1") != NULL, "ln GGIO1");
    expect(strstr(lnd, "CSWI1") != NULL, "ln CSWI1");
    expect(iec_client_ln_objects(c, "DEMOLD0", "GGIO1", IEC_LN_DATA, lnd, sizeof(lnd)) == IEC_OK, "ln data");
    expect(strstr(lnd, "GGIO1$ST$Ind1") != NULL, "ln data Ind1");
    expect(strstr(lnd, "GGIO1$SV$Ind1") != NULL, "ln data sub");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_DATA, lnd, sizeof(lnd)) == IEC_OK, "ln0 data");
    expect(strstr(lnd, "LLN0$SR$SpcTrk") != NULL, "ln data sr");
    expect(strstr(lnd, "$BR$") == NULL && strstr(lnd, "$GO$") == NULL, "ln data no cb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_BRCB, lnd, sizeof(lnd)) == IEC_OK, "ln brcb");
    expect(strstr(lnd, "LLN0$BR$") != NULL, "ln has brcb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_GOCB, lnd, sizeof(lnd)) == IEC_OK, "ln gocb");
    expect(strstr(lnd, "LLN0$GO$gcb") != NULL, "ln has gocb");
    expect(strstr(lnd, "GoEna") == NULL, "ln gocb no attr");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_DATASET, lnd, sizeof(lnd)) == IEC_OK, "ln dataset");
    expect(strstr(lnd, "LLN0$dsMeas") != NULL, "ln has dsMeas");
    expect(iec_client_data_dir(c, "DEMOLD0", "GGIO1$ST$Ind1", lnd, sizeof(lnd)) == IEC_OK, "data dir");
    expect(strstr(lnd, "stVal") != NULL && strstr(lnd, "q") != NULL, "data dir attrs");
    expect(iec_client_data_dir(c, "DEMOLD0", "LLN0$GO$gcb", lnd, sizeof(lnd)) == IEC_OK && strstr(lnd, "GoEna") != NULL,
           "client gocb dir");
    expect(iec_client_data_dir(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress", lnd, sizeof(lnd)) == IEC_OK &&
               strstr(lnd, "PRIORITY") != NULL,
           "client gocb phy dir");
    expect(iec_client_data_dir(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", lnd, sizeof(lnd)) == IEC_OK && lnd[0] == 0,
           "client leaf dir empty");
    expect(iec_client_data_dir(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$Addr", lnd, sizeof(lnd)) == IEC_OK && lnd[0] == 0,
           "client phy addr dir empty");
    expect(iec_client_data_def(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$APPID", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "uint") == 0,
           "client gocb phy appid def");
    expect(iec_client_data_def(c, "DEMOLD0", "LLN0$MS$svcb", kind, sizeof(kind)) == IEC_OK && strcmp(kind, "struct") == 0,
           "client svcb def");
    expect(iec_client_data_dir(c, "DEMOLD0", "GGIO1", lnd, sizeof(lnd)) == IEC_OK, "all data def");
    expect(strstr(lnd, "GGIO1$ST$Ind1") != NULL, "all data def Ind1");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_USVCB, lnd, sizeof(lnd)) == IEC_OK, "ln usvcb");
    expect(strstr(lnd, "LLN0$US$usvcb") != NULL, "ln has usvcb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_URCB, lnd, sizeof(lnd)) == IEC_OK, "ln urcb");
    expect(strstr(lnd, "LLN0$RP$urcb01") != NULL, "ln has urcb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_LCB, lnd, sizeof(lnd)) == IEC_OK, "ln lcb");
    expect(strstr(lnd, "LLN0$LG$lcb") != NULL, "ln has lcb");
    {
      char badln[8];
      badln[0] = 'L';
      badln[1] = 0x01;
      badln[2] = 0;
      expect(iec_client_ln_objects(c, "DEMOLD0", badln, IEC_LN_LCB, lnd, sizeof(lnd)) != IEC_OK, "ln objects control");
    }
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_SGCB, lnd, sizeof(lnd)) == IEC_OK, "ln sgcb");
    expect(strstr(lnd, "LLN0$SP$SGCB") != NULL, "ln has sgcb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_MSVCB, lnd, sizeof(lnd)) == IEC_OK, "ln msvcb");
    expect(strstr(lnd, "LLN0$MS$svcb") != NULL, "ln has msvcb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_LOG, lnd, sizeof(lnd)) == IEC_OK, "ln log");
    expect(strstr(lnd, "LLN0") != NULL, "ln has log");
    {
      char cbs[512];
      expect(iec_client_all_cb(c, "DEMOLD0", "LLN0", cbs, sizeof(cbs)) == IEC_OK, "all cb");
      expect(strstr(cbs, "LLN0$BR$") && strstr(cbs, "LLN0$GO$gcb") && strstr(cbs, "LLN0$MS$svcb") &&
                 strstr(cbs, "LLN0$US$usvcb") && strstr(cbs, "LLN0$LG$lcb") && strstr(cbs, "LLN0$SP$SGCB"),
             "all cb kinds");
      {
        uint8_t vals[512];
        size_t vn = 0;
        expect(iec_client_all_cb_values(c, "DEMOLD0", "LLN0", vals, sizeof(vals), &vn) == IEC_OK && vn > 0,
               "all cb values");
      }
    }
    {
      uint8_t all[4096];
      size_t an = 0;
      const uint8_t onv[] = {0x83, 0x82, 0x00, 0x01, 0x01};
      uint8_t utc[8];
      expect(iec_client_read_all(c, "DEMOLD0", "GGIO1", all, sizeof(all), &an) == IEC_OK && an > 0, "get all");
      expect(find_pat(all, an, onv, sizeof(onv)), "all has bool 1");
      expect(iec_client_read_utc(c, "DEMOLD0", "GGIO1$ST$Ind1$t", utc) == IEC_OK, "read utc");
    }
    {
      char ref[160];
      int gi = -1;
      expect(iec_client_goose_ref(c, "DEMOLD0", "LLN0$GO$gcb", 0, ref, sizeof(ref)) == IEC_OK, "goose ref");
      expect(strstr(ref, "Ind1") != NULL, "goose first member");
      expect(iec_client_goose_element(c, "DEMOLD0", "LLN0$GO$gcb", ref, &gi) == IEC_OK && gi == 0, "goose element");
      expect(iec_client_sv_ref(c, "DEMOLD0", "LLN0$MS$svcb", 0, ref, sizeof(ref)) == IEC_OK, "sv ref");
      expect(iec_client_sv_element(c, "DEMOLD0", "LLN0$MS$svcb", ref, &gi) == IEC_OK && gi == 0, "sv element");
    }
  }
  expect(strstr(names, "LLN0$SP$SGCB") != NULL, "name list has SGCB");
  expect(strstr(names, "GGIO1$SV$Ind1") != NULL, "name list has substitution");
  expect(strstr(names, "LLN0$LG$lcb") != NULL, "name list has LCB");
  {
    char dir[512];
    char logb[256];
    uint8_t chunk[16];
    int32_t frsm = 0;
    uint32_t sz = 0;
    size_t rn = 0;
    int more = 1;
    expect(iec_client_file_dir(c, dir, sizeof(dir)) == IEC_OK && strstr(dir, "wave.cfg"), "file dir");
    {
      char badf[8];
      int32_t badid = 0;
      badf[0] = 'w';
      badf[1] = 0x01;
      badf[2] = 0;
      expect(iec_client_file_open(c, badf, &badid, &sz) != IEC_OK, "file open control");
    }
    {
      uint32_t mt = 0;
      expect(iec_client_file_attr(c, "wave.cfg", &sz, &mt) == IEC_OK && sz == 3 && mt != 0, "file attr");
    }
    {
      uint8_t got[16];
      size_t gn = 0;
      expect(iec_client_file_get(c, "wave.cfg", got, sizeof(got), &gn) == IEC_OK && gn == 3, "get file");
      expect(memcmp(got, "abc", 3) == 0, "get file bytes");
    }
    expect(iec_client_file_obtain(c, "wave.cfg", "copy.cfg") == IEC_OK, "obtain file");
    expect(iec_client_file_add(c, "ied.cid", "CID", 3) == IEC_OK, "client file");
    expect(iec_client_file_obtain(c, "no-client.cfg", "miss.cid") != IEC_OK, "setfile missing");
    {
      char vendor[64], mdl[64], rev[32];
      expect(iec_client_identify(c, vendor, sizeof(vendor), mdl, sizeof(mdl), rev, sizeof(rev)) == IEC_OK,
             "setfile missing keeps assoc");
    }
    expect(iec_client_file_obtain(c, "ied.cid", "down.cid") == IEC_OK, "setfile pull");
    {
      const uint8_t *blob = NULL;
      size_t bl = 0;
      expect(iec_file_get(m, "down.cid", &blob, &bl) == IEC_OK && bl == 3 && blob && memcmp(blob, "CID", 3) == 0,
             "pulled cid");
    }
    {
      int32_t a = 0, b = 0;
      uint32_t sa = 0, sb = 0;
      expect(iec_client_file_open(c, "wave.cfg", &a, &sa) == IEC_OK, "open a");
      expect(iec_client_file_open(c, "copy.cfg", &b, &sb) == IEC_OK && a != b, "open b");
      expect(iec_client_file_close(c, a) == IEC_OK && iec_client_file_close(c, b) == IEC_OK, "close two");
    }
    {
      int32_t ids[5];
      uint32_t szs[5];
      int i, j;
      char nm[16];
      for (i = 0; i < 5; i++) {
        snprintf(nm, sizeof(nm), "slot%d.cfg", i);
        expect(iec_file_add(m, nm, "x", 1) == IEC_OK, "add slot file");
        expect(iec_client_file_open(c, nm, &ids[i], &szs[i]) == IEC_OK && szs[i] == 1, "open five");
        for (j = 0; j < i; j++) expect(ids[i] != ids[j], "frsm distinct");
      }
      for (i = 0; i < 5; i++) expect(iec_client_file_close(c, ids[i]) == IEC_OK, "close five");
      for (i = 0; i < 5; i++) {
        snprintf(nm, sizeof(nm), "slot%d.cfg", i);
        expect(iec_client_file_delete(c, nm) == IEC_OK, "delete slot file");
      }
    }
    expect(iec_client_file_attr(c, "copy.cfg", &sz, NULL) == IEC_OK && sz == 3, "obtained attr");
    expect(iec_client_file_open(c, "no-such.cfg", &frsm, &sz) == IEC_ERR_NOT_FOUND, "file open missing");
    expect(iec_client_file_open(c, "wave.cfg", &frsm, &sz) == IEC_OK && sz == 3, "file open");
    expect(iec_client_file_read(c, frsm, chunk, sizeof(chunk), &rn, &more) == IEC_OK && rn == 3 && more == 0,
           "file read"); /* 本库 moreFollows 是 1 字节 BOOLEAN */
    expect(iec_model_set_file_chunk(m, 16) == IEC_OK, "file chunk 16");
    {
      uint8_t big[20], part[8];
      int32_t fr2 = 0;
      uint32_t sz2 = 0;
      size_t n1 = 0, n2 = 0;
      int m1 = 0, m2 = 0;
      memset(big, 'Z', sizeof(big));
      expect(iec_file_add(m, "big.cfg", big, sizeof(big)) == IEC_OK, "add big file");
      expect(iec_client_file_open(c, "big.cfg", &fr2, &sz2) == IEC_OK && sz2 == 20, "open big");
      expect(iec_client_file_read(c, fr2, part, sizeof(part), &n1, &m1) == IEC_OK && n1 == 8 && m1 == 1, "read part");
      expect(iec_client_file_read(c, fr2, part, sizeof(part), &n2, &m2) == IEC_OK && n2 == 8, "read rest chunk");
      expect(iec_client_file_close(c, fr2) == IEC_OK, "close big");
    }
    expect(iec_model_set_file_chunk(m, 0) == IEC_OK, "file chunk restore");
    expect(memcmp(chunk, "abc", 3) == 0, "file bytes");
    expect(iec_client_file_close(c, frsm) == IEC_OK, "file close");
    expect(iec_client_file_rename(c, "wave.cfg", "wave2.cfg") == IEC_OK, "file rename");
    expect(iec_client_file_dir(c, dir, sizeof(dir)) == IEC_OK && strstr(dir, "wave2.cfg"), "renamed dir");
    expect(iec_client_log_read(c, "LLN0", logb, sizeof(logb)) == IEC_OK && strstr(logb, "trip"), "log read");
    expect(strstr(logb, "alarm") != NULL, "log has second");
    expect(iec_log_write(m, "LLN0", "x") == IEC_OK, "log one char");
    expect(iec_client_log_read(c, "LLN0", logb, sizeof(logb)) == IEC_OK && strstr(logb, "x") != NULL, "log one char read");
    {
      uint8_t jv[2048];
      size_t jn = 0;
      expect(iec_client_log_vars(c, "LLN0", jv, sizeof(jv), &jn) == IEC_OK, "client log vars");
    }
    {
      uint8_t eid[4] = {0, 0, 0, 0};
      char after[256];
      expect(iec_client_log_names(c, dir, sizeof(dir)) == IEC_OK && strstr(dir, "LLN0"), "log names");
      expect(iec_client_log_after(c, "LLN0", eid, sizeof(eid), after, sizeof(after)) == IEC_OK, "log after");
      expect(strstr(after, "alarm") != NULL, "after has later");
      expect(strstr(after, "trip") == NULL, "after skips first");
      {
        uint8_t eid8[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        expect(iec_client_log_after(c, "LLN0", eid8, sizeof(eid8), after, sizeof(after)) == IEC_OK, "log after 8");
        expect(strstr(after, "alarm") != NULL, "after 8 has later");
      }
      expect(iec_client_log_by_time(c, "LLN0", 0, 0xffffffffu, after, sizeof(after)) == IEC_OK,
             "log by time"); /* 起止是成对的 6 字节 BinaryTime */
      expect(strstr(after, "alarm") != NULL, "time window has alarm");
      expect(strstr(after, "trip") != NULL, "time window has trip");
      expect(iec_client_log_by_time(c, "LLN0", 1, 2, after, sizeof(after)) == IEC_OK, "log by time empty");
      expect(after[0] == 0, "time window skips both");
    }
    expect(iec_client_log_clear(c, "LLN0") == IEC_OK, "log clear");
    expect(iec_client_file_delete(c, "wave2.cfg") == IEC_OK, "file delete");
    expect(iec_client_file_delete(c, "copy.cfg") == IEC_OK, "delete copy");
    expect(iec_client_file_open(c, "wave2.cfg", &frsm, &sz) != IEC_OK, "file gone");
  }
  {
    char vendor[64], mdl[64], rev[32], sdir[512], text[160], kind[16];
    int ena = 0;
    uint32_t logi = 1, phy = 1, nent = 0, bits = 0;
    expect(iec_client_identify(c, vendor, sizeof(vendor), mdl, sizeof(mdl), rev, sizeof(rev)) == IEC_OK, "identify");
    expect(strstr(vendor, "iec61850") != NULL, "vendor");
    expect(strstr(rev, "Ed2.1") != NULL, "identify edition");
    {
      char tiny[4];
      expect(iec_client_identify(c, tiny, sizeof(tiny), mdl, sizeof(mdl), rev, sizeof(rev)) != IEC_OK,
             "identify dest too small");
    }
    {
      char tiny[8];
      expect(iec_client_names(c, "DEMOLD0", tiny, sizeof(tiny)) != IEC_OK, "names dest too small");
    }
    expect(iec_client_server_dir(c, sdir, sizeof(sdir)) == IEC_OK && strstr(sdir, "DEMOLD0"), "server dir");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$LG$lcb$LogEna", &ena) == IEC_OK && ena == 1, "lcb ena");
    expect(iec_client_cb_enabled(c, "DEMOLD0", "LLN0$LG$lcb", &ena) == IEC_OK && ena == 1, "cb enabled lcb");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$SP$SGCB", 1) != IEC_OK, "sgcb no ena");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$LG$lcb", 0) == IEC_OK, "lcb stop");
    expect(iec_client_lcb_intgpd(c, "DEMOLD0", "LLN0$LG$lcb", 50) == IEC_OK, "lcb intg");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$LG$lcb$IntgPd", &nent) == IEC_OK && nent == 50, "lcb intg 50");
    expect(iec_client_lcb_intgpd(c, "DEMOLD0", "LLN0$LG$lcb$IntgPd", 0) == IEC_OK, "lcb intg restore");
    expect(iec_client_lcb_buftm(c, "DEMOLD0", "LLN0$LG$lcb", 10) == IEC_OK, "lcb buftm");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$LG$lcb$BufTm", &nent) == IEC_OK && nent == 10, "lcb buftm 10");
    expect(iec_client_lcb_buftm(c, "DEMOLD0", "LLN0$LG$lcb$BufTm", 0) == IEC_OK, "lcb buftm restore");
    expect(iec_client_lcb_trgops(c, "DEMOLD0", "LLN0$LG$lcb", 0x16u) == IEC_OK, "lcb trg");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$LG$lcb$TrgOps", &bits) == IEC_OK && bits == 0x16u, "lcb trg stored");
    expect(iec_client_lcb_optflds(c, "DEMOLD0", "LLN0$LG$lcb", 0x0eu) == IEC_OK, "lcb opt");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$LG$lcb$OptFlds", &bits) == IEC_OK && bits == 0x0eu, "lcb opt stored");
    expect(iec_client_lcb_optflds(c, "DEMOLD0", "LLN0$LG$lcb$OptFlds", 0) == IEC_OK, "lcb opt restore");
    expect(iec_client_lcb_datset(c, "DEMOLD0", "LLN0$LG$lcb", "dsMeas") == IEC_OK, "lcb datset write");
    {
      char oldref[160];
      oldref[0] = 0;
      expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$LG$lcb$LogRef", oldref, sizeof(oldref)) == IEC_OK &&
                 strcmp(oldref, "DEMOLD0/LLN0") == 0,
             "lcb logref read"); /* MMS LogRef 写成 domain/日志名 */
      expect(strstr(oldref, "LLN0") != NULL && strchr(oldref, '/') != NULL, "lcb logref mms");
      expect(iec_client_lcb_logref(c, "DEMOLD0", "LLN0$LG$lcb", "altLog") == IEC_OK, "lcb logref write");
      expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$LG$lcb$LogRef", text, sizeof(text)) == IEC_OK &&
                 strcmp(text, "DEMOLD0/altLog") == 0,
             "lcb logref alt");
      expect(strcmp(text, "altLog") != 0, "lcb logref not short");
      expect(iec_client_lcb_logref(c, "DEMOLD0", "LLN0$LG$lcb$LogRef", oldref) == IEC_OK, "lcb logref restore");
      expect(iec_client_lcb_logref(c, "DEMOLD0", "LLN0$LG$lcb", "") != IEC_OK, "lcb logref empty");
    }
    expect(iec_client_lcb_intgpd(c, "DEMOLD0", "LLN0$GO$gcb", 50) != IEC_OK, "lcb not goose");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$LG$lcb$LogEna", 1) == IEC_OK, "lcb start");
    expect(iec_client_lcb_intgpd(c, "DEMOLD0", "LLN0$LG$lcb", 50) != IEC_OK, "lcb locked");
    expect(iec_client_lcb_optflds(c, "DEMOLD0", "LLN0$LG$lcb", 0x0eu) != IEC_OK, "lcb opt locked");
    expect(iec_client_lcb_logref(c, "DEMOLD0", "LLN0$LG$lcb", "altLog") != IEC_OK, "lcb logref locked");
    expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$LG$lcb$DatSet", text, sizeof(text)) == IEC_OK &&
               strstr(text, "dsMeas") != NULL,
           "lcb datset");
    expect(iec_client_status(c, &logi, &phy) == IEC_OK && logi == 0 && phy == 0, "status");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "bool") == 0,
           "data def");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "array") == 0,
           "array def");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$ST$AnIn2$mod", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "int") == 0,
           "enum def int");
    {
      char et[64];
      expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$ST$AnIn2$mod", et, sizeof(et)) == IEC_OK &&
                 strstr(et, "int8") != NULL,
             "enum type int8");
    }
    {
      char text[160];
      expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$ST$Ind1", text, sizeof(text)) == IEC_OK &&
                 strstr(text, "stVal:bool") && strstr(text, "q:bitstr"),
             "nested def");
      expect(iec_client_read_float(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal(0)", &f) == IEC_OK, "array mms index");
      {
        uint8_t alt[64];
        uint8_t wr[7];
        size_t an = 0;
        uint32_t bits = 0;
        float wv = 2.5f;
        memcpy(&bits, &wv, 4);
        wr[0] = 0x87;
        wr[1] = 5;
        wr[2] = 8;
        wr[3] = (uint8_t)(bits >> 24);
        wr[4] = (uint8_t)(bits >> 16);
        wr[5] = (uint8_t)(bits >> 8);
        wr[6] = (uint8_t)bits;
        expect(iec_client_read_alt(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal", 0, NULL, alt, sizeof(alt), &an) == IEC_OK &&
                   an > 0,
               "alt client read");
        expect(iec_client_read_alt(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal", 9, NULL, alt, sizeof(alt), &an) != IEC_OK,
               "alt client oob");
        expect(iec_client_write_alt(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal", 1, NULL, wr, sizeof(wr)) == IEC_OK,
               "alt client write");
        {
          uint8_t two[14];
          memcpy(two, wr, sizeof(wr));
          memcpy(two + sizeof(wr), wr, sizeof(wr));
          expect(iec_client_write_alt(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal", 1, NULL, two, sizeof(two)) == IEC_ERR_PARSE,
                 "alt client write two data");
        }
        expect(iec_client_read_float(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal$1", &f) == IEC_OK && f > 2.4f && f < 2.6f,
               "alt client write readback");
      }
    }
    expect(iec_client_log_status(c, "LLN0", &nent) == IEC_OK, "log status");
    expect(iec_client_log_status(c, "NOLOG", &nent) == IEC_ERR_NOT_FOUND, "log status missing mms");
    expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$MS$svcb$DatSet", text, sizeof(text)) == IEC_OK &&
               strstr(text, "dsMeas") != NULL,
           "sv datset");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$GO$gcb$NdsCom", &ena) == IEC_OK && ena == 0, "ndscom");
  }
  {
    char dsn[1024];
    char dir[1024];
    uint8_t vals[512];
    size_t vn = 0;
    const char *tmp_mem[] = {"GGIO1$ST$Ind1$stVal"};
    const uint8_t onv[] = {0x83, 0x82, 0x00, 0x01, 0x01};
    expect(iec_client_dataset_names(c, "DEMOLD0", dsn, sizeof(dsn)) == IEC_OK, "dataset names");
    expect(strstr(dsn, "LLN0$dsMeas") != NULL, "has dsMeas");
    expect(iec_client_dataset_dir(c, "DEMOLD0", "LLN0$dsMeas", dir, sizeof(dir)) == IEC_OK, "dataset dir");
    expect(iec_client_dataset_dir(c, "DEMOLD0", "LLN0$noSuchDs", dir, sizeof(dir)) == IEC_ERR_NOT_FOUND, "missing dataset");
    {
      int miss = 0;
      expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$NoSuch$stVal", &miss) == IEC_ERR_NOT_FOUND, "read missing");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$NoSuch$stVal", 1) == IEC_ERR_NOT_FOUND, "write missing");
    }
    expect(strstr(dir, "GGIO1$ST$Ind1$stVal") != NULL, "dir stVal");
    expect(strstr(dir, "GGIO1$MX$AnIn1$mag$f") != NULL, "dir mag");
    expect(iec_client_read_dataset(c, "DEMOLD0", "LLN0$dsMeas", vals, sizeof(vals), &vn) == IEC_OK && vn > 0,
           "get dataset");
    expect(find_pat(vals, vn, onv, sizeof(onv)), "dataset has bool 1");
    expect(iec_client_delete_dataset(c, "DEMOLD0", "LLN0$dsMeas") != IEC_OK, "scl dataset stays");
    {
      const char *badm[1];
      char badn[8];
      badn[0] = 'G';
      badn[1] = 0x01;
      badn[2] = 0;
      badm[0] = badn;
      expect(iec_client_create_dataset(c, "DEMOLD0", "LLN0$dsBad", badm, 1) != IEC_OK, "create dataset control");
    }
    expect(iec_client_create_dataset(c, "DEMOLD0", "LLN0$dsEmpty", tmp_mem, 0) == IEC_ERR_ARG, "create dataset empty");
    {
      const char *dupm[] = {"GGIO1$ST$Ind1$stVal", "GGIO1$ST$Ind1$stVal"};
      expect(iec_client_create_dataset(c, "DEMOLD0", "LLN0$dsDupM", dupm, 2) != IEC_OK, "create dataset dup mem");
    }
    expect(iec_client_create_dataset(c, "DEMOLD0", "LLN0$dsTmp", tmp_mem, 1) == IEC_OK, "create dataset");
    expect(iec_client_create_dataset(c, "DEMOLD0", "LLN0$dsTmp", tmp_mem, 1) == IEC_ERR_STATE, "create dataset dup");
    expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$dsTmp") == 1, "ds dyn created");
    {
      const uint8_t offv[] = {0x83, 0x82, 0x00, 0x01, 0x00};
      expect(iec_client_write_dataset(c, "DEMOLD0", "LLN0$dsTmp", offv, sizeof(offv)) == IEC_OK, "set dataset");
      expect(iec_client_read_dataset(c, "DEMOLD0", "LLN0$dsTmp", vals, sizeof(vals), &vn) == IEC_OK, "read after set");
      expect(find_pat(vals, vn, offv, sizeof(offv)), "dataset wrote 0");
      expect(iec_client_write_dataset(c, "DEMOLD0", "LLN0$dsTmp", onv, sizeof(onv)) == IEC_OK, "restore dataset");
    }
    expect(iec_client_read_dataset(c, "DEMOLD0", "LLN0$dsTmp", vals, sizeof(vals), &vn) == IEC_OK, "read created");
    expect(find_pat(vals, vn, onv, sizeof(onv)), "created has bool 1");
    expect(iec_client_delete_dataset(c, "DEMOLD0", "LLN0$dsTmp") == IEC_OK, "delete created");
    expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$dsTmp") == 0, "ds dyn gone");
    expect(iec_client_read_dataset(c, "DEMOLD0", "LLN0$dsTmp", vals, sizeof(vals), &vn) != IEC_OK, "gone");
  }
  {
    uint32_t u = 0;
    uint32_t bits = 0;
    int bv = 0;
    int32_t sec = -1;
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$SP$SGCB$NumOfSG", &u) == IEC_OK && u == 2, "num of sg");
    expect(iec_sg_count(m) == 2, "device num of sg");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$SP$SGCB$ActSG", &u) == IEC_OK && u == 1, "act sg");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$SG$SetA$setVal", 1) != IEC_OK, "sg not writable");
    expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg");
    expect(iec_sg_edit(m) == 2, "device edit after mms");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$SE$SetA$setVal", 1) == IEC_OK, "write se");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$SG$SetA$setVal", &bv) == IEC_OK && bv == 0, "active unchanged");
    expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm edit");
    expect(iec_client_sg_select_active(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "switch sg");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$SG$SetA$setVal", &bv) == IEC_OK && bv == 1, "group 2 visible");
    expect(iec_sg_reserve(m, 8, 7) == IEC_OK, "sg hold other");
    expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) != IEC_OK, "sg resv edit");
    expect(iec_client_sg_select_active(c, "DEMOLD0", "LLN0$SP$SGCB", 1) != IEC_OK, "sg resv act");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$SP$SGCB", 5) != IEC_OK, "sg resv steal");
    expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) != IEC_OK, "sg resv edit again");
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "sg local edit");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$SE$SetA$setVal", 0) != IEC_OK, "sg resv se");
    expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") != IEC_OK, "sg resv confirm");
    expect(iec_sg_reserve(m, 0, 0) == IEC_OK, "sg hold release");
    expect(iec_sg_select_edit(m, 0) == IEC_OK, "sg local unedit");
    {
      int64_t z = 0;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg int64 mms");
      expect(iec_client_write_int64(c, "DEMOLD0", "LLN0$SG$SetI64$setVal", ((int64_t)1) << 40) != IEC_OK,
             "sg int64 not writable");
      expect(iec_client_write_int64(c, "DEMOLD0", "LLN0$SE$SetI64$setVal", ((int64_t)1) << 40) == IEC_OK,
             "write se int64");
      expect(iec_client_read_int64(c, "DEMOLD0", "LLN0$SG$SetI64$setVal", &z) == IEC_OK && z == 0,
             "int64 active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm int64 mms");
      expect(iec_client_read_int64(c, "DEMOLD0", "LLN0$SG$SetI64$setVal", &z) == IEC_OK && z == (((int64_t)1) << 40),
             "group 2 int64 mms");
    }
    {
      uint8_t be[16], got[16];
      memset(be, 0, 16);
      be[0] = 0x7f;
      be[15] = 0xaa;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg int128 mms");
      expect(iec_client_write_int128(c, "DEMOLD0", "LLN0$SG$SetI128$setVal", be) != IEC_OK,
             "sg int128 not writable");
      expect(iec_client_write_int128(c, "DEMOLD0", "LLN0$SE$SetI128$setVal", be) == IEC_OK,
             "write se int128");
      memset(got, 0xff, 16);
      expect(iec_client_read_int128(c, "DEMOLD0", "LLN0$SG$SetI128$setVal", got) == IEC_OK &&
                 memcmp(got, be, 16) != 0,
             "int128 active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm int128 mms");
      memset(got, 0, 16);
      expect(iec_client_read_int128(c, "DEMOLD0", "LLN0$SG$SetI128$setVal", got) == IEC_OK &&
                 memcmp(got, be, 16) == 0,
             "group 2 int128 mms");
    }
    {
      uint8_t be[16], got[16];
      memset(be, 0, 16);
      be[0] = 0x80;
      be[15] = 0xbb;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg uint128 mms");
      expect(iec_client_write_uint128(c, "DEMOLD0", "LLN0$SG$SetU128$setVal", be) != IEC_OK,
             "sg uint128 not writable");
      expect(iec_client_write_uint128(c, "DEMOLD0", "LLN0$SE$SetU128$setVal", be) == IEC_OK,
             "write se uint128");
      memset(got, 0xff, 16);
      expect(iec_client_read_uint128(c, "DEMOLD0", "LLN0$SG$SetU128$setVal", got) == IEC_OK &&
                 memcmp(got, be, 16) != 0,
             "uint128 active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm uint128 mms");
      memset(got, 0, 16);
      expect(iec_client_read_uint128(c, "DEMOLD0", "LLN0$SG$SetU128$setVal", got) == IEC_OK &&
                 memcmp(got, be, 16) == 0,
             "group 2 uint128 mms");
    }
    {
      uint32_t orig = 0, bits = 0;
      uint32_t nw;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg bitstr mms");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$SG$SetChk$setVal", &orig) == IEC_OK, "bitstr sg orig");
      nw = orig == 1u ? 2u : 1u;
      expect(iec_client_write_bitstr(c, "DEMOLD0", "LLN0$SG$SetChk$setVal", nw, 2) != IEC_OK,
             "sg bitstr not writable");
      expect(iec_client_write_bitstr(c, "DEMOLD0", "LLN0$SE$SetChk$setVal", nw, 2) == IEC_OK,
             "write se bitstr");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$SG$SetChk$setVal", &bits) == IEC_OK && bits == orig,
             "bitstr active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm bitstr mms");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$SG$SetChk$setVal", &bits) == IEC_OK && bits == nw,
             "group 2 bitstr mms");
    }
    {
      uint64_t z = 0;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg uint64 mms");
      expect(iec_client_write_uint64(c, "DEMOLD0", "LLN0$SG$SetU64$setVal", ((uint64_t)1) << 40) != IEC_OK,
             "sg uint64 not writable");
      expect(iec_client_write_uint64(c, "DEMOLD0", "LLN0$SE$SetU64$setVal", ((uint64_t)1) << 40) == IEC_OK,
             "write se uint64");
      expect(iec_client_read_uint64(c, "DEMOLD0", "LLN0$SG$SetU64$setVal", &z) == IEC_OK && z == 0,
             "uint64 active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm uint64 mms");
      expect(iec_client_read_uint64(c, "DEMOLD0", "LLN0$SG$SetU64$setVal", &z) == IEC_OK && z == (((uint64_t)1) << 40),
             "group 2 uint64 mms");
    }
    {
      double z = 0;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg double mms");
      expect(iec_client_write_double(c, "DEMOLD0", "LLN0$SG$SetF64$setVal", 2.718281828) != IEC_OK,
             "sg double not writable");
      expect(iec_client_write_double(c, "DEMOLD0", "LLN0$SE$SetF64$setVal", 2.718281828) == IEC_OK, "write se double");
      expect(iec_client_read_double(c, "DEMOLD0", "LLN0$SG$SetF64$setVal", &z) == IEC_OK && z > -0.01 && z < 0.01,
             "double active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm double mms");
      expect(iec_client_read_double(c, "DEMOLD0", "LLN0$SG$SetF64$setVal", &z) == IEC_OK && z > 2.718 && z < 2.719,
             "group 2 double mms");
    }
    {
      char u[16];
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg utf8 mms");
      expect(iec_client_write_utf8(c, "DEMOLD0", "LLN0$SG$SetUs$setVal", "\xCE\xB1") != IEC_OK, "sg utf8 not writable");
      expect(iec_client_write_utf8(c, "DEMOLD0", "LLN0$SE$SetUs$setVal", "\xCE\xB1") == IEC_OK, "write se utf8");
      expect(iec_client_read_utf8(c, "DEMOLD0", "LLN0$SG$SetUs$setVal", u, sizeof(u)) == IEC_OK && u[0] == 0,
             "utf8 active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm utf8 mms");
      expect(iec_client_read_utf8(c, "DEMOLD0", "LLN0$SG$SetUs$setVal", u, sizeof(u)) == IEC_OK &&
                 strcmp(u, "\xCE\xB1") == 0,
             "group 2 utf8 mms");
    }
    {
      uint8_t tu[8], to[8];
      memset(tu, 0, 8);
      tu[3] = 9;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg utc mms");
      expect(iec_client_write_utc(c, "DEMOLD0", "LLN0$SG$SetT$setVal", tu) != IEC_OK, "sg utc not writable");
      expect(iec_client_write_utc(c, "DEMOLD0", "LLN0$SE$SetT$setVal", tu) == IEC_OK, "write se utc");
      memset(to, 0xff, 8);
      expect(iec_client_read_utc(c, "DEMOLD0", "LLN0$SG$SetT$setVal", to) == IEC_OK && to[3] == 0, "utc active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm utc mms");
      expect(iec_client_read_utc(c, "DEMOLD0", "LLN0$SG$SetT$setVal", to) == IEC_OK && to[3] == 9, "group 2 utc mms");
    }
    {
      uint8_t ob[8], og[8];
      size_t on = 0;
      memset(ob, 0xab, 8);
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg octet mms");
      expect(iec_client_write_octets(c, "DEMOLD0", "LLN0$SG$SetB$setVal", ob, 8) != IEC_OK, "sg octet not writable");
      expect(iec_client_write_octets(c, "DEMOLD0", "LLN0$SE$SetB$setVal", ob, 8) == IEC_OK, "write se octet");
      memset(og, 0, 8);
      expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$SG$SetB$setVal", og, sizeof(og), &on) == IEC_OK && on == 0,
             "octet active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm octet mms");
      expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$SG$SetB$setVal", og, sizeof(og), &on) == IEC_OK && on == 8 &&
                 og[0] == 0xab,
             "group 2 octet mms");
    }
    expect(iec_client_write_int(c, "DEMOLD0", "LLN0$ST$Beh$stVal", IEC_BEH_TEST) == IEC_OK, "beh test mms");
    expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 7, 1, 0) == IEC_OK, "operate test");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 0, "test does not move");
    expect(iec_client_write_int(c, "DEMOLD0", "LLN0$ST$Beh$stVal", IEC_BEH_ON) == IEC_OK, "beh on mms");
    expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 8, 0, 0) == IEC_OK, "operate");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 2, "dbpos on");
    expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 9, 0, IEC_CHK_SYNCHRO) != IEC_OK,
           "position reached mms");
    expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 0, 9, 0, IEC_CHK_SYNCHRO) == IEC_OK,
           "check without handler");
    iec_control_set_handler(m, on_ctl_synchro, NULL);
    expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 9, 0, IEC_CHK_SYNCHRO) != IEC_OK,
           "synchro by app");
    iec_control_set_handler(m, NULL, NULL);
    {
      uint8_t note[1024];
      size_t nlen = 0;
      const uint8_t cause11[] = {0x85, 0x82, 0x00, 0x01, 0x0b};
      const uint8_t cause18[] = {0x85, 0x82, 0x00, 0x01, 0x12};
      expect(iec_client_control_note(c, note, sizeof(note), &nlen) == IEC_OK, "last appl");
      expect(memmem_id(note, nlen, "DEMOLD0/CSWI1$CO$Pos"), "control object mms");
      expect(!memmem_id(note, nlen, "CSWI1.Pos"), "control object not dotted");
      expect(find_pat(note, nlen, cause11, sizeof(cause11)), "addcause synchro");
      {
        IecCtlNote cn;
        memset(&cn, 0, sizeof(cn));
        expect(iec_parse_control_note(note, nlen, &cn) == IEC_OK, "parse last appl pdu");
        expect(iec_client_parse_control_note(c, &cn) == IEC_OK, "parse last appl");
        expect(cn.last_appl && cn.add_cause == IEC_CAUSE_BLOCKED_BY_SYNCHROCHECK, "parsed synchro");
        expect(strstr(cn.item, "LastApplError") != NULL && strcmp(cn.obj_ref, "DEMOLD0/CSWI1$CO$Pos") == 0, "parsed obj mms");
        if (nlen > 4) {
          uint8_t *tail = (uint8_t *)malloc(nlen + 1);
          expect(tail != NULL, "ctl note tail alloc");
          if (tail) {
            memcpy(tail, note, nlen);
            tail[nlen] = 0xff;
            expect(iec_parse_control_note(tail, nlen + 1, &cn) != IEC_OK, "ctl note leftover");
            expect(iec_parse_control_note(note, nlen > 8 ? nlen - 4 : 1, &cn) != IEC_OK, "ctl note truncated");
            free(tail);
          }
        }
      }
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 14, 0, 0) == IEC_OK,
             "pos on before sbo"); /* 前面已分到 off，再 operate 0 会 POSITION_REACHED */
      expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 4) == IEC_OK, "set sbo");
      {
        char sbo4[160];
        sbo4[0] = 0;
        expect(iec_client_select(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", sbo4, sizeof(sbo4)) == IEC_OK, "sbo model 4");
        expect(strcmp(sbo4, "DEMOLD0/CSWI1$CO$Pos") == 0, "sbo model 4 ref");
        expect(iec_client_control_cancel(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 0, 10, 0, 0) == IEC_OK, "sbo model 4 cancel");
      }
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 0, 10, 0, 0) != IEC_OK, "operate without select");
      nlen = 0;
      expect(iec_client_control_note(c, note, sizeof(note), &nlen) == IEC_OK, "last appl select");
      expect(find_pat(note, nlen, cause18, sizeof(cause18)), "addcause not selected");
      expect(iec_client_select_with_value(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 0, 11, 0, 0) == IEC_OK, "select");
      expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 1) != IEC_OK, "ctlModel locked");
      {
        const uint8_t cause26[] = {0x85, 0x82, 0x00, 0x01, 0x1a};
        expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 11, 0, 0) != IEC_OK, "select value mismatch");
        nlen = 0;
        expect(iec_client_control_note(c, note, sizeof(note), &nlen) == IEC_OK, "mismatch note");
        expect(find_pat(note, nlen, cause26, sizeof(cause26)), "addcause inconsistent");
      }
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$SBOw", 0, 11, 0, 0) == IEC_OK, "select again value");
      expect(iec_client_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 0, 256, 0, 0) == IEC_ERR_ARG, "ctlnum range");
      expect(iec_client_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 0, 11, 0, 4) == IEC_ERR_ARG, "check range");
      expect(iec_client_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 0, 11, 0, 0) == IEC_OK, "operate after select");
      nlen = 0;
      expect(iec_client_control_note(c, note, sizeof(note), &nlen) == IEC_OK, "cmd term");
      expect(memmem_id(note, nlen, "CSWI1$CO$Pos$Oper"), "term oper");
      {
        IecCtlNote cn;
        memset(&cn, 0, sizeof(cn));
        expect(iec_client_parse_control_note(c, &cn) == IEC_OK && !cn.last_appl, "parse term");
        expect(strstr(cn.item, "$Oper") != NULL && cn.error == 0, "term item");
      }
      expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 1, "dbpos off");
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$SBOw", 1, 12, 0, 0) == IEC_OK, "select again");
      expect(iec_client_control_cancel(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 12, 0, 0) == IEC_OK, "cancel");
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 12, 0, 0) != IEC_OK, "operate after cancel");
      expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 2) == IEC_OK, "set sbo normal");
      {
        char sbo[160];
        sbo[0] = 0;
        expect(iec_client_select(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", sbo, sizeof(sbo)) == IEC_OK, "select sbo");
        expect(strcmp(sbo, "DEMOLD0/CSWI1$CO$Pos") == 0, "sbo returns mms object");
      }
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 13, 0, 0) == IEC_OK, "operate after sbo");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 2, "dbpos on again");
      expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 1) == IEC_OK, "pos direct for time");
      {
        char sbo[160];
        sbo[0] = 0;
        expect(iec_client_select(c, "DEMOLD0", "CSWI1$CO$Pos", sbo, sizeof(sbo)) != IEC_OK, "select not sbo");
      }
      {
        uint8_t tm[8];
        uint32_t t0;
        iec_time_now(tm);
        iec_time_from_unix(iec_time_to_unix(tm) + 2, 0, 0, tm);
        expect(iec_client_time_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 0, 21, 0, 0, tm) == IEC_OK, "time operate hang");
        expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 2,
               "time not yet");
        t0 = iec_mono_ms();
        bits = 2;
        while (bits == 2 && (uint32_t)(iec_mono_ms() - t0) < 3000u) {
#ifdef _WIN32
          Sleep(50);
#else
          usleep(50000);
#endif
          if (iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) != IEC_OK) bits = 2;
        }
        expect(bits == 1, "time operate applied");
        iec_time_from_unix(1, 0, 0, tm);
        expect(iec_client_time_operate(c, "DEMOLD0", "CSWI1$CO$Pos$SBOw", 1, 22, 0, 0, tm) == IEC_OK,
               "time operate past");
        expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 2,
               "time operate past on");
      }
      expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 2) == IEC_OK, "pos sbo restore");
    }
    expect(iec_client_set_edition_name(c, "Ed2.1") == IEC_OK, "client Ed2.1");
    expect(strcmp(iec_client_edition_name(c), "Ed2.1") == 0, "client edition name");
    expect(iec_client_edition_has(c, IEC_FEAT_TEST_MODE) != 0, "client has TestMode");
    expect(iec_client_set_edition_name(c, "Ed1") == IEC_OK, "client Ed1");
    expect(iec_client_edition_has(c, IEC_FEAT_TEST_MODE) == 0, "Ed1 no TestMode");
    expect(iec_client_set_edition_name(c, "Ed2.1") == IEC_OK, "client Ed2.1 again");
    {
      int i;
      int32_t excl = 0;
      for (i = 0; i < iec_report_count(m); i++)
        if (iec_report_buffered(m, i)) expect(iec_report_set_resv_excl(m, i, 1) == IEC_OK, "resv excl on");
      expect(iec_client_read_int(c, "DEMOLD0", "LLN0$BR$brcb01$ResvTms", &excl) == IEC_OK && excl == -1,
             "ResvTms -1");
      expect(iec_client_write_int(c, "DEMOLD0", "LLN0$BR$brcb01$ResvTms", 3) != IEC_OK, "excl deny");
      expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 1) != IEC_OK, "excl rptena");
      expect(iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01", 0xdeu) != IEC_OK, "excl opt");
      expect(iec_client_report_gi(c, "DEMOLD0", "LLN0$BR$brcb01") != IEC_OK, "excl gi");
      expect(iec_client_report_purge(c, "DEMOLD0", "LLN0$BR$brcb01") != IEC_OK, "excl purge");
      {
        uint8_t zid[8];
        memset(zid, 0, sizeof(zid));
        expect(iec_client_report_sync(c, "DEMOLD0", "LLN0$BR$brcb01", zid) != IEC_OK, "excl entry");
      }
      for (i = 0; i < iec_report_count(m); i++)
        if (iec_report_buffered(m, i)) expect(iec_report_set_resv_excl(m, i, 0) == IEC_OK, "resv excl off");
    }
    expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "server Ed1");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$BR$brcb01", 3) != IEC_OK, "Ed1 no ResvTms");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$GO$gcb$FixedOffs", &bv) != IEC_OK, "Ed1 no FixedOffs");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$MS$svcb$FixedOffs", &bv) != IEC_OK, "Ed1 no Sv FixedOffs");
    expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "server Ed2.1");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$BR$brcb01", 3) == IEC_OK, "reserve brcb");
    expect(iec_client_cb_reserved(c, "DEMOLD0", "LLN0$BR$brcb01", &sec) == IEC_OK && sec >= 1 && sec <= 3, "resv left");
    {
      uint8_t own[64];
      size_t on = 0;
      memset(own, 0, sizeof(own));
      expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$BR$brcb01$Owner", own, sizeof(own), &on) == IEC_OK && on > 0,
             "resv owner");
    }
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$BR$brcb01$ResvTms", 0) == IEC_OK, "release brcb");
    expect(iec_client_cb_reserved(c, "DEMOLD0", "LLN0$BR$brcb01", &sec) == IEC_OK && sec == 0, "resv cleared");
    {
      uint8_t own[64];
      size_t on = 0;
      memset(own, 0, sizeof(own));
      expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$BR$brcb01$Owner", own, sizeof(own), &on) == IEC_OK && on == 0,
             "resv owner cleared");
    }
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$RP$urcb01", 1) == IEC_OK, "urcb resv");
    expect(iec_client_cb_reserved(c, "DEMOLD0", "LLN0$RP$urcb01", &sec) == IEC_OK && sec == 1, "urcb reserved");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$RP$urcb01$Resv", 0) == IEC_OK, "urcb release");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$MS$svcb", 1) != IEC_OK, "msvcb no resv");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$US$usvcb", 1) == IEC_OK, "usvcb resv");
    expect(iec_client_cb_reserved(c, "DEMOLD0", "LLN0$US$usvcb", &sec) == IEC_OK && sec == 1, "usvcb reserved");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$US$usvcb", 0) != IEC_OK, "usvcb locked while ena");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$US$usvcb", 0) == IEC_OK, "usvcb stop");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$US$usvcb$Resv", 0) == IEC_OK, "usvcb release");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$US$usvcb", 1) == IEC_OK, "usvcb start");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$SP$SGCB", 5) == IEC_OK, "sg resv");
    expect(iec_client_cb_reserved(c, "DEMOLD0", "LLN0$SP$SGCB", &sec) == IEC_OK && sec >= 1, "sg reserved");
    expect(iec_sg_resv_tms(m) >= 1, "device sg resv tms");
    expect(iec_sg_resv_owner(m) != 0, "device sg resv owner");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$SP$SGCB", 0) == IEC_OK, "sg release");
    expect(iec_sg_resv_tms(m) == 0, "device sg resv cleared");
    expect(iec_sg_resv_owner(m) == 0, "device sg owner cleared");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$GO$gcb", 1) != IEC_OK, "gocb no resv");
    {
      IecRcbInfo ri;
      IecGoCbInfo gi;
      IecSvCbInfo si;
      memset(&ri, 0, sizeof(ri));
      memset(&gi, 0, sizeof(gi));
      memset(&si, 0, sizeof(si));
      expect(iec_client_get_rcb(c, "DEMOLD0", "LLN0$BR$brcb01", &ri) == IEC_OK, "get rcb");
      expect(ri.buffered && strstr(ri.datset, "dsMeas"), "rcb datset");
      expect(ri.gi == 0 && ri.purge_buf == 0, "rcb gi purge");
      expect(ri.owner_n == 0 || ri.owner_n == 4 || ri.owner_n == 16, "rcb owner len");
      expect(iec_client_get_gocb(c, "DEMOLD0", "LLN0$GO$gcb", &gi) == IEC_OK, "get gocb");
      expect(strcmp(gi.datset, "DEMOLD0/LLN0$dsMeas") == 0, "gocb datset mms");
      expect(gi.enabled && gi.min_ms == 10 && gi.max_ms == 1000, "gocb times");
      expect(gi.fixed_offs != 0, "gocb fixed offs");
      expect(strstr(gi.go_cb_ref, "$GO$") != NULL, "gocb ref");
      expect(gi.mac[0] == 0x01 && gi.mac[1] == 0x0c && gi.mac[2] == 0xcd && gi.mac[3] == 0x01, "gocb mac");
      expect(iec_client_get_svcb(c, "DEMOLD0", "LLN0$MS$svcb", &si) == IEC_OK, "get svcb");
      expect(si.enabled && si.smp_rate == 80, "svcb rate");
      expect(si.noasdu == 1, "svcb noasdu");
      expect(si.smp_mod == 0, "svcb smpmod");
      expect(si.mac[0] == 0x01 && si.mac[1] == 0x0c && si.mac[2] == 0xcd && si.mac[3] == 0x04, "svcb mac");
      expect(strstr(si.sv_cb_ref, "$MS$") != NULL, "svcb ref");
      expect(iec_client_get_svcb(c, "DEMOLD0", "LLN0$US$usvcb", &si) == IEC_OK, "get usvcb");
      expect(si.enabled && strstr(si.sv_id, "usvcb") != NULL && si.resv == 0, "usvcb id");
      {
        IecSgCbInfo sg;
        IecLcbInfo lb;
        uint8_t zid[8];
        memset(&sg, 0, sizeof(sg));
        memset(&lb, 0, sizeof(lb));
        memset(zid, 0, sizeof(zid));
        expect(iec_client_get_sgcb(c, "DEMOLD0", "LLN0$SP$SGCB", &sg) == IEC_OK && sg.num == 2 && sg.act == 2, "get sgcb");
        expect(sg.edit == 2, "sgcb edit");
        expect(sg.cnf_edit == 0, "cnf edit read");
        expect(sg.lact_tm[0] || sg.lact_tm[1] || sg.lact_tm[2] || sg.lact_tm[3], "lact tm");
        {
          uint8_t lt[8];
          expect(iec_sg_last_act(m, lt) == IEC_OK, "device lact");
          expect(memcmp(lt, sg.lact_tm, 8) == 0, "lact match");
        }
        expect(iec_client_get_lcb(c, "DEMOLD0", "LLN0$LG$lcb", &lb) == IEC_OK && lb.enabled, "get lcb");
        expect(strstr(lb.datset, "dsMeas") != NULL, "lcb datset");
        expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$RP$urcb01$RptEna", 1) == IEC_OK, "urcb ena");
        expect(iec_client_report_gi(c, "DEMOLD0", "LLN0$RP$urcb01") == IEC_OK, "report gi");
        expect(iec_client_report_purge(c, "DEMOLD0", "LLN0$BR$brcb01") == IEC_OK, "report purge");
        expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 1) == IEC_OK, "brcb ena");
        expect(iec_client_report_purge(c, "DEMOLD0", "LLN0$BR$brcb01") != IEC_OK, "purge locked");
        expect(iec_client_report_sync(c, "DEMOLD0", "LLN0$BR$brcb01", zid) != IEC_OK, "entry locked");
        expect(iec_client_report_purge(c, "DEMOLD0", "LLN0$RP$urcb01") != IEC_OK, "urcb no purge");
        expect(iec_client_report_sync(c, "DEMOLD0", "LLN0$RP$urcb01", zid) != IEC_OK, "urcb no entry");
      }
    }
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$MinTime", &u) == IEC_OK && u == 10, "goose min time");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$MaxTime", &u) == IEC_OK && u == 1000, "goose max time");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$GO$gcb$GoEna", &bv) == IEC_OK && bv == 1, "goose enabled");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$GO$gcb", 0) == IEC_OK, "goose stop");
    expect(iec_client_cb_enabled(c, "DEMOLD0", "LLN0$GO$gcb$GoEna", &bv) == IEC_OK && bv == 0, "goose stopped");
    {
      uint8_t mac[6], prio = 0;
      uint16_t vlan = 0, appid = 0, old_app = 0;
      expect(iec_client_read_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, &prio, &vlan, &appid) == IEC_OK, "read phy");
      expect(mac[0] == 0x01 && mac[5] == 0x10 && appid == 0x1001 && prio == 4 && vlan == 1, "phy orig");
      old_app = appid;
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, 8, vlan, appid) == IEC_ERR_ARG, "phy prio");
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, prio, vlan, 0x4000) == IEC_ERR_ARG, "phy appid range");
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, prio, 4096, appid) == IEC_ERR_ARG, "phy vlan");
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", NULL, prio, vlan, appid) == IEC_ERR_ARG, "phy mac");
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, 7, 4095, 0x1002) == IEC_OK, "write phy max");
      {
        uint8_t amac[8];
        size_t an = 0;
        uint32_t ap = 0;
        expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$Addr", amac, sizeof(amac), &an) == IEC_OK &&
                   an == 6 && amac[0] == 0x01 && amac[5] == 0x10,
               "phy addr leaf");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$PRIORITY", &ap) == IEC_OK && ap == 7,
               "phy prio leaf");
        expect(iec_client_write_uint(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$APPID", 0x1002) == IEC_OK, "phy appid leaf");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$APPID", &ap) == IEC_OK && ap == 0x1002,
               "phy appid 1002");
      }
      expect(iec_client_read_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress", mac, &prio, &vlan, &appid) == IEC_OK &&
                 appid == 0x1002 && prio == 7 && vlan == 4095,
             "phy 1002");
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, 4, 1, old_app) == IEC_OK, "phy restore");
    }
    expect(iec_client_gocb_mintime(c, "DEMOLD0", "LLN0$GO$gcb", 20) == IEC_OK, "mintime write");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$MinTime", &u) == IEC_OK && u == 20, "mintime 20");
    expect(iec_client_gocb_mintime(c, "DEMOLD0", "LLN0$GO$gcb$MinTime", 10) == IEC_OK, "mintime restore");
    expect(iec_client_gocb_maxtime(c, "DEMOLD0", "LLN0$GO$gcb", 2000) == IEC_OK, "maxtime write");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$MaxTime", &u) == IEC_OK && u == 2000, "maxtime 2000");
    expect(iec_client_gocb_maxtime(c, "DEMOLD0", "LLN0$GO$gcb", 1000) == IEC_OK, "maxtime restore");
    expect(iec_client_gocb_datset(c, "DEMOLD0", "LLN0$GO$gcb", "dsMeas") == IEC_OK, "gocb datset write");
    expect(iec_client_gocb_goid(c, "DEMOLD0", "LLN0$GO$gcb", "g1") == IEC_OK, "goid while stopped");
    expect(iec_client_gocb_mintime(c, "DEMOLD0", "LLN0$BR$brcb01", 20) != IEC_OK, "mintime not rcb");
    {
      uint32_t cr0 = 0, cr1 = 0;
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$ConfRev", &cr0) == IEC_OK, "gocb confrev");
      expect(iec_client_gocb_fixed(c, "DEMOLD0", "LLN0$GO$gcb", 0) == IEC_OK, "fixed offs compact");
      expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$GO$gcb$FixedOffs", &bv) == IEC_OK && bv == 0, "fixed offs 0");
      expect(iec_goose_fixed(m, 0) == 0, "device compact");
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$ConfRev", &cr1) == IEC_OK && cr1 > cr0, "fixed offs confrev");
      expect(iec_client_gocb_fixed(c, "DEMOLD0", "LLN0$GO$gcb$FixedOffs", 1) == IEC_OK, "fixed offs restore");
      expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$GO$gcb$FixedOffs", &bv) == IEC_OK && bv == 1, "fixed offs 1");
      expect(iec_goose_fixed(m, 0) != 0, "device fixed");
    }
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$GO$gcb", 1) == IEC_OK, "goose start");
    {
      uint8_t mac[6] = {1, 12, 205, 1, 0, 16};
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, 4, 1, 0x03E9) != IEC_OK, "phy locked");
    }
    expect(iec_client_gocb_mintime(c, "DEMOLD0", "LLN0$GO$gcb", 20) != IEC_OK, "mintime locked");
    expect(iec_client_gocb_goid(c, "DEMOLD0", "LLN0$GO$gcb", "g2") != IEC_OK, "goid locked");
    expect(iec_client_gocb_fixed(c, "DEMOLD0", "LLN0$GO$gcb", 0) != IEC_OK, "fixed offs locked");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$MS$svcb$SvEna", &bv) == IEC_OK && bv == 1, "sv enabled");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$SmpRate", &u) == IEC_OK && u == 80, "smp rate");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$MS$svcb$SvEna", 0) == IEC_OK, "sv stop");
    {
      uint32_t cr0 = 0, cr1 = 0;
      char svid[160];
      svid[0] = 0;
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr0) == IEC_OK, "sv confrev");
      expect(iec_client_svcb_smprate(c, "DEMOLD0", "LLN0$MS$svcb", 100) == IEC_OK, "smprate write");
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$SmpRate", &u) == IEC_OK && u == 100, "smprate 100");
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr1) == IEC_OK && cr1 > cr0, "smprate confrev");
      expect(iec_client_svcb_smprate(c, "DEMOLD0", "LLN0$MS$svcb$SmpRate", 80) == IEC_OK, "smprate restore");
      expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$MS$svcb$MsvID", svid, sizeof(svid)) == IEC_OK && svid[0], "msvid");
      expect(iec_client_svcb_svid(c, "DEMOLD0", "LLN0$MS$svcb", svid) == IEC_OK, "msvid rewrite");
      expect(iec_client_svcb_smpmod(c, "DEMOLD0", "LLN0$MS$svcb", 1) == IEC_OK, "smpmod write");
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$SmpMod", &u) == IEC_OK && u == 1, "smpmod 1");
      expect(iec_client_svcb_smpmod(c, "DEMOLD0", "LLN0$MS$svcb$SmpMod", 0) == IEC_OK, "smpmod restore");
      {
        uint32_t syn0 = 0, cr0 = 0, cr1 = 0;
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$SmpSynch", &syn0) == IEC_OK, "smpsynch read");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr0) == IEC_OK, "smpsynch confrev");
        expect(iec_client_svcb_smpsynch(c, "DEMOLD0", "LLN0$MS$svcb", 2) == IEC_OK, "smpsynch write");
        expect(iec_client_svcb_smpsynch(c, "DEMOLD0", "LLN0$MS$svcb", 3) != IEC_OK, "smpsynch range");
        expect(iec_client_svcb_smpmod(c, "DEMOLD0", "LLN0$MS$svcb", 3) != IEC_OK, "smpmod range");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$SmpSynch", &u) == IEC_OK && u == 2, "smpsynch 2");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr1) == IEC_OK && cr1 > cr0,
               "smpsynch confrev++");
        expect(iec_client_svcb_smpsynch(c, "DEMOLD0", "LLN0$MS$svcb$SmpSynch", syn0) == IEC_OK, "smpsynch restore");
      }
      expect(iec_client_svcb_noasdu(c, "DEMOLD0", "LLN0$MS$svcb", 2) == IEC_OK, "noasdu write");
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$noASDU", &u) == IEC_OK && u == 2, "noasdu 2");
      expect(iec_client_svcb_noasdu(c, "DEMOLD0", "LLN0$MS$svcb$noASDU", 1) == IEC_OK, "noasdu restore");
      expect(iec_client_svcb_optflds(c, "DEMOLD0", "LLN0$MS$svcb", IEC_SVOPT_DEFAULT) == IEC_OK, "sv opt");
      {
        uint32_t cr0 = 0, cr1 = 0;
        IecSvCbInfo si;
        memset(&si, 0, sizeof(si));
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr0) == IEC_OK, "sv fixed confrev");
        expect(iec_client_svcb_fixed(c, "DEMOLD0", "LLN0$MS$svcb", 0) == IEC_OK, "sv fixed compact");
        expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$MS$svcb$FixedOffs", &bv) == IEC_OK && bv == 0, "sv fixed 0");
        expect(iec_sv_fixed(m, 0) == 0, "sv device compact");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr1) == IEC_OK && cr1 > cr0,
               "sv fixed confrev++");
        expect(iec_client_svcb_fixed(c, "DEMOLD0", "LLN0$MS$svcb$FixedOffs", 1) == IEC_OK, "sv fixed restore");
        expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$MS$svcb$FixedOffs", &bv) == IEC_OK && bv == 1, "sv fixed 1");
        expect(iec_sv_fixed(m, 0) != 0, "sv device fixed");
        expect(iec_client_get_svcb(c, "DEMOLD0", "LLN0$MS$svcb", &si) == IEC_OK && si.fixed_offs != 0, "get svcb fixed");
      }
      expect(iec_client_svcb_smprate(c, "DEMOLD0", "LLN0$GO$gcb", 80) != IEC_OK, "smprate not goose");
      {
        uint8_t mac[6], prio = 0;
        uint16_t vlan = 0, appid = 0, old_app = 0;
        expect(iec_client_read_phyaddr(c, "DEMOLD0", "LLN0$MS$svcb", mac, &prio, &vlan, &appid) == IEC_OK, "sv phy");
        old_app = appid;
        expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$MS$svcb", mac, prio, vlan, 0x1001) == IEC_ERR_ARG,
               "sv phy appid range");
        expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$MS$svcb", mac, prio, vlan, 0x4002) == IEC_OK, "sv phy write");
        expect(iec_client_read_phyaddr(c, "DEMOLD0", "LLN0$MS$svcb$DstAddress", mac, &prio, &vlan, &appid) == IEC_OK &&
                   appid == 0x4002,
               "sv phy 4002");
        expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$MS$svcb", mac, prio, vlan, old_app) == IEC_OK, "sv phy restore");
      }
    }
    expect(iec_client_svcb_datset(c, "DEMOLD0", "LLN0$MS$svcb", "dsMeas") == IEC_OK, "svcb datset write");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$MS$svcb$SvEna", 1) == IEC_OK, "sv start");
    expect(iec_client_svcb_datset(c, "DEMOLD0", "LLN0$MS$svcb", "dsMeas") != IEC_OK, "svcb datset locked");
    expect(iec_client_svcb_smprate(c, "DEMOLD0", "LLN0$MS$svcb", 100) != IEC_OK, "smprate locked");
    expect(iec_client_svcb_smpsynch(c, "DEMOLD0", "LLN0$MS$svcb", 1) != IEC_OK, "smpsynch locked");
    expect(iec_client_svcb_fixed(c, "DEMOLD0", "LLN0$MS$svcb", 0) != IEC_OK, "sv fixed locked");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$MS$svcb$SvEna", 0) == IEC_OK, "sv stop again");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Ind1$subVal", 0) == IEC_OK, "sub val");
    expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK && bv == 1, "process kept");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Ind1$subEna", 1) == IEC_OK, "sub on");
    expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK && bv == 0, "substituted");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "GGIO1$ST$Ind1$q", &bits) == IEC_OK && (bits & 0x0400u) != 0, "sub quality");
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SV$Ind1$subID", "op1") == IEC_OK, "sub id");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Ind1$subEna", 0) == IEC_OK, "sub off");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$BL$Ind2$blkEna", 1) == IEC_OK, "blk on");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$Ind2$stVal", 1) != IEC_OK, "blk denies");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$BL$Ind2$blkEna", 0) == IEC_OK, "blk off");
    {
      IecCtlCmd wc;
      int32_t mv = 0;
      memset(&wc, 0, sizeof(wc));
      wc.int_valid = 1;
      wc.int_value = 4;
      wc.ctl_num = 1;
      wc.or_cat = 2;
      wc.or_len = 1;
      wc.or_ident[0] = 1;
      wc.or_len = 65;
      expect(iec_client_write_control_cmd(c, "DEMOLD0", "LLN0$CO$Mod$Oper", &wc) == IEC_ERR_ARG, "orident len");
      wc.or_len = 1;
      wc.or_cat = 9;
      expect(iec_client_write_control_cmd(c, "DEMOLD0", "LLN0$CO$Mod$Oper", &wc) == IEC_ERR_ARG, "orcat range");
      wc.or_cat = 2;
      expect(iec_client_write_int(c, "DEMOLD0", "LLN0$CF$Mod$ctlModel", 1) == IEC_OK, "mod direct mms");
      expect(iec_client_write_control_cmd(c, "DEMOLD0", "LLN0$CO$Mod$Oper", &wc) == IEC_OK, "write ctl cmd");
      expect(iec_client_read_int(c, "DEMOLD0", "LLN0$ST$Mod$stVal", &mv) == IEC_OK && mv == 4, "mod st after cmd");
    }
    expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK && bv == 1, "process back");
    expect(iec_client_write_float(c, "DEMOLD0", "GGIO1$SV$AnIn1$subVal", 1.25f) == IEC_OK, "sub float");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$AnIn1$subEna", 1) == IEC_OK, "sub float on");
    expect(iec_client_read_float(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", &f) == IEC_OK && f > 1.2f && f < 1.3f, "float substituted");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$AnIn1$subEna", 0) == IEC_OK, "sub float off");
    expect(iec_client_read_float(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", &f) == IEC_OK && f > 12.0f && f < 13.0f, "float restored");
    {
      uint8_t tu[8], su[8];
      memset(tu, 0, 8);
      iec_time_from_unix(441763200u + 50u, 0, 0, tu);
      expect(iec_client_write_utc(c, "DEMOLD0", "GGIO1$SV$Ts$subVal", tu) == IEC_OK, "sub utc val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Ts$subEna", 1) == IEC_OK, "sub utc mms on");
      expect(iec_client_read_utc(c, "DEMOLD0", "GGIO1$ST$Ts$stVal", su) == IEC_OK && memcmp(su, tu, 8) == 0,
             "utc substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Ts$subEna", 0) == IEC_OK, "sub utc mms off");
    }
    {
      int64_t z = 0;
      uint64_t uz = 0;
      expect(iec_client_write_int64(c, "DEMOLD0", "GGIO1$SV$Cnt64$subVal", ((int64_t)1) << 40) == IEC_OK,
             "sub int64 val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Cnt64$subEna", 1) == IEC_OK, "sub int64 mms on");
      expect(iec_client_read_int64(c, "DEMOLD0", "GGIO1$ST$Cnt64$stVal", &z) == IEC_OK && z == (((int64_t)1) << 40),
             "int64 substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Cnt64$subEna", 0) == IEC_OK, "sub int64 mms off");
      expect(iec_client_write_uint64(c, "DEMOLD0", "GGIO1$SV$CntU64$subVal", ((uint64_t)1) << 40) == IEC_OK,
             "sub uint64 val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$CntU64$subEna", 1) == IEC_OK, "sub uint64 mms on");
      expect(iec_client_read_uint64(c, "DEMOLD0", "GGIO1$ST$CntU64$stVal", &uz) == IEC_OK && uz == (((uint64_t)1) << 40),
             "uint64 substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$CntU64$subEna", 0) == IEC_OK, "sub uint64 mms off");
    }
    {
      double d = 0;
      expect(iec_client_write_double(c, "DEMOLD0", "GGIO1$SV$AnIn3$subVal", 1.23456789) == IEC_OK, "sub double val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$AnIn3$subEna", 1) == IEC_OK, "sub double mms on");
      expect(iec_client_read_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", &d) == IEC_OK && d > 1.234 && d < 1.235,
             "double substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$AnIn3$subEna", 0) == IEC_OK, "sub double mms off");
      expect(iec_client_read_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", &d) == IEC_OK && d > 2.718 && d < 2.719,
             "double restored mms");
    }
    {
      uint8_t a[8], b[8];
      size_t n = 0;
      memset(a, 0xAB, 8);
      expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$SV$Oid$subVal", a, 8) == IEC_OK, "sub octet val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Oid$subEna", 1) == IEC_OK, "sub octet mms on");
      expect(iec_client_read_octets(c, "DEMOLD0", "GGIO1$ST$Oid$stVal", b, sizeof(b), &n) == IEC_OK && n == 8 &&
                 b[0] == 0xAB,
             "octet substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Oid$subEna", 0) == IEC_OK, "sub octet mms off");
    }
    {
      uint32_t db = 0, orig = 0;
      expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &orig) == IEC_OK, "bitstr orig");
      expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$SV$Pos$subVal", 1, 2) != IEC_OK, "sub bitstr not ggio");
      expect(iec_client_write_bitstr(c, "DEMOLD0", "CSWI1$SV$Pos$subVal", orig == 1 ? 2u : 1u, 2) == IEC_OK,
             "sub bitstr val");
      expect(iec_client_write_bool(c, "DEMOLD0", "CSWI1$SV$Pos$subEna", 1) == IEC_OK, "sub bitstr mms on");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &db) == IEC_OK && db != orig, "bitstr substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "CSWI1$SV$Pos$subEna", 0) == IEC_OK, "sub bitstr mms off");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &db) == IEC_OK && db == orig, "bitstr restored mms");
    }
    {
      char u[32];
      expect(iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SV$NamUs$subVal", "\xCE\xB1") == IEC_OK, "sub utf8 val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$NamUs$subEna", 1) == IEC_OK, "sub utf8 mms on");
      expect(iec_client_read_utf8(c, "DEMOLD0", "GGIO1$ST$NamUs$stVal", u, sizeof(u)) == IEC_OK &&
                 strcmp(u, "\xCE\xB1") == 0,
             "utf8 substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$NamUs$subEna", 0) == IEC_OK, "sub utf8 mms off");
    }
  }
  {
    IecClient *c2 = iec_client_create();
    IecClient *bad = iec_client_create();
    int bv = 0;
    expect(bad && iec_client_set_password(bad, "wrong") == IEC_OK, "wrong pw set");
    expect(iec_client_connect(bad, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "wrong password");
    iec_client_destroy(bad);
    expect(c2 && iec_client_set_password(c2, "secret") == IEC_OK, "c2 password");
    expect(iec_client_set_osi(c2, "0001", "0001", "0001", NULL, -1) == IEC_OK, "c2 psel wrong");
    expect(iec_client_connect(c2, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "psel mismatch");
    expect(iec_client_set_osi(c2, "0001", "0001", "00000001", "1,3,9999,23", -1) == IEC_OK, "c2 psel");
    expect(iec_client_connect(c2, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "ap title missing ae");
    expect(iec_client_set_osi(c2, "0001", "0001", "00000001", "1,3,9999,24", 12) == IEC_OK, "c2 ap wrong");
    expect(iec_client_connect(c2, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "ap title mismatch");
    expect(iec_client_set_osi(c2, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "c2 osi");
    expect(iec_client_connect(c2, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "second associate");
    expect(iec_client_cancel(c2) != IEC_OK, "cancel idle");
    expect(iec_client_outstanding(c2) >= 1, "outstanding nego");
    expect(iec_client_read_bool(c2, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK, "after cancel");
    expect(iec_client_post_read(c2, "DEMOLD0", "GGIO1$ST$Ind1$stVal") == IEC_OK, "pipe a");
    expect(iec_client_post_read(c2, "DEMOLD0", "LLN0$SR$SpcTrk$serviceType") == IEC_OK, "pipe b");
    {
      uint8_t ra[512], rb[512];
      size_t na = 0, nb = 0;
      expect(iec_client_wait_mms(c2, ra, sizeof(ra), &na) == IEC_OK && na > 0 && ra[0] == IEC_MMS_PDU_CONFIRMED_RESP,
             "pipe wait a");
      expect(iec_client_wait_mms(c2, rb, sizeof(rb), &nb) == IEC_OK && nb > 0 && rb[0] == IEC_MMS_PDU_CONFIRMED_RESP,
             "pipe wait b");
    }
    {
      uint8_t wr[3] = {0x83, 0x01, 0x00};
      uint8_t rw[512];
      size_t nw = 0;
      uint32_t inv;
      expect(iec_client_post_write(c2, "DEMOLD0", "GGIO1$ST$Ind1$stVal", wr, sizeof(wr)) == IEC_OK, "pipe write");
      inv = iec_client_last_invoke(c2);
      expect(iec_client_wait_mms(c2, rw, sizeof(rw), &nw) == IEC_OK && nw > 0 && rw[0] == IEC_MMS_PDU_CONFIRMED_RESP,
             "pipe wait write");
      expect(iec_client_read_bool(c2, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK && bv == 0, "pipe write val");
      (void)inv;
    }
    expect(iec_client_abort(c2) == IEC_OK, "abort");
    expect(iec_client_read_bool(c2, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) != IEC_OK, "aborted");
    iec_client_destroy(c2);
  }
  {
    IecClient *c3 = iec_client_create();
    int bv3 = 0;
    expect(c3 != NULL, "c3 create");
    expect(c3 && iec_client_set_password(c3, "secret") == IEC_OK, "c3 password");
    expect(iec_client_set_osi(c3, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "c3 osi");
    expect(iec_client_connect(c3, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "c3 associate");
    expect(iec_server_abort(s, 0) == IEC_OK, "server abort all");
    expect(iec_client_read_bool(c3, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv3) != IEC_OK, "server aborted");
    iec_client_destroy(c3);
    expect(c && iec_client_set_password(c, "secret") == IEC_OK, "c password again");
    expect(iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "c osi again");
    expect(iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "c reassociate after abort");
  }
  expect(iec_client_release(c) == IEC_OK, "conclude");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) != IEC_OK, "released");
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

/* 非阻塞 poll：缺省仍阻塞；打开后本库客户端仍能关联读写。 */
static void test_nb_poll(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  int v = 0;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  s = iec_server_create(m);
  expect(s && iec_server_nonblock(s) == 0, "nonblock default");
  expect(iec_server_set_nonblock(s, 1) == IEC_OK && iec_server_nonblock(s) == 1, "nonblock on");
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "nb listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "nb thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "nb thread");
#endif
  c = iec_client_create();
  expect(iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "nb osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "nb associate");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "nb read");
  expect(iec_client_release(c) == IEC_OK, "nb conclude");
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

/* 客户端非阻塞：缺省仍阻塞；打开后 poll + wait_mms 仍能读到值。 */
static void test_cli_nb(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  uint8_t resp[512];
  size_t n = 0;
  int i, v = 0;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "cli nb listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "cli nb thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "cli nb thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_nonblock(c) == 0, "cli nonblock default");
  expect(iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "cli nb osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "cli nb associate");
  expect(iec_client_set_nonblock(c, 1) == IEC_OK && iec_client_nonblock(c) == 1, "cli nonblock on");
  expect(iec_client_post_read(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal") == IEC_OK, "cli nb post");
  for (i = 0; i < 50; i++) {
    expect(iec_client_poll(c, 20) == IEC_OK, "cli nb poll");
    n = 0;
    if (iec_client_wait_mms(c, resp, sizeof(resp), &n) == IEC_OK) break;
  }
  expect(n > 0 && resp[0] == IEC_MMS_PDU_CONFIRMED_RESP, "cli nb wait");
  expect(iec_client_set_nonblock(c, 0) == IEC_OK, "cli nonblock off");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "cli nb read");
  expect(iec_client_release(c) == IEC_OK, "cli nb conclude");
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

/* ObtainFile 排队与客户端文件块长。缺省仍忙时 DENIED、块长 4096。 */
typedef struct {
  IecClient *c;
  const char *src;
  const char *dst;
  volatile int rc;
} ObtainJob;

#ifdef _WIN32
static unsigned __stdcall obtain_job(void *p) {
  ObtainJob *j = (ObtainJob *)p;
  j->rc = iec_client_file_obtain(j->c, j->src, j->dst);
  return 0;
}
#else
static void *obtain_job(void *p) {
  ObtainJob *j = (ObtainJob *)p;
  j->rc = iec_client_file_obtain(j->c, j->src, j->dst);
  return NULL;
}
#endif

static void test_obtain_queue(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *a, *b;
  uint8_t *blob;
  size_t blob_n = 131072;
  ObtainJob ja, jb;
#ifdef _WIN32
  uintptr_t th = 0, ta = 0, tb = 0;
#else
  pthread_t th, ta, tb;
#endif
  int i;
  if (load(path, &m) != IEC_OK) return;
  blob = (uint8_t *)malloc(blob_n);
  expect(blob != NULL, "oq blob");
  if (!blob) {
    iec_model_destroy(m);
    return;
  }
  for (i = 0; i < (int)blob_n; i++) blob[i] = (uint8_t)(i & 0xff);
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "oq listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "oq thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "oq thread");
#endif
  a = iec_client_create();
  b = iec_client_create();
  expect(a && iec_client_file_chunk(a) == 4096, "client chunk default");
  expect(iec_client_set_file_chunk(a, 64) == IEC_OK && iec_client_file_chunk(a) == 64, "client chunk set");
  expect(iec_client_set_file_chunk(b, 64) == IEC_OK && iec_client_file_chunk(b) == 64, "client chunk b");
  expect(iec_client_set_osi(a, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "oq a osi");
  expect(iec_client_set_osi(b, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "oq b osi");
  expect(a && iec_client_connect(a, "127.0.0.1", iec_server_port(s), 8000) == IEC_OK, "oq a assoc");
  expect(b && iec_client_connect(b, "127.0.0.1", iec_server_port(s), 8000) == IEC_OK, "oq b assoc");
  expect(iec_client_file_add(a, "big-a.bin", blob, blob_n) == IEC_OK, "oq a file");
  expect(iec_client_file_add(b, "big-b.bin", blob, blob_n) == IEC_OK, "oq b file");
  ja.c = a;
  ja.src = "big-a.bin";
  ja.dst = "pull-a.bin";
  ja.rc = IEC_ERR;
#ifdef _WIN32
  ta = _beginthreadex(NULL, 0, obtain_job, &ja, 0, NULL);
  expect(ta != 0, "oq a obtain");
  Sleep(5);
#else
  expect(pthread_create(&ta, NULL, obtain_job, &ja) == 0, "oq a obtain");
  usleep(5000);
#endif
  {
    int denied = 0, n = 0;
    while (ja.rc == IEC_ERR && n < 8) {
      char dst[32];
      snprintf(dst, sizeof(dst), "busy-%d.bin", n++);
      if (iec_client_file_obtain(b, "big-b.bin", dst) != IEC_OK) {
        denied = 1;
        break;
      }
    }
    expect(denied, "obtain busy denied");
  }
#ifdef _WIN32
  WaitForSingleObject((HANDLE)ta, 30000);
  CloseHandle((HANDLE)ta);
#else
  pthread_join(ta, NULL);
#endif
  expect(ja.rc == IEC_OK, "oq a done");
  expect(iec_model_set_obtain_queue(m, 1) == IEC_OK, "oq on");
  ja.dst = "pull-a2.bin";
  ja.rc = IEC_ERR;
  jb.c = b;
  jb.src = "big-b.bin";
  jb.dst = "pull-b2.bin";
  jb.rc = IEC_ERR;
#ifdef _WIN32
  ta = _beginthreadex(NULL, 0, obtain_job, &ja, 0, NULL);
  expect(ta != 0, "oq a2 obtain");
  Sleep(40);
  tb = _beginthreadex(NULL, 0, obtain_job, &jb, 0, NULL);
  expect(tb != 0, "oq b2 obtain");
  WaitForSingleObject((HANDLE)ta, 60000);
  WaitForSingleObject((HANDLE)tb, 60000);
  CloseHandle((HANDLE)ta);
  CloseHandle((HANDLE)tb);
#else
  expect(pthread_create(&ta, NULL, obtain_job, &ja) == 0, "oq a2 obtain");
  usleep(40000);
  expect(pthread_create(&tb, NULL, obtain_job, &jb) == 0, "oq b2 obtain");
  pthread_join(ta, NULL);
  pthread_join(tb, NULL);
#endif
  expect(ja.rc == IEC_OK && jb.rc == IEC_OK, "obtain queued");
  {
    const uint8_t *got = NULL;
    size_t gn = 0;
    expect(iec_file_get(m, "pull-b2.bin", &got, &gn) == IEC_OK && gn == blob_n, "queued file");
  }
  expect(iec_client_set_file_chunk(a, 0) == IEC_OK && iec_client_file_chunk(a) == 4096, "client chunk reset");
  iec_client_destroy(a);
  iec_client_destroy(b);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);
  free(blob);
}

/* 连上监听口。失败返回无效套接字。 */
#ifdef _WIN32
static SOCKET tcp_open(uint16_t port) {
  SOCKET fd;
  struct sockaddr_in a;
  DWORD tv = 1000;
  fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (fd == INVALID_SOCKET) return INVALID_SOCKET;
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof(tv));
  memset(&a, 0, sizeof(a));
  a.sin_family = AF_INET;
  a.sin_port = htons(port);
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (connect(fd, (struct sockaddr *)&a, sizeof(a)) != 0) {
    closesocket(fd);
    return INVALID_SOCKET;
  }
  return fd;
}
#else
static int tcp_open(uint16_t port) {
  int fd;
  struct sockaddr_in a;
  struct timeval tv;
  fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) return -1;
  tv.tv_sec = 1;
  tv.tv_usec = 0;
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  memset(&a, 0, sizeof(a));
  a.sin_family = AF_INET;
  a.sin_port = htons(port);
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (connect(fd, (struct sockaddr *)&a, sizeof(a)) != 0) {
    close(fd);
    return -1;
  }
  return fd;
}
#endif

/* 发一帧 TPKT。 */
static int tcp_send_tpkt( 
#ifdef _WIN32
    SOCKET fd,
#else
    int fd,
#endif
    const uint8_t *p, size_t n) {
#ifdef _WIN32
  return send(fd, (const char *)p, (int)n, 0) == (int)n ? 0 : -1;
#else
  return send(fd, p, n, 0) == (ssize_t)n ? 0 : -1;
#endif
}

/* 收一帧 TPKT。 */
static int tcp_recv_tpkt(
#ifdef _WIN32
    SOCKET fd,
#else
    int fd,
#endif
    uint8_t *buf, size_t cap, size_t *n) {
  int got;
  size_t need;
#ifdef _WIN32
  got = recv(fd, (char *)buf, 4, 0);
#else
  got = (int)recv(fd, buf, 4, 0);
#endif
  if (got != 4 || buf[0] != 3 || buf[1] != 0) return -1;
  need = ((size_t)buf[2] << 8) | buf[3];
  if (need < 7 || need > cap) return -1;
#ifdef _WIN32
  got = recv(fd, (char *)buf + 4, (int)(need - 4), 0);
#else
  got = (int)recv(fd, buf + 4, need - 4, 0);
#endif
  if (got != (int)(need - 4)) return -1;
  *n = need;
  return 0;
}

/* COTP 之后送畸形关联或确认请求，服务端应丢掉该连接。 */
static int tcp_neg_cotp(uint16_t port) {
  uint8_t cr[] = {0x03, 0x00, 0x00, 0x13, 0x0e, 0xe0, 0x00, 0x00, 0x00, 0x01, 0x00,
                  0xc1, 0x02, 0x00, 0x01, 0xc2, 0x02, 0x00, 0x01};
  uint8_t bad[] = {0x03, 0x00, 0x00, 0x0b, 0x02, 0xf0, 0x80, 0x0d, 0x03, 0x01, 0x00};
  uint8_t rsp[256];
  size_t n = 0;
#ifdef _WIN32
  SOCKET fd = tcp_open(port);
  if (fd == INVALID_SOCKET) return -1;
#else
  int fd = tcp_open(port);
  if (fd < 0) return -1;
#endif
  if (tcp_send_tpkt(fd, cr, sizeof(cr)) != 0 || tcp_recv_tpkt(fd, rsp, sizeof(rsp), &n) != 0) {
#ifdef _WIN32
    closesocket(fd);
#else
    close(fd);
#endif
    return -1;
  }
  tcp_send_tpkt(fd, bad, sizeof(bad));
#ifdef _WIN32
  closesocket(fd);
#else
  close(fd);
#endif
  return 0;
}

/* 关联前送畸形确认请求。 */
static int tcp_neg_confirmed(uint16_t port) {
  uint8_t cr[] = {0x03, 0x00, 0x00, 0x13, 0x0e, 0xe0, 0x00, 0x00, 0x00, 0x01, 0x00,
                  0xc1, 0x02, 0x00, 0x01, 0xc2, 0x02, 0x00, 0x01};
  uint8_t bad[] = {0x03, 0x00, 0x00, 0x0c, 0x02, 0xf0, 0x80, 0xa0, 0x03, 0x02, 0x01, 0x01};
  uint8_t rsp[256];
  size_t n = 0;
#ifdef _WIN32
  SOCKET fd = tcp_open(port);
  if (fd == INVALID_SOCKET) return -1;
#else
  int fd = tcp_open(port);
  if (fd < 0) return -1;
#endif
  if (tcp_send_tpkt(fd, cr, sizeof(cr)) != 0 || tcp_recv_tpkt(fd, rsp, sizeof(rsp), &n) != 0) {
#ifdef _WIN32
    closesocket(fd);
#else
    close(fd);
#endif
    return -1;
  }
  tcp_send_tpkt(fd, bad, sizeof(bad));
#ifdef _WIN32
  closesocket(fd);
#else
  close(fd);
#endif
  return 0;
}

/* 向监听端口塞畸形 TPKT，服务端应丢掉该连接，随后正常关联仍可用。 */
static int tcp_inject(uint16_t port, const uint8_t *p, size_t n) {
#ifdef _WIN32
  SOCKET fd;
  struct sockaddr_in a;
  fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (fd == INVALID_SOCKET) return -1;
  memset(&a, 0, sizeof(a));
  a.sin_family = AF_INET;
  a.sin_port = htons(port);
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (connect(fd, (struct sockaddr *)&a, sizeof(a)) != 0) {
    closesocket(fd);
    return -1;
  }
  if (p && n) send(fd, (const char *)p, (int)n, 0);
  closesocket(fd);
  return 0;
#else
  int fd;
  struct sockaddr_in a;
  fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) return -1;
  memset(&a, 0, sizeof(a));
  a.sin_family = AF_INET;
  a.sin_port = htons(port);
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (connect(fd, (struct sockaddr *)&a, sizeof(a)) != 0) {
    close(fd);
    return -1;
  }
  if (p && n) send(fd, p, n, 0);
  close(fd);
  return 0;
#endif
}

static void test_mms_neg(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  int v = 0;
  uint8_t junk[] = {0x03, 0x00, 0x00, 0x07, 0x02, 0xf0, 0x80};
  uint8_t trunc[] = {0x03, 0x00, 0x00};
  uint8_t badver[] = {0x02, 0x00, 0x00, 0x07, 0x02, 0xf0, 0x80};
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "neg listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "neg thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "neg thread");
#endif
  expect(tcp_inject(iec_server_port(s), junk, sizeof(junk)) == 0, "neg junk tpkt");
  expect(tcp_inject(iec_server_port(s), trunc, sizeof(trunc)) == 0, "neg trunc tpkt");
  expect(tcp_inject(iec_server_port(s), badver, sizeof(badver)) == 0, "neg tpkt version");
  expect(tcp_neg_cotp(iec_server_port(s)) == 0, "neg cotp associate");
  expect(tcp_neg_confirmed(iec_server_port(s)) == 0, "neg confirmed");
  c = iec_client_create();
  expect(iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "neg osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "neg associate after junk");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "neg read after junk");
  expect(iec_client_release(c) == IEC_OK, "neg conclude");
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

/* 关联前打开非阻塞，握手仍应成功；缺省关联保持阻塞。 */
static void test_cli_hs(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  uint8_t resp[512];
  size_t n = 0;
  int i, v = 0;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "hs listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "hs thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "hs thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_nonblock(c) == 0, "hs nonblock default");
  expect(iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "hs osi");
  expect(iec_client_set_nonblock(c, 1) == IEC_OK, "hs nonblock before connect");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "hs associate");
  expect(iec_client_post_read(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal") == IEC_OK, "hs post");
  for (i = 0; i < 50; i++) {
    expect(iec_client_poll(c, 20) == IEC_OK, "hs poll");
    n = 0;
    if (iec_client_wait_mms(c, resp, sizeof(resp), &n) == IEC_OK) break;
  }
  expect(n > 0 && resp[0] == IEC_MMS_PDU_CONFIRMED_RESP, "hs wait");
  expect(iec_client_set_nonblock(c, 0) == IEC_OK, "hs nonblock off");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "hs read");
  expect(iec_client_release(c) == IEC_OK, "hs conclude");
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

typedef struct {
  IecClient *c;
  volatile int ok;
} CliLockJob;

#ifdef _WIN32
static unsigned __stdcall cli_lock_job(void *p) {
  CliLockJob *j = (CliLockJob *)p;
  int i, v = 0;
  j->ok = 1;
  for (i = 0; i < 20; i++) {
    if (iec_client_read_bool(j->c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) != IEC_OK) j->ok = 0;
  }
  return 0;
}
#else
static void *cli_lock_job(void *p) {
  CliLockJob *j = (CliLockJob *)p;
  int i, v = 0;
  j->ok = 1;
  for (i = 0; i < 20; i++) {
    if (iec_client_read_bool(j->c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) != IEC_OK) j->ok = 0;
  }
  return NULL;
}
#endif

/* 同一客户端句柄上两条线程串行读写。 */
static void test_cli_lock(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  CliLockJob job;
  int i, v = 0;
#ifdef _WIN32
  uintptr_t th = 0, jt = 0;
#else
  pthread_t th, jt;
#endif
  if (load(path, &m) != IEC_OK) return;
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "lock listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "lock thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "lock thread");
#endif
  c = iec_client_create();
  expect(iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "lock osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "lock associate");
  job.c = c;
  job.ok = 0;
#ifdef _WIN32
  jt = _beginthreadex(NULL, 0, cli_lock_job, &job, 0, NULL);
  expect(jt != 0, "lock worker");
#else
  expect(pthread_create(&jt, NULL, cli_lock_job, &job) == 0, "lock worker");
#endif
  for (i = 0; i < 20; i++)
    expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "lock main read");
#ifdef _WIN32
  WaitForSingleObject((HANDLE)jt, 4000);
  CloseHandle((HANDLE)jt);
#else
  pthread_join(jt, NULL);
#endif
  expect(job.ok == 1, "lock worker reads");
  expect(iec_client_release(c) == IEC_OK, "lock conclude");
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

/* 未 data_def 时可先记下 vis 上限；缺省写前仍按 255。 */
static void test_vis_cap(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  char v[40];
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "viscap listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "viscap thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "viscap thread");
#endif
  c = iec_client_create();
  expect(iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "viscap osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "viscap associate");
  expect(iec_client_vis_cap(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal") == 0, "viscap default");
  expect(iec_client_set_vis_cap(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", 32) == IEC_OK, "viscap set");
  expect(iec_client_vis_cap(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal") == 32, "viscap got");
  memset(v, 'c', 33);
  v[33] = 0;
  expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", v) == IEC_ERR_TYPE, "viscap precheck");
  expect(iec_client_set_vis_cap(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", 0) == IEC_OK, "viscap clear");
  expect(iec_client_vis_cap(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal") == 0, "viscap cleared");
  expect(iec_client_release(c) == IEC_OK, "viscap conclude");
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

typedef struct {
  IecServer *s;
  volatile int ok;
} SrvLockJob;

#ifdef _WIN32
static unsigned __stdcall srv_lock_job(void *p) {
  SrvLockJob *j = (SrvLockJob *)p;
  int i;
  j->ok = 1;
  for (i = 0; i < 40; i++) {
    if (iec_server_conn_count(j->s) < 0) j->ok = 0;
    iec_server_port(j->s);
  }
  return 0;
}
#else
static void *srv_lock_job(void *p) {
  SrvLockJob *j = (SrvLockJob *)p;
  int i;
  j->ok = 1;
  for (i = 0; i < 40; i++) {
    if (iec_server_conn_count(j->s) < 0) j->ok = 0;
    iec_server_port(j->s);
  }
  return NULL;
}
#endif

/* 服务端 poll 同时，另一条线程读连接数。 */
static void test_srv_lock(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  SrvLockJob job;
  int v = 0;
#ifdef _WIN32
  uintptr_t th = 0, jt = 0;
#else
  pthread_t th, jt;
#endif
  if (load(path, &m) != IEC_OK) return;
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "srvlock listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "srvlock thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "srvlock thread");
#endif
  c = iec_client_create();
  expect(iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "srvlock osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "srvlock associate");
  job.s = s;
  job.ok = 0;
#ifdef _WIN32
  jt = _beginthreadex(NULL, 0, srv_lock_job, &job, 0, NULL);
  expect(jt != 0, "srvlock worker");
#else
  expect(pthread_create(&jt, NULL, srv_lock_job, &job) == 0, "srvlock worker");
#endif
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "srvlock read");
#ifdef _WIN32
  WaitForSingleObject((HANDLE)jt, 4000);
  CloseHandle((HANDLE)jt);
#else
  pthread_join(jt, NULL);
#endif
  expect(job.ok == 1, "srvlock worker count");
  expect(iec_client_cancel_invoke(c, 99) == IEC_ERR_STATE, "cancel unknown");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "after cancel unknown");
  expect(iec_client_release(c) == IEC_OK, "srvlock conclude");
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

/* ClientLN 对不上本机地址时，MMS 使能报告应失败。 */
static void test_clientln_ip(void) {
  static const char xml[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"DEMO\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"brcb\" datSet=\"ds\" buffered=\"true\" confRev=\"1\">"
      "<TrgOps dchg=\"true\"/><OptFields seqNum=\"true\"/>"
      "<RptEnabled max=\"1\"><ClientLN iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/></RptEnabled>"
      "</ReportControl></LN0></LDevice></Server></AccessPoint></IED>"
      "<IED name=\"CLI\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\">"
      "<ConnectedAP iedName=\"DEMO\" apName=\"S1\"><Address><P type=\"IP\">127.0.0.1</P></Address></ConnectedAP>"
      "<ConnectedAP iedName=\"CLI\" apName=\"S1\"><Address><P type=\"IP\">10.0.0.2</P></Address></ConnectedAP>"
      "</SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
      "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/><DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  IecServer *s;
  IecClient *c;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  expect(m && iec_model_load_memory(m, xml, strlen(xml)) == IEC_OK, "clientln load");
  if (!m) return;
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "clientln listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "clientln thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "clientln thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "clientln osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "clientln associate");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb$RptEna", 1) != IEC_OK, "clientln deny");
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

