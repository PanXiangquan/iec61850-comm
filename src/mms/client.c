/* MMS 客户端。关联、读、写、名字列表和信息报告。收发在 port.c。 */
#include "comm/model.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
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
#define OSFD(fd) ((SOCKET)(fd))
#else
#define OSFD(fd) ((int)(fd))
#endif

struct IecClient {
  IecSock fd;          /* TCP 套接字，未连接为 IEC_SOCK_NONE */
  IecTls *tls;         /* 非空则 TPKT 走 62351-3 TLS */
  int open;            /* 非 0 表示已完成 MMS 关联 */
  uint32_t invoke;     /* 下一请求的 invokeID */
  char err[IEC_MMS_ITEM_MAX];       /* 最近一次错误文本 */
  char names[IEC_MMS_RX_CAP]; /* GetNameList 缓存，须能装下完整名字表 */
  int name_count;      /* names 里的条目数 */
  uint8_t note[IEC_MMS_RX_CAP]; /* 写响应前面的信息报告 */
  size_t note_len;     /* note 有效长度 */
  uint8_t *rpt[32];    /* 确认请求期间收到的报告，留给 read_report */
  size_t rpt_n[32];
  int nrpt;
  uint32_t max_pdu;    /* 关联协商的 localDetailCalling */
  uint32_t outstanding; /* 关联协商的 maxServOutstandingCalling */
  uint32_t inflight;     /* 已发出尚未等到响应的确认请求数 */
  uint32_t pend[IEC_MMS_OUTSTANDING_MAX]; /* post_read 尚未等到的 invokeID */
  int npend;             /* pend 有效个数 */
  IecOsiAddr osi;      /* TSEL/SSEL/PSEL/AP-Title/口令 */
  IecBlob *files;      /* 供对端 ObtainFile 来拉 */
  int nfile;
  IecFrsm *frsm;   /* 对端来拉文件时的打开句柄 */
  int nfrsm;
  int frsm_seq;
  int ka_idle;
  int ka_intvl;
  int ka_cnt;
  int edition; /* IEC_EDITION_*，0 表示兼容档 */
};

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

static int journal_entry_id(const uint8_t *v, size_t l, uint8_t id[8], size_t *idn);
static int type_desc_ok(uint8_t tag, const uint8_t *v, size_t l);
static int file_name_ok(uint8_t tag, const uint8_t *v, size_t l);
static int file_attr_has_size(const uint8_t *v, size_t l);
static int cli_is_report_pdu(const uint8_t *p, size_t n);
static void cli_rpt_clear(IecClient *c);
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

/* 在一段访问结果里找 0x80 DataAccessError。成功 Data 的原语标签不当失败码。 */
static int access_result_walk(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  if (!p || n == 0) return IEC_OK;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      uint32_t da = 0;
      if (iec_rd_uint(v, l, &da) != 0) return IEC_ERR_PARSE;
      return da_to_err(da);
    }
    if (tag & 0x20) {
      int er = access_result_walk(v, l);
      if (er != IEC_OK) return er;
    }
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读/写确认应答只在 Read/Write 服务体里找 DataAccessError，不把整帧第一个 0x80 当失败码。 */
static int access_result_err(const uint8_t *p, size_t n) {
  const uint8_t *body = NULL;
  size_t body_n = 0;
  if (!p || n == 0) return IEC_OK;
  if (confirmed_svc_body(p, n, IEC_MMS_READ, &body, &body_n) == 0) return access_result_walk(body, body_n);
  if (confirmed_svc_body(p, n, IEC_MMS_WRITE, &body, &body_n) == 0) return access_result_walk(body, body_n);
  return IEC_ERR_PARSE; /* 不是 Read/Write 确认应答 */
}

/* Reject 里取出 originalInvokeID。没有该字段时 *got 为 0。
   p/n Reject PDU；inv 写出；got 见过则置 1。 */
static int cli_reject_invoke(const uint8_t *p, size_t n, uint32_t *inv, int *got) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int saw_id = 0, saw_rsn = 0;
  if (got) *got = 0;
  if (!p || n < 2) return -1;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_REJECT) return -1;
  if (rd.off != rd.n) return -1;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80 || tag == 0x02) {
      if (saw_id) return -1; /* originalInvokeID 只能出现一次 */
      if (!inv || iec_rd_uint(v, l, inv) != 0) return -1;
      saw_id = 1;
    } else if (tag == 0x81 || (tag & 0xE0) == 0x80) {
      if (saw_rsn) return -1; /* rejectReason 只能出现一次 */
      saw_rsn = 1;
    } else
      return -1; /* Reject 里不认识的标签失败 */
  }
  if (rd.off != rd.n || !saw_rsn) return -1; /* Reject 必须带原因 */
  if (got) *got = saw_id;
  return 0;
}

/* 确认/Cancel 应答必须带回本次请求的 invokeID。Conclude 没有调用号，放过。
   req/rn 请求；resp/sn 应答。 */
static int cli_match_invoke(const uint8_t *req, size_t rn, const uint8_t *resp, size_t sn) {
  uint8_t rt = 0, st = 0;
  uint32_t ri = 0, si = 0;
  int got = 0;
  if (!req || rn < 2 || !resp || sn < 2) return 0;
  if (iec_mms_pdu_info(req, rn, &rt, &ri) != 0) return 0;
  if (rt != IEC_MMS_PDU_CONFIRMED_REQ && rt != IEC_MMS_PDU_CANCEL_REQ && rt != IEC_MMS_PDU_CANCEL_REQ_U) return 0;
  st = resp[0];
  if (st == IEC_MMS_PDU_REJECT) {
    if (cli_reject_invoke(resp, sn, &si, &got) != 0) return IEC_ERR_PARSE;
    if (got && si != ri) return IEC_ERR_PARSE; /* Reject 必须对上本次 invoke */
    return 0;
  }
  if (st != IEC_MMS_PDU_CONFIRMED_RESP && st != IEC_MMS_PDU_CONFIRMED_ERR && st != IEC_MMS_PDU_CANCEL_RESP &&
      st != IEC_MMS_PDU_CANCEL_RESP_U && st != IEC_MMS_PDU_CANCEL_ERR)
    return 0;
  if (iec_mms_pdu_info(resp, sn, NULL, &si) != 0) return IEC_ERR_PARSE;
  if (si != ri) return IEC_ERR_PARSE; /* 确认应答 invokeID 必须对上本次请求 */
  return 0;
}

/* 记下 post_read 发出的 invokeID。 */
static void cli_pend_add(IecClient *c, uint32_t inv) {
  if (!c || c->npend >= IEC_MMS_OUTSTANDING_MAX) return;
  c->pend[c->npend++] = inv;
}

/* wait_mms 的应答必须对上尚未完成的 post_read。对上则摘掉。 */
static int cli_pend_take(IecClient *c, uint32_t inv) {
  int i;
  if (!c) return -1;
  for (i = 0; i < c->npend; i++) {
    if (c->pend[i] == inv) {
      c->pend[i] = c->pend[c->npend - 1];
      c->npend--;
      return 0;
    }
  }
  return -1;
}

/* 确认错误或拒识。后面加 PDU 只改这里。
   resp 响应缓冲；n 长度或个数。 */
static int mms_resp_err(const uint8_t *resp, size_t n) {
  if (n > 0 && resp[0] == IEC_MMS_PDU_CONFIRMED_ERR) return confirmed_to_err(resp, n);
  if (n > 0 && resp[0] == IEC_MMS_PDU_REJECT) {
    uint32_t dummy = 0;
    int got = 0;
    if (!ber_complete(resp, n) || cli_reject_invoke(resp, n, &dummy, &got) != 0) return IEC_ERR_PARSE; /* Reject 后面不能剩半截，且必须带原因 */
    return IEC_ERR_REJECT;
  }
  if (n > 0 && resp[0] == IEC_MMS_PDU_CANCEL_ERR) {
    if (!ber_complete(resp, n)) return IEC_ERR_PARSE; /* Cancel-Error 后面不能剩半截 */
    return IEC_ERR_STATE;
  }
  return IEC_OK;
}

/* 跟 continueAfter 拉完 GetNameList。
   client 客户端句柄；domain MMS 域名；obj_class GetNameList 对象类；buf 多行名字缓冲；cap 容量；count 写出条数，可空。 */
static int pull_names(IecClient *client, const char *domain, int obj_class, char *buf, size_t cap, int *count);
/* 从读响应取出访问结果列表。
   p/n 响应；dst/cap 装 MMS Data；out_len 写出长度，可空。 */
static int take_read_list(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *out_len);
/* 访问结果条数必须等于 want；want 为 0 时至少一条。 */
static int take_read_list_n(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *out_len, int want);
/* 发出写请求，访问错误按失败返回。nwant 为 0 时至少一条结果。
   client 客户端句柄；req 已编码请求，用完释放；nwant 期望结果条数。 */
static int submit_write_n(IecClient *client, IecBuf *req, int nwant);
/* 发出写请求。单变量写的结果只能有一条。
   client 客户端句柄；req 已编码请求，用完释放。 */
static int submit_write(IecClient *client, IecBuf *req);

/* 域名和对象名不能空，且必须是 ISO 646 可打印。空指针算失败。 */
static int cli_obj_ok(const char *domain, const char *item) {
  if (!domain || !item || !domain[0] || !item[0]) return 0;
  return iec_vis_charset_ok((const uint8_t *)domain, strlen(domain)) &&
         iec_vis_charset_ok((const uint8_t *)item, strlen(item));
}



/* 收齐一条 COTP DT TSDU（可分段），写出里面的会话字节。
   c 本对象；ses/cap 会话缓冲；ses_n 写出长度。 */
static int cli_recv_ses(IecClient *c, uint8_t *ses, size_t cap, size_t *ses_n) {
  size_t used = 0;
  if (!c || !ses || !ses_n) return IEC_ERR_ARG;
  *ses_n = 0;
  for (;;) {
    uint8_t buf[IEC_MMS_RX_CAP];
    size_t got = 0;
    const uint8_t *user = NULL;
    size_t un = 0;
    int eot = 0;
    if (cli_recv(c, buf, sizeof(buf), &got) != 0) return IEC_ERR_IO;
    if (got >= 6 && buf[5] == IEC_COTP_DR) {
      iec_client_close(c);
      if (iec_osi_dr_ok(buf + 4, got - 4) != 0) return IEC_ERR_PARSE; /* COTP 断开 LI 必须刚好覆盖本 TPDU */
      return IEC_ERR_IO; /* 对端 COTP 断开 */
    }
    if (got < 7 || iec_cotp_dt_split(buf + 4, got - 4, &user, &un, &eot) != 0) return IEC_ERR_PARSE;
    if (used + un > cap) return IEC_ERR_ARG;
    if (un) memcpy(ses + used, user, un);
    used += un;
    if (eot) break;
  }
  *ses_n = used;
  return IEC_OK;
}

/* 读一个 TPKT，抽出里面的 MMS。
   c 本对象；resp 响应缓冲；cap 缓冲容量；resp_len 响应长度，可空。 */
static int pull_mms(IecClient *c, uint8_t *resp, size_t cap, size_t *resp_len) {
  uint8_t ses[IEC_MMS_RX_CAP];
  size_t ses_n = 0;
  int si = 0;
  const uint8_t *user = NULL;
  size_t user_len = 0;
  const uint8_t *out = NULL;
  size_t out_len = 0;
  {
    int rc = cli_recv_ses(c, ses, sizeof(ses), &ses_n);
    if (rc != IEC_OK) {
      set_err(c, rc == IEC_ERR_IO ? "recv failed" : "cotp dt failed");
      return rc;
    }
  }
  if (iec_osi_parse_spdu(ses, ses_n, &si, &user, &user_len) != 0) {
    set_err(c, "session parse failed");
    return IEC_ERR_PARSE;
  }
  if (si == IEC_SES_ABORT || si == IEC_SES_REFUSE) {
    set_err(c, "association aborted");
    iec_client_close(c);
    return IEC_ERR_IO; /* 关联后对端 Abort/Refuse 必须断开 */
  }
  if (!user || si != 1) {
    set_err(c, "session parse failed");
    return IEC_ERR_PARSE; /* 关联后只能收会话数据传送 SI=1 */
  }
  if (iec_osi_extract_mms_data(user, user_len, &out, &out_len) != 0) {
    set_err(c, "mms extract failed");
    return IEC_ERR_PARSE; /* 关联后数据传送必须是上下文 3 的一条 MMS */
  }
  if (out_len > cap) return IEC_ERR_ARG;
  if (c->max_pdu && out_len > c->max_pdu) {
    set_err(c, "mms pdu too large");
    return IEC_ERR_PARSE; /* 对端超过协商 PDU */
  }
  memcpy(resp, out, out_len);
  if (resp_len) *resp_len = out_len;
  return IEC_OK;
}

/* 客户端当文件服务端时，用 ConfirmedError 回文件类错误，不断开本端正在等的请求。 */
static int cli_file_err(IecBuf *ans, uint32_t invoke, uint32_t code) {
  return iec_mms_confirmed_error(ans, invoke, IEC_MMS_ERR_FILE, code);
}

/* 句柄编号回绕后跳过 0 和仍打开的号。 */
static int cli_frsm_id_busy(const IecClient *c, int32_t id) {
  int i;
  if (!c || !id) return 1;
  for (i = 0; i < c->nfrsm; i++)
    if (c->frsm[i].id == id) return 1;
  return 0;
}

/* 对端 FileOpen/Read/Close：本客户端当文件服务端。
   c；req/n 确认请求；ans 确认响应。能处理返回 0。 */
static int client_file_answer(IecClient *c, const uint8_t *req, size_t n, IecBuf *ans) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t invoke = 0, svc = 0;
  const uint8_t *body;
  size_t body_n;
  rd.p = req;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_CONFIRMED_REQ) return -1;
  if (rd.off != rd.n) return -1;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_ASN_INTEGER) return -1;
  if (iec_rd_uint(v, l, &invoke) != 0) return -1;
  if (iec_rd_svc(&rd, &svc, &body, &body_n) != 0) return -1;
  if (rd.off != rd.n) return -1;
  if (svc == IEC_MMS_FILE_OPEN) {
    char name[IEC_MMS_ITEM_MAX];
    int idx = -1;
    uint32_t pos = 0;
    IecRd fr;
    uint8_t ft;
    const uint8_t *fv;
    size_t fl;
    name[0] = 0;
    {
      static const uint8_t ok[] = {0xA0, 0x81};
      if (cli_tags_only(body, body_n, ok, 2) != 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX); /* FileOpen 只能带文件名和起始位置 */
      if (cli_count_tag(body, body_n, 0xA0) != 1) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX); /* 文件名只能出现一次 */
      if (cli_count_tag(body, body_n, 0x81) > 1) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX); /* initialPosition 只能出现一次 */
    }
    if (iec_mms_take_filename(body, body_n, name, sizeof(name)) != 0 || !name[0])
      return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX);
    fr.p = body;
    fr.n = body_n;
    fr.off = 0;
    while (iec_rd_tlv(&fr, &ft, &fv, &fl) == 0) {
      if (ft == 0x81 && iec_rd_uint(fv, fl, &pos) != 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX);
    }
    if (fr.off != fr.n) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX);
    idx = iec_blob_index(c->files, c->nfile, name);
    if (idx < 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_NON_EXISTENT);
    if (pos > c->files[idx].len) return cli_file_err(ans, invoke, IEC_MMS_FILE_POSITION); /* 起始位置不能超过文件长度 */
    {
      int slot = -1, i, try;
      IecFrsm *p;
      for (i = 0; i < c->nfrsm; i++)
        if (c->frsm[i].id == 0) {
          slot = i;
          break;
        }
      if (slot < 0) {
        if (c->nfrsm >= IEC_FRSM_MAX)
          return iec_mms_confirmed_error(ans, invoke, IEC_MMS_ERR_RESOURCE, IEC_MMS_RES_CAPABILITY);
        p = (IecFrsm *)realloc(c->frsm, (size_t)(c->nfrsm + 1) * sizeof(IecFrsm));
        if (!p) return iec_mms_confirmed_error(ans, invoke, IEC_MMS_ERR_RESOURCE, IEC_MMS_RES_MEMORY);
        c->frsm = p;
        slot = c->nfrsm++;
        memset(&c->frsm[slot], 0, sizeof(IecFrsm));
      }
      c->frsm_seq = c->frsm_seq ? c->frsm_seq + 1 : 1;
      for (try = 0; try < IEC_FRSM_MAX + 2; try++) {
        if (!cli_frsm_id_busy(c, c->frsm_seq)) break;
        c->frsm_seq++;
        if (!c->frsm_seq) c->frsm_seq = 1;
      }
      c->frsm[slot].id = c->frsm_seq;
      c->frsm[slot].idx = idx;
      c->frsm[slot].off = pos;
      iec_mms_file_open_resp(ans, invoke, c->frsm[slot].id, c->files[idx].len);
    }
    return 0;
  }
  if (svc == IEC_MMS_FILE_READ) {
    int32_t frsm = 0;
    size_t take;
    int more;
    IecBlob *f;
    int slot = -1, i;
    if (cli_frsm_id(body, body_n, &frsm) != 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX); /* FileRead 必须是带 INTEGER 标签的 frsmID */
    for (i = 0; i < c->nfrsm; i++)
      if (c->frsm[i].id == frsm) slot = i;
    if (slot < 0 || c->frsm[slot].idx < 0 || c->frsm[slot].idx >= c->nfile)
      return cli_file_err(ans, invoke, IEC_MMS_FILE_POSITION);
    f = &c->files[c->frsm[slot].idx];
    take = iec_file_next_chunk(f->len, c->frsm[slot].off, &more);
    iec_mms_file_read_resp(ans, invoke, f->data + c->frsm[slot].off, take, more);
    c->frsm[slot].off += take;
    return 0;
  }
  if (svc == IEC_MMS_FILE_CLOSE) {
    int32_t frsm = 0;
    int i, slot = -1;
    if (cli_frsm_id(body, body_n, &frsm) != 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_SYNTAX); /* FileClose 必须是带 INTEGER 标签的 frsmID */
    for (i = 0; i < c->nfrsm; i++)
      if (c->frsm[i].id == frsm) slot = i;
    if (slot < 0) return cli_file_err(ans, invoke, IEC_MMS_FILE_POSITION); /* 未打开的句柄不能关 */
    c->frsm[slot].id = 0;
    iec_mms_confirmed_high_ok(ans, invoke, IEC_MMS_FILE_CLOSE);
    return 0;
  }
  return -1;
}

/* 对端来拉文件时先回 FileOpen/Read/Close，再继续等本端真正要的 PDU。
   c；resp/cap/resp_len 刚收到的 MMS，若是确认请求会改成下一条。 */
static int cli_serve_file_reqs(IecClient *c, uint8_t *resp, size_t cap, size_t *resp_len) {
  while (resp && resp_len && *resp_len > 0 && resp[0] == IEC_MMS_PDU_CONFIRMED_REQ) {
    IecBuf ans, dt;
    int rc;
    memset(&ans, 0, sizeof(ans));
    if (client_file_answer(c, resp, *resp_len, &ans) != 0) {
      iec_buf_free(&ans);
      return IEC_ERR_PARSE;
    }
    if (c->max_pdu && ans.len > c->max_pdu) {
      iec_buf_free(&ans);
      set_err(c, "mms pdu too large");
      return IEC_ERR_ARG;
    }
    memset(&dt, 0, sizeof(dt));
    iec_osi_data(&dt, ans.data, ans.len);
    iec_buf_free(&ans);
    if (cli_send(c, dt.data, dt.len) != 0) {
      iec_buf_free(&dt);
      return IEC_ERR_IO;
    }
    iec_buf_free(&dt);
    rc = pull_mms(c, resp, cap, resp_len);
    if (rc != IEC_OK) return rc;
  }
  return IEC_OK;
}

/* InformationReport 且变量表名在前，才是报告；变量表在前的是 LastApplError / CommandTermination。
   p/n 未确认 PDU。 */
static int cli_is_report_pdu(const uint8_t *p, size_t n) {
  IecRd rd, in;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  uint8_t first = 0;
  if (!p || n < 2 || p[0] != 0xA3) return 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0xA3 || rd.off != rd.n) return 0;
  in.p = v;
  in.n = l;
  in.off = 0;
  if (iec_rd_tlv(&in, &tag, &v, &l) != 0 || tag != 0xA0) return 0;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &t2, &v2, &l2) == 0) {
    if (!first) first = t2;
  }
  return first == 0xA1;
}

/* 丢掉尚未读走的报告。
   c 客户端。 */
static void cli_rpt_clear(IecClient *c) {
  int i;
  if (!c) return;
  for (i = 0; i < c->nrpt; i++) {
    free(c->rpt[i]);
    c->rpt[i] = NULL;
    c->rpt_n[i] = 0;
  }
  c->nrpt = 0;
}

/* 确认请求期间收到的 0xA3：报告进队列，控制通知进 note。
   c 客户端；p/n 未确认 PDU。 */
static int cli_stash_a3(IecClient *c, const uint8_t *p, size_t n) {
  uint8_t *cp;
  if (!c || !p || !n) return -1;
  if (!cli_is_report_pdu(p, n)) {
    c->note_len = n < sizeof(c->note) ? n : sizeof(c->note);
    memcpy(c->note, p, c->note_len);
    return 0;
  }
  if (c->nrpt >= 32) { /* 队列满时丢掉最旧一条，避免确认读写被报告堵住 */
    free(c->rpt[0]);
    memmove(&c->rpt[0], &c->rpt[1], (size_t)(c->nrpt - 1) * sizeof(c->rpt[0]));
    memmove(&c->rpt_n[0], &c->rpt_n[1], (size_t)(c->nrpt - 1) * sizeof(c->rpt_n[0]));
    c->nrpt--;
  }
  cp = (uint8_t *)malloc(n);
  if (!cp) return -1;
  memcpy(cp, p, n);
  c->rpt[c->nrpt] = cp;
  c->rpt_n[c->nrpt] = n;
  c->nrpt++;
  return 0;
}

/* 发出一条 MMS 并取回响应里的 MMS。
   c 本对象；mms MMS PDU；n 长度或个数；resp 响应缓冲；cap 缓冲容量；resp_len 响应长度，可空。 */
static int roundtrip(IecClient *c, const uint8_t *mms, size_t n, uint8_t *resp, size_t cap, size_t *resp_len) {
  IecBuf dt;
  int rc;
  if (c && c->max_pdu && n > c->max_pdu) {
    set_err(c, "mms pdu too large");
    return IEC_ERR_ARG; /* 本端请求也不能超过协商 PDU */
  }
  memset(&dt, 0, sizeof(dt));
  iec_osi_data(&dt, mms, n);
  if (cli_send(c, dt.data, dt.len) != 0) {
    iec_buf_free(&dt);
    set_err(c, "send failed");
    return IEC_ERR_IO;
  }
  iec_buf_free(&dt);
  rc = pull_mms(c, resp, cap, resp_len);
  if (rc != IEC_OK) return rc;
  rc = cli_serve_file_reqs(c, resp, cap, resp_len);
  if (rc != IEC_OK) return rc;
  /* 控制失败：LastApplError 在确认响应前面。增强成功：CommandTermination 在写响应后面。
     报告 InformationReport 不能塞进 note，否则随后的确认读会把它吃掉。 */
  {
    int saw_a3 = 0;
    while (resp && resp_len && *resp_len > 0 && resp[0] == 0xA3) {
      saw_a3 = 1;
      if (cli_stash_a3(c, resp, *resp_len) != 0) return IEC_ERR_NOMEM;
      {
        int rc = pull_mms(c, resp, cap, resp_len);
        if (rc != IEC_OK) return rc;
        rc = cli_serve_file_reqs(c, resp, cap, resp_len); /* LastApplError 后面也可能夹着 FileOpen */
        if (rc != IEC_OK) return rc;
      }
    }
    if (!saw_a3) {
    int want_term = 0;
    size_t k;
    c->note_len = 0;
    for (k = 0; mms && k + 4 < n; k++)
      if (mms[k] == '$' && mms[k + 1] == 'C' && mms[k + 2] == 'O' && mms[k + 3] == '$') {
        want_term = 1;
        break;
      }
    if (want_term && resp && resp_len && *resp_len > 0 && resp[0] == IEC_MMS_PDU_CONFIRMED_RESP &&
        c->fd != IEC_SOCK_NONE) {
      fd_set r;
      struct timeval tv;
      int ready;
      FD_ZERO(&r);
      FD_SET(OSFD(c->fd), &r);
      tv.tv_sec = 0;
      tv.tv_usec = 50000; /* 等服务端把 CommandTermination 紧跟写响应发出 */
      ready = select((int)c->fd + 1, &r, NULL, NULL, &tv);
      if (ready > 0 && FD_ISSET(OSFD(c->fd), &r)) {
        uint8_t extra[IEC_MMS_RX_CAP];
        size_t en = 0;
        if (pull_mms(c, extra, sizeof(extra), &en) == IEC_OK && en > 0) {
          if (cli_serve_file_reqs(c, extra, sizeof(extra), &en) != 0) return IEC_ERR_PARSE;
          if (en > 0 && extra[0] == 0xA3) {
            if (cli_stash_a3(c, extra, en) != 0) return IEC_ERR_NOMEM;
          }
        }
      }
    }
    }
  }
  {
    int ir = cli_match_invoke(mms, n, resp, (resp && resp_len) ? *resp_len : 0);
    if (ir != IEC_OK) {
      set_err(c, "mms invoke mismatch");
      return ir;
    }
  }
  if (resp && resp_len && *resp_len > 0 && resp[0] == 0xA4) {
    set_err(c, "mms reject");
    return IEC_ERR_REJECT;
  }
  return IEC_OK;
}

/* 创建客户端。 */
IecClient *iec_client_create(void) {
  IecClient *c;
  if (iec_port_wsa() != 0) return NULL;
  c = (IecClient *)calloc(1, sizeof(IecClient));
  if (!c) return NULL;
  c->fd = IEC_SOCK_NONE;
  c->invoke = 1;
  c->ka_idle = IEC_KA_IDLE;
  c->ka_intvl = IEC_KA_INTVL;
  c->ka_cnt = IEC_KA_CNT;
  iec_osi_addr_default(&c->osi);
  c->edition = IEC_EDITION_LATEST; /* 无对端信息时用最新档；Ed1 装置须显式 set_edition */
  return c;
}

/* 对端版本档。缺省最新档 Ed2.2。compat(0) 仍表示可选属性能读就读。
   client 客户端；edition IEC_EDITION_*。 */
int iec_client_set_edition(IecClient *client, int edition) {
  if (!client) return IEC_ERR_ARG;
  if (edition != IEC_EDITION_UNKNOWN && edition != IEC_EDITION_1 && edition != IEC_EDITION_2 &&
      edition != IEC_EDITION_2_1 && edition != IEC_EDITION_2_2)
    return IEC_ERR_ARG;
  client->edition = edition;
  return IEC_OK;
}

int iec_client_set_edition_name(IecClient *client, const char *name) {
  int ed;
  if (!client || !name) return IEC_ERR_ARG;
  ed = iec_edition_from_name(name);
  if (ed < 0) return IEC_ERR_ARG;
  client->edition = ed;
  return IEC_OK;
}

int iec_client_edition(const IecClient *client) {
  return client ? client->edition : 0;
}

const char *iec_client_edition_name(const IecClient *client) {
  return iec_edition_name(client ? client->edition : 0);
}

/* 对端版本档是否具备 feat。compat（0）视为全开。 */
int iec_client_edition_has(const IecClient *client, int feat) {
  int ed = client ? client->edition : 0;
  if (ed == IEC_EDITION_UNKNOWN) return 1;
  return iec_edition_has(ed, feat);
}

