# Go 调用全部公开接口

[语言 / Language](../../README.md) · **中文** | [English](README.en.md)

用 [purego](https://github.com/ebitengine/purego) 加载 `libiec61850`，**不用 cgo**。`iec61850.go` 已用 `purego.RegisterLibFunc` 绑定全部 623 个公开接口。先调 `Load()`，再调 `Model`、`Node`、`Client`、`Server`，或调与 C 名对应的 `IecXxx` 函数变量。C 的 `int` 写成 `int32`。

参数见 [接口速查](../../docs/api-index.md)，枚举和结构体见 [类型](../../docs/types.md)。返回 0 成功，负数失败。ConfirmedError 与 DataAccessError 映射到 IEC_ERR_*，见类型文档里的错误码。

[返回主 README](../../README.zh-CN.md#各语言如何调用)

## 准备

```text
cd wrappers/go && go test
```

库句柄来自 `iec61850.go` 的 `lib()` / `openLibrary`。下文 `handle` 是动态库 uintptr；模型句柄用 `m.Handle()`。

## 按通讯方式：全部接口调用

### 库信息、诊断日志、时间

#### `iec_set_log_hook`

作用：安装诊断日志挂钩；fn 为空则库不再上报

```go
// 作用：安装诊断日志挂钩；fn 为空则库不再上报
var fnSetLogHook func(unsafe.Pointer, unsafe.Pointer) string
purego.RegisterLibFunc(&fnSetLogHook, handle, "iec_set_log_hook")
```

#### `iec_set_log_level`

作用：设置库上报日志的最高级别，缺省 INFO

```go
// 作用：设置库上报日志的最高级别，缺省 INFO
var fnSetLogLevel func(int32)
purego.RegisterLibFunc(&fnSetLogLevel, handle, "iec_set_log_level")
```

#### `iec_log_level`

作用：读当前日志级别

```go
// 作用：读当前日志级别
var fnLogLevel func() int32
purego.RegisterLibFunc(&fnLogLevel, handle, "iec_log_level")
```

#### `iec_log_level_name`

作用：把日志级别数值译成短名

```go
// 作用：把日志级别数值译成短名
var fnLogLevelName func(int32) string
purego.RegisterLibFunc(&fnLogLevelName, handle, "iec_log_level_name")
```

#### `iec_version`

作用：返回库版本静态字符串，不要释放

```go
// 作用：返回库版本静态字符串，不要释放
var fnVersion func() string
purego.RegisterLibFunc(&fnVersion, handle, "iec_version")
// 已封装：Version()
```

#### `iec_comm_profiles`

作用：列出本库实现的 8-1 通讯剖面

```go
// 作用：列出本库实现的 8-1 通讯剖面
var fnCommProfiles func() string
purego.RegisterLibFunc(&fnCommProfiles, handle, "iec_comm_profiles")
```

#### `iec_fc_name`

作用：功能约束两字母名，如 ST

```go
// 作用：功能约束两字母名，如 ST
var fnFcName func(int32) string
purego.RegisterLibFunc(&fnFcName, handle, "iec_fc_name")
```

#### `iec_kind_name`

作用：数据种类短名，如 bool

```go
// 作用：数据种类短名，如 bool
var fnKindName func(int32) string
purego.RegisterLibFunc(&fnKindName, handle, "iec_kind_name")
```

#### `iec_strerror`

作用：把 IEC_ERR_* 译成短句

```go
// 作用：把 IEC_ERR_* 译成短句
var fnStrerror func(int32) string
purego.RegisterLibFunc(&fnStrerror, handle, "iec_strerror")
// 已封装：失败时 error 文本
```

#### `iec_comm_ready`

作用：上线自检：版本表、短名解析、关键能力位

```go
// 作用：上线自检：版本表、短名解析、关键能力位
var fnCommReady func() int32
purego.RegisterLibFunc(&fnCommReady, handle, "iec_comm_ready")
```

#### `iec_time_now`

作用：把当前 UTC 写入 8 字节缓冲

```go
// 作用：把当前 UTC 写入 8 字节缓冲
var fnTimeNow func(int32)
purego.RegisterLibFunc(&fnTimeNow, handle, "iec_time_now")
```

#### `iec_time_from_unix`

作用：由 Unix 秒和微秒组装 8 字节 UTC

```go
// 作用：由 Unix 秒和微秒组装 8 字节 UTC
var fnTimeFromUnix func(uint32, uint32, int32, int32)
purego.RegisterLibFunc(&fnTimeFromUnix, handle, "iec_time_from_unix")
```

#### `iec_time_to_unix`

作用：从 8 字节 UTC 取出 Unix 秒

```go
// 作用：从 8 字节 UTC 取出 Unix 秒
var fnTimeToUnix func([]byte) uint32
purego.RegisterLibFunc(&fnTimeToUnix, handle, "iec_time_to_unix")
```

#### `iec_time_set_quality`

作用：写 UTC 第 8 字节时间品质（闰秒、故障、未同步、精度）

```go
// 作用：写 UTC 第 8 字节时间品质（闰秒、故障、未同步、精度）
var fnTimeSetQuality func([]byte, int32, int32, int32, int32)
purego.RegisterLibFunc(&fnTimeSetQuality, handle, "iec_time_set_quality")
```

#### `iec_mono_ms`

作用：单调毫秒，用于超时和重传，会回绕

```go
// 作用：单调毫秒，用于超时和重传，会回绕
var fnMonoMs func() uint32
purego.RegisterLibFunc(&fnMonoMs, handle, "iec_mono_ms")
```

### 模型 / SCL

#### `iec_model_create`

作用：创建空模型，失败返回空

```go
// 作用：创建空模型，失败返回空
var fnModelCreate func() unsafe.Pointer
purego.RegisterLibFunc(&fnModelCreate, handle, "iec_model_create")
// 已封装：NewModel()
```

#### `iec_model_destroy`

作用：释放模型以及它拥有的报告缓冲、日志和文件副本

```go
// 作用：释放模型以及它拥有的报告缓冲、日志和文件副本
var fnModelDestroy func(unsafe.Pointer)
purego.RegisterLibFunc(&fnModelDestroy, handle, "iec_model_destroy")
// 已封装：m.Destroy()
```

#### `iec_model_load_file`

作用：从 SCL 文件装入模型。只装第一个 IED。

```go
// 作用：从 SCL 文件装入模型。只装第一个 IED。
var fnModelLoadFile func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelLoadFile, handle, "iec_model_load_file")
// 已封装：m.LoadFile(path)
```

#### `iec_model_load_memory`

作用：从内存中的 SCL 文本装入模型

```go
// 作用：从内存中的 SCL 文本装入模型
var fnModelLoadMemory func(unsafe.Pointer, string, uintptr) int32
purego.RegisterLibFunc(&fnModelLoadMemory, handle, "iec_model_load_memory")
```

#### `iec_model_domain_count`

作用：逻辑设备个数（MMS 域名个数）

```go
// 作用：逻辑设备个数（MMS 域名个数）
var fnModelDomainCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnModelDomainCount, handle, "iec_model_domain_count")
// 已封装：m.DomainCount()
```

#### `iec_model_domain_name`

作用：第 index 个 MMS 域名，从 0 起

```go
// 作用：第 index 个 MMS 域名，从 0 起
var fnModelDomainName func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnModelDomainName, handle, "iec_model_domain_name")
// 已封装：m.DomainName(i)
```

#### `iec_model_ln_count`

作用：指定逻辑设备下的逻辑节点个数

```go
// 作用：指定逻辑设备下的逻辑节点个数
var fnModelLnCount func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelLnCount, handle, "iec_model_ln_count")
// 已封装：m.LnCount(domain)
```

#### `iec_model_ln_at`

作用：第 index 个逻辑节点，从 0 起

```go
// 作用：第 index 个逻辑节点，从 0 起
var fnModelLnAt func(unsafe.Pointer, string, int32) unsafe.Pointer
purego.RegisterLibFunc(&fnModelLnAt, handle, "iec_model_ln_at")
// 已封装：m.LnAt(domain, i)
```

#### `iec_model_dataset_count`

作用：指定逻辑设备下的数据集个数。没开 GetDirectory 返回 0

```go
// 作用：指定逻辑设备下的数据集个数。没开 GetDirectory 返回 0
var fnModelDatasetCount func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelDatasetCount, handle, "iec_model_dataset_count")
// 已封装：m.DatasetCount(domain)
```

#### `iec_model_dataset_item`

作用：第 index 个数据集 MMS 名 LN$name

```go
// 作用：第 index 个数据集 MMS 名 LN$name
var fnModelDatasetItem func(unsafe.Pointer, string, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnModelDatasetItem, handle, "iec_model_dataset_item")
// 已封装：m.DatasetItem(domain, i)
```

#### `iec_model_dataset_member_count`

作用：数据集成员个数

```go
// 作用：数据集成员个数
var fnModelDatasetMemberCount func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnModelDatasetMemberCount, handle, "iec_model_dataset_member_count")
// 已封装：m.DatasetMemberCount(domain, item)
```

#### `iec_model_dataset_member_at`

作用：第 index 个数据集成员节点

```go
// 作用：第 index 个数据集成员节点
var fnModelDatasetMemberAt func(unsafe.Pointer, string, string, int32) unsafe.Pointer
purego.RegisterLibFunc(&fnModelDatasetMemberAt, handle, "iec_model_dataset_member_at")
// 已封装：m.DatasetMemberAt(domain, item, i)
```

#### `iec_model_dataset_dynamic`

作用：非 0 表示 CreateDataSet 建的可删数据集

```go
// 作用：非 0 表示 CreateDataSet 建的可删数据集
var fnDatasetDynamic func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnDatasetDynamic, handle, "iec_model_dataset_dynamic")
// 已封装：m.DatasetDynamic(domain, item)
```

#### `iec_model_dataset_create`

作用：装置侧 CreateDataSet

```go
// 作用：装置侧 CreateDataSet
var fnDatasetCreate func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnDatasetCreate, handle, "iec_model_dataset_create")
// 已封装：m.DatasetCreate(domain, item, members)
```

#### `iec_model_dataset_delete`

作用：装置侧 DeleteDataSet

```go
// 作用：装置侧 DeleteDataSet
var fnDatasetDelete func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnDatasetDelete, handle, "iec_model_dataset_delete")
// 已封装：m.DatasetDelete(domain, item)
```

#### `iec_model_dataset_modify`

作用：装置侧改预配置数据集的成员

```go
// 作用：装置侧改预配置数据集的成员
var fnDatasetModify func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnDatasetModify, handle, "iec_model_dataset_modify")
// 已封装：m.DatasetModify(domain, item, members)
```

#### `iec_model_dataset_read`

作用：装置侧 GetDataSetValues

```go
var fnDatasetRead func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnDatasetRead, handle, "iec_model_dataset_read")
// 已封装：m.DatasetRead(domain, item, dst)
```

#### `iec_model_dataset_write`

作用：装置侧 SetDataSetValues。Data 条数必须等于成员数。

```go
var fnDatasetWrite func(unsafe.Pointer, string, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnDatasetWrite, handle, "iec_model_dataset_write")
// 已封装：m.DatasetWrite(domain, item, values)
```

#### `iec_model_names`

作用：装置侧 GetNameList

```go
purego.RegisterLibFunc(&fnModelNames, handle, "iec_model_names")
// 已封装：m.Names(domain, nameClass)
```

#### `iec_model_read_all`

作用：装置侧 GetAllDataValues

```go
purego.RegisterLibFunc(&fnReadAll, handle, "iec_model_read_all")
// 已封装：m.ReadAll(domain, ln, dst)
```

#### `iec_model_identify`

作用：装置侧 Identify

```go
purego.RegisterLibFunc(&fnIdentify, handle, "iec_model_identify")
// 已封装：m.Identify()
```

#### `iec_model_status`

作用：装置侧 GetServerStatus

```go
purego.RegisterLibFunc(&fnStatus, handle, "iec_model_status")
// 已封装：m.Status()
```

#### `iec_goose_ref`

作用：装置侧 GetGoReference

```go
purego.RegisterLibFunc(&fnGooseRef, handle, "iec_goose_ref")
// 已封装：m.GooseRef(domain, gocb, 0)
```

#### `iec_control_selected`

作用：读选择状态

```go
purego.RegisterLibFunc(&fnControlSelected, handle, "iec_control_selected")
// 已封装：m.ControlSelected(ref)
```

#### `iec_model_find`

作用：按 ref（domain/LN.DO.DA）查找节点

```go
// 作用：按 ref（domain/LN.DO.DA）查找节点
var fnModelFind func(unsafe.Pointer, string) unsafe.Pointer
purego.RegisterLibFunc(&fnModelFind, handle, "iec_model_find")
// 已封装：m.Find(ref)
```

#### `iec_model_lookup_mms`

作用：按 MMS 对象名 LN$FC$DO$DA 查找节点

```go
// 作用：按 MMS 对象名 LN$FC$DO$DA 查找节点
var fnModelLookupMms func(unsafe.Pointer, *byte, *byte, *unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnModelLookupMms, handle, "iec_model_lookup_mms")
// fc 缓冲装不下返回 IEC_ERR_ARG，不截断。
```

#### `iec_model_ied_name`

作用：读 SCL 的 IED 名；未装模型时为空串

```go
// 作用：读 SCL 的 IED 名；未装模型时为空串
var fnModelIedName func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnModelIedName, handle, "iec_model_ied_name")
```

#### `iec_model_ap_name`

作用：读 SCL 的 AccessPoint 名；未装模型时为空串

```go
// 作用：读 SCL 的 AccessPoint 名；未装模型时为空串
var fnModelApName func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnModelApName, handle, "iec_model_ap_name")
```

#### `iec_model_scl_edition`

作用：读 SCL schema 推断出的通讯版本档

```go
// 作用：读 SCL schema 推断出的通讯版本档
var fnModelSclEdition func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnModelSclEdition, handle, "iec_model_scl_edition")
```

#### `iec_edition_name`

作用：把 IEC_EDITION_* 数值译成短名 Ed1/Ed2/Ed2.1/Ed2.2

```go
// 作用：把 IEC_EDITION_* 数值译成短名 Ed1/Ed2/Ed2.1/Ed2.2
var fnEditionName func(int32) string
purego.RegisterLibFunc(&fnEditionName, handle, "iec_edition_name")
```

#### `iec_edition_from_name`

作用：把短名解析成 IEC_EDITION_* 数值

```go
// 作用：把短名解析成 IEC_EDITION_* 数值
var fnEditionFromName func(string) int32
purego.RegisterLibFunc(&fnEditionFromName, handle, "iec_edition_from_name")
fnEditionFromName("latest")
var fnEditionLatest func() int32
purego.RegisterLibFunc(&fnEditionLatest, handle, "iec_edition_latest")
var fnEditionBackwardOk func() int32
purego.RegisterLibFunc(&fnEditionBackwardOk, handle, "iec_edition_backward_ok")
```

#### `iec_model_set_edition_name`

作用：用短名覆盖模型通讯行为

```go
// 作用：用短名覆盖模型通讯行为
var fnModelSetEditionName func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelSetEditionName, handle, "iec_model_set_edition_name")
```

#### `iec_client_set_edition_name`

作用：用短名指定对端装置版本档，不向下兼容整栈

```go
// 作用：用短名指定对端装置版本档，不向下兼容整栈
var fnClientSetEditionName func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnClientSetEditionName, handle, "iec_client_set_edition_name")
```

#### `iec_client_edition_has`

作用：对端版本档是否具备 feat

```go
// 作用：对端版本档是否具备 feat
var fnClientEditionHas func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientEditionHas, handle, "iec_client_edition_has")
```

#### `iec_model_ld_beh`

作用：读逻辑设备 LLN0.Beh.stVal，缺省 on

```go
// 作用：读逻辑设备 LLN0.Beh.stVal，缺省 on
var fnModelLdBeh func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelLdBeh, handle, "iec_model_ld_beh")
```

#### `iec_model_ld_loc`

作用：读 LLN0.Loc.stVal：1 就地，0 远方

```go
// 作用：读 LLN0.Loc.stVal：1 就地，0 远方
var fnModelLdLoc func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelLdLoc, handle, "iec_model_ld_loc")
```

#### `iec_goose_set_fixed`

作用：GOOSE INTEGER 定长：>0 强制 4 字节，0 压缩，<0 跟随版本

```go
// 作用：GOOSE INTEGER 定长：>0 强制 4 字节，0 压缩，<0 跟随版本
var fnGooseSetFixed func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnGooseSetFixed, handle, "iec_goose_set_fixed")
```

#### `iec_sv_set_fixed`

作用：SV INTEGER 定长，含义同 iec_goose_set_fixed

```go
// 作用：SV INTEGER 定长，含义同 iec_goose_set_fixed
var fnSvSetFixed func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnSvSetFixed, handle, "iec_sv_set_fixed")
```

#### `iec_model_scl_version`

作用：读 Header 文档版本，不是 SCL schema

```go
// 作用：读 Header 文档版本，不是 SCL schema
var fnModelSclVersion func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnModelSclVersion, handle, "iec_model_scl_version")
```

#### `iec_model_scl_revision`

作用：读 Header 文档修订

```go
// 作用：读 Header 文档修订
var fnModelSclRevision func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnModelSclRevision, handle, "iec_model_scl_revision")
```

#### `iec_model_set_identify`

作用：设置 MMS Identify 的厂商、型号、修订三字符串。三串最长 255，超长返回失败，不截断

```go
// 作用：设置 MMS Identify 的厂商、型号、修订三字符串
var fnModelSetIdentify func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnModelSetIdentify, handle, "iec_model_set_identify")
```

#### `iec_model_set_data_hook`

作用：数据变化时回调；fn 为空表示取消

```go
// 作用：数据变化时回调；fn 为空表示取消
var fnModelSetDataHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
purego.RegisterLibFunc(&fnModelSetDataHook, handle, "iec_model_set_data_hook")
```

#### `iec_model_set_sim`

作用：打开或关闭 GOOSE/SV 仿真位

```go
// 作用：打开或关闭 GOOSE/SV 仿真位
var fnModelSetSim func(unsafe.Pointer, int32)
purego.RegisterLibFunc(&fnModelSetSim, handle, "iec_model_set_sim")
```

#### `iec_model_sim`

作用：读当前仿真开关（未考虑版本是否允许）

```go
// 作用：读当前仿真开关（未考虑版本是否允许）
var fnModelSim func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnModelSim, handle, "iec_model_sim")
```

### 数据节点

#### `iec_node_name`

作用：读节点短名

```go
// 作用：读节点短名
var fnNodeName func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnNodeName, handle, "iec_node_name")
```

#### `iec_node_kind`

作用：读节点数据种类

```go
// 作用：读节点数据种类
var fnNodeKind func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeKind, handle, "iec_node_kind")
```

#### `iec_node_bit_len`

作用：读叶子宽度：整数 SCL 位数，FLOAT64 为 64，位串为位数

```go
// 作用：读叶子宽度
var fnNodeBitLen func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeBitLen, handle, "iec_node_bit_len")
```

#### `iec_node_vis_max`

作用：读可见字符串/Unicode 最大字节数

```go
// 作用：读可见字符串/Unicode 最大字节数
var fnNodeVisMax func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeVisMax, handle, "iec_node_vis_max")
```

#### `iec_node_octet_max`

作用：读八位组最大字节数（Octet64 为 64）

```go
// 作用：读八位组最大字节数（Octet64 为 64）
var fnNodeOctetMax func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeOctetMax, handle, "iec_node_octet_max")
```

#### `iec_node_fc`

作用：读节点功能约束两字母

```go
// 作用：读节点功能约束两字母
var fnNodeFc func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnNodeFc, handle, "iec_node_fc")
```

#### `iec_node_child`

作用：取第一个子节点

```go
// 作用：取第一个子节点
var fnNodeChild func(unsafe.Pointer) unsafe.Pointer
purego.RegisterLibFunc(&fnNodeChild, handle, "iec_node_child")
```

#### `iec_node_child_count`

作用：读直接子节点个数

```go
// 作用：读直接子节点个数
var fnNodeChildCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeChildCount, handle, "iec_node_child_count")
```

#### `iec_node_child_at`

作用：取第 index 个直接子节点，从 0 起

```go
// 作用：取第 index 个直接子节点，从 0 起
var fnNodeChildAt func(unsafe.Pointer, int32) unsafe.Pointer
purego.RegisterLibFunc(&fnNodeChildAt, handle, "iec_node_child_at")
```

#### `iec_node_child_named`

作用：按短名找直接子节点

```go
// 作用：按短名找直接子节点
var fnNodeChildNamed func(unsafe.Pointer, *byte) unsafe.Pointer
purego.RegisterLibFunc(&fnNodeChildNamed, handle, "iec_node_child_named")
```

#### `iec_node_next`

作用：取下一兄弟节点

```go
// 作用：取下一兄弟节点
var fnNodeNext func(unsafe.Pointer) unsafe.Pointer
purego.RegisterLibFunc(&fnNodeNext, handle, "iec_node_next")
```

#### `iec_node_parent`

作用：取父节点

```go
// 作用：取父节点
var fnNodeParent func(unsafe.Pointer) unsafe.Pointer
purego.RegisterLibFunc(&fnNodeParent, handle, "iec_node_parent")
```

#### `iec_node_obj_ref`

作用：拼出 domain/LN.DO.DA，与 iec_model_find 互逆

```go
// 作用：拼出 domain/LN.DO.DA，与 iec_model_find 互逆
var fnNodeObjRef func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnNodeObjRef, handle, "iec_node_obj_ref")
```

#### `iec_node_mms_item`

作用：拼出 LN$FC$DO$DA，给 MMS 对象名

```go
// 作用：拼出 LN$FC$DO$DA，给 MMS 对象名
var fnNodeMmsItem func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnNodeMmsItem, handle, "iec_node_mms_item")
```

#### `iec_node_set_bool`

作用：写布尔叶子

```go
// 作用：写布尔叶子
var fnNodeSetBool func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnNodeSetBool, handle, "iec_node_set_bool")
// 已封装：n.SetBool(true)
```

#### `iec_node_get_bool`

作用：读布尔叶子

```go
// 作用：读布尔叶子
var fnNodeGetBool func(unsafe.Pointer, *int32) int32
purego.RegisterLibFunc(&fnNodeGetBool, handle, "iec_node_get_bool")
// 已封装：n.Bool()
```

#### `iec_node_set_int`

作用：写有符号整数叶子

```go
// 作用：写有符号整数叶子
var fnNodeSetInt func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnNodeSetInt, handle, "iec_node_set_int")
```

#### `iec_node_get_int`

作用：读有符号整数叶子

```go
// 作用：读有符号整数叶子
var fnNodeGetInt func(unsafe.Pointer, *int32) int32
purego.RegisterLibFunc(&fnNodeGetInt, handle, "iec_node_get_int")
```

#### `iec_node_set_int128`

作用：写 INT128 叶子；be 为 16 字节大端补码

```go
// 作用：写 INT128 叶子；be 为 16 字节大端补码
var fnNodeSetInt128 func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeSetInt128, handle, "iec_node_set_int128")
```

#### `iec_node_get_int128`

作用：读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE

```go
// 作用：读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE
var fnNodeGetInt128 func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeGetInt128, handle, "iec_node_get_int128")
```

#### `iec_node_set_uint128`

作用：写 INT128U 叶子；be 为 16 字节无符号大端

```go
// 作用：写 INT128U 叶子；be 为 16 字节无符号大端
var fnNodeSetUInt128 func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeSetUInt128, handle, "iec_node_set_uint128")
```

#### `iec_node_get_uint128`

作用：读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE

```go
// 作用：读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE
var fnNodeGetUInt128 func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeGetUInt128, handle, "iec_node_get_uint128")
```

#### `iec_node_set_float`

作用：写浮点叶子

```go
// 作用：写浮点叶子
var fnNodeSetFloat func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnNodeSetFloat, handle, "iec_node_set_float")
```

#### `iec_node_get_float`

作用：读浮点叶子

```go
// 作用：读浮点叶子
var fnNodeGetFloat func(unsafe.Pointer, *float32) int32
purego.RegisterLibFunc(&fnNodeGetFloat, handle, "iec_node_get_float")
```

#### `iec_node_set_bitstr`

作用：写位串叶子；bit 0 是第一个发出去的位

```go
// 作用：写位串叶子；bit 0 是第一个发出去的位
var fnNodeSetBitstr func(unsafe.Pointer, uint32, int32) int32
purego.RegisterLibFunc(&fnNodeSetBitstr, handle, "iec_node_set_bitstr")
```

#### `iec_node_get_bitstr`

作用：读位串叶子

```go
// 作用：读位串叶子
var fnNodeGetBitstr func(unsafe.Pointer, *int32, *int32) int32
purego.RegisterLibFunc(&fnNodeGetBitstr, handle, "iec_node_get_bitstr")
```

#### `iec_node_set_bitstr_bytes`

作用：写任意长度位串；bit0 在第一字节最高位

```go
var fnNodeSetBitstrBytes func(unsafe.Pointer, unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnNodeSetBitstrBytes, handle, "iec_node_set_bitstr_bytes")
```

#### `iec_node_get_bitstr_bytes`

作用：读任意长度位串到字节缓冲

```go
var fnNodeGetBitstrBytes func(unsafe.Pointer, unsafe.Pointer, uintptr, *int32) int32
purego.RegisterLibFunc(&fnNodeGetBitstrBytes, handle, "iec_node_get_bitstr_bytes")
```

#### `iec_node_set_vis`

作用：写可见字符串叶子（只保存指针，调用方保证寿命）

```go
// 作用：写可见字符串叶子（只保存指针，调用方保证寿命）
var fnNodeSetVis func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnNodeSetVis, handle, "iec_node_set_vis")
```

#### `iec_node_vis`

作用：读可见字符串叶子

```go
// 作用：读可见字符串叶子
var fnNodeVis func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnNodeVis, handle, "iec_node_vis")
```

#### `iec_node_set_octet`

作用：写八位组叶子（OctetN、orIdent、Owner）

```go
// 作用：写八位组叶子（OctetN、orIdent、Owner）
var fnNodeSetOctet func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnNodeSetOctet, handle, "iec_node_set_octet")
```

#### `iec_node_get_octet`

作用：读八位组叶子

```go
// 作用：读八位组叶子
var fnNodeGetOctet func(unsafe.Pointer, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnNodeGetOctet, handle, "iec_node_get_octet")
```

#### `iec_node_set_utc`

作用：写 UTC 时间叶子（8 字节）

```go
// 作用：写 UTC 时间叶子（8 字节）
var fnNodeSetUtc func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeSetUtc, handle, "iec_node_set_utc")
```

#### `iec_node_get_utc`

作用：读 UTC 时间叶子到 8 字节缓冲

```go
// 作用：读 UTC 时间叶子到 8 字节缓冲
var fnNodeGetUtc func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeGetUtc, handle, "iec_node_get_utc")
```

#### `iec_node_set_quality`

作用：写 13 位品质，并同步同级名为 q 的位串

```go
// 作用：写 13 位品质，并同步同级名为 q 的位串
var fnNodeSetQuality func(unsafe.Pointer, uint16) int32
purego.RegisterLibFunc(&fnNodeSetQuality, handle, "iec_node_set_quality")
```

#### `iec_node_get_quality`

作用：读 13 位品质

```go
// 作用：读 13 位品质
var fnNodeGetQuality func(unsafe.Pointer, *uint16) int32
purego.RegisterLibFunc(&fnNodeGetQuality, handle, "iec_node_get_quality")
```

#### `iec_node_set_qbit`

作用：置或清品质位；on 非 0 置位，0 清位

```go
// 作用：置或清品质位；on 非 0 置位，0 清位
var fnNodeSetQbit func(unsafe.Pointer, uint16, int32) int32
purego.RegisterLibFunc(&fnNodeSetQbit, handle, "iec_node_set_qbit")
```

#### `iec_node_substitute_bool`

作用：用布尔值取代叶子；enabled 非 0 时 get 返回取代值

```go
// 作用：用布尔值取代叶子；enabled 非 0 时 get 返回取代值
var fnNodeSubstituteBool func(unsafe.Pointer, int32, int32, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteBool, handle, "iec_node_substitute_bool")
```

#### `iec_node_substitute_utc`

作用：用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值

```go
// 作用：用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值
var fnNodeSubstituteUtc func(unsafe.Pointer, int32, *byte, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteUtc, handle, "iec_node_substitute_utc")
```

#### `iec_node_substitute_int128`

```go
purego.RegisterLibFunc(&fnNodeSubstituteInt128, handle, "iec_node_substitute_int128")
```

#### `iec_node_substitute_int64`

作用：用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值

```go
// 作用：用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值
var fnNodeSubstituteInt64 func(unsafe.Pointer, int32, int64, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteInt64, handle, "iec_node_substitute_int64")
```

#### `iec_node_substitute_uint128`

```go
purego.RegisterLibFunc(&fnNodeSubstituteUint128, handle, "iec_node_substitute_uint128")
```

#### `iec_node_substitute_uint64`

作用：用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值

```go
// 作用：用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值
var fnNodeSubstituteUint64 func(unsafe.Pointer, int32, uint64, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteUint64, handle, "iec_node_substitute_uint64")
```

#### `iec_node_substitute_double`

作用：用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值

```go
// 作用：用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值
var fnNodeSubstituteDouble func(unsafe.Pointer, int32, float64, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteDouble, handle, "iec_node_substitute_double")
```

#### `iec_node_substitute_octet`

作用：用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值

```go
// 作用：用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值
var fnNodeSubstituteOctet func(unsafe.Pointer, int32, *byte, uintptr, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteOctet, handle, "iec_node_substitute_octet")
```

#### `iec_node_substitute_bitstr`

作用：用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值

```go
// 作用：用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值
var fnNodeSubstituteBitstr func(unsafe.Pointer, int32, uint32, int32, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteBitstr, handle, "iec_node_substitute_bitstr")
```

#### `iec_node_substitute_bitstr_bytes`

作用：用任意长度位串取代叶子

```go
var fnNodeSubstituteBitstrBytes func(unsafe.Pointer, int32, unsafe.Pointer, int32, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteBitstrBytes, handle, "iec_node_substitute_bitstr_bytes")
```

#### `iec_node_substitute_utf8`

作用：用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值

```go
// 作用：用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值
var fnNodeSubstituteUtf8 func(unsafe.Pointer, int32, string, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteUtf8, handle, "iec_node_substitute_utf8")
```

#### `iec_node_transient`

作用：节点或其数据对象是否标了 SCL transient

```go
// 作用：节点或其数据对象是否标了 SCL transient
var fnNodeTransient func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeTransient, handle, "iec_node_transient")
```

### 控制与定值组（装置侧）

#### `iec_control_set_handler`

作用：安装控制挂钩；真正 Operate 时回调 fn

```go
// 作用：安装控制挂钩；真正 Operate 时回调 fn
var fnControlSetHandler func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
purego.RegisterLibFunc(&fnControlSetHandler, handle, "iec_control_set_handler")
```

#### `iec_control_select`

作用：Select：按 client_id 选择控制对象。对象带 stSeld 时置真。

```go
// 作用：Select：按 client_id 选择控制对象。对象带 stSeld 时置真。
var fnControlSelect func(unsafe.Pointer, string, uint32, int32, *int32) int32
purego.RegisterLibFunc(&fnControlSelect, handle, "iec_control_select")
```

#### `iec_control_operate`

作用：Operate：执行控制命令并改过程状态

```go
// 作用：Operate：执行控制命令并改过程状态
var fnControlOperate func(unsafe.Pointer, string, unsafe.Pointer, *int32) int32
purego.RegisterLibFunc(&fnControlOperate, handle, "iec_control_operate")
```

#### `iec_control_cancel`

作用：Cancel：解除该 client_id 的选择

```go
// 作用：Cancel：解除该 client_id 的选择
var fnControlCancel func(unsafe.Pointer, string, uint32, *int32) int32
purego.RegisterLibFunc(&fnControlCancel, handle, "iec_control_cancel")
```

#### `iec_control_cancel_cmd`

作用：带完整控制参数的 Cancel

```go
// 作用：带完整控制参数的 Cancel
var fnControlCancelCmd func(unsafe.Pointer, string, unsafe.Pointer, *int32) int32
purego.RegisterLibFunc(&fnControlCancelCmd, handle, "iec_control_cancel_cmd")
```

#### `iec_control_tick`

作用：清过期选择；now_ms 是单调毫秒

```go
// 作用：清过期选择；now_ms 是单调毫秒
var fnControlTick func(unsafe.Pointer, uint32)
purego.RegisterLibFunc(&fnControlTick, handle, "iec_control_tick")
```

#### `iec_sg_select_active`

作用：切换激活定值组，sg 从 1 起

```go
// 作用：切换激活定值组，sg 从 1 起
var fnSgSelectActive func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSgSelectActive, handle, "iec_sg_select_active")
```

#### `iec_sg_select_edit`

作用：选择编辑定值组，sg 从 1 起

```go
// 作用：选择编辑定值组，sg 从 1 起
var fnSgSelectEdit func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSgSelectEdit, handle, "iec_sg_select_edit")
```

#### `iec_sg_set_bool`

作用：把布尔定值写入当前编辑组

```go
// 作用：把布尔定值写入当前编辑组
var fnSgSetBool func(unsafe.Pointer, string, int32) int32
purego.RegisterLibFunc(&fnSgSetBool, handle, "iec_sg_set_bool")
```

#### `iec_sg_confirm`

作用：确认编辑组，随后切换激活组才读到新值

```go
// 作用：确认编辑组，随后切换激活组才读到新值
var fnSgConfirm func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgConfirm, handle, "iec_sg_confirm")
```

#### `iec_sg_get_bool`

作用：读当前激活组的布尔定值

```go
// 作用：读当前激活组的布尔定值
var fnSgGetBool func(unsafe.Pointer, string, *int32) int32
purego.RegisterLibFunc(&fnSgGetBool, handle, "iec_sg_get_bool")
```

#### `iec_sg_active`

作用：读当前激活定值组号

```go
// 作用：读当前激活定值组号
var fnSgActive func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgActive, handle, "iec_sg_active")
```

#### `iec_sg_edit`

作用：读当前编辑定值组号；0 表示没有编辑组

```go
// 作用：读当前编辑定值组号；0 表示没有编辑组
var fnSgEdit func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgEdit, handle, "iec_sg_edit")
```

#### `iec_sg_count`

作用：读定值组个数 NumOfSG

```go
// 作用：读定值组个数 NumOfSG
var fnSgCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgCount, handle, "iec_sg_count")
```

#### `iec_sg_last_act`

作用：读最近一次切换激活组的时刻 LActTm

```go
// 作用：读最近一次切换激活组的时刻 LActTm
var fnSgLastAct func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnSgLastAct, handle, "iec_sg_last_act")
```

#### `iec_sg_reserve`

作用：Ed2.1 预留 SGCB，seconds 为秒数，<=0 释放

```go
// 作用：Ed2.1 预留 SGCB，seconds 为秒数，<=0 释放
var fnSgReserve func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnSgReserve, handle, "iec_sg_reserve")
```

#### `iec_sg_resv_tms`

作用：读 SGCB.ResvTms 剩余秒

```go
// 作用：读 SGCB.ResvTms 剩余秒
var fnSgResvTms func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgResvTms, handle, "iec_sg_resv_tms")
```

#### `iec_sgcb_info`

作用：装置侧读定值组控制块当前各属性

```go
// 作用：装置侧读定值组控制块当前各属性
var fnSgcbInfo func(unsafe.Pointer, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgcbInfo, handle, "iec_sgcb_info")
// 已封装：m.SgcbInfo(info)
```

#### `iec_sg_resv_owner`

作用：读预留 SGCB 的客户端编号；未预留为 0

```go
// 作用：读预留 SGCB 的客户端编号；未预留为 0
var fnSgResvOwner func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgResvOwner, handle, "iec_sg_resv_owner")
```

### 报告（装置侧）

#### `iec_report_count`

作用：模型里报告控制块实例个数

```go
// 作用：第 index 个报告实例的标识字符串
var fnReportCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnReportCount, handle, "iec_report_count")
// 已封装：m.ReportCount()
```

#### `iec_report_id`

作用：第 index 个报告实例的标识字符串

```go
// 作用：第 index 个报告实例的标识字符串
var fnReportId func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnReportId, handle, "iec_report_id")
```

#### `iec_report_item`

作用：第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name

```go
// 作用：第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name
var fnReportItem func(unsafe.Pointer, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnReportItem, handle, "iec_report_item")
// 已封装：m.ReportItem(i)
```

#### `iec_report_datset`

作用：第 index 个报告实例的 DatSet（SCL datSet 名）

```go
// 作用：第 index 个报告实例的 DatSet（SCL datSet 名）
var fnReportDatset func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnReportDatset, handle, "iec_report_datset")
// 已封装：m.ReportDatset(i)
```

#### `iec_report_conf_rev`

作用：第 index 个报告实例的 ConfRev

```go
// 作用：第 index 个报告实例的 ConfRev
var fnReportConfRev func(unsafe.Pointer, int32) uint32
purego.RegisterLibFunc(&fnReportConfRev, handle, "iec_report_conf_rev")
// 已封装：m.ReportConfRev(i)
```

#### `iec_report_buffered`

作用：该实例是否缓冲报告（缓冲为 1，非缓冲为 0）

```go
// 作用：该实例是否缓冲报告（缓冲为 1，非缓冲为 0）
var fnReportBuffered func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnReportBuffered, handle, "iec_report_buffered")
```

#### `iec_report_enable`

作用：使能或禁止该报告实例，并记下 client_id

```go
// 作用：使能或禁止该报告实例，并记下 client_id
var fnReportEnable func(unsafe.Pointer, int32, int32, uint32) int32
purego.RegisterLibFunc(&fnReportEnable, handle, "iec_report_enable")
```

#### `iec_report_enabled`

作用：第 index 个报告实例是否已使能

```go
// 作用：第 index 个报告实例是否已使能
var fnReportEnabled func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnReportEnabled, handle, "iec_report_enabled")
// 已封装：m.ReportEnabled(i)
```

#### `iec_report_info`

作用：装置侧读第 index 个报告实例当前各属性

```go
// 作用：装置侧读第 index 个报告实例当前各属性
var fnReportInfo func(unsafe.Pointer, int32, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnReportInfo, handle, "iec_report_info")
// 已封装：m.ReportInfo(i, info)
```

#### `iec_report_set_optflds`

作用：装置侧写报告可选字段；已使能时失败

```go
var fnReportSetOptflds func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnReportSetOptflds, handle, "iec_report_set_optflds")
// 已封装：m.ReportSetOptflds(i, bits)
```

#### `iec_report_set_trgops`

作用：装置侧写报告触发条件；已使能时失败

```go
var fnReportSetTrgops func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnReportSetTrgops, handle, "iec_report_set_trgops")
// 已封装：m.ReportSetTrgops(i, bits)
```

#### `iec_report_set_buftm`

作用：装置侧写报告缓冲等待时间；已使能时失败

```go
var fnReportSetBuftm func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnReportSetBuftm, handle, "iec_report_set_buftm")
// 已封装：m.ReportSetBuftm(i, ms)
```

#### `iec_report_set_intgpd`

作用：装置侧写报告完整性周期；已使能时失败

```go
var fnReportSetIntgpd func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnReportSetIntgpd, handle, "iec_report_set_intgpd")
// 已封装：m.ReportSetIntgpd(i, ms)
```

#### `iec_report_set_rptid`

作用：装置侧写报告标识；已使能时失败

```go
var fnReportSetRptid func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnReportSetRptid, handle, "iec_report_set_rptid")
// 已封装：m.ReportSetRptid(i, rptid)
```

#### `iec_report_set_datset`

作用：装置侧改报告数据集；已使能时失败

```go
var fnReportSetDatset func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnReportSetDatset, handle, "iec_report_set_datset")
// 已封装：m.ReportSetDatset(i, datset)
```

#### `iec_report_reserve`

作用：装置侧预留报告实例

```go
var fnReportReserve func(unsafe.Pointer, int32, int32, uint32) int32
purego.RegisterLibFunc(&fnReportReserve, handle, "iec_report_reserve")
// 已封装：m.ReportReserve(i, resvTms, clientID)
```

#### `iec_report_reserved`

作用：读报告预留

```go
var fnReportReserved func(unsafe.Pointer, int32, *int32) int32
purego.RegisterLibFunc(&fnReportReserved, handle, "iec_report_reserved")
// 已封装：m.ReportReserved(i)
```

#### `iec_report_set_segment_max`

作用：设置一条分段报告的内容上限字节数，0 用缺省 900

```go
// 作用：设置一条分段报告的内容上限字节数，0 用缺省 900
var fnReportSetSegmentMax func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnReportSetSegmentMax, handle, "iec_report_set_segment_max")
```

#### `iec_report_gi`

作用：对该报告实例发总召唤

```go
// 作用：对该报告实例发总召唤
var fnReportGi func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnReportGi, handle, "iec_report_gi")
```

#### `iec_report_buffered_count`

作用：该实例缓冲里尚未取出的报告条数

```go
// 作用：关掉报告缓冲等待窗口，并按完整性周期发出全数据报告
var fnReportBufferedCount func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnReportBufferedCount, handle, "iec_report_buffered_count")
```

#### `iec_report_tick`

作用：关掉报告缓冲等待窗口，并按完整性周期发出全数据报告

```go
// 作用：关掉报告缓冲等待窗口，并按完整性周期发出全数据报告
var fnReportTick func(unsafe.Pointer, uint32)
purego.RegisterLibFunc(&fnReportTick, handle, "iec_report_tick")
```

#### `iec_report_encode`

作用：取出一条报告编码到调用方缓冲区

```go
// 作用：取出一条报告编码到调用方缓冲区
var fnReportEncode func(unsafe.Pointer, int32, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnReportEncode, handle, "iec_report_encode")
```

#### `iec_report_encode_mms`

作用：取出一条报告并套进 MMS 信息报告（变量表名 RPT）

```go
// 作用：把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告
var fnReportEncodeMms func(unsafe.Pointer, int32, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnReportEncodeMms, handle, "iec_report_encode_mms")
```

#### `iec_report_head_entry`

作用：把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告

```go
// 作用：把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告
var fnReportHeadEntry func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnReportHeadEntry, handle, "iec_report_head_entry")
```

#### `iec_report_sync`

作用：丢掉条目标识不大于 id 的已缓存报告

```go
// 作用：丢掉条目标识不大于 id 的已缓存报告
var fnReportSync func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnReportSync, handle, "iec_report_sync")
```

#### `iec_report_purge`

作用：清空这个报告实例的缓冲

```go
// 作用：清空这个报告实例的缓冲
var fnReportPurge func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnReportPurge, handle, "iec_report_purge")
```

### GOOSE

#### `iec_goose_set_hook`

作用：安装 GOOSE 发帧挂钩；钩子收到完整以太网帧（0x88B8）

```go
// 作用：安装 GOOSE 发帧挂钩；钩子收到完整以太网帧（0x88B8）
var fnGooseSetHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
purego.RegisterLibFunc(&fnGooseSetHook, handle, "iec_goose_set_hook")
```

#### `iec_goose_count`

作用：模型里 GOOSE 控制块个数

```go
// 作用：按心跳间隔推进 GOOSE 重传
var fnGooseCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnGooseCount, handle, "iec_goose_count")
// 已封装：m.GooseCount()
```

#### `iec_goose_id`

作用：第 index 个 GoCB 的 GoID

```go
// 作用：第 index 个 GoCB 的 GoID
var fnGooseId func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnGooseId, handle, "iec_goose_id")
// 已封装：m.GooseId(i)
```

#### `iec_goose_item`

作用：第 index 个 GoCB 的 MMS 名 LN$GO$name

```go
// 作用：第 index 个 GoCB 的 MMS 名 LN$GO$name
var fnGooseItem func(unsafe.Pointer, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnGooseItem, handle, "iec_goose_item")
// 已封装：m.GooseItem(i)
```

#### `iec_goose_datset`

作用：第 index 个 GoCB 的 DatSet（SCL datSet 名）

```go
// 作用：第 index 个 GoCB 的 DatSet（SCL datSet 名）
var fnGooseDatset func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnGooseDatset, handle, "iec_goose_datset")
// 已封装：m.GooseDatset(i)
```

#### `iec_goose_conf_rev`

作用：第 index 个 GoCB 的 ConfRev

```go
// 作用：第 index 个 GoCB 的 ConfRev
var fnGooseConfRev func(unsafe.Pointer, int32) uint32
purego.RegisterLibFunc(&fnGooseConfRev, handle, "iec_goose_conf_rev")
// 已封装：m.GooseConfRev(i)
```

#### `iec_goose_tick`

作用：按心跳间隔推进 GOOSE 重传。成员为空或编码失败时本帧不发出。

```go
// 作用：按心跳间隔推进 GOOSE 重传
var fnGooseTick func(unsafe.Pointer, uint32)
purego.RegisterLibFunc(&fnGooseTick, handle, "iec_goose_tick")
```

#### `iec_goose_enable`

作用：装置侧打开或关闭 GOOSE 发布

```go
// 作用：装置侧打开或关闭 GOOSE 发布
var fnGooseEnable func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnGooseEnable, handle, "iec_goose_enable")
```

#### `iec_goose_enabled`

作用：第 index 个 GoCB 是否正在发布

```go
// 作用：第 index 个 GoCB 是否正在发布
var fnGooseEnabled func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnGooseEnabled, handle, "iec_goose_enabled")
// 已封装：m.GooseEnabled(i)
```

#### `iec_goose_st_num`

作用：第 index 个 GoCB 当前 stNum

```go
// 作用：第 index 个 GoCB 当前 stNum
var fnGooseStNum func(unsafe.Pointer, int32) uint32
purego.RegisterLibFunc(&fnGooseStNum, handle, "iec_goose_st_num")
// 已封装：m.GooseStNum(i)
```

#### `iec_goose_sq_num`

作用：第 index 个 GoCB 当前 sqNum

```go
// 作用：第 index 个 GoCB 当前 sqNum
var fnGooseSqNum func(unsafe.Pointer, int32) uint32
purego.RegisterLibFunc(&fnGooseSqNum, handle, "iec_goose_sq_num")
// 已封装：m.GooseSqNum(i)
```

#### `iec_goose_info`

作用：装置侧读第 index 个 GoCB 当前各属性

```go
// 作用：装置侧读第 index 个 GoCB 当前各属性
var fnGooseInfo func(unsafe.Pointer, int32, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnGooseInfo, handle, "iec_goose_info")
// 已封装：m.GooseInfo(i, info)
```

#### `iec_goose_set_min_ms`

作用：装置侧写 GOOSE 最短重传间隔；正在发布时失败

```go
var fnGooseSetMinMs func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnGooseSetMinMs, handle, "iec_goose_set_min_ms")
// 已封装：m.GooseSetMinMs(i, ms)
```

#### `iec_goose_set_max_ms`

作用：装置侧写 GOOSE 心跳间隔；正在发布时失败

```go
var fnGooseSetMaxMs func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnGooseSetMaxMs, handle, "iec_goose_set_max_ms")
// 已封装：m.GooseSetMaxMs(i, ms)
```

#### `iec_goose_set_id`

作用：装置侧写 GoID；正在发布时失败

```go
var fnGooseSetId func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnGooseSetId, handle, "iec_goose_set_id")
// 已封装：m.GooseSetId(i, goid)
```

#### `iec_goose_set_datset`

作用：装置侧改 GOOSE 数据集；正在发布时失败

```go
var fnGooseSetDatset func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnGooseSetDatset, handle, "iec_goose_set_datset")
// 已封装：m.GooseSetDatset(i, datset)
```

#### `iec_goose_set_sec`

作用：设置 GOOSE 62351-6 密钥；AES-GCM 同时加密 APDU；alg 为 0 关闭

```go
var fnGooseSetSec func(unsafe.Pointer, int32, *byte, uintptr, uint32) int32
purego.RegisterLibFunc(&fnGooseSetSec, handle, "iec_goose_set_sec")
```

#### `iec_goose_set_sec_next`

作用：登记 GOOSE 62351-6 下一把密钥；alg 为 0 清除

```go
var fnGooseSetSecNext func(unsafe.Pointer, int32, *byte, uintptr, uint32) int32
purego.RegisterLibFunc(&fnGooseSetSecNext, handle, "iec_goose_set_sec_next")
```

#### `iec_goose_decode`

作用：解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员

```go
// 作用：解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员
var fnGooseDecode func(*byte, uintptr, []byte, uintptr, *int32, *int32, *int32, *int32) int32
purego.RegisterLibFunc(&fnGooseDecode, handle, "iec_goose_decode")
```

#### `iec_goose_alldata`

作用：取出 GOOSE 帧里全部数据成员

```go
// 作用：取出 GOOSE 帧里全部数据成员
var fnGooseAlldata func(*byte, uintptr, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnGooseAlldata, handle, "iec_goose_alldata")
```

#### `iec_goose_apply`

作用：按 goID 把 GOOSE allData 写入模型数据集和 ExtRef

```go
// 作用：按 goID 把 GOOSE allData 写入模型数据集和 ExtRef
var fnGooseApply func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnGooseApply, handle, "iec_goose_apply")
```

#### `iec_goose_live`

作用：订阅侧：该 GoCB 最近一帧是否仍在 timeAllowedtoLive 内

```go
// 作用：取出采样值帧里的采样数据块
var fnGooseLive func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnGooseLive, handle, "iec_goose_live")
```

#### `iec_goose_phyaddr`

作用：读 GoCB.DstAddress（PHYCOMADDR）

```go
// 作用：读 GoCB.DstAddress（PHYCOMADDR）
var fnGoosePhyaddr func(unsafe.Pointer, int32, *byte, *byte, *uint16, *uint16) int32
purego.RegisterLibFunc(&fnGoosePhyaddr, handle, "iec_goose_phyaddr")
```

#### `iec_goose_set_phyaddr`

作用：写 GoCB.DstAddress；正在发布时失败

```go
// 作用：写 GoCB.DstAddress；正在发布时失败
var fnGooseSetPhyaddr func(unsafe.Pointer, int32, *byte, uint8, uint16, uint16) int32
purego.RegisterLibFunc(&fnGooseSetPhyaddr, handle, "iec_goose_set_phyaddr")
```

### 采样值

#### `iec_sv_alldata`

作用：取出采样值帧里的采样数据块

```go
// 作用：取出采样值帧里的采样数据块
var fnSvAlldata func(*byte, uintptr, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnSvAlldata, handle, "iec_sv_alldata")
```

#### `iec_sv_set_hook`

作用：安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）

```go
// 作用：安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）
var fnSvSetHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
purego.RegisterLibFunc(&fnSvSetHook, handle, "iec_sv_set_hook")
```

#### `iec_sv_count`

作用：模型里采样值控制块个数

```go
// 作用：模型里采样值控制块个数
var fnSvCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSvCount, handle, "iec_sv_count")
// 已封装：m.SvCount()
```

#### `iec_sv_id`

作用：第 index 个 SvCB 的 svID

```go
// 作用：第 index 个 SvCB 的 svID
var fnSvId func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnSvId, handle, "iec_sv_id")
// 已封装：m.SvId(i)
```

#### `iec_sv_item`

作用：第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name

```go
// 作用：第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name
var fnSvItem func(unsafe.Pointer, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnSvItem, handle, "iec_sv_item")
// 已封装：m.SvItem(i)
```

#### `iec_sv_datset`

作用：第 index 个 SvCB 的 DatSet（SCL datSet 名）

```go
// 作用：第 index 个 SvCB 的 DatSet（SCL datSet 名）
var fnSvDatset func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnSvDatset, handle, "iec_sv_datset")
// 已封装：m.SvDatset(i)
```

#### `iec_sv_conf_rev`

作用：第 index 个 SvCB 的 ConfRev

```go
// 作用：第 index 个 SvCB 的 ConfRev
var fnSvConfRev func(unsafe.Pointer, int32) uint32
purego.RegisterLibFunc(&fnSvConfRev, handle, "iec_sv_conf_rev")
// 已封装：m.SvConfRev(i)
```

#### `iec_sv_set_92le`

作用：打开或关闭 9-2LE 整数通道打包

```go
// 作用：打开或关闭 9-2LE 整数通道打包
var fnSvSet92Le func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnSvSet92Le, handle, "iec_sv_set_92le")
```

#### `iec_sv_92le_pack`

作用：把电流电压和品质打成 9-2LE 采样块

```go
// 作用：把电流电压和品质打成 9-2LE 采样块
var fnSv92LePack func(*int32, *int32, int32, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnSv92LePack, handle, "iec_sv_92le_pack")
```

#### `iec_sv_92le_get`

作用：从 9-2LE 采样块取出第 ch 通道的幅值和品质

```go
// 作用：从 9-2LE 采样块取出第 ch 通道的幅值和品质
var fnSv92LeGet func(*byte, uintptr, int32, *int32, *int32) int32
purego.RegisterLibFunc(&fnSv92LeGet, handle, "iec_sv_92le_get")
```

#### `iec_sv_publish`

作用：发布该 SvCB 当前采样队列为一帧以太网。数据集成员为空或打包失败时返回错误。

```go
// 作用：发布该 SvCB 当前采样队列为一帧以太网
var fnSvPublish func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvPublish, handle, "iec_sv_publish")
```

#### `iec_sv_set_sec`

作用：设置采样值 62351-6 密钥；AES-GCM 同时加密 APDU；参数与 iec_goose_set_sec 相同

```go
var fnSvSetSec func(unsafe.Pointer, int32, *byte, uintptr, uint32) int32
purego.RegisterLibFunc(&fnSvSetSec, handle, "iec_sv_set_sec")
```

#### `iec_sv_set_sec_next`

作用：登记采样值 62351-6 下一把密钥；参数与 iec_sv_set_sec 相同

```go
var fnSvSetSecNext func(unsafe.Pointer, int32, *byte, uintptr, uint32) int32
purego.RegisterLibFunc(&fnSvSetSecNext, handle, "iec_sv_set_sec_next")
```

#### `iec_sv_enable`

作用：装置侧打开或关闭采样值发布

```go
// 作用：装置侧打开或关闭采样值发布
var fnSvEnable func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnSvEnable, handle, "iec_sv_enable")
```

#### `iec_sv_enabled`

作用：第 index 个 SvCB 是否正在发布

```go
// 作用：第 index 个 SvCB 是否正在发布
var fnSvEnabled func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvEnabled, handle, "iec_sv_enabled")
// 已封装：m.SvEnabled(i)
```

#### `iec_sv_smp_cnt`

作用：第 index 个 SvCB 当前 smpCnt

```go
// 作用：第 index 个 SvCB 当前 smpCnt
var fnSvSmpCnt func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvSmpCnt, handle, "iec_sv_smp_cnt")
// 已封装：m.SvSmpCnt(i)
```

#### `iec_sv_smp_rate`

作用：第 index 个 SvCB 的 SmpRate

```go
// 作用：第 index 个 SvCB 的 SmpRate
var fnSvSmpRate func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvSmpRate, handle, "iec_sv_smp_rate")
// 已封装：m.SvSmpRate(i)
```

#### `iec_sv_smp_mod`

作用：第 index 个 SvCB 的 SmpMod（Ed1 返回 0）

```go
// 作用：第 index 个 SvCB 的 SmpMod
var fnSvSmpMod func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvSmpMod, handle, "iec_sv_smp_mod")
// 已封装：m.SvSmpMod(i)
```

#### `iec_sv_noasdu`

作用：第 index 个 SvCB 的 noASDU

```go
// 作用：第 index 个 SvCB 的 noASDU
var fnSvNoasdu func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvNoasdu, handle, "iec_sv_noasdu")
// 已封装：m.SvNoasdu(i)
```

#### `iec_sv_info`

作用：装置侧读第 index 个 SvCB 当前各属性

```go
// 作用：装置侧读第 index 个 SvCB 当前各属性
var fnSvInfo func(unsafe.Pointer, int32, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSvInfo, handle, "iec_sv_info")
// 已封装：m.SvInfo(i, info)
```

#### `iec_sv_set_smp_rate`

作用：装置侧写采样率；正在发布时失败

```go
var fnSvSetSmpRate func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnSvSetSmpRate, handle, "iec_sv_set_smp_rate")
// 已封装：m.SvSetSmpRate(i, rate)
```

#### `iec_sv_set_id`

作用：装置侧写 svID；正在发布时失败

```go
var fnSvSetId func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnSvSetId, handle, "iec_sv_set_id")
// 已封装：m.SvSetId(i, svid)
```

#### `iec_sv_set_smp_mod`

作用：装置侧写采样模式；Ed1 或正在发布时失败

```go
var fnSvSetSmpMod func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnSvSetSmpMod, handle, "iec_sv_set_smp_mod")
// 已封装：m.SvSetSmpMod(i, mod)
```

#### `iec_sv_set_smp_synch`

作用：装置侧写采样同步标识；正在发布时失败

```go
var fnSvSetSmpSynch func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnSvSetSmpSynch, handle, "iec_sv_set_smp_synch")
// 已封装：m.SvSetSmpSynch(i, synch)
```

#### `iec_sv_set_datset`

作用：装置侧改采样值数据集；正在发布时失败

```go
var fnSvSetDatset func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnSvSetDatset, handle, "iec_sv_set_datset")
// 已封装：m.SvSetDatset(i, datset)
```

#### `iec_sv_reserve`

作用：装置侧预留单播采样值；MSVCB 失败

```go
var fnSvReserve func(unsafe.Pointer, int32, int32, uint32) int32
purego.RegisterLibFunc(&fnSvReserve, handle, "iec_sv_reserve")
// 已封装：m.SvReserve(i, on, clientID)
```

#### `iec_sv_reserved`

作用：读单播采样值预留

```go
var fnSvReserved func(unsafe.Pointer, int32, *int32) int32
purego.RegisterLibFunc(&fnSvReserved, handle, "iec_sv_reserved")
// 已封装：m.SvReserved(i)
```

#### `iec_sv_decode`

作用：解开采样值以太网帧：采样标识、采样计数、采样内容

```go
// 作用：解开采样值以太网帧：采样标识、采样计数、采样内容
var fnSvDecode func(*byte, uintptr, []byte, uintptr, *uint16, *byte, *uintptr) int32
purego.RegisterLibFunc(&fnSvDecode, handle, "iec_sv_decode")
```

#### `iec_sv_apply`

作用：按 svID/APPID/confRev 把采样值写入匹配的 SvCB 数据集

```go
// 作用：按 svID/APPID/confRev 把采样值写入匹配的 SvCB 数据集
var fnSvApply func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnSvApply, handle, "iec_sv_apply")
```

#### `iec_sv_live`

作用：订阅侧：该 SvCB 最近一帧是否未超时（缺省 1 秒）

```go
// 作用：订阅侧：该 SvCB 最近一帧是否未超时（缺省 1 秒）
var fnSvLive func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvLive, handle, "iec_sv_live")
```

#### `iec_sv_phyaddr`

作用：读 SvCB.DstAddress（PHYCOMADDR）

```go
// 作用：读 SvCB.DstAddress（PHYCOMADDR）
var fnSvPhyaddr func(unsafe.Pointer, int32, *byte, *byte, *uint16, *uint16) int32
purego.RegisterLibFunc(&fnSvPhyaddr, handle, "iec_sv_phyaddr")
```

#### `iec_sv_set_phyaddr`

作用：写 SvCB.DstAddress；正在发布时失败

```go
// 作用：写 SvCB.DstAddress；正在发布时失败
var fnSvSetPhyaddr func(unsafe.Pointer, int32, *byte, uint8, uint16, uint16) int32
purego.RegisterLibFunc(&fnSvSetPhyaddr, handle, "iec_sv_set_phyaddr")
```

### 以太网组帧

#### `iec_eth_apdu`

作用：从以太网帧取出 APDU

```go
// 作用：从以太网帧取出 APDU
var fnEthApdu func(*byte, uintptr, int32, int32, int32, int32, uint16, uint16, uint16, *byte, uintptr, int32) unsafe.Pointer
purego.RegisterLibFunc(&fnEthApdu, handle, "iec_eth_apdu")
```

#### `iec_eth_find`

作用：按网卡名或索引打开以太网口

```go
// 作用：按网卡名或索引打开以太网口
var fnEthFind func(*byte, uintptr, uint16, *uintptr) int32
purego.RegisterLibFunc(&fnEthFind, handle, "iec_eth_find")
```

#### `iec_eth_apdu_body`

作用：从以太网帧取出 APDU 正文（去掉 9-2 头）

```go
// 作用：从以太网帧取出 APDU 正文（去掉 9-2 头）
var fnEthApduBody func(*byte, uintptr, uint16, *byte, *uintptr) int32
purego.RegisterLibFunc(&fnEthApduBody, handle, "iec_eth_apdu_body")
```

#### `iec_eth_92hdr`

作用：组 9-2 以太网头

```go
// 作用：组 9-2 以太网头
var fnEth92Hdr func(*byte, uintptr, uint16, *uint16, *int32) int32
purego.RegisterLibFunc(&fnEth92Hdr, handle, "iec_eth_92hdr")
```

#### `iec_eth_vlans`

作用：列出本机 VLAN 口

```go
// 作用：列出本机 VLAN 口
var fnEthVlans func(*byte, uintptr, *uint16, *uint16, *byte) int32
purego.RegisterLibFunc(&fnEthVlans, handle, "iec_eth_vlans")
```

#### `iec_eth_tci`

作用：组或解析 VLAN TCI

```go
// 作用：组或解析 VLAN TCI
var fnEthTci func(*byte, uintptr, *uint16, *uint16) int32
purego.RegisterLibFunc(&fnEthTci, handle, "iec_eth_tci")
```

#### `iec_eth_macs`

作用：列出本机以太网口 MAC

```go
// 作用：列出本机以太网口 MAC
var fnEthMacs func(*byte, uintptr, *byte, *byte) int32
purego.RegisterLibFunc(&fnEthMacs, handle, "iec_eth_macs")
```

#### `iec_parse_mac`

作用：把 MAC 文本解析成 6 字节

```go
// 作用：把 MAC 文本解析成 6 字节
var fnParseMac func(string, int32) int32
purego.RegisterLibFunc(&fnParseMac, handle, "iec_parse_mac")
```

#### `iec_parse_appid`

作用：把 APPID 文本解析成 16 位整数

```go
// 作用：把 APPID 文本解析成 16 位整数
var fnParseAppid func(string, *uint16) int32
purego.RegisterLibFunc(&fnParseAppid, handle, "iec_parse_appid")
```

### 进程内日志与文件

#### `iec_lcb_count`

作用：模型里日志控制块个数

```go
// 作用：模型里日志控制块个数
var fnLcbCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnLcbCount, handle, "iec_lcb_count")
// 已封装：m.LcbCount()
```

#### `iec_lcb_id`

作用：第 index 个 LCB 的 LogRef（SCL logName）

```go
// 作用：第 index 个 LCB 的 LogRef（SCL logName）
var fnLcbId func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnLcbId, handle, "iec_lcb_id")
// 已封装：m.LcbId(i)
```

#### `iec_lcb_item`

作用：第 index 个 LCB 的 MMS 名 LN$LG$name

```go
// 作用：第 index 个 LCB 的 MMS 名 LN$LG$name
var fnLcbItem func(unsafe.Pointer, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnLcbItem, handle, "iec_lcb_item")
// 已封装：m.LcbItem(i)
```

#### `iec_lcb_datset`

作用：第 index 个 LCB 的 DatSet（SCL datSet 名）

```go
// 作用：第 index 个 LCB 的 DatSet（SCL datSet 名）
var fnLcbDatset func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnLcbDatset, handle, "iec_lcb_datset")
// 已封装：m.LcbDatset(i)
```

#### `iec_lcb_enabled`

作用：第 index 个 LCB 是否记日志

```go
// 作用：第 index 个 LCB 是否记日志
var fnLcbEnabled func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnLcbEnabled, handle, "iec_lcb_enabled")
// 已封装：m.LcbEnabled(i)
```

#### `iec_lcb_enable`

作用：装置侧打开或关闭日志记录

```go
// 作用：装置侧打开或关闭日志记录
var fnLcbEnable func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnLcbEnable, handle, "iec_lcb_enable")
// 已封装：m.LcbEnable(i, enabled)
```

#### `iec_lcb_info`

作用：装置侧读第 index 个 LCB 当前各属性

```go
// 作用：装置侧读第 index 个 LCB 当前各属性
var fnLcbInfo func(unsafe.Pointer, int32, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnLcbInfo, handle, "iec_lcb_info")
// 已封装：m.LcbInfo(i, info)
```

#### `iec_lcb_set_trgops`

作用：装置侧写日志触发条件；正在记日志时失败

```go
var fnLcbSetTrgops func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnLcbSetTrgops, handle, "iec_lcb_set_trgops")
// 已封装：m.LcbSetTrgops(i, bits)
```

#### `iec_lcb_set_intgpd`

作用：装置侧写日志完整性周期；正在记日志时失败

```go
var fnLcbSetIntgpd func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnLcbSetIntgpd, handle, "iec_lcb_set_intgpd")
// 已封装：m.LcbSetIntgpd(i, ms)
```

#### `iec_lcb_set_buftm`

作用：装置侧写日志缓冲等待时间；正在记日志时失败。大于 0 时到点才写出。

```go
var fnLcbSetBuftm func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnLcbSetBuftm, handle, "iec_lcb_set_buftm")
// 已封装：m.LcbSetBuftm(i, ms)
```

#### `iec_lcb_set_datset`

作用：装置侧改日志数据集；正在记日志时失败

```go
var fnLcbSetDatset func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnLcbSetDatset, handle, "iec_lcb_set_datset")
// 已封装：m.LcbSetDatset(i, datset)
```

#### `iec_lcb_set_logref`

作用：装置侧写日志引用；正在记日志时失败

```go
var fnLcbSetLogref func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnLcbSetLogref, handle, "iec_lcb_set_logref")
// 已封装：m.LcbSetLogref(i, logref)
```

#### `iec_lcb_set_optflds`

作用：装置侧写日志可选字段；正在记日志时失败

```go
var fnLcbSetOptflds func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnLcbSetOptflds, handle, "iec_lcb_set_optflds")
// 已封装：m.LcbSetOptflds(i, bits)
```

#### `iec_log_write`

作用：向指定进程内日志追加一条文本。时间是 Unix 秒。

```go
// 作用：向指定进程内日志追加一条文本。时间是 Unix 秒。
var fnLogWrite func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnLogWrite, handle, "iec_log_write")
```

#### `iec_log_count`

作用：读指定进程内日志当前条数

```go
// 作用：读指定进程内日志当前条数
var fnLogCount func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnLogCount, handle, "iec_log_count")
```

#### `iec_log_status`

作用：装置侧 Journal 状态

```go
purego.RegisterLibFunc(&fnLogStatus, handle, "iec_log_status")
// 已封装：m.LogStatus(name)
```

#### `iec_file_add`

作用：向模型加入一份进程内文件副本

```go
// 作用：向模型加入一份进程内文件副本
var fnFileAdd func(unsafe.Pointer, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnFileAdd, handle, "iec_file_add")
```

#### `iec_file_get`

作用：按文件名取出进程内文件内容和长度

```go
// 作用：按文件名取出进程内文件内容和长度
var fnFileGet func(unsafe.Pointer, string, *byte, *uintptr) int32
purego.RegisterLibFunc(&fnFileGet, handle, "iec_file_get")
```

#### `iec_file_delete`

作用：删除模型里的进程内文件

```go
// 作用：删除模型里的进程内文件
var fnFileDelete func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnFileDelete, handle, "iec_file_delete")
```

#### `iec_file_rename`

作用：给进程内文件改名（from 旧名，to 新名）

```go
// 作用：给进程内文件改名（from 旧名，to 新名）
var fnFileRename func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnFileRename, handle, "iec_file_rename")
```

#### `iec_log_read`

作用：装置侧读全部日志注解

```go
var fnLogRead func(unsafe.Pointer, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnLogRead, handle, "iec_log_read")
// 已封装：m.LogRead(name)
```

#### `iec_log_clear`

作用：装置侧 initializeJournal

```go
var fnLogClear func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnLogClear, handle, "iec_log_clear")
// 已封装：m.LogClear(name)
```

#### `iec_file_dir`

作用：进程内文件目录

```go
var fnFileDir func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnFileDir, handle, "iec_file_dir")
// 已封装：m.FileDir()
```

### 运行时 tick

#### `iec_runtime_tick`

作用：推进控制超时、报告周期和 GOOSE 重传

```go
// 作用：推进控制超时、报告周期和 GOOSE 重传
var fnRuntimeTick func(unsafe.Pointer, uint32)
purego.RegisterLibFunc(&fnRuntimeTick, handle, "iec_runtime_tick")
```

### MMS 服务端

#### `iec_server_create`

作用：按模型创建 MMS 服务端，失败返回空

```go
// 作用：按模型创建 MMS 服务端，失败返回空
var fnServerCreate func(unsafe.Pointer) unsafe.Pointer
purego.RegisterLibFunc(&fnServerCreate, handle, "iec_server_create")
```

#### `iec_server_destroy`

作用：关闭监听并释放服务端

```go
// 作用：关闭监听并释放服务端
var fnServerDestroy func(unsafe.Pointer)
purego.RegisterLibFunc(&fnServerDestroy, handle, "iec_server_destroy")
```

#### `iec_server_listen`

作用：绑定 IP/端口开始监听；port 为 0 由系统分配

```go
// 作用：绑定 IP/端口开始监听；port 为 0 由系统分配
var fnServerListen func(unsafe.Pointer, string, uint16) int32
purego.RegisterLibFunc(&fnServerListen, handle, "iec_server_listen")
```

#### `iec_server_port`

作用：读实际监听端口

```go
// 作用：读实际监听端口
var fnServerPort func(unsafe.Pointer) uint16
purego.RegisterLibFunc(&fnServerPort, handle, "iec_server_port")
```

#### `iec_server_conn_count`

作用：已接受的 MMS 连接数（含尚未关联）

```go
// 作用：已接受的 MMS 连接数（含尚未关联）
var fnServerConnCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnServerConnCount, handle, "iec_server_conn_count")
```

#### `iec_server_set_max_conn`

作用：设置同时接受的 MMS 连接上限，夹在 1～IEC_MMS_ASSOC_MAX

```go
// 作用：设置同时接受的 MMS 连接上限，夹在 1～IEC_MMS_ASSOC_MAX
var fnServerSetMaxConn func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnServerSetMaxConn, handle, "iec_server_set_max_conn")
```

#### `iec_server_set_assoc_hook`

作用：安装关联建立/拆除通知；fn 为空则取消

```go
// 作用：安装关联建立/拆除通知；fn 为空则取消
var fnServerSetAssocHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
purego.RegisterLibFunc(&fnServerSetAssocHook, handle, "iec_server_set_assoc_hook")
```

#### `iec_server_set_keepalive`

作用：设置服务端 TCP 保活；idle_s 为 0 关闭

```go
// 作用：服务端在报文传输前先做加密握手
var fnServerSetKeepalive func(unsafe.Pointer, int32, int32, int32) int32
purego.RegisterLibFunc(&fnServerSetKeepalive, handle, "iec_server_set_keepalive")
```

#### `iec_server_set_tls`

作用：服务端在报文传输前先做加密握手。路径超长失败，不截断

```go
// 作用：服务端在报文传输前先做加密握手
var fnServerSetTls func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnServerSetTls, handle, "iec_server_set_tls")
```

#### `iec_server_set_tls_ca`

作用：双向 TLS：握手时要客户端证书

```go
var fnServerSetTlsCa func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnServerSetTlsCa, handle, "iec_server_set_tls_ca")
```

#### `iec_server_set_password`

作用：设置服务端 ACSE 口令；空串表示不要求认证。最长 255，超长失败，不截断

```go
// 作用：设置服务端 ACSE 口令；空串表示不要求认证
var fnServerSetPassword func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnServerSetPassword, handle, "iec_server_set_password")
```

#### `iec_server_set_acse_cert`

作用：IEC 62351-4：服务端 ACSE 证书

```go
var fnServerSetAcseCert func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnServerSetAcseCert, handle, "iec_server_set_acse_cert")
```

#### `iec_server_set_osi`

作用：设置服务端 COTP CC/AARE 用的 TSEL/SSEL/PSEL/AP-title

```go
// 作用：设置服务端 COTP CC/AARE 用的 TSEL/SSEL/PSEL/AP-title
var fnServerSetOsi func(unsafe.Pointer, string, string, string, string, int32) int32
purego.RegisterLibFunc(&fnServerSetOsi, handle, "iec_server_set_osi")
```

#### `iec_tls_supported`

作用：本构建是否能做 MMS TLS 客户端握手

```go
// 作用：本构建是否能做 MMS TLS 客户端握手
var fnTlsSupported func() int32
purego.RegisterLibFunc(&fnTlsSupported, handle, "iec_tls_supported")
```

#### `iec_server_poll`

作用：在调用线程处理一次套接字事件；timeout_ms 为 0 只扫一遍。报告编码失败时丢掉该条最旧缓冲。

```go
// 作用：在调用线程处理一次套接字事件；timeout_ms 为 0 只扫一遍
var fnServerPoll func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnServerPoll, handle, "iec_server_poll")
```

#### `iec_server_set_nonblock`

作用：服务端套接字非阻塞收包；缺省关闭。TLS 连接仍阻塞。

```go
// 作用：服务端套接字非阻塞收包；缺省关闭
purego.RegisterLibFunc(&IecServerSetNonblock, handle, "iec_server_set_nonblock")
```

#### `iec_server_nonblock`

作用：服务端是否按非阻塞收包。空句柄返回 0。

```go
// 作用：服务端是否按非阻塞收包
purego.RegisterLibFunc(&IecServerNonblock, handle, "iec_server_nonblock")
```

#### `iec_server_request_stop`

作用：请求停止 poll 循环

```go
// 作用：请求停止 poll 循环
var fnServerRequestStop func(unsafe.Pointer)
purego.RegisterLibFunc(&fnServerRequestStop, handle, "iec_server_request_stop")
```

#### `iec_server_running`

作用：服务端是否仍在运行

```go
// 作用：服务端是否仍在运行
var fnServerRunning func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnServerRunning, handle, "iec_server_running")
```

### MMS 客户端·连接与会话

#### `iec_client_set_keepalive`

作用：设置客户端 TCP 保活，与服务端同一套参数

```go
// 作用：把认证口令写入关联请求
var fnClientSetKeepalive func(unsafe.Pointer, int32, int32, int32) int32
purego.RegisterLibFunc(&fnClientSetKeepalive, handle, "iec_client_set_keepalive")
```

#### `iec_client_set_password`

作用：把认证口令写入关联请求。最长 255，超长失败，不截断

```go
// 作用：把认证口令写入关联请求
var fnClientSetPassword func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnClientSetPassword, handle, "iec_client_set_password")
```

#### `iec_client_set_acse_cert`

作用：IEC 62351-4：客户端 ACSE 证书

```go
var fnClientSetAcseCert func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientSetAcseCert, handle, "iec_client_set_acse_cert")
```

#### `iec_client_set_osi`

作用：设置传输层/会话层/表示层选择子和对象标题

```go
// 作用：设置传输层/会话层/表示层选择子和对象标题
var fnClientSetOsi func(unsafe.Pointer, string, string, string, string, int32) int32
purego.RegisterLibFunc(&fnClientSetOsi, handle, "iec_client_set_osi")
```

#### `iec_client_create`

作用：创建 MMS 客户端，失败返回空

```go
// 作用：创建 MMS 客户端，失败返回空
var fnClientCreate func() unsafe.Pointer
purego.RegisterLibFunc(&fnClientCreate, handle, "iec_client_create")
```

#### `iec_client_destroy`

作用：关闭连接并释放客户端

```go
// 作用：关闭连接并释放客户端
var fnClientDestroy func(unsafe.Pointer)
purego.RegisterLibFunc(&fnClientDestroy, handle, "iec_client_destroy")
```

#### `iec_client_connect`

作用：完成 TCP、COTP 和 MMS 关联

```go
// 作用：先做加密握手再完成关联
var fnClientConnect func(unsafe.Pointer, string, uint16, int32) int32
purego.RegisterLibFunc(&fnClientConnect, handle, "iec_client_connect")
```

#### `iec_client_connect_tls`

作用：先做加密握手再完成关联

```go
// 作用：先做加密握手再完成关联
var fnClientConnectTls func(unsafe.Pointer, string, uint16, int32, string) int32
purego.RegisterLibFunc(&fnClientConnectTls, handle, "iec_client_connect_tls")
```

#### `iec_client_set_tls`

作用：设置客户端证书，随后 connect_tls 送给对端

```go
var fnClientSetTls func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientSetTls, handle, "iec_client_set_tls")
```

#### `iec_client_max_pdu`

作用：关联协商的 MMS PDU 上限

```go
// 作用：关联协商的 MMS PDU 上限
var fnClientMaxPdu func(unsafe.Pointer) uint32
purego.RegisterLibFunc(&fnClientMaxPdu, handle, "iec_client_max_pdu")
```

#### `iec_client_outstanding`

作用：关联协商的未完成确认请求上限

```go
// 作用：关联协商的未完成确认请求上限
var fnClientOutstanding func(unsafe.Pointer) uint32
purego.RegisterLibFunc(&fnClientOutstanding, handle, "iec_client_outstanding")
```

#### `iec_client_read_report`

作用：读一条服务端主动送来的信息报告

```go
// 作用：读一条服务端主动送来的信息报告
var fnClientReadReport func(unsafe.Pointer, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientReadReport, handle, "iec_client_read_report")
```

#### `iec_client_close`

作用：关闭连接，不释放客户端对象

```go
// 作用：取消最近一次尚未完成的确认请求，连接仍可用
var fnClientClose func(unsafe.Pointer)
purego.RegisterLibFunc(&fnClientClose, handle, "iec_client_close")
```

#### `iec_client_cancel`

作用：取消最近一次尚未完成的确认请求，连接仍可用

```go
// 作用：取消最近一次尚未完成的确认请求，连接仍可用
var fnClientCancel func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientCancel, handle, "iec_client_cancel")
```

#### `iec_client_last_invoke`

作用：最近一次已发出确认请求的 invokeID；尚未发过为 0

```go
// 作用：最近一次已发出确认请求的 invokeID；尚未发过为 0
var fnClientLastInvoke func(unsafe.Pointer) uint32
purego.RegisterLibFunc(&fnClientLastInvoke, handle, "iec_client_last_invoke")
```

#### `iec_client_post_read`

作用：发出读请求但不收响应，占用一条 outstanding

```go
// 作用：发出读请求但不收响应，占用一条 outstanding
var fnClientPostRead func(unsafe.Pointer, *byte, *byte) int32
purego.RegisterLibFunc(&fnClientPostRead, handle, "iec_client_post_read")
```

#### `iec_client_post_write`

作用：发出写请求但不收响应，占用一条 outstanding

```go
var fnClientPostWrite func(unsafe.Pointer, *byte, *byte, *byte, uintptr) int32
purego.RegisterLibFunc(&fnClientPostWrite, handle, "iec_client_post_write")
```

#### `iec_client_wait_mms`

作用：收取一条 MMS PDU（配合 post_read / post_write）

```go
// 作用：收取一条 MMS PDU（配合 post_read / post_write）
var fnClientWaitMms func(unsafe.Pointer, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientWaitMms, handle, "iec_client_wait_mms")
```

#### `iec_client_set_nonblock`

作用：客户端套接字非阻塞收包；缺省关闭

```go
var fnClientSetNonblock func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientSetNonblock, handle, "iec_client_set_nonblock")
```

#### `iec_client_nonblock`

作用：客户端是否按非阻塞收包

```go
var fnClientNonblock func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientNonblock, handle, "iec_client_nonblock")
```

#### `iec_client_poll`

作用：非阻塞时扫一次套接字

```go
var fnClientPoll func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientPoll, handle, "iec_client_poll")
```

#### `iec_client_cancel_invoke`

作用：取消指定 invoke 的未完成确认请求

```go
// 作用：取消指定 invoke 的未完成确认请求
var fnClientCancelInvoke func(unsafe.Pointer, uint32) int32
purego.RegisterLibFunc(&fnClientCancelInvoke, handle, "iec_client_cancel_invoke")
```

#### `iec_trk_last`

作用：读出最近一次服务跟踪；没有记过时 service 为 IEC_TRK_NONE

```go
// 作用：强制中止关联，成功后不再发请求
var fnTrkLast func(unsafe.Pointer, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnTrkLast, handle, "iec_trk_last")
```

#### `iec_client_abort`

作用：强制中止关联，成功后不再发请求

```go
// 作用：强制中止关联，成功后不再发请求
var fnClientAbort func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientAbort, handle, "iec_client_abort")
```

#### `iec_client_release`

作用：正常结束关联，成功后不再发请求

```go
// 作用：正常结束关联，成功后不再发请求
var fnClientRelease func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientRelease, handle, "iec_client_release")
```

#### `iec_client_last_error`

作用：最近一次客户端错误文本；没有错误时是空串

```go
// 作用：最近一次客户端错误文本；没有错误时是空串
var fnClientLastError func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnClientLastError, handle, "iec_client_last_error")
```

### MMS 客户端·数据集

#### `iec_client_dataset_names`

作用：列出该域名下的数据集名

```go
// 作用：列出该域名下的数据集名
var fnClientDatasetNames func(unsafe.Pointer, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDatasetNames, handle, "iec_client_dataset_names")
```

#### `iec_client_read_dataset`

作用：读数据集各成员当前值

```go
// 作用：读数据集各成员当前值
var fnClientReadDataset func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientReadDataset, handle, "iec_client_read_dataset")
```

#### `iec_client_dataset_dir`

作用：列出数据集成员名

```go
// 作用：列出数据集成员名
var fnClientDatasetDir func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDatasetDir, handle, "iec_client_dataset_dir")
```

#### `iec_client_create_dataset`

作用：创建数据集

```go
// 作用：写数据集各成员当前值
var fnClientCreateDataset func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientCreateDataset, handle, "iec_client_create_dataset")
```

#### `iec_client_write_dataset`

作用：写数据集各成员当前值

```go
// 作用：写数据集各成员当前值
var fnClientWriteDataset func(unsafe.Pointer, string, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnClientWriteDataset, handle, "iec_client_write_dataset")
```

#### `iec_client_delete_dataset`

作用：删除数据集

```go
// 作用：打开远端文件，写出句柄和长度
var fnClientDeleteDataset func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientDeleteDataset, handle, "iec_client_delete_dataset")
```

### MMS 客户端·文件

#### `iec_client_file_open`

作用：打开远端文件，写出句柄和长度

```go
// 作用：打开远端文件，写出句柄和长度
var fnClientFileOpen func(unsafe.Pointer, string, *int32, *int32) int32
purego.RegisterLibFunc(&fnClientFileOpen, handle, "iec_client_file_open")
```

#### `iec_client_file_read`

作用：按句柄读一块远端文件内容

```go
// 作用：按句柄读一块远端文件内容
var fnClientFileRead func(unsafe.Pointer, int32, *byte, uintptr, *uintptr, *int32) int32
purego.RegisterLibFunc(&fnClientFileRead, handle, "iec_client_file_read")
```

#### `iec_client_file_close`

作用：关闭远端文件句柄

```go
// 作用：关闭远端文件句柄
var fnClientFileClose func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientFileClose, handle, "iec_client_file_close")
```

#### `iec_client_file_delete`

作用：删除远端文件

```go
// 作用：删除远端文件
var fnClientFileDelete func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnClientFileDelete, handle, "iec_client_file_delete")
```

#### `iec_client_file_rename`

作用：远端文件改名

```go
// 作用：远端文件改名
var fnClientFileRename func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientFileRename, handle, "iec_client_file_rename")
```

#### `iec_client_file_dir`

作用：列出远端文件名

```go
// 作用：列出远端文件名
var fnClientFileDir func(unsafe.Pointer, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientFileDir, handle, "iec_client_file_dir")
```

#### `iec_client_file_attr`

作用：读远端文件长度和最近修改时间

```go
// 作用：读远端文件长度和最近修改时间
var fnClientFileAttr func(unsafe.Pointer, string, *int32, *int32) int32
purego.RegisterLibFunc(&fnClientFileAttr, handle, "iec_client_file_attr")
```

#### `iec_client_file_obtain`

作用：把源文件拉到服务端目标名（对端来取或进程内复制）

```go
// 作用：把源文件拉到服务端目标名（对端来取或进程内复制）
var fnClientFileObtain func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientFileObtain, handle, "iec_client_file_obtain")
```

#### `iec_client_file_add`

作用：在客户端侧准备文件，供对端来拉

```go
// 作用：在客户端侧准备文件，供对端来拉
var fnClientFileAdd func(unsafe.Pointer, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnClientFileAdd, handle, "iec_client_file_add")
```

#### `iec_client_set_file_chunk`

作用：设置客户端作为文件服务时的 FileRead 块长

```go
purego.RegisterLibFunc(&fn, handle, "iec_client_set_file_chunk")
```

#### `iec_client_file_chunk`

作用：读客户端作为文件服务时的 FileRead 块长

```go
purego.RegisterLibFunc(&fn, handle, "iec_client_file_chunk")
```

#### `iec_client_file_get`

作用：GetFile：连续 FileOpen/FileRead/FileClose 把内容写入 dst

```go
// 作用：读出缓冲或非缓冲报告控制块当前各属性
var fnClientFileGet func(unsafe.Pointer, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientFileGet, handle, "iec_client_file_get")
```

### MMS 客户端·控制块与定值组

#### `iec_client_get_rcb`

作用：读出缓冲或非缓冲报告控制块当前各属性。任一项失败则整次失败。

```go
// 作用：读出缓冲或非缓冲报告控制块当前各属性。任一项失败则整次失败。
var fnClientGetRcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientGetRcb, handle, "iec_client_get_rcb")
```

#### `iec_client_get_gocb`

作用：读出 GOOSE 控制块当前各属性

```go
// 作用：读出 GOOSE 控制块当前各属性
var fnClientGetGocb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientGetGocb, handle, "iec_client_get_gocb")
```

#### `iec_client_get_svcb`

作用：读出组播或单播采样值控制块当前各属性

```go
// 作用：读出组播或单播采样值控制块当前各属性
var fnClientGetSvcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientGetSvcb, handle, "iec_client_get_svcb")
```

#### `iec_client_get_sgcb`

作用：读出定值组控制块当前各属性

```go
// 作用：读出定值组控制块当前各属性
var fnClientGetSgcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientGetSgcb, handle, "iec_client_get_sgcb")
```

#### `iec_client_sg_select_active`

作用：切换当前生效的定值组，组号从 1 起

```go
// 作用：切换当前生效的定值组，组号从 1 起
var fnClientSgSelectActive func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSgSelectActive, handle, "iec_client_sg_select_active")
```

#### `iec_client_sg_select_edit`

作用：选定要编辑的定值组，组号从 1 起

```go
// 作用：选定要编辑的定值组，组号从 1 起
var fnClientSgSelectEdit func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSgSelectEdit, handle, "iec_client_sg_select_edit")
```

#### `iec_client_sg_confirm`

作用：确认编辑组，新定值要等切换到激活组后才读到

```go
// 作用：确认编辑组，新定值要等切换到激活组后才读到
var fnClientSgConfirm func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientSgConfirm, handle, "iec_client_sg_confirm")
```

#### `iec_client_get_lcb`

作用：读出日志控制块当前各属性

```go
// 作用：读出日志控制块当前各属性
var fnClientGetLcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientGetLcb, handle, "iec_client_get_lcb")
```

#### `iec_client_cb_enable`

作用：打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志

```go
// 作用：打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志
var fnClientCbEnable func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientCbEnable, handle, "iec_client_cb_enable")
```

#### `iec_client_cb_enabled`

作用：读控制块当前是否已打开（0 关，1 开）

```go
// 作用：读控制块当前是否已打开（0 关，1 开）
var fnClientCbEnabled func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientCbEnabled, handle, "iec_client_cb_enabled")
```

#### `iec_client_report_gi`

作用：对该报告发总召唤，立刻上送当前数据集

```go
// 作用：对该报告发总召唤，立刻上送当前数据集
var fnClientReportGi func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientReportGi, handle, "iec_client_report_gi")
```

#### `iec_client_report_purge`

作用：清空缓冲报告里已缓存的条目；非缓冲报告没有这项

```go
// 作用：清空缓冲报告里已缓存的条目；非缓冲报告没有这项
var fnClientReportPurge func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientReportPurge, handle, "iec_client_report_purge")
```

#### `iec_client_report_sync`

作用：按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告；非缓冲报告没有这项

```go
// 作用：按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告；非缓冲报告没有这项
var fnClientReportSync func(unsafe.Pointer, string, string, []byte) int32
purego.RegisterLibFunc(&fnClientReportSync, handle, "iec_client_report_sync")
```

#### `iec_client_report_optflds`

作用：设置报告可选字段（是否带序号、时标、数据集名等，10 位）；报告已打开时不能改

```go
// 作用：设置报告可选字段（是否带序号、时标、数据集名等，10 位）；报告已打开时不能改
var fnClientReportOptflds func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientReportOptflds, handle, "iec_client_report_optflds")
```

#### `iec_client_report_trgops`

作用：设置报告触发条件（数据变化、品质变化、总召唤等，6 位）；报告已打开时不能改

```go
// 作用：设置报告触发条件（数据变化、品质变化、总召唤等，6 位）；报告已打开时不能改
var fnClientReportTrgops func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientReportTrgops, handle, "iec_client_report_trgops")
```

#### `iec_client_report_buftm`

作用：设置报告缓冲等待时间（毫秒，到期再发）；报告已打开时不能改

```go
// 作用：设置报告缓冲等待时间（毫秒，到期再发）；报告已打开时不能改
var fnClientReportBuftm func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientReportBuftm, handle, "iec_client_report_buftm")
```

#### `iec_client_report_intgpd`

作用：设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）；报告已打开时不能改

```go
// 作用：设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）；报告已打开时不能改
var fnClientReportIntgpd func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientReportIntgpd, handle, "iec_client_report_intgpd")
```

#### `iec_client_report_rptid`

作用：设置报告标识字符串；报告已打开时不能改

```go
// 作用：设置报告标识字符串；报告已打开时不能改
var fnClientReportRptid func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientReportRptid, handle, "iec_client_report_rptid")
```

#### `iec_client_report_datset`

作用：设置报告关联的数据集；报告已打开时不能改

```go
// 作用：设置报告关联的数据集；报告已打开时不能改
var fnClientReportDatset func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientReportDatset, handle, "iec_client_report_datset")
```

#### `iec_client_gocb_mintime`

作用：设置 GOOSE 事件后最短重传间隔（毫秒）；正在发布时不能改

```go
// 作用：设置 GOOSE 事件后最短重传间隔（毫秒）；正在发布时不能改
var fnClientGocbMintime func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientGocbMintime, handle, "iec_client_gocb_mintime")
```

#### `iec_client_gocb_maxtime`

作用：设置 GOOSE 稳定后心跳重传间隔（毫秒）；正在发布时不能改

```go
// 作用：设置 GOOSE 稳定后心跳重传间隔（毫秒）；正在发布时不能改
var fnClientGocbMaxtime func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientGocbMaxtime, handle, "iec_client_gocb_maxtime")
```

#### `iec_client_gocb_goid`

作用：设置 GOOSE 应用标识；正在发布时不能改

```go
// 作用：设置 GOOSE 应用标识；正在发布时不能改
var fnClientGocbGoid func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientGocbGoid, handle, "iec_client_gocb_goid")
```

#### `iec_client_gocb_datset`

作用：设置 GOOSE 关联的数据集；正在发布时不能改

```go
// 作用：设置 GOOSE 关联的数据集；正在发布时不能改
var fnClientGocbDatset func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientGocbDatset, handle, "iec_client_gocb_datset")
```

#### `iec_client_gocb_fixed`

作用：设置 GOOSE 报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改

```go
// 作用：设置 GOOSE 报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改
var fnClientGocbFixed func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientGocbFixed, handle, "iec_client_gocb_fixed")
```

#### `iec_client_svcb_smprate`

作用：设置采样率；正在发布时不能改

```go
// 作用：设置采样率；正在发布时不能改
var fnClientSvcbSmprate func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSvcbSmprate, handle, "iec_client_svcb_smprate")
```

#### `iec_client_svcb_svid`

作用：设置组播/单播采样标识；正在发布时不能改

```go
// 作用：设置组播/单播采样标识；正在发布时不能改
var fnClientSvcbSvid func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientSvcbSvid, handle, "iec_client_svcb_svid")
```

#### `iec_client_svcb_smpmod`

作用：设置采样模式（按周波、按秒等）；第 1 版没有这项；正在发布时不能改

```go
// 作用：设置采样模式（按周波、按秒等）；第 1 版没有这项；正在发布时不能改
var fnClientSvcbSmpmod func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSvcbSmpmod, handle, "iec_client_svcb_smpmod")
```

#### `iec_client_svcb_smpsynch`

作用：设置采样同步标识：0 未同步，1 本地，2 全局；正在发布时不能改

```go
// 作用：设置采样同步标识：0 未同步，1 本地，2 全局；正在发布时不能改
var fnClientSvcbSmpsynch func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSvcbSmpsynch, handle, "iec_client_svcb_smpsynch")
```

#### `iec_client_svcb_noasdu`

作用：设置一帧以太网里装几个采样块（1～255）；正在发布时不能改

```go
// 作用：设置一帧以太网里装几个采样块（1～255）；正在发布时不能改
var fnClientSvcbNoasdu func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSvcbNoasdu, handle, "iec_client_svcb_noasdu")
```

#### `iec_client_svcb_optflds`

作用：设置采样值可选字段（时标、采样率等，8 位）；正在发布时不能改

```go
// 作用：设置采样值可选字段（时标、采样率等，8 位）；正在发布时不能改
var fnClientSvcbOptflds func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSvcbOptflds, handle, "iec_client_svcb_optflds")
```

#### `iec_client_svcb_fixed`

作用：设置采样值报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改

```go
// 作用：设置采样值报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改
var fnClientSvcbFixed func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientSvcbFixed, handle, "iec_client_svcb_fixed")
```

#### `iec_client_svcb_datset`

作用：设置采样值关联的数据集；正在发布时不能改

```go
// 作用：设置采样值关联的数据集；正在发布时不能改
var fnClientSvcbDatset func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientSvcbDatset, handle, "iec_client_svcb_datset")
```

#### `iec_client_lcb_trgops`

作用：设置日志触发条件（数据变化等，6 位）；正在记日志时不能改

```go
// 作用：设置日志触发条件（数据变化等，6 位）；正在记日志时不能改
var fnClientLcbTrgops func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientLcbTrgops, handle, "iec_client_lcb_trgops")
```

#### `iec_client_lcb_intgpd`

作用：设置日志完整性周期（毫秒；0 表示不按周期记）；正在记日志时不能改

```go
// 作用：设置日志完整性周期（毫秒；0 表示不按周期记）；正在记日志时不能改
var fnClientLcbIntgpd func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientLcbIntgpd, handle, "iec_client_lcb_intgpd")
```

#### `iec_client_lcb_buftm`

作用：设置日志缓冲等待时间（毫秒）；正在记日志时不能改

```go
// 作用：设置日志缓冲等待时间（毫秒）；正在记日志时不能改
var fnClientLcbBuftm func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientLcbBuftm, handle, "iec_client_lcb_buftm")
```

#### `iec_client_lcb_datset`

作用：设置日志关联的数据集；正在记日志时不能改

```go
// 作用：设置日志关联的数据集；正在记日志时不能改
var fnClientLcbDatset func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientLcbDatset, handle, "iec_client_lcb_datset")
```

#### `iec_client_lcb_logref`

作用：设置日志引用（记到哪本日志）；空串失败；正在记日志时不能改

```go
// 作用：设置日志引用（记到哪本日志）；空串失败；正在记日志时不能改
var fnClientLcbLogref func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientLcbLogref, handle, "iec_client_lcb_logref")
```

#### `iec_client_lcb_optflds`

作用：设置日志条目要带哪些可选字段（序号、时标等，8 位）；正在记日志时不能改

```go
// 作用：设置日志条目要带哪些可选字段（序号、时标等，8 位）；正在记日志时不能改
var fnClientLcbOptflds func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientLcbOptflds, handle, "iec_client_lcb_optflds")
```

#### `iec_client_cb_reserve`

作用：预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放

```go
// 作用：预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放
var fnClientCbReserve func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientCbReserve, handle, "iec_client_cb_reserve")
```

#### `iec_client_cb_reserved`

作用：读预留状态：非缓冲报告/单播采样值是 0 或 1；缓冲报告/定值组是剩余秒，独占为 -1

```go
// 作用：读预留状态：非缓冲报告/单播采样值是 0 或 1；缓冲报告/定值组是剩余秒，独占为 -1
var fnClientCbReserved func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientCbReserved, handle, "iec_client_cb_reserved")
```

#### `iec_client_read_phyaddr`

作用：读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）

```go
// 作用：读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）
var fnClientReadPhyaddr func(unsafe.Pointer, string, string, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientReadPhyaddr, handle, "iec_client_read_phyaddr")
```

#### `iec_client_write_phyaddr`

作用：写 GOOSE/采样值目的地址；PRIORITY 0–7、VLAN-ID 0–4095；正在发布时不能改

```go
// 作用：写 GOOSE/采样值目的地址；PRIORITY 0–7、VLAN-ID 0–4095；正在发布时不能改
var fnClientWritePhyaddr func(unsafe.Pointer, string, string, unsafe.Pointer, uint8, uint16, uint16) int32
purego.RegisterLibFunc(&fnClientWritePhyaddr, handle, "iec_client_write_phyaddr")
```

### MMS 客户端·日志与 GOOSE/SV 引用

#### `iec_client_log_read`

作用：读指定日志的全部条目到 buf

```go
// 作用：只读指定条目标识之后的日志条目
var fnClientLogRead func(unsafe.Pointer, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLogRead, handle, "iec_client_log_read")
```

#### `iec_client_log_after`

作用：只读指定条目标识之后的日志条目

```go
// 作用：只读指定条目标识之后的日志条目
var fnClientLogAfter func(unsafe.Pointer, string, *byte, uintptr, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLogAfter, handle, "iec_client_log_after")
```

#### `iec_client_log_clear`

作用：清空指定日志

```go
// 作用：清空指定日志
var fnClientLogClear func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnClientLogClear, handle, "iec_client_log_clear")
```

#### `iec_client_log_status`

作用：读当前日志条数

```go
// 作用：读当前日志条数
var fnClientLogStatus func(unsafe.Pointer, string, *int32) int32
purego.RegisterLibFunc(&fnClientLogStatus, handle, "iec_client_log_status")
```

#### `iec_client_log_names`

作用：列出服务器里的日志名

```go
// 作用：列出服务器里的日志名
var fnClientLogNames func(unsafe.Pointer, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLogNames, handle, "iec_client_log_names")
```

#### `iec_client_log_by_time`

作用：按起止时间读日志条目

```go
// 作用：按起止时间读日志条目
var fnClientLogByTime func(unsafe.Pointer, string, uint32, uint32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLogByTime, handle, "iec_client_log_by_time")
```

#### `iec_client_ds_ref`

作用：读控制块所挂数据集的第 index 个成员名。缓冲不够失败不截断。

```go
// 作用：读控制块所挂数据集的第 index 个成员名。缓冲不够失败不截断。
var fnClientDsRef func(unsafe.Pointer, string, string, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDsRef, handle, "iec_client_ds_ref")
```

#### `iec_client_ds_element`

作用：查某成员在数据集里的序号，从 0 起

```go
// 作用：查某成员在数据集里的序号，从 0 起
var fnClientDsElement func(unsafe.Pointer, string, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientDsElement, handle, "iec_client_ds_element")
```

#### `iec_client_goose_ref`

作用：读 GOOSE 所挂数据集的第 index 个成员名

```go
// 作用：读 GOOSE 所挂数据集的第 index 个成员名
var fnClientGooseRef func(unsafe.Pointer, string, string, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientGooseRef, handle, "iec_client_goose_ref")
```

#### `iec_client_goose_element`

作用：查某成员在 GOOSE 数据集里的序号

```go
// 作用：查某成员在 GOOSE 数据集里的序号
var fnClientGooseElement func(unsafe.Pointer, string, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientGooseElement, handle, "iec_client_goose_element")
```

#### `iec_client_sv_ref`

作用：读采样值所挂数据集的第 index 个成员名

```go
// 作用：读采样值所挂数据集的第 index 个成员名
var fnClientSvRef func(unsafe.Pointer, string, string, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientSvRef, handle, "iec_client_sv_ref")
```

#### `iec_client_sv_element`

作用：查某成员在采样值数据集里的序号

```go
// 作用：查某成员在采样值数据集里的序号
var fnClientSvElement func(unsafe.Pointer, string, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientSvElement, handle, "iec_client_sv_element")
```

### MMS 客户端·目录与定义

#### `iec_client_name_count`

作用：该域名下命名变量个数

```go
// 作用：该域名下命名变量个数
var fnClientNameCount func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnClientNameCount, handle, "iec_client_name_count")
```

#### `iec_client_names`

作用：列出该域名下命名变量，每行一个 LN$FC$DO

```go
// 作用：列出该域名下命名变量，每行一个 LN$FC$DO
var fnClientNames func(unsafe.Pointer, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientNames, handle, "iec_client_names")
```

#### `iec_client_names_of`

作用：按对象类列出名字

```go
// 作用：列出服务器目录（逻辑设备或文件等，kind 见目录类别）
var fnClientNamesOf func(unsafe.Pointer, string, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientNamesOf, handle, "iec_client_names_of")
```

#### `iec_client_directory`

作用：列出服务器目录（逻辑设备或文件等，kind 见目录类别）

```go
// 作用：列出服务器目录（逻辑设备或文件等，kind 见目录类别）
var fnClientDirectory func(unsafe.Pointer, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDirectory, handle, "iec_client_directory")
```

#### `iec_client_server_dir`

作用：列出服务器里的逻辑设备名

```go
// 作用：列出服务器里的逻辑设备名
var fnClientServerDir func(unsafe.Pointer, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientServerDir, handle, "iec_client_server_dir")
```

#### `iec_client_identify`

作用：读对端自我介绍：厂商、型号、修订

```go
// 作用：读对端自我介绍：厂商、型号、修订
var fnClientIdentify func(unsafe.Pointer, []byte, uintptr, []byte, uintptr, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientIdentify, handle, "iec_client_identify")
```

#### `iec_client_status`

作用：读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行

```go
// 作用：读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行
var fnClientStatus func(unsafe.Pointer, *int32, *int32) int32
purego.RegisterLibFunc(&fnClientStatus, handle, "iec_client_status")
```

#### `iec_client_data_def`

作用：读数据定义：种类写成 bool、int、struct 等

```go
// 作用：读数据定义：种类写成 bool、int、struct 等
var fnClientDataDef func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDataDef, handle, "iec_client_data_def")
```

#### `iec_client_ln_dir`

作用：列出该逻辑设备下的逻辑节点名。缓冲不够失败不截断。

```go
// 作用：列出该逻辑设备下的逻辑节点名。缓冲不够失败不截断。
var fnClientLnDir func(unsafe.Pointer, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLnDir, handle, "iec_client_ln_dir")
```

#### `iec_client_ln_objects`

作用：按对象类列出该逻辑节点下的名字（报告、数据集等）

```go
// 作用：按对象类列出该逻辑节点下的名字（报告、数据集等）
var fnClientLnObjects func(unsafe.Pointer, string, string, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLnObjects, handle, "iec_client_ln_objects")
```

#### `iec_client_data_dir`

作用：列出数据对象下的数据属性名

```go
// 作用：列出数据对象下的数据属性名
var fnClientDataDir func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDataDir, handle, "iec_client_data_dir")
```

#### `iec_client_read_all`

作用：读该逻辑节点下各数据对象当前值（不含控制块）

```go
// 作用：读该逻辑节点下各数据对象当前值（不含控制块）
var fnClientReadAll func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientReadAll, handle, "iec_client_read_all")
```

#### `iec_client_all_cb`

作用：列出该逻辑节点下各类控制块名字

```go
// 作用：列出该逻辑节点下各类控制块名字
var fnClientAllCb func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientAllCb, handle, "iec_client_all_cb")
```

#### `iec_client_all_cb_values`

作用：GetAllCBValues：按控制块读出当前 MMS Data

```go
// 作用：GetAllCBValues：按控制块读出当前 MMS Data
var fnClientAllCbValues func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientAllCbValues, handle, "iec_client_all_cb_values")
```

### MMS 客户端·叶子读写与遥控

#### `iec_client_read_n`

作用：一次读多个 MMS 变量，各成员 Data 依次排在 dst。任一条失败则整次失败。

```go
// 作用：一次读多个 MMS 变量，各成员 Data 依次排在 dst。任一条失败则整次失败。
var fnClientReadN func(unsafe.Pointer, string, unsafe.Pointer, int32, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientReadN, handle, "iec_client_read_n")
```

#### `iec_client_write_n`

作用：一次写多个 MMS 变量

```go
// 作用：一次写多个 MMS 变量
var fnClientWriteN func(unsafe.Pointer, string, unsafe.Pointer, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnClientWriteN, handle, "iec_client_write_n")
```

#### `iec_client_read_bool`

作用：读 MMS 布尔叶子

```go
// 作用：读 MMS 布尔叶子
var fnClientReadBool func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientReadBool, handle, "iec_client_read_bool")
```

#### `iec_client_write_bool`

作用：写 MMS 布尔叶子

```go
// 作用：写 MMS 布尔叶子
var fnClientWriteBool func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientWriteBool, handle, "iec_client_write_bool")
```

#### `iec_client_read_float`

作用：读 MMS 浮点叶子

```go
// 作用：读 MMS 浮点叶子
var fnClientReadFloat func(unsafe.Pointer, string, string, *float32) int32
purego.RegisterLibFunc(&fnClientReadFloat, handle, "iec_client_read_float")
```

#### `iec_client_write_float`

作用：写 MMS 浮点叶子

```go
// 作用：写 MMS 浮点叶子
var fnClientWriteFloat func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientWriteFloat, handle, "iec_client_write_float")
```

#### `iec_client_read_double`

作用：读 MMS FLOAT64 叶子；32 位浮点会提升成 double

```go
// 作用：读 MMS FLOAT64 叶子；32 位浮点会提升成 double
var fnClientReadDouble func(unsafe.Pointer, string, string, *float64) int32
purego.RegisterLibFunc(&fnClientReadDouble, handle, "iec_client_read_double")
```

#### `iec_client_write_double`

作用：写 MMS FLOAT64 叶子

```go
// 作用：写 MMS FLOAT64 叶子
var fnClientWriteDouble func(unsafe.Pointer, string, string, float64) int32
purego.RegisterLibFunc(&fnClientWriteDouble, handle, "iec_client_write_double")
```

#### `iec_client_read_uint`

作用：读 MMS 无符号整数叶子

```go
// 作用：读 MMS 无符号整数叶子
var fnClientReadUint func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientReadUint, handle, "iec_client_read_uint")
```

#### `iec_client_write_uint`

作用：写 MMS 无符号整数叶子

```go
// 作用：写 MMS 无符号整数叶子
var fnClientWriteUint func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientWriteUint, handle, "iec_client_write_uint")
```

#### `iec_client_read_int`

作用：读 MMS 有符号整数叶子

```go
// 作用：读 MMS 有符号整数叶子
var fnClientReadInt func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientReadInt, handle, "iec_client_read_int")
```

#### `iec_client_write_int`

作用：写 MMS 有符号整数叶子

```go
// 作用：写 MMS 有符号整数叶子
var fnClientWriteInt func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientWriteInt, handle, "iec_client_write_int")
```

#### `iec_client_read_int64`

作用：读 INT64；较短 INTEGER 会提升成 int64

```go
// 作用：读 INT64；较短 INTEGER 会提升成 int64
var fnClientReadInt64 func(unsafe.Pointer, string, string, *int64) int32
purego.RegisterLibFunc(&fnClientReadInt64, handle, "iec_client_read_int64")
```

#### `iec_client_write_int64`

作用：写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝

```go
// 作用：写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝
var fnClientWriteInt64 func(unsafe.Pointer, string, string, int64) int32
purego.RegisterLibFunc(&fnClientWriteInt64, handle, "iec_client_write_int64")
```

#### `iec_client_read_int128`

作用：读 INT128；较短 INTEGER 会符号扩展成 16 字节

```go
// 作用：读 INT128；较短 INTEGER 会符号扩展成 16 字节
var fnClientReadInt128 func(unsafe.Pointer, string, string, *byte) int32
purego.RegisterLibFunc(&fnClientReadInt128, handle, "iec_client_read_int128")
```

#### `iec_client_write_int128`

作用：写 INT128；超过目标叶子宽度会被拒绝

```go
// 作用：写 INT128；超过目标叶子宽度会被拒绝
var fnClientWriteInt128 func(unsafe.Pointer, string, string, *byte) int32
purego.RegisterLibFunc(&fnClientWriteInt128, handle, "iec_client_write_int128")
```

#### `iec_client_read_uint64`

作用：读 INT64U；较短 Unsigned 会提升成 uint64

```go
// 作用：读 INT64U；较短 Unsigned 会提升成 uint64
var fnClientReadUInt64 func(unsafe.Pointer, string, string, *uint64) int32
purego.RegisterLibFunc(&fnClientReadUInt64, handle, "iec_client_read_uint64")
```

#### `iec_client_write_uint64`

作用：写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝

```go
// 作用：写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝
var fnClientWriteUInt64 func(unsafe.Pointer, string, string, uint64) int32
purego.RegisterLibFunc(&fnClientWriteUInt64, handle, "iec_client_write_uint64")
```

#### `iec_client_read_uint128`

作用：读 INT128U；较短 Unsigned 会零扩展成 16 字节

```go
// 作用：读 INT128U；较短 Unsigned 会零扩展成 16 字节
var fnClientReadUInt128 func(unsafe.Pointer, string, string, *byte) int32
purego.RegisterLibFunc(&fnClientReadUInt128, handle, "iec_client_read_uint128")
```

#### `iec_client_write_uint128`

作用：写 INT128U；超过目标叶子宽度会被拒绝

```go
// 作用：写 INT128U；超过目标叶子宽度会被拒绝
var fnClientWriteUInt128 func(unsafe.Pointer, string, string, *byte) int32
purego.RegisterLibFunc(&fnClientWriteUInt128, handle, "iec_client_write_uint128")
```

#### `iec_client_write_control`

作用：写控制结构（控制值、来源、序号、时标、试验、检查）

```go
// 作用：写控制结构（控制值、来源、序号、时标、试验、检查）
var fnClientWriteControl func(unsafe.Pointer, string, string, int32, uint32, int32, int32) int32
purego.RegisterLibFunc(&fnClientWriteControl, handle, "iec_client_write_control")
```

#### `iec_client_write_control_tm`

作用：定时控制：写带执行时刻的控制结构，到点才改状态

```go
// 作用：定时控制：写带执行时刻的控制结构，到点才改状态
var fnClientWriteControlTm func(unsafe.Pointer, string, string, int32, uint32, int32, int32, int32) int32
purego.RegisterLibFunc(&fnClientWriteControlTm, handle, "iec_client_write_control_tm")
```

#### `iec_client_control_note`

作用：取出最近一次控制捎带的失败原因或成功结束通知

```go
// 作用：取出最近一次控制捎带的失败原因或成功结束通知
var fnClientControlNote func(unsafe.Pointer, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientControlNote, handle, "iec_client_control_note")
```

#### `iec_parse_control_note`

作用：解开控制信息报告：失败原因或成功结束通知

```go
// 作用：解开控制信息报告：失败原因或成功结束通知
var fnParseControlNote func(unsafe.Pointer, uintptr, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnParseControlNote, handle, "iec_parse_control_note")
```

#### `iec_client_parse_control_note`

作用：解开本客户端最近一次控制信息报告

```go
// 作用：解开本客户端最近一次控制信息报告
var fnClientParseControlNote func(unsafe.Pointer, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientParseControlNote, handle, "iec_client_parse_control_note")
```

#### `iec_client_read_bitstr`

作用：读 MMS 位串叶子

```go
// 作用：读 MMS 位串叶子
var fnClientReadBitstr func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientReadBitstr, handle, "iec_client_read_bitstr")
```

#### `iec_client_write_bitstr`

作用：写 MMS 位串叶子

```go
// 作用：写 MMS 位串叶子
var fnClientWriteBitstr func(unsafe.Pointer, string, string, uint32, int32) int32
purego.RegisterLibFunc(&fnClientWriteBitstr, handle, "iec_client_write_bitstr")
```

#### `iec_client_read_bitstr_bytes`

作用：读任意长度 MMS 位串到字节缓冲

```go
var fnClientReadBitstrBytes func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr, *int32) int32
purego.RegisterLibFunc(&fnClientReadBitstrBytes, handle, "iec_client_read_bitstr_bytes")
```

#### `iec_client_write_bitstr_bytes`

作用：写任意长度 MMS 位串

```go
var fnClientWriteBitstrBytes func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientWriteBitstrBytes, handle, "iec_client_write_bitstr_bytes")
```

#### `iec_client_read_vis`

作用：读 MMS 可见字符串叶子

```go
// 作用：读 MMS 可见字符串叶子
var fnClientReadVis func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientReadVis, handle, "iec_client_read_vis")
```

#### `iec_client_write_vis`

作用：写 MMS 可见字符串叶子

```go
// 作用：写 MMS 可见字符串叶子
var fnClientWriteVis func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientWriteVis, handle, "iec_client_write_vis")
```

#### `iec_client_set_vis_cap`

作用：记下可见字符串上限，写前按这个上限预检

```go
// 作用：记下可见字符串上限，写前按这个上限预检
var fnClientSetVisCap func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientSetVisCap, handle, "iec_client_set_vis_cap")
```

#### `iec_client_vis_cap`

作用：已记下的可见字符串上限

```go
// 作用：已记下的可见字符串上限
var fnClientVisCap func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientVisCap, handle, "iec_client_vis_cap")
```

#### `iec_client_read_utf8`

作用：读 Unicode255；VisibleString 会按 UTF-8 文本收下

```go
// 作用：读 Unicode255；VisibleString 会按 UTF-8 文本收下
var fnClientReadUtf8 func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientReadUtf8, handle, "iec_client_read_utf8")
```

#### `iec_client_write_utf8`

作用：写 Unicode255，按 MMSString（0x90）编码

```go
// 作用：写 Unicode255，按 MMSString（0x90）编码
var fnClientWriteUtf8 func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientWriteUtf8, handle, "iec_client_write_utf8")
```

#### `iec_client_write_octets`

作用：写八位组叶子，常用于报告条目标识

```go
// 作用：写八位组叶子，常用于报告条目标识
var fnClientWriteOctets func(unsafe.Pointer, string, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnClientWriteOctets, handle, "iec_client_write_octets")
```

#### `iec_client_read_octets`

作用：读 MMS 八位组叶子

```go
// 作用：读 MMS 八位组叶子
var fnClientReadOctets func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientReadOctets, handle, "iec_client_read_octets")
```

#### `iec_client_read_utc`

作用：读 MMS 8 字节 UTC 叶子

```go
// 作用：读 MMS 8 字节 UTC 叶子
var fnClientReadUtc func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientReadUtc, handle, "iec_client_read_utc")
```

#### `iec_client_write_utc`

作用：写 MMS 8 字节 UTC 叶子

```go
// 作用：写 MMS 8 字节 UTC 叶子
var fnClientWriteUtc func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientWriteUtc, handle, "iec_client_write_utc")
```

#### `iec_sv_decode_n`

作用：解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate 等）

```go
// 作用：解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate 等）
var fnSvDecodeN func(frame unsafe.Pointer, len uintptr, asdu unsafe.Pointer, max int32, outN *int32) int32
purego.RegisterLibFunc(&fnSvDecodeN, handle, "iec_sv_decode_n")
```

#### `iec_sv_set_noasdu`

作用：设置一帧发布的 ASDU 个数 noASDU，夹在 1～255

```go
// 作用：解开收到的报告报文，取出报告标识、可选字段和成员数据
var fnSvSetNoasdu func(model unsafe.Pointer, index, n int32) int32
purego.RegisterLibFunc(&fnSvSetNoasdu, handle, "iec_sv_set_noasdu")
```

#### `iec_report_parse` / `iec_client_parse_report`

作用：`iec_report_parse` — 解开收到的报告报文，取出报告标识、可选字段和成员数据
作用：`iec_client_parse_report` — 读一条已收到的报告，并按可选字段拆开

```go
// 作用：解开收到的报告报文，取出报告标识、可选字段和成员数据
var fnReportParse func(pdu unsafe.Pointer, len uintptr, info, data unsafe.Pointer, cap uintptr, dataLen *uintptr) int32
purego.RegisterLibFunc(&fnReportParse, handle, "iec_report_parse")
var fnReportInclusion func(pdu unsafe.Pointer, len uintptr, bits unsafe.Pointer, cap uintptr, nbits *int32) int32
purego.RegisterLibFunc(&fnReportInclusion, handle, "iec_report_inclusion")
var fnReportReason func(pdu unsafe.Pointer, len uintptr, reason unsafe.Pointer, cap uintptr, nmem *int32) int32
purego.RegisterLibFunc(&fnReportReason, handle, "iec_report_reason")
var fnClientParseReport func(c, info, data unsafe.Pointer, cap uintptr, dataLen *uintptr) int32
purego.RegisterLibFunc(&fnClientParseReport, handle, "iec_client_parse_report")
```

#### `iec_client_select`

作用：普通选择：读选择对象引用；空引用表示选不上

```go
// 作用：普通选择：读选择对象引用；空引用表示选不上
var fnClientSelect func(c unsafe.Pointer, domain, item string, dst []byte, cap uintptr) int32
purego.RegisterLibFunc(&fnClientSelect, handle, "iec_client_select")
```

#### `iec_client_select_with_value`

作用：带值选择：把控制值写进选择结构

```go
// 作用：带值选择：把控制值写进选择结构
var fnSelectWithValue func(c unsafe.Pointer, domain, item string, ctlVal int32, ctlNum uint32, test, check int32) int32
purego.RegisterLibFunc(&fnSelectWithValue, handle, "iec_client_select_with_value")
```

#### `iec_client_operate`

作用：执行控制：写操作结构并改过程状态

```go
// 作用：执行控制：写操作结构并改过程状态
var fnClientOperate func(c unsafe.Pointer, domain, item string, ctlVal int32, ctlNum uint32, test, check int32) int32
purego.RegisterLibFunc(&fnClientOperate, handle, "iec_client_operate")
```

#### `iec_client_control_cancel`

作用：取消控制：解除当前选择

```go
// 作用：取消控制：解除当前选择
var fnClientControlCancel func(c unsafe.Pointer, domain, item string, ctlVal int32, ctlNum uint32, test, check int32) int32
purego.RegisterLibFunc(&fnClientControlCancel, handle, "iec_client_control_cancel")
```

#### `iec_client_time_operate`

作用：定时执行：改成操作结构再写执行时刻，到点才改状态

```go
// 作用：定时执行：改成操作结构再写执行时刻，到点才改状态
var fnClientTimeOperate func(c unsafe.Pointer, domain, item string, ctlVal int32, ctlNum uint32, test, check int32, operTm []byte) int32
purego.RegisterLibFunc(&fnClientTimeOperate, handle, "iec_client_time_operate")
```

#### `iec_sv_set_gmid`

作用：Ed2.1 起写入 ASDU 的 gmIdentity；空指针去掉该字段

```go
// 作用：Ed2.1 起写入 ASDU 的 gmIdentity；空指针去掉该字段
var fnSvSetGmid func(unsafe.Pointer, int32, *byte) int32
purego.RegisterLibFunc(&fnSvSetGmid, handle, "iec_sv_set_gmid")
```

#### `iec_sv_gmid`

作用：读出当前 SvCB 的 gmIdentity

```go
// 作用：读出当前 SvCB 的 gmIdentity
var fnSvGmid func(unsafe.Pointer, int32, *byte) int32
purego.RegisterLibFunc(&fnSvGmid, handle, "iec_sv_gmid")
```

#### `iec_sv_capture` / `iec_sv_set_qinq` / `iec_goose_set_qinq` / `iec_client_write_control_cmd` / `iec_sg_set_uint`

```go
purego.RegisterLibFunc(&fnSvSetOpt, handle, "iec_sv_set_opt")
purego.RegisterLibFunc(&fnSvCapture, handle, "iec_sv_capture")
purego.RegisterLibFunc(&fnSvSetQinq, handle, "iec_sv_set_qinq")
purego.RegisterLibFunc(&fnGooseSetQinq, handle, "iec_goose_set_qinq")
purego.RegisterLibFunc(&fnWriteControlCmd, handle, "iec_client_write_control_cmd")
purego.RegisterLibFunc(&fnSgSetUint, handle, "iec_sg_set_uint")
```

#### `iec_client_data_def_text`

作用：GetDataDefinition 嵌套文本，如 struct{stVal:bool}

```go
// 作用：GetDataDefinition 嵌套文本，如 struct{stVal:bool}
var fnDataDefText func(c unsafe.Pointer, domain, item, text unsafe.Pointer, cap uintptr) int32
purego.RegisterLibFunc(&fnDataDefText, handle, "iec_client_data_def_text")
```

#### `iec_sg_set_bitstr` / `iec_sg_get_bitstr`

```go
purego.RegisterLibFunc(&fnSgSetBitstr, handle, "iec_sg_set_bitstr")
purego.RegisterLibFunc(&fnSgGetBitstr, handle, "iec_sg_get_bitstr")
```

#### `iec_sg_set_bitstr_bytes` / `iec_sg_get_bitstr_bytes`

```go
purego.RegisterLibFunc(&fnSgSetBitstrBytes, handle, "iec_sg_set_bitstr_bytes")
purego.RegisterLibFunc(&fnSgGetBitstrBytes, handle, "iec_sg_get_bitstr_bytes")
```

#### `iec_sg_set_uint128` / `iec_sg_get_uint128`

```go
purego.RegisterLibFunc(&fnSgSetUint128, handle, "iec_sg_set_uint128")
purego.RegisterLibFunc(&fnSgGetUint128, handle, "iec_sg_get_uint128")
```

#### `iec_sg_set_int128` / `iec_sg_get_int128`

```go
purego.RegisterLibFunc(&fnSgSetInt128, handle, "iec_sg_set_int128")
purego.RegisterLibFunc(&fnSgGetInt128, handle, "iec_sg_get_int128")
```

#### `iec_sg_set_octet` / `iec_sg_get_octet`

```go
purego.RegisterLibFunc(&fnSgSetOctet, handle, "iec_sg_set_octet")
purego.RegisterLibFunc(&fnSgGetOctet, handle, "iec_sg_get_octet")
```

#### `iec_sg_set_utc` / `iec_sg_get_utc`

```go
purego.RegisterLibFunc(&fnSgSetUtc, handle, "iec_sg_set_utc")
purego.RegisterLibFunc(&fnSgGetUtc, handle, "iec_sg_get_utc")
```

#### `iec_sg_set_utf8` / `iec_sg_get_utf8`

```go
purego.RegisterLibFunc(&fnSgSetUtf8, handle, "iec_sg_set_utf8")
purego.RegisterLibFunc(&fnSgGetUtf8, handle, "iec_sg_get_utf8")
```

#### `iec_sg_set_double` / `iec_sg_get_double`

```go
purego.RegisterLibFunc(&fnSgSetDouble, handle, "iec_sg_set_double")
purego.RegisterLibFunc(&fnSgGetDouble, handle, "iec_sg_get_double")
```

#### `iec_sg_set_uint64` / `iec_sg_get_uint64`

```go
purego.RegisterLibFunc(&fnSgSetUint64, handle, "iec_sg_set_uint64")
purego.RegisterLibFunc(&fnSgGetUint64, handle, "iec_sg_get_uint64")
```

#### `iec_sg_set_int64` / `iec_sg_get_int64`

```go
purego.RegisterLibFunc(&fnSgSetInt64, handle, "iec_sg_set_int64")
purego.RegisterLibFunc(&fnSgGetInt64, handle, "iec_sg_get_int64")
```

#### `iec_sg_set_int` / `iec_sg_get_int` / `iec_sg_set_float` / `iec_sg_get_float` / `iec_sg_set_vis` / `iec_sg_get_vis`

```go
purego.RegisterLibFunc(&fnSgSetInt, handle, "iec_sg_set_int")
purego.RegisterLibFunc(&fnSgGetVis, handle, "iec_sg_get_vis")
// iec_sg_get_vis / iec_sg_get_utf8：目标缓冲装不下返回 IEC_ERR_ARG，不截断。
```

#### `iec_node_substitute_int` / `iec_node_substitute_float` / `iec_node_substitute_vis`

```go
purego.RegisterLibFunc(&fnSubFloat, handle, "iec_node_substitute_float")
```

## 其余公开接口

#### `iec_time_accuracy`

作用：iec_time_accuracy

```go
// C: int iec_time_accuracy(const uint8_t utc[8]);
purego.RegisterLibFunc(&fn, handle, "iec_time_accuracy")
```

#### `iec_time_not_sync`

作用：iec_time_not_sync

```go
// C: int iec_time_not_sync(const uint8_t utc[8]);
purego.RegisterLibFunc(&fn, handle, "iec_time_not_sync")
```

#### `iec_model_load_file_ied`

作用：iec_model_load_file_ied

```go
// C: int iec_model_load_file_ied(IecModel *model, const char *path, const char *ied, const char *ap);
purego.RegisterLibFunc(&fn, handle, "iec_model_load_file_ied")
```

#### `iec_model_load_memory_ied`

作用：iec_model_load_memory_ied

```go
// C: int iec_model_load_memory_ied(IecModel *model, const char *xml, size_t len, const char *ied, const char *ap);
purego.RegisterLibFunc(&fn, handle, "iec_model_load_memory_ied")
```

#### `iec_scl_ied_names`

作用：iec_scl_ied_names

```go
// C: int iec_scl_ied_names(const char *xml, size_t len, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_scl_ied_names")
```

#### `iec_scl_ap_names`

作用：iec_scl_ap_names

```go
// C: int iec_scl_ap_names(const char *xml, size_t len, const char *ied, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_scl_ap_names")
```

#### `iec_scl_ied_names_file`

作用：iec_scl_ied_names_file

```go
// C: int iec_scl_ied_names_file(const char *path, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_scl_ied_names_file")
```

#### `iec_scl_ap_names_file`

作用：iec_scl_ap_names_file

```go
// C: int iec_scl_ap_names_file(const char *path, const char *ied, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_scl_ap_names_file")
```

#### `iec_model_server_dir`

作用：iec_model_server_dir

```go
// C: int iec_model_server_dir(const IecModel *model, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_server_dir")
```

#### `iec_model_ln_dir`

作用：iec_model_ln_dir

```go
// C: int iec_model_ln_dir(const IecModel *model, const char *domain, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ln_dir")
```

#### `iec_model_ln_objects`

作用：iec_model_ln_objects

```go
// C: int iec_model_ln_objects(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ln_objects")
```

#### `iec_model_dataset_dir`

作用：iec_model_dataset_dir

```go
// C: int iec_model_dataset_dir(const IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_dataset_dir")
```

#### `iec_model_data_dir`

作用：iec_model_data_dir

```go
// C: int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_data_dir")
```

#### `iec_model_data_def`

作用：iec_model_data_def

```go
// C: int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_data_def")
```

#### `iec_model_data_def_text`

作用：iec_model_data_def_text

```go
// C: int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_data_def_text")
```

#### `iec_model_data_read`

作用：iec_model_data_read

```go
// C: int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
purego.RegisterLibFunc(&fn, handle, "iec_model_data_read")
```

#### `iec_model_data_write`

作用：iec_model_data_write

```go
// C: int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
purego.RegisterLibFunc(&fn, handle, "iec_model_data_write")
```

#### `iec_model_all_cb`

作用：iec_model_all_cb

```go
// C: int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_all_cb")
```

#### `iec_model_all_cb_values`

作用：iec_model_all_cb_values

```go
// C: int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
purego.RegisterLibFunc(&fn, handle, "iec_model_all_cb_values")
```

#### `iec_model_set_status`

作用：iec_model_set_status

```go
// C: int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical);
purego.RegisterLibFunc(&fn, handle, "iec_model_set_status")
```

#### `iec_model_ds_ref`

作用：iec_model_ds_ref

```go
// C: int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ds_ref")
```

#### `iec_model_ds_element`

作用：iec_model_ds_element

```go
// C: int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member, int *index);
purego.RegisterLibFunc(&fn, handle, "iec_model_ds_element")
```

#### `iec_model_ip`

作用：iec_model_ip

```go
// C: int iec_model_ip(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ip")
```

#### `iec_model_ip_subnet`

作用：iec_model_ip_subnet

```go
// C: int iec_model_ip_subnet(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ip_subnet")
```

#### `iec_model_ip_gateway`

作用：iec_model_ip_gateway

```go
// C: int iec_model_ip_gateway(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ip_gateway")
```

#### `iec_model_ipv6`

作用：iec_model_ipv6

```go
// C: int iec_model_ipv6(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ipv6")
```

#### `iec_model_ipv6_subnet`

作用：iec_model_ipv6_subnet

```go
// C: int iec_model_ipv6_subnet(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ipv6_subnet")
```

#### `iec_model_ipv6_gateway`

作用：iec_model_ipv6_gateway

```go
// C: int iec_model_ipv6_gateway(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ipv6_gateway")
```

#### `iec_model_mms_port`

作用：iec_model_mms_port

```go
// C: uint16_t iec_model_mms_port(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_mms_port")
```

#### `iec_model_server_timeout`

作用：iec_model_server_timeout

```go
// C: uint32_t iec_model_server_timeout(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_server_timeout")
```

#### `iec_model_auth`

作用：iec_model_auth

```go
// C: int iec_model_auth(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_auth")
```

#### `iec_model_services`

作用：iec_model_services

```go
// C: uint32_t iec_model_services(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_services")
```

#### `iec_model_set_to_ro`

作用：iec_model_set_to_ro

```go
// C: int iec_model_set_to_ro(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_set_to_ro")
```

#### `iec_model_assoc_max`

作用：iec_model_assoc_max

```go
// C: uint32_t iec_model_assoc_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_assoc_max")
```

#### `iec_model_conf_ds_max`

作用：iec_model_conf_ds_max

```go
// C: uint32_t iec_model_conf_ds_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_conf_ds_max")
```

#### `iec_model_conf_ds_attr`

作用：iec_model_conf_ds_attr

```go
// C: uint32_t iec_model_conf_ds_attr(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_conf_ds_attr")
```

#### `iec_model_dyn_ds_max`

作用：iec_model_dyn_ds_max

```go
// C: uint32_t iec_model_dyn_ds_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_dyn_ds_max")
```

#### `iec_model_dyn_ds_attr`

作用：iec_model_dyn_ds_attr

```go
// C: uint32_t iec_model_dyn_ds_attr(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_dyn_ds_attr")
```

#### `iec_model_conf_ds_modify`

作用：iec_model_conf_ds_modify

```go
// C: int iec_model_conf_ds_modify(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_conf_ds_modify")
```

#### `iec_model_rpt_max`

作用：iec_model_rpt_max

```go
// C: uint32_t iec_model_rpt_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_rpt_max")
```

#### `iec_model_rpt_max_buf`

作用：iec_model_rpt_max_buf

```go
// C: uint32_t iec_model_rpt_max_buf(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_rpt_max_buf")
```

#### `iec_model_rpt_buf_conf`

作用：iec_model_rpt_buf_conf

```go
// C: int iec_model_rpt_buf_conf(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_rpt_buf_conf")
```

#### `iec_model_sv_delivery_conf`

作用：iec_model_sv_delivery_conf

```go
// C: int iec_model_sv_delivery_conf(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_delivery_conf")
```

#### `iec_model_sg_conf_resv`

作用：iec_model_sg_conf_resv

```go
// C: int iec_model_sg_conf_resv(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sg_conf_resv")
```

#### `iec_model_comm_ipv6`

作用：iec_model_comm_ipv6

```go
// C: int iec_model_comm_ipv6(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_comm_ipv6")
```

#### `iec_model_file_ftp`

作用：iec_model_file_ftp

```go
// C: int iec_model_file_ftp(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_file_ftp")
```

#### `iec_model_file_ftps`

作用：iec_model_file_ftps

```go
// C: int iec_model_file_ftps(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_file_ftps")
```

#### `iec_model_client_services`

作用：iec_model_client_services

```go
// C: uint32_t iec_model_client_services(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_client_services")
```

#### `iec_model_client_max_attr`

作用：iec_model_client_max_attr

```go
// C: uint32_t iec_model_client_max_attr(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_client_max_attr")
```

#### `iec_model_client_max_reports`

作用：iec_model_client_max_reports

```go
// C: uint32_t iec_model_client_max_reports(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_client_max_reports")
```

#### `iec_model_client_max_goose`

作用：iec_model_client_max_goose

```go
// C: uint32_t iec_model_client_max_goose(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_client_max_goose")
```

#### `iec_model_client_max_smv`

作用：iec_model_client_max_smv

```go
// C: uint32_t iec_model_client_max_smv(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_client_max_smv")
```

#### `iec_model_sub_goose_max`

作用：iec_model_sub_goose_max

```go
// C: uint32_t iec_model_sub_goose_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sub_goose_max")
```

#### `iec_model_sub_sv_max`

作用：iec_model_sub_sv_max

```go
// C: uint32_t iec_model_sub_sv_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sub_sv_max")
```

#### `iec_model_sigref_max`

作用：iec_model_sigref_max

```go
// C: uint32_t iec_model_sigref_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sigref_max")
```

#### `iec_model_red_prot`

作用：iec_model_red_prot

```go
// C: uint32_t iec_model_red_prot(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_red_prot")
```

#### `iec_model_time_sync`

作用：iec_model_time_sync

```go
// C: uint32_t iec_model_time_sync(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_time_sync")
```

#### `iec_model_goose_kda`

作用：iec_model_goose_kda

```go
// C: int iec_model_goose_kda(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_goose_kda")
```

#### `iec_model_sv_kda`

作用：iec_model_sv_kda

```go
// C: int iec_model_sv_kda(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_kda")
```

#### `iec_model_log_max`

作用：iec_model_log_max

```go
// C: uint32_t iec_model_log_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_log_max")
```

#### `iec_model_goose_max`

作用：iec_model_goose_max

```go
// C: uint32_t iec_model_goose_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_goose_max")
```

#### `iec_model_sv_max`

作用：iec_model_sv_max

```go
// C: uint32_t iec_model_sv_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_max")
```

#### `iec_model_name_length`

作用：iec_model_name_length

```go
// C: uint16_t iec_model_name_length(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_name_length")
```

#### `iec_model_conf_ln_fix_prefix`

作用：iec_model_conf_ln_fix_prefix

```go
// C: int iec_model_conf_ln_fix_prefix(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_conf_ln_fix_prefix")
```

#### `iec_model_conf_ln_fix_inst`

作用：iec_model_conf_ln_fix_inst

```go
// C: int iec_model_conf_ln_fix_inst(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_conf_ln_fix_inst")
```

#### `iec_model_sv_samples_per_sec`

作用：iec_model_sv_samples_per_sec

```go
// C: int iec_model_sv_samples_per_sec(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_samples_per_sec")
```

#### `iec_model_sv_pdc_timestamp`

作用：iec_model_sv_pdc_timestamp

```go
// C: int iec_model_sv_pdc_timestamp(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_pdc_timestamp")
```

#### `iec_model_sv_synch_src_id`

作用：iec_model_sv_synch_src_id

```go
// C: int iec_model_sv_synch_src_id(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_synch_src_id")
```

#### `iec_model_sv_rate_count`

作用：iec_model_sv_rate_count

```go
// C: int iec_model_sv_rate_count(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_rate_count")
```

#### `iec_model_sv_rate_at`

作用：iec_model_sv_rate_at

```go
// C: int iec_model_sv_rate_at(const IecModel *model, int index, uint32_t *rate, int *kind);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_rate_at")
```

#### `iec_model_cb_setting`

作用：iec_model_cb_setting

```go
// C: int iec_model_cb_setting(const IecModel *model, int kind);
purego.RegisterLibFunc(&fn, handle, "iec_model_cb_setting")
```

#### `iec_model_physconn`

作用：iec_model_physconn

```go
// C: int iec_model_physconn(const IecModel *model, char *type, size_t tcap, char *plug, size_t pcap, char *cable, size_t ccap, char *port, size_t ocap);
purego.RegisterLibFunc(&fn, handle, "iec_model_physconn")
```

#### `iec_report_clients`

作用：iec_report_clients

```go
// C: int iec_report_clients(const IecModel *model, int index, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_report_clients")
```

#### `iec_goose_ied_names`

作用：iec_goose_ied_names

```go
// C: int iec_goose_ied_names(const IecModel *model, int index, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_goose_ied_names")
```

#### `iec_sv_ied_names`

作用：iec_sv_ied_names

```go
// C: int iec_sv_ied_names(const IecModel *model, int index, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_sv_ied_names")
```

#### `iec_sv_sub_count`

作用：iec_sv_sub_count

```go
// C: int iec_sv_sub_count(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_sv_sub_count")
```

#### `iec_sv_sub_at`

作用：iec_sv_sub_at

```go
// C: int iec_sv_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_sv_sub_at")
```

#### `iec_model_edition`

作用：iec_model_edition

```go
// C: int iec_model_edition(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_edition")
```

#### `iec_model_edition_name`

作用：iec_model_edition_name

```go
// C: const char *iec_model_edition_name(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_edition_name")
```

#### `iec_model_set_edition`

作用：iec_model_set_edition

```go
// C: int iec_model_set_edition(IecModel *model, int edition);
purego.RegisterLibFunc(&fn, handle, "iec_model_set_edition")
```

#### `iec_model_edition_has`

作用：iec_model_edition_has

```go
// C: int iec_model_edition_has(const IecModel *model, int feat);
purego.RegisterLibFunc(&fn, handle, "iec_model_edition_has")
```

#### `iec_model_scl_ns_version`

作用：iec_model_scl_ns_version

```go
// C: const char *iec_model_scl_ns_version(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_scl_ns_version")
```

#### `iec_model_scl_ns_revision`

作用：iec_model_scl_ns_revision

```go
// C: const char *iec_model_scl_ns_revision(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_scl_ns_revision")
```

#### `iec_model_scl_ns_release`

作用：iec_model_scl_ns_release

```go
// C: const char *iec_model_scl_ns_release(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_scl_ns_release")
```

#### `iec_model_scl_release`

作用：iec_model_scl_release

```go
// C: const char *iec_model_scl_release(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_scl_release")
```

#### `iec_model_header_id`

作用：iec_model_header_id

```go
// C: const char *iec_model_header_id(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_header_id")
```

#### `iec_node_set_int64`

作用：iec_node_set_int64

```go
// C: int iec_node_set_int64(IecNode *node, int64_t value);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_int64")
```

#### `iec_node_get_int64`

作用：iec_node_get_int64

```go
// C: int iec_node_get_int64(const IecNode *node, int64_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_int64")
```

#### `iec_node_set_uint`

作用：iec_node_set_uint

```go
// C: int iec_node_set_uint(IecNode *node, uint32_t value);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_uint")
```

#### `iec_node_get_uint`

作用：iec_node_get_uint

```go
// C: int iec_node_get_uint(const IecNode *node, uint32_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_uint")
```

#### `iec_node_set_uint64`

作用：iec_node_set_uint64

```go
// C: int iec_node_set_uint64(IecNode *node, uint64_t value);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_uint64")
```

#### `iec_node_get_uint64`

作用：iec_node_get_uint64

```go
// C: int iec_node_get_uint64(const IecNode *node, uint64_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_uint64")
```

#### `iec_node_set_double`

作用：iec_node_set_double

```go
// C: int iec_node_set_double(IecNode *node, double value);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_double")
```

#### `iec_node_get_double`

作用：iec_node_get_double

```go
// C: int iec_node_get_double(const IecNode *node, double *value);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_double")
```

#### `iec_node_set_utf8`

作用：iec_node_set_utf8

```go
// C: int iec_node_set_utf8(IecNode *node, const char *text);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_utf8")
```

#### `iec_node_get_utf8`

作用：iec_node_get_utf8

```go
// C: int iec_node_get_utf8(const IecNode *node, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_utf8")
```

#### `iec_node_set_btime`

作用：iec_node_set_btime

```go
// C: int iec_node_set_btime(IecNode *node, const uint8_t btime[6]);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_btime")
```

#### `iec_node_get_btime`

作用：iec_node_get_btime

```go
// C: int iec_node_get_btime(const IecNode *node, uint8_t btime[6]);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_btime")
```

#### `iec_node_substitute_float`

作用：iec_node_substitute_float

```go
// C: int iec_node_substitute_float(IecNode *node, int enabled, float value, uint16_t quality);
purego.RegisterLibFunc(&fn, handle, "iec_node_substitute_float")
```

#### `iec_node_substitute_vis`

作用：iec_node_substitute_vis

```go
// C: int iec_node_substitute_vis(IecNode *node, int enabled, const char *text, uint16_t quality);
purego.RegisterLibFunc(&fn, handle, "iec_node_substitute_vis")
```

#### `iec_node_substitute_uint`

作用：iec_node_substitute_uint

```go
// C: int iec_node_substitute_uint(IecNode *node, int enabled, uint32_t value, uint16_t quality);
purego.RegisterLibFunc(&fn, handle, "iec_node_substitute_uint")
```

#### `iec_node_sub_on`

作用：iec_node_sub_on

```go
// C: int iec_node_sub_on(const IecNode *node);
purego.RegisterLibFunc(&fn, handle, "iec_node_sub_on")
```

#### `iec_node_sub_quality`

作用：iec_node_sub_quality

```go
// C: int iec_node_sub_quality(const IecNode *node, uint16_t *quality);
purego.RegisterLibFunc(&fn, handle, "iec_node_sub_quality")
```

#### `iec_node_saddr`

作用：iec_node_saddr

```go
// C: const char *iec_node_saddr(const IecNode *node);
purego.RegisterLibFunc(&fn, handle, "iec_node_saddr")
```

#### `iec_model_sim_active`

作用：iec_model_sim_active

```go
// C: int iec_model_sim_active(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sim_active")
```

#### `iec_watch_refresh`

作用：iec_watch_refresh

```go
// C: void iec_watch_refresh(IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_watch_refresh")
```

#### `iec_control_select_value`

作用：iec_control_select_value

```go
// C: int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
purego.RegisterLibFunc(&fn, handle, "iec_control_select_value")
```

#### `iec_control_count`

作用：iec_control_count

```go
// C: int iec_control_count(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_control_count")
```

#### `iec_control_ref`

作用：iec_control_ref

```go
// C: int iec_control_ref(const IecModel *model, int index, char *ref, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_control_ref")
```

#### `iec_control_remain_ms`

作用：iec_control_remain_ms

```go
// C: int iec_control_remain_ms(const IecModel *model, const char *ref);
purego.RegisterLibFunc(&fn, handle, "iec_control_remain_ms")
```

#### `iec_control_timed`

作用：iec_control_timed

```go
// C: int iec_control_timed(const IecModel *model, const char *ref, int *pending);
purego.RegisterLibFunc(&fn, handle, "iec_control_timed")
```

#### `iec_control_oper_tm`

作用：iec_control_oper_tm

```go
// C: int iec_control_oper_tm(const IecModel *model, const char *ref, uint8_t oper_tm[8]);
purego.RegisterLibFunc(&fn, handle, "iec_control_oper_tm")
```

#### `iec_control_timed_remain_s`

作用：iec_control_timed_remain_s

```go
// C: int iec_control_timed_remain_s(const IecModel *model, const char *ref);
purego.RegisterLibFunc(&fn, handle, "iec_control_timed_remain_s")
```

#### `iec_control_model`

作用：iec_control_model

```go
// C: int iec_control_model(const IecModel *model, const char *ref, int *ctl_model);
purego.RegisterLibFunc(&fn, handle, "iec_control_model")
```

#### `iec_model_ld_mod`

作用：iec_model_ld_mod

```go
// C: int iec_model_ld_mod(const IecModel *model, const char *domain);
purego.RegisterLibFunc(&fn, handle, "iec_model_ld_mod")
```

#### `iec_model_ld_health`

作用：iec_model_ld_health

```go
// C: int iec_model_ld_health(const IecModel *model, const char *domain);
purego.RegisterLibFunc(&fn, handle, "iec_model_ld_health")
```

#### `iec_sg_set_float`

作用：iec_sg_set_float

```go
// C: int iec_sg_set_float(IecModel *model, const char *ref, float value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_set_float")
```

#### `iec_sg_set_vis`

作用：iec_sg_set_vis

```go
// C: int iec_sg_set_vis(IecModel *model, const char *ref, const char *text);
purego.RegisterLibFunc(&fn, handle, "iec_sg_set_vis")
```

#### `iec_sg_set_uint`

作用：iec_sg_set_uint

```go
// C: int iec_sg_set_uint(IecModel *model, const char *ref, uint32_t value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_set_uint")
```

#### `iec_sg_get_int`

作用：iec_sg_get_int

```go
// C: int iec_sg_get_int(const IecModel *model, const char *ref, int32_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_int")
```

#### `iec_sg_get_float`

作用：iec_sg_get_float

```go
// C: int iec_sg_get_float(const IecModel *model, const char *ref, float *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_float")
```

#### `iec_sg_get_vis`

作用：iec_sg_get_vis

```go
// C: int iec_sg_get_vis(const IecModel *model, const char *ref, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_vis")
```

#### `iec_sg_get_uint`

作用：iec_sg_get_uint

```go
// C: int iec_sg_get_uint(const IecModel *model, const char *ref, uint32_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_uint")
```

#### `iec_sg_get_int64`

作用：iec_sg_get_int64

```go
// C: int iec_sg_get_int64(const IecModel *model, const char *ref, int64_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_int64")
```

#### `iec_sg_get_uint64`

作用：iec_sg_get_uint64

```go
// C: int iec_sg_get_uint64(const IecModel *model, const char *ref, uint64_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_uint64")
```

#### `iec_sg_get_double`

作用：iec_sg_get_double

```go
// C: int iec_sg_get_double(const IecModel *model, const char *ref, double *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_double")
```

#### `iec_sg_get_utf8`

作用：iec_sg_get_utf8

```go
// C: int iec_sg_get_utf8(const IecModel *model, const char *ref, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_utf8")
```

#### `iec_sg_get_utc`

作用：iec_sg_get_utc

```go
// C: int iec_sg_get_utc(const IecModel *model, const char *ref, uint8_t utc[8]);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_utc")
```

#### `iec_sg_get_octet`

作用：iec_sg_get_octet

```go
// C: int iec_sg_get_octet(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, size_t *out_n);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_octet")
```

#### `iec_sg_get_int128`

作用：iec_sg_get_int128

```go
// C: int iec_sg_get_int128(const IecModel *model, const char *ref, uint8_t be[16]);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_int128")
```

#### `iec_sg_get_uint128`

作用：iec_sg_get_uint128

```go
// C: int iec_sg_get_uint128(const IecModel *model, const char *ref, uint8_t be[16]);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_uint128")
```

#### `iec_sg_get_bitstr`

作用：iec_sg_get_bitstr

```go
// C: int iec_sg_get_bitstr(const IecModel *model, const char *ref, uint32_t *bits, int *bit_len);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_bitstr")
```

#### `iec_sg_get_bitstr_bytes`

作用：iec_sg_get_bitstr_bytes

```go
// C: int iec_sg_get_bitstr_bytes(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, int *bit_len);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_bitstr_bytes")
```

#### `iec_report_client_count`

作用：iec_report_client_count

```go
// C: int iec_report_client_count(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_report_client_count")
```

#### `iec_report_client_at`

作用：iec_report_client_at

```go
// C: int iec_report_client_at(const IecModel *model, int index, int i, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_report_client_at")
```

#### `iec_report_set_resv_excl`

作用：iec_report_set_resv_excl

```go
// C: int iec_report_set_resv_excl(IecModel *model, int index, int exclusive);
purego.RegisterLibFunc(&fn, handle, "iec_report_set_resv_excl")
```

#### `iec_report_buf_cap`

作用：iec_report_buf_cap

```go
// C: int iec_report_buf_cap(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_report_buf_cap")
```

#### `iec_report_inclusion`

作用：iec_report_inclusion

```go
// C: int iec_report_inclusion(const uint8_t *pdu, size_t len, uint8_t *bits, size_t cap, int *nbits);
purego.RegisterLibFunc(&fn, handle, "iec_report_inclusion")
```

#### `iec_report_reason`

作用：iec_report_reason

```go
// C: int iec_report_reason(const uint8_t *pdu, size_t len, uint8_t *reason, size_t cap, int *nmem);
purego.RegisterLibFunc(&fn, handle, "iec_report_reason")
```

#### `iec_report_reasm`

作用：把分段报告拼进调用方缓冲

```go
purego.RegisterLibFunc(&fn, handle, "iec_report_reasm")
```

#### `iec_goose_element`

作用：iec_goose_element

```go
// C: int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member, int *index);
purego.RegisterLibFunc(&fn, handle, "iec_goose_element")
```

#### `iec_goose_sub_count`

作用：iec_goose_sub_count

```go
// C: int iec_goose_sub_count(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_goose_sub_count")
```

#### `iec_goose_sub_at`

作用：iec_goose_sub_at

```go
// C: int iec_goose_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_goose_sub_at")
```

#### `iec_sv_ref`

作用：iec_sv_ref

```go
// C: int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_sv_ref")
```

#### `iec_sv_element`

作用：iec_sv_element

```go
// C: int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index);
purego.RegisterLibFunc(&fn, handle, "iec_sv_element")
```

#### `iec_sv_set_opt`

作用：iec_sv_set_opt

```go
// C: int iec_sv_set_opt(IecModel *model, int index, uint32_t opt);
purego.RegisterLibFunc(&fn, handle, "iec_sv_set_opt")
```

#### `iec_sv_set_qinq`

作用：iec_sv_set_qinq

```go
// C: int iec_sv_set_qinq(IecModel *model, int index, uint16_t outer);
purego.RegisterLibFunc(&fn, handle, "iec_sv_set_qinq")
```

#### `iec_goose_set_qinq`

作用：iec_goose_set_qinq

```go
// C: int iec_goose_set_qinq(IecModel *model, int index, uint16_t outer);
purego.RegisterLibFunc(&fn, handle, "iec_goose_set_qinq")
```

#### `iec_sv_qinq`

作用：iec_sv_qinq

```go
// C: int iec_sv_qinq(const IecModel *model, int index, uint16_t *outer);
purego.RegisterLibFunc(&fn, handle, "iec_sv_qinq")
```

#### `iec_goose_qinq`

作用：iec_goose_qinq

```go
// C: int iec_goose_qinq(const IecModel *model, int index, uint16_t *outer);
purego.RegisterLibFunc(&fn, handle, "iec_goose_qinq")
```

#### `iec_goose_fixed`

作用：iec_goose_fixed

```go
// C: int iec_goose_fixed(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_goose_fixed")
```

#### `iec_sv_fixed`

作用：iec_sv_fixed

```go
// C: int iec_sv_fixed(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_sv_fixed")
```

#### `iec_log_vars`

作用：iec_log_vars

```go
// C: int iec_log_vars(const IecModel *model, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
purego.RegisterLibFunc(&fn, handle, "iec_log_vars")
```

#### `iec_log_after`

作用：iec_log_after

```go
// C: int iec_log_after(const IecModel *model, const char *name, const uint8_t *entry, size_t n, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_log_after")
```

#### `iec_log_by_time`

作用：iec_log_by_time

```go
// C: int iec_log_by_time(const IecModel *model, const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_log_by_time")
```

#### `iec_log_names`

作用：iec_log_names

```go
// C: int iec_log_names(const IecModel *model, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_log_names")
```

#### `iec_file_count`

作用：iec_file_count

```go
// C: int iec_file_count(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_file_count")
```

#### `iec_file_name`

作用：iec_file_name

```go
// C: int iec_file_name(const IecModel *model, int index, char *name, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_file_name")
```

#### `iec_file_attr`

作用：iec_file_attr

```go
// C: int iec_file_attr(const IecModel *model, const char *name, uint32_t *size, uint32_t *mtime);
purego.RegisterLibFunc(&fn, handle, "iec_file_attr")
```

#### `iec_file_obtain`

作用：iec_file_obtain

```go
// C: int iec_file_obtain(IecModel *model, const char *source, const char *dest);
purego.RegisterLibFunc(&fn, handle, "iec_file_obtain")
```

#### `iec_model_set_file_chunk`

作用：设置 FileRead 一块上限；0 恢复 4096。

```go
// C: int iec_model_set_file_chunk(IecModel *model, size_t n);
purego.RegisterLibFunc(&fn, handle, "iec_model_set_file_chunk")
```

#### `iec_model_file_chunk`

作用：当前 FileRead 块长。空模型返回 4096。

```go
// C: size_t iec_model_file_chunk(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_file_chunk")
```

#### `iec_model_set_obtain_queue`

作用：ObtainFile 忙时是否排队。缺省关闭，忙时仍回 DENIED。

```go
// C: int iec_model_set_obtain_queue(IecModel *model, int on);
purego.RegisterLibFunc(&fn, handle, "iec_model_set_obtain_queue")
```

#### `iec_model_obtain_queue`

作用：ObtainFile 排队是否打开。

```go
// C: int iec_model_obtain_queue(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_obtain_queue")
```

#### `iec_server_abort`

作用：iec_server_abort

```go
// C: int iec_server_abort(IecServer *server, uint32_t conn_id);
purego.RegisterLibFunc(&fn, handle, "iec_server_abort")
```

#### `iec_client_set_edition`

作用：iec_client_set_edition

```go
// C: int iec_client_set_edition(IecClient *client, int edition);
purego.RegisterLibFunc(&fn, handle, "iec_client_set_edition")
```

#### `iec_client_edition`

作用：iec_client_edition

```go
// C: int iec_client_edition(const IecClient *client);
purego.RegisterLibFunc(&fn, handle, "iec_client_edition")
```

#### `iec_client_edition_name`

作用：iec_client_edition_name

```go
// C: const char *iec_client_edition_name(const IecClient *client);
purego.RegisterLibFunc(&fn, handle, "iec_client_edition_name")
```

#### `iec_client_read_alt`

作用：iec_client_read_alt

```go
// C: int iec_client_read_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, uint8_t *dst, size_t cap, size_t *out_len);
purego.RegisterLibFunc(&fn, handle, "iec_client_read_alt")
```

#### `iec_client_write_alt`

作用：iec_client_write_alt

```go
// C: int iec_client_write_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, const uint8_t *val, size_t n);
purego.RegisterLibFunc(&fn, handle, "iec_client_write_alt")
```

#### `iec_client_parse_report`

作用：iec_client_parse_report

```go
// C: int iec_client_parse_report(IecClient *client, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len);
purego.RegisterLibFunc(&fn, handle, "iec_client_parse_report")
```

#### `iec_client_write_control_cmd`

作用：iec_client_write_control_cmd

```go
// C: int iec_client_write_control_cmd(IecClient *client, const char *domain, const char *item, const IecCtlCmd *cmd);
purego.RegisterLibFunc(&fn, handle, "iec_client_write_control_cmd")
```

#### `iec_client_log_vars`

作用：iec_client_log_vars

```go
// C: int iec_client_log_vars(IecClient *client, const char *journal, uint8_t *dst, size_t cap, size_t *out_len);
purego.RegisterLibFunc(&fn, handle, "iec_client_log_vars")
```

#### `iec_edition_ns`

作用：iec_edition_ns

```go
// C: const char *iec_edition_ns(int edition);
purego.RegisterLibFunc(&fn, handle, "iec_edition_ns")
```

#### `iec_edition_from_scl`

作用：iec_edition_from_scl

```go
// C: int iec_edition_from_scl(const char *version, const char *revision, const char *release);
purego.RegisterLibFunc(&fn, handle, "iec_edition_from_scl")
```

#### `iec_edition_allows`

作用：iec_edition_allows

```go
// C: int iec_edition_allows(int edition, int need);
purego.RegisterLibFunc(&fn, handle, "iec_edition_allows")
```

#### `iec_edition_has`

作用：iec_edition_has

```go
// C: int iec_edition_has(int edition, int feat);
purego.RegisterLibFunc(&fn, handle, "iec_edition_has")
```

#### `iec_edition_feat_name`

作用：iec_edition_feat_name

```go
// C: const char *iec_edition_feat_name(int feat);
purego.RegisterLibFunc(&fn, handle, "iec_edition_feat_name")
```

#### `iec_edition_features`

作用：iec_edition_features

```go
// C: const char *iec_edition_features(int edition);
purego.RegisterLibFunc(&fn, handle, "iec_edition_features")
```

#### `iec_edition_latest`

作用：iec_edition_latest

```go
// C: int iec_edition_latest(void);
purego.RegisterLibFunc(&fn, handle, "iec_edition_latest")
```

#### `iec_edition_count`

作用：iec_edition_count

```go
// C: int iec_edition_count(void);
purego.RegisterLibFunc(&fn, handle, "iec_edition_count")
```

#### `iec_edition_at`

作用：iec_edition_at

```go
// C: int iec_edition_at(int index);
purego.RegisterLibFunc(&fn, handle, "iec_edition_at")
```

#### `iec_edition_names`

作用：iec_edition_names

```go
// C: const char *iec_edition_names(void);
purego.RegisterLibFunc(&fn, handle, "iec_edition_names")
```

#### `iec_edition_backward_ok`

作用：iec_edition_backward_ok

```go
// C: int iec_edition_backward_ok(void);
purego.RegisterLibFunc(&fn, handle, "iec_edition_backward_ok")
```

#### `iec_edition_mms_superset`

作用：iec_edition_mms_superset

```go
// C: int iec_edition_mms_superset(int newer, int older);
purego.RegisterLibFunc(&fn, handle, "iec_edition_mms_superset")
```

#### `iec_edition_wire_compat`

作用：iec_edition_wire_compat

```go
// C: int iec_edition_wire_compat(int a, int b);
purego.RegisterLibFunc(&fn, handle, "iec_edition_wire_compat")
```

#### `iec_eth_apdu_qinq`

作用：iec_eth_apdu_qinq

```go
// C: size_t iec_eth_apdu_qinq(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan, uint8_t prio, uint16_t vlan_id, uint16_t vlan_outer, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);
purego.RegisterLibFunc(&fn, handle, "iec_eth_apdu_qinq")
```

