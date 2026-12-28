# Java calls to every public API

[Language](../../README.md) · [中文](README.md) | **English**

JDK 17 incubator foreign. Bind every `iec_*` in `Native.java` with `down(linker, "iec_xxx", MethodType, FunctionDescriptor)`; **names match C**. Handles are `MemoryAddress`; `int *` uses a 4-byte `MemorySegment`; strings use `CLinker.toCString` / `toJavaString`.

Parameters: [API index](../../docs/en/api-index.md). Enums and structs: [Types](../../docs/en/types.md). Return 0 on success, a negative value on failure. ConfirmedError and DataAccessError map to IEC_ERR_*; see error codes in the types document.

[Back to main README](../../README.en.md#how-each-language-calls-the-library)

## Build and run

```text
javac --add-modules jdk.incubator.foreign -encoding UTF-8 -d wrappers/java/out wrappers/java/src/iec61850/*.java
java --enable-native-access=ALL-UNNAMED --add-modules jdk.incubator.foreign -cp wrappers/java/out iec61850.Demo tests/demo.icd
```

## Shared variables

```java
try (Model model = new Model(); Server server = new Server(model); Client client = new Client()) {
    Node node = model.find("DEMOLD0/GGIO1.Ind1.stVal");
    MemoryAddress m = model.handle(); // if not yet public, expose it on Model
}
```

## All API calls, grouped by communication role

### Library info, diagnostic log, time

#### `iec_set_log_hook`

Purpose: Install the diagnostic log hook; if fn is empty the library stops reporting

```java
// Purpose: Install the diagnostic log hook; if fn is empty the library stops reporting
// C: __declspec(dllexport)
#elif defined(_WIN32) && defined(IEC61850_DLL)
#define IEC_API __declspec(dllimport)
#else
#define IEC_API
#endif

#define IEC_OK 0
/* Success. */
#define IEC_ERR -1
/* Unclassified failure. */
#define IEC_ERR_ARG -2
/* Argument is NULL or out of range. */
#define IEC_ERR_NOMEM -3
/* Out of memory. */
#define IEC_ERR_PARSE -4
/* SCL or a PDU cannot be parsed. */
#define IEC_ERR_NOT_FOUND -5
/* Object not found. */
#define IEC_ERR_TYPE -6
/* Data type mismatch. */
#define IEC_ERR_STATE -7
/* Current state does not allow the operation, for example encoding a report that is not enabled. */
#define IEC_ERR_TIMEOUT -8
/* Timeout. */
#define IEC_ERR_IO -9
/* Socket or file I/O failed. */
#define IEC_ERR_REJECT -10
/* Peer or control callback rejected. */

#define IEC_KA_IDLE 20
/* TCP keepalive idle seconds; default shared by IED and client. */
#define IEC_KA_INTVL 5
/* keepalive probe interval in seconds. */
#define IEC_KA_CNT 2
/* keepalive probe count. */

/* Tags/enums are split by layer: the same value (for example 0x83) has different names in GOOSE, SV, and MMS Data.
   Callers still only need #include "iec61850/iec61850.h"; a single layer header is also allowed. */
#include "comm/iec_asn.h"
#include "mms/iec_osi.h"
#include "mms/iec_mms.h"
#include "goose/iec_goose.h"
#include "sv/iec_sv.h"
#include "comm/iec_eth.h"
#include "acsi/iec_ctl.h"
#include "comm/iec_fc.h"
#include "comm/iec_kind.h"
#include "acsi/iec_rpt.h"

/* Opaque handles. Callers must not access internal fields. */
typedef struct IecModel IecModel;
typedef struct IecNode IecNode;
typedef struct IecServer IecServer;
typedef struct IecClient IecClient;

/* One control command. Whether bool or dbpos is valid is decided by the matching *_valid. */
typedef struct IecCtlCmd {
  int service;           /* IEC_CTL_SELECT, OPERATE, or CANCEL. */
  int test;              /* Non-zero: test; does not change process state. */
  int bool_valid;        /* Non-zero: ctlVal is Boolean. */
  int bool_value;        /* Boolean control value. */
  int dbpos_valid;       /* Non-zero: ctlVal is double-point. */
  int dbpos;             /* Double-point: 2 on, 1 off. */
  uint8_t ctl_num;       /* Control sequence number ctlNum. */
  int or_cat;            /* origin.orCat, see IEC_ORCAT_*. */
  int or_len;            /* Valid byte count of orIdent. */
  uint8_t or_ident[64];  /* Command origin origin.orIdent, octets */
  uint8_t t[8];          /* Command time T */
  int check_valid;       /* Non-zero: Check is present. */
  uint32_t check_bits;   /* Check. bit0 synchrocheck, bit1 interlocking. The stack does not judge; it is left to IecCtlFn. */
  int oper_tm_valid;     /* Non-zero: TimeActivatedOperate; time is in oper_tm */
  uint8_t oper_tm[8];    /* Activation time, 8-byte UTC */
  uint32_t client_id;    /* Distinguishes the client that selected the object. */
  const char *ref;       /* Object reference, of the form domain/LN.DO. */
} IecCtlCmd;

/* GetBRCBValues / GetURCBValues. item is LN$BR$name or LN$RP$name. */
typedef struct IecRcbInfo {
  char rpt_id[512];    /* Report identifier RptID. Default may include the domain name */
  char datset[512];    /* Associated data set DatSet */
  int enabled;         /* Whether RptEna is enabled */
  int buffered;        /* Non-zero: buffered report BRCB */
  uint32_t conf_rev;   /* Configuration revision ConfRev */
  uint32_t buf_tm;     /* Buffer time BufTm, milliseconds */
  uint32_t intg_pd;    /* Integrity period IntgPd, milliseconds */
  uint32_t optflds;    /* Optional fields OptFlds bit string */
  uint32_t trgops;     /* Trigger options TrgOps bit string */
} IecRcbInfo;

/* GetGoCBValues. item is LN$GO$name. Includes DstAddress (PHYCOMADDR). */
typedef struct IecGoCbInfo {
  char go_id[256];     /* GOOSE application identifier GoID */
  char datset[512];    /* Associated data set name DatSet */
  int enabled;         /* Whether GoEna is publishing */
  int nds_com;         /* Needs commissioning NdsCom */
  uint32_t conf_rev;   /* Configuration revision ConfRev */
  uint32_t min_ms;     /* Minimum retransmission interval MinTime, milliseconds */
  uint32_t max_ms;     /* Heartbeat retransmission interval MaxTime, milliseconds */
  uint8_t mac[6];      /* Destination MAC */
  uint8_t prio;        /* VLAN priority */
  uint16_t vlan;       /* VLAN; 0 means omitted */
  uint16_t appid;      /* Application identifier APPID */
  int fixed_offs;      /* From edition 2.1: whether GOOSE integers use fixed-length encoding */
} IecGoCbInfo;

/* GetMSVCBValues. item is LN$MS$name. Includes DstAddress. */
typedef struct IecSvCbInfo {
  char sv_id[256];     /* Sample identifier MsvID / UsvID */
  char datset[512];    /* Associated data set name DatSet */
  int enabled;         /* Whether SvEna is publishing */
  uint32_t conf_rev;   /* Configuration revision ConfRev */
  uint32_t smp_rate;   /* Sample rate SmpRate; same field as SCL smpRate in this library */
  uint32_t smp_mod;    /* Sample mode SmpMod: 0 per cycle, 1 per second, 2 per second with no sync requirement */
  uint32_t smp_synch;  /* Sync identifier SmpSynch: 0 not synchronized, 1 local, 2 global */
  uint8_t mac[6];      /* Destination MAC; unicast USVCB is not a multicast address */
  uint8_t prio;        /* VLAN priority */
  uint16_t vlan;       /* VLAN id */
  uint16_t appid;      /* Application identifier APPID */
} IecSvCbInfo;

/* GetSGCBValues. item is always LN$SP$SGCB. */
typedef struct IecSgCbInfo {
  uint32_t num;        /* Number of setting groups NumOfSG */
  uint32_t act;        /* Current active group ActSG, starting at 1 */
  uint32_t edit;       /* Group being edited EditSG; 0 means none */
  uint8_t lact_tm[8];  /* UTC of the last active-group switch (LActTm) */
} IecSgCbInfo;

/* GetLCBValues. item is LN$LG$name. */
typedef struct IecLcbInfo {
  char datset[512];    /* Associated data set name DatSet */
  char log_ref[512];   /* Log reference LogRef */
  int enabled;         /* Whether LogEna is logging */
  uint32_t trgops;     /* Trigger options TrgOps */
  uint32_t intg_pd;    /* Integrity period IntgPd, milliseconds */
  uint32_t buf_tm;     /* Buffer time BufTm, milliseconds */
  uint32_t optflds;    /* Optional log-entry fields, 8 bits */
} IecLcbInfo;

/* Control callback. user is the pointer passed when the hook was installed; cmd is this command; the callback writes add_cause.
   Return non-zero to reject. */
typedef int (*IecCtlFn)(void *user, const IecCtlCmd *cmd, int *add_cause);
/* Called when GOOSE or sampled values emit one frame. user is the hook pointer; frame/len is the complete Ethernet frame. */
typedef void (*IecFrameFn)(void *user, const uint8_t *frame, size_t len);
/* Data-change callback. user is the hook pointer; node is the changed leaf; reason is a combination of IEC_TRG_*. */
typedef void (*IecDataFn)(void *user, IecNode *node, int reason);
/* Association established or torn down. connected non-zero means associated; client_id is the same number used in control. */
typedef void (*IecAssocFn)(void *user, uint32_t client_id, int connected);

/* Diagnostic log. The library itself does not write files or print to the console.
   Success/failure is still the function return value (IEC_OK / IEC_ERR_*); logs only give the caller runtime context.
   If the hook is empty, every record is dropped. The hook runs on the same thread that called the API.
   level is IEC_LOG_*; api is the C function name; file/line is the library source location; msg is the message. */
enum {
  IEC_LOG_ERROR = 1, /* Failure; matches a negative return */
  IEC_LOG_WARN = 2,  /* Recoverable, such as connection table full or timeout */
  IEC_LOG_INFO = 3,  /* Key steps such as loading the model, listen, association */
  IEC_LOG_DEBUG = 4  /* PDU-level detail; hot paths do not report this by default */
};
typedef void (*IecLogFn)(void *user, int level, const char *api, const char *file, int line, const char *msg);
/* Install the log hook. fn NULL means the library stops reporting. user is passed through to fn. */
IEC_API void iec_set_log_hook(IecLogFn fn, void *user);
down(linker, "iec_set_log_hook", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_set_log_level`

Purpose: Set the highest log level the library reports; default INFO

```java
// Purpose: Set the highest log level the library reports; default INFO
// C: void iec_set_log_level(int level);
down(linker, "iec_set_log_level", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_log_level`

Purpose: Read the current log level

```java
// Purpose: Read the current log level
// C: int iec_log_level(void);
down(linker, "iec_log_level", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_log_level_name`

Purpose: Map a log-level number to a short name

```java
// Purpose: Map a log-level number to a short name
// C: const char * iec_log_level_name(int level);
down(linker, "iec_log_level_name", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_version`

Purpose: Return the library version as a static string; do not free it

```java
// Purpose: Return the library version as a static string; do not free it
// C: const char * iec_version(void);
// Already wrapped: model.version()
down(linker, "iec_version", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_comm_profiles`

Purpose: List the 8-1 communication profiles this library implements

```java
// Purpose: List the 8-1 communication profiles this library implements
// C: const char * iec_comm_profiles(void);
down(linker, "iec_comm_profiles", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_fc_name`

Purpose: Two-letter functional-constraint name, such as ST

```java
// Purpose: Two-letter functional-constraint name, such as ST
// C: const char * iec_fc_name(int fc);
down(linker, "iec_fc_name", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_kind_name`

Purpose: Short data-kind name, such as bool

```java
// Purpose: Short data-kind name, such as bool
// C: const char * iec_kind_name(int kind);
down(linker, "iec_kind_name", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_strerror`

Purpose: Map IEC_ERR_* to a short sentence

```java
// Purpose: Map IEC_ERR_* to a short sentence
// C: const char * iec_strerror(int err);
// Already wrapped: IecException message
down(linker, "iec_strerror", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_comm_ready`

Purpose: Bring-up self-check: edition table, short-name parse, key capability bits

```java
// Purpose: Bring-up self-check: edition table, short-name parse, key capability bits
// C: int iec_comm_ready(void);
down(linker, "iec_comm_ready", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_time_now`

Purpose: Write the current UTC into an 8-byte buffer

```java
// Purpose: Write the current UTC into an 8-byte buffer
// C: void iec_time_now(uint8_t utc[8]);
down(linker, "iec_time_now", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_time_from_unix`

Purpose: Build an 8-byte UTC from Unix seconds and microseconds

```java
// Purpose: Build an 8-byte UTC from Unix seconds and microseconds
// C: void iec_time_from_unix(uint32_t seconds, uint32_t usec, int not_sync, uint8_t utc[8]);
down(linker, "iec_time_from_unix", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_time_to_unix`

Purpose: Take Unix seconds from an 8-byte UTC

```java
// Purpose: Take Unix seconds from an 8-byte UTC
// C: uint32_t iec_time_to_unix(const uint8_t utc[8]);
down(linker, "iec_time_to_unix", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_time_set_quality`

Purpose: Write UTC byte 8 time quality (leap second, fault, unsynchronized, accuracy)

```java
// Purpose: Write UTC byte 8 time quality (leap second, fault, unsynchronized, accuracy)
// C: void iec_time_set_quality(uint8_t utc[8], int leap_known, int clock_fail, int not_sync, int accuracy);
down(linker, "iec_time_set_quality", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_mono_ms`

Purpose: Monotonic milliseconds for timeouts and retransmission; wraps around

```java
// Purpose: Monotonic milliseconds for timeouts and retransmission; wraps around
// C: uint32_t iec_mono_ms(void);
down(linker, "iec_mono_ms", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### Model / SCL

#### `iec_model_create`

Purpose: Create an empty model; returns NULL on failure

```java
// Purpose: Create an empty model; returns NULL on failure
// C: IecModel * iec_model_create(void);
// Already wrapped: new Model()
down(linker, "iec_model_create", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_destroy`

Purpose: Free the model and the report buffers, logs, and file copies it owns

```java
// Purpose: Free the model and the report buffers, logs, and file copies it owns
// C: void iec_model_destroy(IecModel *model);
// Already wrapped: model.close()
down(linker, "iec_model_destroy", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_load_file`

Purpose: Load a model from an SCL file. Loads only the first IED.

```java
// Purpose: Load a model from an SCL file. Loads only the first IED.
// C: int iec_model_load_file(IecModel *model, const char *path);
// Already wrapped: model.loadFile(path)
down(linker, "iec_model_load_file", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_load_memory`

Purpose: Load a model from SCL text in memory

```java
// Purpose: Load a model from SCL text in memory
// C: int iec_model_load_memory(IecModel *model, const char *xml, size_t len);
down(linker, "iec_model_load_memory", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_domain_count`

Purpose: Number of logical devices (MMS domain count)

```java
// Purpose: Number of logical devices (MMS domain count)
// C: int iec_model_domain_count(const IecModel *model);
// Already wrapped: model.domainCount()
down(linker, "iec_model_domain_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_domain_name`

Purpose: MMS domain name at index, starting at 0

```java
// Purpose: MMS domain name at index, starting at 0
// C: const char * iec_model_domain_name(const IecModel *model, int index);
// Already wrapped: model.domainName(i)
down(linker, "iec_model_domain_name", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_ln_count`

Purpose: Number of logical nodes under the named logical device

```java
// Purpose: Number of logical nodes under the named logical device
// C: int iec_model_ln_count(const IecModel *model, const char *domain);
// Already wrapped: model.lnCount(domain)
down(linker, "iec_model_ln_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_ln_at`

Purpose: Logical node at index, starting at 0

```java
// Purpose: Logical node at index, starting at 0
// C: IecNode * iec_model_ln_at(IecModel *model, const char *domain, int index);
// Already wrapped: model.lnAt(domain, i)
down(linker, "iec_model_ln_at", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_dataset_count`

Purpose: Number of data sets under the named logical device. Returns 0 if GetDirectory is not enabled

```java
// Purpose: Number of data sets under the named logical device. Returns 0 if GetDirectory is not enabled
// C: int iec_model_dataset_count(const IecModel *model, const char *domain);
// Already wrapped: model.datasetCount(domain)
down(linker, "iec_model_dataset_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_dataset_item`

Purpose: MMS name LN$name of the data set at index

```java
// Purpose: MMS name LN$name of the data set at index
// C: int iec_model_dataset_item(const IecModel *model, const char *domain, int index, char *item, size_t cap);
// Already wrapped: model.datasetItem(domain, i)
down(linker, "iec_model_dataset_item", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_dataset_member_count`

Purpose: Number of data-set members

```java
// Purpose: Number of data-set members
// C: int iec_model_dataset_member_count(const IecModel *model, const char *domain, const char *item);
// Already wrapped: model.datasetMemberCount(domain, item)
down(linker, "iec_model_dataset_member_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_dataset_member_at`

Purpose: Data-set member node at index

```java
// Purpose: Data-set member node at index
// C: IecNode * iec_model_dataset_member_at(IecModel *model, const char *domain, const char *item, int index);
// Already wrapped: model.datasetMemberAt(domain, item, i)
down(linker, "iec_model_dataset_member_at", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_dataset_dynamic`

Purpose: Non-zero means a deletable data set created by CreateDataSet

```java
// Purpose: Non-zero means a deletable data set created by CreateDataSet
// C: int iec_model_dataset_dynamic(const IecModel *model, const char *domain, const char *item);
// Already wrapped: model.datasetDynamic(domain, item)
down(linker, "iec_model_dataset_dynamic", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_dataset_create`

Purpose: IED-side CreateDataSet

```java
// Purpose: IED-side CreateDataSet
// C: int iec_model_dataset_create(IecModel *model, const char *domain, const char *item, const char *const *members, int nmem);
// Already wrapped: model.datasetCreate(domain, item, members)
down(linker, "iec_model_dataset_create", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_model_dataset_delete`

Purpose: IED-side DeleteDataSet

```java
// Purpose: IED-side DeleteDataSet
// C: int iec_model_dataset_delete(IecModel *model, const char *domain, const char *item);
// Already wrapped: model.datasetDelete(domain, item)
down(linker, "iec_model_dataset_delete", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_model_dataset_modify`

Purpose: IED-side change of members of a preconfigured data set

```java
// Purpose: IED-side change of members of a preconfigured data set
// C: int iec_model_dataset_modify(IecModel *model, const char *domain, const char *item, const char *const *members, int nmem);
// Already wrapped: model.datasetModify(domain, item, members)
down(linker, "iec_model_dataset_modify", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_model_dataset_read`

Purpose: IED-side GetDataSetValues

```java
// C: int iec_model_dataset_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
// Already wrapped: model.datasetRead(domain, item, dst)
down(linker, "iec_model_dataset_read", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_model_dataset_write`

Purpose: IED-side SetDataSetValues. The Data count must equal the member count.

```java
// C: int iec_model_dataset_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
// Already wrapped: model.datasetWrite(domain, item, values)
```

#### `iec_model_names`

Purpose: IED-side GetNameList

```java
down(linker, "iec_model_names", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
// Already wrapped: model.names(domain, nameClass)
```

#### `iec_model_read_all`

Purpose: IED-side GetAllDataValues

```java
down(linker, "iec_model_read_all", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
// Already wrapped: model.readAll(domain, ln, dst)
```

#### `iec_model_identify`

Purpose: IED-side Identify

```java
down(linker, "iec_model_identify", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
// Already wrapped: model.identify()
```

#### `iec_model_status`

Purpose: IED-side GetServerStatus

```java
down(linker, "iec_model_status", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
// Already wrapped: model.status()
```

#### `iec_goose_ref`

Purpose: IED-side GetGoReference

```java
down(linker, "iec_goose_ref", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
// Already wrapped: model.gooseRef(domain, gocb, 0)
```

#### `iec_model_find`

Purpose: Find a node by ref (domain/LN.DO.DA)

```java
// Purpose: Find a node by ref (domain/LN.DO.DA)
// C: IecNode * iec_model_find(IecModel *model, const char *ref);
// Already wrapped: model.find(ref)
down(linker, "iec_model_find", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_lookup_mms`

Purpose: Find a node by MMS object name LN$FC$DO$DA

```java
// Purpose: Find a node by MMS object name LN$FC$DO$DA
// C: int iec_model_lookup_mms(...); if the fc buffer is too small, returns IEC_ERR_ARG and does not truncate.
down(linker, "iec_model_lookup_mms", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_ied_name`

Purpose: Read the SCL IED name; empty string if no model is loaded

```java
// Purpose: Read the SCL IED name; empty string if no model is loaded
// C: const char * iec_model_ied_name(const IecModel *model);
down(linker, "iec_model_ied_name", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_ap_name`

Purpose: Read the SCL AccessPoint name; empty string if no model is loaded

```java
// Purpose: Read the SCL AccessPoint name; empty string if no model is loaded
// C: const char * iec_model_ap_name(const IecModel *model);
down(linker, "iec_model_ap_name", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_scl_edition`

Purpose: Read the communication edition inferred from the SCL schema

```java
// Purpose: Read the communication edition inferred from the SCL schema
// C: int iec_model_scl_edition(const IecModel *model);
down(linker, "iec_model_scl_edition", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_edition_name`

Purpose: Map an IEC_EDITION_* number to the short name Ed1/Ed2/Ed2.1/Ed2.2

```java
// Purpose: Map an IEC_EDITION_* number to the short name Ed1/Ed2/Ed2.1/Ed2.2
// C: const char *iec_edition_name(int edition);
down(linker, "iec_edition_name", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass `IEC_EDITION_2_1` (21) to `invokeExact`; the result is `"Ed2.1"`.

#### `iec_edition_from_name`

Purpose: Parse a short name into an IEC_EDITION_* number

```java
// Purpose: Parse a short name into an IEC_EDITION_* number
// C: int iec_edition_from_name(const char *name);
down(linker, "iec_edition_from_name", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass `"Ed2.1"`, `"2007B4"`, or `"latest"` to `invokeExact`. `iec_edition_latest` takes no arguments and returns 22; `iec_edition_backward_ok` returns 0.

#### `iec_model_set_edition_name`

Purpose: Override model communication behavior with a short name

```java
// Purpose: Override model communication behavior with a short name
// C: int iec_model_set_edition_name(IecModel *model, const char *name);
down(linker, "iec_model_set_edition_name", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle and `"Ed1"` / `"Ed2"` / `"Ed2.1"` to `invokeExact`.

#### `iec_client_set_edition_name`

Purpose: Name the peer IED edition with a short name; the stack is not backward compatible

```java
// Purpose: Name the peer IED edition with a short name; the stack is not backward compatible
// C: int iec_client_set_edition_name(IecClient *client, const char *name);
down(linker, "iec_client_set_edition_name", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_edition_has`

Purpose: Whether the peer edition has feat

```java
// Purpose: Whether the peer edition has feat
// C: int iec_client_edition_has(IecClient *client, int feat);
down(linker, "iec_client_edition_has", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_model_ld_beh`

Purpose: Read logical-device LLN0.Beh.stVal; default on

```java
// Purpose: Read logical-device LLN0.Beh.stVal; default on
// C: int iec_model_ld_beh(IecModel *model, const char *domain);
down(linker, "iec_model_ld_beh", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_model_ld_loc`

Purpose: Read LLN0.Loc.stVal: 1 local, 0 remote

```java
// Purpose: Read LLN0.Loc.stVal: 1 local, 0 remote
// C: int iec_model_ld_loc(IecModel *model, const char *domain);
down(linker, "iec_model_ld_loc", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_goose_set_fixed`

Purpose: GOOSE INTEGER fixed length: >0 force 4 bytes, 0 compact, <0 follow the edition

```java
// Purpose: GOOSE INTEGER fixed length: >0 force 4 bytes, 0 compact, <0 follow the edition
// C: int iec_goose_set_fixed(IecModel *model, int index, int enable);
down(linker, "iec_goose_set_fixed", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_set_fixed`

Purpose: SV INTEGER fixed length; same meaning as iec_goose_set_fixed

```java
// Purpose: SV INTEGER fixed length; same meaning as iec_goose_set_fixed
// C: int iec_sv_set_fixed(IecModel *model, int index, int enable);
down(linker, "iec_sv_set_fixed", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle and the edition short name to `invokeExact`.

#### `iec_model_scl_version`

Purpose: Read the Header document version, not the SCL schema

```java
// Purpose: Read the Header document version, not the SCL schema
// C: const char * iec_model_scl_version(const IecModel *model);
down(linker, "iec_model_scl_version", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_scl_revision`

Purpose: Read the Header document revision

```java
// Purpose: Read the Header document revision
// C: const char * iec_model_scl_revision(const IecModel *model);
down(linker, "iec_model_scl_revision", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_set_identify`

Purpose: Set the three MMS Identify strings for vendor, model, and revision. Each is at most 255; too long fails without truncating

```java
// Purpose: Set the three MMS Identify strings for vendor, model, and revision
// C: int iec_model_set_identify(IecModel *model, const char *vendor, const char *mdl, const char *revision);
down(linker, "iec_model_set_identify", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_set_data_hook`

Purpose: Callback on data change; empty fn cancels

```java
// Purpose: Callback on data change; empty fn cancels
// C: void iec_model_set_data_hook(IecModel *model, IecDataFn fn, void *user);
down(linker, "iec_model_set_data_hook", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_set_sim`

Purpose: Turn the GOOSE/SV simulation bit on or off

```java
// Purpose: Turn the GOOSE/SV simulation bit on or off
// C: void iec_model_set_sim(IecModel *model, int enable);
down(linker, "iec_model_set_sim", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_model_sim`

Purpose: Read the current simulation switch (does not consider whether the edition allows it)

```java
// Purpose: Read the current simulation switch (does not consider whether the edition allows it)
// C: int iec_model_sim(const IecModel *model);
down(linker, "iec_model_sim", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### Data nodes

#### `iec_node_name`

Purpose: Read the node short name

```java
// Purpose: Read the node short name
// C: const char * iec_node_name(const IecNode *node);
down(linker, "iec_node_name", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_kind`

Purpose: Read the node data kind

```java
// Purpose: Read the node data kind
// C: int iec_node_kind(const IecNode *node);
down(linker, "iec_node_kind", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_bit_len`

Purpose: Read leaf width: SCL bit count for integers, 64 for FLOAT64, bit count for bit strings

```java
// Purpose: Read leaf width
// C: int iec_node_bit_len(const IecNode *node);
down(linker, "iec_node_bit_len", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_vis_max`

Purpose: Read the maximum byte count of a visible string / Unicode

```java
// Purpose: Read the maximum byte count of a visible string / Unicode
// C: int iec_node_vis_max(const IecNode *node);
down(linker, "iec_node_vis_max", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_octet_max`

Purpose: Read the maximum octet byte count (64 for Octet64)

```java
// Purpose: Read the maximum octet byte count (64 for Octet64)
// C: int iec_node_octet_max(const IecNode *node);
down(linker, "iec_node_octet_max", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_fc`

Purpose: Read the two-letter functional constraint of the node

```java
// Purpose: Read the two-letter functional constraint of the node
// C: const char * iec_node_fc(const IecNode *node);
down(linker, "iec_node_fc", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_child`

Purpose: Get the first child node

```java
// Purpose: Get the first child node
// C: IecNode * iec_node_child(IecNode *node);
down(linker, "iec_node_child", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_child_count`

Purpose: Read the number of direct children

```java
// Purpose: Read the number of direct children
// C: int iec_node_child_count(const IecNode *node);
down(linker, "iec_node_child_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_child_at`

Purpose: Get the direct child at index, starting at 0

```java
// Purpose: Get the direct child at index, starting at 0
// C: IecNode * iec_node_child_at(IecNode *node, int index);
down(linker, "iec_node_child_at", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_child_named`

Purpose: Find a direct child by short name

```java
// Purpose: Find a direct child by short name
// C: IecNode * iec_node_child_named(IecNode *parent, const char *name);
down(linker, "iec_node_child_named", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_next`

Purpose: Get the next sibling node

```java
// Purpose: Get the next sibling node
// C: IecNode * iec_node_next(IecNode *node);
down(linker, "iec_node_next", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_parent`

Purpose: Get the parent node

```java
// Purpose: Get the parent node
// C: IecNode * iec_node_parent(IecNode *node);
down(linker, "iec_node_parent", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_obj_ref`

Purpose: Build domain/LN.DO.DA; inverse of iec_model_find

```java
// Purpose: Build domain/LN.DO.DA; inverse of iec_model_find
// C: int iec_node_obj_ref(IecNode *node, char *dst, size_t cap);
down(linker, "iec_node_obj_ref", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_mms_item`

Purpose: Build LN$FC$DO$DA for the MMS object name

```java
// Purpose: Build LN$FC$DO$DA for the MMS object name
// C: int iec_node_mms_item(const IecNode *node, char *item, size_t cap);
down(linker, "iec_node_mms_item", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_set_bool`

Purpose: Write a Boolean leaf

```java
// Purpose: Write a Boolean leaf
// C: int iec_node_set_bool(IecNode *node, int value);
// Already wrapped: node.setBool(true)
down(linker, "iec_node_set_bool", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_get_bool`

Purpose: Read a Boolean leaf

```java
// Purpose: Read a Boolean leaf
// C: int iec_node_get_bool(const IecNode *node, int *value);
// Already wrapped: node.getBool()
down(linker, "iec_node_get_bool", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_set_int`

Purpose: Write a signed-integer leaf

```java
// Purpose: Write a signed-integer leaf
// C: int iec_node_set_int(IecNode *node, int32_t value);
down(linker, "iec_node_set_int", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_get_int`

Purpose: Read a signed-integer leaf

```java
// Purpose: Read a signed-integer leaf
// C: int iec_node_get_int(const IecNode *node, int32_t *value);
down(linker, "iec_node_get_int", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_set_int128`

Purpose: Write an INT128 leaf; be is 16-byte big-endian two's complement

```java
// Purpose: Write an INT128 leaf; be is 16-byte big-endian two's complement
// C: int iec_node_set_int128(IecNode *node, const uint8_t be[16]);
down(linker, "iec_node_set_int128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_get_int128`

Purpose: Read an INT128 leaf; returns IEC_ERR_TYPE if not 128 bits

```java
// Purpose: Read an INT128 leaf; returns IEC_ERR_TYPE if not 128 bits
// C: int iec_node_get_int128(const IecNode *node, uint8_t be[16]);
down(linker, "iec_node_get_int128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_set_uint128`

Purpose: Write an INT128U leaf; be is 16-byte unsigned big-endian

```java
// Purpose: Write an INT128U leaf; be is 16-byte unsigned big-endian
// C: int iec_node_set_uint128(IecNode *node, const uint8_t be[16]);
down(linker, "iec_node_set_uint128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_get_uint128`

Purpose: Read an INT128U leaf; returns IEC_ERR_TYPE if not 128 bits

```java
// Purpose: Read an INT128U leaf; returns IEC_ERR_TYPE if not 128 bits
// C: int iec_node_get_uint128(const IecNode *node, uint8_t be[16]);
down(linker, "iec_node_get_uint128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_set_float`

Purpose: Write a float leaf

```java
// Purpose: Write a float leaf
// C: int iec_node_set_float(IecNode *node, float value);
// Already wrapped: node.setFloat(f)
down(linker, "iec_node_set_float", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_get_float`

Purpose: Read a float leaf

```java
// Purpose: Read a float leaf
// C: int iec_node_get_float(const IecNode *node, float *value);
// Already wrapped: node.getFloat()
down(linker, "iec_node_get_float", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_set_bitstr`

Purpose: Write a bit-string leaf; bit 0 is the first bit sent

```java
// Purpose: Write a bit-string leaf; bit 0 is the first bit sent
// C: int iec_node_set_bitstr(IecNode *node, uint32_t bits, int bit_len);
down(linker, "iec_node_set_bitstr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_get_bitstr`

Purpose: Read a bit-string leaf

```java
// Purpose: Read a bit-string leaf
// C: int iec_node_get_bitstr(const IecNode *node, uint32_t *bits, int *bit_len);
down(linker, "iec_node_get_bitstr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_set_bitstr_bytes`

Purpose: Write a bit string of any length; bit0 is the high bit of the first byte

```java
// C: int iec_node_set_bitstr_bytes(IecNode *node, const uint8_t *bytes, int bit_len);
down(linker, "iec_node_set_bitstr_bytes", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_get_bitstr_bytes`

Purpose: Read a bit string of any length into a byte buffer

```java
// C: int iec_node_get_bitstr_bytes(const IecNode *node, uint8_t *dst, size_t cap, int *bit_len);
down(linker, "iec_node_get_bitstr_bytes", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_set_vis`

Purpose: Write a visible-string leaf (stores only the pointer; the caller keeps it alive)

```java
// Purpose: Write a visible-string leaf (stores only the pointer; the caller keeps it alive)
// C: int iec_node_set_vis(IecNode *node, const char *text);
down(linker, "iec_node_set_vis", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_vis`

Purpose: Read a visible-string leaf

```java
// Purpose: Read a visible-string leaf
// C: const char * iec_node_vis(const IecNode *node);
down(linker, "iec_node_vis", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_set_octet`

Purpose: Write an octet leaf (OctetN, orIdent, Owner)

```java
// Purpose: Write an octet leaf (OctetN, orIdent, Owner)
// C: int iec_node_set_octet(IecNode *node, const uint8_t *data, size_t n);
down(linker, "iec_node_set_octet", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_get_octet`

Purpose: Read an octet leaf

```java
// Purpose: Read an octet leaf
// C: int iec_node_get_octet(const IecNode *node, uint8_t *dst, size_t cap, size_t *out_n);
down(linker, "iec_node_get_octet", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_set_utc`

Purpose: Write a UTC time leaf (8 bytes)

```java
// Purpose: Write a UTC time leaf (8 bytes)
// C: int iec_node_set_utc(IecNode *node, const uint8_t utc[8]);
down(linker, "iec_node_set_utc", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_get_utc`

Purpose: Read a UTC time leaf into an 8-byte buffer

```java
// Purpose: Read a UTC time leaf into an 8-byte buffer
// C: int iec_node_get_utc(const IecNode *node, uint8_t utc[8]);
down(linker, "iec_node_get_utc", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_set_quality`

Purpose: Write 13-bit quality and sync the sibling bit string named q

```java
// Purpose: Write 13-bit quality and sync the sibling bit string named q
// C: int iec_node_set_quality(IecNode *node, uint16_t quality);
down(linker, "iec_node_set_quality", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_get_quality`

Purpose: Read 13-bit quality

```java
// Purpose: Read 13-bit quality
// C: int iec_node_get_quality(const IecNode *node, uint16_t *quality);
down(linker, "iec_node_get_quality", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_set_qbit`

Purpose: Set or clear quality bits; on non-zero sets, 0 clears

```java
// Purpose: Set or clear quality bits; on non-zero sets, 0 clears
// C: int iec_node_set_qbit(IecNode *node, uint16_t mask, int on);
down(linker, "iec_node_set_qbit", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_substitute_bool`

Purpose: Substitute the leaf with a Boolean; when enabled is non-zero, get returns the substitute value

```java
// Purpose: Substitute the leaf with a Boolean; when enabled is non-zero, get returns the substitute value
// C: int iec_node_substitute_bool(IecNode *node, int enabled, int value, uint16_t quality);
down(linker, "iec_node_substitute_bool", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_substitute_utc`

Purpose: Substitute a time leaf with Timestamp/EntryTime; get_utc and MMS reads return the substitute value

```java
// Purpose: Substitute a time leaf with Timestamp/EntryTime; get_utc and MMS reads return the substitute value
// C: int iec_node_substitute_utc(IecNode *node, int enabled, const uint8_t utc[8], uint16_t quality);
down(linker, "iec_node_substitute_utc", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_substitute_int128`

Purpose: Substitute an integer leaf with INT128; get_int128 and MMS reads return the substitute value

```java
// C: int iec_node_substitute_int128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
down(linker, "iec_node_substitute_int128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_substitute_int64`

Purpose: Substitute an integer leaf with INT64; get_int64 and MMS reads return the substitute value

```java
// Purpose: Substitute an integer leaf with INT64; get_int64 and MMS reads return the substitute value
// C: int iec_node_substitute_int64(IecNode *node, int enabled, int64_t value, uint16_t quality);
down(linker, "iec_node_substitute_int64", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_substitute_uint128`

Purpose: Substitute an unsigned leaf with INT128U; get_uint128 and MMS reads return the substitute value

```java
// C: int iec_node_substitute_uint128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
down(linker, "iec_node_substitute_uint128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_substitute_uint64`

Purpose: Substitute an unsigned leaf with INT64U; get_uint64 and MMS reads return the substitute value

```java
// Purpose: Substitute an unsigned leaf with INT64U; get_uint64 and MMS reads return the substitute value
// C: int iec_node_substitute_uint64(IecNode *node, int enabled, uint64_t value, uint16_t quality);
down(linker, "iec_node_substitute_uint64", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_substitute_double`

Purpose: Substitute a float leaf with FLOAT64; get_double and MMS reads return the substitute value

```java
// Purpose: Substitute a float leaf with FLOAT64; get_double and MMS reads return the substitute value
// C: int iec_node_substitute_double(IecNode *node, int enabled, double value, uint16_t quality);
down(linker, "iec_node_substitute_double", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_substitute_octet`

Purpose: Substitute an OctetN leaf with octets; get_octet and MMS reads return the substitute value

```java
// Purpose: Substitute an OctetN leaf with octets; get_octet and MMS reads return the substitute value
// C: int iec_node_substitute_octet(IecNode *node, int enabled, const uint8_t *data, size_t n, uint16_t quality);
down(linker, "iec_node_substitute_octet", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_substitute_bitstr`

Purpose: Substitute a Dbpos/Check/quality leaf with a bit string; get_bitstr and MMS reads return the substitute value

```java
// Purpose: Substitute a Dbpos/Check/quality leaf with a bit string; get_bitstr and MMS reads return the substitute value
// C: int iec_node_substitute_bitstr(IecNode *node, int enabled, uint32_t bits, int bit_len, uint16_t quality);
down(linker, "iec_node_substitute_bitstr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_node_substitute_bitstr_bytes`

Purpose: Substitute the leaf with a bit string of any length

```java
// C: int iec_node_substitute_bitstr_bytes(IecNode *node, int enabled, const uint8_t *bytes, int bit_len, uint16_t quality);
down(linker, "iec_node_substitute_bitstr_bytes", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_substitute_utf8`

Purpose: Substitute a UTF-8 leaf with Unicode; get vis and MMS reads return the substitute value

```java
// Purpose: Substitute a UTF-8 leaf with Unicode; get vis and MMS reads return the substitute value
// C: int iec_node_substitute_utf8(IecNode *node, int enabled, const char *text, uint16_t quality);
down(linker, "iec_node_substitute_utf8", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_transient`

Purpose: Whether the node or its data object is marked SCL transient

```java
// Purpose: Whether the node or its data object is marked SCL transient
// C: int iec_node_transient(const IecNode *node);
down(linker, "iec_node_transient", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### Control and setting groups (IED)

#### `iec_control_set_handler`

Purpose: Install the control hook; fn is called on a real Operate

```java
// Purpose: Install the control hook; fn is called on a real Operate
// C: void iec_control_set_handler(IecModel *model, IecCtlFn fn, void *user);
down(linker, "iec_control_set_handler", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_control_select`

Purpose: Select: select the control object by client_id. Set true when the object has stSeld.

```java
// Purpose: Select: select the control object by client_id. Set true when the object has stSeld.
// C: int iec_control_select(IecModel *model, const char *ref, uint32_t client_id, int test, int *add_cause);
down(linker, "iec_control_select", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_control_operate`

Purpose: Operate: execute the control command and change process state

```java
// Purpose: Operate: execute the control command and change process state
// C: int iec_control_operate(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
down(linker, "iec_control_operate", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_control_cancel`

Purpose: Cancel: release the select held by this client_id

```java
// Purpose: Cancel: release the select held by this client_id
// C: int iec_control_cancel(IecModel *model, const char *ref, uint32_t client_id, int *add_cause);
down(linker, "iec_control_cancel", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_control_cancel_cmd`

Purpose: Cancel with the full control parameters

```java
// Purpose: Cancel with the full control parameters
// C: int iec_control_cancel_cmd(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
down(linker, "iec_control_cancel_cmd", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_control_tick`

Purpose: Clear expired selects; now_ms is monotonic milliseconds

```java
// Purpose: Clear expired selects; now_ms is monotonic milliseconds
// C: void iec_control_tick(IecModel *model, uint32_t now_ms);
down(linker, "iec_control_tick", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_select_active`

Purpose: Switch the active setting group; sg starts at 1

```java
// Purpose: Switch the active setting group; sg starts at 1
// C: int iec_sg_select_active(IecModel *model, int sg);
down(linker, "iec_sg_select_active", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_select_edit`

Purpose: Select the edit setting group; sg starts at 1

```java
// Purpose: Select the edit setting group; sg starts at 1
// C: int iec_sg_select_edit(IecModel *model, int sg);
down(linker, "iec_sg_select_edit", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_set_bool`

Purpose: Write a Boolean setting into the current edit group

```java
// Purpose: Write a Boolean setting into the current edit group
// C: int iec_sg_set_bool(IecModel *model, const char *ref, int value);
down(linker, "iec_sg_set_bool", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_confirm`

Purpose: Confirm the edit group; new values are read only after switching the active group

```java
// Purpose: Confirm the edit group; new values are read only after switching the active group
// C: int iec_sg_confirm(IecModel *model);
down(linker, "iec_sg_confirm", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_get_bool`

Purpose: Read the Boolean setting of the current active group

```java
// Purpose: Read the Boolean setting of the current active group
// C: int iec_sg_get_bool(const IecModel *model, const char *ref, int *value);
down(linker, "iec_sg_get_bool", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_active`

Purpose: Read the current active setting-group number

```java
// Purpose: Read the current active setting-group number
// C: int iec_sg_active(const IecModel *model);
down(linker, "iec_sg_active", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_edit`

Purpose: Read the current edit setting-group number; 0 means no edit group

```java
// Purpose: Read the current edit setting-group number; 0 means no edit group
// C: int iec_sg_edit(const IecModel *model);
down(linker, "iec_sg_edit", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_count`

Purpose: Read the setting-group count NumOfSG

```java
// Purpose: Read the setting-group count NumOfSG
// C: int iec_sg_count(const IecModel *model);
down(linker, "iec_sg_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_last_act`

Purpose: Read the time of the last active-group switch LActTm

```java
// Purpose: Read the time of the last active-group switch LActTm
// C: int iec_sg_last_act(const IecModel *model, uint8_t utc[8]);
down(linker, "iec_sg_last_act", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_reserve`

Purpose: Ed2.1 reserve SGCB; seconds is the duration; <=0 releases

```java
// Purpose: Ed2.1 reserve SGCB; seconds is the duration; <=0 releases
// C: int iec_sg_reserve(IecModel *model, int32_t seconds, uint32_t client_id);
down(linker, "iec_sg_reserve", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_resv_tms`

Purpose: Read remaining seconds of SGCB.ResvTms

```java
// Purpose: Read remaining seconds of SGCB.ResvTms
// C: int iec_sg_resv_tms(const IecModel *model);
down(linker, "iec_sg_resv_tms", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sgcb_info`

Purpose: IED-side read of current setting-group control-block attributes

```java
// Purpose: IED-side read of current setting-group control-block attributes
// C: int iec_sgcb_info(const IecModel *model, IecSgCbInfo *info);
// Already wrapped: model.sgcbInfo(info)
down(linker, "iec_sgcb_info", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sg_resv_owner`

Purpose: Read the client id that reserved SGCB; 0 if not reserved

```java
// Purpose: Read the client id that reserved SGCB; 0 if not reserved
// C: int iec_sg_resv_owner(const IecModel *model);
down(linker, "iec_sg_resv_owner", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### Reports (IED)

#### `iec_report_count`

Purpose: Number of report control-block instances in the model

```java
// Purpose: Number of report control-block instances in the model
// C: int iec_report_count(const IecModel *model);
// Already wrapped: model.reportCount()
down(linker, "iec_report_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_id`

Purpose: Identifier string of the report instance at index

```java
// Purpose: Identifier string of the report instance at index
// C: const char * iec_report_id(const IecModel *model, int index);
// Already wrapped: model.reportId(i)
down(linker, "iec_report_id", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_item`

Purpose: MMS name LN$BR$name or LN$RP$name of the report instance at index

```java
// Purpose: MMS name LN$BR$name or LN$RP$name of the report instance at index
// C: int iec_report_item(const IecModel *model, int index, char *item, size_t cap);
// Already wrapped: model.reportItem(i)
down(linker, "iec_report_item", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_datset`

Purpose: DatSet of the report instance at index (SCL datSet name)

```java
// Purpose: DatSet of the report instance at index (SCL datSet name)
// C: const char * iec_report_datset(const IecModel *model, int index);
// Already wrapped: model.reportDatset(i)
down(linker, "iec_report_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_conf_rev`

Purpose: ConfRev of the report instance at index

```java
// Purpose: ConfRev of the report instance at index
// C: uint32_t iec_report_conf_rev(const IecModel *model, int index);
// Already wrapped: model.reportConfRev(i)
down(linker, "iec_report_conf_rev", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_buffered`

Purpose: Whether this instance is a buffered report (1 buffered, 0 unbuffered)

```java
// Purpose: Whether this instance is a buffered report (1 buffered, 0 unbuffered)
// C: int iec_report_buffered(const IecModel *model, int index);
down(linker, "iec_report_buffered", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_enable`

Purpose: Enable or disable this report instance and record client_id

```java
// Purpose: Enable or disable this report instance and record client_id
// C: int iec_report_enable(IecModel *model, int index, int enabled, uint32_t client_id);
down(linker, "iec_report_enable", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_enabled`

Purpose: Whether the report instance at index is enabled

```java
// Purpose: Whether the report instance at index is enabled
// C: int iec_report_enabled(const IecModel *model, int index);
// Already wrapped: model.reportEnabled(i)
down(linker, "iec_report_enabled", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_report_info`

Purpose: IED-side read of current attributes of the report instance at index

```java
// Purpose: IED-side read of current attributes of the report instance at index
// C: int iec_report_info(const IecModel *model, int index, IecRcbInfo *info);
// Already wrapped: model.reportInfo(i, info)
down(linker, "iec_report_info", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_set_optflds`

Purpose: IED-side write of report optional fields; fails if already enabled

```java
// C: int iec_report_set_optflds(IecModel *model, int index, uint32_t bits);
// Already wrapped: model.reportSetOptflds(i, bits)
down(linker, "iec_report_set_optflds", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_report_set_trgops`

Purpose: IED-side write of report trigger options; fails if already enabled

```java
// C: int iec_report_set_trgops(IecModel *model, int index, uint32_t bits);
// Already wrapped: model.reportSetTrgops(i, bits)
down(linker, "iec_report_set_trgops", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_report_set_buftm`

Purpose: IED-side write of report buffer time; fails if already enabled

```java
// C: int iec_report_set_buftm(IecModel *model, int index, uint32_t ms);
// Already wrapped: model.reportSetBuftm(i, ms)
down(linker, "iec_report_set_buftm", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_report_set_intgpd`

Purpose: IED-side write of report integrity period; fails if already enabled

```java
// C: int iec_report_set_intgpd(IecModel *model, int index, uint32_t ms);
// Already wrapped: model.reportSetIntgpd(i, ms)
down(linker, "iec_report_set_intgpd", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_report_set_rptid`

Purpose: IED-side write of report identifier; fails if already enabled

```java
// C: int iec_report_set_rptid(IecModel *model, int index, const char *rptid);
// Already wrapped: model.reportSetRptid(i, rptid)
down(linker, "iec_report_set_rptid", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_report_set_datset`

Purpose: IED-side change of the report data set; fails if already enabled

```java
// C: int iec_report_set_datset(IecModel *model, int index, const char *datset);
// Already wrapped: model.reportSetDatset(i, datset)
down(linker, "iec_report_set_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_report_reserve`

Purpose: IED-side reserve of a report instance

```java
// C: int iec_report_reserve(IecModel *model, int index, int32_t resv_tms, uint32_t client_id);
// Already wrapped: model.reportReserve(i, resvTms, clientId)
down(linker, "iec_report_reserve", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_report_reserved`

Purpose: Read report reservation

```java
// C: int iec_report_reserved(const IecModel *model, int index, int32_t *resv_tms);
// Already wrapped: model.reportReserved(i)
down(linker, "iec_report_reserved", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_report_set_segment_max`

Purpose: Set the content-byte limit of one segmented report; 0 uses the default 900

```java
// Purpose: Set the content-byte limit of one segmented report; 0 uses the default 900
// C: int iec_report_set_segment_max(IecModel *model, int index, int max_bytes);
down(linker, "iec_report_set_segment_max", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_gi`

Purpose: Send GI to this report instance

```java
// Purpose: Send GI to this report instance
// C: int iec_report_gi(IecModel *model, int index);
down(linker, "iec_report_gi", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_buffered_count`

Purpose: Number of reports still buffered and not yet taken for this instance

```java
// Purpose: Close the report buffer wait window and send integrity reports on the integrity period
// C: int iec_report_buffered_count(const IecModel *model, int index);
down(linker, "iec_report_buffered_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_tick`

Purpose: Close the report buffer wait window and send integrity reports on the integrity period

```java
// Purpose: Close the report buffer wait window and send integrity reports on the integrity period
// C: void iec_report_tick(IecModel *model, uint32_t now_ms);
down(linker, "iec_report_tick", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_encode`

Purpose: Take one report and encode it into the caller buffer

```java
// Purpose: Take one report and encode it into the caller buffer
// C: int iec_report_encode(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_report_encode", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_encode_mms`

Purpose: Take one report and wrap it in an MMS information report (variable-list name RPT)

```java
// Purpose: Write the 8-byte entry id of the oldest buffered report into id without taking that report
// C: int iec_report_encode_mms(IecModel *model, int index, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_report_encode_mms", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_head_entry`

Purpose: Write the 8-byte entry id of the oldest buffered report into id without taking that report

```java
// Purpose: Write the 8-byte entry id of the oldest buffered report into id without taking that report
// C: int iec_report_head_entry(const IecModel *model, int index, uint8_t id[8]);
down(linker, "iec_report_head_entry", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_sync`

Purpose: Drop buffered reports whose entry id is not greater than id

```java
// Purpose: Drop buffered reports whose entry id is not greater than id
// C: int iec_report_sync(IecModel *model, int index, const uint8_t id[8]);
down(linker, "iec_report_sync", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_report_purge`

Purpose: Clear the buffer of this report instance

```java
// Purpose: Clear the buffer of this report instance
// C: int iec_report_purge(IecModel *model, int index);
down(linker, "iec_report_purge", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### GOOSE

#### `iec_goose_set_hook`

Purpose: Install the GOOSE send hook; the hook receives a complete Ethernet frame (0x88B8)

```java
// Purpose: Install the GOOSE send hook; the hook receives a complete Ethernet frame (0x88B8)
// C: void iec_goose_set_hook(IecModel *model, IecFrameFn fn, void *user);
down(linker, "iec_goose_set_hook", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_count`

Purpose: Number of GOOSE control blocks in the model

```java
// Purpose: Number of GOOSE control blocks in the model
// C: int iec_goose_count(const IecModel *model);
// Already wrapped: model.gooseCount()
down(linker, "iec_goose_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_id`

Purpose: GoID of the GoCB at index

```java
// Purpose: GoID of the GoCB at index
// C: const char * iec_goose_id(const IecModel *model, int index);
// Already wrapped: model.gooseId(i)
down(linker, "iec_goose_id", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_item`

Purpose: MMS name LN$GO$name of the GoCB at index

```java
// Purpose: MMS name LN$GO$name of the GoCB at index
// C: int iec_goose_item(const IecModel *model, int index, char *item, size_t cap);
// Already wrapped: model.gooseItem(i)
down(linker, "iec_goose_item", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_datset`

Purpose: DatSet of the GoCB at index (SCL datSet name)

```java
// Purpose: DatSet of the GoCB at index (SCL datSet name)
// C: const char * iec_goose_datset(const IecModel *model, int index);
// Already wrapped: model.gooseDatset(i)
down(linker, "iec_goose_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_conf_rev`

Purpose: ConfRev of the GoCB at index

```java
// Purpose: ConfRev of the GoCB at index
// C: uint32_t iec_goose_conf_rev(const IecModel *model, int index);
// Already wrapped: model.gooseConfRev(i)
down(linker, "iec_goose_conf_rev", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_tick`

Purpose: Advance GOOSE retransmission on the heartbeat interval. This frame is not sent if members are empty or encode fails.

```java
// Purpose: Advance GOOSE retransmission on the heartbeat interval
// C: void iec_goose_tick(IecModel *model, uint32_t now_ms);
down(linker, "iec_goose_tick", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_enable`

Purpose: IED-side enable or disable GOOSE publishing

```java
// Purpose: IED-side enable or disable GOOSE publishing
// C: int iec_goose_enable(IecModel *model, int index, int enabled);
down(linker, "iec_goose_enable", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_enabled`

Purpose: Whether the GoCB at index is publishing

```java
// Purpose: Whether the GoCB at index is publishing
// C: int iec_goose_enabled(const IecModel *model, int index);
// Already wrapped: model.gooseEnabled(i)
down(linker, "iec_goose_enabled", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_goose_st_num`

Purpose: Current stNum of the GoCB at index

```java
// Purpose: Current stNum of the GoCB at index
// C: uint32_t iec_goose_st_num(const IecModel *model, int index);
// Already wrapped: model.gooseStNum(i)
down(linker, "iec_goose_st_num", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_goose_sq_num`

Purpose: Current sqNum of the GoCB at index

```java
// Purpose: Current sqNum of the GoCB at index
// C: uint32_t iec_goose_sq_num(const IecModel *model, int index);
// Already wrapped: model.gooseSqNum(i)
down(linker, "iec_goose_sq_num", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_goose_info`

Purpose: IED-side read of current attributes of the GoCB at index

```java
// Purpose: IED-side read of current attributes of the GoCB at index
// C: int iec_goose_info(const IecModel *model, int index, IecGoCbInfo *info);
// Already wrapped: model.gooseInfo(i, info)
down(linker, "iec_goose_info", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_set_min_ms`

Purpose: IED-side write of GOOSE minimum retransmission interval; fails while publishing

```java
// C: int iec_goose_set_min_ms(IecModel *model, int index, uint32_t ms);
// Already wrapped: model.gooseSetMinMs(i, ms)
down(linker, "iec_goose_set_min_ms", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_goose_set_max_ms`

Purpose: IED-side write of GOOSE heartbeat interval; fails while publishing

```java
// C: int iec_goose_set_max_ms(IecModel *model, int index, uint32_t ms);
// Already wrapped: model.gooseSetMaxMs(i, ms)
down(linker, "iec_goose_set_max_ms", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_goose_set_id`

Purpose: IED-side write of GoID; fails while publishing

```java
// C: int iec_goose_set_id(IecModel *model, int index, const char *goid);
// Already wrapped: model.gooseSetId(i, goid)
down(linker, "iec_goose_set_id", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_goose_set_datset`

Purpose: IED-side change of the GOOSE data set; fails while publishing

```java
// C: int iec_goose_set_datset(IecModel *model, int index, const char *datset);
// Already wrapped: model.gooseSetDatset(i, datset)
down(linker, "iec_goose_set_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_goose_set_sec`

Purpose: Set the GOOSE 62351-6 key; alg 0 turns it off

```java
// C: int iec_goose_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
down(linker, "iec_goose_set_sec", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_goose_decode`

Purpose: Decode a GOOSE Ethernet frame: application id, state number, retransmission number, first Boolean member

```java
// Purpose: Decode a GOOSE Ethernet frame: application id, state number, retransmission number, first Boolean member
// C: int iec_goose_decode(const uint8_t *frame, size_t len, char *goid, size_t goid_cap, uint32_t *st_num, uint32_t *sq_num, int *bool_value, int *has_bool);
down(linker, "iec_goose_decode", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_alldata`

Purpose: Take all data members from a GOOSE frame

```java
// Purpose: Take all data members from a GOOSE frame
// C: int iec_goose_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_goose_alldata", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_apply`

Purpose: Write GOOSE allData into the model data set and ExtRef by goID

```java
// Purpose: Write GOOSE allData into the model data set and ExtRef by goID
// C: int iec_goose_apply(IecModel *model, const uint8_t *frame, size_t len);
down(linker, "iec_goose_apply", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_live`

Purpose: Subscriber side: whether the latest frame of this GoCB is still within timeAllowedtoLive

```java
// Purpose: Subscriber side: whether the latest frame of this GoCB is still within timeAllowedtoLive
// C: int iec_goose_live(const IecModel *model, int index);
down(linker, "iec_goose_live", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_phyaddr`

Purpose: Read GoCB.DstAddress (PHYCOMADDR)

```java
// Purpose: Read GoCB.DstAddress (PHYCOMADDR)
// C: int iec_goose_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
down(linker, "iec_goose_phyaddr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_goose_set_phyaddr`

Purpose: Write GoCB.DstAddress; fails while publishing

```java
// Purpose: Write GoCB.DstAddress; fails while publishing
// C: int iec_goose_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
down(linker, "iec_goose_set_phyaddr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### Sampled values

#### `iec_sv_alldata`

Purpose: Take the sample data block from a sampled-value frame

```java
// Purpose: Take the sample data block from a sampled-value frame
// C: int iec_sv_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_sv_alldata", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_set_hook`

Purpose: Install the sampled-value send hook; the hook receives a complete Ethernet frame (0x88BA)

```java
// Purpose: Install the sampled-value send hook; the hook receives a complete Ethernet frame (0x88BA)
// C: void iec_sv_set_hook(IecModel *model, IecFrameFn fn, void *user);
down(linker, "iec_sv_set_hook", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_count`

Purpose: Number of sampled-value control blocks in the model

```java
// Purpose: Number of sampled-value control blocks in the model
// C: int iec_sv_count(const IecModel *model);
// Already wrapped: model.svCount()
down(linker, "iec_sv_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_id`

Purpose: svID of the SvCB at index

```java
// Purpose: svID of the SvCB at index
// C: const char * iec_sv_id(const IecModel *model, int index);
// Already wrapped: model.svId(i)
down(linker, "iec_sv_id", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_item`

Purpose: MMS name LN$MS$name or LN$US$name of the SvCB at index

```java
// Purpose: MMS name LN$MS$name or LN$US$name of the SvCB at index
// C: int iec_sv_item(const IecModel *model, int index, char *item, size_t cap);
// Already wrapped: model.svItem(i)
down(linker, "iec_sv_item", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_datset`

Purpose: DatSet of the SvCB at index (SCL datSet name)

```java
// Purpose: DatSet of the SvCB at index (SCL datSet name)
// C: const char * iec_sv_datset(const IecModel *model, int index);
// Already wrapped: model.svDatset(i)
down(linker, "iec_sv_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_conf_rev`

Purpose: ConfRev of the SvCB at index

```java
// Purpose: ConfRev of the SvCB at index
// C: uint32_t iec_sv_conf_rev(const IecModel *model, int index);
// Already wrapped: model.svConfRev(i)
down(linker, "iec_sv_conf_rev", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_set_92le`

Purpose: Turn 9-2LE integer-channel packing on or off

```java
// Purpose: Turn 9-2LE integer-channel packing on or off
// C: int iec_sv_set_92le(IecModel *model, int index, int enable);
down(linker, "iec_sv_set_92le", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_92le_pack`

Purpose: Pack current, voltage, and quality into a 9-2LE sample block

```java
// Purpose: Pack current, voltage, and quality into a 9-2LE sample block
// C: int iec_sv_92le_pack(const int32_t *amp, const uint32_t *q, int nch, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_sv_92le_pack", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_92le_get`

Purpose: Take amplitude and quality of channel ch from a 9-2LE sample block

```java
// Purpose: Take amplitude and quality of channel ch from a 9-2LE sample block
// C: int iec_sv_92le_get(const uint8_t *sample, size_t n, int ch, int32_t *amp, uint32_t *q);
down(linker, "iec_sv_92le_get", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_publish`

Purpose: Publish the current sample queue of this SvCB as one Ethernet frame. Returns an error if data-set members are empty or packing fails.

```java
// Purpose: Publish the current sample queue of this SvCB as one Ethernet frame
// C: int iec_sv_publish(IecModel *model, int index);
down(linker, "iec_sv_publish", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_set_sec`

Purpose: Set the sampled-value 62351-6 key; same parameters as iec_goose_set_sec

```java
// C: int iec_sv_set_sec(IecModel *model, int alg, const uint8_t *key, size_t key_n, uint32_t key_id);
down(linker, "iec_sv_set_sec", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_enable`

Purpose: IED-side enable or disable sampled-value publishing

```java
// Purpose: IED-side enable or disable sampled-value publishing
// C: int iec_sv_enable(IecModel *model, int index, int enabled);
down(linker, "iec_sv_enable", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_enabled`

Purpose: Whether the SvCB at index is publishing

```java
// Purpose: Whether the SvCB at index is publishing
// C: int iec_sv_enabled(const IecModel *model, int index);
// Already wrapped: model.svEnabled(i)
down(linker, "iec_sv_enabled", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_smp_cnt`

Purpose: Current smpCnt of the SvCB at index

```java
// Purpose: Current smpCnt of the SvCB at index
// C: int iec_sv_smp_cnt(const IecModel *model, int index);
// Already wrapped: model.svSmpCnt(i)
down(linker, "iec_sv_smp_cnt", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_smp_rate`

Purpose: SmpRate of the SvCB at index

```java
// Purpose: SmpRate of the SvCB at index
// C: int iec_sv_smp_rate(const IecModel *model, int index);
// Already wrapped: model.svSmpRate(i)
down(linker, "iec_sv_smp_rate", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_smp_mod`

Purpose: SmpMod of the SvCB at index (Ed1 returns 0)

```java
// Purpose: SmpMod of the SvCB at index
// C: int iec_sv_smp_mod(const IecModel *model, int index);
// Already wrapped: model.svSmpMod(i)
down(linker, "iec_sv_smp_mod", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_noasdu`

Purpose: noASDU of the SvCB at index

```java
// Purpose: noASDU of the SvCB at index
// C: int iec_sv_noasdu(const IecModel *model, int index);
// Already wrapped: model.svNoasdu(i)
down(linker, "iec_sv_noasdu", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_info`

Purpose: IED-side read of current attributes of the SvCB at index

```java
// Purpose: IED-side read of current attributes of the SvCB at index
// C: int iec_sv_info(const IecModel *model, int index, IecSvCbInfo *info);
// Already wrapped: model.svInfo(i, info)
down(linker, "iec_sv_info", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_set_smp_rate`

Purpose: IED-side write of sample rate; fails while publishing

```java
// C: int iec_sv_set_smp_rate(IecModel *model, int index, uint32_t rate);
// Already wrapped: model.svSetSmpRate(i, rate)
down(linker, "iec_sv_set_smp_rate", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_set_id`

Purpose: IED-side write of svID; fails while publishing

```java
// C: int iec_sv_set_id(IecModel *model, int index, const char *svid);
// Already wrapped: model.svSetId(i, svid)
down(linker, "iec_sv_set_id", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_set_smp_mod`

Purpose: IED-side write of sample mode; fails on Ed1 or while publishing

```java
// C: int iec_sv_set_smp_mod(IecModel *model, int index, uint32_t mod);
// Already wrapped: model.svSetSmpMod(i, mod)
down(linker, "iec_sv_set_smp_mod", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_set_smp_synch`

Purpose: IED-side write of sample sync identifier; fails while publishing

```java
// C: int iec_sv_set_smp_synch(IecModel *model, int index, uint32_t synch);
// Already wrapped: model.svSetSmpSynch(i, synch)
down(linker, "iec_sv_set_smp_synch", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_set_datset`

Purpose: IED-side change of the sampled-value data set; fails while publishing

```java
// C: int iec_sv_set_datset(IecModel *model, int index, const char *datset);
// Already wrapped: model.svSetDatset(i, datset)
down(linker, "iec_sv_set_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_reserve`

Purpose: IED-side reserve of unicast sampled values; fails for MSVCB

```java
// C: int iec_sv_reserve(IecModel *model, int index, int on, uint32_t client_id);
// Already wrapped: model.svReserve(i, on, clientId)
down(linker, "iec_sv_reserve", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_reserved`

Purpose: Read unicast sampled-value reservation

```java
// C: int iec_sv_reserved(const IecModel *model, int index, int *on);
// Already wrapped: model.svReserved(i)
down(linker, "iec_sv_reserved", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_decode`

Purpose: Decode a sampled-value Ethernet frame: sample id, sample count, sample content

```java
// Purpose: Decode a sampled-value Ethernet frame: sample id, sample count, sample content
// C: int iec_sv_decode(const uint8_t *frame, size_t len, char *svid, size_t svid_cap, uint16_t *smp_cnt, const uint8_t **sample, size_t *sample_len);
down(linker, "iec_sv_decode", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_apply`

Purpose: Write sampled values into the matching SvCB data set by svID/APPID/confRev

```java
// Purpose: Write sampled values into the matching SvCB data set by svID/APPID/confRev
// C: int iec_sv_apply(IecModel *model, const uint8_t *frame, size_t len);
down(linker, "iec_sv_apply", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_live`

Purpose: Subscriber side: whether the latest frame of this SvCB has not timed out (default 1 second)

```java
// Purpose: Subscriber side: whether the latest frame of this SvCB has not timed out (default 1 second)
// C: int iec_sv_live(const IecModel *model, int index);
down(linker, "iec_sv_live", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_phyaddr`

Purpose: Read SvCB.DstAddress (PHYCOMADDR)

```java
// Purpose: Read SvCB.DstAddress (PHYCOMADDR)
// C: int iec_sv_phyaddr(const IecModel *model, int index, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
down(linker, "iec_sv_phyaddr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_set_phyaddr`

Purpose: Write SvCB.DstAddress; fails while publishing

```java
// Purpose: Write SvCB.DstAddress; fails while publishing
// C: int iec_sv_set_phyaddr(IecModel *model, int index, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
down(linker, "iec_sv_set_phyaddr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### Ethernet framing

#### `iec_eth_apdu`

Purpose: Take the APDU from an Ethernet frame

```java
// Purpose: Take the APDU from an Ethernet frame
// C: #define IEC_API
#endif

/* Build an Ethernet frame: dest/src MAC, optional VLAN, EtherType, 9-2 header (APPID, length, reserved1 simulation bit).
   Returns 0 if it does not fit. frame is output; cap is capacity; dst/src are 6 bytes each; vlan non-zero adds 802.1Q;
   prio 0-7; vlan_id 12 bits; etype IEC_ETH_GOOSE or IEC_ETH_SV; appid APPID;
   apdu/apdu_len is the encoded GOOSE/savPdu; sim non-zero sets the reserved1 least-significant bit. */
IEC_API size_t iec_eth_apdu(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan, uint8_t prio, uint16_t vlan_id, uint16_t etype, uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);
down(linker, "iec_eth_apdu", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_eth_find`

Purpose: Open an Ethernet port by NIC name or index

```java
// Purpose: Open an Ethernet port by NIC name or index
// C: int iec_eth_find(const uint8_t *frame, size_t len, uint16_t etype, size_t *off);
down(linker, "iec_eth_find", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_eth_apdu_body`

Purpose: Take the APDU body from an Ethernet frame (strip the 9-2 header)

```java
// Purpose: Take the APDU body from an Ethernet frame (strip the 9-2 header)
// C: int iec_eth_apdu_body(const uint8_t *frame, size_t len, uint16_t etype, const uint8_t **apdu, size_t *apdu_n);
down(linker, "iec_eth_apdu_body", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_eth_92hdr`

Purpose: Build a 9-2 Ethernet header

```java
// Purpose: Build a 9-2 Ethernet header
// C: int iec_eth_92hdr(const uint8_t *frame, size_t len, uint16_t etype, uint16_t *appid, int *sim);
down(linker, "iec_eth_92hdr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_eth_vlans`

Purpose: List local VLAN ports

```java
// Purpose: List local VLAN ports
// C: int iec_eth_vlans(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner, uint8_t *prio);
down(linker, "iec_eth_vlans", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_eth_tci`

Purpose: Build or parse VLAN TCI

```java
// Purpose: Build or parse VLAN TCI
// C: int iec_eth_tci(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner);
down(linker, "iec_eth_tci", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_eth_macs`

Purpose: List local Ethernet-port MACs

```java
// Purpose: List local Ethernet-port MACs
// C: int iec_eth_macs(const uint8_t *frame, size_t len, uint8_t dst[6], uint8_t src[6]);
down(linker, "iec_eth_macs", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_parse_mac`

Purpose: Parse MAC text into 6 bytes

```java
// Purpose: Parse MAC text into 6 bytes
// C: int iec_parse_mac(const char *s, uint8_t mac[6]);
down(linker, "iec_parse_mac", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_parse_appid`

Purpose: Parse APPID text into a 16-bit integer

```java
// Purpose: Parse APPID text into a 16-bit integer
// C: int iec_parse_appid(const char *s, uint16_t *appid);
down(linker, "iec_parse_appid", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### In-process logs and files

#### `iec_lcb_count`

Purpose: Number of log control blocks in the model

```java
// Purpose: Number of log control blocks in the model
// C: int iec_lcb_count(const IecModel *model);
// Already wrapped: model.lcbCount()
down(linker, "iec_lcb_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_lcb_id`

Purpose: LogRef of the LCB at index (SCL logName)

```java
// Purpose: LogRef of the LCB at index (SCL logName)
// C: const char * iec_lcb_id(const IecModel *model, int index);
// Already wrapped: model.lcbId(i)
down(linker, "iec_lcb_id", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_lcb_item`

Purpose: MMS name LN$LG$name of the LCB at index

```java
// Purpose: MMS name LN$LG$name of the LCB at index
// C: int iec_lcb_item(const IecModel *model, int index, char *item, size_t cap);
// Already wrapped: model.lcbItem(i)
down(linker, "iec_lcb_item", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_lcb_datset`

Purpose: DatSet of the LCB at index (SCL datSet name)

```java
// Purpose: DatSet of the LCB at index (SCL datSet name)
// C: const char * iec_lcb_datset(const IecModel *model, int index);
// Already wrapped: model.lcbDatset(i)
down(linker, "iec_lcb_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_lcb_enabled`

Purpose: Whether the LCB at index is logging

```java
// Purpose: Whether the LCB at index is logging
// C: int iec_lcb_enabled(const IecModel *model, int index);
// Already wrapped: model.lcbEnabled(i)
down(linker, "iec_lcb_enabled", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_lcb_enable`

Purpose: IED-side enable or disable logging

```java
// Purpose: IED-side enable or disable logging
// C: int iec_lcb_enable(IecModel *model, int index, int enabled);
// Already wrapped: model.lcbEnable(i, enabled)
down(linker, "iec_lcb_enable", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_lcb_info`

Purpose: IED-side read of current attributes of the LCB at index

```java
// Purpose: IED-side read of current attributes of the LCB at index
// C: int iec_lcb_info(const IecModel *model, int index, IecLcbInfo *info);
// Already wrapped: model.lcbInfo(i, info)
down(linker, "iec_lcb_info", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_lcb_set_trgops`

Purpose: IED-side write of log trigger options; fails while logging

```java
// C: int iec_lcb_set_trgops(IecModel *model, int index, uint32_t bits);
// Already wrapped: model.lcbSetTrgops(i, bits)
down(linker, "iec_lcb_set_trgops", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_lcb_set_intgpd`

Purpose: IED-side write of log integrity period; fails while logging

```java
// C: int iec_lcb_set_intgpd(IecModel *model, int index, uint32_t ms);
// Already wrapped: model.lcbSetIntgpd(i, ms)
down(linker, "iec_lcb_set_intgpd", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_lcb_set_buftm`

Purpose: IED-side write of log buffer time; fails while logging. When greater than 0, entries are written only when the timer expires.

```java
// C: int iec_lcb_set_buftm(IecModel *model, int index, uint32_t ms);
// Already wrapped: model.lcbSetBuftm(i, ms)
down(linker, "iec_lcb_set_buftm", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_lcb_set_datset`

Purpose: IED-side change of the log data set; fails while logging

```java
// C: int iec_lcb_set_datset(IecModel *model, int index, const char *datset);
// Already wrapped: model.lcbSetDatset(i, datset)
down(linker, "iec_lcb_set_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_lcb_set_logref`

Purpose: IED-side write of the log reference; fails while logging

```java
// C: int iec_lcb_set_logref(IecModel *model, int index, const char *logref);
// Already wrapped: model.lcbSetLogref(i, logref)
down(linker, "iec_lcb_set_logref", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_lcb_set_optflds`

Purpose: IED-side write of log optional fields; fails while logging

```java
// C: int iec_lcb_set_optflds(IecModel *model, int index, uint32_t bits);
// Already wrapped: model.lcbSetOptflds(i, bits)
down(linker, "iec_lcb_set_optflds", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_log_write`

Purpose: Append one text entry to the named in-process log. Time is Unix seconds.

```java
// Purpose: Append one text entry to the named in-process log. Time is Unix seconds.
// C: int iec_log_write(IecModel *model, const char *name, const char *text);
down(linker, "iec_log_write", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_log_count`

Purpose: Read the current entry count of the named in-process log

```java
// Purpose: Read the current entry count of the named in-process log
// C: int iec_log_count(const IecModel *model, const char *name);
down(linker, "iec_log_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_log_status`

Purpose: IED-side Journal status

```java
down(linker, "iec_log_status", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
// Already wrapped: model.logStatus(name)
```

#### `iec_file_add`

Purpose: Add an in-process file copy to the model

```java
// Purpose: Add an in-process file copy to the model
// C: int iec_file_add(IecModel *model, const char *name, const void *data, size_t len);
down(linker, "iec_file_add", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_file_get`

Purpose: Take in-process file content and length by file name

```java
// Purpose: Take in-process file content and length by file name
// C: int iec_file_get(const IecModel *model, const char *name, const uint8_t **data, size_t *len);
down(linker, "iec_file_get", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_file_delete`

Purpose: Delete an in-process file from the model

```java
// Purpose: Delete an in-process file from the model
// C: int iec_file_delete(IecModel *model, const char *name);
down(linker, "iec_file_delete", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_file_rename`

Purpose: Rename an in-process file (from old name, to new name)

```java
// Purpose: Rename an in-process file (from old name, to new name)
// C: int iec_file_rename(IecModel *model, const char *from, const char *to);
down(linker, "iec_file_rename", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_log_read`

Purpose: IED-side read of all log annotations

```java
// C: int iec_log_read(const IecModel *model, const char *name, char *buf, size_t cap);
// Already wrapped: model.logRead(name)
down(linker, "iec_log_read", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_log_clear`

Purpose: IED-side initializeJournal

```java
// C: int iec_log_clear(IecModel *model, const char *name);
// Already wrapped: model.logClear(name)
down(linker, "iec_log_clear", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_file_dir`

Purpose: In-process file directory

```java
// C: int iec_file_dir(const IecModel *model, char *buf, size_t cap);
// Already wrapped: model.fileDir()
down(linker, "iec_file_dir", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

### Runtime tick

#### `iec_runtime_tick`

Purpose: Advance control timeouts, report periods, and GOOSE retransmission

```java
// Purpose: Advance control timeouts, report periods, and GOOSE retransmission
// C: void iec_runtime_tick(IecModel *model, uint32_t now_ms);
down(linker, "iec_runtime_tick", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### MMS server

#### `iec_server_create`

Purpose: Create an MMS server from the model; returns NULL on failure

```java
// Purpose: Create an MMS server from the model; returns NULL on failure
// C: IecServer * iec_server_create(IecModel *model);
// Already wrapped: new Server(model)
down(linker, "iec_server_create", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_destroy`

Purpose: Stop listening and free the server

```java
// Purpose: Stop listening and free the server
// C: void iec_server_destroy(IecServer *server);
// Already wrapped: server.close()
down(linker, "iec_server_destroy", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_listen`

Purpose: Bind IP/port and start listening; port 0 lets the OS assign

```java
// Purpose: Bind IP/port and start listening; port 0 lets the OS assign
// C: int iec_server_listen(IecServer *server, const char *bind_ip, uint16_t port);
// Already wrapped: server.listen(ip, port)
down(linker, "iec_server_listen", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_port`

Purpose: Read the actual listen port

```java
// Purpose: Read the actual listen port
// C: uint16_t iec_server_port(const IecServer *server);
// Already wrapped: server.port()
down(linker, "iec_server_port", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_conn_count`

Purpose: Number of accepted MMS connections (including those not yet associated)

```java
// Purpose: Number of accepted MMS connections (including those not yet associated)
// C: int iec_server_conn_count(const IecServer *server);
down(linker, "iec_server_conn_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_set_max_conn`

Purpose: Set the maximum simultaneous MMS connections, clamped to 1-IEC_MMS_ASSOC_MAX

```java
// Purpose: Set the maximum simultaneous MMS connections, clamped to 1-IEC_MMS_ASSOC_MAX
// C: int iec_server_set_max_conn(IecServer *server, int n);
down(linker, "iec_server_set_max_conn", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_set_assoc_hook`

Purpose: Install association establish/teardown notification; empty fn cancels

```java
// Purpose: Install association establish/teardown notification; empty fn cancels
// C: void iec_server_set_assoc_hook(IecServer *server, IecAssocFn fn, void *user);
down(linker, "iec_server_set_assoc_hook", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_set_keepalive`

Purpose: Set server TCP keepalive; idle_s 0 turns it off

```java
// Purpose: Server performs the encrypted handshake before PDU transfer
// C: int iec_server_set_keepalive(IecServer *server, int idle_s, int interval_s, int cnt);
down(linker, "iec_server_set_keepalive", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_set_tls`

Purpose: Server performs the encrypted handshake before PDU transfer. A too-long path fails without truncating

```java
// Purpose: Server performs the encrypted handshake before PDU transfer
// C: int iec_server_set_tls(IecServer *server, const char *cert_file, const char *key_file);
down(linker, "iec_server_set_tls", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_set_tls_ca`

Purpose: Mutual TLS: require a client certificate during the handshake

```java
// C: int iec_server_set_tls_ca(IecServer *server, const char *ca_file);
down(linker, "iec_server_set_tls_ca", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_set_password`

Purpose: Set the server ACSE password; empty string means no authentication. At most 255; too long fails without truncating

```java
// Purpose: Set the server ACSE password; empty string means no authentication
// C: int iec_server_set_password(IecServer *server, const char *password);
down(linker, "iec_server_set_password", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_set_acse_cert`

Purpose: IEC 62351-4: server ACSE certificate

```java
// C: int iec_server_set_acse_cert(IecServer *server, const char *cert_file, const char *key_file, const char *ca_file);
down(linker, "iec_server_set_acse_cert", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_set_osi`

Purpose: Set TSEL/SSEL/PSEL/AP-title used by server COTP CC/AARE

```java
// Purpose: Set TSEL/SSEL/PSEL/AP-title used by server COTP CC/AARE
// C: int iec_server_set_osi(IecServer *server, const char *tsel, const char *ssel, const char *psel, const char *ap_title, int ae_qual);
down(linker, "iec_server_set_osi", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_tls_supported`

Purpose: Whether this build can do an MMS TLS client handshake

```java
// Purpose: Whether this build can do an MMS TLS client handshake
// C: int iec_tls_supported(void);
down(linker, "iec_tls_supported", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_poll`

Purpose: Handle one socket event on the calling thread; timeout_ms 0 scans once. If report encode fails, drop the oldest buffered report of that instance.

```java
// Purpose: Handle one socket event on the calling thread; timeout_ms 0 scans once
// C: int iec_server_poll(IecServer *server, int timeout_ms);
// Already wrapped: server.poll(timeoutMs)
down(linker, "iec_server_poll", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_request_stop`

Purpose: Request that the poll loop stop

```java
// Purpose: Request that the poll loop stop
// C: void iec_server_request_stop(IecServer *server);
// Already wrapped: server.requestStop()
down(linker, "iec_server_request_stop", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_server_running`

Purpose: Whether the server is still running

```java
// Purpose: Whether the server is still running
// C: int iec_server_running(const IecServer *server);
// Already wrapped: server.running()
down(linker, "iec_server_running", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### MMS client: connection and session

#### `iec_client_set_keepalive`

Purpose: Set client TCP keepalive, same parameters as the server

```java
// Purpose: Write the authentication password into the association request
// C: int iec_client_set_keepalive(IecClient *client, int idle_s, int interval_s, int cnt);
down(linker, "iec_client_set_keepalive", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_set_password`

Purpose: Write the authentication password into the association request. At most 255; too long fails without truncating

```java
// Purpose: Write the authentication password into the association request
// C: int iec_client_set_password(IecClient *client, const char *password);
down(linker, "iec_client_set_password", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_set_acse_cert`

Purpose: IEC 62351-4: client ACSE certificate

```java
// C: int iec_client_set_acse_cert(IecClient *client, const char *cert_file, const char *key_file, const char *ca_file);
down(linker, "iec_client_set_acse_cert", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_set_osi`

Purpose: Set transport/session/presentation selectors and the object title

```java
// Purpose: Set transport/session/presentation selectors and the object title
// C: int iec_client_set_osi(IecClient *client, const char *tsel, const char *ssel, const char *psel, const char *ap_title, int ae_qual);
down(linker, "iec_client_set_osi", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_create`

Purpose: Create an MMS client; returns NULL on failure

```java
// Purpose: Create an MMS client; returns NULL on failure
// C: IecClient * iec_client_create(void);
// Already wrapped: new Client()
down(linker, "iec_client_create", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_destroy`

Purpose: Close the connection and free the client

```java
// Purpose: Close the connection and free the client
// C: void iec_client_destroy(IecClient *client);
// Already wrapped: client.close()
down(linker, "iec_client_destroy", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_connect`

Purpose: Complete TCP, COTP, and MMS association

```java
// Purpose: Complete TCP, COTP, and MMS association
// C: int iec_client_connect(IecClient *client, const char *host, uint16_t port, int timeout_ms);
// Already wrapped: client.connect(host, port, timeoutMs)
down(linker, "iec_client_connect", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_connect_tls`

Purpose: Perform the encrypted handshake, then complete association

```java
// Purpose: Perform the encrypted handshake, then complete association
// C: int iec_client_connect_tls(IecClient *client, const char *host, uint16_t port, int timeout_ms, const char *ca_file);
down(linker, "iec_client_connect_tls", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_set_tls`

Purpose: Set the client certificate sent later by connect_tls

```java
// C: int iec_client_set_tls(IecClient *client, const char *cert_file, const char *key_file);
down(linker, "iec_client_set_tls", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_max_pdu`

Purpose: MMS PDU limit negotiated at association

```java
// Purpose: MMS PDU limit negotiated at association
// C: uint32_t iec_client_max_pdu(const IecClient *client);
down(linker, "iec_client_max_pdu", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_outstanding`

Purpose: Outstanding confirmed-request limit negotiated at association

```java
// Purpose: Outstanding confirmed-request limit negotiated at association
// C: uint32_t iec_client_outstanding(const IecClient *client);
down(linker, "iec_client_outstanding", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_report`

Purpose: Read one information report sent unsolicited by the server

```java
// Purpose: Read one information report sent unsolicited by the server
// C: int iec_client_read_report(IecClient *client, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_read_report", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_close`

Purpose: Close the connection without freeing the client object

```java
// Purpose: Close the connection without freeing the client object
// C: void iec_client_close(IecClient *client);
// Already wrapped: client.disconnect()
down(linker, "iec_client_close", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_cancel`

Purpose: Cancel the last unfinished confirmed request; the connection remains usable

```java
// Purpose: Cancel the last unfinished confirmed request; the connection remains usable
// C: int iec_client_cancel(IecClient *client);
down(linker, "iec_client_cancel", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_last_invoke`

Purpose: invokeID of the last confirmed request sent; 0 if none has been sent

```java
// Purpose: invokeID of the last confirmed request sent; 0 if none has been sent
// C: uint32_t iec_client_last_invoke(const IecClient *client);
down(linker, "iec_client_last_invoke", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_post_read`

Purpose: Send a read request without receiving the response; occupies one outstanding slot

```java
// Purpose: Send a read request without receiving the response; occupies one outstanding slot
// C: int iec_client_post_read(IecClient *client, const char *domain, const char *item);
down(linker, "iec_client_post_read", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_wait_mms`

Purpose: Receive one MMS PDU (used with post_read)

```java
// Purpose: Receive one MMS PDU (used with post_read)
// C: int iec_client_wait_mms(IecClient *client, uint8_t *resp, size_t cap, size_t *out_len);
down(linker, "iec_client_wait_mms", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_cancel_invoke`

Purpose: Cancel the outstanding confirmed request of the named invoke

```java
// Purpose: Cancel the outstanding confirmed request of the named invoke
// C: int iec_client_cancel_invoke(IecClient *client, uint32_t invoke);
down(linker, "iec_client_cancel_invoke", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_trk_last`

Purpose: Read the last service tracking record; service is IEC_TRK_NONE if none was recorded

```java
// Purpose: Force-abort the association; after success, no more requests are sent
// C: int iec_trk_last(const IecModel *model, IecTrk *out);
down(linker, "iec_trk_last", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_abort`

Purpose: Force-abort the association; after success, no more requests are sent

```java
// Purpose: Force-abort the association; after success, no more requests are sent
// C: int iec_client_abort(IecClient *client);
down(linker, "iec_client_abort", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_release`

Purpose: Release the association normally; after success, no more requests are sent

```java
// Purpose: Release the association normally; after success, no more requests are sent
// C: int iec_client_release(IecClient *client);
down(linker, "iec_client_release", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_last_error`

Purpose: Last client error text; empty string if there is no error

```java
// Purpose: Last client error text; empty string if there is no error
// C: const char * iec_client_last_error(const IecClient *client);
down(linker, "iec_client_last_error", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### MMS client: data sets

#### `iec_client_dataset_names`

Purpose: List data-set names under this domain

```java
// Purpose: List data-set names under this domain
// C: int iec_client_dataset_names(IecClient *client, const char *domain, char *buf, size_t cap);
down(linker, "iec_client_dataset_names", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_dataset`

Purpose: Read current values of all data-set members

```java
// Purpose: Read current values of all data-set members
// C: int iec_client_read_dataset(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_read_dataset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_dataset_dir`

Purpose: List data-set member names

```java
// Purpose: List data-set member names
// C: int iec_client_dataset_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap);
down(linker, "iec_client_dataset_dir", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_create_dataset`

Purpose: Create a data set

```java
// Purpose: Write current values of all data-set members
// C: int iec_client_create_dataset(IecClient *client, const char *domain, const char *item, const char *const *members, int nmem);
down(linker, "iec_client_create_dataset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_write_dataset`

Purpose: Write current values of all data-set members

```java
// Purpose: Write current values of all data-set members
// C: int iec_client_write_dataset(IecClient *client, const char *domain, const char *item, const uint8_t *values, size_t len);
down(linker, "iec_client_write_dataset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_delete_dataset`

Purpose: Delete a data set

```java
// Purpose: Delete a data set
// C: int iec_client_delete_dataset(IecClient *client, const char *domain, const char *item);
down(linker, "iec_client_delete_dataset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### MMS client: files

#### `iec_client_file_open`

Purpose: Open a remote file and write out the handle and length

```java
// Purpose: Open a remote file and write out the handle and length
// C: int iec_client_file_open(IecClient *client, const char *name, int32_t *frsm, uint32_t *size);
down(linker, "iec_client_file_open", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_file_read`

Purpose: Read one chunk of remote file content by handle

```java
// Purpose: Read one chunk of remote file content by handle
// C: int iec_client_file_read(IecClient *client, int32_t frsm, uint8_t *dst, size_t cap, size_t *out_len, int *more);
down(linker, "iec_client_file_read", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_file_close`

Purpose: Close a remote file handle

```java
// Purpose: Close a remote file handle
// C: int iec_client_file_close(IecClient *client, int32_t frsm);
down(linker, "iec_client_file_close", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_file_delete`

Purpose: Delete a remote file

```java
// Purpose: Delete a remote file
// C: int iec_client_file_delete(IecClient *client, const char *name);
down(linker, "iec_client_file_delete", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_file_rename`

Purpose: Rename a remote file

```java
// Purpose: Rename a remote file
// C: int iec_client_file_rename(IecClient *client, const char *from, const char *to);
down(linker, "iec_client_file_rename", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_file_dir`

Purpose: List remote file names

```java
// Purpose: List remote file names
// C: int iec_client_file_dir(IecClient *client, char *buf, size_t cap);
down(linker, "iec_client_file_dir", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_file_attr`

Purpose: Read remote file length and last-modified time

```java
// Purpose: Read remote file length and last-modified time
// C: int iec_client_file_attr(IecClient *client, const char *name, uint32_t *size, uint32_t *mtime);
down(linker, "iec_client_file_attr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_file_obtain`

Purpose: Pull the source file to the server destination name (peer fetch or in-process copy)

```java
// Purpose: Pull the source file to the server destination name (peer fetch or in-process copy)
// C: int iec_client_file_obtain(IecClient *client, const char *source, const char *dest);
down(linker, "iec_client_file_obtain", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_file_add`

Purpose: Prepare a file on the client side for the peer to pull

```java
// Purpose: Prepare a file on the client side for the peer to pull
// C: int iec_client_file_add(IecClient *client, const char *name, const void *data, size_t len);
down(linker, "iec_client_file_add", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_file_get`

Purpose: GetFile: FileOpen/FileRead/FileClose in sequence and write the content to dst

```java
// Purpose: GetFile: FileOpen/FileRead/FileClose in sequence and write the content to dst
// C: int iec_client_file_get(IecClient *client, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_file_get", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### MMS client: control blocks and setting groups

#### `iec_client_get_rcb`

Purpose: Read current attributes of a buffered or unbuffered report control block. Any item failure fails the whole call.

```java
// Purpose: Read current attributes of a buffered or unbuffered report control block. Any item failure fails the whole call.
// C: int iec_client_get_rcb(IecClient *client, const char *domain, const char *item, IecRcbInfo *info);
down(linker, "iec_client_get_rcb", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_get_gocb`

Purpose: Read current attributes of a GOOSE control block

```java
// Purpose: Read current attributes of a GOOSE control block
// C: int iec_client_get_gocb(IecClient *client, const char *domain, const char *item, IecGoCbInfo *info);
down(linker, "iec_client_get_gocb", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_get_svcb`

Purpose: Read current attributes of a multicast or unicast sampled-value control block

```java
// Purpose: Read current attributes of a multicast or unicast sampled-value control block
// C: int iec_client_get_svcb(IecClient *client, const char *domain, const char *item, IecSvCbInfo *info);
down(linker, "iec_client_get_svcb", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_get_sgcb`

Purpose: Read current attributes of a setting-group control block

```java
// Purpose: Read current attributes of a setting-group control block
// C: int iec_client_get_sgcb(IecClient *client, const char *domain, const char *item, IecSgCbInfo *info);
down(linker, "iec_client_get_sgcb", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_sg_select_active`

Purpose: Switch the setting group currently in effect; group numbers start at 1

```java
// Purpose: Switch the setting group currently in effect; group numbers start at 1
// C: int iec_client_sg_select_active(IecClient *client, const char *domain, const char *item, uint32_t sg);
down(linker, "iec_client_sg_select_active", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_sg_select_edit`

Purpose: Select the setting group to edit; group numbers start at 1

```java
// Purpose: Select the setting group to edit; group numbers start at 1
// C: int iec_client_sg_select_edit(IecClient *client, const char *domain, const char *item, uint32_t sg);
down(linker, "iec_client_sg_select_edit", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_sg_confirm`

Purpose: Confirm the edit group; new settings are read only after switching to the active group

```java
// Purpose: Confirm the edit group; new settings are read only after switching to the active group
// C: int iec_client_sg_confirm(IecClient *client, const char *domain, const char *item);
down(linker, "iec_client_sg_confirm", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_get_lcb`

Purpose: Read current attributes of a log control block

```java
// Purpose: Read current attributes of a log control block
// C: int iec_client_get_lcb(IecClient *client, const char *domain, const char *item, IecLcbInfo *info);
down(linker, "iec_client_get_lcb", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_cb_enable`

Purpose: Enable or disable a control block: report sending, GOOSE publishing, sampled-value publishing, logging

```java
// Purpose: Enable or disable a control block: report sending, GOOSE publishing, sampled-value publishing, logging
down(linker, "iec_client_cb_enable", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_cb_enabled`

Purpose: Read whether the control block is currently enabled (0 off, 1 on)

```java
// Purpose: Read whether the control block is currently enabled (0 off, 1 on)
down(linker, "iec_client_cb_enabled", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_report_gi`

Purpose: Send GI to this report and immediately send the current data set

```java
// Purpose: Send GI to this report and immediately send the current data set
// C: int iec_client_report_gi(IecClient *client, const char *domain, const char *item);
down(linker, "iec_client_report_gi", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_report_purge`

Purpose: Clear buffered entries of a buffered report; unbuffered reports do not have this

```java
// Purpose: Clear buffered entries of a buffered report; unbuffered reports do not have this
// C: int iec_client_report_purge(IecClient *client, const char *domain, const char *item);
down(linker, "iec_client_report_purge", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_report_sync`

Purpose: Align the buffer by entry id: drop buffered reports whose number is not greater than id; unbuffered reports do not have this

```java
// Purpose: Align the buffer by entry id: drop buffered reports whose number is not greater than id; unbuffered reports do not have this
// C: int iec_client_report_sync(IecClient *client, const char *domain, const char *item, const uint8_t id[8]);
down(linker, "iec_client_report_sync", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_report_optflds`

Purpose: Set report optional fields (sequence number, timestamp, data-set name, and similar, 10 bits); cannot change while the report is enabled

```java
// Purpose: Set report optional fields (sequence number, timestamp, data-set name, and similar, 10 bits); cannot change while the report is enabled
// C: int iec_client_report_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
down(linker, "iec_client_report_optflds", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_report_trgops`

Purpose: Set report trigger options (data change, quality change, GI, and similar, 6 bits); cannot change while the report is enabled

```java
// Purpose: Set report trigger options (data change, quality change, GI, and similar, 6 bits); cannot change while the report is enabled
// C: int iec_client_report_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits);
down(linker, "iec_client_report_trgops", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_report_buftm`

Purpose: Set report buffer time (milliseconds; send when it expires); cannot change while the report is enabled

```java
// Purpose: Set report buffer time (milliseconds; send when it expires); cannot change while the report is enabled
// C: int iec_client_report_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_report_buftm", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_report_intgpd`

Purpose: Set report integrity period (milliseconds; send all data when it expires; 0 means do not send on a period); cannot change while the report is enabled

```java
// Purpose: Set report integrity period (milliseconds; send all data when it expires; 0 means do not send on a period); cannot change while the report is enabled
// C: int iec_client_report_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_report_intgpd", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_report_rptid`

Purpose: Set the report identifier string; cannot change while the report is enabled

```java
// Purpose: Set the report identifier string; cannot change while the report is enabled
// C: int iec_client_report_rptid(IecClient *client, const char *domain, const char *item, const char *rptid);
down(linker, "iec_client_report_rptid", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_report_datset`

Purpose: Set the data set associated with the report; cannot change while the report is enabled

```java
// Purpose: Set the data set associated with the report; cannot change while the report is enabled
// C: int iec_client_report_datset(IecClient *client, const char *domain, const char *item, const char *datset);
down(linker, "iec_client_report_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_gocb_mintime`

Purpose: Set the minimum GOOSE retransmission interval after an event (milliseconds); cannot change while publishing

```java
// Purpose: Set the minimum GOOSE retransmission interval after an event (milliseconds); cannot change while publishing
// C: int iec_client_gocb_mintime(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_gocb_mintime", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_gocb_maxtime`

Purpose: Set the GOOSE heartbeat retransmission interval after settling (milliseconds); cannot change while publishing

```java
// Purpose: Set the GOOSE heartbeat retransmission interval after settling (milliseconds); cannot change while publishing
// C: int iec_client_gocb_maxtime(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_gocb_maxtime", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_gocb_goid`

Purpose: Set the GOOSE application identifier; cannot change while publishing

```java
// Purpose: Set the GOOSE application identifier; cannot change while publishing
// C: int iec_client_gocb_goid(IecClient *client, const char *domain, const char *item, const char *goid);
down(linker, "iec_client_gocb_goid", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_gocb_datset`

Purpose: Set the data set associated with GOOSE; cannot change while publishing

```java
// Purpose: Set the data set associated with GOOSE; cannot change while publishing
// C: int iec_client_gocb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
down(linker, "iec_client_gocb_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_gocb_fixed`

Purpose: Set whether integers in GOOSE PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing

```java
// Purpose: Set whether integers in GOOSE PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing
// C: int iec_client_gocb_fixed(IecClient *client, const char *domain, const char *item, int enable);
down(linker, "iec_client_gocb_fixed", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_svcb_smprate`

Purpose: Set the sample rate; cannot change while publishing

```java
// Purpose: Set the sample rate; cannot change while publishing
// C: int iec_client_svcb_smprate(IecClient *client, const char *domain, const char *item, uint32_t rate);
down(linker, "iec_client_svcb_smprate", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_svcb_svid`

Purpose: Set the multicast/unicast sample identifier; cannot change while publishing

```java
// Purpose: Set the multicast/unicast sample identifier; cannot change while publishing
// C: int iec_client_svcb_svid(IecClient *client, const char *domain, const char *item, const char *svid);
down(linker, "iec_client_svcb_svid", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_svcb_smpmod`

Purpose: Set sample mode (per cycle, per second, and similar); edition 1 does not have this; cannot change while publishing

```java
// Purpose: Set sample mode (per cycle, per second, and similar); edition 1 does not have this; cannot change while publishing
// C: int iec_client_svcb_smpmod(IecClient *client, const char *domain, const char *item, uint32_t mod);
down(linker, "iec_client_svcb_smpmod", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_svcb_smpsynch`

Purpose: Set sample sync identifier: 0 not synchronized, 1 local, 2 global; cannot change while publishing

```java
// Purpose: Set sample sync identifier: 0 not synchronized, 1 local, 2 global; cannot change while publishing
// C: int iec_client_svcb_smpsynch(IecClient *client, const char *domain, const char *item, uint32_t synch);
down(linker, "iec_client_svcb_smpsynch", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_svcb_noasdu`

Purpose: Set how many sample blocks one Ethernet frame carries (1-255); cannot change while publishing

```java
// Purpose: Set how many sample blocks one Ethernet frame carries (1-255); cannot change while publishing
// C: int iec_client_svcb_noasdu(IecClient *client, const char *domain, const char *item, uint32_t n);
down(linker, "iec_client_svcb_noasdu", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_svcb_optflds`

Purpose: Set sampled-value optional fields (timestamp, sample rate, and similar, 8 bits); cannot change while publishing

```java
// Purpose: Set sampled-value optional fields (timestamp, sample rate, and similar, 8 bits); cannot change while publishing
// C: int iec_client_svcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
down(linker, "iec_client_svcb_optflds", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_svcb_fixed`

Purpose: Set whether integers in sampled-value PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing

```java
// Purpose: Set whether integers in sampled-value PDUs use fixed-length encoding; present from edition 2.1; cannot change while publishing
// C: int iec_client_svcb_fixed(IecClient *client, const char *domain, const char *item, int enable);
down(linker, "iec_client_svcb_fixed", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_svcb_datset`

Purpose: Set the data set associated with sampled values; cannot change while publishing

```java
// Purpose: Set the data set associated with sampled values; cannot change while publishing
// C: int iec_client_svcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
down(linker, "iec_client_svcb_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_lcb_trgops`

Purpose: Set log trigger options (data change and similar, 6 bits); cannot change while logging

```java
// Purpose: Set log trigger options (data change and similar, 6 bits); cannot change while logging
// C: int iec_client_lcb_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits);
down(linker, "iec_client_lcb_trgops", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_lcb_intgpd`

Purpose: Set log integrity period (milliseconds; 0 means do not log on a period); cannot change while logging

```java
// Purpose: Set log integrity period (milliseconds; 0 means do not log on a period); cannot change while logging
// C: int iec_client_lcb_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_lcb_intgpd", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_lcb_buftm`

Purpose: Set log buffer time (milliseconds); cannot change while logging

```java
// Purpose: Set log buffer time (milliseconds); cannot change while logging
// C: int iec_client_lcb_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms);
down(linker, "iec_client_lcb_buftm", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_lcb_datset`

Purpose: Set the data set associated with the log; cannot change while logging

```java
// Purpose: Set the data set associated with the log; cannot change while logging
// C: int iec_client_lcb_datset(IecClient *client, const char *domain, const char *item, const char *datset);
down(linker, "iec_client_lcb_datset", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_lcb_logref`

Purpose: Set the log reference (which log to write); empty string fails; cannot change while logging

```java
// Purpose: Set the log reference (which log to write); empty string fails; cannot change while logging
// C: int iec_client_lcb_logref(IecClient *client, const char *domain, const char *item, const char *logref);
down(linker, "iec_client_lcb_logref", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_lcb_optflds`

Purpose: Set which optional fields log entries carry (sequence number, timestamp, and similar, 8 bits); cannot change while logging

```java
// Purpose: Set which optional fields log entries carry (sequence number, timestamp, and similar, 8 bits); cannot change while logging
// C: int iec_client_lcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits);
down(linker, "iec_client_lcb_optflds", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_cb_reserve`

Purpose: Reserve a control block: unbuffered report / unicast sampled values write 0 or 1; buffered report / setting group write remaining seconds, 0 releases

```java
// Purpose: Reserve a control block: unbuffered report / unicast sampled values write 0 or 1; buffered report / setting group write remaining seconds, 0 releases
down(linker, "iec_client_cb_reserve", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_cb_reserved`

Purpose: Read reservation state: unbuffered report / unicast sampled values are 0 or 1; buffered report / setting group are remaining seconds, exclusive is -1

```java
// Purpose: Read reservation state: unbuffered report / unicast sampled values are 0 or 1; buffered report / setting group are remaining seconds, exclusive is -1
down(linker, "iec_client_cb_reserved", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_read_phyaddr`

Purpose: Read GOOSE/sampled-value destination address (MAC, priority, VLAN, application id)

```java
// Purpose: Read GOOSE/sampled-value destination address (MAC, priority, VLAN, application id)
// C: int iec_client_read_phyaddr(...);
down(linker, "iec_client_read_phyaddr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_write_phyaddr`

Purpose: Write GOOSE/sampled-value destination address; PRIORITY 0-7, VLAN-ID 0-4095; cannot change while publishing

```java
// Purpose: Write GOOSE/sampled-value destination address; PRIORITY 0-7, VLAN-ID 0-4095; cannot change while publishing
// C: int iec_client_write_phyaddr(...);
down(linker, "iec_client_write_phyaddr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### MMS client: logs and GOOSE/SV references

#### `iec_client_log_read`

Purpose: Read all entries of the named log into buf

```java
// Purpose: Read only log entries after the named entry id
// C: int iec_client_log_read(IecClient *client, const char *journal, char *buf, size_t cap);
down(linker, "iec_client_log_read", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_log_after`

Purpose: Read only log entries after the named entry id

```java
// Purpose: Read only log entries after the named entry id
// C: int iec_client_log_after(IecClient *client, const char *journal, const uint8_t *entry, size_t n, char *buf, size_t cap);
down(linker, "iec_client_log_after", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_log_clear`

Purpose: Clear the named log

```java
// Purpose: Clear the named log
// C: int iec_client_log_clear(IecClient *client, const char *journal);
down(linker, "iec_client_log_clear", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_log_status`

Purpose: Read the current log entry count

```java
// Purpose: Read the current log entry count
// C: int iec_client_log_status(IecClient *client, const char *journal, uint32_t *entries);
down(linker, "iec_client_log_status", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_log_names`

Purpose: List log names on the server

```java
// Purpose: List log names on the server
// C: int iec_client_log_names(IecClient *client, char *buf, size_t cap);
down(linker, "iec_client_log_names", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_log_by_time`

Purpose: Read log entries by start and stop time

```java
// Purpose: Read log entries by start and stop time
// C: int iec_client_log_by_time(IecClient *client, const char *journal, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap);
down(linker, "iec_client_log_by_time", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_ds_ref`

Purpose: Read member name at index of the data set attached to the control block. Fails without truncating if the buffer is too small.

```java
// Purpose: Read member name at index of the data set attached to the control block. Fails without truncating if the buffer is too small.
// C: int iec_client_ds_ref(IecClient *client, const char *domain, const char *cb, int index, char *buf, size_t cap);
down(linker, "iec_client_ds_ref", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_ds_element`

Purpose: Look up a member index in the data set, starting at 0

```java
// Purpose: Look up a member index in the data set, starting at 0
// C: int iec_client_ds_element(IecClient *client, const char *domain, const char *cb, const char *member, int *index);
down(linker, "iec_client_ds_element", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_goose_ref`

Purpose: Read member name at index of the data set attached to GOOSE

```java
// Purpose: Read member name at index of the data set attached to GOOSE
// C: int iec_client_goose_ref(IecClient *client, const char *domain, const char *gocb, int index, char *buf, size_t cap);
down(linker, "iec_client_goose_ref", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_goose_element`

Purpose: Look up a member index in the GOOSE data set

```java
// Purpose: Look up a member index in the GOOSE data set
// C: int iec_client_goose_element(IecClient *client, const char *domain, const char *gocb, const char *member, int *index);
down(linker, "iec_client_goose_element", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_sv_ref`

Purpose: Read member name at index of the data set attached to sampled values

```java
// Purpose: Read member name at index of the data set attached to sampled values
// C: int iec_client_sv_ref(IecClient *client, const char *domain, const char *svcb, int index, char *buf, size_t cap);
down(linker, "iec_client_sv_ref", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_sv_element`

Purpose: Look up a member index in the sampled-value data set

```java
// Purpose: Look up a member index in the sampled-value data set
// C: int iec_client_sv_element(IecClient *client, const char *domain, const char *svcb, const char *member, int *index);
down(linker, "iec_client_sv_element", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### MMS client: directory and definition

#### `iec_client_name_count`

Purpose: Number of named variables under this domain

```java
// Purpose: Number of named variables under this domain
// C: int iec_client_name_count(IecClient *client, const char *domain);
down(linker, "iec_client_name_count", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_names`

Purpose: List named variables under this domain, one LN$FC$DO per line

```java
// Purpose: List named variables under this domain, one LN$FC$DO per line
// C: int iec_client_names(IecClient *client, const char *domain, char *buf, size_t cap);
down(linker, "iec_client_names", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_names_of`

Purpose: List names by object class

```java
// Purpose: List the server directory (logical devices or files and similar; kind is the directory class)
// C: int iec_client_names_of(IecClient *client, const char *domain, int name_class, char *buf, size_t cap);
down(linker, "iec_client_names_of", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_directory`

Purpose: List the server directory (logical devices or files and similar; kind is the directory class)

```java
// Purpose: List the server directory (logical devices or files and similar; kind is the directory class)
// C: int iec_client_directory(IecClient *client, int kind, char *buf, size_t cap);
down(linker, "iec_client_directory", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_server_dir`

Purpose: List logical-device names on the server

```java
// Purpose: List logical-device names on the server
// C: int iec_client_server_dir(IecClient *client, char *buf, size_t cap);
down(linker, "iec_client_server_dir", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_identify`

Purpose: Read peer Identify: vendor, model, revision

```java
// Purpose: Read peer Identify: vendor, model, revision
// C: int iec_client_identify(IecClient *client, char *vendor, size_t vcap, char *model, size_t mcap, char *rev, size_t rcap);
down(linker, "iec_client_identify", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_status`

Purpose: Read server status: logical status 0 allows changes, physical status 0 means running

```java
// Purpose: Read server status: logical status 0 allows changes, physical status 0 means running
// C: int iec_client_status(IecClient *client, uint32_t *logical, uint32_t *physical);
down(linker, "iec_client_status", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_data_def`

Purpose: Read data definition: kind written as bool, int, struct, and similar

```java
// Purpose: Read data definition: kind written as bool, int, struct, and similar
// C: int iec_client_data_def(IecClient *client, const char *domain, const char *item, char *kind, size_t cap);
down(linker, "iec_client_data_def", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_ln_dir`

Purpose: List logical-node names under this logical device. Fails without truncating if the buffer is too small.

```java
// Purpose: List logical-node names under this logical device. Fails without truncating if the buffer is too small.
// C: int iec_client_ln_dir(IecClient *client, const char *domain, char *buf, size_t cap);
down(linker, "iec_client_ln_dir", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_ln_objects`

Purpose: List names under this logical node by object class (reports, data sets, and similar)

```java
// Purpose: List names under this logical node by object class (reports, data sets, and similar)
// C: int iec_client_ln_objects(IecClient *client, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
down(linker, "iec_client_ln_objects", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_data_dir`

Purpose: List data-attribute names under a data object

```java
// Purpose: List data-attribute names under a data object
// C: int iec_client_data_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap);
down(linker, "iec_client_data_dir", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_all`

Purpose: Read current values of data objects under this logical node (control blocks excluded)

```java
// Purpose: Read current values of data objects under this logical node (control blocks excluded)
// C: int iec_client_read_all(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_read_all", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_all_cb`

Purpose: List control-block names of each kind under this logical node

```java
// Purpose: List control-block names of each kind under this logical node
// C: int iec_client_all_cb(IecClient *client, const char *domain, const char *ln, char *buf, size_t cap);
down(linker, "iec_client_all_cb", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_all_cb_values`

Purpose: GetAllCBValues: read current MMS Data by control block

```java
// Purpose: GetAllCBValues: read current MMS Data by control block
// C: int iec_client_all_cb_values(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_all_cb_values", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

### MMS client: leaf read/write and control

#### `iec_client_read_n`

Purpose: Read several MMS variables at once; member Data values are laid out in dst in order. Any item failure fails the whole call.

```java
// Purpose: Read several MMS variables at once; member Data values are laid out in dst in order. Any item failure fails the whole call.
// C: int iec_client_read_n(IecClient *client, const char *domain, const char *const *items, int nitem, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_read_n", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_write_n`

Purpose: Write several MMS variables at once

```java
// Purpose: Write several MMS variables at once
// C: int iec_client_write_n(IecClient *client, const char *domain, const char *const *items, int nitem, const uint8_t *values, size_t len);
down(linker, "iec_client_write_n", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_bool`

Purpose: Read an MMS Boolean leaf

```java
// Purpose: Read an MMS Boolean leaf
// C: int iec_client_read_bool(IecClient *client, const char *domain, const char *item, int *value);
// Already wrapped: client.readBool(domain, item)
down(linker, "iec_client_read_bool", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_write_bool`

Purpose: Write an MMS Boolean leaf

```java
// Purpose: Write an MMS Boolean leaf
// C: int iec_client_write_bool(IecClient *client, const char *domain, const char *item, int value);
// Already wrapped: client.writeBool(domain, item, v)
down(linker, "iec_client_write_bool", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_float`

Purpose: Read an MMS float leaf

```java
// Purpose: Read an MMS float leaf
// C: int iec_client_read_float(IecClient *client, const char *domain, const char *item, float *value);
// Already wrapped: client.readFloat(domain, item)
down(linker, "iec_client_read_float", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_write_float`

Purpose: Write an MMS float leaf

```java
// Purpose: Write an MMS float leaf
// C: int iec_client_write_float(IecClient *client, const char *domain, const char *item, float value);
// Already wrapped: client.writeFloat(domain, item, f)
down(linker, "iec_client_write_float", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_double`

Purpose: Read an MMS FLOAT64 leaf; a 32-bit float is promoted to double

```java
// Purpose: Read an MMS FLOAT64 leaf; a 32-bit float is promoted to double
// C: int iec_client_read_double(IecClient *client, const char *domain, const char *item, double *value);
down(linker, "iec_client_read_double", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_write_double`

Purpose: Write an MMS FLOAT64 leaf

```java
// Purpose: Write an MMS FLOAT64 leaf
// C: int iec_client_write_double(IecClient *client, const char *domain, const char *item, double value);
down(linker, "iec_client_write_double", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_read_uint`

Purpose: Read an MMS unsigned-integer leaf

```java
// Purpose: Read an MMS unsigned-integer leaf
// C: int iec_client_read_uint(IecClient *client, const char *domain, const char *item, uint32_t *value);
down(linker, "iec_client_read_uint", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_write_uint`

Purpose: Write an MMS unsigned-integer leaf

```java
// Purpose: Write an MMS unsigned-integer leaf
// C: int iec_client_write_uint(IecClient *client, const char *domain, const char *item, uint32_t value);
down(linker, "iec_client_write_uint", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_int`

Purpose: Read an MMS signed-integer leaf

```java
// Purpose: Read an MMS signed-integer leaf
// C: int iec_client_read_int(IecClient *client, const char *domain, const char *item, int32_t *value);
down(linker, "iec_client_read_int", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_write_int`

Purpose: Write an MMS signed-integer leaf

```java
// Purpose: Write an MMS signed-integer leaf
// C: int iec_client_write_int(IecClient *client, const char *domain, const char *item, int32_t value);
down(linker, "iec_client_write_int", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_read_int64`

Purpose: Read INT64; a shorter INTEGER is promoted to int64

```java
// Purpose: Read INT64; a shorter INTEGER is promoted to int64
// C: int iec_client_read_int64(IecClient *client, const char *domain, const char *item, int64_t *value);
down(linker, "iec_client_read_int64", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_write_int64`

Purpose: Write INT64; a value outside int32 written to an INT32 leaf is rejected

```java
// Purpose: Write INT64; a value outside int32 written to an INT32 leaf is rejected
// C: int iec_client_write_int64(IecClient *client, const char *domain, const char *item, int64_t value);
down(linker, "iec_client_write_int64", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_read_int128`

Purpose: Read INT128; a shorter INTEGER is sign-extended to 16 bytes

```java
// Purpose: Read INT128; a shorter INTEGER is sign-extended to 16 bytes
// C: int iec_client_read_int128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
down(linker, "iec_client_read_int128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_write_int128`

Purpose: Write INT128; a value wider than the target leaf is rejected

```java
// Purpose: Write INT128; a value wider than the target leaf is rejected
// C: int iec_client_write_int128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]);
down(linker, "iec_client_write_int128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_read_uint64`

Purpose: Read INT64U; a shorter Unsigned is promoted to uint64

```java
// Purpose: Read INT64U; a shorter Unsigned is promoted to uint64
// C: int iec_client_read_uint64(IecClient *client, const char *domain, const char *item, uint64_t *value);
down(linker, "iec_client_read_uint64", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_write_uint64`

Purpose: Write INT64U; a value outside uint32 written to an INT32U leaf is rejected

```java
// Purpose: Write INT64U; a value outside uint32 written to an INT32U leaf is rejected
// C: int iec_client_write_uint64(IecClient *client, const char *domain, const char *item, uint64_t value);
down(linker, "iec_client_write_uint64", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_uint128`

Purpose: Read INT128U; a shorter Unsigned is zero-extended to 16 bytes

```java
// Purpose: Read INT128U; a shorter Unsigned is zero-extended to 16 bytes
// C: int iec_client_read_uint128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
down(linker, "iec_client_read_uint128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_write_uint128`

Purpose: Write INT128U; a value wider than the target leaf is rejected

```java
// Purpose: Write INT128U; a value wider than the target leaf is rejected
// C: int iec_client_write_uint128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]);
down(linker, "iec_client_write_uint128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_write_control`

Purpose: Write the control structure (control value, origin, sequence number, timestamp, test, check)

```java
// Purpose: Write the control structure (control value, origin, sequence number, timestamp, test, check)
// C: int iec_client_write_control(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check);
down(linker, "iec_client_write_control", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_write_control_tm`

Purpose: Timed control: write a control structure with an operate time; state changes only at that time

```java
// Purpose: Timed control: write a control structure with an operate time; state changes only at that time
// C: int iec_client_write_control_tm(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]);
down(linker, "iec_client_write_control_tm", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_control_note`

Purpose: Take the failure cause or success-end notice piggybacked on the last control

```java
// Purpose: Take the failure cause or success-end notice piggybacked on the last control
// C: int iec_client_control_note(const IecClient *client, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_control_note", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_parse_control_note`

Purpose: Decode a control information report: failure cause or success-end notice

```java
// Purpose: Decode a control information report: failure cause or success-end notice
down(linker, "iec_parse_control_note", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_parse_control_note`

Purpose: Decode this client's last control information report

```java
// Purpose: Decode this client's last control information report
down(linker, "iec_client_parse_control_note", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_bitstr`

Purpose: Read an MMS bit-string leaf

```java
// Purpose: Read an MMS bit-string leaf
// C: int iec_client_read_bitstr(IecClient *client, const char *domain, const char *item, uint32_t *bits);
down(linker, "iec_client_read_bitstr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_write_bitstr`

Purpose: Write an MMS bit-string leaf

```java
// Purpose: Write an MMS bit-string leaf
// C: int iec_client_write_bitstr(IecClient *client, const char *domain, const char *item, uint32_t bits, int bit_len);
down(linker, "iec_client_write_bitstr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_read_bitstr_bytes`

Purpose: Read an MMS bit string of any length into a byte buffer

```java
// C: int iec_client_read_bitstr_bytes(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap, int *bit_len);
down(linker, "iec_client_read_bitstr_bytes", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_write_bitstr_bytes`

Purpose: Write an MMS bit string of any length

```java
// C: int iec_client_write_bitstr_bytes(IecClient *client, const char *domain, const char *item, const uint8_t *bytes, int bit_len);
down(linker, "iec_client_write_bitstr_bytes", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_vis`

Purpose: Read an MMS visible-string leaf

```java
// Purpose: Read an MMS visible-string leaf
// C: int iec_client_read_vis(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
down(linker, "iec_client_read_vis", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_write_vis`

Purpose: Write an MMS visible-string leaf

```java
// Purpose: Write an MMS visible-string leaf
// C: int iec_client_write_vis(IecClient *client, const char *domain, const char *item, const char *text);
down(linker, "iec_client_write_vis", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_read_utf8`

Purpose: Read Unicode255; VisibleString is accepted as UTF-8 text

```java
// Purpose: Read Unicode255; VisibleString is accepted as UTF-8 text
// C: int iec_client_read_utf8(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
down(linker, "iec_client_read_utf8", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_write_utf8`

Purpose: Write Unicode255, encoded as MMSString (0x90)

```java
// Purpose: Write Unicode255, encoded as MMSString (0x90)
// C: int iec_client_write_utf8(IecClient *client, const char *domain, const char *item, const char *text);
down(linker, "iec_client_write_utf8", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_write_octets`

Purpose: Write an octet leaf, often used for report entry ids

```java
// Purpose: Write an octet leaf, often used for report entry ids
// C: int iec_client_write_octets(IecClient *client, const char *domain, const char *item, const uint8_t *data, size_t len);
down(linker, "iec_client_write_octets", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_octets`

Purpose: Read an MMS octet leaf

```java
// Purpose: Read an MMS octet leaf
// C: int iec_client_read_octets(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
down(linker, "iec_client_read_octets", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_read_utc`

Purpose: Read an MMS 8-byte UTC leaf

```java
// Purpose: Read an MMS 8-byte UTC leaf
// C: int iec_client_read_utc(IecClient *client, const char *domain, const char *item, uint8_t utc[8]);
down(linker, "iec_client_read_utc", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_client_write_utc`

Purpose: Write an MMS 8-byte UTC leaf

```java
// Purpose: Write an MMS 8-byte UTC leaf
// C: int iec_client_write_utc(IecClient *client, const char *domain, const char *item, const uint8_t utc[8]);
down(linker, "iec_client_write_utc", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

Call: pass the `MemoryAddress` handle to `invokeExact`; for an `int*` out-parameter, first `MemorySegment.allocateNative(4, scope)`.

#### `iec_sv_decode_n` / `iec_sv_set_noasdu`

```java
// Purpose: Decode a received report PDU and take the report id, optional fields, and member data
down(linker, "iec_sv_decode_n", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sv_set_noasdu", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_report_parse` / `iec_client_parse_report`

Purpose: `iec_report_parse` — Decode a received report PDU and take the report id, optional fields, and member data
Purpose: `iec_client_parse_report` — Read one received report and split it by optional fields

```java
// Purpose: Decode a received report PDU and take the report id, optional fields, and member data
down(linker, "iec_report_parse", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_report_inclusion", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_report_reason", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_client_parse_report", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_select`

Purpose: Normal select: read the selected-object reference; an empty reference means select failed

```java
// Purpose: Normal select: read the selected-object reference; an empty reference means select failed
down(linker, "iec_client_select", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_select_with_value`

Purpose: Select-with-value: write the control value into the select structure

```java
// Purpose: Select-with-value: write the control value into the select structure
down(linker, "iec_client_select_with_value", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_operate`

Purpose: Operate: write the operate structure and change process state

```java
// Purpose: Operate: write the operate structure and change process state
down(linker, "iec_client_operate", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_control_cancel`

Purpose: Cancel control: release the current select

```java
// Purpose: Cancel control: release the current select
down(linker, "iec_client_control_cancel", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_time_operate`

Purpose: Timed operate: switch to the operate structure, write the operate time; state changes only at that time

```java
// Purpose: Timed operate: switch to the operate structure, write the operate time; state changes only at that time
down(linker, "iec_client_time_operate", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_set_gmid`

Purpose: From Ed2.1, write gmIdentity into the ASDU; a NULL pointer removes the field

```java
// Purpose: From Ed2.1, write gmIdentity into the ASDU; a NULL pointer removes the field
// C: int iec_sv_set_gmid(IecModel *model, int index, const uint8_t gm_id[8]);
down(linker, "iec_sv_set_gmid", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_gmid`

Purpose: Read gmIdentity of the current SvCB

```java
// Purpose: Read gmIdentity of the current SvCB
// C: int iec_sv_gmid(const IecModel *model, int index, uint8_t gm_id[8]);
down(linker, "iec_sv_gmid", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sv_capture` / `iec_sv_set_qinq` / `iec_client_write_control_cmd`

```java
// Purpose: Capture the current data set into the sample queue; when noASDU>1, capture several times then publish
down(linker, "iec_sv_set_opt", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sv_capture", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sv_set_qinq", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_client_write_control_cmd", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_client_data_def_text`

Purpose: GetDataDefinition nested text, such as struct{stVal:bool}

```java
// Purpose: GetDataDefinition nested text, such as struct{stVal:bool}
down(linker, "iec_client_data_def_text", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sg_set_bitstr` / `iec_sg_get_bitstr`

Purpose: Write a bit-string setting into the current edit group

```java
// C: int iec_sg_set_bitstr(IecModel *model, const char *ref, uint32_t bits, int bit_len);
down(linker, "iec_sg_set_bitstr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sg_get_bitstr", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sg_set_bitstr_bytes", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sg_get_bitstr_bytes", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sg_set_uint128` / `iec_sg_get_uint128`

Purpose: Write an INT128U setting into the current edit group

```java
// C: int iec_sg_set_uint128(IecModel *model, const char *ref, const uint8_t be[16]);
down(linker, "iec_sg_set_uint128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sg_get_uint128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sg_set_int128` / `iec_sg_get_int128`

Purpose: Write an INT128 setting into the current edit group

```java
// C: int iec_sg_set_int128(IecModel *model, const char *ref, const uint8_t be[16]);
down(linker, "iec_sg_set_int128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sg_get_int128", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sg_set_octet` / `iec_sg_get_octet`

Purpose: Write an octet setting into the current edit group

```java
// C: int iec_sg_set_octet(IecModel *model, const char *ref, const uint8_t *data, size_t n);
down(linker, "iec_sg_set_octet", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sg_get_octet", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sg_set_utc` / `iec_sg_get_utc`

Purpose: Write a Timestamp/EntryTime setting into the current edit group

```java
// C: int iec_sg_set_utc(IecModel *model, const char *ref, const uint8_t utc[8]);
down(linker, "iec_sg_set_utc", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sg_get_utc", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sg_set_utf8` / `iec_sg_get_utf8`

Purpose: Write a Unicode setting into the current edit group

```java
// C: int iec_sg_set_utf8(IecModel *model, const char *ref, const char *text);
down(linker, "iec_sg_set_utf8", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sg_get_utf8", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sg_set_double` / `iec_sg_get_double`

Purpose: Write a FLOAT64 setting into the current edit group

```java
// C: int iec_sg_set_double(IecModel *model, const char *ref, double value);
down(linker, "iec_sg_set_double", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sg_get_double", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sg_set_uint64` / `iec_sg_get_uint64`

Purpose: Write an INT64U setting into the current edit group

```java
// C: int iec_sg_set_uint64(IecModel *model, const char *ref, uint64_t value);
down(linker, "iec_sg_set_uint64", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sg_get_uint64", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sg_set_int64` / `iec_sg_get_int64`

Purpose: Write an INT64 setting into the current edit group

```java
// C: int iec_sg_set_int64(IecModel *model, const char *ref, int64_t value);
down(linker, "iec_sg_set_int64", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
down(linker, "iec_sg_get_int64", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_sg_set_int` / `iec_sg_get_int` / `iec_sg_set_float` / `iec_sg_get_float` / `iec_sg_set_vis` / `iec_sg_get_vis`

```java
// Purpose: Write an integer setting into the current edit group. iec_sg_get_vis / iec_sg_get_utf8 return IEC_ERR_ARG if the buffer is too small, and do not truncate.
down(linker, "iec_sg_set_int", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```

#### `iec_node_substitute_int` / `iec_node_substitute_float` / `iec_node_substitute_vis`

```java
// Purpose: Substitute the leaf with an integer
down(linker, "iec_node_substitute_float", MethodType.methodType(/* map as in the table above */), FunctionDescriptor.of(/* C_INT / C_POINTER / C_VOID */));
```