/* 关闭连接，不释放客户端对象。
   client 客户端句柄。 */
void iec_client_close(IecClient *client) {
  if (!client) return;
  iec_tls_free(client->tls);
  client->tls = NULL;
  iec_sock_close(client->fd);
  client->fd = IEC_SOCK_NONE;
  client->open = 0;
  client->npend = 0;
  client->inflight = 0;
  cli_rpt_clear(client);
  {
    int i;
    for (i = 0; i < client->nfrsm; i++) client->frsm[i].id = 0; /* 关联断了关掉对端来拉的文件句柄 */
  }
}

/* 关闭并释放客户端。
   client 客户端句柄。 */
void iec_client_destroy(IecClient *client) {
  int i;
  if (!client) return;
  iec_client_close(client);
  for (i = 0; i < client->nfile; i++) {
    free(client->files[i].name);
    free(client->files[i].data);
  }
  free(client->files);
  free(client->frsm);
  free(client);
}

/* ACSE 口令，写入随后 AARQ。空串表示不认证。
   client 客户端句柄；password 口令，可空。 */
int iec_client_set_password(IecClient *client, const char *password) {
  if (!client) return IEC_ERR_ARG;
  if (password && password[0] && !iec_vis_charset_ok((const uint8_t *)password, strlen(password)))
    return IEC_ERR_ARG; /* ACSE 口令只能 ISO 646 可打印 */
  if (iec_copy_str_fit(client->osi.password, sizeof(client->osi.password), password ? password : "") != 0)
    return IEC_ERR_ARG;
  return IEC_OK;
}

/* 8-1 OSI 选择子。空指针这一项不改。ae_qual 小于 0 表示不发。
   client 客户端；tsel/ssel/psel 十六进制；ap_title 如 1,3,9999,23。 */
int iec_client_set_osi(IecClient *client, const char *tsel, const char *ssel, const char *psel, const char *ap_title,
                       int ae_qual) {
  if (!client) return IEC_ERR_ARG;
  return iec_osi_addr_set(&client->osi, tsel, ssel, psel, ap_title, ae_qual) == 0 ? IEC_OK : IEC_ERR;
}

/* TCP 保活。idle_s 为 0 关闭。已连接则立刻套到套接字上。
   client 客户端；idle_s 空闲秒；interval_s 间隔秒；cnt 探测次数。 */
int iec_client_set_keepalive(IecClient *client, int idle_s, int interval_s, int cnt) {
  if (!client) return IEC_ERR_ARG;
  client->ka_idle = idle_s;
  client->ka_intvl = interval_s;
  client->ka_cnt = cnt;
  if (client->fd != IEC_SOCK_NONE) iec_sock_tune(client->fd, idle_s, interval_s, cnt);
  return IEC_OK;
}

/* 客户端侧文件副本，供对端 ObtainFile 来拉。同名覆盖。
   client 客户端；name 文件名；data/len 内容。 */
int iec_client_file_add(IecClient *client, const char *name, const void *data, size_t len) {
  char *nm;
  int idx;
  if (!client || !name) return IEC_ERR_ARG;
  if (!name[0] || !iec_vis_charset_ok((const uint8_t *)name, strlen(name)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  idx = iec_blob_index(client->files, client->nfile, name);
  if (idx >= 0) return iec_blob_add(&client->files, &client->nfile, client->files[idx].name, data, len);
  nm = (char *)malloc(strlen(name) + 1);
  if (!nm) return IEC_ERR_NOMEM;
  memcpy(nm, name, strlen(name) + 1);
  {
    int rc = iec_blob_add(&client->files, &client->nfile, nm, data, len);
    if (rc != IEC_OK) {
      free(nm);
      return rc;
    }
  }
  return IEC_OK;
}

/* 最近一次错误文本。 */
const char *iec_client_last_error(const IecClient *client) {
  return client ? client->err : "";
}
/* TCP 连上后做 COTP CR 和 MMS Initiate。
   client 客户端句柄；host 只用于日志。 */
static int client_cotp_mms(IecClient *client, const char *host, uint16_t port) {
  IecBuf cr, assoc;
  uint8_t buf[IEC_MMS_RX_CAP];
  size_t got = 0;
  memset(&cr, 0, sizeof(cr));
  iec_osi_cr_build(&cr, 0, 1, &client->osi);
  if (cli_send(client, cr.data, cr.len) != 0) {
    iec_buf_free(&cr);
    set_err(client, "cotp cr send failed");
    return IEC_ERR_IO;
  }
  iec_buf_free(&cr);
  if (cli_recv(client, buf, sizeof(buf), &got) != 0 || got < 7 || iec_osi_cc_ok(buf + 4, got - 4) != 0) {
    set_err(client, "cotp accept failed");
    return IEC_ERR_IO; /* COTP 连接确认 LI 必须刚好覆盖本 TPDU */
  }
  if ((((uint16_t)buf[6] << 8) | buf[7]) != 1) {
    set_err(client, "cotp dst-ref mismatch");
    return IEC_ERR_PARSE; /* CC 目的引用必须对上本端源引用 1 */
  }
  if (iec_osi_cotp_tsel_ok(buf + 4, got - 4, &client->osi) != 0) {
    set_err(client, "cotp tsel mismatch");
    return IEC_ERR_PARSE; /* 连接确认的被叫 TSEL 必须与本端选择子一致 */
  }
  memset(&assoc, 0, sizeof(assoc));
  if (iec_osi_associate_request_addr(&assoc, &client->osi) != 0) {
    set_err(client, "associate encode failed");
    return IEC_ERR;
  }
  if (cli_send(client, assoc.data, assoc.len) != 0) {
    iec_buf_free(&assoc);
    return IEC_ERR_IO;
  }
  iec_buf_free(&assoc);
  {
    int si = 0;
    const uint8_t *user = NULL;
    size_t user_len = 0;
    const uint8_t *mms = NULL;
    size_t mms_len = 0;
    uint32_t pdu = 65000, calling = 5, called = 5;
    uint8_t ses[IEC_MMS_RX_CAP];
    size_t ses_n = 0;
    int srcv = cli_recv_ses(client, ses, sizeof(ses), &ses_n);
    if (srcv != IEC_OK || iec_osi_parse_spdu(ses, ses_n, &si, &user, &user_len) != 0) {
      set_err(client, "associate parse failed");
      return srcv == IEC_ERR_IO ? IEC_ERR_IO : IEC_ERR_PARSE;
    }
    if (si == IEC_SES_ABORT || si == IEC_SES_REFUSE) {
      set_err(client, "associate refused");
      return IEC_ERR_REJECT;
    }
    if (si != IEC_SES_AC) {
      set_err(client, "associate parse failed");
      return IEC_ERR_PARSE; /* 关联应答必须是 ACCEPT SPDU */
    }
    if (iec_osi_ses_cn_ok(ses, ses_n) != 0) {
      set_err(client, "session accept params");
      return IEC_ERR_PARSE; /* ACCEPT 必须带会话版本和用户需求 */
    }
    if (iec_osi_ses_ssel_ok(ses, ses_n, &client->osi) != 0) {
      set_err(client, "session ssel mismatch");
      return IEC_ERR_PARSE; /* 关联应答的被叫 SSEL 必须与本端选择子一致 */
    }
    if (!user || iec_osi_cp_ok(user, user_len) != 0) {
      set_err(client, "associate parse failed");
      return IEC_ERR_PARSE; /* 关联应答用户数据必须是表示层 CPA */
    }
    if (iec_osi_cp_psel_ok(user, user_len, &client->osi) != 0) {
      set_err(client, "presentation psel mismatch");
      return IEC_ERR_PARSE; /* 关联应答的被叫 PSEL 必须与本端选择子一致 */
    }
    if (!user || iec_osi_aare_ok(user, user_len) != 0) {
      set_err(client, "associate refused");
      return IEC_ERR_REJECT; /* AARE result 必须是接受 */
    }
    if (!user || iec_osi_extract_mms_assoc(user, user_len, &mms, &mms_len) != 0 || !mms || mms_len < 1 ||
        mms[0] != IEC_MMS_PDU_INITIATE_RESP ||
        iec_mms_initiate_params(mms, mms_len, &pdu, &calling, &called) != 0) {
      set_err(client, "associate parse failed");
      return IEC_ERR_PARSE; /* 关联应答里必须是 Initiate-Response */
    }
    client->max_pdu = pdu ? pdu : 65000;
    client->outstanding = calling ? calling : IEC_MMS_OUTSTANDING_MAX;
    (void)called;
  }
  client->open = 1;
  client->invoke = 0;
  client->inflight = 0;
  client->npend = 0;
  client->err[0] = 0;
  IEC_INFO("associated %s:%u pdu=%u outstanding=%u", host ? host : "", (unsigned)port, client->max_pdu,
           client->outstanding);
  return IEC_OK;
}

/* 打开 TCP（IPv4 或 IPv6）并设超时、keepalive。use_tls 非 0 时立刻握手。
   client 客户端；host 地址或主机名；port 端口；timeout_ms 超时；use_tls 是否 TLS；ca_file 信任锚。 */
static int client_tcp(IecClient *client, const char *host, uint16_t port, int timeout_ms, int use_tls,
                      const char *ca_file) {
  int rc;
  iec_client_close(client);
  rc = iec_sock_connect_host(host, port, timeout_ms, &client->fd);
  if (rc == -2) {
    set_err(client, "bad host");
    return IEC_ERR_ARG;
  }
  if (rc != 0) {
    set_err(client, "connect failed");
    return IEC_ERR_IO;
  }
  iec_sock_tune(client->fd, client->ka_idle, client->ka_intvl, client->ka_cnt);
  if (use_tls) {
    if (!iec_tls_supported()) {
      set_err(client, "tls not in this build");
      return IEC_ERR_STATE;
    }
    client->tls = iec_tls_client(client->fd, host, ca_file);
    if (!client->tls) {
      set_err(client, "tls handshake failed");
      return IEC_ERR_IO;
    }
  }
  return IEC_OK;
}

/* 完成 TCP、COTP 和 MMS 关联。timeout_ms 用作收发超时。
   client 客户端句柄；host IPv4/IPv6/主机名；port 端口；timeout_ms 超时毫秒。 */
int iec_client_connect(IecClient *client, const char *host, uint16_t port, int timeout_ms) {
  int rc;
  if (!client) return IEC_FAIL(IEC_ERR_ARG, "client is null");
  rc = client_tcp(client, host, port, timeout_ms, 0, NULL);
  if (rc != IEC_OK) return rc;
  return client_cotp_mms(client, host, port);
}

/* 先 TLS（62351-3）再 COTP/MMS。ca_file 为 PEM 信任锚，Windows 上可空。
   client 客户端；host 地址；port 常见 3782；timeout_ms 收发超时；ca_file 证书。 */
int iec_client_connect_tls(IecClient *client, const char *host, uint16_t port, int timeout_ms, const char *ca_file) {
  int rc;
  if (!client) return IEC_FAIL(IEC_ERR_ARG, "client is null");
  rc = client_tcp(client, host, port, timeout_ms, 1, ca_file);
  if (rc != IEC_OK) return rc;
  return client_cotp_mms(client, host, port);
}

/* 读一条信息报告。超时沿用 connect 时设置的接收超时。
   client 客户端句柄；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_read_report(IecClient *client, uint8_t *dst, size_t cap, size_t *out_len) {
  int rc;
  if (!client || !client->open || !dst) return IEC_ERR_ARG;
  if (client->nrpt > 0) { /* 确认读写期间已经收到的报告先交出去 */
    size_t n = client->rpt_n[0];
    int i;
    if (n > cap) return IEC_ERR_ARG;
    memcpy(dst, client->rpt[0], n);
    free(client->rpt[0]);
    for (i = 1; i < client->nrpt; i++) {
      client->rpt[i - 1] = client->rpt[i];
      client->rpt_n[i - 1] = client->rpt_n[i];
    }
    client->nrpt--;
    client->rpt[client->nrpt] = NULL;
    client->rpt_n[client->nrpt] = 0;
    if (out_len) *out_len = n;
  } else {
    rc = pull_mms(client, dst, cap, out_len);
    if (rc != IEC_OK) return rc;
    rc = cli_serve_file_reqs(client, dst, cap, out_len); /* 等报告时对端也可能来拉文件 */
    if (rc != IEC_OK) return rc;
  }
  if (!out_len || *out_len < 2 || dst[0] != 0xA3 || !ber_complete(dst, *out_len)) {
    set_err(client, "not an information report");
    return IEC_ERR_PARSE;
  }
  {
    IecRd rd;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    rd.p = dst;
    rd.n = *out_len;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0xA3) return IEC_ERR_PARSE;
    if (rd.off != rd.n) return IEC_ERR_PARSE;
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0xA0) {
      set_err(client, "not an information report");
      return IEC_ERR_PARSE; /* Unconfirmed Service 必须是 InformationReport [0] */
    }
    if (rd.off != rd.n) return IEC_ERR_PARSE; /* InformationReport 后面不能剩半截 */
    {
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      int nA0 = 0, nA1 = 0;
      uint8_t first = 0;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
        if (!first) first = t2;
        if (t2 == 0xA1) {
          if (nA1) return IEC_ERR_PARSE; /* 变量表名只能出现一次 */
          nA1++;
        } else if (t2 == 0xA0) {
          if (nA0 >= 2) return IEC_ERR_PARSE;
          nA0++;
        } else
          return IEC_ERR_PARSE; /* InformationReport 只能带变量说明和访问结果 */
      }
      if (in.off != in.n) return IEC_ERR_PARSE;
      /* 报告是 listName+结果；LastApplError / CommandTermination 是变量表+结果。 */
      if (!((nA1 == 1 && nA0 == 1 && first == 0xA1) || (nA1 == 0 && nA0 == 2 && first == 0xA0))) {
        set_err(client, "not an information report");
        return IEC_ERR_PARSE;
      }
    }
  }
  return IEC_OK;
}

/* 读一条信息报告并按 OptFlds 拆开。out/data 均可空。
   client 客户端；out 报告头；data/cap 成员 Data；data_len 写出长度。 */
int iec_client_parse_report(IecClient *client, IecRptPdu *out, uint8_t *data, size_t cap, size_t *data_len) {
  uint8_t buf[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!client) return IEC_ERR_ARG;
  rc = iec_client_read_report(client, buf, sizeof(buf), &n);
  if (rc != IEC_OK) return rc;
  return iec_report_parse(buf, n, out, data, cap, data_len);
}

/* 发出读请求，响应留给各个解码函数。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；resp 响应缓冲；cap 缓冲容量；n 长度或个数。 */
static int submit_read(IecClient *client, const char *domain, const char *item, uint8_t *resp, size_t cap, size_t *n) {
  IecBuf req;
  int rc;
  if (!client || !client->open) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item))
    return IEC_ERR_TYPE; /* 域名和对象名不能空，且只能 ISO 646 可打印 */
  memset(&req, 0, sizeof(req));
  iec_mms_read_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, cap, n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  rc = mms_resp_err(resp, n ? *n : 0);
  if (rc != IEC_OK) return rc;
  if (!n || !ber_complete(resp, *n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, *n, IEC_MMS_READ) != 0) return IEC_ERR_PARSE; /* 读应答服务号必须是 Read */
  if (read_svc_ok(resp, *n) != 0) return IEC_ERR_PARSE; /* 读应答服务体只能带访问结果列表 */
  rc = access_result_err(resp, *n);
  if (rc != IEC_OK) return rc;
  return take_read_list_n(resp, *n, NULL, 0, NULL, 1); /* 单变量读只能有一条结果 */
}

/* 关联协商的 PDU 上限。 */
uint32_t iec_client_max_pdu(const IecClient *client) {
  return client ? client->max_pdu : 0;
}
/* 最近一次已发出确认请求的 invokeID。尚未发过则为 0。 */
uint32_t iec_client_last_invoke(const IecClient *client) {
  return client && client->invoke ? client->invoke - 1 : 0;
}

/* 发出一条 MMS，不收响应。占用 outstanding。
   c 客户端；mms/n 已编码 PDU。 */
static int push_mms(IecClient *c, const uint8_t *mms, size_t n) {
  IecBuf dt;
  if (c && c->max_pdu && n > c->max_pdu) {
    set_err(c, "mms pdu too large");
    return IEC_ERR_ARG;
  }
  memset(&dt, 0, sizeof(dt));
  iec_osi_data(&dt, mms, n);
  if (cli_send(c, dt.data, dt.len) != 0) {
    iec_buf_free(&dt);
    set_err(c, "send failed");
    return IEC_ERR_IO;
  }
  iec_buf_free(&dt);
  return IEC_OK;
}

/* 发出读请求但不收。随后用 iec_client_wait_mms 取响应。
   client 客户端；domain MMS 域名；item MMS 对象名。 */
int iec_client_post_read(IecClient *client, const char *domain, const char *item) {
  IecBuf req;
  int rc;
  if (!client || !client->open) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item))
    return IEC_ERR_TYPE; /* 域名和对象名不能空，且只能 ISO 646 可打印 */
  if (client->outstanding && client->inflight >= client->outstanding) return IEC_ERR_STATE;
  memset(&req, 0, sizeof(req));
  iec_mms_read_request(&req, client->invoke++, domain, item);
  rc = push_mms(client, req.data, req.len);
  iec_buf_free(&req);
  if (rc == IEC_OK) {
    client->inflight++;
    cli_pend_add(client, client->invoke - 1); /* 应答必须对上这次 invoke */
  }
  return rc;
}

/* 收取一条 MMS PDU。配合 post_read。
   client 客户端；resp/cap 缓冲；out_len 实际长度，可空。 */
int iec_client_wait_mms(IecClient *client, uint8_t *resp, size_t cap, size_t *out_len) {
  int rc;
  if (!client || !client->open || !resp) return IEC_ERR_ARG;
  rc = pull_mms(client, resp, cap, out_len);
  if (client->inflight) client->inflight--;
  if (rc != IEC_OK) return rc;
  rc = cli_serve_file_reqs(client, resp, cap, out_len); /* post_read 等待时对端也可能来拉文件 */
  if (rc != IEC_OK) return rc;
  if (out_len && *out_len > 0 && (resp[0] == IEC_MMS_PDU_CONFIRMED_RESP || resp[0] == IEC_MMS_PDU_CONFIRMED_ERR)) {
    uint32_t got = 0;
    if (iec_mms_pdu_info(resp, *out_len, NULL, &got) != 0 || cli_pend_take(client, got) != 0)
      return IEC_ERR_PARSE; /* post_read 应答 invokeID 必须对上尚未完成的请求 */
  } else if (out_len && *out_len > 0 && resp[0] == IEC_MMS_PDU_REJECT) {
    uint32_t got = 0;
    int saw = 0;
    if (cli_reject_invoke(resp, *out_len, &got, &saw) != 0) return IEC_ERR_PARSE;
    if (saw && cli_pend_take(client, got) != 0) return IEC_ERR_PARSE; /* Reject 必须对上尚未完成的 post_read */
  }
  rc = mms_resp_err(resp, out_len ? *out_len : 0);
  if (rc != IEC_OK) return rc;
  if (!out_len || !ber_complete(resp, *out_len)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, *out_len, IEC_MMS_READ) != 0) return IEC_ERR_PARSE; /* post_read 的应答必须是 Read */
  if (read_svc_ok(resp, *out_len) != 0) return IEC_ERR_PARSE; /* 读应答服务体只能带访问结果列表 */
  rc = access_result_err(resp, *out_len);
  if (rc != IEC_OK) return rc;
  return take_read_list_n(resp, *out_len, NULL, 0, NULL, 1);
}

/* 取消指定 invoke 的未完成确认请求。已完成则 Cancel-Error。
   client 客户端；invoke 要取消的调用号。 */
int iec_client_cancel_invoke(IecClient *client, uint32_t invoke) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) return IEC_FAIL(IEC_ERR_ARG, "not associated");
  iec_mms_cancel_request(&req, invoke);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  if (n == 0 || !ber_complete(resp, n)) return IEC_ERR_PARSE; /* 没有 Cancel-Response 不能当成功 */
  if (resp[0] == IEC_MMS_PDU_CANCEL_RESP || resp[0] == IEC_MMS_PDU_CANCEL_RESP_U) {
    uint32_t got = 0;
    if (iec_mms_pdu_info(resp, n, NULL, &got) != 0) return IEC_ERR_PARSE;
    if (got != invoke) return IEC_ERR_PARSE; /* Cancel-Response 必须带回被取消的 invoke */
    if (client->inflight) client->inflight--;
    return IEC_OK;
  }
  if (resp[0] == IEC_MMS_PDU_CANCEL_ERR) {
    uint32_t got = 0;
    if (iec_mms_pdu_info(resp, n, NULL, &got) != 0) return IEC_ERR_PARSE;
    if (got != invoke) return IEC_ERR_PARSE; /* Cancel-Error 必须带回同一 invoke */
    return IEC_ERR_STATE;
  }
  return IEC_ERR;
}

uint32_t iec_client_outstanding(const IecClient *client) {
  return client ? client->outstanding : 0;
}
/* 一次读多个变量。dst 装访问结果列表。
   client 客户端句柄；domain MMS 域名；items MMS 名数组；nitem 变量个数；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_read_n(IecClient *client, const char *domain, const char *const *items, int nitem, uint8_t *dst,
                      size_t cap, size_t *out_len) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !items || nitem < 1 || !dst) return IEC_ERR_ARG;
  if (!domain || !domain[0] || !iec_vis_charset_ok((const uint8_t *)domain, strlen(domain))) return IEC_ERR_TYPE;
  {
    int k;
    for (k = 0; k < nitem; k++)
      if (!items[k] || !items[k][0] || !iec_vis_charset_ok((const uint8_t *)items[k], strlen(items[k])))
        return IEC_ERR_TYPE;
  }
  iec_mms_read_request_n(&req, client->invoke++, domain, items, nitem);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  rc = mms_resp_err(resp, n);
  if (rc != IEC_OK) return rc;
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_READ) != 0) return IEC_ERR_PARSE;
  if (read_svc_ok(resp, n) != 0) return IEC_ERR_PARSE; /* 读应答服务体只能带访问结果列表 */
  return take_read_list_n(resp, n, dst, cap, out_len, nitem);
}

/* 一次写多个变量。
   client 客户端句柄；domain MMS 域名；items MMS 名数组；nitem 变量个数；values MMS Data 拼接；len 字节长度。 */
int iec_client_write_n(IecClient *client, const char *domain, const char *const *items, int nitem,
                       const uint8_t *values, size_t len) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !items || nitem < 1 || !values) return IEC_ERR_ARG;
  if (!domain || !domain[0] || !iec_vis_charset_ok((const uint8_t *)domain, strlen(domain))) return IEC_ERR_TYPE;
  {
    int k;
    for (k = 0; k < nitem; k++)
      if (!items[k] || !items[k][0] || !iec_vis_charset_ok((const uint8_t *)items[k], strlen(items[k])))
        return IEC_ERR_TYPE;
  }
  {
    int nt = 0;
    if (count_data_tlvs(values, len, &nt) != 0 || nt != nitem) return IEC_ERR_PARSE; /* 写入 Data 必须刚好 nitem 条 MMS Data */
  }
  iec_mms_write_data_n(&req, client->invoke++, domain, items, nitem, values, len);
  return submit_write_n(client, &req, nitem);
}

/* 用 AlternateAccess 读数组元素或结构成员。index<0 表示不选下标；comp 空表示不选成员。
   client；domain；item 如 GGIO1$MX$AnIn2$cVal；index；comp；dst；cap；out_len。 */
int iec_client_read_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp,
                        uint8_t *dst, size_t cap, size_t *out_len) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !domain || !item || !dst) return IEC_ERR_ARG;
  if (index < 0 && (!comp || !comp[0])) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  if (comp && comp[0] && !iec_vis_charset_ok((const uint8_t *)comp, strlen(comp)))
    return IEC_ERR_TYPE; /* 成员名只能 ISO 646 可打印 */
  iec_mms_read_request_alt(&req, client->invoke++, domain, item, index, comp);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  rc = mms_resp_err(resp, n);
  if (rc != IEC_OK) return rc;
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_READ) != 0) return IEC_ERR_PARSE;
  if (read_svc_ok(resp, n) != 0) return IEC_ERR_PARSE; /* 读应答服务体只能带访问结果列表 */
  return take_read_list_n(resp, n, dst, cap, out_len, 1);
}

/* 用 AlternateAccess 写数组元素或结构成员。val 是一条 MMS Data。 */
int iec_client_write_alt(IecClient *client, const char *domain, const char *item, int index, const char *comp,
                         const uint8_t *val, size_t n) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !domain || !item || !val || n < 1) return IEC_ERR_ARG;
  if (index < 0 && (!comp || !comp[0])) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  if (comp && comp[0] && !iec_vis_charset_ok((const uint8_t *)comp, strlen(comp)))
    return IEC_ERR_TYPE; /* 成员名只能 ISO 646 可打印 */
  {
    int nt = 0;
    if (count_data_tlvs(val, n, &nt) != 0 || nt != 1) return IEC_ERR_PARSE; /* 写入必须刚好一条 MMS Data */
  }
  iec_mms_write_request_alt(&req, client->invoke++, domain, item, index, comp, val, n);
  return submit_write(client, &req);
}

/* 读布尔。domain 是 MMS 域名，item 是 LN$FC$…，value 写出结果。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_read_bool(IecClient *client, const char *domain, const char *item, int *value) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_bool(resp, n, value) != 0) {
    set_err(client, "bool decode failed");
    return IEC_ERR_PARSE;
  }
  return IEC_OK;
}

/* 发出写请求。访问错误按失败返回。nwant 为 0 时至少一条结果。
   client 客户端句柄；req 请求缓冲，用完释放；nwant 期望结果条数。 */
static int submit_write_n(IecClient *client, IecBuf *req, int nwant) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc, nres = 0;
  if (!client || !client->open) {
    iec_buf_free(req);
    return IEC_ERR_ARG;
  }
  rc = roundtrip(client, req->data, req->len, resp, sizeof(resp), &n);
  iec_buf_free(req);
  if (rc != IEC_OK) return rc;
  rc = mms_resp_err(resp, n);
  if (rc != IEC_OK) return rc;
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_WRITE) != 0) return IEC_ERR_PARSE; /* 写应答服务号必须是 Write */
  if (write_svc_ok(resp, n) != 0) return IEC_ERR_PARSE; /* 写应答服务体只能带写结果 */
  {
    int da = access_result_err(resp, n);
    if (da != IEC_OK) {
      set_err(client, "write rejected");
      return da;
    }
  }
  if (iec_mms_write_ok(resp, n, &nres) != 0) {
    set_err(client, "write rejected");
    return IEC_ERR;
  }
  if (nwant > 0 && nres != nwant) return IEC_ERR_PARSE; /* 写结果条数必须对上请求 */
  return IEC_OK;
}

/* 发出写请求。单变量写的结果只能有一条。
   client 客户端句柄；req 已编码请求，用完释放。 */
static int submit_write(IecClient *client, IecBuf *req) {
  return submit_write_n(client, req, 1);
}

