#ifndef IEC_MMS_H
#define IEC_MMS_H

/* ISO 9506 / IEC 61850-8-1 MMS：服务号、PDU、Data 标签、目录对象类。
   Data 的 0xA1/0xA2/0x83 与 PDU 确认响应/确认错误、GOOSE goID 数值相同，只在编 MMS Data 时用本文件的名字。 */

enum {
  IEC_MMS_STATUS = 0,                     /* 读服务器状态（GetServerStatus） */
  IEC_MMS_GET_NAME_LIST = 1,              /* 取名字列表（GetNameList） */
  IEC_MMS_IDENTIFY = 2,                   /* 识别厂商/型号/版本（Identify） */
  IEC_MMS_READ = 4,                       /* 读数据（Read / GetDataValues） */
  IEC_MMS_WRITE = 5,                      /* 写数据（Write / SetDataValues） */
  IEC_MMS_GET_VAR_ATTR = 6,               /* 读变量类型（GetVariableAccessAttributes / GetDataDefinition） */
  IEC_MMS_DEFINE_LIST = 11,               /* 创建命名变量表，即数据集（DefineNamedVariableList / CreateDataSet） */
  IEC_MMS_GET_LIST_ATTR = 12,             /* 读数据集成员目录（GetNamedVariableListAttributes / GetDataSetDirectory） */
  IEC_MMS_DELETE_LIST = 13,               /* 删除数据集（DeleteNamedVariableList / DeleteDataSet） */
  IEC_MMS_OBTAIN_FILE = 46,               /* 从对端拉文件（ObtainFile / SetFile） */
  IEC_MMS_READ_JOURNAL = 65,              /* 读日志条目（ReadJournal / QueryLog） */
  IEC_MMS_REPORT_JOURNAL_STATUS_OLD = 66, /* 旧栈把日志状态编成 66；8-1 规定用 68 */
  IEC_MMS_INIT_JOURNAL = 67,              /* 初始化/清空日志（InitializeJournal） */
  IEC_MMS_REPORT_JOURNAL_STATUS = 68,     /* 读日志状态条数（ReportJournalStatus / GetJournalStatus） */
  IEC_MMS_FILE_OPEN = 72,                 /* 打开文件（FileOpen） */
  IEC_MMS_FILE_READ = 73,                 /* 读文件块（FileRead） */
  IEC_MMS_FILE_CLOSE = 74,                /* 关闭文件（FileClose） */
  IEC_MMS_FILE_RENAME = 75,               /* 文件改名（FileRename） */
  IEC_MMS_FILE_DELETE = 76,               /* 删除文件（FileDelete） */
  IEC_MMS_FILE_DIR = 77,                  /* 列文件目录（FileDirectory） */
  IEC_MMS_INFORMATION_REPORT = 79,        /* 未确认信息报告（报告上送、LastApplError、CommandTermination） */
  IEC_MMS_CONCLUDE = 83,                  /* 正常结束关联（Conclude） */
  IEC_MMS_CANCEL = 84                     /* 取消尚未完成的确认请求（Cancel） */
};

enum {
  IEC_MMS_CLASS_NAMED_VAR = 0,  /* 命名变量 LN$FC$DO */
  IEC_MMS_CLASS_NAMED_LIST = 2, /* 命名变量表（数据集） */
  IEC_MMS_CLASS_JOURNAL = 8,    /* 日志 */
  IEC_MMS_CLASS_DOMAIN = 9      /* 逻辑设备 / VMD 域 */
};

enum {
  IEC_NAME_VAR = 0,     /* GetNameList 对象类：命名变量 LN$FC$DO */
  IEC_NAME_DATASET = 2, /* GetNameList 对象类：命名变量表（数据集） */
  IEC_NAME_LOG = 8,     /* GetNameList 对象类：日志 */
  IEC_NAME_LD = 9       /* GetNameList 对象类：逻辑设备域名 */
};

enum {
  IEC_DIR_LD = 0,  /* GetServerDirectory：逻辑设备 */
  IEC_DIR_LOG = 1, /* 日志名 */
  IEC_DIR_FILE = 2 /* 进程内文件 */
};

