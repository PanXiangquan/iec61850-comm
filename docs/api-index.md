# 公开接口速查（623 个）

[语言 / Language](../README.md) · **中文** | [English](en/api-index.md)

[总览](../README.zh-CN.md) · [按任务选接口](../README.zh-CN.md#这么多接口怎么选) · [按名字速查](api-index.md) · [类型](types.md)

## 公开接口（623 个）

以 `iec61850.h` 里 `IEC_API` 函数为准。回调类型另计 3 个：`IecCtlFn`、`IecFrameFn`、`IecDataFn`。

这一节是查阅手册。一个项目按角色只调用其中一部分，先看 [按任务选接口](../README.zh-CN.md#这么多接口怎么选)。

每个函数含原型、参数方向（入/出）、类型和说明。目录缓冲 `buf` 均为多行文本，每行一个名字，行尾 `\n`。

先用分组跳转，再用按名字表。浏览器里 **Ctrl+F** 搜 `iec_` 函数名。

按分组跳转：

- [1. 库信息与时间](api-01-library.md#api-1)
- [2. 模型](api-02-model.md#api-2)
- [3. 数据节点](api-03-node.md#api-3)
- [4. 控制与定值组（装置侧）](api-04-control-sg.md#api-4)
- [5. 报告（装置侧）](api-05-report.md#api-5)
- [6. GOOSE / 采样值（装置侧）](api-06-goose-sv.md#api-6)
- [7. 进程内日志与文件](api-07-log-file.md#api-7)
- [8. 运行时与 MMS 服务端](api-08-server.md#api-8)
- [9. 客户端·连接](api-09-client-connect.md#api-9)
- [10. 客户端·叶子读写与遥控](api-10-client-rw.md#api-10)
- [11. 客户端·目录与定义](api-11-client-dir.md#api-11)
- [12. 客户端·数据集](api-12-client-dataset.md#api-12)
- [13. 客户端·文件](api-13-client-file.md#api-13)
- [14. 客户端·控制块、定值组、总召唤](api-14-client-cb.md#api-14)
- [15. 客户端·日志与引用](api-15-client-log.md#api-15)


<h3 id="fn-index">按名字速查</h3>

点函数名跳到参数表。说明只写作用；参数见该条详情。

| 函数 | 作用 | 分组 |
|------|------|------|
| [`iec_version`](api-01-library.md#fn-iec_version) | 读本库版本字符串（静态，不要 free） | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_name`](api-01-library.md#fn-iec_edition_name) | 把数值译成短名 Ed1/Ed2/Ed2.1/Ed2.2 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_from_name`](api-01-library.md#fn-iec_edition_from_name) | 把短名（Ed1、Ed2、Ed2.1、Ed2.2、latest）解析成数值 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_latest`](api-01-library.md#fn-iec_edition_latest) | 返回本库最新档数值（Ed2.2） | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_count`](api-01-library.md#fn-iec_edition_count) | 返回本库实现的大版个数（固定 4） | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_at`](api-01-library.md#fn-iec_edition_at) | 按序号取大版数值：0=Ed1 … 3=Ed2.2 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_names`](api-01-library.md#fn-iec_edition_names) | 返回短名列表 `Ed1,Ed2,Ed2.1,Ed2.2` | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_backward_ok`](api-01-library.md#fn-iec_edition_backward_ok) | 是否可用最新档连旧装置；本库固定返回 0 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_mms_superset`](api-01-library.md#fn-iec_edition_mms_superset) | 判断较新档的 MMS 可选属性是否覆盖较旧档 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_wire_compat`](api-01-library.md#fn-iec_edition_wire_compat) | 判断两档报文能否互通（仅同档或 2.1↔2.2） | [库信息与时间](api-01-library.md#api-1) |
| [`iec_model_set_edition_name`](api-01-library.md#fn-iec_model_set_edition_name) | 给空模型指定通讯档；装 SCL 后以 SCL 为准 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_client_set_edition_name`](api-01-library.md#fn-iec_client_set_edition_name) | 主站按短名指定对端档；连 Ed1 装置必须调这个 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_client_edition_has`](api-01-library.md#fn-iec_client_edition_has) | 问当前客户端会话是否具备某项能力 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_model_edition_has`](api-01-library.md#fn-iec_model_edition_has) | 问当前模型是否具备某项能力 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_model_ld_beh`](api-01-library.md#fn-iec_model_ld_beh) | 读逻辑设备运行模式（IEC_BEH_*） | [库信息与时间](api-01-library.md#api-1) |
| [`iec_model_ld_loc`](api-01-library.md#fn-iec_model_ld_loc) | 读逻辑设备就地/远方 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_model_ld_health`](api-01-library.md#fn-iec_model_ld_health) | 读逻辑设备健康（IEC_HEALTH_*） | [库信息与时间](api-01-library.md#api-1) |
| [`iec_goose_set_fixed`](api-01-library.md#fn-iec_goose_set_fixed) | 强制或关闭该 GOOSE 控制块的定长整数编码 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_comm_ready`](api-01-library.md#fn-iec_comm_ready) | 自检短名与能力表是否齐全 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_comm_profiles`](api-01-library.md#fn-iec_comm_profiles) | 列出本库支持的 MMS 通讯方式（IPv4/IPv6/TLS 等） | [库信息与时间](api-01-library.md#api-1) |
| [`iec_fc_name`](api-01-library.md#fn-iec_fc_name) | 把功能约束数值译成 ST、MX、CO 这类两字母 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_kind_name`](api-01-library.md#fn-iec_kind_name) | 把数据种类数值译成 bool、int、float 等短名 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_strerror`](api-01-library.md#fn-iec_strerror) | 把返回的错误码译成中文短句 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_time_now`](api-01-library.md#fn-iec_time_now) | 把当前 UTC 写入 8 字节缓冲 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_time_from_unix`](api-01-library.md#fn-iec_time_from_unix) | 由 Unix 秒和微秒组装 8 字节 UTC | [库信息与时间](api-01-library.md#api-1) |
| [`iec_time_to_unix`](api-01-library.md#fn-iec_time_to_unix) | 从 8 字节 UTC 取出 Unix 秒 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_mono_ms`](api-01-library.md#fn-iec_mono_ms) | 单调毫秒，用于超时和重传，会回绕 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_tls_supported`](api-01-library.md#fn-iec_tls_supported) | 本构建是否能做 MMS TLS 客户端握手 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_model_create`](api-02-model.md#fn-iec_model_create) | 创建空模型，失败返回空 | [模型](api-02-model.md#api-2) |
| [`iec_model_destroy`](api-02-model.md#fn-iec_model_destroy) | 释放模型以及它拥有的报告缓冲、日志和文件副本 | [模型](api-02-model.md#api-2) |
| [`iec_model_load_file`](api-02-model.md#fn-iec_model_load_file) | 从 SCL 文件装入模型；只装第一个 IED 的第一个带 Server 的 AccessPoint | [模型](api-02-model.md#api-2) |
| [`iec_model_load_memory`](api-02-model.md#fn-iec_model_load_memory) | 从内存中的 SCL 文本装入模型 | [模型](api-02-model.md#api-2) |
| [`iec_model_load_file_ied`](api-02-model.md#fn-iec_model_load_file_ied) | 从 SCL 文件装入指定 IED 和 AccessPoint | [模型](api-02-model.md#api-2) |
| [`iec_model_load_memory_ied`](api-02-model.md#fn-iec_model_load_memory_ied) | 从内存 SCL 装入指定 IED 和 AccessPoint | [模型](api-02-model.md#api-2) |
| [`iec_scl_ied_names`](api-02-model.md#fn-iec_scl_ied_names) | 列出 SCL 文本里全部 IED 名 | [模型](api-02-model.md#api-2) |
| [`iec_scl_ap_names`](api-02-model.md#fn-iec_scl_ap_names) | 列出某个 IED 的 AccessPoint 名 | [模型](api-02-model.md#api-2) |
| [`iec_scl_ied_names_file`](api-02-model.md#fn-iec_scl_ied_names_file) | 从 SCL 文件列出 IED 名 | [模型](api-02-model.md#api-2) |
| [`iec_scl_ap_names_file`](api-02-model.md#fn-iec_scl_ap_names_file) | 从 SCL 文件列出 AccessPoint 名 | [模型](api-02-model.md#api-2) |
| [`iec_model_domain_count`](api-02-model.md#fn-iec_model_domain_count) | 逻辑设备个数（MMS 域名个数） | [模型](api-02-model.md#api-2) |
| [`iec_model_domain_name`](api-02-model.md#fn-iec_model_domain_name) | 第 index 个 MMS 域名，从 0 起 | [模型](api-02-model.md#api-2) |
| [`iec_model_ln_count`](api-02-model.md#fn-iec_model_ln_count) | 指定逻辑设备下的逻辑节点个数 | [模型](api-02-model.md#api-2) |
| [`iec_model_ln_at`](api-02-model.md#fn-iec_model_ln_at) | 第 index 个逻辑节点，从 0 起 | [模型](api-02-model.md#api-2) |
| [`iec_model_dataset_count`](api-02-model.md#fn-iec_model_dataset_count) | 指定逻辑设备下的数据集个数 | [模型](api-02-model.md#api-2) |
| [`iec_model_dataset_item`](api-02-model.md#fn-iec_model_dataset_item) | 第 index 个数据集 MMS 名 LN$name | [模型](api-02-model.md#api-2) |
| [`iec_model_dataset_member_count`](api-02-model.md#fn-iec_model_dataset_member_count) | 数据集成员个数 | [模型](api-02-model.md#api-2) |
| [`iec_model_dataset_member_at`](api-02-model.md#fn-iec_model_dataset_member_at) | 第 index 个数据集成员节点 | [模型](api-02-model.md#api-2) |
| [`iec_model_dataset_dynamic`](api-02-model.md#fn-iec_model_dataset_dynamic) | 非 0 表示 CreateDataSet 建的可删数据集 | [模型](api-02-model.md#api-2) |
| [`iec_model_conf_ds_max`](api-02-model.md#fn-iec_model_conf_ds_max) | 读 ConfDataSet max。未声明时为 0xffffffff | [模型](api-02-model.md#api-2) |
| [`iec_model_conf_ds_attr`](api-02-model.md#fn-iec_model_conf_ds_attr) | 读 ConfDataSet maxAttributes。未声明时为 0xffffffff | [模型](api-02-model.md#api-2) |
| [`iec_model_dyn_ds_max`](api-02-model.md#fn-iec_model_dyn_ds_max) | 读 DynDataSet max。未声明时为 0xffffffff | [模型](api-02-model.md#api-2) |
| [`iec_model_dyn_ds_attr`](api-02-model.md#fn-iec_model_dyn_ds_attr) | 读 DynDataSet maxAttributes。未声明时为 0xffffffff | [模型](api-02-model.md#api-2) |
| [`iec_model_conf_ds_modify`](api-02-model.md#fn-iec_model_conf_ds_modify) | 读 ConfDataSet modify。没写 Services 时为 1 | [模型](api-02-model.md#api-2) |
| [`iec_model_rpt_max`](api-02-model.md#fn-iec_model_rpt_max) | 读 ConfReportControl max。未声明时为 0xffffffff | [模型](api-02-model.md#api-2) |
| [`iec_model_rpt_max_buf`](api-02-model.md#fn-iec_model_rpt_max_buf) | 读 ConfReportControl maxBuf。没写时为 0xffffffff | [模型](api-02-model.md#api-2) |
| [`iec_model_rpt_buf_conf`](api-02-model.md#fn-iec_model_rpt_buf_conf) | 读 ConfReportControl bufConf | [模型](api-02-model.md#api-2) |
| [`iec_model_sv_delivery_conf`](api-02-model.md#fn-iec_model_sv_delivery_conf) | 读 SMVsc deliveryConf | [模型](api-02-model.md#api-2) |
| [`iec_model_sg_conf_resv`](api-02-model.md#fn-iec_model_sg_conf_resv) | 读 ConfSG resvTms | [模型](api-02-model.md#api-2) |
| [`iec_model_comm_ipv6`](api-02-model.md#fn-iec_model_comm_ipv6) | 读 CommProt ipv6 | [模型](api-02-model.md#api-2) |
| [`iec_model_file_ftp`](api-02-model.md#fn-iec_model_file_ftp) | 读 FileHandling ftp | [模型](api-02-model.md#api-2) |
| [`iec_model_file_ftps`](api-02-model.md#fn-iec_model_file_ftps) | 读 FileHandling ftps | [模型](api-02-model.md#api-2) |
| [`iec_model_client_services`](api-02-model.md#fn-iec_model_client_services) | 读 ClientServices 能力位 | [模型](api-02-model.md#api-2) |
| [`iec_model_client_max_attr`](api-02-model.md#fn-iec_model_client_max_attr) | 读 ClientServices maxAttributes | [模型](api-02-model.md#api-2) |
| [`iec_model_client_max_reports`](api-02-model.md#fn-iec_model_client_max_reports) | 读 ClientServices maxReports | [模型](api-02-model.md#api-2) |
| [`iec_model_client_max_goose`](api-02-model.md#fn-iec_model_client_max_goose) | 读 ClientServices maxGOOSE | [模型](api-02-model.md#api-2) |
| [`iec_model_client_max_smv`](api-02-model.md#fn-iec_model_client_max_smv) | 读 ClientServices maxSMV | [模型](api-02-model.md#api-2) |
| [`iec_model_sub_goose_max`](api-02-model.md#fn-iec_model_sub_goose_max) | 读 SupSubscription maxGo | [模型](api-02-model.md#api-2) |
| [`iec_model_sub_sv_max`](api-02-model.md#fn-iec_model_sub_sv_max) | 读 SupSubscription maxSv | [模型](api-02-model.md#api-2) |
| [`iec_model_sigref_max`](api-02-model.md#fn-iec_model_sigref_max) | 读 ConfSigRef max。没写时为 0xffffffff | [模型](api-02-model.md#api-2) |
| [`iec_model_red_prot`](api-02-model.md#fn-iec_model_red_prot) | 读 RedProt 位 | [模型](api-02-model.md#api-2) |
| [`iec_model_time_sync`](api-02-model.md#fn-iec_model_time_sync) | 读 TimeSyncProt 位 | [模型](api-02-model.md#api-2) |
| [`iec_model_goose_kda`](api-02-model.md#fn-iec_model_goose_kda) | 读 GSESettings kdaParticipant | [模型](api-02-model.md#api-2) |
| [`iec_model_sv_kda`](api-02-model.md#fn-iec_model_sv_kda) | 读 SMVSettings kdaParticipant | [模型](api-02-model.md#api-2) |
| [`iec_model_log_max`](api-02-model.md#fn-iec_model_log_max) | 读 ConfLogControl max。未声明时为 0xffffffff | [模型](api-02-model.md#api-2) |
| [`iec_model_goose_max`](api-02-model.md#fn-iec_model_goose_max) | 读 GOOSE max。未声明时为 0xffffffff | [模型](api-02-model.md#api-2) |
| [`iec_model_sv_max`](api-02-model.md#fn-iec_model_sv_max) | 读 SMVsc max。未声明时为 0xffffffff | [模型](api-02-model.md#api-2) |
| [`iec_model_name_length`](api-02-model.md#fn-iec_model_name_length) | 读 Services nameLength。没写 Services 时为 0 | [模型](api-02-model.md#api-2) |
| [`iec_model_conf_ln_fix_prefix`](api-02-model.md#fn-iec_model_conf_ln_fix_prefix) | 读 ConfLNs fixPrefix | [模型](api-02-model.md#api-2) |
| [`iec_model_conf_ln_fix_inst`](api-02-model.md#fn-iec_model_conf_ln_fix_inst) | 读 ConfLNs fixLnInst | [模型](api-02-model.md#api-2) |
| [`iec_model_sv_samples_per_sec`](api-02-model.md#fn-iec_model_sv_samples_per_sec) | 读 SMVSettings samplesPerSec | [模型](api-02-model.md#api-2) |
| [`iec_model_sv_pdc_timestamp`](api-02-model.md#fn-iec_model_sv_pdc_timestamp) | 读 SMVSettings pdcTimeStamp | [模型](api-02-model.md#api-2) |
| [`iec_model_sv_synch_src_id`](api-02-model.md#fn-iec_model_sv_synch_src_id) | 读 SMVSettings synchSrcId | [模型](api-02-model.md#api-2) |
| [`iec_model_sv_rate_count`](api-02-model.md#fn-iec_model_sv_rate_count) | SMVSettings 采样率条数 | [模型](api-02-model.md#api-2) |
| [`iec_model_sv_rate_at`](api-02-model.md#fn-iec_model_sv_rate_at) | 第 index 条采样率及其种类 | [模型](api-02-model.md#api-2) |
| [`iec_model_cb_setting`](api-02-model.md#fn-iec_model_cb_setting) | 读 SCL *Settings 的 Dyn/Conf/Fix。未声明返回 -1 | [模型](api-02-model.md#api-2) |
| [`iec_model_dataset_create`](api-02-model.md#fn-iec_model_dataset_create) | 装置侧 CreateDataSet | [模型](api-02-model.md#api-2) |
| [`iec_model_dataset_delete`](api-02-model.md#fn-iec_model_dataset_delete) | 装置侧 DeleteDataSet | [模型](api-02-model.md#api-2) |
| [`iec_model_dataset_modify`](api-02-model.md#fn-iec_model_dataset_modify) | 装置侧改预配置数据集的成员 | [模型](api-02-model.md#api-2) |
| [`iec_model_dataset_read`](api-02-model.md#fn-iec_model_dataset_read) | 装置侧 GetDataSetValues | [模型](api-02-model.md#api-2) |
| [`iec_model_dataset_write`](api-02-model.md#fn-iec_model_dataset_write) | 装置侧 SetDataSetValues；Data 条数必须等于成员数 | [模型](api-02-model.md#api-2) |
| [`iec_model_find`](api-02-model.md#fn-iec_model_find) | 按 ref（domain/LN.DO.DA）查找节点 | [模型](api-02-model.md#api-2) |
| [`iec_model_lookup_mms`](api-02-model.md#fn-iec_model_lookup_mms) | 按 MMS 对象名 LN$FC$DO$DA 查找节点 | [模型](api-02-model.md#api-2) |
| [`iec_model_names`](api-02-model.md#fn-iec_model_names) | 装置侧 GetNameList | [模型](api-02-model.md#api-2) |
| [`iec_model_server_dir`](api-02-model.md#fn-iec_model_server_dir) | 装置侧 GetServerDirectory | [模型](api-02-model.md#api-2) |
| [`iec_model_ln_dir`](api-02-model.md#fn-iec_model_ln_dir) | 装置侧 GetLogicalDeviceDirectory | [模型](api-02-model.md#api-2) |
| [`iec_model_ln_objects`](api-02-model.md#fn-iec_model_ln_objects) | 装置侧 GetLogicalNodeDirectory | [模型](api-02-model.md#api-2) |
| [`iec_model_dataset_dir`](api-02-model.md#fn-iec_model_dataset_dir) | 装置侧 GetDataSetDirectory | [模型](api-02-model.md#api-2) |
| [`iec_model_data_dir`](api-02-model.md#fn-iec_model_data_dir) | 装置侧 GetDataDirectory | [模型](api-02-model.md#api-2) |
| [`iec_model_data_def`](api-02-model.md#fn-iec_model_data_def) | 装置侧 GetDataDefinition 种类短名 | [模型](api-02-model.md#api-2) |
| [`iec_model_data_def_text`](api-02-model.md#fn-iec_model_data_def_text) | 装置侧 GetDataDefinition 文本 | [模型](api-02-model.md#api-2) |
| [`iec_model_data_read`](api-02-model.md#fn-iec_model_data_read) | 装置侧 GetDataValues | [模型](api-02-model.md#api-2) |
| [`iec_model_data_write`](api-02-model.md#fn-iec_model_data_write) | 装置侧 SetDataValues | [模型](api-02-model.md#api-2) |
| [`iec_model_read_all`](api-02-model.md#fn-iec_model_read_all) | 装置侧 GetAllDataValues | [模型](api-02-model.md#api-2) |
| [`iec_model_all_cb`](api-02-model.md#fn-iec_model_all_cb) | 列出该 LN 下各类控制块 MMS 名 | [模型](api-02-model.md#api-2) |
| [`iec_model_all_cb_values`](api-02-model.md#fn-iec_model_all_cb_values) | 装置侧 GetAllCBValues | [模型](api-02-model.md#api-2) |
| [`iec_model_identify`](api-02-model.md#fn-iec_model_identify) | 装置侧 Identify | [模型](api-02-model.md#api-2) |
| [`iec_model_set_identify`](api-02-model.md#fn-iec_model_set_identify) | 设置 Identify 厂商、型号、修订；超长失败不截断 | [模型](api-02-model.md#api-2) |
| [`iec_model_status`](api-02-model.md#fn-iec_model_status) | 装置侧 GetServerStatus | [模型](api-02-model.md#api-2) |
| [`iec_model_set_status`](api-02-model.md#fn-iec_model_set_status) | 装置侧改 GetServerStatus；logical 为 1 时 MMS 写拒绝 | [模型](api-02-model.md#api-2) |
| [`iec_model_ds_ref`](api-02-model.md#fn-iec_model_ds_ref) | 控制块 DatSet 第 index 个成员 MMS 名 | [模型](api-02-model.md#api-2) |
| [`iec_model_ds_element`](api-02-model.md#fn-iec_model_ds_element) | 成员在控制块 DatSet 里的序号 | [模型](api-02-model.md#api-2) |
| [`iec_model_set_data_hook`](api-02-model.md#fn-iec_model_set_data_hook) | 数据变化时回调；fn 为空表示取消 | [模型](api-02-model.md#api-2) |
| [`iec_model_set_sim`](api-02-model.md#fn-iec_model_set_sim) | 打开或关闭 GOOSE/SV 仿真位 | [模型](api-02-model.md#api-2) |
| [`iec_model_sim`](api-02-model.md#fn-iec_model_sim) | 读当前仿真开关（未考虑版本是否允许） | [模型](api-02-model.md#api-2) |
| [`iec_node_name`](api-03-node.md#fn-iec_node_name) | 读节点短名 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_kind`](api-03-node.md#fn-iec_node_kind) | 读节点数据种类 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_bit_len`](api-03-node.md#fn-iec_node_bit_len) | 读叶子宽度：整数 SCL 位数，FLOAT64 为 64，位串为位数 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_vis_max`](api-03-node.md#fn-iec_node_vis_max) | 读可见字符串/Unicode 最大字节数 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_octet_max`](api-03-node.md#fn-iec_node_octet_max) | 读八位组最大字节数（Octet64 为 64） | [数据节点](api-03-node.md#api-3) |
| [`iec_node_fc`](api-03-node.md#fn-iec_node_fc) | 读节点功能约束两字母 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_child`](api-03-node.md#fn-iec_node_child) | 取第一个子节点 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_child_count`](api-03-node.md#fn-iec_node_child_count) | 读直接子节点个数 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_child_at`](api-03-node.md#fn-iec_node_child_at) | 取第 index 个直接子节点，从 0 起 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_child_named`](api-03-node.md#fn-iec_node_child_named) | 按短名找直接子节点 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_next`](api-03-node.md#fn-iec_node_next) | 取下一兄弟节点 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_parent`](api-03-node.md#fn-iec_node_parent) | 取父节点 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_obj_ref`](api-03-node.md#fn-iec_node_obj_ref) | 拼出 domain/LN.DO.DA，与 iec_model_find 互逆 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_mms_item`](api-03-node.md#fn-iec_node_mms_item) | 拼出 LN$FC$DO$DA，给 MMS 对象名 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_bool`](api-03-node.md#fn-iec_node_set_bool) | 写布尔叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_bool`](api-03-node.md#fn-iec_node_get_bool) | 读布尔叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_int`](api-03-node.md#fn-iec_node_set_int) | 写有符号整数叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_int`](api-03-node.md#fn-iec_node_get_int) | 读有符号整数叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_int128`](api-03-node.md#fn-iec_node_set_int128) | 写 INT128 叶子；be 为 16 字节大端补码 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_int128`](api-03-node.md#fn-iec_node_get_int128) | 读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_uint128`](api-03-node.md#fn-iec_node_set_uint128) | 写 INT128U 叶子；be 为 16 字节无符号大端 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_uint128`](api-03-node.md#fn-iec_node_get_uint128) | 读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_float`](api-03-node.md#fn-iec_node_set_float) | 写浮点叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_float`](api-03-node.md#fn-iec_node_get_float) | 读浮点叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_bitstr`](api-03-node.md#fn-iec_node_set_bitstr) | 写位串叶子；bit 0 是第一个发出去的位 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_bitstr`](api-03-node.md#fn-iec_node_get_bitstr) | 读位串叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_bitstr_bytes`](api-03-node.md#fn-iec_node_set_bitstr_bytes) | 写任意长度位串；bit0 在第一字节最高位 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_bitstr_bytes`](api-03-node.md#fn-iec_node_get_bitstr_bytes) | 读任意长度位串到字节缓冲 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_vis`](api-03-node.md#fn-iec_node_set_vis) | 写可见字符串叶子（只保存指针，调用方保证寿命） | [数据节点](api-03-node.md#api-3) |
| [`iec_node_vis`](api-03-node.md#fn-iec_node_vis) | 读可见字符串叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_utf8`](api-03-node.md#fn-iec_node_set_utf8) | 写 Unicode255 叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_utf8`](api-03-node.md#fn-iec_node_get_utf8) | 读 Unicode255 叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_btime`](api-03-node.md#fn-iec_node_set_btime) | 写 EntryTime BinaryTime | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_btime`](api-03-node.md#fn-iec_node_get_btime) | 读 EntryTime BinaryTime | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_quality`](api-03-node.md#fn-iec_node_set_quality) | 写 13 位品质，并同步同级名为 q 的位串 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_quality`](api-03-node.md#fn-iec_node_get_quality) | 读 13 位品质 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_qbit`](api-03-node.md#fn-iec_node_set_qbit) | 置或清品质位；on 非 0 置位，0 清位 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_bool`](api-03-node.md#fn-iec_node_substitute_bool) | 用布尔值取代叶子；enabled 非 0 时 get 返回取代值 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_utc`](api-03-node.md#fn-iec_node_substitute_utc) | 用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_int64`](api-03-node.md#fn-iec_node_substitute_int64) | 用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_int128`](api-03-node.md#fn-iec_node_substitute_int128) | 用 INT128 取代整数叶子；get_int128 与 MMS 读走取代值 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_uint64`](api-03-node.md#fn-iec_node_substitute_uint64) | 用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_uint128`](api-03-node.md#fn-iec_node_substitute_uint128) | 用 INT128U 取代无符号叶子；get_uint128 与 MMS 读走取代值 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_double`](api-03-node.md#fn-iec_node_substitute_double) | 用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_octet`](api-03-node.md#fn-iec_node_substitute_octet) | 用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_bitstr`](api-03-node.md#fn-iec_node_substitute_bitstr) | 用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_bitstr_bytes`](api-03-node.md#fn-iec_node_substitute_bitstr_bytes) | 用任意长度位串取代叶子；get_bitstr_bytes 与 MMS 读走取代值 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_utf8`](api-03-node.md#fn-iec_node_substitute_utf8) | 用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_sub_on`](api-03-node.md#fn-iec_node_sub_on) | 取代是否生效 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_sub_quality`](api-03-node.md#fn-iec_node_sub_quality) | 读取代品质 subQ | [数据节点](api-03-node.md#api-3) |
| [`iec_node_saddr`](api-03-node.md#fn-iec_node_saddr) | 读 DAI、SDI 或 DA 的 sAddr。没写过返回空串。 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_transient`](api-03-node.md#fn-iec_node_transient) | 节点或其数据对象是否标了 SCL transient | [数据节点](api-03-node.md#api-3) |
| [`iec_control_set_handler`](api-04-control-sg.md#fn-iec_control_set_handler) | 安装控制挂钩；真正 Operate 时回调 fn | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_select`](api-04-control-sg.md#fn-iec_control_select) | Select：按 client_id 选择控制对象 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_operate`](api-04-control-sg.md#fn-iec_control_operate) | Operate：执行控制命令并改过程状态 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_cancel`](api-04-control-sg.md#fn-iec_control_cancel) | Cancel：解除该 client_id 的选择 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_cancel_cmd`](api-04-control-sg.md#fn-iec_control_cancel_cmd) | 带完整控制参数的 Cancel；SBOw 或挂起 Operate 之后参数必须一致 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_tick`](api-04-control-sg.md#fn-iec_control_tick) | 清过期选择；sboTimeout 到点发 LastApplError | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_count`](api-04-control-sg.md#fn-iec_control_count) | 可控对象个数 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_ref`](api-04-control-sg.md#fn-iec_control_ref) | 第 index 个可控对象引用 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_selected`](api-04-control-sg.md#fn-iec_control_selected) | 读选择状态和选择者 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_remain_ms`](api-04-control-sg.md#fn-iec_control_remain_ms) | 选择剩余毫秒 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_timed`](api-04-control-sg.md#fn-iec_control_timed) | TimeActivatedOperate 是否还在等 operTm | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_oper_tm`](api-04-control-sg.md#fn-iec_control_oper_tm) | 读出挂起的 operTm | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_timed_remain_s`](api-04-control-sg.md#fn-iec_control_timed_remain_s) | TimeActivatedOperate 剩余秒 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_control_model`](api-04-control-sg.md#fn-iec_control_model) | 读 ctlModel | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_select_active`](api-04-control-sg.md#fn-iec_sg_select_active) | 切换激活定值组，sg 从 1 起 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_select_edit`](api-04-control-sg.md#fn-iec_sg_select_edit) | 选择编辑定值组，sg 从 1 起 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_bool`](api-04-control-sg.md#fn-iec_sg_set_bool) | 把布尔定值写入当前编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_int64`](api-04-control-sg.md#fn-iec_sg_set_int64) | 把 INT64 定值写入当前编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_uint64`](api-04-control-sg.md#fn-iec_sg_set_uint64) | 把 INT64U 定值写入当前编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_double`](api-04-control-sg.md#fn-iec_sg_set_double) | 把 FLOAT64 定值写入当前编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_utf8`](api-04-control-sg.md#fn-iec_sg_set_utf8) | 把 Unicode 定值写入当前编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_utc`](api-04-control-sg.md#fn-iec_sg_set_utc) | 把 Timestamp/EntryTime 定值写入当前编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_octet`](api-04-control-sg.md#fn-iec_sg_set_octet) | 把八位组定值写入当前编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_int128`](api-04-control-sg.md#fn-iec_sg_set_int128) | 把 INT128 定值写入当前编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_uint128`](api-04-control-sg.md#fn-iec_sg_set_uint128) | 把 INT128U 定值写入当前编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_bitstr`](api-04-control-sg.md#fn-iec_sg_set_bitstr) | 把位串定值写入当前编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_bitstr_bytes`](api-04-control-sg.md#fn-iec_sg_set_bitstr_bytes) | 把任意长度位串定值写入当前编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_confirm`](api-04-control-sg.md#fn-iec_sg_confirm) | 确认编辑组，随后切换激活组才读到新值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_bool`](api-04-control-sg.md#fn-iec_sg_get_bool) | 读当前激活组的布尔定值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_vis`](api-04-control-sg.md#fn-iec_sg_get_vis) | 读当前激活组的可见字符串定值；缓冲不够失败 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_int64`](api-04-control-sg.md#fn-iec_sg_get_int64) | 读当前激活组的 INT64 定值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_uint64`](api-04-control-sg.md#fn-iec_sg_get_uint64) | 读当前激活组的 INT64U 定值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_double`](api-04-control-sg.md#fn-iec_sg_get_double) | 读当前激活组的 FLOAT64 定值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_utf8`](api-04-control-sg.md#fn-iec_sg_get_utf8) | 读当前激活组的 Unicode 定值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_utc`](api-04-control-sg.md#fn-iec_sg_get_utc) | 读当前激活组的 Timestamp/EntryTime 定值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_octet`](api-04-control-sg.md#fn-iec_sg_get_octet) | 读当前激活组的八位组定值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_int128`](api-04-control-sg.md#fn-iec_sg_get_int128) | 读当前激活组的 INT128 定值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_uint128`](api-04-control-sg.md#fn-iec_sg_get_uint128) | 读当前激活组的 INT128U 定值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_bitstr`](api-04-control-sg.md#fn-iec_sg_get_bitstr) | 读当前激活组的位串定值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_bitstr_bytes`](api-04-control-sg.md#fn-iec_sg_get_bitstr_bytes) | 读当前激活组的任意长度位串定值 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_active`](api-04-control-sg.md#fn-iec_sg_active) | 读当前激活定值组号 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_edit`](api-04-control-sg.md#fn-iec_sg_edit) | 读当前编辑定值组号；0 表示没有编辑组 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_count`](api-04-control-sg.md#fn-iec_sg_count) | 读定值组个数 NumOfSG | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_last_act`](api-04-control-sg.md#fn-iec_sg_last_act) | 读最近一次切换激活组的时刻 LActTm | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_reserve`](api-04-control-sg.md#fn-iec_sg_reserve) | Ed2.1 预留 SGCB，seconds 为秒数，<=0 释放 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_resv_tms`](api-04-control-sg.md#fn-iec_sg_resv_tms) | 读 SGCB.ResvTms 剩余秒 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_resv_owner`](api-04-control-sg.md#fn-iec_sg_resv_owner) | 读预留 SGCB 的客户端编号；未预留为 0 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_sgcb_info`](api-04-control-sg.md#fn-iec_sgcb_info) | 装置侧读定值组控制块当前各属性 | [装置侧控制/定值组](api-04-control-sg.md#api-4) |
| [`iec_report_count`](api-05-report.md#fn-iec_report_count) | 模型里报告控制块实例个数 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_id`](api-05-report.md#fn-iec_report_id) | 第 index 个报告实例的标识字符串 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_item`](api-05-report.md#fn-iec_report_item) | 第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_datset`](api-05-report.md#fn-iec_report_datset) | 第 index 个报告实例的 DatSet（SCL datSet 名） | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_conf_rev`](api-05-report.md#fn-iec_report_conf_rev) | 第 index 个报告实例的 ConfRev | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_buffered`](api-05-report.md#fn-iec_report_buffered) | 该实例是否缓冲报告（缓冲为 1，非缓冲为 0） | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_enable`](api-05-report.md#fn-iec_report_enable) | 使能或禁止该报告实例，并记下 client_id。BRCB 停用后仍有效的 ResvTms 保留。 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_enabled`](api-05-report.md#fn-iec_report_enabled) | 第 index 个报告实例是否已使能 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_clients`](api-05-report.md#fn-iec_report_clients) | 读该报告实例的 ClientLN，每行 iedName/ldInst/LN。 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_client_count`](api-05-report.md#fn-iec_report_client_count) | RptEnabled/ClientLN 个数。 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_client_at`](api-05-report.md#fn-iec_report_client_at) | 第 i 个 ClientLN。 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_info`](api-05-report.md#fn-iec_report_info) | 装置侧读第 index 个报告实例当前各属性 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_set_optflds`](api-05-report.md#fn-iec_report_set_optflds) | 装置侧写报告可选字段；已使能时失败 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_set_trgops`](api-05-report.md#fn-iec_report_set_trgops) | 装置侧写报告触发条件；已使能时失败 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_set_buftm`](api-05-report.md#fn-iec_report_set_buftm) | 装置侧写报告缓冲等待时间；已使能时失败 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_set_intgpd`](api-05-report.md#fn-iec_report_set_intgpd) | 装置侧写报告完整性周期；已使能时失败 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_set_rptid`](api-05-report.md#fn-iec_report_set_rptid) | 装置侧写报告标识；已使能时失败 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_set_datset`](api-05-report.md#fn-iec_report_set_datset) | 装置侧改报告数据集；已使能时失败 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_reserve`](api-05-report.md#fn-iec_report_reserve) | 装置侧预留报告实例；URCB 写 0/1，BRCB 写剩余秒 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_reserved`](api-05-report.md#fn-iec_report_reserved) | 读报告预留；URCB 写出 0/1，BRCB 写出剩余秒 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_set_segment_max`](api-05-report.md#fn-iec_report_set_segment_max) | 设置一条分段报告的内容上限字节数，0 用缺省 900 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_gi`](api-05-report.md#fn-iec_report_gi) | 对该报告实例发总召唤 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_buffered_count`](api-05-report.md#fn-iec_report_buffered_count) | 该实例缓冲里尚未取出的报告条数 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_buf_cap`](api-05-report.md#fn-iec_report_buf_cap) | 该实例缓冲槽数。BRCB 为 1024，URCB 为 1 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_tick`](api-05-report.md#fn-iec_report_tick) | 关掉报告缓冲等待窗口，并按完整性周期发出全数据报告 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_encode`](api-05-report.md#fn-iec_report_encode) | 取出一条报告编码到调用方缓冲区 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_encode_mms`](api-05-report.md#fn-iec_report_encode_mms) | 取出一条报告并套进 MMS 信息报告（变量表名 RPT） | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_head_entry`](api-05-report.md#fn-iec_report_head_entry) | 把最旧一条已缓存报告的 8 字节条目标识写入 id，不取出这条报告 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_sync`](api-05-report.md#fn-iec_report_sync) | 丢掉条目标识不大于 id 的已缓存报告。MMS 写 EntryID 时报告必须已停用 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_purge`](api-05-report.md#fn-iec_report_purge) | 清空这个报告实例的缓冲。MMS 写 PurgeBuf 时报告必须已停用 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_inclusion`](api-05-report.md#fn-iec_report_inclusion) | 解开报告全部包含位；成员超过 32 时用 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_reason`](api-05-report.md#fn-iec_report_reason) | 解开报告全部成员触发原因；成员超过 64 时用 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_report_reasm`](api-05-report.md#fn-iec_report_reasm) | 把分段报告拼进调用方缓冲 | [装置侧报告](api-05-report.md#api-5) |
| [`iec_goose_set_hook`](api-06-goose-sv.md#fn-iec_goose_set_hook) | 安装 GOOSE 发帧挂钩；钩子收到完整以太网帧（0x88B8） | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_count`](api-06-goose-sv.md#fn-iec_goose_count) | 模型里 GOOSE 控制块个数 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_id`](api-06-goose-sv.md#fn-iec_goose_id) | 第 index 个 GoCB 的 GoID | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_item`](api-06-goose-sv.md#fn-iec_goose_item) | 第 index 个 GoCB 的 MMS 名 LN$GO$name | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_datset`](api-06-goose-sv.md#fn-iec_goose_datset) | 第 index 个 GoCB 的 DatSet（SCL datSet 名） | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_conf_rev`](api-06-goose-sv.md#fn-iec_goose_conf_rev) | 第 index 个 GoCB 的 ConfRev | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_tick`](api-06-goose-sv.md#fn-iec_goose_tick) | 按心跳间隔推进 GOOSE 重传 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_enable`](api-06-goose-sv.md#fn-iec_goose_enable) | 装置侧打开或关闭某一路 GOOSE 发布 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_enabled`](api-06-goose-sv.md#fn-iec_goose_enabled) | 第 index 个 GoCB 是否正在发布 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_ied_names`](api-06-goose-sv.md#fn-iec_goose_ied_names) | 读该 GoCB 的 IEDName，每行一个订阅 IED。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_sub_count`](api-06-goose-sv.md#fn-iec_goose_sub_count) | GSEControl/IEDName 订阅方个数。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_sub_at`](api-06-goose-sv.md#fn-iec_goose_sub_at) | 第 i 个订阅 IED 名。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_st_num`](api-06-goose-sv.md#fn-iec_goose_st_num) | 第 index 个 GoCB 当前 stNum | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_sq_num`](api-06-goose-sv.md#fn-iec_goose_sq_num) | 第 index 个 GoCB 当前 sqNum | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_ref`](api-06-goose-sv.md#fn-iec_goose_ref) | 装置侧 GetGoReference | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_element`](api-06-goose-sv.md#fn-iec_goose_element) | 装置侧 GetGOOSEElementNumber | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_info`](api-06-goose-sv.md#fn-iec_goose_info) | 装置侧读第 index 个 GoCB 当前各属性 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_min_ms`](api-06-goose-sv.md#fn-iec_goose_set_min_ms) | 装置侧写 GOOSE 最短重传间隔，不能是 0，也不能大于 MaxTime；正在发布时失败 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_max_ms`](api-06-goose-sv.md#fn-iec_goose_set_max_ms) | 装置侧写 GOOSE 心跳间隔，不能是 0，也不能小于 MinTime；正在发布时失败。TAL 写成 MaxTime 的两倍。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_id`](api-06-goose-sv.md#fn-iec_goose_set_id) | 装置侧写 GoID；正在发布时失败 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_datset`](api-06-goose-sv.md#fn-iec_goose_set_datset) | 装置侧改 GOOSE 数据集；正在发布时失败 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_sec`](api-06-goose-sv.md#fn-iec_goose_set_sec) | 设置 GOOSE 62351-6 密钥；AES-GCM 同时加密 APDU；alg 为 0 关闭 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_sec_next`](api-06-goose-sv.md#fn-iec_goose_set_sec_next) | 登记 GOOSE 62351-6 下一把密钥；alg 为 0 清除 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_live`](api-06-goose-sv.md#fn-iec_goose_live) | 问这一路最近收到的 GOOSE 是否仍在存活时间内 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_phyaddr`](api-06-goose-sv.md#fn-iec_goose_phyaddr) | 读 GoCB.DstAddress（PHYCOMADDR） | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_phyaddr`](api-06-goose-sv.md#fn-iec_goose_set_phyaddr) | 写 GoCB.DstAddress。目的 MAC 必须是组播；APPID 只能 0000–3FFF；正在发布时失败。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_decode`](api-06-goose-sv.md#fn-iec_goose_decode) | 解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_alldata`](api-06-goose-sv.md#fn-iec_goose_alldata) | 取出 GOOSE 帧里全部数据成员 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_apply`](api-06-goose-sv.md#fn-iec_goose_apply) | 按 goID 把 GOOSE allData 写入模型数据集和 ExtRef | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_alldata`](api-06-goose-sv.md#fn-iec_sv_alldata) | 取出采样值帧里的采样数据块 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_hook`](api-06-goose-sv.md#fn-iec_sv_set_hook) | 安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA） | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_count`](api-06-goose-sv.md#fn-iec_sv_count) | 模型里采样值控制块个数 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_id`](api-06-goose-sv.md#fn-iec_sv_id) | 第 index 个 SvCB 的 svID | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_item`](api-06-goose-sv.md#fn-iec_sv_item) | 第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_datset`](api-06-goose-sv.md#fn-iec_sv_datset) | 第 index 个 SvCB 的 DatSet（SCL datSet 名） | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_conf_rev`](api-06-goose-sv.md#fn-iec_sv_conf_rev) | 第 index 个 SvCB 的 ConfRev | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_92le`](api-06-goose-sv.md#fn-iec_sv_set_92le) | 打开或关闭 9-2LE 整数通道打包 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_92le_pack`](api-06-goose-sv.md#fn-iec_sv_92le_pack) | 把电流电压和品质打成 9-2LE 采样块 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_92le_get`](api-06-goose-sv.md#fn-iec_sv_92le_get) | 从 9-2LE 采样块取出第 ch 通道的幅值和品质 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_publish`](api-06-goose-sv.md#fn-iec_sv_publish) | 发布该 SvCB 当前采样队列为一帧以太网 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_sec`](api-06-goose-sv.md#fn-iec_sv_set_sec) | 设置采样值 62351-6 密钥；AES-GCM 同时加密 APDU；参数与 iec_goose_set_sec 相同 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_sec_next`](api-06-goose-sv.md#fn-iec_sv_set_sec_next) | 登记采样值 62351-6 下一把密钥；参数与 iec_sv_set_sec 相同 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_enable`](api-06-goose-sv.md#fn-iec_sv_enable) | 装置侧打开或关闭某一路采样值发布 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_enabled`](api-06-goose-sv.md#fn-iec_sv_enabled) | 第 index 个 SvCB 是否正在发布 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_ied_names`](api-06-goose-sv.md#fn-iec_sv_ied_names) | 读该 SvCB 的 IEDName，每行一个订阅 IED。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_sub_count`](api-06-goose-sv.md#fn-iec_sv_sub_count) | SampledValueControl/IEDName 订阅方个数。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_sub_at`](api-06-goose-sv.md#fn-iec_sv_sub_at) | 第 i 个订阅 IED 名。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_smp_cnt`](api-06-goose-sv.md#fn-iec_sv_smp_cnt) | 第 index 个 SvCB 当前 smpCnt | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_smp_rate`](api-06-goose-sv.md#fn-iec_sv_smp_rate) | 第 index 个 SvCB 的 SmpRate | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_smp_mod`](api-06-goose-sv.md#fn-iec_sv_smp_mod) | 第 index 个 SvCB 的 SmpMod（Ed1 返回 0） | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_noasdu`](api-06-goose-sv.md#fn-iec_sv_noasdu) | 第 index 个 SvCB 的 noASDU | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_info`](api-06-goose-sv.md#fn-iec_sv_info) | 装置侧读第 index 个 SvCB 当前各属性 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_smp_rate`](api-06-goose-sv.md#fn-iec_sv_set_smp_rate) | 装置侧写采样率，不能是 0；正在发布时失败 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_id`](api-06-goose-sv.md#fn-iec_sv_set_id) | 装置侧写 svID；正在发布时失败 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_smp_mod`](api-06-goose-sv.md#fn-iec_sv_set_smp_mod) | 装置侧写采样模式；Ed1 或正在发布时失败 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_smp_synch`](api-06-goose-sv.md#fn-iec_sv_set_smp_synch) | 装置侧写采样同步标识；正在发布时失败 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_datset`](api-06-goose-sv.md#fn-iec_sv_set_datset) | 装置侧改采样值数据集；正在发布时失败 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_reserve`](api-06-goose-sv.md#fn-iec_sv_reserve) | 装置侧预留单播采样值；MSVCB 失败 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_reserved`](api-06-goose-sv.md#fn-iec_sv_reserved) | 读单播采样值预留；MSVCB 写出 0 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_ref`](api-06-goose-sv.md#fn-iec_sv_ref) | 装置侧 GetMSVReference / GetUSVReference | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_element`](api-06-goose-sv.md#fn-iec_sv_element) | 装置侧 GetMSVElementNumber / GetUSVElementNumber | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_phyaddr`](api-06-goose-sv.md#fn-iec_sv_phyaddr) | 读 SvCB.DstAddress（PHYCOMADDR） | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_phyaddr`](api-06-goose-sv.md#fn-iec_sv_set_phyaddr) | 写 SvCB.DstAddress。MSVCB 目的必须是组播，USVCB 必须是单播；APPID 只能 4000–7FFF；正在发布时失败。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_gmid`](api-06-goose-sv.md#fn-iec_sv_set_gmid) | Ed2.1 起写入 ASDU 的 gmIdentity；空指针去掉该字段 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_gmid`](api-06-goose-sv.md#fn-iec_sv_gmid) | 读出当前 SvCB 的 gmIdentity | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_decode`](api-06-goose-sv.md#fn-iec_sv_decode) | 解开采样值以太网帧：采样标识、采样计数、采样内容 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_apply`](api-15-client-log.md#fn-iec_sv_apply) | 按 svID/APPID/confRev 把采样值写入匹配的 SvCB 数据集 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_lcb_count`](api-07-log-file.md#fn-iec_lcb_count) | 模型里日志控制块个数 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_id`](api-07-log-file.md#fn-iec_lcb_id) | 第 index 个 LCB 的 LogRef（SCL logName） | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_item`](api-07-log-file.md#fn-iec_lcb_item) | 第 index 个 LCB 的 MMS 名 LN$LG$name | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_datset`](api-07-log-file.md#fn-iec_lcb_datset) | 第 index 个 LCB 的 DatSet（SCL datSet 名） | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_enabled`](api-07-log-file.md#fn-iec_lcb_enabled) | 第 index 个 LCB 是否记日志 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_enable`](api-07-log-file.md#fn-iec_lcb_enable) | 装置侧打开或关闭日志记录 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_info`](api-07-log-file.md#fn-iec_lcb_info) | 装置侧读第 index 个 LCB 当前各属性 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_set_trgops`](api-07-log-file.md#fn-iec_lcb_set_trgops) | 装置侧写日志触发条件；正在记日志时失败 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_set_intgpd`](api-07-log-file.md#fn-iec_lcb_set_intgpd) | 装置侧写日志完整性周期；正在记日志时失败 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_set_buftm`](api-07-log-file.md#fn-iec_lcb_set_buftm) | 装置侧写日志缓冲等待时间；正在记日志时失败 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_set_datset`](api-07-log-file.md#fn-iec_lcb_set_datset) | 装置侧改日志数据集；正在记日志时失败 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_set_logref`](api-07-log-file.md#fn-iec_lcb_set_logref) | 装置侧写日志引用；正在记日志时失败 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_lcb_set_optflds`](api-07-log-file.md#fn-iec_lcb_set_optflds) | 装置侧写日志可选字段；正在记日志时失败 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_log_write`](api-07-log-file.md#fn-iec_log_write) | 向指定进程内日志追加一条文本 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_log_count`](api-07-log-file.md#fn-iec_log_count) | 读指定进程内日志当前条数 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_log_status`](api-07-log-file.md#fn-iec_log_status) | 装置侧 Journal 状态 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_log_read`](api-07-log-file.md#fn-iec_log_read) | 装置侧读全部日志注解 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_log_vars`](api-07-log-file.md#fn-iec_log_vars) | 装置侧读日志条目的 Journal 变量 MMS Data | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_log_after`](api-07-log-file.md#fn-iec_log_after) | 装置侧 QueryLogAfter | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_log_by_time`](api-07-log-file.md#fn-iec_log_by_time) | 装置侧 QueryLogByTime | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_log_clear`](api-07-log-file.md#fn-iec_log_clear) | 装置侧 initializeJournal | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_log_names`](api-07-log-file.md#fn-iec_log_names) | 进程内日志名，每行一个 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_file_add`](api-07-log-file.md#fn-iec_file_add) | 向模型加入一份进程内文件副本 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_file_get`](api-07-log-file.md#fn-iec_file_get) | 按文件名取出进程内文件内容和长度 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_file_delete`](api-07-log-file.md#fn-iec_file_delete) | 删除模型里的进程内文件 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_file_rename`](api-07-log-file.md#fn-iec_file_rename) | 给进程内文件改名（from 旧名，to 新名） | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_file_count`](api-07-log-file.md#fn-iec_file_count) | 进程内文件个数 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_file_name`](api-07-log-file.md#fn-iec_file_name) | 第 index 个进程内文件名 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_file_dir`](api-07-log-file.md#fn-iec_file_dir) | 进程内文件目录，每行一个文件名 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_file_attr`](api-07-log-file.md#fn-iec_file_attr) | 读文件长度和 lastModified | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_file_obtain`](api-07-log-file.md#fn-iec_file_obtain) | 装置侧 ObtainFile；源必须已在本进程 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_model_set_file_chunk`](api-07-log-file.md#fn-iec_model_set_file_chunk) | 设置 FileRead 一块上限；0 恢复 4096 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_model_file_chunk`](api-07-log-file.md#fn-iec_model_file_chunk) | 当前 FileRead 块长 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_model_set_obtain_queue`](api-07-log-file.md#fn-iec_model_set_obtain_queue) | ObtainFile 忙时是否排队 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_model_obtain_queue`](api-07-log-file.md#fn-iec_model_obtain_queue) | ObtainFile 排队是否打开 | [进程内日志与文件](api-07-log-file.md#api-7) |
| [`iec_runtime_tick`](api-08-server.md#fn-iec_runtime_tick) | 推进控制超时、报告周期和 GOOSE 重传 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_create`](api-08-server.md#fn-iec_server_create) | 按模型创建 MMS 服务端，失败返回空 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_destroy`](api-08-server.md#fn-iec_server_destroy) | 关闭监听并释放服务端 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_listen`](api-08-server.md#fn-iec_server_listen) | 绑定 IP/端口开始监听；port 为 0 由系统分配 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_port`](api-08-server.md#fn-iec_server_port) | 读实际监听端口 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_set_keepalive`](api-08-server.md#fn-iec_server_set_keepalive) | 设置服务端 TCP 保活；idle_s 为 0 关闭 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_set_tls`](api-08-server.md#fn-iec_server_set_tls) | 服务端在报文传输前先做加密握手 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_set_tls_ca`](api-08-server.md#fn-iec_server_set_tls_ca) | 双向 TLS：握手时要客户端证书 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_set_password`](api-08-server.md#fn-iec_server_set_password) | 设置服务端 ACSE 口令；空串表示不要求认证 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_set_acse_cert`](api-08-server.md#fn-iec_server_set_acse_cert) | IEC 62351-4：服务端 ACSE 证书 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_poll`](api-08-server.md#fn-iec_server_poll) | 在调用线程处理一次套接字事件；timeout_ms 为 0 只扫一遍 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_set_nonblock`](api-08-server.md#fn-iec_server_set_nonblock) | 服务端套接字非阻塞收包；缺省关闭 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_nonblock`](api-08-server.md#fn-iec_server_nonblock) | 服务端是否按非阻塞收包 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_abort`](api-08-server.md#fn-iec_server_abort) | 服务端主动 Abort 已关联连接 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_request_stop`](api-08-server.md#fn-iec_server_request_stop) | 请求停止 poll 循环 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_server_running`](api-08-server.md#fn-iec_server_running) | 服务端是否仍在运行 | [运行时与服务端](api-08-server.md#api-8) |
| [`iec_client_create`](api-09-client-connect.md#fn-iec_client_create) | 创建 MMS 客户端，失败返回空 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_destroy`](api-09-client-connect.md#fn-iec_client_destroy) | 关闭连接并释放客户端 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_connect`](api-09-client-connect.md#fn-iec_client_connect) | 完成 TCP、COTP 和 MMS 关联 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_connect_tls`](api-09-client-connect.md#fn-iec_client_connect_tls) | 先做加密握手再完成关联 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_set_tls`](api-09-client-connect.md#fn-iec_client_set_tls) | 设置客户端证书，随后 connect_tls 送给对端 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_set_keepalive`](api-09-client-connect.md#fn-iec_client_set_keepalive) | 设置客户端 TCP 保活，与服务端同一套参数 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_set_password`](api-09-client-connect.md#fn-iec_client_set_password) | 把认证口令写入关联请求 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_set_acse_cert`](api-09-client-connect.md#fn-iec_client_set_acse_cert) | IEC 62351-4：客户端 ACSE 证书 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_max_pdu`](api-09-client-connect.md#fn-iec_client_max_pdu) | 关联协商的 MMS PDU 上限 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_outstanding`](api-09-client-connect.md#fn-iec_client_outstanding) | 关联协商的未完成确认请求上限 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_read_n`](api-09-client-connect.md#fn-iec_client_read_n) | 一次读多个 MMS 变量，各成员 Data 依次排在 dst；任一条失败则整次失败 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_write_n`](api-09-client-connect.md#fn-iec_client_write_n) | 一次写多个 MMS 变量 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_read_alt`](api-09-client-connect.md#fn-iec_client_read_alt) | 用 AlternateAccess 读数组元素或结构成员 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_write_alt`](api-09-client-connect.md#fn-iec_client_write_alt) | 用 AlternateAccess 写数组元素或结构成员 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_read_report`](api-09-client-connect.md#fn-iec_client_read_report) | 读一条服务端主动送来的信息报告 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_close`](api-09-client-connect.md#fn-iec_client_close) | 关闭连接，不释放客户端对象 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_cancel`](api-09-client-connect.md#fn-iec_client_cancel) | 取消最近一次尚未完成的确认请求，连接仍可用 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_abort`](api-09-client-connect.md#fn-iec_client_abort) | 强制中止关联，成功后不再发请求 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_release`](api-09-client-connect.md#fn-iec_client_release) | 正常结束关联，成功后不再发请求 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_last_error`](api-09-client-connect.md#fn-iec_client_last_error) | 最近一次客户端错误文本；没有错误时是空串 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_set_nonblock`](api-09-client-connect.md#fn-iec_client_set_nonblock) | 客户端套接字非阻塞收包；缺省关闭 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_nonblock`](api-09-client-connect.md#fn-iec_client_nonblock) | 客户端是否按非阻塞收包 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_poll`](api-09-client-connect.md#fn-iec_client_poll) | 非阻塞时扫一次套接字 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_read_bool`](api-10-client-rw.md#fn-iec_client_read_bool) | 读 MMS 布尔叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_bool`](api-10-client-rw.md#fn-iec_client_write_bool) | 写 MMS 布尔叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_float`](api-10-client-rw.md#fn-iec_client_read_float) | 读 MMS 浮点叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_float`](api-10-client-rw.md#fn-iec_client_write_float) | 写 MMS 浮点叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_double`](api-10-client-rw.md#fn-iec_client_read_double) | 读 MMS FLOAT64 叶子；32 位浮点会提升成 double | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_double`](api-10-client-rw.md#fn-iec_client_write_double) | 写 MMS FLOAT64 叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_uint`](api-10-client-rw.md#fn-iec_client_read_uint) | 读 MMS 无符号整数叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_uint`](api-10-client-rw.md#fn-iec_client_write_uint) | 写 MMS 无符号整数叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_uint64`](api-10-client-rw.md#fn-iec_client_read_uint64) | 读 INT64U；较短 Unsigned 会提升成 uint64 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_uint64`](api-10-client-rw.md#fn-iec_client_write_uint64) | 写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_uint128`](api-10-client-rw.md#fn-iec_client_read_uint128) | 读 INT128U；较短 Unsigned 会零扩展成 16 字节 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_uint128`](api-10-client-rw.md#fn-iec_client_write_uint128) | 写 INT128U；超过目标叶子宽度会被拒绝 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_int`](api-10-client-rw.md#fn-iec_client_read_int) | 读 MMS 有符号整数叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_int`](api-10-client-rw.md#fn-iec_client_write_int) | 写 MMS 有符号整数叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_int64`](api-10-client-rw.md#fn-iec_client_read_int64) | 读 INT64；较短 INTEGER 会提升成 int64 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_int64`](api-10-client-rw.md#fn-iec_client_write_int64) | 写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_int128`](api-10-client-rw.md#fn-iec_client_read_int128) | 读 INT128；较短 INTEGER 会符号扩展成 16 字节 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_int128`](api-10-client-rw.md#fn-iec_client_write_int128) | 写 INT128；超过目标叶子宽度会被拒绝 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_control`](api-10-client-rw.md#fn-iec_client_write_control) | 写控制结构（控制值、来源、序号、时标、试验、检查） | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_select`](api-10-client-rw.md#fn-iec_client_select) | 普通选择：读选择对象引用；空引用表示选不上 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_select_with_value`](api-10-client-rw.md#fn-iec_client_select_with_value) | 带值选择：把控制值写进选择结构 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_operate`](api-10-client-rw.md#fn-iec_client_operate) | 执行控制：写操作结构并改过程状态 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_control_cancel`](api-10-client-rw.md#fn-iec_client_control_cancel) | 取消控制：解除当前选择 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_control_tm`](api-10-client-rw.md#fn-iec_client_write_control_tm) | 定时控制：写带执行时刻的控制结构，到点才改状态 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_time_operate`](api-10-client-rw.md#fn-iec_client_time_operate) | 定时执行：改成操作结构再写执行时刻，到点才改状态 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_control_note`](api-10-client-rw.md#fn-iec_client_control_note) | 取出最近一次控制捎带的失败原因或成功结束通知 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_parse_control_note`](api-10-client-rw.md#fn-iec_parse_control_note) | 解开控制信息报告：失败原因或成功结束通知 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_parse_control_note`](api-10-client-rw.md#fn-iec_client_parse_control_note) | 解开本客户端最近一次控制信息报告 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_bitstr`](api-10-client-rw.md#fn-iec_client_read_bitstr) | 读 MMS 位串叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_bitstr`](api-10-client-rw.md#fn-iec_client_write_bitstr) | 写 MMS 位串叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_bitstr_bytes`](api-10-client-rw.md#fn-iec_client_read_bitstr_bytes) | 读任意长度 MMS 位串到字节缓冲 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_bitstr_bytes`](api-10-client-rw.md#fn-iec_client_write_bitstr_bytes) | 写任意长度 MMS 位串 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_vis`](api-10-client-rw.md#fn-iec_client_read_vis) | 读 MMS 可见字符串叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_vis`](api-10-client-rw.md#fn-iec_client_write_vis) | 写 MMS 可见字符串叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_set_vis_cap`](api-10-client-rw.md#fn-iec_client_set_vis_cap) | 记下可见字符串上限，写前按这个上限预检 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_vis_cap`](api-10-client-rw.md#fn-iec_client_vis_cap) | 已记下的可见字符串上限 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_utf8`](api-10-client-rw.md#fn-iec_client_read_utf8) | 读 Unicode255；VisibleString 会按 UTF-8 文本收下 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_utf8`](api-10-client-rw.md#fn-iec_client_write_utf8) | 写 Unicode255，按 MMSString（0x90）编码 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_octets`](api-10-client-rw.md#fn-iec_client_write_octets) | 写八位组叶子，常用于报告条目标识 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_octets`](api-10-client-rw.md#fn-iec_client_read_octets) | 读 MMS 八位组叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_read_utc`](api-10-client-rw.md#fn-iec_client_read_utc) | 读 MMS 8 字节 UTC 叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_write_utc`](api-10-client-rw.md#fn-iec_client_write_utc) | 写 MMS 8 字节 UTC 叶子 | [客户端·叶子读写与控制](api-10-client-rw.md#api-10) |
| [`iec_client_name_count`](api-11-client-dir.md#fn-iec_client_name_count) | 该域名下命名变量个数 | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_names`](api-11-client-dir.md#fn-iec_client_names) | 列出该域名下命名变量、控制块名及当前版本属性 | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_names_of`](api-11-client-dir.md#fn-iec_client_names_of) | 按对象类列出名字 | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_directory`](api-11-client-dir.md#fn-iec_client_directory) | 列出服务器目录（逻辑设备或文件等，kind 见目录类别） | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_server_dir`](api-11-client-dir.md#fn-iec_client_server_dir) | 列出服务器里的逻辑设备名 | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_identify`](api-11-client-dir.md#fn-iec_client_identify) | 读对端自我介绍：厂商、型号、修订 | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_status`](api-11-client-dir.md#fn-iec_client_status) | 读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行 | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_data_def`](api-11-client-dir.md#fn-iec_client_data_def) | 读数据定义：种类写成 bool、int、struct 等 | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_ln_dir`](api-11-client-dir.md#fn-iec_client_ln_dir) | 列出该逻辑设备下的逻辑节点名；缓冲不够失败不截断 | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_ln_objects`](api-11-client-dir.md#fn-iec_client_ln_objects) | 按对象类列出该逻辑节点下的名字（报告、数据集等） | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_data_dir`](api-11-client-dir.md#fn-iec_client_data_dir) | 列出数据对象下的数据属性名 | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_all_cb`](api-11-client-dir.md#fn-iec_client_all_cb) | 列出该逻辑节点下各类控制块名字 | [客户端·目录](api-11-client-dir.md#api-11) |
| [`iec_client_dataset_names`](api-12-client-dataset.md#fn-iec_client_dataset_names) | 列出该域名下的数据集名 | [客户端·数据集](api-12-client-dataset.md#api-12) |
| [`iec_client_read_dataset`](api-12-client-dataset.md#fn-iec_client_read_dataset) | 读数据集各成员当前值 | [客户端·数据集](api-12-client-dataset.md#api-12) |
| [`iec_client_dataset_dir`](api-12-client-dataset.md#fn-iec_client_dataset_dir) | 列出数据集成员名 | [客户端·数据集](api-12-client-dataset.md#api-12) |
| [`iec_client_create_dataset`](api-12-client-dataset.md#fn-iec_client_create_dataset) | 创建数据集 | [客户端·数据集](api-12-client-dataset.md#api-12) |
| [`iec_client_write_dataset`](api-12-client-dataset.md#fn-iec_client_write_dataset) | 写数据集各成员当前值 | [客户端·数据集](api-12-client-dataset.md#api-12) |
| [`iec_client_delete_dataset`](api-12-client-dataset.md#fn-iec_client_delete_dataset) | 删除数据集 | [客户端·数据集](api-12-client-dataset.md#api-12) |
| [`iec_client_file_open`](api-13-client-file.md#fn-iec_client_file_open) | 打开远端文件，写出句柄和长度 | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_file_read`](api-13-client-file.md#fn-iec_client_file_read) | 按句柄读一块远端文件内容 | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_file_close`](api-13-client-file.md#fn-iec_client_file_close) | 关闭远端文件句柄 | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_file_delete`](api-13-client-file.md#fn-iec_client_file_delete) | 删除远端文件 | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_file_rename`](api-13-client-file.md#fn-iec_client_file_rename) | 远端文件改名 | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_file_dir`](api-13-client-file.md#fn-iec_client_file_dir) | 列出远端文件名 | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_file_attr`](api-13-client-file.md#fn-iec_client_file_attr) | 读远端文件长度和最近修改时间 | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_file_obtain`](api-13-client-file.md#fn-iec_client_file_obtain) | 把源文件拉到服务端目标名（对端来取或进程内复制） | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_file_add`](api-13-client-file.md#fn-iec_client_file_add) | 在客户端侧准备文件，供对端来拉 | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_set_file_chunk`](api-13-client-file.md#fn-iec_client_set_file_chunk) | 设置客户端作为文件服务时的 FileRead 块长 | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_file_chunk`](api-13-client-file.md#fn-iec_client_file_chunk) | 读客户端作为文件服务时的 FileRead 块长 | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_file_get`](api-15-client-log.md#fn-iec_client_file_get) | GetFile：连续打开、读取、关闭，把内容写入缓冲 | [客户端·文件](api-13-client-file.md#api-13) |
| [`iec_client_get_rcb`](api-14-client-cb.md#fn-iec_client_get_rcb) | 读出缓冲或非缓冲报告控制块当前各属性；任一项失败则整次失败 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_get_gocb`](api-14-client-cb.md#fn-iec_client_get_gocb) | 读出 GOOSE 控制块当前各属性 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_get_svcb`](api-14-client-cb.md#fn-iec_client_get_svcb) | 读出组播或单播采样值控制块当前各属性 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_get_sgcb`](api-14-client-cb.md#fn-iec_client_get_sgcb) | 读出定值组控制块当前各属性 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_sg_select_active`](api-14-client-cb.md#fn-iec_client_sg_select_active) | 切换当前生效的定值组，组号从 1 起 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_sg_select_edit`](api-14-client-cb.md#fn-iec_client_sg_select_edit) | 选定要编辑的定值组，组号从 1 起 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_sg_confirm`](api-14-client-cb.md#fn-iec_client_sg_confirm) | 确认编辑组，新定值要等切换到激活组后才读到 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_get_lcb`](api-14-client-cb.md#fn-iec_client_get_lcb) | 读出日志控制块当前各属性 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_cb_enable`](api-14-client-cb.md#fn-iec_client_cb_enable) | 打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_cb_enabled`](api-14-client-cb.md#fn-iec_client_cb_enabled) | 读控制块当前是否已打开（0 关，1 开） | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_report_gi`](api-14-client-cb.md#fn-iec_client_report_gi) | 对该报告发总召唤，立刻上送当前数据集 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_report_purge`](api-14-client-cb.md#fn-iec_client_report_purge) | 清空缓冲报告里已缓存的条目；非缓冲报告没有这项。RptEna 为真时失败 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_report_sync`](api-14-client-cb.md#fn-iec_client_report_sync) | 按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告；非缓冲报告没有这项。RptEna 为真时失败 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_report_optflds`](api-14-client-cb.md#fn-iec_client_report_optflds) | 设置报告可选字段（是否带序号、时标、数据集名等，10 位）；报告已打开时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_report_trgops`](api-14-client-cb.md#fn-iec_client_report_trgops) | 设置报告触发条件（数据变化、品质变化、总召唤等，6 位）；报告已打开时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_report_buftm`](api-14-client-cb.md#fn-iec_client_report_buftm) | 设置报告缓冲等待时间（毫秒，到期再发）；报告已打开时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_report_intgpd`](api-14-client-cb.md#fn-iec_client_report_intgpd) | 设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）；报告已打开时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_report_rptid`](api-14-client-cb.md#fn-iec_client_report_rptid) | 设置报告标识字符串；报告已打开时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_report_datset`](api-14-client-cb.md#fn-iec_client_report_datset) | 设置报告关联的数据集；报告已打开时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_gocb_mintime`](api-14-client-cb.md#fn-iec_client_gocb_mintime) | 设置 GOOSE 事件后最短重传间隔（毫秒）；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_gocb_maxtime`](api-14-client-cb.md#fn-iec_client_gocb_maxtime) | 设置 GOOSE 稳定后心跳重传间隔（毫秒）；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_gocb_goid`](api-14-client-cb.md#fn-iec_client_gocb_goid) | 设置 GOOSE 应用标识；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_gocb_datset`](api-14-client-cb.md#fn-iec_client_gocb_datset) | 设置 GOOSE 关联的数据集；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_gocb_fixed`](api-14-client-cb.md#fn-iec_client_gocb_fixed) | 设置 GOOSE 报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_smprate`](api-14-client-cb.md#fn-iec_client_svcb_smprate) | 设置采样率；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_svid`](api-14-client-cb.md#fn-iec_client_svcb_svid) | 设置组播/单播采样标识；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_smpmod`](api-14-client-cb.md#fn-iec_client_svcb_smpmod) | 设置采样模式（按周波、按秒等）；第 1 版没有这项；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_smpsynch`](api-14-client-cb.md#fn-iec_client_svcb_smpsynch) | 设置采样同步标识：0 未同步，1 本地，2 全局；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_noasdu`](api-14-client-cb.md#fn-iec_client_svcb_noasdu) | 设置一帧以太网里装几个采样块（1～255）；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_optflds`](api-14-client-cb.md#fn-iec_client_svcb_optflds) | 设置采样值可选字段（时标、采样率等，8 位）；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_fixed`](api-14-client-cb.md#fn-iec_client_svcb_fixed) | 设置采样值报文里整数是否定长编码；第 2.1 版起才有；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_datset`](api-14-client-cb.md#fn-iec_client_svcb_datset) | 设置采样值关联的数据集；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_trgops`](api-14-client-cb.md#fn-iec_client_lcb_trgops) | 设置日志触发条件（数据变化等，6 位）；正在记日志时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_intgpd`](api-14-client-cb.md#fn-iec_client_lcb_intgpd) | 设置日志完整性周期（毫秒；0 表示不按周期记）；正在记日志时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_buftm`](api-14-client-cb.md#fn-iec_client_lcb_buftm) | 设置日志缓冲等待时间（毫秒）；正在记日志时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_datset`](api-14-client-cb.md#fn-iec_client_lcb_datset) | 设置日志关联的数据集；正在记日志时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_logref`](api-14-client-cb.md#fn-iec_client_lcb_logref) | 设置日志引用（记到哪本日志）；空串失败；正在记日志时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_optflds`](api-14-client-cb.md#fn-iec_client_lcb_optflds) | 设置日志条目要带哪些可选字段（序号、时标等，8 位）；正在记日志时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_cb_reserve`](api-14-client-cb.md#fn-iec_client_cb_reserve) | 预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_cb_reserved`](api-14-client-cb.md#fn-iec_client_cb_reserved) | 读预留状态：非缓冲报告/单播采样值是 0 或 1；缓冲报告/定值组是剩余秒，独占为 -1 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_read_phyaddr`](api-14-client-cb.md#fn-iec_client_read_phyaddr) | 读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识） | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_write_phyaddr`](api-14-client-cb.md#fn-iec_client_write_phyaddr) | 写 GOOSE/采样值目的地址；PRIORITY 0–7、VLAN-ID 0–4095；正在发布时不能改 | [客户端·控制块](api-14-client-cb.md#api-14) |
| [`iec_client_log_read`](api-15-client-log.md#fn-iec_client_log_read) | 读指定日志的全部条目到 buf | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_log_vars`](api-15-client-log.md#fn-iec_client_log_vars) | 读日志条目的 Journal 变量 MMS Data | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_log_after`](api-15-client-log.md#fn-iec_client_log_after) | 只读指定条目标识之后的日志条目 | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_log_by_time`](api-15-client-log.md#fn-iec_client_log_by_time) | 按起止时间读日志条目 | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_log_clear`](api-15-client-log.md#fn-iec_client_log_clear) | 清空指定日志 | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_log_status`](api-15-client-log.md#fn-iec_client_log_status) | 读当前日志条数 | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_log_names`](api-15-client-log.md#fn-iec_client_log_names) | 列出服务器里的日志名 | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_read_all`](api-15-client-log.md#fn-iec_client_read_all) | 读该逻辑节点下各数据对象当前值（不含控制块） | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_ds_ref`](api-15-client-log.md#fn-iec_client_ds_ref) | 读控制块所挂数据集的第 index 个成员名；缓冲不够失败不截断 | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_ds_element`](api-15-client-log.md#fn-iec_client_ds_element) | 查某成员在数据集里的序号，从 0 起 | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_goose_ref`](api-15-client-log.md#fn-iec_client_goose_ref) | 读 GOOSE 所挂数据集的第 index 个成员名 | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_goose_element`](api-15-client-log.md#fn-iec_client_goose_element) | 查某成员在 GOOSE 数据集里的序号 | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_sv_ref`](api-15-client-log.md#fn-iec_client_sv_ref) | 读采样值所挂数据集的第 index 个成员名 | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_sv_element`](api-15-client-log.md#fn-iec_client_sv_element) | 查某成员在采样值数据集里的序号 | [客户端·日志与引用](api-15-client-log.md#api-15) |
| [`iec_client_all_cb_values`](api-15-client-log.md#fn-iec_client_all_cb_values) | GetAllCBValues：按控制块读出当前 MMS Data（RptEna/GoEna/SvEna 等），依次排在 dst。 | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_cancel_invoke`](api-15-client-log.md#fn-iec_client_cancel_invoke) | 取消指定 invoke 的未完成确认请求。已完成或不存在则失败。 | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_data_def_text`](api-15-client-log.md#fn-iec_client_data_def_text) | GetDataDefinition 嵌套文本，如 struct{stVal:bool,q:bitstr} 或 array[4]:float。 | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_edition`](api-15-client-log.md#fn-iec_client_edition) | 读当前客户端会话的通讯档数值 | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_edition_name`](api-15-client-log.md#fn-iec_client_edition_name) | 读当前客户端会话的通讯档短名 | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_last_invoke`](api-15-client-log.md#fn-iec_client_last_invoke) | 最近一次已发出确认请求的 invokeID。尚未发过确认请求时为 0。 | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_set_nonblock`](api-09-client-connect.md#fn-iec_client_set_nonblock) | 客户端套接字非阻塞收包；缺省关闭 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_nonblock`](api-09-client-connect.md#fn-iec_client_nonblock) | 客户端是否按非阻塞收包 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_poll`](api-09-client-connect.md#fn-iec_client_poll) | 非阻塞时扫一次套接字 | [客户端·连接](api-09-client-connect.md#api-9) |
| [`iec_client_parse_report`](api-15-client-log.md#fn-iec_client_parse_report) | 读一条已收到的报告，并按可选字段拆开。out/data 均可空。 | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_post_read`](api-15-client-log.md#fn-iec_client_post_read) | 发出读请求但不收响应，占用一条 outstanding。 | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_post_write`](api-15-client-log.md#fn-iec_client_post_write) | 发出写请求但不收响应，占用一条 outstanding。 | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_set_edition`](api-15-client-log.md#fn-iec_client_set_edition) | 对端装置的 61850 版本档。缺省最新档 Ed2.2（IEC_EDITION_LATEST）。 整套 8-1/9-2 不向下兼容，Ed1 装置须 set_ed | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_set_osi`](api-15-client-log.md#fn-iec_client_set_osi) | 8-1 OSI 选择子。tsel/ssel/psel 为十六进制如 0001；ap_title 如 1,3,9999,23；ae_qual 小于 0 表示不发。 | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_wait_mms`](api-15-client-log.md#fn-iec_client_wait_mms) | 收取一条 MMS PDU（配合 post_read / post_write）。 | [客户端](api-15-client-log.md#api-15) |
| [`iec_client_write_control_cmd`](api-15-client-log.md#fn-iec_client_write_control_cmd) | 按 IecCtlCmd 写 Oper/SBOw/Cancel：ctlVal 可以是布尔、双点、整数、浮点；带 origin。orCat 只能 0 到 8，orIdent 最长 64，Check 只能两位，双点 ctlVal 只能 0 到 3。 | [客户端](api-15-client-log.md#api-15) |
| [`iec_control_select_value`](api-15-client-log.md#fn-iec_control_select_value) | SelectWithValue：先选择再记下 ctlVal、ctlNum 和 Test | [控制与定值组](api-04-control-sg.md#api-4) |
| [`iec_edition_allows`](api-15-client-log.md#fn-iec_edition_allows) | edition 为 0（兼容）或大于等于 need 时返回非 0。need 用 IEC_EDITION_2 / 2_1 等。 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_feat_name`](api-15-client-log.md#fn-iec_edition_feat_name) | 功能短名，如 ResvTms。未知返回空串。 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_features`](api-15-client-log.md#fn-iec_edition_features) | 该版本已实现能力清单，逗号分隔。静态串，不要释放。 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_from_scl`](api-15-client-log.md#fn-iec_edition_from_scl) | 由 SCL 根元素 version/revision/release 推断（Header 文档版本不要传这里）。 version/revision/releas | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_has`](api-15-client-log.md#fn-iec_edition_has) | 该版本是否具备 feat（IEC_FEAT_*）。compat(0) 视为具备已实现的全部能力。 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_edition_ns`](api-15-client-log.md#fn-iec_edition_ns) | SCL 命名空间标签，如 IEC 61850-6:2007B4。未知返回空串。不要释放。 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_eth_92hdr`](api-15-client-log.md#fn-iec_eth_92hdr) | 读 9-2 头的 APPID 和 reserved1 仿真位。源 MAC 组播、长度不对则失败。无签名时 Reserved1/Reserved2 按原规则；带 62351-6 扩展时核 CRC。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_eth_apdu`](api-15-client-log.md#fn-iec_eth_apdu) | 组以太网帧：目的/源 MAC、可选 VLAN、EtherType、9-2 头（APPID、长度、reserved1 仿真位）。 装不下返回 0。frame 输出 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_eth_apdu_body`](api-15-client-log.md#fn-iec_eth_apdu_body) | 跳过以太网头和 8 字节 9-2 头，得到 APDU。etype 为 IEC_ETH_GOOSE 或 IEC_ETH_SV。长度和 reserved 不对则失败。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_eth_apdu_qinq`](api-15-client-log.md#fn-iec_eth_apdu_qinq) | 同上，vlan_outer 非 0 时先打外层 802.1Q 再打内层（QinQ）。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_eth_find`](api-15-client-log.md#fn-iec_eth_find) | 跳过 MAC 和一层或两层 802.1Q（QinQ），核对以太网类型。*off 指向 9-2 头的 APPID。 对不上类型返回 -1。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_eth_macs`](api-15-client-log.md#fn-iec_eth_macs) | 取出目的/源 MAC（帧前 12 字节）。dst/src 可空。帧短于 12 字节返回 -1。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_eth_tci`](api-15-client-log.md#fn-iec_eth_tci) | 解析最多两层 802.1Q 的完整 TCI（PCP 3 位 + DEI 1 位 + VID 12 位）。 没有该层则对应输出为 0。返回标签个数 0～2，失败  | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_eth_vlans`](api-15-client-log.md#fn-iec_eth_vlans) | 解析一层或两层 802.1Q。返回标签个数 0～2，失败 -1。 outer 第一层 VLAN-ID（QinQ 外层）；inner 第二层，只有一层时 inne | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_fixed`](api-15-client-log.md#fn-iec_goose_fixed) | 当前是否按定长编码。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_qinq`](api-15-client-log.md#fn-iec_goose_set_qinq) | 开关该 GOOSE 控制块的 QinQ 双层 VLAN | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_goose_qinq`](api-15-client-log.md#fn-iec_goose_qinq) | 读 GOOSE QinQ 外层 VLAN-ID。只打一层时为 0。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_qinq`](api-15-client-log.md#fn-iec_sv_qinq) | 读采样值 QinQ 外层 VLAN-ID。只打一层时为 0。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_log_level`](api-15-client-log.md#fn-iec_log_level) | 读当前日志级别 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_log_level_name`](api-15-client-log.md#fn-iec_log_level_name) | 把日志级别数值译成短名 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_model_ap_name`](api-15-client-log.md#fn-iec_model_ap_name) | 读 SCL AccessPoint 名 | [模型](api-02-model.md#api-2) |
| [`iec_model_edition`](api-15-client-log.md#fn-iec_model_edition) | 读当前模型通讯档数值 | [模型](api-02-model.md#api-2) |
| [`iec_model_edition_name`](api-15-client-log.md#fn-iec_model_edition_name) | 短名 Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat。不要释放。 | [模型](api-02-model.md#api-2) |
| [`iec_model_ied_name`](api-15-client-log.md#fn-iec_model_ied_name) | SCL 的 IED 名、AccessPoint 名。没装模型时为空串。 | [模型](api-02-model.md#api-2) |
| [`iec_model_ip`](api-15-client-log.md#fn-iec_model_ip) | 读 ConnectedAP 的 IPv4。没写过则空串。缓冲不够失败，不截断。 | [模型](api-02-model.md#api-2) |
| [`iec_model_ip_subnet`](api-15-client-log.md#fn-iec_model_ip_subnet) | 读 ConnectedAP 的 IP-SUBNET。 | [模型](api-02-model.md#api-2) |
| [`iec_model_ip_gateway`](api-15-client-log.md#fn-iec_model_ip_gateway) | 读 ConnectedAP 的 IP-GATEWAY。 | [模型](api-02-model.md#api-2) |
| [`iec_model_ipv6`](api-15-client-log.md#fn-iec_model_ipv6) | 读 ConnectedAP 的 IPv6。没写过则空串。 | [模型](api-02-model.md#api-2) |
| [`iec_model_ipv6_subnet`](api-15-client-log.md#fn-iec_model_ipv6_subnet) | 读 ConnectedAP 的 IPv6-SUBNET。 | [模型](api-02-model.md#api-2) |
| [`iec_model_ipv6_gateway`](api-15-client-log.md#fn-iec_model_ipv6_gateway) | 读 ConnectedAP 的 IPv6-GATEWAY。 | [模型](api-02-model.md#api-2) |
| [`iec_model_mms_port`](api-15-client-log.md#fn-iec_model_mms_port) | 读 MMS-Port 或 IP-TCP-PORT。没写过返回 102。 | [模型](api-02-model.md#api-2) |
| [`iec_model_server_timeout`](api-15-client-log.md#fn-iec_model_server_timeout) | 读 Server timeout 秒。没装 Server 时为 0 | [模型](api-02-model.md#api-2) |
| [`iec_model_auth`](api-15-client-log.md#fn-iec_model_auth) | 读 Server Authentication 位，见 IEC_AUTH_*。 | [模型](api-02-model.md#api-2) |
| [`iec_model_services`](api-15-client-log.md#fn-iec_model_services) | 读 SCL Services 能力位，见 IEC_SVC_*。没写 Services 时为 IEC_SVC_ALL。 | [模型](api-02-model.md#api-2) |
| [`iec_model_set_to_ro`](api-15-client-log.md#fn-iec_model_set_to_ro) | 读 ValueHandling setToRO | [模型](api-02-model.md#api-2) |
| [`iec_model_assoc_max`](api-15-client-log.md#fn-iec_model_assoc_max) | 读 DynAssociation max。没写时为 0xffffffff | [模型](api-02-model.md#api-2) |
| [`iec_model_physconn`](api-15-client-log.md#fn-iec_model_physconn) | 读 ConnectedAP 第一条 PhysConn 的 type/Plug/Cable/Port。 | [模型](api-02-model.md#api-2) |
| [`iec_model_ld_mod`](api-15-client-log.md#fn-iec_model_ld_mod) | 逻辑设备 LLN0.Mod.stVal。缺省与 Beh 相同规则，找不到返回 1。 | [模型](api-02-model.md#api-2) |
| [`iec_model_scl_edition`](api-15-client-log.md#fn-iec_model_scl_edition) | 生效的通讯版本，见 IEC_EDITION_*（1=Ed1，2=Ed2，21=Ed2.1，22=Ed2.2=最新）。 装 SCL 时由根元素 version/r | [模型](api-02-model.md#api-2) |
| [`iec_model_scl_ns_release`](api-15-client-log.md#fn-iec_model_scl_ns_release) | 读 SCL 根元素 release | [模型](api-02-model.md#api-2) |
| [`iec_model_scl_ns_revision`](api-15-client-log.md#fn-iec_model_scl_ns_revision) | 读 SCL 根元素 revision | [模型](api-02-model.md#api-2) |
| [`iec_model_scl_ns_version`](api-15-client-log.md#fn-iec_model_scl_ns_version) | SCL 根上的 schema：如 2007 / B / 4。与 Header 文档版本不是一回事。可空串。 | [模型](api-02-model.md#api-2) |
| [`iec_model_scl_release`](api-15-client-log.md#fn-iec_model_scl_release) | 读 Header release | [模型](api-02-model.md#api-2) |
| [`iec_model_scl_revision`](api-15-client-log.md#fn-iec_model_scl_revision) | 读 Header revision | [模型](api-02-model.md#api-2) |
| [`iec_model_scl_version`](api-15-client-log.md#fn-iec_model_scl_version) | Header 文档标识（工程文件版本），不是 SCL schema。可空串。 | [模型](api-02-model.md#api-2) |
| [`iec_model_header_id`](api-15-client-log.md#fn-iec_model_header_id) | 读 Header@id。没装 SCL 时为空串。 | [模型](api-02-model.md#api-2) |
| [`iec_model_set_edition`](api-15-client-log.md#fn-iec_model_set_edition) | 按 IEC_EDITION_* 或短名覆盖通讯行为。装模型后仍可改。 | [模型](api-02-model.md#api-2) |
| [`iec_model_sim_active`](api-15-client-log.md#fn-iec_model_sim_active) | Ed2 仿真是否真正生效（版本允许且已打开）。Ed1 恒为 0。 | [模型](api-02-model.md#api-2) |
| [`iec_node_get_double`](api-15-client-log.md#fn-iec_node_get_double) | 读 FLOAT64 叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_int64`](api-15-client-log.md#fn-iec_node_get_int64) | 读 64 位有符号整数叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_octet`](api-15-client-log.md#fn-iec_node_get_octet) | 读八位组叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_uint`](api-15-client-log.md#fn-iec_node_get_uint) | 读无符号整数叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_uint64`](api-15-client-log.md#fn-iec_node_get_uint64) | 读 64 位无符号整数叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_get_utc`](api-15-client-log.md#fn-iec_node_get_utc) | 读 UTC 或 BinaryTime 叶子 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_double`](api-15-client-log.md#fn-iec_node_set_double) | FLOAT64。非 64 位叶子时按 float 存。 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_int64`](api-15-client-log.md#fn-iec_node_set_int64) | INT64。非 64 位叶子时，值必须落在 int32 范围内。 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_octet`](api-15-client-log.md#fn-iec_node_set_octet) | 八位组叶子（OctetN、orIdent、Owner）。n 是写入字节数；读时 out_n 可空。 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_uint`](api-15-client-log.md#fn-iec_node_set_uint) | 无符号整数。定值写进当前激活组。 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_uint64`](api-15-client-log.md#fn-iec_node_set_uint64) | INT64U。非 64 位叶子时，值必须落在 uint32 范围内。 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_set_utc`](api-15-client-log.md#fn-iec_node_set_utc) | UTC 时间叶子（Timestamp / EntryTime）。内部 8 字节布局同 iec_time_from_unix；EntryTime 上 MMS 用  | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_float`](api-15-client-log.md#fn-iec_node_substitute_float) | 打开或关闭浮点取代 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_int`](api-15-client-log.md#fn-iec_node_substitute_int) | 打开或关闭整数取代 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_uint`](api-15-client-log.md#fn-iec_node_substitute_uint) | 打开或关闭无符号取代 | [数据节点](api-03-node.md#api-3) |
| [`iec_node_substitute_vis`](api-15-client-log.md#fn-iec_node_substitute_vis) | 打开或关闭可见字符串取代 | [数据节点](api-03-node.md#api-3) |
| [`iec_parse_appid`](api-15-client-log.md#fn-iec_parse_appid) | SCL 的 APPID：四位十六进制，可带 0x 前缀。失败返回 -1。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_parse_mac`](api-15-client-log.md#fn-iec_parse_mac) | SCL 的 MAC-Address：AA-BB-… 或冒号分隔。失败返回 -1。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_report_parse`](api-15-client-log.md#fn-iec_report_parse) | 解开收到的报告报文（可带 MMS 外壳或仅报告结构）。写出报告标识、可选字段、分段序号等；data 写成员数据。 | [报告](api-05-report.md#api-5) |
| [`iec_report_set_resv_excl`](api-15-client-log.md#fn-iec_report_set_resv_excl) | Ed2：组态独占预留。exclusive 非 0 时 ResvTms 读为 -1，主站不能改预留、RptEna、组态、总召唤、PurgeBuf 或 EntryID。关掉独占时清预留。 | [报告](api-05-report.md#api-5) |
| [`iec_server_conn_count`](api-15-client-log.md#fn-iec_server_conn_count) | 已接受的 MMS 连接数（含尚未关联）。 | [运行时与 MMS 服务端](api-08-server.md#api-8) |
| [`iec_server_set_assoc_hook`](api-15-client-log.md#fn-iec_server_set_assoc_hook) | 关联建立/拆除通知。fn 为 NULL 取消。 | [运行时与 MMS 服务端](api-08-server.md#api-8) |
| [`iec_server_set_max_conn`](api-15-client-log.md#fn-iec_server_set_max_conn) | 同时接受的 MMS 连接上限。n 夹在 1～IEC_MMS_ASSOC_MAX。已占用槽位不受影响。 | [运行时与 MMS 服务端](api-08-server.md#api-8) |
| [`iec_server_set_osi`](api-15-client-log.md#fn-iec_server_set_osi) | 服务端 COTP CC / AARE 用的选择子，写在模型 osi 上。SCL 已填则不必再调。 | [运行时与 MMS 服务端](api-08-server.md#api-8) |
| [`iec_set_log_hook`](api-15-client-log.md#fn-iec_set_log_hook) | 安装日志挂钩。fn 为 NULL 表示库不再上报。user 原样传给 fn。 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_set_log_level`](api-15-client-log.md#fn-iec_set_log_level) | 只上报 level 小于等于该值的记录。缺省 IEC_LOG_INFO。GOOSE/SV 热路径只用 ERROR。 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_sg_get_float`](api-15-client-log.md#fn-iec_sg_get_float) | 读指定定值组的浮点值 | [控制与定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_int`](api-15-client-log.md#fn-iec_sg_get_int) | 读指定定值组的整数值 | [控制与定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_get_uint`](api-15-client-log.md#fn-iec_sg_get_uint) | 读指定定值组的无符号值 | [控制与定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_float`](api-15-client-log.md#fn-iec_sg_set_float) | 写编辑组的浮点定值 | [控制与定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_int`](api-15-client-log.md#fn-iec_sg_set_int) | 写编辑组的整型定值 | [控制与定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_uint`](api-15-client-log.md#fn-iec_sg_set_uint) | 写编辑组的无符号定值 | [控制与定值组](api-04-control-sg.md#api-4) |
| [`iec_sg_set_vis`](api-15-client-log.md#fn-iec_sg_set_vis) | 写编辑组的可见字符串定值 | [控制与定值组](api-04-control-sg.md#api-4) |
| [`iec_sv_capture`](api-15-client-log.md#fn-iec_sv_capture) | 把当前数据集打进采样队列。noASDU>1 时先多次 capture 再 publish，各 ASDU seqData 不同。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_decode_n`](api-15-client-log.md#fn-iec_sv_decode_n) | 解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate/smpMod/gmIdentity）。max 为 asdu 数组容量。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_fixed`](api-15-client-log.md#fn-iec_sv_fixed) | 该采样值控制块是否按 Ed2.1 定长编码 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_live`](api-15-client-log.md#fn-iec_sv_live) | 订阅侧：该 SvCB 最近一帧未超时（缺省 1 秒）。index 从 0 起，越界返回 0。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_fixed`](api-15-client-log.md#fn-iec_sv_set_fixed) | SV INTEGER 定长。enable 含义同 iec_goose_set_fixed。Ed2.1 起按 9-2 宽度。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_noasdu`](api-15-client-log.md#fn-iec_sv_set_noasdu) | 一帧发布的 ASDU 个数 noASDU，夹在 1～255。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_opt`](api-15-client-log.md#fn-iec_sv_set_opt) | 9-2 ASDU 可选字段位，见 IEC_SVOPT_*。0 表示用缺省（全开常用项）。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_qinq`](api-15-client-log.md#fn-iec_sv_set_qinq) | 外层 VLAN（QinQ）。outer 为 0 表示只打一层。 | [GOOSE / 采样值](api-06-goose-sv.md#api-6) |
| [`iec_time_accuracy`](api-15-client-log.md#fn-iec_time_accuracy) | 读时间精度（低 5 位）。utc 可空，返回 31。 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_time_not_sync`](api-15-client-log.md#fn-iec_time_not_sync) | 时钟未同步位。 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_time_set_quality`](api-15-client-log.md#fn-iec_time_set_quality) | 写 UTC 第 8 字节时间品质：闰秒已知、时钟故障、未同步、精度（0–24 有效位，31 未规定）。 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_trk_last`](api-15-client-log.md#fn-iec_trk_last) | 读出最近一次服务跟踪。没有记过时 service 为 IEC_TRK_NONE。 | [库信息与时间](api-01-library.md#api-1) |
| [`iec_watch_refresh`](api-15-client-log.md#fn-iec_watch_refresh) | Ed2 订阅监视：按 SCL 里已有的 GoCBRef/SvCBRef 填写 St/SimSt/LastStNum/ConfRevNum。 | [库信息与时间](api-01-library.md#api-1) |
