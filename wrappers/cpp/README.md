# C++ 调用全部公开接口

[语言 / Language](../../README.md) · **中文** | [English](README.en.md)

`#include "iec61850.hpp"` 后 **每一个** `iec_*` 都能调。`iec::Model` / `Server` / `Client` 覆盖装载、监听、关联和常用读写；未包到的接口仍用 `model.get()` / `server.get()` / `client.get()` 调 C。

参数见 [接口速查](../../docs/api-index.md)，枚举和结构体见 [类型](../../docs/types.md)。返回 0 成功，负数失败。ConfirmedError 与 DataAccessError 映射到 IEC_ERR_*，见类型文档里的错误码。

[返回主 README](../../README.zh-CN.md#各语言如何调用)

## 编译

头文件路径加 `wrappers/cpp` 和 `include`，链接 `libiec61850`。CMake 目标 `iec61850_demo_cpp`。

## 变量约定（下文示例共用）

```cpp
iec::Model model; iec::Server server(model); iec::Client client;
IecNode *n = model.find("DEMOLD0/GGIO1.Ind1.stVal");
uint8_t buf[4096], utc[8], frame[1500]; size_t nout = 0; int v = 0, cause = 0;
```

## 按通讯方式：全部接口调用

### 库信息、诊断日志、时间

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_set_log_hook` | 安装诊断日志挂钩；fn 为空则库不再上报 | `iec_set_log_hook(fn, NULL)` |
| `iec_set_log_level` | 设置库上报日志的最高级别，缺省 INFO | `iec_set_log_level(level)` |
| `iec_log_level` | 读当前日志级别 | `iec_log_level()` |
| `iec_log_level_name` | 把日志级别数值译成短名 | `iec_log_level_name(level)` |
| `iec_version` | 返回库版本静态字符串，不要释放 | `iec_version()` |
| `iec_comm_profiles` | 列出本库实现的 8-1 通讯剖面 | `iec_comm_profiles()` |
| `iec_fc_name` | 功能约束两字母名，如 ST | `iec_fc_name(fc)` |
| `iec_kind_name` | 数据种类短名，如 bool | `iec_kind_name(kind)` |
| `iec_strerror` | 把 IEC_ERR_* 译成短句 | `iec_strerror(err)` |
| `iec_comm_ready` | 上线自检：版本表、短名解析、关键能力位 | `iec_comm_ready()` |
| `iec_time_now` | 把当前 UTC 写入 8 字节缓冲 | `iec_time_now(utc)` |
| `iec_time_from_unix` | 由 Unix 秒和微秒组装 8 字节 UTC | `iec_time_from_unix(seconds, usec, not_sync, utc)` |
| `iec_time_to_unix` | 从 8 字节 UTC 取出 Unix 秒 | `iec_time_to_unix(utc)` |
| `iec_time_set_quality` | 写 UTC 第 8 字节时间品质（闰秒、故障、未同步、精度） | `iec_time_set_quality(utc, leap, fail, unsync, acc)` |
| `iec_time_accuracy` | 读 UTC 时间精度（低 5 位） | `iec_time_accuracy(utc)` |
| `iec_mono_ms` | 单调毫秒，用于超时和重传，会回绕 | `iec_mono_ms()` |

### 模型 / SCL

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_model_create` | 创建空模型，失败返回空 | `iec::Model model;  /* 构造即 create */`；或 `iec_model_create()` |
| `iec_model_destroy` | 释放模型以及它拥有的报告缓冲、日志和文件副本 | `/* 析构 */`；或 `iec_model_destroy(model.get())` |
| `iec_model_load_file` | 从 SCL 文件装入模型；只装第一个 IED 的第一个带 Server 的 AccessPoint | `model.loadFile(path)`；或 `iec_model_load_file(model.get(), path)` |
| `iec_model_load_memory` | 从内存中的 SCL 文本装入模型 | `model.loadMemory(xml, len)`；或 `iec_model_load_memory(model.get(), xml, len)` |
| `iec_model_load_file_ied` | 从 SCL 文件装入指定 IED 和 AccessPoint | `model.loadFileIed(path, ied, ap)` |
| `iec_model_load_memory_ied` | 从内存 SCL 装入指定 IED 和 AccessPoint | `model.loadMemoryIed(xml, len, ied, ap)` |
| `iec_scl_ied_names` | 列出 SCL 文本里全部 IED 名 | `iec_scl_ied_names(xml, len, buf, cap)` |
| `iec_scl_ap_names` | 列出某个 IED 的 AccessPoint 名 | `iec_scl_ap_names(xml, len, ied, buf, cap)` |
| `iec_scl_ied_names_file` | 从 SCL 文件列出 IED 名 | `iec_scl_ied_names_file(path, buf, cap)` |
| `iec_scl_ap_names_file` | 从 SCL 文件列出 AccessPoint 名 | `iec_scl_ap_names_file(path, ied, buf, cap)` |
| `iec_model_domain_count` | 逻辑设备个数（MMS 域名个数） | `model.domainCount()`；或 `iec_model_domain_count(model.get())` |
| `iec_model_domain_name` | 第 index 个 MMS 域名，从 0 起 | `model.domainName(i)`；或 `iec_model_domain_name(model.get(), index)` |
| `iec_model_ln_count` | 指定逻辑设备下的逻辑节点个数 | `model.lnCount(domain)`；或 `iec_model_ln_count(model.get(), domain)` |
| `iec_model_ln_at` | 第 index 个逻辑节点，从 0 起 | `model.lnAt(domain, i)`；或 `iec_model_ln_at(model.get(), domain, i)` |
| `iec_model_dataset_count` | 指定逻辑设备下的数据集个数。没开 GetDirectory 返回 0 | `model.datasetCount(domain)`；或 `iec_model_dataset_count(model.get(), domain)` |
| `iec_model_dataset_item` | 第 index 个数据集 MMS 名 LN$name | `model.datasetItem(domain, i, item, cap)` |
| `iec_model_dataset_member_count` | 数据集成员个数 | `model.datasetMemberCount(domain, item)` |
| `iec_model_dataset_member_at` | 第 index 个数据集成员节点 | `model.datasetMemberAt(domain, item, i)` |
| `iec_model_dataset_dynamic` | 非 0 表示 CreateDataSet 建的可删数据集 | `model.datasetDynamic(domain, item)` |
| `iec_model_dataset_create` | 装置侧 CreateDataSet | `model.datasetCreate(domain, item, members, nmem)` |
| `iec_model_dataset_delete` | 装置侧 DeleteDataSet | `model.datasetDelete(domain, item)` |
| `iec_model_dataset_modify` | 装置侧改预配置数据集的成员 | `model.datasetModify(domain, item, members, nmem)` |
| `iec_model_dataset_read` | 装置侧 GetDataSetValues | `model.datasetRead(domain, item, buf, cap, &n)` |
| `iec_model_dataset_write` | 装置侧 SetDataSetValues；Data 条数必须等于成员数 | `model.datasetWrite(domain, item, values, len)` |
| `iec_model_names` | 装置侧 GetNameList | `model.names(domain, name_class, buf, cap)` |
| `iec_model_server_dir` | 装置侧 GetServerDirectory | `model.serverDir(buf, cap)` |
| `iec_model_ln_dir` | 装置侧 GetLogicalDeviceDirectory | `model.lnDir(domain, buf, cap)` |
| `iec_model_ln_objects` | 装置侧 GetLogicalNodeDirectory | `model.lnObjects(domain, ln, acsi, buf, cap)` |
| `iec_model_data_dir` | 装置侧 GetDataDirectory | `model.dataDir(domain, item, buf, cap)` |
| `iec_model_data_def` | 装置侧 GetDataDefinition | `model.dataDef(domain, item, kind, cap)` |
| `iec_model_data_read` | 装置侧 GetDataValues | `model.dataRead(domain, item, buf, cap, &n)` |
| `iec_model_data_write` | 装置侧 SetDataValues | `model.dataWrite(domain, item, values, len)` |
| `iec_model_read_all` | 装置侧 GetAllDataValues | `model.readAll(domain, ln, buf, cap, &n)` |
| `iec_control_selected` | 读选择状态 | `model.controlSelected(ref, &sel, &owner)` |
| `iec_control_remain_ms` | 选择剩余毫秒 | `model.controlRemainMs(ref)` |
| `iec_control_timed` | TimeActivatedOperate 是否还在等 operTm | `model.controlTimed(ref, &pending)` |
| `iec_file_obtain` | 装置侧 ObtainFile | `model.fileObtain(source, dest)` |
| `iec_model_set_file_chunk` | 设置 FileRead 一块上限；0 恢复 4096 | `model.setFileChunk(n)` |
| `iec_model_file_chunk` | 当前 FileRead 块长 | `model.fileChunk()` |
| `iec_model_set_obtain_queue` | ObtainFile 忙时是否排队 | `model.setObtainQueue(on)` |
| `iec_model_obtain_queue` | ObtainFile 排队是否打开 | `model.obtainQueue()` |
| `iec_model_identify` | 装置侧 Identify | `model.identify(vendor, vcap, mdl, mcap, rev, rcap)` |
| `iec_model_status` | 装置侧 GetServerStatus | `model.status(&logical, &physical)` |
| `iec_model_set_status` | 装置侧改 GetServerStatus | `model.setStatus(logical, physical)` |
| `iec_goose_ref` | 装置侧 GetGoReference | `model.gooseRef(domain, gocb, 0, buf, cap)` |
| `iec_sv_ref` | 装置侧 GetMSVReference / GetUSVReference | `model.svRef(domain, svcb, 0, buf, cap)` |
| `iec_model_find` | 按 ref（domain/LN.DO.DA）查找节点 | `model.find(ref)`；或 `iec_model_find(model.get(), ref)` |
| `iec_model_lookup_mms` | 按 MMS 对象名 LN$FC$DO$DA 查找节点；FC 缓冲不够返回 IEC_ERR_ARG | `model.lookupMms(domain, item, &n, fc, sizeof(fc))` |
| `iec_model_ied_name` | 读 SCL 的 IED 名；未装模型时为空串 | `model.iedName()`；或 `iec_model_ied_name(model.get())` |
| `iec_model_ap_name` | 读 SCL 的 AccessPoint 名；未装模型时为空串 | `iec_model_ap_name(model.get())` |
| `iec_model_scl_edition` | 读 SCL schema 推断出的通讯版本档 | `model.sclEdition()`；或 `iec_model_scl_edition(model.get())` |
| `iec_model_edition` | 读当前生效的通讯版本档 | `model.edition()` |
| `iec_model_edition_name` | 读模型版本档短名 Ed1/Ed2/Ed2.1/Ed2.2 | `model.editionName()` |
| `iec_model_ld_beh` | 读逻辑设备 LLN0.Beh.stVal，缺省 on | `model.ldBeh(domain)` |
| `iec_model_ld_mod` | 读逻辑设备 LLN0.Mod.stVal | `model.ldMod(domain)` |
| `iec_model_ld_loc` | 读 LLN0.Loc.stVal：1 就地，0 远方 | `model.ldLoc(domain)` |
| `iec_model_ld_health` | 读 LLN0.Health.stVal | `model.ldHealth(domain)` |
| `iec_model_edition_has` | 当前模型版本档是否具备 feat | `model.editionHas(IEC_FEAT_GOOSE_FIXED)` |
| `iec_goose_set_fixed` | GOOSE INTEGER 定长：>0 强制 4 字节，0 压缩，<0 跟随版本 | `model.gooseSetFixed(0, -1)` |
| `iec_sv_set_fixed` | SV INTEGER 定长，含义同 iec_goose_set_fixed | `model.svSetFixed(0, -1)` |
| `iec_model_set_edition_name` | 用短名覆盖模型通讯行为 | `model.setEditionName("Ed2.1")` |
| `iec_edition_name` | 把 IEC_EDITION_* 数值译成短名 Ed1/Ed2/Ed2.1/Ed2.2 | `iec_edition_name(IEC_EDITION_2_1)` → `"Ed2.1"` |
| `iec_edition_from_name` | 把短名解析成 IEC_EDITION_* 数值 | `iec_edition_from_name("2007B4")` 或 `"latest"` |
| `iec_edition_latest` | 返回本库最新通讯档（Ed2.2） | `iec_edition_latest()` → `IEC_EDITION_2_2` |
| `iec_edition_backward_ok` | 本库是否允许向后兼容（恒为 0） | `iec_edition_backward_ok()` → `0` |
| `iec_edition_mms_superset` | 判断高版本 MMS 是否覆盖低版本 | `iec_edition_mms_superset(IEC_EDITION_2_2, IEC_EDITION_2)` |
| `iec_edition_wire_compat` | 判断两档报文是否可互通 | `iec_edition_wire_compat(IEC_EDITION_2_1, IEC_EDITION_2_2)` |
| `iec_edition_has` | 判断指定版本档是否具备某能力位 | `iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SIM)` |
| `iec_edition_features` | 列出指定版本档的能力位集合 | `iec_edition_features(IEC_EDITION_2_1)` |
| `iec_model_sim_active` | Ed2 仿真是否真正生效；Ed1 恒为 0 | `iec_model_sim_active(model.get())` |
| `iec_report_set_resv_excl` | Ed2 组态独占预留；exclusive 非 0 时 ResvTms 为 -1，主站不能改组态 | `iec_report_set_resv_excl(model.get(), i, 1)` |
| `iec_watch_refresh` | 按 SCL 的 GoCBRef/SvCBRef 刷新订阅监视节点 | `iec_watch_refresh(model.get())` |
| `iec_model_scl_version` | 读 Header 文档版本，不是 SCL schema | `model.sclVersion()`；或 `iec_model_scl_version(model.get())` |
| `iec_model_scl_revision` | 读 Header 文档修订 | `iec_model_scl_revision(model.get())` |
| `iec_model_set_identify` | 设置 MMS Identify 的厂商、型号、修订；三串最长 255，超长失败不截断 | `iec_model_set_identify(model.get(), vendor, mdl, revision)` |
| `iec_model_set_data_hook` | 数据变化时回调；fn 为空表示取消 | `model.setDataHook(fn, user)`；或 `iec_model_set_data_hook(model.get(), fn, NULL)` |
| `iec_model_set_sim` | 打开或关闭 GOOSE/SV 仿真位 | `iec_model_set_sim(model.get(), enable)` |
| `iec_model_sim` | 读当前仿真开关（未考虑版本是否允许） | `iec_model_sim(model.get())` |

### 数据节点

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_node_name` | 读节点短名 | `iec_node_name(n)` |
| `iec_node_kind` | 读节点数据种类 | `iec_node_kind(n)` |
| `iec_node_bit_len` | 读叶子宽度：整数 SCL 位数，FLOAT64 为 64，位串为位数 | `iec_node_bit_len(n)` |
| `iec_node_vis_max` | 读可见字符串/Unicode 最大字节数 | `iec_node_vis_max(n)` |
| `iec_node_octet_max` | 读八位组最大字节数（Octet64 为 64） | `iec_node_octet_max(n)` |
| `iec_node_fc` | 读节点功能约束两字母 | `iec_node_fc(n)` |
| `iec_node_child` | 取第一个子节点 | `iec_node_child(n)` |
| `iec_node_child_count` | 读直接子节点个数 | `iec_node_child_count(n)` |
| `iec_node_child_at` | 取第 index 个直接子节点，从 0 起 | `iec_node_child_at(n, index)` |
| `iec_node_child_named` | 按短名找直接子节点 | `iec_node_child_named(n, name)` |
| `iec_node_next` | 取下一兄弟节点 | `iec_node_next(n)` |
| `iec_node_parent` | 取父节点 | `iec_node_parent(n)` |
| `iec_node_obj_ref` | 拼出 domain/LN.DO.DA，与 iec_model_find 互逆 | `iec_node_obj_ref(n, ref, sizeof(ref))` |
| `iec_node_mms_item` | 拼出 LN$FC$DO$DA，给 MMS 对象名 | `iec_node_mms_item(n, item, sizeof(item))` |
| `iec_node_set_bool` | 写布尔叶子 | `iec_node_set_bool(n, value)` |
| `iec_node_get_bool` | 读布尔叶子 | `iec_node_get_bool(n, value)` |
| `iec_node_set_int` | 写有符号整数叶子 | `iec_node_set_int(n, value)` |
| `iec_node_get_int` | 读有符号整数叶子 | `iec_node_get_int(n, value)` |
| `iec_node_set_int128` | 写 INT128 叶子；be 为 16 字节大端补码 | `iec_node_set_int128(n, be)` |
| `iec_node_get_int128` | 读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE | `iec_node_get_int128(n, be)` |
| `iec_node_set_uint` | 写无符号整数叶子；定值写进当前激活组 | `iec_node_set_uint(n, value)` |
| `iec_node_get_uint` | 读无符号整数叶子 | `iec_node_get_uint(n, value)` |
| `iec_node_set_uint128` | 写 INT128U 叶子；be 为 16 字节无符号大端 | `iec_node_set_uint128(n, be)` |
| `iec_node_get_uint128` | 读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE | `iec_node_get_uint128(n, be)` |
| `iec_node_set_float` | 写浮点叶子 | `iec_node_set_float(n, value)` |
| `iec_node_get_float` | 读浮点叶子 | `iec_node_get_float(n, value)` |
| `iec_node_set_double` | 写 FLOAT64 叶子；非 64 位时按 float 存 | `iec_node_set_double(n, value)` |
| `iec_node_get_double` | 读 FLOAT64 叶子 | `iec_node_get_double(n, value)` |
| `iec_node_set_bitstr` | 写位串叶子；bit 0 是第一个发出去的位 | `iec_node_set_bitstr(n, bits, bit_len)` |
| `iec_node_get_bitstr` | 读位串叶子 | `iec_node_get_bitstr(n, bits, bit_len)` |
| `iec_node_set_bitstr_bytes` | 写任意长度位串；bit0 在第一字节最高位 | `iec_node_set_bitstr_bytes(n, bytes, bit_len)` |
| `iec_node_get_bitstr_bytes` | 读任意长度位串到字节缓冲 | `iec_node_get_bitstr_bytes(n, dst, cap, &bit_len)` |
| `iec_node_set_vis` | 写可见字符串叶子（只保存指针，调用方保证寿命） | `iec_node_set_vis(n, text)` |
| `iec_node_vis` | 读可见字符串叶子 | `iec_node_vis(n)` |
| `iec_node_set_utf8` | 写 Unicode255 叶子 | `iec_node_set_utf8(n, text)` |
| `iec_node_get_utf8` | 读 Unicode255 叶子 | `iec_node_get_utf8(n, dst, cap)` |
| `iec_node_set_btime` | 写 EntryTime BinaryTime | `iec_node_set_btime(n, btime)` |
| `iec_node_get_btime` | 读 EntryTime BinaryTime | `iec_node_get_btime(n, btime)` |
| `iec_node_set_octet` | 写八位组叶子（OctetN、orIdent、Owner） | `iec_node_set_octet(n, data, n)` |
| `iec_node_get_octet` | 读八位组叶子 | `iec_node_get_octet(n, dst, cap, &out_n)` |
| `iec_node_set_utc` | 写 UTC 时间叶子（8 字节） | `iec_node_set_utc(n, utc)` |
| `iec_node_get_utc` | 读 UTC 时间叶子到 8 字节缓冲 | `iec_node_get_utc(n, utc)` |
| `iec_node_set_quality` | 写 13 位品质，并同步同级名为 q 的位串 | `iec_node_set_quality(n, quality)` |
| `iec_node_get_quality` | 读 13 位品质 | `iec_node_get_quality(n, quality)` |
| `iec_node_set_qbit` | 置或清品质位；on 非 0 置位，0 清位 | `iec_node_set_qbit(n, mask, on)` |
| `iec_node_substitute_bool` | 用布尔值取代叶子；enabled 非 0 时 get 返回取代值 | `iec_node_substitute_bool(n, enabled, value, quality)` |
| `iec_node_substitute_int` | 用整数取代叶子 | `iec_node_substitute_int(n, enabled, value, quality)` |
| `iec_node_substitute_float` | 用浮点取代叶子 | `iec_node_substitute_float(n, enabled, value, quality)` |
| `iec_node_substitute_vis` | 用可见字符串取代叶子 | `iec_node_substitute_vis(n, enabled, text, quality)` |
| `iec_node_substitute_uint` | 用无符号整数取代叶子 | `iec_node_substitute_uint(n, enabled, value, quality)` |
| `iec_node_substitute_utc` | 用 Timestamp/EntryTime 取代时间叶子 | `iec_node_substitute_utc(n, enabled, utc, quality)` |
| `iec_node_substitute_int64` | 用 INT64 取代整数叶子 | `iec_node_substitute_int64(n, enabled, value, quality)` |
| `iec_node_substitute_int128` | 用 INT128 取代整数叶子 | `iec_node_substitute_int128(n, enabled, be, quality)` |
| `iec_node_substitute_uint64` | 用 INT64U 取代无符号叶子 | `iec_node_substitute_uint64(n, enabled, value, quality)` |
| `iec_node_substitute_uint128` | 用 INT128U 取代无符号叶子 | `iec_node_substitute_uint128(n, enabled, be, quality)` |
| `iec_node_substitute_double` | 用 FLOAT64 取代浮点叶子 | `iec_node_substitute_double(n, enabled, value, quality)` |
| `iec_node_substitute_octet` | 用八位组取代 OctetN 叶子 | `iec_node_substitute_octet(n, enabled, data, n, quality)` |
| `iec_node_substitute_bitstr` | 用位串取代 Dbpos/Check 叶子 | `iec_node_substitute_bitstr(n, enabled, bits, bit_len, quality)` |
| `iec_node_substitute_bitstr_bytes` | 用任意长度位串取代叶子 | `iec_node_substitute_bitstr_bytes(n, enabled, bytes, bit_len, quality)` |
| `iec_node_substitute_utf8` | 用 Unicode 取代 UTF-8 叶子 | `iec_node_substitute_utf8(n, enabled, text, quality)` |
| `iec_node_transient` | 节点或其数据对象是否标了 SCL transient | `iec_node_transient(n)` |

### 控制与定值组（装置侧）

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_control_set_handler` | 安装控制挂钩；真正 Operate 时回调 fn | `iec_control_set_handler(model.get(), fn, NULL)` |
| `iec_control_select` | Select：按 client_id 选择控制对象；有 stSeld 时置真 | `iec_control_select(model.get(), ref, client_id, test, add_cause)` |
| `iec_control_operate` | Operate：执行控制命令并改过程状态 | `iec_control_operate(model.get(), ref, &cmd, add_cause)` |
| `iec_control_cancel` | Cancel：解除该 client_id 的选择 | `iec_control_cancel(model.get(), ref, client_id, add_cause)` |
| `iec_control_cancel_cmd` | 带完整控制参数的 Cancel | `iec_control_cancel_cmd(model.get(), ref, &cmd, add_cause)` |
| `iec_control_tick` | 清过期选择；now_ms 是单调毫秒 | `iec_control_tick(model.get(), now_ms)` |
| `iec_trk_last` | 读出最近一次服务跟踪；没有记过时 service 为 IEC_TRK_NONE | `iec_trk_last(model.get(), &trk)` |
| `iec_sg_select_active` | 切换激活定值组，sg 从 1 起 | `iec_sg_select_active(model.get(), sg)` |
| `iec_sg_select_edit` | 选择编辑定值组，sg 从 1 起 | `iec_sg_select_edit(model.get(), sg)` |
| `iec_sg_set_bool` | 把布尔定值写入当前编辑组 | `iec_sg_set_bool(model.get(), ref, value)` |
| `iec_sg_set_int` | 把整数定值写入当前编辑组 | `iec_sg_set_int(model.get(), ref, value)` |
| `iec_sg_set_float` | 把浮点定值写入当前编辑组 | `iec_sg_set_float(model.get(), ref, value)` |
| `iec_sg_set_vis` | 把可见字符串定值写入当前编辑组 | `iec_sg_set_vis(model.get(), ref, text)` |
| `iec_sg_set_uint` | 把无符号整数定值写入当前编辑组 | `iec_sg_set_uint(model.get(), ref, value)` |
| `iec_sg_set_int64` | 把 INT64 定值写入当前编辑组 | `iec_sg_set_int64(model.get(), ref, value)` |
| `iec_sg_set_uint64` | 把 INT64U 定值写入当前编辑组 | `iec_sg_set_uint64(model.get(), ref, value)` |
| `iec_sg_set_double` | 把 FLOAT64 定值写入当前编辑组 | `iec_sg_set_double(model.get(), ref, value)` |
| `iec_sg_set_utf8` | 把 Unicode 定值写入当前编辑组 | `iec_sg_set_utf8(model.get(), ref, text)` |
| `iec_sg_set_utc` | 把 Timestamp/EntryTime 定值写入当前编辑组 | `iec_sg_set_utc(model.get(), ref, utc)` |
| `iec_sg_set_octet` | 把八位组定值写入当前编辑组 | `iec_sg_set_octet(model.get(), ref, data, n)` |
| `iec_sg_set_int128` | 把 INT128 定值写入当前编辑组 | `iec_sg_set_int128(model.get(), ref, be)` |
| `iec_sg_set_uint128` | 把 INT128U 定值写入当前编辑组 | `iec_sg_set_uint128(model.get(), ref, be)` |
| `iec_sg_set_bitstr` | 把位串定值写入当前编辑组 | `iec_sg_set_bitstr(model.get(), ref, bits, bit_len)` |
| `iec_sg_set_bitstr_bytes` | 把任意长度位串定值写入当前编辑组 | `iec_sg_set_bitstr_bytes(model.get(), ref, bytes, bit_len)` |
| `iec_sg_confirm` | 确认编辑组，随后切换激活组才读到新值 | `iec_sg_confirm(model.get())` |
| `iec_sg_get_bool` | 读当前激活组的布尔定值 | `iec_sg_get_bool(model.get(), ref, value)` |
| `iec_sg_get_int` | 读当前激活组的整数定值 | `iec_sg_get_int(model.get(), ref, value)` |
| `iec_sg_get_float` | 读当前激活组的浮点定值 | `iec_sg_get_float(model.get(), ref, value)` |
| `iec_sg_get_vis` | 读当前激活组的可见字符串定值；缓冲不够返回 IEC_ERR_ARG | `iec_sg_get_vis(model.get(), ref, buf, sizeof(buf))` |
| `iec_sg_get_uint` | 读当前激活组的无符号整数定值 | `iec_sg_get_uint(model.get(), ref, value)` |
| `iec_sg_get_int64` | 读当前激活组的 INT64 定值 | `iec_sg_get_int64(model.get(), ref, value)` |
| `iec_sg_get_uint64` | 读当前激活组的 INT64U 定值 | `iec_sg_get_uint64(model.get(), ref, value)` |
| `iec_sg_get_double` | 读当前激活组的 FLOAT64 定值 | `iec_sg_get_double(model.get(), ref, value)` |
| `iec_sg_get_utf8` | 读当前激活组的 Unicode 定值 | `iec_sg_get_utf8(model.get(), ref, buf, sizeof(buf))` |
| `iec_sg_get_utc` | 读当前激活组的 Timestamp/EntryTime 定值 | `iec_sg_get_utc(model.get(), ref, utc)` |
| `iec_sg_get_octet` | 读当前激活组的八位组定值 | `iec_sg_get_octet(model.get(), ref, dst, cap, &n)` |
| `iec_sg_get_int128` | 读当前激活组的 INT128 定值 | `iec_sg_get_int128(model.get(), ref, be)` |
| `iec_sg_get_uint128` | 读当前激活组的 INT128U 定值 | `iec_sg_get_uint128(model.get(), ref, be)` |
| `iec_sg_get_bitstr` | 读当前激活组的位串定值 | `iec_sg_get_bitstr(model.get(), ref, &bits, &bit_len)` |
| `iec_sg_get_bitstr_bytes` | 读当前激活组的任意长度位串定值 | `iec_sg_get_bitstr_bytes(model.get(), ref, dst, cap, &bit_len)` |
| `iec_sg_active` | 读当前激活定值组号 | `iec_sg_active(model.get())` |
| `iec_sg_edit` | 读当前编辑定值组号；0 表示没有编辑组 | `iec_sg_edit(model.get())` |
| `iec_sg_count` | 读定值组个数 NumOfSG | `iec_sg_count(model.get())` |
| `iec_sg_last_act` | 读最近一次切换激活组的时刻 LActTm | `iec_sg_last_act(model.get(), utc)` |
| `iec_sg_reserve` | Ed2.1 预留 SGCB，seconds 为秒数，<=0 释放 | `iec_sg_reserve(model.get(), seconds, client_id)` |
| `iec_sg_resv_tms` | 读 SGCB.ResvTms 剩余秒 | `iec_sg_resv_tms(model.get())` |
| `iec_sg_resv_owner` | 读预留 SGCB 的客户端编号；未预留为 0 | `iec_sg_resv_owner(model.get())` |
| `iec_sgcb_info` | 装置侧读定值组控制块当前各属性 | `model.sgcbInfo(&info)` |

### 报告（装置侧）

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_report_count` | 模型里报告控制块实例个数 | `iec_report_count(model.get())` |
| `iec_report_id` | 第 index 个报告实例的标识字符串 | `iec_report_id(model.get(), index)` |
| `iec_report_item` | 第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name | `model.reportItem(i, item, cap)` |
| `iec_report_datset` | 第 index 个报告实例的 DatSet（SCL datSet 名） | `model.reportDatset(i)` |
| `iec_report_conf_rev` | 第 index 个报告实例的 ConfRev。没开 GetCBValues 返回 0 | `model.reportConfRev(i)` |
| `iec_report_buffered` | 该实例是否缓冲报告（缓冲为 1，非缓冲为 0） | `iec_report_buffered(model.get(), index)` |
| `iec_report_enable` | 使能或禁止该报告实例，并记下 client_id | `iec_report_enable(model.get(), index, enabled, client_id)` |
| `iec_report_enabled` | 第 index 个报告实例是否已使能 | `model.reportEnabled(i)` |
| `iec_report_info` | 装置侧读第 index 个报告实例当前各属性 | `model.reportInfo(i, &info)` |
| `iec_report_set_optflds` | 装置侧写报告可选字段；已使能时失败 | `model.reportSetOptflds(i, bits)` |
| `iec_report_set_trgops` | 装置侧写报告触发条件；已使能时失败 | `model.reportSetTrgops(i, bits)` |
| `iec_report_set_buftm` | 装置侧写报告缓冲等待时间；已使能时失败 | `model.reportSetBuftm(i, ms)` |
| `iec_report_set_intgpd` | 装置侧写报告完整性周期；已使能时失败 | `model.reportSetIntgpd(i, ms)` |
| `iec_report_set_rptid` | 装置侧写报告标识；已使能时失败 | `model.reportSetRptid(i, rptid)` |
| `iec_report_set_datset` | 装置侧改报告数据集；已使能时失败 | `model.reportSetDatset(i, datset)` |
| `iec_report_reserve` | 装置侧预留报告实例 | `model.reportReserve(i, resv_tms, client_id)` |
| `iec_report_reserved` | 读报告预留 | `model.reportReserved(i, &resv_tms)` |
| `iec_report_set_segment_max` | 设置一条分段报告的内容上限字节数，0 用缺省 900 | `iec_report_set_segment_max(model.get(), index, max_bytes)` |
| `iec_report_gi` | 对该报告实例发总召唤 | `iec_report_gi(model.get(), index)` |
| `iec_report_buffered_count` | 该实例缓冲里尚未取出的报告条数 | `iec_report_buffered_count(model.get(), index)` |
| `iec_report_tick` | 关掉报告缓冲等待窗口，并按完整性周期发出全数据报告 | `iec_report_tick(model.get(), now_ms)` |
| `iec_report_encode` | 取出一条报告编码到调用方缓冲区 | `iec_report_encode(model.get(), index, buf, sizeof(buf), &n)` |
| `iec_report_encode_mms` | 取出一条报告并套进 MMS 信息报告（变量表名 RPT） | `iec_report_encode_mms(model.get(), index, buf, sizeof(buf), &n)` |
| `iec_report_head_entry` | 把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告 | `iec_report_head_entry(model.get(), index, id)` |
| `iec_report_sync` | 丢掉条目标识不大于 id 的已缓存报告 | `iec_report_sync(model.get(), index, id)` |
| `iec_report_purge` | 清空这个报告实例的缓冲 | `iec_report_purge(model.get(), index)` |
| `iec_report_inclusion` | 解开报告全部包含位 | `iec_report_inclusion(pdu, len, bits, cap, &nbits)` |
| `iec_report_reason` | 解开报告全部成员触发原因 | `iec_report_reason(pdu, len, reason, cap, &nmem)` |
| `iec_report_reasm` | 把分段报告拼进调用方缓冲 | `iec_report_reasm(&acc, data, cap, &n, pdu, len)` |
| `iec_report_parse` | 解开收到的报告报文，取出报告标识、可选字段和成员数据 | `iec_report_parse(pdu, len, &info, buf, sizeof(buf), &n)`；`info.sub_sq` / `info.more_seg` 为分段 |

### GOOSE

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_goose_set_hook` | 安装 GOOSE 发帧挂钩；钩子收到完整以太网帧（0x88B8） | `iec_goose_set_hook(model.get(), fn, NULL)` |
| `iec_goose_count` | 模型里 GOOSE 控制块个数 | `iec_goose_count(model.get())` |
| `iec_goose_id` | 第 index 个 GoCB 的 GoID | `model.gooseId(i)`；或 `iec_goose_id(model.get(), i)` |
| `iec_goose_item` | 第 index 个 GoCB 的 MMS 名 LN$GO$name | `model.gooseItem(i, item, cap)` |
| `iec_goose_datset` | 第 index 个 GoCB 的 DatSet（SCL datSet 名） | `model.gooseDatset(i)` |
| `iec_goose_conf_rev` | 第 index 个 GoCB 的 ConfRev | `model.gooseConfRev(i)` |
| `iec_goose_tick` | 按心跳间隔推进 GOOSE 重传；成员为空或编码失败本帧不发出 | `iec_goose_tick(model.get(), now_ms)` |
| `iec_goose_enable` | 装置侧打开或关闭 GOOSE 发布 | `iec_goose_enable(model.get(), index, enabled)` |
| `iec_goose_enabled` | 第 index 个 GoCB 是否正在发布 | `model.gooseEnabled(i)` |
| `iec_goose_st_num` | 第 index 个 GoCB 当前 stNum | `model.gooseStNum(i)` |
| `iec_goose_sq_num` | 第 index 个 GoCB 当前 sqNum | `model.gooseSqNum(i)` |
| `iec_goose_info` | 装置侧读第 index 个 GoCB 当前各属性 | `model.gooseInfo(i, &info)` |
| `iec_goose_set_min_ms` | 装置侧写 GOOSE 最短重传间隔；正在发布时失败 | `model.gooseSetMinMs(i, ms)` |
| `iec_goose_set_max_ms` | 装置侧写 GOOSE 心跳间隔；正在发布时失败 | `model.gooseSetMaxMs(i, ms)` |
| `iec_goose_set_id` | 装置侧写 GoID；正在发布时失败 | `model.gooseSetId(i, goid)` |
| `iec_goose_set_datset` | 装置侧改 GOOSE 数据集；正在发布时失败 | `model.gooseSetDatset(i, datset)` |
| `iec_goose_set_sec` | 设置 GOOSE 62351-6 密钥；AES-GCM 同时加密 APDU；alg 为 0 关闭 | `iec_goose_set_sec(model.get(), alg, key, key_n, key_id)` |
| `iec_goose_decode` | 解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员 | `iec_goose_decode(frame, len, goid, goid_cap, st_num, sq_num, bool_value, has_bool)` |
| `iec_goose_alldata` | 取出 GOOSE 帧里全部数据成员 | `iec_goose_alldata(frame, len, buf, sizeof(buf), &n)` |
| `iec_goose_apply` | 按 goID 把 GOOSE allData 写入模型数据集和 ExtRef | `iec_goose_apply(model.get(), frame, len)` |
| `iec_goose_live` | 订阅侧：该 GoCB 最近一帧是否仍在 timeAllowedtoLive 内 | `model.gooseLive(index)`；或 `iec_goose_live(model.get(), index)` |
| `iec_goose_phyaddr` | 读 GoCB.DstAddress（PHYCOMADDR） | `model.goosePhyaddr(index, mac, &prio, &vlan, &appid)` |
| `iec_goose_set_phyaddr` | 写 GoCB.DstAddress；APPID 只能 0000–3FFF；正在发布时失败 | `model.gooseSetPhyaddr(index, mac, prio, vlan, appid)` |

### 采样值

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_sv_alldata` | 取出采样值帧里的采样数据块 | `iec_sv_alldata(frame, len, buf, sizeof(buf), &n)` |
| `iec_sv_set_hook` | 安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA） | `iec_sv_set_hook(model.get(), fn, NULL)` |
| `iec_sv_count` | 模型里采样值控制块个数 | `iec_sv_count(model.get())` |
| `iec_sv_id` | 第 index 个 SvCB 的 svID | `model.svId(i)`；或 `iec_sv_id(model.get(), i)` |
| `iec_sv_item` | 第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name | `model.svItem(i, item, cap)` |
| `iec_sv_datset` | 第 index 个 SvCB 的 DatSet（SCL datSet 名） | `model.svDatset(i)` |
| `iec_sv_conf_rev` | 第 index 个 SvCB 的 ConfRev | `model.svConfRev(i)` |
| `iec_sv_set_92le` | 打开或关闭 9-2LE 整数通道打包 | `iec_sv_set_92le(model.get(), index, enable)` |
| `iec_sv_92le_pack` | 把电流电压和品质打成 9-2LE 采样块 | `iec_sv_92le_pack(amp, q, nch, buf, sizeof(buf), &n)` |
| `iec_sv_92le_get` | 从 9-2LE 采样块取出第 ch 通道的幅值和品质 | `iec_sv_92le_get(sample, n, ch, amp, q)` |
| `iec_sv_publish` | 发布该 SvCB 当前采样队列为一帧以太网；成员为空或打包失败返回错误 | `iec_sv_publish(model.get(), index)` |
| `iec_sv_set_sec` | 设置采样值 62351-6 密钥；AES-GCM 同时加密 APDU；参数与 iec_goose_set_sec 相同 | `iec_sv_set_sec(model.get(), alg, key, key_n, key_id)` |
| `iec_sv_enable` | 装置侧打开或关闭采样值发布 | `iec_sv_enable(model.get(), index, enabled)` |
| `iec_sv_enabled` | 第 index 个 SvCB 是否正在发布 | `model.svEnabled(i)` |
| `iec_sv_smp_cnt` | 第 index 个 SvCB 当前 smpCnt | `model.svSmpCnt(i)` |
| `iec_sv_smp_rate` | 第 index 个 SvCB 的 SmpRate | `model.svSmpRate(i)` |
| `iec_sv_smp_mod` | 第 index 个 SvCB 的 SmpMod（Ed1 返回 0） | `model.svSmpMod(i)` |
| `iec_sv_noasdu` | 第 index 个 SvCB 的 noASDU | `model.svNoasdu(i)` |
| `iec_sv_info` | 装置侧读第 index 个 SvCB 当前各属性 | `model.svInfo(i, &info)` |
| `iec_sv_set_smp_rate` | 装置侧写采样率；正在发布时失败 | `model.svSetSmpRate(i, rate)` |
| `iec_sv_set_id` | 装置侧写 svID；正在发布时失败 | `model.svSetId(i, svid)` |
| `iec_sv_set_smp_mod` | 装置侧写采样模式；Ed1 或正在发布时失败 | `model.svSetSmpMod(i, mod)` |
| `iec_sv_set_smp_synch` | 装置侧写采样同步标识；正在发布时失败 | `model.svSetSmpSynch(i, synch)` |
| `iec_sv_set_datset` | 装置侧改采样值数据集；正在发布时失败 | `model.svSetDatset(i, datset)` |
| `iec_sv_reserve` | 装置侧预留单播采样值；MSVCB 失败 | `model.svReserve(i, on, client_id)` |
| `iec_sv_reserved` | 读单播采样值预留 | `model.svReserved(i, &on)` |
| `iec_sv_decode` | 解开采样值以太网帧：采样标识、采样计数、采样内容 | `iec_sv_decode(frame, len, svid, svid_cap, smp_cnt, sample, sample_len)` |
| `iec_sv_decode_n` | 解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate 等） | `iec_sv_decode_n(frame, len, asdu, max, &n)` |
| `iec_sv_set_noasdu` | 设置一帧发布的 ASDU 个数 noASDU，夹在 1～255 | `iec_sv_set_noasdu(model.get(), index, n)` |
| `iec_sv_set_opt` | 设置 9-2 ASDU 可选字段位（IEC_SVOPT_*） | `iec_sv_set_opt(model.get(), index, IEC_SVOPT_DEFAULT)` |
| `iec_sv_set_gmid` | Ed2.1 起写入 ASDU 的 gmIdentity；空指针去掉该字段 | `model.svSetGmid(index, gm)`；或 `iec_sv_set_gmid(model.get(), index, gm)` |
| `iec_sv_gmid` | 读出当前 SvCB 的 gmIdentity | `model.svGmid(index, gm)`；或 `iec_sv_gmid(model.get(), index, gm)` |
| `iec_sv_capture` | 把当前数据集打进采样队列；noASDU>1 时先多次 capture 再 publish | `iec_sv_capture(model.get(), index)` |
| `iec_sv_set_qinq` | 给采样值加外层 VLAN（QinQ）；outer 为 0 表示只打一层 | `iec_sv_set_qinq(model.get(), index, outer)` |
| `iec_goose_set_qinq` | 给 GOOSE 加外层 VLAN（QinQ）；outer 为 0 表示只打一层 | `iec_goose_set_qinq(model.get(), index, outer)` |
| `iec_sv_apply` | 按 svID/APPID/confRev 把采样值写入匹配的 SvCB 数据集 | `model.svApply(frame, len)`；或 `iec_sv_apply(model.get(), frame, len)` |
| `iec_sv_live` | 订阅侧：该 SvCB 最近一帧是否未超时（缺省 1 秒） | `model.svLive(index)`；或 `iec_sv_live(model.get(), index)` |
| `iec_sv_phyaddr` | 读 SvCB.DstAddress（PHYCOMADDR） | `model.svPhyaddr(index, mac, &prio, &vlan, &appid)` |
| `iec_sv_set_phyaddr` | 写 SvCB.DstAddress；APPID 只能 4000–7FFF；正在发布时失败 | `model.svSetPhyaddr(index, mac, prio, vlan, appid)` |

### 以太网组帧

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_eth_apdu` | 从以太网帧取出 APDU | `iec_eth_apdu(frame, sizeof(buf), dst[6], src[6], vlan, prio, vlan_id, etype, appid, apdu, apdu_len, sim)` |
| `iec_eth_apdu_qinq` | 同上，vlan_outer 非 0 时先打外层 802.1Q 再打内层（QinQ）。 int vlan, uint8_t prio, uint16_t vlan_id, uint16_t vlan_outer, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim); | `iec_eth_apdu_qinq(frame, sizeof(buf), dst[6], src[6], vlan, prio, vlan_id, vlan_outer, etype, appid, apdu, apdu_len, sim)` |
| `iec_eth_find` | 按网卡名或索引打开以太网口 | `iec_eth_find(frame, len, etype, off)` |
| `iec_eth_apdu_body` | 从以太网帧取出 APDU 正文（去掉 9-2 头） | `iec_eth_apdu_body(frame, len, etype, apdu, apdu_n)` |
| `iec_eth_92hdr` | 组 9-2 以太网头 | `iec_eth_92hdr(frame, len, etype, appid, sim)` |
| `iec_eth_vlans` | 列出本机 VLAN 口 | `iec_eth_vlans(frame, len, &outer, &inner, &prio)` |
| `iec_eth_tci` | 组或解析 VLAN TCI | `iec_eth_tci(frame, len, &outer, &inner)` |
| `iec_eth_macs` | 列出本机以太网口 MAC | `iec_eth_macs(frame, len, dst[6], src[6])` |
| `iec_parse_mac` | 把 MAC 文本解析成 6 字节 | `iec_parse_mac(s, mac[6])` |
| `iec_parse_appid` | 把 APPID 文本解析成 16 位整数 | `iec_parse_appid(s, &appid)` |

