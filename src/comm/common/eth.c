/* GOOSE / 采样值共用的以太网封装。VLAN、EtherType、9-2 头与 BER 无关，单独成文件。 */
#include "comm/model.h"

#include <stdio.h>
#include <string.h>

/* 大端写 16 位。p 目标；v 数值。 */
static void put16(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)(v >> 8);
  p[1] = (uint8_t)v;
}

/* GOOSE 和采样值共用这一段以太网头。VLAN 为 0 时不加 802.1Q。vlan_outer 非 0 时先打外层。 */
size_t iec_eth_apdu_qinq(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan,
                         uint8_t prio, uint16_t vlan_id, uint16_t vlan_outer, uint16_t etype, uint16_t appid,
                         const uint8_t *apdu, size_t apdu_len, int sim) {
  size_t extra = (vlan_outer ? 4u : 0u) + (vlan ? 4u : 0u);
  size_t hdr = 12u + extra + 2u + 8u;
  uint8_t *p;
  if (!frame || !dst || !src || !apdu) return 0;
  if (hdr + apdu_len > cap) return 0;
  p = frame;
  memcpy(p, dst, 6);
  memcpy(p + 6, src, 6);
  p += 12;
  if (vlan_outer) {
    put16(p, IEC_ETH_VLAN);
    put16(p + 2, (uint16_t)(vlan_outer & 0x0fff));
    p += 4;
  }
  if (vlan) {
    put16(p, IEC_ETH_VLAN);
    put16(p + 2, (uint16_t)(((prio & 7) << 13) | (vlan_id & 0x0fff)));
    p += 4;
  }
  put16(p, etype);
  p += 2;
  put16(p, appid);
  put16(p + 2, (uint16_t)(8u + apdu_len));
  put16(p + 4, sim ? 0x0100 : 0);
  put16(p + 6, 0);
  memcpy(p + 8, apdu, apdu_len);
  return hdr + apdu_len;
}

/* 组以太网帧，不含 QinQ 外层。参数同 iec_eth_apdu_qinq，vlan_outer 固定为 0。 */
size_t iec_eth_apdu(uint8_t *frame, size_t cap, const uint8_t dst[6], const uint8_t src[6], int vlan,
                    uint8_t prio, uint16_t vlan_id, uint16_t etype, uint16_t appid, const uint8_t *apdu,
                    size_t apdu_len, int sim) {
  return iec_eth_apdu_qinq(frame, cap, dst, src, vlan, prio, vlan_id, 0, etype, appid, apdu, apdu_len, sim);
}

/* 目的地址和源地址各 6 字节。下一字节若是 0x8100 就是 VLAN。 */
int iec_eth_find(const uint8_t *frame, size_t len, uint16_t etype, size_t *off) {
  size_t i = 12; /* 跳过 MAC 后是 EtherType 或 802.1Q */
  if (!frame || len < 26) return -1;
  /* 一层或两层 802.1Q（QinQ）。 */
  if (frame[i] == (uint8_t)(IEC_ETH_VLAN >> 8) && frame[i + 1] == (uint8_t)IEC_ETH_VLAN) i += 4;
  if (i + 2 <= len && frame[i] == (uint8_t)(IEC_ETH_VLAN >> 8) && frame[i + 1] == (uint8_t)IEC_ETH_VLAN) i += 4;
  if (i + 2 > len) return -1;
  if (frame[i] != (uint8_t)(etype >> 8) || frame[i + 1] != (uint8_t)etype) return -1;
  if (off) *off = i + 2;
  return 0;
}

/* 跳过以太网头和 9-2 的 8 字节，得到 GOOSE/SV APDU。
   长度和 reserved 与 iec_eth_92hdr 同一套检查。 */
int iec_eth_apdu_body(const uint8_t *frame, size_t len, uint16_t etype, const uint8_t **apdu, size_t *apdu_n) {
  size_t off = 0, n;
  if (iec_eth_92hdr(frame, len, etype, NULL, NULL) != 0) return -1;
  if (iec_eth_find(frame, len, etype, &off) != 0) return -1;
  n = (size_t)((frame[off + 2] << 8) | frame[off + 3]);
  n -= 8;
  off += 8;
  if (apdu) *apdu = frame + off;
  if (apdu_n) *apdu_n = n;
  return 0;
}

/* 解析 802.1Q / QinQ。outer 是第一层 VLAN-ID，inner 是第二层；prio 取最内层。
   frame/len 以太网帧；outer/inner/prio 可空。返回标签个数。 */
