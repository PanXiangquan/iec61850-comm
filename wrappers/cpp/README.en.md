# C++ calls to every public API

[Language](../../README.md) · [中文](README.md) | **English**

After `#include "iec61850.hpp"`, **every** `iec_*` can be called. `iec::Model` / `Server` / `Client` cover load, listen, associate, and common reads/writes; unwrapped APIs still go through `model.get()` / `server.get()` / `client.get()`.

Parameters: [API index](../../docs/en/api-index.md). Enums and structs: [Types](../../docs/en/types.md). Return 0 on success, a negative value on failure. ConfirmedError and DataAccessError map to IEC_ERR_*; see error codes in the types document.

[Back to main README](../../README.en.md#how-each-language-calls-the-library)

## Build

Add `wrappers/cpp` and `include` to the header path and link `libiec61850`. CMake target: `iec61850_demo_cpp`.

## Shared variables (used by the examples below)

```cpp
iec::Model model; iec::Server server(model); iec::Client client;
IecNode *n = model.find("DEMOLD0/GGIO1.Ind1.stVal");
uint8_t buf[4096], utc[8], frame[1500]; size_t nout = 0; int v = 0, cause = 0;
```

## All API calls, grouped by communication role

### Library info, diagnostic log, time

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_set_log_hook` | Install the diagnostic log hook; if fn is empty the library stops reporting | `iec_set_log_hook(fn, NULL)` |
| `iec_set_log_level` | Set the highest log level the library reports; default INFO | `iec_set_log_level(level)` |
| `iec_log_level` | Read the current log level | `iec_log_level()` |
| `iec_log_level_name` | Map a log-level number to a short name | `iec_log_level_name(level)` |
| `iec_version` | Return the library version as a static string; do not free it | `iec_version()` |
| `iec_comm_profiles` | List the 8-1 communication profiles this library implements | `iec_comm_profiles()` |
| `iec_fc_name` | Two-letter functional-constraint name, such as ST | `iec_fc_name(fc)` |
| `iec_kind_name` | Short data-kind name, such as bool | `iec_kind_name(kind)` |
| `iec_strerror` | Map IEC_ERR_* to a short sentence | `iec_strerror(err)` |
| `iec_comm_ready` | Bring-up self-check: edition table, short-name parse, key capability bits | `iec_comm_ready()` |
| `iec_time_now` | Write the current UTC into an 8-byte buffer | `iec_time_now(utc)` |
| `iec_time_from_unix` | Build an 8-byte UTC from Unix seconds and microseconds | `iec_time_from_unix(seconds, usec, not_sync, utc)` |
| `iec_time_to_unix` | Take Unix seconds from an 8-byte UTC | `iec_time_to_unix(utc)` |
| `iec_time_set_quality` | Write UTC byte 8 time quality (leap second, fault, unsynchronized, accuracy) | `iec_time_set_quality(utc, leap, fail, unsync, acc)` |
| `iec_time_accuracy` | Read UTC time accuracy (low 5 bits) | `iec_time_accuracy(utc)` |
| `iec_mono_ms` | Monotonic milliseconds for timeouts and retransmission; wraps around | `iec_mono_ms()` |

### Model / SCL

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_model_create` | Create an empty model; returns NULL on failure | `iec::Model model;  /* constructor is create */`; or `iec_model_create()` |
| `iec_model_destroy` | Free the model and the report buffers, logs, and file copies it owns | `/* destructor */`; or `iec_model_destroy(model.get())` |
| `iec_model_load_file` | Load a model from an SCL file; loads only the first AccessPoint with a Server of the first IED | `model.loadFile(path)`; or `iec_model_load_file(model.get(), path)` |
| `iec_model_load_memory` | Load a model from SCL text in memory | `model.loadMemory(xml, len)`; or `iec_model_load_memory(model.get(), xml, len)` |
| `iec_model_load_file_ied` | Load the named IED and AccessPoint from an SCL file | `model.loadFileIed(path, ied, ap)` |
| `iec_model_load_memory_ied` | Load the named IED and AccessPoint from SCL in memory | `model.loadMemoryIed(xml, len, ied, ap)` |
| `iec_scl_ied_names` | List every IED name in SCL text | `iec_scl_ied_names(xml, len, buf, cap)` |
| `iec_scl_ap_names` | List AccessPoint names of one IED | `iec_scl_ap_names(xml, len, ied, buf, cap)` |
| `iec_scl_ied_names_file` | List IED names from an SCL file | `iec_scl_ied_names_file(path, buf, cap)` |
| `iec_scl_ap_names_file` | List AccessPoint names from an SCL file | `iec_scl_ap_names_file(path, ied, buf, cap)` |
| `iec_model_domain_count` | Number of logical devices (MMS domain count) | `model.domainCount()`; or `iec_model_domain_count(model.get())` |
| `iec_model_domain_name` | MMS domain name at index, starting at 0 | `model.domainName(i)`; or `iec_model_domain_name(model.get(), index)` |
| `iec_model_ln_count` | Number of logical nodes under the named logical device | `model.lnCount(domain)`; or `iec_model_ln_count(model.get(), domain)` |
| `iec_model_ln_at` | Logical node at index, starting at 0 | `model.lnAt(domain, i)`; or `iec_model_ln_at(model.get(), domain, i)` |
| `iec_model_dataset_count` | Number of data sets under the named logical device. Returns 0 if GetDirectory is not enabled | `model.datasetCount(domain)`; or `iec_model_dataset_count(model.get(), domain)` |
| `iec_model_dataset_item` | MMS name LN$name of the data set at index | `model.datasetItem(domain, i, item, cap)` |
| `iec_model_dataset_member_count` | Number of data-set members | `model.datasetMemberCount(domain, item)` |
| `iec_model_dataset_member_at` | Data-set member node at index | `model.datasetMemberAt(domain, item, i)` |
| `iec_model_dataset_dynamic` | Non-zero means a deletable data set created by CreateDataSet | `model.datasetDynamic(domain, item)` |
| `iec_model_dataset_create` | IED-side CreateDataSet | `model.datasetCreate(domain, item, members, nmem)` |
| `iec_model_dataset_delete` | IED-side DeleteDataSet | `model.datasetDelete(domain, item)` |
| `iec_model_dataset_modify` | IED-side change of members of a preconfigured data set | `model.datasetModify(domain, item, members, nmem)` |
| `iec_model_dataset_read` | IED-side GetDataSetValues | `model.datasetRead(domain, item, buf, cap, &n)` |
| `iec_model_dataset_write` | IED-side SetDataSetValues; the Data count must equal the member count | `model.datasetWrite(domain, item, values, len)` |
| `iec_model_names` | IED-side GetNameList | `model.names(domain, name_class, buf, cap)` |
| `iec_model_server_dir` | IED-side GetServerDirectory | `model.serverDir(buf, cap)` |
| `iec_model_ln_dir` | IED-side GetLogicalDeviceDirectory | `model.lnDir(domain, buf, cap)` |
| `iec_model_ln_objects` | IED-side GetLogicalNodeDirectory | `model.lnObjects(domain, ln, acsi, buf, cap)` |
| `iec_model_data_dir` | IED-side GetDataDirectory | `model.dataDir(domain, item, buf, cap)` |
| `iec_model_data_def` | IED-side GetDataDefinition | `model.dataDef(domain, item, kind, cap)` |
| `iec_model_data_read` | IED-side GetDataValues | `model.dataRead(domain, item, buf, cap, &n)` |
| `iec_model_data_write` | IED-side SetDataValues | `model.dataWrite(domain, item, values, len)` |
| `iec_model_read_all` | IED-side GetAllDataValues | `model.readAll(domain, ln, buf, cap, &n)` |
| `iec_control_selected` | Read select state | `model.controlSelected(ref, &sel, &owner)` |
| `iec_control_remain_ms` | Remaining select milliseconds | `model.controlRemainMs(ref)` |
| `iec_control_timed` | Whether TimeActivatedOperate is still waiting for operTm | `model.controlTimed(ref, &pending)` |
| `iec_file_obtain` | IED-side ObtainFile | `model.fileObtain(source, dest)` |
| `iec_model_set_file_chunk` | Set the FileRead chunk limit; 0 restores 4096 | `model.setFileChunk(n)` |
| `iec_model_file_chunk` | Current FileRead chunk length | `model.fileChunk()` |
| `iec_model_set_obtain_queue` | Whether ObtainFile queues when busy | `model.setObtainQueue(on)` |
| `iec_model_obtain_queue` | Whether ObtainFile queueing is on | `model.obtainQueue()` |
| `iec_model_identify` | IED-side Identify | `model.identify(vendor, vcap, mdl, mcap, rev, rcap)` |
| `iec_model_status` | IED-side GetServerStatus | `model.status(&logical, &physical)` |
| `iec_model_set_status` | IED-side change of GetServerStatus | `model.setStatus(logical, physical)` |
| `iec_goose_ref` | IED-side GetGoReference | `model.gooseRef(domain, gocb, 0, buf, cap)` |
| `iec_sv_ref` | IED-side GetMSVReference / GetUSVReference | `model.svRef(domain, svcb, 0, buf, cap)` |
| `iec_model_find` | Find a node by ref (domain/LN.DO.DA) | `model.find(ref)`; or `iec_model_find(model.get(), ref)` |
| `iec_model_lookup_mms` | Find a node by MMS object name LN$FC$DO$DA; returns IEC_ERR_ARG if the FC buffer is too small | `model.lookupMms(domain, item, &n, fc, sizeof(fc))` |
| `iec_model_ied_name` | Read the SCL IED name; empty string if no model is loaded | `model.iedName()`; or `iec_model_ied_name(model.get())` |
| `iec_model_ap_name` | Read the SCL AccessPoint name; empty string if no model is loaded | `iec_model_ap_name(model.get())` |
| `iec_model_scl_edition` | Read the communication edition inferred from the SCL schema | `model.sclEdition()`; or `iec_model_scl_edition(model.get())` |
| `iec_model_edition` | Read the communication edition currently in effect | `model.edition()` |
| `iec_model_edition_name` | Read the model edition short name Ed1/Ed2/Ed2.1/Ed2.2 | `model.editionName()` |
| `iec_model_ld_beh` | Read logical-device LLN0.Beh.stVal; default on | `model.ldBeh(domain)` |
| `iec_model_ld_mod` | Read logical-device LLN0.Mod.stVal | `model.ldMod(domain)` |
| `iec_model_ld_loc` | Read LLN0.Loc.stVal: 1 local, 0 remote | `model.ldLoc(domain)` |
| `iec_model_ld_health` | Read LLN0.Health.stVal | `model.ldHealth(domain)` |
| `iec_model_edition_has` | Whether the current model edition has feat | `model.editionHas(IEC_FEAT_GOOSE_FIXED)` |
| `iec_goose_set_fixed` | GOOSE INTEGER fixed length: >0 force 4 bytes, 0 compact, <0 follow the edition | `model.gooseSetFixed(0, -1)` |
| `iec_sv_set_fixed` | SV INTEGER fixed length; same meaning as iec_goose_set_fixed | `model.svSetFixed(0, -1)` |
| `iec_model_set_edition_name` | Override model communication behavior with a short name | `model.setEditionName("Ed2.1")` |
| `iec_edition_name` | Map an IEC_EDITION_* number to the short name Ed1/Ed2/Ed2.1/Ed2.2 | `iec_edition_name(IEC_EDITION_2_1)` → `"Ed2.1"` |
| `iec_edition_from_name` | Parse a short name into an IEC_EDITION_* number | `iec_edition_from_name("2007B4")` or `"latest"` |
| `iec_edition_latest` | Return this library's latest communication edition (Ed2.2) | `iec_edition_latest()` → `IEC_EDITION_2_2` |
| `iec_edition_backward_ok` | Whether this library allows backward compatibility (always 0) | `iec_edition_backward_ok()` → `0` |
| `iec_edition_mms_superset` | Whether a higher-edition MMS covers a lower edition | `iec_edition_mms_superset(IEC_EDITION_2_2, IEC_EDITION_2)` |
| `iec_edition_wire_compat` | Whether PDUs of two editions can interoperate | `iec_edition_wire_compat(IEC_EDITION_2_1, IEC_EDITION_2_2)` |
| `iec_edition_has` | Whether a named edition has a capability bit | `iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SIM)` |
| `iec_edition_features` | List the capability-bit set of a named edition | `iec_edition_features(IEC_EDITION_2_1)` |
| `iec_model_sim_active` | Whether Ed2 simulation is actually in effect; always 0 on Ed1 | `iec_model_sim_active(model.get())` |
| `iec_report_set_resv_excl` | Ed2 exclusive configuration reservation; when exclusive is non-zero ResvTms is -1 and the client cannot change configuration | `iec_report_set_resv_excl(model.get(), i, 1)` |
| `iec_watch_refresh` | Refresh subscription watch nodes from SCL GoCBRef/SvCBRef | `iec_watch_refresh(model.get())` |
| `iec_model_scl_version` | Read the Header document version, not the SCL schema | `model.sclVersion()`; or `iec_model_scl_version(model.get())` |
| `iec_model_scl_revision` | Read the Header document revision | `iec_model_scl_revision(model.get())` |
| `iec_model_set_identify` | Set MMS Identify vendor, model, and revision; each string is at most 255; too long fails without truncating | `iec_model_set_identify(model.get(), vendor, mdl, revision)` |
| `iec_model_set_data_hook` | Callback on data change; empty fn cancels | `model.setDataHook(fn, user)`; or `iec_model_set_data_hook(model.get(), fn, NULL)` |
| `iec_model_set_sim` | Turn the GOOSE/SV simulation bit on or off | `iec_model_set_sim(model.get(), enable)` |
| `iec_model_sim` | Read the current simulation switch (does not consider whether the edition allows it) | `iec_model_sim(model.get())` |

### Data nodes

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_node_name` | Read the node short name | `iec_node_name(n)` |
| `iec_node_kind` | Read the node data kind | `iec_node_kind(n)` |
| `iec_node_bit_len` | Read leaf width: SCL bit count for integers, 64 for FLOAT64, bit count for bit strings | `iec_node_bit_len(n)` |
| `iec_node_vis_max` | Read the maximum byte count of a visible string / Unicode | `iec_node_vis_max(n)` |
| `iec_node_octet_max` | Read the maximum octet byte count (64 for Octet64) | `iec_node_octet_max(n)` |
| `iec_node_fc` | Read the two-letter functional constraint of the node | `iec_node_fc(n)` |
| `iec_node_child` | Get the first child node | `iec_node_child(n)` |
| `iec_node_child_count` | Read the number of direct children | `iec_node_child_count(n)` |
| `iec_node_child_at` | Get the direct child at index, starting at 0 | `iec_node_child_at(n, index)` |
| `iec_node_child_named` | Find a direct child by short name | `iec_node_child_named(n, name)` |
| `iec_node_next` | Get the next sibling node | `iec_node_next(n)` |
| `iec_node_parent` | Get the parent node | `iec_node_parent(n)` |
| `iec_node_obj_ref` | Build domain/LN.DO.DA; inverse of iec_model_find | `iec_node_obj_ref(n, ref, sizeof(ref))` |
| `iec_node_mms_item` | Build LN$FC$DO$DA for the MMS object name | `iec_node_mms_item(n, item, sizeof(item))` |
| `iec_node_set_bool` | Write a Boolean leaf | `iec_node_set_bool(n, value)` |
| `iec_node_get_bool` | Read a Boolean leaf | `iec_node_get_bool(n, value)` |
| `iec_node_set_int` | Write a signed-integer leaf | `iec_node_set_int(n, value)` |
| `iec_node_get_int` | Read a signed-integer leaf | `iec_node_get_int(n, value)` |
| `iec_node_set_int128` | Write an INT128 leaf; be is 16-byte big-endian two's complement | `iec_node_set_int128(n, be)` |
| `iec_node_get_int128` | Read an INT128 leaf; returns IEC_ERR_TYPE if not 128 bits | `iec_node_get_int128(n, be)` |
| `iec_node_set_uint` | Write an unsigned-integer leaf; a setting is written into the current active group | `iec_node_set_uint(n, value)` |
| `iec_node_get_uint` | Read an unsigned-integer leaf | `iec_node_get_uint(n, value)` |
| `iec_node_set_uint128` | Write an INT128U leaf; be is 16-byte unsigned big-endian | `iec_node_set_uint128(n, be)` |
| `iec_node_get_uint128` | Read an INT128U leaf; returns IEC_ERR_TYPE if not 128 bits | `iec_node_get_uint128(n, be)` |
| `iec_node_set_float` | Write a float leaf | `iec_node_set_float(n, value)` |
| `iec_node_get_float` | Read a float leaf | `iec_node_get_float(n, value)` |
| `iec_node_set_double` | Write a FLOAT64 leaf; stored as float when not 64 bits | `iec_node_set_double(n, value)` |
| `iec_node_get_double` | Read a FLOAT64 leaf | `iec_node_get_double(n, value)` |
| `iec_node_set_bitstr` | Write a bit-string leaf; bit 0 is the first bit sent | `iec_node_set_bitstr(n, bits, bit_len)` |
| `iec_node_get_bitstr` | Read a bit-string leaf | `iec_node_get_bitstr(n, bits, bit_len)` |
| `iec_node_set_bitstr_bytes` | Write a bit string of any length; bit0 is the high bit of the first byte | `iec_node_set_bitstr_bytes(n, bytes, bit_len)` |
| `iec_node_get_bitstr_bytes` | Read a bit string of any length into a byte buffer | `iec_node_get_bitstr_bytes(n, dst, cap, &bit_len)` |
| `iec_node_set_vis` | Write a visible-string leaf (stores only the pointer; the caller keeps it alive) | `iec_node_set_vis(n, text)` |
| `iec_node_vis` | Read a visible-string leaf | `iec_node_vis(n)` |
| `iec_node_set_utf8` | Write a Unicode255 leaf | `iec_node_set_utf8(n, text)` |
| `iec_node_get_utf8` | Read a Unicode255 leaf | `iec_node_get_utf8(n, dst, cap)` |
| `iec_node_set_btime` | Write EntryTime BinaryTime | `iec_node_set_btime(n, btime)` |
| `iec_node_get_btime` | Read EntryTime BinaryTime | `iec_node_get_btime(n, btime)` |
| `iec_node_set_octet` | Write an octet leaf (OctetN, orIdent, Owner) | `iec_node_set_octet(n, data, n)` |
| `iec_node_get_octet` | Read an octet leaf | `iec_node_get_octet(n, dst, cap, &out_n)` |
| `iec_node_set_utc` | Write a UTC time leaf (8 bytes) | `iec_node_set_utc(n, utc)` |
| `iec_node_get_utc` | Read a UTC time leaf into an 8-byte buffer | `iec_node_get_utc(n, utc)` |
| `iec_node_set_quality` | Write 13-bit quality and sync the sibling bit string named q | `iec_node_set_quality(n, quality)` |
| `iec_node_get_quality` | Read 13-bit quality | `iec_node_get_quality(n, quality)` |
| `iec_node_set_qbit` | Set or clear quality bits; on non-zero sets, 0 clears | `iec_node_set_qbit(n, mask, on)` |
| `iec_node_substitute_bool` | Substitute the leaf with a Boolean; when enabled is non-zero, get returns the substitute value | `iec_node_substitute_bool(n, enabled, value, quality)` |
| `iec_node_substitute_int` | Substitute the leaf with an integer | `iec_node_substitute_int(n, enabled, value, quality)` |
| `iec_node_substitute_float` | Substitute the leaf with a float | `iec_node_substitute_float(n, enabled, value, quality)` |
| `iec_node_substitute_vis` | Substitute the leaf with a visible string | `iec_node_substitute_vis(n, enabled, text, quality)` |
| `iec_node_substitute_uint` | Substitute the leaf with an unsigned integer | `iec_node_substitute_uint(n, enabled, value, quality)` |
| `iec_node_substitute_utc` | Substitute a time leaf with Timestamp/EntryTime | `iec_node_substitute_utc(n, enabled, utc, quality)` |
| `iec_node_substitute_int64` | Substitute an integer leaf with INT64 | `iec_node_substitute_int64(n, enabled, value, quality)` |
| `iec_node_substitute_int128` | Substitute an integer leaf with INT128 | `iec_node_substitute_int128(n, enabled, be, quality)` |
| `iec_node_substitute_uint64` | Substitute an unsigned leaf with INT64U | `iec_node_substitute_uint64(n, enabled, value, quality)` |
| `iec_node_substitute_uint128` | Substitute an unsigned leaf with INT128U | `iec_node_substitute_uint128(n, enabled, be, quality)` |
| `iec_node_substitute_double` | Substitute a float leaf with FLOAT64 | `iec_node_substitute_double(n, enabled, value, quality)` |
| `iec_node_substitute_octet` | Substitute an OctetN leaf with octets | `iec_node_substitute_octet(n, enabled, data, n, quality)` |
| `iec_node_substitute_bitstr` | Substitute a Dbpos/Check leaf with a bit string | `iec_node_substitute_bitstr(n, enabled, bits, bit_len, quality)` |
| `iec_node_substitute_bitstr_bytes` | Substitute the leaf with a bit string of any length | `iec_node_substitute_bitstr_bytes(n, enabled, bytes, bit_len, quality)` |
| `iec_node_substitute_utf8` | Substitute a UTF-8 leaf with Unicode | `iec_node_substitute_utf8(n, enabled, text, quality)` |
| `iec_node_transient` | Whether the node or its data object is marked SCL transient | `iec_node_transient(n)` |

### Control and setting groups (IED)

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_control_set_handler` | Install the control hook; fn is called on a real Operate | `iec_control_set_handler(model.get(), fn, NULL)` |
| `iec_control_select` | Select: select the control object by client_id; set true when stSeld is present | `iec_control_select(model.get(), ref, client_id, test, add_cause)` |
| `iec_control_operate` | Operate: execute the control command and change process state | `iec_control_operate(model.get(), ref, &cmd, add_cause)` |
| `iec_control_cancel` | Cancel: release the select held by this client_id | `iec_control_cancel(model.get(), ref, client_id, add_cause)` |
| `iec_control_cancel_cmd` | Cancel with the full control parameters | `iec_control_cancel_cmd(model.get(), ref, &cmd, add_cause)` |
| `iec_control_tick` | Clear expired selects; now_ms is monotonic milliseconds | `iec_control_tick(model.get(), now_ms)` |
| `iec_trk_last` | Read the last service tracking record; service is IEC_TRK_NONE if none was recorded | `iec_trk_last(model.get(), &trk)` |
| `iec_sg_select_active` | Switch the active setting group; sg starts at 1 | `iec_sg_select_active(model.get(), sg)` |
| `iec_sg_select_edit` | Select the edit setting group; sg starts at 1 | `iec_sg_select_edit(model.get(), sg)` |
| `iec_sg_set_bool` | Write a Boolean setting into the current edit group | `iec_sg_set_bool(model.get(), ref, value)` |
| `iec_sg_set_int` | Write an integer setting into the current edit group | `iec_sg_set_int(model.get(), ref, value)` |
| `iec_sg_set_float` | Write a float setting into the current edit group | `iec_sg_set_float(model.get(), ref, value)` |
| `iec_sg_set_vis` | Write a visible-string setting into the current edit group | `iec_sg_set_vis(model.get(), ref, text)` |
| `iec_sg_set_uint` | Write an unsigned-integer setting into the current edit group | `iec_sg_set_uint(model.get(), ref, value)` |
| `iec_sg_set_int64` | Write an INT64 setting into the current edit group | `iec_sg_set_int64(model.get(), ref, value)` |
| `iec_sg_set_uint64` | Write an INT64U setting into the current edit group | `iec_sg_set_uint64(model.get(), ref, value)` |
| `iec_sg_set_double` | Write a FLOAT64 setting into the current edit group | `iec_sg_set_double(model.get(), ref, value)` |
| `iec_sg_set_utf8` | Write a Unicode setting into the current edit group | `iec_sg_set_utf8(model.get(), ref, text)` |
| `iec_sg_set_utc` | Write a Timestamp/EntryTime setting into the current edit group | `iec_sg_set_utc(model.get(), ref, utc)` |
| `iec_sg_set_octet` | Write an octet setting into the current edit group | `iec_sg_set_octet(model.get(), ref, data, n)` |
| `iec_sg_set_int128` | Write an INT128 setting into the current edit group | `iec_sg_set_int128(model.get(), ref, be)` |
| `iec_sg_set_uint128` | Write an INT128U setting into the current edit group | `iec_sg_set_uint128(model.get(), ref, be)` |
| `iec_sg_set_bitstr` | Write a bit-string setting into the current edit group | `iec_sg_set_bitstr(model.get(), ref, bits, bit_len)` |
| `iec_sg_set_bitstr_bytes` | Write a bit-string setting of any length into the current edit group | `iec_sg_set_bitstr_bytes(model.get(), ref, bytes, bit_len)` |
| `iec_sg_confirm` | Confirm the edit group; new values are read only after switching the active group | `iec_sg_confirm(model.get())` |
| `iec_sg_get_bool` | Read the Boolean setting of the current active group | `iec_sg_get_bool(model.get(), ref, value)` |
| `iec_sg_get_int` | Read the integer setting of the current active group | `iec_sg_get_int(model.get(), ref, value)` |
| `iec_sg_get_float` | Read the float setting of the current active group | `iec_sg_get_float(model.get(), ref, value)` |
| `iec_sg_get_vis` | Read the visible-string setting of the current active group; returns IEC_ERR_ARG if the buffer is too small | `iec_sg_get_vis(model.get(), ref, buf, sizeof(buf))` |
| `iec_sg_get_uint` | Read the unsigned-integer setting of the current active group | `iec_sg_get_uint(model.get(), ref, value)` |
| `iec_sg_get_int64` | Read the INT64 setting of the current active group | `iec_sg_get_int64(model.get(), ref, value)` |
| `iec_sg_get_uint64` | Read the INT64U setting of the current active group | `iec_sg_get_uint64(model.get(), ref, value)` |
| `iec_sg_get_double` | Read the FLOAT64 setting of the current active group | `iec_sg_get_double(model.get(), ref, value)` |
| `iec_sg_get_utf8` | Read the Unicode setting of the current active group | `iec_sg_get_utf8(model.get(), ref, buf, sizeof(buf))` |
| `iec_sg_get_utc` | Read the Timestamp/EntryTime setting of the current active group | `iec_sg_get_utc(model.get(), ref, utc)` |
| `iec_sg_get_octet` | Read the octet setting of the current active group | `iec_sg_get_octet(model.get(), ref, dst, cap, &n)` |
| `iec_sg_get_int128` | Read the INT128 setting of the current active group | `iec_sg_get_int128(model.get(), ref, be)` |
| `iec_sg_get_uint128` | Read the INT128U setting of the current active group | `iec_sg_get_uint128(model.get(), ref, be)` |
| `iec_sg_get_bitstr` | Read the bit-string setting of the current active group | `iec_sg_get_bitstr(model.get(), ref, &bits, &bit_len)` |
| `iec_sg_get_bitstr_bytes` | Read the any-length bit-string setting of the current active group | `iec_sg_get_bitstr_bytes(model.get(), ref, dst, cap, &bit_len)` |
| `iec_sg_active` | Read the current active setting-group number | `iec_sg_active(model.get())` |
| `iec_sg_edit` | Read the current edit setting-group number; 0 means no edit group | `iec_sg_edit(model.get())` |
| `iec_sg_count` | Read the setting-group count NumOfSG | `iec_sg_count(model.get())` |
| `iec_sg_last_act` | Read the time of the last active-group switch LActTm | `iec_sg_last_act(model.get(), utc)` |
| `iec_sg_reserve` | Ed2.1 reserve SGCB; seconds is the duration; <=0 releases | `iec_sg_reserve(model.get(), seconds, client_id)` |
| `iec_sg_resv_tms` | Read remaining seconds of SGCB.ResvTms | `iec_sg_resv_tms(model.get())` |
| `iec_sg_resv_owner` | Read the client id that reserved SGCB; 0 if not reserved | `iec_sg_resv_owner(model.get())` |
| `iec_sgcb_info` | IED-side read of current setting-group control-block attributes | `model.sgcbInfo(&info)` |

### Reports (IED)

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_report_count` | Number of report control-block instances in the model | `iec_report_count(model.get())` |
| `iec_report_id` | Identifier string of the report instance at index | `iec_report_id(model.get(), index)` |
| `iec_report_item` | MMS name LN$BR$name or LN$RP$name of the report instance at index | `model.reportItem(i, item, cap)` |
| `iec_report_datset` | DatSet of the report instance at index (SCL datSet name) | `model.reportDatset(i)` |
| `iec_report_conf_rev` | ConfRev of the report instance at index. Returns 0 if GetCBValues is not enabled | `model.reportConfRev(i)` |
| `iec_report_buffered` | Whether this instance is a buffered report (1 buffered, 0 unbuffered) | `iec_report_buffered(model.get(), index)` |
| `iec_report_enable` | Enable or disable this report instance and record client_id | `iec_report_enable(model.get(), index, enabled, client_id)` |
| `iec_report_enabled` | Whether the report instance at index is enabled | `model.reportEnabled(i)` |
| `iec_report_info` | IED-side read of current attributes of the report instance at index | `model.reportInfo(i, &info)` |
| `iec_report_set_optflds` | IED-side write of report optional fields; fails if already enabled | `model.reportSetOptflds(i, bits)` |
| `iec_report_set_trgops` | IED-side write of report trigger options; fails if already enabled | `model.reportSetTrgops(i, bits)` |
| `iec_report_set_buftm` | IED-side write of report buffer time; fails if already enabled | `model.reportSetBuftm(i, ms)` |
| `iec_report_set_intgpd` | IED-side write of report integrity period; fails if already enabled | `model.reportSetIntgpd(i, ms)` |
| `iec_report_set_rptid` | IED-side write of report identifier; fails if already enabled | `model.reportSetRptid(i, rptid)` |
| `iec_report_set_datset` | IED-side change of the report data set; fails if already enabled | `model.reportSetDatset(i, datset)` |
| `iec_report_reserve` | IED-side reserve of a report instance | `model.reportReserve(i, resv_tms, client_id)` |
| `iec_report_reserved` | Read report reservation | `model.reportReserved(i, &resv_tms)` |
| `iec_report_set_segment_max` | Set the content-byte limit of one segmented report; 0 uses the default 900 | `iec_report_set_segment_max(model.get(), index, max_bytes)` |
| `iec_report_gi` | Send GI to this report instance | `iec_report_gi(model.get(), index)` |
| `iec_report_buffered_count` | Number of reports still buffered and not yet taken for this instance | `iec_report_buffered_count(model.get(), index)` |
| `iec_report_tick` | Close the report buffer wait window and send integrity reports on the integrity period | `iec_report_tick(model.get(), now_ms)` |
| `iec_report_encode` | Take one report and encode it into the caller buffer | `iec_report_encode(model.get(), index, buf, sizeof(buf), &n)` |
| `iec_report_encode_mms` | Take one report and wrap it in an MMS information report (variable-list name RPT) | `iec_report_encode_mms(model.get(), index, buf, sizeof(buf), &n)` |
| `iec_report_head_entry` | Write the 8-byte entry id of the oldest buffered report into id without taking that report | `iec_report_head_entry(model.get(), index, id)` |
| `iec_report_sync` | Drop buffered reports whose entry id is not greater than id | `iec_report_sync(model.get(), index, id)` |
| `iec_report_purge` | Clear the buffer of this report instance | `iec_report_purge(model.get(), index)` |
| `iec_report_inclusion` | Decode all inclusion bits of a report | `iec_report_inclusion(pdu, len, bits, cap, &nbits)` |
| `iec_report_reason` | Decode trigger reasons of all report members | `iec_report_reason(pdu, len, reason, cap, &nmem)` |
| `iec_report_reasm` | Append one report segment into the caller buffer | `iec_report_reasm(&acc, data, cap, &n, pdu, len)` |
| `iec_report_parse` | Decode a received report PDU and take the report id, optional fields, and member data | `iec_report_parse(pdu, len, &info, buf, sizeof(buf), &n)`; `info.sub_sq` / `info.more_seg` are segmentation |

### GOOSE

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_goose_set_hook` | Install the GOOSE send hook; the hook receives a complete Ethernet frame (0x88B8) | `iec_goose_set_hook(model.get(), fn, NULL)` |
| `iec_goose_count` | Number of GOOSE control blocks in the model | `iec_goose_count(model.get())` |
| `iec_goose_id` | GoID of the GoCB at index | `model.gooseId(i)`; or `iec_goose_id(model.get(), i)` |
| `iec_goose_item` | MMS name LN$GO$name of the GoCB at index | `model.gooseItem(i, item, cap)` |
| `iec_goose_datset` | DatSet of the GoCB at index (SCL datSet name) | `model.gooseDatset(i)` |
| `iec_goose_conf_rev` | ConfRev of the GoCB at index | `model.gooseConfRev(i)` |
| `iec_goose_tick` | Advance GOOSE retransmission on the heartbeat interval; this frame is not sent if members are empty or encode fails | `iec_goose_tick(model.get(), now_ms)` |
| `iec_goose_enable` | IED-side enable or disable GOOSE publishing | `iec_goose_enable(model.get(), index, enabled)` |
| `iec_goose_enabled` | Whether the GoCB at index is publishing | `model.gooseEnabled(i)` |
| `iec_goose_st_num` | Current stNum of the GoCB at index | `model.gooseStNum(i)` |
| `iec_goose_sq_num` | Current sqNum of the GoCB at index | `model.gooseSqNum(i)` |
| `iec_goose_info` | IED-side read of current attributes of the GoCB at index | `model.gooseInfo(i, &info)` |
| `iec_goose_set_min_ms` | IED-side write of GOOSE minimum retransmission interval; fails while publishing | `model.gooseSetMinMs(i, ms)` |
| `iec_goose_set_max_ms` | IED-side write of GOOSE heartbeat interval; fails while publishing | `model.gooseSetMaxMs(i, ms)` |
| `iec_goose_set_id` | IED-side write of GoID; fails while publishing | `model.gooseSetId(i, goid)` |
| `iec_goose_set_datset` | IED-side change of the GOOSE data set; fails while publishing | `model.gooseSetDatset(i, datset)` |
| `iec_goose_set_sec` | Set the GOOSE 62351-6 key; AES-GCM also encrypts the APDU; alg 0 turns it off | `iec_goose_set_sec(model.get(), alg, key, key_n, key_id)` |
| `iec_goose_decode` | Decode a GOOSE Ethernet frame: application id, state number, retransmission number, first Boolean member | `iec_goose_decode(frame, len, goid, goid_cap, st_num, sq_num, bool_value, has_bool)` |
| `iec_goose_alldata` | Take all data members from a GOOSE frame | `iec_goose_alldata(frame, len, buf, sizeof(buf), &n)` |
| `iec_goose_apply` | Write GOOSE allData into the model data set and ExtRef by goID | `iec_goose_apply(model.get(), frame, len)` |
| `iec_goose_live` | Subscriber side: whether the latest frame of this GoCB is still within timeAllowedtoLive | `model.gooseLive(index)`; or `iec_goose_live(model.get(), index)` |
| `iec_goose_phyaddr` | Read GoCB.DstAddress (PHYCOMADDR) | `model.goosePhyaddr(index, mac, &prio, &vlan, &appid)` |
| `iec_goose_set_phyaddr` | Write GoCB.DstAddress; APPID must be 0000-3FFF; fails while publishing | `model.gooseSetPhyaddr(index, mac, prio, vlan, appid)` |

### Sampled values

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_sv_alldata` | Take the sample data block from a sampled-value frame | `iec_sv_alldata(frame, len, buf, sizeof(buf), &n)` |
| `iec_sv_set_hook` | Install the sampled-value send hook; the hook receives a complete Ethernet frame (0x88BA) | `iec_sv_set_hook(model.get(), fn, NULL)` |
| `iec_sv_count` | Number of sampled-value control blocks in the model | `iec_sv_count(model.get())` |
| `iec_sv_id` | svID of the SvCB at index | `model.svId(i)`; or `iec_sv_id(model.get(), i)` |
| `iec_sv_item` | MMS name LN$MS$name or LN$US$name of the SvCB at index | `model.svItem(i, item, cap)` |
| `iec_sv_datset` | DatSet of the SvCB at index (SCL datSet name) | `model.svDatset(i)` |
| `iec_sv_conf_rev` | ConfRev of the SvCB at index | `model.svConfRev(i)` |
| `iec_sv_set_92le` | Turn 9-2LE integer-channel packing on or off | `iec_sv_set_92le(model.get(), index, enable)` |
| `iec_sv_92le_pack` | Pack current, voltage, and quality into a 9-2LE sample block | `iec_sv_92le_pack(amp, q, nch, buf, sizeof(buf), &n)` |
| `iec_sv_92le_get` | Take amplitude and quality of channel ch from a 9-2LE sample block | `iec_sv_92le_get(sample, n, ch, amp, q)` |
| `iec_sv_publish` | Publish the current sample queue of this SvCB as one Ethernet frame; returns an error if members are empty or packing fails | `iec_sv_publish(model.get(), index)` |
| `iec_sv_set_sec` | Set the sampled-value 62351-6 key; AES-GCM also encrypts the APDU; same parameters as iec_goose_set_sec | `iec_sv_set_sec(model.get(), alg, key, key_n, key_id)` |
| `iec_sv_enable` | IED-side enable or disable sampled-value publishing | `iec_sv_enable(model.get(), index, enabled)` |
| `iec_sv_enabled` | Whether the SvCB at index is publishing | `model.svEnabled(i)` |
| `iec_sv_smp_cnt` | Current smpCnt of the SvCB at index | `model.svSmpCnt(i)` |
| `iec_sv_smp_rate` | SmpRate of the SvCB at index | `model.svSmpRate(i)` |
| `iec_sv_smp_mod` | SmpMod of the SvCB at index (Ed1 returns 0) | `model.svSmpMod(i)` |
| `iec_sv_noasdu` | noASDU of the SvCB at index | `model.svNoasdu(i)` |
| `iec_sv_info` | IED-side read of current attributes of the SvCB at index | `model.svInfo(i, &info)` |
| `iec_sv_set_smp_rate` | IED-side write of sample rate; fails while publishing | `model.svSetSmpRate(i, rate)` |
| `iec_sv_set_id` | IED-side write of svID; fails while publishing | `model.svSetId(i, svid)` |
| `iec_sv_set_smp_mod` | IED-side write of sample mode; fails on Ed1 or while publishing | `model.svSetSmpMod(i, mod)` |
| `iec_sv_set_smp_synch` | IED-side write of sample sync identifier; fails while publishing | `model.svSetSmpSynch(i, synch)` |
| `iec_sv_set_datset` | IED-side change of the sampled-value data set; fails while publishing | `model.svSetDatset(i, datset)` |
| `iec_sv_reserve` | IED-side reserve of unicast sampled values; fails for MSVCB | `model.svReserve(i, on, client_id)` |
| `iec_sv_reserved` | Read unicast sampled-value reservation | `model.svReserved(i, &on)` |
| `iec_sv_decode` | Decode a sampled-value Ethernet frame: sample id, sample count, sample content | `iec_sv_decode(frame, len, svid, svid_cap, smp_cnt, sample, sample_len)` |
| `iec_sv_decode_n` | Decode every ASDU in savPdu (including optional datSet/refrTm/smpRate and similar) | `iec_sv_decode_n(frame, len, asdu, max, &n)` |
| `iec_sv_set_noasdu` | Set the ASDU count noASDU published in one frame, clamped to 1-255 | `iec_sv_set_noasdu(model.get(), index, n)` |
| `iec_sv_set_opt` | Set 9-2 ASDU optional-field bits (IEC_SVOPT_*) | `iec_sv_set_opt(model.get(), index, IEC_SVOPT_DEFAULT)` |
| `iec_sv_set_gmid` | From Ed2.1, write gmIdentity into the ASDU; a NULL pointer removes the field | `model.svSetGmid(index, gm)`; or `iec_sv_set_gmid(model.get(), index, gm)` |
| `iec_sv_gmid` | Read gmIdentity of the current SvCB | `model.svGmid(index, gm)`; or `iec_sv_gmid(model.get(), index, gm)` |
| `iec_sv_capture` | Capture the current data set into the sample queue; when noASDU>1, capture several times then publish | `iec_sv_capture(model.get(), index)` |
| `iec_sv_set_qinq` | Add an outer VLAN (QinQ) to sampled values; outer 0 means a single tag | `iec_sv_set_qinq(model.get(), index, outer)` |
| `iec_goose_set_qinq` | Add an outer VLAN (QinQ) to GOOSE; outer 0 means a single tag | `iec_goose_set_qinq(model.get(), index, outer)` |
| `iec_sv_apply` | Write sampled values into the matching SvCB data set by svID/APPID/confRev | `model.svApply(frame, len)`; or `iec_sv_apply(model.get(), frame, len)` |
| `iec_sv_live` | Subscriber side: whether the latest frame of this SvCB has not timed out (default 1 second) | `model.svLive(index)`; or `iec_sv_live(model.get(), index)` |
| `iec_sv_phyaddr` | Read SvCB.DstAddress (PHYCOMADDR) | `model.svPhyaddr(index, mac, &prio, &vlan, &appid)` |
| `iec_sv_set_phyaddr` | Write SvCB.DstAddress; APPID must be 4000-7FFF; fails while publishing | `model.svSetPhyaddr(index, mac, prio, vlan, appid)` |

### Ethernet framing

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_eth_apdu` | Take the APDU from an Ethernet frame | `iec_eth_apdu(frame, sizeof(buf), dst[6], src[6], vlan, prio, vlan_id, etype, appid, apdu, apdu_len, sim)` |
| `iec_eth_apdu_qinq` | Same as above; when vlan_outer is non-zero, add the outer 802.1Q then the inner tag (QinQ). int vlan, uint8_t prio, uint16_t vlan_id, uint16_t vlan_outer, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim); | `iec_eth_apdu_qinq(frame, sizeof(buf), dst[6], src[6], vlan, prio, vlan_id, vlan_outer, etype, appid, apdu, apdu_len, sim)` |
| `iec_eth_find` | Open an Ethernet port by NIC name or index | `iec_eth_find(frame, len, etype, off)` |
| `iec_eth_apdu_body` | Take the APDU body from an Ethernet frame (strip the 9-2 header) | `iec_eth_apdu_body(frame, len, etype, apdu, apdu_n)` |
| `iec_eth_92hdr` | Build a 9-2 Ethernet header | `iec_eth_92hdr(frame, len, etype, appid, sim)` |
| `iec_eth_vlans` | List local VLAN ports | `iec_eth_vlans(frame, len, &outer, &inner, &prio)` |
| `iec_eth_tci` | Build or parse VLAN TCI | `iec_eth_tci(frame, len, &outer, &inner)` |
| `iec_eth_macs` | List local Ethernet-port MACs | `iec_eth_macs(frame, len, dst[6], src[6])` |
| `iec_parse_mac` | Parse MAC text into 6 bytes | `iec_parse_mac(s, mac[6])` |
| `iec_parse_appid` | Parse APPID text into a 16-bit integer | `iec_parse_appid(s, &appid)` |

