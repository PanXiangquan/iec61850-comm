/* client.c：收发、BER 与确认应答辅助。 */
/* MMS 客户端。关联、读、写、名字列表和信息报告。收发在 port.c。 */
#include "comm/model.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN  /* 缩小 windows.h 引入范围。 */
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#endif

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define OSFD(fd) ((SOCKET)(fd))  /* 把套接字句柄转成当前系统的套接字类型。 */
#else
#define OSFD(fd) ((int)(fd))  /* 把套接字句柄转成当前系统的套接字类型。 */
#endif

#include "mms/client/client_priv.h"

/* 收一帧 TPKT。有 TLS 则先解密。
   c 客户端；buf/cap 缓冲；got 写出长度。 */
static int cli_recv(IecClient *c, uint8_t *buf, size_t cap, size_t *got) {
  return iec_tpkt_io_recv(c->fd, c->tls, buf, cap, got);
}

/* 发一帧 TPKT。有 TLS 则先加密。
   c 客户端；payload/n COTP 或会话数据。 */
static int cli_send(IecClient *c, const uint8_t *payload, size_t n) {
  return iec_tpkt_io_send(c->fd, c->tls, payload, n);
}

/* 记下最近一次客户端错误，并交给日志挂钩。
   c 客户端句柄；api 接口名；file 源文件；line 行号；s 错误说明。 */
static void client_note(IecClient *c, const char *api, const char *file, int line, const char *s) {
  if (c) snprintf(c->err, sizeof(c->err), "%s", s ? s : "");
  iec_diag(IEC_LOG_ERROR, api, file, line, "%s", s ? s : "");
}
#define set_err(c, s) client_note((c), __func__, __FILE__, __LINE__, (s))

/* DataAccessError 映到 IEC_ERR_*。 */
static int da_to_err(uint32_t da) {
  if (da == IEC_MMS_DA_NONEXIST || da == IEC_MMS_DA_MISSING) return IEC_ERR_NOT_FOUND;
  if (da == IEC_MMS_DA_DENIED || da == IEC_MMS_DA_UNSUPPORTED) return IEC_ERR_REJECT;
  if (da == IEC_MMS_DA_TYPE) return IEC_ERR_TYPE;
  if (da == IEC_MMS_DA_INCONSISTENT || da == IEC_MMS_DA_VALUE) return IEC_ERR_ARG;
  return IEC_ERR;
}

/* BER 树必须刚好走完。半截 TLV 返回 0。
   p 当前缓冲；n 长度或个数。 */
static int ber_complete(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  if (!p) return n == 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if ((tag & 0x20) && !ber_complete(v, l)) return 0;
  }
  return rd.off == rd.n;
}

/* 确认响应必须是 0xA1，且服务号对上本次请求。服务后面不能剩半截。
   resp/n 响应；want 期望服务号。 */
static int confirmed_has_svc(const uint8_t *resp, size_t n, uint32_t want) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t invoke = 0, svc = 0;
  const uint8_t *body = NULL;
  size_t body_n = 0;
  if (!resp || n < 2 || resp[0] != IEC_MMS_PDU_CONFIRMED_RESP) return -1;
  rd.p = resp;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_CONFIRMED_RESP) return -1;
  if (rd.off != rd.n) return -1;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x02) return -1;
  if (iec_rd_uint(v, l, &invoke) != 0) return -1;
  (void)invoke;
  if (iec_rd_svc(&rd, &svc, &body, &body_n) != 0) return -1;
  if (rd.off != rd.n) return -1;
  return svc == want ? 0 : -1;
}

/* 取出确认响应的服务体。服务号必须对上。
   resp/n 响应；want 期望服务号；body/body_n 写出。 */
static int confirmed_svc_body(const uint8_t *resp, size_t n, uint32_t want, const uint8_t **body, size_t *body_n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t invoke = 0, svc = 0;
  if (!resp || n < 2 || !body || !body_n) return -1;
  rd.p = resp;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_CONFIRMED_RESP) return -1;
  if (rd.off != rd.n) return -1;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x02) return -1;
  if (iec_rd_uint(v, l, &invoke) != 0) return -1;
  (void)invoke;
  if (iec_rd_svc(&rd, &svc, body, body_n) != 0) return -1;
  if (rd.off != rd.n) return -1;
  return svc == want ? 0 : -1;
}

/* 服务体顶层只能出现给定标签。半截失败。
   p/n 服务体；ok 允许的标签；nok 个数。 */
