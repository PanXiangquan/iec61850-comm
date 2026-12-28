/* 性能测试：每接口至少 100000 次，16 线程同时进行。超时则失败。 */
#include "iec61850/iec61850.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <pthread.h>
#endif

#define NCALL 100000  /* 每个接口的调用次数。 */
#define NTHR 16  /* 并发线程数。 */
#define PER (NCALL / NTHR)  /* 每个线程的调用次数。 */

static atomic_int g_fail;

/* 条件不成立时记下失败。 */
static void hit(int cond, const char *msg) {
  if (!cond) {
    fprintf(stderr, "FAIL %s\n", msg);
    atomic_fetch_add(&g_fail, 1);
  }
}

/* 库把日志交给这里，测试程序再决定是否打印。 */
static void on_log(void *u, int level, const char *api, const char *file, int line, const char *msg) {
  (void)u;
  (void)level;
  (void)api;
  (void)file;
  (void)line;
  (void)msg;
}

#ifdef _WIN32
static unsigned __stdcall serve(void *p) {
  IecServer *s = (IecServer *)p;
  while (iec_server_running(s)) iec_server_poll(s, 0);
  return 0;
}
#else
/* 服务端线程，循环 poll，直到 request_stop。 */
static void *serve(void *p) {
  IecServer *s = (IecServer *)p;
  while (iec_server_running(s)) iec_server_poll(s, 0);
  return NULL;
}
#endif

typedef struct NodeJob {
  const char *path; /* 对象路径。 */
} NodeJob;

