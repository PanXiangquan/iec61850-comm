# 3. Data nodes
[Language](../../README.md) · [中文](../api-03-node.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

<h3 id="api-3">3. Data nodes</h3>

On a node already found, read/write boolean, integer, float, bit string, string, and quality. Change process values with `iec_node_set_*`; read with `iec_node_get_*`.

<a id="fn-iec_node_name"></a>
<details>
<summary><code>iec_node_name</code> — Read the node short name</summary>

Read the node short name.

```c
const char *iec_node_name(const IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |

**Returns:** Name at this level; null pointer if node is null.

</details>

<a id="fn-iec_node_kind"></a>
<details>
<summary><code>iec_node_kind</code> — Read the node data kind</summary>

Read the node data kind.

```c
int iec_node_kind(const IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |

**Returns:** IEC_KIND_*.

</details>

<a id="fn-iec_node_bit_len"></a>
<details>
<summary><code>iec_node_bit_len</code> — Read leaf width: integer SCL bit count, FLOAT64 is 64, bit string is bit count</summary>

Read the leaf width given by SCL. `INT8`/`INT8U` is 8, `INT16`/`INT16U` is 16, `INT24` is 24, `INT32` is 32, `INT64`/`INT64U`/`FLOAT64` is 64; bit strings are quality 13, double-point 2, and so on. A null node returns 0.

```c
int iec_node_bit_len(const IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. |

**Returns:** Bit count; 0 for a null node.

</details>

<a id="fn-iec_node_vis_max"></a>
<details>
<summary><code>iec_node_vis_max</code> — Read visible-string/Unicode maximum byte count</summary>

Read the visible-string limit given by SCL. `VisString32` is 32, `VisString64` is 64, `VisString129` is 129, `Currency` is 3, `ObjRef` is 129, `Unicode255` is 255. A leaf that is not of this kind, or a null node, returns 0. Writes beyond the limit are rejected by type.

```c
int iec_node_vis_max(const IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. |

**Returns:** Maximum byte count; 0 if null or not applicable.

</details>

<a id="fn-iec_node_octet_max"></a>
<details>
<summary><code>iec_node_octet_max</code> — Read octet-string maximum byte count (Octet64 is 64)</summary>

Read the octet-string limit given by SCL `bType`. `Octet8` is 8, `Octet64` is 64, `MAC`/`Octet6` is 6, `EntryID` is 8. A leaf that is not an octet string, or a null node, returns 0. `iec_node_set_octet` / MMS writes beyond the limit are rejected by type. MMS writes of `MAC`/`EntryID`/`Octet6` must also be exactly this length.

```c
int iec_node_octet_max(const IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. |

**Returns:** Maximum byte count; 0 if null or not applicable.

</details>

<a id="fn-iec_node_fc"></a>
<details>
<summary><code>iec_node_fc</code> — Read the node functional-constraint two-letter name</summary>

Read the node functional-constraint two-letter name.

```c
const char *iec_node_fc(const IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |

**Returns:** Functional-constraint string such as ST.

</details>

<a id="fn-iec_node_child"></a>
<details>
<summary><code>iec_node_child</code> — Get the first child node</summary>

Get the first child node.

```c
IecNode *iec_node_child(IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |

**Returns:** First child node; NULL if none.

</details>

<a id="fn-iec_node_child_count"></a>
<details>
<summary><code>iec_node_child_count</code> — Read the direct child count</summary>

Count direct children at this level. Applies to structures, arrays, and logical nodes. An SCL `count="4"` array returns 4. A null node returns 0.

```c
int iec_node_child_count(const IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. |

**Returns:** Child count; 0 for a null node.

</details>

<a id="fn-iec_node_child_at"></a>
<details>
<summary><code>iec_node_child_at</code> — Get the direct child at index, starting at 0</summary>

Get a child in sibling order. Array element names are `"0"`, `"1"`, …, the same node as `iec_model_find(..., "….cVal.0")`. Out of range or null `node` returns NULL.

```c
IecNode *iec_node_child_at(IecNode *node, int index);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. |
| `index` | in | `int` | Index, starting at 0. |

**Returns:** Child node; NULL if out of range or null.

</details>

<a id="fn-iec_node_child_named"></a>
<details>
<summary><code>iec_node_child_named</code> — Find a direct child by short name</summary>

Compare only the short name at this level; do not walk a path. Array element names are `"0"`, `"1"`, …. Not found, null parent, or empty name returns NULL. A full reference still uses `iec_model_find`.

```c
IecNode *iec_node_child_named(IecNode *parent, const char *name);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `parent` | in | `IecNode *` | Parent node. |
| `name` | in | `const char *` | Short name at this level, such as `stVal`, `0`. |

**Returns:** Child node; NULL if not found or argument is null.

</details>

<a id="fn-iec_node_next"></a>
<details>
<summary><code>iec_node_next</code> — Get the next sibling node</summary>

Get the next sibling node.

```c
IecNode *iec_node_next(IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |

**Returns:** Next sibling; NULL if none.

</details>

<a id="fn-iec_node_parent"></a>
<details>
<summary><code>iec_node_parent</code> — Get the parent node</summary>

Get the parent node.

```c
IecNode *iec_node_parent(IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |

**Returns:** Parent node; NULL at the root.

</details>

<a id="fn-iec_node_obj_ref"></a>
<details>
<summary><code>iec_node_obj_ref</code> — Build domain/LN.DO.DA; inverse of iec_model_find</summary>

Walk from the node up to the logical node and build a reference such as `DEMOLD0/GGIO1.Ind1.stVal`. Array elements include `.0`. Buffer too small, or node not in the model, returns `IEC_ERR_ARG`.

```c
int iec_node_obj_ref(IecNode *node, char *dst, size_t cap);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node. |
| `dst` | out | `char *` | Writes the reference; caller buffer. |
| `cap` | in | `size_t` | dst byte capacity. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_mms_item"></a>
<details>
<summary><code>iec_node_mms_item</code> — Build LN$FC$DO$DA for an MMS object name</summary>

Walk from the node up to the logical node and build `GGIO1$ST$Ind1$stVal`. Functional constraint is taken from the nearest non-empty FC. Array elements include `$0`. Buffer too small, or node not on the data tree, returns `IEC_ERR_ARG`.

```c
int iec_node_mms_item(const IecNode *node, char *item, size_t cap);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node. |
| `item` | out | `char *` | Writes the MMS object name; caller buffer. |
| `cap` | in | `size_t` | item byte capacity. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_set_bool"></a>
<details>
<summary><code>iec_node_set_bool</code> — Write a boolean leaf</summary>

Write a boolean leaf.

```c
int iec_node_set_bool(IecNode *node, int value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `value` | in | `int` | Value to write. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_get_bool"></a>
<details>
<summary><code>iec_node_get_bool</code> — Read a boolean leaf</summary>

Read a boolean leaf.

```c
int iec_node_get_bool(const IecNode *node, int *value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `value` | out | `int *` | Writes the current value. Caller provides the variable address. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_set_int"></a>
<details>
<summary><code>iec_node_set_int</code> — Write a signed integer leaf</summary>

Write a signed integer leaf.

```c
int iec_node_set_int(IecNode *node, int32_t value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `value` | in | `int32_t` | Value to write. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_get_int"></a>
<details>
<summary><code>iec_node_get_int</code> — Read a signed integer leaf</summary>

Read a signed integer leaf.

```c
int iec_node_get_int(const IecNode *node, int32_t *value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `value` | out | `int32_t *` | Writes the current value. Caller provides the variable address. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_set_int128"></a>
<details>
<summary><code>iec_node_set_int128</code> — Write an INT128 leaf; be is 16-byte big-endian two's complement</summary>

Write an SCL `INT128` leaf. `be` is 16-byte big-endian two's complement. A leaf that is not 128 bits returns `IEC_ERR_TYPE`. Same C ABI; if another edition does not have this attribute, the leaf does not exist.

```c
int iec_node_set_int128(IecNode *node, const uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | INT128 leaf. |
| `be` | in | `const uint8_t [16]` | 16-byte big-endian two's complement. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_get_int128"></a>
<details>
<summary><code>iec_node_get_int128</code> — Read an INT128 leaf; not 128 bits returns IEC_ERR_TYPE</summary>

Read an SCL `INT128` leaf into a 16-byte big-endian buffer. When substitution is enabled, the substituted value is read.

```c
int iec_node_get_int128(const IecNode *node, uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | INT128 leaf. |
| `be` | out | `uint8_t [16]` | Writes 16-byte big-endian two's complement. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_set_uint128"></a>
<details>
<summary><code>iec_node_set_uint128</code> — Write an INT128U leaf; be is 16-byte unsigned big-endian</summary>

Write an SCL `INT128U` leaf. `be` is 16-byte unsigned big-endian. A leaf that is not 128 bits returns `IEC_ERR_TYPE`.

```c
int iec_node_set_uint128(IecNode *node, const uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | INT128U leaf. |
| `be` | in | `const uint8_t [16]` | 16-byte unsigned big-endian. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_get_uint128"></a>
<details>
<summary><code>iec_node_get_uint128</code> — Read an INT128U leaf; not 128 bits returns IEC_ERR_TYPE</summary>

Read an SCL `INT128U` leaf into a 16-byte big-endian buffer. When substitution is enabled, the substituted value is read.

```c
int iec_node_get_uint128(const IecNode *node, uint8_t be[16]);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | INT128U leaf. |
| `be` | out | `uint8_t [16]` | Writes 16-byte unsigned big-endian. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_set_float"></a>
<details>
<summary><code>iec_node_set_float</code> — Write a float leaf</summary>

Write a float leaf.

```c
int iec_node_set_float(IecNode *node, float value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `value` | in | `float` | Value to write. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_get_float"></a>
<details>
<summary><code>iec_node_get_float</code> — Read a float leaf</summary>

Read a float leaf.

```c
int iec_node_get_float(const IecNode *node, float *value);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `value` | out | `float *` | Writes the current value. Caller provides the variable address. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_set_bitstr"></a>
<details>
<summary><code>iec_node_set_bitstr</code> — Write a bit-string leaf; bit 0 is the first bit sent</summary>

Write a bit-string leaf; bit 0 is the first bit sent.

```c
int iec_node_set_bitstr(IecNode *node, uint32_t bits, int bit_len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `bits` | in | `uint32_t` | Bit string. bit0 is the first bit on the wire. Quality, double-point, OptFlds, and TrgOps all use bit strings. |
| `bit_len` | in/out | `int` | Valid bit-string length. OptFlds is 10, TrgOps is 6, quality is 13. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_get_bitstr"></a>
<details>
<summary><code>iec_node_get_bitstr</code> — Read a bit-string leaf</summary>

Read a bit-string leaf.

```c
int iec_node_get_bitstr(const IecNode *node, uint32_t *bits, int *bit_len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `bits` | out | `uint32_t *` | Bit string. bit0 is the first bit on the wire. Quality, double-point, OptFlds, and TrgOps all use bit strings. |
| `bit_len` | out | `int *` | Valid bit-string length. OptFlds is 10, TrgOps is 6, quality is 13. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_set_bitstr_bytes"></a>
<details>
<summary><code>iec_node_set_bitstr_bytes</code> — Write an arbitrary-length bit string; bit0 is the high bit of the first byte</summary>

Write an arbitrary-length bit string. In `bytes`, bit0 is the high bit of the first byte. At most 8192 bits. Lengths above 32 bits must use this API. SCL `BitString` `count` gives the bit count.

```c
int iec_node_set_bitstr_bytes(IecNode *node, const uint8_t *bytes, int bit_len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Bit-string leaf. Kind mismatch returns IEC_ERR_TYPE. |
| `bytes` | in | `const uint8_t *` | Bit content; bit0 is the high bit of the first byte. |
| `bit_len` | in | `int` | Bit count. Must match when SCL already gives a width. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_get_bitstr_bytes"></a>
<details>
<summary><code>iec_node_get_bitstr_bytes</code> — Read an arbitrary-length bit string into a byte buffer</summary>

Read an arbitrary-length bit string. `dst/cap` hold bytes; `bit_len` writes the bit count. `dst` may be null to query only the bit count.

```c
int iec_node_get_bitstr_bytes(const IecNode *node, uint8_t *dst, size_t cap, int *bit_len);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Bit-string leaf. |
| `dst` | out | `uint8_t *` | Caller buffer; may be null. |
| `cap` | in | `size_t` | Buffer capacity. |
| `bit_len` | out | `int *` | Writes the bit count; may be null. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_set_vis"></a>
<details>
<summary><code>iec_node_set_vis</code> — Write a visible-string leaf (stores only the pointer; caller guarantees lifetime)</summary>

Write a visible-string leaf (stores only the pointer; caller guarantees lifetime).

```c
int iec_node_set_vis(IecNode *node, const char *text);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `text` | in | `const char *` | Visible string. set_vis stores only the pointer; the caller must keep it valid for the lifetime of the model. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_vis"></a>
<details>
<summary><code>iec_node_vis</code> — Read a visible-string leaf</summary>

Read a visible-string leaf.

```c
const char *iec_node_vis(const IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |

**Returns:** Visible-string pointer.

</details>

<a id="fn-iec_node_set_utf8"></a>
<details>
<summary><code>iec_node_set_utf8</code> — Write a Unicode255 leaf</summary>

Accepts only `IEC_KIND_UTF8`. Kind mismatch returns `IEC_ERR_TYPE`.

```c
int iec_node_set_utf8(IecNode *node, const char *text);
```

</details>

<a id="fn-iec_node_get_utf8"></a>
<details>
<summary><code>iec_node_get_utf8</code> — Read a Unicode255 leaf</summary>

```c
int iec_node_get_utf8(const IecNode *node, char *dst, size_t cap);
```

</details>

<a id="fn-iec_node_set_btime"></a>
<details>
<summary><code>iec_node_set_btime</code> — Write EntryTime BinaryTime</summary>

6 bytes: milliseconds of the day + days since 1984-01-01. Accepts only `IEC_KIND_BTIME`.

```c
int iec_node_set_btime(IecNode *node, const uint8_t btime[6]);
```

</details>

<a id="fn-iec_node_get_btime"></a>
<details>
<summary><code>iec_node_get_btime</code> — Read EntryTime BinaryTime</summary>

```c
int iec_node_get_btime(const IecNode *node, uint8_t btime[6]);
```

</details>

<a id="fn-iec_node_set_quality"></a>
<details>
<summary><code>iec_node_set_quality</code> — Write 13-bit quality and sync the sibling bit string named q</summary>

Write 13-bit quality and sync the sibling bit string named q.

```c
int iec_node_set_quality(IecNode *node, uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `quality` | in | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_get_quality"></a>
<details>
<summary><code>iec_node_get_quality</code> — Read 13-bit quality</summary>

Read 13-bit quality.

```c
int iec_node_get_quality(const IecNode *node, uint16_t *quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `quality` | out | `uint16_t *` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_set_qbit"></a>
<details>
<summary><code>iec_node_set_qbit</code> — Set or clear quality bits; non-zero on sets, 0 clears</summary>

Set or clear quality bits; non-zero on sets, 0 clears.

```c
int iec_node_set_qbit(IecNode *node, uint16_t mask, int on);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `mask` | in | `uint16_t` | Quality-bit mask, such as IEC_Q_TEST. |
| `on` | in | `int` | Non-zero sets; 0 clears. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_substitute_bool"></a>
<details>
<summary><code>iec_node_substitute_bool</code> — Substitute a leaf with a boolean; when enabled is non-zero, get returns the substituted value</summary>

Substitute a leaf with a boolean; when enabled is non-zero, get returns the substituted value.

```c
int iec_node_substitute_bool(IecNode *node, int enabled, int value, uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Data node from iec_model_find or child/next/parent. Query APIs return null or 0 on a null pointer. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `value` | in | `int` | Boolean that get_bool reads after substitution is enabled. |
| `quality` | in/out | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_substitute_utc"></a>
<details>
  <summary><code>iec_node_substitute_utc</code> — Substitute a time leaf with Timestamp/EntryTime; get_utc and MMS reads use the substituted value</summary>

Substitute a Timestamp or EntryTime leaf with 8-byte UTC. After enable, `iec_node_get_utc`, MMS reads of process values, and report/GOOSE encoding carry the substituted time; quality carries the source-substituted bit. EntryTime on MMS is still BinaryTime.

```c
int iec_node_substitute_utc(IecNode *node, int enabled, const uint8_t utc[8], uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Timestamp or EntryTime leaf. Kind mismatch returns IEC_ERR_TYPE. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `utc` | in | `const uint8_t[8]` | Required when substitution is enabled; layout is the same as iec_time_from_unix. May be null when disabling. |
| `quality` | in | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_substitute_int64"></a>
<details>
  <summary><code>iec_node_substitute_int64</code> — Substitute an integer leaf with INT64; get_int64 and MMS reads use the substituted value</summary>

Substitute an INT/ENUM leaf with a 64-bit signed integer. A 64-bit leaf writes `sub_i64`; a narrower leaf value must fit the SCL width. After enable, `iec_node_get_int64` and MMS reads of process values use the substituted value.

```c
int iec_node_substitute_int64(IecNode *node, int enabled, int64_t value, uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | INT or ENUM leaf. Kind mismatch returns IEC_ERR_TYPE. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `value` | in | `int64_t` | Value that get_int64 reads after substitution is enabled. |
| `quality` | in | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_substitute_int128"></a>
<details>
  <summary><code>iec_node_substitute_int128</code> — Substitute an integer leaf with INT128; get_int128 and MMS reads use the substituted value</summary>

Substitute an INT128 leaf with 16-byte big-endian two's complement. The process value is unchanged. A leaf that is not 128 bits returns IEC_ERR_TYPE. After enable, `iec_node_get_int128` and MMS reads of process values use the substituted value. `be` may be null when disabling.

```c
int iec_node_substitute_int128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | INT128 leaf. Kind or width mismatch returns IEC_ERR_TYPE. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `be` | in | `const uint8_t[16]` | 16-byte big-endian two's complement. May be null when disabling. |
| `quality` | in | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_substitute_uint64"></a>
<details>
  <summary><code>iec_node_substitute_uint64</code> — Substitute an unsigned leaf with INT64U; get_uint64 and MMS reads use the substituted value</summary>

Substitute a UINT leaf with a 64-bit unsigned integer. A 64-bit leaf writes `sub_u64`; a narrower leaf value must fit the SCL width. After enable, `iec_node_get_uint64` and MMS reads of process values use the substituted value.

```c
int iec_node_substitute_uint64(IecNode *node, int enabled, uint64_t value, uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | UINT leaf. Kind mismatch returns IEC_ERR_TYPE. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `value` | in | `uint64_t` | Value that get_uint64 reads after substitution is enabled. |
| `quality` | in | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_substitute_uint128"></a>
<details>
  <summary><code>iec_node_substitute_uint128</code> — Substitute an unsigned leaf with INT128U; get_uint128 and MMS reads use the substituted value</summary>

Substitute an INT128U leaf with 16-byte unsigned big-endian. The process value is unchanged. A leaf that is not 128 bits returns IEC_ERR_TYPE. After enable, `iec_node_get_uint128` and MMS reads of process values use the substituted value. `be` may be null when disabling.

```c
int iec_node_substitute_uint128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | INT128U leaf. Kind or width mismatch returns IEC_ERR_TYPE. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `be` | in | `const uint8_t[16]` | 16-byte unsigned big-endian. May be null when disabling. |
| `quality` | in | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_substitute_double"></a>
<details>
  <summary><code>iec_node_substitute_double</code> — Substitute a float leaf with FLOAT64; get_double and MMS reads use the substituted value</summary>

Substitute a FLOAT leaf with a double-precision float. A 64-bit leaf writes `sub_d` and encodes with exponent width 11; a 32-bit leaf is stored as float. After enable, `iec_node_get_double` and MMS reads of process values use the substituted value.

```c
int iec_node_substitute_double(IecNode *node, int enabled, double value, uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | FLOAT leaf. Kind mismatch returns IEC_ERR_TYPE. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `value` | in | `double` | Value that get_double reads after substitution is enabled. |
| `quality` | in | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_substitute_octet"></a>
<details>
  <summary><code>iec_node_substitute_octet</code> — Substitute an OctetN leaf with an octet string; get_octet and MMS reads use the substituted value</summary>

Substitute an OctetN / orIdent / Owner leaf with an octet string. When enabled, length cannot exceed SCL `OctetN`. After enable, `iec_node_get_octet` and MMS reads of process values use the substituted content. The C API stores only the pointer; the caller guarantees lifetime. An MMS write of `subVal` copies into the model arena.

```c
int iec_node_substitute_octet(IecNode *node, int enabled, const uint8_t *data, size_t n, uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Octet-string leaf. Kind mismatch returns IEC_ERR_TYPE. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `data` | in | `const uint8_t *` | Substituted content. May be null when n is 0. May be null when disabling. |
| `n` | in | `size_t` | Byte count. Exceeding SCL width returns IEC_ERR_TYPE. |
| `quality` | in | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_substitute_bitstr"></a>
<details>
  <summary><code>iec_node_substitute_bitstr</code> — Substitute a Dbpos/Check/quality leaf with a bit string; get_bitstr and MMS reads use the substituted value</summary>

Substitute a BITSTRING leaf (double-point, Check, Tcmd, general bit string). `bit_len` must match the SCL bit count. After enable, `iec_node_get_bitstr` and MMS reads of process values use the substituted bits. When the quality leaf itself is substituted, `sub_bits` is encoded; when a sibling process value is substituted, quality still carries the source-substituted bit.

```c
int iec_node_substitute_bitstr(IecNode *node, int enabled, uint32_t bits, int bit_len, uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Bit-string leaf. Kind mismatch returns IEC_ERR_TYPE. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `bits` | in | `uint32_t` | Substituted bit string; bit 0 is the first bit sent. |
| `bit_len` | in | `int` | Bit count; must match the leaf SCL width. |
| `quality` | in | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_substitute_bitstr_bytes"></a>
<details>
<summary><code>iec_node_substitute_bitstr_bytes</code> — Substitute a leaf with an arbitrary-length bit string; get_bitstr_bytes and MMS reads use the substituted value</summary>

Substitute a BITSTRING leaf with an arbitrary-length bit string. `bytes` layout is the same as `iec_node_set_bitstr_bytes`. After enable, `iec_node_get_bitstr_bytes` and MMS reads of process values use the substituted bits.

```c
int iec_node_substitute_bitstr_bytes(IecNode *node, int enabled, const uint8_t *bytes, int bit_len,
                                    uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Bit-string leaf. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `bytes` | in | `const uint8_t *` | Substituted bit content. May be null when disabling. |
| `bit_len` | in | `int` | Bit count. |
| `quality` | in | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_substitute_utf8"></a>
<details>
  <summary><code>iec_node_substitute_utf8</code> — Substitute a UTF-8 leaf with Unicode; get vis and MMS reads use the substituted value</summary>

Substitute a Unicode255 leaf with UTF-8 text. A VisibleString leaf returns IEC_ERR_TYPE (use `iec_node_substitute_vis`). After enable, `iec_node_vis` and MMS reads of process values use the substituted text, encoded on the wire as MMSString (0x90).

```c
int iec_node_substitute_utf8(IecNode *node, int enabled, const char *text, uint16_t quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `IecNode *` | Unicode255 leaf. Kind mismatch returns IEC_ERR_TYPE. |
| `enabled` | in | `int` | Non-zero enables; 0 disables. |
| `text` | in | `const char *` | UTF-8 text. May be null when disabling. |
| `quality` | in | `uint16_t` | 13-bit quality; see IEC_Q_*. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_sub_on"></a>
<details>
  <summary><code>iec_node_sub_on</code> — Whether substitution is in effect</summary>

Non-zero means substitution is in effect. A null node returns 0.

```c
int iec_node_sub_on(const IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data leaf. |

**Returns:** 1 substitution in effect; 0 not substituted or null node.

</details>

<a id="fn-iec_node_sub_quality"></a>
<details>
  <summary><code>iec_node_sub_quality</code> — Read substituted quality subQ</summary>

quality writes 13-bit substituted quality.

```c
int iec_node_sub_quality(const IecNode *node, uint16_t *quality);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data leaf. |
| `quality` | out | `uint16_t *` | 13-bit quality. |

**Returns:** IEC_OK(0) on success; negative on failure, see IEC_ERR_*, use iec_strerror.

</details>

<a id="fn-iec_node_saddr"></a>
<details>
  <summary><code>iec_node_saddr</code> — Read sAddr</summary>

Read sAddr loaded from DAI, SDI, or template DA/BDA. If never written, returns an empty string. Do not free.

```c
const char *iec_node_saddr(const IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node. |

**Returns:** sAddr text; empty string if the node is null or never written.

</details>

<a id="fn-iec_node_transient"></a>
<details>
  <summary><code>iec_node_transient</code> — Read SCL transient</summary>

Whether this node or an ancestor data object is marked LNodeType `DO@transient`. After it is marked, a successful GetDataValues resets ST leaves of that object, except quality, timestamp, and select state, back to the default. A null node returns 0.

```c
int iec_node_transient(const IecNode *node);
```

| Parameter | Direction | Type | Description |
|-----------|-----------|------|-------------|
| `node` | in | `const IecNode *` | Data node. |

**Returns:** 1 if marked transient; otherwise 0.

</details>
