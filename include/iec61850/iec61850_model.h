/* iec61850.h：模型、节点、控制、定值组与日志接口。 */

#include <stddef.h>
#include <stdint.h>

/* 这是唯一的公开接口。C++、C#、Go、Java 都调用这份 C ABI，不再各写一套协议。
   动态库名字是 libiec61850：
   Windows 为 libiec61850.dll，Linux（含麒麟、统信 UOS、openEuler）为 libiec61850.so，
   macOS 为 libiec61850.dylib。x86、x86_64、ARM、AArch64 用同一套源码。
   句柄不透明，创建和销毁成对使用。返回 0 表示成功，负数见 IEC_ERR_*。
   常量按层分目录：comm/iec_asn.h、mms/iec_osi.h、mms/iec_mms.h、goose/iec_goose.h、
   sv/iec_sv.h、comm/iec_eth.h、acsi/iec_ctl.h、comm/iec_fc.h、comm/iec_kind.h、acsi/iec_rpt.h。
   本文件会全部包含，宏名不删。调用方仍只需 #include "iec61850/iec61850.h"。
   IEC 61850-8-1 在本库里的通讯样式（其它映射另起库，见 iec_comm_profiles）：
   - MMS 客户端/服务器：RFC 1006 TPKT + COTP，承载在 TCP/IPv4 或 TCP/IPv6 上，可再套 62351-3 TLS。
   - 站内 GOOSE：组播以太网 Ethertype IEC_ETH_GOOSE（0x88B8）。
   - 采样值：组播以太网 Ethertype IEC_ETH_SV（0x88BA）。 */

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(IEC61850_BUILD)
#define IEC_API __declspec(dllexport)  /* 导出或导入符号。静态链接时为空。 */
#elif defined(_WIN32) && defined(IEC61850_DLL)
#define IEC_API __declspec(dllimport)  /* 导出或导入符号。静态链接时为空。 */
#else
#define IEC_API  /* 导出或导入符号。静态链接时为空。 */
#endif

#define IEC_OK 0
/* 成功。 */
#define IEC_ERR -1
/* 未分类失败。 */
#define IEC_ERR_ARG -2
/* 参数为空或越界。 */
#define IEC_ERR_NOMEM -3
/* 内存不足。 */
#define IEC_ERR_PARSE -4
/* SCL 或报文无法解析。 */
#define IEC_ERR_NOT_FOUND -5
/* 找不到对象。 */
#define IEC_ERR_TYPE -6
/* 数据类型不符。 */
#define IEC_ERR_STATE -7
/* 当前状态不允许该操作，例如未使能就编码报告。 */
#define IEC_ERR_TIMEOUT -8
/* 超时。 */
#define IEC_ERR_IO -9
/* 套接字或文件读写失败。 */
#define IEC_ERR_REJECT -10
/* 对端或控制回调拒绝。 */

#define IEC_OBJREF_MAX 512
/* 对象引用缓冲长度：域名 / LN.DO 或控制块引用，含结尾 0。 */
#define IEC_VISID_MAX 256
/* RptID、GoID、svID 等可见标识缓冲长度，含结尾 0。 */
#define IEC_PW_MAX 256
/* ACSE GraphicString 口令缓冲长度，含结尾 0。最长 255。 */
#define IEC_PATH_MAX 1024  /* 路径缓冲长度，含结尾 0。 */
/* SCL Server Authentication。可组合。none 与其它位同时出现时按文件原文保留。 */
#define IEC_AUTH_NONE 0x01  /* 允许无认证关联。 */
#define IEC_AUTH_PASSWORD 0x02  /* ACSE 口令认证。 */
#define IEC_AUTH_WEAK 0x04  /* 弱认证。 */
#define IEC_AUTH_STRONG 0x08  /* 强认证。只开此项时明文 Abort，TLS 须带客户端证书。 */
#define IEC_AUTH_CERT 0x10  /* 证书认证。只开此项时明文 Abort，TLS 须带客户端证书。 */
/* GOOSE/SV 62351-6 算法。iec_goose_set_sec / iec_sv_set_sec 用。AES-GCM 同时加密 APDU。 */
#define IEC_SEC_HMAC_SHA256_128 1  /* HMAC-SHA256 截成 16 字节，密钥 32 字节。 */
#define IEC_SEC_HMAC_SHA256 2      /* HMAC-SHA256 全长 32 字节，密钥 32 字节。 */
#define IEC_SEC_AES_GMAC_128 3     /* AES-GMAC-128，密钥 16 字节。 */
#define IEC_SEC_AES_GCM_128 4      /* AES-128-GCM：加密 APDU，标签作 MAC，密钥 16 字节。 */
/* SCL Services 能力位。没写 Services 时 iec_model_services 返回全部这些位。 */
#define IEC_SVC_FILE 0x0001u  /* 文件服务 FileHandling。 */
#define IEC_SVC_GOOSE 0x0002u  /* GOOSE 发布/订阅。 */
#define IEC_SVC_SV 0x0004u  /* 采样值发布/订阅。 */
#define IEC_SVC_REPORT 0x0008u  /* 报告服务。 */
#define IEC_SVC_LOG 0x0010u  /* 日志服务。 */
#define IEC_SVC_SG 0x0020u  /* 定值组。 */
#define IEC_SVC_DYNSET 0x0040u  /* 动态数据集 CreateDataSet。 */
#define IEC_SVC_GETDIR 0x0080u     /* 目录服务 GetDirectory。 */
#define IEC_SVC_GETDEF 0x0100u     /* 读数据对象定义 GetDataObjectDefinition。 */
#define IEC_SVC_DODIR 0x0200u      /* 数据对象目录 DataObjectDirectory。 */
#define IEC_SVC_GETDS 0x0400u      /* 读数据集值 GetDataSetValue。 */
#define IEC_SVC_SETDS 0x0800u      /* 写数据集值 SetDataSetValue。 */
#define IEC_SVC_DSDIR 0x1000u      /* 数据集目录 DataSetDirectory。 */
#define IEC_SVC_RW 0x2000u         /* 数据读写 ReadWrite。 */
#define IEC_SVC_TIMER 0x4000u      /* 定时激活控制 TimerActivatedControl。 */
#define IEC_SVC_GETCB 0x8000u      /* 读控制块值 GetCBValues。 */
#define IEC_SVC_GSEDIR 0x00010000u /* GOOSE/SV 目录 GSEDir。 */
#define IEC_SVC_SGEDIT 0x00020000u /* 定值组编辑 SGEdit。 */
#define IEC_SVC_CONFSG 0x00040000u /* 定值组组态 ConfSG。 */
#define IEC_SVC_LDNAME 0x00080000u /* 逻辑设备名组态 ConfLdName。 */
#define IEC_SVC_ALL 0x000fffffu  /* 上述 Services 能力位的全集。 */

/* ClientServices 能力位。没写 ClientServices 时 iec_model_client_services 返回 0。 */
#define IEC_CLI_GOOSE 0x0001u  /* 客户端可订 GOOSE。 */
#define IEC_CLI_BUF_RPT 0x0002u  /* 客户端可收缓冲报告。 */
#define IEC_CLI_UNBUF_RPT 0x0004u  /* 客户端可收非缓冲报告。 */
#define IEC_CLI_READ_LOG 0x0008u  /* 客户端可读日志。 */
#define IEC_CLI_SV 0x0010u  /* 客户端可订采样值。 */
#define IEC_CLI_LDNAME 0x0020u

/* RedProt 位。没写 RedProt 时 iec_model_red_prot 返回 0。 */
#define IEC_RED_HSR 0x0001u  /* 冗余协议 HSR。 */
#define IEC_RED_PRP 0x0002u  /* 冗余协议 PRP。 */
#define IEC_RED_RSTP 0x0004u  /* 冗余协议 RSTP。 */

/* TimeSyncProt 位。没写 TimeSyncProt 时返回 0；写了则 sntp 缺省 true。 */
#define IEC_TSYNC_SNTP 0x0001u  /* 对时 SNTP。本库只记下声明。 */
#define IEC_TSYNC_PTP 0x0002u   /* IEC 61850-9-3 PTP 对时。 */
#define IEC_TSYNC_C37 0x0004u   /* IEEE C37.238 对时。 */
#define IEC_TSYNC_OTHER 0x0008u  /* 其它对时方式。 */
/* SCL *Settings 的 Dyn/Conf/Fix。iec_model_cb_setting 用。 */
#define IEC_CBSET_DYN 0  /* 控制块属性可动态改。 */
#define IEC_CBSET_CONF 1  /* 控制块属性按组态固定，运行中受限。 */
#define IEC_CBSET_FIX 2
/* iec_model_cb_setting 的 kind。 */
#define IEC_CBSET_RPT_ID 0  /* ReportSettings.rptID。 */
#define IEC_CBSET_RPT_DS 1  /* ReportSettings.datSet。 */
#define IEC_CBSET_RPT_OPT 2  /* ReportSettings.optFields。 */
#define IEC_CBSET_RPT_BUF 3  /* ReportSettings.bufTime。 */
#define IEC_CBSET_RPT_TRG 4  /* ReportSettings.trgOps。 */
#define IEC_CBSET_RPT_INTG 5  /* ReportSettings.intgPd。 */
#define IEC_CBSET_LOG_ENA 6  /* LogSettings.logEna。 */
#define IEC_CBSET_LOG_DS 7  /* LogSettings.datSet。 */
#define IEC_CBSET_LOG_TRG 8  /* LogSettings.trgOps。 */
#define IEC_CBSET_LOG_INTG 9  /* LogSettings.intgPd。 */
#define IEC_CBSET_GO_ID 10  /* GSESettings.appID / GoID。 */
#define IEC_CBSET_GO_DS 11  /* GSESettings.datSet。 */
#define IEC_CBSET_SV_ID 12  /* SMVSettings.svID。 */
#define IEC_CBSET_SV_DS 13  /* SMVSettings.datSet。 */
#define IEC_CBSET_SV_OPT 14  /* SMVSettings.optFields。 */
#define IEC_CBSET_SV_RATE 15  /* SMVSettings.smpRate。 */
#define IEC_CBSET_SV_ASDU 16
/* TLS 证书和私钥路径缓冲长度，含结尾 0。 */

