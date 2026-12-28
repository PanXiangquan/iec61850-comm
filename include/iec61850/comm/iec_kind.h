#ifndef IEC_KIND_H
#define IEC_KIND_H

/* 数据叶子种类（对应 MMS Data）和 7-3 品质位。 */

enum {
  IEC_KIND_STRUCT = 0, /* 结构 */
  IEC_KIND_BOOL = 1,   /* 布尔 */
  IEC_KIND_INT = 2,    /* 有符号整数 */
  IEC_KIND_UINT = 3,   /* 无符号整数 */
  IEC_KIND_FLOAT = 4,  /* 浮点 */
  IEC_KIND_BITSTR = 5, /* 位串 */
  IEC_KIND_VIS = 6,    /* 可见字符串 */
  IEC_KIND_UTC = 7,    /* UTC 时间 */
  IEC_KIND_OCTET = 8,  /* 八位组 */
  IEC_KIND_ARRAY = 9,  /* 数组：SCL 里 count>1 的成员，编码成 MMS array */
  IEC_KIND_ENUM = 10,  /* 8-1 Enum：编码 INTEGER，也认 ASN.1 ENUMERATED */
  IEC_KIND_UTF8 = 11, /* Unicode255：MMS MMSString（UTF-8），标签 0x90 */
  IEC_KIND_BTIME = 12 /* EntryTime：MMS BinaryTime（TimeOfDay）6 字节，标签 0x8C */
};

#define IEC_Q_VALIDITY_GOOD 0u              /* 有效性：好 */
#define IEC_Q_VALIDITY_INVALID 1u           /* 有效性：无效 */
#define IEC_Q_VALIDITY_RESERVED 2u          /* 有效性：保留 */
#define IEC_Q_VALIDITY_QUESTIONABLE 3u      /* 有效性：可疑 */
#define IEC_Q_VALIDITY_MASK 3u              /* 有效性占 bit0–bit1 */
#define IEC_Q_OVERFLOW (1u << 2)            /* 溢出 */
#define IEC_Q_OUT_OF_RANGE (1u << 3)        /* 越限 */
#define IEC_Q_BAD_REFERENCE (1u << 4)       /* 基准不好 */
#define IEC_Q_OSCILLATORY (1u << 5)         /* 振荡 */
#define IEC_Q_FAILURE (1u << 6)             /* 故障 */
#define IEC_Q_OLD_DATA (1u << 7)            /* 旧数据 */
#define IEC_Q_INCONSISTENT (1u << 8)        /* 不一致 */
#define IEC_Q_INACCURATE (1u << 9)          /* 不准确 */
#define IEC_Q_SOURCE_SUBSTITUTED (1u << 10) /* 取代源 */
#define IEC_Q_TEST (1u << 11)               /* 检修 / Test */
#define IEC_Q_OPERATOR_BLOCKED (1u << 12)   /* 操作闭锁 */

#endif
