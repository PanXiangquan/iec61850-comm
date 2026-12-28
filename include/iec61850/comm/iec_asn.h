#ifndef IEC_ASN_H
#define IEC_ASN_H

/* ASN.1 UNIVERSAL 标签。只表示「这一层是哪种基本类型」。
   同一数值在会话层、MMS PDU、GOOSE/SV 里另有名字，不要拿到那些头文件里用。 */

#define IEC_ASN_INTEGER 0x02
/* INTEGER。MMS invokeID 也用这个标签。 */
#define IEC_ASN_ENUMERATED 0x0A
/* ENUMERATED。8-1 Enum 也认，本库写出用 INTEGER。 */
#define IEC_ASN_GRAPHIC 0x19
/* GraphicString。文件名常见。数值与 IEC_SES_ABORT 相同。 */
#define IEC_ASN_VISIBLE 0x1A
/* VisibleString。MMS 域名、条目名。 */
#define IEC_ASN_SEQUENCE 0x30
/* ASN.1 序列 SEQUENCE。采样值 ASDU、文件目录条目等外层用。 */

#endif
