/* model.h：MMS 查找、编码与套接字接口。 */
#include <stdio.h>
/* 节点及其已写触发选项的祖先合起来的 DA TrgOps。
   node 数据节点。 */
uint8_t iec_node_da_trg(const IecNode *node);
/* 解析 LN$FC$DO$DA。out 写出叶子，fc 写出功能约束。
   model 模型句柄；domain MMS 域名；item MMS 对象名；out 输出；fc 功能约束；fc_cap。 */
int iec_model_lookup_mms(IecModel *model, const char *domain, const char *item, IecNode **out, char *fc, size_t fc_cap);
/* 拆开 LN$FC$名字$属性。fc 传 "GO"、"MS" 这种功能约束。
   item MMS 对象名；fc 功能约束；ln 逻辑节点名；ln_cap；name 名字；name_cap；attr 属性名。 */
int iec_mms_attr(const char *item, const char *fc, char *ln, size_t ln_cap, char *name, size_t name_cap,
                 const char **attr);
/* 取出 MMS 布尔。 */
int iec_mms_bool(const uint8_t *p, size_t n, int *v);
/* 把节点编成 MMS Data。with_fc_filter 非 0 时按 fc 过滤子节点。
   b BER 缓冲；node 数据节点；fc 功能约束；with_fc_filter。 */
int iec_encode_data(IecBuf *b, IecNode *node, const char *fc, int with_fc_filter);
/* GetDataValues 读完后，transient 数据对象的脉冲状态回到缺省。空节点忽略。 */
void iec_node_consume_transient(IecNode *node);
/* 把 MMS Data 写回节点。client_id 给控制用；mms_err 写出 MMS 错误码，可空。
   model 模型句柄；node 数据节点；p 当前缓冲；n 长度或个数；fc 功能约束；client_id 客户端编号；mms_err。 */
int iec_apply_data(IecModel *model, IecNode *node, const uint8_t *p, size_t n, const char *fc,
                   uint32_t client_id, int *mms_err);
/* 处理 LN$SP$SGCB$属性。不是定值控制块时返回 1。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；encoded；mms_err。 */
int iec_sg_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
               IecBuf *encoded, int *mms_err, uint32_t client_id);
/* 数据对象能否被取代。有 stVal 或浮点成员就可以。
   doo 数据对象。 */
int iec_can_substitute(const IecNode *doo);
/* 处理 LN$SV$数据对象$subEna|subVal|subQ|subID。不是取代引用时返回 1。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；encoded；mms_err。 */
int iec_sub_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
                IecBuf *encoded, int *mms_err);
/* 节点在数据集中的下标。不是成员返回 -1。
   ds 数据集；node 数据节点。 */
int iec_ds_index(const IecDataSet *ds, const IecNode *node);
/* 按 LN$数据集名找数据集。找不到返回 NULL。
   model 模型句柄；domain MMS 域名；item MMS 对象名。 */
IecDataSet *iec_ds_by_item(IecModel *model, const char *domain, const char *item);
/* 按逻辑设备和名字找数据集。 */
IecDataSet *iec_ds_find(IecModel *model, IecLd *ld, const char *name);
/* 按引用文本找数据集。 */
IecDataSet *iec_ds_find_ref(IecModel *model, IecLd *ld, IecNode *ln, const char *text);
/* 从 MMS Data 取出可见字符串（标签 0x8A）。cap 含结尾 0。 */
int iec_mms_take_vis(const uint8_t *p, size_t n, char *dst, size_t cap);
/* 绑定控制块数据集。空串清空。换数据集时 ConfRev 加一。找不到返回 -1。 */
int iec_cb_bind_datset(IecModel *model, IecLd *ld, IecNode *ln, const char *text, IecDataSet **dsp, uint32_t *conf_rev);
/* 8-1 对象引用 domain/LN$FC$name。装不下返回 -1，不截断。 */
int iec_cb_obj_ref(const IecLd *ld, const IecNode *ln, const char *fc, const char *name, char *dst, size_t cap);
/* BinaryTime 6 字节内容转 UTC 布局。raw 至少 6 字节。 */
void iec_btime6_to_utc(const uint8_t *raw, size_t n, uint8_t utc[8]);
/* Ed2 订阅监视：按 SCL 已有的 GoCBRef/SvCBRef 填写 St/SimSt/LastStNum/ConfRevNum。 */
void iec_watch_refresh(IecModel *model);
/* 节点编成 LN$FC$DO$…，给数据集目录用。
   node 数据节点；item MMS 对象名；cap 缓冲容量。 */
int iec_node_mms_item(const IecNode *node, char *item, size_t cap);
/* 数据集第 i 个成员的功能约束。节点自带 fc 时用节点的，否则用 mem_fc。 */
const char *iec_ds_fc_at(const IecDataSet *ds, int i);
/* 数据集第 i 个成员的 LN$FC$… 名。整 DO 成员用 mem_fc。 */
int iec_ds_item_at(const IecDataSet *ds, int i, char *item, size_t cap);
/* item 是否含 $FC$。fc 是 IEC_FC_*。
   item MMS 对象名；fc 功能约束。 */
int iec_item_has_fc(const char *item, int fc);
/* item 是 LN$数据集；members 是 nmem 个 MMS 成员名。
   model 模型句柄；domain MMS 域名；item MMS 对象名；members 数据集成员名；nmem 成员个数。 */
