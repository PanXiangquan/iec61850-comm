#ifndef IEC_MODEL_CORE_H
#define IEC_MODEL_CORE_H
/* 整个模型。字段顺序与拆出前相同，布局和性能不变。 */

/* 整个模型。服务端和客户端共用这一份。 */
struct IecModel {
  /* 内存与 SCL 身份 */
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
  /* 逻辑设备、数据集和控制块表 */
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
  /* 回调 */
  IecCtlFn ctl_fn; /* 控制钩子，非 0 返回值表示拒绝 */
  void *ctl_user;  /* 控制钩子用户指针 */
  IecDataFn data_fn; /* 数据变化钩子 */
  void *data_user; /* 数据变化钩子用户指针 */
  /* 定值组 */
  int act_sg;  /* 激活定值组，从 1 起 */
  int edit_sg; /* 正在编辑的组。0 表示没有编辑组 */
  int num_sg;  /* 定值组个数 */
  uint8_t sg_time[8]; /* 最近一次切换激活组的 UTC，SGCB.LActTm */
  uint32_t sg_resv_until; /* SGCB ResvTms 到期的单调毫秒，0 未预留 */
  uint32_t sg_resv_owner; /* 预留的客户端编号 */
  uint32_t sg_edit_owner; /* 主站选编辑组的客户端编号。0 表示装置侧或无人 */
  uint32_t sg_resv_cfg;   /* SCL SettingControl resvTms，选择编辑组时按这个秒数预留 */
  /* 待发控制信息报告 */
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
  /* GOOSE / 采样值发帧钩子 */
  IecFrameFn goose_fn;    /* GOOSE 发帧钩子 */
  void *goose_user;       /* GOOSE 钩子用户指针 */
  IecFrameFn sv_fn;       /* 采样值发帧钩子 */
  void *sv_user;          /* 采样值钩子用户指针 */
  /* 日志、状态、文件 */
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
  /* 通信地址与 Services */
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
  int nap; /* ConnectedAP 地址条数。 */
  IecSvRate *sv_rates; /* SMVSettings 采样率表 */
  int n_sv_rate; /* 采样率表条数。 */
  uint32_t srv_timeout; /* Server timeout 秒，0 表示不按 SCL 断开 */
  int set_to_ro;        /* ValueHandling setToRO */
  char *assoc_ieds;     /* Server/Association 的客户端 IED，每行一个；空表示不限制 */
  /* SCL 能力上限与 Settings */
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
  uint8_t set_rpt_cb, set_rptid, set_rpt_ds, set_opt, set_buf, set_trg, set_intg; /* ReportSettings.cb。ReportSettings.rptID。ReportSettings.datSet。ReportSettings.optFields。ReportSettings.bufTime。ReportSettings.trgOps。ReportSettings.intgPd。 */
  uint8_t set_log_cb, set_log_ena, set_log_ds, set_log_trg, set_log_intg; /* LogSettings.cb。LogSettings.logEna。LogSettings.datSet。LogSettings.trgOps。LogSettings.intgPd。 */
  uint8_t set_go_cb, set_go_id, set_go_ds, set_go_label; /* GSESettings.cb。GSESettings.appID。GSESettings.datSet。GSESettings 其它固定项。 */
  uint8_t set_sv_cb, set_sv_id, set_sv_ds, set_sv_opt, set_sv_rate, set_sv_asdu; /* SMVSettings.cb。SMVSettings.svID。SMVSettings.datSet。SMVSettings.optFields。SMVSettings.smpRate。SMVSettings.nofASDU。 */
  int set_rpt_resv, set_rpt_owner; /* ReportSettings resvTms/owner，缺省 0 */
  /* 物理连接与定值组位置 */
  char phys_type[16];  /* PhysConn type，如 Connection */
  char phys_plug[32];  /* PhysConn Plug */
  char phys_cable[64]; /* PhysConn Cable */
  char phys_port[32];  /* PhysConn Port */
  int sg_seen;         /* 非 0：已经装过 SettingControl */
  int sg_ld_i;         /* SettingControl 所在逻辑设备下标；-1 表示没有 SGCB */
  /* 订阅、对端、ObtainFile、跟踪与锁 */
  IecExtRef *ext; /* SCL Inputs/ExtRef，GOOSE 订阅写入本地节点 */
  int nref;       /* ExtRef 条数 */
  uint8_t peer_oct[64]; /* 当前 MMS 请求对端地址，供 RCB Owner */
  uint8_t peer_n;       /* peer_oct 长度 */
  /* ObtainFile：源不在本进程时，服务端向客户端 FileOpen 拉取。 */
  int obtain_phase;        /* 0 空闲，2 等 FileOpen+，3 等 FileRead+，4 等 FileClose+ */
  uint32_t obtain_owner;   /* 正在拉文件的 MMS 连接号。0 表示空闲 */
  uint32_t obtain_invoke;  /* 原 ObtainFile 的 invokeID */
  uint32_t obtain_req_inv; /* 本端发出的 FileOpen/Read/Close invoke */
  char obtain_src[IEC_MMS_ITEM_MAX]; /* ObtainFile 源文件名。 */
  char obtain_dst[IEC_MMS_ITEM_MAX]; /* ObtainFile 目标文件名。 */
  int32_t obtain_frsm; /* ObtainFile 过程中的 FileOpen 句柄。 */
  uint8_t *obtain_buf; /* ObtainFile 拉下来的内容。 */
  size_t obtain_n; /* obtain_buf 已收字节。 */
  size_t obtain_cap; /* obtain_buf 容量。 */
  IecTrk trk; /* 最近一次服务跟踪，供 FC=SR 叶子和 iec_trk_last */
  IecEnumOrd *enums; /* SCL EnumType 序号表 */
  void *lock; /* 递归锁。reset 时保留，销毁时释放 */
};

#endif