### 进程内日志与文件

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_lcb_count` | 模型里日志控制块个数 | `model.lcbCount()`；或 `iec_lcb_count(model.get())` |
| `iec_lcb_id` | 第 index 个 LCB 的 LogRef（SCL logName） | `model.lcbId(i)` |
| `iec_lcb_item` | 第 index 个 LCB 的 MMS 名 LN$LG$name | `model.lcbItem(i, item, cap)` |
| `iec_lcb_datset` | 第 index 个 LCB 的 DatSet（SCL datSet 名） | `model.lcbDatset(i)` |
| `iec_lcb_enabled` | 第 index 个 LCB 是否记日志 | `model.lcbEnabled(i)` |
| `iec_lcb_enable` | 装置侧打开或关闭日志记录 | `model.lcbEnable(i, enabled)` |
| `iec_lcb_info` | 装置侧读第 index 个 LCB 当前各属性 | `model.lcbInfo(i, &info)` |
| `iec_lcb_set_trgops` | 装置侧写日志触发条件；正在记日志时失败 | `model.lcbSetTrgops(i, bits)` |
| `iec_lcb_set_intgpd` | 装置侧写日志完整性周期；正在记日志时失败 | `model.lcbSetIntgpd(i, ms)` |
| `iec_lcb_set_buftm` | 装置侧写日志缓冲等待时间；正在记日志时失败；大于 0 时到点才写出 | `model.lcbSetBuftm(i, ms)` |
| `iec_lcb_set_datset` | 装置侧改日志数据集；正在记日志时失败 | `model.lcbSetDatset(i, datset)` |
| `iec_lcb_set_logref` | 装置侧写日志引用；正在记日志时失败 | `model.lcbSetLogref(i, logref)` |
| `iec_lcb_set_optflds` | 装置侧写日志可选字段；正在记日志时失败 | `model.lcbSetOptflds(i, bits)` |
| `iec_log_write` | 向指定进程内日志追加一条文本；时间是 Unix 秒 | `iec_log_write(model.get(), name, text)` |
| `iec_log_count` | 读指定进程内日志当前条数 | `iec_log_count(model.get(), name)` |
| `iec_log_status` | 装置侧 Journal 状态 | `model.logStatus(name, &entries)` |
| `iec_file_add` | 向模型加入一份进程内文件副本 | `iec_file_add(model.get(), name, data, len)` |
| `iec_file_get` | 按文件名取出进程内文件内容和长度 | `iec_file_get(model.get(), name, data, len)` |
| `iec_file_delete` | 删除模型里的进程内文件 | `iec_file_delete(model.get(), name)` |
| `iec_file_rename` | 给进程内文件改名（from 旧名，to 新名） | `iec_file_rename(model.get(), from, to)` |
| `iec_log_read` | 装置侧读全部日志注解 | `model.logRead(name, buf, cap)` |
| `iec_log_after` | 装置侧 QueryLogAfter | `model.logAfter(name, entry, n, buf, cap)` |
| `iec_log_by_time` | 装置侧 QueryLogByTime；起止是 Unix 秒 | `model.logByTime(name, start_ms, stop_ms, buf, cap)` |
| `iec_log_clear` | 装置侧 initializeJournal | `model.logClear(name)` |
| `iec_log_names` | 进程内日志名，每行一个 | `model.logNames(buf, cap)` |
| `iec_file_count` | 进程内文件个数 | `model.fileCount()` |
| `iec_file_name` | 第 index 个进程内文件名 | `model.fileName(i, name, cap)` |
| `iec_file_dir` | 进程内文件目录 | `model.fileDir(buf, cap)` |
| `iec_file_attr` | 读文件长度和 lastModified | `model.fileAttr(name, &size, &mtime)` |

### 运行时 tick

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_runtime_tick` | 推进控制超时、报告周期和 GOOSE 重传 | `model.tick(now_ms)`；或 `iec_runtime_tick(model.get(), now_ms)` |

