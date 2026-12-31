# Java 调用全部公开接口

[语言 / Language](../../README.md) · **中文** | [English](README.en.md)

JDK 17 incubator foreign。`Native.java` 已用 `down(linker, "iec_xxx", MethodType, FunctionDescriptor)` 绑定全部 623 个公开接口，**C 导出名不变**。高层可用 `Model`、`Node`、`Client`、`Server`。句柄 `MemoryAddress`；`int *` 用 4 字节 `MemorySegment`；字符串 `CLinker.toCString` / `toJavaString`。

参数见 [接口速查](../../docs/api-index.md)，枚举和结构体见 [类型](../../docs/types.md)。返回 0 成功，负数失败。ConfirmedError 与 DataAccessError 映射到 IEC_ERR_*，见类型文档里的错误码。

[返回主 README](../../README.zh-CN.md#各语言如何调用)

## 编译运行

```text
javac --add-modules jdk.incubator.foreign -encoding UTF-8 -d wrappers/java/out wrappers/java/src/iec61850/*.java
java --enable-native-access=ALL-UNNAMED --add-modules jdk.incubator.foreign -cp wrappers/java/out iec61850.Demo tests/demo.icd
```

## 变量约定

```java
try (Model model = new Model(); Server server = new Server(model); Client client = new Client()) {
    Node node = model.find("DEMOLD0/GGIO1.Ind1.stVal");
    MemoryAddress m = model.handle(); // 若尚未 public，在 Model 上放开
}
```

## 按通讯方式：全部接口调用

### 库信息、诊断日志、时间

#### `iec_set_log_hook`

作用：安装诊断日志挂钩；fn 为空则库不再上报

```java
// 作用：安装诊断日志挂钩；fn 为空则库不再上报
// C: void iec_set_log_hook(IecLogFn fn, void *user);
down(linker, "iec_set_log_hook",
        MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class),
        FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_set_log_level`

作用：设置库上报日志的最高级别，缺省 INFO

```java
// 作用：设置库上报日志的最高级别，缺省 INFO
// C: void iec_set_log_level(int level);
down(linker, "iec_set_log_level", MethodType.methodType(void.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_log_level`

作用：读当前日志级别

```java
// 作用：读当前日志级别
// C: int iec_log_level(void);
down(linker, "iec_log_level", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_log_level_name`

作用：把日志级别数值译成短名

```java
// 作用：把日志级别数值译成短名
// C: const char * iec_log_level_name(int level);
down(linker, "iec_log_level_name", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_version`

作用：返回库版本静态字符串，不要释放

```java
// 作用：返回库版本静态字符串，不要释放
// C: const char * iec_version(void);
// 已封装：model.version()
down(linker, "iec_version", MethodType.methodType(MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_comm_profiles`

作用：列出本库实现的 8-1 通讯剖面

```java
// 作用：列出本库实现的 8-1 通讯剖面
// C: const char * iec_comm_profiles(void);
down(linker, "iec_comm_profiles", MethodType.methodType(MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_fc_name`

作用：功能约束两字母名，如 ST

```java
// 作用：功能约束两字母名，如 ST
// C: const char * iec_fc_name(int fc);
down(linker, "iec_fc_name", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_kind_name`

作用：数据种类短名，如 bool

```java
// 作用：数据种类短名，如 bool
// C: const char * iec_kind_name(int kind);
down(linker, "iec_kind_name", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_strerror`

作用：把 IEC_ERR_* 译成短句

```java
// 作用：把 IEC_ERR_* 译成短句
// C: const char * iec_strerror(int err);
// 已封装：IecException 消息
down(linker, "iec_strerror", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_comm_ready`

作用：上线自检：版本表、短名解析、关键能力位

```java
// 作用：上线自检：版本表、短名解析、关键能力位
// C: int iec_comm_ready(void);
down(linker, "iec_comm_ready", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_time_now`

作用：把当前 UTC 写入 8 字节缓冲

```java
// 作用：把当前 UTC 写入 8 字节缓冲
// C: void iec_time_now(uint8_t utc[8]);
down(linker, "iec_time_now", MethodType.methodType(void.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_time_from_unix`

作用：由 Unix 秒和微秒组装 8 字节 UTC

```java
// 作用：由 Unix 秒和微秒组装 8 字节 UTC
// C: void iec_time_from_unix(uint32_t seconds, uint32_t usec, int not_sync, uint8_t utc[8]);
down(linker, "iec_time_from_unix", MethodType.methodType(void.class, int.class, int.class, int.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_time_to_unix`

作用：从 8 字节 UTC 取出 Unix 秒

```java
// 作用：从 8 字节 UTC 取出 Unix 秒
// C: uint32_t iec_time_to_unix(const uint8_t utc[8]);
down(linker, "iec_time_to_unix", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_time_set_quality`

作用：写 UTC 第 8 字节时间品质（闰秒、故障、未同步、精度）

```java
// 作用：写 UTC 第 8 字节时间品质（闰秒、故障、未同步、精度）
// C: void iec_time_set_quality(uint8_t utc[8], int leap_known, int clock_fail, int not_sync, int accuracy);
down(linker, "iec_time_set_quality", MethodType.methodType(void.class, MemoryAddress.class, int.class, int.class, int.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_mono_ms`

作用：单调毫秒，用于超时和重传，会回绕

```java
// 作用：单调毫秒，用于超时和重传，会回绕
// C: uint32_t iec_mono_ms(void);
down(linker, "iec_mono_ms", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### 模型 / SCL

#### `iec_model_create`

作用：创建空模型，失败返回空

```java
// 作用：创建空模型，失败返回空
// C: IecModel * iec_model_create(void);
// 已封装：new Model()
down(linker, "iec_model_create", MethodType.methodType(MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_destroy`

作用：释放模型以及它拥有的报告缓冲、日志和文件副本

```java
// 作用：释放模型以及它拥有的报告缓冲、日志和文件副本
// C: void iec_model_destroy(IecModel *model);
// 已封装：model.close()
down(linker, "iec_model_destroy", MethodType.methodType(void.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_load_file`

作用：从 SCL 文件装入模型。只装第一个 IED。

```java
// 作用：从 SCL 文件装入模型。只装第一个 IED。
// C: int iec_model_load_file(IecModel *model, const char *path);
// 已封装：model.loadFile(path)
down(linker, "iec_model_load_file", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_load_memory`

作用：从内存中的 SCL 文本装入模型

```java
// 作用：从内存中的 SCL 文本装入模型
// C: int iec_model_load_memory(IecModel *model, const char *xml, size_t len);
down(linker, "iec_model_load_memory", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_domain_count`

作用：逻辑设备个数（MMS 域名个数）

```java
// 作用：逻辑设备个数（MMS 域名个数）
// C: int iec_model_domain_count(const IecModel *model);
// 已封装：model.domainCount()
down(linker, "iec_model_domain_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_domain_name`

作用：第 index 个 MMS 域名，从 0 起

```java
// 作用：第 index 个 MMS 域名，从 0 起
// C: const char * iec_model_domain_name(const IecModel *model, int index);
// 已封装：model.domainName(i)
down(linker, "iec_model_domain_name", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_ln_count`

作用：指定逻辑设备下的逻辑节点个数

```java
// 作用：指定逻辑设备下的逻辑节点个数
// C: int iec_model_ln_count(const IecModel *model, const char *domain);
// 已封装：model.lnCount(domain)
down(linker, "iec_model_ln_count", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_ln_at`

作用：第 index 个逻辑节点，从 0 起

```java
// 作用：第 index 个逻辑节点，从 0 起
// C: IecNode * iec_model_ln_at(IecModel *model, const char *domain, int index);
// 已封装：model.lnAt(domain, i)
down(linker, "iec_model_ln_at", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_dataset_count`

作用：指定逻辑设备下的数据集个数。没开 GetDirectory 返回 0

```java
// 作用：指定逻辑设备下的数据集个数。没开 GetDirectory 返回 0
// C: int iec_model_dataset_count(const IecModel *model, const char *domain);
// 已封装：model.datasetCount(domain)
down(linker, "iec_model_dataset_count", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_dataset_item`

作用：第 index 个数据集 MMS 名 LN$name

```java
// 作用：第 index 个数据集 MMS 名 LN$name
// C: int iec_model_dataset_item(const IecModel *model, const char *domain, int index, char *item, size_t cap);
// 已封装：model.datasetItem(domain, i)
down(linker, "iec_model_dataset_item", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_dataset_member_count`

作用：数据集成员个数

```java
// 作用：数据集成员个数
// C: int iec_model_dataset_member_count(const IecModel *model, const char *domain, const char *item);
// 已封装：model.datasetMemberCount(domain, item)
down(linker, "iec_model_dataset_member_count", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_dataset_member_at`

作用：第 index 个数据集成员节点

```java
// 作用：第 index 个数据集成员节点
// C: IecNode * iec_model_dataset_member_at(IecModel *model, const char *domain, const char *item, int index);
// 已封装：model.datasetMemberAt(domain, item, i)
down(linker, "iec_model_dataset_member_at", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_dataset_dynamic`

作用：非 0 表示 CreateDataSet 建的可删数据集

```java
// 作用：非 0 表示 CreateDataSet 建的可删数据集
// C: int iec_model_dataset_dynamic(const IecModel *model, const char *domain, const char *item);
// 已封装：model.datasetDynamic(domain, item)
down(linker, "iec_model_dataset_dynamic", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_dataset_create`

作用：装置侧 CreateDataSet

```java
// 作用：装置侧 CreateDataSet
// C: int iec_model_dataset_create(IecModel *model, const char *domain, const char *item, const char *const *members, int nmem);
// 已封装：model.datasetCreate(domain, item, members)
down(linker, "iec_model_dataset_create", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_model_dataset_delete`

作用：装置侧 DeleteDataSet

```java
// 作用：装置侧 DeleteDataSet
// C: int iec_model_dataset_delete(IecModel *model, const char *domain, const char *item);
// 已封装：model.datasetDelete(domain, item)
down(linker, "iec_model_dataset_delete", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_dataset_modify`

作用：装置侧改预配置数据集的成员

```java
// 作用：装置侧改预配置数据集的成员
// C: int iec_model_dataset_modify(IecModel *model, const char *domain, const char *item, const char *const *members, int nmem);
// 已封装：model.datasetModify(domain, item, members)
down(linker, "iec_model_dataset_modify", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_model_dataset_read`

作用：装置侧 GetDataSetValues

```java
// C: int iec_model_dataset_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
// 已封装：model.datasetRead(domain, item, dst)
down(linker, "iec_model_dataset_read", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_model_dataset_write`

作用：装置侧 SetDataSetValues。Data 条数必须等于成员数。

```java
// C: int iec_model_dataset_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
// 已封装：model.datasetWrite(domain, item, values)
```

#### `iec_model_names`

作用：装置侧 GetNameList

```java
down(linker, "iec_model_names", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
// 已封装：model.names(domain, nameClass)
```

#### `iec_model_read_all`

作用：装置侧 GetAllDataValues

```java
down(linker, "iec_model_read_all", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
// 已封装：model.readAll(domain, ln, dst)
```

#### `iec_model_identify`

作用：装置侧 Identify

```java
down(linker, "iec_model_identify", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
// 已封装：model.identify()
```

#### `iec_model_status`

作用：装置侧 GetServerStatus

```java
down(linker, "iec_model_status", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
// 已封装：model.status()
```

#### `iec_goose_ref`

作用：装置侧 GetGoReference

```java
down(linker, "iec_goose_ref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
// 已封装：model.gooseRef(domain, gocb, 0)
```

#### `iec_model_find`

作用：按 ref（domain/LN.DO.DA）查找节点

```java
// 作用：按 ref（domain/LN.DO.DA）查找节点
// C: IecNode * iec_model_find(IecModel *model, const char *ref);
// 已封装：model.find(ref)
down(linker, "iec_model_find", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_lookup_mms`

作用：按 MMS 对象名 LN$FC$DO$DA 查找节点

```java
// 作用：按 MMS 对象名 LN$FC$DO$DA 查找节点
// C: int iec_model_lookup_mms(...); fc 缓冲装不下返回 IEC_ERR_ARG，不截断。
down(linker, "iec_model_lookup_mms", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_ied_name`

作用：读 SCL 的 IED 名；未装模型时为空串

```java
// 作用：读 SCL 的 IED 名；未装模型时为空串
// C: const char * iec_model_ied_name(const IecModel *model);
down(linker, "iec_model_ied_name", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_ap_name`

作用：读 SCL 的 AccessPoint 名；未装模型时为空串

```java
// 作用：读 SCL 的 AccessPoint 名；未装模型时为空串
// C: const char * iec_model_ap_name(const IecModel *model);
down(linker, "iec_model_ap_name", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_scl_edition`

作用：读 SCL schema 推断出的通讯版本档

```java
// 作用：读 SCL schema 推断出的通讯版本档
// C: int iec_model_scl_edition(const IecModel *model);
down(linker, "iec_model_scl_edition", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_edition_name`

作用：把 IEC_EDITION_* 数值译成短名 Ed1/Ed2/Ed2.1/Ed2.2

```java
// 作用：把 IEC_EDITION_* 数值译成短名 Ed1/Ed2/Ed2.1/Ed2.2
// C: const char *iec_edition_name(int edition);
down(linker, "iec_edition_name", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `IEC_EDITION_2_1`（21），得到 `"Ed2.1"`。

#### `iec_edition_from_name`

作用：把短名解析成 IEC_EDITION_* 数值

```java
// 作用：把短名解析成 IEC_EDITION_* 数值
// C: int iec_edition_from_name(const char *name);
down(linker, "iec_edition_from_name", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `"Ed2.1"`、`"2007B4"` 或 `"latest"`。`iec_edition_latest` 无参返回 22；`iec_edition_backward_ok` 返回 0。

#### `iec_model_set_edition_name`

作用：用短名覆盖模型通讯行为

```java
// 作用：用短名覆盖模型通讯行为
// C: int iec_model_set_edition_name(IecModel *model, const char *name);
down(linker, "iec_model_set_edition_name", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄和 `"Ed1"` / `"Ed2"` / `"Ed2.1"`。

#### `iec_client_set_edition_name`

作用：用短名指定对端装置版本档，不向下兼容整栈

```java
// 作用：用短名指定对端装置版本档，不向下兼容整栈
// C: int iec_client_set_edition_name(IecClient *client, const char *name);
down(linker, "iec_client_set_edition_name", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_edition_has`

作用：对端版本档是否具备 feat

```java
// 作用：对端版本档是否具备 feat
// C: int iec_client_edition_has(IecClient *client, int feat);
down(linker, "iec_client_edition_has", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_model_ld_beh`

作用：读逻辑设备 LLN0.Beh.stVal，缺省 on

```java
// 作用：读逻辑设备 LLN0.Beh.stVal，缺省 on
// C: int iec_model_ld_beh(IecModel *model, const char *domain);
down(linker, "iec_model_ld_beh", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_ld_loc`

作用：读 LLN0.Loc.stVal：1 就地，0 远方

```java
// 作用：读 LLN0.Loc.stVal：1 就地，0 远方
// C: int iec_model_ld_loc(IecModel *model, const char *domain);
down(linker, "iec_model_ld_loc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_goose_set_fixed`

作用：GOOSE INTEGER 定长：>0 强制 4 字节，0 压缩，<0 跟随版本

```java
// 作用：GOOSE INTEGER 定长：>0 强制 4 字节，0 压缩，<0 跟随版本
// C: int iec_goose_set_fixed(IecModel *model, int index, int enable);
down(linker, "iec_goose_set_fixed", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_sv_set_fixed`

作用：SV INTEGER 定长，含义同 iec_goose_set_fixed

```java
// 作用：SV INTEGER 定长，含义同 iec_goose_set_fixed
// C: int iec_sv_set_fixed(IecModel *model, int index, int enable);
down(linker, "iec_sv_set_fixed", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄和版本短名。

#### `iec_model_scl_version`

作用：读 Header 文档版本，不是 SCL schema

```java
// 作用：读 Header 文档版本，不是 SCL schema
// C: const char * iec_model_scl_version(const IecModel *model);
down(linker, "iec_model_scl_version", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_scl_revision`

作用：读 Header 文档修订

```java
// 作用：读 Header 文档修订
// C: const char * iec_model_scl_revision(const IecModel *model);
down(linker, "iec_model_scl_revision", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_set_identify`

作用：设置 MMS Identify 的厂商、型号、修订三字符串。三串最长 255，超长返回失败，不截断

```java
// 作用：设置 MMS Identify 的厂商、型号、修订三字符串
// C: int iec_model_set_identify(IecModel *model, const char *vendor, const char *mdl, const char *revision);
down(linker, "iec_model_set_identify", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_set_data_hook`

作用：数据变化时回调；fn 为空表示取消

```java
// 作用：数据变化时回调；fn 为空表示取消
// C: void iec_model_set_data_hook(IecModel *model, IecDataFn fn, void *user);
down(linker, "iec_model_set_data_hook", MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_set_sim`

作用：打开或关闭 GOOSE/SV 仿真位

```java
// 作用：打开或关闭 GOOSE/SV 仿真位
// C: void iec_model_set_sim(IecModel *model, int enable);
down(linker, "iec_model_set_sim", MethodType.methodType(void.class, MemoryAddress.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_model_sim`

作用：读当前仿真开关（未考虑版本是否允许）

```java
// 作用：读当前仿真开关（未考虑版本是否允许）
// C: int iec_model_sim(const IecModel *model);
down(linker, "iec_model_sim", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### 数据节点

#### `iec_node_name`

作用：读节点短名

```java
// 作用：读节点短名
// C: const char * iec_node_name(const IecNode *node);
down(linker, "iec_node_name", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_kind`

作用：读节点数据种类

```java
// 作用：读节点数据种类
// C: int iec_node_kind(const IecNode *node);
down(linker, "iec_node_kind", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_bit_len`

作用：读叶子宽度：整数 SCL 位数，FLOAT64 为 64，位串为位数

```java
// 作用：读叶子宽度
// C: int iec_node_bit_len(const IecNode *node);
down(linker, "iec_node_bit_len", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_vis_max`

作用：读可见字符串/Unicode 最大字节数

```java
// 作用：读可见字符串/Unicode 最大字节数
// C: int iec_node_vis_max(const IecNode *node);
down(linker, "iec_node_vis_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_octet_max`

作用：读八位组最大字节数（Octet64 为 64）

```java
// 作用：读八位组最大字节数（Octet64 为 64）
// C: int iec_node_octet_max(const IecNode *node);
down(linker, "iec_node_octet_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_fc`

作用：读节点功能约束两字母

```java
// 作用：读节点功能约束两字母
// C: const char * iec_node_fc(const IecNode *node);
down(linker, "iec_node_fc", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_child`

作用：取第一个子节点

```java
// 作用：取第一个子节点
// C: IecNode * iec_node_child(IecNode *node);
down(linker, "iec_node_child", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_child_count`

作用：读直接子节点个数

```java
// 作用：读直接子节点个数
// C: int iec_node_child_count(const IecNode *node);
down(linker, "iec_node_child_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_child_at`

作用：取第 index 个直接子节点，从 0 起

```java
// 作用：取第 index 个直接子节点，从 0 起
// C: IecNode * iec_node_child_at(IecNode *node, int index);
down(linker, "iec_node_child_at", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_child_named`

作用：按短名找直接子节点

```java
// 作用：按短名找直接子节点
// C: IecNode * iec_node_child_named(IecNode *parent, const char *name);
down(linker, "iec_node_child_named", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_next`

作用：取下一兄弟节点

```java
// 作用：取下一兄弟节点
// C: IecNode * iec_node_next(IecNode *node);
down(linker, "iec_node_next", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_parent`

作用：取父节点

```java
// 作用：取父节点
// C: IecNode * iec_node_parent(IecNode *node);
down(linker, "iec_node_parent", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_obj_ref`

作用：拼出 domain/LN.DO.DA，与 iec_model_find 互逆

```java
// 作用：拼出 domain/LN.DO.DA，与 iec_model_find 互逆
// C: int iec_node_obj_ref(IecNode *node, char *dst, size_t cap);
down(linker, "iec_node_obj_ref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_mms_item`

作用：拼出 LN$FC$DO$DA，给 MMS 对象名

```java
// 作用：拼出 LN$FC$DO$DA，给 MMS 对象名
// C: int iec_node_mms_item(const IecNode *node, char *item, size_t cap);
down(linker, "iec_node_mms_item", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_set_bool`

作用：写布尔叶子

```java
// 作用：写布尔叶子
// C: int iec_node_set_bool(IecNode *node, int value);
// 已封装：node.setBool(true)
down(linker, "iec_node_set_bool", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_get_bool`

作用：读布尔叶子

```java
// 作用：读布尔叶子
// C: int iec_node_get_bool(const IecNode *node, int *value);
// 已封装：node.getBool()
down(linker, "iec_node_get_bool", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_set_int`

作用：写有符号整数叶子

```java
// 作用：写有符号整数叶子
// C: int iec_node_set_int(IecNode *node, int32_t value);
down(linker, "iec_node_set_int", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_get_int`

作用：读有符号整数叶子

```java
// 作用：读有符号整数叶子
// C: int iec_node_get_int(const IecNode *node, int32_t *value);
down(linker, "iec_node_get_int", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_set_int128`

作用：写 INT128 叶子；be 为 16 字节大端补码

```java
// 作用：写 INT128 叶子；be 为 16 字节大端补码
// C: int iec_node_set_int128(IecNode *node, const uint8_t be[16]);
down(linker, "iec_node_set_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_get_int128`

作用：读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE

```java
// 作用：读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE
// C: int iec_node_get_int128(const IecNode *node, uint8_t be[16]);
down(linker, "iec_node_get_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_set_uint128`

作用：写 INT128U 叶子；be 为 16 字节无符号大端

```java
// 作用：写 INT128U 叶子；be 为 16 字节无符号大端
// C: int iec_node_set_uint128(IecNode *node, const uint8_t be[16]);
down(linker, "iec_node_set_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_get_uint128`

作用：读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE

```java
// 作用：读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE
// C: int iec_node_get_uint128(const IecNode *node, uint8_t be[16]);
down(linker, "iec_node_get_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_set_float`

作用：写浮点叶子

```java
// 作用：写浮点叶子
// C: int iec_node_set_float(IecNode *node, float value);
// 已封装：node.setFloat(f)
down(linker, "iec_node_set_float", MethodType.methodType(int.class, MemoryAddress.class, float.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_FLOAT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_get_float`

作用：读浮点叶子

```java
// 作用：读浮点叶子
// C: int iec_node_get_float(const IecNode *node, float *value);
// 已封装：node.getFloat()
down(linker, "iec_node_get_float", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_set_bitstr`

作用：写位串叶子；bit 0 是第一个发出去的位

```java
// 作用：写位串叶子；bit 0 是第一个发出去的位
// C: int iec_node_set_bitstr(IecNode *node, uint32_t bits, int bit_len);
down(linker, "iec_node_set_bitstr", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_get_bitstr`

作用：读位串叶子

```java
// 作用：读位串叶子
// C: int iec_node_get_bitstr(const IecNode *node, uint32_t *bits, int *bit_len);
down(linker, "iec_node_get_bitstr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_set_bitstr_bytes`

作用：写任意长度位串；bit0 在第一字节最高位

```java
// C: int iec_node_set_bitstr_bytes(IecNode *node, const uint8_t *bytes, int bit_len);
down(linker, "iec_node_set_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_node_get_bitstr_bytes`

作用：读任意长度位串到字节缓冲

```java
// C: int iec_node_get_bitstr_bytes(const IecNode *node, uint8_t *dst, size_t cap, int *bit_len);
down(linker, "iec_node_get_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_node_set_vis`

作用：写可见字符串叶子（只保存指针，调用方保证寿命）

```java
// 作用：写可见字符串叶子（只保存指针，调用方保证寿命）
// C: int iec_node_set_vis(IecNode *node, const char *text);
down(linker, "iec_node_set_vis", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_vis`

作用：读可见字符串叶子

```java
// 作用：读可见字符串叶子
// C: const char * iec_node_vis(const IecNode *node);
down(linker, "iec_node_vis", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_set_octet`

作用：写八位组叶子（OctetN、orIdent、Owner）

```java
// 作用：写八位组叶子（OctetN、orIdent、Owner）
// C: int iec_node_set_octet(IecNode *node, const uint8_t *data, size_t n);
down(linker, "iec_node_set_octet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_node_get_octet`

作用：读八位组叶子

```java
// 作用：读八位组叶子
// C: int iec_node_get_octet(const IecNode *node, uint8_t *dst, size_t cap, size_t *out_n);
down(linker, "iec_node_get_octet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_node_set_utc`

作用：写 UTC 时间叶子（8 字节）

```java
// 作用：写 UTC 时间叶子（8 字节）
// C: int iec_node_set_utc(IecNode *node, const uint8_t utc[8]);
down(linker, "iec_node_set_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_get_utc`

作用：读 UTC 时间叶子到 8 字节缓冲

```java
// 作用：读 UTC 时间叶子到 8 字节缓冲
// C: int iec_node_get_utc(const IecNode *node, uint8_t utc[8]);
down(linker, "iec_node_get_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_set_quality`

作用：写 13 位品质，并同步同级名为 q 的位串

```java
// 作用：写 13 位品质，并同步同级名为 q 的位串
// C: int iec_node_set_quality(IecNode *node, uint16_t quality);
down(linker, "iec_node_set_quality", MethodType.methodType(int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_get_quality`

作用：读 13 位品质

```java
// 作用：读 13 位品质
// C: int iec_node_get_quality(const IecNode *node, uint16_t *quality);
down(linker, "iec_node_get_quality", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_set_qbit`

作用：置或清品质位；on 非 0 置位，0 清位

```java
// 作用：置或清品质位；on 非 0 置位，0 清位
// C: int iec_node_set_qbit(IecNode *node, uint16_t mask, int on);
down(linker, "iec_node_set_qbit", MethodType.methodType(int.class, MemoryAddress.class, short.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_substitute_bool`

作用：用布尔值取代叶子；enabled 非 0 时 get 返回取代值

```java
// 作用：用布尔值取代叶子；enabled 非 0 时 get 返回取代值
// C: int iec_node_substitute_bool(IecNode *node, int enabled, int value, uint16_t quality);
down(linker, "iec_node_substitute_bool", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_substitute_utc`

作用：用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值

```java
// 作用：用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值
// C: int iec_node_substitute_utc(IecNode *node, int enabled, const uint8_t utc[8], uint16_t quality);
down(linker, "iec_node_substitute_utc", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_substitute_int128`

作用：用 INT128 取代整数叶子；get_int128 与 MMS 读走取代值

```java
// C: int iec_node_substitute_int128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
down(linker, "iec_node_substitute_int128", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
```

#### `iec_node_substitute_int64`

作用：用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值

```java
// 作用：用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值
// C: int iec_node_substitute_int64(IecNode *node, int enabled, int64_t value, uint16_t quality);
down(linker, "iec_node_substitute_int64", MethodType.methodType(int.class, MemoryAddress.class, int.class, long.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_LONG_LONG, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_substitute_uint128`

作用：用 INT128U 取代无符号叶子；get_uint128 与 MMS 读走取代值

```java
// C: int iec_node_substitute_uint128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
down(linker, "iec_node_substitute_uint128", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
```

#### `iec_node_substitute_uint64`

作用：用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值

```java
// 作用：用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值
// C: int iec_node_substitute_uint64(IecNode *node, int enabled, uint64_t value, uint16_t quality);
down(linker, "iec_node_substitute_uint64", MethodType.methodType(int.class, MemoryAddress.class, int.class, long.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_LONG_LONG, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_substitute_double`

作用：用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值

```java
// 作用：用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值
// C: int iec_node_substitute_double(IecNode *node, int enabled, double value, uint16_t quality);
down(linker, "iec_node_substitute_double", MethodType.methodType(int.class, MemoryAddress.class, int.class, double.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_DOUBLE, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_substitute_octet`

作用：用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值

```java
// 作用：用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值
// C: int iec_node_substitute_octet(IecNode *node, int enabled, const uint8_t *data, size_t n, uint16_t quality);
down(linker, "iec_node_substitute_octet", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_substitute_bitstr`

作用：用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值

```java
// 作用：用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值
// C: int iec_node_substitute_bitstr(IecNode *node, int enabled, uint32_t bits, int bit_len, uint16_t quality);
down(linker, "iec_node_substitute_bitstr", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_node_substitute_bitstr_bytes`

作用：用任意长度位串取代叶子

```java
// C: int iec_node_substitute_bitstr_bytes(IecNode *node, int enabled, const uint8_t *bytes, int bit_len, uint16_t quality);
down(linker, "iec_node_substitute_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_SHORT));
```

#### `iec_node_substitute_utf8`

作用：用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值

```java
// 作用：用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值
// C: int iec_node_substitute_utf8(IecNode *node, int enabled, const char *text, uint16_t quality);
down(linker, "iec_node_substitute_utf8", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
```

#### `iec_node_transient`

作用：节点或其数据对象是否标了 SCL transient

```java
// 作用：节点或其数据对象是否标了 SCL transient
// C: int iec_node_transient(const IecNode *node);
down(linker, "iec_node_transient", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### 控制与定值组（装置侧）

#### `iec_control_set_handler`

作用：安装控制挂钩；真正 Operate 时回调 fn

```java
// 作用：安装控制挂钩；真正 Operate 时回调 fn
// C: void iec_control_set_handler(IecModel *model, IecCtlFn fn, void *user);
down(linker, "iec_control_set_handler", MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_control_select`

作用：Select：按 client_id 选择控制对象。对象带 stSeld 时置真。

```java
// 作用：Select：按 client_id 选择控制对象。对象带 stSeld 时置真。
// C: int iec_control_select(IecModel *model, const char *ref, uint32_t client_id, int test, int *add_cause);
down(linker, "iec_control_select", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_control_operate`

作用：Operate：执行控制命令并改过程状态

```java
// 作用：Operate：执行控制命令并改过程状态
// C: int iec_control_operate(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
down(linker, "iec_control_operate", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_control_cancel`

作用：Cancel：解除该 client_id 的选择

```java
// 作用：Cancel：解除该 client_id 的选择
// C: int iec_control_cancel(IecModel *model, const char *ref, uint32_t client_id, int *add_cause);
down(linker, "iec_control_cancel", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_control_cancel_cmd`

作用：带完整控制参数的 Cancel

```java
// 作用：带完整控制参数的 Cancel
// C: int iec_control_cancel_cmd(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
down(linker, "iec_control_cancel_cmd", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_control_tick`

作用：清过期选择；now_ms 是单调毫秒

```java
// 作用：清过期选择；now_ms 是单调毫秒
// C: void iec_control_tick(IecModel *model, uint32_t now_ms);
down(linker, "iec_control_tick", MethodType.methodType(void.class, MemoryAddress.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_select_active`

作用：切换激活定值组，sg 从 1 起

```java
// 作用：切换激活定值组，sg 从 1 起
// C: int iec_sg_select_active(IecModel *model, int sg);
down(linker, "iec_sg_select_active", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_select_edit`

作用：选择编辑定值组，sg 从 1 起

```java
// 作用：选择编辑定值组，sg 从 1 起
// C: int iec_sg_select_edit(IecModel *model, int sg);
down(linker, "iec_sg_select_edit", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_set_bool`

作用：把布尔定值写入当前编辑组

```java
// 作用：把布尔定值写入当前编辑组
// C: int iec_sg_set_bool(IecModel *model, const char *ref, int value);
down(linker, "iec_sg_set_bool", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_confirm`

作用：确认编辑组，随后切换激活组才读到新值

```java
// 作用：确认编辑组，随后切换激活组才读到新值
// C: int iec_sg_confirm(IecModel *model);
down(linker, "iec_sg_confirm", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_get_bool`

作用：读当前激活组的布尔定值

```java
// 作用：读当前激活组的布尔定值
// C: int iec_sg_get_bool(const IecModel *model, const char *ref, int *value);
down(linker, "iec_sg_get_bool", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_active`

作用：读当前激活定值组号

```java
// 作用：读当前激活定值组号
// C: int iec_sg_active(const IecModel *model);
down(linker, "iec_sg_active", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_edit`

作用：读当前编辑定值组号；0 表示没有编辑组

```java
// 作用：读当前编辑定值组号；0 表示没有编辑组
// C: int iec_sg_edit(const IecModel *model);
down(linker, "iec_sg_edit", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_count`

作用：读定值组个数 NumOfSG

```java
// 作用：读定值组个数 NumOfSG
// C: int iec_sg_count(const IecModel *model);
down(linker, "iec_sg_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_last_act`

作用：读最近一次切换激活组的时刻 LActTm

```java
// 作用：读最近一次切换激活组的时刻 LActTm
// C: int iec_sg_last_act(const IecModel *model, uint8_t utc[8]);
down(linker, "iec_sg_last_act", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_reserve`

作用：Ed2.1 预留 SGCB，seconds 为秒数，<=0 释放

```java
// 作用：Ed2.1 预留 SGCB，seconds 为秒数，<=0 释放
// C: int iec_sg_reserve(IecModel *model, int32_t seconds, uint32_t client_id);
down(linker, "iec_sg_reserve", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_resv_tms`

作用：读 SGCB.ResvTms 剩余秒

```java
// 作用：读 SGCB.ResvTms 剩余秒
// C: int iec_sg_resv_tms(const IecModel *model);
down(linker, "iec_sg_resv_tms", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sgcb_info`

作用：装置侧读定值组控制块当前各属性

```java
// 作用：装置侧读定值组控制块当前各属性
// C: int iec_sgcb_info(const IecModel *model, IecSgCbInfo *info);
// 已封装：model.sgcbInfo(info)
down(linker, "iec_sgcb_info", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sg_resv_owner`

作用：读预留 SGCB 的客户端编号；未预留为 0

```java
// 作用：读预留 SGCB 的客户端编号；未预留为 0
// C: int iec_sg_resv_owner(const IecModel *model);
down(linker, "iec_sg_resv_owner", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### 报告（装置侧）

#### `iec_report_count`

作用：模型里报告控制块实例个数

```java
// 作用：模型里报告控制块实例个数
// C: int iec_report_count(const IecModel *model);
// 已封装：model.reportCount()
down(linker, "iec_report_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_id`

作用：第 index 个报告实例的标识字符串

```java
// 作用：第 index 个报告实例的标识字符串
// C: const char * iec_report_id(const IecModel *model, int index);
// 已封装：model.reportId(i)
down(linker, "iec_report_id", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_item`

作用：第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name

```java
// 作用：第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name
// C: int iec_report_item(const IecModel *model, int index, char *item, size_t cap);
// 已封装：model.reportItem(i)
down(linker, "iec_report_item", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_datset`

作用：第 index 个报告实例的 DatSet（SCL datSet 名）

```java
// 作用：第 index 个报告实例的 DatSet（SCL datSet 名）
// C: const char * iec_report_datset(const IecModel *model, int index);
// 已封装：model.reportDatset(i)
down(linker, "iec_report_datset", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_conf_rev`

作用：第 index 个报告实例的 ConfRev

```java
// 作用：第 index 个报告实例的 ConfRev
// C: uint32_t iec_report_conf_rev(const IecModel *model, int index);
// 已封装：model.reportConfRev(i)
down(linker, "iec_report_conf_rev", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_buffered`

作用：该实例是否缓冲报告（缓冲为 1，非缓冲为 0）

```java
// 作用：该实例是否缓冲报告（缓冲为 1，非缓冲为 0）
// C: int iec_report_buffered(const IecModel *model, int index);
down(linker, "iec_report_buffered", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_enable`

作用：使能或禁止该报告实例，并记下 client_id

```java
// 作用：使能或禁止该报告实例，并记下 client_id
// C: int iec_report_enable(IecModel *model, int index, int enabled, uint32_t client_id);
down(linker, "iec_report_enable", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_enabled`

作用：第 index 个报告实例是否已使能

```java
// 作用：第 index 个报告实例是否已使能
// C: int iec_report_enabled(const IecModel *model, int index);
// 已封装：model.reportEnabled(i)
down(linker, "iec_report_enabled", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_report_info`

作用：装置侧读第 index 个报告实例当前各属性

```java
// 作用：装置侧读第 index 个报告实例当前各属性
// C: int iec_report_info(const IecModel *model, int index, IecRcbInfo *info);
// 已封装：model.reportInfo(i, info)
down(linker, "iec_report_info", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_set_optflds`

作用：装置侧写报告可选字段；已使能时失败

```java
// C: int iec_report_set_optflds(IecModel *model, int index, uint32_t bits);
// 已封装：model.reportSetOptflds(i, bits)
down(linker, "iec_report_set_optflds", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_report_set_trgops`

作用：装置侧写报告触发条件；已使能时失败

```java
// C: int iec_report_set_trgops(IecModel *model, int index, uint32_t bits);
// 已封装：model.reportSetTrgops(i, bits)
down(linker, "iec_report_set_trgops", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_report_set_buftm`

作用：装置侧写报告缓冲等待时间；已使能时失败

```java
// C: int iec_report_set_buftm(IecModel *model, int index, uint32_t ms);
// 已封装：model.reportSetBuftm(i, ms)
down(linker, "iec_report_set_buftm", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_report_set_intgpd`

作用：装置侧写报告完整性周期；已使能时失败

```java
// C: int iec_report_set_intgpd(IecModel *model, int index, uint32_t ms);
// 已封装：model.reportSetIntgpd(i, ms)
down(linker, "iec_report_set_intgpd", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_report_set_rptid`

作用：装置侧写报告标识；已使能时失败

```java
// C: int iec_report_set_rptid(IecModel *model, int index, const char *rptid);
// 已封装：model.reportSetRptid(i, rptid)
down(linker, "iec_report_set_rptid", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_report_set_datset`

作用：装置侧改报告数据集；已使能时失败

```java
// C: int iec_report_set_datset(IecModel *model, int index, const char *datset);
// 已封装：model.reportSetDatset(i, datset)
down(linker, "iec_report_set_datset", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_report_reserve`

作用：装置侧预留报告实例

```java
// C: int iec_report_reserve(IecModel *model, int index, int32_t resv_tms, uint32_t client_id);
// 已封装：model.reportReserve(i, resvTms, clientId)
down(linker, "iec_report_reserve", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_report_reserved`

作用：读报告预留

```java
// C: int iec_report_reserved(const IecModel *model, int index, int32_t *resv_tms);
// 已封装：model.reportReserved(i)
down(linker, "iec_report_reserved", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_report_set_segment_max`

作用：设置一条分段报告的内容上限字节数，0 用缺省 900

```java
// 作用：设置一条分段报告的内容上限字节数，0 用缺省 900
// C: int iec_report_set_segment_max(IecModel *model, int index, int max_bytes);
down(linker, "iec_report_set_segment_max", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_gi`

作用：对该报告实例发总召唤

```java
// 作用：对该报告实例发总召唤
// C: int iec_report_gi(IecModel *model, int index);
down(linker, "iec_report_gi", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_buffered_count`

作用：该实例缓冲里尚未取出的报告条数

```java
// 作用：关掉报告缓冲等待窗口，并按完整性周期发出全数据报告
// C: int iec_report_buffered_count(const IecModel *model, int index);
down(linker, "iec_report_buffered_count", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_tick`

作用：关掉报告缓冲等待窗口，并按完整性周期发出全数据报告

```java
// 作用：关掉报告缓冲等待窗口，并按完整性周期发出全数据报告
// C: void iec_report_tick(IecModel *model, uint32_t now_ms);
down(linker, "iec_report_tick", MethodType.methodType(void.class, MemoryAddress.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_encode`

作用：取出一条报告编码到调用方缓冲区

```java
// 作用：取出一条报告编码到调用方缓冲区
// C: int iec_report_encode(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_report_encode", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_encode_mms`

作用：取出一条报告并套进 MMS 信息报告（变量表名 RPT）

```java
// 作用：把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告
// C: int iec_report_encode_mms(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_report_encode_mms", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_head_entry`

作用：把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告

```java
// 作用：把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告
// C: int iec_report_head_entry(const IecModel *model, int index, uint8_t id[8]);
down(linker, "iec_report_head_entry", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_sync`

作用：丢掉条目标识不大于 id 的已缓存报告

```java
// 作用：丢掉条目标识不大于 id 的已缓存报告
// C: int iec_report_sync(IecModel *model, int index, const uint8_t id[8]);
down(linker, "iec_report_sync", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_report_purge`

作用：清空这个报告实例的缓冲

```java
// 作用：清空这个报告实例的缓冲
// C: int iec_report_purge(IecModel *model, int index);
down(linker, "iec_report_purge", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### GOOSE

#### `iec_goose_set_hook`

作用：安装 GOOSE 发帧挂钩；钩子收到完整以太网帧（0x88B8）

```java
// 作用：安装 GOOSE 发帧挂钩；钩子收到完整以太网帧（0x88B8）
// C: void iec_goose_set_hook(IecModel *model, IecFrameFn fn, void *user);
down(linker, "iec_goose_set_hook", MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_count`

作用：模型里 GOOSE 控制块个数

```java
// 作用：模型里 GOOSE 控制块个数
// C: int iec_goose_count(const IecModel *model);
// 已封装：model.gooseCount()
down(linker, "iec_goose_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_id`

作用：第 index 个 GoCB 的 GoID

```java
// 作用：第 index 个 GoCB 的 GoID
// C: const char * iec_goose_id(const IecModel *model, int index);
// 已封装：model.gooseId(i)
down(linker, "iec_goose_id", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_item`

作用：第 index 个 GoCB 的 MMS 名 LN$GO$name

```java
// 作用：第 index 个 GoCB 的 MMS 名 LN$GO$name
// C: int iec_goose_item(const IecModel *model, int index, char *item, size_t cap);
// 已封装：model.gooseItem(i)
down(linker, "iec_goose_item", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_datset`

作用：第 index 个 GoCB 的 DatSet（SCL datSet 名）

```java
// 作用：第 index 个 GoCB 的 DatSet（SCL datSet 名）
// C: const char * iec_goose_datset(const IecModel *model, int index);
// 已封装：model.gooseDatset(i)
down(linker, "iec_goose_datset", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_conf_rev`

作用：第 index 个 GoCB 的 ConfRev

```java
// 作用：第 index 个 GoCB 的 ConfRev
// C: uint32_t iec_goose_conf_rev(const IecModel *model, int index);
// 已封装：model.gooseConfRev(i)
down(linker, "iec_goose_conf_rev", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_tick`

作用：按心跳间隔推进 GOOSE 重传。成员为空或编码失败时本帧不发出。

```java
// 作用：按心跳间隔推进 GOOSE 重传
// C: void iec_goose_tick(IecModel *model, uint32_t now_ms);
down(linker, "iec_goose_tick", MethodType.methodType(void.class, MemoryAddress.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_enable`

作用：装置侧打开或关闭 GOOSE 发布

```java
// 作用：装置侧打开或关闭 GOOSE 发布
// C: int iec_goose_enable(IecModel *model, int index, int enabled);
down(linker, "iec_goose_enable", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_enabled`

作用：第 index 个 GoCB 是否正在发布

```java
// 作用：第 index 个 GoCB 是否正在发布
// C: int iec_goose_enabled(const IecModel *model, int index);
// 已封装：model.gooseEnabled(i)
down(linker, "iec_goose_enabled", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_goose_st_num`

作用：第 index 个 GoCB 当前 stNum

```java
// 作用：第 index 个 GoCB 当前 stNum
// C: uint32_t iec_goose_st_num(const IecModel *model, int index);
// 已封装：model.gooseStNum(i)
down(linker, "iec_goose_st_num", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_goose_sq_num`

作用：第 index 个 GoCB 当前 sqNum

```java
// 作用：第 index 个 GoCB 当前 sqNum
// C: uint32_t iec_goose_sq_num(const IecModel *model, int index);
// 已封装：model.gooseSqNum(i)
down(linker, "iec_goose_sq_num", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_goose_info`

作用：装置侧读第 index 个 GoCB 当前各属性

```java
// 作用：装置侧读第 index 个 GoCB 当前各属性
// C: int iec_goose_info(const IecModel *model, int index, IecGoCbInfo *info);
// 已封装：model.gooseInfo(i, info)
down(linker, "iec_goose_info", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_set_min_ms`

作用：装置侧写 GOOSE 最短重传间隔；正在发布时失败

```java
// C: int iec_goose_set_min_ms(IecModel *model, int index, uint32_t ms);
// 已封装：model.gooseSetMinMs(i, ms)
down(linker, "iec_goose_set_min_ms", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_goose_set_max_ms`

作用：装置侧写 GOOSE 心跳间隔；正在发布时失败

```java
// C: int iec_goose_set_max_ms(IecModel *model, int index, uint32_t ms);
// 已封装：model.gooseSetMaxMs(i, ms)
down(linker, "iec_goose_set_max_ms", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_goose_set_id`

作用：装置侧写 GoID；正在发布时失败

```java
// C: int iec_goose_set_id(IecModel *model, int index, const char *goid);
// 已封装：model.gooseSetId(i, goid)
down(linker, "iec_goose_set_id", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_goose_set_datset`

作用：装置侧改 GOOSE 数据集；正在发布时失败

```java
// C: int iec_goose_set_datset(IecModel *model, int index, const char *datset);
// 已封装：model.gooseSetDatset(i, datset)
down(linker, "iec_goose_set_datset", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_goose_set_sec`

作用：设置 GOOSE 62351-6 密钥；AES-GCM 同时加密 APDU；alg 为 0 关闭

```java
// C: int iec_goose_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
down(linker, "iec_goose_set_sec", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
```

#### `iec_goose_set_sec_next`

作用：登记 GOOSE 62351-6 下一把密钥；alg 为 0 清除

```java
// C: int iec_goose_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
down(linker, "iec_goose_set_sec_next", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
```

#### `iec_goose_decode`

作用：解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员

```java
// 作用：解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员
// C: int iec_goose_decode(const uint8_t *frame, size_t len, char *goid, size_t goid_cap, uint32_t *st_num, uint32_t *sq_num, int *bool_value, int *has_bool);
down(linker, "iec_goose_decode", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_alldata`

作用：取出 GOOSE 帧里全部数据成员

```java
// 作用：取出 GOOSE 帧里全部数据成员
// C: int iec_goose_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_goose_alldata", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_apply`

作用：按 goID 把 GOOSE allData 写入模型数据集和 ExtRef

```java
// 作用：按 goID 把 GOOSE allData 写入模型数据集和 ExtRef
// C: int iec_goose_apply(IecModel *model, const uint8_t *frame, size_t len);
down(linker, "iec_goose_apply", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_live`

作用：订阅侧：该 GoCB 最近一帧是否仍在 timeAllowedtoLive 内

```java
// 作用：订阅侧：该 GoCB 最近一帧是否仍在 timeAllowedtoLive 内
// C: int iec_goose_live(const IecModel *model, int index);
down(linker, "iec_goose_live", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_phyaddr`

作用：读 GoCB.DstAddress（PHYCOMADDR）

```java
// 作用：读 GoCB.DstAddress（PHYCOMADDR）
// C: int iec_goose_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
down(linker, "iec_goose_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_goose_set_phyaddr`

作用：写 GoCB.DstAddress；正在发布时失败

```java
// 作用：写 GoCB.DstAddress；正在发布时失败
// C: int iec_goose_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
down(linker, "iec_goose_set_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, byte.class, short.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_CHAR, CLinker.C_SHORT, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### 采样值

#### `iec_sv_alldata`

作用：取出采样值帧里的采样数据块

```java
// 作用：取出采样值帧里的采样数据块
// C: int iec_sv_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_sv_alldata", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_set_hook`

作用：安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）

```java
// 作用：安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）
// C: void iec_sv_set_hook(IecModel *model, IecFrameFn fn, void *user);
down(linker, "iec_sv_set_hook", MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_count`

作用：模型里采样值控制块个数

```java
// 作用：模型里采样值控制块个数
// C: int iec_sv_count(const IecModel *model);
// 已封装：model.svCount()
down(linker, "iec_sv_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_id`

作用：第 index 个 SvCB 的 svID

```java
// 作用：第 index 个 SvCB 的 svID
// C: const char * iec_sv_id(const IecModel *model, int index);
// 已封装：model.svId(i)
down(linker, "iec_sv_id", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_item`

作用：第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name

```java
// 作用：第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name
// C: int iec_sv_item(const IecModel *model, int index, char *item, size_t cap);
// 已封装：model.svItem(i)
down(linker, "iec_sv_item", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_datset`

作用：第 index 个 SvCB 的 DatSet（SCL datSet 名）

```java
// 作用：第 index 个 SvCB 的 DatSet（SCL datSet 名）
// C: const char * iec_sv_datset(const IecModel *model, int index);
// 已封装：model.svDatset(i)
down(linker, "iec_sv_datset", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_conf_rev`

作用：第 index 个 SvCB 的 ConfRev

```java
// 作用：第 index 个 SvCB 的 ConfRev
// C: uint32_t iec_sv_conf_rev(const IecModel *model, int index);
// 已封装：model.svConfRev(i)
down(linker, "iec_sv_conf_rev", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_set_92le`

作用：打开或关闭 9-2LE 整数通道打包

```java
// 作用：打开或关闭 9-2LE 整数通道打包
// C: int iec_sv_set_92le(IecModel *model, int index, int enable);
down(linker, "iec_sv_set_92le", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_92le_pack`

作用：把电流电压和品质打成 9-2LE 采样块

```java
// 作用：把电流电压和品质打成 9-2LE 采样块
// C: int iec_sv_92le_pack(const int32_t *amp, const uint32_t *q, int nch, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_sv_92le_pack", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_92le_get`

作用：从 9-2LE 采样块取出第 ch 通道的幅值和品质

```java
// 作用：从 9-2LE 采样块取出第 ch 通道的幅值和品质
// C: int iec_sv_92le_get(const uint8_t *sample, size_t n, int ch, int32_t *amp, uint32_t *q);
down(linker, "iec_sv_92le_get", MethodType.methodType(int.class, MemoryAddress.class, long.class, int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_publish`

作用：发布该 SvCB 当前采样队列为一帧以太网。数据集成员为空或打包失败时返回错误。

```java
// 作用：发布该 SvCB 当前采样队列为一帧以太网
// C: int iec_sv_publish(IecModel *model, int index);
down(linker, "iec_sv_publish", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_set_sec`

作用：设置采样值 62351-6 密钥；AES-GCM 同时加密 APDU；参数与 iec_goose_set_sec 相同

```java
// C: int iec_sv_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
down(linker, "iec_sv_set_sec", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_set_sec_next`

作用：登记采样值 62351-6 下一把密钥；参数与 iec_sv_set_sec 相同

```java
// C: int iec_sv_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
down(linker, "iec_sv_set_sec_next", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
```

#### `iec_sv_enable`

作用：装置侧打开或关闭采样值发布

```java
// 作用：装置侧打开或关闭采样值发布
// C: int iec_sv_enable(IecModel *model, int index, int enabled);
down(linker, "iec_sv_enable", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_enabled`

作用：第 index 个 SvCB 是否正在发布

```java
// 作用：第 index 个 SvCB 是否正在发布
// C: int iec_sv_enabled(const IecModel *model, int index);
// 已封装：model.svEnabled(i)
down(linker, "iec_sv_enabled", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_smp_cnt`

作用：第 index 个 SvCB 当前 smpCnt

```java
// 作用：第 index 个 SvCB 当前 smpCnt
// C: int iec_sv_smp_cnt(const IecModel *model, int index);
// 已封装：model.svSmpCnt(i)
down(linker, "iec_sv_smp_cnt", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_sv_smp_rate`

作用：第 index 个 SvCB 的 SmpRate

```java
// 作用：第 index 个 SvCB 的 SmpRate
// C: int iec_sv_smp_rate(const IecModel *model, int index);
// 已封装：model.svSmpRate(i)
down(linker, "iec_sv_smp_rate", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_smp_mod`

作用：第 index 个 SvCB 的 SmpMod（Ed1 返回 0）

```java
// 作用：第 index 个 SvCB 的 SmpMod
// C: int iec_sv_smp_mod(const IecModel *model, int index);
// 已封装：model.svSmpMod(i)
down(linker, "iec_sv_smp_mod", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_noasdu`

作用：第 index 个 SvCB 的 noASDU

```java
// 作用：第 index 个 SvCB 的 noASDU
// C: int iec_sv_noasdu(const IecModel *model, int index);
// 已封装：model.svNoasdu(i)
down(linker, "iec_sv_noasdu", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_sv_info`

作用：装置侧读第 index 个 SvCB 当前各属性

```java
// 作用：装置侧读第 index 个 SvCB 当前各属性
// C: int iec_sv_info(const IecModel *model, int index, IecSvCbInfo *info);
// 已封装：model.svInfo(i, info)
down(linker, "iec_sv_info", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_set_smp_rate`

作用：装置侧写采样率；正在发布时失败

```java
// C: int iec_sv_set_smp_rate(IecModel *model, int index, uint32_t rate);
// 已封装：model.svSetSmpRate(i, rate)
down(linker, "iec_sv_set_smp_rate", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_sv_set_id`

作用：装置侧写 svID；正在发布时失败

```java
// C: int iec_sv_set_id(IecModel *model, int index, const char *svid);
// 已封装：model.svSetId(i, svid)
down(linker, "iec_sv_set_id", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_sv_set_smp_mod`

作用：装置侧写采样模式；Ed1 或正在发布时失败

```java
// C: int iec_sv_set_smp_mod(IecModel *model, int index, uint32_t mod);
// 已封装：model.svSetSmpMod(i, mod)
down(linker, "iec_sv_set_smp_mod", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_sv_set_smp_synch`

作用：装置侧写采样同步标识；正在发布时失败

```java
// C: int iec_sv_set_smp_synch(IecModel *model, int index, uint32_t synch);
// 已封装：model.svSetSmpSynch(i, synch)
down(linker, "iec_sv_set_smp_synch", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_sv_set_datset`

作用：装置侧改采样值数据集；正在发布时失败

```java
// C: int iec_sv_set_datset(IecModel *model, int index, const char *datset);
// 已封装：model.svSetDatset(i, datset)
down(linker, "iec_sv_set_datset", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_sv_reserve`

作用：装置侧预留单播采样值；MSVCB 失败

```java
// C: int iec_sv_reserve(IecModel *model, int index, int on, uint32_t client_id);
// 已封装：model.svReserve(i, on, clientId)
down(linker, "iec_sv_reserve", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_sv_reserved`

作用：读单播采样值预留

```java
// C: int iec_sv_reserved(const IecModel *model, int index, int *on);
// 已封装：model.svReserved(i)
down(linker, "iec_sv_reserved", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_sv_decode`

作用：解开采样值以太网帧：采样标识、采样计数、采样内容

```java
// 作用：解开采样值以太网帧：采样标识、采样计数、采样内容
// C: int iec_sv_decode(const uint8_t *frame, size_t len, char *svid, size_t svid_cap, uint16_t *smp_cnt, const uint8_t **sample, size_t *sample_len);
down(linker, "iec_sv_decode", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_apply`

作用：按 svID/APPID/confRev 把采样值写入匹配的 SvCB 数据集

```java
// 作用：按 svID/APPID/confRev 把采样值写入匹配的 SvCB 数据集
// C: int iec_sv_apply(IecModel *model, const uint8_t *frame, size_t len);
down(linker, "iec_sv_apply", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_live`

作用：订阅侧：该 SvCB 最近一帧是否未超时（缺省 1 秒）

```java
// 作用：订阅侧：该 SvCB 最近一帧是否未超时（缺省 1 秒）
// C: int iec_sv_live(const IecModel *model, int index);
down(linker, "iec_sv_live", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_phyaddr`

作用：读 SvCB.DstAddress（PHYCOMADDR）

```java
// 作用：读 SvCB.DstAddress（PHYCOMADDR）
// C: int iec_sv_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
down(linker, "iec_sv_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_set_phyaddr`

作用：写 SvCB.DstAddress；正在发布时失败

```java
// 作用：写 SvCB.DstAddress；正在发布时失败
// C: int iec_sv_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
down(linker, "iec_sv_set_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, byte.class, short.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_CHAR, CLinker.C_SHORT, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### 以太网组帧

#### `iec_eth_apdu`

作用：从以太网帧取出 APDU

```java
// 作用：从以太网帧取出 APDU
// C: #define IEC_API
#endif

/* 组以太网帧：目的/源 MAC、可选 VLAN、EtherType、9-2 头（APPID、长度、reserved1 仿真位）。
   装不下返回 0。frame 输出；cap 容量；dst/src 各 6 字节；vlan 非 0 才加 802.1Q；
   prio 0～7；vlan_id 12 位；etype IEC_ETH_GOOSE 或 IEC_ETH_SV；appid APPID；
   apdu/apdu_len 已编码的 GOOSE/savPdu；sim 非 0 则 reserved1 最低位置位。 */
IEC_API size_t iec_eth_apdu(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan, uint8_t prio, uint16_t vlan_id, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);
down(linker, "iec_eth_apdu", MethodType.methodType(long.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, int.class, byte.class, short.class, short.class, short.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_CHAR, CLinker.C_SHORT, CLinker.C_SHORT, CLinker.C_SHORT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_eth_find`

作用：按网卡名或索引打开以太网口

```java
// 作用：按网卡名或索引打开以太网口
// C: int iec_eth_find(const uint8_t *frame, size_t len, uint16_t etype, size_t *off);
down(linker, "iec_eth_find", MethodType.methodType(int.class, MemoryAddress.class, long.class, short.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_SHORT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_eth_apdu_body`

作用：从以太网帧取出 APDU 正文（去掉 9-2 头）

```java
// 作用：从以太网帧取出 APDU 正文（去掉 9-2 头）
// C: int iec_eth_apdu_body(const uint8_t *frame, size_t len, uint16_t etype, const uint8_t **apdu, size_t *apdu_n);
down(linker, "iec_eth_apdu_body", MethodType.methodType(int.class, MemoryAddress.class, long.class, short.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_SHORT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_eth_92hdr`

作用：组 9-2 以太网头

```java
// 作用：组 9-2 以太网头
// C: int iec_eth_92hdr(const uint8_t *frame, size_t len, uint16_t etype, uint16_t *appid, int *sim);
down(linker, "iec_eth_92hdr", MethodType.methodType(int.class, MemoryAddress.class, long.class, short.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_SHORT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_eth_vlans`

作用：列出本机 VLAN 口

```java
// 作用：列出本机 VLAN 口
// C: int iec_eth_vlans(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner, uint8_t *prio);
down(linker, "iec_eth_vlans", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_eth_tci`

作用：组或解析 VLAN TCI

```java
// 作用：组或解析 VLAN TCI
// C: int iec_eth_tci(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner);
down(linker, "iec_eth_tci", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_eth_macs`

作用：列出本机以太网口 MAC

```java
// 作用：列出本机以太网口 MAC
// C: int iec_eth_macs(const uint8_t *frame, size_t len, uint8_t dst[6], uint8_t src[6]);
down(linker, "iec_eth_macs", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_parse_mac`

作用：把 MAC 文本解析成 6 字节

```java
// 作用：把 MAC 文本解析成 6 字节
// C: int iec_parse_mac(const char *s, uint8_t mac[6]);
down(linker, "iec_parse_mac", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_parse_appid`

作用：把 APPID 文本解析成 16 位整数

```java
// 作用：把 APPID 文本解析成 16 位整数
// C: int iec_parse_appid(const char *s, uint16_t *appid);
down(linker, "iec_parse_appid", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### 进程内日志与文件

#### `iec_lcb_count`

作用：模型里日志控制块个数

```java
// 作用：模型里日志控制块个数
// C: int iec_lcb_count(const IecModel *model);
// 已封装：model.lcbCount()
down(linker, "iec_lcb_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_lcb_id`

作用：第 index 个 LCB 的 LogRef（SCL logName）

```java
// 作用：第 index 个 LCB 的 LogRef（SCL logName）
// C: const char * iec_lcb_id(const IecModel *model, int index);
// 已封装：model.lcbId(i)
down(linker, "iec_lcb_id", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_lcb_item`

作用：第 index 个 LCB 的 MMS 名 LN$LG$name

```java
// 作用：第 index 个 LCB 的 MMS 名 LN$LG$name
// C: int iec_lcb_item(const IecModel *model, int index, char *item, size_t cap);
// 已封装：model.lcbItem(i)
down(linker, "iec_lcb_item", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_lcb_datset`

作用：第 index 个 LCB 的 DatSet（SCL datSet 名）

```java
// 作用：第 index 个 LCB 的 DatSet（SCL datSet 名）
// C: const char * iec_lcb_datset(const IecModel *model, int index);
// 已封装：model.lcbDatset(i)
down(linker, "iec_lcb_datset", MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_lcb_enabled`

作用：第 index 个 LCB 是否记日志

```java
// 作用：第 index 个 LCB 是否记日志
// C: int iec_lcb_enabled(const IecModel *model, int index);
// 已封装：model.lcbEnabled(i)
down(linker, "iec_lcb_enabled", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_lcb_enable`

作用：装置侧打开或关闭日志记录

```java
// 作用：装置侧打开或关闭日志记录
// C: int iec_lcb_enable(IecModel *model, int index, int enabled);
// 已封装：model.lcbEnable(i, enabled)
down(linker, "iec_lcb_enable", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_lcb_info`

作用：装置侧读第 index 个 LCB 当前各属性

```java
// 作用：装置侧读第 index 个 LCB 当前各属性
// C: int iec_lcb_info(const IecModel *model, int index, IecLcbInfo *info);
// 已封装：model.lcbInfo(i, info)
down(linker, "iec_lcb_info", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_lcb_set_trgops`

作用：装置侧写日志触发条件；正在记日志时失败

```java
// C: int iec_lcb_set_trgops(IecModel *model, int index, uint32_t bits);
// 已封装：model.lcbSetTrgops(i, bits)
down(linker, "iec_lcb_set_trgops", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_lcb_set_intgpd`

作用：装置侧写日志完整性周期；正在记日志时失败

```java
// C: int iec_lcb_set_intgpd(IecModel *model, int index, uint32_t ms);
// 已封装：model.lcbSetIntgpd(i, ms)
down(linker, "iec_lcb_set_intgpd", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_lcb_set_buftm`

作用：装置侧写日志缓冲等待时间；正在记日志时失败。大于 0 时到点才写出。

```java
// C: int iec_lcb_set_buftm(IecModel *model, int index, uint32_t ms);
// 已封装：model.lcbSetBuftm(i, ms)
down(linker, "iec_lcb_set_buftm", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_lcb_set_datset`

作用：装置侧改日志数据集；正在记日志时失败

```java
// C: int iec_lcb_set_datset(IecModel *model, int index, const char *datset);
// 已封装：model.lcbSetDatset(i, datset)
down(linker, "iec_lcb_set_datset", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_lcb_set_logref`

作用：装置侧写日志引用；正在记日志时失败

```java
// C: int iec_lcb_set_logref(IecModel *model, int index, const char *logref);
// 已封装：model.lcbSetLogref(i, logref)
down(linker, "iec_lcb_set_logref", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_lcb_set_optflds`

作用：装置侧写日志可选字段；正在记日志时失败

```java
// C: int iec_lcb_set_optflds(IecModel *model, int index, uint32_t bits);
// 已封装：model.lcbSetOptflds(i, bits)
down(linker, "iec_lcb_set_optflds", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_log_write`

作用：向指定进程内日志追加一条文本。时间是 Unix 秒。

```java
// 作用：向指定进程内日志追加一条文本。时间是 Unix 秒。
// C: int iec_log_write(IecModel *model, const char *name, const char *text);
down(linker, "iec_log_write", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_log_count`

作用：读指定进程内日志当前条数

```java
// 作用：读指定进程内日志当前条数
// C: int iec_log_count(const IecModel *model, const char *name);
down(linker, "iec_log_count", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_log_status`

作用：装置侧 Journal 状态

```java
down(linker, "iec_log_status", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
// 已封装：model.logStatus(name)
```

#### `iec_file_add`

作用：向模型加入一份进程内文件副本

```java
// 作用：向模型加入一份进程内文件副本
// C: int iec_file_add(IecModel *model, const char *name, const void *data, size_t len);
down(linker, "iec_file_add", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_file_get`

作用：按文件名取出进程内文件内容和长度

```java
// 作用：按文件名取出进程内文件内容和长度
// C: int iec_file_get(const IecModel *model, const char *name, const uint8_t **data, size_t *len);
down(linker, "iec_file_get", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_file_delete`

作用：删除模型里的进程内文件

```java
// 作用：删除模型里的进程内文件
// C: int iec_file_delete(IecModel *model, const char *name);
down(linker, "iec_file_delete", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_file_rename`

作用：给进程内文件改名（from 旧名，to 新名）

```java
// 作用：给进程内文件改名（from 旧名，to 新名）
// C: int iec_file_rename(IecModel *model, const char *from, const char *to);
down(linker, "iec_file_rename", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_log_read`

作用：装置侧读全部日志注解

```java
// C: int iec_log_read(const IecModel *model, const char *name, char *buf, size_t cap);
// 已封装：model.logRead(name)
down(linker, "iec_log_read", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_log_clear`

作用：装置侧 initializeJournal

```java
// C: int iec_log_clear(IecModel *model, const char *name);
// 已封装：model.logClear(name)
down(linker, "iec_log_clear", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_file_dir`

作用：进程内文件目录

```java
// C: int iec_file_dir(const IecModel *model, char *buf, size_t cap);
// 已封装：model.fileDir()
down(linker, "iec_file_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

### 运行时 tick

#### `iec_runtime_tick`

作用：推进控制超时、报告周期和 GOOSE 重传

```java
// 作用：推进控制超时、报告周期和 GOOSE 重传
// C: void iec_runtime_tick(IecModel *model, uint32_t now_ms);
down(linker, "iec_runtime_tick", MethodType.methodType(void.class, MemoryAddress.class, int.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### MMS 服务端

#### `iec_server_create`

作用：按模型创建 MMS 服务端，失败返回空

```java
// 作用：按模型创建 MMS 服务端，失败返回空
// C: IecServer * iec_server_create(IecModel *model);
// 已封装：new Server(model)
down(linker, "iec_server_create", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_destroy`

作用：关闭监听并释放服务端

```java
// 作用：关闭监听并释放服务端
// C: void iec_server_destroy(IecServer *server);
// 已封装：server.close()
down(linker, "iec_server_destroy", MethodType.methodType(void.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_listen`

作用：绑定 IP/端口开始监听；port 为 0 由系统分配

```java
// 作用：绑定 IP/端口开始监听；port 为 0 由系统分配
// C: int iec_server_listen(IecServer *server, const char *bind_ip, uint16_t port);
// 已封装：server.listen(ip, port)
down(linker, "iec_server_listen", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_port`

作用：读实际监听端口

```java
// 作用：读实际监听端口
// C: uint16_t iec_server_port(const IecServer *server);
// 已封装：server.port()
down(linker, "iec_server_port", MethodType.methodType(short.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_SHORT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_conn_count`

作用：已接受的 MMS 连接数（含尚未关联）

```java
// 作用：已接受的 MMS 连接数（含尚未关联）
// C: int iec_server_conn_count(const IecServer *server);
down(linker, "iec_server_conn_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_set_max_conn`

作用：设置同时接受的 MMS 连接上限，夹在 1～IEC_MMS_ASSOC_MAX

```java
// 作用：设置同时接受的 MMS 连接上限，夹在 1～IEC_MMS_ASSOC_MAX
// C: int iec_server_set_max_conn(IecServer *server, int n);
down(linker, "iec_server_set_max_conn", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_set_assoc_hook`

作用：安装关联建立/拆除通知；fn 为空则取消

```java
// 作用：安装关联建立/拆除通知；fn 为空则取消
// C: void iec_server_set_assoc_hook(IecServer *server, IecAssocFn fn, void *user);
down(linker, "iec_server_set_assoc_hook", MethodType.methodType(void.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_set_keepalive`

作用：设置服务端 TCP 保活；idle_s 为 0 关闭

```java
// 作用：服务端在报文传输前先做加密握手
// C: int iec_server_set_keepalive(IecServer *server, int idle_s, int interval_s, int cnt);
down(linker, "iec_server_set_keepalive", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_set_tls`

作用：服务端在报文传输前先做加密握手。路径超长失败，不截断

```java
// 作用：服务端在报文传输前先做加密握手
// C: int iec_server_set_tls(IecServer *server, const char *cert_file, const char *key_file);
down(linker, "iec_server_set_tls", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_set_tls_ca`

作用：双向 TLS：握手时要客户端证书

```java
// C: int iec_server_set_tls_ca(IecServer *server, const char *ca_file);
down(linker, "iec_server_set_tls_ca", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_set_password`

作用：设置服务端 ACSE 口令；空串表示不要求认证。最长 255，超长失败，不截断

```java
// 作用：设置服务端 ACSE 口令；空串表示不要求认证
// C: int iec_server_set_password(IecServer *server, const char *password);
down(linker, "iec_server_set_password", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_set_acse_cert`

作用：IEC 62351-4：服务端 ACSE 证书

```java
// C: int iec_server_set_acse_cert(IecServer *server, const char *cert_file, const char *key_file, const char *ca_file);
down(linker, "iec_server_set_acse_cert", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_set_osi`

作用：设置服务端 COTP CC/AARE 用的 TSEL/SSEL/PSEL/AP-title

```java
// 作用：设置服务端 COTP CC/AARE 用的 TSEL/SSEL/PSEL/AP-title
// C: int iec_server_set_osi(IecServer *server, const char *tsel, const char *ssel, const char *psel, const char *ap_title, int ae_qual);
down(linker, "iec_server_set_osi", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_tls_supported`

作用：本构建是否能做 MMS TLS 客户端握手

```java
// 作用：本构建是否能做 MMS TLS 客户端握手
// C: int iec_tls_supported(void);
down(linker, "iec_tls_supported", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_poll`

作用：在调用线程处理一次套接字事件；timeout_ms 为 0 只扫一遍。报告编码失败时丢掉该条最旧缓冲。

```java
// 作用：在调用线程处理一次套接字事件；timeout_ms 为 0 只扫一遍
// C: int iec_server_poll(IecServer *server, int timeout_ms);
// 已封装：server.poll(timeoutMs)
down(linker, "iec_server_poll", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_set_nonblock`

作用：服务端套接字非阻塞收包；缺省关闭。TLS 连接仍阻塞。

```java
// C: int iec_server_set_nonblock(IecServer *server, int on);
down(linker, "iec_server_set_nonblock", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_server_nonblock`

作用：服务端是否按非阻塞收包。空句柄返回 0。

```java
// C: int iec_server_nonblock(const IecServer *server);
down(linker, "iec_server_nonblock", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_server_request_stop`

作用：请求停止 poll 循环

```java
// 作用：请求停止 poll 循环
// C: void iec_server_request_stop(IecServer *server);
// 已封装：server.requestStop()
down(linker, "iec_server_request_stop", MethodType.methodType(void.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_server_running`

作用：服务端是否仍在运行

```java
// 作用：服务端是否仍在运行
// C: int iec_server_running(const IecServer *server);
// 已封装：server.running()
down(linker, "iec_server_running", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### MMS 客户端·连接与会话

#### `iec_client_set_keepalive`

作用：设置客户端 TCP 保活，与服务端同一套参数

```java
// 作用：把认证口令写入关联请求
// C: int iec_client_set_keepalive(IecClient *client, int idle_s, int interval_s, int cnt);
down(linker, "iec_client_set_keepalive", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_set_password`

作用：把认证口令写入关联请求。最长 255，超长失败，不截断

```java
// 作用：把认证口令写入关联请求
// C: int iec_client_set_password(IecClient *client, const char *password);
down(linker, "iec_client_set_password", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_set_acse_cert`

作用：IEC 62351-4：客户端 ACSE 证书

```java
// C: int iec_client_set_acse_cert(IecClient *client, const char *cert_file, const char *key_file, const char *ca_file);
down(linker, "iec_client_set_acse_cert", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_set_osi`

作用：设置传输层/会话层/表示层选择子和对象标题

```java
// 作用：设置传输层/会话层/表示层选择子和对象标题
// C: int iec_client_set_osi(IecClient *client, const char *tsel, const char *ssel, const char *psel, const char *ap_title, int ae_qual);
down(linker, "iec_client_set_osi", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_create`

作用：创建 MMS 客户端，失败返回空

```java
// 作用：创建 MMS 客户端，失败返回空
// C: IecClient * iec_client_create(void);
// 已封装：new Client()
down(linker, "iec_client_create", MethodType.methodType(MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_destroy`

作用：关闭连接并释放客户端

```java
// 作用：关闭连接并释放客户端
// C: void iec_client_destroy(IecClient *client);
// 已封装：client.close()
down(linker, "iec_client_destroy", MethodType.methodType(void.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_connect`

作用：完成 TCP、COTP 和 MMS 关联

```java
// 作用：完成 TCP、COTP 和 MMS 关联
// C: int iec_client_connect(IecClient *client, const char *host, uint16_t port, int timeout_ms);
// 已封装：client.connect(host, port, timeoutMs)
down(linker, "iec_client_connect", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, short.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_SHORT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_connect_tls`

作用：先做加密握手再完成关联

```java
// 作用：先做加密握手再完成关联
// C: int iec_client_connect_tls(IecClient *client, const char *host, uint16_t port, int timeout_ms, const char *ca_file);
down(linker, "iec_client_connect_tls", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, short.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_SHORT, CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_set_tls`

作用：设置客户端证书，随后 connect_tls 送给对端

```java
// C: int iec_client_set_tls(IecClient *client, const char *cert_file, const char *key_file);
down(linker, "iec_client_set_tls", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_max_pdu`

作用：关联协商的 MMS PDU 上限

```java
// 作用：关联协商的 MMS PDU 上限
// C: uint32_t iec_client_max_pdu(const IecClient *client);
down(linker, "iec_client_max_pdu", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_outstanding`

作用：关联协商的未完成确认请求上限

```java
// 作用：关联协商的未完成确认请求上限
// C: uint32_t iec_client_outstanding(const IecClient *client);
down(linker, "iec_client_outstanding", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_report`

作用：读一条服务端主动送来的信息报告

```java
// 作用：读一条服务端主动送来的信息报告
// C: int iec_client_read_report(IecClient *client, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_read_report", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_close`

作用：关闭连接，不释放客户端对象

```java
// 作用：关闭连接，不释放客户端对象
// C: void iec_client_close(IecClient *client);
// 已封装：client.disconnect()
down(linker, "iec_client_close", MethodType.methodType(void.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_cancel`

作用：取消最近一次尚未完成的确认请求，连接仍可用

```java
// 作用：取消最近一次尚未完成的确认请求，连接仍可用
// C: int iec_client_cancel(IecClient *client);
down(linker, "iec_client_cancel", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_client_last_invoke`

作用：最近一次已发出确认请求的 invokeID；尚未发过为 0

```java
// 作用：最近一次已发出确认请求的 invokeID；尚未发过为 0
// C: uint32_t iec_client_last_invoke(const IecClient *client);
down(linker, "iec_client_last_invoke", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_client_post_read`

作用：发出读请求但不收响应，占用一条 outstanding

```java
// 作用：发出读请求但不收响应，占用一条 outstanding
// C: int iec_client_post_read(IecClient *client, const char *domain, const char *item);
down(linker, "iec_client_post_read", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_post_write`

作用：发出写请求但不收响应，占用一条 outstanding

```java
// C: int iec_client_post_write(IecClient *client, const char *domain, const char *item, const uint8_t *val, size_t n);
down(linker, "iec_client_post_write", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_client_wait_mms`

作用：收取一条 MMS PDU（配合 post_read / post_write）

```java
// 作用：收取一条 MMS PDU（配合 post_read / post_write）
// C: int iec_client_wait_mms(IecClient *client, uint8_t *resp, size_t cap, size_t *out_len);
down(linker, "iec_client_wait_mms", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_client_set_nonblock`

作用：客户端套接字非阻塞收包；缺省关闭

```java
// C: int iec_client_set_nonblock(IecClient *client, int on);
down(linker, "iec_client_set_nonblock", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_nonblock`

作用：客户端是否按非阻塞收包

```java
// C: int iec_client_nonblock(const IecClient *client);
down(linker, "iec_client_nonblock", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_client_poll`

作用：非阻塞时扫一次套接字

```java
// C: int iec_client_poll(IecClient *client, int timeout_ms);
down(linker, "iec_client_poll", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_cancel_invoke`

作用：取消指定 invoke 的未完成确认请求

```java
// 作用：取消指定 invoke 的未完成确认请求
// C: int iec_client_cancel_invoke(IecClient *client, uint32_t invoke);
down(linker, "iec_client_cancel_invoke", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_trk_last`

作用：读出最近一次服务跟踪；没有记过时 service 为 IEC_TRK_NONE

```java
// 作用：强制中止关联，成功后不再发请求
// C: int iec_trk_last(const IecModel *model, IecTrk *out);
down(linker, "iec_trk_last", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_abort`

作用：强制中止关联，成功后不再发请求

```java
// 作用：强制中止关联，成功后不再发请求
// C: int iec_client_abort(IecClient *client);
down(linker, "iec_client_abort", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_release`

作用：正常结束关联，成功后不再发请求

```java
// 作用：正常结束关联，成功后不再发请求
// C: int iec_client_release(IecClient *client);
down(linker, "iec_client_release", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_last_error`

作用：最近一次客户端错误文本；没有错误时是空串

```java
// 作用：最近一次客户端错误文本；没有错误时是空串
// C: const char * iec_client_last_error(const IecClient *client);
down(linker, "iec_client_last_error", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### MMS 客户端·数据集

#### `iec_client_dataset_names`

作用：列出该域名下的数据集名

```java
// 作用：列出该域名下的数据集名
// C: int iec_client_dataset_names(IecClient *client, const char *domain, char *buf, size_t cap);
down(linker, "iec_client_dataset_names", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_dataset`

作用：读数据集各成员当前值

```java
// 作用：读数据集各成员当前值
// C: int iec_client_read_dataset(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_read_dataset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_dataset_dir`

作用：列出数据集成员名

```java
// 作用：列出数据集成员名
// C: int iec_client_dataset_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap);
down(linker, "iec_client_dataset_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_create_dataset`

作用：创建数据集

```java
// 作用：写数据集各成员当前值
// C: int iec_client_create_dataset(IecClient *client, const char *domain, const char *item, const char *const *members, int nmem);
down(linker, "iec_client_create_dataset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_write_dataset`

作用：写数据集各成员当前值

```java
// 作用：写数据集各成员当前值
// C: int iec_client_write_dataset(IecClient *client, const char *domain, const char *item, const uint8_t *values, size_t len);
down(linker, "iec_client_write_dataset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_delete_dataset`

作用：删除数据集

```java
// 作用：删除数据集
// C: int iec_client_delete_dataset(IecClient *client, const char *domain, const char *item);
down(linker, "iec_client_delete_dataset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### MMS 客户端·文件

#### `iec_client_file_open`

作用：打开远端文件，写出句柄和长度

```java
// 作用：打开远端文件，写出句柄和长度
// C: int iec_client_file_open(IecClient *client, const char *name, int32_t *frsm, uint32_t *size);
down(linker, "iec_client_file_open", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_file_read`

作用：按句柄读一块远端文件内容

```java
// 作用：按句柄读一块远端文件内容
// C: int iec_client_file_read(IecClient *client, int32_t frsm, uint8_t *dst, size_t cap, size_t *out_len, int *more);
down(linker, "iec_client_file_read", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_file_close`

作用：关闭远端文件句柄

```java
// 作用：关闭远端文件句柄
// C: int iec_client_file_close(IecClient *client, int32_t frsm);
down(linker, "iec_client_file_close", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_file_delete`

作用：删除远端文件

```java
// 作用：删除远端文件
// C: int iec_client_file_delete(IecClient *client, const char *name);
down(linker, "iec_client_file_delete", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_file_rename`

作用：远端文件改名

```java
// 作用：远端文件改名
// C: int iec_client_file_rename(IecClient *client, const char *from, const char *to);
down(linker, "iec_client_file_rename", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_file_dir`

作用：列出远端文件名

```java
// 作用：列出远端文件名
// C: int iec_client_file_dir(IecClient *client, char *buf, size_t cap);
down(linker, "iec_client_file_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_file_attr`

作用：读远端文件长度和最近修改时间

```java
// 作用：读远端文件长度和最近修改时间
// C: int iec_client_file_attr(IecClient *client, const char *name, uint32_t *size, uint32_t *mtime);
down(linker, "iec_client_file_attr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_file_obtain`

作用：把源文件拉到服务端目标名（对端来取或进程内复制）

```java
// 作用：把源文件拉到服务端目标名（对端来取或进程内复制）
// C: int iec_client_file_obtain(IecClient *client, const char *source, const char *dest);
down(linker, "iec_client_file_obtain", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_file_add`

作用：在客户端侧准备文件，供对端来拉

```java
// 作用：在客户端侧准备文件，供对端来拉
// C: int iec_client_file_add(IecClient *client, const char *name, const void *data, size_t len);
down(linker, "iec_client_file_add", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_set_file_chunk`

作用：设置客户端作为文件服务时的 FileRead 块长

```java
down(linker, "iec_client_set_file_chunk", MethodType.methodType(int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_client_file_chunk`

作用：读客户端作为文件服务时的 FileRead 块长

```java
down(linker, "iec_client_file_chunk", MethodType.methodType(long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_client_file_get`

作用：GetFile：连续 FileOpen/FileRead/FileClose 把内容写入 dst

```java
// 作用：GetFile：连续 FileOpen/FileRead/FileClose 把内容写入 dst
// C: int iec_client_file_get(IecClient *client, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_file_get", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### MMS 客户端·控制块与定值组

#### `iec_client_get_rcb`

作用：读出缓冲或非缓冲报告控制块当前各属性。任一项失败则整次失败。

```java
// 作用：读出缓冲或非缓冲报告控制块当前各属性。任一项失败则整次失败。
// C: int iec_client_get_rcb(IecClient *client, const char *domain, const char *item, IecRcbInfo *info);
down(linker, "iec_client_get_rcb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_get_gocb`

作用：读出 GOOSE 控制块当前各属性

```java
// 作用：读出 GOOSE 控制块当前各属性
// C: int iec_client_get_gocb(IecClient *client, const char *domain, const char *item, IecGoCbInfo *info);
down(linker, "iec_client_get_gocb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_get_svcb`

作用：读出组播或单播采样值控制块当前各属性

```java
// 作用：读出组播或单播采样值控制块当前各属性
// C: int iec_client_get_svcb(IecClient *client, const char *domain, const char *item, IecSvCbInfo *info);
down(linker, "iec_client_get_svcb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_get_sgcb`

作用：读出定值组控制块当前各属性

```java
// 作用：读出定值组控制块当前各属性
// C: int iec_client_get_sgcb(IecClient *client, const char *domain, const char *item, IecSgCbInfo *info);
down(linker, "iec_client_get_sgcb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_sg_select_active`

作用：切换当前生效的定值组，组号从 1 起

```java
// 作用：切换当前生效的定值组，组号从 1 起
// C: int iec_client_sg_select_active(IecClient *client, const char *domain, const char *item, uint32_t sg);
down(linker, "iec_client_sg_select_active", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_sg_select_edit`

作用：选定要编辑的定值组，组号从 1 起

```java
// 作用：选定要编辑的定值组，组号从 1 起
// C: int iec_client_sg_select_edit(IecClient *client, const char *domain, const char *item, uint32_t sg);
down(linker, "iec_client_sg_select_edit", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_sg_confirm`

作用：确认编辑组，新定值要等切换到激活组后才读到

```java
// 作用：确认编辑组，新定值要等切换到激活组后才读到
// C: int iec_client_sg_confirm(IecClient *client, const char *domain, const char *item);
down(linker, "iec_client_sg_confirm", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_get_lcb`

作用：读出日志控制块当前各属性

```java
// 作用：读出日志控制块当前各属性
// C: int iec_client_get_lcb(IecClient *client, const char *domain, const char *item, IecLcbInfo *info);
down(linker, "iec_client_get_lcb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_cb_enable`

作用：打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志

```java
// 作用：打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志
down(linker, "iec_client_cb_enable", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_cb_enabled`

作用：读控制块当前是否已打开（0 关，1 开）

```java
// 作用：读控制块当前是否已打开（0 关，1 开）
down(linker, "iec_client_cb_enabled", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_report_gi`

作用：对该报告发总召唤，立刻上送当前数据集

```java
// 作用：对该报告发总召唤，立刻上送当前数据集
// C: int iec_client_report_gi(IecClient *client, const char *domain, const char *item);
down(linker, "iec_client_report_gi", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_report_purge`

作用：清空缓冲报告里已缓存的条目；非缓冲报告没有这项

```java
// 作用：清空缓冲报告里已缓存的条目；非缓冲报告没有这项
// C: int iec_client_report_purge(IecClient *client, const char *domain, const char *item);
down(linker, "iec_client_report_purge", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_report_sync`

作用：按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告；非缓冲报告没有这项

```java
// 作用：按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告；非缓冲报告没有这项
// C: int iec_client_report_sync(IecClient *client, const char *domain, const char *item, const uint8_t id[8]);
down(linker, "iec_client_report_sync", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_report_optflds`

作用：设置报告可选字段（是否带序号、时标、数据集名等，10 位）；报告已打开时不能改

```java
// 作用：设置报告可选字段（是否带序号、时标、数据集名等，10 位）；报告已打开时不能改
// C: int iec_client_report_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
down(linker, "iec_client_report_optflds", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_report_trgops`

作用：设置报告触发条件（数据变化、品质变化、总召唤等，6 位）；报告已打开时不能改

```java
// 作用：设置报告触发条件（数据变化、品质变化、总召唤等，6 位）；报告已打开时不能改
// C: int iec_client_report_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits);
down(linker, "iec_client_report_trgops", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_report_buftm`

作用：设置报告缓冲等待时间（毫秒，到期再发）；报告已打开时不能改

```java
// 作用：设置报告缓冲等待时间（毫秒，到期再发）；报告已打开时不能改
// C: int iec_client_report_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_report_buftm", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_report_intgpd`

作用：设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）；报告已打开时不能改

```java
// 作用：设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）；报告已打开时不能改
// C: int iec_client_report_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_report_intgpd", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_report_rptid`

作用：设置报告标识字符串；报告已打开时不能改

```java
// 作用：设置报告标识字符串；报告已打开时不能改
// C: int iec_client_report_rptid(IecClient *client, const char *domain, const char *item, const char *rptid);
down(linker, "iec_client_report_rptid", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_report_datset`

作用：设置报告关联的数据集；报告已打开时不能改

```java
// 作用：设置报告关联的数据集；报告已打开时不能改
// C: int iec_client_report_datset(IecClient *client, const char *domain, const char *item, const char *datset);
down(linker, "iec_client_report_datset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_gocb_mintime`

作用：设置 GOOSE 事件后最短重传间隔（毫秒）；正在发布时不能改

```java
// 作用：设置 GOOSE 事件后最短重传间隔（毫秒）；正在发布时不能改
// C: int iec_client_gocb_mintime(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_gocb_mintime", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_gocb_maxtime`

作用：设置 GOOSE 稳定后心跳重传间隔（毫秒）；正在发布时不能改

```java
// 作用：设置 GOOSE 稳定后心跳重传间隔（毫秒）；正在发布时不能改
// C: int iec_client_gocb_maxtime(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_gocb_maxtime", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_gocb_goid`

作用：设置 GOOSE 应用标识；正在发布时不能改

```java
// 作用：设置 GOOSE 应用标识；正在发布时不能改
// C: int iec_client_gocb_goid(IecClient *client, const char *domain, const char *item, const char *goid);
down(linker, "iec_client_gocb_goid", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_gocb_datset`

作用：设置 GOOSE 关联的数据集；正在发布时不能改

```java
// 作用：设置 GOOSE 关联的数据集；正在发布时不能改
// C: int iec_client_gocb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
down(linker, "iec_client_gocb_datset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_gocb_fixed`

作用：设置 GOOSE 报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改

```java
// 作用：设置 GOOSE 报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改
// C: int iec_client_gocb_fixed(IecClient *client, const char *domain, const char *item, int enable);
down(linker, "iec_client_gocb_fixed", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_svcb_smprate`

作用：设置采样率；正在发布时不能改

```java
// 作用：设置采样率；正在发布时不能改
// C: int iec_client_svcb_smprate(IecClient *client, const char *domain, const char *item, uint32_t rate);
down(linker, "iec_client_svcb_smprate", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_svcb_svid`

作用：设置组播/单播采样标识；正在发布时不能改

```java
// 作用：设置组播/单播采样标识；正在发布时不能改
// C: int iec_client_svcb_svid(IecClient *client, const char *domain, const char *item, const char *svid);
down(linker, "iec_client_svcb_svid", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_svcb_smpmod`

作用：设置采样模式（按周波、按秒等）；第 1 版没有这项；正在发布时不能改

```java
// 作用：设置采样模式（按周波、按秒等）；第 1 版没有这项；正在发布时不能改
// C: int iec_client_svcb_smpmod(IecClient *client, const char *domain, const char *item, uint32_t mod);
down(linker, "iec_client_svcb_smpmod", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_svcb_smpsynch`

作用：设置采样同步标识：0 未同步，1 本地，2 全局；正在发布时不能改

```java
// 作用：设置采样同步标识：0 未同步，1 本地，2 全局；正在发布时不能改
// C: int iec_client_svcb_smpsynch(IecClient *client, const char *domain, const char *item, uint32_t synch);
down(linker, "iec_client_svcb_smpsynch", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_svcb_noasdu`

作用：设置一帧以太网里装几个采样块（1～255）；正在发布时不能改

```java
// 作用：设置一帧以太网里装几个采样块（1～255）；正在发布时不能改
// C: int iec_client_svcb_noasdu(IecClient *client, const char *domain, const char *item, uint32_t n);
down(linker, "iec_client_svcb_noasdu", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_svcb_optflds`

作用：设置采样值可选字段（时标、采样率等，8 位）；正在发布时不能改

```java
// 作用：设置采样值可选字段（时标、采样率等，8 位）；正在发布时不能改
// C: int iec_client_svcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
down(linker, "iec_client_svcb_optflds", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_svcb_fixed`

作用：设置采样值报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改

```java
// 作用：设置采样值报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改
// C: int iec_client_svcb_fixed(IecClient *client, const char *domain, const char *item, int enable);
down(linker, "iec_client_svcb_fixed", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_svcb_datset`

作用：设置采样值关联的数据集；正在发布时不能改

```java
// 作用：设置采样值关联的数据集；正在发布时不能改
// C: int iec_client_svcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
down(linker, "iec_client_svcb_datset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_lcb_trgops`

作用：设置日志触发条件（数据变化等，6 位）；正在记日志时不能改

```java
// 作用：设置日志触发条件（数据变化等，6 位）；正在记日志时不能改
// C: int iec_client_lcb_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits);
down(linker, "iec_client_lcb_trgops", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_lcb_intgpd`

作用：设置日志完整性周期（毫秒；0 表示不按周期记）；正在记日志时不能改

```java
// 作用：设置日志完整性周期（毫秒；0 表示不按周期记）；正在记日志时不能改
// C: int iec_client_lcb_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_lcb_intgpd", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_lcb_buftm`

作用：设置日志缓冲等待时间（毫秒）；正在记日志时不能改

```java
// 作用：设置日志缓冲等待时间（毫秒）；正在记日志时不能改
// C: int iec_client_lcb_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_lcb_buftm", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_lcb_datset`

作用：设置日志关联的数据集；正在记日志时不能改

```java
// 作用：设置日志关联的数据集；正在记日志时不能改
// C: int iec_client_lcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
down(linker, "iec_client_lcb_datset", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_lcb_logref`

作用：设置日志引用（记到哪本日志）；空串失败；正在记日志时不能改

```java
// 作用：设置日志引用（记到哪本日志）；空串失败；正在记日志时不能改
// C: int iec_client_lcb_logref(IecClient *client, const char *domain, const char *item, const char *logref);
down(linker, "iec_client_lcb_logref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_lcb_optflds`

作用：设置日志条目要带哪些可选字段（序号、时标等，8 位）；正在记日志时不能改

```java
// 作用：设置日志条目要带哪些可选字段（序号、时标等，8 位）；正在记日志时不能改
// C: int iec_client_lcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
down(linker, "iec_client_lcb_optflds", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_cb_reserve`

作用：预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放

```java
// 作用：预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放
down(linker, "iec_client_cb_reserve", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_cb_reserved`

作用：读预留状态：非缓冲报告/单播采样值是 0 或 1；缓冲报告/定值组是剩余秒，独占为 -1

```java
// 作用：读预留状态：非缓冲报告/单播采样值是 0 或 1；缓冲报告/定值组是剩余秒，独占为 -1
down(linker, "iec_client_cb_reserved", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_read_phyaddr`

作用：读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）

```java
// 作用：读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）
// C: int iec_client_read_phyaddr(...);
down(linker, "iec_client_read_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_write_phyaddr`

作用：写 GOOSE/采样值目的地址；PRIORITY 0–7、VLAN-ID 0–4095；正在发布时不能改

```java
// 作用：写 GOOSE/采样值目的地址；PRIORITY 0–7、VLAN-ID 0–4095；正在发布时不能改
// C: int iec_client_write_phyaddr(...);
down(linker, "iec_client_write_phyaddr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, byte.class, short.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_CHAR, CLinker.C_SHORT, CLinker.C_SHORT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### MMS 客户端·日志与 GOOSE/SV 引用

#### `iec_client_log_read`

作用：读指定日志的全部条目到 buf

```java
// 作用：只读指定条目标识之后的日志条目
// C: int iec_client_log_read(IecClient *client, const char *journal, char *buf, size_t cap);
down(linker, "iec_client_log_read", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_log_after`

作用：只读指定条目标识之后的日志条目

```java
// 作用：只读指定条目标识之后的日志条目
// C: int iec_client_log_after(IecClient *client, const char *journal, const uint8_t *entry, size_t n, char *buf, size_t cap);
down(linker, "iec_client_log_after", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_log_clear`

作用：清空指定日志

```java
// 作用：清空指定日志
// C: int iec_client_log_clear(IecClient *client, const char *journal);
down(linker, "iec_client_log_clear", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_log_status`

作用：读当前日志条数

```java
// 作用：读当前日志条数
// C: int iec_client_log_status(IecClient *client, const char *journal, uint32_t *entries);
down(linker, "iec_client_log_status", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_log_names`

作用：列出服务器里的日志名

```java
// 作用：列出服务器里的日志名
// C: int iec_client_log_names(IecClient *client, char *buf, size_t cap);
down(linker, "iec_client_log_names", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_log_by_time`

作用：按起止时间读日志条目

```java
// 作用：按起止时间读日志条目
// C: int iec_client_log_by_time(IecClient *client, const char *journal, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap);
down(linker, "iec_client_log_by_time", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_ds_ref`

作用：读控制块所挂数据集的第 index 个成员名。缓冲不够失败不截断。

```java
// 作用：读控制块所挂数据集的第 index 个成员名。缓冲不够失败不截断。
// C: int iec_client_ds_ref(IecClient *client, const char *domain, const char *cb, int index, char *buf, size_t cap);
down(linker, "iec_client_ds_ref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_ds_element`

作用：查某成员在数据集里的序号，从 0 起

```java
// 作用：查某成员在数据集里的序号，从 0 起
// C: int iec_client_ds_element(IecClient *client, const char *domain, const char *cb, const char *member, int *index);
down(linker, "iec_client_ds_element", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_goose_ref`

作用：读 GOOSE 所挂数据集的第 index 个成员名

```java
// 作用：读 GOOSE 所挂数据集的第 index 个成员名
// C: int iec_client_goose_ref(IecClient *client, const char *domain, const char *gocb, int index, char *buf, size_t cap);
down(linker, "iec_client_goose_ref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_goose_element`

作用：查某成员在 GOOSE 数据集里的序号

```java
// 作用：查某成员在 GOOSE 数据集里的序号
// C: int iec_client_goose_element(IecClient *client, const char *domain, const char *gocb, const char *member, int *index);
down(linker, "iec_client_goose_element", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_sv_ref`

作用：读采样值所挂数据集的第 index 个成员名

```java
// 作用：读采样值所挂数据集的第 index 个成员名
// C: int iec_client_sv_ref(IecClient *client, const char *domain, const char *svcb, int index, char *buf, size_t cap);
down(linker, "iec_client_sv_ref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_sv_element`

作用：查某成员在采样值数据集里的序号

```java
// 作用：查某成员在采样值数据集里的序号
// C: int iec_client_sv_element(IecClient *client, const char *domain, const char *svcb, const char *member, int *index);
down(linker, "iec_client_sv_element", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### MMS 客户端·目录与定义

#### `iec_client_name_count`

作用：该域名下命名变量个数

```java
// 作用：该域名下命名变量个数
// C: int iec_client_name_count(IecClient *client, const char *domain);
down(linker, "iec_client_name_count", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_names`

作用：列出该域名下命名变量，每行一个 LN$FC$DO

```java
// 作用：列出该域名下命名变量，每行一个 LN$FC$DO
// C: int iec_client_names(IecClient *client, const char *domain, char *buf, size_t cap);
down(linker, "iec_client_names", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_names_of`

作用：按对象类列出名字

```java
// 作用：列出服务器目录（逻辑设备或文件等，kind 见目录类别）
// C: int iec_client_names_of(IecClient *client, const char *domain, int name_class, char *buf, size_t cap);
down(linker, "iec_client_names_of", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_directory`

作用：列出服务器目录（逻辑设备或文件等，kind 见目录类别）

```java
// 作用：列出服务器目录（逻辑设备或文件等，kind 见目录类别）
// C: int iec_client_directory(IecClient *client, int kind, char *buf, size_t cap);
down(linker, "iec_client_directory", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_server_dir`

作用：列出服务器里的逻辑设备名

```java
// 作用：列出服务器里的逻辑设备名
// C: int iec_client_server_dir(IecClient *client, char *buf, size_t cap);
down(linker, "iec_client_server_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_identify`

作用：读对端自我介绍：厂商、型号、修订

```java
// 作用：读对端自我介绍：厂商、型号、修订
// C: int iec_client_identify(IecClient *client, char *vendor, size_t vcap, char *model, size_t mcap, char *rev, size_t rcap);
down(linker, "iec_client_identify", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_status`

作用：读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行

```java
// 作用：读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行
// C: int iec_client_status(IecClient *client, uint32_t *logical, uint32_t *physical);
down(linker, "iec_client_status", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_data_def`

作用：读数据定义：种类写成 bool、int、struct 等

```java
// 作用：读数据定义：种类写成 bool、int、struct 等
// C: int iec_client_data_def(IecClient *client, const char *domain, const char *item, char *kind, size_t cap);
down(linker, "iec_client_data_def", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_ln_dir`

作用：列出该逻辑设备下的逻辑节点名。缓冲不够失败不截断。

```java
// 作用：列出该逻辑设备下的逻辑节点名。缓冲不够失败不截断。
// C: int iec_client_ln_dir(IecClient *client, const char *domain, char *buf, size_t cap);
down(linker, "iec_client_ln_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_ln_objects`

作用：按对象类列出该逻辑节点下的名字（报告、数据集等）

```java
// 作用：按对象类列出该逻辑节点下的名字（报告、数据集等）
// C: int iec_client_ln_objects(IecClient *client, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
down(linker, "iec_client_ln_objects", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_data_dir`

作用：列出数据对象下的数据属性名

```java
// 作用：列出数据对象下的数据属性名
// C: int iec_client_data_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap);
down(linker, "iec_client_data_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_all`

作用：读该逻辑节点下各数据对象当前值（不含控制块）

```java
// 作用：读该逻辑节点下各数据对象当前值（不含控制块）
// C: int iec_client_read_all(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_read_all", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_all_cb`

作用：列出该逻辑节点下各类控制块名字

```java
// 作用：列出该逻辑节点下各类控制块名字
// C: int iec_client_all_cb(IecClient *client, const char *domain, const char *ln, char *buf, size_t cap);
down(linker, "iec_client_all_cb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_all_cb_values`

作用：GetAllCBValues：按控制块读出当前 MMS Data

```java
// 作用：GetAllCBValues：按控制块读出当前 MMS Data
// C: int iec_client_all_cb_values(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_all_cb_values", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

### MMS 客户端·叶子读写与遥控

#### `iec_client_read_n`

作用：一次读多个 MMS 变量，各成员 Data 依次排在 dst。任一条失败则整次失败。

```java
// 作用：一次读多个 MMS 变量，各成员 Data 依次排在 dst。任一条失败则整次失败。
// C: int iec_client_read_n(IecClient *client, const char *domain, const char *const *items, int nitem, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_read_n", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_write_n`

作用：一次写多个 MMS 变量

```java
// 作用：一次写多个 MMS 变量
// C: int iec_client_write_n(IecClient *client, const char *domain, const char *const *items, int nitem, const uint8_t *values, size_t len);
down(linker, "iec_client_write_n", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_bool`

作用：读 MMS 布尔叶子

```java
// 作用：读 MMS 布尔叶子
// C: int iec_client_read_bool(IecClient *client, const char *domain, const char *item, int *value);
// 已封装：client.readBool(domain, item)
down(linker, "iec_client_read_bool", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_write_bool`

作用：写 MMS 布尔叶子

```java
// 作用：写 MMS 布尔叶子
// C: int iec_client_write_bool(IecClient *client, const char *domain, const char *item, int value);
// 已封装：client.writeBool(domain, item, v)
down(linker, "iec_client_write_bool", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_float`

作用：读 MMS 浮点叶子

```java
// 作用：读 MMS 浮点叶子
// C: int iec_client_read_float(IecClient *client, const char *domain, const char *item, float *value);
// 已封装：client.readFloat(domain, item)
down(linker, "iec_client_read_float", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_write_float`

作用：写 MMS 浮点叶子

```java
// 作用：写 MMS 浮点叶子
// C: int iec_client_write_float(IecClient *client, const char *domain, const char *item, float value);
// 已封装：client.writeFloat(domain, item, f)
down(linker, "iec_client_write_float", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, float.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_FLOAT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_double`

作用：读 MMS FLOAT64 叶子；32 位浮点会提升成 double

```java
// 作用：读 MMS FLOAT64 叶子；32 位浮点会提升成 double
// C: int iec_client_read_double(IecClient *client, const char *domain, const char *item, double *value);
down(linker, "iec_client_read_double", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_write_double`

作用：写 MMS FLOAT64 叶子

```java
// 作用：写 MMS FLOAT64 叶子
// C: int iec_client_write_double(IecClient *client, const char *domain, const char *item, double value);
down(linker, "iec_client_write_double", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, double.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_DOUBLE));
```

#### `iec_client_read_uint`

作用：读 MMS 无符号整数叶子

```java
// 作用：读 MMS 无符号整数叶子
// C: int iec_client_read_uint(IecClient *client, const char *domain, const char *item, uint32_t *value);
down(linker, "iec_client_read_uint", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_write_uint`

作用：写 MMS 无符号整数叶子

```java
// 作用：写 MMS 无符号整数叶子
// C: int iec_client_write_uint(IecClient *client, const char *domain, const char *item, uint32_t value);
down(linker, "iec_client_write_uint", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_int`

作用：读 MMS 有符号整数叶子

```java
// 作用：读 MMS 有符号整数叶子
// C: int iec_client_read_int(IecClient *client, const char *domain, const char *item, int32_t *value);
down(linker, "iec_client_read_int", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_write_int`

作用：写 MMS 有符号整数叶子

```java
// 作用：写 MMS 有符号整数叶子
// C: int iec_client_write_int(IecClient *client, const char *domain, const char *item, int32_t value);
down(linker, "iec_client_write_int", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_read_int64`

作用：读 INT64；较短 INTEGER 会提升成 int64

```java
// 作用：读 INT64；较短 INTEGER 会提升成 int64
// C: int iec_client_read_int64(IecClient *client, const char *domain, const char *item, int64_t *value);
down(linker, "iec_client_read_int64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_write_int64`

作用：写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝

```java
// 作用：写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝
// C: int iec_client_write_int64(IecClient *client, const char *domain, const char *item, int64_t value);
down(linker, "iec_client_write_int64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_client_read_int128`

作用：读 INT128；较短 INTEGER 会符号扩展成 16 字节

```java
// 作用：读 INT128；较短 INTEGER 会符号扩展成 16 字节
// C: int iec_client_read_int128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
down(linker, "iec_client_read_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_write_int128`

作用：写 INT128；超过目标叶子宽度会被拒绝

```java
// 作用：写 INT128；超过目标叶子宽度会被拒绝
// C: int iec_client_write_int128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]);
down(linker, "iec_client_write_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_read_uint64`

作用：读 INT64U；较短 Unsigned 会提升成 uint64

```java
// 作用：读 INT64U；较短 Unsigned 会提升成 uint64
// C: int iec_client_read_uint64(IecClient *client, const char *domain, const char *item, uint64_t *value);
down(linker, "iec_client_read_uint64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_write_uint64`

作用：写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝

```java
// 作用：写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝
// C: int iec_client_write_uint64(IecClient *client, const char *domain, const char *item, uint64_t value);
down(linker, "iec_client_write_uint64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_uint128`

作用：读 INT128U；较短 Unsigned 会零扩展成 16 字节

```java
// 作用：读 INT128U；较短 Unsigned 会零扩展成 16 字节
// C: int iec_client_read_uint128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
down(linker, "iec_client_read_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_write_uint128`

作用：写 INT128U；超过目标叶子宽度会被拒绝

```java
// 作用：写 INT128U；超过目标叶子宽度会被拒绝
// C: int iec_client_write_uint128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]);
down(linker, "iec_client_write_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_write_control`

作用：写控制结构（控制值、来源、序号、时标、试验、检查）

```java
// 作用：写控制结构（控制值、来源、序号、时标、试验、检查）
// C: int iec_client_write_control(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check);
down(linker, "iec_client_write_control", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_write_control_tm`

作用：定时控制：写带执行时刻的控制结构，到点才改状态

```java
// 作用：定时控制：写带执行时刻的控制结构，到点才改状态
// C: int iec_client_write_control_tm(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]);
down(linker, "iec_client_write_control_tm", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_control_note`

作用：取出最近一次控制捎带的失败原因或成功结束通知

```java
// 作用：取出最近一次控制捎带的失败原因或成功结束通知
// C: int iec_client_control_note(const IecClient *client, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_control_note", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_parse_control_note`

作用：解开控制信息报告：失败原因或成功结束通知

```java
// 作用：解开控制信息报告：失败原因或成功结束通知
down(linker, "iec_parse_control_note", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_client_parse_control_note`

作用：解开本客户端最近一次控制信息报告

```java
// 作用：解开本客户端最近一次控制信息报告
down(linker, "iec_client_parse_control_note", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_bitstr`

作用：读 MMS 位串叶子

```java
// 作用：读 MMS 位串叶子
// C: int iec_client_read_bitstr(IecClient *client, const char *domain, const char *item, uint32_t *bits);
down(linker, "iec_client_read_bitstr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_write_bitstr`

作用：写 MMS 位串叶子

```java
// 作用：写 MMS 位串叶子
// C: int iec_client_write_bitstr(IecClient *client, const char *domain, const char *item, uint32_t bits, int bit_len);
down(linker, "iec_client_write_bitstr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_client_read_bitstr_bytes`

作用：读任意长度 MMS 位串到字节缓冲

```java
// C: int iec_client_read_bitstr_bytes(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap, int *bit_len);
down(linker, "iec_client_read_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_client_write_bitstr_bytes`

作用：写任意长度 MMS 位串

```java
// C: int iec_client_write_bitstr_bytes(IecClient *client, const char *domain, const char *item, const uint8_t *bytes, int bit_len);
down(linker, "iec_client_write_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_vis`

作用：读 MMS 可见字符串叶子

```java
// 作用：读 MMS 可见字符串叶子
// C: int iec_client_read_vis(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
down(linker, "iec_client_read_vis", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_write_vis`

作用：写 MMS 可见字符串叶子

```java
// 作用：写 MMS 可见字符串叶子
// C: int iec_client_write_vis(IecClient *client, const char *domain, const char *item, const char *text);
down(linker, "iec_client_write_vis", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_set_vis_cap`

作用：记下可见字符串上限，写前按这个上限预检

```java
// 作用：记下可见字符串上限，写前按这个上限预检
// C: int iec_client_set_vis_cap(IecClient *client, const char *domain, const char *item, int cap);
down(linker, "iec_client_set_vis_cap", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_vis_cap`

作用：已记下的可见字符串上限

```java
// 作用：已记下的可见字符串上限
// C: int iec_client_vis_cap(IecClient *client, const char *domain, const char *item);
down(linker, "iec_client_vis_cap", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_read_utf8`

作用：读 Unicode255；VisibleString 会按 UTF-8 文本收下

```java
// 作用：读 Unicode255；VisibleString 会按 UTF-8 文本收下
// C: int iec_client_read_utf8(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
down(linker, "iec_client_read_utf8", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_client_write_utf8`

作用：写 Unicode255，按 MMSString（0x90）编码

```java
// 作用：写 Unicode255，按 MMSString（0x90）编码
// C: int iec_client_write_utf8(IecClient *client, const char *domain, const char *item, const char *text);
down(linker, "iec_client_write_utf8", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_write_octets`

作用：写八位组叶子，常用于报告条目标识

```java
// 作用：写八位组叶子，常用于报告条目标识
// C: int iec_client_write_octets(IecClient *client, const char *domain, const char *item, const uint8_t *data, size_t len);
down(linker, "iec_client_write_octets", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_octets`

作用：读 MMS 八位组叶子

```java
// 作用：读 MMS 八位组叶子
// C: int iec_client_read_octets(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_read_octets", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_read_utc`

作用：读 MMS 8 字节 UTC 叶子

```java
// 作用：读 MMS 8 字节 UTC 叶子
// C: int iec_client_read_utc(IecClient *client, const char *domain, const char *item, uint8_t utc[8]);
down(linker, "iec_client_read_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_client_write_utc`

作用：写 MMS 8 字节 UTC 叶子

```java
// 作用：写 MMS 8 字节 UTC 叶子
// C: int iec_client_write_utc(IecClient *client, const char *domain, const char *item, const uint8_t utc[8]);
down(linker, "iec_client_write_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

调用：`invokeExact` 传入 `MemoryAddress` 句柄；出参 `int*` 先 `MemorySegment.allocateNative(4, scope)`。

#### `iec_sv_decode_n` / `iec_sv_set_noasdu`

```java
// 作用：解开收到的报告报文，取出报告标识、可选字段和成员数据
down(linker, "iec_sv_decode_n", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
down(linker, "iec_sv_set_noasdu", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_report_parse` / `iec_client_parse_report`

作用：`iec_report_parse` — 解开收到的报告报文，取出报告标识、可选字段和成员数据
作用：`iec_client_parse_report` — 读一条已收到的报告，并按可选字段拆开

```java
// 作用：解开收到的报告报文，取出报告标识、可选字段和成员数据
down(linker, "iec_report_parse", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
down(linker, "iec_report_inclusion", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
down(linker, "iec_report_reason", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
down(linker, "iec_client_parse_report", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_client_select`

作用：普通选择：读选择对象引用；空引用表示选不上

```java
// 作用：普通选择：读选择对象引用；空引用表示选不上
down(linker, "iec_client_select", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_client_select_with_value`

作用：带值选择：把控制值写进选择结构

```java
// 作用：带值选择：把控制值写进选择结构
down(linker, "iec_client_select_with_value", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_client_operate`

作用：执行控制：写操作结构并改过程状态

```java
// 作用：执行控制：写操作结构并改过程状态
down(linker, "iec_client_operate", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_client_control_cancel`

作用：取消控制：解除当前选择

```java
// 作用：取消控制：解除当前选择
down(linker, "iec_client_control_cancel", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_client_time_operate`

作用：定时执行：改成操作结构再写执行时刻，到点才改状态

```java
// 作用：定时执行：改成操作结构再写执行时刻，到点才改状态
down(linker, "iec_client_time_operate", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, int.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_sv_set_gmid`

作用：Ed2.1 起写入 ASDU 的 gmIdentity；空指针去掉该字段

```java
// 作用：Ed2.1 起写入 ASDU 的 gmIdentity；空指针去掉该字段
// C: int iec_sv_set_gmid(IecModel *model, int index, const uint8_t gm_id[8]);
down(linker, "iec_sv_set_gmid", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_sv_gmid`

作用：读出当前 SvCB 的 gmIdentity

```java
// 作用：读出当前 SvCB 的 gmIdentity
// C: int iec_sv_gmid(const IecModel *model, int index, uint8_t gm_id[8]);
down(linker, "iec_sv_gmid", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_sv_capture` / `iec_sv_set_qinq` / `iec_client_write_control_cmd`

```java
// 作用：把当前数据集打进采样队列；noASDU>1 时先多次 capture 再 publish
down(linker, "iec_sv_set_opt", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
down(linker, "iec_sv_capture", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
down(linker, "iec_sv_set_qinq", MethodType.methodType(int.class, MemoryAddress.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_SHORT));
down(linker, "iec_client_write_control_cmd", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_data_def_text`

作用：GetDataDefinition 嵌套文本，如 struct{stVal:bool}

```java
// 作用：GetDataDefinition 嵌套文本，如 struct{stVal:bool}
down(linker, "iec_client_data_def_text", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_sg_set_bitstr` / `iec_sg_get_bitstr`

作用：把位串定值写入当前编辑组

```java
// C: int iec_sg_set_bitstr(IecModel *model, const char *ref, uint32_t bits, int bit_len);
down(linker, "iec_sg_set_bitstr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
down(linker, "iec_sg_get_bitstr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
down(linker, "iec_sg_set_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
down(linker, "iec_sg_get_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_sg_set_uint128` / `iec_sg_get_uint128`

作用：把 INT128U 定值写入当前编辑组

```java
// C: int iec_sg_set_uint128(IecModel *model, const char *ref, const uint8_t be[16]);
down(linker, "iec_sg_set_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
down(linker, "iec_sg_get_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_set_int128` / `iec_sg_get_int128`

作用：把 INT128 定值写入当前编辑组

```java
// C: int iec_sg_set_int128(IecModel *model, const char *ref, const uint8_t be[16]);
down(linker, "iec_sg_set_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
down(linker, "iec_sg_get_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_set_octet` / `iec_sg_get_octet`

作用：把八位组定值写入当前编辑组

```java
// C: int iec_sg_set_octet(IecModel *model, const char *ref, const uint8_t *data, size_t n);
down(linker, "iec_sg_set_octet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
down(linker, "iec_sg_get_octet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_sg_set_utc` / `iec_sg_get_utc`

作用：把 Timestamp/EntryTime 定值写入当前编辑组

```java
// C: int iec_sg_set_utc(IecModel *model, const char *ref, const uint8_t utc[8]);
down(linker, "iec_sg_set_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
down(linker, "iec_sg_get_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_set_utf8` / `iec_sg_get_utf8`

作用：把 Unicode 定值写入当前编辑组

```java
// C: int iec_sg_set_utf8(IecModel *model, const char *ref, const char *text);
down(linker, "iec_sg_set_utf8", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
down(linker, "iec_sg_get_utf8", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_sg_set_double` / `iec_sg_get_double`

作用：把 FLOAT64 定值写入当前编辑组

```java
// C: int iec_sg_set_double(IecModel *model, const char *ref, double value);
down(linker, "iec_sg_set_double", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, double.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_DOUBLE));
down(linker, "iec_sg_get_double", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_set_uint64` / `iec_sg_get_uint64`

作用：把 INT64U 定值写入当前编辑组

```java
// C: int iec_sg_set_uint64(IecModel *model, const char *ref, uint64_t value);
down(linker, "iec_sg_set_uint64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
down(linker, "iec_sg_get_uint64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_set_int64` / `iec_sg_get_int64`

作用：把 INT64 定值写入当前编辑组

```java
// C: int iec_sg_set_int64(IecModel *model, const char *ref, int64_t value);
down(linker, "iec_sg_set_int64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
down(linker, "iec_sg_get_int64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_set_int` / `iec_sg_get_int` / `iec_sg_set_float` / `iec_sg_get_float` / `iec_sg_set_vis` / `iec_sg_get_vis`

```java
// 作用：把整数定值写入当前编辑组。iec_sg_get_vis / iec_sg_get_utf8 缓冲不够返回 IEC_ERR_ARG，不截断。
down(linker, "iec_sg_set_int", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_node_substitute_int` / `iec_node_substitute_float` / `iec_node_substitute_vis`

```java
// 作用：用整数取代叶子
down(linker, "iec_node_substitute_float", MethodType.methodType(int.class, MemoryAddress.class, int.class, float.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_FLOAT, CLinker.C_SHORT));
```

## 其余公开接口

#### `iec_time_accuracy`

作用：iec_time_accuracy

```java
// C: int iec_time_accuracy(const uint8_t utc[8]);
down(linker, "iec_time_accuracy", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_time_not_sync`

作用：iec_time_not_sync

```java
// C: int iec_time_not_sync(const uint8_t utc[8]);
down(linker, "iec_time_not_sync", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_load_file_ied`

作用：iec_model_load_file_ied

```java
// C: int iec_model_load_file_ied(IecModel *model, const char *path, const char *ied, const char *ap);
down(linker, "iec_model_load_file_ied", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_load_memory_ied`

作用：iec_model_load_memory_ied

```java
// C: int iec_model_load_memory_ied(IecModel *model, const char *xml, size_t len, const char *ied, const char *ap);
down(linker, "iec_model_load_memory_ied", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_scl_ied_names`

作用：iec_scl_ied_names

```java
// C: int iec_scl_ied_names(const char *xml, size_t len, char *buf, size_t cap);
down(linker, "iec_scl_ied_names", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_scl_ap_names`

作用：iec_scl_ap_names

```java
// C: int iec_scl_ap_names(const char *xml, size_t len, const char *ied, char *buf, size_t cap);
down(linker, "iec_scl_ap_names", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_scl_ied_names_file`

作用：iec_scl_ied_names_file

```java
// C: int iec_scl_ied_names_file(const char *path, char *buf, size_t cap);
down(linker, "iec_scl_ied_names_file", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_scl_ap_names_file`

作用：iec_scl_ap_names_file

```java
// C: int iec_scl_ap_names_file(const char *path, const char *ied, char *buf, size_t cap);
down(linker, "iec_scl_ap_names_file", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_server_dir`

作用：iec_model_server_dir

```java
// C: int iec_model_server_dir(const IecModel *model, char *buf, size_t cap);
down(linker, "iec_model_server_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_ln_dir`

作用：iec_model_ln_dir

```java
// C: int iec_model_ln_dir(const IecModel *model, const char *domain, char *buf, size_t cap);
down(linker, "iec_model_ln_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_ln_objects`

作用：iec_model_ln_objects

```java
// C: int iec_model_ln_objects(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
down(linker, "iec_model_ln_objects", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_dataset_dir`

作用：iec_model_dataset_dir

```java
// C: int iec_model_dataset_dir(const IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
down(linker, "iec_model_dataset_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_data_dir`

作用：iec_model_data_dir

```java
// C: int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
down(linker, "iec_model_data_dir", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_data_def`

作用：iec_model_data_def

```java
// C: int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap);
down(linker, "iec_model_data_def", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_data_def_text`

作用：iec_model_data_def_text

```java
// C: int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap);
down(linker, "iec_model_data_def_text", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_data_read`

作用：iec_model_data_read

```java
// C: int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_model_data_read", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_model_data_write`

作用：iec_model_data_write

```java
// C: int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
down(linker, "iec_model_data_write", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_all_cb`

作用：iec_model_all_cb

```java
// C: int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap);
down(linker, "iec_model_all_cb", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_all_cb_values`

作用：iec_model_all_cb_values

```java
// C: int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_model_all_cb_values", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_model_set_status`

作用：iec_model_set_status

```java
// C: int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical);
down(linker, "iec_model_set_status", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_model_ds_ref`

作用：iec_model_ds_ref

```java
// C: int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf, size_t cap);
down(linker, "iec_model_ds_ref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_ds_element`

作用：iec_model_ds_element

```java
// C: int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member, int *index);
down(linker, "iec_model_ds_element", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_ip`

作用：iec_model_ip

```java
// C: int iec_model_ip(const IecModel *model, char *dst, size_t cap);
down(linker, "iec_model_ip", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_ip_subnet`

作用：iec_model_ip_subnet

```java
// C: int iec_model_ip_subnet(const IecModel *model, char *dst, size_t cap);
down(linker, "iec_model_ip_subnet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_ip_gateway`

作用：iec_model_ip_gateway

```java
// C: int iec_model_ip_gateway(const IecModel *model, char *dst, size_t cap);
down(linker, "iec_model_ip_gateway", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_ipv6`

作用：iec_model_ipv6

```java
// C: int iec_model_ipv6(const IecModel *model, char *dst, size_t cap);
down(linker, "iec_model_ipv6", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_ipv6_subnet`

作用：iec_model_ipv6_subnet

```java
// C: int iec_model_ipv6_subnet(const IecModel *model, char *dst, size_t cap);
down(linker, "iec_model_ipv6_subnet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_ipv6_gateway`

作用：iec_model_ipv6_gateway

```java
// C: int iec_model_ipv6_gateway(const IecModel *model, char *dst, size_t cap);
down(linker, "iec_model_ipv6_gateway", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_mms_port`

作用：iec_model_mms_port

```java
// C: uint16_t iec_model_mms_port(const IecModel *model);
down(linker, "iec_model_mms_port", MethodType.methodType(short.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_SHORT, CLinker.C_POINTER));
```

#### `iec_model_server_timeout`

作用：iec_model_server_timeout

```java
// C: uint32_t iec_model_server_timeout(const IecModel *model);
down(linker, "iec_model_server_timeout", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_auth`

作用：iec_model_auth

```java
// C: int iec_model_auth(const IecModel *model);
down(linker, "iec_model_auth", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_services`

作用：iec_model_services

```java
// C: uint32_t iec_model_services(const IecModel *model);
down(linker, "iec_model_services", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_set_to_ro`

作用：iec_model_set_to_ro

```java
// C: int iec_model_set_to_ro(const IecModel *model);
down(linker, "iec_model_set_to_ro", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_assoc_max`

作用：iec_model_assoc_max

```java
// C: uint32_t iec_model_assoc_max(const IecModel *model);
down(linker, "iec_model_assoc_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_conf_ds_max`

作用：iec_model_conf_ds_max

```java
// C: uint32_t iec_model_conf_ds_max(const IecModel *model);
down(linker, "iec_model_conf_ds_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_conf_ds_attr`

作用：iec_model_conf_ds_attr

```java
// C: uint32_t iec_model_conf_ds_attr(const IecModel *model);
down(linker, "iec_model_conf_ds_attr", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_dyn_ds_max`

作用：iec_model_dyn_ds_max

```java
// C: uint32_t iec_model_dyn_ds_max(const IecModel *model);
down(linker, "iec_model_dyn_ds_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_dyn_ds_attr`

作用：iec_model_dyn_ds_attr

```java
// C: uint32_t iec_model_dyn_ds_attr(const IecModel *model);
down(linker, "iec_model_dyn_ds_attr", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_conf_ds_modify`

作用：iec_model_conf_ds_modify

```java
// C: int iec_model_conf_ds_modify(const IecModel *model);
down(linker, "iec_model_conf_ds_modify", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_rpt_max`

作用：iec_model_rpt_max

```java
// C: uint32_t iec_model_rpt_max(const IecModel *model);
down(linker, "iec_model_rpt_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_rpt_max_buf`

作用：iec_model_rpt_max_buf

```java
// C: uint32_t iec_model_rpt_max_buf(const IecModel *model);
down(linker, "iec_model_rpt_max_buf", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_rpt_buf_conf`

作用：iec_model_rpt_buf_conf

```java
// C: int iec_model_rpt_buf_conf(const IecModel *model);
down(linker, "iec_model_rpt_buf_conf", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sv_delivery_conf`

作用：iec_model_sv_delivery_conf

```java
// C: int iec_model_sv_delivery_conf(const IecModel *model);
down(linker, "iec_model_sv_delivery_conf", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sg_conf_resv`

作用：iec_model_sg_conf_resv

```java
// C: int iec_model_sg_conf_resv(const IecModel *model);
down(linker, "iec_model_sg_conf_resv", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_comm_ipv6`

作用：iec_model_comm_ipv6

```java
// C: int iec_model_comm_ipv6(const IecModel *model);
down(linker, "iec_model_comm_ipv6", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_file_ftp`

作用：iec_model_file_ftp

```java
// C: int iec_model_file_ftp(const IecModel *model);
down(linker, "iec_model_file_ftp", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_file_ftps`

作用：iec_model_file_ftps

```java
// C: int iec_model_file_ftps(const IecModel *model);
down(linker, "iec_model_file_ftps", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_client_services`

作用：iec_model_client_services

```java
// C: uint32_t iec_model_client_services(const IecModel *model);
down(linker, "iec_model_client_services", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_client_max_attr`

作用：iec_model_client_max_attr

```java
// C: uint32_t iec_model_client_max_attr(const IecModel *model);
down(linker, "iec_model_client_max_attr", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_client_max_reports`

作用：iec_model_client_max_reports

```java
// C: uint32_t iec_model_client_max_reports(const IecModel *model);
down(linker, "iec_model_client_max_reports", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_client_max_goose`

作用：iec_model_client_max_goose

```java
// C: uint32_t iec_model_client_max_goose(const IecModel *model);
down(linker, "iec_model_client_max_goose", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_client_max_smv`

作用：iec_model_client_max_smv

```java
// C: uint32_t iec_model_client_max_smv(const IecModel *model);
down(linker, "iec_model_client_max_smv", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sub_goose_max`

作用：iec_model_sub_goose_max

```java
// C: uint32_t iec_model_sub_goose_max(const IecModel *model);
down(linker, "iec_model_sub_goose_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sub_sv_max`

作用：iec_model_sub_sv_max

```java
// C: uint32_t iec_model_sub_sv_max(const IecModel *model);
down(linker, "iec_model_sub_sv_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sigref_max`

作用：iec_model_sigref_max

```java
// C: uint32_t iec_model_sigref_max(const IecModel *model);
down(linker, "iec_model_sigref_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_red_prot`

作用：iec_model_red_prot

```java
// C: uint32_t iec_model_red_prot(const IecModel *model);
down(linker, "iec_model_red_prot", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_time_sync`

作用：iec_model_time_sync

```java
// C: uint32_t iec_model_time_sync(const IecModel *model);
down(linker, "iec_model_time_sync", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_goose_kda`

作用：iec_model_goose_kda

```java
// C: int iec_model_goose_kda(const IecModel *model);
down(linker, "iec_model_goose_kda", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sv_kda`

作用：iec_model_sv_kda

```java
// C: int iec_model_sv_kda(const IecModel *model);
down(linker, "iec_model_sv_kda", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_log_max`

作用：iec_model_log_max

```java
// C: uint32_t iec_model_log_max(const IecModel *model);
down(linker, "iec_model_log_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_goose_max`

作用：iec_model_goose_max

```java
// C: uint32_t iec_model_goose_max(const IecModel *model);
down(linker, "iec_model_goose_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sv_max`

作用：iec_model_sv_max

```java
// C: uint32_t iec_model_sv_max(const IecModel *model);
down(linker, "iec_model_sv_max", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_name_length`

作用：iec_model_name_length

```java
// C: uint16_t iec_model_name_length(const IecModel *model);
down(linker, "iec_model_name_length", MethodType.methodType(short.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_SHORT, CLinker.C_POINTER));
```

#### `iec_model_conf_ln_fix_prefix`

作用：iec_model_conf_ln_fix_prefix

```java
// C: int iec_model_conf_ln_fix_prefix(const IecModel *model);
down(linker, "iec_model_conf_ln_fix_prefix", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_conf_ln_fix_inst`

作用：iec_model_conf_ln_fix_inst

```java
// C: int iec_model_conf_ln_fix_inst(const IecModel *model);
down(linker, "iec_model_conf_ln_fix_inst", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sv_samples_per_sec`

作用：iec_model_sv_samples_per_sec

```java
// C: int iec_model_sv_samples_per_sec(const IecModel *model);
down(linker, "iec_model_sv_samples_per_sec", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sv_pdc_timestamp`

作用：iec_model_sv_pdc_timestamp

```java
// C: int iec_model_sv_pdc_timestamp(const IecModel *model);
down(linker, "iec_model_sv_pdc_timestamp", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sv_synch_src_id`

作用：iec_model_sv_synch_src_id

```java
// C: int iec_model_sv_synch_src_id(const IecModel *model);
down(linker, "iec_model_sv_synch_src_id", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sv_rate_count`

作用：iec_model_sv_rate_count

```java
// C: int iec_model_sv_rate_count(const IecModel *model);
down(linker, "iec_model_sv_rate_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_sv_rate_at`

作用：iec_model_sv_rate_at

```java
// C: int iec_model_sv_rate_at(const IecModel *model, int index, uint32_t *rate, int *kind);
down(linker, "iec_model_sv_rate_at", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_cb_setting`

作用：iec_model_cb_setting

```java
// C: int iec_model_cb_setting(const IecModel *model, int kind);
down(linker, "iec_model_cb_setting", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_model_physconn`

作用：iec_model_physconn

```java
// C: int iec_model_physconn(const IecModel *model, char *type, size_t tcap, char *plug, size_t pcap, char *cable, size_t ccap, char *port, size_t ocap);
down(linker, "iec_model_physconn", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_report_clients`

作用：iec_report_clients

```java
// C: int iec_report_clients(const IecModel *model, int index, char *buf, size_t cap);
down(linker, "iec_report_clients", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_goose_ied_names`

作用：iec_goose_ied_names

```java
// C: int iec_goose_ied_names(const IecModel *model, int index, char *buf, size_t cap);
down(linker, "iec_goose_ied_names", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_sv_ied_names`

作用：iec_sv_ied_names

```java
// C: int iec_sv_ied_names(const IecModel *model, int index, char *buf, size_t cap);
down(linker, "iec_sv_ied_names", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_sv_sub_count`

作用：iec_sv_sub_count

```java
// C: int iec_sv_sub_count(const IecModel *model, int index);
down(linker, "iec_sv_sub_count", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_sv_sub_at`

作用：iec_sv_sub_at

```java
// C: int iec_sv_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
down(linker, "iec_sv_sub_at", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_edition`

作用：iec_model_edition

```java
// C: int iec_model_edition(const IecModel *model);
down(linker, "iec_model_edition", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_model_edition_name`

作用：iec_model_edition_name

```java
// C: const char *iec_model_edition_name(const IecModel *model);
down(linker, "iec_model_edition_name", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_set_edition`

作用：iec_model_set_edition

```java
// C: int iec_model_set_edition(IecModel *model, int edition);
down(linker, "iec_model_set_edition", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_model_edition_has`

作用：iec_model_edition_has

```java
// C: int iec_model_edition_has(const IecModel *model, int feat);
down(linker, "iec_model_edition_has", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_model_scl_ns_version`

作用：iec_model_scl_ns_version

```java
// C: const char *iec_model_scl_ns_version(const IecModel *model);
down(linker, "iec_model_scl_ns_version", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_scl_ns_revision`

作用：iec_model_scl_ns_revision

```java
// C: const char *iec_model_scl_ns_revision(const IecModel *model);
down(linker, "iec_model_scl_ns_revision", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_scl_ns_release`

作用：iec_model_scl_ns_release

```java
// C: const char *iec_model_scl_ns_release(const IecModel *model);
down(linker, "iec_model_scl_ns_release", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_scl_release`

作用：iec_model_scl_release

```java
// C: const char *iec_model_scl_release(const IecModel *model);
down(linker, "iec_model_scl_release", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_header_id`

作用：iec_model_header_id

```java
// C: const char *iec_model_header_id(const IecModel *model);
down(linker, "iec_model_header_id", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_set_int64`

作用：iec_node_set_int64

```java
// C: int iec_node_set_int64(IecNode *node, int64_t value);
down(linker, "iec_node_set_int64", MethodType.methodType(int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_node_get_int64`

作用：iec_node_get_int64

```java
// C: int iec_node_get_int64(const IecNode *node, int64_t *value);
down(linker, "iec_node_get_int64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_set_uint`

作用：iec_node_set_uint

```java
// C: int iec_node_set_uint(IecNode *node, uint32_t value);
down(linker, "iec_node_set_uint", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_node_get_uint`

作用：iec_node_get_uint

```java
// C: int iec_node_get_uint(const IecNode *node, uint32_t *value);
down(linker, "iec_node_get_uint", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_set_uint64`

作用：iec_node_set_uint64

```java
// C: int iec_node_set_uint64(IecNode *node, uint64_t value);
down(linker, "iec_node_set_uint64", MethodType.methodType(int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_node_get_uint64`

作用：iec_node_get_uint64

```java
// C: int iec_node_get_uint64(const IecNode *node, uint64_t *value);
down(linker, "iec_node_get_uint64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_set_double`

作用：iec_node_set_double

```java
// C: int iec_node_set_double(IecNode *node, double value);
down(linker, "iec_node_set_double", MethodType.methodType(int.class, MemoryAddress.class, double.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_DOUBLE));
```

#### `iec_node_get_double`

作用：iec_node_get_double

```java
// C: int iec_node_get_double(const IecNode *node, double *value);
down(linker, "iec_node_get_double", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_set_utf8`

作用：iec_node_set_utf8

```java
// C: int iec_node_set_utf8(IecNode *node, const char *text);
down(linker, "iec_node_set_utf8", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_get_utf8`

作用：iec_node_get_utf8

```java
// C: int iec_node_get_utf8(const IecNode *node, char *dst, size_t cap);
down(linker, "iec_node_get_utf8", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_node_set_btime`

作用：iec_node_set_btime

```java
// C: int iec_node_set_btime(IecNode *node, const uint8_t btime[6]);
down(linker, "iec_node_set_btime", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_get_btime`

作用：iec_node_get_btime

```java
// C: int iec_node_get_btime(const IecNode *node, uint8_t btime[6]);
down(linker, "iec_node_get_btime", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_substitute_float`

作用：iec_node_substitute_float

```java
// C: int iec_node_substitute_float(IecNode *node, int enabled, float value, uint16_t quality);
down(linker, "iec_node_substitute_float", MethodType.methodType(int.class, MemoryAddress.class, int.class, float.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_FLOAT, CLinker.C_SHORT));
```

#### `iec_node_substitute_vis`

作用：iec_node_substitute_vis

```java
// C: int iec_node_substitute_vis(IecNode *node, int enabled, const char *text, uint16_t quality);
down(linker, "iec_node_substitute_vis", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_SHORT));
```

#### `iec_node_substitute_uint`

作用：iec_node_substitute_uint

```java
// C: int iec_node_substitute_uint(IecNode *node, int enabled, uint32_t value, uint16_t quality);
down(linker, "iec_node_substitute_uint", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_SHORT));
```

#### `iec_node_sub_on`

作用：iec_node_sub_on

```java
// C: int iec_node_sub_on(const IecNode *node);
down(linker, "iec_node_sub_on", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_node_sub_quality`

作用：iec_node_sub_quality

```java
// C: int iec_node_sub_quality(const IecNode *node, uint16_t *quality);
down(linker, "iec_node_sub_quality", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_node_saddr`

作用：iec_node_saddr

```java
// C: const char *iec_node_saddr(const IecNode *node);
down(linker, "iec_node_saddr", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_sim_active`

作用：iec_model_sim_active

```java
// C: int iec_model_sim_active(const IecModel *model);
down(linker, "iec_model_sim_active", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_watch_refresh`

作用：iec_watch_refresh

```java
// C: void iec_watch_refresh(IecModel *model);
down(linker, "iec_watch_refresh", MethodType.methodType(void.class, MemoryAddress.class), FunctionDescriptor.ofVoid(CLinker.C_POINTER));
```

#### `iec_control_select_value`

作用：iec_control_select_value

```java
// C: int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
down(linker, "iec_control_select_value", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_control_count`

作用：iec_control_count

```java
// C: int iec_control_count(const IecModel *model);
down(linker, "iec_control_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_control_ref`

作用：iec_control_ref

```java
// C: int iec_control_ref(const IecModel *model, int index, char *ref, size_t cap);
down(linker, "iec_control_ref", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_control_selected`

作用：iec_control_selected

```java
// C: int iec_control_selected(const IecModel *model, const char *ref, int *selected, uint32_t *owner);
down(linker, "iec_control_selected", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_control_remain_ms`

作用：iec_control_remain_ms

```java
// C: int iec_control_remain_ms(const IecModel *model, const char *ref);
down(linker, "iec_control_remain_ms", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_control_timed`

作用：iec_control_timed

```java
// C: int iec_control_timed(const IecModel *model, const char *ref, int *pending);
down(linker, "iec_control_timed", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_control_oper_tm`

作用：iec_control_oper_tm

```java
// C: int iec_control_oper_tm(const IecModel *model, const char *ref, uint8_t oper_tm[8]);
down(linker, "iec_control_oper_tm", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_control_timed_remain_s`

作用：iec_control_timed_remain_s

```java
// C: int iec_control_timed_remain_s(const IecModel *model, const char *ref);
down(linker, "iec_control_timed_remain_s", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_control_model`

作用：iec_control_model

```java
// C: int iec_control_model(const IecModel *model, const char *ref, int *ctl_model);
down(linker, "iec_control_model", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_ld_mod`

作用：iec_model_ld_mod

```java
// C: int iec_model_ld_mod(const IecModel *model, const char *domain);
down(linker, "iec_model_ld_mod", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_ld_health`

作用：iec_model_ld_health

```java
// C: int iec_model_ld_health(const IecModel *model, const char *domain);
down(linker, "iec_model_ld_health", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_set_float`

作用：iec_sg_set_float

```java
// C: int iec_sg_set_float(IecModel *model, const char *ref, float value);
down(linker, "iec_sg_set_float", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, float.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_FLOAT));
```

#### `iec_sg_set_vis`

作用：iec_sg_set_vis

```java
// C: int iec_sg_set_vis(IecModel *model, const char *ref, const char *text);
down(linker, "iec_sg_set_vis", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_set_uint`

作用：iec_sg_set_uint

```java
// C: int iec_sg_set_uint(IecModel *model, const char *ref, uint32_t value);
down(linker, "iec_sg_set_uint", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_sg_set_bitstr_bytes`

作用：iec_sg_set_bitstr_bytes

```java
// C: int iec_sg_set_bitstr_bytes(IecModel *model, const char *ref, const uint8_t *bytes, int bit_len);
down(linker, "iec_sg_set_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_sg_get_int`

作用：iec_sg_get_int

```java
// C: int iec_sg_get_int(const IecModel *model, const char *ref, int32_t *value);
down(linker, "iec_sg_get_int", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_get_float`

作用：iec_sg_get_float

```java
// C: int iec_sg_get_float(const IecModel *model, const char *ref, float *value);
down(linker, "iec_sg_get_float", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_get_vis`

作用：iec_sg_get_vis

```java
// C: int iec_sg_get_vis(const IecModel *model, const char *ref, char *dst, size_t cap);
down(linker, "iec_sg_get_vis", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_sg_get_uint`

作用：iec_sg_get_uint

```java
// C: int iec_sg_get_uint(const IecModel *model, const char *ref, uint32_t *value);
down(linker, "iec_sg_get_uint", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_get_int64`

作用：iec_sg_get_int64

```java
// C: int iec_sg_get_int64(const IecModel *model, const char *ref, int64_t *value);
down(linker, "iec_sg_get_int64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_get_uint64`

作用：iec_sg_get_uint64

```java
// C: int iec_sg_get_uint64(const IecModel *model, const char *ref, uint64_t *value);
down(linker, "iec_sg_get_uint64", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_get_double`

作用：iec_sg_get_double

```java
// C: int iec_sg_get_double(const IecModel *model, const char *ref, double *value);
down(linker, "iec_sg_get_double", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_get_utf8`

作用：iec_sg_get_utf8

```java
// C: int iec_sg_get_utf8(const IecModel *model, const char *ref, char *dst, size_t cap);
down(linker, "iec_sg_get_utf8", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_sg_get_utc`

作用：iec_sg_get_utc

```java
// C: int iec_sg_get_utc(const IecModel *model, const char *ref, uint8_t utc[8]);
down(linker, "iec_sg_get_utc", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_get_octet`

作用：iec_sg_get_octet

```java
// C: int iec_sg_get_octet(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, size_t *out_n);
down(linker, "iec_sg_get_octet", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_sg_get_int128`

作用：iec_sg_get_int128

```java
// C: int iec_sg_get_int128(const IecModel *model, const char *ref, uint8_t be[16]);
down(linker, "iec_sg_get_int128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_get_uint128`

作用：iec_sg_get_uint128

```java
// C: int iec_sg_get_uint128(const IecModel *model, const char *ref, uint8_t be[16]);
down(linker, "iec_sg_get_uint128", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_get_bitstr`

作用：iec_sg_get_bitstr

```java
// C: int iec_sg_get_bitstr(const IecModel *model, const char *ref, uint32_t *bits, int *bit_len);
down(linker, "iec_sg_get_bitstr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sg_get_bitstr_bytes`

作用：iec_sg_get_bitstr_bytes

```java
// C: int iec_sg_get_bitstr_bytes(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, int *bit_len);
down(linker, "iec_sg_get_bitstr_bytes", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_report_client_count`

作用：iec_report_client_count

```java
// C: int iec_report_client_count(const IecModel *model, int index);
down(linker, "iec_report_client_count", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_report_client_at`

作用：iec_report_client_at

```java
// C: int iec_report_client_at(const IecModel *model, int index, int i, char *buf, size_t cap);
down(linker, "iec_report_client_at", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_report_set_resv_excl`

作用：iec_report_set_resv_excl

```java
// C: int iec_report_set_resv_excl(IecModel *model, int index, int exclusive);
down(linker, "iec_report_set_resv_excl", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_report_buf_cap`

作用：iec_report_buf_cap

```java
// C: int iec_report_buf_cap(const IecModel *model, int index);
down(linker, "iec_report_buf_cap", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_report_inclusion`

作用：iec_report_inclusion

```java
// C: int iec_report_inclusion(const uint8_t *pdu, size_t len, uint8_t *bits, size_t cap, int *nbits);
down(linker, "iec_report_inclusion", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_report_reason`

作用：iec_report_reason

```java
// C: int iec_report_reason(const uint8_t *pdu, size_t len, uint8_t *reason, size_t cap, int *nmem);
down(linker, "iec_report_reason", MethodType.methodType(int.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_report_reasm`

作用：把分段报告拼进调用方缓冲

```java
down(linker, "iec_report_reasm", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_goose_element`

作用：iec_goose_element

```java
// C: int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member, int *index);
down(linker, "iec_goose_element", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_goose_sub_count`

作用：iec_goose_sub_count

```java
// C: int iec_goose_sub_count(const IecModel *model, int index);
down(linker, "iec_goose_sub_count", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_goose_sub_at`

作用：iec_goose_sub_at

```java
// C: int iec_goose_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
down(linker, "iec_goose_sub_at", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_sv_ref`

作用：iec_sv_ref

```java
// C: int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap);
down(linker, "iec_sv_ref", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_sv_element`

作用：iec_sv_element

```java
// C: int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index);
down(linker, "iec_sv_element", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_sv_set_noasdu`

作用：iec_sv_set_noasdu

```java
// C: int iec_sv_set_noasdu(IecModel *model, int index, int n);
down(linker, "iec_sv_set_noasdu", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_sv_set_opt`

作用：iec_sv_set_opt

```java
// C: int iec_sv_set_opt(IecModel *model, int index, uint32_t opt);
down(linker, "iec_sv_set_opt", MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_sv_set_qinq`

作用：iec_sv_set_qinq

```java
// C: int iec_sv_set_qinq(IecModel *model, int index, uint16_t outer);
down(linker, "iec_sv_set_qinq", MethodType.methodType(int.class, MemoryAddress.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_SHORT));
```

#### `iec_goose_set_qinq`

作用：iec_goose_set_qinq

```java
// C: int iec_goose_set_qinq(IecModel *model, int index, uint16_t outer);
down(linker, "iec_goose_set_qinq", MethodType.methodType(int.class, MemoryAddress.class, int.class, short.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_SHORT));
```

#### `iec_sv_qinq`

作用：iec_sv_qinq

```java
// C: int iec_sv_qinq(const IecModel *model, int index, uint16_t *outer);
down(linker, "iec_sv_qinq", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_goose_qinq`

作用：iec_goose_qinq

```java
// C: int iec_goose_qinq(const IecModel *model, int index, uint16_t *outer);
down(linker, "iec_goose_qinq", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_goose_fixed`

作用：iec_goose_fixed

```java
// C: int iec_goose_fixed(const IecModel *model, int index);
down(linker, "iec_goose_fixed", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_sv_fixed`

作用：iec_sv_fixed

```java
// C: int iec_sv_fixed(const IecModel *model, int index);
down(linker, "iec_sv_fixed", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_log_vars`

作用：iec_log_vars

```java
// C: int iec_log_vars(const IecModel *model, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_log_vars", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_log_after`

作用：iec_log_after

```java
// C: int iec_log_after(const IecModel *model, const char *name, const uint8_t *entry, size_t n, char *buf, size_t cap);
down(linker, "iec_log_after", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_log_by_time`

作用：iec_log_by_time

```java
// C: int iec_log_by_time(const IecModel *model, const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap);
down(linker, "iec_log_by_time", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_log_names`

作用：iec_log_names

```java
// C: int iec_log_names(const IecModel *model, char *buf, size_t cap);
down(linker, "iec_log_names", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_file_count`

作用：iec_file_count

```java
// C: int iec_file_count(const IecModel *model);
down(linker, "iec_file_count", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_file_name`

作用：iec_file_name

```java
// C: int iec_file_name(const IecModel *model, int index, char *name, size_t cap);
down(linker, "iec_file_name", MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_file_attr`

作用：iec_file_attr

```java
// C: int iec_file_attr(const IecModel *model, const char *name, uint32_t *size, uint32_t *mtime);
down(linker, "iec_file_attr", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_file_obtain`

作用：iec_file_obtain

```java
// C: int iec_file_obtain(IecModel *model, const char *source, const char *dest);
down(linker, "iec_file_obtain", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_model_set_file_chunk`

作用：设置 FileRead 一块上限；0 恢复 4096。

```java
// C: int iec_model_set_file_chunk(IecModel *model, size_t n);
down(linker, "iec_model_set_file_chunk", MethodType.methodType(int.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_model_file_chunk`

作用：当前 FileRead 块长。空模型返回 4096。

```java
// C: size_t iec_model_file_chunk(const IecModel *model);
down(linker, "iec_model_file_chunk", MethodType.methodType(long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_model_set_obtain_queue`

作用：ObtainFile 忙时是否排队。缺省关闭，忙时仍回 DENIED。

```java
// C: int iec_model_set_obtain_queue(IecModel *model, int on);
down(linker, "iec_model_set_obtain_queue", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_model_obtain_queue`

作用：ObtainFile 排队是否打开。

```java
// C: int iec_model_obtain_queue(const IecModel *model);
down(linker, "iec_model_obtain_queue", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_server_abort`

作用：iec_server_abort

```java
// C: int iec_server_abort(IecServer *server, uint32_t conn_id);
down(linker, "iec_server_abort", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_set_edition`

作用：iec_client_set_edition

```java
// C: int iec_client_set_edition(IecClient *client, int edition);
down(linker, "iec_client_set_edition", MethodType.methodType(int.class, MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_client_edition`

作用：iec_client_edition

```java
// C: int iec_client_edition(const IecClient *client);
down(linker, "iec_client_edition", MethodType.methodType(int.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
```

#### `iec_client_edition_name`

作用：iec_client_edition_name

```java
// C: const char *iec_client_edition_name(const IecClient *client);
down(linker, "iec_client_edition_name", MethodType.methodType(MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_read_alt`

作用：iec_client_read_alt

```java
// C: int iec_client_read_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_read_alt", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_client_write_alt`

作用：iec_client_write_alt

```java
// C: int iec_client_write_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, const uint8_t *val, size_t n);
down(linker, "iec_client_write_alt", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, MemoryAddress.class, long.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
```

#### `iec_client_parse_report`

作用：iec_client_parse_report

```java
// C: int iec_client_parse_report(IecClient *client, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len);
down(linker, "iec_client_parse_report", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_client_write_control_cmd`

作用：iec_client_write_control_cmd

```java
// C: int iec_client_write_control_cmd(IecClient *client, const char *domain, const char *item, const IecCtlCmd *cmd);
down(linker, "iec_client_write_control_cmd", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_client_log_vars`

作用：iec_client_log_vars

```java
// C: int iec_client_log_vars(IecClient *client, const char *journal, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_log_vars", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
```

#### `iec_edition_ns`

作用：iec_edition_ns

```java
// C: const char *iec_edition_ns(int edition);
down(linker, "iec_edition_ns", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_edition_from_scl`

作用：iec_edition_from_scl

```java
// C: int iec_edition_from_scl(const char *version, const char *revision, const char *release);
down(linker, "iec_edition_from_scl", MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
```

#### `iec_edition_allows`

作用：iec_edition_allows

```java
// C: int iec_edition_allows(int edition, int need);
down(linker, "iec_edition_allows", MethodType.methodType(int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_edition_has`

作用：iec_edition_has

```java
// C: int iec_edition_has(int edition, int feat);
down(linker, "iec_edition_has", MethodType.methodType(int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_edition_feat_name`

作用：iec_edition_feat_name

```java
// C: const char *iec_edition_feat_name(int feat);
down(linker, "iec_edition_feat_name", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_edition_features`

作用：iec_edition_features

```java
// C: const char *iec_edition_features(int edition);
down(linker, "iec_edition_features", MethodType.methodType(MemoryAddress.class, int.class), FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
```

#### `iec_edition_latest`

作用：iec_edition_latest

```java
// C: int iec_edition_latest(void);
down(linker, "iec_edition_latest", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
```

#### `iec_edition_count`

作用：iec_edition_count

```java
// C: int iec_edition_count(void);
down(linker, "iec_edition_count", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
```

#### `iec_edition_at`

作用：iec_edition_at

```java
// C: int iec_edition_at(int index);
down(linker, "iec_edition_at", MethodType.methodType(int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_INT));
```

#### `iec_edition_names`

作用：iec_edition_names

```java
// C: const char *iec_edition_names(void);
down(linker, "iec_edition_names", MethodType.methodType(MemoryAddress.class), FunctionDescriptor.of(CLinker.C_POINTER));
```

#### `iec_edition_backward_ok`

作用：iec_edition_backward_ok

```java
// C: int iec_edition_backward_ok(void);
down(linker, "iec_edition_backward_ok", MethodType.methodType(int.class), FunctionDescriptor.of(CLinker.C_INT));
```

#### `iec_edition_mms_superset`

作用：iec_edition_mms_superset

```java
// C: int iec_edition_mms_superset(int newer, int older);
down(linker, "iec_edition_mms_superset", MethodType.methodType(int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_edition_wire_compat`

作用：iec_edition_wire_compat

```java
// C: int iec_edition_wire_compat(int a, int b);
down(linker, "iec_edition_wire_compat", MethodType.methodType(int.class, int.class, int.class), FunctionDescriptor.of(CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
```

#### `iec_eth_apdu_qinq`

作用：iec_eth_apdu_qinq

```java
// C: size_t iec_eth_apdu_qinq(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan, uint8_t prio, uint16_t vlan_id, uint16_t vlan_outer, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);
down(linker, "iec_eth_apdu_qinq", MethodType.methodType(long.class, MemoryAddress.class, long.class, MemoryAddress.class, MemoryAddress.class, int.class, byte.class, short.class, short.class, short.class, short.class, MemoryAddress.class, long.class, int.class), FunctionDescriptor.of(CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_CHAR, CLinker.C_SHORT, CLinker.C_SHORT, CLinker.C_SHORT, CLinker.C_SHORT, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_INT));
```

