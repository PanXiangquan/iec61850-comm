/* test_main.c：测试辅助与断言。 */
/* 功能测试：对照 tests/demo.icd 走一遍公开接口。
   C 直接调 libiec61850；其它语言示例在 wrappers/ 与 examples/。 */
#include "iec61850/iec61850.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <process.h>
#else
#include <pthread.h>
#include <unistd.h>
#endif

static int g_fail;
static int g_data_changes;
static volatile int g_assoc;
static int g_logs;
static char g_log_api[96];
static char g_log_msg[256];
static int g_log_level;
static char g_log_file[160];
static int g_log_line;

/* 库把日志交给这里，测试程序再决定是否打印。 */
static void on_log(void *user, int level, const char *api, const char *file, int line, const char *msg) {
  (void)user;
  g_logs++;
  g_log_level = level;
  g_log_line = line;
  snprintf(g_log_api, sizeof(g_log_api), "%s", api ? api : "");
  snprintf(g_log_msg, sizeof(g_log_msg), "%s", msg ? msg : "");
  snprintf(g_log_file, sizeof(g_log_file), "%s", file ? file : "");
}

/* 统计数据变化回调次数。 */
static void on_data(void *user, IecNode *node, int reason) {
  (void)user;
  (void)node;
  if (reason & IEC_TRG_DCHG) g_data_changes++;
}

/* 在二进制缓冲里查找报告标识。 */
static int memmem_id(const uint8_t *buf, size_t len, const char *id) {
  size_t n, i;
  if (!id) return 0;
  n = strlen(id);
  if (n > len) return 0;
  for (i = 0; i + n <= len; i++)
    if (memcmp(buf + i, id, n) == 0) return 1;
  return 0;
}

/* 查找固定字节串。布尔值编码里带 0，不能当 C 字符串搜。 */
static int find_pat(const uint8_t *buf, size_t len, const uint8_t *pat, size_t n) {
  size_t i;
  if (n == 0 || n > len) return 0;
  for (i = 0; i + n <= len; i++)
    if (memcmp(buf + i, pat, n) == 0) return 1;
  return 0;
}

/* 断言失败就计数，不立刻退出，方便一次看到多处问题。 */
static void expect(int cond, const char *msg) {
  if (!cond) {
    fprintf(stderr, "FAIL %s\n", msg);
    g_fail++;
  }
}

/* 读一个 BER 元素。长度短形式和长形式都认。 */
static int next_tlv(const uint8_t *p, size_t n, size_t *off, uint8_t *tag, const uint8_t **val, size_t *len) {
  size_t i = *off;
  uint8_t l;
  size_t ln = 0;
  int nb, k;
  if (i >= n) return -1;
  *tag = p[i++];
  if (i >= n) return -1;
  l = p[i++];
  if (l & 0x80) {
    nb = l & 0x7f;
    if (nb <= 0 || nb > 3 || i + (size_t)nb > n) return -1;
    for (k = 0; k < nb; k++) ln = (ln << 8) | p[i++];
  } else {
    ln = l;
  }
  if (i + ln > n) return -1;
  *val = p + i;
  *len = ln;
  *off = i + ln;
  return 0;
}

/* 在 8-1 PDU 末尾追加一个空 TLV，并改 9-2 头和 PDU 长度。dst 要比原帧多 4 字节。 */
static int frame_append_empty(const uint8_t *src, size_t n, uint8_t et_hi, uint8_t et_lo, uint8_t pdu_tag,
                              uint8_t extra_tag, uint8_t *dst, size_t cap, size_t *out) {
  size_t i, et = 0;
  uint16_t l92, lpdu;
  if (!src || !dst || !out || n + 4 > cap || n < 22) return -1;
  memcpy(dst, src, n);
  for (i = 12; i + 1 < n; i++) {
    if (dst[i] == et_hi && dst[i + 1] == et_lo) {
      et = i + 2;
      break;
    }
  }
  if (!et || et + 12 > n) return -1;
  l92 = (uint16_t)((dst[et + 2] << 8) | dst[et + 3]);
  if (dst[et + 8] != pdu_tag || dst[et + 9] != 0x82) return -1;
  lpdu = (uint16_t)((dst[et + 10] << 8) | dst[et + 11]);
  dst[et + 2] = (uint8_t)((l92 + 4) >> 8);
  dst[et + 3] = (uint8_t)(l92 + 4);
  dst[et + 10] = (uint8_t)((lpdu + 4) >> 8);
  dst[et + 11] = (uint8_t)(lpdu + 4);
  dst[n] = extra_tag;
  dst[n + 1] = 0x82;
  dst[n + 2] = 0;
  dst[n + 3] = 0;
  *out = n + 4;
  return 0;
}

