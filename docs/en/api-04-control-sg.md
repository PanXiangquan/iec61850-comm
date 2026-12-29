# 4. Control and setting groups (IED)
[Language](../../README.md) · [中文](../api-04-control-sg.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-4">4. Control and setting groups (IED)</h3>

IED-side remote control: hook, Select, Operate, Cancel. Change settings: select the edit group, write values, confirm, switch the active group. Client-side remote control is in groups 10 and 14.

<a id="fn-iec_control_set_handler"></a>
<details>
<summary><code>iec_control_set_handler</code> — Install a control hook; fn is called on a real Operate</summary>

Install a control hook; fn is called on a real Operate.

```c
void iec_control_set_handler(IecModel *model, IecCtlFn fn, void *user);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `fn` | in | `IecCtlFn` | Control callback. Non-zero return means reject, and IEC_CAUSE_* is written through add_cause. NULL cancels. |
| `user` | in | `void *` | User pointer passed through to the callback; the library does not interpret it. |

**Returns:** None.

</details>

<a id="fn-iec_control_select"></a>
<details>
<summary><code>iec_control_select</code> — Select: select a control object by client_id</summary>

Select: select a control object by client_id. If the object has `stSeld`, Select sets it true; Cancel, select timeout, or a successful operate-once Operate clears it false. With `sboClass=1`, Select is kept after Operate and `stSeld` stays true. If that leaf is absent, it is not changed. If SCL Services does not enable ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_select(IecModel *model, const char *ref, uint32_t client_id, int test, int *add_cause);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO or domain/LN.DO.DA. |
| `client_id` | in | `uint32_t` | Client number that distinguishes Select or report enable; chosen by the caller. |
| `test` | in | `int` | Non-zero means test: control does not change process state. |
| `add_cause` | out | `int *` | Additional cause; see IEC_CAUSE_*. May be NULL. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_control_operate"></a>
<details>
<summary><code>iec_control_operate</code> — Operate: execute a control command and change process state</summary>

Operate: execute a control command and change process state. SBO by default deselects after Operate; if the object has `sboClass=1` (operate-many), Select is kept after Operate and the timer is restarted from `sboTimeout`. When `pulseConfig.cmdQual=0` and `onDur>0`, output is pulsed; `iec_control_tick` pulls the process value back after `onDur`, and pulses again according to `offDur`/`numPls`. While TimeActivatedOperate is pending, or while enhanced-security `operTimeout` is waiting, another Operate/Select returns command already in execution. If enhanced security has `operTimeout` written, Operate does not change the process value immediately; CommandTermination is sent only after the process value follows ctlVal. Timeout sends LastApplError with additional cause Time-limit-over. If the object has `CmdBlk` or `blkEna` true, Select and Operate are rejected; `BlkOpn` blocks open, `BlkCls` blocks close. If those leaves are absent, they are not checked. After SelectWithValue, Operate ctlVal, ctlNum, Test, and origin must match SBOw. `orCat` must be 0–8; `orIdent` at most 64 bytes; `ctlNum` must be 0–255; Check must be 2 bits. If the process value already equals ctlVal, Operate is rejected with additional cause Position-reached. INC Enum stVal is mapped from integer ctlVal. If the file writes `Services` without `TimerActivatedControl`, Operate with `operTm` fails. If SCL Services does not enable ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_operate(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO or domain/LN.DO.DA. |
| `cmd` | in | `const IecCtlCmd *` | Full control command; see struct IecCtlCmd. |
| `add_cause` | out | `int *` | Additional cause; see IEC_CAUSE_*. May be NULL. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_control_cancel"></a>
<details>
<summary><code>iec_control_cancel</code> — Cancel: clear Select for that client_id</summary>

Cancel: clear Select for that client_id. If the object is not selected and no TimeActivatedOperate or enhanced-security wait is pending, Cancel fails with additional cause Object-not-selected. If TimeActivatedOperate has not yet reached its time, or enhanced security is still waiting for the process value, Cancel aborts this execution and sends LastApplError with additional cause Abortion-by-cancel. A local call does not check ctlVal; MMS Cancel goes through `iec_control_cancel_cmd`, and after SelectWithValue or a pending Operate, ctlVal, ctlNum, Test, and origin must match. If SCL Services does not enable ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_cancel(IecModel *model, const char *ref, uint32_t client_id, int *add_cause);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO or domain/LN.DO.DA. |
| `client_id` | in | `uint32_t` | Client number that distinguishes Select or report enable; chosen by the caller. |
| `add_cause` | out | `int *` | Additional cause; see IEC_CAUSE_*. May be NULL. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_control_cancel_cmd"></a>
<details>
<summary><code>iec_control_cancel_cmd</code> — Cancel with full control parameters</summary>

Cancel with full control parameters. If the object is not selected and no execution is pending, Cancel fails with additional cause Object-not-selected. After SelectWithValue, or while TimeActivatedOperate / operTimeout is pending, ctlVal, ctlNum, Test, and origin must match the previous command; otherwise additional cause Inconsistent-parameters. If SCL Services does not enable ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_cancel_cmd(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO or domain/LN.DO.DA. |
| `cmd` | in | `const IecCtlCmd *` | Cancel parameters, including client_id, ctlVal, ctlNum, Test, origin. |
| `add_cause` | out | `int *` | Additional cause; see IEC_CAUSE_*. May be NULL. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_control_tick"></a>
<details>
<summary><code>iec_control_tick</code> — Clear expired Select; now_ms is monotonic milliseconds</summary>

Clear expired Select, pulses, and operTimeout; now_ms is monotonic milliseconds. After sboTimeout expires, Select is cleared and LastApplError is recorded for the selector with additional cause Time-limit-over. While TimeActivatedOperate or operTimeout is waiting, select timeout is not applied.

```c
void iec_control_tick(IecModel *model, uint32_t now_ms);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `now_ms` | in | `uint32_t` | Monotonic milliseconds from iec_mono_ms(). Used for timeouts, BufTm, and GOOSE retransmission. |

**Returns:** None.

</details>

<a id="fn-iec_control_count"></a>
<details>
<summary><code>iec_control_count</code> — Controllable-object count</summary>

Empty model returns 0. If SCL Services does not enable GetDirectory, returns 0. If Services is omitted, the service is open.

```c
int iec_control_count(const IecModel *model);
```

</details>

<a id="fn-iec_control_ref"></a>
<details>
<summary><code>iec_control_ref</code> — Object reference of the controllable object at index</summary>

Writes `domain/LN.DO`. Out of range `IEC_ERR_NOT_FOUND`. If SCL Services does not enable GetDirectory, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_ref(const IecModel *model, int index, char *ref, size_t cap);
```

</details>

<a id="fn-iec_control_selected"></a>
<details>
<summary><code>iec_control_selected</code> — Read Select state and selector</summary>

`selected` writes 0 or 1; `owner` may be null. Expired Select is treated as not selected; internal state is not changed. If SCL Services does not enable ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_selected(const IecModel *model, const char *ref, int *selected, uint32_t *owner);
```

</details>

<a id="fn-iec_control_remain_ms"></a>
<details>
<summary><code>iec_control_remain_ms</code> — Remaining Select milliseconds</summary>

Not selected or already expired returns 0; object not found returns a negative value. If SCL Services does not enable ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_remain_ms(const IecModel *model, const char *ref);
```

</details>

<a id="fn-iec_control_timed"></a>
<details>
<summary><code>iec_control_timed</code> — Whether TimeActivatedOperate is still waiting for operTm</summary>

`pending` writes 0 or 1. If SCL Services does not enable ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_timed(const IecModel *model, const char *ref, int *pending);
```

</details>

<a id="fn-iec_control_oper_tm"></a>
<details>
<summary><code>iec_control_oper_tm</code> — Read the pending operTm</summary>

If nothing is pending, `oper_tm` is cleared to zero. If SCL Services does not enable ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_oper_tm(const IecModel *model, const char *ref, uint8_t oper_tm[8]);
```

</details>

<a id="fn-iec_control_timed_remain_s"></a>
<details>
<summary><code>iec_control_timed_remain_s</code> — Remaining TimeActivatedOperate seconds</summary>

Nothing pending or already due returns 0. If SCL Services does not enable ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_timed_remain_s(const IecModel *model, const char *ref);
```

</details>

<a id="fn-iec_control_model"></a>
<details>
<summary><code>iec_control_model</code> — Read ctlModel</summary>

ctl_model writes IEC_CTL_*. Object not found returns IEC_ERR_NOT_FOUND. If SCL Services does not enable ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_control_model(const IecModel *model, const char *ref, int *ctl_model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | IED model. |
| `ref` | in | `const char *` | Object reference domain/LN.DO. |
| `ctl_model` | out | `int *` | IEC_CTL_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_select_active"></a>
<details>
<summary><code>iec_sg_select_active</code> — Switch the active setting group; sg starts at 1</summary>

Switch the active setting group; sg starts at 1.

```c
int iec_sg_select_active(IecModel *model, int sg);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `sg` | in | `int` | Setting-group number, starting at 1. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_select_edit"></a>
<details>
<summary><code>iec_sg_select_edit</code> — Select the edit setting group; sg starts at 1</summary>

Select the edit setting group; sg starts at 1.

```c
int iec_sg_select_edit(IecModel *model, int sg);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `sg` | in | `int` | Setting-group number, starting at 1. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_set_bool"></a>
<details>
<summary><code>iec_sg_set_bool</code> — Write a boolean setting into the current edit group</summary>

Write a boolean setting into the current edit group. If SCL Services does not enable setting-group edit, returns `IEC_ERR_STATE`.

```c
int iec_sg_set_bool(IecModel *model, const char *ref, int value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO or domain/LN.DO.DA. |
| `value` | in | `int` | Value to write. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_set_int64"></a>
<details>
<summary><code>iec_sg_set_int64</code> — Write an INT64 setting into the current edit group</summary>

Write an INT64 setting into the current edit group. The leaf must be a signed integer; 64-bit stores the full-width value; a narrower leaf must be able to hold it. The active group cannot read the new value until confirm. VisibleString and other kinds return IEC_ERR_TYPE.

```c
int iec_sg_set_int64(IecModel *model, const char *ref, int64_t value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `value` | in | `int64_t` | Value to write. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_set_uint64"></a>
<details>
<summary><code>iec_sg_set_uint64</code> — Write an INT64U setting into the current edit group</summary>

Write an INT64U setting into the current edit group. The leaf must be an unsigned integer; 64-bit stores the full-width value; a narrower leaf must be able to hold it. The active group cannot read the new value until confirm. VisibleString and other kinds return IEC_ERR_TYPE.

```c
int iec_sg_set_uint64(IecModel *model, const char *ref, uint64_t value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `value` | in | `uint64_t` | Value to write. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_set_double"></a>
<details>
<summary><code>iec_sg_set_double</code> — Write a FLOAT64 setting into the current edit group</summary>

Write a FLOAT64 setting into the current edit group. The leaf must be floating-point; 64-bit stores the full-width value; a 32-bit leaf writes se_f. The active group cannot read the new value until confirm. VisibleString and other kinds return IEC_ERR_TYPE.

```c
int iec_sg_set_double(IecModel *model, const char *ref, double value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `value` | in | `double` | Value to write. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_set_utf8"></a>
<details>
<summary><code>iec_sg_set_utf8</code> — Write a Unicode setting into the current edit group</summary>

Write a Unicode255 setting into the current edit group. The leaf must be UTF-8; for VisibleString use `iec_sg_set_vis`. The active group cannot read the new value until confirm.

```c
int iec_sg_set_utf8(IecModel *model, const char *ref, const char *text);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `text` | in | `const char *` | UTF-8 text. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_set_utc"></a>
<details>
<summary><code>iec_sg_set_utc</code> — Write a Timestamp/EntryTime setting into the current edit group</summary>

Write a Timestamp or EntryTime setting into the current edit group. Internal 8-byte layout is the same as `iec_time_from_unix`. VisibleString and other kinds return IEC_ERR_TYPE. The active group cannot read the new value until confirm.

```c
int iec_sg_set_utc(IecModel *model, const char *ref, const uint8_t utc[8]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `utc` | in | `const uint8_t[8]` | 8-byte UTC. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_set_octet"></a>
<details>
<summary><code>iec_sg_set_octet</code> — Write an octet-string setting into the current edit group</summary>

Write an octet-string setting into the current edit group. Length cannot exceed SCL OctetN. VisibleString and other kinds return IEC_ERR_TYPE. The active group cannot read the new value until confirm.

```c
int iec_sg_set_octet(IecModel *model, const char *ref, const uint8_t *data, size_t n);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `data` | in | `const uint8_t *` | Octet-string content. May be null when length is 0. |
| `n` | in | `size_t` | Byte count. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_set_int128"></a>
<details>
<summary><code>iec_sg_set_int128</code> — Write an INT128 setting into the current edit group</summary>

Write an INT128 setting into the current edit group. `be` is 16-byte big-endian two's complement. A leaf that is not 128 bits, or VisibleString and other kinds, returns IEC_ERR_TYPE. The active group cannot read the new value until confirm.

```c
int iec_sg_set_int128(IecModel *model, const char *ref, const uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `be` | in | `const uint8_t[16]` | 16-byte big-endian two's complement. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_set_uint128"></a>
<details>
<summary><code>iec_sg_set_uint128</code> — Write an INT128U setting into the current edit group</summary>

Write an INT128U setting into the current edit group. `be` is 16-byte unsigned big-endian. A leaf that is not 128 bits, or VisibleString and other kinds, returns IEC_ERR_TYPE. The active group cannot read the new value until confirm.

```c
int iec_sg_set_uint128(IecModel *model, const char *ref, const uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `be` | in | `const uint8_t[16]` | 16-byte unsigned big-endian. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_set_bitstr"></a>
<details>
<summary><code>iec_sg_set_bitstr</code> — Write a bit-string setting into the current edit group</summary>

Write a Check, Dbpos, or similar bit-string setting into the current edit group. `bit_len` must match the SCL width (Check/Dbpos is 2). VisibleString and other kinds return IEC_ERR_TYPE. The active group cannot read the new value until confirm.

```c
int iec_sg_set_bitstr(IecModel *model, const char *ref, uint32_t bits, int bit_len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `bits` | in | `uint32_t` | Bit string. bit 0 is the first bit sent. |
| `bit_len` | in | `int` | Bit count; must match SCL. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_set_bitstr_bytes"></a>
<details>
<summary><code>iec_sg_set_bitstr_bytes</code> — Write an arbitrary-length bit-string setting into the current edit group</summary>

Write an arbitrary-length bit-string setting into the current edit group. In `bytes`, bit0 is the high bit of the first byte. The active group cannot read the new value until confirm.

```c
int iec_sg_set_bitstr_bytes(IecModel *model, const char *ref, const uint8_t *bytes, int bit_len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `bytes` | in | `const uint8_t *` | Bit content. |
| `bit_len` | in | `int` | Bit count; must match SCL. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_confirm"></a>
<details>
<summary><code>iec_sg_confirm</code> — Confirm the edit group; switch the active group afterwards to read the new values</summary>

Confirm the edit group; switch the active group afterwards to read the new values. If SCL Services does not enable setting-group edit, returns `IEC_ERR_STATE`.

```c
int iec_sg_confirm(IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_bool"></a>
<details>
<summary><code>iec_sg_get_bool</code> — Read a boolean setting of the current active group</summary>

Read a boolean setting of the current active group. If SCL Services does not enable SettingGroups or ReadWrite, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_sg_get_bool(const IecModel *model, const char *ref, int *value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO or domain/LN.DO.DA. |
| `value` | out | `int *` | Writes the current value. Caller provides the variable address. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_vis"></a>
<details>
<summary><code>iec_sg_get_vis</code> — Read a visible-string setting of the current active group</summary>

Read a VisibleString setting of the current active group. If the destination buffer cannot hold the result, returns `IEC_ERR_ARG` and does not truncate.

```c
int iec_sg_get_vis(const IecModel *model, const char *ref, char *dst, size_t cap);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `dst` | out | `char *` | Caller buffer. |
| `cap` | in | `size_t` | Buffer capacity. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_int64"></a>
<details>
<summary><code>iec_sg_get_int64</code> — Read an INT64 setting of the current active group</summary>

Read an INT64 setting of the current active group. A 64-bit leaf reads sg_i64; a narrower integer leaf reads the active group's 32-bit value and widens it.

```c
int iec_sg_get_int64(const IecModel *model, const char *ref, int64_t *value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `value` | out | `int64_t *` | Writes the current value. Caller provides the variable address. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_uint64"></a>
<details>
<summary><code>iec_sg_get_uint64</code> — Read an INT64U setting of the current active group</summary>

Read an INT64U setting of the current active group. A 64-bit leaf reads sg_u64; a narrower unsigned leaf reads the active group's 32-bit value and widens it.

```c
int iec_sg_get_uint64(const IecModel *model, const char *ref, uint64_t *value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `value` | out | `uint64_t *` | Writes the current value. Caller provides the variable address. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_double"></a>
<details>
<summary><code>iec_sg_get_double</code> — Read a FLOAT64 setting of the current active group</summary>

Read a FLOAT64 setting of the current active group. A 64-bit leaf reads sg_d; a 32-bit leaf reads the active group's float and widens it.

```c
int iec_sg_get_double(const IecModel *model, const char *ref, double *value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `value` | out | `double *` | Writes the current value. Caller provides the variable address. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_utf8"></a>
<details>
<summary><code>iec_sg_get_utf8</code> — Read a Unicode setting of the current active group</summary>

Read a Unicode255 setting of the current active group. A VisibleString leaf returns IEC_ERR_TYPE. If the destination buffer cannot hold the result, returns `IEC_ERR_ARG` and does not truncate.

```c
int iec_sg_get_utf8(const IecModel *model, const char *ref, char *dst, size_t cap);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `dst` | out | `char *` | Caller buffer. |
| `cap` | in | `size_t` | Buffer capacity. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_utc"></a>
<details>
<summary><code>iec_sg_get_utc</code> — Read a Timestamp/EntryTime setting of the current active group</summary>

Read Timestamp or EntryTime of the current active group. Internal 8-byte layout is the same as `iec_time_from_unix`.

```c
int iec_sg_get_utc(const IecModel *model, const char *ref, uint8_t utc[8]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `utc` | out | `uint8_t[8]` | Writes 8-byte UTC. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_octet"></a>
<details>
<summary><code>iec_sg_get_octet</code> — Read an octet-string setting of the current active group</summary>

Read an octet-string setting of the current active group. `out_n` writes the actual length and may be null.

```c
int iec_sg_get_octet(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, size_t *out_n);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `dst` | out | `uint8_t *` | Caller buffer; may be null. |
| `cap` | in | `size_t` | Buffer capacity. |
| `out_n` | out | `size_t *` | Actual length; may be null. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_int128"></a>
<details>
<summary><code>iec_sg_get_int128</code> — Read an INT128 setting of the current active group</summary>

Read an INT128 setting of the current active group. `be` writes 16-byte big-endian two's complement. A leaf that is not 128 bits returns IEC_ERR_TYPE.

```c
int iec_sg_get_int128(const IecModel *model, const char *ref, uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `be` | out | `uint8_t[16]` | Writes 16-byte big-endian two's complement. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_uint128"></a>
<details>
<summary><code>iec_sg_get_uint128</code> — Read an INT128U setting of the current active group</summary>

Read an INT128U setting of the current active group. `be` writes 16-byte unsigned big-endian. A leaf that is not 128 bits returns IEC_ERR_TYPE.

```c
int iec_sg_get_uint128(const IecModel *model, const char *ref, uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `be` | out | `uint8_t[16]` | Writes 16-byte unsigned big-endian. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_bitstr"></a>
<details>
<summary><code>iec_sg_get_bitstr</code> — Read a bit-string setting of the current active group</summary>

Read a bit-string setting of the current active group. `bit_len` writes the SCL width and may be null. A leaf that is not a bit string returns IEC_ERR_TYPE.

```c
int iec_sg_get_bitstr(const IecModel *model, const char *ref, uint32_t *bits, int *bit_len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `ref` | in | `const char *` | Object reference of the form domain/LN.DO.DA. |
| `bits` | out | `uint32_t *` | Writes the bit string. |
| `bit_len` | out | `int *` | Writes the bit count; may be null. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_get_bitstr_bytes"></a>
<details>
<summary><code>iec_sg_get_bitstr_bytes</code> — Read an arbitrary-length bit-string setting of the current active group</summary>

Read an arbitrary-length bit-string setting of the current active group. `dst` may be null to query only the bit count.

```c
int iec_sg_get_bitstr_bytes(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, int *bit_len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `ref` | in | `const char *` | Object reference. |
| `dst` | out | `uint8_t *` | Caller buffer; may be null. |
| `cap` | in | `size_t` | Buffer capacity. |
| `bit_len` | out | `int *` | Writes the bit count; may be null. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_active"></a>
<details>
<summary><code>iec_sg_active</code> — Read the current active setting-group number</summary>

Read the current active setting-group number.

```c
int iec_sg_active(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |

**Returns:** Current active group number (starting at 1). If SCL Services does not enable GetCBValues, returns 0. If Services is omitted, the service is open.

</details>

<a id="fn-iec_sg_edit"></a>
<details>
<summary><code>iec_sg_edit</code> — Read the current edit setting-group number; 0 means no edit group</summary>

Read the current edit setting-group number (SGCB.EditSG). 0 means no edit group is selected. Corresponds to `iec_sg_select_edit`.

```c
int iec_sg_edit(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. Null pointer returns 0. |

**Returns:** Current edit group number (starting at 1); 0 means no edit group.

</details>

<a id="fn-iec_sg_count"></a>
<details>
<summary><code>iec_sg_count</code> — Read setting-group count NumOfSG</summary>

Read setting-group count (SGCB.NumOfSG). Empty model defaults to 1; after SCL is loaded, SettingControl.numOfSGs is used, range 1–255. Null pointer returns 0.

```c
int iec_sg_count(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. Null pointer returns 0. |

**Returns:** Setting-group count (starting at 1); null pointer returns 0.

</details>

<a id="fn-iec_sg_last_act"></a>
<details>
<summary><code>iec_sg_last_act</code> — Read the time of the last active-group switch, LActTm</summary>

Read UTC of the last active-group switch (SGCB.LActTm). If never switched, all 8 bytes are 0.

```c
int iec_sg_last_act(const IecModel *model, uint8_t utc[8]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. |
| `utc` | out | `uint8_t [8]` | 8-byte UTC. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_reserve"></a>
<details>
<summary><code>iec_sg_reserve</code> — Ed2.1 reserve SGCB; seconds is the duration; <=0 releases</summary>

From Ed2.1, reserve the setting-group control block (SGCB.ResvTms). `seconds` greater than 0 is the reservation duration in seconds; less than or equal to 0 releases. Seconds converted to milliseconds cannot exceed 32-bit unsigned. Earlier editions return IEC_ERR_STATE. While another client holds the reservation, a client cannot select the edit group, confirm edit, switch the active group, write SE, or change ResvTms. If SCL Services does not enable setting groups, returns `IEC_ERR_STATE`.

```c
int iec_sg_reserve(IecModel *model, int32_t seconds, uint32_t client_id);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `seconds` | in | `int32_t` | Reservation seconds; <=0 releases. |
| `client_id` | in | `uint32_t` | Reserving client number; 0 is recorded as 1. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_sg_resv_tms"></a>
<details>
<summary><code>iec_sg_resv_tms</code> — Read remaining SGCB.ResvTms seconds</summary>

Read remaining reservation seconds of the setting-group control block. Not reserved, already expired, or IED without this attribute returns 0.

```c
int iec_sg_resv_tms(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. Null pointer returns 0. |

**Returns:** Remaining seconds; not reserved or null pointer returns 0.

</details>

<a id="fn-iec_sg_resv_owner"></a>
<details>
<summary><code>iec_sg_resv_owner</code> — Read the client number that reserved SGCB; 0 if not reserved</summary>

Read the client number that reserved the setting-group control block. Not reserved, already expired, or IED without ResvTms returns 0.

```c
int iec_sg_resv_owner(const IecModel *model);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle from iec_model_create. Null pointer returns 0. |

**Returns:** Client number; not reserved or null pointer returns 0.

</details>

<a id="fn-iec_sgcb_info"></a>
<details>
<summary><code>iec_sgcb_info</code> — IED-side read of current setting-group control-block attributes</summary>

IED program reads SGCB NumOfSG, ActSG, EditSG, LActTm, ResvTms in one call. Fields are the same as `iec_client_get_sgcb`. CnfEdit always reads as 0. Before Ed2.1, ResvTms is 0. If SCL Services does not enable GetCBValues, returns `IEC_ERR_STATE`. If Services is omitted, the service is open.

```c
int iec_sgcb_info(const IecModel *model, IecSgCbInfo *info);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `model` | in | `const IecModel *` | Model handle. |
| `info` | out | `IecSgCbInfo *` | Writes each attribute. |

**Returns:** IEC_OK(0) on success; null pointer `IEC_ERR_ARG`.

</details>
