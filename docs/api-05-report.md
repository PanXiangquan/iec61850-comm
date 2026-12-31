# 5. 报告（装置侧）

[语言 / Language](../README.md) · **中文** | [English](en/api-05-report.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-5">5. 报告（装置侧）</h3>

装置生成缓冲/非缓冲报告：使能、总召唤、编码、清缓冲。主站收报告、改报告控制块见第 14 组。

<a id="fn-iec_report_count"></a>
<details>
<summary><code>iec_report_count</code> — 模型里报告控制块实例个数</summary>

模型里报告控制块实例个数。

```c
int iec_report_count(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |

**返回：** 报告实例个数。SCL Services 没开 GetDirectory 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_report_id"></a>
<details>
<summary><code>iec_report_id</code> — 第 index 个报告实例的标识字符串</summary>

第 index 个报告实例的标识字符串。SCL 没写 `rptID` 时，缺省为 `domain/LN$BR$name` 或 `domain/LN$RP$name`。

```c
const char *iec_report_id(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |

**返回：** RptID。

</details>

<a id="fn-iec_report_item"></a>
<details>
<summary><code>iec_report_item</code> — 第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name</summary>

第 index 个报告实例写成 MMS 对象名。缓冲为 `LN$BR$name`，非缓冲为 `LN$RP$name`。max 大于 1 时 name 带两位序号。

```c
int iec_report_item(const IecModel *model, int index, char *item, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |
| `item` | 出 | `char *` | 写出 MMS 对象名。 |
| `cap` | 入 | `size_t` | item 缓冲容量。 |

**返回：** IEC_OK(0) 成功；找不到 `IEC_ERR_NOT_FOUND`；参数空或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_report_datset"></a>
<details>
<summary><code>iec_report_datset</code> — 第 index 个报告实例的 DatSet（SCL datSet 名）</summary>

第 index 个报告实例绑定的数据集短名。SCL `datSet` 装入后可由 MMS 写改。未绑定或越界返回 NULL。

```c
const char *iec_report_datset(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |

**返回：** DatSet 名；未绑定、越界或空模型返回 NULL。

</details>

<a id="fn-iec_report_conf_rev"></a>
<details>
<summary><code>iec_report_conf_rev</code> — 第 index 个报告实例的 ConfRev</summary>

第 index 个报告实例的配置版本 ConfRev。SCL `confRev` 缺省为 1；改绑数据集后装置侧会递增。

```c
uint32_t iec_report_conf_rev(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |

**返回：** ConfRev；空模型或越界返回 0。SCL Services 没开 GetCBValues 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_report_buffered"></a>
<details>
<summary><code>iec_report_buffered</code> — 该实例是否缓冲报告（缓冲为 1，非缓冲为 0）</summary>

该实例是否缓冲报告（缓冲为 1，非缓冲为 0）。

```c
int iec_report_buffered(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |

**返回：** 非 0 表示 BRCB。SCL Services 没开 GetCBValues 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_report_enable"></a>
<details>
<summary><code>iec_report_enable</code> — 使能或禁止该报告实例，并记下 client_id</summary>

使能或禁止该报告实例，并记下 client_id。没有 DatSet 时不能使能。URCB 停用后放开预留。BRCB 停用后若 ResvTms 或组态独占仍有效，预留保留。主站读写报告控制块时，到期的 ResvTms 会放开。MMS 关联断开后该客户端使能的报告会停用。

```c
int iec_report_enable(IecModel *model, int index, int enabled, uint32_t client_id);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `client_id` | 入 | `uint32_t` | 区分选择对象或使能报告的客户端编号，由调用方自定。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_report_enabled"></a>
<details>
<summary><code>iec_report_enabled</code> — 第 index 个报告实例是否已使能</summary>

第 index 个报告实例当前 RptEna。SCL 装入后缺省为 0，须 `iec_report_enable` 或主站写使能。

```c
int iec_report_enabled(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |

**返回：** 已使能为 1，未使能为 0；空模型或越界返回 0。SCL Services 没开 GetCBValues 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_report_clients"></a>
<details>
<summary><code>iec_report_clients</code> — 读该报告实例的 ClientLN</summary>

每行 `iedName/ldInst/LN`。没写 ClientLN 则空串。缓冲不够失败。

```c
int iec_report_clients(const IecModel *model, int index, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |
| `buf` | 出 | `char *` | 多行文本。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** 成功 0；参数错或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_report_client_count"></a>
<details>
<summary><code>iec_report_client_count</code> — ClientLN 个数</summary>

没有预配置客户端时为 0。

```c
int iec_report_client_count(const IecModel *model, int index);
```

**返回：** 个数；空模型或越界返回 0。

</details>

<a id="fn-iec_report_client_at"></a>
<details>
<summary><code>iec_report_client_at</code> — 第 i 个 ClientLN</summary>

写成 `ied/ld/ln`。缓冲不够失败，不截断。

```c
int iec_report_client_at(const IecModel *model, int index, int i, char *buf, size_t cap);
```

**返回：** 成功 0；越界或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_report_info"></a>
<details>
<summary><code>iec_report_info</code> — 装置侧读第 index 个报告实例当前各属性</summary>

一次读出报告实例的 RptID、DatSet、RptEna、ConfRev、BufTm、IntgPd、OptFlds、TrgOps、SqNum、Resv/ResvTms、Owner、EntryID、TimeOfEntry。字段与 `iec_client_get_rcb` 相同。DatSet 写成 MMS 形式 `domain/LN$数据集名`。Ed1 没有 ResvTms 和 Owner。SCL Services 没开 GetCBValues 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_report_info(const IecModel *model, int index, IecRcbInfo *info);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |
| `info` | 出 | `IecRcbInfo *` | 写出各属性。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_report_set_optflds"></a>
<details>
<summary><code>iec_report_set_optflds</code> — 装置侧写报告可选字段；已使能时失败</summary>

写 OptFlds。bits 为 10 位 `IEC_RPT_*`。bit0 和更高位失败。Ed1 去掉 confRev 和分段；Ed2 去掉分段。改了 ConfRev 加一。报告已使能，或 ReportSettings optFields 为 Fix，返回 `IEC_ERR_STATE`。

```c
int iec_report_set_optflds(IecModel *model, int index, uint32_t bits);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |
| `bits` | 入 | `uint32_t` | OptFlds，见 `IEC_RPT_*`。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；已使能 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_report_set_trgops"></a>
<details>
<summary><code>iec_report_set_trgops</code> — 装置侧写报告触发条件；已使能时失败</summary>

写 TrgOps。bits 按 8-1 位串：数据变化 `0x02`、品质变化 `0x04`、数据更新 `0x08`、完整性 `0x10`、总召唤 `0x20`。改了 ConfRev 加一。

```c
int iec_report_set_trgops(IecModel *model, int index, uint32_t bits);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |
| `bits` | 入 | `uint32_t` | 8-1 TrgOps。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；已使能 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_report_set_buftm"></a>
<details>
<summary><code>iec_report_set_buftm</code> — 装置侧写报告缓冲等待时间；已使能时失败</summary>

写 BufTm，毫秒。窗口内的变化并进同一条报告。

```c
int iec_report_set_buftm(IecModel *model, int index, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |
| `ms` | 入 | `uint32_t` | 缓冲等待时间，毫秒。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；已使能 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_report_set_intgpd"></a>
<details>
<summary><code>iec_report_set_intgpd</code> — 装置侧写报告完整性周期；已使能时失败</summary>

写 IntgPd，毫秒。0 表示不按周期发全数据报告。

```c
int iec_report_set_intgpd(IecModel *model, int index, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |
| `ms` | 入 | `uint32_t` | 完整性周期，毫秒。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；已使能 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_report_set_rptid"></a>
<details>
<summary><code>iec_report_set_rptid</code> — 装置侧写报告标识；已使能时失败。最长 129，且只能 ISO 646。</summary>

写 RptID。空串或超过 129 字节失败。只能 ISO 646。不能与其它报告实例相同。改了 ConfRev 加一。SCL Services 没开报告时返回 `IEC_ERR_STATE`。

```c
int iec_report_set_rptid(IecModel *model, int index, const char *rptid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |
| `rptid` | 入 | `const char *` | 报告标识。 |

**返回：** IEC_OK(0) 成功；空指针、空串或越界 `IEC_ERR_ARG`；已使能 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_report_set_datset"></a>
<details>
<summary><code>iec_report_set_datset</code> — 装置侧改报告数据集；已使能时失败</summary>

改 DatSet。`datset` 可为 SCL 短名或 MMS 引用；空指针或空串解绑。换了数据集 ConfRev 加一。

```c
int iec_report_set_datset(IecModel *model, int index, const char *datset);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |
| `datset` | 入 | `const char *` | 数据集名。空串解绑。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；找不到数据集 `IEC_ERR_NOT_FOUND`；已使能 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_report_reserve"></a>
<details>
<summary><code>iec_report_reserve</code> — 装置侧预留报告实例</summary>

URCB 写 Resv：`resv_tms` 非 0 预留，0 释放。BRCB 从 Ed2 起写 ResvTms 剩余秒，0 释放，释放后 Owner 清空。Ed1 缓冲报告没有 ResvTms。组态独占时不能改。报告已使能且要释放时失败。

```c
int iec_report_reserve(IecModel *model, int index, int32_t resv_tms, uint32_t client_id);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |
| `resv_tms` | 入 | `int32_t` | URCB：0/1；BRCB：剩余秒。 |
| `client_id` | 入 | `uint32_t` | 预留者编号。0 时按 1 记下。 |

**返回：** IEC_OK(0) 成功；空指针、越界或秒数换成毫秒会溢出 `IEC_ERR_ARG`；Ed1 缓冲报告、独占或使能中释放 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_report_reserved"></a>
<details>
<summary><code>iec_report_reserved</code> — 读报告预留</summary>

URCB 写出 0 或 1。BRCB 写出剩余秒，独占为 -1。Ed1 缓冲报告写出 0。到期且未使能时按未预留写出。

```c
int iec_report_reserved(const IecModel *model, int index, int32_t *resv_tms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 报告实例下标，从 0 起。 |
| `resv_tms` | 出 | `int32_t *` | 预留状态。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_report_set_segment_max"></a>
<details>
<summary><code>iec_report_set_segment_max</code> — 设置一条分段报告的内容上限字节数，0 用缺省 900</summary>

设置一条分段报告的内容上限字节数，0 用缺省 900。

```c
int iec_report_set_segment_max(IecModel *model, int index, int max_bytes);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |
| `max_bytes` | 入 | `int` | 一条分段报告内容上限。0 表示缺省 900。单个成员超上限仍整段发出。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_report_gi"></a>
<details>
<summary><code>iec_report_gi</code> — 对该报告实例发总召唤</summary>

对该报告实例发总召唤。报告没使能，或 TrgOps 没开 GI 时，返回 `IEC_ERR_STATE`，不入队。SCL Services 没开报告时同样失败。MMS 写 GI 必须是布尔；写 false 不发总召唤。写 PurgeBuf 同样必须是布尔，写 false 不清缓冲。RptEna 为真时写 PurgeBuf 或 EntryID 失败。

```c
int iec_report_gi(IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_report_buffered_count"></a>
<details>
<summary><code>iec_report_buffered_count</code> — 该实例缓冲里尚未取出的报告条数</summary>

该实例缓冲里尚未取出的报告条数。

```c
int iec_report_buffered_count(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |

**返回：** 缓冲条数。

</details>

<a id="fn-iec_report_buf_cap"></a>
<details>
<summary><code>iec_report_buf_cap</code> — 该实例缓冲槽数</summary>

BRCB 为 1024；URCB 为 1。越界返回 0。

```c
int iec_report_buf_cap(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |

**返回：** 缓冲槽数。SCL Services 没开 GetCBValues 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_report_tick"></a>
<details>
<summary><code>iec_report_tick</code> — 关掉报告缓冲等待窗口，并按完整性周期发出全数据报告</summary>

关掉报告缓冲等待窗口，并按完整性周期发出全数据报告。

```c
void iec_report_tick(IecModel *model, uint32_t now_ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `now_ms` | 入 | `uint32_t` | 单调毫秒，用 iec_mono_ms()。用于超时、BufTm、GOOSE 重传。 |

**返回：** 无。

</details>

<a id="fn-iec_report_encode"></a>
<details>
<summary><code>iec_report_encode</code> — 取出一条报告编码到调用方缓冲区</summary>

取出一条报告编码到调用方缓冲区。OptFlds 带 dataRef 时，各成员引用写成 domain/LN$FC$数据名。

```c
int iec_report_encode(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_report_encode_mms"></a>
<details>
<summary><code>iec_report_encode_mms</code> — 取出一条报告并套进 MMS 信息报告（变量表名 RPT）</summary>

取出一条报告并套进 MMS 信息报告（变量表名 RPT）。

```c
int iec_report_encode_mms(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_report_head_entry"></a>
<details>
<summary><code>iec_report_head_entry</code> — 把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告</summary>

把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告。

```c
int iec_report_head_entry(const IecModel *model, int index, uint8_t id[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |
| `id` | 入/出 | `uint8_t [8]` | 报告 EntryID，8 字节。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_report_sync"></a>
<details>
<summary><code>iec_report_sync</code> — 丢掉条目标识不大于 id 的已缓存报告</summary>

丢掉条目标识不大于 id 的已缓存报告。MMS 写 EntryID 时报告必须已停用。

```c
int iec_report_sync(IecModel *model, int index, const uint8_t id[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |
| `id` | 入/出 | `const uint8_t [8]` | 报告 EntryID，8 字节。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_report_purge"></a>
<details>
<summary><code>iec_report_purge</code> — 清空这个报告实例的缓冲</summary>

清空这个报告实例的缓冲。MMS 写 PurgeBuf 时报告必须已停用。

```c
int iec_report_purge(IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_report_inclusion"></a>
<details>
<summary><code>iec_report_inclusion</code> — 解开报告全部包含位；成员超过 32 时用</summary>

解开报告包含位。`bit0` 对应数据集第 0 个成员。`IecRptPdu.inclusion` 只保留前 32 位。

```c
int iec_report_inclusion(const uint8_t *pdu, size_t len, uint8_t *bits, size_t cap, int *nbits);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `pdu` | 入 | `const uint8_t *` | 报告报文。 |
| `len` | 入 | `size_t` | 报文字节数。 |
| `bits` | 出 | `uint8_t *` | 包含位，可空则只计位数。 |
| `cap` | 入 | `size_t` | bits 字节容量。 |
| `nbits` | 出 | `int *` | 包含位位数，可空。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_report_reason"></a>
<details>
<summary><code>iec_report_reason</code> — 解开报告全部成员触发原因；成员超过 64 时用</summary>

各成员 ReasonCode，值为 `IEC_TRG_*`。没有 Reason 可选字段时全 0。`IecRptPdu.reason` 只保留前 64 个成员。

```c
int iec_report_reason(const uint8_t *pdu, size_t len, uint8_t *reason, size_t cap, int *nmem);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `pdu` | 入 | `const uint8_t *` | 报告报文。 |
| `len` | 入 | `size_t` | 报文字节数。 |
| `reason` | 出 | `uint8_t *` | 每成员 1 字节，可空则只计成员数。 |
| `cap` | 入 | `size_t` | reason 容量。 |
| `nmem` | 出 | `int *` | 数据集成员数，可空。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_report_reasm"></a>
<details>
<summary><code>iec_report_reasm</code> — 把分段报告拼进调用方缓冲</summary>

把一段报告拼进调用方缓冲。第一段前把 `acc` 清零。后续段 RptID 必须相同，SubSeqNum 必须加一。`more_seg` 为 0 时整条报告收齐。`iec_report_parse` 仍一次只解一段。

```c
int iec_report_reasm(IecRptPdu *acc, uint8_t *data, size_t cap, size_t *data_len, const uint8_t *pdu, size_t len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `acc` | 入出 | `IecRptPdu *` | 累计报告头。第一段前清零。 |
| `data` | 出 | `uint8_t *` | 成员数据累计缓冲。 |
| `cap` | 入 | `size_t` | data 容量。 |
| `data_len` | 入出 | `size_t *` | 已累计字节数。第一段前为 0。 |
| `pdu` | 入 | `const uint8_t *` | 本段报告报文。 |
| `len` | 入 | `size_t` | 本段字节数。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>
