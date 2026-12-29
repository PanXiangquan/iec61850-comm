# 2. 模型

[语言 / Language](../README.md) · **中文** | [English](en/api-02-model.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-2">2. 模型</h3>

从 ICD/CID 建成数据树，按点号引用找节点，开仿真位。装置程序几乎都从 `iec_model_create` + `iec_model_load_file` 起。

<a id="fn-iec_model_create"></a>
<details>
<summary><code>iec_model_create</code> — 创建空模型，失败返回空</summary>

创建空模型，失败返回空。

```c
IecModel *iec_model_create(void);
```

无参数。

**返回：** 失败返回 NULL。

</details>

<a id="fn-iec_model_destroy"></a>
<details>
<summary><code>iec_model_destroy</code> — 释放模型以及它拥有的报告缓冲、日志和文件副本</summary>

释放模型以及它拥有的报告缓冲、日志和文件副本。

```c
void iec_model_destroy(IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |

**返回：** 无。

</details>

<a id="fn-iec_model_load_file"></a>
<details>
<summary><code>iec_model_load_file</code> — 从 SCL 文件装入模型</summary>

从 SCL 文件装入模型。只装第一个 IED 的第一个带 Server 或 ServerAt 的 AccessPoint；ServerAt 会装入所指向 AccessPoint 的 Server。Communication 里对不上这个 IED 和 AccessPoint 的 ConnectedAP 跳过。同一模型已经装过 SCL 时再装返回 `IEC_ERR_STATE`。装入失败时模型恢复为空，不留半棵树。LNodeType / DOType / DAType 缺失、DOI/SDI 对不上、ExtRef 名字超长或嵌套 SDI 写不进，返回 `IEC_ERR_PARSE`。同一类型 `id` 可以按 `iedType` 各写一份；装入时先对上当前 IED 的 `type`，没有再用不带 `iedType` 的缺省模板。`(id, iedType)` 重复则装入失败。`LN0` 不能带非空 `prefix`。DOI 下的嵌套 SDI（如 `mag.f`）会写入初值。DAI 的 Val 对不上种类（含 INT128）也失败。整数和无符号初值必须落在 bType 宽度内，INT8 写成 200 装入失败。INT128/INT128U 的十进制初值可以超过 64 位；浮点初值不能是 Inf/NaN，FLOAT32 超出范围装入失败。Timestamp 的 Val 可以是 16 位十六进制，也可以是 `YYYY-MM-DDThh:mm:ss` 的 UTC 文本。EntryTime 的 Val 同样接受 ISO 文本；十六进制按 6 字节 BinaryTime 换成内部 UTC。Private 必须带非空 `type`。PhysConn 的 P 文本不能空。Communication 里每个 GSE/SMV 必须带 `ldInst` 和 `cbName`。Enum 的 DA/BDA 必须带 type，Val 可以是整数或 EnumType 里的名字；缺 type、名字对不上或找不到对应 EnumType 则装入失败。DA/BDA 的 `dchg`、`qchg`、`dupd` 决定写值是否触发报告和日志；没写时叶子仍按数据变化或品质变化触发。非法布尔文本装入失败。`valKind="RO"` 的属性不能经 SetDataValues 写入；DAI 可以改写实例的 valKind。`valKind="Spec"` 装入后同样拒绝 SetDataValues。非法 valKind 装入失败。`valImport=true` 时忽略该属性的 SCL Val，初值保持缺省。LNodeType 的 `DO@transient` 写入实例；成功的 GetDataValues 之后，该对象的脉冲状态回到缺省。SCL 根、IED、逻辑设备、逻辑节点、DOI/SDI、控制块、Communication 和 DataTypeTemplates 下出现 schema 没有的子元素或属性装入失败；`Text`/`Private` 仍允许。`OptFields` 的 `segmentation`、`SmvOpts` 的 `sampleMode`/`dataRef`、SDO 的 `fc` 仍按本库读取。`Services` 及其子元素上 schema 没有的属性或子元素也装入失败。`Substation`、`Line`、`Process` 及其内部元素上 schema 没有的子元素或属性同样装入失败。`ctlModel` 初值只能是 0 到 4，`sboClass`/`cmdQual` 只能是 0 或 1，超时和脉冲时长不能为负。Unicode 的 Val 必须是合法 UTF-8；VisibleString 的 Val 只能是 ISO 646 可打印字符。SCL 正文必须是合法 UTF-8，且不能夹 0。`GOOSESecurity`/`SMVSecurity` 及其 `Subject`/`IssuerName` 上 schema 没有的子元素或属性也装入失败。`bType="SvOptFlds"` 和 `LogOptFlds` 按 8 位位串装入。Communication 的 GSE `MinTime`/`MaxTime` 按毫秒装入；2007 起可以不写 unit/multiplier。MinTime 大于 MaxTime、unit 不是 s、multiplier 不是 m 则装入失败。2003 仍要求 unit。`ReportControl indexed="false"` 时只能有一个实例，名字不加序号。`GSEControl type` 只能是 GOOSE；`fixedOffs` 写入定长编码。DA 和 SDO 必须带合法功能约束。`SettingControl resvTms` 在选择编辑组时按该秒数预留 SGCB。报告、GOOSE、采样值控制块必须带 `confRev`。嵌套 SDO 上的 `ctlModel` 也会登记成可控对象。DAI、SDI 和模板 DA/BDA 的 `sAddr` 装入实例。DAI 或 SDI 可以改写模板上的 sAddr。空 sAddr 装入失败。`BitString` 的 `count` 是位数，须为 1 到 8192，可以写成同级整数属性名；缺省、0 或超上限装入失败。2007 起 ExtRef 的 `iedName` 只能是 IED 名或 `@`，写成 `None` 装入失败。LDevice 必须带 inst，LN 必须带 lnClass 和 inst，同名逻辑节点装入失败。2007 起 lnClass 须为 4 个大写字母，或预定义的 `LLN0`；写成 `LLN1` 装入失败。`SampledValueControl` 必须带 `SmvOpts`。`SmvOpts` 决定采样值可选字段：2007 起没写 `sampleSynchronized` 仍带 smpSynch，写成 false 装入失败；`synchSourceId` 从 Ed2.1 起写入 gmIdentity；`security=true`、未知属性装入失败；弃用的 `timestamp=true` 仍当 refrTm。`LogControl reasonCode` 写入日志可选字段，没写时按 schema 缺省 true。`LogControl` 的 `ldInst`/`prefix`/`lnClass`/`lnInst` 把日志挂到目标逻辑节点；没写时用控制块自己的 LN。`ldInst` 或目标 LN 对不上装入失败。`rptID`、`appID`、`smvID` 须为 1 到 129 个可见 ASCII。`Inputs` 至少有一个 `ExtRef`。控制块 `IEDName` 的可选 `apRef`/`ldInst`/`prefix`/`lnClass`/`lnInst` 以及 `LogControl` 的同名可选属性，2007 起要守 schema 字符。MMS 请求或确认应答超过关联协商的 PDU 时失败，不截断。IED 必须带 name。AccessPoint 必须带 name。Server 必须带 Authentication。LNodeType / DOType / DAType / EnumType 的 id 不能重复。同名 LDevice、DO、DA、BDA 和控制块装入失败。报告控制块必须带 OptFields。TrgOps / OptFields 的非法布尔装入失败；写了 TrgOps 时 gi 缺省为 true，OptFields 的 bufOvfl 缺省为 true。ConnectedAP 装入 IP、IP-SUBNET、IP-GATEWAY 和 MMS 端口。GSE/SMV 的 VLAN-OUTER 写入 QinQ 外层 VLAN。每个 LDevice 必须恰好一个 LN0。GSEControl 必须带 appID，SampledValueControl 必须带 smvID、smpRate 和 nofASDU。confRev 须大于 0。带 Protocol 的 R-GOOSE/R-SV 装入失败。SmvOpts 的 sampleSynchronized 只能为 true。Services 里 GOOSE、SMVsc、ConfReportControl、ConfLogControl、ConfDataSet、DynDataSet 必须带 max；个数或数据集成员超过声明上限则装入或 CreateDataSet 失败。DA、BDA 和 SDO 的 `count` 可以是数字，也可以是同级整数属性名；数组长度取模板 Val，实例 DAI 可以改写。数组元素在模型树上的名字是十进制下标，不按属性名字符检查。名字对不上或属性不是整数则装入失败。DataTypeTemplates 里 DA/BDA 的 Val 作为初值；DAI 的 Val 可以覆盖。SG 初值会写入各组；Val 的 `sGroup` 只写指定组。LN 下的 `Log` 会建对应日志，同名 Log 装入失败。写了 Services 时 `nameLength`（缺省 32）限制 IED、AccessPoint、LDevice inst、LN、DO、DA、数据集、控制块和日志名，超长装入失败。没写 Services 时，2007 起仍按 schema：DO 最长 12，SDO/DA/BDA 最长 60，数据集、控制块和日志名最长 32，IED 和 LDevice 最长 64，prefix 最长 11，LN inst 为 1 到 12 位数字；Ed2.1 起 AccessPoint 最长 32。CreateDataSet 的数据集名同样守这些上限。2007 起名字还要守 schema 字符：DO 须大写字母开头且不能有下划线，SDO 和扩展 DA/BDA 须小写字母开头，预定义 DA 如 `T`/`Oper` 除外；IED、数据集、控制块和日志名须字母开头；IED 名不能是 `None`。字符不对装入失败。`ConfSigRef max` 限制 Inputs 里 ExtRef 条数，超过装入失败。DA/SDO 的 fc 必须是 SCL `tFCEnum`，写成 `BR` 装入失败。DOType 的 cdc 须为 1 到 5 个字母。预定义 CDC 还要带 7-3 必备 DA，例如 SPS 的 stVal/q/t、MV 的 mag 或 instMag 以及 q/t；缺了装入失败。`bType="PhyComAddr"` 且没写 type 时展开为 Addr、PRIORITY、VID、APPID。`SupSubscription` 的 maxGo/maxSv 限制 GOOSE/SMV 订阅条数。FCDA 的 fc 必须是 `tFCEnum`。2007 起 FCDA、ClientLN、ExtRef 的 IED/LD/LN 名也要守 schema 字符。FCDA 和 ExtRef 的 `doName` 须符合 `tFullDOName`，`daName` 须符合 `tFullAttributeName`；路径里的 `(ix)` 选数组元素。SCL 必须带 `Header` 且 `Header@id` 非空；`nameStructure` 只能是 `IEDName`。控制块 `IEDName`、Association、ConnectedAP 的 IED/AP 名也要守 schema 字符。`associationID` 只能是字母数字且不能重复。同一文件里 IED 名、同一 IED 下 AccessPoint 名不能重复。AccessPoint 下的 `GOOSESecurity`/`SMVSecurity` 按 schema 装入；本库不实现 62351-6 签名。`Header@id` 和 FileHandling 的 ftp/ftps 可经模型接口读出。同一 LN 的 DOI 名、同一 DOI/SDI 下的 SDI/DAI（name+ix）、同一 DAI 的 `sGroup`、同一 EnumType 的 `ord` 不能重复。2007 起 DOI 名守 `tDataName`，SDI/DAI 名守 `tAttributeNameEnum`。`ix` 写成非数字装入失败。Header 若带 `History` 必须有 `Hitem`，且 version+revision 不能重复。Communication 里 SubNetwork 名、同一子网的 ConnectedAP、同一 ConnectedAP 的 GSE/SMV 不能重复。DataTypeTemplates 里 LNodeType 至少有一个 DO，且同一类型的 DO 名不能重复；DOType 的 DA/SDO 名不能重复；DAType 至少有一个 BDA，BDA 名不能重复；EnumType 至少有一个 EnumVal。未用到的类型也检查。IED 的 `engRight` 只能是 `full`/`fix`/`dataflow`。AccessPoint 的 `router`/`clock`/`kdc` 必须是布尔。`ServerAt` 必须带 `apName`，且指向本 IED 的 AccessPoint。IED 至少有一个 AccessPoint。`KDC` 必须带 `iedName` 和 `apName`。同一 `Services` 里每个服务元素只能出现一次。`ConfDataSet`/`DynDataSet` 的 `maxAttributes` 若写出须大于 0。类型 `id` 须为 1 到 255 个非空白字符。`ClientServices` 的 `noIctBinding` 和 `TimeSyncProt` 布尔非法则装入失败。`ClientServices` 只能有 `TimeSyncProt` 和 `McSecurity`，各至多一次。`SettingGroups` 的 `SGEdit`/`ConfSG` 各至多一次。同一 IED 的 `Services` 只能有一个。AccessPoint 的 `Server`、`ServerAt`、`LN` 只能选一种。文件里每个 IED 都检查结构和名字，不只检查本次装入的那个。`Header`、`Communication`、`DataTypeTemplates` 各至多一次。`Server` 只能有一个 `Authentication`。`ConnectedAP` 的 `iedName`/`apName` 必须指向文件里的 IED 和 AccessPoint。IED 的 `originalSclVersion`/`originalSclRevision`/`originalSclRelease` 若写出须守 schema。装入时先读 SCL 版本再检查模板字符。`ReportControl` 的 `OptFields`/`RptEnabled`/`TrgOps`、`LogControl` 的 `TrgOps`、`SampledValueControl` 的 `SmvOpts`、子网 `BitRate`、`ConnectedAP`/`GSE`/`SMV` 的 `Address`、GSE 的 `MinTime`/`MaxTime` 各至多一次。装 SCL 后，只有带 `SettingControl` 的逻辑设备露出 `LLN0$SP$SGCB`；没写 SettingControl 的 SCL 不露出 SGCB。空模型仍按缺省 1 组露出 SGCB。装 SCL 时先按 LDevice 个数留下逻辑设备槽，控制块上的逻辑设备指针在后续逻辑设备装入后仍然有效。同一逻辑设备里日志名不能重复；不同逻辑设备可以都叫 `LLN0`。数据集名在同一 LN 内不能重复；不同 LN 可以同名。控制块 `datSet` 必须指向本 LN 的数据集。`DataSet` 至少有一个 `FCDA`。同一数据集里指向同一数据的 FCDA 不能重复。一个 LN 只能有一个 `Inputs`。同一 `RptEnabled` 的 `ClientLN` 不能重复。同一 GOOSE 或采样值控制块的 `IEDName` 不能重复。GSE 的 APPID 只能 0000–3FFF，SMV 的 APPID 只能 4000–7FFF。同一模型里 GOOSE 和采样值控制块的目的 MAC 不能重复。`Address` 至少有一个 `P`，同一 Address 的 `P@type` 不能重复。`P@type` 须为预定义名或扩展名；`MAC-Address` 须 17 位大写十六进制横杠分隔，`APPID` 须 4 位大写十六进制，`VLAN-ID` 须 3 位大写十六进制。OSI 选择子须大写十六进制且长度为偶数。IPv6 须 8 组小写十六进制。ConnectedAP 的 `redProt` 只能是 `none`/`hsr`/`prp`/`rstp`。`PhysConn@type` 须为 `Connection`/`RedConn` 或扩展名。写了 SMVSettings 时，列出 `SamplesPerSec` 必须同时 `samplesPerSec=true`；控制块 `synchSourceId=true` 必须同时 `synchSrcId=true`。`ConfLNs` 的 `fixPrefix`/`fixLnInst` 和 SMVSettings 的 `samplesPerSec`/`pdcTimeStamp`/`synchSrcId` 可经模型接口读出。`SettingControl` 必须带 `numOfSGs`。LN0 必须带 `lnClass` 和 `inst`。`Server` 至少有一个 `LDevice`。写了 `Communication` 时至少有一个 `SubNetwork`，每个子网至少有一个 `ConnectedAP`。`DataTypeTemplates` 至少有一个 `LNodeType` 和一个 `DOType`。`ConfReportControl max` 按展开后的报告实例计。`maxBuf` 是 BRCB 实例上限，不能大于 max；没写时跟 max。BRCB 缓冲槽固定 1024。写了 ReportSettings / LogSettings / GSESettings / SMVSettings 且其中任一项为 Fix（含缺省 Fix 的 cbName）时，对应控制块个数必须等于声明的 max，不能再留空位给配置工具增删。写了 Services 且 Communication 带 IPv6 地址时必须 `CommProt ipv6=true`。`FileHandling` 只开 ftp/ftps、不开 mms 装入失败。`ClientServices` 的 gsse/rGOOSE/rSV 装入失败。GSESettings/SMVSettings/ClientServices 的 McSecurity 按 schema 装入。线上签名和 APDU 加密由 `iec_goose_set_sec` / `iec_sv_set_sec` 打开；`IEC_SEC_AES_GCM_128` 加密 APDU。`nameLength` 只能是 32 或 64 到 255。`ConfSigRef`、`RedProt`、`TimeSyncProt` 以及 GSE/SMV 的 `kdaParticipant` 可经模型接口读出。`ConfSigRef max` 写成 0 装入失败。TCP 主机名超过缓冲失败，不截断。未登记的元素名装入失败。写了 `ClientServices` 时：没开 `goose` 不能有 GOOSE 订阅 ExtRef，没开 `sv` 不能有 SMV 订阅 ExtRef；声明了 `maxGOOSE` / `maxSMV` / `maxAttributes` 时，对应订阅条数或 ExtRef 总数超过上限装入失败。没写 `ClientServices` 时不按这些位和上限卡订阅。

```c
int iec_model_load_file(IecModel *model, const char *path);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `path` | 入 | `const char *` | SCL 文件路径，操作系统本地编码；Linux 上一般为 UTF-8。建议传绝对路径。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。类型或实例对不上为 `IEC_ERR_PARSE`。同一模型已经装过为 `IEC_ERR_STATE`。装入失败时模型恢复为空。

</details>

<a id="fn-iec_model_load_memory"></a>
<details>
<summary><code>iec_model_load_memory</code> — 从内存中的 SCL 文本装入模型</summary>

从内存中的 SCL 文本装入模型。只装第一个 IED 的第一个带 Server 的 AccessPoint。类型、DOI/SDI、ExtRef、Enum 名字和 DA 触发选项的检查与 `iec_model_load_file` 相同。同一模型已经装过返回 `IEC_ERR_STATE`。装入失败时模型恢复为空。SCL 正文必须是合法 UTF-8，且不能夹 0。未登记的元素名装入失败。写了 `ClientServices` 时，goose/sv 位和 maxGOOSE / maxSMV / maxAttributes 的检查与 `iec_model_load_file` 相同。

```c
int iec_model_load_memory(IecModel *model, const char *xml, size_t len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `xml` | 入 | `const char *` | 内存中的 SCL 文本，不必以 0 结尾。 |
| `len` | 入 | `size_t` | 字节长度。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_model_load_file_ied"></a>
<details>
<summary><code>iec_model_load_file_ied</code> — 从 SCL 文件装入指定 IED 和 AccessPoint</summary>

从 SCL 文件装入指定 IED 和 AccessPoint。`ied` / `ap` 为空或空串时取第一个。找不到对应 IED 或带 Server 的 AccessPoint 返回 `IEC_ERR_PARSE`。同一模型已经装过返回 `IEC_ERR_STATE`。装入失败时模型恢复为空。

```c
int iec_model_load_file_ied(IecModel *model, const char *path, const char *ied, const char *ap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `path` | 入 | `const char *` | SCL 文件路径。 |
| `ied` | 入 | `const char *` | IED 名，空表示第一个。 |
| `ap` | 入 | `const char *` | AccessPoint 名，空表示该 IED 第一个带 Server 的点。 |

**返回：** IEC_OK(0) 成功；文件失败 IEC_ERR_IO；对不上 IEC_ERR_PARSE；已经装过 IEC_ERR_STATE。

</details>

<a id="fn-iec_model_load_memory_ied"></a>
<details>
<summary><code>iec_model_load_memory_ied</code> — 从内存 SCL 装入指定 IED 和 AccessPoint</summary>

从内存 SCL 装入指定 IED 和 AccessPoint。参数含义与 `iec_model_load_file_ied` 相同。同一模型已经装过返回 `IEC_ERR_STATE`。装入失败时模型恢复为空。

```c
int iec_model_load_memory_ied(IecModel *model, const char *xml, size_t len, const char *ied, const char *ap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `xml` | 入 | `const char *` | SCL 文本。 |
| `len` | 入 | `size_t` | 字节长度。 |
| `ied` | 入 | `const char *` | IED 名，空表示第一个。 |
| `ap` | 入 | `const char *` | AccessPoint 名，空表示第一个带 Server 的点。 |

**返回：** IEC_OK(0) 成功；对不上 IEC_ERR_PARSE；已经装过 IEC_ERR_STATE。

</details>

<a id="fn-iec_scl_ied_names"></a>
<details>
<summary><code>iec_scl_ied_names</code> — 列出 SCL 文本里全部 IED 名</summary>

列出 SCL 文本里全部 IED 名，每行一个。不装模型。缓冲装不下返回 `IEC_ERR_ARG`，不截断。

```c
int iec_scl_ied_names(const char *xml, size_t len, char *buf, size_t cap);
```

</details>

<a id="fn-iec_scl_ap_names"></a>
<details>
<summary><code>iec_scl_ap_names</code> — 列出某个 IED 的 AccessPoint 名</summary>

列出某个 IED 的 AccessPoint 名。`ied` 空表示第一个 IED。找不到 IED 返回 `IEC_ERR_NOT_FOUND`。

```c
int iec_scl_ap_names(const char *xml, size_t len, const char *ied, char *buf, size_t cap);
```

</details>

<a id="fn-iec_scl_ied_names_file"></a>
<details>
<summary><code>iec_scl_ied_names_file</code> — 从 SCL 文件列出 IED 名</summary>

从 SCL 文件列出全部 IED 名，每行一个。

```c
int iec_scl_ied_names_file(const char *path, char *buf, size_t cap);
```

</details>

<a id="fn-iec_scl_ap_names_file"></a>
<details>
<summary><code>iec_scl_ap_names_file</code> — 从 SCL 文件列出 AccessPoint 名</summary>

从 SCL 文件列出某个 IED 的 AccessPoint 名。`ied` 空表示第一个 IED。

```c
int iec_scl_ap_names_file(const char *path, const char *ied, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_domain_count"></a>
<details>
<summary><code>iec_model_domain_count</code> — 逻辑设备个数（MMS 域名个数）</summary>

逻辑设备个数（MMS 域名个数）。

```c
int iec_model_domain_count(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |

**返回：** 逻辑设备个数。SCL Services 没开 GetDirectory 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_model_domain_name"></a>
<details>
<summary><code>iec_model_domain_name</code> — 第 index 个 MMS 域名，从 0 起</summary>

第 index 个 MMS 域名，从 0 起。

```c
const char *iec_model_domain_name(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 逻辑设备下标，从 0 起。 |

**返回：** 域名；越界或空模型返回 NULL。

</details>

<a id="fn-iec_model_ln_count"></a>
<details>
<summary><code>iec_model_ln_count</code> — 指定逻辑设备下的逻辑节点个数</summary>

指定逻辑设备下的逻辑节点个数。`domain` 可空或空串表示第一个 LD。与 `iec_model_ln_at` 配套。

```c
int iec_model_ln_count(const IecModel *model, const char *domain);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名或 LD inst，可空。 |

**返回：** 逻辑节点个数；空模型或找不到 LD 返回 0。

</details>

<a id="fn-iec_model_ln_at"></a>
<details>
<summary><code>iec_model_ln_at</code> — 第 index 个逻辑节点，从 0 起</summary>

第 index 个逻辑节点。`domain` 可空或空串表示第一个 LD。越界返回 NULL。

```c
IecNode *iec_model_ln_at(IecModel *model, const char *domain, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名或 LD inst，可空。 |
| `index` | 入 | `int` | 逻辑节点下标，从 0 起。 |

**返回：** 逻辑节点；越界、空模型或找不到 LD 返回 NULL。

</details>

<a id="fn-iec_model_dataset_count"></a>
<details>
<summary><code>iec_model_dataset_count</code> — 指定逻辑设备下的数据集个数</summary>

指定逻辑设备下的数据集个数。`domain` 可空或空串表示第一个 LD。与 `iec_model_dataset_item` 配套。

```c
int iec_model_dataset_count(const IecModel *model, const char *domain);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名或 LD inst，可空。 |

**返回：** 数据集个数；空模型或找不到 LD 返回 0。SCL Services 没开 GetDirectory 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_model_dataset_item"></a>
<details>
<summary><code>iec_model_dataset_item</code> — 第 index 个数据集 MMS 名 LN$name</summary>

第 index 个数据集写成 MMS 对象名，如 `LLN0$dsMeas`。`domain` 可空或空串表示第一个 LD。

```c
int iec_model_dataset_item(const IecModel *model, const char *domain, int index, char *item, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名或 LD inst，可空。 |
| `index` | 入 | `int` | 数据集下标，从 0 起。 |
| `item` | 出 | `char *` | 写出 `LN$name`。 |
| `cap` | 入 | `size_t` | item 缓冲容量。 |

**返回：** IEC_OK(0) 成功；找不到 `IEC_ERR_NOT_FOUND`；参数空或缓冲不够 `IEC_ERR_ARG`。SCL Services 没开 GetDirectory 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

</details>

<a id="fn-iec_model_dataset_member_count"></a>
<details>
<summary><code>iec_model_dataset_member_count</code> — 数据集成员个数</summary>

数据集成员个数。`item` 形如 `LLN0$dsMeas`。`domain` 可空或空串表示第一个 LD。

```c
int iec_model_dataset_member_count(const IecModel *model, const char *domain, const char *item);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名或 LD inst，可空。 |
| `item` | 入 | `const char *` | 数据集 MMS 名 `LN$name`。 |

**返回：** 成员个数；找不到数据集或空模型返回 0。SCL Services 没开 DataSetDirectory 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_model_dataset_member_at"></a>
<details>
<summary><code>iec_model_dataset_member_at</code> — 第 index 个数据集成员节点</summary>

第 index 个数据集成员。`item` 形如 `LLN0$dsMeas`。越界返回 NULL。

```c
IecNode *iec_model_dataset_member_at(IecModel *model, const char *domain, const char *item, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名或 LD inst，可空。 |
| `item` | 入 | `const char *` | 数据集 MMS 名 `LN$name`。 |
| `index` | 入 | `int` | 成员下标，从 0 起。 |

**返回：** 成员节点；越界或找不到数据集返回 NULL。SCL Services 没开 DataSetDirectory 时返回 NULL。没写 Services 时开放。

</details>

<a id="fn-iec_model_dataset_dynamic"></a>
<details>
<summary><code>iec_model_dataset_dynamic</code> — 非 0 表示 CreateDataSet 建的可删数据集</summary>

问该数据集是否由 CreateDataSet 建成。SCL 装入的返回 0；找不到或空模型也返回 0。`domain` 可空表示第一个 LD。

```c
int iec_model_dataset_dynamic(const IecModel *model, const char *domain, const char *item);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名或 LD inst，可空。 |
| `item` | 入 | `const char *` | 数据集 MMS 名 `LN$name`。 |

**返回：** 1 可删；0 静态或找不到。SCL Services 没开 DataSetDirectory 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_model_conf_ds_max"></a>
<details>
<summary><code>iec_model_conf_ds_max</code> — 读 ConfDataSet max</summary>

没写 Services 或没写 ConfDataSet 时返回 `0xffffffff`。

```c
uint32_t iec_model_conf_ds_max(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** ConfDataSet max；空模型返回 0。

</details>

<a id="fn-iec_model_conf_ds_attr"></a>
<details>
<summary><code>iec_model_conf_ds_attr</code> — 读 ConfDataSet maxAttributes</summary>

没写该属性时返回 `0xffffffff`。

```c
uint32_t iec_model_conf_ds_attr(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** maxAttributes；空模型返回 0。

</details>

<a id="fn-iec_model_dyn_ds_max"></a>
<details>
<summary><code>iec_model_dyn_ds_max</code> — 读 DynDataSet max</summary>

没写 DynDataSet 时返回 `0xffffffff`。CreateDataSet 不能超过这个个数；没写时本库仍按 256 个封顶。

```c
uint32_t iec_model_dyn_ds_max(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** DynDataSet max；空模型返回 0。

</details>

<a id="fn-iec_model_dyn_ds_attr"></a>
<details>
<summary><code>iec_model_dyn_ds_attr</code> — 读 DynDataSet maxAttributes</summary>

没写该属性时返回 `0xffffffff`。CreateDataSet 没写时仍按 256 个成员封顶。

```c
uint32_t iec_model_dyn_ds_attr(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** maxAttributes；空模型返回 0。

</details>

<a id="fn-iec_model_conf_ds_modify"></a>
<details>
<summary><code>iec_model_conf_ds_modify</code> — 读 ConfDataSet modify</summary>

没写 Services，或写了 ConfDataSet 但没写 modify 时返回 1。写了 Services 却没写 ConfDataSet 时返回 0。空模型返回 0。

```c
int iec_model_conf_ds_modify(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示允许改预配置数据集成员；空模型返回 0。为 0 时 `iec_model_dataset_modify` 返回 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_model_rpt_max"></a>
<details>
<summary><code>iec_model_rpt_max</code> — 读 ConfReportControl max</summary>

没写 Services 或没写 ConfReportControl 时返回 `0xffffffff`。个数按展开后的报告实例计，含 `RptEnabled max`。

```c
uint32_t iec_model_rpt_max(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** ConfReportControl max；空模型返回 0。

</details>

<a id="fn-iec_model_rpt_max_buf"></a>
<details>
<summary><code>iec_model_rpt_max_buf</code> — 读 ConfReportControl maxBuf</summary>

没写 maxBuf 时返回 `0xffffffff`，此时 BRCB 实例上限跟 ConfReportControl max。maxBuf 是 BRCB 实例个数，不能大于 max。写成 0 且模型里有缓冲报告时装入失败。缓冲槽按 1024 条分配。

```c
uint32_t iec_model_rpt_max_buf(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** maxBuf；空模型返回 0。

</details>

<a id="fn-iec_model_rpt_buf_conf"></a>
<details>
<summary><code>iec_model_rpt_buf_conf</code> — 读 ConfReportControl bufConf</summary>

没写时返回 0。

```c
int iec_model_rpt_buf_conf(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示声明了 bufConf；空模型返回 0。

</details>

<a id="fn-iec_model_sv_delivery_conf"></a>
<details>
<summary><code>iec_model_sv_delivery_conf</code> — 读 SMVsc deliveryConf</summary>

没写时返回 0。

```c
int iec_model_sv_delivery_conf(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示声明了 deliveryConf；空模型返回 0。

</details>

<a id="fn-iec_model_sg_conf_resv"></a>
<details>
<summary><code>iec_model_sg_conf_resv</code> — 读 ConfSG resvTms</summary>

没写时返回 0。写了 Services 时，SGEdit 或 ConfSG 任一声明 resvTms，客户端才能写 SGCB.ResvTms。

```c
int iec_model_sg_conf_resv(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示 ConfSG 开了 resvTms；空模型返回 0。

</details>

<a id="fn-iec_model_comm_ipv6"></a>
<details>
<summary><code>iec_model_comm_ipv6</code> — 读 CommProt ipv6</summary>

没写 CommProt 时返回 0。写了 Services 且 Communication 带 IPv6 地址时，必须 `CommProt ipv6=true`，否则装入失败。

```c
int iec_model_comm_ipv6(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示声明支持 IPv6；空模型返回 0。

</details>

<a id="fn-iec_model_file_ftp"></a>
<details>
<summary><code>iec_model_file_ftp</code> — 读 FileHandling ftp</summary>

没写 FileHandling 或没写该属性时返回 0。本库不实现 FTP，只记下声明。

```c
int iec_model_file_ftp(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示声明 ftp；空模型返回 0。

</details>

<a id="fn-iec_model_file_ftps"></a>
<details>
<summary><code>iec_model_file_ftps</code> — 读 FileHandling ftps</summary>

没写 FileHandling 或没写该属性时返回 0。本库不实现 FTPS，只记下声明。

```c
int iec_model_file_ftps(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示声明 ftps；空模型返回 0。

</details>

<a id="fn-iec_model_client_services"></a>
<details>
<summary><code>iec_model_client_services</code> — 读 ClientServices 能力位</summary>

没写 ClientServices 时返回 0。位见 `IEC_CLI_*`。`gsse`、`rGOOSE`、`rSV` 为 true 时装入失败。McSecurity 按 schema 装入。线上签名和 APDU 加密由 `iec_goose_set_sec` / `iec_sv_set_sec` 打开；`IEC_SEC_AES_GCM_128` 加密 APDU。写了 ClientServices 时，没开 goose 不能订 GOOSE ExtRef，没开 sv 不能订 SMV ExtRef；`iec_goose_apply` / `iec_sv_apply` 也按这两位拒绝。

```c
uint32_t iec_model_client_services(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** `IEC_CLI_*` 位或；空模型返回 0。

</details>

<a id="fn-iec_model_client_max_attr"></a>
<details>
<summary><code>iec_model_client_max_attr</code> — 读 ClientServices maxAttributes</summary>

没写该属性时返回 `0xffffffff`。写了该属性时，Inputs 里 ExtRef 条数超过上限装入失败。

```c
uint32_t iec_model_client_max_attr(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** maxAttributes；空模型返回 0。

</details>

<a id="fn-iec_model_client_max_reports"></a>
<details>
<summary><code>iec_model_client_max_reports</code> — 读 ClientServices maxReports</summary>

没写该属性时返回 `0xffffffff`。

```c
uint32_t iec_model_client_max_reports(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** maxReports；空模型返回 0。

</details>

<a id="fn-iec_model_client_max_goose"></a>
<details>
<summary><code>iec_model_client_max_goose</code> — 读 ClientServices maxGOOSE</summary>

没写该属性时返回 `0xffffffff`。写了该属性时，GOOSE 订阅 ExtRef 条数超过上限装入失败。空 `serviceType` 按 GOOSE 计。

```c
uint32_t iec_model_client_max_goose(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** maxGOOSE；空模型返回 0。

</details>

<a id="fn-iec_model_client_max_smv"></a>
<details>
<summary><code>iec_model_client_max_smv</code> — 读 ClientServices maxSMV</summary>

没写该属性时返回 `0xffffffff`。写了该属性时，SMV 订阅 ExtRef 条数超过上限装入失败。

```c
uint32_t iec_model_client_max_smv(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** maxSMV；空模型返回 0。

</details>

<a id="fn-iec_model_sub_goose_max"></a>
<details>
<summary><code>iec_model_sub_goose_max</code> — 读 SupSubscription maxGo</summary>

没写 SupSubscription 时返回 `0xffffffff`。

```c
uint32_t iec_model_sub_goose_max(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** maxGo；空模型返回 0。

</details>

<a id="fn-iec_model_sub_sv_max"></a>
<details>
<summary><code>iec_model_sub_sv_max</code> — 读 SupSubscription maxSv</summary>

没写 SupSubscription 时返回 `0xffffffff`。

```c
uint32_t iec_model_sub_sv_max(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** maxSv；空模型返回 0。

</details>

<a id="fn-iec_model_sigref_max"></a>
<details>
<summary><code>iec_model_sigref_max</code> — 读 ConfSigRef max</summary>

没写 ConfSigRef 时返回 `0xffffffff`。写了则 `max` 必须大于 0。

```c
uint32_t iec_model_sigref_max(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** ConfSigRef max；空模型返回 0。

</details>

<a id="fn-iec_model_red_prot"></a>
<details>
<summary><code>iec_model_red_prot</code> — 读 RedProt 位</summary>

没写 RedProt 时返回 0。位见 `IEC_RED_HSR`、`IEC_RED_PRP`、`IEC_RED_RSTP`。

```c
uint32_t iec_model_red_prot(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** RedProt 位或；空模型返回 0。

</details>

<a id="fn-iec_model_time_sync"></a>
<details>
<summary><code>iec_model_time_sync</code> — 读 TimeSyncProt 位</summary>

没写 TimeSyncProt 时返回 0。写了该元素时 `sntp` 缺省 true。位见 `IEC_TSYNC_*`。本库不做 SNTP，只记下声明。

```c
uint32_t iec_model_time_sync(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** TimeSyncProt 位或；空模型返回 0。

</details>

<a id="fn-iec_model_goose_kda"></a>
<details>
<summary><code>iec_model_goose_kda</code> — 读 GSESettings kdaParticipant</summary>

没写 GSESettings 或没写该属性时返回 0。

```c
int iec_model_goose_kda(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示声明为 KDA 参与方；空模型返回 0。

</details>

<a id="fn-iec_model_sv_kda"></a>
<details>
<summary><code>iec_model_sv_kda</code> — 读 SMVSettings kdaParticipant</summary>

没写 SMVSettings 或没写该属性时返回 0。

```c
int iec_model_sv_kda(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示声明为 KDA 参与方；空模型返回 0。

</details>

<a id="fn-iec_model_log_max"></a>
<details>
<summary><code>iec_model_log_max</code> — 读 ConfLogControl max</summary>

没写时返回 `0xffffffff`。

```c
uint32_t iec_model_log_max(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** ConfLogControl max；空模型返回 0。

</details>

<a id="fn-iec_model_goose_max"></a>
<details>
<summary><code>iec_model_goose_max</code> — 读 GOOSE max</summary>

没写时返回 `0xffffffff`。

```c
uint32_t iec_model_goose_max(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** GOOSE max；空模型返回 0。

</details>

<a id="fn-iec_model_sv_max"></a>
<details>
<summary><code>iec_model_sv_max</code> — 读 SMVsc max</summary>

没写时返回 `0xffffffff`。

```c
uint32_t iec_model_sv_max(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** SMVsc max；空模型返回 0。

</details>

<a id="fn-iec_model_name_length"></a>
<details>
<summary><code>iec_model_name_length</code> — 读 Services nameLength</summary>

没写 Services 时返回 0，表示不按 nameLength 限制。写了 Services 但没写 nameLength 时缺省 32。2007 schema 只允许 32 或 64 到 255；写成 33 到 63 或超过 255 装入失败。

```c
uint16_t iec_model_name_length(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** nameLength；空模型返回 0。

</details>

<a id="fn-iec_model_conf_ln_fix_prefix"></a>
<details>
<summary><code>iec_model_conf_ln_fix_prefix</code> — 读 ConfLNs fixPrefix</summary>

没写 ConfLNs 时返回 0。

```c
int iec_model_conf_ln_fix_prefix(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示 prefix 固定；空模型返回 0。

</details>

<a id="fn-iec_model_conf_ln_fix_inst"></a>
<details>
<summary><code>iec_model_conf_ln_fix_inst</code> — 读 ConfLNs fixLnInst</summary>

没写 ConfLNs 时返回 0。

```c
int iec_model_conf_ln_fix_inst(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示 LN inst 固定；空模型返回 0。

</details>

<a id="fn-iec_model_sv_samples_per_sec"></a>
<details>
<summary><code>iec_model_sv_samples_per_sec</code> — 读 SMVSettings samplesPerSec</summary>

没写 SMVSettings 时返回 0。列出 `SamplesPerSec` 却没把该属性写成 true，装入失败。

```c
int iec_model_sv_samples_per_sec(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示支持每秒采样；空模型返回 0。

</details>

<a id="fn-iec_model_sv_pdc_timestamp"></a>
<details>
<summary><code>iec_model_sv_pdc_timestamp</code> — 读 SMVSettings pdcTimeStamp</summary>

没写 SMVSettings 时返回 0。

```c
int iec_model_sv_pdc_timestamp(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示带 PDC 时标；空模型返回 0。

</details>

<a id="fn-iec_model_sv_synch_src_id"></a>
<details>
<summary><code>iec_model_sv_synch_src_id</code> — 读 SMVSettings synchSrcId</summary>

没写 SMVSettings 时返回 0。写了 SMVSettings 时，控制块 `synchSourceId=true` 要求该属性为 true，否则装入失败。

```c
int iec_model_sv_synch_src_id(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示带同步源标识；空模型返回 0。

</details>

<a id="fn-iec_model_sv_rate_count"></a>
<details>
<summary><code>iec_model_sv_rate_count</code> — SMVSettings 采样率条数</summary>

没写 SMVSettings 时返回 0。

```c
int iec_model_sv_rate_count(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 条数；空模型返回 0。

</details>

<a id="fn-iec_model_sv_rate_at"></a>
<details>
<summary><code>iec_model_sv_rate_at</code> — 第 index 条采样率</summary>

`kind` 可空。写出 0 表示 SmpRate，1 表示 SamplesPerSec，2 表示 SecPerSamples。

```c
int iec_model_sv_rate_at(const IecModel *model, int index, uint32_t *rate, int *kind);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 从 0 起。 |
| `rate` | 出 | `uint32_t *` | 采样率数值。 |
| `kind` | 出 | `int *` | 种类，可空。 |

**返回：** IEC_OK(0) 成功；越界或空指针为 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_model_cb_setting"></a>
<details>
<summary><code>iec_model_cb_setting</code> — 读控制块 Settings</summary>

`kind` 见 `IEC_CBSET_RPT_*` / `LOG_*` / `GO_*` / `SV_*`。返回 `IEC_CBSET_DYN`、`CONF` 或 `FIX`。SCL 没写对应 `ReportSettings` / `LogSettings` / `GSESettings` / `SMVSettings` 时返回 -1，此时 MMS 仍按使能锁定。写了 Settings 后：Fix 拒绝客户端改该属性；Conf 在控制块使能时拒绝；Dyn 允许在线改。装置侧 setter 不按 Settings 拦截。

```c
int iec_model_cb_setting(const IecModel *model, int kind);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `kind` | 入 | `int` | `IEC_CBSET_*`。 |

**返回：** 0/1/2；未声明、空模型或 kind 非法为 -1。

</details>

<a id="fn-iec_model_dataset_create"></a>
<details>
<summary><code>iec_model_dataset_create</code> — 装置侧 CreateDataSet</summary>

装置侧建动态数据集，与主站 CreateDataSet 同一套。`item` 形如 `LN$name`。`members` 是 `nmem` 个 MMS 成员名，至少要有一个成员。同名已存在或动态数据集个数达到 DynDataSet max 返回 `IEC_ERR_STATE`。没写 DynDataSet max 时按 256 个封顶。成员个数为 0、超过 DynDataSet maxAttributes，或 2007 起数据集名超过 32、或超过 Services nameLength，返回 `IEC_ERR_ARG`。没写 maxAttributes 时按 256 个成员封顶。同一成员出现两次也返回 `IEC_ERR_ARG`。

```c
int iec_model_dataset_create(IecModel *model, const char *domain, const char *item,
                            const char *const *members, int nmem);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名或 LD inst，可空表示第一个 LD。 |
| `item` | 入 | `const char *` | 数据集 MMS 名 `LN$name`。 |
| `members` | 入 | `const char *const *` | 成员 MMS 名数组，不能空。 |
| `nmem` | 入 | `int` | 成员个数，至少为 1。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`；找不到 LD/LN/成员 `IEC_ERR_NOT_FOUND`；同名已存在 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_model_dataset_delete"></a>
<details>
<summary><code>iec_model_dataset_delete</code> — 装置侧 DeleteDataSet</summary>

只能删 CreateDataSet 建的数据集。SCL 装入的，或仍被报告、GOOSE、采样值、日志引用的，返回 `IEC_ERR_STATE`。

```c
int iec_model_dataset_delete(IecModel *model, const char *domain, const char *item);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名或 LD inst，可空表示第一个 LD。 |
| `item` | 入 | `const char *` | 数据集 MMS 名 `LN$name`。 |

**返回：** `IEC_OK` 成功；空模型 `IEC_ERR_ARG`；找不到 `IEC_ERR_NOT_FOUND`；静态或仍被引用 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_model_dataset_modify"></a>
<details>
<summary><code>iec_model_dataset_modify</code> — 装置侧改预配置数据集的成员</summary>

改 SCL 装入的预配置数据集。`members` 是 `nmem` 个 MMS 成员名，至少 1 个。`ConfDataSet modify=false`、写了 Services 却没写 ConfDataSet、动态数据集、或引用它的报告/GOOSE/采样值/日志仍使能时返回 `IEC_ERR_STATE`。成员重复或超过 ConfDataSet maxAttributes 返回 `IEC_ERR_ARG`。改成功后引用它的 RCB/GoCB/SVCB 的 ConfRev 加一，BRCB 缓冲清空。

```c
int iec_model_dataset_modify(IecModel *model, const char *domain, const char *item,
                            const char *const *members, int nmem);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名或 LD inst，可空表示第一个 LD。 |
| `item` | 入 | `const char *` | 数据集 MMS 名 `LN$name`。 |
| `members` | 入 | `const char *const *` | 新成员 MMS 名。 |
| `nmem` | 入 | `int` | 成员个数，至少 1。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`；找不到 `IEC_ERR_NOT_FOUND`；不允许改 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_model_dataset_read"></a>
<details>
<summary><code>iec_model_dataset_read</code> — 装置侧 GetDataSetValues</summary>

把数据集各成员编成 MMS Data，依次写入 `dst`。`out_len` 可空。SCL Services 没开 GetDataSetValue 时返回 `IEC_ERR_STATE`。

```c
int iec_model_dataset_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap,
                          size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名，可空表示第一个 LD。 |
| `item` | 入 | `const char *` | 数据集 MMS 名 `LN$name`。 |
| `dst` | 出 | `uint8_t *` | 输出缓冲。 |
| `cap` | 入 | `size_t` | `dst` 容量。 |
| `out_len` | 出 | `size_t *` | 实际长度，可空。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`；找不到 `IEC_ERR_NOT_FOUND`。

</details>

<a id="fn-iec_model_dataset_write"></a>
<details>
<summary><code>iec_model_dataset_write</code> — 装置侧 SetDataSetValues</summary>

按成员顺序写入拼接的 MMS Data。Data 条数必须等于成员数，多出来的不能留下。每条成员必须是一条 MMS Data。本地写入，控制用 client_id 为 0。SCL Services 没开 SetDataSetValue 时返回 `IEC_ERR_STATE`。

```c
int iec_model_dataset_write(IecModel *model, const char *domain, const char *item, const uint8_t *values,
                           size_t len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名，可空表示第一个 LD。 |
| `item` | 入 | `const char *` | 数据集 MMS 名 `LN$name`。 |
| `values` | 入 | `const uint8_t *` | 各成员 MMS Data 依次拼接；`len` 为 0 时可空。 |
| `len` | 入 | `size_t` | `values` 长度。 |

**返回：** `IEC_OK` 成功；长度或 TLV 不符 `IEC_ERR_ARG`；找不到 `IEC_ERR_NOT_FOUND`。

</details>

<a id="fn-iec_model_find"></a>
<details>
<summary><code>iec_model_find</code> — 按 ref（domain/LN.DO.DA）查找节点</summary>

按 ref（domain/LN.DO.DA）查找节点。

```c
IecNode *iec_model_find(IecModel *model, const char *ref);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO 或 domain/LN.DO.DA。 |

**返回：** 找不到返回 NULL。

</details>

<a id="fn-iec_model_lookup_mms"></a>
<details>
<summary><code>iec_model_lookup_mms</code> — 按 MMS 对象名 LN$FC$DO$DA 查找节点</summary>

按 MMS 变量名查找。`item` 形如 `GGIO1$ST$Ind1$stVal`；数组可用 `$0` 或 `(0)`。`fc` 写出第二段功能约束，可空；缓冲装不下返回 `IEC_ERR_ARG`，不截断。与 `iec_node_mms_item` 互逆。

```c
int iec_model_lookup_mms(IecModel *model, const char *domain, const char *item, IecNode **out, char *fc, size_t fc_cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$FC$DO$DA。 |
| `out` | 出 | `IecNode **` | 写出节点。 |
| `fc` | 出 | `char *` | 写出功能约束，可空。 |
| `fc_cap` | 入 | `size_t` | fc 缓冲容量。 |

**返回：** IEC_OK(0) 成功；找不到 `IEC_ERR_NOT_FOUND`；参数空或 FC 缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_model_names"></a>
<details>
<summary><code>iec_model_names</code> — 装置侧 GetNameList</summary>

`name_class` 见 `IEC_NAME_*`。`buf` 每行一个名字。`domain` 可空表示第一个 LD。命名变量含数据对象、控制块名和当前版本可见的控制块属性，如 `LLN0$GO$gcb` 与 `LLN0$GO$gcb$GoEna`。SCL Services 没开 GetDirectory 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_model_names(const IecModel *model, const char *domain, int name_class, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_server_dir"></a>
<details>
<summary><code>iec_model_server_dir</code> — 装置侧 GetServerDirectory</summary>

逻辑设备域名，每行一个。服务位与 `iec_model_names` 相同。

```c
int iec_model_server_dir(const IecModel *model, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_ln_dir"></a>
<details>
<summary><code>iec_model_ln_dir</code> — 装置侧 GetLogicalDeviceDirectory</summary>

逻辑节点名，每行一个。没开 GetDirectory 返回 `IEC_ERR_STATE`。

```c
int iec_model_ln_dir(const IecModel *model, const char *domain, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_ln_objects"></a>
<details>
<summary><code>iec_model_ln_objects</code> — 装置侧 GetLogicalNodeDirectory</summary>

`ln` 是逻辑节点名；`acsi` 见 `IEC_LN_*`。没开 GetDirectory 返回 `IEC_ERR_STATE`。

```c
int iec_model_ln_objects(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_dataset_dir"></a>
<details>
<summary><code>iec_model_dataset_dir</code> — 装置侧 GetDataSetDirectory</summary>

`item` 是 `LN$name`；成员 MMS 名每行一个。SCL Services 没开 DataSetDirectory 时返回 `IEC_ERR_STATE`。

```c
int iec_model_dataset_dir(const IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_data_dir"></a>
<details>
<summary><code>iec_model_data_dir</code> — 装置侧 GetDataDirectory</summary>

`item` 无 `$` 时列出该 LN 数据对象；否则列出第一层分量名。控制块 `DstAddress` 下列出 Addr、PRIORITY、VID、APPID。客户端若解不出分量名返回 `IEC_ERR_PARSE`。数据对象要 DataObjectDirectory；控制块要 GetCBValues，GOOSE/SV 也可走 GSEDir。没开返回 `IEC_ERR_STATE`。

```c
int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_data_def"></a>
<details>
<summary><code>iec_model_data_def</code> — 装置侧 GetDataDefinition 种类短名</summary>

`kind` 写出 `bool`/`int`/`struct` 等。数据对象要 GetDataObjectDefinition；控制块要 GetCBValues，GOOSE/SV 也可走 GSEDir。没开返回 `IEC_ERR_STATE`。

```c
int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap);
```

</details>

<a id="fn-iec_model_data_def_text"></a>
<details>
<summary><code>iec_model_data_def_text</code> — 装置侧 GetDataDefinition 文本</summary>

例如 `struct{stVal:bool,q:bitstr,t:utc}`。LN 下列出的对象查不到时返回 `IEC_ERR_NOT_FOUND`，不写出缺类型的名字。服务位与 `iec_model_data_def` 相同。

```c
int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap);
```

</details>

<a id="fn-iec_model_data_read"></a>
<details>
<summary><code>iec_model_data_read</code> — 装置侧 GetDataValues</summary>

无 `$` 读整 LN；一个 `$` 读数据集；否则读该对象。读 `q` 时，同级叶子在取代则带 `SOURCE_SUBSTITUTED`；Ed2 且该逻辑设备 `Beh` 为试验则带 `TEST`。采样值帧里的品质同样叠加。MMS 读请求若带 `specificationWithResult`，内容必须是 1 字节 BOOLEAN。数据读要 ReadWrite，数据集读要 GetDataSetValue，控制块读要 GetCBValues（GOOSE/SV 也可 GSEDir）。没开返回 `IEC_ERR_STATE`。

```c
int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
```

</details>

<a id="fn-iec_model_data_write"></a>
<details>
<summary><code>iec_model_data_write</code> — 装置侧 SetDataValues</summary>

`values`/`len` 是一份 MMS Data。按本地写入，`client_id` 为 0。`stSeld` 不能写。对象已选择或挂起 TimeActivatedOperate / operTimeout 时不能写 `ctlModel`、`sboTimeout`、`sboClass`、`operTimeout`、`pulseConfig`。空闲时改这三个超时和 `sboClass` 会立刻作用到后续选择和执行。`ctlModel` 只能是 0 到 4，`sboClass`/`cmdQual` 只能是 0 或 1，`sboTimeout`/`operTimeout`/`onDur`/`offDur`/`numPls` 不能为负；SCL 初值同样检查。位串最后一个数据字节的未用位必须为 0。BOOLEAN 内容必须是 1 字节。无符号 32 位 INTEGER 若编成 5 字节，首字节必须是 0，否则解析失败，不截断。FLOAT32 必须是指数宽度 8 的 5 字节，FLOAT64 必须是指数宽度 11 的 9 字节。UtcTime 必须是 8 字节；BinaryTime 只能是 4 或 6 字节。Unicode 必须是合法 UTF-8 且不能夹 0；VisibleString 只能是 ISO 646 可打印字符。控制块 RptID、DatSet、GoID、MsvID 等 VisibleString 属性同样检查。MAC、EntryID、Octet6（含 PhyComAddr 的 Addr）写入必须刚好定长；Octet8/Octet64 仍可短于上限并补零。就地 `iec_node_set_octet` 不强制这一定长。报告 OptFlds 只能 9 或 10 位，bit0 不能置；TrgOps 必须 6 位。日志和采样值 OptFlds 必须 8 位。数据写要 ReadWrite，数据集写要 SetDataSetValue，控制块写跟对应报告/GOOSE/采样值/日志/定值服务。没开返回 `IEC_ERR_STATE`。

```c
int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
```

</details>

<a id="fn-iec_model_read_all"></a>
<details>
<summary><code>iec_model_read_all</code> — 装置侧 GetAllDataValues</summary>

`ln` 是逻辑节点名。某个数据对象查不到或编码失败时整次失败，不跳过成员。没开 ReadWrite 返回 `IEC_ERR_STATE`。

```c
int iec_model_read_all(IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
```

</details>

<a id="fn-iec_model_all_cb"></a>
<details>
<summary><code>iec_model_all_cb</code> — 列出该 LN 下各类控制块 MMS 名</summary>

某一类目录失败时整次失败，不丢掉后面的种类。没开 GetDirectory 返回 `IEC_ERR_STATE`。

```c
int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_all_cb_values"></a>
<details>
<summary><code>iec_model_all_cb_values</code> — 装置侧 GetAllCBValues</summary>

每个控制块使能或 ActSG，MMS Data 依次写入 `dst`。列出的控制块对不上时返回 `IEC_ERR_NOT_FOUND`。没开 GetCBValues 且没开 GSEDir 时返回 `IEC_ERR_STATE`。只有 GSEDir 时只读 GOOSE/SV。

```c
int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
```

</details>

<a id="fn-iec_model_identify"></a>
<details>
<summary><code>iec_model_identify</code> — 装置侧 Identify</summary>

字符串与 MMS Identify 相同。版本可带通讯档名。各项可空表示不写出。目标缓冲装不下返回 `IEC_ERR_ARG`，不截断。

```c
int iec_model_identify(const IecModel *model, char *vendor, size_t vcap, char *mdl, size_t mcap, char *rev, size_t rcap);
```

</details>

<a id="fn-iec_model_set_identify"></a>
<details>
<summary><code>iec_model_set_identify</code> — 设置 Identify 厂商、型号、修订；超长失败不截断</summary>

写入 MMS Identify 三字符串。空指针这一项不改。`vendor`/`mdl`/`revision` 最长 255；超长返回 `IEC_ERR_ARG`，不截断。未设置时用 `iec61850` / `libiec61850` / 库版本。Identify 响应里的 revision 可再带通讯档名。

```c
int iec_model_set_identify(IecModel *model, const char *vendor, const char *mdl, const char *revision);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `vendor` | 入 | `const char *` | 厂商名，可空表示不改。 |
| `mdl` | 入 | `const char *` | 型号，可空表示不改。 |
| `revision` | 入 | `const char *` | 修订，可空表示不改。 |

**返回：** IEC_OK(0) 成功；超长或空模型 IEC_ERR_ARG。

</details>

<a id="fn-iec_model_status"></a>
<details>
<summary><code>iec_model_status</code> — 装置侧 GetServerStatus</summary>

写出当前逻辑/物理状态。缺省 0、0。`logical` / `physical` 可空。

```c
int iec_model_status(const IecModel *model, uint32_t *logical, uint32_t *physical);
```

</details>

<a id="fn-iec_model_set_status"></a>
<details>
<summary><code>iec_model_set_status</code> — 装置侧改 GetServerStatus；logical 为 1 时 MMS 写拒绝</summary>

改 GetServerStatus 的逻辑/物理状态。取值 0～3，与 ISO 9506 一致。`logical` 为 1（no-state-changes-allowed）时，MMS 写数据和控制块返回拒绝。

```c
int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `logical` | 入 | `uint32_t` | 逻辑状态 0～3。 |
| `physical` | 入 | `uint32_t` | 物理状态 0～3。 |

**返回：** IEC_OK(0) 成功；越界或空模型 IEC_ERR_ARG。

</details>

<a id="fn-iec_model_ds_ref"></a>
<details>
<summary><code>iec_model_ds_ref</code> — 控制块 DatSet 第 index 个成员 MMS 名</summary>

`cb` 是控制块 MMS 名，如 `LLN0$GO$gcb`。GoCB / SVCB / LCB / RCB 共用。读控制块属性要 GetCBValues；GOOSE/SV 也可走 GSEDir。没开返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_ds_element"></a>
<details>
<summary><code>iec_model_ds_element</code> — 成员在控制块 DatSet 里的序号</summary>

`member` 是数据集成员 MMS 名。`index` 从 0 起。成员拼不出 MMS 名时整次查找失败，返回 `IEC_ERR_NOT_FOUND`，不会跳过该成员。服务位与 `iec_model_ds_ref` 相同。

```c
int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member, int *index);
```

</details>

<a id="fn-iec_model_set_data_hook"></a>
<details>
<summary><code>iec_model_set_data_hook</code> — 数据变化时回调；fn 为空表示取消</summary>

数据变化时回调；fn 为空表示取消。

```c
void iec_model_set_data_hook(IecModel *model, IecDataFn fn, void *user);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `fn` | 入 | `IecDataFn` | 数据变化回调。user 原样传入；node 是变化叶子；reason 是 IEC_TRG_*。NULL 取消。 |
| `user` | 入 | `void *` | 原样传给回调的用户指针，库不解释。 |

**返回：** 无。

</details>

<a id="fn-iec_model_set_sim"></a>
<details>
<summary><code>iec_model_set_sim</code> — 打开或关闭 GOOSE/SV 仿真位</summary>

打开或关闭 GOOSE/SV 仿真位。

```c
void iec_model_set_sim(IecModel *model, int enable);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `enable` | 入 | `int` | 非 0 打开。 |

**返回：** 无。

</details>

<a id="fn-iec_model_sim"></a>
<details>
<summary><code>iec_model_sim</code> — 读当前仿真开关（未考虑版本是否允许）</summary>

读当前仿真开关（未考虑版本是否允许）。

```c
int iec_model_sim(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |

**返回：** 非 0 表示仿真。

</details>
