# 4. 控制与定值组（装置侧）

[语言 / Language](../README.md) · **中文** | [English](en/api-04-control-sg.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-4">4. 控制与定值组（装置侧）</h3>

装置内部执行遥控：挂钩、选择、执行、取消。改定值：选编辑组、写值、确认、切激活组。主站遥控见第 10、14 组。

<a id="fn-iec_control_set_handler"></a>
<details>
<summary><code>iec_control_set_handler</code> — 安装控制挂钩；真正 Operate 时回调 fn</summary>

安装控制挂钩；真正 Operate 时回调 fn。

```c
void iec_control_set_handler(IecModel *model, IecCtlFn fn, void *user);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `fn` | 入 | `IecCtlFn` | 控制回调。返回非 0 表示拒绝，并通过 add_cause 填写 IEC_CAUSE_*。NULL 取消。 |
| `user` | 入 | `void *` | 原样传给回调的用户指针，库不解释。 |

**返回：** 无。

</details>

<a id="fn-iec_control_select"></a>
<details>
<summary><code>iec_control_select</code> — Select：按 client_id 选择控制对象</summary>

Select：按 client_id 选择控制对象。对象带 `stSeld` 时选择置真；取消、选择超时或 operate-once 执行成功后清假。`sboClass=1` 执行后仍保持选择，`stSeld` 仍为真。没有该叶子则不改。SCL Services 没开 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_select(IecModel *model, const char *ref, uint32_t client_id, int test, int *add_cause);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO 或 domain/LN.DO.DA。 |
| `client_id` | 入 | `uint32_t` | 区分选择对象或使能报告的客户端编号，由调用方自定。 |
| `test` | 入 | `int` | 非 0 表示测试：控制不改过程状态。 |
| `add_cause` | 出 | `int *` | 附加原因，见 IEC_CAUSE_*。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_control_operate"></a>
<details>
<summary><code>iec_control_operate</code> — Operate：执行控制命令并改过程状态</summary>

Operate：执行控制命令并改过程状态。SBO 缺省在执行后解除选择；对象带 `sboClass=1`（operate-many）时执行后仍保持选择，并按 `sboTimeout` 重新计时。`pulseConfig.cmdQual=0` 且 `onDur>0` 时按脉冲输出，由 `iec_control_tick` 在 `onDur` 后把过程值拉回，并按 `offDur`/`numPls` 再发。TimeActivatedOperate 挂起或增强安全 `operTimeout` 等待期间，再 Operate/Select 返回命令正在执行。增强安全若写了 `operTimeout`，Operate 不立刻改过程值；过程值写回跟上 ctlVal 后才发 CommandTermination。超时发 LastApplError，附加原因 Time-limit-over。对象带 `CmdBlk` 或 `blkEna` 为真时拒绝选择和执行；`BlkOpn` 挡分闸，`BlkCls` 挡合闸。没有这些叶子则不判。SelectWithValue 之后，Operate 的 ctlVal、ctlNum、Test 和 origin 必须和 SBOw 一致。`orCat` 须为 0～8；`orIdent` 最长 64 字节；`ctlNum` 须为 0～255；Check 须为 2 位。过程值已经等于 ctlVal 时拒绝，附加原因 Position-reached。INC 的 Enum stVal 按整数 ctlVal 映射。文件写了 `Services` 且没有 `TimerActivatedControl` 时，带 `operTm` 的 Operate 失败。SCL Services 没开 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_operate(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO 或 domain/LN.DO.DA。 |
| `cmd` | 入 | `const IecCtlCmd *` | 完整控制命令，见结构体 IecCtlCmd。 |
| `add_cause` | 出 | `int *` | 附加原因，见 IEC_CAUSE_*。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_control_cancel"></a>
<details>
<summary><code>iec_control_cancel</code> — Cancel：解除该 client_id 的选择</summary>

Cancel：解除该 client_id 的选择。对象未选择、也没有挂起的 TimeActivatedOperate 或增强安全等待时失败，附加原因 Object-not-selected。TimeActivatedOperate 尚未到点，或增强安全还在等过程值时，Cancel 中止这次执行并发 LastApplError，附加原因 Abortion-by-cancel。本地调用不核对 ctlVal；MMS Cancel 走 `iec_control_cancel_cmd`，SelectWithValue 或挂起 Operate 之后 ctlVal、ctlNum、Test、origin 必须一致。SCL Services 没开 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_cancel(IecModel *model, const char *ref, uint32_t client_id, int *add_cause);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO 或 domain/LN.DO.DA。 |
| `client_id` | 入 | `uint32_t` | 区分选择对象或使能报告的客户端编号，由调用方自定。 |
| `add_cause` | 出 | `int *` | 附加原因，见 IEC_CAUSE_*。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_control_cancel_cmd"></a>
<details>
<summary><code>iec_control_cancel_cmd</code> — 带完整控制参数的 Cancel</summary>

带完整控制参数的 Cancel。对象未选择、也没有挂起执行时失败，附加原因 Object-not-selected。SelectWithValue 之后，或 TimeActivatedOperate / operTimeout 挂起期间，ctlVal、ctlNum、Test 和 origin 必须与先前命令一致，否则附加原因 Inconsistent-parameters。SCL Services 没开 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_cancel_cmd(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO 或 domain/LN.DO.DA。 |
| `cmd` | 入 | `const IecCtlCmd *` | Cancel 参数，含 client_id、ctlVal、ctlNum、Test、origin。 |
| `add_cause` | 出 | `int *` | 附加原因，见 IEC_CAUSE_*。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_control_tick"></a>
<details>
<summary><code>iec_control_tick</code> — 清过期选择；now_ms 是单调毫秒</summary>

清过期选择、脉冲和 operTimeout；now_ms 是单调毫秒。sboTimeout 到点后解除选择，并向选择者记下 LastApplError，附加原因 Time-limit-over。TimeActivatedOperate 或 operTimeout 等待期间不按选择超时处理。

```c
void iec_control_tick(IecModel *model, uint32_t now_ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `now_ms` | 入 | `uint32_t` | 单调毫秒，用 iec_mono_ms()。用于超时、BufTm、GOOSE 重传。 |

**返回：** 无。

</details>

<a id="fn-iec_control_count"></a>
<details>
<summary><code>iec_control_count</code> — 可控对象个数</summary>

空模型返回 0。SCL Services 没开 GetDirectory 时返回 0。没写 Services 时开放。

```c
int iec_control_count(const IecModel *model);
```

</details>

<a id="fn-iec_control_ref"></a>
<details>
<summary><code>iec_control_ref</code> — 第 index 个可控对象引用</summary>

写出 `domain/LN.DO`。越界 `IEC_ERR_NOT_FOUND`。SCL Services 没开 GetDirectory 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_ref(const IecModel *model, int index, char *ref, size_t cap);
```

</details>

<a id="fn-iec_control_selected"></a>
<details>
<summary><code>iec_control_selected</code> — 读选择状态和选择者</summary>

`selected` 写出 0 或 1；`owner` 可空。过期选择视为未选，不改内部状态。SCL Services 没开 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_selected(const IecModel *model, const char *ref, int *selected, uint32_t *owner);
```

</details>

<a id="fn-iec_control_remain_ms"></a>
<details>
<summary><code>iec_control_remain_ms</code> — 选择剩余毫秒</summary>

未选或已过期返回 0；找不到对象返回负数。SCL Services 没开 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_remain_ms(const IecModel *model, const char *ref);
```

</details>

<a id="fn-iec_control_timed"></a>
<details>
<summary><code>iec_control_timed</code> — TimeActivatedOperate 是否还在等 operTm</summary>

`pending` 写出 0 或 1。SCL Services 没开 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_timed(const IecModel *model, const char *ref, int *pending);
```

</details>

<a id="fn-iec_control_oper_tm"></a>
<details>
<summary><code>iec_control_oper_tm</code> — 读出挂起的 operTm</summary>

没有挂起时 `oper_tm` 清零。SCL Services 没开 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_oper_tm(const IecModel *model, const char *ref, uint8_t oper_tm[8]);
```

</details>

<a id="fn-iec_control_timed_remain_s"></a>
<details>
<summary><code>iec_control_timed_remain_s</code> — TimeActivatedOperate 剩余秒</summary>

没有挂起或已经到点返回 0。SCL Services 没开 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_timed_remain_s(const IecModel *model, const char *ref);
```

</details>

<a id="fn-iec_control_model"></a>
<details>
<summary><code>iec_control_model</code> — 读 ctlModel</summary>

ctl_model 写出 IEC_CTL_*。找不到对象返回 IEC_ERR_NOT_FOUND。SCL Services 没开 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_model(const IecModel *model, const char *ref, int *ctl_model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 装置模型。 |
| `ref` | 入 | `const char *` | 对象引用 domain/LN.DO。 |
| `ctl_model` | 出 | `int *` | IEC_CTL_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_select_active"></a>
<details>
<summary><code>iec_sg_select_active</code> — 切换激活定值组，sg 从 1 起</summary>

切换激活定值组，sg 从 1 起。

```c
int iec_sg_select_active(IecModel *model, int sg);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `sg` | 入 | `int` | 定值组号，从 1 起。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_select_edit"></a>
<details>
<summary><code>iec_sg_select_edit</code> — 选择编辑定值组，sg 从 1 起</summary>

选择编辑定值组，sg 从 1 起。

```c
int iec_sg_select_edit(IecModel *model, int sg);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `sg` | 入 | `int` | 定值组号，从 1 起。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_set_bool"></a>
<details>
<summary><code>iec_sg_set_bool</code> — 把布尔定值写入当前编辑组</summary>

把布尔定值写入当前编辑组。SCL Services 没开定值编辑时返回 `IEC_ERR_STATE`。

```c
int iec_sg_set_bool(IecModel *model, const char *ref, int value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO 或 domain/LN.DO.DA。 |
| `value` | 入 | `int` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_set_int64"></a>
<details>
<summary><code>iec_sg_set_int64</code> — 把 INT64 定值写入当前编辑组</summary>

把 INT64 定值写入当前编辑组。叶子须是有符号整数；64 位存满宽值，较窄叶子须能装下。确认之前激活组读不到新值。VisibleString 等种类返回 IEC_ERR_TYPE。

```c
int iec_sg_set_int64(IecModel *model, const char *ref, int64_t value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `value` | 入 | `int64_t` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_set_uint64"></a>
<details>
<summary><code>iec_sg_set_uint64</code> — 把 INT64U 定值写入当前编辑组</summary>

把 INT64U 定值写入当前编辑组。叶子须是无符号整数；64 位存满宽值，较窄叶子须能装下。确认之前激活组读不到新值。VisibleString 等种类返回 IEC_ERR_TYPE。

```c
int iec_sg_set_uint64(IecModel *model, const char *ref, uint64_t value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `value` | 入 | `uint64_t` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_set_double"></a>
<details>
<summary><code>iec_sg_set_double</code> — 把 FLOAT64 定值写入当前编辑组</summary>

把 FLOAT64 定值写入当前编辑组。叶子须是浮点；64 位存满宽值，32 位叶子写入 se_f。确认之前激活组读不到新值。VisibleString 等种类返回 IEC_ERR_TYPE。

```c
int iec_sg_set_double(IecModel *model, const char *ref, double value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `value` | 入 | `double` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_set_utf8"></a>
<details>
<summary><code>iec_sg_set_utf8</code> — 把 Unicode 定值写入当前编辑组</summary>

把 Unicode255 定值写入当前编辑组。叶子须是 UTF-8；VisibleString 请用 `iec_sg_set_vis`。确认之前激活组读不到新值。

```c
int iec_sg_set_utf8(IecModel *model, const char *ref, const char *text);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `text` | 入 | `const char *` | UTF-8 文本。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_set_utc"></a>
<details>
<summary><code>iec_sg_set_utc</code> — 把 Timestamp/EntryTime 定值写入当前编辑组</summary>

把 Timestamp 或 EntryTime 定值写入当前编辑组。内部 8 字节布局同 `iec_time_from_unix`。VisibleString 等种类返回 IEC_ERR_TYPE。确认之前激活组读不到新值。

```c
int iec_sg_set_utc(IecModel *model, const char *ref, const uint8_t utc[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `utc` | 入 | `const uint8_t[8]` | 8 字节 UTC。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_set_octet"></a>
<details>
<summary><code>iec_sg_set_octet</code> — 把八位组定值写入当前编辑组</summary>

把八位组定值写入当前编辑组。长度不能超过 SCL OctetN。VisibleString 等种类返回 IEC_ERR_TYPE。确认之前激活组读不到新值。

```c
int iec_sg_set_octet(IecModel *model, const char *ref, const uint8_t *data, size_t n);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `data` | 入 | `const uint8_t *` | 八位组内容。长度为 0 时可空。 |
| `n` | 入 | `size_t` | 字节数。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_set_int128"></a>
<details>
<summary><code>iec_sg_set_int128</code> — 把 INT128 定值写入当前编辑组</summary>

把 INT128 定值写入当前编辑组。`be` 为 16 字节大端二进制补码。非 128 位叶子或 VisibleString 等种类返回 IEC_ERR_TYPE。确认之前激活组读不到新值。

```c
int iec_sg_set_int128(IecModel *model, const char *ref, const uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `be` | 入 | `const uint8_t[16]` | 16 字节大端补码。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_set_uint128"></a>
<details>
<summary><code>iec_sg_set_uint128</code> — 把 INT128U 定值写入当前编辑组</summary>

把 INT128U 定值写入当前编辑组。`be` 为 16 字节无符号大端。非 128 位叶子或 VisibleString 等种类返回 IEC_ERR_TYPE。确认之前激活组读不到新值。

```c
int iec_sg_set_uint128(IecModel *model, const char *ref, const uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `be` | 入 | `const uint8_t[16]` | 16 字节无符号大端。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_set_bitstr"></a>
<details>
<summary><code>iec_sg_set_bitstr</code> — 把位串定值写入当前编辑组</summary>

把 Check、Dbpos 等位串定值写入当前编辑组。`bit_len` 须与 SCL 宽度一致（Check/Dbpos 为 2）。VisibleString 等种类返回 IEC_ERR_TYPE。确认之前激活组读不到新值。

```c
int iec_sg_set_bitstr(IecModel *model, const char *ref, uint32_t bits, int bit_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `bits` | 入 | `uint32_t` | 位串。bit 0 是第一个发出去的位。 |
| `bit_len` | 入 | `int` | 位数，须与 SCL 一致。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_set_bitstr_bytes"></a>
<details>
<summary><code>iec_sg_set_bitstr_bytes</code> — 把任意长度位串定值写入当前编辑组</summary>

把任意长度位串定值写入当前编辑组。`bytes` 的 bit0 在第一字节最高位。确认之前激活组读不到新值。

```c
int iec_sg_set_bitstr_bytes(IecModel *model, const char *ref, const uint8_t *bytes, int bit_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `bytes` | 入 | `const uint8_t *` | 位内容。 |
| `bit_len` | 入 | `int` | 位数，须与 SCL 一致。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_confirm"></a>
<details>
<summary><code>iec_sg_confirm</code> — 确认编辑组，随后切换激活组才读到新值</summary>

确认编辑组，随后切换激活组才读到新值。SCL Services 没开定值编辑时返回 `IEC_ERR_STATE`。

```c
int iec_sg_confirm(IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_bool"></a>
<details>
<summary><code>iec_sg_get_bool</code> — 读当前激活组的布尔定值</summary>

读当前激活组的布尔定值。SCL Services 没开 SettingGroups 或 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_sg_get_bool(const IecModel *model, const char *ref, int *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO 或 domain/LN.DO.DA。 |
| `value` | 出 | `int *` | 写出当前值。调用方提供变量地址。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_vis"></a>
<details>
<summary><code>iec_sg_get_vis</code> — 读当前激活组的可见字符串定值</summary>

读当前激活组的 VisibleString 定值。目标缓冲装不下返回 `IEC_ERR_ARG`，不截断。

```c
int iec_sg_get_vis(const IecModel *model, const char *ref, char *dst, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `dst` | 出 | `char *` | 调用方缓冲。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_int64"></a>
<details>
<summary><code>iec_sg_get_int64</code> — 读当前激活组的 INT64 定值</summary>

读当前激活组的 INT64 定值。64 位叶子读 sg_i64，较窄整数叶子读激活组的 32 位值并拓宽。

```c
int iec_sg_get_int64(const IecModel *model, const char *ref, int64_t *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `value` | 出 | `int64_t *` | 写出当前值。调用方提供变量地址。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_uint64"></a>
<details>
<summary><code>iec_sg_get_uint64</code> — 读当前激活组的 INT64U 定值</summary>

读当前激活组的 INT64U 定值。64 位叶子读 sg_u64，较窄无符号叶子读激活组的 32 位值并拓宽。

```c
int iec_sg_get_uint64(const IecModel *model, const char *ref, uint64_t *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `value` | 出 | `uint64_t *` | 写出当前值。调用方提供变量地址。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_double"></a>
<details>
<summary><code>iec_sg_get_double</code> — 读当前激活组的 FLOAT64 定值</summary>

读当前激活组的 FLOAT64 定值。64 位叶子读 sg_d，32 位叶子读激活组的 float 并拓宽。

```c
int iec_sg_get_double(const IecModel *model, const char *ref, double *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `value` | 出 | `double *` | 写出当前值。调用方提供变量地址。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_utf8"></a>
<details>
<summary><code>iec_sg_get_utf8</code> — 读当前激活组的 Unicode 定值</summary>

读当前激活组的 Unicode255 定值。VisibleString 叶子返回 IEC_ERR_TYPE。目标缓冲装不下返回 `IEC_ERR_ARG`，不截断。

```c
int iec_sg_get_utf8(const IecModel *model, const char *ref, char *dst, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `dst` | 出 | `char *` | 调用方缓冲。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_utc"></a>
<details>
<summary><code>iec_sg_get_utc</code> — 读当前激活组的 Timestamp/EntryTime 定值</summary>

读当前激活组的 Timestamp 或 EntryTime。内部 8 字节布局同 `iec_time_from_unix`。

```c
int iec_sg_get_utc(const IecModel *model, const char *ref, uint8_t utc[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `utc` | 出 | `uint8_t[8]` | 写出 8 字节 UTC。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_octet"></a>
<details>
<summary><code>iec_sg_get_octet</code> — 读当前激活组的八位组定值</summary>

读当前激活组的八位组定值。`out_n` 写出实际长度，可空。

```c
int iec_sg_get_octet(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, size_t *out_n);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `dst` | 出 | `uint8_t *` | 调用方缓冲，可空。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |
| `out_n` | 出 | `size_t *` | 实际长度，可空。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_int128"></a>
<details>
<summary><code>iec_sg_get_int128</code> — 读当前激活组的 INT128 定值</summary>

读当前激活组的 INT128 定值。`be` 写出 16 字节大端补码。非 128 位叶子返回 IEC_ERR_TYPE。

```c
int iec_sg_get_int128(const IecModel *model, const char *ref, uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `be` | 出 | `uint8_t[16]` | 写出 16 字节大端补码。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_uint128"></a>
<details>
<summary><code>iec_sg_get_uint128</code> — 读当前激活组的 INT128U 定值</summary>

读当前激活组的 INT128U 定值。`be` 写出 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。

```c
int iec_sg_get_uint128(const IecModel *model, const char *ref, uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `be` | 出 | `uint8_t[16]` | 写出 16 字节无符号大端。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_bitstr"></a>
<details>
<summary><code>iec_sg_get_bitstr</code> — 读当前激活组的位串定值</summary>

读当前激活组的位串定值。`bit_len` 写出 SCL 宽度，可空。非位串叶子返回 IEC_ERR_TYPE。

```c
int iec_sg_get_bitstr(const IecModel *model, const char *ref, uint32_t *bits, int *bit_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `ref` | 入 | `const char *` | 对象引用，形如 domain/LN.DO.DA。 |
| `bits` | 出 | `uint32_t *` | 写出位串。 |
| `bit_len` | 出 | `int *` | 写出位数，可空。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_get_bitstr_bytes"></a>
<details>
<summary><code>iec_sg_get_bitstr_bytes</code> — 读当前激活组的任意长度位串定值</summary>

读当前激活组的任意长度位串定值。`dst` 可空，只问位数。

```c
int iec_sg_get_bitstr_bytes(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, int *bit_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `ref` | 入 | `const char *` | 对象引用。 |
| `dst` | 出 | `uint8_t *` | 调用方缓冲，可空。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |
| `bit_len` | 出 | `int *` | 写出位数，可空。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_active"></a>
<details>
<summary><code>iec_sg_active</code> — 读当前激活定值组号</summary>

读当前激活定值组号。

```c
int iec_sg_active(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |

**返回：** 当前激活组号（从 1 起）。SCL Services 没开 GetCBValues 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_sg_edit"></a>
<details>
<summary><code>iec_sg_edit</code> — 读当前编辑定值组号；0 表示没有编辑组</summary>

读当前编辑定值组号（SGCB.EditSG）。0 表示没有选择编辑组。对应 `iec_sg_select_edit`。

```c
int iec_sg_edit(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。空指针返回 0。 |

**返回：** 当前编辑组号（从 1 起）；0 表示没有编辑组。

</details>

<a id="fn-iec_sg_count"></a>
<details>
<summary><code>iec_sg_count</code> — 读定值组个数 NumOfSG</summary>

读定值组个数（SGCB.NumOfSG）。空模型缺省为 1；装 SCL 后以 SettingControl.numOfSGs 为准，范围 1～255。空指针返回 0。

```c
int iec_sg_count(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。空指针返回 0。 |

**返回：** 定值组个数（从 1 起）；空指针返回 0。

</details>

<a id="fn-iec_sg_last_act"></a>
<details>
<summary><code>iec_sg_last_act</code> — 读最近一次切换激活组的时刻 LActTm</summary>

读最近一次切换激活组的 UTC（SGCB.LActTm）。从未切换过则 8 字节全 0。

```c
int iec_sg_last_act(const IecModel *model, uint8_t utc[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `utc` | 出 | `uint8_t [8]` | 8 字节 UTC。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_reserve"></a>
<details>
<summary><code>iec_sg_reserve</code> — Ed2.1 预留 SGCB，seconds 为秒数，<=0 释放</summary>

Ed2.1 起预留定值组控制块（SGCB.ResvTms）。`seconds` 大于 0 为预留秒数；小于等于 0 释放。秒数换成毫秒不能超过 32 位无符号。更早版本返回 IEC_ERR_STATE。别的客户端预留期间，主站不能选编辑组、确认编辑、切激活组、写 SE 或改 ResvTms。SCL Services 没开定值组时返回 `IEC_ERR_STATE`。

```c
int iec_sg_reserve(IecModel *model, int32_t seconds, uint32_t client_id);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `seconds` | 入 | `int32_t` | 预留秒数；<=0 释放。 |
| `client_id` | 入 | `uint32_t` | 预留的客户端编号；0 记为 1。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sg_resv_tms"></a>
<details>
<summary><code>iec_sg_resv_tms</code> — 读 SGCB.ResvTms 剩余秒</summary>

读定值组控制块预留剩余秒。未预留、已到期或装置没有该属性时返回 0。

```c
int iec_sg_resv_tms(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。空指针返回 0。 |

**返回：** 剩余秒数；未预留或空指针返回 0。

</details>

<a id="fn-iec_sg_resv_owner"></a>
<details>
<summary><code>iec_sg_resv_owner</code> — 读预留 SGCB 的客户端编号；未预留为 0</summary>

读预留定值组控制块的客户端编号。未预留、已到期或装置没有 ResvTms 时返回 0。

```c
int iec_sg_resv_owner(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。空指针返回 0。 |

**返回：** 客户端编号；未预留或空指针返回 0。

</details>

<a id="fn-iec_sgcb_info"></a>
<details>
<summary><code>iec_sgcb_info</code> — 装置侧读定值组控制块当前各属性</summary>

装置程序一次读出 SGCB 的 NumOfSG、ActSG、EditSG、LActTm、ResvTms。字段与 `iec_client_get_sgcb` 相同。CnfEdit 读恒为 0。Ed2.1 以前 ResvTms 为 0。SCL Services 没开 GetCBValues 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_sgcb_info(const IecModel *model, IecSgCbInfo *info);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `info` | 出 | `IecSgCbInfo *` | 写出各属性。 |

**返回：** IEC_OK(0) 成功；空指针 `IEC_ERR_ARG`。

</details>