#define IEC_KA_IDLE 20
/* TCP keepalive 空闲秒，装置/主站共用缺省。 */
#define IEC_KA_INTVL 5
/* keepalive 探测间隔秒。 */
#define IEC_KA_CNT 2
/* keepalive 探测次数。 */

/* 标签/枚举按层分文件：同一数值（如 0x83）在 GOOSE、SV、MMS Data 里名字不同。
   仍只需 #include "iec61850/iec61850.h"；也可只含某一层，如 "iec61850/mms/iec_mms.h"。 */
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
#include "comm/iec_edition.h"

/* 不透明句柄。调用方不能访问内部字段。 */
typedef struct IecModel IecModel;
typedef struct IecNode IecNode;
typedef struct IecServer IecServer;
typedef struct IecClient IecClient;

/* 一次控制命令。bool 和 dbpos 哪一个有效，由对应的 *_valid 决定。 */
typedef struct IecCtlCmd {
  int service;           /* IEC_CTL_SELECT、OPERATE 或 CANCEL。 */
  int test;              /* 非 0 表示测试，不改状态值。 */
  int bool_valid;        /* 非 0 表示 ctlVal 是布尔。 */
  int bool_value;        /* 布尔控制值。 */
  int dbpos_valid;       /* 非 0 表示 ctlVal 是双点。 */
  int dbpos;             /* 双点位置：2 合，1 分。 */
  int int_valid;         /* 非 0 表示 ctlVal 是整数（INC 等）。 */
  int32_t int_value;     /* 整数控制值。 */
  int float_valid;       /* 非 0 表示 ctlVal 是浮点（APC 等）。 */
  float float_value;     /* 浮点控制值。 */
  uint8_t ctl_num;       /* 控制序号 ctlNum。 */
  int or_cat;            /* origin.orCat，见 IEC_ORCAT_*。 */
  int or_len;            /* orIdent 有效字节数。 */
  uint8_t or_ident[64];  /* 命令来源标识 origin.orIdent，八位组 */
  uint8_t t[8];          /* 命令时间 T */
  int check_valid;       /* 非 0 表示带了 Check。 */
  uint32_t check_bits;   /* Check。bit0 同期，bit1 联锁。栈先按模型叶子判定，再交给 IecCtlFn。 */
  int oper_tm_valid;     /* 非 0 表示 TimeActivatedOperate，时间在 oper_tm */
  uint8_t oper_tm[8];    /* 激活时刻，8 字节 UTC */
  uint32_t client_id;    /* 区分选择对象的客户端。 */
  const char *ref;       /* 对象引用，形如 domain/LN.DO。 */
} IecCtlCmd;

/* 最近一次 ACSI 服务跟踪（7-2 Ed2）。SCL 有 FC=SR 叶子时同步写入。 */
typedef struct IecTrk {
  char obj_ref[IEC_OBJREF_MAX]; /* 对象引用 domain/LN.DO 或控制块引用 */
  int service;       /* IEC_TRK_*：IEC_CTL_SELECT、OPERATE 或 CANCEL。 */
  int error;         /* 非 0 表示服务失败 */
  int add_cause;     /* 附加原因 IEC_CAUSE_* */
  int or_cat;            /* origin.orCat：origin.orCat，见 IEC_ORCAT_*。 */
  int or_len;            /* orIdent 有效字节数 */
  uint8_t or_ident[64];  /* origin.orIdent 八位组 */
  uint8_t ctl_num;       /* ctlNum：控制序号 ctlNum。 */
  uint8_t t[8];          /* 记录时刻 UTC */
  int test;              /* Oper.Test：非 0 表示测试，不改状态值。 */
  int check_valid;       /* 非 0 表示带了 Check */
  uint32_t check_bits;   /* Check，见 IEC_CHK_* */
  int bool_valid;        /* ctlVal 布尔有效 */
  int bool_value;        /* ctlVal 布尔 */
  int int_valid;         /* ctlVal 整数有效 */
  int32_t int_value;     /* ctlVal 整数 */
  int float_valid;       /* ctlVal 浮点有效 */
  float float_value;     /* ctlVal 浮点 */
  int dbpos_valid;       /* ctlVal 双点有效 */
  int dbpos;             /* 2 合 1 分 */
} IecTrk;

/* GetBRCBValues / GetURCBValues。item 是 LN$BR$名 或 LN$RP$名。 */
typedef struct IecRcbInfo {
  char rpt_id[IEC_OBJREF_MAX]; /* 报告标识 RptID；缺省由域名拼出时按对象引用长度 */
  char datset[IEC_OBJREF_MAX]; /* 关联数据集 DatSet，形如 domain/LN$名 */
  int enabled;         /* 是否使能 RptEna */
  int buffered;        /* 非 0 表示缓冲报告 BRCB */
  uint32_t conf_rev;   /* 配置版本 ConfRev */
  uint32_t buf_tm;     /* 缓冲时间 BufTm，毫秒 */
  uint32_t intg_pd;    /* 完整性周期 IntgPd，毫秒 */
  uint32_t optflds;    /* 可选字段 OptFlds 位串 */
  uint32_t trgops;     /* 触发选项 TrgOps 位串 */
  uint32_t sq_num;     /* SqNum：同一状态下的重传序号。 */
  int32_t resv_tms;    /* BRCB ResvTms 剩余秒，URCB 为 0 */
  uint8_t entry_id[8]; /* 最旧一条 EntryID，没有则为 0 */
  uint8_t owner[64];   /* Owner 八位组，8-1 最长 64 */
  uint8_t owner_n;     /* Owner 有效长度 */
  int gi;              /* 读 GI 恒为 0 */
  int purge_buf;       /* 读 PurgeBuf 恒为 0 */
  int resv;            /* URCB Resv；BRCB 为 0 */
  uint8_t entry_time[8]; /* TimeOfEntry 转成 UTC 布局，无条目则为 0 */
} IecRcbInfo;

/* GetGoCBValues。item 是 LN$GO$名。含 DstAddress（PHYCOMADDR）。 */
typedef struct IecGoCbInfo {
  char go_id[IEC_VISID_MAX]; /* GOOSE 应用标识 GoID */
  char datset[IEC_OBJREF_MAX]; /* 关联数据集 DatSet，形如 domain/LN$名 */
  int enabled;         /* 是否发布 GoEna */
  int nds_com;         /* 需要组态 NdsCom */
  uint32_t conf_rev;   /* 配置版本 ConfRev */
  uint32_t min_ms;     /* 最短重传间隔 MinTime，毫秒 */
  uint32_t max_ms;     /* 稳定后重传间隔 MaxTime，毫秒 */
  uint8_t mac[6];      /* 目的 MAC */
  uint8_t prio;        /* VLAN 优先级 */
  uint16_t vlan;       /* VLAN，0 表示不带 */
  uint16_t appid;      /* 应用标识 APPID */
  char go_cb_ref[IEC_OBJREF_MAX]; /* GoCBRef：domain/LN$GO$name */
  int fixed_offs;      /* 第 2.1 版起：GOOSE 整数是否定长编码；更早版本读不到 */
} IecGoCbInfo;

/* GetMSVCBValues。item 是 LN$MS$名。含 DstAddress。SvCBRef 从 Ed2 起。 */
typedef struct IecSvCbInfo {
  char sv_id[IEC_VISID_MAX]; /* 采样标识 MsvID / UsvID */
  char datset[IEC_OBJREF_MAX]; /* 关联数据集 DatSet，形如 domain/LN$名 */
  int enabled;         /* 是否发布 SvEna */
  uint32_t conf_rev;   /* 配置版本 ConfRev */
  uint32_t smp_rate;   /* 采样率 SmpRate，本库与 SCL smpRate 同一字段 */
  uint32_t smp_mod;    /* 采样模式 SmpMod：0 按周波，1 按秒，2 按秒无同步要求 */
  uint32_t smp_synch;  /* 同步标识 SmpSynch：0 未同步，1 本地，2 全局 */
  uint8_t mac[6];      /* 目的 MAC；单播 USVCB 不是组播地址 */
  uint8_t prio;        /* VLAN 优先级 */
  uint16_t vlan;       /* VLAN 号 */
  uint16_t appid;      /* 应用标识 APPID */
  uint32_t noasdu;     /* 一帧 ASDU 个数 noASDU */
  uint32_t optflds;    /* OptFlds，见 IEC_SVOPT_* */
  int resv;            /* USVCB.Resv；MSVCB 为 0 */
  int fixed_offs;      /* 第 2.1 版起：采样值整数是否定长编码；更早版本读不到 */
  char sv_cb_ref[IEC_OBJREF_MAX]; /* SvCBRef：domain/LN$MS|US$name；Ed1 为空 */
} IecSvCbInfo;

