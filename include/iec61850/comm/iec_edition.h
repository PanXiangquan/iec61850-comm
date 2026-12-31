#ifndef IEC_EDITION_H
#define IEC_EDITION_H

/* IEC 61850 各部分独立修订。通讯库用短名标识一整套 ACSI/8-1/9-2/SCL 行为档，
   便于调用方按装置声明选用，同一套接口跨版本兼容（没有的属性当缺省/不存在）。

   短名     SCL 命名空间（IEC 61850-6）     主要通讯差异
   Ed1      IEC 61850-6:2003                URCB.Resv；无 Owner、无 ResvTms、无服务跟踪
   Ed2      IEC 61850-6:2007B（2009）       BRCB.ResvTms、Owner、GoCB.NdsCom、FC=SR、Beh/Mod、SV SmpMod
   Ed2.1    IEC 61850-6:2007B4（2018 AMD1） SGCB.ResvTms、GOOSE/SV INTEGER 定长、SV gmIdentity
   Ed2.2    IEC 61850-6 AMD2（2024）        SCL 命名空间 2007C5，元素可带 uuid；通讯行为与 Ed2.1 对齐
   0/compat 未指定                          可选属性能读就读，缺了不失败

   整套 ACSI/8-1/9-2 不能当向下兼容：Ed2.1 定长 INTEGER、Ed2 仿真位都会让旧对端解不开。
   MMS 可选属性大体是超集（新版多出来的，旧客户端当不存在）。因此：
   有 SCL 用装置声明的档；没有 SCL / 新建客户端默认 IEC_EDITION_LATEST（Ed2.2）。
   对 Ed1 装置必须 iec_*_set_edition_name("Ed1")，不要靠默认最新去发 GOOSE/SV。 */

enum {
  IEC_EDITION_UNKNOWN = 0, /* 兼容档：按已实现最高版本尝试可选字段 */
  IEC_EDITION_1 = 1,       /* 第 1 版。 */
  IEC_EDITION_2 = 2,       /* 第 2 版。 */
  IEC_EDITION_2_1 = 21,    /* 第 2.1 版。 */
  IEC_EDITION_2_2 = 22     /* Ed2.2，本库通讯最新档 */
};

/* 调用方可填的最新短名对应值。有 SCL 仍以 SCL 为准。 */
#define IEC_EDITION_LATEST IEC_EDITION_2_2  /* 本库通讯最新档，对应 Ed2.2。 */

/* 按版本才有的通讯能力。用 iec_edition_has(edition, IEC_FEAT_*) 查询。 */
enum {
  IEC_FEAT_RCB_RESV = 1,       /* 第 1 版 URCB.Resv。 */
  IEC_FEAT_RCB_RESVTMS = 2,    /* Ed2 BRCB.ResvTms，正数为动态预留秒 */
  IEC_FEAT_RCB_RESVTMS_EXCL = 3, /* Ed2 ResvTms=-1 组态独占 */
  IEC_FEAT_RCB_OWNER = 4,      /* 第 2 版 Owner。 */
  IEC_FEAT_SGCB_RESVTMS = 5,   /* 第 2.1 版 SGCB.ResvTms。 */
  IEC_FEAT_SERVICE_TRK = 6,    /* Ed2 FC=SR 服务跟踪 */
  IEC_FEAT_GOCB_NDSCOM = 7,    /* 第 2 版 GoCB.NdsCom。 */
  IEC_FEAT_GOCB_REF = 8,       /* 第 2 版 GoCBRef。 */
  IEC_FEAT_SIM = 9,            /* Ed2 GOOSE/SV 仿真位与 Sim */
  IEC_FEAT_SUBMON = 10,        /* Ed2 订阅监视：SCL 中 GoCBRef/SvCBRef 的 St/SimSt */
  IEC_FEAT_RPT_CONFREV = 11,   /* Ed2 报告 OptFlds.confRev */
  IEC_FEAT_RPT_SEGMENT = 12,   /* Ed2 报告分段 */
  IEC_FEAT_TEST_MODE = 13,     /* Ed2 LD Beh/Mod：试验/闭锁挡住控制 */
  IEC_FEAT_GOOSE_FIXED = 14,   /* Ed2.1 GOOSE INTEGER 定长 4 字节（8-1 AMD1） */
  IEC_FEAT_SV_FIXED = 15,      /* Ed2.1 SV INTEGER 定长（smpCnt 2、confRev 4、smpSynch 1） */
  IEC_FEAT_SV_SMPMOD = 16,     /* 第 2 版采样模式 SmpMod。 */
  IEC_FEAT_SV_GMID = 17,       /* 第 2.1 版 gmIdentity。 */
  IEC_FEAT_SVCB_REF = 18       /* 第 2 版 SvCBRef。 */
};

