# C# 调用全部公开接口

[语言 / Language](../../README.md) · **中文** | [English](README.en.md)

每一个 `iec_*` 都用 **相同名字** 的 `DllImport`（`CallingConvention.Cdecl`）。`Program.cs` 的 `Native` 已声明全部 623 个公开接口，直接 `Native.iec_xxx(...)`。高层可用 `Model`、`Node`、`Client`、`Server`。**不要自己实现协议。**

参数见 [接口速查](../../docs/api-index.md)，枚举和结构体见 [类型](../../docs/types.md)。返回 0 成功，负数失败。ConfirmedError 与 DataAccessError 映射到 IEC_ERR_*，见类型文档里的错误码。

[返回主 README](../../README.zh-CN.md#各语言如何调用)

## 运行

```text
dotnet run --project wrappers/csharp -- tests/demo.icd
```

句柄 `IntPtr`；`int *` 用 `out int`；C 字符串 `CharSet.Ansi`；返回的 `const char *` 用 `Native.Text(...)`。

## 变量约定

```csharp
using var model = new Model();
IntPtr n = model.Find("DEMOLD0/GGIO1.Ind1.stVal");
IntPtr s = Native.iec_server_create(model.Handle);
IntPtr c = Native.iec_client_create();
byte[] buf = new byte[4096];
```

## 按通讯方式：全部接口调用

### 库信息、诊断日志、时间

#### `iec_set_log_hook`

作用：安装诊断日志挂钩；fn 为空则库不再上报

```csharp
// 作用：安装诊断日志挂钩；fn 为空则库不再上报
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_set_log_hook(IntPtr fn, IntPtr user);
iec_set_log_hook(fn, NULL);
```

#### `iec_set_log_level`

作用：设置库上报日志的最高级别，缺省 INFO

```csharp
// 作用：设置库上报日志的最高级别，缺省 INFO
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_set_log_level(int level);
iec_set_log_level(level);
```

#### `iec_log_level`

作用：读当前日志级别

```csharp
// 作用：读当前日志级别
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_log_level();
iec_log_level();
```

#### `iec_log_level_name`

作用：把日志级别数值译成短名

```csharp
// 作用：把日志级别数值译成短名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_log_level_name(int level);
iec_log_level_name(level);
```

#### `iec_version`

作用：返回库版本静态字符串，不要释放

```csharp
// 作用：返回库版本静态字符串，不要释放
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_version();
// 已封装：
Native.Text(Native.iec_version());
```

#### `iec_comm_profiles`

作用：列出本库实现的 8-1 通讯剖面

```csharp
// 作用：列出本库实现的 8-1 通讯剖面
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_comm_profiles();
iec_comm_profiles();
```

#### `iec_fc_name`

作用：功能约束两字母名，如 ST

```csharp
// 作用：功能约束两字母名，如 ST
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_fc_name(int fc);
iec_fc_name(fc);
```

#### `iec_kind_name`

作用：数据种类短名，如 bool

```csharp
// 作用：数据种类短名，如 bool
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_kind_name(int kind);
iec_kind_name(kind);
```

#### `iec_strerror`

作用：把 IEC_ERR_* 译成短句

```csharp
// 作用：把 IEC_ERR_* 译成短句
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_strerror(int err);
// 已封装：
Native.Text(Native.iec_strerror(rc));
```

#### `iec_comm_ready`

作用：上线自检：版本表、短名解析、关键能力位

```csharp
// 作用：上线自检：版本表、短名解析、关键能力位
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_comm_ready();
iec_comm_ready();
```

#### `iec_time_now`

作用：把当前 UTC 写入 8 字节缓冲

```csharp
// 作用：把当前 UTC 写入 8 字节缓冲
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_time_now(IntPtr utc[8]);
iec_time_now(utc);
```

#### `iec_time_from_unix`

作用：由 Unix 秒和微秒组装 8 字节 UTC

```csharp
// 作用：由 Unix 秒和微秒组装 8 字节 UTC
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_time_from_unix(uint seconds, uint usec, int not_sync, IntPtr utc[8]);
iec_time_from_unix(seconds, usec, not_sync, utc);
```

#### `iec_time_to_unix`

作用：从 8 字节 UTC 取出 Unix 秒

```csharp
// 作用：从 8 字节 UTC 取出 Unix 秒
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_time_to_unix(IntPtr utc);
iec_time_to_unix(utc);
```

#### `iec_time_set_quality`

作用：写 UTC 第 8 字节时间品质（闰秒、故障、未同步、精度）

```csharp
// 作用：写 UTC 第 8 字节时间品质（闰秒、故障、未同步、精度）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_time_set_quality(IntPtr utc, int leap, int fail, int unsync, int acc);
iec_time_set_quality(utc, 0, 0, 0, 10);
```

#### `iec_mono_ms`

作用：单调毫秒，用于超时和重传，会回绕

```csharp
// 作用：单调毫秒，用于超时和重传，会回绕
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_mono_ms();
iec_mono_ms();
```

### 模型 / SCL

#### `iec_model_create`

作用：创建空模型，失败返回空

```csharp
// 作用：创建空模型，失败返回空
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_create();
// 已封装：
new Model();
```

#### `iec_model_destroy`

作用：释放模型以及它拥有的报告缓冲、日志和文件副本

```csharp
// 作用：释放模型以及它拥有的报告缓冲、日志和文件副本
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_model_destroy(IntPtr model);
// 已封装：
model.Dispose();
```

#### `iec_model_load_file`

作用：从 SCL 文件装入模型。只装第一个 IED。

```csharp
// 作用：从 SCL 文件装入模型。只装第一个 IED。
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_load_file(IntPtr model, string path);
// 已封装：
model.LoadFile(path);
```

#### `iec_model_load_memory`

作用：从内存中的 SCL 文本装入模型

```csharp
// 作用：从内存中的 SCL 文本装入模型
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_load_memory(IntPtr model, string xml, UIntPtr len);
iec_model_load_memory(model.Handle, xml, len);
```

#### `iec_model_domain_count`

作用：逻辑设备个数（MMS 域名个数）

```csharp
// 作用：逻辑设备个数（MMS 域名个数）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_model_domain_count(IntPtr model);
// 已封装：
model.DomainCount;
```

#### `iec_model_domain_name`

作用：第 index 个 MMS 域名，从 0 起

```csharp
// 作用：第 index 个 MMS 域名，从 0 起
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_domain_name(IntPtr model, int index);
// 已封装：
model.DomainName(i);
```

#### `iec_model_ln_count`

作用：指定逻辑设备下的逻辑节点个数

```csharp
// 作用：指定逻辑设备下的逻辑节点个数
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_ln_count(IntPtr model, string domain);
// 已封装：
model.LnCount(domain);
```

#### `iec_model_ln_at`

作用：第 index 个逻辑节点，从 0 起

```csharp
// 作用：第 index 个逻辑节点，从 0 起
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern IntPtr iec_model_ln_at(IntPtr model, string domain, int index);
// 已封装：
model.LnAt(domain, i);
```

#### `iec_model_dataset_count`

作用：指定逻辑设备下的数据集个数。没开 GetDirectory 返回 0

```csharp
// 作用：指定逻辑设备下的数据集个数。没开 GetDirectory 返回 0
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_count(IntPtr model, string domain);
// 已封装：
model.DatasetCount(domain);
```

#### `iec_model_dataset_item`

作用：第 index 个数据集 MMS 名 LN$name

```csharp
// 作用：第 index 个数据集 MMS 名 LN$name
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_item(IntPtr model, string domain, int index, StringBuilder item, UIntPtr cap);
// 已封装：
model.DatasetItem(domain, i);
```

#### `iec_model_dataset_member_count`

作用：数据集成员个数

```csharp
// 作用：数据集成员个数
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_member_count(IntPtr model, string domain, string item);
// 已封装：
model.DatasetMemberCount(domain, item);
```

#### `iec_model_dataset_member_at`

作用：第 index 个数据集成员节点

```csharp
// 作用：第 index 个数据集成员节点
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern IntPtr iec_model_dataset_member_at(IntPtr model, string domain, string item, int index);
// 已封装：
model.DatasetMemberAt(domain, item, i);
```

#### `iec_model_dataset_dynamic`

作用：非 0 表示 CreateDataSet 建的可删数据集

```csharp
// 作用：非 0 表示 CreateDataSet 建的可删数据集
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_dynamic(IntPtr model, string domain, string item);
// 已封装：
model.DatasetDynamic(domain, item);
```

#### `iec_model_dataset_create`

作用：装置侧 CreateDataSet

```csharp
// 作用：装置侧 CreateDataSet
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_create(IntPtr model, string domain, string item, IntPtr members, int nmem);
model.DatasetCreate(domain, item, members);
```

#### `iec_model_dataset_delete`

作用：装置侧 DeleteDataSet

```csharp
// 作用：装置侧 DeleteDataSet
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_delete(IntPtr model, string domain, string item);
model.DatasetDelete(domain, item);
```

#### `iec_model_dataset_modify`

作用：装置侧改预配置数据集的成员

```csharp
// 作用：装置侧改预配置数据集的成员
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_modify(IntPtr model, string domain, string item, IntPtr members, int nmem);
model.DatasetModify(domain, item, members);
```

#### `iec_model_dataset_read`

作用：装置侧 GetDataSetValues

```csharp
// 作用：装置侧 GetDataSetValues
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_read(IntPtr model, string domain, string item, byte[] dst, UIntPtr cap, out UIntPtr out_len);
model.DatasetRead(domain, item, dst, out n);
```

#### `iec_model_dataset_write`

作用：装置侧 SetDataSetValues。Data 条数必须等于成员数。

```csharp
// 作用：装置侧 SetDataSetValues。Data 条数必须等于成员数。
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_write(IntPtr model, string domain, string item, byte[] values, UIntPtr len);
model.DatasetWrite(domain, item, values);
```

#### `iec_model_names`

作用：装置侧 GetNameList

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_names(IntPtr model, string domain, int name_class, StringBuilder buf, UIntPtr cap);
model.Names(domain, nameClass, buf);
```

#### `iec_model_read_all`

作用：装置侧 GetAllDataValues

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_read_all(IntPtr model, string domain, string ln, byte[] dst, UIntPtr cap, out UIntPtr out_len);
model.ReadAll(domain, ln, dst, out n);
```

#### `iec_model_identify`

作用：装置侧 Identify

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_identify(IntPtr model, StringBuilder vendor, UIntPtr vcap, StringBuilder mdl, UIntPtr mcap, StringBuilder rev, UIntPtr rcap);
model.Identify(vendor, mdl, rev);
```

#### `iec_model_status`

作用：装置侧 GetServerStatus

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_model_status(IntPtr model, out uint logical, out uint physical);
model.Status(out logical, out physical);
```

#### `iec_goose_ref`

作用：装置侧 GetGoReference

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_goose_ref(IntPtr model, string domain, string gocb, int index, StringBuilder buf, UIntPtr cap);
model.GooseRef(domain, gocb, 0, buf);
```

#### `iec_model_find`

作用：按 ref（domain/LN.DO.DA）查找节点

```csharp
// 作用：按 ref（domain/LN.DO.DA）查找节点
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern IntPtr iec_model_find(IntPtr model, string ref);
// 已封装：
model.Find(ref);
```

#### `iec_model_lookup_mms`

作用：按 MMS 对象名 LN$FC$DO$DA 查找节点

```csharp
// 作用：按 MMS 对象名 LN$FC$DO$DA 查找节点
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_lookup_mms(IntPtr model, string domain, string item, out IntPtr node, StringBuilder fc, UIntPtr fc_cap);
iec_model_lookup_mms(model.Handle, domain, item, out n, fc, (UIntPtr)fc.Capacity);
// fc 缓冲装不下返回 IEC_ERR_ARG，不截断。
```

#### `iec_model_ied_name`

作用：读 SCL 的 IED 名；未装模型时为空串

```csharp
// 作用：读 SCL 的 IED 名；未装模型时为空串
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_ied_name(IntPtr model);
iec_model_ied_name(model.Handle);
```

#### `iec_model_ap_name`

作用：读 SCL 的 AccessPoint 名；未装模型时为空串

```csharp
// 作用：读 SCL 的 AccessPoint 名；未装模型时为空串
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_ap_name(IntPtr model);
iec_model_ap_name(model.Handle);
```

#### `iec_model_scl_edition`

作用：读 SCL schema 推断出的通讯版本档

```csharp
// 作用：读 SCL schema 推断出的通讯版本档
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_model_scl_edition(IntPtr model);
iec_model_scl_edition(model.Handle);
```

#### `iec_edition_name`

作用：把 IEC_EDITION_* 数值译成短名 Ed1/Ed2/Ed2.1/Ed2.2

```csharp
// 作用：把 IEC_EDITION_* 数值译成短名 Ed1/Ed2/Ed2.1/Ed2.2
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_edition_name(int edition);
Marshal.PtrToStringAnsi(iec_edition_name(21)); // "Ed2.1"
```

#### `iec_edition_from_name`

作用：把短名解析成 IEC_EDITION_* 数值

```csharp
// 作用：把短名解析成 IEC_EDITION_* 数值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_edition_from_name(string name);
iec_edition_from_name("Ed2.1");
iec_edition_from_name("latest"); // Ed2.2
```

#### `iec_edition_latest` / `iec_edition_backward_ok`

```csharp
// 作用：返回本库最新通讯档（Ed2.2）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_edition_latest();
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_edition_backward_ok();
iec_edition_latest(); // 22
iec_edition_backward_ok(); // 0，整栈不向下兼容
```

#### `iec_model_edition_name`

作用：读模型版本档短名 Ed1/Ed2/Ed2.1/Ed2.2

```csharp
// 作用：读模型版本档短名 Ed1/Ed2/Ed2.1/Ed2.2
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_edition_name(IntPtr model);
iec_model_edition_name(model.Handle);
```

#### `iec_model_set_edition_name`

作用：用短名覆盖模型通讯行为

```csharp
// 作用：用短名覆盖模型通讯行为
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_set_edition_name(IntPtr model, string name);
iec_model_set_edition_name(model.Handle, "Ed2.1");
```

#### `iec_client_set_edition_name`

作用：用短名指定对端装置版本档，不向下兼容整栈

```csharp
// 作用：用短名指定对端装置版本档，不向下兼容整栈
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_edition_name(IntPtr client, string name);
iec_client_set_edition_name(client.Handle, "Ed1");
```

#### `iec_client_edition_has`

作用：对端版本档是否具备 feat

```csharp
// 作用：对端版本档是否具备 feat
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_edition_has(IntPtr client, int feat);
iec_client_edition_has(client.Handle, IEC_FEAT_TEST_MODE);
```

#### `iec_model_ld_beh`

作用：读逻辑设备 LLN0.Beh.stVal，缺省 on

```csharp
// 作用：读逻辑设备 LLN0.Beh.stVal，缺省 on
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_ld_beh(IntPtr model, string domain);
iec_model_ld_beh(model.Handle, "DEMOLD0");
```

#### `iec_model_ld_loc`

作用：读 LLN0.Loc.stVal：1 就地，0 远方

```csharp
// 作用：读 LLN0.Loc.stVal：1 就地，0 远方
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_ld_loc(IntPtr model, string domain);
iec_model_ld_loc(model.Handle, "DEMOLD0");
```

#### `iec_goose_set_fixed`

作用：GOOSE INTEGER 定长：>0 强制 4 字节，0 压缩，<0 跟随版本

```csharp
// 作用：GOOSE INTEGER 定长：>0 强制 4 字节，0 压缩，<0 跟随版本
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_fixed(IntPtr model, int index, int enable);
iec_goose_set_fixed(model.Handle, 0, -1);
```

#### `iec_sv_set_fixed`

作用：SV INTEGER 定长，含义同 iec_goose_set_fixed

```csharp
// 作用：SV INTEGER 定长，含义同 iec_goose_set_fixed
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_fixed(IntPtr model, int index, int enable);
iec_sv_set_fixed(model.Handle, 0, -1);
```

#### `iec_model_scl_version`

作用：读 Header 文档版本，不是 SCL schema

```csharp
// 作用：读 Header 文档版本，不是 SCL schema
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_scl_version(IntPtr model);
iec_model_scl_version(model.Handle);
```

#### `iec_model_scl_revision`

作用：读 Header 文档修订

```csharp
// 作用：读 Header 文档修订
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_scl_revision(IntPtr model);
iec_model_scl_revision(model.Handle);
```

#### `iec_model_set_identify`

作用：设置 MMS Identify 的厂商、型号、修订三字符串。三串最长 255，超长返回失败，不截断

```csharp
// 作用：设置 MMS Identify 的厂商、型号、修订三字符串
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_set_identify(IntPtr model, string vendor, string mdl, string revision);
iec_model_set_identify(model.Handle, vendor, mdl, revision);
```

#### `iec_model_set_data_hook`

作用：数据变化时回调；fn 为空表示取消

```csharp
// 作用：数据变化时回调；fn 为空表示取消
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_model_set_data_hook(IntPtr model, IntPtr fn, IntPtr user);
iec_model_set_data_hook(model.Handle, fn, NULL);
```

#### `iec_model_set_sim`

作用：打开或关闭 GOOSE/SV 仿真位

```csharp
// 作用：打开或关闭 GOOSE/SV 仿真位
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_model_set_sim(IntPtr model, int enable);
iec_model_set_sim(model.Handle, enable);
```

#### `iec_model_sim`

作用：读当前仿真开关（未考虑版本是否允许）

```csharp
// 作用：读当前仿真开关（未考虑版本是否允许）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_model_sim(IntPtr model);
iec_model_sim(model.Handle);
```

### 数据节点

#### `iec_node_name`

作用：读节点短名

```csharp
// 作用：读节点短名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_name(IntPtr node);
iec_node_name(n);
```

#### `iec_node_kind`

作用：读节点数据种类

```csharp
// 作用：读节点数据种类
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_kind(IntPtr node);
iec_node_kind(n);
```

#### `iec_node_bit_len`

作用：读叶子宽度：整数 SCL 位数，FLOAT64 为 64，位串为位数

```csharp
// 作用：读叶子宽度
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_bit_len(IntPtr node);
iec_node_bit_len(n);
```

#### `iec_node_vis_max`

作用：读可见字符串/Unicode 最大字节数

```csharp
// 作用：读可见字符串/Unicode 最大字节数
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_vis_max(IntPtr node);
iec_node_vis_max(n);
```

#### `iec_node_octet_max`

作用：读八位组最大字节数（Octet64 为 64）

```csharp
// 作用：读八位组最大字节数（Octet64 为 64）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_octet_max(IntPtr node);
iec_node_octet_max(n);
```

#### `iec_node_fc`

作用：读节点功能约束两字母

```csharp
// 作用：读节点功能约束两字母
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_fc(IntPtr node);
iec_node_fc(n);
```

#### `iec_node_child`

作用：取第一个子节点

```csharp
// 作用：取第一个子节点
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_child(IntPtr node);
iec_node_child(n);
```

#### `iec_node_child_count`

作用：读直接子节点个数

```csharp
// 作用：读直接子节点个数
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_child_count(IntPtr node);
iec_node_child_count(n);
```

#### `iec_node_child_at`

作用：取第 index 个直接子节点，从 0 起

```csharp
// 作用：取第 index 个直接子节点，从 0 起
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_child_at(IntPtr node, int index);
iec_node_child_at(n, index);
```

#### `iec_node_child_named`

作用：按短名找直接子节点

```csharp
// 作用：按短名找直接子节点
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_child_named(IntPtr parent, string name);
iec_node_child_named(n, name);
```

#### `iec_node_next`

作用：取下一兄弟节点

```csharp
// 作用：取下一兄弟节点
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_next(IntPtr node);
iec_node_next(n);
```

#### `iec_node_parent`

作用：取父节点

```csharp
// 作用：取父节点
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_parent(IntPtr node);
iec_node_parent(n);
```

#### `iec_node_obj_ref`

作用：拼出 domain/LN.DO.DA，与 iec_model_find 互逆

```csharp
// 作用：拼出 domain/LN.DO.DA，与 iec_model_find 互逆
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_obj_ref(IntPtr node, StringBuilder dst, UIntPtr cap);
iec_node_obj_ref(n, ref, (UIntPtr)ref.Capacity);
```

#### `iec_node_mms_item`

作用：拼出 LN$FC$DO$DA，给 MMS 对象名

```csharp
// 作用：拼出 LN$FC$DO$DA，给 MMS 对象名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_mms_item(IntPtr node, StringBuilder item, UIntPtr cap);
iec_node_mms_item(n, item, (UIntPtr)item.Capacity);
```

#### `iec_node_set_bool`

作用：写布尔叶子

```csharp
// 作用：写布尔叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_bool(IntPtr node, int value);
// 已封装：
Native.iec_node_set_bool(node, 1);
```

#### `iec_node_get_bool`

作用：读布尔叶子

```csharp
// 作用：读布尔叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_bool(IntPtr node, out int value);
// 已封装：
Native.iec_node_get_bool(node, out int v);
```

#### `iec_node_set_int`

作用：写有符号整数叶子

```csharp
// 作用：写有符号整数叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_int(IntPtr node, int value);
iec_node_set_int(n, value);
```

#### `iec_node_get_int`

作用：读有符号整数叶子

```csharp
// 作用：读有符号整数叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_int(IntPtr node, out int value);
iec_node_get_int(n, value);
```

#### `iec_node_set_int128`

作用：写 INT128 叶子；be 为 16 字节大端补码

```csharp
// 作用：写 INT128 叶子；be 为 16 字节大端补码
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_int128(IntPtr node, byte[] be);
iec_node_set_int128(n, be);
```

#### `iec_node_get_int128`

作用：读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE

```csharp
// 作用：读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_int128(IntPtr node, byte[] be);
iec_node_get_int128(n, be);
```

#### `iec_node_set_uint128`

作用：写 INT128U 叶子；be 为 16 字节无符号大端

```csharp
// 作用：写 INT128U 叶子；be 为 16 字节无符号大端
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_uint128(IntPtr node, byte[] be);
iec_node_set_uint128(n, be);
```

#### `iec_node_get_uint128`

作用：读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE

```csharp
// 作用：读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_uint128(IntPtr node, byte[] be);
iec_node_get_uint128(n, be);
```

#### `iec_node_set_float`

作用：写浮点叶子

```csharp
// 作用：写浮点叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_float(IntPtr node, IntPtr value);
// 已封装：
Native.iec_node_set_float(node, f);
```

#### `iec_node_get_float`

作用：读浮点叶子

```csharp
// 作用：读浮点叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_float(IntPtr node, out float value);
// 已封装：
Native.iec_node_get_float(node, out float f);
```

#### `iec_node_set_bitstr`

作用：写位串叶子；bit 0 是第一个发出去的位

```csharp
// 作用：写位串叶子；bit 0 是第一个发出去的位
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_bitstr(IntPtr node, uint bits, int bit_len);
iec_node_set_bitstr(n, bits, bit_len);
```

#### `iec_node_get_bitstr`

作用：读位串叶子

```csharp
// 作用：读位串叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_bitstr(IntPtr node, out int bits, out int bit_len);
iec_node_get_bitstr(n, bits, bit_len);
```

#### `iec_node_set_bitstr_bytes`

作用：写任意长度位串；bit0 在第一字节最高位

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_bitstr_bytes(IntPtr node, byte[] bytes, int bit_len);
iec_node_set_bitstr_bytes(n, bytes, bit_len);
```

#### `iec_node_get_bitstr_bytes`

作用：读任意长度位串到字节缓冲

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_bitstr_bytes(IntPtr node, byte[] dst, UIntPtr cap, out int bit_len);
iec_node_get_bitstr_bytes(n, dst, (UIntPtr)dst.Length, out bit_len);
```

#### `iec_node_set_vis`

作用：写可见字符串叶子（只保存指针，调用方保证寿命）

```csharp
// 作用：写可见字符串叶子（只保存指针，调用方保证寿命）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_node_set_vis(IntPtr node, string text);
iec_node_set_vis(n, text);
```

#### `iec_node_vis`

作用：读可见字符串叶子

```csharp
// 作用：读可见字符串叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_vis(IntPtr node);
iec_node_vis(n);
```

#### `iec_node_set_octet`

作用：写八位组叶子（OctetN、orIdent、Owner）

```csharp
// 作用：写八位组叶子（OctetN、orIdent、Owner）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_octet(IntPtr node, byte[] data, UIntPtr n);
iec_node_set_octet(n, data, n);
```

#### `iec_node_get_octet`

作用：读八位组叶子

```csharp
// 作用：读八位组叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_octet(IntPtr node, byte[] dst, UIntPtr cap, out UIntPtr out_n);
iec_node_get_octet(n, dst, cap, out out_n);
```

#### `iec_node_set_utc`

作用：写 UTC 时间叶子（8 字节）

```csharp
// 作用：写 UTC 时间叶子（8 字节）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_utc(IntPtr node, byte[] utc);
iec_node_set_utc(n, utc);
```

#### `iec_node_get_utc`

作用：读 UTC 时间叶子到 8 字节缓冲

```csharp
// 作用：读 UTC 时间叶子到 8 字节缓冲
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_utc(IntPtr node, byte[] utc);
iec_node_get_utc(n, utc);
```

#### `iec_node_set_quality`

作用：写 13 位品质，并同步同级名为 q 的位串

```csharp
// 作用：写 13 位品质，并同步同级名为 q 的位串
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_quality(IntPtr node, ushort quality);
iec_node_set_quality(n, quality);
```

#### `iec_node_get_quality`

作用：读 13 位品质

```csharp
// 作用：读 13 位品质
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_quality(IntPtr node, out ushort quality);
iec_node_get_quality(n, quality);
```

#### `iec_node_set_qbit`

作用：置或清品质位；on 非 0 置位，0 清位

```csharp
// 作用：置或清品质位；on 非 0 置位，0 清位
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_qbit(IntPtr node, ushort mask, int on);
iec_node_set_qbit(n, mask, on);
```

#### `iec_node_substitute_bool`

作用：用布尔值取代叶子；enabled 非 0 时 get 返回取代值

```csharp
// 作用：用布尔值取代叶子；enabled 非 0 时 get 返回取代值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_bool(IntPtr node, int enabled, int value, ushort quality);
iec_node_substitute_bool(n, enabled, value, quality);
```

#### `iec_node_substitute_utc`

作用：用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值

```csharp
// 作用：用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_utc(IntPtr node, int enabled, byte[] utc, ushort quality);
iec_node_substitute_utc(n, enabled, utc, quality);
```

#### `iec_node_substitute_int128`

作用：用 INT128 取代整数叶子；get_int128 与 MMS 读走取代值

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_int128(IntPtr node, int enabled, byte[] be, ushort quality);
iec_node_substitute_int128(n, enabled, be, quality);
```

#### `iec_node_substitute_int64`

作用：用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值

```csharp
// 作用：用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_int64(IntPtr node, int enabled, long value, ushort quality);
iec_node_substitute_int64(n, enabled, value, quality);
```

#### `iec_node_substitute_uint128`

作用：用 INT128U 取代无符号叶子；get_uint128 与 MMS 读走取代值

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_uint128(IntPtr node, int enabled, byte[] be, ushort quality);
iec_node_substitute_uint128(n, enabled, be, quality);
```

#### `iec_node_substitute_uint64`

作用：用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值

```csharp
// 作用：用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_uint64(IntPtr node, int enabled, ulong value, ushort quality);
iec_node_substitute_uint64(n, enabled, value, quality);
```

#### `iec_node_substitute_double`

作用：用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值

```csharp
// 作用：用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_double(IntPtr node, int enabled, double value, ushort quality);
iec_node_substitute_double(n, enabled, value, quality);
```

#### `iec_node_substitute_octet`

作用：用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值

```csharp
// 作用：用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_octet(IntPtr node, int enabled, byte[] data, UIntPtr n, ushort quality);
iec_node_substitute_octet(n, enabled, data, (UIntPtr)data.Length, quality);
```

#### `iec_node_substitute_bitstr`

作用：用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值

```csharp
// 作用：用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_bitstr(IntPtr node, int enabled, uint bits, int bit_len, ushort quality);
iec_node_substitute_bitstr(n, enabled, bits, bit_len, quality);
```

#### `iec_node_substitute_bitstr_bytes`

作用：用任意长度位串取代叶子

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_bitstr_bytes(IntPtr node, int enabled, byte[] bytes, int bit_len, ushort quality);
iec_node_substitute_bitstr_bytes(n, enabled, bytes, bit_len, quality);
```

#### `iec_node_substitute_utf8`

作用：用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值

```csharp
// 作用：用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_node_substitute_utf8(IntPtr node, int enabled, string text, ushort quality);
iec_node_substitute_utf8(n, enabled, text, quality);
```

#### `iec_node_transient`

作用：节点或其数据对象是否标了 SCL transient

```csharp
// 作用：节点或其数据对象是否标了 SCL transient
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_transient(IntPtr node);
iec_node_transient(n);
```

### 控制与定值组（装置侧）

#### `iec_control_set_handler`

作用：安装控制挂钩；真正 Operate 时回调 fn

```csharp
// 作用：安装控制挂钩；真正 Operate 时回调 fn
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_control_set_handler(IntPtr model, IntPtr fn, IntPtr user);
iec_control_set_handler(model.Handle, fn, NULL);
```

#### `iec_control_select`

作用：Select：按 client_id 选择控制对象。对象带 stSeld 时置真。

```csharp
// 作用：Select：按 client_id 选择控制对象。对象带 stSeld 时置真。
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_control_select(IntPtr model, string ref, uint client_id, int test, out int add_cause);
iec_control_select(model.Handle, ref, client_id, test, add_cause);
```

#### `iec_control_operate`

作用：Operate：执行控制命令并改过程状态

```csharp
// 作用：Operate：执行控制命令并改过程状态
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_control_operate(IntPtr model, string ref, ref IecCtlCmd cmd, out int add_cause);
iec_control_operate(model.Handle, ref, ref cmd, add_cause);
```

#### `iec_control_cancel`

作用：Cancel：解除该 client_id 的选择

```csharp
// 作用：Cancel：解除该 client_id 的选择
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_control_cancel(IntPtr model, string ref, uint client_id, out int add_cause);
iec_control_cancel(model.Handle, ref, client_id, add_cause);
```

#### `iec_control_cancel_cmd`

作用：带完整控制参数的 Cancel

```csharp
// 作用：带完整控制参数的 Cancel
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_control_cancel_cmd(IntPtr model, string ref, ref IecCtlCmd cmd, out int add_cause);
iec_control_cancel_cmd(model.Handle, ref, ref cmd, add_cause);
```

#### `iec_control_tick`

作用：清过期选择；now_ms 是单调毫秒

```csharp
// 作用：清过期选择；now_ms 是单调毫秒
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_control_tick(IntPtr model, uint now_ms);
iec_control_tick(model.Handle, now_ms);
```

#### `iec_sg_select_active`

作用：切换激活定值组，sg 从 1 起

```csharp
// 作用：切换激活定值组，sg 从 1 起
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_select_active(IntPtr model, int sg);
iec_sg_select_active(model.Handle, sg);
```

#### `iec_sg_select_edit`

作用：选择编辑定值组，sg 从 1 起

```csharp
// 作用：选择编辑定值组，sg 从 1 起
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_select_edit(IntPtr model, int sg);
iec_sg_select_edit(model.Handle, sg);
```

#### `iec_sg_set_bool`

作用：把布尔定值写入当前编辑组

```csharp
// 作用：把布尔定值写入当前编辑组
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_bool(IntPtr model, string ref, int value);
iec_sg_set_bool(model.Handle, ref, value);
```

#### `iec_sg_confirm`

作用：确认编辑组，随后切换激活组才读到新值

```csharp
// 作用：确认编辑组，随后切换激活组才读到新值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_confirm(IntPtr model);
iec_sg_confirm(model.Handle);
```

#### `iec_sg_get_bool`

作用：读当前激活组的布尔定值

```csharp
// 作用：读当前激活组的布尔定值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_bool(IntPtr model, string ref, out int value);
iec_sg_get_bool(model.Handle, ref, value);
```

#### `iec_sg_active`

作用：读当前激活定值组号

```csharp
// 作用：读当前激活定值组号
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_active(IntPtr model);
iec_sg_active(model.Handle);
```

#### `iec_sg_edit`

作用：读当前编辑定值组号；0 表示没有编辑组

```csharp
// 作用：读当前编辑定值组号；0 表示没有编辑组
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_edit(IntPtr model);
iec_sg_edit(model.Handle);
```

#### `iec_sg_count`

作用：读定值组个数 NumOfSG

```csharp
// 作用：读定值组个数 NumOfSG
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_count(IntPtr model);
iec_sg_count(model.Handle);
```

#### `iec_sg_last_act`

作用：读最近一次切换激活组的时刻 LActTm

```csharp
// 作用：读最近一次切换激活组的时刻 LActTm
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_last_act(IntPtr model, byte[] utc);
iec_sg_last_act(model.Handle, utc);
```

#### `iec_sg_reserve`

作用：Ed2.1 预留 SGCB，seconds 为秒数，<=0 释放

```csharp
// 作用：Ed2.1 预留 SGCB，seconds 为秒数，<=0 释放
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_reserve(IntPtr model, int seconds, uint clientId);
iec_sg_reserve(model.Handle, seconds, clientId);
```

#### `iec_sg_resv_tms`

作用：读 SGCB.ResvTms 剩余秒

```csharp
// 作用：读 SGCB.ResvTms 剩余秒
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_resv_tms(IntPtr model);
iec_sg_resv_tms(model.Handle);
```

#### `iec_sg_resv_owner`

作用：读预留 SGCB 的客户端编号；未预留为 0

```csharp
// 作用：读预留 SGCB 的客户端编号；未预留为 0
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_resv_owner(IntPtr model);
iec_sg_resv_owner(model.Handle);
```

#### `iec_sgcb_info`

作用：装置侧读定值组控制块当前各属性

```csharp
// 作用：装置侧读定值组控制块当前各属性
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sgcb_info(IntPtr model, IntPtr info);
Native.iec_sgcb_info(model.Handle, info);
```

### 报告（装置侧）

#### `iec_report_count`

作用：模型里报告控制块实例个数

```csharp
// 作用：第 index 个报告实例的标识字符串
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_count(IntPtr model);
// 已封装：
Native.iec_report_count(model.Handle);
```

#### `iec_report_id`

作用：第 index 个报告实例的标识字符串

```csharp
// 作用：第 index 个报告实例的标识字符串
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_report_id(IntPtr model, int index);
// 已封装：
Native.Text(Native.iec_report_id(model.Handle, i));
```

#### `iec_report_item`

作用：第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name

```csharp
// 作用：第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_report_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);
iec_report_item(model.Handle, i, item, (UIntPtr)item.Capacity);
```

#### `iec_report_datset`

作用：第 index 个报告实例的 DatSet（SCL datSet 名）

```csharp
// 作用：第 index 个报告实例的 DatSet（SCL datSet 名）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_report_datset(IntPtr model, int index);
Native.Text(Native.iec_report_datset(model.Handle, i));
```

#### `iec_report_conf_rev`

作用：第 index 个报告实例的 ConfRev

```csharp
// 作用：第 index 个报告实例的 ConfRev
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_report_conf_rev(IntPtr model, int index);
Native.iec_report_conf_rev(model.Handle, i);
```

#### `iec_report_buffered`

作用：该实例是否缓冲报告（缓冲为 1，非缓冲为 0）

```csharp
// 作用：该实例是否缓冲报告（缓冲为 1，非缓冲为 0）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_buffered(IntPtr model, int index);
iec_report_buffered(model.Handle, index);
```

#### `iec_report_enable`

作用：使能或禁止该报告实例，并记下 client_id

```csharp
// 作用：使能或禁止该报告实例，并记下 client_id
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_enable(IntPtr model, int index, int enabled, uint client_id);
iec_report_enable(model.Handle, index, enabled, client_id);
```

#### `iec_report_enabled`

作用：第 index 个报告实例是否已使能

```csharp
// 作用：第 index 个报告实例是否已使能
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_enabled(IntPtr model, int index);
Native.iec_report_enabled(model.Handle, i);
```

#### `iec_report_info`

作用：装置侧读第 index 个报告实例当前各属性

```csharp
// 作用：装置侧读第 index 个报告实例当前各属性
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_info(IntPtr model, int index, IntPtr info);
Native.iec_report_info(model.Handle, i, info);
```

#### `iec_report_set_optflds`

作用：装置侧写报告可选字段；已使能时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_set_optflds(IntPtr model, int index, uint bits);
Native.iec_report_set_optflds(model.Handle, i, bits);
```

#### `iec_report_set_trgops`

作用：装置侧写报告触发条件；已使能时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_set_trgops(IntPtr model, int index, uint bits);
Native.iec_report_set_trgops(model.Handle, i, bits);
```

#### `iec_report_set_buftm`

作用：装置侧写报告缓冲等待时间；已使能时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_set_buftm(IntPtr model, int index, uint ms);
Native.iec_report_set_buftm(model.Handle, i, ms);
```

#### `iec_report_set_intgpd`

作用：装置侧写报告完整性周期；已使能时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_set_intgpd(IntPtr model, int index, uint ms);
Native.iec_report_set_intgpd(model.Handle, i, ms);
```

#### `iec_report_set_rptid`

作用：装置侧写报告标识；已使能时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_report_set_rptid(IntPtr model, int index, string rptid);
Native.iec_report_set_rptid(model.Handle, i, rptid);
```

#### `iec_report_set_datset`

作用：装置侧改报告数据集；已使能时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_report_set_datset(IntPtr model, int index, string datset);
Native.iec_report_set_datset(model.Handle, i, datset);
```

#### `iec_report_reserve`

作用：装置侧预留报告实例

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_reserve(IntPtr model, int index, int resv_tms, uint client_id);
Native.iec_report_reserve(model.Handle, i, resv_tms, client_id);
```

#### `iec_report_reserved`

作用：读报告预留

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_reserved(IntPtr model, int index, out int resv_tms);
Native.iec_report_reserved(model.Handle, i, out resv_tms);
```

#### `iec_report_set_segment_max`

作用：设置一条分段报告的内容上限字节数，0 用缺省 900

```csharp
// 作用：设置一条分段报告的内容上限字节数，0 用缺省 900
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_set_segment_max(IntPtr model, int index, int max_bytes);
iec_report_set_segment_max(model.Handle, index, max_bytes);
```

#### `iec_report_gi`

作用：对该报告实例发总召唤

```csharp
// 作用：对该报告实例发总召唤
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_gi(IntPtr model, int index);
iec_report_gi(model.Handle, index);
```

#### `iec_report_buffered_count`

作用：该实例缓冲里尚未取出的报告条数

```csharp
// 作用：关掉报告缓冲等待窗口，并按完整性周期发出全数据报告
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_buffered_count(IntPtr model, int index);
iec_report_buffered_count(model.Handle, index);
```

#### `iec_report_tick`

作用：关掉报告缓冲等待窗口，并按完整性周期发出全数据报告

```csharp
// 作用：关掉报告缓冲等待窗口，并按完整性周期发出全数据报告
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_report_tick(IntPtr model, uint now_ms);
iec_report_tick(model.Handle, now_ms);
```

#### `iec_report_encode`

作用：取出一条报告编码到调用方缓冲区

```csharp
// 作用：取出一条报告编码到调用方缓冲区
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_encode(IntPtr model, int index, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_report_encode(model.Handle, index, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_report_encode_mms`

作用：取出一条报告并套进 MMS 信息报告（变量表名 RPT）

```csharp
// 作用：把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_encode_mms(IntPtr model, int index, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_report_encode_mms(model.Handle, index, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_report_head_entry`

作用：把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告

```csharp
// 作用：把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_head_entry(IntPtr model, int index, IntPtr id[8]);
iec_report_head_entry(model.Handle, index, id);
```

#### `iec_report_sync`

作用：丢掉条目标识不大于 id 的已缓存报告

```csharp
// 作用：丢掉条目标识不大于 id 的已缓存报告
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_sync(IntPtr model, int index, IntPtr id[8]);
iec_report_sync(model.Handle, index, id);
```

#### `iec_report_purge`

作用：清空这个报告实例的缓冲

```csharp
// 作用：清空这个报告实例的缓冲
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_purge(IntPtr model, int index);
iec_report_purge(model.Handle, index);
```

### GOOSE

#### `iec_goose_set_hook`

作用：安装 GOOSE 发帧挂钩；钩子收到完整以太网帧（0x88B8）

```csharp
// 作用：安装 GOOSE 发帧挂钩；钩子收到完整以太网帧（0x88B8）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_goose_set_hook(IntPtr model, IntPtr fn, IntPtr user);
iec_goose_set_hook(model.Handle, fn, NULL);
```

#### `iec_goose_count`

作用：模型里 GOOSE 控制块个数

```csharp
// 作用：按心跳间隔推进 GOOSE 重传
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_count(IntPtr model);
// 已封装：
Native.iec_goose_count(model.Handle);
```

#### `iec_goose_id`

作用：第 index 个 GoCB 的 GoID

```csharp
// 作用：第 index 个 GoCB 的 GoID
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_goose_id(IntPtr model, int index);
iec_goose_id(model.Handle, i);
```

#### `iec_goose_item`

作用：第 index 个 GoCB 的 MMS 名 LN$GO$name

```csharp
// 作用：第 index 个 GoCB 的 MMS 名 LN$GO$name
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_goose_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);
iec_goose_item(model.Handle, i, item, (UIntPtr)item.Capacity);
```

#### `iec_goose_datset`

作用：第 index 个 GoCB 的 DatSet（SCL datSet 名）

```csharp
// 作用：第 index 个 GoCB 的 DatSet（SCL datSet 名）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_goose_datset(IntPtr model, int index);
Native.Text(Native.iec_goose_datset(model.Handle, i));
```

#### `iec_goose_conf_rev`

作用：第 index 个 GoCB 的 ConfRev

```csharp
// 作用：第 index 个 GoCB 的 ConfRev
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_goose_conf_rev(IntPtr model, int index);
Native.iec_goose_conf_rev(model.Handle, i);
```

#### `iec_goose_tick`

作用：按心跳间隔推进 GOOSE 重传。成员为空或编码失败时本帧不发出。

```csharp
// 作用：按心跳间隔推进 GOOSE 重传
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_goose_tick(IntPtr model, uint now_ms);
iec_goose_tick(model.Handle, now_ms);
```

#### `iec_goose_enable`

作用：装置侧打开或关闭 GOOSE 发布

```csharp
// 作用：装置侧打开或关闭 GOOSE 发布
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_enable(IntPtr model, int index, int enabled);
iec_goose_enable(model.Handle, index, enabled);
```

#### `iec_goose_enabled`

作用：第 index 个 GoCB 是否正在发布

```csharp
// 作用：第 index 个 GoCB 是否正在发布
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_enabled(IntPtr model, int index);
Native.iec_goose_enabled(model.Handle, i);
```

#### `iec_goose_st_num`

作用：第 index 个 GoCB 当前 stNum

```csharp
// 作用：第 index 个 GoCB 当前 stNum
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_goose_st_num(IntPtr model, int index);
Native.iec_goose_st_num(model.Handle, i);
```

#### `iec_goose_sq_num`

作用：第 index 个 GoCB 当前 sqNum

```csharp
// 作用：第 index 个 GoCB 当前 sqNum
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_goose_sq_num(IntPtr model, int index);
Native.iec_goose_sq_num(model.Handle, i);
```

#### `iec_goose_info`

作用：装置侧读第 index 个 GoCB 当前各属性

```csharp
// 作用：装置侧读第 index 个 GoCB 当前各属性
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_info(IntPtr model, int index, IntPtr info);
Native.iec_goose_info(model.Handle, i, info);
```

#### `iec_goose_set_min_ms`

作用：装置侧写 GOOSE 最短重传间隔；正在发布时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_min_ms(IntPtr model, int index, uint ms);
Native.iec_goose_set_min_ms(model.Handle, i, ms);
```

#### `iec_goose_set_max_ms`

作用：装置侧写 GOOSE 心跳间隔；正在发布时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_max_ms(IntPtr model, int index, uint ms);
Native.iec_goose_set_max_ms(model.Handle, i, ms);
```

#### `iec_goose_set_id`

作用：装置侧写 GoID；正在发布时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_goose_set_id(IntPtr model, int index, string goid);
Native.iec_goose_set_id(model.Handle, i, goid);
```

#### `iec_goose_set_datset`

作用：装置侧改 GOOSE 数据集；正在发布时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_goose_set_datset(IntPtr model, int index, string datset);
Native.iec_goose_set_datset(model.Handle, i, datset);
```

#### `iec_goose_set_sec`

作用：设置 GOOSE 62351-6 密钥；AES-GCM 同时加密 APDU；alg 为 0 关闭

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_sec(IntPtr model, int alg, byte[] key, UIntPtr key_n, uint key_id);
iec_goose_set_sec(model.Handle, alg, key, key_n, key_id);
```

#### `iec_goose_set_sec_next`

作用：登记 GOOSE 62351-6 下一把密钥；alg 为 0 清除

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_sec_next(IntPtr model, int alg, byte[] key, UIntPtr key_n, uint key_id);
iec_goose_set_sec_next(model.Handle, alg, key, key_n, key_id);
```

#### `iec_goose_decode`

作用：解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员

```csharp
// 作用：解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_goose_decode(byte[] frame, UIntPtr len, string goid, UIntPtr goid_cap, out int st_num, out int sq_num, out int bool_value, out int has_bool);
iec_goose_decode(frame, len, goid, goid_cap, st_num, sq_num, bool_value, has_bool);
```

#### `iec_goose_alldata`

作用：取出 GOOSE 帧里全部数据成员

```csharp
// 作用：取出 GOOSE 帧里全部数据成员
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_alldata(byte[] frame, UIntPtr len, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_goose_alldata(frame, len, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_goose_apply`

作用：按 goID 把 GOOSE allData 写入模型数据集和 ExtRef

```csharp
// 作用：按 goID 把 GOOSE allData 写入模型数据集和 ExtRef
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_apply(IntPtr model, byte[] frame, UIntPtr len);
iec_goose_apply(model.Handle, frame, len);
```

#### `iec_goose_live`

作用：订阅侧：该 GoCB 最近一帧是否仍在 timeAllowedtoLive 内

```csharp
// 作用：订阅侧：该 GoCB 最近一帧是否仍在 timeAllowedtoLive 内
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_live(IntPtr model, int index);
iec_goose_live(model.Handle, index);
```

#### `iec_goose_phyaddr`

作用：读 GoCB.DstAddress（PHYCOMADDR）

```csharp
// 作用：读 GoCB.DstAddress（PHYCOMADDR）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_phyaddr(IntPtr model, int index, byte[] mac, out byte prio, out ushort vlan, out ushort appid);
iec_goose_phyaddr(model.Handle, index, mac, out prio, out vlan, out appid);
```

#### `iec_goose_set_phyaddr`

作用：写 GoCB.DstAddress；正在发布时失败

```csharp
// 作用：写 GoCB.DstAddress；正在发布时失败
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_phyaddr(IntPtr model, int index, byte[] mac, byte prio, ushort vlan, ushort appid);
iec_goose_set_phyaddr(model.Handle, index, mac, prio, vlan, appid);
```

### 采样值

#### `iec_sv_alldata`

作用：取出采样值帧里的采样数据块

```csharp
// 作用：取出采样值帧里的采样数据块
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_alldata(byte[] frame, UIntPtr len, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_sv_alldata(frame, len, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_sv_set_hook`

作用：安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）

```csharp
// 作用：安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_sv_set_hook(IntPtr model, IntPtr fn, IntPtr user);
iec_sv_set_hook(model.Handle, fn, NULL);
```

#### `iec_sv_count`

作用：模型里采样值控制块个数

```csharp
// 作用：模型里采样值控制块个数
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_count(IntPtr model);
// 已封装：
Native.iec_sv_count(model.Handle);
```

#### `iec_sv_id`

作用：第 index 个 SvCB 的 svID

```csharp
// 作用：第 index 个 SvCB 的 svID
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_sv_id(IntPtr model, int index);
iec_sv_id(model.Handle, i);
```

#### `iec_sv_item`

作用：第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name

```csharp
// 作用：第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sv_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);
iec_sv_item(model.Handle, i, item, (UIntPtr)item.Capacity);
```

#### `iec_sv_datset`

作用：第 index 个 SvCB 的 DatSet（SCL datSet 名）

```csharp
// 作用：第 index 个 SvCB 的 DatSet（SCL datSet 名）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_sv_datset(IntPtr model, int index);
Native.Text(Native.iec_sv_datset(model.Handle, i));
```

#### `iec_sv_conf_rev`

作用：第 index 个 SvCB 的 ConfRev

```csharp
// 作用：第 index 个 SvCB 的 ConfRev
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_sv_conf_rev(IntPtr model, int index);
Native.iec_sv_conf_rev(model.Handle, i);
```

#### `iec_sv_set_92le`

作用：打开或关闭 9-2LE 整数通道打包

```csharp
// 作用：打开或关闭 9-2LE 整数通道打包
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_92le(IntPtr model, int index, int enable);
iec_sv_set_92le(model.Handle, index, enable);
```

#### `iec_sv_92le_pack`

作用：把电流电压和品质打成 9-2LE 采样块

```csharp
// 作用：把电流电压和品质打成 9-2LE 采样块
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_92le_pack(out int amp, out int q, int nch, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_sv_92le_pack(amp, q, nch, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_sv_92le_get`

作用：从 9-2LE 采样块取出第 ch 通道的幅值和品质

```csharp
// 作用：从 9-2LE 采样块取出第 ch 通道的幅值和品质
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_92le_get(byte[] sample, UIntPtr n, int ch, out int amp, out int q);
iec_sv_92le_get(sample, n, ch, amp, q);
```

#### `iec_sv_publish`

作用：发布该 SvCB 当前采样队列为一帧以太网。数据集成员为空或打包失败时返回错误。

```csharp
// 作用：发布该 SvCB 当前采样队列为一帧以太网
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_publish(IntPtr model, int index);
iec_sv_publish(model.Handle, index);
```

#### `iec_sv_set_sec`

作用：设置采样值 62351-6 密钥；AES-GCM 同时加密 APDU；参数与 iec_goose_set_sec 相同

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_sec(IntPtr model, int alg, byte[] key, UIntPtr key_n, uint key_id);
iec_sv_set_sec(model.Handle, alg, key, key_n, key_id);
```

#### `iec_sv_set_sec_next`

作用：登记采样值 62351-6 下一把密钥；参数与 iec_sv_set_sec 相同

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_sec_next(IntPtr model, int alg, byte[] key, UIntPtr key_n, uint key_id);
iec_sv_set_sec_next(model.Handle, alg, key, key_n, key_id);
```

#### `iec_sv_enable`

作用：装置侧打开或关闭采样值发布

```csharp
// 作用：装置侧打开或关闭采样值发布
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_enable(IntPtr model, int index, int enabled);
iec_sv_enable(model.Handle, index, enabled);
```

#### `iec_sv_enabled`

作用：第 index 个 SvCB 是否正在发布

```csharp
// 作用：第 index 个 SvCB 是否正在发布
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_enabled(IntPtr model, int index);
Native.iec_sv_enabled(model.Handle, i);
```

#### `iec_sv_smp_cnt`

作用：第 index 个 SvCB 当前 smpCnt

```csharp
// 作用：第 index 个 SvCB 当前 smpCnt
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_smp_cnt(IntPtr model, int index);
Native.iec_sv_smp_cnt(model.Handle, i);
```

#### `iec_sv_smp_rate`

作用：第 index 个 SvCB 的 SmpRate

```csharp
// 作用：第 index 个 SvCB 的 SmpRate
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_smp_rate(IntPtr model, int index);
Native.iec_sv_smp_rate(model.Handle, i);
```

#### `iec_sv_smp_mod`

作用：第 index 个 SvCB 的 SmpMod（Ed1 返回 0）

```csharp
// 作用：第 index 个 SvCB 的 SmpMod
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_smp_mod(IntPtr model, int index);
Native.iec_sv_smp_mod(model.Handle, i);
```

#### `iec_sv_noasdu`

作用：第 index 个 SvCB 的 noASDU

```csharp
// 作用：第 index 个 SvCB 的 noASDU
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_noasdu(IntPtr model, int index);
Native.iec_sv_noasdu(model.Handle, i);
```

#### `iec_sv_info`

作用：装置侧读第 index 个 SvCB 当前各属性

```csharp
// 作用：装置侧读第 index 个 SvCB 当前各属性
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_info(IntPtr model, int index, IntPtr info);
Native.iec_sv_info(model.Handle, i, info);
```

#### `iec_sv_set_smp_rate`

作用：装置侧写采样率；正在发布时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_smp_rate(IntPtr model, int index, uint rate);
Native.iec_sv_set_smp_rate(model.Handle, i, rate);
```

#### `iec_sv_set_id`

作用：装置侧写 svID；正在发布时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sv_set_id(IntPtr model, int index, string svid);
Native.iec_sv_set_id(model.Handle, i, svid);
```

#### `iec_sv_set_smp_mod`

作用：装置侧写采样模式；Ed1 或正在发布时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_smp_mod(IntPtr model, int index, uint mod);
Native.iec_sv_set_smp_mod(model.Handle, i, mod);
```

#### `iec_sv_set_smp_synch`

作用：装置侧写采样同步标识；正在发布时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_smp_synch(IntPtr model, int index, uint synch);
Native.iec_sv_set_smp_synch(model.Handle, i, synch);
```

#### `iec_sv_set_datset`

作用：装置侧改采样值数据集；正在发布时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sv_set_datset(IntPtr model, int index, string datset);
Native.iec_sv_set_datset(model.Handle, i, datset);
```

#### `iec_sv_reserve`

作用：装置侧预留单播采样值；MSVCB 失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_reserve(IntPtr model, int index, int on, uint client_id);
Native.iec_sv_reserve(model.Handle, i, on, client_id);
```

#### `iec_sv_reserved`

作用：读单播采样值预留

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_reserved(IntPtr model, int index, out int on);
Native.iec_sv_reserved(model.Handle, i, out on);
```

#### `iec_sv_decode`

作用：解开采样值以太网帧：采样标识、采样计数、采样内容

```csharp
// 作用：解开采样值以太网帧：采样标识、采样计数、采样内容
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sv_decode(byte[] frame, UIntPtr len, string svid, UIntPtr svid_cap, out ushort smp_cnt, byte[] sample, out UIntPtr sample_len);
iec_sv_decode(frame, len, svid, svid_cap, smp_cnt, sample, sample_len);
```

#### `iec_sv_apply`

作用：按 svID/APPID/confRev 把采样值写入匹配的 SvCB 数据集

```csharp
// 作用：按 svID/APPID/confRev 把采样值写入匹配的 SvCB 数据集
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_apply(IntPtr model, byte[] frame, UIntPtr len);
iec_sv_apply(model.Handle, frame, len);
```

#### `iec_sv_live`

作用：订阅侧：该 SvCB 最近一帧是否未超时（缺省 1 秒）

```csharp
// 作用：订阅侧：该 SvCB 最近一帧是否未超时（缺省 1 秒）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_live(IntPtr model, int index);
iec_sv_live(model.Handle, index);
```

#### `iec_sv_phyaddr`

作用：读 SvCB.DstAddress（PHYCOMADDR）

```csharp
// 作用：读 SvCB.DstAddress（PHYCOMADDR）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_phyaddr(IntPtr model, int index, byte[] mac, out byte prio, out ushort vlan, out ushort appid);
iec_sv_phyaddr(model.Handle, index, mac, out prio, out vlan, out appid);
```

#### `iec_sv_set_phyaddr`

作用：写 SvCB.DstAddress；正在发布时失败

```csharp
// 作用：写 SvCB.DstAddress；正在发布时失败
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_phyaddr(IntPtr model, int index, byte[] mac, byte prio, ushort vlan, ushort appid);
iec_sv_set_phyaddr(model.Handle, index, mac, prio, vlan, appid);
```

### 以太网组帧

#### `iec_eth_apdu`

作用：从以太网帧取出 APDU

```csharp
// 作用：从以太网帧取出 APDU
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_eth_apdu(byte[] frame, UIntPtr cap, IntPtr dst[6], IntPtr src[6], int vlan, IntPtr prio, ushort vlan_id, ushort etype, ushort appid, byte[] apdu, UIntPtr apdu_len, int sim);
iec_eth_apdu(frame, (UIntPtr)buf.Length, dst[6], src[6], vlan, prio, vlan_id, etype, appid, apdu, apdu_len, sim);
```

#### `iec_eth_find`

作用：按网卡名或索引打开以太网口

```csharp
// 作用：按网卡名或索引打开以太网口
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_find(byte[] frame, UIntPtr len, ushort etype, out UIntPtr off);
iec_eth_find(frame, len, etype, off);
```

#### `iec_eth_apdu_body`

作用：从以太网帧取出 APDU 正文（去掉 9-2 头）

```csharp
// 作用：从以太网帧取出 APDU 正文（去掉 9-2 头）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_apdu_body(byte[] frame, UIntPtr len, ushort etype, byte[] apdu, out UIntPtr apdu_n);
iec_eth_apdu_body(frame, len, etype, apdu, apdu_n);
```

#### `iec_eth_92hdr`

作用：组 9-2 以太网头

```csharp
// 作用：组 9-2 以太网头
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_92hdr(byte[] frame, UIntPtr len, ushort etype, out ushort appid, out int sim);
iec_eth_92hdr(frame, len, etype, appid, sim);
```

#### `iec_eth_vlans`

作用：列出本机 VLAN 口

```csharp
// 作用：列出本机 VLAN 口
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_vlans(byte[] frame, UIntPtr len, out ushort outer, out ushort inner, out byte prio);
iec_eth_vlans(frame, len, outer, inner, prio);
```

#### `iec_eth_tci`

作用：组或解析 VLAN TCI

```csharp
// 作用：组或解析 VLAN TCI
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_tci(byte[] frame, UIntPtr len, out ushort outer, out ushort inner);
iec_eth_tci(frame, len, outer, inner);
```

#### `iec_eth_macs`

作用：列出本机以太网口 MAC

```csharp
// 作用：列出本机以太网口 MAC
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_macs(byte[] frame, UIntPtr len, byte[] dst, byte[] src);
iec_eth_macs(frame, len, dst, src);
```

#### `iec_parse_mac`

作用：把 MAC 文本解析成 6 字节

```csharp
// 作用：把 MAC 文本解析成 6 字节
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_parse_mac(string s, IntPtr mac[6]);
iec_parse_mac(s, mac[6]);
```

#### `iec_parse_appid`

作用：把 APPID 文本解析成 16 位整数

```csharp
// 作用：把 APPID 文本解析成 16 位整数
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_parse_appid(string s, out ushort appid);
iec_parse_appid(s, appid);
```

### 进程内日志与文件

#### `iec_lcb_count`

作用：模型里日志控制块个数

```csharp
// 作用：模型里日志控制块个数
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_count(IntPtr model);
iec_lcb_count(model.Handle);
```

#### `iec_lcb_id`

作用：第 index 个 LCB 的 LogRef（SCL logName）

```csharp
// 作用：第 index 个 LCB 的 LogRef（SCL logName）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_lcb_id(IntPtr model, int index);
Native.Text(Native.iec_lcb_id(model.Handle, i));
```

#### `iec_lcb_item`

作用：第 index 个 LCB 的 MMS 名 LN$LG$name

```csharp
// 作用：第 index 个 LCB 的 MMS 名 LN$LG$name
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_lcb_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);
iec_lcb_item(model.Handle, i, item, (UIntPtr)item.Capacity);
```

#### `iec_lcb_datset`

作用：第 index 个 LCB 的 DatSet（SCL datSet 名）

```csharp
// 作用：第 index 个 LCB 的 DatSet（SCL datSet 名）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_lcb_datset(IntPtr model, int index);
Native.Text(Native.iec_lcb_datset(model.Handle, i));
```

#### `iec_lcb_enabled`

作用：第 index 个 LCB 是否记日志

```csharp
// 作用：第 index 个 LCB 是否记日志
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_enabled(IntPtr model, int index);
Native.iec_lcb_enabled(model.Handle, i);
```

#### `iec_lcb_enable`

作用：装置侧打开或关闭日志记录

```csharp
// 作用：装置侧打开或关闭日志记录
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_enable(IntPtr model, int index, int enabled);
Native.iec_lcb_enable(model.Handle, i, enabled);
```

#### `iec_lcb_info`

作用：装置侧读第 index 个 LCB 当前各属性

```csharp
// 作用：装置侧读第 index 个 LCB 当前各属性
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_info(IntPtr model, int index, IntPtr info);
Native.iec_lcb_info(model.Handle, i, info);
```

#### `iec_lcb_set_trgops`

作用：装置侧写日志触发条件；正在记日志时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_set_trgops(IntPtr model, int index, uint bits);
Native.iec_lcb_set_trgops(model.Handle, i, bits);
```

