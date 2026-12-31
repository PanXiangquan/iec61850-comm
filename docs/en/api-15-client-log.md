# 15. Client logs and references
[Language](../../README.md) · [中文](../api-15-client-log.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-15">15. Client logs and references</h3>

The client reads and clears logs, and looks up data-set member names bound to reports, GOOSE, and sampled values by index.

<a id="fn-iec_client_log_read"></a>
<details>
<summary><code>iec_client_log_read</code> — Read all entries of the specified log into buf</summary>

Read all entries of the specified log into buf. An annotation may be an empty string or 1 character; MMS data in a Journal variable is not treated as an annotation. A variable name must not be empty and must be ISO 646. A JournalEntry must carry occurrenceTime, and either data or annotation. Paging uses the first 0x80 of the JournalEntry as EntryID, not occurrenceTime. The response service body may contain only the entry table and moreFollows. The entry table may contain only JournalEntry SEQUENCE. The data form must carry listOfVariables, and each variable name may be followed by only one MMS Data.

```c
int iec_client_log_read(IecClient *client, const char *journal, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `journal` | in | `const char *` | Log name. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_log_vars"></a>
<details>
<summary><code>iec_client_log_vars</code> — Read Journal-variable MMS Data from log entries</summary>

After QueryLog, take the MMS Data from each entry's `listOfVariables` and concatenate them into `dst`. A JournalEntry must carry occurrenceTime, and either data or annotation. Follows moreFollows for paging. Paging uses the first 0x80 of the JournalEntry as EntryID. The response service body may contain only the entry table and moreFollows. The entry table may contain only JournalEntry SEQUENCE. Each Journal-Variable name may be followed by only one Data, and it must be an MMS Data tag. Variable names recorded by an LCB are written as domain/LN$FC$data-name. One page holds at most 64 entries; paging also starts early when the encoded length is close to the negotiated PDU. If there are no variables, the length is 0.

```c
int iec_client_log_vars(IecClient *client, const char *journal, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `journal` | in | `const char *` | Log name. |
| `dst` | out | `uint8_t *` | MMS Data buffer. |
| `cap` | in | `size_t` | Buffer capacity. |
| `out_len` | out | `size_t *` | Actual length; may be empty. |

**Returns:** IEC_OK(0) on success; IEC_ERR_ARG if the buffer is too small.

</details>

<a id="fn-iec_client_log_after"></a>
<details>
<summary><code>iec_client_log_after</code> — Read only log entries after the specified entry identifier</summary>

Read only log entries after the specified entry identifier. `entry` must be 4 or 8 bytes; if `n` is 0, read all. Paging uses the first 0x80 of the JournalEntry, not occurrenceTime. The entry table may contain only JournalEntry SEQUENCE. The data form must carry listOfVariables, and each variable name may be followed by only one MMS Data.

```c
int iec_client_log_after(IecClient *client, const char *journal, const uint8_t *entry, size_t n, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `journal` | in | `const char *` | Log name. |
| `entry` | in | `const uint8_t *` | EntryID for QueryLogAfter. This library uses 8 bytes and also accepts 4 bytes. |
| `n` | in | `size_t` | Length or count, as specified for this function. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_log_by_time"></a>
<details>
<summary><code>iec_client_log_by_time</code> — Read log entries by start and stop time</summary>

Read log entries by start and stop time. Start and stop are Unix seconds, encoded on the wire as BinaryTime, the same scheme as IED-side `iec_log_by_time`. Once a request carries a time range, `rangeStart`/`rangeStop` must be a pair of 6-byte BinaryTime values; a missing side or a wrong length fails parsing. Paging uses the JournalEntry EntryID. The data form must carry listOfVariables, and each variable name may be followed by only one MMS Data.

```c
int iec_client_log_by_time(IecClient *client, const char *journal, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `journal` | in | `const char *` | Log name. |
| `start_ms` | in | `uint32_t` | QueryLogByTime start Unix seconds. |
| `stop_ms` | in | `uint32_t` | QueryLogByTime stop Unix seconds. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_log_clear"></a>
<details>
<summary><code>iec_client_log_clear</code> — Clear the specified log</summary>

Clear the specified log. The response must carry exactly one deleted-entry count. The response service body may contain only this count.

```c
int iec_client_log_clear(IecClient *client, const char *journal);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `journal` | in | `const char *` | Log name. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_log_status"></a>
<details>
<summary><code>iec_client_log_status</code> — Read the current log entry count</summary>

Read the current log entry count. The response must carry exactly one currentEntries and one 1-byte mmsDeletable. The count and mmsDeletable are taken from inside the confirmed PDU and the high-tag service. The response service body may contain only these two items. The service number is 68; older IEDs that reply with 66 are also accepted.

```c
int iec_client_log_status(IecClient *client, const char *journal, uint32_t *entries);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `journal` | in | `const char *` | Log name. |
| `entries` | out | `uint32_t *` | Current log entry count. May be NULL. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_log_names"></a>
<details>
<summary><code>iec_client_log_names</code> — List log names on the server</summary>

List log names on the server.

```c
int iec_client_log_names(IecClient *client, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_all"></a>
<details>
<summary><code>iec_client_read_all</code> — Read current values of each data object under this logical node (control blocks excluded)</summary>

Read current values of each data object under this logical node (control blocks excluded). Each data object yields one AccessResult; a successful result must be an MMS Data tag.

```c
int iec_client_read_all(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `ln` | in | `const char *` | Logical node name, e.g. LLN0, GGIO1. |
| `dst` | out | `uint8_t *` | Buffer provided by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |
| `out_len` | out | `size_t *` | Number of bytes actually written. May be NULL. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_ds_ref"></a>
<details>
<summary><code>iec_client_ds_ref</code> — Read the index-th member name of the data set bound to a control block</summary>

Read the index-th member name of the data set bound to a control block. If the buffer cannot hold the result, returns IEC_ERR_ARG and does not truncate.

```c
int iec_client_ds_ref(IecClient *client, const char *domain, const char *cb, int index, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `cb` | in | `const char *` | Control-block MMS name (GoCB / MSVCB / LCB, and so on). |
| `index` | in | `int` | DatSet member index, starting at 0. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_ds_element"></a>
<details>
<summary><code>iec_client_ds_element</code> — Look up a member's index in the data set, starting at 0</summary>

Look up a member's index in the data set, starting at 0.

```c
int iec_client_ds_element(IecClient *client, const char *domain, const char *cb, const char *member, int *index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `cb` | in | `const char *` | Control-block MMS name (GoCB / MSVCB / LCB, and so on). |
| `member` | in | `const char *` | MMS name of the data set member. |
| `index` | out | `int *` | Writes the member index in DatSet, starting at 0. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_goose_ref"></a>
<details>
<summary><code>iec_client_goose_ref</code> — Read the index-th member name of the data set bound to GOOSE</summary>

Read the index-th member name of the data set bound to GOOSE.

```c
int iec_client_goose_ref(IecClient *client, const char *domain, const char *gocb, int index, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `gocb` | in | `const char *` | LN$GO$ control-block name. |
| `index` | in | `int` | DatSet member index, starting at 0. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_goose_element"></a>
<details>
<summary><code>iec_client_goose_element</code> — Look up a member's index in the GOOSE data set</summary>

Look up a member's index in the GOOSE data set.

```c
int iec_client_goose_element(IecClient *client, const char *domain, const char *gocb, const char *member, int *index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `gocb` | in | `const char *` | LN$GO$ control-block name. |
| `member` | in | `const char *` | MMS name of the data set member. |
| `index` | out | `int *` | Writes the member index in DatSet, starting at 0. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_sv_ref"></a>
<details>
<summary><code>iec_client_sv_ref</code> — Read the index-th member name of the data set bound to sampled values</summary>

Read the index-th member name of the data set bound to sampled values.

```c
int iec_client_sv_ref(IecClient *client, const char *domain, const char *svcb, int index, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `svcb` | in | `const char *` | LN$MS$ or LN$US$ control-block name. |
| `index` | in | `int` | DatSet member index, starting at 0. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_sv_element"></a>
<details>
<summary><code>iec_client_sv_element</code> — Look up a member's index in the sampled-value data set</summary>

Look up a member's index in the sampled-value data set.

```c
int iec_client_sv_element(IecClient *client, const char *domain, const char *svcb, const char *member, int *index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `svcb` | in | `const char *` | LN$MS$ or LN$US$ control-block name. |
| `member` | in | `const char *` | MMS name of the data set member. |
| `index` | out | `int *` | Writes the member index in DatSet, starting at 0. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>


Parameters, enumerations, and structures follow this section and the header. Callers include only `iec61850.h`.


<!-- Fill in public APIs that do not yet have their own section -->
<a id="fn-iec_client_all_cb_values"></a>
<details>
<summary><code>iec_client_all_cb_values</code> — GetAllCBValues: read current MMS Data of each control block (RptEna/GoEna/SvEna, and so on), laid out in dst in order.</summary>

GetAllCBValues: read current MMS Data of each control block (RptEna/GoEna/SvEna, and so on), laid out in dst in order.

```c
int iec_client_all_cb_values(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_cancel_invoke"></a>
<details>
<summary><code>iec_client_cancel_invoke</code> — Cancel the outstanding confirmed request for the specified invoke. Fails if it has already completed or does not exist.</summary>

Cancel the outstanding confirmed request for the specified invoke. Fails if it has already completed or does not exist. Cancel-Response and Cancel-Error must return the same invoke.

```c
int iec_client_cancel_invoke(IecClient *client, uint32_t invoke);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_data_def_text"></a>
<details>
<summary><code>iec_client_data_def_text</code> — GetDataDefinition nested text, e.g. struct{stVal:bool,q:bitstr} or array[4]:float.</summary>

GetDataDefinition nested text, e.g. struct{stVal:bool,q:bitstr} or array[4]:float. Nothing may remain after the type description. Structure components must carry a name and a type; arrays must carry a count and an element type.

```c
int iec_client_data_def_text(IecClient *client, const char *domain, const char *item, char *text, size_t cap);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_edition"></a>
<details>
<summary><code>iec_client_edition</code> — Read the communication edition number of the current client session</summary>

iec_client_edition

```c
int iec_client_edition(const IecClient *client);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_edition_name"></a>
<details>
<summary><code>iec_client_edition_name</code> — Read the short communication-edition name of the current client session</summary>

iec_client_edition_name

```c
const char *iec_client_edition_name(const IecClient *client);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_file_get"></a>
<details>
<summary><code>iec_client_file_get</code> — GetFile: FileOpen/FileRead/FileClose in sequence, writing the content to dst. out_len writes the length; may be empty.</summary>

GetFile: FileOpen/FileRead/FileClose in sequence, writing the content to dst. out_len writes the length; may be empty.

```c
int iec_client_file_get(IecClient *client, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_last_invoke"></a>
<details>
<summary><code>iec_client_last_invoke</code> — invokeID of the most recently sent confirmed request. 0 if no confirmed request has been sent yet.</summary>

invokeID of the most recently sent confirmed request. 0 if no confirmed request has been sent yet. A confirmed response, confirmed error, and Cancel reply must return the same invokeID; a mismatch fails. The post_read response invokeID must also match the outstanding request.

```c
uint32_t iec_client_last_invoke(const IecClient *client);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_parse_report"></a>
<details>
<summary><code>iec_client_parse_report</code> — Read one received report and split it by optional fields. out/data may both be empty.</summary>

Read one received report and split it by optional fields. out/data may both be empty.

```c
int iec_client_parse_report(IecClient *client, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_post_read"></a>
<details>
<summary><code>iec_client_post_read</code> — Send a read request without receiving the response; occupies one outstanding slot.</summary>

Send a read request without receiving the response; occupies one outstanding slot.

```c
int iec_client_post_read(IecClient *client, const char *domain, const char *item);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_set_edition"></a>
<details>
<summary><code>iec_client_set_edition</code> — 61850 edition of the peer IED. Default is the latest edition Ed2.2 (IEC_EDITION_LATEST). The 8-1/9-2 stack is not backward compatible; an Ed1 IED requires set_edition_name("Ed1"). compat(0) still means read optional attributes when they can be read. Short names are the same as iec_edition_from_name.</summary>

61850 edition of the peer IED. Default is the latest edition Ed2.2 (IEC_EDITION_LATEST). The 8-1/9-2 stack is not backward compatible; an Ed1 IED requires set_edition_name("Ed1"). compat(0) still means read optional attributes when they can be read. Short names are the same as iec_edition_from_name.

```c
int iec_client_set_edition(IecClient *client, int edition);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_set_osi"></a>
<details>
<summary><code>iec_client_set_osi</code> — 8-1 OSI selectors. tsel/ssel/psel are hexadecimal, e.g. 0001; ap_title e.g. 1,3,9999,23; ae_qual less than 0 means do not send. A null pointer leaves that item unchanged. If unset, TSEL/SSEL=0001, PSEL=00000001. On association the called PSEL must match this side. If the peer model configured AP-title or AE-qualifier, AARQ must carry the same values.</summary>

8-1 OSI selectors. tsel/ssel/psel are hexadecimal, e.g. 0001; ap_title e.g. 1,3,9999,23; ae_qual less than 0 means do not send. A null pointer leaves that item unchanged. If unset, TSEL/SSEL=0001, PSEL=00000001. On association the called PSEL must match this side. If the peer model configured AP-title or AE-qualifier, AARQ must carry the same values.

```c
int iec_client_set_osi(IecClient *client, const char *tsel, const char *ssel, const char *psel, const char *ap_title, int ae_qual);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_post_write"></a>
<details>
<summary><code>iec_client_post_write</code> — Send a write request without receiving the response; occupies one outstanding slot.</summary>

Send a write request without receiving the response; occupies one outstanding slot. `val` must be exactly one MMS Data. Then call `iec_client_wait_mms` for the Write response.

```c
int iec_client_post_write(IecClient *client, const char *domain, const char *item, const uint8_t *val, size_t n);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_wait_mms"></a>
<details>
<summary><code>iec_client_wait_mms</code> — Receive one MMS PDU (used with post_read / post_write).</summary>

Receive one MMS PDU (used with post_read / post_write). The response must be Read or Write, and invokeID must match an unfinished request. If the peer pulls a file while waiting, FileOpen/Read/Close is answered first. An interleaved InformationReport is queued first. If non-blocking receive is incomplete, the call returns IEC_ERR_TIMEOUT and does not consume outstanding.

```c
int iec_client_wait_mms(IecClient *client, uint8_t *resp, size_t cap, size_t *out_len);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_client_write_control_cmd"></a>
<details>
<summary><code>iec_client_write_control_cmd</code> — Write Oper/SBOw/Cancel from IecCtlCmd: ctlVal may be boolean, double-point, integer, or float; includes origin. orCat must be 0 to 8, orIdent at most 64, Check only two bits, double-point ctlVal only 0 to 3.</summary>

Write Oper/SBOw/Cancel from IecCtlCmd: ctlVal may be boolean, double-point, integer, or float; includes origin. orCat must be 0 to 8, orIdent at most 64, Check only two bits, double-point ctlVal only 0 to 3.

```c
int iec_client_write_control_cmd(IecClient *client, const char *domain, const char *item, const IecCtlCmd *cmd);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_control_select_value"></a>
<details>
<summary><code>iec_control_select_value</code> — SelectWithValue: select first, then record ctlVal, ctlNum, and Test</summary>

SelectWithValue: select first, then record ctlVal, ctlNum, Test, and origin. A later Operate or TimeActivatedOperate must use the same values, otherwise the add-cause is parameter inconsistent. `orCat` must be 0–8; `orIdent` is at most 64 bytes; a longer value fails and is not truncated. If SCL Services does not enable ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_edition_allows"></a>
<details>
<summary><code>iec_edition_allows</code> — Return non-zero if edition is 0 (compat) or greater than or equal to need. need uses IEC_EDITION_2 / 2_1, and so on.</summary>

Return non-zero if edition is 0 (compat) or greater than or equal to need. need uses IEC_EDITION_2 / 2_1, and so on.

```c
int iec_edition_allows(int edition, int need);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_edition_feat_name"></a>
<details>
<summary><code>iec_edition_feat_name</code> — Feature short name, e.g. ResvTms. Unknown returns an empty string.</summary>

Feature short name, e.g. ResvTms. Unknown returns an empty string.

```c
const char *iec_edition_feat_name(int feat);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_edition_features"></a>
<details>
<summary><code>iec_edition_features</code> — Implemented capability list for this edition, comma-separated. Static string; do not free.</summary>

Implemented capability list for this edition, comma-separated. Static string; do not free.

```c
const char *iec_edition_features(int edition);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_edition_from_scl"></a>
<details>
<summary><code>iec_edition_from_scl</code> — Infer from SCL root-element version/revision/release (do not pass the Header document version here). version/revision/release may all be empty. Returns 0 if it cannot be determined.</summary>

Infer from SCL root-element version/revision/release (do not pass the Header document version here). version/revision/release may all be empty. Returns 0 if it cannot be determined.

```c
int iec_edition_from_scl(const char *version, const char *revision, const char *release);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_edition_has"></a>
<details>
<summary><code>iec_edition_has</code> — Whether this edition has feat (IEC_FEAT_*). compat(0) is treated as having every implemented capability.</summary>

Whether this edition has feat (IEC_FEAT_*). compat(0) is treated as having every implemented capability.

```c
int iec_edition_has(int edition, int feat);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_edition_ns"></a>
<details>
<summary><code>iec_edition_ns</code> — SCL namespace tag, e.g. IEC 61850-6:2007B4. Unknown returns an empty string. Do not free.</summary>

SCL namespace tag, e.g. IEC 61850-6:2007B4. Unknown returns an empty string. Do not free.

```c
const char *iec_edition_ns(int edition);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_eth_92hdr"></a>
<details>
<summary><code>iec_eth_92hdr</code> — Read APPID and the reserved1 simulation bit from a 9-2 header. Fails if source MAC multicast or length is wrong. Unsigned frames keep the original Reserved1/Reserved2 rules; a 62351-6 extension is checked with CRC.</summary>

Read APPID and the reserved1 simulation bit from a 9-2 header. Fails if source MAC multicast or length is wrong. Unsigned frames keep the original Reserved1/Reserved2 rules; a 62351-6 extension is checked with CRC.

```c
int iec_eth_92hdr(const uint8_t *frame, size_t len, uint16_t etype, uint16_t *appid, int *sim);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_eth_apdu"></a>
<details>
<summary><code>iec_eth_apdu</code> — Build an Ethernet frame: destination/source MAC, optional VLAN, EtherType, 9-2 header (APPID, length, reserved1 simulation bit). Returns 0 if it does not fit. frame is output; cap is capacity; dst/src are 6 bytes each; VLAN is added only if vlan is non-zero; prio 0–7; vlan_id 12 bits; etype IEC_ETH_GOOSE or IEC_ETH_SV; appid APPID; apdu/apdu_len already-encoded GOOSE/savPdu; sim non-zero sets the reserved1 least-significant bit.</summary>

Build an Ethernet frame: destination/source MAC, optional VLAN, EtherType, 9-2 header (APPID, length, reserved1 simulation bit). Returns 0 if it does not fit. frame is output; cap is capacity; dst/src are 6 bytes each; VLAN is added only if vlan is non-zero; prio 0–7; vlan_id 12 bits; etype IEC_ETH_GOOSE or IEC_ETH_SV; appid APPID; apdu/apdu_len already-encoded GOOSE/savPdu; sim non-zero sets the reserved1 least-significant bit.

```c
size_t iec_eth_apdu(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan, uint8_t prio, uint16_t vlan_id, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_eth_apdu_body"></a>
<details>
<summary><code>iec_eth_apdu_body</code> — Skip the Ethernet header and the 8-byte 9-2 header to get the APDU. etype is IEC_ETH_GOOSE or IEC_ETH_SV. Fails if length or reserved is wrong.</summary>

Skip the Ethernet header and the 8-byte 9-2 header to get the APDU. etype is IEC_ETH_GOOSE or IEC_ETH_SV. Fails if length or reserved is wrong.

```c
int iec_eth_apdu_body(const uint8_t *frame, size_t len, uint16_t etype, const uint8_t **apdu, size_t *apdu_n);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_eth_apdu_qinq"></a>
<details>
<summary><code>iec_eth_apdu_qinq</code> — Same as above; if vlan_outer is non-zero, insert the outer 802.1Q first, then the inner tag (QinQ).</summary>

Same as above; if vlan_outer is non-zero, insert the outer 802.1Q first, then the inner tag (QinQ).

```c
size_t iec_eth_apdu_qinq(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan, uint8_t prio, uint16_t vlan_id, uint16_t vlan_outer, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_eth_find"></a>
<details>
<summary><code>iec_eth_find</code> — Skip MAC and one or two 802.1Q tags (QinQ) and check the Ethernet type. *off points at APPID in the 9-2 header. Returns -1 if the type does not match.</summary>

Skip MAC and one or two 802.1Q tags (QinQ) and check the Ethernet type. *off points at APPID in the 9-2 header. Returns -1 if the type does not match.

```c
int iec_eth_find(const uint8_t *frame, size_t len, uint16_t etype, size_t *off);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_eth_macs"></a>
<details>
<summary><code>iec_eth_macs</code> — Take destination/source MAC (first 12 bytes of the frame). dst/src may be empty. Returns -1 if the frame is shorter than 12 bytes.</summary>

Take destination/source MAC (first 12 bytes of the frame). dst/src may be empty. Returns -1 if the frame is shorter than 12 bytes.

```c
int iec_eth_macs(const uint8_t *frame, size_t len, uint8_t dst[6], uint8_t src[6]);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_eth_tci"></a>
<details>
<summary><code>iec_eth_tci</code> — Parse the full TCI of at most two 802.1Q layers (PCP 3 bits + DEI 1 bit + VID 12 bits). If a layer is absent, the corresponding output is 0. Returns the tag count 0–2, or -1 on failure. outer/inner may be empty.</summary>

Parse the full TCI of at most two 802.1Q layers (PCP 3 bits + DEI 1 bit + VID 12 bits). If a layer is absent, the corresponding output is 0. Returns the tag count 0–2, or -1 on failure. outer/inner may be empty.

```c
int iec_eth_tci(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_eth_vlans"></a>
<details>
<summary><code>iec_eth_vlans</code> — Parse one or two 802.1Q layers. Returns the tag count 0–2, or -1 on failure. outer is the first-layer VLAN-ID (QinQ outer); inner is the second layer, 0 if there is only one layer; prio is the innermost priority. All may be empty.</summary>

Parse one or two 802.1Q layers. Returns the tag count 0–2, or -1 on failure. outer is the first-layer VLAN-ID (QinQ outer); inner is the second layer, 0 if there is only one layer; prio is the innermost priority. All may be empty.

```c
int iec_eth_vlans(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner, uint8_t *prio);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_goose_fixed"></a>
<details>
<summary><code>iec_goose_fixed</code> — Whether fixed-length encoding is currently in use.</summary>

Whether fixed-length encoding is currently in use.

```c
int iec_goose_fixed(const IecModel *model, int index);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_goose_set_qinq"></a>
<details>
<summary><code>iec_goose_set_qinq</code> — Enable or disable QinQ double VLAN on this GOOSE control block</summary>

An outer VLAN-ID above 4095 fails. Returns `IEC_ERR_STATE` while publishing.

```c
int iec_goose_set_qinq(IecModel *model, int index, uint16_t outer);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_goose_qinq"></a>
<details>
<summary><code>iec_goose_qinq</code> — Read the GOOSE QinQ outer VLAN-ID. 0 if only one tag is inserted.</summary>

Read the GOOSE QinQ outer VLAN-ID. 0 if only one tag is inserted.

```c
int iec_goose_qinq(const IecModel *model, int index, uint16_t *outer);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_log_level"></a>
<details>
<summary><code>iec_log_level</code> — Read the current log level</summary>

iec_log_level

```c
int iec_log_level(void);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_log_level_name"></a>
<details>
<summary><code>iec_log_level_name</code> — Map a log-level number to a short name</summary>

iec_log_level_name

```c
const char *iec_log_level_name(int level);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_ap_name"></a>
<details>
<summary><code>iec_model_ap_name</code> — Read the SCL AccessPoint name</summary>

iec_model_ap_name

```c
const char *iec_model_ap_name(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_edition"></a>
<details>
<summary><code>iec_model_edition</code> — Read the current model communication-edition number</summary>

iec_model_edition

```c
int iec_model_edition(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_edition_name"></a>
<details>
<summary><code>iec_model_edition_name</code> — Short name Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat. Do not free.</summary>

Short name Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat. Do not free.

```c
const char *iec_model_edition_name(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_ied_name"></a>
<details>
<summary><code>iec_model_ied_name</code> — SCL IED name and AccessPoint name. Empty string if no model is loaded.</summary>

SCL IED name and AccessPoint name. Empty string if no model is loaded.

```c
const char *iec_model_ied_name(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_ip"></a>
<details>
<summary><code>iec_model_ip</code> — Read ConnectedAP IPv4. Empty string if never written. Fails if the buffer is too small; does not truncate.</summary>

Read ConnectedAP IPv4. Empty string if never written. Fails if the buffer is too small; does not truncate.

```c
int iec_model_ip(const IecModel *model, char *dst, size_t cap);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_ip_subnet"></a>
<details>
<summary><code>iec_model_ip_subnet</code> — Read ConnectedAP IP-SUBNET.</summary>

Read ConnectedAP IP-SUBNET.

```c
int iec_model_ip_subnet(const IecModel *model, char *dst, size_t cap);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_ip_gateway"></a>
<details>
<summary><code>iec_model_ip_gateway</code> — Read ConnectedAP IP-GATEWAY.</summary>

Read ConnectedAP IP-GATEWAY.

```c
int iec_model_ip_gateway(const IecModel *model, char *dst, size_t cap);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_ipv6"></a>
<details>
<summary><code>iec_model_ipv6</code> — Read ConnectedAP IPv6</summary>

Read ConnectedAP Address IPv6. Empty string if never written. The schema requires 8 hexadecimal groups. Fails if the buffer is too small.

```c
int iec_model_ipv6(const IecModel *model, char *dst, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `dst` | out | `char *` | Address text. |
| `cap` | in | `size_t` | Buffer capacity. |

**Returns:** 0 on success; `IEC_ERR_ARG` if the model is empty or the buffer is too small.

</details>

<a id="fn-iec_model_ipv6_subnet"></a>
<details>
<summary><code>iec_model_ipv6_subnet</code> — Read ConnectedAP IPv6-SUBNET</summary>

Read IPv6-SUBNET, e.g. `/64`. Empty string if never written.

```c
int iec_model_ipv6_subnet(const IecModel *model, char *dst, size_t cap);
```

Parameters and return values are the same as `iec_model_ipv6`.

</details>

<a id="fn-iec_model_ipv6_gateway"></a>
<details>
<summary><code>iec_model_ipv6_gateway</code> — Read ConnectedAP IPv6-GATEWAY</summary>

Read IPv6-GATEWAY. Empty string if never written.

```c
int iec_model_ipv6_gateway(const IecModel *model, char *dst, size_t cap);
```

Parameters and return values are the same as `iec_model_ipv6`.

</details>

<a id="fn-iec_model_mms_port"></a>
<details>
<summary><code>iec_model_mms_port</code> — Read MMS-Port or IP-TCP-PORT. Returns 102 if never written.</summary>

Read MMS-Port or IP-TCP-PORT. Returns 102 if never written.

```c
uint16_t iec_model_mms_port(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments.

</details>

<a id="fn-iec_model_server_timeout"></a>
<details>
<summary><code>iec_model_server_timeout</code> — Read Server timeout in seconds</summary>

SCL `Server` `timeout`, default 30 seconds. The server drops the association if it receives no payload on that association within this time. Returns 0 if Server is not loaded, and does not disconnect.

```c
uint32_t iec_model_server_timeout(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Timeout in seconds; 0 if the model is empty or Server is not loaded.

</details>

<a id="fn-iec_model_auth"></a>
<details>
<summary><code>iec_model_auth</code> — Read Server Authentication bits, see IEC_AUTH_*.</summary>

Read Server Authentication bits, see IEC_AUTH_*. If none is off, password/weak are absent, and only certificate or strong is on, plaintext association fails; TLS association requires a client certificate.

```c
int iec_model_auth(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments.

</details>

<a id="fn-iec_model_services"></a>
<details>
<summary><code>iec_model_services</code> — Read SCL Services capability bits, see IEC_SVC_*.</summary>

Read SCL Services capability bits, see IEC_SVC_*. If the file omits Services, returns IEC_SVC_ALL. After Services is written, only child elements that appear in the file are enabled: GetDirectory covers GetNameList; ReadWrite covers data read/write; GetDataObjectDefinition covers IED-side GetDataDefinition; DataObjectDirectory covers IED-side GetDataDirectory; GetCBValues / GSEDir cover control blocks; GetDataSetValue / SetDataSetValue / DataSetDirectory cover data sets; TimerActivatedControl covers operations with operTm. IED-side directory and read/write use the same service bits as MMS. IED-side file APIs follow FileHandling; log query follows log services; report/GOOSE/sampled-value/log control-block writes follow the matching service. IED-side control follows ReadWrite; setting-group edit follows SettingGroups. IED-side reads of control-block attributes follow GetCBValues; GOOSE/SV may also use GSEDir. Data-set, logical-device, logical-node, and control-block counts and names follow GetDirectory; member listing follows DataSetDirectory. Control-block RptID/GoID/svID/LogRef/DatSet follow GetCBValues; GOOSE/SV may also use GSEDir. Listing log names follows GetDirectory. Controllable-object counts and names follow GetDirectory. Reading select status and ctlModel follows ReadWrite. Writing SE requires SettingGroups/SGEdit. Reading active-group settings requires SettingGroups and ReadWrite. On MMS, GetDataDefinition and GetDataDirectory both use GetVariableAccessAttributes; the server allows the call if either is present. GSSE, R-GOOSE, and R-SV fail to load.

```c
uint32_t iec_model_services(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** IEC_SVC_* bitwise OR. An empty model returns 0.

</details>

<a id="fn-iec_model_set_to_ro"></a>
<details>
<summary><code>iec_model_set_to_ro</code> — Read ValueHandling setToRO</summary>

Returns 0 if ValueHandling is omitted. If written as true, SetDataValues may change attributes with `valKind=RO`.

```c
int iec_model_set_to_ro(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Non-zero means writing RO attributes is allowed; an empty model returns 0.

</details>

<a id="fn-iec_model_assoc_max"></a>
<details>
<summary><code>iec_model_assoc_max</code> — Read DynAssociation max</summary>

Returns `0xffffffff` if DynAssociation is omitted or max is omitted. When the server accepts a new association, it rejects extra connections against this limit.

```c
uint32_t iec_model_assoc_max(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** DynAssociation max; an empty model returns 0.

</details>

<a id="fn-iec_model_physconn"></a>
<details>
<summary><code>iec_model_physconn</code> — Read the first PhysConn of ConnectedAP.</summary>

Read the first PhysConn. Each buffer may be empty; if never written, an empty string is written. Fails if a buffer is too small; does not truncate.

```c
int iec_model_physconn(const IecModel *model, char *type, size_t tcap, char *plug, size_t pcap, char *cable,
                       size_t ccap, char *port, size_t ocap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `type` / `plug` / `cable` / `port` | out | `char *` | May be empty; skip that item. |
| `tcap` / `pcap` / `ccap` / `ocap` | in | `size_t` | Matching buffer capacity. |

**Returns:** 0 on success; `IEC_ERR_ARG` if the model is empty or a buffer is too small.

</details>

<a id="fn-iec_model_ld_mod"></a>
<details>
<summary><code>iec_model_ld_mod</code> — Logical device LLN0.Mod.stVal. Default follows the same rules as Beh; returns 1 if not found.</summary>

Logical device LLN0.Mod.stVal. Default follows the same rules as Beh; returns 1 if not found.

```c
int iec_model_ld_mod(const IecModel *model, const char *domain);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_scl_edition"></a>
<details>
<summary><code>iec_model_scl_edition</code> — Effective communication edition, see IEC_EDITION_* (1=Ed1, 2=Ed2, 21=Ed2.1, 22=Ed2.2=latest). Inferred from root-element version/revision/release when SCL is loaded; missing schema defaults to the latest edition; may be overridden later.</summary>

Effective communication edition, see IEC_EDITION_* (1=Ed1, 2=Ed2, 21=Ed2.1, 22=Ed2.2=latest). Inferred from root-element version/revision/release when SCL is loaded; missing schema defaults to the latest edition; may be overridden later.

```c
int iec_model_scl_edition(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_scl_ns_release"></a>
<details>
<summary><code>iec_model_scl_ns_release</code> — Read SCL root-element release</summary>

iec_model_scl_ns_release

```c
const char *iec_model_scl_ns_release(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_scl_ns_revision"></a>
<details>
<summary><code>iec_model_scl_ns_revision</code> — Read SCL root-element revision</summary>

iec_model_scl_ns_revision

```c
const char *iec_model_scl_ns_revision(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_scl_ns_version"></a>
<details>
<summary><code>iec_model_scl_ns_version</code> — Schema on the SCL root: e.g. 2007 / B / 4. This is not the Header document version. May be an empty string.</summary>

Schema on the SCL root: e.g. 2007 / B / 4. This is not the Header document version. May be an empty string.

```c
const char *iec_model_scl_ns_version(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_scl_release"></a>
<details>
<summary><code>iec_model_scl_release</code> — Read Header release</summary>

iec_model_scl_release

```c
const char *iec_model_scl_release(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_scl_revision"></a>
<details>
<summary><code>iec_model_scl_revision</code> — Read Header revision</summary>

iec_model_scl_revision

```c
const char *iec_model_scl_revision(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_header_id"></a>
<details>
<summary><code>iec_model_header_id</code> — Read Header@id</summary>

Empty string if SCL is not loaded. `Header` and `id` are required on load.

```c
const char *iec_model_header_id(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |

**Returns:** Header@id; empty string if the model is empty or not loaded. Do not free.

</details>

<a id="fn-iec_model_scl_version"></a>
<details>
<summary><code>iec_model_scl_version</code> — Header document identifier (project file version), not the SCL schema. May be an empty string.</summary>

Header document identifier (project file version), not the SCL schema. May be an empty string.

```c
const char *iec_model_scl_version(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_set_edition"></a>
<details>
<summary><code>iec_model_set_edition</code> — Override communication behavior by IEC_EDITION_* or short name. May still be changed after the model is loaded.</summary>

Override communication behavior by IEC_EDITION_* or short name. May still be changed after the model is loaded.

```c
int iec_model_set_edition(IecModel *model, int edition);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_model_sim_active"></a>
<details>
<summary><code>iec_model_sim_active</code> — Whether Ed2 simulation is actually in effect (edition allows it and it is enabled). Always 0 for Ed1.</summary>

Whether Ed2 simulation is actually in effect (edition allows it and it is enabled). Always 0 for Ed1.

```c
int iec_model_sim_active(const IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_get_double"></a>
<details>
<summary><code>iec_node_get_double</code> — Read a FLOAT64 leaf</summary>

iec_node_get_double

```c
int iec_node_get_double(const IecNode *node, double *value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_get_int64"></a>
<details>
<summary><code>iec_node_get_int64</code> — Read a 64-bit signed integer leaf</summary>

iec_node_get_int64

```c
int iec_node_get_int64(const IecNode *node, int64_t *value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_get_octet"></a>
<details>
<summary><code>iec_node_get_octet</code> — Read an octet-string leaf</summary>

iec_node_get_octet

```c
int iec_node_get_octet(const IecNode *node, uint8_t *dst, size_t cap, size_t *out_n);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_get_uint"></a>
<details>
<summary><code>iec_node_get_uint</code> — Read an unsigned integer leaf</summary>

iec_node_get_uint

```c
int iec_node_get_uint(const IecNode *node, uint32_t *value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_get_uint64"></a>
<details>
<summary><code>iec_node_get_uint64</code> — Read a 64-bit unsigned integer leaf</summary>

iec_node_get_uint64

```c
int iec_node_get_uint64(const IecNode *node, uint64_t *value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_get_utc"></a>
<details>
<summary><code>iec_node_get_utc</code> — Read a UTC or BinaryTime leaf</summary>

iec_node_get_utc

```c
int iec_node_get_utc(const IecNode *node, uint8_t utc[8]);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_set_double"></a>
<details>
<summary><code>iec_node_set_double</code> — FLOAT64. Stored as float if the leaf is not 64-bit.</summary>

FLOAT64. Stored as float if the leaf is not 64-bit.

```c
int iec_node_set_double(IecNode *node, double value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_set_int64"></a>
<details>
<summary><code>iec_node_set_int64</code> — INT64. If the leaf is not 64-bit, the value must fit in int32.</summary>

INT64. If the leaf is not 64-bit, the value must fit in int32.

```c
int iec_node_set_int64(IecNode *node, int64_t value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_set_octet"></a>
<details>
<summary><code>iec_node_set_octet</code> — Octet-string leaf (OctetN, orIdent, Owner). n is the number of bytes written; on read, out_n may be empty.</summary>

Octet-string leaf (OctetN, orIdent, Owner). n is the number of bytes written; on read, out_n may be empty.

```c
int iec_node_set_octet(IecNode *node, const uint8_t *data, size_t n);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_set_uint"></a>
<details>
<summary><code>iec_node_set_uint</code> — Unsigned integer. Settings are written into the currently active group.</summary>

Unsigned integer. Settings are written into the currently active group.

```c
int iec_node_set_uint(IecNode *node, uint32_t value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_set_uint64"></a>
<details>
<summary><code>iec_node_set_uint64</code> — INT64U. If the leaf is not 64-bit, the value must fit in uint32.</summary>

INT64U. If the leaf is not 64-bit, the value must fit in uint32.

```c
int iec_node_set_uint64(IecNode *node, uint64_t value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_set_utc"></a>
<details>
<summary><code>iec_node_set_utc</code> — UTC time leaf (Timestamp / EntryTime). Internal 8-byte layout is the same as iec_time_from_unix; EntryTime uses BinaryTime on MMS.</summary>

UTC time leaf (Timestamp / EntryTime). Internal 8-byte layout is the same as iec_time_from_unix; EntryTime uses BinaryTime on MMS.

```c
int iec_node_set_utc(IecNode *node, const uint8_t utc[8]);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_substitute_float"></a>
<details>
<summary><code>iec_node_substitute_float</code> — Enable or disable floating-point substitution</summary>

iec_node_substitute_float

```c
int iec_node_substitute_float(IecNode *node, int enabled, float value, uint16_t quality);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_substitute_int"></a>
<details>
<summary><code>iec_node_substitute_int</code> — Enable or disable integer substitution</summary>

iec_node_substitute_int

```c
int iec_node_substitute_int(IecNode *node, int enabled, int32_t value, uint16_t quality);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_substitute_uint"></a>
<details>
<summary><code>iec_node_substitute_uint</code> — Enable or disable unsigned substitution</summary>

iec_node_substitute_uint

```c
int iec_node_substitute_uint(IecNode *node, int enabled, uint32_t value, uint16_t quality);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_node_substitute_vis"></a>
<details>
<summary><code>iec_node_substitute_vis</code> — Enable or disable visible-string substitution</summary>

iec_node_substitute_vis

```c
int iec_node_substitute_vis(IecNode *node, int enabled, const char *text, uint16_t quality);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_parse_appid"></a>
<details>
<summary><code>iec_parse_appid</code> — SCL APPID: four hex digits, optional 0x prefix. Returns -1 on failure.</summary>

SCL APPID: four hex digits, optional 0x prefix. Returns -1 on failure.

```c
int iec_parse_appid(const char *s, uint16_t *appid);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_parse_mac"></a>
<details>
<summary><code>iec_parse_mac</code> — SCL MAC-Address: AA-BB-… or colon-separated. Returns -1 on failure.</summary>

SCL MAC-Address: AA-BB-… or colon-separated. Returns -1 on failure.

```c
int iec_parse_mac(const char *s, uint8_t mac[6]);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_report_parse"></a>
<details>
<summary><code>iec_report_parse</code> — Decode a received report PDU (may include the MMS envelope or only the report structure). Writes report identifier, optional fields, segment sequence, and so on; data writes member data.</summary>

Decode a received report PDU (may include the MMS envelope or only the report structure). Writes report identifier, optional fields, segment sequence, and so on; data writes member data. Fails if optional fields are missing, EntryID is not 8 bytes, or the PDU is truncated. OptFlds may be only 9 or 10 bits; bit0 and higher bits must not be set. SqNum and SubSeqNum above 16 bits fail. ReasonCode must be 6 bits. RptID, and DatSet/dataRef if present, must not be empty. Report DatSet is written as domain/LN$data-set-name. dataRef is written as domain/LN$FC$data-name. One information report may contain only one report body. Nothing else may follow the report body. Each included member must be one MMS Data.

```c
int iec_report_parse(const uint8_t *pdu, size_t len, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_report_set_resv_excl"></a>
<details>
<summary><code>iec_report_set_resv_excl</code> — Ed2: configure exclusive reservation. If exclusive is non-zero, ResvTms reads as -1 and other clients cannot change it.</summary>

Ed2: configure exclusive reservation. If exclusive is non-zero, ResvTms reads as -1 and the client cannot change reservation, RptEna, configuration, GI, PurgeBuf, or EntryID. Cannot change while the report is enabled; a change increments ConfRev. Turning exclusive off clears the reservation.

```c
int iec_report_set_resv_excl(IecModel *model, int index, int exclusive);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_server_conn_count"></a>
<details>
<summary><code>iec_server_conn_count</code> — Number of accepted MMS connections (including those not yet associated).</summary>

Number of accepted MMS connections (including those not yet associated).

```c
int iec_server_conn_count(const IecServer *server);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_server_set_assoc_hook"></a>
<details>
<summary><code>iec_server_set_assoc_hook</code> — Association establish/release notification. fn NULL cancels.</summary>

Association establish/release notification. fn NULL cancels.

```c
void iec_server_set_assoc_hook(IecServer *server, IecAssocFn fn, void *user);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_server_set_max_conn"></a>
<details>
<summary><code>iec_server_set_max_conn</code> — Maximum MMS connections accepted at once. n is clamped to 1–IEC_MMS_ASSOC_MAX. Occupied slots are unaffected.</summary>

Maximum MMS connections accepted at once. n is clamped to 1–IEC_MMS_ASSOC_MAX. Occupied slots are unaffected.

```c
int iec_server_set_max_conn(IecServer *server, int n);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_server_set_osi"></a>
<details>
<summary><code>iec_server_set_osi</code> — Selectors used by server COTP CC / AARE, written on the model osi. Not needed if SCL already filled them. On association the called PSEL must match the model selectors. If the model configured AP-title or AE-qualifier, AARQ must match.</summary>

Selectors used by server COTP CC / AARE, written on the model osi. Not needed if SCL already filled them. On association the called PSEL must match the model selectors. If the model configured AP-title or AE-qualifier, AARQ must match.

```c
int iec_server_set_osi(IecServer *server, const char *tsel, const char *ssel, const char *psel, const char *ap_title, int ae_qual);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_set_log_hook"></a>
<details>
<summary><code>iec_set_log_hook</code> — Install a log hook. fn NULL means the library no longer reports. user is passed through to fn.</summary>

Install a log hook. fn NULL means the library no longer reports. user is passed through to fn.

```c
void iec_set_log_hook(IecLogFn fn, void *user);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_set_log_level"></a>
<details>
<summary><code>iec_set_log_level</code> — Report only records whose level is less than or equal to this value. Default IEC_LOG_INFO. The GOOSE/SV hot path uses only ERROR.</summary>

Report only records whose level is less than or equal to this value. Default IEC_LOG_INFO. The GOOSE/SV hot path uses only ERROR.

```c
void iec_set_log_level(int level);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sg_get_float"></a>
<details>
<summary><code>iec_sg_get_float</code> — Read a floating-point value from the specified setting group</summary>

iec_sg_get_float

```c
int iec_sg_get_float(const IecModel *model, const char *ref, float *value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sg_get_int"></a>
<details>
<summary><code>iec_sg_get_int</code> — Read an integer value from the specified setting group</summary>

iec_sg_get_int

```c
int iec_sg_get_int(const IecModel *model, const char *ref, int32_t *value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sg_get_uint"></a>
<details>
<summary><code>iec_sg_get_uint</code> — Read an unsigned value from the specified setting group</summary>

iec_sg_get_uint

```c
int iec_sg_get_uint(const IecModel *model, const char *ref, uint32_t *value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sg_set_float"></a>
<details>
<summary><code>iec_sg_set_float</code> — Write a floating-point setting in the edit group</summary>

iec_sg_set_float

```c
int iec_sg_set_float(IecModel *model, const char *ref, float value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sg_set_int"></a>
<details>
<summary><code>iec_sg_set_int</code> — Write an integer setting in the edit group</summary>

iec_sg_set_int

```c
int iec_sg_set_int(IecModel *model, const char *ref, int32_t value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sg_set_uint"></a>
<details>
<summary><code>iec_sg_set_uint</code> — Write an unsigned setting in the edit group</summary>

iec_sg_set_uint

```c
int iec_sg_set_uint(IecModel *model, const char *ref, uint32_t value);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sg_set_vis"></a>
<details>
<summary><code>iec_sg_set_vis</code> — Write a visible-string setting in the edit group</summary>

iec_sg_set_vis

```c
int iec_sg_set_vis(IecModel *model, const char *ref, const char *text);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sv_apply"></a>
<details>
<summary><code>iec_sv_apply</code> — Write the matching SvCB data set by svID/APPID/confRev; simulation frames are dropped when not in simulation. ExtRef applies only if serviceType=SMV or srcCBName matches the SvCB, so GOOSE virtual terminals are not written as seqData.</summary>

Write the matching SvCB data set by svID/APPID/confRev; simulation frames are dropped when not in simulation. ExtRef applies only if serviceType=SMV or srcCBName matches the SvCB, so GOOSE virtual terminals are not written as seqData. Unicode in seqData must be valid UTF-8; VisibleString must be ISO 646 printable characters only. If ClientServices is written and sv is not enabled, returns `IEC_ERR_STATE`.

```c
int iec_sv_apply(IecModel *model, const uint8_t *frame, size_t len);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sv_capture"></a>
<details>
<summary><code>iec_sv_capture</code> — Capture the current data set into the sample queue. If noASDU>1, capture several times then publish; each ASDU seqData differs.</summary>

Capture the current data set into the sample queue. If noASDU>1, capture several times then publish; each ASDU seqData differs.

```c
int iec_sv_capture(IecModel *model, int index);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sv_decode_n"></a>
<details>
<summary><code>iec_sv_decode_n</code> — Decode every ASDU in savPdu (including optional datSet/refrTm/smpRate/smpMod/gmIdentity). max is the asdu array capacity.</summary>

Decode every ASDU in savPdu (including optional datSet/refrTm/smpRate/smpMod/gmIdentity). max is the asdu array capacity. noASDU must be present and must match the actual count. Fails if svID/smpCnt/confRev/seqData is missing, a TLV is truncated, or a tag is unknown. security [1] is skipped. svID must not be empty; DatSet if present must not be empty either. Both must be ISO 646 printable characters only. noASDU, sequence-of-ASDU, and each ASDU field may appear only once.

```c
int iec_sv_decode_n(const uint8_t *frame, size_t len, IecSvAsdu *asdu, int max, int *out_n);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sv_fixed"></a>
<details>
<summary><code>iec_sv_fixed</code> — Whether this sampled-value control block uses Ed2.1 fixed-length encoding</summary>

iec_sv_fixed

```c
int iec_sv_fixed(const IecModel *model, int index);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sv_live"></a>
<details>
<summary><code>iec_sv_live</code> — Subscriber side: the latest frame of this SvCB has not timed out (default 1 second). index starts at 0; out of range returns 0.</summary>

Subscriber side: the latest frame of this SvCB has not timed out (default 1 second). index starts at 0; out of range returns 0.

```c
int iec_sv_live(const IecModel *model, int index);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sv_set_fixed"></a>
<details>
<summary><code>iec_sv_set_fixed</code> — SV INTEGER fixed length. enable has the same meaning as iec_goose_set_fixed. From Ed2.1, uses 9-2 widths.</summary>

SV INTEGER fixed length. enable has the same meaning as iec_goose_set_fixed. From Ed2.1, uses 9-2 widths. Returns `IEC_ERR_STATE` while publishing. A configuration change increments the configuration revision.

```c
int iec_sv_set_fixed(IecModel *model, int index, int enable);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sv_set_noasdu"></a>
<details>
<summary><code>iec_sv_set_noasdu</code> — Number of ASDUs published in one frame, noASDU, clamped to 1–255. Fails while publishing.</summary>

Number of ASDUs published in one frame, noASDU, clamped to 1–255. Returns `IEC_ERR_STATE` while publishing. A change increments the configuration revision.

```c
int iec_sv_set_noasdu(IecModel *model, int index, int n);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sv_set_opt"></a>
<details>
<summary><code>iec_sv_set_opt</code> — 9-2 ASDU optional-field bits, see IEC_SVOPT_*. 0 means use the default (common items all on).</summary>

9-2 ASDU optional-field bits, see IEC_SVOPT_*. 0 means use the default (common items all on). Reserved bits fail. Returns `IEC_ERR_STATE` while publishing, or if SMVSettings optFields is Fix.

```c
int iec_sv_set_opt(IecModel *model, int index, uint32_t opt);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sv_set_qinq"></a>
<details>
<summary><code>iec_sv_set_qinq</code> — Outer VLAN (QinQ). outer 0 means insert only one tag.</summary>

Outer VLAN (QinQ). outer 0 means insert only one tag. A value above 4095 fails. Returns `IEC_ERR_STATE` while publishing.

```c
int iec_sv_set_qinq(IecModel *model, int index, uint16_t outer);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_sv_qinq"></a>
<details>
<summary><code>iec_sv_qinq</code> — Read the sampled-value QinQ outer VLAN-ID. 0 if only one tag is inserted.</summary>

Read the sampled-value QinQ outer VLAN-ID. 0 if only one tag is inserted.

```c
int iec_sv_qinq(const IecModel *model, int index, uint16_t *outer);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_time_accuracy"></a>
<details>
<summary><code>iec_time_accuracy</code> — Read time accuracy (low 5 bits). utc may be empty; returns 31.</summary>

Read time accuracy (low 5 bits). utc may be empty; returns 31.

```c
int iec_time_accuracy(const uint8_t utc[8]);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_time_not_sync"></a>
<details>
<summary><code>iec_time_not_sync</code> — Clock-not-synchronized bit.</summary>

Clock-not-synchronized bit.

```c
int iec_time_not_sync(const uint8_t utc[8]);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_time_set_quality"></a>
<details>
<summary><code>iec_time_set_quality</code> — Write UTC byte 8 time quality: leap seconds known, clock failure, not synchronized, accuracy (0–24 valid bits, 31 unspecified).</summary>

Write UTC byte 8 time quality: leap seconds known, clock failure, not synchronized, accuracy (0–24 valid bits, 31 unspecified).

```c
void iec_time_set_quality(uint8_t utc[8], int leap_known, int clock_fail, int not_sync, int accuracy);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_trk_last"></a>
<details>
<summary><code>iec_trk_last</code> — Read the most recent service tracking record. service is IEC_TRK_NONE if nothing has been recorded.</summary>

Read the most recent service tracking record. service is IEC_TRK_NONE if nothing has been recorded.

```c
int iec_trk_last(const IecModel *model, IecTrk *out);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>

<a id="fn-iec_watch_refresh"></a>
<details>
<summary><code>iec_watch_refresh</code> — Ed2 subscription watch: fill St/SimSt/LastStNum/ConfRevNum from GoCBRef/SvCBRef already present in SCL.</summary>

Ed2 subscription watch: fill St/SimSt/LastStNum/ConfRevNum from GoCBRef/SvCBRef already present in SCL.

```c
void iec_watch_refresh(IecModel *model);
```

Parameters and return values follow the prototype and the header comments. If the directory buffer is too small, the call fails and does not truncate.

</details>