/* LLN0.Beh.stVal（7-4）。未装模型或缺省当 on。 */
enum {
  IEC_BEH_ON = 1,            /* 运行 */
  IEC_BEH_BLOCKED = 2,       /* 闭锁 */
  IEC_BEH_TEST = 3,          /* 试验 */
  IEC_BEH_TEST_BLOCKED = 4,  /* 试验+闭锁 */
  IEC_BEH_OFF = 5            /* 退出 */
};

/* LLN0.Health.stVal（7-4 ENS）。缺省 Ok。Alarm 时拒绝遥控。 */
enum {
  IEC_HEALTH_OK = 1,       /* 正常 */
  IEC_HEALTH_WARNING = 2,  /* 告警 */
  IEC_HEALTH_ALARM = 3     /* 严重，挡住控制 */
};

#ifndef IEC_API
#define IEC_API  /* 导出或导入符号。静态链接时为空。 */
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* 短名：Ed1、Ed2、Ed2.1、Ed2.2；未知返回空串。不要释放。 */
IEC_API const char *iec_edition_name(int edition);
/* SCL 命名空间标签，如 IEC 61850-6:2007B4、Ed2.2 为 IEC 61850-6:2007C5。未知返回空串。不要释放。 */
IEC_API const char *iec_edition_ns(int edition);
/* 由短名、数字或 2007B4 这类标签解析。不认识返回 -1。
   接受 Ed1 / 1 / 2003 / Ed2.1 / 2.1 / 2007B4 / compat（compat 为 0）。 */
IEC_API int iec_edition_from_name(const char *name);
/* 由 SCL 根元素 version/revision/release 推断（Header 文档版本不要传这里）。
   version/revision/release 均可空。无法判断返回 0。 */
IEC_API int iec_edition_from_scl(const char *version, const char *revision, const char *release);
/* edition 为 0（兼容）或大于等于 need 时返回非 0。need 用 IEC_EDITION_2 / 2_1 等。 */
IEC_API int iec_edition_allows(int edition, int need);
/* 该版本是否具备 feat（IEC_FEAT_*）。compat(0) 视为具备已实现的全部能力。 */
IEC_API int iec_edition_has(int edition, int feat);
/* 功能短名，如 ResvTms。未知返回空串。 */
IEC_API const char *iec_edition_feat_name(int feat);
/* 该版本已实现能力清单，逗号分隔。静态串，不要释放。 */
IEC_API const char *iec_edition_features(int edition);
/* 本库当前最新通讯档，等于 IEC_EDITION_LATEST（Ed2.2）。 */
IEC_API int iec_edition_latest(void);
/* 支持的通讯大版本个数：Ed1、Ed2、Ed2.1、Ed2.2（不含 compat）。 */
IEC_API int iec_edition_count(void);
/* 第 index 个大版本的数值。0=Ed1，1=Ed2，2=Ed2.1，3=Ed2.2。越界返回 -1。 */
IEC_API int iec_edition_at(int index);
/* 短名清单，逗号分隔：Ed1,Ed2,Ed2.1,Ed2.2。静态串，不要释放。 */
IEC_API const char *iec_edition_names(void);
/* 整套 8-1/9-2 是否向下兼容。61850 各大版不是，固定返回 0。
   因此不能靠“填最新就能连旧装置”；空模型/新客户端仍默认最新档，对 Ed1 必须显式设短名。 */
IEC_API int iec_edition_backward_ok(void);
/* newer 的 MMS 可选属性是否覆盖 older（Ed2.1 与 Ed2.2 视为同一档）。 */
IEC_API int iec_edition_mms_superset(int newer, int older);
/* GOOSE/SV 编码是否同一档：仅自身相等，或 Ed2.1↔Ed2.2。compat 视为可试。 */
IEC_API int iec_edition_wire_compat(int a, int b);

#ifdef __cplusplus
}
#endif

#endif
