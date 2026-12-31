# 7. In-process logs and files
[Language](../../README.md) · [中文](../api-07-log-file.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-7">7. In-process logs and files</h3>

Attach file contents and log entries to the in-process model for MMS file services and log queries. Client file pull and log read are in groups 13 and 15. One Journal holds at most 4096 entries; when full, the oldest entry is dropped.

<a id="fn-iec_lcb_count"></a>
<details>
<summary><code>iec_lcb_count</code> — Number of log control blocks in the model</summary>

Number of log control blocks in the model. A null model returns 0.

```c
int iec_lcb_count(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |

**Return:** LCB count; a null model returns 0.

</details>

<a id="fn-iec_lcb_id"></a>
<details>
<summary><code>iec_lcb_id</code> — LogRef of LCB at index (SCL logName)</summary>

LogRef of the LCB at index. After SCL `logName` is loaded, MMS write may change it.

```c
const char *iec_lcb_id(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |

**Return:** LogRef; out of range or a null model returns NULL.

</details>

<a id="fn-iec_lcb_item"></a>
<details>
<summary><code>iec_lcb_item</code> — MMS name LN$LG$name of LCB at index</summary>

Write the LCB at index as MMS object name `LN$LG$name`.

```c
int iec_lcb_item(const IecModel *model, int index, char *item, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |
| `item` | out | `char *` | Receives the MMS object name. |
| `cap` | in | `size_t` | item buffer capacity. |

**Return:** IEC_OK(0) on success; not found `IEC_ERR_NOT_FOUND`; null argument or buffer too small `IEC_ERR_ARG`.

</details>

<a id="fn-iec_lcb_datset"></a>
<details>
<summary><code>iec_lcb_datset</code> — DatSet of LCB at index (SCL datSet name)</summary>

Short name of the data set bound to the LCB at index. Unbound or out of range returns NULL.

```c
const char *iec_lcb_datset(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |

**Return:** DatSet name; unbound, out of range, or a null model returns NULL.

</details>

<a id="fn-iec_lcb_enabled"></a>
<details>
<summary><code>iec_lcb_enabled</code> — Whether LCB at index is logging</summary>

Current LogEna of the LCB at index. SCL `logEna` defaults to true; 0 when there is no DatSet or LogRef.

```c
int iec_lcb_enabled(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |

**Return:** 1 while logging, 0 when stopped; a null model or out of range returns 0. If SCL Services does not enable GetCBValues, returns 0. If Services is omitted, the call is allowed.

</details>

<a id="fn-iec_lcb_enable"></a>
<details>
<summary><code>iec_lcb_enable</code> — IED side: start or stop log recording</summary>

The IED application starts or stops log recording itself. Non-zero `enabled` records logs. Cannot enable when there is no DatSet or LogRef. If SCL Services does not enable logging, or LogSettings `logEna=Fix`, returns `IEC_ERR_STATE`. For remote client enable/disable, use `iec_client_cb_enable`.

```c
int iec_lcb_enable(IecModel *model, int index, int enabled);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |
| `enabled` | in | `int` | Non-zero records logs; 0 stops. |

**Return:** IEC_OK(0) on success; null argument or out of range `IEC_ERR_ARG`.

</details>

<a id="fn-iec_lcb_info"></a>
<details>
<summary><code>iec_lcb_info</code> — IED side: read current attributes of LCB at index</summary>

Read DatSet, LogRef, LogEna, TrgOps, IntgPd, BufTm, OldEntr, NewEntr, OldEntrTm, NewEntrTm, and OptFlds in one call. Fields match `iec_client_get_lcb`. DatSet is written as `domain/LN$name`; LogRef as `domain/log name`. TrgOps uses the 8-1 bit string (data-change starts at bit1). If SCL Services does not enable GetCBValues, returns `IEC_ERR_STATE`. If Services is omitted, the call is allowed.

```c
int iec_lcb_info(const IecModel *model, int index, IecLcbInfo *info);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |
| `info` | out | `IecLcbInfo *` | Receives the attributes. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`.

</details>

<a id="fn-iec_lcb_set_trgops"></a>
<details>
<summary><code>iec_lcb_set_trgops</code> — IED side: write log trigger options; fails while logging</summary>

Write TrgOps. bits use the 8-1 bit string, same as `iec_lcb_info`. While logging, or if LogSettings trgOps is Fix, returns `IEC_ERR_STATE`.

```c
int iec_lcb_set_trgops(IecModel *model, int index, uint32_t bits);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |
| `bits` | in | `uint32_t` | 8-1 TrgOps. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; while logging `IEC_ERR_STATE`.

</details>

<a id="fn-iec_lcb_set_intgpd"></a>
<details>
<summary><code>iec_lcb_set_intgpd</code> — IED side: write log integrity period; fails while logging</summary>

Write IntgPd in milliseconds. 0 means do not log on a period. Integrity entries are written when due only if TrgOps has period enabled.

```c
int iec_lcb_set_intgpd(IecModel *model, int index, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |
| `ms` | in | `uint32_t` | Integrity period in milliseconds. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; while logging `IEC_ERR_STATE`.

</details>

<a id="fn-iec_lcb_set_buftm"></a>
<details>
<summary><code>iec_lcb_set_buftm</code> — IED side: write log buffer wait time; fails while logging</summary>

Write BufTm in milliseconds. When greater than 0, changes in the window are merged into one entry, and tick writes it when due.

```c
int iec_lcb_set_buftm(IecModel *model, int index, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |
| `ms` | in | `uint32_t` | Buffer wait time in milliseconds. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; while logging `IEC_ERR_STATE`.

</details>

<a id="fn-iec_lcb_set_datset"></a>
<details>
<summary><code>iec_lcb_set_datset</code> — IED side: change the log data set; fails while logging</summary>

Change DatSet. An empty string unbinds. Logs have no ConfRev. If SCL Services does not enable logging, returns `IEC_ERR_STATE`.

```c
int iec_lcb_set_datset(IecModel *model, int index, const char *datset);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |
| `datset` | in | `const char *` | Data set name. Empty string unbinds. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; data set not found `IEC_ERR_NOT_FOUND`; while logging `IEC_ERR_STATE`.

</details>

<a id="fn-iec_lcb_set_logref"></a>
<details>
<summary><code>iec_lcb_set_logref</code> — IED side: write the log reference; fails while logging</summary>

Write LogRef. An empty string fails.

```c
int iec_lcb_set_logref(IecModel *model, int index, const char *logref);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |
| `logref` | in | `const char *` | Log reference. |

**Return:** IEC_OK(0) on success; null pointer, empty string, or out of range `IEC_ERR_ARG`; while logging `IEC_ERR_STATE`.

</details>

<a id="fn-iec_lcb_set_optflds"></a>
<details>
<summary><code>iec_lcb_set_optflds</code> — IED side: write log optional fields; fails while logging</summary>

Write OptFlds, 8 bits. While logging, returns `IEC_ERR_STATE`.

```c
int iec_lcb_set_optflds(IecModel *model, int index, uint32_t bits);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | LCB index from 0. |
| `bits` | in | `uint32_t` | Optional fields of log entries. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; while logging `IEC_ERR_STATE`.

</details>

<a id="fn-iec_log_write"></a>
<details>
<summary><code>iec_log_write</code> — Append one text entry to a named in-process log</summary>

Append one text entry to a named in-process log. Entry time is Unix seconds at write. `text` must not be empty and may contain only ISO 646 printable characters. One Journal holds at most 4096 entries; a further write drops the oldest, and EntryIDs already issued stay unchanged. A model holds at most 256 Journals.

```c
int iec_log_write(IecModel *model, const char *name, const char *text);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `name` | in | `const char *` | Log name or in-process file name. |
| `text` | in | `const char *` | Journal annotation; must not be empty; ISO 646 printable only. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_log_count"></a>
<details>
<summary><code>iec_log_count</code> — Current entry count of a named in-process log</summary>

Current entry count of a named in-process log.

```c
int iec_log_count(const IecModel *model, const char *name);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `name` | in | `const char *` | Log name or in-process file name. |

**Return:** Current entry count of that log.

</details>

<a id="fn-iec_log_status"></a>
<details>
<summary><code>iec_log_status</code> — IED-side Journal status</summary>

`entries` receives the entry count. After SCL LogControl is loaded, the corresponding log exists and the count may be 0. Log not found returns `IEC_ERR_NOT_FOUND`.

```c
int iec_log_status(const IecModel *model, const char *name, uint32_t *entries);
```

</details>

<a id="fn-iec_file_add"></a>
<details>
<summary><code>iec_file_add</code> — Add an in-process file copy to the model</summary>

Add an in-process file copy to the model. `name` must not be empty and may contain only ISO 646 printable characters. The same name overwrites. At most 256 files; each at most 64MiB. If SCL Services does not enable FileHandling, returns `IEC_ERR_STATE`. If Services is omitted, the call is allowed.

```c
int iec_file_add(IecModel *model, const char *name, const void *data, size_t len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `name` | in | `const char *` | In-process file name. Must not be empty; ISO 646 printable only. |
| `data` | in/out | `const void *` | File content or octets. |
| `len` | in | `size_t` | Length in bytes. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_file_get"></a>
<details>
<summary><code>iec_file_get</code> — Get in-process file content and length by name</summary>

Get in-process file content and length by name.

```c
int iec_file_get(const IecModel *model, const char *name, const uint8_t **data, size_t *len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `name` | in | `const char *` | Log name or in-process file name. |
| `data` | in/out | `const uint8_t **` | File content or octets. |
| `len` | in | `size_t *` | Length in bytes. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_file_delete"></a>
<details>
<summary><code>iec_file_delete</code> — Delete an in-process file from the model</summary>

Delete an in-process file from the model.

```c
int iec_file_delete(IecModel *model, const char *name);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `name` | in | `const char *` | Log name or in-process file name. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_file_rename"></a>
<details>
<summary><code>iec_file_rename</code> — Rename an in-process file (from old name, to new name)</summary>

Rename an in-process file (from old name, to new name).

```c
int iec_file_rename(IecModel *model, const char *from, const char *to);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `from` | in | `const char *` | Name before rename. |
| `to` | in | `const char *` | Name after rename. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_log_read"></a>
<details>
<summary><code>iec_log_read</code> — IED side: read all log annotations</summary>

Write each text entry of the log as one line, with a trailing newline on each line.

```c
int iec_log_read(const IecModel *model, const char *name, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `name` | in | `const char *` | Log name. |
| `buf` | out | `char *` | Multi-line text buffer. |
| `cap` | in | `size_t` | Buffer capacity. |

**Return:** `IEC_OK` on success; bad argument `IEC_ERR_ARG`; not found `IEC_ERR_NOT_FOUND`.

</details>

<a id="fn-iec_log_vars"></a>
<details>
<summary><code>iec_log_vars</code> — IED side: read Journal-variable MMS Data of log entries</summary>

Concatenate MMS Data of Journal-Variable from each log entry into `dst`. Plain-text entries written by `iec_log_write` have no variables and length 0. Entries recorded by an LCB on data-set change carry member values. Journal-Variable names are written as domain/LN$FC$data name.

```c
int iec_log_vars(const IecModel *model, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `name` | in | `const char *` | Log name. |
| `dst` | out | `uint8_t *` | MMS Data buffer. |
| `cap` | in | `size_t` | Buffer capacity. |
| `out_len` | out | `size_t *` | Actual length; may be empty. |

**Return:** `IEC_OK` on success; buffer too small `IEC_ERR_ARG`; not found `IEC_ERR_NOT_FOUND`.

</details>

<a id="fn-iec_log_after"></a>
<details>
<summary><code>iec_log_after</code> — IED-side QueryLogAfter</summary>

Take only entries after EntryID. `entry` must be 4 or 8 bytes; `n` of 0 means all. This library's Journal EntryID is 8 bytes; the sequence number is in the last 4 bytes, from 0. After the log fills to 4096 and old entries are dropped, remaining EntryIDs stay unchanged. If SCL Services does not enable logging, returns `IEC_ERR_STATE`.

```c
int iec_log_after(const IecModel *model, const char *name, const uint8_t *entry, size_t n, char *buf,
                  size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `name` | in | `const char *` | Log name. |
| `entry` | in | `const uint8_t *` | EntryID; may be empty when `n` is 0. |
| `n` | in | `size_t` | EntryID length. |
| `buf` | out | `char *` | Multi-line text buffer. |
| `cap` | in | `size_t` | Buffer capacity. |

**Return:** `IEC_OK` on success; bad argument `IEC_ERR_ARG`; not found `IEC_ERR_NOT_FOUND`.

</details>

<a id="fn-iec_log_by_time"></a>
<details>
<summary><code>iec_log_by_time</code> — IED-side QueryLogByTime</summary>

Take only entries whose time falls in `[start_ms, stop_ms]`. Start and stop are Unix seconds; on the wire they are encoded as 6-byte BinaryTime (milliseconds of the day + days since 1984). If an MMS request carries a time range, start and stop must appear as a pair and each must be 6 bytes, otherwise parsing fails.

```c
int iec_log_by_time(const IecModel *model, const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf,
                    size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `name` | in | `const char *` | Log name. |
| `start_ms` | in | `uint32_t` | Start time. |
| `stop_ms` | in | `uint32_t` | Stop time. |
| `buf` | out | `char *` | Multi-line text buffer. |
| `cap` | in | `size_t` | Buffer capacity. |

**Return:** `IEC_OK` on success; bad argument `IEC_ERR_ARG`; not found `IEC_ERR_NOT_FOUND`.

</details>

<a id="fn-iec_log_clear"></a>
<details>
<summary><code>iec_log_clear</code> — IED-side initializeJournal</summary>

Clear entries of that log; the log name is kept. OldEntr/NewEntr of the corresponding LCB are also cleared to zero. MMS initializeJournal uses the same clear path.

```c
int iec_log_clear(IecModel *model, const char *name);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `name` | in | `const char *` | Log name. |

**Return:** `IEC_OK` on success; bad argument `IEC_ERR_ARG`; not found `IEC_ERR_NOT_FOUND`.

</details>

<a id="fn-iec_log_names"></a>
<details>
<summary><code>iec_log_names</code> — In-process log names, one per line</summary>

List in-process log names already in the model. If the same log name appears in only one logical device, SCL `logName` is still used; if different logical devices share a name, it is written as `domain/log name`. Read or write of a duplicated log name must include the domain.

```c
int iec_log_names(const IecModel *model, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `buf` | out | `char *` | Multi-line name buffer. |
| `cap` | in | `size_t` | Buffer capacity. |

**Return:** `IEC_OK` on success; bad argument `IEC_ERR_ARG`. If SCL Services does not enable GetDirectory, returns `IEC_ERR_STATE`. If Services is omitted, the call is allowed.

</details>

<a id="fn-iec_file_count"></a>
<details>
<summary><code>iec_file_count</code> — Number of in-process files</summary>

Number of in-process file copies. A null model returns 0.

```c
int iec_file_count(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |

**Return:** File count; a null model returns 0.

</details>

<a id="fn-iec_file_name"></a>
<details>
<summary><code>iec_file_name</code> — In-process file name at index</summary>

In-process file name at `index`, from 0.

```c
int iec_file_name(const IecModel *model, int index, char *name, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | File index from 0. |
| `name` | out | `char *` | Name buffer. |
| `cap` | in | `size_t` | Buffer capacity. |

**Return:** `IEC_OK` on success; bad argument `IEC_ERR_ARG`; out of range `IEC_ERR_NOT_FOUND`.

</details>

<a id="fn-iec_file_dir"></a>
<details>
<summary><code>iec_file_dir</code> — In-process file directory, one file name per line</summary>

List all in-process file names, one per line.

```c
int iec_file_dir(const IecModel *model, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `buf` | out | `char *` | Multi-line name buffer. |
| `cap` | in | `size_t` | Buffer capacity. |

**Return:** `IEC_OK` on success; bad argument `IEC_ERR_ARG`.

</details>

<a id="fn-iec_file_attr"></a>
<details>
<summary><code>iec_file_attr</code> — Read file length and lastModified</summary>

Read file length and lastModified (Unix seconds). `size` and `mtime` may be empty.

```c
int iec_file_attr(const IecModel *model, const char *name, uint32_t *size, uint32_t *mtime);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `name` | in | `const char *` | File name. |
| `size` | out | `uint32_t *` | Byte count; may be empty. |
| `mtime` | out | `uint32_t *` | lastModified; may be empty. |

**Return:** `IEC_OK` on success; bad argument `IEC_ERR_ARG`; not found `IEC_ERR_NOT_FOUND`.

</details>

<a id="fn-iec_file_obtain"></a>
<details>
<summary><code>iec_file_obtain</code> — IED-side ObtainFile; source must already be in this process</summary>

Copy `source` already in this process to `dest`. If `dest` already exists, returns `IEC_ERR_STATE`. If the source is not in this process, returns `IEC_ERR_NOT_FOUND`; on the wire, ObtainFile has the server pull from the client with FileOpen. During the pull, the FileOpen response must carry frsmID and sizeOfFile, and the FileClose response must be empty. If the peer file confirm cannot be decoded, the original ObtainFile returns a file syntax error and ends this pull. Only the connection that started the pull may return the confirm.

```c
int iec_file_obtain(IecModel *model, const char *source, const char *dest);
```

</details>

<a id="fn-iec_model_set_file_chunk"></a>
<details>
<summary><code>iec_model_set_file_chunk</code> — Set the FileRead chunk limit; 0 restores 4096</summary>

Set this model's FileRead chunk limit. `n` of 0 restores the default 4096. Values above 65000 return `IEC_ERR_ARG`. Until this is called the limit stays 4096, so existing caller buffer sizes stay valid. If a caller buffer is smaller than the peer chunk, the client keeps the remainder for the next FileRead.

```c
int iec_model_set_file_chunk(IecModel *model, size_t n);
```

</details>

<a id="fn-iec_model_file_chunk"></a>
<details>
<summary><code>iec_model_file_chunk</code> — Current FileRead chunk length</summary>

Current FileRead chunk length. A NULL model returns 4096.

```c
size_t iec_model_file_chunk(const IecModel *model);
```

</details>

<a id="fn-iec_model_set_obtain_queue"></a>
<details>
<summary><code>iec_model_set_obtain_queue</code> — Whether ObtainFile queues when busy</summary>

If `on` is non-zero, a busy ObtainFile is queued. Only one pull runs at a time. The default is 0, and a busy request still returns `IEC_MMS_FILE_DENIED`. At most 8 extra requests are queued.

```c
int iec_model_set_obtain_queue(IecModel *model, int on);
```

</details>

<a id="fn-iec_model_obtain_queue"></a>
<details>
<summary><code>iec_model_obtain_queue</code> — Whether ObtainFile queueing is on</summary>

Whether ObtainFile queueing is on. A NULL model returns 0.

```c
int iec_model_obtain_queue(const IecModel *model);
```

</details>
