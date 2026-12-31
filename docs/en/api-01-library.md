# 1. Library info and time
[Language](../../README.md) · [中文](../api-01-library.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-1">1. Library info and time</h3>

Query library version, communication edition, short error text, UTC time, and whether this build supports TLS. To connect to an Edition 1 IED, start with `iec_client_set_edition_name` here.

<a id="fn-iec_version"></a>
<details>
<summary><code>iec_version</code> — Read this library version string (static; do not free)</summary>

Read the compiled library version, for example for logs or Identify. Returns a static string; do not free.

```c
const char *iec_version(void);
```

No parameters.

**Returns:** Static version string. Do not free.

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
<summary><code>iec_edition_*</code> — Communication edition: short names, set edition, query capabilities. Connecting to an Edition 1 IED requires <code>iec_client_set_edition_name("Ed1")</code></summary>

The same C functions change encoding and optional attributes by communication edition. Short names: `Ed1`, `Ed2`, `Ed2.1`, `Ed2.2` (latest), `compat`, `latest`.

**Editions are not backward compatible.** From Edition 2.1, GOOSE/sampled-value integers are fixed-length; from Edition 2 there is a simulation bit. Decoding an older IED frame with a newer edition fails. Optional MMS attributes in a newer edition are a superset: an older client that cannot read them treats them as absent. An empty model or empty client defaults to the latest edition `Ed2.2` (`iec_edition_latest()`). If SCL writes `version/revision/release`, SCL wins. For an Edition 1 IED you must call `iec_client_set_edition_name(client, "Ed1")`.

| Call this | What it does |
|-----------|--------------|
| `iec_edition_name` | Number → short name |
| `iec_edition_from_name` | Short name → number; unknown returns -1 |
| `iec_edition_latest` / `count` / `at` / `names` | Latest edition in this library, edition count, edition by index, short-name list |
| `iec_edition_backward_ok` | Always returns 0: the latest edition cannot automatically adapt to an older IED |
| `iec_edition_wire_compat` | Whether two editions can interoperate on the wire (same edition, or 2.1↔2.2 only) |
| `iec_model_set_edition_name` | Set edition on an empty model; after SCL is loaded, SCL still wins |
| `iec_client_set_edition_name` | Client sets the peer edition |
| `iec_model_edition_has` / `iec_client_edition_has` | Whether the current model or session has a given capability |
| `iec_model_ld_beh` / `ld_loc` / `ld_health` | Read logical-device behaviour, local/remote, and health |
| `iec_goose_set_fixed` | Force or disable fixed-length integer encoding for that GOOSE |
| `iec_comm_ready` | Self-check short names and the capability table |

| Short name | Number | SCL namespace |
|------------|--------|----------------|
| Ed1 | 1 | IEC 61850-6:2003 |
| Ed2 | 2 | IEC 61850-6:2007B |
| Ed2.1 | 21 | IEC 61850-6:2007B4 |
| Ed2.2 | 22 | IEC 61850-6:2007C5 (AMD2; elements may carry uuid; communication aligned with 2.1; default) |
| compat | 0 | Read optional attributes when present |
| latest | 22 | Same as Ed2.2 |

```c
const char *iec_edition_name(int edition);
int iec_edition_from_name(const char *name); /* accepts latest; unknown returns -1 */
int iec_edition_latest(void); /* Ed2.2 */
int iec_edition_count(void); /* 4: Ed1, Ed2, Ed2.1, Ed2.2 */
int iec_edition_at(int index); /* 0=Ed1 … 3=Ed2.2; out of range -1 */
const char *iec_edition_names(void); /* Ed1,Ed2,Ed2.1,Ed2.2 */
int iec_edition_backward_ok(void); /* always 0; latest edition cannot connect to older IEDs */
int iec_edition_mms_superset(int newer, int older);
int iec_edition_wire_compat(int a, int b); /* same edition or 2.1↔2.2 only */
int iec_model_set_edition_name(IecModel *model, const char *name);
int iec_client_set_edition_name(IecClient *client, const char *name);
int iec_client_edition_has(IecClient *client, int feat); /* compat treated as all enabled */
int iec_model_ld_beh(const IecModel *model, const char *domain); /* IEC_BEH_* */
int iec_model_ld_loc(const IecModel *model, const char *domain);
int iec_model_ld_health(const IecModel *model, const char *domain); /* IEC_HEALTH_* */
int iec_model_edition_has(const IecModel *model, int feat);
int iec_goose_set_fixed(IecModel *model, int index, int enable);
int iec_comm_ready(void); /* short-name and capability-table self-check */
```

From Ed2, `IEC_FEAT_SERVICE_TRK`: leaves with FC=SR in SCL (the LTRK class name is not hard-coded) record the last service. If CTS has `objRef`/`serviceType`/`errorCode`/`t`/`respAddCause`/`ctlNum`/`orIdent`/`orCat`/`Test`/`Check`/`ctlVal`, those fields are filled. Setting-group tracking references `LN$SP$SGCB`.

From Ed2, `IEC_FEAT_TEST_MODE`: when LLN0.Beh is off/blocked, Select and Operate are rejected; test/test-blocked accepts only Test=true; on rejects test commands. Ed1 does not block. When encoding quality in test mode, `q.test` is set.

Local `Loc=1` rejects remote control (`BLOCKED_BY_SWITCHING`); `Health=Alarm` rejects control (`BLOCKED_BY_HEALTH`). These take effect only when the SCL of that edition has the leaves.

From Ed2, `IEC_FEAT_SV_SMPMOD`: SvCB/ASDU carry SmpMod; Ed1 encoding and MMS omit it. From Ed2.1, `IEC_FEAT_SV_GMID`: ASDU may carry gmIdentity; write the 8-byte clock identity with `iec_sv_set_gmid`. Editions 1 and 2 do not have this item.

From Ed2.1, `IEC_FEAT_GOOSE_FIXED`: GOOSE TAL/stNum/sqNum/confRev/numDatSet are 4-byte INTEGER. `IEC_FEAT_SV_FIXED`: SV noASDU/smpCnt 2 bytes, confRev 4 bytes, smpSynch/smpMod 1 byte, smpRate 2 bytes. Use `iec_goose_set_fixed` / `iec_sv_set_fixed` to force or disable. A client may also write the GOOSE control-block fixed-length switch while publishing is stopped (this item exists from Edition 2.1; it cannot be changed while publishing). Identify revision includes the short name (for example `1/Ed2.1`). While publishing is stopped, min/max retransmission interval, application identifier, and destination address may be written; while sampled-value publishing is stopped, sample rate, sample identifier, sample mode, ASDU count per frame, optional fields, and destination address may be written. Changing this configuration increments the configuration revision. Time quality uses `iec_time_set_quality`. When reading a multicast sampled-value control block, Edition 1 still succeeds even though sample mode is absent. GetNameList, log, file, read/write, GetVariableAccessAttributes, and data-set requests fail if an unused top-level tag appears. GetNameList still accepts this library client's `objectClass`, domain name, and `continueAfter` encoding. Read/write still accepts this library client's variable-list encoding. A read request cannot carry both a variable list and a variable-list name; a write request must carry exactly one Data. Initiate accepts only PDU size, outstanding-request limit, nesting level, and initRequestDetail. Status may be empty, or carry only a 1-byte `extendedDerivation`. A Cancel request cannot leave a leftover fragment. When the client pages, moreFollows is read as a 1-byte BOOLEAN; a wrong length in a name list or log fails. A longer `lastModified` in a file directory is not treated as a paging flag. If a read request carries `specificationWithResult`, the content must be a 1-byte BOOLEAN. FileRead response moreFollows must likewise be 1 byte. MMS writes of MAC, EntryID, and Octet6 must be exactly the declared length. QueryLogByTime start and end must be a pair of 6-byte BinaryTime values, and no TLV may follow BinaryTime. MMS object names, file names, and log names cannot be empty. Sampled-value smpCnt exceeding 16 bits fails. ResvTms seconds converted to milliseconds cannot exceed 32-bit unsigned. If an unsigned 32-bit INTEGER is encoded as 5 bytes, the first byte must be 0; otherwise parse fails and the value is not truncated. Report OptFlds may be only 9 or 10 bits; TrgOps must be 6 bits. Log and sampled-value OptFlds must be 8 bits. SqNum and SubSeqNum exceeding 16 bits fail. When a client writes control, ctlNum may be only 0 to 255, and Check may be only the synchrocheck and interlock bits. IecCtlCmd orCat may be only 0 to 8, orIdent at most 64, and double-point ctlVal only 0 to 3. When decoding LastApplError / CommandTermination, orCat may be only 0 to 8, Error only 0 to 3, AddCause only 0 to 27, ctlNum above 255 fails, and the object reference cannot be empty and must be ISO 646. On the IED, Operate Check may be only two bits, and double-point ctlVal only 0 to 3. SettingControl resvTms seconds converted to milliseconds cannot exceed 32 bits. EnumVal ord must fit in INT32. When decoding a control information report, the object name cannot be empty and must be ISO 646. When a client reads logs, empty annotations and single-character annotations are accepted. After GetDataDefinition decodes a type description, no leftover fragment may remain. Integer type widths may be only 8, 16, 24, 32, 64, or 128. Identify vendor, model, and revision cannot be empty. GetServerStatus logical/physical may be only 0 to 3. A log-status response must carry a count. Names in GetNameList and data directories cannot be empty. A data-set directory must pair domain names with member names. File lastModified must be GeneralizedTime. When a client reads a leaf by type, only this AccessResult is accepted; the first member of the same type is not extracted from a structure. On a successful write, the response must carry a Write-Response success item. When a client writes a bit string, bit values cannot exceed the declared bit count; reserved OptFlds/TrgOps bits fail. FileClose must carry a handle. A FileOpen response must carry a length. If moreFollows is omitted, ISO default is that more follows. Report RptID cannot be empty. AlternateAccess member names cannot be empty. A data-set directory response must carry mmsDeletable. GetVariableAccessAttributes and log-status responses must also carry a 1-byte mmsDeletable. A DeleteDataSet response must carry matched count and deleted count. GOOSE DatSet/goID cannot be empty. GetServerStatus physical, FileRead fileData/moreFollows, log-status mmsDeletable, and data-directory structure components must all pass through the confirmed PDU and the service tag. CreateDataSet must have at least one member. When ObtainFile pulls a file, the FileOpen response must carry a length. An initializeJournal response must carry a deleted count. GOOSE apply DatSet/goID also cannot be empty. Successful CreateDataSet, FileClose, FileDelete, FileRename, and ObtainFile responses must be empty responses of the matching service number. GOOSE alldata is also checked against decode for required fields. Sampled values must carry noASDU and confRev. Log paging uses JournalEntry EntryID, not occurrenceTime. Identify accepts only three visible strings and an optional syntax list. A Conclude response must be empty. Cancel-Response must return the same invoke. A client confirmed response must be 0xA1, and the service number and invokeID must match this request. ConfirmedError must carry invokeID and may appear only once. ConfirmedError additionalCode, additionalDescription, and serviceSpecific may each appear only once. Identify optional syntax lists may contain only non-empty visible strings. After a file name or log name is taken, no other TLV may follow at the same level. JournalEntry additionalDetail and originatingApplication may each appear only once. Nothing else may follow a GetVariableAccessAttributes service. When reading a leaf by type, the confirmed response must carry invoke and the Read service, and a successful result must be MMS Data. A FileRead response cannot contain unknown primitives besides invoke. Nothing leftover may follow a read request variableListName. GetNameList and log reads also map confirmed errors to failure. An information report must be InformationReport inside an Unconfirmed PDU. Nothing else may follow a LastApplError structure at the same level. One information report may contain only one report body. Nothing else may follow the report body. A GetServerStatus response must carry logical and physical once each, and optional localDetail. A FileOpen response may have only one frsmID and one sizeOfFile. FileRead fileData and moreFollows may each appear only once. initializeJournal may carry only one deleted count. reportJournalStatus may carry only one count and one mmsDeletable. Nothing leftover may follow ConfirmedError. Nothing leftover may follow names in GetNameList, a data-set directory, or a file directory. mmsDeletable may appear only once. FileAttributes size and lastModified may each appear only once. A single-variable read/write response may have only one result. read_n / write_n result counts must equal the request count. Cancel-Error must return the same invoke. Nothing leftover may follow Reject or Cancel-Error. moreFollows in GetNameList, log, and file-directory responses may appear only once. After a data directory finds a structure component, nothing else may follow at the same level. DeleteDataSet numberMatched and numberDeleted may each appear only once. Response service bodies of GetNameList, data-set directory, file directory, FileRead, and log read may carry only the top-level tags defined for that service. When writing a data set, the written Data must be exactly a sequence of TLVs, and the write-result count must equal the write count. JournalEntry must carry occurrenceTime, plus data or annotation. When QueryLog takes Journal variables, JournalEntry is recognized first, then listOfVariables. Each Journal-Variable name may be followed by only one Data, and it must be an MMS Data tag. Identify vendor, model, revision, and optional syntax list may each appear only once. Unknown tags in FileAttributes fail. A GetNameList name list may contain only names. File-directory and data-set-directory members must be SEQUENCE. A read-response service body may carry only the access-result list. A write-response service body may carry only write results. Response service bodies of DeleteDataSet, FileOpen, initializeJournal, reportJournalStatus, and GetVariableAccessAttributes may also carry only the top-level tags defined for that service. Log-status and clear-log names may be only domainSpecific or only vmdSpecific, not both. Log-name reads still use this library client's domainSpecific encoding. An AARQ password may appear only once, and no other TLV may follow the password. A log-status response cannot contain unknown primitives besides invoke and the count. Data-set-directory mmsDeletable is recognized only at the service top level; a member vmdSpecific name is not treated as a deletable flag. QueryLog Journal-Variable names may be VisibleString or GraphicString. When taking a log annotation, a BOOLEAN inside Journal-Variable is not treated as an annotation. Read/write access errors recognize DataAccessError only inside the Read/Write service body. Read responses and GetDataDefinition type scans cannot contain unknown primitives besides invoke. An association response must be session ACCEPT, and user data must be Initiate-Response. An IED association request must carry Initiate-Request. In-process QueryLog variable names may be VisibleString or GraphicString, and the name must be followed by MMS Data. After association, client and IED accept only session data transfer. An already associated connection that receives CONNECT again is closed. CreateDataSet / DeleteDataSet names may be VisibleString or GraphicString. After association, if the peer sends Abort or Refuse, the client disconnects. Data transfer cannot be received before association; if a complete MMS cannot be extracted from data transfer, the connection is closed. The IED ends association after receiving Conclude and returning an empty response. Conclude is rejected while confirmed requests are still outstanding. The client checks the length of the COTP connection confirm. Association-response AARE result must be accepted. An association request must carry AARQ. AARQ and AARE application context must be MMS. Identify response service number must match. After association, data transfer must be fully-encoded-data, PDV context 3, containing one MMS. When the peer sends a COTP disconnect, the client closes the connection. Association-session user data must be presentation-layer CP/CPA containing one fully-encoded-data. After the client Abort, Abort Accept must be received. GetNameList vmdSpecific must be empty. TPKT reserved bytes must be 0. AARQ and AARE must carry user-information. Presentation context must include both ACSE and MMS. When a client reads log status, old service number 66 is also accepted. Association CP/CPA must be one PDV containing one ACSE. Association presentation context may be only 1 or 3. COTP connection request and confirm must be class 0 and must carry called TSEL; on the IED, the request called TSEL must match this end, and on the client, the confirm called TSEL must also match this end. Session CONNECT/ACCEPT must carry called SSEL and it must match this end's selector. AARQ and AARE cannot carry unknown fields. user-information must be EXTERNAL containing one Initiate. CP/CPA must be normal mode; context definition must carry BER transfer syntax and at least ACSE and MMS contexts. Session CONNECT/ACCEPT must carry version 2 and user requirements. GOOSE apply and decode share the same required fields, and each field may appear only once. COTP connection request and confirm must carry both calling and called TSEL. Session CONNECT/ACCEPT must carry both calling and called SSEL, and must carry protocol options. Presentation context identifiers cannot be duplicated. AARQ and AARE fields may each appear only once. When ObtainFile pulls a file, a FileOpen response cannot contain unknown primitives. COTP connection request and confirm may carry only TPDU size and calling/called TSEL. CP/CPA must carry calling and called PSEL; selector values and protocol version may each appear only once. Session CONNECT/ACCEPT cannot carry unknown parameters and must carry a Connect/Accept Item. An information-report service body must be a report variable-list name plus result, or a control-notification variable list plus result. AARQ must carry protocol version. AARE must carry result-source-diagnostic. EXTERNAL direct-reference may appear only once. COTP disconnect LI must exactly cover this TPDU. Abort Accept cannot carry user data. Initiate must carry nesting level and initRequestDetail; detail must carry version, CBB, and the service bit string. Presentation-context transfer syntax may be only one BER. If CPA carries a context-result list, each entry must be accepted, and there must be at least two. Session user requirements must be 2 bytes. CONNECT/ACCEPT connection item, user requirements, and user data may each appear only once. GOOSE/SV 9-2 header length must cover the APDU; Reserved1 may be only 0 or the simulation bit; Reserved2 must be 0. COTP DT class 0 sequence number must be 0. Initiate MMS version must be 1. AARQ protocol version must include version1. GOOSE destination MAC must be multicast. Session Abort cannot carry user data. GOOSE/SV source MAC cannot be multicast. GOOSE and MSVCB destination MAC must be multicast; USVCB destination must be unicast. Initiate PDU size and outstanding-request limit cannot be 0. Session version must be 1 byte. COTP connection-request destination reference must be 0; source reference cannot be 0. The client checks the destination reference of the connection confirm. Initiate nesting level cannot be 0. COTP connection-confirm destination reference and source reference cannot be 0. GOOSE TAL, stNum, confRev, and sampled-value confRev cannot be 0. MaxTime cannot be 0; when MaxTime is changed, TAL is written as twice that value. GOOSE numDatSetEntries cannot be 0. Sampled-value seqData cannot be empty. Presentation context identifier cannot be 0. MinTime cannot be 0 and cannot be greater than MaxTime. MaxTime also cannot be less than MinTime. Sample rate cannot be 0. While waiting for COTP, the IED accepts only a connection request; if session or data transfer cannot be decoded, the connection is closed. Nothing leftover may follow 0xA1 of a log-read time range. TPKT length must at least carry one COTP header. Presentation-context abstract-syntax OID cannot be empty. Sampled-value OptFlds reserved bits cannot be set. While publishing, noASDU, optional fields, gmIdentity, QinQ, and the fixed-length switch cannot be changed. QinQ outer VLAN cannot exceed 4095. RptID, GoID, and svID are at most 129 and must be ISO 646 only. Reserved bits in report and log TrgOps fail. Changing RptID, BufTm, or IntgPd increments the configuration revision. While publishing, 9-2LE packing cannot be changed. The IED treats a COTP disconnect as a disconnect only when LI matches. RptID of multiple report instances must be distinct. GoID of multiple GoCBs and svID of multiple SvCBs must also be distinct. Default PSEL is 00000001. On association, CP/CPA called PSEL must match this end's selector. If the model configures AP-title or AE-qualifier, AARQ must carry the same called AP-title and AE-qualifier. APPID of GOOSE and sampled-value control blocks in the same model must be distinct. Destination MAC of GOOSE and sampled-value control blocks in the same model must also be distinct. Changing QinQ outer VLAN or 9-2LE packing increments the configuration revision. Buffered-report configuration exclusive may be changed only while enable is stopped; ConfRev then increments by one. Turning exclusive off clears the reservation. While configuration exclusive is set, a client cannot change RptEna, configuration, GI, purge the buffer, or write EntryID. After ResvTms is released or the reservation expires, Owner is cleared. While a buffered report is enabled, PurgeBuf or EntryID cannot be written. IEDName of the same GOOSE or sampled-value control block cannot be duplicated. GOOSE APPID may be only 0000–3FFF; sampled-value APPID may be only 4000–7FFF. While SGCB is reserved by another client, a client cannot select the edit group, confirm edit, switch the active group, write SE, or change ResvTms. After URCB is disabled, the reservation is released. After BRCB is disabled, if ResvTms or configuration exclusive is still valid, the reservation is kept. When a client reads or writes a report control block, an expired ResvTms is released. After MMS association disconnects, reports enabled by that client are stopped, URCB reservations are released, Select is cleared, USVCB reservations are released, and the edit group is cleared; BRCB ResvTms is kept until expiry. One Journal holds at most 4096 entries; when full, the oldest is dropped, and EntryIDs already written do not change. LCB OldEntr/NewEntr match the oldest and newest existing entries. LogEna cannot be set without DatSet or LogRef. In-process files: at most 256 files, each at most 64MiB. A model holds at most 256 Journals. Content pulled by ObtainFile also cannot exceed 64MiB. A FileOpen handle belongs only to the association that opened it; another client cannot read or close it. Only one ObtainFile pull is handled at a time. If DynDataSet omits max or maxAttributes, CreateDataSet still caps at 256 data sets and 256 members respectively. If a peer file confirm cannot be decoded, the original ObtainFile returns a file syntax error and ends this pull. Only the connection that started the pull may return the confirm. When the client acts as a file server, if peer FileOpen/Read/Close cannot be decoded or the file does not exist, ConfirmedError is returned. After association disconnects, file handles opened by the client are cleared. While the client is waiting for a report or post_read, a peer file pull is still answered first with FileOpen/Read/Close. In reports, GOOSE, sampled-value frames, and MMS reads of control blocks, DatSet is written as domain/LN$dataset-name. Report dataRef and Journal-Variable names are written as domain/LN$FC$data-name. If SCL omits rptID, the default RptID is written as domain/LN$BR$name or domain/LN$RP$name. LastApplError and CommandTermination CntrlObj are written as domain/LN$CO$DO. On a successful normal Select, SBO also writes domain/LN$CO$DO. When MMS reads an LCB, LogRef is written as domain/log-name; writing domain/name is reduced to the log name. Members of the same data set cannot be duplicated. If SCL turns none off and has no password, requiring only a certificate or strong authentication, association fails. Destination MAC of GOOSE and sampled values in the same model must be distinct; if Communication is omitted, default MACs are offset by control-block index.

When loading SCL, the root `version`/`revision`/`release` is read (for example `2007`/`B`/`4`). `version` must match `tSclVersion`; a written `revision` must be a single uppercase letter, and `release` must be 1 to 255. When `version="2007"`, `revision` is required; 2007B may omit `release`. Header version remains the document version. If schema is missing, the latest edition is still used.

</details>

<a id="fn-iec_comm_profiles"></a>
<details>
<summary><code>iec_comm_profiles</code> — List MMS communication profiles this library supports (IPv4/IPv6/TLS and similar)</summary>

List the 8-1 communication profiles this library implements.

```c
const char *iec_comm_profiles(void);
```

No parameters.

**Returns:** Static description text. Do not free.

</details>

<a id="fn-iec_fc_name"></a>
<details>
<summary><code>iec_fc_name</code> — Map a functional-constraint number to a two-letter name such as ST, MX, CO</summary>

Functional-constraint two-letter name, such as ST.

```c
const char *iec_fc_name(int fc);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `fc` | in | `int` | Functional constraint; see IEC_FC_*. |

**Returns:** Two-letter name such as ST; unknown returns an empty string. Do not free.

</details>

<a id="fn-iec_kind_name"></a>
<details>
<summary><code>iec_kind_name</code> — Map a data-kind number to a short name such as bool, int, float</summary>

Data-kind short name, such as bool.

```c
const char *iec_kind_name(int kind);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `kind` | in | `int` | Data kind; see IEC_KIND_*. |

**Returns:** Short name such as bool; unknown returns an empty string. Do not free.

</details>

<a id="fn-iec_strerror"></a>
<details>
<summary><code>iec_strerror</code> — Map a returned error code to a short message</summary>

Map IEC_ERR_* to a short message.

```c
const char *iec_strerror(int err);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `err` | in | `int` | Error code IEC_ERR_*. |

**Returns:** Short error message. Unknown codes also have readable text. Do not free.

</details>

<a id="fn-iec_time_now"></a>
<details>
<summary><code>iec_time_now</code> — Write current UTC into an 8-byte buffer</summary>

Write current UTC into an 8-byte buffer.

```c
void iec_time_now(uint8_t utc[8]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `utc` | in/out | `uint8_t [8]` | UTCTime: seconds (4, big-endian) + fraction (3) + quality (1). Seconds are Unix epoch. |

**Returns:** None.

</details>

<a id="fn-iec_time_from_unix"></a>
<details>
<summary><code>iec_time_from_unix</code> — Build 8-byte UTC from Unix seconds and microseconds</summary>

Build 8-byte UTC from Unix seconds and microseconds.

```c
void iec_time_from_unix(uint32_t seconds, uint32_t usec, int not_sync, uint8_t utc[8]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `seconds` | in | `uint32_t` | Unix seconds. |
| `usec` | in | `uint32_t` | Microseconds 0–999999, encoded into the 24-bit UTC fraction. |
| `not_sync` | in | `int` | Non-zero sets the UTC quality clock-not-synchronized bit 0x20. |
| `utc` | in/out | `uint8_t [8]` | UTCTime: seconds (4, big-endian) + fraction (3) + quality (1). Seconds are Unix epoch. |

**Returns:** None.

</details>

<a id="fn-iec_time_to_unix"></a>
<details>
<summary><code>iec_time_to_unix</code> — Extract Unix seconds from 8-byte UTC</summary>

Extract Unix seconds from 8-byte UTC.

```c
uint32_t iec_time_to_unix(const uint8_t utc[8]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `utc` | in | `const uint8_t [8]` | UTCTime: seconds (4, big-endian) + fraction (3) + quality (1). May be null. |

**Returns:** Unix seconds; 0 if `utc` is null.

</details>

<a id="fn-iec_mono_ms"></a>
<details>
<summary><code>iec_mono_ms</code> — Monotonic milliseconds for timeouts and retransmission; wraps</summary>

Monotonic milliseconds for timeouts and retransmission; wraps.

```c
uint32_t iec_mono_ms(void);
```

No parameters.

**Returns:** Monotonic milliseconds; wraps.

</details>

<a id="fn-iec_tls_supported"></a>
<details>
<summary><code>iec_tls_supported</code> — Whether this build can perform an MMS TLS client handshake</summary>

Whether this build can perform an MMS TLS client handshake.

```c
int iec_tls_supported(void);
```

No parameters.

**Returns:** 1 supported; 0 TLS is not enabled in this build.

</details>
