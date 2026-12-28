# 12. 客户端·数据集

[语言 / Language](../README.md) · **中文** | [English](en/api-12-client-dataset.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-12">12. 客户端·数据集</h3>

主站列数据集、改成员、读整组当前值。报告/GOOSE 挂哪个数据集在第 14 组改。

<a id="fn-iec_client_dataset_names"></a>
<details>
<summary><code>iec_client_dataset_names</code> — 列出该域名下的数据集名</summary>

列出该域名下的数据集名。

```c
int iec_client_dataset_names(IecClient *client, const char *domain, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_dataset"></a>
<details>
<summary><code>iec_client_read_dataset</code> — 读数据集各成员当前值</summary>

读数据集各成员当前值。先拉目录，访问结果条数必须等于成员数。成功结果必须是 MMS Data 标签。

```c
int iec_client_read_dataset(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_dataset_dir"></a>
<details>
<summary><code>iec_client_dataset_dir</code> — 列出数据集成员名</summary>

列出数据集成员名。应答里域名和成员名必须成对，且必须带且只能带一次 1 字节 mmsDeletable。名单后面不能剩半截。应答服务体只能带 mmsDeletable 和成员表。成员表里只能是 SEQUENCE，且每条必须带 ObjectName。

```c
int iec_client_dataset_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；数据集不存在 `IEC_ERR_NOT_FOUND`；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_create_dataset"></a>
<details>
<summary><code>iec_client_create_dataset</code> — 创建数据集</summary>

创建数据集。至少要有一个成员。`domain`/`item`/`members` 只能是 ISO 646 可打印字符。应答必须是对应服务号的空响应。

```c
int iec_client_create_dataset(IecClient *client, const char *domain, const char *item, const char *const *members, int nmem);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `members` | 入 | `const char *const *` | 数据集成员 MMS 名数组。只能是 ISO 646 可打印字符。 |
| `nmem` | 入 | `int` | 成员个数。 |

**返回：** IEC_OK(0) 成功；同名已存在 `IEC_ERR_STATE`；成员或逻辑节点不存在 `IEC_ERR_NOT_FOUND`；负数失败，见 IEC_ERR_*。

</details>

<a id="fn-iec_client_write_dataset"></a>
<details>
<summary><code>iec_client_write_dataset</code> — 写数据集各成员当前值</summary>

写数据集各成员当前值。`values` 必须刚好是若干条 MMS Data TLV，且每条必须是 MMS Data 标签。写应答的结果条数必须等于写入的 Data 条数。

```c
int iec_client_write_dataset(IecClient *client, const char *domain, const char *item, const uint8_t *values, size_t len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `values` | 入 | `const uint8_t *` | 各成员 MMS Data 依次拼接。 |
| `len` | 入 | `size_t` | 字节长度。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_delete_dataset"></a>
<details>
<summary><code>iec_client_delete_dataset</code> — 删除数据集</summary>

删除数据集。应答必须带且只能各带一次 numberMatched 和 numberDeleted；两者都非 0 才算删掉。应答服务体只能带这两个计数。

```c
int iec_client_delete_dataset(IecClient *client, const char *domain, const char *item);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>