/* 写布尔。value 是要写入的值。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_write_bool(IecClient *client, const char *domain, const char *item, int value) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_bool_request(&req, client->invoke++, domain, item, value);
  return submit_write(client, &req);
}

/* 读浮点。value 写出结果。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_read_float(IecClient *client, const char *domain, const char *item, float *value) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_float(resp, n, value) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读 FLOAT64。32 位浮点叶子会提升成 double。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写出。 */
int iec_client_read_double(IecClient *client, const char *domain, const char *item, double *value) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_double(resp, n, value) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读无符号整数。value 写出结果。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_read_uint(IecClient *client, const char *domain, const char *item, uint32_t *value) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_uint(resp, n, value) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读位串。bit0 是报文里的第一位；bits 写出结果。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；bits 位串。 */
int iec_client_read_bitstr(IecClient *client, const char *domain, const char *item, uint32_t *bits) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!bits) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_bitstr(resp, n, bits) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读任意长度 MMS 位串。dst/cap 装字节；bit_len 写出位数。dst 可空，只问位数。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；dst 调用方缓冲；cap 缓冲容量；bit_len 位数。 */
int iec_client_read_bitstr_bytes(IecClient *client, const char *domain, const char *item, uint8_t *dst,
                                 size_t cap, int *bit_len) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_bitstr_bytes(resp, n, dst, cap, bit_len) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读可见字符串。dst/cap 是调用方缓冲区。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；dst 调用方缓冲；cap 缓冲容量。 */
int iec_client_read_vis(IecClient *client, const char *domain, const char *item, char *dst, size_t cap) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!dst || cap == 0) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_vis(resp, n, dst, cap) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 写浮点。value 是要写入的值。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_write_float(IecClient *client, const char *domain, const char *item, float value) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_float_request(&req, client->invoke++, domain, item, value);
  return submit_write(client, &req);
}

/* 写 FLOAT64 叶子。按 64 位 MMS 浮点编码。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值。 */
int iec_client_write_double(IecClient *client, const char *domain, const char *item, double value) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_float64_request(&req, client->invoke++, domain, item, value);
  return submit_write(client, &req);
}

/* 写八位组。data/len 是内容，EntryID 是 8 字节。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；data 字节内容；len 字节长度。 */
int iec_client_write_octets(IecClient *client, const char *domain, const char *item, const uint8_t *data, size_t len) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !data) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_octets_request(&req, client->invoke++, domain, item, data, len);
  return submit_write(client, &req);
}

/* 读八位组。dst/cap 装内容；out_len 写长度，可空。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_read_octets(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap,
                           size_t *out_len) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_octets(resp, n, dst, cap, out_len) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 读 8 字节 UTC。utc 写出时间戳。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；utc 8 字节 UTC。 */
int iec_client_read_utc(IecClient *client, const char *domain, const char *item, uint8_t utc[8]) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!utc) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_utc(resp, n, utc) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 写 8 字节 UTC。utc 是要写入的时间戳。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；utc 8 字节 UTC。 */
int iec_client_write_utc(IecClient *client, const char *domain, const char *item, const uint8_t utc[8]) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !utc) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_utc_request(&req, client->invoke++, domain, item, utc);
  return submit_write(client, &req);
}

/* 写无符号整数。value 是要写入的值。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_write_uint(IecClient *client, const char *domain, const char *item, uint32_t value) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_uint_request(&req, client->invoke++, domain, item, value);
  return submit_write(client, &req);
}

/* 读 INT64U。较短 Unsigned 会提升成 uint64。 */
int iec_client_read_uint64(IecClient *client, const char *domain, const char *item, uint64_t *value) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_uint64(resp, n, value) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 写 INT64U。超出 uint32 的值写到 INT32U 叶子会被装置拒绝。 */
int iec_client_write_uint64(IecClient *client, const char *domain, const char *item, uint64_t value) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_uint64_request(&req, client->invoke++, domain, item, value);
  return submit_write(client, &req);
}

/* 读 INT128U。较短 Unsigned 会零扩展成 16 字节大端。 */
int iec_client_read_uint128(IecClient *client, const char *domain, const char *item, uint8_t be[16]) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!be) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_uint128(resp, n, be) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 写 INT128U。超过目标叶子宽度的编码会被装置拒绝。 */
int iec_client_write_uint128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !be) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_uint128_request(&req, client->invoke++, domain, item, be);
  return submit_write(client, &req);
}

/* 读有符号整数。value 写出结果。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_read_int(IecClient *client, const char *domain, const char *item, int32_t *value) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_int(resp, n, value) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 写有符号整数。value 是要写入的值。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_write_int(IecClient *client, const char *domain, const char *item, int32_t value) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_int_request(&req, client->invoke++, domain, item, value);
  return submit_write(client, &req);
}

/* 读 INT64。较短 INTEGER 会提升成 int64。 */
int iec_client_read_int64(IecClient *client, const char *domain, const char *item, int64_t *value) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_int64(resp, n, value) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 写 INT64。超出 int32 的值写到 INT32 叶子会被装置拒绝。 */
int iec_client_write_int64(IecClient *client, const char *domain, const char *item, int64_t value) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_int64_request(&req, client->invoke++, domain, item, value);
  return submit_write(client, &req);
}

/* 读 INT128。较短 INTEGER 会符号扩展成 16 字节大端。 */
int iec_client_read_int128(IecClient *client, const char *domain, const char *item, uint8_t be[16]) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!be) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_int128(resp, n, be) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 写 INT128。超过目标叶子宽度的编码会被装置拒绝。 */
int iec_client_write_int128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !be) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_int128_request(&req, client->invoke++, domain, item, be);
  return submit_write(client, &req);
}

/* 写控制结构。ctl_val 是控制值，ctl_num 是序号，test 非 0 为测试，check 是同期/联锁位。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；ctl_val 控制值；ctl_num 控制序号；test 非 0 测试；check 同期/联锁位。 */
int iec_client_write_control(IecClient *client, const char *domain, const char *item,
                             int ctl_val, uint32_t ctl_num, int test, int check) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) return IEC_ERR_ARG;
  if (ctl_num > 255u) return IEC_ERR_ARG; /* ctlNum 是 INT8U */
  if (check < 0 || check > 3) return IEC_ERR_ARG; /* Check 只有同期和联锁两位 */
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_control_request(&req, client->invoke++, domain, item, ctl_val, ctl_num, test, check);
  return submit_write(client, &req);
}

/* 按 IecCtlCmd 写 Oper/SBOw/Cancel。ctlVal 可以是布尔、双点、整数、浮点。
   client 客户端；domain MMS 域名；item MMS 对象名；cmd 控制命令。 */
int iec_client_write_control_cmd(IecClient *client, const char *domain, const char *item, const IecCtlCmd *cmd) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !cmd) return IEC_ERR_ARG;
  if (cmd->or_len < 0 || cmd->or_len > 64) return IEC_ERR_ARG; /* orIdent 最长 64，不截断 */
  if (cmd->or_cat < 0 || cmd->or_cat > IEC_ORCAT_PROCESS) return IEC_ERR_ARG; /* orCat 只能 0～8 */
  if (cmd->check_valid && cmd->check_bits > 3u) return IEC_ERR_ARG; /* Check 只有两位 */
  if (cmd->dbpos_valid && (cmd->dbpos < 0 || cmd->dbpos > 3)) return IEC_ERR_ARG; /* 双点 ctlVal 是 2 位 */
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_control_cmd(&req, client->invoke++, domain, item, cmd);
  return submit_write(client, &req);
}

/* 把 item 改成 Oper/SBOw/SBO/Cancel。已是四者之一则替换后缀，否则追加。
   $SBOw 必须先于 $SBO，避免把 SBOw 当成 SBO。
   item MMS 对象名；leaf Oper、SBOw、SBO 或 Cancel；out 写出；cap 缓冲区长度。 */
static int ctl_item(const char *item, const char *leaf, char *out, size_t cap) {
  static const char *suf[] = {"$SBOw", "$Oper", "$Cancel", "$SBO"};
  size_t n;
  int i, w;
  if (out && cap) out[0] = 0;
  if (!item || !leaf || !out || cap < 8) return -1;
  n = strlen(item);
  for (i = 0; i < 4; i++) {
    size_t sl = strlen(suf[i]);
    if (n >= sl && strcmp(item + (n - sl), suf[i]) == 0) {
      w = snprintf(out, cap, "%.*s$%s", (int)(n - sl), item, leaf);
      return (w < 0 || (size_t)w >= cap) ? -1 : 0;
    }
  }
  w = snprintf(out, cap, "%s$%s", item, leaf);
  return (w < 0 || (size_t)w >= cap) ? -1 : 0;
}

/* Select：把 item 改成 SBO 再读 VisibleString。空引用视为选择失败。
   client 客户端；domain MMS 域名；item Oper/SBOw/SBO/Cancel/数据对象名；dst 对象引用；cap 缓冲容量。 */
int iec_client_select(IecClient *client, const char *domain, const char *item, char *dst, size_t cap) {
  char a[IEC_MMS_ITEM_MAX + 24];
  int rc;
  if (!item || !dst || cap < 2) return IEC_ERR_ARG;
  if (ctl_item(item, "SBO", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  rc = iec_client_read_vis(client, domain, a, dst, cap);
  if (rc != IEC_OK) return rc;
  if (!dst[0]) return IEC_ERR_STATE;
  return IEC_OK;
}

/* SelectWithValue：把 item 改成 SBOw 再写控制结构。
   client 客户端；domain MMS 域名；item Oper/SBOw/Cancel/数据对象名；ctl_val 布尔 ctlVal。 */
int iec_client_select_with_value(IecClient *client, const char *domain, const char *item,
                                 int ctl_val, uint32_t ctl_num, int test, int check) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!item) return IEC_ERR_ARG;
  if (ctl_item(item, "SBOw", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_control(client, domain, a, ctl_val, ctl_num, test, check);
}

/* Operate：把 item 改成 Oper 再写控制结构。
   client 客户端；domain MMS 域名；item Oper/SBOw/Cancel/数据对象名；ctl_val 布尔 ctlVal。 */
int iec_client_operate(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num,
                       int test, int check) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!item) return IEC_ERR_ARG;
  if (ctl_item(item, "Oper", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_control(client, domain, a, ctl_val, ctl_num, test, check);
}

/* Cancel：把 item 改成 Cancel 再写控制结构，解除选择。
   client 客户端；domain MMS 域名；item Oper/SBOw/Cancel/数据对象名；ctl_val 布尔 ctlVal。 */
int iec_client_control_cancel(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num,
                              int test, int check) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!item) return IEC_ERR_ARG;
  if (ctl_item(item, "Cancel", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_control(client, domain, a, ctl_val, ctl_num, test, check);
}

/* TimeActivatedOperate。oper_tm 是 8 字节 UTC。domain/item 是 Oper 引用。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；ctl_val 控制值；ctl_num 控制序号；test 非 0 测试；check 同期/联锁位；oper_tm 激活时刻 UTC。 */
int iec_client_write_control_tm(IecClient *client, const char *domain, const char *item, int ctl_val,
                                uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !oper_tm) return IEC_ERR_ARG;
  if (ctl_num > 255u) return IEC_ERR_ARG; /* ctlNum 是 INT8U */
  if (check < 0 || check > 3) return IEC_ERR_ARG; /* Check 只有同期和联锁两位 */
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_control_tm_request(&req, client->invoke++, domain, item, ctl_val, ctl_num, test, check, oper_tm);
  return submit_write(client, &req);
}

/* TimeActivatedOperate：把 item 改成 Oper，写带 operTm 的控制结构。到点才改过程状态。
   client 客户端；domain MMS 域名；item Oper/SBOw/Cancel/数据对象名；oper_tm 8 字节 UTC。 */
int iec_client_time_operate(IecClient *client, const char *domain, const char *item, int ctl_val,
                            uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!item || !oper_tm) return IEC_ERR_ARG;
  if (ctl_item(item, "Oper", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_control_tm(client, domain, a, ctl_val, ctl_num, test, check, oper_tm);
}

/* 取出写请求前收到的信息报告。dst/cap 是缓冲区，out_len 写长度，可空。
   client 客户端句柄；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_control_note(const IecClient *client, uint8_t *dst, size_t cap, size_t *out_len) {
  if (!client || !dst || client->note_len == 0) return IEC_ERR_STATE;
  if (client->note_len > cap) return IEC_ERR_ARG;
  memcpy(dst, client->note, client->note_len);
  if (out_len) *out_len = client->note_len;
  return IEC_OK;
}

/* 解开本客户端最近一次捎带的 LastApplError / CommandTermination。
   client 客户端句柄；out 写出。无报告时 IEC_ERR_STATE。 */
int iec_client_parse_control_note(const IecClient *client, IecCtlNote *out) {
  if (!client || !out || client->note_len == 0) return IEC_ERR_STATE;
  return iec_parse_control_note(client->note, client->note_len, out);
}

/* 写位串。bits 是位值，bit_len 是位数。OptFlds 传 10，TrgOps 传 6。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；bits 位串；bit_len 位数。 */
int iec_client_write_bitstr(IecClient *client, const char *domain, const char *item, uint32_t bits, int bit_len) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) return IEC_ERR_ARG;
  if (bit_len < 1 || bit_len > 32) return IEC_ERR_TYPE;
  if (bit_len < 32 && (bits >> bit_len) != 0) return IEC_ERR_ARG; /* 位值不能超出声明位数 */
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_bitstr_request(&req, client->invoke++, domain, item, bits, bit_len);
  return submit_write(client, &req);
}

/* 写任意长度 MMS 位串。bytes 的 bit0 在第一字节最高位。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；bytes 位内容；bit_len 位数。 */
int iec_client_write_bitstr_bytes(IecClient *client, const char *domain, const char *item, const uint8_t *bytes,
                                  int bit_len) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) return IEC_ERR_ARG;
  if (!bytes || bit_len < 1 || bit_len > IEC_BITSTR_MAX) return IEC_ERR_TYPE;
  {
    int nbytes = (bit_len + 7) / 8;
    int unused = nbytes * 8 - bit_len;
    if (unused && (bytes[nbytes - 1] & (uint8_t)((1u << unused) - 1u)))
      return IEC_ERR_ARG; /* 最后一字节未用位必须为 0 */
  }
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_bitstr_bytes_request(&req, client->invoke++, domain, item, bytes, bit_len);
  return submit_write(client, &req);
}

/* 写可见字符串。text 是要写入的文本。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；text 可见字符串。 */
int iec_client_write_vis(IecClient *client, const char *domain, const char *item, const char *text) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !text) return IEC_ERR_ARG;
  if (!iec_vis_charset_ok((const uint8_t *)text, strlen(text))) return IEC_ERR_TYPE; /* VisibleString 只能 ISO 646 可打印 */
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_vis_request(&req, client->invoke++, domain, item, text);
  return submit_write(client, &req);
}

/* 读 Unicode255。VisibleString 叶子会按 UTF-8 文本收下。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；dst 调用方缓冲；cap 缓冲容量。 */
int iec_client_read_utf8(IecClient *client, const char *domain, const char *item, char *dst, size_t cap) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!dst || cap == 0) return IEC_ERR_ARG;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) return rc;
  if (iec_mms_read_utf8(resp, n, dst, cap) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* 写 Unicode255。按 MMSString（0x90）编码。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；text UTF-8 文本。 */
int iec_client_write_utf8(IecClient *client, const char *domain, const char *item, const char *text) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !text) return IEC_ERR_ARG;
  if (!iec_utf8_ok((const uint8_t *)text, strlen(text))) return IEC_ERR_TYPE; /* Unicode 必须是合法 UTF-8 */
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_utf8_request(&req, client->invoke++, domain, item, text);
  return submit_write(client, &req);
}

/* GetNameList。name_class 见 IEC_NAME_*。
   client 客户端句柄；domain MMS 域名；name_class IEC_NAME_*；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_names_of(IecClient *client, const char *domain, int name_class, char *buf, size_t cap) {
  int rc, ncount = 0;
  if (!client || !client->open) return IEC_ERR_ARG;
  if (name_class != IEC_NAME_VAR && name_class != IEC_NAME_DATASET && name_class != IEC_NAME_LOG &&
      name_class != IEC_NAME_LD)
    return IEC_ERR_ARG; /* 本库只列命名变量、数据集、日志和域名 */
  if (domain && (!domain[0] || !iec_vis_charset_ok((const uint8_t *)domain, strlen(domain))))
    return IEC_ERR_TYPE; /* GetNameList 域名若给出就不能空，且只能 ISO 646 可打印 */
  rc = pull_names(client, domain, name_class, buf, cap, &ncount);
  if (rc != IEC_OK) return rc;
  if (name_class == IEC_NAME_VAR) {
    client->name_count = ncount;
    if (buf && cap) {
      size_t n = strlen(buf);
      if (n >= sizeof(client->names)) return IEC_ERR_ARG;
      memcpy(client->names, buf, n);
      client->names[n] = 0;
    }
  }
  return IEC_OK;
}

/* 取命名变量列表。
   client 客户端句柄；domain MMS 域名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_names(IecClient *client, const char *domain, char *buf, size_t cap) {
  return iec_client_names_of(client, domain, IEC_NAME_VAR, buf, cap);
}

/* 收集可见字符串。every_other 为 1 时只收下每对里的条目名。
   p 当前缓冲；n 长度或个数；buf 多行名字缓冲；cap 缓冲容量；used 已用字节；idx 序号；every_other 非 0 隔项取名。 */
static int walk_vis(const uint8_t *p, size_t n, char *buf, size_t cap, size_t *used, int *idx, int every_other);
/* GetServerDirectory。buf 每行一个逻辑设备域名。
   client 客户端句柄；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_server_dir(IecClient *client, char *buf, size_t cap) {
  return iec_client_directory(client, IEC_DIR_LD, buf, cap);
}

/* Identify 可选 listOfAbstractSyntaxes：原语或构造里只能是可见字符串。 */
static int identify_syntax_ok(uint8_t tag, const uint8_t *v, size_t l) {
  IecRd rd;
  uint8_t t2;
  const uint8_t *v2;
  size_t l2;
  if (tag == 0x83) {
    if (l && !iec_vis_charset_ok(v, l)) return -1;
    return 0;
  }
  if (tag != 0xA3) return -1;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &t2, &v2, &l2) == 0) {
    if (t2 != IEC_ASN_VISIBLE && t2 != IEC_ASN_GRAPHIC) return -1; /* 语法表里只能是名字 */
    if (!l2 || !iec_vis_charset_ok(v2, l2)) return -1; /* 语法名不能空，且只能 ISO 646 */
  }
  return rd.off == rd.n ? 0 : -1;
}

/* Identify 服务体：0x80/0x81/0x82 三段 VisibleString，可选 [3] 语法表。
   p 服务内容；n 长度；vendor/mdl/rev 写出。 */
static int take_identify_body(const uint8_t *p, size_t n, char *vendor, size_t vcap, char *mdl, size_t mcap,
                              char *rev, size_t rcap) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got_v = 0, got_m = 0, got_r = 0, got_a = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (got_v) return -1; /* vendorName 只能出现一次 */
      if (!vendor || !vcap || !iec_vis_charset_ok(v, l) || iec_copy_vis_fit(v, l, vendor, vcap) != 0)
        return -1;
      got_v = 1;
    } else if (tag == 0x81) {
      if (got_m) return -1; /* modelName 只能出现一次 */
      if (!mdl || !mcap || !iec_vis_charset_ok(v, l) || iec_copy_vis_fit(v, l, mdl, mcap) != 0) return -1;
      got_m = 1;
    } else if (tag == 0x82) {
      if (got_r) return -1; /* revision 只能出现一次 */
      if (!rev || !rcap || !iec_vis_charset_ok(v, l) || iec_copy_vis_fit(v, l, rev, rcap) != 0) return -1;
      got_r = 1;
    } else if (tag == 0x83 || tag == 0xA3) {
      if (got_a) return -1; /* listOfAbstractSyntaxes 只能出现一次 */
      if (identify_syntax_ok(tag, v, l) != 0) return -1;
      got_a = 1; /* ISO 可选 listOfAbstractSyntaxes [3] */
    } else {
      return -1; /* Identify 里不认识的标签失败 */
    }
  }
  if (rd.off != rd.n) return -1;
  return (got_v && got_m && got_r) ? 0 : -1;
}

/* 在确认响应里找 Identify 服务 0xA2。
   p PDU；n 长度。 */
static int take_identify(const uint8_t *p, size_t n, char *vendor, size_t vcap, char *mdl, size_t mcap, char *rev,
                         size_t rcap) {
  IecRd rd, inner;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_CONFIRMED_RESP) return -1;
  if (rd.off != rd.n) return -1;
  inner.p = v;
  inner.n = l;
  inner.off = 0;
  if (iec_rd_tlv(&inner, &tag, &v, &l) != 0 || tag != 0x02) return -1;
  if (iec_rd_tlv(&inner, &tag, &v, &l) != 0 || tag != 0xA2) return -1;
  if (inner.off != inner.n) return -1; /* Identify 服务后面不能剩半截 */
  return take_identify_body(v, l, vendor, vcap, mdl, mcap, rev, rcap);
}

/* MMS Identify。vendor/mdl/rev 分别接收厂商标识、型号、版本。
   client 客户端句柄；vendor 厂家；vcap 厂家缓冲长度；mdl 型号；mcap 型号缓冲长度；rev 版本；rcap 版本缓冲长度。 */
int iec_client_identify(IecClient *client, char *vendor, size_t vcap, char *mdl, size_t mcap, char *rev,
                        size_t rcap) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) return IEC_ERR_ARG;
  if (vendor && vcap) vendor[0] = 0;
  if (mdl && mcap) mdl[0] = 0;
  if (rev && rcap) rev[0] = 0;
  iec_mms_identify_request(&req, client->invoke++);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_IDENTIFY) != 0) return IEC_ERR_PARSE; /* Identify 应答服务号必须对上 */
  if (take_identify(resp, n, vendor, vcap, mdl, mcap, rev, rcap) != 0) return IEC_ERR_PARSE;
  if (!vendor || !vendor[0] || !mdl || !mdl[0] || !rev || !rev[0]) return IEC_ERR_PARSE; /* Identify 三段都不能空 */
  return IEC_OK;
}

/* 名字个数。会先拉一次 GetNameList。
   client 客户端句柄；domain MMS 域名。 */
int iec_client_name_count(IecClient *client, const char *domain) {
  char tmp[IEC_MMS_RX_CAP];
  int rc = iec_client_names(client, domain, tmp, sizeof(tmp));
  if (rc != IEC_OK) return rc;
  return client->name_count;
}

typedef struct {
  char *buf;
  size_t cap;
  size_t *used;
  int *idx;
  int every_other;
  char *last;
  size_t last_cap;
  int overflow; /* 非 0：有一条装不进缓冲，调用方应失败 */
} WalkVis;

static void walk_vis_cb(uint8_t tag, const uint8_t *v, size_t l, void *u) {
  WalkVis *w = (WalkVis *)u;
  int take;
  if (tag == IEC_ASN_VISIBLE || tag == IEC_ASN_GRAPHIC) {
    if (l == 0 || !iec_vis_charset_ok(v, l)) {
      w->overflow = 1; /* GetNameList / 文件名不能空，且只能 ISO 646 可打印 */
      return;
    }
  }
  if (w->last && w->last_cap) {
    if (l >= w->last_cap) w->overflow = 1;
    else iec_copy_vis(v, l, w->last, w->last_cap);
  }
  take = !w->every_other || (*w->idx & 1); /* 隔项时丢掉域名，只留条目名 */
  if (take && w->buf && w->cap) {
    if (*w->used + l + 2 >= w->cap) w->overflow = 1;
    else {
      memcpy(w->buf + *w->used, v, l);
      *w->used += l;
      w->buf[(*w->used)++] = '\n';
      w->buf[*w->used] = 0;
    }
  }
  (*w->idx)++;
}

/* 按层收集可见字符串。半截 TLV 返回 -2。
   p 当前缓冲；n 长度；w 收集器。 */
static int walk_vis_ber(const uint8_t *p, size_t n, WalkVis *w) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == IEC_ASN_VISIBLE || tag == IEC_ASN_GRAPHIC) walk_vis_cb(tag, v, l, w);
    else if (tag & 0x20) {
      if (walk_vis_ber(v, l, w) != 0) return -2;
    }
  }
  if (rd.off != rd.n) return -2; /* 名单后面不能剩半截 */
  return 0;
}

/* 收集可见字符串。every_other 为 1 时只收下每对里的条目名。last 写出最后一条，可空。
   装不下返回 -1，半截返回 -2。
   p 当前缓冲；n 长度或个数；buf 多行名字缓冲；cap 缓冲容量；used 已用字节；idx 序号；every_other 非 0 隔项取名；last 最后一条，可空；last_cap last 容量。 */
static int walk_vis_ex(const uint8_t *p, size_t n, char *buf, size_t cap, size_t *used, int *idx, int every_other,
                       char *last, size_t last_cap) {
  WalkVis w;
  int rc;
  w.buf = buf;
  w.cap = cap;
  w.used = used;
  w.idx = idx;
  w.every_other = every_other;
  w.last = last;
  w.last_cap = last_cap;
  w.overflow = 0;
  rc = walk_vis_ber(p, n, &w);
  if (rc != 0) return rc;
  return w.overflow ? -1 : 0;
}

/* 收集可见字符串。every_other 为 1 时只收下每对里的条目名。装不下返回 -1。
   p 当前缓冲；n 长度或个数；buf 多行名字缓冲；cap 缓冲容量；used 已用字节；idx 序号；every_other 非 0 隔项取名。 */
static int walk_vis(const uint8_t *p, size_t n, char *buf, size_t cap, size_t *used, int *idx, int every_other) {
  return walk_vis_ex(p, n, buf, cap, used, idx, every_other, NULL, 0);
}

/* 扫 moreFollows。saw 记下是否见过 1 字节 0x81。
   p 当前缓冲；n 长度；strict 名单/日志要求 0x81 必须 1 字节；saw/more 写出。 */
static int names_more_walk(const uint8_t *p, size_t n, int strict, int *saw, int *more) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x81) {
      if (l == 1) {
        if (saw && *saw) return -1; /* moreFollows 只能出现一次 */
        *more = v[0] ? 1 : 0; /* moreFollows 是 1 字节 BOOLEAN */
        if (saw) *saw = 1;
      } else if (strict)
        return -1; /* 名单和日志的 moreFollows 不能夹别的长度 */
    } else if (tag & 0x20) {
      int inner_saw = 0, inner_more = 0;
      if (names_more_walk(v, l, strict, &inner_saw, &inner_more) != 0) return -1;
      if (inner_saw) {
        if (saw && *saw) return -1; /* moreFollows 只能出现一次 */
        *more = inner_more;
        if (saw) *saw = 1;
      }
    } else if (tag != 0x02 && tag != 0x80 && tag != IEC_ASN_VISIBLE && tag != IEC_ASN_GRAPHIC)
      return -1; /* 翻页扫描里除 invoke、文件长度和名字外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1; /* moreFollows 扫描不能剩半截 */
  return 0;
}

/* GetNameList / 日志的 moreFollows（服务层 BOOLEAN 0x81）。
   strict 非 0 时，出现长度不是 1 的 0x81 就失败。文件目录里 lastModified 也是 0x81，长度更长，此时 strict 为 0。
   没带 moreFollows 时按 ISO 缺省 TRUE，避免名单被截断。
   p 当前缓冲；n 长度或个数；strict 是否要求 0x81 必须 1 字节。 */
static int names_more(const uint8_t *p, size_t n, int strict) {
  int saw = 0, more = 0;
  if (names_more_walk(p, n, strict, &saw, &more) != 0) return -1;
  if (!saw) return 1; /* ISO GetNameList/FileDirectory/ReadJournal.moreFollows 缺省 TRUE */
  return more;
}

/* ReadJournal 的 moreFollows 只在服务体顶层。条目里的 annotation 0x83 和 MMS Data 不能当翻页标志扫。
   resp/n 确认响应。 */