int iec_ds_create(IecModel *model, const char *domain, const char *item, const char *const *members, int nmem);
/* 只能删动态数据集，还被控制块引用时不删。 */
int iec_ds_delete(IecModel *model, const char *domain, const char *item);
/* 改 SCL 装入的预配置数据集。 */
int iec_ds_modify(IecModel *model, const char *domain, const char *item, const char *const *members, int nmem);
/* 数据集 MMS 引用，如 DEMOLD0/LLN0$dsMeas。没有数据集时 dst 置空并失败。 */
int iec_ds_mms_ref(const IecDataSet *ds, char *dst, size_t cap);
/* 数据集成员 8-1 对象引用，如 DEMOLD0/GGIO1$ST$Ind1$stVal。装不下返回 -1。 */
int iec_ds_mem_mms_ref(const IecDataSet *ds, int i, char *dst, size_t cap);
/* 数据变化通知报告、GOOSE、日志控制块。reason 是 IEC_TRG_*。
   model 模型句柄；node 数据节点；reason 触发原因。 */
void iec_report_on_change(IecModel *model, IecNode *node, int reason);
/* 状态号加一，序号清零，按 T1 开始重传。 */
void iec_goose_on_change(IecModel *model, IecNode *node);
/* 数据集变化且 LogEna 时写入日志。 */
void iec_lcb_on_change(IecModel *model, IecNode *node, int reason);
/* 处理 LN$LG$控制块$属性。不是日志控制块时返回 1。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；encoded；mms_err。 */
int iec_lcb_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
                IecBuf *encoded, int *mms_err);
/* 处理 LN$GO$控制块$属性。不是 GOOSE 引用时返回 1。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；encoded；mms_err。 */
int iec_goose_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
                  IecBuf *encoded, int *mms_err);
/* 控制块或控制块属性的 MMS 读写。不是控制块引用时返回 1。
   整块读写按当前版本的属性顺序编/解 STRUCT。 */
int iec_cb_mms(IecModel *model, const char *domain, const char *item, int is_write, const uint8_t *data, size_t data_n,
               IecBuf *encoded, int *mms_err, uint32_t client_id);
/* 控制块 TypeDescription。不是控制块返回 1；找不到或版本没有该属性返回 -1。 */
int iec_cb_type(IecModel *model, const char *domain, const char *item, IecBuf *out);
/* 控制块 GetDataDirectory。不是控制块返回 1。 */
int iec_cb_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
/* 控制块 GetDataDefinition 短名。不是控制块返回 1。 */
int iec_cb_kind(IecModel *model, const char *domain, const char *item, char *kind, size_t cap);
/* 控制块 GetDataDefinition 文本。不是控制块返回 1。 */
int iec_cb_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap);
/* GetNameList：列出该域控制块名及属性。put 返回非 0 失败。 */
int iec_cb_list_vars(const IecModel *model, const char *domain, int (*put)(void *u, const char *item), void *u);
/* 处理 LN$MS$ / LN$US$ 控制块属性。不是采样值引用时返回 1。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；
   client_id 客户端编号（USVCB.Resv）；encoded；mms_err。 */
int iec_sv_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
               uint32_t client_id, IecBuf *encoded, int *mms_err);
/* 把一条报告套进 MMS 信息报告。dst/cap 是缓冲区。
   model 模型句柄；index 下标，从 0 起；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_report_encode_mms(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len);
/* 处理 LN$BR|RP$控制块$属性。不是报告引用时返回 1。
   model 模型句柄；item MMS 对象名；is_write 非 0 写；data 字节内容；data_n data 长度；client_id 客户端编号；encoded；mms_err。 */
int iec_rcb_mms(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n,
                uint32_t client_id, IecBuf *encoded, int *mms_err);
/* 未确认信息报告。report/n 是报告结构。
   b BER 缓冲；report；n 长度或个数。 */
int iec_mms_report(IecBuf *b, const uint8_t *report, size_t n);
/* 分发一条 MMS 确认请求。client_id 区分连接。
   model 模型句柄；req 请求缓冲，用完释放；req_len；resp 响应缓冲；client_id 客户端编号。 */
int iec_mms_handle(IecModel *model, const uint8_t *req, size_t req_len, IecBuf *resp, uint32_t client_id);
/* 超长 PDU 等用拒识。reason 见 IEC_MMS_REJECT_*。 */
int iec_mms_reject_pdu(IecBuf *resp, uint32_t invoke, uint32_t reason);
/* COTP 连接请求/确认。src_ref、dst_ref 是传输引用。
   tpkt_payload；n 长度或个数；src_ref。 */
int iec_osi_cr(const uint8_t *tpkt_payload, size_t n, uint16_t *src_ref);
/* 编码 COTP 连接确认。 */
int iec_osi_cc(IecBuf *out, uint16_t dst_ref, uint16_t src_ref);
/* 识别 COTP 连接确认。 */
int iec_osi_cc_ok(const uint8_t *tpkt_payload, size_t n);
/* 识别 COTP 断开。 */
int iec_osi_dr_ok(const uint8_t *tpkt_payload, size_t n);
/* 从 COTP CR/CC 取出被叫 TSEL。 */
int iec_osi_cotp_called_tsel(const uint8_t *tpkt_payload, size_t n, const uint8_t **sel, uint8_t *sel_n);
/* 被叫 TSEL 必须与本端选择子一致。 */
int iec_osi_cotp_tsel_ok(const uint8_t *tpkt_payload, size_t n, const IecOsiAddr *a);
/* 关联应答用户数据里必须带 AARE，且 result 为接受。 */
int iec_osi_aare_ok(const uint8_t *user, size_t n);
/* 关联请求用户数据里必须带且只能带一份 AARQ。 */
int iec_osi_aarq_ok(const uint8_t *user, size_t n);
/* 本端配置了被叫 AP-title 或 AE-qualifier 时，AARQ 必须带上相同值。 */
int iec_osi_aarq_ap_ok(const uint8_t *user, size_t n, const IecOsiAddr *a);
/* 关联会话用户数据必须是一份表示层 CP/CPA（0x31）。 */
int iec_osi_cp_ok(const uint8_t *user, size_t n);
/* 关联 CP/CPA 的被叫 PSEL 必须与本端选择子一致。 */
int iec_osi_cp_psel_ok(const uint8_t *user, size_t n, const IecOsiAddr *a);
/* 解析会话 SPDU。si 写出会话标识，user 指向用户数据。
   p 当前缓冲；n 长度或个数；si；user 传给回调的指针；user_len。 */
