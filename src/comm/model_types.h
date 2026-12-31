/* model.h：内部类型、OSI/BER 原型。 */

/* 库内部结构。调用方只看见 iec61850.h 里的不透明句柄。
   内存按块从 arena 分配，模型销毁时整块释放。节点、报告、GOOSE 都挂在 IecModel 上。 */

#include "iec61850/iec61850.h"
#include "comm/diag.h"
#include "mms/common/mms_def.h"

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
  char ied[65]; /* IED 名。 */
  char ip[48]; /* IPv4 点分或 IPv6 全文 */
} IecApAddr;

/* SMVSettings 列出的一种采样率。mod：0 SmpRate，1 SamplesPerSec，2 SecPerSamples。 */
typedef struct IecSvRate {
  uint32_t v; /* 数值。 */
  uint8_t mod; /* 写法或模式。 */
} IecSvRate;

#include "comm/model_node.h"

/* SCL EnumType 里的一条序号。DAI 的 Val 可以写名字。 */
typedef struct IecEnumOrd {
  char *id;   /* EnumType id：标识。 */
  char *name; /* EnumVal 文本 */
  int32_t ord; /* 序号 */
  struct IecEnumOrd *next; /* 下一条或下一个兄弟。 */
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
  int buf_cap;         /* BRCB 缓冲槽 1024；URCB 为 1。不能为 0 */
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
  uint32_t rx_sq;     /* 最近一次订阅到的 sqNum */
  uint32_t rx_conf_rev; /* 最近一次订阅到的 confRev */
  int rx_seen;        /* 非 0：已经收到过匹配帧 */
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
  uint16_t smp_rate;  /* SCL smpRate / MMS SmpRate：采样率 SmpRate，本库与 SCL smpRate 同一字段。 */
  uint16_t smp_mod;   /* SCL smpMod / MMS SmpMod：0 每周波，1 每秒，2 秒/采样 */
  uint8_t smp_synch;  /* 0 未同步 */
  uint8_t refr_tm[8]; /* 最近一次发布写入的 refrTm */
  int has_gm;         /* 非 0 时 ASDU 带 gmIdentity */
  uint8_t gm_id[8];   /* gmIdentity：可选 gmIdentity。 */
  uint8_t src[6];     /* 源 MAC */
  uint32_t rx_ms;     /* 最近一次订阅匹配的单调毫秒 */
  int rx_live;        /* 非 0：订阅仍有效（缺省 1 秒） */
  uint32_t rx_conf_rev; /* 最近一次订阅到的 confRev */
  int rx_seen;        /* 非 0：已经收到过匹配帧 */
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
  uint16_t rx_smp; /* 最近一次订阅到的 smpCnt */
  int rx_lost; /* 非 0：相邻帧 smpCnt 不连续 */
  uint32_t sv_next_ms; /* 保留，发布仍由调用方按采样节拍触发 */
} IecSvCb;

#include "comm/model_ctl.h"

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
  uint8_t tsel[16]; /* COTP TSEL 字节。 */
  uint8_t tsel_n; /* TSEL 有效长度。 */
  uint8_t ssel[16]; /* 会话 SSEL 字节。 */
  uint8_t ssel_n; /* SSEL 有效长度。 */
  uint8_t psel[16]; /* 表示层 PSEL 字节。 */
  uint8_t psel_n; /* PSEL 有效长度。 */
  uint8_t ap_title[32]; /* BER OBJECT IDENTIFIER 内容 */
  uint8_t ap_title_n; /* AP-Title 有效长度。 */
  int ae_qual; /* 小于 0 表示不出现 AE-qualifier */
  char password[IEC_PW_MAX]; /* ACSE GraphicString，空表示不认证 */
} IecOsiAddr;