#### `iec_lcb_set_intgpd`

作用：装置侧写日志完整性周期；正在记日志时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_set_intgpd(IntPtr model, int index, uint ms);
Native.iec_lcb_set_intgpd(model.Handle, i, ms);
```

#### `iec_lcb_set_buftm`

作用：装置侧写日志缓冲等待时间；正在记日志时失败。大于 0 时到点才写出。

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_set_buftm(IntPtr model, int index, uint ms);
Native.iec_lcb_set_buftm(model.Handle, i, ms);
```

#### `iec_lcb_set_datset`

作用：装置侧改日志数据集；正在记日志时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_lcb_set_datset(IntPtr model, int index, string datset);
Native.iec_lcb_set_datset(model.Handle, i, datset);
```

#### `iec_lcb_set_logref`

作用：装置侧写日志引用；正在记日志时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_lcb_set_logref(IntPtr model, int index, string logref);
Native.iec_lcb_set_logref(model.Handle, i, logref);
```

#### `iec_lcb_set_optflds`

作用：装置侧写日志可选字段；正在记日志时失败

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_set_optflds(IntPtr model, int index, uint bits);
Native.iec_lcb_set_optflds(model.Handle, i, bits);
```

#### `iec_log_write`

作用：向指定进程内日志追加一条文本。时间是 Unix 秒。

```csharp
// 作用：向指定进程内日志追加一条文本。时间是 Unix 秒。
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_log_write(IntPtr model, string name, string text);
iec_log_write(model.Handle, name, text);
```

#### `iec_log_count`

作用：读指定进程内日志当前条数

```csharp
// 作用：读指定进程内日志当前条数
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_log_count(IntPtr model, string name);
iec_log_count(model.Handle, name);
```

#### `iec_log_status`

作用：装置侧 Journal 状态

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_log_status(IntPtr model, string name, out uint entries);
model.LogStatus(name, out entries);
```