int iec_osi_parse_spdu(const uint8_t *p, size_t n, int *si, const uint8_t **user, size_t *user_len);
/* CONNECT/ACCEPT 必须带主叫 SSEL；被叫 SSEL 必须与本端选择子一致。 */
int iec_osi_ses_ssel_ok(const uint8_t *p, size_t n, const IecOsiAddr *a);
/* CONNECT/ACCEPT 必须带协议选项、会话版本和用户需求。 */
int iec_osi_ses_cn_ok(const uint8_t *p, size_t n);
/* 从会话用户数据里抽出 MMS。 */
int iec_osi_extract_mms(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len);
/* 关联后的数据传送必须是 fully-encoded-data，PDV 上下文 3，里面一条 MMS。 */
int iec_osi_extract_mms_data(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len);
/* 关联 CP/CPA 必须是一条 PDV，里面一条 ACSE。 */
int iec_osi_extract_mms_assoc(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len);
/* 编码缺省 OSI 地址的关联请求。 */
int iec_osi_associate_request(IecBuf *out);
/* 编码缺省 OSI 地址的关联响应。 */
int iec_osi_associate_response(IecBuf *out, const uint8_t *initiate, size_t initiate_len);
/* 把 MMS 装进会话数据传送。
   out 输出；mms MMS PDU；n 长度或个数。 */
int iec_osi_data(IecBuf *out, const uint8_t *mms, size_t n);
/* 编码 MMS Initiate 请求。 */
int iec_mms_initiate_request(IecBuf *b);
/* invoke 是请求序号；domain/item 是对象名。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名。 */
int iec_mms_read_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item);
/* 编码读请求，一份里可含多个条目。 */
int iec_mms_read_request_n(IecBuf *b, uint32_t invoke, const char *domain, const char *const *items, int nitem);
/* 编码带 AlternateAccess 的读请求。 */
int iec_mms_read_request_alt(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int index,
                             const char *comp);
/* 编码带 AlternateAccess 的写请求。 */
int iec_mms_write_request_alt(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int index, const char *comp,
                              const uint8_t *val, size_t n);
/* 编码一条已编好的 MMS Data 写请求。 */
int iec_mms_write_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t *val, size_t n);
/* 写多个变量。 */
int iec_mms_write_data_n(IecBuf *b, uint32_t invoke, const char *domain, const char *const *items, int nitem,
                         const uint8_t *values, size_t len);
/* 编码布尔写请求。 */
int iec_mms_write_bool_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int value);
/* 编码浮点写请求。 */
int iec_mms_write_float_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, float value);
/* 编码 FLOAT64 写请求。 */
int iec_mms_write_float64_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, double value);
/* 编码写八位组的 MMS 请求。 */
int iec_mms_write_octets_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                 const uint8_t *data, size_t n);
/* 写 PHYCOMADDR（GoCB/SvCB DstAddress）。 */
int iec_mms_write_phyaddr_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                  const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
/* 编码 UTC 写请求。 */
int iec_mms_write_utc_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t utc[8]);
/* 编码无符号写请求。 */
int iec_mms_write_uint_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, uint32_t value);
/* 编码 INT64U 写请求。 */
int iec_mms_write_uint64_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, uint64_t value);
/* 编码 INT128U 写请求。 */
int iec_mms_write_uint128_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t be[16]);
/* 从读响应取出 INT128U；较短 Unsigned 会零扩展到 16 字节。 */
int iec_mms_read_uint128(const uint8_t *pdu, size_t n, uint8_t be[16]);
/* 编码有符号写请求。 */
int iec_mms_write_int_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int32_t value);
/* 编码 INT64 写请求。 */
int iec_mms_write_int64_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int64_t value);
/* 编码 INT128 写请求。 */
int iec_mms_write_int128_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t be[16]);
/* 从读响应取出 INT128；较短 INTEGER 会符号扩展到 16 字节。 */
int iec_mms_read_int128(const uint8_t *pdu, size_t n, uint8_t be[16]);
/* 控制结构按 ctlVal、ctlNum、Test 的顺序编码。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；ctl_val 控制值；ctl_num 控制序号；test 非 0 测试；check 同期/联锁位。 */
int iec_mms_write_control_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                  int ctl_val, uint32_t ctl_num, int test, int check);
/* TimeActivatedOperate。 */
int iec_mms_write_control_tm_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                     int ctl_val, uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]);
/* 按 IecCtlCmd 写 ctlVal（布尔/双点/整数/浮点）和 origin。 */
int iec_mms_write_control_cmd(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const IecCtlCmd *cmd);
/* 拼出 domain/LN.DO.DA，与 iec_model_find 互逆。 */
int iec_node_obj_ref(IecNode *node, char *dst, size_t cap);
/* 控制失败时的信息报告。变量名是 LN$CO$DO$LastApplError。 */
/* ctlModel 为普通选择时，读 SBO 完成选择。成功时 ref 写成 domain/LN$CO$DO，失败时 ref 为空。
   model 模型句柄；node 数据节点；client_id 客户端编号；ref 对象引用；cap 缓冲容量。 */
