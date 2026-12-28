#ifndef IEC_MODEL_H
#define IEC_MODEL_H

/* 库内部结构。调用方只看见 iec61850.h 里的不透明句柄。
   内存按块从 arena 分配，模型销毁时整块释放。节点、报告、GOOSE 都挂在 IecModel 上。 */

#include "iec61850/iec61850.h"
#include "comm/diag.h"
#include "mms/mms_def.h"

/* MMS 域名最长。VisibleString255 再加结尾 0。 */
#define IEC_MMS_DOMAIN_MAX 256
/* MMS 对象名最长。与 IEC_OBJREF_MAX 对齐，LN$FC$DO$DA 嵌套后仍装得下。 */
#define IEC_MMS_ITEM_MAX 512
/* 逻辑节点名 prefix+lnClass+inst。IEC_OBJREF_MAX 见公开头。 */
#define IEC_LN_NAME_MAX 128

/* 内存块。模型里的名字和树节点都从这里分配，销毁时整块释放。 */
typedef struct IecBlock {
  struct IecBlock *next; /* 下一块 */
  size_t used;           /* 已用字节 */
  size_t cap;            /* 本块容量 */
} IecBlock;

/* Communication 里一条 ConnectedAP 的地址，用来把关联对端对上 IED。 */
typedef struct IecApAddr {
  char ied[65];
  char ip[48]; /* IPv4 点分或 IPv6 全文 */
} IecApAddr;

/* SMVSettings 列出的一种采样率。mod：0 SmpRate，1 SamplesPerSec，2 SecPerSamples。 */
typedef struct IecSvRate {
  uint32_t v;
  uint8_t mod;
} IecSvRate;

/* 数据树节点。叶子存值，结构只挂子节点。 */
typedef struct IecNode {
  struct IecModel *owner; /* 所属模型，写值时用来通知报告和 GOOSE */
  char *name;             /* 这一级的名字，不含路径 */
  char fc[4];             /* 功能约束，结构成员沿用父节点的 */
  int kind;               /* 叶子种类，见 IEC_KIND_* */
  int b;                  /* 布尔过程值 */
  int32_t i32;            /* 有符号整数，ctlModel 也放这里 */
  int64_t i64;            /* INT64；bit_len==64 时用 */
  int64_t sub_i64;        /* 取代后的 INT64 */
  uint8_t i128[16];       /* INT128 二进制补码，大端 16 字节 */
  uint8_t sub_i128[16];   /* 取代后的 INT128 */
  uint32_t u32;           /* 无符号整数 */
  uint64_t u64;           /* INT64U；bit_len==64 时用 */
  uint64_t sub_u64;       /* 取代后的 INT64U */
  uint8_t u128[16];       /* INT128U 无符号大端 16 字节 */
  uint8_t sub_u128[16];   /* 取代后的 INT128U */
  float f;                /* 浮点 */
  uint32_t bits;          /* 位串低 32 位。bit0 是第一个发出去的位 */
  uint32_t sub_bits;      /* 取代后的低 32 位 */
  uint16_t bit_len;       /* 位串位数。品质 13，双点 2；通用 BitString 最长 8192 */
  uint8_t *bitb;          /* 完整位串字节，bit0 在第一字节最高位 */
  uint8_t *sub_bitb;      /* 取代后的完整位串字节 */
  char *vis;              /* 可见字符串，写入时复制进 arena */
  uint16_t vis_max;       /* VisStringN / Currency / Unicode 最大字节数；0 当 255 */
  uint8_t utc[8];         /* 8 字节 UTC：秒、小数、时间品质 */
  uint8_t sub_utc[8];     /* 取代后的 Timestamp / EntryTime */
  uint8_t *oct;           /* 八位组 */
  uint16_t oct_len;       /* 当前八位组缓冲长度 */
  uint16_t oct_max;       /* SCL OctetN 上限；0 表示未给出 */
  uint8_t oct_fixed;      /* 非 0：MAC、EntryID、Octet6 写入必须刚好这么长 */
  uint8_t *sub_oct;       /* 取代后的八位组 */
  uint16_t sub_oct_len;   /* 取代八位组长度 */
  uint16_t quality;       /* 品质。写 q 时同步同级位串 */
  int sub_on;             /* 非 0 表示取代生效 */
  int sub_bool;           /* 取代后的布尔 */
  int32_t sub_i32;        /* 取代后的整数 */
  float sub_f;            /* 取代后的浮点 */
  uint32_t sub_u32;       /* 取代后的无符号整数 */
  char *sub_vis;          /* 取代后的可见字符串 */
  double d;               /* FLOAT64；bit_len==64 时用 */
  double sub_d;           /* 取代后的 FLOAT64 */
  uint16_t sub_q;         /* 取代品质，编码时带上来源取代位 */
  char *sub_id;           /* subID，空表示没写过 */
  int is_setting;         /* 功能约束 SG 的定值 */
  int sg_n;               /* 已分配的定值组个数，跟 NumOfSG，最多 255 */
  int *sg_bool;           /* 各组的布尔定值，下标 0 是第 1 组 */
  int se_bool;            /* 编辑中的布尔，确认后才进入 sg_bool */
  int32_t *sg_i32;        /* 各组的整数定值 */
  int32_t se_i32;         /* 编辑中的整数 */
  int64_t *sg_i64;        /* 各组的 INT64 定值 */
  int64_t se_i64;         /* 编辑中的 INT64 */
  uint8_t (*sg_i128)[16]; /* 各组的 INT128 定值，大端补码 */
  uint8_t se_i128[16];    /* 编辑中的 INT128 */
  uint32_t *sg_u32;       /* 各组的无符号定值 */
  uint32_t se_u32;        /* 编辑中的无符号 */
  uint64_t *sg_u64;       /* 各组的 INT64U 定值 */
  uint64_t se_u64;        /* 编辑中的 INT64U */
  uint8_t (*sg_u128)[16]; /* 各组的 INT128U 定值，无符号大端 */
  uint8_t se_u128[16];    /* 编辑中的 INT128U */
  float *sg_f;            /* 各组的浮点定值 */
  float se_f;             /* 编辑中的浮点 */
  double *sg_d;           /* 各组的 FLOAT64 定值 */
  double se_d;            /* 编辑中的 FLOAT64 */
  char **sg_vis;          /* 各组的可见字符串定值 */
  char *se_vis;           /* 编辑中的可见字符串 */
  uint8_t (*sg_utc)[8];   /* 各组的 Timestamp / EntryTime 定值 */
  uint8_t se_utc[8];      /* 编辑中的时间 */
  uint8_t **sg_oct;       /* 各组的八位组定值 */
  uint16_t *sg_oct_len;   /* 各组八位组长度 */
  uint8_t *se_oct;        /* 编辑中的八位组 */
  uint16_t se_oct_len;    /* 编辑中的八位组长度 */
  uint32_t *sg_bits;      /* 各组的位串低 32 位（Check/Dbpos 等） */
  uint8_t **sg_bitb;      /* 各组的完整位串字节 */
  uint32_t se_bits;       /* 编辑中的位串低 32 位 */
  uint8_t *se_bitb;       /* 编辑中的完整位串字节 */
  int se_valid;           /* 非 0 表示编辑缓冲还没确认 */
  char *enum_id;          /* SCL EnumType 的 id，空表示 DAI 只收整数 */
  uint8_t trg;            /* DA 触发选项：dchg/qchg/dupd，见 IEC_TRG_* */
  uint8_t trg_set;        /* 非 0 表示 SCL 写过触发选项，子节点可继承 */
  uint8_t val_kind;       /* SCL valKind：0=Set，1=RO，2=Conf，3=Spec。RO/Spec 不许 MMS 写 */
  uint8_t val_import;     /* SCL valImport：非 0 时忽略 DAI/模板 Val */
  uint8_t transient;      /* LNodeType DO transient：读过之后脉冲状态回到缺省 */
  char *saddr;            /* DAI sAddr，空表示没写短地址 */
  struct IecNode *parent; /* 父节点，根为 NULL */
  struct IecNode *child;  /* 第一个子节点 */
  struct IecNode *next;   /* 下一个兄弟 */
} IecNode;

/* SCL EnumType 里的一条序号。DAI 的 Val 可以写名字。 */
typedef struct IecEnumOrd {
  char *id;   /* EnumType id */
  char *name; /* EnumVal 文本 */
  int32_t ord; /* 序号 */
  struct IecEnumOrd *next;
} IecEnumOrd;

/* 逻辑设备。domain 是 MMS 域名。 */
typedef struct IecLd {
  char *domain; /* ldName，没有就用 IED 名加 inst */
  char *inst;   /* LDevice 的 inst */
  IecNode *lns; /* 逻辑节点链表 */
} IecLd;

/* 数据集。成员是 FCDA 解析出来的节点。 */
typedef struct IecDataSet {
  char *name;     /* LN$数据集名 */
  IecLd *ld;      /* 所属逻辑设备 */
  IecNode *ln;    /* 数据集所在的逻辑节点 */
  IecNode **mem;  /* 成员，可空 */
  char **mem_fc;  /* 成员功能约束。整 DO 且节点无 fc 时用 SCL FCDA 的 fc */
  int nmem;       /* 成员个数 */
  int dynamic;    /* 非 0 表示 CreateDataSet 建的，可以删 */
} IecDataSet;