static int journal_more(const uint8_t *resp, size_t n) {
  const uint8_t *body = NULL;
  size_t body_n = 0;
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int saw = 0, more = 0;
  if (confirmed_svc_body(resp, n, IEC_MMS_READ_JOURNAL, &body, &body_n) != 0) return -1;
  rd.p = body;
  rd.n = body_n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x81) {
      if (l != 1 || saw) return -1; /* moreFollows 必须 1 字节且只出现一次 */
      more = v[0] ? 1 : 0;
      saw = 1;
    }
  }
  if (rd.off != rd.n) return -1;
  if (!saw) return 1; /* ISO ReadJournal.moreFollows 缺省 TRUE */
  return more;
}

/* 跟 continueAfter 直到 moreFollows 为假。
   client 客户端句柄；domain MMS 域名；obj_class GetNameList 对象类；buf 多行名字缓冲；cap 缓冲容量；count 条目数，可空。 */
static int pull_names(IecClient *client, const char *domain, int obj_class, char *buf, size_t cap, int *count) {
  char after[IEC_MMS_ITEM_MAX];
  size_t used = 0;
  int pages = 0, total = 0, more = 0;
  after[0] = 0;
  if (buf && cap) buf[0] = 0;
  if (count) *count = 0;
  do {
    IecBuf req;
    uint8_t resp[IEC_MMS_RX_CAP];
    size_t n = 0;
    int rc, idx = 0;
    size_t before = used;
    memset(&req, 0, sizeof(req));
    iec_mms_names_request(&req, client->invoke++, domain, obj_class, after[0] ? after : NULL);
    rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
    iec_buf_free(&req);
    if (rc != IEC_OK) return rc;
    {
      int er = mms_resp_err(resp, n);
      if (er != IEC_OK) return er;
    }
    more = 0;
    if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
    if (confirmed_has_svc(resp, n, IEC_MMS_GET_NAME_LIST) != 0) return IEC_ERR_PARSE;
    {
      const uint8_t *body = NULL;
      size_t body_n = 0;
      static const uint8_t ok[] = {0xA0, 0x81};
      if (confirmed_svc_body(resp, n, IEC_MMS_GET_NAME_LIST, &body, &body_n) != 0) return IEC_ERR_PARSE;
      if (cli_tags_only(body, body_n, ok, 2) != 0) return IEC_ERR_PARSE; /* GetNameList 应答只能带名单和 moreFollows */
      if (cli_count_tag(body, body_n, 0x81) > 1) return IEC_ERR_PARSE; /* moreFollows 最多一次 */
      if (names_list_ok(body, body_n) != 0) return IEC_ERR_PARSE; /* 名单里只能是名字 */
    }
    {
      int wr = walk_vis_ex(resp, n, buf, cap, &used, &idx, 0, after, sizeof(after));
      if (wr == -2) return IEC_ERR_PARSE;
      if (wr != 0) return IEC_ERR_ARG;
    }
    more = names_more(resp, n, 1);
    if (more < 0) return IEC_ERR_PARSE; /* GetNameList moreFollows 必须 1 字节 */
    total += idx;
    if (used == before && more) return IEC_ERR_STATE; /* 页没有推进，后面的名字不能丢 */
    pages++;
  } while (more && pages < 4096);
  if (more) return IEC_ERR_STATE;
  if (count) *count = total;
  return IEC_OK;
}

/* 收集 Journal-Variable 里的 MMS Data。SEQUENCE 第一项必须是 VisibleString 名。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；used 已写入。 */
static int walk_jvars(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *used) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x30) {
      IecRd one;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      int saw = 0, ndata = 0;
      uint8_t id[8];
      size_t idn = 0;
      int je;
      one.p = v;
      one.n = l;
      one.off = 0;
      if (iec_rd_tlv(&one, &t2, &v2, &l2) != 0) return -1;
      if (t2 == 0x80) {
        je = journal_entry_id(v, l, id, &idn);
        if (je != 0) return -1; /* JournalEntry 必须带齐时间和内容 */
        if (walk_jvars(v, l, dst, cap, used) != 0) return -1; /* 进条目里找 listOfVariables */
        continue;
      }
      one.off = 0;
      while (one.off < one.n) {
        size_t start = one.off;
        size_t tlv_n;
        if (iec_rd_tlv(&one, &t2, &v2, &l2) != 0) return -1;
        if (!saw && (t2 == IEC_ASN_VISIBLE || t2 == IEC_ASN_GRAPHIC)) {
          if (l2 == 0 || !iec_vis_charset_ok(v2, l2)) return -1; /* 变量名不能空，且只能 ISO 646 */
          saw = 1;
          continue;
        }
        if (!saw) return -1;
        if (ndata) return -1; /* Journal-Variable 名字后面只能有一条 Data */
        if (!mms_data_tag(t2)) return -1; /* 名字后面必须是 MMS Data */
        tlv_n = one.off - start;
        if (!used || *used + tlv_n > cap) return -1;
        if (dst && tlv_n) memcpy(dst + *used, one.p + start, tlv_n);
        *used += tlv_n;
        ndata = 1;
      }
      if (!saw || !ndata) return -1;
      continue;
    }
    if (tag & 0x20) {
      if (walk_jvars(v, l, dst, cap, used) != 0) return -1;
    } else if (tag != 0x02 && tag != 0x80 && tag != 0x81 && tag != 0x83)
      return -1; /* 日志变量扫描里除 invoke、时间和注解外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* 收集日志 annotation（标签 0x83）。
   p 当前缓冲；n 长度或个数；buf 多行名字缓冲；cap 缓冲容量；used 已用字节。 */
static int walk_ann(const uint8_t *p, size_t n, char *buf, size_t cap, size_t *used) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x83) {
      if (!buf || !cap || *used + l + 2 >= cap) return -1;
      if (l && !iec_vis_charset_ok(v, l)) return -1; /* Journal annotation 是 VisibleString */
      if (l) memcpy(buf + *used, v, l);
      *used += l;
      buf[(*used)++] = '\n';
      buf[*used] = 0;
    } else if (tag == 0x30) {
      uint8_t id[8];
      size_t idn = 0;
      int je = journal_entry_id(v, l, id, &idn);
      if (je == -1) return -1; /* JournalEntry 必须带齐时间和内容 */
      if (je == 0) {
        if (walk_ann(v, l, buf, cap, used) != 0) return -1;
        continue;
      }
      continue; /* Journal-Variable 里的 BOOLEAN 也是 0x83，不当注解 */
    } else if (tag & 0x20) {
      if (walk_ann(v, l, buf, cap, used) != 0) return -1;
    } else if (tag != 0x02 && tag != 0x80 && tag != 0x81)
      return -1; /* 注解扫描里除 invoke、时间和翻页标志外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* 列出数据集名。buf 每行一个 LN$数据集。
   client 客户端句柄；domain MMS 域名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_dataset_names(IecClient *client, const char *domain, char *buf, size_t cap) {
  return iec_client_names_of(client, domain, IEC_NAME_DATASET, buf, cap);
}

/* 成功 AccessResult 必须是 MMS Data 标签。ENUMERATED 0x0A 也收下。 */
static int mms_data_tag(uint8_t tag) {
  return tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_BITSTR || tag == IEC_MMS_DATA_INT ||
         tag == IEC_MMS_DATA_UINT || tag == IEC_MMS_DATA_FLOAT || tag == IEC_MMS_DATA_OCTET ||
         tag == IEC_MMS_DATA_VIS || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_UTC ||
         tag == IEC_MMS_DATA_BTIME || tag == IEC_MMS_DATA_ARRAY || tag == IEC_MMS_DATA_STRUCT ||
         tag == IEC_ASN_ENUMERATED;
}

static int take_one_ar(const uint8_t *p, size_t start, size_t end, uint8_t tag, const uint8_t *v, size_t l,
                       uint8_t *dst, size_t cap, size_t *used, int *got) {
  size_t tlv_n;
  if (tag == 0x80) {
    uint32_t da = 0;
    if (iec_rd_uint(v, l, &da) != 0) return IEC_ERR_PARSE;
    return da_to_err(da);
  }
  /* 少数装置把成功 Data 包在 0xA0 里；里面是 Data，不能再当列表拆。 */
  if (tag == 0xA0) {
    IecRd in;
    uint8_t t2;
    const uint8_t *v2;
    size_t l2;
    int da = access_result_walk(v, l); /* 0xA0 包里的失败码，不是整帧服务体 */
    if (da != IEC_OK) return da;
    in.p = v;
    in.n = l;
    in.off = 0;
    while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
      if (!mms_data_tag(t2) && t2 != 0x80) return IEC_ERR_PARSE; /* 包里只能是 Data 或失败码 */
    }
    if (in.off != in.n) return IEC_ERR_PARSE;
    if (!used || *used + l > cap) return IEC_ERR_ARG;
    if (dst && l) memcpy(dst + *used, v, l);
    *used += l;
    if (got) (*got)++;
    return IEC_OK;
  }
  if (!mms_data_tag(tag)) return IEC_ERR_PARSE; /* 成功结果必须是 MMS Data */
  tlv_n = end - start;
  if (!used || *used + tlv_n > cap) return IEC_ERR_ARG;
  if (dst && tlv_n) memcpy(dst + *used, p + start, tlv_n);
  *used += tlv_n;
  if (got) (*got)++;
  return IEC_OK;
}

/* 遍历 listOfAccessResult。本库把 Data 直接写进列表；失败是 0x80。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；used 已写入；got 成功条数。 */
static int take_access_list(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *used, int *got) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (rd.off < rd.n) {
    size_t start = rd.off;
    int rc;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) return IEC_ERR_PARSE;
    rc = take_one_ar(p, start, rd.off, tag, v, l, dst, cap, used, got);
    if (rc != IEC_OK) return rc;
  }
  return IEC_OK;
}

/* 在 Read-Response 里找列表。本库用 0xA0；ISO 9506 的 [1] 是 0xA1。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；used 已写入；got 成功条数。 */
static int take_read_a4(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *used, int *got) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  const uint8_t *a0 = NULL, *a1 = NULL;
  size_t a0n = 0, a1n = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA1) {
      if (a1) return IEC_ERR_PARSE; /* 访问结果列表只能出现一次 */
      a1 = v;
      a1n = l;
    } else if (tag == 0xA0) {
      if (a0) return IEC_ERR_PARSE;
      a0 = v;
      a0n = l;
    } else
      return IEC_ERR_PARSE; /* Read 服务体只能带变量表或访问结果列表 */
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  if (a1) return take_access_list(a1, a1n, dst, cap, used, got);
  if (a0) return take_access_list(a0, a0n, dst, cap, used, got);
  return IEC_ERR_PARSE;
}

/* 从确认读响应取出全部访问结果。结构 Data 0xA2 整段拷贝，不当列表拆。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；used 已写入；got 成功条数。 */
static int take_read_walk(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *used, int *got) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int found = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA4) {
      int rc = take_read_a4(v, l, dst, cap, used, got);
      if (rc != IEC_OK) return rc;
      found = 1;
    } else if (tag & 0x20) {
      int rc = take_read_walk(v, l, dst, cap, used, got);
      if (rc != IEC_OK) return rc;
      if (got && *got > 0) found = 1;
    } else if (tag != 0x02)
      return IEC_ERR_PARSE; /* 读应答里除 invoke 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  (void)found;
  return IEC_OK;
}

/* 从读响应取出全部访问结果。
   p 当前缓冲；n 长度或个数；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
static int take_read_list_n(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *out_len, int want) {
  size_t used = 0;
  int got = 0;
  int rc;
  uint8_t tmp[IEC_MMS_RX_CAP];
  if (out_len) *out_len = 0;
  if (!dst) {
    dst = tmp;
    cap = sizeof(tmp); /* 只数条数 */
  }
  rc = take_read_walk(p, n, dst, cap, &used, &got);
  if (rc != IEC_OK) return rc;
  if (got < 1) return IEC_ERR_PARSE;
  if (want > 0 && got != want) return IEC_ERR_PARSE; /* 访问结果条数必须对上请求 */
  if (out_len) *out_len = used;
  return IEC_OK;
}

static int take_read_list(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *out_len) {
  return take_read_list_n(p, n, dst, cap, out_len, 0);
}

/* GetDataSetValues。item 是 LN$数据集；dst 装成员 MMS Data；out_len 写长度。
   先拉目录，访问结果条数必须等于成员数。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_read_dataset(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap,
                            size_t *out_len) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  char dir[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc, nmem = 0, i;
  if (!client || !client->open || !item) return IEC_ERR_ARG;
  rc = iec_client_dataset_dir(client, domain, item, dir, sizeof(dir));
  if (rc != IEC_OK) return rc;
  for (i = 0; dir[i]; i++)
    if (dir[i] == '\n') nmem++;
  if (nmem < 1) return IEC_ERR_PARSE; /* 数据集至少要有一个成员 */
  memset(&req, 0, sizeof(req));
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_dataset_read_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  rc = mms_resp_err(resp, n);
  if (rc != IEC_OK) return rc;
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_READ) != 0) return IEC_ERR_PARSE;
  if (read_svc_ok(resp, n) != 0) return IEC_ERR_PARSE; /* 读应答服务体只能带访问结果列表 */
  rc = take_read_list_n(resp, n, dst, cap, out_len, nmem); /* 结果条数必须等于成员数 */
  if (rc != IEC_OK) return rc;
  if (out_len && *out_len > 0 && dst && dst[0] == 0x80) return IEC_ERR_NOT_FOUND;
  return IEC_OK;
}

/* 在 GetNamedVariableListAttributes 应答服务 0xAC 顶层找 1 字节 mmsDeletable。
   不能走进成员 ObjectName，否则 vmdSpecific 名字 0x80 会被当成删除标志。
   p 当前缓冲；n 长度；saw 见过则置 1。 */
static int dsdir_deletable(const uint8_t *p, size_t n, int *saw) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xAC) {
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      int saw80 = 0, saw_list = 0;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
        if (t2 == 0x80) {
          if (l2 != 1) return -1; /* mmsDeletable 必须 1 字节 BOOLEAN */
          if (saw80) return -1; /* mmsDeletable 只能出现一次 */
          saw80 = 1;
        } else if (t2 == 0xA1) {
          if (saw_list) return -1; /* 成员表只能出现一次 */
          saw_list = 1;
        } else
          return -1; /* 数据集目录服务体只能带 mmsDeletable 和成员表 */
      }
      if (in.off != in.n || !saw80 || !saw_list) return -1;
      if (rd.off != rd.n) return -1; /* 数据集目录服务后面不能再夹别的项 */
      if (saw) *saw = 1;
      return 0;
    }
    if (tag & 0x20) {
      if (dsdir_deletable(v, l, saw) == 0) {
        if (rd.off != rd.n) return -1; /* 装数据集目录的结构后面不能再夹别的项 */
        return 0;
      }
    } else if (tag != 0x02)
      return -1; /* 确认 PDU 里除 invoke 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

/* GetVariableAccessAttributes 应答必须带 1 字节 mmsDeletable（服务 0xA6 里的 0x80）。
   p 当前缓冲；n 长度。 */
static int gvaa_mms_del(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA6) {
      IecRd in;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      int saw = 0, saw_ty = 0;
      in.p = v;
      in.n = l;
      in.off = 0;
      while (iec_rd_tlv(&in, &t2, &v2, &l2) == 0) {
        if (t2 == 0x80) {
          if (l2 != 1) return -1; /* mmsDeletable 必须 1 字节 BOOLEAN */
          if (saw) return -1; /* mmsDeletable 只能出现一次 */
          saw = 1;
        } else if (t2 == IEC_MMS_DATA_BOOL || t2 == IEC_MMS_DATA_BITSTR || t2 == IEC_MMS_DATA_INT ||
                   t2 == IEC_MMS_DATA_UINT || t2 == IEC_MMS_DATA_FLOAT || t2 == IEC_MMS_DATA_OCTET ||
                   t2 == IEC_MMS_DATA_VIS || t2 == IEC_MMS_DATA_UTF8 || t2 == IEC_MMS_DATA_UTC ||
                   t2 == IEC_MMS_DATA_BTIME || t2 == IEC_MMS_DATA_ARRAY || t2 == IEC_MMS_DATA_STRUCT ||
                   t2 == IEC_ASN_ENUMERATED) {
          if (saw_ty) return -1; /* 类型描述只能出现一次 */
          saw_ty = 1;
        } else
          return -1; /* GVAA 服务体只能带 mmsDeletable 和类型描述 */
      }
      if (in.off != in.n || !saw || !saw_ty) return -1;
      if (rd.off != rd.n) return -1; /* GVAA 服务后面不能再夹别的项 */
      return 0;
    }
    if (tag & 0x20) {
      if (gvaa_mms_del(v, l) == 0) {
        if (rd.off != rd.n) return -1; /* 装 GVAA 的结构后面不能再夹别的项 */
        return 0;
      }
    } else if (tag != 0x02)
      return -1; /* 确认 PDU 里除 invoke 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

/* GetDataSetDirectory。item 是 LN$数据集；buf 每行一个成员 MMS 名。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_dataset_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  size_t used = 0;
  int idx = 0;
  if (!client || !client->open || !item) return IEC_ERR_ARG;
  memset(&req, 0, sizeof(req));
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_list_attr_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_GET_LIST_ATTR) != 0) return IEC_ERR_PARSE;
  {
    const uint8_t *body = NULL;
    size_t body_n = 0;
    static const uint8_t ok[] = {0x80, 0xA1};
    if (confirmed_svc_body(resp, n, IEC_MMS_GET_LIST_ATTR, &body, &body_n) != 0) return IEC_ERR_PARSE;
    if (cli_tags_only(body, body_n, ok, 2) != 0) return IEC_ERR_PARSE; /* 数据集目录只能带 mmsDeletable 和成员表 */
    if (cli_count_tag(body, body_n, 0x80) != 1) return IEC_ERR_PARSE; /* mmsDeletable 必须出现一次 */
    if (dsdir_list_ok(body, body_n) != 0) return IEC_ERR_PARSE; /* 成员 SEQUENCE 必须带 ObjectName */
  }
  if (buf && cap) buf[0] = 0;
  {
    int wr = walk_vis(resp, n, buf, cap, &used, &idx, 1);
    if (wr == -2) return IEC_ERR_PARSE;
    if (wr != 0) return IEC_ERR_ARG;
  }
  if (idx & 1) return IEC_ERR_PARSE; /* 数据集目录必须是域名、成员名成对 */
  {
    int saw_del = 0;
    if (dsdir_deletable(resp, n, &saw_del) != 0 || !saw_del)
      return IEC_ERR_PARSE; /* GetNamedVariableListAttributes 必须带 1 字节 mmsDeletable */
  }
  return IEC_OK;
}

/* 发出确认请求。成功必须是对应服务号的空响应。req 用完释放。
   client 客户端句柄；req 请求缓冲，用完释放；want_svc 期望的服务号。 */
static int submit_confirmed_null(IecClient *client, IecBuf *req, uint32_t want_svc) {
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t invoke = 0, svc = 0;
  const uint8_t *body = NULL;
  size_t body_n = 0;
  if (!client || !client->open) {
    iec_buf_free(req);
    return IEC_ERR_ARG;
  }
  rc = roundtrip(client, req->data, req->len, resp, sizeof(resp), &n);
  iec_buf_free(req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n) || n < 2 || resp[0] != IEC_MMS_PDU_CONFIRMED_RESP) return IEC_ERR_PARSE;
  rd.p = resp;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_CONFIRMED_RESP) return IEC_ERR_PARSE;
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  rd.p = v;
  rd.n = l;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != 0x02) return IEC_ERR_PARSE;
  if (iec_rd_uint(v, l, &invoke) != 0) return IEC_ERR_PARSE;
  (void)invoke;
  if (iec_rd_svc(&rd, &svc, &body, &body_n) != 0) return IEC_ERR_PARSE;
  if (rd.off != rd.n) return IEC_ERR_PARSE; /* 确认响应服务后面不能剩半截 */
  if (svc != want_svc) return IEC_ERR_PARSE; /* 服务号必须对上本次请求 */
  if (body_n) return IEC_ERR_PARSE; /* ISO 空响应不能再夹内容 */
  return IEC_OK;
}

/* CreateDataSet。members 是 nmem 个成员 MMS 名。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；members 数据集成员名；nmem 成员个数。 */
int iec_client_create_dataset(IecClient *client, const char *domain, const char *item, const char *const *members,
                              int nmem) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !item || nmem < 1 || !members) return IEC_ERR_ARG; /* CreateDataSet 至少要有一个成员 */
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  {
    int k;
    for (k = 0; k < nmem; k++)
      if (!members[k] || !members[k][0] ||
          !iec_vis_charset_ok((const uint8_t *)members[k], strlen(members[k])))
        return IEC_ERR_TYPE; /* 成员名不能空，且只能 ISO 646 可打印 */
  }
  iec_mms_define_list_request(&req, client->invoke++, domain, item, members, nmem);
  return submit_confirmed_null(client, &req, IEC_MMS_DEFINE_LIST); /* DefineNamedVariableList 成功是空响应 */
}

/* SetDataSetValues。values/len 是各成员 MMS Data 依次拼接。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；values MMS Data 拼接；len 字节长度。 */
int iec_client_write_dataset(IecClient *client, const char *domain, const char *item, const uint8_t *values, size_t len) {
  IecBuf req;
  int nt = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !item || !values || !len) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  if (count_data_tlvs(values, len, &nt) != 0 || nt < 1) return IEC_ERR_PARSE; /* 写入 Data 必须刚好是若干条 TLV */
  iec_mms_dataset_write_request(&req, client->invoke++, domain, item, values, len);
  return submit_write_n(client, &req, nt); /* 写结果条数必须等于写入的 Data 条数 */
}

/* 收集 DeleteNamedVariableList 应答里的 matched(0x80) 和 deleted(0x81)。
   p 当前缓冲；n 长度；matched/deleted 写出；saw_m/saw_d 见过则置 1。 */
static int del_ds_counts(const uint8_t *p, size_t n, uint32_t *matched, uint32_t *deleted, int *saw_m, int *saw_d) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (saw_m && *saw_m) return -1; /* numberMatched 只能出现一次 */
      if (iec_rd_uint(v, l, matched) != 0) return -1;
      if (saw_m) *saw_m = 1;
    } else if (tag == 0x81) {
      if (saw_d && *saw_d) return -1; /* numberDeleted 只能出现一次 */
      if (iec_rd_uint(v, l, deleted) != 0) return -1;
      if (saw_d) *saw_d = 1;
    } else if (tag & 0x20) {
      if (del_ds_counts(v, l, matched, deleted, saw_m, saw_d) != 0) return -1;
    } else if (tag != 0x02)
      return -1; /* DeleteDataSet 应答里除 invoke 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* DeleteDataSet。item 是 LN$数据集。没删掉时返回失败。
   client 客户端句柄；domain MMS 域名；item MMS 对象名。 */
int iec_client_delete_dataset(IecClient *client, const char *domain, const char *item) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  uint32_t matched = 0, deleted = 0;
  int saw_m = 0, saw_d = 0;
  if (!client || !client->open || !item) return IEC_ERR_ARG;
  memset(&req, 0, sizeof(req));
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_delete_list_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_DELETE_LIST) != 0) return IEC_ERR_PARSE;
  {
    static const uint8_t ok[] = {0x80, 0x81};
    const uint8_t *body = NULL;
    size_t body_n = 0;
    if (svc_tags_ok(resp, n, IEC_MMS_DELETE_LIST, ok, 2) != 0) return IEC_ERR_PARSE; /* 只能带匹配数和删除数 */
    if (confirmed_svc_body(resp, n, IEC_MMS_DELETE_LIST, &body, &body_n) != 0) return IEC_ERR_PARSE;
    if (cli_count_tag(body, body_n, 0x80) != 1 || cli_count_tag(body, body_n, 0x81) != 1)
      return IEC_ERR_PARSE; /* numberMatched 和 numberDeleted 各必须一次 */
  }
  if (del_ds_counts(resp, n, &matched, &deleted, &saw_m, &saw_d) != 0) return IEC_ERR_PARSE;
  if (!saw_m || !saw_d) return IEC_ERR_PARSE; /* 必须带 numberMatched 和 numberDeleted */
  return matched && deleted ? IEC_OK : IEC_ERR;
}

/* Status 服务体：0x80 逻辑、0x81 物理各一次，可选 0x82 localDetail。
   p 服务内容；n 长度；logical/physical 写出。 */
static int take_status_body(const uint8_t *p, size_t n, uint32_t *logical, uint32_t *physical) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got_l = 0, got_p = 0, got_d = 0;
  uint32_t lg = 0, ph = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (got_l) return -1; /* logical 只能出现一次 */
      if (iec_rd_uint(v, l, &lg) != 0 || lg > 3) return -1; /* vmdLogicalStatus 只能 0 到 3 */
      got_l = 1;
    } else if (tag == 0x81) {
      if (got_p) return -1; /* physical 只能出现一次 */
      if (iec_rd_uint(v, l, &ph) != 0 || ph > 3) return -1; /* vmdPhysicalStatus 只能 0 到 3 */
      got_p = 1;
    } else if (tag == 0x82) {
      if (got_d) return -1; /* localDetail 只能出现一次 */
      got_d = 1; /* ISO 可选 localDetail [2] */
    } else
      return -1; /* Status 里不认识的标签失败 */
  }
  if (rd.off != rd.n) return -1;
  if (!got_l || !got_p) return -1;
  if (logical) *logical = lg;
  if (physical) *physical = ph;
  return 0;
}

/* 在确认响应里找 Status 服务 0xA0。
   p PDU；n 长度。 */
static int take_status(const uint8_t *p, size_t n, uint32_t *logical, uint32_t *physical) {
  IecRd rd, inner;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_CONFIRMED_RESP) return -1;
  if (rd.off != rd.n) return -1;
  inner.p = v;
  inner.n = l;
  inner.off = 0;
  if (iec_rd_tlv(&inner, &tag, &v, &l) != 0 || tag != 0x02) return -1;
  if (iec_rd_tlv(&inner, &tag, &v, &l) != 0 || tag != 0xA0) return -1;
  if (inner.off != inner.n) return -1; /* Status 服务后面不能剩半截 */
  return take_status_body(v, l, logical, physical);
}

/* 收集上下文标签 0x80 的无符号数。max 是 vals 容量。
   p 当前缓冲；n 长度或个数；vals 无符号数组；nv 已填个数；max 数组容量。 */
static int walk_ctx_uint(const uint8_t *p, size_t n, uint32_t *vals, int *nv, int max) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (*nv >= max) return -1; /* 0x80 个数不能超过调用方上限 */
      if (iec_rd_uint(v, l, &vals[*nv]) != 0) return -1;
      (*nv)++;
    } else if (tag & 0x20) {
      if (walk_ctx_uint(v, l, vals, nv, max) != 0) return -1;
    } else if (tag != 0x02 && tag != 0x81)
      return -1; /* 除 invoke 和 moreFollows/lastModified 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* fileOpen。name 是文件名；frsm 写出句柄；size 写出长度，可空。应答必须带 frsmID 和 sizeOfFile。
   client 客户端句柄；name 名字；frsm 文件句柄；size 文件长度，可空。 */
