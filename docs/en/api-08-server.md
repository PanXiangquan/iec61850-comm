# 8. Runtime and MMS server
[Language](../../README.md) · [中文](../api-08-server.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-8">8. Runtime and MMS server</h3>

Open an MMS port on the IED: `iec_server_create` → `listen`, loop `poll`. `iec_server_poll` already calls `iec_runtime_tick`.

<a id="fn-iec_runtime_tick"></a>
<details>
<summary><code>iec_runtime_tick</code> — Advance control timeouts, report periods, and GOOSE retransmission</summary>

Advance control timeouts, report periods, and GOOSE retransmission.

```c
void iec_runtime_tick(IecModel *model, uint32_t now_ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |
| `now_ms` | in | `uint32_t` | Monotonic milliseconds from iec_mono_ms(). Used for timeouts, BufTm, and GOOSE retransmission. |

**Return:** None.

</details>

<a id="fn-iec_server_create"></a>
<details>
<summary><code>iec_server_create</code> — Create an MMS server from the model; NULL on failure</summary>

Create an MMS server from the model; NULL on failure.

```c
IecServer *iec_server_create(IecModel *model);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `model` | in | `IecModel *` | Model handle from iec_model_create. |

**Return:** NULL on failure.

</details>

<a id="fn-iec_server_destroy"></a>
<details>
<summary><code>iec_server_destroy</code> — Close the listen socket and free the server</summary>

Close the listen socket and free the server.

```c
void iec_server_destroy(IecServer *server);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `IecServer *` | Server handle from iec_server_create. |

**Return:** None.

</details>

<a id="fn-iec_server_listen"></a>
<details>
<summary><code>iec_server_listen</code> — Bind IP/port and start listening; port 0 lets the system assign</summary>

Bind IP/port and start listening; port 0 lets the system assign.

```c
int iec_server_listen(IecServer *server, const char *bind_ip, uint16_t port);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `IecServer *` | Server handle from iec_server_create. |
| `bind_ip` | in | `const char *` | Listen address. Binds only that address; pass 0.0.0.0 to listen on all NICs. |
| `port` | in | `uint16_t` | TCP port. Pass 0 to listen so the system assigns a port, then read it with iec_server_port. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_server_port"></a>
<details>
<summary><code>iec_server_port</code> — Read the actual listen port</summary>

Read the actual listen port.

```c
uint16_t iec_server_port(const IecServer *server);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `const IecServer *` | Server handle from iec_server_create. |

**Return:** The actual listen port.

</details>

<a id="fn-iec_server_set_keepalive"></a>
<details>
<summary><code>iec_server_set_keepalive</code> — Set server TCP keepalive; idle_s 0 disables</summary>

Set server TCP keepalive; idle_s 0 disables.

```c
int iec_server_set_keepalive(IecServer *server, int idle_s, int interval_s, int cnt);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `IecServer *` | Server handle. |
| `idle_s` | in | `int` | Idle seconds before probes start; 0 disables. |
| `interval_s` | in | `int` | Probe interval in seconds. |
| `cnt` | in | `int` | Probe count. |

**Return:** IEC_OK(0) on success.

</details>

<a id="fn-iec_server_set_tls"></a>
<details>
<summary><code>iec_server_set_tls</code> — Server performs an encrypted handshake before message transfer</summary>

Server performs an encrypted handshake before message transfer. Paths are at most `IEC_PATH_MAX-1`; too long returns `IEC_ERR_ARG` and is not truncated.

```c
int iec_server_set_tls(IecServer *server, const char *cert_file, const char *key_file);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `IecServer *` | Server handle from iec_server_create. |
| `cert_file` | in | `const char *` | PEM certificate path. |
| `key_file` | in | `const char *` | PEM private-key path. |

**Return:** IEC_OK(0) on success; path too long `IEC_ERR_ARG`; TLS not compiled `IEC_ERR_STATE`.

</details>

<a id="fn-iec_server_set_tls_ca"></a>
<details>
<summary><code>iec_server_set_tls_ca</code> — Mutual TLS: require a client certificate during the handshake</summary>

Mutual TLS: require a client certificate during the handshake. Call `iec_server_set_tls` first. `ca_file` may be empty; empty uses the system trust store. A process-local self-signed certificate on loopback is still accepted. If SCL turns off none and only certificate or strong authentication is on, the server still requires a client certificate even if this function is not called. Paths are at most `IEC_PATH_MAX-1`; too long returns `IEC_ERR_ARG` and is not truncated.

```c
int iec_server_set_tls_ca(IecServer *server, const char *ca_file);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `IecServer *` | Server handle from iec_server_create. |
| `ca_file` | in | `const char *` | PEM trust anchor; may be empty. |

**Return:** IEC_OK(0) on success; path too long `IEC_ERR_ARG`; TLS not compiled `IEC_ERR_STATE`.

</details>

<a id="fn-iec_server_set_password"></a>
<details>
<summary><code>iec_server_set_password</code> — Set the server ACSE password; empty string means no authentication</summary>

Set the server ACSE password; empty string means no authentication. Password is at most 255; too long returns `IEC_ERR_ARG` and is not truncated. Password may contain only ISO 646 printable characters. No extra bytes may follow the MMS PDU in OSI user data, the inner structure that carries MMS, the session LI, or the user-data PI.

```c
int iec_server_set_password(IecServer *server, const char *password);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `IecServer *` | Server. |
| `password` | in | `const char *` | Password; empty or NULL means not required. |

**Return:** IEC_OK(0) on success; too long `IEC_ERR_ARG`.

</details>

<a id="fn-iec_server_set_acse_cert"></a>
<details>
<summary><code>iec_server_set_acse_cert</code> — IEC 62351-4: server ACSE certificate</summary>

IEC 62351-4: server ACSE certificate. `cert_file`/`key_file` are PEM. If the path does not exist, a laboratory certificate is self-signed. After this is set, AARQ must carry the peer certificate, and AARE returns this side's certificate. `ca_file` may be empty. If this function is not called, the previous password path is kept.

```c
int iec_server_set_acse_cert(IecServer *server, const char *cert_file, const char *key_file, const char *ca_file);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `IecServer *` | Server handle. |
| `cert_file` | in | `const char *` | Local certificate PEM path. |
| `key_file` | in | `const char *` | Local private-key PEM path. |
| `ca_file` | in | `const char *` | Trust anchor; may be empty. |

**Return:** IEC_OK(0) on success; null pointer or path too long `IEC_ERR_ARG`; certificate load failure `IEC_ERR_IO`.

</details>

<a id="fn-iec_server_poll"></a>
<details>
<summary><code>iec_server_poll</code> — Handle socket events once on the calling thread; timeout_ms 0 scans once</summary>

Handle socket events once on the calling thread; timeout_ms 0 scans once. Public APIs on the same server handle are serialized internally. If encoding a pending report fails, the oldest buffered entry is dropped so the BRCB does not stall, and later control blocks continue. If BufTm has not expired or memory is short, one entry is kept and retried on the next pass. When an associated connection drops, reports enabled by that client stop, URCB and USVCB reservations are released, selection is cleared, and the edit group is reset; BRCB ResvTms is kept until it expires. File handles opened by that client are closed, and an unfinished ObtainFile pull is stopped.

```c
int iec_server_poll(IecServer *server, int timeout_ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `IecServer *` | Server handle from iec_server_create. |
| `timeout_ms` | in | `int` | Timeout in milliseconds. poll with 0 scans once; connect also uses it as the send/receive timeout. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_server_set_nonblock"></a>
<details>
<summary><code>iec_server_set_nonblock</code> — Server sockets receive without blocking; default off</summary>

If `on` is non-zero, TPKT is received without blocking and a partial frame is kept for the next poll. The default is 0, which still blocks until a full TPKT arrives. TLS handshake still waits until it finishes; after handshake, receive can also be non-blocking.

```c
int iec_server_set_nonblock(IecServer *server, int on);
```

</details>

<a id="fn-iec_server_nonblock"></a>
<details>
<summary><code>iec_server_nonblock</code> — Whether the server receives without blocking</summary>

Whether the server receives without blocking. A NULL handle returns 0.

```c
int iec_server_nonblock(const IecServer *server);
```

</details>


<a id="fn-iec_server_abort"></a>
<details>
<summary><code>iec_server_abort</code> — Server-initiated Abort of associated connections</summary>

Send a session Abort to associated connections and close them. `conn_id` is the connection id from the association hook; `0` means every associated connection.

```c
int iec_server_abort(IecServer *server, uint32_t conn_id);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `IecServer *` | Server handle from iec_server_create. |
| `conn_id` | in | `uint32_t` | Connection id. 0 means every associated connection. |

**Return:** IEC_OK(0) on success; null pointer `IEC_ERR_ARG`; unknown connection id `IEC_ERR_NOT_FOUND`.

</details>

<a id="fn-iec_server_request_stop"></a>
<details>
<summary><code>iec_server_request_stop</code> — Request that the poll loop stop</summary>

Request that the poll loop stop.

```c
void iec_server_request_stop(IecServer *server);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `IecServer *` | Server handle from iec_server_create. |

**Return:** None.

</details>

<a id="fn-iec_server_running"></a>
<details>
<summary><code>iec_server_running</code> — Whether the server is still running</summary>

Whether the server is still running.

```c
int iec_server_running(const IecServer *server);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `server` | in | `const IecServer *` | Server handle from iec_server_create. |

**Return:** Non-zero while still running.

</details>
