# 9. 客户端·连接

[语言 / Language](../README.md) · **中文** | [English](en/api-09-client-connect.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-9">9. 客户端·连接</h3>

主站建会话：`iec_client_create` → `connect`。Identify、列逻辑设备、TLS、超时、最近错误都在这组。

<a id="fn-iec_client_create"></a>
<details>
<summary><code>iec_client_create</code> — 创建 MMS 客户端，失败返回空</summary>

创建 MMS 客户端，失败返回空。

```c
IecClient *iec_client_create(void);
```

无参数。

**返回：** 失败返回 NULL。

</details>

<a id="fn-iec_client_destroy"></a>
<details>
<summary><code>iec_client_destroy</code> — 关闭连接并释放客户端</summary>

关闭连接并释放客户端。

```c
void iec_client_destroy(IecClient *client);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |

**返回：** 无。

</details>

<a id="fn-iec_client_connect"></a>
<details>
<summary><code>iec_client_connect</code> — 完成 TCP、COTP 和 MMS 关联</summary>

完成 TCP、COTP 和 MMS 关联。确认应答必须是 0xA1，且服务号对上本次请求。ConfirmedError 后面不能剩半截。SCL 关掉 none 且没有口令、只要求证书或强认证时，明文关联失败。

```c
int iec_client_connect(IecClient *client, const char *host, uint16_t port, int timeout_ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `host` | 入 | `const char *` | 对端 IPv4 文本，如 127.0.0.1。 |
| `port` | 入 | `uint16_t` | TCP 端口。listen 传 0 由系统分配，再用 iec_server_port 读取。 |
| `timeout_ms` | 入 | `int` | 毫秒超时。poll 传 0 只扫一遍；connect 同时用作收发超时。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_connect_tls"></a>
<details>
<summary><code>iec_client_connect_tls</code> — 先做加密握手再完成关联</summary>

先做加密握手再完成关联。

```c
int iec_client_connect_tls(IecClient *client, const char *host, uint16_t port, int timeout_ms, const char *ca_file);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `host` | 入 | `const char *` | 对端 IPv4 文本。 |
| `port` | 入 | `uint16_t` | TCP 端口，常见 3782。 |
| `timeout_ms` | 入 | `int` | 收发超时毫秒。 |
| `ca_file` | 入 | `const char *` | PEM 信任锚，可空。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*。

</details>

<a id="fn-iec_client_set_tls"></a>
<details>
<summary><code>iec_client_set_tls</code> — 设置客户端证书，随后 connect_tls 送给对端</summary>

设置客户端证书，随后 `iec_client_connect_tls` 送给对端。Windows 上路径不存在时自签。路径最长 `IEC_PATH_MAX-1`；装不下返回 `IEC_ERR_ARG`，不截断。

```c
int iec_client_set_tls(IecClient *client, const char *cert_file, const char *key_file);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `cert_file` | 入 | `const char *` | PEM 证书路径。 |
| `key_file` | 入 | `const char *` | PEM 私钥路径。 |

**返回：** IEC_OK(0) 成功；路径超长 `IEC_ERR_ARG`；未编译 TLS 时 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_client_set_keepalive"></a>
<details>
<summary><code>iec_client_set_keepalive</code> — 设置客户端 TCP 保活，与服务端同一套参数</summary>

设置客户端 TCP 保活，与服务端同一套参数。

```c
int iec_client_set_keepalive(IecClient *client, int idle_s, int interval_s, int cnt);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `idle_s` | 入 | `int` | 空闲秒；0 关闭。 |
| `interval_s` | 入 | `int` | 探测间隔秒。 |
| `cnt` | 入 | `int` | 探测次数。 |

**返回：** IEC_OK(0) 成功。

</details>

<a id="fn-iec_client_set_password"></a>
<details>
<summary><code>iec_client_set_password</code> — 把认证口令写入关联请求</summary>

把认证口令写入关联请求。口令最长 255；超长返回 `IEC_ERR_ARG`，不截断。空或 NULL 表示不认证。口令只能是 ISO 646 可打印字符。

```c
int iec_client_set_password(IecClient *client, const char *password);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `password` | 入 | `const char *` | 口令；空或 NULL 表示不认证。 |

**返回：** IEC_OK(0) 成功；超长 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_client_set_acse_cert"></a>
<details>
<summary><code>iec_client_set_acse_cert</code> — IEC 62351-4：客户端 ACSE 证书</summary>

IEC 62351-4：客户端 ACSE 证书。随后关联请求带证书，并校验 AARE 里的服务端证书。`cert_file`/`key_file` 为 PEM；路径不存在时实验室自签。`ca_file` 可空。

```c
int iec_client_set_acse_cert(IecClient *client, const char *cert_file, const char *key_file, const char *ca_file);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `cert_file` | 入 | `const char *` | 本端证书 PEM 路径。 |
| `key_file` | 入 | `const char *` | 本端私钥 PEM 路径。 |
| `ca_file` | 入 | `const char *` | 信任锚，可空。 |

**返回：** IEC_OK(0) 成功；空指针或路径超长 `IEC_ERR_ARG`；证书装不上 `IEC_ERR_IO`。

</details>

<a id="fn-iec_client_max_pdu"></a>
<details>
<summary><code>iec_client_max_pdu</code> — 关联协商的 MMS PDU 上限</summary>

关联协商的 MMS PDU 上限。

```c
uint32_t iec_client_max_pdu(const IecClient *client);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `const IecClient *` | 客户端句柄，由 iec_client_create 得到。 |

**返回：** 协商的 MMS PDU 上限。

</details>

<a id="fn-iec_client_outstanding"></a>
<details>
<summary><code>iec_client_outstanding</code> — 关联协商的未完成确认请求上限</summary>

关联协商的未完成确认请求上限。

```c
uint32_t iec_client_outstanding(const IecClient *client);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `const IecClient *` | 客户端句柄，由 iec_client_create 得到。 |

**返回：** 协商的未完成确认请求上限。

</details>

<a id="fn-iec_client_read_n"></a>
<details>
<summary><code>iec_client_read_n</code> — 一次读多个 MMS 变量，各成员 Data 依次排在 dst</summary>

一次读多个 MMS 变量，各成员 Data 依次排在 dst。任一条访问失败或缓冲不够则整次失败。访问结果条数必须等于请求的变量个数。读请求里若带 `specificationWithResult`，内容必须是 1 字节 BOOLEAN。读应答服务体只能带访问结果列表。

```c
int iec_client_read_n(IecClient *client, const char *domain, const char *const *items, int nitem, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `items` | 入 | `const char *const *` | nitem 个 MMS 变量名。 |
| `nitem` | 入 | `int` | 变量个数。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_n"></a>
<details>
<summary><code>iec_client_write_n</code> — 一次写多个 MMS 变量</summary>

一次写多个 MMS 变量。写结果条数必须等于请求的变量个数。`values` 必须刚好是 nitem 条 MMS Data。

```c
int iec_client_write_n(IecClient *client, const char *domain, const char *const *items, int nitem, const uint8_t *values, size_t len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `items` | 入 | `const char *const *` | nitem 个 MMS 变量名。 |
| `nitem` | 入 | `int` | 变量个数。 |
| `values` | 入 | `const uint8_t *` | 各成员 MMS Data 依次拼接。 |
| `len` | 入 | `size_t` | 字节长度。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_alt"></a>
<details>
<summary><code>iec_client_read_alt</code> — 用 AlternateAccess 读数组元素或结构成员</summary>

按 IEC 61850-8-1 的 AlternateAccess 读。`item` 是数组或结构名，如 `GGIO1$MX$AnIn2$cVal`。`index` 为数组下标，负数表示不选下标。`comp` 为结构成员名，空表示不选成员。两者都空则失败。`dst` 写出一条 MMS Data。装置侧 Read/Write 同样认 AlternateAccess；下标越界返回访问错误。仍可用名字里的 `$0` 或 `(0)` 选元素。

```c
int iec_client_read_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | 数组或结构的 MMS 名。 |
| `index` | 入 | `int` | 数组下标，从 0 起；负数表示不选下标。 |
| `comp` | 入 | `const char *` | 结构成员名，可空。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_alt"></a>
<details>
<summary><code>iec_client_write_alt</code> — 用 AlternateAccess 写数组元素或结构成员</summary>

按 AlternateAccess 写一条 MMS Data。`val` 必须刚好是一条 MMS Data。`index`/`comp` 含义同 `iec_client_read_alt`。

```c
int iec_client_write_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, const uint8_t *val, size_t n);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | 数组或结构的 MMS 名。 |
| `index` | 入 | `int` | 数组下标；负数表示不选下标。 |
| `comp` | 入 | `const char *` | 结构成员名，可空。 |
| `val` | 入 | `const uint8_t *` | 一条 MMS Data。 |
| `n` | 入 | `size_t` | Data 字节长度。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_report"></a>
<details>
<summary><code>iec_client_read_report</code> — 读一条服务端主动送来的信息报告</summary>

读一条服务端主动送来的信息报告。PDU 必须是 0xA3，且服务必须是 InformationReport [0]。等待期间对端来拉文件时先回 FileOpen/Read/Close，再继续等这条报告。

```c
int iec_client_read_report(IecClient *client, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_close"></a>
<details>
<summary><code>iec_client_close</code> — 关闭连接，不释放客户端对象</summary>

关闭连接，不释放客户端对象。

```c
void iec_client_close(IecClient *client);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |

**返回：** 无。

</details>

<a id="fn-iec_client_cancel"></a>
<details>
<summary><code>iec_client_cancel</code> — 取消最近一次尚未完成的确认请求，连接仍可用</summary>

取消最近一次尚未完成的确认请求，连接仍可用。

```c
int iec_client_cancel(IecClient *client);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_abort"></a>
<details>
<summary><code>iec_client_abort</code> — 强制中止关联，成功后不再发请求</summary>

强制中止关联，成功后不再发请求。

```c
int iec_client_abort(IecClient *client);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_release"></a>
<details>
<summary><code>iec_client_release</code> — 正常结束关联，成功后不再发请求</summary>

正常结束关联，成功后不再发请求。Conclude-Response 应为空。装置发出空应答后断开连接。还有未完成确认请求时装置拒识 Conclude。

```c
int iec_client_release(IecClient *client);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_last_error"></a>
<details>
<summary><code>iec_client_last_error</code> — 最近一次客户端错误文本；没有错误时是空串</summary>

最近一次客户端错误文本；没有错误时是空串。

```c
const char *iec_client_last_error(const IecClient *client);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `const IecClient *` | 客户端句柄，由 iec_client_create 得到。 |

**返回：** 最近一次错误文本；无错误为空串。不要 free。

</details>

<a id="fn-iec_client_set_nonblock"></a>
<details>
<summary><code>iec_client_set_nonblock</code> — 客户端套接字非阻塞收包；缺省关闭</summary>

`on` 非 0 时按非阻塞收 TPKT，半截帧留到下一轮 `iec_client_poll`。缺省 0，仍阻塞收满 TPKT。关联前打开则 TLS 握手和 COTP/MMS 关联也按非阻塞收，并用 connect 的 timeout_ms 等待；缺省关联仍阻塞。非阻塞模式下确认读写请用 `post_read` / `post_write` / `wait_mms`。

```c
int iec_client_set_nonblock(IecClient *client, int on);
```

</details>

<a id="fn-iec_client_nonblock"></a>
<details>
<summary><code>iec_client_nonblock</code> — 客户端是否按非阻塞收包</summary>

客户端是否按非阻塞收包。空句柄返回 0。

```c
int iec_client_nonblock(const IecClient *client);
```

</details>

<a id="fn-iec_client_poll"></a>
<details>
<summary><code>iec_client_poll</code> — 非阻塞时扫一次套接字</summary>

非阻塞时扫一次套接字：InformationReport 入报告队列，确认 PDU 留给 `wait_mms`。`timeout_ms` 为 0 只扫一遍。缺省阻塞时不主动收包，避免抢走确认读写。

```c
int iec_client_poll(IecClient *client, int timeout_ms);
```

</details>