int iec_client_file_open(IecClient *client, const char *name, int32_t *frsm, uint32_t *size) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  uint32_t vals[4];
  int nv = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !name) return IEC_ERR_ARG;
  if (!name[0] || !iec_vis_charset_ok((const uint8_t *)name, strlen(name)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  iec_mms_file_open_request(&req, client->invoke++, name);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_FILE_OPEN) != 0) return IEC_ERR_PARSE;
  {
    static const uint8_t ok[] = {0x80, 0xA1};
    if (svc_tags_ok(resp, n, IEC_MMS_FILE_OPEN, ok, 2) != 0) return IEC_ERR_PARSE; /* 只能带 frsmID 和文件属性 */
    {
      const uint8_t *body = NULL;
      size_t body_n = 0;
      if (confirmed_svc_body(resp, n, IEC_MMS_FILE_OPEN, &body, &body_n) != 0) return IEC_ERR_PARSE;
      if (cli_count_tag(body, body_n, 0x80) != 1) return IEC_ERR_PARSE; /* frsmID 必须出现一次 */
      if (cli_count_tag(body, body_n, 0xA1) != 1) return IEC_ERR_PARSE; /* FileAttributes 必须出现一次 */
    }
  }
  if (walk_ctx_uint(resp, n, vals, &nv, 4) != 0) return IEC_ERR_PARSE;
  if (nv != 2) return IEC_ERR_PARSE; /* FileOpen 应答只能有 frsmID 和 sizeOfFile 两个 0x80 */
  {
    const uint8_t *body = NULL;
    size_t body_n = 0;
    IecRd rd;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    int saw_attr = 0;
    if (confirmed_svc_body(resp, n, IEC_MMS_FILE_OPEN, &body, &body_n) != 0) return IEC_ERR_PARSE;
    rd.p = body;
    rd.n = body_n;
    rd.off = 0;
    while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
      if (tag == 0xA1) {
        if (saw_attr) return IEC_ERR_PARSE; /* FileAttributes 只能出现一次 */
        if (file_attr_has_size(v, l) != 0) return IEC_ERR_PARSE; /* 文件属性必须带 sizeOfFile */
        saw_attr = 1;
      }
    }
    if (rd.off != rd.n || !saw_attr) return IEC_ERR_PARSE;
  }
  if (frsm) *frsm = (int32_t)vals[0];
  if (size) *size = vals[1];
  return IEC_OK;
}

/* 从 FileRead 应答取出 fileData(0x80) 和 moreFollows(0x81)。高位服务标签要一直往里走。
   p 当前缓冲；n 长度；dst/cap/out_len/more 同 file_read；got/saw_more 写出。 */
static int take_file_read(const uint8_t *p, size_t n, uint8_t *dst, size_t cap, size_t *out_len, int *more, int *got,
                          int *saw_more) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (got && *got) return IEC_ERR_PARSE; /* fileData 只能出现一次 */
      if (dst && l > cap) return IEC_ERR_ARG;
      if (dst && l) memcpy(dst, v, l);
      if (out_len) *out_len = l;
      if (got) *got = 1;
    } else if (tag == 0x81) {
      if (l != 1) return IEC_ERR_PARSE; /* fileRead moreFollows 必须 1 字节 */
      if (saw_more && *saw_more) return IEC_ERR_PARSE; /* moreFollows 只能出现一次 */
      if (more) *more = v[0] ? 1 : 0;
      if (saw_more) *saw_more = 1;
    } else if (tag & 0x20) {
      int rc = take_file_read(v, l, dst, cap, out_len, more, got, saw_more);
      if (rc != IEC_OK) return rc;
    } else if (tag != 0x02)
      return IEC_ERR_PARSE; /* 确认 PDU 里除 invoke 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* fileRead。frsm 是打开句柄；more 非 0 表示还有后续块。moreFollows 没带时按 ISO 缺省 TRUE。
   client 客户端句柄；frsm 文件句柄；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空；more 还有后续，可空。 */
int iec_client_file_read(IecClient *client, int32_t frsm, uint8_t *dst, size_t cap, size_t *out_len, int *more) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  int got = 0, saw_more = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) return IEC_ERR_ARG;
  iec_mms_file_read_request(&req, client->invoke++, frsm);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_FILE_READ) != 0) return IEC_ERR_PARSE;
  {
    const uint8_t *body = NULL;
    size_t body_n = 0;
    static const uint8_t ok[] = {0x80, 0x81};
    if (confirmed_svc_body(resp, n, IEC_MMS_FILE_READ, &body, &body_n) != 0) return IEC_ERR_PARSE;
    if (cli_tags_only(body, body_n, ok, 2) != 0) return IEC_ERR_PARSE; /* FileRead 应答只能带 fileData 和 moreFollows */
    if (cli_count_tag(body, body_n, 0x80) != 1) return IEC_ERR_PARSE; /* fileData 必须出现一次 */
    if (cli_count_tag(body, body_n, 0x81) > 1) return IEC_ERR_PARSE; /* moreFollows 最多一次 */
  }
  if (out_len) *out_len = 0;
  if (more) *more = 0;
  rc = take_file_read(resp, n, dst, cap, out_len, more, &got, &saw_more);
  if (rc != IEC_OK) return rc;
  if (!got) return IEC_ERR_PARSE;
  if (!saw_more && more) *more = 1; /* ISO FileRead-Response.moreFollows 缺省 TRUE */
  return IEC_OK;
}

/* fileClose。frsm 是打开句柄。请求必须带 frsmID。
   client 客户端句柄；frsm 文件句柄。 */
int iec_client_file_close(IecClient *client, int32_t frsm) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) return IEC_ERR_ARG;
  iec_mms_file_close_request(&req, client->invoke++, frsm);
  return submit_confirmed_null(client, &req, IEC_MMS_FILE_CLOSE); /* FileClose 成功是空响应 */
}

/* fileDelete。name 是文件名。
   client 客户端句柄；name 名字。 */
int iec_client_file_delete(IecClient *client, const char *name) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !name) return IEC_ERR_ARG;
  if (!name[0] || !iec_vis_charset_ok((const uint8_t *)name, strlen(name)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  iec_mms_file_delete_request(&req, client->invoke++, name);
  return submit_confirmed_null(client, &req, IEC_MMS_FILE_DELETE); /* FileDelete 成功是空响应 */
}

/* fileRename。from 本段起始成员，to 新名。
   client 客户端句柄；from 本段起始成员；to 新名。 */
int iec_client_file_rename(IecClient *client, const char *from, const char *to) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !from || !to) return IEC_ERR_ARG;
  if (!from[0] || !to[0] || !iec_vis_charset_ok((const uint8_t *)from, strlen(from)) ||
      !iec_vis_charset_ok((const uint8_t *)to, strlen(to)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  iec_mms_file_rename_request(&req, client->invoke++, from, to);
  return submit_confirmed_null(client, &req, IEC_MMS_FILE_RENAME); /* FileRename 成功是空响应 */
}

/* fileDirectory。buf 每行一个文件名。会跟 continueAfter 直到 moreFollows 为假。
   client 客户端句柄；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_file_dir(IecClient *client, char *buf, size_t cap) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  size_t used = 0;
  int idx = 0;
  char after[IEC_MMS_ITEM_MAX];
  int pages = 0, more = 0;
  after[0] = 0;
  if (!client || !client->open) return IEC_ERR_ARG;
  if (buf && cap) buf[0] = 0;
  do {
    memset(&req, 0, sizeof(req));
    iec_mms_file_dir_request(&req, client->invoke++, NULL, after[0] ? after : NULL);
    rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
    iec_buf_free(&req);
    if (rc != IEC_OK) return rc;
    {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
    if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
    if (confirmed_has_svc(resp, n, IEC_MMS_FILE_DIR) != 0) return IEC_ERR_PARSE;
    {
      const uint8_t *body = NULL;
      size_t body_n = 0;
      static const uint8_t ok[] = {0xA0, 0x81};
      if (confirmed_svc_body(resp, n, IEC_MMS_FILE_DIR, &body, &body_n) != 0) return IEC_ERR_PARSE;
      if (cli_tags_only(body, body_n, ok, 2) != 0) return IEC_ERR_PARSE; /* 文件目录只能带条目表和 moreFollows */
      if (cli_count_tag(body, body_n, 0x81) > 1) return IEC_ERR_PARSE; /* moreFollows 最多一次 */
      if (file_dir_list_ok(body, body_n) != 0) return IEC_ERR_PARSE; /* 文件目录条目必须带文件名和 FileAttributes */
    }
    {
      int wr = walk_vis_ex(resp, n, buf, cap, &used, &idx, 0, after, sizeof(after));
      if (wr == -2) return IEC_ERR_PARSE;
      if (wr != 0) return IEC_ERR_ARG;
    }
    more = names_more(resp, n, 0); /* 文件目录 lastModified 也是 0x81，只认 1 字节 moreFollows */
    if (more < 0) return IEC_ERR_PARSE;
    if (more && idx < 1) return IEC_ERR_STATE; /* 页没有推进，后面的文件不能丢 */
    pages++;
  } while (more && pages < 4096);
  if (more) return IEC_ERR_STATE;
  return IEC_OK;
}

/* GetServerDirectory / 文件目录。kind 见 IEC_DIR_*。
   client 客户端句柄；kind 种类；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_directory(IecClient *client, int kind, char *buf, size_t cap) {
  if (!client || !client->open) return IEC_ERR_ARG;
  if (kind == IEC_DIR_FILE) return iec_client_file_dir(client, buf, cap);
  if (kind == IEC_DIR_LOG) return iec_client_names_of(client, NULL, IEC_NAME_LOG, buf, cap);
  if (kind == IEC_DIR_LD) return iec_client_names_of(client, NULL, IEC_NAME_LD, buf, cap);
  return IEC_ERR_ARG;
}

/* 在 fileDirectory 的 FileAttributes 序列里取 size(0x80) 和 lastModified(0x81)。
   p 当前缓冲；n 长度或个数；size 文件长度，可空；mtime 修改时间，可空。 */
static int take_file_attr(const uint8_t *p, size_t n, uint32_t *size, uint32_t *mtime) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t sz = 0, mt = 0;
  int got_sz = 0, got_mt = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (got_sz) return -1; /* sizeOfFile 只能出现一次 */
      if (iec_rd_uint(v, l, &sz) != 0) return -1;
      got_sz = 1;
    } else if (tag == 0x81 && l == 1) {
      continue; /* 文件目录 moreFollows 不当 lastModified */
    } else if (tag == 0x81) {
      /* lastModified 必须是 GeneralizedTime YYYYMMDDHHMMSSZ，不截断。 */
      unsigned y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0;
      char tmp[32];
      size_t i;
      if (got_mt) return -1; /* lastModified 只能出现一次 */
      if (l < 15 || l >= sizeof(tmp) || v[l - 1] != 'Z') return -1;
      for (i = 0; i + 1 < l; i++)
        if (v[i] < '0' || v[i] > '9') return -1;
      memcpy(tmp, v, l);
      tmp[l] = 0;
      if (sscanf(tmp, "%4u%2u%2u%2u%2u%2u", &y, &mo, &d, &h, &mi, &s) < 6 || y < 1970) return -1;
      if (mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || s > 60) return -1;
      mt = ((y - 1970u) * 365u + (mo - 1) * 30u + (d - 1)) * 86400u + h * 3600u + mi * 60u + s;
      if (!mt) mt = 1;
      got_mt = 1;
    }
    else if (tag == 0x02 || tag == IEC_ASN_VISIBLE || tag == IEC_ASN_GRAPHIC) {
      continue; /* invoke 和文件名 */
    } else if (tag & 0x20) {
      if (take_file_attr(v, l, size, mtime) == 0) return 0;
    } else
      return -1; /* FileAttributes 里不认识的标签失败 */
  }
  if (rd.off != rd.n) return -1;
  if (!got_sz) return -1;
  if (size) *size = sz;
  if (mtime) *mtime = mt;
  return 0;
}

/* GetFileAttributeValues。name 是文件名；size/mtime 可空。
   client 客户端句柄；name 名字；size 文件长度，可空；mtime 修改时间，可空。 */
int iec_client_file_attr(IecClient *client, const char *name, uint32_t *size, uint32_t *mtime) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !name) return IEC_ERR_ARG;
  if (!name[0] || !iec_vis_charset_ok((const uint8_t *)name, strlen(name)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  iec_mms_file_dir_request(&req, client->invoke++, name, NULL);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_FILE_DIR) != 0) return IEC_ERR_PARSE;
  {
    static const uint8_t ok[] = {0xA0, 0x81};
    if (svc_tags_ok(resp, n, IEC_MMS_FILE_DIR, ok, 2) != 0) return IEC_ERR_PARSE; /* 文件属性应答只能带条目表和 moreFollows */
    {
      const uint8_t *body = NULL;
      size_t body_n = 0;
      if (confirmed_svc_body(resp, n, IEC_MMS_FILE_DIR, &body, &body_n) != 0) return IEC_ERR_PARSE;
      if (cli_count_tag(body, body_n, 0x81) > 1) return IEC_ERR_PARSE; /* moreFollows 最多一次 */
      if (file_dir_list_ok(body, body_n) != 0) return IEC_ERR_PARSE; /* 文件目录条目必须带文件名和 FileAttributes */
    }
  }
  if (take_file_attr(resp, n, size, mtime) != 0) return IEC_ERR_NOT_FOUND;
  return IEC_OK;
}

/* ObtainFile。source 源文件，dest 服务端目标名。
   client 客户端句柄；source 源文件名；dest 目标文件名。 */
int iec_client_file_obtain(IecClient *client, const char *source, const char *dest) {
  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !source || !dest) return IEC_ERR_ARG;
  if (!source[0] || !dest[0] || !iec_vis_charset_ok((const uint8_t *)source, strlen(source)) ||
      !iec_vis_charset_ok((const uint8_t *)dest, strlen(dest)))
    return IEC_ERR_ARG; /* 文件名不能空，且只能 ISO 646 可打印 */
  iec_mms_file_obtain_request(&req, client->invoke++, source, dest);
  return submit_confirmed_null(client, &req, IEC_MMS_OBTAIN_FILE); /* ObtainFile 成功是空响应 */
}

/* GetFile：拼 FileOpen/FileRead/FileClose。name 是文件名。
   client 客户端句柄；name 名字；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_file_get(IecClient *client, const char *name, uint8_t *dst, size_t cap, size_t *out_len) {
  int32_t frsm = 0;
  uint32_t sz = 0;
  size_t used = 0;
  int more = 1;
  int rc;
  if (!client || !name || !dst) return IEC_ERR_ARG;
  rc = iec_client_file_open(client, name, &frsm, &sz);
  if (rc != IEC_OK) return rc;
  while (more) {
    size_t n = 0;
    if (used >= cap) {
      iec_client_file_close(client, frsm);
      return IEC_ERR_ARG;
    }
    rc = iec_client_file_read(client, frsm, dst + used, cap - used, &n, &more);
    if (rc != IEC_OK) {
      iec_client_file_close(client, frsm);
      return rc;
    }
    used += n;
    if (!n) more = 0;
  }
  rc = iec_client_file_close(client, frsm);
  if (out_len) *out_len = used;
  return rc;
}

/* 拼 MMS 属性名 LN$FC$CB$DA。
   dst 调用方缓冲；cap 缓冲容量；item MMS 对象名；attr 属性名。 */
static int cb_attr(char *dst, size_t cap, const char *item, const char *attr) {
  int w;
  if (!dst || cap == 0) return -1;
  w = snprintf(dst, cap, "%s$%s", item ? item : "", attr ? attr : "");
  if (w < 0 || (size_t)w >= cap) {
    dst[0] = 0;
    return -1;
  }
  return 0;
}

enum {
  CB_VIS = 0, /* 可见字符串，如 RptID、DatSet */
  CB_BOOL,    /* 布尔，如 RptEna、GoEna */
  CB_UINT,    /* 无符号整数，如 ConfRev、BufTm */
  CB_BIT      /* 位串，如 OptFlds、TrgOps */
};

/* Get*CBValues 字段表。新属性加一行。 */
typedef struct IecCbFld {
  const char *attr; /* DA 短名，如 RptID */
  size_t off;       /* 在 Iec*Info 里的偏移 */
  int kind;         /* 字段种类：可见串 / 布尔 / 无符号整数 / 位串 */
  size_t cap;       /* 可见串缓冲长度，其它种类为 0 */
} IecCbFld;

/* 按字段表逐项读控制块并填进 info。
   client 客户端句柄；domain MMS 域名；item 控制块 MMS 名；info 目标结构；f 字段表；nf 表项数。 */
static int fill_cb(IecClient *client, const char *domain, const char *item, void *info, const IecCbFld *f, int nf) {
  int i;
  char a[IEC_MMS_ITEM_MAX + 24];
  for (i = 0; i < nf; i++) {
    uint8_t *p = (uint8_t *)info + f[i].off;
    int rc = IEC_ERR;
    int bv = 0;
    if (cb_attr(a, sizeof(a), item, f[i].attr) != 0) return IEC_ERR_ARG;
    if (f[i].kind == CB_VIS)
      rc = iec_client_read_vis(client, domain, a, (char *)p, f[i].cap);
    else if (f[i].kind == CB_BOOL) {
      rc = iec_client_read_bool(client, domain, a, &bv);
      if (rc == IEC_OK) *(int *)p = bv;
    } else if (f[i].kind == CB_UINT)
      rc = iec_client_read_uint(client, domain, a, (uint32_t *)p);
    else if (f[i].kind == CB_BIT)
      rc = iec_client_read_bitstr(client, domain, a, (uint32_t *)p);
    if (rc != IEC_OK) return IEC_ERR;
  }
  return IEC_OK;
}

/* 读 PHYCOMADDR。GoCB 和 SVCB 共用。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；mac 目的 MAC；prio VLAN 优先级；vlan VLAN；appid APPID。 */
static int cb_dst(char *dst, size_t cap, const char *item) {
  if (item && strstr(item, "$DstAddress")) return iec_copy_str_fit(dst, cap, item);
  return cb_attr(dst, cap, item, "DstAddress");
}

int iec_client_read_phyaddr(IecClient *client, const char *domain, const char *item, uint8_t mac[6], uint8_t *prio,
                            uint16_t *vlan, uint16_t *appid) {
  char a[IEC_MMS_ITEM_MAX + 24];
  uint8_t resp[IEC_MMS_RX_CAP], data[256];
  size_t n = 0, dn = 0;
  if (!client || !item) return IEC_ERR_ARG;
  if (cb_dst(a, sizeof(a), item) != 0) return IEC_ERR_ARG;
  {
    int rc = submit_read(client, domain, a, resp, sizeof(resp), &n);
    if (rc != IEC_OK) return rc;
  }
  if (take_read_list(resp, n, data, sizeof(data), &dn) != IEC_OK) return IEC_ERR;
  if (iec_rd_phyaddr(data, dn, mac, prio, vlan, appid) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

int iec_client_write_phyaddr(IecClient *client, const char *domain, const char *item, const uint8_t mac[6],
                             uint8_t prio, uint16_t vlan, uint16_t appid) {
  IecBuf req;
  char a[IEC_MMS_ITEM_MAX + 24];
  memset(&req, 0, sizeof(req));
  if (!client || !item || !mac) return IEC_ERR_ARG;
  if (!iec_phyaddr_valid(mac, prio, vlan, appid)) return IEC_ERR_ARG;
  if (strstr(item, "$GO$") && appid > 0x3FFFu) return IEC_ERR_ARG; /* GOOSE APPID 只能 0000–3FFF */
  if ((strstr(item, "$MS$") || strstr(item, "$US$")) && (appid < 0x4000u || appid > 0x7FFFu))
    return IEC_ERR_ARG; /* 采样值 APPID 只能 4000–7FFF */
  if (cb_dst(a, sizeof(a), item) != 0) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_phyaddr_request(&req, client->invoke++, domain, a, mac, prio, vlan, appid);
  return submit_write(client, &req);
}

static int read_phyaddr(IecClient *client, const char *domain, const char *item, uint8_t mac[6], uint8_t *prio,
                        uint16_t *vlan, uint16_t *appid) {
  return iec_client_read_phyaddr(client, domain, item, mac, prio, vlan, appid);
}

static const IecCbFld kRcbF[] = {{"RptID", offsetof(IecRcbInfo, rpt_id), CB_VIS, IEC_OBJREF_MAX},
                                 {"DatSet", offsetof(IecRcbInfo, datset), CB_VIS, IEC_OBJREF_MAX},
                                 {"RptEna", offsetof(IecRcbInfo, enabled), CB_BOOL, 0},
                                 {"ConfRev", offsetof(IecRcbInfo, conf_rev), CB_UINT, 0},
                                 {"BufTm", offsetof(IecRcbInfo, buf_tm), CB_UINT, 0},
                                 {"IntgPd", offsetof(IecRcbInfo, intg_pd), CB_UINT, 0},
                                 {"OptFlds", offsetof(IecRcbInfo, optflds), CB_BIT, 0},
                                 {"TrgOps", offsetof(IecRcbInfo, trgops), CB_BIT, 0}};

static const IecCbFld kGoCbF[] = {{"GoID", offsetof(IecGoCbInfo, go_id), CB_VIS, IEC_VISID_MAX},
                                  {"DatSet", offsetof(IecGoCbInfo, datset), CB_VIS, IEC_OBJREF_MAX},
                                  {"GoEna", offsetof(IecGoCbInfo, enabled), CB_BOOL, 0},
                                  {"ConfRev", offsetof(IecGoCbInfo, conf_rev), CB_UINT, 0},
                                  {"MinTime", offsetof(IecGoCbInfo, min_ms), CB_UINT, 0},
                                  {"MaxTime", offsetof(IecGoCbInfo, max_ms), CB_UINT, 0}};

static const IecCbFld kSvCbBase[] = {{"DatSet", offsetof(IecSvCbInfo, datset), CB_VIS, IEC_OBJREF_MAX},
                                     {"SvEna", offsetof(IecSvCbInfo, enabled), CB_BOOL, 0},
                                     {"ConfRev", offsetof(IecSvCbInfo, conf_rev), CB_UINT, 0},
                                     {"SmpRate", offsetof(IecSvCbInfo, smp_rate), CB_UINT, 0},
                                     {"SmpSynch", offsetof(IecSvCbInfo, smp_synch), CB_UINT, 0}};

static const IecCbFld kSgCbF[] = {{"NumOfSG", offsetof(IecSgCbInfo, num), CB_UINT, 0},
                                  {"ActSG", offsetof(IecSgCbInfo, act), CB_UINT, 0},
                                  {"EditSG", offsetof(IecSgCbInfo, edit), CB_UINT, 0}};

static const IecCbFld kLcbF[] = {{"LogEna", offsetof(IecLcbInfo, enabled), CB_BOOL, 0},
                                 {"DatSet", offsetof(IecLcbInfo, datset), CB_VIS, IEC_OBJREF_MAX},
                                 {"LogRef", offsetof(IecLcbInfo, log_ref), CB_VIS, IEC_OBJREF_MAX},
                                 {"TrgOps", offsetof(IecLcbInfo, trgops), CB_BIT, 0},
                                 {"IntgPd", offsetof(IecLcbInfo, intg_pd), CB_UINT, 0},
                                 {"BufTm", offsetof(IecLcbInfo, buf_tm), CB_UINT, 0}};

/* GetBRCBValues / GetURCBValues。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；info 控制块取值。 */
int iec_client_get_rcb(IecClient *client, const char *domain, const char *item, IecRcbInfo *info) {
  char a[IEC_MMS_ITEM_MAX + 24];
  size_t on = 0;
  if (!client || !item || !info) return IEC_ERR_ARG;
  memset(info, 0, sizeof(*info));
  info->buffered = iec_item_has_fc(item, IEC_FC_BR);
  if (fill_cb(client, domain, item, info, kRcbF, (int)(sizeof(kRcbF) / sizeof(kRcbF[0]))) != IEC_OK) return IEC_ERR;
  cb_attr(a, sizeof(a), item, "SqNum");
  if (iec_client_read_uint(client, domain, a, &info->sq_num) != IEC_OK) return IEC_ERR;
  if (iec_edition_allows(client->edition, IEC_EDITION_2)) {
    cb_attr(a, sizeof(a), item, "ResvTms");
    if (iec_client_read_int(client, domain, a, &info->resv_tms) != IEC_OK) return IEC_ERR;
    cb_attr(a, sizeof(a), item, "Owner");
    on = 0;
    if (iec_client_read_octets(client, domain, a, info->owner, sizeof(info->owner), &on) != IEC_OK) return IEC_ERR;
    info->owner_n = (uint8_t)(on > sizeof(info->owner) ? sizeof(info->owner) : on);
  }
  cb_attr(a, sizeof(a), item, "EntryID");
  on = 0;
  if (info->buffered &&
      iec_client_read_octets(client, domain, a, info->entry_id, sizeof(info->entry_id), &on) != IEC_OK)
    return IEC_ERR;
  cb_attr(a, sizeof(a), item, "GI");
  if (iec_client_read_bool(client, domain, a, &info->gi) != IEC_OK) return IEC_ERR;
  cb_attr(a, sizeof(a), item, "PurgeBuf");
  if (info->buffered && iec_client_read_bool(client, domain, a, &info->purge_buf) != IEC_OK) return IEC_ERR;
  cb_attr(a, sizeof(a), item, "Resv");
  if (!info->buffered && iec_client_read_bool(client, domain, a, &info->resv) != IEC_OK) return IEC_ERR;
  cb_attr(a, sizeof(a), item, "TimeOfEntry");
  if (info->buffered && iec_client_read_utc(client, domain, a, info->entry_time) != IEC_OK)
    return IEC_ERR; /* TimeOfEntry 是 6 字节 BinaryTime，读成 UTC */
  return IEC_OK;
}

/* GetGoCBValues。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；info 控制块取值。 */
int iec_client_get_gocb(IecClient *client, const char *domain, const char *item, IecGoCbInfo *info) {
  if (!client || !item || !info) return IEC_ERR_ARG;
  memset(info, 0, sizeof(*info));
  if (fill_cb(client, domain, item, info, kGoCbF, (int)(sizeof(kGoCbF) / sizeof(kGoCbF[0]))) != IEC_OK) return IEC_ERR;
  {
    char a[IEC_MMS_ITEM_MAX + 24];
    if (iec_edition_allows(client->edition, IEC_EDITION_2)) {
      cb_attr(a, sizeof(a), item, "NdsCom");
      if (iec_client_read_bool(client, domain, a, &info->nds_com) != IEC_OK) return IEC_ERR;
    }
    if (iec_edition_allows(client->edition, IEC_EDITION_2)) {
      cb_attr(a, sizeof(a), item, "GoCBRef");
      if (iec_client_read_vis(client, domain, a, info->go_cb_ref, sizeof(info->go_cb_ref)) != IEC_OK) return IEC_ERR;
    }
    if (iec_edition_allows(client->edition, IEC_EDITION_2_1)) {
      cb_attr(a, sizeof(a), item, "FixedOffs");
      if (iec_client_read_bool(client, domain, a, &info->fixed_offs) != IEC_OK) return IEC_ERR;
    }
  }
  return read_phyaddr(client, domain, item, info->mac, &info->prio, &info->vlan, &info->appid);
}

/* GetMSVCBValues / GetUSVCBValues。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；info 控制块取值。 */
int iec_client_get_svcb(IecClient *client, const char *domain, const char *item, IecSvCbInfo *info) {
  IecCbFld idf;
  if (!client || !item || !info) return IEC_ERR_ARG;
  memset(info, 0, sizeof(*info));
  idf.attr = iec_item_has_fc(item, IEC_FC_US) ? "UsvID" : "MsvID";
  idf.off = offsetof(IecSvCbInfo, sv_id);
  idf.kind = CB_VIS;
  idf.cap = IEC_VISID_MAX;
  if (fill_cb(client, domain, item, info, &idf, 1) != IEC_OK) return IEC_ERR;
  if (fill_cb(client, domain, item, info, kSvCbBase, (int)(sizeof(kSvCbBase) / sizeof(kSvCbBase[0]))) != IEC_OK)
    return IEC_ERR;
  {
    char a[IEC_MMS_ITEM_MAX + 24];
    cb_attr(a, sizeof(a), item, "noASDU");
    if (iec_client_read_uint(client, domain, a, &info->noasdu) != IEC_OK) return IEC_ERR;
    cb_attr(a, sizeof(a), item, "OptFlds");
    if (iec_client_read_bitstr(client, domain, a, &info->optflds) != IEC_OK) return IEC_ERR;
    /* Ed1 无 SmpMod：读失败不让整个 GetMSVCBValues 失败。 */
    cb_attr(a, sizeof(a), item, "SmpMod");
    if (iec_edition_allows(client->edition, IEC_EDITION_2)) {
      if (iec_client_read_uint(client, domain, a, &info->smp_mod) != IEC_OK) return IEC_ERR;
    } else
      (void)iec_client_read_uint(client, domain, a, &info->smp_mod);
    if (iec_item_has_fc(item, IEC_FC_US)) {
      cb_attr(a, sizeof(a), item, "Resv");
      if (iec_client_read_bool(client, domain, a, &info->resv) != IEC_OK) return IEC_ERR;
    }
    if (iec_edition_allows(client->edition, IEC_EDITION_2_1)) {
      cb_attr(a, sizeof(a), item, "FixedOffs");
      if (iec_client_read_bool(client, domain, a, &info->fixed_offs) != IEC_OK) return IEC_ERR;
    }
    if (iec_edition_allows(client->edition, IEC_EDITION_2)) {
      cb_attr(a, sizeof(a), item, "SvCBRef");
      if (iec_client_read_vis(client, domain, a, info->sv_cb_ref, sizeof(info->sv_cb_ref)) != IEC_OK) return IEC_ERR;
    }
  }
  return read_phyaddr(client, domain, item, info->mac, &info->prio, &info->vlan, &info->appid);
}

/* GetSGCBValues。item 如 LLN0$SP$SGCB。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；info 控制块取值。 */
int iec_client_get_sgcb(IecClient *client, const char *domain, const char *item, IecSgCbInfo *info) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !info) return IEC_ERR_ARG;
  memset(info, 0, sizeof(*info));
  if (fill_cb(client, domain, item, info, kSgCbF, (int)(sizeof(kSgCbF) / sizeof(kSgCbF[0]))) != IEC_OK)
    return IEC_ERR;
  cb_attr(a, sizeof(a), item, "LActTm");
  if (iec_client_read_utc(client, domain, a, info->lact_tm) != IEC_OK) return IEC_ERR;
  cb_attr(a, sizeof(a), item, "CnfEdit");
  if (iec_client_read_bool(client, domain, a, &info->cnf_edit) != IEC_OK) return IEC_ERR;
  if (iec_edition_allows(client->edition, IEC_EDITION_2_1)) {
    cb_attr(a, sizeof(a), item, "ResvTms");
    if (iec_client_read_int(client, domain, a, &info->resv_tms) != IEC_OK) return IEC_ERR;
  }
  return IEC_OK;
}

