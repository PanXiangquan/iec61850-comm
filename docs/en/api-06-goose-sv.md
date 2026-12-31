# 6. GOOSE / sampled values (IED)
[Language](../../README.md) · [中文](../api-06-goose-sv.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-6">6. GOOSE / sampled values (IED)</h3>

The IED builds Ethernet frames, decodes them, and writes the model. Publish GOOSE: `iec_goose_set_hook` → `enable` → `tick`. Publish sampled values: `iec_sv_publish`. Receive frames: `iec_goose_apply` / `iec_sv_apply`.

<a id="fn-iec_goose_set_hook"></a>
<details>
<summary><code>iec_goose_set_hook</code> — Install the GOOSE transmit hook; the hook receives a complete Ethernet frame (0x88B8)</summary>

Install the GOOSE transmit hook; the hook receives a complete Ethernet frame (0x88B8).

```c
void iec_goose_set_hook(IecModel *model, IecFrameFn fn, void *user);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `fn` | in | `IecFrameFn` | Called when a complete Ethernet frame is sent. NULL cancels. |
| `user` | in | `void *` | User pointer passed through to the callback; the library does not interpret it. |

**Return:** None.

</details>

<a id="fn-iec_goose_count"></a>
<details>
<summary><code>iec_goose_count</code> — Number of GOOSE control blocks in the model</summary>

Number of GOOSE control blocks in the model.

```c
int iec_goose_count(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |

**Return:** GoCB count. If SCL Services does not enable GetDirectory, returns 0. If Services is omitted, the call is allowed.

</details>

<a id="fn-iec_goose_id"></a>
<details>
<summary><code>iec_goose_id</code> — GoID of GoCB at index</summary>

GoID of the GoCB at index, corresponding to SCL `appID`. Out of range returns NULL.

```c
const char *iec_goose_id(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |

**Return:** GoID; out of range or a null model returns NULL.

</details>

<a id="fn-iec_goose_item"></a>
<details>
<summary><code>iec_goose_item</code> — MMS name LN$GO$name of GoCB at index</summary>

Write the GoCB at index as an MMS object name, for example `LLN0$GO$gcb`.

```c
int iec_goose_item(const IecModel *model, int index, char *item, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |
| `item` | out | `char *` | Receives `LN$GO$name`. |
| `cap` | in | `size_t` | item buffer capacity. |

**Return:** IEC_OK(0) on success; not found `IEC_ERR_NOT_FOUND`; null argument or buffer too small `IEC_ERR_ARG`.

</details>

<a id="fn-iec_goose_datset"></a>
<details>
<summary><code>iec_goose_datset</code> — DatSet of GoCB at index (SCL datSet name)</summary>

Short name of the data set bound to the GoCB at index. Unbound or out of range returns NULL.

```c
const char *iec_goose_datset(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |

**Return:** DatSet name; unbound, out of range, or a null model returns NULL.

</details>

<a id="fn-iec_goose_conf_rev"></a>
<details>
<summary><code>iec_goose_conf_rev</code> — ConfRev of GoCB at index</summary>

Configuration revision ConfRev of the GoCB at index. SCL `confRev` defaults to 1; after the bound data set is changed, the IED increments it.

```c
uint32_t iec_goose_conf_rev(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |

**Return:** ConfRev; a null model or out of range returns 0.

</details>

<a id="fn-iec_goose_tick"></a>
<details>
<summary><code>iec_goose_tick</code> — Advance GOOSE retransmission on the heartbeat interval</summary>

Advance GOOSE retransmission on the heartbeat interval. If a data-set member is empty or encoding fails, this frame is not sent, so `numDatSetEntries` and the allData count cannot disagree.

```c
void iec_goose_tick(IecModel *model, uint32_t now_ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `now_ms` | in | `uint32_t` | Monotonic milliseconds from iec_mono_ms(). Used for timeouts, BufTm, and GOOSE retransmission. |

**Return:** None.

</details>

<a id="fn-iec_goose_enable"></a>
<details>
<summary><code>iec_goose_enable</code> — IED side: start or stop one GOOSE publication</summary>

The IED application starts or stops GOOSE transmission itself. `index` is from 0 and matches `iec_goose_count`. For remote client enable/disable, use `iec_client_cb_enable`.

```c
int iec_goose_enable(IecModel *model, int index, int enabled);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | GOOSE control-block index from 0. |
| `enabled` | in | `int` | Non-zero starts publication; 0 stops. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_goose_enabled"></a>
<details>
<summary><code>iec_goose_enabled</code> — Whether GoCB at index is publishing</summary>

Current GoEna of the GoCB at index. After SCL is loaded, the default is 1 when a DatSet is bound; 0 when there is no DatSet, and enabling then returns `IEC_ERR_STATE`.

```c
int iec_goose_enabled(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |

**Return:** 1 while publishing, 0 when stopped; a null model or out of range returns 0. If SCL Services enables neither GetCBValues nor GSEDir, returns 0. If Services is omitted, the call is allowed.

</details>

<a id="fn-iec_goose_ied_names"></a>
<details>
<summary><code>iec_goose_ied_names</code> — Read IEDName of that GoCB</summary>

One subscriber IED name per line. Empty string if none are written. Buffer too small fails. IED names and apRef in the same control block must not repeat; a duplicate at SCL load fails.

```c
int iec_goose_ied_names(const IecModel *model, int index, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |
| `buf` | out | `char *` | Multi-line text. |
| `cap` | in | `size_t` | Buffer capacity. |

**Return:** 0 on success; bad argument or buffer too small `IEC_ERR_ARG`.

</details>

<a id="fn-iec_goose_sub_count"></a>
<details>
<summary><code>iec_goose_sub_count</code> — Number of GSEControl/IEDName subscribers</summary>

0 when there is no IEDName.

```c
int iec_goose_sub_count(const IecModel *model, int index);
```

**Return:** Count; a null model or out of range returns 0.

</details>

<a id="fn-iec_goose_sub_at"></a>
<details>
<summary><code>iec_goose_sub_at</code> — Subscriber IED name at i</summary>

Buffer too small fails; the name is not truncated.

```c
int iec_goose_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
```

**Return:** 0 on success; out of range or buffer too small `IEC_ERR_ARG`.

</details>

<a id="fn-iec_goose_st_num"></a>
<details>
<summary><code>iec_goose_st_num</code> — Current stNum of GoCB at index</summary>

Current state number of the GoCB at index. Incremented after a data change; 0 is reserved for the initial state.

```c
uint32_t iec_goose_st_num(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |

**Return:** Current stNum; a null model or out of range returns 0.

</details>

<a id="fn-iec_goose_sq_num"></a>
<details>
<summary><code>iec_goose_sq_num</code> — Current sqNum of GoCB at index</summary>

Current retransmission sequence of the GoCB at index. After a state change, counting restarts from 0.

```c
uint32_t iec_goose_sq_num(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |

**Return:** Current sqNum; a null model or out of range returns 0.

</details>

<a id="fn-iec_goose_ref"></a>
<details>
<summary><code>iec_goose_ref</code> — IED-side GetGoReference</summary>

`gocb` is `LN$GO$control block`. `index` is from 0. `buf` receives the MMS name of the data-set member.

```c
int iec_goose_ref(const IecModel *model, const char *domain, const char *gocb, int index, char *buf, size_t cap);
```

</details>

<a id="fn-iec_goose_element"></a>
<details>
<summary><code>iec_goose_element</code> — IED-side GetGOOSEElementNumber</summary>

`member` is the MMS name of a data-set member. `index` receives the number from 0.

```c
int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member, int *index);
```

</details>

<a id="fn-iec_goose_info"></a>
<details>
<summary><code>iec_goose_info</code> — IED side: read current attributes of GoCB at index</summary>

Read GoID, DatSet, GoEna, ConfRev, NdsCom, MinTime, MaxTime, DstAddress, GoCBRef, and FixedOffs in one call. Fields match `iec_client_get_gocb`. NdsCom and GoCBRef start at Ed2; FixedOffs starts at Ed2.1; earlier editions leave these fields 0 or empty. Requires GetCBValues or GSEDir. If not enabled, returns `IEC_ERR_STATE`. If Services is omitted, the call is allowed.

```c
int iec_goose_info(const IecModel *model, int index, IecGoCbInfo *info);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |
| `info` | out | `IecGoCbInfo *` | Receives the attributes. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`.

</details>

<a id="fn-iec_goose_set_min_ms"></a>
<details>
<summary><code>iec_goose_set_min_ms</code> — IED side: write the GOOSE minimum retransmission interval; must not be 0 and must not exceed MaxTime; fails while publishing</summary>

Write MinTime in milliseconds; must not be 0 and must not exceed MaxTime. After a change, ConfRev is incremented. While publishing, returns `IEC_ERR_STATE`.

```c
int iec_goose_set_min_ms(IecModel *model, int index, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |
| `ms` | in | `uint32_t` | Minimum retransmission interval in milliseconds. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; while publishing `IEC_ERR_STATE`.

</details>

<a id="fn-iec_goose_set_max_ms"></a>
<details>
<summary><code>iec_goose_set_max_ms</code> — IED side: write the GOOSE heartbeat interval; must not be 0 and must not be less than MinTime; fails while publishing. TAL is written as twice MaxTime.</summary>

Write MaxTime in milliseconds; must not be 0 and must not be less than MinTime. TAL is written as twice MaxTime. After a change, ConfRev is incremented. While publishing, returns `IEC_ERR_STATE`.

```c
int iec_goose_set_max_ms(IecModel *model, int index, uint32_t ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |
| `ms` | in | `uint32_t` | Heartbeat interval in milliseconds. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; while publishing `IEC_ERR_STATE`.

</details>

<a id="fn-iec_goose_set_id"></a>
<details>
<summary><code>iec_goose_set_id</code> — IED side: write GoID; fails while publishing</summary>

Write GoID. An empty string fails. After a change, ConfRev is incremented. While publishing, returns `IEC_ERR_STATE`. If SCL Services does not enable GOOSE, the call also fails.

```c
int iec_goose_set_id(IecModel *model, int index, const char *goid);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |
| `goid` | in | `const char *` | GOOSE application identifier. |

**Return:** IEC_OK(0) on success; null pointer, empty string, or out of range `IEC_ERR_ARG`; while publishing `IEC_ERR_STATE`.

</details>

<a id="fn-iec_goose_set_datset"></a>
<details>
<summary><code>iec_goose_set_datset</code> — IED side: change the GOOSE data set; fails while publishing</summary>

Change DatSet. An empty string unbinds; NdsCom is then 1. After the data set is changed, ConfRev is incremented. While publishing, or if GSESettings datSet is Fix, returns `IEC_ERR_STATE`.

```c
int iec_goose_set_datset(IecModel *model, int index, const char *datset);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | GoCB index from 0. |
| `datset` | in | `const char *` | Data set name. Empty string unbinds. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; data set not found `IEC_ERR_NOT_FOUND`; while publishing `IEC_ERR_STATE`.

</details>

<a id="fn-iec_goose_set_sec"></a>
<details>
<summary><code>iec_goose_set_sec</code> — Set the GOOSE 62351-6 key; alg 0 turns it off</summary>

Set the GOOSE 62351-6 key. `alg` is an `IEC_SEC_*` value; `alg` 0 turns it off. `key_id` must not be 0. HMAC keys are 32 bytes; AES-GMAC-128 and AES-GCM-128 keys are 16 bytes. After it is on, published frames carry an Ethernet extension, and `decode`/`apply` verify the MAC, key lifetime, and replay window. `IEC_SEC_AES_GCM_128` also encrypts the APDU, which is decrypted before parsing. Unsigned frames keep the previous behaviour when the key is not set. If this side has a key, `apply` rejects unsigned frames. If SCL McSecurity or GOOSESecurity requires signature or encryption, set the key first.

```c
int iec_goose_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `alg` | in | `int` | `IEC_SEC_HMAC_SHA256_128`, `IEC_SEC_HMAC_SHA256`, `IEC_SEC_AES_GMAC_128`, `IEC_SEC_AES_GCM_128`; 0 turns it off. |
| `key` | in | `const uint8_t *` | Key. May be empty when turning off. |
| `key_n` | in | `size_t` | Key length. |
| `key_id` | in | `uint32_t` | Key identifier; must not be 0. |

**Return:** IEC_OK(0) on success; bad arguments `IEC_ERR_ARG`; no free slot `IEC_ERR_NOMEM`.

</details>

<a id="fn-iec_goose_set_sec_next"></a>
<details>
<summary><code>iec_goose_set_sec_next</code> — Register the next GOOSE 62351-6 key; alg 0 clears it</summary>

Register the next GOOSE 62351-6 key. Parameters match `iec_goose_set_sec`. `alg` 0 clears the next key. The current key is still replaced by `iec_goose_set_sec`. After it is set, publish writes `timeOfNextKey`; `decode`/`apply` accept the current or next KeyID.

```c
int iec_goose_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `alg` | in | `int` | `IEC_SEC_*`; 0 clears the next key. |
| `key` | in | `const uint8_t *` | Key. May be empty when clearing. |
| `key_n` | in | `size_t` | Key length. |
| `key_id` | in | `uint32_t` | Key identifier; must not be 0. |

**Return:** IEC_OK(0) on success; bad arguments `IEC_ERR_ARG`; no free slot `IEC_ERR_NOMEM`.

</details>

<a id="fn-iec_goose_phyaddr"></a>
<details>
<summary><code>iec_goose_phyaddr</code> — Read GoCB.DstAddress (PHYCOMADDR)</summary>

Read destination MAC, VLAN priority, VLAN-ID, and APPID of that GOOSE path. `mac` is required; the other out parameters may be empty.

```c
int iec_goose_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | GOOSE control-block index from 0. |
| `mac` | out | `uint8_t[6]` | Destination MAC. |
| `prio` | out | `uint8_t *` | VLAN priority 0–7; may be empty. |
| `vlan` | out | `uint16_t *` | VLAN-ID 0–4095; may be empty. |
| `appid` | out | `uint16_t *` | APPID; may be empty. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_goose_set_phyaddr"></a>
<details>
<summary><code>iec_goose_set_phyaddr</code> — Write GoCB.DstAddress; fails while publishing</summary>

Change the destination address of that GOOSE path. Destination MAC must be multicast. PRIORITY must be 0–7; VLAN-ID must be 0–4095. APPID may only be 0000–3FFF. APPID and destination MAC must not duplicate another GOOSE/SV control block. If GoEna is 1, returns `IEC_ERR_STATE`; call `iec_goose_enable(..., 0)` first. On a configuration change, ConfRev is incremented.

```c
int iec_goose_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | GOOSE control-block index from 0. |
| `mac` | in | `const uint8_t[6]` | Destination MAC. |
| `prio` | in | `uint8_t` | VLAN priority 0–7. |
| `vlan` | in | `uint16_t` | VLAN-ID 0–4095. |
| `appid` | in | `uint16_t` | APPID. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_goose_live"></a>
<details>
<summary><code>iec_goose_live</code> — Whether the last received GOOSE on this path is still within timeAllowedToLive</summary>

Subscriber side: whether the peer is still sending. Returns 1 if the last frame's timeAllowedToLive has not expired; expired or out of range returns 0.

```c
int iec_goose_live(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | GOOSE control-block index from 0. |

**Return:** 1 still live; 0 timed out or index invalid.

</details>

<a id="fn-iec_goose_decode"></a>
<details>
<summary><code>iec_goose_decode</code> — Decode a GOOSE Ethernet frame: application identifier, state number, retransmission number, first boolean member</summary>

Decode a GOOSE Ethernet frame: application identifier, state number, retransmission number, first boolean member. Fails on a truncated PDU or a length mismatch. Unknown optional tags are skipped. security [12] inside the PDU is skipped. If the frame carries a 62351-6 Ethernet extension, the MAC must verify against a registered key or the call fails. An encrypted APDU is decrypted before parsing. confRev may be 0. GoCBRef, DatSet, and GoID must not be empty and may contain only ISO 646 printable characters. On publish, DatSet is written as domain/LN$data-set name. Each field may appear only once. Each member in allData must be one MMS Data.

```c
int iec_goose_decode(const uint8_t *frame, size_t len, char *goid, size_t goid_cap, uint32_t *st_num, uint32_t *sq_num, int *bool_value, int *has_bool);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `frame` | in | `const uint8_t *` | Complete Ethernet frame. GOOSE type 0x88B8; sampled values 0x88BA. |
| `len` | in | `size_t` | Length in bytes. |
| `goid` | out | `char *` | Receives goID. May be NULL. |
| `goid_cap` | in | `size_t` | goid buffer length. |
| `st_num` | out | `uint32_t *` | Receives stNum. May be NULL. |
| `sq_num` | out | `uint32_t *` | Receives sqNum. May be NULL. |
| `bool_value` | out | `int *` | First boolean member. May be NULL. |
| `has_bool` | out | `int *` | Whether a boolean member was found. May be NULL. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_goose_alldata"></a>
<details>
<summary><code>iec_goose_alldata</code> — Extract all data members from a GOOSE frame</summary>

Extract all data members from a GOOSE frame. Required fields and DatSet/goID use the same rules as decode. Fails on a truncated PDU or missing allData. Each member in allData must be one MMS Data.

```c
int iec_goose_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `frame` | in | `const uint8_t *` | Complete Ethernet frame. GOOSE type 0x88B8; sampled values 0x88BA. |
| `len` | in | `size_t` | Length in bytes. |
| `dst` | out | `uint8_t *` | Buffer supplied by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails without truncating, depending on the function. |
| `out_len` | out | `size_t *` | Bytes actually written. May be NULL. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_goose_apply"></a>
<details>
<summary><code>iec_goose_apply</code> — Write GOOSE allData into the model data set and ExtRef by goID</summary>

Write GOOSE allData into the model data set and ExtRef by goID. When a local data set matches, members are written in order; a GoCB that is currently publishing does not overwrite this IED process values. ExtRef uses the loaded doName/daName to pick the data-set member; if both are empty, members are still paired in appearance order. DatSet and goID must not be empty. Required fields use the same rules as decode; each field may appear only once. If ClientServices is written and goose is not enabled, returns `IEC_ERR_STATE`.

```c
int iec_goose_apply(IecModel *model, const uint8_t *frame, size_t len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Subscriber-side model. |
| `frame` | in | `const uint8_t *` | Complete Ethernet frame. |
| `len` | in | `size_t` | Frame length. |

**Return:** IEC_OK(0) on success; negative on failure.

</details>

<a id="fn-iec_sv_alldata"></a>
<details>
<summary><code>iec_sv_alldata</code> — Extract the sample data block from a sampled-value frame</summary>

Extract the sample data block from a sampled-value frame.

```c
int iec_sv_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `frame` | in | `const uint8_t *` | Complete Ethernet frame. GOOSE type 0x88B8; sampled values 0x88BA. |
| `len` | in | `size_t` | Length in bytes. |
| `dst` | out | `uint8_t *` | Buffer supplied by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails without truncating, depending on the function. |
| `out_len` | out | `size_t *` | Bytes actually written. May be NULL. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_sv_set_hook"></a>
<details>
<summary><code>iec_sv_set_hook</code> — Install the sampled-value transmit hook; the hook receives a complete Ethernet frame (0x88BA)</summary>

Install the sampled-value transmit hook; the hook receives a complete Ethernet frame (0x88BA).

```c
void iec_sv_set_hook(IecModel *model, IecFrameFn fn, void *user);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `fn` | in | `IecFrameFn` | Called when a complete Ethernet frame is sent. NULL cancels. |
| `user` | in | `void *` | User pointer passed through to the callback; the library does not interpret it. |

**Return:** None.

</details>

<a id="fn-iec_sv_count"></a>
<details>
<summary><code>iec_sv_count</code> — Number of sampled-value control blocks in the model</summary>

Number of sampled-value control blocks in the model.

```c
int iec_sv_count(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |

**Return:** SVCB count.

</details>

<a id="fn-iec_sv_id"></a>
<details>
<summary><code>iec_sv_id</code> — svID of SvCB at index</summary>

svID of the SvCB at index, corresponding to SCL `smvID`. Out of range returns NULL.

```c
const char *iec_sv_id(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |

**Return:** svID; out of range or a null model returns NULL.

</details>

<a id="fn-iec_sv_item"></a>
<details>
<summary><code>iec_sv_item</code> — MMS name LN$MS$name or LN$US$name of SvCB at index</summary>

Write the SvCB at index as an MMS object name. Multicast is `LN$MS$name`; unicast is `LN$US$name`.

```c
int iec_sv_item(const IecModel *model, int index, char *item, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |
| `item` | out | `char *` | Receives the MMS object name. |
| `cap` | in | `size_t` | item buffer capacity. |

**Return:** IEC_OK(0) on success; not found `IEC_ERR_NOT_FOUND`; null argument or buffer too small `IEC_ERR_ARG`.

</details>

<a id="fn-iec_sv_datset"></a>
<details>
<summary><code>iec_sv_datset</code> — DatSet of SvCB at index (SCL datSet name)</summary>

Short name of the data set bound to the SvCB at index. Unbound or out of range returns NULL.

```c
const char *iec_sv_datset(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |

**Return:** DatSet name; unbound, out of range, or a null model returns NULL.

</details>

<a id="fn-iec_sv_conf_rev"></a>
<details>
<summary><code>iec_sv_conf_rev</code> — ConfRev of SvCB at index</summary>

Configuration revision ConfRev of the SvCB at index. SCL `confRev` defaults to 1; after the bound data set is changed, the IED increments it.

```c
uint32_t iec_sv_conf_rev(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |

**Return:** ConfRev; a null model or out of range returns 0.

</details>

<a id="fn-iec_sv_set_92le"></a>
<details>
<summary><code>iec_sv_set_92le</code> — Enable or disable 9-2LE integer channel packing</summary>

Enable or disable 9-2LE integer channel packing. While publishing, returns `IEC_ERR_STATE`.

```c
int iec_sv_set_92le(IecModel *model, int index, int enable);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index from 0. |
| `enable` | in | `int` | Non-zero enables. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_sv_92le_pack"></a>
<details>
<summary><code>iec_sv_92le_pack</code> — Pack current, voltage, and quality into a 9-2LE sample block</summary>

Pack current, voltage, and quality into a 9-2LE sample block.

```c
int iec_sv_92le_pack(const int32_t *amp, const uint32_t *q, int nch, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `amp` | in/out | `const int32_t *` | 9-2LE current/voltage channels, 4-byte big-endian integers. |
| `q` | in/out | `const uint32_t *` | 9-2LE channel quality. |
| `nch` | in | `int` | Channel count. |
| `dst` | out | `uint8_t *` | Buffer supplied by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails without truncating, depending on the function. |
| `out_len` | out | `size_t *` | Bytes actually written. May be NULL. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_sv_92le_get"></a>
<details>
<summary><code>iec_sv_92le_get</code> — Extract amplitude and quality of channel ch from a 9-2LE sample block</summary>

Extract amplitude and quality of channel ch from a 9-2LE sample block.

```c
int iec_sv_92le_get(const uint8_t *sample, size_t n, int ch, int32_t *amp, uint32_t *q);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `sample` | in/out | `const uint8_t *` | ASDU seqData; on decode, a pointer into the frame. |
| `n` | in | `size_t` | Length or count; see the function. |
| `ch` | in | `int` | Channel number from 0. |
| `amp` | in/out | `int32_t *` | 9-2LE current/voltage channel, 4-byte big-endian integer. |
| `q` | in/out | `uint32_t *` | 9-2LE channel quality. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_sv_publish"></a>
<details>
<summary><code>iec_sv_publish</code> — Publish the current sample queue of that SvCB as one Ethernet frame</summary>

Publish the current sample queue of that SvCB as one Ethernet frame. If a data-set member is empty or packing fails, returns an error and does not skip that member.

```c
int iec_sv_publish(IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Instance index from 0. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_sv_set_sec"></a>
<details>
<summary><code>iec_sv_set_sec</code> — Set the sampled-value 62351-6 key; same parameters as iec_goose_set_sec</summary>

Set the sampled-value 62351-6 key. Parameters match `iec_goose_set_sec`. After it is on, `iec_sv_publish` adds an Ethernet extension, and `decode`/`apply` verify the MAC. `IEC_SEC_AES_GCM_128` also encrypts the APDU. After an encrypted frame is opened, `sample` points at a thread-local buffer that stays valid until the next sampled-value decode on this thread. Unsigned frames keep the previous behaviour when the key is not set. If this side has a key, `apply` rejects unsigned frames.

```c
int iec_sv_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `alg` | in | `int` | `IEC_SEC_*`; 0 turns it off. |
| `key` | in | `const uint8_t *` | Key. May be empty when turning off. |
| `key_n` | in | `size_t` | Key length. |
| `key_id` | in | `uint32_t` | Key identifier; must not be 0. |

**Return:** IEC_OK(0) on success; bad arguments `IEC_ERR_ARG`; no free slot `IEC_ERR_NOMEM`.

</details>

<a id="fn-iec_sv_set_sec_next"></a>
<details>
<summary><code>iec_sv_set_sec_next</code> — Register the next sampled-value 62351-6 key; same parameters as iec_sv_set_sec</summary>

Register the next sampled-value 62351-6 key. Parameters match `iec_sv_set_sec`. `alg` 0 clears the next key.

```c
int iec_sv_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `alg` | in | `int` | `IEC_SEC_*`; 0 clears the next key. |
| `key` | in | `const uint8_t *` | Key. May be empty when clearing. |
| `key_n` | in | `size_t` | Key length. |
| `key_id` | in | `uint32_t` | Key identifier; must not be 0. |

**Return:** IEC_OK(0) on success; bad arguments `IEC_ERR_ARG`; no free slot `IEC_ERR_NOMEM`.

</details>

<a id="fn-iec_sv_enable"></a>
<details>
<summary><code>iec_sv_enable</code> — IED side: start or stop one sampled-value publication</summary>

The IED application starts or stops sampled-value transmission itself. For remote client enable/disable, use `iec_client_cb_enable`. Framing still requires `iec_sv_publish`. Cannot enable when there is no DatSet.

```c
int iec_sv_enable(IecModel *model, int index, int enabled);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Sampled-value control-block index from 0. |
| `enabled` | in | `int` | Non-zero allows publication; 0 stops. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_sv_enabled"></a>
<details>
<summary><code>iec_sv_enabled</code> — Whether SvCB at index is publishing</summary>

Current SvEna of the SvCB at index. After SCL is loaded, the default is 1.

```c
int iec_sv_enabled(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |

**Return:** 1 while publishing, 0 when stopped; a null model or out of range returns 0. If SCL Services enables neither GetCBValues nor GSEDir, returns 0. If Services is omitted, the call is allowed.

</details>

<a id="fn-iec_sv_ied_names"></a>
<details>
<summary><code>iec_sv_ied_names</code> — Read IEDName of that SvCB</summary>

One subscriber IED name per line. Empty string if none are written. Buffer too small fails. IED names and apRef in the same control block must not repeat; a duplicate at SCL load fails.

```c
int iec_sv_ied_names(const IecModel *model, int index, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |
| `buf` | out | `char *` | Multi-line text. |
| `cap` | in | `size_t` | Buffer capacity. |

**Return:** 0 on success; bad argument or buffer too small `IEC_ERR_ARG`.

</details>

<a id="fn-iec_sv_sub_count"></a>
<details>
<summary><code>iec_sv_sub_count</code> — Number of SampledValueControl/IEDName subscribers</summary>

0 when there is no IEDName.

```c
int iec_sv_sub_count(const IecModel *model, int index);
```

**Return:** Count; a null model or out of range returns 0.

</details>

<a id="fn-iec_sv_sub_at"></a>
<details>
<summary><code>iec_sv_sub_at</code> — Subscriber IED name at i</summary>

Buffer too small fails; the name is not truncated.

```c
int iec_sv_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
```

**Return:** 0 on success; out of range or buffer too small `IEC_ERR_ARG`.

</details>

<a id="fn-iec_sv_smp_cnt"></a>
<details>
<summary><code>iec_sv_smp_cnt</code> — Current smpCnt of SvCB at index</summary>

Sample count that the next frame of the SvCB at index will send. After each frame, incremented by noASDU. 0 just after the model is loaded and before any publish.

```c
int iec_sv_smp_cnt(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |

**Return:** Current smpCnt; a null model or out of range returns 0.

</details>

<a id="fn-iec_sv_smp_rate"></a>
<details>
<summary><code>iec_sv_smp_rate</code> — SmpRate of SvCB at index</summary>

Sample rate SmpRate of the SvCB at index. SCL `smpRate` defaults to 4000; the demo uses 80.

```c
int iec_sv_smp_rate(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |

**Return:** SmpRate; a null model or out of range returns 0.

</details>

<a id="fn-iec_sv_smp_mod"></a>
<details>
<summary><code>iec_sv_smp_mod</code> — SmpMod of SvCB at index</summary>

Sample mode SmpMod of the SvCB at index: 0 samples per period, 1 samples per second, 2 seconds per sample. This attribute exists from Ed2; Ed1 returns 0.

```c
int iec_sv_smp_mod(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |

**Return:** SmpMod; Ed1, a null model, or out of range returns 0.

</details>

<a id="fn-iec_sv_noasdu"></a>
<details>
<summary><code>iec_sv_noasdu</code> — noASDU of SvCB at index</summary>

Number of ASDUs published in one frame of the SvCB at index. SCL `nofASDU` defaults to 1, range 1–255.

```c
int iec_sv_noasdu(const IecModel *model, int index);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |

**Return:** noASDU; a null model or out of range returns 0.

</details>

<a id="fn-iec_sv_info"></a>
<details>
<summary><code>iec_sv_info</code> — IED side: read current attributes of SvCB at index</summary>

Read svID, DatSet, SvEna, ConfRev, SmpRate, SmpMod, SmpSynch, DstAddress, noASDU, OptFlds, Resv, FixedOffs, and SvCBRef in one call. Fields match `iec_client_get_svcb`. SmpMod and SvCBRef start at Ed2; FixedOffs starts at Ed2.1; Resv is USVCB only, and MSVCB is 0. Ed1 SvCBRef is an empty string. Requires GetCBValues or GSEDir. If not enabled, returns `IEC_ERR_STATE`. If Services is omitted, the call is allowed.

```c
int iec_sv_info(const IecModel *model, int index, IecSvCbInfo *info);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |
| `info` | out | `IecSvCbInfo *` | Receives the attributes. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`.

</details>

<a id="fn-iec_sv_set_smp_rate"></a>
<details>
<summary><code>iec_sv_set_smp_rate</code> — IED side: write the sample rate; must not be 0; fails while publishing</summary>

Write SmpRate; must not be 0. Greater than 65535 fails. After a change, ConfRev is incremented. While publishing, returns `IEC_ERR_STATE`.

```c
int iec_sv_set_smp_rate(IecModel *model, int index, uint32_t rate);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |
| `rate` | in | `uint32_t` | Sample rate. |

**Return:** IEC_OK(0) on success; null pointer, out of range, or out of bounds `IEC_ERR_ARG`; while publishing `IEC_ERR_STATE`.

</details>

<a id="fn-iec_sv_set_id"></a>
<details>
<summary><code>iec_sv_set_id</code> — IED side: write svID; fails while publishing</summary>

Write MsvID / UsvID. An empty string fails. After a change, ConfRev is incremented. If SCL Services does not enable sampled values, returns `IEC_ERR_STATE`.

```c
int iec_sv_set_id(IecModel *model, int index, const char *svid);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |
| `svid` | in | `const char *` | Sample identifier. |

**Return:** IEC_OK(0) on success; null pointer, empty string, or out of range `IEC_ERR_ARG`; while publishing `IEC_ERR_STATE`.

</details>

<a id="fn-iec_sv_set_smp_mod"></a>
<details>
<summary><code>iec_sv_set_smp_mod</code> — IED side: write the sample mode; fails on Ed1 or while publishing</summary>

Write SmpMod. Ed1 does not have this item. After a change, ConfRev is incremented.

```c
int iec_sv_set_smp_mod(IecModel *model, int index, uint32_t mod);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |
| `mod` | in | `uint32_t` | 0 per period, 1 per second, 2 seconds with no sync requirement. |

**Return:** IEC_OK(0) on success; null pointer, out of range, or not 0/1/2 `IEC_ERR_ARG`; Ed1 or while publishing `IEC_ERR_STATE`.

</details>

<a id="fn-iec_sv_set_smp_synch"></a>
<details>
<summary><code>iec_sv_set_smp_synch</code> — IED side: write the sample synchronization flag; fails while publishing</summary>

Write SmpSynch: 0 not synchronized, 1 local, 2 global. After a change, ConfRev is incremented.

```c
int iec_sv_set_smp_synch(IecModel *model, int index, uint32_t synch);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |
| `synch` | in | `uint32_t` | Synchronization flag. |

**Return:** IEC_OK(0) on success; null pointer, out of range, or not 0/1/2 `IEC_ERR_ARG`; while publishing `IEC_ERR_STATE`.

</details>

<a id="fn-iec_sv_set_datset"></a>
<details>
<summary><code>iec_sv_set_datset</code> — IED side: change the sampled-value data set; fails while publishing</summary>

Change DatSet. An empty string unbinds. After the data set is changed, ConfRev is incremented.

```c
int iec_sv_set_datset(IecModel *model, int index, const char *datset);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |
| `datset` | in | `const char *` | Data set name. Empty string unbinds. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; data set not found `IEC_ERR_NOT_FOUND`; while publishing `IEC_ERR_STATE`.

</details>

<a id="fn-iec_sv_reserve"></a>
<details>
<summary><code>iec_sv_reserve</code> — IED side: reserve unicast sampled values; MSVCB fails</summary>

Write USVCB.Resv. Non-zero `on` reserves; 0 releases. MSVCB does not have this item. Releasing while publishing fails.

```c
int iec_sv_reserve(IecModel *model, int index, int on, uint32_t client_id);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |
| `on` | in | `int` | Non-zero reserves; 0 releases. |
| `client_id` | in | `uint32_t` | Reserver number. 0 is recorded as 1. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`; MSVCB, or release while enabled, `IEC_ERR_STATE`.

</details>

<a id="fn-iec_sv_reserved"></a>
<details>
<summary><code>iec_sv_reserved</code> — Read unicast sampled-value reservation; MSVCB writes 0</summary>

USVCB writes 0 or 1. MSVCB writes 0.

```c
int iec_sv_reserved(const IecModel *model, int index, int *on);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | SvCB index from 0. |
| `on` | out | `int *` | 0 not reserved, 1 reserved. |

**Return:** IEC_OK(0) on success; null pointer or out of range `IEC_ERR_ARG`.

</details>

<a id="fn-iec_sv_ref"></a>
<details>
<summary><code>iec_sv_ref</code> — IED-side GetMSVReference / GetUSVReference</summary>

`svcb` is an `LN$MS$` or `LN$US$` control block. `index` is from 0.

```c
int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap);
```

</details>

<a id="fn-iec_sv_element"></a>
<details>
<summary><code>iec_sv_element</code> — IED-side GetMSVElementNumber / GetUSVElementNumber</summary>

`member` is the MMS name of a data-set member. `index` receives the number from 0.

```c
int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index);
```

</details>

<a id="fn-iec_sv_phyaddr"></a>
<details>
<summary><code>iec_sv_phyaddr</code> — Read SvCB.DstAddress (PHYCOMADDR)</summary>

Read destination MAC, VLAN priority, VLAN-ID, and APPID of that sampled-value path. `mac` is required; the other out parameters may be empty.

```c
int iec_sv_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Sampled-value control-block index from 0. |
| `mac` | out | `uint8_t[6]` | Destination MAC. |
| `prio` | out | `uint8_t *` | VLAN priority 0–7; may be empty. |
| `vlan` | out | `uint16_t *` | VLAN-ID 0–4095; may be empty. |
| `appid` | out | `uint16_t *` | APPID; may be empty. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_sv_set_phyaddr"></a>
<details>
<summary><code>iec_sv_set_phyaddr</code> — Write SvCB.DstAddress; fails while publishing</summary>

Change the destination address of that sampled-value path. MSVCB destination must be multicast; USVCB must be unicast. PRIORITY must be 0–7; VLAN-ID must be 0–4095. APPID may only be 4000–7FFF. APPID and destination MAC must not duplicate another GOOSE/SV control block. If SvEna is 1, returns `IEC_ERR_STATE`; call `iec_sv_enable(..., 0)` first. On a configuration change, ConfRev is incremented.

```c
int iec_sv_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Sampled-value control-block index from 0. |
| `mac` | in | `const uint8_t[6]` | Destination MAC. |
| `prio` | in | `uint8_t` | VLAN priority 0–7. |
| `vlan` | in | `uint16_t` | VLAN-ID 0–4095. |
| `appid` | in | `uint16_t` | APPID. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_sv_set_gmid"></a>
<details>
<summary><code>iec_sv_set_gmid</code> — From Ed2.1, write gmIdentity into the ASDU; a null pointer removes the field</summary>

Write the 8-byte PTP clock identity into that sampled-value control block. Later `iec_sv_publish` includes `gmIdentity` in the ASDU (OptFlds turns this bit on automatically). Passing empty `gm_id` stops sending the field. Edition 1 and edition 2 do not have this item and return `IEC_ERR_STATE`. While publishing, also returns `IEC_ERR_STATE`. After a change, the configuration revision is incremented.

```c
int iec_sv_set_gmid(IecModel *model, int index, const uint8_t gm_id[8]);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `index` | in | `int` | Sampled-value control-block index from 0. |
| `gm_id` | in | `const uint8_t[8]` | 8-byte clock identity; NULL removes the field. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_sv_gmid"></a>
<details>
<summary><code>iec_sv_gmid</code> — Read the current SvCB gmIdentity</summary>

Read the 8-byte identity written by `iec_sv_set_gmid`. If it has not been written or has been cleared, returns `IEC_ERR_STATE`.

```c
int iec_sv_gmid(const IecModel *model, int index, uint8_t gm_id[8]);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `const IecModel *` | Model handle. |
| `index` | in | `int` | Sampled-value control-block index from 0. |
| `gm_id` | out | `uint8_t[8]` | Receives the 8-byte clock identity. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_sv_decode"></a>
<details>
<summary><code>iec_sv_decode</code> — Decode a sampled-value Ethernet frame: sample identifier, sample count, sample content</summary>

Decode a sampled-value Ethernet frame: sample identifier, sample count, sample content. Fails on a truncated frame or an unknown tag. Must carry noASDU, svID, smpCnt, confRev, smpSynch, and seqData. If the frame carries a 62351-6 Ethernet extension, the MAC must verify against a registered key or the call fails. An encrypted APDU is decrypted before parsing; `sample` then points at a thread-local buffer that stays valid until the next sampled-value decode on this thread. svID must not be empty; if DatSet is present it must not be empty. Both may contain only ISO 646 printable characters. Each field may appear only once.

```c
int iec_sv_decode(const uint8_t *frame, size_t len, char *svid, size_t svid_cap, uint16_t *smp_cnt, const uint8_t **sample, size_t *sample_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `frame` | in | `const uint8_t *` | Complete Ethernet frame. GOOSE type 0x88B8; sampled values 0x88BA. |
| `len` | in | `size_t` | Length in bytes. |
| `svid` | out | `char *` | Receives svID. May be NULL. |
| `svid_cap` | in | `size_t` | svid buffer length. Too small fails; not truncated. |
| `smp_cnt` | out | `uint16_t *` | Receives the sample count. May be NULL. |
| `sample` | in/out | `const uint8_t **` | ASDU seqData; on decode, a pointer into the frame. |
| `sample_len` | out | `size_t *` | seqData length. May be NULL. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>