/* SCL Inputs/ExtRef，把对端 GOOSE/SV 成员写到本地节点。 */
typedef struct IecExtRef {
  IecNode *dst;  /* intAddr 解析出的本地叶子 */
  char ied[65];      /* iedName，SCL tName 最长 64，含结尾 0 */
  char ld[65];       /* ldInst / srcLDInst，SCL tName 最长 64 */
  char ln[128];      /* prefix+lnClass+inst：逻辑节点。 */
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
#define IEC_DYN_DS_MAX 256  /* 动态数据集个数上限。 */
#define IEC_DYN_DS_ATTR 256

/* 一个已打开的文件句柄。 */
typedef struct IecFrsm {
  int id;          /* FileOpen 返回的 frsm，0 空闲 */
  int idx;         /* files 下标 */
  size_t off;      /* 下次读偏移 */
  uint32_t owner;  /* 打开该句柄的 MMS 连接号 */
} IecFrsm;

/* 把 Unix 秒编成 MMS GeneralizedTime。 */
void iec_time_gentime(uint32_t sec, char *dst, size_t cap);
/* 缺省 TSEL/SSEL 为 00 01；PSEL 为 00 00 00 01，与演示 ICD 和多数 8-1 CID 一致。 */
void iec_osi_addr_default(IecOsiAddr *a);
/* 十六进制文本转字节。 */
int iec_osi_parse_hex(const char *s, uint8_t *out, int cap);
/* 点分或逗号分 OID 编成 BER 内容（不含 tag/len）。 */
int iec_osi_parse_oid(const char *s, uint8_t *out, int cap);
/* 空指针该项不改。ae_qual 始终写入。 */
int iec_osi_addr_set(IecOsiAddr *a, const char *tsel, const char *ssel, const char *psel, const char *ap_title,
                     int ae_qual);
/* SCL P@type：OSI-TSEL 等。 */
int iec_osi_addr_set_p(IecOsiAddr *a, const char *type, const char *text);
/* SCL bType → IEC_KIND_*。 */
int iec_kind_from_btype(const char *btype);
/* 由 SCL bType 得到位宽；不是位串或整数时返回 0。 */
int iec_kind_bit_len(const char *btype);
/* SCL INT8/INT16U 等 → 8/16/24/32/64。Enum 为 8。不是整数时 0。 */
int iec_kind_int_bits(const char *btype);
/* 有符号整数是否落在给定位宽内。 */
int iec_int_fits(int64_t v, int bits);
/* 无符号整数是否落在给定位宽内。 */
int iec_uint_fits(uint64_t v, int bits);
/* SCL bType Octet64 → 64。 */
int iec_kind_octet_len(const char *btype);
/* SCL OctetN 上限。 */
int iec_oct_cap(const IecNode *node);
/* MAC、EntryID、Octet6 为 1，其余八位组为 0。 */
int iec_oct_fixed(const IecNode *node);
/* VisString64 → 64，Currency → 3，ObjRef → 129，Unicode255 → 255。 */
int iec_kind_vis_max(const char *btype);
/* 节点可见字符串容量。 */
int iec_vis_cap(const IecNode *node);
/* 按文件名查找副本下标。 */
int iec_blob_index(const IecBlob *files, int n, const char *name);
/* 保存一份命名副本。 */
int iec_blob_add(IecBlob **files, int *n, char *name, const void *data, size_t len);
/* 按逻辑节点和控制块名找 GOOSE。 */
IecGse *iec_gse_find(IecModel *model, const char *ln, const char *name);
/* 按逻辑节点和控制块名找采样值。 */
IecSvCb *iec_sv_find(IecModel *model, const char *ln, const char *name);
/* 取出文件名。 */
int iec_mms_take_filename(const uint8_t *p, size_t n, char *dst, size_t cap);
/* 计算 FileRead 下一块长度，并写出是否还有后续。 */
size_t iec_file_next_chunk(size_t len, size_t off, int *more);
size_t iec_file_next_chunk_n(size_t len, size_t off, size_t chunk, int *more);
size_t iec_file_chunk_of(const IecModel *model);
int iec_file_chunk_set(IecModel *model, size_t n);
void iec_file_chunk_drop(IecModel *model);
/* 编码 FileOpen 正响应。 */
void iec_mms_file_open_resp(IecBuf *resp, uint32_t invoke, int32_t frsm, size_t file_len);
/* 编码 FileRead 正响应。 */
void iec_mms_file_read_resp(IecBuf *resp, uint32_t invoke, const uint8_t *data, size_t take, int more);
/* 编码服务号大于 30 的确认正响应。 */
int iec_mms_confirmed_high_ok(IecBuf *resp, uint32_t invoke, uint32_t num);
/* 编码 COTP 连接请求 CR。 */
int iec_osi_cr_build(IecBuf *out, uint16_t dst_ref, uint16_t src_ref, const IecOsiAddr *a);
/* 编码 COTP 连接确认 CC。 */
int iec_osi_cc_build(IecBuf *out, uint16_t dst_ref, uint16_t src_ref, const IecOsiAddr *a);
/* 套上 COTP DT（LI=2，0xF0，EOT）。关联之后发出会话 PDU 时调用。 */
int iec_cotp_dt_wrap(IecBuf *out, const uint8_t *ses, size_t n);
/* 解开一条 COTP DT。eot 非 0 表示本 TSDU 结束。不是 DT 或长度不对返回 -1。 */
int iec_cotp_dt_split(const uint8_t *p, size_t n, const uint8_t **user, size_t *user_n, int *eot);
/* 在已有会话缓冲前插入 COTP DT。失败保持原缓冲。 */
int iec_cotp_dt_prefix(IecBuf *ses);
/* 按指定 OSI 地址编码关联请求。 */
int iec_osi_associate_request_addr(IecBuf *out, const IecOsiAddr *a);
/* 按指定 OSI 地址编码关联响应。 */
int iec_osi_associate_response_addr(IecBuf *out, const uint8_t *initiate, size_t initiate_len, const IecOsiAddr *a);
/* 从 AARQ 取出 GraphicString 口令。 */
int iec_osi_aarq_password(const uint8_t *user, size_t n, char *dst, size_t cap);
/* 把一段 MMS Data 写进节点，不走控制。 */
int iec_data_apply(IecModel *model, IecNode *node, const uint8_t *p, size_t n);

#include "comm/model_core.h"

/* 模型递归锁。回调里再进模型接口也不会自锁。空指针无效果。 */
void iec_model_lock(IecModel *model);
/* 离开模型递归锁。 */
void iec_model_unlock(IecModel *model);
/* 递归锁。 */
void *iec_lock_new(void);
/* 释放递归锁。 */
void iec_lock_free(void *lk);
/* 进入递归锁。 */
void iec_lock_enter(void *lk);
/* 离开递归锁。 */
void iec_lock_leave(void *lk);
/* 旁表锁只创建一次，然后进入。slot 指向静态指针。 */
void iec_lock_slot(void **slot);

/* arena：n 是字节数；s 复制进模型内存。
   model 模型句柄；n 长度或个数。 */
void *iec_arena_alloc(IecModel *model, size_t n);
/* 把字符串复制进 arena，随模型一起释放。 */
char *iec_arena_str(IecModel *model, const char *s);

/* BER 缓冲。tag 是标签；v/p/s 是内容；bit_len 是位数。open/close 成对包一层。
   b 缓冲；n 要预留或写入的字节数；at 是 open 的返回值；tag 标签；v/p 内容。 */
int iec_buf_reserve(IecBuf *b, size_t n);
/* 释放缓冲区本身，不释放 IecBuf 结构。 */
void iec_buf_free(IecBuf *b);
/* 写下标签和两字节长度占位，返回长度字段的位置，供 close 回填。 */
size_t iec_buf_open(IecBuf *b, uint8_t tag);
/* 按实际内容回填长度。 */
void iec_buf_close(IecBuf *b, size_t at);
/* 追加一个字节。 */
int iec_buf_u8(IecBuf *b, uint8_t v);
/* 追加一段原始字节。 */
int iec_buf_bytes(IecBuf *b, const void *p, size_t n);
/* 写一个定长 TLV。 */
int iec_buf_tlv(IecBuf *b, uint8_t tag, const void *p, size_t n);
/* 无符号整数按大端压缩编码，去掉前导 0。 */
int iec_buf_uint(IecBuf *b, uint8_t tag, uint32_t v);
/* 无符号 64 位整数，去掉前导 0；最高位为 1 时垫 0x00。 */
int iec_buf_uint64(IecBuf *b, uint8_t tag, uint64_t v);
/* 无符号 128 位整数。 */
int iec_buf_uint128(IecBuf *b, uint8_t tag, const uint8_t be[16]);
/* 无符号 INTEGER 固定 width 字节（高位补 0；最高位为 1 时再垫 0x00）。 */
int iec_buf_uint_fixed(IecBuf *b, uint8_t tag, uint32_t v, int width);
/* 有符号整数按大端编码，保留符号位。 */
int iec_buf_int(IecBuf *b, uint8_t tag, int32_t v);
/* 有符号 64 位整数，BER 最短大端，保留符号位。 */
int iec_buf_int64(IecBuf *b, uint8_t tag, int64_t v);
/* 有符号 128 位整数，BER 最短大端，保留符号位。 */
int iec_buf_int128(IecBuf *b, uint8_t tag, const uint8_t be[16]);
/* 布尔值编成一个字节。 */
int iec_buf_bool(IecBuf *b, uint8_t tag, int v);
/* 可见字符串，不含结尾 0。 */
int iec_buf_vis(IecBuf *b, uint8_t tag, const char *s);
/* MMS 浮点：先写指数宽度 8，再写 IEEE754 大端。 */
int iec_buf_float(IecBuf *b, uint8_t tag, float v);
/* MMS FLOAT64：指数宽度 11，再 8 字节 IEEE754 大端。 */
int iec_buf_float64(IecBuf *b, uint8_t tag, double v);
/* 位串。 */
int iec_buf_bitstr(IecBuf *b, uint8_t tag, uint32_t bits, int bit_len);
/* 任意长度位串。bytes 按 BER 排法：第一位在第一字节最高位。bit_len 位数。 */
int iec_buf_bitstr_bytes(IecBuf *b, uint8_t tag, const uint8_t *bytes, int bit_len);
/* 写入 8 字节 UTC。 */
int iec_buf_utc(IecBuf *b, uint8_t tag, const uint8_t utc[8]);
/* PHYCOMADDR：mac 6 字节，prio 优先级，vlan、appid 网络号。
   b BER 缓冲；mac 目的 MAC；prio VLAN 优先级；vlan VLAN；appid APPID。 */
int iec_buf_phyaddr(IecBuf *b, const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
/* 从 MMS Data 里解开 PHYCOMADDR。 */
int iec_rd_phyaddr(const uint8_t *p, size_t n, uint8_t mac[6], uint8_t *prio, uint16_t *vlan, uint16_t *appid);
/* PRIORITY 0–7，VLAN-ID 0–4095。mac 不可空。 */
int iec_phyaddr_valid(const uint8_t mac[6], uint8_t prio, uint16_t vlan, uint16_t appid);
/* 别的 GOOSE 或采样值控制块是否已经用了这个 APPID。 */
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
/* 把大端字节还原成无符号整数。 */
int iec_rd_uint(const uint8_t *p, size_t n, uint32_t *out);
/* 把大端字节还原成无符号 64 位整数。 */
int iec_rd_uint64(const uint8_t *p, size_t n, uint64_t *out);
/* 把大端字节还原成 16 字节 INT128U。 */
int iec_rd_uint128(const uint8_t *p, size_t n, uint8_t be[16]);
/* 把 UINT64 扩成 16 字节大端 INT128U。 */
void iec_u128_from_u64(uint8_t be[16], uint64_t v);
/* 16 字节大端 INT128U 收成 UINT64，超出则失败。 */
int iec_u128_to_u64(const uint8_t be[16], uint64_t *out);
/* 把大端字节还原成有符号整数。 */
int iec_rd_int(const uint8_t *p, size_t n, int32_t *out);
/* 把大端字节还原成有符号 64 位整数。 */
int iec_rd_int64(const uint8_t *p, size_t n, int64_t *out);
/* 把大端字节还原成 16 字节 INT128。 */
int iec_rd_int128(const uint8_t *p, size_t n, uint8_t be[16]);
/* 把 INT64 扩成 16 字节大端补码。 */
void iec_i128_from_i64(uint8_t be[16], int64_t v);
/* 16 字节大端补码收成 INT64，超出则失败。 */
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
/* 换行分隔的名单有几行。 */
int iec_lines_count(const char *s);
/* 取第 i 行，从 0 起。 */
int iec_lines_at(const char *s, int i, char *buf, size_t cap);
/* 按 $ 切开，最多 max 段。会改写 s。 */
int iec_split_dollar(char *s, char **p, int max);
/* 统计字符串里 $ 的个数。 */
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
#define IEC_BITSTR_MAX 8192  /* 通用位串最长位数。 */
int iec_bit_nbytes(int bit_len);
/* 把低 32 位展开成位串字节。 */
void iec_bits_from_u32(uint8_t *dst, uint32_t bits, int bit_len);
/* 位串字节收成低 32 位。 */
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
/* 在父节点下增加子节点。 */
IecNode *iec_node_add(IecModel *model, IecNode *parent, const char *name, const char *fc, int kind);
/* 按 NumOfSG 给设定节点分配各组缓冲。SCL 解析完 SettingControl 后对整棵树再扩一次。
   node 定值叶子。成功 0。 */
int iec_sg_ensure(IecNode *node);
/* SCL *Settings：seen 为 0 时按使能锁定；Fix 拒绝；Conf 使能时拒绝；Dyn 允许在线改。 */
int iec_cbset_locked(int seen, uint8_t how, int enabled);
/* Ed2.1 预留 SGCB，seconds 为秒数，<=0 释放。 */
int iec_sg_reserve(IecModel *model, int32_t seconds, uint32_t client_id);
/* 装 SCL 后按模型 NumOfSG 扩全部定值节点。 */
void iec_sg_fit_model(IecModel *model);
/* 激活组或编辑组的 0 基下标，夹在已分配组数内。 */
int iec_sg_index(const IecNode *node, int edit);
/* 增加一个逻辑设备。 */
IecLd *iec_ld_add(IecModel *model, const char *domain, const char *inst);
/* 预先留下 n 个逻辑设备槽。装 SCL 时先数 LDevice 再分配，后面不再 realloc。 */
int iec_ld_reserve(IecModel *model, int n);
/* 把模型恢复成刚创建时的空状态。控制/数据/GOOSE/SV 钩子保留。 */
void iec_model_reset(IecModel *model);
/* 按 MMS 域名或 LDevice inst 查找。找不到返回 NULL。
   model 模型句柄；domain MMS 域名。 */
IecLd *iec_ld_by_name(IecModel *model, const char *domain);
/* 按域名或 inst 取 LD。 */
const IecLd *iec_ld_of_domain(const IecModel *model, const char *domain);
/* 该逻辑设备是否应露出 LLN0$SP$SGCB。装了 SCL 时只在 SettingControl 所在 LD 上为真。 */
int iec_ld_has_sgcb(const IecModel *model, const IecLd *ld);
/* 指定逻辑设备下的逻辑节点个数。 */
int iec_model_ln_count(const IecModel *model, const char *domain);
/* 第 index 个逻辑节点，从 0 起。 */
IecNode *iec_model_ln_at(IecModel *model, const char *domain, int index);
/* 指定逻辑设备下的数据集个数。 */
int iec_model_dataset_count(const IecModel *model, const char *domain);
/* 第 index 个数据集 MMS 名 LN$name。 */
int iec_model_dataset_item(const IecModel *model, const char *domain, int index, char *item, size_t cap);
/* 数据集成员个数。 */
int iec_model_dataset_member_count(const IecModel *model, const char *domain, const char *item);
/* 第 index 个数据集成员节点。 */
IecNode *iec_model_dataset_member_at(IecModel *model, const char *domain, const char *item, int index);
/* 非 0 表示 CreateDataSet 建的可删数据集。 */
int iec_model_dataset_dynamic(const IecModel *model, const char *domain, const char *item);
/* 装置侧 CreateDataSet。 */
int iec_model_dataset_create(IecModel *model, const char *domain, const char *item, const char *const *members,
                             int nmem);
/* 装置侧 DeleteDataSet。 */
int iec_model_dataset_delete(IecModel *model, const char *domain, const char *item);
/* 装置侧改预配置数据集的成员。 */
int iec_model_dataset_modify(IecModel *model, const char *domain, const char *item, const char *const *members,
                             int nmem);
/* 装置侧 GetDataSetValues。 */
int iec_model_dataset_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap,
                           size_t *out_len);
/* 装置侧 SetDataSetValues；Data 条数必须等于成员数。 */
int iec_model_dataset_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
/* 装置侧 GetNameList。 */
int iec_model_names(const IecModel *model, const char *domain, int name_class, char *buf, size_t cap);
/* 装置侧 GetServerDirectory。 */
int iec_model_server_dir(const IecModel *model, char *buf, size_t cap);
/* 装置侧 GetLogicalDeviceDirectory。 */
int iec_model_ln_dir(const IecModel *model, const char *domain, char *buf, size_t cap);
/* 装置侧 GetLogicalNodeDirectory。 */
int iec_model_ln_objects(const IecModel *model, const char *domain, const char *ln, int acsi, char *buf, size_t cap);
/* 装置侧 GetDataSetDirectory。 */
int iec_model_dataset_dir(const IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
/* 装置侧 GetDataDirectory。 */
int iec_model_data_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap);
/* 装置侧 GetDataDefinition 种类短名。 */
int iec_model_data_def(IecModel *model, const char *domain, const char *item, char *kind, size_t cap);
/* 装置侧 GetDataDefinition 文本。 */
int iec_model_data_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap);
/* 装置侧 GetDataValues。 */
int iec_model_data_read(IecModel *model, const char *domain, const char *item, uint8_t *dst, size_t cap, size_t *out_len);
/* 装置侧 SetDataValues。 */
int iec_model_data_write(IecModel *model, const char *domain, const char *item, const uint8_t *values, size_t len);
/* 装置侧 GetAllDataValues。 */
int iec_model_read_all(IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap, size_t *out_len);
/* 列出该 LN 下各类控制块 MMS 名。 */
int iec_model_all_cb(const IecModel *model, const char *domain, const char *ln, char *buf, size_t cap);
/* 装置侧 GetAllCBValues。 */
int iec_model_all_cb_values(const IecModel *model, const char *domain, const char *ln, uint8_t *dst, size_t cap,
                            size_t *out_len);