#ifdef _WIN32
static unsigned __stdcall node_worker(void *p) {
#else
/* 性能测试里读写节点的工作线程。 */
static void *node_worker(void *p) {
#endif
  NodeJob *j = (NodeJob *)p;
  IecModel *m = iec_model_create();
  IecNode *n;
  int i, v = 0;
  hit(m && iec_model_load_file(m, j->path) == IEC_OK, "load");
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  hit(n != NULL, "find");
  for (i = 0; i < PER; i++) {
    hit(iec_node_set_bool(n, i & 1) == IEC_OK, "set");
    hit(iec_node_get_bool(n, &v) == IEC_OK, "get");
  }
  iec_model_destroy(m);
#ifdef _WIN32
  return 0;
#else
  return NULL;
#endif
}

typedef struct MmsJob {
  uint16_t port; /* TCP 端口。 */
} MmsJob;

#ifdef _WIN32
static unsigned __stdcall mms_worker(void *p) {
#else
/* 压力/性能测试里循环发 MMS 请求的工作线程。 */
static void *mms_worker(void *p) {
#endif
  MmsJob *j = (MmsJob *)p;
  IecClient *c = iec_client_create();
  int i, v = 0;
  hit(c && iec_client_set_osi(c, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "client osi");
  hit(c && iec_client_connect(c, "127.0.0.1", j->port, 4000) == IEC_OK, "connect");
  for (i = 0; i < PER; i++) hit(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "mms read");
  iec_client_release(c);
  iec_client_destroy(c);
#ifdef _WIN32
  return 0;
#else
  return NULL;
#endif
}

/* C 语言调用示例：装入 SCL，打印域名、报告标识以及 GOOSE、采样值个数。 */
int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "tests/demo.icd";
  IecModel *m;
  IecServer *s;
  NodeJob nj;
  MmsJob mj[NTHR];
  int i, br = 0;
  uint8_t buf[2048];
  size_t len = 0;
  uint32_t t0, node_ms, enc_ms, mms_ms;
#ifdef _WIN32
  uintptr_t nth[NTHR], mth[NTHR], sth = 0;
#else
  pthread_t nth[NTHR], mth[NTHR], sth;
#endif

  atomic_store(&g_fail, 0);
  iec_set_log_hook(on_log, NULL);
  iec_set_log_level(IEC_LOG_WARN);
  nj.path = path;

  t0 = iec_mono_ms();
  for (i = 0; i < NTHR; i++) {
#ifdef _WIN32
    nth[i] = _beginthreadex(NULL, 0, node_worker, &nj, 0, NULL);
    hit(nth[i] != 0, "node thread");
#else
    hit(pthread_create(&nth[i], NULL, node_worker, &nj) == 0, "node thread");
#endif
  }
  for (i = 0; i < NTHR; i++) {
#ifdef _WIN32
    WaitForSingleObject((HANDLE)nth[i], 180000);
    CloseHandle((HANDLE)nth[i]);
#else
    pthread_join(nth[i], NULL);
#endif
  }
  node_ms = iec_mono_ms() - t0;
  hit(node_ms < 120000, "node 100000x16 within 120s");

  m = iec_model_create();
  hit(m && iec_model_load_file(m, path) == IEC_OK, "load enc");
  for (i = 0; i < iec_report_count(m); i++)
    if (iec_report_buffered(m, i)) br = i;
  iec_report_enable(m, br, 1, 1);
  t0 = iec_mono_ms();
  for (i = 0; i < NCALL; i++) {
    uint8_t dstm[6], srcm[6], eth[128], apdu[4];
    uint16_t vo = 0, vi = 0;
    uint8_t pr = 0;
    iec_report_gi(m, br);
    hit(iec_report_encode(m, br, buf, sizeof(buf), &len) == IEC_OK, "encode");
    iec_parse_mac("01-0C-CD-01-00-01", dstm);
    iec_parse_mac("00-01-02-03-04-05", srcm);
    memset(apdu, 0, sizeof(apdu));
    {
      size_t elen = iec_eth_apdu_qinq(eth, sizeof(eth), dstm, srcm, 1, 4, 10, 20, IEC_ETH_GOOSE, 1, apdu, 4, 0);
      hit(elen > 0 && iec_eth_vlans(eth, elen, &vo, &vi, &pr) == 2, "eth vlans");
      hit(iec_eth_tci(eth, elen, &vo, &vi) == 2, "eth tci");
      hit(iec_eth_macs(eth, elen, dstm, srcm) == 0, "eth macs");
      hit(iec_parse_appid("0001", &vo) == 0, "parse appid");
    }
  }
  enc_ms = iec_mono_ms() - t0;
  hit(enc_ms < 120000, "encode 100000 within 120s");

  s = iec_server_create(m);
  hit(s && iec_server_set_max_conn(s, NTHR) == IEC_OK, "max conn");
  hit(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "listen");
#ifdef _WIN32
  sth = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  hit(sth != 0, "serve");
#else
  hit(pthread_create(&sth, NULL, serve, s) == 0, "serve");
#endif
  t0 = iec_mono_ms();
  for (i = 0; i < NTHR; i++) {
    mj[i].port = iec_server_port(s);
#ifdef _WIN32
    mth[i] = _beginthreadex(NULL, 0, mms_worker, &mj[i], 0, NULL);
    hit(mth[i] != 0, "mms thread");
#else
    hit(pthread_create(&mth[i], NULL, mms_worker, &mj[i]) == 0, "mms thread");
#endif
  }
  for (i = 0; i < NTHR; i++) {
#ifdef _WIN32
    WaitForSingleObject((HANDLE)mth[i], 300000);
    CloseHandle((HANDLE)mth[i]);
#else
    pthread_join(mth[i], NULL);
#endif
  }
  mms_ms = iec_mono_ms() - t0;
  hit(mms_ms < 300000, "mms read 100000x16 within 300s");
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)sth, 4000);
  CloseHandle((HANDLE)sth);
#else
  pthread_join(sth, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);
  printf("perf node=%ums encode=%ums mms=%ums threads=%d n=%d\n", node_ms, enc_ms, mms_ms, NTHR, NCALL);
  if (atomic_load(&g_fail)) {
    fprintf(stderr, "%d failed\n", atomic_load(&g_fail));
    return 1;
  }
  return 0;
}