/* 一条待发报告。成员下标和数据集一致。成员快照按数据集个数堆分配。 */
typedef struct IecRptSlot {
  uint8_t *reason;     /* 每个成员的触发原因，IEC_TRG_* */
  uint8_t utc[8];      /* 条目时间，编码时转成 BinaryTime */
  int nmem;            /* 数据集成员数 */
  int ncap;            /* reason/has_bool 等数组容量 */
  uint8_t *has_bool;   /* 该成员是否记下了布尔 */
  uint8_t *bval;       /* 布尔快照 */
  uint8_t *has_float;  /* 该成员是否记下了浮点 */
  float *fval;         /* 浮点快照 */
  uint8_t *incl;       /* 包含位，bit0 在字节最低位，编码时再倒成位串 */
  uint8_t **data;      /* 各成员触发时的 MMS Data 快照 */
  size_t *data_len;    /* data[i] 长度 */
  uint8_t ovfl;        /* 这条报告覆盖过更早的缓冲 */
  uint8_t entry_id[8]; /* BRCB 条目标识 */
  uint16_t seg_at;     /* 下一分段从哪个成员开始 */
  uint16_t sub_sq;     /* SubSeqNum，同一条报告的分段共用 SqNum */
  uint32_t open_ms;    /* BufTm 窗口起点 */
  uint8_t hold;        /* 窗口内先合并，到点再发 */
} IecRptSlot;

/* 报告控制块的一个实例。max>1 时每个实例一条，RptID 必须不同。 */
typedef struct IecRcb {
  char *name;          /* 实例名，可能带两位序号 */
  char rpt_id[IEC_OBJREF_MAX]; /* 报文里的 RptID */
  int buffered;        /* 非 0 为 BRCB */
  IecDataSet *ds;      /* 关联数据集，可空 */
  IecNode *ln;         /* 控制块所在逻辑节点 */
  uint8_t trg;         /* 触发选项 TrgOps，见 IEC_TRG_* */
  uint16_t opt;        /* 可选字段 OptFlds，见 IEC_RPT_* */
  uint32_t buf_ms;     /* BufTm，毫秒。窗口内的数据变化并进同一条 */
  uint32_t intg_ms;    /* IntgPd，0 表示没有完整性周期 */
  int reserved;        /* URCB 的 Resv。非 0 表示已被某个客户端预留 */
  uint32_t conf_rev;   /* 配置版本 ConfRev */
  int enabled;         /* 客户端已使能 */
  uint32_t owner;      /* 使能它的客户端编号，内部用 */
  uint8_t owner_oct[64]; /* 8-1 Owner：关联对端地址八位组，最长 64 */
  uint8_t owner_n;     /* owner_oct 有效长度，0 表示空 Owner */
  uint16_t sq;         /* SqNum。URCB 只用低 8 位 */
  uint32_t entry_n;    /* 下一条 EntryID */
  int buf_cap;         /* BRCB 缓冲槽 256；URCB 为 1。不能为 0 */
  int buf_len;         /* 缓冲里还没取走的条数 */
  int buf_head;        /* 最旧一条的下标 */
  IecRptSlot *slot;    /* 环形缓冲槽 */
  int pending;         /* 非 0 表示有待编码的条目 */
  uint32_t last_intg;  /* 上次完整性报告的时刻 */
  int intg_started;    /* 非 0 表示周期已经从某个时刻开始计 */
  uint32_t resv_until; /* BRCB ResvTms 到期的单调毫秒，0 表示未预留 */
  int resv_excl;       /* Ed2：ResvTms=-1 组态独占 */
  int gi_pending;      /* 非 0 表示要发总召唤 */
  int seg_max;     /* 分段时一条报告的内容上限。0 表示用缺省 900 */
  char *clients;   /* RptEnabled/ClientLN，每行 ied/LN，可空 */
} IecRcb;

/* GOOSE 控制块。重传间隔从 t1 加倍到 t0。 */
typedef struct IecGse {
  char *name;         /* 控制块名，报文里的 gocbRef 暂用这个名字 */
  char go_id[IEC_VISID_MAX]; /* goID，SCL 的 appID */
  IecDataSet *ds;     /* 关联数据集 */
  IecLd *ld;          /* 所属逻辑设备 */
  IecNode *ln;        /* 控制块所在的逻辑节点 */
  int go_ena;         /* 是否发布 GoEna。缺省为 1，写 0 停止发布 */
  uint8_t mac[6];     /* 目的组播地址，缺省 01-0C-CD-01-.. */
  uint16_t appid;     /* 应用标识 APPID */
  uint16_t vlan;      /* 0 表示不带 VLAN */
  uint8_t prio;       /* VLAN 优先级 */
  uint32_t conf_rev;  /* 配置版本 ConfRev */
  uint32_t st_num;    /* 状态变了加一，序号清零 */
  uint32_t sq_num;    /* 同一状态下的重传序号 */
  uint32_t tal_ms;    /* 允许存活时间 */
  uint32_t t0_ms;     /* 稳定后的重传周期 */
  uint32_t t1_ms;     /* 变位后的第一次重传 */
  uint32_t interval;  /* 当前重传间隔 */
  uint32_t next_ms;   /* 下次重传的单调毫秒 */
  uint32_t rx_ms;     /* 最近一次订阅匹配到的单调毫秒 */
  uint32_t rx_tal;    /* 对端允许存活时间 timeAllowedtoLive，毫秒 */
  int rx_live;        /* 非 0：TAL 未超时 */
  uint32_t rx_st;     /* 最近一次订阅到的 stNum */
  int rx_sim;         /* 最近一帧是否仿真 */
  int armed;          /* 非 0 才重传 */
  int nds_com;        /* 需要组态 NdsCom。没有数据集时为 1 */
  uint8_t src[6];     /* 源 MAC，缺省只把最后一字节置 1 */
  uint16_t vlan_outer; /* 非 0：QinQ 外层 VLAN-ID */
  int fixed_len;       /* 0 跟随版本，1 定长 4 字节，-1 压缩 INTEGER */
  char *ied_names;     /* GSEControl/IEDName，每行一个，可空 */
} IecGse;

/* 采样值控制块。smpCnt 每发一帧加一。 */
typedef struct IecSvCb {
  char *name;         /* 控制块名 */
  char sv_id[IEC_VISID_MAX]; /* 采样标识 svID */
  IecDataSet *ds;     /* 关联数据集 */
  IecLd *ld;          /* 所属逻辑设备 */
  IecNode *ln;        /* 所在逻辑节点 */
  int sv_ena;         /* SvEna。缺省为 1，写 0 则 publish 直接返回 */
  int uni;            /* 非 0 为 USVCB（LN$US$），0 为 MSVCB（LN$MS$） */
  int resv;           /* USVCB.Resv。MSVCB 没有此属性 */
  uint32_t resv_owner; /* 预留者 client_id，0 表示无人 */
  int le92;           /* 非 0 时整数通道按 9-2LE：4 字节值 + 4 字节品质 */
  uint8_t mac[6];     /* 缺省 01-0C-CD-04-.. */
  uint16_t appid;     /* 应用标识 APPID */
  uint16_t vlan;      /* 0 表示不带 VLAN */
  uint8_t prio;       /* VLAN 优先级 */
  uint32_t conf_rev;  /* 配置版本 ConfRev */
  uint16_t smp_cnt;   /* 采样计数 smpCnt */
  uint8_t no_asdu;    /* 一帧 ASDU 个数 noASDU，缺省 1 */
  uint16_t smp_rate;  /* SCL smpRate / MMS SmpRate */
  uint16_t smp_mod;   /* SCL smpMod / MMS SmpMod：0 每周波，1 每秒，2 秒/采样 */
  uint8_t smp_synch;  /* 0 未同步 */
  uint8_t refr_tm[8]; /* 最近一次发布写入的 refrTm */
  int has_gm;         /* 非 0 时 ASDU 带 gmIdentity */
  uint8_t gm_id[8];   /* gmIdentity */
  uint8_t src[6];     /* 源 MAC */
  uint32_t rx_ms;     /* 最近一次订阅匹配的单调毫秒 */
  int rx_live;        /* 非 0：订阅仍有效（缺省 1 秒） */
  int rx_sim;         /* 最近一帧是否仿真 */
  uint16_t vlan_outer; /* 非 0：QinQ 外层 VLAN-ID */
  uint8_t **hist;     /* 连续采样快照，长度随 noASDU 和 seqData 增长 */
  size_t *hist_len;   /* hist[i] 字节数 */
  int hist_cap;       /* hist 槽数，至少等于 noASDU */
  int hist_n;         /* 队列里已有的采样条数 */
  int hist_i;         /* 下一条写入下标 */
  uint8_t opt; /* ASDU 可选字段，IEC_SVOPT_*，缺省 IEC_SVOPT_DEFAULT */
  int fixed_len; /* 0 跟随版本，1 定长 INTEGER，-1 压缩 */
  char *ied_names; /* SampledValueControl/IEDName，每行一个，可空 */
} IecSvCb;