### MMS 服务端

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_server_create` | 按模型创建 MMS 服务端，失败返回空 | `iec::Server server(model)`；或 `iec_server_create(model.get())` |
| `iec_server_destroy` | 关闭监听并释放服务端 | `/* 析构 */`；或 `iec_server_destroy(server.get())` |
| `iec_server_listen` | 绑定 IP/端口开始监听；port 为 0 由系统分配 | `server.listen(ip, port)`；或 `iec_server_listen(server.get(), "127.0.0.1", port)` |
| `iec_server_port` | 读实际监听端口 | `server.port()`；或 `iec_server_port(server.get())` |
| `iec_server_conn_count` | 已接受的 MMS 连接数（含尚未关联） | `iec_server_conn_count(server.get())` |
| `iec_server_set_max_conn` | 设置同时接受的 MMS 连接上限，夹在 1～IEC_MMS_ASSOC_MAX | `iec_server_set_max_conn(server.get(), n)` |
| `iec_server_set_assoc_hook` | 安装关联建立/拆除通知；fn 为空则取消 | `iec_server_set_assoc_hook(server.get(), fn, NULL)` |
| `iec_server_set_keepalive` | 设置服务端 TCP 保活；idle_s 为 0 关闭 | `iec_server_set_keepalive(server.get(), idle_s, interval_s, cnt)` |
| `iec_server_set_tls` | 服务端在报文传输前先做加密握手；路径超长失败不截断 | `iec_server_set_tls(server.get(), cert_file, key_file)` |
| `iec_server_set_tls_ca` | 双向 TLS：握手时要客户端证书 | `iec_server_set_tls_ca(server.get(), ca_file)` |
| `iec_server_set_password` | 设置服务端 ACSE 口令；空串表示不要求认证；最长 255，超长失败 | `iec_server_set_password(server.get(), password)` |
| `iec_server_set_acse_cert` | IEC 62351-4：服务端 ACSE 证书 | `iec_server_set_acse_cert(server.get(), cert_file, key_file, ca_file)` |
| `iec_server_set_osi` | 设置服务端 COTP CC/AARE 用的 TSEL/SSEL/PSEL/AP-title | `iec_server_set_osi(server.get(), tsel, ssel, psel, ap_title, ae_qual)` |
| `iec_tls_supported` | 本构建是否能做 MMS TLS 客户端握手 | `iec_tls_supported()` |
| `iec_server_poll` | 处理一次套接字事件；报告编码失败丢掉该条最旧缓冲 | `server.poll(timeout_ms)`；或 `iec_server_poll(server.get(), timeout_ms)` |
| `iec_server_set_nonblock` | 服务端套接字非阻塞收包；缺省关闭 | `server.setNonblock(on)` |
| `iec_server_nonblock` | 服务端是否按非阻塞收包 | `server.nonblock()` |
| `iec_server_request_stop` | 请求停止 poll 循环 | `server.requestStop()`；或 `iec_server_request_stop(server.get())` |
| `iec_server_running` | 服务端是否仍在运行 | `server.running()`；或 `iec_server_running(server.get())` |

### MMS 客户端·连接与会话

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_client_set_keepalive` | 设置客户端 TCP 保活，与服务端同一套参数 | `iec_client_set_keepalive(client.get(), idle_s, interval_s, cnt)` |
| `iec_client_set_password` | 把认证口令写入关联请求；最长 255，超长失败不截断 | `iec_client_set_password(client.get(), password)` |
| `iec_client_set_acse_cert` | IEC 62351-4：客户端 ACSE 证书 | `iec_client_set_acse_cert(client.get(), cert_file, key_file, ca_file)` |
| `iec_client_set_osi` | 设置传输层/会话层/表示层选择子和对象标题 | `iec_client_set_osi(client.get(), tsel, ssel, psel, ap_title, ae_qual)` |
| `iec_client_create` | 创建 MMS 客户端，失败返回空 | `iec::Client client`；或 `iec_client_create()` |
| `iec_client_destroy` | 关闭连接并释放客户端 | `/* 析构 */`；或 `iec_client_destroy(client.get())` |
| `iec_client_connect` | 完成 TCP、COTP 和 MMS 关联 | `client.connect(host, port, timeout_ms)`；或 `iec_client_connect(client.get(), "127.0.0.1", port, timeout_ms)` |
| `iec_client_connect_tls` | 先做加密握手再完成关联 | `iec_client_connect_tls(client.get(), "127.0.0.1", port, timeout_ms, ca_file)` |
| `iec_client_set_tls` | 设置客户端证书，随后 connect_tls 送给对端 | `iec_client_set_tls(client.get(), cert_file, key_file)` |
| `iec_client_max_pdu` | 关联协商的 MMS PDU 上限 | `iec_client_max_pdu(client.get())` |
| `iec_client_outstanding` | 关联协商的未完成确认请求上限 | `iec_client_outstanding(client.get())` |
| `iec_client_last_invoke` | 最近一次已发出确认请求的 invokeID；尚未发过为 0 | `iec_client_last_invoke(client.get())` |
| `iec_client_post_read` | 发出读请求但不收响应，占用一条 outstanding | `client.postRead(domain, item)` |
| `iec_client_post_write` | 发出写请求但不收响应，占用一条 outstanding | `client.postWrite(domain, item, val, n)` |
| `iec_client_wait_mms` | 收取一条 MMS PDU（配合 post_read / post_write） | `client.waitMms(buf, sizeof(buf), &n)` |
| `iec_client_set_nonblock` | 客户端套接字非阻塞收包；缺省关闭 | `client.setNonblock(on)` |
| `iec_client_nonblock` | 客户端是否按非阻塞收包 | `client.nonblock()` |
| `iec_client_poll` | 非阻塞时扫一次套接字 | `client.poll(timeout_ms)` |
| `iec_client_cancel_invoke` | 取消指定 invoke 的未完成确认请求 | `iec_client_cancel_invoke(client.get(), invoke)` |
| `iec_trk_last` | 读出最近一次服务跟踪；没有记过时 service 为 IEC_TRK_NONE | `iec_trk_last(model.get(), &trk)` |
| `iec_client_read_report` | 读一条服务端主动送来的信息报告 | `iec_client_read_report(client.get(), buf, sizeof(buf), &n)` |
| `iec_client_parse_report` | 读一条已收到的报告，并按可选字段拆开 | `iec_client_parse_report(client.get(), &info, buf, sizeof(buf), &n)` |
| `iec_client_close` | 关闭连接，不释放客户端对象 | `client.close()`；或 `iec_client_close(client.get())` |
| `iec_client_cancel` | 取消最近一次尚未完成的确认请求，连接仍可用 | `iec_client_cancel(client.get())` |
| `iec_client_abort` | 强制中止关联，成功后不再发请求 | `iec_client_abort(client.get())` |
| `iec_client_release` | 正常结束关联，成功后不再发请求 | `iec_client_release(client.get())` |
| `iec_client_last_error` | 最近一次客户端错误文本；没有错误时是空串 | `client.lastError()`；或 `iec_client_last_error(client.get())` |
| `iec_client_set_edition_name` | 用短名指定对端装置版本档，不向下兼容整栈 | `client.setEditionName("Ed2.1")` |
| `iec_client_edition_name` | 读客户端当前对端版本档短名 | `client.editionName()` |
| `iec_client_edition_has` | 对端版本档是否具备 feat | `client.editionHas(IEC_FEAT_TEST_MODE)` |

