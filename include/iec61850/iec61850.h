#ifndef IEC61850_H
#define IEC61850_H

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
#define IEC_API __declspec(dllexport)
#elif defined(_WIN32) && defined(IEC61850_DLL)
#define IEC_API __declspec(dllimport)
#else
#define IEC_API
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
#define IEC_PATH_MAX 1024
/* SCL Server Authentication。可组合。none 与其它位同时出现时按文件原文保留。 */
#define IEC_AUTH_NONE 0x01
#define IEC_AUTH_PASSWORD 0x02
#define IEC_AUTH_WEAK 0x04
#define IEC_AUTH_STRONG 0x08
#define IEC_AUTH_CERT 0x10
/* SCL Services 能力位。没写 Services 时 iec_model_services 返回全部这些位。 */
#define IEC_SVC_FILE 0x0001u
#define IEC_SVC_GOOSE 0x0002u
#define IEC_SVC_SV 0x0004u
#define IEC_SVC_REPORT 0x0008u
#define IEC_SVC_LOG 0x0010u
#define IEC_SVC_SG 0x0020u
#define IEC_SVC_DYNSET 0x0040u
#define IEC_SVC_GETDIR 0x0080u     /* GetDirectory */
#define IEC_SVC_GETDEF 0x0100u     /* GetDataObjectDefinition */
#define IEC_SVC_DODIR 0x0200u      /* DataObjectDirectory */
#define IEC_SVC_GETDS 0x0400u      /* GetDataSetValue */
#define IEC_SVC_SETDS 0x0800u      /* SetDataSetValue */
#define IEC_SVC_DSDIR 0x1000u      /* DataSetDirectory */
#define IEC_SVC_RW 0x2000u         /* ReadWrite */
#define IEC_SVC_TIMER 0x4000u      /* TimerActivatedControl */
#define IEC_SVC_GETCB 0x8000u      /* GetCBValues */
#define IEC_SVC_GSEDIR 0x00010000u /* GSEDir */
#define IEC_SVC_SGEDIT 0x00020000u /* SettingGroups/SGEdit */
#define IEC_SVC_CONFSG 0x00040000u /* SettingGroups/ConfSG */
#define IEC_SVC_LDNAME 0x00080000u /* ConfLdName */
#define IEC_SVC_ALL 0x000fffffu

/* ClientServices 能力位。没写 ClientServices 时 iec_model_client_services 返回 0。 */
#define IEC_CLI_GOOSE 0x0001u
#define IEC_CLI_BUF_RPT 0x0002u
#define IEC_CLI_UNBUF_RPT 0x0004u
#define IEC_CLI_READ_LOG 0x0008u
#define IEC_CLI_SV 0x0010u
#define IEC_CLI_LDNAME 0x0020u

/* RedProt 位。没写 RedProt 时 iec_model_red_prot 返回 0。 */
#define IEC_RED_HSR 0x0001u
#define IEC_RED_PRP 0x0002u
#define IEC_RED_RSTP 0x0004u

/* TimeSyncProt 位。没写 TimeSyncProt 时返回 0；写了则 sntp 缺省 true。 */
#define IEC_TSYNC_SNTP 0x0001u
#define IEC_TSYNC_PTP 0x0002u   /* iec61850_9_3 */
#define IEC_TSYNC_C37 0x0004u   /* c37_238 */
#define IEC_TSYNC_OTHER 0x0008u
/* SCL *Settings 的 Dyn/Conf/Fix。iec_model_cb_setting 用。 */
#define IEC_CBSET_DYN 0
#define IEC_CBSET_CONF 1
#define IEC_CBSET_FIX 2
/* iec_model_cb_setting 的 kind。 */
#define IEC_CBSET_RPT_ID 0
#define IEC_CBSET_RPT_DS 1
#define IEC_CBSET_RPT_OPT 2
#define IEC_CBSET_RPT_BUF 3
#define IEC_CBSET_RPT_TRG 4
#define IEC_CBSET_RPT_INTG 5
#define IEC_CBSET_LOG_ENA 6
#define IEC_CBSET_LOG_DS 7
#define IEC_CBSET_LOG_TRG 8
#define IEC_CBSET_LOG_INTG 9
#define IEC_CBSET_GO_ID 10
#define IEC_CBSET_GO_DS 11
#define IEC_CBSET_SV_ID 12
#define IEC_CBSET_SV_DS 13
#define IEC_CBSET_SV_OPT 14
#define IEC_CBSET_SV_RATE 15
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
  uint32_t check_bits;   /* Check。bit0 同期，bit1 联锁。栈不判，交给 IecCtlFn。 */
  int oper_tm_valid;     /* 非 0 表示 TimeActivatedOperate，时间在 oper_tm */
  uint8_t oper_tm[8];    /* 激活时刻，8 字节 UTC */
  uint32_t client_id;    /* 区分选择对象的客户端。 */
  const char *ref;       /* 对象引用，形如 domain/LN.DO。 */
} IecCtlCmd;