/* 一个可控数据对象。引用形如 domain/LN.DO。 */
typedef struct IecCtl {
  IecNode *do_node;   /* 可控数据对象 */
  IecNode *ctl_model; /* CF 下的 ctlModel */
  IecNode *st_val;    /* 执行成功后要更新的状态 */
  char *ref;          /* 对象引用，形如 域名/逻辑节点.数据对象 */
  uint32_t owner;     /* 当前选择者。0 表示没被选 */
  uint32_t deadline;  /* 选择超时的单调毫秒 */
  int state;          /* 0 空闲，1 已选择 */
  int sbo_ms;         /* 选择保持时间，缺省 30 秒 */
  int sbo_many;       /* sboClass=operate-many 时执行后仍保持选择 */
  uint32_t pulse_until; /* 脉冲下一拍单调毫秒，0 表示没有进行中的脉冲 */
  uint32_t pulse_left;  /* 还要发出的脉冲次数 */
  uint32_t pulse_on;    /* pulseConfig.onDur */
  uint32_t pulse_off;   /* pulseConfig.offDur */
  int pulse_phase;      /* 1 正在 onDur，0 正在 offDur */
  int pulse_bool;       /* 脉冲期间的布尔 ctlVal */
  int pulse_dbpos;      /* 脉冲期间的双点 ctlVal */
  int pulse_bool_ok;
  int pulse_dbpos_ok;
  int timed;          /* 非 0 表示等 operTm 到点再执行 */
  IecCtlCmd pending;  /* TimeActivatedOperate 记下的命令 */
  int oper_ms;        /* operTimeout，0 表示状态对上就结束 */
  int oper_wait;      /* 增强安全：等过程值跟上 ctlVal */
  uint32_t oper_until; /* operTimeout 到期的单调毫秒 */
  IecCtlCmd oper_cmd; /* 正在等过程值的那次 Operate */
  int sel_val_set;    /* 非 0：SBOw 已记下 ctlVal，Operate 必须一致 */
  int sel_bool;       /* SBOw 记下的布尔 ctlVal */
  int sel_dbpos;
  int32_t sel_i32;
  float sel_f;
  uint8_t sel_ctl_num; /* SBOw 记下的 ctlNum */
  int sel_test;        /* SBOw 记下的 Test */
  int sel_or_cat;      /* SBOw 记下的 origin.orCat */
  int sel_or_len;      /* SBOw 记下的 orIdent 长度 */
  uint8_t sel_or_ident[64];
} IecCtl;

/* 日志控制块。LogEna 后，数据集变化写入对应日志。 */
typedef struct IecLcb {
  char *name;         /* 控制块名 */
  char log_ref[IEC_OBJREF_MAX]; /* 日志引用 LogRef，可写到 MMS 对象引用 */
  IecDataSet *ds;     /* 关联数据集 */
  IecLd *ld;          /* 所属逻辑设备 */
  IecNode *ln;        /* 所在逻辑节点 */
  IecLd *log_ld;      /* 日志所在逻辑设备，可与控制块不同 LD */
  IecNode *log_ln;    /* 日志所在逻辑节点 */
  char log_ldinst[65]; /* SCL LogControl ldInst，空表示本 LD */
  char log_prefix[12]; /* SCL prefix */
  char log_lnclass[8]; /* SCL lnClass，空表示本 LN */
  char log_lninst[13]; /* SCL lnInst */
  int log_ena;        /* 是否记日志 LogEna */
  uint8_t trg;        /* 触发选项 TrgOps */
  uint32_t intg_ms;   /* 完整性周期 IntgPd，0 表示没有完整性记日志 */
  uint32_t buf_ms;    /* 缓冲时间 BufTm，毫秒 */
  uint32_t last_intg; /* 上次完整性记日志的时刻 */
  uint32_t nentry;    /* 已记条目数，编 NewEntr */
  uint8_t old_id[8];  /* OldEntr */
  uint8_t new_id[8];  /* NewEntr */
  uint8_t old_tm[8];  /* OldEntrTm */
  uint8_t new_tm[8];  /* NewEntrTm */
  uint8_t opt;        /* 日志条目可选字段，8 位 */
  int buf_pend;       /* BufTm 窗口里还有未写出的变化 */
  uint32_t buf_open;  /* BufTm 窗口起点，单调毫秒 */
  char pend_txt[IEC_OBJREF_MAX]; /* 窗口内最后一次变化的日志文本 */
} IecLcb;

/* 一份 Journal 最多保留的条数。满了丢掉最旧一条，EntryID 不重排。 */
#define IEC_LOG_ENTRY_MAX 4096
/* 进程内日志，线上走 MMS Journal。 */
typedef struct IecLog {
  char *name;      /* 日志名 */
  char *domain;    /* 所属 MMS 域名；空表示装置侧临时日志 */
  IecNode *ln;     /* 所在逻辑节点，可空 */
  char **text;     /* 各条文本 */
  uint32_t *ms;    /* 各条时间，QueryLogByTime 用 Unix 秒 */
  uint8_t **vars;  /* 各条 Journal 变量，已编成 SEQUENCE OF Journal-Variable */
  size_t *vars_n;  /* 各条变量字节数 */
  int n;           /* 条数 */
  uint32_t seq0;   /* 现存第一条的 EntryID。丢掉旧条后加一 */
} IecLog;

/* 进程内文件副本，线上走 MMS File。 */
typedef struct IecBlob {
  char *name;     /* 文件名 */
  uint8_t *data;  /* 内容 */
  size_t len;     /* 字节数 */
  uint32_t mtime; /* lastModified，Unix 秒（与 UTC 对表） */
} IecBlob;

/* 可增长的编码缓冲。 */
typedef struct IecBuf {
  uint8_t *data; /* 已编码字节 */
  size_t len;    /* 当前长度 */
  size_t cap;    /* 容量 */
  int err;       /* 非 0：长度回填失败或写入失败，调用方应丢掉这次编码 */
} IecBuf;

/* 8-1 关联寻址。选择子缺省 00 01。 */
typedef struct IecOsiAddr {
  uint8_t tsel[16];
  uint8_t tsel_n;
  uint8_t ssel[16];
  uint8_t ssel_n;
  uint8_t psel[16];
  uint8_t psel_n;
  uint8_t ap_title[32]; /* BER OBJECT IDENTIFIER 内容 */
  uint8_t ap_title_n;
  int ae_qual; /* 小于 0 表示不出现 AE-qualifier */
  char password[IEC_PW_MAX]; /* ACSE GraphicString，空表示不认证 */
} IecOsiAddr;

/* SCL Inputs/ExtRef，把对端 GOOSE/SV 成员写到本地节点。 */
typedef struct IecExtRef {
  IecNode *dst;  /* intAddr 解析出的本地叶子 */
  char ied[65];      /* iedName，SCL tName 最长 64，含结尾 0 */
  char ld[65];       /* ldInst / srcLDInst，SCL tName 最长 64 */
  char ln[128];      /* prefix+lnClass+inst */
  char don[65];      /* doName，SCL tName 最长 64 */
  char dan[65];      /* daName，SCL tName 最长 64 */
  char cb[128];      /* srcCBName，空则只按 goID/APPID/confRev 过滤 */
  char svc[8];       /* serviceType：GOOSE / SMV，空表示按控制块名推断 */
  uint16_t appid;    /* ExtRef/通信参数 APPID，0 表示不判 */
  uint32_t conf_rev; /* 期望 ConfRev，0 表示不判 */
  uint32_t last_ms;  /* 最近一次写入的单调毫秒 */
  uint32_t tal_ms;   /* 最近一帧 timeAllowedtoLive */
  int live;          /* TAL 未超时 */
} IecExtRef;

#define IEC_FILE_CHUNK 4096 /* FileRead 一块的上限，服务端与客户端相同 */
/* 同时打开的 FileOpen 句柄上限。 */
#define IEC_FRSM_MAX 32
/* 进程内文件份数上限。同名覆盖不算新文件。 */
#define IEC_FILE_MAX 256
/* 一份文件内容上限，ObtainFile 拉下来的也按这个停。 */
#define IEC_FILE_BYTES_MAX (64u * 1024u * 1024u)
/* 进程内 Journal 份数上限。LogRef 换到新名时才会再建一份。 */
#define IEC_LOG_MAX 256
/* DynDataSet 没写 max / maxAttributes 时的本库上限。 */
#define IEC_DYN_DS_MAX 256
#define IEC_DYN_DS_ATTR 256

/* 一个已打开的文件句柄。 */
typedef struct IecFrsm {
  int id;          /* FileOpen 返回的 frsm，0 空闲 */
  int idx;         /* files 下标 */
  size_t off;      /* 下次读偏移 */
  uint32_t owner;  /* 打开该句柄的 MMS 连接号 */
} IecFrsm;

void iec_time_gentime(uint32_t sec, char *dst, size_t cap);
void iec_osi_addr_default(IecOsiAddr *a);
int iec_osi_parse_hex(const char *s, uint8_t *out, int cap);
int iec_osi_parse_oid(const char *s, uint8_t *out, int cap);
/* 空指针该项不改。ae_qual 始终写入。 */
int iec_osi_addr_set(IecOsiAddr *a, const char *tsel, const char *ssel, const char *psel, const char *ap_title,
                     int ae_qual);