#### `iec_file_add`

作用：向模型加入一份进程内文件副本

```csharp
// 作用：向模型加入一份进程内文件副本
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_file_add(IntPtr model, string name, byte[] data, UIntPtr len);
iec_file_add(model.Handle, name, data, len);
```

#### `iec_file_get`

作用：按文件名取出进程内文件内容和长度

```csharp
// 作用：按文件名取出进程内文件内容和长度
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_file_get(IntPtr model, string name, byte[] data, out UIntPtr len);
iec_file_get(model.Handle, name, data, len);
```

#### `iec_file_delete`

作用：删除模型里的进程内文件

```csharp
// 作用：删除模型里的进程内文件
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_file_delete(IntPtr model, string name);
iec_file_delete(model.Handle, name);
```

#### `iec_file_rename`

作用：给进程内文件改名（from 旧名，to 新名）

```csharp
// 作用：给进程内文件改名（from 旧名，to 新名）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_file_rename(IntPtr model, string from, string to);
iec_file_rename(model.Handle, from, to);
```

#### `iec_log_read`

作用：装置侧读全部日志注解

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_log_read(IntPtr model, string name, StringBuilder buf, UIntPtr cap);
Native.iec_log_read(model.Handle, name, buf, cap);
```

#### `iec_log_clear`

作用：装置侧 initializeJournal

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_log_clear(IntPtr model, string name);
Native.iec_log_clear(model.Handle, name);
```