/* 最近一次 ACSI 服务跟踪（7-2 Ed2）。SCL 有 FC=SR 叶子时同步写入。 */
typedef struct IecTrk {
  char obj_ref[IEC_OBJREF_MAX]; /* 对象引用 domain/LN.DO 或控制块引用 */
  int service;       /* IEC_TRK_* */
  int error;         /* 非 0 表示服务失败 */
  int add_cause;     /* 附加原因 IEC_CAUSE_* */
  int or_cat;            /* origin.orCat */
  int or_len;            /* orIdent 有效字节数 */
  uint8_t or_ident[64];  /* origin.orIdent 八位组 */
  uint8_t ctl_num;       /* ctlNum */
  uint8_t t[8];          /* 记录时刻 UTC */
  int test;              /* Oper.Test */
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
  uint32_t sq_num;     /* SqNum */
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
IEC_API int iec_log_level(void);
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
   GOOSESecurity/SMVSecurity 内部未知子元素或属性也装入失败。SCL 正文必须是合法 UTF-8，且不能夹 0。
   SettingControl 的 resvTms 秒数换成毫秒不能超过 32 位。EnumVal 的 ord 必须落在 INT32 内。
   未登记的元素名装入失败。 */
IEC_API int iec_model_load_file(IecModel *model, const char *path);
/* 从内存中的 SCL 文本装入。xml 是正文，len 是字节数，不要求以 0 结尾。
   同一模型已经装过返回 IEC_ERR_STATE。装入失败时模型恢复为空。
   schema 没有的子元素或属性装入失败。Services、Substation、Line、Process 内部未知子元素也失败。ctlModel 初值只能 0 到 4；sboClass/cmdQual 只能 0 或 1。
   Unicode 的 Val 必须是合法 UTF-8；VisibleString 的 Val 只能是 ISO 646 可打印字符。
   GOOSESecurity/SMVSecurity 内部未知子元素或属性也装入失败。SCL 正文必须是合法 UTF-8，且不能夹 0。
   未登记的元素名装入失败。 */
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
IEC_API int iec_model_dataset_modify(IecModel *model, const char *domain, const char *item,
                                    const char *const *members, int nmem);
/* 装置侧 GetDataSetValues。各成员 MMS Data 依次写入 dst；out_len 写长度，可空。
   SCL Services 没开 GetDataSetValue 时返回 IEC_ERR_STATE。 */
IEC_API int iec_model_dataset_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap,
                                  size_t *out_len);
/* 装置侧 SetDataSetValues。values/len 是各成员 MMS Data 依次拼接。按本地写入，client_id 为 0。
   每条成员必须是一条 MMS Data，条数必须等于成员数。
   SCL Services 没开 SetDataSetValue 时返回 IEC_ERR_STATE。 */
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
IEC_API const char *iec_model_ap_name(const IecModel *model);
/* ConnectedAP Address 的 IPv4。没写过则 dst 为空串。缓冲不够返回 IEC_ERR_ARG，不截断。 */
IEC_API int iec_model_ip(const IecModel *model, char *dst, size_t cap);
IEC_API int iec_model_ip_subnet(const IecModel *model, char *dst, size_t cap);
IEC_API int iec_model_ip_gateway(const IecModel *model, char *dst, size_t cap);
/* ConnectedAP Address 的 IPv6。schema 要求 8 组十六进制。没写过则空串。缓冲不够失败。 */
IEC_API int iec_model_ipv6(const IecModel *model, char *dst, size_t cap);
IEC_API int iec_model_ipv6_subnet(const IecModel *model, char *dst, size_t cap);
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
IEC_API int iec_model_conf_ds_modify(const IecModel *model);
/* ConfReportControl / ConfLogControl / GOOSE / SMVsc 的 max。未声明时为 0xffffffff。 */
IEC_API uint32_t iec_model_rpt_max(const IecModel *model);
/* ConfReportControl maxBuf：BRCB 实例上限。没写时返回 0xffffffff。缓冲槽仍按 256 条分配。 */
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
IEC_API int iec_model_file_ftps(const IecModel *model);
/* ClientServices 能力位，见 IEC_CLI_*。没写时返回 0。
   写了 ClientServices 时：没开 goose/sv 不能订对应 ExtRef，也不能 apply；
   maxGOOSE / maxSMV / maxAttributes 超过声明则装入失败。 */
IEC_API uint32_t iec_model_client_services(const IecModel *model);
/* ClientServices maxAttributes / maxReports / maxGOOSE / maxSMV。没写时返回 0xffffffff。 */
IEC_API uint32_t iec_model_client_max_attr(const IecModel *model);
IEC_API uint32_t iec_model_client_max_reports(const IecModel *model);
IEC_API uint32_t iec_model_client_max_goose(const IecModel *model);
IEC_API uint32_t iec_model_client_max_smv(const IecModel *model);
/* SupSubscription maxGo / maxSv。没写时返回 0xffffffff。 */
IEC_API uint32_t iec_model_sub_goose_max(const IecModel *model);
IEC_API uint32_t iec_model_sub_sv_max(const IecModel *model);
/* ConfSigRef max。没写时返回 0xffffffff。 */
IEC_API uint32_t iec_model_sigref_max(const IecModel *model);
/* RedProt 位，见 IEC_RED_*。没写时返回 0。 */
IEC_API uint32_t iec_model_red_prot(const IecModel *model);
/* TimeSyncProt 位，见 IEC_TSYNC_*。没写时返回 0。本库不做 SNTP，只记下声明。 */
IEC_API uint32_t iec_model_time_sync(const IecModel *model);
/* GSESettings / SMVSettings kdaParticipant。没写时返回 0。 */
IEC_API int iec_model_goose_kda(const IecModel *model);
IEC_API int iec_model_sv_kda(const IecModel *model);
IEC_API uint32_t iec_model_log_max(const IecModel *model);
IEC_API uint32_t iec_model_goose_max(const IecModel *model);
IEC_API uint32_t iec_model_sv_max(const IecModel *model);
/* Services nameLength。没写 Services 时返回 0，表示不按 nameLength 限制。 */
IEC_API uint16_t iec_model_name_length(const IecModel *model);
/* ConfLNs fixPrefix / fixLnInst。没写 ConfLNs 时返回 0。 */
IEC_API int iec_model_conf_ln_fix_prefix(const IecModel *model);
IEC_API int iec_model_conf_ln_fix_inst(const IecModel *model);
/* SMVSettings samplesPerSec / pdcTimeStamp / synchSrcId。没写 SMVSettings 时返回 0。 */
IEC_API int iec_model_sv_samples_per_sec(const IecModel *model);
IEC_API int iec_model_sv_pdc_timestamp(const IecModel *model);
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
IEC_API int iec_sv_ied_names(const IecModel *model, int index, char *buf, size_t cap);
/* SampledValueControl/IEDName 订阅方个数。 */
IEC_API int iec_sv_sub_count(const IecModel *model, int index);
/* 第 i 个订阅 IED 名。缓冲不够失败，不截断。 */
IEC_API int iec_sv_sub_at(const IecModel *model, int index, int i, char *buf, size_t cap);
/* 生效的通讯版本，见 IEC_EDITION_*（1=Ed1，2=Ed2，21=Ed2.1，22=Ed2.2=最新）。
   装 SCL 时由根元素 version/revision/release 推断；缺 schema 默认最新档；也可事后覆盖。 */
