/* iec61850.h：报告、GOOSE、采样值、服务端与客户端接口。 */
/* 报告实例个数。没开 GetDirectory 返回 0。没写 Services 时开放。 */
IEC_API int iec_report_count(const IecModel *model);
/* 报告标识 RptID。SCL 没写时缺省为 domain/LN$BR$name 或 domain/LN$RP$name。没开 GetCBValues 返回 NULL。 */
IEC_API const char *iec_report_id(const IecModel *model, int index);
/* 第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name。没开 GetDirectory 返回 IEC_ERR_STATE。 */
IEC_API int iec_report_item(const IecModel *model, int index, char *item, size_t cap);
/* 第 index 个报告实例的 DatSet（SCL datSet 名）。未绑定或越界返回 NULL。没开 GetCBValues 返回 NULL。 */
IEC_API const char *iec_report_datset(const IecModel *model, int index);
/* 第 index 个报告实例的 ConfRev。空模型或越界返回 0。没开 GetCBValues 返回 0。 */
IEC_API uint32_t iec_report_conf_rev(const IecModel *model, int index);
/* 非 0 表示 BRCB。没开 GetCBValues 返回 0。 */
IEC_API int iec_report_buffered(const IecModel *model, int index);
/* enabled 非 0 使能；client_id 记下是谁使能的。URCB 停用后放开预留。BRCB 停用后若 ResvTms 或组态独占仍有效，预留保留。 */
IEC_API int iec_report_enable(IecModel *model, int index, int enabled, uint32_t client_id);
/* 第 index 个报告实例是否已使能 RptEna。空模型或越界返回 0。没开 GetCBValues 返回 0。 */
IEC_API int iec_report_enabled(const IecModel *model, int index);
/* 装置侧读第 index 个报告实例当前各属性，字段与 iec_client_get_rcb 相同。
   SCL Services 没开 GetCBValues 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_report_info(const IecModel *model, int index, IecRcbInfo *info);
/* RptEnabled/ClientLN 个数。没有预配置客户端时为 0。 */
IEC_API int iec_report_client_count(const IecModel *model, int index);
/* 第 i 个 ClientLN，写成 ied/ld/ln。缓冲不够失败，不截断。 */
IEC_API int iec_report_client_at(const IecModel *model, int index, int i, char *buf, size_t cap);
/* 装置侧写报告可选字段。bits 为 10 位 IEC_RPT_*。bit0 和更高位失败。报告已使能时返回 IEC_ERR_STATE。
   ReportSettings optFields 为 Fix 时同样失败。 */
IEC_API int iec_report_set_optflds(IecModel *model, int index, uint32_t bits);
/* 装置侧写报告触发条件。bits 按 8-1 TrgOps（数据变化从 bit1 起）。bit0 和更高位失败。报告已使能时失败。
   ReportSettings trgOps 为 Fix 时同样失败。 */
IEC_API int iec_report_set_trgops(IecModel *model, int index, uint32_t bits);
/* 装置侧写报告缓冲等待时间，毫秒。报告已使能时失败。ReportSettings bufTime 为 Fix 时同样失败。 */
IEC_API int iec_report_set_buftm(IecModel *model, int index, uint32_t ms);
/* 装置侧写报告完整性周期，毫秒；0 表示不按周期发。报告已使能时失败。ReportSettings intgPd 为 Fix 时同样失败。 */
IEC_API int iec_report_set_intgpd(IecModel *model, int index, uint32_t ms);
/* 装置侧写报告标识。空串失败。最长 129，且只能 ISO 646。不能与其它实例相同。报告已使能时失败。改了 ConfRev 加一。
   ReportSettings rptID 为 Fix 时同样失败。SCL Services 没开报告时返回 IEC_ERR_STATE。 */
IEC_API int iec_report_set_rptid(IecModel *model, int index, const char *rptid);
/* 装置侧改报告数据集。datset 为 SCL 名或 MMS 引用；空串解绑。找不到数据集返回 IEC_ERR_NOT_FOUND。
   报告已使能，或 ReportSettings datSet 为 Fix 时返回 IEC_ERR_STATE。 */
IEC_API int iec_report_set_datset(IecModel *model, int index, const char *datset);
/* 装置侧预留报告实例。URCB：resv_tms 非 0 预留、0 释放；BRCB（Ed2 起）：剩余秒，0 释放。
   报告已使能且要释放时返回 IEC_ERR_STATE。Ed1 缓冲报告没有 ResvTms，返回 IEC_ERR_STATE。
   BRCB 的秒数换成毫秒不能超过 32 位无符号，否则 IEC_ERR_ARG。 */
/* 装置侧预留报告实例；URCB 写 0/1，BRCB 写剩余秒。 */
IEC_API int iec_report_reserve(IecModel *model, int index, int32_t resv_tms, uint32_t client_id);
/* 读预留状态。URCB 写出 0 或 1；BRCB 写出剩余秒，独占为 -1；Ed1 缓冲报告写出 0。
   没开 GetCBValues 返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_report_reserved(const IecModel *model, int index, int32_t *resv_tms);
/* Ed2：组态独占预留。exclusive 非 0 时 ResvTms 读为 -1，主站不能改预留、RptEna、组态、总召唤、PurgeBuf 或 EntryID。报告使能中不能改；改了 ConfRev 加一。关掉独占时清预留。 */
IEC_API int iec_report_set_resv_excl(IecModel *model, int index, int exclusive);
/* max_bytes 是一条分段报告的内容上限。0 用缺省 900。一个成员超上限时仍整段发出。 */
IEC_API int iec_report_set_segment_max(IecModel *model, int index, int max_bytes);
/* 总召唤。没使能或 TrgOps 没开 GI 时返回 IEC_ERR_STATE。SCL Services 没开报告时同样失败。 */
IEC_API int iec_report_gi(IecModel *model, int index);
/* 缓冲里还没取走的条数。没开 GetCBValues 返回 0。 */
IEC_API int iec_report_buffered_count(const IecModel *model, int index);
/* 该报告实例的缓冲槽数。BRCB 为 1024；URCB 为 1。越界返回 0。没开 GetCBValues 返回 0。 */
IEC_API int iec_report_buf_cap(const IecModel *model, int index);
/* 关掉报告缓冲等待窗口，并按完整性周期发出全数据报告。now_ms 是单调毫秒。 */
IEC_API void iec_report_tick(IecModel *model, uint32_t now_ms);
/* 取出一条报告编码。dst/cap 是调用方缓冲区；out_len 写实际长度，可空。 */
IEC_API int iec_report_encode(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len);
/* 同上，再套进 MMS 信息报告。变量表名是 RPT。 */
IEC_API int iec_report_encode_mms(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len);
/* 最旧一条的 8 字节 EntryID 写入 id，不取出缓冲。 */
IEC_API int iec_report_head_entry(const IecModel *model, int index, uint8_t id[8]);
/* 丢掉条目标识不大于 id 的已缓存报告。MMS 写 EntryID 时报告必须已停用。 */
IEC_API int iec_report_sync(IecModel *model, int index, const uint8_t id[8]);
/* 清空这个报告实例的缓冲。MMS 写 PurgeBuf 时报告必须已停用。 */
IEC_API int iec_report_purge(IecModel *model, int index);
/* 解开收到的报告报文（可带 MMS 外壳或仅报告结构）。写出报告标识、可选字段、分段序号等；data 写成员数据。
   OptFlds 标明的可选字段缺失、EntryID 不是 8 字节、或报文半截时失败。
   OptFlds 只能 9 或 10 位；SqNum/SubSeqNum 超过 16 位失败；ReasonCode 必须 6 位。
   RptID、以及带上的 DatSet/dataRef 不能空。报告 DatSet 写成 domain/LN$数据集名。dataRef 写成 domain/LN$FC$数据名。一份信息报告里只能有一条报告体。报告体后面不能再夹别的项。
   每个已包含成员必须是一条 MMS Data。 */
/* 解开收到的报告报文（可带 MMS 外壳或仅报告结构）。写出报告标识、可选字段、分段序号等；data 写成员数据。 */
IEC_API int iec_report_parse(const uint8_t *pdu, size_t len, IecRptPdu *out, uint8_t *data, size_t cap,
                             size_t *data_len);
/* 报告包含位，bit0 是数据集第 0 个成员。IecRptPdu.inclusion 只保留前 32 位，成员更多时用本函数。
   bits 写出打包位；cap 字节容量；nbits 写出位数，可空。 */
IEC_API int iec_report_inclusion(const uint8_t *pdu, size_t len, uint8_t *bits, size_t cap, int *nbits);
/* 各成员 ReasonCode（IEC_TRG_*）。IecRptPdu.reason 只保留前 64 个成员。
   reason 每成员 1 字节；cap 容量；nmem 写出成员数，可空。 */
IEC_API int iec_report_reason(const uint8_t *pdu, size_t len, uint8_t *reason, size_t cap, int *nmem);
/* 把分段报告拼进调用方缓冲。第一段前把 acc 清零。后续段 RptID 必须相同，SubSeqNum 必须加一。
   more_seg 为 0 时整条报告收齐。不改变 iec_report_parse 一次只解一段的行为。 */
IEC_API int iec_report_reasm(IecRptPdu *acc, uint8_t *data, size_t cap, size_t *data_len, const uint8_t *pdu,
                             size_t len);