/* 装置侧 Identify。 */
int iec_model_identify(const IecModel *model, char *vendor, size_t vcap, char *mdl, size_t mcap, char *rev, size_t rcap);
/* 装置侧 GetServerStatus。 */
int iec_model_status(const IecModel *model, uint32_t *logical, uint32_t *physical);
/* 装置侧改 GetServerStatus；logical 为 1 时 MMS 写拒绝。 */
int iec_model_set_status(IecModel *model, uint32_t logical, uint32_t physical);
/* 向指定进程内日志追加一条文本。 */
int iec_log_write(IecModel *model, const char *name, const char *text);
/* 控制块 DatSet 第 index 个成员 MMS 名。 */
int iec_model_ds_ref(const IecModel *model, const char *domain, const char *cb, int index, char *buf, size_t cap);
/* 成员在控制块 DatSet 里的序号。 */
int iec_model_ds_element(const IecModel *model, const char *domain, const char *cb, const char *member, int *index);
/* 装置侧 GetGoReference。 */
int iec_goose_ref(const IecModel *model, const char *domain, const char *gocb, int index, char *buf, size_t cap);
/* 装置侧 GetGOOSEElementNumber。 */
int iec_goose_element(const IecModel *model, const char *domain, const char *gocb, const char *member, int *index);
/* 装置侧 GetMSVReference / GetUSVReference。 */
int iec_sv_ref(const IecModel *model, const char *domain, const char *svcb, int index, char *buf, size_t cap);
/* 装置侧 GetMSVElementNumber / GetUSVElementNumber。 */
int iec_sv_element(const IecModel *model, const char *domain, const char *svcb, const char *member, int *index);
/* 装置侧 Journal 状态。 */
int iec_log_status(const IecModel *model, const char *name, uint32_t *entries);
/* 没有这份日志就建一个空 Journal，条数为 0。 */
int iec_log_ensure(IecModel *model, const char *name);
/* 在指定逻辑设备上建日志。同一 LD 同名日志共用一份 Journal。 */
int iec_log_ensure_ld(IecModel *model, IecLd *ld, IecNode *ln, const char *name);
/* 按日志名查找。重名时须写成 域名/日志名。找不到或重名未写域名返回 NULL。 */
IecLog *iec_log_find(IecModel *model, const char *name);
/* 按域名和日志名查找日志，可指定是否创建。 */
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
/* 合上高位标签。 */
void iec_mms_close_high(IecBuf *b, size_t at);
/* 文件名，可见字符串标签 0x19。 */
void iec_mms_put_filename(IecBuf *b, const char *name);
/* 编码 MMS Initiate 响应。 */
int iec_mms_initiate_response(IecBuf *b, const uint8_t *req, size_t n);
/* 从 Initiate 请求或响应取出协商参数。 */
int iec_mms_initiate_params(const uint8_t *p, size_t n, uint32_t *pdu, uint32_t *calling, uint32_t *called);
/* 按名字找逻辑节点或直接子节点。
   ld 逻辑设备；name 名字。 */
IecNode *iec_ld_find_ln(IecLd *ld, const char *name);
/* 按短名找直接子节点。 */
IecNode *iec_node_child_named(IecNode *parent, const char *name);
/* reason 是 IEC_TRG_*。报告和日志按 DA 的 dchg/qchg/dupd 过滤；GOOSE 仍按数据集成员通知。
   model 模型句柄；node 数据节点；reason 触发原因。 */
void iec_node_note_change(IecModel *model, IecNode *node, int reason);