### In-process logs and files

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_lcb_count` | Number of log control blocks in the model | `model.lcbCount()`; or `iec_lcb_count(model.get())` |
| `iec_lcb_id` | LogRef of the LCB at index (SCL logName) | `model.lcbId(i)` |
| `iec_lcb_item` | MMS name LN$LG$name of the LCB at index | `model.lcbItem(i, item, cap)` |
| `iec_lcb_datset` | DatSet of the LCB at index (SCL datSet name) | `model.lcbDatset(i)` |
| `iec_lcb_enabled` | Whether the LCB at index is logging | `model.lcbEnabled(i)` |
| `iec_lcb_enable` | IED-side enable or disable logging | `model.lcbEnable(i, enabled)` |
| `iec_lcb_info` | IED-side read of current attributes of the LCB at index | `model.lcbInfo(i, &info)` |
| `iec_lcb_set_trgops` | IED-side write of log trigger options; fails while logging | `model.lcbSetTrgops(i, bits)` |
| `iec_lcb_set_intgpd` | IED-side write of log integrity period; fails while logging | `model.lcbSetIntgpd(i, ms)` |
| `iec_lcb_set_buftm` | IED-side write of log buffer time; fails while logging; when greater than 0, entries are written only when the timer expires | `model.lcbSetBuftm(i, ms)` |
| `iec_lcb_set_datset` | IED-side change of the log data set; fails while logging | `model.lcbSetDatset(i, datset)` |
| `iec_lcb_set_logref` | IED-side write of the log reference; fails while logging | `model.lcbSetLogref(i, logref)` |
| `iec_lcb_set_optflds` | IED-side write of log optional fields; fails while logging | `model.lcbSetOptflds(i, bits)` |
| `iec_log_write` | Append one text entry to the named in-process log; time is Unix seconds | `iec_log_write(model.get(), name, text)` |
| `iec_log_count` | Read the current entry count of the named in-process log | `iec_log_count(model.get(), name)` |
| `iec_log_status` | IED-side Journal status | `model.logStatus(name, &entries)` |
| `iec_file_add` | Add an in-process file copy to the model | `iec_file_add(model.get(), name, data, len)` |
| `iec_file_get` | Take in-process file content and length by file name | `iec_file_get(model.get(), name, data, len)` |
| `iec_file_delete` | Delete an in-process file from the model | `iec_file_delete(model.get(), name)` |
| `iec_file_rename` | Rename an in-process file (from old name, to new name) | `iec_file_rename(model.get(), from, to)` |
| `iec_log_read` | IED-side read of all log annotations | `model.logRead(name, buf, cap)` |
| `iec_log_after` | IED-side QueryLogAfter | `model.logAfter(name, entry, n, buf, cap)` |
| `iec_log_by_time` | IED-side QueryLogByTime; start and stop are Unix seconds | `model.logByTime(name, start_ms, stop_ms, buf, cap)` |
| `iec_log_clear` | IED-side initializeJournal | `model.logClear(name)` |
| `iec_log_names` | In-process log names, one per line | `model.logNames(buf, cap)` |
| `iec_file_count` | Number of in-process files | `model.fileCount()` |
| `iec_file_name` | In-process file name at index | `model.fileName(i, name, cap)` |
| `iec_file_dir` | In-process file directory | `model.fileDir(buf, cap)` |
| `iec_file_attr` | Read file length and lastModified | `model.fileAttr(name, &size, &mtime)` |

### Runtime tick

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_runtime_tick` | Advance control timeouts, report periods, and GOOSE retransmission | `model.tick(now_ms)`; or `iec_runtime_tick(model.get(), now_ms)` |