### MMS 客户端·数据集

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_client_dataset_names` | 列出该域名下的数据集名 | `iec_client_dataset_names(client.get(), "DEMOLD0", buf, sizeof(buf))` |
| `iec_client_read_dataset` | 读数据集各成员当前值 | `iec_client_read_dataset(client.get(), "DEMOLD0", item, buf, sizeof(buf), &n)` |
| `iec_client_dataset_dir` | 列出数据集成员名 | `iec_client_dataset_dir(client.get(), "DEMOLD0", item, buf, sizeof(buf))` |
| `iec_client_create_dataset` | 创建数据集 | `iec_client_create_dataset(client.get(), "DEMOLD0", item, items, nmem)` |
| `iec_client_write_dataset` | 写数据集各成员当前值 | `iec_client_write_dataset(client.get(), "DEMOLD0", item, values, len)` |
| `iec_client_delete_dataset` | 删除数据集 | `iec_client_delete_dataset(client.get(), "DEMOLD0", item)` |

### MMS 客户端·文件

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_client_file_open` | 打开远端文件，写出句柄和长度 | `iec_client_file_open(client.get(), name, frsm, size)` |
| `iec_client_file_read` | 按句柄读一块远端文件内容 | `iec_client_file_read(client.get(), frsm, buf, sizeof(buf), &n, more)` |
| `iec_client_file_close` | 关闭远端文件句柄 | `iec_client_file_close(client.get(), frsm)` |
| `iec_client_file_delete` | 删除远端文件 | `iec_client_file_delete(client.get(), name)` |
| `iec_client_file_rename` | 远端文件改名 | `iec_client_file_rename(client.get(), from, to)` |
| `iec_client_file_dir` | 列出远端文件名 | `iec_client_file_dir(client.get(), buf, sizeof(buf))` |
| `iec_client_file_attr` | 读远端文件长度和最近修改时间 | `iec_client_file_attr(client.get(), name, size, mtime)` |
| `iec_client_file_obtain` | 把源文件拉到服务端目标名（对端来取或进程内复制） | `iec_client_file_obtain(client.get(), source, dest)` |
| `iec_client_file_add` | 在客户端侧准备文件，供对端来拉 | `iec_client_file_add(client.get(), name, data, len)` |
| `iec_client_set_file_chunk` | 设置客户端作为文件服务时的 FileRead 块长 | `client.setFileChunk(n)` |
| `iec_client_file_chunk` | 读客户端作为文件服务时的 FileRead 块长 | `client.fileChunk()` |
| `iec_client_file_get` | GetFile：连续 FileOpen/FileRead/FileClose 把内容写入 dst | `iec_client_file_get(client.get(), name, buf, sizeof(buf), &n)` |