static int cli_tags_only(const uint8_t *p, size_t n, const uint8_t *ok, int nok) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int i, hit;
  if (!p && n) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    hit = 0;
    for (i = 0; i < nok; i++)
      if (tag == ok[i]) hit = 1;
    if (!hit) return -1;
  }
  return rd.off == rd.n ? 0 : -1;
}

/* 服务体顶层某个标签出现次数。半截返回 -1。
   p/n 服务体；want 标签。 */
static int cli_count_tag(const uint8_t *p, size_t n, uint8_t want) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int c = 0;
  if (!p && n) return -1;
  if (!p || n == 0) return 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0)
    if (tag == want) c++;
  return rd.off == rd.n ? c : -1;
}

/* FileRead/FileClose 请求体必须正好是一个 INTEGER frsmID。
   p 服务体；n 长度；out 句柄。 */
static int cli_frsm_id(const uint8_t *p, size_t n, int32_t *out) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  if (!p || !out || !n) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_ASN_INTEGER) return -1;
  if (rd.off != rd.n) return -1; /* frsmID 后面不能剩半截 */
  return iec_rd_int(v, l, out);
}

/* 成功 AccessResult 必须是 MMS Data 标签。 */
static int mms_data_tag(uint8_t tag);

/* 数 Data TLV 条数。半截失败。
   p/n 拼接缓冲；nt 写出条数。 */
static int count_data_tlvs(const uint8_t *p, size_t n, int *nt) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int c = 0;
  if (nt) *nt = 0;
  if (!p && n) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (!mms_data_tag(tag)) return -1; /* 数据集写入只能是 MMS Data */
    c++;
  }
  if (rd.off != rd.n) return -1;
  if (nt) *nt = c;
  return 0;
}

/* 从 JournalEntry SEQUENCE 取第一条 0x80，当作 EntryID。 */
static int journal_entry_id(const uint8_t *v, size_t l, uint8_t id[8], size_t *idn);
/* TypeDescription 叶子必须带规定宽度；布尔、UtcTime、BinaryTime 内容应为空。 */
static int type_desc_ok(uint8_t tag, const uint8_t *v, size_t l);
/* FileName 可以是 GraphicString，或 SEQUENCE OF GraphicString。 */
static int file_name_ok(uint8_t tag, const uint8_t *v, size_t l);
/* FileAttributes 必须带一次 sizeOfFile 0x80。 */
static int file_attr_has_size(const uint8_t *v, size_t l);
/* InformationReport 且变量表名在前，才是报告；变量表在前的是 LastApplError / CommandTermination。 */
static int cli_is_report_pdu(const uint8_t *p, size_t n);
/* 丢掉尚未读走的报告。 */
static void cli_rpt_clear(IecClient *c);
/* 确认请求期间收到的 0xA3：报告进队列，控制通知进 note。 */
static int cli_stash_a3(IecClient *c, const uint8_t *p, size_t n);

/* ReadJournal 应答服务体只能带条目表和 moreFollows。
   条目表里只能是 JournalEntry SEQUENCE。
   resp/n 响应。 */
static int journal_svc_ok(const uint8_t *resp, size_t n) {
  const uint8_t *body = NULL;
  size_t body_n = 0;
  IecRd rd, in;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  static const uint8_t ok[] = {0xA0, 0x81};
  if (confirmed_svc_body(resp, n, IEC_MMS_READ_JOURNAL, &body, &body_n) != 0) return -1;
  if (cli_tags_only(body, body_n, ok, 2) != 0) return -1;
  rd.p = body;
  rd.n = body_n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag != 0xA0) continue;
    in.p = v;
    in.n = l;
    in.off = 0;
    while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
      if (t2 != 0x30) return -1; /* 日志条目必须是 JournalEntry SEQUENCE */
    }
    if (in.off != in.n) return -1;
  }
  if (rd.off != rd.n) return -1;
  if (cli_count_tag(body, body_n, 0xA0) != 1) return -1; /* 条目表必须出现一次 */
  if (cli_count_tag(body, body_n, 0x81) > 1) return -1; /* moreFollows 最多一次 */
  return 0;
}

/* 确认应答服务体只能带给定顶层标签。
   resp/n 响应；svc 服务号；ok/nok 允许标签。 */
static int svc_tags_ok(const uint8_t *resp, size_t n, uint32_t svc, const uint8_t *ok, int nok) {
  const uint8_t *body = NULL;
  size_t body_n = 0;
  if (confirmed_svc_body(resp, n, svc, &body, &body_n) != 0) return -1;
  return cli_tags_only(body, body_n, ok, nok);
}

