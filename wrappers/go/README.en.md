# Go calls to every public API

[Language](../../README.md) · [中文](README.md) | **English**

Load `libiec61850` with [purego](https://github.com/ebitengine/purego); **do not use cgo**. `iec61850.go` already binds all 623 public APIs with `purego.RegisterLibFunc`. Call `Load()` first, then `Model`, `Node`, `Client`, `Server`, or the `IecXxx` function variables that match the C names. Write C `int` as `int32`.

Parameters: [API index](../../docs/en/api-index.md). Enums and structs: [Types](../../docs/en/types.md). Return 0 on success, a negative value on failure. ConfirmedError and DataAccessError map to IEC_ERR_*; see error codes in the types document.

[Back to main README](../../README.en.md#how-each-language-calls-the-library)

## Setup

```text
cd wrappers/go && go test
```

The library handle comes from `lib()` / `openLibrary` in `iec61850.go`. Below, `handle` is the shared-library uintptr; the model handle is `m.Handle()`.

## All API calls, grouped by communication role

### Library info, diagnostic log, time

#### `iec_set_log_hook`

Purpose: Install the diagnostic log hook; if fn is empty the library stops reporting

```go
// Purpose: Install the diagnostic log hook; if fn is empty the library stops reporting
var fnSetLogHook func(unsafe.Pointer, unsafe.Pointer) string
purego.RegisterLibFunc(&fnSetLogHook, handle, "iec_set_log_hook")
```

#### `iec_set_log_level`

Purpose: Set the highest log level the library reports; default INFO

```go
// Purpose: Set the highest log level the library reports; default INFO
var fnSetLogLevel func(int32)
purego.RegisterLibFunc(&fnSetLogLevel, handle, "iec_set_log_level")
```

#### `iec_log_level`

Purpose: Read the current log level

```go
// Purpose: Read the current log level
var fnLogLevel func() int32
purego.RegisterLibFunc(&fnLogLevel, handle, "iec_log_level")
```

#### `iec_log_level_name`

Purpose: Map a log-level number to a short name

```go
// Purpose: Map a log-level number to a short name
var fnLogLevelName func(int32) string
purego.RegisterLibFunc(&fnLogLevelName, handle, "iec_log_level_name")
```

#### `iec_version`

Purpose: Return the library version as a static string; do not free it

```go
// Purpose: Return the library version as a static string; do not free it
var fnVersion func() string
purego.RegisterLibFunc(&fnVersion, handle, "iec_version")
// Already wrapped: Version()
```

#### `iec_comm_profiles`

Purpose: List the 8-1 communication profiles this library implements

```go
// Purpose: List the 8-1 communication profiles this library implements
var fnCommProfiles func() string
purego.RegisterLibFunc(&fnCommProfiles, handle, "iec_comm_profiles")
```

#### `iec_fc_name`

Purpose: Two-letter functional-constraint name, such as ST

```go
// Purpose: Two-letter functional-constraint name, such as ST
var fnFcName func(int32) string
purego.RegisterLibFunc(&fnFcName, handle, "iec_fc_name")
```

#### `iec_kind_name`

Purpose: Short data-kind name, such as bool

```go
// Purpose: Short data-kind name, such as bool
var fnKindName func(int32) string
purego.RegisterLibFunc(&fnKindName, handle, "iec_kind_name")
```

#### `iec_strerror`

Purpose: Map IEC_ERR_* to a short sentence

```go
// Purpose: Map IEC_ERR_* to a short sentence
var fnStrerror func(int32) string
purego.RegisterLibFunc(&fnStrerror, handle, "iec_strerror")
// Already wrapped: error text on failure
```

#### `iec_comm_ready`

Purpose: Bring-up self-check: edition table, short-name parse, key capability bits

```go
// Purpose: Bring-up self-check: edition table, short-name parse, key capability bits
var fnCommReady func() int32
purego.RegisterLibFunc(&fnCommReady, handle, "iec_comm_ready")
```

#### `iec_time_now`

Purpose: Write the current UTC into an 8-byte buffer

```go
// Purpose: Write the current UTC into an 8-byte buffer
var fnTimeNow func(int32)
purego.RegisterLibFunc(&fnTimeNow, handle, "iec_time_now")
```

#### `iec_time_from_unix`

Purpose: Build an 8-byte UTC from Unix seconds and microseconds

```go
// Purpose: Build an 8-byte UTC from Unix seconds and microseconds
var fnTimeFromUnix func(uint32, uint32, int32, int32)
purego.RegisterLibFunc(&fnTimeFromUnix, handle, "iec_time_from_unix")
```

#### `iec_time_to_unix`

Purpose: Take Unix seconds from an 8-byte UTC

```go
// Purpose: Take Unix seconds from an 8-byte UTC
var fnTimeToUnix func([]byte) uint32
purego.RegisterLibFunc(&fnTimeToUnix, handle, "iec_time_to_unix")
```

#### `iec_time_set_quality`

Purpose: Write UTC byte 8 time quality (leap second, fault, unsynchronized, accuracy)

```go
// Purpose: Write UTC byte 8 time quality (leap second, fault, unsynchronized, accuracy)
var fnTimeSetQuality func([]byte, int32, int32, int32, int32)
purego.RegisterLibFunc(&fnTimeSetQuality, handle, "iec_time_set_quality")
```

#### `iec_mono_ms`

Purpose: Monotonic milliseconds for timeouts and retransmission; wraps around

```go
// Purpose: Monotonic milliseconds for timeouts and retransmission; wraps around
var fnMonoMs func() uint32
purego.RegisterLibFunc(&fnMonoMs, handle, "iec_mono_ms")
```

### Model / SCL

#### `iec_model_create`

Purpose: Create an empty model; returns NULL on failure

```go
// Purpose: Create an empty model; returns NULL on failure
var fnModelCreate func() unsafe.Pointer
purego.RegisterLibFunc(&fnModelCreate, handle, "iec_model_create")
// Already wrapped: NewModel()
```

#### `iec_model_destroy`

Purpose: Free the model and the report buffers, logs, and file copies it owns

```go
// Purpose: Free the model and the report buffers, logs, and file copies it owns
var fnModelDestroy func(unsafe.Pointer)
purego.RegisterLibFunc(&fnModelDestroy, handle, "iec_model_destroy")
// Already wrapped: m.Destroy()
```

#### `iec_model_load_file`

Purpose: Load a model from an SCL file. Loads only the first IED.

```go
// Purpose: Load a model from an SCL file. Loads only the first IED.
var fnModelLoadFile func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelLoadFile, handle, "iec_model_load_file")
// Already wrapped: m.LoadFile(path)
```

#### `iec_model_load_memory`

Purpose: Load a model from SCL text in memory

```go
// Purpose: Load a model from SCL text in memory
var fnModelLoadMemory func(unsafe.Pointer, string, uintptr) int32
purego.RegisterLibFunc(&fnModelLoadMemory, handle, "iec_model_load_memory")
```

#### `iec_model_domain_count`

Purpose: Number of logical devices (MMS domain count)

```go
// Purpose: Number of logical devices (MMS domain count)
var fnModelDomainCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnModelDomainCount, handle, "iec_model_domain_count")
// Already wrapped: m.DomainCount()
```

#### `iec_model_domain_name`

Purpose: MMS domain name at index, starting at 0

```go
// Purpose: MMS domain name at index, starting at 0
var fnModelDomainName func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnModelDomainName, handle, "iec_model_domain_name")
// Already wrapped: m.DomainName(i)
```

#### `iec_model_ln_count`

Purpose: Number of logical nodes under the named logical device

```go
// Purpose: Number of logical nodes under the named logical device
var fnModelLnCount func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelLnCount, handle, "iec_model_ln_count")
// Already wrapped: m.LnCount(domain)
```

#### `iec_model_ln_at`

Purpose: Logical node at index, starting at 0

```go
// Purpose: Logical node at index, starting at 0
var fnModelLnAt func(unsafe.Pointer, string, int32) unsafe.Pointer
purego.RegisterLibFunc(&fnModelLnAt, handle, "iec_model_ln_at")
// Already wrapped: m.LnAt(domain, i)
```

#### `iec_model_dataset_count`

Purpose: Number of data sets under the named logical device. Returns 0 if GetDirectory is not enabled

```go
// Purpose: Number of data sets under the named logical device. Returns 0 if GetDirectory is not enabled
var fnModelDatasetCount func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelDatasetCount, handle, "iec_model_dataset_count")
// Already wrapped: m.DatasetCount(domain)
```

#### `iec_model_dataset_item`

Purpose: MMS name LN$name of the data set at index

```go
// Purpose: MMS name LN$name of the data set at index
var fnModelDatasetItem func(unsafe.Pointer, string, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnModelDatasetItem, handle, "iec_model_dataset_item")
// Already wrapped: m.DatasetItem(domain, i)
```

#### `iec_model_dataset_member_count`

Purpose: Number of data-set members

```go
// Purpose: Number of data-set members
var fnModelDatasetMemberCount func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnModelDatasetMemberCount, handle, "iec_model_dataset_member_count")
// Already wrapped: m.DatasetMemberCount(domain, item)
```

#### `iec_model_dataset_member_at`

Purpose: Data-set member node at index

```go
// Purpose: Data-set member node at index
var fnModelDatasetMemberAt func(unsafe.Pointer, string, string, int32) unsafe.Pointer
purego.RegisterLibFunc(&fnModelDatasetMemberAt, handle, "iec_model_dataset_member_at")
// Already wrapped: m.DatasetMemberAt(domain, item, i)
```

#### `iec_model_dataset_dynamic`

Purpose: Non-zero means a deletable data set created by CreateDataSet

```go
// Purpose: Non-zero means a deletable data set created by CreateDataSet
var fnDatasetDynamic func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnDatasetDynamic, handle, "iec_model_dataset_dynamic")
// Already wrapped: m.DatasetDynamic(domain, item)
```

#### `iec_model_dataset_create`

Purpose: IED-side CreateDataSet

```go
// Purpose: IED-side CreateDataSet
var fnDatasetCreate func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnDatasetCreate, handle, "iec_model_dataset_create")
// Already wrapped: m.DatasetCreate(domain, item, members)
```

#### `iec_model_dataset_delete`

Purpose: IED-side DeleteDataSet

```go
// Purpose: IED-side DeleteDataSet
var fnDatasetDelete func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnDatasetDelete, handle, "iec_model_dataset_delete")
// Already wrapped: m.DatasetDelete(domain, item)
```

#### `iec_model_dataset_modify`

Purpose: IED-side change of members of a preconfigured data set

```go
// Purpose: IED-side change of members of a preconfigured data set
var fnDatasetModify func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnDatasetModify, handle, "iec_model_dataset_modify")
// Already wrapped: m.DatasetModify(domain, item, members)
```

#### `iec_model_dataset_read`

Purpose: IED-side GetDataSetValues

```go
var fnDatasetRead func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnDatasetRead, handle, "iec_model_dataset_read")
// Already wrapped: m.DatasetRead(domain, item, dst)
```

#### `iec_model_dataset_write`

Purpose: IED-side SetDataSetValues. The Data count must equal the member count.

```go
var fnDatasetWrite func(unsafe.Pointer, string, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnDatasetWrite, handle, "iec_model_dataset_write")
// Already wrapped: m.DatasetWrite(domain, item, values)
```

#### `iec_model_names`

Purpose: IED-side GetNameList

```go
purego.RegisterLibFunc(&fnModelNames, handle, "iec_model_names")
// Already wrapped: m.Names(domain, nameClass)
```

#### `iec_model_read_all`

Purpose: IED-side GetAllDataValues

```go
purego.RegisterLibFunc(&fnReadAll, handle, "iec_model_read_all")
// Already wrapped: m.ReadAll(domain, ln, dst)
```

#### `iec_model_identify`

Purpose: IED-side Identify

```go
purego.RegisterLibFunc(&fnIdentify, handle, "iec_model_identify")
// Already wrapped: m.Identify()
```

#### `iec_model_status`

Purpose: IED-side GetServerStatus

```go
purego.RegisterLibFunc(&fnStatus, handle, "iec_model_status")
// Already wrapped: m.Status()
```

#### `iec_goose_ref`

Purpose: IED-side GetGoReference

```go
purego.RegisterLibFunc(&fnGooseRef, handle, "iec_goose_ref")
// Already wrapped: m.GooseRef(domain, gocb, 0)
```

#### `iec_control_selected`

Purpose: Read select state

```go
purego.RegisterLibFunc(&fnControlSelected, handle, "iec_control_selected")
// Already wrapped: m.ControlSelected(ref)
```

#### `iec_model_find`

Purpose: Find a node by ref (domain/LN.DO.DA)

```go
// Purpose: Find a node by ref (domain/LN.DO.DA)
var fnModelFind func(unsafe.Pointer, string) unsafe.Pointer
purego.RegisterLibFunc(&fnModelFind, handle, "iec_model_find")
// Already wrapped: m.Find(ref)
```

#### `iec_model_lookup_mms`

Purpose: Find a node by MMS object name LN$FC$DO$DA

```go
// Purpose: Find a node by MMS object name LN$FC$DO$DA
var fnModelLookupMms func(unsafe.Pointer, *byte, *byte, *unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnModelLookupMms, handle, "iec_model_lookup_mms")
// If the fc buffer is too small, returns IEC_ERR_ARG and does not truncate.
```

#### `iec_model_ied_name`

Purpose: Read the SCL IED name; empty string if no model is loaded

```go
// Purpose: Read the SCL IED name; empty string if no model is loaded
var fnModelIedName func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnModelIedName, handle, "iec_model_ied_name")
```

#### `iec_model_ap_name`

Purpose: Read the SCL AccessPoint name; empty string if no model is loaded

```go
// Purpose: Read the SCL AccessPoint name; empty string if no model is loaded
var fnModelApName func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnModelApName, handle, "iec_model_ap_name")
```

#### `iec_model_scl_edition`

Purpose: Read the communication edition inferred from the SCL schema

```go
// Purpose: Read the communication edition inferred from the SCL schema
var fnModelSclEdition func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnModelSclEdition, handle, "iec_model_scl_edition")
```

#### `iec_edition_name`

Purpose: Map an IEC_EDITION_* number to the short name Ed1/Ed2/Ed2.1/Ed2.2

```go
// Purpose: Map an IEC_EDITION_* number to the short name Ed1/Ed2/Ed2.1/Ed2.2
var fnEditionName func(int32) string
purego.RegisterLibFunc(&fnEditionName, handle, "iec_edition_name")
```

#### `iec_edition_from_name`

Purpose: Parse a short name into an IEC_EDITION_* number

```go
// Purpose: Parse a short name into an IEC_EDITION_* number
var fnEditionFromName func(string) int32
purego.RegisterLibFunc(&fnEditionFromName, handle, "iec_edition_from_name")
fnEditionFromName("latest")
var fnEditionLatest func() int32
purego.RegisterLibFunc(&fnEditionLatest, handle, "iec_edition_latest")
var fnEditionBackwardOk func() int32
purego.RegisterLibFunc(&fnEditionBackwardOk, handle, "iec_edition_backward_ok")
```

#### `iec_model_set_edition_name`

Purpose: Override model communication behavior with a short name

```go
// Purpose: Override model communication behavior with a short name
var fnModelSetEditionName func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelSetEditionName, handle, "iec_model_set_edition_name")
```

#### `iec_client_set_edition_name`

Purpose: Name the peer IED edition with a short name; the stack is not backward compatible

```go
// Purpose: Name the peer IED edition with a short name; the stack is not backward compatible
var fnClientSetEditionName func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnClientSetEditionName, handle, "iec_client_set_edition_name")
```

#### `iec_client_edition_has`

Purpose: Whether the peer edition has feat

```go
// Purpose: Whether the peer edition has feat
var fnClientEditionHas func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientEditionHas, handle, "iec_client_edition_has")
```

#### `iec_model_ld_beh`

Purpose: Read logical-device LLN0.Beh.stVal; default on

```go
// Purpose: Read logical-device LLN0.Beh.stVal; default on
var fnModelLdBeh func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelLdBeh, handle, "iec_model_ld_beh")
```

#### `iec_model_ld_loc`

Purpose: Read LLN0.Loc.stVal: 1 local, 0 remote

```go
// Purpose: Read LLN0.Loc.stVal: 1 local, 0 remote
var fnModelLdLoc func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnModelLdLoc, handle, "iec_model_ld_loc")
```

#### `iec_goose_set_fixed`

Purpose: GOOSE INTEGER fixed length: >0 force 4 bytes, 0 compact, <0 follow the edition

```go
// Purpose: GOOSE INTEGER fixed length: >0 force 4 bytes, 0 compact, <0 follow the edition
var fnGooseSetFixed func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnGooseSetFixed, handle, "iec_goose_set_fixed")
```

#### `iec_sv_set_fixed`

Purpose: SV INTEGER fixed length; same meaning as iec_goose_set_fixed

```go
// Purpose: SV INTEGER fixed length; same meaning as iec_goose_set_fixed
var fnSvSetFixed func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnSvSetFixed, handle, "iec_sv_set_fixed")
```

#### `iec_model_scl_version`

Purpose: Read the Header document version, not the SCL schema

```go
// Purpose: Read the Header document version, not the SCL schema
var fnModelSclVersion func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnModelSclVersion, handle, "iec_model_scl_version")
```

#### `iec_model_scl_revision`

Purpose: Read the Header document revision

```go
// Purpose: Read the Header document revision
var fnModelSclRevision func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnModelSclRevision, handle, "iec_model_scl_revision")
```

#### `iec_model_set_identify`

Purpose: Set the three MMS Identify strings for vendor, model, and revision. Each is at most 255; too long fails without truncating

```go
// Purpose: Set the three MMS Identify strings for vendor, model, and revision
var fnModelSetIdentify func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnModelSetIdentify, handle, "iec_model_set_identify")
```

#### `iec_model_set_data_hook`

Purpose: Callback on data change; empty fn cancels

```go
// Purpose: Callback on data change; empty fn cancels
var fnModelSetDataHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
purego.RegisterLibFunc(&fnModelSetDataHook, handle, "iec_model_set_data_hook")
```

#### `iec_model_set_sim`

Purpose: Turn the GOOSE/SV simulation bit on or off

```go
// Purpose: Turn the GOOSE/SV simulation bit on or off
var fnModelSetSim func(unsafe.Pointer, int32)
purego.RegisterLibFunc(&fnModelSetSim, handle, "iec_model_set_sim")
```

#### `iec_model_sim`

Purpose: Read the current simulation switch (does not consider whether the edition allows it)

```go
// Purpose: Read the current simulation switch (does not consider whether the edition allows it)
var fnModelSim func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnModelSim, handle, "iec_model_sim")
```

### Data nodes

#### `iec_node_name`

Purpose: Read the node short name

```go
// Purpose: Read the node short name
var fnNodeName func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnNodeName, handle, "iec_node_name")
```

#### `iec_node_kind`

Purpose: Read the node data kind

```go
// Purpose: Read the node data kind
var fnNodeKind func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeKind, handle, "iec_node_kind")
```

#### `iec_node_bit_len`

Purpose: Read leaf width: SCL bit count for integers, 64 for FLOAT64, bit count for bit strings

```go
// Purpose: Read leaf width
var fnNodeBitLen func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeBitLen, handle, "iec_node_bit_len")
```

#### `iec_node_vis_max`

Purpose: Read the maximum byte count of a visible string / Unicode

```go
// Purpose: Read the maximum byte count of a visible string / Unicode
var fnNodeVisMax func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeVisMax, handle, "iec_node_vis_max")
```

#### `iec_node_octet_max`

Purpose: Read the maximum octet byte count (64 for Octet64)

```go
// Purpose: Read the maximum octet byte count (64 for Octet64)
var fnNodeOctetMax func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeOctetMax, handle, "iec_node_octet_max")
```

#### `iec_node_fc`

Purpose: Read the two-letter functional constraint of the node

```go
// Purpose: Read the two-letter functional constraint of the node
var fnNodeFc func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnNodeFc, handle, "iec_node_fc")
```

#### `iec_node_child`

Purpose: Get the first child node

```go
// Purpose: Get the first child node
var fnNodeChild func(unsafe.Pointer) unsafe.Pointer
purego.RegisterLibFunc(&fnNodeChild, handle, "iec_node_child")
```

#### `iec_node_child_count`

Purpose: Read the number of direct children

```go
// Purpose: Read the number of direct children
var fnNodeChildCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeChildCount, handle, "iec_node_child_count")
```

#### `iec_node_child_at`

Purpose: Get the direct child at index, starting at 0

```go
// Purpose: Get the direct child at index, starting at 0
var fnNodeChildAt func(unsafe.Pointer, int32) unsafe.Pointer
purego.RegisterLibFunc(&fnNodeChildAt, handle, "iec_node_child_at")
```

#### `iec_node_child_named`

Purpose: Find a direct child by short name

```go
// Purpose: Find a direct child by short name
var fnNodeChildNamed func(unsafe.Pointer, *byte) unsafe.Pointer
purego.RegisterLibFunc(&fnNodeChildNamed, handle, "iec_node_child_named")
```

#### `iec_node_next`

Purpose: Get the next sibling node

```go
// Purpose: Get the next sibling node
var fnNodeNext func(unsafe.Pointer) unsafe.Pointer
purego.RegisterLibFunc(&fnNodeNext, handle, "iec_node_next")
```

#### `iec_node_parent`

Purpose: Get the parent node

```go
// Purpose: Get the parent node
var fnNodeParent func(unsafe.Pointer) unsafe.Pointer
purego.RegisterLibFunc(&fnNodeParent, handle, "iec_node_parent")
```

#### `iec_node_obj_ref`

Purpose: Build domain/LN.DO.DA; inverse of iec_model_find

```go
// Purpose: Build domain/LN.DO.DA; inverse of iec_model_find
var fnNodeObjRef func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnNodeObjRef, handle, "iec_node_obj_ref")
```

#### `iec_node_mms_item`

Purpose: Build LN$FC$DO$DA for the MMS object name

```go
// Purpose: Build LN$FC$DO$DA for the MMS object name
var fnNodeMmsItem func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnNodeMmsItem, handle, "iec_node_mms_item")
```

#### `iec_node_set_bool`

Purpose: Write a Boolean leaf

```go
// Purpose: Write a Boolean leaf
var fnNodeSetBool func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnNodeSetBool, handle, "iec_node_set_bool")
// Already wrapped: n.SetBool(true)
```

#### `iec_node_get_bool`

Purpose: Read a Boolean leaf

```go
// Purpose: Read a Boolean leaf
var fnNodeGetBool func(unsafe.Pointer, *int32) int32
purego.RegisterLibFunc(&fnNodeGetBool, handle, "iec_node_get_bool")
// Already wrapped: n.Bool()
```

#### `iec_node_set_int`

Purpose: Write a signed-integer leaf

```go
// Purpose: Write a signed-integer leaf
var fnNodeSetInt func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnNodeSetInt, handle, "iec_node_set_int")
```

#### `iec_node_get_int`

Purpose: Read a signed-integer leaf

```go
// Purpose: Read a signed-integer leaf
var fnNodeGetInt func(unsafe.Pointer, *int32) int32
purego.RegisterLibFunc(&fnNodeGetInt, handle, "iec_node_get_int")
```

#### `iec_node_set_int128`

Purpose: Write an INT128 leaf; be is 16-byte big-endian two's complement

```go
// Purpose: Write an INT128 leaf; be is 16-byte big-endian two's complement
var fnNodeSetInt128 func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeSetInt128, handle, "iec_node_set_int128")
```

#### `iec_node_get_int128`

Purpose: Read an INT128 leaf; returns IEC_ERR_TYPE if not 128 bits

```go
// Purpose: Read an INT128 leaf; returns IEC_ERR_TYPE if not 128 bits
var fnNodeGetInt128 func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeGetInt128, handle, "iec_node_get_int128")
```

#### `iec_node_set_uint128`

Purpose: Write an INT128U leaf; be is 16-byte unsigned big-endian

```go
// Purpose: Write an INT128U leaf; be is 16-byte unsigned big-endian
var fnNodeSetUInt128 func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeSetUInt128, handle, "iec_node_set_uint128")
```

#### `iec_node_get_uint128`

Purpose: Read an INT128U leaf; returns IEC_ERR_TYPE if not 128 bits

```go
// Purpose: Read an INT128U leaf; returns IEC_ERR_TYPE if not 128 bits
var fnNodeGetUInt128 func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeGetUInt128, handle, "iec_node_get_uint128")
```

#### `iec_node_set_float`

Purpose: Write a float leaf

```go
// Purpose: Write a float leaf
var fnNodeSetFloat func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnNodeSetFloat, handle, "iec_node_set_float")
```

#### `iec_node_get_float`

Purpose: Read a float leaf

```go
// Purpose: Read a float leaf
var fnNodeGetFloat func(unsafe.Pointer, *float32) int32
purego.RegisterLibFunc(&fnNodeGetFloat, handle, "iec_node_get_float")
```

#### `iec_node_set_bitstr`

Purpose: Write a bit-string leaf; bit 0 is the first bit sent

```go
// Purpose: Write a bit-string leaf; bit 0 is the first bit sent
var fnNodeSetBitstr func(unsafe.Pointer, uint32, int32) int32
purego.RegisterLibFunc(&fnNodeSetBitstr, handle, "iec_node_set_bitstr")
```

#### `iec_node_get_bitstr`

Purpose: Read a bit-string leaf

```go
// Purpose: Read a bit-string leaf
var fnNodeGetBitstr func(unsafe.Pointer, *int32, *int32) int32
purego.RegisterLibFunc(&fnNodeGetBitstr, handle, "iec_node_get_bitstr")
```

#### `iec_node_set_bitstr_bytes`

Purpose: Write a bit string of any length; bit0 is the high bit of the first byte

```go
var fnNodeSetBitstrBytes func(unsafe.Pointer, unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnNodeSetBitstrBytes, handle, "iec_node_set_bitstr_bytes")
```

#### `iec_node_get_bitstr_bytes`

Purpose: Read a bit string of any length into a byte buffer

```go
var fnNodeGetBitstrBytes func(unsafe.Pointer, unsafe.Pointer, uintptr, *int32) int32
purego.RegisterLibFunc(&fnNodeGetBitstrBytes, handle, "iec_node_get_bitstr_bytes")
```

#### `iec_node_set_vis`

Purpose: Write a visible-string leaf (stores only the pointer; the caller keeps it alive)

```go
// Purpose: Write a visible-string leaf (stores only the pointer; the caller keeps it alive)
var fnNodeSetVis func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnNodeSetVis, handle, "iec_node_set_vis")
```

#### `iec_node_vis`

Purpose: Read a visible-string leaf

```go
// Purpose: Read a visible-string leaf
var fnNodeVis func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnNodeVis, handle, "iec_node_vis")
```

#### `iec_node_set_octet`

Purpose: Write an octet leaf (OctetN, orIdent, Owner)

```go
// Purpose: Write an octet leaf (OctetN, orIdent, Owner)
var fnNodeSetOctet func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnNodeSetOctet, handle, "iec_node_set_octet")
```

#### `iec_node_get_octet`

Purpose: Read an octet leaf

```go
// Purpose: Read an octet leaf
var fnNodeGetOctet func(unsafe.Pointer, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnNodeGetOctet, handle, "iec_node_get_octet")
```

#### `iec_node_set_utc`

Purpose: Write a UTC time leaf (8 bytes)

```go
// Purpose: Write a UTC time leaf (8 bytes)
var fnNodeSetUtc func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeSetUtc, handle, "iec_node_set_utc")
```

#### `iec_node_get_utc`

Purpose: Read a UTC time leaf into an 8-byte buffer

```go
// Purpose: Read a UTC time leaf into an 8-byte buffer
var fnNodeGetUtc func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnNodeGetUtc, handle, "iec_node_get_utc")
```

#### `iec_node_set_quality`

Purpose: Write 13-bit quality and sync the sibling bit string named q

```go
// Purpose: Write 13-bit quality and sync the sibling bit string named q
var fnNodeSetQuality func(unsafe.Pointer, uint16) int32
purego.RegisterLibFunc(&fnNodeSetQuality, handle, "iec_node_set_quality")
```

#### `iec_node_get_quality`

Purpose: Read 13-bit quality

```go
// Purpose: Read 13-bit quality
var fnNodeGetQuality func(unsafe.Pointer, *uint16) int32
purego.RegisterLibFunc(&fnNodeGetQuality, handle, "iec_node_get_quality")
```

#### `iec_node_set_qbit`

Purpose: Set or clear quality bits; on non-zero sets, 0 clears

```go
// Purpose: Set or clear quality bits; on non-zero sets, 0 clears
var fnNodeSetQbit func(unsafe.Pointer, uint16, int32) int32
purego.RegisterLibFunc(&fnNodeSetQbit, handle, "iec_node_set_qbit")
```

#### `iec_node_substitute_bool`

Purpose: Substitute the leaf with a Boolean; when enabled is non-zero, get returns the substitute value

```go
// Purpose: Substitute the leaf with a Boolean; when enabled is non-zero, get returns the substitute value
var fnNodeSubstituteBool func(unsafe.Pointer, int32, int32, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteBool, handle, "iec_node_substitute_bool")
```

#### `iec_node_substitute_utc`

Purpose: Substitute a time leaf with Timestamp/EntryTime; get_utc and MMS reads return the substitute value

```go
// Purpose: Substitute a time leaf with Timestamp/EntryTime; get_utc and MMS reads return the substitute value
var fnNodeSubstituteUtc func(unsafe.Pointer, int32, *byte, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteUtc, handle, "iec_node_substitute_utc")
```

#### `iec_node_substitute_int128`

```go
purego.RegisterLibFunc(&fnNodeSubstituteInt128, handle, "iec_node_substitute_int128")
```

#### `iec_node_substitute_int64`

Purpose: Substitute an integer leaf with INT64; get_int64 and MMS reads return the substitute value

```go
// Purpose: Substitute an integer leaf with INT64; get_int64 and MMS reads return the substitute value
var fnNodeSubstituteInt64 func(unsafe.Pointer, int32, int64, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteInt64, handle, "iec_node_substitute_int64")
```

#### `iec_node_substitute_uint128`

```go
purego.RegisterLibFunc(&fnNodeSubstituteUint128, handle, "iec_node_substitute_uint128")
```

#### `iec_node_substitute_uint64`

Purpose: Substitute an unsigned leaf with INT64U; get_uint64 and MMS reads return the substitute value

```go
// Purpose: Substitute an unsigned leaf with INT64U; get_uint64 and MMS reads return the substitute value
var fnNodeSubstituteUint64 func(unsafe.Pointer, int32, uint64, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteUint64, handle, "iec_node_substitute_uint64")
```

#### `iec_node_substitute_double`

Purpose: Substitute a float leaf with FLOAT64; get_double and MMS reads return the substitute value

```go
// Purpose: Substitute a float leaf with FLOAT64; get_double and MMS reads return the substitute value
var fnNodeSubstituteDouble func(unsafe.Pointer, int32, float64, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteDouble, handle, "iec_node_substitute_double")
```

#### `iec_node_substitute_octet`

Purpose: Substitute an OctetN leaf with octets; get_octet and MMS reads return the substitute value

```go
// Purpose: Substitute an OctetN leaf with octets; get_octet and MMS reads return the substitute value
var fnNodeSubstituteOctet func(unsafe.Pointer, int32, *byte, uintptr, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteOctet, handle, "iec_node_substitute_octet")
```

#### `iec_node_substitute_bitstr`

Purpose: Substitute a Dbpos/Check/quality leaf with a bit string; get_bitstr and MMS reads return the substitute value

```go
// Purpose: Substitute a Dbpos/Check/quality leaf with a bit string; get_bitstr and MMS reads return the substitute value
var fnNodeSubstituteBitstr func(unsafe.Pointer, int32, uint32, int32, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteBitstr, handle, "iec_node_substitute_bitstr")
```

#### `iec_node_substitute_bitstr_bytes`

Purpose: Substitute the leaf with a bit string of any length

```go
var fnNodeSubstituteBitstrBytes func(unsafe.Pointer, int32, unsafe.Pointer, int32, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteBitstrBytes, handle, "iec_node_substitute_bitstr_bytes")
```

#### `iec_node_substitute_utf8`

Purpose: Substitute a UTF-8 leaf with Unicode; get vis and MMS reads return the substitute value

```go
// Purpose: Substitute a UTF-8 leaf with Unicode; get vis and MMS reads return the substitute value
var fnNodeSubstituteUtf8 func(unsafe.Pointer, int32, string, uint16) int32
purego.RegisterLibFunc(&fnNodeSubstituteUtf8, handle, "iec_node_substitute_utf8")
```

#### `iec_node_transient`

Purpose: Whether the node or its data object is marked SCL transient

```go
// Purpose: Whether the node or its data object is marked SCL transient
var fnNodeTransient func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnNodeTransient, handle, "iec_node_transient")
```

### Control and setting groups (IED)

#### `iec_control_set_handler`

Purpose: Install the control hook; fn is called on a real Operate

```go
// Purpose: Install the control hook; fn is called on a real Operate
var fnControlSetHandler func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
purego.RegisterLibFunc(&fnControlSetHandler, handle, "iec_control_set_handler")
```

#### `iec_control_select`

Purpose: Select: select the control object by client_id. Set true when the object has stSeld.

```go
// Purpose: Select: select the control object by client_id. Set true when the object has stSeld.
var fnControlSelect func(unsafe.Pointer, string, uint32, int32, *int32) int32
purego.RegisterLibFunc(&fnControlSelect, handle, "iec_control_select")
```

#### `iec_control_operate`

Purpose: Operate: execute the control command and change process state

```go
// Purpose: Operate: execute the control command and change process state
var fnControlOperate func(unsafe.Pointer, string, unsafe.Pointer, *int32) int32
purego.RegisterLibFunc(&fnControlOperate, handle, "iec_control_operate")
```

#### `iec_control_cancel`

Purpose: Cancel: release the select held by this client_id

```go
// Purpose: Cancel: release the select held by this client_id
var fnControlCancel func(unsafe.Pointer, string, uint32, *int32) int32
purego.RegisterLibFunc(&fnControlCancel, handle, "iec_control_cancel")
```

#### `iec_control_cancel_cmd`

Purpose: Cancel with the full control parameters

```go
// Purpose: Cancel with the full control parameters
var fnControlCancelCmd func(unsafe.Pointer, string, unsafe.Pointer, *int32) int32
purego.RegisterLibFunc(&fnControlCancelCmd, handle, "iec_control_cancel_cmd")
```

#### `iec_control_tick`

Purpose: Clear expired selects; now_ms is monotonic milliseconds

```go
// Purpose: Clear expired selects; now_ms is monotonic milliseconds
var fnControlTick func(unsafe.Pointer, uint32)
purego.RegisterLibFunc(&fnControlTick, handle, "iec_control_tick")
```

#### `iec_sg_select_active`

Purpose: Switch the active setting group; sg starts at 1

```go
// Purpose: Switch the active setting group; sg starts at 1
var fnSgSelectActive func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSgSelectActive, handle, "iec_sg_select_active")
```

#### `iec_sg_select_edit`

Purpose: Select the edit setting group; sg starts at 1

```go
// Purpose: Select the edit setting group; sg starts at 1
var fnSgSelectEdit func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSgSelectEdit, handle, "iec_sg_select_edit")
```

#### `iec_sg_set_bool`

Purpose: Write a Boolean setting into the current edit group

```go
// Purpose: Write a Boolean setting into the current edit group
var fnSgSetBool func(unsafe.Pointer, string, int32) int32
purego.RegisterLibFunc(&fnSgSetBool, handle, "iec_sg_set_bool")
```

#### `iec_sg_confirm`

Purpose: Confirm the edit group; new values are read only after switching the active group

```go
// Purpose: Confirm the edit group; new values are read only after switching the active group
var fnSgConfirm func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgConfirm, handle, "iec_sg_confirm")
```

#### `iec_sg_get_bool`

Purpose: Read the Boolean setting of the current active group

```go
// Purpose: Read the Boolean setting of the current active group
var fnSgGetBool func(unsafe.Pointer, string, *int32) int32
purego.RegisterLibFunc(&fnSgGetBool, handle, "iec_sg_get_bool")
```

#### `iec_sg_active`

Purpose: Read the current active setting-group number

```go
// Purpose: Read the current active setting-group number
var fnSgActive func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgActive, handle, "iec_sg_active")
```

#### `iec_sg_edit`

Purpose: Read the current edit setting-group number; 0 means no edit group

```go
// Purpose: Read the current edit setting-group number; 0 means no edit group
var fnSgEdit func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgEdit, handle, "iec_sg_edit")
```

#### `iec_sg_count`

Purpose: Read the setting-group count NumOfSG

```go
// Purpose: Read the setting-group count NumOfSG
var fnSgCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgCount, handle, "iec_sg_count")
```

#### `iec_sg_last_act`

Purpose: Read the time of the last active-group switch LActTm

```go
// Purpose: Read the time of the last active-group switch LActTm
var fnSgLastAct func(unsafe.Pointer, *byte) int32
purego.RegisterLibFunc(&fnSgLastAct, handle, "iec_sg_last_act")
```

#### `iec_sg_reserve`

Purpose: Ed2.1 reserve SGCB; seconds is the duration; <=0 releases

```go
// Purpose: Ed2.1 reserve SGCB; seconds is the duration; <=0 releases
var fnSgReserve func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnSgReserve, handle, "iec_sg_reserve")
```

#### `iec_sg_resv_tms`

Purpose: Read remaining seconds of SGCB.ResvTms

```go
// Purpose: Read remaining seconds of SGCB.ResvTms
var fnSgResvTms func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgResvTms, handle, "iec_sg_resv_tms")
```

#### `iec_sgcb_info`

Purpose: IED-side read of current setting-group control-block attributes

```go
// Purpose: IED-side read of current setting-group control-block attributes
var fnSgcbInfo func(unsafe.Pointer, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgcbInfo, handle, "iec_sgcb_info")
// Already wrapped: m.SgcbInfo(info)
```

#### `iec_sg_resv_owner`

Purpose: Read the client id that reserved SGCB; 0 if not reserved

```go
// Purpose: Read the client id that reserved SGCB; 0 if not reserved
var fnSgResvOwner func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSgResvOwner, handle, "iec_sg_resv_owner")
```

### Reports (IED)

#### `iec_report_count`

Purpose: Number of report control-block instances in the model

```go
// Purpose: Identifier string of the report instance at index
var fnReportCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnReportCount, handle, "iec_report_count")
// Already wrapped: m.ReportCount()
```

#### `iec_report_id`

Purpose: Identifier string of the report instance at index

```go
// Purpose: Identifier string of the report instance at index
var fnReportId func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnReportId, handle, "iec_report_id")
```

#### `iec_report_item`

Purpose: MMS name LN$BR$name or LN$RP$name of the report instance at index

```go
// Purpose: MMS name LN$BR$name or LN$RP$name of the report instance at index
var fnReportItem func(unsafe.Pointer, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnReportItem, handle, "iec_report_item")
// Already wrapped: m.ReportItem(i)
```

#### `iec_report_datset`

Purpose: DatSet of the report instance at index (SCL datSet name)

```go
// Purpose: DatSet of the report instance at index (SCL datSet name)
var fnReportDatset func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnReportDatset, handle, "iec_report_datset")
// Already wrapped: m.ReportDatset(i)
```

#### `iec_report_conf_rev`

Purpose: ConfRev of the report instance at index

```go
// Purpose: ConfRev of the report instance at index
var fnReportConfRev func(unsafe.Pointer, int32) uint32
purego.RegisterLibFunc(&fnReportConfRev, handle, "iec_report_conf_rev")
// Already wrapped: m.ReportConfRev(i)
```

#### `iec_report_buffered`

Purpose: Whether this instance is a buffered report (1 buffered, 0 unbuffered)

```go
// Purpose: Whether this instance is a buffered report (1 buffered, 0 unbuffered)
var fnReportBuffered func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnReportBuffered, handle, "iec_report_buffered")
```

#### `iec_report_enable`

Purpose: Enable or disable this report instance and record client_id

```go
// Purpose: Enable or disable this report instance and record client_id
var fnReportEnable func(unsafe.Pointer, int32, int32, uint32) int32
purego.RegisterLibFunc(&fnReportEnable, handle, "iec_report_enable")
```

#### `iec_report_enabled`

Purpose: Whether the report instance at index is enabled

```go
// Purpose: Whether the report instance at index is enabled
var fnReportEnabled func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnReportEnabled, handle, "iec_report_enabled")
// Already wrapped: m.ReportEnabled(i)
```

#### `iec_report_info`

Purpose: IED-side read of current attributes of the report instance at index

```go
// Purpose: IED-side read of current attributes of the report instance at index
var fnReportInfo func(unsafe.Pointer, int32, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnReportInfo, handle, "iec_report_info")
// Already wrapped: m.ReportInfo(i, info)
```

#### `iec_report_set_optflds`

Purpose: IED-side write of report optional fields; fails if already enabled

```go
var fnReportSetOptflds func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnReportSetOptflds, handle, "iec_report_set_optflds")
// Already wrapped: m.ReportSetOptflds(i, bits)
```

#### `iec_report_set_trgops`

Purpose: IED-side write of report trigger options; fails if already enabled

```go
var fnReportSetTrgops func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnReportSetTrgops, handle, "iec_report_set_trgops")
// Already wrapped: m.ReportSetTrgops(i, bits)
```

#### `iec_report_set_buftm`

Purpose: IED-side write of report buffer time; fails if already enabled

```go
var fnReportSetBuftm func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnReportSetBuftm, handle, "iec_report_set_buftm")
// Already wrapped: m.ReportSetBuftm(i, ms)
```

#### `iec_report_set_intgpd`

Purpose: IED-side write of report integrity period; fails if already enabled

```go
var fnReportSetIntgpd func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnReportSetIntgpd, handle, "iec_report_set_intgpd")
// Already wrapped: m.ReportSetIntgpd(i, ms)
```

#### `iec_report_set_rptid`

Purpose: IED-side write of report identifier; fails if already enabled

```go
var fnReportSetRptid func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnReportSetRptid, handle, "iec_report_set_rptid")
// Already wrapped: m.ReportSetRptid(i, rptid)
```

#### `iec_report_set_datset`

Purpose: IED-side change of the report data set; fails if already enabled

```go
var fnReportSetDatset func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnReportSetDatset, handle, "iec_report_set_datset")
// Already wrapped: m.ReportSetDatset(i, datset)
```

#### `iec_report_reserve`

Purpose: IED-side reserve of a report instance

```go
var fnReportReserve func(unsafe.Pointer, int32, int32, uint32) int32
purego.RegisterLibFunc(&fnReportReserve, handle, "iec_report_reserve")
// Already wrapped: m.ReportReserve(i, resvTms, clientID)
```

#### `iec_report_reserved`

Purpose: Read report reservation

```go
var fnReportReserved func(unsafe.Pointer, int32, *int32) int32
purego.RegisterLibFunc(&fnReportReserved, handle, "iec_report_reserved")
// Already wrapped: m.ReportReserved(i)
```

#### `iec_report_set_segment_max`

Purpose: Set the content-byte limit of one segmented report; 0 uses the default 900

```go
// Purpose: Set the content-byte limit of one segmented report; 0 uses the default 900
var fnReportSetSegmentMax func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnReportSetSegmentMax, handle, "iec_report_set_segment_max")
```

#### `iec_report_gi`

Purpose: Send GI to this report instance

```go
// Purpose: Send GI to this report instance
var fnReportGi func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnReportGi, handle, "iec_report_gi")
```

#### `iec_report_buffered_count`

Purpose: Number of reports still buffered and not yet taken for this instance

```go
// Purpose: Close the report buffer wait window and send integrity reports on the integrity period
var fnReportBufferedCount func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnReportBufferedCount, handle, "iec_report_buffered_count")
```

#### `iec_report_tick`

Purpose: Close the report buffer wait window and send integrity reports on the integrity period

```go
// Purpose: Close the report buffer wait window and send integrity reports on the integrity period
var fnReportTick func(unsafe.Pointer, uint32)
purego.RegisterLibFunc(&fnReportTick, handle, "iec_report_tick")
```

#### `iec_report_encode`

Purpose: Take one report and encode it into the caller buffer

```go
// Purpose: Take one report and encode it into the caller buffer
var fnReportEncode func(unsafe.Pointer, int32, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnReportEncode, handle, "iec_report_encode")
```

#### `iec_report_encode_mms`

Purpose: Take one report and wrap it in an MMS information report (variable-list name RPT)

```go
// Purpose: Write the 8-byte entry id of the oldest buffered report into id without taking that report
var fnReportEncodeMms func(unsafe.Pointer, int32, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnReportEncodeMms, handle, "iec_report_encode_mms")
```

#### `iec_report_head_entry`

Purpose: Write the 8-byte entry id of the oldest buffered report into id without taking that report

```go
// Purpose: Write the 8-byte entry id of the oldest buffered report into id without taking that report
var fnReportHeadEntry func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnReportHeadEntry, handle, "iec_report_head_entry")
```

#### `iec_report_sync`

Purpose: Drop buffered reports whose entry id is not greater than id

```go
// Purpose: Drop buffered reports whose entry id is not greater than id
var fnReportSync func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnReportSync, handle, "iec_report_sync")
```

#### `iec_report_purge`

Purpose: Clear the buffer of this report instance

```go
// Purpose: Clear the buffer of this report instance
var fnReportPurge func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnReportPurge, handle, "iec_report_purge")
```

### GOOSE

#### `iec_goose_set_hook`

Purpose: Install the GOOSE send hook; the hook receives a complete Ethernet frame (0x88B8)

```go
// Purpose: Install the GOOSE send hook; the hook receives a complete Ethernet frame (0x88B8)
var fnGooseSetHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
purego.RegisterLibFunc(&fnGooseSetHook, handle, "iec_goose_set_hook")
```

#### `iec_goose_count`

Purpose: Number of GOOSE control blocks in the model

```go
// Purpose: Advance GOOSE retransmission on the heartbeat interval
var fnGooseCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnGooseCount, handle, "iec_goose_count")
// Already wrapped: m.GooseCount()
```

#### `iec_goose_id`

Purpose: GoID of the GoCB at index

```go
// Purpose: GoID of the GoCB at index
var fnGooseId func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnGooseId, handle, "iec_goose_id")
// Already wrapped: m.GooseId(i)
```

#### `iec_goose_item`

Purpose: MMS name LN$GO$name of the GoCB at index

```go
// Purpose: MMS name LN$GO$name of the GoCB at index
var fnGooseItem func(unsafe.Pointer, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnGooseItem, handle, "iec_goose_item")
// Already wrapped: m.GooseItem(i)
```

#### `iec_goose_datset`

Purpose: DatSet of the GoCB at index (SCL datSet name)

```go
// Purpose: DatSet of the GoCB at index (SCL datSet name)
var fnGooseDatset func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnGooseDatset, handle, "iec_goose_datset")
// Already wrapped: m.GooseDatset(i)
```

#### `iec_goose_conf_rev`

Purpose: ConfRev of the GoCB at index

```go
// Purpose: ConfRev of the GoCB at index
var fnGooseConfRev func(unsafe.Pointer, int32) uint32
purego.RegisterLibFunc(&fnGooseConfRev, handle, "iec_goose_conf_rev")
// Already wrapped: m.GooseConfRev(i)
```

#### `iec_goose_tick`

Purpose: Advance GOOSE retransmission on the heartbeat interval. This frame is not sent if members are empty or encode fails.

```go
// Purpose: Advance GOOSE retransmission on the heartbeat interval
var fnGooseTick func(unsafe.Pointer, uint32)
purego.RegisterLibFunc(&fnGooseTick, handle, "iec_goose_tick")
```

#### `iec_goose_enable`

Purpose: IED-side enable or disable GOOSE publishing

```go
// Purpose: IED-side enable or disable GOOSE publishing
var fnGooseEnable func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnGooseEnable, handle, "iec_goose_enable")
```

#### `iec_goose_enabled`

Purpose: Whether the GoCB at index is publishing

```go
// Purpose: Whether the GoCB at index is publishing
var fnGooseEnabled func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnGooseEnabled, handle, "iec_goose_enabled")
// Already wrapped: m.GooseEnabled(i)
```

#### `iec_goose_st_num`

Purpose: Current stNum of the GoCB at index

```go
// Purpose: Current stNum of the GoCB at index
var fnGooseStNum func(unsafe.Pointer, int32) uint32
purego.RegisterLibFunc(&fnGooseStNum, handle, "iec_goose_st_num")
// Already wrapped: m.GooseStNum(i)
```

#### `iec_goose_sq_num`

Purpose: Current sqNum of the GoCB at index

```go
// Purpose: Current sqNum of the GoCB at index
var fnGooseSqNum func(unsafe.Pointer, int32) uint32
purego.RegisterLibFunc(&fnGooseSqNum, handle, "iec_goose_sq_num")
// Already wrapped: m.GooseSqNum(i)
```

#### `iec_goose_info`

Purpose: IED-side read of current attributes of the GoCB at index

```go
// Purpose: IED-side read of current attributes of the GoCB at index
var fnGooseInfo func(unsafe.Pointer, int32, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnGooseInfo, handle, "iec_goose_info")
// Already wrapped: m.GooseInfo(i, info)
```

#### `iec_goose_set_min_ms`

Purpose: IED-side write of GOOSE minimum retransmission interval; fails while publishing

```go
var fnGooseSetMinMs func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnGooseSetMinMs, handle, "iec_goose_set_min_ms")
// Already wrapped: m.GooseSetMinMs(i, ms)
```

#### `iec_goose_set_max_ms`

Purpose: IED-side write of GOOSE heartbeat interval; fails while publishing

```go
var fnGooseSetMaxMs func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnGooseSetMaxMs, handle, "iec_goose_set_max_ms")
// Already wrapped: m.GooseSetMaxMs(i, ms)
```

#### `iec_goose_set_id`

Purpose: IED-side write of GoID; fails while publishing

```go
var fnGooseSetId func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnGooseSetId, handle, "iec_goose_set_id")
// Already wrapped: m.GooseSetId(i, goid)
```

#### `iec_goose_set_datset`

Purpose: IED-side change of the GOOSE data set; fails while publishing

```go
var fnGooseSetDatset func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnGooseSetDatset, handle, "iec_goose_set_datset")
// Already wrapped: m.GooseSetDatset(i, datset)
```

#### `iec_goose_set_sec`

Purpose: Set the GOOSE 62351-6 key; AES-GCM also encrypts the APDU; alg 0 turns it off

```go
var fnGooseSetSec func(unsafe.Pointer, int32, *byte, uintptr, uint32) int32
purego.RegisterLibFunc(&fnGooseSetSec, handle, "iec_goose_set_sec")
```

#### `iec_goose_set_sec_next`

Purpose: Register the next GOOSE 62351-6 key; alg 0 clears it

```go
var fnGooseSetSecNext func(unsafe.Pointer, int32, *byte, uintptr, uint32) int32
purego.RegisterLibFunc(&fnGooseSetSecNext, handle, "iec_goose_set_sec_next")
```

#### `iec_goose_decode`

Purpose: Decode a GOOSE Ethernet frame: application id, state number, retransmission number, first Boolean member

```go
// Purpose: Decode a GOOSE Ethernet frame: application id, state number, retransmission number, first Boolean member
var fnGooseDecode func(*byte, uintptr, []byte, uintptr, *int32, *int32, *int32, *int32) int32
purego.RegisterLibFunc(&fnGooseDecode, handle, "iec_goose_decode")
```

#### `iec_goose_alldata`

Purpose: Take all data members from a GOOSE frame

```go
// Purpose: Take all data members from a GOOSE frame
var fnGooseAlldata func(*byte, uintptr, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnGooseAlldata, handle, "iec_goose_alldata")
```

#### `iec_goose_apply`

Purpose: Write GOOSE allData into the model data set and ExtRef by goID

```go
// Purpose: Write GOOSE allData into the model data set and ExtRef by goID
var fnGooseApply func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnGooseApply, handle, "iec_goose_apply")
```

#### `iec_goose_live`

Purpose: Subscriber side: whether the latest frame of this GoCB is still within timeAllowedtoLive

```go
// Purpose: Take the sample data block from a sampled-value frame
var fnGooseLive func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnGooseLive, handle, "iec_goose_live")
```

#### `iec_goose_phyaddr`

Purpose: Read GoCB.DstAddress (PHYCOMADDR)

```go
// Purpose: Read GoCB.DstAddress (PHYCOMADDR)
var fnGoosePhyaddr func(unsafe.Pointer, int32, *byte, *byte, *uint16, *uint16) int32
purego.RegisterLibFunc(&fnGoosePhyaddr, handle, "iec_goose_phyaddr")
```

#### `iec_goose_set_phyaddr`

Purpose: Write GoCB.DstAddress; fails while publishing

```go
// Purpose: Write GoCB.DstAddress; fails while publishing
var fnGooseSetPhyaddr func(unsafe.Pointer, int32, *byte, uint8, uint16, uint16) int32
purego.RegisterLibFunc(&fnGooseSetPhyaddr, handle, "iec_goose_set_phyaddr")
```

### Sampled values

#### `iec_sv_alldata`

Purpose: Take the sample data block from a sampled-value frame

```go
// Purpose: Take the sample data block from a sampled-value frame
var fnSvAlldata func(*byte, uintptr, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnSvAlldata, handle, "iec_sv_alldata")
```

#### `iec_sv_set_hook`

Purpose: Install the sampled-value send hook; the hook receives a complete Ethernet frame (0x88BA)

```go
// Purpose: Install the sampled-value send hook; the hook receives a complete Ethernet frame (0x88BA)
var fnSvSetHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
purego.RegisterLibFunc(&fnSvSetHook, handle, "iec_sv_set_hook")
```

#### `iec_sv_count`

Purpose: Number of sampled-value control blocks in the model

```go
// Purpose: Number of sampled-value control blocks in the model
var fnSvCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSvCount, handle, "iec_sv_count")
// Already wrapped: m.SvCount()
```

#### `iec_sv_id`

Purpose: svID of the SvCB at index

```go
// Purpose: svID of the SvCB at index
var fnSvId func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnSvId, handle, "iec_sv_id")
// Already wrapped: m.SvId(i)
```

#### `iec_sv_item`

Purpose: MMS name LN$MS$name or LN$US$name of the SvCB at index

```go
// Purpose: MMS name LN$MS$name or LN$US$name of the SvCB at index
var fnSvItem func(unsafe.Pointer, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnSvItem, handle, "iec_sv_item")
// Already wrapped: m.SvItem(i)
```

#### `iec_sv_datset`

Purpose: DatSet of the SvCB at index (SCL datSet name)

```go
// Purpose: DatSet of the SvCB at index (SCL datSet name)
var fnSvDatset func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnSvDatset, handle, "iec_sv_datset")
// Already wrapped: m.SvDatset(i)
```

#### `iec_sv_conf_rev`

Purpose: ConfRev of the SvCB at index

```go
// Purpose: ConfRev of the SvCB at index
var fnSvConfRev func(unsafe.Pointer, int32) uint32
purego.RegisterLibFunc(&fnSvConfRev, handle, "iec_sv_conf_rev")
// Already wrapped: m.SvConfRev(i)
```

#### `iec_sv_set_92le`

Purpose: Turn 9-2LE integer-channel packing on or off

```go
// Purpose: Turn 9-2LE integer-channel packing on or off
var fnSvSet92Le func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnSvSet92Le, handle, "iec_sv_set_92le")
```

#### `iec_sv_92le_pack`

Purpose: Pack current, voltage, and quality into a 9-2LE sample block

```go
// Purpose: Pack current, voltage, and quality into a 9-2LE sample block
var fnSv92LePack func(*int32, *int32, int32, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnSv92LePack, handle, "iec_sv_92le_pack")
```

#### `iec_sv_92le_get`

Purpose: Take amplitude and quality of channel ch from a 9-2LE sample block

```go
// Purpose: Take amplitude and quality of channel ch from a 9-2LE sample block
var fnSv92LeGet func(*byte, uintptr, int32, *int32, *int32) int32
purego.RegisterLibFunc(&fnSv92LeGet, handle, "iec_sv_92le_get")
```

#### `iec_sv_publish`

Purpose: Publish the current sample queue of this SvCB as one Ethernet frame. Returns an error if data-set members are empty or packing fails.

```go
// Purpose: Publish the current sample queue of this SvCB as one Ethernet frame
var fnSvPublish func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvPublish, handle, "iec_sv_publish")
```

#### `iec_sv_set_sec`

Purpose: Set the sampled-value 62351-6 key; AES-GCM also encrypts the APDU; same parameters as iec_goose_set_sec

```go
var fnSvSetSec func(unsafe.Pointer, int32, *byte, uintptr, uint32) int32
purego.RegisterLibFunc(&fnSvSetSec, handle, "iec_sv_set_sec")
```

#### `iec_sv_set_sec_next`

Purpose: Register the next sampled-value 62351-6 key; same parameters as iec_sv_set_sec

```go
var fnSvSetSecNext func(unsafe.Pointer, int32, *byte, uintptr, uint32) int32
purego.RegisterLibFunc(&fnSvSetSecNext, handle, "iec_sv_set_sec_next")
```

#### `iec_sv_enable`

Purpose: IED-side enable or disable sampled-value publishing

```go
// Purpose: IED-side enable or disable sampled-value publishing
var fnSvEnable func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnSvEnable, handle, "iec_sv_enable")
```

#### `iec_sv_enabled`

Purpose: Whether the SvCB at index is publishing

```go
// Purpose: Whether the SvCB at index is publishing
var fnSvEnabled func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvEnabled, handle, "iec_sv_enabled")
// Already wrapped: m.SvEnabled(i)
```

#### `iec_sv_smp_cnt`

Purpose: Current smpCnt of the SvCB at index

```go
// Purpose: Current smpCnt of the SvCB at index
var fnSvSmpCnt func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvSmpCnt, handle, "iec_sv_smp_cnt")
// Already wrapped: m.SvSmpCnt(i)
```

#### `iec_sv_smp_rate`

Purpose: SmpRate of the SvCB at index

```go
// Purpose: SmpRate of the SvCB at index
var fnSvSmpRate func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvSmpRate, handle, "iec_sv_smp_rate")
// Already wrapped: m.SvSmpRate(i)
```

#### `iec_sv_smp_mod`

Purpose: SmpMod of the SvCB at index (Ed1 returns 0)

```go
// Purpose: SmpMod of the SvCB at index
var fnSvSmpMod func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvSmpMod, handle, "iec_sv_smp_mod")
// Already wrapped: m.SvSmpMod(i)
```

#### `iec_sv_noasdu`

Purpose: noASDU of the SvCB at index

```go
// Purpose: noASDU of the SvCB at index
var fnSvNoasdu func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvNoasdu, handle, "iec_sv_noasdu")
// Already wrapped: m.SvNoasdu(i)
```

#### `iec_sv_info`

Purpose: IED-side read of current attributes of the SvCB at index

```go
// Purpose: IED-side read of current attributes of the SvCB at index
var fnSvInfo func(unsafe.Pointer, int32, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnSvInfo, handle, "iec_sv_info")
// Already wrapped: m.SvInfo(i, info)
```

#### `iec_sv_set_smp_rate`

Purpose: IED-side write of sample rate; fails while publishing

```go
var fnSvSetSmpRate func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnSvSetSmpRate, handle, "iec_sv_set_smp_rate")
// Already wrapped: m.SvSetSmpRate(i, rate)
```

#### `iec_sv_set_id`

Purpose: IED-side write of svID; fails while publishing

```go
var fnSvSetId func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnSvSetId, handle, "iec_sv_set_id")
// Already wrapped: m.SvSetId(i, svid)
```

#### `iec_sv_set_smp_mod`

Purpose: IED-side write of sample mode; fails on Ed1 or while publishing

```go
var fnSvSetSmpMod func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnSvSetSmpMod, handle, "iec_sv_set_smp_mod")
// Already wrapped: m.SvSetSmpMod(i, mod)
```

#### `iec_sv_set_smp_synch`

Purpose: IED-side write of sample sync identifier; fails while publishing

```go
var fnSvSetSmpSynch func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnSvSetSmpSynch, handle, "iec_sv_set_smp_synch")
// Already wrapped: m.SvSetSmpSynch(i, synch)
```

#### `iec_sv_set_datset`

Purpose: IED-side change of the sampled-value data set; fails while publishing

```go
var fnSvSetDatset func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnSvSetDatset, handle, "iec_sv_set_datset")
// Already wrapped: m.SvSetDatset(i, datset)
```

#### `iec_sv_reserve`

Purpose: IED-side reserve of unicast sampled values; fails for MSVCB

```go
var fnSvReserve func(unsafe.Pointer, int32, int32, uint32) int32
purego.RegisterLibFunc(&fnSvReserve, handle, "iec_sv_reserve")
// Already wrapped: m.SvReserve(i, on, clientID)
```

#### `iec_sv_reserved`

Purpose: Read unicast sampled-value reservation

```go
var fnSvReserved func(unsafe.Pointer, int32, *int32) int32
purego.RegisterLibFunc(&fnSvReserved, handle, "iec_sv_reserved")
// Already wrapped: m.SvReserved(i)
```

#### `iec_sv_decode`

Purpose: Decode a sampled-value Ethernet frame: sample id, sample count, sample content

```go
// Purpose: Decode a sampled-value Ethernet frame: sample id, sample count, sample content
var fnSvDecode func(*byte, uintptr, []byte, uintptr, *uint16, *byte, *uintptr) int32
purego.RegisterLibFunc(&fnSvDecode, handle, "iec_sv_decode")
```

#### `iec_sv_apply`

Purpose: Write sampled values into the matching SvCB data set by svID/APPID/confRev

```go
// Purpose: Write sampled values into the matching SvCB data set by svID/APPID/confRev
var fnSvApply func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnSvApply, handle, "iec_sv_apply")
```

#### `iec_sv_live`

Purpose: Subscriber side: whether the latest frame of this SvCB has not timed out (default 1 second)

```go
// Purpose: Subscriber side: whether the latest frame of this SvCB has not timed out (default 1 second)
var fnSvLive func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnSvLive, handle, "iec_sv_live")
```

#### `iec_sv_phyaddr`

Purpose: Read SvCB.DstAddress (PHYCOMADDR)

```go
// Purpose: Read SvCB.DstAddress (PHYCOMADDR)
var fnSvPhyaddr func(unsafe.Pointer, int32, *byte, *byte, *uint16, *uint16) int32
purego.RegisterLibFunc(&fnSvPhyaddr, handle, "iec_sv_phyaddr")
```

#### `iec_sv_set_phyaddr`

Purpose: Write SvCB.DstAddress; fails while publishing

```go
// Purpose: Write SvCB.DstAddress; fails while publishing
var fnSvSetPhyaddr func(unsafe.Pointer, int32, *byte, uint8, uint16, uint16) int32
purego.RegisterLibFunc(&fnSvSetPhyaddr, handle, "iec_sv_set_phyaddr")
```

### Ethernet framing

#### `iec_eth_apdu`

Purpose: Take the APDU from an Ethernet frame

```go
// Purpose: Take the APDU from an Ethernet frame
var fnEthApdu func(*byte, uintptr, int32, int32, int32, int32, uint16, uint16, uint16, *byte, uintptr, int32) unsafe.Pointer
purego.RegisterLibFunc(&fnEthApdu, handle, "iec_eth_apdu")
```

#### `iec_eth_find`

Purpose: Open an Ethernet port by NIC name or index

```go
// Purpose: Open an Ethernet port by NIC name or index
var fnEthFind func(*byte, uintptr, uint16, *uintptr) int32
purego.RegisterLibFunc(&fnEthFind, handle, "iec_eth_find")
```

#### `iec_eth_apdu_body`

Purpose: Take the APDU body from an Ethernet frame (strip the 9-2 header)

```go
// Purpose: Take the APDU body from an Ethernet frame (strip the 9-2 header)
var fnEthApduBody func(*byte, uintptr, uint16, *byte, *uintptr) int32
purego.RegisterLibFunc(&fnEthApduBody, handle, "iec_eth_apdu_body")
```

#### `iec_eth_92hdr`

Purpose: Build a 9-2 Ethernet header

```go
// Purpose: Build a 9-2 Ethernet header
var fnEth92Hdr func(*byte, uintptr, uint16, *uint16, *int32) int32
purego.RegisterLibFunc(&fnEth92Hdr, handle, "iec_eth_92hdr")
```

#### `iec_eth_vlans`

Purpose: List local VLAN ports

```go
// Purpose: List local VLAN ports
var fnEthVlans func(*byte, uintptr, *uint16, *uint16, *byte) int32
purego.RegisterLibFunc(&fnEthVlans, handle, "iec_eth_vlans")
```

#### `iec_eth_tci`

Purpose: Build or parse VLAN TCI

```go
// Purpose: Build or parse VLAN TCI
var fnEthTci func(*byte, uintptr, *uint16, *uint16) int32
purego.RegisterLibFunc(&fnEthTci, handle, "iec_eth_tci")
```

#### `iec_eth_macs`

Purpose: List local Ethernet-port MACs

```go
// Purpose: List local Ethernet-port MACs
var fnEthMacs func(*byte, uintptr, *byte, *byte) int32
purego.RegisterLibFunc(&fnEthMacs, handle, "iec_eth_macs")
```

#### `iec_parse_mac`

Purpose: Parse MAC text into 6 bytes

```go
// Purpose: Parse MAC text into 6 bytes
var fnParseMac func(string, int32) int32
purego.RegisterLibFunc(&fnParseMac, handle, "iec_parse_mac")
```

#### `iec_parse_appid`

Purpose: Parse APPID text into a 16-bit integer

```go
// Purpose: Parse APPID text into a 16-bit integer
var fnParseAppid func(string, *uint16) int32
purego.RegisterLibFunc(&fnParseAppid, handle, "iec_parse_appid")
```

### In-process logs and files

#### `iec_lcb_count`

Purpose: Number of log control blocks in the model

```go
// Purpose: Number of log control blocks in the model
var fnLcbCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnLcbCount, handle, "iec_lcb_count")
// Already wrapped: m.LcbCount()
```

#### `iec_lcb_id`

Purpose: LogRef of the LCB at index (SCL logName)

```go
// Purpose: LogRef of the LCB at index (SCL logName)
var fnLcbId func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnLcbId, handle, "iec_lcb_id")
// Already wrapped: m.LcbId(i)
```

#### `iec_lcb_item`

Purpose: MMS name LN$LG$name of the LCB at index

```go
// Purpose: MMS name LN$LG$name of the LCB at index
var fnLcbItem func(unsafe.Pointer, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnLcbItem, handle, "iec_lcb_item")
// Already wrapped: m.LcbItem(i)
```

#### `iec_lcb_datset`

Purpose: DatSet of the LCB at index (SCL datSet name)

```go
// Purpose: DatSet of the LCB at index (SCL datSet name)
var fnLcbDatset func(unsafe.Pointer, int32) string
purego.RegisterLibFunc(&fnLcbDatset, handle, "iec_lcb_datset")
// Already wrapped: m.LcbDatset(i)
```

#### `iec_lcb_enabled`

Purpose: Whether the LCB at index is logging

```go
// Purpose: Whether the LCB at index is logging
var fnLcbEnabled func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnLcbEnabled, handle, "iec_lcb_enabled")
// Already wrapped: m.LcbEnabled(i)
```

#### `iec_lcb_enable`

Purpose: IED-side enable or disable logging

```go
// Purpose: IED-side enable or disable logging
var fnLcbEnable func(unsafe.Pointer, int32, int32) int32
purego.RegisterLibFunc(&fnLcbEnable, handle, "iec_lcb_enable")
// Already wrapped: m.LcbEnable(i, enabled)
```

#### `iec_lcb_info`

Purpose: IED-side read of current attributes of the LCB at index

```go
// Purpose: IED-side read of current attributes of the LCB at index
var fnLcbInfo func(unsafe.Pointer, int32, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnLcbInfo, handle, "iec_lcb_info")
// Already wrapped: m.LcbInfo(i, info)
```

#### `iec_lcb_set_trgops`

Purpose: IED-side write of log trigger options; fails while logging

```go
var fnLcbSetTrgops func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnLcbSetTrgops, handle, "iec_lcb_set_trgops")
// Already wrapped: m.LcbSetTrgops(i, bits)
```

#### `iec_lcb_set_intgpd`

Purpose: IED-side write of log integrity period; fails while logging

```go
var fnLcbSetIntgpd func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnLcbSetIntgpd, handle, "iec_lcb_set_intgpd")
// Already wrapped: m.LcbSetIntgpd(i, ms)
```

#### `iec_lcb_set_buftm`

Purpose: IED-side write of log buffer time; fails while logging. When greater than 0, entries are written only when the timer expires.

```go
var fnLcbSetBuftm func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnLcbSetBuftm, handle, "iec_lcb_set_buftm")
// Already wrapped: m.LcbSetBuftm(i, ms)
```

#### `iec_lcb_set_datset`

Purpose: IED-side change of the log data set; fails while logging

```go
var fnLcbSetDatset func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnLcbSetDatset, handle, "iec_lcb_set_datset")
// Already wrapped: m.LcbSetDatset(i, datset)
```

#### `iec_lcb_set_logref`

Purpose: IED-side write of the log reference; fails while logging

```go
var fnLcbSetLogref func(unsafe.Pointer, int32, string) int32
purego.RegisterLibFunc(&fnLcbSetLogref, handle, "iec_lcb_set_logref")
// Already wrapped: m.LcbSetLogref(i, logref)
```

#### `iec_lcb_set_optflds`

Purpose: IED-side write of log optional fields; fails while logging

```go
var fnLcbSetOptflds func(unsafe.Pointer, int32, uint32) int32
purego.RegisterLibFunc(&fnLcbSetOptflds, handle, "iec_lcb_set_optflds")
// Already wrapped: m.LcbSetOptflds(i, bits)
```

#### `iec_log_write`

Purpose: Append one text entry to the named in-process log. Time is Unix seconds.

```go
// Purpose: Append one text entry to the named in-process log. Time is Unix seconds.
var fnLogWrite func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnLogWrite, handle, "iec_log_write")
```

#### `iec_log_count`

Purpose: Read the current entry count of the named in-process log

```go
// Purpose: Read the current entry count of the named in-process log
var fnLogCount func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnLogCount, handle, "iec_log_count")
```

#### `iec_log_status`

Purpose: IED-side Journal status

```go
purego.RegisterLibFunc(&fnLogStatus, handle, "iec_log_status")
// Already wrapped: m.LogStatus(name)
```

#### `iec_file_add`

Purpose: Add an in-process file copy to the model

```go
// Purpose: Add an in-process file copy to the model
var fnFileAdd func(unsafe.Pointer, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnFileAdd, handle, "iec_file_add")
```

#### `iec_file_get`

Purpose: Take in-process file content and length by file name

```go
// Purpose: Take in-process file content and length by file name
var fnFileGet func(unsafe.Pointer, string, *byte, *uintptr) int32
purego.RegisterLibFunc(&fnFileGet, handle, "iec_file_get")
```

#### `iec_file_delete`

Purpose: Delete an in-process file from the model

```go
// Purpose: Delete an in-process file from the model
var fnFileDelete func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnFileDelete, handle, "iec_file_delete")
```

#### `iec_file_rename`

Purpose: Rename an in-process file (from old name, to new name)

```go
// Purpose: Rename an in-process file (from old name, to new name)
var fnFileRename func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnFileRename, handle, "iec_file_rename")
```

#### `iec_log_read`

Purpose: IED-side read of all log annotations

```go
var fnLogRead func(unsafe.Pointer, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnLogRead, handle, "iec_log_read")
// Already wrapped: m.LogRead(name)
```

#### `iec_log_clear`

Purpose: IED-side initializeJournal

```go
var fnLogClear func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnLogClear, handle, "iec_log_clear")
// Already wrapped: m.LogClear(name)
```

#### `iec_file_dir`

Purpose: In-process file directory

```go
var fnFileDir func(unsafe.Pointer, *byte, uintptr) int32
purego.RegisterLibFunc(&fnFileDir, handle, "iec_file_dir")
// Already wrapped: m.FileDir()
```

### Runtime tick

#### `iec_runtime_tick`

Purpose: Advance control timeouts, report periods, and GOOSE retransmission

```go
// Purpose: Advance control timeouts, report periods, and GOOSE retransmission
var fnRuntimeTick func(unsafe.Pointer, uint32)
purego.RegisterLibFunc(&fnRuntimeTick, handle, "iec_runtime_tick")
```

### MMS server

#### `iec_server_create`

Purpose: Create an MMS server from the model; returns NULL on failure

```go
// Purpose: Create an MMS server from the model; returns NULL on failure
var fnServerCreate func(unsafe.Pointer) unsafe.Pointer
purego.RegisterLibFunc(&fnServerCreate, handle, "iec_server_create")
```

#### `iec_server_destroy`

Purpose: Stop listening and free the server

```go
// Purpose: Stop listening and free the server
var fnServerDestroy func(unsafe.Pointer)
purego.RegisterLibFunc(&fnServerDestroy, handle, "iec_server_destroy")
```

#### `iec_server_listen`

Purpose: Bind IP/port and start listening; port 0 lets the OS assign

```go
// Purpose: Bind IP/port and start listening; port 0 lets the OS assign
var fnServerListen func(unsafe.Pointer, string, uint16) int32
purego.RegisterLibFunc(&fnServerListen, handle, "iec_server_listen")
```

#### `iec_server_port`

Purpose: Read the actual listen port

```go
// Purpose: Read the actual listen port
var fnServerPort func(unsafe.Pointer) uint16
purego.RegisterLibFunc(&fnServerPort, handle, "iec_server_port")
```

#### `iec_server_conn_count`

Purpose: Number of accepted MMS connections (including those not yet associated)

```go
// Purpose: Number of accepted MMS connections (including those not yet associated)
var fnServerConnCount func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnServerConnCount, handle, "iec_server_conn_count")
```

#### `iec_server_set_max_conn`

Purpose: Set the maximum simultaneous MMS connections, clamped to 1-IEC_MMS_ASSOC_MAX

```go
// Purpose: Set the maximum simultaneous MMS connections, clamped to 1-IEC_MMS_ASSOC_MAX
var fnServerSetMaxConn func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnServerSetMaxConn, handle, "iec_server_set_max_conn")
```

#### `iec_server_set_assoc_hook`

Purpose: Install association establish/teardown notification; empty fn cancels

```go
// Purpose: Install association establish/teardown notification; empty fn cancels
var fnServerSetAssocHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
purego.RegisterLibFunc(&fnServerSetAssocHook, handle, "iec_server_set_assoc_hook")
```

#### `iec_server_set_keepalive`

Purpose: Set server TCP keepalive; idle_s 0 turns it off

```go
// Purpose: Server performs the encrypted handshake before PDU transfer
var fnServerSetKeepalive func(unsafe.Pointer, int32, int32, int32) int32
purego.RegisterLibFunc(&fnServerSetKeepalive, handle, "iec_server_set_keepalive")
```

#### `iec_server_set_tls`

Purpose: Server performs the encrypted handshake before PDU transfer. A too-long path fails without truncating

```go
// Purpose: Server performs the encrypted handshake before PDU transfer
var fnServerSetTls func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnServerSetTls, handle, "iec_server_set_tls")
```

#### `iec_server_set_tls_ca`

Purpose: Mutual TLS: require a client certificate during the handshake

```go
var fnServerSetTlsCa func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnServerSetTlsCa, handle, "iec_server_set_tls_ca")
```

#### `iec_server_set_password`

Purpose: Set the server ACSE password; empty string means no authentication. At most 255; too long fails without truncating

```go
// Purpose: Set the server ACSE password; empty string means no authentication
var fnServerSetPassword func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnServerSetPassword, handle, "iec_server_set_password")
```

#### `iec_server_set_acse_cert`

Purpose: IEC 62351-4: server ACSE certificate

```go
var fnServerSetAcseCert func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnServerSetAcseCert, handle, "iec_server_set_acse_cert")
```

#### `iec_server_set_osi`

Purpose: Set TSEL/SSEL/PSEL/AP-title used by server COTP CC/AARE

```go
// Purpose: Set TSEL/SSEL/PSEL/AP-title used by server COTP CC/AARE
var fnServerSetOsi func(unsafe.Pointer, string, string, string, string, int32) int32
purego.RegisterLibFunc(&fnServerSetOsi, handle, "iec_server_set_osi")
```

#### `iec_tls_supported`

Purpose: Whether this build can do an MMS TLS client handshake

```go
// Purpose: Whether this build can do an MMS TLS client handshake
var fnTlsSupported func() int32
purego.RegisterLibFunc(&fnTlsSupported, handle, "iec_tls_supported")
```

#### `iec_server_poll`

Purpose: Handle one socket event on the calling thread; timeout_ms 0 scans once. If report encode fails, drop the oldest buffered report of that instance.

```go
// Purpose: Handle one socket event on the calling thread; timeout_ms 0 scans once
var fnServerPoll func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnServerPoll, handle, "iec_server_poll")
```

#### `iec_server_set_nonblock`

Purpose: Server sockets receive without blocking; default off. TLS connections still block.

```go
// Purpose: Server sockets receive without blocking; default off
purego.RegisterLibFunc(&IecServerSetNonblock, handle, "iec_server_set_nonblock")
```

#### `iec_server_nonblock`

Purpose: Whether the server receives without blocking. A NULL handle returns 0.

```go
// Purpose: Whether the server receives without blocking
purego.RegisterLibFunc(&IecServerNonblock, handle, "iec_server_nonblock")
```

#### `iec_server_request_stop`

Purpose: Request that the poll loop stop

```go
// Purpose: Request that the poll loop stop
var fnServerRequestStop func(unsafe.Pointer)
purego.RegisterLibFunc(&fnServerRequestStop, handle, "iec_server_request_stop")
```

#### `iec_server_running`

Purpose: Whether the server is still running

```go
// Purpose: Whether the server is still running
var fnServerRunning func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnServerRunning, handle, "iec_server_running")
```

### MMS client: connection and session

#### `iec_client_set_keepalive`

Purpose: Set client TCP keepalive, same parameters as the server

```go
// Purpose: Write the authentication password into the association request
var fnClientSetKeepalive func(unsafe.Pointer, int32, int32, int32) int32
purego.RegisterLibFunc(&fnClientSetKeepalive, handle, "iec_client_set_keepalive")
```

#### `iec_client_set_password`

Purpose: Write the authentication password into the association request. At most 255; too long fails without truncating

```go
// Purpose: Write the authentication password into the association request
var fnClientSetPassword func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnClientSetPassword, handle, "iec_client_set_password")
```

#### `iec_client_set_acse_cert`

Purpose: IEC 62351-4: client ACSE certificate

```go
var fnClientSetAcseCert func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientSetAcseCert, handle, "iec_client_set_acse_cert")
```

#### `iec_client_set_osi`

Purpose: Set transport/session/presentation selectors and the object title

```go
// Purpose: Set transport/session/presentation selectors and the object title
var fnClientSetOsi func(unsafe.Pointer, string, string, string, string, int32) int32
purego.RegisterLibFunc(&fnClientSetOsi, handle, "iec_client_set_osi")
```

#### `iec_client_create`

Purpose: Create an MMS client; returns NULL on failure

```go
// Purpose: Create an MMS client; returns NULL on failure
var fnClientCreate func() unsafe.Pointer
purego.RegisterLibFunc(&fnClientCreate, handle, "iec_client_create")
```

#### `iec_client_destroy`

Purpose: Close the connection and free the client

```go
// Purpose: Close the connection and free the client
var fnClientDestroy func(unsafe.Pointer)
purego.RegisterLibFunc(&fnClientDestroy, handle, "iec_client_destroy")
```

#### `iec_client_connect`

Purpose: Complete TCP, COTP, and MMS association

```go
// Purpose: Perform the encrypted handshake, then complete association
var fnClientConnect func(unsafe.Pointer, string, uint16, int32) int32
purego.RegisterLibFunc(&fnClientConnect, handle, "iec_client_connect")
```

#### `iec_client_connect_tls`

Purpose: Perform the encrypted handshake, then complete association

```go
// Purpose: Perform the encrypted handshake, then complete association
var fnClientConnectTls func(unsafe.Pointer, string, uint16, int32, string) int32
purego.RegisterLibFunc(&fnClientConnectTls, handle, "iec_client_connect_tls")
```

#### `iec_client_set_tls`

Purpose: Set the client certificate sent later by connect_tls

```go
var fnClientSetTls func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientSetTls, handle, "iec_client_set_tls")
```

#### `iec_client_max_pdu`

Purpose: MMS PDU limit negotiated at association

```go
// Purpose: MMS PDU limit negotiated at association
var fnClientMaxPdu func(unsafe.Pointer) uint32
purego.RegisterLibFunc(&fnClientMaxPdu, handle, "iec_client_max_pdu")
```

#### `iec_client_outstanding`

Purpose: Outstanding confirmed-request limit negotiated at association

```go
// Purpose: Outstanding confirmed-request limit negotiated at association
var fnClientOutstanding func(unsafe.Pointer) uint32
purego.RegisterLibFunc(&fnClientOutstanding, handle, "iec_client_outstanding")
```

#### `iec_client_read_report`

Purpose: Read one information report sent unsolicited by the server

```go
// Purpose: Read one information report sent unsolicited by the server
var fnClientReadReport func(unsafe.Pointer, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientReadReport, handle, "iec_client_read_report")
```

#### `iec_client_close`

Purpose: Close the connection without freeing the client object

```go
// Purpose: Cancel the last unfinished confirmed request; the connection remains usable
var fnClientClose func(unsafe.Pointer)
purego.RegisterLibFunc(&fnClientClose, handle, "iec_client_close")
```

#### `iec_client_cancel`

Purpose: Cancel the last unfinished confirmed request; the connection remains usable

```go
// Purpose: Cancel the last unfinished confirmed request; the connection remains usable
var fnClientCancel func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientCancel, handle, "iec_client_cancel")
```

#### `iec_client_last_invoke`

Purpose: invokeID of the last confirmed request sent; 0 if none has been sent

```go
// Purpose: invokeID of the last confirmed request sent; 0 if none has been sent
var fnClientLastInvoke func(unsafe.Pointer) uint32
purego.RegisterLibFunc(&fnClientLastInvoke, handle, "iec_client_last_invoke")
```

#### `iec_client_post_read`

Purpose: Send a read request without receiving the response; occupies one outstanding slot

```go
// Purpose: Send a read request without receiving the response; occupies one outstanding slot
var fnClientPostRead func(unsafe.Pointer, *byte, *byte) int32
purego.RegisterLibFunc(&fnClientPostRead, handle, "iec_client_post_read")
```

#### `iec_client_post_write`

Purpose: Send a write request without receiving the response; occupies one outstanding slot

```go
var fnClientPostWrite func(unsafe.Pointer, *byte, *byte, *byte, uintptr) int32
purego.RegisterLibFunc(&fnClientPostWrite, handle, "iec_client_post_write")
```

#### `iec_client_wait_mms`

Purpose: Receive one MMS PDU (used with post_read / post_write)

```go
// Purpose: Receive one MMS PDU (used with post_read / post_write)
var fnClientWaitMms func(unsafe.Pointer, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientWaitMms, handle, "iec_client_wait_mms")
```

#### `iec_client_set_nonblock`

Purpose: Client sockets receive without blocking; default off

```go
var fnClientSetNonblock func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientSetNonblock, handle, "iec_client_set_nonblock")
```

#### `iec_client_nonblock`

Purpose: Whether the client receives without blocking

```go
var fnClientNonblock func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientNonblock, handle, "iec_client_nonblock")
```

#### `iec_client_poll`

Purpose: Scan the socket once in non-blocking mode

```go
var fnClientPoll func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientPoll, handle, "iec_client_poll")
```

#### `iec_client_cancel_invoke`

Purpose: Cancel the outstanding confirmed request of the named invoke

```go
// Purpose: Cancel the outstanding confirmed request of the named invoke
var fnClientCancelInvoke func(unsafe.Pointer, uint32) int32
purego.RegisterLibFunc(&fnClientCancelInvoke, handle, "iec_client_cancel_invoke")
```

#### `iec_trk_last`

Purpose: Read the last service tracking record; service is IEC_TRK_NONE if none was recorded

```go
// Purpose: Force-abort the association; after success, no more requests are sent
var fnTrkLast func(unsafe.Pointer, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnTrkLast, handle, "iec_trk_last")
```

#### `iec_client_abort`

Purpose: Force-abort the association; after success, no more requests are sent

```go
// Purpose: Force-abort the association; after success, no more requests are sent
var fnClientAbort func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientAbort, handle, "iec_client_abort")
```

#### `iec_client_release`

Purpose: Release the association normally; after success, no more requests are sent

```go
// Purpose: Release the association normally; after success, no more requests are sent
var fnClientRelease func(unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientRelease, handle, "iec_client_release")
```

#### `iec_client_last_error`

Purpose: Last client error text; empty string if there is no error

```go
// Purpose: Last client error text; empty string if there is no error
var fnClientLastError func(unsafe.Pointer) string
purego.RegisterLibFunc(&fnClientLastError, handle, "iec_client_last_error")
```

### MMS client: data sets

#### `iec_client_dataset_names`

Purpose: List data-set names under this domain

```go
// Purpose: List data-set names under this domain
var fnClientDatasetNames func(unsafe.Pointer, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDatasetNames, handle, "iec_client_dataset_names")
```

#### `iec_client_read_dataset`

Purpose: Read current values of all data-set members

```go
// Purpose: Read current values of all data-set members
var fnClientReadDataset func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientReadDataset, handle, "iec_client_read_dataset")
```

#### `iec_client_dataset_dir`

Purpose: List data-set member names

```go
// Purpose: List data-set member names
var fnClientDatasetDir func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDatasetDir, handle, "iec_client_dataset_dir")
```

#### `iec_client_create_dataset`

Purpose: Create a data set

```go
// Purpose: Write current values of all data-set members
var fnClientCreateDataset func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientCreateDataset, handle, "iec_client_create_dataset")
```

#### `iec_client_write_dataset`

Purpose: Write current values of all data-set members

```go
// Purpose: Write current values of all data-set members
var fnClientWriteDataset func(unsafe.Pointer, string, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnClientWriteDataset, handle, "iec_client_write_dataset")
```

#### `iec_client_delete_dataset`

Purpose: Delete a data set

```go
// Purpose: Open a remote file and write out the handle and length
var fnClientDeleteDataset func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientDeleteDataset, handle, "iec_client_delete_dataset")
```

### MMS client: files

#### `iec_client_file_open`

Purpose: Open a remote file and write out the handle and length

```go
// Purpose: Open a remote file and write out the handle and length
var fnClientFileOpen func(unsafe.Pointer, string, *int32, *int32) int32
purego.RegisterLibFunc(&fnClientFileOpen, handle, "iec_client_file_open")
```

#### `iec_client_file_read`

Purpose: Read one chunk of remote file content by handle

```go
// Purpose: Read one chunk of remote file content by handle
var fnClientFileRead func(unsafe.Pointer, int32, *byte, uintptr, *uintptr, *int32) int32
purego.RegisterLibFunc(&fnClientFileRead, handle, "iec_client_file_read")
```

#### `iec_client_file_close`

Purpose: Close a remote file handle

```go
// Purpose: Close a remote file handle
var fnClientFileClose func(unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientFileClose, handle, "iec_client_file_close")
```

#### `iec_client_file_delete`

Purpose: Delete a remote file

```go
// Purpose: Delete a remote file
var fnClientFileDelete func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnClientFileDelete, handle, "iec_client_file_delete")
```

#### `iec_client_file_rename`

Purpose: Rename a remote file

```go
// Purpose: Rename a remote file
var fnClientFileRename func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientFileRename, handle, "iec_client_file_rename")
```

#### `iec_client_file_dir`

Purpose: List remote file names

```go
// Purpose: List remote file names
var fnClientFileDir func(unsafe.Pointer, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientFileDir, handle, "iec_client_file_dir")
```

#### `iec_client_file_attr`

Purpose: Read remote file length and last-modified time

```go
// Purpose: Read remote file length and last-modified time
var fnClientFileAttr func(unsafe.Pointer, string, *int32, *int32) int32
purego.RegisterLibFunc(&fnClientFileAttr, handle, "iec_client_file_attr")
```

#### `iec_client_file_obtain`

Purpose: Pull the source file to the server destination name (peer fetch or in-process copy)

```go
// Purpose: Pull the source file to the server destination name (peer fetch or in-process copy)
var fnClientFileObtain func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientFileObtain, handle, "iec_client_file_obtain")
```

#### `iec_client_file_add`

Purpose: Prepare a file on the client side for the peer to pull

```go
// Purpose: Prepare a file on the client side for the peer to pull
var fnClientFileAdd func(unsafe.Pointer, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnClientFileAdd, handle, "iec_client_file_add")
```

#### `iec_client_set_file_chunk`

Purpose: Set the FileRead chunk size used when this client serves files

```go
purego.RegisterLibFunc(&fn, handle, "iec_client_set_file_chunk")
```

#### `iec_client_file_chunk`

Purpose: Read the FileRead chunk size used when this client serves files

```go
purego.RegisterLibFunc(&fn, handle, "iec_client_file_chunk")
```

#### `iec_client_file_get`

Purpose: GetFile: FileOpen/FileRead/FileClose in sequence and write the content to dst

```go
// Purpose: Read current attributes of a buffered or unbuffered report control block
var fnClientFileGet func(unsafe.Pointer, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientFileGet, handle, "iec_client_file_get")
```

### MMS client: control blocks and setting groups

#### `iec_client_get_rcb`

Purpose: Read current attributes of a buffered or unbuffered report control block. Any item failure fails the whole call.

```go
// Purpose: Read current attributes of a buffered or unbuffered report control block. Any item failure fails the whole call.
var fnClientGetRcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientGetRcb, handle, "iec_client_get_rcb")
```

#### `iec_client_get_gocb`

Purpose: Read current attributes of a GOOSE control block

```go
// Purpose: Read current attributes of a GOOSE control block
var fnClientGetGocb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientGetGocb, handle, "iec_client_get_gocb")
```

#### `iec_client_get_svcb`

Purpose: Read current attributes of a multicast or unicast sampled-value control block

```go
// Purpose: Read current attributes of a multicast or unicast sampled-value control block
var fnClientGetSvcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientGetSvcb, handle, "iec_client_get_svcb")
```

#### `iec_client_get_sgcb`

Purpose: Read current attributes of a setting-group control block

```go
// Purpose: Read current attributes of a setting-group control block
var fnClientGetSgcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientGetSgcb, handle, "iec_client_get_sgcb")
```

#### `iec_client_sg_select_active`

Purpose: Switch the setting group currently in effect; group numbers start at 1

```go
// Purpose: Switch the setting group currently in effect; group numbers start at 1
var fnClientSgSelectActive func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSgSelectActive, handle, "iec_client_sg_select_active")
```

#### `iec_client_sg_select_edit`

Purpose: Select the setting group to edit; group numbers start at 1

```go
// Purpose: Select the setting group to edit; group numbers start at 1
var fnClientSgSelectEdit func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSgSelectEdit, handle, "iec_client_sg_select_edit")
```

#### `iec_client_sg_confirm`

Purpose: Confirm the edit group; new settings are read only after switching to the active group

```go
// Purpose: Confirm the edit group; new settings are read only after switching to the active group
var fnClientSgConfirm func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientSgConfirm, handle, "iec_client_sg_confirm")
```

#### `iec_client_get_lcb`

Purpose: Read current attributes of a log control block

```go
// Purpose: Read current attributes of a log control block
var fnClientGetLcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientGetLcb, handle, "iec_client_get_lcb")
```

#### `iec_client_cb_enable`

Purpose: Enable or disable a control block: report sending, GOOSE publishing, sampled-value publishing, logging

```go
// Purpose: Enable or disable a control block: report sending, GOOSE publishing, sampled-value publishing, logging
var fnClientCbEnable func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientCbEnable, handle, "iec_client_cb_enable")
```

#### `iec_client_cb_enabled`

Purpose: Read whether the control block is currently enabled (0 off, 1 on)

```go
// Purpose: Read whether the control block is currently enabled (0 off, 1 on)
var fnClientCbEnabled func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientCbEnabled, handle, "iec_client_cb_enabled")
```

#### `iec_client_report_gi`

Purpose: Send GI to this report and immediately send the current data set

```go
// Purpose: Send GI to this report and immediately send the current data set
var fnClientReportGi func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientReportGi, handle, "iec_client_report_gi")
```

#### `iec_client_report_purge`

Purpose: Clear buffered entries of a buffered report; unbuffered reports do not have this

```go
// Purpose: Clear buffered entries of a buffered report; unbuffered reports do not have this
var fnClientReportPurge func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientReportPurge, handle, "iec_client_report_purge")
```

#### `iec_client_report_sync`

Purpose: Align the buffer by entry id: drop buffered reports whose number is not greater than id; unbuffered reports do not have this

```go
// Purpose: Align the buffer by entry id: drop buffered reports whose number is not greater than id; unbuffered reports do not have this
var fnClientReportSync func(unsafe.Pointer, string, string, []byte) int32
purego.RegisterLibFunc(&fnClientReportSync, handle, "iec_client_report_sync")
```

#### `iec_client_report_optflds`

Purpose: Set report optional fields (sequence number, timestamp, data-set name, and similar, 10 bits); cannot change while the report is enabled

```go
// Purpose: Set report optional fields (sequence number, timestamp, data-set name, and similar, 10 bits); cannot change while the report is enabled
var fnClientReportOptflds func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientReportOptflds, handle, "iec_client_report_optflds")
```

#### `iec_client_report_trgops`

Purpose: Set report trigger options (data change, quality change, GI, and similar, 6 bits); cannot change while the report is enabled

```go
// Purpose: Set report trigger options (data change, quality change, GI, and similar, 6 bits); cannot change while the report is enabled
var fnClientReportTrgops func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientReportTrgops, handle, "iec_client_report_trgops")
```

#### `iec_client_report_buftm`

Purpose: Set report buffer time (milliseconds; send when it expires); cannot change while the report is enabled

```go
// Purpose: Set report buffer time (milliseconds; send when it expires); cannot change while the report is enabled
var fnClientReportBuftm func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientReportBuftm, handle, "iec_client_report_buftm")
```

#### `iec_client_report_intgpd`

Purpose: Set report integrity period (milliseconds; send all data when it expires; 0 means do not send on a period); cannot change while the report is enabled

```go
// Purpose: Set report integrity period (milliseconds; send all data when it expires; 0 means do not send on a period); cannot change while the report is enabled
var fnClientReportIntgpd func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientReportIntgpd, handle, "iec_client_report_intgpd")
```

#### `iec_client_report_rptid`

Purpose: Set the report identifier string; cannot change while the report is enabled

```go
// Purpose: Set the report identifier string; cannot change while the report is enabled
var fnClientReportRptid func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientReportRptid, handle, "iec_client_report_rptid")
```

#### `iec_client_report_datset`

Purpose: Set the data set associated with the report; cannot change while the report is enabled

```go
// Purpose: Set the data set associated with the report; cannot change while the report is enabled
var fnClientReportDatset func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientReportDatset, handle, "iec_client_report_datset")
```

#### `iec_client_gocb_mintime`

Purpose: Set the minimum GOOSE retransmission interval after an event (milliseconds); cannot change while publishing

```go
// Purpose: Set the minimum GOOSE retransmission interval after an event (milliseconds); cannot change while publishing
var fnClientGocbMintime func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientGocbMintime, handle, "iec_client_gocb_mintime")
```

#### `iec_client_gocb_maxtime`

Purpose: Set the GOOSE heartbeat retransmission interval after settling (milliseconds); cannot change while publishing

```go
// Purpose: Set the GOOSE heartbeat retransmission interval after settling (milliseconds); cannot change while publishing
var fnClientGocbMaxtime func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientGocbMaxtime, handle, "iec_client_gocb_maxtime")
```

#### `iec_client_gocb_goid`

Purpose: Set the GOOSE application identifier; cannot change while publishing

```go
// Purpose: Set the GOOSE application identifier; cannot change while publishing
var fnClientGocbGoid func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientGocbGoid, handle, "iec_client_gocb_goid")
```

#### `iec_client_gocb_datset`

Purpose: Set the data set associated with GOOSE; cannot change while publishing

```go
// Purpose: Set the data set associated with GOOSE; cannot change while publishing
var fnClientGocbDatset func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientGocbDatset, handle, "iec_client_gocb_datset")
```

#### `iec_client_gocb_fixed`

Purpose: Set whether integers in GOOSE PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing

```go
// Purpose: Set whether integers in GOOSE PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing
var fnClientGocbFixed func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientGocbFixed, handle, "iec_client_gocb_fixed")
```

#### `iec_client_svcb_smprate`

Purpose: Set the sample rate; cannot change while publishing

```go
// Purpose: Set the sample rate; cannot change while publishing
var fnClientSvcbSmprate func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSvcbSmprate, handle, "iec_client_svcb_smprate")
```

#### `iec_client_svcb_svid`

Purpose: Set the multicast/unicast sample identifier; cannot change while publishing

```go
// Purpose: Set the multicast/unicast sample identifier; cannot change while publishing
var fnClientSvcbSvid func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientSvcbSvid, handle, "iec_client_svcb_svid")
```

#### `iec_client_svcb_smpmod`

Purpose: Set sample mode (per cycle, per second, and similar); edition 1 does not have this; cannot change while publishing

```go
// Purpose: Set sample mode (per cycle, per second, and similar); edition 1 does not have this; cannot change while publishing
var fnClientSvcbSmpmod func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSvcbSmpmod, handle, "iec_client_svcb_smpmod")
```

#### `iec_client_svcb_smpsynch`

Purpose: Set sample sync identifier: 0 not synchronized, 1 local, 2 global; cannot change while publishing

```go
// Purpose: Set sample sync identifier: 0 not synchronized, 1 local, 2 global; cannot change while publishing
var fnClientSvcbSmpsynch func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSvcbSmpsynch, handle, "iec_client_svcb_smpsynch")
```

#### `iec_client_svcb_noasdu`

Purpose: Set how many sample blocks one Ethernet frame carries (1-255); cannot change while publishing

```go
// Purpose: Set how many sample blocks one Ethernet frame carries (1-255); cannot change while publishing
var fnClientSvcbNoasdu func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSvcbNoasdu, handle, "iec_client_svcb_noasdu")
```

#### `iec_client_svcb_optflds`

Purpose: Set sampled-value optional fields (timestamp, sample rate, and similar, 8 bits); cannot change while publishing

```go
// Purpose: Set sampled-value optional fields (timestamp, sample rate, and similar, 8 bits); cannot change while publishing
var fnClientSvcbOptflds func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientSvcbOptflds, handle, "iec_client_svcb_optflds")
```

#### `iec_client_svcb_fixed`

Purpose: Set whether integers in sampled-value PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing

```go
// Purpose: Set whether integers in sampled-value PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing
var fnClientSvcbFixed func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientSvcbFixed, handle, "iec_client_svcb_fixed")
```

#### `iec_client_svcb_datset`

Purpose: Set the data set associated with sampled values; cannot change while publishing

```go
// Purpose: Set the data set associated with sampled values; cannot change while publishing
var fnClientSvcbDatset func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientSvcbDatset, handle, "iec_client_svcb_datset")
```

#### `iec_client_lcb_trgops`

Purpose: Set log trigger options (data change and similar, 6 bits); cannot change while logging

```go
// Purpose: Set log trigger options (data change and similar, 6 bits); cannot change while logging
var fnClientLcbTrgops func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientLcbTrgops, handle, "iec_client_lcb_trgops")
```

#### `iec_client_lcb_intgpd`

Purpose: Set log integrity period (milliseconds; 0 means do not log on a period); cannot change while logging

```go
// Purpose: Set log integrity period (milliseconds; 0 means do not log on a period); cannot change while logging
var fnClientLcbIntgpd func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientLcbIntgpd, handle, "iec_client_lcb_intgpd")
```

#### `iec_client_lcb_buftm`

Purpose: Set log buffer time (milliseconds); cannot change while logging

```go
// Purpose: Set log buffer time (milliseconds); cannot change while logging
var fnClientLcbBuftm func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientLcbBuftm, handle, "iec_client_lcb_buftm")
```

#### `iec_client_lcb_datset`

Purpose: Set the data set associated with the log; cannot change while logging

```go
// Purpose: Set the data set associated with the log; cannot change while logging
var fnClientLcbDatset func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientLcbDatset, handle, "iec_client_lcb_datset")
```

#### `iec_client_lcb_logref`

Purpose: Set the log reference (which log to write); empty string fails; cannot change while logging

```go
// Purpose: Set the log reference (which log to write); empty string fails; cannot change while logging
var fnClientLcbLogref func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientLcbLogref, handle, "iec_client_lcb_logref")
```

#### `iec_client_lcb_optflds`

Purpose: Set which optional fields log entries carry (sequence number, timestamp, and similar, 8 bits); cannot change while logging

```go
// Purpose: Set which optional fields log entries carry (sequence number, timestamp, and similar, 8 bits); cannot change while logging
var fnClientLcbOptflds func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientLcbOptflds, handle, "iec_client_lcb_optflds")
```

#### `iec_client_cb_reserve`

Purpose: Reserve a control block: unbuffered report / unicast sampled values write 0 or 1; buffered report / setting group write remaining seconds, 0 releases

```go
// Purpose: Reserve a control block: unbuffered report / unicast sampled values write 0 or 1; buffered report / setting group write remaining seconds, 0 releases
var fnClientCbReserve func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientCbReserve, handle, "iec_client_cb_reserve")
```

#### `iec_client_cb_reserved`

Purpose: Read reservation state: unbuffered report / unicast sampled values are 0 or 1; buffered report / setting group are remaining seconds, exclusive is -1

```go
// Purpose: Read reservation state: unbuffered report / unicast sampled values are 0 or 1; buffered report / setting group are remaining seconds, exclusive is -1
var fnClientCbReserved func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientCbReserved, handle, "iec_client_cb_reserved")
```

#### `iec_client_read_phyaddr`

Purpose: Read GOOSE/sampled-value destination address (MAC, priority, VLAN, application id)

```go
// Purpose: Read GOOSE/sampled-value destination address (MAC, priority, VLAN, application id)
var fnClientReadPhyaddr func(unsafe.Pointer, string, string, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientReadPhyaddr, handle, "iec_client_read_phyaddr")
```

#### `iec_client_write_phyaddr`

Purpose: Write GOOSE/sampled-value destination address; PRIORITY 0-7, VLAN-ID 0-4095; cannot change while publishing

```go
// Purpose: Write GOOSE/sampled-value destination address; PRIORITY 0-7, VLAN-ID 0-4095; cannot change while publishing
var fnClientWritePhyaddr func(unsafe.Pointer, string, string, unsafe.Pointer, uint8, uint16, uint16) int32
purego.RegisterLibFunc(&fnClientWritePhyaddr, handle, "iec_client_write_phyaddr")
```

### MMS client: logs and GOOSE/SV references

#### `iec_client_log_read`

Purpose: Read all entries of the named log into buf

```go
// Purpose: Read only log entries after the named entry id
var fnClientLogRead func(unsafe.Pointer, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLogRead, handle, "iec_client_log_read")
```

#### `iec_client_log_after`

Purpose: Read only log entries after the named entry id

```go
// Purpose: Read only log entries after the named entry id
var fnClientLogAfter func(unsafe.Pointer, string, *byte, uintptr, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLogAfter, handle, "iec_client_log_after")
```

#### `iec_client_log_clear`

Purpose: Clear the named log

```go
// Purpose: Clear the named log
var fnClientLogClear func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnClientLogClear, handle, "iec_client_log_clear")
```

#### `iec_client_log_status`

Purpose: Read the current log entry count

```go
// Purpose: Read the current log entry count
var fnClientLogStatus func(unsafe.Pointer, string, *int32) int32
purego.RegisterLibFunc(&fnClientLogStatus, handle, "iec_client_log_status")
```

#### `iec_client_log_names`

Purpose: List log names on the server

```go
// Purpose: List log names on the server
var fnClientLogNames func(unsafe.Pointer, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLogNames, handle, "iec_client_log_names")
```

#### `iec_client_log_by_time`

Purpose: Read log entries by start and stop time

```go
// Purpose: Read log entries by start and stop time
var fnClientLogByTime func(unsafe.Pointer, string, uint32, uint32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLogByTime, handle, "iec_client_log_by_time")
```

#### `iec_client_ds_ref`

Purpose: Read member name at index of the data set attached to the control block. Fails without truncating if the buffer is too small.

```go
// Purpose: Read member name at index of the data set attached to the control block. Fails without truncating if the buffer is too small.
var fnClientDsRef func(unsafe.Pointer, string, string, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDsRef, handle, "iec_client_ds_ref")
```

#### `iec_client_ds_element`

Purpose: Look up a member index in the data set, starting at 0

```go
// Purpose: Look up a member index in the data set, starting at 0
var fnClientDsElement func(unsafe.Pointer, string, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientDsElement, handle, "iec_client_ds_element")
```

#### `iec_client_goose_ref`

Purpose: Read member name at index of the data set attached to GOOSE

```go
// Purpose: Read member name at index of the data set attached to GOOSE
var fnClientGooseRef func(unsafe.Pointer, string, string, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientGooseRef, handle, "iec_client_goose_ref")
```

#### `iec_client_goose_element`

Purpose: Look up a member index in the GOOSE data set

```go
// Purpose: Look up a member index in the GOOSE data set
var fnClientGooseElement func(unsafe.Pointer, string, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientGooseElement, handle, "iec_client_goose_element")
```

#### `iec_client_sv_ref`

Purpose: Read member name at index of the data set attached to sampled values

```go
// Purpose: Read member name at index of the data set attached to sampled values
var fnClientSvRef func(unsafe.Pointer, string, string, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientSvRef, handle, "iec_client_sv_ref")
```

#### `iec_client_sv_element`

Purpose: Look up a member index in the sampled-value data set

```go
// Purpose: Look up a member index in the sampled-value data set
var fnClientSvElement func(unsafe.Pointer, string, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientSvElement, handle, "iec_client_sv_element")
```

### MMS client: directory and definition

#### `iec_client_name_count`

Purpose: Number of named variables under this domain

```go
// Purpose: Number of named variables under this domain
var fnClientNameCount func(unsafe.Pointer, string) int32
purego.RegisterLibFunc(&fnClientNameCount, handle, "iec_client_name_count")
```

#### `iec_client_names`

Purpose: List named variables under this domain, one LN$FC$DO per line

```go
// Purpose: List named variables under this domain, one LN$FC$DO per line
var fnClientNames func(unsafe.Pointer, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientNames, handle, "iec_client_names")
```

#### `iec_client_names_of`

Purpose: List names by object class

```go
// Purpose: List the server directory (logical devices or files and similar; kind is the directory class)
var fnClientNamesOf func(unsafe.Pointer, string, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientNamesOf, handle, "iec_client_names_of")
```

#### `iec_client_directory`

Purpose: List the server directory (logical devices or files and similar; kind is the directory class)

```go
// Purpose: List the server directory (logical devices or files and similar; kind is the directory class)
var fnClientDirectory func(unsafe.Pointer, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDirectory, handle, "iec_client_directory")
```

#### `iec_client_server_dir`

Purpose: List logical-device names on the server

```go
// Purpose: List logical-device names on the server
var fnClientServerDir func(unsafe.Pointer, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientServerDir, handle, "iec_client_server_dir")
```

#### `iec_client_identify`

Purpose: Read peer Identify: vendor, model, revision

```go
// Purpose: Read peer Identify: vendor, model, revision
var fnClientIdentify func(unsafe.Pointer, []byte, uintptr, []byte, uintptr, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientIdentify, handle, "iec_client_identify")
```

#### `iec_client_status`

Purpose: Read server status: logical status 0 allows changes, physical status 0 means running

```go
// Purpose: Read server status: logical status 0 allows changes, physical status 0 means running
var fnClientStatus func(unsafe.Pointer, *int32, *int32) int32
purego.RegisterLibFunc(&fnClientStatus, handle, "iec_client_status")
```

#### `iec_client_data_def`

Purpose: Read data definition: kind written as bool, int, struct, and similar

```go
// Purpose: Read data definition: kind written as bool, int, struct, and similar
var fnClientDataDef func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDataDef, handle, "iec_client_data_def")
```

#### `iec_client_ln_dir`

Purpose: List logical-node names under this logical device. Fails without truncating if the buffer is too small.

```go
// Purpose: List logical-node names under this logical device. Fails without truncating if the buffer is too small.
var fnClientLnDir func(unsafe.Pointer, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLnDir, handle, "iec_client_ln_dir")
```

#### `iec_client_ln_objects`

Purpose: List names under this logical node by object class (reports, data sets, and similar)

```go
// Purpose: List names under this logical node by object class (reports, data sets, and similar)
var fnClientLnObjects func(unsafe.Pointer, string, string, int32, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientLnObjects, handle, "iec_client_ln_objects")
```

#### `iec_client_data_dir`

Purpose: List data-attribute names under a data object

```go
// Purpose: List data-attribute names under a data object
var fnClientDataDir func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientDataDir, handle, "iec_client_data_dir")
```

#### `iec_client_read_all`

Purpose: Read current values of data objects under this logical node (control blocks excluded)

```go
// Purpose: Read current values of data objects under this logical node (control blocks excluded)
var fnClientReadAll func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientReadAll, handle, "iec_client_read_all")
```

#### `iec_client_all_cb`

Purpose: List control-block names of each kind under this logical node

```go
// Purpose: List control-block names of each kind under this logical node
var fnClientAllCb func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientAllCb, handle, "iec_client_all_cb")
```

#### `iec_client_all_cb_values`

Purpose: GetAllCBValues: read current MMS Data by control block

```go
// Purpose: GetAllCBValues: read current MMS Data by control block
var fnClientAllCbValues func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientAllCbValues, handle, "iec_client_all_cb_values")
```

### MMS client: leaf read/write and control

#### `iec_client_read_n`

Purpose: Read several MMS variables at once; member Data values are laid out in dst in order. Any item failure fails the whole call.

```go
// Purpose: Read several MMS variables at once; member Data values are laid out in dst in order. Any item failure fails the whole call.
var fnClientReadN func(unsafe.Pointer, string, unsafe.Pointer, int32, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientReadN, handle, "iec_client_read_n")
```

#### `iec_client_write_n`

Purpose: Write several MMS variables at once

```go
// Purpose: Write several MMS variables at once
var fnClientWriteN func(unsafe.Pointer, string, unsafe.Pointer, int32, *byte, uintptr) int32
purego.RegisterLibFunc(&fnClientWriteN, handle, "iec_client_write_n")
```

#### `iec_client_read_bool`

Purpose: Read an MMS Boolean leaf

```go
// Purpose: Read an MMS Boolean leaf
var fnClientReadBool func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientReadBool, handle, "iec_client_read_bool")
```

#### `iec_client_write_bool`

Purpose: Write an MMS Boolean leaf

```go
// Purpose: Write an MMS Boolean leaf
var fnClientWriteBool func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientWriteBool, handle, "iec_client_write_bool")
```

#### `iec_client_read_float`

Purpose: Read an MMS float leaf

```go
// Purpose: Read an MMS float leaf
var fnClientReadFloat func(unsafe.Pointer, string, string, *float32) int32
purego.RegisterLibFunc(&fnClientReadFloat, handle, "iec_client_read_float")
```

#### `iec_client_write_float`

Purpose: Write an MMS float leaf

```go
// Purpose: Write an MMS float leaf
var fnClientWriteFloat func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientWriteFloat, handle, "iec_client_write_float")
```

#### `iec_client_read_double`

Purpose: Read an MMS FLOAT64 leaf; a 32-bit float is promoted to double

```go
// Purpose: Read an MMS FLOAT64 leaf; a 32-bit float is promoted to double
var fnClientReadDouble func(unsafe.Pointer, string, string, *float64) int32
purego.RegisterLibFunc(&fnClientReadDouble, handle, "iec_client_read_double")
```

#### `iec_client_write_double`

Purpose: Write an MMS FLOAT64 leaf

```go
// Purpose: Write an MMS FLOAT64 leaf
var fnClientWriteDouble func(unsafe.Pointer, string, string, float64) int32
purego.RegisterLibFunc(&fnClientWriteDouble, handle, "iec_client_write_double")
```

#### `iec_client_read_uint`

Purpose: Read an MMS unsigned-integer leaf

```go
// Purpose: Read an MMS unsigned-integer leaf
var fnClientReadUint func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientReadUint, handle, "iec_client_read_uint")
```

#### `iec_client_write_uint`

Purpose: Write an MMS unsigned-integer leaf

```go
// Purpose: Write an MMS unsigned-integer leaf
var fnClientWriteUint func(unsafe.Pointer, string, string, uint32) int32
purego.RegisterLibFunc(&fnClientWriteUint, handle, "iec_client_write_uint")
```

#### `iec_client_read_int`

Purpose: Read an MMS signed-integer leaf

```go
// Purpose: Read an MMS signed-integer leaf
var fnClientReadInt func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientReadInt, handle, "iec_client_read_int")
```

#### `iec_client_write_int`

Purpose: Write an MMS signed-integer leaf

```go
// Purpose: Write an MMS signed-integer leaf
var fnClientWriteInt func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientWriteInt, handle, "iec_client_write_int")
```

#### `iec_client_read_int64`

Purpose: Read INT64; a shorter INTEGER is promoted to int64

```go
// Purpose: Read INT64; a shorter INTEGER is promoted to int64
var fnClientReadInt64 func(unsafe.Pointer, string, string, *int64) int32
purego.RegisterLibFunc(&fnClientReadInt64, handle, "iec_client_read_int64")
```

#### `iec_client_write_int64`

Purpose: Write INT64; a value outside int32 written to an INT32 leaf is rejected

```go
// Purpose: Write INT64; a value outside int32 written to an INT32 leaf is rejected
var fnClientWriteInt64 func(unsafe.Pointer, string, string, int64) int32
purego.RegisterLibFunc(&fnClientWriteInt64, handle, "iec_client_write_int64")
```

#### `iec_client_read_int128`

Purpose: Read INT128; a shorter INTEGER is sign-extended to 16 bytes

```go
// Purpose: Read INT128; a shorter INTEGER is sign-extended to 16 bytes
var fnClientReadInt128 func(unsafe.Pointer, string, string, *byte) int32
purego.RegisterLibFunc(&fnClientReadInt128, handle, "iec_client_read_int128")
```

#### `iec_client_write_int128`

Purpose: Write INT128; a value wider than the target leaf is rejected

```go
// Purpose: Write INT128; a value wider than the target leaf is rejected
var fnClientWriteInt128 func(unsafe.Pointer, string, string, *byte) int32
purego.RegisterLibFunc(&fnClientWriteInt128, handle, "iec_client_write_int128")
```

#### `iec_client_read_uint64`

Purpose: Read INT64U; a shorter Unsigned is promoted to uint64

```go
// Purpose: Read INT64U; a shorter Unsigned is promoted to uint64
var fnClientReadUInt64 func(unsafe.Pointer, string, string, *uint64) int32
purego.RegisterLibFunc(&fnClientReadUInt64, handle, "iec_client_read_uint64")
```

#### `iec_client_write_uint64`

Purpose: Write INT64U; a value outside uint32 written to an INT32U leaf is rejected

```go
// Purpose: Write INT64U; a value outside uint32 written to an INT32U leaf is rejected
var fnClientWriteUInt64 func(unsafe.Pointer, string, string, uint64) int32
purego.RegisterLibFunc(&fnClientWriteUInt64, handle, "iec_client_write_uint64")
```

#### `iec_client_read_uint128`

Purpose: Read INT128U; a shorter Unsigned is zero-extended to 16 bytes

```go
// Purpose: Read INT128U; a shorter Unsigned is zero-extended to 16 bytes
var fnClientReadUInt128 func(unsafe.Pointer, string, string, *byte) int32
purego.RegisterLibFunc(&fnClientReadUInt128, handle, "iec_client_read_uint128")
```

#### `iec_client_write_uint128`

Purpose: Write INT128U; a value wider than the target leaf is rejected

```go
// Purpose: Write INT128U; a value wider than the target leaf is rejected
var fnClientWriteUInt128 func(unsafe.Pointer, string, string, *byte) int32
purego.RegisterLibFunc(&fnClientWriteUInt128, handle, "iec_client_write_uint128")
```

#### `iec_client_write_control`

Purpose: Write the control structure (control value, origin, sequence number, timestamp, test, check)

```go
// Purpose: Write the control structure (control value, origin, sequence number, timestamp, test, check)
var fnClientWriteControl func(unsafe.Pointer, string, string, int32, uint32, int32, int32) int32
purego.RegisterLibFunc(&fnClientWriteControl, handle, "iec_client_write_control")
```

#### `iec_client_write_control_tm`

Purpose: Timed control: write a control structure with an operate time; state changes only at that time

```go
// Purpose: Timed control: write a control structure with an operate time; state changes only at that time
var fnClientWriteControlTm func(unsafe.Pointer, string, string, int32, uint32, int32, int32, int32) int32
purego.RegisterLibFunc(&fnClientWriteControlTm, handle, "iec_client_write_control_tm")
```

#### `iec_client_control_note`

Purpose: Take the failure cause or success-end notice piggybacked on the last control

```go
// Purpose: Take the failure cause or success-end notice piggybacked on the last control
var fnClientControlNote func(unsafe.Pointer, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientControlNote, handle, "iec_client_control_note")
```

#### `iec_parse_control_note`

Purpose: Decode a control information report: failure cause or success-end notice

```go
// Purpose: Decode a control information report: failure cause or success-end notice
var fnParseControlNote func(unsafe.Pointer, uintptr, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnParseControlNote, handle, "iec_parse_control_note")
```

#### `iec_client_parse_control_note`

Purpose: Decode this client's last control information report

```go
// Purpose: Decode this client's last control information report
var fnClientParseControlNote func(unsafe.Pointer, unsafe.Pointer) int32
purego.RegisterLibFunc(&fnClientParseControlNote, handle, "iec_client_parse_control_note")
```

#### `iec_client_read_bitstr`

Purpose: Read an MMS bit-string leaf

```go
// Purpose: Read an MMS bit-string leaf
var fnClientReadBitstr func(unsafe.Pointer, string, string, *int32) int32
purego.RegisterLibFunc(&fnClientReadBitstr, handle, "iec_client_read_bitstr")
```

#### `iec_client_write_bitstr`

Purpose: Write an MMS bit-string leaf

```go
// Purpose: Write an MMS bit-string leaf
var fnClientWriteBitstr func(unsafe.Pointer, string, string, uint32, int32) int32
purego.RegisterLibFunc(&fnClientWriteBitstr, handle, "iec_client_write_bitstr")
```

#### `iec_client_read_bitstr_bytes`

Purpose: Read an MMS bit string of any length into a byte buffer

```go
var fnClientReadBitstrBytes func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr, *int32) int32
purego.RegisterLibFunc(&fnClientReadBitstrBytes, handle, "iec_client_read_bitstr_bytes")
```

#### `iec_client_write_bitstr_bytes`

Purpose: Write an MMS bit string of any length

```go
var fnClientWriteBitstrBytes func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
purego.RegisterLibFunc(&fnClientWriteBitstrBytes, handle, "iec_client_write_bitstr_bytes")
```

#### `iec_client_read_vis`

Purpose: Read an MMS visible-string leaf

```go
// Purpose: Read an MMS visible-string leaf
var fnClientReadVis func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientReadVis, handle, "iec_client_read_vis")
```

#### `iec_client_write_vis`

Purpose: Write an MMS visible-string leaf

```go
// Purpose: Write an MMS visible-string leaf
var fnClientWriteVis func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientWriteVis, handle, "iec_client_write_vis")
```

#### `iec_client_set_vis_cap`

Purpose: Record a visible-string cap used before write

```go
// Purpose: Record a visible-string cap used before write
var fnClientSetVisCap func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientSetVisCap, handle, "iec_client_set_vis_cap")
```

#### `iec_client_vis_cap`

Purpose: Recorded visible-string cap

```go
// Purpose: Recorded visible-string cap
var fnClientVisCap func(unsafe.Pointer, string, string) int32
purego.RegisterLibFunc(&fnClientVisCap, handle, "iec_client_vis_cap")
```

#### `iec_client_read_utf8`

Purpose: Read Unicode255; VisibleString is accepted as UTF-8 text

```go
// Purpose: Read Unicode255; VisibleString is accepted as UTF-8 text
var fnClientReadUtf8 func(unsafe.Pointer, string, string, []byte, uintptr) int32
purego.RegisterLibFunc(&fnClientReadUtf8, handle, "iec_client_read_utf8")
```

#### `iec_client_write_utf8`

Purpose: Write Unicode255, encoded as MMSString (0x90)

```go
// Purpose: Write Unicode255, encoded as MMSString (0x90)
var fnClientWriteUtf8 func(unsafe.Pointer, string, string, string) int32
purego.RegisterLibFunc(&fnClientWriteUtf8, handle, "iec_client_write_utf8")
```

#### `iec_client_write_octets`

Purpose: Write an octet leaf, often used for report entry ids

```go
// Purpose: Write an octet leaf, often used for report entry ids
var fnClientWriteOctets func(unsafe.Pointer, string, string, *byte, uintptr) int32
purego.RegisterLibFunc(&fnClientWriteOctets, handle, "iec_client_write_octets")
```

#### `iec_client_read_octets`

Purpose: Read an MMS octet leaf

```go
// Purpose: Read an MMS octet leaf
var fnClientReadOctets func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
purego.RegisterLibFunc(&fnClientReadOctets, handle, "iec_client_read_octets")
```

#### `iec_client_read_utc`

Purpose: Read an MMS 8-byte UTC leaf

```go
// Purpose: Read an MMS 8-byte UTC leaf
var fnClientReadUtc func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientReadUtc, handle, "iec_client_read_utc")
```

#### `iec_client_write_utc`

Purpose: Write an MMS 8-byte UTC leaf

```go
// Purpose: Write an MMS 8-byte UTC leaf
var fnClientWriteUtc func(unsafe.Pointer, string, string, int32) int32
purego.RegisterLibFunc(&fnClientWriteUtc, handle, "iec_client_write_utc")
```

#### `iec_sv_decode_n`

Purpose: Decode every ASDU in savPdu (including optional datSet/refrTm/smpRate and similar)

```go
// Purpose: Decode every ASDU in savPdu (including optional datSet/refrTm/smpRate and similar)
var fnSvDecodeN func(frame unsafe.Pointer, len uintptr, asdu unsafe.Pointer, max int32, outN *int32) int32
purego.RegisterLibFunc(&fnSvDecodeN, handle, "iec_sv_decode_n")
```

#### `iec_sv_set_noasdu`

Purpose: Set the ASDU count noASDU published in one frame, clamped to 1-255

```go
// Purpose: Decode a received report PDU and take the report id, optional fields, and member data
var fnSvSetNoasdu func(model unsafe.Pointer, index, n int32) int32
purego.RegisterLibFunc(&fnSvSetNoasdu, handle, "iec_sv_set_noasdu")
```

#### `iec_report_parse` / `iec_client_parse_report`

Purpose: `iec_report_parse` — Decode a received report PDU and take the report id, optional fields, and member data
Purpose: `iec_client_parse_report` — Read one received report and split it by optional fields

```go
// Purpose: Decode a received report PDU and take the report id, optional fields, and member data
var fnReportParse func(pdu unsafe.Pointer, len uintptr, info, data unsafe.Pointer, cap uintptr, dataLen *uintptr) int32
purego.RegisterLibFunc(&fnReportParse, handle, "iec_report_parse")
var fnReportInclusion func(pdu unsafe.Pointer, len uintptr, bits unsafe.Pointer, cap uintptr, nbits *int32) int32
purego.RegisterLibFunc(&fnReportInclusion, handle, "iec_report_inclusion")
var fnReportReason func(pdu unsafe.Pointer, len uintptr, reason unsafe.Pointer, cap uintptr, nmem *int32) int32
purego.RegisterLibFunc(&fnReportReason, handle, "iec_report_reason")
var fnClientParseReport func(c, info, data unsafe.Pointer, cap uintptr, dataLen *uintptr) int32
purego.RegisterLibFunc(&fnClientParseReport, handle, "iec_client_parse_report")
```

#### `iec_client_select`

Purpose: Normal select: read the selected-object reference; an empty reference means select failed

```go
// Purpose: Normal select: read the selected-object reference; an empty reference means select failed
var fnClientSelect func(c unsafe.Pointer, domain, item string, dst []byte, cap uintptr) int32
purego.RegisterLibFunc(&fnClientSelect, handle, "iec_client_select")
```

#### `iec_client_select_with_value`

Purpose: Select-with-value: write the control value into the select structure

```go
// Purpose: Select-with-value: write the control value into the select structure
var fnSelectWithValue func(c unsafe.Pointer, domain, item string, ctlVal int32, ctlNum uint32, test, check int32) int32
purego.RegisterLibFunc(&fnSelectWithValue, handle, "iec_client_select_with_value")
```

#### `iec_client_operate`

Purpose: Operate: write the operate structure and change process state

```go
// Purpose: Operate: write the operate structure and change process state
var fnClientOperate func(c unsafe.Pointer, domain, item string, ctlVal int32, ctlNum uint32, test, check int32) int32
purego.RegisterLibFunc(&fnClientOperate, handle, "iec_client_operate")
```

#### `iec_client_control_cancel`

Purpose: Cancel control: release the current select

```go
// Purpose: Cancel control: release the current select
var fnClientControlCancel func(c unsafe.Pointer, domain, item string, ctlVal int32, ctlNum uint32, test, check int32) int32
purego.RegisterLibFunc(&fnClientControlCancel, handle, "iec_client_control_cancel")
```

#### `iec_client_time_operate`

Purpose: Timed operate: switch to the operate structure, write the operate time; state changes only at that time

```go
// Purpose: Timed operate: switch to the operate structure, write the operate time; state changes only at that time
var fnClientTimeOperate func(c unsafe.Pointer, domain, item string, ctlVal int32, ctlNum uint32, test, check int32, operTm []byte) int32
purego.RegisterLibFunc(&fnClientTimeOperate, handle, "iec_client_time_operate")
```

#### `iec_sv_set_gmid`

Purpose: From Ed2.1, write gmIdentity into the ASDU; a NULL pointer removes the field

```go
// Purpose: From Ed2.1, write gmIdentity into the ASDU; a NULL pointer removes the field
var fnSvSetGmid func(unsafe.Pointer, int32, *byte) int32
purego.RegisterLibFunc(&fnSvSetGmid, handle, "iec_sv_set_gmid")
```

#### `iec_sv_gmid`

Purpose: Read gmIdentity of the current SvCB

```go
// Purpose: Read gmIdentity of the current SvCB
var fnSvGmid func(unsafe.Pointer, int32, *byte) int32
purego.RegisterLibFunc(&fnSvGmid, handle, "iec_sv_gmid")
```

#### `iec_sv_capture` / `iec_sv_set_qinq` / `iec_goose_set_qinq` / `iec_client_write_control_cmd` / `iec_sg_set_uint`

```go
purego.RegisterLibFunc(&fnSvSetOpt, handle, "iec_sv_set_opt")
purego.RegisterLibFunc(&fnSvCapture, handle, "iec_sv_capture")
purego.RegisterLibFunc(&fnSvSetQinq, handle, "iec_sv_set_qinq")
purego.RegisterLibFunc(&fnGooseSetQinq, handle, "iec_goose_set_qinq")
purego.RegisterLibFunc(&fnWriteControlCmd, handle, "iec_client_write_control_cmd")
purego.RegisterLibFunc(&fnSgSetUint, handle, "iec_sg_set_uint")
```

#### `iec_client_data_def_text`

Purpose: GetDataDefinition nested text, such as struct{stVal:bool}

```go
// Purpose: GetDataDefinition nested text, such as struct{stVal:bool}
var fnDataDefText func(c unsafe.Pointer, domain, item, text unsafe.Pointer, cap uintptr) int32
purego.RegisterLibFunc(&fnDataDefText, handle, "iec_client_data_def_text")
```

#### `iec_sg_set_bitstr` / `iec_sg_get_bitstr`

```go
purego.RegisterLibFunc(&fnSgSetBitstr, handle, "iec_sg_set_bitstr")
purego.RegisterLibFunc(&fnSgGetBitstr, handle, "iec_sg_get_bitstr")
```

#### `iec_sg_set_bitstr_bytes` / `iec_sg_get_bitstr_bytes`

```go
purego.RegisterLibFunc(&fnSgSetBitstrBytes, handle, "iec_sg_set_bitstr_bytes")
purego.RegisterLibFunc(&fnSgGetBitstrBytes, handle, "iec_sg_get_bitstr_bytes")
```

#### `iec_sg_set_uint128` / `iec_sg_get_uint128`

```go
purego.RegisterLibFunc(&fnSgSetUint128, handle, "iec_sg_set_uint128")
purego.RegisterLibFunc(&fnSgGetUint128, handle, "iec_sg_get_uint128")
```

#### `iec_sg_set_int128` / `iec_sg_get_int128`

```go
purego.RegisterLibFunc(&fnSgSetInt128, handle, "iec_sg_set_int128")
purego.RegisterLibFunc(&fnSgGetInt128, handle, "iec_sg_get_int128")
```

#### `iec_sg_set_octet` / `iec_sg_get_octet`

```go
purego.RegisterLibFunc(&fnSgSetOctet, handle, "iec_sg_set_octet")
purego.RegisterLibFunc(&fnSgGetOctet, handle, "iec_sg_get_octet")
```

#### `iec_sg_set_utc` / `iec_sg_get_utc`

```go
purego.RegisterLibFunc(&fnSgSetUtc, handle, "iec_sg_set_utc")
purego.RegisterLibFunc(&fnSgGetUtc, handle, "iec_sg_get_utc")
```

#### `iec_sg_set_utf8` / `iec_sg_get_utf8`

```go
purego.RegisterLibFunc(&fnSgSetUtf8, handle, "iec_sg_set_utf8")
purego.RegisterLibFunc(&fnSgGetUtf8, handle, "iec_sg_get_utf8")
```

#### `iec_sg_set_double` / `iec_sg_get_double`

```go
purego.RegisterLibFunc(&fnSgSetDouble, handle, "iec_sg_set_double")
purego.RegisterLibFunc(&fnSgGetDouble, handle, "iec_sg_get_double")
```

#### `iec_sg_set_uint64` / `iec_sg_get_uint64`

```go
purego.RegisterLibFunc(&fnSgSetUint64, handle, "iec_sg_set_uint64")
purego.RegisterLibFunc(&fnSgGetUint64, handle, "iec_sg_get_uint64")
```

#### `iec_sg_set_int64` / `iec_sg_get_int64`

```go
purego.RegisterLibFunc(&fnSgSetInt64, handle, "iec_sg_set_int64")
purego.RegisterLibFunc(&fnSgGetInt64, handle, "iec_sg_get_int64")
```

#### `iec_sg_set_int` / `iec_sg_get_int` / `iec_sg_set_float` / `iec_sg_get_float` / `iec_sg_set_vis` / `iec_sg_get_vis`

```go
purego.RegisterLibFunc(&fnSgSetInt, handle, "iec_sg_set_int")
purego.RegisterLibFunc(&fnSgGetVis, handle, "iec_sg_get_vis")
// iec_sg_get_vis / iec_sg_get_utf8: if the destination buffer is too small, returns IEC_ERR_ARG and does not truncate.
```

#### `iec_node_substitute_int` / `iec_node_substitute_float` / `iec_node_substitute_vis`

```go
purego.RegisterLibFunc(&fnSubFloat, handle, "iec_node_substitute_float")
```

## Remaining public APIs

#### `iec_time_accuracy`

Purpose: iec_time_accuracy

```go
// C: int iec_time_accuracy(const uint8_t utc[8]);
purego.RegisterLibFunc(&fn, handle, "iec_time_accuracy")
```

#### `iec_time_not_sync`

Purpose: iec_time_not_sync

```go
// C: int iec_time_not_sync(const uint8_t utc[8]);
purego.RegisterLibFunc(&fn, handle, "iec_time_not_sync")
```

#### `iec_model_load_file_ied`

Purpose: iec_model_load_file_ied

```go
// C: int iec_model_load_file_ied(IecModel *model, const char *path, const char *ied, const char *ap);
purego.RegisterLibFunc(&fn, handle, "iec_model_load_file_ied")
```

#### `iec_model_load_memory_ied`

Purpose: iec_model_load_memory_ied

```go
// C: int iec_model_load_memory_ied(IecModel *model, const char *xml, size_t len, const char *ied, const char *ap);
purego.RegisterLibFunc(&fn, handle, "iec_model_load_memory_ied")
```

#### `iec_scl_ied_names`

Purpose: iec_scl_ied_names

```go
// C: int iec_scl_ied_names(const char *xml, size_t len, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_scl_ied_names")
```

#### `iec_scl_ap_names`

Purpose: iec_scl_ap_names

```go
// C: int iec_scl_ap_names(const char *xml, size_t len, const char *ied, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_scl_ap_names")
```

#### `iec_scl_ied_names_file`

Purpose: iec_scl_ied_names_file

```go
// C: int iec_scl_ied_names_file(const char *path, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_scl_ied_names_file")
```

#### `iec_scl_ap_names_file`

Purpose: iec_scl_ap_names_file

```go
// C: int iec_scl_ap_names_file(const char *path, const char *ied, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_scl_ap_names_file")
```

#### `iec_model_server_dir`

Purpose: iec_model_server_dir

```go
// C: int iec_model_server_dir(const IecModel *model, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_server_dir")
```

#### `iec_model_ln_dir`

Purpose: iec_model_ln_dir

```go
// C: int iec_model_ln_dir(const IecModel *model, const char *domain, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ln_dir")
```

#### `iec_model_ln_objects`

Purpose: iec_model_ln_objects

```go
// C: int iec_model_ln_objects(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ln_objects")
```

#### `iec_model_dataset_dir`

Purpose: iec_model_dataset_dir

```go
// C: int iec_model_dataset_dir(const IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_dataset_dir")
```

#### `iec_model_data_dir`

Purpose: iec_model_data_dir

```go
// C: int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_data_dir")
```

#### `iec_model_data_def`

Purpose: iec_model_data_def

```go
// C: int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_data_def")
```

#### `iec_model_data_def_text`

Purpose: iec_model_data_def_text

```go
// C: int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_data_def_text")
```

#### `iec_model_data_read`

Purpose: iec_model_data_read

```go
// C: int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
purego.RegisterLibFunc(&fn, handle, "iec_model_data_read")
```

#### `iec_model_data_write`

Purpose: iec_model_data_write

```go
// C: int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
purego.RegisterLibFunc(&fn, handle, "iec_model_data_write")
```

#### `iec_model_all_cb`

Purpose: iec_model_all_cb

```go
// C: int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_all_cb")
```

#### `iec_model_all_cb_values`

Purpose: iec_model_all_cb_values

```go
// C: int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
purego.RegisterLibFunc(&fn, handle, "iec_model_all_cb_values")
```

#### `iec_model_set_status`

Purpose: iec_model_set_status

```go
// C: int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical);
purego.RegisterLibFunc(&fn, handle, "iec_model_set_status")
```

#### `iec_model_ds_ref`

Purpose: iec_model_ds_ref

```go
// C: int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ds_ref")
```

#### `iec_model_ds_element`

Purpose: iec_model_ds_element

```go
// C: int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member, int *index);
purego.RegisterLibFunc(&fn, handle, "iec_model_ds_element")
```

#### `iec_model_ip`

Purpose: iec_model_ip

```go
// C: int iec_model_ip(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ip")
```

#### `iec_model_ip_subnet`

Purpose: iec_model_ip_subnet

```go
// C: int iec_model_ip_subnet(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ip_subnet")
```

#### `iec_model_ip_gateway`

Purpose: iec_model_ip_gateway

```go
// C: int iec_model_ip_gateway(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ip_gateway")
```

#### `iec_model_ipv6`

Purpose: iec_model_ipv6

```go
// C: int iec_model_ipv6(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ipv6")
```

#### `iec_model_ipv6_subnet`

Purpose: iec_model_ipv6_subnet

```go
// C: int iec_model_ipv6_subnet(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ipv6_subnet")
```

#### `iec_model_ipv6_gateway`

Purpose: iec_model_ipv6_gateway

```go
// C: int iec_model_ipv6_gateway(const IecModel *model, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_model_ipv6_gateway")
```

#### `iec_model_mms_port`

Purpose: iec_model_mms_port

```go
// C: uint16_t iec_model_mms_port(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_mms_port")
```

#### `iec_model_server_timeout`

Purpose: iec_model_server_timeout

```go
// C: uint32_t iec_model_server_timeout(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_server_timeout")
```

#### `iec_model_auth`

Purpose: iec_model_auth

```go
// C: int iec_model_auth(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_auth")
```

#### `iec_model_services`

Purpose: iec_model_services

```go
// C: uint32_t iec_model_services(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_services")
```

#### `iec_model_set_to_ro`

Purpose: iec_model_set_to_ro

```go
// C: int iec_model_set_to_ro(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_set_to_ro")
```

#### `iec_model_assoc_max`

Purpose: iec_model_assoc_max

```go
// C: uint32_t iec_model_assoc_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_assoc_max")
```

#### `iec_model_conf_ds_max`

Purpose: iec_model_conf_ds_max

```go
// C: uint32_t iec_model_conf_ds_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_conf_ds_max")
```

#### `iec_model_conf_ds_attr`

Purpose: iec_model_conf_ds_attr

```go
// C: uint32_t iec_model_conf_ds_attr(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_conf_ds_attr")
```

#### `iec_model_dyn_ds_max`

Purpose: iec_model_dyn_ds_max

```go
// C: uint32_t iec_model_dyn_ds_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_dyn_ds_max")
```

#### `iec_model_dyn_ds_attr`

Purpose: iec_model_dyn_ds_attr

```go
// C: uint32_t iec_model_dyn_ds_attr(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_dyn_ds_attr")
```

#### `iec_model_conf_ds_modify`

Purpose: iec_model_conf_ds_modify

```go
// C: int iec_model_conf_ds_modify(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_conf_ds_modify")
```

#### `iec_model_rpt_max`

Purpose: iec_model_rpt_max

```go
// C: uint32_t iec_model_rpt_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_rpt_max")
```

#### `iec_model_rpt_max_buf`

Purpose: iec_model_rpt_max_buf

```go
// C: uint32_t iec_model_rpt_max_buf(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_rpt_max_buf")
```

#### `iec_model_rpt_buf_conf`

Purpose: iec_model_rpt_buf_conf

```go
// C: int iec_model_rpt_buf_conf(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_rpt_buf_conf")
```

#### `iec_model_sv_delivery_conf`

Purpose: iec_model_sv_delivery_conf

```go
// C: int iec_model_sv_delivery_conf(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_delivery_conf")
```

#### `iec_model_sg_conf_resv`

Purpose: iec_model_sg_conf_resv

```go
// C: int iec_model_sg_conf_resv(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sg_conf_resv")
```

#### `iec_model_comm_ipv6`

Purpose: iec_model_comm_ipv6

```go
// C: int iec_model_comm_ipv6(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_comm_ipv6")
```

#### `iec_model_file_ftp`

Purpose: iec_model_file_ftp

```go
// C: int iec_model_file_ftp(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_file_ftp")
```

#### `iec_model_file_ftps`

Purpose: iec_model_file_ftps

```go
// C: int iec_model_file_ftps(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_file_ftps")
```

#### `iec_model_client_services`

Purpose: iec_model_client_services

```go
// C: uint32_t iec_model_client_services(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_client_services")
```

#### `iec_model_client_max_attr`

Purpose: iec_model_client_max_attr

```go
// C: uint32_t iec_model_client_max_attr(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_client_max_attr")
```

#### `iec_model_client_max_reports`

Purpose: iec_model_client_max_reports

```go
// C: uint32_t iec_model_client_max_reports(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_client_max_reports")
```

#### `iec_model_client_max_goose`

Purpose: iec_model_client_max_goose

```go
// C: uint32_t iec_model_client_max_goose(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_client_max_goose")
```

#### `iec_model_client_max_smv`

Purpose: iec_model_client_max_smv

```go
// C: uint32_t iec_model_client_max_smv(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_client_max_smv")
```

#### `iec_model_sub_goose_max`

Purpose: iec_model_sub_goose_max

```go
// C: uint32_t iec_model_sub_goose_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sub_goose_max")
```

#### `iec_model_sub_sv_max`

Purpose: iec_model_sub_sv_max

```go
// C: uint32_t iec_model_sub_sv_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sub_sv_max")
```

#### `iec_model_sigref_max`

Purpose: iec_model_sigref_max

```go
// C: uint32_t iec_model_sigref_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sigref_max")
```

#### `iec_model_red_prot`

Purpose: iec_model_red_prot

```go
// C: uint32_t iec_model_red_prot(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_red_prot")
```

#### `iec_model_time_sync`

Purpose: iec_model_time_sync

```go
// C: uint32_t iec_model_time_sync(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_time_sync")
```

#### `iec_model_goose_kda`

Purpose: iec_model_goose_kda

```go
// C: int iec_model_goose_kda(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_goose_kda")
```

#### `iec_model_sv_kda`

Purpose: iec_model_sv_kda

```go
// C: int iec_model_sv_kda(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_kda")
```

#### `iec_model_log_max`

Purpose: iec_model_log_max

```go
// C: uint32_t iec_model_log_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_log_max")
```

#### `iec_model_goose_max`

Purpose: iec_model_goose_max

```go
// C: uint32_t iec_model_goose_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_goose_max")
```

#### `iec_model_sv_max`

Purpose: iec_model_sv_max

```go
// C: uint32_t iec_model_sv_max(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_max")
```

#### `iec_model_name_length`

Purpose: iec_model_name_length

```go
// C: uint16_t iec_model_name_length(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_name_length")
```

#### `iec_model_conf_ln_fix_prefix`

Purpose: iec_model_conf_ln_fix_prefix

```go
// C: int iec_model_conf_ln_fix_prefix(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_conf_ln_fix_prefix")
```

#### `iec_model_conf_ln_fix_inst`

Purpose: iec_model_conf_ln_fix_inst

```go
// C: int iec_model_conf_ln_fix_inst(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_conf_ln_fix_inst")
```

#### `iec_model_sv_samples_per_sec`

Purpose: iec_model_sv_samples_per_sec

```go
// C: int iec_model_sv_samples_per_sec(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_samples_per_sec")
```

#### `iec_model_sv_pdc_timestamp`

Purpose: iec_model_sv_pdc_timestamp

```go
// C: int iec_model_sv_pdc_timestamp(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_pdc_timestamp")
```

#### `iec_model_sv_synch_src_id`

Purpose: iec_model_sv_synch_src_id

```go
// C: int iec_model_sv_synch_src_id(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_synch_src_id")
```

#### `iec_model_sv_rate_count`

Purpose: iec_model_sv_rate_count

```go
// C: int iec_model_sv_rate_count(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_rate_count")
```

#### `iec_model_sv_rate_at`

Purpose: iec_model_sv_rate_at

```go
// C: int iec_model_sv_rate_at(const IecModel *model, int index, uint32_t *rate, int *kind);
purego.RegisterLibFunc(&fn, handle, "iec_model_sv_rate_at")
```

#### `iec_model_cb_setting`

Purpose: iec_model_cb_setting

```go
// C: int iec_model_cb_setting(const IecModel *model, int kind);
purego.RegisterLibFunc(&fn, handle, "iec_model_cb_setting")
```

#### `iec_model_physconn`

Purpose: iec_model_physconn

```go
// C: int iec_model_physconn(const IecModel *model, char *type, size_t tcap, char *plug, size_t pcap, char *cable, size_t ccap, char *port, size_t ocap);
purego.RegisterLibFunc(&fn, handle, "iec_model_physconn")
```

#### `iec_report_clients`

Purpose: iec_report_clients

```go
// C: int iec_report_clients(const IecModel *model, int index, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_report_clients")
```

#### `iec_goose_ied_names`

Purpose: iec_goose_ied_names

```go
// C: int iec_goose_ied_names(const IecModel *model, int index, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_goose_ied_names")
```

#### `iec_sv_ied_names`

Purpose: iec_sv_ied_names

```go
// C: int iec_sv_ied_names(const IecModel *model, int index, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_sv_ied_names")
```

#### `iec_sv_sub_count`

Purpose: iec_sv_sub_count

```go
// C: int iec_sv_sub_count(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_sv_sub_count")
```

#### `iec_sv_sub_at`

Purpose: iec_sv_sub_at

```go
// C: int iec_sv_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_sv_sub_at")
```

#### `iec_model_edition`

Purpose: iec_model_edition

```go
// C: int iec_model_edition(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_edition")
```

#### `iec_model_edition_name`

Purpose: iec_model_edition_name

```go
// C: const char *iec_model_edition_name(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_edition_name")
```

#### `iec_model_set_edition`

Purpose: iec_model_set_edition

```go
// C: int iec_model_set_edition(IecModel *model, int edition);
purego.RegisterLibFunc(&fn, handle, "iec_model_set_edition")
```

#### `iec_model_edition_has`

Purpose: iec_model_edition_has

```go
// C: int iec_model_edition_has(const IecModel *model, int feat);
purego.RegisterLibFunc(&fn, handle, "iec_model_edition_has")
```

#### `iec_model_scl_ns_version`

Purpose: iec_model_scl_ns_version

```go
// C: const char *iec_model_scl_ns_version(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_scl_ns_version")
```

#### `iec_model_scl_ns_revision`

Purpose: iec_model_scl_ns_revision

```go
// C: const char *iec_model_scl_ns_revision(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_scl_ns_revision")
```

#### `iec_model_scl_ns_release`

Purpose: iec_model_scl_ns_release

```go
// C: const char *iec_model_scl_ns_release(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_scl_ns_release")
```

#### `iec_model_scl_release`

Purpose: iec_model_scl_release

```go
// C: const char *iec_model_scl_release(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_scl_release")
```

#### `iec_model_header_id`

Purpose: iec_model_header_id

```go
// C: const char *iec_model_header_id(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_header_id")
```

#### `iec_node_set_int64`

Purpose: iec_node_set_int64

```go
// C: int iec_node_set_int64(IecNode *node, int64_t value);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_int64")
```

#### `iec_node_get_int64`

Purpose: iec_node_get_int64

```go
// C: int iec_node_get_int64(const IecNode *node, int64_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_int64")
```

#### `iec_node_set_uint`

Purpose: iec_node_set_uint

```go
// C: int iec_node_set_uint(IecNode *node, uint32_t value);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_uint")
```

#### `iec_node_get_uint`

Purpose: iec_node_get_uint

```go
// C: int iec_node_get_uint(const IecNode *node, uint32_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_uint")
```

#### `iec_node_set_uint64`

Purpose: iec_node_set_uint64

```go
// C: int iec_node_set_uint64(IecNode *node, uint64_t value);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_uint64")
```

#### `iec_node_get_uint64`

Purpose: iec_node_get_uint64

```go
// C: int iec_node_get_uint64(const IecNode *node, uint64_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_uint64")
```

#### `iec_node_set_double`

Purpose: iec_node_set_double

```go
// C: int iec_node_set_double(IecNode *node, double value);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_double")
```

#### `iec_node_get_double`

Purpose: iec_node_get_double

```go
// C: int iec_node_get_double(const IecNode *node, double *value);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_double")
```

#### `iec_node_set_utf8`

Purpose: iec_node_set_utf8

```go
// C: int iec_node_set_utf8(IecNode *node, const char *text);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_utf8")
```

#### `iec_node_get_utf8`

Purpose: iec_node_get_utf8

```go
// C: int iec_node_get_utf8(const IecNode *node, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_utf8")
```

#### `iec_node_set_btime`

Purpose: iec_node_set_btime

```go
// C: int iec_node_set_btime(IecNode *node, const uint8_t btime[6]);
purego.RegisterLibFunc(&fn, handle, "iec_node_set_btime")
```

#### `iec_node_get_btime`

Purpose: iec_node_get_btime

```go
// C: int iec_node_get_btime(const IecNode *node, uint8_t btime[6]);
purego.RegisterLibFunc(&fn, handle, "iec_node_get_btime")
```

#### `iec_node_substitute_float`

Purpose: iec_node_substitute_float

```go
// C: int iec_node_substitute_float(IecNode *node, int enabled, float value, uint16_t quality);
purego.RegisterLibFunc(&fn, handle, "iec_node_substitute_float")
```

#### `iec_node_substitute_vis`

Purpose: iec_node_substitute_vis

```go
// C: int iec_node_substitute_vis(IecNode *node, int enabled, const char *text, uint16_t quality);
purego.RegisterLibFunc(&fn, handle, "iec_node_substitute_vis")
```

#### `iec_node_substitute_uint`

Purpose: iec_node_substitute_uint

```go
// C: int iec_node_substitute_uint(IecNode *node, int enabled, uint32_t value, uint16_t quality);
purego.RegisterLibFunc(&fn, handle, "iec_node_substitute_uint")
```

#### `iec_node_sub_on`

Purpose: iec_node_sub_on

```go
// C: int iec_node_sub_on(const IecNode *node);
purego.RegisterLibFunc(&fn, handle, "iec_node_sub_on")
```

#### `iec_node_sub_quality`

Purpose: iec_node_sub_quality

```go
// C: int iec_node_sub_quality(const IecNode *node, uint16_t *quality);
purego.RegisterLibFunc(&fn, handle, "iec_node_sub_quality")
```

#### `iec_node_saddr`

Purpose: iec_node_saddr

```go
// C: const char *iec_node_saddr(const IecNode *node);
purego.RegisterLibFunc(&fn, handle, "iec_node_saddr")
```

#### `iec_model_sim_active`

Purpose: iec_model_sim_active

```go
// C: int iec_model_sim_active(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_sim_active")
```

#### `iec_watch_refresh`

Purpose: iec_watch_refresh

```go
// C: void iec_watch_refresh(IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_watch_refresh")
```

#### `iec_control_select_value`

Purpose: iec_control_select_value

```go
// C: int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
purego.RegisterLibFunc(&fn, handle, "iec_control_select_value")
```

#### `iec_control_count`

Purpose: iec_control_count

```go
// C: int iec_control_count(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_control_count")
```

#### `iec_control_ref`

Purpose: iec_control_ref

```go
// C: int iec_control_ref(const IecModel *model, int index, char *ref, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_control_ref")
```

#### `iec_control_remain_ms`

Purpose: iec_control_remain_ms

```go
// C: int iec_control_remain_ms(const IecModel *model, const char *ref);
purego.RegisterLibFunc(&fn, handle, "iec_control_remain_ms")
```

#### `iec_control_timed`

Purpose: iec_control_timed

```go
// C: int iec_control_timed(const IecModel *model, const char *ref, int *pending);
purego.RegisterLibFunc(&fn, handle, "iec_control_timed")
```

#### `iec_control_oper_tm`

Purpose: iec_control_oper_tm

```go
// C: int iec_control_oper_tm(const IecModel *model, const char *ref, uint8_t oper_tm[8]);
purego.RegisterLibFunc(&fn, handle, "iec_control_oper_tm")
```

#### `iec_control_timed_remain_s`

Purpose: iec_control_timed_remain_s

```go
// C: int iec_control_timed_remain_s(const IecModel *model, const char *ref);
purego.RegisterLibFunc(&fn, handle, "iec_control_timed_remain_s")
```

#### `iec_control_model`

Purpose: iec_control_model

```go
// C: int iec_control_model(const IecModel *model, const char *ref, int *ctl_model);
purego.RegisterLibFunc(&fn, handle, "iec_control_model")
```

#### `iec_model_ld_mod`

Purpose: iec_model_ld_mod

```go
// C: int iec_model_ld_mod(const IecModel *model, const char *domain);
purego.RegisterLibFunc(&fn, handle, "iec_model_ld_mod")
```

#### `iec_model_ld_health`

Purpose: iec_model_ld_health

```go
// C: int iec_model_ld_health(const IecModel *model, const char *domain);
purego.RegisterLibFunc(&fn, handle, "iec_model_ld_health")
```

#### `iec_sg_set_float`

Purpose: iec_sg_set_float

```go
// C: int iec_sg_set_float(IecModel *model, const char *ref, float value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_set_float")
```

#### `iec_sg_set_vis`

Purpose: iec_sg_set_vis

```go
// C: int iec_sg_set_vis(IecModel *model, const char *ref, const char *text);
purego.RegisterLibFunc(&fn, handle, "iec_sg_set_vis")
```

#### `iec_sg_set_uint`

Purpose: iec_sg_set_uint

```go
// C: int iec_sg_set_uint(IecModel *model, const char *ref, uint32_t value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_set_uint")
```

#### `iec_sg_get_int`

Purpose: iec_sg_get_int

```go
// C: int iec_sg_get_int(const IecModel *model, const char *ref, int32_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_int")
```

#### `iec_sg_get_float`

Purpose: iec_sg_get_float

```go
// C: int iec_sg_get_float(const IecModel *model, const char *ref, float *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_float")
```

#### `iec_sg_get_vis`

Purpose: iec_sg_get_vis

```go
// C: int iec_sg_get_vis(const IecModel *model, const char *ref, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_vis")
```

#### `iec_sg_get_uint`

Purpose: iec_sg_get_uint

```go
// C: int iec_sg_get_uint(const IecModel *model, const char *ref, uint32_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_uint")
```

#### `iec_sg_get_int64`

Purpose: iec_sg_get_int64

```go
// C: int iec_sg_get_int64(const IecModel *model, const char *ref, int64_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_int64")
```

#### `iec_sg_get_uint64`

Purpose: iec_sg_get_uint64

```go
// C: int iec_sg_get_uint64(const IecModel *model, const char *ref, uint64_t *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_uint64")
```

#### `iec_sg_get_double`

Purpose: iec_sg_get_double

```go
// C: int iec_sg_get_double(const IecModel *model, const char *ref, double *value);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_double")
```

#### `iec_sg_get_utf8`

Purpose: iec_sg_get_utf8

```go
// C: int iec_sg_get_utf8(const IecModel *model, const char *ref, char *dst, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_utf8")
```

#### `iec_sg_get_utc`

Purpose: iec_sg_get_utc

```go
// C: int iec_sg_get_utc(const IecModel *model, const char *ref, uint8_t utc[8]);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_utc")
```

#### `iec_sg_get_octet`

Purpose: iec_sg_get_octet

```go
// C: int iec_sg_get_octet(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, size_t *out_n);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_octet")
```

#### `iec_sg_get_int128`

Purpose: iec_sg_get_int128

```go
// C: int iec_sg_get_int128(const IecModel *model, const char *ref, uint8_t be[16]);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_int128")
```

#### `iec_sg_get_uint128`

Purpose: iec_sg_get_uint128

```go
// C: int iec_sg_get_uint128(const IecModel *model, const char *ref, uint8_t be[16]);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_uint128")
```

#### `iec_sg_get_bitstr`

Purpose: iec_sg_get_bitstr

```go
// C: int iec_sg_get_bitstr(const IecModel *model, const char *ref, uint32_t *bits, int *bit_len);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_bitstr")
```

#### `iec_sg_get_bitstr_bytes`

Purpose: iec_sg_get_bitstr_bytes

```go
// C: int iec_sg_get_bitstr_bytes(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, int *bit_len);
purego.RegisterLibFunc(&fn, handle, "iec_sg_get_bitstr_bytes")
```

#### `iec_report_client_count`

Purpose: iec_report_client_count

```go
// C: int iec_report_client_count(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_report_client_count")
```

#### `iec_report_client_at`

Purpose: iec_report_client_at

```go
// C: int iec_report_client_at(const IecModel *model, int index, int i, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_report_client_at")
```

#### `iec_report_set_resv_excl`

Purpose: iec_report_set_resv_excl

```go
// C: int iec_report_set_resv_excl(IecModel *model, int index, int exclusive);
purego.RegisterLibFunc(&fn, handle, "iec_report_set_resv_excl")
```

#### `iec_report_buf_cap`

Purpose: iec_report_buf_cap

```go
// C: int iec_report_buf_cap(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_report_buf_cap")
```

#### `iec_report_inclusion`

Purpose: iec_report_inclusion

```go
// C: int iec_report_inclusion(const uint8_t *pdu, size_t len, uint8_t *bits, size_t cap, int *nbits);
purego.RegisterLibFunc(&fn, handle, "iec_report_inclusion")
```

#### `iec_report_reason`

Purpose: iec_report_reason

```go
// C: int iec_report_reason(const uint8_t *pdu, size_t len, uint8_t *reason, size_t cap, int *nmem);
purego.RegisterLibFunc(&fn, handle, "iec_report_reason")
```

#### `iec_report_reasm`

Purpose: Append one report segment into the caller buffer

```go
purego.RegisterLibFunc(&fn, handle, "iec_report_reasm")
```

#### `iec_goose_element`

Purpose: iec_goose_element

```go
// C: int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member, int *index);
purego.RegisterLibFunc(&fn, handle, "iec_goose_element")
```

#### `iec_goose_sub_count`

Purpose: iec_goose_sub_count

```go
// C: int iec_goose_sub_count(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_goose_sub_count")
```

#### `iec_goose_sub_at`

Purpose: iec_goose_sub_at

```go
// C: int iec_goose_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_goose_sub_at")
```

#### `iec_sv_ref`

Purpose: iec_sv_ref

```go
// C: int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_sv_ref")
```

#### `iec_sv_element`

Purpose: iec_sv_element

```go
// C: int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index);
purego.RegisterLibFunc(&fn, handle, "iec_sv_element")
```

#### `iec_sv_set_opt`

Purpose: iec_sv_set_opt

```go
// C: int iec_sv_set_opt(IecModel *model, int index, uint32_t opt);
purego.RegisterLibFunc(&fn, handle, "iec_sv_set_opt")
```

#### `iec_sv_set_qinq`

Purpose: iec_sv_set_qinq

```go
// C: int iec_sv_set_qinq(IecModel *model, int index, uint16_t outer);
purego.RegisterLibFunc(&fn, handle, "iec_sv_set_qinq")
```

#### `iec_goose_set_qinq`

Purpose: iec_goose_set_qinq

```go
// C: int iec_goose_set_qinq(IecModel *model, int index, uint16_t outer);
purego.RegisterLibFunc(&fn, handle, "iec_goose_set_qinq")
```

#### `iec_sv_qinq`

Purpose: iec_sv_qinq

```go
// C: int iec_sv_qinq(const IecModel *model, int index, uint16_t *outer);
purego.RegisterLibFunc(&fn, handle, "iec_sv_qinq")
```

#### `iec_goose_qinq`

Purpose: iec_goose_qinq

```go
// C: int iec_goose_qinq(const IecModel *model, int index, uint16_t *outer);
purego.RegisterLibFunc(&fn, handle, "iec_goose_qinq")
```

#### `iec_goose_fixed`

Purpose: iec_goose_fixed

```go
// C: int iec_goose_fixed(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_goose_fixed")
```

#### `iec_sv_fixed`

Purpose: iec_sv_fixed

```go
// C: int iec_sv_fixed(const IecModel *model, int index);
purego.RegisterLibFunc(&fn, handle, "iec_sv_fixed")
```

#### `iec_log_vars`

Purpose: iec_log_vars

```go
// C: int iec_log_vars(const IecModel *model, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
purego.RegisterLibFunc(&fn, handle, "iec_log_vars")
```

#### `iec_log_after`

Purpose: iec_log_after

```go
// C: int iec_log_after(const IecModel *model, const char *name, const uint8_t *entry, size_t n, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_log_after")
```

#### `iec_log_by_time`

Purpose: iec_log_by_time

```go
// C: int iec_log_by_time(const IecModel *model, const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_log_by_time")
```

#### `iec_log_names`

Purpose: iec_log_names

```go
// C: int iec_log_names(const IecModel *model, char *buf, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_log_names")
```

#### `iec_file_count`

Purpose: iec_file_count

```go
// C: int iec_file_count(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_file_count")
```

#### `iec_file_name`

Purpose: iec_file_name

```go
// C: int iec_file_name(const IecModel *model, int index, char *name, size_t cap);
purego.RegisterLibFunc(&fn, handle, "iec_file_name")
```

#### `iec_file_attr`

Purpose: iec_file_attr

```go
// C: int iec_file_attr(const IecModel *model, const char *name, uint32_t *size, uint32_t *mtime);
purego.RegisterLibFunc(&fn, handle, "iec_file_attr")
```

#### `iec_file_obtain`

Purpose: iec_file_obtain

```go
// C: int iec_file_obtain(IecModel *model, const char *source, const char *dest);
purego.RegisterLibFunc(&fn, handle, "iec_file_obtain")
```

#### `iec_model_set_file_chunk`

Purpose: Set the FileRead chunk limit; 0 restores 4096.

```go
// C: int iec_model_set_file_chunk(IecModel *model, size_t n);
purego.RegisterLibFunc(&fn, handle, "iec_model_set_file_chunk")
```

#### `iec_model_file_chunk`

Purpose: Current FileRead chunk length. A NULL model returns 4096.

```go
// C: size_t iec_model_file_chunk(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_file_chunk")
```

#### `iec_model_set_obtain_queue`

Purpose: Whether ObtainFile queues when busy. Default off; a busy request still returns DENIED.

```go
// C: int iec_model_set_obtain_queue(IecModel *model, int on);
purego.RegisterLibFunc(&fn, handle, "iec_model_set_obtain_queue")
```

#### `iec_model_obtain_queue`

Purpose: Whether ObtainFile queueing is on.

```go
// C: int iec_model_obtain_queue(const IecModel *model);
purego.RegisterLibFunc(&fn, handle, "iec_model_obtain_queue")
```

#### `iec_server_abort`

Purpose: iec_server_abort

```go
// C: int iec_server_abort(IecServer *server, uint32_t conn_id);
purego.RegisterLibFunc(&fn, handle, "iec_server_abort")
```

#### `iec_client_set_edition`

Purpose: iec_client_set_edition

```go
// C: int iec_client_set_edition(IecClient *client, int edition);
purego.RegisterLibFunc(&fn, handle, "iec_client_set_edition")
```

#### `iec_client_edition`

Purpose: iec_client_edition

```go
// C: int iec_client_edition(const IecClient *client);
purego.RegisterLibFunc(&fn, handle, "iec_client_edition")
```

#### `iec_client_edition_name`

Purpose: iec_client_edition_name

```go
// C: const char *iec_client_edition_name(const IecClient *client);
purego.RegisterLibFunc(&fn, handle, "iec_client_edition_name")
```

#### `iec_client_read_alt`

Purpose: iec_client_read_alt

```go
// C: int iec_client_read_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, uint8_t *dst, size_t cap, size_t *out_len);
purego.RegisterLibFunc(&fn, handle, "iec_client_read_alt")
```

#### `iec_client_write_alt`

Purpose: iec_client_write_alt

```go
// C: int iec_client_write_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, const uint8_t *val, size_t n);
purego.RegisterLibFunc(&fn, handle, "iec_client_write_alt")
```

#### `iec_client_parse_report`

Purpose: iec_client_parse_report

```go
// C: int iec_client_parse_report(IecClient *client, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len);
purego.RegisterLibFunc(&fn, handle, "iec_client_parse_report")
```

#### `iec_client_write_control_cmd`

Purpose: iec_client_write_control_cmd

```go
// C: int iec_client_write_control_cmd(IecClient *client, const char *domain, const char *item, const IecCtlCmd *cmd);
purego.RegisterLibFunc(&fn, handle, "iec_client_write_control_cmd")
```

#### `iec_client_log_vars`

Purpose: iec_client_log_vars

```go
// C: int iec_client_log_vars(IecClient *client, const char *journal, uint8_t *dst, size_t cap, size_t *out_len);
purego.RegisterLibFunc(&fn, handle, "iec_client_log_vars")
```

#### `iec_edition_ns`

Purpose: iec_edition_ns

```go
// C: const char *iec_edition_ns(int edition);
purego.RegisterLibFunc(&fn, handle, "iec_edition_ns")
```

#### `iec_edition_from_scl`

Purpose: iec_edition_from_scl

```go
// C: int iec_edition_from_scl(const char *version, const char *revision, const char *release);
purego.RegisterLibFunc(&fn, handle, "iec_edition_from_scl")
```

#### `iec_edition_allows`

Purpose: iec_edition_allows

```go
// C: int iec_edition_allows(int edition, int need);
purego.RegisterLibFunc(&fn, handle, "iec_edition_allows")
```

#### `iec_edition_has`

Purpose: iec_edition_has

```go
// C: int iec_edition_has(int edition, int feat);
purego.RegisterLibFunc(&fn, handle, "iec_edition_has")
```

#### `iec_edition_feat_name`

Purpose: iec_edition_feat_name

```go
// C: const char *iec_edition_feat_name(int feat);
purego.RegisterLibFunc(&fn, handle, "iec_edition_feat_name")
```

#### `iec_edition_features`

Purpose: iec_edition_features

```go
// C: const char *iec_edition_features(int edition);
purego.RegisterLibFunc(&fn, handle, "iec_edition_features")
```

#### `iec_edition_latest`

Purpose: iec_edition_latest

```go
// C: int iec_edition_latest(void);
purego.RegisterLibFunc(&fn, handle, "iec_edition_latest")
```

#### `iec_edition_count`

Purpose: iec_edition_count

```go
// C: int iec_edition_count(void);
purego.RegisterLibFunc(&fn, handle, "iec_edition_count")
```

#### `iec_edition_at`

Purpose: iec_edition_at

```go
// C: int iec_edition_at(int index);
purego.RegisterLibFunc(&fn, handle, "iec_edition_at")
```

#### `iec_edition_names`

Purpose: iec_edition_names

```go
// C: const char *iec_edition_names(void);
purego.RegisterLibFunc(&fn, handle, "iec_edition_names")
```

#### `iec_edition_backward_ok`

Purpose: iec_edition_backward_ok

```go
// C: int iec_edition_backward_ok(void);
purego.RegisterLibFunc(&fn, handle, "iec_edition_backward_ok")
```

#### `iec_edition_mms_superset`

Purpose: iec_edition_mms_superset

```go
// C: int iec_edition_mms_superset(int newer, int older);
purego.RegisterLibFunc(&fn, handle, "iec_edition_mms_superset")
```

#### `iec_edition_wire_compat`

Purpose: iec_edition_wire_compat

```go
// C: int iec_edition_wire_compat(int a, int b);
purego.RegisterLibFunc(&fn, handle, "iec_edition_wire_compat")
```

#### `iec_eth_apdu_qinq`

Purpose: iec_eth_apdu_qinq

```go
// C: size_t iec_eth_apdu_qinq(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan, uint8_t prio, uint16_t vlan_id, uint16_t vlan_outer, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);
purego.RegisterLibFunc(&fn, handle, "iec_eth_apdu_qinq")
```

