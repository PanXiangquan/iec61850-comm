# 9. Client connection
[Language](../../README.md) · [中文](../api-09-client-connect.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-9">9. Client connection</h3>

The client opens a session: `iec_client_create` → `connect`. Identify, listing logical devices, TLS, timeouts, and the last error are in this group.

<a id="fn-iec_client_create"></a>
<details>
<summary><code>iec_client_create</code> — Create an MMS client; NULL on failure</summary>

Create an MMS client; NULL on failure.

```c
IecClient *iec_client_create(void);
```

No parameters.

**Return:** NULL on failure.

</details>

<a id="fn-iec_client_destroy"></a>
<details>
<summary><code>iec_client_destroy</code> — Close the connection and free the client</summary>

Close the connection and free the client.

```c
void iec_client_destroy(IecClient *client);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |

**Return:** None.

</details>

<a id="fn-iec_client_connect"></a>
<details>
<summary><code>iec_client_connect</code> — Complete TCP, COTP, and MMS association</summary>

Complete TCP, COTP, and MMS association. The confirm response must be 0xA1, and the service number must match this request. ConfirmedError must not leave a truncated remainder. If SCL turns off none and there is no password, and only certificate or strong authentication is required, plaintext association fails.

```c
int iec_client_connect(IecClient *client, const char *host, uint16_t port, int timeout_ms);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `host` | in | `const char *` | Peer IPv4 text, for example 127.0.0.1. |
| `port` | in | `uint16_t` | TCP port. Pass 0 to listen so the system assigns a port, then read it with iec_server_port. |
| `timeout_ms` | in | `int` | Timeout in milliseconds. poll with 0 scans once; connect also uses it as the send/receive timeout. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_connect_tls"></a>
<details>
<summary><code>iec_client_connect_tls</code> — Perform the encrypted handshake, then complete association</summary>

Perform the encrypted handshake, then complete association.

```c
int iec_client_connect_tls(IecClient *client, const char *host, uint16_t port, int timeout_ms, const char *ca_file);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `host` | in | `const char *` | Peer IPv4 text. |
| `port` | in | `uint16_t` | TCP port, commonly 3782. |
| `timeout_ms` | in | `int` | Send/receive timeout in milliseconds. |
| `ca_file` | in | `const char *` | PEM trust anchor; may be empty. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*.

</details>

<a id="fn-iec_client_set_tls"></a>
<details>
<summary><code>iec_client_set_tls</code> — Set the client certificate sent later by connect_tls</summary>

Set the client certificate sent later by `iec_client_connect_tls`. On Windows, missing paths fall back to a self-signed certificate. Paths are at most `IEC_PATH_MAX-1`; too long returns `IEC_ERR_ARG` and is not truncated.

```c
int iec_client_set_tls(IecClient *client, const char *cert_file, const char *key_file);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `cert_file` | in | `const char *` | PEM certificate path. |
| `key_file` | in | `const char *` | PEM private-key path. |

**Return:** IEC_OK(0) on success; path too long `IEC_ERR_ARG`; TLS not compiled `IEC_ERR_STATE`.

</details>

<a id="fn-iec_client_set_keepalive"></a>
<details>
<summary><code>iec_client_set_keepalive</code> — Set client TCP keepalive with the same parameters as the server</summary>

Set client TCP keepalive with the same parameters as the server.

```c
int iec_client_set_keepalive(IecClient *client, int idle_s, int interval_s, int cnt);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `idle_s` | in | `int` | Idle seconds; 0 disables. |
| `interval_s` | in | `int` | Probe interval in seconds. |
| `cnt` | in | `int` | Probe count. |

**Return:** IEC_OK(0) on success.

</details>

<a id="fn-iec_client_set_password"></a>
<details>
<summary><code>iec_client_set_password</code> — Write the authentication password into the association request</summary>

Write the authentication password into the association request. Password is at most 255; too long returns `IEC_ERR_ARG` and is not truncated. Empty or NULL means no authentication. Password may contain only ISO 646 printable characters.

```c
int iec_client_set_password(IecClient *client, const char *password);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `password` | in | `const char *` | Password; empty or NULL means no authentication. |

**Return:** IEC_OK(0) on success; too long `IEC_ERR_ARG`.

</details>

<a id="fn-iec_client_set_acse_cert"></a>
<details>
<summary><code>iec_client_set_acse_cert</code> — IEC 62351-4: client ACSE certificate</summary>

IEC 62351-4: client ACSE certificate. Later association requests carry the certificate, and the server certificate in AARE is verified. `cert_file`/`key_file` are PEM; if the path does not exist, a laboratory certificate is self-signed. `ca_file` may be empty.

```c
int iec_client_set_acse_cert(IecClient *client, const char *cert_file, const char *key_file, const char *ca_file);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle. |
| `cert_file` | in | `const char *` | Local certificate PEM path. |
| `key_file` | in | `const char *` | Local private-key PEM path. |
| `ca_file` | in | `const char *` | Trust anchor; may be empty. |

**Return:** IEC_OK(0) on success; null pointer or path too long `IEC_ERR_ARG`; certificate load failure `IEC_ERR_IO`.

</details>

<a id="fn-iec_client_max_pdu"></a>
<details>
<summary><code>iec_client_max_pdu</code> — MMS PDU limit negotiated at association</summary>

MMS PDU limit negotiated at association.

```c
uint32_t iec_client_max_pdu(const IecClient *client);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `const IecClient *` | Client handle from iec_client_create. |

**Return:** Negotiated MMS PDU limit.

</details>

<a id="fn-iec_client_outstanding"></a>
<details>
<summary><code>iec_client_outstanding</code> — Limit of outstanding confirmed requests negotiated at association</summary>

Limit of outstanding confirmed requests negotiated at association.

```c
uint32_t iec_client_outstanding(const IecClient *client);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `const IecClient *` | Client handle from iec_client_create. |

**Return:** Negotiated limit of outstanding confirmed requests.

</details>

<a id="fn-iec_client_read_n"></a>
<details>
<summary><code>iec_client_read_n</code> — Read several MMS variables in one call; each member Data is packed in order into dst</summary>

Read several MMS variables in one call; each member Data is packed in order into dst. If any access fails or the buffer is too small, the whole call fails. The access-result count must equal the requested variable count. If the read request carries `specificationWithResult`, the content must be a 1-byte BOOLEAN. The read-response service body may carry only the access-result list.

```c
int iec_client_read_n(IecClient *client, const char *domain, const char *const *items, int nitem, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `items` | in | `const char *const *` | nitem MMS variable names. |
| `nitem` | in | `int` | Variable count. |
| `dst` | out | `uint8_t *` | Buffer supplied by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails without truncating, depending on the function. |
| `out_len` | out | `size_t *` | Bytes actually written. May be NULL. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_n"></a>
<details>
<summary><code>iec_client_write_n</code> — Write several MMS variables in one call</summary>

Write several MMS variables in one call. The write-result count must equal the requested variable count. `values` must be exactly nitem MMS Data items.

```c
int iec_client_write_n(IecClient *client, const char *domain, const char *const *items, int nitem, const uint8_t *values, size_t len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `items` | in | `const char *const *` | nitem MMS variable names. |
| `nitem` | in | `int` | Variable count. |
| `values` | in | `const uint8_t *` | Member MMS Data items concatenated in order. |
| `len` | in | `size_t` | Length in bytes. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_alt"></a>
<details>
<summary><code>iec_client_read_alt</code> — Read an array element or structure member with AlternateAccess</summary>

Read with IEC 61850-8-1 AlternateAccess. `item` is an array or structure name, for example `GGIO1$MX$AnIn2$cVal`. `index` is the array index; a negative value means no index is selected. `comp` is the structure member name; empty means no member is selected. If both are empty, the call fails. `dst` receives one MMS Data. IED-side Read/Write also accept AlternateAccess; an out-of-range index returns an access error. You can still select an element with `$0` or `(0)` in the name.

```c
int iec_client_read_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, for example DEMOLD0. |
| `item` | in | `const char *` | MMS name of the array or structure. |
| `index` | in | `int` | Array index from 0; negative means no index is selected. |
| `comp` | in | `const char *` | Structure member name; may be empty. |
| `dst` | out | `uint8_t *` | Buffer supplied by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. |
| `out_len` | out | `size_t *` | Bytes actually written. May be NULL. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_write_alt"></a>
<details>
<summary><code>iec_client_write_alt</code> — Write an array element or structure member with AlternateAccess</summary>

Write one MMS Data with AlternateAccess. `val` must be exactly one MMS Data. `index`/`comp` have the same meaning as in `iec_client_read_alt`.

```c
int iec_client_write_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, const uint8_t *val, size_t n);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name. |
| `item` | in | `const char *` | MMS name of the array or structure. |
| `index` | in | `int` | Array index; negative means no index is selected. |
| `comp` | in | `const char *` | Structure member name; may be empty. |
| `val` | in | `const uint8_t *` | One MMS Data. |
| `n` | in | `size_t` | Data length in bytes. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_report"></a>
<details>
<summary><code>iec_client_read_report</code> — Read one information report sent unsolicited by the server</summary>

Read one information report sent unsolicited by the server. The PDU must be 0xA3, and the service must be InformationReport [0]. If the peer starts a file pull while waiting, FileOpen/Read/Close are answered first, then the wait for this report continues.

```c
int iec_client_read_report(IecClient *client, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |
| `dst` | out | `uint8_t *` | Buffer supplied by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails without truncating, depending on the function. |
| `out_len` | out | `size_t *` | Bytes actually written. May be NULL. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_close"></a>
<details>
<summary><code>iec_client_close</code> — Close the connection without freeing the client object</summary>

Close the connection without freeing the client object.

```c
void iec_client_close(IecClient *client);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |

**Return:** None.

</details>

<a id="fn-iec_client_cancel"></a>
<details>
<summary><code>iec_client_cancel</code> — Cancel the most recent unfinished confirmed request; the connection stays usable</summary>

Cancel the most recent unfinished confirmed request; the connection stays usable.

```c
int iec_client_cancel(IecClient *client);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_abort"></a>
<details>
<summary><code>iec_client_abort</code> — Abort the association; after success, no further requests are sent</summary>

Abort the association; after success, no further requests are sent.

```c
int iec_client_abort(IecClient *client);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_release"></a>
<details>
<summary><code>iec_client_release</code> — End the association normally; after success, no further requests are sent</summary>

End the association normally; after success, no further requests are sent. Conclude-Response must be empty. The IED sends an empty response, then drops the connection. If confirmed requests are still outstanding, the IED rejects Conclude.

```c
int iec_client_release(IecClient *client);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle from iec_client_create. |

**Return:** IEC_OK(0) on success; negative on failure. See IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_last_error"></a>
<details>
<summary><code>iec_client_last_error</code> — Last client error text; empty string when there is no error</summary>

Last client error text; empty string when there is no error.

```c
const char *iec_client_last_error(const IecClient *client);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `const IecClient *` | Client handle from iec_client_create. |

**Return:** Last error text; empty string when there is no error. Do not free.

</details>

<a id="fn-iec_client_set_nonblock"></a>
<details>
<summary><code>iec_client_set_nonblock</code> — Client sockets receive without blocking; default off</summary>

If `on` is non-zero, TPKT is received without blocking and a partial frame is kept for the next `iec_client_poll`. The default is 0, which still blocks until a full TPKT arrives. If non-blocking is set before connect, TLS handshake and COTP/MMS association also receive without blocking and wait up to the connect timeout_ms. Default association still blocks. In non-blocking mode, use `post_read` / `post_write` / `wait_mms` for confirmed reads and writes.

```c
int iec_client_set_nonblock(IecClient *client, int on);
```

</details>

<a id="fn-iec_client_nonblock"></a>
<details>
<summary><code>iec_client_nonblock</code> — Whether the client receives without blocking</summary>

Whether the client receives without blocking. A NULL handle returns 0.

```c
int iec_client_nonblock(const IecClient *client);
```

</details>

<a id="fn-iec_client_poll"></a>
<details>
<summary><code>iec_client_poll</code> — Scan the socket once in non-blocking mode</summary>

In non-blocking mode, scan the socket once: InformationReport PDUs go to the report queue, and a confirmed PDU is held for `wait_mms`. `timeout_ms` of 0 scans once. In the default blocking mode, poll does not receive, so it does not steal confirmed reads or writes.

```c
int iec_client_poll(IecClient *client, int timeout_ms);
```

</details>
