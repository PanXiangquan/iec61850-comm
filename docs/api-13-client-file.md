# 13. 客户端·文件

[语言 / Language](../README.md) · **中文** | [English](en/api-13-client-file.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-13">13. 客户端·文件</h3>

主站列目录、下载、上传、删除装置上的文件。装置侧往模型塞文件内容用第 7 组。

<a id="fn-iec_client_file_open"></a>
<details>
<summary><code>iec_client_file_open</code> — 打开远端文件，写出句柄和长度</summary>

打开远端文件，写出句柄和长度。应答必须带且只能带一份 frsmID 和一份 sizeOfFile。应答服务体只能带 frsmID 和文件属性。FileAttributes 必须带 sizeOfFile。服务端同时打开的句柄按需增长，最多 32 个。`name` 只能是 ISO 646 可打印字符。

```c
int iec_client_file_open(IecClient *client, const char *name, int32_t *frsm, uint32_t *size);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `name` | 入 | `const char *` | 远端文件名。只能是 ISO 646 可打印字符。 |
| `frsm` | 入/出 | `int32_t *` | fileOpen 返回的文件句柄。 |
| `size` | 出 | `uint32_t *` | 文件长度（字节）。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_file_read"></a>
<details>
<summary><code>iec_client_file_read</code> — 按句柄读一块远端文件内容</summary>

按句柄读一块远端文件内容。`fileData` 和 `moreFollows` 从确认 PDU 和高位服务标签里往里取。应答服务体只能带 `fileData` 和 `moreFollows`。应答里的 `fileData` 和 `moreFollows` 各只能出现一次。`moreFollows` 若出现必须是 1 字节 BOOLEAN，长度不对则解析失败；没带时按 ISO 缺省还有后续。ObtainFile 向对端拉文件时同样检查。空块时停止翻页。

```c
int iec_client_file_read(IecClient *client, int32_t frsm, uint8_t *dst, size_t cap, size_t *out_len, int *more);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `frsm` | 入/出 | `int32_t` | fileOpen 返回的文件句柄。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |
| `more` | 出 | `int *` | 非 0 表示还有后续块。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_file_close"></a>
<details>
<summary><code>iec_client_file_close</code> — 关闭远端文件句柄</summary>

关闭远端文件句柄。请求必须带 frsmID，空请求不能关 0 号句柄。应答应为空。

```c
int iec_client_file_close(IecClient *client, int32_t frsm);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `frsm` | 入/出 | `int32_t` | fileOpen 返回的文件句柄。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_file_delete"></a>
<details>
<summary><code>iec_client_file_delete</code> — 删除远端文件</summary>

删除远端文件。应答应为空。

```c
int iec_client_file_delete(IecClient *client, const char *name);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `name` | 入 | `const char *` | 日志名或进程内文件名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_file_rename"></a>
<details>
<summary><code>iec_client_file_rename</code> — 远端文件改名</summary>

远端文件改名。应答应为空。

```c
int iec_client_file_rename(IecClient *client, const char *from, const char *to);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `from` | 入 | `const char *` | 改名前的名字。 |
| `to` | 入 | `const char *` | 改名后的名字。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_file_dir"></a>
<details>
<summary><code>iec_client_file_dir</code> — 列出远端文件名</summary>

列出远端文件名。应答服务体只能带条目表和 `moreFollows`。条目必须是 SEQUENCE，且必须带 FileName 和 FileAttributes。FileName 不能空；FileAttributes 必须带 sizeOfFile。

```c
int iec_client_file_dir(IecClient *client, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `buf` | 出 | `char *` | 多行文本，每行一个名字，行尾 \n。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_file_attr"></a>
<details>
<summary><code>iec_client_file_attr</code> — 读远端文件长度和最近修改时间</summary>

读远端文件长度和最近修改时间。lastModified 若出现则必须是 GeneralizedTime YYYYMMDDHHMMSSZ。size 和 lastModified 各只能出现一次。1 字节的 0x81 当 moreFollows。应答服务体只能带条目表和 moreFollows。

```c
int iec_client_file_attr(IecClient *client, const char *name, uint32_t *size, uint32_t *mtime);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `name` | 入 | `const char *` | 日志名或进程内文件名。 |
| `size` | 出 | `uint32_t *` | 文件长度（字节）。可传 NULL。 |
| `mtime` | 出 | `uint32_t *` | lastModified，本库为单调毫秒。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_file_obtain"></a>
<details>
<summary><code>iec_client_file_obtain</code> — 把源文件拉到服务端目标名（对端来取或进程内复制）</summary>

把源文件拉到服务端目标名（对端来取或进程内复制）。服务端向本端 FileOpen 拉取时，应答必须带 frsmID 和 sizeOfFile；FileClose 应答应为空。对端文件确认解不开时，原 ObtainFile 回文件语法错并结束这次拉取。只有发起拉取的连接可以回确认。主站当文件服务端时，对端 FileOpen/Read/Close 解不开或文件不存在回 ConfirmedError。ObtainFile 应答应为空。

```c
int iec_client_file_obtain(IecClient *client, const char *source, const char *dest);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `source` | 入 | `const char *` | 源文件名（服务端已有，或客户端 `file_add` 准备）。 |
| `dest` | 入 | `const char *` | 服务端目标名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_set_file_chunk"></a>
<details>
<summary><code>iec_client_set_file_chunk</code> — 设置客户端作为文件服务时的 FileRead 块长</summary>

设置客户端作为文件服务时的 FileRead 块长。`n` 为 0 恢复 4096。缺省仍是 4096。

```c
int iec_client_set_file_chunk(IecClient *client, size_t n);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `n` | 入 | `size_t` | 一块字节数。0 恢复 4096。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_file_chunk"></a>
<details>
<summary><code>iec_client_file_chunk</code> — 读客户端作为文件服务时的 FileRead 块长</summary>

读客户端作为文件服务时的 FileRead 块长。未设置时返回 4096。

```c
size_t iec_client_file_chunk(const IecClient *client);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `const IecClient *` | 客户端句柄。 |

**返回：** 当前块长，单位字节。

</details>

<a id="fn-iec_client_file_add"></a>
<details>
<summary><code>iec_client_file_add</code> — 在客户端侧准备文件，供对端来拉</summary>

在客户端侧准备文件，供对端来拉。同名覆盖。最多 256 份，单份最多 64MiB。对端 FileOpen/Read/Close 解不开或文件不存在时回 ConfirmedError，不断开本端正在等的请求。关联断开后清掉打开的文件句柄。

```c
int iec_client_file_get(IecClient *client, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `name` | 入 | `const char *` | 日志名或进程内文件名。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>