IEC_API int iec_model_scl_edition(const IecModel *model);
IEC_API int iec_model_edition(const IecModel *model);
/* 短名 Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat。不要释放。 */
IEC_API const char *iec_model_edition_name(const IecModel *model);
/* 按 IEC_EDITION_* 或短名覆盖通讯行为。装模型后仍可改。 */
IEC_API int iec_model_set_edition(IecModel *model, int edition);
IEC_API int iec_model_set_edition_name(IecModel *model, const char *name);
/* 当前模型版本档是否具备 feat。compat 视为全开。 */
IEC_API int iec_model_edition_has(const IecModel *model, int feat);
/* SCL 根上的 schema：如 2007 / B / 4。与 Header 文档版本不是一回事。可空串。 */
IEC_API const char *iec_model_scl_ns_version(const IecModel *model);
IEC_API const char *iec_model_scl_ns_revision(const IecModel *model);
IEC_API const char *iec_model_scl_ns_release(const IecModel *model);
/* Header 文档标识（工程文件版本），不是 SCL schema。可空串。 */
IEC_API const char *iec_model_scl_version(const IecModel *model);
IEC_API const char *iec_model_scl_revision(const IecModel *model);
IEC_API const char *iec_model_scl_release(const IecModel *model);
/* Header@id。没装 SCL 时为空串。 */
IEC_API const char *iec_model_header_id(const IecModel *model);
/* MMS Identify 三字符串。空指针这一项不改。未设置时用 iec61850 / libiec61850 / 库版本。
   vendor/mdl/revision 最长 255；超长返回 IEC_ERR_ARG，不截断。 */
IEC_API int iec_model_set_identify(IecModel *model, const char *vendor, const char *mdl, const char *revision);
/* 数据变化时回调。fn 为 NULL 表示取消；user 原样传给回调。 */
IEC_API void iec_model_set_data_hook(IecModel *model, IecDataFn fn, void *user);

/* 节点名、种类、功能约束，以及子节点、下一兄弟、父节点。node 为空时返回空或 0。 */
IEC_API const char *iec_node_name(const IecNode *node);
IEC_API int iec_node_kind(const IecNode *node);
/* 叶子宽度：整数/无符号为 SCL 位数（8/16/24/32/64），FLOAT64 为 64，位串为位数。空节点 0。 */
IEC_API int iec_node_bit_len(const IecNode *node);
/* 可见字符串/Unicode 最大字节数（VisString64 为 64，Currency 为 3）。空节点 0。 */
IEC_API int iec_node_vis_max(const IecNode *node);
/* 八位组最大字节数（Octet64 为 64）。不是八位组或空节点 0。
   MAC、EntryID、Octet6 的 MMS 写入必须刚好这个长度。 */
IEC_API int iec_node_octet_max(const IecNode *node);
IEC_API const char *iec_node_fc(const IecNode *node);
IEC_API IecNode *iec_node_child(IecNode *node);
/* 直接子节点个数。结构、数组、逻辑节点都适用；空节点 0。 */
IEC_API int iec_node_child_count(const IecNode *node);
/* 第 index 个直接子节点，从 0 起。越界或空返回 NULL。数组元素名为 "0"、"1"… */
IEC_API IecNode *iec_node_child_at(IecNode *node, int index);
/* 按短名找直接子节点。只比这一层，不走路经。找不到或参数空返回 NULL。 */
IEC_API IecNode *iec_node_child_named(IecNode *parent, const char *name);
IEC_API IecNode *iec_node_next(IecNode *node);
IEC_API IecNode *iec_node_parent(IecNode *node);
/* 拼出 domain/LN.DO.DA，与 iec_model_find 互逆。dst 写出引用；缓冲不够返回 IEC_ERR_ARG。 */
IEC_API int iec_node_obj_ref(IecNode *node, char *dst, size_t cap);
/* 拼出 LN$FC$DO$DA，给 MMS 对象名。缓冲不够或没有功能约束返回 IEC_ERR_ARG。 */
IEC_API int iec_node_mms_item(const IecNode *node, char *item, size_t cap);
/* 读写叶子。种类不符返回 IEC_ERR_TYPE。写入会刷新同级的 t，并通知报告和 GOOSE。
   value / bits 是要写入或读出的值；bit_len 是位数。 */