### MMS server

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_server_create` | Create an MMS server from the model; returns NULL on failure | `iec::Server server(model)`; or `iec_server_create(model.get())` |
| `iec_server_destroy` | Stop listening and free the server | `/* destructor */`; or `iec_server_destroy(server.get())` |
| `iec_server_listen` | Bind IP/port and start listening; port 0 lets the OS assign | `server.listen(ip, port)`; or `iec_server_listen(server.get(), "127.0.0.1", port)` |
| `iec_server_port` | Read the actual listen port | `server.port()`; or `iec_server_port(server.get())` |
| `iec_server_conn_count` | Number of accepted MMS connections (including those not yet associated) | `iec_server_conn_count(server.get())` |
| `iec_server_set_max_conn` | Set the maximum simultaneous MMS connections, clamped to 1-IEC_MMS_ASSOC_MAX | `iec_server_set_max_conn(server.get(), n)` |
| `iec_server_set_assoc_hook` | Install association establish/teardown notification; empty fn cancels | `iec_server_set_assoc_hook(server.get(), fn, NULL)` |
| `iec_server_set_keepalive` | Set server TCP keepalive; idle_s 0 turns it off | `iec_server_set_keepalive(server.get(), idle_s, interval_s, cnt)` |
| `iec_server_set_tls` | Server performs the encrypted handshake before PDU transfer; a too-long path fails without truncating | `iec_server_set_tls(server.get(), cert_file, key_file)` |
| `iec_server_set_tls_ca` | Mutual TLS: require a client certificate during the handshake | `iec_server_set_tls_ca(server.get(), ca_file)` |
| `iec_server_set_password` | Set the server ACSE password; empty string means no authentication; at most 255; too long fails | `iec_server_set_password(server.get(), password)` |
| `iec_server_set_acse_cert` | IEC 62351-4: server ACSE certificate | `iec_server_set_acse_cert(server.get(), cert_file, key_file, ca_file)` |
| `iec_server_set_osi` | Set TSEL/SSEL/PSEL/AP-title used by server COTP CC/AARE | `iec_server_set_osi(server.get(), tsel, ssel, psel, ap_title, ae_qual)` |
| `iec_tls_supported` | Whether this build can do an MMS TLS client handshake | `iec_tls_supported()` |
| `iec_server_poll` | Handle one socket event; if report encode fails, drop the oldest buffered report of that instance | `server.poll(timeout_ms)`; or `iec_server_poll(server.get(), timeout_ms)` |
| `iec_server_set_nonblock` | Server sockets receive without blocking; default off | `server.setNonblock(on)` |
| `iec_server_nonblock` | Whether the server receives without blocking | `server.nonblock()` |
| `iec_server_request_stop` | Request that the poll loop stop | `server.requestStop()`; or `iec_server_request_stop(server.get())` |
| `iec_server_running` | Whether the server is still running | `server.running()`; or `iec_server_running(server.get())` |

### MMS client: connection and session

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_client_set_keepalive` | Set client TCP keepalive, same parameters as the server | `iec_client_set_keepalive(client.get(), idle_s, interval_s, cnt)` |
| `iec_client_set_password` | Write the authentication password into the association request; at most 255; too long fails without truncating | `iec_client_set_password(client.get(), password)` |
| `iec_client_set_acse_cert` | IEC 62351-4: client ACSE certificate | `iec_client_set_acse_cert(client.get(), cert_file, key_file, ca_file)` |
| `iec_client_set_osi` | Set transport/session/presentation selectors and the object title | `iec_client_set_osi(client.get(), tsel, ssel, psel, ap_title, ae_qual)` |
| `iec_client_create` | Create an MMS client; returns NULL on failure | `iec::Client client`; or `iec_client_create()` |
| `iec_client_destroy` | Close the connection and free the client | `/* destructor */`; or `iec_client_destroy(client.get())` |
| `iec_client_connect` | Complete TCP, COTP, and MMS association | `client.connect(host, port, timeout_ms)`; or `iec_client_connect(client.get(), "127.0.0.1", port, timeout_ms)` |
| `iec_client_connect_tls` | Perform the encrypted handshake, then complete association | `iec_client_connect_tls(client.get(), "127.0.0.1", port, timeout_ms, ca_file)` |
| `iec_client_set_tls` | Set the client certificate sent later by connect_tls | `iec_client_set_tls(client.get(), cert_file, key_file)` |
| `iec_client_max_pdu` | MMS PDU limit negotiated at association | `iec_client_max_pdu(client.get())` |
| `iec_client_outstanding` | Outstanding confirmed-request limit negotiated at association | `iec_client_outstanding(client.get())` |
| `iec_client_last_invoke` | invokeID of the last confirmed request sent; 0 if none has been sent | `iec_client_last_invoke(client.get())` |
| `iec_client_post_read` | Send a read request without receiving the response; occupies one outstanding slot | `client.postRead(domain, item)` |
| `iec_client_post_write` | Send a write request without receiving the response; occupies one outstanding slot | `client.postWrite(domain, item, val, n)` |
| `iec_client_wait_mms` | Receive one MMS PDU (used with post_read / post_write) | `client.waitMms(buf, sizeof(buf), &n)` |
| `iec_client_set_nonblock` | Client sockets receive without blocking; default off | `client.setNonblock(on)` |
| `iec_client_nonblock` | Whether the client receives without blocking | `client.nonblock()` |
| `iec_client_poll` | Scan the socket once in non-blocking mode | `client.poll(timeout_ms)` |
| `iec_client_cancel_invoke` | Cancel the outstanding confirmed request of the named invoke | `iec_client_cancel_invoke(client.get(), invoke)` |
| `iec_trk_last` | Read the last service tracking record; service is IEC_TRK_NONE if none was recorded | `iec_trk_last(model.get(), &trk)` |
| `iec_client_read_report` | Read one information report sent unsolicited by the server | `iec_client_read_report(client.get(), buf, sizeof(buf), &n)` |
| `iec_client_parse_report` | Read one received report and split it by optional fields | `iec_client_parse_report(client.get(), &info, buf, sizeof(buf), &n)` |
| `iec_client_close` | Close the connection without freeing the client object | `client.close()`; or `iec_client_close(client.get())` |
| `iec_client_cancel` | Cancel the last unfinished confirmed request; the connection remains usable | `iec_client_cancel(client.get())` |
| `iec_client_abort` | Force-abort the association; after success, no more requests are sent | `iec_client_abort(client.get())` |
| `iec_client_release` | Release the association normally; after success, no more requests are sent | `iec_client_release(client.get())` |
| `iec_client_last_error` | Last client error text; empty string if there is no error | `client.lastError()`; or `iec_client_last_error(client.get())` |
| `iec_client_set_edition_name` | Name the peer IED edition with a short name; the stack is not backward compatible | `client.setEditionName("Ed2.1")` |
| `iec_client_edition_name` | Read the current peer-edition short name of the client | `client.editionName()` |
| `iec_client_edition_has` | Whether the peer edition has feat | `client.editionHas(IEC_FEAT_TEST_MODE)` |