#### `iec_file_dir`

作用：进程内文件目录

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_file_dir(IntPtr model, StringBuilder buf, UIntPtr cap);
Native.iec_file_dir(model.Handle, buf, cap);
```

### 运行时 tick

#### `iec_runtime_tick`

作用：推进控制超时、报告周期和 GOOSE 重传

```csharp
// 作用：推进控制超时、报告周期和 GOOSE 重传
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_runtime_tick(IntPtr model, uint now_ms);
iec_runtime_tick(model.Handle, now_ms);
```

### MMS 服务端

#### `iec_server_create`

作用：按模型创建 MMS 服务端，失败返回空

```csharp
// 作用：按模型创建 MMS 服务端，失败返回空
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_server_create(IntPtr model);
// 已封装：
Native.iec_server_create(model.Handle);
```

#### `iec_server_destroy`

作用：关闭监听并释放服务端

```csharp
// 作用：关闭监听并释放服务端
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_server_destroy(IntPtr server);
// 已封装：
Native.iec_server_destroy(s);
```

#### `iec_server_listen`

作用：绑定 IP/端口开始监听；port 为 0 由系统分配

```csharp
// 作用：绑定 IP/端口开始监听；port 为 0 由系统分配
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_listen(IntPtr server, string bind_ip, ushort port);
// 已封装：
Native.iec_server_listen(s, ip, port);
```

#### `iec_server_port`

作用：读实际监听端口

```csharp
// 作用：读实际监听端口
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern ushort iec_server_port(IntPtr server);
// 已封装：
Native.iec_server_port(s);
```

#### `iec_server_conn_count`

作用：已接受的 MMS 连接数（含尚未关联）

```csharp
// 作用：已接受的 MMS 连接数（含尚未关联）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_conn_count(IntPtr server);
iec_server_conn_count(s);
```

#### `iec_server_set_max_conn`

作用：设置同时接受的 MMS 连接上限，夹在 1～IEC_MMS_ASSOC_MAX

```csharp
// 作用：设置同时接受的 MMS 连接上限，夹在 1～IEC_MMS_ASSOC_MAX
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_set_max_conn(IntPtr server, int n);
iec_server_set_max_conn(s, n);
```

#### `iec_server_set_assoc_hook`

作用：安装关联建立/拆除通知；fn 为空则取消

```csharp
// 作用：安装关联建立/拆除通知；fn 为空则取消
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_server_set_assoc_hook(IntPtr server, IntPtr fn, IntPtr user);
iec_server_set_assoc_hook(s, fn, NULL);
```

#### `iec_server_set_keepalive`

作用：设置服务端 TCP 保活；idle_s 为 0 关闭

```csharp
// 作用：服务端在报文传输前先做加密握手
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_set_keepalive(IntPtr server, int idle_s, int interval_s, int cnt);
iec_server_set_keepalive(s, idle_s, interval_s, cnt);
```

#### `iec_server_set_tls`

作用：服务端在报文传输前先做加密握手。路径超长失败，不截断

```csharp
// 作用：服务端在报文传输前先做加密握手
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_set_tls(IntPtr server, string cert_file, string key_file);
iec_server_set_tls(s, cert_file, key_file);
```

#### `iec_server_set_tls_ca`

作用：双向 TLS：握手时要客户端证书

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_set_tls_ca(IntPtr server, string ca_file);
iec_server_set_tls_ca(s, ca_file);
```

#### `iec_server_set_password`

作用：设置服务端 ACSE 口令；空串表示不要求认证。最长 255，超长失败，不截断

```csharp
// 作用：设置服务端 ACSE 口令；空串表示不要求认证
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_set_password(IntPtr server, string password);
iec_server_set_password(s, password);
```

#### `iec_server_set_acse_cert`

作用：IEC 62351-4：服务端 ACSE 证书

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_set_acse_cert(IntPtr server, string cert_file, string key_file, string ca_file);
iec_server_set_acse_cert(s, cert_file, key_file, ca_file);
```

#### `iec_server_set_osi`

作用：设置服务端 COTP CC/AARE 用的 TSEL/SSEL/PSEL/AP-title

```csharp
// 作用：设置服务端 COTP CC/AARE 用的 TSEL/SSEL/PSEL/AP-title
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_set_osi(IntPtr server, string tsel, string ssel, string psel, string ap_title, int ae_qual);
iec_server_set_osi(s, tsel, ssel, psel, ap_title, ae_qual);
```

#### `iec_tls_supported`

作用：本构建是否能做 MMS TLS 客户端握手

```csharp
// 作用：本构建是否能做 MMS TLS 客户端握手
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_tls_supported();
iec_tls_supported();
```

#### `iec_server_poll`

作用：在调用线程处理一次套接字事件；timeout_ms 为 0 只扫一遍。报告编码失败时丢掉该条最旧缓冲。

```csharp
// 作用：在调用线程处理一次套接字事件；timeout_ms 为 0 只扫一遍
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_poll(IntPtr server, int timeout_ms);
// 已封装：
Native.iec_server_poll(s, timeoutMs);
```

#### `iec_server_set_nonblock`

作用：服务端套接字非阻塞收包；缺省关闭。TLS 连接仍阻塞。

```csharp
// 作用：服务端套接字非阻塞收包；缺省关闭
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_set_nonblock(IntPtr server, int on);
Native.iec_server_set_nonblock(s, 1);
```

#### `iec_server_nonblock`

作用：服务端是否按非阻塞收包。空句柄返回 0。

```csharp
// 作用：服务端是否按非阻塞收包
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_nonblock(IntPtr server);
Native.iec_server_nonblock(s);
```

#### `iec_server_request_stop`

作用：请求停止 poll 循环

```csharp
// 作用：请求停止 poll 循环
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_server_request_stop(IntPtr server);
// 已封装：
Native.iec_server_request_stop(s);
```

#### `iec_server_running`

作用：服务端是否仍在运行

```csharp
// 作用：服务端是否仍在运行
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_running(IntPtr server);
// 已封装：
Native.iec_server_running(s);
```

### MMS 客户端·连接与会话

#### `iec_client_set_keepalive`

作用：设置客户端 TCP 保活，与服务端同一套参数

```csharp
// 作用：把认证口令写入关联请求
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_set_keepalive(IntPtr client, int idle_s, int interval_s, int cnt);
iec_client_set_keepalive(c, idle_s, interval_s, cnt);
```

#### `iec_client_set_password`

作用：把认证口令写入关联请求。最长 255，超长失败，不截断

```csharp
// 作用：把认证口令写入关联请求
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_password(IntPtr client, string password);
iec_client_set_password(c, password);
```

#### `iec_client_set_acse_cert`

作用：IEC 62351-4：客户端 ACSE 证书

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_acse_cert(IntPtr client, string cert_file, string key_file, string ca_file);
iec_client_set_acse_cert(c, cert_file, key_file, ca_file);
```

#### `iec_client_set_osi`

作用：设置传输层/会话层/表示层选择子和对象标题

```csharp
// 作用：设置传输层/会话层/表示层选择子和对象标题
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_osi(IntPtr client, string tsel, string ssel, string psel, string ap_title, int ae_qual);
iec_client_set_osi(c, tsel, ssel, psel, ap_title, ae_qual);
```

#### `iec_client_create`

作用：创建 MMS 客户端，失败返回空

```csharp
// 作用：创建 MMS 客户端，失败返回空
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_client_create();
// 已封装：
Native.iec_client_create();
```

#### `iec_client_destroy`

作用：关闭连接并释放客户端

```csharp
// 作用：关闭连接并释放客户端
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_client_destroy(IntPtr client);
// 已封装：
Native.iec_client_destroy(c);
```

#### `iec_client_connect`

作用：完成 TCP、COTP 和 MMS 关联

```csharp
// 作用：先做加密握手再完成关联
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_connect(IntPtr client, string host, ushort port, int timeout_ms);
// 已封装：
Native.iec_client_connect(c, host, port, timeoutMs);
```

#### `iec_client_connect_tls`

作用：先做加密握手再完成关联

```csharp
// 作用：先做加密握手再完成关联
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_connect_tls(IntPtr client, string host, ushort port, int timeout_ms, string ca_file);
iec_client_connect_tls(c, "127.0.0.1", port, timeout_ms, ca_file);
```

#### `iec_client_set_tls`