/* GetSGCBValues。item 固定是 LN$SP$SGCB。 */
typedef struct IecSgCbInfo {
  uint32_t num;        /* 定值组个数 NumOfSG */
  uint32_t act;        /* 当前激活组 ActSG，从 1 起 */
  uint32_t edit;       /* 正在编辑的组 EditSG，0 表示没有 */
  uint8_t lact_tm[8];  /* 最近一次切换激活组的 UTC（LActTm） */
  int32_t resv_tms;    /* Ed2.1 ResvTms 剩余秒，0 表示未预留 */
  int cnf_edit;        /* CnfEdit：读恒为 0；写 1 才确认编辑组 */
} IecSgCbInfo;

/* GetLCBValues。item 是 LN$LG$名。 */
typedef struct IecLcbInfo {
  char datset[IEC_OBJREF_MAX]; /* 关联数据集 DatSet，形如 domain/LN$名 */
  char log_ref[IEC_OBJREF_MAX]; /* 日志引用 LogRef，形如 domain/日志名 */
  int enabled;         /* 是否记日志 LogEna */
  uint32_t trgops;     /* 触发选项 TrgOps */
  uint32_t intg_pd;    /* 完整性周期 IntgPd，毫秒 */
  uint32_t buf_tm;     /* 缓冲时间 BufTm，毫秒 */
  uint8_t old_entr[8]; /* OldEntr 最旧条目标识 */
  uint8_t new_entr[8]; /* NewEntr 最新条目标识 */
  uint8_t old_tm[8];   /* OldEntrTm */
  uint8_t new_tm[8];   /* NewEntrTm */
  uint32_t optflds;    /* 日志条目可选字段，8 位 */
} IecLcbInfo;

/* 控制回调。user 是挂钩时传入的指针；cmd 是本次命令；add_cause 由回调填写附加原因。
   返回非 0 表示拒绝。 */
typedef int (*IecCtlFn)(void *user, const IecCtlCmd *cmd, int *add_cause);
/* GOOSE 或采样值发出一帧时调用。user 是挂钩指针；frame/len 是完整以太网帧。 */
typedef void (*IecFrameFn)(void *user, const uint8_t *frame, size_t len);
/* 数据变化回调。user 是挂钩指针；node 是变化的叶子；reason 是 IEC_TRG_* 组合。 */
typedef void (*IecDataFn)(void *user, IecNode *node, int reason);
/* 关联建立或拆除。connected 非 0 为已关联；client_id 与控制里同一编号。 */
typedef void (*IecAssocFn)(void *user, uint32_t client_id, int connected);

/* 诊断日志。库自己不写文件、不打印控制台。
   成功/失败仍以函数返回值（IEC_OK / IEC_ERR_*）为准；日志只给调用方看现场。
   挂钩为空时全部丢弃。挂钩在调用该接口的同一线程执行。
   level 见 IEC_LOG_*；api 是 C 函数名；file/line 是库源码位置；msg 是说明。 */
enum {
  IEC_LOG_ERROR = 1, /* 失败，对应返回负数 */
  IEC_LOG_WARN = 2,  /* 可恢复，如连接满、超时 */
  IEC_LOG_INFO = 3,  /* 装模型、监听、关联等关键步骤 */
  IEC_LOG_DEBUG = 4  /* 报文级细节，热路径默认不上报 */
};
typedef void (*IecLogFn)(void *user, int level, const char *api, const char *file, int line, const char *msg);
/* 安装日志挂钩。fn 为 NULL 表示库不再上报。user 原样传给 fn。 */
IEC_API void iec_set_log_hook(IecLogFn fn, void *user);
/* 只上报 level 小于等于该值的记录。缺省 IEC_LOG_INFO。GOOSE/SV 热路径只用 ERROR。 */
IEC_API void iec_set_log_level(int level);
/* 当前日志上报上限。 */
IEC_API int iec_log_level(void);
/* 把日志级别数值译成短名。 */
IEC_API const char *iec_log_level_name(int level);

/* 库版本，静态字符串，不要释放。 */
IEC_API const char *iec_version(void);
/* 本库实现的 8-1 通讯剖面（IPv4/IPv6 MMS、TLS、GOOSE、SV）。静态串，不要释放。 */
IEC_API const char *iec_comm_profiles(void);
/* 功能约束两字母名，如 ST。未知返回空串。 */
IEC_API const char *iec_fc_name(int fc);
/* 数据种类短名，如 bool。未知返回空串。 */
IEC_API const char *iec_kind_name(int kind);
/* 把错误码译成短句。未知码也返回可读文本。 */
IEC_API const char *iec_strerror(int err);
/* 上线自检：版本表、短名解析、关键能力位。失败返回负数。 */
IEC_API int iec_comm_ready(void);

/* 把当前 UTC 写入 utc[8]。布局见 iec_time_from_unix。 */
IEC_API void iec_time_now(uint8_t utc[8]);
/* 由 Unix 秒 seconds、微秒 usec 组装 8 字节 UTC。not_sync 非 0 时置时钟未同步位。 */
IEC_API void iec_time_from_unix(uint32_t seconds, uint32_t usec, int not_sync, uint8_t utc[8]);
/* 从 8 字节 UTC 取出 Unix 秒。utc 可空，返回 0。分数和品质忽略。 */
IEC_API uint32_t iec_time_to_unix(const uint8_t utc[8]);
/* 写 UTC 第 8 字节时间品质：闰秒已知、时钟故障、未同步、精度（0–24 有效位，31 未规定）。 */
IEC_API void iec_time_set_quality(uint8_t utc[8], int leap_known, int clock_fail, int not_sync, int accuracy);
/* 读时间精度（低 5 位）。utc 可空，返回 31。 */
IEC_API int iec_time_accuracy(const uint8_t utc[8]);
/* 时钟未同步位。 */
IEC_API int iec_time_not_sync(const uint8_t utc[8]);
/* 单调毫秒，用于超时和重传，会回绕。 */
IEC_API uint32_t iec_mono_ms(void);

/* 创建空模型。失败返回 NULL。 */
IEC_API IecModel *iec_model_create(void);
/* 释放模型以及它拥有的报告缓冲、日志和文件副本。传入 NULL 无效果。 */
IEC_API void iec_model_destroy(IecModel *model);
/* 从 SCL 文件装入。只装第一个 IED 的第一个带 Server 的 AccessPoint。path 按操作系统本地编码。
   同一模型已经装过返回 IEC_ERR_STATE。装入失败时模型恢复为空。
   schema 没有的子元素或属性装入失败。Services、Substation、Line、Process 内部未知子元素也失败。ctlModel 初值只能 0 到 4；sboClass/cmdQual 只能 0 或 1。
   Unicode 的 Val 必须是合法 UTF-8；VisibleString 的 Val 只能是 ISO 646 可打印字符。
   GOOSESecurity/SMVSecurity 按 schema 装入，内部未知子元素或属性仍失败。SCL 正文必须是合法 UTF-8，且不能夹 0。
   SettingControl 的 resvTms 秒数换成毫秒不能超过 32 位。EnumVal 的 ord 必须落在 INT32 内。
   未登记的元素名装入失败。 */
/* 从 SCL 文件装入模型；只装第一个 IED 的第一个带 Server 或 ServerAt 的 AccessPoint。 */
IEC_API int iec_model_load_file(IecModel *model, const char *path);
/* 从内存中的 SCL 文本装入。xml 是正文，len 是字节数，不要求以 0 结尾。
   同一模型已经装过返回 IEC_ERR_STATE。装入失败时模型恢复为空。
   schema 没有的子元素或属性装入失败。Services、Substation、Line、Process 内部未知子元素也失败。ctlModel 初值只能 0 到 4；sboClass/cmdQual 只能 0 或 1。
   Unicode 的 Val 必须是合法 UTF-8；VisibleString 的 Val 只能是 ISO 646 可打印字符。
   GOOSESecurity/SMVSecurity 按 schema 装入，内部未知子元素或属性仍失败。SCL 正文必须是合法 UTF-8，且不能夹 0。
   未登记的元素名装入失败。预定义 CDC 缺 7-3 必备 DA 时装入失败。 */
/* 从内存中的 SCL 文本装入模型。 */
IEC_API int iec_model_load_memory(IecModel *model, const char *xml, size_t len);
/* 从 SCL 文件装入指定 IED 和 AccessPoint。ied/ap 空或空串表示第一个。找不到返回 IEC_ERR_PARSE。
   同一模型已经装过返回 IEC_ERR_STATE。装入失败时模型恢复为空。 */
IEC_API int iec_model_load_file_ied(IecModel *model, const char *path, const char *ied, const char *ap);
/* 从内存 SCL 装入指定 IED 和 AccessPoint。ied/ap 空表示第一个。
   同一模型已经装过返回 IEC_ERR_STATE。装入失败时模型恢复为空。 */
