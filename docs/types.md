# 类型：错误码、枚举、结构体、回调

[语言 / Language](../README.md) · **中文** | [English](en/types.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

## 类型：错误码、枚举、结构体、回调

调用函数前先看本节。参数表里出现的 `IEC_*`、`Iec*Info`、`IecCtlCmd` 都在这里。

跳转：[错误码](#错误码) · [控制相关枚举](#控制相关枚举) · [数据与报告枚举](#数据与报告枚举) · [目录与功能约束](#目录与功能约束) · [品质与 OptFlds](#品质与-optflds) · [不透明句柄](#不透明句柄) · [结构体](#结构体) · [回调](#回调)

### 错误码

所有返回 `int` 的接口：`IEC_OK` 成功，负数失败。把返回值交给 `iec_strerror` 得到短句。

| 宏 | 值 | 含义 |
|----|----|------|
| `IEC_OK` | 0 | 成功。 |
| `IEC_ERR` | -1 | 未分类失败。 |
| `IEC_ERR_ARG` | -2 | 参数为空、越界，或缓冲区不够。 |
| `IEC_ERR_NOMEM` | -3 | 内存不足。 |
| `IEC_ERR_PARSE` | -4 | SCL 或报文无法解析。 |
| `IEC_ERR_NOT_FOUND` | -5 | 找不到对象、节点、文件、日志。 |
| `IEC_ERR_TYPE` | -6 | 叶子种类与读写接口不符（例如对布尔节点调 set_int）。 |
| `IEC_ERR_STATE` | -7 | 当前状态不允许，例如未使能就编码报告、未选择就 SBO 执行。 |
| `IEC_ERR_TIMEOUT` | -8 | 收发超时。 |
| `IEC_ERR_IO` | -9 | 套接字或文件读写失败（含找不到 ICD 路径）。 |
| `IEC_ERR_REJECT` | -10 | 对端拒绝访问、Reject，或控制回调拒绝。 |

主站把 MMS ConfirmedError 和读写里的 DataAccessError 映射成上面的码：对象/文件/日志不存在 → `IEC_ERR_NOT_FOUND`；同名数据集或目标文件已存在、状态冲突 → `IEC_ERR_STATE`；资源不够 → `IEC_ERR_NOMEM`；请求体不合法 → `IEC_ERR_PARSE`；拒绝访问 → `IEC_ERR_REJECT`。

---

### 控制相关枚举

#### `ctlModel`（控制模型）

与 IEC 61850-7-2 取值一致。模型从 SCL 读入，控制服务按模型检查。取值只能是 0 到 4；SCL 初值或 SetDataValues 超出则失败。

| 名 | 值 | 含义 |
|----|----|------|
| `IEC_CTL_STATUS_ONLY` | 0 | 只读状态，不能遥控。 |
| `IEC_CTL_DIRECT_NORMAL` | 1 | 直接控制，普通安全。 |
| `IEC_CTL_SBO_NORMAL` | 2 | 先选择再执行，普通安全。 |
| `IEC_CTL_DIRECT_ENHANCED` | 3 | 直接控制，增强安全（真正执行后有 CommandTermination；TimeActivatedOperate 等到点再发）。 |
| `IEC_CTL_SBO_ENHANCED` | 4 | 先选择再执行，增强安全。 |

#### 控制服务种类

填入 `IecCtlCmd.service`。

| 名 | 值 | 含义 |
|----|----|------|
| `IEC_CTL_SELECT` | 1 | 选择（SBOw）。 |
| `IEC_CTL_OPERATE` | 2 | 执行（Oper）。 |
| `IEC_CTL_CANCEL` | 3 | 取消。 |

#### `origin.orCat`

填入 `IecCtlCmd.or_cat`。编号与 7-2 一致。

| 名 | 值 | 含义 |
|----|----|------|
| `IEC_ORCAT_NOT_SUPPORTED` | 0 | 不支持 |
| `IEC_ORCAT_BAY_CONTROL` | 1 | 间隔层控制 |
| `IEC_ORCAT_STATION_CONTROL` | 2 | 站控 |
| `IEC_ORCAT_REMOTE_CONTROL` | 3 | 远方控制 |
| `IEC_ORCAT_AUTOMATIC_BAY` | 4 | 间隔层自动 |
| `IEC_ORCAT_AUTOMATIC_STATION` | 5 | 站控自动 |
| `IEC_ORCAT_AUTOMATIC_REMOTE` | 6 | 远方自动 |
| `IEC_ORCAT_MAINTENANCE` | 7 | 检修 |
| `IEC_ORCAT_PROCESS` | 8 | 过程 |

#### `Oper.Check` 位

`IecCtlCmd.check_bits` 以及客户端 `write_control` 的 `check`。可按位或。

| 名 | 值 | 含义 |
|----|----|------|
| `IEC_CHK_SYNCHRO` | 1 | bit0，同期检查。 |
| `IEC_CHK_INTERLOCK` | 2 | bit1，联锁检查。 |

#### 附加原因 `AddCause`

控制失败时由回调或库写入 `add_cause`。编号与 7-2 一致，中间空过 25。

| 名 | 值 | 含义 |
|----|----|------|
| `IEC_CAUSE_NONE` | 0 | 无附加原因 |
| `IEC_CAUSE_NOT_SUPPORTED` | 1 | 不支持 |
| `IEC_CAUSE_BLOCKED_BY_SWITCHING` | 2 | 被切换设备挡住 |
| `IEC_CAUSE_SELECT_FAILED` | 3 | 选择失败 |
| `IEC_CAUSE_INVALID_POSITION` | 4 | 位置非法 |
| `IEC_CAUSE_POSITION_REACHED` | 5 | 已在目标位置 |
| `IEC_CAUSE_PARAMETER_CHANGE` | 6 | 参数在变 |
| `IEC_CAUSE_STEP_LIMIT` | 7 | 越步数限 |
| `IEC_CAUSE_BLOCKED_BY_MODE` | 8 | 被运行模式挡住 |
| `IEC_CAUSE_BLOCKED_BY_PROCESS` | 9 | 被过程挡住 |
| `IEC_CAUSE_BLOCKED_BY_INTERLOCKING` | 10 | 联锁挡住 |
| `IEC_CAUSE_BLOCKED_BY_SYNCHROCHECK` | 11 | 同期挡住 |
| `IEC_CAUSE_COMMAND_IN_EXECUTION` | 12 | 命令正在执行 |
| `IEC_CAUSE_BLOCKED_BY_HEALTH` | 13 | 被健康状态挡住 |
| `IEC_CAUSE_1_OF_N` | 14 | 1 of n 控制 |
| `IEC_CAUSE_ABORTION_BY_CANCEL` | 15 | 被取消中止 |
| `IEC_CAUSE_TIME_LIMIT_OVER` | 16 | 超时 |
| `IEC_CAUSE_ABORTION_BY_TRIP` | 17 | 被跳闸中止 |
| `IEC_CAUSE_OBJECT_NOT_SELECTED` | 18 | 对象未选择 |
| `IEC_CAUSE_OBJECT_ALREADY_SELECTED` | 19 | 已被选择 |
| `IEC_CAUSE_NO_ACCESS_AUTHORITY` | 20 | 无权限 |
| `IEC_CAUSE_ENDED_WITH_OVERSHOOT` | 21 | 超调结束 |
| `IEC_CAUSE_ABORTION_BY_DEVIATION` | 22 | 偏差中止 |
| `IEC_CAUSE_ABORTION_BY_COMM_LOSS` | 23 | 通信中断中止 |
| `IEC_CAUSE_BLOCKED_BY_COMMAND` | 24 | 被其它命令挡住 |
| `IEC_CAUSE_INCONSISTENT_PARAMETERS` | 26 | 参数不一致 |
| `IEC_CAUSE_LOCKED_BY_OTHER_CLIENT` | 27 | 被其它客户端锁住 |

---

### 数据与报告枚举

#### 叶子种类 `IEC_KIND_*`

`iec_node_kind` 的返回值；`iec_kind_name` 把它译成 `bool` 等短名。对应 MMS Data 编码。

| 名 | 值 | 短名 | 用哪个读写 |
|----|----|------|------------|
| `IEC_KIND_STRUCT` | 0 | struct | 不能当叶子 set/get |
| `IEC_KIND_BOOL` | 1 | bool | `*_bool` |
| `IEC_KIND_INT` | 2 | int | `*_int` |
| `IEC_KIND_UINT` | 3 | uint | 客户端 `*_uint`；节点侧按整数叶子 |
| `IEC_KIND_FLOAT` | 4 | float | `*_float` |
| `IEC_KIND_BITSTR` | 5 | bitstr | `*_bitstr`（品质、双点） |
| `IEC_KIND_VIS` | 6 | vis | `*_vis` |
| `IEC_KIND_UTC` | 7 | utc | 客户端 `*_utc`（Timestamp，MMS UtcTime） |
| `IEC_KIND_OCTET` | 8 | octet | 客户端 `*_octets` |
| `IEC_KIND_ARRAY` | 9 | array | 不能当叶子 set/get |
| `IEC_KIND_ENUM` | 10 | enum | `*_int` |
| `IEC_KIND_UTF8` | 11 | utf8 | `*_utf8` |
| `IEC_KIND_BTIME` | 12 | btime | `*_utc`（EntryTime，MMS BinaryTime） |

#### 报告触发 `IEC_TRG_*`

数据变化回调的 `reason`，以及 RCB `TrgOps`。数值是库内部位；编进报文时再换成 8-1 ReasonCode。可按位或。

| 名 | 值 | 含义 |
|----|----|------|
| `IEC_TRG_DCHG` | 0x40 | 数据变化 |
| `IEC_TRG_QCHG` | 0x20 | 品质变化 |
| `IEC_TRG_DUPD` | 0x10 | 数据更新 |
| `IEC_TRG_INTEGRITY` | 0x08 | 完整性周期 |
| `IEC_TRG_GI` | 0x04 | 总召唤 |

---

### 目录与功能约束

#### `GetLogicalNodeDirectory`：`IEC_LN_*`

`iec_client_ln_objects` 的 `acsi`。后面加新类只改这一组。

| 名 | 值 | 含义 | MMS 路径特征 |
|----|----|------|----------------|
| `IEC_LN_DATA` | 0 | 数据对象（含 FC=SV 取代、FC=SR 跟踪；不含报告/GOOSE/SVCB） | `LN$FC$DO` |
| `IEC_LN_DATASET` | 1 | 数据集 | |
| `IEC_LN_BRCB` | 2 | 缓冲报告控制块 | `LN$BR$` |
| `IEC_LN_URCB` | 3 | 非缓冲报告 | `LN$RP$` |
| `IEC_LN_LCB` | 4 | 日志控制块 | `LN$LG$` |
| `IEC_LN_LOG` | 5 | 日志 | |
| `IEC_LN_SGCB` | 6 | 定值组控制块 | |
| `IEC_LN_GOCB` | 7 | GOOSE 控制块 | `LN$GO$` |
| `IEC_LN_MSVCB` | 8 | 组播采样值 | `LN$MS$` |
| `IEC_LN_USVCB` | 9 | 单播采样值 | `LN$US$` |

#### MMS GetNameList：`IEC_NAME_*`

`iec_client_names_of` 的 `name_class`。编号与 ISO 9506 一致。

| 名 | 值 | 含义 |
|----|----|------|
| `IEC_NAME_VAR` | 0 | 命名变量 |
| `IEC_NAME_DATASET` | 2 | 命名变量表（数据集） |
| `IEC_NAME_LOG` | 8 | 日志 |
| `IEC_NAME_LD` | 9 | 逻辑设备域名 |

#### 服务器/文件目录：`IEC_DIR_*`

`iec_client_directory` 的 `kind`。与 GetNameList 对象类分开，便于以后扩展。

| 名 | 值 | 含义 |
|----|----|------|
| `IEC_DIR_LD` | 0 | 逻辑设备 |
| `IEC_DIR_LOG` | 1 | 日志名 |
| `IEC_DIR_FILE` | 2 | 进程内文件 |

#### 功能约束 `IEC_FC_*`

`iec_fc_name(fc)` 得到两字母名。MMS 路径是 `LN$FC$…`。

| 名 | 两字母 | 用途 |
|----|--------|------|
| `IEC_FC_ST` | ST | 状态 |
| `IEC_FC_MX` | MX | 测量 |
| `IEC_FC_CO` | CO | 控制 |
| `IEC_FC_SP` | SP | 整定（非分组） |
| `IEC_FC_SG` | SG | 定值组激活 |
| `IEC_FC_SE` | SE | 定值组编辑 |
| `IEC_FC_CF` | CF | 配置 |
| `IEC_FC_DC` | DC | 描述 |
| `IEC_FC_EX` | EX | 扩展定义 |
| `IEC_FC_SV` | SV | 替换 |
| `IEC_FC_BR` | BR | 缓冲报告 |
| `IEC_FC_RP` | RP | 非缓冲报告 |
| `IEC_FC_LG` | LG | 日志 |
| `IEC_FC_GO` | GO | GOOSE |
| `IEC_FC_MS` | MS | 组播采样值 |
| `IEC_FC_US` | US | 单播采样值 |
| `IEC_FC_SR` | SR | 服务跟踪 |
| `IEC_FC_OR` | OR | 起源 |
| `IEC_FC_BL` | BL | 闭锁 |
| `IEC_FC_XX` | XX | 扩展 |

从 0 起按上表顺序递增（`IEC_FC_ST = 0`，其后未写数值的枚举依次 +1）。

---

### 品质与 OptFlds

#### 品质 13 位 `IEC_Q_*`

与 IEC 61850-7-3 / 8-1 一致。bit0 是报文第一位。检修置 `IEC_Q_TEST`（bit11）。用 `iec_node_set_quality` / `set_qbit` / `get_bitstr`。

| 宏 | 值 | 含义 |
|----|----|------|
| `IEC_Q_VALIDITY_GOOD` | 0 | 有效 |
| `IEC_Q_VALIDITY_INVALID` | 1 | 无效 |
| `IEC_Q_VALIDITY_RESERVED` | 2 | 保留 |
| `IEC_Q_VALIDITY_QUESTIONABLE` | 3 | 可疑 |
| `IEC_Q_VALIDITY_MASK` | 3 | 有效性占 bit0–bit1 |
| `IEC_Q_OVERFLOW` | 1<<2 | 溢出 |
| `IEC_Q_OUT_OF_RANGE` | 1<<3 | 越限 |
| `IEC_Q_BAD_REFERENCE` | 1<<4 | 基准不好 |
| `IEC_Q_OSCILLATORY` | 1<<5 | 振荡 |
| `IEC_Q_FAILURE` | 1<<6 | 故障 |
| `IEC_Q_OLD_DATA` | 1<<7 | 旧数据 |
| `IEC_Q_INCONSISTENT` | 1<<8 | 不一致 |
| `IEC_Q_INACCURATE` | 1<<9 | 不准确 |
| `IEC_Q_SOURCE_SUBSTITUTED` | 1<<10 | 取代源 |
| `IEC_Q_TEST` | 1<<11 | 检修 / Test |
| `IEC_Q_OPERATOR_BLOCKED` | 1<<12 | 操作闭锁 |

#### 报告 OptFlds `IEC_RPT_*`

10 位位串，bit0 保留，顺序与报文一致。写入 RCB 的 OptFlds 时用 `write_bitstr(..., bits, 10)`。

| 宏 | 值 | 含义 |
|----|----|------|
| `IEC_RPT_SEQ` | 0x0002 | 顺序号 |
| `IEC_RPT_TIME` | 0x0004 | 条目时间（BinaryTime 6 字节） |
| `IEC_RPT_REASON` | 0x0008 | 包含原因 |
| `IEC_RPT_DATASET` | 0x0010 | 数据集名 |
| `IEC_RPT_DATAREF` | 0x0020 | 数据引用 |
| `IEC_RPT_BUFOVFL` | 0x0040 | 缓冲溢出 |
| `IEC_RPT_ENTRYID` | 0x0080 | EntryID，8 字节 |
| `IEC_RPT_CONFREV` | 0x0100 | 配置版本 |
| `IEC_RPT_SEGMENT` | 0x0200 | 分段；超过上限才按成员切开 |

#### GOOSE/SV 62351-6 算法 `IEC_SEC_*`

`iec_goose_set_sec` / `iec_sv_set_sec` 的 `alg`。`alg` 为 0 关闭。

| 名 | 值 | 含义 |
|----|----|------|
| `IEC_SEC_HMAC_SHA256_128` | 1 | HMAC-SHA256 截成 16 字节，密钥 32 字节。 |
| `IEC_SEC_HMAC_SHA256` | 2 | HMAC-SHA256 全长 32 字节，密钥 32 字节。 |
| `IEC_SEC_AES_GMAC_128` | 3 | AES-GMAC-128，密钥 16 字节。 |
| `IEC_SEC_AES_GCM_128` | 4 | AES-128-GCM：加密 APDU，标签作 MAC，密钥 16 字节。 |

---

### 不透明句柄

调用方不能读写内部字段。创建与销毁成对；`destroy(NULL)` 无效果。

| 类型 | 谁创建 | 谁销毁 | 含义 |
|------|--------|--------|------|
| `IecModel` | `iec_model_create` | `iec_model_destroy` | SCL 建成的数据树、报告缓冲、进程内日志和文件。 |
| `IecNode` | `iec_model_find` / `child` / `next` / `parent` | 不要单独释放 | 树上一个节点。模型销毁后全部失效。 |
| `IecServer` | `iec_server_create(model)` | `iec_server_destroy` | MMS 服务端。不拥有模型，先停服务端再销毁模型。 |
| `IecClient` | `iec_client_create` | `iec_client_destroy` | MMS 客户端。 |

---

### 结构体

C# / Go / Java 按相同字段顺序、相同宽度铺内存（cdecl，无额外对齐填充：这些结构体按声明顺序即可）。

#### UTC 8 字节

`iec_time_now`、`iec_time_from_unix`、控制 `T`、`oper_tm`、客户端 `*_utc` 共用：

| 字节 | 含义 |
|------|------|
| 0–3 | 秒，大端。本库用 **Unix 纪元**（不是 1984）。 |
| 4–6 | 24 位分数（微秒 × 2^24 / 10^6）。 |
| 7 | 品质。bit5（0x20）时钟未同步；低 5 位时间精度。本库缺省精度 0x0A。 |

#### `IecCtlCmd` — 一次控制命令

`bool` 和 `dbpos` 哪一个有效，由对应的 `*_valid` 决定（非 0 有效）。

| 字段 | 类型 | 说明 |
|------|------|------|
| `service` | `int` | `IEC_CTL_SELECT` / `OPERATE` / `CANCEL`。 |
| `test` | `int` | 非 0 测试，不改过程状态。 |
| `bool_valid` | `int` | 非 0 表示 ctlVal 是布尔。 |
| `bool_value` | `int` | 布尔控制值。 |
| `dbpos_valid` | `int` | 非 0 表示 ctlVal 是双点。 |
| `dbpos` | `int` | 双点：2 合，1 分。 |
| `ctl_num` | `uint8_t` | 控制序号 ctlNum。 |
| `or_cat` | `int` | `IEC_ORCAT_*`。 |
| `or_len` | `int` | `or_ident` 有效字节数。 |
| `or_ident` | `uint8_t[64]` | origin.orIdent。 |
| `t` | `uint8_t[8]` | 命令时间 T。 |
| `check_valid` | `int` | 非 0 表示带了 Check。 |
| `check_bits` | `uint32_t` | `IEC_CHK_*`。 |
| `oper_tm_valid` | `int` | 非 0 表示 TimeActivatedOperate。 |
| `oper_tm` | `uint8_t[8]` | 激活时刻。 |
| `client_id` | `uint32_t` | 区分选择对象的客户端。 |
| `ref` | `const char *` | 对象引用，形如 `domain/LN.DO`。 |

#### `IecCtlNote` — LastApplError / CommandTermination

`iec_parse_control_note` / `iec_client_parse_control_note` 写出。`item` 与对象引用同宽，最长 511。

| 字段 | 类型 | 说明 |
|------|------|------|
| `domain` | `char[256]` | MMS 域名 |
| `item` | `char[512]` | `LN$CO$DO$LastApplError` 或 `…$Oper` |
| `obj_ref` | `char[512]` | CntrlObj，形如 `domain/LN$CO$DO` |
| `last_appl` | `int` | 非 0 表示 LastApplError |
| `error` | `int` | LastApplError.Error |
| `or_cat` | `int` | origin.orCat |
| `or_ident` | `uint8_t[64]` | origin.orIdent |
| `or_len` | `int` | orIdent 有效字节数 |
| `ctl_num` | `uint8_t` | ctlNum |
| `add_cause` | `int` | AddCause |

#### `IecRcbInfo` — GetBRCBValues / GetURCBValues

`item` 为 `LN$BR$名` 或 `LN$RP$名`。

| 字段 | 类型 | 说明 |
|------|------|------|
| `rpt_id` | `char[IEC_OBJREF_MAX]` | RptID。缺省由域名拼出，缓冲按对象引用长度 |
| `datset` | `char[IEC_OBJREF_MAX]` | DatSet，形如 `domain/LN$名` |
| `enabled` | `int` | RptEna |
| `buffered` | `int` | 非 0 表示 BRCB |
| `conf_rev` | `uint32_t` | ConfRev |
| `buf_tm` | `uint32_t` | BufTm，毫秒 |
| `intg_pd` | `uint32_t` | IntgPd，毫秒 |
| `optflds` | `uint32_t` | OptFlds 位串，见 `IEC_RPT_*` |
| `trgops` | `uint32_t` | TrgOps 位串，见 `IEC_TRG_*` |
| `owner` | `uint8_t[64]` | Owner 八位组，8-1 最长 64。IPv4 为 4 字节，IPv6 为 16 字节 |
| `owner_n` | `uint8_t` | Owner 有效长度 |

#### `IecRptPdu` — 解开的 8-1 信息报告

`iec_report_parse` / `iec_client_parse_report` 写出。Ed2 OptFlds.segmentation 时带 SubSeqNum / MoreSegmentsFollow。

| 字段 | 类型 | 说明 |
|------|------|------|
| `rpt_id` | `char[512]` | RptID |
| `datset` | `char[512]` | DatSet，OptFlds 未带则为空串 |
| `optflds` | `uint16_t` | OptFlds，见 `IEC_RPT_*` |
| `sq_num` | `uint16_t` | SeqNum |
| `conf_rev` | `uint32_t` | ConfRev |
| `sub_sq` | `uint16_t` | SubSeqNum，未分段为 0 |
| `more_seg` | `int` | MoreSegmentsFollow |

#### `IecGoCbInfo` — GetGoCBValues

`item` 为 `LN$GO$名`。含 DstAddress（PHYCOMADDR）。

| 字段 | 类型 | 说明 |
|------|------|------|
| `go_id` | `char[IEC_VISID_MAX]` | GoID |
| `datset` | `char[IEC_OBJREF_MAX]` | DatSet |
| `enabled` | `int` | GoEna |
| `nds_com` | `int` | NdsCom |
| `conf_rev` | `uint32_t` | ConfRev |
| `min_ms` | `uint32_t` | MinTime |
| `max_ms` | `uint32_t` | MaxTime |
| `mac` | `uint8_t[6]` | 目的 MAC |
| `prio` | `uint8_t` | VLAN 优先级 |
| `vlan` | `uint16_t` | VLAN，0 表示不带 |
| `appid` | `uint16_t` | APPID |
| `go_cb_ref` | `char[IEC_OBJREF_MAX]` | 控制块引用 `domain/LN$GO$name` |
| `fixed_offs` | `int` | 第 2.1 版起：GOOSE 整数是否定长编码 |

#### `IecSvCbInfo` — GetMSVCBValues / GetUSVCBValues

`item` 为 `LN$MS$名` 或 `LN$US$名`。含 DstAddress。

| 字段 | 类型 | 说明 |
|------|------|------|
| `sv_id` | `char[IEC_VISID_MAX]` | MsvID / UsvID |
| `datset` | `char[IEC_OBJREF_MAX]` | DatSet |
| `enabled` | `int` | SvEna |
| `conf_rev` | `uint32_t` | ConfRev |
| `smp_rate` | `uint32_t` | SmpRate，与 SCL smpRate 同一字段 |
| `mac` | `uint8_t[6]` | 目的 MAC |
| `prio` | `uint8_t` | VLAN 优先级 |
| `vlan` | `uint16_t` | VLAN |
| `appid` | `uint16_t` | APPID |
| `fixed_offs` | `int` | 第 2.1 版起：采样值整数是否定长编码 |
| `sv_cb_ref` | `char[IEC_OBJREF_MAX]` | SvCBRef，Ed2 起；Ed1 为空串 |

#### `IecSgCbInfo` — GetSGCBValues

`item` 一般为 `LN$SP$SGCB`。组号从 1 起。

| 字段 | 类型 | 说明 |
|------|------|------|
| `num` | `uint32_t` | NumOfSG |
| `act` | `uint32_t` | ActSG |
| `edit` | `uint32_t` | EditSG |

#### `IecLcbInfo` — GetLCBValues

`item` 为 `LN$LG$名`。

| 字段 | 类型 | 说明 |
|------|------|------|
| `datset` | `char[IEC_OBJREF_MAX]` | DatSet |
| `log_ref` | `char[IEC_OBJREF_MAX]` | LogRef |
| `enabled` | `int` | LogEna |
| `trgops` | `uint32_t` | TrgOps |
| `intg_pd` | `uint32_t` | IntgPd |
| `buf_tm` | `uint32_t` | BufTm |
| `optflds` | `uint32_t` | 日志条目可选字段，8 位 |

---

### 回调

| 类型 | 原型 | 说明 |
|------|------|------|
| `IecCtlFn` | `int (*)(void *user, const IecCtlCmd *cmd, int *add_cause)` | 控制挂钩。`user` 是 `iec_control_set_handler` 传入的指针。返回 **非 0 拒绝**，并写 `*add_cause`（`IEC_CAUSE_*`）。 |
| `IecFrameFn` | `void (*)(void *user, const uint8_t *frame, size_t len)` | GOOSE/SV 发出一帧。`frame/len` 是完整以太网帧（含 MAC）。 |
| `IecDataFn` | `void (*)(void *user, IecNode *node, int reason)` | 数据变化。`reason` 为 `IEC_TRG_*` 组合。 |

回调在调用 `iec_node_set_*`、`iec_runtime_tick`、`iec_sv_publish` 等的**同一线程**里执行，不要在回调里做长时间阻塞。

---
