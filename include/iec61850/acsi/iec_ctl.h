#ifndef IEC_CTL_H
#define IEC_CTL_H

#include <stdint.h>

/* IEC 61850-7-2 控制模型：ctlModel、AddCause、orCat、Check、服务种类。 */

enum {
  IEC_CTL_STATUS_ONLY = 0,   /* 只读状态，不能控制。 */
  IEC_CTL_DIRECT_NORMAL = 1, /* 直接控制，普通安全。 */
  IEC_CTL_SBO_NORMAL = 2,    /* 先选择再执行，普通安全。 */
  IEC_CTL_DIRECT_ENHANCED = 3, /* 直接控制，增强安全。 */
  IEC_CTL_SBO_ENHANCED = 4     /* 先选择再执行，增强安全。 */
};

enum {
  IEC_CAUSE_NONE = 0,                     /* 无附加原因 */
  IEC_CAUSE_NOT_SUPPORTED = 1,            /* 不支持 */
  IEC_CAUSE_BLOCKED_BY_SWITCHING = 2,     /* 被切换设备挡住 */
  IEC_CAUSE_SELECT_FAILED = 3,            /* 选择失败 */
  IEC_CAUSE_INVALID_POSITION = 4,         /* 位置非法 */
  IEC_CAUSE_POSITION_REACHED = 5,         /* 已在目标位置 */
  IEC_CAUSE_PARAMETER_CHANGE = 6,         /* 参数在变 */
  IEC_CAUSE_STEP_LIMIT = 7,               /* 越步数限 */
  IEC_CAUSE_BLOCKED_BY_MODE = 8,          /* 被运行模式挡住 */
  IEC_CAUSE_BLOCKED_BY_PROCESS = 9,       /* 被过程挡住 */
  IEC_CAUSE_BLOCKED_BY_INTERLOCKING = 10, /* 联锁挡住 */
  IEC_CAUSE_BLOCKED_BY_SYNCHROCHECK = 11, /* 同期挡住 */
  IEC_CAUSE_COMMAND_IN_EXECUTION = 12,    /* 命令正在执行 */
  IEC_CAUSE_BLOCKED_BY_HEALTH = 13,       /* 被健康状态挡住 */
  IEC_CAUSE_1_OF_N = 14,                  /* 1-of-n：同时只允许控制其中一个对象 */
  IEC_CAUSE_ABORTION_BY_CANCEL = 15,      /* 被取消中止 */
  IEC_CAUSE_TIME_LIMIT_OVER = 16,         /* 超时 */
  IEC_CAUSE_ABORTION_BY_TRIP = 17,        /* 被跳闸中止 */
  IEC_CAUSE_OBJECT_NOT_SELECTED = 18,     /* 对象未选择 */
  IEC_CAUSE_OBJECT_ALREADY_SELECTED = 19, /* 已被选择 */
  IEC_CAUSE_NO_ACCESS_AUTHORITY = 20,     /* 无权限 */
  IEC_CAUSE_ENDED_WITH_OVERSHOOT = 21,    /* 超调结束 */
  IEC_CAUSE_ABORTION_BY_DEVIATION = 22,   /* 偏差中止 */
  IEC_CAUSE_ABORTION_BY_COMM_LOSS = 23,   /* 通信中断中止 */
  IEC_CAUSE_BLOCKED_BY_COMMAND = 24,      /* 被其它命令挡住 */
  IEC_CAUSE_INCONSISTENT_PARAMETERS = 26, /* 参数不一致 */
  IEC_CAUSE_LOCKED_BY_OTHER_CLIENT = 27   /* 被其它客户端锁住 */
};

enum {
  IEC_CTL_SELECT = 1,  /* 选择 */
  IEC_CTL_OPERATE = 2, /* 执行 */
  IEC_CTL_CANCEL = 3   /* 取消 */
};

enum {
  IEC_ORCAT_NOT_SUPPORTED = 0,   /* 不支持 / 未填 */
  IEC_ORCAT_BAY_CONTROL = 1,     /* 间隔层控制 */
  IEC_ORCAT_STATION_CONTROL = 2, /* 站控层 */
  IEC_ORCAT_REMOTE_CONTROL = 3,  /* 远方控制 */
  IEC_ORCAT_AUTOMATIC_BAY = 4,   /* 间隔层自动 */
  IEC_ORCAT_AUTOMATIC_STATION = 5, /* 站控层自动 */
  IEC_ORCAT_AUTOMATIC_REMOTE = 6,  /* 远方自动 */
  IEC_ORCAT_MAINTENANCE = 7,     /* 检修 */
  IEC_ORCAT_PROCESS = 8          /* 过程 */
};

enum {
  IEC_CHK_SYNCHRO = 1,  /* bit0，同期检查 */
  IEC_CHK_INTERLOCK = 2 /* bit1，联锁检查 */
};

/* 7-2 Ed2 服务跟踪 serviceType。SCL 里 CTS/STS 等用 FC=SR，本库不写死 LTRK 类。 */
enum {
  IEC_TRK_NONE = 0,        /* 尚未记过服务 */
  IEC_TRK_SELECT = 1,      /* 选择 / 带值选择。 */
  IEC_TRK_OPERATE = 2,     /* 执行 Operate。 */
  IEC_TRK_CANCEL = 3,      /* 控制 Cancel */
  IEC_TRK_TIME_OPERATE = 4, /* 定时激活执行。 */
  IEC_TRK_SG_ACT = 10,     /* 激活定值组 */
  IEC_TRK_SG_EDIT = 11,    /* 选择编辑组 */
  IEC_TRK_SG_CNF = 12,     /* 确认编辑组 */
  IEC_TRK_RPT = 20,        /* 报告使能变化 */
  IEC_TRK_GOOSE = 30,      /* GOOSE 使能 GoEna。 */
  IEC_TRK_SV = 40          /* 采样值使能 SvEna。 */
};

/* 解开 8-1 LastApplError / CommandTermination 信息报告。 */
typedef struct IecCtlNote {
  char domain[256];      /* MMS 域名，最长 VisibleString255 */
  char item[512];        /* LN$CO$DO$LastApplError 或 …$Oper，与对象引用同宽 */
  char obj_ref[512];     /* CntrlObj，形如 domain/LN$CO$DO */
  int last_appl;         /* 非 0：LastApplError；0：CommandTermination */
  int error;             /* LastApplError.Error，结束成功为 0 */
  int or_cat;            /* origin.orCat，见 IEC_ORCAT_* */
  uint8_t or_ident[64];  /* origin.orIdent：命令来源标识 origin.orIdent，八位组。 */
  int or_len;            /* orIdent 有效字节数 */
  uint8_t ctl_num;       /* ctlNum：控制序号 ctlNum。 */
  int add_cause;         /* AddCause，见 IEC_CAUSE_* */
} IecCtlNote;

#endif
