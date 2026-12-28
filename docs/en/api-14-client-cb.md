# 14. Client control blocks, setting groups, GI
[Language](../../README.md) · [中文](../api-14-client-cb.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-14">14. Client control blocks, setting groups, GI</h3>

The client enables or disables reports, GOOSE, sampled values, and logs; changes trigger conditions, data sets, and destination addresses; switches setting groups; and issues GI. Enable always uses `iec_client_cb_enable`. While a control block is enabled, most configuration writes are rejected.

<a id="fn-iec_client_get_rcb"></a>
<details>
<summary><code>iec_client_get_rcb</code> — Read the current attributes of a buffered or unbuffered report control block</summary>

Read the current attributes of a buffered or unbuffered report control block. If any item fails to read, the whole call fails; unread fields are not left as 0.

```c
int iec_client_get_rcb(IecClient *client, const char *domain, const char *item, IecRcbInfo *info);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `info` | out | `IecRcbInfo *` | Writes BRCB/URCB. item is LN$BR$name or LN$RP$name. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_get_gocb"></a>
<details>
<summary><code>iec_client_get_gocb</code> — Read the current attributes of a GOOSE control block</summary>

Read the current attributes of a GOOSE control block.

```c
int iec_client_get_gocb(IecClient *client, const char *domain, const char *item, IecGoCbInfo *info);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `info` | out | `IecGoCbInfo *` | Writes GoCB (including DstAddress). item is LN$GO$name. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_get_svcb"></a>
<details>
<summary><code>iec_client_get_svcb</code> — Read the current attributes of a multicast or unicast sampled-value control block</summary>

Read the current attributes of a multicast or unicast sampled-value control block. Includes SvCBRef (from Ed2; if an Ed1 peer has no such item, the field stays an empty string).

```c
int iec_client_get_svcb(IecClient *client, const char *domain, const char *item, IecSvCbInfo *info);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `info` | out | `IecSvCbInfo *` | Writes MSVCB/USVCB. item is LN$MS$name or LN$US$name. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_get_sgcb"></a>
<details>
<summary><code>iec_client_get_sgcb</code> — Read the current attributes of a setting-group control block</summary>

Read the current attributes of a setting-group control block.

```c
int iec_client_get_sgcb(IecClient *client, const char *domain, const char *item, IecSgCbInfo *info);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `info` | out | `IecSgCbInfo *` | Writes SGCB. item is typically LN$SP$SGCB. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_sg_select_active"></a>
<details>
<summary><code>iec_client_sg_select_active</code> — Switch the currently active setting group; group numbers start at 1</summary>

Switch the currently active setting group; group numbers start at 1.

```c
int iec_client_sg_select_active(IecClient *client, const char *domain, const char *item, uint32_t sg);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `sg` | in | `uint32_t` | Setting group number, starting at 1. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_sg_select_edit"></a>
<details>
<summary><code>iec_client_sg_select_edit</code> — Select the setting group to edit; group numbers start at 1</summary>

Select the setting group to edit; group numbers start at 1.

```c
int iec_client_sg_select_edit(IecClient *client, const char *domain, const char *item, uint32_t sg);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `sg` | in | `uint32_t` | Setting group number, starting at 1. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_sg_confirm"></a>
<details>
<summary><code>iec_client_sg_confirm</code> — Confirm the edit group; new settings are readable only after switching to the active group</summary>

Confirm the edit group; new settings are readable only after switching to the active group.

```c
int iec_client_sg_confirm(IecClient *client, const char *domain, const char *item);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_get_lcb"></a>
<details>
<summary><code>iec_client_get_lcb</code> — Read the current attributes of a log control block</summary>

Read the current attributes of a log control block.

```c
int iec_client_get_lcb(IecClient *client, const char *domain, const char *item, IecLcbInfo *info);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `info` | out | `IecLcbInfo *` | Writes LCB. item is LN$LG$name. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_cb_enable"></a>
<details>
<summary><code>iec_client_cb_enable</code> — Enable or disable a control block: report delivery, GOOSE publish, sampled-value publish, logging</summary>

Enable or disable a control block: report delivery, GOOSE publish, sampled-value publish, logging.

```c
int iec_client_cb_enable(IecClient *client, const char *domain, const char *item, int enabled);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$BR$name, LN$GO$name, LN$MS$name, LN$LG$name, and so on. |
| `enabled` | in | `int` | Non-zero enables, 0 disables. |

**Returns:** IEC_OK(0) on success; SGCB and other unrecognized items return IEC_ERR_ARG.

</details>

<a id="fn-iec_client_cb_enabled"></a>
<details>
<summary><code>iec_client_cb_enabled</code> — Read whether the control block is currently enabled (0 off, 1 on)</summary>

Read whether the control block is currently enabled (0 off, 1 on).

```c
int iec_client_cb_enabled(IecClient *client, const char *domain, const char *item, int *enabled);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | Control block, or already carrying *$Ena. |
| `enabled` | out | `int *` | Writes 0 or 1. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_report_gi"></a>
<details>
<summary><code>iec_client_report_gi</code> — Issue GI for this report and send the current data set immediately</summary>

Issue GI for this report and send the current data set immediately.

```c
int iec_client_report_gi(IecClient *client, const char *domain, const char *item);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_report_purge"></a>
<details>
<summary><code>iec_client_report_purge</code> — Clear buffered entries in a buffered report; unbuffered reports have no such item</summary>

Clear buffered entries in a buffered report; unbuffered reports have no such item. Fails if RptEna is true.

```c
int iec_client_report_purge(IecClient *client, const char *domain, const char *item);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0. |
| `item` | in | `const char *` | Control block such as LN$BR$name; may also carry `$PurgeBuf`. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_report_sync"></a>
<details>
<summary><code>iec_client_report_sync</code> — Align the buffer by entry identifier: drop cached reports whose number is not greater than id; unbuffered reports have no such item</summary>

Align the buffer by entry identifier: drop cached reports whose number is not greater than id; unbuffered reports have no such item. Fails if RptEna is true.

```c
int iec_client_report_sync(IecClient *client, const char *domain, const char *item, const uint8_t id[8]);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$BR$ instance, or already carrying `$EntryID`. |
| `id` | in | `const uint8_t [8]` | 8-byte EntryID. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_report_optflds"></a>
<details>
<summary><code>iec_client_report_optflds</code> — Set report optional fields (sequence number, timestamp, data set name, and so on; 10 bits); cannot change while the report is enabled</summary>

Set report optional fields (sequence number, timestamp, data set name, and so on; 10 bits); cannot change while the report is enabled.

```c
int iec_client_report_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$BR$ or LN$RP$ instance, or already carrying `$OptFlds`. |
| `bits` | in | `uint32_t` | OptFlds, 10 bits. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_report_trgops"></a>
<details>
<summary><code>iec_client_report_trgops</code> — Set report trigger conditions (data change, quality change, GI, and so on; 6 bits); cannot change while the report is enabled</summary>

Set report trigger conditions (data change, quality change, GI, and so on; 6 bits); cannot change while the report is enabled.

```c
int iec_client_report_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$BR$ or LN$RP$ instance, or already carrying `$TrgOps`. |
| `bits` | in | `uint32_t` | TrgOps, 6 bits. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_report_buftm"></a>
<details>
<summary><code>iec_client_report_buftm</code> — Set report buffer wait time (milliseconds; send when it expires); cannot change while the report is enabled</summary>

Set report buffer wait time (milliseconds; send when it expires); cannot change while the report is enabled.

```c
int iec_client_report_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$BR$ or LN$RP$ instance, or already carrying `$BufTm`. |
| `ms` | in | `uint32_t` | BufTm, milliseconds. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_report_intgpd"></a>
<details>
<summary><code>iec_client_report_intgpd</code> — Set report integrity period (milliseconds; send full data when it expires; 0 means do not send periodically); cannot change while the report is enabled</summary>

Set report integrity period (milliseconds; send full data when it expires; 0 means do not send periodically); cannot change while the report is enabled.

```c
int iec_client_report_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$BR$ or LN$RP$ instance, or already carrying `$IntgPd`. |
| `ms` | in | `uint32_t` | IntgPd, milliseconds. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_report_rptid"></a>
<details>
<summary><code>iec_client_report_rptid</code> — Set the report identifier string; cannot change while the report is enabled</summary>

Set the report identifier string; cannot change while the report is enabled. `rptid` must contain only ISO 646 printable characters.

```c
int iec_client_report_rptid(IecClient *client, const char *domain, const char *item, const char *rptid);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$BR$ or LN$RP$ instance, or already carrying `$RptID`. |
| `rptid` | in | `const char *` | RptID visible string. Must contain only ISO 646 printable characters. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_report_datset"></a>
<details>
<summary><code>iec_client_report_datset</code> — Set the data set bound to the report; cannot change while the report is enabled</summary>

Set the data set bound to the report; cannot change while the report is enabled.

```c
int iec_client_report_datset(IecClient *client, const char *domain, const char *item, const char *datset);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$BR$ or LN$RP$ instance, or already carrying `$DatSet`. |
| `datset` | in | `const char *` | Data set name. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_gocb_mintime"></a>
<details>
<summary><code>iec_client_gocb_mintime</code> — Set the shortest GOOSE retransmission interval after an event (milliseconds); cannot change while publishing</summary>

Set the shortest GOOSE retransmission interval after an event (milliseconds); cannot change while publishing.

```c
int iec_client_gocb_mintime(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$GO$ instance, or already carrying `$MinTime`. |
| `ms` | in | `uint32_t` | MinTime, milliseconds. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_gocb_maxtime"></a>
<details>
<summary><code>iec_client_gocb_maxtime</code> — Set the GOOSE heartbeat retransmission interval after the stream is stable (milliseconds); cannot change while publishing</summary>

Set the GOOSE heartbeat retransmission interval after the stream is stable (milliseconds); cannot change while publishing.

```c
int iec_client_gocb_maxtime(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$GO$ instance, or already carrying `$MaxTime`. |
| `ms` | in | `uint32_t` | MaxTime, milliseconds. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_gocb_goid"></a>
<details>
<summary><code>iec_client_gocb_goid</code> — Set the GOOSE application identifier; cannot change while publishing</summary>

Set the GOOSE application identifier; cannot change while publishing.

```c
int iec_client_gocb_goid(IecClient *client, const char *domain, const char *item, const char *goid);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$GO$ instance, or already carrying `$GoID`. |
| `goid` | in | `const char *` | GoID visible string. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_gocb_datset"></a>
<details>
<summary><code>iec_client_gocb_datset</code> — Set the data set bound to GOOSE; cannot change while publishing</summary>

Set the data set bound to GOOSE; cannot change while publishing.

```c
int iec_client_gocb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$GO$ instance, or already carrying `$DatSet`. |
| `datset` | in | `const char *` | Data set name. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_gocb_fixed"></a>
<details>
<summary><code>iec_client_gocb_fixed</code> — Set whether integers in GOOSE messages use fixed-length encoding; present from edition 2.1; cannot change while publishing</summary>

Set whether integers in GOOSE messages use fixed-length encoding. This item is present from edition 2.1; cannot change while publishing. A configuration change increments the configuration revision.

```c
int iec_client_gocb_fixed(IecClient *client, const char *domain, const char *item, int enable);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$GO$ instance, or already carrying the fixed-length switch attribute name. |
| `enable` | in | `int` | Non-zero: fixed length (4-byte integers); 0: compressed. |

**Returns:** IEC_OK(0) on success; editions 1/2 have no such item; fails while publishing.

</details>

<a id="fn-iec_client_svcb_smprate"></a>
<details>
<summary><code>iec_client_svcb_smprate</code> — Set the sample rate; cannot change while publishing</summary>

Set the sample rate; a value above 65535 fails. Cannot change while publishing.

```c
int iec_client_svcb_smprate(IecClient *client, const char *domain, const char *item, uint32_t rate);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$MS$ or LN$US$ instance, or already carrying `$SmpRate`. |
| `rate` | in | `uint32_t` | SmpRate. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_svcb_svid"></a>
<details>
<summary><code>iec_client_svcb_svid</code> — Set the multicast/unicast sampled-value identifier; cannot change while publishing</summary>

Set the multicast/unicast sampled-value identifier; cannot change while publishing.

```c
int iec_client_svcb_svid(IecClient *client, const char *domain, const char *item, const char *svid);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | Control block, or already carrying `$MsvID` / `$UsvID`. |
| `svid` | in | `const char *` | Sampled-value identifier. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_svcb_smpmod"></a>
<details>
<summary><code>iec_client_svcb_smpmod</code> — Set the sampling mode (per cycle, per second, and so on); edition 1 has no such item; cannot change while publishing</summary>

Set the sampling mode (per cycle, per second, and so on); only 0/1/2. Edition 1 has no such item; cannot change while publishing.

```c
int iec_client_svcb_smpmod(IecClient *client, const char *domain, const char *item, uint32_t mod);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$MS$ or LN$US$ instance, or already carrying `$SmpMod`. |
| `mod` | in | `uint32_t` | SmpMod: 0 per cycle, 1 per second, 2 per second with no synchronization requirement. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_svcb_smpsynch"></a>
<details>
<summary><code>iec_client_svcb_smpsynch</code> — Set the sample synchronization flag: 0 unsynchronized, 1 local, 2 global; cannot change while publishing</summary>

The client writes the synchronization flag of a multicast/unicast sampled-value control block; it is encoded into the sampled-value message. Only 0/1/2. Cannot change while publishing. A configuration change increments the configuration revision.

```c
int iec_client_svcb_smpsynch(IecClient *client, const char *domain, const char *item, uint32_t synch);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$MS$ or LN$US$ instance, or already carrying `$SmpSynch`. |
| `synch` | in | `uint32_t` | 0 unsynchronized, 1 local clock, 2 global clock. |

**Returns:** IEC_OK(0) on success; fails while publishing.

</details>

<a id="fn-iec_client_svcb_noasdu"></a>
<details>
<summary><code>iec_client_svcb_noasdu</code> — Set how many sample blocks go in one Ethernet frame (1–255); cannot change while publishing</summary>

Set how many sample blocks go in one Ethernet frame (1–255); cannot change while publishing.

```c
int iec_client_svcb_noasdu(IecClient *client, const char *domain, const char *item, uint32_t n);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$MS$ or LN$US$ instance, or already carrying `$noASDU`. |
| `n` | in | `uint32_t` | Number of ASDUs in one frame, 1..255. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_svcb_optflds"></a>
<details>
<summary><code>iec_client_svcb_optflds</code> — Set sampled-value optional fields (timestamp, sample rate, and so on; 8 bits); cannot change while publishing</summary>

Set sampled-value optional fields (timestamp, sample rate, and so on; 8 bits); cannot change while publishing.

```c
int iec_client_svcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$MS$ or LN$US$ instance, or already carrying `$OptFlds`. |
| `bits` | in | `uint32_t` | OptFlds, 8 bits. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_svcb_fixed"></a>
<details>
<summary><code>iec_client_svcb_fixed</code> — Set whether integers in sampled-value messages use fixed-length encoding; present from edition 2.1; cannot change while publishing</summary>

The client writes the fixed-length switch of a multicast/unicast sampled-value control block. This item is present from edition 2.1; cannot change while publishing. A configuration change increments the configuration revision. Editions 1/2 have no such item.

```c
int iec_client_svcb_fixed(IecClient *client, const char *domain, const char *item, int enable);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$MS$ or LN$US$ instance, or already carrying `$FixedOffs`. |
| `enable` | in | `int` | Non-zero: fixed-length integers; 0: compressed. |

**Returns:** IEC_OK(0) on success; editions 1/2 have no such item; fails while publishing.

</details>

<a id="fn-iec_client_svcb_datset"></a>
<details>
<summary><code>iec_client_svcb_datset</code> — Set the data set bound to sampled values; cannot change while publishing</summary>

Set the data set bound to sampled values; cannot change while publishing.

```c
int iec_client_svcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$MS$ or LN$US$ instance, or already carrying `$DatSet`. |
| `datset` | in | `const char *` | Data set name. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_lcb_trgops"></a>
<details>
<summary><code>iec_client_lcb_trgops</code> — Set log trigger conditions (data change and so on; 6 bits); cannot change while logging</summary>

Set log trigger conditions (data change and so on; 6 bits); cannot change while logging.

```c
int iec_client_lcb_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$LG$ instance, or already carrying `$TrgOps`. |
| `bits` | in | `uint32_t` | TrgOps, 6 bits. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_lcb_intgpd"></a>
<details>
<summary><code>iec_client_lcb_intgpd</code> — Set log integrity period (milliseconds; 0 means do not log periodically); cannot change while logging</summary>

Set log integrity period (milliseconds; 0 means do not log periodically); cannot change while logging.

```c
int iec_client_lcb_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$LG$ instance, or already carrying `$IntgPd`. |
| `ms` | in | `uint32_t` | IntgPd, milliseconds. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_lcb_buftm"></a>
<details>
<summary><code>iec_client_lcb_buftm</code> — Set log buffer wait time (milliseconds); cannot change while logging</summary>

Set log buffer wait time (milliseconds); cannot change while logging.

```c
int iec_client_lcb_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$LG$ instance, or already carrying `$BufTm`. |
| `ms` | in | `uint32_t` | BufTm, milliseconds. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_lcb_datset"></a>
<details>
<summary><code>iec_client_lcb_datset</code> — Set the data set bound to the log; cannot change while logging</summary>

Set the data set bound to the log; cannot change while logging.

```c
int iec_client_lcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$LG$ instance, or already carrying `$DatSet`. |
| `datset` | in | `const char *` | Data set name. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_lcb_logref"></a>
<details>
<summary><code>iec_client_lcb_logref</code> — Set the log reference (which log to write); an empty string fails; cannot change while logging</summary>

The client specifies which log this log control block writes entries into. An empty string fails. Cannot change while logging. You may write a log name or `domain/log name`; a read returns `domain/log name`.

```c
int iec_client_lcb_logref(IecClient *client, const char *domain, const char *item, const char *logref);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$LG$ instance, or already carrying `$LogRef`. |
| `logref` | in | `const char *` | Log name or object reference; must not be empty. |

**Returns:** IEC_OK(0) on success; fails if logging is enabled or a parameter is empty.

</details>

<a id="fn-iec_client_lcb_optflds"></a>
<details>
<summary><code>iec_client_lcb_optflds</code> — Set which optional fields log entries carry (sequence number, timestamp, and so on; 8 bits); cannot change while logging</summary>

Set which optional fields log entries carry (sequence number, timestamp, and so on; 8 bits); cannot change while logging.

```c
int iec_client_lcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$LG$ instance, or already carrying `$OptFlds`. |
| `bits` | in | `uint32_t` | 8-bit optional fields. |

**Returns:** IEC_OK(0) on success; fails while logging.

</details>

<a id="fn-iec_client_cb_reserve"></a>
<details>
<summary><code>iec_client_cb_reserve</code> — Reserve a control block: unbuffered report/unicast sampled values write 0 or 1; buffered report/setting group write remaining seconds, 0 releases</summary>

Reserve a control block: unbuffered report/unicast sampled values write 0 or 1; buffered report/setting group write remaining seconds, 0 releases. The second count must not be negative, and converting it to milliseconds must not exceed a 32-bit unsigned value.

```c
int iec_client_cb_reserve(IecClient *client, const char *domain, const char *item, int32_t resv_tms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$RP$name, LN$BR$name, or LN$SP$SGCB. |
| `resv_tms` | in | `int32_t` | URCB: non-zero reserves; BRCB/SGCB: seconds, 0 releases. |

**Returns:** IEC_OK(0) on success; fails if the edition has no such attribute.

</details>

<a id="fn-iec_client_cb_reserved"></a>
<details>
<summary><code>iec_client_cb_reserved</code> — Read reservation status: unbuffered report/unicast sampled values are 0 or 1; buffered report/setting group are remaining seconds, exclusive is -1</summary>

Read reservation status: unbuffered report/unicast sampled values are 0 or 1; buffered report/setting group are remaining seconds, exclusive is -1.

```c
int iec_client_cb_reserved(IecClient *client, const char *domain, const char *item, int32_t *resv_tms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | Control block, or already carrying `$Resv` / `$ResvTms`. |
| `resv_tms` | out | `int32_t *` | URCB is 0/1; BRCB/SGCB is remaining seconds. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_phyaddr"></a>
<details>
<summary><code>iec_client_read_phyaddr</code> — Read the GOOSE/sampled-value destination address (MAC address, priority, VLAN, application identifier)</summary>

Read the GOOSE/sampled-value destination address (MAC address, priority, VLAN, application identifier).

```c
int iec_client_read_phyaddr(IecClient *client, const char *domain, const char *item, uint8_t mac[6],
                            uint8_t *prio, uint16_t *vlan, uint16_t *appid);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$GO$name or LN$MS$name / LN$US$name. |
| `mac` | out | `uint8_t[6]` | Destination MAC. |
| `prio` | out | `uint8_t *` | VLAN priority. |
| `vlan` | out | `uint16_t *` | VLAN ID. |
| `appid` | out | `uint16_t *` | APPID. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_phyaddr"></a>
<details>
<summary><code>iec_client_write_phyaddr</code> — Write the GOOSE/sampled-value destination address; PRIORITY 0–7, VLAN-ID 0–4095; cannot change while publishing</summary>

Write the GOOSE/sampled-value destination address. `prio` must be 0–7 (802.1Q PCP), `vlan` must be 0–4095; out of range returns `IEC_ERR_ARG`. Cannot change while publishing.

```c
int iec_client_write_phyaddr(IecClient *client, const char *domain, const char *item, const uint8_t mac[6],
                             uint8_t prio, uint16_t vlan, uint16_t appid);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | LN$GO$name or LN$MS$name / LN$US$name. |
| `mac` | in | `const uint8_t[6]` | Destination MAC. |
| `prio` | in | `uint8_t` | VLAN priority, 0–7. |
| `vlan` | in | `uint16_t` | VLAN ID, 0–4095. |
| `appid` | in | `uint16_t` | APPID. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>