IEC_API int iec_model_load_memory_ied(IecModel *model, const char *xml, size_t len, const char *ied, const char *ap);
/* 列出 SCL 文本里全部 IED 名，每行一个。buf 装不下返回 IEC_ERR_ARG。SCL 正文必须是合法 UTF-8，且不能夹 0。 */
IEC_API int iec_scl_ied_names(const char *xml, size_t len, char *buf, size_t cap);
/* 列出某个 IED 的 AccessPoint 名。ied 空表示第一个 IED。找不到 IED 返回 IEC_ERR_NOT_FOUND。 */
IEC_API int iec_scl_ap_names(const char *xml, size_t len, const char *ied, char *buf, size_t cap);
/* 从 SCL 文件列出 IED 名。 */
IEC_API int iec_scl_ied_names_file(const char *path, char *buf, size_t cap);
/* 从 SCL 文件列出 AccessPoint 名。 */
IEC_API int iec_scl_ap_names_file(const char *path, const char *ied, char *buf, size_t cap);
/* 逻辑设备个数。MMS 域名由 ldName 或 IED 名加 inst 组成。
   SCL Services 没开 GetDirectory 时返回 0。没写 Services 时开放。 */
IEC_API int iec_model_domain_count(const IecModel *model);
/* 第 index 个域名，从 0 起。越界返回 NULL。没开 GetDirectory 返回 NULL。 */
IEC_API const char *iec_model_domain_name(const IecModel *model, int index);
/* 指定逻辑设备下的逻辑节点个数。domain 可空表示第一个 LD。找不到返回 0。
   SCL Services 没开 GetDirectory 时返回 0。没写 Services 时开放。 */
IEC_API int iec_model_ln_count(const IecModel *model, const char *domain);
/* 第 index 个逻辑节点，从 0 起。domain 可空表示第一个 LD。越界返回 NULL。没开 GetDirectory 返回 NULL。 */
IEC_API IecNode *iec_model_ln_at(IecModel *model, const char *domain, int index);
/* 指定逻辑设备下的数据集个数。domain 可空表示第一个 LD。找不到返回 0。
   SCL Services 没开 GetDirectory 时返回 0。没写 Services 时开放。 */
IEC_API int iec_model_dataset_count(const IecModel *model, const char *domain);
/* 第 index 个数据集的 MMS 名 LN$name。domain 可空表示第一个 LD。
   SCL Services 没开 GetDirectory 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_model_dataset_item(const IecModel *model, const char *domain, int index, char *item, size_t cap);
/* 数据集成员个数。item 形如 LN$name。找不到返回 0。domain 可空表示第一个 LD。
   SCL Services 没开 DataSetDirectory 时返回 0。没写 Services 时开放。 */
IEC_API int iec_model_dataset_member_count(const IecModel *model, const char *domain, const char *item);
/* 第 index 个数据集成员节点。越界或找不到返回 NULL。
   SCL Services 没开 DataSetDirectory 时返回 NULL。没写 Services 时开放。 */
IEC_API IecNode *iec_model_dataset_member_at(IecModel *model, const char *domain, const char *item, int index);
/* 非 0 表示 CreateDataSet 建的可删数据集。SCL 装入的和找不到返回 0。domain 可空表示第一个 LD。
   SCL Services 没开 DataSetDirectory 时返回 0。没写 Services 时开放。 */
IEC_API int iec_model_dataset_dynamic(const IecModel *model, const char *domain, const char *item);
/* 装置侧 CreateDataSet。item 形如 LN$name。members 是 nmem 个 MMS 成员名。至少要有一个成员。同名已存在返回 IEC_ERR_STATE。
   DynDataSet 没写 max 或 maxAttributes 时分别按 256 封顶。同一成员出现两次返回 IEC_ERR_ARG。 */
IEC_API int iec_model_dataset_create(IecModel *model, const char *domain, const char *item,
                                    const char *const *members, int nmem);
/* 装置侧 DeleteDataSet。只能删 CreateDataSet 建的，且不能仍被报告/GOOSE/SV/日志引用。 */
IEC_API int iec_model_dataset_delete(IecModel *model, const char *domain, const char *item);
/* 装置侧改 SCL 装入的预配置数据集。item 形如 LN$name。members 是 nmem 个 MMS 成员名，至少 1 个。
   ConfDataSet modify=false、动态数据集、或引用它的报告/GOOSE/SV/日志仍使能时返回 IEC_ERR_STATE。
   成员重复或超过 ConfDataSet maxAttributes 返回 IEC_ERR_ARG。改成功后引用它的 RCB/GoCB/SVCB ConfRev 加一，BRCB 缓冲清空。 */
/* 装置侧改预配置数据集的成员。 */
IEC_API int iec_model_dataset_modify(IecModel *model, const char *domain, const char *item,
                                    const char *const *members, int nmem);
/* 装置侧 GetDataSetValues。各成员 MMS Data 依次写入 dst；out_len 写长度，可空。
   SCL Services 没开 GetDataSetValue 时返回 IEC_ERR_STATE。 */
IEC_API int iec_model_dataset_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap,
                                  size_t *out_len);
/* 装置侧 SetDataSetValues。values/len 是各成员 MMS Data 依次拼接。按本地写入，client_id 为 0。
   每条成员必须是一条 MMS Data，条数必须等于成员数。
   SCL Services 没开 SetDataSetValue 时返回 IEC_ERR_STATE。 */
/* 装置侧 SetDataSetValues；Data 条数必须等于成员数。 */
IEC_API int iec_model_dataset_write(IecModel *model, const char *domain, const char *item, const uint8_t *values,
                                   size_t len);
/* 按 ref（domain/LN.DO.DA）查找节点。找不到返回 NULL。 */
IEC_API IecNode *iec_model_find(IecModel *model, const char *ref);
/* 按 MMS 对象名查找。item 形如 LN$FC$DO$DA；fc 写出功能约束，可空。找不到 IEC_ERR_NOT_FOUND。 */
IEC_API int iec_model_lookup_mms(IecModel *model, const char *domain, const char *item, IecNode **out, char *fc,
                                 size_t fc_cap);
/* 装置侧 GetNameList。name_class 见 IEC_NAME_*；buf 每行一个名字。domain 可空表示第一个 LD。
   SCL Services 没开 GetDirectory 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_model_names(const IecModel *model, const char *domain, int name_class, char *buf, size_t cap);
/* 装置侧 GetServerDirectory：逻辑设备域名，每行一个。服务位与 iec_model_names 相同。 */
IEC_API int iec_model_server_dir(const IecModel *model, char *buf, size_t cap);
/* 装置侧 GetLogicalDeviceDirectory：逻辑节点名，每行一个。没开 GetDirectory 返回 IEC_ERR_STATE。 */
IEC_API int iec_model_ln_dir(const IecModel *model, const char *domain, char *buf, size_t cap);
/* 装置侧 GetLogicalNodeDirectory。ln 是逻辑节点名；acsi 见 IEC_LN_*。没开 GetDirectory 返回 IEC_ERR_STATE。 */
IEC_API int iec_model_ln_objects(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf,
                                 size_t cap);
/* 装置侧 GetDataSetDirectory。item 是 LN$name；成员 MMS 名每行一个。
   SCL Services 没开 DataSetDirectory 时返回 IEC_ERR_STATE。 */
IEC_API int iec_model_dataset_dir(const IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
/* 装置侧 GetDataDirectory。item 无 $ 时列出该 LN 数据对象；否则列出第一层分量名。
   数据对象要 DataObjectDirectory；控制块要 GetCBValues，GOOSE/SV 也可走 GSEDir。没开返回 IEC_ERR_STATE。 */
IEC_API int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
/* 装置侧 GetDataDefinition。kind 写出 bool/int/struct 等短名。
   数据对象要 GetDataObjectDefinition；控制块要 GetCBValues，GOOSE/SV 也可走 GSEDir。没开返回 IEC_ERR_STATE。 */
IEC_API int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap);
/* 装置侧 GetDataDefinition 文本，如 struct{stVal:bool,q:bitstr,t:utc}。
   服务位与 iec_model_data_def 相同。 */
IEC_API int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap);
/* 装置侧 GetDataValues。无 $ 读整 LN；一个 $ 读数据集；否则读该对象。
   成功读完后，transient 数据对象的脉冲状态回到缺省。
   读 q 时：同级叶子在取代则带 SOURCE_SUBSTITUTED；Ed2 且本 LD 的 Beh 为试验则带 TEST。
   MMS 读请求若带 specificationWithResult，内容必须是 1 字节 BOOLEAN。对象名不能空。
   数据读要 ReadWrite，数据集读要 GetDataSetValue，控制块读要 GetCBValues（GOOSE/SV 也可 GSEDir）。没开返回 IEC_ERR_STATE。 */
/* 装置侧 GetDataValues。 */
IEC_API int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap,
                                size_t *out_len);
/* 装置侧 SetDataValues。values/len 是一份 MMS Data。按本地写入，client_id 为 0。
   位串最后一个数据字节的未用位必须为 0。
   stSeld 不能写。对象已选择或挂起操作时不能写 ctlModel、sboTimeout、sboClass、operTimeout、pulseConfig。
   空闲时改 sboTimeout/sboClass/operTimeout 会立刻作用到后续选择和执行。
   ctlModel 只能写 0 到 4；sboClass/cmdQual 只能写 0 或 1；sboTimeout/operTimeout/onDur/offDur/numPls 不能为负。
   BOOLEAN 内容必须是 1 字节。FLOAT32 必须是指数宽度 8 的 5 字节，FLOAT64 必须是指数宽度 11 的 9 字节。
   UtcTime 必须是 8 字节；BinaryTime 只能是 4 或 6 字节。
   Unicode 必须是合法 UTF-8 且不能夹 0；VisibleString 只能是 ISO 646 可打印字符。
   控制块 RptID、DatSet、GoID、MsvID 等 VisibleString 属性同样检查。
   MAC、EntryID、Octet6（含 PhyComAddr 的 Addr）写入必须刚好定长；Octet8/Octet64 仍可短于上限。
   数据写要 ReadWrite，数据集写要 SetDataSetValue，控制块写跟对应报告/GOOSE/采样值/日志/定值服务。没开返回 IEC_ERR_STATE。
   写 SE 还要 SettingGroups/SGEdit。 */