/* 对照演示模型里 BRCB 的 OptFields，检查 8-1 字段顺序和类型。 */
static void check_brcb_pdu(const uint8_t *buf, size_t len) {
  size_t off = 0;
  size_t ioff = 0;
  uint8_t tag;
  const uint8_t *body;
  const uint8_t *val;
  size_t bl = 0;
  size_t vl = 0;
  int idx = 0;
  int saw_time = 0;
  int saw_entry = 0;
  int saw_reason = 0;
  int saw_utc = 0;
  expect(next_tlv(buf, len, &off, &tag, &body, &bl) == 0 && tag == 0xA2, "report is one structure");
  expect(off == len, "report has no trailing bytes");
  while (next_tlv(body, bl, &ioff, &tag, &val, &vl) == 0) {
    if (idx == 0) expect(tag == 0x8A, "RptID first");
    if (idx == 1) expect(tag == 0x84 && vl == 3 && val[0] == 6 && val[1] == 0x7B && val[2] == 0, "OptFlds");
    if (tag == 0x8C) {
      saw_time = 1;
      expect(vl == 6, "TimeOfEntry is 6 bytes");
    }
    if (tag == 0x91) saw_utc = 1;
    if (tag == 0x89) {
      saw_entry = 1;
      expect(vl == 8, "EntryID is 8 bytes");
    }
    if (tag == 0x84 && idx > 1 && vl == 2 && val[0] == 2 && val[1] == 0x40) saw_reason = 1;
    idx++;
  }
  expect(saw_time && !saw_utc, "binary time, not utc");
  expect(saw_entry, "entry id present");
  expect(saw_reason, "data-change reason");
}

/* 创建模型并装入 SCL。 */
static int load(const char *path, IecModel **out) {
  IecModel *m = iec_model_create();
  int rc;
  expect(m != NULL, "create");
  rc = iec_model_load_file(m, path);
  if (rc != IEC_OK) {
    fprintf(stderr, "load %s -> %s\n", path, iec_strerror(rc));
    iec_model_destroy(m);
    g_fail++;
    return rc;
  }
  *out = m;
  return IEC_OK;
}

/* 与 demo.icd 同目录下的另一份夹具。 */
static int sib_path(const char *path, const char *name, char *dst, size_t cap) {
  const char *slash, *bslash, *base;
  size_t dir_n, name_n;
  if (!path || !name || !dst || cap < 2) return -1;
  slash = strrchr(path, '/');
  bslash = strrchr(path, '\\');
  base = slash;
  if (bslash && (!base || bslash > base)) base = bslash;
  name_n = strlen(name);
  if (base) {
    dir_n = (size_t)(base - path + 1);
    if (dir_n + name_n + 1 > cap) return -1;
    memcpy(dst, path, dir_n);
    memcpy(dst + dir_n, name, name_n + 1);
  } else {
    if (name_n + 1 > cap) return -1;
    memcpy(dst, name, name_n + 1);
  }
  return 0;
}

/* 读十六进制黄金帧。空白忽略。 */
static int load_hex(const char *path, uint8_t *dst, size_t cap, size_t *n) {
  FILE *f;
  int c, hi = -1;
  size_t used = 0;
  if (!path || !dst || !n) return -1;
  f = fopen(path, "rb");
  if (!f) return -1;
  while ((c = fgetc(f)) != EOF) {
    int v;
    if (c == ' ' || c == '\n' || c == '\r' || c == '\t') continue;
    if (c >= '0' && c <= '9') v = c - '0';
    else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
    else {
      fclose(f);
      return -1;
    }
    if (hi < 0) hi = v;
    else {
      if (used >= cap) {
        fclose(f);
        return -1;
      }
      dst[used++] = (uint8_t)((hi << 4) | v);
      hi = -1;
    }
  }
  fclose(f);
  if (hi >= 0) return -1;
  *n = used;
  return used > 0 ? 0 : -1;
}

