#ifndef IEC_FC_H
#define IEC_FC_H

/* 功能约束。名字用 iec_fc_name，MMS 路径是 LN$FC$…。 */

enum {
  IEC_FC_ST = 0, /* 状态 ST */
  IEC_FC_MX,     /* 测量 MX */
  IEC_FC_CO,     /* 控制 CO */
  IEC_FC_SP,     /* 整定 SP */
  IEC_FC_SG,     /* 定值组激活 SG */
  IEC_FC_SE,     /* 定值组编辑 SE */
  IEC_FC_CF,     /* 配置 CF */
  IEC_FC_DC,     /* 描述 DC */
  IEC_FC_EX,     /* 扩展定义 EX */
  IEC_FC_SV,     /* 替换 SV */
  IEC_FC_BR,     /* 缓冲报告 BR */
  IEC_FC_RP,     /* 非缓冲报告 RP */
  IEC_FC_LG,     /* 日志 LG */
  IEC_FC_GO,     /* GOOSE 控制块，功能约束 GO */
  IEC_FC_MS,     /* 组播采样值 MS */
  IEC_FC_US,     /* 单播采样值 US */
  IEC_FC_SR,     /* 服务跟踪 SR */
  IEC_FC_OR,     /* 起源 OR */
  IEC_FC_BL,     /* 闭锁 BL */
  IEC_FC_XX      /* 扩展 XX */
};

#endif