/* GOOSE，以太网类型 IEC_ETH_GOOSE（0x88B8）。钩子收到的是完整以太网帧。 */
IEC_API void iec_goose_set_hook(IecModel *model, IecFrameFn fn, void *user);
/* GOOSE 控制块个数。没开 GetDirectory 返回 0。没写 Services 时开放。 */
IEC_API int iec_goose_count(const IecModel *model);
/* 第 index 个 GoCB 的 GoID（SCL appID）。越界返回 NULL。没开 GetCBValues 且没开 GSEDir 返回 NULL。 */
IEC_API const char *iec_goose_id(const IecModel *model, int index);
/* 第 index 个 GoCB 的 MMS 名 LN$GO$name。没开 GetDirectory 返回 IEC_ERR_STATE。 */
IEC_API int iec_goose_item(const IecModel *model, int index, char *item, size_t cap);
/* 第 index 个 GoCB 的 DatSet（SCL datSet 名）。未绑定或越界返回 NULL。没开 GetCBValues 且没开 GSEDir 返回 NULL。 */
IEC_API const char *iec_goose_datset(const IecModel *model, int index);
/* 第 index 个 GoCB 的 ConfRev。空模型或越界返回 0。没开 GetCBValues 且没开 GSEDir 返回 0。 */
IEC_API uint32_t iec_goose_conf_rev(const IecModel *model, int index);
/* 按心跳间隔推进 GOOSE 重传。 */
IEC_API void iec_goose_tick(IecModel *model, uint32_t now_ms);
/* 装置侧打开或关闭 GOOSE 发布（与主站写该控制块使能同一套状态）。 */
IEC_API int iec_goose_enable(IecModel *model, int index, int enabled);
/* 第 index 个 GoCB 是否正在发布 GoEna。空模型或越界返回 0。没开 GetCBValues 且没开 GSEDir 返回 0。 */
IEC_API int iec_goose_enabled(const IecModel *model, int index);
/* 第 index 个 GoCB 当前 stNum。空模型或越界返回 0。没开 GetCBValues 且没开 GSEDir 返回 0。 */
IEC_API uint32_t iec_goose_st_num(const IecModel *model, int index);
/* 第 index 个 GoCB 当前 sqNum。空模型或越界返回 0。没开 GetCBValues 且没开 GSEDir 返回 0。 */
IEC_API uint32_t iec_goose_sq_num(const IecModel *model, int index);
/* GetGoReference：gocb 是 LN$GO$控制块，index 从 0 起，buf 写出数据集成员 MMS 名。 */
IEC_API int iec_goose_ref(const IecModel *model, const char *domain, const char *gocb, int index, char *buf, size_t cap);
/* GetGOOSEElementNumber：member 是数据集成员 MMS 名，index 写出从 0 起的序号。 */
IEC_API int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member,
                              int *index);
/* 装置侧读第 index 个 GoCB 当前各属性，字段与 iec_client_get_gocb 相同。
   要 GetCBValues 或 GSEDir。没开返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_goose_info(const IecModel *model, int index, IecGoCbInfo *info);
/* GSEControl/IEDName 订阅方个数。 */
IEC_API int iec_goose_sub_count(const IecModel *model, int index);
/* 第 i 个订阅 IED 名。缓冲不够失败，不截断。 */
IEC_API int iec_goose_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
/* 装置侧写 GOOSE 变位后最短重传间隔，毫秒。不能是 0，也不能大于 MaxTime。正在发布时返回 IEC_ERR_STATE。 */
IEC_API int iec_goose_set_min_ms(IecModel *model, int index, uint32_t ms);
/* 装置侧写 GOOSE 稳定后心跳间隔，毫秒。不能是 0，也不能小于 MinTime。正在发布时返回 IEC_ERR_STATE。TAL 写成 MaxTime 的两倍。 */
IEC_API int iec_goose_set_max_ms(IecModel *model, int index, uint32_t ms);
/* 装置侧写 GoID。空串失败。最长 129，且只能 ISO 646。不能与其它 GoCB 相同。正在发布时返回 IEC_ERR_STATE。组态改了 ConfRev 加一。
   GSESettings appID 为 Fix 时同样失败。SCL Services 没开 GOOSE 时返回 IEC_ERR_STATE。 */
IEC_API int iec_goose_set_id(IecModel *model, int index, const char *goid);
/* 装置侧改 GOOSE 数据集。空串解绑。正在发布时失败。找不到数据集返回 IEC_ERR_NOT_FOUND。
   GSESettings datSet 为 Fix 时同样失败。 */
IEC_API int iec_goose_set_datset(IecModel *model, int index, const char *datset);
/* 设置 GOOSE 62351-6 密钥。alg 见 IEC_SEC_*；alg 为 0 关闭。key_id 不能是 0。
   打开后发布帧带扩展，decode/apply 校验 MAC、密钥时效和重放。IEC_SEC_AES_GCM_128 同时加密 APDU。
   未设置时无签名帧行为不变。SCL 要求签名或加密时须先设置密钥。 */
IEC_API int iec_goose_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
/* 登记 GOOSE 62351-6 下一把密钥。参数与 iec_goose_set_sec 相同。alg 为 0 清除下一把。
   当前密钥仍由 iec_goose_set_sec 替换。发布写入 timeOfNextKey；decode/apply 接受当前或下一把 KeyID。 */
IEC_API int iec_goose_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
/* frame/len 是完整以太网帧。goid 写出 goID；st_num/sq_num 写出序号；
   第一个布尔成员写入 bool_value，has_bool 表示是否找到。均可空。PDU 半截失败。未知可选标签跳过。
   GoCBRef、DatSet、GoID 不能空，且只能是 ISO 646 可打印字符。同一字段只能出现一次。
   allData 里每个成员必须是一条 MMS Data。 */
/* 解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员。 */
IEC_API int iec_goose_decode(const uint8_t *frame, size_t len, char *goid, size_t goid_cap,
                             uint32_t *st_num, uint32_t *sq_num, int *bool_value, int *has_bool);
/* 取出 GOOSE allData（IEC_GOOSE_ALLDATA）。dst/cap 装成员 MMS Data；out_len 写长度，可空。
   必选字段和 DatSet/goID 与 iec_goose_decode 同一套。allData 里每个成员必须是一条 MMS Data。 */
IEC_API int iec_goose_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len);
/* 把 GOOSE allData 写进模型：按 goID 对数据集成员，再按 SCL Inputs/ExtRef 的 doName/daName 写本地节点。
   DatSet 和 goID 不能空。写了 ClientServices 且没开 goose 时返回 IEC_ERR_STATE。 */
IEC_API int iec_goose_apply(IecModel *model, const uint8_t *frame, size_t len);
/* 订阅侧：该 GoCB 最近一帧仍在 timeAllowedtoLive 内。index 从 0 起，越界返回 0。 */
IEC_API int iec_goose_live(const IecModel *model, int index);
/* 读 GoCB.DstAddress（PHYCOMADDR）。mac 必填；prio/vlan/appid 可空。 */
IEC_API int iec_goose_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan,
                              uint16_t *appid);
/* 写 GoCB.DstAddress。目的 MAC 必须是组播；PRIORITY 0–7，VLAN-ID 0–4095；APPID 只能 0000–3FFF；正在发布时返回 IEC_ERR_STATE。APPID 和目的 MAC 都不能和其他 GOOSE/SV 控制块重复。 */
IEC_API int iec_goose_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan,
                                 uint16_t appid);
/* 取出采样值 ASDU 的 seqData（IEC_SV_SEQDATA）。dst/cap 装采样块；out_len 写长度，可空。 */
IEC_API int iec_sv_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len);

/* 采样值，以太网类型 IEC_ETH_SV（0x88BA）。
   缺省打包：布尔 1 字节，浮点和整数 4 字节大端。
   打开 9-2LE 后，整数通道是 4 字节大端电流电压 + 4 字节品质。 */
/* 安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）。 */
IEC_API void iec_sv_set_hook(IecModel *model, IecFrameFn fn, void *user);
/* 采样值控制块个数。没开 GetDirectory 返回 0。没写 Services 时开放。 */
IEC_API int iec_sv_count(const IecModel *model);
/* 第 index 个 SvCB 的 svID（SCL smvID）。越界返回 NULL。没开 GetCBValues 且没开 GSEDir 返回 NULL。 */
IEC_API const char *iec_sv_id(const IecModel *model, int index);
/* 第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name。没开 GetDirectory 返回 IEC_ERR_STATE。 */
IEC_API int iec_sv_item(const IecModel *model, int index, char *item, size_t cap);
/* 第 index 个 SvCB 的 DatSet（SCL datSet 名）。未绑定或越界返回 NULL。没开 GetCBValues 且没开 GSEDir 返回 NULL。 */
IEC_API const char *iec_sv_datset(const IecModel *model, int index);
/* 第 index 个 SvCB 的 ConfRev。空模型或越界返回 0。没开 GetCBValues 且没开 GSEDir 返回 0。 */
IEC_API uint32_t iec_sv_conf_rev(const IecModel *model, int index);
/* enable 非 0 按 9-2LE 打包整数通道。正在发布时返回 IEC_ERR_STATE。改了配置版本加一。 */
IEC_API int iec_sv_set_92le(IecModel *model, int index, int enable);
/* amp/q 各 nch 个通道；dst/cap 装采样 ASDU；out_len 写长度。 */
IEC_API int iec_sv_92le_pack(const int32_t *amp, const uint32_t *q, int nch, uint8_t *dst, size_t cap, size_t *out_len);
/* sample/n 是采样块；ch 从 0 起；amp/q 输出该通道。 */
IEC_API int iec_sv_92le_get(const uint8_t *sample, size_t n, int ch, int32_t *amp, uint32_t *q);
/* 发布该 SvCB 当前采样队列为一帧以太网。 */
IEC_API int iec_sv_publish(IecModel *model, int index);
/* 设置采样值 62351-6 密钥。参数与 iec_goose_set_sec 相同。 */
IEC_API int iec_sv_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
/* 登记采样值 62351-6 下一把密钥。参数与 iec_sv_set_sec 相同。alg 为 0 清除下一把。 */
IEC_API int iec_sv_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
/* 装置侧打开或关闭采样值发布（与主站写该控制块使能同一套状态）。 */
IEC_API int iec_sv_enable(IecModel *model, int index, int enabled);
/* 第 index 个 SvCB 是否正在发布 SvEna。空模型或越界返回 0。没开 GetCBValues 且没开 GSEDir 返回 0。 */
IEC_API int iec_sv_enabled(const IecModel *model, int index);
/* 第 index 个 SvCB 当前 smpCnt。空模型或越界返回 0。没开 GetCBValues 且没开 GSEDir 返回 0。 */
IEC_API int iec_sv_smp_cnt(const IecModel *model, int index);
/* 第 index 个 SvCB 的 SmpRate。空模型或越界返回 0。没开 GetCBValues 且没开 GSEDir 返回 0。 */
IEC_API int iec_sv_smp_rate(const IecModel *model, int index);
/* 第 index 个 SvCB 的 SmpMod。Ed1 无此属性，返回 0。空模型或越界返回 0。没开 GetCBValues 且没开 GSEDir 返回 0。 */
IEC_API int iec_sv_smp_mod(const IecModel *model, int index);
/* 第 index 个 SvCB 的 noASDU。空模型或越界返回 0。没开 GetCBValues 且没开 GSEDir 返回 0。 */
IEC_API int iec_sv_noasdu(const IecModel *model, int index);
/* 装置侧读第 index 个 SvCB 当前各属性，字段与 iec_client_get_svcb 相同。
   要 GetCBValues 或 GSEDir。没开返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_sv_info(const IecModel *model, int index, IecSvCbInfo *info);
/* 装置侧写采样率。不能是 0。正在发布时返回 IEC_ERR_STATE。组态改了 ConfRev 加一。
   SMVSettings smpRate 为 Fix 时同样失败。 */
