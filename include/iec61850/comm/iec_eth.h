#ifndef IEC_ETH_H
#define IEC_ETH_H

#include <stddef.h>
#include <stdint.h>

/* 站内 GOOSE / 采样值共用的以太网头（IEEE 802.3 + 可选 802.1Q + 9-2 八字节头）。
   以太网类型本身按报文分文件：IEC_ETH_GOOSE 在 iec_goose.h，IEC_ETH_SV 在 iec_sv.h。 */

#define IEC_ETH_VLAN 0x8100  /* 以太网 VLAN 标签 EtherType。 */
/* IEEE 802.1Q VLAN 标签类型。GOOSE/SV 的 VLAN-ID、优先级写在随后 2 字节。 */

#ifndef IEC_API
#define IEC_API  /* 导出或导入符号。静态链接时为空。 */
#endif

/* 组以太网帧：目的/源 MAC、可选 VLAN、EtherType、9-2 头（APPID、长度、reserved1 仿真位）。
   装不下返回 0。frame 输出；cap 容量；dst/src 各 6 字节；vlan 非 0 才加 802.1Q；
   prio 0～7；vlan_id 12 位；etype IEC_ETH_GOOSE 或 IEC_ETH_SV；appid APPID；
   apdu/apdu_len 已编码的 GOOSE/savPdu；sim 非 0 则 reserved1 最低位置位。 */
/* 组以太网帧：目的/源 MAC、可选 VLAN、EtherType、9-2 头（APPID、长度、reserved1 仿真位）。 装不下返回 0。frame 输出。 */
IEC_API size_t iec_eth_apdu(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6],
                            int vlan, uint8_t prio, uint16_t vlan_id, uint16_t etype, uint16_t appid,
                            const uint8_t *apdu, size_t apdu_len, int sim);
/* 同上，vlan_outer 非 0 时先打外层 802.1Q 再打内层（QinQ）。 */
IEC_API size_t iec_eth_apdu_qinq(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6],
                                 int vlan, uint8_t prio, uint16_t vlan_id, uint16_t vlan_outer, uint16_t etype,
                                 uint16_t appid, const uint8_t *apdu, size_t apdu_len, int sim);

/* 跳过 MAC 和一层或两层 802.1Q（QinQ），核对以太网类型。*off 指向 9-2 头的 APPID。
   对不上类型返回 -1。 */
IEC_API int iec_eth_find(const uint8_t *frame, size_t len, uint16_t etype, size_t *off);

/* 跳过以太网头和 8 字节 9-2 头，得到 APDU。etype 为 IEC_ETH_GOOSE 或 IEC_ETH_SV。
   9-2 长度必须覆盖 APDU。无签名时 Reserved1 只能是 0 或仿真位，Reserved2 必须是 0。
   62351-6 扩展时 Reserved1 低 12 位是扩展长度，Reserved2 是头 CRC。 */
IEC_API int iec_eth_apdu_body(const uint8_t *frame, size_t len, uint16_t etype, const uint8_t **apdu,
                              size_t *apdu_n);

/* 读 9-2 头的 APPID 和 reserved1 仿真位。源 MAC 组播、长度不对则失败。
   无签名时 Reserved1/Reserved2 仍按原规则；带 62351-6 扩展时核 CRC。仿真位认 0x0100 与 0x8000。 */
IEC_API int iec_eth_92hdr(const uint8_t *frame, size_t len, uint16_t etype, uint16_t *appid, int *sim);

/* 解析一层或两层 802.1Q。返回标签个数 0～2，失败 -1。
   outer 第一层 VLAN-ID（QinQ 外层）；inner 第二层，只有一层时 inner 为 0；
   prio 取最内层优先级。均可空。 */
/* 解析一层或两层 802.1Q。返回标签个数 0～2，失败 -1。 outer 第一层 VLAN-ID（QinQ 外层）；inner 第二层，只有一层时 inne。 */
IEC_API int iec_eth_vlans(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner, uint8_t *prio);

/* 解析最多两层 802.1Q 的完整 TCI（PCP 3 位 + DEI 1 位 + VID 12 位）。
   没有该层则对应输出为 0。返回标签个数 0～2，失败 -1。outer/inner 可空。 */
IEC_API int iec_eth_tci(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner);

/* 取出目的/源 MAC（帧前 12 字节）。dst/src 可空。帧短于 12 字节返回 -1。 */
IEC_API int iec_eth_macs(const uint8_t *frame, size_t len, uint8_t dst[6], uint8_t src[6]);

/* SCL 的 MAC-Address：AA-BB-… 或冒号分隔。失败返回 -1。 */
IEC_API int iec_parse_mac(const char *s, uint8_t mac[6]);

/* SCL 的 APPID：四位十六进制，可带 0x 前缀。失败返回 -1。 */
IEC_API int iec_parse_appid(const char *s, uint16_t *appid);

#endif
