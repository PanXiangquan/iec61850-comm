#ifndef IEC_RPT_H
#define IEC_RPT_H

#include <stdint.h>

/* 报告：触发原因（内部位）和 OptFlds（与 8-1 位串顺序一致）。 */

enum {
  IEC_TRG_DCHG = 0x40,      /* 数据变化 */
  IEC_TRG_QCHG = 0x20,      /* 品质变化 */
  IEC_TRG_DUPD = 0x10,      /* 数据更新 */
  IEC_TRG_INTEGRITY = 0x08, /* 完整性周期 */
  IEC_TRG_GI = 0x04         /* 总召唤 */
};

#define IEC_RPT_SEQ 0x0002u     /* 顺序号 */
#define IEC_RPT_TIME 0x0004u    /* 条目时间，BinaryTime 6 字节 */
#define IEC_RPT_REASON 0x0008u  /* 包含原因 */
#define IEC_RPT_DATASET 0x0010u /* 数据集名 */
#define IEC_RPT_DATAREF 0x0020u /* 数据引用 */
#define IEC_RPT_BUFOVFL 0x0040u /* 缓冲溢出 */
#define IEC_RPT_ENTRYID 0x0080u /* 条目标识，8 字节 */
#define IEC_RPT_CONFREV 0x0100u /* 配置版本 */
#define IEC_RPT_SEGMENT 0x0200u /* 分段。置位后超过上限才按成员切开 */

/* 解开一条 8-1 信息报告（可带 MMS 未确认 PDU 0xA3 外壳）。data 装成员 MMS Data 依次拼接。 */
typedef struct IecRptPdu {
  char rpt_id[512];      /* RptID。缺省可含域名，按对象引用长度 */
  char datset[512];      /* DatSet，形如 domain/LN$名；OptFlds 未带则为空串 */
  uint16_t optflds;      /* OptFlds，10 位，与 IEC_RPT_* 一致 */
  uint16_t sq_num;       /* SeqNum：同一状态下的重传序号。 */
  uint8_t entry_time[8]; /* TimeOfEntry 转成 8 字节 UTC 布局（秒在前 4 字节） */
  int has_time;          /* 非 0 表示带了 TimeOfEntry */
  int buf_ovfl;          /* BufOvfl */
  uint8_t entry_id[8];   /* EntryID：最旧一条 EntryID，没有则为 0。 */
  int has_entry;         /* 非 0 表示带了 EntryID */
  uint32_t conf_rev;     /* ConfRev：配置版本 ConfRev。 */
  uint16_t sub_sq;       /* SubSeqNum。OptFlds.segmentation 时才有，从 0 起 */
  int more_seg;          /* MoreSegmentsFollow。后面还有分段为非 0 */
  uint32_t inclusion;    /* 包含位，bit0 对应数据集第 0 个成员 */
  int nmem;              /* 包含位位数 */
  uint8_t reason[64];    /* 各成员 ReasonCode（内部 IEC_TRG_* 位），没有则为 0 */
} IecRptPdu;

#endif