IEC_API int iec_sv_set_smp_rate(IecModel *model, int index, uint32_t rate);
/* 装置侧写 svID。空串失败。最长 129，且只能 ISO 646。不能与其它 SvCB 相同。正在发布时返回 IEC_ERR_STATE。组态改了 ConfRev 加一。
   SMVSettings svID 为 Fix 时同样失败。SCL Services 没开采样值时返回 IEC_ERR_STATE。 */
IEC_API int iec_sv_set_id(IecModel *model, int index, const char *svid);
/* 装置侧写采样模式。只能 0/1/2。Ed1 没有这项，返回 IEC_ERR_STATE。正在发布时失败。 */
IEC_API int iec_sv_set_smp_mod(IecModel *model, int index, uint32_t mod);
/* 装置侧写采样同步标识：0 未同步，1 本地，2 全局。超出范围返回 IEC_ERR_ARG。正在发布时失败。 */
IEC_API int iec_sv_set_smp_synch(IecModel *model, int index, uint32_t synch);
/* 装置侧改采样值数据集。空串解绑。正在发布时失败。找不到数据集返回 IEC_ERR_NOT_FOUND。
   SMVSettings datSet 为 Fix 时同样失败。 */
IEC_API int iec_sv_set_datset(IecModel *model, int index, const char *datset);
/* 装置侧预留单播采样值。on 非 0 预留、0 释放。MSVCB 没有这项，返回 IEC_ERR_STATE。
   正在发布且要释放时返回 IEC_ERR_STATE。 */
IEC_API int iec_sv_reserve(IecModel *model, int index, int on, uint32_t client_id);
/* 读单播采样值预留。写出 0 或 1。MSVCB 写出 0。 */
IEC_API int iec_sv_reserved(const IecModel *model, int index, int *on);
/* GetMSVReference / GetUSVReference。svcb 是 LN$MS$ 或 LN$US$ 控制块。 */
IEC_API int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap);
/* 取采样值数据集成员序号（GetMSVElementNumber / GetUSVElementNumber）。 */
IEC_API int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index);
/* 读 SvCB.DstAddress（PHYCOMADDR）。mac 必填；prio/vlan/appid 可空。 */
IEC_API int iec_sv_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan,
                           uint16_t *appid);
/* 写 SvCB.DstAddress。MSVCB 目的必须是组播，USVCB 必须是单播；PRIORITY 0–7，VLAN-ID 0–4095；APPID 只能 4000–7FFF；正在发布时返回 IEC_ERR_STATE。APPID 和目的 MAC 都不能和其他 GOOSE/SV 控制块重复。 */
IEC_API int iec_sv_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan,
                              uint16_t appid);
/* svid 写出 svID；smp_cnt 写出采样计数；sample 指向 ASDU 内容。均可空。
   半截或不认识的标签时失败。必须带 noASDU、svID、smpCnt、confRev、seqData。
   svID 不能空；DatSet 若出现也不能空。二者只能是 ISO 646 可打印字符。同一字段只能出现一次。 */
/* 解开采样值以太网帧：采样标识、采样计数、采样内容。 */
IEC_API int iec_sv_decode(const uint8_t *frame, size_t len, char *svid, size_t svid_cap,
                          uint16_t *smp_cnt, const uint8_t **sample, size_t *sample_len);
/* 解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate/smpMod/gmIdentity）。max 为 asdu 数组容量。
   必须带 noASDU，且与实际个数相符。缺 svID/smpCnt/confRev/seqData、半截 TLV 或不认识的标签时失败。
   security [1] 跳过。svID 不能空；DatSet 若出现也不能空。二者只能是 ISO 646 可打印字符。
   noASDU、sequence-of-ASDU 和 ASDU 各字段只能出现一次。 */
/* 解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate/smpMod/gmIdentity）。max 为 asdu 数组容量。 */
IEC_API int iec_sv_decode_n(const uint8_t *frame, size_t len, IecSvAsdu *asdu, int max, int *out_n);
/* 一帧发布的 ASDU 个数 noASDU，夹在 1～255。正在发布时返回 IEC_ERR_STATE。组态改了 ConfRev 加一。
   SMVSettings nofASDU 为 Fix 时同样失败。 */
IEC_API int iec_sv_set_noasdu(IecModel *model, int index, int n);
/* 9-2 ASDU 可选字段位，见 IEC_SVOPT_*。0 表示用缺省（全开常用项）。保留位失败。正在发布时返回 IEC_ERR_STATE。
   SMVSettings optFields 为 Fix 时同样失败。 */
IEC_API int iec_sv_set_opt(IecModel *model, int index, uint32_t opt);
/* Ed2.1 起：写入 ASDU 的 gmIdentity（8 字节 PTP 时钟标识）。gm_id 为空则去掉该字段。
   第 1、2 版没有这项，返回 IEC_ERR_STATE。正在发布时返回 IEC_ERR_STATE。写入后发布时 OptFlds 会带 IEC_SVOPT_GMID。 */
IEC_API int iec_sv_set_gmid(IecModel *model, int index, const uint8_t gm_id[8]);
/* 读出当前 SvCB 的 gmIdentity。尚未写入则 IEC_ERR_STATE。 */
IEC_API int iec_sv_gmid(const IecModel *model, int index, uint8_t gm_id[8]);
/* 把当前数据集打进采样队列。noASDU>1 时先多次 capture 再 publish，各 ASDU seqData 不同。 */
IEC_API int iec_sv_capture(IecModel *model, int index);
/* 外层 VLAN（QinQ）。outer 为 0 表示只打一层。outer 超过 4095 失败。正在发布时返回 IEC_ERR_STATE。改了配置版本加一。 */
IEC_API int iec_sv_set_qinq(IecModel *model, int index, uint16_t outer);
/* 开关该 GOOSE 控制块的 QinQ 双层 VLAN。 */
IEC_API int iec_goose_set_qinq(IecModel *model, int index, uint16_t outer);
/* 读 QinQ 外层 VLAN-ID。没装或只打一层时 *outer 为 0。 */
IEC_API int iec_sv_qinq(const IecModel *model, int index, uint16_t *outer);
/* 读 GOOSE QinQ 外层 VLAN-ID。只打一层时为 0。 */
IEC_API int iec_goose_qinq(const IecModel *model, int index, uint16_t *outer);
/* GOOSE INTEGER 定长。enable>0 强制 4 字节；0 压缩；<0 跟随版本（Ed2.1 起定长）。正在发布时返回 IEC_ERR_STATE。 */
IEC_API int iec_goose_set_fixed(IecModel *model, int index, int enable);
/* 当前是否按定长编码。 */
IEC_API int iec_goose_fixed(const IecModel *model, int index);
/* SV INTEGER 定长。enable 含义同 iec_goose_set_fixed。Ed2.1 起按 9-2 宽度。正在发布时返回 IEC_ERR_STATE。 */
IEC_API int iec_sv_set_fixed(IecModel *model, int index, int enable);
/* 该采样值控制块是否按 Ed2.1 定长编码。 */
IEC_API int iec_sv_fixed(const IecModel *model, int index);
/* 按 svID/APPID/confRev 写入匹配的 SvCB 数据集；仿真帧在未进仿真时丢掉。
   ExtRef 仅 serviceType=SMV 或 srcCBName 对上 SvCB，避免把 GOOSE 虚端子写成 seqData。
   seqData 里 Unicode 必须是合法 UTF-8；VisibleString 只能是 ISO 646 可打印字符。
   写了 ClientServices 且没开 sv 时返回 IEC_ERR_STATE。 */
IEC_API int iec_sv_apply(IecModel *model, const uint8_t *frame, size_t len);
/* 订阅侧：该 SvCB 最近一帧未超时（缺省 1 秒）。index 从 0 起，越界返回 0。 */
IEC_API int iec_sv_live(const IecModel *model, int index);

/* 日志控制块个数。没开 GetDirectory 返回 0。没写 Services 时开放。 */
IEC_API int iec_lcb_count(const IecModel *model);
/* 第 index 个 LCB 的 LogRef（SCL logName）。越界返回 NULL。没开 GetCBValues 返回 NULL。 */
IEC_API const char *iec_lcb_id(const IecModel *model, int index);
/* 第 index 个 LCB 的 MMS 名 LN$LG$name。没开 GetDirectory 返回 IEC_ERR_STATE。 */
IEC_API int iec_lcb_item(const IecModel *model, int index, char *item, size_t cap);
/* 第 index 个 LCB 的 DatSet（SCL datSet 名）。未绑定或越界返回 NULL。没开 GetCBValues 返回 NULL。 */
IEC_API const char *iec_lcb_datset(const IecModel *model, int index);
/* 第 index 个 LCB 是否记日志 LogEna。空模型或越界返回 0。没开 GetCBValues 返回 0。 */
IEC_API int iec_lcb_enabled(const IecModel *model, int index);
/* 装置侧打开或关闭日志记录（与主站写 LogEna 同一套状态）。没有 DatSet 或 LogRef 时不能打开。
   SCL Services 没开日志，或 LogSettings logEna=Fix 时返回 IEC_ERR_STATE。 */
IEC_API int iec_lcb_enable(IecModel *model, int index, int enabled);
/* 装置侧读第 index 个 LCB 当前各属性，字段与 iec_client_get_lcb 相同。LogRef 写成 domain/日志名。
   SCL Services 没开 GetCBValues 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_lcb_info(const IecModel *model, int index, IecLcbInfo *info);
/* 装置侧写日志触发条件。bits 按 8-1 TrgOps。bit0 和更高位失败。正在记日志时返回 IEC_ERR_STATE。
   LogSettings trgOps 为 Fix 时同样失败。SCL Services 没开日志时返回 IEC_ERR_STATE。 */
IEC_API int iec_lcb_set_trgops(IecModel *model, int index, uint32_t bits);
/* 装置侧写日志完整性周期，毫秒；0 表示不按周期记。正在记日志时失败。LogSettings intgPd 为 Fix 时同样失败。 */
IEC_API int iec_lcb_set_intgpd(IecModel *model, int index, uint32_t ms);
/* 装置侧写日志缓冲等待时间，毫秒。正在记日志时失败。 */
IEC_API int iec_lcb_set_buftm(IecModel *model, int index, uint32_t ms);
/* 装置侧改日志数据集。空串解绑。正在记日志时失败。找不到数据集返回 IEC_ERR_NOT_FOUND。
   LogSettings datSet 为 Fix 时同样失败。 */