/* Read 应答服务体只能带访问结果列表。本库用 0xA0，ISO 用 0xA1；两者各最多一次，至少要有一份。
   resp/n 响应。 */
static int read_svc_ok(const uint8_t *resp, size_t n) {
  const uint8_t *body = NULL;
  size_t body_n = 0;
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int a0 = 0, a1 = 0;
  if (confirmed_svc_body(resp, n, IEC_MMS_READ, &body, &body_n) != 0) return -1;
  rd.p = body;
  rd.n = body_n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA0) {
      if (a0) return -1;
      a0 = 1;
    } else if (tag == 0xA1) {
      if (a1) return -1;
      a1 = 1;
    } else
      return -1; /* Read 应答只能带变量表或访问结果列表 */
  }
  if (rd.off != rd.n) return -1;
  return (a0 || a1) ? 0 : -1;
}

/* Write 应答服务体：本库把结果放在 0xA0；也收下 ISO 的 0xA1，或直接放 0x80/0x81。
   resp/n 响应。 */
static int write_svc_ok(const uint8_t *resp, size_t n) {
  const uint8_t *body = NULL;
  size_t body_n = 0;
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int list = 0, item = 0;
  if (confirmed_svc_body(resp, n, IEC_MMS_WRITE, &body, &body_n) != 0) return -1;
  rd.p = body;
  rd.n = body_n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA0 || tag == 0xA1) {
      if (list || item) return -1;
      list = 1;
    } else if (tag == 0x80 || tag == 0x81) {
      if (list) return -1;
      item = 1;
    } else
      return -1; /* Write 应答只能带结果列表或写结果 */
  }
  if (rd.off != rd.n) return -1;
  return (list || item) ? 0 : -1;
}

/* GetNameList 的 listOfIdentifier 里只能是可见字符串。
   p/n 服务体。 */
static int names_list_ok(const uint8_t *p, size_t n) {
  IecRd rd, in;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag != 0xA0) continue; /* moreFollows 已由服务体标签检查 */
    in.p = v;
    in.n = l;
    in.off = 0;
    while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
      if (t2 != IEC_ASN_VISIBLE && t2 != IEC_ASN_GRAPHIC) return -1; /* 名单里只能是名字 */
      if (!l2 || !iec_vis_charset_ok(v2, l2)) return -1; /* 名字不能空，且只能 ISO 646 */
    }
    if (in.off != in.n) return -1;
  }
  if (rd.off != rd.n) return -1;
  {
    int nlist = 0;
    IecRd c;
    uint8_t ct;
    const uint8_t *cv;
    size_t cl;
    c.p = p;
    c.n = n;
    c.off = 0;
    while (iec_rd_tlv(&c, &ct, &cv, &cl) == 0)
      if (ct == 0xA0) nlist++;
    if (c.off != c.n || nlist != 1) return -1; /* listOfIdentifier 必须出现一次 */
  }
  return 0;
}

/* FileName 可以是 GraphicString，或 SEQUENCE OF GraphicString。名字不能空，且只能 ISO 646。
   tag/v/l FileName TLV。 */
static int file_name_ok(uint8_t tag, const uint8_t *v, size_t l) {
  IecRd rd;
  uint8_t t2;
  const uint8_t *v2;
  size_t l2;
  int n = 0;
  if (tag == IEC_ASN_VISIBLE || tag == IEC_ASN_GRAPHIC)
    return (l && iec_vis_charset_ok(v, l)) ? 0 : -1;
  if (tag != 0x30) return -1;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &t2, &v2, &l2) == 0) {
    if (t2 != IEC_ASN_VISIBLE && t2 != IEC_ASN_GRAPHIC) return -1;
    if (!l2 || !iec_vis_charset_ok(v2, l2)) return -1;
    n++;
  }
  if (rd.off != rd.n || n < 1) return -1;
  return 0;
}

/* FileAttributes 必须带一次 sizeOfFile 0x80。lastModified 0x81 可选。
   v/l FileAttributes SEQUENCE 内容。 */