/* SCL P@type：OSI-TSEL 等。 */
int iec_osi_addr_set_p(IecOsiAddr *a, const char *type, const char *text);
int iec_kind_from_btype(const char *btype);
int iec_kind_bit_len(const char *btype);
/* SCL INT8/INT16U 等 → 8/16/24/32/64。Enum 为 8。不是整数时 0。 */
int iec_kind_int_bits(const char *btype);
int iec_int_fits(int64_t v, int bits);
int iec_uint_fits(uint64_t v, int bits);
int iec_kind_octet_len(const char *btype);
int iec_oct_cap(const IecNode *node);
/* MAC、EntryID、Octet6 为 1，其余八位组为 0。 */
int iec_oct_fixed(const IecNode *node);
/* VisString64 → 64，Currency → 3，ObjRef → 129，Unicode255 → 255。 */
int iec_kind_vis_max(const char *btype);
int iec_vis_cap(const IecNode *node);
int iec_blob_index(const IecBlob *files, int n, const char *name);
int iec_blob_add(IecBlob **files, int *n, char *name, const void *data, size_t len);
IecGse *iec_gse_find(IecModel *model, const char *ln, const char *name);
IecSvCb *iec_sv_find(IecModel *model, const char *ln, const char *name);
int iec_mms_take_filename(const uint8_t *p, size_t n, char *dst, size_t cap);
size_t iec_file_next_chunk(size_t len, size_t off, int *more);
void iec_mms_file_open_resp(IecBuf *resp, uint32_t invoke, int32_t frsm, size_t file_len);
void iec_mms_file_read_resp(IecBuf *resp, uint32_t invoke, const uint8_t *data, size_t take, int more);
int iec_mms_confirmed_high_ok(IecBuf *resp, uint32_t invoke, uint32_t num);
int iec_osi_cr_build(IecBuf *out, uint16_t dst_ref, uint16_t src_ref, const IecOsiAddr *a);
int iec_osi_cc_build(IecBuf *out, uint16_t dst_ref, uint16_t src_ref, const IecOsiAddr *a);
/* 套上 COTP DT（LI=2，0xF0，EOT）。关联之后发出会话 PDU 时调用。 */
int iec_cotp_dt_wrap(IecBuf *out, const uint8_t *ses, size_t n);
/* 解开一条 COTP DT。eot 非 0 表示本 TSDU 结束。不是 DT 或长度不对返回 -1。 */
int iec_cotp_dt_split(const uint8_t *p, size_t n, const uint8_t **user, size_t *user_n, int *eot);
/* 在已有会话缓冲前插入 COTP DT。失败保持原缓冲。 */
int iec_cotp_dt_prefix(IecBuf *ses);
int iec_osi_associate_request_addr(IecBuf *out, const IecOsiAddr *a);
int iec_osi_associate_response_addr(IecBuf *out, const uint8_t *initiate, size_t initiate_len, const IecOsiAddr *a);
int iec_osi_aarq_password(const uint8_t *user, size_t n, char *dst, size_t cap);
int iec_data_apply(IecModel *model, IecNode *node, const uint8_t *p, size_t n);

/* 整个模型。服务端和客户端共用这一份。 */
struct IecModel {
  IecBlock *block; /* arena 链表 */
  char ied[65];    /* IED 名，SCL tName 最长 64 */
  char ap[65];     /* AccessPoint 名 */
  int scl_edition;          /* IEC_EDITION_*，装 SCL 后可覆盖 */
  char scl_version[16];     /* Header@version，文档版本 */
  char scl_revision[16];    /* Header@revision */
  char scl_release[8];      /* Header@release */
  char scl_header_id[256];  /* Header@id，schema 必填 */
  char scl_ns_version[16];  /* SCL 根 version，schema 如 2007 */
  char scl_ns_revision[8];  /* SCL 根 revision，如 B */
  char scl_ns_release[8];   /* SCL 根 release，如 4 → Ed2.1 */
  IecLd *lds;      /* 逻辑设备数组 */
  int nld;         /* 逻辑设备个数 */
  int ld_cap;      /* 已分配槽位。装 SCL 前一次留够，控制块里的 ld 指针才不会被 realloc 挪走 */
  IecDataSet **sets; /* 每条单独分配，创建时不会把已有指针挪走 */
  int nset;        /* 数据集个数 */
  IecRcb *rcbs;    /* 报告控制块数组 */
  int nrcb;        /* 报告实例个数 */
  IecGse *gses;    /* GOOSE 控制块数组 */
  int ngse;        /* GOOSE 控制块个数 */
  IecSvCb *svs;    /* 采样值控制块数组 */
  int nsv;         /* 采样值控制块个数 */
  IecCtl *ctls;    /* 可控对象数组 */
  int nctl;        /* 可控对象个数 */
  IecCtlFn ctl_fn; /* 控制钩子，非 0 返回值表示拒绝 */
  void *ctl_user;  /* 控制钩子用户指针 */
  IecDataFn data_fn; /* 数据变化钩子 */
  void *data_user; /* 数据变化钩子用户指针 */
  int act_sg;  /* 激活定值组，从 1 起 */
  int edit_sg; /* 正在编辑的组。0 表示没有编辑组 */
  int num_sg;  /* 定值组个数 */
  uint8_t sg_time[8]; /* 最近一次切换激活组的 UTC，SGCB.LActTm */
  uint32_t sg_resv_until; /* SGCB ResvTms 到期的单调毫秒，0 未预留 */
  uint32_t sg_resv_owner; /* 预留的客户端编号 */
  uint32_t sg_edit_owner; /* 主站选编辑组的客户端编号。0 表示装置侧或无人 */
  uint32_t sg_resv_cfg;   /* SCL SettingControl resvTms，选择编辑组时按这个秒数预留 */
  int ctl_err;            /* 非 0 表示有一条待发的控制信息报告 */
  char ctl_domain[IEC_MMS_DOMAIN_MAX]; /* 控制信息报告的域名 */
  char ctl_item[IEC_MMS_ITEM_MAX];     /* LastApplError 或 Oper */
  char ctl_obj[IEC_OBJREF_MAX];        /* CntrlObj，形如 domain/LN$CO$DO */
  int ctl_error;          /* LastApplError.Error。0 表示结束成功 */
  int ctl_cause;          /* 附加原因 AddCause */
  int ctl_or_cat;         /* 命令来源类别 origin.orCat */
  uint8_t ctl_ident[64];  /* 命令来源标识 origin.orIdent */
  int ctl_ident_n;        /* orIdent 长度 */
  uint8_t ctl_num;        /* 控制序号 ctlNum */
  uint32_t ctl_owner;     /* 这条控制信息报告要发给的客户端编号 */
  IecFrameFn goose_fn;    /* GOOSE 发帧钩子 */
  void *goose_user;       /* GOOSE 钩子用户指针 */
  IecFrameFn sv_fn;       /* 采样值发帧钩子 */
  void *sv_user;          /* 采样值钩子用户指针 */
  IecLog *logs;    /* 进程内日志 */
  int nlog;        /* 日志个数 */
  IecLcb *lcbs;    /* 日志控制块 */
  int nlcb;        /* 日志控制块个数 */
  int sim;         /* 非 0：GOOSE/SV 仿真位 */
  uint32_t logical_st;  /* GetServerStatus 逻辑状态，0 允许改 */
  uint32_t physical_st; /* GetServerStatus 物理状态，0 运行 */
  IecBlob *files;  /* 进程内文件 */
  int nfile;       /* 文件个数 */
  IecFrsm *frsm;   /* 同时打开的文件句柄，按需增长，不超过 IEC_FRSM_MAX */
  int nfrsm;       /* 已分配的句柄槽 */
  int frsm_seq;    /* 下一个句柄号 */
  char vendor[256];    /* Identify 的厂商名 vendorName，空则用 iec61850 */
  char ident_mdl[256]; /* Identify 的型号 modelName */
  char revision[256];  /* Identify 的版本 revision，VisibleString 最长 255 */
  uint32_t now_ms; /* 最近一次 tick 传入的单调时间 */
  IecOsiAddr osi;      /* ConnectedAP 的 TSEL/SSEL/PSEL/AP-Title */
  char ip[16];         /* ConnectedAP P type=IP，空表示没写 */
  char ip_subnet[16];  /* IP-SUBNET */
  char ip_gateway[16]; /* IP-GATEWAY */
  char ipv6[48];       /* ConnectedAP P type=IPv6，空表示没写 */
  char ipv6_subnet[8]; /* IPv6-SUBNET，如 /64 */
  char ipv6_gw[48];    /* IPv6-GATEWAY */
  uint16_t mms_port;   /* MMS-Port 或 IP-TCP-PORT，0 表示没写，对外当 102 */
  int auth;            /* SCL Authentication，IEC_AUTH_* */
  uint32_t svc;        /* SCL Services 能力位，IEC_SVC_* */
  int svc_seen;        /* 非 0：写了 Services */
  uint32_t cap_assoc;  /* DynAssociation max，0xffffffff 未声明 */
  int rpt_bufmode;     /* 0 both 1 unbuffered 2 buffered */
  int go_fix_svc;      /* GOOSE fixedOffs 能力 */
  int sv_delivery;     /* 0 multicast 1 unicast 2 both */
  int sg_edit_resv;    /* SGEdit resvTms */
  uint16_t name_len;   /* Services nameLength，0 表示不限制 */
  IecApAddr *aps;      /* 全部 ConnectedAP 地址 */
  int nap;
  IecSvRate *sv_rates; /* SMVSettings 采样率表 */
  int n_sv_rate;
  uint32_t srv_timeout; /* Server timeout 秒，0 表示不按 SCL 断开 */
  int set_to_ro;        /* ValueHandling setToRO */
  char *assoc_ieds;     /* Server/Association 的客户端 IED，每行一个；空表示不限制 */
  uint32_t cap_conf_ds;   /* ConfDataSet max，0xffffffff 表示未声明 */
  uint32_t cap_conf_attr; /* ConfDataSet maxAttributes */
  uint32_t cap_dyn_ds;    /* DynDataSet max */
  uint32_t cap_dyn_attr;  /* DynDataSet maxAttributes */
  uint32_t cap_rpt;       /* ConfReportControl max，按展开后的实例 */
  uint32_t cap_rpt_buf;   /* ConfReportControl maxBuf，BRCB 实例上限；0xffffffff 未声明 */
  int rpt_buf_conf;       /* ConfReportControl bufConf */
  int sv_delivery_conf;   /* SMVsc deliveryConf */
  int sg_conf_resv;       /* ConfSG resvTms */
  int comm_ipv6;          /* CommProt ipv6 */
  int file_ftp;           /* FileHandling ftp，本库不实现 FTP */
  int file_ftps;          /* FileHandling ftps */
  uint32_t cli_svc;       /* ClientServices 能力位，IEC_CLI_* */
  int cli_svc_seen;       /* 非 0：写了 ClientServices */
  uint32_t cli_max_attr;  /* ClientServices maxAttributes，0xffffffff 未声明 */
  uint32_t cli_max_rpt;   /* maxReports */
  uint32_t cli_max_goose; /* maxGOOSE */
  uint32_t cli_max_smv;   /* maxSMV */
  uint32_t cap_sub_go;    /* SupSubscription maxGo，0xffffffff 未声明 */
  uint32_t cap_sub_sv;    /* SupSubscription maxSv */
  uint32_t cap_sigref;    /* ConfSigRef max，0xffffffff 未声明 */
  uint32_t red_prot;      /* RedProt 位，IEC_RED_* */
  uint32_t time_sync;     /* TimeSyncProt 位，IEC_TSYNC_* */
  uint32_t cap_log;       /* ConfLogControl max */
  uint32_t cap_goose;     /* GOOSE max */
  uint32_t cap_sv;        /* SMVsc max */
  int n_rpt_cb;           /* 已装入的 ReportControl 个数 */
  int conf_ds_mod;        /* ConfDataSet modify。没写 Services 时 1；写了 Services 却没写 ConfDataSet 时 0 */
  int conf_ln_fix_prefix; /* ConfLNs fixPrefix */
  int conf_ln_fix_inst;   /* ConfLNs fixLnInst */
  int sv_sps;             /* SMVSettings samplesPerSec */
  int sv_pdc_ts;          /* SMVSettings pdcTimeStamp */
  int sv_synch_src;       /* SMVSettings synchSrcId */
  int sv_kda;             /* SMVSettings kdaParticipant */
  int go_kda;             /* GSESettings kdaParticipant */
  int set_rpt_seen;       /* 非 0：写了 ReportSettings */
  int set_log_seen;       /* 非 0：写了 LogSettings */
  int set_gse_seen;       /* 非 0：写了 GSESettings */
  int set_sv_seen;        /* 非 0：写了 SMVSettings */
  uint8_t set_rpt_cb, set_rptid, set_rpt_ds, set_opt, set_buf, set_trg, set_intg; /* 0 Dyn 1 Conf 2 Fix */
  uint8_t set_log_cb, set_log_ena, set_log_ds, set_log_trg, set_log_intg;
  uint8_t set_go_cb, set_go_id, set_go_ds, set_go_label;
  uint8_t set_sv_cb, set_sv_id, set_sv_ds, set_sv_opt, set_sv_rate, set_sv_asdu;
  int set_rpt_resv, set_rpt_owner; /* ReportSettings resvTms/owner，缺省 0 */
  char phys_type[16];  /* PhysConn type，如 Connection */
  char phys_plug[32];  /* PhysConn Plug */
  char phys_cable[64]; /* PhysConn Cable */
  char phys_port[32];  /* PhysConn Port */
  int sg_seen;         /* 非 0：已经装过 SettingControl */
  int sg_ld_i;         /* SettingControl 所在逻辑设备下标；-1 表示没有 SGCB */
  IecExtRef *ext; /* SCL Inputs/ExtRef，GOOSE 订阅写入本地节点 */
  int nref;       /* ExtRef 条数 */
  uint8_t peer_oct[64]; /* 当前 MMS 请求对端地址，供 RCB Owner */
  uint8_t peer_n;       /* peer_oct 长度 */
  /* ObtainFile：源不在本进程时，服务端向客户端 FileOpen 拉取。 */
  int obtain_phase;        /* 0 空闲，2 等 FileOpen+，3 等 FileRead+，4 等 FileClose+ */
  uint32_t obtain_owner;   /* 正在拉文件的 MMS 连接号。0 表示空闲 */
  uint32_t obtain_invoke;  /* 原 ObtainFile 的 invokeID */
  uint32_t obtain_req_inv; /* 本端发出的 FileOpen/Read/Close invoke */
  char obtain_src[IEC_MMS_ITEM_MAX];
  char obtain_dst[IEC_MMS_ITEM_MAX];
  int32_t obtain_frsm;
  uint8_t *obtain_buf;
  size_t obtain_n;
  size_t obtain_cap;
  IecTrk trk; /* 最近一次服务跟踪，供 FC=SR 叶子和 iec_trk_last */
  IecEnumOrd *enums; /* SCL EnumType 序号表 */
};