IEC_API int iec_node_set_bool(IecNode *node, int value);
IEC_API int iec_node_get_bool(const IecNode *node, int *value);
IEC_API int iec_node_set_int(IecNode *node, int32_t value);
IEC_API int iec_node_get_int(const IecNode *node, int32_t *value);
/* INT64。非 64 位叶子时，值必须落在 int32 范围内。 */
IEC_API int iec_node_set_int64(IecNode *node, int64_t value);
IEC_API int iec_node_get_int64(const IecNode *node, int64_t *value);
/* INT128。be 为 16 字节大端二进制补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_set_int128(IecNode *node, const uint8_t be[16]);
IEC_API int iec_node_get_int128(const IecNode *node, uint8_t be[16]);
/* 无符号整数。定值写进当前激活组。 */
IEC_API int iec_node_set_uint(IecNode *node, uint32_t value);
IEC_API int iec_node_get_uint(const IecNode *node, uint32_t *value);
/* INT64U。非 64 位叶子时，值必须落在 uint32 范围内。 */
IEC_API int iec_node_set_uint64(IecNode *node, uint64_t value);
IEC_API int iec_node_get_uint64(const IecNode *node, uint64_t *value);
/* INT128U。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_set_uint128(IecNode *node, const uint8_t be[16]);
IEC_API int iec_node_get_uint128(const IecNode *node, uint8_t be[16]);
IEC_API int iec_node_set_float(IecNode *node, float value);
IEC_API int iec_node_get_float(const IecNode *node, float *value);
/* FLOAT64。非 64 位叶子时按 float 存。 */
IEC_API int iec_node_set_double(IecNode *node, double value);
IEC_API int iec_node_get_double(const IecNode *node, double *value);
/* 位串。bit 0 是第一个发出去的位。品质和双点位置用这个接口。 */
IEC_API int iec_node_set_bitstr(IecNode *node, uint32_t bits, int bit_len);
IEC_API int iec_node_get_bitstr(const IecNode *node, uint32_t *bits, int *bit_len);
/* 任意长度位串。bytes 的 bit0 在第一字节最高位。最长 8192 位。超过 32 位须用这对接口。 */
IEC_API int iec_node_set_bitstr_bytes(IecNode *node, const uint8_t *bytes, int bit_len);
IEC_API int iec_node_get_bitstr_bytes(const IecNode *node, uint8_t *dst, size_t cap, int *bit_len);
/* 可见字符串或 Unicode255。text 复制进模型 arena。 */
IEC_API int iec_node_set_vis(IecNode *node, const char *text);
IEC_API const char *iec_node_vis(const IecNode *node);
/* 只接受 Unicode255 叶子。种类不符返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_set_utf8(IecNode *node, const char *text);
IEC_API int iec_node_get_utf8(const IecNode *node, char *dst, size_t cap);
/* 八位组叶子（OctetN、orIdent、Owner）。n 是写入字节数；读时 out_n 可空。本地写入不强制 MAC/EntryID/Octet6 定长。 */
IEC_API int iec_node_set_octet(IecNode *node, const uint8_t *data, size_t n);
IEC_API int iec_node_get_octet(const IecNode *node, uint8_t *dst, size_t cap, size_t *out_n);
/* UTC 时间叶子（Timestamp / EntryTime）。内部 8 字节布局同 iec_time_from_unix；EntryTime 上 MMS 用 BinaryTime。 */
IEC_API int iec_node_set_utc(IecNode *node, const uint8_t utc[8]);
IEC_API int iec_node_get_utc(const IecNode *node, uint8_t utc[8]);
/* EntryTime 叶子：6 字节 BinaryTime（当天毫秒 + 自 1984-01-01 的天数）。只接受 IEC_KIND_BTIME。 */
IEC_API int iec_node_set_btime(IecNode *node, const uint8_t btime[6]);
IEC_API int iec_node_get_btime(const IecNode *node, uint8_t btime[6]);
/* 写/读品质。quality 是 13 位；会同步同级名为 q 的位串。 */
IEC_API int iec_node_set_quality(IecNode *node, uint16_t quality);
IEC_API int iec_node_get_quality(const IecNode *node, uint16_t *quality);
/* 置或清品质位。mask 如 IEC_Q_TEST；on 非 0 置位，0 清位。 */
IEC_API int iec_node_set_qbit(IecNode *node, uint16_t mask, int on);
/* 取代。enabled 非 0 时 get_* 返回取代值；quality 写入取代品质。 */
IEC_API int iec_node_substitute_bool(IecNode *node, int enabled, int value, uint16_t quality);
IEC_API int iec_node_substitute_int(IecNode *node, int enabled, int32_t value, uint16_t quality);
IEC_API int iec_node_substitute_float(IecNode *node, int enabled, float value, uint16_t quality);
IEC_API int iec_node_substitute_vis(IecNode *node, int enabled, const char *text, uint16_t quality);
IEC_API int iec_node_substitute_uint(IecNode *node, int enabled, uint32_t value, uint16_t quality);
IEC_API int iec_node_substitute_utc(IecNode *node, int enabled, const uint8_t utc[8], uint16_t quality);
IEC_API int iec_node_substitute_int64(IecNode *node, int enabled, int64_t value, uint16_t quality);
/* INT128 取代。be 为 16 字节大端补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_substitute_int128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
IEC_API int iec_node_substitute_uint64(IecNode *node, int enabled, uint64_t value, uint16_t quality);
/* INT128U 取代。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_node_substitute_uint128(IecNode *node, int enabled, const uint8_t be[16], uint16_t quality);
IEC_API int iec_node_substitute_double(IecNode *node, int enabled, double value, uint16_t quality);
IEC_API int iec_node_substitute_octet(IecNode *node, int enabled, const uint8_t *data, size_t n, uint16_t quality);
IEC_API int iec_node_substitute_bitstr(IecNode *node, int enabled, uint32_t bits, int bit_len, uint16_t quality);
/* 任意长度位串取代。bytes 排法同 iec_node_set_bitstr_bytes。 */
IEC_API int iec_node_substitute_bitstr_bytes(IecNode *node, int enabled, const uint8_t *bytes, int bit_len,
                                            uint16_t quality);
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
IEC_API int iec_model_sim(const IecModel *model);
/* Ed2 仿真是否真正生效（版本允许且已打开）。Ed1 恒为 0。 */
IEC_API int iec_model_sim_active(const IecModel *model);
/* Ed2 订阅监视：按 SCL 里已有的 GoCBRef/SvCBRef 填写 St/SimSt/LastStNum/ConfRevNum。 */
IEC_API void iec_watch_refresh(IecModel *model);

/* 控制。ref 形如 domain/LN.DO。client_id 区分选择对象；test 非 0 不改状态；
   add_cause 输出附加原因，可空；cmd 是完整命令；now_ms 单调毫秒，用来清过期选择。
   fn/user 是挂钩；fn 为 NULL 表示取消。 */