### MMS 客户端·控制块与定值组

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_client_get_rcb` | 读出缓冲或非缓冲报告控制块当前各属性；任一项失败则整次失败 | `iec_client_get_rcb(client.get(), "DEMOLD0", item, &rcb)` |
| `iec_client_get_gocb` | 读出 GOOSE 控制块当前各属性 | `iec_client_get_gocb(client.get(), "DEMOLD0", item, &gocb)` |
| `iec_client_get_svcb` | 读出组播或单播采样值控制块当前各属性 | `iec_client_get_svcb(client.get(), "DEMOLD0", item, &svcb)` |
| `iec_client_get_sgcb` | 读出定值组控制块当前各属性 | `iec_client_get_sgcb(client.get(), "DEMOLD0", item, &sgcb)` |
| `iec_client_sg_select_active` | 切换当前生效的定值组，组号从 1 起 | `iec_client_sg_select_active(client.get(), "DEMOLD0", item, sg)` |
| `iec_client_sg_select_edit` | 选定要编辑的定值组，组号从 1 起 | `iec_client_sg_select_edit(client.get(), "DEMOLD0", item, sg)` |
| `iec_client_sg_confirm` | 确认编辑组，新定值要等切换到激活组后才读到 | `iec_client_sg_confirm(client.get(), "DEMOLD0", item)` |
| `iec_client_get_lcb` | 读出日志控制块当前各属性 | `iec_client_get_lcb(client.get(), "DEMOLD0", item, &lcb)` |
| `iec_client_cb_enable` | 打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志 | `iec_client_cb_enable(client.get(), "DEMOLD0", "LLN0$GO$gcb", 1)` |
| `iec_client_cb_enabled` | 读控制块当前是否已打开（0 关，1 开） | `iec_client_cb_enabled(client.get(), "DEMOLD0", "LLN0$LG$lcb", &ena)` |
| `iec_client_report_gi` | 对该报告发总召唤，立刻上送当前数据集 | `iec_client_report_gi(client.get(), "DEMOLD0", item)` |
| `iec_client_report_purge` | 清空缓冲报告里已缓存的条目；非缓冲报告没有这项 | `iec_client_report_purge(client.get(), "DEMOLD0", "LLN0$BR$brcb01")` |
| `iec_client_report_sync` | 按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告；非缓冲报告没有这项 | `client.reportSync("DEMOLD0", "LLN0$BR$brcb01", id)` |
| `iec_client_report_optflds` | 设置报告可选字段（是否带序号、时标、数据集名等，10 位）；报告已打开时不能改 | `client.reportOptflds("DEMOLD0", "LLN0$BR$brcb01", bits)` |
| `iec_client_report_trgops` | 设置报告触发条件（数据变化、品质变化、总召唤等，6 位）；报告已打开时不能改 | `client.reportTrgops("DEMOLD0", "LLN0$BR$brcb01", bits)` |
| `iec_client_report_buftm` | 设置报告缓冲等待时间（毫秒，到期再发）；报告已打开时不能改 | `client.reportBuftm("DEMOLD0", "LLN0$BR$brcb01", ms)` |
| `iec_client_report_intgpd` | 设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）；报告已打开时不能改 | `client.reportIntgpd("DEMOLD0", "LLN0$BR$brcb01", ms)` |
| `iec_client_report_rptid` | 设置报告标识字符串；报告已打开时不能改 | `client.reportRptid("DEMOLD0", "LLN0$BR$brcb01", rptid)` |
| `iec_client_report_datset` | 设置报告关联的数据集；报告已打开时不能改 | `client.reportDatset("DEMOLD0", "LLN0$BR$brcb01", datset)` |
| `iec_client_gocb_mintime` | 设置 GOOSE 事件后最短重传间隔（毫秒）；正在发布时不能改 | `client.gocbMintime("DEMOLD0", "LLN0$GO$gcb", ms)` |
| `iec_client_gocb_maxtime` | 设置 GOOSE 稳定后心跳重传间隔（毫秒）；正在发布时不能改 | `client.gocbMaxtime("DEMOLD0", "LLN0$GO$gcb", ms)` |
| `iec_client_gocb_goid` | 设置 GOOSE 应用标识；正在发布时不能改 | `client.gocbGoid("DEMOLD0", "LLN0$GO$gcb", goid)` |
| `iec_client_gocb_datset` | 设置 GOOSE 关联的数据集；正在发布时不能改 | `client.gocbDatset("DEMOLD0", "LLN0$GO$gcb", datset)` |
| `iec_client_gocb_fixed` | 设置 GOOSE 报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改 | `client.gocbFixed("DEMOLD0", "LLN0$GO$gcb", 1)` |
| `iec_client_svcb_smprate` | 设置采样率；正在发布时不能改 | `client.svcbSmprate("DEMOLD0", "LLN0$MS$svcb", rate)` |
| `iec_client_svcb_svid` | 设置组播/单播采样标识；正在发布时不能改 | `client.svcbSvid("DEMOLD0", "LLN0$MS$svcb", svid)` |
| `iec_client_svcb_smpmod` | 设置采样模式（按周波、按秒等）；第 1 版没有这项；正在发布时不能改 | `client.svcbSmpmod("DEMOLD0", "LLN0$MS$svcb", mod)` |
| `iec_client_svcb_smpsynch` | 设置采样同步标识：0 未同步，1 本地，2 全局；正在发布时不能改 | `client.svcbSmpsynch("DEMOLD0", "LLN0$MS$svcb", 2)` |
| `iec_client_svcb_noasdu` | 设置一帧以太网里装几个采样块（1～255）；正在发布时不能改 | `client.svcbNoasdu("DEMOLD0", "LLN0$MS$svcb", n)` |
| `iec_client_svcb_optflds` | 设置采样值可选字段（时标、采样率等，8 位）；正在发布时不能改 | `client.svcbOptflds("DEMOLD0", "LLN0$MS$svcb", bits)` |
| `iec_client_svcb_fixed` | 设置采样值报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改 | `client.svcbFixed("DEMOLD0", "LLN0$MS$svcb", 1)` |
| `iec_client_svcb_datset` | 设置采样值关联的数据集；正在发布时不能改 | `client.svcbDatset("DEMOLD0", "LLN0$MS$svcb", datset)` |
| `iec_client_lcb_trgops` | 设置日志触发条件（数据变化等，6 位）；正在记日志时不能改 | `client.lcbTrgops("DEMOLD0", "LLN0$LG$lcb", bits)` |
| `iec_client_lcb_intgpd` | 设置日志完整性周期（毫秒；0 表示不按周期记）；正在记日志时不能改 | `client.lcbIntgpd("DEMOLD0", "LLN0$LG$lcb", ms)` |
| `iec_client_lcb_buftm` | 设置日志缓冲等待时间（毫秒）；正在记日志时不能改 | `client.lcbBuftm("DEMOLD0", "LLN0$LG$lcb", ms)` |
| `iec_client_lcb_datset` | 设置日志关联的数据集；正在记日志时不能改 | `client.lcbDatset("DEMOLD0", "LLN0$LG$lcb", datset)` |
| `iec_client_lcb_logref` | 设置日志引用（记到哪本日志）；空串失败；正在记日志时不能改 | `client.lcbLogref("DEMOLD0", "LLN0$LG$lcb", "LLN0")` |
| `iec_client_lcb_optflds` | 设置日志条目要带哪些可选字段（序号、时标等，8 位）；正在记日志时不能改 | `client.lcbOptflds("DEMOLD0", "LLN0$LG$lcb", bits)` |
| `iec_client_cb_reserve` | 预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放 | `iec_client_cb_reserve(client.get(), "DEMOLD0", "LLN0$BR$brcb01", 3)` |
| `iec_client_cb_reserved` | 读预留状态：非缓冲报告/单播采样值是 0 或 1；缓冲报告/定值组是剩余秒，独占为 -1 | `iec_client_cb_reserved(client.get(), "DEMOLD0", "LLN0$RP$urcb01", &sec)` |
| `iec_client_read_phyaddr` | 读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识） | `iec_client_read_phyaddr(client.get(), "DEMOLD0", "LLN0$GO$gcb", mac, &prio, &vlan, &appid)` |
| `iec_client_write_phyaddr` | 写 GOOSE/采样值目的地址；PRIORITY 0–7、VLAN-ID 0–4095；正在发布时不能改 | `iec_client_write_phyaddr(client.get(), "DEMOLD0", "LLN0$GO$gcb", mac, prio, vlan, appid)` |

### MMS 客户端·日志与 GOOSE/SV 引用

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_client_log_read` | 读指定日志的全部条目到 buf | `iec_client_log_read(client.get(), journal, buf, sizeof(buf))` |
| `iec_client_log_after` | 只读指定条目标识之后的日志条目 | `iec_client_log_after(client.get(), journal, entry, n, buf, sizeof(buf))` |
| `iec_client_log_clear` | 清空指定日志 | `iec_client_log_clear(client.get(), journal)` |
| `iec_client_log_status` | 读当前日志条数 | `iec_client_log_status(client.get(), journal, entries)` |
| `iec_client_log_names` | 列出服务器里的日志名 | `iec_client_log_names(client.get(), buf, sizeof(buf))` |
| `iec_client_log_by_time` | 按起止时间读日志条目 | `iec_client_log_by_time(client.get(), journal, start_ms, stop_ms, buf, sizeof(buf))` |
| `iec_client_ds_ref` | 读控制块所挂数据集的第 index 个成员名；缓冲不够失败不截断 | `iec_client_ds_ref(client.get(), "DEMOLD0", cb, index, buf, sizeof(buf))` |
| `iec_client_ds_element` | 查某成员在数据集里的序号，从 0 起 | `iec_client_ds_element(client.get(), "DEMOLD0", cb, member, index)` |
| `iec_client_goose_ref` | 读 GOOSE 所挂数据集的第 index 个成员名 | `iec_client_goose_ref(client.get(), "DEMOLD0", gocb, index, buf, sizeof(buf))` |
| `iec_client_goose_element` | 查某成员在 GOOSE 数据集里的序号 | `iec_client_goose_element(client.get(), "DEMOLD0", gocb, member, index)` |
| `iec_client_sv_ref` | 读采样值所挂数据集的第 index 个成员名 | `iec_client_sv_ref(client.get(), "DEMOLD0", svcb, index, buf, sizeof(buf))` |
| `iec_client_sv_element` | 查某成员在采样值数据集里的序号 | `iec_client_sv_element(client.get(), "DEMOLD0", svcb, member, index)` |

