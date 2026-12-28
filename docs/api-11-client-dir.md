# 11. 客户端·目录与定义

[语言 / Language](../README.md) · **中文** | [English](en/api-11-client-dir.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-11">11. 客户端·目录与定义</h3>

主站问装置有哪些逻辑节点、数据对象、数据类型。浏览模型用这组，取值用第 10 组。

<a id="fn-iec_client_name_count"></a>
<details>
<summary><code>iec_client_name_count</code> — 该域名下命名变量个数</summary>

该域名下命名变量个数。

```c
int iec_client_name_count(IecClient *client, const char *domain);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |

**返回：** 命名变量个数（会先拉 GetNameList）。

</details>

<a id="fn-iec_client_names"></a>
<details>
<summary><code>iec_client_names</code> — 列出该域名下命名变量、控制块名及当前版本属性</summary>

列出该域名下命名变量。数据对象为 LN$FC$DO；控制块为 LN$FC$名，并列出当前版本可见属性 LN$FC$名$属性。`domain` 只能是 ISO 646 可打印字符。GetNameList 和日志应答里的 `moreFollows` 若出现必须是 1 字节 BOOLEAN；没带时按 ISO 缺省还有后续。文件目录里更长的 `lastModified` 仍按时间字段处理。名单后面不能剩半截。moreFollows 只能出现一次。GetNameList 应答服务体只能带名单和 moreFollows。名单里只能是名字，且不能空。

```c
int iec_client_names(IecClient *client, const char *domain, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_names_of"></a>
<details>
<summary><code>iec_client_names_of</code> — 按对象类列出名字</summary>

按对象类列出名字。`domain` 若给出则不能空。目标缓冲装不下时失败，不截断。

```c
int iec_client_names_of(IecClient *client, const char *domain, int name_class, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `name_class` | 入 | `int` | GetNameList 对象类，见 IEC_NAME_*。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_directory"></a>
<details>
<summary><code>iec_client_directory</code> — 列出服务器目录（逻辑设备或文件等，kind 见目录类别）</summary>

列出服务器目录（逻辑设备或文件等，kind 见目录类别）。

```c
int iec_client_directory(IecClient *client, int kind, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `kind` | 入 | `int` | 目录种类，见 IEC_DIR_*。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_server_dir"></a>
<details>
<summary><code>iec_client_server_dir</code> — 列出服务器里的逻辑设备名</summary>

列出服务器里的逻辑设备名。

```c
int iec_client_server_dir(IecClient *client, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_identify"></a>
<details>
<summary><code>iec_client_identify</code> — 读对端自我介绍：厂商、型号、修订</summary>

读对端自我介绍：厂商、型号、修订。目标缓冲装不下时失败，不截断。三段须为 ISO 646 可打印字符，且都不能空。厂家、型号、版本和可选语法表各只能出现一次。其余标签失败。

```c
int iec_client_identify(IecClient *client, char *vendor, size_t vcap, char *model, size_t mcap, char *rev, size_t rcap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `vendor` | 出 | `char *` | Identify 厂家。 |
| `vcap` | 入 | `size_t` | vendor 缓冲长度。 |
| `model` | 出 | `char *` | Identify 型号字符串。 |
| `mcap` | 入 | `size_t` | model 缓冲长度。 |
| `rev` | 出 | `char *` | Identify 版本。 |
| `rcap` | 入 | `size_t` | rev 缓冲长度。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_status"></a>
<details>
<summary><code>iec_client_status</code> — 读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行</summary>

读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行。应答必须各带一次 logical 和 physical，可选 localDetail。其余标签失败。

```c
int iec_client_status(IecClient *client, uint32_t *logical, uint32_t *physical);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `logical` | 出 | `uint32_t *` | 逻辑状态。0 允许改状态。可传 NULL。 |
| `physical` | 出 | `uint32_t *` | 物理状态。0 运行。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_data_def"></a>
<details>
<summary><code>iec_client_data_def</code> — 读数据定义：种类写成 bool、int、struct 等</summary>

读数据定义：种类写成 bool、int、struct 等。类型描述后面不能剩半截。整数、位串、字符串、八位组和浮点必须带宽度。结构分量必须带名字和类型；数组必须带个数和元素类型。应答必须带且只能带一次 1 字节 mmsDeletable 和一份类型描述。

```c
int iec_client_data_def(IecClient *client, const char *domain, const char *item, char *kind, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `kind` | 出 | `char *` | 写出类型短名：bool/int/uint/float/bitstr/vis/utc/octet/struct。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_ln_dir"></a>
<details>
<summary><code>iec_client_ln_dir</code> — 列出该逻辑设备下的逻辑节点名</summary>

列出该逻辑设备下的逻辑节点名。缓冲装不下返回 IEC_ERR_ARG，不截断。

```c
int iec_client_ln_dir(IecClient *client, const char *domain, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_ln_objects"></a>
<details>
<summary><code>iec_client_ln_objects</code> — 按对象类列出该逻辑节点下的名字（报告、数据集等）</summary>

按对象类列出该逻辑节点下的名字（报告、数据集等）。`ln` 只能是 ISO 646 可打印字符。

```c
int iec_client_ln_objects(IecClient *client, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `ln` | 入 | `const char *` | 逻辑节点名，如 LLN0、GGIO1。 |
| `acsi` | 入 | `int` | GetLogicalNodeDirectory 对象类，见 IEC_LN_*。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_data_dir"></a>
<details>
<summary><code>iec_client_data_dir</code> — 列出数据对象下的数据属性名</summary>

列出数据对象下的数据属性名。分量必须带非空名字，名字后面是类型。结构里只能是分量 SEQUENCE。结构类型从确认 PDU 和服务标签里往里取。找到结构分量后，同一层后面不能再夹别的项。`LN$GO$名$DstAddress` 列出 Addr、PRIORITY、VID、APPID。叶子没有分量，成功时缓冲为空。

```c
int iec_client_data_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。`LN$GO$名$DstAddress` 列出 PHYCOMADDR 分量。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_all_cb"></a>
<details>
<summary><code>iec_client_all_cb</code> — 列出该逻辑节点下各类控制块名字</summary>

列出该逻辑节点下各类控制块名字。某一类目录读失败时整次失败，不丢掉后面的种类。

```c
int iec_client_all_cb(IecClient *client, const char *domain, const char *ln, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `ln` | 入 | `const char *` | 逻辑节点名，如 LLN0、GGIO1。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>
