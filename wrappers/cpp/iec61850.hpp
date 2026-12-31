#pragma once

/* C++ 调用层。Model / Server / Client 覆盖装载、监听、关联和常用读写；协议实现仍在 C 库。
   Windows、Linux（含麒麟、统信、openEuler）和 ARM 都链接同一套 libiec61850。 */

#include "iec61850/iec61850.h"

namespace iec {

/* 模型句柄。析构时销毁，禁止拷贝。 */
class Model {
 public:
  /* 创建空模型。失败时句柄为空。 */
  Model() : m_(iec_model_create()) {}
  /* 释放模型以及它拥有的报告缓冲、日志和文件副本。 */
  ~Model() { iec_model_destroy(m_); }
  Model(const Model &) = delete;
  Model &operator=(const Model &) = delete;

  /* 取出 C 模型句柄，交给未封装的 iec_*。 */
  IecModel *get() const { return m_; }
  /* 句柄非空为真。 */
  explicit operator bool() const { return m_ != nullptr; }

  /* 从 SCL 文件装入模型。只装第一个 IED 的第一个带 Server 的 AccessPoint。 */
  int loadFile(const char *path) { return iec_model_load_file(m_, path); }
  /* 从内存中的 SCL 文本装入模型。 */
  int loadMemory(const char *xml, size_t len) { return iec_model_load_memory(m_, xml, len); }
  /* 从 SCL 文件装入指定 IED 和 AccessPoint。ied/ap 空表示第一个。 */
  int loadFileIed(const char *path, const char *ied, const char *ap) {
    return iec_model_load_file_ied(m_, path, ied, ap);
  }
  /* 从内存 SCL 装入指定 IED 和 AccessPoint。 */
  int loadMemoryIed(const char *xml, size_t len, const char *ied, const char *ap) {
    return iec_model_load_memory_ied(m_, xml, len, ied, ap);
  }
  /* 改 GetServerStatus。logical/physical 只能是 0～3。 */
  int setStatus(uint32_t logical, uint32_t physical) { return iec_model_set_status(m_, logical, physical); }
  /* 逻辑设备个数（MMS 域名个数）。 */
  int domainCount() const { return iec_model_domain_count(m_); }
  /* 第 index 个 MMS 域名，从 0 起。 */
  const char *domainName(int index) const { return iec_model_domain_name(m_, index); }
  /* 指定逻辑设备下的逻辑节点个数。domain 可空表示第一个 LD。 */
  int lnCount(const char *domain) const { return iec_model_ln_count(m_, domain); }
  /* 第 index 个逻辑节点。domain 可空表示第一个 LD。 */
  IecNode *lnAt(const char *domain, int index) { return iec_model_ln_at(m_, domain, index); }
  /* 指定逻辑设备下的数据集个数。domain 可空表示第一个 LD。 */
  int datasetCount(const char *domain) const { return iec_model_dataset_count(m_, domain); }
  /* 第 index 个数据集 MMS 名 LN$name。 */
  int datasetItem(const char *domain, int index, char *item, size_t cap) const {
    return iec_model_dataset_item(m_, domain, index, item, cap);
  }
  /* 数据集成员个数。item 形如 LN$name。 */
  int datasetMemberCount(const char *domain, const char *item) const {
    return iec_model_dataset_member_count(m_, domain, item);
  }
  /* 第 index 个数据集成员节点。 */
  IecNode *datasetMemberAt(const char *domain, const char *item, int index) {
    return iec_model_dataset_member_at(m_, domain, item, index);
  }
  /* 非 0 表示 CreateDataSet 建的可删数据集。 */
  int datasetDynamic(const char *domain, const char *item) const {
    return iec_model_dataset_dynamic(m_, domain, item);
  }
  /* 装置侧 CreateDataSet。members 是 nmem 个 MMS 成员名。 */
  int datasetCreate(const char *domain, const char *item, const char *const *members, int nmem) {
    return iec_model_dataset_create(m_, domain, item, members, nmem);
  }
  /* 装置侧 DeleteDataSet。只能删动态数据集。 */
  int datasetDelete(const char *domain, const char *item) {
    return iec_model_dataset_delete(m_, domain, item);
  }
  /* 装置侧改预配置数据集的成员。 */
  int datasetModify(const char *domain, const char *item, const char *const *members, int nmem) {
    return iec_model_dataset_modify(m_, domain, item, members, nmem);
  }
  /* 装置侧 GetDataSetValues。 */
  int datasetRead(const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len) {
    return iec_model_dataset_read(m_, domain, item, dst, cap, out_len);
  }
  /* 装置侧 SetDataSetValues。 */
  int datasetWrite(const char *domain, const char *item, const uint8_t *values, size_t len) {
    return iec_model_dataset_write(m_, domain, item, values, len);
  }
  /* 装置侧 GetNameList。 */
  int names(const char *domain, int name_class, char *buf, size_t cap) const {
    return iec_model_names(m_, domain, name_class, buf, cap);
  }
  /* 装置侧 GetServerDirectory。 */
  int serverDir(char *buf, size_t cap) const { return iec_model_server_dir(m_, buf, cap); }
  /* 装置侧 GetLogicalDeviceDirectory。 */
  int lnDir(const char *domain, char *buf, size_t cap) const { return iec_model_ln_dir(m_, domain, buf, cap); }
  /* 装置侧 GetLogicalNodeDirectory。 */
  int lnObjects(const char *domain, const char *ln, int acsi, char *buf, size_t cap) const {
    return iec_model_ln_objects(m_, domain, ln, acsi, buf, cap);
  }
  /* 装置侧 GetDataSetDirectory。 */
  int datasetDir(const char *domain, const char *item, char *buf, size_t cap) const {
    return iec_model_dataset_dir(m_, domain, item, buf, cap);
  }
  /* 装置侧 GetDataDirectory。 */
  int dataDir(const char *domain, const char *item, char *buf, size_t cap) {
    return iec_model_data_dir(m_, domain, item, buf, cap);
  }
  /* 装置侧 GetDataDefinition 种类短名。 */
  int dataDef(const char *domain, const char *item, char *kind, size_t cap) {
    return iec_model_data_def(m_, domain, item, kind, cap);
  }
  /* 装置侧 GetDataDefinition 文本。 */
  int dataDefText(const char *domain, const char *item, char *text, size_t cap) {
    return iec_model_data_def_text(m_, domain, item, text, cap);
  }
  /* 装置侧 GetDataValues。 */
  int dataRead(const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len) {
    return iec_model_data_read(m_, domain, item, dst, cap, out_len);
  }
  /* 装置侧 SetDataValues。 */
  int dataWrite(const char *domain, const char *item, const uint8_t *values, size_t len) {
    return iec_model_data_write(m_, domain, item, values, len);
  }
  /* 装置侧 GetAllDataValues。 */
  int readAll(const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len) {
    return iec_model_read_all(m_, domain, ln, dst, cap, out_len);
  }
  /* 列出该 LN 下各类控制块 MMS 名。 */
  int allCb(const char *domain, const char *ln, char *buf, size_t cap) const {
    return iec_model_all_cb(m_, domain, ln, buf, cap);
  }
  /* 装置侧 GetAllCBValues。 */
  int allCbValues(const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len) const {
    return iec_model_all_cb_values(m_, domain, ln, dst, cap, out_len);
  }
  /* 可控对象个数。没开 GetDirectory 返回 0。 */
  int controlCount() const { return iec_control_count(m_); }
  /* 第 index 个可控对象引用。 */
  int controlRef(int index, char *ref, size_t cap) const { return iec_control_ref(m_, index, ref, cap); }
  /* 读选择状态。 */
  int controlSelected(const char *ref, int *selected, uint32_t *owner) const {
    return iec_control_selected(m_, ref, selected, owner);
  }
  /* 选择剩余毫秒。 */
  int controlRemainMs(const char *ref) const { return iec_control_remain_ms(m_, ref); }
  /* TimeActivatedOperate 是否还在等 operTm。 */
  int controlTimed(const char *ref, int *pending) const { return iec_control_timed(m_, ref, pending); }
  /* 读出挂起的 operTm。 */
  int controlOperTm(const char *ref, uint8_t oper_tm[8]) const { return iec_control_oper_tm(m_, ref, oper_tm); }
  /* TimeActivatedOperate 剩余秒。 */
  int controlTimedRemainS(const char *ref) const { return iec_control_timed_remain_s(m_, ref); }
  /* 读 ctlModel。 */
  int controlModel(const char *ref, int *ctl_model) const { return iec_control_model(m_, ref, ctl_model); }
  /* 装置侧 Identify。 */
  int identify(char *vendor, size_t vcap, char *mdl, size_t mcap, char *rev, size_t rcap) const {
    return iec_model_identify(m_, vendor, vcap, mdl, mcap, rev, rcap);
  }
  /* 装置侧 GetServerStatus。 */
  int status(uint32_t *logical, uint32_t *physical) const { return iec_model_status(m_, logical, physical); }
  /* 控制块 DatSet 第 index 个成员。 */
  int dsRef(const char *domain, const char *cb, int index, char *buf, size_t cap) const {
    return iec_model_ds_ref(m_, domain, cb, index, buf, cap);
  }
  /* GetGoReference。 */
  int gooseRef(const char *domain, const char *gocb, int index, char *buf, size_t cap) const {
    return iec_goose_ref(m_, domain, gocb, index, buf, cap);
  }
  /* GetMSVReference / GetUSVReference。 */
  int svRef(const char *domain, const char *svcb, int index, char *buf, size_t cap) const {
    return iec_sv_ref(m_, domain, svcb, index, buf, cap);
  }
  /* 装置侧 Journal 状态。 */
  int logStatus(const char *name, uint32_t *entries) const { return iec_log_status(m_, name, entries); }
  /* 按 ref（domain/LN.DO.DA）查找节点。 */
  IecNode *find(const char *ref) { return iec_model_find(m_, ref); }
  /* 模型里报告控制块实例个数。 */
  int reportCount() const { return iec_report_count(m_); }
  /* 第 index 个报告实例的 RptID。 */
  const char *reportId(int index) const { return iec_report_id(m_, index); }
  /* 模型里 GOOSE 控制块个数。 */
  int gooseCount() const { return iec_goose_count(m_); }
  /* 模型里采样值控制块个数。 */
  int svCount() const { return iec_sv_count(m_); }
  /* 按 MMS 对象名 LN$FC$DO$DA 查找。fc 可空。 */
  int lookupMms(const char *domain, const char *item, IecNode **out, char *fc, size_t fc_cap) {
    return iec_model_lookup_mms(m_, domain, item, out, fc, fc_cap);
  }
  /* 读 SCL 的 IED 名。 */
  const char *iedName() const { return iec_model_ied_name(m_); }
  /* 读 SCL schema 推断出的通讯版本档。 */
  int sclEdition() const { return iec_model_scl_edition(m_); }
  /* 读当前生效的通讯版本档。 */
  int edition() const { return iec_model_edition(m_); }
  /* 读模型版本档短名 Ed1/Ed2/Ed2.1/Ed2.2。 */
  const char *editionName() const { return iec_model_edition_name(m_); }
  /* 用短名覆盖模型通讯行为。 */
  int setEditionName(const char *name) { return iec_model_set_edition_name(m_, name); }
  /* 读逻辑设备 LLN0.Beh.stVal。 */
  int ldBeh(const char *domain) const { return iec_model_ld_beh(m_, domain); }
  /* 读逻辑设备 LLN0.Mod.stVal。 */
  int ldMod(const char *domain) const { return iec_model_ld_mod(m_, domain); }
  /* 读 LLN0.Loc.stVal：1 就地，0 远方。 */
  int ldLoc(const char *domain) const { return iec_model_ld_loc(m_, domain); }
  /* 读 LLN0.Health.stVal。 */
  int ldHealth(const char *domain) const { return iec_model_ld_health(m_, domain); }
  /* 当前模型版本档是否具备 feat。 */
  int editionHas(int feat) const { return iec_model_edition_has(m_, feat); }
  /* GOOSE INTEGER 定长：>0 强制 4 字节，0 压缩，<0 跟随版本。 */
  int gooseSetFixed(int index, int enable) { return iec_goose_set_fixed(m_, index, enable); }
  /* SV INTEGER 定长，含义同 gooseSetFixed。 */
  int svSetFixed(int index, int enable) { return iec_sv_set_fixed(m_, index, enable); }
  /* Ed2.1 起写入 ASDU gmIdentity；gm_id 为空则去掉该字段。 */
  int svSetGmid(int index, const uint8_t gm_id[8]) { return iec_sv_set_gmid(m_, index, gm_id); }
  /* 读出当前 SvCB 的 gmIdentity。尚未写入则失败。 */
  int svGmid(int index, uint8_t gm_id[8]) const { return iec_sv_gmid(m_, index, gm_id); }
  /* 读 Header 文档版本，不是 SCL schema。 */
  const char *sclVersion() const { return iec_model_scl_version(m_); }
  /* 第 index 个 GoCB 的 GoID（SCL appID）。 */
  const char *gooseId(int index) const { return iec_goose_id(m_, index); }
  /* 第 index 个 GoCB 的 MMS 名 LN$GO$name。 */
  int gooseItem(int index, char *item, size_t cap) const { return iec_goose_item(m_, index, item, cap); }
  /* 第 index 个 GoCB 的 DatSet（SCL datSet 名）。 */
  const char *gooseDatset(int index) const { return iec_goose_datset(m_, index); }
  /* 第 index 个 GoCB 的 ConfRev。 */
  uint32_t gooseConfRev(int index) const { return iec_goose_conf_rev(m_, index); }
  /* 第 index 个 GoCB 是否正在发布。 */
  int gooseEnabled(int index) const { return iec_goose_enabled(m_, index); }
  /* 第 index 个 GoCB 当前 stNum。 */
  uint32_t gooseStNum(int index) const { return iec_goose_st_num(m_, index); }
  /* 第 index 个 GoCB 当前 sqNum。 */
  uint32_t gooseSqNum(int index) const { return iec_goose_sq_num(m_, index); }
  /* 装置侧读第 index 个 GoCB 当前各属性。 */
  int gooseInfo(int index, IecGoCbInfo *info) const { return iec_goose_info(m_, index, info); }
  /* 写 GOOSE 最短重传间隔。正在发布时失败。 */
  int gooseSetMinMs(int index, uint32_t ms) { return iec_goose_set_min_ms(m_, index, ms); }
  /* 写 GOOSE 心跳间隔。正在发布时失败。 */
  int gooseSetMaxMs(int index, uint32_t ms) { return iec_goose_set_max_ms(m_, index, ms); }
  /* 写 GoID。正在发布时失败。 */
  int gooseSetId(int index, const char *goid) { return iec_goose_set_id(m_, index, goid); }
  /* 改 GOOSE 数据集。正在发布时失败。 */
  int gooseSetDatset(int index, const char *datset) { return iec_goose_set_datset(m_, index, datset); }
  /* 第 index 个 SvCB 的 svID（SCL smvID）。 */
  const char *svId(int index) const { return iec_sv_id(m_, index); }
  /* 第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name。 */
  int svItem(int index, char *item, size_t cap) const { return iec_sv_item(m_, index, item, cap); }
  /* 第 index 个 SvCB 的 DatSet（SCL datSet 名）。 */
  const char *svDatset(int index) const { return iec_sv_datset(m_, index); }
  /* 第 index 个 SvCB 的 ConfRev。 */
  uint32_t svConfRev(int index) const { return iec_sv_conf_rev(m_, index); }
  /* 第 index 个 SvCB 是否正在发布。 */
  int svEnabled(int index) const { return iec_sv_enabled(m_, index); }
  /* 第 index 个 SvCB 当前 smpCnt。 */
  int svSmpCnt(int index) const { return iec_sv_smp_cnt(m_, index); }
  /* 第 index 个 SvCB 的 SmpRate。 */
  int svSmpRate(int index) const { return iec_sv_smp_rate(m_, index); }
  /* 第 index 个 SvCB 的 SmpMod。Ed1 返回 0。 */
  int svSmpMod(int index) const { return iec_sv_smp_mod(m_, index); }
  /* 第 index 个 SvCB 的 noASDU。 */
  int svNoasdu(int index) const { return iec_sv_noasdu(m_, index); }
  /* 装置侧读第 index 个 SvCB 当前各属性。 */
  int svInfo(int index, IecSvCbInfo *info) const { return iec_sv_info(m_, index, info); }
  /* 写采样率。正在发布时失败。 */
  int svSetSmpRate(int index, uint32_t rate) { return iec_sv_set_smp_rate(m_, index, rate); }
  /* 写 svID。正在发布时失败。 */
  int svSetId(int index, const char *svid) { return iec_sv_set_id(m_, index, svid); }
  /* 写采样模式。Ed1 失败。正在发布时失败。 */
  int svSetSmpMod(int index, uint32_t mod) { return iec_sv_set_smp_mod(m_, index, mod); }
  /* 写采样同步标识。正在发布时失败。 */
  int svSetSmpSynch(int index, uint32_t synch) { return iec_sv_set_smp_synch(m_, index, synch); }
  /* 改采样值数据集。正在发布时失败。 */
  int svSetDatset(int index, const char *datset) { return iec_sv_set_datset(m_, index, datset); }
  /* 预留单播采样值。MSVCB 失败。 */
  int svReserve(int index, int on, uint32_t client_id) { return iec_sv_reserve(m_, index, on, client_id); }
  /* 读单播采样值预留。MSVCB 写出 0。 */
  int svReserved(int index, int *on) const { return iec_sv_reserved(m_, index, on); }
  /* 日志控制块个数。 */
  int lcbCount() const { return iec_lcb_count(m_); }
  /* 第 index 个 LCB 的 LogRef（SCL logName）。 */
  const char *lcbId(int index) const { return iec_lcb_id(m_, index); }
  /* 第 index 个 LCB 的 MMS 名 LN$LG$name。 */
  int lcbItem(int index, char *item, size_t cap) const { return iec_lcb_item(m_, index, item, cap); }
  /* 第 index 个 LCB 的 DatSet（SCL datSet 名）。 */
  const char *lcbDatset(int index) const { return iec_lcb_datset(m_, index); }
  /* 第 index 个 LCB 是否记日志。 */
  int lcbEnabled(int index) const { return iec_lcb_enabled(m_, index); }
  /* 装置侧打开或关闭日志记录。 */
  int lcbEnable(int index, int enabled) { return iec_lcb_enable(m_, index, enabled); }
  /* 装置侧读第 index 个 LCB 当前各属性。 */
  int lcbInfo(int index, IecLcbInfo *info) const { return iec_lcb_info(m_, index, info); }
  /* 写日志触发条件。正在记日志时失败。 */
  int lcbSetTrgops(int index, uint32_t bits) { return iec_lcb_set_trgops(m_, index, bits); }
  /* 写日志完整性周期。正在记日志时失败。 */
  int lcbSetIntgpd(int index, uint32_t ms) { return iec_lcb_set_intgpd(m_, index, ms); }
  /* 写日志缓冲等待时间。正在记日志时失败。 */
  int lcbSetBuftm(int index, uint32_t ms) { return iec_lcb_set_buftm(m_, index, ms); }
  /* 改日志数据集。正在记日志时失败。 */
  int lcbSetDatset(int index, const char *datset) { return iec_lcb_set_datset(m_, index, datset); }
  /* 写日志引用。正在记日志时失败。 */
  int lcbSetLogref(int index, const char *logref) { return iec_lcb_set_logref(m_, index, logref); }
  /* 写日志可选字段。正在记日志时失败。 */
  int lcbSetOptflds(int index, uint32_t bits) { return iec_lcb_set_optflds(m_, index, bits); }
  /* 装置侧读全部日志注解。 */
  int logRead(const char *name, char *buf, size_t cap) const { return iec_log_read(m_, name, buf, cap); }
  /* 装置侧 QueryLogAfter。 */
  int logAfter(const char *name, const uint8_t *entry, size_t n, char *buf, size_t cap) const {
    return iec_log_after(m_, name, entry, n, buf, cap);
  }
  /* 装置侧 QueryLogByTime。 */
  int logByTime(const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap) const {
    return iec_log_by_time(m_, name, start_ms, stop_ms, buf, cap);
  }
  /* 装置侧 initializeJournal。 */
  int logClear(const char *name) { return iec_log_clear(m_, name); }
  /* 进程内日志名，每行一个。 */
  int logNames(char *buf, size_t cap) const { return iec_log_names(m_, buf, cap); }
  /* 进程内文件个数。 */
  int fileCount() const { return iec_file_count(m_); }
  /* 第 index 个进程内文件名。 */
  int fileName(int index, char *name, size_t cap) const { return iec_file_name(m_, index, name, cap); }
  /* 进程内文件目录。 */
  int fileDir(char *buf, size_t cap) const { return iec_file_dir(m_, buf, cap); }
  /* 读文件长度和 lastModified。 */
  /* 装置侧 ObtainFile。源必须已在本进程。 */
  int fileObtain(const char *source, const char *dest) { return iec_file_obtain(m_, source, dest); }
  /* FileRead 一块上限。n 为 0 恢复 4096。 */
  int setFileChunk(size_t n) { return iec_model_set_file_chunk(m_, n); }
  /* 当前 FileRead 块长。 */
  size_t fileChunk() const { return iec_model_file_chunk(m_); }
  /* ObtainFile 忙时排队。缺省关闭。 */
  int setObtainQueue(int on) { return iec_model_set_obtain_queue(m_, on); }
  /* ObtainFile 排队是否打开。 */
  int obtainQueue() const { return iec_model_obtain_queue(m_); }
  int fileAttr(const char *name, uint32_t *size, uint32_t *mtime) const {
    return iec_file_attr(m_, name, size, mtime);
  }
  /* 装置侧读定值组控制块当前各属性。 */
  int sgcbInfo(IecSgCbInfo *info) const { return iec_sgcb_info(m_, info); }
  /* 第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name。 */
  int reportItem(int index, char *item, size_t cap) const { return iec_report_item(m_, index, item, cap); }
  /* 第 index 个报告实例的 DatSet（SCL datSet 名）。 */
  const char *reportDatset(int index) const { return iec_report_datset(m_, index); }
  /* 第 index 个报告实例的 ConfRev。 */
  uint32_t reportConfRev(int index) const { return iec_report_conf_rev(m_, index); }
  /* 第 index 个报告实例是否已使能。 */
  int reportEnabled(int index) const { return iec_report_enabled(m_, index); }
  /* 装置侧读第 index 个报告实例当前各属性。 */
  int reportInfo(int index, IecRcbInfo *info) const { return iec_report_info(m_, index, info); }
  /* 写报告可选字段。已使能时失败。 */
  int reportSetOptflds(int index, uint32_t bits) { return iec_report_set_optflds(m_, index, bits); }
  /* 写报告触发条件（8-1 TrgOps）。已使能时失败。 */
  int reportSetTrgops(int index, uint32_t bits) { return iec_report_set_trgops(m_, index, bits); }
  /* 写报告缓冲等待时间，毫秒。已使能时失败。 */
  int reportSetBuftm(int index, uint32_t ms) { return iec_report_set_buftm(m_, index, ms); }
  /* 写报告完整性周期，毫秒。已使能时失败。 */
  int reportSetIntgpd(int index, uint32_t ms) { return iec_report_set_intgpd(m_, index, ms); }
  /* 写报告标识。已使能时失败。 */
  int reportSetRptid(int index, const char *rptid) { return iec_report_set_rptid(m_, index, rptid); }
  /* 改报告数据集。已使能时失败。 */
  int reportSetDatset(int index, const char *datset) { return iec_report_set_datset(m_, index, datset); }
  /* 预留报告实例。URCB 写 0/1，BRCB 写剩余秒。 */
  int reportReserve(int index, int32_t resv_tms, uint32_t client_id) {
    return iec_report_reserve(m_, index, resv_tms, client_id);
  }
  /* 读报告预留。URCB 写出 0/1，BRCB 写出剩余秒。 */
  int reportReserved(int index, int32_t *resv_tms) const { return iec_report_reserved(m_, index, resv_tms); }
  /* 订阅侧：该 GoCB 最近一帧是否仍在存活时间内。 */
  int gooseLive(int index) const { return iec_goose_live(m_, index); }
  /* 读 GoCB 目的 PHYCOMADDR。mac 必填。 */
  int goosePhyaddr(int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid) const {
    return iec_goose_phyaddr(m_, index, mac, prio, vlan, appid);
  }
  /* 写 GoCB 目的地址；正在发布时失败。 */
  int gooseSetPhyaddr(int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid) {
    return iec_goose_set_phyaddr(m_, index, mac, prio, vlan, appid);
  }
  /* 读 SvCB 目的 PHYCOMADDR。mac 必填。 */
  int svPhyaddr(int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid) const {
    return iec_sv_phyaddr(m_, index, mac, prio, vlan, appid);
  }
  /* 写 SvCB 目的地址；正在发布时失败。 */
  int svSetPhyaddr(int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid) {
    return iec_sv_set_phyaddr(m_, index, mac, prio, vlan, appid);
  }
  /* 把采样值帧写入匹配的 SvCB 数据集。 */
  int svApply(const uint8_t *frame, size_t len) { return iec_sv_apply(m_, frame, len); }
  /* 订阅侧：该 SvCB 最近一帧是否未超时。 */
  int svLive(int index) const { return iec_sv_live(m_, index); }
  /* 数据变化时回调；fn 为空表示取消。 */
  void setDataHook(IecDataFn fn, void *user) { iec_model_set_data_hook(m_, fn, user); }
  /* 推进控制超时、报告周期和 GOOSE 重传。 */
  void tick(uint32_t now_ms) { iec_runtime_tick(m_, now_ms); }

