#ifndef IEC_SV_H
#define IEC_SV_H

#include <stddef.h>
#include <stdint.h>

/* 采样值（IEC 61850-9-2 / 8-1）：以太网类型与 savPdu / ASDU 标签。
   savPdu 的 noASDU 与 ASDU 的 svID 都是 0x80，看所在层。
   0x83 在本文件是 ASDU confRev，不要当成 MMS boolean 或 GOOSE goID。 */

#define IEC_ETH_SV 0x88BA
/* 采样值以太网类型。 */

#define IEC_SV_PDU 0x60
/* 采样值 APDU 外层 savPdu。 */
#define IEC_SV_NOASDU 0x80
/* savPdu 里的 ASDU 个数 noASDU。 */
#define IEC_SV_SEQASDU 0xA2
/* ASDU 序列 sequence-of-ASDU。 */
#define IEC_SV_SVID 0x80
/* ASDU 里的采样标识 svID（与上一层 noASDU 同标签，看所在层）。 */
#define IEC_SV_SMPCNT 0x82
/* 采样计数 smpCnt，每发一帧加一。 */
#define IEC_SV_CONFREV 0x83
/* 配置版本 confRev。数值与 MMS 布尔相同，这里只表示 confRev。 */
#define IEC_SV_SMPSYNCH 0x85
/* 同步标识 smpSynch：0 未同步，1 本地，2 全局。 */
#define IEC_SV_SEQDATA 0x87
/* 采样块 seqData。 */
#define IEC_SV_DATSET 0x81
/* ASDU 可选 datSet，可见字符串。 */
#define IEC_SV_REFRTM 0x84
/* ASDU 可选 refrTm，8 字节 UTC。 */
#define IEC_SV_SMPRATE 0x86
/* ASDU 可选 smpRate。与 MMS SmpRate 同一语义，标签只在 ASDU 层用。 */
#define IEC_SV_SMPMOD 0x88
/* ASDU 可选 smpMod：0 每周波，1 每秒，2 秒/采样。 */
#define IEC_SV_GMID 0x89
/* ASDU 可选 gmIdentity，8 字节。 */

/* 8-1 MSVCB/USVCB 的 OptFlds，控制 ASDU 里哪些可选字段出现。 */
#define IEC_SVOPT_REFRTM 0x02u  /* refrTm */
#define IEC_SVOPT_SMPSYN 0x04u  /* smpSynch */
#define IEC_SVOPT_SMPRATE 0x08u /* smpRate */
#define IEC_SVOPT_DATSET 0x10u  /* datSet */
#define IEC_SVOPT_SMPMOD 0x40u  /* smpMod */
#define IEC_SVOPT_GMID 0x80u    /* gmIdentity */
/* 采样值 ASDU 缺省可选字段。 */
#define IEC_SVOPT_DEFAULT \
  (IEC_SVOPT_REFRTM | IEC_SVOPT_SMPSYN | IEC_SVOPT_SMPRATE | IEC_SVOPT_DATSET | IEC_SVOPT_SMPMOD)

/* 一帧 savPdu 里的一个 ASDU。sample 指向帧内 seqData，调用方不要释放。 */
typedef struct IecSvAsdu {
  char svid[256];        /* svID */
  char datset[512];      /* 可选 datSet，没有则为空串 */
  uint16_t smp_cnt;      /* smpCnt：采样计数 smpCnt。 */
  uint32_t conf_rev;     /* confRev：配置版本 ConfRev。 */
  uint8_t refr_tm[8];    /* 可选 refrTm */
  int has_refr;          /* 非 0 表示带了 refrTm */
  uint8_t smp_synch;     /* smpSynch：同步标识 SmpSynch：0 未同步，1 本地，2 全局。 */
  uint16_t smp_rate;     /* 可选 smpRate */
  int has_rate;          /* 非 0 表示带了 smpRate */
  uint16_t smp_mod;      /* 可选 smpMod */
  int has_mod;           /* 非 0 表示带了 smpMod */
  uint8_t gm_id[8];      /* 可选 gmIdentity */
  int has_gm;            /* 非 0 表示带了 gmIdentity */
  const uint8_t *sample; /* seqData */
  size_t sample_len;     /* seqData 长度 */
} IecSvAsdu;

#endif