### MMS client: data sets

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_client_dataset_names` | List data-set names under this domain | `iec_client_dataset_names(client.get(), "DEMOLD0", buf, sizeof(buf))` |
| `iec_client_read_dataset` | Read current values of all data-set members | `iec_client_read_dataset(client.get(), "DEMOLD0", item, buf, sizeof(buf), &n)` |
| `iec_client_dataset_dir` | List data-set member names | `iec_client_dataset_dir(client.get(), "DEMOLD0", item, buf, sizeof(buf))` |
| `iec_client_create_dataset` | Create a data set | `iec_client_create_dataset(client.get(), "DEMOLD0", item, items, nmem)` |
| `iec_client_write_dataset` | Write current values of all data-set members | `iec_client_write_dataset(client.get(), "DEMOLD0", item, values, len)` |
| `iec_client_delete_dataset` | Delete a data set | `iec_client_delete_dataset(client.get(), "DEMOLD0", item)` |

### MMS client: files

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_client_file_open` | Open a remote file and write out the handle and length | `iec_client_file_open(client.get(), name, frsm, size)` |
| `iec_client_file_read` | Read one chunk of remote file content by handle | `iec_client_file_read(client.get(), frsm, buf, sizeof(buf), &n, more)` |
| `iec_client_file_close` | Close a remote file handle | `iec_client_file_close(client.get(), frsm)` |
| `iec_client_file_delete` | Delete a remote file | `iec_client_file_delete(client.get(), name)` |
| `iec_client_file_rename` | Rename a remote file | `iec_client_file_rename(client.get(), from, to)` |
| `iec_client_file_dir` | List remote file names | `iec_client_file_dir(client.get(), buf, sizeof(buf))` |
| `iec_client_file_attr` | Read remote file length and last-modified time | `iec_client_file_attr(client.get(), name, size, mtime)` |
| `iec_client_file_obtain` | Pull the source file to the server destination name (peer fetch or in-process copy) | `iec_client_file_obtain(client.get(), source, dest)` |
| `iec_client_file_add` | Prepare a file on the client side for the peer to pull | `iec_client_file_add(client.get(), name, data, len)` |
| `iec_client_set_file_chunk` | Set the FileRead chunk size used when this client serves files | `client.setFileChunk(n)` |
| `iec_client_file_chunk` | Read the FileRead chunk size used when this client serves files | `client.fileChunk()` |
| `iec_client_file_get` | GetFile: FileOpen/FileRead/FileClose in sequence and write the content to dst | `iec_client_file_get(client.get(), name, buf, sizeof(buf), &n)` |