enum {
  IEC_LN_DATA = 0,    /* GetLogicalNodeDirectory：数据对象 LN$FC$DO */
  IEC_LN_DATASET = 1, /* 数据集 */
  IEC_LN_BRCB = 2,    /* 缓冲报告 LN$BR$ */
  IEC_LN_URCB = 3,    /* 非缓冲报告 LN$RP$ */
  IEC_LN_LCB = 4,     /* 日志控制块 LN$LG$ */
  IEC_LN_LOG = 5,     /* 日志 */
  IEC_LN_SGCB = 6,    /* 定值组控制块 */
  IEC_LN_GOCB = 7,    /* GOOSE 控制块 LN$GO$ */
  IEC_LN_MSVCB = 8,   /* 组播采样值 LN$MS$ */
  IEC_LN_USVCB = 9    /* 单播采样值 LN$US$ */
};

enum {
  IEC_MMS_PDU_CONFIRMED_REQ = 0xA0,  /* 确认请求 */
  IEC_MMS_PDU_CONFIRMED_RESP = 0xA1, /* 确认响应。数值与 Data array 相同 */
  IEC_MMS_PDU_CONFIRMED_ERR = 0xA2,  /* 确认错误。数值与 Data structure 相同 */
  IEC_MMS_PDU_UNCONFIRMED = 0xA3,    /* 未确认（信息报告） */
  IEC_MMS_PDU_REJECT = 0xA4,         /* 拒识 */
  IEC_MMS_PDU_CANCEL_REQ = 0xA5,     /* Cancel 请求（构造） */
  IEC_MMS_PDU_CANCEL_RESP = 0xA6,    /* Cancel 响应（构造） */
  IEC_MMS_PDU_CANCEL_ERR = 0xA7,     /* Cancel-Error：invoke 已完成或不存在 */
  IEC_MMS_PDU_INITIATE_REQ = 0xA8,   /* Initiate 请求 */
  IEC_MMS_PDU_INITIATE_RESP = 0xA9,  /* Initiate 响应 */
  IEC_MMS_PDU_CONCLUDE_REQ = 0xAB,   /* Conclude 请求（构造） */
  IEC_MMS_PDU_CONCLUDE_RESP = 0xAC,  /* Conclude 响应（构造） */
  IEC_MMS_PDU_CANCEL_REQ_U = 0x85,   /* Cancel 请求，隐式 Unsigned32 */
  IEC_MMS_PDU_CANCEL_RESP_U = 0x86,  /* Cancel 响应，隐式 Unsigned32 */
  IEC_MMS_PDU_CONCLUDE_REQ_U = 0x8B, /* Conclude 请求，隐式 */
  IEC_MMS_PDU_CONCLUDE_RESP_U = 0x8C /* Conclude 响应，隐式 */
};

enum {
  IEC_MMS_REJECT_OTHER = 0,               /* 其它拒识 */
  IEC_MMS_REJECT_UNRECOGNIZED_SERVICE = 1 /* 不认识的服务 */
};

enum {
  IEC_MMS_ERR_VMD_STATE = 0,  /* VMD 状态不允许（vmd-state） */
  IEC_MMS_ERR_APP_REF = 1,    /* 应用引用错误（application-reference） */
  IEC_MMS_ERR_DEFINITION = 2, /* 对象定义错误（definition） */
  IEC_MMS_ERR_RESOURCE = 3,   /* 资源不够（resource） */
  IEC_MMS_ERR_SERVICE = 4,    /* 服务执行失败（service） */
  IEC_MMS_ERR_ACCESS = 7,     /* 访问失败（access） */
  IEC_MMS_ERR_FILE = 11       /* 文件服务失败（file） */
};

enum {
  IEC_MMS_ACCESS_DENIED = 3,          /* access 类：访问被拒绝 */
  IEC_MMS_ACCESS_OBJ_NON_EXISTENT = 10 /* access 类：对象不存在。本库与 DataAccessError 同值，便于对端识别 */
};

enum {
  IEC_MMS_DEF_OBJ_UNDEFINED = 1,    /* definition 类：对象未定义 */
  IEC_MMS_DEF_INVALID_ADDRESS = 2,  /* definition 类：地址或请求体不合法 */
  IEC_MMS_DEF_OBJ_EXISTS = 5        /* definition 类：同名对象已存在 */
};