int iec_sbo_take(IecModel *model, IecNode *node, uint32_t client_id, char *ref, size_t cap);
/* 到点执行 TimeActivatedOperate 之后补发 LastApplError 或 CommandTermination。 */
void iec_ctl_finish(IecModel *model, const char *ref, const IecCtlCmd *cmd, int rc, int cause);
/* SetDataValues 改了 sboTimeout/sboClass/operTimeout 后，把缓存同步到控制对象。 */
void iec_ctl_refresh(IecModel *model, const char *ref);
/* 增强安全是否还在等 operTimeout。 */
int iec_control_oper_waiting(const IecModel *model, const char *ref, int *waiting);
/* SBOw：先 Select，再记下 ctlVal。Operate 时值必须相同。
   model 模型；cmd 含 client_id、test、ctlVal；add_cause 附加原因，可空。 */
int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
/* 控制失败的信息报告。 */
int iec_mms_last_appl(IecBuf *b, const char *domain, const char *item, const char *obj, int error, int or_cat,
                      const uint8_t *ident, int ident_n, uint8_t ctl_num, int add_cause);
/* 解开 LastApplError / CommandTermination。pdu 可为完整未确认 PDU。 */
int iec_parse_control_note(const uint8_t *pdu, size_t len, IecCtlNote *out);
/* 编码位串写请求。 */
int iec_mms_write_bitstr_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                 uint32_t bits, int bit_len);
/* 编码任意长度位串写请求。 */
int iec_mms_write_bitstr_bytes_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                       const uint8_t *bytes, int bit_len);
/* 编码可见字符串写请求。 */
int iec_mms_write_vis_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const char *text);
/* 编码 Unicode255 写请求。 */
int iec_mms_write_utf8_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const char *text);
/* obj_class：0 命名变量，2 数据集，8 日志，9 逻辑设备。
   b BER 缓冲；invoke invokeID；domain MMS 域名；obj_class GetNameList 对象类；after continueAfter。 */
int iec_mms_names_request(IecBuf *b, uint32_t invoke, const char *domain, int obj_class, const char *after);
/* MMS Cancel：Unsigned32 是要取消的 invoke。 */
int iec_mms_cancel_request(IecBuf *b, uint32_t invoke);
/* Cancel-Response：隐式 Unsigned32 是被取消的 invoke。 */
int iec_mms_cancel_response(IecBuf *b, uint32_t invoke);
/* Cancel-Error：invoke 已完成或不在未完成队列。 */
int iec_mms_cancel_error(IecBuf *b, uint32_t invoke);
/* 确认错误。 */
int iec_mms_confirmed_error(IecBuf *b, uint32_t invoke, uint32_t err_class, uint32_t code);
/* 取出 PDU 标签和 invoke。 */
int iec_mms_pdu_info(const uint8_t *req, size_t n, uint8_t *tag, uint32_t *invoke);
/* 记下一次服务。 */
void iec_trk_note(IecModel *model, const char *ref, int service, int error, int cause, const IecCtlCmd *cmd);
/* 按控制块所在 LN 记下跟踪。 */
void iec_trk_ln(IecModel *model, IecNode *ln, const char *fc, const char *name, int service);
/* GetDataSetValues：Read 的访问说明是变量表名。 */
int iec_mms_dataset_read_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item);
/* SetDataSetValues：Write 的访问说明是变量表名。 */
int iec_mms_dataset_write_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                  const uint8_t *values, size_t n);
/* GetDataSetDirectory。 */
int iec_mms_list_attr_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item);
/* CreateDataSet。 */
int iec_mms_define_list_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                const char *const *members, int nmem);
/* DeleteDataSet。 */
int iec_mms_delete_list_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item);
/* 按文件名找下标。找不到返回 -1。
   model 模型句柄；name 名字。 */
int iec_file_index(const IecModel *model, const char *name);
/* 装置侧 initializeJournal。 */
int iec_log_clear(IecModel *model, const char *name);
/* 装置侧读全部日志注解。 */
int iec_log_read(const IecModel *model, const char *name, char *buf, size_t cap);
/* 装置侧读日志条目的 Journal 变量 MMS Data。 */
int iec_log_vars(const IecModel *model, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
/* 装置侧 QueryLogAfter。 */
int iec_log_after(const IecModel *model, const char *name, const uint8_t *entry, size_t n, char *buf, size_t cap);
/* 装置侧 QueryLogByTime。 */
int iec_log_by_time(const IecModel *model, const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap);
/* 进程内日志名，每行一个。 */
int iec_log_names(const IecModel *model, char *buf, size_t cap);
/* 进程内文件个数。 */
int iec_file_count(const IecModel *model);
/* 第 index 个进程内文件名。 */
int iec_file_name(const IecModel *model, int index, char *name, size_t cap);
/* 进程内文件目录，每行一个文件名。 */
int iec_file_dir(const IecModel *model, char *buf, size_t cap);
/* 读文件长度和 lastModified。 */
int iec_file_attr(const IecModel *model, const char *name, uint32_t *size, uint32_t *mtime);
/* MMS 文件。frsm 是打开句柄；from/to 是改名。
   b BER 缓冲；invoke invokeID；name 名字。 */
int iec_mms_file_open_request(IecBuf *b, uint32_t invoke, const char *name);
/* fileRead。 */
int iec_mms_file_read_request(IecBuf *b, uint32_t invoke, int32_t frsm);
/* fileClose。 */
int iec_mms_file_close_request(IecBuf *b, uint32_t invoke, int32_t frsm);
/* fileDelete。 */
int iec_mms_file_delete_request(IecBuf *b, uint32_t invoke, const char *name);
/* fileRename。 */
int iec_mms_file_rename_request(IecBuf *b, uint32_t invoke, const char *from, const char *to);
/* fileDirectory。 */
int iec_mms_file_dir_request(IecBuf *b, uint32_t invoke, const char *name, const char *after);
/* ObtainFile。source 源文件名，dest 服务端目标名。
   b BER 缓冲；invoke invokeID；source 源文件名；dest 目标文件名。 */
int iec_mms_file_obtain_request(IecBuf *b, uint32_t invoke, const char *source, const char *dest);
/* Identify 请求。 */
int iec_mms_identify_request(IecBuf *b, uint32_t invoke);
/* GetServerStatus 请求。 */
int iec_mms_status_request(IecBuf *b, uint32_t invoke);
/* GetVariableAccessAttributes。 */
int iec_mms_type_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item);
/* journal 是日志名。
   b BER 缓冲；invoke invokeID；journal 日志名。 */
