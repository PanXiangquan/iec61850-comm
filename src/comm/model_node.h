#ifndef IEC_MODEL_NODE_H
#define IEC_MODEL_NODE_H
/* 数据树节点。字段顺序与拆出前相同，布局和性能不变。 */
struct IecModel;

/* 数据树节点。叶子存值，结构只挂子节点。 */
typedef struct IecNode {
  /* 身份与所属模型 */
  struct IecModel *owner; /* 所属模型，写值时用来通知报告和 GOOSE */
  char *name;             /* 这一级的名字，不含路径 */
  char fc[4];             /* 功能约束，结构成员沿用父节点的 */
  int kind;               /* 叶子种类，见 IEC_KIND_* */
  /* 过程值与对应的取代字段按原顺序交错存放，不能重排 */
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
  /* 定值组缓冲 */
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
  /* SCL 属性与树指针 */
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

#endif