### MMS client: control blocks and setting groups

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_client_get_rcb` | Read current attributes of a buffered or unbuffered report control block; any item failure fails the whole call | `iec_client_get_rcb(client.get(), "DEMOLD0", item, &rcb)` |
| `iec_client_get_gocb` | Read current attributes of a GOOSE control block | `iec_client_get_gocb(client.get(), "DEMOLD0", item, &gocb)` |
| `iec_client_get_svcb` | Read current attributes of a multicast or unicast sampled-value control block | `iec_client_get_svcb(client.get(), "DEMOLD0", item, &svcb)` |
| `iec_client_get_sgcb` | Read current attributes of a setting-group control block | `iec_client_get_sgcb(client.get(), "DEMOLD0", item, &sgcb)` |
| `iec_client_sg_select_active` | Switch the setting group currently in effect; group numbers start at 1 | `iec_client_sg_select_active(client.get(), "DEMOLD0", item, sg)` |
| `iec_client_sg_select_edit` | Select the setting group to edit; group numbers start at 1 | `iec_client_sg_select_edit(client.get(), "DEMOLD0", item, sg)` |
| `iec_client_sg_confirm` | Confirm the edit group; new settings are read only after switching to the active group | `iec_client_sg_confirm(client.get(), "DEMOLD0", item)` |
| `iec_client_get_lcb` | Read current attributes of a log control block | `iec_client_get_lcb(client.get(), "DEMOLD0", item, &lcb)` |
| `iec_client_cb_enable` | Enable or disable a control block: report sending, GOOSE publishing, sampled-value publishing, logging | `iec_client_cb_enable(client.get(), "DEMOLD0", "LLN0$GO$gcb", 1)` |
| `iec_client_cb_enabled` | Read whether the control block is currently enabled (0 off, 1 on) | `iec_client_cb_enabled(client.get(), "DEMOLD0", "LLN0$LG$lcb", &ena)` |
| `iec_client_report_gi` | Send GI to this report and immediately send the current data set | `iec_client_report_gi(client.get(), "DEMOLD0", item)` |
| `iec_client_report_purge` | Clear buffered entries of a buffered report; unbuffered reports do not have this | `iec_client_report_purge(client.get(), "DEMOLD0", "LLN0$BR$brcb01")` |
| `iec_client_report_sync` | Align the buffer by entry id: drop buffered reports whose number is not greater than id; unbuffered reports do not have this | `client.reportSync("DEMOLD0", "LLN0$BR$brcb01", id)` |
| `iec_client_report_optflds` | Set report optional fields (sequence number, timestamp, data-set name, and similar, 10 bits); cannot change while the report is enabled | `client.reportOptflds("DEMOLD0", "LLN0$BR$brcb01", bits)` |
| `iec_client_report_trgops` | Set report trigger options (data change, quality change, GI, and similar, 6 bits); cannot change while the report is enabled | `client.reportTrgops("DEMOLD0", "LLN0$BR$brcb01", bits)` |
| `iec_client_report_buftm` | Set report buffer time (milliseconds; send when it expires); cannot change while the report is enabled | `client.reportBuftm("DEMOLD0", "LLN0$BR$brcb01", ms)` |
| `iec_client_report_intgpd` | Set report integrity period (milliseconds; send all data when it expires; 0 means do not send on a period); cannot change while the report is enabled | `client.reportIntgpd("DEMOLD0", "LLN0$BR$brcb01", ms)` |
| `iec_client_report_rptid` | Set the report identifier string; cannot change while the report is enabled | `client.reportRptid("DEMOLD0", "LLN0$BR$brcb01", rptid)` |
| `iec_client_report_datset` | Set the data set associated with the report; cannot change while the report is enabled | `client.reportDatset("DEMOLD0", "LLN0$BR$brcb01", datset)` |
| `iec_client_gocb_mintime` | Set the minimum GOOSE retransmission interval after an event (milliseconds); cannot change while publishing | `client.gocbMintime("DEMOLD0", "LLN0$GO$gcb", ms)` |
| `iec_client_gocb_maxtime` | Set the GOOSE heartbeat retransmission interval after settling (milliseconds); cannot change while publishing | `client.gocbMaxtime("DEMOLD0", "LLN0$GO$gcb", ms)` |
| `iec_client_gocb_goid` | Set the GOOSE application identifier; cannot change while publishing | `client.gocbGoid("DEMOLD0", "LLN0$GO$gcb", goid)` |
| `iec_client_gocb_datset` | Set the data set associated with GOOSE; cannot change while publishing | `client.gocbDatset("DEMOLD0", "LLN0$GO$gcb", datset)` |
| `iec_client_gocb_fixed` | Set whether integers in GOOSE PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing | `client.gocbFixed("DEMOLD0", "LLN0$GO$gcb", 1)` |
| `iec_client_svcb_smprate` | Set the sample rate; cannot change while publishing | `client.svcbSmprate("DEMOLD0", "LLN0$MS$svcb", rate)` |
| `iec_client_svcb_svid` | Set the multicast/unicast sample identifier; cannot change while publishing | `client.svcbSvid("DEMOLD0", "LLN0$MS$svcb", svid)` |
| `iec_client_svcb_smpmod` | Set sample mode (per cycle, per second, and similar); edition 1 does not have this; cannot change while publishing | `client.svcbSmpmod("DEMOLD0", "LLN0$MS$svcb", mod)` |
| `iec_client_svcb_smpsynch` | Set sample sync identifier: 0 not synchronized, 1 local, 2 global; cannot change while publishing | `client.svcbSmpsynch("DEMOLD0", "LLN0$MS$svcb", 2)` |
| `iec_client_svcb_noasdu` | Set how many sample blocks one Ethernet frame carries (1-255); cannot change while publishing | `client.svcbNoasdu("DEMOLD0", "LLN0$MS$svcb", n)` |
| `iec_client_svcb_optflds` | Set sampled-value optional fields (timestamp, sample rate, and similar, 8 bits); cannot change while publishing | `client.svcbOptflds("DEMOLD0", "LLN0$MS$svcb", bits)` |
| `iec_client_svcb_fixed` | Set whether integers in sampled-value PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing | `client.svcbFixed("DEMOLD0", "LLN0$MS$svcb", 1)` |
| `iec_client_svcb_datset` | Set the data set associated with sampled values; cannot change while publishing | `client.svcbDatset("DEMOLD0", "LLN0$MS$svcb", datset)` |
| `iec_client_lcb_trgops` | Set log trigger options (data change and similar, 6 bits); cannot change while logging | `client.lcbTrgops("DEMOLD0", "LLN0$LG$lcb", bits)` |
| `iec_client_lcb_intgpd` | Set log integrity period (milliseconds; 0 means do not log on a period); cannot change while logging | `client.lcbIntgpd("DEMOLD0", "LLN0$LG$lcb", ms)` |
| `iec_client_lcb_buftm` | Set log buffer time (milliseconds); cannot change while logging | `client.lcbBuftm("DEMOLD0", "LLN0$LG$lcb", ms)` |
| `iec_client_lcb_datset` | Set the data set associated with the log; cannot change while logging | `client.lcbDatset("DEMOLD0", "LLN0$LG$lcb", datset)` |
| `iec_client_lcb_logref` | Set the log reference (which log to write); empty string fails; cannot change while logging | `client.lcbLogref("DEMOLD0", "LLN0$LG$lcb", "LLN0")` |
| `iec_client_lcb_optflds` | Set which optional fields log entries carry (sequence number, timestamp, and similar, 8 bits); cannot change while logging | `client.lcbOptflds("DEMOLD0", "LLN0$LG$lcb", bits)` |
| `iec_client_cb_reserve` | Reserve a control block: unbuffered report / unicast sampled values write 0 or 1; buffered report / setting group write remaining seconds, 0 releases | `iec_client_cb_reserve(client.get(), "DEMOLD0", "LLN0$BR$brcb01", 3)` |
| `iec_client_cb_reserved` | Read reservation state: unbuffered report / unicast sampled values are 0 or 1; buffered report / setting group are remaining seconds, exclusive is -1 | `iec_client_cb_reserved(client.get(), "DEMOLD0", "LLN0$RP$urcb01", &sec)` |
| `iec_client_read_phyaddr` | Read GOOSE/sampled-value destination address (MAC, priority, VLAN, application id) | `iec_client_read_phyaddr(client.get(), "DEMOLD0", "LLN0$GO$gcb", mac, &prio, &vlan, &appid)` |
| `iec_client_write_phyaddr` | Write GOOSE/sampled-value destination address; PRIORITY 0-7, VLAN-ID 0-4095; cannot change while publishing | `iec_client_write_phyaddr(client.get(), "DEMOLD0", "LLN0$GO$gcb", mac, prio, vlan, appid)` |

### MMS client: logs and GOOSE/SV references

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_client_log_read` | Read all entries of the named log into buf | `iec_client_log_read(client.get(), journal, buf, sizeof(buf))` |
| `iec_client_log_after` | Read only log entries after the named entry id | `iec_client_log_after(client.get(), journal, entry, n, buf, sizeof(buf))` |
| `iec_client_log_clear` | Clear the named log | `iec_client_log_clear(client.get(), journal)` |
| `iec_client_log_status` | Read the current log entry count | `iec_client_log_status(client.get(), journal, entries)` |
| `iec_client_log_names` | List log names on the server | `iec_client_log_names(client.get(), buf, sizeof(buf))` |
| `iec_client_log_by_time` | Read log entries by start and stop time | `iec_client_log_by_time(client.get(), journal, start_ms, stop_ms, buf, sizeof(buf))` |
| `iec_client_ds_ref` | Read member name at index of the data set attached to the control block; fails without truncating if the buffer is too small | `iec_client_ds_ref(client.get(), "DEMOLD0", cb, index, buf, sizeof(buf))` |
| `iec_client_ds_element` | Look up a member index in the data set, starting at 0 | `iec_client_ds_element(client.get(), "DEMOLD0", cb, member, index)` |
| `iec_client_goose_ref` | Read member name at index of the data set attached to GOOSE | `iec_client_goose_ref(client.get(), "DEMOLD0", gocb, index, buf, sizeof(buf))` |
| `iec_client_goose_element` | Look up a member index in the GOOSE data set | `iec_client_goose_element(client.get(), "DEMOLD0", gocb, member, index)` |
| `iec_client_sv_ref` | Read member name at index of the data set attached to sampled values | `iec_client_sv_ref(client.get(), "DEMOLD0", svcb, index, buf, sizeof(buf))` |
| `iec_client_sv_element` | Look up a member index in the sampled-value data set | `iec_client_sv_element(client.get(), "DEMOLD0", svcb, member, index)` |