IEC_API int iec_lcb_set_datset(IecModel *model, int index, const char *datset);
/* 装置侧写日志引用。空串失败。只能 ISO 646。正在记日志时失败。 */
IEC_API int iec_lcb_set_logref(IecModel *model, int index, const char *logref);
/* 装置侧写日志可选字段，8 位。超出 8 位失败。正在记日志时失败。 */
IEC_API int iec_lcb_set_optflds(IecModel *model, int index, uint32_t bits);
/* 进程内日志和文件。线上走 ISO 9506-2 的 fileOpen(72) 到 fileDirectory(77)、readJournal(65)、initializeJournal(67)。
   name 是日志名或文件名。写了 Services 却没开 FileHandling/日志时，对应装置侧接口返回 IEC_ERR_STATE。没写 Services 时开放。 */
/* text 不能空，且只能 ISO 646 可打印。线上 Journal annotation 按 VisibleString 检查。
   一份 Journal 最多 4096 条；再写会丢掉最旧一条，已写出的 EntryID 不变。
   模型里 Journal 最多 256 份。 */
/* 向指定进程内日志追加一条文本。 */
IEC_API int iec_log_write(IecModel *model, const char *name, const char *text);
/* 读指定进程内日志当前条数。 */
IEC_API int iec_log_count(const IecModel *model, const char *name);
/* 装置侧 Journal 状态。entries 写出条目数。找不到日志返回 IEC_ERR_NOT_FOUND。 */
IEC_API int iec_log_status(const IecModel *model, const char *name, uint32_t *entries);
/* 装置侧 QueryLogByTime 的全部条目。buf 每行一条注解。找不到日志返回 IEC_ERR_NOT_FOUND。 */
IEC_API int iec_log_read(const IecModel *model, const char *name, char *buf, size_t cap);
/* 装置侧日志条目的 Journal 变量。dst 依次排出各条里的 MMS Data；out_len 可空。没有变量时长度为 0。
   每条 Journal-Variable 名字后面只能有一条 Data。名字写成 domain/LN$FC$数据名。 */
IEC_API int iec_log_vars(const IecModel *model, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
/* 装置侧 QueryLogAfter。entry/n 是 EntryID，只能 4 或 8 字节；n 为 0 时等同全部。
   SCL Services 没开日志时返回 IEC_ERR_STATE。 */
IEC_API int iec_log_after(const IecModel *model, const char *name, const uint8_t *entry, size_t n, char *buf,
                          size_t cap);
/* 装置侧 QueryLogByTime。start_ms/stop_ms 是 Unix 秒。
   MMS 请求若带时间范围，起止必须是成对的 6 字节 BinaryTime。 */
IEC_API int iec_log_by_time(const IecModel *model, const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf,
                            size_t cap);
/* 装置侧 initializeJournal。清空该日志条目，日志名仍保留。 */
IEC_API int iec_log_clear(IecModel *model, const char *name);
/* 进程内日志名，buf 每行一个。列日志名是 GetDirectory。没开返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_log_names(const IecModel *model, char *buf, size_t cap);
/* name 不能空，且只能是 ISO 646 可打印字符。同名覆盖。最多 256 份，单份最多 64MiB。
   SCL Services 没开 FileHandling 时返回 IEC_ERR_STATE。 */
IEC_API int iec_file_add(IecModel *model, const char *name, const void *data, size_t len);
/* 按文件名取出进程内文件内容和长度。 */
IEC_API int iec_file_get(const IecModel *model, const char *name, const uint8_t **data, size_t *len);
/* 删除进程内文件。 */
IEC_API int iec_file_delete(IecModel *model, const char *name);
/* from 旧名，to 新名。文件名不能空，且只能是 ISO 646 可打印字符。 */
IEC_API int iec_file_rename(IecModel *model, const char *from, const char *to);
/* 进程内文件个数。空模型返回 0。 */
IEC_API int iec_file_count(const IecModel *model);
/* 第 index 个进程内文件名。越界 IEC_ERR_NOT_FOUND。 */
IEC_API int iec_file_name(const IecModel *model, int index, char *name, size_t cap);
/* 进程内文件目录，buf 每行一个文件名。 */
IEC_API int iec_file_dir(const IecModel *model, char *buf, size_t cap);
/* 读文件长度和 lastModified（Unix 秒）。size/mtime 可空。 */
IEC_API int iec_file_attr(const IecModel *model, const char *name, uint32_t *size, uint32_t *mtime);
/* 装置侧 ObtainFile：源已在本进程则复制到 dest。dest 已存在返回 IEC_ERR_STATE。
   源不在本进程时返回 IEC_ERR_NOT_FOUND（线上由服务端向客户端 FileOpen 拉取）。
   对端文件确认解不开时结束这次拉取，原 ObtainFile 回文件语法错。 */
/* 装置侧 ObtainFile；源必须已在本进程。 */
IEC_API int iec_file_obtain(IecModel *model, const char *source, const char *dest);
/* FileRead 一块的上限。n 为 0 恢复缺省 4096；超过 65000 返回 IEC_ERR_ARG。未调用时仍是 4096。 */
IEC_API int iec_model_set_file_chunk(IecModel *model, size_t n);
/* 当前 FileRead 块长。空模型返回 4096。 */
IEC_API size_t iec_model_file_chunk(const IecModel *model);
/* ObtainFile 忙时是否排队。on 非 0 打开排队，缺省 0 仍回 IEC_MMS_FILE_DENIED。同一时刻仍只拉一份。 */
IEC_API int iec_model_set_obtain_queue(IecModel *model, int on);
/* ObtainFile 排队是否打开。空模型返回 0。 */
IEC_API int iec_model_obtain_queue(const IecModel *model);

/* 推进控制超时、报告周期和 GOOSE 重传。now_ms 是单调毫秒。采样值要显式 publish。 */
IEC_API void iec_runtime_tick(IecModel *model, uint32_t now_ms);

/* 服务端。listen 的端口传 0 时由系统分配，再用 iec_server_port 取实际端口。
   bind_ip：IPv4/IPv6 字面量或主机名；空则 127.0.0.1；0.0.0.0 为 IPv4 任意网卡；:: 为 IPv6 任意（尽量双栈）。
   poll 在调用线程里执行。 */
/* 按模型创建 MMS 服务端，失败返回空。 */
IEC_API IecServer *iec_server_create(IecModel *model);
/* 关闭监听并释放服务端。 */
IEC_API void iec_server_destroy(IecServer *server);
/* 在指定地址和端口监听 MMS。 */
IEC_API int iec_server_listen(IecServer *server, const char *bind_ip, uint16_t port);
/* 当前监听端口。 */
IEC_API uint16_t iec_server_port(const IecServer *server);
/* 已接受的 MMS 连接数（含尚未关联）。 */
IEC_API int iec_server_conn_count(const IecServer *server);
/* 同时接受的 MMS 连接上限。n 夹在 1～IEC_MMS_ASSOC_MAX。已占用槽位不受影响。 */
IEC_API int iec_server_set_max_conn(IecServer *server, int n);
/* 关联建立/拆除通知。fn 为 NULL 取消。 */
IEC_API void iec_server_set_assoc_hook(IecServer *server, IecAssocFn fn, void *user);
/* TCP 保活。idle_s 为 0 关闭。缺省 IEC_KA_IDLE/INTVL/CNT，装置与主站同一套。 */
IEC_API int iec_server_set_keepalive(IecServer *server, int idle_s, int interval_s, int cnt);
/* 设置客户端 TCP 保活，与服务端同一套参数。 */
IEC_API int iec_client_set_keepalive(IecClient *client, int idle_s, int interval_s, int cnt);
/* IEC 62351-3：MMS 的 TPKT 走 TLS。本库不捆绑 mbedtls。
   Windows 客户端和服务端都用系统 Schannel（服务端可自签，cert/key 可占位）。
   Linux 服务端需要编译到 OpenSSL，cert_file/key_file 为 PEM。未编译 TLS 时返回 IEC_ERR_STATE。
   路径超 IEC_PATH_MAX 或装不下时返回 IEC_ERR_ARG，不截断。 */
/* 服务端在报文传输前先做加密握手。 */
IEC_API int iec_server_set_tls(IecServer *server, const char *cert_file, const char *key_file);
/* 双向 TLS：握手时要客户端证书。ca_file 可空。须先 set_tls。
   SCL 关掉 none 且只开证书或强认证时，即使没调本函数也会要客户端证书。 */
IEC_API int iec_server_set_tls_ca(IecServer *server, const char *ca_file);
/* ACSE 口令。空串表示不要求认证。服务端校验 AARQ；客户端写入 AARQ。
   口令最长 255（IEC_PW_MAX 含结尾 0）；超长返回 IEC_ERR_ARG，不截断。
   口令只能是 ISO 646 可打印字符。OSI 用户数据里 MMS PDU 后面不能剩半截 TLV，装 MMS 的内层结构也一样。会话 LI 之后和用户数据 PI 之后也不能再夹字节。 */
/* 设置服务端 ACSE 口令；空串表示不要求认证。 */
IEC_API int iec_server_set_password(IecServer *server, const char *password);
/* IEC 62351-4：服务端 ACSE 证书。cert/key 为 PEM；路径不存在时实验室自签。
   打开后 AARQ 必须带对端证书，AARE 回本端证书。ca_file 可空。 */
IEC_API int iec_server_set_acse_cert(IecServer *server, const char *cert_file, const char *key_file,
                                     const char *ca_file);
/* 把认证口令写入关联请求。 */
IEC_API int iec_client_set_password(IecClient *client, const char *password);
/* 8-1 OSI 选择子。tsel/ssel/psel 为十六进制如 0001；ap_title 如 1,3,9999,23；ae_qual 小于 0 表示不发。
   空指针这一项不改。未设置时 TSEL/SSEL=0001，PSEL=00000001。关联时被叫 PSEL 必须与本端一致。
   模型若配置了 AP-title 或 AE-qualifier，对端 AARQ 必须带上相同值。 */
/* 8-1 OSI 选择子。tsel/ssel/psel 为十六进制如 0001；ap_title 如 1,3,9999,23；ae_qual 小于 0 表示不发。 */
IEC_API int iec_client_set_osi(IecClient *client, const char *tsel, const char *ssel, const char *psel,
                               const char *ap_title, int ae_qual);
/* 服务端 COTP CC / AARE 用的选择子，写在模型 osi 上。SCL 已填则不必再调。
   关联时被叫 PSEL 必须与模型选择子一致。模型配置了 AP-title 或 AE-qualifier 时，AARQ 必须对上。 */
IEC_API int iec_server_set_osi(IecServer *server, const char *tsel, const char *ssel, const char *psel,
                               const char *ap_title, int ae_qual);
/* 非 0 表示本构建能做 TLS 客户端握手。 */
IEC_API int iec_tls_supported(void);
/* timeout_ms 是 select 等待毫秒，0 表示只扫一遍。poll 内部会调用 iec_runtime_tick。 */
IEC_API int iec_server_poll(IecServer *server, int timeout_ms);
/* 服务端套接字非阻塞。on 非 0 打开；缺省 0 仍阻塞收满 TPKT。TLS 握手仍等到完成，握手后可非阻塞收包。 */
IEC_API int iec_server_set_nonblock(IecServer *server, int on);
/* 服务端是否按非阻塞收包。空句柄返回 0。 */
IEC_API int iec_server_nonblock(const IecServer *server);
/* 服务端主动 Abort 一条已关联连接。conn_id 为关联回调里的连接号；0 表示全部已关联连接。 */
IEC_API int iec_server_abort(IecServer *server, uint32_t conn_id);
/* 请求停止 poll 循环。 */
IEC_API void iec_server_request_stop(IecServer *server);
/* 服务端是否仍在运行。 */
IEC_API int iec_server_running(const IecServer *server);

/* 客户端。connect 完成 COTP 和 MMS 关联。
   host 是 IPv4、IPv6（可写 [::1]）或主机名；timeout_ms 同时用作收发超时。
   domain 是 MMS 域名；item 是 LN$FC$DO…。 */
/* 创建 MMS 客户端，失败返回空。 */
IEC_API IecClient *iec_client_create(void);
/* 对端装置的 61850 版本档。缺省最新档 Ed2.2（IEC_EDITION_LATEST）。
   整套 8-1/9-2 不向下兼容，Ed1 装置须 set_edition_name("Ed1")。
   compat(0) 仍表示可选属性能读就读。短名同 iec_edition_from_name。 */
/* 对端装置的 61850 版本档。缺省最新档 Ed2.2（IEC_EDITION_LATEST）。 整套 8-1/9-2 不向下兼容，Ed1 装置须 set_ed。 */
IEC_API int iec_client_set_edition(IecClient *client, int edition);
/* 主站按短名指定对端档；连 Ed1 装置必须调这个。 */
IEC_API int iec_client_set_edition_name(IecClient *client, const char *name);
/* 读当前客户端会话的通讯档数值。 */
IEC_API int iec_client_edition(const IecClient *client);
/* 读当前客户端会话的通讯档短名。 */
IEC_API const char *iec_client_edition_name(const IecClient *client);
/* 对端版本档是否具备 feat。compat 视为全开。 */
IEC_API int iec_client_edition_has(const IecClient *client, int feat);
/* 关闭连接并释放客户端。传入 NULL 无效果。 */
IEC_API void iec_client_destroy(IecClient *client);
/* 连上 MMS。确认应答必须是 0xA1，且服务号对上本次请求。
   ConfirmedError 后面不能剩半截；serviceError 必须带错误类。 */
IEC_API int iec_client_connect(IecClient *client, const char *host, uint16_t port, int timeout_ms);
/* 先 TLS 再 COTP/MMS。ca_file 为 PEM 信任锚，空则走系统信任库。端口常见 3782。 */
IEC_API int iec_client_connect_tls(IecClient *client, const char *host, uint16_t port, int timeout_ms,
                                   const char *ca_file);
/* 客户端证书。随后 connect_tls 送给对端。Windows 上路径不存在时自签。路径超长返回 IEC_ERR_ARG。 */
IEC_API int iec_client_set_tls(IecClient *client, const char *cert_file, const char *key_file);
/* IEC 62351-4：客户端 ACSE 证书。随后关联请求带证书，并校验 AARE 里的服务端证书。 */
IEC_API int iec_client_set_acse_cert(IecClient *client, const char *cert_file, const char *key_file,
                                     const char *ca_file);
/* 关联协商结果。max_pdu 是 MMS PDU 上限；outstanding 是未完成确认请求上限。 */
IEC_API uint32_t iec_client_max_pdu(const IecClient *client);
/* 关联协商的未完成确认请求上限。 */
IEC_API uint32_t iec_client_outstanding(const IecClient *client);
/* 最近一次已发出确认请求的 invokeID。尚未发过确认请求时为 0。确认响应必须带回同一 invokeID。 */
IEC_API uint32_t iec_client_last_invoke(const IecClient *client);
/* 发出读请求但不收响应，占用一条 outstanding。 */
IEC_API int iec_client_post_read(IecClient *client, const char *domain, const char *item);
/* 发出写请求但不收响应，占用一条 outstanding。val 必须刚好是一条 MMS Data。 */
IEC_API int iec_client_post_write(IecClient *client, const char *domain, const char *item, const uint8_t *val, size_t n);
/* 收取一条 MMS PDU（配合 post_read / post_write）。应答必须是 Read 或 Write，invokeID 对上尚未完成的请求。
   等待期间对端来拉文件时先回 FileOpen/Read/Close；夹着的 InformationReport 先入报告队列。
   非阻塞且尚未收齐时返回 IEC_ERR_TIMEOUT，不消耗 outstanding。 */
IEC_API int iec_client_wait_mms(IecClient *client, uint8_t *resp, size_t cap, size_t *out_len);
/* 客户端套接字非阻塞。on 非 0 打开；缺省 0 仍阻塞收满 TPKT。关联前打开则握手也按非阻塞收，缺省关联仍阻塞。 */
IEC_API int iec_client_set_nonblock(IecClient *client, int on);
/* 客户端是否按非阻塞收包。空句柄返回 0。 */
IEC_API int iec_client_nonblock(const IecClient *client);
/* 非阻塞时扫一次套接字：报告入队，确认 PDU 留给 wait_mms。timeout_ms 为 0 只扫一遍。缺省阻塞时只检查已缓存报告。 */
IEC_API int iec_client_poll(IecClient *client, int timeout_ms);
/* 取消指定 invoke 的未完成确认请求。已完成或不存在则失败。Cancel-Response / Cancel-Error 必须带回同一 invoke。 */
IEC_API int iec_client_cancel_invoke(IecClient *client, uint32_t invoke);
/* 一次读/写多个变量。items 是 nitem 个 MMS 名；values 是各成员 Data 依次拼接。
   域名和对象名不能空，且只能是 ISO 646 可打印字符。读请求里若带 specificationWithResult，内容必须是 1 字节 BOOLEAN。
   读应答的访问结果条数、写应答的结果条数都必须等于 nitem。单变量读写只能各有一条结果。
   write_n 的 values 必须刚好是 nitem 条 MMS Data。 */
/* 一次读多个 MMS 变量，各成员 Data 依次排在 dst；任一条失败则整次失败。 */
IEC_API int iec_client_read_n(IecClient *client, const char *domain, const char *const *items, int nitem,
                              uint8_t *dst, size_t cap, size_t *out_len);
/* 一次写多个 MMS 变量。 */
IEC_API int iec_client_write_n(IecClient *client, const char *domain, const char *const *items, int nitem,
                               const uint8_t *values, size_t len);
/* 8-1 AlternateAccess：读数组元素或结构成员。index<0 不选下标；comp 空不选成员。dst 是一条 MMS Data。 */
IEC_API int iec_client_read_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp,
                                uint8_t *dst, size_t cap, size_t *out_len);