IEC_API void iec_control_set_handler(IecModel *model, IecCtlFn fn, void *user);
/* Select。对象带 stSeld 时置真；取消、超时或 operate-once 执行成功后清假。
   SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
IEC_API int iec_control_select(IecModel *model, const char *ref, uint32_t client_id, int test, int *add_cause);
/* SelectWithValue：先选择再记下 ctlVal、ctlNum、Test 和 origin。随后 Operate 这些参数必须一致。
   orCat 须为 0～8；orIdent 最长 64，超出失败。SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。 */
IEC_API int iec_control_select_value(IecModel *model, const char *ref, const IecCtlCmd *cmd, int *add_cause);
/* Operate。过程值已经等于 ctlVal 时失败，附加原因 Position-reached。
   orCat 须为 0～8；orIdent 最长 64，超出失败。Check 只能两位；双点 ctlVal 只能 0～3。
   文件写了 Services 且没有 TimerActivatedControl 时，带 operTm 的 Operate 失败。
   SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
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
IEC_API int iec_sg_select_active(IecModel *model, int sg);
IEC_API int iec_sg_select_edit(IecModel *model, int sg);
IEC_API int iec_sg_set_bool(IecModel *model, const char *ref, int value);
IEC_API int iec_sg_set_int(IecModel *model, const char *ref, int32_t value);
IEC_API int iec_sg_set_float(IecModel *model, const char *ref, float value);
IEC_API int iec_sg_set_vis(IecModel *model, const char *ref, const char *text);
IEC_API int iec_sg_set_uint(IecModel *model, const char *ref, uint32_t value);
IEC_API int iec_sg_set_int64(IecModel *model, const char *ref, int64_t value);
IEC_API int iec_sg_set_uint64(IecModel *model, const char *ref, uint64_t value);
IEC_API int iec_sg_set_double(IecModel *model, const char *ref, double value);
IEC_API int iec_sg_set_utf8(IecModel *model, const char *ref, const char *text);
IEC_API int iec_sg_set_utc(IecModel *model, const char *ref, const uint8_t utc[8]);
IEC_API int iec_sg_set_octet(IecModel *model, const char *ref, const uint8_t *data, size_t n);
/* INT128 定值。be 为 16 字节大端补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_sg_set_int128(IecModel *model, const char *ref, const uint8_t be[16]);
/* INT128U 定值。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
IEC_API int iec_sg_set_uint128(IecModel *model, const char *ref, const uint8_t be[16]);
/* 位串定值（Check、Dbpos 等）。bit_len 须与 SCL 宽度一致。 */
IEC_API int iec_sg_set_bitstr(IecModel *model, const char *ref, uint32_t bits, int bit_len);
/* 任意长度位串定值。 */
IEC_API int iec_sg_set_bitstr_bytes(IecModel *model, const char *ref, const uint8_t *bytes, int bit_len);
IEC_API int iec_sg_confirm(IecModel *model);
IEC_API int iec_sg_get_bool(const IecModel *model, const char *ref, int *value);
IEC_API int iec_sg_get_int(const IecModel *model, const char *ref, int32_t *value);
IEC_API int iec_sg_get_float(const IecModel *model, const char *ref, float *value);
IEC_API int iec_sg_get_vis(const IecModel *model, const char *ref, char *dst, size_t cap);
IEC_API int iec_sg_get_uint(const IecModel *model, const char *ref, uint32_t *value);
IEC_API int iec_sg_get_int64(const IecModel *model, const char *ref, int64_t *value);
IEC_API int iec_sg_get_uint64(const IecModel *model, const char *ref, uint64_t *value);
IEC_API int iec_sg_get_double(const IecModel *model, const char *ref, double *value);
IEC_API int iec_sg_get_utf8(const IecModel *model, const char *ref, char *dst, size_t cap);
IEC_API int iec_sg_get_utc(const IecModel *model, const char *ref, uint8_t utc[8]);
IEC_API int iec_sg_get_octet(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, size_t *out_n);
IEC_API int iec_sg_get_int128(const IecModel *model, const char *ref, uint8_t be[16]);
IEC_API int iec_sg_get_uint128(const IecModel *model, const char *ref, uint8_t be[16]);
IEC_API int iec_sg_get_bitstr(const IecModel *model, const char *ref, uint32_t *bits, int *bit_len);
/* 读当前激活组的任意长度位串定值。 */
IEC_API int iec_sg_get_bitstr_bytes(const IecModel *model, const char *ref, uint8_t *dst, size_t cap, int *bit_len);
/* 当前激活组号 ActSG。没开 GetCBValues 返回 0。没写 Services 时开放。 */
IEC_API int iec_sg_active(const IecModel *model);
/* 当前编辑组号 EditSG。0 表示没有选择编辑组。没开 GetCBValues 返回 0。 */
IEC_API int iec_sg_edit(const IecModel *model);
/* 定值组个数 NumOfSG。范围 1～255。没开 GetCBValues 返回 0。 */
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
/* 该报告实例的缓冲槽数。BRCB 为 256；URCB 为 1。越界返回 0。没开 GetCBValues 返回 0。 */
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
IEC_API int iec_report_parse(const uint8_t *pdu, size_t len, IecRptPdu *out, uint8_t *data, size_t cap,
                             size_t *data_len);
/* 报告包含位，bit0 是数据集第 0 个成员。IecRptPdu.inclusion 只保留前 32 位，成员更多时用本函数。
   bits 写出打包位；cap 字节容量；nbits 写出位数，可空。 */
IEC_API int iec_report_inclusion(const uint8_t *pdu, size_t len, uint8_t *bits, size_t cap, int *nbits);
/* 各成员 ReasonCode（IEC_TRG_*）。IecRptPdu.reason 只保留前 64 个成员。
   reason 每成员 1 字节；cap 容量；nmem 写出成员数，可空。 */