/* 装置侧 SetDataValues。 */
IEC_API int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values,
                                 size_t len);
/* 装置侧 GetAllDataValues。ln 是逻辑节点名。成功读完后 transient 脉冲回到缺省。
   SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。 */
IEC_API int iec_model_read_all(IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap,
                               size_t *out_len);
/* 装置侧列出该 LN 下各类控制块 MMS 名。没开 GetDirectory 返回 IEC_ERR_STATE。 */
IEC_API int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap);
/* 装置侧 GetAllCBValues：每个控制块使能或 ActSG，MMS Data 依次写入 dst。
   没开 GetCBValues 且没开 GSEDir 时返回 IEC_ERR_STATE。只有 GSEDir 时只读 GOOSE/SV。 */
IEC_API int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst,
                                    size_t cap, size_t *out_len);
/* 装置侧 Identify。vendor/mdl/rev 可分别可空。版本串与 MMS Identify 相同。 */
IEC_API int iec_model_identify(const IecModel *model, char *vendor, size_t vcap, char *mdl, size_t mcap, char *rev,
                               size_t rcap);
/* 装置侧 GetServerStatus。logical/physical 可空。缺省 0、0。 */
IEC_API int iec_model_status(const IecModel *model, uint32_t *logical, uint32_t *physical);
/* 装置侧改 GetServerStatus。logical/physical 只能是 0～3。logical 为 1 时 MMS 写返回拒绝。 */
IEC_API int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical);
/* 控制块 DatSet 第 index 个成员 MMS 名。GoCB / SVCB / LCB / RCB 共用。
   读控制块属性要 GetCBValues；GOOSE/SV 也可走 GSEDir。没开返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf,
                             size_t cap);
/* 成员在控制块 DatSet 里的序号，从 0 起。服务位与 iec_model_ds_ref 相同。 */
IEC_API int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member,
                                 int *index);
/* SCL 的 IED 名、AccessPoint 名。没装模型时为空串。 */
IEC_API const char *iec_model_ied_name(const IecModel *model);
/* 读 SCL AccessPoint 名。 */
IEC_API const char *iec_model_ap_name(const IecModel *model);
/* ConnectedAP Address 的 IPv4。没写过则 dst 为空串。缓冲不够返回 IEC_ERR_ARG，不截断。 */
IEC_API int iec_model_ip(const IecModel *model, char *dst, size_t cap);
/* 读 ConnectedAP 的 IP-SUBNET。 */
IEC_API int iec_model_ip_subnet(const IecModel *model, char *dst, size_t cap);
/* 读 ConnectedAP 的 IP-GATEWAY。 */
IEC_API int iec_model_ip_gateway(const IecModel *model, char *dst, size_t cap);
/* ConnectedAP Address 的 IPv6。schema 要求 8 组十六进制。没写过则空串。缓冲不够失败。 */
IEC_API int iec_model_ipv6(const IecModel *model, char *dst, size_t cap);
/* 读 ConnectedAP 的 IPv6-SUBNET。 */
IEC_API int iec_model_ipv6_subnet(const IecModel *model, char *dst, size_t cap);
/* 读 ConnectedAP 的 IPv6-GATEWAY。 */
IEC_API int iec_model_ipv6_gateway(const IecModel *model, char *dst, size_t cap);
/* SCL 的 MMS-Port 或 IP-TCP-PORT。没写过返回 102。 */
IEC_API uint16_t iec_model_mms_port(const IecModel *model);
/* Server timeout 秒。没装 Server 时返回 0，表示不按 SCL 断开空闲关联。 */
IEC_API uint32_t iec_model_server_timeout(const IecModel *model);
/* Server Authentication 位，见 IEC_AUTH_*。没装 Authentication 时为 0。 */
IEC_API int iec_model_auth(const IecModel *model);
/* SCL Services 能力位，见 IEC_SVC_*。文件没写 Services 时返回 IEC_SVC_ALL。 */
IEC_API uint32_t iec_model_services(const IecModel *model);
/* ValueHandling setToRO。没写时返回 0。为 true 时允许写 valKind=RO。 */
IEC_API int iec_model_set_to_ro(const IecModel *model);
/* DynAssociation max。没写时返回 0xffffffff。 */
IEC_API uint32_t iec_model_assoc_max(const IecModel *model);
/* ConfDataSet max。没写 Services 或没写 ConfDataSet 时返回 0xffffffff。 */
IEC_API uint32_t iec_model_conf_ds_max(const IecModel *model);
/* ConfDataSet maxAttributes。没写该属性时返回 0xffffffff。 */
IEC_API uint32_t iec_model_conf_ds_attr(const IecModel *model);
/* DynDataSet max。没写 DynDataSet 时返回 0xffffffff；CreateDataSet 仍按 256 封顶。 */
IEC_API uint32_t iec_model_dyn_ds_max(const IecModel *model);
/* DynDataSet maxAttributes。没写该属性时返回 0xffffffff；CreateDataSet 仍按 256 封顶。 */
IEC_API uint32_t iec_model_dyn_ds_attr(const IecModel *model);
/* ConfDataSet modify。没写 Services 或写了 ConfDataSet 但没写 modify 时为 1。
   写了 Services 却没写 ConfDataSet 时为 0。空模型返回 0。
   为 0 时 iec_model_dataset_modify 拒绝改预配置数据集。 */
/* 读 ConfDataSet modify。没写 Services 时为 1。 */
IEC_API int iec_model_conf_ds_modify(const IecModel *model);
/* ConfReportControl / ConfLogControl / GOOSE / SMVsc 的 max。未声明时为 0xffffffff。 */
IEC_API uint32_t iec_model_rpt_max(const IecModel *model);
/* ConfReportControl maxBuf：BRCB 实例上限。没写时返回 0xffffffff。缓冲槽按 1024 条分配。 */
IEC_API uint32_t iec_model_rpt_max_buf(const IecModel *model);
/* ConfReportControl bufConf。没写时返回 0。 */
IEC_API int iec_model_rpt_buf_conf(const IecModel *model);
/* SMVsc deliveryConf。没写时返回 0。 */
IEC_API int iec_model_sv_delivery_conf(const IecModel *model);
/* ConfSG resvTms。没写时返回 0。 */
IEC_API int iec_model_sg_conf_resv(const IecModel *model);
/* CommProt ipv6。没写 CommProt 时返回 0。 */
IEC_API int iec_model_comm_ipv6(const IecModel *model);
/* FileHandling ftp / ftps。没写时返回 0。本库不实现 FTP，只记下声明。 */
IEC_API int iec_model_file_ftp(const IecModel *model);
/* 读 FileHandling ftps。 */
IEC_API int iec_model_file_ftps(const IecModel *model);
/* ClientServices 能力位，见 IEC_CLI_*。没写时返回 0。
   写了 ClientServices 时：没开 goose/sv 不能订对应 ExtRef，也不能 apply；
   maxGOOSE / maxSMV / maxAttributes 超过声明则装入失败。 */
/* 读 ClientServices 能力位。 */
IEC_API uint32_t iec_model_client_services(const IecModel *model);
/* ClientServices maxAttributes / maxReports / maxGOOSE / maxSMV。没写时返回 0xffffffff。 */
IEC_API uint32_t iec_model_client_max_attr(const IecModel *model);
/* 读 ClientServices maxReports。 */
IEC_API uint32_t iec_model_client_max_reports(const IecModel *model);
/* 读 ClientServices maxGOOSE。 */
IEC_API uint32_t iec_model_client_max_goose(const IecModel *model);
/* 读 ClientServices maxSMV。 */
IEC_API uint32_t iec_model_client_max_smv(const IecModel *model);
/* SupSubscription maxGo / maxSv。没写时返回 0xffffffff。 */
IEC_API uint32_t iec_model_sub_goose_max(const IecModel *model);
/* 读 SupSubscription maxSv。 */
IEC_API uint32_t iec_model_sub_sv_max(const IecModel *model);
/* ConfSigRef max。没写时返回 0xffffffff。 */
IEC_API uint32_t iec_model_sigref_max(const IecModel *model);
/* RedProt 位，见 IEC_RED_*。没写时返回 0。 */
IEC_API uint32_t iec_model_red_prot(const IecModel *model);
/* TimeSyncProt 位，见 IEC_TSYNC_*。没写时返回 0。本库不做 SNTP，只记下声明。 */
IEC_API uint32_t iec_model_time_sync(const IecModel *model);
/* GSESettings / SMVSettings kdaParticipant。没写时返回 0。 */
IEC_API int iec_model_goose_kda(const IecModel *model);
/* 读 SMVSettings kdaParticipant。 */
IEC_API int iec_model_sv_kda(const IecModel *model);
/* 读 ConfLogControl max。未声明时为 0xffffffff。 */
IEC_API uint32_t iec_model_log_max(const IecModel *model);
/* 读 GOOSE max。未声明时为 0xffffffff。 */
IEC_API uint32_t iec_model_goose_max(const IecModel *model);
/* 读 SMVsc max。未声明时为 0xffffffff。 */
IEC_API uint32_t iec_model_sv_max(const IecModel *model);
/* Services nameLength。没写 Services 时返回 0，表示不按 nameLength 限制。 */
IEC_API uint16_t iec_model_name_length(const IecModel *model);
/* ConfLNs fixPrefix / fixLnInst。没写 ConfLNs 时返回 0。 */
IEC_API int iec_model_conf_ln_fix_prefix(const IecModel *model);
/* 读 ConfLNs fixLnInst。 */
IEC_API int iec_model_conf_ln_fix_inst(const IecModel *model);
/* SMVSettings samplesPerSec / pdcTimeStamp / synchSrcId。没写 SMVSettings 时返回 0。 */
IEC_API int iec_model_sv_samples_per_sec(const IecModel *model);
/* 读 SMVSettings pdcTimeStamp。 */
IEC_API int iec_model_sv_pdc_timestamp(const IecModel *model);
/* 读 SMVSettings synchSrcId。 */
IEC_API int iec_model_sv_synch_src_id(const IecModel *model);
/* SMVSettings 采样率条数。没写时返回 0。 */
IEC_API int iec_model_sv_rate_count(const IecModel *model);
/* 第 index 条采样率。kind 写出 0 SmpRate、1 SamplesPerSec、2 SecPerSamples，可空。越界失败。 */
IEC_API int iec_model_sv_rate_at(const IecModel *model, int index, uint32_t *rate, int *kind);
/* SCL *Settings。kind 见 IEC_CBSET_*。返回 IEC_CBSET_DYN/CONF/FIX。
   没写对应 Settings 返回 -1，此时 MMS 仍按使能锁定。空模型或 kind 非法返回 -1。 */
