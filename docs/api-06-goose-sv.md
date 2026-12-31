# 6. GOOSE / 采样值（装置侧）

[语言 / Language](../README.md) · **中文** | [English](en/api-06-goose-sv.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-6">6. GOOSE / 采样值（装置侧）</h3>

装置组以太网帧、解码、写入模型。发 GOOSE：`iec_goose_set_hook` → `enable` → `tick`。发采样值：`iec_sv_publish`。收帧：`iec_goose_apply` / `iec_sv_apply`。

<a id="fn-iec_goose_set_hook"></a>
<details>
<summary><code>iec_goose_set_hook</code> — 安装 GOOSE 发帧挂钩；钩子收到完整以太网帧（0x88B8）</summary>

安装 GOOSE 发帧挂钩；钩子收到完整以太网帧（0x88B8）。

```c
void iec_goose_set_hook(IecModel *model, IecFrameFn fn, void *user);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `fn` | 入 | `IecFrameFn` | 发出完整以太网帧时回调。NULL 取消。 |
| `user` | 入 | `void *` | 原样传给回调的用户指针，库不解释。 |

**返回：** 无。

</details>

<a id="fn-iec_goose_count"></a>
<details>
<summary><code>iec_goose_count</code> — 模型里 GOOSE 控制块个数</summary>

模型里 GOOSE 控制块个数。

```c
int iec_goose_count(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |

**返回：** GoCB 个数。SCL Services 没开 GetDirectory 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_goose_id"></a>
<details>
<summary><code>iec_goose_id</code> — 第 index 个 GoCB 的 GoID</summary>

第 index 个 GoCB 的 GoID，对应 SCL `appID`。越界返回 NULL。

```c
const char *iec_goose_id(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |

**返回：** GoID；越界或空模型返回 NULL。

</details>

<a id="fn-iec_goose_item"></a>
<details>
<summary><code>iec_goose_item</code> — 第 index 个 GoCB 的 MMS 名 LN$GO$name</summary>

第 index 个 GoCB 写成 MMS 对象名，如 `LLN0$GO$gcb`。

```c
int iec_goose_item(const IecModel *model, int index, char *item, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |
| `item` | 出 | `char *` | 写出 `LN$GO$name`。 |
| `cap` | 入 | `size_t` | item 缓冲容量。 |

**返回：** IEC_OK(0) 成功；找不到 `IEC_ERR_NOT_FOUND`；参数空或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_goose_datset"></a>
<details>
<summary><code>iec_goose_datset</code> — 第 index 个 GoCB 的 DatSet（SCL datSet 名）</summary>

第 index 个 GoCB 绑定的数据集短名。未绑定或越界返回 NULL。

```c
const char *iec_goose_datset(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |

**返回：** DatSet 名；未绑定、越界或空模型返回 NULL。

</details>

<a id="fn-iec_goose_conf_rev"></a>
<details>
<summary><code>iec_goose_conf_rev</code> — 第 index 个 GoCB 的 ConfRev</summary>

第 index 个 GoCB 的配置版本 ConfRev。SCL `confRev` 缺省为 1；改绑数据集后装置侧会递增。

```c
uint32_t iec_goose_conf_rev(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |

**返回：** ConfRev；空模型或越界返回 0。

</details>

<a id="fn-iec_goose_tick"></a>
<details>
<summary><code>iec_goose_tick</code> — 按心跳间隔推进 GOOSE 重传</summary>

按心跳间隔推进 GOOSE 重传。数据集成员为空或编码失败时本帧不发出，不把 `numDatSetEntries` 和 allData 条数对不上。

```c
void iec_goose_tick(IecModel *model, uint32_t now_ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `now_ms` | 入 | `uint32_t` | 单调毫秒，用 iec_mono_ms()。用于超时、BufTm、GOOSE 重传。 |

**返回：** 无。

</details>

<a id="fn-iec_goose_enable"></a>
<details>
<summary><code>iec_goose_enable</code> — 装置侧打开或关闭某一路 GOOSE 发布</summary>

装置程序自己开/关 GOOSE 发送。`index` 从 0 起，与 `iec_goose_count` 对应。主站远程开/关请用 `iec_client_cb_enable`。

```c
int iec_goose_enable(IecModel *model, int index, int enabled);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | GOOSE 控制块下标，从 0 起。 |
| `enabled` | 入 | `int` | 非 0 开始发布，0 停止。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_goose_enabled"></a>
<details>
<summary><code>iec_goose_enabled</code> — 第 index 个 GoCB 是否正在发布</summary>

第 index 个 GoCB 当前 GoEna。SCL 装入后，绑了 DatSet 时缺省为 1；没有 DatSet 时为 0，再使能返回 `IEC_ERR_STATE`。

```c
int iec_goose_enabled(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |

**返回：** 正在发布为 1，停止为 0；空模型或越界返回 0。SCL Services 没开 GetCBValues 且没开 GSEDir 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_goose_ied_names"></a>
<details>
<summary><code>iec_goose_ied_names</code> — 读该 GoCB 的 IEDName</summary>

每行一个订阅 IED 名。没写则空串。缓冲不够失败。同一控制块里 IED 名和 apRef 不能重复，装 SCL 时重复则失败。

```c
int iec_goose_ied_names(const IecModel *model, int index, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |
| `buf` | 出 | `char *` | 多行文本。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** 成功 0；参数错或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_goose_sub_count"></a>
<details>
<summary><code>iec_goose_sub_count</code> — GSEControl/IEDName 订阅方个数</summary>

没有 IEDName 时为 0。

```c
int iec_goose_sub_count(const IecModel *model, int index);
```

**返回：** 个数；空模型或越界返回 0。

</details>

<a id="fn-iec_goose_sub_at"></a>
<details>
<summary><code>iec_goose_sub_at</code> — 第 i 个订阅 IED 名</summary>

缓冲不够失败，不截断。

```c
int iec_goose_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
```

**返回：** 成功 0；越界或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_goose_st_num"></a>
<details>
<summary><code>iec_goose_st_num</code> — 第 index 个 GoCB 当前 stNum</summary>

第 index 个 GoCB 当前状态序号。数据变化后加一，0 留给初始态。

```c
uint32_t iec_goose_st_num(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |

**返回：** 当前 stNum；空模型或越界返回 0。

</details>

<a id="fn-iec_goose_sq_num"></a>
<details>
<summary><code>iec_goose_sq_num</code> — 第 index 个 GoCB 当前 sqNum</summary>

第 index 个 GoCB 当前重传序号。状态变化后从 0 再计。

```c
uint32_t iec_goose_sq_num(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |

**返回：** 当前 sqNum；空模型或越界返回 0。

</details>

<a id="fn-iec_goose_ref"></a>
<details>
<summary><code>iec_goose_ref</code> — 装置侧 GetGoReference</summary>

`gocb` 是 `LN$GO$控制块`。`index` 从 0 起。`buf` 写出数据集成员 MMS 名。

```c
int iec_goose_ref(const IecModel *model, const char *domain, const char *gocb, int index, char *buf, size_t cap);
```

</details>

<a id="fn-iec_goose_element"></a>
<details>
<summary><code>iec_goose_element</code> — 装置侧 GetGOOSEElementNumber</summary>

`member` 是数据集成员 MMS 名。`index` 写出从 0 起的序号。

```c
int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member, int *index);
```

</details>

<a id="fn-iec_goose_info"></a>
<details>
<summary><code>iec_goose_info</code> — 装置侧读第 index 个 GoCB 当前各属性</summary>

一次读出 GoID、DatSet、GoEna、ConfRev、NdsCom、MinTime、MaxTime、DstAddress、GoCBRef、FixedOffs。字段与 `iec_client_get_gocb` 相同。NdsCom 和 GoCBRef 从 Ed2 起；FixedOffs 从 Ed2.1 起；更早版本这些字段为 0 或空串。要 GetCBValues 或 GSEDir。没开返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_goose_info(const IecModel *model, int index, IecGoCbInfo *info);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |
| `info` | 出 | `IecGoCbInfo *` | 写出各属性。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_goose_set_min_ms"></a>
<details>
<summary><code>iec_goose_set_min_ms</code> — 装置侧写 GOOSE 最短重传间隔，不能是 0，也不能大于 MaxTime；正在发布时失败</summary>

写 MinTime，毫秒，不能是 0，也不能大于 MaxTime。改了 ConfRev 加一。正在发布返回 `IEC_ERR_STATE`。

```c
int iec_goose_set_min_ms(IecModel *model, int index, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |
| `ms` | 入 | `uint32_t` | 最短重传间隔，毫秒。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；正在发布 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_goose_set_max_ms"></a>
<details>
<summary><code>iec_goose_set_max_ms</code> — 装置侧写 GOOSE 心跳间隔，不能是 0，也不能小于 MinTime；正在发布时失败。TAL 写成 MaxTime 的两倍。</summary>

写 MaxTime，毫秒，不能是 0，也不能小于 MinTime。TAL 写成 MaxTime 的两倍。改了 ConfRev 加一。正在发布返回 `IEC_ERR_STATE`。

```c
int iec_goose_set_max_ms(IecModel *model, int index, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |
| `ms` | 入 | `uint32_t` | 心跳间隔，毫秒。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；正在发布 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_goose_set_id"></a>
<details>
<summary><code>iec_goose_set_id</code> — 装置侧写 GoID；正在发布时失败</summary>

写 GoID。空串失败。改了 ConfRev 加一。正在发布返回 `IEC_ERR_STATE`。SCL Services 没开 GOOSE 时同样失败。

```c
int iec_goose_set_id(IecModel *model, int index, const char *goid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |
| `goid` | 入 | `const char *` | GOOSE 应用标识。 |

**返回：** IEC_OK(0) 成功；空指针、空串或越界 `IEC_ERR_ARG`；正在发布 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_goose_set_datset"></a>
<details>
<summary><code>iec_goose_set_datset</code> — 装置侧改 GOOSE 数据集；正在发布时失败</summary>

改 DatSet。空串解绑，此时 NdsCom 为 1。换了数据集 ConfRev 加一。正在发布，或 GSESettings datSet 为 Fix，返回 `IEC_ERR_STATE`。

```c
int iec_goose_set_datset(IecModel *model, int index, const char *datset);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | GoCB 下标，从 0 起。 |
| `datset` | 入 | `const char *` | 数据集名。空串解绑。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；找不到数据集 `IEC_ERR_NOT_FOUND`；正在发布 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_goose_set_sec"></a>
<details>
<summary><code>iec_goose_set_sec</code> — 设置 GOOSE 62351-6 密钥；alg 为 0 关闭</summary>

设置 GOOSE 62351-6 密钥。`alg` 见 `IEC_SEC_*`；`alg` 为 0 关闭。`key_id` 不能是 0。HMAC 密钥 32 字节，AES-GMAC-128 与 AES-GCM-128 密钥 16 字节。打开后发布帧带以太网扩展，`decode`/`apply` 校验 MAC，并核对 timeOfCurrentKey / timeOfNextKey 与重放窗口。`IEC_SEC_AES_GCM_128` 同时加密 APDU，解开后再解析。未设置时无签名帧行为不变。本端已开密钥时，`apply` 拒绝无签名帧。SCL McSecurity 或 GOOSESecurity 要求签名/加密时，须先调用本接口。

```c
int iec_goose_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `alg` | 入 | `int` | `IEC_SEC_HMAC_SHA256_128`、`IEC_SEC_HMAC_SHA256`、`IEC_SEC_AES_GMAC_128`、`IEC_SEC_AES_GCM_128`；0 关闭。 |
| `key` | 入 | `const uint8_t *` | 密钥。关闭时可空。 |
| `key_n` | 入 | `size_t` | 密钥长度。 |
| `key_id` | 入 | `uint32_t` | 密钥编号，不能是 0。 |

**返回：** IEC_OK(0) 成功；参数不对 `IEC_ERR_ARG`；槽位满 `IEC_ERR_NOMEM`。

</details>

<a id="fn-iec_goose_set_sec_next"></a>
<details>
<summary><code>iec_goose_set_sec_next</code> — 登记 GOOSE 62351-6 下一把密钥；alg 为 0 清除</summary>

登记 GOOSE 62351-6 下一把密钥。参数与 `iec_goose_set_sec` 相同。`alg` 为 0 清除下一把。当前密钥仍由 `iec_goose_set_sec` 替换。登记后发布写入 `timeOfNextKey`；`decode`/`apply` 接受当前或下一把 KeyID。

```c
int iec_goose_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `alg` | 入 | `int` | `IEC_SEC_*`；0 清除下一把。 |
| `key` | 入 | `const uint8_t *` | 密钥。清除时可空。 |
| `key_n` | 入 | `size_t` | 密钥长度。 |
| `key_id` | 入 | `uint32_t` | 密钥编号，不能是 0。 |

**返回：** IEC_OK(0) 成功；参数不对 `IEC_ERR_ARG`；槽位满 `IEC_ERR_NOMEM`。

</details>

<a id="fn-iec_goose_phyaddr"></a>
<details>
<summary><code>iec_goose_phyaddr</code> — 读 GoCB.DstAddress（PHYCOMADDR）</summary>

读该路 GOOSE 目的 MAC、VLAN 优先级、VLAN-ID 和 APPID。`mac` 必填；其余出参可空。

```c
int iec_goose_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | GOOSE 控制块下标，从 0 起。 |
| `mac` | 出 | `uint8_t[6]` | 目的 MAC。 |
| `prio` | 出 | `uint8_t *` | VLAN 优先级 0–7，可空。 |
| `vlan` | 出 | `uint16_t *` | VLAN-ID 0–4095，可空。 |
| `appid` | 出 | `uint16_t *` | APPID，可空。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_goose_set_phyaddr"></a>
<details>
<summary><code>iec_goose_set_phyaddr</code> — 写 GoCB.DstAddress；正在发布时失败</summary>

改该路 GOOSE 目的地址。目的 MAC 必须是组播。PRIORITY 须 0–7，VLAN-ID 须 0–4095。APPID 只能 0000–3FFF。APPID 和目的 MAC 都不能和其他 GOOSE/SV 控制块重复。GoEna 为 1 时返回 `IEC_ERR_STATE`，须先 `iec_goose_enable(..., 0)`。组态变化时 ConfRev 加一。

```c
int iec_goose_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | GOOSE 控制块下标，从 0 起。 |
| `mac` | 入 | `const uint8_t[6]` | 目的 MAC。 |
| `prio` | 入 | `uint8_t` | VLAN 优先级 0–7。 |
| `vlan` | 入 | `uint16_t` | VLAN-ID 0–4095。 |
| `appid` | 入 | `uint16_t` | APPID。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_goose_live"></a>
<details>
<summary><code>iec_goose_live</code> — 问这一路最近收到的 GOOSE 是否仍在存活时间内</summary>

订阅侧判断对端是否还在发：最近一帧的存活时间未过返回 1，过期或越界返回 0。

```c
int iec_goose_live(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | GOOSE 控制块下标，从 0 起。 |

**返回：** 1 仍存活，0 已超时或下标无效。

</details>

<a id="fn-iec_goose_decode"></a>
<details>
<summary><code>iec_goose_decode</code> — 解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员</summary>

解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员。PDU 半截或长度对不上时失败。未知可选标签跳过。PDU 内 security [12] 跳过。若帧带 62351-6 以太网扩展，须用已登记密钥验过 MAC，否则失败。加密帧先解开 APDU 再解析。confRev 允许为 0。GoCBRef、DatSet、GoID 不能空，且只能是 ISO 646 可打印字符。发布时 DatSet 写成 domain/LN$数据集名。同一字段只能出现一次。allData 里每个成员必须是一条 MMS Data。

```c
int iec_goose_decode(const uint8_t *frame, size_t len, char *goid, size_t goid_cap, uint32_t *st_num, uint32_t *sq_num, int *bool_value, int *has_bool);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `frame` | 入 | `const uint8_t *` | 完整以太网帧。GOOSE 类型 0x88B8，采样值 0x88BA。 |
| `len` | 入 | `size_t` | 字节长度。 |
| `goid` | 出 | `char *` | 写出 goID。可传 NULL。 |
| `goid_cap` | 入 | `size_t` | goid 缓冲区长度。 |
| `st_num` | 出 | `uint32_t *` | 写出 stNum。可传 NULL。 |
| `sq_num` | 出 | `uint32_t *` | 写出 sqNum。可传 NULL。 |
| `bool_value` | 出 | `int *` | 第一个布尔成员。可传 NULL。 |
| `has_bool` | 出 | `int *` | 是否找到布尔成员。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_goose_alldata"></a>
<details>
<summary><code>iec_goose_alldata</code> — 取出 GOOSE 帧里全部数据成员</summary>

取出 GOOSE 帧里全部数据成员。必选字段和 DatSet/goID 与 decode 同一套。PDU 半截或没有 allData 时失败。allData 里每个成员必须是一条 MMS Data。

```c
int iec_goose_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `frame` | 入 | `const uint8_t *` | 完整以太网帧。GOOSE 类型 0x88B8，采样值 0x88BA。 |
| `len` | 入 | `size_t` | 字节长度。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_goose_apply"></a>
<details>
<summary><code>iec_goose_apply</code> — 按 goID 把 GOOSE allData 写入模型数据集和 ExtRef</summary>

按 goID 把 GOOSE allData 写入模型数据集和 ExtRef。对上本地数据集时按成员顺序写入；正在发布的 GoCB 不覆盖本装置过程值。ExtRef 用已装入的 doName/daName 对数据集成员，没有这两项时仍按出现顺序配对。DatSet 和 goID 不能空。必选字段与 decode 同一套，同一字段只能出现一次。写了 ClientServices 且没开 goose 时返回 `IEC_ERR_STATE`。

```c
int iec_goose_apply(IecModel *model, const uint8_t *frame, size_t len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 订阅侧模型。 |
| `frame` | 入 | `const uint8_t *` | 完整以太网帧。 |
| `len` | 入 | `size_t` | 帧长。 |

**返回：** IEC_OK(0) 成功；负数失败。

</details>

<a id="fn-iec_sv_alldata"></a>
<details>
<summary><code>iec_sv_alldata</code> — 取出采样值帧里的采样数据块</summary>

取出采样值帧里的采样数据块。

```c
int iec_sv_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `frame` | 入 | `const uint8_t *` | 完整以太网帧。GOOSE 类型 0x88B8，采样值 0x88BA。 |
| `len` | 入 | `size_t` | 字节长度。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sv_set_hook"></a>
<details>
<summary><code>iec_sv_set_hook</code> — 安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）</summary>

安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）。

```c
void iec_sv_set_hook(IecModel *model, IecFrameFn fn, void *user);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `fn` | 入 | `IecFrameFn` | 发出完整以太网帧时回调。NULL 取消。 |
| `user` | 入 | `void *` | 原样传给回调的用户指针，库不解释。 |

**返回：** 无。

</details>

<a id="fn-iec_sv_count"></a>
<details>
<summary><code>iec_sv_count</code> — 模型里采样值控制块个数</summary>

模型里采样值控制块个数。

```c
int iec_sv_count(const IecModel *model);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |

**返回：** SVCB 个数。

</details>

<a id="fn-iec_sv_id"></a>
<details>
<summary><code>iec_sv_id</code> — 第 index 个 SvCB 的 svID</summary>

第 index 个 SvCB 的 svID，对应 SCL `smvID`。越界返回 NULL。

```c
const char *iec_sv_id(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |

**返回：** svID；越界或空模型返回 NULL。

</details>

<a id="fn-iec_sv_item"></a>
<details>
<summary><code>iec_sv_item</code> — 第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name</summary>

第 index 个 SvCB 写成 MMS 对象名。组播为 `LN$MS$name`，单播为 `LN$US$name`。

```c
int iec_sv_item(const IecModel *model, int index, char *item, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |
| `item` | 出 | `char *` | 写出 MMS 对象名。 |
| `cap` | 入 | `size_t` | item 缓冲容量。 |

**返回：** IEC_OK(0) 成功；找不到 `IEC_ERR_NOT_FOUND`；参数空或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_sv_datset"></a>
<details>
<summary><code>iec_sv_datset</code> — 第 index 个 SvCB 的 DatSet（SCL datSet 名）</summary>

第 index 个 SvCB 绑定的数据集短名。未绑定或越界返回 NULL。

```c
const char *iec_sv_datset(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |

**返回：** DatSet 名；未绑定、越界或空模型返回 NULL。

</details>

<a id="fn-iec_sv_conf_rev"></a>
<details>
<summary><code>iec_sv_conf_rev</code> — 第 index 个 SvCB 的 ConfRev</summary>

第 index 个 SvCB 的配置版本 ConfRev。SCL `confRev` 缺省为 1；改绑数据集后装置侧会递增。

```c
uint32_t iec_sv_conf_rev(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |

**返回：** ConfRev；空模型或越界返回 0。

</details>

<a id="fn-iec_sv_set_92le"></a>
<details>
<summary><code>iec_sv_set_92le</code> — 打开或关闭 9-2LE 整数通道打包</summary>

打开或关闭 9-2LE 整数通道打包。正在发布时返回 `IEC_ERR_STATE`。

```c
int iec_sv_set_92le(IecModel *model, int index, int enable);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |
| `enable` | 入 | `int` | 非 0 打开。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sv_92le_pack"></a>
<details>
<summary><code>iec_sv_92le_pack</code> — 把电流电压和品质打成 9-2LE 采样块</summary>

把电流电压和品质打成 9-2LE 采样块。

```c
int iec_sv_92le_pack(const int32_t *amp, const uint32_t *q, int nch, uint8_t *dst, size_t cap, size_t *out_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `amp` | 入/出 | `const int32_t *` | 9-2LE 电流/电压通道，4 字节大端整数。 |
| `q` | 入/出 | `const uint32_t *` | 9-2LE 通道品质。 |
| `nch` | 入 | `int` | 通道个数。 |
| `dst` | 出 | `uint8_t *` | 调用方提供的缓冲区。 |
| `cap` | 入 | `size_t` | 缓冲区容量（字节）。不够则返回 IEC_ERR_NOMEM 或截断失败，以该函数为准。 |
| `out_len` | 出 | `size_t *` | 实际写出的字节数。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sv_92le_get"></a>
<details>
<summary><code>iec_sv_92le_get</code> — 从 9-2LE 采样块取出第 ch 通道的幅值和品质</summary>

从 9-2LE 采样块取出第 ch 通道的幅值和品质。

```c
int iec_sv_92le_get(const uint8_t *sample, size_t n, int ch, int32_t *amp, uint32_t *q);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `sample` | 入/出 | `const uint8_t *` | ASDU seqData；decode 时为指向帧内的指针。 |
| `n` | 入 | `size_t` | 长度或个数，见该函数。 |
| `ch` | 入 | `int` | 通道号，从 0 起。 |
| `amp` | 入/出 | `int32_t *` | 9-2LE 电流/电压通道，4 字节大端整数。 |
| `q` | 入/出 | `uint32_t *` | 9-2LE 通道品质。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sv_publish"></a>
<details>
<summary><code>iec_sv_publish</code> — 发布该 SvCB 当前采样队列为一帧以太网</summary>

发布该 SvCB 当前采样队列为一帧以太网。数据集成员为空或打包失败时返回错误，不跳过该成员。

```c
int iec_sv_publish(IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 实例下标，从 0 起。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sv_set_sec"></a>
<details>
<summary><code>iec_sv_set_sec</code> — 设置采样值 62351-6 密钥；参数与 iec_goose_set_sec 相同</summary>

设置采样值 62351-6 密钥。参数与 `iec_goose_set_sec` 相同。打开后 `iec_sv_publish` 带以太网扩展，`decode`/`apply` 校验 MAC。`IEC_SEC_AES_GCM_128` 同时加密 APDU。加密帧解开后，`sample` 指向本线程内部缓冲，下次本线程采样值解码前有效。未设置时无签名帧行为不变。本端已开密钥时，`apply` 拒绝无签名帧。

```c
int iec_sv_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `alg` | 入 | `int` | `IEC_SEC_*`；0 关闭。 |
| `key` | 入 | `const uint8_t *` | 密钥。关闭时可空。 |
| `key_n` | 入 | `size_t` | 密钥长度。 |
| `key_id` | 入 | `uint32_t` | 密钥编号，不能是 0。 |

**返回：** IEC_OK(0) 成功；参数不对 `IEC_ERR_ARG`；槽位满 `IEC_ERR_NOMEM`。

</details>

<a id="fn-iec_sv_set_sec_next"></a>
<details>
<summary><code>iec_sv_set_sec_next</code> — 登记采样值 62351-6 下一把密钥；参数与 iec_sv_set_sec 相同</summary>

登记采样值 62351-6 下一把密钥。参数与 `iec_sv_set_sec` 相同。`alg` 为 0 清除下一把。

```c
int iec_sv_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `alg` | 入 | `int` | `IEC_SEC_*`；0 清除下一把。 |
| `key` | 入 | `const uint8_t *` | 密钥。清除时可空。 |
| `key_n` | 入 | `size_t` | 密钥长度。 |
| `key_id` | 入 | `uint32_t` | 密钥编号，不能是 0。 |

**返回：** IEC_OK(0) 成功；参数不对 `IEC_ERR_ARG`；槽位满 `IEC_ERR_NOMEM`。

</details>

<a id="fn-iec_sv_enable"></a>
<details>
<summary><code>iec_sv_enable</code> — 装置侧打开或关闭某一路采样值发布</summary>

装置程序自己开/关采样值发送。主站远程开/关请用 `iec_client_cb_enable`。真正组帧仍要调 `iec_sv_publish`。没有 DatSet 时不能使能。

```c
int iec_sv_enable(IecModel *model, int index, int enabled);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 采样值控制块下标，从 0 起。 |
| `enabled` | 入 | `int` | 非 0 允许发布，0 停止。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sv_enabled"></a>
<details>
<summary><code>iec_sv_enabled</code> — 第 index 个 SvCB 是否正在发布</summary>

第 index 个 SvCB 当前 SvEna。SCL 装入后缺省为 1。

```c
int iec_sv_enabled(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |

**返回：** 正在发布为 1，停止为 0；空模型或越界返回 0。SCL Services 没开 GetCBValues 且没开 GSEDir 时返回 0。没写 Services 时开放。

</details>

<a id="fn-iec_sv_ied_names"></a>
<details>
<summary><code>iec_sv_ied_names</code> — 读该 SvCB 的 IEDName</summary>

每行一个订阅 IED 名。没写则空串。缓冲不够失败。同一控制块里 IED 名和 apRef 不能重复，装 SCL 时重复则失败。

```c
int iec_sv_ied_names(const IecModel *model, int index, char *buf, size_t cap);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |
| `buf` | 出 | `char *` | 多行文本。 |
| `cap` | 入 | `size_t` | 缓冲容量。 |

**返回：** 成功 0；参数错或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_sv_sub_count"></a>
<details>
<summary><code>iec_sv_sub_count</code> — SampledValueControl/IEDName 订阅方个数</summary>

没有 IEDName 时为 0。

```c
int iec_sv_sub_count(const IecModel *model, int index);
```

**返回：** 个数；空模型或越界返回 0。

</details>

<a id="fn-iec_sv_sub_at"></a>
<details>
<summary><code>iec_sv_sub_at</code> — 第 i 个订阅 IED 名</summary>

缓冲不够失败，不截断。

```c
int iec_sv_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
```

**返回：** 成功 0；越界或缓冲不够 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_sv_smp_cnt"></a>
<details>
<summary><code>iec_sv_smp_cnt</code> — 第 index 个 SvCB 当前 smpCnt</summary>

第 index 个 SvCB 下一帧要发出的采样计数。每发一帧按 noASDU 加一。刚装入模型且尚未发布时为 0。

```c
int iec_sv_smp_cnt(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |

**返回：** 当前 smpCnt；空模型或越界返回 0。

</details>

<a id="fn-iec_sv_smp_rate"></a>
<details>
<summary><code>iec_sv_smp_rate</code> — 第 index 个 SvCB 的 SmpRate</summary>

第 index 个 SvCB 的采样率 SmpRate。SCL `smpRate` 缺省为 4000；demo 为 80。

```c
int iec_sv_smp_rate(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |

**返回：** SmpRate；空模型或越界返回 0。

</details>

<a id="fn-iec_sv_smp_mod"></a>
<details>
<summary><code>iec_sv_smp_mod</code> — 第 index 个 SvCB 的 SmpMod</summary>

第 index 个 SvCB 的采样模式 SmpMod：0 每周波，1 每秒，2 秒/采样。Ed2 起才有此属性；Ed1 返回 0。

```c
int iec_sv_smp_mod(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |

**返回：** SmpMod；Ed1、空模型或越界返回 0。

</details>

<a id="fn-iec_sv_noasdu"></a>
<details>
<summary><code>iec_sv_noasdu</code> — 第 index 个 SvCB 的 noASDU</summary>

第 index 个 SvCB 一帧发布的 ASDU 个数。SCL `nofASDU` 缺省为 1，范围 1～255。

```c
int iec_sv_noasdu(const IecModel *model, int index);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |

**返回：** noASDU；空模型或越界返回 0。

</details>

<a id="fn-iec_sv_info"></a>
<details>
<summary><code>iec_sv_info</code> — 装置侧读第 index 个 SvCB 当前各属性</summary>

一次读出 svID、DatSet、SvEna、ConfRev、SmpRate、SmpMod、SmpSynch、DstAddress、noASDU、OptFlds、Resv、FixedOffs、SvCBRef。字段与 `iec_client_get_svcb` 相同。SmpMod 和 SvCBRef 从 Ed2 起；FixedOffs 从 Ed2.1 起；Resv 仅 USVCB，MSVCB 为 0。Ed1 的 SvCBRef 为空串。要 GetCBValues 或 GSEDir。没开返回 `IEC_ERR_STATE`。没写 Services 时开放。

```c
int iec_sv_info(const IecModel *model, int index, IecSvCbInfo *info);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |
| `info` | 出 | `IecSvCbInfo *` | 写出各属性。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_sv_set_smp_rate"></a>
<details>
<summary><code>iec_sv_set_smp_rate</code> — 装置侧写采样率，不能是 0；正在发布时失败</summary>

写 SmpRate，不能是 0。超过 65535 失败。改了 ConfRev 加一。正在发布返回 `IEC_ERR_STATE`。

```c
int iec_sv_set_smp_rate(IecModel *model, int index, uint32_t rate);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |
| `rate` | 入 | `uint32_t` | 采样率。 |

**返回：** IEC_OK(0) 成功；空指针、越界或超范围 `IEC_ERR_ARG`；正在发布 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_sv_set_id"></a>
<details>
<summary><code>iec_sv_set_id</code> — 装置侧写 svID；正在发布时失败</summary>

写 MsvID / UsvID。空串失败。改了 ConfRev 加一。SCL Services 没开采样值时返回 `IEC_ERR_STATE`。

```c
int iec_sv_set_id(IecModel *model, int index, const char *svid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |
| `svid` | 入 | `const char *` | 采样标识。 |

**返回：** IEC_OK(0) 成功；空指针、空串或越界 `IEC_ERR_ARG`；正在发布 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_sv_set_smp_mod"></a>
<details>
<summary><code>iec_sv_set_smp_mod</code> — 装置侧写采样模式；Ed1 或正在发布时失败</summary>

写 SmpMod。Ed1 没有这项。改了 ConfRev 加一。

```c
int iec_sv_set_smp_mod(IecModel *model, int index, uint32_t mod);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |
| `mod` | 入 | `uint32_t` | 0 按周波，1 按秒，2 按秒无同步要求。 |

**返回：** IEC_OK(0) 成功；空指针、越界或不是 0/1/2 `IEC_ERR_ARG`；Ed1 或正在发布 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_sv_set_smp_synch"></a>
<details>
<summary><code>iec_sv_set_smp_synch</code> — 装置侧写采样同步标识；正在发布时失败</summary>

写 SmpSynch：0 未同步，1 本地，2 全局。改了 ConfRev 加一。

```c
int iec_sv_set_smp_synch(IecModel *model, int index, uint32_t synch);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |
| `synch` | 入 | `uint32_t` | 同步标识。 |

**返回：** IEC_OK(0) 成功；空指针、越界或不是 0/1/2 `IEC_ERR_ARG`；正在发布 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_sv_set_datset"></a>
<details>
<summary><code>iec_sv_set_datset</code> — 装置侧改采样值数据集；正在发布时失败</summary>

改 DatSet。空串解绑。换了数据集 ConfRev 加一。

```c
int iec_sv_set_datset(IecModel *model, int index, const char *datset);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |
| `datset` | 入 | `const char *` | 数据集名。空串解绑。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；找不到数据集 `IEC_ERR_NOT_FOUND`；正在发布 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_sv_reserve"></a>
<details>
<summary><code>iec_sv_reserve</code> — 装置侧预留单播采样值；MSVCB 失败</summary>

写 USVCB.Resv。`on` 非 0 预留，0 释放。MSVCB 没有这项。正在发布且要释放时失败。

```c
int iec_sv_reserve(IecModel *model, int index, int on, uint32_t client_id);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |
| `on` | 入 | `int` | 非 0 预留，0 释放。 |
| `client_id` | 入 | `uint32_t` | 预留者编号。0 时按 1 记下。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`；MSVCB 或使能中释放 `IEC_ERR_STATE`。

</details>

<a id="fn-iec_sv_reserved"></a>
<details>
<summary><code>iec_sv_reserved</code> — 读单播采样值预留；MSVCB 写出 0</summary>

USVCB 写出 0 或 1。MSVCB 写出 0。

```c
int iec_sv_reserved(const IecModel *model, int index, int *on);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | SvCB 下标，从 0 起。 |
| `on` | 出 | `int *` | 0 未预留，1 已预留。 |

**返回：** IEC_OK(0) 成功；空指针或越界 `IEC_ERR_ARG`。

</details>

<a id="fn-iec_sv_ref"></a>
<details>
<summary><code>iec_sv_ref</code> — 装置侧 GetMSVReference / GetUSVReference</summary>

`svcb` 是 `LN$MS$` 或 `LN$US$` 控制块。`index` 从 0 起。

```c
int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap);
```

</details>

<a id="fn-iec_sv_element"></a>
<details>
<summary><code>iec_sv_element</code> — 装置侧 GetMSVElementNumber / GetUSVElementNumber</summary>

`member` 是数据集成员 MMS 名。`index` 写出从 0 起的序号。

```c
int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index);
```

</details>

<a id="fn-iec_sv_phyaddr"></a>
<details>
<summary><code>iec_sv_phyaddr</code> — 读 SvCB.DstAddress（PHYCOMADDR）</summary>

读该路采样值目的 MAC、VLAN 优先级、VLAN-ID 和 APPID。`mac` 必填；其余出参可空。

```c
int iec_sv_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 采样值控制块下标，从 0 起。 |
| `mac` | 出 | `uint8_t[6]` | 目的 MAC。 |
| `prio` | 出 | `uint8_t *` | VLAN 优先级 0–7，可空。 |
| `vlan` | 出 | `uint16_t *` | VLAN-ID 0–4095，可空。 |
| `appid` | 出 | `uint16_t *` | APPID，可空。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sv_set_phyaddr"></a>
<details>
<summary><code>iec_sv_set_phyaddr</code> — 写 SvCB.DstAddress；正在发布时失败</summary>

改该路采样值目的地址。MSVCB 目的必须是组播，USVCB 必须是单播。PRIORITY 须 0–7，VLAN-ID 须 0–4095。APPID 只能 4000–7FFF。APPID 和目的 MAC 都不能和其他 GOOSE/SV 控制块重复。SvEna 为 1 时返回 `IEC_ERR_STATE`，须先 `iec_sv_enable(..., 0)`。组态变化时 ConfRev 加一。

```c
int iec_sv_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 采样值控制块下标，从 0 起。 |
| `mac` | 入 | `const uint8_t[6]` | 目的 MAC。 |
| `prio` | 入 | `uint8_t` | VLAN 优先级 0–7。 |
| `vlan` | 入 | `uint16_t` | VLAN-ID 0–4095。 |
| `appid` | 入 | `uint16_t` | APPID。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sv_set_gmid"></a>
<details>
<summary><code>iec_sv_set_gmid</code> — Ed2.1 起写入 ASDU 的 gmIdentity；空指针去掉该字段</summary>

把 8 字节 PTP 时钟标识写进该采样值控制块。之后 `iec_sv_publish` 会在 ASDU 里带 `gmIdentity`（OptFlds 自动打开这一位）。`gm_id` 传空表示不再发出该字段。第 1 版和第 2 版没有这项，返回 `IEC_ERR_STATE`。正在发布时也返回 `IEC_ERR_STATE`。改了会配置版本加一。

```c
int iec_sv_set_gmid(IecModel *model, int index, const uint8_t gm_id[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `IecModel *` | 模型句柄，由 iec_model_create 得到。 |
| `index` | 入 | `int` | 采样值控制块下标，从 0 起。 |
| `gm_id` | 入 | `const uint8_t[8]` | 8 字节时钟标识；NULL 去掉该字段。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sv_gmid"></a>
<details>
<summary><code>iec_sv_gmid</code> — 读出当前 SvCB 的 gmIdentity</summary>

读出 `iec_sv_set_gmid` 写下的 8 字节标识。尚未写入或已被清空时返回 `IEC_ERR_STATE`。

```c
int iec_sv_gmid(const IecModel *model, int index, uint8_t gm_id[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `model` | 入 | `const IecModel *` | 模型句柄。 |
| `index` | 入 | `int` | 采样值控制块下标，从 0 起。 |
| `gm_id` | 出 | `uint8_t[8]` | 写出 8 字节时钟标识。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_sv_decode"></a>
<details>
<summary><code>iec_sv_decode</code> — 解开采样值以太网帧：采样标识、采样计数、采样内容</summary>

解开采样值以太网帧：采样标识、采样计数、采样内容。半截或不认识的标签时失败。必须带 noASDU、svID、smpCnt、confRev、smpSynch、seqData。若帧带 62351-6 以太网扩展，须用已登记密钥验过 MAC，否则失败。加密帧先解开 APDU 再解析；此时 `sample` 指向本线程内部缓冲，下次本线程采样值解码前有效。svID 不能空；DatSet 若出现也不能空。二者只能是 ISO 646 可打印字符。同一字段只能出现一次。

```c
int iec_sv_decode(const uint8_t *frame, size_t len, char *svid, size_t svid_cap, uint16_t *smp_cnt, const uint8_t **sample, size_t *sample_len);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `frame` | 入 | `const uint8_t *` | 完整以太网帧。GOOSE 类型 0x88B8，采样值 0x88BA。 |
| `len` | 入 | `size_t` | 字节长度。 |
| `svid` | 出 | `char *` | 写出 svID。可传 NULL。 |
| `svid_cap` | 入 | `size_t` | svid 缓冲区长度。装不下时失败，不截断。 |
| `smp_cnt` | 出 | `uint16_t *` | 写出采样计数。可传 NULL。 |
| `sample` | 入/出 | `const uint8_t **` | ASDU seqData；decode 时为指向帧内的指针。 |
| `sample_len` | 出 | `size_t *` | seqData 长度。可传 NULL。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>