IEC_API int iec_report_reason(const uint8_t *pdu, size_t len, uint8_t *reason, size_t cap, int *nmem);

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
/* frame/len 是完整以太网帧。goid 写出 goID；st_num/sq_num 写出序号；
   第一个布尔成员写入 bool_value，has_bool 表示是否找到。均可空。PDU 半截或不认识的标签失败。
   GoCBRef、DatSet、GoID 不能空，且只能是 ISO 646 可打印字符。同一字段只能出现一次。
   allData 里每个成员必须是一条 MMS Data。 */
IEC_API int iec_goose_decode(const uint8_t *frame, size_t len, char *goid, size_t goid_cap,
                             uint32_t *st_num, uint32_t *sq_num, int *bool_value, int *has_bool);
/* 取出 GOOSE allData（IEC_GOOSE_ALLDATA）。dst/cap 装成员 MMS Data；out_len 写长度，可空。
   必选字段和 DatSet/goID 与 iec_goose_decode 同一套。allData 里每个成员必须是一条 MMS Data。 */
IEC_API int iec_goose_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len);
/* 把 GOOSE allData 写进模型：按 goID 对数据集成员，再按 SCL Inputs/ExtRef 写本地节点。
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
IEC_API int iec_sv_publish(IecModel *model, int index);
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
IEC_API int iec_sv_decode(const uint8_t *frame, size_t len, char *svid, size_t svid_cap,
                          uint16_t *smp_cnt, const uint8_t **sample, size_t *sample_len);
/* 解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate/smpMod/gmIdentity）。max 为 asdu 数组容量。
   必须带 noASDU，且与实际个数相符。缺 svID/smpCnt/confRev/seqData、半截 TLV 或不认识的标签时失败。
   security [1] 跳过。svID 不能空；DatSet 若出现也不能空。二者只能是 ISO 646 可打印字符。
   noASDU、sequence-of-ASDU 和 ASDU 各字段只能出现一次。 */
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
IEC_API int iec_goose_set_qinq(IecModel *model, int index, uint16_t outer);
/* 读 QinQ 外层 VLAN-ID。没装或只打一层时 *outer 为 0。 */
IEC_API int iec_sv_qinq(const IecModel *model, int index, uint16_t *outer);
IEC_API int iec_goose_qinq(const IecModel *model, int index, uint16_t *outer);
/* GOOSE INTEGER 定长。enable>0 强制 4 字节；0 压缩；<0 跟随版本（Ed2.1 起定长）。正在发布时返回 IEC_ERR_STATE。 */
IEC_API int iec_goose_set_fixed(IecModel *model, int index, int enable);
/* 当前是否按定长编码。 */
IEC_API int iec_goose_fixed(const IecModel *model, int index);
/* SV INTEGER 定长。enable 含义同 iec_goose_set_fixed。Ed2.1 起按 9-2 宽度。正在发布时返回 IEC_ERR_STATE。 */
IEC_API int iec_sv_set_fixed(IecModel *model, int index, int enable);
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
IEC_API int iec_log_write(IecModel *model, const char *name, const char *text);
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
IEC_API int iec_file_get(const IecModel *model, const char *name, const uint8_t **data, size_t *len);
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
IEC_API int iec_file_obtain(IecModel *model, const char *source, const char *dest);

/* 推进控制超时、报告周期和 GOOSE 重传。now_ms 是单调毫秒。采样值要显式 publish。 */
IEC_API void iec_runtime_tick(IecModel *model, uint32_t now_ms);

/* 服务端。listen 的端口传 0 时由系统分配，再用 iec_server_port 取实际端口。
   bind_ip：IPv4/IPv6 字面量或主机名；空则 127.0.0.1；0.0.0.0 为 IPv4 任意网卡；:: 为 IPv6 任意（尽量双栈）。
   poll 在调用线程里执行。 */
IEC_API IecServer *iec_server_create(IecModel *model);
IEC_API void iec_server_destroy(IecServer *server);
IEC_API int iec_server_listen(IecServer *server, const char *bind_ip, uint16_t port);
IEC_API uint16_t iec_server_port(const IecServer *server);
/* 已接受的 MMS 连接数（含尚未关联）。 */
IEC_API int iec_server_conn_count(const IecServer *server);
/* 同时接受的 MMS 连接上限。n 夹在 1～IEC_MMS_ASSOC_MAX。已占用槽位不受影响。 */
IEC_API int iec_server_set_max_conn(IecServer *server, int n);
/* 关联建立/拆除通知。fn 为 NULL 取消。 */
IEC_API void iec_server_set_assoc_hook(IecServer *server, IecAssocFn fn, void *user);
/* TCP 保活。idle_s 为 0 关闭。缺省 IEC_KA_IDLE/INTVL/CNT，装置与主站同一套。 */
IEC_API int iec_server_set_keepalive(IecServer *server, int idle_s, int interval_s, int cnt);
IEC_API int iec_client_set_keepalive(IecClient *client, int idle_s, int interval_s, int cnt);
/* IEC 62351-3：MMS 的 TPKT 走 TLS。本库不捆绑 mbedtls。
   Windows 客户端和服务端都用系统 Schannel（服务端可自签，cert/key 可占位）。
   Linux 服务端需要编译到 OpenSSL，cert_file/key_file 为 PEM。未编译 TLS 时返回 IEC_ERR_STATE。
   路径超 IEC_PATH_MAX 或装不下时返回 IEC_ERR_ARG，不截断。 */
IEC_API int iec_server_set_tls(IecServer *server, const char *cert_file, const char *key_file);
/* ACSE 口令。空串表示不要求认证。服务端校验 AARQ；客户端写入 AARQ。
   口令最长 255（IEC_PW_MAX 含结尾 0）；超长返回 IEC_ERR_ARG，不截断。
   口令只能是 ISO 646 可打印字符。OSI 用户数据里 MMS PDU 后面不能剩半截 TLV，装 MMS 的内层结构也一样。会话 LI 之后和用户数据 PI 之后也不能再夹字节。 */
