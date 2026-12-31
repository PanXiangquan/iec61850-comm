# 10. Client leaf read/write and control
[Language](../../README.md) · [中文](../api-10-client-rw.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-10">10. Client leaf read/write and control</h3>

The client reads or writes one data leaf by type, and selects/operates/cancels control. Data sets and control blocks are not in this group.

<a id="fn-iec_client_read_bool"></a>
<details>
<summary><code>iec_client_read_bool</code> — Read an MMS boolean leaf</summary>

Read an MMS boolean leaf. `domain`/`item` must not be empty and may contain only ISO 646 printable characters. Decodes only the boolean leaf in this read response; a structure or array fails the whole call. The read-response service body may carry only the access-result list. A successful AccessResult must be an MMS Data tag.

```c
int iec_client_read_bool(IecClient *client, const char *domain, const char *item, int *value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `value` | out | `int *` | Receives the current value. The caller supplies the variable address. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_bool"></a>
<details>
<summary><code>iec_client_write_bool</code> — Write an MMS boolean leaf</summary>

Write an MMS boolean leaf. `domain`/`item` may contain only ISO 646 printable characters. On a successful write, the response must carry a Write-Response success item. The write-response service body may carry only write results.

```c
int iec_client_write_bool(IecClient *client, const char *domain, const char *item, int value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `value` | in | `int` | Value to write. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_float"></a>
<details>
<summary><code>iec_client_read_float</code> — Read an MMS floating-point leaf</summary>

Read an MMS floating-point leaf.

```c
int iec_client_read_float(IecClient *client, const char *domain, const char *item, float *value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `value` | out | `float *` | Receives the current value. The caller supplies the variable address. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_float"></a>
<details>
<summary><code>iec_client_write_float</code> — Write an MMS floating-point leaf</summary>

Write an MMS floating-point leaf.

```c
int iec_client_write_float(IecClient *client, const char *domain, const char *item, float value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `value` | in | `float` | Value to write. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_double"></a>
<details>
<summary><code>iec_client_read_double</code> — Read an MMS FLOAT64 leaf; 32-bit float is promoted to double</summary>

Read a 64-bit floating-point leaf. If the peer returns a 32-bit float, it is promoted to double.

```c
int iec_client_read_double(IecClient *client, const char *domain, const char *item, double *value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | MMS object name, for example `GGIO1$MX$AnIn3$mag`. |
| `value` | out | `double *` | Receives the current value. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_double"></a>
<details>
<summary><code>iec_client_write_double</code> — Write an MMS FLOAT64 leaf</summary>

Write the leaf as 64-bit MMS floating point. On the IED this corresponds to SCL `bType="FLOAT64"`.

```c
int iec_client_write_double(IecClient *client, const char *domain, const char *item, double value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | MMS object name, for example `GGIO1$MX$AnIn3$mag`. |
| `value` | in | `double` | Value to write. |

**Return:** IEC_OK(0) on success; fails if the type is not 64-bit float.

</details>

<a id="fn-iec_client_read_uint"></a>
<details>
<summary><code>iec_client_read_uint</code> — Read an MMS unsigned integer leaf</summary>

Read an MMS unsigned integer leaf.

```c
int iec_client_read_uint(IecClient *client, const char *domain, const char *item, uint32_t *value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `value` | out | `uint32_t *` | Receives the current value. The caller supplies the variable address. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_uint"></a>
<details>
<summary><code>iec_client_write_uint</code> — Write an MMS unsigned integer leaf</summary>

Write an MMS unsigned integer leaf.

```c
int iec_client_write_uint(IecClient *client, const char *domain, const char *item, uint32_t value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `value` | in | `uint32_t` | Value to write. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_uint64"></a>
<details>
<summary><code>iec_client_read_uint64</code> — Read INT64U; a shorter Unsigned is promoted to uint64</summary>

Read an SCL `INT64U` leaf. A 32-bit Unsigned is promoted to `uint64_t`.

```c
int iec_client_read_uint64(IecClient *client, const char *domain, const char *item, uint64_t *value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS object name, for example GGIO1$SP$UInt64$setVal. |
| `value` | out | `uint64_t *` | Receives the current value. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_uint64"></a>
<details>
<summary><code>iec_client_write_uint64</code> — Write INT64U; a value beyond uint32 written to an INT32U leaf is rejected</summary>

Write an unsigned 64-bit integer to an `INT64U` leaf, encoded as the shortest big-endian MMS Unsigned. If the value is outside the `uint32` range, a write to an `INT32U` leaf is type-rejected.

```c
int iec_client_write_uint64(IecClient *client, const char *domain, const char *item, uint64_t value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS object name. |
| `value` | in | `uint64_t` | Value to write. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_uint128"></a>
<details>
<summary><code>iec_client_read_uint128</code> — Read INT128U; a shorter Unsigned is zero-extended to 16 bytes</summary>

Read an SCL `INT128U` leaf. A shorter MMS Unsigned is padded with high-order zeros to 16 bytes.

```c
int iec_client_read_uint128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS object name, for example GGIO1$SP$UInt128$setVal. |
| `be` | out | `uint8_t [16]` | Receives 16-byte unsigned big-endian. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_uint128"></a>
<details>
<summary><code>iec_client_write_uint128</code> — Write INT128U; a value wider than the target leaf is rejected</summary>

Write 16-byte unsigned big-endian as the shortest BER Unsigned. When writing to an INT64U/INT32U leaf, if the encoding exceeds that width, it is type-rejected.

```c
int iec_client_write_uint128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS object name. |
| `be` | in | `const uint8_t [16]` | 16-byte unsigned big-endian. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_int"></a>
<details>
<summary><code>iec_client_read_int</code> — Read an MMS signed integer leaf</summary>

Read an MMS signed integer leaf. A successful AccessResult must be an MMS Data tag.

```c
int iec_client_read_int(IecClient *client, const char *domain, const char *item, int32_t *value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `value` | out | `int32_t *` | Receives the current value. The caller supplies the variable address. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_int"></a>
<details>
<summary><code>iec_client_write_int</code> — Write an MMS signed integer leaf</summary>

Write an MMS signed integer leaf.

```c
int iec_client_write_int(IecClient *client, const char *domain, const char *item, int32_t value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `value` | in | `int32_t` | Value to write. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_int64"></a>
<details>
<summary><code>iec_client_read_int64</code> — Read INT64; a shorter INTEGER is promoted to int64</summary>

Read an SCL `INT64` leaf. A 32-bit INTEGER is promoted to `int64_t`.

```c
int iec_client_read_int64(IecClient *client, const char *domain, const char *item, int64_t *value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS object name, for example GGIO1$SP$Int64$setVal. |
| `value` | out | `int64_t *` | Receives the current value. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_int64"></a>
<details>
<summary><code>iec_client_write_int64</code> — Write INT64; a value beyond int32 written to an INT32 leaf is rejected</summary>

Write a signed 64-bit integer to an `INT64` leaf, encoded as the shortest big-endian MMS INTEGER. If the value is outside the `int32` range, a write to an `INT32` leaf is type-rejected.

```c
int iec_client_write_int64(IecClient *client, const char *domain, const char *item, int64_t value);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS object name. |
| `value` | in | `int64_t` | Value to write. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_int128"></a>
<details>
<summary><code>iec_client_read_int128</code> — Read INT128; a shorter INTEGER is sign-extended to 16 bytes</summary>

Read an SCL `INT128` leaf. A shorter MMS INTEGER is sign-extended to 16 bytes.

```c
int iec_client_read_int128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS object name, for example GGIO1$SP$Int128$setVal. |
| `be` | out | `uint8_t [16]` | Receives 16-byte big-endian two's complement. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_int128"></a>
<details>
<summary><code>iec_client_write_int128</code> — Write INT128; a value wider than the target leaf is rejected</summary>

Write 16-byte big-endian two's complement as the shortest BER INTEGER. When writing to an INT64/INT32 leaf, if the encoding exceeds that width, it is type-rejected.

```c
int iec_client_write_int128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS object name. |
| `be` | in | `const uint8_t [16]` | 16-byte big-endian two's complement. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_control"></a>
<details>
<summary><code>iec_client_write_control</code> — Write the control structure (control value, origin, number, timestamp, test, check)</summary>

Write the control structure (control value, origin, number, timestamp, test, check). ctlNum may only be 0 to 255. Check may only use the synchrocheck and interlocking bits.

```c
int iec_client_write_control(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `ctl_val` | in | `int` | Boolean control value ctlVal. |
| `ctl_num` | in | `uint32_t` | Control number ctlNum. |
| `test` | in | `int` | Non-zero means test: control does not change process state. |
| `check` | in | `int` | Check. bit0=IEC_CHK_SYNCHRO synchrocheck, bit1=IEC_CHK_INTERLOCK interlocking. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_select"></a>
<details>
<summary><code>iec_client_select</code> — Normal select: read the select object reference; an empty reference means select failed</summary>

Normal select: read the select object reference; an empty reference means select failed. On success the reference is written as domain/LN$CO$DO.

```c
int iec_client_select(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | Control object, or already carrying `$SBO`/`$SBOw`/`$Oper`/`$Cancel`. |
| `dst` | out | `char *` | Object reference, for example `DEMOLD0/CSWI1$CO$Pos`. |
| `cap` | in | `size_t` | dst capacity. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_select_with_value"></a>
<details>
<summary><code>iec_client_select_with_value</code> — Select with value: write the control value into the select structure</summary>

Select with value: write the control value into the select structure.

```c
int iec_client_select_with_value(IecClient *client, const char *domain, const char *item,
                                 int ctl_val, uint32_t ctl_num, int test, int check);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | Control object, for example `CSWI1$CO$Pos` or `…$Oper`. |
| `ctl_val` | in | `int` | Boolean ctlVal; the following Operate must use the same value. |
| `ctl_num` | in | `uint32_t` | Control number ctlNum. |
| `test` | in | `int` | Non-zero means test. |
| `check` | in | `int` | Check. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_operate"></a>
<details>
<summary><code>iec_client_operate</code> — Operate: write the operate structure and change process state</summary>

Operate: write the operate structure and change process state.

```c
int iec_client_operate(IecClient *client, const char *domain, const char *item, int ctl_val,
                       uint32_t ctl_num, int test, int check);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | Control object, or already carrying `$Oper`/`$SBOw`/`$Cancel`. |
| `ctl_val` | in | `int` | Boolean ctlVal. |
| `ctl_num` | in | `uint32_t` | Control number ctlNum. |
| `test` | in | `int` | Non-zero means test. |
| `check` | in | `int` | Check. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_control_cancel"></a>
<details>
<summary><code>iec_client_control_cancel</code> — Cancel control: release the current selection</summary>

Cancel control: release the current selection.

```c
int iec_client_control_cancel(IecClient *client, const char *domain, const char *item, int ctl_val,
                              uint32_t ctl_num, int test, int check);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | Control object, or already carrying `$Oper`/`$SBOw`/`$Cancel`. |
| `ctl_val` | in | `int` | Boolean ctlVal. |
| `ctl_num` | in | `uint32_t` | Control number ctlNum. |
| `test` | in | `int` | Non-zero means test. |
| `check` | in | `int` | Check. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_control_tm"></a>
<details>
<summary><code>iec_client_write_control_tm</code> — Time-activated control: write a control structure with an operate time; state changes when due</summary>

Time-activated control: write a control structure with an operate time; state changes when due. Enhanced-security CommandTermination is also sent only after the due-time operate.

```c
int iec_client_write_control_tm(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `ctl_val` | in | `int` | Boolean control value ctlVal. |
| `ctl_num` | in | `uint32_t` | Control number ctlNum. |
| `test` | in | `int` | Non-zero means test: control does not change process state. |
| `check` | in | `int` | Check. bit0=IEC_CHK_SYNCHRO synchrocheck, bit1=IEC_CHK_INTERLOCK interlocking. |
| `oper_tm` | in | `const uint8_t [8]` | TimeActivatedOperate activation time, 8-byte UTC. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_time_operate"></a>
<details>
<summary><code>iec_client_time_operate</code> — Time-activated operate: rewrite as an operate structure with an operate time; state changes when due</summary>

Time-activated operate: rewrite as an operate structure with an operate time; state changes when due. Enhanced-security CommandTermination is also sent only after the due-time operate.

```c
int iec_client_time_operate(IecClient *client, const char *domain, const char *item, int ctl_val,
                            uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | Control object, or already carrying `$Oper`/`$SBOw`/`$Cancel`. |
| `ctl_val` | in | `int` | Boolean ctlVal. |
| `ctl_num` | in | `uint32_t` | Control number ctlNum. |
| `test` | in | `int` | Non-zero means test. |
| `check` | in | `int` | Check. |
| `oper_tm` | in | `const uint8_t [8]` | Activation time, 8-byte UTC. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_control_note"></a>
<details>
<summary><code>iec_client_control_note</code> — Take the failure reason or successful termination notice piggybacked on the last control</summary>

Take the failure reason or successful termination notice piggybacked on the last control.

```c
int iec_client_control_note(const IecClient *client, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `const IecClient *` | Client handle from iec_client_create. |
| `dst` | out | `uint8_t *` | Buffer supplied by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails without truncating, depending on the function. |
| `out_len` | out | `size_t *` | Bytes actually written. May be NULL. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_parse_control_note"></a>
<details>
<summary><code>iec_parse_control_note</code> — Decode a control information report: failure reason or successful termination notice</summary>

Decode a control information report: failure reason or successful termination notice. Fails if a field is missing, orIdent does not fit, orCat is not 0 to 8, Error is not 0 to 3, AddCause is not 0 to 27, ctlNum exceeds 255, the object reference is empty or not ISO 646, or the PDU is truncated. No extra items may follow the LastApplError structure. CntrlObj sent by the IED is written as `domain/LN$CO$DO`.

```c
int iec_parse_control_note(const uint8_t *pdu, size_t len, IecCtlNote *out);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `pdu` | in | `const uint8_t *` | Information-report PDU. |
| `len` | in | `size_t` | Length in bytes. |
| `out` | out | `IecCtlNote *` | CntrlObj, Error, AddCause, ctlNum, origin. `item` is at most 511. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_parse_control_note"></a>
<details>
<summary><code>iec_client_parse_control_note</code> — Decode the last control information report of this client</summary>

Decode the last control information report of this client.

```c
int iec_client_parse_control_note(const IecClient *client, IecCtlNote *out);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `const IecClient *` | Client handle. |
| `out` | out | `IecCtlNote *` | Receives LastApplError or CommandTermination. |

**Return:** IEC_OK(0) on success; no report IEC_ERR_STATE.

</details>

<a id="fn-iec_client_read_bitstr"></a>
<details>
<summary><code>iec_client_read_bitstr</code> — Read an MMS bit-string leaf</summary>

Read an MMS bit-string leaf.

```c
int iec_client_read_bitstr(IecClient *client, const char *domain, const char *item, uint32_t *bits);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `bits` | in/out | `uint32_t *` | Bit string. bit0 is the first bit on the wire. Quality, double-point, OptFlds, and TrgOps all use bit strings. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_bitstr"></a>
<details>
<summary><code>iec_client_write_bitstr</code> — Write an MMS bit-string leaf</summary>

Write an MMS bit-string leaf. bits must not exceed bit_len bits.

```c
int iec_client_write_bitstr(IecClient *client, const char *domain, const char *item, uint32_t bits, int bit_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `bits` | in | `uint32_t` | Bit string. bit0 is the first bit on the wire. Quality, double-point, OptFlds, and TrgOps all use bit strings. |
| `bit_len` | in/out | `int` | Valid bit-string length. OptFlds is 10, TrgOps is 6, quality is 13. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_bitstr_bytes"></a>
<details>
<summary><code>iec_client_read_bitstr_bytes</code> — Read an MMS bit string of any length into a byte buffer</summary>

Read an MMS bit string of any length. `dst/cap` hold the data bytes; `bit_len` receives the bit count. `dst` may be empty to query only the bit count.

```c
int iec_client_read_bitstr_bytes(IecClient *client, const char *domain, const char *item, uint8_t *dst,
                                size_t cap, int *bit_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | MMS object name. |
| `dst` | out | `uint8_t *` | Caller buffer; may be empty. |
| `cap` | in | `size_t` | Buffer capacity. |
| `bit_len` | out | `int *` | Receives the bit count; may be empty. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_bitstr_bytes"></a>
<details>
<summary><code>iec_client_write_bitstr_bytes</code> — Write an MMS bit string of any length</summary>

Write an MMS bit string of any length. bit0 of `bytes` is the high bit of the first byte. At most 8192 bits. Unused bits of the last byte must be 0.

```c
int iec_client_write_bitstr_bytes(IecClient *client, const char *domain, const char *item,
                                 const uint8_t *bytes, int bit_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | MMS object name. |
| `bytes` | in | `const uint8_t *` | Bit content. |
| `bit_len` | in | `int` | Bit count. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_vis"></a>
<details>
<summary><code>iec_client_read_vis</code> — Read an MMS visible-string leaf</summary>

Read an MMS visible-string leaf. If the destination buffer is too small, the call fails and does not truncate. Content must be ISO 646 printable characters.

```c
int iec_client_read_vis(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `dst` | out | `char *` | Buffer supplied by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails without truncating, depending on the function. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_vis"></a>
<details>
<summary><code>iec_client_write_vis</code> — Write an MMS visible-string leaf</summary>

Write an MMS visible-string leaf. `text` must be ISO 646 printable characters.

```c
int iec_client_write_vis(IecClient *client, const char *domain, const char *item, const char *text);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `text` | in | `const char *` | Visible string to write, for example RptID, DatSet. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_set_vis_cap"></a>
<details>
<summary><code>iec_client_set_vis_cap</code> — Record a visible-string cap used before write</summary>

Record the visible-string cap for this leaf. Before `data_def`, writes are checked against this cap. `cap` 0 clears the record and writes fall back to 255. `cap` must be 0 to 255.

```c
int iec_client_set_vis_cap(IecClient *client, const char *domain, const char *item, int cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS object name. |
| `cap` | in | `int` | Cap, 1 to 255; 0 clears the record. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_vis_cap"></a>
<details>
<summary><code>iec_client_vis_cap</code> — Recorded visible-string cap</summary>

Recorded visible-string cap. Returns 0 if none is stored; writes then still use 255.

```c
int iec_client_vis_cap(IecClient *client, const char *domain, const char *item);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | MMS object name. |

**Return:** The cap; 0 if none is stored or the handle is null.

</details>

<a id="fn-iec_client_read_utf8"></a>
<details>
<summary><code>iec_client_read_utf8</code> — Read Unicode255; VisibleString is accepted as UTF-8 text</summary>

Read an SCL `Unicode255` leaf (MMS MMSString). If the peer returns VisibleString, it is accepted as UTF-8 text. Do not use this to read or write `VisString*`. If the destination buffer is too small, the call fails and does not truncate. Content must be valid UTF-8 and must not contain a 0 byte.

```c
int iec_client_read_utf8(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS object name, for example GGIO1$SP$NamU$setVal. |
| `dst` | out | `char *` | Receives UTF-8 text. |
| `cap` | in | `size_t` | Buffer capacity in bytes. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_utf8"></a>
<details>
<summary><code>iec_client_write_utf8</code> — Write Unicode255, encoded as MMSString (0x90)</summary>

Write UTF-8 text to a `Unicode255` leaf. The PDU uses MMS Data tag `0x90`, not VisibleString `0x8A`. A write to `VisString*` is type-rejected. `text` must be valid UTF-8 and must not contain a 0 byte.

```c
int iec_client_write_utf8(IecClient *client, const char *domain, const char *item, const char *text);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS object name. |
| `text` | in | `const char *` | UTF-8 text, at most 255 bytes. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_octets"></a>
<details>
<summary><code>iec_client_write_octets</code> — Write an octet-string leaf, commonly used for report entry identifiers</summary>

Write an octet-string leaf, commonly used for report entry identifiers.

```c
int iec_client_write_octets(IecClient *client, const char *domain, const char *item, const uint8_t *data, size_t len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `data` | in/out | `const uint8_t *` | File content or octets. |
| `len` | in | `size_t` | Length in bytes. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_octets"></a>
<details>
<summary><code>iec_client_read_octets</code> — Read an MMS octet-string leaf</summary>

Read an MMS octet-string leaf.

```c
int iec_client_read_octets(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `dst` | out | `uint8_t *` | Buffer supplied by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails without truncating, depending on the function. |
| `out_len` | out | `size_t *` | Bytes actually written. May be NULL. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_utc"></a>
<details>
<summary><code>iec_client_read_utc</code> — Read an MMS 8-byte UTC leaf</summary>

Read an MMS 8-byte UTC leaf.

```c
int iec_client_read_utc(IecClient *client, const char *domain, const char *item, uint8_t utc[8]);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `utc` | in/out | `uint8_t [8]` | UTCTime: seconds (4 big-endian) + fraction (3) + quality (1). Seconds are Unix epoch. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_utc"></a>
<details>
<summary><code>iec_client_write_utc</code> — Write an MMS 8-byte UTC leaf</summary>

Write an MMS 8-byte UTC leaf.

```c
int iec_client_write_utc(IecClient *client, const char *domain, const char *item, const uint8_t utc[8]);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. Leaf such as LN$FC$DO$DA; control block such as LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `utc` | in/out | `const uint8_t [8]` | UTCTime: seconds (4 big-endian) + fraction (3) + quality (1). Seconds are Unix epoch. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>
