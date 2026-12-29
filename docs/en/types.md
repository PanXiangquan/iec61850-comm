# Types: error codes, enums, structs, callbacks

[Language](../../README.md) · [中文](../types.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

## Types: error codes, enums, structs, callbacks

Read this section before calling functions. Every `IEC_*`, `Iec*Info`, and `IecCtlCmd` that appears in a parameter table is listed here.

Jump: [Error codes](#error-codes) · [Control enums](#control-enums) · [Data and report enums](#data-and-report-enums) · [Directory and functional constraints](#directory-and-functional-constraints) · [Quality and OptFlds](#quality-and-optflds) · [Opaque handles](#opaque-handles) · [Structs](#structs) · [Callbacks](#callbacks)

<h3 id="error-codes">Error codes</h3>

Every API that returns `int`: `IEC_OK` succeeds; a negative value fails. Pass the return value to `iec_strerror` for a short sentence.

| Macro | Value | Meaning |
|----|----|------|
| `IEC_OK` | 0 | Success. |
| `IEC_ERR` | -1 | Unclassified failure. |
| `IEC_ERR_ARG` | -2 | Argument is NULL, out of range, or the buffer is too small. |
| `IEC_ERR_NOMEM` | -3 | Out of memory. |
| `IEC_ERR_PARSE` | -4 | SCL or a PDU cannot be parsed. |
| `IEC_ERR_NOT_FOUND` | -5 | Object, node, file, or log not found. |
| `IEC_ERR_TYPE` | -6 | Leaf kind does not match the read/write API (for example, calling set_int on a Boolean node). |
| `IEC_ERR_STATE` | -7 | Current state does not allow the operation, for example encoding a report that is not enabled, or SBO operate without select. |
| `IEC_ERR_TIMEOUT` | -8 | Send or receive timed out. |
| `IEC_ERR_IO` | -9 | Socket or file I/O failed (including a missing ICD path). |
| `IEC_ERR_REJECT` | -10 | Peer rejected access, Reject, or the control callback rejected. |

The client maps MMS ConfirmedError and DataAccessError on read/write to the codes above: object/file/log missing → `IEC_ERR_NOT_FOUND`; a data set or target file with the same name already exists, or a state conflict → `IEC_ERR_STATE`; insufficient resources → `IEC_ERR_NOMEM`; illegal request body → `IEC_ERR_PARSE`; access rejected → `IEC_ERR_REJECT`.

---

<h3 id="control-enums">Control enums</h3>

#### `ctlModel` (control model)

Values match IEC 61850-7-2. The model is loaded from SCL, and the control service checks against it. Values must be 0 through 4; an SCL initial value or SetDataValues outside that range fails.

| Name | Value | Meaning |
|----|----|------|
| `IEC_CTL_STATUS_ONLY` | 0 | Status only; cannot be controlled. |
| `IEC_CTL_DIRECT_NORMAL` | 1 | Direct control, normal security. |
| `IEC_CTL_SBO_NORMAL` | 2 | Select-before-operate, normal security. |
| `IEC_CTL_DIRECT_ENHANCED` | 3 | Direct control, enhanced security (CommandTermination after the actual operate; TimeActivatedOperate waits until the activation time). |
| `IEC_CTL_SBO_ENHANCED` | 4 | Select-before-operate, enhanced security. |

#### Control service kind

Written into `IecCtlCmd.service`.

| Name | Value | Meaning |
|----|----|------|
| `IEC_CTL_SELECT` | 1 | Select (SBOw). |
| `IEC_CTL_OPERATE` | 2 | Operate (Oper). |
| `IEC_CTL_CANCEL` | 3 | Cancel. |

#### `origin.orCat`

Written into `IecCtlCmd.or_cat`. Numbers match 7-2.

| Name | Value | Meaning |
|----|----|------|
| `IEC_ORCAT_NOT_SUPPORTED` | 0 | Not supported |
| `IEC_ORCAT_BAY_CONTROL` | 1 | Bay-level control |
| `IEC_ORCAT_STATION_CONTROL` | 2 | Station control |
| `IEC_ORCAT_REMOTE_CONTROL` | 3 | Remote control |
| `IEC_ORCAT_AUTOMATIC_BAY` | 4 | Automatic bay |
| `IEC_ORCAT_AUTOMATIC_STATION` | 5 | Automatic station |
| `IEC_ORCAT_AUTOMATIC_REMOTE` | 6 | Automatic remote |
| `IEC_ORCAT_MAINTENANCE` | 7 | Maintenance |
| `IEC_ORCAT_PROCESS` | 8 | Process |

#### `Oper.Check` bits

`IecCtlCmd.check_bits`, and `check` on the client `write_control`. Bits may be OR-ed.

| Name | Value | Meaning |
|----|----|------|
| `IEC_CHK_SYNCHRO` | 1 | bit0, synchrocheck. |
| `IEC_CHK_INTERLOCK` | 2 | bit1, interlocking check. |

#### Additional cause `AddCause`

On control failure the callback or the library writes `add_cause`. Numbers match 7-2; 25 is skipped.

| Name | Value | Meaning |
|----|----|------|
| `IEC_CAUSE_NONE` | 0 | No additional cause |
| `IEC_CAUSE_NOT_SUPPORTED` | 1 | Not supported |
| `IEC_CAUSE_BLOCKED_BY_SWITCHING` | 2 | Blocked by switching hierarchy |
| `IEC_CAUSE_SELECT_FAILED` | 3 | Select failed |
| `IEC_CAUSE_INVALID_POSITION` | 4 | Invalid position |
| `IEC_CAUSE_POSITION_REACHED` | 5 | Position already reached |
| `IEC_CAUSE_PARAMETER_CHANGE` | 6 | Parameter change in execution |
| `IEC_CAUSE_STEP_LIMIT` | 7 | Step limit |
| `IEC_CAUSE_BLOCKED_BY_MODE` | 8 | Blocked by mode |
| `IEC_CAUSE_BLOCKED_BY_PROCESS` | 9 | Blocked by process |
| `IEC_CAUSE_BLOCKED_BY_INTERLOCKING` | 10 | Blocked by interlocking |
| `IEC_CAUSE_BLOCKED_BY_SYNCHROCHECK` | 11 | Blocked by synchrocheck |
| `IEC_CAUSE_COMMAND_IN_EXECUTION` | 12 | Command already in execution |
| `IEC_CAUSE_BLOCKED_BY_HEALTH` | 13 | Blocked by health |
| `IEC_CAUSE_1_OF_N` | 14 | 1-of-n control |
| `IEC_CAUSE_ABORTION_BY_CANCEL` | 15 | Abortion by cancel |
| `IEC_CAUSE_TIME_LIMIT_OVER` | 16 | Time limit over |
| `IEC_CAUSE_ABORTION_BY_TRIP` | 17 | Abortion by trip |
| `IEC_CAUSE_OBJECT_NOT_SELECTED` | 18 | Object not selected |
| `IEC_CAUSE_OBJECT_ALREADY_SELECTED` | 19 | Object already selected |
| `IEC_CAUSE_NO_ACCESS_AUTHORITY` | 20 | No access authority |
| `IEC_CAUSE_ENDED_WITH_OVERSHOOT` | 21 | Ended with overshoot |
| `IEC_CAUSE_ABORTION_BY_DEVIATION` | 22 | Abortion due to deviation |
| `IEC_CAUSE_ABORTION_BY_COMM_LOSS` | 23 | Abortion by communication loss |
| `IEC_CAUSE_BLOCKED_BY_COMMAND` | 24 | Blocked by command |
| `IEC_CAUSE_INCONSISTENT_PARAMETERS` | 26 | Inconsistent parameters |
| `IEC_CAUSE_LOCKED_BY_OTHER_CLIENT` | 27 | Locked by other client |

---

### Data and report enums

#### Leaf kind `IEC_KIND_*`

Return value of `iec_node_kind`; `iec_kind_name` maps it to short names such as `bool`. Corresponds to MMS Data encoding.

| Name | Value | Short name | Read/write APIs |
|----|----|------|------------|
| `IEC_KIND_STRUCT` | 0 | struct | Cannot set/get as a leaf |
| `IEC_KIND_BOOL` | 1 | bool | `*_bool` |
| `IEC_KIND_INT` | 2 | int | `*_int` |
| `IEC_KIND_UINT` | 3 | uint | Client `*_uint`; treated as an integer leaf on the node side |
| `IEC_KIND_FLOAT` | 4 | float | `*_float` |
| `IEC_KIND_BITSTR` | 5 | bitstr | `*_bitstr` (quality, double-point) |
| `IEC_KIND_VIS` | 6 | vis | `*_vis` |
| `IEC_KIND_UTC` | 7 | utc | Client `*_utc` (Timestamp, MMS UtcTime) |
| `IEC_KIND_OCTET` | 8 | octet | Client `*_octets` |
| `IEC_KIND_ARRAY` | 9 | array | Cannot set/get as a leaf |
| `IEC_KIND_ENUM` | 10 | enum | `*_int` |
| `IEC_KIND_UTF8` | 11 | utf8 | `*_utf8` |
| `IEC_KIND_BTIME` | 12 | btime | `*_utc` (EntryTime, MMS BinaryTime) |

#### Report trigger `IEC_TRG_*`

`reason` on the data-change callback, and RCB `TrgOps`. Values are library-internal bits; they are converted to 8-1 ReasonCode when encoded into a PDU. Bits may be OR-ed.

| Name | Value | Meaning |
|----|----|------|
| `IEC_TRG_DCHG` | 0x40 | Data change |
| `IEC_TRG_QCHG` | 0x20 | Quality change |
| `IEC_TRG_DUPD` | 0x10 | Data update |
| `IEC_TRG_INTEGRITY` | 0x08 | Integrity period |
| `IEC_TRG_GI` | 0x04 | General interrogation |

---

### Directory and functional constraints

#### `GetLogicalNodeDirectory`: `IEC_LN_*`

`acsi` of `iec_client_ln_objects`. Adding a new class later only changes this group.

| Name | Value | Meaning | MMS path pattern |
|----|----|------|----------------|
| `IEC_LN_DATA` | 0 | Data objects (including FC=SV substitution and FC=SR tracking; excluding reports/GOOSE/SVCB) | `LN$FC$DO` |
| `IEC_LN_DATASET` | 1 | Data set | |
| `IEC_LN_BRCB` | 2 | Buffered report control block | `LN$BR$` |
| `IEC_LN_URCB` | 3 | Unbuffered report | `LN$RP$` |
| `IEC_LN_LCB` | 4 | Log control block | `LN$LG$` |
| `IEC_LN_LOG` | 5 | Log | |
| `IEC_LN_SGCB` | 6 | Setting-group control block | |
| `IEC_LN_GOCB` | 7 | GOOSE control block | `LN$GO$` |
| `IEC_LN_MSVCB` | 8 | Multicast sampled values | `LN$MS$` |
| `IEC_LN_USVCB` | 9 | Unicast sampled values | `LN$US$` |

#### MMS GetNameList: `IEC_NAME_*`

`name_class` of `iec_client_names_of`. Numbers match ISO 9506.

| Name | Value | Meaning |
|----|----|------|
| `IEC_NAME_VAR` | 0 | Named variable |
| `IEC_NAME_DATASET` | 2 | Named variable list (data set) |
| `IEC_NAME_LOG` | 8 | Log |
| `IEC_NAME_LD` | 9 | Logical-device domain name |

#### Server/file directory: `IEC_DIR_*`

`kind` of `iec_client_directory`. Kept separate from GetNameList object classes so later extension is easier.

| Name | Value | Meaning |
|----|----|------|
| `IEC_DIR_LD` | 0 | Logical device |
| `IEC_DIR_LOG` | 1 | Log name |
| `IEC_DIR_FILE` | 2 | In-process file |

#### Functional constraint `IEC_FC_*`

`iec_fc_name(fc)` yields the two-letter name. MMS paths are `LN$FC$…`.

| Name | Two letters | Use |
|----|--------|------|
| `IEC_FC_ST` | ST | Status |
| `IEC_FC_MX` | MX | Measurand |
| `IEC_FC_CO` | CO | Control |
| `IEC_FC_SP` | SP | Set point (ungrouped) |
| `IEC_FC_SG` | SG | Setting group, active |
| `IEC_FC_SE` | SE | Setting group, edit |
| `IEC_FC_CF` | CF | Configuration |
| `IEC_FC_DC` | DC | Description |
| `IEC_FC_EX` | EX | Extended definition |
| `IEC_FC_SV` | SV | Substitution |
| `IEC_FC_BR` | BR | Buffered report |
| `IEC_FC_RP` | RP | Unbuffered report |
| `IEC_FC_LG` | LG | Log |
| `IEC_FC_GO` | GO | GOOSE |
| `IEC_FC_MS` | MS | Multicast sampled values |
| `IEC_FC_US` | US | Unicast sampled values |
| `IEC_FC_SR` | SR | Service tracking |
| `IEC_FC_OR` | OR | Origin |
| `IEC_FC_BL` | BL | Blocking |
| `IEC_FC_XX` | XX | Extension |

Values start at 0 and increase in the table order (`IEC_FC_ST = 0`; each later enumerator without a written value is +1).

---

### Quality and OptFlds

#### Quality 13 bits `IEC_Q_*`

Matches IEC 61850-7-3 / 8-1. bit0 is the first bit on the wire. Maintenance sets `IEC_Q_TEST` (bit11). Use `iec_node_set_quality` / `set_qbit` / `get_bitstr`.

| Macro | Value | Meaning |
|----|----|------|
| `IEC_Q_VALIDITY_GOOD` | 0 | Good |
| `IEC_Q_VALIDITY_INVALID` | 1 | Invalid |
| `IEC_Q_VALIDITY_RESERVED` | 2 | Reserved |
| `IEC_Q_VALIDITY_QUESTIONABLE` | 3 | Questionable |
| `IEC_Q_VALIDITY_MASK` | 3 | Validity occupies bit0–bit1 |
| `IEC_Q_OVERFLOW` | 1<<2 | Overflow |
| `IEC_Q_OUT_OF_RANGE` | 1<<3 | Out of range |
| `IEC_Q_BAD_REFERENCE` | 1<<4 | Bad reference |
| `IEC_Q_OSCILLATORY` | 1<<5 | Oscillatory |
| `IEC_Q_FAILURE` | 1<<6 | Failure |
| `IEC_Q_OLD_DATA` | 1<<7 | Old data |
| `IEC_Q_INCONSISTENT` | 1<<8 | Inconsistent |
| `IEC_Q_INACCURATE` | 1<<9 | Inaccurate |
| `IEC_Q_SOURCE_SUBSTITUTED` | 1<<10 | Substituted source |
| `IEC_Q_TEST` | 1<<11 | Maintenance / Test |
| `IEC_Q_OPERATOR_BLOCKED` | 1<<12 | Operator blocked |

#### Report OptFlds `IEC_RPT_*`

10-bit bit string; bit0 is reserved; order matches the PDU. When writing OptFlds on an RCB, use `write_bitstr(..., bits, 10)`.

| Macro | Value | Meaning |
|----|----|------|
| `IEC_RPT_SEQ` | 0x0002 | Sequence number |
| `IEC_RPT_TIME` | 0x0004 | Entry time (BinaryTime, 6 bytes) |
| `IEC_RPT_REASON` | 0x0008 | Include reason |
| `IEC_RPT_DATASET` | 0x0010 | Data-set name |
| `IEC_RPT_DATAREF` | 0x0020 | Data reference |
| `IEC_RPT_BUFOVFL` | 0x0040 | Buffer overflow |
| `IEC_RPT_ENTRYID` | 0x0080 | EntryID, 8 bytes |
| `IEC_RPT_CONFREV` | 0x0100 | Configuration revision |
| `IEC_RPT_SEGMENT` | 0x0200 | Segmentation; members are split only when the limit is exceeded |

#### GOOSE/SV 62351-6 algorithms `IEC_SEC_*`

`alg` for `iec_goose_set_sec` / `iec_sv_set_sec`. `alg` 0 turns it off.

| Macro | Value | Meaning |
|----|----|------|
| `IEC_SEC_HMAC_SHA256_128` | 1 | HMAC-SHA256 truncated to 16 bytes; 32-byte key. |
| `IEC_SEC_HMAC_SHA256` | 2 | Full 32-byte HMAC-SHA256; 32-byte key. |
| `IEC_SEC_AES_GMAC_128` | 3 | AES-GMAC-128; 16-byte key. |
| `IEC_SEC_AES_GCM_128` | 4 | AES-128-GCM: encrypts the APDU and uses the tag as the MAC; 16-byte key. |

---

### Opaque handles

Callers must not read or write internal fields. Create and destroy in pairs; `destroy(NULL)` does nothing.

| Type | Who creates | Who destroys | Meaning |
|------|--------|--------|------|
| `IecModel` | `iec_model_create` | `iec_model_destroy` | Data tree built from SCL, report buffers, in-process logs and files. |
| `IecNode` | `iec_model_find` / `child` / `next` / `parent` | Do not free separately | One node on the tree. All nodes become invalid after the model is destroyed. |
| `IecServer` | `iec_server_create(model)` | `iec_server_destroy` | MMS server. Does not own the model; stop the server before destroying the model. |
| `IecClient` | `iec_client_create` | `iec_client_destroy` | MMS client. |

---

<h3 id="structs">Structs</h3>

C# / Go / Java lay out memory with the same field order and the same widths (cdecl, no extra alignment padding: these structs follow declaration order).

#### UTC 8 bytes

Shared by `iec_time_now`, `iec_time_from_unix`, control `T`, `oper_tm`, and client `*_utc`:

| Byte | Meaning |
|------|------|
| 0–3 | Seconds, big-endian. This library uses the **Unix epoch** (not 1984). |
| 4–6 | 24-bit fraction (microseconds × 2^24 / 10^6). |
| 7 | Quality. bit5 (0x20) clock not synchronized; low 5 bits are time accuracy. Default accuracy in this library is 0x0A. |

#### `IecCtlCmd` — one control command

Whether `bool` or `dbpos` is valid is decided by the matching `*_valid` (non-zero means valid).

| Field | Type | Description |
|------|------|------|
| `service` | `int` | `IEC_CTL_SELECT` / `OPERATE` / `CANCEL`. |
| `test` | `int` | Non-zero: test; does not change process state. |
| `bool_valid` | `int` | Non-zero: ctlVal is Boolean. |
| `bool_value` | `int` | Boolean control value. |
| `dbpos_valid` | `int` | Non-zero: ctlVal is double-point. |
| `dbpos` | `int` | Double-point: 2 on, 1 off. |
| `ctl_num` | `uint8_t` | Control sequence number ctlNum. |
| `or_cat` | `int` | `IEC_ORCAT_*`. |
| `or_len` | `int` | Valid byte count of `or_ident`. |
| `or_ident` | `uint8_t[64]` | origin.orIdent. |
| `t` | `uint8_t[8]` | Command time T. |
| `check_valid` | `int` | Non-zero: Check is present. |
| `check_bits` | `uint32_t` | `IEC_CHK_*`. |
| `oper_tm_valid` | `int` | Non-zero: TimeActivatedOperate. |
| `oper_tm` | `uint8_t[8]` | Activation time. |
| `client_id` | `uint32_t` | Distinguishes the client that selected the object. |
| `ref` | `const char *` | Object reference, of the form `domain/LN.DO`. |

#### `IecCtlNote` — LastApplError / CommandTermination

Written by `iec_parse_control_note` / `iec_client_parse_control_note`. `item` is the same width as an object reference, at most 511.

| Field | Type | Description |
|------|------|------|
| `domain` | `char[256]` | MMS domain name |
| `item` | `char[512]` | `LN$CO$DO$LastApplError` or `…$Oper` |
| `obj_ref` | `char[512]` | CntrlObj, of the form `domain/LN$CO$DO` |
| `last_appl` | `int` | Non-zero: LastApplError |
| `error` | `int` | LastApplError.Error |
| `or_cat` | `int` | origin.orCat |
| `or_ident` | `uint8_t[64]` | origin.orIdent |
| `or_len` | `int` | Valid byte count of orIdent |
| `ctl_num` | `uint8_t` | ctlNum |
| `add_cause` | `int` | AddCause |

#### `IecRcbInfo` — GetBRCBValues / GetURCBValues

`item` is `LN$BR$name` or `LN$RP$name`.

| Field | Type | Description |
|------|------|------|
| `rpt_id` | `char[IEC_OBJREF_MAX]` | RptID. Default is built from the domain name; the buffer follows object-reference length |
| `datset` | `char[IEC_OBJREF_MAX]` | DatSet, of the form `domain/LN$name` |
| `enabled` | `int` | RptEna |
| `buffered` | `int` | Non-zero: BRCB |
| `conf_rev` | `uint32_t` | ConfRev |
| `buf_tm` | `uint32_t` | BufTm, milliseconds |
| `intg_pd` | `uint32_t` | IntgPd, milliseconds |
| `optflds` | `uint32_t` | OptFlds bit string, see `IEC_RPT_*` |
| `trgops` | `uint32_t` | TrgOps bit string, see `IEC_TRG_*` |
| `owner` | `uint8_t[64]` | Owner octets; 8-1 maximum is 64. IPv4 is 4 bytes, IPv6 is 16 bytes |
| `owner_n` | `uint8_t` | Valid length of Owner |

#### `IecRptPdu` — decoded 8-1 information report

Written by `iec_report_parse` / `iec_client_parse_report`. When Ed2 OptFlds.segmentation is set, SubSeqNum / MoreSegmentsFollow are present.

| Field | Type | Description |
|------|------|------|
| `rpt_id` | `char[512]` | RptID |
| `datset` | `char[512]` | DatSet; empty string if OptFlds did not include it |
| `optflds` | `uint16_t` | OptFlds, see `IEC_RPT_*` |
| `sq_num` | `uint16_t` | SeqNum |
| `conf_rev` | `uint32_t` | ConfRev |
| `sub_sq` | `uint16_t` | SubSeqNum; 0 when not segmented |
| `more_seg` | `int` | MoreSegmentsFollow |

#### `IecGoCbInfo` — GetGoCBValues

`item` is `LN$GO$name`. Includes DstAddress (PHYCOMADDR).

| Field | Type | Description |
|------|------|------|
| `go_id` | `char[IEC_VISID_MAX]` | GoID |
| `datset` | `char[IEC_OBJREF_MAX]` | DatSet |
| `enabled` | `int` | GoEna |
| `nds_com` | `int` | NdsCom |
| `conf_rev` | `uint32_t` | ConfRev |
| `min_ms` | `uint32_t` | MinTime |
| `max_ms` | `uint32_t` | MaxTime |
| `mac` | `uint8_t[6]` | Destination MAC |
| `prio` | `uint8_t` | VLAN priority |
| `vlan` | `uint16_t` | VLAN; 0 means omitted |
| `appid` | `uint16_t` | APPID |
| `go_cb_ref` | `char[IEC_OBJREF_MAX]` | Control-block reference `domain/LN$GO$name` |
| `fixed_offs` | `int` | From edition 2.1: whether GOOSE integers use fixed-length encoding |

#### `IecSvCbInfo` — GetMSVCBValues / GetUSVCBValues

`item` is `LN$MS$name` or `LN$US$name`. Includes DstAddress.

| Field | Type | Description |
|------|------|------|
| `sv_id` | `char[IEC_VISID_MAX]` | MsvID / UsvID |
| `datset` | `char[IEC_OBJREF_MAX]` | DatSet |
| `enabled` | `int` | SvEna |
| `conf_rev` | `uint32_t` | ConfRev |
| `smp_rate` | `uint32_t` | SmpRate; same field as SCL smpRate |
| `mac` | `uint8_t[6]` | Destination MAC |
| `prio` | `uint8_t` | VLAN priority |
| `vlan` | `uint16_t` | VLAN |
| `appid` | `uint16_t` | APPID |
| `fixed_offs` | `int` | From edition 2.1: whether sampled-value integers use fixed-length encoding |
| `sv_cb_ref` | `char[IEC_OBJREF_MAX]` | SvCBRef, from Ed2; empty string on Ed1 |

#### `IecSgCbInfo` — GetSGCBValues

`item` is usually `LN$SP$SGCB`. Group numbers start at 1.

| Field | Type | Description |
|------|------|------|
| `num` | `uint32_t` | NumOfSG |
| `act` | `uint32_t` | ActSG |
| `edit` | `uint32_t` | EditSG |

#### `IecLcbInfo` — GetLCBValues

`item` is `LN$LG$name`.

| Field | Type | Description |
|------|------|------|
| `datset` | `char[IEC_OBJREF_MAX]` | DatSet |
| `log_ref` | `char[IEC_OBJREF_MAX]` | LogRef |
| `enabled` | `int` | LogEna |
| `trgops` | `uint32_t` | TrgOps |
| `intg_pd` | `uint32_t` | IntgPd |
| `buf_tm` | `uint32_t` | BufTm |
| `optflds` | `uint32_t` | Optional log-entry fields, 8 bits |

---

### Callbacks

| Type | Prototype | Description |
|------|------|------|
| `IecCtlFn` | `int (*)(void *user, const IecCtlCmd *cmd, int *add_cause)` | Control hook. `user` is the pointer passed to `iec_control_set_handler`. Return **non-zero to reject**, and write `*add_cause` (`IEC_CAUSE_*`). |
| `IecFrameFn` | `void (*)(void *user, const uint8_t *frame, size_t len)` | GOOSE/SV emitted one frame. `frame/len` is the complete Ethernet frame (including MAC). |
| `IecDataFn` | `void (*)(void *user, IecNode *node, int reason)` | Data change. `reason` is a combination of `IEC_TRG_*`. |

Callbacks run on the **same thread** that called `iec_node_set_*`, `iec_runtime_tick`, `iec_sv_publish`, and similar APIs. Do not block for a long time inside a callback.

---
