# 12. Client data sets
[Language](../../README.md) · [中文](../api-12-client-dataset.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-12">12. Client data sets</h3>

The client lists data sets, changes members, and reads the current values of the whole group. Which data set a report or GOOSE is bound to is changed in group 14.

<a id="fn-iec_client_dataset_names"></a>
<details>
<summary><code>iec_client_dataset_names</code> — List data set names under this domain</summary>

List data set names under this domain.

```c
int iec_client_dataset_names(IecClient *client, const char *domain, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_read_dataset"></a>
<details>
<summary><code>iec_client_read_dataset</code> — Read the current value of each data set member</summary>

Read the current value of each data set member. The directory is fetched first, and the number of access results must equal the member count. A successful result must be an MMS Data tag.

```c
int iec_client_read_dataset(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `dst` | out | `uint8_t *` | Buffer provided by the caller. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |
| `out_len` | out | `size_t *` | Number of bytes actually written. May be NULL. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_dataset_dir"></a>
<details>
<summary><code>iec_client_dataset_dir</code> — List data set member names</summary>

List data set member names. Domain names and member names in the response must come in pairs, and the response must carry exactly one 1-byte mmsDeletable. Nothing may remain after the name list. The response service body may contain only mmsDeletable and the member table. The member table may contain only SEQUENCE entries, and each entry must carry ObjectName.

```c
int iec_client_dataset_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; `IEC_ERR_NOT_FOUND` if the data set does not exist; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_create_dataset"></a>
<details>
<summary><code>iec_client_create_dataset</code> — Create a data set</summary>

Create a data set. At least one member is required. `domain`/`item`/`members` must contain only ISO 646 printable characters. The response must be an empty response for the matching service number.

```c
int iec_client_create_dataset(IecClient *client, const char *domain, const char *item, const char *const *members, int nmem);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `members` | in | `const char *const *` | Array of data set member MMS names. Must contain only ISO 646 printable characters. |
| `nmem` | in | `int` | Member count. |

**Returns:** IEC_OK(0) on success; `IEC_ERR_STATE` if a data set of the same name already exists; `IEC_ERR_NOT_FOUND` if a member or logical node does not exist; a negative value on failure, see IEC_ERR_*.

</details>

<a id="fn-iec_client_write_dataset"></a>
<details>
<summary><code>iec_client_write_dataset</code> — Write the current value of each data set member</summary>

Write the current value of each data set member. `values` must be exactly a sequence of MMS Data TLVs, and each TLV must be an MMS Data tag. The number of results in the write response must equal the number of Data items written.

```c
int iec_client_write_dataset(IecClient *client, const char *domain, const char *item, const uint8_t *values, size_t len);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `values` | in | `const uint8_t *` | MMS Data of each member, concatenated in order. |
| `len` | in | `size_t` | Length in bytes. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_delete_dataset"></a>
<details>
<summary><code>iec_client_delete_dataset</code> — Delete a data set</summary>

Delete a data set. The response must carry numberMatched and numberDeleted exactly once each; both must be non-zero for the delete to count as done. The response service body may contain only these two counts.

```c
int iec_client_delete_dataset(IecClient *client, const char *domain, const char *item);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>