IEC_API int iec_model_cb_setting(const IecModel *model, int kind);
/* ConnectedAP 第一条 PhysConn。各缓冲可空；没写过则写出空串。缓冲不够失败，不截断。 */
IEC_API int iec_model_physconn(const IecModel *model, char *type, size_t tcap, char *plug, size_t pcap, char *cable,
                               size_t ccap, char *port, size_t ocap);
/* 第 index 个报告实例的 ClientLN，每行 iedName/ldInst/LN。没写则空串。缓冲不够失败。 */
IEC_API int iec_report_clients(const IecModel *model, int index, char *buf, size_t cap);
/* 第 index 个 GoCB / SvCB 的 IEDName，每行一个订阅 IED。没写则空串。同一控制块里名字和 apRef 不能重复。 */
IEC_API int iec_goose_ied_names(const IecModel *model, int index, char *buf, size_t cap);
/* 读该 SvCB 的 IEDName，每行一个订阅 IED。 */
IEC_API int iec_sv_ied_names(const IecModel *model, int index, char *buf, size_t cap);
/* SampledValueControl/IEDName 订阅方个数。 */
IEC_API int iec_sv_sub_count(const IecModel *model, int index);
/* 第 i 个订阅 IED 名。缓冲不够失败，不截断。 */
IEC_API int iec_sv_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
/* 生效的通讯版本，见 IEC_EDITION_*（1=Ed1，2=Ed2，21=Ed2.1，22=Ed2.2=最新）。
   装 SCL 时由根元素 version/revision/release 推断；缺 schema 默认最新档；也可事后覆盖。 */
IEC_API int iec_model_scl_edition(const IecModel *model);
/* 读当前模型通讯档数值。 */
IEC_API int iec_model_edition(const IecModel *model);
/* 短名 Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat。不要释放。 */
IEC_API const char *iec_model_edition_name(const IecModel *model);
/* 按 IEC_EDITION_* 或短名覆盖通讯行为。装模型后仍可改。 */
IEC_API int iec_model_set_edition(IecModel *model, int edition);
/* 给空模型指定通讯档；装 SCL 后以 SCL 为准。 */
IEC_API int iec_model_set_edition_name(IecModel *model, const char *name);
/* 当前模型版本档是否具备 feat。compat 视为全开。 */
IEC_API int iec_model_edition_has(const IecModel *model, int feat);
/* SCL 根上的 schema：如 2007 / B / 4。与 Header 文档版本不是一回事。可空串。 */
IEC_API const char *iec_model_scl_ns_version(const IecModel *model);
/* 读 SCL 根元素 revision。 */
IEC_API const char *iec_model_scl_ns_revision(const IecModel *model);
/* 读 SCL 根元素 release。 */
IEC_API const char *iec_model_scl_ns_release(const IecModel *model);
/* Header 文档标识（工程文件版本），不是 SCL schema。可空串。 */
IEC_API const char *iec_model_scl_version(const IecModel *model);
/* 读 Header revision。 */
IEC_API const char *iec_model_scl_revision(const IecModel *model);
/* 读 Header release。 */
IEC_API const char *iec_model_scl_release(const IecModel *model);
/* Header@id。没装 SCL 时为空串。 */
IEC_API const char *iec_model_header_id(const IecModel *model);
/* MMS Identify 三字符串。空指针这一项不改。未设置时用 iec61850 / libiec61850 / 库版本。
   vendor/mdl/revision 最长 255；超长返回 IEC_ERR_ARG，不截断。 */
IEC_API int iec_model_set_identify(IecModel *model, const char *vendor, const char *mdl, const char *revision);
/* 数据变化时回调。fn 为 NULL 表示取消；user 原样传给回调。 */
IEC_API void iec_model_set_data_hook(IecModel *model, IecDataFn fn, void *user);

/* 节点名、种类、功能约束，以及子节点、下一兄弟、父节点。node 为空时返回空或 0。 */
/* 读节点短名。 */
IEC_API const char *iec_node_name(const IecNode *node);
/* 读节点数据种类。 */
IEC_API int iec_node_kind(const IecNode *node);
/* 叶子宽度：整数/无符号为 SCL 位数（8/16/24/32/64），FLOAT64 为 64，位串为位数。空节点 0。 */
IEC_API int iec_node_bit_len(const IecNode *node);
/* 可见字符串/Unicode 最大字节数（VisString64 为 64，Currency 为 3）。空节点 0。 */
IEC_API int iec_node_vis_max(const IecNode *node);
/* 八位组最大字节数（Octet64 为 64）。不是八位组或空节点 0。
   MAC、EntryID、Octet6 的 MMS 写入必须刚好这个长度。 */
IEC_API int iec_node_octet_max(const IecNode *node);
/* 读节点功能约束。 */
IEC_API const char *iec_node_fc(const IecNode *node);
/* 第一个子节点。 */
IEC_API IecNode *iec_node_child(IecNode *node);
/* 直接子节点个数。结构、数组、逻辑节点都适用；空节点 0。 */
IEC_API int iec_node_child_count(const IecNode *node);
/* 第 index 个直接子节点，从 0 起。越界或空返回 NULL。数组元素名为 "0"、"1"… */
IEC_API IecNode *iec_node_child_at(IecNode *node, int index);
/* 按短名找直接子节点。只比这一层，不走路经。找不到或参数空返回 NULL。 */
IEC_API IecNode *iec_node_child_named(IecNode *parent, const char *name);
/* 下一个兄弟节点。 */
IEC_API IecNode *iec_node_next(IecNode *node);
/* 父节点。 */
IEC_API IecNode *iec_node_parent(IecNode *node);
/* 拼出 domain/LN.DO.DA，与 iec_model_find 互逆。dst 写出引用；缓冲不够返回 IEC_ERR_ARG。 */
IEC_API int iec_node_obj_ref(IecNode *node, char *dst, size_t cap);
/* 拼出 LN$FC$DO$DA，给 MMS 对象名。缓冲不够或没有功能约束返回 IEC_ERR_ARG。 */
IEC_API int iec_node_mms_item(const IecNode *node, char *item, size_t cap);
/* 读写叶子。种类不符返回 IEC_ERR_TYPE。写入会刷新同级的 t，并通知报告和 GOOSE。
   value / bits 是要写入或读出的值；bit_len 是位数。 */