### MMS 客户端·目录与定义

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_client_name_count` | 该域名下命名变量个数 | `iec_client_name_count(client.get(), "DEMOLD0")` |
| `iec_client_names` | 列出该域名下命名变量，每行一个 LN$FC$DO | `iec_client_names(client.get(), "DEMOLD0", buf, sizeof(buf))` |
| `iec_client_names_of` | 按对象类列出名字 | `iec_client_names_of(client.get(), "DEMOLD0", name_class, buf, sizeof(buf))` |
| `iec_client_directory` | 列出服务器目录（逻辑设备或文件等，kind 见目录类别） | `iec_client_directory(client.get(), kind, buf, sizeof(buf))` |
| `iec_client_server_dir` | 列出服务器里的逻辑设备名 | `iec_client_server_dir(client.get(), buf, sizeof(buf))` |
| `iec_client_identify` | 读对端自我介绍：厂商、型号、修订；缓冲不够失败不截断 | `iec_client_identify(client.get(), vendor, sizeof(buf), model, sizeof(buf), rev, sizeof(buf))` |
| `iec_client_status` | 读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行 | `iec_client_status(client.get(), logical, physical)` |
| `iec_client_data_def` | 读数据定义：种类写成 bool、int、struct 等 | `iec_client_data_def(client.get(), "DEMOLD0", item, kind, sizeof(buf))` |
| `iec_client_data_def_text` | GetDataDefinition 嵌套文本，如 struct{stVal:bool} | `iec_client_data_def_text(client.get(), "DEMOLD0", item, text, sizeof(text))` |
| `iec_client_ln_dir` | 列出该逻辑设备下的逻辑节点名；缓冲不够失败不截断 | `iec_client_ln_dir(client.get(), "DEMOLD0", buf, sizeof(buf))` |
| `iec_client_ln_objects` | 按对象类列出该逻辑节点下的名字（报告、数据集等） | `iec_client_ln_objects(client.get(), "DEMOLD0", ln, acsi, buf, sizeof(buf))` |
| `iec_client_data_dir` | 列出数据对象下的数据属性名 | `iec_client_data_dir(client.get(), "DEMOLD0", item, buf, sizeof(buf))` |
| `iec_client_read_all` | 读该逻辑节点下各数据对象当前值（不含控制块） | `iec_client_read_all(client.get(), "DEMOLD0", ln, buf, sizeof(buf), &n)` |
| `iec_client_all_cb` | 列出该逻辑节点下各类控制块名字 | `iec_client_all_cb(client.get(), "DEMOLD0", ln, buf, sizeof(buf))` |
| `iec_client_all_cb_values` | GetAllCBValues：按控制块读出当前 MMS Data | `iec_client_all_cb_values(client.get(), "DEMOLD0", ln, buf, sizeof(buf), &n)` |

### MMS 客户端·叶子读写与遥控

| C 符号 | 作用 | 本语言调用 |
|--------|------|------------|
| `iec_client_read_n` | 一次读多个 MMS 变量，各成员 Data 依次排在 dst；任一条失败则整次失败 | `iec_client_read_n(client.get(), "DEMOLD0", items, nitem, buf, sizeof(buf), &n)` |
| `iec_client_write_n` | 一次写多个 MMS 变量 | `iec_client_write_n(client.get(), "DEMOLD0", items, nitem, values, len)` |
| `iec_client_read_bool` | 读 MMS 布尔叶子 | `client.readBool(domain, item, &v)`；或 `iec_client_read_bool(client.get(), "DEMOLD0", item, value)` |
| `iec_client_write_bool` | 写 MMS 布尔叶子 | `client.writeBool(domain, item, v)`；或 `iec_client_write_bool(client.get(), "DEMOLD0", item, value)` |
| `iec_client_read_float` | 读 MMS 浮点叶子 | `client.readFloat(domain, item, &f)`；或 `iec_client_read_float(client.get(), "DEMOLD0", item, value)` |
| `iec_client_write_float` | 写 MMS 浮点叶子 | `client.writeFloat(domain, item, f)`；或 `iec_client_write_float(client.get(), "DEMOLD0", item, value)` |
| `iec_client_read_double` | 读 MMS FLOAT64 叶子；32 位浮点会提升成 double | `client.readDouble(domain, item, &d)` |
| `iec_client_write_double` | 写 MMS FLOAT64 叶子 | `client.writeDouble(domain, item, d)` |
| `iec_client_read_uint` | 读 MMS 无符号整数叶子 | `iec_client_read_uint(client.get(), "DEMOLD0", item, value)` |
| `iec_client_write_uint` | 写 MMS 无符号整数叶子 | `iec_client_write_uint(client.get(), "DEMOLD0", item, value)` |
| `iec_client_read_int` | 读 MMS 有符号整数叶子 | `iec_client_read_int(client.get(), "DEMOLD0", item, value)` |
| `iec_client_write_int` | 写 MMS 有符号整数叶子 | `iec_client_write_int(client.get(), "DEMOLD0", item, value)` |
| `iec_client_read_int64` | 读 INT64；较短 INTEGER 会提升成 int64 | `client.readInt64(domain, item, &v)` |
| `iec_client_write_int64` | 写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝 | `client.writeInt64(domain, item, v)` |
| `iec_client_read_int128` | 读 INT128；较短 INTEGER 会符号扩展成 16 字节 | `client.readInt128(domain, item, be)` |
| `iec_client_write_int128` | 写 INT128；超过目标叶子宽度会被拒绝 | `client.writeInt128(domain, item, be)` |
| `iec_client_read_uint64` | 读 INT64U；较短 Unsigned 会提升成 uint64 | `client.readUInt64(domain, item, &v)` |
| `iec_client_write_uint64` | 写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝 | `client.writeUInt64(domain, item, v)` |
| `iec_client_read_uint128` | 读 INT128U；较短 Unsigned 会零扩展成 16 字节 | `client.readUInt128(domain, item, be)` |
| `iec_client_write_uint128` | 写 INT128U；超过目标叶子宽度会被拒绝 | `client.writeUInt128(domain, item, be)` |
| `iec_client_write_control` | 写控制结构（控制值、来源、序号、时标、试验、检查） | `iec_client_write_control(client.get(), "DEMOLD0", item, ctl_val, ctl_num, test, check)` |
| `iec_client_select` | 普通选择：读选择对象引用；空引用表示选不上 | `client.select("DEMOLD0", item, buf, sizeof(buf))` |
| `iec_client_select_with_value` | 带值选择：把控制值写进选择结构 | `client.selectWithValue("DEMOLD0", item, ctl_val, ctl_num, test, check)` |
| `iec_client_operate` | 执行控制：写操作结构并改过程状态 | `client.operate("DEMOLD0", item, ctl_val, ctl_num, test, check)` |
| `iec_client_control_cancel` | 取消控制：解除当前选择 | `client.controlCancel("DEMOLD0", item, ctl_val, ctl_num, test, check)` |
| `iec_client_write_control_cmd` | 按 IecCtlCmd 写 Oper/SBOw/Cancel（ctlVal 可多类型） | `iec_client_write_control_cmd(client.get(), "DEMOLD0", item, &cmd)` |
| `iec_client_write_control_tm` | 定时控制：写带执行时刻的控制结构，到点才改状态 | `iec_client_write_control_tm(client.get(), "DEMOLD0", item, ctl_val, ctl_num, test, check, oper_tm[8])` |
| `iec_client_time_operate` | 定时执行：改成操作结构再写执行时刻，到点才改状态 | `client.timeOperate("DEMOLD0", item, ctl_val, ctl_num, test, check, oper_tm)` |
| `iec_client_control_note` | 取出最近一次控制捎带的失败原因或成功结束通知 | `iec_client_control_note(client.get(), buf, sizeof(buf), &n)` |
| `iec_parse_control_note` | 解开控制信息报告：失败原因或成功结束通知 | `iec_parse_control_note(buf, n, &note)` |
| `iec_client_parse_control_note` | 解开本客户端最近一次控制信息报告 | `client.parseControlNote(&note)` |
| `iec_client_read_bitstr` | 读 MMS 位串叶子 | `iec_client_read_bitstr(client.get(), "DEMOLD0", item, bits)` |
| `iec_client_write_bitstr` | 写 MMS 位串叶子 | `iec_client_write_bitstr(client.get(), "DEMOLD0", item, bits, bit_len)` |
| `iec_client_read_bitstr_bytes` | 读任意长度 MMS 位串到字节缓冲 | `iec_client_read_bitstr_bytes(client.get(), "DEMOLD0", item, dst, cap, &bit_len)` |
| `iec_client_write_bitstr_bytes` | 写任意长度 MMS 位串 | `iec_client_write_bitstr_bytes(client.get(), "DEMOLD0", item, bytes, bit_len)` |
| `iec_client_read_vis` | 读 MMS 可见字符串叶子；缓冲不够失败不截断 | `iec_client_read_vis(client.get(), "DEMOLD0", item, buf, sizeof(buf))` |
| `iec_client_write_vis` | 写 MMS 可见字符串叶子 | `iec_client_write_vis(client.get(), "DEMOLD0", item, text)` |
| `iec_client_set_vis_cap` | 记下可见字符串上限，写前按这个上限预检 | `client.setVisCap("DEMOLD0", item, 32)` |
| `iec_client_vis_cap` | 已记下的可见字符串上限 | `client.visCap("DEMOLD0", item)` |
| `iec_client_read_utf8` | 读 Unicode255；VisibleString 会按 UTF-8 文本收下 | `client.readUtf8(domain, item, buf, sizeof(buf))` |
| `iec_client_write_utf8` | 写 Unicode255，按 MMSString（0x90）编码 | `client.writeUtf8(domain, item, text)` |
| `iec_client_write_octets` | 写八位组叶子，常用于报告条目标识 | `iec_client_write_octets(client.get(), "DEMOLD0", item, data, len)` |
| `iec_client_read_octets` | 读 MMS 八位组叶子 | `iec_client_read_octets(client.get(), "DEMOLD0", item, buf, sizeof(buf), &n)` |
| `iec_client_read_utc` | 读 MMS 8 字节 UTC 叶子 | `iec_client_read_utc(client.get(), "DEMOLD0", item, utc)` |
| `iec_client_write_utc` | 写 MMS 8 字节 UTC 叶子 | `iec_client_write_utc(client.get(), "DEMOLD0", item, utc)` |