IEC_API int iec_server_set_password(IecServer *server, const char *password);
IEC_API int iec_client_set_password(IecClient *client, const char *password);
/* 8-1 OSI 选择子。tsel/ssel/psel 为十六进制如 0001；ap_title 如 1,3,9999,23；ae_qual 小于 0 表示不发。
   空指针这一项不改。未设置时 TSEL/SSEL=0001，PSEL=00000001。关联时被叫 PSEL 必须与本端一致。
   模型若配置了 AP-title 或 AE-qualifier，对端 AARQ 必须带上相同值。 */
IEC_API int iec_client_set_osi(IecClient *client, const char *tsel, const char *ssel, const char *psel,
                               const char *ap_title, int ae_qual);
/* 服务端 COTP CC / AARE 用的选择子，写在模型 osi 上。SCL 已填则不必再调。
   关联时被叫 PSEL 必须与模型选择子一致。模型配置了 AP-title 或 AE-qualifier 时，AARQ 必须对上。 */
IEC_API int iec_server_set_osi(IecServer *server, const char *tsel, const char *ssel, const char *psel,
                               const char *ap_title, int ae_qual);
/* 非 0 表示本构建能做 TLS 客户端握手。 */
IEC_API int iec_tls_supported(void);
/* timeout_ms 是 select 等待毫秒，0 表示只扫一遍。 */
IEC_API int iec_server_poll(IecServer *server, int timeout_ms);
IEC_API void iec_server_request_stop(IecServer *server);
IEC_API int iec_server_running(const IecServer *server);

/* 客户端。connect 完成 COTP 和 MMS 关联。
   host 是 IPv4、IPv6（可写 [::1]）或主机名；timeout_ms 同时用作收发超时。
   domain 是 MMS 域名；item 是 LN$FC$DO…。 */
IEC_API IecClient *iec_client_create(void);
/* 对端装置的 61850 版本档。缺省最新档 Ed2.2（IEC_EDITION_LATEST）。
   整套 8-1/9-2 不向下兼容，Ed1 装置须 set_edition_name("Ed1")。
   compat(0) 仍表示可选属性能读就读。短名同 iec_edition_from_name。 */
IEC_API int iec_client_set_edition(IecClient *client, int edition);
IEC_API int iec_client_set_edition_name(IecClient *client, const char *name);
IEC_API int iec_client_edition(const IecClient *client);
IEC_API const char *iec_client_edition_name(const IecClient *client);
/* 对端版本档是否具备 feat。compat 视为全开。 */
IEC_API int iec_client_edition_has(const IecClient *client, int feat);
/* 关闭连接并释放客户端。传入 NULL 无效果。 */
IEC_API void iec_client_destroy(IecClient *client);
/* 连上 MMS。确认应答必须是 0xA1，且服务号对上本次请求。
   ConfirmedError 后面不能剩半截；serviceError 必须带错误类。 */
IEC_API int iec_client_connect(IecClient *client, const char *host, uint16_t port, int timeout_ms);
/* 先 TLS 再 COTP/MMS。ca_file 为 PEM 信任锚，Windows 上可空（实验室不校验证书）。端口常见 3782。 */
IEC_API int iec_client_connect_tls(IecClient *client, const char *host, uint16_t port, int timeout_ms,
                                   const char *ca_file);
/* 关联协商结果。max_pdu 是 MMS PDU 上限；outstanding 是未完成确认请求上限。 */
IEC_API uint32_t iec_client_max_pdu(const IecClient *client);
IEC_API uint32_t iec_client_outstanding(const IecClient *client);
/* 最近一次已发出确认请求的 invokeID。尚未发过确认请求时为 0。确认响应必须带回同一 invokeID。 */
IEC_API uint32_t iec_client_last_invoke(const IecClient *client);
/* 发出读请求但不收响应，占用一条 outstanding。 */
IEC_API int iec_client_post_read(IecClient *client, const char *domain, const char *item);
/* 收取一条 MMS PDU（配合 post_read）。应答必须是 Read 服务，invokeID 对上尚未完成的请求，且只能有一条访问结果。
   等待期间对端来拉文件时先回 FileOpen/Read/Close，再继续等这条 Read。 */
IEC_API int iec_client_wait_mms(IecClient *client, uint8_t *resp, size_t cap, size_t *out_len);
/* 取消指定 invoke 的未完成确认请求。已完成或不存在则失败。Cancel-Response / Cancel-Error 必须带回同一 invoke。 */
IEC_API int iec_client_cancel_invoke(IecClient *client, uint32_t invoke);
/* 一次读/写多个变量。items 是 nitem 个 MMS 名；values 是各成员 Data 依次拼接。
   域名和对象名不能空，且只能是 ISO 646 可打印字符。读请求里若带 specificationWithResult，内容必须是 1 字节 BOOLEAN。
   读应答的访问结果条数、写应答的结果条数都必须等于 nitem。单变量读写只能各有一条结果。
   write_n 的 values 必须刚好是 nitem 条 MMS Data。 */
IEC_API int iec_client_read_n(IecClient *client, const char *domain, const char *const *items, int nitem,
                              uint8_t *dst, size_t cap, size_t *out_len);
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
IEC_API int iec_client_read_report(IecClient *client, uint8_t *dst, size_t cap, size_t *out_len);
/* 读一条已收到的报告，并按可选字段拆开。out/data 均可空。 */
IEC_API int iec_client_parse_report(IecClient *client, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len);
/* 关闭连接，不释放客户端对象。 */
IEC_API void iec_client_close(IecClient *client);
/* domain/item 不能空，且只能是 ISO 646 可打印字符。读应答服务体只能带访问结果列表。
   成功 AccessResult 必须是 MMS Data 标签；包在 0xA0 里时里面也只能是 Data 或失败码。 */