 private:
  IecModel *m_;
};

/* 服务端。poll 要在调用方的线程里循环调用。 */
class Server {
 public:
  /* 按模型创建 MMS 服务端。 */
  explicit Server(Model &model) : s_(iec_server_create(model.get())) {}
  /* 关闭监听并释放服务端。 */
  ~Server() { iec_server_destroy(s_); }
  Server(const Server &) = delete;
  Server &operator=(const Server &) = delete;

  /* 取出 C 服务端句柄。 */
  IecServer *get() const { return s_; }
  /* 绑定 IP/端口开始监听；port 为 0 由系统分配。 */
  int listen(const char *ip, uint16_t port) { return iec_server_listen(s_, ip, port); }
  /* 读实际监听端口。 */
  uint16_t port() const { return iec_server_port(s_); }
  /* 在调用线程处理一次套接字事件。 */
  int poll(int timeout_ms) { return iec_server_poll(s_, timeout_ms); }
  /* 非阻塞收包。缺省关闭，仍阻塞收满 TPKT。 */
  int setNonblock(int on) { return iec_server_set_nonblock(s_, on); }
  /* 是否非阻塞收包。 */
  int nonblock() const { return iec_server_nonblock(s_); }
  /* 当前已关联连接数。 */
  int connCount() const { return iec_server_conn_count(s_); }
  /* 最大连接数。 */
  int setMaxConn(int n) { return iec_server_set_max_conn(s_, n); }
  /* 服务端主动 Abort。conn_id 为 0 表示全部已关联连接。 */
  int abort(uint32_t conn_id) { return iec_server_abort(s_, conn_id); }
  /* 请求停止 poll 循环。 */
  void requestStop() { iec_server_request_stop(s_); }
  /* 服务端是否仍在运行。 */
  int running() const { return iec_server_running(s_); }
  /* 关联口令。 */
  int setPassword(const char *password) { return iec_server_set_password(s_, password); }
  /* 8-1 OSI 选择子。 */
  int setOsi(const char *tsel, const char *ssel, const char *psel, const char *ap_title, int ae_qual) {
    return iec_server_set_osi(s_, tsel, ssel, psel, ap_title, ae_qual);
  }
  /* 服务端 TLS 证书。 */
  int setTls(const char *cert_file, const char *key_file) { return iec_server_set_tls(s_, cert_file, key_file); }
  /* TLS 信任锚。 */
  int setTlsCa(const char *ca_file) { return iec_server_set_tls_ca(s_, ca_file); }
  /* IEC 62351-4 服务端 ACSE 证书。 */
  int setAcseCert(const char *cert_file, const char *key_file, const char *ca_file) {
    return iec_server_set_acse_cert(s_, cert_file, key_file, ca_file);
  }

