# 2. Model
[Language](../../README.md) · [中文](../api-02-model.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-2">2. Model</h3>

Build a data tree from ICD/CID, find nodes by object reference, and turn the simulation bit on. Almost every IED program starts with `iec_model_create` + `iec_model_load_file`.

<a id="fn-iec_model_create"></a>
<details>
<summary><code>iec_model_create</code> — Create an empty model; returns null on failure</summary>

Create an empty model; returns null on failure.

```c
IecModel *iec_model_create(void);
```

No parameters.

**Returns:** NULL on failure.

</details>

<a id="fn-iec_model_destroy"></a>
<details>
<summary><code>iec_model_destroy</code> — Free the model and the report buffers, logs, and file copies it owns</summary>

Free the model and the report buffers, logs, and file copies it owns.

```c
void iec_model_destroy(IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |

**Returns:** None.

</details>

<a id="fn-iec_model_load_file"></a>
<details>
<summary><code>iec_model_load_file</code> — Load a model from an SCL file</summary>

Load a model from an SCL file. Only the first AccessPoint with a Server of the first IED is loaded; ConnectedAP entries in Communication that do not match this IED and AccessPoint are skipped. Reloading SCL into a model that already has SCL loaded returns `IEC_ERR_STATE`. On load failure the model is restored to empty; no partial tree is left. Missing LNodeType / DOType / DAType, DOI/SDI mismatch, ExtRef names that are too long, or nested SDI that cannot be written return `IEC_ERR_PARSE`. The same type `id` may appear once per `iedType`; load first matches the current IED `type`, then falls back to the default template without `iedType`. Duplicate `(id, iedType)` fails the load. `LN0` cannot carry a non-empty `prefix`. Nested SDI under DOI (for example `mag.f`) receive initial values. DAI Val that does not match the kind (including INT128) also fails. Integer and unsigned initial values must fit the bType width; INT8 written as 200 fails the load. INT128/INT128U decimal initial values may exceed 64 bits; floating-point initial values cannot be Inf/NaN, and FLOAT32 out of range fails the load. Timestamp Val may be 16 hex digits, or UTC text of the form `YYYY-MM-DDThh:mm:ss`. EntryTime Val likewise accepts ISO text; hex is converted from 6-byte BinaryTime to internal UTC. Private must carry a non-empty `type`. PhysConn P text cannot be empty. Each GSE/SMV in Communication must carry `ldInst` and `cbName`. Enum DA/BDA must carry type; Val may be an integer or a name from EnumType; missing type, unmatched name, or missing EnumType fails the load. DA/BDA `dchg`, `qchg`, and `dupd` decide whether a write triggers reports and logs; if omitted, the leaf still triggers on data change or quality change. Illegal boolean text fails the load. An attribute with `valKind="RO"` cannot be written through SetDataValues; DAI may override the instance valKind. `valKind="Spec"` likewise rejects SetDataValues after load. Illegal valKind fails the load. When `valImport=true`, that attribute's SCL Val is ignored and the initial value stays at the default. LNodeType `DO@transient` is written onto the instance; after a successful GetDataValues, that object's pulse state returns to the default. Child elements or attributes not in the schema under the SCL root, IED, logical device, logical node, DOI/SDI, control block, Communication, and DataTypeTemplates fail the load; `Text`/`Private` are still allowed. `OptFields` `segmentation`, `SmvOpts` `sampleMode`/`dataRef`, and SDO `fc` are still read by this library. Attributes or child elements not in the schema on `Services` and its children also fail the load. Child elements or attributes not in the schema on `Substation`, `Line`, `Process`, and their inner elements likewise fail the load. `ctlModel` initial value may be only 0 to 4; `sboClass`/`cmdQual` may be only 0 or 1; timeout and pulse duration cannot be negative. Unicode Val must be valid UTF-8; VisibleString Val may contain only ISO 646 printable characters. SCL body must be valid UTF-8 and cannot contain a 0 byte. Child elements or attributes not in the schema on `GOOSESecurity`/`SMVSecurity` and their `Subject`/`IssuerName` also fail the load. `bType="SvOptFlds"` and `LogOptFlds` are loaded as 8-bit bit strings. Communication GSE `MinTime`/`MaxTime` are loaded in milliseconds; from 2007, unit/multiplier may be omitted. MinTime greater than MaxTime, unit other than s, or multiplier other than m fails the load. 2003 still requires unit. `ReportControl indexed="false"` may have only one instance; the name has no sequence number. `GSEControl type` may be only GOOSE; `fixedOffs` writes fixed-length encoding. DA and SDO must carry a legal functional constraint. `SettingControl resvTms` reserves the SGCB for that many seconds when the edit group is selected. Report, GOOSE, and sampled-value control blocks must carry `confRev`. `ctlModel` on nested SDO is also registered as a controllable object. DAI, SDI, and template DA/BDA `sAddr` are loaded onto the instance. DAI or SDI may override template sAddr. Empty sAddr fails the load. `BitString` `count` is the bit count, must be 1 to 8192, and may be written as a sibling integer attribute name; missing, 0, or above the limit fails the load. From 2007, ExtRef `iedName` may be only an IED name or `@`; writing `None` fails the load. LDevice must carry inst; LN must carry lnClass and inst; duplicate logical-node names fail the load. From 2007, lnClass must be 4 uppercase letters, or the predefined `LLN0`; writing `LLN1` fails the load. `SampledValueControl` must carry `SmvOpts`. `SmvOpts` decides sampled-value optional fields: from 2007, omitted `sampleSynchronized` still includes smpSynch, and writing false fails the load; `synchSourceId` writes gmIdentity from Ed2.1; `security=true` or unknown attributes fail the load; deprecated `timestamp=true` is still treated as refrTm. `LogControl reasonCode` writes log optional fields; if omitted, the schema default is true. `LogControl` `ldInst`/`prefix`/`lnClass`/`lnInst` attach the log to the target logical node; if omitted, the control block's own LN is used. Mismatched `ldInst` or target LN fails the load. `rptID`, `appID`, and `smvID` must be 1 to 129 visible ASCII characters. `Inputs` must have at least one `ExtRef`. Optional `apRef`/`ldInst`/`prefix`/`lnClass`/`lnInst` on control-block `IEDName`, and the same optional attributes on `LogControl`, must follow schema characters from 2007. An MMS request or confirmed response that exceeds the associated negotiated PDU fails and is not truncated. IED must carry name. AccessPoint must carry name. Server must carry Authentication. LNodeType / DOType / DAType / EnumType ids cannot be duplicated. Duplicate LDevice, DO, DA, BDA, and control-block names fail the load. A report control block must carry OptFields. Illegal boolean values in TrgOps / OptFields fail the load; if TrgOps is written, gi defaults to true; OptFields bufOvfl defaults to true. ConnectedAP loads IP, IP-SUBNET, IP-GATEWAY, and the MMS port. GSE/SMV VLAN-OUTER writes the QinQ outer VLAN. Each LDevice must have exactly one LN0. GSEControl must carry appID; SampledValueControl must carry smvID, smpRate, and nofASDU. confRev must be greater than 0. R-GOOSE/R-SV with Protocol fail the load. SmvOpts sampleSynchronized may be only true. In Services, GOOSE, SMVsc, ConfReportControl, ConfLogControl, ConfDataSet, and DynDataSet must carry max; counts or data-set members above the declared limit fail the load or CreateDataSet. DA, BDA, and SDO `count` may be a number or a sibling integer attribute name; array length is taken from template Val, and instance DAI may override. Array elements on the model tree are named by decimal index and are not checked against attribute-name characters. Unmatched names, or attributes that are not integers, fail the load. DA/BDA Val in DataTypeTemplates is the initial value; DAI Val may override. SG initial values are written into each group; Val `sGroup` writes only the specified group. `Log` under LN creates the corresponding log; duplicate Log names fail the load. If Services is written, `nameLength` (default 32) limits IED, AccessPoint, LDevice inst, LN, DO, DA, data set, control block, and log names; names that are too long fail the load. If Services is omitted, from 2007 schema still applies: DO at most 12, SDO/DA/BDA at most 60, data-set, control-block, and log names at most 32, IED and LDevice at most 64, prefix at most 11, LN inst 1 to 12 digits; from Ed2.1, AccessPoint at most 32. CreateDataSet data-set names follow the same limits. From 2007, names must also follow schema characters: DO must start with an uppercase letter and cannot contain an underscore; SDO and extended DA/BDA must start with a lowercase letter, except predefined DA such as `T`/`Oper`; IED, data-set, control-block, and log names must start with a letter; an IED name cannot be `None`. Wrong characters fail the load. `ConfSigRef max` limits ExtRef count in Inputs; exceeding it fails the load. DA/SDO fc must be SCL `tFCEnum`; writing `BR` fails the load. DOType cdc must be 1 to 5 letters. `bType="PhyComAddr"` with omitted type expands to Addr, PRIORITY, VID, APPID. `SupSubscription` maxGo/maxSv limit GOOSE/SMV subscription counts. FCDA fc must be `tFCEnum`. From 2007, IED/LD/LN names in FCDA, ClientLN, and ExtRef must also follow schema characters. FCDA and ExtRef `doName` must match `tFullDOName`, and `daName` must match `tFullAttributeName`; `(ix)` in the path selects an array element. SCL must carry `Header` and `Header@id` must be non-empty; `nameStructure` may be only `IEDName`. IED/AP names on control-block `IEDName`, Association, and ConnectedAP must also follow schema characters. `associationID` may contain only letters and digits and cannot be duplicated. IED names in the same file, and AccessPoint names under the same IED, cannot be duplicated. `GOOSESecurity`/`SMVSecurity` under AccessPoint are loaded against the schema; 62351-6 signatures are enabled with `iec_goose_set_sec` / `iec_sv_set_sec`. `Header@id` and FileHandling ftp/ftps can be read through the model API. DOI names under the same LN, SDI/DAI (name+ix) under the same DOI/SDI, `sGroup` of the same DAI, and `ord` of the same EnumType cannot be duplicated. From 2007, DOI names follow `tDataName`, and SDI/DAI names follow `tAttributeNameEnum`. Non-numeric `ix` fails the load. If Header carries `History`, it must have `Hitem`, and version+revision cannot be duplicated. SubNetwork names in Communication, ConnectedAP of the same subnet, and GSE/SMV of the same ConnectedAP cannot be duplicated. In DataTypeTemplates, LNodeType must have at least one DO, and DO names of the same type cannot be duplicated; DOType DA/SDO names cannot be duplicated; DAType must have at least one BDA, and BDA names cannot be duplicated; EnumType must have at least one EnumVal. Unused types are also checked. IED `engRight` may be only `full`/`fix`/`dataflow`. AccessPoint `router`/`clock`/`kdc` must be boolean. `ServerAt` must carry `apName` and point to an AccessPoint of this IED. An IED must have at least one AccessPoint. `KDC` must carry `iedName` and `apName`. Each service element in the same `Services` may appear only once. If `ConfDataSet`/`DynDataSet` `maxAttributes` is written, it must be greater than 0. Type `id` must be 1 to 255 non-whitespace characters. Illegal boolean `noIctBinding` and `TimeSyncProt` on `ClientServices` fail the load. `ClientServices` may contain only `TimeSyncProt` and `McSecurity`, each at most once. `SettingGroups` `SGEdit`/`ConfSG` each at most once. The same IED may have only one `Services`. AccessPoint may choose only one of `Server`, `ServerAt`, and `LN`. Every IED in the file is checked for structure and names, not only the one being loaded. `Header`, `Communication`, and `DataTypeTemplates` each at most once. `Server` may have only one `Authentication`. ConnectedAP `iedName`/`apName` must point to an IED and AccessPoint in the file. If IED `originalSclVersion`/`originalSclRevision`/`originalSclRelease` is written, it must follow schema. On load, SCL version is read first, then template characters are checked. `ReportControl` `OptFields`/`RptEnabled`/`TrgOps`, `LogControl` `TrgOps`, `SampledValueControl` `SmvOpts`, subnet `BitRate`, `ConnectedAP`/`GSE`/`SMV` `Address`, and GSE `MinTime`/`MaxTime` each at most once. After SCL is loaded, only a logical device with `SettingControl` exposes `LLN0$SP$SGCB`; SCL without SettingControl does not expose SGCB. An empty model still exposes SGCB with the default of 1 group. On SCL load, logical-device slots are reserved first by LDevice count; control-block logical-device pointers remain valid after later logical devices are loaded. Log names in the same logical device cannot be duplicated; different logical devices may both be named `LLN0`. Data-set names cannot be duplicated within the same LN; different LNs may share a name. Control-block `datSet` must point to a data set of this LN. `DataSet` must have at least one `FCDA`. FCDA entries that point to the same data in the same data set cannot be duplicated. One LN may have only one `Inputs`. ClientLN of the same `RptEnabled` cannot be duplicated. IEDName of the same GOOSE or sampled-value control block cannot be duplicated. GSE APPID may be only 0000–3FFF; SMV APPID may be only 4000–7FFF. Destination MAC of GOOSE and sampled-value control blocks in the same model cannot be duplicated. `Address` must have at least one `P`; `P@type` of the same Address cannot be duplicated. `P@type` must be a predefined name or an extension; `MAC-Address` must be 17 uppercase hex digits separated by hyphens; `APPID` must be 4 uppercase hex digits; `VLAN-ID` must be 3 uppercase hex digits. OSI selectors must be uppercase hex of even length. IPv6 must be 8 groups of lowercase hex. ConnectedAP `redProt` may be only `none`/`hsr`/`prp`/`rstp`. `PhysConn@type` must be `Connection`/`RedConn` or an extension. If SMVSettings is written, listing `SamplesPerSec` requires `samplesPerSec=true` at the same time; control-block `synchSourceId=true` requires `synchSrcId=true` at the same time. `ConfLNs` `fixPrefix`/`fixLnInst` and SMVSettings `samplesPerSec`/`pdcTimeStamp`/`synchSrcId` can be read through the model API. `SettingControl` must carry `numOfSGs`. LN0 must carry `lnClass` and `inst`. `Server` must have at least one `LDevice`. If `Communication` is written, there must be at least one `SubNetwork`, and each subnet must have at least one `ConnectedAP`. `DataTypeTemplates` must have at least one `LNodeType` and one `DOType`. `ConfReportControl max` is counted by expanded report instances. `maxBuf` is the BRCB instance limit and cannot be greater than max; if omitted, it follows max. BRCB buffer slots are fixed at 256. If ReportSettings / LogSettings / GSESettings / SMVSettings is written and any item is Fix (including cbName, which defaults to Fix), the corresponding control-block count must equal the declared max, with no empty slots left for a configuration tool to add or remove. If Services is written and Communication carries an IPv6 address, `CommProt ipv6=true` is required. `FileHandling` that enables only ftp/ftps and not mms fails the load. `ClientServices` gsse/rGOOSE/rSV fail the load. McSecurity on GSESettings/SMVSettings/ClientServices is loaded against the schema. On-wire signatures and APDU encryption are enabled with iec_goose_set_sec / iec_sv_set_sec; IEC_SEC_AES_GCM_128 encrypts the APDU. `nameLength` may be only 32 or 64 to 255. `ConfSigRef`, `RedProt`, `TimeSyncProt`, and GSE/SMV `kdaParticipant` can be read through the model API. `ConfSigRef max` written as 0 fails the load. A TCP host name that exceeds the buffer fails and is not truncated. Unregistered element names fail the load. If `ClientServices` is written: GOOSE subscription ExtRef cannot exist unless `goose` is enabled, and SMV subscription ExtRef cannot exist unless `sv` is enabled; if `maxGOOSE` / `maxSMV` / `maxAttributes` is declared, subscription counts or total ExtRef count above the limit fail the load. If `ClientServices` is omitted, subscriptions are not constrained by these bits and limits.

```c
int iec_model_load_file(IecModel *model, const char *path);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `path` | in | `const char *` | SCL file path in the OS local encoding; on Linux this is usually UTF-8. An absolute path is recommended. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror. Type or instance mismatch is `IEC_ERR_PARSE`. Reloading the same model is `IEC_ERR_STATE`. On load failure the model is restored to empty.

</details>

<a id="fn-iec_model_load_memory"></a>
<details>
<summary><code>iec_model_load_memory</code> — Load a model from SCL text in memory</summary>

Load a model from SCL text in memory. Only the first AccessPoint with a Server of the first IED is loaded. Type, DOI/SDI, ExtRef, Enum names, and DA trigger-option checks are the same as `iec_model_load_file`. Reloading the same model returns `IEC_ERR_STATE`. On load failure the model is restored to empty. SCL body must be valid UTF-8 and cannot contain a 0 byte. Unregistered element names fail the load. If `ClientServices` is written, goose/sv bits and maxGOOSE / maxSMV / maxAttributes checks are the same as `iec_model_load_file`.

```c
int iec_model_load_memory(IecModel *model, const char *xml, size_t len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `xml` | in | `const char *` | SCL text in memory; need not be 0-terminated. |
| `len` | in | `size_t` | Byte length. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_model_load_file_ied"></a>
<details>
<summary><code>iec_model_load_file_ied</code> — Load a specified IED and AccessPoint from an SCL file</summary>

Load a specified IED and AccessPoint from an SCL file. If `ied` / `ap` is null or empty, the first is used. If the matching IED or AccessPoint with a Server is not found, returns `IEC_ERR_PARSE`. Reloading the same model returns `IEC_ERR_STATE`. On load failure the model is restored to empty.

```c
int iec_model_load_file_ied(IecModel *model, const char *path, const char *ied, const char *ap);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `path` | in | `const char *` | SCL file path. |
| `ied` | in | `const char *` | IED name; empty means the first. |
| `ap` | in | `const char *` | AccessPoint name; empty means the first AccessPoint with a Server of that IED. |

**Returns:** IEC_OK(0) on success; file failure IEC_ERR_IO; mismatch IEC_ERR_PARSE; already loaded IEC_ERR_STATE.

</details>

<a id="fn-iec_model_load_memory_ied"></a>
<details>
<summary><code>iec_model_load_memory_ied</code> — Load a specified IED and AccessPoint from SCL in memory</summary>

Load a specified IED and AccessPoint from SCL in memory. Parameter meanings are the same as `iec_model_load_file_ied`. Reloading the same model returns `IEC_ERR_STATE`. On load failure the model is restored to empty.

```c
int iec_model_load_memory_ied(IecModel *model, const char *xml, size_t len, const char *ied, const char *ap);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `xml` | in | `const char *` | SCL text. |
| `len` | in | `size_t` | Byte length. |
| `ied` | in | `const char *` | IED name; empty means the first. |
| `ap` | in | `const char *` | AccessPoint name; empty means the first AccessPoint with a Server. |

**Returns:** IEC_OK(0) on success; mismatch IEC_ERR_PARSE; already loaded IEC_ERR_STATE.

</details>

<a id="fn-iec_scl_ied_names"></a>
<details>
<summary><code>iec_scl_ied_names</code> — List every IED name in SCL text</summary>

List every IED name in SCL text, one per line. Does not load a model. If the buffer cannot hold the result, returns `IEC_ERR_ARG` and does not truncate.

```c
int iec_scl_ied_names(const char *xml, size_t len, char *buf, size_t cap);
```

</details>

<a id="fn-iec_scl_ap_names"></a>
<details>
<summary><code>iec_scl_ap_names</code> — List AccessPoint names of one IED</summary>

List AccessPoint names of one IED. Empty `ied` means the first IED. If the IED is not found, returns `IEC_ERR_NOT_FOUND`.

```c
int iec_scl_ap_names(const char *xml, size_t len, const char *ied, char *buf, size_t cap);
```

</details>

<a id="fn-iec_scl_ied_names_file"></a>
<details>
<summary><code>iec_scl_ied_names_file</code> — List IED names from an SCL file</summary>

List every IED name from an SCL file, one per line.

```c
int iec_scl_ied_names_file(const char *path, char *buf, size_t cap);
```

</details>

<a id="fn-iec_scl_ap_names_file"></a>
<details>
<summary><code>iec_scl_ap_names_file</code> — List AccessPoint names from an SCL file</summary>

List AccessPoint names of one IED from an SCL file. Empty `ied` means the first IED.

```c
int iec_scl_ap_names_file(const char *path, const char *ied, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_domain_count"></a>
<details>
<summary><code>iec_model_domain_count</code> — Logical-device count (MMS domain count)</summary>

Logical-device count (MMS domain count).

```c
int iec_model_domain_count(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |

**Returns:** Logical-device count. If SCL Services does not enable GetDirectory, returns 0. If Services is omitted, the service is open.

</details>

<a id="fn-iec_model_domain_name"></a>
<details>
<summary><code>iec_model_domain_name</code> — MMS domain at index, starting at 0</summary>

MMS domain at index, starting at 0.

```c
const char *iec_model_domain_name(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Logical-device index, starting at 0. |

**Returns:** Domain name; out of range or empty model returns NULL.

</details>

<a id="fn-iec_model_ln_count"></a>
<details>
<summary><code>iec_model_ln_count</code> — Logical-node count under a specified logical device</summary>

Logical-node count under a specified logical device. Null or empty `domain` means the first LD. Used together with `iec_model_ln_at`.

```c
int iec_model_ln_count(const IecModel *model, const char *domain);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain or LD inst; may be null. |

**Returns:** Logical-node count; empty model or LD not found returns 0.

</details>

<a id="fn-iec_model_ln_at"></a>
<details>
<summary><code>iec_model_ln_at</code> — Logical node at index, starting at 0</summary>

Logical node at index. Null or empty `domain` means the first LD. Out of range returns NULL.

```c
IecNode *iec_model_ln_at(IecModel *model, const char *domain, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain or LD inst; may be null. |
| `index` | in | `int` | Logical-node index, starting at 0. |

**Returns:** Logical node; out of range, empty model, or LD not found returns NULL.

</details>

<a id="fn-iec_model_dataset_count"></a>
<details>
<summary><code>iec_model_dataset_count</code> — Data-set count under a specified logical device</summary>

Data-set count under a specified logical device. Null or empty `domain` means the first LD. Used together with `iec_model_dataset_item`.

```c
int iec_model_dataset_count(const IecModel *model, const char *domain);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain or LD inst; may be null. |

**Returns:** Data-set count; empty model or LD not found returns 0. If SCL Services does not enable GetDirectory, returns 0. If Services is omitted, the service is open.

</details>

<a id="fn-iec_model_dataset_item"></a>
<details>
<summary><code>iec_model_dataset_item</code> — MMS name LN$name of the data set at index</summary>

Write the data set at index as an MMS object name, such as `LLN0$dsMeas`. Null or empty `domain` means the first LD.

```c
int iec_model_dataset_item(const IecModel *model, const char *domain, int index, char *item, size_t cap);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain or LD inst; may be null. |
| `index` | in | `int` | Data-set index, starting at 0. |
| `item` | out | `char *` | Writes `LN$name`. |
| `cap` | in | `size_t` | item buffer capacity. |

**Returns:** IEC_OK(0) on success; not found `IEC_ERR_NOT_FOUND`; null argument or buffer too small `IEC_ERR_ARG`. If SCL Services does not enable GetDirectory, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

</details>

<a id="fn-iec_model_dataset_member_count"></a>
<details>
<summary><code>iec_model_dataset_member_count</code> — Data-set member count</summary>

Data-set member count. `item` is of the form `LLN0$dsMeas`. Null or empty `domain` means the first LD.

```c
int iec_model_dataset_member_count(const IecModel *model, const char *domain, const char *item);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain or LD inst; may be null. |
| `item` | in | `const char *` | Data-set MMS name `LN$name`. |

**Returns:** Member count; data set not found or empty model returns 0. If SCL Services does not enable DataSetDirectory, returns 0. If Services is omitted, the service is open.

</details>

<a id="fn-iec_model_dataset_member_at"></a>
<details>
<summary><code>iec_model_dataset_member_at</code> — Data-set member node at index</summary>

Data-set member at index. `item` is of the form `LLN0$dsMeas`. Out of range returns NULL.

```c
IecNode *iec_model_dataset_member_at(IecModel *model, const char *domain, const char *item, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain or LD inst; may be null. |
| `item` | in | `const char *` | Data-set MMS name `LN$name`. |
| `index` | in | `int` | Member index, starting at 0. |

**Returns:** Member node; out of range or data set not found returns NULL. If SCL Services does not enable DataSetDirectory, returns NULL. If Services is omitted, the service is open.

</details>

<a id="fn-iec_model_dataset_dynamic"></a>
<details>
<summary><code>iec_model_dataset_dynamic</code> — Non-zero means a deletable data set created by CreateDataSet</summary>

Ask whether this data set was created by CreateDataSet. SCL-loaded data sets return 0; not found or empty model also returns 0. Null `domain` means the first LD.

```c
int iec_model_dataset_dynamic(const IecModel *model, const char *domain, const char *item);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain or LD inst; may be null. |
| `item` | in | `const char *` | Data-set MMS name `LN$name`. |

**Returns:** 1 deletable; 0 static or not found. If SCL Services does not enable DataSetDirectory, returns 0. If Services is omitted, the service is open.

</details>

<a id="fn-iec_model_conf_ds_max"></a>
<details>
<summary><code>iec_model_conf_ds_max</code> — Read ConfDataSet max</summary>

If Services or ConfDataSet is omitted, returns `0xffffffff`.

```c
uint32_t iec_model_conf_ds_max(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** ConfDataSet max; empty model returns 0.

</details>

<a id="fn-iec_model_conf_ds_attr"></a>
<details>
<summary><code>iec_model_conf_ds_attr</code> — Read ConfDataSet maxAttributes</summary>

If this attribute is omitted, returns `0xffffffff`.

```c
uint32_t iec_model_conf_ds_attr(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** maxAttributes; empty model returns 0.

</details>

<a id="fn-iec_model_dyn_ds_max"></a>
<details>
<summary><code>iec_model_dyn_ds_max</code> — Read DynDataSet max</summary>

If DynDataSet is omitted, returns `0xffffffff`. CreateDataSet cannot exceed this count; if omitted, this library still caps at 256.

```c
uint32_t iec_model_dyn_ds_max(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** DynDataSet max; empty model returns 0.

</details>

<a id="fn-iec_model_dyn_ds_attr"></a>
<details>
<summary><code>iec_model_dyn_ds_attr</code> — Read DynDataSet maxAttributes</summary>

If this attribute is omitted, returns `0xffffffff`. If CreateDataSet omits it, members are still capped at 256.

```c
uint32_t iec_model_dyn_ds_attr(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** maxAttributes; empty model returns 0.

</details>

<a id="fn-iec_model_conf_ds_modify"></a>
<details>
<summary><code>iec_model_conf_ds_modify</code> — Read ConfDataSet modify</summary>

If Services is omitted, or ConfDataSet is written without modify, returns 1. If Services is written without ConfDataSet, returns 0. Empty model returns 0.

```c
int iec_model_conf_ds_modify(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means preconfigured data-set members may be changed; empty model returns 0. When 0, `iec_model_dataset_modify` returns `IEC_ERR_STATE`.

</details>

<a id="fn-iec_model_rpt_max"></a>
<details>
<summary><code>iec_model_rpt_max</code> — Read ConfReportControl max</summary>

If Services or ConfReportControl is omitted, returns `0xffffffff`. The count is by expanded report instances, including `RptEnabled max`.

```c
uint32_t iec_model_rpt_max(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** ConfReportControl max; empty model returns 0.

</details>

<a id="fn-iec_model_rpt_max_buf"></a>
<details>
<summary><code>iec_model_rpt_max_buf</code> — Read ConfReportControl maxBuf</summary>

If maxBuf is omitted, returns `0xffffffff`; in that case the BRCB instance limit follows ConfReportControl max. maxBuf is the BRCB instance count and cannot be greater than max. Writing 0 when the model has buffered reports fails the load. Buffer slots are allocated as 1024 entries.

```c
uint32_t iec_model_rpt_max_buf(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** maxBuf; empty model returns 0.

</details>

<a id="fn-iec_model_rpt_buf_conf"></a>
<details>
<summary><code>iec_model_rpt_buf_conf</code> — Read ConfReportControl bufConf</summary>

If omitted, returns 0.

```c
int iec_model_rpt_buf_conf(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means bufConf is declared; empty model returns 0.

</details>

<a id="fn-iec_model_sv_delivery_conf"></a>
<details>
<summary><code>iec_model_sv_delivery_conf</code> — Read SMVsc deliveryConf</summary>

If omitted, returns 0.

```c
int iec_model_sv_delivery_conf(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means deliveryConf is declared; empty model returns 0.

</details>

<a id="fn-iec_model_sg_conf_resv"></a>
<details>
<summary><code>iec_model_sg_conf_resv</code> — Read ConfSG resvTms</summary>

If omitted, returns 0. If Services is written, a client may write SGCB.ResvTms only when SGEdit or ConfSG declares resvTms.

```c
int iec_model_sg_conf_resv(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means ConfSG enables resvTms; empty model returns 0.

</details>

<a id="fn-iec_model_comm_ipv6"></a>
<details>
<summary><code>iec_model_comm_ipv6</code> — Read CommProt ipv6</summary>

If CommProt is omitted, returns 0. If Services is written and Communication carries an IPv6 address, `CommProt ipv6=true` is required; otherwise the load fails.

```c
int iec_model_comm_ipv6(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means IPv6 support is declared; empty model returns 0.

</details>

<a id="fn-iec_model_file_ftp"></a>
<details>
<summary><code>iec_model_file_ftp</code> — Read FileHandling ftp</summary>

If FileHandling or this attribute is omitted, returns 0. This library does not implement FTP; it only records the declaration.

```c
int iec_model_file_ftp(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means ftp is declared; empty model returns 0.

</details>

<a id="fn-iec_model_file_ftps"></a>
<details>
<summary><code>iec_model_file_ftps</code> — Read FileHandling ftps</summary>

If FileHandling or this attribute is omitted, returns 0. This library does not implement FTPS; it only records the declaration.

```c
int iec_model_file_ftps(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means ftps is declared; empty model returns 0.

</details>

<a id="fn-iec_model_client_services"></a>
<details>
<summary><code>iec_model_client_services</code> — Read ClientServices capability bits</summary>

If ClientServices is omitted, returns 0. Bits are `IEC_CLI_*`. If `gsse`, `rGOOSE`, or `rSV` is true, the load fails. McSecurity is loaded against the schema. On-wire signatures and APDU encryption are enabled with `iec_goose_set_sec` / `iec_sv_set_sec`; `IEC_SEC_AES_GCM_128` encrypts the APDU. If ClientServices is written, GOOSE ExtRef cannot be subscribed unless goose is enabled, and SMV ExtRef cannot be subscribed unless sv is enabled; `iec_goose_apply` / `iec_sv_apply` also reject according to these two bits.

```c
uint32_t iec_model_client_services(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Bitwise OR of `IEC_CLI_*`; empty model returns 0.

</details>

<a id="fn-iec_model_client_max_attr"></a>
<details>
<summary><code>iec_model_client_max_attr</code> — Read ClientServices maxAttributes</summary>

If this attribute is omitted, returns `0xffffffff`. If this attribute is written, ExtRef count in Inputs above the limit fails the load.

```c
uint32_t iec_model_client_max_attr(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** maxAttributes; empty model returns 0.

</details>

<a id="fn-iec_model_client_max_reports"></a>
<details>
<summary><code>iec_model_client_max_reports</code> — Read ClientServices maxReports</summary>

If this attribute is omitted, returns `0xffffffff`.

```c
uint32_t iec_model_client_max_reports(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** maxReports; empty model returns 0.

</details>

<a id="fn-iec_model_client_max_goose"></a>
<details>
<summary><code>iec_model_client_max_goose</code> — Read ClientServices maxGOOSE</summary>

If this attribute is omitted, returns `0xffffffff`. If this attribute is written, GOOSE subscription ExtRef count above the limit fails the load. Empty `serviceType` is counted as GOOSE.

```c
uint32_t iec_model_client_max_goose(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** maxGOOSE; empty model returns 0.

</details>

<a id="fn-iec_model_client_max_smv"></a>
<details>
<summary><code>iec_model_client_max_smv</code> — Read ClientServices maxSMV</summary>

If this attribute is omitted, returns `0xffffffff`. If this attribute is written, SMV subscription ExtRef count above the limit fails the load.

```c
uint32_t iec_model_client_max_smv(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** maxSMV; empty model returns 0.

</details>

<a id="fn-iec_model_sub_goose_max"></a>
<details>
<summary><code>iec_model_sub_goose_max</code> — Read SupSubscription maxGo</summary>

If SupSubscription is omitted, returns `0xffffffff`.

```c
uint32_t iec_model_sub_goose_max(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** maxGo; empty model returns 0.

</details>

<a id="fn-iec_model_sub_sv_max"></a>
<details>
<summary><code>iec_model_sub_sv_max</code> — Read SupSubscription maxSv</summary>

If SupSubscription is omitted, returns `0xffffffff`.

```c
uint32_t iec_model_sub_sv_max(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** maxSv; empty model returns 0.

</details>

<a id="fn-iec_model_sigref_max"></a>
<details>
<summary><code>iec_model_sigref_max</code> — Read ConfSigRef max</summary>

If ConfSigRef is omitted, returns `0xffffffff`. If written, `max` must be greater than 0.

```c
uint32_t iec_model_sigref_max(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** ConfSigRef max; empty model returns 0.

</details>

<a id="fn-iec_model_red_prot"></a>
<details>
<summary><code>iec_model_red_prot</code> — Read RedProt bits</summary>

If RedProt is omitted, returns 0. Bits are `IEC_RED_HSR`, `IEC_RED_PRP`, `IEC_RED_RSTP`.

```c
uint32_t iec_model_red_prot(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Bitwise OR of RedProt; empty model returns 0.

</details>

<a id="fn-iec_model_time_sync"></a>
<details>
<summary><code>iec_model_time_sync</code> — Read TimeSyncProt bits</summary>

If TimeSyncProt is omitted, returns 0. If this element is written, `sntp` defaults to true. Bits are `IEC_TSYNC_*`. This library does not implement SNTP; it only records the declaration.

```c
uint32_t iec_model_time_sync(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Bitwise OR of TimeSyncProt; empty model returns 0.

</details>

<a id="fn-iec_model_goose_kda"></a>
<details>
<summary><code>iec_model_goose_kda</code> — Read GSESettings kdaParticipant</summary>

If GSESettings or this attribute is omitted, returns 0.

```c
int iec_model_goose_kda(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means declared as a KDA participant; empty model returns 0.

</details>

<a id="fn-iec_model_sv_kda"></a>
<details>
<summary><code>iec_model_sv_kda</code> — Read SMVSettings kdaParticipant</summary>

If SMVSettings or this attribute is omitted, returns 0.

```c
int iec_model_sv_kda(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means declared as a KDA participant; empty model returns 0.

</details>

<a id="fn-iec_model_log_max"></a>
<details>
<summary><code>iec_model_log_max</code> — Read ConfLogControl max</summary>

If omitted, returns `0xffffffff`.

```c
uint32_t iec_model_log_max(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** ConfLogControl max; empty model returns 0.

</details>

<a id="fn-iec_model_goose_max"></a>
<details>
<summary><code>iec_model_goose_max</code> — Read GOOSE max</summary>

If omitted, returns `0xffffffff`.

```c
uint32_t iec_model_goose_max(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** GOOSE max; empty model returns 0.

</details>

<a id="fn-iec_model_sv_max"></a>
<details>
<summary><code>iec_model_sv_max</code> — Read SMVsc max</summary>

If omitted, returns `0xffffffff`.

```c
uint32_t iec_model_sv_max(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** SMVsc max; empty model returns 0.

</details>

<a id="fn-iec_model_name_length"></a>
<details>
<summary><code>iec_model_name_length</code> — Read Services nameLength</summary>

If Services is omitted, returns 0, meaning names are not limited by nameLength. If Services is written without nameLength, the default is 32. The 2007 schema allows only 32 or 64 to 255; writing 33 to 63 or above 255 fails the load.

```c
uint16_t iec_model_name_length(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** nameLength; empty model returns 0.

</details>

<a id="fn-iec_model_conf_ln_fix_prefix"></a>
<details>
<summary><code>iec_model_conf_ln_fix_prefix</code> — Read ConfLNs fixPrefix</summary>

If ConfLNs is omitted, returns 0.

```c
int iec_model_conf_ln_fix_prefix(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means prefix is fixed; empty model returns 0.

</details>

<a id="fn-iec_model_conf_ln_fix_inst"></a>
<details>
<summary><code>iec_model_conf_ln_fix_inst</code> — Read ConfLNs fixLnInst</summary>

If ConfLNs is omitted, returns 0.

```c
int iec_model_conf_ln_fix_inst(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means LN inst is fixed; empty model returns 0.

</details>

<a id="fn-iec_model_sv_samples_per_sec"></a>
<details>
<summary><code>iec_model_sv_samples_per_sec</code> — Read SMVSettings samplesPerSec</summary>

If SMVSettings is omitted, returns 0. Listing `SamplesPerSec` without writing this attribute as true fails the load.

```c
int iec_model_sv_samples_per_sec(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means samples-per-second is supported; empty model returns 0.

</details>

<a id="fn-iec_model_sv_pdc_timestamp"></a>
<details>
<summary><code>iec_model_sv_pdc_timestamp</code> — Read SMVSettings pdcTimeStamp</summary>

If SMVSettings is omitted, returns 0.

```c
int iec_model_sv_pdc_timestamp(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means a PDC timestamp is present; empty model returns 0.

</details>

<a id="fn-iec_model_sv_synch_src_id"></a>
<details>
<summary><code>iec_model_sv_synch_src_id</code> — Read SMVSettings synchSrcId</summary>

If SMVSettings is omitted, returns 0. If SMVSettings is written, control-block `synchSourceId=true` requires this attribute to be true; otherwise the load fails.

```c
int iec_model_sv_synch_src_id(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means a synchronization source identifier is present; empty model returns 0.

</details>

<a id="fn-iec_model_sv_rate_count"></a>
<details>
<summary><code>iec_model_sv_rate_count</code> — SMVSettings sample-rate entry count</summary>

If SMVSettings is omitted, returns 0.

```c
int iec_model_sv_rate_count(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Entry count; empty model returns 0.

</details>

<a id="fn-iec_model_sv_rate_at"></a>
<details>
<summary><code>iec_model_sv_rate_at</code> — Sample rate at index</summary>

`kind` may be null. Writes 0 for SmpRate, 1 for SamplesPerSec, 2 for SecPerSamples.

```c
int iec_model_sv_rate_at(const IecModel *model, int index, uint32_t *rate, int *kind);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | Starting at 0. |
| `rate` | out | `uint32_t *` | Sample-rate value. |
| `kind` | out | `int *` | Kind; may be null. |

**Returns:** IEC_OK(0) on success; out of range or null pointer is `IEC_ERR_ARG`.

</details>

<a id="fn-iec_model_cb_setting"></a>
<details>
<summary><code>iec_model_cb_setting</code> — Read control-block Settings</summary>

`kind` is `IEC_CBSET_RPT_*` / `LOG_*` / `GO_*` / `SV_*`. Returns `IEC_CBSET_DYN`, `CONF`, or `FIX`. If SCL omits the corresponding `ReportSettings` / `LogSettings` / `GSESettings` / `SMVSettings`, returns -1; MMS still locks while enabled. After Settings is written: Fix rejects a client changing that attribute; Conf rejects while the control block is enabled; Dyn allows online change. IED-side setters are not gated by Settings.

```c
int iec_model_cb_setting(const IecModel *model, int kind);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `kind` | in | `int` | `IEC_CBSET_*`. |

**Returns:** 0/1/2; undeclared, empty model, or illegal kind is -1.

</details>

<a id="fn-iec_model_dataset_create"></a>
<details>
<summary><code>iec_model_dataset_create</code> — IED-side CreateDataSet</summary>

Create a dynamic data set on the IED, using the same rules as client CreateDataSet. `item` is of the form `LN$name`. `members` is `nmem` MMS member names; at least one member is required. If the same name already exists, or the dynamic data-set count has reached DynDataSet max, returns `IEC_ERR_STATE`. If DynDataSet max is omitted, the cap is 256. Member count of 0, exceeding DynDataSet maxAttributes, or from 2007 a data-set name longer than 32, or longer than Services nameLength, returns `IEC_ERR_ARG`. If maxAttributes is omitted, members are capped at 256. The same member appearing twice also returns `IEC_ERR_ARG`.

```c
int iec_model_dataset_create(IecModel *model, const char *domain, const char *item,
                            const char *const *members, int nmem);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain or LD inst; null means the first LD. |
| `item` | in | `const char *` | Data-set MMS name `LN$name`. |
| `members` | in | `const char *const *` | Array of member MMS names; cannot be null. |
| `nmem` | in | `int` | Member count; at least 1. |

**Returns:** `IEC_OK` on success; bad argument `IEC_ERR_ARG`; LD/LN/member not found `IEC_ERR_NOT_FOUND`; same name already exists `IEC_ERR_STATE`.

</details>

<a id="fn-iec_model_dataset_delete"></a>
<details>
<summary><code>iec_model_dataset_delete</code> — IED-side DeleteDataSet</summary>

Only data sets created by CreateDataSet can be deleted. SCL-loaded data sets, or data sets still referenced by reports, GOOSE, sampled values, or logs, return `IEC_ERR_STATE`.

```c
int iec_model_dataset_delete(IecModel *model, const char *domain, const char *item);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain or LD inst; null means the first LD. |
| `item` | in | `const char *` | Data-set MMS name `LN$name`. |

**Returns:** `IEC_OK` on success; empty model `IEC_ERR_ARG`; not found `IEC_ERR_NOT_FOUND`; static or still referenced `IEC_ERR_STATE`.

</details>

<a id="fn-iec_model_dataset_modify"></a>
<details>
<summary><code>iec_model_dataset_modify</code> — IED-side change of preconfigured data-set members</summary>

Change a preconfigured data set loaded from SCL. `members` is `nmem` MMS member names, at least 1. `ConfDataSet modify=false`, Services written without ConfDataSet, a dynamic data set, or a report/GOOSE/sampled-value/log that references it still enabled, returns `IEC_ERR_STATE`. Duplicate members or exceeding ConfDataSet maxAttributes returns `IEC_ERR_ARG`. After a successful change, ConfRev of referencing RCB/GoCB/SVCB increments by one, and the BRCB buffer is cleared.

```c
int iec_model_dataset_modify(IecModel *model, const char *domain, const char *item,
                            const char *const *members, int nmem);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain or LD inst; null means the first LD. |
| `item` | in | `const char *` | Data-set MMS name `LN$name`. |
| `members` | in | `const char *const *` | New member MMS names. |
| `nmem` | in | `int` | Member count; at least 1. |

**Returns:** `IEC_OK` on success; bad argument `IEC_ERR_ARG`; not found `IEC_ERR_NOT_FOUND`; change not allowed `IEC_ERR_STATE`.

</details>

<a id="fn-iec_model_dataset_read"></a>
<details>
<summary><code>iec_model_dataset_read</code> — IED-side GetDataSetValues</summary>

Encode each data-set member as MMS Data and write them in order into `dst`. `out_len` may be null. If SCL Services does not enable GetDataSetValue, returns `IEC_ERR_STATE`.

```c
int iec_model_dataset_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap,
                          size_t *out_len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain; null means the first LD. |
| `item` | in | `const char *` | Data-set MMS name `LN$name`. |
| `dst` | out | `uint8_t *` | Output buffer. |
| `cap` | in | `size_t` | `dst` capacity. |
| `out_len` | out | `size_t *` | Actual length; may be null. |

**Returns:** `IEC_OK` on success; bad argument `IEC_ERR_ARG`; not found `IEC_ERR_NOT_FOUND`.

</details>

<a id="fn-iec_model_dataset_write"></a>
<details>
<summary><code>iec_model_dataset_write</code> — IED-side SetDataSetValues</summary>

Write concatenated MMS Data in member order. The Data count must equal the member count; leftover data cannot remain. Each member must be one MMS Data. This is a local write; control uses client_id 0. If SCL Services does not enable SetDataSetValue, returns `IEC_ERR_STATE`.

```c
int iec_model_dataset_write(IecModel *model, const char *domain, const char *item, const uint8_t *values,
                           size_t len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain; null means the first LD. |
| `item` | in | `const char *` | Data-set MMS name `LN$name`. |
| `values` | in | `const uint8_t *` | Member MMS Data concatenated in order; may be null when `len` is 0. |
| `len` | in | `size_t` | `values` length. |

**Returns:** `IEC_OK` on success; length or TLV mismatch `IEC_ERR_ARG`; not found `IEC_ERR_NOT_FOUND`.

</details>

<a id="fn-iec_model_find"></a>
<details>
<summary><code>iec_model_find</code> — Find a node by ref (domain/LN.DO.DA)</summary>

Find a node by ref (domain/LN.DO.DA).

```c
IecNode *iec_model_find(IecModel *model, const char *ref);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO or domain/LN.DO.DA. |

**Returns:** NULL if not found.

</details>

<a id="fn-iec_model_lookup_mms"></a>
<details>
<summary><code>iec_model_lookup_mms</code> — Find a node by MMS object name LN$FC$DO$DA</summary>

Find by MMS variable name. `item` is of the form `GGIO1$ST$Ind1$stVal`; arrays may use `$0` or `(0)`. `fc` writes the second-segment functional constraint and may be null; if the buffer cannot hold the result, returns `IEC_ERR_ARG` and does not truncate. Inverse of `iec_node_mms_item`.

```c
int iec_model_lookup_mms(IecModel *model, const char *domain, const char *item, IecNode **out, char *fc, size_t fc_cap);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `domain` | in | `const char *` | MMS domain. |
| `item` | in | `const char *` | LN$FC$DO$DA. |
| `out` | out | `IecNode **` | Writes the node. |
| `fc` | out | `char *` | Writes the functional constraint; may be null. |
| `fc_cap` | in | `size_t` | fc buffer capacity. |

**Returns:** IEC_OK(0) on success; not found `IEC_ERR_NOT_FOUND`; null argument or FC buffer too small `IEC_ERR_ARG`.

</details>

<a id="fn-iec_model_names"></a>
<details>
<summary><code>iec_model_names</code> — IED-side GetNameList</summary>

`name_class` is `IEC_NAME_*`. `buf` has one name per line. Null `domain` means the first LD. Named variables include data objects, control-block names, and control-block attributes visible in the current edition, such as `LLN0$GO$gcb` and `LLN0$GO$gcb$GoEna`. If SCL Services does not enable GetDirectory, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_model_names(const IecModel *model, const char *domain, int name_class, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_server_dir"></a>
<details>
<summary><code>iec_model_server_dir</code> — IED-side GetServerDirectory</summary>

Logical-device domain names, one per line. Service bits are the same as `iec_model_names`.

```c
int iec_model_server_dir(const IecModel *model, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_ln_dir"></a>
<details>
<summary><code>iec_model_ln_dir</code> — IED-side GetLogicalDeviceDirectory</summary>

Logical-node names, one per line. If GetDirectory is not enabled, returns `IEC_ERR_STATE`.

```c
int iec_model_ln_dir(const IecModel *model, const char *domain, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_ln_objects"></a>
<details>
<summary><code>iec_model_ln_objects</code> — IED-side GetLogicalNodeDirectory</summary>

`ln` is the logical-node name; `acsi` is `IEC_LN_*`. If GetDirectory is not enabled, returns `IEC_ERR_STATE`.

```c
int iec_model_ln_objects(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_dataset_dir"></a>
<details>
<summary><code>iec_model_dataset_dir</code> — IED-side GetDataSetDirectory</summary>

`item` is `LN$name`; member MMS names, one per line. If SCL Services does not enable DataSetDirectory, returns `IEC_ERR_STATE`.

```c
int iec_model_dataset_dir(const IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_data_dir"></a>
<details>
<summary><code>iec_model_data_dir</code> — IED-side GetDataDirectory</summary>

If `item` has no `$`, lists data objects of that LN; otherwise lists first-level component names. Under control-block `DstAddress`, lists Addr, PRIORITY, VID, APPID. If a client cannot decode component names, returns `IEC_ERR_PARSE`. Data objects require DataObjectDirectory; control blocks require GetCBValues; GOOSE/SV may also use GSEDir. If not enabled, returns `IEC_ERR_STATE`.

```c
int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_data_def"></a>
<details>
<summary><code>iec_model_data_def</code> — IED-side GetDataDefinition kind short name</summary>

`kind` writes `bool`/`int`/`struct` and similar. Data objects require GetDataObjectDefinition; control blocks require GetCBValues; GOOSE/SV may also use GSEDir. If not enabled, returns `IEC_ERR_STATE`.

```c
int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap);
```

</details>

<a id="fn-iec_model_data_def_text"></a>
<details>
<summary><code>iec_model_data_def_text</code> — IED-side GetDataDefinition text</summary>

For example `struct{stVal:bool,q:bitstr,t:utc}`. If an object listed under LN cannot be found, returns `IEC_ERR_NOT_FOUND` and does not write a name without a type. Service bits are the same as `iec_model_data_def`.

```c
int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap);
```

</details>

<a id="fn-iec_model_data_read"></a>
<details>
<summary><code>iec_model_data_read</code> — IED-side GetDataValues</summary>

No `$` reads the whole LN; one `$` reads a data set; otherwise reads that object. When reading `q`, if a sibling leaf is substituted, `SOURCE_SUBSTITUTED` is set; if Ed2 and that logical device `Beh` is test, `TEST` is set. Quality in sampled-value frames is overlaid the same way. If an MMS read request carries `specificationWithResult`, the content must be a 1-byte BOOLEAN. Data reads require ReadWrite; data-set reads require GetDataSetValue; control-block reads require GetCBValues (GOOSE/SV may also use GSEDir). If not enabled, returns `IEC_ERR_STATE`.

```c
int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
```

</details>

<a id="fn-iec_model_data_write"></a>
<details>
<summary><code>iec_model_data_write</code> — IED-side SetDataValues</summary>

`values`/`len` is one MMS Data. Treated as a local write; `client_id` is 0. `stSeld` cannot be written. While an object is selected, or TimeActivatedOperate / operTimeout is pending, `ctlModel`, `sboTimeout`, `sboClass`, `operTimeout`, and `pulseConfig` cannot be written. Changing these three timeouts and `sboClass` while idle takes effect immediately for later Select and Operate. `ctlModel` may be only 0 to 4; `sboClass`/`cmdQual` may be only 0 or 1; `sboTimeout`/`operTimeout`/`onDur`/`offDur`/`numPls` cannot be negative; SCL initial values are checked the same way. Unused bits in the last data byte of a bit string must be 0. BOOLEAN content must be 1 byte. If an unsigned 32-bit INTEGER is encoded as 5 bytes, the first byte must be 0; otherwise parse fails and the value is not truncated. FLOAT32 must be 5 bytes with exponent width 8; FLOAT64 must be 9 bytes with exponent width 11. UtcTime must be 8 bytes; BinaryTime may be only 4 or 6 bytes. Unicode must be valid UTF-8 and cannot contain a 0 byte; VisibleString may contain only ISO 646 printable characters. Control-block VisibleString attributes such as RptID, DatSet, GoID, and MsvID are checked the same way. Writes of MAC, EntryID, and Octet6 (including PhyComAddr Addr) must be exactly the declared length; Octet8/Octet64 may still be shorter than the limit and are zero-padded. Local `iec_node_set_octet` does not enforce this exact length. Report OptFlds may be only 9 or 10 bits, and bit0 cannot be set; TrgOps must be 6 bits. Log and sampled-value OptFlds must be 8 bits. Data writes require ReadWrite; data-set writes require SetDataSetValue; control-block writes follow the corresponding report/GOOSE/sampled-value/log/setting-group service. If not enabled, returns `IEC_ERR_STATE`.

```c
int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
```

</details>

<a id="fn-iec_model_read_all"></a>
<details>
<summary><code>iec_model_read_all</code> — IED-side GetAllDataValues</summary>

`ln` is the logical-node name. If any data object cannot be found or encoding fails, the whole call fails; members are not skipped. If ReadWrite is not enabled, returns `IEC_ERR_STATE`.

```c
int iec_model_read_all(IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
```

</details>

<a id="fn-iec_model_all_cb"></a>
<details>
<summary><code>iec_model_all_cb</code> — List MMS names of each control-block class under that LN</summary>

If any class directory fails, the whole call fails; later classes are not dropped. If GetDirectory is not enabled, returns `IEC_ERR_STATE`.

```c
int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_all_cb_values"></a>
<details>
<summary><code>iec_model_all_cb_values</code> — IED-side GetAllCBValues</summary>

For each control block, enable or ActSG, MMS Data is written in order into `dst`. If a listed control block does not match, returns `IEC_ERR_NOT_FOUND`. If neither GetCBValues nor GSEDir is enabled, returns `IEC_ERR_STATE`. If only GSEDir is enabled, only GOOSE/SV are read.

```c
int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
```

</details>

<a id="fn-iec_model_identify"></a>
<details>
<summary><code>iec_model_identify</code> — IED-side Identify</summary>

Strings are the same as MMS Identify. Revision may include the communication-edition name. Any item may be null to skip writing it. If the destination buffer cannot hold the result, returns `IEC_ERR_ARG` and does not truncate.

```c
int iec_model_identify(const IecModel *model, char *vendor, size_t vcap, char *mdl, size_t mcap, char *rev, size_t rcap);
```

</details>

<a id="fn-iec_model_set_identify"></a>
<details>
<summary><code>iec_model_set_identify</code> — Set Identify vendor, model, and revision; too long fails and is not truncated</summary>

Write the three MMS Identify strings. A null pointer leaves that item unchanged. `vendor`/`mdl`/`revision` are at most 255; too long returns `IEC_ERR_ARG` and is not truncated. If unset, `iec61850` / `libiec61850` / library version are used. Identify response revision may also include the communication-edition name.

```c
int iec_model_set_identify(IecModel *model, const char *vendor, const char *mdl, const char *revision);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `vendor` | in | `const char *` | Vendor name; null means leave unchanged. |
| `mdl` | in | `const char *` | Model; null means leave unchanged. |
| `revision` | in | `const char *` | Revision; null means leave unchanged. |

**Returns:** IEC_OK(0) on success; too long or empty model IEC_ERR_ARG.

</details>

<a id="fn-iec_model_status"></a>
<details>
<summary><code>iec_model_status</code> — IED-side GetServerStatus</summary>

Write the current logical/physical status. Default 0, 0. `logical` / `physical` may be null.

```c
int iec_model_status(const IecModel *model, uint32_t *logical, uint32_t *physical);
```

</details>

<a id="fn-iec_model_set_status"></a>
<details>
<summary><code>iec_model_set_status</code> — IED-side change of GetServerStatus; when logical is 1, MMS writes are rejected</summary>

Change GetServerStatus logical/physical status. Values 0–3, consistent with ISO 9506. When `logical` is 1 (no-state-changes-allowed), MMS writes of data and control blocks are rejected.

```c
int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `logical` | in | `uint32_t` | Logical status 0–3. |
| `physical` | in | `uint32_t` | Physical status 0–3. |

**Returns:** IEC_OK(0) on success; out of range or empty model IEC_ERR_ARG.

</details>

<a id="fn-iec_model_ds_ref"></a>
<details>
<summary><code>iec_model_ds_ref</code> — MMS name of control-block DatSet member at index</summary>

`cb` is the control-block MMS name, such as `LLN0$GO$gcb`. Shared by GoCB / SVCB / LCB / RCB. Reading control-block attributes requires GetCBValues; GOOSE/SV may also use GSEDir. If not enabled, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf, size_t cap);
```

</details>

<a id="fn-iec_model_ds_element"></a>
<details>
<summary><code>iec_model_ds_element</code> — Index of a member in the control-block DatSet</summary>

`member` is the data-set member MMS name. `index` starts at 0. If a member cannot be formed into an MMS name, the whole lookup fails with `IEC_ERR_NOT_FOUND`; that member is not skipped. Service bits are the same as `iec_model_ds_ref`.

```c
int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member, int *index);
```

</details>

<a id="fn-iec_model_set_data_hook"></a>
<details>
<summary><code>iec_model_set_data_hook</code> — Callback on data change; null fn cancels</summary>

Callback on data change; null fn cancels.

```c
void iec_model_set_data_hook(IecModel *model, IecDataFn fn, void *user);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `fn` | in | `IecDataFn` | Data-change callback. user is passed through unchanged; node is the changed leaf; reason is IEC_TRG_*. NULL cancels. |
| `user` | in | `void *` | User pointer passed through to the callback; the library does not interpret it. |

**Returns:** None.

</details>

<a id="fn-iec_model_set_sim"></a>
<details>
<summary><code>iec_model_set_sim</code> — Turn the GOOSE/SV simulation bit on or off</summary>

Turn the GOOSE/SV simulation bit on or off.

```c
void iec_model_set_sim(IecModel *model, int enable);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `enable` | in | `int` | Non-zero turns it on. |

**Returns:** None.

</details>

<a id="fn-iec_model_sim"></a>
<details>
<summary><code>iec_model_sim</code> — Read the current simulation switch (does not consider whether the edition allows it)</summary>

Read the current simulation switch (does not consider whether the edition allows it).

```c
int iec_model_sim(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |

**Returns:** Non-zero means simulation.

</details>
