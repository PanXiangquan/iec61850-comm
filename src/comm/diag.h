#ifndef IEC_DIAG_H
#define IEC_DIAG_H

#include "iec61850/iec61850.h"

/* 内部打点。对外只通过 iec_set_log_hook 交给调用方。
   level 日志级别 IEC_LOG_*；api 接口名；file 源文件；line 行号；fmt 格式串。 */
void iec_diag(int level, const char *api, const char *file, int line, const char *fmt, ...);
/* 记 ERROR 并返回 err。
   api 接口名；file 源文件；line 行号；err IEC_ERR_*；fmt 格式串。 */
int iec_fail(const char *api, const char *file, int line, int err, const char *fmt, ...);

/* err 为 IEC_ERR_*，其余为格式串。自动带上 __func__/__FILE__/__LINE__。 */
#define IEC_FAIL(err, ...) iec_fail(__func__, __FILE__, __LINE__, (err), __VA_ARGS__)  /* 记 ERROR 并返回错误码。 */
#define IEC_INFO(...) iec_diag(IEC_LOG_INFO, __func__, __FILE__, __LINE__, __VA_ARGS__)  /* 记 INFO 日志。 */
#define IEC_WARN(...) iec_diag(IEC_LOG_WARN, __func__, __FILE__, __LINE__, __VA_ARGS__)  /* 记 WARN 日志。 */
#define IEC_ERROR(...) iec_diag(IEC_LOG_ERROR, __func__, __FILE__, __LINE__, __VA_ARGS__)  /* 记 ERROR 日志。 */

#endif
