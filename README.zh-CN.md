# IEC 61850 通讯库（iec61850-comm）

[语言 / Language](README.md) · **中文** | [English](README.en.md)

用 Markdown 预览或浏览器打开本文即可跳转阅读（VS Code：打开预览；Chrome 可用 Markdown 插件）。

<nav>

| [库的作用](#库的作用) | [产物文件](#产物文件) | [编译自测](#编译和自测) | [调用约定](#调用约定) | [日志](#日志怎么写库上报调用方落盘) |
| [按任务选接口](#这么多接口怎么选) | [文档目录](#文档目录) | [按名字速查](docs/api-index.md) |
| [C](#lang-c) | [C++](wrappers/cpp/README.md) | [C#](wrappers/csharp/README.md) | [Go](wrappers/go/README.md) | [Java](wrappers/java/README.md) |
| [错误码](docs/types.md#错误码) | [枚举](docs/types.md#控制相关枚举) | [结构体](docs/types.md#结构体) | [不在库里](#不在这套库里) |

</nav>

---

## 文档目录

根目录这份 README 只保留库的作用、编译、调用约定和按任务选接口。接口参数按功能和分组拆到 `docs/`。

| 文档 | 内容 |
|------|------|
| [按任务选接口](#这么多接口怎么选) | 按项目角色看最少要调哪些函数 |
| [类型：错误码、枚举、结构体](docs/types.md) | 调用前要对照的 `IEC_*`、`Iec*Info`、回调 |
| [按名字速查](docs/api-index.md) | 623 个函数按名字找参数表 |
| [1. 库信息与时间](docs/api-01-library.md) | 该组函数的原型、参数和返回值 |
| [2. 模型](docs/api-02-model.md) | 该组函数的原型、参数和返回值 |
| [3. 数据节点](docs/api-03-node.md) | 该组函数的原型、参数和返回值 |
| [4. 控制与定值组（装置侧）](docs/api-04-control-sg.md) | 该组函数的原型、参数和返回值 |
| [5. 报告（装置侧）](docs/api-05-report.md) | 该组函数的原型、参数和返回值 |
| [6. GOOSE / 采样值（装置侧）](docs/api-06-goose-sv.md) | 该组函数的原型、参数和返回值 |
| [7. 进程内日志与文件](docs/api-07-log-file.md) | 该组函数的原型、参数和返回值 |
| [8. 运行时与 MMS 服务端](docs/api-08-server.md) | 该组函数的原型、参数和返回值 |
| [9. 客户端·连接](docs/api-09-client-connect.md) | 该组函数的原型、参数和返回值 |
| [10. 客户端·叶子读写与遥控](docs/api-10-client-rw.md) | 该组函数的原型、参数和返回值 |
| [11. 客户端·目录与定义](docs/api-11-client-dir.md) | 该组函数的原型、参数和返回值 |
| [12. 客户端·数据集](docs/api-12-client-dataset.md) | 该组函数的原型、参数和返回值 |
| [13. 客户端·文件](docs/api-13-client-file.md) | 该组函数的原型、参数和返回值 |
| [14. 客户端·控制块、定值组、总召唤](docs/api-14-client-cb.md) | 该组函数的原型、参数和返回值 |
| [15. 客户端·日志与引用](docs/api-15-client-log.md) | 该组函数的原型、参数和返回值 |

---

## 库的作用

这是 **一份 IEC 61850 通讯库**（8-1 MMS + 9-2 GOOSE/SV），给各厂家的装置和主站用。

| 做 | 不做 |
|----|------|
| 读 ICD/CID/SCL，建成 `LN$FC$DO` 数据树 | 差动、过流、MPPT、并网策略 |
| MMS 关联、读/写、报告、控制块、文件、日志（TCP/IPv4 与 TCP/IPv6，可选 TLS） | 画面、告警策略、遥控联锁逻辑 |
| GOOSE `0x88B8`、采样值 `0x88BA` 组帧与解码 | 8-2、104、R-GOOSE、pcap、SNTP、SQLite、ISO/CLNP |

业务程序各自 `#include "iec61850.h"`（或 C#/Go/Java 薄封装），自己不编 MMS。行业差别在 SCL 里有哪些 LN、开了哪些服务，不在 C 里再分「保护库」「光伏库」。

公开接口 623 个，是整库手册。一个项目按角色只用其中一部分，开工先看 [按任务选接口](#这么多接口怎么选)。

**唯一协议实现在 C。** 公开头文件：[`include/iec61850/iec61850.h`](include/iec61850/iec61850.h)。C++ / C# / Go / Java 只加载同一份动态库。`iec_comm_profiles()` 列出本库实现的 8-1 通讯样式。

8-1 通讯样式与本库：

| 样式 | 本库 |
|------|------|
| MMS / TCP / IPv4（RFC 1006 TPKT+COTP） | 有。`host`/`bind_ip` 写 `127.0.0.1` 或 `0.0.0.0` |
| MMS / TCP / IPv6 | 有。写 `::1`、`[::1]` 或 `::`（任意地址，尽量双栈） |
| MMS / TLS（IEC 62351-3） | 可选。`iec_client_connect_tls` |
| MMS / ACSE 证书（IEC 62351-4） | 可选。`iec_server_set_acse_cert` / `iec_client_set_acse_cert` |
| 站内 GOOSE 以太网 `0x88B8` | 有。MAC/VLAN/APPID 来自 SCL |
| 采样值以太网 `0x88BA` | 有 |
| GOOSE/SV 签名与 APDU 加密（IEC 62351-6） | 可选。`iec_goose_set_sec` / `iec_sv_set_sec` |
| R-GOOSE / R-SMV、8-2、104、SNTP、CLNP/X.25 | 不做 |

---

## 产物文件

| 系统 | 动态库 |
|------|--------|
| Windows | `libiec61850.dll` |
| Linux（麒麟、统信 UOS、openEuler 等） | `libiec61850.so` |
| macOS | `libiec61850.dylib` |

同一套源码覆盖 x86 / x86_64 / ARM / AArch64。报文里的整数按大端写出。编译后在 `build/bin`。

源码按层分目录（调用方仍只含 `iec61850/iec61850.h`）：

| 目录 | 内容 |
|------|------|
| `src/comm/common` | 缓冲、诊断、端口、版本、以太网 |
| `src/comm/model`、`include/iec61850/comm` | 模型、SCL、数据、目录、FC/ASN |
| `src/mms/server` | MMS 服务端与确认请求处理 |
| `src/mms/client` | MMS 客户端与请求编码 |
| `src/mms/common`、`include/iec61850/mms` | OSI、TLS 与 MMS 公共定义 |
| `src/goose/publisher`、`src/goose/subscriber`、`src/goose/common`、`include/iec61850/goose` | GOOSE 发布、订阅与公共编解码 |
| `src/sv/publisher`、`src/sv/subscriber`、`src/sv/common`、`include/iec61850/sv` | 采样值发布、订阅与公共打包 |
| `src/acsi/server`、`include/iec61850/acsi` | 控制、报告、日志、服务跟踪 |

超过约 1000 行的源文件按小功能切成同目录片段，文件名用 `xxx_功能名`，例如 `dir_names.c`、`control_operate.c`。由原文件 `#include` 进来，仍是同一个编译单元。`IecNode`、`IecCtl`、`IecModel`、`IecClient` 分别放在 `model_node.h`、`model_ctl.h`、`model_core.h`、`client_priv.h`，字段顺序与布局不变。

可用环境变量 **`IEC61850_LIB`** 指向动态库的绝对路径。

---

## 编译和自测

在目录 `iec61850-comm` 下执行：

```text
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

`ctest` 会传入 `tests/demo.icd` 的**绝对路径**。若在 `build/bin` 里直接双击或运行 exe，缺省相对路径 `tests/demo.icd` 相对的是**当前工作目录**，找不到文件会报 `io error`。应在 `iec61850-comm` 目录运行，或把路径写全：

```text
cd /d E:\05 测试工具\61850\iec61850-comm
build\bin\iec61850_demo.exe tests\demo.icd
build\bin\iec61850_test.exe tests\demo.icd
```

交叉编译 AArch64：

```text
cmake -S . -B build-arm -G Ninja -DCMAKE_C_COMPILER=aarch64-linux-gnu-gcc -DCMAKE_CXX_COMPILER=aarch64-linux-gnu-g++
cmake --build build-arm --target iec61850
```

`ctest` 三组：

| 测试 | 程序 | 内容 |
|------|------|------|
| 功能 | `iec61850_test` | 模型、报告、GOOSE/SV、控制、MMS、日志挂钩 |
| 性能 | `iec61850_test_perf` | 叶子读写、报告编码、MMS 读循环耗时 |
| 压力 | `iec61850_test_stress` | 反复关联、连写、多客户端读 |

自测覆盖本库对本库能判定的点，**不是** IEC 61850-10 或国网一致性证书。

---

## 调用约定

不知道该调哪个函数时，先看 [按任务选接口](#这么多接口怎么选)。那里按项目角色写了最少调用集；623 个接口不必全用。定下函数名后，再按名字在 [按名字速查](docs/api-index.md#fn-index) 里点进去看参数。

所有语言最终都走这些规则：

1. **返回值**：`IEC_OK`（0）成功；负数失败，用 `iec_strerror(rc)` 看原因。
2. **句柄**：`IecModel`、`IecNode`、`IecServer`、`IecClient` 不透明。创建和销毁成对；传入 `NULL` 的 destroy 无效果。
3. **名字**：客户端 `domain` 如 `DEMOLD0`；`item` 如 `GGIO1$ST$Ind1$stVal`。模型查找 `ref` 如 `DEMOLD0/GGIO1.Ind1.stVal`。
4. **目录缓冲**：`buf` 多行文本，每行一个名字，行尾 `\n`。
5. **路径编码**：操作系统本地编码；Linux 上一般是 UTF-8。
6. **Windows 链接**：使用 dll 导入时编译定义 `IEC61850_DLL`；编库本身已定义 `IEC61850_BUILD`。
7. **调用约定**：cdecl。C 的 `int` 在 Go 里用 `int32`。
8. **日志**：见下一节。返回值管成败，日志管现场。

### 日志怎么写（库上报，调用方落盘）

本库 **不写日志文件，也不往 stdout/stderr 打诊断**（测试程序自己的 `printf` 除外）。

| 职责 | 谁做 |
|------|------|
| 成败 | 函数返回值 `IEC_OK` / `IEC_ERR_*`，`iec_strerror` 译码。客户端另有 `iec_client_last_error`。 |
| 现场 | 可选挂钩 `iec_set_log_hook`。一次回调带上：级别、**接口名**、**库源文件**、**行号**、说明。 |
| 落盘 / 上屏 | **调用方**。把挂钩接到自己的 syslog、文件、画面。挂钩为 `NULL` 时库丢弃全部记录。 |

```c
static void on_log(void *user, int level, const char *api, const char *file, int line, const char *msg) {
  FILE *fp = (FILE *)user; /* 也可以是 syslog、环形缓冲 */
  fprintf(fp, "%s %s %s:%d %s\n", iec_log_level_name(level), api, file, line, msg);
}

int main(void) {
  FILE *fp = fopen("device.log", "a"); /* 调用方的文件，不是库内部的 */
  iec_set_log_hook(on_log, fp);
  iec_set_log_level(IEC_LOG_INFO); /* ERROR=1 WARN=2 INFO=3 DEBUG=4，缺省 INFO */
  /* …业务… */
  iec_set_log_hook(NULL, NULL);
  fclose(fp);
}
```

- 挂钩与调用接口 **同一线程**，不要在里面再调本库、不要长时间阻塞。
- GOOSE/SV 热路径默认不上报 DEBUG，避免拖慢采样。
- 重要步骤（装 SCL、listen、关联、Abort/Release）走 INFO；失败走 ERROR，带接口名和出错位置。

**服务端流程**

1. `iec_model_create` → `iec_model_load_file`（或 `load_memory`）
2. 用 `iec_model_find` / `iec_node_set_*` 改过程值
3. `iec_server_create` → `iec_server_listen(ip, port)`
4. 循环：`iec_server_poll`（内部已调用 `iec_runtime_tick`）。没有服务端、只推进报告/GOOSE 时再单独调 `iec_runtime_tick(iec_mono_ms())`
5. 停：`iec_server_request_stop` → `destroy`

**客户端流程**

1. `iec_client_create` → `iec_client_connect("127.0.0.1", port, timeout_ms)`
2. `iec_client_read_bool` / `write_control` / `names` 等
3. 结束：`iec_client_release`（Conclude）或 `iec_client_abort`，再 `iec_client_destroy`

---

## 各语言如何调用

公开函数全在 C：[`include/iec61850/iec61850.h`](include/iec61850/iec61850.h) 每一个 `IEC_API`（参数表见 [公开接口](docs/api-index.md#公开接口623-个)）。C++ / C# / Go / Java **只加载同一份动态库**，不重写 MMS。C#、Go、Java 封装已绑定全部 623 个公开接口，直接调同一个 `iec_*`，**不要自己实现协议**。

<h3 id="这么多接口怎么选">按任务选接口</h3>

公开接口有 **623** 个，是整库手册。一个项目只扮演其中一两种角色，开工时只用其中一小部分。定下要调的函数后，再用 [按名字速查](docs/api-index.md#fn-index) 和各分组详情看参数。

模型查找用点号 `DEMOLD0/GGIO1.Ind1.stVal`；主站 MMS 用美元号 `GGIO1$ST$Ind1$stVal`。失败一律看返回值，`iec_strerror` 译成中文短句。

#### 先定项目角色

| 你的项目在做什么 | 用哪一侧 | 最少要会的接口 |
|------------------|----------|----------------|
| 装置程序：装 ICD，改遥测遥信，对外提供 MMS | 装置侧 | 模型装入、节点读写、服务端 listen/poll |
| 主站 / 测试工具：连已有装置，读数、遥控 | 客户端 | `iec_client_*` 连接和按种类读写 |
| 只发或只收 GOOSE | 装置侧以太网 | GOOSE 挂钩、enable、tick、decode/apply |
| 只发或只收采样值 | 装置侧以太网 | SV 挂钩、enable、publish、decode/apply |
| 本库自测、演示、同时模拟装置和主站 | 两侧都用 | 上面几行按需叠加 |

装置侧改的是本进程里的模型。主站侧改的是对端装置。对测程序才会两侧都写。

主站程序从 `iec_client_*` 开始。装置程序从模型和 `iec_server_*` 开始。GOOSE/SV 走以太网，和 MMS 关联分开。本库负责组帧和解码；网卡收发由调用方完成。库里没有 pcap。

[`examples/demo.c`](examples/demo.c) 只装 SCL，打印域名、报告、GOOSE、采样值和日志控制块，用到的函数很少。

#### 最小装置：装模型并对外服务

多数装置程序从这几步起。报告、GOOSE、遥控按 ICD 里有没有对应控制块再加。

```c
IecModel *m = iec_model_create();
iec_model_load_file(m, "device.icd");          /* 或 load_memory */
IecNode *n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
iec_node_set_bool(n, 1);                       /* 按叶子种类选 set_float / set_int … */

IecServer *s = iec_server_create(m);
iec_server_listen(s, "0.0.0.0", 102);
while (iec_server_running(s)) {
  iec_server_poll(s, 50);                      /* 内部已调用 iec_runtime_tick */
}
iec_server_request_stop(s);
iec_server_destroy(s);
iec_model_destroy(m);
```

这一段用到的函数：

| 步骤 | 函数 |
|------|------|
| 建模型、装 SCL、释放 | [`iec_model_create`](docs/api-02-model.md#fn-iec_model_create)、[`iec_model_load_file`](docs/api-02-model.md#fn-iec_model_load_file)、[`iec_model_destroy`](docs/api-02-model.md#fn-iec_model_destroy) |
| 找点、改过程值 | [`iec_model_find`](docs/api-02-model.md#fn-iec_model_find)、[`iec_node_set_bool`](docs/api-03-node.md#fn-iec_node_set_bool) / [`iec_node_set_float`](docs/api-03-node.md#fn-iec_node_set_float) 等 |
| 开 MMS | [`iec_server_create`](docs/api-08-server.md#fn-iec_server_create)、[`iec_server_listen`](docs/api-08-server.md#fn-iec_server_listen)、[`iec_server_poll`](docs/api-08-server.md#fn-iec_server_poll)、[`iec_runtime_tick`](docs/api-08-server.md#fn-iec_runtime_tick)、[`iec_mono_ms`](docs/api-01-library.md#fn-iec_mono_ms) |
| 停服务 | [`iec_server_request_stop`](docs/api-08-server.md#fn-iec_server_request_stop)、[`iec_server_destroy`](docs/api-08-server.md#fn-iec_server_destroy) |
| 看失败原因 | [`iec_strerror`](docs/api-01-library.md#fn-iec_strerror) |

ICD 里有报告控制块时，主站写 `RptEna` 后，服务端会在 `poll`/`tick` 里发报告。装置自己要主动使能时，再调 [`iec_report_enable`](docs/api-05-report.md#fn-iec_report_enable)。

#### 最小主站：连上并读写

```c
IecClient *c = iec_client_create();
iec_client_connect(c, "192.168.1.10", 102, 3000);
int v = 0;
iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v);
iec_client_release(c);
iec_client_destroy(c);
```

上面两段省略了返回值检查。正式程序对每个返回 `int` 的调用都看 `IEC_OK`，失败用 `iec_strerror`。

对端是第 1 版装置时，连接前加 [`iec_client_set_edition_name`](docs/api-01-library.md#fn-iec_client_set_edition_name)`(c, "Ed1")`。默认按最新档 Ed2.2，各大版不向下兼容。

读写真值时，按叶子种类选一对函数即可，例如布尔用 `read_bool`/`write_bool`，浮点用 `read_float`/`write_float`。ICD 里没有 INT128 时，`iec_client_read_int128` 这类宽度接口可以不接。

#### 有这项业务再加

下面这些只在项目真正做该功能时才需要。

| 业务 | 装置侧 | 主站侧 |
|------|--------|--------|
| 遥控 | [`iec_control_set_handler`](docs/api-04-control-sg.md#fn-iec_control_set_handler)；需要时 [`iec_control_operate`](docs/api-04-control-sg.md#fn-iec_control_operate) | [`iec_client_select`](docs/api-10-client-rw.md#fn-iec_client_select) 或 [`iec_client_select_with_value`](docs/api-10-client-rw.md#fn-iec_client_select_with_value)，再 [`iec_client_operate`](docs/api-10-client-rw.md#fn-iec_client_operate) |
| 报告 | [`iec_report_enable`](docs/api-05-report.md#fn-iec_report_enable)、[`iec_report_gi`](docs/api-05-report.md#fn-iec_report_gi) | [`iec_client_cb_enable`](docs/api-14-client-cb.md#fn-iec_client_cb_enable)、[`iec_client_read_report`](docs/api-09-client-connect.md#fn-iec_client_read_report)、[`iec_client_parse_report`](docs/api-15-client-log.md#fn-iec_client_parse_report) |
| 发 GOOSE | [`iec_goose_set_hook`](docs/api-06-goose-sv.md#fn-iec_goose_set_hook) 把完整以太网帧交给调用方发出；[`iec_goose_enable`](docs/api-06-goose-sv.md#fn-iec_goose_enable)；循环里 [`iec_goose_tick`](docs/api-06-goose-sv.md#fn-iec_goose_tick) 或 [`iec_runtime_tick`](docs/api-08-server.md#fn-iec_runtime_tick) | 主站改对端 GoCB 时用 [`iec_client_cb_enable`](docs/api-14-client-cb.md#fn-iec_client_cb_enable) |
| 收 GOOSE | 调用方从网卡拿到帧后：[`iec_goose_decode`](docs/api-06-goose-sv.md#fn-iec_goose_decode) 看内容，[`iec_goose_apply`](docs/api-06-goose-sv.md#fn-iec_goose_apply) 写入模型 | 收帧走本机以太网 |
| 发采样值 | [`iec_sv_set_hook`](docs/api-06-goose-sv.md#fn-iec_sv_set_hook)、[`iec_sv_enable`](docs/api-06-goose-sv.md#fn-iec_sv_enable)、[`iec_sv_publish`](docs/api-06-goose-sv.md#fn-iec_sv_publish)；帧同样由挂钩交给调用方发出 | 主站改对端 SvCB 时用 [`iec_client_cb_enable`](docs/api-14-client-cb.md#fn-iec_client_cb_enable) |
| 收采样值 | 调用方从网卡拿到帧后：[`iec_sv_decode`](docs/api-06-goose-sv.md#fn-iec_sv_decode)、[`iec_sv_apply`](docs/api-15-client-log.md#fn-iec_sv_apply) | 收帧走本机以太网 |
| 定值组 | [`iec_sg_select_edit`](docs/api-04-control-sg.md#fn-iec_sg_select_edit) → 按种类 `iec_sg_set_*` → [`iec_sg_confirm`](docs/api-04-control-sg.md#fn-iec_sg_confirm) → [`iec_sg_select_active`](docs/api-04-control-sg.md#fn-iec_sg_select_active) | [`iec_client_sg_select_edit`](docs/api-14-client-cb.md#fn-iec_client_sg_select_edit) → [`iec_client_sg_confirm`](docs/api-14-client-cb.md#fn-iec_client_sg_confirm) → [`iec_client_sg_select_active`](docs/api-14-client-cb.md#fn-iec_client_sg_select_active) |
| 文件 | [`iec_file_add`](docs/api-07-log-file.md#fn-iec_file_add) 把文件放进模型 | [`iec_client_file_dir`](docs/api-13-client-file.md#fn-iec_client_file_dir)、[`iec_client_file_open`](docs/api-13-client-file.md#fn-iec_client_file_open) / `read` / `close`，或一次 [`iec_client_file_get`](docs/api-15-client-log.md#fn-iec_client_file_get) |
| 日志 | [`iec_log_write`](docs/api-07-log-file.md#fn-iec_log_write)、[`iec_lcb_enable`](docs/api-07-log-file.md#fn-iec_lcb_enable) | [`iec_client_log_read`](docs/api-15-client-log.md#fn-iec_client_log_read) |
| 口令 / TLS | [`iec_server_set_password`](docs/api-08-server.md#fn-iec_server_set_password)、[`iec_server_set_tls`](docs/api-08-server.md#fn-iec_server_set_tls)、[`iec_server_set_tls_ca`](docs/api-08-server.md#fn-iec_server_set_tls_ca) | [`iec_client_set_password`](docs/api-09-client-connect.md#fn-iec_client_set_password)、[`iec_client_set_tls`](docs/api-09-client-connect.md#fn-iec_client_set_tls)、[`iec_client_connect_tls`](docs/api-09-client-connect.md#fn-iec_client_connect_tls) |
| 诊断落盘 | [`iec_set_log_hook`](docs/api-15-client-log.md#fn-iec_set_log_hook) | 同左 |

遥控失败时，主站用 [`iec_client_control_note`](docs/api-10-client-rw.md#fn-iec_client_control_note) 取 LastApplError。普通读写失败看返回值和 [`iec_client_last_error`](docs/api-09-client-connect.md#fn-iec_client_last_error) 即可。

#### 多数项目可以先不调

这些接口给工具、自测、或要展示 SCL 细节的画面用。业务程序用不到对应功能时，可以先不封装进自己的 API。

| 类别 | 例子 | 什么时候才需要 |
|------|------|----------------|
| SCL 能力查询 | `iec_model_conf_ds_max`、`iec_model_rpt_max`、`iec_model_sv_samples_per_sec`、`iec_model_client_max_goose` | 画面要显示 ICD 声明的上限，或做 SCL 检查工具 |
| 版本目录 | `iec_edition_names`、`iec_edition_at`、`iec_edition_features` | 界面要列出 Ed1/Ed2/Ed2.1/Ed2.2；连 Ed1 装置只需 `set_edition_name` |
| 树遍历 | `iec_node_child`、`iec_node_next`、`iec_node_parent` | 自己做模型浏览器；已知点名时用 `iec_model_find` 即可 |
| 取代全套 | `iec_node_substitute_*` | 装置要做取代；主站写 `subEna`/`subVal` 走普通写值 |
| 以太网拆帧 | `iec_eth_macs`、`iec_eth_vlans`、`iec_eth_apdu_body` | 自己抓帧、对 APPID/VLAN；收发 GOOSE/SV 用 decode/apply 即可 |
| 控制块细项读写 | `iec_report_set_optflds`、`iec_goose_set_min_ms`、`iec_client_gocb_goid` | 运行中改组态；SCL 已配好且不再改时不用 |
| 异步读 | `iec_client_post_read`、`iec_client_wait_mms` | 同一连接上要叠多条未完成读 |
| 数组/成员切片 | `iec_client_read_alt`、`iec_client_write_alt` | 只读写数组某一个下标，或结构里某一个成员 |
| 宽整数 | `*_int128`、`*_uint128`、`*_bitstr_bytes` | ICD 里真有 INT128 或超长位串 |

`iec_model_*` 里还有一批 GetDirectory / GetDataDefinition / GetAllDataValues。那是装置进程内模拟 MMS 服务，给测试或本机工具用。主站列目录、读定义，走对应的 `iec_client_*`。

#### 按一句话查

| 我要做什么 | 调用这些（按顺序） |
|-----------|-------------------|
| 装 ICD/CID，在装置里改遥测遥信 | [`iec_model_create`](docs/api-02-model.md#fn-iec_model_create) → [`iec_model_load_file`](docs/api-02-model.md#fn-iec_model_load_file) → [`iec_model_find`](docs/api-02-model.md#fn-iec_model_find) → [`iec_node_set_bool`](docs/api-03-node.md#fn-iec_node_set_bool) / [`iec_node_set_float`](docs/api-03-node.md#fn-iec_node_set_float) |
| 装置对外开 MMS 服务 | [`iec_server_create`](docs/api-08-server.md#fn-iec_server_create) → [`iec_server_listen`](docs/api-08-server.md#fn-iec_server_listen) → 循环 [`iec_server_poll`](docs/api-08-server.md#fn-iec_server_poll)（内部已 tick） |
| 主站连上装置 | [`iec_client_create`](docs/api-09-client-connect.md#fn-iec_client_create) → [`iec_client_connect`](docs/api-09-client-connect.md#fn-iec_client_connect) → [`iec_client_identify`](docs/api-11-client-dir.md#fn-iec_client_identify) / [`iec_client_server_dir`](docs/api-11-client-dir.md#fn-iec_client_server_dir) |
| 主站读/写一个叶子 | [`iec_client_read_bool`](docs/api-10-client-rw.md#fn-iec_client_read_bool) / [`iec_client_write_float`](docs/api-10-client-rw.md#fn-iec_client_write_float) 等，按种类选 |
| 遥控（装置侧） | [`iec_control_set_handler`](docs/api-04-control-sg.md#fn-iec_control_set_handler) → [`iec_control_select`](docs/api-04-control-sg.md#fn-iec_control_select) → [`iec_control_operate`](docs/api-04-control-sg.md#fn-iec_control_operate) |
| 遥控（主站） | [`iec_client_select`](docs/api-10-client-rw.md#fn-iec_client_select) 或 [`iec_client_select_with_value`](docs/api-10-client-rw.md#fn-iec_client_select_with_value) → [`iec_client_operate`](docs/api-10-client-rw.md#fn-iec_client_operate)；也可 [`iec_client_write_control`](docs/api-10-client-rw.md#fn-iec_client_write_control) |
| 装置发报告 | [`iec_report_enable`](docs/api-05-report.md#fn-iec_report_enable) → [`iec_report_gi`](docs/api-05-report.md#fn-iec_report_gi) / [`iec_report_tick`](docs/api-05-report.md#fn-iec_report_tick) → [`iec_report_encode`](docs/api-05-report.md#fn-iec_report_encode) |
| 主站收报告、改报告控制块 | [`iec_client_cb_enable`](docs/api-14-client-cb.md#fn-iec_client_cb_enable) → [`iec_client_report_gi`](docs/api-14-client-cb.md#fn-iec_client_report_gi)；读当前组态 [`iec_client_get_rcb`](docs/api-14-client-cb.md#fn-iec_client_get_rcb) |
| 装置发 GOOSE | [`iec_goose_set_hook`](docs/api-06-goose-sv.md#fn-iec_goose_set_hook) → [`iec_goose_enable`](docs/api-06-goose-sv.md#fn-iec_goose_enable) → [`iec_goose_tick`](docs/api-06-goose-sv.md#fn-iec_goose_tick) |
| 装置收 GOOSE | [`iec_goose_decode`](docs/api-06-goose-sv.md#fn-iec_goose_decode) / [`iec_goose_apply`](docs/api-06-goose-sv.md#fn-iec_goose_apply) |
| 装置发采样值 | [`iec_sv_set_hook`](docs/api-06-goose-sv.md#fn-iec_sv_set_hook) → [`iec_sv_enable`](docs/api-06-goose-sv.md#fn-iec_sv_enable) → [`iec_sv_publish`](docs/api-06-goose-sv.md#fn-iec_sv_publish) |
| 装置收采样值 | [`iec_sv_decode`](docs/api-06-goose-sv.md#fn-iec_sv_decode) / [`iec_sv_apply`](docs/api-15-client-log.md#fn-iec_sv_apply) |
| 切换定值组（装置） | [`iec_sg_select_edit`](docs/api-04-control-sg.md#fn-iec_sg_select_edit) → [`iec_sg_set_bool`](docs/api-04-control-sg.md#fn-iec_sg_set_bool) → [`iec_sg_confirm`](docs/api-04-control-sg.md#fn-iec_sg_confirm) → [`iec_sg_select_active`](docs/api-04-control-sg.md#fn-iec_sg_select_active) |
| 切换定值组（主站） | [`iec_client_sg_select_edit`](docs/api-14-client-cb.md#fn-iec_client_sg_select_edit) → [`iec_client_sg_confirm`](docs/api-14-client-cb.md#fn-iec_client_sg_confirm) → [`iec_client_sg_select_active`](docs/api-14-client-cb.md#fn-iec_client_sg_select_active) |
| 打开/关闭报告、GOOSE、采样、日志 | [`iec_client_cb_enable`](docs/api-14-client-cb.md#fn-iec_client_cb_enable) / [`iec_client_cb_enabled`](docs/api-14-client-cb.md#fn-iec_client_cb_enabled) |
| 进程内放文件、写日志 | [`iec_file_add`](docs/api-07-log-file.md#fn-iec_file_add) / [`iec_log_write`](docs/api-07-log-file.md#fn-iec_log_write) |
| 主站拉文件、读日志 | [`iec_client_file_get`](docs/api-15-client-log.md#fn-iec_client_file_get) / [`iec_client_log_read`](docs/api-15-client-log.md#fn-iec_client_log_read) |
| 对上第 1 版装置 | [`iec_client_set_edition_name`](docs/api-01-library.md#fn-iec_client_set_edition_name)(`client`, `"Ed1"`)。各大版不向下兼容，默认最新档 Ed2.2 |
| 看失败原因 | [`iec_strerror`](docs/api-01-library.md#fn-iec_strerror)；客户端另有 [`iec_client_last_error`](docs/api-09-client-connect.md#fn-iec_client_last_error) |

函数全名、参数、返回值在下面 [按名字速查](docs/api-index.md#fn-index) 和各分组详情里。

<h3 id="lang-c">按语言看调用方式（导航）</h3>

每种语言的 README 按同一套 C 符号写调用方法。C 没有单独包装，接口就是头文件本身。找函数：本页 [按任务选接口](#这么多接口怎么选) 或 [按名字速查](docs/api-index.md#fn-index)。

| 语言 | 调用说明（全部接口） | 源码 |
|------|----------------------|------|
| **C** | [接口速查](docs/api-index.md)；示例 [`examples/demo.c`](examples/demo.c) | `#include "iec61850/iec61850.h"` |
| **C++** | [`wrappers/cpp/README.md`](wrappers/cpp/README.md) | [`iec61850.hpp`](wrappers/cpp/iec61850.hpp) |
| **C#** | [`wrappers/csharp/README.md`](wrappers/csharp/README.md) | [`Program.cs`](wrappers/csharp/Program.cs)、[`Client.cs`](wrappers/csharp/Client.cs)、[`Server.cs`](wrappers/csharp/Server.cs) |
| **Go** | [`wrappers/go/README.md`](wrappers/go/README.md) | [`iec61850.go`](wrappers/go/iec61850.go)、[`client.go`](wrappers/go/client.go)、[`server.go`](wrappers/go/server.go) |
| **Java** | [`wrappers/java/README.md`](wrappers/java/README.md) | [`src/iec61850`](wrappers/java/src/iec61850) |

C 最短路径：`iec_model_create` → `iec_model_load_file` → `iec_model_find` → `iec_node_set_*`；服务端再 `iec_server_create` / `listen` / `poll`；客户端 `iec_client_create` / `connect` / `read_bool`。失败看 `iec_strerror`。

---


## 不在这套库里

- 与第三方栈的互操作证书、IEC 61850-10 实验室程序。`ctest` 只覆盖本库对本库、对照 7-2/8-1 语义。
- 双网切换策略、虚端子 CRC（不是 8-1 报文字段）。
- IEC 61850-8-2、IEC 60870-5-104、R-GOOSE/R-SMV、SNTP、网卡抓包、SQLite、HTTP/JSON、从 SCD 生成 C：换传输或演示胶水，不进本库。
- IEC 62351-3 的 MMS TLS 已作为可选项接入（Windows Schannel / 可选 OpenSSL），不捆绑 mbedtls。站内 GOOSE/SV 组播仍不走 TLS。IEC 62351-4 ACSE 证书和 IEC 62351-6 GOOSE/SV 签名、APDU 加密是可选项，由调用方配置证书和密钥。
- 保护、逆变器、调速器、画面：各厂家业务，调用本库，不进本库。