/* arena：n 是字节数；s 复制进模型内存。
   model 模型句柄；n 长度或个数。 */
void *iec_arena_alloc(IecModel *model, size_t n);
char *iec_arena_str(IecModel *model, const char *s);

/* BER 缓冲。tag 是标签；v/p/s 是内容；bit_len 是位数。open/close 成对包一层。
   b 缓冲；n 要预留或写入的字节数；at 是 open 的返回值；tag 标签；v/p 内容。 */
int iec_buf_reserve(IecBuf *b, size_t n);
void iec_buf_free(IecBuf *b);
size_t iec_buf_open(IecBuf *b, uint8_t tag);
void iec_buf_close(IecBuf *b, size_t at);
int iec_buf_u8(IecBuf *b, uint8_t v);
int iec_buf_bytes(IecBuf *b, const void *p, size_t n);
int iec_buf_tlv(IecBuf *b, uint8_t tag, const void *p, size_t n);
int iec_buf_uint(IecBuf *b, uint8_t tag, uint32_t v);
int iec_buf_uint64(IecBuf *b, uint8_t tag, uint64_t v);
int iec_buf_uint128(IecBuf *b, uint8_t tag, const uint8_t be[16]);
/* 无符号 INTEGER 固定 width 字节（高位补 0；最高位为 1 时再垫 0x00）。 */
int iec_buf_uint_fixed(IecBuf *b, uint8_t tag, uint32_t v, int width);
int iec_buf_int(IecBuf *b, uint8_t tag, int32_t v);
int iec_buf_int64(IecBuf *b, uint8_t tag, int64_t v);
int iec_buf_int128(IecBuf *b, uint8_t tag, const uint8_t be[16]);
int iec_buf_bool(IecBuf *b, uint8_t tag, int v);
int iec_buf_vis(IecBuf *b, uint8_t tag, const char *s);
int iec_buf_float(IecBuf *b, uint8_t tag, float v);
int iec_buf_float64(IecBuf *b, uint8_t tag, double v);
int iec_buf_bitstr(IecBuf *b, uint8_t tag, uint32_t bits, int bit_len);
/* 任意长度位串。bytes 按 BER 排法：第一位在第一字节最高位。bit_len 位数。 */
int iec_buf_bitstr_bytes(IecBuf *b, uint8_t tag, const uint8_t *bytes, int bit_len);
int iec_buf_utc(IecBuf *b, uint8_t tag, const uint8_t utc[8]);
/* PHYCOMADDR：mac 6 字节，prio 优先级，vlan、appid 网络号。
   b BER 缓冲；mac 目的 MAC；prio VLAN 优先级；vlan VLAN；appid APPID。 */
