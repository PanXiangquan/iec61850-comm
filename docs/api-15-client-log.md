# 15. 客户端·日志与引用

[语言 / Language](../README.md) · **中文** | [English](en/api-15-client-log.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-15">15. 客户端·日志与引用</h3>

主站读/清日志，以及按序号取报告、GOOSE、采样值所挂数据集的成员名。

<a id="fn-iec_client_log_read"></a>
<details>
<summary><code>iec_client_log_read</code> — 读指定日志的全部条目到 buf</summary>

读指定日志的全部条目到 buf。注解可以是空串或 1 个字符；Journal 变量里的 MMS 数据不当注解。变量名不能空，且须为 ISO 646。JournalEntry 必须带 occurrenceTime，以及 data 或 annotation。翻页用 JournalEntry 第一条 0x80 当 EntryID，不用 occurrenceTime。应答服务体只能带条目表和 moreFollows。条目表里只能是 JournalEntry SEQUENCE。data 形式必须带 listOfVariables，每条变量名后面只能有一条 MMS Data。

```c
int iec_client_log_read(IecClient *client, const char *journal, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `journal` | 入 | `const char *` | 日志名。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_log_vars"></a>
<details>
<summary><code>iec_client_log_vars</code> — 读日志条目的 Journal 变量 MMS Data</summary>

QueryLog 后取出各条 `listOfVariables` 里的 MMS Data，依次拼进 `dst`。JournalEntry 必须带 occurrenceTime，以及 data 或 annotation。会跟 moreFollows 翻页。翻页用 JournalEntry 第一条 0x80 当 EntryID。应答服务体只能带条目表和 moreFollows。条目表里只能是 JournalEntry SEQUENCE。每条 Journal-Variable 名字后面只能有一条 Data，且必须是 MMS Data 标签。LCB 记下的变量名写成 domain/LN$FC$数据名。一页最多 64 条，编码长度接近协商 PDU 时也会提前翻页。没有变量时长度为 0。

```c
int iec_client_log_vars(IecClient *client, const char *journal, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `journal` | 入 | `const char *` | 日志名。 |
| `dst` | 出 | `uint8_t *` | MMS Data 缓冲。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |
| `out_len` | 出 | `size_t *` | 实际长度，可空。 |

**返回：** IEC_OK(0) 成功；缓冲不够 IEC_ERR_ARG。

</details>

<a id="fn-iec_client_log_after"></a>
<details>
<summary><code>iec_client_log_after</code> — 只读指定条目标识之后的日志条目</summary>

只读指定条目标识之后的日志条目。`entry` 只能是 4 或 8 字节；`n` 为 0 时读全部。翻页用 JournalEntry 第一条 0x80，不用 occurrenceTime。条目表里只能是 JournalEntry SEQUENCE。data 形式必须带 listOfVariables，每条变量名后面只能有一条 MMS Data。

```c
int iec_client_log_after(IecClient *client, const char *journal, const uint8_t *entry, size_t n, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `journal` | 入 | `const char *` | 日志名。 |
| `entry` | 入 | `const uint8_t *` | QueryLogAfter 的 EntryID。本库 8 字节，也接受 4 字节。 |
| `n` | 入 | `size_t` | 长度或个数，见该函数。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_log_by_time"></a>
<details>
<summary><code>iec_client_log_by_time</code> — 按起止时间读日志条目</summary>

按起止时间读日志条目。起止是 Unix 秒，线上编成 BinaryTime，与装置侧 `iec_log_by_time` 同一套。请求里一旦带时间范围，`rangeStart`/`rangeStop` 必须是成对的 6 字节 BinaryTime，缺一边或长度不对则解析失败。翻页用 JournalEntry 的 EntryID。data 形式必须带 listOfVariables，每条变量名后面只能有一条 MMS Data。

```c
int iec_client_log_by_time(IecClient *client, const char *journal, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `journal` | 入 | `const char *` | 日志名。 |
| `start_ms` | 入 | `uint32_t` | QueryLogByTime 起始 Unix 秒。 |
| `stop_ms` | 入 | `uint32_t` | QueryLogByTime 结束 Unix 秒。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_log_clear"></a>
<details>
<summary><code>iec_client_log_clear</code> — 清空指定日志</summary>

清空指定日志。应答必须带且只能带一个删除条数。应答服务体只能带这个条数。

```c
int iec_client_log_clear(IecClient *client, const char *journal);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `journal` | 入 | `const char *` | 日志名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_log_status"></a>
<details>
<summary><code>iec_client_log_status</code> — 读当前日志条数</summary>

读当前日志条数。应答必须带且只能带一个 currentEntries 和一次 1 字节 mmsDeletable。条数和 mmsDeletable 从确认 PDU 和高位服务标签里往里取。应答服务体只能带这两项。服务号用 68；旧装置回 66 也收下。

```c
int iec_client_log_status(IecClient *client, const char *journal, uint32_t *entries);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `journal` | 入 | `const char *` | 日志名。 |
| `entries` | 出 | `uint32_t *` | 当前日志条数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_log_names"></a>
<details>
<summary><code>iec_client_log_names</code> — 列出服务器里的日志名</summary>

列出服务器里的日志名。

```c
int iec_client_log_names(IecClient *client, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_all"></a>
<details>
<summary><code>iec_client_read_all</code> — 读该逻辑节点下各数据对象当前值（不含控制块）</summary>

读该逻辑节点下各数据对象当前值（不含控制块）。每个数据对象一条 AccessResult；成功结果必须是 MMS Data 标签。

```c
int iec_client_read_all(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `ln` | 入 | `const char *` | 逻辑节点名，如 LLN0、GGIO1。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_ds_ref"></a>
<details>
<summary><code>iec_client_ds_ref</code> — 读控制块所挂数据集的第 index 个成员名</summary>

读控制块所挂数据集的第 index 个成员名。缓冲装不下返回 IEC_ERR_ARG，不截断。

```c
int iec_client_ds_ref(IecClient *client, const char *domain, const char *cb, int index, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `cb` | 入 | `const char *` | 控制块 MMS 名（GoCB / MSVCB / LCB 等）。 |
| `index` | 入 | `int` | DatSet 成员下标，从 0 起。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_ds_element"></a>
<details>
<summary><code>iec_client_ds_element</code> — 查某成员在数据集里的序号，从 0 起</summary>

查某成员在数据集里的序号，从 0 起。

```c
int iec_client_ds_element(IecClient *client, const char *domain, const char *cb, const char *member, int *index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `cb` | 入 | `const char *` | 控制块 MMS 名（GoCB / MSVCB / LCB 等）。 |
| `member` | 入 | `const char *` | 数据集成员的 MMS 名。 |
| `index` | 出 | `int *` | 写出成员在 DatSet 中的序号，从 0 起。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_goose_ref"></a>
<details>
<summary><code>iec_client_goose_ref</code> — 读 GOOSE 所挂数据集的第 index 个成员名</summary>

读 GOOSE 所挂数据集的第 index 个成员名。

```c
int iec_client_goose_ref(IecClient *client, const char *domain, const char *gocb, int index, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `gocb` | 入 | `const char *` | LN$GO$控制块名。 |
| `index` | 入 | `int` | DatSet 成员下标，从 0 起。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_goose_element"></a>
<details>
<summary><code>iec_client_goose_element</code> — 查某成员在 GOOSE 数据集里的序号</summary>

查某成员在 GOOSE 数据集里的序号。

```c
int iec_client_goose_element(IecClient *client, const char *domain, const char *gocb, const char *member, int *index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `gocb` | 入 | `const char *` | LN$GO$控制块名。 |
| `member` | 入 | `const char *` | 数据集成员的 MMS 名。 |
| `index` | 出 | `int *` | 写出成员在 DatSet 中的序号，从 0 起。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_sv_ref"></a>
<details>
<summary><code>iec_client_sv_ref</code> — 读采样值所挂数据集的第 index 个成员名</summary>

读采样值所挂数据集的第 index 个成员名。

```c
int iec_client_sv_ref(IecClient *client, const char *domain, const char *svcb, int index, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `svcb` | 入 | `const char *` | LN$MS$ 或 LN$US$ 控制块名。 |
| `index` | 入 | `int` | DatSet 成员下标，从 0 起。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_sv_element"></a>
<details>
<summary><code>iec_client_sv_element</code> — 查某成员在采样值数据集里的序号</summary>

查某成员在采样值数据集里的序号。

```c
int iec_client_sv_element(IecClient *client, const char *domain, const char *svcb, const char *member, int *index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `svcb` | 入 | `const char *` | LN$MS$ 或 LN$US$ 控制块名。 |
| `member` | 入 | `const char *` | 数据集成员的 MMS 名。 |
| `index` | 出 | `int *` | 写出成员在 DatSet 中的序号，从 0 起。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>


参数、枚举、结构体以本节和头文件为准。调用方只包含 `iec61850.h`。


<!-- 补齐尚未单独成节的公开接口 -->
<a id="fn-iec_client_all_cb_values"></a>
<details>
<summary><code>iec_client_all_cb_values</code> — GetAllCBValues：按控制块读出当前 MMS Data（RptEna/GoEna/SvEna 等），依次排在 dst。</summary>

GetAllCBValues：按控制块读出当前 MMS Data（RptEna/GoEna/SvEna 等），依次排在 dst。

```c
int iec_client_all_cb_values(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_cancel_invoke"></a>
<details>
<summary><code>iec_client_cancel_invoke</code> — 取消指定 invoke 的未完成确认请求。已完成或不存在则失败。</summary>

取消指定 invoke 的未完成确认请求。已完成或不存在则失败。Cancel-Response 和 Cancel-Error 必须带回同一 invoke。

```c
int iec_client_cancel_invoke(IecClient *client, uint32_t invoke);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_data_def_text"></a>
<details>
<summary><code>iec_client_data_def_text</code> — GetDataDefinition 嵌套文本，如 struct{stVal:bool,q:bitstr} 或 array[4]:float。</summary>

GetDataDefinition 嵌套文本，如 struct{stVal:bool,q:bitstr} 或 array[4]:float。类型描述后面不能剩半截。结构分量必须带名字和类型；数组必须带个数和元素类型。

```c
int iec_client_data_def_text(IecClient *client, const char *domain, const char *item, char *text, size_t cap);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_edition"></a>
<details>
<summary><code>iec_client_edition</code> — 读当前客户端会话的通讯档数值</summary>

iec_client_edition

```c
int iec_client_edition(const IecClient *client);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_edition_name"></a>
<details>
<summary><code>iec_client_edition_name</code> — 读当前客户端会话的通讯档短名</summary>

iec_client_edition_name

```c
const char *iec_client_edition_name(const IecClient *client);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_file_get"></a>
<details>
<summary><code>iec_client_file_get</code> — GetFile：连续 FileOpen/FileRead/FileClose，把内容写入 dst。out_len 写长度，可空。</summary>

GetFile：连续 FileOpen/FileRead/FileClose，把内容写入 dst。out_len 写长度，可空。

```c
int iec_client_file_get(IecClient *client, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_last_invoke"></a>
<details>
<summary><code>iec_client_last_invoke</code> — 最近一次已发出确认请求的 invokeID。尚未发过确认请求时为 0。</summary>

最近一次已发出确认请求的 invokeID。尚未发过确认请求时为 0。确认响应、确认错误和 Cancel 应答必须带回同一 invokeID；对不上则失败。post_read 的应答 invokeID 也必须对上尚未完成的那次请求。

```c
uint32_t iec_client_last_invoke(const IecClient *client);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_parse_report"></a>
<details>
<summary><code>iec_client_parse_report</code> — 读一条已收到的报告，并按可选字段拆开。out/data 均可空。</summary>

读一条已收到的报告，并按可选字段拆开。out/data 均可空。

```c
int iec_client_parse_report(IecClient *client, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_post_read"></a>
<details>
<summary><code>iec_client_post_read</code> — 发出读请求但不收响应，占用一条 outstanding。</summary>

发出读请求但不收响应，占用一条 outstanding。

```c
int iec_client_post_read(IecClient *client, const char *domain, const char *item);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_set_edition"></a>
<details>
<summary><code>iec_client_set_edition</code> — 对端装置的 61850 版本档。缺省最新档 Ed2.2（IEC_EDITION_LATEST）。 整套 8-1/9-2 不向下兼容，Ed1 装置须 set_edition_name("Ed1")。 compat(0) 仍表示可选属性能读就读。短名同 iec_edition_from_name。</summary>

对端装置的 61850 版本档。缺省最新档 Ed2.2（IEC_EDITION_LATEST）。 整套 8-1/9-2 不向下兼容，Ed1 装置须 set_edition_name("Ed1")。 compat(0) 仍表示可选属性能读就读。短名同 iec_edition_from_name。

```c
int iec_client_set_edition(IecClient *client, int edition);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_set_osi"></a>
<details>
<summary><code>iec_client_set_osi</code> — 8-1 OSI 选择子。tsel/ssel/psel 为十六进制如 0001；ap_title 如 1,3,9999,23；ae_qual 小于 0 表示不发。 空指针这一项不改。未设置时 TSEL/SSEL=0001，PSEL=00000001。关联时被叫 PSEL 必须与本端一致。对端模型若配置了 AP-title 或 AE-qualifier，AARQ 必须带上相同值。</summary>

8-1 OSI 选择子。tsel/ssel/psel 为十六进制如 0001；ap_title 如 1,3,9999,23；ae_qual 小于 0 表示不发。 空指针这一项不改。未设置时 TSEL/SSEL=0001，PSEL=00000001。关联时被叫 PSEL 必须与本端一致。对端模型若配置了 AP-title 或 AE-qualifier，AARQ 必须带上相同值。

```c
int iec_client_set_osi(IecClient *client, const char *tsel, const char *ssel, const char *psel, const char *ap_title, int ae_qual);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_post_write"></a>
<details>
<summary><code>iec_client_post_write</code> — 发出写请求但不收响应，占用一条 outstanding。</summary>

发出写请求但不收响应，占用一条 outstanding。`val` 必须刚好是一条 MMS Data。随后用 `iec_client_wait_mms` 取 Write 应答。

```c
int iec_client_post_write(IecClient *client, const char *domain, const char *item, const uint8_t *val, size_t n);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_wait_mms"></a>
<details>
<summary><code>iec_client_wait_mms</code> — 收取一条 MMS PDU（配合 post_read / post_write）。</summary>

收取一条 MMS PDU（配合 post_read / post_write）。应答必须是 Read 或 Write，invokeID 对上尚未完成的请求。等待期间对端来拉文件时先回 FileOpen/Read/Close；夹着的 InformationReport 先入报告队列。非阻塞且尚未收齐时返回 IEC_ERR_TIMEOUT，不消耗 outstanding。

```c
int iec_client_wait_mms(IecClient *client, uint8_t *resp, size_t cap, size_t *out_len);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_client_write_control_cmd"></a>
<details>
<summary><code>iec_client_write_control_cmd</code> — 按 IecCtlCmd 写 Oper/SBOw/Cancel：ctlVal 可以是布尔、双点、整数、浮点；带 origin。orCat 只能 0 到 8，orIdent 最长 64，Check 只能两位，双点 ctlVal 只能 0 到 3。</summary>

按 IecCtlCmd 写 Oper/SBOw/Cancel：ctlVal 可以是布尔、双点、整数、浮点；带 origin。orCat 只能 0 到 8，orIdent 最长 64，Check 只能两位，双点 ctlVal 只能 0 到 3。

```c
int iec_client_write_control_cmd(IecClient *client, const char *domain, const char *item, const IecCtlCmd *cmd);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_control_select_value"></a>
<details>
<summary><code>iec_control_select_value</code> — SelectWithValue：先选择再记下 ctlVal、ctlNum 和 Test</summary>

SelectWithValue：先选择再记下 ctlVal、ctlNum、Test 和 origin。随后 Operate 或 TimeActivatedOperate 的这些参数必须一致，否则附加原因参数不一致。`orCat` 须为 0～8；`orIdent` 最长 64 字节，超出失败，不截断。SCL Services 没开 ReadWrite 时返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_edition_allows"></a>
<details>
<summary><code>iec_edition_allows</code> — edition 为 0（兼容）或大于等于 need 时返回非 0。need 用 IEC_EDITION_2 / 2_1 等。</summary>

edition 为 0（兼容）或大于等于 need 时返回非 0。need 用 IEC_EDITION_2 / 2_1 等。

```c
int iec_edition_allows(int edition, int need);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_edition_feat_name"></a>
<details>
<summary><code>iec_edition_feat_name</code> — 功能短名，如 ResvTms。未知返回空串。</summary>

功能短名，如 ResvTms。未知返回空串。

```c
const char *iec_edition_feat_name(int feat);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_edition_features"></a>
<details>
<summary><code>iec_edition_features</code> — 该版本已实现能力清单，逗号分隔。静态串，不要释放。</summary>

该版本已实现能力清单，逗号分隔。静态串，不要释放。

```c
const char *iec_edition_features(int edition);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_edition_from_scl"></a>
<details>
<summary><code>iec_edition_from_scl</code> — 由 SCL 根元素 version/revision/release 推断（Header 文档版本不要传这里）。 version/revision/release 均可空。无法判断返回 0。</summary>

由 SCL 根元素 version/revision/release 推断（Header 文档版本不要传这里）。 version/revision/release 均可空。无法判断返回 0。

```c
int iec_edition_from_scl(const char *version, const char *revision, const char *release);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_edition_has"></a>
<details>
<summary><code>iec_edition_has</code> — 该版本是否具备 feat（IEC_FEAT_*）。compat(0) 视为具备已实现的全部能力。</summary>

该版本是否具备 feat（IEC_FEAT_*）。compat(0) 视为具备已实现的全部能力。

```c
int iec_edition_has(int edition, int feat);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_edition_ns"></a>
<details>
<summary><code>iec_edition_ns</code> — SCL 命名空间标签，如 IEC 61850-6:2007B4。未知返回空串。不要释放。</summary>

SCL 命名空间标签，如 IEC 61850-6:2007B4。未知返回空串。不要释放。

```c
const char *iec_edition_ns(int edition);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_eth_92hdr"></a>
<details>
<summary><code>iec_eth_92hdr</code> — 读 9-2 头的 APPID 和 reserved1 仿真位。源 MAC 组播、长度不对则失败。无签名时 Reserved1/Reserved2 按原规则；带 62351-6 扩展时核 CRC。</summary>

读 9-2 头的 APPID 和 reserved1 仿真位。源 MAC 组播、长度不对则失败。无签名时 Reserved1/Reserved2 按原规则；带 62351-6 扩展时核 CRC。

```c
int iec_eth_92hdr(const uint8_t *frame, size_t len, uint16_t etype, uint16_t *appid, int *sim);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_eth_apdu"></a>
<details>
<summary><code>iec_eth_apdu</code> — 组以太网帧：目的/源 MAC、可选 VLAN、EtherType、9-2 头（APPID、长度、reserved1 仿真位）。 装不下返回 0。frame 输出；cap 容量；dst/src 各 6 字节；vlan 非 0 才加 802.1Q； prio 0～7；vlan_id 12 位；etype IEC_ETH_GOOSE 或 IEC_ETH_SV；appid APPID； apdu/apdu_len 已编码的 GOOSE/savPdu；sim 非 0 则 reserved1 最低位置位。</summary>

组以太网帧：目的/源 MAC、可选 VLAN、EtherType、9-2 头（APPID、长度、reserved1 仿真位）。 装不下返回 0。frame 输出；cap 容量；dst/src 各 6 字节；vlan 非 0 才加 802.1Q； prio 0～7；vlan_id 12 位；etype IEC_ETH_GOOSE 或 IEC_ETH_SV；appid APPID； apdu/apdu_len 已编码的 GOOSE/savPdu；sim 非 0 则 reserved1 最低位置位。

```c
size_t iec_eth_apdu(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan, uint8_t prio, uint16_t vlan_id, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_eth_apdu_body"></a>
<details>
<summary><code>iec_eth_apdu_body</code> — 跳过以太网头和 8 字节 9-2 头，得到 APDU。etype 为 IEC_ETH_GOOSE 或 IEC_ETH_SV。长度和 reserved 不对则失败。</summary>

跳过以太网头和 8 字节 9-2 头，得到 APDU。etype 为 IEC_ETH_GOOSE 或 IEC_ETH_SV。长度和 reserved 不对则失败。

```c
int iec_eth_apdu_body(const uint8_t *frame, size_t len, uint16_t etype, const uint8_t **apdu, size_t *apdu_n);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_eth_apdu_qinq"></a>
<details>
<summary><code>iec_eth_apdu_qinq</code> — 同上，vlan_outer 非 0 时先打外层 802.1Q 再打内层（QinQ）。</summary>

同上，vlan_outer 非 0 时先打外层 802.1Q 再打内层（QinQ）。

```c
size_t iec_eth_apdu_qinq(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan, uint8_t prio, uint16_t vlan_id, uint16_t vlan_outer, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_eth_find"></a>
<details>
<summary><code>iec_eth_find</code> — 跳过 MAC 和一层或两层 802.1Q（QinQ），核对以太网类型。*off 指向 9-2 头的 APPID。 对不上类型返回 -1。</summary>

跳过 MAC 和一层或两层 802.1Q（QinQ），核对以太网类型。*off 指向 9-2 头的 APPID。 对不上类型返回 -1。

```c
int iec_eth_find(const uint8_t *frame, size_t len, uint16_t etype, size_t *off);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_eth_macs"></a>
<details>
<summary><code>iec_eth_macs</code> — 取出目的/源 MAC（帧前 12 字节）。dst/src 可空。帧短于 12 字节返回 -1。</summary>

取出目的/源 MAC（帧前 12 字节）。dst/src 可空。帧短于 12 字节返回 -1。

```c
int iec_eth_macs(const uint8_t *frame, size_t len, uint8_t dst[6], uint8_t src[6]);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_eth_tci"></a>
<details>
<summary><code>iec_eth_tci</code> — 解析最多两层 802.1Q 的完整 TCI（PCP 3 位 + DEI 1 位 + VID 12 位）。 没有该层则对应输出为 0。返回标签个数 0～2，失败 -1。outer/inner 可空。</summary>

解析最多两层 802.1Q 的完整 TCI（PCP 3 位 + DEI 1 位 + VID 12 位）。 没有该层则对应输出为 0。返回标签个数 0～2，失败 -1。outer/inner 可空。

```c
int iec_eth_tci(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_eth_vlans"></a>
<details>
<summary><code>iec_eth_vlans</code> — 解析一层或两层 802.1Q。返回标签个数 0～2，失败 -1。 outer 第一层 VLAN-ID（QinQ 外层）；inner 第二层，只有一层时 inner 为 0； prio 取最内层优先级。均可空。</summary>

解析一层或两层 802.1Q。返回标签个数 0～2，失败 -1。 outer 第一层 VLAN-ID（QinQ 外层）；inner 第二层，只有一层时 inner 为 0； prio 取最内层优先级。均可空。

```c
int iec_eth_vlans(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner, uint8_t *prio);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_goose_fixed"></a>
<details>
<summary><code>iec_goose_fixed</code> — 当前是否按定长编码。</summary>

当前是否按定长编码。

```c
int iec_goose_fixed(const IecModel *model, int index);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_goose_set_qinq"></a>
<details>
<summary><code>iec_goose_set_qinq</code> — 开关该 GOOSE 控制块的 QinQ 双层 VLAN</summary>

外层 VLAN-ID 超过 4095 失败。正在发布时返回 `IEC_ERR_STATE`。

```c
int iec_goose_set_qinq(IecModel *model, int index, uint16_t outer);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_goose_qinq"></a>
<details>
<summary><code>iec_goose_qinq</code> — 读 GOOSE QinQ 外层 VLAN-ID。只打一层时为 0。</summary>

读 GOOSE QinQ 外层 VLAN-ID。只打一层时为 0。

```c
int iec_goose_qinq(const IecModel *model, int index, uint16_t *outer);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_log_level"></a>
<details>
<summary><code>iec_log_level</code> — 读当前日志级别</summary>

iec_log_level

```c
int iec_log_level(void);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_log_level_name"></a>
<details>
<summary><code>iec_log_level_name</code> — 把日志级别数值译成短名</summary>

iec_log_level_name

```c
const char *iec_log_level_name(int level);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_ap_name"></a>
<details>
<summary><code>iec_model_ap_name</code> — 读 SCL AccessPoint 名</summary>

iec_model_ap_name

```c
const char *iec_model_ap_name(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_edition"></a>
<details>
<summary><code>iec_model_edition</code> — 读当前模型通讯档数值</summary>

iec_model_edition

```c
int iec_model_edition(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_edition_name"></a>
<details>
<summary><code>iec_model_edition_name</code> — 短名 Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat。不要释放。</summary>

短名 Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat。不要释放。

```c
const char *iec_model_edition_name(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_ied_name"></a>
<details>
<summary><code>iec_model_ied_name</code> — SCL 的 IED 名、AccessPoint 名。没装模型时为空串。</summary>

SCL 的 IED 名、AccessPoint 名。没装模型时为空串。

```c
const char *iec_model_ied_name(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_ip"></a>
<details>
<summary><code>iec_model_ip</code> — 读 ConnectedAP 的 IPv4。没写过则空串。缓冲不够失败，不截断。</summary>

读 ConnectedAP 的 IPv4。没写过则空串。缓冲不够失败，不截断。

```c
int iec_model_ip(const IecModel *model, char *dst, size_t cap);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_ip_subnet"></a>
<details>
<summary><code>iec_model_ip_subnet</code> — 读 ConnectedAP 的 IP-SUBNET。</summary>

读 ConnectedAP 的 IP-SUBNET。

```c
int iec_model_ip_subnet(const IecModel *model, char *dst, size_t cap);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_ip_gateway"></a>
<details>
<summary><code>iec_model_ip_gateway</code> — 读 ConnectedAP 的 IP-GATEWAY。</summary>

读 ConnectedAP 的 IP-GATEWAY。

```c
int iec_model_ip_gateway(const IecModel *model, char *dst, size_t cap);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_ipv6"></a>
<details>
<summary><code>iec_model_ipv6</code> — 读 ConnectedAP 的 IPv6</summary>

读 ConnectedAP Address 的 IPv6。没写过则空串。schema 要求 8 组十六进制。缓冲不够失败。

```c
int iec_model_ipv6(const IecModel *model, char *dst, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `dst` | 出 | `char *` | 地址文本。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** 成功 0；空模型或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_model_ipv6_subnet"></a>
<details>
<summary><code>iec_model_ipv6_subnet</code> — 读 ConnectedAP 的 IPv6-SUBNET</summary>

读 IPv6-SUBNET，如 `/64`。没写过则空串。

```c
int iec_model_ipv6_subnet(const IecModel *model, char *dst, size_t cap);
```

参数与返回值同 `iec_model_ipv6`。

</details>

<a id="fn-iec_model_ipv6_gateway"></a>
<details>
<summary><code>iec_model_ipv6_gateway</code> — 读 ConnectedAP 的 IPv6-GATEWAY</summary>

读 IPv6-GATEWAY。没写过则空串。

```c
int iec_model_ipv6_gateway(const IecModel *model, char *dst, size_t cap);
```

参数与返回值同 `iec_model_ipv6`。

</details>

<a id="fn-iec_model_mms_port"></a>
<details>
<summary><code>iec_model_mms_port</code> — 读 MMS-Port 或 IP-TCP-PORT。没写过返回 102。</summary>

读 MMS-Port 或 IP-TCP-PORT。没写过返回 102。

```c
uint16_t iec_model_mms_port(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。

</details>

<a id="fn-iec_model_server_timeout"></a>
<details>
<summary><code>iec_model_server_timeout</code> — 读 Server timeout 秒</summary>

SCL `Server` 的 `timeout`，缺省 30 秒。服务端在这段时间内没收到该关联的载荷就断开。没装 Server 时返回 0，不断开。

```c
uint32_t iec_model_server_timeout(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 超时秒；空模型或未装 Server 为 0。

</details>

<a id="fn-iec_model_auth"></a>
<details>
<summary><code>iec_model_auth</code> — 读 Server Authentication 位，见 IEC_AUTH_*。</summary>

读 Server Authentication 位，见 IEC_AUTH_*。关掉 none 且没有 password/weak、只开 certificate 或 strong 时，明文关联失败；TLS 关联须带客户端证书。

```c
int iec_model_auth(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。

</details>

<a id="fn-iec_model_services"></a>
<details>
<summary><code>iec_model_services</code> — 读 SCL Services 能力位，见 IEC_SVC_*。</summary>

读 SCL Services 能力位，见 IEC_SVC_*。文件没写 Services 时返回 IEC_SVC_ALL。写了 Services 后只开文件里出现的子元素：GetDirectory 管 GetNameList，ReadWrite 管数据读写，GetDataObjectDefinition 管装置侧 GetDataDefinition，DataObjectDirectory 管装置侧 GetDataDirectory，GetCBValues / GSEDir 管控制块，GetDataSetValue / SetDataSetValue / DataSetDirectory 管数据集，TimerActivatedControl 管带 operTm 的操作。装置侧目录和读写与 MMS 同一套服务位。装置侧文件接口跟 FileHandling，日志查询跟日志服务，报告/GOOSE/采样值/日志控制块写入跟对应服务。装置侧控制跟 ReadWrite，定值编辑跟 SettingGroups。装置侧读控制块属性跟 GetCBValues，GOOSE/SV 也可走 GSEDir。数据集、逻辑设备、逻辑节点和控制块个数与名字跟 GetDirectory，成员列举跟 DataSetDirectory。控制块 RptID/GoID/svID/LogRef/DatSet 跟 GetCBValues，GOOSE/SV 也可走 GSEDir。列日志名跟 GetDirectory。可控对象个数与名字跟 GetDirectory。读选择状态和 ctlModel 跟 ReadWrite。写 SE 要 SettingGroups/SGEdit。读激活组定值要 SettingGroups 和 ReadWrite。MMS 上 GetDataDefinition 与 GetDataDirectory 都走 GetVariableAccessAttributes，服务端有其中一个就放行。GSSE、R-GOOSE、R-SV 装载失败。

```c
uint32_t iec_model_services(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** IEC_SVC_* 位或。空模型返回 0。

</details>

<a id="fn-iec_model_set_to_ro"></a>
<details>
<summary><code>iec_model_set_to_ro</code> — 读 ValueHandling setToRO</summary>

没写 ValueHandling 时返回 0。写成 true 时，SetDataValues 可以改 `valKind=RO` 的属性。

```c
int iec_model_set_to_ro(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** 非 0 表示允许写 RO 属性；空模型返回 0。

</details>

<a id="fn-iec_model_assoc_max"></a>
<details>
<summary><code>iec_model_assoc_max</code> — 读 DynAssociation max</summary>

没写 DynAssociation 或没写 max 时返回 `0xffffffff`。服务端接受新关联时按这个上限拒绝多余连接。

```c
uint32_t iec_model_assoc_max(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** DynAssociation max；空模型返回 0。

</details>

<a id="fn-iec_model_physconn"></a>
<details>
<summary><code>iec_model_physconn</code> — 读 ConnectedAP 第一条 PhysConn。</summary>

读第一条 PhysConn。各缓冲可空；没写过则写出空串。缓冲不够失败，不截断。

```c
int iec_model_physconn(const IecModel *model, char *type, size_t tcap, char *plug, size_t pcap, char *cable,
                       size_t ccap, char *port, size_t ocap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `type` / `plug` / `cable` / `port` | 出 | `char *` | 可空，跳过该项。 |
| `tcap` / `pcap` / `ccap` / `ocap` | 入 | `size_t` | 对应缓冲容量。 |

**返回：** 成功 0；空模型或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_model_ld_mod"></a>
<details>
<summary><code>iec_model_ld_mod</code> — 逻辑设备 LLN0.Mod.stVal。缺省与 Beh 相同规则，找不到返回 1。</summary>

逻辑设备 LLN0.Mod.stVal。缺省与 Beh 相同规则，找不到返回 1。

```c
int iec_model_ld_mod(const IecModel *model, const char *domain);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_scl_edition"></a>
<details>
<summary><code>iec_model_scl_edition</code> — 生效的通讯版本，见 IEC_EDITION_*（1=Ed1，2=Ed2，21=Ed2.1，22=Ed2.2=最新）。 装 SCL 时由根元素 version/revision/release 推断；缺 schema 默认最新档；也可事后覆盖。</summary>

生效的通讯版本，见 IEC_EDITION_*（1=Ed1，2=Ed2，21=Ed2.1，22=Ed2.2=最新）。 装 SCL 时由根元素 version/revision/release 推断；缺 schema 默认最新档；也可事后覆盖。

```c
int iec_model_scl_edition(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_scl_ns_release"></a>
<details>
<summary><code>iec_model_scl_ns_release</code> — 读 SCL 根元素 release</summary>

iec_model_scl_ns_release

```c
const char *iec_model_scl_ns_release(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_scl_ns_revision"></a>
<details>
<summary><code>iec_model_scl_ns_revision</code> — 读 SCL 根元素 revision</summary>

iec_model_scl_ns_revision

```c
const char *iec_model_scl_ns_revision(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_scl_ns_version"></a>
<details>
<summary><code>iec_model_scl_ns_version</code> — SCL 根上的 schema：如 2007 / B / 4。与 Header 文档版本不是一回事。可空串。</summary>

SCL 根上的 schema：如 2007 / B / 4。与 Header 文档版本不是一回事。可空串。

```c
const char *iec_model_scl_ns_version(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_scl_release"></a>
<details>
<summary><code>iec_model_scl_release</code> — 读 Header release</summary>

iec_model_scl_release

```c
const char *iec_model_scl_release(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_scl_revision"></a>
<details>
<summary><code>iec_model_scl_revision</code> — 读 Header revision</summary>

iec_model_scl_revision

```c
const char *iec_model_scl_revision(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_header_id"></a>
<details>
<summary><code>iec_model_header_id</code> — 读 Header@id</summary>

没装 SCL 时为空串。装入时 `Header` 和 `id` 必填。

```c
const char *iec_model_header_id(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |

**返回：** Header@id；空模型或未装入时为空串。不要释放。

</details>

<a id="fn-iec_model_scl_version"></a>
<details>
<summary><code>iec_model_scl_version</code> — Header 文档标识（工程文件版本），不是 SCL schema。可空串。</summary>

Header 文档标识（工程文件版本），不是 SCL schema。可空串。

```c
const char *iec_model_scl_version(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_set_edition"></a>
<details>
<summary><code>iec_model_set_edition</code> — 按 IEC_EDITION_* 或短名覆盖通讯行为。装模型后仍可改。</summary>

按 IEC_EDITION_* 或短名覆盖通讯行为。装模型后仍可改。

```c
int iec_model_set_edition(IecModel *model, int edition);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_model_sim_active"></a>
<details>
<summary><code>iec_model_sim_active</code> — Ed2 仿真是否真正生效（版本允许且已打开）。Ed1 恒为 0。</summary>

Ed2 仿真是否真正生效（版本允许且已打开）。Ed1 恒为 0。

```c
int iec_model_sim_active(const IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_get_double"></a>
<details>
<summary><code>iec_node_get_double</code> — 读 FLOAT64 叶子</summary>

iec_node_get_double

```c
int iec_node_get_double(const IecNode *node, double *value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_get_int64"></a>
<details>
<summary><code>iec_node_get_int64</code> — 读 64 位有符号整数叶子</summary>

iec_node_get_int64

```c
int iec_node_get_int64(const IecNode *node, int64_t *value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_get_octet"></a>
<details>
<summary><code>iec_node_get_octet</code> — 读八位组叶子</summary>

iec_node_get_octet

```c
int iec_node_get_octet(const IecNode *node, uint8_t *dst, size_t cap, size_t *out_n);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_get_uint"></a>
<details>
<summary><code>iec_node_get_uint</code> — 读无符号整数叶子</summary>

iec_node_get_uint

```c
int iec_node_get_uint(const IecNode *node, uint32_t *value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_get_uint64"></a>
<details>
<summary><code>iec_node_get_uint64</code> — 读 64 位无符号整数叶子</summary>

iec_node_get_uint64

```c
int iec_node_get_uint64(const IecNode *node, uint64_t *value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_get_utc"></a>
<details>
<summary><code>iec_node_get_utc</code> — 读 UTC 或 BinaryTime 叶子</summary>

iec_node_get_utc

```c
int iec_node_get_utc(const IecNode *node, uint8_t utc[8]);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_set_double"></a>
<details>
<summary><code>iec_node_set_double</code> — FLOAT64。非 64 位叶子时按 float 存。</summary>

FLOAT64。非 64 位叶子时按 float 存。

```c
int iec_node_set_double(IecNode *node, double value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_set_int64"></a>
<details>
<summary><code>iec_node_set_int64</code> — INT64。非 64 位叶子时，值必须落在 int32 范围内。</summary>

INT64。非 64 位叶子时，值必须落在 int32 范围内。

```c
int iec_node_set_int64(IecNode *node, int64_t value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_set_octet"></a>
<details>
<summary><code>iec_node_set_octet</code> — 八位组叶子（OctetN、orIdent、Owner）。n 是写入字节数；读时 out_n 可空。</summary>

八位组叶子（OctetN、orIdent、Owner）。n 是写入字节数；读时 out_n 可空。

```c
int iec_node_set_octet(IecNode *node, const uint8_t *data, size_t n);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_set_uint"></a>
<details>
<summary><code>iec_node_set_uint</code> — 无符号整数。定值写进当前激活组。</summary>

无符号整数。定值写进当前激活组。

```c
int iec_node_set_uint(IecNode *node, uint32_t value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_set_uint64"></a>
<details>
<summary><code>iec_node_set_uint64</code> — INT64U。非 64 位叶子时，值必须落在 uint32 范围内。</summary>

INT64U。非 64 位叶子时，值必须落在 uint32 范围内。

```c
int iec_node_set_uint64(IecNode *node, uint64_t value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_set_utc"></a>
<details>
<summary><code>iec_node_set_utc</code> — UTC 时间叶子（Timestamp / EntryTime）。内部 8 字节布局同 iec_time_from_unix；EntryTime 上 MMS 用 BinaryTime。</summary>

UTC 时间叶子（Timestamp / EntryTime）。内部 8 字节布局同 iec_time_from_unix；EntryTime 上 MMS 用 BinaryTime。

```c
int iec_node_set_utc(IecNode *node, const uint8_t utc[8]);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_substitute_float"></a>
<details>
<summary><code>iec_node_substitute_float</code> — 打开或关闭浮点取代</summary>

iec_node_substitute_float

```c
int iec_node_substitute_float(IecNode *node, int enabled, float value, uint16_t quality);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_substitute_int"></a>
<details>
<summary><code>iec_node_substitute_int</code> — 打开或关闭整数取代</summary>

iec_node_substitute_int

```c
int iec_node_substitute_int(IecNode *node, int enabled, int32_t value, uint16_t quality);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_substitute_uint"></a>
<details>
<summary><code>iec_node_substitute_uint</code> — 打开或关闭无符号取代</summary>

iec_node_substitute_uint

```c
int iec_node_substitute_uint(IecNode *node, int enabled, uint32_t value, uint16_t quality);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_node_substitute_vis"></a>
<details>
<summary><code>iec_node_substitute_vis</code> — 打开或关闭可见字符串取代</summary>

iec_node_substitute_vis

```c
int iec_node_substitute_vis(IecNode *node, int enabled, const char *text, uint16_t quality);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_parse_appid"></a>
<details>
<summary><code>iec_parse_appid</code> — SCL 的 APPID：四位十六进制，可带 0x 前缀。失败返回 -1。</summary>

SCL 的 APPID：四位十六进制，可带 0x 前缀。失败返回 -1。

```c
int iec_parse_appid(const char *s, uint16_t *appid);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_parse_mac"></a>
<details>
<summary><code>iec_parse_mac</code> — SCL 的 MAC-Address：AA-BB-… 或冒号分隔。失败返回 -1。</summary>

SCL 的 MAC-Address：AA-BB-… 或冒号分隔。失败返回 -1。

```c
int iec_parse_mac(const char *s, uint8_t mac[6]);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_report_parse"></a>
<details>
<summary><code>iec_report_parse</code> — 解开收到的报告报文（可带 MMS 外壳或仅报告结构）。写出报告标识、可选字段、分段序号等；data 写成员数据。</summary>

解开收到的报告报文（可带 MMS 外壳或仅报告结构）。写出报告标识、可选字段、分段序号等；data 写成员数据。可选字段缺失、EntryID 不是 8 字节或报文半截时失败。OptFlds 只能 9 或 10 位，bit0 和更高位不能置。SqNum 与 SubSeqNum 超过 16 位失败。ReasonCode 必须 6 位。RptID、以及带上的 DatSet/dataRef 不能空。报告 DatSet 写成 domain/LN$数据集名。dataRef 写成 domain/LN$FC$数据名。一份信息报告里只能有一条报告体。报告体后面不能再夹别的项。每个已包含成员必须是一条 MMS Data。

```c
int iec_report_parse(const uint8_t *pdu, size_t len, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_report_set_resv_excl"></a>
<details>
<summary><code>iec_report_set_resv_excl</code> — Ed2：组态独占预留。exclusive 非 0 时 ResvTms 读为 -1，其它客户端不能改。</summary>

Ed2：组态独占预留。exclusive 非 0 时 ResvTms 读为 -1，主站不能改预留、RptEna、组态、总召唤、PurgeBuf 或 EntryID。报告使能中不能改；改了 ConfRev 加一。关掉独占时清预留。

```c
int iec_report_set_resv_excl(IecModel *model, int index, int exclusive);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_server_conn_count"></a>
<details>
<summary><code>iec_server_conn_count</code> — 已接受的 MMS 连接数（含尚未关联）。</summary>

已接受的 MMS 连接数（含尚未关联）。

```c
int iec_server_conn_count(const IecServer *server);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_server_set_assoc_hook"></a>
<details>
<summary><code>iec_server_set_assoc_hook</code> — 关联建立/拆除通知。fn 为 NULL 取消。</summary>

关联建立/拆除通知。fn 为 NULL 取消。

```c
void iec_server_set_assoc_hook(IecServer *server, IecAssocFn fn, void *user);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_server_set_max_conn"></a>
<details>
<summary><code>iec_server_set_max_conn</code> — 同时接受的 MMS 连接上限。n 夹在 1～IEC_MMS_ASSOC_MAX。已占用槽位不受影响。</summary>

同时接受的 MMS 连接上限。n 夹在 1～IEC_MMS_ASSOC_MAX。已占用槽位不受影响。

```c
int iec_server_set_max_conn(IecServer *server, int n);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_server_set_osi"></a>
<details>
<summary><code>iec_server_set_osi</code> — 服务端 COTP CC / AARE 用的选择子，写在模型 osi 上。SCL 已填则不必再调。关联时被叫 PSEL 必须与模型选择子一致。模型配置了 AP-title 或 AE-qualifier 时，AARQ 必须对上。</summary>

服务端 COTP CC / AARE 用的选择子，写在模型 osi 上。SCL 已填则不必再调。关联时被叫 PSEL 必须与模型选择子一致。模型配置了 AP-title 或 AE-qualifier 时，AARQ 必须对上。

```c
int iec_server_set_osi(IecServer *server, const char *tsel, const char *ssel, const char *psel, const char *ap_title, int ae_qual);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_set_log_hook"></a>
<details>
<summary><code>iec_set_log_hook</code> — 安装日志挂钩。fn 为 NULL 表示库不再上报。user 原样传给 fn。</summary>

安装日志挂钩。fn 为 NULL 表示库不再上报。user 原样传给 fn。

```c
void iec_set_log_hook(IecLogFn fn, void *user);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_set_log_level"></a>
<details>
<summary><code>iec_set_log_level</code> — 只上报 level 小于等于该值的记录。缺省 IEC_LOG_INFO。GOOSE/SV 热路径只用 ERROR。</summary>

只上报 level 小于等于该值的记录。缺省 IEC_LOG_INFO。GOOSE/SV 热路径只用 ERROR。

```c
void iec_set_log_level(int level);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sg_get_float"></a>
<details>
<summary><code>iec_sg_get_float</code> — 读指定定值组的浮点值</summary>

iec_sg_get_float

```c
int iec_sg_get_float(const IecModel *model, const char *ref, float *value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sg_get_int"></a>
<details>
<summary><code>iec_sg_get_int</code> — 读指定定值组的整数值</summary>

iec_sg_get_int

```c
int iec_sg_get_int(const IecModel *model, const char *ref, int32_t *value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sg_get_uint"></a>
<details>
<summary><code>iec_sg_get_uint</code> — 读指定定值组的无符号值</summary>

iec_sg_get_uint

```c
int iec_sg_get_uint(const IecModel *model, const char *ref, uint32_t *value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sg_set_float"></a>
<details>
<summary><code>iec_sg_set_float</code> — 写编辑组的浮点定值</summary>

iec_sg_set_float

```c
int iec_sg_set_float(IecModel *model, const char *ref, float value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sg_set_int"></a>
<details>
<summary><code>iec_sg_set_int</code> — 写编辑组的整型定值</summary>

iec_sg_set_int

```c
int iec_sg_set_int(IecModel *model, const char *ref, int32_t value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sg_set_uint"></a>
<details>
<summary><code>iec_sg_set_uint</code> — 写编辑组的无符号定值</summary>

iec_sg_set_uint

```c
int iec_sg_set_uint(IecModel *model, const char *ref, uint32_t value);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sg_set_vis"></a>
<details>
<summary><code>iec_sg_set_vis</code> — 写编辑组的可见字符串定值</summary>

iec_sg_set_vis

```c
int iec_sg_set_vis(IecModel *model, const char *ref, const char *text);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sv_apply"></a>
<details>
<summary><code>iec_sv_apply</code> — 按 svID/APPID/confRev 写入匹配的 SvCB 数据集；仿真帧在未进仿真时丢掉。 ExtRef 仅 serviceType=SMV 或 srcCBName 对上 SvCB，避免把 GOOSE 虚端子写成 seqData。</summary>

按 svID/APPID/confRev 写入匹配的 SvCB 数据集；仿真帧在未进仿真时丢掉。 ExtRef 仅 serviceType=SMV 或 srcCBName 对上 SvCB，避免把 GOOSE 虚端子写成 seqData。seqData 里 Unicode 必须是合法 UTF-8；VisibleString 只能是 ISO 646 可打印字符。写了 ClientServices 且没开 sv 时返回 `IEC_ERR_STATE`。

```c
int iec_sv_apply(IecModel *model, const uint8_t *frame, size_t len);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sv_capture"></a>
<details>
<summary><code>iec_sv_capture</code> — 把当前数据集打进采样队列。noASDU>1 时先多次 capture 再 publish，各 ASDU seqData 不同。</summary>

把当前数据集打进采样队列。noASDU>1 时先多次 capture 再 publish，各 ASDU seqData 不同。

```c
int iec_sv_capture(IecModel *model, int index);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sv_decode_n"></a>
<details>
<summary><code>iec_sv_decode_n</code> — 解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate/smpMod/gmIdentity）。max 为 asdu 数组容量。</summary>

解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate/smpMod/gmIdentity）。max 为 asdu 数组容量。必须带 noASDU，且与实际个数相符。缺 svID/smpCnt/confRev/seqData、半截 TLV 或不认识的标签时失败。security [1] 跳过。svID 不能空；DatSet 若出现也不能空。二者只能是 ISO 646 可打印字符。noASDU、sequence-of-ASDU 和 ASDU 各字段只能出现一次。

```c
int iec_sv_decode_n(const uint8_t *frame, size_t len, IecSvAsdu *asdu, int max, int *out_n);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sv_fixed"></a>
<details>
<summary><code>iec_sv_fixed</code> — 该采样值控制块是否按 Ed2.1 定长编码</summary>

iec_sv_fixed

```c
int iec_sv_fixed(const IecModel *model, int index);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sv_live"></a>
<details>
<summary><code>iec_sv_live</code> — 订阅侧：该 SvCB 最近一帧未超时（缺省 1 秒）。index 从 0 起，越界返回 0。</summary>

订阅侧：该 SvCB 最近一帧未超时（缺省 1 秒）。index 从 0 起，越界返回 0。

```c
int iec_sv_live(const IecModel *model, int index);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sv_set_fixed"></a>
<details>
<summary><code>iec_sv_set_fixed</code> — SV INTEGER 定长。enable 含义同 iec_goose_set_fixed。Ed2.1 起按 9-2 宽度。</summary>

SV INTEGER 定长。enable 含义同 iec_goose_set_fixed。Ed2.1 起按 9-2 宽度。正在发布时返回 `IEC_ERR_STATE`。组态改了会配置版本加一。

```c
int iec_sv_set_fixed(IecModel *model, int index, int enable);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sv_set_noasdu"></a>
<details>
<summary><code>iec_sv_set_noasdu</code> — 一帧发布的 ASDU 个数 noASDU，夹在 1～255。正在发布时失败。</summary>

一帧发布的 ASDU 个数 noASDU，夹在 1～255。正在发布时返回 `IEC_ERR_STATE`。改了会配置版本加一。

```c
int iec_sv_set_noasdu(IecModel *model, int index, int n);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sv_set_opt"></a>
<details>
<summary><code>iec_sv_set_opt</code> — 9-2 ASDU 可选字段位，见 IEC_SVOPT_*。0 表示用缺省（全开常用项）。</summary>

9-2 ASDU 可选字段位，见 IEC_SVOPT_*。0 表示用缺省（全开常用项）。保留位失败。正在发布，或 SMVSettings optFields 为 Fix，返回 `IEC_ERR_STATE`。

```c
int iec_sv_set_opt(IecModel *model, int index, uint32_t opt);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sv_set_qinq"></a>
<details>
<summary><code>iec_sv_set_qinq</code> — 外层 VLAN（QinQ）。outer 为 0 表示只打一层。</summary>

外层 VLAN（QinQ）。outer 为 0 表示只打一层。超过 4095 失败。正在发布时返回 `IEC_ERR_STATE`。

```c
int iec_sv_set_qinq(IecModel *model, int index, uint16_t outer);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_sv_qinq"></a>
<details>
<summary><code>iec_sv_qinq</code> — 读采样值 QinQ 外层 VLAN-ID。只打一层时为 0。</summary>

读采样值 QinQ 外层 VLAN-ID。只打一层时为 0。

```c
int iec_sv_qinq(const IecModel *model, int index, uint16_t *outer);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_time_accuracy"></a>
<details>
<summary><code>iec_time_accuracy</code> — 读时间精度（低 5 位）。utc 可空，返回 31。</summary>

读时间精度（低 5 位）。utc 可空，返回 31。

```c
int iec_time_accuracy(const uint8_t utc[8]);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_time_not_sync"></a>
<details>
<summary><code>iec_time_not_sync</code> — 时钟未同步位。</summary>

时钟未同步位。

```c
int iec_time_not_sync(const uint8_t utc[8]);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_time_set_quality"></a>
<details>
<summary><code>iec_time_set_quality</code> — 写 UTC 第 8 字节时间品质：闰秒已知、时钟故障、未同步、精度（0–24 有效位，31 未规定）。</summary>

写 UTC 第 8 字节时间品质：闰秒已知、时钟故障、未同步、精度（0–24 有效位，31 未规定）。

```c
void iec_time_set_quality(uint8_t utc[8], int leap_known, int clock_fail, int not_sync, int accuracy);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_trk_last"></a>
<details>
<summary><code>iec_trk_last</code> — 读出最近一次服务跟踪。没有记过时 service 为 IEC_TRK_NONE。</summary>

读出最近一次服务跟踪。没有记过时 service 为 IEC_TRK_NONE。

```c
int iec_trk_last(const IecModel *model, IecTrk *out);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>

<a id="fn-iec_watch_refresh"></a>
<details>
<summary><code>iec_watch_refresh</code> — Ed2 订阅监视：按 SCL 里已有的 GoCBRef/SvCBRef 填写 St/SimSt/LastStNum/ConfRevNum。</summary>

Ed2 订阅监视：按 SCL 里已有的 GoCBRef/SvCBRef 填写 St/SimSt/LastStNum/ConfRevNum。

```c
void iec_watch_refresh(IecModel *model);
```

参数与返回值以原型和头文件注释为准。目录缓冲不够时失败，不截断。

</details>
