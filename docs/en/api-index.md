# Public API index (623)

[Language](../../README.md) · [中文](../api-index.md) | **English**

[Overview](../../README.en.md) · [Pick APIs by task](../../README.en.md#pick-apis-by-task) · [API index](api-index.md) · [Types](types.md)

## Public APIs (623)

Counted from `IEC_API` functions in `iec61850.h`. Three callback types are counted separately: `IecCtlFn`, `IecFrameFn`, `IecDataFn`.

This section is the lookup manual. One project, by role, calls only part of it. Start with [Pick APIs by task](../../README.en.md#pick-apis-by-task).

Each function has a prototype, parameter direction (in/out), type, and description. Directory buffer `buf` is always multi-line text, one name per line, each line ending with `\n`.

Jump by group first, then use the name table. In the browser, **Ctrl+F** for an `iec_` function name.

Jump by group:

- [1. Library info and time](api-01-library.md#api-1)
- [2. Model](api-02-model.md#api-2)
- [3. Data nodes](api-03-node.md#api-3)
- [4. Control and setting groups (IED)](api-04-control-sg.md#api-4)
- [5. Reports (IED)](api-05-report.md#api-5)
- [6. GOOSE / sampled values (IED)](api-06-goose-sv.md#api-6)
- [7. In-process logs and files](api-07-log-file.md#api-7)
- [8. Runtime and MMS server](api-08-server.md#api-8)
- [9. Client connection](api-09-client-connect.md#api-9)
- [10. Client leaf read/write and control](api-10-client-rw.md#api-10)
- [11. Client directory and definition](api-11-client-dir.md#api-11)
- [12. Client data sets](api-12-client-dataset.md#api-12)
- [13. Client files](api-13-client-file.md#api-13)
- [14. Client control blocks, setting groups, GI](api-14-client-cb.md#api-14)
- [15. Client logs and references](api-15-client-log.md#api-15)


<h3 id="fn-index">API index by name</h3>

Click a function name to jump to its parameter table. The description states only the purpose; parameters are in that entry.

| Function | Purpose | Group |
|------|------|------|
| [`iec_version`](api-01-library.md#fn-iec_version) | Read this library's version string (static; do not free) | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_name`](api-01-library.md#fn-iec_edition_name) | Map a numeric edition to the short name Ed1/Ed2/Ed2.1/Ed2.2 | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_from_name`](api-01-library.md#fn-iec_edition_from_name) | Parse a short name (Ed1, Ed2, Ed2.1, Ed2.2, latest) into a number | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_latest`](api-01-library.md#fn-iec_edition_latest) | Return this library's latest edition number (Ed2.2) | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_count`](api-01-library.md#fn-iec_edition_count) | Return how many major editions this library implements (fixed at 4) | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_at`](api-01-library.md#fn-iec_edition_at) | Get a major-edition number by index: 0=Ed1 … 3=Ed2.2 | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_names`](api-01-library.md#fn-iec_edition_names) | Return the short-name list `Ed1,Ed2,Ed2.1,Ed2.2` | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_backward_ok`](api-01-library.md#fn-iec_edition_backward_ok) | Whether the latest edition can talk to an older IED; this library always returns 0 | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_mms_superset`](api-01-library.md#fn-iec_edition_mms_superset) | Whether a newer edition's optional MMS attributes cover an older edition | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_wire_compat`](api-01-library.md#fn-iec_edition_wire_compat) | Whether two editions can interoperate on the wire (same edition, or 2.1↔2.2 only) | [Library info and time](api-01-library.md#api-1) |
| [`iec_model_set_edition_name`](api-01-library.md#fn-iec_model_set_edition_name) | Set the communication edition on an empty model; after SCL is loaded, SCL wins | [Library info and time](api-01-library.md#api-1) |
| [`iec_client_set_edition_name`](api-01-library.md#fn-iec_client_set_edition_name) | Client sets the peer edition by short name; required when connecting to an Ed1 IED | [Library info and time](api-01-library.md#api-1) |
| [`iec_client_edition_has`](api-01-library.md#fn-iec_client_edition_has) | Ask whether the current client session has a given capability | [Library info and time](api-01-library.md#api-1) |
| [`iec_model_edition_has`](api-01-library.md#fn-iec_model_edition_has) | Ask whether the current model has a given capability | [Library info and time](api-01-library.md#api-1) |
| [`iec_model_ld_beh`](api-01-library.md#fn-iec_model_ld_beh) | Read logical-device behaviour (IEC_BEH_*) | [Library info and time](api-01-library.md#api-1) |
| [`iec_model_ld_loc`](api-01-library.md#fn-iec_model_ld_loc) | Read logical-device local/remote | [Library info and time](api-01-library.md#api-1) |
| [`iec_model_ld_health`](api-01-library.md#fn-iec_model_ld_health) | Read logical-device health (IEC_HEALTH_*) | [Library info and time](api-01-library.md#api-1) |
| [`iec_goose_set_fixed`](api-01-library.md#fn-iec_goose_set_fixed) | Force or disable fixed-length integer encoding on that GOOSE control block | [Library info and time](api-01-library.md#api-1) |
| [`iec_comm_ready`](api-01-library.md#fn-iec_comm_ready) | Self-check that short names and capability tables are complete | [Library info and time](api-01-library.md#api-1) |
| [`iec_comm_profiles`](api-01-library.md#fn-iec_comm_profiles) | List MMS communication profiles this library supports (IPv4/IPv6/TLS, and so on) | [Library info and time](api-01-library.md#api-1) |
| [`iec_fc_name`](api-01-library.md#fn-iec_fc_name) | Map a functional-constraint number to two letters such as ST, MX, CO | [Library info and time](api-01-library.md#api-1) |
| [`iec_kind_name`](api-01-library.md#fn-iec_kind_name) | Map a data-kind number to a short name such as bool, int, float | [Library info and time](api-01-library.md#api-1) |
| [`iec_strerror`](api-01-library.md#fn-iec_strerror) | Map a returned error code to a short sentence | [Library info and time](api-01-library.md#api-1) |
| [`iec_time_now`](api-01-library.md#fn-iec_time_now) | Write current UTC into an 8-byte buffer | [Library info and time](api-01-library.md#api-1) |
| [`iec_time_from_unix`](api-01-library.md#fn-iec_time_from_unix) | Build 8-byte UTC from Unix seconds and microseconds | [Library info and time](api-01-library.md#api-1) |
| [`iec_time_to_unix`](api-01-library.md#fn-iec_time_to_unix) | Extract Unix seconds from 8-byte UTC | [Library info and time](api-01-library.md#api-1) |
| [`iec_mono_ms`](api-01-library.md#fn-iec_mono_ms) | Monotonic milliseconds for timeouts and retransmission; wraps | [Library info and time](api-01-library.md#api-1) |
| [`iec_tls_supported`](api-01-library.md#fn-iec_tls_supported) | Whether this build can perform an MMS TLS client handshake | [Library info and time](api-01-library.md#api-1) |
| [`iec_model_create`](api-02-model.md#fn-iec_model_create) | Create an empty model; returns NULL on failure | [Model](api-02-model.md#api-2) |
| [`iec_model_destroy`](api-02-model.md#fn-iec_model_destroy) | Free the model and the report buffers, logs, and file copies it owns | [Model](api-02-model.md#api-2) |
| [`iec_model_load_file`](api-02-model.md#fn-iec_model_load_file) | Load a model from an SCL file; loads only the first IED's first AccessPoint that has a Server | [Model](api-02-model.md#api-2) |
| [`iec_model_load_memory`](api-02-model.md#fn-iec_model_load_memory) | Load a model from SCL text in memory | [Model](api-02-model.md#api-2) |
| [`iec_model_load_file_ied`](api-02-model.md#fn-iec_model_load_file_ied) | Load a specified IED and AccessPoint from an SCL file | [Model](api-02-model.md#api-2) |
| [`iec_model_load_memory_ied`](api-02-model.md#fn-iec_model_load_memory_ied) | Load a specified IED and AccessPoint from SCL in memory | [Model](api-02-model.md#api-2) |
| [`iec_scl_ied_names`](api-02-model.md#fn-iec_scl_ied_names) | List every IED name in SCL text | [Model](api-02-model.md#api-2) |
| [`iec_scl_ap_names`](api-02-model.md#fn-iec_scl_ap_names) | List AccessPoint names of one IED | [Model](api-02-model.md#api-2) |
| [`iec_scl_ied_names_file`](api-02-model.md#fn-iec_scl_ied_names_file) | List IED names from an SCL file | [Model](api-02-model.md#api-2) |
| [`iec_scl_ap_names_file`](api-02-model.md#fn-iec_scl_ap_names_file) | List AccessPoint names from an SCL file | [Model](api-02-model.md#api-2) |
| [`iec_model_domain_count`](api-02-model.md#fn-iec_model_domain_count) | Number of logical devices (MMS domain names) | [Model](api-02-model.md#api-2) |
| [`iec_model_domain_name`](api-02-model.md#fn-iec_model_domain_name) | MMS domain name at index, starting at 0 | [Model](api-02-model.md#api-2) |
| [`iec_model_ln_count`](api-02-model.md#fn-iec_model_ln_count) | Number of logical nodes under a specified logical device | [Model](api-02-model.md#api-2) |
| [`iec_model_ln_at`](api-02-model.md#fn-iec_model_ln_at) | Logical node at index, starting at 0 | [Model](api-02-model.md#api-2) |
| [`iec_model_dataset_count`](api-02-model.md#fn-iec_model_dataset_count) | Number of data sets under a specified logical device | [Model](api-02-model.md#api-2) |
| [`iec_model_dataset_item`](api-02-model.md#fn-iec_model_dataset_item) | MMS name LN$name of the data set at index | [Model](api-02-model.md#api-2) |
| [`iec_model_dataset_member_count`](api-02-model.md#fn-iec_model_dataset_member_count) | Number of data-set members | [Model](api-02-model.md#api-2) |
| [`iec_model_dataset_member_at`](api-02-model.md#fn-iec_model_dataset_member_at) | Data-set member node at index | [Model](api-02-model.md#api-2) |
| [`iec_model_dataset_dynamic`](api-02-model.md#fn-iec_model_dataset_dynamic) | Non-zero: a deletable data set created by CreateDataSet | [Model](api-02-model.md#api-2) |
| [`iec_model_conf_ds_max`](api-02-model.md#fn-iec_model_conf_ds_max) | Read ConfDataSet max. 0xffffffff when undeclared | [Model](api-02-model.md#api-2) |
| [`iec_model_conf_ds_attr`](api-02-model.md#fn-iec_model_conf_ds_attr) | Read ConfDataSet maxAttributes. 0xffffffff when undeclared | [Model](api-02-model.md#api-2) |
| [`iec_model_dyn_ds_max`](api-02-model.md#fn-iec_model_dyn_ds_max) | Read DynDataSet max. 0xffffffff when undeclared | [Model](api-02-model.md#api-2) |
| [`iec_model_dyn_ds_attr`](api-02-model.md#fn-iec_model_dyn_ds_attr) | Read DynDataSet maxAttributes. 0xffffffff when undeclared | [Model](api-02-model.md#api-2) |
| [`iec_model_conf_ds_modify`](api-02-model.md#fn-iec_model_conf_ds_modify) | Read ConfDataSet modify. 1 when Services is omitted | [Model](api-02-model.md#api-2) |
| [`iec_model_rpt_max`](api-02-model.md#fn-iec_model_rpt_max) | Read ConfReportControl max. 0xffffffff when undeclared | [Model](api-02-model.md#api-2) |
| [`iec_model_rpt_max_buf`](api-02-model.md#fn-iec_model_rpt_max_buf) | Read ConfReportControl maxBuf. 0xffffffff when omitted | [Model](api-02-model.md#api-2) |
| [`iec_model_rpt_buf_conf`](api-02-model.md#fn-iec_model_rpt_buf_conf) | Read ConfReportControl bufConf | [Model](api-02-model.md#api-2) |
| [`iec_model_sv_delivery_conf`](api-02-model.md#fn-iec_model_sv_delivery_conf) | Read SMVsc deliveryConf | [Model](api-02-model.md#api-2) |
| [`iec_model_sg_conf_resv`](api-02-model.md#fn-iec_model_sg_conf_resv) | Read ConfSG resvTms | [Model](api-02-model.md#api-2) |
| [`iec_model_comm_ipv6`](api-02-model.md#fn-iec_model_comm_ipv6) | Read CommProt ipv6 | [Model](api-02-model.md#api-2) |
| [`iec_model_file_ftp`](api-02-model.md#fn-iec_model_file_ftp) | Read FileHandling ftp | [Model](api-02-model.md#api-2) |
| [`iec_model_file_ftps`](api-02-model.md#fn-iec_model_file_ftps) | Read FileHandling ftps | [Model](api-02-model.md#api-2) |
| [`iec_model_client_services`](api-02-model.md#fn-iec_model_client_services) | Read ClientServices capability bits | [Model](api-02-model.md#api-2) |
| [`iec_model_client_max_attr`](api-02-model.md#fn-iec_model_client_max_attr) | Read ClientServices maxAttributes | [Model](api-02-model.md#api-2) |
| [`iec_model_client_max_reports`](api-02-model.md#fn-iec_model_client_max_reports) | Read ClientServices maxReports | [Model](api-02-model.md#api-2) |
| [`iec_model_client_max_goose`](api-02-model.md#fn-iec_model_client_max_goose) | Read ClientServices maxGOOSE | [Model](api-02-model.md#api-2) |
| [`iec_model_client_max_smv`](api-02-model.md#fn-iec_model_client_max_smv) | Read ClientServices maxSMV | [Model](api-02-model.md#api-2) |
| [`iec_model_sub_goose_max`](api-02-model.md#fn-iec_model_sub_goose_max) | Read SupSubscription maxGo | [Model](api-02-model.md#api-2) |
| [`iec_model_sub_sv_max`](api-02-model.md#fn-iec_model_sub_sv_max) | Read SupSubscription maxSv | [Model](api-02-model.md#api-2) |
| [`iec_model_sigref_max`](api-02-model.md#fn-iec_model_sigref_max) | Read ConfSigRef max. 0xffffffff when omitted | [Model](api-02-model.md#api-2) |
| [`iec_model_red_prot`](api-02-model.md#fn-iec_model_red_prot) | Read RedProt bits | [Model](api-02-model.md#api-2) |
| [`iec_model_time_sync`](api-02-model.md#fn-iec_model_time_sync) | Read TimeSyncProt bits | [Model](api-02-model.md#api-2) |
| [`iec_model_goose_kda`](api-02-model.md#fn-iec_model_goose_kda) | Read GSESettings kdaParticipant | [Model](api-02-model.md#api-2) |
| [`iec_model_sv_kda`](api-02-model.md#fn-iec_model_sv_kda) | Read SMVSettings kdaParticipant | [Model](api-02-model.md#api-2) |
| [`iec_model_log_max`](api-02-model.md#fn-iec_model_log_max) | Read ConfLogControl max. 0xffffffff when undeclared | [Model](api-02-model.md#api-2) |
| [`iec_model_goose_max`](api-02-model.md#fn-iec_model_goose_max) | Read GOOSE max. 0xffffffff when undeclared | [Model](api-02-model.md#api-2) |
| [`iec_model_sv_max`](api-02-model.md#fn-iec_model_sv_max) | Read SMVsc max. 0xffffffff when undeclared | [Model](api-02-model.md#api-2) |
| [`iec_model_name_length`](api-02-model.md#fn-iec_model_name_length) | Read Services nameLength. 0 when Services is omitted | [Model](api-02-model.md#api-2) |
| [`iec_model_conf_ln_fix_prefix`](api-02-model.md#fn-iec_model_conf_ln_fix_prefix) | Read ConfLNs fixPrefix | [Model](api-02-model.md#api-2) |
| [`iec_model_conf_ln_fix_inst`](api-02-model.md#fn-iec_model_conf_ln_fix_inst) | Read ConfLNs fixLnInst | [Model](api-02-model.md#api-2) |
| [`iec_model_sv_samples_per_sec`](api-02-model.md#fn-iec_model_sv_samples_per_sec) | Read SMVSettings samplesPerSec | [Model](api-02-model.md#api-2) |
| [`iec_model_sv_pdc_timestamp`](api-02-model.md#fn-iec_model_sv_pdc_timestamp) | Read SMVSettings pdcTimeStamp | [Model](api-02-model.md#api-2) |
| [`iec_model_sv_synch_src_id`](api-02-model.md#fn-iec_model_sv_synch_src_id) | Read SMVSettings synchSrcId | [Model](api-02-model.md#api-2) |
| [`iec_model_sv_rate_count`](api-02-model.md#fn-iec_model_sv_rate_count) | Number of SMVSettings sample-rate entries | [Model](api-02-model.md#api-2) |
| [`iec_model_sv_rate_at`](api-02-model.md#fn-iec_model_sv_rate_at) | Sample rate at index and its kind | [Model](api-02-model.md#api-2) |
| [`iec_model_cb_setting`](api-02-model.md#fn-iec_model_cb_setting) | Read SCL *Settings Dyn/Conf/Fix. Returns -1 when undeclared | [Model](api-02-model.md#api-2) |
| [`iec_model_dataset_create`](api-02-model.md#fn-iec_model_dataset_create) | IED-side CreateDataSet | [Model](api-02-model.md#api-2) |
| [`iec_model_dataset_delete`](api-02-model.md#fn-iec_model_dataset_delete) | IED-side DeleteDataSet | [Model](api-02-model.md#api-2) |
| [`iec_model_dataset_modify`](api-02-model.md#fn-iec_model_dataset_modify) | IED-side change of members of a preconfigured data set | [Model](api-02-model.md#api-2) |
| [`iec_model_dataset_read`](api-02-model.md#fn-iec_model_dataset_read) | IED-side GetDataSetValues | [Model](api-02-model.md#api-2) |
| [`iec_model_dataset_write`](api-02-model.md#fn-iec_model_dataset_write) | IED-side SetDataSetValues; Data count must equal the member count | [Model](api-02-model.md#api-2) |
| [`iec_model_find`](api-02-model.md#fn-iec_model_find) | Find a node by ref (domain/LN.DO.DA) | [Model](api-02-model.md#api-2) |
| [`iec_model_lookup_mms`](api-02-model.md#fn-iec_model_lookup_mms) | Find a node by MMS object name LN$FC$DO$DA | [Model](api-02-model.md#api-2) |
| [`iec_model_names`](api-02-model.md#fn-iec_model_names) | IED-side GetNameList | [Model](api-02-model.md#api-2) |
| [`iec_model_server_dir`](api-02-model.md#fn-iec_model_server_dir) | IED-side GetServerDirectory | [Model](api-02-model.md#api-2) |
| [`iec_model_ln_dir`](api-02-model.md#fn-iec_model_ln_dir) | IED-side GetLogicalDeviceDirectory | [Model](api-02-model.md#api-2) |
| [`iec_model_ln_objects`](api-02-model.md#fn-iec_model_ln_objects) | IED-side GetLogicalNodeDirectory | [Model](api-02-model.md#api-2) |
| [`iec_model_dataset_dir`](api-02-model.md#fn-iec_model_dataset_dir) | IED-side GetDataSetDirectory | [Model](api-02-model.md#api-2) |
| [`iec_model_data_dir`](api-02-model.md#fn-iec_model_data_dir) | IED-side GetDataDirectory | [Model](api-02-model.md#api-2) |
| [`iec_model_data_def`](api-02-model.md#fn-iec_model_data_def) | IED-side GetDataDefinition kind short name | [Model](api-02-model.md#api-2) |
| [`iec_model_data_def_text`](api-02-model.md#fn-iec_model_data_def_text) | IED-side GetDataDefinition text | [Model](api-02-model.md#api-2) |
| [`iec_model_data_read`](api-02-model.md#fn-iec_model_data_read) | IED-side GetDataValues | [Model](api-02-model.md#api-2) |
| [`iec_model_data_write`](api-02-model.md#fn-iec_model_data_write) | IED-side SetDataValues | [Model](api-02-model.md#api-2) |
| [`iec_model_read_all`](api-02-model.md#fn-iec_model_read_all) | IED-side GetAllDataValues | [Model](api-02-model.md#api-2) |
| [`iec_model_all_cb`](api-02-model.md#fn-iec_model_all_cb) | List MMS names of every control-block kind under that LN | [Model](api-02-model.md#api-2) |
| [`iec_model_all_cb_values`](api-02-model.md#fn-iec_model_all_cb_values) | IED-side GetAllCBValues | [Model](api-02-model.md#api-2) |
| [`iec_model_identify`](api-02-model.md#fn-iec_model_identify) | IED-side Identify | [Model](api-02-model.md#api-2) |
| [`iec_model_set_identify`](api-02-model.md#fn-iec_model_set_identify) | Set Identify vendor, model, revision; overlong input fails and is not truncated | [Model](api-02-model.md#api-2) |
| [`iec_model_status`](api-02-model.md#fn-iec_model_status) | IED-side GetServerStatus | [Model](api-02-model.md#api-2) |
| [`iec_model_set_status`](api-02-model.md#fn-iec_model_set_status) | IED-side change of GetServerStatus; MMS writes are rejected when logical is 1 | [Model](api-02-model.md#api-2) |
| [`iec_model_ds_ref`](api-02-model.md#fn-iec_model_ds_ref) | MMS name of member index in a control-block DatSet | [Model](api-02-model.md#api-2) |
| [`iec_model_ds_element`](api-02-model.md#fn-iec_model_ds_element) | Index of a member in a control-block DatSet | [Model](api-02-model.md#api-2) |
| [`iec_model_set_data_hook`](api-02-model.md#fn-iec_model_set_data_hook) | Callback on data change; fn NULL cancels | [Model](api-02-model.md#api-2) |
| [`iec_model_set_sim`](api-02-model.md#fn-iec_model_set_sim) | Turn the GOOSE/SV simulation bit on or off | [Model](api-02-model.md#api-2) |
| [`iec_model_sim`](api-02-model.md#fn-iec_model_sim) | Read the current simulation switch (does not consider whether the edition allows it) | [Model](api-02-model.md#api-2) |
| [`iec_node_name`](api-03-node.md#fn-iec_node_name) | Read the node short name | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_kind`](api-03-node.md#fn-iec_node_kind) | Read the node data kind | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_bit_len`](api-03-node.md#fn-iec_node_bit_len) | Read leaf width: SCL integer bits, 64 for FLOAT64, bit count for a bit string | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_vis_max`](api-03-node.md#fn-iec_node_vis_max) | Read the maximum byte count of a VisibleString/Unicode leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_octet_max`](api-03-node.md#fn-iec_node_octet_max) | Read the maximum octet byte count (64 for Octet64) | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_fc`](api-03-node.md#fn-iec_node_fc) | Read the node's two-letter functional constraint | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_child`](api-03-node.md#fn-iec_node_child) | Get the first child node | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_child_count`](api-03-node.md#fn-iec_node_child_count) | Read the number of direct children | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_child_at`](api-03-node.md#fn-iec_node_child_at) | Get direct child at index, starting at 0 | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_child_named`](api-03-node.md#fn-iec_node_child_named) | Find a direct child by short name | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_next`](api-03-node.md#fn-iec_node_next) | Get the next sibling node | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_parent`](api-03-node.md#fn-iec_node_parent) | Get the parent node | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_obj_ref`](api-03-node.md#fn-iec_node_obj_ref) | Build domain/LN.DO.DA; inverse of iec_model_find | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_mms_item`](api-03-node.md#fn-iec_node_mms_item) | Build LN$FC$DO$DA for the MMS object name | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_bool`](api-03-node.md#fn-iec_node_set_bool) | Write a Boolean leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_bool`](api-03-node.md#fn-iec_node_get_bool) | Read a Boolean leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_int`](api-03-node.md#fn-iec_node_set_int) | Write a signed integer leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_int`](api-03-node.md#fn-iec_node_get_int) | Read a signed integer leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_int128`](api-03-node.md#fn-iec_node_set_int128) | Write an INT128 leaf; be is 16-byte big-endian two's complement | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_int128`](api-03-node.md#fn-iec_node_get_int128) | Read an INT128 leaf; returns IEC_ERR_TYPE if not 128 bits | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_uint128`](api-03-node.md#fn-iec_node_set_uint128) | Write an INT128U leaf; be is 16-byte unsigned big-endian | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_uint128`](api-03-node.md#fn-iec_node_get_uint128) | Read an INT128U leaf; returns IEC_ERR_TYPE if not 128 bits | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_float`](api-03-node.md#fn-iec_node_set_float) | Write a floating-point leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_float`](api-03-node.md#fn-iec_node_get_float) | Read a floating-point leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_bitstr`](api-03-node.md#fn-iec_node_set_bitstr) | Write a bit-string leaf; bit 0 is the first bit sent | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_bitstr`](api-03-node.md#fn-iec_node_get_bitstr) | Read a bit-string leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_bitstr_bytes`](api-03-node.md#fn-iec_node_set_bitstr_bytes) | Write a bit string of any length; bit0 is the high bit of the first byte | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_bitstr_bytes`](api-03-node.md#fn-iec_node_get_bitstr_bytes) | Read a bit string of any length into a byte buffer | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_vis`](api-03-node.md#fn-iec_node_set_vis) | Write a VisibleString leaf (stores only the pointer; caller guarantees lifetime) | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_vis`](api-03-node.md#fn-iec_node_vis) | Read a VisibleString leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_utf8`](api-03-node.md#fn-iec_node_set_utf8) | Write a Unicode255 leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_utf8`](api-03-node.md#fn-iec_node_get_utf8) | Read a Unicode255 leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_btime`](api-03-node.md#fn-iec_node_set_btime) | Write EntryTime BinaryTime | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_btime`](api-03-node.md#fn-iec_node_get_btime) | Read EntryTime BinaryTime | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_quality`](api-03-node.md#fn-iec_node_set_quality) | Write 13-bit quality and sync the sibling bit string named q | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_quality`](api-03-node.md#fn-iec_node_get_quality) | Read 13-bit quality | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_qbit`](api-03-node.md#fn-iec_node_set_qbit) | Set or clear a quality bit; non-zero on sets, 0 clears | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_bool`](api-03-node.md#fn-iec_node_substitute_bool) | Substitute a Boolean leaf; when enabled is non-zero, get returns the substituted value | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_utc`](api-03-node.md#fn-iec_node_substitute_utc) | Substitute a time leaf with Timestamp/EntryTime; get_utc and MMS reads use the substituted value | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_int64`](api-03-node.md#fn-iec_node_substitute_int64) | Substitute an integer leaf with INT64; get_int64 and MMS reads use the substituted value | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_int128`](api-03-node.md#fn-iec_node_substitute_int128) | Substitute an integer leaf with INT128; get_int128 and MMS reads use the substituted value | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_uint64`](api-03-node.md#fn-iec_node_substitute_uint64) | Substitute an unsigned leaf with INT64U; get_uint64 and MMS reads use the substituted value | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_uint128`](api-03-node.md#fn-iec_node_substitute_uint128) | Substitute an unsigned leaf with INT128U; get_uint128 and MMS reads use the substituted value | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_double`](api-03-node.md#fn-iec_node_substitute_double) | Substitute a floating-point leaf with FLOAT64; get_double and MMS reads use the substituted value | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_octet`](api-03-node.md#fn-iec_node_substitute_octet) | Substitute an OctetN leaf with octets; get_octet and MMS reads use the substituted value | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_bitstr`](api-03-node.md#fn-iec_node_substitute_bitstr) | Substitute a Dbpos/Check/quality leaf with a bit string; get_bitstr and MMS reads use the substituted value | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_bitstr_bytes`](api-03-node.md#fn-iec_node_substitute_bitstr_bytes) | Substitute a leaf with a bit string of any length; get_bitstr_bytes and MMS reads use the substituted value | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_utf8`](api-03-node.md#fn-iec_node_substitute_utf8) | Substitute a UTF-8 leaf with Unicode; get vis and MMS reads use the substituted value | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_sub_on`](api-03-node.md#fn-iec_node_sub_on) | Whether substitution is in effect | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_sub_quality`](api-03-node.md#fn-iec_node_sub_quality) | Read substitution quality subQ | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_saddr`](api-03-node.md#fn-iec_node_saddr) | Read sAddr of a DAI, SDI, or DA. Empty string if never written. | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_transient`](api-03-node.md#fn-iec_node_transient) | Whether the node or its data object is marked SCL transient | [Data nodes](api-03-node.md#api-3) |
| [`iec_control_set_handler`](api-04-control-sg.md#fn-iec_control_set_handler) | Install the control hook; fn is called on a real Operate | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_select`](api-04-control-sg.md#fn-iec_control_select) | Select: select a control object by client_id | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_operate`](api-04-control-sg.md#fn-iec_control_operate) | Operate: execute a control command and change process state | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_cancel`](api-04-control-sg.md#fn-iec_control_cancel) | Cancel: release the select held by that client_id | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_cancel_cmd`](api-04-control-sg.md#fn-iec_control_cancel_cmd) | Cancel with full control parameters; after SBOw or a pending Operate the parameters must match | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_tick`](api-04-control-sg.md#fn-iec_control_tick) | Clear expired selects; when sboTimeout expires, send LastApplError | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_count`](api-04-control-sg.md#fn-iec_control_count) | Number of controllable objects | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_ref`](api-04-control-sg.md#fn-iec_control_ref) | Object reference of controllable object at index | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_selected`](api-04-control-sg.md#fn-iec_control_selected) | Read select state and the selector | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_remain_ms`](api-04-control-sg.md#fn-iec_control_remain_ms) | Remaining select milliseconds | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_timed`](api-04-control-sg.md#fn-iec_control_timed) | Whether TimeActivatedOperate is still waiting for operTm | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_oper_tm`](api-04-control-sg.md#fn-iec_control_oper_tm) | Read the pending operTm | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_timed_remain_s`](api-04-control-sg.md#fn-iec_control_timed_remain_s) | Remaining TimeActivatedOperate seconds | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_control_model`](api-04-control-sg.md#fn-iec_control_model) | Read ctlModel | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_select_active`](api-04-control-sg.md#fn-iec_sg_select_active) | Switch the active setting group; sg starts at 1 | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_select_edit`](api-04-control-sg.md#fn-iec_sg_select_edit) | Select the edit setting group; sg starts at 1 | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_bool`](api-04-control-sg.md#fn-iec_sg_set_bool) | Write a Boolean setting into the current edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_int64`](api-04-control-sg.md#fn-iec_sg_set_int64) | Write an INT64 setting into the current edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_uint64`](api-04-control-sg.md#fn-iec_sg_set_uint64) | Write an INT64U setting into the current edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_double`](api-04-control-sg.md#fn-iec_sg_set_double) | Write a FLOAT64 setting into the current edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_utf8`](api-04-control-sg.md#fn-iec_sg_set_utf8) | Write a Unicode setting into the current edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_utc`](api-04-control-sg.md#fn-iec_sg_set_utc) | Write a Timestamp/EntryTime setting into the current edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_octet`](api-04-control-sg.md#fn-iec_sg_set_octet) | Write an octet setting into the current edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_int128`](api-04-control-sg.md#fn-iec_sg_set_int128) | Write an INT128 setting into the current edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_uint128`](api-04-control-sg.md#fn-iec_sg_set_uint128) | Write an INT128U setting into the current edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_bitstr`](api-04-control-sg.md#fn-iec_sg_set_bitstr) | Write a bit-string setting into the current edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_bitstr_bytes`](api-04-control-sg.md#fn-iec_sg_set_bitstr_bytes) | Write a bit-string setting of any length into the current edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_confirm`](api-04-control-sg.md#fn-iec_sg_confirm) | Confirm the edit group; new values are read only after the active group is switched | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_bool`](api-04-control-sg.md#fn-iec_sg_get_bool) | Read a Boolean setting from the current active group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_vis`](api-04-control-sg.md#fn-iec_sg_get_vis) | Read a VisibleString setting from the current active group; fails if the buffer is too small | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_int64`](api-04-control-sg.md#fn-iec_sg_get_int64) | Read an INT64 setting from the current active group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_uint64`](api-04-control-sg.md#fn-iec_sg_get_uint64) | Read an INT64U setting from the current active group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_double`](api-04-control-sg.md#fn-iec_sg_get_double) | Read a FLOAT64 setting from the current active group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_utf8`](api-04-control-sg.md#fn-iec_sg_get_utf8) | Read a Unicode setting from the current active group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_utc`](api-04-control-sg.md#fn-iec_sg_get_utc) | Read a Timestamp/EntryTime setting from the current active group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_octet`](api-04-control-sg.md#fn-iec_sg_get_octet) | Read an octet setting from the current active group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_int128`](api-04-control-sg.md#fn-iec_sg_get_int128) | Read an INT128 setting from the current active group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_uint128`](api-04-control-sg.md#fn-iec_sg_get_uint128) | Read an INT128U setting from the current active group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_bitstr`](api-04-control-sg.md#fn-iec_sg_get_bitstr) | Read a bit-string setting from the current active group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_bitstr_bytes`](api-04-control-sg.md#fn-iec_sg_get_bitstr_bytes) | Read a bit-string setting of any length from the current active group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_active`](api-04-control-sg.md#fn-iec_sg_active) | Read the current active setting-group number | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_edit`](api-04-control-sg.md#fn-iec_sg_edit) | Read the current edit setting-group number; 0 means no edit group | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_count`](api-04-control-sg.md#fn-iec_sg_count) | Read the setting-group count NumOfSG | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_last_act`](api-04-control-sg.md#fn-iec_sg_last_act) | Read LActTm, the time of the last active-group switch | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_reserve`](api-04-control-sg.md#fn-iec_sg_reserve) | Ed2.1 reserve SGCB; seconds is the duration, <=0 releases | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_resv_tms`](api-04-control-sg.md#fn-iec_sg_resv_tms) | Read remaining seconds of SGCB.ResvTms | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_resv_owner`](api-04-control-sg.md#fn-iec_sg_resv_owner) | Read the client id that reserved the SGCB; 0 if not reserved | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_sgcb_info`](api-04-control-sg.md#fn-iec_sgcb_info) | IED-side read of current setting-group control-block attributes | [IED control/setting groups](api-04-control-sg.md#api-4) |
| [`iec_report_count`](api-05-report.md#fn-iec_report_count) | Number of report-control-block instances in the model | [IED reports](api-05-report.md#api-5) |
| [`iec_report_id`](api-05-report.md#fn-iec_report_id) | Identifier string of report instance at index | [IED reports](api-05-report.md#api-5) |
| [`iec_report_item`](api-05-report.md#fn-iec_report_item) | MMS name LN$BR$name or LN$RP$name of report instance at index | [IED reports](api-05-report.md#api-5) |
| [`iec_report_datset`](api-05-report.md#fn-iec_report_datset) | DatSet of report instance at index (SCL datSet name) | [IED reports](api-05-report.md#api-5) |
| [`iec_report_conf_rev`](api-05-report.md#fn-iec_report_conf_rev) | ConfRev of report instance at index | [IED reports](api-05-report.md#api-5) |
| [`iec_report_buffered`](api-05-report.md#fn-iec_report_buffered) | Whether the instance is a buffered report (1 buffered, 0 unbuffered) | [IED reports](api-05-report.md#api-5) |
| [`iec_report_enable`](api-05-report.md#fn-iec_report_enable) | Enable or disable that report instance and record client_id. After a BRCB is disabled, a still-valid ResvTms is kept. | [IED reports](api-05-report.md#api-5) |
| [`iec_report_enabled`](api-05-report.md#fn-iec_report_enabled) | Whether report instance at index is enabled | [IED reports](api-05-report.md#api-5) |
| [`iec_report_clients`](api-05-report.md#fn-iec_report_clients) | Read ClientLN of that report instance, one iedName/ldInst/LN per line. | [IED reports](api-05-report.md#api-5) |
| [`iec_report_client_count`](api-05-report.md#fn-iec_report_client_count) | Number of RptEnabled/ClientLN entries. | [IED reports](api-05-report.md#api-5) |
| [`iec_report_client_at`](api-05-report.md#fn-iec_report_client_at) | ClientLN at index i. | [IED reports](api-05-report.md#api-5) |
| [`iec_report_info`](api-05-report.md#fn-iec_report_info) | IED-side read of current attributes of report instance at index | [IED reports](api-05-report.md#api-5) |
| [`iec_report_set_optflds`](api-05-report.md#fn-iec_report_set_optflds) | IED-side write of report optional fields; fails while enabled | [IED reports](api-05-report.md#api-5) |
| [`iec_report_set_trgops`](api-05-report.md#fn-iec_report_set_trgops) | IED-side write of report trigger options; fails while enabled | [IED reports](api-05-report.md#api-5) |
| [`iec_report_set_buftm`](api-05-report.md#fn-iec_report_set_buftm) | IED-side write of report buffer time; fails while enabled | [IED reports](api-05-report.md#api-5) |
| [`iec_report_set_intgpd`](api-05-report.md#fn-iec_report_set_intgpd) | IED-side write of report integrity period; fails while enabled | [IED reports](api-05-report.md#api-5) |
| [`iec_report_set_rptid`](api-05-report.md#fn-iec_report_set_rptid) | IED-side write of report identifier; fails while enabled | [IED reports](api-05-report.md#api-5) |
| [`iec_report_set_datset`](api-05-report.md#fn-iec_report_set_datset) | IED-side change of the report data set; fails while enabled | [IED reports](api-05-report.md#api-5) |
| [`iec_report_reserve`](api-05-report.md#fn-iec_report_reserve) | IED-side reserve of a report instance; URCB writes 0/1, BRCB writes remaining seconds | [IED reports](api-05-report.md#api-5) |
| [`iec_report_reserved`](api-05-report.md#fn-iec_report_reserved) | Read report reservation; URCB writes 0/1, BRCB writes remaining seconds | [IED reports](api-05-report.md#api-5) |
| [`iec_report_set_segment_max`](api-05-report.md#fn-iec_report_set_segment_max) | Set the content-size limit in bytes for one segmented report; 0 uses the default 900 | [IED reports](api-05-report.md#api-5) |
| [`iec_report_gi`](api-05-report.md#fn-iec_report_gi) | Issue a general interrogation on that report instance | [IED reports](api-05-report.md#api-5) |
| [`iec_report_buffered_count`](api-05-report.md#fn-iec_report_buffered_count) | Number of reports still waiting in that instance's buffer | [IED reports](api-05-report.md#api-5) |
| [`iec_report_buf_cap`](api-05-report.md#fn-iec_report_buf_cap) | Buffer slot count of that instance. BRCB is 1024, URCB is 1 | [IED reports](api-05-report.md#api-5) |
| [`iec_report_tick`](api-05-report.md#fn-iec_report_tick) | Close the report buffer-time window, and send a full-data report on the integrity period | [IED reports](api-05-report.md#api-5) |
| [`iec_report_encode`](api-05-report.md#fn-iec_report_encode) | Take one report and encode it into the caller's buffer | [IED reports](api-05-report.md#api-5) |
| [`iec_report_encode_mms`](api-05-report.md#fn-iec_report_encode_mms) | Take one report and wrap it in an MMS information report (named variable list RPT) | [IED reports](api-05-report.md#api-5) |
| [`iec_report_head_entry`](api-05-report.md#fn-iec_report_head_entry) | Write the 8-byte entry id of the oldest buffered report into id, without taking that report | [IED reports](api-05-report.md#api-5) |
| [`iec_report_sync`](api-05-report.md#fn-iec_report_sync) | Drop buffered reports whose entry id is not greater than id. The report must be disabled when MMS writes EntryID | [IED reports](api-05-report.md#api-5) |
| [`iec_report_purge`](api-05-report.md#fn-iec_report_purge) | Clear this report instance's buffer. The report must be disabled when MMS writes PurgeBuf | [IED reports](api-05-report.md#api-5) |
| [`iec_report_inclusion`](api-05-report.md#fn-iec_report_inclusion) | Decode all inclusion bits of a report; use when members exceed 32 | [IED reports](api-05-report.md#api-5) |
| [`iec_report_reason`](api-05-report.md#fn-iec_report_reason) | Decode trigger reasons of all report members; use when members exceed 64 | [IED reports](api-05-report.md#api-5) |
| [`iec_report_reasm`](api-05-report.md#fn-iec_report_reasm) | Append one report segment into the caller buffer | [IED reports](api-05-report.md#api-5) |
| [`iec_goose_set_hook`](api-06-goose-sv.md#fn-iec_goose_set_hook) | Install the GOOSE frame-send hook; the hook receives a complete Ethernet frame (0x88B8) | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_count`](api-06-goose-sv.md#fn-iec_goose_count) | Number of GOOSE control blocks in the model | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_id`](api-06-goose-sv.md#fn-iec_goose_id) | GoID of GoCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_item`](api-06-goose-sv.md#fn-iec_goose_item) | MMS name LN$GO$name of GoCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_datset`](api-06-goose-sv.md#fn-iec_goose_datset) | DatSet of GoCB at index (SCL datSet name) | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_conf_rev`](api-06-goose-sv.md#fn-iec_goose_conf_rev) | ConfRev of GoCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_tick`](api-06-goose-sv.md#fn-iec_goose_tick) | Advance GOOSE retransmission on the heartbeat interval | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_enable`](api-06-goose-sv.md#fn-iec_goose_enable) | IED-side start or stop of one GOOSE publication | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_enabled`](api-06-goose-sv.md#fn-iec_goose_enabled) | Whether GoCB at index is publishing | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_ied_names`](api-06-goose-sv.md#fn-iec_goose_ied_names) | Read IEDName of that GoCB, one subscribing IED per line. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_sub_count`](api-06-goose-sv.md#fn-iec_goose_sub_count) | Number of GSEControl/IEDName subscribers. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_sub_at`](api-06-goose-sv.md#fn-iec_goose_sub_at) | Subscribing IED name at index i. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_st_num`](api-06-goose-sv.md#fn-iec_goose_st_num) | Current stNum of GoCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_sq_num`](api-06-goose-sv.md#fn-iec_goose_sq_num) | Current sqNum of GoCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_ref`](api-06-goose-sv.md#fn-iec_goose_ref) | IED-side GetGoReference | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_element`](api-06-goose-sv.md#fn-iec_goose_element) | IED-side GetGOOSEElementNumber | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_info`](api-06-goose-sv.md#fn-iec_goose_info) | IED-side read of current attributes of GoCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_min_ms`](api-06-goose-sv.md#fn-iec_goose_set_min_ms) | IED-side write of GOOSE minimum retransmission interval; cannot be 0 or greater than MaxTime; fails while publishing | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_max_ms`](api-06-goose-sv.md#fn-iec_goose_set_max_ms) | IED-side write of GOOSE heartbeat interval; cannot be 0 or less than MinTime; fails while publishing. TAL is written as twice MaxTime. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_id`](api-06-goose-sv.md#fn-iec_goose_set_id) | IED-side write of GoID; fails while publishing | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_datset`](api-06-goose-sv.md#fn-iec_goose_set_datset) | IED-side change of the GOOSE data set; fails while publishing | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_sec`](api-06-goose-sv.md#fn-iec_goose_set_sec) | Set the GOOSE 62351-6 key; AES-GCM also encrypts the APDU; alg 0 turns it off | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_sec_next`](api-06-goose-sv.md#fn-iec_goose_set_sec_next) | Register the next GOOSE 62351-6 key; alg 0 clears it | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_live`](api-06-goose-sv.md#fn-iec_goose_live) | Ask whether the latest GOOSE received on this path is still within time-allowed-to-live | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_phyaddr`](api-06-goose-sv.md#fn-iec_goose_phyaddr) | Read GoCB.DstAddress (PHYCOMADDR) | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_phyaddr`](api-06-goose-sv.md#fn-iec_goose_set_phyaddr) | Write GoCB.DstAddress. Destination MAC must be multicast; APPID may only be 0000–3FFF; fails while publishing. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_decode`](api-06-goose-sv.md#fn-iec_goose_decode) | Decode a GOOSE Ethernet frame: application id, state number, retransmission number, first Boolean member | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_alldata`](api-06-goose-sv.md#fn-iec_goose_alldata) | Extract every data member from a GOOSE frame | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_apply`](api-06-goose-sv.md#fn-iec_goose_apply) | Write GOOSE allData into the model data set and ExtRef by goID | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_alldata`](api-06-goose-sv.md#fn-iec_sv_alldata) | Extract the sample data block from a sampled-value frame | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_hook`](api-06-goose-sv.md#fn-iec_sv_set_hook) | Install the sampled-value frame-send hook; the hook receives a complete Ethernet frame (0x88BA) | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_count`](api-06-goose-sv.md#fn-iec_sv_count) | Number of sampled-value control blocks in the model | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_id`](api-06-goose-sv.md#fn-iec_sv_id) | svID of SvCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_item`](api-06-goose-sv.md#fn-iec_sv_item) | MMS name LN$MS$name or LN$US$name of SvCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_datset`](api-06-goose-sv.md#fn-iec_sv_datset) | DatSet of SvCB at index (SCL datSet name) | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_conf_rev`](api-06-goose-sv.md#fn-iec_sv_conf_rev) | ConfRev of SvCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_92le`](api-06-goose-sv.md#fn-iec_sv_set_92le) | Turn 9-2LE integer channel packing on or off | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_92le_pack`](api-06-goose-sv.md#fn-iec_sv_92le_pack) | Pack current, voltage, and quality into a 9-2LE sample block | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_92le_get`](api-06-goose-sv.md#fn-iec_sv_92le_get) | Extract magnitude and quality of channel ch from a 9-2LE sample block | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_publish`](api-06-goose-sv.md#fn-iec_sv_publish) | Publish the current sample queue of that SvCB as one Ethernet frame | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_sec`](api-06-goose-sv.md#fn-iec_sv_set_sec) | Set the sampled-value 62351-6 key; AES-GCM also encrypts the APDU; same parameters as iec_goose_set_sec | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_sec_next`](api-06-goose-sv.md#fn-iec_sv_set_sec_next) | Register the next sampled-value 62351-6 key; same parameters as iec_sv_set_sec | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_enable`](api-06-goose-sv.md#fn-iec_sv_enable) | IED-side start or stop of one sampled-value publication | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_enabled`](api-06-goose-sv.md#fn-iec_sv_enabled) | Whether SvCB at index is publishing | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_ied_names`](api-06-goose-sv.md#fn-iec_sv_ied_names) | Read IEDName of that SvCB, one subscribing IED per line. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_sub_count`](api-06-goose-sv.md#fn-iec_sv_sub_count) | Number of SampledValueControl/IEDName subscribers. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_sub_at`](api-06-goose-sv.md#fn-iec_sv_sub_at) | Subscribing IED name at index i. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_smp_cnt`](api-06-goose-sv.md#fn-iec_sv_smp_cnt) | Current smpCnt of SvCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_smp_rate`](api-06-goose-sv.md#fn-iec_sv_smp_rate) | SmpRate of SvCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_smp_mod`](api-06-goose-sv.md#fn-iec_sv_smp_mod) | SmpMod of SvCB at index (Ed1 returns 0) | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_noasdu`](api-06-goose-sv.md#fn-iec_sv_noasdu) | noASDU of SvCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_info`](api-06-goose-sv.md#fn-iec_sv_info) | IED-side read of current attributes of SvCB at index | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_smp_rate`](api-06-goose-sv.md#fn-iec_sv_set_smp_rate) | IED-side write of sample rate; cannot be 0; fails while publishing | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_id`](api-06-goose-sv.md#fn-iec_sv_set_id) | IED-side write of svID; fails while publishing | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_smp_mod`](api-06-goose-sv.md#fn-iec_sv_set_smp_mod) | IED-side write of sample mode; fails on Ed1 or while publishing | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_smp_synch`](api-06-goose-sv.md#fn-iec_sv_set_smp_synch) | IED-side write of sample synchronization; fails while publishing | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_datset`](api-06-goose-sv.md#fn-iec_sv_set_datset) | IED-side change of the sampled-value data set; fails while publishing | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_reserve`](api-06-goose-sv.md#fn-iec_sv_reserve) | IED-side reserve of unicast sampled values; fails on MSVCB | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_reserved`](api-06-goose-sv.md#fn-iec_sv_reserved) | Read unicast sampled-value reservation; MSVCB writes 0 | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_ref`](api-06-goose-sv.md#fn-iec_sv_ref) | IED-side GetMSVReference / GetUSVReference | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_element`](api-06-goose-sv.md#fn-iec_sv_element) | IED-side GetMSVElementNumber / GetUSVElementNumber | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_phyaddr`](api-06-goose-sv.md#fn-iec_sv_phyaddr) | Read SvCB.DstAddress (PHYCOMADDR) | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_phyaddr`](api-06-goose-sv.md#fn-iec_sv_set_phyaddr) | Write SvCB.DstAddress. MSVCB destination must be multicast, USVCB must be unicast; APPID may only be 4000–7FFF; fails while publishing. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_gmid`](api-06-goose-sv.md#fn-iec_sv_set_gmid) | From Ed2.1, write gmIdentity into the ASDU; a NULL pointer removes the field | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_gmid`](api-06-goose-sv.md#fn-iec_sv_gmid) | Read the current SvCB gmIdentity | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_decode`](api-06-goose-sv.md#fn-iec_sv_decode) | Decode a sampled-value Ethernet frame: sample id, sample count, sample content | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_apply`](api-15-client-log.md#fn-iec_sv_apply) | Write sampled values into the matching SvCB data set by svID/APPID/confRev | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_lcb_count`](api-07-log-file.md#fn-iec_lcb_count) | Number of log control blocks in the model | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_id`](api-07-log-file.md#fn-iec_lcb_id) | LogRef of LCB at index (SCL logName) | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_item`](api-07-log-file.md#fn-iec_lcb_item) | MMS name LN$LG$name of LCB at index | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_datset`](api-07-log-file.md#fn-iec_lcb_datset) | DatSet of LCB at index (SCL datSet name) | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_enabled`](api-07-log-file.md#fn-iec_lcb_enabled) | Whether LCB at index is logging | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_enable`](api-07-log-file.md#fn-iec_lcb_enable) | IED-side start or stop of log recording | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_info`](api-07-log-file.md#fn-iec_lcb_info) | IED-side read of current attributes of LCB at index | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_set_trgops`](api-07-log-file.md#fn-iec_lcb_set_trgops) | IED-side write of log trigger options; fails while logging | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_set_intgpd`](api-07-log-file.md#fn-iec_lcb_set_intgpd) | IED-side write of log integrity period; fails while logging | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_set_buftm`](api-07-log-file.md#fn-iec_lcb_set_buftm) | IED-side write of log buffer time; fails while logging | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_set_datset`](api-07-log-file.md#fn-iec_lcb_set_datset) | IED-side change of the log data set; fails while logging | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_set_logref`](api-07-log-file.md#fn-iec_lcb_set_logref) | IED-side write of log reference; fails while logging | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_lcb_set_optflds`](api-07-log-file.md#fn-iec_lcb_set_optflds) | IED-side write of log optional fields; fails while logging | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_log_write`](api-07-log-file.md#fn-iec_log_write) | Append one text entry to a specified in-process log | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_log_count`](api-07-log-file.md#fn-iec_log_count) | Read the current entry count of a specified in-process log | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_log_status`](api-07-log-file.md#fn-iec_log_status) | IED-side Journal status | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_log_read`](api-07-log-file.md#fn-iec_log_read) | IED-side read of all log annotations | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_log_vars`](api-07-log-file.md#fn-iec_log_vars) | IED-side read of Journal variable MMS Data of log entries | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_log_after`](api-07-log-file.md#fn-iec_log_after) | IED-side QueryLogAfter | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_log_by_time`](api-07-log-file.md#fn-iec_log_by_time) | IED-side QueryLogByTime | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_log_clear`](api-07-log-file.md#fn-iec_log_clear) | IED-side initializeJournal | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_log_names`](api-07-log-file.md#fn-iec_log_names) | In-process log names, one per line | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_file_add`](api-07-log-file.md#fn-iec_file_add) | Add one in-process file copy to the model | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_file_get`](api-07-log-file.md#fn-iec_file_get) | Get in-process file content and length by file name | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_file_delete`](api-07-log-file.md#fn-iec_file_delete) | Delete an in-process file from the model | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_file_rename`](api-07-log-file.md#fn-iec_file_rename) | Rename an in-process file (from old name, to new name) | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_file_count`](api-07-log-file.md#fn-iec_file_count) | Number of in-process files | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_file_name`](api-07-log-file.md#fn-iec_file_name) | In-process file name at index | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_file_dir`](api-07-log-file.md#fn-iec_file_dir) | In-process file directory, one file name per line | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_file_attr`](api-07-log-file.md#fn-iec_file_attr) | Read file length and lastModified | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_file_obtain`](api-07-log-file.md#fn-iec_file_obtain) | IED-side ObtainFile; the source must already be in this process | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_model_set_file_chunk`](api-07-log-file.md#fn-iec_model_set_file_chunk) | Set the FileRead chunk limit; 0 restores 4096 | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_model_file_chunk`](api-07-log-file.md#fn-iec_model_file_chunk) | Current FileRead chunk length | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_model_set_obtain_queue`](api-07-log-file.md#fn-iec_model_set_obtain_queue) | Whether ObtainFile queues when busy | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_model_obtain_queue`](api-07-log-file.md#fn-iec_model_obtain_queue) | Whether ObtainFile queueing is on | [In-process logs and files](api-07-log-file.md#api-7) |
| [`iec_runtime_tick`](api-08-server.md#fn-iec_runtime_tick) | Advance control timeouts, report periods, and GOOSE retransmission | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_create`](api-08-server.md#fn-iec_server_create) | Create an MMS server from the model; returns NULL on failure | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_destroy`](api-08-server.md#fn-iec_server_destroy) | Close the listen socket and free the server | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_listen`](api-08-server.md#fn-iec_server_listen) | Bind IP/port and start listening; port 0 lets the system assign | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_port`](api-08-server.md#fn-iec_server_port) | Read the actual listen port | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_set_keepalive`](api-08-server.md#fn-iec_server_set_keepalive) | Set server TCP keepalive; idle_s of 0 disables | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_set_tls`](api-08-server.md#fn-iec_server_set_tls) | Server performs an encrypted handshake before PDU transfer | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_set_tls_ca`](api-08-server.md#fn-iec_server_set_tls_ca) | Mutual TLS: require a client certificate during the handshake | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_set_password`](api-08-server.md#fn-iec_server_set_password) | Set the server ACSE password; empty string means no authentication | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_set_acse_cert`](api-08-server.md#fn-iec_server_set_acse_cert) | IEC 62351-4: server ACSE certificate | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_poll`](api-08-server.md#fn-iec_server_poll) | Handle socket events once on the calling thread; timeout_ms of 0 scans once | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_set_nonblock`](api-08-server.md#fn-iec_server_set_nonblock) | Server sockets receive without blocking; default off | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_nonblock`](api-08-server.md#fn-iec_server_nonblock) | Whether the server receives without blocking | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_abort`](api-08-server.md#fn-iec_server_abort) | Server-initiated Abort of associated connections | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_request_stop`](api-08-server.md#fn-iec_server_request_stop) | Request the poll loop to stop | [Runtime and server](api-08-server.md#api-8) |
| [`iec_server_running`](api-08-server.md#fn-iec_server_running) | Whether the server is still running | [Runtime and server](api-08-server.md#api-8) |
| [`iec_client_create`](api-09-client-connect.md#fn-iec_client_create) | Create an MMS client; returns NULL on failure | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_destroy`](api-09-client-connect.md#fn-iec_client_destroy) | Close the connection and free the client | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_connect`](api-09-client-connect.md#fn-iec_client_connect) | Complete TCP, COTP, and MMS association | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_connect_tls`](api-09-client-connect.md#fn-iec_client_connect_tls) | Perform an encrypted handshake, then complete association | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_set_tls`](api-09-client-connect.md#fn-iec_client_set_tls) | Set the client certificate sent later by connect_tls | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_set_keepalive`](api-09-client-connect.md#fn-iec_client_set_keepalive) | Set client TCP keepalive, same parameters as the server | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_set_password`](api-09-client-connect.md#fn-iec_client_set_password) | Write the authentication password into the association request | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_set_acse_cert`](api-09-client-connect.md#fn-iec_client_set_acse_cert) | IEC 62351-4: client ACSE certificate | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_max_pdu`](api-09-client-connect.md#fn-iec_client_max_pdu) | MMS PDU limit negotiated at association | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_outstanding`](api-09-client-connect.md#fn-iec_client_outstanding) | Outstanding confirmed-request limit negotiated at association | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_read_n`](api-09-client-connect.md#fn-iec_client_read_n) | Read several MMS variables at once; each member Data is laid out in dst in order; any failure fails the whole call | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_write_n`](api-09-client-connect.md#fn-iec_client_write_n) | Write several MMS variables at once | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_read_alt`](api-09-client-connect.md#fn-iec_client_read_alt) | Read an array element or structure member with AlternateAccess | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_write_alt`](api-09-client-connect.md#fn-iec_client_write_alt) | Write an array element or structure member with AlternateAccess | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_read_report`](api-09-client-connect.md#fn-iec_client_read_report) | Read one information report sent unsolicited by the server | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_close`](api-09-client-connect.md#fn-iec_client_close) | Close the connection without freeing the client object | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_cancel`](api-09-client-connect.md#fn-iec_client_cancel) | Cancel the most recent unfinished confirmed request; the connection remains usable | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_abort`](api-09-client-connect.md#fn-iec_client_abort) | Force-abort the association; after success, no further requests are sent | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_release`](api-09-client-connect.md#fn-iec_client_release) | End the association normally; after success, no further requests are sent | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_last_error`](api-09-client-connect.md#fn-iec_client_last_error) | Most recent client error text; empty string when there is no error | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_set_nonblock`](api-09-client-connect.md#fn-iec_client_set_nonblock) | Client sockets receive without blocking; default off | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_nonblock`](api-09-client-connect.md#fn-iec_client_nonblock) | Whether the client receives without blocking | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_poll`](api-09-client-connect.md#fn-iec_client_poll) | Scan the socket once in non-blocking mode | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_read_bool`](api-10-client-rw.md#fn-iec_client_read_bool) | Read an MMS Boolean leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_bool`](api-10-client-rw.md#fn-iec_client_write_bool) | Write an MMS Boolean leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_float`](api-10-client-rw.md#fn-iec_client_read_float) | Read an MMS floating-point leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_float`](api-10-client-rw.md#fn-iec_client_write_float) | Write an MMS floating-point leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_double`](api-10-client-rw.md#fn-iec_client_read_double) | Read an MMS FLOAT64 leaf; 32-bit float is promoted to double | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_double`](api-10-client-rw.md#fn-iec_client_write_double) | Write an MMS FLOAT64 leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_uint`](api-10-client-rw.md#fn-iec_client_read_uint) | Read an MMS unsigned integer leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_uint`](api-10-client-rw.md#fn-iec_client_write_uint) | Write an MMS unsigned integer leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_uint64`](api-10-client-rw.md#fn-iec_client_read_uint64) | Read INT64U; a shorter Unsigned is promoted to uint64 | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_uint64`](api-10-client-rw.md#fn-iec_client_write_uint64) | Write INT64U; a value beyond uint32 written to an INT32U leaf is rejected | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_uint128`](api-10-client-rw.md#fn-iec_client_read_uint128) | Read INT128U; a shorter Unsigned is zero-extended to 16 bytes | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_uint128`](api-10-client-rw.md#fn-iec_client_write_uint128) | Write INT128U; a value wider than the target leaf is rejected | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_int`](api-10-client-rw.md#fn-iec_client_read_int) | Read an MMS signed integer leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_int`](api-10-client-rw.md#fn-iec_client_write_int) | Write an MMS signed integer leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_int64`](api-10-client-rw.md#fn-iec_client_read_int64) | Read INT64; a shorter INTEGER is promoted to int64 | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_int64`](api-10-client-rw.md#fn-iec_client_write_int64) | Write INT64; a value beyond int32 written to an INT32 leaf is rejected | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_int128`](api-10-client-rw.md#fn-iec_client_read_int128) | Read INT128; a shorter INTEGER is sign-extended to 16 bytes | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_int128`](api-10-client-rw.md#fn-iec_client_write_int128) | Write INT128; a value wider than the target leaf is rejected | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_control`](api-10-client-rw.md#fn-iec_client_write_control) | Write a control structure (control value, origin, sequence number, timestamp, test, check) | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_select`](api-10-client-rw.md#fn-iec_client_select) | Normal select: read the selected object reference; empty reference means select failed | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_select_with_value`](api-10-client-rw.md#fn-iec_client_select_with_value) | Select with value: write the control value into the select structure | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_operate`](api-10-client-rw.md#fn-iec_client_operate) | Operate control: write the operate structure and change process state | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_control_cancel`](api-10-client-rw.md#fn-iec_client_control_cancel) | Cancel control: release the current select | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_control_tm`](api-10-client-rw.md#fn-iec_client_write_control_tm) | Timed control: write a control structure with an operate time; state changes only at that time | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_time_operate`](api-10-client-rw.md#fn-iec_client_time_operate) | Timed operate: switch to the operate structure, then write the operate time; state changes only at that time | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_control_note`](api-10-client-rw.md#fn-iec_client_control_note) | Take the failure cause or success-termination notice piggybacked on the latest control | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_parse_control_note`](api-10-client-rw.md#fn-iec_parse_control_note) | Decode a control information report: failure cause or success-termination notice | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_parse_control_note`](api-10-client-rw.md#fn-iec_client_parse_control_note) | Decode this client's most recent control information report | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_bitstr`](api-10-client-rw.md#fn-iec_client_read_bitstr) | Read an MMS bit-string leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_bitstr`](api-10-client-rw.md#fn-iec_client_write_bitstr) | Write an MMS bit-string leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_bitstr_bytes`](api-10-client-rw.md#fn-iec_client_read_bitstr_bytes) | Read an MMS bit string of any length into a byte buffer | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_bitstr_bytes`](api-10-client-rw.md#fn-iec_client_write_bitstr_bytes) | Write an MMS bit string of any length | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_vis`](api-10-client-rw.md#fn-iec_client_read_vis) | Read an MMS VisibleString leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_vis`](api-10-client-rw.md#fn-iec_client_write_vis) | Write an MMS VisibleString leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_set_vis_cap`](api-10-client-rw.md#fn-iec_client_set_vis_cap) | Record a visible-string cap used before write | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_vis_cap`](api-10-client-rw.md#fn-iec_client_vis_cap) | Recorded visible-string cap | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_utf8`](api-10-client-rw.md#fn-iec_client_read_utf8) | Read Unicode255; VisibleString is accepted as UTF-8 text | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_utf8`](api-10-client-rw.md#fn-iec_client_write_utf8) | Write Unicode255, encoded as MMSString (0x90) | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_octets`](api-10-client-rw.md#fn-iec_client_write_octets) | Write an octet leaf, commonly used for a report entry id | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_octets`](api-10-client-rw.md#fn-iec_client_read_octets) | Read an MMS octet leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_read_utc`](api-10-client-rw.md#fn-iec_client_read_utc) | Read an MMS 8-byte UTC leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_write_utc`](api-10-client-rw.md#fn-iec_client_write_utc) | Write an MMS 8-byte UTC leaf | [Client leaf read/write and control](api-10-client-rw.md#api-10) |
| [`iec_client_name_count`](api-11-client-dir.md#fn-iec_client_name_count) | Number of named variables under that domain | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_names`](api-11-client-dir.md#fn-iec_client_names) | List named variables, control-block names, and current-edition attributes under that domain | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_names_of`](api-11-client-dir.md#fn-iec_client_names_of) | List names by object class | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_directory`](api-11-client-dir.md#fn-iec_client_directory) | List the server directory (logical devices, files, and so on; kind is a directory class) | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_server_dir`](api-11-client-dir.md#fn-iec_client_server_dir) | List logical-device names on the server | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_identify`](api-11-client-dir.md#fn-iec_client_identify) | Read the peer Identify: vendor, model, revision | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_status`](api-11-client-dir.md#fn-iec_client_status) | Read server status: logical status 0 allows changes; physical status 0 means running | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_data_def`](api-11-client-dir.md#fn-iec_client_data_def) | Read data definition: kind written as bool, int, struct, and so on | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_ln_dir`](api-11-client-dir.md#fn-iec_client_ln_dir) | List logical-node names under that logical device; fails without truncation if the buffer is too small | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_ln_objects`](api-11-client-dir.md#fn-iec_client_ln_objects) | List names under that logical node by object class (reports, data sets, and so on) | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_data_dir`](api-11-client-dir.md#fn-iec_client_data_dir) | List data-attribute names under a data object | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_all_cb`](api-11-client-dir.md#fn-iec_client_all_cb) | List names of every control-block kind under that logical node | [Client directory](api-11-client-dir.md#api-11) |
| [`iec_client_dataset_names`](api-12-client-dataset.md#fn-iec_client_dataset_names) | List data-set names under that domain | [Client data sets](api-12-client-dataset.md#api-12) |
| [`iec_client_read_dataset`](api-12-client-dataset.md#fn-iec_client_read_dataset) | Read current values of data-set members | [Client data sets](api-12-client-dataset.md#api-12) |
| [`iec_client_dataset_dir`](api-12-client-dataset.md#fn-iec_client_dataset_dir) | List data-set member names | [Client data sets](api-12-client-dataset.md#api-12) |
| [`iec_client_create_dataset`](api-12-client-dataset.md#fn-iec_client_create_dataset) | Create a data set | [Client data sets](api-12-client-dataset.md#api-12) |
| [`iec_client_write_dataset`](api-12-client-dataset.md#fn-iec_client_write_dataset) | Write current values of data-set members | [Client data sets](api-12-client-dataset.md#api-12) |
| [`iec_client_delete_dataset`](api-12-client-dataset.md#fn-iec_client_delete_dataset) | Delete a data set | [Client data sets](api-12-client-dataset.md#api-12) |
| [`iec_client_file_open`](api-13-client-file.md#fn-iec_client_file_open) | Open a remote file; write out the handle and length | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_file_read`](api-13-client-file.md#fn-iec_client_file_read) | Read one block of remote file content by handle | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_file_close`](api-13-client-file.md#fn-iec_client_file_close) | Close a remote file handle | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_file_delete`](api-13-client-file.md#fn-iec_client_file_delete) | Delete a remote file | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_file_rename`](api-13-client-file.md#fn-iec_client_file_rename) | Rename a remote file | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_file_dir`](api-13-client-file.md#fn-iec_client_file_dir) | List remote file names | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_file_attr`](api-13-client-file.md#fn-iec_client_file_attr) | Read remote file length and last-modified time | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_file_obtain`](api-13-client-file.md#fn-iec_client_file_obtain) | Pull a source file to a target name on the server (peer fetches, or in-process copy) | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_file_add`](api-13-client-file.md#fn-iec_client_file_add) | Prepare a file on the client side for the peer to pull | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_set_file_chunk`](api-13-client-file.md#fn-iec_client_set_file_chunk) | Set the FileRead chunk size used when this client serves files | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_file_chunk`](api-13-client-file.md#fn-iec_client_file_chunk) | Read the FileRead chunk size used when this client serves files | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_file_get`](api-15-client-log.md#fn-iec_client_file_get) | GetFile: open, read, and close in sequence, writing the content to a buffer | [Client files](api-13-client-file.md#api-13) |
| [`iec_client_get_rcb`](api-14-client-cb.md#fn-iec_client_get_rcb) | Read current attributes of a buffered or unbuffered report control block; any item failing fails the whole call | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_get_gocb`](api-14-client-cb.md#fn-iec_client_get_gocb) | Read current attributes of a GOOSE control block | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_get_svcb`](api-14-client-cb.md#fn-iec_client_get_svcb) | Read current attributes of a multicast or unicast sampled-value control block | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_get_sgcb`](api-14-client-cb.md#fn-iec_client_get_sgcb) | Read current attributes of a setting-group control block | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_sg_select_active`](api-14-client-cb.md#fn-iec_client_sg_select_active) | Switch the currently active setting group; group numbers start at 1 | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_sg_select_edit`](api-14-client-cb.md#fn-iec_client_sg_select_edit) | Select the setting group to edit; group numbers start at 1 | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_sg_confirm`](api-14-client-cb.md#fn-iec_client_sg_confirm) | Confirm the edit group; new settings are read only after switching to the active group | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_get_lcb`](api-14-client-cb.md#fn-iec_client_get_lcb) | Read current attributes of a log control block | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_cb_enable`](api-14-client-cb.md#fn-iec_client_cb_enable) | Enable or disable a control block: report sending, GOOSE publication, sampled-value publication, logging | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_cb_enabled`](api-14-client-cb.md#fn-iec_client_cb_enabled) | Read whether the control block is currently enabled (0 off, 1 on) | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_report_gi`](api-14-client-cb.md#fn-iec_client_report_gi) | Issue a general interrogation on that report; the current data set is sent immediately | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_report_purge`](api-14-client-cb.md#fn-iec_client_report_purge) | Clear buffered entries of a buffered report; unbuffered reports have no such item. Fails while RptEna is true | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_report_sync`](api-14-client-cb.md#fn-iec_client_report_sync) | Align the buffer by entry id: drop buffered reports whose number is not greater than id; unbuffered reports have no such item. Fails while RptEna is true | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_report_optflds`](api-14-client-cb.md#fn-iec_client_report_optflds) | Set report optional fields (whether to include sequence number, timestamp, data-set name, and so on; 10 bits); cannot change while the report is enabled | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_report_trgops`](api-14-client-cb.md#fn-iec_client_report_trgops) | Set report trigger options (data change, quality change, GI, and so on; 6 bits); cannot change while the report is enabled | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_report_buftm`](api-14-client-cb.md#fn-iec_client_report_buftm) | Set report buffer time (milliseconds; send when it expires); cannot change while the report is enabled | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_report_intgpd`](api-14-client-cb.md#fn-iec_client_report_intgpd) | Set report integrity period (milliseconds; send full data when it expires; 0 means do not send periodically); cannot change while the report is enabled | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_report_rptid`](api-14-client-cb.md#fn-iec_client_report_rptid) | Set the report identifier string; cannot change while the report is enabled | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_report_datset`](api-14-client-cb.md#fn-iec_client_report_datset) | Set the data set associated with the report; cannot change while the report is enabled | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_gocb_mintime`](api-14-client-cb.md#fn-iec_client_gocb_mintime) | Set GOOSE minimum retransmission interval after an event (milliseconds); cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_gocb_maxtime`](api-14-client-cb.md#fn-iec_client_gocb_maxtime) | Set GOOSE heartbeat retransmission interval after the stream is stable (milliseconds); cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_gocb_goid`](api-14-client-cb.md#fn-iec_client_gocb_goid) | Set the GOOSE application identifier; cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_gocb_datset`](api-14-client-cb.md#fn-iec_client_gocb_datset) | Set the data set associated with GOOSE; cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_gocb_fixed`](api-14-client-cb.md#fn-iec_client_gocb_fixed) | Set whether integers in GOOSE PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_smprate`](api-14-client-cb.md#fn-iec_client_svcb_smprate) | Set the sample rate; cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_svid`](api-14-client-cb.md#fn-iec_client_svcb_svid) | Set the multicast/unicast sample identifier; cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_smpmod`](api-14-client-cb.md#fn-iec_client_svcb_smpmod) | Set sample mode (per cycle, per second, and so on); edition 1 has no such item; cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_smpsynch`](api-14-client-cb.md#fn-iec_client_svcb_smpsynch) | Set sample synchronization: 0 not synchronized, 1 local, 2 global; cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_noasdu`](api-14-client-cb.md#fn-iec_client_svcb_noasdu) | Set how many sample blocks one Ethernet frame carries (1–255); cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_optflds`](api-14-client-cb.md#fn-iec_client_svcb_optflds) | Set sampled-value optional fields (timestamp, sample rate, and so on; 8 bits); cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_fixed`](api-14-client-cb.md#fn-iec_client_svcb_fixed) | Set whether integers in sampled-value PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_svcb_datset`](api-14-client-cb.md#fn-iec_client_svcb_datset) | Set the data set associated with sampled values; cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_trgops`](api-14-client-cb.md#fn-iec_client_lcb_trgops) | Set log trigger options (data change, and so on; 6 bits); cannot change while logging | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_intgpd`](api-14-client-cb.md#fn-iec_client_lcb_intgpd) | Set log integrity period (milliseconds; 0 means do not log periodically); cannot change while logging | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_buftm`](api-14-client-cb.md#fn-iec_client_lcb_buftm) | Set log buffer time (milliseconds); cannot change while logging | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_datset`](api-14-client-cb.md#fn-iec_client_lcb_datset) | Set the data set associated with the log; cannot change while logging | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_logref`](api-14-client-cb.md#fn-iec_client_lcb_logref) | Set the log reference (which log to write); empty string fails; cannot change while logging | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_lcb_optflds`](api-14-client-cb.md#fn-iec_client_lcb_optflds) | Set which optional fields log entries carry (sequence number, timestamp, and so on; 8 bits); cannot change while logging | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_cb_reserve`](api-14-client-cb.md#fn-iec_client_cb_reserve) | Reserve a control block: unbuffered report/unicast sampled values write 0 or 1; buffered report/setting group write remaining seconds, 0 releases | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_cb_reserved`](api-14-client-cb.md#fn-iec_client_cb_reserved) | Read reservation state: unbuffered report/unicast sampled values are 0 or 1; buffered report/setting group are remaining seconds, exclusive is -1 | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_read_phyaddr`](api-14-client-cb.md#fn-iec_client_read_phyaddr) | Read GOOSE/sampled-value destination address (MAC, priority, VLAN, application id) | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_write_phyaddr`](api-14-client-cb.md#fn-iec_client_write_phyaddr) | Write GOOSE/sampled-value destination address; PRIORITY 0–7, VLAN-ID 0–4095; cannot change while publishing | [Client control blocks](api-14-client-cb.md#api-14) |
| [`iec_client_log_read`](api-15-client-log.md#fn-iec_client_log_read) | Read all entries of a specified log into buf | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_log_vars`](api-15-client-log.md#fn-iec_client_log_vars) | Read Journal variable MMS Data of log entries | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_log_after`](api-15-client-log.md#fn-iec_client_log_after) | Read only log entries after a specified entry id | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_log_by_time`](api-15-client-log.md#fn-iec_client_log_by_time) | Read log entries by start and end time | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_log_clear`](api-15-client-log.md#fn-iec_client_log_clear) | Clear a specified log | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_log_status`](api-15-client-log.md#fn-iec_client_log_status) | Read the current log entry count | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_log_names`](api-15-client-log.md#fn-iec_client_log_names) | List log names on the server | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_read_all`](api-15-client-log.md#fn-iec_client_read_all) | Read current values of data objects under that logical node (excluding control blocks) | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_ds_ref`](api-15-client-log.md#fn-iec_client_ds_ref) | Read member name at index of the data set attached to a control block; fails without truncation if the buffer is too small | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_ds_element`](api-15-client-log.md#fn-iec_client_ds_element) | Look up a member's index in the data set, starting at 0 | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_goose_ref`](api-15-client-log.md#fn-iec_client_goose_ref) | Read member name at index of the data set attached to GOOSE | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_goose_element`](api-15-client-log.md#fn-iec_client_goose_element) | Look up a member's index in the GOOSE data set | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_sv_ref`](api-15-client-log.md#fn-iec_client_sv_ref) | Read member name at index of the data set attached to sampled values | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_sv_element`](api-15-client-log.md#fn-iec_client_sv_element) | Look up a member's index in the sampled-value data set | [Client logs and references](api-15-client-log.md#api-15) |
| [`iec_client_all_cb_values`](api-15-client-log.md#fn-iec_client_all_cb_values) | GetAllCBValues: read current MMS Data per control block (RptEna/GoEna/SvEna, and so on), laid out in dst in order. | [Client](api-15-client-log.md#api-15) |
| [`iec_client_cancel_invoke`](api-15-client-log.md#fn-iec_client_cancel_invoke) | Cancel an unfinished confirmed request of a specified invoke. Fails if already finished or missing. | [Client](api-15-client-log.md#api-15) |
| [`iec_client_data_def_text`](api-15-client-log.md#fn-iec_client_data_def_text) | GetDataDefinition nested text, such as struct{stVal:bool,q:bitstr} or array[4]:float. | [Client](api-15-client-log.md#api-15) |
| [`iec_client_edition`](api-15-client-log.md#fn-iec_client_edition) | Read the communication-edition number of the current client session | [Client](api-15-client-log.md#api-15) |
| [`iec_client_edition_name`](api-15-client-log.md#fn-iec_client_edition_name) | Read the communication-edition short name of the current client session | [Client](api-15-client-log.md#api-15) |
| [`iec_client_last_invoke`](api-15-client-log.md#fn-iec_client_last_invoke) | invokeID of the most recently sent confirmed request. 0 if no confirmed request has been sent yet. | [Client](api-15-client-log.md#api-15) |
| [`iec_client_set_nonblock`](api-09-client-connect.md#fn-iec_client_set_nonblock) | Client sockets receive without blocking; default off | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_nonblock`](api-09-client-connect.md#fn-iec_client_nonblock) | Whether the client receives without blocking | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_poll`](api-09-client-connect.md#fn-iec_client_poll) | Scan the socket once in non-blocking mode | [Client connection](api-09-client-connect.md#api-9) |
| [`iec_client_parse_report`](api-15-client-log.md#fn-iec_client_parse_report) | Read one received report and split it by optional fields. out/data may both be NULL. | [Client](api-15-client-log.md#api-15) |
| [`iec_client_post_read`](api-15-client-log.md#fn-iec_client_post_read) | Send a read request without receiving the response; occupies one outstanding slot. | [Client](api-15-client-log.md#api-15) |
| [`iec_client_post_write`](api-15-client-log.md#fn-iec_client_post_write) | Send a write request without receiving the response; occupies one outstanding slot. | [Client](api-15-client-log.md#api-15) |
| [`iec_client_set_edition`](api-15-client-log.md#fn-iec_client_set_edition) | 61850 edition of the peer IED. Default is the latest edition Ed2.2 (IEC_EDITION_LATEST). The full 8-1/9-2 set is not backward compatible; an Ed1 IED must set_ed | [Client](api-15-client-log.md#api-15) |
| [`iec_client_set_osi`](api-15-client-log.md#fn-iec_client_set_osi) | 8-1 OSI selectors. tsel/ssel/psel are hex such as 0001; ap_title such as 1,3,9999,23; ae_qual less than 0 means omit. | [Client](api-15-client-log.md#api-15) |
| [`iec_client_wait_mms`](api-15-client-log.md#fn-iec_client_wait_mms) | Receive one MMS PDU (used with post_read / post_write). | [Client](api-15-client-log.md#api-15) |
| [`iec_client_write_control_cmd`](api-15-client-log.md#fn-iec_client_write_control_cmd) | Write Oper/SBOw/Cancel from IecCtlCmd: ctlVal may be Boolean, double-point, integer, or float; origin is included. orCat may only be 0 through 8, orIdent at most 64, Check only two bits, double-point ctlVal only 0 through 3. | [Client](api-15-client-log.md#api-15) |
| [`iec_control_select_value`](api-15-client-log.md#fn-iec_control_select_value) | SelectWithValue: select first, then record ctlVal, ctlNum, and Test | [Control and setting groups](api-04-control-sg.md#api-4) |
| [`iec_edition_allows`](api-15-client-log.md#fn-iec_edition_allows) | Returns non-zero when edition is 0 (compat) or greater than or equal to need. need uses IEC_EDITION_2 / 2_1, and so on. | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_feat_name`](api-15-client-log.md#fn-iec_edition_feat_name) | Feature short name, such as ResvTms. Unknown returns an empty string. | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_features`](api-15-client-log.md#fn-iec_edition_features) | Implemented capability list for that edition, comma-separated. Static string; do not free. | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_from_scl`](api-15-client-log.md#fn-iec_edition_from_scl) | Infer from SCL root version/revision/release (do not pass the Header document version here). version/revision/releas | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_has`](api-15-client-log.md#fn-iec_edition_has) | Whether that edition has feat (IEC_FEAT_*). compat(0) is treated as having every implemented capability. | [Library info and time](api-01-library.md#api-1) |
| [`iec_edition_ns`](api-15-client-log.md#fn-iec_edition_ns) | SCL namespace label, such as IEC 61850-6:2007B4. Unknown returns an empty string. Do not free. | [Library info and time](api-01-library.md#api-1) |
| [`iec_eth_92hdr`](api-15-client-log.md#fn-iec_eth_92hdr) | Read APPID and the reserved1 simulation bit from a 9-2 header. Fails if source MAC multicast or length is wrong. Unsigned frames keep the original Reserved1/Reserved2 rules; a 62351-6 extension is checked with CRC. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_eth_apdu`](api-15-client-log.md#fn-iec_eth_apdu) | Build an Ethernet frame: destination/source MAC, optional VLAN, EtherType, 9-2 header (APPID, length, reserved1 simulation bit). Returns 0 if it does not fit. frame out | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_eth_apdu_body`](api-15-client-log.md#fn-iec_eth_apdu_body) | Skip the Ethernet header and the 8-byte 9-2 header to get the APDU. etype is IEC_ETH_GOOSE or IEC_ETH_SV. Fails if length or reserved is wrong. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_eth_apdu_qinq`](api-15-client-log.md#fn-iec_eth_apdu_qinq) | Same as above; when vlan_outer is non-zero, tag the outer 802.1Q first, then the inner (QinQ). | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_eth_find`](api-15-client-log.md#fn-iec_eth_find) | Skip MAC and one or two 802.1Q tags (QinQ), then check EtherType. *off points at APPID in the 9-2 header. Returns -1 if the type does not match. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_eth_macs`](api-15-client-log.md#fn-iec_eth_macs) | Extract destination/source MAC (first 12 bytes of the frame). dst/src may be NULL. Returns -1 if the frame is shorter than 12 bytes. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_eth_tci`](api-15-client-log.md#fn-iec_eth_tci) | Parse the full TCI of up to two 802.1Q layers (PCP 3 bits + DEI 1 bit + VID 12 bits). Missing layers write 0 to the matching output. Returns tag count 0–2; failure  | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_eth_vlans`](api-15-client-log.md#fn-iec_eth_vlans) | Parse one or two 802.1Q layers. Returns tag count 0–2; failure -1. outer is the first-layer VLAN-ID (QinQ outer); inner is the second layer; with only one layer inne | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_fixed`](api-15-client-log.md#fn-iec_goose_fixed) | Whether encoding is currently fixed-length. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_set_qinq`](api-15-client-log.md#fn-iec_goose_set_qinq) | Turn QinQ dual-layer VLAN on or off for that GOOSE control block | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_goose_qinq`](api-15-client-log.md#fn-iec_goose_qinq) | Read GOOSE QinQ outer VLAN-ID. 0 when only one layer is tagged. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_qinq`](api-15-client-log.md#fn-iec_sv_qinq) | Read sampled-value QinQ outer VLAN-ID. 0 when only one layer is tagged. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_log_level`](api-15-client-log.md#fn-iec_log_level) | Read the current log level | [Library info and time](api-01-library.md#api-1) |
| [`iec_log_level_name`](api-15-client-log.md#fn-iec_log_level_name) | Map a log-level number to a short name | [Library info and time](api-01-library.md#api-1) |
| [`iec_model_ap_name`](api-15-client-log.md#fn-iec_model_ap_name) | Read the SCL AccessPoint name | [Model](api-02-model.md#api-2) |
| [`iec_model_edition`](api-15-client-log.md#fn-iec_model_edition) | Read the current model communication-edition number | [Model](api-02-model.md#api-2) |
| [`iec_model_edition_name`](api-15-client-log.md#fn-iec_model_edition_name) | Short name Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat. Do not free. | [Model](api-02-model.md#api-2) |
| [`iec_model_ied_name`](api-15-client-log.md#fn-iec_model_ied_name) | SCL IED name and AccessPoint name. Empty string when no model is loaded. | [Model](api-02-model.md#api-2) |
| [`iec_model_ip`](api-15-client-log.md#fn-iec_model_ip) | Read ConnectedAP IPv4. Empty string if never written. Fails without truncation if the buffer is too small. | [Model](api-02-model.md#api-2) |
| [`iec_model_ip_subnet`](api-15-client-log.md#fn-iec_model_ip_subnet) | Read ConnectedAP IP-SUBNET. | [Model](api-02-model.md#api-2) |
| [`iec_model_ip_gateway`](api-15-client-log.md#fn-iec_model_ip_gateway) | Read ConnectedAP IP-GATEWAY. | [Model](api-02-model.md#api-2) |
| [`iec_model_ipv6`](api-15-client-log.md#fn-iec_model_ipv6) | Read ConnectedAP IPv6. Empty string if never written. | [Model](api-02-model.md#api-2) |
| [`iec_model_ipv6_subnet`](api-15-client-log.md#fn-iec_model_ipv6_subnet) | Read ConnectedAP IPv6-SUBNET. | [Model](api-02-model.md#api-2) |
| [`iec_model_ipv6_gateway`](api-15-client-log.md#fn-iec_model_ipv6_gateway) | Read ConnectedAP IPv6-GATEWAY. | [Model](api-02-model.md#api-2) |
| [`iec_model_mms_port`](api-15-client-log.md#fn-iec_model_mms_port) | Read MMS-Port or IP-TCP-PORT. Returns 102 if never written. | [Model](api-02-model.md#api-2) |
| [`iec_model_server_timeout`](api-15-client-log.md#fn-iec_model_server_timeout) | Read Server timeout in seconds. 0 when no Server is loaded | [Model](api-02-model.md#api-2) |
| [`iec_model_auth`](api-15-client-log.md#fn-iec_model_auth) | Read Server Authentication bits, see IEC_AUTH_*. | [Model](api-02-model.md#api-2) |
| [`iec_model_services`](api-15-client-log.md#fn-iec_model_services) | Read SCL Services capability bits, see IEC_SVC_*. IEC_SVC_ALL when Services is omitted. | [Model](api-02-model.md#api-2) |
| [`iec_model_set_to_ro`](api-15-client-log.md#fn-iec_model_set_to_ro) | Read ValueHandling setToRO | [Model](api-02-model.md#api-2) |
| [`iec_model_assoc_max`](api-15-client-log.md#fn-iec_model_assoc_max) | Read DynAssociation max. 0xffffffff when omitted | [Model](api-02-model.md#api-2) |
| [`iec_model_physconn`](api-15-client-log.md#fn-iec_model_physconn) | Read type/Plug/Cable/Port of the first PhysConn of ConnectedAP. | [Model](api-02-model.md#api-2) |
| [`iec_model_ld_mod`](api-15-client-log.md#fn-iec_model_ld_mod) | Logical-device LLN0.Mod.stVal. Default follows the same rules as Beh; returns 1 if not found. | [Model](api-02-model.md#api-2) |
| [`iec_model_scl_edition`](api-15-client-log.md#fn-iec_model_scl_edition) | Effective communication edition, see IEC_EDITION_* (1=Ed1, 2=Ed2, 21=Ed2.1, 22=Ed2.2=latest). When SCL is loaded, from root version/r | [Model](api-02-model.md#api-2) |
| [`iec_model_scl_ns_release`](api-15-client-log.md#fn-iec_model_scl_ns_release) | Read SCL root release | [Model](api-02-model.md#api-2) |
| [`iec_model_scl_ns_revision`](api-15-client-log.md#fn-iec_model_scl_ns_revision) | Read SCL root revision | [Model](api-02-model.md#api-2) |
| [`iec_model_scl_ns_version`](api-15-client-log.md#fn-iec_model_scl_ns_version) | Schema on the SCL root, such as 2007 / B / 4. Distinct from the Header document version. May be an empty string. | [Model](api-02-model.md#api-2) |
| [`iec_model_scl_release`](api-15-client-log.md#fn-iec_model_scl_release) | Read Header release | [Model](api-02-model.md#api-2) |
| [`iec_model_scl_revision`](api-15-client-log.md#fn-iec_model_scl_revision) | Read Header revision | [Model](api-02-model.md#api-2) |
| [`iec_model_scl_version`](api-15-client-log.md#fn-iec_model_scl_version) | Header document identifier (engineering-file version), not the SCL schema. May be an empty string. | [Model](api-02-model.md#api-2) |
| [`iec_model_header_id`](api-15-client-log.md#fn-iec_model_header_id) | Read Header@id. Empty string when SCL is not loaded. | [Model](api-02-model.md#api-2) |
| [`iec_model_set_edition`](api-15-client-log.md#fn-iec_model_set_edition) | Override communication behaviour by IEC_EDITION_* or short name. Still changeable after the model is loaded. | [Model](api-02-model.md#api-2) |
| [`iec_model_sim_active`](api-15-client-log.md#fn-iec_model_sim_active) | Whether Ed2 simulation is actually in effect (edition allows it and it is turned on). Always 0 on Ed1. | [Model](api-02-model.md#api-2) |
| [`iec_node_get_double`](api-15-client-log.md#fn-iec_node_get_double) | Read a FLOAT64 leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_int64`](api-15-client-log.md#fn-iec_node_get_int64) | Read a 64-bit signed integer leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_octet`](api-15-client-log.md#fn-iec_node_get_octet) | Read an octet leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_uint`](api-15-client-log.md#fn-iec_node_get_uint) | Read an unsigned integer leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_uint64`](api-15-client-log.md#fn-iec_node_get_uint64) | Read a 64-bit unsigned integer leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_get_utc`](api-15-client-log.md#fn-iec_node_get_utc) | Read a UTC or BinaryTime leaf | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_double`](api-15-client-log.md#fn-iec_node_set_double) | FLOAT64. Stored as float when the leaf is not 64-bit. | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_int64`](api-15-client-log.md#fn-iec_node_set_int64) | INT64. When the leaf is not 64-bit, the value must fit in int32. | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_octet`](api-15-client-log.md#fn-iec_node_set_octet) | Octet leaf (OctetN, orIdent, Owner). n is the number of bytes written; out_n may be NULL on read. | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_uint`](api-15-client-log.md#fn-iec_node_set_uint) | Unsigned integer. Settings are written into the current active group. | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_uint64`](api-15-client-log.md#fn-iec_node_set_uint64) | INT64U. When the leaf is not 64-bit, the value must fit in uint32. | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_set_utc`](api-15-client-log.md#fn-iec_node_set_utc) | UTC time leaf (Timestamp / EntryTime). Internal 8-byte layout matches iec_time_from_unix; on EntryTime, MMS uses  | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_float`](api-15-client-log.md#fn-iec_node_substitute_float) | Turn floating-point substitution on or off | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_int`](api-15-client-log.md#fn-iec_node_substitute_int) | Turn integer substitution on or off | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_uint`](api-15-client-log.md#fn-iec_node_substitute_uint) | Turn unsigned substitution on or off | [Data nodes](api-03-node.md#api-3) |
| [`iec_node_substitute_vis`](api-15-client-log.md#fn-iec_node_substitute_vis) | Turn VisibleString substitution on or off | [Data nodes](api-03-node.md#api-3) |
| [`iec_parse_appid`](api-15-client-log.md#fn-iec_parse_appid) | SCL APPID: four hex digits, optional 0x prefix. Returns -1 on failure. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_parse_mac`](api-15-client-log.md#fn-iec_parse_mac) | SCL MAC-Address: AA-BB-… or colon-separated. Returns -1 on failure. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_report_parse`](api-15-client-log.md#fn-iec_report_parse) | Decode a received report PDU (with MMS wrapper or report structure only). Writes report id, optional fields, segment number, and so on; data writes member data. | [Reports](api-05-report.md#api-5) |
| [`iec_report_set_resv_excl`](api-15-client-log.md#fn-iec_report_set_resv_excl) | Ed2: configure exclusive reservation. When exclusive is non-zero, ResvTms reads as -1, and the client cannot change reservation, RptEna, configuration, GI, PurgeBuf, or EntryID. Turning exclusive off clears the reservation. | [Reports](api-05-report.md#api-5) |
| [`iec_server_conn_count`](api-15-client-log.md#fn-iec_server_conn_count) | Number of accepted MMS connections (including those not yet associated). | [Runtime and MMS server](api-08-server.md#api-8) |
| [`iec_server_set_assoc_hook`](api-15-client-log.md#fn-iec_server_set_assoc_hook) | Association establish/teardown notification. fn NULL cancels. | [Runtime and MMS server](api-08-server.md#api-8) |
| [`iec_server_set_max_conn`](api-15-client-log.md#fn-iec_server_set_max_conn) | Limit on simultaneously accepted MMS connections. n is clamped to 1–IEC_MMS_ASSOC_MAX. Occupied slots are unaffected. | [Runtime and MMS server](api-08-server.md#api-8) |
| [`iec_server_set_osi`](api-15-client-log.md#fn-iec_server_set_osi) | Selectors used in server COTP CC / AARE, stored on the model osi. No need to call again if SCL already filled them. | [Runtime and MMS server](api-08-server.md#api-8) |
| [`iec_set_log_hook`](api-15-client-log.md#fn-iec_set_log_hook) | Install the log hook. fn NULL means the library stops reporting. user is passed through to fn. | [Library info and time](api-01-library.md#api-1) |
| [`iec_set_log_level`](api-15-client-log.md#fn-iec_set_log_level) | Report only records whose level is less than or equal to this value. Default IEC_LOG_INFO. GOOSE/SV hot paths use ERROR only. | [Library info and time](api-01-library.md#api-1) |
| [`iec_sg_get_float`](api-15-client-log.md#fn-iec_sg_get_float) | Read a floating-point value from a specified setting group | [Control and setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_int`](api-15-client-log.md#fn-iec_sg_get_int) | Read an integer value from a specified setting group | [Control and setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_get_uint`](api-15-client-log.md#fn-iec_sg_get_uint) | Read an unsigned value from a specified setting group | [Control and setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_float`](api-15-client-log.md#fn-iec_sg_set_float) | Write a floating-point setting into the edit group | [Control and setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_int`](api-15-client-log.md#fn-iec_sg_set_int) | Write an integer setting into the edit group | [Control and setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_uint`](api-15-client-log.md#fn-iec_sg_set_uint) | Write an unsigned setting into the edit group | [Control and setting groups](api-04-control-sg.md#api-4) |
| [`iec_sg_set_vis`](api-15-client-log.md#fn-iec_sg_set_vis) | Write a VisibleString setting into the edit group | [Control and setting groups](api-04-control-sg.md#api-4) |
| [`iec_sv_capture`](api-15-client-log.md#fn-iec_sv_capture) | Capture the current data set into the sample queue. When noASDU>1, capture several times then publish; each ASDU seqData differs. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_decode_n`](api-15-client-log.md#fn-iec_sv_decode_n) | Decode every ASDU in savPdu (including optional datSet/refrTm/smpRate/smpMod/gmIdentity). max is the asdu array capacity. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_fixed`](api-15-client-log.md#fn-iec_sv_fixed) | Whether that sampled-value control block uses Ed2.1 fixed-length encoding | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_live`](api-15-client-log.md#fn-iec_sv_live) | Subscriber side: the latest frame of that SvCB has not timed out (default 1 second). index starts at 0; out of range returns 0. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_fixed`](api-15-client-log.md#fn-iec_sv_set_fixed) | SV INTEGER fixed length. enable has the same meaning as iec_goose_set_fixed. From Ed2.1, uses 9-2 widths. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_noasdu`](api-15-client-log.md#fn-iec_sv_set_noasdu) | ASDU count noASDU in one published frame, clamped to 1–255. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_opt`](api-15-client-log.md#fn-iec_sv_set_opt) | 9-2 ASDU optional-field bits, see IEC_SVOPT_*. 0 means use the default (common items all on). | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_sv_set_qinq`](api-15-client-log.md#fn-iec_sv_set_qinq) | Outer VLAN (QinQ). outer of 0 means tag only one layer. | [GOOSE / sampled values](api-06-goose-sv.md#api-6) |
| [`iec_time_accuracy`](api-15-client-log.md#fn-iec_time_accuracy) | Read time accuracy (low 5 bits). utc may be NULL; returns 31. | [Library info and time](api-01-library.md#api-1) |
| [`iec_time_not_sync`](api-15-client-log.md#fn-iec_time_not_sync) | Clock-not-synchronized bit. | [Library info and time](api-01-library.md#api-1) |
| [`iec_time_set_quality`](api-15-client-log.md#fn-iec_time_set_quality) | Write UTC byte 8 time quality: leap seconds known, clock failure, not synchronized, accuracy (0–24 valid bits, 31 unspecified). | [Library info and time](api-01-library.md#api-1) |
| [`iec_trk_last`](api-15-client-log.md#fn-iec_trk_last) | Read the most recent service tracking. service is IEC_TRK_NONE if none has been recorded. | [Library info and time](api-01-library.md#api-1) |
| [`iec_watch_refresh`](api-15-client-log.md#fn-iec_watch_refresh) | Ed2 subscription watch: fill St/SimSt/LastStNum/ConfRevNum from GoCBRef/SvCBRef already present in SCL. | [Library info and time](api-01-library.md#api-1) |
