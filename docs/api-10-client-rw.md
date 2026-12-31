# 10. 客户端·叶子读写与遥控

[语言 / Language](../README.md) · **中文** | [English](en/api-10-client-rw.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-10">10. 客户端·叶子读写与遥控</h3>

主站按种类读/写一个数据叶子，以及选择/执行/取消遥控。数据集、控制块不在这组。

<a id="fn-iec_client_read_bool"></a>
<details>
<summary><code>iec_client_read_bool</code> — 读 MMS 布尔叶子</summary>

读 MMS 布尔叶子。`domain`/`item` 不能空，且只能是 ISO 646 可打印字符。只解码这一次读响应里的布尔叶子，结构或数组整段失败。读应答服务体只能带访问结果列表。成功 AccessResult 必须是 MMS Data 标签。

```c
int iec_client_read_bool(IecClient *client, const char *domain, const char *item, int *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `value` | 出 | `int *` | 写出当前值。调用方提供变量地址。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_bool"></a>
<details>
<summary><code>iec_client_write_bool</code> — 写 MMS 布尔叶子</summary>

写 MMS 布尔叶子。`domain`/`item` 只能是 ISO 646 可打印字符。写成功时响应必须带 Write-Response 成功项。写应答服务体只能带写结果。

```c
int iec_client_write_bool(IecClient *client, const char *domain, const char *item, int value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `value` | 入 | `int` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_float"></a>
<details>
<summary><code>iec_client_read_float</code> — 读 MMS 浮点叶子</summary>

读 MMS 浮点叶子。

```c
int iec_client_read_float(IecClient *client, const char *domain, const char *item, float *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `value` | 出 | `float *` | 写出当前值。调用方提供变量地址。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_float"></a>
<details>
<summary><code>iec_client_write_float</code> — 写 MMS 浮点叶子</summary>

写 MMS 浮点叶子。

```c
int iec_client_write_float(IecClient *client, const char *domain, const char *item, float value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `value` | 入 | `float` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_double"></a>
<details>
<summary><code>iec_client_read_double</code> — 读 MMS FLOAT64 叶子；32 位浮点会提升成 double</summary>

读 64 位浮点叶子。若对端回的是 32 位浮点，会提升成 double。

```c
int iec_client_read_double(IecClient *client, const char *domain, const char *item, double *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | MMS 对象名，如 `GGIO1$MX$AnIn3$mag`。 |
| `value` | 出 | `double *` | 写出当前值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_double"></a>
<details>
<summary><code>iec_client_write_double</code> — 写 MMS FLOAT64 叶子</summary>

按 64 位 MMS 浮点写叶子。装置侧对应 SCL `bType="FLOAT64"`。

```c
int iec_client_write_double(IecClient *client, const char *domain, const char *item, double value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | MMS 对象名，如 `GGIO1$MX$AnIn3$mag`。 |
| `value` | 入 | `double` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；种类不是 64 位浮点则失败。

</details>

<a id="fn-iec_client_read_uint"></a>
<details>
<summary><code>iec_client_read_uint</code> — 读 MMS 无符号整数叶子</summary>

读 MMS 无符号整数叶子。

```c
int iec_client_read_uint(IecClient *client, const char *domain, const char *item, uint32_t *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `value` | 出 | `uint32_t *` | 写出当前值。调用方提供变量地址。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_uint"></a>
<details>
<summary><code>iec_client_write_uint</code> — 写 MMS 无符号整数叶子</summary>

写 MMS 无符号整数叶子。

```c
int iec_client_write_uint(IecClient *client, const char *domain, const char *item, uint32_t value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `value` | 入 | `uint32_t` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_uint64"></a>
<details>
<summary><code>iec_client_read_uint64</code> — 读 INT64U；较短 Unsigned 会提升成 uint64</summary>

读 SCL `INT64U` 叶子。32 位 Unsigned 会提升成 `uint64_t`。

```c
int iec_client_read_uint64(IecClient *client, const char *domain, const char *item, uint64_t *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | MMS 对象名，如 GGIO1$SP$UInt64$setVal。 |
| `value` | 出 | `uint64_t *` | 写出当前值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_uint64"></a>
<details>
<summary><code>iec_client_write_uint64</code> — 写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝</summary>

把无符号 64 位整数写入 `INT64U` 叶子，按 MMS Unsigned 最短大端编码。值超出 `uint32` 范围时，写到 `INT32U` 叶子会类型拒绝。

```c
int iec_client_write_uint64(IecClient *client, const char *domain, const char *item, uint64_t value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | MMS 对象名。 |
| `value` | 入 | `uint64_t` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_uint128"></a>
<details>
<summary><code>iec_client_read_uint128</code> — 读 INT128U；较短 Unsigned 会零扩展成 16 字节</summary>

读 SCL `INT128U` 叶子。较短 MMS Unsigned 会高位补 0 到 16 字节。

```c
int iec_client_read_uint128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | MMS 对象名，如 GGIO1$SP$UInt128$setVal。 |
| `be` | 出 | `uint8_t [16]` | 写出 16 字节无符号大端。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_uint128"></a>
<details>
<summary><code>iec_client_write_uint128</code> — 写 INT128U；超过目标叶子宽度会被拒绝</summary>

把 16 字节无符号大端按最短 BER Unsigned 写入。写到 INT64U/INT32U 叶子时，若编码超过该宽度会被类型拒绝。

```c
int iec_client_write_uint128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | MMS 对象名。 |
| `be` | 入 | `const uint8_t [16]` | 16 字节无符号大端。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_int"></a>
<details>
<summary><code>iec_client_read_int</code> — 读 MMS 有符号整数叶子</summary>

读 MMS 有符号整数叶子。成功 AccessResult 必须是 MMS Data 标签。

```c
int iec_client_read_int(IecClient *client, const char *domain, const char *item, int32_t *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `value` | 出 | `int32_t *` | 写出当前值。调用方提供变量地址。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_int"></a>
<details>
<summary><code>iec_client_write_int</code> — 写 MMS 有符号整数叶子</summary>

写 MMS 有符号整数叶子。

```c
int iec_client_write_int(IecClient *client, const char *domain, const char *item, int32_t value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `value` | 入 | `int32_t` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_int64"></a>
<details>
<summary><code>iec_client_read_int64</code> — 读 INT64；较短 INTEGER 会提升成 int64</summary>

读 SCL `INT64` 叶子。32 位 INTEGER 会提升成 `int64_t`。

```c
int iec_client_read_int64(IecClient *client, const char *domain, const char *item, int64_t *value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | MMS 对象名，如 GGIO1$SP$Int64$setVal。 |
| `value` | 出 | `int64_t *` | 写出当前值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_int64"></a>
<details>
<summary><code>iec_client_write_int64</code> — 写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝</summary>

把有符号 64 位整数写入 `INT64` 叶子，按 MMS INTEGER 最短大端编码。值超出 `int32` 范围时，写到 `INT32` 叶子会类型拒绝。

```c
int iec_client_write_int64(IecClient *client, const char *domain, const char *item, int64_t value);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | MMS 对象名。 |
| `value` | 入 | `int64_t` | 要写入的值。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_int128"></a>
<details>
<summary><code>iec_client_read_int128</code> — 读 INT128；较短 INTEGER 会符号扩展成 16 字节</summary>

读 SCL `INT128` 叶子。较短 MMS INTEGER 会按符号位扩展到 16 字节。

```c
int iec_client_read_int128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | MMS 对象名，如 GGIO1$SP$Int128$setVal。 |
| `be` | 出 | `uint8_t [16]` | 写出 16 字节大端补码。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_int128"></a>
<details>
<summary><code>iec_client_write_int128</code> — 写 INT128；超过目标叶子宽度会被拒绝</summary>

把 16 字节大端补码按最短 BER INTEGER 写入。写到 INT64/INT32 叶子时，若编码超过该宽度会被类型拒绝。

```c
int iec_client_write_int128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | MMS 对象名。 |
| `be` | 入 | `const uint8_t [16]` | 16 字节大端补码。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_control"></a>
<details>
<summary><code>iec_client_write_control</code> — 写控制结构（控制值、来源、序号、时标、试验、检查）</summary>

写控制结构（控制值、来源、序号、时标、试验、检查）。ctlNum 只能是 0 到 255。Check 只能是同期和联锁两位。

```c
int iec_client_write_control(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `ctl_val` | 入 | `int` | 布尔控制值 ctlVal。 |
| `ctl_num` | 入 | `uint32_t` | 控制序号 ctlNum。 |
| `test` | 入 | `int` | 非 0 表示测试：控制不改过程状态。 |
| `check` | 入 | `int` | Check。bit0=IEC_CHK_SYNCHRO 同期，bit1=IEC_CHK_INTERLOCK 联锁。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_select"></a>
<details>
<summary><code>iec_client_select</code> — 普通选择：读选择对象引用；空引用表示选不上</summary>

普通选择：读选择对象引用；空引用表示选不上。成功时引用写成 domain/LN$CO$DO。

```c
int iec_client_select(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | 控制对象或已带 `$SBO`/`$SBOw`/`$Oper`/`$Cancel`。 |
| `dst` | 出 | `char *` | 对象引用，如 `DEMOLD0/CSWI1$CO$Pos`。 |
| `cap` | 入 | `size_t` | dst 容量。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_select_with_value"></a>
<details>
<summary><code>iec_client_select_with_value</code> — 带值选择：把控制值写进选择结构</summary>

带值选择：把控制值写进选择结构。

```c
int iec_client_select_with_value(IecClient *client, const char *domain, const char *item,
                                 int ctl_val, uint32_t ctl_num, int test, int check);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | 控制对象，如 `CSWI1$CO$Pos` 或 `…$Oper`。 |
| `ctl_val` | 入 | `int` | 布尔 ctlVal，随后 Operate 必须相同。 |
| `ctl_num` | 入 | `uint32_t` | 控制序号 ctlNum。 |
| `test` | 入 | `int` | 非 0 测试。 |
| `check` | 入 | `int` | Check。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_operate"></a>
<details>
<summary><code>iec_client_operate</code> — 执行控制：写操作结构并改过程状态</summary>

执行控制：写操作结构并改过程状态。

```c
int iec_client_operate(IecClient *client, const char *domain, const char *item, int ctl_val,
                       uint32_t ctl_num, int test, int check);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | 控制对象或已带 `$Oper`/`$SBOw`/`$Cancel`。 |
| `ctl_val` | 入 | `int` | 布尔 ctlVal。 |
| `ctl_num` | 入 | `uint32_t` | 控制序号 ctlNum。 |
| `test` | 入 | `int` | 非 0 测试。 |
| `check` | 入 | `int` | Check。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_control_cancel"></a>
<details>
<summary><code>iec_client_control_cancel</code> — 取消控制：解除当前选择</summary>

取消控制：解除当前选择。

```c
int iec_client_control_cancel(IecClient *client, const char *domain, const char *item, int ctl_val,
                              uint32_t ctl_num, int test, int check);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | 控制对象或已带 `$Oper`/`$SBOw`/`$Cancel`。 |
| `ctl_val` | 入 | `int` | 布尔 ctlVal。 |
| `ctl_num` | 入 | `uint32_t` | 控制序号 ctlNum。 |
| `test` | 入 | `int` | 非 0 测试。 |
| `check` | 入 | `int` | Check。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_control_tm"></a>
<details>
<summary><code>iec_client_write_control_tm</code> — 定时控制：写带执行时刻的控制结构，到点才改状态</summary>

定时控制：写带执行时刻的控制结构，到点才改状态。增强安全的 CommandTermination 也等到点执行后再发。

```c
int iec_client_write_control_tm(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `ctl_val` | 入 | `int` | 布尔控制值 ctlVal。 |
| `ctl_num` | 入 | `uint32_t` | 控制序号 ctlNum。 |
| `test` | 入 | `int` | 非 0 表示测试：控制不改过程状态。 |
| `check` | 入 | `int` | Check。bit0=IEC_CHK_SYNCHRO 同期，bit1=IEC_CHK_INTERLOCK 联锁。 |
| `oper_tm` | 入 | `const uint8_t [8]` | TimeActivatedOperate 的激活时刻，8 字节 UTC。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_time_operate"></a>
<details>
<summary><code>iec_client_time_operate</code> — 定时执行：改成操作结构再写执行时刻，到点才改状态</summary>

定时执行：改成操作结构再写执行时刻，到点才改状态。增强安全的 CommandTermination 也等到点执行后再发。

```c
int iec_client_time_operate(IecClient *client, const char *domain, const char *item, int ctl_val,
                            uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | 控制对象或已带 `$Oper`/`$SBOw`/`$Cancel`。 |
| `ctl_val` | 入 | `int` | 布尔 ctlVal。 |
| `ctl_num` | 入 | `uint32_t` | 控制序号 ctlNum。 |
| `test` | 入 | `int` | 非 0 测试。 |
| `check` | 入 | `int` | Check。 |
| `oper_tm` | 入 | `const uint8_t [8]` | 激活时刻，8 字节 UTC。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_control_note"></a>
<details>
<summary><code>iec_client_control_note</code> — 取出最近一次控制捎带的失败原因或成功结束通知</summary>

取出最近一次控制捎带的失败原因或成功结束通知。

```c
int iec_client_control_note(const IecClient *client, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `const IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_parse_control_note"></a>
<details>
<summary><code>iec_parse_control_note</code> — 解开控制信息报告：失败原因或成功结束通知</summary>

解开控制信息报告：失败原因或成功结束通知。字段缺失、orIdent 装不下、orCat 不在 0 到 8、Error 不在 0 到 3、AddCause 不在 0 到 27、ctlNum 超过 255、对象引用空或非 ISO 646、或报文半截时失败。LastApplError 结构后面不能再夹别的项。装置发出的 CntrlObj 写成 `domain/LN$CO$DO`。

```c
int iec_parse_control_note(const uint8_t *pdu, size_t len, IecCtlNote *out);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `pdu` | 入 | `const uint8_t *` | 信息报告 PDU。 |
| `len` | 入 | `size_t` | 字节长度。 |
| `out` | 出 | `IecCtlNote *` | CntrlObj、Error、AddCause、ctlNum、origin。`item` 最长 511。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_parse_control_note"></a>
<details>
<summary><code>iec_client_parse_control_note</code> — 解开本客户端最近一次控制信息报告</summary>

解开本客户端最近一次控制信息报告。

```c
int iec_client_parse_control_note(const IecClient *client, IecCtlNote *out);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `const IecClient *` | 客户端句柄。 |
| `out` | 出 | `IecCtlNote *` | 写出 LastApplError 或 CommandTermination。 |

**返回：** IEC_OK(0) 成功；无报告为 IEC_ERR_STATE。

</details>

<a id="fn-iec_client_read_bitstr"></a>
<details>
<summary><code>iec_client_read_bitstr</code> — 读 MMS 位串叶子</summary>

读 MMS 位串叶子。

```c
int iec_client_read_bitstr(IecClient *client, const char *domain, const char *item, uint32_t *bits);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `bits` | 入/出 | `uint32_t *` | 位串。bit0 是报文第一位。品质、双点、OptFlds、TrgOps 都走位串。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_bitstr"></a>
<details>
<summary><code>iec_client_write_bitstr</code> — 写 MMS 位串叶子</summary>

写 MMS 位串叶子。bits 不能超出 bit_len 位。

```c
int iec_client_write_bitstr(IecClient *client, const char *domain, const char *item, uint32_t bits, int bit_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `bits` | 入 | `uint32_t` | 位串。bit0 是报文第一位。品质、双点、OptFlds、TrgOps 都走位串。 |
| `bit_len` | 入/出 | `int` | 位串有效位数。OptFlds 为 10，TrgOps 为 6，品质为 13。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_bitstr_bytes"></a>
<details>
<summary><code>iec_client_read_bitstr_bytes</code> — 读任意长度 MMS 位串到字节缓冲</summary>

读任意长度 MMS 位串。`dst/cap` 装数据字节；`bit_len` 写出位数。`dst` 可空，只问位数。

```c
int iec_client_read_bitstr_bytes(IecClient *client, const char *domain, const char *item, uint8_t *dst,
                                size_t cap, int *bit_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | MMS 对象名。 |
| `dst` | 出 | `uint8_t *` | 调用方缓冲，可空。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |
| `bit_len` | 出 | `int *` | 写出位数，可空。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_bitstr_bytes"></a>
<details>
<summary><code>iec_client_write_bitstr_bytes</code> — 写任意长度 MMS 位串</summary>

写任意长度 MMS 位串。`bytes` 的 bit0 在第一字节最高位。最长 8192 位。最后一字节未用位必须为 0。

```c
int iec_client_write_bitstr_bytes(IecClient *client, const char *domain, const char *item,
                                 const uint8_t *bytes, int bit_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | MMS 对象名。 |
| `bytes` | 入 | `const uint8_t *` | 位内容。 |
| `bit_len` | 入 | `int` | 位数。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_vis"></a>
<details>
<summary><code>iec_client_read_vis</code> — 读 MMS 可见字符串叶子</summary>

读 MMS 可见字符串叶子。目标缓冲装不下时失败，不截断。内容须为 ISO 646 可打印字符。

```c
int iec_client_read_vis(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `dst` | 出 | `char *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_vis"></a>
<details>
<summary><code>iec_client_write_vis</code> — 写 MMS 可见字符串叶子</summary>

写 MMS 可见字符串叶子。`text` 须为 ISO 646 可打印字符。

```c
int iec_client_write_vis(IecClient *client, const char *domain, const char *item, const char *text);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `text` | 入 | `const char *` | 要写入的可见字符串，如 RptID、DatSet。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_set_vis_cap"></a>
<details>
<summary><code>iec_client_set_vis_cap</code> — 记下可见字符串上限，写前按这个上限预检</summary>

记下该叶子的可见字符串上限。未 `data_def` 时写前按这个上限预检。`cap` 为 0 清掉，写回按 255。`cap` 须在 0～255。

```c
int iec_client_set_vis_cap(IecClient *client, const char *domain, const char *item, int cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | MMS 对象名。 |
| `cap` | 入 | `int` | 上限，1～255；0 表示清掉。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_vis_cap"></a>
<details>
<summary><code>iec_client_vis_cap</code> — 已记下的可见字符串上限</summary>

已记下的可见字符串上限。没有则返回 0，写前仍按 255。

```c
int iec_client_vis_cap(IecClient *client, const char *domain, const char *item);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | MMS 对象名。 |

**返回：** 上限；没有记录或空句柄返回 0。

</details>

<a id="fn-iec_client_read_utf8"></a>
<details>
<summary><code>iec_client_read_utf8</code> — 读 Unicode255；VisibleString 会按 UTF-8 文本收下</summary>

读 SCL `Unicode255` 叶子（MMS MMSString）。若对端回了 VisibleString，按 UTF-8 文本收下。不要用来读写 `VisString*`。目标缓冲装不下时失败，不截断。内容须为合法 UTF-8 且不能夹 0。

```c
int iec_client_read_utf8(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | MMS 对象名，如 GGIO1$SP$NamU$setVal。 |
| `dst` | 出 | `char *` | 写出 UTF-8 文本。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_utf8"></a>
<details>
<summary><code>iec_client_write_utf8</code> — 写 Unicode255，按 MMSString（0x90）编码</summary>

把 UTF-8 文本写入 `Unicode255` 叶子。报文用 MMS Data 标签 `0x90`，不是 VisibleString `0x8A`。写到 `VisString*` 会被类型拒绝。`text` 须为合法 UTF-8 且不能夹 0。

```c
int iec_client_write_utf8(IecClient *client, const char *domain, const char *item, const char *text);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | MMS 对象名。 |
| `text` | 入 | `const char *` | UTF-8 文本，最长 255 字节。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_octets"></a>
<details>
<summary><code>iec_client_write_octets</code> — 写八位组叶子，常用于报告条目标识</summary>

写八位组叶子，常用于报告条目标识。

```c
int iec_client_write_octets(IecClient *client, const char *domain, const char *item, const uint8_t *data, size_t len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `data` | 入/出 | `const uint8_t *` | 文件内容或八位组。 |
| `len` | 入 | `size_t` | 字节长度。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_octets"></a>
<details>
<summary><code>iec_client_read_octets</code> — 读 MMS 八位组叶子</summary>

读 MMS 八位组叶子。

```c
int iec_client_read_octets(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_utc"></a>
<details>
<summary><code>iec_client_read_utc</code> — 读 MMS 8 字节 UTC 叶子</summary>

读 MMS 8 字节 UTC 叶子。

```c
int iec_client_read_utc(IecClient *client, const char *domain, const char *item, uint8_t utc[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `utc` | 入/出 | `uint8_t [8]` | UTCTime：秒(4 大端)+分数(3)+品质(1)。秒为 Unix 纪元。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_utc"></a>
<details>
<summary><code>iec_client_write_utc</code> — 写 MMS 8 字节 UTC 叶子</summary>

写 MMS 8 字节 UTC 叶子。

```c
int iec_client_write_utc(IecClient *client, const char *domain, const char *item, const uint8_t utc[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `utc` | 入/出 | `const uint8_t [8]` | UTCTime：秒(4 大端)+分数(3)+品质(1)。秒为 Unix 纪元。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>