/* 8-1 AlternateAccess：写数组元素或结构成员。val 必须刚好是一条 MMS Data。 */
IEC_API int iec_client_write_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp,
                                 const uint8_t *val, size_t n);
/* 读一条服务端主动送来的信息报告。dst/cap 是缓冲区；out_len 写长度。先读这条，再发别的请求。
   PDU 必须是 0xA3，且服务必须是 InformationReport [0]。
   等待期间对端来拉文件时先回 FileOpen/Read/Close，再继续等这条报告。 */
/* 读一条服务端主动送来的信息报告。 */
IEC_API int iec_client_read_report(IecClient *client, uint8_t *dst, size_t cap, size_t *out_len);
/* 读一条已收到的报告，并按可选字段拆开。out/data 均可空。 */
IEC_API int iec_client_parse_report(IecClient *client, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len);
/* 关闭连接，不释放客户端对象。 */
IEC_API void iec_client_close(IecClient *client);
/* domain/item 不能空，且只能是 ISO 646 可打印字符。读应答服务体只能带访问结果列表。
   成功 AccessResult 必须是 MMS Data 标签；包在 0xA0 里时里面也只能是 Data 或失败码。 */
IEC_API int iec_client_read_bool(IecClient *client, const char *domain, const char *item, int *value);
/* domain/item 不能空，且只能是 ISO 646 可打印字符。 */
/* 写成功时响应必须带 Write-Response 成功项，不能只靠“没有错误标签”。写应答服务体只能带写结果。 */
IEC_API int iec_client_write_bool(IecClient *client, const char *domain, const char *item, int value);
/* 读 MMS 浮点叶子。 */
IEC_API int iec_client_read_float(IecClient *client, const char *domain, const char *item, float *value);
/* 写 MMS 浮点叶子。 */
IEC_API int iec_client_write_float(IecClient *client, const char *domain, const char *item, float value);
/* FLOAT64 叶子。读时 32 位浮点会提升成 double；写时按 64 位编码。 */
IEC_API int iec_client_read_double(IecClient *client, const char *domain, const char *item, double *value);
/* 写 MMS FLOAT64 叶子。 */
IEC_API int iec_client_write_double(IecClient *client, const char *domain, const char *item, double value);
/* 读 MMS 无符号整数叶子。 */
IEC_API int iec_client_read_uint(IecClient *client, const char *domain, const char *item, uint32_t *value);
/* 写 MMS 无符号整数叶子。 */
IEC_API int iec_client_write_uint(IecClient *client, const char *domain, const char *item, uint32_t value);
/* INT64U 叶子。读时 32 位无符号会提升成 uint64；写超出 uint32 的值到 INT32U 叶子会被拒绝。 */
IEC_API int iec_client_read_uint64(IecClient *client, const char *domain, const char *item, uint64_t *value);
/* 写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝。 */
IEC_API int iec_client_write_uint64(IecClient *client, const char *domain, const char *item, uint64_t value);
/* INT128U。be 为 16 字节无符号大端。较短 Unsigned 会零扩展；超过目标叶子宽度会被拒绝。 */
IEC_API int iec_client_read_uint128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
/* 写 INT128U；超过目标叶子宽度会被拒绝。 */
IEC_API int iec_client_write_uint128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]);
/* 读 MMS 有符号整数叶子。 */
IEC_API int iec_client_read_int(IecClient *client, const char *domain, const char *item, int32_t *value);
/* 写 MMS 有符号整数叶子。 */
IEC_API int iec_client_write_int(IecClient *client, const char *domain, const char *item, int32_t value);
/* INT64 叶子。读时 32 位整数会提升成 int64；写超出 int32 的值到 INT32 叶子会被拒绝。 */
IEC_API int iec_client_read_int64(IecClient *client, const char *domain, const char *item, int64_t *value);
/* 写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝。 */
IEC_API int iec_client_write_int64(IecClient *client, const char *domain, const char *item, int64_t value);
/* INT128。be 为 16 字节大端二进制补码。较短 INTEGER 会符号扩展；超过 8 字节的值写到较窄叶子会被拒绝。 */
IEC_API int iec_client_read_int128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
/* 写 INT128；超过目标叶子宽度会被拒绝。 */
IEC_API int iec_client_write_int128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]);
/* 写控制结构。顺序是 ctlVal、origin、ctlNum、T、Test、Check。
   ctl_val 是布尔控制值；ctl_num 是序号 0～255；test 非 0 为测试；check 只能是 bit0 同期和 bit1 联锁。 */