int iec_buf_phyaddr(IecBuf *b, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
int iec_rd_phyaddr(const uint8_t *p, size_t n, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
/* PRIORITY 0–7，VLAN-ID 0–4095。mac 不可空。 */
int iec_phyaddr_valid(const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
int iec_appid_taken(const IecModel *model, uint16_t appid, int skip_gse, int skip_sv);
/* 别的 GOOSE 或采样值控制块是否已经用了这个目的 MAC。skip 没有则 -1。 */
int iec_mac_taken(const IecModel *model, const uint8_t mac[6], int skip_gse, int skip_sv);
/* 8 字节 UTC 转成 MMS BinaryTime（6 字节）：当天毫秒数 + 自 1984-01-01 的天数。
   b BER 缓冲；tag BER 标签；utc 8 字节 UTC。 */
int iec_buf_btime6(IecBuf *b, uint8_t tag, const uint8_t utc[8]);
/* 解码游标。只往前走，不改输入缓冲。 */
typedef struct IecRd {
  const uint8_t *p; /* 输入 */
  size_t n;         /* 输入长度 */
  size_t off;       /* 下一字节 */
} IecRd;

/* 读一个 TLV。tag/val/len 写出标签、内容和长度。
   r 读游标；tag BER 标签；val TLV 值；len 字节长度。 */
int iec_rd_tlv(IecRd *r, uint8_t *tag, const uint8_t **val, size_t *len);
/* 读一个服务号。31 以上按 ISO 9506 的高位标签（0xBF + 号）。
   r 读游标；svc 服务号；val TLV 值；len 字节长度。 */
int iec_rd_svc(IecRd *r, uint32_t *svc, const uint8_t **val, size_t *len);
int iec_rd_uint(const uint8_t *p, size_t n, uint32_t *out);
int iec_rd_uint64(const uint8_t *p, size_t n, uint64_t *out);
int iec_rd_uint128(const uint8_t *p, size_t n, uint8_t be[16]);
void iec_u128_from_u64(uint8_t be[16], uint64_t v);
int iec_u128_to_u64(const uint8_t be[16], uint64_t *out);
int iec_rd_int(const uint8_t *p, size_t n, int32_t *out);
int iec_rd_int64(const uint8_t *p, size_t n, int64_t *out);
int iec_rd_int128(const uint8_t *p, size_t n, uint8_t be[16]);
void iec_i128_from_i64(uint8_t be[16], int64_t v);
int iec_i128_to_i64(const uint8_t be[16], int64_t *out);
/* 拷贝可见字符串，保证结尾 0。装不下时截到 cap-1。 */
void iec_copy_vis(const uint8_t *p, size_t n, char *dst, size_t cap);
/* 拷贝可见字符串。装不下返回 -1，不截断。 */
int iec_copy_vis_fit(const uint8_t *p, size_t n, char *dst, size_t cap);
/* VisibleString 是否全是 ISO 646 可打印字符。空串为 1。 */
int iec_vis_charset_ok(const uint8_t *p, size_t n);
/* UTF-8 是否合法且不含 0 字节。空串为 1。 */
int iec_utf8_ok(const uint8_t *p, size_t n);
/* 拷贝以 0 结尾的可见字符串。装不下失败，不截断。
   dst 调用方缓冲；cap 缓冲容量；src 源串，空则写成空串。 */
int iec_copy_str_fit(char *dst, size_t cap, const char *src);
int iec_lines_count(const char *s);
int iec_lines_at(const char *s, int i, char *buf, size_t cap);
/* 按 $ 切开，最多 max 段。会改写 s。 */
int iec_split_dollar(char *s, char **p, int max);
int iec_dollar_count(const char *s);
/* 读第一个 TLV，标签须为 want。 */
int iec_rd_want(const uint8_t *p, size_t n, uint8_t want, const uint8_t **val, size_t *l);
/* 第一个 INTEGER；没有 TLV 时按整段内容解释。 */
int iec_rd_int_body(const uint8_t *p, size_t n, int32_t *out);
/* 深度优先：可见串 IEC_ASN_VISIBLE / IEC_ASN_GRAPHIC 交给 fn；构造类型继续往里走。 */
void iec_mms_walk_vis(const uint8_t *p, size_t n, void (*fn)(uint8_t tag, const uint8_t *v, size_t l, void *u),
                      void *u);
/* 位串内容含未用位数。bit0 是第一个数据字节的最高位。
   p 当前缓冲；n 长度或个数；bits 位串；bit_len 位数。 */
int iec_rd_bitstr(const uint8_t *p, size_t n, uint32_t *bits, int *bit_len);
/* 任意长度位串。dst 写出数据字节（不含未用位数），cap 为字节容量。 */
int iec_rd_bitstr_bytes(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, int *bit_len);
/* 位串最多 8192 位。 */
#define IEC_BITSTR_MAX 8192
int iec_bit_nbytes(int bit_len);
void iec_bits_from_u32(uint8_t *dst, uint32_t bits, int bit_len);
uint32_t iec_bits_to_u32(const uint8_t *src, int bit_len);
/* 把完整位串写进过程值，并同步低 32 位。 */
int iec_node_put_bits(IecNode *node, const uint8_t *bytes, int bit_len);
/* 当前生效的位串字节。bit_len 写出位数，可空。 */
const uint8_t *iec_node_bit_src(const IecNode *node, int *bit_len);
/* GetDataValues / GOOSE / SV 读 q 时的有效品质：取代源和 Ed2 试验位。存盘值不变。 */
uint16_t iec_q_view(const IecNode *q);
/* 往树上加节点。name 是这一级名字；fc 是功能约束；kind 是 IEC_KIND_*。
   model 模型句柄；ld 逻辑设备；name 名字。 */
IecNode *iec_ln_add(IecModel *model, IecLd *ld, const char *name);
IecNode *iec_node_add(IecModel *model, IecNode *parent, const char *name, const char *fc, int kind);
/* 按 NumOfSG 给设定节点分配各组缓冲。SCL 解析完 SettingControl 后对整棵树再扩一次。
   node 定值叶子。成功 0。 */
int iec_sg_ensure(IecNode *node);
/* SCL *Settings：seen 为 0 时按使能锁定；Fix 拒绝；Conf 使能时拒绝；Dyn 允许在线改。 */
int iec_cbset_locked(int seen, uint8_t how, int enabled);
int iec_sg_reserve(IecModel *model, int32_t seconds, uint32_t client_id);
/* 装 SCL 后按模型 NumOfSG 扩全部定值节点。 */
void iec_sg_fit_model(IecModel *model);
/* 激活组或编辑组的 0 基下标，夹在已分配组数内。 */
int iec_sg_index(const IecNode *node, int edit);
IecLd *iec_ld_add(IecModel *model, const char *domain, const char *inst);
/* 预先留下 n 个逻辑设备槽。装 SCL 时先数 LDevice 再分配，后面不再 realloc。 */
int iec_ld_reserve(IecModel *model, int n);
/* 把模型恢复成刚创建时的空状态。控制/数据/GOOSE/SV 钩子保留。 */
void iec_model_reset(IecModel *model);
/* 按 MMS 域名或 LDevice inst 查找。找不到返回 NULL。
   model 模型句柄；domain MMS 域名。 */
IecLd *iec_ld_by_name(IecModel *model, const char *domain);
const IecLd *iec_ld_of_domain(const IecModel *model, const char *domain);
/* 该逻辑设备是否应露出 LLN0$SP$SGCB。装了 SCL 时只在 SettingControl 所在 LD 上为真。 */
int iec_ld_has_sgcb(const IecModel *model, const IecLd *ld);
int iec_model_ln_count(const IecModel *model, const char *domain);
IecNode *iec_model_ln_at(IecModel *model, const char *domain, int index);
int iec_model_dataset_count(const IecModel *model, const char *domain);
int iec_model_dataset_item(const IecModel *model, const char *domain, int index, char *item, size_t cap);
int iec_model_dataset_member_count(const IecModel *model, const char *domain, const char *item);
IecNode *iec_model_dataset_member_at(IecModel *model, const char *domain, const char *item, int index);
int iec_model_dataset_dynamic(const IecModel *model, const char *domain, const char *item);
int iec_model_dataset_create(IecModel *model, const char *domain, const char *item, const char *const *members,
                             int nmem);
int iec_model_dataset_delete(IecModel *model, const char *domain, const char *item);
int iec_model_dataset_modify(IecModel *model, const char *domain, const char *item, const char *const *members,
                             int nmem);
int iec_model_dataset_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap,
                           size_t *out_len);
int iec_model_dataset_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
int iec_model_names(const IecModel *model, const char *domain, int name_class, char *buf, size_t cap);
int iec_model_server_dir(const IecModel *model, char *buf, size_t cap);
int iec_model_ln_dir(const IecModel *model, const char *domain, char *buf, size_t cap);
int iec_model_ln_objects(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
int iec_model_dataset_dir(const IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap);
int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap);
int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
int iec_model_read_all(IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap);
int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap,
                            size_t *out_len);
int iec_model_identify(const IecModel *model, char *vendor, size_t vcap, char *mdl, size_t mcap, char *rev, size_t rcap);
int iec_model_status(const IecModel *model, uint32_t *logical, uint32_t *physical);
int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical);
int iec_log_write(IecModel *model, const char *name, const char *text);
int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf, size_t cap);
int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member, int *index);
int iec_goose_ref(const IecModel *model, const char *domain, const char *gocb, int index, char *buf, size_t cap);
int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member, int *index);
int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap);
int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index);
int iec_log_status(const IecModel *model, const char *name, uint32_t *entries);
int iec_log_ensure(IecModel *model, const char *name);
/* 在指定逻辑设备上建日志。同一 LD 同名日志共用一份 Journal。 */
int iec_log_ensure_ld(IecModel *model, IecLd *ld, IecNode *ln, const char *name);
/* 按日志名查找。重名时须写成 域名/日志名。找不到或重名未写域名返回 NULL。 */
IecLog *iec_log_find(IecModel *model, const char *name);
const IecLog *iec_log_find_c(const IecModel *model, const char *name);
/* 列表用的名字：全模型唯一时用日志名，否则用 域名/日志名。 */
int iec_log_list_name(const IecModel *model, const IecLog *log, char *dst, size_t cap);
/* 读布尔时先看取代，再看当前定值组。
   node 数据节点。 */
int iec_effective_bool(const IecNode *node);
/* 给同级的 t 打上当前时间。
   node 数据节点。 */
void iec_stamp(IecNode *node);
/* 域特定对象名。domain 是 MMS 域名，item 是 LN$FC$…。
   b BER 缓冲；domain MMS 域名；item MMS 对象名。 */
void iec_mms_put_object_name(IecBuf *b, const char *domain, const char *item);
/* 服务号大于 30 时用 0xBF 高位标签。num 是服务号，at 是 open 返回的位置。
   b BER 缓冲；num。 */
size_t iec_mms_open_high(IecBuf *b, uint32_t num);
void iec_mms_close_high(IecBuf *b, size_t at);
void iec_mms_put_filename(IecBuf *b, const char *name);
int iec_mms_initiate_response(IecBuf *b, const uint8_t *req, size_t n);
int iec_mms_initiate_params(const uint8_t *p, size_t n, uint32_t *pdu, uint32_t *calling, uint32_t *called);
/* 按名字找逻辑节点或直接子节点。
   ld 逻辑设备；name 名字。 */
IecNode *iec_ld_find_ln(IecLd *ld, const char *name);
IecNode *iec_node_child_named(IecNode *parent, const char *name);
/* reason 是 IEC_TRG_*。报告和日志按 DA 的 dchg/qchg/dupd 过滤；GOOSE 仍按数据集成员通知。
   model 模型句柄；node 数据节点；reason 触发原因。 */
