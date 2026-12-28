#ifndef IEC_GOOSE_H
#define IEC_GOOSE_H

/* 站内 GOOSE（IEC 61850-8-1）：以太网类型与 APDU 标签。
   0x83 在本文件是 goID，不要当成 MMS boolean 或 SV confRev。 */

#define IEC_ETH_GOOSE 0x88B8
/* 站内 GOOSE 以太网类型。 */

#define IEC_GOOSE_PDU 0x61
/* GOOSE APDU 外层。 */
#define IEC_GOOSE_GOCBREF 0x80
/* 控制块引用 gocbRef，形如 LD/LN$GO$cb。 */
#define IEC_GOOSE_TAL 0x81
/* 允许存活时间 timeAllowedtoLive，毫秒；订阅侧超时用。 */
#define IEC_GOOSE_DATSET 0x82
/* 数据集名 datSet。 */
#define IEC_GOOSE_GOID 0x83
/* 应用标识 goID。数值与 MMS 布尔相同，这里只表示 goID。 */
#define IEC_GOOSE_T 0x84
/* 状态变化时刻 t，8 字节 UTC。 */
#define IEC_GOOSE_STNUM 0x85
/* 状态序号 stNum，数据变了加一。 */
#define IEC_GOOSE_SQNUM 0x86
/* 重传序号 sqNum，同一状态下从 0 计。 */
#define IEC_GOOSE_SIMULATION 0x87
/* 仿真位 simulation；对端未进仿真时应丢掉该帧。 */
#define IEC_GOOSE_CONFREV 0x88
/* 配置版本 confRev。 */
#define IEC_GOOSE_NDSCOM 0x89
/* 需要组态 ndsCom；没有数据集时为真。 */
#define IEC_GOOSE_NUMDAT 0x8A
/* 数据集成员个数 numDatSetEntries。 */
#define IEC_GOOSE_ALLDATA 0xAB
/* 全部成员 allData，内容是 MMS Data（见 iec_mms.h）。 */

#endif