作用：设置客户端证书，随后 connect_tls 送给对端

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_tls(IntPtr client, string cert_file, string key_file);
iec_client_set_tls(c, cert_file, key_file);
```

#### `iec_client_max_pdu`

作用：关联协商的 MMS PDU 上限

```csharp
// 作用：关联协商的 MMS PDU 上限
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_client_max_pdu(IntPtr client);
iec_client_max_pdu(c);
```

#### `iec_client_outstanding`

作用：关联协商的未完成确认请求上限

```csharp
// 作用：关联协商的未完成确认请求上限
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_client_outstanding(IntPtr client);
iec_client_outstanding(c);
```

#### `iec_client_read_report`

作用：读一条服务端主动送来的信息报告

```csharp
// 作用：读一条服务端主动送来的信息报告
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_read_report(IntPtr client, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_read_report(c, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_client_close`

作用：关闭连接，不释放客户端对象

```csharp
// 作用：取消最近一次尚未完成的确认请求，连接仍可用
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_client_close(IntPtr client);
// 已封装：
Native.iec_client_close(c);
```

#### `iec_client_cancel`

作用：取消最近一次尚未完成的确认请求，连接仍可用

```csharp
// 作用：取消最近一次尚未完成的确认请求，连接仍可用
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_cancel(IntPtr client);
iec_client_cancel(c);
```

#### `iec_client_last_invoke`

作用：最近一次已发出确认请求的 invokeID；尚未发过为 0

```csharp
// 作用：最近一次已发出确认请求的 invokeID；尚未发过为 0
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_client_last_invoke(IntPtr client);
iec_client_last_invoke(c);
```

#### `iec_client_post_read`

作用：发出读请求但不收响应，占用一条 outstanding

```csharp
// 作用：发出读请求但不收响应，占用一条 outstanding
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_post_read(IntPtr client, string domain, string item);
iec_client_post_read(c, domain, item);
```

#### `iec_client_post_write`

作用：发出写请求但不收响应，占用一条 outstanding

```csharp
// 作用：发出写请求但不收响应，占用一条 outstanding
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_post_write(IntPtr client, string domain, string item, IntPtr val, UIntPtr n);
iec_client_post_write(c, domain, item, val, n);
```

#### `iec_client_wait_mms`

作用：收取一条 MMS PDU（配合 post_read / post_write）

```csharp
// 作用：收取一条 MMS PDU（配合 post_read / post_write）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_wait_mms(IntPtr client, byte[] resp, UIntPtr cap, out UIntPtr out_len);
iec_client_wait_mms(c, resp, cap, out_len);
```

#### `iec_client_set_nonblock`

作用：客户端套接字非阻塞收包；缺省关闭

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_set_nonblock(IntPtr client, int on);
Native.iec_client_set_nonblock(c, 1);
```

#### `iec_client_nonblock`

作用：客户端是否按非阻塞收包

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_nonblock(IntPtr client);
Native.iec_client_nonblock(c);
```

#### `iec_client_poll`

作用：非阻塞时扫一次套接字

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_poll(IntPtr client, int timeout_ms);
Native.iec_client_poll(c, 20);
```

#### `iec_client_cancel_invoke`

作用：取消指定 invoke 的未完成确认请求

```csharp
// 作用：取消指定 invoke 的未完成确认请求
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_cancel_invoke(IntPtr client, uint invoke);
iec_client_cancel_invoke(c, invoke);
```

#### `iec_trk_last`

作用：读出最近一次服务跟踪；没有记过时 service 为 IEC_TRK_NONE

```csharp
// 作用：强制中止关联，成功后不再发请求
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_trk_last(IntPtr model, out IecTrk trk);
iec_trk_last(model.Handle, out trk);
```

#### `iec_client_abort`

作用：强制中止关联，成功后不再发请求

```csharp
// 作用：强制中止关联，成功后不再发请求
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_abort(IntPtr client);
iec_client_abort(c);
```

#### `iec_client_release`

作用：正常结束关联，成功后不再发请求

```csharp
// 作用：正常结束关联，成功后不再发请求
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_release(IntPtr client);
iec_client_release(c);
```

#### `iec_client_last_error`

作用：最近一次客户端错误文本；没有错误时是空串

```csharp
// 作用：最近一次客户端错误文本；没有错误时是空串
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_client_last_error(IntPtr client);
iec_client_last_error(c);
```

### MMS 客户端·数据集

#### `iec_client_dataset_names`

作用：列出该域名下的数据集名

```csharp
// 作用：列出该域名下的数据集名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_dataset_names(IntPtr client, string domain, string buf, UIntPtr cap);
iec_client_dataset_names(c, "DEMOLD0", buf, (UIntPtr)buf.Length);
```

#### `iec_client_read_dataset`

作用：读数据集各成员当前值

```csharp
// 作用：读数据集各成员当前值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_dataset(IntPtr client, string domain, string item, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_read_dataset(c, "DEMOLD0", item, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_client_dataset_dir`

作用：列出数据集成员名

```csharp
// 作用：列出数据集成员名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_dataset_dir(IntPtr client, string domain, string item, string buf, UIntPtr cap);
iec_client_dataset_dir(c, "DEMOLD0", item, buf, (UIntPtr)buf.Length);
```

#### `iec_client_create_dataset`

作用：创建数据集

```csharp
// 作用：写数据集各成员当前值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_create_dataset(IntPtr client, string domain, string item, IntPtr items, int nmem);
iec_client_create_dataset(c, "DEMOLD0", item, items, nmem);
```

#### `iec_client_write_dataset`

作用：写数据集各成员当前值

```csharp
// 作用：写数据集各成员当前值
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_dataset(IntPtr client, string domain, string item, byte[] values, UIntPtr len);
iec_client_write_dataset(c, "DEMOLD0", item, values, len);
```

#### `iec_client_delete_dataset`

作用：删除数据集

```csharp
// 作用：删除数据集
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_delete_dataset(IntPtr client, string domain, string item);
iec_client_delete_dataset(c, "DEMOLD0", item);
```

### MMS 客户端·文件

#### `iec_client_file_open`

作用：打开远端文件，写出句柄和长度

```csharp
// 作用：打开远端文件，写出句柄和长度
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_open(IntPtr client, string name, out int frsm, out int size);
iec_client_file_open(c, name, frsm, size);
```

#### `iec_client_file_read`

作用：按句柄读一块远端文件内容

```csharp
// 作用：按句柄读一块远端文件内容
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_file_read(IntPtr client, int frsm, byte[] dst, UIntPtr cap, out UIntPtr out_len, out int more);
iec_client_file_read(c, frsm, buf, (UIntPtr)buf.Length, out nout, more);
```

#### `iec_client_file_close`

作用：关闭远端文件句柄

```csharp
// 作用：关闭远端文件句柄
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_file_close(IntPtr client, int frsm);
iec_client_file_close(c, frsm);
```

#### `iec_client_file_delete`

作用：删除远端文件

```csharp
// 作用：删除远端文件
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_delete(IntPtr client, string name);
iec_client_file_delete(c, name);
```

#### `iec_client_file_rename`

作用：远端文件改名

```csharp
// 作用：远端文件改名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_rename(IntPtr client, string from, string to);
iec_client_file_rename(c, from, to);
```

#### `iec_client_file_dir`

作用：列出远端文件名

```csharp
// 作用：列出远端文件名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_dir(IntPtr client, string buf, UIntPtr cap);
iec_client_file_dir(c, buf, (UIntPtr)buf.Length);
```

#### `iec_client_file_attr`

作用：读远端文件长度和最近修改时间

```csharp
// 作用：读远端文件长度和最近修改时间
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_attr(IntPtr client, string name, out int size, out int mtime);
iec_client_file_attr(c, name, size, mtime);
```

#### `iec_client_file_obtain`

作用：把源文件拉到服务端目标名（对端来取或进程内复制）

```csharp
// 作用：把源文件拉到服务端目标名（对端来取或进程内复制）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_obtain(IntPtr client, string source, string dest);
iec_client_file_obtain(c, source, dest);
```

#### `iec_client_file_add`

作用：在客户端侧准备文件，供对端来拉

```csharp
// 作用：在客户端侧准备文件，供对端来拉
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_add(IntPtr client, string name, byte[] data, UIntPtr len);
iec_client_file_add(c, name, data, len);
```

#### `iec_client_set_file_chunk`

作用：设置客户端作为文件服务时的 FileRead 块长

```csharp
// C: int iec_client_set_file_chunk(IecClient *client, size_t n);
Native.iec_client_set_file_chunk(c, n);
```

#### `iec_client_file_chunk`

作用：读客户端作为文件服务时的 FileRead 块长

```csharp
// C: size_t iec_client_file_chunk(const IecClient *client);
Native.iec_client_file_chunk(c);
```

#### `iec_client_file_get`

作用：GetFile：连续 FileOpen/FileRead/FileClose 把内容写入 dst

```csharp
// 作用：GetFile：连续 FileOpen/FileRead/FileClose 把内容写入 dst
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_get(IntPtr client, string name, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_file_get(c, name, buf, (UIntPtr)buf.Length, out nout);
```

### MMS 客户端·控制块与定值组

#### `iec_client_get_rcb`

作用：读出缓冲或非缓冲报告控制块当前各属性。任一项失败则整次失败。

```csharp
// 作用：读出缓冲或非缓冲报告控制块当前各属性。任一项失败则整次失败。
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_get_rcb(IntPtr client, string domain, string item, out IecRcbInfo info);
iec_client_get_rcb(c, "DEMOLD0", item, &rcb);
```

#### `iec_client_get_gocb`

作用：读出 GOOSE 控制块当前各属性

```csharp
// 作用：读出 GOOSE 控制块当前各属性
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_get_gocb(IntPtr client, string domain, string item, out IecGoCbInfo info);
iec_client_get_gocb(c, "DEMOLD0", item, &gocb);
```

#### `iec_client_get_svcb`

作用：读出组播或单播采样值控制块当前各属性

```csharp
// 作用：读出组播或单播采样值控制块当前各属性
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_get_svcb(IntPtr client, string domain, string item, out IecSvCbInfo info);
iec_client_get_svcb(c, "DEMOLD0", item, &svcb);
```

#### `iec_client_get_sgcb`

作用：读出定值组控制块当前各属性

```csharp
// 作用：读出定值组控制块当前各属性
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_get_sgcb(IntPtr client, string domain, string item, out IecSgCbInfo info);
iec_client_get_sgcb(c, "DEMOLD0", item, &sgcb);
```

#### `iec_client_sg_select_active`

作用：切换当前生效的定值组，组号从 1 起

```csharp
// 作用：切换当前生效的定值组，组号从 1 起
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_sg_select_active(IntPtr client, string domain, string item, uint sg);
iec_client_sg_select_active(c, "DEMOLD0", item, sg);
```

#### `iec_client_sg_select_edit`

作用：选定要编辑的定值组，组号从 1 起

```csharp
// 作用：选定要编辑的定值组，组号从 1 起
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_sg_select_edit(IntPtr client, string domain, string item, uint sg);
iec_client_sg_select_edit(c, "DEMOLD0", item, sg);
```

#### `iec_client_sg_confirm`

作用：确认编辑组，新定值要等切换到激活组后才读到

```csharp
// 作用：确认编辑组，新定值要等切换到激活组后才读到
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_sg_confirm(IntPtr client, string domain, string item);
iec_client_sg_confirm(c, "DEMOLD0", item);
```

#### `iec_client_get_lcb`

作用：读出日志控制块当前各属性

```csharp
// 作用：读出日志控制块当前各属性
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_get_lcb(IntPtr client, string domain, string item, out IecLcbInfo info);
iec_client_get_lcb(c, "DEMOLD0", item, &lcb);
```

#### `iec_client_cb_enable`

作用：打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志

```csharp
// 作用：打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_cb_enable(IntPtr client, string domain, string item, int enabled);
iec_client_cb_enable(c, "DEMOLD0", "LLN0$GO$gcb", 1);
```

#### `iec_client_cb_enabled`

作用：读控制块当前是否已打开（0 关，1 开）

```csharp
// 作用：读控制块当前是否已打开（0 关，1 开）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_cb_enabled(IntPtr client, string domain, string item, out int enabled);
```

#### `iec_client_report_gi`

作用：对该报告发总召唤，立刻上送当前数据集

```csharp
// 作用：对该报告发总召唤，立刻上送当前数据集
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_gi(IntPtr client, string domain, string item);
iec_client_report_gi(c, "DEMOLD0", item);
```

#### `iec_client_report_purge` / `iec_client_read_phyaddr` / `iec_client_write_phyaddr`

作用：`iec_client_report_purge` — 清空缓冲报告里已缓存的条目；非缓冲报告没有这项
作用：`iec_client_read_phyaddr` — 读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）
作用：`iec_client_write_phyaddr` — 写 GOOSE/采样值目的地址；PRIORITY 0–7、VLAN-ID 0–4095；正在发布时不能改

```csharp
// 作用：清空缓冲报告里已缓存的条目；非缓冲报告没有这项
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_purge(IntPtr client, string domain, string item);
// 作用：读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_phyaddr(IntPtr client, string domain, string item, byte[] mac, out byte prio, out ushort vlan, out ushort appid);
// 作用：写 GOOSE/采样值目的地址；PRIORITY 0–7、VLAN-ID 0–4095；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_phyaddr(IntPtr client, string domain, string item, byte[] mac, byte prio, ushort vlan, ushort appid);
iec_client_report_purge(c, "DEMOLD0", "LLN0$BR$brcb01");
```

#### `iec_client_report_sync`

作用：按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告；非缓冲报告没有这项

```csharp
// 作用：按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告；非缓冲报告没有这项
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_sync(IntPtr client, string domain, string item, byte[] id);
iec_client_report_sync(c, "DEMOLD0", "LLN0$BR$brcb01", id);
```

#### `iec_client_report_optflds`

作用：设置报告可选字段（是否带序号、时标、数据集名等，10 位）；报告已打开时不能改

```csharp
// 作用：设置报告可选字段（是否带序号、时标、数据集名等，10 位）；报告已打开时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_optflds(IntPtr client, string domain, string item, uint bits);
iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01", bits);
```

#### `iec_client_report_trgops`

作用：设置报告触发条件（数据变化、品质变化、总召唤等，6 位）；报告已打开时不能改

```csharp
// 作用：设置报告触发条件（数据变化、品质变化、总召唤等，6 位）；报告已打开时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_trgops(IntPtr client, string domain, string item, uint bits);
iec_client_report_trgops(c, "DEMOLD0", "LLN0$BR$brcb01", bits);
```

#### `iec_client_report_buftm` / `iec_client_report_intgpd`

作用：`iec_client_report_buftm` — 设置报告缓冲等待时间（毫秒，到期再发）；报告已打开时不能改
作用：`iec_client_report_intgpd` — 设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）；报告已打开时不能改

```csharp
// 作用：设置报告缓冲等待时间（毫秒，到期再发）；报告已打开时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_buftm(IntPtr client, string domain, string item, uint ms);
// 作用：设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）；报告已打开时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_intgpd(IntPtr client, string domain, string item, uint ms);
iec_client_report_buftm(c, "DEMOLD0", "LLN0$BR$brcb01", 60000);
```

#### `iec_client_report_rptid` / `iec_client_report_datset`

作用：`iec_client_report_rptid` — 设置报告标识字符串；报告已打开时不能改
作用：`iec_client_report_datset` — 设置报告关联的数据集；报告已打开时不能改

```csharp
// 作用：设置报告标识字符串；报告已打开时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_rptid(IntPtr client, string domain, string item, string rptid);
// 作用：设置报告关联的数据集；报告已打开时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_datset(IntPtr client, string domain, string item, string datset);
iec_client_report_rptid(c, "DEMOLD0", "LLN0$BR$brcb01", "BR1");
```

#### `iec_client_gocb_mintime` / `iec_client_gocb_maxtime`

作用：`iec_client_gocb_mintime` — 设置 GOOSE 事件后最短重传间隔（毫秒）；正在发布时不能改
作用：`iec_client_gocb_maxtime` — 设置 GOOSE 稳定后心跳重传间隔（毫秒）；正在发布时不能改

```csharp
// 作用：设置 GOOSE 事件后最短重传间隔（毫秒）；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_gocb_mintime(IntPtr client, string domain, string item, uint ms);
// 作用：设置 GOOSE 稳定后心跳重传间隔（毫秒）；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_gocb_maxtime(IntPtr client, string domain, string item, uint ms);
iec_client_gocb_mintime(c, "DEMOLD0", "LLN0$GO$gcb", 10);
```

#### `iec_client_gocb_goid` / `iec_client_gocb_datset`

作用：`iec_client_gocb_goid` — 设置 GOOSE 应用标识；正在发布时不能改
作用：`iec_client_gocb_datset` — 设置 GOOSE 关联的数据集；正在发布时不能改

```csharp
// 作用：设置 GOOSE 应用标识；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_gocb_goid(IntPtr client, string domain, string item, string goid);
// 作用：设置 GOOSE 关联的数据集；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_gocb_datset(IntPtr client, string domain, string item, string datset);
iec_client_gocb_goid(c, "DEMOLD0", "LLN0$GO$gcb", "g1");
```

#### `iec_client_gocb_fixed`

作用：设置 GOOSE 报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改

```csharp
// 作用：设置 GOOSE 报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_gocb_fixed(IntPtr client, string domain, string item, int enable);
iec_client_gocb_fixed(c, "DEMOLD0", "LLN0$GO$gcb", 1);
```

#### `iec_client_svcb_smprate` / `iec_client_svcb_smpmod` / `iec_client_svcb_noasdu`

作用：`iec_client_svcb_smprate` — 设置采样率；正在发布时不能改
作用：`iec_client_svcb_smpmod` — 设置采样模式（按周波、按秒等）；第 1 版没有这项；正在发布时不能改
作用：`iec_client_svcb_smpsynch` — 设置采样同步标识：0 未同步，1 本地，2 全局；正在发布时不能改
作用：`iec_client_svcb_noasdu` — 设置一帧以太网里装几个采样块（1～255）；正在发布时不能改

```csharp
// 作用：设置采样率；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_smprate(IntPtr client, string domain, string item, uint rate);
// 作用：设置采样模式（按周波、按秒等）；第 1 版没有这项；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_smpmod(IntPtr client, string domain, string item, uint mod);
// 作用：设置采样同步标识：0 未同步，1 本地，2 全局；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_smpsynch(IntPtr client, string domain, string item, uint synch);
// 作用：设置一帧以太网里装几个采样块（1～255）；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_noasdu(IntPtr client, string domain, string item, uint n);
iec_client_svcb_smprate(c, "DEMOLD0", "LLN0$MS$svcb", 80);
```

#### `iec_client_svcb_svid` / `iec_client_svcb_optflds` / `iec_client_svcb_datset`

作用：`iec_client_svcb_svid` — 设置组播/单播采样标识；正在发布时不能改
作用：`iec_client_svcb_optflds` — 设置采样值可选字段（时标、采样率等，8 位）；正在发布时不能改
作用：`iec_client_svcb_fixed` — 设置采样值报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改
作用：`iec_client_svcb_datset` — 设置采样值关联的数据集；正在发布时不能改

```csharp
// 作用：设置组播/单播采样标识；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_svid(IntPtr client, string domain, string item, string svid);
// 作用：设置采样值可选字段（时标、采样率等，8 位）；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_optflds(IntPtr client, string domain, string item, uint bits);
// 作用：设置采样值报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_fixed(IntPtr client, string domain, string item, int enable);
// 作用：设置采样值关联的数据集；正在发布时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_datset(IntPtr client, string domain, string item, string datset);
iec_client_svcb_svid(c, "DEMOLD0", "LLN0$MS$svcb", svid);
```

#### `iec_client_lcb_trgops` / `iec_client_lcb_intgpd` / `iec_client_lcb_buftm`

作用：`iec_client_lcb_trgops` — 设置日志触发条件（数据变化等，6 位）；正在记日志时不能改
作用：`iec_client_lcb_intgpd` — 设置日志完整性周期（毫秒；0 表示不按周期记）；正在记日志时不能改
作用：`iec_client_lcb_buftm` — 设置日志缓冲等待时间（毫秒）；正在记日志时不能改

```csharp
// 作用：设置日志触发条件（数据变化等，6 位）；正在记日志时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_trgops(IntPtr client, string domain, string item, uint bits);
// 作用：设置日志完整性周期（毫秒；0 表示不按周期记）；正在记日志时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_intgpd(IntPtr client, string domain, string item, uint ms);
// 作用：设置日志缓冲等待时间（毫秒）；正在记日志时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_buftm(IntPtr client, string domain, string item, uint ms);
iec_client_lcb_intgpd(c, "DEMOLD0", "LLN0$LG$lcb", 50);
```

#### `iec_client_lcb_datset`

作用：设置日志关联的数据集；正在记日志时不能改

```csharp
// 作用：设置日志关联的数据集；正在记日志时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_datset(IntPtr client, string domain, string item, string datset);
iec_client_lcb_datset(c, "DEMOLD0", "LLN0$LG$lcb", "dsMeas");
```

#### `iec_client_lcb_logref`

作用：设置日志引用（记到哪本日志）；空串失败；正在记日志时不能改

```csharp
// 作用：设置日志引用（记到哪本日志）；空串失败；正在记日志时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_logref(IntPtr client, string domain, string item, string logref);
iec_client_lcb_logref(c, "DEMOLD0", "LLN0$LG$lcb", "LLN0");
```

#### `iec_client_lcb_optflds`

作用：设置日志条目要带哪些可选字段（序号、时标等，8 位）；正在记日志时不能改

```csharp
// 作用：设置日志条目要带哪些可选字段（序号、时标等，8 位）；正在记日志时不能改
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_optflds(IntPtr client, string domain, string item, uint bits);
iec_client_lcb_optflds(c, "DEMOLD0", "LLN0$LG$lcb", 0);
```

#### `iec_client_cb_reserve` / `iec_client_cb_reserved`

作用：`iec_client_cb_reserve` — 预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放
作用：`iec_client_cb_reserved` — 读预留状态：非缓冲报告/单播采样值是 0 或 1；缓冲报告/定值组是剩余秒，独占为 -1

```csharp
// 作用：预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_cb_reserve(IntPtr client, string domain, string item, int resv_tms);
// 作用：读预留状态：非缓冲报告/单播采样值是 0 或 1；缓冲报告/定值组是剩余秒，独占为 -1
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_cb_reserved(IntPtr client, string domain, string item, out int resv_tms);
iec_client_cb_reserve(c, "DEMOLD0", "LLN0$BR$brcb01", 3);
```

### MMS 客户端·日志与 GOOSE/SV 引用

#### `iec_client_log_read`

作用：读指定日志的全部条目到 buf

```csharp
// 作用：只读指定条目标识之后的日志条目
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_read(IntPtr client, string journal, string buf, UIntPtr cap);
iec_client_log_read(c, journal, buf, (UIntPtr)buf.Length);
```

#### `iec_client_log_after`

作用：只读指定条目标识之后的日志条目

```csharp
// 作用：只读指定条目标识之后的日志条目
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_after(IntPtr client, string journal, byte[] entry, UIntPtr n, string buf, UIntPtr cap);
iec_client_log_after(c, journal, entry, n, buf, (UIntPtr)buf.Length);
```

#### `iec_client_log_clear`

作用：清空指定日志

```csharp
// 作用：清空指定日志
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_clear(IntPtr client, string journal);
iec_client_log_clear(c, journal);
```

#### `iec_client_log_status`

作用：读当前日志条数

```csharp
// 作用：读当前日志条数
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_status(IntPtr client, string journal, out int entries);
iec_client_log_status(c, journal, entries);
```

#### `iec_client_log_names`

作用：列出服务器里的日志名

```csharp
// 作用：列出服务器里的日志名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_names(IntPtr client, string buf, UIntPtr cap);
iec_client_log_names(c, buf, (UIntPtr)buf.Length);
```

#### `iec_client_log_by_time`

作用：按起止时间读日志条目

```csharp
// 作用：按起止时间读日志条目
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_by_time(IntPtr client, string journal, uint start_ms, uint stop_ms, string buf, UIntPtr cap);
iec_client_log_by_time(c, journal, start_ms, stop_ms, buf, (UIntPtr)buf.Length);
```

#### `iec_client_ds_ref`

作用：读控制块所挂数据集的第 index 个成员名。缓冲不够失败不截断。

```csharp
// 作用：读控制块所挂数据集的第 index 个成员名。缓冲不够失败不截断。
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_ds_ref(IntPtr client, string domain, string cb, int index, string buf, UIntPtr cap);
iec_client_ds_ref(c, "DEMOLD0", cb, index, buf, (UIntPtr)buf.Length);
```

#### `iec_client_ds_element`

作用：查某成员在数据集里的序号，从 0 起

```csharp
// 作用：查某成员在数据集里的序号，从 0 起
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_ds_element(IntPtr client, string domain, string cb, string member, out int index);
iec_client_ds_element(c, "DEMOLD0", cb, member, index);
```

#### `iec_client_goose_ref`

作用：读 GOOSE 所挂数据集的第 index 个成员名

```csharp
// 作用：读 GOOSE 所挂数据集的第 index 个成员名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_goose_ref(IntPtr client, string domain, string gocb, int index, string buf, UIntPtr cap);
iec_client_goose_ref(c, "DEMOLD0", gocb, index, buf, (UIntPtr)buf.Length);
```

#### `iec_client_goose_element`

作用：查某成员在 GOOSE 数据集里的序号

```csharp
// 作用：查某成员在 GOOSE 数据集里的序号
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_goose_element(IntPtr client, string domain, string gocb, string member, out int index);
iec_client_goose_element(c, "DEMOLD0", gocb, member, index);
```

#### `iec_client_sv_ref`

作用：读采样值所挂数据集的第 index 个成员名

```csharp
// 作用：读采样值所挂数据集的第 index 个成员名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_sv_ref(IntPtr client, string domain, string svcb, int index, string buf, UIntPtr cap);
iec_client_sv_ref(c, "DEMOLD0", svcb, index, buf, (UIntPtr)buf.Length);
```

#### `iec_client_sv_element`

作用：查某成员在采样值数据集里的序号

```csharp
// 作用：查某成员在采样值数据集里的序号
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_sv_element(IntPtr client, string domain, string svcb, string member, out int index);
iec_client_sv_element(c, "DEMOLD0", svcb, member, index);
```

### MMS 客户端·目录与定义

#### `iec_client_name_count`

作用：该域名下命名变量个数

```csharp
// 作用：该域名下命名变量个数
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_name_count(IntPtr client, string domain);
iec_client_name_count(c, "DEMOLD0");
```

#### `iec_client_names`

作用：列出该域名下命名变量，每行一个 LN$FC$DO

```csharp
// 作用：列出该域名下命名变量，每行一个 LN$FC$DO
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_names(IntPtr client, string domain, string buf, UIntPtr cap);
iec_client_names(c, "DEMOLD0", buf, (UIntPtr)buf.Length);
```

#### `iec_client_names_of`

作用：按对象类列出名字

```csharp
// 作用：列出服务器目录（逻辑设备或文件等，kind 见目录类别）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_names_of(IntPtr client, string domain, int name_class, string buf, UIntPtr cap);
iec_client_names_of(c, "DEMOLD0", name_class, buf, (UIntPtr)buf.Length);
```

#### `iec_client_directory`

作用：列出服务器目录（逻辑设备或文件等，kind 见目录类别）

```csharp
// 作用：列出服务器目录（逻辑设备或文件等，kind 见目录类别）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_directory(IntPtr client, int kind, string buf, UIntPtr cap);
iec_client_directory(c, kind, buf, (UIntPtr)buf.Length);
```

#### `iec_client_server_dir`

作用：列出服务器里的逻辑设备名

```csharp
// 作用：列出服务器里的逻辑设备名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_server_dir(IntPtr client, string buf, UIntPtr cap);
iec_client_server_dir(c, buf, (UIntPtr)buf.Length);
```

#### `iec_client_identify`

作用：读对端自我介绍：厂商、型号、修订

```csharp
// 作用：读对端自我介绍：厂商、型号、修订
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_identify(IntPtr client, string vendor, UIntPtr vcap, string model, UIntPtr mcap, string rev, UIntPtr rcap);
iec_client_identify(c, vendor, (UIntPtr)buf.Length, model, (UIntPtr)buf.Length, rev, (UIntPtr)buf.Length);
```

#### `iec_client_status`

作用：读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行

```csharp
// 作用：读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_status(IntPtr client, out int logical, out int physical);
iec_client_status(c, logical, physical);
```

#### `iec_client_data_def`

作用：读数据定义：种类写成 bool、int、struct 等

```csharp
// 作用：读数据定义：种类写成 bool、int、struct 等
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_data_def(IntPtr client, string domain, string item, string kind, UIntPtr cap);
iec_client_data_def(c, "DEMOLD0", item, kind, (UIntPtr)buf.Length);
```

#### `iec_client_ln_dir`

作用：列出该逻辑设备下的逻辑节点名。缓冲不够失败不截断。

```csharp
// 作用：列出该逻辑设备下的逻辑节点名。缓冲不够失败不截断。
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_ln_dir(IntPtr client, string domain, string buf, UIntPtr cap);
iec_client_ln_dir(c, "DEMOLD0", buf, (UIntPtr)buf.Length);
```

#### `iec_client_ln_objects`

作用：按对象类列出该逻辑节点下的名字（报告、数据集等）

```csharp
// 作用：按对象类列出该逻辑节点下的名字（报告、数据集等）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_ln_objects(IntPtr client, string domain, string ln, int acsi, string buf, UIntPtr cap);
iec_client_ln_objects(c, "DEMOLD0", ln, acsi, buf, (UIntPtr)buf.Length);
```

#### `iec_client_data_dir`

作用：列出数据对象下的数据属性名

```csharp
// 作用：列出数据对象下的数据属性名
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_data_dir(IntPtr client, string domain, string item, string buf, UIntPtr cap);
iec_client_data_dir(c, "DEMOLD0", item, buf, (UIntPtr)buf.Length);
```

#### `iec_client_read_all`

作用：读该逻辑节点下各数据对象当前值（不含控制块）

```csharp
// 作用：读该逻辑节点下各数据对象当前值（不含控制块）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_all(IntPtr client, string domain, string ln, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_read_all(c, "DEMOLD0", ln, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_client_all_cb`

作用：列出该逻辑节点下各类控制块名字

```csharp
// 作用：列出该逻辑节点下各类控制块名字
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_all_cb(IntPtr client, string domain, string ln, string buf, UIntPtr cap);
iec_client_all_cb(c, "DEMOLD0", ln, buf, (UIntPtr)buf.Length);
```

#### `iec_client_all_cb_values`

作用：GetAllCBValues：按控制块读出当前 MMS Data

```csharp
// 作用：GetAllCBValues：按控制块读出当前 MMS Data
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_all_cb_values(IntPtr client, string domain, string ln, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_all_cb_values(c, "DEMOLD0", ln, buf, (UIntPtr)buf.Length, out nout);
```

### MMS 客户端·叶子读写与遥控

#### `iec_client_read_n`

作用：一次读多个 MMS 变量，各成员 Data 依次排在 dst。任一条失败则整次失败。

```csharp
// 作用：一次读多个 MMS 变量，各成员 Data 依次排在 dst。任一条失败则整次失败。
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_n(IntPtr client, string domain, IntPtr items, int nitem, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_read_n(c, "DEMOLD0", items, nitem, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_client_write_n`

作用：一次写多个 MMS 变量

```csharp
// 作用：一次写多个 MMS 变量
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_n(IntPtr client, string domain, IntPtr items, int nitem, byte[] values, UIntPtr len);
iec_client_write_n(c, "DEMOLD0", items, nitem, values, len);
```

#### `iec_client_read_bool`

作用：读 MMS 布尔叶子

```csharp
// 作用：读 MMS 布尔叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_bool(IntPtr client, string domain, string item, out int value);
// 已封装：
Native.iec_client_read_bool(c, domain, item, out int v);
```

#### `iec_client_write_bool`

作用：写 MMS 布尔叶子

```csharp
// 作用：写 MMS 布尔叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_bool(IntPtr client, string domain, string item, int value);
// 已封装：
Native.iec_client_write_bool(c, domain, item, v);
```

#### `iec_client_read_float`

作用：读 MMS 浮点叶子

```csharp
// 作用：读 MMS 浮点叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_float(IntPtr client, string domain, string item, out float value);
// 已封装：
Native.iec_client_read_float(c, domain, item, out float f);
```

#### `iec_client_write_float`

作用：写 MMS 浮点叶子

```csharp
// 作用：写 MMS 浮点叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_float(IntPtr client, string domain, string item, IntPtr value);
// 已封装：
Native.iec_client_write_float(c, domain, item, f);
```

#### `iec_client_read_double`

作用：读 MMS FLOAT64 叶子；32 位浮点会提升成 double

```csharp
// 作用：读 MMS FLOAT64 叶子；32 位浮点会提升成 double
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_double(IntPtr client, string domain, string item, out double value);
iec_client_read_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", out double d);
```

#### `iec_client_write_double`

作用：写 MMS FLOAT64 叶子

```csharp
// 作用：写 MMS FLOAT64 叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_double(IntPtr client, string domain, string item, double value);
iec_client_write_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", 2.718281828);
```

#### `iec_client_read_uint`

作用：读 MMS 无符号整数叶子

```csharp
// 作用：读 MMS 无符号整数叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_uint(IntPtr client, string domain, string item, out int value);
iec_client_read_uint(c, "DEMOLD0", item, value);
```

#### `iec_client_write_uint`

作用：写 MMS 无符号整数叶子

```csharp
// 作用：写 MMS 无符号整数叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_uint(IntPtr client, string domain, string item, uint value);
iec_client_write_uint(c, "DEMOLD0", item, value);
```

#### `iec_client_read_int`

作用：读 MMS 有符号整数叶子

```csharp
// 作用：读 MMS 有符号整数叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_int(IntPtr client, string domain, string item, out int value);
iec_client_read_int(c, "DEMOLD0", item, value);
```

#### `iec_client_write_int`

作用：写 MMS 有符号整数叶子

```csharp
// 作用：写 MMS 有符号整数叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_int(IntPtr client, string domain, string item, int value);
iec_client_write_int(c, "DEMOLD0", item, value);
```

#### `iec_client_read_int64`

作用：读 INT64；较短 INTEGER 会提升成 int64

```csharp
// 作用：读 INT64；较短 INTEGER 会提升成 int64
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_int64(IntPtr client, string domain, string item, out long value);
iec_client_read_int64(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", out long v);
```

#### `iec_client_write_int64`

作用：写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝

```csharp
// 作用：写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_int64(IntPtr client, string domain, string item, long value);
iec_client_write_int64(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", v);
```

#### `iec_client_read_int128`

作用：读 INT128；较短 INTEGER 会符号扩展成 16 字节

```csharp
// 作用：读 INT128；较短 INTEGER 会符号扩展成 16 字节
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_int128(IntPtr client, string domain, string item, byte[] be);
iec_client_read_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", be);
```

#### `iec_client_write_int128`

作用：写 INT128；超过目标叶子宽度会被拒绝

```csharp
// 作用：写 INT128；超过目标叶子宽度会被拒绝
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_int128(IntPtr client, string domain, string item, byte[] be);
iec_client_write_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", be);
```

#### `iec_client_read_uint64`

作用：读 INT64U；较短 Unsigned 会提升成 uint64

```csharp
// 作用：读 INT64U；较短 Unsigned 会提升成 uint64
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_uint64(IntPtr client, string domain, string item, out ulong value);
iec_client_read_uint64(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", out ulong v);
```

#### `iec_client_write_uint64`

作用：写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝

```csharp
// 作用：写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_uint64(IntPtr client, string domain, string item, ulong value);
iec_client_write_uint64(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", v);
```

#### `iec_client_read_uint128`

作用：读 INT128U；较短 Unsigned 会零扩展成 16 字节

```csharp
// 作用：读 INT128U；较短 Unsigned 会零扩展成 16 字节
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_uint128(IntPtr client, string domain, string item, byte[] be);
iec_client_read_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", be);
```

#### `iec_client_write_uint128`

作用：写 INT128U；超过目标叶子宽度会被拒绝

```csharp
// 作用：写 INT128U；超过目标叶子宽度会被拒绝
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_uint128(IntPtr client, string domain, string item, byte[] be);
iec_client_write_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", be);
```

#### `iec_client_write_control`

作用：写控制结构（控制值、来源、序号、时标、试验、检查）

```csharp
// 作用：写控制结构（控制值、来源、序号、时标、试验、检查）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_control(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);
iec_client_write_control(c, "DEMOLD0", item, ctl_val, ctl_num, test, check);
```

#### `iec_client_write_control_tm`

作用：定时控制：写带执行时刻的控制结构，到点才改状态

```csharp
// 作用：定时控制：写带执行时刻的控制结构，到点才改状态
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_control_tm(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check, IntPtr oper_tm[8]);
iec_client_write_control_tm(c, "DEMOLD0", item, ctl_val, ctl_num, test, check, oper_tm[8]);
```

#### `iec_client_control_note`

作用：取出最近一次控制捎带的失败原因或成功结束通知

```csharp
// 作用：取出最近一次控制捎带的失败原因或成功结束通知
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_control_note(IntPtr client, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_control_note(c, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_parse_control_note`

作用：解开控制信息报告：失败原因或成功结束通知

```csharp
// 作用：解开控制信息报告：失败原因或成功结束通知
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_parse_control_note(byte[] pdu, UIntPtr len, IntPtr outNote);
```

#### `iec_client_parse_control_note`

作用：解开本客户端最近一次控制信息报告

```csharp
// 作用：解开本客户端最近一次控制信息报告
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_parse_control_note(IntPtr client, IntPtr outNote);
```

#### `iec_client_read_bitstr`

作用：读 MMS 位串叶子

```csharp
// 作用：读 MMS 位串叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_bitstr(IntPtr client, string domain, string item, out int bits);
iec_client_read_bitstr(c, "DEMOLD0", item, bits);
```

#### `iec_client_write_bitstr`

作用：写 MMS 位串叶子

```csharp
// 作用：写 MMS 位串叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_bitstr(IntPtr client, string domain, string item, uint bits, int bit_len);
iec_client_write_bitstr(c, "DEMOLD0", item, bits, bit_len);
```

#### `iec_client_read_bitstr_bytes`

作用：读任意长度 MMS 位串到字节缓冲

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_bitstr_bytes(IntPtr client, string domain, string item, byte[] dst, UIntPtr cap, out int bit_len);
iec_client_read_bitstr_bytes(c, "DEMOLD0", item, dst, (UIntPtr)dst.Length, out bit_len);
```

#### `iec_client_write_bitstr_bytes`

作用：写任意长度 MMS 位串

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_bitstr_bytes(IntPtr client, string domain, string item, byte[] bytes, int bit_len);
iec_client_write_bitstr_bytes(c, "DEMOLD0", item, bytes, bit_len);
```

#### `iec_client_read_vis`

作用：读 MMS 可见字符串叶子

```csharp
// 作用：读 MMS 可见字符串叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_vis(IntPtr client, string domain, string item, string dst, UIntPtr cap);
iec_client_read_vis(c, "DEMOLD0", item, buf, (UIntPtr)buf.Length);
```

#### `iec_client_write_vis`

作用：写 MMS 可见字符串叶子

```csharp
// 作用：写 MMS 可见字符串叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_vis(IntPtr client, string domain, string item, string text);
iec_client_write_vis(c, "DEMOLD0", item, text);
```

#### `iec_client_set_vis_cap`

作用：记下可见字符串上限，写前按这个上限预检

```csharp
// 作用：记下可见字符串上限，写前按这个上限预检
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_vis_cap(IntPtr client, string domain, string item, int cap);
iec_client_set_vis_cap(c, "DEMOLD0", item, 32);
```

#### `iec_client_vis_cap`

作用：已记下的可见字符串上限

```csharp
// 作用：已记下的可见字符串上限
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_vis_cap(IntPtr client, string domain, string item);
iec_client_vis_cap(c, "DEMOLD0", item);
```

#### `iec_client_read_utf8`

作用：读 Unicode255；VisibleString 会按 UTF-8 文本收下

```csharp
// 作用：读 Unicode255；VisibleString 会按 UTF-8 文本收下
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_utf8(IntPtr client, string domain, string item, byte[] dst, UIntPtr cap);
iec_client_read_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", buf, (UIntPtr)buf.Length);
```

#### `iec_client_write_utf8`

作用：写 Unicode255，按 MMSString（0x90）编码

```csharp
// 作用：写 Unicode255，按 MMSString（0x90）编码
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_utf8(IntPtr client, string domain, string item, string text);
iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", text);
```

#### `iec_client_write_octets`

作用：写八位组叶子，常用于报告条目标识

```csharp
// 作用：写八位组叶子，常用于报告条目标识
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_octets(IntPtr client, string domain, string item, byte[] data, UIntPtr len);
iec_client_write_octets(c, "DEMOLD0", item, data, len);
```

#### `iec_client_read_octets`

作用：读 MMS 八位组叶子

```csharp
// 作用：读 MMS 八位组叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_octets(IntPtr client, string domain, string item, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_read_octets(c, "DEMOLD0", item, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_client_read_utc`

作用：读 MMS 8 字节 UTC 叶子

```csharp
// 作用：读 MMS 8 字节 UTC 叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_utc(IntPtr client, string domain, string item, IntPtr utc[8]);
iec_client_read_utc(c, "DEMOLD0", item, utc);
```

#### `iec_client_write_utc`

作用：写 MMS 8 字节 UTC 叶子

```csharp
// 作用：写 MMS 8 字节 UTC 叶子
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_utc(IntPtr client, string domain, string item, IntPtr utc[8]);
iec_client_write_utc(c, "DEMOLD0", item, utc);
```

#### `iec_sv_decode_n`

作用：解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate 等）

```csharp
// 作用：解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate 等）
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_decode_n(byte[] frame, UIntPtr len, IntPtr asdu, int max, out int out_n);
iec_sv_decode_n(frame, len, asdu, 8, out n);
```

#### `iec_sv_set_noasdu`

作用：设置一帧发布的 ASDU 个数 noASDU，夹在 1～255

```csharp
// 作用：解开收到的报告报文，取出报告标识、可选字段和成员数据
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_noasdu(IntPtr model, int index, int n);
iec_sv_set_noasdu(model.Handle, 0, 2);
```

#### `iec_report_parse` / `iec_client_parse_report`

作用：`iec_report_parse` — 解开收到的报告报文，取出报告标识、可选字段和成员数据
作用：`iec_client_parse_report` — 读一条已收到的报告，并按可选字段拆开

```csharp
// 作用：解开收到的报告报文，取出报告标识、可选字段和成员数据
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_parse(byte[] pdu, UIntPtr len, IntPtr info, byte[] data, UIntPtr cap, out UIntPtr data_len);
static extern int iec_report_inclusion(byte[] pdu, UIntPtr len, byte[] bits, UIntPtr cap, out int nbits);
static extern int iec_report_reason(byte[] pdu, UIntPtr len, byte[] reason, UIntPtr cap, out int nmem);
// 作用：读一条已收到的报告，并按可选字段拆开
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_parse_report(IntPtr client, IntPtr info, byte[] data, UIntPtr cap, out UIntPtr data_len);
iec_client_parse_report(c, info, buf, (UIntPtr)buf.Length, out n);
```

#### `iec_client_select`

作用：普通选择：读选择对象引用；空引用表示选不上

```csharp
// 作用：普通选择：读选择对象引用；空引用表示选不上
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_select(IntPtr client, string domain, string item, StringBuilder dst, UIntPtr cap);
iec_client_select(c, "DEMOLD0", "CSWI1$CO$Pos", sbo, (UIntPtr)sbo.Capacity);
```

#### `iec_client_select_with_value`

作用：带值选择：把控制值写进选择结构

```csharp
// 作用：带值选择：把控制值写进选择结构
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_select_with_value(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);
iec_client_select_with_value(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 1, 0, 0);
```

#### `iec_client_operate`

作用：执行控制：写操作结构并改过程状态

```csharp
// 作用：执行控制：写操作结构并改过程状态
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_operate(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);
iec_client_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 1, 1, 0, 0);
```

#### `iec_client_control_cancel`

作用：取消控制：解除当前选择

```csharp
// 作用：取消控制：解除当前选择
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_control_cancel(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);
iec_client_control_cancel(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 1, 0, 0);
```

#### `iec_client_time_operate`

作用：定时执行：改成操作结构再写执行时刻，到点才改状态

```csharp
// 作用：定时执行：改成操作结构再写执行时刻，到点才改状态
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_time_operate(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check, IntPtr oper_tm);
iec_client_time_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 1, 1, 0, 0, oper_tm);
```

#### `iec_sv_set_gmid`

作用：Ed2.1 起写入 ASDU 的 gmIdentity；空指针去掉该字段

```csharp
// 作用：Ed2.1 起写入 ASDU 的 gmIdentity；空指针去掉该字段
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_gmid(IntPtr model, int index, byte[] gm_id);
iec_sv_set_gmid(model.Handle, 0, gm);
```

#### `iec_sv_gmid`

作用：读出当前 SvCB 的 gmIdentity

```csharp
// 作用：读出当前 SvCB 的 gmIdentity
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_gmid(IntPtr model, int index, byte[] gm_id);
iec_sv_gmid(model.Handle, 0, gm);
```

#### `iec_sv_capture` / `iec_sv_set_qinq` / `iec_client_write_control_cmd`

```csharp
// 作用：把当前数据集打进采样队列；noASDU>1 时先多次 capture 再 publish
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_opt(IntPtr model, int index, uint opt);
static extern int iec_sv_capture(IntPtr model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_qinq(IntPtr model, int index, ushort outer);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_write_control_cmd(IntPtr client, string domain, string item, IntPtr cmd);
iec_sv_capture(model.Handle, 0);
```

#### `iec_client_data_def_text`

作用：GetDataDefinition 嵌套文本，如 struct{stVal:bool}

```csharp
// 作用：GetDataDefinition 嵌套文本，如 struct{stVal:bool}
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_data_def_text(IntPtr client, string domain, string item, StringBuilder text, UIntPtr cap);
iec_client_data_def_text(c, "DEMOLD0", "GGIO1$ST$Ind1", text, (UIntPtr)text.Capacity);
```

#### `iec_sg_set_bitstr` / `iec_sg_get_bitstr` / `iec_sg_set_bitstr_bytes` / `iec_sg_get_bitstr_bytes`

```csharp
// 作用：把位串定值写入当前编辑组
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_bitstr(IntPtr model, string refName, uint bits, int bitLen);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_bitstr(IntPtr model, string refName, out uint bits, out int bitLen);
iec_sg_set_bitstr(model.Handle, "DEMOLD0/LLN0.SetChk.setVal", 3, 2);
iec_sg_get_bitstr(model.Handle, "DEMOLD0/LLN0.SetChk.setVal", out bits, out bitLen);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_bitstr_bytes(IntPtr model, string refName, byte[] bytes, int bitLen);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_bitstr_bytes(IntPtr model, string refName, byte[] dst, UIntPtr cap, out int bitLen);
iec_sg_set_bitstr_bytes(model.Handle, "DEMOLD0/LLN0.SetBits.setVal", bytes, 40);
iec_sg_get_bitstr_bytes(model.Handle, "DEMOLD0/LLN0.SetBits.setVal", dst, (UIntPtr)dst.Length, out bitLen);
```

#### `iec_sg_set_uint128` / `iec_sg_get_uint128`

```csharp
// 作用：把 INT128U 定值写入当前编辑组
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_uint128(IntPtr model, string refName, byte[] be);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_uint128(IntPtr model, string refName, byte[] be);
iec_sg_set_uint128(model.Handle, "DEMOLD0/LLN0.SetU128.setVal", be);
iec_sg_get_uint128(model.Handle, "DEMOLD0/LLN0.SetU128.setVal", be);
```

#### `iec_sg_set_int128` / `iec_sg_get_int128`

```csharp
// 作用：把 INT128 定值写入当前编辑组
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_int128(IntPtr model, string refName, byte[] be);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_int128(IntPtr model, string refName, byte[] be);
iec_sg_set_int128(model.Handle, "DEMOLD0/LLN0.SetI128.setVal", be);
iec_sg_get_int128(model.Handle, "DEMOLD0/LLN0.SetI128.setVal", be);
```

#### `iec_sg_set_octet` / `iec_sg_get_octet`

```csharp
// 作用：把八位组定值写入当前编辑组
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_octet(IntPtr model, string refName, byte[] data, UIntPtr n);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_octet(IntPtr model, string refName, byte[] dst, UIntPtr cap, out UIntPtr outN);
iec_sg_set_octet(model.Handle, "DEMOLD0/LLN0.SetB.setVal", data, (UIntPtr)data.Length);
iec_sg_get_octet(model.Handle, "DEMOLD0/LLN0.SetB.setVal", dst, (UIntPtr)dst.Length, out n);
```

#### `iec_sg_set_utc` / `iec_sg_get_utc`

```csharp
// 作用：把 Timestamp/EntryTime 定值写入当前编辑组
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_utc(IntPtr model, string refName, byte[] utc);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_utc(IntPtr model, string refName, byte[] utc);
iec_sg_set_utc(model.Handle, "DEMOLD0/LLN0.SetT.setVal", utc);
iec_sg_get_utc(model.Handle, "DEMOLD0/LLN0.SetT.setVal", utc);
```

#### `iec_sg_set_utf8` / `iec_sg_get_utf8`

```csharp
// 作用：把 Unicode 定值写入当前编辑组
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_utf8(IntPtr model, string refName, string text);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_utf8(IntPtr model, string refName, StringBuilder dst, UIntPtr cap);
iec_sg_set_utf8(model.Handle, "DEMOLD0/LLN0.SetUs.setVal", "α");
iec_sg_get_utf8(model.Handle, "DEMOLD0/LLN0.SetUs.setVal", text, (UIntPtr)text.Capacity);
```

#### `iec_sg_set_double` / `iec_sg_get_double`

```csharp
// 作用：把 FLOAT64 定值写入当前编辑组
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_double(IntPtr model, string refName, double value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_double(IntPtr model, string refName, out double value);
iec_sg_set_double(model.Handle, "DEMOLD0/LLN0.SetF64.setVal", 2.718281828);
iec_sg_get_double(model.Handle, "DEMOLD0/LLN0.SetF64.setVal", out d);
```

#### `iec_sg_set_uint64` / `iec_sg_get_uint64`

```csharp
// 作用：把 INT64U 定值写入当前编辑组
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_uint64(IntPtr model, string refName, ulong value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_uint64(IntPtr model, string refName, out ulong value);
iec_sg_set_uint64(model.Handle, "DEMOLD0/LLN0.SetU64.setVal", 1UL << 40);
iec_sg_get_uint64(model.Handle, "DEMOLD0/LLN0.SetU64.setVal", out uz);
```

#### `iec_sg_set_int64` / `iec_sg_get_int64`

```csharp
// 作用：把 INT64 定值写入当前编辑组
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_int64(IntPtr model, string refName, long value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_int64(IntPtr model, string refName, out long value);
iec_sg_set_int64(model.Handle, "DEMOLD0/LLN0.SetI64.setVal", 1L << 40);
iec_sg_get_int64(model.Handle, "DEMOLD0/LLN0.SetI64.setVal", out z);
```

#### `iec_sg_set_int` / `iec_sg_get_int` / `iec_sg_set_float` / `iec_sg_get_float` / `iec_sg_set_vis` / `iec_sg_get_vis`

```csharp
// 作用：把整数定值写入当前编辑组
iec_sg_set_int(model.Handle, "DEMOLD0/LLN0.SetI.setVal", 42);
iec_sg_get_float(model.Handle, "DEMOLD0/LLN0.SetF.setVal", out f);
// iec_sg_get_vis / iec_sg_get_utf8：目标缓冲装不下返回 IEC_ERR_ARG，不截断。
```

#### `iec_node_substitute_int` / `iec_node_substitute_float` / `iec_node_substitute_vis`

```csharp
// 作用：用整数取代叶子
iec_node_substitute_float(n, 1, 1.25f, 0);
```

## 其余公开接口

#### `iec_time_accuracy`

作用：iec_time_accuracy

```csharp
// C: int iec_time_accuracy(const uint8_t utc[8]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_time_accuracy
Native.iec_time_accuracy(...);
```

#### `iec_time_not_sync`

作用：iec_time_not_sync

```csharp
// C: int iec_time_not_sync(const uint8_t utc[8]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_time_not_sync
Native.iec_time_not_sync(...);
```

#### `iec_model_load_file_ied`

作用：iec_model_load_file_ied

```csharp
// C: int iec_model_load_file_ied(IecModel *model, const char *path, const char *ied, const char *ap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_load_file_ied
Native.iec_model_load_file_ied(...);
```

#### `iec_model_load_memory_ied`

作用：iec_model_load_memory_ied

```csharp
// C: int iec_model_load_memory_ied(IecModel *model, const char *xml, size_t len, const char *ied, const char *ap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_load_memory_ied
Native.iec_model_load_memory_ied(...);
```

#### `iec_scl_ied_names`

作用：iec_scl_ied_names

```csharp
// C: int iec_scl_ied_names(const char *xml, size_t len, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_scl_ied_names
Native.iec_scl_ied_names(...);
```

#### `iec_scl_ap_names`

作用：iec_scl_ap_names

```csharp
// C: int iec_scl_ap_names(const char *xml, size_t len, const char *ied, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_scl_ap_names
Native.iec_scl_ap_names(...);
```

#### `iec_scl_ied_names_file`

作用：iec_scl_ied_names_file

```csharp
// C: int iec_scl_ied_names_file(const char *path, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_scl_ied_names_file
Native.iec_scl_ied_names_file(...);
```

#### `iec_scl_ap_names_file`

作用：iec_scl_ap_names_file

```csharp
// C: int iec_scl_ap_names_file(const char *path, const char *ied, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_scl_ap_names_file
Native.iec_scl_ap_names_file(...);
```

#### `iec_model_server_dir`

作用：iec_model_server_dir

```csharp
// C: int iec_model_server_dir(const IecModel *model, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_server_dir
Native.iec_model_server_dir(...);
```

#### `iec_model_ln_dir`

作用：iec_model_ln_dir

```csharp
// C: int iec_model_ln_dir(const IecModel *model, const char *domain, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ln_dir
Native.iec_model_ln_dir(...);
```

#### `iec_model_ln_objects`

作用：iec_model_ln_objects

```csharp
// C: int iec_model_ln_objects(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ln_objects
Native.iec_model_ln_objects(...);
```

#### `iec_model_dataset_dir`

作用：iec_model_dataset_dir

```csharp
// C: int iec_model_dataset_dir(const IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_dataset_dir
Native.iec_model_dataset_dir(...);
```

#### `iec_model_data_dir`

作用：iec_model_data_dir

```csharp
// C: int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_data_dir
Native.iec_model_data_dir(...);
```

#### `iec_model_data_def`

作用：iec_model_data_def

```csharp
// C: int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_data_def
Native.iec_model_data_def(...);
```

#### `iec_model_data_def_text`

作用：iec_model_data_def_text

```csharp
// C: int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_data_def_text
Native.iec_model_data_def_text(...);
```

#### `iec_model_data_read`

作用：iec_model_data_read

```csharp
// C: int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_data_read
Native.iec_model_data_read(...);
```

#### `iec_model_data_write`

作用：iec_model_data_write

```csharp
// C: int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_data_write
Native.iec_model_data_write(...);
```

#### `iec_model_all_cb`

作用：iec_model_all_cb

```csharp
// C: int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_all_cb
Native.iec_model_all_cb(...);
```

#### `iec_model_all_cb_values`

作用：iec_model_all_cb_values

```csharp
// C: int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_all_cb_values
Native.iec_model_all_cb_values(...);
```

#### `iec_model_set_status`

作用：iec_model_set_status

```csharp
// C: int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_set_status
Native.iec_model_set_status(...);
```

#### `iec_model_ds_ref`

作用：iec_model_ds_ref

```csharp
// C: int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ds_ref
Native.iec_model_ds_ref(...);
```

#### `iec_model_ds_element`

作用：iec_model_ds_element

```csharp
// C: int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member, int *index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ds_element
Native.iec_model_ds_element(...);
```

#### `iec_model_ip`

作用：iec_model_ip

```csharp
// C: int iec_model_ip(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ip
Native.iec_model_ip(...);
```

#### `iec_model_ip_subnet`

作用：iec_model_ip_subnet

```csharp
// C: int iec_model_ip_subnet(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ip_subnet
Native.iec_model_ip_subnet(...);
```

#### `iec_model_ip_gateway`

作用：iec_model_ip_gateway

```csharp
// C: int iec_model_ip_gateway(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ip_gateway
Native.iec_model_ip_gateway(...);
```

#### `iec_model_ipv6`

作用：iec_model_ipv6

```csharp
// C: int iec_model_ipv6(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ipv6
Native.iec_model_ipv6(...);
```

#### `iec_model_ipv6_subnet`

作用：iec_model_ipv6_subnet

```csharp
// C: int iec_model_ipv6_subnet(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ipv6_subnet
Native.iec_model_ipv6_subnet(...);
```

#### `iec_model_ipv6_gateway`

作用：iec_model_ipv6_gateway

```csharp
// C: int iec_model_ipv6_gateway(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ipv6_gateway
Native.iec_model_ipv6_gateway(...);
```

#### `iec_model_mms_port`

作用：iec_model_mms_port

```csharp
// C: uint16_t iec_model_mms_port(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_mms_port
Native.iec_model_mms_port(...);
```

#### `iec_model_server_timeout`

作用：iec_model_server_timeout

```csharp
// C: uint32_t iec_model_server_timeout(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_server_timeout
Native.iec_model_server_timeout(...);
```

#### `iec_model_auth`

作用：iec_model_auth

```csharp
// C: int iec_model_auth(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_auth
Native.iec_model_auth(...);
```

#### `iec_model_services`

作用：iec_model_services

```csharp
// C: uint32_t iec_model_services(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_services
Native.iec_model_services(...);
```

#### `iec_model_set_to_ro`

作用：iec_model_set_to_ro

```csharp
// C: int iec_model_set_to_ro(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_set_to_ro
Native.iec_model_set_to_ro(...);
```

#### `iec_model_assoc_max`

作用：iec_model_assoc_max

```csharp
// C: uint32_t iec_model_assoc_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_assoc_max
Native.iec_model_assoc_max(...);
```

#### `iec_model_conf_ds_max`

作用：iec_model_conf_ds_max

```csharp
// C: uint32_t iec_model_conf_ds_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_conf_ds_max
Native.iec_model_conf_ds_max(...);
```

#### `iec_model_conf_ds_attr`

作用：iec_model_conf_ds_attr

```csharp
// C: uint32_t iec_model_conf_ds_attr(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_conf_ds_attr
Native.iec_model_conf_ds_attr(...);
```

#### `iec_model_dyn_ds_max`

作用：iec_model_dyn_ds_max

```csharp
// C: uint32_t iec_model_dyn_ds_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_dyn_ds_max
Native.iec_model_dyn_ds_max(...);
```

#### `iec_model_dyn_ds_attr`

作用：iec_model_dyn_ds_attr

```csharp
// C: uint32_t iec_model_dyn_ds_attr(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_dyn_ds_attr
Native.iec_model_dyn_ds_attr(...);
```

#### `iec_model_conf_ds_modify`

作用：iec_model_conf_ds_modify

```csharp
// C: int iec_model_conf_ds_modify(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_conf_ds_modify
Native.iec_model_conf_ds_modify(...);
```

#### `iec_model_rpt_max`

作用：iec_model_rpt_max

```csharp
// C: uint32_t iec_model_rpt_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_rpt_max
Native.iec_model_rpt_max(...);
```

#### `iec_model_rpt_max_buf`

作用：iec_model_rpt_max_buf

```csharp
// C: uint32_t iec_model_rpt_max_buf(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_rpt_max_buf
Native.iec_model_rpt_max_buf(...);
```

#### `iec_model_rpt_buf_conf`

作用：iec_model_rpt_buf_conf

```csharp
// C: int iec_model_rpt_buf_conf(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_rpt_buf_conf
Native.iec_model_rpt_buf_conf(...);
```

#### `iec_model_sv_delivery_conf`

作用：iec_model_sv_delivery_conf

```csharp
// C: int iec_model_sv_delivery_conf(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_delivery_conf
Native.iec_model_sv_delivery_conf(...);
```

#### `iec_model_sg_conf_resv`

作用：iec_model_sg_conf_resv

```csharp
// C: int iec_model_sg_conf_resv(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sg_conf_resv
Native.iec_model_sg_conf_resv(...);
```

#### `iec_model_comm_ipv6`

作用：iec_model_comm_ipv6

```csharp
// C: int iec_model_comm_ipv6(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_comm_ipv6
Native.iec_model_comm_ipv6(...);
```

#### `iec_model_file_ftp`

作用：iec_model_file_ftp

```csharp
// C: int iec_model_file_ftp(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_file_ftp
Native.iec_model_file_ftp(...);
```

#### `iec_model_file_ftps`

作用：iec_model_file_ftps

```csharp
// C: int iec_model_file_ftps(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_file_ftps
Native.iec_model_file_ftps(...);
```

#### `iec_model_client_services`

作用：iec_model_client_services

```csharp
// C: uint32_t iec_model_client_services(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_client_services
Native.iec_model_client_services(...);
```

#### `iec_model_client_max_attr`

作用：iec_model_client_max_attr

```csharp
// C: uint32_t iec_model_client_max_attr(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_client_max_attr
Native.iec_model_client_max_attr(...);
```

#### `iec_model_client_max_reports`

作用：iec_model_client_max_reports

```csharp
// C: uint32_t iec_model_client_max_reports(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_client_max_reports
Native.iec_model_client_max_reports(...);
```

#### `iec_model_client_max_goose`

作用：iec_model_client_max_goose

```csharp
// C: uint32_t iec_model_client_max_goose(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_client_max_goose
Native.iec_model_client_max_goose(...);
```

#### `iec_model_client_max_smv`

作用：iec_model_client_max_smv

```csharp
// C: uint32_t iec_model_client_max_smv(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_client_max_smv
Native.iec_model_client_max_smv(...);
```

#### `iec_model_sub_goose_max`

作用：iec_model_sub_goose_max

```csharp
// C: uint32_t iec_model_sub_goose_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sub_goose_max
Native.iec_model_sub_goose_max(...);
```

#### `iec_model_sub_sv_max`

作用：iec_model_sub_sv_max

```csharp
// C: uint32_t iec_model_sub_sv_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sub_sv_max
Native.iec_model_sub_sv_max(...);
```

#### `iec_model_sigref_max`

作用：iec_model_sigref_max

```csharp
// C: uint32_t iec_model_sigref_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sigref_max
Native.iec_model_sigref_max(...);
```

#### `iec_model_red_prot`

作用：iec_model_red_prot

```csharp
// C: uint32_t iec_model_red_prot(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_red_prot
Native.iec_model_red_prot(...);
```

#### `iec_model_time_sync`

作用：iec_model_time_sync

```csharp
// C: uint32_t iec_model_time_sync(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_time_sync
Native.iec_model_time_sync(...);
```

#### `iec_model_goose_kda`

作用：iec_model_goose_kda

```csharp
// C: int iec_model_goose_kda(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_goose_kda
Native.iec_model_goose_kda(...);
```

#### `iec_model_sv_kda`

作用：iec_model_sv_kda

```csharp
// C: int iec_model_sv_kda(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_kda
Native.iec_model_sv_kda(...);
```

#### `iec_model_log_max`

作用：iec_model_log_max

```csharp
// C: uint32_t iec_model_log_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_log_max
Native.iec_model_log_max(...);
```

#### `iec_model_goose_max`

作用：iec_model_goose_max

```csharp
// C: uint32_t iec_model_goose_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_goose_max
Native.iec_model_goose_max(...);
```

#### `iec_model_sv_max`

作用：iec_model_sv_max

```csharp
// C: uint32_t iec_model_sv_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_max
Native.iec_model_sv_max(...);
```

#### `iec_model_name_length`

作用：iec_model_name_length

```csharp
// C: uint16_t iec_model_name_length(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_name_length
Native.iec_model_name_length(...);
```

#### `iec_model_conf_ln_fix_prefix`

作用：iec_model_conf_ln_fix_prefix

```csharp
// C: int iec_model_conf_ln_fix_prefix(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_conf_ln_fix_prefix
Native.iec_model_conf_ln_fix_prefix(...);
```

#### `iec_model_conf_ln_fix_inst`

作用：iec_model_conf_ln_fix_inst

```csharp
// C: int iec_model_conf_ln_fix_inst(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_conf_ln_fix_inst
Native.iec_model_conf_ln_fix_inst(...);
```

#### `iec_model_sv_samples_per_sec`

作用：iec_model_sv_samples_per_sec

```csharp
// C: int iec_model_sv_samples_per_sec(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_samples_per_sec
Native.iec_model_sv_samples_per_sec(...);
```

#### `iec_model_sv_pdc_timestamp`

作用：iec_model_sv_pdc_timestamp

```csharp
// C: int iec_model_sv_pdc_timestamp(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_pdc_timestamp
Native.iec_model_sv_pdc_timestamp(...);
```

#### `iec_model_sv_synch_src_id`

作用：iec_model_sv_synch_src_id

```csharp
// C: int iec_model_sv_synch_src_id(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_synch_src_id
Native.iec_model_sv_synch_src_id(...);
```

#### `iec_model_sv_rate_count`

作用：iec_model_sv_rate_count

```csharp
// C: int iec_model_sv_rate_count(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_rate_count
Native.iec_model_sv_rate_count(...);
```

#### `iec_model_sv_rate_at`

作用：iec_model_sv_rate_at

```csharp
// C: int iec_model_sv_rate_at(const IecModel *model, int index, uint32_t *rate, int *kind);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_rate_at
Native.iec_model_sv_rate_at(...);
```

#### `iec_model_cb_setting`

作用：iec_model_cb_setting

```csharp
// C: int iec_model_cb_setting(const IecModel *model, int kind);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_cb_setting
Native.iec_model_cb_setting(...);
```

#### `iec_model_physconn`

作用：iec_model_physconn

```csharp
// C: int iec_model_physconn(const IecModel *model, char *type, size_t tcap, char *plug, size_t pcap, char *cable, size_t ccap, char *port, size_t ocap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_physconn
Native.iec_model_physconn(...);
```

#### `iec_report_clients`

作用：iec_report_clients

```csharp
// C: int iec_report_clients(const IecModel *model, int index, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_clients
Native.iec_report_clients(...);
```

#### `iec_goose_ied_names`

作用：iec_goose_ied_names

```csharp
// C: int iec_goose_ied_names(const IecModel *model, int index, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_ied_names
Native.iec_goose_ied_names(...);
```

#### `iec_sv_ied_names`

作用：iec_sv_ied_names

```csharp
// C: int iec_sv_ied_names(const IecModel *model, int index, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_ied_names
Native.iec_sv_ied_names(...);
```

#### `iec_sv_sub_count`

作用：iec_sv_sub_count

```csharp
// C: int iec_sv_sub_count(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_sub_count
Native.iec_sv_sub_count(...);
```

#### `iec_sv_sub_at`

作用：iec_sv_sub_at

```csharp
// C: int iec_sv_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_sub_at
Native.iec_sv_sub_at(...);
```

#### `iec_model_edition`

作用：iec_model_edition

```csharp
// C: int iec_model_edition(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_edition
Native.iec_model_edition(...);
```

#### `iec_model_set_edition`

作用：iec_model_set_edition

```csharp
// C: int iec_model_set_edition(IecModel *model, int edition);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_set_edition
Native.iec_model_set_edition(...);
```

#### `iec_model_edition_has`

作用：iec_model_edition_has

```csharp
// C: int iec_model_edition_has(const IecModel *model, int feat);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_edition_has
Native.iec_model_edition_has(...);
```

#### `iec_model_scl_ns_version`

作用：iec_model_scl_ns_version

```csharp
// C: const char *iec_model_scl_ns_version(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_scl_ns_version
Native.iec_model_scl_ns_version(...);
```

#### `iec_model_scl_ns_revision`

作用：iec_model_scl_ns_revision

```csharp
// C: const char *iec_model_scl_ns_revision(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_scl_ns_revision
Native.iec_model_scl_ns_revision(...);
```

#### `iec_model_scl_ns_release`

作用：iec_model_scl_ns_release

```csharp
// C: const char *iec_model_scl_ns_release(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_scl_ns_release
Native.iec_model_scl_ns_release(...);
```

#### `iec_model_scl_release`

作用：iec_model_scl_release

```csharp
// C: const char *iec_model_scl_release(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_scl_release
Native.iec_model_scl_release(...);
```

#### `iec_model_header_id`

作用：iec_model_header_id

```csharp
// C: const char *iec_model_header_id(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_header_id
Native.iec_model_header_id(...);
```

#### `iec_node_set_int64`

作用：iec_node_set_int64

```csharp
// C: int iec_node_set_int64(IecNode *node, int64_t value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_int64
Native.iec_node_set_int64(...);
```

#### `iec_node_get_int64`

作用：iec_node_get_int64

```csharp
// C: int iec_node_get_int64(const IecNode *node, int64_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_int64
Native.iec_node_get_int64(...);
```

#### `iec_node_set_uint`

作用：iec_node_set_uint

```csharp
// C: int iec_node_set_uint(IecNode *node, uint32_t value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_uint
Native.iec_node_set_uint(...);
```

#### `iec_node_get_uint`

作用：iec_node_get_uint

```csharp
// C: int iec_node_get_uint(const IecNode *node, uint32_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_uint
Native.iec_node_get_uint(...);
```

#### `iec_node_set_uint64`

作用：iec_node_set_uint64

```csharp
// C: int iec_node_set_uint64(IecNode *node, uint64_t value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_uint64
Native.iec_node_set_uint64(...);
```

#### `iec_node_get_uint64`

作用：iec_node_get_uint64

```csharp
// C: int iec_node_get_uint64(const IecNode *node, uint64_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_uint64
Native.iec_node_get_uint64(...);
```

#### `iec_node_set_double`

作用：iec_node_set_double

```csharp
// C: int iec_node_set_double(IecNode *node, double value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_double
Native.iec_node_set_double(...);
```

#### `iec_node_get_double`

作用：iec_node_get_double

```csharp
// C: int iec_node_get_double(const IecNode *node, double *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_double
Native.iec_node_get_double(...);
```

#### `iec_node_set_utf8`

作用：iec_node_set_utf8

```csharp
// C: int iec_node_set_utf8(IecNode *node, const char *text);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_utf8
Native.iec_node_set_utf8(...);
```

#### `iec_node_get_utf8`

作用：iec_node_get_utf8

```csharp
// C: int iec_node_get_utf8(const IecNode *node, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_utf8
Native.iec_node_get_utf8(...);
```

#### `iec_node_set_btime`

作用：iec_node_set_btime

```csharp
// C: int iec_node_set_btime(IecNode *node, const uint8_t btime[6]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_btime
Native.iec_node_set_btime(...);
```

#### `iec_node_get_btime`

作用：iec_node_get_btime

```csharp
// C: int iec_node_get_btime(const IecNode *node, uint8_t btime[6]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_btime
Native.iec_node_get_btime(...);
```

#### `iec_node_substitute_float`

作用：iec_node_substitute_float

```csharp
// C: int iec_node_substitute_float(IecNode *node, int enabled, float value, uint16_t quality);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_substitute_float
Native.iec_node_substitute_float(...);
```

#### `iec_node_substitute_vis`

作用：iec_node_substitute_vis

```csharp
// C: int iec_node_substitute_vis(IecNode *node, int enabled, const char *text, uint16_t quality);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_substitute_vis
Native.iec_node_substitute_vis(...);
```

#### `iec_node_substitute_uint`

作用：iec_node_substitute_uint

```csharp
// C: int iec_node_substitute_uint(IecNode *node, int enabled, uint32_t value, uint16_t quality);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_substitute_uint
Native.iec_node_substitute_uint(...);
```

#### `iec_node_sub_on`

作用：iec_node_sub_on

```csharp
// C: int iec_node_sub_on(const IecNode *node);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_sub_on
Native.iec_node_sub_on(...);
```

#### `iec_node_sub_quality`

作用：iec_node_sub_quality

```csharp
// C: int iec_node_sub_quality(const IecNode *node, uint16_t *quality);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_sub_quality
Native.iec_node_sub_quality(...);
```

#### `iec_node_saddr`

作用：iec_node_saddr

```csharp
// C: const char *iec_node_saddr(const IecNode *node);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_saddr
Native.iec_node_saddr(...);
```

#### `iec_model_sim_active`

作用：iec_model_sim_active

```csharp
// C: int iec_model_sim_active(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sim_active
Native.iec_model_sim_active(...);
```

#### `iec_watch_refresh`

作用：iec_watch_refresh

```csharp
// C: void iec_watch_refresh(IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_watch_refresh
Native.iec_watch_refresh(...);
```

#### `iec_control_select_value`

作用：iec_control_select_value

```csharp
// C: int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_select_value
Native.iec_control_select_value(...);
```

#### `iec_control_count`

作用：iec_control_count

```csharp
// C: int iec_control_count(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_count
Native.iec_control_count(...);
```

#### `iec_control_ref`

作用：iec_control_ref

```csharp
// C: int iec_control_ref(const IecModel *model, int index, char *ref, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_ref
Native.iec_control_ref(...);
```

#### `iec_control_selected`

作用：iec_control_selected

```csharp
// C: int iec_control_selected(const IecModel *model, const char *ref, int *selected, uint32_t *owner);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_selected
Native.iec_control_selected(...);
```

#### `iec_control_remain_ms`

作用：iec_control_remain_ms

```csharp
// C: int iec_control_remain_ms(const IecModel *model, const char *ref);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_remain_ms
Native.iec_control_remain_ms(...);
```

#### `iec_control_timed`

作用：iec_control_timed

```csharp
// C: int iec_control_timed(const IecModel *model, const char *ref, int *pending);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_timed
Native.iec_control_timed(...);
```

#### `iec_control_oper_tm`

作用：iec_control_oper_tm

```csharp
// C: int iec_control_oper_tm(const IecModel *model, const char *ref, uint8_t oper_tm[8]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_oper_tm
Native.iec_control_oper_tm(...);
```

#### `iec_control_timed_remain_s`

作用：iec_control_timed_remain_s

```csharp
// C: int iec_control_timed_remain_s(const IecModel *model, const char *ref);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_timed_remain_s
Native.iec_control_timed_remain_s(...);
```

#### `iec_control_model`

作用：iec_control_model

```csharp
// C: int iec_control_model(const IecModel *model, const char *ref, int *ctl_model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_model
Native.iec_control_model(...);
```

#### `iec_model_ld_mod`

作用：iec_model_ld_mod

```csharp
// C: int iec_model_ld_mod(const IecModel *model, const char *domain);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ld_mod
Native.iec_model_ld_mod(...);
```

#### `iec_model_ld_health`

作用：iec_model_ld_health

```csharp
// C: int iec_model_ld_health(const IecModel *model, const char *domain);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ld_health
Native.iec_model_ld_health(...);
```

#### `iec_sg_set_float`

作用：iec_sg_set_float

```csharp
// C: int iec_sg_set_float(IecModel *model, const char *ref, float value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_set_float
Native.iec_sg_set_float(...);
```

#### `iec_sg_set_vis`

作用：iec_sg_set_vis

```csharp
// C: int iec_sg_set_vis(IecModel *model, const char *ref, const char *text);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_set_vis
Native.iec_sg_set_vis(...);
```

#### `iec_sg_set_uint`

作用：iec_sg_set_uint

```csharp
// C: int iec_sg_set_uint(IecModel *model, const char *ref, uint32_t value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_set_uint
Native.iec_sg_set_uint(...);
```

#### `iec_sg_set_bitstr_bytes`

作用：iec_sg_set_bitstr_bytes

```csharp
// C: int iec_sg_set_bitstr_bytes(IecModel *model, const char *ref, const uint8_t *bytes, int bit_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_set_bitstr_bytes
Native.iec_sg_set_bitstr_bytes(...);
```

#### `iec_sg_get_int`

作用：iec_sg_get_int

```csharp
// C: int iec_sg_get_int(const IecModel *model, const char *ref, int32_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_int
Native.iec_sg_get_int(...);
```

#### `iec_sg_get_float`

作用：iec_sg_get_float

```csharp
// C: int iec_sg_get_float(const IecModel *model, const char *ref, float *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_float
Native.iec_sg_get_float(...);
```

#### `iec_sg_get_vis`

作用：iec_sg_get_vis

```csharp
// C: int iec_sg_get_vis(const IecModel *model, const char *ref, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_vis
Native.iec_sg_get_vis(...);
```

#### `iec_sg_get_uint`

作用：iec_sg_get_uint

```csharp
// C: int iec_sg_get_uint(const IecModel *model, const char *ref, uint32_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_uint
Native.iec_sg_get_uint(...);
```

#### `iec_sg_get_int64`

作用：iec_sg_get_int64

```csharp
// C: int iec_sg_get_int64(const IecModel *model, const char *ref, int64_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_int64
Native.iec_sg_get_int64(...);
```

#### `iec_sg_get_uint64`

作用：iec_sg_get_uint64

```csharp
// C: int iec_sg_get_uint64(const IecModel *model, const char *ref, uint64_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_uint64
Native.iec_sg_get_uint64(...);
```

#### `iec_sg_get_double`

作用：iec_sg_get_double

```csharp
// C: int iec_sg_get_double(const IecModel *model, const char *ref, double *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_double
Native.iec_sg_get_double(...);
```

#### `iec_sg_get_utf8`

作用：iec_sg_get_utf8

```csharp
// C: int iec_sg_get_utf8(const IecModel *model, const char *ref, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_utf8
Native.iec_sg_get_utf8(...);
```

#### `iec_sg_get_utc`

作用：iec_sg_get_utc

```csharp
// C: int iec_sg_get_utc(const IecModel *model, const char *ref, uint8_t utc[8]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_utc
Native.iec_sg_get_utc(...);
```

#### `iec_sg_get_octet`

作用：iec_sg_get_octet

```csharp
// C: int iec_sg_get_octet(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, size_t *out_n);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_octet
Native.iec_sg_get_octet(...);
```

#### `iec_sg_get_int128`

作用：iec_sg_get_int128

```csharp
// C: int iec_sg_get_int128(const IecModel *model, const char *ref, uint8_t be[16]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_int128
Native.iec_sg_get_int128(...);
```

#### `iec_sg_get_uint128`

作用：iec_sg_get_uint128

```csharp
// C: int iec_sg_get_uint128(const IecModel *model, const char *ref, uint8_t be[16]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_uint128
Native.iec_sg_get_uint128(...);
```

#### `iec_sg_get_bitstr`

作用：iec_sg_get_bitstr

```csharp
// C: int iec_sg_get_bitstr(const IecModel *model, const char *ref, uint32_t *bits, int *bit_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_bitstr
Native.iec_sg_get_bitstr(...);
```

#### `iec_sg_get_bitstr_bytes`

作用：iec_sg_get_bitstr_bytes

```csharp
// C: int iec_sg_get_bitstr_bytes(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, int *bit_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_bitstr_bytes
Native.iec_sg_get_bitstr_bytes(...);
```

#### `iec_report_client_count`

作用：iec_report_client_count

```csharp
// C: int iec_report_client_count(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_client_count
Native.iec_report_client_count(...);
```

#### `iec_report_client_at`

作用：iec_report_client_at

```csharp
// C: int iec_report_client_at(const IecModel *model, int index, int i, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_client_at
Native.iec_report_client_at(...);
```

#### `iec_report_set_resv_excl`

作用：iec_report_set_resv_excl

```csharp
// C: int iec_report_set_resv_excl(IecModel *model, int index, int exclusive);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_set_resv_excl
Native.iec_report_set_resv_excl(...);
```

#### `iec_report_buf_cap`

作用：iec_report_buf_cap

```csharp
// C: int iec_report_buf_cap(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_buf_cap
Native.iec_report_buf_cap(...);
```

#### `iec_report_inclusion`

作用：iec_report_inclusion

```csharp
// C: int iec_report_inclusion(const uint8_t *pdu, size_t len, uint8_t *bits, size_t cap, int *nbits);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_inclusion
Native.iec_report_inclusion(...);
```

#### `iec_report_reason`

作用：iec_report_reason

```csharp
// C: int iec_report_reason(const uint8_t *pdu, size_t len, uint8_t *reason, size_t cap, int *nmem);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_reason
Native.iec_report_reason(...);
```

#### `iec_report_reasm`

作用：把分段报告拼进调用方缓冲

```csharp
// C: int iec_report_reasm(IecRptPdu *acc, uint8_t *data, size_t cap, size_t *data_len, const uint8_t *pdu, size_t len);
Native.iec_report_reasm(...);
```

#### `iec_goose_element`

作用：iec_goose_element

```csharp
// C: int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member, int *index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_element
Native.iec_goose_element(...);
```

#### `iec_goose_sub_count`

作用：iec_goose_sub_count

```csharp
// C: int iec_goose_sub_count(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_sub_count
Native.iec_goose_sub_count(...);
```

#### `iec_goose_sub_at`

作用：iec_goose_sub_at

```csharp
// C: int iec_goose_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_sub_at
Native.iec_goose_sub_at(...);
```

#### `iec_sv_ref`

作用：iec_sv_ref

```csharp
// C: int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_ref
Native.iec_sv_ref(...);
```

#### `iec_sv_element`

作用：iec_sv_element

```csharp
// C: int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_element
Native.iec_sv_element(...);
```

#### `iec_sv_set_opt`

作用：iec_sv_set_opt

```csharp
// C: int iec_sv_set_opt(IecModel *model, int index, uint32_t opt);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_set_opt
Native.iec_sv_set_opt(...);
```

#### `iec_sv_set_qinq`

作用：iec_sv_set_qinq

```csharp
// C: int iec_sv_set_qinq(IecModel *model, int index, uint16_t outer);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_set_qinq
Native.iec_sv_set_qinq(...);
```

#### `iec_goose_set_qinq`

作用：iec_goose_set_qinq

```csharp
// C: int iec_goose_set_qinq(IecModel *model, int index, uint16_t outer);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_set_qinq
Native.iec_goose_set_qinq(...);
```

#### `iec_sv_qinq`

作用：iec_sv_qinq

```csharp
// C: int iec_sv_qinq(const IecModel *model, int index, uint16_t *outer);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_qinq
Native.iec_sv_qinq(...);
```

#### `iec_goose_qinq`

作用：iec_goose_qinq

```csharp
// C: int iec_goose_qinq(const IecModel *model, int index, uint16_t *outer);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_qinq
Native.iec_goose_qinq(...);
```

#### `iec_goose_fixed`

作用：iec_goose_fixed

```csharp
// C: int iec_goose_fixed(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_fixed
Native.iec_goose_fixed(...);
```

#### `iec_sv_fixed`

作用：iec_sv_fixed

```csharp
// C: int iec_sv_fixed(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_fixed
Native.iec_sv_fixed(...);
```

#### `iec_log_vars`

作用：iec_log_vars

```csharp
// C: int iec_log_vars(const IecModel *model, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_log_vars
Native.iec_log_vars(...);
```

#### `iec_log_after`

作用：iec_log_after

```csharp
// C: int iec_log_after(const IecModel *model, const char *name, const uint8_t *entry, size_t n, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_log_after
Native.iec_log_after(...);
```

#### `iec_log_by_time`

作用：iec_log_by_time

```csharp
// C: int iec_log_by_time(const IecModel *model, const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_log_by_time
Native.iec_log_by_time(...);
```

#### `iec_log_names`

作用：iec_log_names

```csharp
// C: int iec_log_names(const IecModel *model, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_log_names
Native.iec_log_names(...);
```

#### `iec_file_count`

作用：iec_file_count

```csharp
// C: int iec_file_count(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_file_count
Native.iec_file_count(...);
```

#### `iec_file_name`

作用：iec_file_name

```csharp
// C: int iec_file_name(const IecModel *model, int index, char *name, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_file_name
Native.iec_file_name(...);
```

#### `iec_file_attr`

作用：iec_file_attr

```csharp
// C: int iec_file_attr(const IecModel *model, const char *name, uint32_t *size, uint32_t *mtime);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_file_attr
Native.iec_file_attr(...);
```

#### `iec_file_obtain`

作用：iec_file_obtain

```csharp
// C: int iec_file_obtain(IecModel *model, const char *source, const char *dest);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_file_obtain
Native.iec_file_obtain(...);
```

#### `iec_model_set_file_chunk`

作用：设置 FileRead 一块上限；0 恢复 4096。

```csharp
// C: int iec_model_set_file_chunk(IecModel *model, size_t n);
Native.iec_model_set_file_chunk(...);
```

#### `iec_model_file_chunk`

作用：当前 FileRead 块长。空模型返回 4096。

```csharp
// C: size_t iec_model_file_chunk(const IecModel *model);
Native.iec_model_file_chunk(...);
```

#### `iec_model_set_obtain_queue`

作用：ObtainFile 忙时是否排队。缺省关闭，忙时仍回 DENIED。

```csharp
// C: int iec_model_set_obtain_queue(IecModel *model, int on);
Native.iec_model_set_obtain_queue(...);
```

#### `iec_model_obtain_queue`

作用：ObtainFile 排队是否打开。

```csharp
// C: int iec_model_obtain_queue(const IecModel *model);
Native.iec_model_obtain_queue(...);
```

#### `iec_server_abort`

作用：iec_server_abort

```csharp
// C: int iec_server_abort(IecServer *server, uint32_t conn_id);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_server_abort
Native.iec_server_abort(...);
```

#### `iec_client_set_edition`

作用：iec_client_set_edition

```csharp
// C: int iec_client_set_edition(IecClient *client, int edition);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_set_edition
Native.iec_client_set_edition(...);
```

#### `iec_client_edition`

作用：iec_client_edition

```csharp
// C: int iec_client_edition(const IecClient *client);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_edition
Native.iec_client_edition(...);
```

#### `iec_client_edition_name`

作用：iec_client_edition_name

```csharp
// C: const char *iec_client_edition_name(const IecClient *client);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_edition_name
Native.iec_client_edition_name(...);
```

#### `iec_client_read_alt`

作用：iec_client_read_alt

```csharp
// C: int iec_client_read_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, uint8_t *dst, size_t cap, size_t *out_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_read_alt
Native.iec_client_read_alt(...);
```

#### `iec_client_write_alt`

作用：iec_client_write_alt

```csharp
// C: int iec_client_write_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, const uint8_t *val, size_t n);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_write_alt
Native.iec_client_write_alt(...);
```

#### `iec_client_parse_report`

作用：iec_client_parse_report

```csharp
// C: int iec_client_parse_report(IecClient *client, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_parse_report
Native.iec_client_parse_report(...);
```

#### `iec_client_write_control_cmd`

作用：iec_client_write_control_cmd

```csharp
// C: int iec_client_write_control_cmd(IecClient *client, const char *domain, const char *item, const IecCtlCmd *cmd);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_write_control_cmd
Native.iec_client_write_control_cmd(...);
```

#### `iec_client_report_intgpd`

作用：iec_client_report_intgpd

```csharp
// C: int iec_client_report_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_report_intgpd
Native.iec_client_report_intgpd(...);
```

#### `iec_client_report_datset`

作用：iec_client_report_datset

```csharp
// C: int iec_client_report_datset(IecClient *client, const char *domain, const char *item, const char *datset);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_report_datset
Native.iec_client_report_datset(...);
```

#### `iec_client_gocb_maxtime`

作用：iec_client_gocb_maxtime

```csharp
// C: int iec_client_gocb_maxtime(IecClient *client, const char *domain, const char *item, uint32_t ms);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_gocb_maxtime
Native.iec_client_gocb_maxtime(...);
```

#### `iec_client_gocb_datset`

作用：iec_client_gocb_datset

```csharp
// C: int iec_client_gocb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_gocb_datset
Native.iec_client_gocb_datset(...);
```

#### `iec_client_svcb_smpmod`

作用：iec_client_svcb_smpmod

```csharp
// C: int iec_client_svcb_smpmod(IecClient *client, const char *domain, const char *item, uint32_t mod);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_smpmod
Native.iec_client_svcb_smpmod(...);
```

#### `iec_client_svcb_smpsynch`

作用：iec_client_svcb_smpsynch

```csharp
// C: int iec_client_svcb_smpsynch(IecClient *client, const char *domain, const char *item, uint32_t synch);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_smpsynch
Native.iec_client_svcb_smpsynch(...);
```

#### `iec_client_svcb_noasdu`

作用：iec_client_svcb_noasdu

```csharp
// C: int iec_client_svcb_noasdu(IecClient *client, const char *domain, const char *item, uint32_t n);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_noasdu
Native.iec_client_svcb_noasdu(...);
```

#### `iec_client_svcb_optflds`

作用：iec_client_svcb_optflds

```csharp
// C: int iec_client_svcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_optflds
Native.iec_client_svcb_optflds(...);
```

#### `iec_client_svcb_fixed`

作用：iec_client_svcb_fixed

```csharp
// C: int iec_client_svcb_fixed(IecClient *client, const char *domain, const char *item, int enable);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_fixed
Native.iec_client_svcb_fixed(...);
```

#### `iec_client_svcb_datset`

作用：iec_client_svcb_datset

```csharp
// C: int iec_client_svcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_datset
Native.iec_client_svcb_datset(...);
```

#### `iec_client_lcb_intgpd`

作用：iec_client_lcb_intgpd

```csharp
// C: int iec_client_lcb_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_lcb_intgpd
Native.iec_client_lcb_intgpd(...);
```

#### `iec_client_lcb_buftm`

作用：iec_client_lcb_buftm

```csharp
// C: int iec_client_lcb_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_lcb_buftm
Native.iec_client_lcb_buftm(...);
```

#### `iec_client_cb_reserved`

作用：iec_client_cb_reserved

```csharp
// C: int iec_client_cb_reserved(IecClient *client, const char *domain, const char *item, int32_t *resv_tms);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_cb_reserved
Native.iec_client_cb_reserved(...);
```

#### `iec_client_read_phyaddr`

作用：iec_client_read_phyaddr

```csharp
// C: int iec_client_read_phyaddr(IecClient *client, const char *domain, const char *item, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_read_phyaddr
Native.iec_client_read_phyaddr(...);
```

#### `iec_client_write_phyaddr`

作用：iec_client_write_phyaddr

```csharp
// C: int iec_client_write_phyaddr(IecClient *client, const char *domain, const char *item, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_write_phyaddr
Native.iec_client_write_phyaddr(...);
```

#### `iec_client_log_vars`

作用：iec_client_log_vars

```csharp
// C: int iec_client_log_vars(IecClient *client, const char *journal, uint8_t *dst, size_t cap, size_t *out_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_log_vars
Native.iec_client_log_vars(...);
```

#### `iec_edition_ns`

作用：iec_edition_ns

```csharp
// C: const char *iec_edition_ns(int edition);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_ns
Native.iec_edition_ns(...);
```

#### `iec_edition_from_scl`

作用：iec_edition_from_scl

```csharp
// C: int iec_edition_from_scl(const char *version, const char *revision, const char *release);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_from_scl
Native.iec_edition_from_scl(...);
```

#### `iec_edition_allows`

作用：iec_edition_allows

```csharp
// C: int iec_edition_allows(int edition, int need);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_allows
Native.iec_edition_allows(...);
```

#### `iec_edition_has`

作用：iec_edition_has

```csharp
// C: int iec_edition_has(int edition, int feat);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_has
Native.iec_edition_has(...);
```

#### `iec_edition_feat_name`

作用：iec_edition_feat_name

```csharp
// C: const char *iec_edition_feat_name(int feat);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_feat_name
Native.iec_edition_feat_name(...);
```

#### `iec_edition_features`

作用：iec_edition_features

```csharp
// C: const char *iec_edition_features(int edition);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_features
Native.iec_edition_features(...);
```

#### `iec_edition_count`

作用：iec_edition_count

```csharp
// C: int iec_edition_count(void);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_count
Native.iec_edition_count(...);
```

#### `iec_edition_at`

作用：iec_edition_at

```csharp
// C: int iec_edition_at(int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_at
Native.iec_edition_at(...);
```

#### `iec_edition_names`

作用：iec_edition_names

```csharp
// C: const char *iec_edition_names(void);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_names
Native.iec_edition_names(...);
```

#### `iec_edition_backward_ok`

作用：iec_edition_backward_ok

```csharp
// C: int iec_edition_backward_ok(void);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_backward_ok
Native.iec_edition_backward_ok(...);
```

#### `iec_edition_mms_superset`

作用：iec_edition_mms_superset

```csharp
// C: int iec_edition_mms_superset(int newer, int older);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_mms_superset
Native.iec_edition_mms_superset(...);
```

#### `iec_edition_wire_compat`

作用：iec_edition_wire_compat

```csharp
// C: int iec_edition_wire_compat(int a, int b);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_wire_compat
Native.iec_edition_wire_compat(...);
```

#### `iec_eth_apdu_qinq`

作用：iec_eth_apdu_qinq

```csharp
// C: size_t iec_eth_apdu_qinq(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan, uint8_t prio, uint16_t vlan_id, uint16_t vlan_outer, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_eth_apdu_qinq
Native.iec_eth_apdu_qinq(...);
```

