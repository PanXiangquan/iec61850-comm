# 11. Client directory and definition
[Language](../../README.md) · [中文](../api-11-client-dir.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-11">11. Client directory and definition</h3>

The client asks the IED which logical nodes, data objects, and data types it has. Use this group to browse the model; use group 10 to read values.

<a id="fn-iec_client_name_count"></a>
<details>
<summary><code>iec_client_name_count</code> — Number of named variables under this domain</summary>

Number of named variables under this domain.

```c
int iec_client_name_count(IecClient *client, const char *domain);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |

**Returns:** Number of named variables (fetches GetNameList first).

</details>

<a id="fn-iec_client_names"></a>
<details>
<summary><code>iec_client_names</code> — List named variables, control-block names, and current-edition attributes under this domain</summary>

List named variables under this domain. Data objects are LN$FC$DO; control blocks are LN$FC$name, and current-edition visible attributes LN$FC$name$attribute are listed as well. `domain` must contain only ISO 646 printable characters. If `moreFollows` appears in a GetNameList or journal response, it must be a 1-byte BOOLEAN; if omitted, the ISO default is that more follows. A longer `lastModified` in a file directory is still treated as a time field. Nothing may remain after the name list. moreFollows may appear only once. The GetNameList response service body may contain only the name list and moreFollows. The list may contain only names, and names must not be empty.

```c
int iec_client_names(IecClient *client, const char *domain, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_names_of"></a>
<details>
<summary><code>iec_client_names_of</code> — List names by object class</summary>

List names by object class. If `domain` is given, it must not be empty. If the destination buffer cannot hold the result, the call fails and does not truncate.

```c
int iec_client_names_of(IecClient *client, const char *domain, int name_class, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `name_class` | in | `int` | GetNameList object class, see IEC_NAME_*. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_directory"></a>
<details>
<summary><code>iec_client_directory</code> — List the server directory (logical devices, files, and so on; kind is the directory class)</summary>

List the server directory (logical devices, files, and so on; kind is the directory class).

```c
int iec_client_directory(IecClient *client, int kind, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `kind` | in | `int` | Directory kind, see IEC_DIR_*. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_server_dir"></a>
<details>
<summary><code>iec_client_server_dir</code> — List logical device names on the server</summary>

List logical device names on the server.

```c
int iec_client_server_dir(IecClient *client, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_identify"></a>
<details>
<summary><code>iec_client_identify</code> — Read the peer identity: vendor, model, revision</summary>

Read the peer identity: vendor, model, revision. If the destination buffer cannot hold the result, the call fails and does not truncate. All three strings must be ISO 646 printable characters and none may be empty. Vendor, model, revision, and the optional syntax list may each appear only once. Any other tag fails.

```c
int iec_client_identify(IecClient *client, char *vendor, size_t vcap, char *model, size_t mcap, char *rev, size_t rcap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `vendor` | out | `char *` | Identify vendor. |
| `vcap` | in | `size_t` | vendor buffer length. |
| `model` | out | `char *` | Identify model string. |
| `mcap` | in | `size_t` | model buffer length. |
| `rev` | out | `char *` | Identify revision. |
| `rcap` | in | `size_t` | rev buffer length. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_status"></a>
<details>
<summary><code>iec_client_status</code> — Read server status: logical status 0 allows change; physical status 0 means running</summary>

Read server status: logical status 0 allows change; physical status 0 means running. The response must carry logical and physical once each, and optional localDetail. Any other tag fails.

```c
int iec_client_status(IecClient *client, uint32_t *logical, uint32_t *physical);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `logical` | out | `uint32_t *` | Logical status. 0 allows a status change. May be NULL. |
| `physical` | out | `uint32_t *` | Physical status. 0 means running. May be NULL. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_data_def"></a>
<details>
<summary><code>iec_client_data_def</code> — Read the data definition: kind written as bool, int, struct, and so on</summary>

Read the data definition: kind written as bool, int, struct, and so on. Nothing may remain after the type description. Integer, bit-string, string, octet-string, and floating-point types must carry a width. Structure components must carry a name and a type; arrays must carry a count and an element type. The response must carry exactly one 1-byte mmsDeletable and one type description.

```c
int iec_client_data_def(IecClient *client, const char *domain, const char *item, char *kind, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. |
| `kind` | out | `char *` | Writes the short type name: bool/int/uint/float/bitstr/vis/utc/octet/struct. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_ln_dir"></a>
<details>
<summary><code>iec_client_ln_dir</code> — List logical node names under this logical device</summary>

List logical node names under this logical device. If the buffer cannot hold the result, returns IEC_ERR_ARG and does not truncate.

```c
int iec_client_ln_dir(IecClient *client, const char *domain, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_ln_objects"></a>
<details>
<summary><code>iec_client_ln_objects</code> — List names under this logical node by object class (reports, data sets, and so on)</summary>

List names under this logical node by object class (reports, data sets, and so on). `ln` must contain only ISO 646 printable characters.

```c
int iec_client_ln_objects(IecClient *client, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `ln` | in | `const char *` | Logical node name, e.g. LLN0, GGIO1. |
| `acsi` | in | `int` | GetLogicalNodeDirectory object class, see IEC_LN_*. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_data_dir"></a>
<details>
<summary><code>iec_client_data_dir</code> — List data attribute names under a data object</summary>

List data attribute names under a data object. Each component must carry a non-empty name, and the name is followed by a type. A structure may contain only a SEQUENCE of components. The structure type is taken from inside the confirmed PDU and the service tag. After a structure component is found, no other item may follow at the same level. `LN$GO$name$DstAddress` lists Addr, PRIORITY, VID, APPID. A leaf has no components; on success the buffer is empty.

```c
int iec_client_data_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `item` | in | `const char *` | MMS object name. A leaf looks like LN$FC$DO$DA; a control block looks like LN$BR$name, LN$GO$name, LN$SP$SGCB. `LN$GO$name$DstAddress` lists PHYCOMADDR components. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>

<a id="fn-iec_client_all_cb"></a>
<details>
<summary><code>iec_client_all_cb</code> — List control-block names of every class under this logical node</summary>

List control-block names of every class under this logical node. If any class directory read fails, the whole call fails; later classes are not dropped silently.

```c
int iec_client_all_cb(IecClient *client, const char *domain, const char *ln, char *buf, size_t cap);
```

| Parameter | Direction | Type | Description |
|------|------|------|------|
| `client` | in | `IecClient *` | Client handle, obtained from iec_client_create. |
| `domain` | in | `const char *` | MMS domain name, e.g. DEMOLD0 (IED name + LD inst, or SCL ldName). |
| `ln` | in | `const char *` | Logical node name, e.g. LLN0, GGIO1. |
| `buf` | out | `char *` | Multi-line text, one name per line, each line ends with \n. |
| `cap` | in | `size_t` | Buffer capacity in bytes. If too small, returns IEC_ERR_NOMEM or fails on truncation, as specified for this function. |

**Returns:** IEC_OK(0) on success; a negative value on failure, see IEC_ERR_*; use iec_strerror.

</details>