void iec_node_note_change(IecModel *model, IecNode *node, int reason);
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
IecDataSet *iec_ds_find(IecModel *model, IecLd *ld, const char *name);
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
int iec_ds_delete(IecModel *model, const char *domain, const char *item);
int iec_ds_modify(IecModel *model, const char *domain, const char *item, const char *const *members, int nmem);
/* 数据集 MMS 引用，如 DEMOLD0/LLN0$dsMeas。没有数据集时 dst 置空并失败。 */
int iec_ds_mms_ref(const IecDataSet *ds, char *dst, size_t cap);
/* 数据集成员 8-1 对象引用，如 DEMOLD0/GGIO1$ST$Ind1$stVal。装不下返回 -1。 */
int iec_ds_mem_mms_ref(const IecDataSet *ds, int i, char *dst, size_t cap);
/* 数据变化通知报告、GOOSE、日志控制块。reason 是 IEC_TRG_*。
   model 模型句柄；node 数据节点；reason 触发原因。 */
void iec_report_on_change(IecModel *model, IecNode *node, int reason);
void iec_goose_on_change(IecModel *model, IecNode *node);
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
int iec_osi_cc(IecBuf *out, uint16_t dst_ref, uint16_t src_ref);
int iec_osi_cc_ok(const uint8_t *tpkt_payload, size_t n);
int iec_osi_dr_ok(const uint8_t *tpkt_payload, size_t n);
int iec_osi_cotp_called_tsel(const uint8_t *tpkt_payload, size_t n, const uint8_t **sel, uint8_t *sel_n);
int iec_osi_cotp_tsel_ok(const uint8_t *tpkt_payload, size_t n, const IecOsiAddr *a);
int iec_osi_aare_ok(const uint8_t *user, size_t n);
int iec_osi_aarq_ok(const uint8_t *user, size_t n);
int iec_osi_aarq_ap_ok(const uint8_t *user, size_t n, const IecOsiAddr *a);
int iec_osi_cp_ok(const uint8_t *user, size_t n);
int iec_osi_cp_psel_ok(const uint8_t *user, size_t n, const IecOsiAddr *a);
/* 解析会话 SPDU。si 写出会话标识，user 指向用户数据。
   p 当前缓冲；n 长度或个数；si；user 传给回调的指针；user_len。 */
int iec_osi_parse_spdu(const uint8_t *p, size_t n, int *si, const uint8_t **user, size_t *user_len);
int iec_osi_ses_ssel_ok(const uint8_t *p, size_t n, const IecOsiAddr *a);
int iec_osi_ses_cn_ok(const uint8_t *p, size_t n);
int iec_osi_extract_mms(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len);
int iec_osi_extract_mms_data(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len);
int iec_osi_extract_mms_assoc(const uint8_t *user, size_t n, const uint8_t **mms, size_t *mms_len);
int iec_osi_associate_request(IecBuf *out);
int iec_osi_associate_response(IecBuf *out, const uint8_t *initiate, size_t initiate_len);
/* 把 MMS 装进会话数据传送。
   out 输出；mms MMS PDU；n 长度或个数。 */
int iec_osi_data(IecBuf *out, const uint8_t *mms, size_t n);
int iec_mms_initiate_request(IecBuf *b);
/* invoke 是请求序号；domain/item 是对象名。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名。 */
int iec_mms_read_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item);
int iec_mms_read_request_n(IecBuf *b, uint32_t invoke, const char *domain, const char *const *items, int nitem);
int iec_mms_read_request_alt(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int index,
                             const char *comp);
int iec_mms_write_request_alt(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int index, const char *comp,
                              const uint8_t *val, size_t n);
int iec_mms_write_data_n(IecBuf *b, uint32_t invoke, const char *domain, const char *const *items, int nitem,
                         const uint8_t *values, size_t len);
int iec_mms_write_bool_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int value);
int iec_mms_write_float_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, float value);
int iec_mms_write_float64_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, double value);
int iec_mms_write_octets_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                 const uint8_t *data, size_t n);
/* 写 PHYCOMADDR（GoCB/SvCB DstAddress）。 */
int iec_mms_write_phyaddr_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                  const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
int iec_mms_write_utc_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t utc[8]);
int iec_mms_write_uint_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, uint32_t value);
int iec_mms_write_uint64_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, uint64_t value);
int iec_mms_write_uint128_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t be[16]);
int iec_mms_read_uint128(const uint8_t *pdu, size_t n, uint8_t be[16]);
int iec_mms_write_int_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int32_t value);
int iec_mms_write_int64_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, int64_t value);
int iec_mms_write_int128_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const uint8_t be[16]);
int iec_mms_read_int128(const uint8_t *pdu, size_t n, uint8_t be[16]);
/* 控制结构按 ctlVal、ctlNum、Test 的顺序编码。
   b BER 缓冲；invoke invokeID；domain MMS 域名；item MMS 对象名；ctl_val 控制值；ctl_num 控制序号；test 非 0 测试；check 同期/联锁位。 */
int iec_mms_write_control_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                  int ctl_val, uint32_t ctl_num, int test, int check);
int iec_mms_write_control_tm_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                     int ctl_val, uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]);
int iec_mms_write_control_cmd(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const IecCtlCmd *cmd);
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
int iec_mms_last_appl(IecBuf *b, const char *domain, const char *item, const char *obj, int error, int or_cat,
                      const uint8_t *ident, int ident_n, uint8_t ctl_num, int add_cause);
/* 解开 LastApplError / CommandTermination。pdu 可为完整未确认 PDU。 */
int iec_parse_control_note(const uint8_t *pdu, size_t len, IecCtlNote *out);
int iec_mms_write_bitstr_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                 uint32_t bits, int bit_len);
int iec_mms_write_bitstr_bytes_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                       const uint8_t *bytes, int bit_len);
int iec_mms_write_vis_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const char *text);
int iec_mms_write_utf8_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item, const char *text);
/* obj_class：0 命名变量，2 数据集，8 日志，9 逻辑设备。
   b BER 缓冲；invoke invokeID；domain MMS 域名；obj_class GetNameList 对象类；after continueAfter。 */
int iec_mms_names_request(IecBuf *b, uint32_t invoke, const char *domain, int obj_class, const char *after);
int iec_mms_cancel_request(IecBuf *b, uint32_t invoke);
int iec_mms_cancel_response(IecBuf *b, uint32_t invoke);
int iec_mms_cancel_error(IecBuf *b, uint32_t invoke);
int iec_mms_confirmed_error(IecBuf *b, uint32_t invoke, uint32_t err_class, uint32_t code);
int iec_mms_pdu_info(const uint8_t *req, size_t n, uint8_t *tag, uint32_t *invoke);
void iec_trk_note(IecModel *model, const char *ref, int service, int error, int cause, const IecCtlCmd *cmd);
void iec_trk_ln(IecModel *model, IecNode *ln, const char *fc, const char *name, int service);
int iec_mms_dataset_read_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item);
int iec_mms_dataset_write_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                  const uint8_t *values, size_t n);
int iec_mms_list_attr_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item);
int iec_mms_define_list_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item,
                                const char *const *members, int nmem);
int iec_mms_delete_list_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item);
/* 按文件名找下标。找不到返回 -1。
   model 模型句柄；name 名字。 */
int iec_file_index(const IecModel *model, const char *name);
int iec_log_clear(IecModel *model, const char *name);
int iec_log_read(const IecModel *model, const char *name, char *buf, size_t cap);
int iec_log_vars(const IecModel *model, const char *name, uint8_t *dst, size_t cap, size_t *out_len);
int iec_log_after(const IecModel *model, const char *name, const uint8_t *entry, size_t n, char *buf, size_t cap);
int iec_log_by_time(const IecModel *model, const char *name, uint32_t start_ms, uint32_t stop_ms, char *buf, size_t cap);
int iec_log_names(const IecModel *model, char *buf, size_t cap);
int iec_file_count(const IecModel *model);
int iec_file_name(const IecModel *model, int index, char *name, size_t cap);
int iec_file_dir(const IecModel *model, char *buf, size_t cap);
int iec_file_attr(const IecModel *model, const char *name, uint32_t *size, uint32_t *mtime);
/* MMS 文件。frsm 是打开句柄；from/to 是改名。
   b BER 缓冲；invoke invokeID；name 名字。 */
int iec_mms_file_open_request(IecBuf *b, uint32_t invoke, const char *name);
int iec_mms_file_read_request(IecBuf *b, uint32_t invoke, int32_t frsm);
int iec_mms_file_close_request(IecBuf *b, uint32_t invoke, int32_t frsm);
int iec_mms_file_delete_request(IecBuf *b, uint32_t invoke, const char *name);
int iec_mms_file_rename_request(IecBuf *b, uint32_t invoke, const char *from, const char *to);
int iec_mms_file_dir_request(IecBuf *b, uint32_t invoke, const char *name, const char *after);
/* ObtainFile。source 源文件名，dest 服务端目标名。
   b BER 缓冲；invoke invokeID；source 源文件名；dest 目标文件名。 */
int iec_mms_file_obtain_request(IecBuf *b, uint32_t invoke, const char *source, const char *dest);
int iec_mms_identify_request(IecBuf *b, uint32_t invoke);
int iec_mms_status_request(IecBuf *b, uint32_t invoke);
int iec_mms_type_request(IecBuf *b, uint32_t invoke, const char *domain, const char *item);
/* journal 是日志名。
   b BER 缓冲；invoke invokeID；journal 日志名。 */
