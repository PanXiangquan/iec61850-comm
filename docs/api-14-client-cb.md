# 14. 客户端·控制块、定值组、总召唤

[语言 / Language](../README.md) · **中文** | [English](en/api-14-client-cb.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

<h3 id="api-14">14. 客户端·控制块、定值组、总召唤</h3>

主站打开/关闭报告、GOOSE、采样、日志；改触发条件、数据集、目的地址；切定值组；发总召唤。打开一律 `iec_client_cb_enable`。正在使能时多数组态写不进去。

<a id="fn-iec_client_get_rcb"></a>
<details>
<summary><code>iec_client_get_rcb</code> — 读出缓冲或非缓冲报告控制块当前各属性</summary>

读出缓冲或非缓冲报告控制块当前各属性。某一项读失败则整次失败，不把未读字段留成 0。

```c
int iec_client_get_rcb(IecClient *client, const char *domain, const char *item, IecRcbInfo *info);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `info` | 出 | `IecRcbInfo *` | 写出 BRCB/URCB。item 为 LN$BR$名 或 LN$RP$名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_get_gocb"></a>
<details>
<summary><code>iec_client_get_gocb</code> — 读出 GOOSE 控制块当前各属性</summary>

读出 GOOSE 控制块当前各属性。

```c
int iec_client_get_gocb(IecClient *client, const char *domain, const char *item, IecGoCbInfo *info);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `info` | 出 | `IecGoCbInfo *` | 写出 GoCB（含 DstAddress）。item 为 LN$GO$名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_get_svcb"></a>
<details>
<summary><code>iec_client_get_svcb</code> — 读出组播或单播采样值控制块当前各属性</summary>

读出组播或单播采样值控制块当前各属性。含 SvCBRef（Ed2 起；Ed1 对端没有这项则保持空串）。

```c
int iec_client_get_svcb(IecClient *client, const char *domain, const char *item, IecSvCbInfo *info);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `info` | 出 | `IecSvCbInfo *` | 写出 MSVCB/USVCB。item 为 LN$MS$名 或 LN$US$名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_get_sgcb"></a>
<details>
<summary><code>iec_client_get_sgcb</code> — 读出定值组控制块当前各属性</summary>

读出定值组控制块当前各属性。

```c
int iec_client_get_sgcb(IecClient *client, const char *domain, const char *item, IecSgCbInfo *info);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `info` | 出 | `IecSgCbInfo *` | 写出 SGCB。item 一般为 LN$SP$SGCB。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_sg_select_active"></a>
<details>
<summary><code>iec_client_sg_select_active</code> — 切换当前生效的定值组，组号从 1 起</summary>

切换当前生效的定值组，组号从 1 起。

```c
int iec_client_sg_select_active(IecClient *client, const char *domain, const char *item, uint32_t sg);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `sg` | 入 | `uint32_t` | 定值组号，从 1 起。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_sg_select_edit"></a>
<details>
<summary><code>iec_client_sg_select_edit</code> — 选定要编辑的定值组，组号从 1 起</summary>

选定要编辑的定值组，组号从 1 起。

```c
int iec_client_sg_select_edit(IecClient *client, const char *domain, const char *item, uint32_t sg);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `sg` | 入 | `uint32_t` | 定值组号，从 1 起。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_sg_confirm"></a>
<details>
<summary><code>iec_client_sg_confirm</code> — 确认编辑组，新定值要等切换到激活组后才读到</summary>

确认编辑组，新定值要等切换到激活组后才读到。

```c
int iec_client_sg_confirm(IecClient *client, const char *domain, const char *item);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_get_lcb"></a>
<details>
<summary><code>iec_client_get_lcb</code> — 读出日志控制块当前各属性</summary>

读出日志控制块当前各属性。

```c
int iec_client_get_lcb(IecClient *client, const char *domain, const char *item, IecLcbInfo *info);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |
| `info` | 出 | `IecLcbInfo *` | 写出 LCB。item 为 LN$LG$名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_cb_enable"></a>
<details>
<summary><code>iec_client_cb_enable</code> — 打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志</summary>

打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志。

```c
int iec_client_cb_enable(IecClient *client, const char *domain, const char *item, int enabled);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$BR$名、LN$GO$名、LN$MS$名、LN$LG$名等。 |
| `enabled` | 入 | `int` | 非 0 打开，0 关闭。 |

**返回：** IEC_OK(0) 成功；SGCB 等无法识别为 IEC_ERR_ARG。

</details>

<a id="fn-iec_client_cb_enabled"></a>
<details>
<summary><code>iec_client_cb_enabled</code> — 读控制块当前是否已打开（0 关，1 开）</summary>

读控制块当前是否已打开（0 关，1 开）。

```c
int iec_client_cb_enabled(IecClient *client, const char *domain, const char *item, int *enabled);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | 控制块或已带 *$Ena。 |
| `enabled` | 出 | `int *` | 写出 0 或 1。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_report_gi"></a>
<details>
<summary><code>iec_client_report_gi</code> — 对该报告发总召唤，立刻上送当前数据集</summary>

对该报告发总召唤，立刻上送当前数据集。

```c
int iec_client_report_gi(IecClient *client, const char *domain, const char *item);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0（IED 名 + LD inst，或 SCL ldName）。 |
| `item` | 入 | `const char *` | MMS 对象名。叶子如 LN$FC$DO$DA；控制块如 LN$BR$名、LN$GO$名、LN$SP$SGCB。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_report_purge"></a>
<details>
<summary><code>iec_client_report_purge</code> — 清空缓冲报告里已缓存的条目；非缓冲报告没有这项</summary>

清空缓冲报告里已缓存的条目；非缓冲报告没有这项。RptEna 为真时失败。

```c
int iec_client_report_purge(IecClient *client, const char *domain, const char *item);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄，由 iec_client_create 得到。 |
| `domain` | 入 | `const char *` | MMS 域名，如 DEMOLD0。 |
| `item` | 入 | `const char *` | 控制块如 LN$BR$名；也可带 `$PurgeBuf`。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_report_sync"></a>
<details>
<summary><code>iec_client_report_sync</code> — 按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告；非缓冲报告没有这项</summary>

按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告；非缓冲报告没有这项。RptEna 为真时失败。

```c
int iec_client_report_sync(IecClient *client, const char *domain, const char *item, const uint8_t id[8]);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$BR$实例，或已带 `$EntryID`。 |
| `id` | 入 | `const uint8_t [8]` | 8 字节 EntryID。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_report_optflds"></a>
<details>
<summary><code>iec_client_report_optflds</code> — 设置报告可选字段（是否带序号、时标、数据集名等，10 位）；报告已打开时不能改</summary>

设置报告可选字段（是否带序号、时标、数据集名等，10 位）；报告已打开时不能改。

```c
int iec_client_report_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$BR$或 LN$RP$实例，或已带 `$OptFlds`。 |
| `bits` | 入 | `uint32_t` | OptFlds，10 位。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_report_trgops"></a>
<details>
<summary><code>iec_client_report_trgops</code> — 设置报告触发条件（数据变化、品质变化、总召唤等，6 位）；报告已打开时不能改</summary>

设置报告触发条件（数据变化、品质变化、总召唤等，6 位）；报告已打开时不能改。

```c
int iec_client_report_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$BR$或 LN$RP$实例，或已带 `$TrgOps`。 |
| `bits` | 入 | `uint32_t` | TrgOps，6 位。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_report_buftm"></a>
<details>
<summary><code>iec_client_report_buftm</code> — 设置报告缓冲等待时间（毫秒，到期再发）；报告已打开时不能改</summary>

设置报告缓冲等待时间（毫秒，到期再发）；报告已打开时不能改。

```c
int iec_client_report_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$BR$或 LN$RP$实例，或已带 `$BufTm`。 |
| `ms` | 入 | `uint32_t` | BufTm，毫秒。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_report_intgpd"></a>
<details>
<summary><code>iec_client_report_intgpd</code> — 设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）；报告已打开时不能改</summary>

设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）；报告已打开时不能改。

```c
int iec_client_report_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$BR$或 LN$RP$实例，或已带 `$IntgPd`。 |
| `ms` | 入 | `uint32_t` | IntgPd，毫秒。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_report_rptid"></a>
<details>
<summary><code>iec_client_report_rptid</code> — 设置报告标识字符串；报告已打开时不能改</summary>

设置报告标识字符串；报告已打开时不能改。`rptid` 只能是 ISO 646 可打印字符。

```c
int iec_client_report_rptid(IecClient *client, const char *domain, const char *item, const char *rptid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$BR$或 LN$RP$实例，或已带 `$RptID`。 |
| `rptid` | 入 | `const char *` | RptID 可见字符串。只能是 ISO 646 可打印字符。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_report_datset"></a>
<details>
<summary><code>iec_client_report_datset</code> — 设置报告关联的数据集；报告已打开时不能改</summary>

设置报告关联的数据集；报告已打开时不能改。

```c
int iec_client_report_datset(IecClient *client, const char *domain, const char *item, const char *datset);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$BR$或 LN$RP$实例，或已带 `$DatSet`。 |
| `datset` | 入 | `const char *` | 数据集名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_gocb_mintime"></a>
<details>
<summary><code>iec_client_gocb_mintime</code> — 设置 GOOSE 事件后最短重传间隔（毫秒）；正在发布时不能改</summary>

设置 GOOSE 事件后最短重传间隔（毫秒）；正在发布时不能改。

```c
int iec_client_gocb_mintime(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$GO$实例，或已带 `$MinTime`。 |
| `ms` | 入 | `uint32_t` | MinTime，毫秒。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_gocb_maxtime"></a>
<details>
<summary><code>iec_client_gocb_maxtime</code> — 设置 GOOSE 稳定后心跳重传间隔（毫秒）；正在发布时不能改</summary>

设置 GOOSE 稳定后心跳重传间隔（毫秒）；正在发布时不能改。

```c
int iec_client_gocb_maxtime(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$GO$实例，或已带 `$MaxTime`。 |
| `ms` | 入 | `uint32_t` | MaxTime，毫秒。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_gocb_goid"></a>
<details>
<summary><code>iec_client_gocb_goid</code> — 设置 GOOSE 应用标识；正在发布时不能改</summary>

设置 GOOSE 应用标识；正在发布时不能改。

```c
int iec_client_gocb_goid(IecClient *client, const char *domain, const char *item, const char *goid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$GO$实例，或已带 `$GoID`。 |
| `goid` | 入 | `const char *` | GoID 可见字符串。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_gocb_datset"></a>
<details>
<summary><code>iec_client_gocb_datset</code> — 设置 GOOSE 关联的数据集；正在发布时不能改</summary>

设置 GOOSE 关联的数据集；正在发布时不能改。

```c
int iec_client_gocb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$GO$实例，或已带 `$DatSet`。 |
| `datset` | 入 | `const char *` | 数据集名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_gocb_fixed"></a>
<details>
<summary><code>iec_client_gocb_fixed</code> — 设置 GOOSE 报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改</summary>

设置 GOOSE 报文里整数是否定长编码。第 2.1 版起才有这项；正在发布时不能改。组态改了配置版本加一。

```c
int iec_client_gocb_fixed(IecClient *client, const char *domain, const char *item, int enable);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$GO$实例，或已带定长开关属性名。 |
| `enable` | 入 | `int` | 非 0 定长（4 字节整数），0 压缩。 |

**返回：** IEC_OK(0) 成功；第 1/2 版没有这项；正在发布时失败。

</details>

<a id="fn-iec_client_svcb_smprate"></a>
<details>
<summary><code>iec_client_svcb_smprate</code> — 设置采样率；正在发布时不能改</summary>

设置采样率；超过 65535 失败。正在发布时不能改。

```c
int iec_client_svcb_smprate(IecClient *client, const char *domain, const char *item, uint32_t rate);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$MS$或 LN$US$实例，或已带 `$SmpRate`。 |
| `rate` | 入 | `uint32_t` | SmpRate。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_svcb_svid"></a>
<details>
<summary><code>iec_client_svcb_svid</code> — 设置组播/单播采样标识；正在发布时不能改</summary>

设置组播/单播采样标识；正在发布时不能改。

```c
int iec_client_svcb_svid(IecClient *client, const char *domain, const char *item, const char *svid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | 控制块，或已带 `$MsvID` / `$UsvID`。 |
| `svid` | 入 | `const char *` | 采样标识。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_svcb_smpmod"></a>
<details>
<summary><code>iec_client_svcb_smpmod</code> — 设置采样模式（按周波、按秒等）；第 1 版没有这项；正在发布时不能改</summary>

设置采样模式（按周波、按秒等）；只能 0/1/2。第 1 版没有这项；正在发布时不能改。

```c
int iec_client_svcb_smpmod(IecClient *client, const char *domain, const char *item, uint32_t mod);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$MS$或 LN$US$实例，或已带 `$SmpMod`。 |
| `mod` | 入 | `uint32_t` | SmpMod：0 按周波，1 按秒，2 按秒无同步要求。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_svcb_smpsynch"></a>
<details>
<summary><code>iec_client_svcb_smpsynch</code> — 设置采样同步标识：0 未同步，1 本地，2 全局；正在发布时不能改</summary>

主站写组播/单播采样值控制块的同步标识，编码进采样值报文。只能 0/1/2。正在发布时不能改。组态改了配置版本加一。

```c
int iec_client_svcb_smpsynch(IecClient *client, const char *domain, const char *item, uint32_t synch);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$MS$或 LN$US$实例，或已带 `$SmpSynch`。 |
| `synch` | 入 | `uint32_t` | 0 未同步，1 本地时钟，2 全局时钟。 |

**返回：** IEC_OK(0) 成功；正在发布时失败。

</details>

<a id="fn-iec_client_svcb_noasdu"></a>
<details>
<summary><code>iec_client_svcb_noasdu</code> — 设置一帧以太网里装几个采样块（1～255）；正在发布时不能改</summary>

设置一帧以太网里装几个采样块（1～255）；正在发布时不能改。

```c
int iec_client_svcb_noasdu(IecClient *client, const char *domain, const char *item, uint32_t n);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$MS$或 LN$US$实例，或已带 `$noASDU`。 |
| `n` | 入 | `uint32_t` | 一帧 ASDU 个数，1..255。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_svcb_optflds"></a>
<details>
<summary><code>iec_client_svcb_optflds</code> — 设置采样值可选字段（时标、采样率等，8 位）；正在发布时不能改</summary>

设置采样值可选字段（时标、采样率等，8 位）；正在发布时不能改。

```c
int iec_client_svcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$MS$或 LN$US$实例，或已带 `$OptFlds`。 |
| `bits` | 入 | `uint32_t` | OptFlds，8 位。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_svcb_fixed"></a>
<details>
<summary><code>iec_client_svcb_fixed</code> — 设置采样值报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改</summary>

主站写组播/单播采样值控制块的定长开关。第 2.1 版起才有这项；正在发布时不能改。组态改了配置版本加一。第 1/2 版没有这项。

```c
int iec_client_svcb_fixed(IecClient *client, const char *domain, const char *item, int enable);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$MS$或 LN$US$实例，或已带 `$FixedOffs`。 |
| `enable` | 入 | `int` | 非 0 定长整数，0 压缩。 |

**返回：** IEC_OK(0) 成功；第 1/2 版没有这项；正在发布时失败。

</details>

<a id="fn-iec_client_svcb_datset"></a>
<details>
<summary><code>iec_client_svcb_datset</code> — 设置采样值关联的数据集；正在发布时不能改</summary>

设置采样值关联的数据集；正在发布时不能改。

```c
int iec_client_svcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$MS$或 LN$US$实例，或已带 `$DatSet`。 |
| `datset` | 入 | `const char *` | 数据集名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_lcb_trgops"></a>
<details>
<summary><code>iec_client_lcb_trgops</code> — 设置日志触发条件（数据变化等，6 位）；正在记日志时不能改</summary>

设置日志触发条件（数据变化等，6 位）；正在记日志时不能改。

```c
int iec_client_lcb_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$LG$实例，或已带 `$TrgOps`。 |
| `bits` | 入 | `uint32_t` | TrgOps，6 位。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_lcb_intgpd"></a>
<details>
<summary><code>iec_client_lcb_intgpd</code> — 设置日志完整性周期（毫秒；0 表示不按周期记）；正在记日志时不能改</summary>

设置日志完整性周期（毫秒；0 表示不按周期记）；正在记日志时不能改。

```c
int iec_client_lcb_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$LG$实例，或已带 `$IntgPd`。 |
| `ms` | 入 | `uint32_t` | IntgPd，毫秒。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_lcb_buftm"></a>
<details>
<summary><code>iec_client_lcb_buftm</code> — 设置日志缓冲等待时间（毫秒）；正在记日志时不能改</summary>

设置日志缓冲等待时间（毫秒）；正在记日志时不能改。

```c
int iec_client_lcb_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$LG$实例，或已带 `$BufTm`。 |
| `ms` | 入 | `uint32_t` | BufTm，毫秒。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_lcb_datset"></a>
<details>
<summary><code>iec_client_lcb_datset</code> — 设置日志关联的数据集；正在记日志时不能改</summary>

设置日志关联的数据集；正在记日志时不能改。

```c
int iec_client_lcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$LG$实例，或已带 `$DatSet`。 |
| `datset` | 入 | `const char *` | 数据集名。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_lcb_logref"></a>
<details>
<summary><code>iec_client_lcb_logref</code> — 设置日志引用（记到哪本日志）；空串失败；正在记日志时不能改</summary>

主站指定这条日志控制块把条目记进哪本日志。空字符串失败。正在记日志时不能改。可以写日志名，也可以写 `domain/日志名`；读回来是 `domain/日志名`。

```c
int iec_client_lcb_logref(IecClient *client, const char *domain, const char *item, const char *logref);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$LG$实例，或已带 `$LogRef`。 |
| `logref` | 入 | `const char *` | 日志名或对象引用，不能空。 |

**返回：** IEC_OK(0) 成功；正在记日志或参数空则失败。

</details>

<a id="fn-iec_client_lcb_optflds"></a>
<details>
<summary><code>iec_client_lcb_optflds</code> — 设置日志条目要带哪些可选字段（序号、时标等，8 位）；正在记日志时不能改</summary>

设置日志条目要带哪些可选字段（序号、时标等，8 位）；正在记日志时不能改。

```c
int iec_client_lcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$LG$实例，或已带 `$OptFlds`。 |
| `bits` | 入 | `uint32_t` | 8 位可选字段。 |

**返回：** IEC_OK(0) 成功；正在记日志时失败。

</details>

<a id="fn-iec_client_cb_reserve"></a>
<details>
<summary><code>iec_client_cb_reserve</code> — 预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放</summary>

预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放。秒数不能为负，换成毫秒也不能超过 32 位无符号。

```c
int iec_client_cb_reserve(IecClient *client, const char *domain, const char *item, int32_t resv_tms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$RP$名、LN$BR$名 或 LN$SP$SGCB。 |
| `resv_tms` | 入 | `int32_t` | URCB：非 0 预留；BRCB/SGCB：秒，0 释放。 |

**返回：** IEC_OK(0) 成功；版本没有该属性则失败。

</details>

<a id="fn-iec_client_cb_reserved"></a>
<details>
<summary><code>iec_client_cb_reserved</code> — 读预留状态：非缓冲报告/单播采样值是 0 或 1；缓冲报告/定值组是剩余秒，独占为 -1</summary>

读预留状态：非缓冲报告/单播采样值是 0 或 1；缓冲报告/定值组是剩余秒，独占为 -1。

```c
int iec_client_cb_reserved(IecClient *client, const char *domain, const char *item, int32_t *resv_tms);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | 控制块或已带 `$Resv` / `$ResvTms`。 |
| `resv_tms` | 出 | `int32_t *` | URCB 为 0/1；BRCB/SGCB 为剩余秒。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_read_phyaddr"></a>
<details>
<summary><code>iec_client_read_phyaddr</code> — 读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）</summary>

读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）。

```c
int iec_client_read_phyaddr(IecClient *client, const char *domain, const char *item, uint8_t mac[6],
                            uint8_t *prio, uint16_t *vlan, uint16_t *appid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$GO$名 或 LN$MS$名 / LN$US$名。 |
| `mac` | 出 | `uint8_t[6]` | 目的 MAC。 |
| `prio` | 出 | `uint8_t *` | VLAN 优先级。 |
| `vlan` | 出 | `uint16_t *` | VLAN ID。 |
| `appid` | 出 | `uint16_t *` | APPID。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>

<a id="fn-iec_client_write_phyaddr"></a>
<details>
<summary><code>iec_client_write_phyaddr</code> — 写 GOOSE/采样值目的地址；PRIORITY 0–7、VLAN-ID 0–4095；正在发布时不能改</summary>

写 GOOSE/采样值目的地址。`prio` 须为 0–7（802.1Q PCP），`vlan` 须为 0–4095；越界返回 `IEC_ERR_ARG`。正在发布时不能改。

```c
int iec_client_write_phyaddr(IecClient *client, const char *domain, const char *item, const uint8_t mac[6],
                             uint8_t prio, uint16_t vlan, uint16_t appid);
```

| 参数 | 方向 | 类型 | 说明 |
|------|------|------|------|
| `client` | 入 | `IecClient *` | 客户端句柄。 |
| `domain` | 入 | `const char *` | MMS 域名。 |
| `item` | 入 | `const char *` | LN$GO$名 或 LN$MS$名 / LN$US$名。 |
| `mac` | 入 | `const uint8_t[6]` | 目的 MAC。 |
| `prio` | 入 | `uint8_t` | VLAN 优先级，0–7。 |
| `vlan` | 入 | `uint16_t` | VLAN ID，0–4095。 |
| `appid` | 入 | `uint16_t` | APPID。 |

**返回：** IEC_OK(0) 成功；负数失败，见 IEC_ERR_*，可用 iec_strerror。

</details>