/* SelectActiveSG。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；sg 定值组号，从 1 起。 */
int iec_client_sg_select_active(IecClient *client, const char *domain, const char *item, uint32_t sg) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || sg < 1) return IEC_ERR_ARG;
  cb_attr(a, sizeof(a), item, "ActSG");
  return iec_client_write_uint(client, domain, a, sg);
}

/* SelectEditSG。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；sg 定值组号，从 1 起。 */
int iec_client_sg_select_edit(IecClient *client, const char *domain, const char *item, uint32_t sg) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || sg < 1) return IEC_ERR_ARG;
  cb_attr(a, sizeof(a), item, "EditSG");
  return iec_client_write_uint(client, domain, a, sg);
}

/* ConfirmEditSGValues。
   client 客户端句柄；domain MMS 域名；item MMS 对象名。 */
int iec_client_sg_confirm(IecClient *client, const char *domain, const char *item) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  cb_attr(a, sizeof(a), item, "CnfEdit");
  return iec_client_write_bool(client, domain, a, 1);
}

/* 按控制块类型拼 *Ena。item 已带 $RptEna/$GoEna/$SvEna/$LogEna 则原样。
   item MMS 对象名；out 写出；cap 容量。不认识返回 -1。 */
static int cb_ena_item(const char *item, char *out, size_t cap) {
  if (!item || !out || cap < 8) return -1;
  if (strstr(item, "$RptEna") || strstr(item, "$GoEna") || strstr(item, "$SvEna") || strstr(item, "$LogEna"))
    return iec_copy_str_fit(out, cap, item);
  if (strstr(item, "$BR$") || strstr(item, "$RP$")) return cb_attr(out, cap, item, "RptEna");
  if (strstr(item, "$GO$")) return cb_attr(out, cap, item, "GoEna");
  if (strstr(item, "$MS$") || strstr(item, "$US$")) return cb_attr(out, cap, item, "SvEna");
  if (strstr(item, "$LG$")) return cb_attr(out, cap, item, "LogEna");
  return -1;
}

/* SetBRCB/URCB/GoCB/MSVCB/USVCB/LCBValues：写 *Ena。SGCB 无使能属性。
   client 客户端；domain MMS 域名；item 控制块或 *$Ena；enabled 非 0 打开。 */
int iec_client_cb_enable(IecClient *client, const char *domain, const char *item, int enabled) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (cb_ena_item(item, a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_bool(client, domain, a, enabled ? 1 : 0);
}

/* 读 *Ena。enabled 写出 0/1。
   client 客户端；domain MMS 域名；item 控制块或 *$Ena；enabled 出参。 */
int iec_client_cb_enabled(IecClient *client, const char *domain, const char *item, int *enabled) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !enabled) return IEC_ERR_ARG;
  if (cb_ena_item(item, a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_read_bool(client, domain, a, enabled);
}

/* GetLCBValues。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；info 控制块取值。 */
int iec_client_get_lcb(IecClient *client, const char *domain, const char *item, IecLcbInfo *info) {
  if (!client || !item || !info) return IEC_ERR_ARG;
  memset(info, 0, sizeof(*info));
  if (fill_cb(client, domain, item, info, kLcbF, (int)(sizeof(kLcbF) / sizeof(kLcbF[0]))) != IEC_OK) return IEC_ERR;
  {
    char a[IEC_MMS_ITEM_MAX + 24];
    size_t n = 0;
    cb_attr(a, sizeof(a), item, "OldEntr");
    if (iec_client_read_octets(client, domain, a, info->old_entr, sizeof(info->old_entr), &n) != IEC_OK) return IEC_ERR;
    n = 0;
    cb_attr(a, sizeof(a), item, "NewEntr");
    if (iec_client_read_octets(client, domain, a, info->new_entr, sizeof(info->new_entr), &n) != IEC_OK) return IEC_ERR;
    cb_attr(a, sizeof(a), item, "OldEntrTm");
    if (iec_client_read_utc(client, domain, a, info->old_tm) != IEC_OK) return IEC_ERR;
    cb_attr(a, sizeof(a), item, "NewEntrTm");
    if (iec_client_read_utc(client, domain, a, info->new_tm) != IEC_OK) return IEC_ERR;
    cb_attr(a, sizeof(a), item, "OptFlds");
    if (iec_client_read_bitstr(client, domain, a, &info->optflds) != IEC_OK) return IEC_ERR;
  }
  return IEC_OK;
}

/* 写 GI=1。
   client 客户端句柄；domain MMS 域名；item MMS 对象名。 */
int iec_client_report_gi(IecClient *client, const char *domain, const char *item) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  cb_attr(a, sizeof(a), item, "GI");
  return iec_client_write_bool(client, domain, a, 1);
}

int iec_client_report_purge(IecClient *client, const char *domain, const char *item) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  cb_attr(a, sizeof(a), item, "PurgeBuf");
  return iec_client_write_bool(client, domain, a, 1);
}

/* SetBRCBValues.EntryID：丢掉不大于 id 的缓冲。URCB 无 EntryID。
   client 客户端；domain MMS 域名；item LN$BR$实例或已带 $EntryID；id 8 字节 EntryID。 */
int iec_client_report_sync(IecClient *client, const char *domain, const char *item, const uint8_t id[8]) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !id) return IEC_ERR_ARG;
  if (iec_item_has_fc(item, IEC_FC_RP)) return IEC_ERR_ARG;
  if (strstr(item, "$EntryID")) {
    if (iec_copy_str_fit(a, sizeof(a), item) != 0) return IEC_ERR_ARG;
  } else if (cb_attr(a, sizeof(a), item, "EntryID") != 0)
    return IEC_ERR_ARG;
  return iec_client_write_octets(client, domain, a, id, 8);
}

/* SetBRCBValues / SetURCBValues.OptFlds。bits 为 10 位。RptEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$BR$或 LN$RP$实例或已带 $OptFlds。 */
int iec_client_report_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (bits & ~0x3FEu) return IEC_ERR_ARG; /* OptFlds bit0 保留，第 10 位以后未定义 */
  if (!iec_item_has_fc(item, IEC_FC_BR) && !iec_item_has_fc(item, IEC_FC_RP)) return IEC_ERR_ARG;
  if (strstr(item, "$OptFlds")) {
    if (iec_copy_str_fit(a, sizeof(a), item) != 0) return IEC_ERR_ARG;
  } else if (cb_attr(a, sizeof(a), item, "OptFlds") != 0)
    return IEC_ERR_ARG;
  return iec_client_write_bitstr(client, domain, a, bits, 10);
}

/* SetBRCBValues / SetURCBValues.TrgOps。bits 为 6 位。RptEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$BR$或 LN$RP$实例或已带 $TrgOps。 */
int iec_client_report_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (bits & ~0x3Eu) return IEC_ERR_ARG; /* TrgOps 必须 6 位，bit0 保留 */
  if (!iec_item_has_fc(item, IEC_FC_BR) && !iec_item_has_fc(item, IEC_FC_RP)) return IEC_ERR_ARG;
  if (strstr(item, "$TrgOps")) {
    if (iec_copy_str_fit(a, sizeof(a), item) != 0) return IEC_ERR_ARG;
  } else if (cb_attr(a, sizeof(a), item, "TrgOps") != 0)
    return IEC_ERR_ARG;
  return iec_client_write_bitstr(client, domain, a, bits, 6);
}

/* 拼 BR/RP 属性名。已带 $Attr 则原样用。非报告控制块返回 -1。
   item MMS 对象名；attr 短名；tag 如 $BufTm；out 写出；cap 容量。 */
static int rcb_attr_item(const char *item, const char *attr, const char *tag, char *out, size_t cap) {
  if (!item || !attr || !tag || !out || cap < 8) return -1;
  if (!iec_item_has_fc(item, IEC_FC_BR) && !iec_item_has_fc(item, IEC_FC_RP)) return -1;
  if (strstr(item, tag)) return iec_copy_str_fit(out, cap, item);
  return cb_attr(out, cap, item, attr);
}

/* SetBRCBValues / SetURCBValues.BufTm。ms 毫秒。RptEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$BR$或 LN$RP$实例或已带 $BufTm。 */
int iec_client_report_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (rcb_attr_item(item, "BufTm", "$BufTm", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_uint(client, domain, a, ms);
}

/* SetBRCBValues / SetURCBValues.IntgPd。ms 毫秒，0 表示无完整性周期。RptEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$BR$或 LN$RP$实例或已带 $IntgPd。 */
int iec_client_report_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (rcb_attr_item(item, "IntgPd", "$IntgPd", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_uint(client, domain, a, ms);
}

/* SetBRCBValues / SetURCBValues.RptID。RptEna=1 时服务端拒绝。rptid 只能 ISO 646 可打印。
   client 客户端；domain MMS 域名；item LN$BR$或 LN$RP$实例或已带 $RptID；rptid 可见字符串。 */
int iec_client_report_rptid(IecClient *client, const char *domain, const char *item, const char *rptid) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !rptid || !rptid[0] || strlen(rptid) > 129) return IEC_ERR_ARG; /* tMessageID */
  if (rcb_attr_item(item, "RptID", "$RptID", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_vis(client, domain, a, rptid);
}

/* SetBRCBValues / SetURCBValues.DatSet。找不到数据集则失败。RptEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$BR$或 LN$RP$实例或已带 $DatSet；datset 数据集名。 */
int iec_client_report_datset(IecClient *client, const char *domain, const char *item, const char *datset) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !datset) return IEC_ERR_ARG;
  if (rcb_attr_item(item, "DatSet", "$DatSet", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_vis(client, domain, a, datset);
}

/* 拼 GO 属性名。已带 $Attr 则原样用。非 GoCB 返回 -1。
   item MMS 对象名；attr 短名；tag 如 $MinTime；out 写出；cap 容量。 */
static int gocb_attr_item(const char *item, const char *attr, const char *tag, char *out, size_t cap) {
  if (!item || !attr || !tag || !out || cap < 8) return -1;
  if (!iec_item_has_fc(item, IEC_FC_GO)) return -1;
  if (strstr(item, tag)) return iec_copy_str_fit(out, cap, item);
  return cb_attr(out, cap, item, attr);
}

/* SetGoCBValues.MinTime。ms 毫秒。GoEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$GO$实例或已带 $MinTime。 */
int iec_client_gocb_mintime(IecClient *client, const char *domain, const char *item, uint32_t ms) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (gocb_attr_item(item, "MinTime", "$MinTime", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_uint(client, domain, a, ms);
}

/* SetGoCBValues.MaxTime。ms 毫秒。GoEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$GO$实例或已带 $MaxTime。 */
int iec_client_gocb_maxtime(IecClient *client, const char *domain, const char *item, uint32_t ms) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (gocb_attr_item(item, "MaxTime", "$MaxTime", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_uint(client, domain, a, ms);
}

/* SetGoCBValues.GoID。GoEna=1 时服务端拒绝。组态改了 ConfRev++。
   client 客户端；domain MMS 域名；item LN$GO$实例或已带 $GoID；goid 可见字符串。 */
int iec_client_gocb_goid(IecClient *client, const char *domain, const char *item, const char *goid) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !goid || !goid[0] || strlen(goid) > 129) return IEC_ERR_ARG; /* tMessageID */
  if (gocb_attr_item(item, "GoID", "$GoID", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_vis(client, domain, a, goid);
}

/* SetGoCBValues.DatSet。找不到数据集则失败。GoEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$GO$实例或已带 $DatSet；datset 数据集名。 */
int iec_client_gocb_datset(IecClient *client, const char *domain, const char *item, const char *datset) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !datset) return IEC_ERR_ARG;
  if (gocb_attr_item(item, "DatSet", "$DatSet", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_vis(client, domain, a, datset);
}

/* 设置 GOOSE 报文整数是否定长编码。第 2.1 版起才有。正在发布时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$GO$实例或已带 $FixedOffs；enable 非 0 定长。 */
int iec_client_gocb_fixed(IecClient *client, const char *domain, const char *item, int enable) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (gocb_attr_item(item, "FixedOffs", "$FixedOffs", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_bool(client, domain, a, enable ? 1 : 0);
}

/* 拼 MS/US 属性名。已带 $Attr 则原样用。非 SvCB 返回 -1。
   item MMS 对象名；attr 短名；tag 如 $SmpRate；out 写出；cap 容量。 */
static int svcb_attr_item(const char *item, const char *attr, const char *tag, char *out, size_t cap) {
  if (!item || !attr || !tag || !out || cap < 8) return -1;
  if (!iec_item_has_fc(item, IEC_FC_MS) && !iec_item_has_fc(item, IEC_FC_US)) return -1;
  if (strstr(item, tag)) return iec_copy_str_fit(out, cap, item);
  return cb_attr(out, cap, item, attr);
}

/* 拼 MsvID 或 UsvID。已带 $MsvID/$UsvID 则原样用。
   item MMS 对象名；out 写出；cap 容量。 */
static int svcb_id_item(const char *item, char *out, size_t cap) {
  if (!item || !out || cap < 8) return -1;
  if (!iec_item_has_fc(item, IEC_FC_MS) && !iec_item_has_fc(item, IEC_FC_US)) return -1;
  if (strstr(item, "$MsvID") || strstr(item, "$UsvID")) return iec_copy_str_fit(out, cap, item);
  return cb_attr(out, cap, item, iec_item_has_fc(item, IEC_FC_US) ? "UsvID" : "MsvID");
}

/* SetMSVCBValues / SetUSVCBValues.SmpRate。SvEna=1 时服务端拒绝。组态改了 ConfRev++。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $SmpRate。 */
int iec_client_svcb_smprate(IecClient *client, const char *domain, const char *item, uint32_t rate) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (rate > 65535u) return IEC_ERR_ARG; /* SmpRate 是 16 位 */
  if (svcb_attr_item(item, "SmpRate", "$SmpRate", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_uint(client, domain, a, rate);
}

/* SetMSVCBValues.MsvID / SetUSVCBValues.UsvID。SvEna=1 时服务端拒绝。组态改了 ConfRev++。
   client 客户端；domain MMS 域名；item 控制块或已带 $MsvID/$UsvID；svid 可见字符串。 */
int iec_client_svcb_svid(IecClient *client, const char *domain, const char *item, const char *svid) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !svid || !svid[0] || strlen(svid) > 129) return IEC_ERR_ARG; /* tMessageID */
  if (svcb_id_item(item, a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_vis(client, domain, a, svid);
}

/* SetMSVCBValues / SetUSVCBValues.SmpMod。Ed1 无此属性。SvEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $SmpMod。 */
int iec_client_svcb_smpmod(IecClient *client, const char *domain, const char *item, uint32_t mod) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (mod > 2u) return IEC_ERR_ARG; /* SmpMod 只能 0/1/2 */
  if (svcb_attr_item(item, "SmpMod", "$SmpMod", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_uint(client, domain, a, mod);
}

/* SetMSVCBValues / SetUSVCBValues.SmpSynch。0 未同步，1 本地，2 全局。SvEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $SmpSynch。 */
int iec_client_svcb_smpsynch(IecClient *client, const char *domain, const char *item, uint32_t synch) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (synch > 2u) return IEC_ERR_ARG; /* SmpSynch 只能 0/1/2 */
  if (svcb_attr_item(item, "SmpSynch", "$SmpSynch", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_uint(client, domain, a, synch);
}

/* SetMSVCBValues / SetUSVCBValues.noASDU。取值 1..255。SvEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $noASDU。 */
int iec_client_svcb_noasdu(IecClient *client, const char *domain, const char *item, uint32_t n) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || n < 1 || n > 255) return IEC_ERR_ARG;
  if (svcb_attr_item(item, "noASDU", "$noASDU", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_uint(client, domain, a, n);
}

/* SetMSVCBValues / SetUSVCBValues.OptFlds。bits 为 8 位。SvEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $OptFlds。 */
int iec_client_svcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (svcb_attr_item(item, "OptFlds", "$OptFlds", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_bitstr(client, domain, a, bits, 8);
}

/* 设置采样值报文整数是否定长编码。第 2.1 版起才有。正在发布时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $FixedOffs；enable 非 0 定长。 */
int iec_client_svcb_fixed(IecClient *client, const char *domain, const char *item, int enable) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (svcb_attr_item(item, "FixedOffs", "$FixedOffs", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_bool(client, domain, a, enable ? 1 : 0);
}

/* SetMSVCBValues / SetUSVCBValues.DatSet。找不到数据集则失败。SvEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $DatSet；datset 数据集名。 */
int iec_client_svcb_datset(IecClient *client, const char *domain, const char *item, const char *datset) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !datset) return IEC_ERR_ARG;
  if (svcb_attr_item(item, "DatSet", "$DatSet", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_vis(client, domain, a, datset);
}

/* 拼 LG 属性名。已带 $Attr 则原样用。非 LCB 返回 -1。
   item MMS 对象名；attr 短名；tag 如 $IntgPd；out 写出；cap 容量。 */
static int lcb_attr_item(const char *item, const char *attr, const char *tag, char *out, size_t cap) {
  if (!item || !attr || !tag || !out || cap < 8) return -1;
  if (!iec_item_has_fc(item, IEC_FC_LG)) return -1;
  if (strstr(item, tag)) return iec_copy_str_fit(out, cap, item);
  return cb_attr(out, cap, item, attr);
}

/* SetLCBValues.TrgOps。bits 为 6 位。LogEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$LG$实例或已带 $TrgOps。 */
int iec_client_lcb_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (bits & ~0x3Eu) return IEC_ERR_ARG; /* LCB TrgOps 必须 6 位，bit0 保留 */
  if (lcb_attr_item(item, "TrgOps", "$TrgOps", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_bitstr(client, domain, a, bits, 6);
}

/* SetLCBValues.IntgPd。ms 毫秒，0 表示无完整性周期。LogEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$LG$实例或已带 $IntgPd。 */
int iec_client_lcb_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (lcb_attr_item(item, "IntgPd", "$IntgPd", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_uint(client, domain, a, ms);
}

/* SetLCBValues.BufTm。ms 毫秒。LogEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$LG$实例或已带 $BufTm。 */
int iec_client_lcb_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (lcb_attr_item(item, "BufTm", "$BufTm", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_uint(client, domain, a, ms);
}

/* SetLCBValues.DatSet。找不到数据集则失败。LogEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$LG$实例或已带 $DatSet；datset 数据集名。 */
int iec_client_lcb_datset(IecClient *client, const char *domain, const char *item, const char *datset) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !datset) return IEC_ERR_ARG;
  if (lcb_attr_item(item, "DatSet", "$DatSet", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_vis(client, domain, a, datset);
}

/* SetLCBValues.LogRef。空串失败。LogEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$LG$实例或已带 $LogRef；logref 日志名或对象引用。 */
int iec_client_lcb_logref(IecClient *client, const char *domain, const char *item, const char *logref) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !logref || !logref[0]) return IEC_ERR_ARG;
  if (lcb_attr_item(item, "LogRef", "$LogRef", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_vis(client, domain, a, logref);
}

/* 设置日志条目可选字段（8 位）。正在记日志时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$LG$实例或已带 $OptFlds；bits 位串。 */
int iec_client_lcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits) {
  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) return IEC_ERR_ARG;
  if (lcb_attr_item(item, "OptFlds", "$OptFlds", a, sizeof(a)) != 0) return IEC_ERR_ARG;
  return iec_client_write_bitstr(client, domain, a, bits, 8);
}

/* 按控制块拼 Resv 或 ResvTms。先认 $ResvTms，再认 $Resv（避免子串误匹配）。
   item MMS 对象名；out 写出；cap 容量；is_bool 非 0 表示 URCB.Resv。不认识返回 -1。 */
static int cb_resv_item(const char *item, char *out, size_t cap, int *is_bool) {
  if (!item || !out || cap < 8) return -1;
  if (strstr(item, "$ResvTms")) {
    if (iec_copy_str_fit(out, cap, item) != 0) return -1;
    if (is_bool) *is_bool = 0;
    return 0;
  }
  if (strstr(item, "$Resv")) {
    if (iec_copy_str_fit(out, cap, item) != 0) return -1;
    if (is_bool) *is_bool = 1;
    return 0;
  }
  if (strstr(item, "$RP$") || strstr(item, "$US$")) {
    if (cb_attr(out, cap, item, "Resv") != 0) return -1;
    if (is_bool) *is_bool = 1;
    return 0;
  }
  if (strstr(item, "$BR$") || strstr(item, "SGCB")) {
    if (cb_attr(out, cap, item, "ResvTms") != 0) return -1;
    if (is_bool) *is_bool = 0;
    return 0;
  }
  return -1;
}

/* SetURCBValues.Resv / SetUSVCBValues.Resv / SetBRCBValues.ResvTms / SetSGCBValues.ResvTms。
   client 客户端；domain MMS 域名；item 控制块；resv_tms 布尔预留时非 0 为 1，BRCB/SGCB 为秒，0 释放。 */
int iec_client_cb_reserve(IecClient *client, const char *domain, const char *item, int32_t resv_tms) {
  char a[IEC_MMS_ITEM_MAX + 24];
  int is_bool = 0;
  if (!client || !item) return IEC_ERR_ARG;
  if (cb_resv_item(item, a, sizeof(a), &is_bool) != 0) return IEC_ERR_ARG;
  if (is_bool) return iec_client_write_bool(client, domain, a, resv_tms ? 1 : 0);
  if (resv_tms < 0 || resv_tms > (int32_t)(0xFFFFFFFFu / 1000u)) return IEC_ERR_ARG; /* ResvTms 秒数不能溢出毫秒 */
  return iec_client_write_int(client, domain, a, resv_tms);
}

/* 读 Resv / ResvTms。URCB/USVCB 写出 0/1，BRCB/SGCB 写出剩余秒。
   client 客户端；domain MMS 域名；item 控制块；resv_tms 出参。 */
int iec_client_cb_reserved(IecClient *client, const char *domain, const char *item, int32_t *resv_tms) {
  char a[IEC_MMS_ITEM_MAX + 24];
  int is_bool = 0;
  int bv = 0;
  if (!client || !item || !resv_tms) return IEC_ERR_ARG;
  if (cb_resv_item(item, a, sizeof(a), &is_bool) != 0) return IEC_ERR_ARG;
  if (is_bool) {
    if (iec_client_read_bool(client, domain, a, &bv) != IEC_OK) return IEC_ERR;
    *resv_tms = bv ? 1 : 0;
    return IEC_OK;
  }
  return iec_client_read_int(client, domain, a, resv_tms);
}

/* 日志响应里最后一个 EntryID。本库 8 字节；也收下对端仍发的 4 字节。
   p 当前缓冲；n 长度或个数；id 写出；idn 写出长度。 */
static int last_journal_id(const uint8_t *p, size_t n, uint8_t id[8], size_t *idn);
static int journal_entry_id(const uint8_t *v, size_t l, uint8_t id[8], size_t *idn);

/* JournalEntry 内容：必须有 occurrenceTime，以及 data 或 annotation。
   p/n 是 [2] 内容。 */
/* Journal data 形式：可选 eventCondition，必须带 listOfVariables。
   p/n 是 0xA2 内容。 */
static int journal_data_form_ok(const uint8_t *p, size_t n) {
  IecRd rd, one;
  uint8_t tag, t2;
  const uint8_t *v, *v2;
  size_t l, l2;
  int saw_list = 0, saw_ev = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA0) {
      if (saw_ev) return -1; /* eventCondition 只能出现一次 */
      saw_ev = 1;
    } else if (tag == 0xA1) {
      if (saw_list) return -1; /* listOfVariables 只能出现一次 */
      saw_list = 1;
      one.p = v;
      one.n = l;
      one.off = 0;
      while (iec_rd_tlv(&one, &t2, &v2, &l2) == 0) {
        IecRd var;
        uint8_t t3;
        const uint8_t *v3;
        size_t l3;
        int saw_nm = 0, saw_da = 0;
        if (t2 != 0x30) return -1; /* Journal-Variable 必须是 SEQUENCE */
        var.p = v2;
        var.n = l2;
        var.off = 0;
        while (iec_rd_tlv(&var, &t3, &v3, &l3) == 0) {
          if (!saw_nm && (t3 == IEC_ASN_VISIBLE || t3 == IEC_ASN_GRAPHIC)) {
            if (!l3 || !iec_vis_charset_ok(v3, l3)) return -1;
            saw_nm = 1;
          } else if (saw_nm && mms_data_tag(t3)) {
            if (saw_da) return -1; /* 名字后面只能有一条 Data */
            saw_da = 1;
          } else
            return -1;
        }
        if (var.off != var.n || !saw_nm || !saw_da) return -1;
      }
      if (one.off != one.n) return -1;
    } else
      return -1; /* data 形式只能带 eventCondition 和 listOfVariables */
  }
  if (rd.off != rd.n || !saw_list) return -1;
  return 0;
}

static int journal_content_ok(const uint8_t *p, size_t n) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got_t = 0, got_form = 0, got_data = 0, got_ann = 0, got_ad = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x80) {
      if (got_t) return -1; /* occurrenceTime 只能出现一次 */
      if (l != 4 && l != 6) return -1; /* occurrenceTime 只能 4 或 6 字节 */
      got_t = 1;
    } else if (tag == 0xA2) {
      if (got_data) return -1; /* data 形式只能出现一次 */
      if (journal_data_form_ok(v, l) != 0) return -1;
      got_data = 1;
      got_form = 1;
    } else if (tag == 0x83) {
      if (got_ann) return -1; /* annotation 只能出现一次 */
      if (l && !iec_vis_charset_ok(v, l)) return -1;
      got_ann = 1;
      got_form = 1; /* 本库同时写 data 和 annotation，收下 */
    } else if (tag == 0xA1) {
      if (got_ad) return -1; /* additionalDetail 只能出现一次 */
      got_ad = 1;
    } else
      return -1; /* JournalEntry 内容里不认识的标签失败 */
  }
  if (rd.off != rd.n) return -1;
  return (got_t && got_form) ? 0 : -1;
}

/* 从 JournalEntry SEQUENCE 取第一条 0x80，当作 EntryID。条目必须带齐时间和内容。
   v/l 是 0x30 内容；id/idn 写出。 */
static int journal_entry_id(const uint8_t *v, size_t l, uint8_t id[8], size_t *idn) {
  IecRd one;
  uint8_t t2;
  const uint8_t *v2;
  size_t l2;
  int got_c = 0, got_app = 0;
  one.p = v;
  one.n = l;
  one.off = 0;
  if (iec_rd_tlv(&one, &t2, &v2, &l2) != 0) return -1;
  if (t2 != 0x80) return -2; /* 不是 JournalEntry，调用方再往里找 */
  if (l2 != 4 && l2 != 8) return -1; /* EntryID 只能 4 或 8 字节 */
  memcpy(id, v2, l2);
  if (idn) *idn = l2;
  while (iec_rd_tlv(&one, &t2, &v2, &l2) == 0) {
    if (t2 == 0xA2) {
      if (got_c) return -1; /* entryContent 只能出现一次 */
      if (journal_content_ok(v2, l2) != 0) return -1;
      got_c = 1;
    } else if (t2 & 0x20) {
      if (got_app) return -1; /* originatingApplication 只能出现一次 */
      got_app = 1;
    } else
      return -1; /* JournalEntry 里不认识的标签失败 */
  }
  if (one.off != one.n) return -1;
  return got_c ? 0 : -1;
}

/* 翻页用本页最后一条 JournalEntry 的 EntryID。occurrenceTime 也是 0x80，不能当标识。
   p 当前缓冲；n 长度；id/idn 写出最后一条。 */
static int last_journal_id(const uint8_t *p, size_t n, uint8_t id[8], size_t *idn) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  int got = 0;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x30) {
      uint8_t inner[8];
      size_t il = 0;
      int rc = journal_entry_id(v, l, inner, &il);
      if (rc == 0) {
        memcpy(id, inner, il);
        if (idn) *idn = il;
        got = 1;
        continue; /* 这一条的 occurrenceTime 不再当 EntryID */
      }
      if (rc == -1) return -1;
    }
    if (tag & 0x20) {
      uint8_t inner[8];
      size_t il = 0;
      if (last_journal_id(v, l, inner, &il) == 0) {
        memcpy(id, inner, il);
        if (idn) *idn = il;
        got = 1;
      }
    } else if (tag != 0x02 && tag != 0x80 && tag != 0x81 && tag != 0x83)
      return -1; /* 翻页取 EntryID 时除 invoke、时间和注解外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return got ? 0 : -1;
}

/* moreFollows 时 EntryID 必须推进，否则后面的条目会丢。
   more 还有后续；have 是否取到 EntryID；after/after_n 本页最后 ID；prev/prev_n 上一页。 */
static int journal_page_stall(int more, int have, const uint8_t *after, size_t after_n, uint8_t *prev, size_t *prev_n) {
  if (!more) return 0;
  if (!have || !after) return 0;
  if (*prev_n == after_n && after_n && memcmp(prev, after, after_n) == 0) return 1;
  memcpy(prev, after, after_n);
  *prev_n = after_n;
  return 0;
}

/* readJournal。journal 是日志名；buf 每行一条注解。会跟 moreFollows 翻页。
   client 客户端句柄；journal 日志名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_log_read(IecClient *client, const char *journal, char *buf, size_t cap) {
  uint8_t after[8], prev[8];
  size_t after_n = 0, prev_n = 0;
  int have = 0, pages = 0, more = 0;
  size_t used = 0;
  if (!client || !client->open || !journal) return IEC_ERR_ARG;
  if (!journal[0] || !iec_vis_charset_ok((const uint8_t *)journal, strlen(journal)))
    return IEC_ERR_ARG; /* 日志名不能空，且只能 ISO 646 可打印 */
  if (buf && cap) buf[0] = 0;
  do {
    IecBuf req;
    uint8_t resp[IEC_MMS_RX_CAP];
    size_t n = 0;
    int rc;
    memset(&req, 0, sizeof(req));
    if (have)
      iec_mms_journal_read_after_request(&req, client->invoke++, journal, after, after_n);
    else
      iec_mms_journal_read_request(&req, client->invoke++, journal);
    rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
    iec_buf_free(&req);
    if (rc != IEC_OK) return rc;
    {
      int er = mms_resp_err(resp, n);
      if (er != IEC_OK) return er;
    }
    if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
    if (confirmed_has_svc(resp, n, IEC_MMS_READ_JOURNAL) != 0) return IEC_ERR_PARSE;
    if (journal_svc_ok(resp, n) != 0) return IEC_ERR_PARSE; /* 日志条目必须是 JournalEntry SEQUENCE */
    if (walk_ann(resp, n, buf, cap, &used) != 0) return IEC_ERR_ARG;
    more = journal_more(resp, n);
    if (more < 0) return IEC_ERR_PARSE; /* 日志 moreFollows 必须 1 字节 */
    have = last_journal_id(resp, n, after, &after_n) == 0;
    if (journal_page_stall(more, have, after, after_n, prev, &prev_n)) return IEC_ERR_STATE;
    pages++;
  } while (more && have && pages < 4096);
  if (more) return IEC_ERR_STATE;
  return IEC_OK;
}

/* QueryLog 的 Journal 变量。跟 moreFollows 翻页，把各条 MMS Data 拼进 dst。
   client 客户端句柄；journal 日志名；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_log_vars(IecClient *client, const char *journal, uint8_t *dst, size_t cap, size_t *out_len) {
  uint8_t after[8], prev[8];
  size_t after_n = 0, used = 0, prev_n = 0;
  int have = 0, pages = 0, more = 0;
  if (out_len) *out_len = 0;
  if (!client || !client->open || !journal || !dst || cap == 0) return IEC_ERR_ARG;
  if (!journal[0] || !iec_vis_charset_ok((const uint8_t *)journal, strlen(journal)))
    return IEC_ERR_ARG; /* 日志名不能空，且只能 ISO 646 可打印 */
  do {
    IecBuf req;
    uint8_t resp[IEC_MMS_RX_CAP];
    size_t n = 0;
    int rc;
    memset(&req, 0, sizeof(req));
    if (have)
      iec_mms_journal_read_after_request(&req, client->invoke++, journal, after, after_n);
    else
      iec_mms_journal_read_request(&req, client->invoke++, journal);
    rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
    iec_buf_free(&req);
    if (rc != IEC_OK) return rc;
    {
      int er = mms_resp_err(resp, n);
      if (er != IEC_OK) return er;
    }
    if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
    if (confirmed_has_svc(resp, n, IEC_MMS_READ_JOURNAL) != 0) return IEC_ERR_PARSE;
    if (journal_svc_ok(resp, n) != 0) return IEC_ERR_PARSE; /* 日志条目必须是 JournalEntry SEQUENCE */
    if (walk_jvars(resp, n, dst, cap, &used) != 0) return IEC_ERR_ARG;
    more = journal_more(resp, n);
    if (more < 0) return IEC_ERR_PARSE; /* 日志 moreFollows 必须 1 字节 */
    have = last_journal_id(resp, n, after, &after_n) == 0;
    if (journal_page_stall(more, have, after, after_n, prev, &prev_n)) return IEC_ERR_STATE;
    pages++;
  } while (more && have && pages < 4096);
  if (more) return IEC_ERR_STATE;
  if (out_len) *out_len = used;
  return IEC_OK;
}

/* QueryLogAfter。entry/n 是起始 EntryID；buf 每行一条注解。
   client 客户端句柄；journal 日志名；entry EntryID；n 长度或个数；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_log_after(IecClient *client, const char *journal, const uint8_t *entry, size_t n, char *buf,
                         size_t cap) {
  uint8_t after[8], prev[8];
  size_t after_n = 0, prev_n = 0;
  int pages = 0, more = 0, have = 0;
  size_t used = 0;
  if (!client || !client->open || !journal || (!entry && n)) return IEC_ERR_ARG;
  if (!journal[0] || !iec_vis_charset_ok((const uint8_t *)journal, strlen(journal)))
    return IEC_ERR_ARG; /* 日志名不能空，且只能 ISO 646 可打印 */
  if (n && n != 4 && n != 8) return IEC_ERR_ARG; /* EntryID 只能 4 或 8 字节 */
  if (buf && cap) buf[0] = 0;
  if (entry && n) {
    if (n > sizeof(after)) return IEC_ERR_ARG;
    memcpy(after, entry, n);
    after_n = n;
    memcpy(prev, after, n);
    prev_n = n;
    have = 1;
  }
  do {
    IecBuf req;
    uint8_t resp[IEC_MMS_RX_CAP];
    size_t rn = 0;
    int rc;
    memset(&req, 0, sizeof(req));
    iec_mms_journal_read_after_request(&req, client->invoke++, journal, have ? after : NULL, have ? after_n : 0);
    rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &rn);
    iec_buf_free(&req);
    if (rc != IEC_OK) return rc;
    {
      int er = mms_resp_err(resp, rn);
      if (er != IEC_OK) return er;
    }
    if (!ber_complete(resp, rn)) return IEC_ERR_PARSE;
    if (confirmed_has_svc(resp, rn, IEC_MMS_READ_JOURNAL) != 0) return IEC_ERR_PARSE;
    if (journal_svc_ok(resp, rn) != 0) return IEC_ERR_PARSE; /* 日志条目必须是 JournalEntry SEQUENCE */
    if (walk_ann(resp, rn, buf, cap, &used) != 0) return IEC_ERR_ARG;
    more = journal_more(resp, rn);
    if (more < 0) return IEC_ERR_PARSE; /* 日志 moreFollows 必须 1 字节 */
    have = last_journal_id(resp, rn, after, &after_n) == 0;
    if (journal_page_stall(more, have, after, after_n, prev, &prev_n)) return IEC_ERR_STATE;
    pages++;
  } while (more && have && pages < 4096);
  if (more) return IEC_ERR_STATE;
  return IEC_OK;
}

/* initializeJournal，清空日志。journal 是日志名。应答必须带删除条数。
   client 客户端句柄；journal 日志名。 */
int iec_client_log_clear(IecClient *client, const char *journal) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  uint32_t vals[4];
  int nv = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !journal) return IEC_ERR_ARG;
  if (!journal[0] || !iec_vis_charset_ok((const uint8_t *)journal, strlen(journal)))
    return IEC_ERR_ARG; /* 日志名不能空，且只能 ISO 646 可打印 */
  iec_mms_journal_init_request(&req, client->invoke++, journal);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_INIT_JOURNAL) != 0) return IEC_ERR_PARSE;
  {
    static const uint8_t ok[] = {0x80};
    const uint8_t *body = NULL;
    size_t body_n = 0;
    if (svc_tags_ok(resp, n, IEC_MMS_INIT_JOURNAL, ok, 1) != 0) return IEC_ERR_PARSE; /* 只能带删除条数 */
    if (confirmed_svc_body(resp, n, IEC_MMS_INIT_JOURNAL, &body, &body_n) != 0) return IEC_ERR_PARSE;
    if (cli_count_tag(body, body_n, 0x80) != 1) return IEC_ERR_PARSE; /* 删除条数必须出现一次 */
  }
  if (walk_ctx_uint(resp, n, vals, &nv, 4) != 0) return IEC_ERR_PARSE;
  if (nv != 1) return IEC_ERR_PARSE; /* initializeJournal 只能带一个删除条数 */
  return IEC_OK;
}

