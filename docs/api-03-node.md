# 3. 数据节点

[语言 / Language](../README.md) · **中文** | [English](en/api-03-node.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-3">3. 数据节点</h3>

在已找到的节点上读/写布尔、整数、浮点、位串、字符串和品质。改过程值用 `iec_node_set_*`，读用 `iec_node_get_*`。

<a id="fn-iec_node_name"></a>
<details>
<summary><code>iec_node_name</code> — 读节点短名</summary>

读节点短名。

```c
const char *iec_node_name(const IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |

**返回：** 本级名字；node 空则空指针。

</details>

<a id="fn-iec_node_kind"></a>
<details>
<summary><code>iec_node_kind</code> — 读节点数据种类</summary>

读节点数据种类。

```c
int iec_node_kind(const IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |

**返回：** IEC_KIND_*。

</details>

<a id="fn-iec_node_bit_len"></a>
<details>
<summary><code>iec_node_bit_len</code> — 读叶子宽度：整数 SCL 位数，FLOAT64 为 64，位串为位数</summary>

读 SCL 给出的叶子宽度。`INT8`/`INT8U` 为 8，`INT16`/`INT16U` 为 16，`INT24` 为 24，`INT32` 为 32，`INT64`/`INT64U`/`FLOAT64` 为 64；位串为品质 13、双点 2 等。空节点返回 0。

```c
int iec_node_bit_len(const IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。 |

**返回：** 位数；空节点为 0。

</details>

<a id="fn-iec_node_vis_max"></a>
<details>
<summary><code>iec_node_vis_max</code> — 读可见字符串/Unicode 最大字节数</summary>

读 SCL 给出的可见字符串上限。`VisString32` 为 32，`VisString64` 为 64，`VisString129` 为 129，`Currency` 为 3，`ObjRef` 为 129，`Unicode255` 为 255。不是这类叶子或空节点返回 0。超出上限的写入会被类型拒绝。

```c
int iec_node_vis_max(const IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。 |

**返回：** 最大字节数；空或不适用为 0。

</details>

<a id="fn-iec_node_octet_max"></a>
<details>
<summary><code>iec_node_octet_max</code> — 读八位组最大字节数（Octet64 为 64）</summary>

读 SCL `bType` 给出的八位组上限。`Octet8` 为 8，`Octet64` 为 64，`MAC`/`Octet6` 为 6，`EntryID` 为 8。不是八位组叶子或空节点返回 0。超出上限的 `iec_node_set_octet` / MMS 写入会被类型拒绝。MMS 写 `MAC`/`EntryID`/`Octet6` 时还必须刚好这么长。

```c
int iec_node_octet_max(const IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。 |

**返回：** 最大字节数；空或不适用为 0。

</details>

<a id="fn-iec_node_fc"></a>
<details>
<summary><code>iec_node_fc</code> — 读节点功能约束两字母</summary>

读节点功能约束两字母。

```c
const char *iec_node_fc(const IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |

**返回：** 功能约束字符串如 ST。

</details>

<a id="fn-iec_node_child"></a>
<details>
<summary><code>iec_node_child</code> — 取第一个子节点</summary>

取第一个子节点。

```c
IecNode *iec_node_child(IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |

**返回：** 第一个子节点，没有则 NULL。

</details>

<a id="fn-iec_node_child_count"></a>
<details>
<summary><code>iec_node_child_count</code> — 读直接子节点个数</summary>

数这一层的直接子节点。结构、数组、逻辑节点都适用。SCL `count="4"` 的数组返回 4。空节点返回 0。

```c
int iec_node_child_count(const IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。 |

**返回：** 子节点个数；空节点为 0。

</details>

<a id="fn-iec_node_child_at"></a>
<details>
<summary><code>iec_node_child_at</code> — 取第 index 个直接子节点，从 0 起</summary>

按兄弟顺序取子节点。数组元素名为 `"0"`、`"1"`…，与 `iec_model_find(..., "….cVal.0")` 是同一个节点。越界或 `node` 为空返回 NULL。

```c
IecNode *iec_node_child_at(IecNode *node, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。 |
| `index` | 入 | `int` | 下标，从 0 起。 |

**返回：** 子节点；越界或空为 NULL。

</details>

<a id="fn-iec_node_child_named"></a>
<details>
<summary><code>iec_node_child_named</code> — 按短名找直接子节点</summary>

只比这一层的短名，不走路经。数组元素名为 `"0"`、`"1"`…。找不到、父节点为空或名字为空返回 NULL。整条引用仍用 `iec_model_find`。

```c
IecNode *iec_node_child_named(IecNode *parent, const char *name);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `parent` | 入 | `IecNode *` | 父节点。 |
| `name` | 入 | `const char *` | 这一级短名，如 `stVal`、`0`。 |

**返回：** 子节点；找不到或参数空为 NULL。

</details>

<a id="fn-iec_node_next"></a>
<details>
<summary><code>iec_node_next</code> — 取下一兄弟节点</summary>

取下一兄弟节点。

```c
IecNode *iec_node_next(IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |

**返回：** 下一兄弟，没有则 NULL。

</details>

<a id="fn-iec_node_parent"></a>
<details>
<summary><code>iec_node_parent</code> — 取父节点</summary>

取父节点。

```c
IecNode *iec_node_parent(IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |

**返回：** 父节点，根则 NULL。

</details>

<a id="fn-iec_node_obj_ref"></a>
<details>
<summary><code>iec_node_obj_ref</code> — 拼出 domain/LN.DO.DA，与 iec_model_find 互逆</summary>

从节点往上走到逻辑节点，拼成 `DEMOLD0/GGIO1.Ind1.stVal` 这种引用。数组元素带 `.0`。缓冲不够或节点不在模型里返回 `IEC_ERR_ARG`。

```c
int iec_node_obj_ref(IecNode *node, char *dst, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点。 |
| `dst` | 出 | `char *` | 写出引用，调用方缓冲。 |
| `cap` | 入 | `size_t` | dst 字节容量。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_mms_item"></a>
<details>
<summary><code>iec_node_mms_item</code> — 拼出 LN$FC$DO$DA，给 MMS 对象名</summary>

从节点往上走到逻辑节点，拼成 `GGIO1$ST$Ind1$stVal`。功能约束取最近一层非空 FC。数组元素带 `$0`。缓冲不够或不是数据树上的节点返回 `IEC_ERR_ARG`。

```c
int iec_node_mms_item(const IecNode *node, char *item, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点。 |
| `item` | 出 | `char *` | 写出 MMS 对象名，调用方缓冲。 |
| `cap` | 入 | `size_t` | item 字节容量。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_set_bool"></a>
<details>
<summary><code>iec_node_set_bool</code> — 写布尔叶子</summary>

写布尔叶子。

```c
int iec_node_set_bool(IecNode *node, int value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `value` | 入 | `int` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_get_bool"></a>
<details>
<summary><code>iec_node_get_bool</code> — 读布尔叶子</summary>

读布尔叶子。

```c
int iec_node_get_bool(const IecNode *node, int *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `value` | 出 | `int *` | 写出当前值。调用方提供变量地址。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_set_int"></a>
<details>
<summary><code>iec_node_set_int</code> — 写有符号整数叶子</summary>

写有符号整数叶子。

```c
int iec_node_set_int(IecNode *node, int32_t value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `value` | 入 | `int32_t` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_get_int"></a>
<details>
<summary><code>iec_node_get_int</code> — 读有符号整数叶子</summary>

读有符号整数叶子。

```c
int iec_node_get_int(const IecNode *node, int32_t *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `value` | 出 | `int32_t *` | 写出当前值。调用方提供变量地址。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_set_int128"></a>
<details>
<summary><code>iec_node_set_int128</code> — 写 INT128 叶子；be 为 16 字节大端补码</summary>

写 SCL `INT128` 叶子。`be` 为 16 字节大端二进制补码。非 128 位叶子返回 `IEC_ERR_TYPE`。同一 C ABI，其它版本档没有该属性时叶子不存在。

```c
int iec_node_set_int128(IecNode *node, const uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | INT128 叶子。 |
| `be` | 入 | `const uint8_t [16]` | 16 字节大端补码。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_get_int128"></a>
<details>
<summary><code>iec_node_get_int128</code> — 读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE</summary>

读 SCL `INT128` 叶子到 16 字节大端缓冲。取代使能时读取代值。

```c
int iec_node_get_int128(const IecNode *node, uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | INT128 叶子。 |
| `be` | 出 | `uint8_t [16]` | 写出 16 字节大端补码。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_set_uint128"></a>
<details>
<summary><code>iec_node_set_uint128</code> — 写 INT128U 叶子；be 为 16 字节无符号大端</summary>

写 SCL `INT128U` 叶子。`be` 为 16 字节无符号大端。非 128 位叶子返回 `IEC_ERR_TYPE`。

```c
int iec_node_set_uint128(IecNode *node, const uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | INT128U 叶子。 |
| `be` | 入 | `const uint8_t [16]` | 16 字节无符号大端。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_get_uint128"></a>
<details>
<summary><code>iec_node_get_uint128</code> — 读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE</summary>

读 SCL `INT128U` 叶子到 16 字节大端缓冲。取代使能时读取代值。

```c
int iec_node_get_uint128(const IecNode *node, uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | INT128U 叶子。 |
| `be` | 出 | `uint8_t [16]` | 写出 16 字节无符号大端。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_set_float"></a>
<details>
<summary><code>iec_node_set_float</code> — 写浮点叶子</summary>

写浮点叶子。

```c
int iec_node_set_float(IecNode *node, float value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `value` | 入 | `float` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_get_float"></a>
<details>
<summary><code>iec_node_get_float</code> — 读浮点叶子</summary>

读浮点叶子。

```c
int iec_node_get_float(const IecNode *node, float *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `value` | 出 | `float *` | 写出当前值。调用方提供变量地址。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_set_bitstr"></a>
<details>
<summary><code>iec_node_set_bitstr</code> — 写位串叶子；bit 0 是第一个发出去的位</summary>

写位串叶子；bit 0 是第一个发出去的位。

```c
int iec_node_set_bitstr(IecNode *node, uint32_t bits, int bit_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `bits` | 入 | `uint32_t` | 位串。bit0 是报文第一位。品质、双点、OptFlds、TrgOps 都走位串。 |
| `bit_len` | 入/出 | `int` | 位串有效位数。OptFlds 为 10，TrgOps 为 6，品质为 13。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_get_bitstr"></a>
<details>
<summary><code>iec_node_get_bitstr</code> — 读位串叶子</summary>

读位串叶子。

```c
int iec_node_get_bitstr(const IecNode *node, uint32_t *bits, int *bit_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `bits` | 出 | `uint32_t *` | 位串。bit0 是报文第一位。品质、双点、OptFlds、TrgOps 都走位串。 |
| `bit_len` | 出 | `int *` | 位串有效位数。OptFlds 为 10，TrgOps 为 6，品质为 13。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_set_bitstr_bytes"></a>
<details>
<summary><code>iec_node_set_bitstr_bytes</code> — 写任意长度位串；bit0 在第一字节最高位</summary>

写任意长度位串。`bytes` 的 bit0 在第一字节最高位。最长 8192 位。超过 32 位须用本接口。SCL `BitString` 的 `count` 给出位数。

```c
int iec_node_set_bitstr_bytes(IecNode *node, const uint8_t *bytes, int bit_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 位串叶子。种类不符返回 IEC_ERR_TYPE。 |
| `bytes` | 入 | `const uint8_t *` | 位内容，bit0 在第一字节最高位。 |
| `bit_len` | 入 | `int` | 位数。SCL 已给出宽度时须一致。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_get_bitstr_bytes"></a>
<details>
<summary><code>iec_node_get_bitstr_bytes</code> — 读任意长度位串到字节缓冲</summary>

读任意长度位串。`dst/cap` 装字节；`bit_len` 写出位数。`dst` 可空，只问位数。

```c
int iec_node_get_bitstr_bytes(const IecNode *node, uint8_t *dst, size_t cap, int *bit_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 位串叶子。 |
| `dst` | 出 | `uint8_t *` | 调用方缓冲，可空。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |
| `bit_len` | 出 | `int *` | 写出位数，可空。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_set_vis"></a>
<details>
<summary><code>iec_node_set_vis</code> — 写可见字符串叶子（只保存指针，调用方保证寿命）</summary>

写可见字符串叶子（只保存指针，调用方保证寿命）。

```c
int iec_node_set_vis(IecNode *node, const char *text);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `text` | 入 | `const char *` | 可见字符串。set_vis 只保存指针，调用方须保证模型存活期间有效。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_vis"></a>
<details>
<summary><code>iec_node_vis</code> — 读可见字符串叶子</summary>

读可见字符串叶子。

```c
const char *iec_node_vis(const IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |

**返回：** 可见字符串指针。

</details>

<a id="fn-iec_node_set_utf8"></a>
<details>
<summary><code>iec_node_set_utf8</code> — 写 Unicode255 叶子</summary>

只接受 `IEC_KIND_UTF8`。种类不符返回 `IEC_ERR_TYPE`。

```c
int iec_node_set_utf8(IecNode *node, const char *text);
```

</details>

<a id="fn-iec_node_get_utf8"></a>
<details>
<summary><code>iec_node_get_utf8</code> — 读 Unicode255 叶子</summary>

```c
int iec_node_get_utf8(const IecNode *node, char *dst, size_t cap);
```

</details>

<a id="fn-iec_node_set_btime"></a>
<details>
<summary><code>iec_node_set_btime</code> — 写 EntryTime BinaryTime</summary>

6 字节：当天毫秒 + 自 1984-01-01 的天数。只接受 `IEC_KIND_BTIME`。

```c
int iec_node_set_btime(IecNode *node, const uint8_t btime[6]);
```

</details>

<a id="fn-iec_node_get_btime"></a>
<details>
<summary><code>iec_node_get_btime</code> — 读 EntryTime BinaryTime</summary>

```c
int iec_node_get_btime(const IecNode *node, uint8_t btime[6]);
```

</details>

<a id="fn-iec_node_set_quality"></a>
<details>
<summary><code>iec_node_set_quality</code> — 写 13 位品质，并同步同级名为 q 的位串</summary>

写 13 位品质，并同步同级名为 q 的位串。

```c
int iec_node_set_quality(IecNode *node, uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `quality` | 入 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_get_quality"></a>
<details>
<summary><code>iec_node_get_quality</code> — 读 13 位品质</summary>

读 13 位品质。

```c
int iec_node_get_quality(const IecNode *node, uint16_t *quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `quality` | 出 | `uint16_t *` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_set_qbit"></a>
<details>
<summary><code>iec_node_set_qbit</code> — 置或清品质位；on 非 0 置位，0 清位</summary>

置或清品质位；on 非 0 置位，0 清位。

```c
int iec_node_set_qbit(IecNode *node, uint16_t mask, int on);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `mask` | 入 | `uint16_t` | 品质位掩码，如 IEC_Q_TEST。 |
| `on` | 入 | `int` | 非 0 置位，0 清位。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_substitute_bool"></a>
<details>
<summary><code>iec_node_substitute_bool</code> — 用布尔值取代叶子；enabled 非 0 时 get 返回取代值</summary>

用布尔值取代叶子；enabled 非 0 时 get 返回取代值。

```c
int iec_node_substitute_bool(IecNode *node, int enabled, int value, uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 数据节点，由 iec_model_find 或 child/next/parent 得到。空指针时查询类接口返回空或 0。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `value` | 入 | `int` | 取代使能后 get_bool 读到的布尔值。 |
| `quality` | 入/出 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_substitute_utc"></a>
<details>
  <summary><code>iec_node_substitute_utc</code> — 用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值</summary>

用 8 字节 UTC 取代 Timestamp 或 EntryTime 叶子。使能后 `iec_node_get_utc`、MMS 读过程值、报告/GOOSE 编码都带取代时间；品质带来源取代位。EntryTime 在 MMS 上仍是 BinaryTime。

```c
int iec_node_substitute_utc(IecNode *node, int enabled, const uint8_t utc[8], uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | Timestamp 或 EntryTime 叶子。种类不符返回 IEC_ERR_TYPE。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `utc` | 入 | `const uint8_t[8]` | 取代使能时必填，布局同 iec_time_from_unix。关闭时可空。 |
| `quality` | 入 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_substitute_int64"></a>
<details>
  <summary><code>iec_node_substitute_int64</code> — 用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值</summary>

用 64 位有符号整数取代 INT/ENUM 叶子。64 位叶子写入 `sub_i64`；较窄叶子值须落在 SCL 宽度内。使能后 `iec_node_get_int64` 与 MMS 读过程值走取代值。

```c
int iec_node_substitute_int64(IecNode *node, int enabled, int64_t value, uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | INT 或 ENUM 叶子。种类不符返回 IEC_ERR_TYPE。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `value` | 入 | `int64_t` | 取代使能后 get_int64 读到的值。 |
| `quality` | 入 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_substitute_int128"></a>
<details>
  <summary><code>iec_node_substitute_int128</code> — 用 INT128 取代整数叶子；get_int128 与 MMS 读走取代值</summary>

用 16 字节大端补码取代 INT128 叶子。过程值不变。非 128 位叶子返回 IEC_ERR_TYPE。使能后 `iec_node_get_int128` 与 MMS 读过程值走取代值。关闭时 `be` 可空。

```c
int iec_node_substitute_int128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | INT128 叶子。种类或宽度不符返回 IEC_ERR_TYPE。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `be` | 入 | `const uint8_t[16]` | 16 字节大端补码。关闭时可空。 |
| `quality` | 入 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_substitute_uint64"></a>
<details>
  <summary><code>iec_node_substitute_uint64</code> — 用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值</summary>

用 64 位无符号整数取代 UINT 叶子。64 位叶子写入 `sub_u64`；较窄叶子值须落在 SCL 宽度内。使能后 `iec_node_get_uint64` 与 MMS 读过程值走取代值。

```c
int iec_node_substitute_uint64(IecNode *node, int enabled, uint64_t value, uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | UINT 叶子。种类不符返回 IEC_ERR_TYPE。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `value` | 入 | `uint64_t` | 取代使能后 get_uint64 读到的值。 |
| `quality` | 入 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_substitute_uint128"></a>
<details>
  <summary><code>iec_node_substitute_uint128</code> — 用 INT128U 取代无符号叶子；get_uint128 与 MMS 读走取代值</summary>

用 16 字节无符号大端取代 INT128U 叶子。过程值不变。非 128 位叶子返回 IEC_ERR_TYPE。使能后 `iec_node_get_uint128` 与 MMS 读过程值走取代值。关闭时 `be` 可空。

```c
int iec_node_substitute_uint128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | INT128U 叶子。种类或宽度不符返回 IEC_ERR_TYPE。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `be` | 入 | `const uint8_t[16]` | 16 字节无符号大端。关闭时可空。 |
| `quality` | 入 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_substitute_double"></a>
<details>
  <summary><code>iec_node_substitute_double</code> — 用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值</summary>

用双精度浮点取代 FLOAT 叶子。64 位叶子写入 `sub_d` 并按指数宽度 11 编码；32 位叶子按 float 存。使能后 `iec_node_get_double` 与 MMS 读过程值走取代值。

```c
int iec_node_substitute_double(IecNode *node, int enabled, double value, uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | FLOAT 叶子。种类不符返回 IEC_ERR_TYPE。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `value` | 入 | `double` | 取代使能后 get_double 读到的值。 |
| `quality` | 入 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_substitute_octet"></a>
<details>
  <summary><code>iec_node_substitute_octet</code> — 用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值</summary>

用八位组取代 OctetN / orIdent / Owner 叶子。使能时长度不能超过 SCL `OctetN`。使能后 `iec_node_get_octet` 与 MMS 读过程值走取代内容。C API 只保存指针，调用方保证寿命；MMS 写 `subVal` 会复制进模型 arena。

```c
int iec_node_substitute_octet(IecNode *node, int enabled, const uint8_t *data, size_t n, uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 八位组叶子。种类不符返回 IEC_ERR_TYPE。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `data` | 入 | `const uint8_t *` | 取代内容。n 为 0 时可空。关闭时可空。 |
| `n` | 入 | `size_t` | 字节数。超过 SCL 宽度返回 IEC_ERR_TYPE。 |
| `quality` | 入 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_substitute_bitstr"></a>
<details>
  <summary><code>iec_node_substitute_bitstr</code> — 用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值</summary>

用位串取代 BITSTRING 叶子（双点、Check、Tcmd、一般位串）。`bit_len` 须与 SCL 位数一致。使能后 `iec_node_get_bitstr` 与 MMS 读过程值走取代位。品质叶子自身被取代时编码 `sub_bits`；同级过程值被取代时仍给品质带来源取代位。

```c
int iec_node_substitute_bitstr(IecNode *node, int enabled, uint32_t bits, int bit_len, uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 位串叶子。种类不符返回 IEC_ERR_TYPE。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `bits` | 入 | `uint32_t` | 取代位串，bit 0 是第一个发出去的位。 |
| `bit_len` | 入 | `int` | 位数，须与叶子 SCL 宽度一致。 |
| `quality` | 入 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_substitute_bitstr_bytes"></a>
<details>
<summary><code>iec_node_substitute_bitstr_bytes</code> — 用任意长度位串取代叶子；get_bitstr_bytes 与 MMS 读走取代值</summary>

用任意长度位串取代 BITSTRING 叶子。`bytes` 排法同 `iec_node_set_bitstr_bytes`。使能后 `iec_node_get_bitstr_bytes` 与 MMS 读过程值走取代位。

```c
int iec_node_substitute_bitstr_bytes(IecNode *node, int enabled, const uint8_t *bytes, int bit_len,
                                    uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | 位串叶子。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `bytes` | 入 | `const uint8_t *` | 取代位内容。关闭时可空。 |
| `bit_len` | 入 | `int` | 位数。 |
| `quality` | 入 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_substitute_utf8"></a>
<details>
  <summary><code>iec_node_substitute_utf8</code> — 用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值</summary>

用 UTF-8 文本取代 Unicode255 叶子。VisibleString 叶子返回 IEC_ERR_TYPE（请用 `iec_node_substitute_vis`）。使能后 `iec_node_vis` 与 MMS 读过程值走取代文本，线上编成 MMSString（0x90）。

```c
int iec_node_substitute_utf8(IecNode *node, int enabled, const char *text, uint16_t quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `IecNode *` | Unicode255 叶子。种类不符返回 IEC_ERR_TYPE。 |
| `enabled` | 入 | `int` | 非 0 使能，0 关闭。 |
| `text` | 入 | `const char *` | UTF-8 文本。关闭时可空。 |
| `quality` | 入 | `uint16_t` | 13 位品质，见 IEC_Q_*。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_sub_on"></a>
<details>
  <summary><code>iec_node_sub_on</code> — 取代是否生效</summary>

非 0 表示取代生效。空节点返回 0。

```c
int iec_node_sub_on(const IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据叶子。 |

**返回：** 1 取代生效，0 未取代或空节点。

</details>

<a id="fn-iec_node_sub_quality"></a>
<details>
  <summary><code>iec_node_sub_quality</code> — 读取代品质 subQ</summary>

quality 写出 13 位取代品质。

```c
int iec_node_sub_quality(const IecNode *node, uint16_t *quality);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据叶子。 |
| `quality` | 出 | `uint16_t *` | 13 位品质。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_node_saddr"></a>
<details>
  <summary><code>iec_node_saddr</code> — 读 sAddr</summary>

读 DAI、SDI 或模板 DA/BDA 装入的 sAddr。没写过返回空串。不要释放。

```c
const char *iec_node_saddr(const IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点。 |

**返回：** sAddr 文本；空节点或没写过返回空串。

</details>

<a id="fn-iec_node_transient"></a>
<details>
  <summary><code>iec_node_transient</code> — 读 SCL transient</summary>

该节点或其祖先数据对象是否标了 LNodeType `DO@transient`。标了之后，成功的 GetDataValues 会把该对象除品质、时标、选择状态以外的 ST 叶子清回缺省。空节点返回 0。

```c
int iec_node_transient(const IecNode *node);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `node` | 入 | `const IecNode *` | 数据节点。 |

**返回：** 标了 transient 返回 1，否则 0。

</details>