int iec_mms_journal_read_request(IecBuf *b, uint32_t invoke, const char *journal);
/* QueryLogAfter。entry/n 是起始 EntryID。
   b BER 缓冲；invoke invokeID；journal 日志名；entry EntryID；n 长度或个数。 */
int iec_mms_journal_read_after_request(IecBuf *b, uint32_t invoke, const char *journal, const uint8_t *entry,
                                       size_t n);
/* QueryLogByTime：rangeStart/rangeStop 各带 6 字节 BinaryTime。 */
int iec_mms_journal_read_time_request(IecBuf *b, uint32_t invoke, const char *journal, uint32_t start_ms,
                                      uint32_t stop_ms, const uint8_t *entry, size_t n);
/* initializeJournal，清空日志。 */
int iec_mms_journal_init_request(IecBuf *b, uint32_t invoke, const char *journal);
/* reportJournalStatus，ISO 9506-2 服务号 68。 */
int iec_mms_journal_status_request(IecBuf *b, uint32_t invoke, const char *journal);
/* MMS Conclude。
   b BER 缓冲。 */
int iec_mms_conclude_request(IecBuf *b);
/* 会话层 Abort / Abort Accept，对应 ACSI Abort。
   out 输出。 */
int iec_osi_abort(IecBuf *out);
/* 会话 Abort Accept，SI=26。 */
int iec_osi_abort_accept(IecBuf *out);
/* 完整性周期到点记一条日志。 */
void iec_lcb_tick(IecModel *model, uint32_t now_ms);
/* MMS 关联断开：放开该客户端的 URCB、选择、USVCB 预留和编辑组。
   BRCB 停用，ResvTms 或组态独占仍有效时预留保留。
   model 模型句柄；client_id 断开的连接号。 */