 private:
  IecServer *s_;
};

/* 客户端。connect 完成 MMS 关联。 */
class Client {
 public:
  /* 创建 MMS 客户端。 */
  Client() : c_(iec_client_create()) {}
  /* 关闭连接并释放客户端。 */
  ~Client() { iec_client_destroy(c_); }
  Client(const Client &) = delete;
  Client &operator=(const Client &) = delete;

  /* 取出 C 客户端句柄。 */
  IecClient *get() const { return c_; }
  /* 把认证口令写入关联请求。 */
  int setPassword(const char *password) { return iec_client_set_password(c_, password); }
  /* 8-1 OSI 选择子。 */
  int setOsi(const char *tsel, const char *ssel, const char *psel, const char *ap_title, int ae_qual) {
    return iec_client_set_osi(c_, tsel, ssel, psel, ap_title, ae_qual);
  }
  /* 客户端证书。随后 connectTls 送给对端。 */
  int setTls(const char *cert_file, const char *key_file) { return iec_client_set_tls(c_, cert_file, key_file); }
  /* IEC 62351-4 客户端 ACSE 证书。 */
  int setAcseCert(const char *cert_file, const char *key_file, const char *ca_file) {
    return iec_client_set_acse_cert(c_, cert_file, key_file, ca_file);
  }
  /* 用短名指定对端装置 61850 版本档，不向下兼容整栈。 */
  int setEditionName(const char *name) { return iec_client_set_edition_name(c_, name); }
  /* 读客户端当前对端版本档短名。 */
  const char *editionName() const { return iec_client_edition_name(c_); }
  /* 对端版本档是否具备 feat。 */
  int editionHas(int feat) const { return iec_client_edition_has(c_, feat); }
  /* MMS 关联。host 写 127.0.0.1 或 ::1。 */
  int connect(const char *host, uint16_t port, int timeout_ms) {
    return iec_client_connect(c_, host, port, timeout_ms);
  }
  /* 先 TLS 再 COTP/MMS。ca_file 为空则走系统信任库。 */
  int connectTls(const char *host, uint16_t port, int timeout_ms, const char *ca_file) {
    return iec_client_connect_tls(c_, host, port, timeout_ms, ca_file);
  }
  /* 关闭连接，不释放客户端对象。 */
  void close() { iec_client_close(c_); }
  /* 发出读请求但不收响应。 */
  int postRead(const char *domain, const char *item) { return iec_client_post_read(c_, domain, item); }
  /* 发出写请求但不收响应。val 是一条 MMS Data。 */
  int postWrite(const char *domain, const char *item, const uint8_t *val, size_t n) {
    return iec_client_post_write(c_, domain, item, val, n);
  }
  /* 收取一条 MMS PDU。 */
  int waitMms(uint8_t *resp, size_t cap, size_t *out_len) { return iec_client_wait_mms(c_, resp, cap, out_len); }
  /* 打开或关闭非阻塞收包。缺省关闭。 */
  int setNonblock(int on) { return iec_client_set_nonblock(c_, on); }
  /* 是否按非阻塞收包。 */
  int nonblock() const { return iec_client_nonblock(c_); }
  /* 非阻塞时扫一次套接字。 */
  int poll(int timeout_ms) { return iec_client_poll(c_, timeout_ms); }
  /* 读 MMS 布尔叶子。item 如 GGIO1$ST$Ind1$stVal。 */
  int readBool(const char *domain, const char *item, int *value) {
    return iec_client_read_bool(c_, domain, item, value);
  }
  /* 写 MMS 布尔叶子。 */
  int writeBool(const char *domain, const char *item, int value) {
    return iec_client_write_bool(c_, domain, item, value);
  }
  /* 读 MMS 有符号整数叶子。 */
  int readInt(const char *domain, const char *item, int32_t *value) {
    return iec_client_read_int(c_, domain, item, value);
  }
  /* 写 MMS 有符号整数叶子。 */
  int writeInt(const char *domain, const char *item, int32_t value) {
    return iec_client_write_int(c_, domain, item, value);
  }
  /* 读 MMS 无符号整数叶子。 */
  int readUint(const char *domain, const char *item, uint32_t *value) {
    return iec_client_read_uint(c_, domain, item, value);
  }
  /* 写 MMS 无符号整数叶子。 */
  int writeUint(const char *domain, const char *item, uint32_t value) {
    return iec_client_write_uint(c_, domain, item, value);
  }
  /* 取服务器里的逻辑设备目录。 */
  int serverDir(char *buf, size_t cap) { return iec_client_server_dir(c_, buf, cap); }
  /* MMS Identify。 */
  int identify(char *vendor, size_t vcap, char *model, size_t mcap, char *rev, size_t rcap) {
    return iec_client_identify(c_, vendor, vcap, model, mcap, rev, rcap);
  }
  /* GetFile：连续打开、读、关闭。 */
  int fileGet(const char *name, uint8_t *dst, size_t cap, size_t *out_len) {
    return iec_client_file_get(c_, name, dst, cap, out_len);
  }
  /* 客户端作为文件服务时的 FileRead 块长。n 为 0 恢复 4096。 */
  int setFileChunk(size_t n) { return iec_client_set_file_chunk(c_, n); }
  /* 读客户端作为文件服务时的 FileRead 块长。 */
  size_t fileChunk() const { return iec_client_file_chunk(c_); }
  /* 读 MMS 浮点叶子。 */
  int readFloat(const char *domain, const char *item, float *value) {
    return iec_client_read_float(c_, domain, item, value);
  }
  /* 用 AlternateAccess 读数组元素或结构成员。dst 是一条 MMS Data。 */
  int readAlt(const char *domain, const char *item, int index, const char *comp, uint8_t *dst, size_t cap,
              size_t *out_len) {
    return iec_client_read_alt(c_, domain, item, index, comp, dst, cap, out_len);
  }
  /* 用 AlternateAccess 写数组元素或结构成员。 */
  int writeAlt(const char *domain, const char *item, int index, const char *comp, const uint8_t *val, size_t n) {
    return iec_client_write_alt(c_, domain, item, index, comp, val, n);
  }
  /* 写 MMS 浮点叶子。 */
  int writeFloat(const char *domain, const char *item, float value) {
    return iec_client_write_float(c_, domain, item, value);
  }
  /* 读 MMS FLOAT64 叶子；32 位浮点会提升成 double。 */
  int readDouble(const char *domain, const char *item, double *value) {
    return iec_client_read_double(c_, domain, item, value);
  }
  /* 写 MMS FLOAT64 叶子。 */
  int writeDouble(const char *domain, const char *item, double value) {
    return iec_client_write_double(c_, domain, item, value);
  }
  /* 读 Unicode255；VisibleString 会按 UTF-8 文本收下。 */
  int readUtf8(const char *domain, const char *item, char *dst, size_t cap) {
    return iec_client_read_utf8(c_, domain, item, dst, cap);
  }
  /* 写 Unicode255，按 MMSString（0x90）编码。 */
  int writeUtf8(const char *domain, const char *item, const char *text) {
    return iec_client_write_utf8(c_, domain, item, text);
  }
  /* 记下可见字符串上限。cap 为 0 清掉，写回按 255。 */
  int setVisCap(const char *domain, const char *item, int cap) {
    return iec_client_set_vis_cap(c_, domain, item, cap);
  }
  /* 已记下的可见字符串上限。没有则返回 0。 */
  int visCap(const char *domain, const char *item) { return iec_client_vis_cap(c_, domain, item); }
  /* 读 INT64；较短 INTEGER 会提升成 int64。 */
  int readInt64(const char *domain, const char *item, int64_t *value) {
    return iec_client_read_int64(c_, domain, item, value);
  }
  /* 写 INT64。超出 int32 的值写到 INT32 叶子会被拒绝。 */
  int writeInt64(const char *domain, const char *item, int64_t value) {
    return iec_client_write_int64(c_, domain, item, value);
  }
  /* 读 INT128；较短 INTEGER 会符号扩展成 16 字节。 */
  int readInt128(const char *domain, const char *item, uint8_t be[16]) {
    return iec_client_read_int128(c_, domain, item, be);
  }
  /* 写 INT128。超过目标叶子宽度会被拒绝。 */
  int writeInt128(const char *domain, const char *item, const uint8_t be[16]) {
    return iec_client_write_int128(c_, domain, item, be);
  }
  /* 读 INT64U；较短 Unsigned 会提升成 uint64。 */
  int readUInt64(const char *domain, const char *item, uint64_t *value) {
    return iec_client_read_uint64(c_, domain, item, value);
  }
  /* 写 INT64U。超出 uint32 的值写到 INT32U 叶子会被拒绝。 */
  int writeUInt64(const char *domain, const char *item, uint64_t value) {
    return iec_client_write_uint64(c_, domain, item, value);
  }
  /* 读 INT128U；较短 Unsigned 会零扩展成 16 字节。 */
  int readUInt128(const char *domain, const char *item, uint8_t be[16]) {
    return iec_client_read_uint128(c_, domain, item, be);
  }
  /* 写 INT128U。超过目标叶子宽度会被拒绝。 */
  int writeUInt128(const char *domain, const char *item, const uint8_t be[16]) {
    return iec_client_write_uint128(c_, domain, item, be);
  }
  /* 7-2 Select：读 $SBO，空串表示 IEC_ERR_STATE。 */
  int select(const char *domain, const char *item, char *dst, size_t cap) {
    return iec_client_select(c_, domain, item, dst, cap);
  }
  /* SelectWithValue：写 SBOw。 */
  int selectWithValue(const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check) {
    return iec_client_select_with_value(c_, domain, item, ctl_val, ctl_num, test, check);
  }
  /* Operate：写 Oper。 */
  int operate(const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check) {
    return iec_client_operate(c_, domain, item, ctl_val, ctl_num, test, check);
  }
  /* TimeActivatedOperate：到点才改过程状态。 */
  int timeOperate(const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check,
                  const uint8_t oper_tm[8]) {
    return iec_client_time_operate(c_, domain, item, ctl_val, ctl_num, test, check, oper_tm);
  }
  /* Cancel：写 Cancel，解除选择。 */
  int controlCancel(const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check) {
    return iec_client_control_cancel(c_, domain, item, ctl_val, ctl_num, test, check);
  }
  /* 解开 LastApplError / CommandTermination。 */
  int parseControlNote(IecCtlNote *out) const { return iec_client_parse_control_note(c_, out); }
  /* 打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志。 */
  int cbEnable(const char *domain, const char *item, int enabled) {
    return iec_client_cb_enable(c_, domain, item, enabled);
  }
  /* 读控制块当前是否已打开，写出 0 关、1 开。 */
  int cbEnabled(const char *domain, const char *item, int *enabled) {
    return iec_client_cb_enabled(c_, domain, item, enabled);
  }
  /* 按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告。非缓冲报告没有这项。 */
  int reportSync(const char *domain, const char *item, const uint8_t id[8]) {
    return iec_client_report_sync(c_, domain, item, id);
  }
  /* 设置报告可选字段（是否带序号、时标、数据集名等，10 位）。报告已打开时不能改。 */
  int reportOptflds(const char *domain, const char *item, uint32_t bits) {
    return iec_client_report_optflds(c_, domain, item, bits);
  }
  /* 设置报告触发条件（数据变化、品质变化、总召唤等，6 位）。报告已打开时不能改。 */
  int reportTrgops(const char *domain, const char *item, uint32_t bits) {
    return iec_client_report_trgops(c_, domain, item, bits);
  }
  /* 设置报告缓冲等待时间（毫秒，到期再发）。报告已打开时不能改。 */
  int reportBuftm(const char *domain, const char *item, uint32_t ms) {
    return iec_client_report_buftm(c_, domain, item, ms);
  }
  /* 设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）。报告已打开时不能改。 */
  int reportIntgpd(const char *domain, const char *item, uint32_t ms) {
    return iec_client_report_intgpd(c_, domain, item, ms);
  }
  /* 设置报告标识字符串。报告已打开时不能改。 */
  int reportRptid(const char *domain, const char *item, const char *rptid) {
    return iec_client_report_rptid(c_, domain, item, rptid);
  }
  /* 设置报告关联的数据集。找不到数据集则失败。报告已打开时不能改。 */
  int reportDatset(const char *domain, const char *item, const char *datset) {
    return iec_client_report_datset(c_, domain, item, datset);
  }
  /* 设置 GOOSE 事件后最短重传间隔（毫秒）。正在发布时不能改。 */
  int gocbMintime(const char *domain, const char *item, uint32_t ms) {
    return iec_client_gocb_mintime(c_, domain, item, ms);
  }
  /* 设置 GOOSE 稳定后心跳重传间隔（毫秒）。正在发布时不能改。 */
  int gocbMaxtime(const char *domain, const char *item, uint32_t ms) {
    return iec_client_gocb_maxtime(c_, domain, item, ms);
  }
  /* 设置 GOOSE 应用标识。正在发布时不能改；组态改了配置版本加一。 */
  int gocbGoid(const char *domain, const char *item, const char *goid) {
    return iec_client_gocb_goid(c_, domain, item, goid);
  }
  /* 设置 GOOSE 关联的数据集。找不到数据集则失败。正在发布时不能改。 */
  int gocbDatset(const char *domain, const char *item, const char *datset) {
    return iec_client_gocb_datset(c_, domain, item, datset);
  }
  /* 设置 GOOSE 报文里整数是否定长编码。第 2.1 版起才有。正在发布时不能改。 */
  int gocbFixed(const char *domain, const char *item, int enable) {
    return iec_client_gocb_fixed(c_, domain, item, enable);
  }
  /* 设置采样率。正在发布时不能改。 */
  int svcbSmprate(const char *domain, const char *item, uint32_t rate) {
    return iec_client_svcb_smprate(c_, domain, item, rate);
  }
  /* 设置组播/单播采样标识。正在发布时不能改。 */
  int svcbSvid(const char *domain, const char *item, const char *svid) {
    return iec_client_svcb_svid(c_, domain, item, svid);
  }
  /* 设置采样模式（按周波、按秒等）。第 1 版没有这项。正在发布时不能改。 */
  int svcbSmpmod(const char *domain, const char *item, uint32_t mod) {
    return iec_client_svcb_smpmod(c_, domain, item, mod);
  }
  /* 设置采样同步标识：0 未同步，1 本地，2 全局。正在发布时不能改。 */
  int svcbSmpsynch(const char *domain, const char *item, uint32_t synch) {
    return iec_client_svcb_smpsynch(c_, domain, item, synch);
  }
  /* 设置一帧以太网里装几个采样块（1～255）。正在发布时不能改。 */
  int svcbNoasdu(const char *domain, const char *item, uint32_t n) {
    return iec_client_svcb_noasdu(c_, domain, item, n);
  }
  /* 设置采样值可选字段（时标、采样率等，8 位）。正在发布时不能改。 */
  int svcbOptflds(const char *domain, const char *item, uint32_t bits) {
    return iec_client_svcb_optflds(c_, domain, item, bits);
  }
  /* 设置采样值报文里整数是否定长编码。第 2.1 版起才有。正在发布时不能改。 */
  int svcbFixed(const char *domain, const char *item, int enable) {
    return iec_client_svcb_fixed(c_, domain, item, enable);
  }
  /* 设置采样值关联的数据集。找不到数据集则失败。正在发布时不能改。 */
  int svcbDatset(const char *domain, const char *item, const char *datset) {
    return iec_client_svcb_datset(c_, domain, item, datset);
  }
  /* 设置日志触发条件（数据变化等，6 位）。正在记日志时不能改。 */
  int lcbTrgops(const char *domain, const char *item, uint32_t bits) {
    return iec_client_lcb_trgops(c_, domain, item, bits);
  }
  /* 设置日志完整性周期（毫秒；0 表示不按周期记）。正在记日志时不能改。 */
  int lcbIntgpd(const char *domain, const char *item, uint32_t ms) {
    return iec_client_lcb_intgpd(c_, domain, item, ms);
  }
  /* 设置日志缓冲等待时间（毫秒）。正在记日志时不能改。 */
  int lcbBuftm(const char *domain, const char *item, uint32_t ms) {
    return iec_client_lcb_buftm(c_, domain, item, ms);
  }
  /* 设置日志关联的数据集。找不到数据集则失败。正在记日志时不能改。 */
  int lcbDatset(const char *domain, const char *item, const char *datset) {
    return iec_client_lcb_datset(c_, domain, item, datset);
  }
  /* 设置日志引用（记到哪本日志）。空串失败。正在记日志时不能改。 */
  int lcbLogref(const char *domain, const char *item, const char *logref) {
    return iec_client_lcb_logref(c_, domain, item, logref);
  }
  /* 设置日志条目要带哪些可选字段（序号、时标等，8 位）。正在记日志时不能改。 */
  int lcbOptflds(const char *domain, const char *item, uint32_t bits) {
    return iec_client_lcb_optflds(c_, domain, item, bits);
  }
  /* 预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放。 */
  int cbReserve(const char *domain, const char *item, int32_t resv_tms) {
    return iec_client_cb_reserve(c_, domain, item, resv_tms);
  }
  /* 读预留状态：非缓冲报告/单播采样值是 0 或 1；缓冲报告/定值组是剩余秒，独占为 -1。 */
  int cbReserved(const char *domain, const char *item, int32_t *resv_tms) {
    return iec_client_cb_reserved(c_, domain, item, resv_tms);
  }
  /* 最近一次客户端错误文本；没有错误时是空串。 */
  const char *lastError() const { return iec_client_last_error(c_); }

 private:
  IecClient *c_;
};

}  /* 命名空间 iec：C++ 薄封装，真正协议在 C 库 */
