#ifndef IEC_OSI_H
#define IEC_OSI_H

/* RFC 1006 / COTP / 会话层。MMS 的 TPKT 下面这一段。
   0x80、0xC1、0x19 在 MMS Data / TSEL / GraphicString 里另有含义，见对应头文件。 */

#define IEC_COTP_CR 0xE0
/* COTP 连接请求。 */
#define IEC_COTP_CC 0xD0
/* COTP 连接确认。 */
#define IEC_COTP_DR 0x80
/* COTP 断开。 */
#define IEC_COTP_DT 0xF0
/* COTP 数据传送。关联之后的会话 PDU 必须套在 DT 里。 */
#define IEC_COTP_TSEL 0xC1
/* COTP 被叫 TSEL 参数。 */

#define IEC_SES_CN 13
/* 会话 Connect（关联请求）。 */
#define IEC_SES_AC 14
/* 会话 Accept（关联响应）。 */
#define IEC_SES_REFUSE 0x0B
/* 会话 Refuse。 */
#define IEC_SES_ABORT 0x19
/* 会话 Abort。数值与 IEC_ASN_GRAPHIC 相同。 */
#define IEC_SES_ABORT_AC 0x1A
/* 会话 Abort Accept。 */
#define IEC_SES_UDATA 0xC1
/* 会话用户数据参数。数值与 IEC_COTP_TSEL 相同。 */
#define IEC_SES_LI_EXT 0xFF
/* ISO 8327 扩展长度：LI=0xFF 后跟两字节大端长度。SPDU 与参数 PI 都用。 */

#endif