enum {
  IEC_MMS_RES_OTHER = 0,       /* resource 类：其它资源不够 */
  IEC_MMS_RES_MEMORY = 1,      /* resource 类：内存不够 */
  IEC_MMS_RES_CAPABILITY = 4   /* resource 类：能力用尽，如 FileOpen 句柄满 */
};

enum {
  IEC_MMS_SVC_STATE_CONFLICT = 2 /* service 类：对象当前状态不允许 */
};

enum {
  IEC_MMS_FILE_BUSY = 1,          /* file 类：文件正忙 */
  IEC_MMS_FILE_SYNTAX = 2,        /* file 类：文件名不合法 */
  IEC_MMS_FILE_POSITION = 4,      /* file 类：句柄或位置无效 */
  IEC_MMS_FILE_DENIED = 5,        /* file 类：拒绝访问 */
  IEC_MMS_FILE_NON_EXISTENT = 6,  /* file 类：文件不存在 */
  IEC_MMS_FILE_DUPLICATE = 7,     /* file 类：目标名已存在 */
  IEC_MMS_FILE_NO_SPACE = 8       /* file 类：存储不够 */
};

enum {
  IEC_MMS_DA_DENIED = 3,       /* 对象访问被拒绝 */
  IEC_MMS_DA_TYPE = 6,         /* 类型不一致 */
  IEC_MMS_DA_INCONSISTENT = 7, /* 对象值不一致 */
  IEC_MMS_DA_UNSUPPORTED = 8,  /* 不支持该访问 */
  IEC_MMS_DA_MISSING = 9,      /* 属性不存在 */
  IEC_MMS_DA_NONEXIST = 10,    /* 对象不存在 */
  IEC_MMS_DA_VALUE = 11        /* 无效值 */
};

enum {
  IEC_MMS_PAGE = 64,            /* 名字列表、文件目录、日志一页最多条数；长度接近 PDU 时也会提前 moreFollows */
  IEC_MMS_SVC_BITS = 85,        /* Initiate 服务支持位串长度。bit0=状态 … bit84=取消，须与真实服务一致 */
  IEC_MMS_OUTSTANDING_MAX = 16, /* 未完成确认请求上限 maxServOutstanding，关联时与对端取较小值 */
  IEC_MMS_ASSOC_MAX = 16,       /* 同时 MMS 关联数上限，可用 iec_server_set_max_conn 再收窄 */
  IEC_MMS_RX_CAP = 65536        /* TPKT/MMS 收包缓冲，须能装下协商 PDU 65000 */
};

#define IEC_MMS_DATA_ARRAY 0xA1
/* MMS Data：数组（构造）。数值与确认响应 PDU 相同，只在编 Data 时用这个名字。 */
#define IEC_MMS_DATA_STRUCT 0xA2
/* MMS Data：结构（构造）。数值与确认错误 PDU 相同。 */
#define IEC_MMS_DATA_BOOL 0x83
/* MMS Data：布尔。 */
#define IEC_MMS_DATA_BITSTR 0x84
/* MMS Data：位串。第一内容字节是未用位数，bit0 在下一字节最高位。 */
#define IEC_MMS_DATA_INT 0x85
/* MMS Data：有符号整数。8-1 枚举也按整数写出。 */
#define IEC_MMS_DATA_UINT 0x86
/* MMS Data：无符号整数。 */
#define IEC_MMS_DATA_FLOAT 0x87
/* MMS Data：浮点（先 1 字节指数宽度 8，再 4 字节 IEEE754 大端）。 */
#define IEC_MMS_DATA_OCTET 0x89
/* MMS Data：八位组。报告 Owner、EntryID 用这个。 */
#define IEC_MMS_DATA_VIS 0x8A
/* MMS Data：可见字符串。 */
#define IEC_MMS_DATA_UTF8 0x90  /* MMS Data：UTF8 字符串。 */
/* MMS Data：MMSString（UTF-8）。8-1 把 Unicode255 编成这个，不是 VisibleString。 */
#define IEC_MMS_DATA_UTC 0x91
/* MMS Data：UTC 时间，固定 8 字节。 */
#define IEC_MMS_DATA_BTIME 0x8C  /* MMS Data：BinaryTime。 */
/* MMS Data：BinaryTime（TimeOfDay）。8-1 把 EntryTime 编成这个；与 Conclude 响应标签同值、不同上下文。 */

#endif
