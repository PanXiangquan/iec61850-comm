#ifndef IEC_CLIENT_PRIV_H
#define IEC_CLIENT_PRIV_H
/* MMS 客户端内部状态。字段顺序与拆出前相同，布局和性能不变。 */

struct IecClient {
  /* 连接与关联 */
  IecSock fd;          /* TCP 套接字，未连接为 IEC_SOCK_NONE */
  IecTls *tls;         /* 非空则 TPKT 走 62351-3 TLS */
  int open;            /* 非 0 表示已完成 MMS 关联 */
  uint32_t invoke;     /* 下一请求的 invokeID */
  /* 错误、名字表和报告缓存 */
  char err[IEC_MMS_ITEM_MAX];       /* 最近一次错误文本 */
  char names[IEC_MMS_RX_CAP]; /* GetNameList 缓存，须能装下完整名字表 */
  int name_count;      /* names 里的条目数 */
  uint8_t note[IEC_MMS_RX_CAP]; /* 写响应前面的信息报告 */
  size_t note_len;     /* note 有效长度 */
  uint8_t *rpt[32];    /* 确认请求期间收到的报告，留给 read_report */
  size_t rpt_n[32]; /* 各条缓存报告的长度。 */
  int nrpt; /* 已缓存、尚未取走的报告条数。 */
  /* 关联协商与未完成请求 */
  uint32_t max_pdu;    /* 关联协商的 localDetailCalling */
  uint32_t outstanding; /* 关联协商的 maxServOutstandingCalling */
  uint32_t inflight;     /* 已发出尚未等到响应的确认请求数 */
  uint32_t pend[IEC_MMS_OUTSTANDING_MAX]; /* post_read 尚未等到的 invokeID */
  int npend;             /* pend 有效个数 */
  /* 寻址、文件和 keepalive */
  IecOsiAddr osi;      /* TSEL/SSEL/PSEL/AP-Title/口令 */
  IecBlob *files;      /* 供对端 ObtainFile 来拉 */
  int nfile; /* 文件份数。 */
  IecFrsm *frsm;   /* 对端来拉文件时的打开句柄 */
  int nfrsm; /* 已分配的文件句柄槽数。 */
  int frsm_seq; /* 下一个 FileOpen 句柄号。 */
  int ka_idle; /* TCP keepalive 空闲秒，0 关闭。 */
  int ka_intvl; /* keepalive 探测间隔秒。 */
  int ka_cnt; /* keepalive 探测次数。 */
  int edition; /* IEC_EDITION_*，0 表示兼容档 */
  char tls_cert[IEC_PATH_MAX]; /* 客户端证书 PEM，空则握手不送证书 */
  char tls_key[IEC_PATH_MAX]; /* 客户端私钥 PEM */
};

#endif