void iec_model_assoc_lost(IecModel *model, uint32_t client_id);
/* 模型里日志控制块个数。 */
int iec_lcb_count(const IecModel *model);
/* 第 index 个 LCB 的 LogRef（SCL logName）。 */
const char *iec_lcb_id(const IecModel *model, int index);
/* 第 index 个 LCB 的 MMS 名 LN$LG$name。 */
int iec_lcb_item(const IecModel *model, int index, char *item, size_t cap);
/* 第 index 个 LCB 的 DatSet（SCL datSet 名）。 */
const char *iec_lcb_datset(const IecModel *model, int index);
/* 第 index 个 LCB 是否记日志。 */
int iec_lcb_enabled(const IecModel *model, int index);
/* 装置侧打开或关闭日志记录。 */
int iec_lcb_enable(IecModel *model, int index, int enabled);
/* 装置侧读第 index 个 LCB 当前各属性。 */
int iec_lcb_info(const IecModel *model, int index, IecLcbInfo *info);
/* 装置侧写日志触发条件；正在记日志时失败。 */
int iec_lcb_set_trgops(IecModel *model, int index, uint32_t bits);
/* 装置侧写日志完整性周期；正在记日志时失败。 */
int iec_lcb_set_intgpd(IecModel *model, int index, uint32_t ms);
/* 装置侧写日志缓冲等待时间；正在记日志时失败。 */
int iec_lcb_set_buftm(IecModel *model, int index, uint32_t ms);
/* 装置侧改日志数据集；正在记日志时失败。 */
int iec_lcb_set_datset(IecModel *model, int index, const char *datset);
/* 装置侧写日志引用；正在记日志时失败。 */
int iec_lcb_set_logref(IecModel *model, int index, const char *logref);
/* 装置侧写日志可选字段；正在记日志时失败。 */
int iec_lcb_set_optflds(IecModel *model, int index, uint32_t bits);
/* 第 index 个报告实例的 DatSet（SCL datSet 名）。 */
const char *iec_report_datset(const IecModel *model, int index);
/* 第 index 个报告实例的 ConfRev。 */
uint32_t iec_report_conf_rev(const IecModel *model, int index);
/* 第 index 个报告实例是否已使能。 */
int iec_report_enabled(const IecModel *model, int index);
/* 装置侧读第 index 个报告实例当前各属性。 */
int iec_report_info(const IecModel *model, int index, IecRcbInfo *info);
/* 装置侧写报告可选字段；已使能时失败。 */
int iec_report_set_optflds(IecModel *model, int index, uint32_t bits);
/* 装置侧写报告触发条件；已使能时失败。 */
int iec_report_set_trgops(IecModel *model, int index, uint32_t bits);
/* 装置侧写报告缓冲等待时间；已使能时失败。 */
int iec_report_set_buftm(IecModel *model, int index, uint32_t ms);
/* 装置侧写报告完整性周期；已使能时失败。 */
int iec_report_set_intgpd(IecModel *model, int index, uint32_t ms);
/* 装置侧写报告标识；已使能时失败。 */
int iec_report_set_rptid(IecModel *model, int index, const char *rptid);
/* 装置侧改报告数据集；已使能时失败。 */
int iec_report_set_datset(IecModel *model, int index, const char *datset);
/* 装置侧预留报告实例；URCB 写 0/1，BRCB 写剩余秒。 */
int iec_report_reserve(IecModel *model, int index, int32_t resv_tms, uint32_t client_id);
/* 读报告预留；URCB 写出 0/1，BRCB 写出剩余秒。 */
int iec_report_reserved(const IecModel *model, int index, int32_t *resv_tms);
/* 第 index 个 GoCB 的 DatSet（SCL datSet 名）。 */
const char *iec_goose_datset(const IecModel *model, int index);
/* 第 index 个 GoCB 的 ConfRev。 */
uint32_t iec_goose_conf_rev(const IecModel *model, int index);
/* 第 index 个 GoCB 是否正在发布。 */
int iec_goose_enabled(const IecModel *model, int index);
/* 第 index 个 GoCB 当前 stNum。 */
uint32_t iec_goose_st_num(const IecModel *model, int index);
/* 第 index 个 GoCB 当前 sqNum。 */
uint32_t iec_goose_sq_num(const IecModel *model, int index);
/* 装置侧读第 index 个 GoCB 当前各属性。 */
int iec_goose_info(const IecModel *model, int index, IecGoCbInfo *info);
/* 装置侧写 GOOSE 最短重传间隔，不能是 0，也不能大于 MaxTime；正在发布时失败。 */
int iec_goose_set_min_ms(IecModel *model, int index, uint32_t ms);
/* 装置侧写 GOOSE 心跳间隔，不能是 0，也不能小于 MinTime；正在发布时失败。TAL 写成 MaxTime 的两倍。 */
int iec_goose_set_max_ms(IecModel *model, int index, uint32_t ms);
/* 装置侧写 GoID；正在发布时失败。 */
int iec_goose_set_id(IecModel *model, int index, const char *goid);
/* 装置侧改 GOOSE 数据集；正在发布时失败。 */
int iec_goose_set_datset(IecModel *model, int index, const char *datset);
/* 第 index 个 SvCB 的 DatSet（SCL datSet 名）。 */
const char *iec_sv_datset(const IecModel *model, int index);
/* 第 index 个 SvCB 的 ConfRev。 */
uint32_t iec_sv_conf_rev(const IecModel *model, int index);
/* 第 index 个 SvCB 是否正在发布。 */
int iec_sv_enabled(const IecModel *model, int index);
/* 第 index 个 SvCB 当前 smpCnt。 */
int iec_sv_smp_cnt(const IecModel *model, int index);
/* 第 index 个 SvCB 的 SmpRate。 */
int iec_sv_smp_rate(const IecModel *model, int index);
/* 第 index 个 SvCB 的 SmpMod（Ed1 返回 0）。 */
int iec_sv_smp_mod(const IecModel *model, int index);
/* 第 index 个 SvCB 的 noASDU。 */
int iec_sv_noasdu(const IecModel *model, int index);
/* 装置侧读第 index 个 SvCB 当前各属性。 */
int iec_sv_info(const IecModel *model, int index, IecSvCbInfo *info);
/* 装置侧写采样率，不能是 0；正在发布时失败。 */
int iec_sv_set_smp_rate(IecModel *model, int index, uint32_t rate);
/* 装置侧写 svID；正在发布时失败。 */
int iec_sv_set_id(IecModel *model, int index, const char *svid);
/* 装置侧写采样模式；Ed1 或正在发布时失败。 */
int iec_sv_set_smp_mod(IecModel *model, int index, uint32_t mod);
/* 装置侧写采样同步标识；正在发布时失败。 */
int iec_sv_set_smp_synch(IecModel *model, int index, uint32_t synch);
/* 装置侧改采样值数据集；正在发布时失败。 */
int iec_sv_set_datset(IecModel *model, int index, const char *datset);
/* 装置侧预留单播采样值；MSVCB 失败。 */
int iec_sv_reserve(IecModel *model, int index, int on, uint32_t client_id);
/* 读单播采样值预留；MSVCB 写出 0。 */
int iec_sv_reserved(const IecModel *model, int index, int *on);
/* 采样值订阅超时。now_ms 单调毫秒。 */
void iec_sv_tick(IecModel *model, uint32_t now_ms);
/* 从读响应取出值。pdu/n 是 MMS 确认。
   pdu；n 长度或个数；value 写入值或读出地址。 */