IEC_API int iec_client_write_control(IecClient *client, const char *domain, const char *item,
                                     int ctl_val, uint32_t ctl_num, int test, int check);
/* Select：读 SBO。item 可以是 …$SBO、…$SBOw、…$Oper、…$Cancel 或数据对象名（自动加 $SBO）。
   普通选择成功时 dst 写出对象引用 domain/LN$CO$DO；非 SBO 或已被他人选中时失败（空引用）。 */
IEC_API int iec_client_select(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
/* SelectWithValue：写 SBOw。item 可以是 …$SBOw、…$Oper、…$Cancel 或数据对象名（自动加 $SBOw）。 */
IEC_API int iec_client_select_with_value(IecClient *client, const char *domain, const char *item,
                                         int ctl_val, uint32_t ctl_num, int test, int check);
/* Operate：写 Oper。item 规则同 select_with_value，换成 $Oper。 */
IEC_API int iec_client_operate(IecClient *client, const char *domain, const char *item, int ctl_val,
                               uint32_t ctl_num, int test, int check);
/* Cancel：写 Cancel，解除选择。item 规则同 select_with_value，换成 $Cancel。 */
IEC_API int iec_client_control_cancel(IecClient *client, const char *domain, const char *item, int ctl_val,
                                      uint32_t ctl_num, int test, int check);
/* 按 IecCtlCmd 写 Oper/SBOw/Cancel：ctlVal 可以是布尔、双点、整数、浮点；带 origin。
   orCat 只能 0～8；orIdent 最长 64；Check 只能两位；双点 ctlVal 只能 0～3。 */
IEC_API int iec_client_write_control_cmd(IecClient *client, const char *domain, const char *item,
                                         const IecCtlCmd *cmd);
/* TimeActivatedOperate。oper_tm 为 8 字节 UTC，到点才改状态。其它入参同 write_control。 */
IEC_API int iec_client_write_control_tm(IecClient *client, const char *domain, const char *item,
                                        int ctl_val, uint32_t ctl_num, int test, int check,
                                        const uint8_t oper_tm[8]);
/* TimeActivatedOperate：把 item 改成 Oper 再写带 operTm 的控制结构。到点才改过程状态。 */
IEC_API int iec_client_time_operate(IecClient *client, const char *domain, const char *item, int ctl_val,
                                    uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]);
/* 最近一次写请求前面捎带的信息报告：失败是 LastApplError，增强安全成功是 CommandTermination。
   dst/cap 是缓冲区；out_len 写长度，可空。 */
IEC_API int iec_client_control_note(const IecClient *client, uint8_t *dst, size_t cap, size_t *out_len);
/* 解开信息报告 PDU（可带 0xA3 外壳）为 LastApplError / CommandTermination。
   字段缺失、orIdent 装不下、orCat 不在 0～8、Error 不在 0～3、AddCause 不在 0～27、ctlNum 超过 255、对象引用空或非 ISO 646、或报文半截时失败。
   LastApplError 结构后面不能再夹别的项。CntrlObj 写成 domain/LN$CO$DO。 */
/* 解开控制信息报告：失败原因或成功结束通知。 */
IEC_API int iec_parse_control_note(const uint8_t *pdu, size_t len, IecCtlNote *out);
/* 解开本客户端最近一次捎带的控制信息报告。无报告时 IEC_ERR_STATE。 */
IEC_API int iec_client_parse_control_note(const IecClient *client, IecCtlNote *out);
/* 位串。bit0 是报文里的第一位。OptFlds 为 10 位，TrgOps 为 6 位。 */
IEC_API int iec_client_read_bitstr(IecClient *client, const char *domain, const char *item, uint32_t *bits);
/* bits 不能超出 bit_len 位。 */
IEC_API int iec_client_write_bitstr(IecClient *client, const char *domain, const char *item, uint32_t bits, int bit_len);
/* 任意长度 MMS 位串。bytes/dst 的 bit0 在第一字节最高位。 */
IEC_API int iec_client_read_bitstr_bytes(IecClient *client, const char *domain, const char *item, uint8_t *dst,
                                        size_t cap, int *bit_len);
/* 最后一字节未用位必须为 0。 */
IEC_API int iec_client_write_bitstr_bytes(IecClient *client, const char *domain, const char *item,
                                         const uint8_t *bytes, int bit_len);