### MMS client: directory and definition

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_client_name_count` | Number of named variables under this domain | `iec_client_name_count(client.get(), "DEMOLD0")` |
| `iec_client_names` | List named variables under this domain, one LN$FC$DO per line | `iec_client_names(client.get(), "DEMOLD0", buf, sizeof(buf))` |
| `iec_client_names_of` | List names by object class | `iec_client_names_of(client.get(), "DEMOLD0", name_class, buf, sizeof(buf))` |
| `iec_client_directory` | List the server directory (logical devices or files and similar; kind is the directory class) | `iec_client_directory(client.get(), kind, buf, sizeof(buf))` |
| `iec_client_server_dir` | List logical-device names on the server | `iec_client_server_dir(client.get(), buf, sizeof(buf))` |
| `iec_client_identify` | Read peer Identify: vendor, model, revision; fails without truncating if the buffer is too small | `iec_client_identify(client.get(), vendor, sizeof(buf), model, sizeof(buf), rev, sizeof(buf))` |
| `iec_client_status` | Read server status: logical status 0 allows changes, physical status 0 means running | `iec_client_status(client.get(), logical, physical)` |
| `iec_client_data_def` | Read data definition: kind written as bool, int, struct, and similar | `iec_client_data_def(client.get(), "DEMOLD0", item, kind, sizeof(buf))` |
| `iec_client_data_def_text` | GetDataDefinition nested text, such as struct{stVal:bool} | `iec_client_data_def_text(client.get(), "DEMOLD0", item, text, sizeof(text))` |
| `iec_client_ln_dir` | List logical-node names under this logical device; fails without truncating if the buffer is too small | `iec_client_ln_dir(client.get(), "DEMOLD0", buf, sizeof(buf))` |
| `iec_client_ln_objects` | List names under this logical node by object class (reports, data sets, and similar) | `iec_client_ln_objects(client.get(), "DEMOLD0", ln, acsi, buf, sizeof(buf))` |
| `iec_client_data_dir` | List data-attribute names under a data object | `iec_client_data_dir(client.get(), "DEMOLD0", item, buf, sizeof(buf))` |
| `iec_client_read_all` | Read current values of data objects under this logical node (control blocks excluded) | `iec_client_read_all(client.get(), "DEMOLD0", ln, buf, sizeof(buf), &n)` |
| `iec_client_all_cb` | List control-block names of each kind under this logical node | `iec_client_all_cb(client.get(), "DEMOLD0", ln, buf, sizeof(buf))` |
| `iec_client_all_cb_values` | GetAllCBValues: read current MMS Data by control block | `iec_client_all_cb_values(client.get(), "DEMOLD0", ln, buf, sizeof(buf), &n)` |

### MMS client: leaf read/write and control

| C symbol | Purpose | Call in this language |
|--------|------|------------|
| `iec_client_read_n` | Read several MMS variables at once; member Data values are laid out in dst in order; any item failure fails the whole call | `iec_client_read_n(client.get(), "DEMOLD0", items, nitem, buf, sizeof(buf), &n)` |
| `iec_client_write_n` | Write several MMS variables at once | `iec_client_write_n(client.get(), "DEMOLD0", items, nitem, values, len)` |
| `iec_client_read_bool` | Read an MMS Boolean leaf | `client.readBool(domain, item, &v)`; or `iec_client_read_bool(client.get(), "DEMOLD0", item, value)` |
| `iec_client_write_bool` | Write an MMS Boolean leaf | `client.writeBool(domain, item, v)`; or `iec_client_write_bool(client.get(), "DEMOLD0", item, value)` |
| `iec_client_read_float` | Read an MMS float leaf | `client.readFloat(domain, item, &f)`; or `iec_client_read_float(client.get(), "DEMOLD0", item, value)` |
| `iec_client_write_float` | Write an MMS float leaf | `client.writeFloat(domain, item, f)`; or `iec_client_write_float(client.get(), "DEMOLD0", item, value)` |
| `iec_client_read_double` | Read an MMS FLOAT64 leaf; a 32-bit float is promoted to double | `client.readDouble(domain, item, &d)` |
| `iec_client_write_double` | Write an MMS FLOAT64 leaf | `client.writeDouble(domain, item, d)` |
| `iec_client_read_uint` | Read an MMS unsigned-integer leaf | `iec_client_read_uint(client.get(), "DEMOLD0", item, value)` |
| `iec_client_write_uint` | Write an MMS unsigned-integer leaf | `iec_client_write_uint(client.get(), "DEMOLD0", item, value)` |
| `iec_client_read_int` | Read an MMS signed-integer leaf | `iec_client_read_int(client.get(), "DEMOLD0", item, value)` |
| `iec_client_write_int` | Write an MMS signed-integer leaf | `iec_client_write_int(client.get(), "DEMOLD0", item, value)` |
| `iec_client_read_int64` | Read INT64; a shorter INTEGER is promoted to int64 | `client.readInt64(domain, item, &v)` |
| `iec_client_write_int64` | Write INT64; a value outside int32 written to an INT32 leaf is rejected | `client.writeInt64(domain, item, v)` |
| `iec_client_read_int128` | Read INT128; a shorter INTEGER is sign-extended to 16 bytes | `client.readInt128(domain, item, be)` |
| `iec_client_write_int128` | Write INT128; a value wider than the target leaf is rejected | `client.writeInt128(domain, item, be)` |
| `iec_client_read_uint64` | Read INT64U; a shorter Unsigned is promoted to uint64 | `client.readUInt64(domain, item, &v)` |
| `iec_client_write_uint64` | Write INT64U; a value outside uint32 written to an INT32U leaf is rejected | `client.writeUInt64(domain, item, v)` |
| `iec_client_read_uint128` | Read INT128U; a shorter Unsigned is zero-extended to 16 bytes | `client.readUInt128(domain, item, be)` |
| `iec_client_write_uint128` | Write INT128U; a value wider than the target leaf is rejected | `client.writeUInt128(domain, item, be)` |
| `iec_client_write_control` | Write the control structure (control value, origin, sequence number, timestamp, test, check) | `iec_client_write_control(client.get(), "DEMOLD0", item, ctl_val, ctl_num, test, check)` |
| `iec_client_select` | Normal select: read the selected-object reference; an empty reference means select failed | `client.select("DEMOLD0", item, buf, sizeof(buf))` |
| `iec_client_select_with_value` | Select-with-value: write the control value into the select structure | `client.selectWithValue("DEMOLD0", item, ctl_val, ctl_num, test, check)` |
| `iec_client_operate` | Operate: write the operate structure and change process state | `client.operate("DEMOLD0", item, ctl_val, ctl_num, test, check)` |
| `iec_client_control_cancel` | Cancel control: release the current select | `client.controlCancel("DEMOLD0", item, ctl_val, ctl_num, test, check)` |
| `iec_client_write_control_cmd` | Write Oper/SBOw/Cancel from IecCtlCmd (ctlVal may be several types) | `iec_client_write_control_cmd(client.get(), "DEMOLD0", item, &cmd)` |
| `iec_client_write_control_tm` | Timed control: write a control structure with an operate time; state changes only at that time | `iec_client_write_control_tm(client.get(), "DEMOLD0", item, ctl_val, ctl_num, test, check, oper_tm[8])` |
| `iec_client_time_operate` | Timed operate: switch to the operate structure, write the operate time; state changes only at that time | `client.timeOperate("DEMOLD0", item, ctl_val, ctl_num, test, check, oper_tm)` |
| `iec_client_control_note` | Take the failure cause or success-end notice piggybacked on the last control | `iec_client_control_note(client.get(), buf, sizeof(buf), &n)` |
| `iec_parse_control_note` | Decode a control information report: failure cause or success-end notice | `iec_parse_control_note(buf, n, &note)` |
| `iec_client_parse_control_note` | Decode this client's last control information report | `client.parseControlNote(&note)` |
| `iec_client_read_bitstr` | Read an MMS bit-string leaf | `iec_client_read_bitstr(client.get(), "DEMOLD0", item, bits)` |
| `iec_client_write_bitstr` | Write an MMS bit-string leaf | `iec_client_write_bitstr(client.get(), "DEMOLD0", item, bits, bit_len)` |
| `iec_client_read_bitstr_bytes` | Read an MMS bit string of any length into a byte buffer | `iec_client_read_bitstr_bytes(client.get(), "DEMOLD0", item, dst, cap, &bit_len)` |
| `iec_client_write_bitstr_bytes` | Write an MMS bit string of any length | `iec_client_write_bitstr_bytes(client.get(), "DEMOLD0", item, bytes, bit_len)` |
| `iec_client_read_vis` | Read an MMS visible-string leaf; fails without truncating if the buffer is too small | `iec_client_read_vis(client.get(), "DEMOLD0", item, buf, sizeof(buf))` |
| `iec_client_write_vis` | Write an MMS visible-string leaf | `iec_client_write_vis(client.get(), "DEMOLD0", item, text)` |
| `iec_client_set_vis_cap` | Record a visible-string cap used before write | `client.setVisCap("DEMOLD0", item, 32)` |
| `iec_client_vis_cap` | Recorded visible-string cap | `client.visCap("DEMOLD0", item)` |
| `iec_client_read_utf8` | Read Unicode255; VisibleString is accepted as UTF-8 text | `client.readUtf8(domain, item, buf, sizeof(buf))` |
| `iec_client_write_utf8` | Write Unicode255, encoded as MMSString (0x90) | `client.writeUtf8(domain, item, text)` |
| `iec_client_write_octets` | Write an octet leaf, often used for report entry ids | `iec_client_write_octets(client.get(), "DEMOLD0", item, data, len)` |
| `iec_client_read_octets` | Read an MMS octet leaf | `iec_client_read_octets(client.get(), "DEMOLD0", item, buf, sizeof(buf), &n)` |
| `iec_client_read_utc` | Read an MMS 8-byte UTC leaf | `iec_client_read_utc(client.get(), "DEMOLD0", item, utc)` |
| `iec_client_write_utc` | Write an MMS 8-byte UTC leaf | `iec_client_write_utc(client.get(), "DEMOLD0", item, utc)` |