/* 日志状态应答里找 1 字节 mmsDeletable(0x81)。高位服务标签要一直往里走。
   p 当前缓冲；n 长度；saw 见过则置 1。 */
static int walk_jstat_del(const uint8_t *p, size_t n, int *saw) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0x81) {
      if (l != 1) return -1; /* mmsDeletable 必须 1 字节 BOOLEAN */
      if (saw && *saw) return -1; /* mmsDeletable 只能出现一次 */
      if (saw) *saw = 1;
    } else if (tag & 0x20) {
      if (walk_jstat_del(v, l, saw) != 0) return -1;
    } else if (tag != 0x02 && tag != 0x80)
      return -1; /* 日志状态应答里除 invoke 和条数外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return 0;
}

/* reportJournalStatus。journal 是日志名；entries 写出当前条数，可空。
   client 客户端句柄；journal 日志名；entries 条数，可空。 */
int iec_client_log_status(IecClient *client, const char *journal, uint32_t *entries) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  uint32_t vals[4];
  int nv = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !journal) return IEC_ERR_ARG;
  if (!journal[0] || !iec_vis_charset_ok((const uint8_t *)journal, strlen(journal)))
    return IEC_ERR_ARG; /* 日志名不能空，且只能 ISO 646 可打印 */
  iec_mms_journal_status_request(&req, client->invoke++, journal);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  {
    uint32_t jsvc = IEC_MMS_REPORT_JOURNAL_STATUS;
    static const uint8_t ok[] = {0x80, 0x81};
    const uint8_t *body = NULL;
    size_t body_n = 0;
    if (confirmed_has_svc(resp, n, jsvc) != 0) {
      jsvc = IEC_MMS_REPORT_JOURNAL_STATUS_OLD; /* 旧栈把日志状态编成 66 */
      if (confirmed_has_svc(resp, n, jsvc) != 0) return IEC_ERR_PARSE;
    }
    if (svc_tags_ok(resp, n, jsvc, ok, 2) != 0) return IEC_ERR_PARSE; /* 只能带条数和 mmsDeletable */
    if (confirmed_svc_body(resp, n, jsvc, &body, &body_n) != 0) return IEC_ERR_PARSE;
    if (cli_count_tag(body, body_n, 0x80) != 1 || cli_count_tag(body, body_n, 0x81) != 1)
      return IEC_ERR_PARSE; /* currentEntries 和 mmsDeletable 各必须一次 */
  }
  if (walk_ctx_uint(resp, n, vals, &nv, 4) != 0) return IEC_ERR_PARSE;
  if (nv != 1) return IEC_ERR_PARSE; /* currentEntries 只能带一个条数 */
  {
    int saw_del = 0;
    if (walk_jstat_del(resp, n, &saw_del) != 0) return IEC_ERR_PARSE;
    if (!saw_del) return IEC_ERR_PARSE; /* journal status 必须带 mmsDeletable */
  }
  if (entries) *entries = vals[0];
  return IEC_OK;
}

/* GetServerDirectory(LOG)。buf 每行一个日志名。
   client 客户端句柄；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_log_names(IecClient *client, char *buf, size_t cap) {
  return iec_client_directory(client, IEC_DIR_LOG, buf, cap);
}

/* GetLogicalDeviceDirectory：从命名变量列表抽出逻辑节点名。
   client 客户端句柄；domain MMS 域名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_ln_dir(IecClient *client, const char *domain, char *buf, size_t cap) {
  char names[IEC_MMS_RX_CAP];
  size_t used = 0;
  const char *p;
  if (!client || !domain) return IEC_ERR_ARG;
  names[0] = 0;
  if (iec_client_names(client, domain, names, sizeof(names)) != IEC_OK) return IEC_ERR;
  if (buf && cap) buf[0] = 0;
  p = names;
  while (*p) {
    const char *nl = strchr(p, '\n');
    const char *dollar = strchr(p, '$');
    size_t ln;
    char one[IEC_MMS_ITEM_MAX];
    int seen = 0;
    const char *q;
    if (!nl) break;
    ln = dollar && dollar < nl ? (size_t)(dollar - p) : (size_t)(nl - p);
    if (ln >= sizeof(one)) return IEC_ERR_ARG;
    memcpy(one, p, ln);
    one[ln] = 0;
    if (buf && cap) {
      q = buf;
      while (*q) {
        const char *n2 = strchr(q, '\n');
        size_t w = n2 ? (size_t)(n2 - q) : strlen(q);
        if (w == ln && strncmp(q, one, ln) == 0) {
          seen = 1;
          break;
        }
        q = n2 ? n2 + 1 : q + w;
      }
      if (!seen) {
        if (used + ln + 2 >= cap) return IEC_ERR_ARG;
        memcpy(buf + used, one, ln);
        used += ln;
        buf[used++] = '\n';
        buf[used] = 0;
      }
    }
    p = nl + 1;
  }
  return IEC_OK;
}

/* 数据对象用的功能约束。新 FC 加到这张表。 */
static const int kDataFc[] = {IEC_FC_ST, IEC_FC_MX, IEC_FC_CF, IEC_FC_DC, IEC_FC_SG, IEC_FC_SE, IEC_FC_CO, IEC_FC_EX,
                              IEC_FC_SR, IEC_FC_OR, IEC_FC_BL, IEC_FC_SV, IEC_FC_XX, -1};

/* 控制块 / 数据集用 token。新 ACSI 类加一行。 */
static const struct {
  int acsi;
  int fc;
  const char *extra;
} kLnTok[] = {{IEC_LN_BRCB, IEC_FC_BR, NULL},
              {IEC_LN_URCB, IEC_FC_RP, NULL},
              {IEC_LN_LCB, IEC_FC_LG, NULL},
              {IEC_LN_SGCB, IEC_FC_SP, "SGCB"},
              {IEC_LN_GOCB, IEC_FC_GO, NULL},
              {IEC_LN_MSVCB, IEC_FC_MS, NULL},
              {IEC_LN_USVCB, IEC_FC_US, NULL}};

/* 名字是否属于该 LN 的指定 ACSI 类。
   line 一条 MMS 名；ln 逻辑节点名；acsi IEC_LN_*。 */
static int ln_keep(const char *line, const char *ln, int acsi) {
  int i;
  if (acsi == IEC_LN_DATASET) return 1;
  if (acsi == IEC_LN_LOG) return ln && strcmp(line, ln) == 0;
  if (acsi == IEC_LN_DATA) {
    for (i = 0; kDataFc[i] >= 0; i++)
      if (iec_item_has_fc(line, kDataFc[i])) {
        if (kDataFc[i] == IEC_FC_SP && strstr(line, "SGCB")) return 0;
        return 1;
      }
    return (iec_item_has_fc(line, IEC_FC_SP) && !strstr(line, "SGCB")) ? 1 : 0;
  }
  for (i = 0; i < (int)(sizeof(kLnTok) / sizeof(kLnTok[0])); i++)
    if (kLnTok[i].acsi == acsi) {
      /* GetLogicalNodeDirectory 只列 LN$FC$名，不列 $属性。 */
      if (iec_dollar_count(line) != 2) return 0;
      if (!iec_item_has_fc(line, kLnTok[i].fc)) return 0;
      if (kLnTok[i].extra) return strstr(line, kLnTok[i].extra) != NULL;
      return 1;
    }
  return 0;
}

/* 把 src 里符合条件的行抄到 dst。
   src 源文本；ln 逻辑节点名；acsi IEC_LN_*；dst 调用方缓冲；cap 缓冲容量。 */
static int copy_ln_lines(const char *src, const char *ln, int acsi, char *dst, size_t cap) {
  const char *p = src;
  size_t used = 0;
  size_t nln = ln ? strlen(ln) : 0;
  if (dst && cap) dst[0] = 0;
  while (p && *p) {
    const char *nl = strchr(p, '\n');
    size_t w = nl ? (size_t)(nl - p) : strlen(p);
    int keep = 0;
    char line[IEC_MMS_ITEM_MAX];
    if (w >= sizeof(line)) return IEC_ERR_ARG;
    memcpy(line, p, w);
    line[w] = 0;
    if (nln && (strncmp(line, ln, nln) != 0 || (line[nln] && line[nln] != '$' && line[nln] != 0)))
      keep = 0;
    else
      keep = ln_keep(line, ln, acsi);
    if (keep) {
      if (!dst || cap == 0 || used + w + 2 >= cap) return IEC_ERR_ARG;
      memcpy(dst + used, line, w);
      used += w;
      dst[used++] = '\n';
      dst[used] = 0;
    }
    p = nl ? nl + 1 : NULL;
  }
  return IEC_OK;
}

/* GetLogicalNodeDirectory。ln 是逻辑节点；acsi 见 IEC_LN_*。
   client 客户端句柄；domain MMS 域名；ln 逻辑节点名；acsi IEC_LN_*；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_ln_objects(IecClient *client, const char *domain, const char *ln, int acsi, char *buf, size_t cap) {
  char raw[IEC_MMS_RX_CAP];
  int rc;
  if (!client || !ln) return IEC_ERR_ARG;
  if (!ln[0] || !iec_vis_charset_ok((const uint8_t *)ln, strlen(ln)))
    return IEC_ERR_TYPE; /* 逻辑节点名不能空，且只能 ISO 646 可打印 */
  raw[0] = 0;
    if (acsi == IEC_LN_DATASET)
    rc = iec_client_names_of(client, domain, IEC_NAME_DATASET, raw, sizeof(raw));
  else if (acsi == IEC_LN_LOG)
    rc = iec_client_names_of(client, NULL, IEC_NAME_LOG, raw, sizeof(raw));
  else
    rc = iec_client_names_of(client, domain, IEC_NAME_VAR, raw, sizeof(raw));
  if (rc != IEC_OK) return rc;
  return copy_ln_lines(raw, ln, acsi, buf, cap);
}

/* 列出该 LN 下各类控制块 MMS 名（目录）。当前值见 iec_client_all_cb_values。
   client 客户端句柄；domain MMS 域名；ln 逻辑节点名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_all_cb(IecClient *client, const char *domain, const char *ln, char *buf, size_t cap) {
  static const int kinds[] = {IEC_LN_BRCB, IEC_LN_URCB, IEC_LN_LCB, IEC_LN_SGCB, IEC_LN_GOCB, IEC_LN_MSVCB,
                              IEC_LN_USVCB};
  size_t used = 0;
  int i;
  if (!client || !ln) return IEC_ERR_ARG;
  if (buf && cap) buf[0] = 0;
  for (i = 0; i < (int)(sizeof(kinds) / sizeof(kinds[0])); i++) {
    char part[IEC_MMS_RX_CAP];
    const char *p;
    part[0] = 0;
    {
      int lrc = iec_client_ln_objects(client, domain, ln, kinds[i], part, sizeof(part));
      if (lrc != IEC_OK) return lrc;
    }
    p = part;
    while (*p) {
      const char *nl = strchr(p, '\n');
      size_t w = nl ? (size_t)(nl - p) : strlen(p);
      if (buf && cap) {
        if (used + w + 2 >= cap) return IEC_ERR_ARG;
        memcpy(buf + used, p, w);
        used += w;
        buf[used++] = '\n';
        buf[used] = 0;
      }
      if (!nl) break;
      p = nl + 1;
    }
  }
  return IEC_OK;
}

/* 7-2 GetAllCBValues：读每个控制块的使能/定值组当前值，MMS Data 依次排在 dst。
   client 客户端句柄；domain MMS 域名；ln 逻辑节点名；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_all_cb_values(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap,
                             size_t *out_len) {
  char names[IEC_MMS_RX_CAP];
  const char *p;
  size_t used = 0;
  if (out_len) *out_len = 0;
  if (!client || !ln) return IEC_ERR_ARG;
  names[0] = 0;
  if (iec_client_all_cb(client, domain, ln, names, sizeof(names)) != IEC_OK) return IEC_ERR;
  p = names;
  while (*p) {
    const char *nl = strchr(p, '\n');
    size_t w = nl ? (size_t)(nl - p) : strlen(p);
    char item[IEC_MMS_ITEM_MAX];
    char attr[IEC_MMS_ITEM_MAX + 24];
    uint8_t resp[IEC_MMS_RX_CAP];
    size_t n = 0, one = 0;
    uint8_t tmp[IEC_MMS_RX_CAP];
    if (w >= sizeof(item)) return IEC_ERR_ARG;
    memcpy(item, p, w);
    item[w] = 0;
    if (strstr(item, "$BR$") || strstr(item, "$RP$")) {
      if (cb_attr(attr, sizeof(attr), item, "RptEna") != 0) return IEC_ERR_ARG;
    } else if (strstr(item, "$GO$")) {
      if (cb_attr(attr, sizeof(attr), item, "GoEna") != 0) return IEC_ERR_ARG;
    } else if (strstr(item, "$MS$") || strstr(item, "$US$")) {
      if (cb_attr(attr, sizeof(attr), item, "SvEna") != 0) return IEC_ERR_ARG;
    } else if (strstr(item, "$LG$")) {
      if (cb_attr(attr, sizeof(attr), item, "LogEna") != 0) return IEC_ERR_ARG;
    } else if (strstr(item, "SGCB")) {
      if (cb_attr(attr, sizeof(attr), item, "ActSG") != 0) return IEC_ERR_ARG;
    } else {
      if (!nl) break;
      p = nl + 1;
      continue;
    }
    {
      int rrc = submit_read(client, domain, attr, resp, sizeof(resp), &n);
      if (rrc != IEC_OK) return rrc;
      rrc = take_read_list(resp, n, tmp, sizeof(tmp), &one);
      if (rrc != IEC_OK) return rrc;
      if (!one) return IEC_ERR_PARSE;
      if (!dst || used + one > cap) return IEC_ERR_ARG;
      memcpy(dst + used, tmp, one);
      used += one;
    }
    if (!nl) break;
    p = nl + 1;
  }
  if (out_len) *out_len = used;
  return IEC_OK;
}

/* 把结构 TypeDescription 0xA2 的第一层分量名写入 buf。
   p 结构内容；n 长度；buf 多行名字缓冲；cap 缓冲容量；used 已用字节。 */
static int take_data_dir_st(const uint8_t *p, size_t n, char *buf, size_t cap, size_t *used) {
  IecRd st;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  st.p = p;
  st.n = n;
  st.off = 0;
  while (iec_rd_tlv(&st, &tag, &v, &l) == 0) {
    if (tag != 0x30) return IEC_ERR_PARSE; /* 结构里只能是分量 SEQUENCE */
    {
      IecRd comp;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      size_t u = used ? *used : 0;
      comp.p = v;
      comp.n = l;
      comp.off = 0;
      if (iec_rd_tlv(&comp, &t2, &v2, &l2) != 0 || t2 != 0x80)
        return IEC_ERR_PARSE; /* 分量必须带名字 */
      if (l2 == 0 || !iec_vis_charset_ok(v2, l2)) return IEC_ERR_PARSE; /* 分量名不能空，且只能 ISO 646 */
      if (!buf || cap == 0 || u + l2 + 2 >= cap) return IEC_ERR_ARG;
      memcpy(buf + u, v2, l2);
      u += l2;
      buf[u++] = '\n';
      buf[u] = 0;
      if (used) *used = u;
      if (iec_rd_tlv(&comp, &t2, &v2, &l2) != 0) return IEC_ERR_PARSE; /* 名字后面必须是类型 */
      if (type_desc_ok(t2, v2, l2) != 0) return IEC_ERR_PARSE;
      if (comp.off != comp.n) return IEC_ERR_PARSE;
    }
  }
  if (st.off != st.n) return IEC_ERR_PARSE;
  return (used && *used) ? IEC_OK : IEC_ERR_PARSE;
}