/* dst/cap 装可见字符串。目标缓冲装不下时失败，不截断。内容须为 ISO 646 可打印字符。 */
IEC_API int iec_client_read_vis(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
/* text 须为 ISO 646 可打印字符。 */
IEC_API int iec_client_write_vis(IecClient *client, const char *domain, const char *item, const char *text);
/* 记下可见字符串上限。未 data_def 时写前按这个上限预检。cap 为 0 清掉，写回按 255。 */
IEC_API int iec_client_set_vis_cap(IecClient *client, const char *domain, const char *item, int cap);
/* 已记下的可见字符串上限。没有则返回 0。 */
IEC_API int iec_client_vis_cap(IecClient *client, const char *domain, const char *item);
/* Unicode255 叶子。读时 VisibleString 会按 UTF-8 文本收下；写时按 MMSString（0x90）编码。
   目标缓冲装不下时失败，不截断。内容须为合法 UTF-8 且不能夹 0。 */
IEC_API int iec_client_read_utf8(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
/* 写 Unicode255，按 MMSString（0x90）编码。 */
IEC_API int iec_client_write_utf8(IecClient *client, const char *domain, const char *item, const char *text);
/* 写八位组，用于报告控制块的 EntryID。data/len 是内容。 */
IEC_API int iec_client_write_octets(IecClient *client, const char *domain, const char *item,
                                    const uint8_t *data, size_t len);
/* 读八位组。dst/cap 装内容；out_len 写长度，可空。 */
IEC_API int iec_client_read_octets(IecClient *client, const char *domain, const char *item, uint8_t *dst,
                                   size_t cap, size_t *out_len);
/* 读 8 字节 UTC。utc 写出时间戳。 */
IEC_API int iec_client_read_utc(IecClient *client, const char *domain, const char *item, uint8_t utc[8]);
/* 写 8 字节 UTC。utc 是要写入的时间戳。 */
IEC_API int iec_client_write_utc(IecClient *client, const char *domain, const char *item, const uint8_t utc[8]);
/* 名字列表。buf 里每行一个 LN$FC$DO。name_class 见 IEC_NAME_*。目标缓冲装不下时失败，不截断。
   domain 若给出则不能空，且只能是 ISO 646 可打印字符。列逻辑设备时 domain 可空。 */
IEC_API int iec_client_name_count(IecClient *client, const char *domain);
/* 列出命名变量。GetNameList 的 moreFollows 若出现必须是 1 字节 BOOLEAN；没带时按 ISO 缺省 TRUE。名字不能空。
   名单后面不能剩半截。moreFollows 只能出现一次。应答服务体只能带名单和 moreFollows。名单里只能是名字，且不能空。 */
IEC_API int iec_client_names(IecClient *client, const char *domain, char *buf, size_t cap);
/* 按对象类列出名字。 */
IEC_API int iec_client_names_of(IecClient *client, const char *domain, int name_class, char *buf, size_t cap);
/* GetServerDirectory。kind 见 IEC_DIR_*。 */
IEC_API int iec_client_directory(IecClient *client, int kind, char *buf, size_t cap);
/* 取服务器里的逻辑设备目录（GetServerDirectory，LOGICAL-DEVICE）。 */
IEC_API int iec_client_server_dir(IecClient *client, char *buf, size_t cap);
/* MMS Identify。vendor/model/revision 都是可见字符串，vcap/mcap/rcap 是各自缓冲区长度。目标缓冲装不下时失败，不截断。
   三段内容须为 ISO 646 可打印字符，且都不能空。厂家、型号、版本和可选语法表各只能出现一次。其余标签失败。 */
IEC_API int iec_client_identify(IecClient *client, char *vendor, size_t vcap, char *model, size_t mcap,
                                char *rev, size_t rcap);
/* GetServerStatus：logical 0 允许改状态，physical 0 运行。均可空。
   请求可以空，或只带 1 字节 extendedDerivation。logical/physical 只能是 0 到 3。
   应答必须各带一次 logical 和 physical；可选 localDetail [2]。其余标签失败。 */
/* 读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行。 */
IEC_API int iec_client_status(IecClient *client, uint32_t *logical, uint32_t *physical);
/* GetDataDefinition。kind 里写 bool/int/uint/float/bitstr/vis/utc/octet/struct。类型描述后面不能剩半截。整数/位串/字符串/八位组/浮点必须带宽度。结构分量必须带名字和类型；数组必须带个数和元素类型。应答必须带且只能带一次 1 字节 mmsDeletable 和一份类型描述。 */
IEC_API int iec_client_data_def(IecClient *client, const char *domain, const char *item, char *kind, size_t cap);
/* GetDataDefinition 嵌套文本，如 struct{stVal:bool,q:bitstr} 或 array[4]:float。类型描述后面不能剩半截。
   结构分量必须带名字和类型；数组必须带个数和元素类型。 */
IEC_API int iec_client_data_def_text(IecClient *client, const char *domain, const char *item, char *text, size_t cap);
/* 数据集。名字是 LN$数据集。读回各成员的 MMS Data 依次排在缓冲区里。 */
IEC_API int iec_client_dataset_names(IecClient *client, const char *domain, char *buf, size_t cap);
/* 先拉目录，访问结果条数必须等于成员数。成功结果必须是 MMS Data 标签。 */
IEC_API int iec_client_read_dataset(IecClient *client, const char *domain, const char *item, uint8_t *dst,
                                    size_t cap, size_t *out_len);
/* GetDataSetDirectory。应答里域名和成员名必须成对，且必须带且只能带一次 1 字节 mmsDeletable。名单后面不能剩半截。
   应答服务体只能带 mmsDeletable 和成员表。成员表里只能是 SEQUENCE，且每条必须带 ObjectName。 */
IEC_API int iec_client_dataset_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap);
/* members 是 nmem 个 MMS 成员名。至少要有一个成员。domain/item/成员名只能是 ISO 646 可打印字符。
   应答必须是 DefineNamedVariableList 空响应。 */
IEC_API int iec_client_create_dataset(IecClient *client, const char *domain, const char *item,
                                      const char *const *members, int nmem);
/* SetDataSetValues。values/len 是各成员 MMS Data 依次拼接。写入 Data 必须刚好是若干条 TLV，且每条必须是 MMS Data 标签。
   写结果条数必须等于写入的 Data 条数。 */
IEC_API int iec_client_write_dataset(IecClient *client, const char *domain, const char *item,
                                     const uint8_t *values, size_t len);
/* 应答必须带且只能各带一次 numberMatched 和 numberDeleted；两者都非 0 才算删掉。
   应答服务体只能带这两个计数。 */
IEC_API int iec_client_delete_dataset(IecClient *client, const char *domain, const char *item);
/* MMS 文件。frsm 是 fileOpen 返回的句柄；size 是文件长度，可空。
   应答必须带且只能带一份 frsmID 和一份 sizeOfFile。应答服务体只能带 frsmID 和文件属性。
   FileAttributes 必须带 sizeOfFile。
   more 非 0 表示还有后续块。from/to 是改名前和改名后。
   文件名只能是 ISO 646 可打印字符。 */
/* 打开远端文件，写出句柄和长度。 */
IEC_API int iec_client_file_open(IecClient *client, const char *name, int32_t *frsm, uint32_t *size);
/* moreFollows 若出现必须是 1 字节 BOOLEAN；没带时按 ISO 缺省 TRUE。
   fileData 和 moreFollows 各只能出现一次，并要穿过确认 PDU 和高位服务标签。
   应答服务体只能带 fileData 和 moreFollows。 */
/* 按句柄读一块远端文件内容。 */
IEC_API int iec_client_file_read(IecClient *client, int32_t frsm, uint8_t *dst, size_t cap, size_t *out_len, int *more);
/* FileClose 必须带 frsmID。应答应为空。 */
IEC_API int iec_client_file_close(IecClient *client, int32_t frsm);
/* FileDelete 应答应为空。 */
IEC_API int iec_client_file_delete(IecClient *client, const char *name);
/* FileRename 应答应为空。 */
IEC_API int iec_client_file_rename(IecClient *client, const char *from, const char *to);
/* 文件目录应答服务体只能带条目表和 moreFollows。条目必须是 SEQUENCE，且必须带 FileName 和 FileAttributes。
   FileName 不能空；FileAttributes 必须带 sizeOfFile。 */
IEC_API int iec_client_file_dir(IecClient *client, char *buf, size_t cap);
/* GetFileAttributeValues：size 写文件长度，mtime 写 lastModified（Unix 秒，与 UTC 对表），均可空。
   lastModified 若出现则必须是 GeneralizedTime YYYYMMDDHHMMSSZ。size 和 lastModified 各只能出现一次。
   1 字节的 0x81 当 moreFollows，不当 lastModified。FileAttributes 里不认识的标签失败。 */
/* 读远端文件长度和最近修改时间。 */
IEC_API int iec_client_file_attr(IecClient *client, const char *name, uint32_t *size, uint32_t *mtime);
/* SetFile：MMS ObtainFile。源文件在服务端则进程内复制；否则服务端向本客户端 FileOpen 拉取。
   客户端用 iec_client_file_add 准备源文件。FileOpen 应答必须带 frsmID 和 sizeOfFile。FileClose 应答应为空。
   对端文件确认解不开时，原 ObtainFile 回文件语法错并结束这次拉取。只有发起拉取的连接可以回确认。
   ObtainFile 应答应为空。 */
/* 把源文件拉到服务端目标名（对端来取或进程内复制）。 */
IEC_API int iec_client_file_obtain(IecClient *client, const char *source, const char *dest);
/* 客户端侧文件，供对端 ObtainFile 来拉。最多 256 份，单份最多 64MiB。
   对端 FileOpen/Read/Close 解不开或文件不存在时回 ConfirmedError，不断开本端正在等的请求。
   关联断开后清掉打开的文件句柄。 */
/* 在客户端侧准备文件，供对端来拉。 */
IEC_API int iec_client_file_add(IecClient *client, const char *name, const void *data, size_t len);
/* 客户端作为文件服务时的 FileRead 块长。n 为 0 恢复 4096。缺省仍是 4096。 */
IEC_API int iec_client_set_file_chunk(IecClient *client, size_t n);
/* 读客户端作为文件服务时的 FileRead 块长。 */
IEC_API size_t iec_client_file_chunk(const IecClient *client);
/* GetFile：连续 FileOpen/FileRead/FileClose，把内容写入 dst。out_len 写长度，可空。 */
IEC_API int iec_client_file_get(IecClient *client, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
/* 读出缓冲或非缓冲报告控制块当前各属性。item 是 LN$BR$实例 或 LN$RP$实例。 */
IEC_API int iec_client_get_rcb(IecClient *client, const char *domain, const char *item, IecRcbInfo *info);
/* 读出 GOOSE 控制块当前各属性。item 是 LN$GO$控制块。 */
IEC_API int iec_client_get_gocb(IecClient *client, const char *domain, const char *item, IecGoCbInfo *info);
/* 读出组播或单播采样值控制块当前各属性。item 是 LN$MS$ 或 LN$US$ 控制块。 */
IEC_API int iec_client_get_svcb(IecClient *client, const char *domain, const char *item, IecSvCbInfo *info);
/* 读出定值组控制块当前各属性。item 如 LLN0$SP$SGCB。 */
IEC_API int iec_client_get_sgcb(IecClient *client, const char *domain, const char *item, IecSgCbInfo *info);
/* 切换当前生效的定值组 / 选定要编辑的定值组 / 确认编辑组。sg 从 1 起。item 是 LN$SP$SGCB。SGCB 已被别的客户端预留时失败。 */
IEC_API int iec_client_sg_select_active(IecClient *client, const char *domain, const char *item, uint32_t sg);
/* 选定要编辑的定值组，组号从 1 起。 */
IEC_API int iec_client_sg_select_edit(IecClient *client, const char *domain, const char *item, uint32_t sg);
/* 确认编辑组，新定值要等切换到激活组后才读到。 */
IEC_API int iec_client_sg_confirm(IecClient *client, const char *domain, const char *item);
/* 读出日志控制块当前各属性。item 是 LN$LG$控制块。 */
IEC_API int iec_client_get_lcb(IecClient *client, const char *domain, const char *item, IecLcbInfo *info);
/* 打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志。定值组没有这项。 */
IEC_API int iec_client_cb_enable(IecClient *client, const char *domain, const char *item, int enabled);
/* 读控制块当前是否已打开。enabled 写出 0 关、1 开。 */
IEC_API int iec_client_cb_enabled(IecClient *client, const char *domain, const char *item, int *enabled);
/* 对该报告发总召唤，立刻上送当前数据集。item 是 LN$BR$或 LN$RP$实例。 */
IEC_API int iec_client_report_gi(IecClient *client, const char *domain, const char *item);
/* 清空缓冲报告里已缓存的条目。非缓冲报告没有这项。item 是 LN$BR$实例。RptEna 为真时失败。 */
IEC_API int iec_client_report_purge(IecClient *client, const char *domain, const char *item);
/* 按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告。非缓冲报告没有这项。id 为 8 字节。RptEna 为真时失败。 */
IEC_API int iec_client_report_sync(IecClient *client, const char *domain, const char *item, const uint8_t id[8]);
/* 设置报告可选字段（是否带序号、时标、数据集名等，10 位，见 IEC_RPT_*）。报告已打开时不能改。
   服务端只接受 9 或 10 位；bit0 不能置。 */
IEC_API int iec_client_report_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
/* 设置报告触发条件（数据变化、品质变化、总召唤等，6 位）。报告已打开时不能改。 */
IEC_API int iec_client_report_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits);
/* 设置报告缓冲等待时间（毫秒，到期再发）。报告已打开时不能改。 */
IEC_API int iec_client_report_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
/* 设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）。报告已打开时不能改。 */
IEC_API int iec_client_report_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
/* 设置报告标识字符串。报告已打开时不能改。rptid 只能是 ISO 646 可打印字符。 */
IEC_API int iec_client_report_rptid(IecClient *client, const char *domain, const char *item, const char *rptid);
/* 设置报告关联的数据集。找不到数据集则失败。报告已打开时不能改。 */
IEC_API int iec_client_report_datset(IecClient *client, const char *domain, const char *item, const char *datset);
/* 设置 GOOSE 事件后最短重传间隔（毫秒）。正在发布时不能改。 */
IEC_API int iec_client_gocb_mintime(IecClient *client, const char *domain, const char *item, uint32_t ms);
/* 设置 GOOSE 稳定后心跳重传间隔（毫秒）。正在发布时不能改。 */
IEC_API int iec_client_gocb_maxtime(IecClient *client, const char *domain, const char *item, uint32_t ms);
/* 设置 GOOSE 应用标识。正在发布时不能改。组态改了配置版本加一。 */
IEC_API int iec_client_gocb_goid(IecClient *client, const char *domain, const char *item, const char *goid);
/* 设置 GOOSE 关联的数据集。找不到数据集则失败。正在发布时不能改。 */
IEC_API int iec_client_gocb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
/* 设置 GOOSE 报文里整数是否定长编码。第 2.1 版起才有；正在发布时不能改。组态改了配置版本加一。 */
IEC_API int iec_client_gocb_fixed(IecClient *client, const char *domain, const char *item, int enable);
/* 设置采样率。超过 65535 失败。正在发布时不能改。组态改了配置版本加一。 */
IEC_API int iec_client_svcb_smprate(IecClient *client, const char *domain, const char *item, uint32_t rate);
/* 设置组播/单播采样标识。正在发布时不能改。组态改了配置版本加一。 */
IEC_API int iec_client_svcb_svid(IecClient *client, const char *domain, const char *item, const char *svid);
/* 设置采样模式：只能 0/1/2。第 1 版没有这项。正在发布时不能改。 */
IEC_API int iec_client_svcb_smpmod(IecClient *client, const char *domain, const char *item, uint32_t mod);
/* 设置采样同步标识：0 未同步，1 本地，2 全局。正在发布时不能改。组态改了配置版本加一。 */
IEC_API int iec_client_svcb_smpsynch(IecClient *client, const char *domain, const char *item, uint32_t synch);
/* 设置一帧以太网里装几个采样块（1～255）。正在发布时不能改。 */
IEC_API int iec_client_svcb_noasdu(IecClient *client, const char *domain, const char *item, uint32_t n);
/* 设置采样值可选字段（时标、采样率等，8 位，见 IEC_SVOPT_*）。正在发布时不能改。 */
IEC_API int iec_client_svcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
/* 设置采样值报文里整数是否定长编码。第 2.1 版起才有；正在发布时不能改。组态改了配置版本加一。 */
IEC_API int iec_client_svcb_fixed(IecClient *client, const char *domain, const char *item, int enable);
/* 设置采样值关联的数据集。找不到数据集则失败。正在发布时不能改。 */
IEC_API int iec_client_svcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
/* 设置日志触发条件（数据变化等，6 位）。正在记日志时不能改。 */
IEC_API int iec_client_lcb_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits);
/* 设置日志完整性周期（毫秒；0 表示不按周期记）。正在记日志时不能改。 */
IEC_API int iec_client_lcb_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
/* 设置日志缓冲等待时间（毫秒）。正在记日志时不能改。 */
IEC_API int iec_client_lcb_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
/* 设置日志关联的数据集。找不到数据集则失败。正在记日志时不能改。 */
IEC_API int iec_client_lcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
/* 设置日志引用（记到哪本日志）。空串失败。正在记日志时不能改。 */
IEC_API int iec_client_lcb_logref(IecClient *client, const char *domain, const char *item, const char *logref);
/* 设置日志条目要带哪些可选字段（序号、时标等，8 位）。正在记日志时不能改。 */
IEC_API int iec_client_lcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
/* 预留控制块。非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放。
   第 1 版缓冲报告没有剩余秒；第 2 版定值组没有剩余秒；组播采样值和 GOOSE 没有这项。
   BRCB/SGCB 的秒数不能为负，换成毫秒也不能超过 32 位无符号。
   item 是控制块或已带 $Resv / $ResvTms。 */