/* 写布尔叶子。 */
IEC_API int iec_node_set_bool(IecNode *node, int value);
/* 读布尔叶子。 */
IEC_API int iec_node_get_bool(const IecNode *node, int *value);
/* 写有符号整数叶子。 */
IEC_API int iec_node_set_int(IecNode *node, int32_t value);
/* 读有符号整数叶子。 */
IEC_API int iec_node_get_int(const IecNode *node, int32_t *value);
/* INT64。非 64 位叶子时，值必须落在 int32 范围内。 */
IEC_API int iec_node_set_int64(IecNode *node, int64_t value);
/* 读 64 位有符号整数叶子。 */
IEC_API int iec_node_get_int64(const IecNode *node, int64_t *value);
/* INT128。be 为 16 字节大端二进制补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_set_int128(IecNode *node, const uint8_t be[16]);
/* 读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_get_int128(const IecNode *node, uint8_t be[16]);
/* 无符号整数。定值写进当前激活组。 */
IEC_API int iec_node_set_uint(IecNode *node, uint32_t value);
/* 读无符号整数叶子。 */
IEC_API int iec_node_get_uint(const IecNode *node, uint32_t *value);
/* INT64U。非 64 位叶子时，值必须落在 uint32 范围内。 */
IEC_API int iec_node_set_uint64(IecNode *node, uint64_t value);
/* 读 64 位无符号整数叶子。 */
IEC_API int iec_node_get_uint64(const IecNode *node, uint64_t *value);
/* INT128U。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_set_uint128(IecNode *node, const uint8_t be[16]);
/* 读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_get_uint128(const IecNode *node, uint8_t be[16]);
/* 写浮点叶子。 */
IEC_API int iec_node_set_float(IecNode *node, float value);
/* 读浮点叶子。 */
IEC_API int iec_node_get_float(const IecNode *node, float *value);
/* FLOAT64。非 64 位叶子时按 float 存。 */
IEC_API int iec_node_set_double(IecNode *node, double value);
/* 读 FLOAT64 叶子。 */
IEC_API int iec_node_get_double(const IecNode *node, double *value);
/* 位串。bit 0 是第一个发出去的位。品质和双点位置用这个接口。 */
IEC_API int iec_node_set_bitstr(IecNode *node, uint32_t bits, int bit_len);
/* 读位串叶子。 */
IEC_API int iec_node_get_bitstr(const IecNode *node, uint32_t *bits, int *bit_len);
/* 任意长度位串。bytes 的 bit0 在第一字节最高位。最长 8192 位。超过 32 位须用这对接口。 */
IEC_API int iec_node_set_bitstr_bytes(IecNode *node, const uint8_t *bytes, int bit_len);
/* 读任意长度位串到字节缓冲。 */
IEC_API int iec_node_get_bitstr_bytes(const IecNode *node, uint8_t *dst, size_t cap, int *bit_len);
/* 可见字符串或 Unicode255。text 复制进模型 arena。 */
IEC_API int iec_node_set_vis(IecNode *node, const char *text);
/* 读可见字符串叶子。 */
IEC_API const char *iec_node_vis(const IecNode *node);
/* 只接受 Unicode255 叶子。种类不符返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_set_utf8(IecNode *node, const char *text);
/* 读 Unicode255 叶子。 */
IEC_API int iec_node_get_utf8(const IecNode *node, char *dst, size_t cap);
/* 八位组叶子（OctetN、orIdent、Owner）。n 是写入字节数；读时 out_n 可空。本地写入不强制 MAC/EntryID/Octet6 定长。 */
IEC_API int iec_node_set_octet(IecNode *node, const uint8_t *data, size_t n);
/* 读八位组叶子。 */
IEC_API int iec_node_get_octet(const IecNode *node, uint8_t *dst, size_t cap, size_t *out_n);
/* UTC 时间叶子（Timestamp / EntryTime）。内部 8 字节布局同 iec_time_from_unix；EntryTime 上 MMS 用 BinaryTime。 */
IEC_API int iec_node_set_utc(IecNode *node, const uint8_t utc[8]);
/* 读 UTC 或 BinaryTime 叶子。 */
IEC_API int iec_node_get_utc(const IecNode *node, uint8_t utc[8]);
/* EntryTime 叶子：6 字节 BinaryTime（当天毫秒 + 自 1984-01-01 的天数）。只接受 IEC_KIND_BTIME。 */
IEC_API int iec_node_set_btime(IecNode *node, const uint8_t btime[6]);
/* 读 EntryTime BinaryTime。 */
IEC_API int iec_node_get_btime(const IecNode *node, uint8_t btime[6]);
/* 写/读品质。quality 是 13 位；会同步同级名为 q 的位串。 */
IEC_API int iec_node_set_quality(IecNode *node, uint16_t quality);
/* 读 13 位品质。 */
IEC_API int iec_node_get_quality(const IecNode *node, uint16_t *quality);
/* 置或清品质位。mask 如 IEC_Q_TEST；on 非 0 置位，0 清位。 */
IEC_API int iec_node_set_qbit(IecNode *node, uint16_t mask, int on);
/* 取代。enabled 非 0 时 get_* 返回取代值；quality 写入取代品质。 */
IEC_API int iec_node_substitute_bool(IecNode *node, int enabled, int value, uint16_t quality);
/* 打开或关闭整数取代。 */
IEC_API int iec_node_substitute_int(IecNode *node, int enabled, int32_t value, uint16_t quality);
/* 打开或关闭浮点取代。 */
IEC_API int iec_node_substitute_float(IecNode *node, int enabled, float value, uint16_t quality);
/* 打开或关闭可见字符串取代。 */
IEC_API int iec_node_substitute_vis(IecNode *node, int enabled, const char *text, uint16_t quality);
/* 打开或关闭无符号取代。 */
IEC_API int iec_node_substitute_uint(IecNode *node, int enabled, uint32_t value, uint16_t quality);
/* 用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值。 */
IEC_API int iec_node_substitute_utc(IecNode *node, int enabled, const uint8_t utc[8], uint16_t quality);
/* 用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值。 */
IEC_API int iec_node_substitute_int64(IecNode *node, int enabled, int64_t value, uint16_t quality);
/* INT128 取代。be 为 16 字节大端补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_substitute_int128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
/* 用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值。 */
IEC_API int iec_node_substitute_uint64(IecNode *node, int enabled, uint64_t value, uint16_t quality);
/* INT128U 取代。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_substitute_uint128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
/* 用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值。 */
IEC_API int iec_node_substitute_double(IecNode *node, int enabled, double value, uint16_t quality);
/* 用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值。 */
IEC_API int iec_node_substitute_octet(IecNode *node, int enabled, const uint8_t *data, size_t n, uint16_t quality);
/* 用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值。 */
IEC_API int iec_node_substitute_bitstr(IecNode *node, int enabled, uint32_t bits, int bit_len, uint16_t quality);
/* 任意长度位串取代。bytes 排法同 iec_node_set_bitstr_bytes。 */
IEC_API int iec_node_substitute_bitstr_bytes(IecNode *node, int enabled, const uint8_t *bytes, int bit_len,
                                            uint16_t quality);
/* 用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值。 */
IEC_API int iec_node_substitute_utf8(IecNode *node, int enabled, const char *text, uint16_t quality);
/* 取代是否生效。空节点返回 0。 */
IEC_API int iec_node_sub_on(const IecNode *node);
/* 读取代品质 subQ。quality 写出 13 位。空节点或 quality 空返回 IEC_ERR_ARG。 */
IEC_API int iec_node_sub_quality(const IecNode *node, uint16_t *quality);
/* DAI、SDI 或模板 DA/BDA 的 sAddr。没写过返回空串。不要释放。 */
IEC_API const char *iec_node_saddr(const IecNode *node);
/* 该节点或其祖先数据对象是否标了 SCL transient。空节点返回 0。 */
IEC_API int iec_node_transient(const IecNode *node);
/* GOOSE/SV 仿真。enable 非 0 后以太网 reserved1 最低位和 GOOSE simulation 为真。 */
IEC_API void iec_model_set_sim(IecModel *model, int enable);
/* 读当前仿真开关（未考虑版本是否允许）。 */
IEC_API int iec_model_sim(const IecModel *model);
/* Ed2 仿真是否真正生效（版本允许且已打开）。Ed1 恒为 0。 */
IEC_API int iec_model_sim_active(const IecModel *model);
/* Ed2 订阅监视：按 SCL 里已有的 GoCBRef/SvCBRef 填写 St/SimSt/LastStNum/ConfRevNum。 */
IEC_API void iec_watch_refresh(IecModel *model);

/* 控制。ref 形如 domain/LN.DO。client_id 区分选择对象；test 非 0 不改状态；
   add_cause 输出附加原因，可空；cmd 是完整命令；now_ms 单调毫秒，用来清过期选择。
   fn/user 是挂钩；fn 为 NULL 表示取消。 */
/* 安装控制挂钩；真正 Operate 时回调 fn。 */
IEC_API void iec_control_set_handler(IecModel *model, IecCtlFn fn, void *user);
/* Select。对象带 stSeld 时置真；取消、超时或 operate-once 执行成功后清假。
   SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_control_select(IecModel *model, const char *ref, uint32_t client_id, int test, int *add_cause);
/* SelectWithValue：先选择再记下 ctlVal、ctlNum、Test 和 origin。随后 Operate 这些参数必须一致。
   orCat 须为 0～8；orIdent 最长 64，超出失败。SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。 */
