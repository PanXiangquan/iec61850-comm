# IEC 61850 communication library (iec61850-comm)

[Language](README.md) · [中文](README.zh-CN.md) | **English**

Open this file in Markdown preview or a browser to follow the links (VS Code: Open Preview; Chrome: a Markdown plugin).

<nav>

| [What it does](#what-it-does) | [Binaries](#binaries) | [Build and test](#build-and-test) | [Call rules](#call-rules) | [Logging](#logging-library-reports-caller-writes) |
| [Pick APIs by task](#pick-apis-by-task) | [Contents](#contents) | [API index](docs/en/api-index.md) |
| [C](#lang-c) | [C++](wrappers/cpp/README.en.md) | [C#](wrappers/csharp/README.en.md) | [Go](wrappers/go/README.en.md) | [Java](wrappers/java/README.en.md) |
| [Error codes](docs/en/types.md#error-codes) | [Enums](docs/en/types.md#control-enums) | [Structs](docs/en/types.md#structs) | [Out of scope](#out-of-scope) |

</nav>

---

## Contents

This README covers purpose, build, call rules, and which APIs a project actually needs. Parameter tables live under `docs/en/`, split by function and API group.

| Document | Contents |
|----------|----------|
| [Pick APIs by task](#pick-apis-by-task) | Minimum calls for each project role |
| [Types: errors, enums, structs](docs/en/types.md) | `IEC_*`, `Iec*Info`, and callbacks used in parameter tables |
| [API index](docs/en/api-index.md) | Find any of the 623 functions by name |
| [1. Library info and time](docs/en/api-01-library.md) | Prototypes, parameters, return values |
| [2. Model](docs/en/api-02-model.md) | Prototypes, parameters, return values |
| [3. Data nodes](docs/en/api-03-node.md) | Prototypes, parameters, return values |
| [4. Control and setting groups (IED)](docs/en/api-04-control-sg.md) | Prototypes, parameters, return values |
| [5. Reports (IED)](docs/en/api-05-report.md) | Prototypes, parameters, return values |
| [6. GOOSE / sampled values (IED)](docs/en/api-06-goose-sv.md) | Prototypes, parameters, return values |
| [7. In-process logs and files](docs/en/api-07-log-file.md) | Prototypes, parameters, return values |
| [8. Runtime and MMS server](docs/en/api-08-server.md) | Prototypes, parameters, return values |
| [9. Client connection](docs/en/api-09-client-connect.md) | Prototypes, parameters, return values |
| [10. Client leaf read/write and control](docs/en/api-10-client-rw.md) | Prototypes, parameters, return values |
| [11. Client directory and definition](docs/en/api-11-client-dir.md) | Prototypes, parameters, return values |
| [12. Client data sets](docs/en/api-12-client-dataset.md) | Prototypes, parameters, return values |
| [13. Client files](docs/en/api-13-client-file.md) | Prototypes, parameters, return values |
| [14. Client control blocks, setting groups, GI](docs/en/api-14-client-cb.md) | Prototypes, parameters, return values |
| [15. Client logs and references](docs/en/api-15-client-log.md) | Prototypes, parameters, return values |

---

## What it does

This is **one IEC 61850 communication library** (8-1 MMS + 9-2 GOOSE/SV) for vendor IEDs and clients.

| Does | Does not |
|------|----------|
| Read ICD/CID/SCL and build an `LN$FC$DO` data tree | Differential, overcurrent, MPPT, grid-tie policy |
| MMS association, read/write, reports, control blocks, files, logs (TCP/IPv4 and TCP/IPv6, optional TLS) | Screens, alarm policy, control interlocking |
| GOOSE `0x88B8` and sampled-value `0x88BA` encode/decode | 8-2, 104, R-GOOSE, pcap, SNTP, SQLite, ISO/CLNP |

Each application `#include "iec61850.h"` (or uses the C#/Go/Java thin wrapper) and does not encode MMS itself. Product differences live in which LNs and services the SCL enables, not in a separate “protection library” or “PV library”.

There are **623** public APIs. That list is the full manual. One project uses only part of it. Start with [Pick APIs by task](#pick-apis-by-task).

**The protocol implementation is C only.** Public header: [`include/iec61850/iec61850.h`](include/iec61850/iec61850.h). C++ / C# / Go / Java load the same shared library. `iec_comm_profiles()` lists the 8-1 profiles this library implements.

8-1 profiles and this library:

| Profile | This library |
|---------|----------------|
| MMS / TCP / IPv4 (RFC 1006 TPKT+COTP) | Yes. Write `127.0.0.1` or `0.0.0.0` in `host` / `bind_ip` |
| MMS / TCP / IPv6 | Yes. Write `::1`, `[::1]`, or `::` (any address, dual-stack if possible) |
| MMS / TLS (IEC 62351-3) | Optional. `iec_client_connect_tls` |
| MMS / ACSE certificates (IEC 62351-4) | Optional. `iec_server_set_acse_cert` / `iec_client_set_acse_cert` |
| Station GOOSE Ethernet `0x88B8` | Yes. MAC/VLAN/APPID come from SCL |
| Sampled values Ethernet `0x88BA` | Yes |
| GOOSE/SV signatures and APDU encryption (IEC 62351-6) | Optional. `iec_goose_set_sec` / `iec_sv_set_sec` |
| R-GOOSE / R-SMV, 8-2, 104, SNTP, CLNP/X.25 | No |

---

## Binaries

| System | Shared library |
|--------|----------------|
| Windows | `libiec61850.dll` |
| Linux (Kylin, UnionTech UOS, openEuler, and similar) | `libiec61850.so` |
| macOS | `libiec61850.dylib` |

The same sources cover x86 / x86_64 / ARM / AArch64. Integers on the wire are big-endian. After a build, binaries are in `build/bin`.

Sources are split by layer. Callers still include only `iec61850/iec61850.h`:

| Directory | Contents |
|-----------|----------|
| `src/comm/common` | Buffers, diagnostics, ports, editions, Ethernet |
| `src/comm/model`, `include/iec61850/comm` | Model, SCL, data, directory, FC/ASN |
| `src/mms/server` | MMS server and confirmed-request handling |
| `src/mms/client` | MMS client and request encoding |
| `src/mms/common`, `include/iec61850/mms` | OSI, TLS, and shared MMS definitions |
| `src/goose/publisher`, `src/goose/subscriber`, `src/goose/common`, `include/iec61850/goose` | GOOSE publish, subscribe, and shared codec |
| `src/sv/publisher`, `src/sv/subscriber`, `src/sv/common`, `include/iec61850/sv` | Sampled-value publish, subscribe, and shared packing |
| `src/acsi/server`, `include/iec61850/acsi` | Control, reports, logs, service tracking |

Source files longer than about 1000 lines are split by small feature into fragments in the same directory, named `xxx_feature`, for example `dir_names.c` and `control_operate.c`. The original file `#include`s those fragments, so the translation unit stays the same. `IecNode`, `IecCtl`, `IecModel`, and `IecClient` live in `model_node.h`, `model_ctl.h`, `model_core.h`, and `client_priv.h`; field order and layout are unchanged.

Set environment variable **`IEC61850_LIB`** to the absolute path of the shared library if needed.

---

## Build and test

From directory `iec61850-comm`:

```text
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

`ctest` passes the **absolute path** of `tests/demo.icd`. If you run an exe from `build/bin`, the default relative path `tests/demo.icd` is resolved from the **current working directory** and a missing file reports `io error`. Run from `iec61850-comm`, or pass a full path:

```text
cd /d E:\05 测试工具\61850\iec61850-comm
build\bin\iec61850_demo.exe tests\demo.icd
build\bin\iec61850_test.exe tests\demo.icd
```

Cross-compile AArch64:

```text
cmake -S . -B build-arm -G Ninja -DCMAKE_C_COMPILER=aarch64-linux-gnu-gcc -DCMAKE_CXX_COMPILER=aarch64-linux-gnu-g++
cmake --build build-arm --target iec61850
```

`ctest` has three groups:

| Test | Program | Contents |
|------|---------|----------|
| function | `iec61850_test` | Model, reports, GOOSE/SV, control, MMS, log hook |
| perf | `iec61850_test_perf` | Leaf read/write, report encode, MMS read loop timing |
| stress | `iec61850_test_stress` | Repeated association, writes, multi-client reads |

These tests cover what this library can check against itself. They are **not** an IEC 61850-10 or State Grid conformance certificate.

---

## Call rules

If you do not know which function to call, start with [Pick APIs by task](#pick-apis-by-task). That section lists the minimum set for each project role. You do not need all 623 APIs. After you have a function name, open [API index](docs/en/api-index.md#fn-index) for parameters.

Every language follows these rules:

1. **Return value**: `IEC_OK` (0) succeeds; a negative value fails. Use `iec_strerror(rc)` for the reason.
2. **Handles**: `IecModel`, `IecNode`, `IecServer`, `IecClient` are opaque. Create and destroy in pairs. `destroy(NULL)` does nothing.
3. **Names**: client `domain` looks like `DEMOLD0`; `item` looks like `GGIO1$ST$Ind1$stVal`. Model lookup `ref` looks like `DEMOLD0/GGIO1.Ind1.stVal`.
4. **Directory buffers**: `buf` is multi-line text, one name per line, each line ends with `\n`.
5. **Path encoding**: the OS local encoding; on Linux this is usually UTF-8.
6. **Windows link**: define `IEC61850_DLL` when compiling against the DLL import library. The library build already defines `IEC61850_BUILD`.
7. **Calling convention**: cdecl. C `int` is `int32` in Go.
8. **Logging**: see the next section. Return values report success or failure; logs report runtime context.

### Logging (library reports, caller writes)

This library **does not write log files and does not print diagnostics to stdout/stderr** (except the test programs' own `printf`).

| Duty | Who |
|------|-----|
| Success / failure | Return value `IEC_OK` / `IEC_ERR_*`, decoded by `iec_strerror`. Clients also have `iec_client_last_error`. |
| Runtime context | Optional hook `iec_set_log_hook`. One callback carries level, **API name**, **library source file**, **line**, and a message. |
| File / screen | **The caller**. Connect the hook to syslog, a file, or a UI. If the hook is `NULL`, the library drops every record. |

```c
static void on_log(void *user, int level, const char *api, const char *file, int line, const char *msg) {
  FILE *fp = (FILE *)user; /* or syslog, a ring buffer */
  fprintf(fp, "%s %s %s:%d %s\n", iec_log_level_name(level), api, file, line, msg);
}

int main(void) {
  FILE *fp = fopen("device.log", "a"); /* the caller's file, not an internal library file */
  iec_set_log_hook(on_log, fp);
  iec_set_log_level(IEC_LOG_INFO); /* ERROR=1 WARN=2 INFO=3 DEBUG=4, default INFO */
  /* …application… */
  iec_set_log_hook(NULL, NULL);
  fclose(fp);
}
```

- The hook runs on the **same thread** as the API call. Do not call back into this library from the hook, and do not block for long.
- GOOSE/SV hot paths do not emit DEBUG by default, so sampling is not slowed down.
- Important steps (load SCL, listen, association, Abort/Release) use INFO. Failures use ERROR, with the API name and source location.

**Server flow**

1. `iec_model_create` → `iec_model_load_file` (or `load_memory`)
2. Change process values with `iec_model_find` / `iec_node_set_*`
3. `iec_server_create` → `iec_server_listen(ip, port)`
4. Loop: `iec_server_poll` (it already calls `iec_runtime_tick`). Call `iec_runtime_tick(iec_mono_ms())` separately only when there is no server.
5. Stop: `iec_server_request_stop` → `destroy`

**Client flow**

1. `iec_client_create` → `iec_client_connect("127.0.0.1", port, timeout_ms)`
2. `iec_client_read_bool` / `write_control` / `names`, and so on
3. Finish: `iec_client_release` (Conclude) or `iec_client_abort`, then `iec_client_destroy`

---

## How each language calls the library

Public functions are all in C: every `IEC_API` in [`include/iec61850/iec61850.h`](include/iec61850/iec61850.h) (parameter tables: [API index](docs/en/api-index.md)). C++ / C# / Go / Java **load the same shared library** and do not reimplement MMS. The C#, Go, and Java wrappers already bind all 623 public APIs; call the same `iec_*`. **Do not implement the protocol yourself.**

<h3 id="pick-apis-by-task">Pick APIs by task</h3>

There are **623** public APIs. That list is the full manual. One project usually plays one or two roles and uses a small subset. After you know which functions to call, use [API index](docs/en/api-index.md#fn-index) and the group pages for parameters.

Model lookup uses dots: `DEMOLD0/GGIO1.Ind1.stVal`. Client MMS uses dollar signs: `GGIO1$ST$Ind1$stVal`. Always check the return value. `iec_strerror` turns it into a short sentence.

#### Choose the project role first

| What the project does | Side | Minimum APIs |
|-----------------------|------|----------------|
| IED: load ICD, change analogs/status, serve MMS | IED | Load model, read/write nodes, server listen/poll |
| Client / test tool: connect to an existing IED, read, control | Client | `iec_client_*` connect and typed read/write |
| Publish or subscribe GOOSE only | IED Ethernet | GOOSE hook, enable, tick, decode/apply |
| Publish or subscribe sampled values only | IED Ethernet | SV hook, enable, publish, decode/apply |
| Self-test, demo, simulate both IED and client | Both | Combine the rows above as needed |

The IED side changes the model in this process. The client side changes the remote IED. Only a loopback test writes both sides.

A client program starts from `iec_client_*`. An IED program starts from the model and `iec_server_*`. GOOSE/SV use Ethernet, separate from the MMS association. This library encodes and decodes frames. The caller sends and receives on the NIC. The library has no pcap.

[`examples/demo.c`](examples/demo.c) only loads SCL and prints domains, reports, GOOSE, sampled values, and log control blocks. It uses few functions.

#### Minimum IED: load a model and serve

Most IED programs start here. Add reports, GOOSE, and control only if the ICD has those control blocks.

```c
IecModel *m = iec_model_create();
iec_model_load_file(m, "device.icd");          /* or load_memory */
IecNode *n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
iec_node_set_bool(n, 1);                       /* pick set_float / set_int by leaf kind */

IecServer *s = iec_server_create(m);
iec_server_listen(s, "0.0.0.0", 102);
while (iec_server_running(s)) {
  iec_server_poll(s, 50);                      /* already calls iec_runtime_tick */
}
iec_server_request_stop(s);
iec_server_destroy(s);
iec_model_destroy(m);
```

Functions used above:

| Step | Functions |
|------|-----------|
| Create model, load SCL, free | [`iec_model_create`](docs/en/api-02-model.md#fn-iec_model_create), [`iec_model_load_file`](docs/en/api-02-model.md#fn-iec_model_load_file), [`iec_model_destroy`](docs/en/api-02-model.md#fn-iec_model_destroy) |
| Find a point, change process values | [`iec_model_find`](docs/en/api-02-model.md#fn-iec_model_find), [`iec_node_set_bool`](docs/en/api-03-node.md#fn-iec_node_set_bool) / [`iec_node_set_float`](docs/en/api-03-node.md#fn-iec_node_set_float), and similar |
| Start MMS | [`iec_server_create`](docs/en/api-08-server.md#fn-iec_server_create), [`iec_server_listen`](docs/en/api-08-server.md#fn-iec_server_listen), [`iec_server_poll`](docs/en/api-08-server.md#fn-iec_server_poll), [`iec_runtime_tick`](docs/en/api-08-server.md#fn-iec_runtime_tick), [`iec_mono_ms`](docs/en/api-01-library.md#fn-iec_mono_ms) |
| Stop the server | [`iec_server_request_stop`](docs/en/api-08-server.md#fn-iec_server_request_stop), [`iec_server_destroy`](docs/en/api-08-server.md#fn-iec_server_destroy) |
| Failure reason | [`iec_strerror`](docs/en/api-01-library.md#fn-iec_strerror) |

If the ICD has a report control block, after the client writes `RptEna` the server sends reports from `poll`/`tick`. Call [`iec_report_enable`](docs/en/api-05-report.md#fn-iec_report_enable) when the IED itself must enable reporting.

#### Minimum client: connect and read/write

```c
IecClient *c = iec_client_create();
iec_client_connect(c, "192.168.1.10", 102, 3000);
int v = 0;
iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v);
iec_client_release(c);
iec_client_destroy(c);
```

The two sketches above omit return-value checks. Production code checks `IEC_OK` on every call that returns `int`, and uses `iec_strerror` on failure.

If the peer is an Edition 1 device, call [`iec_client_set_edition_name`](docs/en/api-01-library.md#fn-iec_client_set_edition_name)`(c, "Ed1")` before connect. The default is the latest edition, Ed2.2. Editions are not backward compatible.

For typed values, pick one read/write pair that matches the leaf, for example `read_bool`/`write_bool` or `read_float`/`write_float`. If the ICD has no INT128, you can leave out wide APIs such as `iec_client_read_int128`.

#### Add these only when the project needs them

| Feature | IED side | Client side |
|---------|----------|-------------|
| Control | [`iec_control_set_handler`](docs/en/api-04-control-sg.md#fn-iec_control_set_handler); [`iec_control_operate`](docs/en/api-04-control-sg.md#fn-iec_control_operate) when needed | [`iec_client_select`](docs/en/api-10-client-rw.md#fn-iec_client_select) or [`iec_client_select_with_value`](docs/en/api-10-client-rw.md#fn-iec_client_select_with_value), then [`iec_client_operate`](docs/en/api-10-client-rw.md#fn-iec_client_operate) |
| Reports | [`iec_report_enable`](docs/en/api-05-report.md#fn-iec_report_enable), [`iec_report_gi`](docs/en/api-05-report.md#fn-iec_report_gi) | [`iec_client_cb_enable`](docs/en/api-14-client-cb.md#fn-iec_client_cb_enable), [`iec_client_read_report`](docs/en/api-09-client-connect.md#fn-iec_client_read_report), [`iec_client_parse_report`](docs/en/api-15-client-log.md#fn-iec_client_parse_report) |
| Publish GOOSE | [`iec_goose_set_hook`](docs/en/api-06-goose-sv.md#fn-iec_goose_set_hook) hands the full Ethernet frame to the caller; [`iec_goose_enable`](docs/en/api-06-goose-sv.md#fn-iec_goose_enable); [`iec_goose_tick`](docs/en/api-06-goose-sv.md#fn-iec_goose_tick) or [`iec_runtime_tick`](docs/en/api-08-server.md#fn-iec_runtime_tick) in the loop | To change the peer GoCB: [`iec_client_cb_enable`](docs/en/api-14-client-cb.md#fn-iec_client_cb_enable) |
| Subscribe GOOSE | After the caller takes a frame from the NIC: [`iec_goose_decode`](docs/en/api-06-goose-sv.md#fn-iec_goose_decode) to inspect, [`iec_goose_apply`](docs/en/api-06-goose-sv.md#fn-iec_goose_apply) to write the model | Frames stay on local Ethernet |
| Publish sampled values | [`iec_sv_set_hook`](docs/en/api-06-goose-sv.md#fn-iec_sv_set_hook), [`iec_sv_enable`](docs/en/api-06-goose-sv.md#fn-iec_sv_enable), [`iec_sv_publish`](docs/en/api-06-goose-sv.md#fn-iec_sv_publish); the hook likewise hands the frame to the caller | To change the peer SvCB: [`iec_client_cb_enable`](docs/en/api-14-client-cb.md#fn-iec_client_cb_enable) |
| Subscribe sampled values | After the caller takes a frame from the NIC: [`iec_sv_decode`](docs/en/api-06-goose-sv.md#fn-iec_sv_decode), [`iec_sv_apply`](docs/en/api-15-client-log.md#fn-iec_sv_apply) | Frames stay on local Ethernet |
| Setting groups | [`iec_sg_select_edit`](docs/en/api-04-control-sg.md#fn-iec_sg_select_edit) → typed `iec_sg_set_*` → [`iec_sg_confirm`](docs/en/api-04-control-sg.md#fn-iec_sg_confirm) → [`iec_sg_select_active`](docs/en/api-04-control-sg.md#fn-iec_sg_select_active) | [`iec_client_sg_select_edit`](docs/en/api-14-client-cb.md#fn-iec_client_sg_select_edit) → [`iec_client_sg_confirm`](docs/en/api-14-client-cb.md#fn-iec_client_sg_confirm) → [`iec_client_sg_select_active`](docs/en/api-14-client-cb.md#fn-iec_client_sg_select_active) |
| Files | [`iec_file_add`](docs/en/api-07-log-file.md#fn-iec_file_add) puts a file in the model | [`iec_client_file_dir`](docs/en/api-13-client-file.md#fn-iec_client_file_dir), [`iec_client_file_open`](docs/en/api-13-client-file.md#fn-iec_client_file_open) / `read` / `close`, or one-shot [`iec_client_file_get`](docs/en/api-15-client-log.md#fn-iec_client_file_get) |
| Logs | [`iec_log_write`](docs/en/api-07-log-file.md#fn-iec_log_write), [`iec_lcb_enable`](docs/en/api-07-log-file.md#fn-iec_lcb_enable) | [`iec_client_log_read`](docs/en/api-15-client-log.md#fn-iec_client_log_read) |
| Password / TLS | [`iec_server_set_password`](docs/en/api-08-server.md#fn-iec_server_set_password), [`iec_server_set_tls`](docs/en/api-08-server.md#fn-iec_server_set_tls), [`iec_server_set_tls_ca`](docs/en/api-08-server.md#fn-iec_server_set_tls_ca) | [`iec_client_set_password`](docs/en/api-09-client-connect.md#fn-iec_client_set_password), [`iec_client_set_tls`](docs/en/api-09-client-connect.md#fn-iec_client_set_tls), [`iec_client_connect_tls`](docs/en/api-09-client-connect.md#fn-iec_client_connect_tls) |
| Diagnostic log | [`iec_set_log_hook`](docs/en/api-15-client-log.md#fn-iec_set_log_hook) | Same |

On control failure, the client reads LastApplError with [`iec_client_control_note`](docs/en/api-10-client-rw.md#fn-iec_client_control_note). Ordinary read/write failures use the return value and [`iec_client_last_error`](docs/en/api-09-client-connect.md#fn-iec_client_last_error).

#### Most projects can leave these unused

These APIs are for tools, self-test, or screens that show SCL details. If the application does not need the feature, it can leave them out of its own API.

| Kind | Examples | When you need them |
|------|----------|--------------------|
| SCL capability queries | `iec_model_conf_ds_max`, `iec_model_rpt_max`, `iec_model_sv_samples_per_sec`, `iec_model_client_max_goose` | A screen shows ICD limits, or you are writing an SCL checker |
| Edition catalog | `iec_edition_names`, `iec_edition_at`, `iec_edition_features` | A UI lists Ed1/Ed2/Ed2.1/Ed2.2; talking to an Ed1 device only needs `set_edition_name` |
| Tree walk | `iec_node_child`, `iec_node_next`, `iec_node_parent` | You are writing a model browser; if you already know the point name, `iec_model_find` is enough |
| Full substitution set | `iec_node_substitute_*` | The IED implements substitution; a client writes `subEna`/`subVal` with ordinary writes |
| Ethernet parse helpers | `iec_eth_macs`, `iec_eth_vlans`, `iec_eth_apdu_body` | You capture frames and check APPID/VLAN yourself; GOOSE/SV send/receive can use decode/apply |
| Fine control-block writes | `iec_report_set_optflds`, `iec_goose_set_min_ms`, `iec_client_gocb_goid` | You change configuration at runtime; skip if SCL is already set and will not change |
| Asynchronous read | `iec_client_post_read`, `iec_client_wait_mms` | One connection must keep several reads outstanding |
| Array / member slice | `iec_client_read_alt`, `iec_client_write_alt` | Read or write one array index, or one member of a structure |
| Wide integers | `*_int128`, `*_uint128`, `*_bitstr_bytes` | The ICD actually has INT128 or a long bit string |

`iec_model_*` also has GetDirectory / GetDataDefinition / GetAllDataValues. Those simulate MMS services inside the IED process, for tests or local tools. A client lists directories and reads definitions with the matching `iec_client_*` calls.

#### Look up by one sentence

| I need to… | Call these, in order |
|------------|----------------------|
| Load ICD/CID and change analogs/status on the IED | [`iec_model_create`](docs/en/api-02-model.md#fn-iec_model_create) → [`iec_model_load_file`](docs/en/api-02-model.md#fn-iec_model_load_file) → [`iec_model_find`](docs/en/api-02-model.md#fn-iec_model_find) → [`iec_node_set_bool`](docs/en/api-03-node.md#fn-iec_node_set_bool) / [`iec_node_set_float`](docs/en/api-03-node.md#fn-iec_node_set_float) |
| Serve MMS from the IED | [`iec_server_create`](docs/en/api-08-server.md#fn-iec_server_create) → [`iec_server_listen`](docs/en/api-08-server.md#fn-iec_server_listen) → loop [`iec_server_poll`](docs/en/api-08-server.md#fn-iec_server_poll) (tick is inside poll) |
| Connect a client to an IED | [`iec_client_create`](docs/en/api-09-client-connect.md#fn-iec_client_create) → [`iec_client_connect`](docs/en/api-09-client-connect.md#fn-iec_client_connect) → [`iec_client_identify`](docs/en/api-11-client-dir.md#fn-iec_client_identify) / [`iec_client_server_dir`](docs/en/api-11-client-dir.md#fn-iec_client_server_dir) |
| Client read/write one leaf | [`iec_client_read_bool`](docs/en/api-10-client-rw.md#fn-iec_client_read_bool) / [`iec_client_write_float`](docs/en/api-10-client-rw.md#fn-iec_client_write_float), chosen by kind |
| Control (IED) | [`iec_control_set_handler`](docs/en/api-04-control-sg.md#fn-iec_control_set_handler) → [`iec_control_select`](docs/en/api-04-control-sg.md#fn-iec_control_select) → [`iec_control_operate`](docs/en/api-04-control-sg.md#fn-iec_control_operate) |
| Control (client) | [`iec_client_select`](docs/en/api-10-client-rw.md#fn-iec_client_select) or [`iec_client_select_with_value`](docs/en/api-10-client-rw.md#fn-iec_client_select_with_value) → [`iec_client_operate`](docs/en/api-10-client-rw.md#fn-iec_client_operate); or [`iec_client_write_control`](docs/en/api-10-client-rw.md#fn-iec_client_write_control) |
| IED sends reports | [`iec_report_enable`](docs/en/api-05-report.md#fn-iec_report_enable) → [`iec_report_gi`](docs/en/api-05-report.md#fn-iec_report_gi) / [`iec_report_tick`](docs/en/api-05-report.md#fn-iec_report_tick) → [`iec_report_encode`](docs/en/api-05-report.md#fn-iec_report_encode) |
| Client receives reports and edits the report control block | [`iec_client_cb_enable`](docs/en/api-14-client-cb.md#fn-iec_client_cb_enable) → [`iec_client_report_gi`](docs/en/api-14-client-cb.md#fn-iec_client_report_gi); read current config with [`iec_client_get_rcb`](docs/en/api-14-client-cb.md#fn-iec_client_get_rcb) |
| IED publishes GOOSE | [`iec_goose_set_hook`](docs/en/api-06-goose-sv.md#fn-iec_goose_set_hook) → [`iec_goose_enable`](docs/en/api-06-goose-sv.md#fn-iec_goose_enable) → [`iec_goose_tick`](docs/en/api-06-goose-sv.md#fn-iec_goose_tick) |
| IED receives GOOSE | [`iec_goose_decode`](docs/en/api-06-goose-sv.md#fn-iec_goose_decode) / [`iec_goose_apply`](docs/en/api-06-goose-sv.md#fn-iec_goose_apply) |
| IED publishes sampled values | [`iec_sv_set_hook`](docs/en/api-06-goose-sv.md#fn-iec_sv_set_hook) → [`iec_sv_enable`](docs/en/api-06-goose-sv.md#fn-iec_sv_enable) → [`iec_sv_publish`](docs/en/api-06-goose-sv.md#fn-iec_sv_publish) |
| IED receives sampled values | [`iec_sv_decode`](docs/en/api-06-goose-sv.md#fn-iec_sv_decode) / [`iec_sv_apply`](docs/en/api-15-client-log.md#fn-iec_sv_apply) |
| Switch setting group (IED) | [`iec_sg_select_edit`](docs/en/api-04-control-sg.md#fn-iec_sg_select_edit) → [`iec_sg_set_bool`](docs/en/api-04-control-sg.md#fn-iec_sg_set_bool) → [`iec_sg_confirm`](docs/en/api-04-control-sg.md#fn-iec_sg_confirm) → [`iec_sg_select_active`](docs/en/api-04-control-sg.md#fn-iec_sg_select_active) |
| Switch setting group (client) | [`iec_client_sg_select_edit`](docs/en/api-14-client-cb.md#fn-iec_client_sg_select_edit) → [`iec_client_sg_confirm`](docs/en/api-14-client-cb.md#fn-iec_client_sg_confirm) → [`iec_client_sg_select_active`](docs/en/api-14-client-cb.md#fn-iec_client_sg_select_active) |
| Enable/disable reports, GOOSE, sampled values, logs | [`iec_client_cb_enable`](docs/en/api-14-client-cb.md#fn-iec_client_cb_enable) / [`iec_client_cb_enabled`](docs/en/api-14-client-cb.md#fn-iec_client_cb_enabled) |
| Put a file in-process, write a log | [`iec_file_add`](docs/en/api-07-log-file.md#fn-iec_file_add) / [`iec_log_write`](docs/en/api-07-log-file.md#fn-iec_log_write) |
| Client downloads a file, reads a log | [`iec_client_file_get`](docs/en/api-15-client-log.md#fn-iec_client_file_get) / [`iec_client_log_read`](docs/en/api-15-client-log.md#fn-iec_client_log_read) |
| Talk to an Edition 1 device | [`iec_client_set_edition_name`](docs/en/api-01-library.md#fn-iec_client_set_edition_name)(`client`, `"Ed1"`). Editions are not backward compatible. Default is Ed2.2 |
| Failure reason | [`iec_strerror`](docs/en/api-01-library.md#fn-iec_strerror); clients also have [`iec_client_last_error`](docs/en/api-09-client-connect.md#fn-iec_client_last_error) |

Full names, parameters, and return values are in [API index](docs/en/api-index.md#fn-index) and the group pages.

<h3 id="lang-c">How each language calls the library (navigation)</h3>

Each language README uses the same C symbols. C has no wrapper; the API is the header itself. Find a function from [Pick APIs by task](#pick-apis-by-task) or [API index](docs/en/api-index.md#fn-index).

| Language | Call notes (all APIs) | Source |
|----------|----------------------|--------|
| **C** | [API index](docs/en/api-index.md); example [`examples/demo.c`](examples/demo.c) | `#include "iec61850/iec61850.h"` |
| **C++** | [`wrappers/cpp/README.en.md`](wrappers/cpp/README.en.md) | [`iec61850.hpp`](wrappers/cpp/iec61850.hpp) |
| **C#** | [`wrappers/csharp/README.en.md`](wrappers/csharp/README.en.md) | [`Program.cs`](wrappers/csharp/Program.cs), [`Client.cs`](wrappers/csharp/Client.cs), [`Server.cs`](wrappers/csharp/Server.cs) |
| **Go** | [`wrappers/go/README.en.md`](wrappers/go/README.en.md) | [`iec61850.go`](wrappers/go/iec61850.go), [`client.go`](wrappers/go/client.go), [`server.go`](wrappers/go/server.go) |
| **Java** | [`wrappers/java/README.en.md`](wrappers/java/README.en.md) | [`src/iec61850`](wrappers/java/src/iec61850) |

Shortest C path: `iec_model_create` → `iec_model_load_file` → `iec_model_find` → `iec_node_set_*`; server then `iec_server_create` / `listen` / `poll`; client `iec_client_create` / `connect` / `read_bool`. On failure, call `iec_strerror`.

---

## Out of scope

- Interoperability certificates with third-party stacks, and IEC 61850-10 laboratory programs. `ctest` covers this library against itself, checked against 7-2/8-1 semantics.
- Dual-network switchover policy, virtual-terminal CRC (not an 8-1 frame field).
- IEC 61850-8-2, IEC 60870-5-104, R-GOOSE/R-SMV, SNTP, NIC capture, SQLite, HTTP/JSON, generating C from SCD: other transports or demo glue, not this library.
- IEC 62351-3 MMS TLS is optional (Windows Schannel / optional OpenSSL). mbedtls is not bundled. Station GOOSE/SV multicast still does not use TLS. IEC 62351-4 ACSE certificates and IEC 62351-6 GOOSE/SV signatures and APDU encryption are optional; the caller supplies certificates and keys.
- Protection, inverters, governors, screens: vendor application code that calls this library.