/* 预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放。 */
IEC_API int iec_client_cb_reserve(IecClient *client, const char *domain, const char *item, int32_t resv_tms);
/* 读预留状态。非缓冲报告/单播采样值写出 0 或 1；缓冲报告/定值组写出剩余秒，独占为 -1。 */
IEC_API int iec_client_cb_reserved(IecClient *client, const char *domain, const char *item, int32_t *resv_tms);
/* 读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）。item 是控制块名或已带 $DstAddress。 */
IEC_API int iec_client_read_phyaddr(IecClient *client, const char *domain, const char *item, uint8_t mac[6],
                                    uint8_t *prio, uint16_t *vlan, uint16_t *appid);
/* 写 GOOSE/采样值目的地址。PRIORITY 0–7，VLAN-ID 0–4095；GOOSE APPID 只能 0000–3FFF，采样值只能 4000–7FFF；越界返回 IEC_ERR_ARG。正在发布时不能改。组态改了配置版本加一。 */
IEC_API int iec_client_write_phyaddr(IecClient *client, const char *domain, const char *item, const uint8_t mac[6],
                                     uint8_t prio, uint16_t vlan, uint16_t appid);
/* MMS 日志。journal 是日志名。
   GetJournalStatus 走 reportJournalStatus(68)；entries 写出当前条数，可空。
   QueryLogAfter：entry/n 是 EntryID，只取这条之后。本库发出 8 字节，与 LCB OldEntr/NewEntr 相同；也接受 4 字节。 */
/* 读指定日志的全部条目到 buf。注解可以是空串或 1 个字符；listOfVariables 里的数据不当注解。
   翻页用 JournalEntry 第一条 0x80 当 EntryID，occurrenceTime 不当标识。
   JournalEntry 必须带 occurrenceTime，以及 data 或 annotation。应答服务体只能带条目表和 moreFollows。
   条目表里只能是 JournalEntry SEQUENCE。data 形式必须带 listOfVariables，每条变量名后面只能有一条 MMS Data。 */
/* 读指定日志的全部条目到 buf。 */
IEC_API int iec_client_log_read(IecClient *client, const char *journal, char *buf, size_t cap);
/* QueryLog 的 Journal 变量。dst 依次排出各条 listOfVariables 里的 MMS Data；out_len 可空。
   翻页用 JournalEntry 第一条 0x80 当 EntryID。条目必须带 occurrenceTime，以及 data 或 annotation。
   应答服务体只能带条目表和 moreFollows。条目表里只能是 JournalEntry SEQUENCE。每条 Journal-Variable 名字后面只能有一条 Data，且必须是 MMS Data 标签。LCB 记下的变量名写成 domain/LN$FC$数据名。 */
/* 读日志条目的 Journal 变量 MMS Data。 */
IEC_API int iec_client_log_vars(IecClient *client, const char *journal, uint8_t *dst, size_t cap, size_t *out_len);
/* QueryLogAfter。entry/n 是 EntryID，只能 4 或 8 字节；n 为 0 时读全部。
   翻页用 JournalEntry 第一条 0x80，不用 occurrenceTime。条目表里只能是 JournalEntry SEQUENCE。
   data 形式必须带 listOfVariables，每条变量名后面只能有一条 MMS Data。 */
/* 只读指定条目标识之后的日志条目。 */
IEC_API int iec_client_log_after(IecClient *client, const char *journal, const uint8_t *entry, size_t n,
                                 char *buf, size_t cap);
/* initializeJournal。应答必须带且只能带一个删除条数。应答服务体只能带这个条数。 */
IEC_API int iec_client_log_clear(IecClient *client, const char *journal);
/* reportJournalStatus。应答必须带且只能带一个 currentEntries 和一次 1 字节 mmsDeletable。
   条数和 mmsDeletable 要穿过确认 PDU 和高位服务标签。应答服务体只能带这两项。 */
IEC_API int iec_client_log_status(IecClient *client, const char *journal, uint32_t *entries);
/* GetServerDirectory(LOG)：MMS GetNameList 对象类 8。buf 每行一个日志名。 */
IEC_API int iec_client_log_names(IecClient *client, char *buf, size_t cap);
/* GetLogicalDeviceDirectory：从命名变量列表抽出逻辑节点名。 */
IEC_API int iec_client_ln_dir(IecClient *client, const char *domain, char *buf, size_t cap);
/* GetLogicalNodeDirectory。ln 是逻辑节点名；acsi 见 IEC_LN_*；buf 每行一个 MMS 名。ln 只能是 ISO 646 可打印字符。 */
IEC_API int iec_client_ln_objects(IecClient *client, const char *domain, const char *ln, int acsi, char *buf,
                                  size_t cap);
/* GetDataDirectory：数据对象下的数据属性名，item 是 LN$FC$DO。分量必须带非空名字，名字后面是类型。
   GetAllDataDefinition：item 只写逻辑节点名时列出该 LN 下各 LN$FC$DO。
   分量名不能空，且须为 ISO 646。结构类型要穿过确认 PDU 和服务标签。
   结构里只能是分量 SEQUENCE。找到结构分量后，同一层后面不能再夹别的项。 */
/* 列出数据对象下的数据属性名。 */
IEC_API int iec_client_data_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap);
/* GetAllDataValues：读该 LN 下各数据对象 MMS Data（不含报告/GOOSE/SVCB），依次排在 dst。
   每个数据对象一条 AccessResult；成功结果必须是 MMS Data 标签。 */
IEC_API int iec_client_read_all(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap,
                                size_t *out_len);
/* 列出该 LN 下各类控制块 MMS 名（GetLogicalNodeDirectory 的汇总）。
   7-2 GetAllCBValues 要当前值，用 iec_client_all_cb_values。 */
IEC_API int iec_client_all_cb(IecClient *client, const char *domain, const char *ln, char *buf, size_t cap);
/* GetAllCBValues：按控制块读出当前 MMS Data（RptEna/GoEna/SvEna 等），依次排在 dst。 */
IEC_API int iec_client_all_cb_values(IecClient *client, const char *domain, const char *ln, uint8_t *dst,
                                     size_t cap, size_t *out_len);
/* QueryLogByTime。start_ms/stop_ms 是 Unix 秒，与条目时间转成的秒比较。
   线上 rangeStart/rangeStop 必须是成对的 6 字节 BinaryTime。 */
IEC_API int iec_client_log_by_time(IecClient *client, const char *journal, uint32_t start_ms, uint32_t stop_ms,
                                   char *buf, size_t cap);
/* 控制块 DatSet 第 index 个成员。GoCB / MSVCB / LCB 共用。 */
IEC_API int iec_client_ds_ref(IecClient *client, const char *domain, const char *cb, int index, char *buf,
                              size_t cap);
/* 成员在 DatSet 里的序号，从 0 起。 */
IEC_API int iec_client_ds_element(IecClient *client, const char *domain, const char *cb, const char *member,
                                  int *index);
/* GetGoReference：gocb 是 LN$GO$控制块，index 从 0 起，buf 写出数据集成员 MMS 名。 */
IEC_API int iec_client_goose_ref(IecClient *client, const char *domain, const char *gocb, int index, char *buf,
                                 size_t cap);
/* GetGOOSEElementNumber：member 是数据集成员 MMS 名，index 写出从 0 起的序号。 */
IEC_API int iec_client_goose_element(IecClient *client, const char *domain, const char *gocb, const char *member,
                                     int *index);
/* GetMSVReference / GetUSVReference。svcb 是 LN$MS$ 或 LN$US$ 控制块。 */
IEC_API int iec_client_sv_ref(IecClient *client, const char *domain, const char *svcb, int index, char *buf,
                              size_t cap);
/* 取采样值数据集成员序号（GetMSVElementNumber / GetUSVElementNumber）。 */
IEC_API int iec_client_sv_element(IecClient *client, const char *domain, const char *svcb, const char *member,
                                  int *index);
/* MMS Cancel：取消最近一次确认请求的 invoke。连接仍可用。无未完成请求时失败。 */
IEC_API int iec_client_cancel(IecClient *client);
/* MMS Abort，对应 ACSI Abort。成功后连接不再发请求。 */
IEC_API int iec_client_abort(IecClient *client);
/* MMS Conclude，对应 ACSI Release。成功后连接不再发请求。Conclude-Response 应为空。 */
IEC_API int iec_client_release(IecClient *client);
/* 最近一次客户端错误文本。没有错误时是空串。 */
IEC_API const char *iec_client_last_error(const IecClient *client);

#ifdef __cplusplus
}
#endif

