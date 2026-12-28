/* 诊断日志。库不落盘、不写 stderr。有挂钩才上报。 */
#include "comm/diag.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static IecLogFn g_fn; /* 调用方挂钩，NULL 表示丢弃 */
static void *g_user;  /* 原样传给挂钩 */
static int g_level = IEC_LOG_INFO; /* 只上报不超过该级别的记录 */

/* 安装日志挂钩。
   fn 回调，NULL 取消；user 传给回调的指针。 */
void iec_set_log_hook(IecLogFn fn, void *user) {
  g_fn = fn;
  g_user = user;
}

/* 设置上报上限。
   level 为 IEC_LOG_*，超出范围夹到 ERROR～DEBUG。 */
void iec_set_log_level(int level) {
  if (level < IEC_LOG_ERROR) level = IEC_LOG_ERROR;
  if (level > IEC_LOG_DEBUG) level = IEC_LOG_DEBUG;
  g_level = level;
}

/* 当前上报上限。无参数。 */
int iec_log_level(void) {
  return g_level;
}

/* 级别短名，供调用方打印。
   level 为 IEC_LOG_*。未知返回空串。 */
const char *iec_log_level_name(int level) {
  if (level == IEC_LOG_ERROR) return "error";
  if (level == IEC_LOG_WARN) return "warn";
  if (level == IEC_LOG_INFO) return "info";
  if (level == IEC_LOG_DEBUG) return "debug";
  return "";
}

/* 格式化一条记录并交给挂钩。挂钩为空或级别高于上限则直接返回。
   level 日志级别；api 接口名；file 源文件；line 行号；fmt 格式串，后面是可变参数。 */
void iec_diag(int level, const char *api, const char *file, int line, const char *fmt, ...) {
  char msg[384];
  va_list ap;
  if (!g_fn || level < IEC_LOG_ERROR || level > g_level) return;
  va_start(ap, fmt);
  vsnprintf(msg, sizeof(msg), fmt ? fmt : "", ap);
  va_end(ap);
  g_fn(g_user, level, api ? api : "", file ? file : "", line, msg);
}

/* 记一条 ERROR 并返回 err，方便 return IEC_FAIL(...) 连写。
   api 接口名；file 源文件；line 行号；err IEC_ERR_*；fmt 格式串，后面是可变参数。 */
int iec_fail(const char *api, const char *file, int line, int err, const char *fmt, ...) {
  char msg[320];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(msg, sizeof(msg), fmt ? fmt : "", ap);
  va_end(ap);
  iec_diag(IEC_LOG_ERROR, api, file, line, "%s [%s]", msg, iec_strerror(err));
  return err;
}