static int file_attr_has_size(const uint8_t *v, size_t l) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t ln;
  int got_sz = 0, got_mt = 0;
  uint32_t sz = 0;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &val, &ln) == 0) {
    if (tag == 0x80) {
      if (got_sz) return -1;
      if (iec_rd_uint(val, ln, &sz) != 0) return -1;
      got_sz = 1;
    } else if (tag == 0x81) {
      if (got_mt) return -1;
      if (ln < 14) return -1; /* lastModified 必须是 GeneralizedTime */
      got_mt = 1;
    } else
      return -1; /* FileAttributes 只能带 size 和 lastModified */
  }
  if (rd.off != rd.n || !got_sz) return -1;
  return 0;
}

/* 文件目录 listOfDirectoryEntry 里只能是 DirectoryEntry SEQUENCE。
   每条必须带 FileName 和 FileAttributes。
   p/n 服务体。 */
static int file_dir_list_ok(const uint8_t *p, size_t n) {
  IecRd rd, in;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag != 0xA0) continue;
    in.p = v;
    in.n = l;
    in.off = 0;
    while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
      IecRd ent;
      uint8_t t3;
      const uint8_t *v3;
      size_t l3;
      int saw_fn = 0, saw_attr = 0;
      if (t2 != 0x30) return -1; /* 文件目录条目必须是 SEQUENCE */
      ent.p = v2;
      ent.n = l2;
      ent.off = 0;
      while (iec_rd_tlv(&ent, &t3, &v3, &l3) == 0) {
        if (!saw_fn && (t3 == 0x30 || t3 == IEC_ASN_VISIBLE || t3 == IEC_ASN_GRAPHIC)) {
          if (file_name_ok(t3, v3, l3) != 0) return -1;
          saw_fn = 1; /* FileName */
        } else if (saw_fn && t3 == 0x30) {
          if (file_attr_has_size(v3, l3) != 0) return -1; /* FileAttributes 必须带 sizeOfFile */
          saw_attr = 1;
        } else
          return -1; /* DirectoryEntry 只能带文件名和 FileAttributes */
      }
      if (ent.off != ent.n || !saw_fn || !saw_attr) return -1;
    }
    if (in.off != in.n) return -1;
  }
  if (rd.off != rd.n) return -1;
  if (cli_count_tag(p, n, 0xA0) != 1) return -1; /* listOfDirectoryEntry 必须出现一次 */
  return 0;
}

/* 数据集目录 listOfVariable 里只能是 SEQUENCE。
   每条必须带 ObjectName；域特定名字必须成对。
   p/n 服务体。 */
static int dsdir_list_ok(const uint8_t *p, size_t n) {
  IecRd rd, in;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag != 0xA1) continue; /* mmsDeletable 另查 */
    in.p = v;
    in.n = l;
    in.off = 0;
    while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
      IecRd seq, name, dom;
      uint8_t t3, t4, t5;
      const uint8_t *v3, *v4, *v5;
      size_t l3, l4, l5;
      int nvis = 0, saw_name = 0;
      if (t2 != 0x30) return -1; /* 数据集成员必须是 SEQUENCE */
      seq.p = v2;
      seq.n = l2;
      seq.off = 0;
      while (iec_rd_tlv(&seq, &t3, &v3, &l3) == 0) {
        if (t3 != 0xA0) return -1; /* 成员 SEQUENCE 只能带 ObjectName */
        if (saw_name) return -1;
        saw_name = 1;
        name.p = v3;
        name.n = l3;
        name.off = 0;
        if (iec_rd_tlv(&name, &t4, &v4, &l4) != 0) return -1;
        if (t4 == 0xA1) {
          if (name.off != name.n) return -1;
          dom.p = v4;
          dom.n = l4;
          dom.off = 0;
          while (iec_rd_tlv(&dom, &t5, &v5, &l5) == 0) {
            if (t5 != IEC_ASN_VISIBLE && t5 != IEC_ASN_GRAPHIC) return -1;
            if (!l5 || !iec_vis_charset_ok(v5, l5)) return -1;
            nvis++;
          }
          if (dom.off != dom.n || nvis != 2) return -1; /* 域名和成员名必须成对 */
        } else if (t4 == 0x80) {
          if (name.off != name.n || !l4 || !iec_vis_charset_ok(v4, l4)) return -1;
        } else
          return -1; /* ObjectName 只能是域特定或 VMD 特定 */
      }
      if (seq.off != seq.n || !saw_name) return -1;
    }
    if (in.off != in.n) return -1;
  }
  if (rd.off != rd.n) return -1;
  if (cli_count_tag(p, n, 0xA1) != 1) return -1; /* listOfVariable 必须出现一次 */
  if (cli_count_tag(p, n, 0x80) > 1) return -1; /* mmsDeletable 最多一次 */
  return 0;
}

