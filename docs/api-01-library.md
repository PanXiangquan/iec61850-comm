# 1. 库信息与时间

[语言 / Language](../README.md) · **中文** | [English](en/api-01-library.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-1">1. 库信息与时间</h3>

查库版本、通讯大版、错误短句、UTC 时间和本构建是否支持 TLS。连第 1 版装置从这里的 `iec_client_set_edition_name` 开始。

<a id="fn-iec_version"></a>
<details>
<summary><code>iec_version</code> — 读本库版本字符串（静态，不要 free）</summary>

读本库编译版本，例如给日志或 Identify 用。返回静态字符串，不要 free。

```c
const char *iec_version(void);
```

无参数。

**返回：** 静态版本串，不要 free。

</details>

<a id="fn-iec_edition_latest"></a>
<a id="fn-iec_edition_count"></a>
<a id="fn-iec_edition_at"></a>
<a id="fn-iec_edition_names"></a>
<a id="fn-iec_edition_backward_ok"></a>
<a id="fn-iec_edition_mms_superset"></a>
<a id="fn-iec_edition_wire_compat"></a>
<a id="fn-iec_model_set_edition_name"></a>
<a id="fn-iec_client_set_edition_name"></a>
<a id="fn-iec_client_edition_has"></a>
<a id="fn-iec_model_edition_has"></a>
<a id="fn-iec_model_ld_beh"></a>
<a id="fn-iec_model_ld_loc"></a>
<a id="fn-iec_model_ld_health"></a>
<a id="fn-iec_goose_set_fixed"></a>
<a id="fn-iec_comm_ready"></a>
<a id="fn-iec_edition_from_name"></a>
<a id="fn-iec_edition_name"></a>
<details>
<summary><code>iec_edition_*</code> — 通讯大版：短名、设档、问能力。连第 1 版装置必须 <code>iec_client_set_edition_name("Ed1")</code></summary>

同一套 C 函数，按通讯档改变编码和可选属性。短名：`Ed1`、`Ed2`、`Ed2.1`、`Ed2.2`（最新）、`compat`、`latest`。

**各大版不向下兼容。** 第 2.1 版起 GOOSE/采样值整数定长，第 2 版起有仿真位；用新档去解旧装置报文会失败。MMS 可选属性新档是超集：旧客户端读不到的当不存在即可。空模型、空客户端默认最新档 `Ed2.2`（`iec_edition_latest()`）。SCL 里写了 `version/revision/release` 时以 SCL 为准。对第 1 版装置必须调用 `iec_client_set_edition_name(client, "Ed1")`。

| 调这个 | 做什么 |
|--------|--------|
| `iec_edition_name` | 数值 → 短名 |
| `iec_edition_from_name` | 短名 → 数值；不认识返回 -1 |
| `iec_edition_latest` / `count` / `at` / `names` | 本库最新档、档数、按序号取档、短名列表 |
| `iec_edition_backward_ok` | 固定返回 0：不能靠最新档自动适配旧装置 |
| `iec_edition_wire_compat` | 两档报文能否互通（仅同档或 2.1↔2.2） |
| `iec_model_set_edition_name` | 空模型指定档；装 SCL 后仍跟 SCL |
| `iec_client_set_edition_name` | 主站指定对端档 |
| `iec_model_edition_has` / `iec_client_edition_has` | 当前模型或会话有没有某项能力 |
| `iec_model_ld_beh` / `ld_loc` / `ld_health` | 读逻辑设备运行模式、就地远方、健康 |
| `iec_goose_set_fixed` | 强制或关闭该 GOOSE 定长整数编码 |
| `iec_comm_ready` | 自检短名和能力表 |

| 短名 | 数值 | SCL 命名空间 |
|------|------|----------------|
| Ed1 | 1 | IEC 61850-6:2003 |
| Ed2 | 2 | IEC 61850-6:2007B |
| Ed2.1 | 21 | IEC 61850-6:2007B4 |
| Ed2.2 | 22 | IEC 61850-6:2007C5（AMD2；元素可带 uuid；通讯与 2.1 对齐，默认） |
| compat | 0 | 可选属性能读就读 |
| latest | 22 | 同 Ed2.2 |

```c
const char *iec_edition_name(int edition);
int iec_edition_from_name(const char *name); /* 接受 latest；不认识返回 -1 */
int iec_edition_latest(void); /* Ed2.2 */
int iec_edition_count(void); /* 4：Ed1、Ed2、Ed2.1、Ed2.2 */
int iec_edition_at(int index); /* 0=Ed1 … 3=Ed2.2，越界 -1 */
const char *iec_edition_names(void); /* Ed1,Ed2,Ed2.1,Ed2.2 */
int iec_edition_backward_ok(void); /* 固定 0，不能靠最新档连旧装置 */
int iec_edition_mms_superset(int newer, int older);
int iec_edition_wire_compat(int a, int b); /* 仅同档或 2.1↔2.2 */
int iec_model_set_edition_name(IecModel *model, const char *name);
int iec_client_set_edition_name(IecClient *client, const char *name);
int iec_client_edition_has(IecClient *client, int feat); /* compat 视为全开 */
int iec_model_ld_beh(const IecModel *model, const char *domain); /* IEC_BEH_* */
int iec_model_ld_loc(const IecModel *model, const char *domain);
int iec_model_ld_health(const IecModel *model, const char *domain); /* IEC_HEALTH_* */
int iec_model_edition_has(const IecModel *model, int feat);
int iec_goose_set_fixed(IecModel *model, int index, int enable);
int iec_comm_ready(void); /* 短名与能力表自检 */
```

Ed2 起 `IEC_FEAT_SERVICE_TRK`：SCL 里 FC=SR 的叶子（不写死 LTRK 类名）写入最近一次服务。CTS 有 `objRef`/`serviceType`/`errorCode`/`t`/`respAddCause`/`ctlNum`/`orIdent`/`orCat`/`Test`/`Check`/`ctlVal` 就填。定值组跟踪引用 `LN$SP$SGCB`。

Ed2 起 `IEC_FEAT_TEST_MODE`：LLN0.Beh 为 off/blocked 时拒绝选择和执行；test/test-blocked 只接受 Test=true；on 拒绝试验命令。Ed1 不挡。试验态编码品质时置 `q.test`。

就地 `Loc=1` 拒绝远方控制（`BLOCKED_BY_SWITCHING`）；`Health=Alarm` 拒绝控制（`BLOCKED_BY_HEALTH`）。各版 SCL 有叶子才生效。

Ed2 起 `IEC_FEAT_SV_SMPMOD`：SvCB/ASDU 带 SmpMod；Ed1 编码和 MMS 都不带。Ed2.1 起 `IEC_FEAT_SV_GMID`：ASDU 可选 gmIdentity，用 `iec_sv_set_gmid` 写入 8 字节时钟标识。第 1、2 版没有这项。

Ed2.1 起 `IEC_FEAT_GOOSE_FIXED`：GOOSE 的 TAL/stNum/sqNum/confRev/numDatSet 按 4 字节 INTEGER。`IEC_FEAT_SV_FIXED`：SV 的 noASDU/smpCnt 2 字节、confRev 4 字节、smpSynch/smpMod 1 字节、smpRate 2 字节。可用 `iec_goose_set_fixed` / `iec_sv_set_fixed` 强制或关闭。主站也可在停止发布时写 GOOSE 控制块的定长开关（第 2.1 版起才有这项；正在发布时不能改）。Identify 的 revision 会带短名（如 `1/Ed2.1`）。停止发布时可写最短/最长重传间隔、应用标识、目的地址；停止采样发布时可写采样率、采样标识、采样模式、一帧采样块数、可选字段、目的地址。这些组态改了会配置版本加一。时间品质用 `iec_time_set_quality`。读组播采样值控制块时，第 1 版没有采样模式仍成功。GetNameList、日志、文件、读写、GetVariableAccessAttributes 和数据集请求里出现未用到的顶层标签时失败。GetNameList 仍接受本库客户端的 `objectClass`、域名和 `continueAfter` 写法。读写仍接受本库客户端的变量表写法。读请求里变量表和变量表名不能同时出现；写请求必须恰好带一份 Data。Initiate 只接受 PDU 长度、未完成请求上限、嵌套层和 initRequestDetail。Status 可以空，或只带 1 字节 `extendedDerivation`。Cancel 请求后面不能剩半截。客户端翻页时 moreFollows 按 1 字节 BOOLEAN 读；名单和日志里长度不对则失败。文件目录里更长的 `lastModified` 不当翻页标志。读请求若带 `specificationWithResult`，内容必须是 1 字节 BOOLEAN。FileRead 应答的 moreFollows 同样必须 1 字节。MMS 写 MAC、EntryID、Octet6 必须刚好定长。QueryLogByTime 的起止必须是成对的 6 字节 BinaryTime，BinaryTime 后面不能再夹 TLV。MMS 对象名、文件名、日志名不能空。采样值 smpCnt 超过 16 位失败。ResvTms 秒数换成毫秒不能超过 32 位无符号。无符号 32 位 INTEGER 若编成 5 字节，首字节必须是 0，否则解析失败，不截断。报告 OptFlds 只能 9 或 10 位，TrgOps 必须 6 位。日志和采样值 OptFlds 必须 8 位。SqNum 与 SubSeqNum 超过 16 位失败。主站写控制时 ctlNum 只能是 0 到 255，Check 只能是同期和联锁两位。IecCtlCmd 的 orCat 只能 0 到 8，orIdent 最长 64，双点 ctlVal 只能 0 到 3。解开 LastApplError / CommandTermination 时 orCat 只能 0 到 8，Error 只能 0 到 3，AddCause 只能 0 到 27，ctlNum 超过 255 失败，对象引用不能空且须为 ISO 646。装置侧 Operate 的 Check 只能两位，双点 ctlVal 只能 0 到 3。SettingControl 的 resvTms 秒数换成毫秒不能超过 32 位。EnumVal 的 ord 必须落在 INT32 内。解开控制信息报告时对象名不能空，且须为 ISO 646。主站读日志时收下空注解和单字符注解。GetDataDefinition 解开类型描述后不能再剩半截。整数类型宽度只能是 8、16、24、32、64、128。Identify 的厂家、型号、版本都不能空。GetServerStatus 的 logical/physical 只能是 0 到 3。日志状态应答必须带条数。GetNameList 和数据目录里的名字不能空。数据集目录必须域名和成员名成对。文件 lastModified 必须是 GeneralizedTime。主站按类型读叶子时只认这一次 AccessResult，不从结构里抽第一个同类型成员。写成功时响应必须带 Write-Response 成功项。主站写位串时位值不能超出声明位数，OptFlds/TrgOps 保留位失败。FileClose 必须带句柄。FileOpen 应答必须带长度。moreFollows 没带时按 ISO 缺省还有后续。报告 RptID 不能空。AlternateAccess 的成员名不能空。数据集目录应答必须带 mmsDeletable。GetVariableAccessAttributes 和日志状态应答也必须带 1 字节 mmsDeletable。DeleteDataSet 应答必须带匹配数和删除数。GOOSE 的 DatSet/goID 不能空。GetServerStatus 的 physical、FileRead 的 fileData/moreFollows、日志状态的 mmsDeletable，以及数据目录的结构分量，都要穿过确认 PDU 和服务标签。CreateDataSet 至少要有一个成员。ObtainFile 拉文件时 FileOpen 应答必须带长度。initializeJournal 应答必须带删除条数。GOOSE apply 的 DatSet/goID 也不能空。CreateDataSet、FileClose、FileDelete、FileRename、ObtainFile 的成功应答必须是对应服务号的空响应。GOOSE alldata 也按 decode 核对必选字段。采样值必须带 noASDU 和 confRev。日志翻页用 JournalEntry 的 EntryID，不用 occurrenceTime。Identify 只接受三段可见字符串和可选语法表。Conclude 应答应为空。Cancel-Response 必须带回同一 invoke。客户端确认应答必须是 0xA1，且服务号和 invokeID 对上本次请求。ConfirmedError 必须带 invokeID，且只能出现一次。ConfirmedError 的 additionalCode、additionalDescription、serviceSpecific 各只能出现一次。Identify 的可选语法表里只能是非空可见字符串。文件名和日志名取出后同一层后面不能再夹别的 TLV。JournalEntry 的 additionalDetail 和 originatingApplication 各只能出现一次。GetVariableAccessAttributes 服务后面不能再夹别的项。按类型读叶子时确认响应必须带 invoke 和 Read 服务，成功结果必须是 MMS Data。FileRead 应答里除 invoke 外不能夹未知原语。读请求的 variableListName 后面不能再夹半截。GetNameList 和读日志也会把确认错误映成失败。信息报告必须是 Unconfirmed PDU 里的 InformationReport。LastApplError 结构在同一层后面不能再夹别的项。一份信息报告里只能有一条报告体。报告体后面不能再夹别的项。GetServerStatus 应答必须各带一次 logical 和 physical，可选 localDetail。FileOpen 应答只能有一份 frsmID 和一份 sizeOfFile。FileRead 的 fileData 和 moreFollows 各只能出现一次。initializeJournal 只能带一个删除条数。reportJournalStatus 只能带一个条数和一次 mmsDeletable。ConfirmedError 后面不能剩半截。GetNameList、数据集目录和文件目录的名字后面不能剩半截。mmsDeletable 只能出现一次。FileAttributes 的 size 和 lastModified 各只能出现一次。单变量读写应答只能有一条结果。read_n / write_n 的结果条数必须等于请求条数。Cancel-Error 必须带回同一 invoke。Reject 和 Cancel-Error 后面不能剩半截。GetNameList、日志和文件目录的 moreFollows 只能出现一次。数据目录找到结构分量后，同一层后面不能再夹别的项。DeleteDataSet 的 numberMatched 和 numberDeleted 各只能出现一次。GetNameList、数据集目录、文件目录、FileRead 和读日志的应答服务体只能带该服务规定的顶层标签。写数据集时写入的 Data 必须刚好是若干条 TLV，写结果条数必须等于写入条数。JournalEntry 必须带 occurrenceTime，以及 data 或 annotation。QueryLog 取 Journal 变量时先认 JournalEntry，再进 listOfVariables。每条 Journal-Variable 名字后面只能有一条 Data，且必须是 MMS Data 标签。Identify 的厂家、型号、版本和可选语法表各只能出现一次。FileAttributes 里不认识的标签失败。GetNameList 名单里只能是名字。文件目录和数据集目录的成员必须是 SEQUENCE。读应答服务体只能带访问结果列表。写应答服务体只能带写结果。DeleteDataSet、FileOpen、initializeJournal、reportJournalStatus 和 GetVariableAccessAttributes 的应答服务体也只能带该服务规定的顶层标签。日志状态和清空日志的名字只能是 domainSpecific 或 vmdSpecific 一种，不能两种一起出现。读日志名仍用本库客户端的 domainSpecific 写法。AARQ 口令只能出现一次，口令后面不能再夹别的 TLV。日志状态应答里除 invoke 和条数外不能夹未知原语。数据集目录的 mmsDeletable 只在服务顶层认，不把成员 vmdSpecific 名字当成删除标志。QueryLog 的 Journal-Variable 名字可以是 VisibleString 或 GraphicString。取日志注解时不把 Journal-Variable 里的 BOOLEAN 当注解。读写访问错误只在 Read/Write 服务体里认 DataAccessError。读应答和 GetDataDefinition 类型扫描里除 invoke 外不能夹未知原语。关联应答必须是会话 ACCEPT，且用户数据必须是 Initiate-Response。装置侧关联请求必须带 Initiate-Request。进程内 QueryLog 变量名可以是 VisibleString 或 GraphicString，名字后面必须是 MMS Data。关联之后主站和装置只收会话数据传送。已关联的连接再收到 CONNECT 会断开。CreateDataSet / DeleteDataSet 的名字可以是 VisibleString 或 GraphicString。关联之后对端 Abort 或 Refuse，主站断开。还没关联不能收数据传送；数据传送里抽不出完整 MMS 会断开。装置收到 Conclude 并回空应答后结束关联。还有未完成确认请求时 Conclude 被拒。主站核对 COTP 连接确认的长度。关联应答的 AARE result 必须是接受。关联请求必须带 AARQ。AARQ 和 AARE 的应用上下文必须是 MMS。Identify 应答服务号必须对上。关联之后数据传送必须是 fully-encoded-data，PDV 上下文 3，里面一条 MMS。对端发来 COTP 断开时主站关掉连接。关联会话用户数据必须是表示层 CP/CPA，里面必须有一份 fully-encoded-data。主站 Abort 之后必须收到 Abort Accept。GetNameList 的 vmdSpecific 必须为空。TPKT 保留字节必须是 0。AARQ 和 AARE 必须带 user-information。表示上下文必须同时有 ACSE 和 MMS。主站读日志状态时也收下旧服务号 66。关联 CP/CPA 必须是一条 PDV，里面一条 ACSE。关联表示上下文只能是 1 或 3。COTP 连接请求和确认必须是 class 0，且必须带被叫 TSEL；装置侧请求的被叫 TSEL 必须与本端一致，主站侧确认的被叫 TSEL 也必须与本端一致。会话 CONNECT/ACCEPT 必须带被叫 SSEL，且必须与本端选择子一致。AARQ 和 AARE 不能带未知字段。user-information 必须是 EXTERNAL，里面一条 Initiate。CP/CPA 必须是正常模式，上下文定义必须带 BER 传送语法，并且至少有 ACSE 和 MMS 两个上下文。会话 CONNECT/ACCEPT 必须带第 2 版版本号和用户需求。GOOSE apply 与 decode 同一套必选字段，同一字段只能出现一次。COTP 连接请求和确认必须同时带主叫和被叫 TSEL。会话 CONNECT/ACCEPT 必须同时带主叫和被叫 SSEL，并且必须带协议选项。表示上下文号不能重复。AARQ 和 AARE 的字段各只能出现一次。ObtainFile 拉文件时 FileOpen 应答里不能夹未知原语。COTP 连接请求和确认只能带 TPDU 长度和主叫/被叫 TSEL。CP/CPA 必须带主叫和被叫 PSEL，选择子值和协议版本各只能出现一次。会话 CONNECT/ACCEPT 不能带未知参数，且必须带 Connect/Accept Item。信息报告服务体必须是报告的变量表名加结果，或控制通知的变量表加结果。AARQ 必须带协议版本。AARE 必须带 result-source-diagnostic。EXTERNAL 的 direct-reference 只能出现一次。COTP 断开的 LI 必须刚好覆盖本 TPDU。Abort Accept 不能再带用户数据。Initiate 必须带嵌套层和 initRequestDetail，detail 里版本、CBB 和服务位串都必须带。表示上下文的传送语法只能是一条 BER。CPA 若带上下文结果表，每条必须接受，并且至少有两条。会话用户需求必须是 2 字节。CONNECT/ACCEPT 的连接项、用户需求、用户数据各只能出现一次。GOOSE/SV 的 9-2 头长度必须覆盖 APDU，Reserved1 只能是 0 或仿真位，Reserved2 必须是 0。COTP DT 的 class 0 序号必须是 0。Initiate 的 MMS 版本必须是 1。AARQ 协议版本必须含 version1。GOOSE 目的 MAC 必须是组播。会话 Abort 不能再带用户数据。GOOSE/SV 源 MAC 不能是组播。GOOSE 和 MSVCB 目的 MAC 必须是组播，USVCB 目的必须是单播。Initiate 的 PDU 长度和未完成请求上限不能是 0。会话版本必须是 1 字节。COTP 连接请求的目的引用必须是 0，源引用不能是 0。主站核对连接确认的目的引用。Initiate 嵌套层不能是 0。COTP 连接确认的目的引用和源引用都不能是 0。GOOSE 的 TAL、stNum、confRev 以及采样值 confRev 都不能是 0。MaxTime 不能是 0，改 MaxTime 时 TAL 写成它的两倍。GOOSE 的 numDatSetEntries 不能是 0。采样值 seqData 不能空。表示上下文号不能是 0。MinTime 不能是 0，也不能大于 MaxTime。MaxTime 也不能小于 MinTime。采样率不能是 0。装置在等 COTP 时只接受连接请求；会话或数据传送解不开则断开。读日志时间范围的 0xA1 后面不能剩半截。TPKT 长度至少要带一条 COTP 头。表示上下文抽象语法 OID 不能空。采样值 OptFlds 保留位不能置。正在发布时不能改 noASDU、可选字段、gmIdentity、QinQ 和定长开关。QinQ 外层 VLAN 不能超过 4095。RptID、GoID、svID 最长 129，且只能 ISO 646。报告和日志 TrgOps 的保留位失败。改 RptID、BufTm、IntgPd 会配置版本加一。正在发布时不能改 9-2LE 打包。装置侧收到 LI 对得上的 COTP 断开才按断开处理。多个报告实例的 RptID 必须不同。多个 GoCB 的 GoID、多个 SvCB 的 svID 也必须不同。缺省 PSEL 为 00000001。关联时 CP/CPA 的被叫 PSEL 必须与本端选择子一致。模型配置了 AP-title 或 AE-qualifier 时，AARQ 必须带上相同的被叫 AP-title 和 AE-qualifier。同一模型里 GOOSE 和采样值控制块的 APPID 必须互不相同。同一模型里 GOOSE 和采样值控制块的目的 MAC 也必须互不相同。改 QinQ 外层 VLAN 或 9-2LE 打包会配置版本加一。缓冲报告组态独占只能在停止使能时改，改了 ConfRev 加一。关掉独占时清预留。组态独占时主站不能改 RptEna，也不能改组态、总召唤、清空缓冲或写 EntryID。释放 ResvTms 或预留到期后 Owner 清空。缓冲报告使能期间不能写 PurgeBuf 或 EntryID。同一 GOOSE 或采样值控制块的 IEDName 不能重复。GOOSE 的 APPID 只能 0000–3FFF，采样值的 APPID 只能 4000–7FFF。SGCB 被别的客户端预留时，主站不能选编辑组、确认编辑、切激活组、写 SE 或改 ResvTms。URCB 停用后放开预留。BRCB 停用后若 ResvTms 或组态独占仍有效，预留保留。主站读写报告控制块时，到期的 ResvTms 会放开。MMS 关联断开后停该客户端使能的报告、放开 URCB 预留、解除选择、放开 USVCB 预留并清编辑组；BRCB 的 ResvTms 仍保留到到期。一份 Journal 最多 4096 条；满了丢掉最旧一条，已写出的 EntryID 不变。LCB 的 OldEntr/NewEntr 对上现存最旧和最新条目。没有 DatSet 或 LogRef 时不能 LogEna。进程内文件最多 256 份，单份最多 64MiB。模型里 Journal 最多 256 份。ObtainFile 拉下来的内容也不能超过 64MiB。FileOpen 句柄只属于打开它的关联；别的客户端不能读或关。同一时刻只处理一条 ObtainFile 拉取。DynDataSet 没写 max 或 maxAttributes 时，CreateDataSet 仍分别按 256 个数据集和 256 个成员封顶。对端文件确认解不开时，原 ObtainFile 回文件语法错并结束这次拉取。只有发起拉取的连接可以回确认。主站当文件服务端时，对端 FileOpen/Read/Close 解不开或文件不存在回 ConfirmedError。关联断开后清掉主站打开的文件句柄。主站等报告或 post_read 时，对端来拉文件也会先回 FileOpen/Read/Close。报告、GOOSE、采样值报文和 MMS 读控制块时，DatSet 写成 domain/LN$数据集名。报告 dataRef 和 Journal-Variable 名写成 domain/LN$FC$数据名。SCL 没写 rptID 时，缺省 RptID 写成 domain/LN$BR$name 或 domain/LN$RP$name。LastApplError 和 CommandTermination 的 CntrlObj 写成 domain/LN$CO$DO。普通选择成功时 SBO 也写出 domain/LN$CO$DO。MMS 读 LCB 时 LogRef 写成 domain/日志名；写入 domain/名时收成日志名。同一数据集的成员不能重复。SCL 关掉 none 且没有口令、只要求证书或强认证时，关联失败。同一模型里 GOOSE 和采样值的目的 MAC 必须互不相同；没写 Communication 时缺省 MAC 按控制块序号错开。

装 SCL 时读根元素 `version`/`revision`/`release`（如 `2007`/`B`/`4`）。`version` 须符合 `tSclVersion`；写出的 `revision` 须是单个大写字母，`release` 须为 1 到 255。`version="2007"` 时必须带 `revision`；2007B 可以不写 `release`。Header 里的 version 仍是文档版本。缺 schema 时仍用最新档。

</details>

<a id="fn-iec_comm_profiles"></a>
<details>
<summary><code>iec_comm_profiles</code> — 列出本库支持的 MMS 通讯方式（IPv4/IPv6/TLS 等）</summary>

列出本库实现的 8-1 通讯剖面。

```c
const char *iec_comm_profiles(void);
```

无参数。

**返回：** 静态说明文本。不要 free。

</details>

<a id="fn-iec_fc_name"></a>
<details>
<summary><code>iec_fc_name</code> — 把功能约束数值译成 ST、MX、CO 这类两字母</summary>

功能约束两字母名，如 ST。

```c
const char *iec_fc_name(int fc);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `fc` | 入 | `int` | 功能约束，见 IEC_FC_*。 |

**返回：** 两字母名如 ST；未知返回空串。不要 free。

</details>

<a id="fn-iec_kind_name"></a>
<details>
<summary><code>iec_kind_name</code> — 把数据种类数值译成 bool、int、float 等短名</summary>

数据种类短名，如 bool。

```c
const char *iec_kind_name(int kind);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `kind` | 入 | `int` | 数据种类，见 IEC_KIND_*。 |

**返回：** 短名如 bool；未知返回空串。不要 free。

</details>

<a id="fn-iec_strerror"></a>
<details>
<summary><code>iec_strerror</code> — 把返回的错误码译成中文短句</summary>

把 IEC_ERR_* 译成短句。

```c
const char *iec_strerror(int err);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `err` | 入 | `int` | 错误码 IEC_ERR_*。 |

**返回：** 错误短句。未知码也有可读文本。不要 free。

</details>

<a id="fn-iec_time_now"></a>
<details>
<summary><code>iec_time_now</code> — 把当前 UTC 写入 8 字节缓冲</summary>

把当前 UTC 写入 8 字节缓冲。

```c
void iec_time_now(uint8_t utc[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `utc` | 入/出 | `uint8_t [8]` | UTCTime：秒(4 大端)+分数(3)+品质(1)。秒为 Unix 纪元。 |

**返回：** 无。

</details>

<a id="fn-iec_time_from_unix"></a>
<details>
<summary><code>iec_time_from_unix</code> — 由 Unix 秒和微秒组装 8 字节 UTC</summary>

由 Unix 秒和微秒组装 8 字节 UTC。

```c
void iec_time_from_unix(uint32_t seconds, uint32_t usec, int not_sync, uint8_t utc[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `seconds` | 入 | `uint32_t` | Unix 秒。 |
| `usec` | 入 | `uint32_t` | 微秒 0–999999，编码进 UTC 的 24 位分数。 |
| `not_sync` | 入 | `int` | 非 0 时 UTC 品质位置时钟未同步位 0x20。 |
| `utc` | 入/出 | `uint8_t [8]` | UTCTime：秒(4 大端)+分数(3)+品质(1)。秒为 Unix 纪元。 |

**返回：** 无。

</details>

<a id="fn-iec_time_to_unix"></a>
<details>
<summary><code>iec_time_to_unix</code> — 从 8 字节 UTC 取出 Unix 秒</summary>

从 8 字节 UTC 取出 Unix 秒。

```c
uint32_t iec_time_to_unix(const uint8_t utc[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `utc` | 入 | `const uint8_t [8]` | UTCTime：秒(4 大端)+分数(3)+品质(1)。可空。 |

**返回：** Unix 秒；`utc` 为空时为 0。

</details>

<a id="fn-iec_mono_ms"></a>
<details>
<summary><code>iec_mono_ms</code> — 单调毫秒，用于超时和重传，会回绕</summary>

单调毫秒，用于超时和重传，会回绕。

```c
uint32_t iec_mono_ms(void);
```

无参数。

**返回：** 单调毫秒，会回绕。

</details>

<a id="fn-iec_tls_supported"></a>
<details>
<summary><code>iec_tls_supported</code> — 本构建是否能做 MMS TLS 客户端握手</summary>

本构建是否能做 MMS TLS 客户端握手。

```c
int iec_tls_supported(void);
```

无参数。

**返回：** 1 支持，0 本构建未打开 TLS。

</details>