IEC_API int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
/* Operate。过程值已经等于 ctlVal 时失败，附加原因 Position-reached。
   orCat 须为 0～8；orIdent 最长 64，超出失败。Check 只能两位；双点 ctlVal 只能 0～3。
   Check 同期/联锁位由栈先按模型叶子判定，再交给 IecCtlFn。同一 LN 上已有对象被选择时，再选另一个返回 1-of-n。
   文件写了 Services 且没有 TimerActivatedControl 时，带 operTm 的 Operate 失败。
   SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
/* Operate：执行控制命令并改过程状态。 */
IEC_API int iec_control_operate(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
/* Cancel。SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_control_cancel(IecModel *model, const char *ref, uint32_t client_id, int *add_cause);
/* 带完整控制参数的 Cancel。SBOw 或挂起的 Operate 之后，ctlVal/ctlNum/Test/origin 必须一致。
   SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_control_cancel_cmd(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
/* 清过期选择、脉冲和 operTimeout。sboTimeout 到点后解除选择并记下 LastApplError Time-limit-over。 */
IEC_API void iec_control_tick(IecModel *model, uint32_t now_ms);
/* 可控对象个数。空模型返回 0。列可控对象是 GetDirectory。没开返回 0。没写 Services 时开放。 */
IEC_API int iec_control_count(const IecModel *model);
/* 第 index 个可控对象引用 domain/LN.DO。越界 IEC_ERR_NOT_FOUND。没开 GetDirectory 返回 IEC_ERR_STATE。 */
IEC_API int iec_control_ref(const IecModel *model, int index, char *ref, size_t cap);
/* 读选择状态。selected 写出 0 或 1；owner 写出选择者 client_id，可空。过期选择视为未选，不改内部状态。
   SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_control_selected(const IecModel *model, const char *ref, int *selected, uint32_t *owner);
/* 选择剩余毫秒。未选或已过期返回 0；找不到对象返回负数。没开 ReadWrite 返回 IEC_ERR_STATE。 */
IEC_API int iec_control_remain_ms(const IecModel *model, const char *ref);
/* TimeActivatedOperate 是否还在等 operTm。pending 写出 0 或 1。没开 ReadWrite 返回 IEC_ERR_STATE。 */
IEC_API int iec_control_timed(const IecModel *model, const char *ref, int *pending);
/* 读出挂起的 TimeActivatedOperate 的 operTm（8 字节 UTC）。没有挂起时 oper_tm 清零。没开 ReadWrite 返回 IEC_ERR_STATE。 */
IEC_API int iec_control_oper_tm(const IecModel *model, const char *ref, uint8_t oper_tm[8]);
/* TimeActivatedOperate 距到点还剩多少秒。没有挂起或已经到点返回 0。没开 ReadWrite 返回 IEC_ERR_STATE。 */
IEC_API int iec_control_timed_remain_s(const IecModel *model, const char *ref);
/* 读 ctlModel。ctl_model 写出 IEC_CTL_*。找不到对象返回 IEC_ERR_NOT_FOUND。没开 ReadWrite 返回 IEC_ERR_STATE。 */
IEC_API int iec_control_model(const IecModel *model, const char *ref, int *ctl_model);
/* 读出最近一次服务跟踪。没有记过时 service 为 IEC_TRK_NONE。 */
IEC_API int iec_trk_last(const IecModel *model, IecTrk *out);
/* 逻辑设备 LLN0.Beh.stVal，见 IEC_BEH_*。domain 可空（用第一个 LD）。缺省 1（on）。 */
IEC_API int iec_model_ld_beh(const IecModel *model, const char *domain);
/* 逻辑设备 LLN0.Mod.stVal。缺省与 Beh 相同规则，找不到返回 1。 */
IEC_API int iec_model_ld_mod(const IecModel *model, const char *domain);
/* LLN0.Loc.stVal：1 就地，0 远方。缺省 0。就地时拒绝远方控制。 */
IEC_API int iec_model_ld_loc(const IecModel *model, const char *domain);
/* LLN0.Health.stVal，见 IEC_HEALTH_*。缺省 Ok。Alarm 拒绝控制。 */
IEC_API int iec_model_ld_health(const IecModel *model, const char *domain);

/* 定值组。sg 从 1 开始。ref 是定值叶子；value 写入编辑组。确认后切换激活组才读到新值。
   写编辑组、确认和预留要 Services 开定值组；没开返回 IEC_ERR_STATE。
   读激活组定值要 SettingGroups 和 ReadWrite。 */
/* 切换激活定值组，sg 从 1 起。 */
IEC_API int iec_sg_select_active(IecModel *model, int sg);
/* 选择编辑定值组。 */
IEC_API int iec_sg_select_edit(IecModel *model, int sg);
/* 写编辑组布尔定值。 */
IEC_API int iec_sg_set_bool(IecModel *model, const char *ref, int value);
/* 写编辑组整数定值。 */
IEC_API int iec_sg_set_int(IecModel *model, const char *ref, int32_t value);
/* 写编辑组浮点定值。 */
IEC_API int iec_sg_set_float(IecModel *model, const char *ref, float value);
/* 写编辑组可见字符串定值。 */
IEC_API int iec_sg_set_vis(IecModel *model, const char *ref, const char *text);
/* 写编辑组无符号定值。 */
IEC_API int iec_sg_set_uint(IecModel *model, const char *ref, uint32_t value);
/* 写编辑组 INT64 定值。 */
IEC_API int iec_sg_set_int64(IecModel *model, const char *ref, int64_t value);
/* 写编辑组 INT64U 定值。 */
IEC_API int iec_sg_set_uint64(IecModel *model, const char *ref, uint64_t value);
/* 写编辑组 FLOAT64 定值。 */
IEC_API int iec_sg_set_double(IecModel *model, const char *ref, double value);
/* 写编辑组 Unicode 定值。 */
IEC_API int iec_sg_set_utf8(IecModel *model, const char *ref, const char *text);
/* 写编辑组时间定值。 */
IEC_API int iec_sg_set_utc(IecModel *model, const char *ref, const uint8_t utc[8]);
/* 写编辑组八位组定值。 */
IEC_API int iec_sg_set_octet(IecModel *model, const char *ref, const uint8_t *data, size_t n);
/* INT128 定值。be 为 16 字节大端补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_sg_set_int128(IecModel *model, const char *ref, const uint8_t be[16]);
/* INT128U 定值。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_sg_set_uint128(IecModel *model, const char *ref, const uint8_t be[16]);
/* 位串定值（Check、Dbpos 等）。bit_len 须与 SCL 宽度一致。 */
IEC_API int iec_sg_set_bitstr(IecModel *model, const char *ref, uint32_t bits, int bit_len);
/* 任意长度位串定值。 */
IEC_API int iec_sg_set_bitstr_bytes(IecModel *model, const char *ref, const uint8_t *bytes, int bit_len);
/* 确认编辑组，写入各定值。 */
IEC_API int iec_sg_confirm(IecModel *model);
/* 读激活组布尔定值。 */
IEC_API int iec_sg_get_bool(const IecModel *model, const char *ref, int *value);
/* 读激活组整数定值。 */
IEC_API int iec_sg_get_int(const IecModel *model, const char *ref, int32_t *value);
/* 读激活组浮点定值。 */
IEC_API int iec_sg_get_float(const IecModel *model, const char *ref, float *value);
/* 读激活组可见字符串定值。 */
IEC_API int iec_sg_get_vis(const IecModel *model, const char *ref, char *dst, size_t cap);
/* 读激活组无符号定值。 */
IEC_API int iec_sg_get_uint(const IecModel *model, const char *ref, uint32_t *value);
/* 读激活组 INT64 定值。 */
IEC_API int iec_sg_get_int64(const IecModel *model, const char *ref, int64_t *value);
/* 读激活组 INT64U 定值。 */
IEC_API int iec_sg_get_uint64(const IecModel *model, const char *ref, uint64_t *value);
/* 读激活组 FLOAT64 定值。 */
IEC_API int iec_sg_get_double(const IecModel *model, const char *ref, double *value);
/* 读激活组 Unicode 定值。 */
IEC_API int iec_sg_get_utf8(const IecModel *model, const char *ref, char *dst, size_t cap);
/* 读激活组时间定值。 */
IEC_API int iec_sg_get_utc(const IecModel *model, const char *ref, uint8_t utc[8]);
/* 读激活组八位组定值。 */
IEC_API int iec_sg_get_octet(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, size_t *out_n);
/* 读激活组 INT128 定值。 */
IEC_API int iec_sg_get_int128(const IecModel *model, const char *ref, uint8_t be[16]);
/* 读激活组 INT128U 定值。 */
IEC_API int iec_sg_get_uint128(const IecModel *model, const char *ref, uint8_t be[16]);
/* 读激活组位串定值。 */
IEC_API int iec_sg_get_bitstr(const IecModel *model, const char *ref, uint32_t *bits, int *bit_len);
/* 读当前激活组的任意长度位串定值。 */
IEC_API int iec_sg_get_bitstr_bytes(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, int *bit_len);
/* 当前激活组号 ActSG。没开 GetCBValues 返回 0。没写 Services 时开放。 */
IEC_API int iec_sg_active(const IecModel *model);
/* 当前编辑组号 EditSG。0 表示没有选择编辑组。没开 GetCBValues 返回 0。 */
IEC_API int iec_sg_edit(const IecModel *model);
/* 定值组个数 NumOfSG。范围 1～255。没开 GetCBValues 返回 0。 */
/* 读定值组个数 NumOfSG。 */
IEC_API int iec_sg_count(const IecModel *model);
/* 最近一次切换激活组的时刻 LActTm。没开 GetCBValues 返回 IEC_ERR_STATE。 */
IEC_API int iec_sg_last_act(const IecModel *model, uint8_t utc[8]);
/* Ed2.1：预留 SGCB。seconds>0 为秒数，<=0 释放。秒数换成毫秒不能超过 32 位无符号。 */
IEC_API int iec_sg_reserve(IecModel *model, int32_t seconds, uint32_t client_id);
/* SGCB.ResvTms 剩余秒。未预留或没有该属性时为 0。没开 GetCBValues 返回 0。 */
IEC_API int iec_sg_resv_tms(const IecModel *model);
/* 预留 SGCB 的客户端编号。未预留为 0。没开 GetCBValues 返回 0。 */
IEC_API int iec_sg_resv_owner(const IecModel *model);
/* 装置侧读定值组控制块当前各属性，字段与 iec_client_get_sgcb 相同。
   SCL Services 没开 GetCBValues 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_sgcb_info(const IecModel *model, IecSgCbInfo *info);

/* 报告。RptEnabled 的 max 大于 1 时，实例号会写进 RptID。
   URCB 未使能不缓冲；BRCB 未使能也保留历史。总召唤合成一条报告。
   index 是实例下标，从 0 起。 */