/* ConfirmedError 的类/码映到 IEC_ERR_*。PDU 后面不能剩半截。 */
static int confirmed_to_err(const uint8_t *resp, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t cls = 0, code = 0;
  int got = 0, got_inv = 0, got_mod = 0, got_se = 0;
  int got_ac = 0, got_ad = 0, got_ss = 0;
  if (!resp || n < 2) return IEC_ERR_NOT_FOUND;
  rd.p = resp;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) return IEC_ERR_NOT_FOUND;
  if (tag != IEC_MMS_PDU_CONFIRMED_ERR) return IEC_ERR_NOT_FOUND;
  if (rd.off != rd.n) return IEC_ERR_PARSE; /* ConfirmedError 后面不能剩半截 */
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x02) {
      uint32_t inv = 0;
      if (got_inv || iec_rd_uint(v, l, &inv) != 0) return IEC_ERR_PARSE; /* invokeID 只能出现一次 */
      got_inv = 1;
    } else if (tag == 0x05) {
      if (got_mod) return IEC_ERR_PARSE; /* modifierPosition 只能出现一次 */
      got_mod = 1;
    } else if (tag == 0x30 || (tag & 0x20)) {
      IecRd se;
      if (got_se) return IEC_ERR_PARSE; /* serviceError 只能出现一次 */
      got_se = 1;
      se.p = v;
      se.n = l;
      se.off = 0;
      while (iec_rd_tlv(&se, &tag, &v, &l) == 0) {
        if (!got && (tag & 0xE0) == 0x80) {
          cls = (uint32_t)(tag & 0x1Fu);
          if (iec_rd_uint(v, l, &code) != 0) return IEC_ERR_PARSE;
          got = 1;
        } else if (got && (tag == 0x81 || tag == 0x82 || tag == 0x83 || tag == 0xA3)) {
          int *slot = (tag == 0x81) ? &got_ac : (tag == 0x82) ? &got_ad : &got_ss;
          if (*slot) return IEC_ERR_PARSE; /* additionalCode / Description / serviceSpecific 各只能一次 */
          *slot = 1;
        } else
          return IEC_ERR_PARSE; /* serviceError 里不认识的标签失败 */
      }
      if (se.off != se.n) return IEC_ERR_PARSE;
    } else
      return IEC_ERR_PARSE; /* ConfirmedError 里不认识的标签失败 */
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  if (!got_inv || !got) return IEC_ERR_NOT_FOUND; /* ConfirmedError 必须带 invokeID 和 errorClass */
  if (cls == IEC_MMS_ERR_ACCESS) {
    if (code == IEC_MMS_ACCESS_OBJ_NON_EXISTENT || code == 2) return IEC_ERR_NOT_FOUND;
    if (code == IEC_MMS_ACCESS_DENIED) return IEC_ERR_REJECT;
    return IEC_ERR;
  }
  if (cls == IEC_MMS_ERR_DEFINITION) {
    if (code == IEC_MMS_DEF_OBJ_UNDEFINED) return IEC_ERR_NOT_FOUND;
    if (code == IEC_MMS_DEF_OBJ_EXISTS) return IEC_ERR_STATE;
    if (code == IEC_MMS_DEF_INVALID_ADDRESS) return IEC_ERR_PARSE;
    return IEC_ERR;
  }
  if (cls == IEC_MMS_ERR_RESOURCE) return IEC_ERR_NOMEM;
  if (cls == IEC_MMS_ERR_SERVICE) {
    if (code == IEC_MMS_SVC_STATE_CONFLICT) return IEC_ERR_STATE;
    return IEC_ERR;
  }
  if (cls == IEC_MMS_ERR_FILE) {
    if (code == IEC_MMS_FILE_NON_EXISTENT) return IEC_ERR_NOT_FOUND;
    if (code == IEC_MMS_FILE_DUPLICATE || code == IEC_MMS_FILE_BUSY) return IEC_ERR_STATE;
    if (code == IEC_MMS_FILE_NO_SPACE) return IEC_ERR_NOMEM;
    if (code == IEC_MMS_FILE_SYNTAX || code == IEC_MMS_FILE_POSITION) return IEC_ERR_ARG;
    if (code == IEC_MMS_FILE_DENIED) return IEC_ERR_REJECT;
    return IEC_ERR;
  }
  return IEC_ERR;
}

