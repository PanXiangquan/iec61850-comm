# 13. Client files
[Language](../../README.md) · [中文](../api-13-client-file.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-13">13. Client files</h3>

The client lists directories and downloads, uploads, and deletes files on the IED. To put file contents into the model on the IED side, use group 7.

<a id="fn-iec_client_file_open"></a>
<details>
<summary><code>iec_client_file_open</code> — Open a remote file and write the handle and length</summary>

Open a remote file and write the handle and length. The response must carry exactly one frsmID and one sizeOfFile. The response service body may contain only frsmID and file attributes. FileAttributes must carry sizeOfFile. Handles open at the same time on the server grow as needed, up to 32. `name` must contain only ISO 646 printable characters.

```c
int iec_client_file_open(IecClient *client, const char *name, int32_t *frsm, uint32_t *size);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `name` | in | `const char *` | Remote file name. Must contain only ISO 646 printable characters. |
| `frsm` | in/out | `int32_t *` | File handle returned by fileOpen. |
| `size` | out | `uint32_t *` | File length in bytes. May be NULL. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_file_read"></a>
<details>
<summary><code>iec_client_file_read</code> — Read one block of remote file content by handle</summary>

Read one block of remote file content by handle. `fileData` and `moreFollows` are taken from inside the confirmed PDU and the high-tag service. The response service body may contain only `fileData` and `moreFollows`. `fileData` and `moreFollows` may each appear only once in the response. If `moreFollows` appears, it must be a 1-byte BOOLEAN; a wrong length fails parsing. If omitted, the ISO default is that more follows. ObtainFile applies the same checks when pulling a file from the peer. An empty block stops paging.

```c
int iec_client_file_read(IecClient *client, int32_t frsm, uint8_t *dst, size_t cap, size_t *out_len, int *more);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `frsm` | in/out | `int32_t` | File handle returned by fileOpen. |
| `dst` | out | `uint8_t *` | Buffer provided by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |
| `out_len` | out | `size_t *` | Number of bytes actually written. May be NULL. |
| `more` | out | `int *` | Non-zero means more blocks follow. May be NULL. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_file_close"></a>
<details>
<summary><code>iec_client_file_close</code> — Close a remote file handle</summary>

Close a remote file handle. The request must carry frsmID; an empty request cannot close handle 0. The response must be empty.

```c
int iec_client_file_close(IecClient *client, int32_t frsm);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `frsm` | in/out | `int32_t` | File handle returned by fileOpen. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_file_delete"></a>
<details>
<summary><code>iec_client_file_delete</code> — Delete a remote file</summary>

Delete a remote file. The response must be empty.

```c
int iec_client_file_delete(IecClient *client, const char *name);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `name` | in | `const char *` | Log name or in-process file name. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_file_rename"></a>
<details>
<summary><code>iec_client_file_rename</code> — Rename a remote file</summary>

Rename a remote file. The response must be empty.

```c
int iec_client_file_rename(IecClient *client, const char *from, const char *to);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `from` | in | `const char *` | Name before the rename. |
| `to` | in | `const char *` | Name after the rename. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_file_dir"></a>
<details>
<summary><code>iec_client_file_dir</code> — List remote file names</summary>

List remote file names. The response service body may contain only the entry table and `moreFollows`. Each entry must be a SEQUENCE and must carry FileName and FileAttributes. FileName must not be empty; FileAttributes must carry sizeOfFile.

```c
int iec_client_file_dir(IecClient *client, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_file_attr"></a>
<details>
<summary><code>iec_client_file_attr</code> — Read remote file length and last-modified time</summary>

Read remote file length and last-modified time. If lastModified appears, it must be GeneralizedTime YYYYMMDDHHMMSSZ. size and lastModified may each appear only once. A 1-byte 0x81 is treated as moreFollows. The response service body may contain only the entry table and moreFollows.

```c
int iec_client_file_attr(IecClient *client, const char *name, uint32_t *size, uint32_t *mtime);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `name` | in | `const char *` | Log name or in-process file name. |
| `size` | out | `uint32_t *` | File length in bytes. May be NULL. |
| `mtime` | out | `uint32_t *` | lastModified; this library uses monotonic milliseconds. May be NULL. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_file_obtain"></a>
<details>
<summary><code>iec_client_file_obtain</code> — Pull a source file to a server destination name (peer fetch or in-process copy)</summary>

Pull a source file to a server destination name (peer fetch or in-process copy). When the server pulls from this side with FileOpen, the response must carry frsmID and sizeOfFile; the FileClose response must be empty. If a peer file confirmation cannot be decoded, the original ObtainFile returns a file syntax error and this pull ends. Only the connection that started the pull may return the confirmation. When the client acts as a file server, if a peer FileOpen/Read/Close cannot be decoded or the file does not exist, it returns ConfirmedError. The ObtainFile response must be empty.

```c
int iec_client_file_obtain(IecClient *client, const char *source, const char *dest);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `source` | in | `const char *` | Source file name (already on the server, or prepared by the client with `file_add`). |
| `dest` | in | `const char *` | Destination name on the server. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_set_file_chunk"></a>
<details>
<summary><code>iec_client_set_file_chunk</code> — Set the FileRead chunk size used when this client serves files</summary>

Set the FileRead chunk size used when this client serves files. `n` of 0 restores 4096. The default stays 4096.

```c
int iec_client_set_file_chunk(IecClient *client, size_t n);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `client` | in | `IecClient *` | Client handle. |
| `n` | in | `size_t` | Bytes per chunk. 0 restores 4096. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_client_file_chunk"></a>
<details>
<summary><code>iec_client_file_chunk</code> — Read the FileRead chunk size used when this client serves files</summary>

Read the FileRead chunk size used when this client serves files. Returns 4096 when unset.

```c
size_t iec_client_file_chunk(const IecClient *client);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `client` | in | `const IecClient *` | Client handle. |

**Returns:** Current chunk size in bytes.

</details>

<a id="fn-iec_client_file_add"></a>
<details>
<summary><code>iec_client_file_add</code> — Prepare a file on the client side so the peer can pull it</summary>

Prepare a file on the client side so the peer can pull it. A name that already exists is overwritten. At most 256 files, each at most 64MiB. If a peer FileOpen/Read/Close cannot be decoded or the file does not exist, it returns ConfirmedError and does not drop a request this side is still waiting on. Open file handles are cleared after the association is released.

```c
int iec_client_file_get(IecClient *client, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `name` | in | `const char *` | Log name or in-process file name. |
| `dst` | out | `uint8_t *` | Buffer provided by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |
| `out_len` | out | `size_t *` | Number of bytes actually written. May be NULL. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>