/* 在 GVAA 应答里找结构分量或叶子类型。嵌套服务标签要一直往里走。
   p 当前缓冲；n 长度；buf/cap/used 同 data_dir；leaf 见过叶子则置 1。 */
static int find_data_dir(const uint8_t *p, size_t n, char *buf, size_t cap, size_t *used, int *leaf) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == 0xA2) {
      int rc = take_data_dir_st(v, l, buf, cap, used);
      if (rc != IEC_OK) return rc;
      if (leaf) *leaf = 2; /* 2 表示结构分量已取出 */
      if (rd.off != rd.n) return IEC_ERR_PARSE; /* 结构 TypeDescription 后面不能再夹别的项 */
      return IEC_OK;
    }
    if (tag & 0x20) {
      int rc = find_data_dir(v, l, buf, cap, used, leaf);
      if (rc != IEC_OK) return rc;
      if (leaf && *leaf) {
        if (rd.off != rd.n) return IEC_ERR_PARSE; /* 数据目录后面不能再夹别的项 */
        return IEC_OK;
      }
    } else if (tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_INT || tag == IEC_MMS_DATA_UINT ||
               tag == IEC_MMS_DATA_FLOAT || tag == IEC_MMS_DATA_BITSTR || tag == IEC_MMS_DATA_VIS ||
               tag == IEC_MMS_DATA_OCTET || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_UTC ||
               tag == IEC_MMS_DATA_BTIME || tag == IEC_ASN_ENUMERATED) {
      if (leaf) *leaf = 1; /* 叶子没有分量 */
    } else if (tag != 0x02 && tag != 0x80)
      return IEC_ERR_PARSE; /* 数据目录里除 invoke 和 mmsDeletable/数组长度外不能夹未知原语 */
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* GetDataDirectory：结构 TypeDescription 里第一层分量名。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_data_dir(IecClient *client, const char *domain, const char *item, char *buf, size_t cap) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  size_t used = 0;
  int leaf = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !item) return IEC_ERR_ARG;
  if (buf && cap) buf[0] = 0;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_type_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_GET_VAR_ATTR) != 0) return IEC_ERR_PARSE;
  if (gvaa_mms_del(resp, n) != 0) return IEC_ERR_PARSE; /* GVAA 必须带 mmsDeletable 和类型描述 */
  rc = find_data_dir(resp, n, buf, cap, &used, &leaf);
  if (rc != IEC_OK) return rc;
  if (leaf == 2) return IEC_OK;
  if (leaf == 1) return IEC_OK; /* 叶子没有分量 */
  return IEC_ERR_PARSE;
}

/* GetAllDataValues。ln 是逻辑节点名。
   client 客户端句柄；domain MMS 域名；ln 逻辑节点名；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_read_all(IecClient *client, const char *domain, const char *ln, uint8_t *dst, size_t cap,
                        size_t *out_len) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!client || !client->open || !ln) return IEC_ERR_ARG;
  if (!cli_obj_ok(domain, ln)) return IEC_ERR_TYPE; /* 域名和逻辑节点名只能 ISO 646 可打印 */
  memset(&req, 0, sizeof(req));
  iec_mms_read_request(&req, client->invoke++, domain, ln);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  rc = mms_resp_err(resp, n);
  if (rc != IEC_OK) return rc;
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_READ) != 0) return IEC_ERR_PARSE;
  if (read_svc_ok(resp, n) != 0) return IEC_ERR_PARSE; /* 读应答服务体只能带访问结果列表 */
  /* 逻辑节点读回每个数据对象一条 AccessResult，不能按单变量要求正好一条。 */
  return take_read_list(resp, n, dst, cap, out_len);
}

/* QueryLogByTime。start_ms/stop_ms 对应条目时间前 4 字节。
   client 客户端句柄；journal 日志名；start_ms 时间起点；stop_ms 时间终点；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_log_by_time(IecClient *client, const char *journal, uint32_t start_ms, uint32_t stop_ms, char *buf,
                           size_t cap) {
  uint8_t after[8], prev[8];
  size_t after_n = 0, prev_n = 0;
  int have = 0, pages = 0, more = 0;
  size_t used = 0;
  if (!client || !client->open || !journal) return IEC_ERR_ARG;
  if (!journal[0] || !iec_vis_charset_ok((const uint8_t *)journal, strlen(journal)))
    return IEC_ERR_ARG; /* 日志名不能空，且只能 ISO 646 可打印 */
  if (buf && cap) buf[0] = 0;
  do {
    IecBuf req;
    uint8_t resp[IEC_MMS_RX_CAP];
    size_t n = 0;
    int rc;
    memset(&req, 0, sizeof(req));
    iec_mms_journal_read_time_request(&req, client->invoke++, journal, start_ms, stop_ms, have ? after : NULL,
                                      have ? after_n : 0);
    rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
    iec_buf_free(&req);
    if (rc != IEC_OK) return rc;
    {
      int er = mms_resp_err(resp, n);
      if (er != IEC_OK) return er;
    }
    if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
    if (confirmed_has_svc(resp, n, IEC_MMS_READ_JOURNAL) != 0) return IEC_ERR_PARSE;
    if (journal_svc_ok(resp, n) != 0) return IEC_ERR_PARSE; /* 日志条目必须是 JournalEntry SEQUENCE */
    if (walk_ann(resp, n, buf, cap, &used) != 0) return IEC_ERR_ARG;
    more = journal_more(resp, n);
    if (more < 0) return IEC_ERR_PARSE; /* 日志 moreFollows 必须 1 字节 */
    have = last_journal_id(resp, n, after, &after_n) == 0;
    if (journal_page_stall(more, have, after, after_n, prev, &prev_n)) return IEC_ERR_STATE;
    pages++;
  } while (more && have && pages < 4096);
  if (more) return IEC_ERR_STATE;
  return IEC_OK;
}

/* 读控制块 DatSet，拼成 LN$数据集。GoCB / SVCB / LCB 共用。
   client 客户端句柄；domain MMS 域名；cb 控制块名；item MMS 对象名；cap 缓冲容量。 */
static int cb_dataset_item(IecClient *client, const char *domain, const char *cb, char *item, size_t cap) {
  char vis[IEC_MMS_ITEM_MAX];
  char attr[IEC_MMS_ITEM_MAX + 24];
  const char *dollar;
  size_t nln;
  if (!cb || !item || !cap) return IEC_ERR_ARG;
  if (cb_attr(attr, sizeof(attr), cb, "DatSet") != 0) return IEC_ERR_ARG;
  vis[0] = 0;
  if (iec_client_read_vis(client, domain, attr, vis, sizeof(vis)) != IEC_OK || !vis[0]) return IEC_ERR;
  if (strchr(vis, '$')) {
    const char *use = vis;
    /* DatSet 在线上是 domain/LN$名，GetDataSetDirectory 只要 LN$名。 */
    if (domain && domain[0]) {
      size_t dn = strlen(domain);
      if (strncmp(vis, domain, dn) == 0 && vis[dn] == '/') use = vis + dn + 1;
    } else {
      const char *slash = strchr(vis, '/');
      if (slash && slash[1]) use = slash + 1;
    }
    if (iec_copy_str_fit(item, cap, use) != 0) return IEC_ERR_ARG;
    return IEC_OK;
  }
  dollar = strchr(cb, '$');
  nln = dollar ? (size_t)(dollar - cb) : strlen(cb);
  if (nln + 1 + strlen(vis) + 1 > cap) return IEC_ERR_ARG;
  memcpy(item, cb, nln);
  item[nln] = '$';
  if (iec_copy_str_fit(item + nln + 1, cap - nln - 1, vis) != 0) return IEC_ERR_ARG;
  return IEC_OK;
}

/* GetGoReference / GetMSVReference。index 从 0 起。
   client 客户端句柄；domain MMS 域名；cb 控制块名；index 下标，从 0 起；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_ds_ref(IecClient *client, const char *domain, const char *cb, int index, char *buf, size_t cap) {
  char ds[IEC_MMS_ITEM_MAX];
  char dir[IEC_MMS_RX_CAP];
  const char *p;
  int i = 0;
  if (!buf || !cap || index < 0) return IEC_ERR_ARG;
  buf[0] = 0;
  if (cb_dataset_item(client, domain, cb, ds, sizeof(ds)) != IEC_OK) return IEC_ERR;
  dir[0] = 0;
  if (iec_client_dataset_dir(client, domain, ds, dir, sizeof(dir)) != IEC_OK) return IEC_ERR;
  p = dir;
  while (*p) {
    const char *nl = strchr(p, '\n');
    size_t w = nl ? (size_t)(nl - p) : strlen(p);
    if (i == index) {
      if (w >= cap) return IEC_ERR_ARG;
      memcpy(buf, p, w);
      buf[w] = 0;
      return IEC_OK;
    }
    i++;
    p = nl ? nl + 1 : p + w;
    if (!nl) break;
  }
  return IEC_ERR_NOT_FOUND;
}

/* GetGOOSEElementNumber / GetMSVElementNumber。
   client 客户端句柄；domain MMS 域名；cb 控制块名；member 数据集成员；index 下标，从 0 起。 */
int iec_client_ds_element(IecClient *client, const char *domain, const char *cb, const char *member, int *index) {
  char ds[IEC_MMS_ITEM_MAX];
  char dir[IEC_MMS_RX_CAP];
  const char *p;
  int i = 0;
  if (!member || !index) return IEC_ERR_ARG;
  if (cb_dataset_item(client, domain, cb, ds, sizeof(ds)) != IEC_OK) return IEC_ERR;
  dir[0] = 0;
  if (iec_client_dataset_dir(client, domain, ds, dir, sizeof(dir)) != IEC_OK) return IEC_ERR;
  p = dir;
  while (*p) {
    const char *nl = strchr(p, '\n');
    size_t w = nl ? (size_t)(nl - p) : strlen(p);
    if (w == strlen(member) && strncmp(p, member, w) == 0) {
      *index = i;
      return IEC_OK;
    }
    i++;
    p = nl ? nl + 1 : p + w;
    if (!nl) break;
  }
  return IEC_ERR_NOT_FOUND;
}

int iec_client_goose_ref(IecClient *client, const char *domain, const char *gocb, int index, char *buf, size_t cap) {
  return iec_client_ds_ref(client, domain, gocb, index, buf, cap);
}

int iec_client_goose_element(IecClient *client, const char *domain, const char *gocb, const char *member, int *index) {
  return iec_client_ds_element(client, domain, gocb, member, index);
}

int iec_client_sv_ref(IecClient *client, const char *domain, const char *svcb, int index, char *buf, size_t cap) {
  return iec_client_ds_ref(client, domain, svcb, index, buf, cap);
}

int iec_client_sv_element(IecClient *client, const char *domain, const char *svcb, const char *member, int *index) {
  return iec_client_ds_element(client, domain, svcb, member, index);
}

/* MMS Cancel。invoke 用最近一次请求号。
   client 客户端句柄。 */
int iec_client_cancel(IecClient *client) {
  if (!client || !client->open) return IEC_FAIL(IEC_ERR_ARG, "not associated");
  return iec_client_cancel_invoke(client, client->invoke ? client->invoke - 1 : 0);
}

/* MMS Abort，会话 SI=25。
   client 客户端句柄。 */
int iec_client_abort(IecClient *client) {
  IecBuf req;
  int si = 0;
  const uint8_t *user = NULL;
  size_t user_len = 0;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) return IEC_FAIL(IEC_ERR_ARG, "not associated");
  iec_osi_abort(&req);
  if (iec_cotp_dt_prefix(&req) != 0 || cli_send(client, req.data, req.len) != 0) {
    iec_buf_free(&req);
    iec_client_close(client);
    set_err(client, "abort send failed");
    return IEC_ERR_IO;
  }
  iec_buf_free(&req);
  {
    uint8_t ses[IEC_MMS_RX_CAP];
    size_t ses_n = 0;
    if (cli_recv_ses(client, ses, sizeof(ses), &ses_n) != IEC_OK ||
        iec_osi_parse_spdu(ses, ses_n, &si, &user, &user_len) != 0 || si != IEC_SES_ABORT_AC || user_len) {
      iec_client_close(client);
      set_err(client, "abort accept failed");
      return IEC_ERR_PARSE; /* Abort 之后必须收到 Abort Accept */
    }
  }
  iec_client_close(client);
  IEC_INFO("aborted");
  return IEC_OK;
}

/* MMS Conclude，对应 ACSI Release。
   client 客户端句柄。 */
int iec_client_release(IecClient *client) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) return IEC_FAIL(IEC_ERR_ARG, "not associated");
  iec_mms_conclude_request(&req);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  if (n == 0 || resp[0] != IEC_MMS_PDU_CONCLUDE_RESP || !ber_complete(resp, n))
    return IEC_FAIL(IEC_ERR, "conclude pdu");
  {
    IecRd rd;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    rd.p = resp;
    rd.n = n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_PDU_CONCLUDE_RESP) return IEC_ERR_PARSE;
    if (l) return IEC_ERR_PARSE; /* Conclude-Response 应为空 */
    if (rd.off != rd.n) return IEC_ERR_PARSE;
  }
  iec_client_close(client);
  IEC_INFO("released");
  return IEC_OK;
}

/* GetServerStatus。logical 0 允许改状态，physical 0 运行。均可空。
   client 客户端句柄；logical 逻辑状态，可空；physical 物理状态，可空。 */
int iec_client_status(IecClient *client, uint32_t *logical, uint32_t *physical) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) return IEC_ERR_ARG;
  iec_mms_status_request(&req, client->invoke++);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_STATUS) != 0) return IEC_ERR_PARSE;
  if (take_status(resp, n, logical, physical) != 0) return IEC_ERR_PARSE;
  return IEC_OK;
}

/* TypeDescription 叶子必须带规定宽度；布尔、UtcTime、BinaryTime 内容应为空。
   tag 类型标签；v 内容；l 长度。 */
static int type_desc_ok(uint8_t tag, const uint8_t *v, size_t l) {
  uint32_t w = 0;
  if (tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_UTC || tag == IEC_MMS_DATA_BTIME)
    return l == 0 ? 0 : -1;
  if (tag == IEC_MMS_DATA_INT || tag == IEC_MMS_DATA_UINT) {
    if (iec_rd_uint(v, l, &w) != 0) return -1;
    if (w == 8 || w == 16 || w == 24 || w == 32 || w == 64 || w == 128) return 0;
    return -1; /* 整数宽度只能是这些位 */
  }
  if (tag == IEC_MMS_DATA_FLOAT) {
    if (iec_rd_uint(v, l, &w) != 0) return -1;
    return (w == 8 || w == 11) ? 0 : -1; /* 本库 float 写指数宽度 8 或 11 */
  }
  if (tag == IEC_MMS_DATA_BITSTR) {
    if (iec_rd_uint(v, l, &w) != 0 || w < 1 || w > IEC_BITSTR_MAX) return -1;
    return 0;
  }
  if (tag == IEC_MMS_DATA_VIS || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_OCTET) {
    if (iec_rd_uint(v, l, &w) != 0) return -1;
    return 0;
  }
  if (tag == IEC_MMS_DATA_ARRAY) {
    IecRd rd;
    uint8_t t2, t3;
    const uint8_t *v2, *v3;
    size_t l2, l3;
    uint32_t cnt = 0;
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &t2, &v2, &l2) != 0 || t2 != 0x80 || iec_rd_uint(v2, l2, &cnt) != 0 || cnt < 1)
      return -1; /* numberOfElements 必须至少 1 */
    if (iec_rd_tlv(&rd, &t3, &v3, &l3) != 0) return -1; /* 数组后面必须是元素类型 */
    if (type_desc_ok(t3, v3, l3) != 0) return -1;
    if (rd.off != rd.n) return -1; /* 数组类型后面不能剩半截 */
    return 0;
  }
  if (tag == IEC_MMS_DATA_STRUCT) {
    IecRd rd, comp;
    uint8_t t2, t3, t4;
    const uint8_t *v2, *v3, *v4;
    size_t l2, l3, l4;
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    while (iec_rd_tlv(&rd, &t2, &v2, &l2) == 0) {
      if (t2 != 0x30) return -1; /* 结构分量必须是 SEQUENCE */
      comp.p = v2;
      comp.n = l2;
      comp.off = 0;
      if (iec_rd_tlv(&comp, &t3, &v3, &l3) != 0 || t3 != 0x80) return -1;
      if (!l3 || !iec_vis_charset_ok(v3, l3)) return -1; /* 分量名不能空，且只能 ISO 646 */
      if (iec_rd_tlv(&comp, &t4, &v4, &l4) != 0) return -1; /* 名字后面必须是类型 */
      if (type_desc_ok(t4, v4, l4) != 0) return -1;
      if (comp.off != comp.n) return -1;
    }
    if (rd.off != rd.n) return -1;
    return 0;
  }
  if (tag == IEC_ASN_ENUMERATED) return 0;
  return -1; /* 不认识的 TypeDescription 标签失败 */
}

/* 从 TypeDescription 写出 bool/int/uint/float 等短名。
   p 当前缓冲；n 长度或个数；kind 种类；cap 缓冲容量。 */
static int type_kind(const uint8_t *p, size_t n, char *kind, size_t cap) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  const char *name = NULL;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    int k = -1;
    /* TypeDescription 上下文标签与 MMS Data 相同：83 布尔 … A2 结构。 */
    if (tag == IEC_MMS_DATA_BOOL) k = IEC_KIND_BOOL;
    else if (tag == IEC_MMS_DATA_INT) k = IEC_KIND_INT;
    else if (tag == IEC_MMS_DATA_UINT) k = IEC_KIND_UINT;
    else if (tag == IEC_MMS_DATA_FLOAT) k = IEC_KIND_FLOAT;
    else if (tag == IEC_MMS_DATA_BITSTR) k = IEC_KIND_BITSTR;
    else if (tag == IEC_MMS_DATA_VIS) k = IEC_KIND_VIS;
    else if (tag == IEC_MMS_DATA_UTF8) k = IEC_KIND_UTF8;
    else if (tag == IEC_MMS_DATA_OCTET) k = IEC_KIND_OCTET;
    else if (tag == IEC_MMS_DATA_STRUCT) k = IEC_KIND_STRUCT;
    else if (tag == IEC_MMS_DATA_ARRAY && l && v[0] == 0x80) k = IEC_KIND_ARRAY;
    else if (tag == IEC_ASN_ENUMERATED) k = IEC_KIND_ENUM;
    else if (tag == IEC_MMS_DATA_UTC) k = IEC_KIND_UTC;
    else if (tag == IEC_MMS_DATA_BTIME) k = IEC_KIND_BTIME;
    if (k >= 0) name = iec_kind_name(k);
    if (name) {
      if (type_desc_ok(tag, v, l) != 0) return -1; /* 结构和数组也要走完分量 */
      if (kind && cap) {
        if (iec_copy_str_fit(kind, cap, name) != 0) return -1;
      }
      return rd.off == rd.n ? 0 : -1; /* 类型描述后面不能剩半截 */
    }
    if (tag & 0x20) {
      if (type_kind(v, l, kind, cap) == 0) return rd.off == rd.n ? 0 : -1;
    } else if (tag != 0x02 && tag != 0x80)
      return -1; /* 类型扫描里除 invoke 和 mmsDeletable 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

/* GetVariableAccessAttributes。kind 写出 bool/int/uint/float/bitstr/vis/utf8/utc/octet/struct。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；kind 种类；cap 缓冲容量。 */
int iec_client_data_def(IecClient *client, const char *domain, const char *item, char *kind, size_t cap) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !domain || !item) return IEC_ERR_ARG;
  if (kind && cap) kind[0] = 0;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_type_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_GET_VAR_ATTR) != 0) return IEC_ERR_PARSE;
  if (gvaa_mms_del(resp, n) != 0) return IEC_ERR_PARSE; /* GVAA 必须带 mmsDeletable 和类型描述 */
  return type_kind(resp, n, kind, cap) == 0 ? IEC_OK : IEC_ERR_PARSE;
}

static int cat_s(char *dst, size_t cap, size_t *used, const char *s) {
  size_t n;
  if (!s) return 0;
  n = strlen(s);
  if (*used + n >= cap) return -1;
  memcpy(dst + *used, s, n);
  *used += n;
  dst[*used] = 0;
  return 0;
}

static int fmt_one(uint8_t tag, const uint8_t *v, size_t l, char *dst, size_t cap, size_t *used);

static int fmt_scan(const uint8_t *p, size_t n, char *dst, size_t cap, size_t *used) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &v, &l) == 0) {
    if (tag == IEC_MMS_DATA_BOOL || tag == IEC_MMS_DATA_INT || tag == IEC_MMS_DATA_UINT ||
        tag == IEC_MMS_DATA_FLOAT || tag == IEC_MMS_DATA_BITSTR || tag == IEC_MMS_DATA_VIS ||
        tag == IEC_MMS_DATA_OCTET || tag == IEC_MMS_DATA_STRUCT || tag == IEC_ASN_ENUMERATED ||
        tag == IEC_MMS_DATA_UTC || tag == IEC_MMS_DATA_UTF8 || tag == IEC_MMS_DATA_BTIME) {
      if (fmt_one(tag, v, l, dst, cap, used) != 0) return -1;
      return rd.off == rd.n ? 0 : -1; /* 类型描述后面不能剩半截 */
    }
    /* 0xA1 既是确认响应 PDU 也是 array；只有带 numberOfElements(0x80) 才当类型。 */
    if (tag == IEC_MMS_DATA_ARRAY && l && v[0] == 0x80) {
      if (fmt_one(tag, v, l, dst, cap, used) != 0) return -1;
      return rd.off == rd.n ? 0 : -1;
    }
    if ((tag & 0x20) && fmt_scan(v, l, dst, cap, used) == 0) return rd.off == rd.n ? 0 : -1; /* 包在外面的 TLV 后面不能剩半截 */
    if (tag != 0x02 && tag != 0x80 && !(tag & 0x20))
      return -1; /* 类型描述扫描里除 invoke 和 mmsDeletable 外不能夹未知原语 */
  }
  if (rd.off != rd.n) return -1;
  return -1;
}

static int fmt_one(uint8_t tag, const uint8_t *v, size_t l, char *dst, size_t cap, size_t *used) {
  if (tag == IEC_MMS_DATA_STRUCT) {
    IecRd rd;
    uint8_t t;
    const uint8_t *val;
    size_t ln;
    int first = 1;
    if (cat_s(dst, cap, used, "struct{") != 0) return -1;
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    while (iec_rd_tlv(&rd, &t, &val, &ln) == 0) {
      IecRd c;
      uint8_t t2;
      const uint8_t *v2;
      size_t l2;
      char nm[IEC_MMS_ITEM_MAX];
      if (t != 0x30) return -1; /* 结构分量必须是 SEQUENCE */
      if (!first && cat_s(dst, cap, used, ",") != 0) return -1;
      first = 0;
      c.p = val;
      c.n = ln;
      c.off = 0;
      nm[0] = 0;
      if (iec_rd_tlv(&c, &t2, &v2, &l2) != 0 || t2 != 0x80) return -1;
      if (l2 == 0 || !iec_vis_charset_ok(v2, l2)) return -1; /* 分量名不能空，且只能 ISO 646 */
      if (iec_copy_vis_fit(v2, l2, nm, sizeof(nm)) != 0) return -1;
      if (cat_s(dst, cap, used, nm) != 0) return -1;
      if (cat_s(dst, cap, used, ":") != 0) return -1;
      if (fmt_scan(c.p + c.off, c.n - c.off, dst, cap, used) != 0) return -1;
      c.off = c.n; /* 类型已由 fmt_scan 扫完，游标要落到分量末尾 */
    }
    if (rd.off != rd.n) return -1;
    return cat_s(dst, cap, used, "}");
  }
  if (tag == IEC_MMS_DATA_ARRAY) {
    IecRd rd;
    uint8_t t;
    const uint8_t *val;
    size_t ln;
    uint32_t cnt = 0;
    char nb[16];
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &t, &val, &ln) != 0 || t != 0x80 || iec_rd_uint(val, ln, &cnt) != 0) return -1;
    snprintf(nb, sizeof(nb), "array[%u]:", (unsigned)cnt);
    if (cat_s(dst, cap, used, nb) != 0) return -1;
    return fmt_scan(rd.p + rd.off, rd.n - rd.off, dst, cap, used);
  }
  {
    int k = IEC_KIND_STRUCT;
    uint32_t w = 0;
    char named[16];
    if (tag == IEC_MMS_DATA_BOOL) k = IEC_KIND_BOOL;
    else if (tag == IEC_MMS_DATA_INT) k = IEC_KIND_INT;
    else if (tag == IEC_MMS_DATA_UINT) k = IEC_KIND_UINT;
    else if (tag == IEC_MMS_DATA_FLOAT) k = IEC_KIND_FLOAT;
    else if (tag == IEC_MMS_DATA_BITSTR) k = IEC_KIND_BITSTR;
    else if (tag == IEC_MMS_DATA_VIS) k = IEC_KIND_VIS;
    else if (tag == IEC_MMS_DATA_UTF8) k = IEC_KIND_UTF8;
    else if (tag == IEC_MMS_DATA_OCTET) k = IEC_KIND_OCTET;
    else if (tag == IEC_ASN_ENUMERATED) k = IEC_KIND_ENUM;
    else if (tag == IEC_MMS_DATA_UTC) k = IEC_KIND_UTC;
    else if (tag == IEC_MMS_DATA_BTIME) k = IEC_KIND_BTIME;
    if (type_desc_ok(tag, v, l) != 0) return -1; /* 叶子类型必须带宽度 */
    if ((tag == IEC_MMS_DATA_INT || tag == IEC_MMS_DATA_UINT) && iec_rd_uint(v, l, &w) == 0 &&
        (w == 8 || w == 16 || w == 24 || w == 64 || w == 128)) {
      snprintf(named, sizeof(named), "%s%u", iec_kind_name(k), (unsigned)w);
      return cat_s(dst, cap, used, named);
    }
    if ((tag == IEC_MMS_DATA_VIS || tag == IEC_MMS_DATA_UTF8) && iec_rd_uint(v, l, &w) == 0 && w && w != 255) {
      snprintf(named, sizeof(named), "%s%u", iec_kind_name(k), (unsigned)w);
      return cat_s(dst, cap, used, named);
    }
    if (tag == IEC_MMS_DATA_FLOAT && iec_rd_uint(v, l, &w) == 0 && w == 11) {
      snprintf(named, sizeof(named), "float11");
      return cat_s(dst, cap, used, named);
    }
    return cat_s(dst, cap, used, iec_kind_name(k));
  }
}

int iec_client_data_def_text(IecClient *client, const char *domain, const char *item, char *text, size_t cap) {
  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0, used = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open || !domain || !item || !text || cap == 0) return IEC_ERR_ARG;
  text[0] = 0;
  if (!cli_obj_ok(domain, item)) return IEC_ERR_TYPE; /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_type_request(&req, client->invoke++, domain, item);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) return rc;
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) return er;
  }
  if (!ber_complete(resp, n)) return IEC_ERR_PARSE;
  if (confirmed_has_svc(resp, n, IEC_MMS_GET_VAR_ATTR) != 0) return IEC_ERR_PARSE;
  if (gvaa_mms_del(resp, n) != 0) return IEC_ERR_PARSE; /* GVAA 必须带 mmsDeletable 和类型描述 */
  return fmt_scan(resp, n, text, cap, &used) == 0 ? IEC_OK : IEC_ERR_PARSE;
}
