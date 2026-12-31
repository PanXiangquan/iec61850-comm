/* C++ 调用示例。演示 Model 装载与报告/GOOSE/SV 计数，协议仍在 C 库里。
   链接同一份 libiec61850，头文件 wrappers/cpp/iec61850.hpp。 */
#include "iec61850.hpp"

#include <cstdio>

int main(int argc, char **argv) {
  /* 未传路径时相对当前工作目录找示例 ICD。 */
  const char *path = argc > 1 ? argv[1] : "tests/demo.icd";
  iec::Model model; /* 析构时自动 iec_model_destroy */
  int rc;
  int i;
  if (!model) {
    std::fprintf(stderr, "create failed\n");
    return 1;
  }
  rc = model.loadFile(path); /* 按 SCL schema 建数据树 */
  if (rc != IEC_OK) {
    std::fprintf(stderr, "load %s: %s\n", path, iec_strerror(rc));
    return 1;
  }
  std::printf("iec61850 %s\n", iec_version());
  for (i = 0; i < model.domainCount(); i++)
    std::printf("domain %s\n", model.domainName(i));
  for (i = 0; i < model.reportCount(); i++)
    std::printf("report %s\n", model.reportId(i));
  std::printf("goose %d  sv %d\n", model.gooseCount(), model.svCount());
  return 0;
}
