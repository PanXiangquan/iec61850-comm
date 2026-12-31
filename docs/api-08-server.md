# 8. 运行时与 MMS 服务端

[语言 / Language](../README.md) · **中文** | [English](en/api-08-server.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-8">8. 运行时与 MMS 服务端</h3>

装置对外开 MMS 端口：`iec_server_create` → `listen`，循环 `poll`。`iec_server_poll` 内部已调用 `iec_runtime_tick`。

<a id="fn-iec_runtime_tick"></a>
<details>
<summary><code>iec_runtime_tick</code> — 推进控制超时、报告周期和 GOOSE 重传</summary>

推进控制超时、报告周期和 GOOSE 重传。

```c
void iec_runtime_tick(IecModel *model, uint32_t now_ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `now_ms` | 入 | `uint32_t` | 单调毫秒，用 iec_mono_ms()。用于超时、BufTm、GOOSE 重传。 |

**返回：** 无。

</details>

<a id="fn-iec_server_create"></a>
<details>
<summary><code>iec_server_create</code> — 按模型创建 MMS 服务端，失败返回空</summary>

按模型创建 MMS 服务端，失败返回空。

```c
IecServer *iec_server_create(IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |

**返回：** 失败返回 NULL。

</details>

<a id="fn-iec_server_destroy"></a>
<details>
<summary><code>iec_server_destroy</code> — 关闭监听并释放服务端</summary>

关闭监听并释放服务端。

```c
void iec_server_destroy(IecServer *server);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `IecServer *` | 服务端句柄，由 iec_server_create 得到。 |

**返回：** 无。

</details>

<a id="fn-iec_server_listen"></a>
<details>
<summary><code>iec_server_listen</code> — 绑定 IP/端口开始监听；port 为 0 由系统分配</summary>

绑定 IP/端口开始监听；port 为 0 由系统分配。

```c
int iec_server_listen(IecServer *server, const char *bind_ip, uint16_t port);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `IecServer *` | 服务端句柄，由 iec_server_create 得到。 |
| `bind_ip` | 入 | `const char *` | 监听地址。只绑该地址；要听全部网卡传 0.0.0.0。 |
| `port` | 入 | `uint16_t` | TCP 端口。listen 传 0 由系统分配，再用 iec_server_port 读取。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_server_port"></a>
<details>
<summary><code>iec_server_port</code> — 读实际监听端口</summary>

读实际监听端口。

```c
uint16_t iec_server_port(const IecServer *server);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `const IecServer *` | 服务端句柄，由 iec_server_create 得到。 |

**返回：** 实际监听端口。

</details>

<a id="fn-iec_server_set_keepalive"></a>
<details>
<summary><code>iec_server_set_keepalive</code> — 设置服务端 TCP 保活；idle_s 为 0 关闭</summary>

设置服务端 TCP 保活；idle_s 为 0 关闭。

```c
int iec_server_set_keepalive(IecServer *server, int idle_s, int interval_s, int cnt);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `IecServer *` | 服务端句柄。 |
| `idle_s` | 入 | `int` | 空闲多少秒后开始探测；0 关闭。 |
| `interval_s` | 入 | `int` | 探测间隔秒。 |
| `cnt` | 入 | `int` | 探测次数。 |

**返回：** IEC_OK(0) 成功。

</details>

<a id="fn-iec_server_set_tls"></a>
<details>
<summary><code>iec_server_set_tls</code> — 服务端在报文传输前先做加密握手</summary>

服务端在报文传输前先做加密握手。路径最长 `IEC_PATH_MAX-1`；装不下返回 `IEC_ERR_ARG`，不截断。

```c
int iec_server_set_tls(IecServer *server, const char *cert_file, const char *key_file);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `IecServer *` | 服务端句柄，由 iec_server_create 得到。 |
| `cert_file` | 入 | `const char *` | PEM 证书路径。 |
| `key_file` | 入 | `const char *` | PEM 私钥路径。 |

**返回：** IEC_OK(0) 成功；路径超长 `IEC_ERR_ARG`；未编译 TLS 时 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_server_set_tls_ca"></a>
<details>
<summary><code>iec_server_set_tls_ca</code> — 双向 TLS：握手时要客户端证书</summary>

双向 TLS：握手时要客户端证书。须先 `iec_server_set_tls`。`ca_file` 可空，空则走系统信任库；本进程自签且环回时仍放行。SCL 关掉 none 且只开证书或强认证时，即使没调本函数也会要客户端证书。路径最长 `IEC_PATH_MAX-1`；装不下返回 `IEC_ERR_ARG`，不截断。

```c
int iec_server_set_tls_ca(IecServer *server, const char *ca_file);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `IecServer *` | 服务端句柄，由 iec_server_create 得到。 |
| `ca_file` | 入 | `const char *` | PEM 信任锚，可空。 |

**返回：** IEC_OK(0) 成功；路径超长 `IEC_ERR_ARG`；未编译 TLS 时 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_server_set_password"></a>
<details>
<summary><code>iec_server_set_password</code> — 设置服务端 ACSE 口令；空串表示不要求认证</summary>

设置服务端 ACSE 口令；空串表示不要求认证。口令最长 255；超长返回 `IEC_ERR_ARG`，不截断。口令只能是 ISO 646 可打印字符。OSI 用户数据里 MMS PDU 后面、装 MMS 的内层结构后面、会话 LI 之后和用户数据 PI 之后都不能再夹字节。

```c
int iec_server_set_password(IecServer *server, const char *password);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `IecServer *` | 服务端。 |
| `password` | 入 | `const char *` | 口令；空或 NULL 表示不要求。 |

**返回：** IEC_OK(0) 成功；超长 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_server_set_acse_cert"></a>
<details>
<summary><code>iec_server_set_acse_cert</code> — IEC 62351-4：服务端 ACSE 证书</summary>

IEC 62351-4：服务端 ACSE 证书。`cert_file`/`key_file` 为 PEM。路径不存在时实验室自签。打开后 AARQ 必须带对端证书，AARE 回本端证书。`ca_file` 可空。未调用本函数时，仍走原来的口令路径。

```c
int iec_server_set_acse_cert(IecServer *server, const char *cert_file, const char *key_file, const char *ca_file);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `IecServer *` | 服务端句柄。 |
| `cert_file` | 入 | `const char *` | 本端证书 PEM 路径。 |
| `key_file` | 入 | `const char *` | 本端私钥 PEM 路径。 |
| `ca_file` | 入 | `const char *` | 信任锚，可空。 |

**返回：** IEC_OK(0) 成功；空指针或路径超长 `IEC_ERR_ARG`；证书装不上 `IEC_ERR_IO`。

</details>

<a id="fn-iec_server_poll"></a>
<details>
<summary><code>iec_server_poll</code> — 在调用线程处理一次套接字事件；timeout_ms 为 0 只扫一遍</summary>

在调用线程处理一次套接字事件；timeout_ms 为 0 只扫一遍。同一服务端句柄上的公开接口内部串行。待发报告编码失败时丢掉该条最旧缓冲，避免 BRCB 卡住，并继续处理后面的控制块。BufTm 未到或内存不够时留下一条，下一轮再试。已关联的连接断开时，停该客户端使能的报告、放开 URCB 和 USVCB 预留、解除选择并清编辑组；BRCB 的 ResvTms 仍保留到到期。该客户端打开的文件句柄一并关掉，未完成的 ObtainFile 拉取也停掉。

```c
int iec_server_poll(IecServer *server, int timeout_ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `IecServer *` | 服务端句柄，由 iec_server_create 得到。 |
| `timeout_ms` | 入 | `int` | 毫秒超时。poll 传 0 只扫一遍；connect 同时用作收发超时。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_server_set_nonblock"></a>
<details>
<summary><code>iec_server_set_nonblock</code> — 服务端套接字非阻塞收包；缺省关闭</summary>

`on` 非 0 时按非阻塞收 TPKT，半截帧留到下一轮 poll。缺省 0，仍阻塞收满 TPKT。TLS 握手仍等到完成，握手后也可非阻塞收包。

```c
int iec_server_set_nonblock(IecServer *server, int on);
```

</details>

<a id="fn-iec_server_nonblock"></a>
<details>
<summary><code>iec_server_nonblock</code> — 服务端是否按非阻塞收包</summary>

服务端是否按非阻塞收包。空句柄返回 0。

```c
int iec_server_nonblock(const IecServer *server);
```

</details>


<a id="fn-iec_server_abort"></a>
<details>
<summary><code>iec_server_abort</code> — 服务端主动 Abort 已关联连接</summary>

服务端主动向已关联连接发送会话 Abort 并关闭该连接。`conn_id` 为关联回调里的连接号；`0` 表示全部已关联连接。

```c
int iec_server_abort(IecServer *server, uint32_t conn_id);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `IecServer *` | 服务端句柄，由 iec_server_create 得到。 |
| `conn_id` | 入 | `uint32_t` | 连接号。0 表示全部已关联连接。 |

**返回：** IEC_OK(0) 成功；空指针 `IEC_ERR_ARG`；指定连接号不存在 `IEC_ERR_NOT_FOUND`。

</details>

<a id="fn-iec_server_request_stop"></a>
<details>
<summary><code>iec_server_request_stop</code> — 请求停止 poll 循环</summary>

请求停止 poll 循环。

```c
void iec_server_request_stop(IecServer *server);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `IecServer *` | 服务端句柄，由 iec_server_create 得到。 |

**返回：** 无。

</details>

<a id="fn-iec_server_running"></a>
<details>
<summary><code>iec_server_running</code> — 服务端是否仍在运行</summary>

服务端是否仍在运行。

```c
int iec_server_running(const IecServer *server);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `server` | 入 | `const IecServer *` | 服务端句柄，由 iec_server_create 得到。 |

**返回：** 非 0 仍在跑。

</details>