/* 只解码这一次读响应里的布尔叶子，结构或数组整段失败。 */
IEC_API int iec_client_read_bool(IecClient *client, const char *domain, const char *item, int *value);
/* domain/item 不能空，且只能是 ISO 646 可打印字符。 */
/* 写成功时响应必须带 Write-Response 成功项，不能只靠“没有错误标签”。写应答服务体只能带写结果。 */
IEC_API int iec_client_write_bool(IecClient *client, const char *domain, const char *item, int value);
IEC_API int iec_client_read_float(IecClient *client, const char *domain, const char *item, float *value);
IEC_API int iec_client_write_float(IecClient *client, const char *domain, const char *item, float value);
/* FLOAT64 叶子。读时 32 位浮点会提升成 double；写时按 64 位编码。 */
IEC_API int iec_client_read_double(IecClient *client, const char *domain, const char *item, double *value);
IEC_API int iec_client_write_double(IecClient *client, const char *domain, const char *item, double value);
IEC_API int iec_client_read_uint(IecClient *client, const char *domain, const char *item, uint32_t *value);
IEC_API int iec_client_write_uint(IecClient *client, const char *domain, const char *item, uint32_t value);
/* INT64U 叶子。读时 32 位无符号会提升成 uint64；写超出 uint32 的值到 INT32U 叶子会被拒绝。 */
IEC_API int iec_client_read_uint64(IecClient *client, const char *domain, const char *item, uint64_t *value);
IEC_API int iec_client_write_uint64(IecClient *client, const char *domain, const char *item, uint64_t value);
/* INT128U。be 为 16 字节无符号大端。较短 Unsigned 会零扩展；超过目标叶子宽度会被拒绝。 */
IEC_API int iec_client_read_uint128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
IEC_API int iec_client_write_uint128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]);
IEC_API int iec_client_read_int(IecClient *client, const char *domain, const char *item, int32_t *value);
IEC_API int iec_client_write_int(IecClient *client, const char *domain, const char *item, int32_t value);
/* INT64 叶子。读时 32 位整数会提升成 int64；写超出 int32 的值到 INT32 叶子会被拒绝。 */
IEC_API int iec_client_read_int64(IecClient *client, const char *domain, const char *item, int64_t *value);
IEC_API int iec_client_write_int64(IecClient *client, const char *domain, const char *item, int64_t value);
/* INT128。be 为 16 字节大端二进制补码。较短 INTEGER 会符号扩展；超过 8 字节的值写到较窄叶子会被拒绝。 */
IEC_API int iec_client_read_int128(IecClient *client, const char *domain, const char *item, uint8_t be[16]);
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
/* Unicode255 叶子。读时 VisibleString 会按 UTF-8 文本收下；写时按 MMSString（0x90）编码。
   目标缓冲装不下时失败，不截断。内容须为合法 UTF-8 且不能夹 0。 */
IEC_API int iec_client_read_utf8(IecClient *client, const char *domain, const char *item, char *dst, size_t cap);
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
IEC_API int iec_client_file_open(IecClient *client, const char *name, int32_t *frsm, uint32_t *size);
/* moreFollows 若出现必须是 1 字节 BOOLEAN；没带时按 ISO 缺省 TRUE。
   fileData 和 moreFollows 各只能出现一次，并要穿过确认 PDU 和高位服务标签。
   应答服务体只能带 fileData 和 moreFollows。 */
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
IEC_API int iec_client_file_attr(IecClient *client, const char *name, uint32_t *size, uint32_t *mtime);
/* SetFile：MMS ObtainFile。源文件在服务端则进程内复制；否则服务端向本客户端 FileOpen 拉取。
   客户端用 iec_client_file_add 准备源文件。FileOpen 应答必须带 frsmID 和 sizeOfFile。FileClose 应答应为空。
   对端文件确认解不开时，原 ObtainFile 回文件语法错并结束这次拉取。只有发起拉取的连接可以回确认。
   ObtainFile 应答应为空。 */
IEC_API int iec_client_file_obtain(IecClient *client, const char *source, const char *dest);
/* 客户端侧文件，供对端 ObtainFile 来拉。最多 256 份，单份最多 64MiB。
   对端 FileOpen/Read/Close 解不开或文件不存在时回 ConfirmedError，不断开本端正在等的请求。
   关联断开后清掉打开的文件句柄。 */
IEC_API int iec_client_file_add(IecClient *client, const char *name, const void *data, size_t len);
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
IEC_API int iec_client_sg_select_edit(IecClient *client, const char *domain, const char *item, uint32_t sg);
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
IEC_API int iec_client_log_read(IecClient *client, const char *journal, char *buf, size_t cap);
/* QueryLog 的 Journal 变量。dst 依次排出各条 listOfVariables 里的 MMS Data；out_len 可空。
   翻页用 JournalEntry 第一条 0x80 当 EntryID。条目必须带 occurrenceTime，以及 data 或 annotation。
   应答服务体只能带条目表和 moreFollows。条目表里只能是 JournalEntry SEQUENCE。每条 Journal-Variable 名字后面只能有一条 Data，且必须是 MMS Data 标签。LCB 记下的变量名写成 domain/LN$FC$数据名。 */
IEC_API int iec_client_log_vars(IecClient *client, const char *journal, uint8_t *dst, size_t cap, size_t *out_len);
/* QueryLogAfter。entry/n 是 EntryID，只能 4 或 8 字节；n 为 0 时读全部。
   翻页用 JournalEntry 第一条 0x80，不用 occurrenceTime。条目表里只能是 JournalEntry SEQUENCE。
   data 形式必须带 listOfVariables，每条变量名后面只能有一条 MMS Data。 */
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

#endif
