# 7. 进程内日志与文件

[语言 / Language](../README.md) · **中文** | [English](en/api-07-log-file.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-7">7. 进程内日志与文件</h3>

给本进程模型挂文件内容和日志条目，供 MMS 文件服务和日志查询使用。主站拉文件、读日志见第 13、15 组。一份 Journal 最多 4096 条；满了丢掉最旧一条。

<a id="fn-iec_lcb_count"></a>
<details>
<summary><code>iec_lcb_count</code> — 模型里日志控制块个数</summary>

模型里日志控制块个数。空模型返回 0。

```c
int iec_lcb_count(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** LCB 个数；空模型返回 0。

</details>

<a id="fn-iec_lcb_id"></a>
<details>
<summary><code>iec_lcb_id</code> — 第 index 个 LCB 的 LogRef（SCL logName）</summary>

第 index 个 LCB 的 LogRef。SCL `logName` 装入后可由 MMS 写改。

```c
const char *iec_lcb_id(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |

**返回：** LogRef；越界或空模型返回 NULL。

</details>

<a id="fn-iec_lcb_item"></a>
<details>
<summary><code>iec_lcb_item</code> — 第 index 个 LCB 的 MMS 名 LN$LG$name</summary>

第 index 个 LCB 写成 MMS 对象名 `LN$LG$name`。

```c
int iec_lcb_item(const IecModel *model, int index, char *item, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |
| `item` | 出 | `char *` | 写出 MMS 对象名。 |
| `cap` | 入 | `size_t` | item 缓冲容量。 |

**返回：** IEC_OK(0) 成功；找不到 `IEC_ERR_NOT_FOUND`；参数空或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_lcb_datset"></a>
<details>
<summary><code>iec_lcb_datset</code> — 第 index 个 LCB 的 DatSet（SCL datSet 名）</summary>

第 index 个 LCB 绑定的数据集短名。未绑定或越界返回 NULL。

```c
const char *iec_lcb_datset(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |

**返回：** DatSet 名；未绑定、越界或空模型返回 NULL。

</details>

<a id="fn-iec_lcb_enabled"></a>
<details>
<summary><code>iec_lcb_enabled</code> — 第 index 个 LCB 是否记日志</summary>

第 index 个 LCB 当前 LogEna。SCL `logEna` 缺省为真；没有 DatSet 或 LogRef 时为 0。

```c
int iec_lcb_enabled(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |

**返回：** 记日志为 1，停止为 0；空模型或越界返回 0。SCL Services 没开 GetCBValues 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_lcb_enable"></a>
<details>
<summary><code>iec_lcb_enable</code> — 装置侧打开或关闭日志记录</summary>

装置程序自己开/关日志记录。`enabled` 非 0 记日志。没有 DatSet 或 LogRef 时不能打开。SCL Services 没开日志，或 LogSettings `logEna=Fix` 时返回 `IEC_ERR_STATE`。主站远程开/关请用 `iec_client_cb_enable`。

```c
int iec_lcb_enable(IecModel *model, int index, int enabled);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |
| `enabled` | 入 | `int` | 非 0 记日志，0 停止。 |

**返回：** IEC_OK(0) 成功；参数空或越界 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_lcb_info"></a>
<details>
<summary><code>iec_lcb_info</code> — 装置侧读第 index 个 LCB 当前各属性</summary>

一次读出 DatSet、LogRef、LogEna、TrgOps、IntgPd、BufTm、OldEntr、NewEntr、OldEntrTm、NewEntrTm、OptFlds。字段与 `iec_client_get_lcb` 相同。DatSet 写成 `domain/LN$名`，LogRef 写成 `domain/日志名`。TrgOps 按 8-1 位串（数据变化从 bit1 起）。SCL Services 没开 GetCBValues 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_lcb_info(const IecModel *model, int index, IecLcbInfo *info);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |
| `info` | 出 | `IecLcbInfo *` | 写出各属性。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_lcb_set_trgops"></a>
<details>
<summary><code>iec_lcb_set_trgops</code> — 装置侧写日志触发条件；正在记日志时失败</summary>

写 TrgOps。bits 按 8-1 位串，与 `iec_lcb_info` 相同。正在记日志，或 LogSettings trgOps 为 Fix，返回 `IEC_ERR_STATE`。

```c
int iec_lcb_set_trgops(IecModel *model, int index, uint32_t bits);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |
| `bits` | 入 | `uint32_t` | 8-1 TrgOps。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；正在记日志 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_lcb_set_intgpd"></a>
<details>
<summary><code>iec_lcb_set_intgpd</code> — 装置侧写日志完整性周期；正在记日志时失败</summary>

写 IntgPd，毫秒。0 表示不按周期记日志。只有 TrgOps 开了 period 时，到点才写入完整性条目。

```c
int iec_lcb_set_intgpd(IecModel *model, int index, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |
| `ms` | 入 | `uint32_t` | 完整性周期，毫秒。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；正在记日志 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_lcb_set_buftm"></a>
<details>
<summary><code>iec_lcb_set_buftm</code> — 装置侧写日志缓冲等待时间；正在记日志时失败</summary>

写 BufTm，毫秒。大于 0 时窗口内的变化并成一条，到点由 tick 写出。

```c
int iec_lcb_set_buftm(IecModel *model, int index, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |
| `ms` | 入 | `uint32_t` | 缓冲等待时间，毫秒。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；正在记日志 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_lcb_set_datset"></a>
<details>
<summary><code>iec_lcb_set_datset</code> — 装置侧改日志数据集；正在记日志时失败</summary>

改 DatSet。空串解绑。日志没有 ConfRev。SCL Services 没开日志时返回 `IEC_ERR_STATE`。

```c
int iec_lcb_set_datset(IecModel *model, int index, const char *datset);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |
| `datset` | 入 | `const char *` | 数据集名。空串解绑。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；找不到数据集 `IEC_ERR_NOT_FOUND`；正在记日志 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_lcb_set_logref"></a>
<details>
<summary><code>iec_lcb_set_logref</code> — 装置侧写日志引用；正在记日志时失败</summary>

写 LogRef。空串失败。

```c
int iec_lcb_set_logref(IecModel *model, int index, const char *logref);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |
| `logref` | 入 | `const char *` | 日志引用。 |

**返回：** IEC_OK(0) 成功；空指针、空串或越界 `IEC_ERR_ARG`；正在记日志 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_lcb_set_optflds"></a>
<details>
<summary><code>iec_lcb_set_optflds</code> — 装置侧写日志可选字段；正在记日志时失败</summary>

写 OptFlds，8 位。正在记日志返回 `IEC_ERR_STATE`。

```c
int iec_lcb_set_optflds(IecModel *model, int index, uint32_t bits);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | LCB 下标，从 0 起。 |
| `bits` | 入 | `uint32_t` | 日志条目可选字段。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；正在记日志 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_log_write"></a>
<details>
<summary><code>iec_log_write</code> — 向指定进程内日志追加一条文本</summary>

向指定进程内日志追加一条文本。条目时间是写入时的 Unix 秒。`text` 不能空，且只能 ISO 646 可打印。一份 Journal 最多 4096 条；再写会丢掉最旧一条，已写出的 EntryID 不变。模型里 Journal 最多 256 份。

```c
int iec_log_write(IecModel *model, const char *name, const char *text);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `name` | 入 | `const char *` | 日志名或进程内文件名。 |
| `text` | 入 | `const char *` | Journal annotation，不能空，只能 ISO 646 可打印。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_log_count"></a>
<details>
<summary><code>iec_log_count</code> — 读指定进程内日志当前条数</summary>

读指定进程内日志当前条数。

```c
int iec_log_count(const IecModel *model, const char *name);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `name` | 入 | `const char *` | 日志名或进程内文件名。 |

**返回：** 该日志当前条数。

</details>

<a id="fn-iec_log_status"></a>
<details>
<summary><code>iec_log_status</code> — 装置侧 Journal 状态</summary>

`entries` 写出条目数。SCL 的 LogControl 装入后对应日志已存在，条数可以为 0。找不到日志返回 `IEC_ERR_NOT_FOUND`。

```c
int iec_log_status(const IecModel *model, const char *name, uint32_t *entries);
```

</details>

<a id="fn-iec_file_add"></a>
<details>
<summary><code>iec_file_add</code> — 向模型加入一份进程内文件副本</summary>

向模型加入一份进程内文件副本。`name` 不能空，且只能是 ISO 646 可打印字符。同名覆盖。最多 256 份，单份最多 64MiB。SCL Services 没开 FileHandling 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_file_add(IecModel *model, const char *name, const void *data, size_t len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `name` | 入 | `const char *` | 进程内文件名。不能空，且只能是 ISO 646 可打印字符。 |
| `data` | 入/出 | `const void *` | 文件内容或八位组。 |
| `len` | 入 | `size_t` | 字节长度。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_file_get"></a>
<details>
<summary><code>iec_file_get</code> — 按文件名取出进程内文件内容和长度</summary>

按文件名取出进程内文件内容和长度。

```c
int iec_file_get(const IecModel *model, const char *name, const uint8_t **data, size_t *len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `name` | 入 | `const char *` | 日志名或进程内文件名。 |
| `data` | 入/出 | `const uint8_t **` | 文件内容或八位组。 |
| `len` | 入 | `size_t *` | 字节长度。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_file_delete"></a>
<details>
<summary><code>iec_file_delete</code> — 删除模型里的进程内文件</summary>

删除模型里的进程内文件。

```c
int iec_file_delete(IecModel *model, const char *name);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `name` | 入 | `const char *` | 日志名或进程内文件名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_file_rename"></a>
<details>
<summary><code>iec_file_rename</code> — 给进程内文件改名（from 旧名，to 新名）</summary>

给进程内文件改名（from 旧名，to 新名）。

```c
int iec_file_rename(IecModel *model, const char *from, const char *to);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `from` | 入 | `const char *` | 改名前的名字。 |
| `to` | 入 | `const char *` | 改名后的名字。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_log_read"></a>
<details>
<summary><code>iec_log_read</code> — 装置侧读全部日志注解</summary>

把该日志各条文本写成多行，每行一条，行尾换行。

```c
int iec_log_read(const IecModel *model, const char *name, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `name` | 入 | `const char *` | 日志名。 |
| `buf` | 出 | `char *` | 多行文本缓冲。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`；找不到 `IEC_ERR_NOT_FOUND`。

</details>

<a id="fn-iec_log_vars"></a>
<details>
<summary><code>iec_log_vars</code> — 装置侧读日志条目的 Journal 变量 MMS Data</summary>

把各条日志里 Journal-Variable 的 MMS Data 依次拼进 `dst`。`iec_log_write` 写下的纯文本条目没有变量，长度为 0。LCB 因数据集变化记下的条目带成员值。Journal-Variable 名写成 domain/LN$FC$数据名。

```c
int iec_log_vars(const IecModel *model, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `name` | 入 | `const char *` | 日志名。 |
| `dst` | 出 | `uint8_t *` | MMS Data 缓冲。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |
| `out_len` | 出 | `size_t *` | 实际长度，可空。 |

**返回：** `IEC_OK` 成功；缓冲不够 `IEC_ERR_ARG`；找不到 `IEC_ERR_NOT_FOUND`。

</details>

<a id="fn-iec_log_after"></a>
<details>
<summary><code>iec_log_after</code> — 装置侧 QueryLogAfter</summary>

只取 EntryID 之后的条目。`entry` 只能是 4 或 8 字节；`n` 为 0 时等同全部。本库 Journal 的 EntryID 是 8 字节，序号在最后 4 字节，从 0 起。日志满 4096 条丢掉旧条后，剩下条目的 EntryID 不变。SCL Services 没开日志时返回 `IEC_ERR_STATE`。

```c
int iec_log_after(const IecModel *model, const char *name, const uint8_t *entry, size_t n, char *buf,
                  size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `name` | 入 | `const char *` | 日志名。 |
| `entry` | 入 | `const uint8_t *` | EntryID，`n` 为 0 时可空。 |
| `n` | 入 | `size_t` | EntryID 长度。 |
| `buf` | 出 | `char *` | 多行文本缓冲。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`；找不到 `IEC_ERR_NOT_FOUND`。

</details>

<a id="fn-iec_log_by_time"></a>
<details>
<summary><code>iec_log_by_time</code> — 装置侧 QueryLogByTime</summary>

只取时间落在 `[start_ms, stop_ms]` 的条目。起止是 Unix 秒；线上编成 6 字节 BinaryTime（当天毫秒 + 自 1984 起的天数）。MMS 请求若带时间范围，起止必须成对出现且各为 6 字节，否则解析失败。

```c
int iec_log_by_time(const IecModel *model, const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf,
                    size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `name` | 入 | `const char *` | 日志名。 |
| `start_ms` | 入 | `uint32_t` | 起始时间。 |
| `stop_ms` | 入 | `uint32_t` | 结束时间。 |
| `buf` | 出 | `char *` | 多行文本缓冲。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`；找不到 `IEC_ERR_NOT_FOUND`。

</details>

<a id="fn-iec_log_clear"></a>
<details>
<summary><code>iec_log_clear</code> — 装置侧 initializeJournal</summary>

清空该日志条目，日志名仍保留。对应 LCB 的 OldEntr/NewEntr 一并清零。MMS initializeJournal 走同一套清空。

```c
int iec_log_clear(IecModel *model, const char *name);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `name` | 入 | `const char *` | 日志名。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`；找不到 `IEC_ERR_NOT_FOUND`。

</details>

<a id="fn-iec_log_names"></a>
<details>
<summary><code>iec_log_names</code> — 进程内日志名，每行一个</summary>

列出模型里已有的进程内日志名。同一日志名只出现在一个逻辑设备时仍用 SCL `logName`；不同逻辑设备重名时写成 `域名/日志名`。读写重名日志必须带域名。

```c
int iec_log_names(const IecModel *model, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `buf` | 出 | `char *` | 多行名字缓冲。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`。SCL Services 没开 GetDirectory 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

</details>

<a id="fn-iec_file_count"></a>
<details>
<summary><code>iec_file_count</code> — 进程内文件个数</summary>

进程内文件副本个数。空模型返回 0。

```c
int iec_file_count(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 文件个数；空模型返回 0。

</details>

<a id="fn-iec_file_name"></a>
<details>
<summary><code>iec_file_name</code> — 第 index 个进程内文件名</summary>

第 `index` 个进程内文件名，从 0 起。

```c
int iec_file_name(const IecModel *model, int index, char *name, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 文件下标，从 0 起。 |
| `name` | 出 | `char *` | 名字缓冲。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`；越界 `IEC_ERR_NOT_FOUND`。

</details>

<a id="fn-iec_file_dir"></a>
<details>
<summary><code>iec_file_dir</code> — 进程内文件目录，每行一个文件名</summary>

列出进程内全部文件名，每行一个。

```c
int iec_file_dir(const IecModel *model, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `buf` | 出 | `char *` | 多行名字缓冲。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_file_attr"></a>
<details>
<summary><code>iec_file_attr</code> — 读文件长度和 lastModified</summary>

读文件长度和 lastModified（Unix 秒）。`size`、`mtime` 可空。

```c
int iec_file_attr(const IecModel *model, const char *name, uint32_t *size, uint32_t *mtime);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `name` | 入 | `const char *` | 文件名。 |
| `size` | 出 | `uint32_t *` | 字节数，可空。 |
| `mtime` | 出 | `uint32_t *` | lastModified，可空。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`；找不到 `IEC_ERR_NOT_FOUND`。

</details>

<a id="fn-iec_file_obtain"></a>
<details>
<summary><code>iec_file_obtain</code> — 装置侧 ObtainFile；源必须已在本进程</summary>

把本进程已有的 `source` 复制为 `dest`。`dest` 已存在返回 `IEC_ERR_STATE`。源不在本进程返回 `IEC_ERR_NOT_FOUND`；线上 ObtainFile 由服务端向客户端 FileOpen 拉取。拉取时 FileOpen 应答必须带 frsmID 和 sizeOfFile，FileClose 应答应为空。对端文件确认解不开时，原 ObtainFile 回文件语法错并结束这次拉取。只有发起拉取的连接可以回确认。

```c
int iec_file_obtain(IecModel *model, const char *source, const char *dest);
```

</details>

<a id="fn-iec_model_set_file_chunk"></a>
<details>
<summary><code>iec_model_set_file_chunk</code> — 设置 FileRead 一块上限；0 恢复 4096</summary>

设置本模型 FileRead 一块的上限。`n` 为 0 恢复缺省 4096。超过 65000 返回 `IEC_ERR_ARG`。未调用时仍是 4096，已有调用方小缓冲约定不变。调用方缓冲小于对端一块时，客户端把余量留到下次 FileRead。

```c
int iec_model_set_file_chunk(IecModel *model, size_t n);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `n` | 入 | `size_t` | 块长字节。0 恢复 4096。 |

**返回：** `IEC_OK` 成功；参数错 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_model_file_chunk"></a>
<details>
<summary><code>iec_model_file_chunk</code> — 当前 FileRead 块长</summary>

当前 FileRead 块长。空模型返回 4096。

```c
size_t iec_model_file_chunk(const IecModel *model);
```

</details>

<a id="fn-iec_model_set_obtain_queue"></a>
<details>
<summary><code>iec_model_set_obtain_queue</code> — ObtainFile 忙时是否排队</summary>

`on` 非 0 时，ObtainFile 忙则排队，同一时刻仍只拉一份。缺省 0，忙时仍回 `IEC_MMS_FILE_DENIED`。最多再排 8 条。

```c
int iec_model_set_obtain_queue(IecModel *model, int on);
```

</details>

<a id="fn-iec_model_obtain_queue"></a>
<details>
<summary><code>iec_model_obtain_queue</code> — ObtainFile 排队是否打开</summary>

ObtainFile 排队是否打开。空模型返回 0。

```c
int iec_model_obtain_queue(const IecModel *model);
```

</details>