int iec_mms_read_bool(const uint8_t *pdu, size_t n, int *value);
/* 从读响应里取出浮点。 */
int iec_mms_read_float(const uint8_t *pdu, size_t n, float *value);
/* 从读响应取出 FLOAT64；32 位浮点会提升成 double。 */
int iec_mms_read_double(const uint8_t *pdu, size_t n, double *value);
/* 从读响应里取出无符号整数。 */
int iec_mms_read_uint(const uint8_t *pdu, size_t n, uint32_t *value);
/* 从读响应取出 INT64U；较短 Unsigned 会提升。 */
int iec_mms_read_uint64(const uint8_t *pdu, size_t n, uint64_t *value);
/* 从读响应里取出有符号整数。 */
int iec_mms_read_int(const uint8_t *pdu, size_t n, int32_t *value);
/* 从读响应取出 INT64；较短 INTEGER 会提升。 */
int iec_mms_read_int64(const uint8_t *pdu, size_t n, int64_t *value);
/* 从读响应里取出位串。 */
int iec_mms_read_bitstr(const uint8_t *pdu, size_t n, uint32_t *bits);
/* 从读响应取出任意长度位串。 */
int iec_mms_read_bitstr_bytes(const uint8_t *pdu, size_t n, uint8_t *dst, size_t cap, int *bit_len);
/* 从读响应里取出可见字符串。 */
int iec_mms_read_vis(const uint8_t *pdu, size_t n, char *dst, size_t cap);
/* 从读响应取出 MMSString；没有 0x90 时 VisibleString 按 UTF-8 文本收下。 */
int iec_mms_read_utf8(const uint8_t *pdu, size_t n, char *dst, size_t cap);
/* 从读响应里取出八位组。 */
int iec_mms_read_octets(const uint8_t *pdu, size_t n, uint8_t *dst, size_t cap, size_t *out_len);
/* 从读响应里取出 8 字节 UTC。 */
int iec_mms_read_utc(const uint8_t *pdu, size_t n, uint8_t utc[8]);
/* 写响应里出现访问错误则返回 -1。
   pdu；n 长度或个数。 */
int iec_mms_write_ok(const uint8_t *pdu, size_t n, int *nres);
/* 名字列表里是否包含某个字符串。 */
int iec_mms_names_contain(const uint8_t *pdu, size_t n, const char *needle);

/* TPKT 包装。payload 是 COTP 或会话数据。Windows 上 iec_port_wsa 初始化套接字。
   dst 调用方缓冲；payload 帧内用户数据；n 长度或个数。 */
int iec_tpkt_wrap(IecBuf *dst, const uint8_t *payload, size_t n);
/* 初始化网络库。 */
int iec_port_wsa(void);
/* 打开调用方给的路径。Windows 先按 UTF-8 宽字符打开，失败再按系统 ANSI 打开，这样 C# 的 ANSI 路径和 Java/Go 的 UTF-8 路径都能用。 */
FILE *iec_fopen(const char *path, const char *mode);

/* 套接字。Windows 和 Linux 都放进同一个无符号宽度，无效值是全 1。 */
typedef uintptr_t IecSock;
#define IEC_SOCK_NONE ((IecSock)(uintptr_t) - 1)  /* 无效套接字。 */

void iec_sock_close(IecSock fd);
/* 收/发一整帧 TPKT。out 写出收到长度。
   fd；buf 多行名字缓冲；cap 缓冲容量；out 输出。 */
int iec_sock_recv_tpkt(IecSock fd, uint8_t *buf, size_t cap, size_t *out);
/* 套上 TPKT 再发出。 */
int iec_sock_send_tpkt(IecSock fd, const uint8_t *payload, size_t n);
/* 收满 n 字节。 */
int iec_sock_read(IecSock fd, uint8_t *buf, size_t n);
/* 发完为止。 */
int iec_sock_write(IecSock fd, const uint8_t *buf, size_t n);

typedef struct IecTls IecTls;
/* 在已连通的 TCP 上做 TLS 客户端握手。 */
IecTls *iec_tls_client(IecSock fd, const char *host, const char *ca_file);
/* 带客户端证书的 TLS 握手。cert/key 可空，空则不送客户端证书。 */
IecTls *iec_tls_client_cert(IecSock fd, const char *host, const char *ca_file, const char *cert_file,
                            const char *key_file);
/* 设置随后 TLS 握手的等待毫秒。0 表示按 5000。 */
void iec_tls_hs_timeout(int timeout_ms);
/* 服务端 TLS 握手。 */
IecTls *iec_tls_accept(IecSock fd, const char *cert_file, const char *key_file);
/* 服务端 TLS。require_peer 非 0 时要客户端证书，并用 ca_file 校验。 */
IecTls *iec_tls_accept_peer(IecSock fd, const char *cert_file, const char *key_file, const char *ca_file,
                            int require_peer);
/* 读满 n 字节明文。 */
int iec_tls_read(IecTls *t, uint8_t *p, size_t n);
/* TLS 缓冲里是否还有未交出的明文或密文。 */
int iec_tls_pending(IecTls *t);
/* 非阻塞读一段明文。got 写出本次字节；暂时无数据返回 1。 */
int iec_tls_read_some(IecTls *t, uint8_t *p, size_t n, size_t *got);
/* 写满 n 字节明文。 */
int iec_tls_write(IecTls *t, const uint8_t *p, size_t n);
/* TLS 上收一帧 TPKT（版本 3，长度含 4 字节头）。 */
int iec_tls_recv_tpkt(IecTls *t, uint8_t *buf, size_t cap, size_t *out);
/* TLS 上发一帧 TPKT。 */
int iec_tls_send_tpkt(IecTls *t, const uint8_t *payload, size_t n);
/* 明文或 TLS 收发 TPKT。 */
int iec_tpkt_io_send(IecSock fd, IecTls *tls, const uint8_t *payload, size_t n);
/* 收一帧 TPKT，有 TLS 则先解密。 */
int iec_tpkt_io_recv(IecSock fd, IecTls *tls, uint8_t *buf, size_t cap, size_t *out);
/* 释放上下文，不关 TCP（由客户端/服务端关套接字）。 */
void iec_tls_free(IecTls *t);
/* TCP_NODELAY，以及可选 keepalive。idle_s 为 0 只关 Nagle。
   fd；idle_s 空闲秒；interval_s 探测间隔秒；cnt 探测次数。 */