int iec_mms_journal_read_request(IecBuf *b, uint32_t invoke, const char *journal);
/* QueryLogAfter。entry/n 是起始 EntryID。
   b BER 缓冲；invoke invokeID；journal 日志名；entry EntryID；n 长度或个数。 */
int iec_mms_journal_read_after_request(IecBuf *b, uint32_t invoke, const char *journal, const uint8_t *entry,
                                       size_t n);
int iec_mms_journal_read_time_request(IecBuf *b, uint32_t invoke, const char *journal, uint32_t start_ms,
                                      uint32_t stop_ms, const uint8_t *entry, size_t n);
int iec_mms_journal_init_request(IecBuf *b, uint32_t invoke, const char *journal);
int iec_mms_journal_status_request(IecBuf *b, uint32_t invoke, const char *journal);
/* MMS Conclude。
   b BER 缓冲。 */
int iec_mms_conclude_request(IecBuf *b);
/* 会话层 Abort / Abort Accept，对应 ACSI Abort。
   out 输出。 */
int iec_osi_abort(IecBuf *out);
int iec_osi_abort_accept(IecBuf *out);
void iec_lcb_tick(IecModel *model, uint32_t now_ms);
/* MMS 关联断开：放开该客户端的 URCB、选择、USVCB 预留和编辑组。
   BRCB 停用，ResvTms 或组态独占仍有效时预留保留。
   model 模型句柄；client_id 断开的连接号。 */
void iec_model_assoc_lost(IecModel *model, uint32_t client_id);
int iec_lcb_count(const IecModel *model);
const char *iec_lcb_id(const IecModel *model, int index);
int iec_lcb_item(const IecModel *model, int index, char *item, size_t cap);
const char *iec_lcb_datset(const IecModel *model, int index);
int iec_lcb_enabled(const IecModel *model, int index);
int iec_lcb_enable(IecModel *model, int index, int enabled);
int iec_lcb_info(const IecModel *model, int index, IecLcbInfo *info);
int iec_lcb_set_trgops(IecModel *model, int index, uint32_t bits);
int iec_lcb_set_intgpd(IecModel *model, int index, uint32_t ms);
int iec_lcb_set_buftm(IecModel *model, int index, uint32_t ms);
int iec_lcb_set_datset(IecModel *model, int index, const char *datset);
int iec_lcb_set_logref(IecModel *model, int index, const char *logref);
int iec_lcb_set_optflds(IecModel *model, int index, uint32_t bits);
const char *iec_report_datset(const IecModel *model, int index);
uint32_t iec_report_conf_rev(const IecModel *model, int index);
int iec_report_enabled(const IecModel *model, int index);
int iec_report_info(const IecModel *model, int index, IecRcbInfo *info);
int iec_report_set_optflds(IecModel *model, int index, uint32_t bits);
int iec_report_set_trgops(IecModel *model, int index, uint32_t bits);
int iec_report_set_buftm(IecModel *model, int index, uint32_t ms);
int iec_report_set_intgpd(IecModel *model, int index, uint32_t ms);
int iec_report_set_rptid(IecModel *model, int index, const char *rptid);
int iec_report_set_datset(IecModel *model, int index, const char *datset);
int iec_report_reserve(IecModel *model, int index, int32_t resv_tms, uint32_t client_id);
int iec_report_reserved(const IecModel *model, int index, int32_t *resv_tms);
const char *iec_goose_datset(const IecModel *model, int index);
uint32_t iec_goose_conf_rev(const IecModel *model, int index);
int iec_goose_enabled(const IecModel *model, int index);
uint32_t iec_goose_st_num(const IecModel *model, int index);
uint32_t iec_goose_sq_num(const IecModel *model, int index);
int iec_goose_info(const IecModel *model, int index, IecGoCbInfo *info);
int iec_goose_set_min_ms(IecModel *model, int index, uint32_t ms);
int iec_goose_set_max_ms(IecModel *model, int index, uint32_t ms);
int iec_goose_set_id(IecModel *model, int index, const char *goid);
int iec_goose_set_datset(IecModel *model, int index, const char *datset);
const char *iec_sv_datset(const IecModel *model, int index);
uint32_t iec_sv_conf_rev(const IecModel *model, int index);
int iec_sv_enabled(const IecModel *model, int index);
int iec_sv_smp_cnt(const IecModel *model, int index);
int iec_sv_smp_rate(const IecModel *model, int index);
int iec_sv_smp_mod(const IecModel *model, int index);
int iec_sv_noasdu(const IecModel *model, int index);
int iec_sv_info(const IecModel *model, int index, IecSvCbInfo *info);
int iec_sv_set_smp_rate(IecModel *model, int index, uint32_t rate);
int iec_sv_set_id(IecModel *model, int index, const char *svid);
int iec_sv_set_smp_mod(IecModel *model, int index, uint32_t mod);
int iec_sv_set_smp_synch(IecModel *model, int index, uint32_t synch);
int iec_sv_set_datset(IecModel *model, int index, const char *datset);
int iec_sv_reserve(IecModel *model, int index, int on, uint32_t client_id);
int iec_sv_reserved(const IecModel *model, int index, int *on);
/* 采样值订阅超时。now_ms 单调毫秒。 */
void iec_sv_tick(IecModel *model, uint32_t now_ms);
/* 从读响应取出值。pdu/n 是 MMS 确认。
   pdu；n 长度或个数；value 写入值或读出地址。 */
int iec_mms_read_bool(const uint8_t *pdu, size_t n, int *value);
int iec_mms_read_float(const uint8_t *pdu, size_t n, float *value);
int iec_mms_read_double(const uint8_t *pdu, size_t n, double *value);
int iec_mms_read_uint(const uint8_t *pdu, size_t n, uint32_t *value);
int iec_mms_read_uint64(const uint8_t *pdu, size_t n, uint64_t *value);
int iec_mms_read_int(const uint8_t *pdu, size_t n, int32_t *value);
int iec_mms_read_int64(const uint8_t *pdu, size_t n, int64_t *value);
int iec_mms_read_bitstr(const uint8_t *pdu, size_t n, uint32_t *bits);
int iec_mms_read_bitstr_bytes(const uint8_t *pdu, size_t n, uint8_t *dst, size_t cap, int *bit_len);
int iec_mms_read_vis(const uint8_t *pdu, size_t n, char *dst, size_t cap);
int iec_mms_read_utf8(const uint8_t *pdu, size_t n, char *dst, size_t cap);
int iec_mms_read_octets(const uint8_t *pdu, size_t n, uint8_t *dst, size_t cap, size_t *out_len);
int iec_mms_read_utc(const uint8_t *pdu, size_t n, uint8_t utc[8]);
/* 写响应里出现访问错误则返回 -1。
   pdu；n 长度或个数。 */
int iec_mms_write_ok(const uint8_t *pdu, size_t n, int *nres);
int iec_mms_names_contain(const uint8_t *pdu, size_t n, const char *needle);

/* TPKT 包装。payload 是 COTP 或会话数据。Windows 上 iec_port_wsa 初始化套接字。
   dst 调用方缓冲；payload 帧内用户数据；n 长度或个数。 */
int iec_tpkt_wrap(IecBuf *dst, const uint8_t *payload, size_t n);
int iec_port_wsa(void);

/* 套接字。Windows 和 Linux 都放进同一个无符号宽度，无效值是全 1。 */
typedef uintptr_t IecSock;
#define IEC_SOCK_NONE ((IecSock)(uintptr_t) - 1)

void iec_sock_close(IecSock fd);
/* 收/发一整帧 TPKT。out 写出收到长度。
   fd；buf 多行名字缓冲；cap 缓冲容量；out 输出。 */
int iec_sock_recv_tpkt(IecSock fd, uint8_t *buf, size_t cap, size_t *out);
int iec_sock_send_tpkt(IecSock fd, const uint8_t *payload, size_t n);
int iec_sock_read(IecSock fd, uint8_t *buf, size_t n);
int iec_sock_write(IecSock fd, const uint8_t *buf, size_t n);

typedef struct IecTls IecTls;
IecTls *iec_tls_client(IecSock fd, const char *host, const char *ca_file);
IecTls *iec_tls_accept(IecSock fd, const char *cert_file, const char *key_file);
int iec_tls_read(IecTls *t, uint8_t *p, size_t n);
int iec_tls_write(IecTls *t, const uint8_t *p, size_t n);
int iec_tls_recv_tpkt(IecTls *t, uint8_t *buf, size_t cap, size_t *out);
int iec_tls_send_tpkt(IecTls *t, const uint8_t *payload, size_t n);
int iec_tpkt_io_send(IecSock fd, IecTls *tls, const uint8_t *payload, size_t n);
int iec_tpkt_io_recv(IecSock fd, IecTls *tls, uint8_t *buf, size_t cap, size_t *out);
void iec_tls_free(IecTls *t);
/* TCP_NODELAY，以及可选 keepalive。idle_s 为 0 只关 Nagle。
   fd；idle_s 空闲秒；interval_s 探测间隔秒；cnt 探测次数。 */
int iec_sock_tune(IecSock fd, int idle_s, int interval_s, int cnt);
int iec_sock_set_timeout(IecSock fd, int timeout_ms);
int iec_sock_connect_host(const char *host, uint16_t port, int timeout_ms, IecSock *out);
int iec_sock_listen_host(const char *bind_ip, uint16_t port, IecSock *out, uint16_t *bound_port);

#endif