int iec_eth_vlans(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner, uint8_t *prio) {
  size_t i = 12;
  int n = 0;
  if (outer) *outer = 0;
  if (inner) *inner = 0;
  if (prio) *prio = 0;
  if (!frame || len < 14) return -1;
  while (n < 2 && i + 4 <= len && frame[i] == (uint8_t)(IEC_ETH_VLAN >> 8) && frame[i + 1] == (uint8_t)IEC_ETH_VLAN) {
    uint16_t tci = (uint16_t)((frame[i + 2] << 8) | frame[i + 3]);
    uint16_t vid = (uint16_t)(tci & 0x0fffu);
    uint8_t pr = (uint8_t)((tci >> 13) & 7u);
    if (n == 0) {
      if (outer) *outer = vid;
    } else {
      if (inner) *inner = vid;
    }
    if (prio) *prio = pr;
    i += 4;
    n++;
  }
  return n;
}

/* 解析最多两层 802.1Q 的完整 TCI。outer 第一层，inner 第二层。 */
int iec_eth_tci(const uint8_t *frame, size_t len, uint16_t *outer, uint16_t *inner) {
  size_t i = 12;
  int n = 0;
  if (outer) *outer = 0;
  if (inner) *inner = 0;
  if (!frame || len < 14) return -1;
  while (n < 2 && i + 4 <= len && frame[i] == (uint8_t)(IEC_ETH_VLAN >> 8) && frame[i + 1] == (uint8_t)IEC_ETH_VLAN) {
    uint16_t tci = (uint16_t)((frame[i + 2] << 8) | frame[i + 3]);
    if (n == 0) {
      if (outer) *outer = tci;
    } else {
      if (inner) *inner = tci;
    }
    i += 4;
    n++;
  }
  return n;
}

/* 取出目的/源 MAC。dst/src 可空。 */
int iec_eth_macs(const uint8_t *frame, size_t len, uint8_t dst[6], uint8_t src[6]) {
  if (!frame || len < 12) return -1;
  if (dst) memcpy(dst, frame, 6);
  if (src) memcpy(src, frame + 6, 6);
  return 0;
}

/* APPID 在 9-2 头前两字节；仿真位在 reserved1 最低位。 */
int iec_eth_92hdr(const uint8_t *frame, size_t len, uint16_t etype, uint16_t *appid, int *sim) {
  size_t off = 0, n;
  uint16_t r1, r2;
  if (!frame || len < 12 || (frame[6] & 0x01)) return -1; /* 源 MAC 不能是组播 */
  if (iec_eth_find(frame, len, etype, &off) != 0 || off + 8 > len) return -1;
  n = (size_t)((frame[off + 2] << 8) | frame[off + 3]);
  if (n < 8 || off + n > len) return -1; /* 长度必须覆盖 9-2 头和 APDU */
  r1 = (uint16_t)((frame[off + 4] << 8) | frame[off + 5]);
  r2 = (uint16_t)((frame[off + 6] << 8) | frame[off + 7]);
  {
    int ext = iec_sec_l2_hdr_ok(frame, len, etype);
    if (ext < 0) return -1; /* 62351-6 扩展 CRC 或长度不对 */
    if (ext == 0) {
      if (r1 != 0 && r1 != 0x0100) return -1; /* Reserved1 只能是 0 或仿真位 */
      if (r2 != 0) return -1; /* 无扩展时 Reserved2 必须是 0 */
    }
  }
  if (appid) *appid = (uint16_t)((frame[off] << 8) | frame[off + 1]);
  if (sim) *sim = ((r1 & 0x0100) || (r1 & 0x8000)) ? 1 : 0;
  return 0;
}

/* SCL MAC-Address：AA-BB-… 或冒号分隔。 */
int iec_parse_mac(const char *s, uint8_t mac[6]) {
  unsigned int b[6];
  int i;
  if (!s || !mac) return -1;
  if (sscanf(s, "%x-%x-%x-%x-%x-%x", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]) != 6 &&
      sscanf(s, "%x:%x:%x:%x:%x:%x", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]) != 6)
    return -1;
  for (i = 0; i < 6; i++) mac[i] = (uint8_t)b[i];
  return 0;
}

/* SCL APPID：4000、0x4000。超出 16 位失败。 */
int iec_parse_appid(const char *s, uint16_t *appid) {
  unsigned int v = 0;
  if (!s || !appid || !s[0]) return -1;
  if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
  if (sscanf(s, "%x", &v) != 1 || v > 0xffffu) return -1;
  *appid = (uint16_t)v;
  return 0;
}