int iec_sock_tune(IecSock fd, int idle_s, int interval_s, int cnt);
/* 收发超时。 */
int iec_sock_set_timeout(IecSock fd, int timeout_ms);
/* 62351-4：准备/校验 ACSE 证书。who 是客户端或服务端句柄。 */
int iec_acse_cli_on(const void *cli);
int iec_acse_srv_on(const void *srv);
int iec_acse_prepare_cli(void *cli);
int iec_acse_prepare_srv(void *srv);
int iec_acse_write_aarq(IecBuf *b);
int iec_acse_write_aare(IecBuf *b);
int iec_acse_check_aarq(void *srv, const uint8_t *user, size_t n);
int iec_acse_check_aare(void *cli, const uint8_t *user, size_t n);
void iec_acse_cli_drop(void *cli);
void iec_acse_srv_drop(void *srv);
/* 服务端公开接口串行。空句柄无效果。 */
void iec_srv_lock(void *srv);
void iec_srv_unlock(void *srv);
/* 62351-6：GOOSE/SV 扩展。无扩展返回 0；校验失败返回 -1。 */
int iec_sec_l2_hdr_ok(const uint8_t *frame, size_t len, uint16_t etype);
int iec_sec_l2_check(const uint8_t *frame, size_t len, uint16_t etype);
int iec_sec_l2_sign(IecModel *model, int is_sv, uint8_t **frame, size_t *n, size_t *cap);
int iec_sec_l2_on(IecModel *model, int is_sv);
void iec_l2_need(IecModel *m, int is_sv, int sig, int enc);
int iec_l2_need_ok(IecModel *m, int is_sv);
/* 加密帧解密到副本。无加密返回 0 且 *out 为空；成功解密返回 1，*out 由调用方释放。 */
int iec_sec_l2_plain(const uint8_t *frame, size_t len, uint16_t etype, uint8_t **out, size_t *out_n);
/* 采样值加密帧解密到线程内缓冲，sample 指针在下次本线程采样值解密前有效。 */
int iec_sec_l2_sv_view(const uint8_t *frame, size_t len, const uint8_t **use, size_t *use_n);
void iec_l2_drop(IecModel *m);
int iec_goose_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
int iec_sv_set_sec_next(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
/* 订阅侧对端 GOOSE/SV 控制块。不进 IecModel 布局。 */
typedef struct IecSubMem {
  char don[65];
  char dan[65];
  char fc[4];
  int kind;
  int bit_len;
} IecSubMem;
typedef struct IecSubCb {
  int is_sv;
  char ied[65];
  char ld[65];
  char cb[33];
  char id[IEC_VISID_MAX];
  uint16_t appid;
  uint32_t conf_rev;
  int le92;
  IecSubMem *mem;
  int nmem;
  uint32_t rx_ms;
  uint32_t rx_tal;
  uint32_t rx_st;
  uint32_t rx_sq;
  uint32_t rx_conf_rev;
  uint16_t rx_smp;
  int rx_live;
  int rx_seen;
  int rx_sim;
  int rx_lost;
} IecSubCb;
void iec_sub_drop(IecModel *m);
int iec_sub_add(IecModel *m, const IecSubCb *src);
IecSubCb *iec_sub_find(IecModel *m, int is_sv, const char *id, uint16_t appid, uint32_t conf_rev);
IecSubCb *iec_sub_find_cb(IecModel *m, int is_sv, const char *cb, const char *id);
int iec_sub_mem_hits(const IecExtRef *e, const IecSubMem *mem);
size_t iec_sub_pack_len(const IecSubMem *mem, int le92);
void iec_sub_tick(IecModel *m, uint32_t now_ms);
int iec_sub_watch(IecModel *m, const char *vis, int is_sv, int *live, int *sim, uint32_t *st, uint32_t *conf);
/* 关联协商的 called outstanding。未登记时按上限返回，便于本机文件拉取测试。 */
void iec_mms_called_set(uint32_t client_id, uint32_t called);
void iec_mms_called_drop(uint32_t client_id);
uint32_t iec_mms_called_get(uint32_t client_id);
/* ObtainFile 排队旁表。缺省关闭，忙时仍 DENIED。 */
int iec_model_set_obtain_queue(IecModel *model, int on);
int iec_model_obtain_queue(const IecModel *model);
void iec_obtain_q_drop(IecModel *model);
void iec_obtain_q_drop_client(IecModel *model, uint32_t client_id);
int iec_obtain_q_push(IecModel *model, uint32_t owner, uint32_t invoke, const char *src, const char *dst);
int iec_obtain_q_take(IecModel *model, uint32_t *owner, uint32_t *invoke, char *src, char *dst);
int iec_obtain_flush_one(IecModel *model, uint32_t *owner, IecBuf *resp);
/* 套接字改非阻塞或恢复阻塞。 */
int iec_sock_set_nonblock(IecSock fd, int on);
/* 非阻塞收一段。got 写出本次字节；对端关闭返回 -1；暂时无数据返回 1。 */
int iec_sock_recv_some(IecSock fd, uint8_t *buf, size_t n, size_t *got);
/* TCP 连上 host:port。 */
int iec_sock_connect_host(const char *host, uint16_t port, int timeout_ms, IecSock *out);
/* 监听 bind_ip:port。 */
int iec_sock_listen_host(const char *bind_ip, uint16_t port, IecSock *out, uint16_t *bound_port);

