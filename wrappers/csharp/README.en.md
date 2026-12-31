# C# calls to every public API

[Language](../../README.md) · [中文](README.md) | **English**

Every `iec_*` uses a `DllImport` of the **same name** (`CallingConvention.Cdecl`). `Native` in `Program.cs` already declares all 623 public APIs; call `Native.iec_xxx(...)`. High-level types are `Model`, `Node`, `Client`, and `Server`. **Do not implement the protocol yourself.**

Parameters: [API index](../../docs/en/api-index.md). Enums and structs: [Types](../../docs/en/types.md). Return 0 on success, a negative value on failure. ConfirmedError and DataAccessError map to IEC_ERR_*; see error codes in the types document.

[Back to main README](../../README.en.md#how-each-language-calls-the-library)

## Run

```text
dotnet run --project wrappers/csharp -- tests/demo.icd
```

Handles are `IntPtr`; `int *` uses `out int`; C strings use `CharSet.Ansi`; returned `const char *` uses `Native.Text(...)`.

## Shared variables

```csharp
using var model = new Model();
IntPtr n = model.Find("DEMOLD0/GGIO1.Ind1.stVal");
IntPtr s = Native.iec_server_create(model.Handle);
IntPtr c = Native.iec_client_create();
byte[] buf = new byte[4096];
```

## All API calls, grouped by communication role

### Library info, diagnostic log, time

#### `iec_set_log_hook`

Purpose: Install the diagnostic log hook; if fn is empty the library stops reporting

```csharp
// Purpose: Install the diagnostic log hook; if fn is empty the library stops reporting
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_set_log_hook(IntPtr fn, IntPtr user);
iec_set_log_hook(fn, NULL);
```

#### `iec_set_log_level`

Purpose: Set the highest log level the library reports; default INFO

```csharp
// Purpose: Set the highest log level the library reports; default INFO
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_set_log_level(int level);
iec_set_log_level(level);
```

#### `iec_log_level`

Purpose: Read the current log level

```csharp
// Purpose: Read the current log level
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_log_level();
iec_log_level();
```

#### `iec_log_level_name`

Purpose: Map a log-level number to a short name

```csharp
// Purpose: Map a log-level number to a short name
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_log_level_name(int level);
iec_log_level_name(level);
```

#### `iec_version`

Purpose: Return the library version as a static string; do not free it

```csharp
// Purpose: Return the library version as a static string; do not free it
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_version();
// Already wrapped: 
Native.Text(Native.iec_version());
```

#### `iec_comm_profiles`

Purpose: List the 8-1 communication profiles this library implements

```csharp
// Purpose: List the 8-1 communication profiles this library implements
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_comm_profiles();
iec_comm_profiles();
```

#### `iec_fc_name`

Purpose: Two-letter functional-constraint name, such as ST

```csharp
// Purpose: Two-letter functional-constraint name, such as ST
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_fc_name(int fc);
iec_fc_name(fc);
```

#### `iec_kind_name`

Purpose: Short data-kind name, such as bool

```csharp
// Purpose: Short data-kind name, such as bool
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_kind_name(int kind);
iec_kind_name(kind);
```

#### `iec_strerror`

Purpose: Map IEC_ERR_* to a short sentence

```csharp
// Purpose: Map IEC_ERR_* to a short sentence
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_strerror(int err);
// Already wrapped: 
Native.Text(Native.iec_strerror(rc));
```

#### `iec_comm_ready`

Purpose: Bring-up self-check: edition table, short-name parse, key capability bits

```csharp
// Purpose: Bring-up self-check: edition table, short-name parse, key capability bits
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_comm_ready();
iec_comm_ready();
```

#### `iec_time_now`

Purpose: Write the current UTC into an 8-byte buffer

```csharp
// Purpose: Write the current UTC into an 8-byte buffer
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_time_now(IntPtr utc[8]);
iec_time_now(utc);
```

#### `iec_time_from_unix`

Purpose: Build an 8-byte UTC from Unix seconds and microseconds

```csharp
// Purpose: Build an 8-byte UTC from Unix seconds and microseconds
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_time_from_unix(uint seconds, uint usec, int not_sync, IntPtr utc[8]);
iec_time_from_unix(seconds, usec, not_sync, utc);
```

#### `iec_time_to_unix`

Purpose: Take Unix seconds from an 8-byte UTC

```csharp
// Purpose: Take Unix seconds from an 8-byte UTC
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_time_to_unix(IntPtr utc);
iec_time_to_unix(utc);
```

#### `iec_time_set_quality`

Purpose: Write UTC byte 8 time quality (leap second, fault, unsynchronized, accuracy)

```csharp
// Purpose: Write UTC byte 8 time quality (leap second, fault, unsynchronized, accuracy)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_time_set_quality(IntPtr utc, int leap, int fail, int unsync, int acc);
iec_time_set_quality(utc, 0, 0, 0, 10);
```

#### `iec_mono_ms`

Purpose: Monotonic milliseconds for timeouts and retransmission; wraps around

```csharp
// Purpose: Monotonic milliseconds for timeouts and retransmission; wraps around
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_mono_ms();
iec_mono_ms();
```

### Model / SCL

#### `iec_model_create`

Purpose: Create an empty model; returns NULL on failure

```csharp
// Purpose: Create an empty model; returns NULL on failure
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_create();
// Already wrapped: 
new Model();
```

#### `iec_model_destroy`

Purpose: Free the model and the report buffers, logs, and file copies it owns

```csharp
// Purpose: Free the model and the report buffers, logs, and file copies it owns
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_model_destroy(IntPtr model);
// Already wrapped: 
model.Dispose();
```

#### `iec_model_load_file`

Purpose: Load a model from an SCL file. Loads only the first IED.

```csharp
// Purpose: Load a model from an SCL file. Loads only the first IED.
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_load_file(IntPtr model, string path);
// Already wrapped: 
model.LoadFile(path);
```

#### `iec_model_load_memory`

Purpose: Load a model from SCL text in memory

```csharp
// Purpose: Load a model from SCL text in memory
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_load_memory(IntPtr model, string xml, UIntPtr len);
iec_model_load_memory(model.Handle, xml, len);
```

#### `iec_model_domain_count`

Purpose: Number of logical devices (MMS domain count)

```csharp
// Purpose: Number of logical devices (MMS domain count)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_model_domain_count(IntPtr model);
// Already wrapped: 
model.DomainCount;
```

#### `iec_model_domain_name`

Purpose: MMS domain name at index, starting at 0

```csharp
// Purpose: MMS domain name at index, starting at 0
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_domain_name(IntPtr model, int index);
// Already wrapped: 
model.DomainName(i);
```

#### `iec_model_ln_count`

Purpose: Number of logical nodes under the named logical device

```csharp
// Purpose: Number of logical nodes under the named logical device
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_ln_count(IntPtr model, string domain);
// Already wrapped: 
model.LnCount(domain);
```

#### `iec_model_ln_at`

Purpose: Logical node at index, starting at 0

```csharp
// Purpose: Logical node at index, starting at 0
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern IntPtr iec_model_ln_at(IntPtr model, string domain, int index);
// Already wrapped: 
model.LnAt(domain, i);
```

#### `iec_model_dataset_count`

Purpose: Number of data sets under the named logical device. Returns 0 if GetDirectory is not enabled

```csharp
// Purpose: Number of data sets under the named logical device. Returns 0 if GetDirectory is not enabled
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_count(IntPtr model, string domain);
// Already wrapped: 
model.DatasetCount(domain);
```

#### `iec_model_dataset_item`

Purpose: MMS name LN$name of the data set at index

```csharp
// Purpose: MMS name LN$name of the data set at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_item(IntPtr model, string domain, int index, StringBuilder item, UIntPtr cap);
// Already wrapped: 
model.DatasetItem(domain, i);
```

#### `iec_model_dataset_member_count`

Purpose: Number of data-set members

```csharp
// Purpose: Number of data-set members
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_member_count(IntPtr model, string domain, string item);
// Already wrapped: 
model.DatasetMemberCount(domain, item);
```

#### `iec_model_dataset_member_at`

Purpose: Data-set member node at index

```csharp
// Purpose: Data-set member node at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern IntPtr iec_model_dataset_member_at(IntPtr model, string domain, string item, int index);
// Already wrapped: 
model.DatasetMemberAt(domain, item, i);
```

#### `iec_model_dataset_dynamic`

Purpose: Non-zero means a deletable data set created by CreateDataSet

```csharp
// Purpose: Non-zero means a deletable data set created by CreateDataSet
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_dynamic(IntPtr model, string domain, string item);
// Already wrapped: 
model.DatasetDynamic(domain, item);
```

#### `iec_model_dataset_create`

Purpose: IED-side CreateDataSet

```csharp
// Purpose: IED-side CreateDataSet
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_create(IntPtr model, string domain, string item, IntPtr members, int nmem);
model.DatasetCreate(domain, item, members);
```

#### `iec_model_dataset_delete`

Purpose: IED-side DeleteDataSet

```csharp
// Purpose: IED-side DeleteDataSet
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_delete(IntPtr model, string domain, string item);
model.DatasetDelete(domain, item);
```

#### `iec_model_dataset_modify`

Purpose: IED-side change of members of a preconfigured data set

```csharp
// Purpose: IED-side change of members of a preconfigured data set
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_modify(IntPtr model, string domain, string item, IntPtr members, int nmem);
model.DatasetModify(domain, item, members);
```

#### `iec_model_dataset_read`

Purpose: IED-side GetDataSetValues

```csharp
// Purpose: IED-side GetDataSetValues
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_read(IntPtr model, string domain, string item, byte[] dst, UIntPtr cap, out UIntPtr out_len);
model.DatasetRead(domain, item, dst, out n);
```

#### `iec_model_dataset_write`

Purpose: IED-side SetDataSetValues. The Data count must equal the member count.

```csharp
// Purpose: IED-side SetDataSetValues. The Data count must equal the member count.
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_dataset_write(IntPtr model, string domain, string item, byte[] values, UIntPtr len);
model.DatasetWrite(domain, item, values);
```

#### `iec_model_names`

Purpose: IED-side GetNameList

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_names(IntPtr model, string domain, int name_class, StringBuilder buf, UIntPtr cap);
model.Names(domain, nameClass, buf);
```

#### `iec_model_read_all`

Purpose: IED-side GetAllDataValues

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_read_all(IntPtr model, string domain, string ln, byte[] dst, UIntPtr cap, out UIntPtr out_len);
model.ReadAll(domain, ln, dst, out n);
```

#### `iec_model_identify`

Purpose: IED-side Identify

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_identify(IntPtr model, StringBuilder vendor, UIntPtr vcap, StringBuilder mdl, UIntPtr mcap, StringBuilder rev, UIntPtr rcap);
model.Identify(vendor, mdl, rev);
```

#### `iec_model_status`

Purpose: IED-side GetServerStatus

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_model_status(IntPtr model, out uint logical, out uint physical);
model.Status(out logical, out physical);
```

#### `iec_goose_ref`

Purpose: IED-side GetGoReference

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_goose_ref(IntPtr model, string domain, string gocb, int index, StringBuilder buf, UIntPtr cap);
model.GooseRef(domain, gocb, 0, buf);
```

#### `iec_model_find`

Purpose: Find a node by ref (domain/LN.DO.DA)

```csharp
// Purpose: Find a node by ref (domain/LN.DO.DA)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern IntPtr iec_model_find(IntPtr model, string ref);
// Already wrapped: 
model.Find(ref);
```

#### `iec_model_lookup_mms`

Purpose: Find a node by MMS object name LN$FC$DO$DA

```csharp
// Purpose: Find a node by MMS object name LN$FC$DO$DA
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_lookup_mms(IntPtr model, string domain, string item, out IntPtr node, StringBuilder fc, UIntPtr fc_cap);
iec_model_lookup_mms(model.Handle, domain, item, out n, fc, (UIntPtr)fc.Capacity);
// If the fc buffer is too small, returns IEC_ERR_ARG and does not truncate.
```

#### `iec_model_ied_name`

Purpose: Read the SCL IED name; empty string if no model is loaded

```csharp
// Purpose: Read the SCL IED name; empty string if no model is loaded
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_ied_name(IntPtr model);
iec_model_ied_name(model.Handle);
```

#### `iec_model_ap_name`

Purpose: Read the SCL AccessPoint name; empty string if no model is loaded

```csharp
// Purpose: Read the SCL AccessPoint name; empty string if no model is loaded
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_ap_name(IntPtr model);
iec_model_ap_name(model.Handle);
```

#### `iec_model_scl_edition`

Purpose: Read the communication edition inferred from the SCL schema

```csharp
// Purpose: Read the communication edition inferred from the SCL schema
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_model_scl_edition(IntPtr model);
iec_model_scl_edition(model.Handle);
```

#### `iec_edition_name`

Purpose: Map an IEC_EDITION_* number to the short name Ed1/Ed2/Ed2.1/Ed2.2

```csharp
// Purpose: Map an IEC_EDITION_* number to the short name Ed1/Ed2/Ed2.1/Ed2.2
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_edition_name(int edition);
Marshal.PtrToStringAnsi(iec_edition_name(21)); // "Ed2.1"
```

#### `iec_edition_from_name`

Purpose: Parse a short name into an IEC_EDITION_* number

```csharp
// Purpose: Parse a short name into an IEC_EDITION_* number
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_edition_from_name(string name);
iec_edition_from_name("Ed2.1");
iec_edition_from_name("latest"); // Ed2.2
```

#### `iec_edition_latest` / `iec_edition_backward_ok`

```csharp
// Purpose: Return this library's latest communication edition (Ed2.2)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_edition_latest();
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_edition_backward_ok();
iec_edition_latest(); // 22
iec_edition_backward_ok(); // 0; the stack is not backward compatible
```

#### `iec_model_edition_name`

Purpose: Read the model edition short name Ed1/Ed2/Ed2.1/Ed2.2

```csharp
// Purpose: Read the model edition short name Ed1/Ed2/Ed2.1/Ed2.2
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_edition_name(IntPtr model);
iec_model_edition_name(model.Handle);
```

#### `iec_model_set_edition_name`

Purpose: Override model communication behavior with a short name

```csharp
// Purpose: Override model communication behavior with a short name
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_set_edition_name(IntPtr model, string name);
iec_model_set_edition_name(model.Handle, "Ed2.1");
```

#### `iec_client_set_edition_name`

Purpose: Name the peer IED edition with a short name; the stack is not backward compatible

```csharp
// Purpose: Name the peer IED edition with a short name; the stack is not backward compatible
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_edition_name(IntPtr client, string name);
iec_client_set_edition_name(client.Handle, "Ed1");
```

#### `iec_client_edition_has`

Purpose: Whether the peer edition has feat

```csharp
// Purpose: Whether the peer edition has feat
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_edition_has(IntPtr client, int feat);
iec_client_edition_has(client.Handle, IEC_FEAT_TEST_MODE);
```

#### `iec_model_ld_beh`

Purpose: Read logical-device LLN0.Beh.stVal; default on

```csharp
// Purpose: Read logical-device LLN0.Beh.stVal; default on
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_ld_beh(IntPtr model, string domain);
iec_model_ld_beh(model.Handle, "DEMOLD0");
```

#### `iec_model_ld_loc`

Purpose: Read LLN0.Loc.stVal: 1 local, 0 remote

```csharp
// Purpose: Read LLN0.Loc.stVal: 1 local, 0 remote
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_ld_loc(IntPtr model, string domain);
iec_model_ld_loc(model.Handle, "DEMOLD0");
```

#### `iec_goose_set_fixed`

Purpose: GOOSE INTEGER fixed length: >0 force 4 bytes, 0 compact, <0 follow the edition

```csharp
// Purpose: GOOSE INTEGER fixed length: >0 force 4 bytes, 0 compact, <0 follow the edition
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_fixed(IntPtr model, int index, int enable);
iec_goose_set_fixed(model.Handle, 0, -1);
```

#### `iec_sv_set_fixed`

Purpose: SV INTEGER fixed length; same meaning as iec_goose_set_fixed

```csharp
// Purpose: SV INTEGER fixed length; same meaning as iec_goose_set_fixed
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_fixed(IntPtr model, int index, int enable);
iec_sv_set_fixed(model.Handle, 0, -1);
```

#### `iec_model_scl_version`

Purpose: Read the Header document version, not the SCL schema

```csharp
// Purpose: Read the Header document version, not the SCL schema
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_scl_version(IntPtr model);
iec_model_scl_version(model.Handle);
```

#### `iec_model_scl_revision`

Purpose: Read the Header document revision

```csharp
// Purpose: Read the Header document revision
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_model_scl_revision(IntPtr model);
iec_model_scl_revision(model.Handle);
```

#### `iec_model_set_identify`

Purpose: Set the three MMS Identify strings for vendor, model, and revision. Each is at most 255; too long fails without truncating

```csharp
// Purpose: Set the three MMS Identify strings for vendor, model, and revision
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_model_set_identify(IntPtr model, string vendor, string mdl, string revision);
iec_model_set_identify(model.Handle, vendor, mdl, revision);
```

#### `iec_model_set_data_hook`

Purpose: Callback on data change; empty fn cancels

```csharp
// Purpose: Callback on data change; empty fn cancels
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_model_set_data_hook(IntPtr model, IntPtr fn, IntPtr user);
iec_model_set_data_hook(model.Handle, fn, NULL);
```

#### `iec_model_set_sim`

Purpose: Turn the GOOSE/SV simulation bit on or off

```csharp
// Purpose: Turn the GOOSE/SV simulation bit on or off
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_model_set_sim(IntPtr model, int enable);
iec_model_set_sim(model.Handle, enable);
```

#### `iec_model_sim`

Purpose: Read the current simulation switch (does not consider whether the edition allows it)

```csharp
// Purpose: Read the current simulation switch (does not consider whether the edition allows it)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_model_sim(IntPtr model);
iec_model_sim(model.Handle);
```

### Data nodes

#### `iec_node_name`

Purpose: Read the node short name

```csharp
// Purpose: Read the node short name
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_name(IntPtr node);
iec_node_name(n);
```

#### `iec_node_kind`

Purpose: Read the node data kind

```csharp
// Purpose: Read the node data kind
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_kind(IntPtr node);
iec_node_kind(n);
```

#### `iec_node_bit_len`

Purpose: Read leaf width: SCL bit count for integers, 64 for FLOAT64, bit count for bit strings

```csharp
// Purpose: Read leaf width
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_bit_len(IntPtr node);
iec_node_bit_len(n);
```

#### `iec_node_vis_max`

Purpose: Read the maximum byte count of a visible string / Unicode

```csharp
// Purpose: Read the maximum byte count of a visible string / Unicode
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_vis_max(IntPtr node);
iec_node_vis_max(n);
```

#### `iec_node_octet_max`

Purpose: Read the maximum octet byte count (64 for Octet64)

```csharp
// Purpose: Read the maximum octet byte count (64 for Octet64)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_octet_max(IntPtr node);
iec_node_octet_max(n);
```

#### `iec_node_fc`

Purpose: Read the two-letter functional constraint of the node

```csharp
// Purpose: Read the two-letter functional constraint of the node
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_fc(IntPtr node);
iec_node_fc(n);
```

#### `iec_node_child`

Purpose: Get the first child node

```csharp
// Purpose: Get the first child node
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_child(IntPtr node);
iec_node_child(n);
```

#### `iec_node_child_count`

Purpose: Read the number of direct children

```csharp
// Purpose: Read the number of direct children
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_child_count(IntPtr node);
iec_node_child_count(n);
```

#### `iec_node_child_at`

Purpose: Get the direct child at index, starting at 0

```csharp
// Purpose: Get the direct child at index, starting at 0
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_child_at(IntPtr node, int index);
iec_node_child_at(n, index);
```

#### `iec_node_child_named`

Purpose: Find a direct child by short name

```csharp
// Purpose: Find a direct child by short name
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_child_named(IntPtr parent, string name);
iec_node_child_named(n, name);
```

#### `iec_node_next`

Purpose: Get the next sibling node

```csharp
// Purpose: Get the next sibling node
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_next(IntPtr node);
iec_node_next(n);
```

#### `iec_node_parent`

Purpose: Get the parent node

```csharp
// Purpose: Get the parent node
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_parent(IntPtr node);
iec_node_parent(n);
```

#### `iec_node_obj_ref`

Purpose: Build domain/LN.DO.DA; inverse of iec_model_find

```csharp
// Purpose: Build domain/LN.DO.DA; inverse of iec_model_find
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_obj_ref(IntPtr node, StringBuilder dst, UIntPtr cap);
iec_node_obj_ref(n, ref, (UIntPtr)ref.Capacity);
```

#### `iec_node_mms_item`

Purpose: Build LN$FC$DO$DA for the MMS object name

```csharp
// Purpose: Build LN$FC$DO$DA for the MMS object name
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_mms_item(IntPtr node, StringBuilder item, UIntPtr cap);
iec_node_mms_item(n, item, (UIntPtr)item.Capacity);
```

#### `iec_node_set_bool`

Purpose: Write a Boolean leaf

```csharp
// Purpose: Write a Boolean leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_bool(IntPtr node, int value);
// Already wrapped: 
Native.iec_node_set_bool(node, 1);
```

#### `iec_node_get_bool`

Purpose: Read a Boolean leaf

```csharp
// Purpose: Read a Boolean leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_bool(IntPtr node, out int value);
// Already wrapped: 
Native.iec_node_get_bool(node, out int v);
```

#### `iec_node_set_int`

Purpose: Write a signed-integer leaf

```csharp
// Purpose: Write a signed-integer leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_int(IntPtr node, int value);
iec_node_set_int(n, value);
```

#### `iec_node_get_int`

Purpose: Read a signed-integer leaf

```csharp
// Purpose: Read a signed-integer leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_int(IntPtr node, out int value);
iec_node_get_int(n, value);
```

#### `iec_node_set_int128`

Purpose: Write an INT128 leaf; be is 16-byte big-endian two's complement

```csharp
// Purpose: Write an INT128 leaf; be is 16-byte big-endian two's complement
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_int128(IntPtr node, byte[] be);
iec_node_set_int128(n, be);
```

#### `iec_node_get_int128`

Purpose: Read an INT128 leaf; returns IEC_ERR_TYPE if not 128 bits

```csharp
// Purpose: Read an INT128 leaf; returns IEC_ERR_TYPE if not 128 bits
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_int128(IntPtr node, byte[] be);
iec_node_get_int128(n, be);
```

#### `iec_node_set_uint128`

Purpose: Write an INT128U leaf; be is 16-byte unsigned big-endian

```csharp
// Purpose: Write an INT128U leaf; be is 16-byte unsigned big-endian
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_uint128(IntPtr node, byte[] be);
iec_node_set_uint128(n, be);
```

#### `iec_node_get_uint128`

Purpose: Read an INT128U leaf; returns IEC_ERR_TYPE if not 128 bits

```csharp
// Purpose: Read an INT128U leaf; returns IEC_ERR_TYPE if not 128 bits
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_uint128(IntPtr node, byte[] be);
iec_node_get_uint128(n, be);
```

#### `iec_node_set_float`

Purpose: Write a float leaf

```csharp
// Purpose: Write a float leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_float(IntPtr node, IntPtr value);
// Already wrapped: 
Native.iec_node_set_float(node, f);
```

#### `iec_node_get_float`

Purpose: Read a float leaf

```csharp
// Purpose: Read a float leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_float(IntPtr node, out float value);
// Already wrapped: 
Native.iec_node_get_float(node, out float f);
```

#### `iec_node_set_bitstr`

Purpose: Write a bit-string leaf; bit 0 is the first bit sent

```csharp
// Purpose: Write a bit-string leaf; bit 0 is the first bit sent
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_bitstr(IntPtr node, uint bits, int bit_len);
iec_node_set_bitstr(n, bits, bit_len);
```

#### `iec_node_get_bitstr`

Purpose: Read a bit-string leaf

```csharp
// Purpose: Read a bit-string leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_bitstr(IntPtr node, out int bits, out int bit_len);
iec_node_get_bitstr(n, bits, bit_len);
```

#### `iec_node_set_bitstr_bytes`

Purpose: Write a bit string of any length; bit0 is the high bit of the first byte

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_bitstr_bytes(IntPtr node, byte[] bytes, int bit_len);
iec_node_set_bitstr_bytes(n, bytes, bit_len);
```

#### `iec_node_get_bitstr_bytes`

Purpose: Read a bit string of any length into a byte buffer

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_bitstr_bytes(IntPtr node, byte[] dst, UIntPtr cap, out int bit_len);
iec_node_get_bitstr_bytes(n, dst, (UIntPtr)dst.Length, out bit_len);
```

#### `iec_node_set_vis`

Purpose: Write a visible-string leaf (stores only the pointer; the caller keeps it alive)

```csharp
// Purpose: Write a visible-string leaf (stores only the pointer; the caller keeps it alive)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_node_set_vis(IntPtr node, string text);
iec_node_set_vis(n, text);
```

#### `iec_node_vis`

Purpose: Read a visible-string leaf

```csharp
// Purpose: Read a visible-string leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_node_vis(IntPtr node);
iec_node_vis(n);
```

#### `iec_node_set_octet`

Purpose: Write an octet leaf (OctetN, orIdent, Owner)

```csharp
// Purpose: Write an octet leaf (OctetN, orIdent, Owner)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_octet(IntPtr node, byte[] data, UIntPtr n);
iec_node_set_octet(n, data, n);
```

#### `iec_node_get_octet`

Purpose: Read an octet leaf

```csharp
// Purpose: Read an octet leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_octet(IntPtr node, byte[] dst, UIntPtr cap, out UIntPtr out_n);
iec_node_get_octet(n, dst, cap, out out_n);
```

#### `iec_node_set_utc`

Purpose: Write a UTC time leaf (8 bytes)

```csharp
// Purpose: Write a UTC time leaf (8 bytes)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_utc(IntPtr node, byte[] utc);
iec_node_set_utc(n, utc);
```

#### `iec_node_get_utc`

Purpose: Read a UTC time leaf into an 8-byte buffer

```csharp
// Purpose: Read a UTC time leaf into an 8-byte buffer
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_utc(IntPtr node, byte[] utc);
iec_node_get_utc(n, utc);
```

#### `iec_node_set_quality`

Purpose: Write 13-bit quality and sync the sibling bit string named q

```csharp
// Purpose: Write 13-bit quality and sync the sibling bit string named q
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_quality(IntPtr node, ushort quality);
iec_node_set_quality(n, quality);
```

#### `iec_node_get_quality`

Purpose: Read 13-bit quality

```csharp
// Purpose: Read 13-bit quality
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_get_quality(IntPtr node, out ushort quality);
iec_node_get_quality(n, quality);
```

#### `iec_node_set_qbit`

Purpose: Set or clear quality bits; on non-zero sets, 0 clears

```csharp
// Purpose: Set or clear quality bits; on non-zero sets, 0 clears
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_set_qbit(IntPtr node, ushort mask, int on);
iec_node_set_qbit(n, mask, on);
```

#### `iec_node_substitute_bool`

Purpose: Substitute the leaf with a Boolean; when enabled is non-zero, get returns the substitute value

```csharp
// Purpose: Substitute the leaf with a Boolean; when enabled is non-zero, get returns the substitute value
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_bool(IntPtr node, int enabled, int value, ushort quality);
iec_node_substitute_bool(n, enabled, value, quality);
```

#### `iec_node_substitute_utc`

Purpose: Substitute a time leaf with Timestamp/EntryTime; get_utc and MMS reads return the substitute value

```csharp
// Purpose: Substitute a time leaf with Timestamp/EntryTime; get_utc and MMS reads return the substitute value
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_utc(IntPtr node, int enabled, byte[] utc, ushort quality);
iec_node_substitute_utc(n, enabled, utc, quality);
```

#### `iec_node_substitute_int128`

Purpose: Substitute an integer leaf with INT128; get_int128 and MMS reads return the substitute value

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_int128(IntPtr node, int enabled, byte[] be, ushort quality);
iec_node_substitute_int128(n, enabled, be, quality);
```

#### `iec_node_substitute_int64`

Purpose: Substitute an integer leaf with INT64; get_int64 and MMS reads return the substitute value

```csharp
// Purpose: Substitute an integer leaf with INT64; get_int64 and MMS reads return the substitute value
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_int64(IntPtr node, int enabled, long value, ushort quality);
iec_node_substitute_int64(n, enabled, value, quality);
```

#### `iec_node_substitute_uint128`

Purpose: Substitute an unsigned leaf with INT128U; get_uint128 and MMS reads return the substitute value

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_uint128(IntPtr node, int enabled, byte[] be, ushort quality);
iec_node_substitute_uint128(n, enabled, be, quality);
```

#### `iec_node_substitute_uint64`

Purpose: Substitute an unsigned leaf with INT64U; get_uint64 and MMS reads return the substitute value

```csharp
// Purpose: Substitute an unsigned leaf with INT64U; get_uint64 and MMS reads return the substitute value
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_uint64(IntPtr node, int enabled, ulong value, ushort quality);
iec_node_substitute_uint64(n, enabled, value, quality);
```

#### `iec_node_substitute_double`

Purpose: Substitute a float leaf with FLOAT64; get_double and MMS reads return the substitute value

```csharp
// Purpose: Substitute a float leaf with FLOAT64; get_double and MMS reads return the substitute value
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_double(IntPtr node, int enabled, double value, ushort quality);
iec_node_substitute_double(n, enabled, value, quality);
```

#### `iec_node_substitute_octet`

Purpose: Substitute an OctetN leaf with octets; get_octet and MMS reads return the substitute value

```csharp
// Purpose: Substitute an OctetN leaf with octets; get_octet and MMS reads return the substitute value
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_octet(IntPtr node, int enabled, byte[] data, UIntPtr n, ushort quality);
iec_node_substitute_octet(n, enabled, data, (UIntPtr)data.Length, quality);
```

#### `iec_node_substitute_bitstr`

Purpose: Substitute a Dbpos/Check/quality leaf with a bit string; get_bitstr and MMS reads return the substitute value

```csharp
// Purpose: Substitute a Dbpos/Check/quality leaf with a bit string; get_bitstr and MMS reads return the substitute value
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_bitstr(IntPtr node, int enabled, uint bits, int bit_len, ushort quality);
iec_node_substitute_bitstr(n, enabled, bits, bit_len, quality);
```

#### `iec_node_substitute_bitstr_bytes`

Purpose: Substitute the leaf with a bit string of any length

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_substitute_bitstr_bytes(IntPtr node, int enabled, byte[] bytes, int bit_len, ushort quality);
iec_node_substitute_bitstr_bytes(n, enabled, bytes, bit_len, quality);
```

#### `iec_node_substitute_utf8`

Purpose: Substitute a UTF-8 leaf with Unicode; get vis and MMS reads return the substitute value

```csharp
// Purpose: Substitute a UTF-8 leaf with Unicode; get vis and MMS reads return the substitute value
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_node_substitute_utf8(IntPtr node, int enabled, string text, ushort quality);
iec_node_substitute_utf8(n, enabled, text, quality);
```

#### `iec_node_transient`

Purpose: Whether the node or its data object is marked SCL transient

```csharp
// Purpose: Whether the node or its data object is marked SCL transient
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_node_transient(IntPtr node);
iec_node_transient(n);
```

### Control and setting groups (IED)

#### `iec_control_set_handler`

Purpose: Install the control hook; fn is called on a real Operate

```csharp
// Purpose: Install the control hook; fn is called on a real Operate
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_control_set_handler(IntPtr model, IntPtr fn, IntPtr user);
iec_control_set_handler(model.Handle, fn, NULL);
```

#### `iec_control_select`

Purpose: Select: select the control object by client_id. Set true when the object has stSeld.

```csharp
// Purpose: Select: select the control object by client_id. Set true when the object has stSeld.
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_control_select(IntPtr model, string ref, uint client_id, int test, out int add_cause);
iec_control_select(model.Handle, ref, client_id, test, add_cause);
```

#### `iec_control_operate`

Purpose: Operate: execute the control command and change process state

```csharp
// Purpose: Operate: execute the control command and change process state
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_control_operate(IntPtr model, string ref, ref IecCtlCmd cmd, out int add_cause);
iec_control_operate(model.Handle, ref, ref cmd, add_cause);
```

#### `iec_control_cancel`

Purpose: Cancel: release the select held by this client_id

```csharp
// Purpose: Cancel: release the select held by this client_id
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_control_cancel(IntPtr model, string ref, uint client_id, out int add_cause);
iec_control_cancel(model.Handle, ref, client_id, add_cause);
```

#### `iec_control_cancel_cmd`

Purpose: Cancel with the full control parameters

```csharp
// Purpose: Cancel with the full control parameters
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_control_cancel_cmd(IntPtr model, string ref, ref IecCtlCmd cmd, out int add_cause);
iec_control_cancel_cmd(model.Handle, ref, ref cmd, add_cause);
```

#### `iec_control_tick`

Purpose: Clear expired selects; now_ms is monotonic milliseconds

```csharp
// Purpose: Clear expired selects; now_ms is monotonic milliseconds
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_control_tick(IntPtr model, uint now_ms);
iec_control_tick(model.Handle, now_ms);
```

#### `iec_sg_select_active`

Purpose: Switch the active setting group; sg starts at 1

```csharp
// Purpose: Switch the active setting group; sg starts at 1
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_select_active(IntPtr model, int sg);
iec_sg_select_active(model.Handle, sg);
```

#### `iec_sg_select_edit`

Purpose: Select the edit setting group; sg starts at 1

```csharp
// Purpose: Select the edit setting group; sg starts at 1
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_select_edit(IntPtr model, int sg);
iec_sg_select_edit(model.Handle, sg);
```

#### `iec_sg_set_bool`

Purpose: Write a Boolean setting into the current edit group

```csharp
// Purpose: Write a Boolean setting into the current edit group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_bool(IntPtr model, string ref, int value);
iec_sg_set_bool(model.Handle, ref, value);
```

#### `iec_sg_confirm`

Purpose: Confirm the edit group; new values are read only after switching the active group

```csharp
// Purpose: Confirm the edit group; new values are read only after switching the active group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_confirm(IntPtr model);
iec_sg_confirm(model.Handle);
```

#### `iec_sg_get_bool`

Purpose: Read the Boolean setting of the current active group

```csharp
// Purpose: Read the Boolean setting of the current active group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_bool(IntPtr model, string ref, out int value);
iec_sg_get_bool(model.Handle, ref, value);
```

#### `iec_sg_active`

Purpose: Read the current active setting-group number

```csharp
// Purpose: Read the current active setting-group number
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_active(IntPtr model);
iec_sg_active(model.Handle);
```

#### `iec_sg_edit`

Purpose: Read the current edit setting-group number; 0 means no edit group

```csharp
// Purpose: Read the current edit setting-group number; 0 means no edit group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_edit(IntPtr model);
iec_sg_edit(model.Handle);
```

#### `iec_sg_count`

Purpose: Read the setting-group count NumOfSG

```csharp
// Purpose: Read the setting-group count NumOfSG
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_count(IntPtr model);
iec_sg_count(model.Handle);
```

#### `iec_sg_last_act`

Purpose: Read the time of the last active-group switch LActTm

```csharp
// Purpose: Read the time of the last active-group switch LActTm
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_last_act(IntPtr model, byte[] utc);
iec_sg_last_act(model.Handle, utc);
```

#### `iec_sg_reserve`

Purpose: Ed2.1 reserve SGCB; seconds is the duration; <=0 releases

```csharp
// Purpose: Ed2.1 reserve SGCB; seconds is the duration; <=0 releases
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_reserve(IntPtr model, int seconds, uint clientId);
iec_sg_reserve(model.Handle, seconds, clientId);
```

#### `iec_sg_resv_tms`

Purpose: Read remaining seconds of SGCB.ResvTms

```csharp
// Purpose: Read remaining seconds of SGCB.ResvTms
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_resv_tms(IntPtr model);
iec_sg_resv_tms(model.Handle);
```

#### `iec_sg_resv_owner`

Purpose: Read the client id that reserved SGCB; 0 if not reserved

```csharp
// Purpose: Read the client id that reserved SGCB; 0 if not reserved
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sg_resv_owner(IntPtr model);
iec_sg_resv_owner(model.Handle);
```

#### `iec_sgcb_info`

Purpose: IED-side read of current setting-group control-block attributes

```csharp
// Purpose: IED-side read of current setting-group control-block attributes
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sgcb_info(IntPtr model, IntPtr info);
Native.iec_sgcb_info(model.Handle, info);
```

### Reports (IED)

#### `iec_report_count`

Purpose: Number of report control-block instances in the model

```csharp
// Purpose: Identifier string of the report instance at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_count(IntPtr model);
// Already wrapped: 
Native.iec_report_count(model.Handle);
```

#### `iec_report_id`

Purpose: Identifier string of the report instance at index

```csharp
// Purpose: Identifier string of the report instance at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_report_id(IntPtr model, int index);
// Already wrapped: 
Native.Text(Native.iec_report_id(model.Handle, i));
```

#### `iec_report_item`

Purpose: MMS name LN$BR$name or LN$RP$name of the report instance at index

```csharp
// Purpose: MMS name LN$BR$name or LN$RP$name of the report instance at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_report_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);
iec_report_item(model.Handle, i, item, (UIntPtr)item.Capacity);
```

#### `iec_report_datset`

Purpose: DatSet of the report instance at index (SCL datSet name)

```csharp
// Purpose: DatSet of the report instance at index (SCL datSet name)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_report_datset(IntPtr model, int index);
Native.Text(Native.iec_report_datset(model.Handle, i));
```

#### `iec_report_conf_rev`

Purpose: ConfRev of the report instance at index

```csharp
// Purpose: ConfRev of the report instance at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_report_conf_rev(IntPtr model, int index);
Native.iec_report_conf_rev(model.Handle, i);
```

#### `iec_report_buffered`

Purpose: Whether this instance is a buffered report (1 buffered, 0 unbuffered)

```csharp
// Purpose: Whether this instance is a buffered report (1 buffered, 0 unbuffered)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_buffered(IntPtr model, int index);
iec_report_buffered(model.Handle, index);
```

#### `iec_report_enable`

Purpose: Enable or disable this report instance and record client_id

```csharp
// Purpose: Enable or disable this report instance and record client_id
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_enable(IntPtr model, int index, int enabled, uint client_id);
iec_report_enable(model.Handle, index, enabled, client_id);
```

#### `iec_report_enabled`

Purpose: Whether the report instance at index is enabled

```csharp
// Purpose: Whether the report instance at index is enabled
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_enabled(IntPtr model, int index);
Native.iec_report_enabled(model.Handle, i);
```

#### `iec_report_info`

Purpose: IED-side read of current attributes of the report instance at index

```csharp
// Purpose: IED-side read of current attributes of the report instance at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_info(IntPtr model, int index, IntPtr info);
Native.iec_report_info(model.Handle, i, info);
```

#### `iec_report_set_optflds`

Purpose: IED-side write of report optional fields; fails if already enabled

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_set_optflds(IntPtr model, int index, uint bits);
Native.iec_report_set_optflds(model.Handle, i, bits);
```

#### `iec_report_set_trgops`

Purpose: IED-side write of report trigger options; fails if already enabled

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_set_trgops(IntPtr model, int index, uint bits);
Native.iec_report_set_trgops(model.Handle, i, bits);
```

#### `iec_report_set_buftm`

Purpose: IED-side write of report buffer time; fails if already enabled

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_set_buftm(IntPtr model, int index, uint ms);
Native.iec_report_set_buftm(model.Handle, i, ms);
```

#### `iec_report_set_intgpd`

Purpose: IED-side write of report integrity period; fails if already enabled

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_set_intgpd(IntPtr model, int index, uint ms);
Native.iec_report_set_intgpd(model.Handle, i, ms);
```

#### `iec_report_set_rptid`

Purpose: IED-side write of report identifier; fails if already enabled

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_report_set_rptid(IntPtr model, int index, string rptid);
Native.iec_report_set_rptid(model.Handle, i, rptid);
```

#### `iec_report_set_datset`

Purpose: IED-side change of the report data set; fails if already enabled

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_report_set_datset(IntPtr model, int index, string datset);
Native.iec_report_set_datset(model.Handle, i, datset);
```

#### `iec_report_reserve`

Purpose: IED-side reserve of a report instance

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_reserve(IntPtr model, int index, int resv_tms, uint client_id);
Native.iec_report_reserve(model.Handle, i, resv_tms, client_id);
```

#### `iec_report_reserved`

Purpose: Read report reservation

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_reserved(IntPtr model, int index, out int resv_tms);
Native.iec_report_reserved(model.Handle, i, out resv_tms);
```

#### `iec_report_set_segment_max`

Purpose: Set the content-byte limit of one segmented report; 0 uses the default 900

```csharp
// Purpose: Set the content-byte limit of one segmented report; 0 uses the default 900
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_set_segment_max(IntPtr model, int index, int max_bytes);
iec_report_set_segment_max(model.Handle, index, max_bytes);
```

#### `iec_report_gi`

Purpose: Send GI to this report instance

```csharp
// Purpose: Send GI to this report instance
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_gi(IntPtr model, int index);
iec_report_gi(model.Handle, index);
```

#### `iec_report_buffered_count`

Purpose: Number of reports still buffered and not yet taken for this instance

```csharp
// Purpose: Close the report buffer wait window and send integrity reports on the integrity period
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_buffered_count(IntPtr model, int index);
iec_report_buffered_count(model.Handle, index);
```

#### `iec_report_tick`

Purpose: Close the report buffer wait window and send integrity reports on the integrity period

```csharp
// Purpose: Close the report buffer wait window and send integrity reports on the integrity period
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_report_tick(IntPtr model, uint now_ms);
iec_report_tick(model.Handle, now_ms);
```

#### `iec_report_encode`

Purpose: Take one report and encode it into the caller buffer

```csharp
// Purpose: Take one report and encode it into the caller buffer
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_encode(IntPtr model, int index, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_report_encode(model.Handle, index, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_report_encode_mms`

Purpose: Take one report and wrap it in an MMS information report (variable-list name RPT)

```csharp
// Purpose: Write the 8-byte entry id of the oldest buffered report into id without taking that report
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_encode_mms(IntPtr model, int index, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_report_encode_mms(model.Handle, index, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_report_head_entry`

Purpose: Write the 8-byte entry id of the oldest buffered report into id without taking that report

```csharp
// Purpose: Write the 8-byte entry id of the oldest buffered report into id without taking that report
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_head_entry(IntPtr model, int index, IntPtr id[8]);
iec_report_head_entry(model.Handle, index, id);
```

#### `iec_report_sync`

Purpose: Drop buffered reports whose entry id is not greater than id

```csharp
// Purpose: Drop buffered reports whose entry id is not greater than id
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_sync(IntPtr model, int index, IntPtr id[8]);
iec_report_sync(model.Handle, index, id);
```

#### `iec_report_purge`

Purpose: Clear the buffer of this report instance

```csharp
// Purpose: Clear the buffer of this report instance
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_purge(IntPtr model, int index);
iec_report_purge(model.Handle, index);
```

### GOOSE

#### `iec_goose_set_hook`

Purpose: Install the GOOSE send hook; the hook receives a complete Ethernet frame (0x88B8)

```csharp
// Purpose: Install the GOOSE send hook; the hook receives a complete Ethernet frame (0x88B8)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_goose_set_hook(IntPtr model, IntPtr fn, IntPtr user);
iec_goose_set_hook(model.Handle, fn, NULL);
```

#### `iec_goose_count`

Purpose: Number of GOOSE control blocks in the model

```csharp
// Purpose: Advance GOOSE retransmission on the heartbeat interval
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_count(IntPtr model);
// Already wrapped: 
Native.iec_goose_count(model.Handle);
```

#### `iec_goose_id`

Purpose: GoID of the GoCB at index

```csharp
// Purpose: GoID of the GoCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_goose_id(IntPtr model, int index);
iec_goose_id(model.Handle, i);
```

#### `iec_goose_item`

Purpose: MMS name LN$GO$name of the GoCB at index

```csharp
// Purpose: MMS name LN$GO$name of the GoCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_goose_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);
iec_goose_item(model.Handle, i, item, (UIntPtr)item.Capacity);
```

#### `iec_goose_datset`

Purpose: DatSet of the GoCB at index (SCL datSet name)

```csharp
// Purpose: DatSet of the GoCB at index (SCL datSet name)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_goose_datset(IntPtr model, int index);
Native.Text(Native.iec_goose_datset(model.Handle, i));
```

#### `iec_goose_conf_rev`

Purpose: ConfRev of the GoCB at index

```csharp
// Purpose: ConfRev of the GoCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_goose_conf_rev(IntPtr model, int index);
Native.iec_goose_conf_rev(model.Handle, i);
```

#### `iec_goose_tick`

Purpose: Advance GOOSE retransmission on the heartbeat interval. This frame is not sent if members are empty or encode fails.

```csharp
// Purpose: Advance GOOSE retransmission on the heartbeat interval
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_goose_tick(IntPtr model, uint now_ms);
iec_goose_tick(model.Handle, now_ms);
```

#### `iec_goose_enable`

Purpose: IED-side enable or disable GOOSE publishing

```csharp
// Purpose: IED-side enable or disable GOOSE publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_enable(IntPtr model, int index, int enabled);
iec_goose_enable(model.Handle, index, enabled);
```

#### `iec_goose_enabled`

Purpose: Whether the GoCB at index is publishing

```csharp
// Purpose: Whether the GoCB at index is publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_enabled(IntPtr model, int index);
Native.iec_goose_enabled(model.Handle, i);
```

#### `iec_goose_st_num`

Purpose: Current stNum of the GoCB at index

```csharp
// Purpose: Current stNum of the GoCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_goose_st_num(IntPtr model, int index);
Native.iec_goose_st_num(model.Handle, i);
```

#### `iec_goose_sq_num`

Purpose: Current sqNum of the GoCB at index

```csharp
// Purpose: Current sqNum of the GoCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_goose_sq_num(IntPtr model, int index);
Native.iec_goose_sq_num(model.Handle, i);
```

#### `iec_goose_info`

Purpose: IED-side read of current attributes of the GoCB at index

```csharp
// Purpose: IED-side read of current attributes of the GoCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_info(IntPtr model, int index, IntPtr info);
Native.iec_goose_info(model.Handle, i, info);
```

#### `iec_goose_set_min_ms`

Purpose: IED-side write of GOOSE minimum retransmission interval; fails while publishing

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_min_ms(IntPtr model, int index, uint ms);
Native.iec_goose_set_min_ms(model.Handle, i, ms);
```

#### `iec_goose_set_max_ms`

Purpose: IED-side write of GOOSE heartbeat interval; fails while publishing

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_max_ms(IntPtr model, int index, uint ms);
Native.iec_goose_set_max_ms(model.Handle, i, ms);
```

#### `iec_goose_set_id`

Purpose: IED-side write of GoID; fails while publishing

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_goose_set_id(IntPtr model, int index, string goid);
Native.iec_goose_set_id(model.Handle, i, goid);
```

#### `iec_goose_set_datset`

Purpose: IED-side change of the GOOSE data set; fails while publishing

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_goose_set_datset(IntPtr model, int index, string datset);
Native.iec_goose_set_datset(model.Handle, i, datset);
```

#### `iec_goose_set_sec`

Purpose: Set the GOOSE 62351-6 key; AES-GCM also encrypts the APDU; alg 0 turns it off

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_sec(IntPtr model, int alg, byte[] key, UIntPtr key_n, uint key_id);
iec_goose_set_sec(model.Handle, alg, key, key_n, key_id);
```

#### `iec_goose_set_sec_next`

Purpose: Register the next GOOSE 62351-6 key; alg 0 clears it

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_sec_next(IntPtr model, int alg, byte[] key, UIntPtr key_n, uint key_id);
iec_goose_set_sec_next(model.Handle, alg, key, key_n, key_id);
```

#### `iec_goose_decode`

Purpose: Decode a GOOSE Ethernet frame: application id, state number, retransmission number, first Boolean member

```csharp
// Purpose: Decode a GOOSE Ethernet frame: application id, state number, retransmission number, first Boolean member
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_goose_decode(byte[] frame, UIntPtr len, string goid, UIntPtr goid_cap, out int st_num, out int sq_num, out int bool_value, out int has_bool);
iec_goose_decode(frame, len, goid, goid_cap, st_num, sq_num, bool_value, has_bool);
```

#### `iec_goose_alldata`

Purpose: Take all data members from a GOOSE frame

```csharp
// Purpose: Take all data members from a GOOSE frame
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_alldata(byte[] frame, UIntPtr len, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_goose_alldata(frame, len, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_goose_apply`

Purpose: Write GOOSE allData into the model data set and ExtRef by goID

```csharp
// Purpose: Write GOOSE allData into the model data set and ExtRef by goID
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_apply(IntPtr model, byte[] frame, UIntPtr len);
iec_goose_apply(model.Handle, frame, len);
```

#### `iec_goose_live`

Purpose: Subscriber side: whether the latest frame of this GoCB is still within timeAllowedtoLive

```csharp
// Purpose: Subscriber side: whether the latest frame of this GoCB is still within timeAllowedtoLive
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_live(IntPtr model, int index);
iec_goose_live(model.Handle, index);
```

#### `iec_goose_phyaddr`

Purpose: Read GoCB.DstAddress (PHYCOMADDR)

```csharp
// Purpose: Read GoCB.DstAddress (PHYCOMADDR)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_phyaddr(IntPtr model, int index, byte[] mac, out byte prio, out ushort vlan, out ushort appid);
iec_goose_phyaddr(model.Handle, index, mac, out prio, out vlan, out appid);
```

#### `iec_goose_set_phyaddr`

Purpose: Write GoCB.DstAddress; fails while publishing

```csharp
// Purpose: Write GoCB.DstAddress; fails while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_goose_set_phyaddr(IntPtr model, int index, byte[] mac, byte prio, ushort vlan, ushort appid);
iec_goose_set_phyaddr(model.Handle, index, mac, prio, vlan, appid);
```

### Sampled values

#### `iec_sv_alldata`

Purpose: Take the sample data block from a sampled-value frame

```csharp
// Purpose: Take the sample data block from a sampled-value frame
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_alldata(byte[] frame, UIntPtr len, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_sv_alldata(frame, len, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_sv_set_hook`

Purpose: Install the sampled-value send hook; the hook receives a complete Ethernet frame (0x88BA)

```csharp
// Purpose: Install the sampled-value send hook; the hook receives a complete Ethernet frame (0x88BA)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_sv_set_hook(IntPtr model, IntPtr fn, IntPtr user);
iec_sv_set_hook(model.Handle, fn, NULL);
```

#### `iec_sv_count`

Purpose: Number of sampled-value control blocks in the model

```csharp
// Purpose: Number of sampled-value control blocks in the model
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_count(IntPtr model);
// Already wrapped: 
Native.iec_sv_count(model.Handle);
```

#### `iec_sv_id`

Purpose: svID of the SvCB at index

```csharp
// Purpose: svID of the SvCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_sv_id(IntPtr model, int index);
iec_sv_id(model.Handle, i);
```

#### `iec_sv_item`

Purpose: MMS name LN$MS$name or LN$US$name of the SvCB at index

```csharp
// Purpose: MMS name LN$MS$name or LN$US$name of the SvCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sv_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);
iec_sv_item(model.Handle, i, item, (UIntPtr)item.Capacity);
```

#### `iec_sv_datset`

Purpose: DatSet of the SvCB at index (SCL datSet name)

```csharp
// Purpose: DatSet of the SvCB at index (SCL datSet name)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_sv_datset(IntPtr model, int index);
Native.Text(Native.iec_sv_datset(model.Handle, i));
```

#### `iec_sv_conf_rev`

Purpose: ConfRev of the SvCB at index

```csharp
// Purpose: ConfRev of the SvCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_sv_conf_rev(IntPtr model, int index);
Native.iec_sv_conf_rev(model.Handle, i);
```

#### `iec_sv_set_92le`

Purpose: Turn 9-2LE integer-channel packing on or off

```csharp
// Purpose: Turn 9-2LE integer-channel packing on or off
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_92le(IntPtr model, int index, int enable);
iec_sv_set_92le(model.Handle, index, enable);
```

#### `iec_sv_92le_pack`

Purpose: Pack current, voltage, and quality into a 9-2LE sample block

```csharp
// Purpose: Pack current, voltage, and quality into a 9-2LE sample block
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_92le_pack(out int amp, out int q, int nch, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_sv_92le_pack(amp, q, nch, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_sv_92le_get`

Purpose: Take amplitude and quality of channel ch from a 9-2LE sample block

```csharp
// Purpose: Take amplitude and quality of channel ch from a 9-2LE sample block
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_92le_get(byte[] sample, UIntPtr n, int ch, out int amp, out int q);
iec_sv_92le_get(sample, n, ch, amp, q);
```

#### `iec_sv_publish`

Purpose: Publish the current sample queue of this SvCB as one Ethernet frame. Returns an error if data-set members are empty or packing fails.

```csharp
// Purpose: Publish the current sample queue of this SvCB as one Ethernet frame
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_publish(IntPtr model, int index);
iec_sv_publish(model.Handle, index);
```

#### `iec_sv_set_sec`

Purpose: Set the sampled-value 62351-6 key; AES-GCM also encrypts the APDU; same parameters as iec_goose_set_sec

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_sec(IntPtr model, int alg, byte[] key, UIntPtr key_n, uint key_id);
iec_sv_set_sec(model.Handle, alg, key, key_n, key_id);
```

#### `iec_sv_set_sec_next`

Purpose: Register the next sampled-value 62351-6 key; same parameters as iec_sv_set_sec

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_sec_next(IntPtr model, int alg, byte[] key, UIntPtr key_n, uint key_id);
iec_sv_set_sec_next(model.Handle, alg, key, key_n, key_id);
```

#### `iec_sv_enable`

Purpose: IED-side enable or disable sampled-value publishing

```csharp
// Purpose: IED-side enable or disable sampled-value publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_enable(IntPtr model, int index, int enabled);
iec_sv_enable(model.Handle, index, enabled);
```

#### `iec_sv_enabled`

Purpose: Whether the SvCB at index is publishing

```csharp
// Purpose: Whether the SvCB at index is publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_enabled(IntPtr model, int index);
Native.iec_sv_enabled(model.Handle, i);
```

#### `iec_sv_smp_cnt`

Purpose: Current smpCnt of the SvCB at index

```csharp
// Purpose: Current smpCnt of the SvCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_smp_cnt(IntPtr model, int index);
Native.iec_sv_smp_cnt(model.Handle, i);
```

#### `iec_sv_smp_rate`

Purpose: SmpRate of the SvCB at index

```csharp
// Purpose: SmpRate of the SvCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_smp_rate(IntPtr model, int index);
Native.iec_sv_smp_rate(model.Handle, i);
```

#### `iec_sv_smp_mod`

Purpose: SmpMod of the SvCB at index (Ed1 returns 0)

```csharp
// Purpose: SmpMod of the SvCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_smp_mod(IntPtr model, int index);
Native.iec_sv_smp_mod(model.Handle, i);
```

#### `iec_sv_noasdu`

Purpose: noASDU of the SvCB at index

```csharp
// Purpose: noASDU of the SvCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_noasdu(IntPtr model, int index);
Native.iec_sv_noasdu(model.Handle, i);
```

#### `iec_sv_info`

Purpose: IED-side read of current attributes of the SvCB at index

```csharp
// Purpose: IED-side read of current attributes of the SvCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_info(IntPtr model, int index, IntPtr info);
Native.iec_sv_info(model.Handle, i, info);
```

#### `iec_sv_set_smp_rate`

Purpose: IED-side write of sample rate; fails while publishing

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_smp_rate(IntPtr model, int index, uint rate);
Native.iec_sv_set_smp_rate(model.Handle, i, rate);
```

#### `iec_sv_set_id`

Purpose: IED-side write of svID; fails while publishing

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sv_set_id(IntPtr model, int index, string svid);
Native.iec_sv_set_id(model.Handle, i, svid);
```

#### `iec_sv_set_smp_mod`

Purpose: IED-side write of sample mode; fails on Ed1 or while publishing

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_smp_mod(IntPtr model, int index, uint mod);
Native.iec_sv_set_smp_mod(model.Handle, i, mod);
```

#### `iec_sv_set_smp_synch`

Purpose: IED-side write of sample sync identifier; fails while publishing

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_smp_synch(IntPtr model, int index, uint synch);
Native.iec_sv_set_smp_synch(model.Handle, i, synch);
```

#### `iec_sv_set_datset`

Purpose: IED-side change of the sampled-value data set; fails while publishing

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sv_set_datset(IntPtr model, int index, string datset);
Native.iec_sv_set_datset(model.Handle, i, datset);
```

#### `iec_sv_reserve`

Purpose: IED-side reserve of unicast sampled values; fails for MSVCB

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_reserve(IntPtr model, int index, int on, uint client_id);
Native.iec_sv_reserve(model.Handle, i, on, client_id);
```

#### `iec_sv_reserved`

Purpose: Read unicast sampled-value reservation

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_reserved(IntPtr model, int index, out int on);
Native.iec_sv_reserved(model.Handle, i, out on);
```

#### `iec_sv_decode`

Purpose: Decode a sampled-value Ethernet frame: sample id, sample count, sample content

```csharp
// Purpose: Decode a sampled-value Ethernet frame: sample id, sample count, sample content
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sv_decode(byte[] frame, UIntPtr len, string svid, UIntPtr svid_cap, out ushort smp_cnt, byte[] sample, out UIntPtr sample_len);
iec_sv_decode(frame, len, svid, svid_cap, smp_cnt, sample, sample_len);
```

#### `iec_sv_apply`

Purpose: Write sampled values into the matching SvCB data set by svID/APPID/confRev

```csharp
// Purpose: Write sampled values into the matching SvCB data set by svID/APPID/confRev
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_apply(IntPtr model, byte[] frame, UIntPtr len);
iec_sv_apply(model.Handle, frame, len);
```

#### `iec_sv_live`

Purpose: Subscriber side: whether the latest frame of this SvCB has not timed out (default 1 second)

```csharp
// Purpose: Subscriber side: whether the latest frame of this SvCB has not timed out (default 1 second)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_live(IntPtr model, int index);
iec_sv_live(model.Handle, index);
```

#### `iec_sv_phyaddr`

Purpose: Read SvCB.DstAddress (PHYCOMADDR)

```csharp
// Purpose: Read SvCB.DstAddress (PHYCOMADDR)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_phyaddr(IntPtr model, int index, byte[] mac, out byte prio, out ushort vlan, out ushort appid);
iec_sv_phyaddr(model.Handle, index, mac, out prio, out vlan, out appid);
```

#### `iec_sv_set_phyaddr`

Purpose: Write SvCB.DstAddress; fails while publishing

```csharp
// Purpose: Write SvCB.DstAddress; fails while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_phyaddr(IntPtr model, int index, byte[] mac, byte prio, ushort vlan, ushort appid);
iec_sv_set_phyaddr(model.Handle, index, mac, prio, vlan, appid);
```

### Ethernet framing

#### `iec_eth_apdu`

Purpose: Take the APDU from an Ethernet frame

```csharp
// Purpose: Take the APDU from an Ethernet frame
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_eth_apdu(byte[] frame, UIntPtr cap, IntPtr dst[6], IntPtr src[6], int vlan, IntPtr prio, ushort vlan_id, ushort etype, ushort appid, byte[] apdu, UIntPtr apdu_len, int sim);
iec_eth_apdu(frame, (UIntPtr)buf.Length, dst[6], src[6], vlan, prio, vlan_id, etype, appid, apdu, apdu_len, sim);
```

#### `iec_eth_find`

Purpose: Open an Ethernet port by NIC name or index

```csharp
// Purpose: Open an Ethernet port by NIC name or index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_find(byte[] frame, UIntPtr len, ushort etype, out UIntPtr off);
iec_eth_find(frame, len, etype, off);
```

#### `iec_eth_apdu_body`

Purpose: Take the APDU body from an Ethernet frame (strip the 9-2 header)

```csharp
// Purpose: Take the APDU body from an Ethernet frame (strip the 9-2 header)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_apdu_body(byte[] frame, UIntPtr len, ushort etype, byte[] apdu, out UIntPtr apdu_n);
iec_eth_apdu_body(frame, len, etype, apdu, apdu_n);
```

#### `iec_eth_92hdr`

Purpose: Build a 9-2 Ethernet header

```csharp
// Purpose: Build a 9-2 Ethernet header
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_92hdr(byte[] frame, UIntPtr len, ushort etype, out ushort appid, out int sim);
iec_eth_92hdr(frame, len, etype, appid, sim);
```

#### `iec_eth_vlans`

Purpose: List local VLAN ports

```csharp
// Purpose: List local VLAN ports
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_vlans(byte[] frame, UIntPtr len, out ushort outer, out ushort inner, out byte prio);
iec_eth_vlans(frame, len, outer, inner, prio);
```

#### `iec_eth_tci`

Purpose: Build or parse VLAN TCI

```csharp
// Purpose: Build or parse VLAN TCI
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_tci(byte[] frame, UIntPtr len, out ushort outer, out ushort inner);
iec_eth_tci(frame, len, outer, inner);
```

#### `iec_eth_macs`

Purpose: List local Ethernet-port MACs

```csharp
// Purpose: List local Ethernet-port MACs
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_eth_macs(byte[] frame, UIntPtr len, byte[] dst, byte[] src);
iec_eth_macs(frame, len, dst, src);
```

#### `iec_parse_mac`

Purpose: Parse MAC text into 6 bytes

```csharp
// Purpose: Parse MAC text into 6 bytes
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_parse_mac(string s, IntPtr mac[6]);
iec_parse_mac(s, mac[6]);
```

#### `iec_parse_appid`

Purpose: Parse APPID text into a 16-bit integer

```csharp
// Purpose: Parse APPID text into a 16-bit integer
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_parse_appid(string s, out ushort appid);
iec_parse_appid(s, appid);
```

### In-process logs and files

#### `iec_lcb_count`

Purpose: Number of log control blocks in the model

```csharp
// Purpose: Number of log control blocks in the model
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_count(IntPtr model);
iec_lcb_count(model.Handle);
```

#### `iec_lcb_id`

Purpose: LogRef of the LCB at index (SCL logName)

```csharp
// Purpose: LogRef of the LCB at index (SCL logName)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_lcb_id(IntPtr model, int index);
Native.Text(Native.iec_lcb_id(model.Handle, i));
```

#### `iec_lcb_item`

Purpose: MMS name LN$LG$name of the LCB at index

```csharp
// Purpose: MMS name LN$LG$name of the LCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_lcb_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);
iec_lcb_item(model.Handle, i, item, (UIntPtr)item.Capacity);
```

#### `iec_lcb_datset`

Purpose: DatSet of the LCB at index (SCL datSet name)

```csharp
// Purpose: DatSet of the LCB at index (SCL datSet name)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_lcb_datset(IntPtr model, int index);
Native.Text(Native.iec_lcb_datset(model.Handle, i));
```

#### `iec_lcb_enabled`

Purpose: Whether the LCB at index is logging

```csharp
// Purpose: Whether the LCB at index is logging
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_enabled(IntPtr model, int index);
Native.iec_lcb_enabled(model.Handle, i);
```

#### `iec_lcb_enable`

Purpose: IED-side enable or disable logging

```csharp
// Purpose: IED-side enable or disable logging
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_enable(IntPtr model, int index, int enabled);
Native.iec_lcb_enable(model.Handle, i, enabled);
```

#### `iec_lcb_info`

Purpose: IED-side read of current attributes of the LCB at index

```csharp
// Purpose: IED-side read of current attributes of the LCB at index
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_info(IntPtr model, int index, IntPtr info);
Native.iec_lcb_info(model.Handle, i, info);
```

#### `iec_lcb_set_trgops`

Purpose: IED-side write of log trigger options; fails while logging

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_set_trgops(IntPtr model, int index, uint bits);
Native.iec_lcb_set_trgops(model.Handle, i, bits);
```

#### `iec_lcb_set_intgpd`

Purpose: IED-side write of log integrity period; fails while logging

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_set_intgpd(IntPtr model, int index, uint ms);
Native.iec_lcb_set_intgpd(model.Handle, i, ms);
```

#### `iec_lcb_set_buftm`

Purpose: IED-side write of log buffer time; fails while logging. When greater than 0, entries are written only when the timer expires.

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_set_buftm(IntPtr model, int index, uint ms);
Native.iec_lcb_set_buftm(model.Handle, i, ms);
```

#### `iec_lcb_set_datset`

Purpose: IED-side change of the log data set; fails while logging

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_lcb_set_datset(IntPtr model, int index, string datset);
Native.iec_lcb_set_datset(model.Handle, i, datset);
```

#### `iec_lcb_set_logref`

Purpose: IED-side write of the log reference; fails while logging

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_lcb_set_logref(IntPtr model, int index, string logref);
Native.iec_lcb_set_logref(model.Handle, i, logref);
```

#### `iec_lcb_set_optflds`

Purpose: IED-side write of log optional fields; fails while logging

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_lcb_set_optflds(IntPtr model, int index, uint bits);
Native.iec_lcb_set_optflds(model.Handle, i, bits);
```

#### `iec_log_write`

Purpose: Append one text entry to the named in-process log. Time is Unix seconds.

```csharp
// Purpose: Append one text entry to the named in-process log. Time is Unix seconds.
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_log_write(IntPtr model, string name, string text);
iec_log_write(model.Handle, name, text);
```

#### `iec_log_count`

Purpose: Read the current entry count of the named in-process log

```csharp
// Purpose: Read the current entry count of the named in-process log
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_log_count(IntPtr model, string name);
iec_log_count(model.Handle, name);
```

#### `iec_log_status`

Purpose: IED-side Journal status

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_log_status(IntPtr model, string name, out uint entries);
model.LogStatus(name, out entries);
```

#### `iec_file_add`

Purpose: Add an in-process file copy to the model

```csharp
// Purpose: Add an in-process file copy to the model
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_file_add(IntPtr model, string name, byte[] data, UIntPtr len);
iec_file_add(model.Handle, name, data, len);
```

#### `iec_file_get`

Purpose: Take in-process file content and length by file name

```csharp
// Purpose: Take in-process file content and length by file name
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_file_get(IntPtr model, string name, byte[] data, out UIntPtr len);
iec_file_get(model.Handle, name, data, len);
```

#### `iec_file_delete`

Purpose: Delete an in-process file from the model

```csharp
// Purpose: Delete an in-process file from the model
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_file_delete(IntPtr model, string name);
iec_file_delete(model.Handle, name);
```

#### `iec_file_rename`

Purpose: Rename an in-process file (from old name, to new name)

```csharp
// Purpose: Rename an in-process file (from old name, to new name)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_file_rename(IntPtr model, string from, string to);
iec_file_rename(model.Handle, from, to);
```

#### `iec_log_read`

Purpose: IED-side read of all log annotations

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_log_read(IntPtr model, string name, StringBuilder buf, UIntPtr cap);
Native.iec_log_read(model.Handle, name, buf, cap);
```

#### `iec_log_clear`

Purpose: IED-side initializeJournal

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_log_clear(IntPtr model, string name);
Native.iec_log_clear(model.Handle, name);
```

#### `iec_file_dir`

Purpose: In-process file directory

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_file_dir(IntPtr model, StringBuilder buf, UIntPtr cap);
Native.iec_file_dir(model.Handle, buf, cap);
```

### Runtime tick

#### `iec_runtime_tick`

Purpose: Advance control timeouts, report periods, and GOOSE retransmission

```csharp
// Purpose: Advance control timeouts, report periods, and GOOSE retransmission
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_runtime_tick(IntPtr model, uint now_ms);
iec_runtime_tick(model.Handle, now_ms);
```

### MMS server

#### `iec_server_create`

Purpose: Create an MMS server from the model; returns NULL on failure

```csharp
// Purpose: Create an MMS server from the model; returns NULL on failure
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_server_create(IntPtr model);
// Already wrapped: 
Native.iec_server_create(model.Handle);
```

#### `iec_server_destroy`

Purpose: Stop listening and free the server

```csharp
// Purpose: Stop listening and free the server
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_server_destroy(IntPtr server);
// Already wrapped: 
Native.iec_server_destroy(s);
```

#### `iec_server_listen`

Purpose: Bind IP/port and start listening; port 0 lets the OS assign

```csharp
// Purpose: Bind IP/port and start listening; port 0 lets the OS assign
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_listen(IntPtr server, string bind_ip, ushort port);
// Already wrapped: 
Native.iec_server_listen(s, ip, port);
```

#### `iec_server_port`

Purpose: Read the actual listen port

```csharp
// Purpose: Read the actual listen port
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern ushort iec_server_port(IntPtr server);
// Already wrapped: 
Native.iec_server_port(s);
```

#### `iec_server_conn_count`

Purpose: Number of accepted MMS connections (including those not yet associated)

```csharp
// Purpose: Number of accepted MMS connections (including those not yet associated)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_conn_count(IntPtr server);
iec_server_conn_count(s);
```

#### `iec_server_set_max_conn`

Purpose: Set the maximum simultaneous MMS connections, clamped to 1-IEC_MMS_ASSOC_MAX

```csharp
// Purpose: Set the maximum simultaneous MMS connections, clamped to 1-IEC_MMS_ASSOC_MAX
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_set_max_conn(IntPtr server, int n);
iec_server_set_max_conn(s, n);
```

#### `iec_server_set_assoc_hook`

Purpose: Install association establish/teardown notification; empty fn cancels

```csharp
// Purpose: Install association establish/teardown notification; empty fn cancels
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_server_set_assoc_hook(IntPtr server, IntPtr fn, IntPtr user);
iec_server_set_assoc_hook(s, fn, NULL);
```

#### `iec_server_set_keepalive`

Purpose: Set server TCP keepalive; idle_s 0 turns it off

```csharp
// Purpose: Server performs the encrypted handshake before PDU transfer
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_set_keepalive(IntPtr server, int idle_s, int interval_s, int cnt);
iec_server_set_keepalive(s, idle_s, interval_s, cnt);
```

#### `iec_server_set_tls`

Purpose: Server performs the encrypted handshake before PDU transfer. A too-long path fails without truncating

```csharp
// Purpose: Server performs the encrypted handshake before PDU transfer
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_set_tls(IntPtr server, string cert_file, string key_file);
iec_server_set_tls(s, cert_file, key_file);
```

#### `iec_server_set_tls_ca`

Purpose: Mutual TLS: require a client certificate during the handshake

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_set_tls_ca(IntPtr server, string ca_file);
iec_server_set_tls_ca(s, ca_file);
```

#### `iec_server_set_password`

Purpose: Set the server ACSE password; empty string means no authentication. At most 255; too long fails without truncating

```csharp
// Purpose: Set the server ACSE password; empty string means no authentication
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_set_password(IntPtr server, string password);
iec_server_set_password(s, password);
```

#### `iec_server_set_acse_cert`

Purpose: IEC 62351-4: server ACSE certificate

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_set_acse_cert(IntPtr server, string cert_file, string key_file, string ca_file);
iec_server_set_acse_cert(s, cert_file, key_file, ca_file);
```

#### `iec_server_set_osi`

Purpose: Set TSEL/SSEL/PSEL/AP-title used by server COTP CC/AARE

```csharp
// Purpose: Set TSEL/SSEL/PSEL/AP-title used by server COTP CC/AARE
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_server_set_osi(IntPtr server, string tsel, string ssel, string psel, string ap_title, int ae_qual);
iec_server_set_osi(s, tsel, ssel, psel, ap_title, ae_qual);
```

#### `iec_tls_supported`

Purpose: Whether this build can do an MMS TLS client handshake

```csharp
// Purpose: Whether this build can do an MMS TLS client handshake
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_tls_supported();
iec_tls_supported();
```

#### `iec_server_poll`

Purpose: Handle one socket event on the calling thread; timeout_ms 0 scans once. If report encode fails, drop the oldest buffered report of that instance.

```csharp
// Purpose: Handle one socket event on the calling thread; timeout_ms 0 scans once
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_poll(IntPtr server, int timeout_ms);
// Already wrapped: 
Native.iec_server_poll(s, timeoutMs);
```

#### `iec_server_set_nonblock`

Purpose: Server sockets receive without blocking; default off. TLS connections still block.

```csharp
// Purpose: Server sockets receive without blocking; default off
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_set_nonblock(IntPtr server, int on);
Native.iec_server_set_nonblock(s, 1);
```

#### `iec_server_nonblock`

Purpose: Whether the server receives without blocking. A NULL handle returns 0.

```csharp
// Purpose: Whether the server receives without blocking
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_nonblock(IntPtr server);
Native.iec_server_nonblock(s);
```

#### `iec_server_request_stop`

Purpose: Request that the poll loop stop

```csharp
// Purpose: Request that the poll loop stop
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_server_request_stop(IntPtr server);
// Already wrapped: 
Native.iec_server_request_stop(s);
```

#### `iec_server_running`

Purpose: Whether the server is still running

```csharp
// Purpose: Whether the server is still running
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_server_running(IntPtr server);
// Already wrapped: 
Native.iec_server_running(s);
```

### MMS client: connection and session

#### `iec_client_set_keepalive`

Purpose: Set client TCP keepalive, same parameters as the server

```csharp
// Purpose: Write the authentication password into the association request
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_set_keepalive(IntPtr client, int idle_s, int interval_s, int cnt);
iec_client_set_keepalive(c, idle_s, interval_s, cnt);
```

#### `iec_client_set_password`

Purpose: Write the authentication password into the association request. At most 255; too long fails without truncating

```csharp
// Purpose: Write the authentication password into the association request
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_password(IntPtr client, string password);
iec_client_set_password(c, password);
```

#### `iec_client_set_acse_cert`

Purpose: IEC 62351-4: client ACSE certificate

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_acse_cert(IntPtr client, string cert_file, string key_file, string ca_file);
iec_client_set_acse_cert(c, cert_file, key_file, ca_file);
```

#### `iec_client_set_osi`

Purpose: Set transport/session/presentation selectors and the object title

```csharp
// Purpose: Set transport/session/presentation selectors and the object title
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_osi(IntPtr client, string tsel, string ssel, string psel, string ap_title, int ae_qual);
iec_client_set_osi(c, tsel, ssel, psel, ap_title, ae_qual);
```

#### `iec_client_create`

Purpose: Create an MMS client; returns NULL on failure

```csharp
// Purpose: Create an MMS client; returns NULL on failure
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_client_create();
// Already wrapped: 
Native.iec_client_create();
```

#### `iec_client_destroy`

Purpose: Close the connection and free the client

```csharp
// Purpose: Close the connection and free the client
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_client_destroy(IntPtr client);
// Already wrapped: 
Native.iec_client_destroy(c);
```

#### `iec_client_connect`

Purpose: Complete TCP, COTP, and MMS association

```csharp
// Purpose: Perform the encrypted handshake, then complete association
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_connect(IntPtr client, string host, ushort port, int timeout_ms);
// Already wrapped: 
Native.iec_client_connect(c, host, port, timeoutMs);
```

#### `iec_client_connect_tls`

Purpose: Perform the encrypted handshake, then complete association

```csharp
// Purpose: Perform the encrypted handshake, then complete association
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_connect_tls(IntPtr client, string host, ushort port, int timeout_ms, string ca_file);
iec_client_connect_tls(c, "127.0.0.1", port, timeout_ms, ca_file);
```

#### `iec_client_set_tls`

Purpose: Set the client certificate sent later by connect_tls

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_tls(IntPtr client, string cert_file, string key_file);
iec_client_set_tls(c, cert_file, key_file);
```

#### `iec_client_max_pdu`

Purpose: MMS PDU limit negotiated at association

```csharp
// Purpose: MMS PDU limit negotiated at association
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_client_max_pdu(IntPtr client);
iec_client_max_pdu(c);
```

#### `iec_client_outstanding`

Purpose: Outstanding confirmed-request limit negotiated at association

```csharp
// Purpose: Outstanding confirmed-request limit negotiated at association
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_client_outstanding(IntPtr client);
iec_client_outstanding(c);
```

#### `iec_client_read_report`

Purpose: Read one information report sent unsolicited by the server

```csharp
// Purpose: Read one information report sent unsolicited by the server
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_read_report(IntPtr client, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_read_report(c, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_client_close`

Purpose: Close the connection without freeing the client object

```csharp
// Purpose: Cancel the last unfinished confirmed request; the connection remains usable
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern void iec_client_close(IntPtr client);
// Already wrapped: 
Native.iec_client_close(c);
```

#### `iec_client_cancel`

Purpose: Cancel the last unfinished confirmed request; the connection remains usable

```csharp
// Purpose: Cancel the last unfinished confirmed request; the connection remains usable
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_cancel(IntPtr client);
iec_client_cancel(c);
```

#### `iec_client_last_invoke`

Purpose: invokeID of the last confirmed request sent; 0 if none has been sent

```csharp
// Purpose: invokeID of the last confirmed request sent; 0 if none has been sent
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern uint iec_client_last_invoke(IntPtr client);
iec_client_last_invoke(c);
```

#### `iec_client_post_read`

Purpose: Send a read request without receiving the response; occupies one outstanding slot

```csharp
// Purpose: Send a read request without receiving the response; occupies one outstanding slot
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_post_read(IntPtr client, string domain, string item);
iec_client_post_read(c, domain, item);
```

#### `iec_client_post_write`

Purpose: Send a write request without receiving the response; occupies one outstanding slot

```csharp
// Purpose: Send a write request without receiving the response; occupies one outstanding slot
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_post_write(IntPtr client, string domain, string item, IntPtr val, UIntPtr n);
iec_client_post_write(c, domain, item, val, n);
```

#### `iec_client_wait_mms`

Purpose: Receive one MMS PDU (used with post_read / post_write)

```csharp
// Purpose: Receive one MMS PDU (used with post_read / post_write)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_wait_mms(IntPtr client, byte[] resp, UIntPtr cap, out UIntPtr out_len);
iec_client_wait_mms(c, resp, cap, out_len);
```

#### `iec_client_set_nonblock`

Purpose: Client sockets receive without blocking; default off

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_set_nonblock(IntPtr client, int on);
Native.iec_client_set_nonblock(c, 1);
```

#### `iec_client_nonblock`

Purpose: Whether the client receives without blocking

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_nonblock(IntPtr client);
Native.iec_client_nonblock(c);
```

#### `iec_client_poll`

Purpose: Scan the socket once in non-blocking mode

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_poll(IntPtr client, int timeout_ms);
Native.iec_client_poll(c, 20);
```

#### `iec_client_cancel_invoke`

Purpose: Cancel the outstanding confirmed request of the named invoke

```csharp
// Purpose: Cancel the outstanding confirmed request of the named invoke
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_cancel_invoke(IntPtr client, uint invoke);
iec_client_cancel_invoke(c, invoke);
```

#### `iec_trk_last`

Purpose: Read the last service tracking record; service is IEC_TRK_NONE if none was recorded

```csharp
// Purpose: Force-abort the association; after success, no more requests are sent
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_trk_last(IntPtr model, out IecTrk trk);
iec_trk_last(model.Handle, out trk);
```

#### `iec_client_abort`

Purpose: Force-abort the association; after success, no more requests are sent

```csharp
// Purpose: Force-abort the association; after success, no more requests are sent
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_abort(IntPtr client);
iec_client_abort(c);
```

#### `iec_client_release`

Purpose: Release the association normally; after success, no more requests are sent

```csharp
// Purpose: Release the association normally; after success, no more requests are sent
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_release(IntPtr client);
iec_client_release(c);
```

#### `iec_client_last_error`

Purpose: Last client error text; empty string if there is no error

```csharp
// Purpose: Last client error text; empty string if there is no error
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr iec_client_last_error(IntPtr client);
iec_client_last_error(c);
```

### MMS client: data sets

#### `iec_client_dataset_names`

Purpose: List data-set names under this domain

```csharp
// Purpose: List data-set names under this domain
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_dataset_names(IntPtr client, string domain, string buf, UIntPtr cap);
iec_client_dataset_names(c, "DEMOLD0", buf, (UIntPtr)buf.Length);
```

#### `iec_client_read_dataset`

Purpose: Read current values of all data-set members

```csharp
// Purpose: Read current values of all data-set members
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_dataset(IntPtr client, string domain, string item, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_read_dataset(c, "DEMOLD0", item, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_client_dataset_dir`

Purpose: List data-set member names

```csharp
// Purpose: List data-set member names
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_dataset_dir(IntPtr client, string domain, string item, string buf, UIntPtr cap);
iec_client_dataset_dir(c, "DEMOLD0", item, buf, (UIntPtr)buf.Length);
```

#### `iec_client_create_dataset`

Purpose: Create a data set

```csharp
// Purpose: Write current values of all data-set members
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_create_dataset(IntPtr client, string domain, string item, IntPtr items, int nmem);
iec_client_create_dataset(c, "DEMOLD0", item, items, nmem);
```

#### `iec_client_write_dataset`

Purpose: Write current values of all data-set members

```csharp
// Purpose: Write current values of all data-set members
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_dataset(IntPtr client, string domain, string item, byte[] values, UIntPtr len);
iec_client_write_dataset(c, "DEMOLD0", item, values, len);
```

#### `iec_client_delete_dataset`

Purpose: Delete a data set

```csharp
// Purpose: Delete a data set
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_delete_dataset(IntPtr client, string domain, string item);
iec_client_delete_dataset(c, "DEMOLD0", item);
```

### MMS client: files

#### `iec_client_file_open`

Purpose: Open a remote file and write out the handle and length

```csharp
// Purpose: Open a remote file and write out the handle and length
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_open(IntPtr client, string name, out int frsm, out int size);
iec_client_file_open(c, name, frsm, size);
```

#### `iec_client_file_read`

Purpose: Read one chunk of remote file content by handle

```csharp
// Purpose: Read one chunk of remote file content by handle
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_file_read(IntPtr client, int frsm, byte[] dst, UIntPtr cap, out UIntPtr out_len, out int more);
iec_client_file_read(c, frsm, buf, (UIntPtr)buf.Length, out nout, more);
```

#### `iec_client_file_close`

Purpose: Close a remote file handle

```csharp
// Purpose: Close a remote file handle
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_file_close(IntPtr client, int frsm);
iec_client_file_close(c, frsm);
```

#### `iec_client_file_delete`

Purpose: Delete a remote file

```csharp
// Purpose: Delete a remote file
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_delete(IntPtr client, string name);
iec_client_file_delete(c, name);
```

#### `iec_client_file_rename`

Purpose: Rename a remote file

```csharp
// Purpose: Rename a remote file
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_rename(IntPtr client, string from, string to);
iec_client_file_rename(c, from, to);
```

#### `iec_client_file_dir`

Purpose: List remote file names

```csharp
// Purpose: List remote file names
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_dir(IntPtr client, string buf, UIntPtr cap);
iec_client_file_dir(c, buf, (UIntPtr)buf.Length);
```

#### `iec_client_file_attr`

Purpose: Read remote file length and last-modified time

```csharp
// Purpose: Read remote file length and last-modified time
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_attr(IntPtr client, string name, out int size, out int mtime);
iec_client_file_attr(c, name, size, mtime);
```

#### `iec_client_file_obtain`

Purpose: Pull the source file to the server destination name (peer fetch or in-process copy)

```csharp
// Purpose: Pull the source file to the server destination name (peer fetch or in-process copy)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_obtain(IntPtr client, string source, string dest);
iec_client_file_obtain(c, source, dest);
```

#### `iec_client_file_add`

Purpose: Prepare a file on the client side for the peer to pull

```csharp
// Purpose: Prepare a file on the client side for the peer to pull
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_add(IntPtr client, string name, byte[] data, UIntPtr len);
iec_client_file_add(c, name, data, len);
```

#### `iec_client_set_file_chunk`

Purpose: Set the FileRead chunk size used when this client serves files

```csharp
// C: int iec_client_set_file_chunk(IecClient *client, size_t n);
Native.iec_client_set_file_chunk(c, n);
```

#### `iec_client_file_chunk`

Purpose: Read the FileRead chunk size used when this client serves files

```csharp
// C: size_t iec_client_file_chunk(const IecClient *client);
Native.iec_client_file_chunk(c);
```

#### `iec_client_file_get`

Purpose: GetFile: FileOpen/FileRead/FileClose in sequence and write the content to dst

```csharp
// Purpose: GetFile: FileOpen/FileRead/FileClose in sequence and write the content to dst
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_file_get(IntPtr client, string name, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_file_get(c, name, buf, (UIntPtr)buf.Length, out nout);
```

### MMS client: control blocks and setting groups

#### `iec_client_get_rcb`

Purpose: Read current attributes of a buffered or unbuffered report control block. Any item failure fails the whole call.

```csharp
// Purpose: Read current attributes of a buffered or unbuffered report control block. Any item failure fails the whole call.
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_get_rcb(IntPtr client, string domain, string item, out IecRcbInfo info);
iec_client_get_rcb(c, "DEMOLD0", item, &rcb);
```

#### `iec_client_get_gocb`

Purpose: Read current attributes of a GOOSE control block

```csharp
// Purpose: Read current attributes of a GOOSE control block
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_get_gocb(IntPtr client, string domain, string item, out IecGoCbInfo info);
iec_client_get_gocb(c, "DEMOLD0", item, &gocb);
```

#### `iec_client_get_svcb`

Purpose: Read current attributes of a multicast or unicast sampled-value control block

```csharp
// Purpose: Read current attributes of a multicast or unicast sampled-value control block
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_get_svcb(IntPtr client, string domain, string item, out IecSvCbInfo info);
iec_client_get_svcb(c, "DEMOLD0", item, &svcb);
```

#### `iec_client_get_sgcb`

Purpose: Read current attributes of a setting-group control block

```csharp
// Purpose: Read current attributes of a setting-group control block
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_get_sgcb(IntPtr client, string domain, string item, out IecSgCbInfo info);
iec_client_get_sgcb(c, "DEMOLD0", item, &sgcb);
```

#### `iec_client_sg_select_active`

Purpose: Switch the setting group currently in effect; group numbers start at 1

```csharp
// Purpose: Switch the setting group currently in effect; group numbers start at 1
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_sg_select_active(IntPtr client, string domain, string item, uint sg);
iec_client_sg_select_active(c, "DEMOLD0", item, sg);
```

#### `iec_client_sg_select_edit`

Purpose: Select the setting group to edit; group numbers start at 1

```csharp
// Purpose: Select the setting group to edit; group numbers start at 1
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_sg_select_edit(IntPtr client, string domain, string item, uint sg);
iec_client_sg_select_edit(c, "DEMOLD0", item, sg);
```

#### `iec_client_sg_confirm`

Purpose: Confirm the edit group; new settings are read only after switching to the active group

```csharp
// Purpose: Confirm the edit group; new settings are read only after switching to the active group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_sg_confirm(IntPtr client, string domain, string item);
iec_client_sg_confirm(c, "DEMOLD0", item);
```

#### `iec_client_get_lcb`

Purpose: Read current attributes of a log control block

```csharp
// Purpose: Read current attributes of a log control block
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_get_lcb(IntPtr client, string domain, string item, out IecLcbInfo info);
iec_client_get_lcb(c, "DEMOLD0", item, &lcb);
```

#### `iec_client_cb_enable`

Purpose: Enable or disable a control block: report sending, GOOSE publishing, sampled-value publishing, logging

```csharp
// Purpose: Enable or disable a control block: report sending, GOOSE publishing, sampled-value publishing, logging
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_cb_enable(IntPtr client, string domain, string item, int enabled);
iec_client_cb_enable(c, "DEMOLD0", "LLN0$GO$gcb", 1);
```

#### `iec_client_cb_enabled`

Purpose: Read whether the control block is currently enabled (0 off, 1 on)

```csharp
// Purpose: Read whether the control block is currently enabled (0 off, 1 on)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_cb_enabled(IntPtr client, string domain, string item, out int enabled);
```

#### `iec_client_report_gi`

Purpose: Send GI to this report and immediately send the current data set

```csharp
// Purpose: Send GI to this report and immediately send the current data set
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_gi(IntPtr client, string domain, string item);
iec_client_report_gi(c, "DEMOLD0", item);
```

#### `iec_client_report_purge` / `iec_client_read_phyaddr` / `iec_client_write_phyaddr`

Purpose: `iec_client_report_purge` — Clear buffered entries of a buffered report; unbuffered reports do not have this
Purpose: `iec_client_read_phyaddr` — Read GOOSE/sampled-value destination address (MAC, priority, VLAN, application id)
Purpose: `iec_client_write_phyaddr` — Write GOOSE/sampled-value destination address; PRIORITY 0-7, VLAN-ID 0-4095; cannot change while publishing

```csharp
// Purpose: Clear buffered entries of a buffered report; unbuffered reports do not have this
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_purge(IntPtr client, string domain, string item);
// Purpose: Read GOOSE/sampled-value destination address (MAC, priority, VLAN, application id)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_phyaddr(IntPtr client, string domain, string item, byte[] mac, out byte prio, out ushort vlan, out ushort appid);
// Purpose: Write GOOSE/sampled-value destination address; PRIORITY 0-7, VLAN-ID 0-4095; cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_phyaddr(IntPtr client, string domain, string item, byte[] mac, byte prio, ushort vlan, ushort appid);
iec_client_report_purge(c, "DEMOLD0", "LLN0$BR$brcb01");
```

#### `iec_client_report_sync`

Purpose: Align the buffer by entry id: drop buffered reports whose number is not greater than id; unbuffered reports do not have this

```csharp
// Purpose: Align the buffer by entry id: drop buffered reports whose number is not greater than id; unbuffered reports do not have this
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_sync(IntPtr client, string domain, string item, byte[] id);
iec_client_report_sync(c, "DEMOLD0", "LLN0$BR$brcb01", id);
```

#### `iec_client_report_optflds`

Purpose: Set report optional fields (sequence number, timestamp, data-set name, and similar, 10 bits); cannot change while the report is enabled

```csharp
// Purpose: Set report optional fields (sequence number, timestamp, data-set name, and similar, 10 bits); cannot change while the report is enabled
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_optflds(IntPtr client, string domain, string item, uint bits);
iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01", bits);
```

#### `iec_client_report_trgops`

Purpose: Set report trigger options (data change, quality change, GI, and similar, 6 bits); cannot change while the report is enabled

```csharp
// Purpose: Set report trigger options (data change, quality change, GI, and similar, 6 bits); cannot change while the report is enabled
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_trgops(IntPtr client, string domain, string item, uint bits);
iec_client_report_trgops(c, "DEMOLD0", "LLN0$BR$brcb01", bits);
```

#### `iec_client_report_buftm` / `iec_client_report_intgpd`

Purpose: `iec_client_report_buftm` — Set report buffer time (milliseconds; send when it expires); cannot change while the report is enabled
Purpose: `iec_client_report_intgpd` — Set report integrity period (milliseconds; send all data when it expires; 0 means do not send on a period); cannot change while the report is enabled

```csharp
// Purpose: Set report buffer time (milliseconds; send when it expires); cannot change while the report is enabled
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_buftm(IntPtr client, string domain, string item, uint ms);
// Purpose: Set report integrity period (milliseconds; send all data when it expires; 0 means do not send on a period); cannot change while the report is enabled
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_intgpd(IntPtr client, string domain, string item, uint ms);
iec_client_report_buftm(c, "DEMOLD0", "LLN0$BR$brcb01", 60000);
```

#### `iec_client_report_rptid` / `iec_client_report_datset`

Purpose: `iec_client_report_rptid` — Set the report identifier string; cannot change while the report is enabled
Purpose: `iec_client_report_datset` — Set the data set associated with the report; cannot change while the report is enabled

```csharp
// Purpose: Set the report identifier string; cannot change while the report is enabled
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_rptid(IntPtr client, string domain, string item, string rptid);
// Purpose: Set the data set associated with the report; cannot change while the report is enabled
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_report_datset(IntPtr client, string domain, string item, string datset);
iec_client_report_rptid(c, "DEMOLD0", "LLN0$BR$brcb01", "BR1");
```

#### `iec_client_gocb_mintime` / `iec_client_gocb_maxtime`

Purpose: `iec_client_gocb_mintime` — Set the minimum GOOSE retransmission interval after an event (milliseconds); cannot change while publishing
Purpose: `iec_client_gocb_maxtime` — Set the GOOSE heartbeat retransmission interval after settling (milliseconds); cannot change while publishing

```csharp
// Purpose: Set the minimum GOOSE retransmission interval after an event (milliseconds); cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_gocb_mintime(IntPtr client, string domain, string item, uint ms);
// Purpose: Set the GOOSE heartbeat retransmission interval after settling (milliseconds); cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_gocb_maxtime(IntPtr client, string domain, string item, uint ms);
iec_client_gocb_mintime(c, "DEMOLD0", "LLN0$GO$gcb", 10);
```

#### `iec_client_gocb_goid` / `iec_client_gocb_datset`

Purpose: `iec_client_gocb_goid` — Set the GOOSE application identifier; cannot change while publishing
Purpose: `iec_client_gocb_datset` — Set the data set associated with GOOSE; cannot change while publishing

```csharp
// Purpose: Set the GOOSE application identifier; cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_gocb_goid(IntPtr client, string domain, string item, string goid);
// Purpose: Set the data set associated with GOOSE; cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_gocb_datset(IntPtr client, string domain, string item, string datset);
iec_client_gocb_goid(c, "DEMOLD0", "LLN0$GO$gcb", "g1");
```

#### `iec_client_gocb_fixed`

Purpose: Set whether integers in GOOSE PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing

```csharp
// Purpose: Set whether integers in GOOSE PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_gocb_fixed(IntPtr client, string domain, string item, int enable);
iec_client_gocb_fixed(c, "DEMOLD0", "LLN0$GO$gcb", 1);
```

#### `iec_client_svcb_smprate` / `iec_client_svcb_smpmod` / `iec_client_svcb_noasdu`

Purpose: `iec_client_svcb_smprate` — Set the sample rate; cannot change while publishing
Purpose: `iec_client_svcb_smpmod` — Set sample mode (per cycle, per second, and similar); edition 1 does not have this; cannot change while publishing
Purpose: `iec_client_svcb_smpsynch` — Set sample sync identifier: 0 not synchronized, 1 local, 2 global; cannot change while publishing
Purpose: `iec_client_svcb_noasdu` — Set how many sample blocks one Ethernet frame carries (1-255); cannot change while publishing

```csharp
// Purpose: Set the sample rate; cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_smprate(IntPtr client, string domain, string item, uint rate);
// Purpose: Set sample mode (per cycle, per second, and similar); edition 1 does not have this; cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_smpmod(IntPtr client, string domain, string item, uint mod);
// Purpose: Set sample sync identifier: 0 not synchronized, 1 local, 2 global; cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_smpsynch(IntPtr client, string domain, string item, uint synch);
// Purpose: Set how many sample blocks one Ethernet frame carries (1-255); cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_noasdu(IntPtr client, string domain, string item, uint n);
iec_client_svcb_smprate(c, "DEMOLD0", "LLN0$MS$svcb", 80);
```

#### `iec_client_svcb_svid` / `iec_client_svcb_optflds` / `iec_client_svcb_datset`

Purpose: `iec_client_svcb_svid` — Set the multicast/unicast sample identifier; cannot change while publishing
Purpose: `iec_client_svcb_optflds` — Set sampled-value optional fields (timestamp, sample rate, and similar, 8 bits); cannot change while publishing
Purpose: `iec_client_svcb_fixed` — Set whether integers in sampled-value PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing
Purpose: `iec_client_svcb_datset` — Set the data set associated with sampled values; cannot change while publishing

```csharp
// Purpose: Set the multicast/unicast sample identifier; cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_svid(IntPtr client, string domain, string item, string svid);
// Purpose: Set sampled-value optional fields (timestamp, sample rate, and similar, 8 bits); cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_optflds(IntPtr client, string domain, string item, uint bits);
// Purpose: Set whether integers in sampled-value PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_fixed(IntPtr client, string domain, string item, int enable);
// Purpose: Set the data set associated with sampled values; cannot change while publishing
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_svcb_datset(IntPtr client, string domain, string item, string datset);
iec_client_svcb_svid(c, "DEMOLD0", "LLN0$MS$svcb", svid);
```

#### `iec_client_lcb_trgops` / `iec_client_lcb_intgpd` / `iec_client_lcb_buftm`

Purpose: `iec_client_lcb_trgops` — Set log trigger options (data change and similar, 6 bits); cannot change while logging
Purpose: `iec_client_lcb_intgpd` — Set log integrity period (milliseconds; 0 means do not log on a period); cannot change while logging
Purpose: `iec_client_lcb_buftm` — Set log buffer time (milliseconds); cannot change while logging

```csharp
// Purpose: Set log trigger options (data change and similar, 6 bits); cannot change while logging
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_trgops(IntPtr client, string domain, string item, uint bits);
// Purpose: Set log integrity period (milliseconds; 0 means do not log on a period); cannot change while logging
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_intgpd(IntPtr client, string domain, string item, uint ms);
// Purpose: Set log buffer time (milliseconds); cannot change while logging
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_buftm(IntPtr client, string domain, string item, uint ms);
iec_client_lcb_intgpd(c, "DEMOLD0", "LLN0$LG$lcb", 50);
```

#### `iec_client_lcb_datset`

Purpose: Set the data set associated with the log; cannot change while logging

```csharp
// Purpose: Set the data set associated with the log; cannot change while logging
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_datset(IntPtr client, string domain, string item, string datset);
iec_client_lcb_datset(c, "DEMOLD0", "LLN0$LG$lcb", "dsMeas");
```

#### `iec_client_lcb_logref`

Purpose: Set the log reference (which log to write); empty string fails; cannot change while logging

```csharp
// Purpose: Set the log reference (which log to write); empty string fails; cannot change while logging
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_logref(IntPtr client, string domain, string item, string logref);
iec_client_lcb_logref(c, "DEMOLD0", "LLN0$LG$lcb", "LLN0");
```

#### `iec_client_lcb_optflds`

Purpose: Set which optional fields log entries carry (sequence number, timestamp, and similar, 8 bits); cannot change while logging

```csharp
// Purpose: Set which optional fields log entries carry (sequence number, timestamp, and similar, 8 bits); cannot change while logging
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_lcb_optflds(IntPtr client, string domain, string item, uint bits);
iec_client_lcb_optflds(c, "DEMOLD0", "LLN0$LG$lcb", 0);
```

#### `iec_client_cb_reserve` / `iec_client_cb_reserved`

Purpose: `iec_client_cb_reserve` — Reserve a control block: unbuffered report / unicast sampled values write 0 or 1; buffered report / setting group write remaining seconds, 0 releases
Purpose: `iec_client_cb_reserved` — Read reservation state: unbuffered report / unicast sampled values are 0 or 1; buffered report / setting group are remaining seconds, exclusive is -1

```csharp
// Purpose: Reserve a control block: unbuffered report / unicast sampled values write 0 or 1; buffered report / setting group write remaining seconds, 0 releases
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_cb_reserve(IntPtr client, string domain, string item, int resv_tms);
// Purpose: Read reservation state: unbuffered report / unicast sampled values are 0 or 1; buffered report / setting group are remaining seconds, exclusive is -1
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_cb_reserved(IntPtr client, string domain, string item, out int resv_tms);
iec_client_cb_reserve(c, "DEMOLD0", "LLN0$BR$brcb01", 3);
```

### MMS client: logs and GOOSE/SV references

#### `iec_client_log_read`

Purpose: Read all entries of the named log into buf

```csharp
// Purpose: Read only log entries after the named entry id
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_read(IntPtr client, string journal, string buf, UIntPtr cap);
iec_client_log_read(c, journal, buf, (UIntPtr)buf.Length);
```

#### `iec_client_log_after`

Purpose: Read only log entries after the named entry id

```csharp
// Purpose: Read only log entries after the named entry id
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_after(IntPtr client, string journal, byte[] entry, UIntPtr n, string buf, UIntPtr cap);
iec_client_log_after(c, journal, entry, n, buf, (UIntPtr)buf.Length);
```

#### `iec_client_log_clear`

Purpose: Clear the named log

```csharp
// Purpose: Clear the named log
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_clear(IntPtr client, string journal);
iec_client_log_clear(c, journal);
```

#### `iec_client_log_status`

Purpose: Read the current log entry count

```csharp
// Purpose: Read the current log entry count
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_status(IntPtr client, string journal, out int entries);
iec_client_log_status(c, journal, entries);
```

#### `iec_client_log_names`

Purpose: List log names on the server

```csharp
// Purpose: List log names on the server
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_names(IntPtr client, string buf, UIntPtr cap);
iec_client_log_names(c, buf, (UIntPtr)buf.Length);
```

#### `iec_client_log_by_time`

Purpose: Read log entries by start and stop time

```csharp
// Purpose: Read log entries by start and stop time
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_log_by_time(IntPtr client, string journal, uint start_ms, uint stop_ms, string buf, UIntPtr cap);
iec_client_log_by_time(c, journal, start_ms, stop_ms, buf, (UIntPtr)buf.Length);
```

#### `iec_client_ds_ref`

Purpose: Read member name at index of the data set attached to the control block. Fails without truncating if the buffer is too small.

```csharp
// Purpose: Read member name at index of the data set attached to the control block. Fails without truncating if the buffer is too small.
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_ds_ref(IntPtr client, string domain, string cb, int index, string buf, UIntPtr cap);
iec_client_ds_ref(c, "DEMOLD0", cb, index, buf, (UIntPtr)buf.Length);
```

#### `iec_client_ds_element`

Purpose: Look up a member index in the data set, starting at 0

```csharp
// Purpose: Look up a member index in the data set, starting at 0
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_ds_element(IntPtr client, string domain, string cb, string member, out int index);
iec_client_ds_element(c, "DEMOLD0", cb, member, index);
```

#### `iec_client_goose_ref`

Purpose: Read member name at index of the data set attached to GOOSE

```csharp
// Purpose: Read member name at index of the data set attached to GOOSE
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_goose_ref(IntPtr client, string domain, string gocb, int index, string buf, UIntPtr cap);
iec_client_goose_ref(c, "DEMOLD0", gocb, index, buf, (UIntPtr)buf.Length);
```

#### `iec_client_goose_element`

Purpose: Look up a member index in the GOOSE data set

```csharp
// Purpose: Look up a member index in the GOOSE data set
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_goose_element(IntPtr client, string domain, string gocb, string member, out int index);
iec_client_goose_element(c, "DEMOLD0", gocb, member, index);
```

#### `iec_client_sv_ref`

Purpose: Read member name at index of the data set attached to sampled values

```csharp
// Purpose: Read member name at index of the data set attached to sampled values
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_sv_ref(IntPtr client, string domain, string svcb, int index, string buf, UIntPtr cap);
iec_client_sv_ref(c, "DEMOLD0", svcb, index, buf, (UIntPtr)buf.Length);
```

#### `iec_client_sv_element`

Purpose: Look up a member index in the sampled-value data set

```csharp
// Purpose: Look up a member index in the sampled-value data set
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_sv_element(IntPtr client, string domain, string svcb, string member, out int index);
iec_client_sv_element(c, "DEMOLD0", svcb, member, index);
```

### MMS client: directory and definition

#### `iec_client_name_count`

Purpose: Number of named variables under this domain

```csharp
// Purpose: Number of named variables under this domain
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_name_count(IntPtr client, string domain);
iec_client_name_count(c, "DEMOLD0");
```

#### `iec_client_names`

Purpose: List named variables under this domain, one LN$FC$DO per line

```csharp
// Purpose: List named variables under this domain, one LN$FC$DO per line
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_names(IntPtr client, string domain, string buf, UIntPtr cap);
iec_client_names(c, "DEMOLD0", buf, (UIntPtr)buf.Length);
```

#### `iec_client_names_of`

Purpose: List names by object class

```csharp
// Purpose: List the server directory (logical devices or files and similar; kind is the directory class)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_names_of(IntPtr client, string domain, int name_class, string buf, UIntPtr cap);
iec_client_names_of(c, "DEMOLD0", name_class, buf, (UIntPtr)buf.Length);
```

#### `iec_client_directory`

Purpose: List the server directory (logical devices or files and similar; kind is the directory class)

```csharp
// Purpose: List the server directory (logical devices or files and similar; kind is the directory class)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_directory(IntPtr client, int kind, string buf, UIntPtr cap);
iec_client_directory(c, kind, buf, (UIntPtr)buf.Length);
```

#### `iec_client_server_dir`

Purpose: List logical-device names on the server

```csharp
// Purpose: List logical-device names on the server
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_server_dir(IntPtr client, string buf, UIntPtr cap);
iec_client_server_dir(c, buf, (UIntPtr)buf.Length);
```

#### `iec_client_identify`

Purpose: Read peer Identify: vendor, model, revision

```csharp
// Purpose: Read peer Identify: vendor, model, revision
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_identify(IntPtr client, string vendor, UIntPtr vcap, string model, UIntPtr mcap, string rev, UIntPtr rcap);
iec_client_identify(c, vendor, (UIntPtr)buf.Length, model, (UIntPtr)buf.Length, rev, (UIntPtr)buf.Length);
```

#### `iec_client_status`

Purpose: Read server status: logical status 0 allows changes, physical status 0 means running

```csharp
// Purpose: Read server status: logical status 0 allows changes, physical status 0 means running
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_status(IntPtr client, out int logical, out int physical);
iec_client_status(c, logical, physical);
```

#### `iec_client_data_def`

Purpose: Read data definition: kind written as bool, int, struct, and similar

```csharp
// Purpose: Read data definition: kind written as bool, int, struct, and similar
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_data_def(IntPtr client, string domain, string item, string kind, UIntPtr cap);
iec_client_data_def(c, "DEMOLD0", item, kind, (UIntPtr)buf.Length);
```

#### `iec_client_ln_dir`

Purpose: List logical-node names under this logical device. Fails without truncating if the buffer is too small.

```csharp
// Purpose: List logical-node names under this logical device. Fails without truncating if the buffer is too small.
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_ln_dir(IntPtr client, string domain, string buf, UIntPtr cap);
iec_client_ln_dir(c, "DEMOLD0", buf, (UIntPtr)buf.Length);
```

#### `iec_client_ln_objects`

Purpose: List names under this logical node by object class (reports, data sets, and similar)

```csharp
// Purpose: List names under this logical node by object class (reports, data sets, and similar)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_ln_objects(IntPtr client, string domain, string ln, int acsi, string buf, UIntPtr cap);
iec_client_ln_objects(c, "DEMOLD0", ln, acsi, buf, (UIntPtr)buf.Length);
```

#### `iec_client_data_dir`

Purpose: List data-attribute names under a data object

```csharp
// Purpose: List data-attribute names under a data object
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_data_dir(IntPtr client, string domain, string item, string buf, UIntPtr cap);
iec_client_data_dir(c, "DEMOLD0", item, buf, (UIntPtr)buf.Length);
```

#### `iec_client_read_all`

Purpose: Read current values of data objects under this logical node (control blocks excluded)

```csharp
// Purpose: Read current values of data objects under this logical node (control blocks excluded)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_all(IntPtr client, string domain, string ln, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_read_all(c, "DEMOLD0", ln, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_client_all_cb`

Purpose: List control-block names of each kind under this logical node

```csharp
// Purpose: List control-block names of each kind under this logical node
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_all_cb(IntPtr client, string domain, string ln, string buf, UIntPtr cap);
iec_client_all_cb(c, "DEMOLD0", ln, buf, (UIntPtr)buf.Length);
```

#### `iec_client_all_cb_values`

Purpose: GetAllCBValues: read current MMS Data by control block

```csharp
// Purpose: GetAllCBValues: read current MMS Data by control block
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_all_cb_values(IntPtr client, string domain, string ln, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_all_cb_values(c, "DEMOLD0", ln, buf, (UIntPtr)buf.Length, out nout);
```

### MMS client: leaf read/write and control

#### `iec_client_read_n`

Purpose: Read several MMS variables at once; member Data values are laid out in dst in order. Any item failure fails the whole call.

```csharp
// Purpose: Read several MMS variables at once; member Data values are laid out in dst in order. Any item failure fails the whole call.
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_n(IntPtr client, string domain, IntPtr items, int nitem, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_read_n(c, "DEMOLD0", items, nitem, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_client_write_n`

Purpose: Write several MMS variables at once

```csharp
// Purpose: Write several MMS variables at once
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_n(IntPtr client, string domain, IntPtr items, int nitem, byte[] values, UIntPtr len);
iec_client_write_n(c, "DEMOLD0", items, nitem, values, len);
```

#### `iec_client_read_bool`

Purpose: Read an MMS Boolean leaf

```csharp
// Purpose: Read an MMS Boolean leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_bool(IntPtr client, string domain, string item, out int value);
// Already wrapped: 
Native.iec_client_read_bool(c, domain, item, out int v);
```

#### `iec_client_write_bool`

Purpose: Write an MMS Boolean leaf

```csharp
// Purpose: Write an MMS Boolean leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_bool(IntPtr client, string domain, string item, int value);
// Already wrapped: 
Native.iec_client_write_bool(c, domain, item, v);
```

#### `iec_client_read_float`

Purpose: Read an MMS float leaf

```csharp
// Purpose: Read an MMS float leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_float(IntPtr client, string domain, string item, out float value);
// Already wrapped: 
Native.iec_client_read_float(c, domain, item, out float f);
```

#### `iec_client_write_float`

Purpose: Write an MMS float leaf

```csharp
// Purpose: Write an MMS float leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_float(IntPtr client, string domain, string item, IntPtr value);
// Already wrapped: 
Native.iec_client_write_float(c, domain, item, f);
```

#### `iec_client_read_double`

Purpose: Read an MMS FLOAT64 leaf; a 32-bit float is promoted to double

```csharp
// Purpose: Read an MMS FLOAT64 leaf; a 32-bit float is promoted to double
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_double(IntPtr client, string domain, string item, out double value);
iec_client_read_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", out double d);
```

#### `iec_client_write_double`

Purpose: Write an MMS FLOAT64 leaf

```csharp
// Purpose: Write an MMS FLOAT64 leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_double(IntPtr client, string domain, string item, double value);
iec_client_write_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", 2.718281828);
```

#### `iec_client_read_uint`

Purpose: Read an MMS unsigned-integer leaf

```csharp
// Purpose: Read an MMS unsigned-integer leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_uint(IntPtr client, string domain, string item, out int value);
iec_client_read_uint(c, "DEMOLD0", item, value);
```

#### `iec_client_write_uint`

Purpose: Write an MMS unsigned-integer leaf

```csharp
// Purpose: Write an MMS unsigned-integer leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_uint(IntPtr client, string domain, string item, uint value);
iec_client_write_uint(c, "DEMOLD0", item, value);
```

#### `iec_client_read_int`

Purpose: Read an MMS signed-integer leaf

```csharp
// Purpose: Read an MMS signed-integer leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_int(IntPtr client, string domain, string item, out int value);
iec_client_read_int(c, "DEMOLD0", item, value);
```

#### `iec_client_write_int`

Purpose: Write an MMS signed-integer leaf

```csharp
// Purpose: Write an MMS signed-integer leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_int(IntPtr client, string domain, string item, int value);
iec_client_write_int(c, "DEMOLD0", item, value);
```

#### `iec_client_read_int64`

Purpose: Read INT64; a shorter INTEGER is promoted to int64

```csharp
// Purpose: Read INT64; a shorter INTEGER is promoted to int64
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_int64(IntPtr client, string domain, string item, out long value);
iec_client_read_int64(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", out long v);
```

#### `iec_client_write_int64`

Purpose: Write INT64; a value outside int32 written to an INT32 leaf is rejected

```csharp
// Purpose: Write INT64; a value outside int32 written to an INT32 leaf is rejected
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_int64(IntPtr client, string domain, string item, long value);
iec_client_write_int64(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", v);
```

#### `iec_client_read_int128`

Purpose: Read INT128; a shorter INTEGER is sign-extended to 16 bytes

```csharp
// Purpose: Read INT128; a shorter INTEGER is sign-extended to 16 bytes
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_int128(IntPtr client, string domain, string item, byte[] be);
iec_client_read_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", be);
```

#### `iec_client_write_int128`

Purpose: Write INT128; a value wider than the target leaf is rejected

```csharp
// Purpose: Write INT128; a value wider than the target leaf is rejected
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_int128(IntPtr client, string domain, string item, byte[] be);
iec_client_write_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", be);
```

#### `iec_client_read_uint64`

Purpose: Read INT64U; a shorter Unsigned is promoted to uint64

```csharp
// Purpose: Read INT64U; a shorter Unsigned is promoted to uint64
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_uint64(IntPtr client, string domain, string item, out ulong value);
iec_client_read_uint64(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", out ulong v);
```

#### `iec_client_write_uint64`

Purpose: Write INT64U; a value outside uint32 written to an INT32U leaf is rejected

```csharp
// Purpose: Write INT64U; a value outside uint32 written to an INT32U leaf is rejected
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_uint64(IntPtr client, string domain, string item, ulong value);
iec_client_write_uint64(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", v);
```

#### `iec_client_read_uint128`

Purpose: Read INT128U; a shorter Unsigned is zero-extended to 16 bytes

```csharp
// Purpose: Read INT128U; a shorter Unsigned is zero-extended to 16 bytes
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_uint128(IntPtr client, string domain, string item, byte[] be);
iec_client_read_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", be);
```

#### `iec_client_write_uint128`

Purpose: Write INT128U; a value wider than the target leaf is rejected

```csharp
// Purpose: Write INT128U; a value wider than the target leaf is rejected
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_uint128(IntPtr client, string domain, string item, byte[] be);
iec_client_write_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", be);
```

#### `iec_client_write_control`

Purpose: Write the control structure (control value, origin, sequence number, timestamp, test, check)

```csharp
// Purpose: Write the control structure (control value, origin, sequence number, timestamp, test, check)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_control(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);
iec_client_write_control(c, "DEMOLD0", item, ctl_val, ctl_num, test, check);
```

#### `iec_client_write_control_tm`

Purpose: Timed control: write a control structure with an operate time; state changes only at that time

```csharp
// Purpose: Timed control: write a control structure with an operate time; state changes only at that time
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_control_tm(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check, IntPtr oper_tm[8]);
iec_client_write_control_tm(c, "DEMOLD0", item, ctl_val, ctl_num, test, check, oper_tm[8]);
```

#### `iec_client_control_note`

Purpose: Take the failure cause or success-end notice piggybacked on the last control

```csharp
// Purpose: Take the failure cause or success-end notice piggybacked on the last control
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_control_note(IntPtr client, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_control_note(c, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_parse_control_note`

Purpose: Decode a control information report: failure cause or success-end notice

```csharp
// Purpose: Decode a control information report: failure cause or success-end notice
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_parse_control_note(byte[] pdu, UIntPtr len, IntPtr outNote);
```

#### `iec_client_parse_control_note`

Purpose: Decode this client's last control information report

```csharp
// Purpose: Decode this client's last control information report
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_parse_control_note(IntPtr client, IntPtr outNote);
```

#### `iec_client_read_bitstr`

Purpose: Read an MMS bit-string leaf

```csharp
// Purpose: Read an MMS bit-string leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_bitstr(IntPtr client, string domain, string item, out int bits);
iec_client_read_bitstr(c, "DEMOLD0", item, bits);
```

#### `iec_client_write_bitstr`

Purpose: Write an MMS bit-string leaf

```csharp
// Purpose: Write an MMS bit-string leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_bitstr(IntPtr client, string domain, string item, uint bits, int bit_len);
iec_client_write_bitstr(c, "DEMOLD0", item, bits, bit_len);
```

#### `iec_client_read_bitstr_bytes`

Purpose: Read an MMS bit string of any length into a byte buffer

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_bitstr_bytes(IntPtr client, string domain, string item, byte[] dst, UIntPtr cap, out int bit_len);
iec_client_read_bitstr_bytes(c, "DEMOLD0", item, dst, (UIntPtr)dst.Length, out bit_len);
```

#### `iec_client_write_bitstr_bytes`

Purpose: Write an MMS bit string of any length

```csharp
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_bitstr_bytes(IntPtr client, string domain, string item, byte[] bytes, int bit_len);
iec_client_write_bitstr_bytes(c, "DEMOLD0", item, bytes, bit_len);
```

#### `iec_client_read_vis`

Purpose: Read an MMS visible-string leaf

```csharp
// Purpose: Read an MMS visible-string leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_vis(IntPtr client, string domain, string item, string dst, UIntPtr cap);
iec_client_read_vis(c, "DEMOLD0", item, buf, (UIntPtr)buf.Length);
```

#### `iec_client_write_vis`

Purpose: Write an MMS visible-string leaf

```csharp
// Purpose: Write an MMS visible-string leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_vis(IntPtr client, string domain, string item, string text);
iec_client_write_vis(c, "DEMOLD0", item, text);
```

#### `iec_client_set_vis_cap`

Purpose: Record a visible-string cap used before write

```csharp
// Purpose: Record a visible-string cap used before write
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_set_vis_cap(IntPtr client, string domain, string item, int cap);
iec_client_set_vis_cap(c, "DEMOLD0", item, 32);
```

#### `iec_client_vis_cap`

Purpose: Recorded visible-string cap

```csharp
// Purpose: Recorded visible-string cap
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_vis_cap(IntPtr client, string domain, string item);
iec_client_vis_cap(c, "DEMOLD0", item);
```

#### `iec_client_read_utf8`

Purpose: Read Unicode255; VisibleString is accepted as UTF-8 text

```csharp
// Purpose: Read Unicode255; VisibleString is accepted as UTF-8 text
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_utf8(IntPtr client, string domain, string item, byte[] dst, UIntPtr cap);
iec_client_read_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", buf, (UIntPtr)buf.Length);
```

#### `iec_client_write_utf8`

Purpose: Write Unicode255, encoded as MMSString (0x90)

```csharp
// Purpose: Write Unicode255, encoded as MMSString (0x90)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_utf8(IntPtr client, string domain, string item, string text);
iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", text);
```

#### `iec_client_write_octets`

Purpose: Write an octet leaf, often used for report entry ids

```csharp
// Purpose: Write an octet leaf, often used for report entry ids
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_octets(IntPtr client, string domain, string item, byte[] data, UIntPtr len);
iec_client_write_octets(c, "DEMOLD0", item, data, len);
```

#### `iec_client_read_octets`

Purpose: Read an MMS octet leaf

```csharp
// Purpose: Read an MMS octet leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_octets(IntPtr client, string domain, string item, byte[] dst, UIntPtr cap, out UIntPtr out_len);
iec_client_read_octets(c, "DEMOLD0", item, buf, (UIntPtr)buf.Length, out nout);
```

#### `iec_client_read_utc`

Purpose: Read an MMS 8-byte UTC leaf

```csharp
// Purpose: Read an MMS 8-byte UTC leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_read_utc(IntPtr client, string domain, string item, IntPtr utc[8]);
iec_client_read_utc(c, "DEMOLD0", item, utc);
```

#### `iec_client_write_utc`

Purpose: Write an MMS 8-byte UTC leaf

```csharp
// Purpose: Write an MMS 8-byte UTC leaf
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_write_utc(IntPtr client, string domain, string item, IntPtr utc[8]);
iec_client_write_utc(c, "DEMOLD0", item, utc);
```

#### `iec_sv_decode_n`

Purpose: Decode every ASDU in savPdu (including optional datSet/refrTm/smpRate and similar)

```csharp
// Purpose: Decode every ASDU in savPdu (including optional datSet/refrTm/smpRate and similar)
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_decode_n(byte[] frame, UIntPtr len, IntPtr asdu, int max, out int out_n);
iec_sv_decode_n(frame, len, asdu, 8, out n);
```

#### `iec_sv_set_noasdu`

Purpose: Set the ASDU count noASDU published in one frame, clamped to 1-255

```csharp
// Purpose: Decode a received report PDU and take the report id, optional fields, and member data
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_noasdu(IntPtr model, int index, int n);
iec_sv_set_noasdu(model.Handle, 0, 2);
```

#### `iec_report_parse` / `iec_client_parse_report`

Purpose: `iec_report_parse` — Decode a received report PDU and take the report id, optional fields, and member data
Purpose: `iec_client_parse_report` — Read one received report and split it by optional fields

```csharp
// Purpose: Decode a received report PDU and take the report id, optional fields, and member data
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_report_parse(byte[] pdu, UIntPtr len, IntPtr info, byte[] data, UIntPtr cap, out UIntPtr data_len);
static extern int iec_report_inclusion(byte[] pdu, UIntPtr len, byte[] bits, UIntPtr cap, out int nbits);
static extern int iec_report_reason(byte[] pdu, UIntPtr len, byte[] reason, UIntPtr cap, out int nmem);
// Purpose: Read one received report and split it by optional fields
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_parse_report(IntPtr client, IntPtr info, byte[] data, UIntPtr cap, out UIntPtr data_len);
iec_client_parse_report(c, info, buf, (UIntPtr)buf.Length, out n);
```

#### `iec_client_select`

Purpose: Normal select: read the selected-object reference; an empty reference means select failed

```csharp
// Purpose: Normal select: read the selected-object reference; an empty reference means select failed
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_select(IntPtr client, string domain, string item, StringBuilder dst, UIntPtr cap);
iec_client_select(c, "DEMOLD0", "CSWI1$CO$Pos", sbo, (UIntPtr)sbo.Capacity);
```

#### `iec_client_select_with_value`

Purpose: Select-with-value: write the control value into the select structure

```csharp
// Purpose: Select-with-value: write the control value into the select structure
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_select_with_value(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);
iec_client_select_with_value(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 1, 0, 0);
```

#### `iec_client_operate`

Purpose: Operate: write the operate structure and change process state

```csharp
// Purpose: Operate: write the operate structure and change process state
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_operate(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);
iec_client_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 1, 1, 0, 0);
```

#### `iec_client_control_cancel`

Purpose: Cancel control: release the current select

```csharp
// Purpose: Cancel control: release the current select
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_control_cancel(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);
iec_client_control_cancel(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 1, 0, 0);
```

#### `iec_client_time_operate`

Purpose: Timed operate: switch to the operate structure, write the operate time; state changes only at that time

```csharp
// Purpose: Timed operate: switch to the operate structure, write the operate time; state changes only at that time
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_time_operate(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check, IntPtr oper_tm);
iec_client_time_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 1, 1, 0, 0, oper_tm);
```

#### `iec_sv_set_gmid`

Purpose: From Ed2.1, write gmIdentity into the ASDU; a NULL pointer removes the field

```csharp
// Purpose: From Ed2.1, write gmIdentity into the ASDU; a NULL pointer removes the field
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_gmid(IntPtr model, int index, byte[] gm_id);
iec_sv_set_gmid(model.Handle, 0, gm);
```

#### `iec_sv_gmid`

Purpose: Read gmIdentity of the current SvCB

```csharp
// Purpose: Read gmIdentity of the current SvCB
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_gmid(IntPtr model, int index, byte[] gm_id);
iec_sv_gmid(model.Handle, 0, gm);
```

#### `iec_sv_capture` / `iec_sv_set_qinq` / `iec_client_write_control_cmd`

```csharp
// Purpose: Capture the current data set into the sample queue; when noASDU>1, capture several times then publish
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_opt(IntPtr model, int index, uint opt);
static extern int iec_sv_capture(IntPtr model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_sv_set_qinq(IntPtr model, int index, ushort outer);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
static extern int iec_client_write_control_cmd(IntPtr client, string domain, string item, IntPtr cmd);
iec_sv_capture(model.Handle, 0);
```

#### `iec_client_data_def_text`

Purpose: GetDataDefinition nested text, such as struct{stVal:bool}

```csharp
// Purpose: GetDataDefinition nested text, such as struct{stVal:bool}
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_client_data_def_text(IntPtr client, string domain, string item, StringBuilder text, UIntPtr cap);
iec_client_data_def_text(c, "DEMOLD0", "GGIO1$ST$Ind1", text, (UIntPtr)text.Capacity);
```

#### `iec_sg_set_bitstr` / `iec_sg_get_bitstr` / `iec_sg_set_bitstr_bytes` / `iec_sg_get_bitstr_bytes`

```csharp
// Purpose: Write a bit-string setting into the current edit group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_bitstr(IntPtr model, string refName, uint bits, int bitLen);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_bitstr(IntPtr model, string refName, out uint bits, out int bitLen);
iec_sg_set_bitstr(model.Handle, "DEMOLD0/LLN0.SetChk.setVal", 3, 2);
iec_sg_get_bitstr(model.Handle, "DEMOLD0/LLN0.SetChk.setVal", out bits, out bitLen);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_bitstr_bytes(IntPtr model, string refName, byte[] bytes, int bitLen);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_bitstr_bytes(IntPtr model, string refName, byte[] dst, UIntPtr cap, out int bitLen);
iec_sg_set_bitstr_bytes(model.Handle, "DEMOLD0/LLN0.SetBits.setVal", bytes, 40);
iec_sg_get_bitstr_bytes(model.Handle, "DEMOLD0/LLN0.SetBits.setVal", dst, (UIntPtr)dst.Length, out bitLen);
```

#### `iec_sg_set_uint128` / `iec_sg_get_uint128`

```csharp
// Purpose: Write an INT128U setting into the current edit group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_uint128(IntPtr model, string refName, byte[] be);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_uint128(IntPtr model, string refName, byte[] be);
iec_sg_set_uint128(model.Handle, "DEMOLD0/LLN0.SetU128.setVal", be);
iec_sg_get_uint128(model.Handle, "DEMOLD0/LLN0.SetU128.setVal", be);
```

#### `iec_sg_set_int128` / `iec_sg_get_int128`

```csharp
// Purpose: Write an INT128 setting into the current edit group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_int128(IntPtr model, string refName, byte[] be);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_int128(IntPtr model, string refName, byte[] be);
iec_sg_set_int128(model.Handle, "DEMOLD0/LLN0.SetI128.setVal", be);
iec_sg_get_int128(model.Handle, "DEMOLD0/LLN0.SetI128.setVal", be);
```

#### `iec_sg_set_octet` / `iec_sg_get_octet`

```csharp
// Purpose: Write an octet setting into the current edit group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_octet(IntPtr model, string refName, byte[] data, UIntPtr n);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_octet(IntPtr model, string refName, byte[] dst, UIntPtr cap, out UIntPtr outN);
iec_sg_set_octet(model.Handle, "DEMOLD0/LLN0.SetB.setVal", data, (UIntPtr)data.Length);
iec_sg_get_octet(model.Handle, "DEMOLD0/LLN0.SetB.setVal", dst, (UIntPtr)dst.Length, out n);
```

#### `iec_sg_set_utc` / `iec_sg_get_utc`

```csharp
// Purpose: Write a Timestamp/EntryTime setting into the current edit group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_utc(IntPtr model, string refName, byte[] utc);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_utc(IntPtr model, string refName, byte[] utc);
iec_sg_set_utc(model.Handle, "DEMOLD0/LLN0.SetT.setVal", utc);
iec_sg_get_utc(model.Handle, "DEMOLD0/LLN0.SetT.setVal", utc);
```

#### `iec_sg_set_utf8` / `iec_sg_get_utf8`

```csharp
// Purpose: Write a Unicode setting into the current edit group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_utf8(IntPtr model, string refName, string text);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_utf8(IntPtr model, string refName, StringBuilder dst, UIntPtr cap);
iec_sg_set_utf8(model.Handle, "DEMOLD0/LLN0.SetUs.setVal", "α");
iec_sg_get_utf8(model.Handle, "DEMOLD0/LLN0.SetUs.setVal", text, (UIntPtr)text.Capacity);
```

#### `iec_sg_set_double` / `iec_sg_get_double`

```csharp
// Purpose: Write a FLOAT64 setting into the current edit group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_double(IntPtr model, string refName, double value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_double(IntPtr model, string refName, out double value);
iec_sg_set_double(model.Handle, "DEMOLD0/LLN0.SetF64.setVal", 2.718281828);
iec_sg_get_double(model.Handle, "DEMOLD0/LLN0.SetF64.setVal", out d);
```

#### `iec_sg_set_uint64` / `iec_sg_get_uint64`

```csharp
// Purpose: Write an INT64U setting into the current edit group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_uint64(IntPtr model, string refName, ulong value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_uint64(IntPtr model, string refName, out ulong value);
iec_sg_set_uint64(model.Handle, "DEMOLD0/LLN0.SetU64.setVal", 1UL << 40);
iec_sg_get_uint64(model.Handle, "DEMOLD0/LLN0.SetU64.setVal", out uz);
```

#### `iec_sg_set_int64` / `iec_sg_get_int64`

```csharp
// Purpose: Write an INT64 setting into the current edit group
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_set_int64(IntPtr model, string refName, long value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
static extern int iec_sg_get_int64(IntPtr model, string refName, out long value);
iec_sg_set_int64(model.Handle, "DEMOLD0/LLN0.SetI64.setVal", 1L << 40);
iec_sg_get_int64(model.Handle, "DEMOLD0/LLN0.SetI64.setVal", out z);
```

#### `iec_sg_set_int` / `iec_sg_get_int` / `iec_sg_set_float` / `iec_sg_get_float` / `iec_sg_set_vis` / `iec_sg_get_vis`

```csharp
// Purpose: Write an integer setting into the current edit group
iec_sg_set_int(model.Handle, "DEMOLD0/LLN0.SetI.setVal", 42);
iec_sg_get_float(model.Handle, "DEMOLD0/LLN0.SetF.setVal", out f);
// iec_sg_get_vis / iec_sg_get_utf8: if the destination buffer is too small, returns IEC_ERR_ARG and does not truncate.
```

#### `iec_node_substitute_int` / `iec_node_substitute_float` / `iec_node_substitute_vis`

```csharp
// Purpose: Substitute the leaf with an integer
iec_node_substitute_float(n, 1, 1.25f, 0);
```

## Remaining public APIs

#### `iec_time_accuracy`

Purpose: iec_time_accuracy

```csharp
// C: int iec_time_accuracy(const uint8_t utc[8]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_time_accuracy
Native.iec_time_accuracy(...);
```

#### `iec_time_not_sync`

Purpose: iec_time_not_sync

```csharp
// C: int iec_time_not_sync(const uint8_t utc[8]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_time_not_sync
Native.iec_time_not_sync(...);
```

#### `iec_model_load_file_ied`

Purpose: iec_model_load_file_ied

```csharp
// C: int iec_model_load_file_ied(IecModel *model, const char *path, const char *ied, const char *ap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_load_file_ied
Native.iec_model_load_file_ied(...);
```

#### `iec_model_load_memory_ied`

Purpose: iec_model_load_memory_ied

```csharp
// C: int iec_model_load_memory_ied(IecModel *model, const char *xml, size_t len, const char *ied, const char *ap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_load_memory_ied
Native.iec_model_load_memory_ied(...);
```

#### `iec_scl_ied_names`

Purpose: iec_scl_ied_names

```csharp
// C: int iec_scl_ied_names(const char *xml, size_t len, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_scl_ied_names
Native.iec_scl_ied_names(...);
```

#### `iec_scl_ap_names`

Purpose: iec_scl_ap_names

```csharp
// C: int iec_scl_ap_names(const char *xml, size_t len, const char *ied, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_scl_ap_names
Native.iec_scl_ap_names(...);
```

#### `iec_scl_ied_names_file`

Purpose: iec_scl_ied_names_file

```csharp
// C: int iec_scl_ied_names_file(const char *path, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_scl_ied_names_file
Native.iec_scl_ied_names_file(...);
```

#### `iec_scl_ap_names_file`

Purpose: iec_scl_ap_names_file

```csharp
// C: int iec_scl_ap_names_file(const char *path, const char *ied, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_scl_ap_names_file
Native.iec_scl_ap_names_file(...);
```

#### `iec_model_server_dir`

Purpose: iec_model_server_dir

```csharp
// C: int iec_model_server_dir(const IecModel *model, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_server_dir
Native.iec_model_server_dir(...);
```

#### `iec_model_ln_dir`

Purpose: iec_model_ln_dir

```csharp
// C: int iec_model_ln_dir(const IecModel *model, const char *domain, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ln_dir
Native.iec_model_ln_dir(...);
```

#### `iec_model_ln_objects`

Purpose: iec_model_ln_objects

```csharp
// C: int iec_model_ln_objects(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ln_objects
Native.iec_model_ln_objects(...);
```

#### `iec_model_dataset_dir`

Purpose: iec_model_dataset_dir

```csharp
// C: int iec_model_dataset_dir(const IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_dataset_dir
Native.iec_model_dataset_dir(...);
```

#### `iec_model_data_dir`

Purpose: iec_model_data_dir

```csharp
// C: int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_data_dir
Native.iec_model_data_dir(...);
```

#### `iec_model_data_def`

Purpose: iec_model_data_def

```csharp
// C: int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_data_def
Native.iec_model_data_def(...);
```

#### `iec_model_data_def_text`

Purpose: iec_model_data_def_text

```csharp
// C: int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_data_def_text
Native.iec_model_data_def_text(...);
```

#### `iec_model_data_read`

Purpose: iec_model_data_read

```csharp
// C: int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_data_read
Native.iec_model_data_read(...);
```

#### `iec_model_data_write`

Purpose: iec_model_data_write

```csharp
// C: int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_data_write
Native.iec_model_data_write(...);
```

#### `iec_model_all_cb`

Purpose: iec_model_all_cb

```csharp
// C: int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_all_cb
Native.iec_model_all_cb(...);
```

#### `iec_model_all_cb_values`

Purpose: iec_model_all_cb_values

```csharp
// C: int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_all_cb_values
Native.iec_model_all_cb_values(...);
```

#### `iec_model_set_status`

Purpose: iec_model_set_status

```csharp
// C: int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_set_status
Native.iec_model_set_status(...);
```

#### `iec_model_ds_ref`

Purpose: iec_model_ds_ref

```csharp
// C: int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ds_ref
Native.iec_model_ds_ref(...);
```

#### `iec_model_ds_element`

Purpose: iec_model_ds_element

```csharp
// C: int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member, int *index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ds_element
Native.iec_model_ds_element(...);
```

#### `iec_model_ip`

Purpose: iec_model_ip

```csharp
// C: int iec_model_ip(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ip
Native.iec_model_ip(...);
```

#### `iec_model_ip_subnet`

Purpose: iec_model_ip_subnet

```csharp
// C: int iec_model_ip_subnet(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ip_subnet
Native.iec_model_ip_subnet(...);
```

#### `iec_model_ip_gateway`

Purpose: iec_model_ip_gateway

```csharp
// C: int iec_model_ip_gateway(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ip_gateway
Native.iec_model_ip_gateway(...);
```

#### `iec_model_ipv6`

Purpose: iec_model_ipv6

```csharp
// C: int iec_model_ipv6(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ipv6
Native.iec_model_ipv6(...);
```

#### `iec_model_ipv6_subnet`

Purpose: iec_model_ipv6_subnet

```csharp
// C: int iec_model_ipv6_subnet(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ipv6_subnet
Native.iec_model_ipv6_subnet(...);
```

#### `iec_model_ipv6_gateway`

Purpose: iec_model_ipv6_gateway

```csharp
// C: int iec_model_ipv6_gateway(const IecModel *model, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ipv6_gateway
Native.iec_model_ipv6_gateway(...);
```

#### `iec_model_mms_port`

Purpose: iec_model_mms_port

```csharp
// C: uint16_t iec_model_mms_port(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_mms_port
Native.iec_model_mms_port(...);
```

#### `iec_model_server_timeout`

Purpose: iec_model_server_timeout

```csharp
// C: uint32_t iec_model_server_timeout(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_server_timeout
Native.iec_model_server_timeout(...);
```

#### `iec_model_auth`

Purpose: iec_model_auth

```csharp
// C: int iec_model_auth(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_auth
Native.iec_model_auth(...);
```

#### `iec_model_services`

Purpose: iec_model_services

```csharp
// C: uint32_t iec_model_services(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_services
Native.iec_model_services(...);
```

#### `iec_model_set_to_ro`

Purpose: iec_model_set_to_ro

```csharp
// C: int iec_model_set_to_ro(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_set_to_ro
Native.iec_model_set_to_ro(...);
```

#### `iec_model_assoc_max`

Purpose: iec_model_assoc_max

```csharp
// C: uint32_t iec_model_assoc_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_assoc_max
Native.iec_model_assoc_max(...);
```

#### `iec_model_conf_ds_max`

Purpose: iec_model_conf_ds_max

```csharp
// C: uint32_t iec_model_conf_ds_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_conf_ds_max
Native.iec_model_conf_ds_max(...);
```

#### `iec_model_conf_ds_attr`

Purpose: iec_model_conf_ds_attr

```csharp
// C: uint32_t iec_model_conf_ds_attr(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_conf_ds_attr
Native.iec_model_conf_ds_attr(...);
```

#### `iec_model_dyn_ds_max`

Purpose: iec_model_dyn_ds_max

```csharp
// C: uint32_t iec_model_dyn_ds_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_dyn_ds_max
Native.iec_model_dyn_ds_max(...);
```

#### `iec_model_dyn_ds_attr`

Purpose: iec_model_dyn_ds_attr

```csharp
// C: uint32_t iec_model_dyn_ds_attr(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_dyn_ds_attr
Native.iec_model_dyn_ds_attr(...);
```

#### `iec_model_conf_ds_modify`

Purpose: iec_model_conf_ds_modify

```csharp
// C: int iec_model_conf_ds_modify(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_conf_ds_modify
Native.iec_model_conf_ds_modify(...);
```

#### `iec_model_rpt_max`

Purpose: iec_model_rpt_max

```csharp
// C: uint32_t iec_model_rpt_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_rpt_max
Native.iec_model_rpt_max(...);
```

#### `iec_model_rpt_max_buf`

Purpose: iec_model_rpt_max_buf

```csharp
// C: uint32_t iec_model_rpt_max_buf(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_rpt_max_buf
Native.iec_model_rpt_max_buf(...);
```

#### `iec_model_rpt_buf_conf`

Purpose: iec_model_rpt_buf_conf

```csharp
// C: int iec_model_rpt_buf_conf(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_rpt_buf_conf
Native.iec_model_rpt_buf_conf(...);
```

#### `iec_model_sv_delivery_conf`

Purpose: iec_model_sv_delivery_conf

```csharp
// C: int iec_model_sv_delivery_conf(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_delivery_conf
Native.iec_model_sv_delivery_conf(...);
```

#### `iec_model_sg_conf_resv`

Purpose: iec_model_sg_conf_resv

```csharp
// C: int iec_model_sg_conf_resv(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sg_conf_resv
Native.iec_model_sg_conf_resv(...);
```

#### `iec_model_comm_ipv6`

Purpose: iec_model_comm_ipv6

```csharp
// C: int iec_model_comm_ipv6(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_comm_ipv6
Native.iec_model_comm_ipv6(...);
```

#### `iec_model_file_ftp`

Purpose: iec_model_file_ftp

```csharp
// C: int iec_model_file_ftp(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_file_ftp
Native.iec_model_file_ftp(...);
```

#### `iec_model_file_ftps`

Purpose: iec_model_file_ftps

```csharp
// C: int iec_model_file_ftps(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_file_ftps
Native.iec_model_file_ftps(...);
```

#### `iec_model_client_services`

Purpose: iec_model_client_services

```csharp
// C: uint32_t iec_model_client_services(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_client_services
Native.iec_model_client_services(...);
```

#### `iec_model_client_max_attr`

Purpose: iec_model_client_max_attr

```csharp
// C: uint32_t iec_model_client_max_attr(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_client_max_attr
Native.iec_model_client_max_attr(...);
```

#### `iec_model_client_max_reports`

Purpose: iec_model_client_max_reports

```csharp
// C: uint32_t iec_model_client_max_reports(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_client_max_reports
Native.iec_model_client_max_reports(...);
```

#### `iec_model_client_max_goose`

Purpose: iec_model_client_max_goose

```csharp
// C: uint32_t iec_model_client_max_goose(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_client_max_goose
Native.iec_model_client_max_goose(...);
```

#### `iec_model_client_max_smv`

Purpose: iec_model_client_max_smv

```csharp
// C: uint32_t iec_model_client_max_smv(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_client_max_smv
Native.iec_model_client_max_smv(...);
```

#### `iec_model_sub_goose_max`

Purpose: iec_model_sub_goose_max

```csharp
// C: uint32_t iec_model_sub_goose_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sub_goose_max
Native.iec_model_sub_goose_max(...);
```

#### `iec_model_sub_sv_max`

Purpose: iec_model_sub_sv_max

```csharp
// C: uint32_t iec_model_sub_sv_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sub_sv_max
Native.iec_model_sub_sv_max(...);
```

#### `iec_model_sigref_max`

Purpose: iec_model_sigref_max

```csharp
// C: uint32_t iec_model_sigref_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sigref_max
Native.iec_model_sigref_max(...);
```

#### `iec_model_red_prot`

Purpose: iec_model_red_prot

```csharp
// C: uint32_t iec_model_red_prot(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_red_prot
Native.iec_model_red_prot(...);
```

#### `iec_model_time_sync`

Purpose: iec_model_time_sync

```csharp
// C: uint32_t iec_model_time_sync(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_time_sync
Native.iec_model_time_sync(...);
```

#### `iec_model_goose_kda`

Purpose: iec_model_goose_kda

```csharp
// C: int iec_model_goose_kda(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_goose_kda
Native.iec_model_goose_kda(...);
```

#### `iec_model_sv_kda`

Purpose: iec_model_sv_kda

```csharp
// C: int iec_model_sv_kda(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_kda
Native.iec_model_sv_kda(...);
```

#### `iec_model_log_max`

Purpose: iec_model_log_max

```csharp
// C: uint32_t iec_model_log_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_log_max
Native.iec_model_log_max(...);
```

#### `iec_model_goose_max`

Purpose: iec_model_goose_max

```csharp
// C: uint32_t iec_model_goose_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_goose_max
Native.iec_model_goose_max(...);
```

#### `iec_model_sv_max`

Purpose: iec_model_sv_max

```csharp
// C: uint32_t iec_model_sv_max(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_max
Native.iec_model_sv_max(...);
```

#### `iec_model_name_length`

Purpose: iec_model_name_length

```csharp
// C: uint16_t iec_model_name_length(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_name_length
Native.iec_model_name_length(...);
```

#### `iec_model_conf_ln_fix_prefix`

Purpose: iec_model_conf_ln_fix_prefix

```csharp
// C: int iec_model_conf_ln_fix_prefix(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_conf_ln_fix_prefix
Native.iec_model_conf_ln_fix_prefix(...);
```

#### `iec_model_conf_ln_fix_inst`

Purpose: iec_model_conf_ln_fix_inst

```csharp
// C: int iec_model_conf_ln_fix_inst(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_conf_ln_fix_inst
Native.iec_model_conf_ln_fix_inst(...);
```

#### `iec_model_sv_samples_per_sec`

Purpose: iec_model_sv_samples_per_sec

```csharp
// C: int iec_model_sv_samples_per_sec(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_samples_per_sec
Native.iec_model_sv_samples_per_sec(...);
```

#### `iec_model_sv_pdc_timestamp`

Purpose: iec_model_sv_pdc_timestamp

```csharp
// C: int iec_model_sv_pdc_timestamp(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_pdc_timestamp
Native.iec_model_sv_pdc_timestamp(...);
```

#### `iec_model_sv_synch_src_id`

Purpose: iec_model_sv_synch_src_id

```csharp
// C: int iec_model_sv_synch_src_id(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_synch_src_id
Native.iec_model_sv_synch_src_id(...);
```

#### `iec_model_sv_rate_count`

Purpose: iec_model_sv_rate_count

```csharp
// C: int iec_model_sv_rate_count(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_rate_count
Native.iec_model_sv_rate_count(...);
```

#### `iec_model_sv_rate_at`

Purpose: iec_model_sv_rate_at

```csharp
// C: int iec_model_sv_rate_at(const IecModel *model, int index, uint32_t *rate, int *kind);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sv_rate_at
Native.iec_model_sv_rate_at(...);
```

#### `iec_model_cb_setting`

Purpose: iec_model_cb_setting

```csharp
// C: int iec_model_cb_setting(const IecModel *model, int kind);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_cb_setting
Native.iec_model_cb_setting(...);
```

#### `iec_model_physconn`

Purpose: iec_model_physconn

```csharp
// C: int iec_model_physconn(const IecModel *model, char *type, size_t tcap, char *plug, size_t pcap, char *cable, size_t ccap, char *port, size_t ocap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_physconn
Native.iec_model_physconn(...);
```

#### `iec_report_clients`

Purpose: iec_report_clients

```csharp
// C: int iec_report_clients(const IecModel *model, int index, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_clients
Native.iec_report_clients(...);
```

#### `iec_goose_ied_names`

Purpose: iec_goose_ied_names

```csharp
// C: int iec_goose_ied_names(const IecModel *model, int index, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_ied_names
Native.iec_goose_ied_names(...);
```

#### `iec_sv_ied_names`

Purpose: iec_sv_ied_names

```csharp
// C: int iec_sv_ied_names(const IecModel *model, int index, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_ied_names
Native.iec_sv_ied_names(...);
```

#### `iec_sv_sub_count`

Purpose: iec_sv_sub_count

```csharp
// C: int iec_sv_sub_count(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_sub_count
Native.iec_sv_sub_count(...);
```

#### `iec_sv_sub_at`

Purpose: iec_sv_sub_at

```csharp
// C: int iec_sv_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_sub_at
Native.iec_sv_sub_at(...);
```

#### `iec_model_edition`

Purpose: iec_model_edition

```csharp
// C: int iec_model_edition(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_edition
Native.iec_model_edition(...);
```

#### `iec_model_set_edition`

Purpose: iec_model_set_edition

```csharp
// C: int iec_model_set_edition(IecModel *model, int edition);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_set_edition
Native.iec_model_set_edition(...);
```

#### `iec_model_edition_has`

Purpose: iec_model_edition_has

```csharp
// C: int iec_model_edition_has(const IecModel *model, int feat);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_edition_has
Native.iec_model_edition_has(...);
```

#### `iec_model_scl_ns_version`

Purpose: iec_model_scl_ns_version

```csharp
// C: const char *iec_model_scl_ns_version(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_scl_ns_version
Native.iec_model_scl_ns_version(...);
```

#### `iec_model_scl_ns_revision`

Purpose: iec_model_scl_ns_revision

```csharp
// C: const char *iec_model_scl_ns_revision(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_scl_ns_revision
Native.iec_model_scl_ns_revision(...);
```

#### `iec_model_scl_ns_release`

Purpose: iec_model_scl_ns_release

```csharp
// C: const char *iec_model_scl_ns_release(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_scl_ns_release
Native.iec_model_scl_ns_release(...);
```

#### `iec_model_scl_release`

Purpose: iec_model_scl_release

```csharp
// C: const char *iec_model_scl_release(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_scl_release
Native.iec_model_scl_release(...);
```

#### `iec_model_header_id`

Purpose: iec_model_header_id

```csharp
// C: const char *iec_model_header_id(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_header_id
Native.iec_model_header_id(...);
```

#### `iec_node_set_int64`

Purpose: iec_node_set_int64

```csharp
// C: int iec_node_set_int64(IecNode *node, int64_t value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_int64
Native.iec_node_set_int64(...);
```

#### `iec_node_get_int64`

Purpose: iec_node_get_int64

```csharp
// C: int iec_node_get_int64(const IecNode *node, int64_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_int64
Native.iec_node_get_int64(...);
```

#### `iec_node_set_uint`

Purpose: iec_node_set_uint

```csharp
// C: int iec_node_set_uint(IecNode *node, uint32_t value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_uint
Native.iec_node_set_uint(...);
```

#### `iec_node_get_uint`

Purpose: iec_node_get_uint

```csharp
// C: int iec_node_get_uint(const IecNode *node, uint32_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_uint
Native.iec_node_get_uint(...);
```

#### `iec_node_set_uint64`

Purpose: iec_node_set_uint64

```csharp
// C: int iec_node_set_uint64(IecNode *node, uint64_t value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_uint64
Native.iec_node_set_uint64(...);
```

#### `iec_node_get_uint64`

Purpose: iec_node_get_uint64

```csharp
// C: int iec_node_get_uint64(const IecNode *node, uint64_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_uint64
Native.iec_node_get_uint64(...);
```

#### `iec_node_set_double`

Purpose: iec_node_set_double

```csharp
// C: int iec_node_set_double(IecNode *node, double value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_double
Native.iec_node_set_double(...);
```

#### `iec_node_get_double`

Purpose: iec_node_get_double

```csharp
// C: int iec_node_get_double(const IecNode *node, double *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_double
Native.iec_node_get_double(...);
```

#### `iec_node_set_utf8`

Purpose: iec_node_set_utf8

```csharp
// C: int iec_node_set_utf8(IecNode *node, const char *text);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_utf8
Native.iec_node_set_utf8(...);
```

#### `iec_node_get_utf8`

Purpose: iec_node_get_utf8

```csharp
// C: int iec_node_get_utf8(const IecNode *node, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_utf8
Native.iec_node_get_utf8(...);
```

#### `iec_node_set_btime`

Purpose: iec_node_set_btime

```csharp
// C: int iec_node_set_btime(IecNode *node, const uint8_t btime[6]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_set_btime
Native.iec_node_set_btime(...);
```

#### `iec_node_get_btime`

Purpose: iec_node_get_btime

```csharp
// C: int iec_node_get_btime(const IecNode *node, uint8_t btime[6]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_get_btime
Native.iec_node_get_btime(...);
```

#### `iec_node_substitute_float`

Purpose: iec_node_substitute_float

```csharp
// C: int iec_node_substitute_float(IecNode *node, int enabled, float value, uint16_t quality);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_substitute_float
Native.iec_node_substitute_float(...);
```

#### `iec_node_substitute_vis`

Purpose: iec_node_substitute_vis

```csharp
// C: int iec_node_substitute_vis(IecNode *node, int enabled, const char *text, uint16_t quality);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_substitute_vis
Native.iec_node_substitute_vis(...);
```

#### `iec_node_substitute_uint`

Purpose: iec_node_substitute_uint

```csharp
// C: int iec_node_substitute_uint(IecNode *node, int enabled, uint32_t value, uint16_t quality);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_substitute_uint
Native.iec_node_substitute_uint(...);
```

#### `iec_node_sub_on`

Purpose: iec_node_sub_on

```csharp
// C: int iec_node_sub_on(const IecNode *node);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_sub_on
Native.iec_node_sub_on(...);
```

#### `iec_node_sub_quality`

Purpose: iec_node_sub_quality

```csharp
// C: int iec_node_sub_quality(const IecNode *node, uint16_t *quality);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_sub_quality
Native.iec_node_sub_quality(...);
```

#### `iec_node_saddr`

Purpose: iec_node_saddr

```csharp
// C: const char *iec_node_saddr(const IecNode *node);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_node_saddr
Native.iec_node_saddr(...);
```

#### `iec_model_sim_active`

Purpose: iec_model_sim_active

```csharp
// C: int iec_model_sim_active(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_sim_active
Native.iec_model_sim_active(...);
```

#### `iec_watch_refresh`

Purpose: iec_watch_refresh

```csharp
// C: void iec_watch_refresh(IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_watch_refresh
Native.iec_watch_refresh(...);
```

#### `iec_control_select_value`

Purpose: iec_control_select_value

```csharp
// C: int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_select_value
Native.iec_control_select_value(...);
```

#### `iec_control_count`

Purpose: iec_control_count

```csharp
// C: int iec_control_count(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_count
Native.iec_control_count(...);
```

#### `iec_control_ref`

Purpose: iec_control_ref

```csharp
// C: int iec_control_ref(const IecModel *model, int index, char *ref, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_ref
Native.iec_control_ref(...);
```

#### `iec_control_selected`

Purpose: iec_control_selected

```csharp
// C: int iec_control_selected(const IecModel *model, const char *ref, int *selected, uint32_t *owner);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_selected
Native.iec_control_selected(...);
```

#### `iec_control_remain_ms`

Purpose: iec_control_remain_ms

```csharp
// C: int iec_control_remain_ms(const IecModel *model, const char *ref);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_remain_ms
Native.iec_control_remain_ms(...);
```

#### `iec_control_timed`

Purpose: iec_control_timed

```csharp
// C: int iec_control_timed(const IecModel *model, const char *ref, int *pending);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_timed
Native.iec_control_timed(...);
```

#### `iec_control_oper_tm`

Purpose: iec_control_oper_tm

```csharp
// C: int iec_control_oper_tm(const IecModel *model, const char *ref, uint8_t oper_tm[8]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_oper_tm
Native.iec_control_oper_tm(...);
```

#### `iec_control_timed_remain_s`

Purpose: iec_control_timed_remain_s

```csharp
// C: int iec_control_timed_remain_s(const IecModel *model, const char *ref);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_timed_remain_s
Native.iec_control_timed_remain_s(...);
```

#### `iec_control_model`

Purpose: iec_control_model

```csharp
// C: int iec_control_model(const IecModel *model, const char *ref, int *ctl_model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_control_model
Native.iec_control_model(...);
```

#### `iec_model_ld_mod`

Purpose: iec_model_ld_mod

```csharp
// C: int iec_model_ld_mod(const IecModel *model, const char *domain);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ld_mod
Native.iec_model_ld_mod(...);
```

#### `iec_model_ld_health`

Purpose: iec_model_ld_health

```csharp
// C: int iec_model_ld_health(const IecModel *model, const char *domain);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_model_ld_health
Native.iec_model_ld_health(...);
```

#### `iec_sg_set_float`

Purpose: iec_sg_set_float

```csharp
// C: int iec_sg_set_float(IecModel *model, const char *ref, float value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_set_float
Native.iec_sg_set_float(...);
```

#### `iec_sg_set_vis`

Purpose: iec_sg_set_vis

```csharp
// C: int iec_sg_set_vis(IecModel *model, const char *ref, const char *text);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_set_vis
Native.iec_sg_set_vis(...);
```

#### `iec_sg_set_uint`

Purpose: iec_sg_set_uint

```csharp
// C: int iec_sg_set_uint(IecModel *model, const char *ref, uint32_t value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_set_uint
Native.iec_sg_set_uint(...);
```

#### `iec_sg_set_bitstr_bytes`

Purpose: iec_sg_set_bitstr_bytes

```csharp
// C: int iec_sg_set_bitstr_bytes(IecModel *model, const char *ref, const uint8_t *bytes, int bit_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_set_bitstr_bytes
Native.iec_sg_set_bitstr_bytes(...);
```

#### `iec_sg_get_int`

Purpose: iec_sg_get_int

```csharp
// C: int iec_sg_get_int(const IecModel *model, const char *ref, int32_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_int
Native.iec_sg_get_int(...);
```

#### `iec_sg_get_float`

Purpose: iec_sg_get_float

```csharp
// C: int iec_sg_get_float(const IecModel *model, const char *ref, float *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_float
Native.iec_sg_get_float(...);
```

#### `iec_sg_get_vis`

Purpose: iec_sg_get_vis

```csharp
// C: int iec_sg_get_vis(const IecModel *model, const char *ref, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_vis
Native.iec_sg_get_vis(...);
```

#### `iec_sg_get_uint`

Purpose: iec_sg_get_uint

```csharp
// C: int iec_sg_get_uint(const IecModel *model, const char *ref, uint32_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_uint
Native.iec_sg_get_uint(...);
```

#### `iec_sg_get_int64`

Purpose: iec_sg_get_int64

```csharp
// C: int iec_sg_get_int64(const IecModel *model, const char *ref, int64_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_int64
Native.iec_sg_get_int64(...);
```

#### `iec_sg_get_uint64`

Purpose: iec_sg_get_uint64

```csharp
// C: int iec_sg_get_uint64(const IecModel *model, const char *ref, uint64_t *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_uint64
Native.iec_sg_get_uint64(...);
```

#### `iec_sg_get_double`

Purpose: iec_sg_get_double

```csharp
// C: int iec_sg_get_double(const IecModel *model, const char *ref, double *value);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_double
Native.iec_sg_get_double(...);
```

#### `iec_sg_get_utf8`

Purpose: iec_sg_get_utf8

```csharp
// C: int iec_sg_get_utf8(const IecModel *model, const char *ref, char *dst, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_utf8
Native.iec_sg_get_utf8(...);
```

#### `iec_sg_get_utc`

Purpose: iec_sg_get_utc

```csharp
// C: int iec_sg_get_utc(const IecModel *model, const char *ref, uint8_t utc[8]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_utc
Native.iec_sg_get_utc(...);
```

#### `iec_sg_get_octet`

Purpose: iec_sg_get_octet

```csharp
// C: int iec_sg_get_octet(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, size_t *out_n);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_octet
Native.iec_sg_get_octet(...);
```

#### `iec_sg_get_int128`

Purpose: iec_sg_get_int128

```csharp
// C: int iec_sg_get_int128(const IecModel *model, const char *ref, uint8_t be[16]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_int128
Native.iec_sg_get_int128(...);
```

#### `iec_sg_get_uint128`

Purpose: iec_sg_get_uint128

```csharp
// C: int iec_sg_get_uint128(const IecModel *model, const char *ref, uint8_t be[16]);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_uint128
Native.iec_sg_get_uint128(...);
```

#### `iec_sg_get_bitstr`

Purpose: iec_sg_get_bitstr

```csharp
// C: int iec_sg_get_bitstr(const IecModel *model, const char *ref, uint32_t *bits, int *bit_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_bitstr
Native.iec_sg_get_bitstr(...);
```

#### `iec_sg_get_bitstr_bytes`

Purpose: iec_sg_get_bitstr_bytes

```csharp
// C: int iec_sg_get_bitstr_bytes(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, int *bit_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sg_get_bitstr_bytes
Native.iec_sg_get_bitstr_bytes(...);
```

#### `iec_report_client_count`

Purpose: iec_report_client_count

```csharp
// C: int iec_report_client_count(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_client_count
Native.iec_report_client_count(...);
```

#### `iec_report_client_at`

Purpose: iec_report_client_at

```csharp
// C: int iec_report_client_at(const IecModel *model, int index, int i, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_client_at
Native.iec_report_client_at(...);
```

#### `iec_report_set_resv_excl`

Purpose: iec_report_set_resv_excl

```csharp
// C: int iec_report_set_resv_excl(IecModel *model, int index, int exclusive);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_set_resv_excl
Native.iec_report_set_resv_excl(...);
```

#### `iec_report_buf_cap`

Purpose: iec_report_buf_cap

```csharp
// C: int iec_report_buf_cap(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_buf_cap
Native.iec_report_buf_cap(...);
```

#### `iec_report_inclusion`

Purpose: iec_report_inclusion

```csharp
// C: int iec_report_inclusion(const uint8_t *pdu, size_t len, uint8_t *bits, size_t cap, int *nbits);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_inclusion
Native.iec_report_inclusion(...);
```

#### `iec_report_reason`

Purpose: iec_report_reason

```csharp
// C: int iec_report_reason(const uint8_t *pdu, size_t len, uint8_t *reason, size_t cap, int *nmem);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_report_reason
Native.iec_report_reason(...);
```

#### `iec_report_reasm`

Purpose: Append one report segment into the caller buffer

```csharp
// C: int iec_report_reasm(IecRptPdu *acc, uint8_t *data, size_t cap, size_t *data_len, const uint8_t *pdu, size_t len);
Native.iec_report_reasm(...);
```

#### `iec_goose_element`

Purpose: iec_goose_element

```csharp
// C: int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member, int *index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_element
Native.iec_goose_element(...);
```

#### `iec_goose_sub_count`

Purpose: iec_goose_sub_count

```csharp
// C: int iec_goose_sub_count(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_sub_count
Native.iec_goose_sub_count(...);
```

#### `iec_goose_sub_at`

Purpose: iec_goose_sub_at

```csharp
// C: int iec_goose_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_sub_at
Native.iec_goose_sub_at(...);
```

#### `iec_sv_ref`

Purpose: iec_sv_ref

```csharp
// C: int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_ref
Native.iec_sv_ref(...);
```

#### `iec_sv_element`

Purpose: iec_sv_element

```csharp
// C: int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_element
Native.iec_sv_element(...);
```

#### `iec_sv_set_opt`

Purpose: iec_sv_set_opt

```csharp
// C: int iec_sv_set_opt(IecModel *model, int index, uint32_t opt);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_set_opt
Native.iec_sv_set_opt(...);
```

#### `iec_sv_set_qinq`

Purpose: iec_sv_set_qinq

```csharp
// C: int iec_sv_set_qinq(IecModel *model, int index, uint16_t outer);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_set_qinq
Native.iec_sv_set_qinq(...);
```

#### `iec_goose_set_qinq`

Purpose: iec_goose_set_qinq

```csharp
// C: int iec_goose_set_qinq(IecModel *model, int index, uint16_t outer);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_set_qinq
Native.iec_goose_set_qinq(...);
```

#### `iec_sv_qinq`

Purpose: iec_sv_qinq

```csharp
// C: int iec_sv_qinq(const IecModel *model, int index, uint16_t *outer);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_qinq
Native.iec_sv_qinq(...);
```

#### `iec_goose_qinq`

Purpose: iec_goose_qinq

```csharp
// C: int iec_goose_qinq(const IecModel *model, int index, uint16_t *outer);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_qinq
Native.iec_goose_qinq(...);
```

#### `iec_goose_fixed`

Purpose: iec_goose_fixed

```csharp
// C: int iec_goose_fixed(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_goose_fixed
Native.iec_goose_fixed(...);
```

#### `iec_sv_fixed`

Purpose: iec_sv_fixed

```csharp
// C: int iec_sv_fixed(const IecModel *model, int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_sv_fixed
Native.iec_sv_fixed(...);
```

#### `iec_log_vars`

Purpose: iec_log_vars

```csharp
// C: int iec_log_vars(const IecModel *model, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_log_vars
Native.iec_log_vars(...);
```

#### `iec_log_after`

Purpose: iec_log_after

```csharp
// C: int iec_log_after(const IecModel *model, const char *name, const uint8_t *entry, size_t n, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_log_after
Native.iec_log_after(...);
```

#### `iec_log_by_time`

Purpose: iec_log_by_time

```csharp
// C: int iec_log_by_time(const IecModel *model, const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_log_by_time
Native.iec_log_by_time(...);
```

#### `iec_log_names`

Purpose: iec_log_names

```csharp
// C: int iec_log_names(const IecModel *model, char *buf, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_log_names
Native.iec_log_names(...);
```

#### `iec_file_count`

Purpose: iec_file_count

```csharp
// C: int iec_file_count(const IecModel *model);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_file_count
Native.iec_file_count(...);
```

#### `iec_file_name`

Purpose: iec_file_name

```csharp
// C: int iec_file_name(const IecModel *model, int index, char *name, size_t cap);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_file_name
Native.iec_file_name(...);
```

#### `iec_file_attr`

Purpose: iec_file_attr

```csharp
// C: int iec_file_attr(const IecModel *model, const char *name, uint32_t *size, uint32_t *mtime);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_file_attr
Native.iec_file_attr(...);
```

#### `iec_file_obtain`

Purpose: iec_file_obtain

```csharp
// C: int iec_file_obtain(IecModel *model, const char *source, const char *dest);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_file_obtain
Native.iec_file_obtain(...);
```

#### `iec_model_set_file_chunk`

Purpose: Set the FileRead chunk limit; 0 restores 4096.

```csharp
// C: int iec_model_set_file_chunk(IecModel *model, size_t n);
Native.iec_model_set_file_chunk(...);
```

#### `iec_model_file_chunk`

Purpose: Current FileRead chunk length. A NULL model returns 4096.

```csharp
// C: size_t iec_model_file_chunk(const IecModel *model);
Native.iec_model_file_chunk(...);
```

#### `iec_model_set_obtain_queue`

Purpose: Whether ObtainFile queues when busy. Default off; a busy request still returns DENIED.

```csharp
// C: int iec_model_set_obtain_queue(IecModel *model, int on);
Native.iec_model_set_obtain_queue(...);
```

#### `iec_model_obtain_queue`

Purpose: Whether ObtainFile queueing is on.

```csharp
// C: int iec_model_obtain_queue(const IecModel *model);
Native.iec_model_obtain_queue(...);
```

#### `iec_server_abort`

Purpose: iec_server_abort

```csharp
// C: int iec_server_abort(IecServer *server, uint32_t conn_id);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_server_abort
Native.iec_server_abort(...);
```

#### `iec_client_set_edition`

Purpose: iec_client_set_edition

```csharp
// C: int iec_client_set_edition(IecClient *client, int edition);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_set_edition
Native.iec_client_set_edition(...);
```

#### `iec_client_edition`

Purpose: iec_client_edition

```csharp
// C: int iec_client_edition(const IecClient *client);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_edition
Native.iec_client_edition(...);
```

#### `iec_client_edition_name`

Purpose: iec_client_edition_name

```csharp
// C: const char *iec_client_edition_name(const IecClient *client);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_edition_name
Native.iec_client_edition_name(...);
```

#### `iec_client_read_alt`

Purpose: iec_client_read_alt

```csharp
// C: int iec_client_read_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, uint8_t *dst, size_t cap, size_t *out_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_read_alt
Native.iec_client_read_alt(...);
```

#### `iec_client_write_alt`

Purpose: iec_client_write_alt

```csharp
// C: int iec_client_write_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp, const uint8_t *val, size_t n);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_write_alt
Native.iec_client_write_alt(...);
```

#### `iec_client_parse_report`

Purpose: iec_client_parse_report

```csharp
// C: int iec_client_parse_report(IecClient *client, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_parse_report
Native.iec_client_parse_report(...);
```

#### `iec_client_write_control_cmd`

Purpose: iec_client_write_control_cmd

```csharp
// C: int iec_client_write_control_cmd(IecClient *client, const char *domain, const char *item, const IecCtlCmd *cmd);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_write_control_cmd
Native.iec_client_write_control_cmd(...);
```

#### `iec_client_report_intgpd`

Purpose: iec_client_report_intgpd

```csharp
// C: int iec_client_report_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_report_intgpd
Native.iec_client_report_intgpd(...);
```

#### `iec_client_report_datset`

Purpose: iec_client_report_datset

```csharp
// C: int iec_client_report_datset(IecClient *client, const char *domain, const char *item, const char *datset);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_report_datset
Native.iec_client_report_datset(...);
```

#### `iec_client_gocb_maxtime`

Purpose: iec_client_gocb_maxtime

```csharp
// C: int iec_client_gocb_maxtime(IecClient *client, const char *domain, const char *item, uint32_t ms);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_gocb_maxtime
Native.iec_client_gocb_maxtime(...);
```

#### `iec_client_gocb_datset`

Purpose: iec_client_gocb_datset

```csharp
// C: int iec_client_gocb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_gocb_datset
Native.iec_client_gocb_datset(...);
```

#### `iec_client_svcb_smpmod`

Purpose: iec_client_svcb_smpmod

```csharp
// C: int iec_client_svcb_smpmod(IecClient *client, const char *domain, const char *item, uint32_t mod);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_smpmod
Native.iec_client_svcb_smpmod(...);
```

#### `iec_client_svcb_smpsynch`

Purpose: iec_client_svcb_smpsynch

```csharp
// C: int iec_client_svcb_smpsynch(IecClient *client, const char *domain, const char *item, uint32_t synch);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_smpsynch
Native.iec_client_svcb_smpsynch(...);
```

#### `iec_client_svcb_noasdu`

Purpose: iec_client_svcb_noasdu

```csharp
// C: int iec_client_svcb_noasdu(IecClient *client, const char *domain, const char *item, uint32_t n);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_noasdu
Native.iec_client_svcb_noasdu(...);
```

#### `iec_client_svcb_optflds`

Purpose: iec_client_svcb_optflds

```csharp
// C: int iec_client_svcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_optflds
Native.iec_client_svcb_optflds(...);
```

#### `iec_client_svcb_fixed`

Purpose: iec_client_svcb_fixed

```csharp
// C: int iec_client_svcb_fixed(IecClient *client, const char *domain, const char *item, int enable);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_fixed
Native.iec_client_svcb_fixed(...);
```

#### `iec_client_svcb_datset`

Purpose: iec_client_svcb_datset

```csharp
// C: int iec_client_svcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_svcb_datset
Native.iec_client_svcb_datset(...);
```

#### `iec_client_lcb_intgpd`

Purpose: iec_client_lcb_intgpd

```csharp
// C: int iec_client_lcb_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_lcb_intgpd
Native.iec_client_lcb_intgpd(...);
```

#### `iec_client_lcb_buftm`

Purpose: iec_client_lcb_buftm

```csharp
// C: int iec_client_lcb_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_lcb_buftm
Native.iec_client_lcb_buftm(...);
```

#### `iec_client_cb_reserved`

Purpose: iec_client_cb_reserved

```csharp
// C: int iec_client_cb_reserved(IecClient *client, const char *domain, const char *item, int32_t *resv_tms);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_cb_reserved
Native.iec_client_cb_reserved(...);
```

#### `iec_client_read_phyaddr`

Purpose: iec_client_read_phyaddr

```csharp
// C: int iec_client_read_phyaddr(IecClient *client, const char *domain, const char *item, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_read_phyaddr
Native.iec_client_read_phyaddr(...);
```

#### `iec_client_write_phyaddr`

Purpose: iec_client_write_phyaddr

```csharp
// C: int iec_client_write_phyaddr(IecClient *client, const char *domain, const char *item, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_write_phyaddr
Native.iec_client_write_phyaddr(...);
```

#### `iec_client_log_vars`

Purpose: iec_client_log_vars

```csharp
// C: int iec_client_log_vars(IecClient *client, const char *journal, uint8_t *dst, size_t cap, size_t *out_len);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_client_log_vars
Native.iec_client_log_vars(...);
```

#### `iec_edition_ns`

Purpose: iec_edition_ns

```csharp
// C: const char *iec_edition_ns(int edition);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_ns
Native.iec_edition_ns(...);
```

#### `iec_edition_from_scl`

Purpose: iec_edition_from_scl

```csharp
// C: int iec_edition_from_scl(const char *version, const char *revision, const char *release);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_from_scl
Native.iec_edition_from_scl(...);
```

#### `iec_edition_allows`

Purpose: iec_edition_allows

```csharp
// C: int iec_edition_allows(int edition, int need);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_allows
Native.iec_edition_allows(...);
```

#### `iec_edition_has`

Purpose: iec_edition_has

```csharp
// C: int iec_edition_has(int edition, int feat);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_has
Native.iec_edition_has(...);
```

#### `iec_edition_feat_name`

Purpose: iec_edition_feat_name

```csharp
// C: const char *iec_edition_feat_name(int feat);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_feat_name
Native.iec_edition_feat_name(...);
```

#### `iec_edition_features`

Purpose: iec_edition_features

```csharp
// C: const char *iec_edition_features(int edition);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_features
Native.iec_edition_features(...);
```

#### `iec_edition_count`

Purpose: iec_edition_count

```csharp
// C: int iec_edition_count(void);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_count
Native.iec_edition_count(...);
```

#### `iec_edition_at`

Purpose: iec_edition_at

```csharp
// C: int iec_edition_at(int index);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_at
Native.iec_edition_at(...);
```

#### `iec_edition_names`

Purpose: iec_edition_names

```csharp
// C: const char *iec_edition_names(void);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_names
Native.iec_edition_names(...);
```

#### `iec_edition_backward_ok`

Purpose: iec_edition_backward_ok

```csharp
// C: int iec_edition_backward_ok(void);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_backward_ok
Native.iec_edition_backward_ok(...);
```

#### `iec_edition_mms_superset`

Purpose: iec_edition_mms_superset

```csharp
// C: int iec_edition_mms_superset(int newer, int older);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_mms_superset
Native.iec_edition_mms_superset(...);
```

#### `iec_edition_wire_compat`

Purpose: iec_edition_wire_compat

```csharp
// C: int iec_edition_wire_compat(int a, int b);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_edition_wire_compat
Native.iec_edition_wire_compat(...);
```

#### `iec_eth_apdu_qinq`

Purpose: iec_eth_apdu_qinq

```csharp
// C: size_t iec_eth_apdu_qinq(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan, uint8_t prio, uint16_t vlan_id, uint16_t vlan_outer, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);
[DllImport("iec61850", CallingConvention = CallingConvention.Cdecl)]
// see Program.cs Native.iec_eth_apdu_qinq
Native.iec_eth_apdu_qinq(...);
```

