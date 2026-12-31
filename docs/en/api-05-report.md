# 5. Reports (IED)
[Language](../../README.md) · [中文](../api-05-report.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-5">5. Reports (IED)</h3>

IED generates buffered/unbuffered reports: enable, GI, encode, purge buffer. Client receive of reports and change of report control blocks is in group 14.

<a id="fn-iec_report_count"></a>
<details>
<summary><code>iec_report_count</code> — Report control-block instance count in the model</summary>

Report control-block instance count in the model.

```c
int iec_report_count(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |

**Returns:** Report instance count. If SCL Services does not enable GetDirectory, returns 0. If Services is omitted, the service is open.

</details>

<a id="fn-iec_report_id"></a>
<details>
<summary><code>iec_report_id</code> — Identifier string of report instance at index</summary>

Identifier string of report instance at index. If SCL omits `rptID`, the default is `domain/LN$BR$name` or `domain/LN$RP$name`.

```c
const char *iec_report_id(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |

**Returns:** RptID.

</details>

<a id="fn-iec_report_item"></a>
<details>
<summary><code>iec_report_item</code> — MMS name LN$BR$name or LN$RP$name of report instance at index</summary>

Write report instance at index as an MMS object name. Buffered is `LN$BR$name`; unbuffered is `LN$RP$name`. When max is greater than 1, name carries a two-digit sequence number.

```c
int iec_report_item(const IecModel *model, int index, char *item, size_t cap);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |
| `item` | out | `char *` | Writes the MMS object name. |
| `cap` | in | `size_t` | item buffer capacity. |

**Returns:** IEC_OK(0) on success; not found `IEC_ERR_NOT_FOUND`; null argument or buffer too small `IEC_ERR_ARG`.

</details>

<a id="fn-iec_report_datset"></a>
<details>
<summary><code>iec_report_datset</code> — DatSet of report instance at index (SCL datSet name)</summary>

Short name of the data set bound to report instance at index. After SCL load, it can be changed by MMS write. Unbound or out of range returns NULL.

```c
const char *iec_report_datset(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |

**Returns:** DatSet name; unbound, out of range, or empty model returns NULL.

</details>

<a id="fn-iec_report_conf_rev"></a>
<details>
<summary><code>iec_report_conf_rev</code> — ConfRev of report instance at index</summary>

Configuration revision ConfRev of report instance at index. SCL `confRev` defaults to 1; after rebinding a data set, the IED increments it.

```c
uint32_t iec_report_conf_rev(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |

**Returns:** ConfRev; empty model or out of range returns 0. If SCL Services does not enable GetCBValues, returns 0. If Services is omitted, the service is open.

</details>

<a id="fn-iec_report_buffered"></a>
<details>
<summary><code>iec_report_buffered</code> — Whether this instance is a buffered report (buffered is 1, unbuffered is 0)</summary>

Whether this instance is a buffered report (buffered is 1, unbuffered is 0).

```c
int iec_report_buffered(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |

**Returns:** Non-zero means BRCB. If SCL Services does not enable GetCBValues, returns 0. If Services is omitted, the service is open.

</details>

<a id="fn-iec_report_enable"></a>
<details>
<summary><code>iec_report_enable</code> — Enable or disable this report instance and record client_id</summary>

Enable or disable this report instance and record client_id. Cannot enable without DatSet. After URCB is disabled, the reservation is released. After BRCB is disabled, if ResvTms or configuration exclusive is still valid, the reservation is kept. When a client reads or writes a report control block, an expired ResvTms is released. After MMS association disconnects, reports enabled by that client are disabled.

```c
int iec_report_enable(IecModel *model, int index, int enabled, uint32_t client_id);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `client_id` | in | `uint32_t` | Client number that distinguishes Select or report enable; chosen by the caller. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_report_enabled"></a>
<details>
<summary><code>iec_report_enabled</code> — Whether report instance at index is enabled</summary>

Current RptEna of report instance at index. After SCL load the default is 0; `iec_report_enable` or a client write is required to enable.

```c
int iec_report_enabled(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |

**Returns:** 1 if enabled, 0 if not; empty model or out of range returns 0. If SCL Services does not enable GetCBValues, returns 0. If Services is omitted, the service is open.

</details>

<a id="fn-iec_report_clients"></a>
<details>
<summary><code>iec_report_clients</code> — Read ClientLN of this report instance</summary>

Each line is `iedName/ldInst/LN`. If ClientLN is omitted, empty string. Buffer too small fails.

```c
int iec_report_clients(const IecModel *model, int index, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |
| `buf` | out | `char *` | Multi-line text. |
| `cap` | in | `size_t` | Buffer capacity. |

**Returns:** 0 on success; bad argument or buffer too small `IEC_ERR_ARG`.

</details>

<a id="fn-iec_report_client_count"></a>
<details>
<summary><code>iec_report_client_count</code> — ClientLN count</summary>

0 when there is no preconfigured client.

```c
int iec_report_client_count(const IecModel *model, int index);
```

**Returns:** Count; empty model or out of range returns 0.

</details>

<a id="fn-iec_report_client_at"></a>
<details>
<summary><code>iec_report_client_at</code> — ClientLN at i</summary>

Written as `ied/ld/ln`. Buffer too small fails and is not truncated.

```c
int iec_report_client_at(const IecModel *model, int index, int i, char *buf, size_t cap);
```

**Returns:** 0 on success; out of range or buffer too small `IEC_ERR_ARG`.

</details>

<a id="fn-iec_report_info"></a>
<details>
<summary><code>iec_report_info</code> — IED-side read of current attributes of report instance at index</summary>

Read RptID, DatSet, RptEna, ConfRev, BufTm, IntgPd, OptFlds, TrgOps, SqNum, Resv/ResvTms, Owner, EntryID, TimeOfEntry of a report instance in one call. Fields are the same as `iec_client_get_rcb`. DatSet is written in MMS form `domain/LN$dataset-name`. Ed1 has no ResvTms or Owner. If SCL Services does not enable GetCBValues, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_report_info(const IecModel *model, int index, IecRcbInfo *info);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |
| `info` | out | `IecRcbInfo *` | Writes each attribute. |

**Returns:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`.

</details>

<a id="fn-iec_report_set_optflds"></a>
<details>
<summary><code>iec_report_set_optflds</code> — IED-side write of report optional fields; fails while enabled</summary>

Write OptFlds. bits is 10-bit `IEC_RPT_*`. bit0 and higher bits fail. Ed1 drops confRev and segmentation; Ed2 drops segmentation. After a change, ConfRev increments by one. If the report is already enabled, or ReportSettings optFields is Fix, returns `IEC_ERR_STATE`.

```c
int iec_report_set_optflds(IecModel *model, int index, uint32_t bits);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |
| `bits` | in | `uint32_t` | OptFlds; see `IEC_RPT_*`. |

**Returns:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; already enabled `IEC_ERR_STATE`.

</details>

<a id="fn-iec_report_set_trgops"></a>
<details>
<summary><code>iec_report_set_trgops</code> — IED-side write of report trigger options; fails while enabled</summary>

Write TrgOps. bits follow the 8-1 bit string: data change `0x02`, quality change `0x04`, data update `0x08`, integrity `0x10`, GI `0x20`. After a change, ConfRev increments by one.

```c
int iec_report_set_trgops(IecModel *model, int index, uint32_t bits);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |
| `bits` | in | `uint32_t` | 8-1 TrgOps. |

**Returns:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; already enabled `IEC_ERR_STATE`.

</details>

<a id="fn-iec_report_set_buftm"></a>
<details>
<summary><code>iec_report_set_buftm</code> — IED-side write of report buffer time; fails while enabled</summary>

Write BufTm, in milliseconds. Changes inside the window are combined into the same report.

```c
int iec_report_set_buftm(IecModel *model, int index, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |
| `ms` | in | `uint32_t` | Buffer time, milliseconds. |

**Returns:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; already enabled `IEC_ERR_STATE`.

</details>

<a id="fn-iec_report_set_intgpd"></a>
<details>
<summary><code>iec_report_set_intgpd</code> — IED-side write of report integrity period; fails while enabled</summary>

Write IntgPd, in milliseconds. 0 means do not send integrity reports on a period.

```c
int iec_report_set_intgpd(IecModel *model, int index, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |
| `ms` | in | `uint32_t` | Integrity period, milliseconds. |

**Returns:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; already enabled `IEC_ERR_STATE`.

</details>

<a id="fn-iec_report_set_rptid"></a>
<details>
<summary><code>iec_report_set_rptid</code> — IED-side write of report identifier; fails while enabled. At most 129, ISO 646 only.</summary>

Write RptID. Empty string or longer than 129 bytes fails. ISO 646 only. Cannot be the same as another report instance. After a change, ConfRev increments by one. If SCL Services does not enable reports, returns `IEC_ERR_STATE`.

```c
int iec_report_set_rptid(IecModel *model, int index, const char *rptid);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |
| `rptid` | in | `const char *` | Report identifier. |

**Returns:** IEC_OK(0) on success; null pointer, empty string, or out of range `IEC_ERR_ARG`; already enabled `IEC_ERR_STATE`.

</details>

<a id="fn-iec_report_set_datset"></a>
<details>
<summary><code>iec_report_set_datset</code> — IED-side change of report data set; fails while enabled</summary>

Change DatSet. `datset` may be an SCL short name or an MMS reference; null pointer or empty string unbinds. After the data set is changed, ConfRev increments by one.

```c
int iec_report_set_datset(IecModel *model, int index, const char *datset);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |
| `datset` | in | `const char *` | Data-set name. Empty string unbinds. |

**Returns:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; data set not found `IEC_ERR_NOT_FOUND`; already enabled `IEC_ERR_STATE`.

</details>

<a id="fn-iec_report_reserve"></a>
<details>
<summary><code>iec_report_reserve</code> — IED-side reserve of a report instance</summary>

URCB writes Resv: non-zero `resv_tms` reserves, 0 releases. From Ed2, BRCB writes remaining ResvTms seconds; 0 releases, and Owner is cleared after release. Ed1 buffered reports have no ResvTms. Cannot change while configuration exclusive is set. Fails if the report is enabled and a release is requested.

```c
int iec_report_reserve(IecModel *model, int index, int32_t resv_tms, uint32_t client_id);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |
| `resv_tms` | in | `int32_t` | URCB: 0/1; BRCB: remaining seconds. |
| `client_id` | in | `uint32_t` | Reserver number. 0 is recorded as 1. |

**Returns:** IEC_OK(0) on success; null pointer, out of range, or seconds-to-milliseconds overflow `IEC_ERR_ARG`; Ed1 buffered report, exclusive, or release while enabled `IEC_ERR_STATE`.

</details>

<a id="fn-iec_report_reserved"></a>
<details>
<summary><code>iec_report_reserved</code> — Read report reservation</summary>

URCB writes 0 or 1. BRCB writes remaining seconds; exclusive is -1. Ed1 buffered reports write 0. Expired and not enabled is written as not reserved.

```c
int iec_report_reserved(const IecModel *model, int index, int32_t *resv_tms);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | Report instance index, starting at 0. |
| `resv_tms` | out | `int32_t *` | Reservation state. |

**Returns:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`.

</details>

<a id="fn-iec_report_set_segment_max"></a>
<details>
<summary><code>iec_report_set_segment_max</code> — Set the content-byte limit of one segmented report; 0 uses the default 900</summary>

Set the content-byte limit of one segmented report; 0 uses the default 900.

```c
int iec_report_set_segment_max(IecModel *model, int index, int max_bytes);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |
| `max_bytes` | in | `int` | Content limit of one segmented report. 0 means the default 900. A single member over the limit is still sent as a whole segment. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_report_gi"></a>
<details>
<summary><code>iec_report_gi</code> — Issue GI on this report instance</summary>

Issue GI on this report instance. If the report is not enabled, or TrgOps does not enable GI, returns `IEC_ERR_STATE` and does not enqueue. If SCL Services does not enable reports, the call also fails. MMS write of GI must be boolean; writing false does not issue GI. Write of PurgeBuf must likewise be boolean; writing false does not purge the buffer. While RptEna is true, writing PurgeBuf or EntryID fails.

```c
int iec_report_gi(IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_report_buffered_count"></a>
<details>
<summary><code>iec_report_buffered_count</code> — Count of reports still in this instance buffer</summary>

Count of reports still in this instance buffer.

```c
int iec_report_buffered_count(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |

**Returns:** Buffered report count.

</details>

<a id="fn-iec_report_buf_cap"></a>
<details>
<summary><code>iec_report_buf_cap</code> — Buffer slot count of this instance</summary>

BRCB is 1024; URCB is 1. Out of range returns 0.

```c
int iec_report_buf_cap(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |

**Returns:** Buffer slot count. If SCL Services does not enable GetCBValues, returns 0. If Services is omitted, the service is open.

</details>

<a id="fn-iec_report_tick"></a>
<details>
<summary><code>iec_report_tick</code> — Close the report buffer-time window and send integrity reports on the integrity period</summary>

Close the report buffer-time window and send integrity reports on the integrity period.

```c
void iec_report_tick(IecModel *model, uint32_t now_ms);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `now_ms` | in | `uint32_t` | Monotonic milliseconds from iec_mono_ms(). Used for timeouts, BufTm, and GOOSE retransmission. |

**Returns:** None.

</details>

<a id="fn-iec_report_encode"></a>
<details>
<summary><code>iec_report_encode</code> — Take one report and encode it into the caller buffer</summary>

Take one report and encode it into the caller buffer. If OptFlds includes dataRef, each member reference is written as domain/LN$FC$data-name.

```c
int iec_report_encode(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |
| `dst` | out | `uint8_t *` | Caller-provided buffer. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails without truncation, as defined by this function. |
| `out_len` | out | `size_t *` | Actual bytes written. May be NULL. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_report_encode_mms"></a>
<details>
<summary><code>iec_report_encode_mms</code> — Take one report and wrap it in an MMS information report (variable-list name RPT)</summary>

Take one report and wrap it in an MMS information report (variable-list name RPT).

```c
int iec_report_encode_mms(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |
| `dst` | out | `uint8_t *` | Caller-provided buffer. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails without truncation, as defined by this function. |
| `out_len` | out | `size_t *` | Actual bytes written. May be NULL. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_report_head_entry"></a>
<details>
<summary><code>iec_report_head_entry</code> — Write the 8-byte entry identifier of the oldest buffered report into id, without taking that report</summary>

Write the 8-byte entry identifier of the oldest buffered report into id, without taking that report.

```c
int iec_report_head_entry(const IecModel *model, int index, uint8_t id[8]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |
| `id` | in/out | `uint8_t [8]` | Report EntryID, 8 bytes. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_report_sync"></a>
<details>
<summary><code>iec_report_sync</code> — Drop buffered reports whose entry identifier is not greater than id</summary>

Drop buffered reports whose entry identifier is not greater than id. When MMS writes EntryID, the report must already be disabled.

```c
int iec_report_sync(IecModel *model, int index, const uint8_t id[8]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |
| `id` | in/out | `const uint8_t [8]` | Report EntryID, 8 bytes. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_report_purge"></a>
<details>
<summary><code>iec_report_purge</code> — Clear the buffer of this report instance</summary>

Clear the buffer of this report instance. When MMS writes PurgeBuf, the report must already be disabled.

```c
int iec_report_purge(IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index, starting at 0. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_report_inclusion"></a>
<details>
<summary><code>iec_report_inclusion</code> — Decode all inclusion bits of a report; use when members exceed 32</summary>

Decode report inclusion bits. `bit0` corresponds to data-set member 0. `IecRptPdu.inclusion` keeps only the first 32 bits.

```c
int iec_report_inclusion(const uint8_t *pdu, size_t len, uint8_t *bits, size_t cap, int *nbits);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `pdu` | in | `const uint8_t *` | Report PDU. |
| `len` | in | `size_t` | PDU byte count. |
| `bits` | out | `uint8_t *` | Inclusion bits; may be null to count bits only. |
| `cap` | in | `size_t` | bits byte capacity. |
| `nbits` | out | `int *` | Inclusion-bit count; may be null. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_report_reason"></a>
<details>
<summary><code>iec_report_reason</code> — Decode trigger reasons of all report members; use when members exceed 64</summary>

ReasonCode of each member; values are `IEC_TRG_*`. If the Reason optional field is absent, all zeros. `IecRptPdu.reason` keeps only the first 64 members.

```c
int iec_report_reason(const uint8_t *pdu, size_t len, uint8_t *reason, size_t cap, int *nmem);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `pdu` | in | `const uint8_t *` | Report PDU. |
| `len` | in | `size_t` | PDU byte count. |
| `reason` | out | `uint8_t *` | 1 byte per member; may be null to count members only. |
| `cap` | in | `size_t` | reason capacity. |
| `nmem` | out | `int *` | Data-set member count; may be null. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_report_reasm"></a>
<details>
<summary><code>iec_report_reasm</code> — Append one report segment into the caller buffer</summary>

Append one report segment into the caller buffer. Zero `acc` before the first segment. Later segments must keep the same RptID, and SubSeqNum must increase by one. The report is complete when `more_seg` is 0. `iec_report_parse` still decodes one segment at a time.

```c
int iec_report_reasm(IecRptPdu *acc, uint8_t *data, size_t cap, size_t *data_len, const uint8_t *pdu, size_t len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `acc` | in/out | `IecRptPdu *` | Accumulated report header. Zero before the first segment. |
| `data` | out | `uint8_t *` | Accumulated member data. |
| `cap` | in | `size_t` | data capacity. |
| `data_len` | in/out | `size_t *` | Bytes accumulated so far. 0 before the first segment. |
| `pdu` | in | `const uint8_t *` | This segment. |
| `len` | in | `size_t` | Segment byte count. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>
