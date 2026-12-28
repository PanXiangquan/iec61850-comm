/* 功能测试：对照 tests/demo.icd 走一遍公开接口。
   C 直接调 libiec61850；其它语言示例在 wrappers/ 与 examples/。 */
#include "iec61850/iec61850.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <pthread.h>
#include <unistd.h>
#endif

static int g_fail;
static int g_data_changes;
static volatile int g_assoc;
static int g_logs;
static char g_log_api[96];
static char g_log_msg[256];
static int g_log_level;
static char g_log_file[160];
static int g_log_line;

/* 库把日志交给这里，测试程序再决定是否打印。 */
static void on_log(void *user, int level, const char *api, const char *file, int line, const char *msg) {
  (void)user;
  g_logs++;
  g_log_level = level;
  g_log_line = line;
  snprintf(g_log_api, sizeof(g_log_api), "%s", api ? api : "");
  snprintf(g_log_msg, sizeof(g_log_msg), "%s", msg ? msg : "");
  snprintf(g_log_file, sizeof(g_log_file), "%s", file ? file : "");
}

/* 统计数据变化回调次数。 */
static void on_data(void *user, IecNode *node, int reason) {
  (void)user;
  (void)node;
  if (reason & IEC_TRG_DCHG) g_data_changes++;
}

/* 在二进制缓冲里查找报告标识。 */
static int memmem_id(const uint8_t *buf, size_t len, const char *id) {
  size_t n, i;
  if (!id) return 0;
  n = strlen(id);
  if (n > len) return 0;
  for (i = 0; i + n <= len; i++)
    if (memcmp(buf + i, id, n) == 0) return 1;
  return 0;
}

/* 查找固定字节串。布尔值编码里带 0，不能当 C 字符串搜。 */
static int find_pat(const uint8_t *buf, size_t len, const uint8_t *pat, size_t n) {
  size_t i;
  if (n == 0 || n > len) return 0;
  for (i = 0; i + n <= len; i++)
    if (memcmp(buf + i, pat, n) == 0) return 1;
  return 0;
}

/* 断言失败就计数，不立刻退出，方便一次看到多处问题。 */
static void expect(int cond, const char *msg) {
  if (!cond) {
    fprintf(stderr, "FAIL %s\n", msg);
    g_fail++;
  }
}

/* 读一个 BER 元素。长度短形式和长形式都认。 */
static int next_tlv(const uint8_t *p, size_t n, size_t *off, uint8_t *tag, const uint8_t **val, size_t *len) {
  size_t i = *off;
  uint8_t l;
  size_t ln = 0;
  int nb, k;
  if (i >= n) return -1;
  *tag = p[i++];
  if (i >= n) return -1;
  l = p[i++];
  if (l & 0x80) {
    nb = l & 0x7f;
    if (nb <= 0 || nb > 3 || i + (size_t)nb > n) return -1;
    for (k = 0; k < nb; k++) ln = (ln << 8) | p[i++];
  } else {
    ln = l;
  }
  if (i + ln > n) return -1;
  *val = p + i;
  *len = ln;
  *off = i + ln;
  return 0;
}

/* 在 8-1 PDU 末尾追加一个空 TLV，并改 9-2 头和 PDU 长度。dst 要比原帧多 4 字节。 */
static int frame_append_empty(const uint8_t *src, size_t n, uint8_t et_hi, uint8_t et_lo, uint8_t pdu_tag,
                              uint8_t extra_tag, uint8_t *dst, size_t cap, size_t *out) {
  size_t i, et = 0;
  uint16_t l92, lpdu;
  if (!src || !dst || !out || n + 4 > cap || n < 22) return -1;
  memcpy(dst, src, n);
  for (i = 12; i + 1 < n; i++) {
    if (dst[i] == et_hi && dst[i + 1] == et_lo) {
      et = i + 2;
      break;
    }
  }
  if (!et || et + 12 > n) return -1;
  l92 = (uint16_t)((dst[et + 2] << 8) | dst[et + 3]);
  if (dst[et + 8] != pdu_tag || dst[et + 9] != 0x82) return -1;
  lpdu = (uint16_t)((dst[et + 10] << 8) | dst[et + 11]);
  dst[et + 2] = (uint8_t)((l92 + 4) >> 8);
  dst[et + 3] = (uint8_t)(l92 + 4);
  dst[et + 10] = (uint8_t)((lpdu + 4) >> 8);
  dst[et + 11] = (uint8_t)(lpdu + 4);
  dst[n] = extra_tag;
  dst[n + 1] = 0x82;
  dst[n + 2] = 0;
  dst[n + 3] = 0;
  *out = n + 4;
  return 0;
}

/* 对照演示模型里 BRCB 的 OptFields，检查 8-1 字段顺序和类型。 */
static void check_brcb_pdu(const uint8_t *buf, size_t len) {
  size_t off = 0;
  size_t ioff = 0;
  uint8_t tag;
  const uint8_t *body;
  const uint8_t *val;
  size_t bl = 0;
  size_t vl = 0;
  int idx = 0;
  int saw_time = 0;
  int saw_entry = 0;
  int saw_reason = 0;
  int saw_utc = 0;
  expect(next_tlv(buf, len, &off, &tag, &body, &bl) == 0 && tag == 0xA2, "report is one structure");
  expect(off == len, "report has no trailing bytes");
  while (next_tlv(body, bl, &ioff, &tag, &val, &vl) == 0) {
    if (idx == 0) expect(tag == 0x8A, "RptID first");
    if (idx == 1) expect(tag == 0x84 && vl == 3 && val[0] == 6 && val[1] == 0x7B && val[2] == 0, "OptFlds");
    if (tag == 0x8C) {
      saw_time = 1;
      expect(vl == 6, "TimeOfEntry is 6 bytes");
    }
    if (tag == 0x91) saw_utc = 1;
    if (tag == 0x89) {
      saw_entry = 1;
      expect(vl == 8, "EntryID is 8 bytes");
    }
    if (tag == 0x84 && idx > 1 && vl == 2 && val[0] == 2 && val[1] == 0x40) saw_reason = 1;
    idx++;
  }
  expect(saw_time && !saw_utc, "binary time, not utc");
  expect(saw_entry, "entry id present");
  expect(saw_reason, "data-change reason");
}

/* 创建模型并装入 SCL。 */
static int load(const char *path, IecModel **out) {
  IecModel *m = iec_model_create();
  int rc;
  expect(m != NULL, "create");
  rc = iec_model_load_file(m, path);
  if (rc != IEC_OK) {
    fprintf(stderr, "load %s -> %s\n", path, iec_strerror(rc));
    iec_model_destroy(m);
    g_fail++;
    return rc;
  }
  *out = m;
  return IEC_OK;
}

/* 检查域名、读写、取代和报告标识。 */
static void test_model(const char *path) {
  IecModel *m = NULL;
  IecNode *n;
  int v = 0;
  float f = 0;
  uint32_t bits = 0;
  int bl = 0;
  int i, br = 0, ur = 0;
  const char *a, *b;
  if (load(path, &m) != IEC_OK) return;
  expect(strcmp(iec_fc_name(IEC_FC_ST), "ST") == 0 && strcmp(iec_fc_name(IEC_FC_BR), "BR") == 0 &&
             strcmp(iec_fc_name(IEC_FC_US), "US") == 0 && strcmp(iec_fc_name(IEC_FC_SR), "SR") == 0 &&
             strcmp(iec_fc_name(IEC_FC_XX), "XX") == 0 && iec_fc_name(-1)[0] == 0,
         "fc names");
  expect(strcmp(iec_kind_name(IEC_KIND_BOOL), "bool") == 0 && strcmp(iec_kind_name(IEC_KIND_UTC), "utc") == 0 &&
             strcmp(iec_kind_name(IEC_KIND_ARRAY), "array") == 0 && strcmp(iec_kind_name(IEC_KIND_ENUM), "enum") == 0 &&
             strcmp(iec_kind_name(IEC_KIND_UTF8), "utf8") == 0 && strcmp(iec_kind_name(IEC_KIND_BTIME), "btime") == 0 &&
             iec_kind_name(-1)[0] == 0,
         "kind names");
  expect(iec_model_domain_count(m) == 1, "one domain");
  expect(strcmp(iec_model_domain_name(m, 0), "DEMOLD0") == 0, "domain name");
  expect(iec_model_ln_count(NULL, "DEMOLD0") == 0, "ln count null");
  expect(iec_model_ln_count(m, "NOPE") == 0, "ln count missing");
  expect(iec_model_ln_count(m, "DEMOLD0") == 5, "ln count");
  expect(iec_model_ln_count(m, NULL) == 5, "ln count first ld");
  expect(iec_model_ln_count(m, "") == 5, "ln count empty domain");
  expect(iec_model_ln_at(NULL, "DEMOLD0", 0) == NULL, "ln at null");
  expect(iec_model_ln_at(m, "DEMOLD0", -1) == NULL, "ln at neg");
  expect(iec_model_ln_at(m, "DEMOLD0", 5) == NULL, "ln at oob");
  expect(iec_model_ln_at(m, "NOPE", 0) == NULL, "ln at missing ld");
  {
    IecNode *ln0 = iec_model_ln_at(m, "DEMOLD0", 0);
    int seen_lln0 = 0, seen_ggio = 0, seen_cswi = 0, k;
    expect(ln0 && strcmp(iec_node_name(ln0), "LLN0") == 0, "ln at 0 LLN0");
    for (k = 0; k < iec_model_ln_count(m, "DEMOLD0"); k++) {
      const char *nm = iec_node_name(iec_model_ln_at(m, "DEMOLD0", k));
      if (nm && strcmp(nm, "LLN0") == 0) seen_lln0 = 1;
      if (nm && strcmp(nm, "GGIO1") == 0) seen_ggio = 1;
      if (nm && strcmp(nm, "CSWI1") == 0) seen_cswi = 1;
    }
    expect(seen_lln0 && seen_ggio && seen_cswi, "ln names");
    expect(iec_model_ln_at(m, NULL, 0) == ln0, "ln at first ld");
  }
  {
    IecNode *mag = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
    float fv = 0;
    expect(mag && iec_node_get_float(mag, &fv) == IEC_OK && fv > 0.2f && fv < 0.3f, "nested sdi mag f");
  }
  {
    IecModel *bad = iec_model_create();
    static const char xml[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"X\"/><IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"MISSING\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"OTHER\" lnClass=\"LLN0\"/></DataTypeTemplates></SCL>";
    expect(bad != NULL, "missing type model");
    expect(bad && iec_model_load_memory(bad, xml, strlen(xml)) == IEC_ERR_PARSE, "missing lnodetype");
    iec_model_destroy(bad);
  }
  {
    IecModel *im = iec_model_create();
    static const char iedtype[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\" type=\"T1\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\" iedType=\"T1\"><DO name=\"Mod\" type=\"SPS_T\"/>"
        "<DO name=\"NamPlt\" type=\"LPL_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "<DOType id=\"LPL_T\" cdc=\"LPL\"><DA name=\"vendor\" fc=\"DC\" bType=\"VisString255\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dup[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\" type=\"T1\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\" iedType=\"T1\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\" iedType=\"T1\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(im && iec_model_load_memory(im, iedtype, strlen(iedtype)) == IEC_OK, "iedType load");
    expect(im && iec_model_find(im, "XLD0/LLN0.NamPlt.vendor") != NULL, "iedType pick");
    iec_model_destroy(im);
    im = iec_model_create();
    expect(im && iec_model_load_memory(im, dup, strlen(dup)) == IEC_ERR_PARSE, "iedType duplicate");
    iec_model_destroy(im);
  }
  {
    IecModel *im = iec_model_create();
    IecNode *op, *ind;
    uint8_t buf[256];
    size_t nout = 0;
    int v = 0;
    static const char xml[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Op\" type=\"SPS_T\" transient=\"true\"/>"
        "<DO name=\"Ind\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(im && iec_model_load_memory(im, xml, strlen(xml)) == IEC_OK, "transient load");
    op = im ? iec_model_find(im, "XLD0/LLN0.Op.stVal") : NULL;
    ind = im ? iec_model_find(im, "XLD0/LLN0.Ind.stVal") : NULL;
    expect(op && iec_node_transient(op) == 1, "transient flag");
    expect(ind && iec_node_transient(ind) == 0, "transient off");
    expect(op && iec_node_set_bool(op, 1) == IEC_OK, "transient set");
    expect(op && iec_node_get_bool(op, &v) == IEC_OK && v == 1, "transient hold");
    expect(im && iec_model_data_read(im, "XLD0", "LLN0$ST$Op", buf, sizeof(buf), &nout) == IEC_OK, "transient read");
    expect(op && iec_node_get_bool(op, &v) == IEC_OK && v == 0, "transient consume");
    expect(ind && iec_node_set_bool(ind, 1) == IEC_OK, "steady set");
    expect(im && iec_model_data_read(im, "XLD0", "LLN0$ST$Ind", buf, sizeof(buf), &nout) == IEC_OK, "steady read");
    expect(ind && iec_node_get_bool(ind, &v) == IEC_OK && v == 1, "steady keep");
    iec_model_destroy(im);
  }
  {
    IecModel *im = iec_model_create();
    IecNode *seld;
    IecCtlCmd cmd;
    int v = 0, cause = 0;
    static const char xml[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
        "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates>"
        "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"DPC_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "<DOType id=\"DPC_T\" cdc=\"DPC\">"
        "<DA name=\"stVal\" fc=\"ST\" bType=\"Dbpos\"/>"
        "<DA name=\"stSeld\" fc=\"ST\" bType=\"BOOLEAN\"/>"
        "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"><Val>2</Val></DA>"
        "<DA name=\"sboTimeout\" fc=\"CF\" bType=\"INT32\"><Val>30000</Val></DA>"
        "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
        "</DOType>"
        "<DAType id=\"OperBool\">"
        "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
        "<BDA name=\"origin\" bType=\"Struct\" type=\"Originator\"/>"
        "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
        "<BDA name=\"T\" bType=\"Timestamp\"/>"
        "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
        "<BDA name=\"Check\" bType=\"Check\"/>"
        "</DAType>"
        "<DAType id=\"Originator\">"
        "<BDA name=\"orCat\" bType=\"INT32\"/>"
        "<BDA name=\"orIdent\" bType=\"Octet64\"/>"
        "</DAType>"
        "</DataTypeTemplates></SCL>";
    expect(im && iec_model_load_memory(im, xml, strlen(xml)) == IEC_OK, "stSeld load");
    seld = im ? iec_model_find(im, "XLD0/CSWI1.Pos.stSeld") : NULL;
    expect(seld && iec_node_get_bool(seld, &v) == IEC_OK && v == 0, "stSeld idle");
    {
      static const uint8_t on[] = {0x83, 0x82, 0x00, 0x01, 0x01};
      expect(im && iec_model_data_write(im, "XLD0", "CSWI1$ST$Pos$stSeld", on, sizeof(on)) != IEC_OK, "stSeld write denied");
      expect(seld && iec_node_get_bool(seld, &v) == IEC_OK && v == 0, "stSeld write ignored");
    }
    expect(im && iec_control_select(im, "XLD0/CSWI1.Pos", 1, 0, &cause) == IEC_OK, "stSeld select");
    expect(im && iec_model_data_write(im, "XLD0", "CSWI1$CF$Pos$ctlModel",
                                     (const uint8_t *)"\x85\x82\x00\x01\x01", 5) != IEC_OK,
           "ctlModel locked");
    expect(im && iec_model_data_write(im, "XLD0", "CSWI1$CF$Pos$sboTimeout",
                                     (const uint8_t *)"\x85\x82\x00\x01\x32", 5) != IEC_OK,
           "sboTimeout locked");
    expect(seld && iec_node_get_bool(seld, &v) == IEC_OK && v == 1, "stSeld on");
    expect(im && iec_control_cancel(im, "XLD0/CSWI1.Pos", 1, &cause) == IEC_OK, "stSeld cancel");
    expect(im && iec_model_data_write(im, "XLD0", "CSWI1$CF$Pos$ctlModel",
                                     (const uint8_t *)"\x85\x82\x00\x01\x09", 5) != IEC_OK,
           "ctlModel range");
    expect(im && iec_model_data_write(im, "XLD0", "CSWI1$CF$Pos$sboTimeout",
                                     (const uint8_t *)"\x85\x82\x00\x01\xff", 5) != IEC_OK,
           "sboTimeout negative");
    expect(im && iec_model_data_write(im, "XLD0", "CSWI1$CF$Pos$sboTimeout",
                                     (const uint8_t *)"\x85\x82\x00\x01\x32", 5) == IEC_OK,
           "sboTimeout write");
    expect(im && iec_control_select(im, "XLD0/CSWI1.Pos", 1, 0, &cause) == IEC_OK, "sboTimeout short select");
    iec_control_tick(im, iec_mono_ms());
    iec_control_tick(im, iec_mono_ms() + 200);
    {
      int sel = 1;
      expect(im && iec_control_selected(im, "XLD0/CSWI1.Pos", &sel, NULL) == IEC_OK && sel == 0,
             "sboTimeout refresh");
    }
    expect(seld && iec_node_get_bool(seld, &v) == IEC_OK && v == 0, "stSeld off");
    expect(im && iec_control_select(im, "XLD0/CSWI1.Pos", 1, 0, &cause) == IEC_OK, "stSeld select2");
    memset(&cmd, 0, sizeof(cmd));
    cmd.client_id = 1;
    cmd.bool_valid = 1;
    cmd.bool_value = 1;
    expect(im && iec_control_operate(im, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "stSeld operate");
    expect(seld && iec_node_get_bool(seld, &v) == IEC_OK && v == 0, "stSeld after operate");
    iec_model_destroy(im);
  }
  {
    IecModel *im = iec_model_create();
    static const char badln[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"><Foo/></LN0></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char okpriv[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Private type=\"iec61850\">x</Private></LN0></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badattr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\" foo=\"1\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(im && iec_model_load_memory(im, badln, strlen(badln)) == IEC_ERR_PARSE, "unknown ln child");
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badel[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<Foo/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badel, strlen(badel)) == IEC_ERR_PARSE, "unregistered scl element");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    expect(im && iec_model_load_memory(im, badattr, strlen(badattr)) == IEC_ERR_PARSE, "unknown ied attr");
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badsvc[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><ReadWrite foo=\"1\"/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badsvc, strlen(badsvc)) == IEC_ERR_PARSE, "unknown services attr");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badsk[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><ReadWrite><Foo/></ReadWrite></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badsk, strlen(badsk)) == IEC_ERR_PARSE, "unknown services child");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badss[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<Substation name=\"S1\"><Foo/></Substation>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badss, strlen(badss)) == IEC_ERR_PARSE, "unknown substation child");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badu8[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"NamU\"><DAI name=\"setVal\"><Val>\xff</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"NamU\" type=\"VUD_T\"/></LNodeType>"
          "<DOType id=\"VUD_T\" cdc=\"VSG\"><DA name=\"setVal\" fc=\"SP\" bType=\"Unicode255\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badu8, strlen(badu8)) == IEC_ERR_PARSE, "utf8 scl bad");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char baddesc[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\" desc=\"\xff\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
          "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, baddesc, strlen(baddesc)) == IEC_ERR_PARSE, "utf8 desc bad");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badgs[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server><GOOSESecurity name=\"c1\" serialNumber=\"1\"><Foo/></GOOSESecurity></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badgs, strlen(badgs)) == IEC_ERR_PARSE, "unknown goose security child");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badcm[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"ctlModel\"><Val>9</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"INC_T\"/></LNodeType>"
          "<DOType id=\"INC_T\" cdc=\"INC\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT32\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badcm, strlen(badcm)) == IEC_ERR_PARSE, "ctlModel scl range");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    {
      static const char badto[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"sboTimeout\"><Val>-1</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"INC_T\"/></LNodeType>"
          "<DOType id=\"INC_T\" cdc=\"INC\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT32\"/>"
          "<DA name=\"sboTimeout\" fc=\"CF\" bType=\"INT32\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      expect(im && iec_model_load_memory(im, badto, strlen(badto)) == IEC_ERR_PARSE, "sboTimeout scl negative");
    }
    iec_model_destroy(im);
    im = iec_model_create();
    expect(im && iec_model_load_memory(im, okpriv, strlen(okpriv)) == IEC_OK, "ln private child");
    iec_model_destroy(im);
  }
  expect(iec_model_dataset_count(NULL, "DEMOLD0") == 0, "ds count null");
  expect(iec_model_dataset_count(m, "NOPE") == 0, "ds count missing");
  expect(iec_model_dataset_count(m, "DEMOLD0") == 1, "ds count");
  expect(iec_model_dataset_count(m, NULL) == 1, "ds count first ld");
  {
    char dsitem[64];
    char tiny[4];
    expect(iec_model_dataset_item(NULL, "DEMOLD0", 0, dsitem, sizeof(dsitem)) == IEC_ERR_ARG, "ds item null model");
    expect(iec_model_dataset_item(m, "DEMOLD0", 0, NULL, sizeof(dsitem)) == IEC_ERR_ARG, "ds item null dst");
    expect(iec_model_dataset_item(m, "DEMOLD0", 0, tiny, sizeof(tiny)) == IEC_ERR_ARG, "ds item tiny");
    expect(iec_model_dataset_item(m, "DEMOLD0", -1, dsitem, sizeof(dsitem)) == IEC_ERR_ARG, "ds item neg");
    expect(iec_model_dataset_item(m, "DEMOLD0", 1, dsitem, sizeof(dsitem)) == IEC_ERR_NOT_FOUND, "ds item oob");
    expect(iec_model_dataset_item(m, "NOPE", 0, dsitem, sizeof(dsitem)) == IEC_ERR_NOT_FOUND, "ds item missing ld");
    expect(iec_model_dataset_item(m, "DEMOLD0", 0, dsitem, sizeof(dsitem)) == IEC_OK &&
               strcmp(dsitem, "LLN0$dsMeas") == 0,
           "ds item");
    expect(iec_model_dataset_item(m, NULL, 0, dsitem, sizeof(dsitem)) == IEC_OK && strcmp(dsitem, "LLN0$dsMeas") == 0,
           "ds item first ld");
    expect(iec_model_dataset_member_count(NULL, "DEMOLD0", "LLN0$dsMeas") == 0, "ds mem count null");
    expect(iec_model_dataset_member_count(m, "DEMOLD0", "LLN0$nope") == 0, "ds mem count missing");
    expect(iec_model_dataset_member_count(m, "DEMOLD0", "LLN0$dsMeas") == 2, "ds mem count");
    expect(iec_model_dataset_member_count(m, NULL, "LLN0$dsMeas") == 2, "ds mem count first ld");
    expect(iec_model_dataset_member_at(NULL, "DEMOLD0", "LLN0$dsMeas", 0) == NULL, "ds mem at null");
    expect(iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$dsMeas", -1) == NULL, "ds mem at neg");
    expect(iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$dsMeas", 2) == NULL, "ds mem at oob");
    expect(iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$nope", 0) == NULL, "ds mem at missing");
    expect(iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$dsMeas", 0) ==
               iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal"),
           "ds mem 0");
    expect(iec_model_dataset_member_at(m, "DEMOLD0", "LLN0$dsMeas", 1) ==
               iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f"),
           "ds mem 1");
    expect(iec_model_dataset_member_at(m, NULL, "LLN0$dsMeas", 0) == iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal"),
           "ds mem first ld");
    expect(iec_model_dataset_dynamic(NULL, "DEMOLD0", "LLN0$dsMeas") == 0, "ds dyn null");
    expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$nope") == 0, "ds dyn missing");
    expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$dsMeas") == 0, "ds dyn scl");
    expect(iec_model_dataset_dynamic(m, NULL, "LLN0$dsMeas") == 0, "ds dyn first ld");
    {
      const char *tmp_mem[] = {"GGIO1$ST$Ind1$stVal"};
      expect(iec_model_dataset_create(NULL, "DEMOLD0", "LLN0$dsDev", tmp_mem, 1) == IEC_ERR_ARG, "ds create null");
      expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsEmpty", tmp_mem, 0) == IEC_ERR_ARG, "ds create empty");
      expect(iec_model_dataset_create(m, "DEMOLD0", "bad", tmp_mem, 1) == IEC_ERR_ARG, "ds create bad");
      {
        const char *many[257];
        int k;
        for (k = 0; k < 257; k++) many[k] = tmp_mem[0];
        expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsMany", many, 257) == IEC_ERR_ARG,
               "ds attr default"); /* 没写 maxAttributes 时最多 256 个成员 */
      }
      {
        const char *dupm[] = {"GGIO1$ST$Ind1$stVal", "GGIO1$ST$Ind1$stVal"};
        expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsDupM", dupm, 2) == IEC_ERR_ARG, "ds create dup mem");
      }
      expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsDev", tmp_mem, 1) == IEC_OK, "ds create");
      expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$dsDev") == 1, "ds create dyn");
      expect(iec_model_dataset_member_count(m, "DEMOLD0", "LLN0$dsDev") == 1, "ds create mem");
      expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsDev", tmp_mem, 1) == IEC_ERR_STATE, "ds create dup");
      expect(iec_model_dataset_delete(NULL, "DEMOLD0", "LLN0$dsDev") == IEC_ERR_ARG, "ds delete null");
      expect(iec_model_dataset_delete(m, "DEMOLD0", "LLN0$dsMeas") == IEC_ERR_STATE, "ds delete scl");
      expect(iec_model_dataset_delete(m, "DEMOLD0", "LLN0$dsDev") == IEC_OK, "ds delete");
      expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$dsDev") == 0, "ds delete gone");
      expect(iec_model_dataset_delete(m, "DEMOLD0", "LLN0$dsDev") == IEC_ERR_NOT_FOUND, "ds delete missing");
    }
    {
      IecModel *mm = NULL;
      const char *one[] = {"GGIO1$ST$Ind1$stVal"};
      const char *orig[] = {"GGIO1$ST$Ind1$stVal", "GGIO1$MX$AnIn1$mag$f"};
      const char *dupm[] = {"GGIO1$ST$Ind1$stVal", "GGIO1$ST$Ind1$stVal"};
      uint32_t grev, rrev;
      if (load(path, &mm) != IEC_OK) return;
      grev = iec_goose_conf_rev(mm, 0);
      rrev = iec_report_conf_rev(mm, 0);
      expect(iec_model_conf_ds_modify(mm) == 1, "demo modify default");
      expect(iec_model_dataset_modify(NULL, "DEMOLD0", "LLN0$dsMeas", one, 1) == IEC_ERR_ARG, "ds modify null");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsMeas", one, 0) == IEC_ERR_ARG, "ds modify empty");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsMeas", one, 1) == IEC_ERR_STATE, "ds modify enabled");
      expect(iec_goose_enable(mm, 0, 0) == IEC_OK, "goose off modify");
      expect(iec_sv_enable(mm, 0, 0) == IEC_OK && iec_sv_enable(mm, 1, 0) == IEC_OK, "sv off modify");
      expect(iec_lcb_enable(mm, 0, 0) == IEC_OK, "lcb off modify");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsMeas", dupm, 2) == IEC_ERR_ARG, "ds modify dup");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$nope", one, 1) == IEC_ERR_NOT_FOUND, "ds modify missing");
      expect(iec_model_dataset_create(mm, "DEMOLD0", "LLN0$dsDynM", one, 1) == IEC_OK, "ds dyn for modify");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsDynM", one, 1) == IEC_ERR_STATE, "ds modify dyn");
      expect(iec_model_dataset_delete(mm, "DEMOLD0", "LLN0$dsDynM") == IEC_OK, "ds dyn modify gone");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsMeas", one, 1) == IEC_OK, "ds modify");
      expect(iec_model_dataset_member_count(mm, "DEMOLD0", "LLN0$dsMeas") == 1, "ds modify nmem");
      expect(iec_goose_conf_rev(mm, 0) == grev + 1, "ds modify goose confrev");
      expect(iec_report_conf_rev(mm, 0) == rrev + 1, "ds modify rpt confrev");
      expect(iec_model_dataset_modify(mm, "DEMOLD0", "LLN0$dsMeas", orig, 2) == IEC_OK, "ds modify restore");
      expect(iec_model_dataset_member_count(mm, "DEMOLD0", "LLN0$dsMeas") == 2, "ds modify restore nmem");
      iec_model_destroy(mm);
    }
    {
      const char *rw_mem[] = {"GGIO1$ST$Ind1$stVal"};
      uint8_t dsbuf[64];
      size_t dsn = 0;
      const uint8_t offv[] = {0x83, 0x01, 0x00};
      int bv = 1;
      IecNode *st = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
      expect(iec_model_dataset_create(m, "DEMOLD0", "LLN0$dsRw", rw_mem, 1) == IEC_OK, "ds rw create");
      expect(iec_model_dataset_read(NULL, "DEMOLD0", "LLN0$dsRw", dsbuf, sizeof(dsbuf), &dsn) == IEC_ERR_ARG,
             "ds read null");
      expect(iec_model_dataset_read(m, "DEMOLD0", "LLN0$nope", dsbuf, sizeof(dsbuf), &dsn) == IEC_ERR_NOT_FOUND,
             "ds read missing");
      expect(iec_model_dataset_read(m, "DEMOLD0", "LLN0$dsRw", dsbuf, sizeof(dsbuf), &dsn) == IEC_OK && dsn > 0,
             "ds read");
      expect(iec_model_dataset_write(m, "DEMOLD0", "LLN0$dsRw", offv, sizeof(offv)) == IEC_OK, "ds write 0");
      {
        uint8_t badt[3] = {0x81, 0x01, 0x00};
        expect(iec_model_dataset_write(m, "DEMOLD0", "LLN0$dsRw", badt, sizeof(badt)) == IEC_ERR_PARSE,
               "ds write data tag");
      }
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "ds write applied");
      expect(iec_model_dataset_write(m, "DEMOLD0", "LLN0$dsRw", dsbuf, dsn) == IEC_OK, "ds write restore");
      {
        uint8_t extra[8];
        memcpy(extra, offv, sizeof(offv));
        extra[3] = 0x83;
        extra[4] = 0x01;
        extra[5] = 0x00;
        expect(iec_model_dataset_write(m, "DEMOLD0", "LLN0$dsRw", extra, 6) != IEC_OK, "ds write leftover");
      }
      {
        uint8_t tail[4] = {0x83, 0x01, 0x00, 0x00};
        expect(iec_model_dataset_write(m, "DEMOLD0", "LLN0$dsRw", tail, 4) != IEC_OK, "ds write tail");
      }
      expect(iec_model_dataset_delete(m, "DEMOLD0", "LLN0$dsRw") == IEC_OK, "ds rw delete");
    }
    {
      char names[16384], kind[16], text[512], dir[256];
      uint8_t all[4096], one[256];
      size_t an = 0, on = 0;
      int bv = 0;
      IecNode *st = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
      const uint8_t offv[] = {0x83, 0x01, 0x00};
      expect(iec_model_names(NULL, "DEMOLD0", IEC_NAME_VAR, names, sizeof(names)) == IEC_ERR_ARG, "names null");
      expect(iec_model_names(m, "DEMOLD0", 1, names, sizeof(names)) == IEC_ERR_ARG, "names unknown class");
      expect(iec_model_server_dir(m, names, sizeof(names)) == IEC_OK && strstr(names, "DEMOLD0") != NULL, "server dir");
      expect(iec_model_ln_dir(m, "DEMOLD0", names, sizeof(names)) == IEC_OK && strstr(names, "GGIO1") != NULL, "ln dir");
      expect(iec_model_ln_objects(m, "DEMOLD0", "GGIO1", IEC_LN_DATA, names, sizeof(names)) == IEC_OK &&
                 strstr(names, "GGIO1$ST$Ind1") != NULL,
             "ln objects");
      expect(iec_model_names(m, "DEMOLD0", IEC_NAME_VAR, names, sizeof(names)) == IEC_OK &&
                 strstr(names, "LLN0$GO$gcb$GoEna") != NULL,
             "model names cb attr");
      expect(iec_model_ln_objects(m, "DEMOLD0", "LLN0", IEC_LN_GOCB, names, sizeof(names)) == IEC_OK &&
                 strstr(names, "LLN0$GO$gcb") != NULL && strstr(names, "GoEna") == NULL,
             "ln gocb no attr");
      expect(iec_model_dataset_dir(m, "DEMOLD0", "LLN0$dsMeas", names, sizeof(names)) == IEC_OK && names[0] != 0,
             "ds dir");
      expect(iec_model_data_dir(m, "DEMOLD0", "GGIO1$ST$Ind1", dir, sizeof(dir)) == IEC_OK && strstr(dir, "stVal") != NULL,
             "data dir");
      expect(iec_model_data_dir(m, "DEMOLD0", "LLN0$GO$gcb", dir, sizeof(dir)) == IEC_OK && strstr(dir, "GoEna") != NULL &&
                 strstr(dir, "GoCBRef") != NULL,
             "gocb dir");
      expect(iec_model_data_def(m, "DEMOLD0", "LLN0$GO$gcb", kind, sizeof(kind)) == IEC_OK && strcmp(kind, "struct") == 0,
             "gocb def");
      expect(iec_model_data_dir(m, "DEMOLD0", "LLN0$MS$svcb", dir, sizeof(dir)) == IEC_OK && strstr(dir, "SvCBRef") != NULL,
             "svcb dir");
      expect(iec_model_data_dir(m, "DEMOLD0", "LLN0$GO$gcb$DstAddress", dir, sizeof(dir)) == IEC_OK &&
                 strstr(dir, "Addr") != NULL && strstr(dir, "APPID") != NULL,
             "gocb phy dir");
      expect(iec_model_data_def(m, "DEMOLD0", "LLN0$GO$gcb$DstAddress$Addr", kind, sizeof(kind)) == IEC_OK &&
                 strcmp(kind, "octet") == 0,
             "gocb phy addr def");
      {
        uint8_t phyv[32];
        size_t phyn = 0;
        expect(iec_model_data_read(m, "DEMOLD0", "LLN0$GO$gcb$DstAddress$Addr", phyv, sizeof(phyv), &phyn) == IEC_OK &&
                   phyn >= 8 && phyv[0] == 0x89,
               "gocb phy addr");
      }
      expect(iec_model_data_def(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal", kind, sizeof(kind)) == IEC_OK &&
                 strcmp(kind, "bool") == 0,
             "data def");
      expect(iec_model_data_def_text(m, "DEMOLD0", "GGIO1$ST$Ind1", text, sizeof(text)) == IEC_OK &&
                 strstr(text, "stVal:bool") != NULL,
             "data def text");
      expect(iec_model_data_read(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal", one, sizeof(one), &on) == IEC_OK && on > 0,
             "data read");
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK, "stVal before write");
      expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal", offv, sizeof(offv)) == IEC_OK, "data write");
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "data write applied");
      expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal", one, on) == IEC_OK, "data write restore");
      expect(iec_model_read_all(m, "DEMOLD0", "GGIO1", all, sizeof(all), &an) == IEC_OK && an > 0, "read all");
      expect(iec_model_all_cb(m, "DEMOLD0", "LLN0", names, sizeof(names)) == IEC_OK && strstr(names, "LLN0$") != NULL,
             "all cb");
      expect(iec_model_all_cb_values(m, "DEMOLD0", "LLN0", all, sizeof(all), &an) == IEC_OK && an > 0, "all cb values");
    }
    {
      char vendor[64], mdl[64], rev[80], mem[160];
      uint32_t logical = 1, physical = 1, entries = 99;
      int idx = -1;
      expect(iec_model_identify(NULL, vendor, sizeof(vendor), mdl, sizeof(mdl), rev, sizeof(rev)) == IEC_ERR_ARG,
             "identify null");
      expect(iec_model_identify(m, vendor, sizeof(vendor), mdl, sizeof(mdl), rev, sizeof(rev)) == IEC_OK &&
                 vendor[0] != 0 && mdl[0] != 0 && rev[0] != 0,
             "identify");
      expect(iec_model_status(m, &logical, &physical) == IEC_OK && logical == 0 && physical == 0, "status");
      expect(iec_model_set_status(m, 1, 2) == IEC_OK, "set status");
      expect(iec_model_status(m, &logical, &physical) == IEC_OK && logical == 1 && physical == 2, "status after set");
      expect(iec_model_set_status(m, 4, 0) == IEC_ERR_ARG, "set status range");
      expect(iec_model_set_status(m, 0, 0) == IEC_OK, "status restore");
      expect(iec_goose_ref(m, "DEMOLD0", "LLN0$GO$gcb", 0, mem, sizeof(mem)) == IEC_OK && strstr(mem, "Ind1") != NULL,
             "goose ref");
      expect(iec_goose_element(m, "DEMOLD0", "LLN0$GO$gcb", mem, &idx) == IEC_OK && idx == 0, "goose element");
      expect(iec_sv_ref(m, "DEMOLD0", "LLN0$MS$svcb", 1, mem, sizeof(mem)) == IEC_OK && mem[0] != 0, "sv ref");
      expect(iec_sv_element(m, "DEMOLD0", "LLN0$MS$svcb", mem, &idx) == IEC_OK && idx == 1, "sv element");
      expect(iec_model_ds_ref(m, "DEMOLD0", "LLN0$RP$urcb01", 0, mem, sizeof(mem)) == IEC_OK, "rcb ds ref");
      expect(iec_model_ds_element(m, "DEMOLD0", "LLN0$RP$urcb01", mem, &idx) == IEC_OK && idx == 0, "rcb ds element");
      expect(iec_log_status(m, "LLN0", &entries) == IEC_OK, "log status exists");
      expect(iec_log_status(m, "NOLOG", &entries) == IEC_ERR_NOT_FOUND, "log status missing");
    }
  }
  expect(strcmp(iec_model_ied_name(m), "DEMO") == 0, "ied name");
  expect(strcmp(iec_model_ap_name(m), "S1") == 0, "ap name");
  {
    char ip[16], sub[16], gw[16];
    uint16_t outer = 1;
    expect(iec_model_ip(m, ip, sizeof(ip)) == IEC_OK && strcmp(ip, "192.168.1.10") == 0, "scl ip");
    expect(iec_model_ip_subnet(m, sub, sizeof(sub)) == IEC_OK && strcmp(sub, "255.255.255.0") == 0, "scl subnet");
    expect(iec_model_ip_gateway(m, gw, sizeof(gw)) == IEC_OK && strcmp(gw, "192.168.1.1") == 0, "scl gateway");
    expect(iec_model_mms_port(m) == 102, "scl mms port");
    expect(iec_model_server_timeout(m) == 30, "scl server timeout");
    expect(iec_model_auth(m) == IEC_AUTH_NONE, "scl auth none");
    expect(iec_goose_qinq(m, 0, &outer) == IEC_OK && outer == 0, "goose qinq default");
    expect(iec_sv_qinq(m, 0, &outer) == IEC_OK && outer == 0, "sv qinq default");
  }
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  expect(n != NULL, "find stVal");
  {
    char ref[160];
    char tiny[8];
    expect(iec_node_obj_ref(NULL, ref, sizeof(ref)) == IEC_ERR_ARG, "obj ref null");
    expect(iec_node_obj_ref(n, NULL, sizeof(ref)) == IEC_ERR_ARG, "obj ref dst");
    expect(iec_node_obj_ref(n, tiny, sizeof(tiny)) == IEC_ERR_ARG, "obj ref tiny");
    expect(iec_node_obj_ref(n, ref, sizeof(ref)) == IEC_OK && strcmp(ref, "DEMOLD0/GGIO1.Ind1.stVal") == 0, "obj ref");
    expect(iec_model_find(m, ref) == n, "obj ref roundtrip");
    expect(iec_node_mms_item(NULL, ref, sizeof(ref)) == IEC_ERR_ARG, "mms item null");
    expect(iec_node_mms_item(n, NULL, sizeof(ref)) == IEC_ERR_ARG, "mms item dst");
    expect(iec_node_mms_item(n, tiny, sizeof(tiny)) == IEC_ERR_ARG, "mms item tiny");
    expect(iec_node_mms_item(n, ref, sizeof(ref)) == IEC_OK && strcmp(ref, "GGIO1$ST$Ind1$stVal") == 0, "mms item");
    {
      IecNode *got = NULL;
      char fcs[8];
      expect(iec_model_lookup_mms(NULL, "DEMOLD0", ref, &got, fcs, sizeof(fcs)) == IEC_ERR_ARG, "lookup null model");
      expect(iec_model_lookup_mms(m, NULL, ref, &got, fcs, sizeof(fcs)) == IEC_ERR_ARG, "lookup null domain");
      expect(iec_model_lookup_mms(m, "DEMOLD0", ref, NULL, fcs, sizeof(fcs)) == IEC_ERR_ARG, "lookup null out");
      expect(iec_model_lookup_mms(m, "DEMOLD0", ref, &got, fcs, sizeof(fcs)) == IEC_OK && got == n &&
                 strcmp(fcs, "ST") == 0,
             "lookup mms");
      expect(iec_model_lookup_mms(m, "DEMOLD0", "NOPE$ST$x", &got, fcs, sizeof(fcs)) == IEC_ERR_NOT_FOUND,
             "lookup missing");
      {
        char fctiny[2];
        expect(iec_model_lookup_mms(m, "DEMOLD0", ref, &got, fctiny, sizeof(fctiny)) == IEC_ERR_ARG, "lookup fc tiny");
      }
    }
  }
  {
    IecNode *ind = iec_model_find(m, "DEMOLD0/GGIO1.Ind1");
    expect(ind && iec_node_child_named(ind, "stVal") == n, "named stVal");
    expect(iec_node_child_named(ind, "q") != NULL, "named q");
  }
  {
    IecNode *arr = iec_model_find(m, "DEMOLD0/GGIO1.AnIn2.cVal");
    IecNode *e0 = iec_model_find(m, "DEMOLD0/GGIO1.AnIn2.cVal.0");
    IecNode *en = iec_model_find(m, "DEMOLD0/GGIO1.AnIn2.mod");
    int32_t ev = 0;
    IecNode *e0b = iec_model_find(m, "DEMOLD0/GGIO1.AnIn2.cVal(0)");
    expect(arr && e0, "array node");
    expect(e0b == e0, "array index path");
    expect(iec_node_kind(arr) == IEC_KIND_ARRAY, "array kind");
    expect(iec_node_child_count(NULL) == 0, "child count null");
    expect(iec_node_child_count(arr) == 4, "array count");
    expect(iec_node_child_at(arr, 0) == e0, "array child 0");
    expect(iec_node_child_at(arr, 3) && strcmp(iec_node_name(iec_node_child_at(arr, 3)), "3") == 0, "array child 3");
    expect(iec_node_child_at(arr, 4) == NULL, "array child oob");
    expect(iec_node_child_at(arr, -1) == NULL, "array child neg");
    expect(iec_node_child_named(NULL, "0") == NULL, "named null parent");
    expect(iec_node_child_named(arr, NULL) == NULL, "named null name");
    expect(iec_node_child_named(arr, "0") == e0, "named array 0");
    {
      char aref[160];
      expect(iec_node_obj_ref(e0, aref, sizeof(aref)) == IEC_OK && strcmp(aref, "DEMOLD0/GGIO1.AnIn2.cVal.0") == 0,
             "array obj ref");
      expect(iec_node_mms_item(e0, aref, sizeof(aref)) == IEC_OK && strcmp(aref, "GGIO1$MX$AnIn2$cVal$0") == 0,
             "array mms item");
      {
        IecNode *got = NULL;
        char fcs[8];
        expect(iec_model_lookup_mms(m, "DEMOLD0", aref, &got, fcs, sizeof(fcs)) == IEC_OK && got == e0 &&
                   strcmp(fcs, "MX") == 0,
               "lookup array mms");
        expect(iec_model_lookup_mms(m, "DEMOLD0", "GGIO1$MX$AnIn2$cVal(0)", &got, fcs, sizeof(fcs)) == IEC_OK &&
                   got == e0,
               "lookup array paren");
      }
    }
    expect(iec_node_child_named(arr, "nope") == NULL, "named missing");
    expect(en && iec_node_kind(en) == IEC_KIND_ENUM, "enum kind");
    expect(iec_node_bit_len(en) == 8, "enum bits");
    expect(iec_node_set_int(en, 3) == IEC_OK && iec_node_get_int(en, &ev) == IEC_OK && ev == 3, "enum as int");
    expect(iec_node_set_int(en, 128) != IEC_OK, "enum overflow");
  }
  iec_model_set_data_hook(m, on_data, NULL);
  g_data_changes = 0;
  expect(iec_node_set_bool(n, 1) == IEC_OK, "set bool");
  expect(g_data_changes == 1, "data hook");
  expect(iec_node_get_bool(n, &v) == IEC_OK && v == 1, "get bool");
  expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$ST$Ind1$stVal",
                             (const uint8_t *)"\x83\x82\x00\x02\x01\x00", 6) != IEC_OK,
         "bool extra byte");
  expect(iec_node_substitute_bool(n, 1, 0, 0) == IEC_OK, "sub");
  expect(iec_node_get_bool(n, &v) == IEC_OK && v == 0, "sub value");
  {
    uint16_t sq = 1;
    expect(iec_node_sub_on(n) == 1, "sub on");
    expect(iec_node_sub_quality(n, &sq) == IEC_OK && sq == 0, "sub quality");
  }
  {
    uint8_t qb[16];
    size_t qn = 0;
    uint32_t qbits = 0;
    int i;
    expect(iec_node_substitute_bool(n, 1, 0, 0) == IEC_OK, "sub again");
    expect(iec_model_data_read(m, "DEMOLD0", "GGIO1$ST$Ind1$q", qb, sizeof(qb), &qn) == IEC_OK && qn >= 7, "sub q read");
    for (i = 0; i < 13; i++) {
      if (qb[5 + i / 8] & (uint8_t)(0x80 >> (i % 8))) qbits |= 1u << i;
    }
    expect((qbits & IEC_Q_SOURCE_SUBSTITUTED) != 0, "sub q source");
  }
  iec_node_substitute_bool(n, 0, 0, 0);
  expect(iec_node_sub_on(n) == 0, "sub off");
  n = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
  expect(n != NULL, "find float");
  expect(iec_node_set_float(n, 50.5f) == IEC_OK, "set float");
  expect(iec_node_get_float(n, &f) == IEC_OK && f > 50.0f && f < 51.0f, "get float");
  expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f",
                             (const uint8_t *)"\x87\x82\x00\x06\x08\x00\x00\x00\x00\x00", 10) != IEC_OK,
         "float extra byte");
  expect(iec_node_substitute_float(n, 1, 1.25f, 0) == IEC_OK, "sub float");
  expect(iec_node_get_float(n, &f) == IEC_OK && f > 1.2f && f < 1.3f, "sub float value");
  iec_node_substitute_float(n, 0, 0, 0);
  n = iec_model_find(m, "DEMOLD0/CSWI1.Pos.stVal");
  expect(n != NULL && iec_node_get_bitstr(n, &bits, &bl) == IEC_OK && bl == 2, "dbpos");
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.q");
  expect(n != NULL && iec_node_get_bitstr(n, &bits, &bl) == IEC_OK && bl == 13, "quality 13 bits");
  expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$ST$Ind1$q",
                             (const uint8_t *)"\x84\x82\x00\x03\x03\x00\x07", 7) != IEC_OK,
         "bitstr unused bits");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$RP$urcb01$IntgPd",
                             (const uint8_t *)"\x86\x82\x00\x05\x01\x00\x00\x00\x00", 9) != IEC_OK,
         "uint32 overflow");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$RP$urcb01$OptFlds",
                             (const uint8_t *)"\x84\x82\x00\x02\x00\xde", 6) != IEC_OK,
         "optflds 8 bits");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$RP$urcb01$OptFlds",
                             (const uint8_t *)"\x84\x82\x00\x03\x06\x80\x00", 7) != IEC_OK,
         "optflds reserved");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$RP$urcb01$TrgOps",
                             (const uint8_t *)"\x84\x82\x00\x02\x00\x16", 6) != IEC_OK,
         "trgops 8 bits");
  expect(iec_lcb_enable(m, 0, 0) == IEC_OK, "lcb stop opt width");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$LG$lcb$OptFlds",
                             (const uint8_t *)"\x84\x82\x00\x02\x04\x10", 6) != IEC_OK,
         "lcb opt 4 bits");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$LG$lcb$TrgOps",
                             (const uint8_t *)"\x84\x82\x00\x02\x00\x16", 6) != IEC_OK,
         "lcb trg 8 bits");
  expect(iec_lcb_enable(m, 0, 1) == IEC_OK, "lcb restore opt width");
  expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop opt width");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$MS$svcb$OptFlds",
                             (const uint8_t *)"\x84\x82\x00\x02\x04\x10", 6) != IEC_OK,
         "sv opt 4 bits");
  expect(iec_model_data_write(m, "DEMOLD0", "LLN0$MS$svcb$OptFlds",
                             (const uint8_t *)"\x84\x82\x00\x02\x00\x80", 6) != IEC_OK,
         "sv opt reserved");
  expect(iec_sv_set_opt(m, 0, 0x01u) == IEC_ERR_ARG, "sv opt reserved local");
  expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv restore opt width");
  {
    uint16_t q = 0;
    expect(iec_node_set_qbit(n, IEC_Q_TEST, 1) == IEC_OK, "set test");
    expect(iec_node_get_quality(n, &q) == IEC_OK && (q & IEC_Q_TEST), "test bit");
    expect(iec_node_set_qbit(n, IEC_Q_TEST, 0) == IEC_OK, "clear test");
    expect(iec_node_get_quality(n, &q) == IEC_OK && (q & IEC_Q_TEST) == 0, "test off");
  }
  expect(iec_report_count(m) == 5, "5 report instances");
  for (i = 0; i < iec_report_count(m); i++) {
    const char *id = iec_report_id(m, i);
    expect(id && id[0], "rpt id");
    if (iec_report_buffered(m, i)) br++;
    else ur++;
    if (strstr(id, "urcb") || strstr(id, "brcb"))
      expect(strstr(id, "01") || strstr(id, "02"), "instance in rpt id");
    expect(strstr(id, iec_report_buffered(m, i) ? "$BR$" : "$RP$") != NULL, "default rpt id mms");
  }
  expect(br == 2 && ur == 3, "two brcb and three urcb");
  a = iec_report_id(m, 0);
  b = iec_report_id(m, 1);
  expect(a && b && strcmp(a, b) != 0, "rpt ids differ");
  {
    static const char two[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"IEDA\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<IED name=\"IEDB\"><AccessPoint name=\"G1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint><AccessPoint name=\"S2\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD2\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
        "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/></DOType>"
        "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal></EnumType>"
        "</DataTypeTemplates></SCL>";
    char names[128], aps[64];
    IecModel *a1 = iec_model_create();
    IecModel *b1 = iec_model_create();
    IecModel *b2 = iec_model_create();
    expect(iec_scl_ied_names(two, strlen(two), names, sizeof(names)) == IEC_OK && strstr(names, "IEDA") &&
               strstr(names, "IEDB"),
           "scl ied names");
    expect(iec_scl_ap_names(two, strlen(two), "IEDB", aps, sizeof(aps)) == IEC_OK && strstr(aps, "G1") && strstr(aps, "S2"),
           "scl ap names");
    expect(iec_scl_ied_names_file(path, names, sizeof(names)) == IEC_OK && strstr(names, "DEMO") != NULL, "scl ied file");
    expect(iec_scl_ap_names_file(path, "DEMO", aps, sizeof(aps)) == IEC_OK && strstr(aps, "S1") != NULL, "scl ap file");
    expect(a1 && iec_model_load_memory(a1, two, strlen(two)) == IEC_OK && strcmp(iec_model_ied_name(a1), "IEDA") == 0,
           "load first ied");
    expect(b1 && iec_model_load_memory_ied(b1, two, strlen(two), "IEDB", NULL) == IEC_OK &&
               strcmp(iec_model_ied_name(b1), "IEDB") == 0 && strcmp(iec_model_ap_name(b1), "G1") == 0,
           "load iedb first ap");
    expect(b2 && iec_model_load_memory_ied(b2, two, strlen(two), "IEDB", "S2") == IEC_OK &&
               strcmp(iec_model_ap_name(b2), "S2") == 0 && iec_model_domain_count(b2) == 1,
           "load iedb s2");
    {
      IecModel *miss = iec_model_create();
      expect(miss && iec_model_load_memory_ied(miss, two, strlen(two), "NOPE", NULL) == IEC_ERR_PARSE, "missing ied");
      iec_model_destroy(miss);
    }
    {
      IecModel *em = iec_model_create();
      static const char enum_scl[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"E\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>on</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
          "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/></DOType>"
          "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal><EnumVal ord=\"5\">off</EnumVal></EnumType>"
          "</DataTypeTemplates></SCL>";
      static const char enum_bad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"E\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>nope</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
          "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/></DOType>"
          "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal></EnumType>"
          "</DataTypeTemplates></SCL>";
      IecNode *ev;
      int32_t iv = 0;
      expect(em && iec_model_load_memory(em, enum_scl, strlen(enum_scl)) == IEC_OK, "scl enum name");
      ev = em ? iec_model_find(em, "XLD0/LLN0.Mod.stVal") : NULL;
      expect(ev && iec_node_get_int(ev, &iv) == IEC_OK && iv == 1, "enum on is 1");
      {
        IecModel *bad = iec_model_create();
        static const char enum_notype[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"E\"/>"
            "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
            "</Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
            "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        expect(bad && iec_model_load_memory(bad, enum_bad, strlen(enum_bad)) == IEC_ERR_PARSE, "scl enum unknown");
        iec_model_destroy(bad);
        bad = iec_model_create();
        expect(bad && iec_model_load_memory(bad, enum_notype, strlen(enum_notype)) == IEC_ERR_PARSE, "scl enum no type");
        iec_model_destroy(bad);
      }
      iec_model_destroy(em);
    }
    {
      IecModel *bad = iec_model_create();
      static const char macbad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"M\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
          "<P type=\"MAC-Address\">not-a-mac</P><P type=\"APPID\">0001</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
          "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/></DOType>"
        "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal></EnumType>"
          "</DataTypeTemplates></SCL>";
      static const char cbmiss[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"C\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<GSE ldInst=\"LD0\" cbName=\"nope\"><Address>"
          "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
          "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/></DOType>"
        "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal></EnumType>"
          "</DataTypeTemplates></SCL>";
      expect(bad != NULL, "scl addr model");
      expect(bad && iec_model_load_memory(bad, macbad, strlen(macbad)) == IEC_ERR_PARSE, "scl bad mac");
      expect(bad && iec_model_load_memory(bad, cbmiss, strlen(cbmiss)) == IEC_ERR_PARSE, "scl gse cb miss");
      {
        static const char addrmiss[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"A\"/>"
            "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
            "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
            "<GSE ldInst=\"LD0\" cbName=\"gcb\"></GSE></ConnectedAP></SubNetwork></Communication>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"ENC_T\"/></LNodeType>"
            "<DOType id=\"ENC_T\" cdc=\"ENC\"><DA name=\"stVal\" fc=\"ST\" bType=\"Enum\" type=\"Mod\"/></DOType>"
        "<EnumType id=\"Mod\"><EnumVal ord=\"1\">on</EnumVal></EnumType>"
            "</DataTypeTemplates></SCL>";
        expect(bad && iec_model_load_memory(bad, addrmiss, strlen(addrmiss)) == IEC_ERR_PARSE, "scl gse no address");
      }
      iec_model_destroy(bad);
    }
    iec_model_destroy(a1);
    iec_model_destroy(b1);
    iec_model_destroy(b2);
  }
  iec_model_destroy(m);
}

/* DA 的 dchg/qchg/dupd 决定报告是否入缓冲。缺省仍按叶子种类触发。 */
static void test_da_trg(void) {
  static const char off_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\">"
      "<FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/>"
      "<FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"q\" fc=\"ST\"/>"
      "</DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\">"
      "<TrgOps dchg=\"true\" qchg=\"true\" dupd=\"true\"/>"
      "<OptFields seqNum=\"true\" reasonCode=\"true\"/>"
      "<RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\">"
      "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" dchg=\"false\"/>"
      "<DA name=\"q\" fc=\"ST\" bType=\"Quality\" qchg=\"true\"/>"
      "</DOType></DataTypeTemplates></SCL>";
  static const char omit_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\">"
      "<TrgOps dchg=\"true\" qchg=\"true\"/>"
      "<OptFields seqNum=\"true\"/>"
      "<RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
      "<DA name=\"q\" fc=\"ST\" bType=\"Quality\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char dupd_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\">"
      "<TrgOps dchg=\"false\" qchg=\"false\" dupd=\"true\"/>"
      "<OptFields seqNum=\"true\"/>"
      "<RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\">"
      "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" dchg=\"false\" dupd=\"true\"/>"
      "</DOType></DataTypeTemplates></SCL>";
  static const char bad_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" dchg=\"maybe\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  IecNode *st;
  IecNode *q;
  expect(m && iec_model_load_memory(m, off_scl, strlen(off_scl)) == IEC_OK, "da trg load");
  st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
  q = m ? iec_model_find(m, "XLD0/LLN0.Mod.q") : NULL;
  expect(st && iec_node_set_bool(st, 1) == IEC_OK, "da dchg off write");
  expect(m && iec_report_buffered_count(m, 0) == 0, "da dchg off no report");
  expect(q && iec_node_set_quality(q, 1) == IEC_OK, "da qchg write");
  expect(m && iec_report_buffered_count(m, 0) >= 1, "da qchg report");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, omit_scl, strlen(omit_scl)) == IEC_OK, "da trg omit load");
  st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
  expect(st && iec_node_set_bool(st, 1) == IEC_OK, "da trg omit write");
  expect(m && iec_report_buffered_count(m, 0) >= 1, "da trg omit report");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, dupd_scl, strlen(dupd_scl)) == IEC_OK, "da dupd load");
  st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
  expect(st && iec_node_set_bool(st, 0) == IEC_OK, "da dupd same write");
  expect(m && iec_report_buffered_count(m, 0) >= 1, "da dupd report");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, bad_scl, strlen(bad_scl)) == IEC_ERR_PARSE, "da trg bad");
  iec_model_destroy(m);
}

/* valKind=RO 拒绝 SetDataValues；DAI 可以改回 Set；非法 valKind 装入失败。 */
static void test_valkind(void) {
  static const char ro_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"V\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"INC_T\"/></LNodeType>"
      "<DOType id=\"INC_T\" cdc=\"INC\">"
      "<DA name=\"stVal\" fc=\"ST\" bType=\"INT32\" valKind=\"RO\"/>"
      "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\" valKind=\"Conf\"/>"
      "</DOType></DataTypeTemplates></SCL>";
  static const char dai_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"V\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DOI name=\"Mod\"><DAI name=\"stVal\" valKind=\"Set\"/></DOI>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"INC_T\"/></LNodeType>"
      "<DOType id=\"INC_T\" cdc=\"INC\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT32\" valKind=\"RO\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char bad_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"V\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"INC_T\"/></LNodeType>"
      "<DOType id=\"INC_T\" cdc=\"INC\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT32\" valKind=\"Maybe\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  const uint8_t iv[] = {0x85, 0x01, 0x02};
  IecModel *m = iec_model_create();
  IecNode *st;
  expect(m && iec_model_load_memory(m, ro_scl, strlen(ro_scl)) == IEC_OK, "valkind load");
  st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
  expect(m && iec_model_data_write(m, "XLD0", "LLN0$ST$Mod$stVal", iv, sizeof(iv)) != IEC_OK, "valkind ro deny");
  expect(st && iec_node_set_int(st, 7) == IEC_OK, "valkind local write");
  expect(m && iec_model_data_write(m, "XLD0", "LLN0$CF$Mod$ctlModel", iv, sizeof(iv)) == IEC_OK, "valkind conf write");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, dai_scl, strlen(dai_scl)) == IEC_OK, "valkind dai load");
  expect(m && iec_model_data_write(m, "XLD0", "LLN0$ST$Mod$stVal", iv, sizeof(iv)) == IEC_OK, "valkind dai set");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, bad_scl, strlen(bad_scl)) == IEC_ERR_PARSE, "valkind bad");
  iec_model_destroy(m);
}

/* SCL 装入 GSE MinTime/MaxTime、ReportControl indexed、GSEControl fixedOffs。 */
static void test_scl_cb_opts(void) {
  static const char ok_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\" indexed=\"false\">"
      "<TrgOps dchg=\"true\"/><OptFields seqNum=\"true\"/><RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\" type=\"GOOSE\" fixedOffs=\"true\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
      "</Address>"
      "<MinTime unit=\"s\" multiplier=\"m\">4</MinTime>"
      "<MaxTime unit=\"s\" multiplier=\"m\">2000</MaxTime>"
      "</GSE></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char bad_time[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
      "</Address>"
      "<MinTime unit=\"s\" multiplier=\"m\">40</MinTime>"
      "<MaxTime unit=\"s\" multiplier=\"m\">10</MaxTime>"
      "</GSE></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char bad_idx[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\" indexed=\"false\">"
      "<TrgOps dchg=\"true\"/><OptFields seqNum=\"true\"/><RptEnabled max=\"2\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  IecGoCbInfo gi;
  char item[64];
  memset(&gi, 0, sizeof(gi));
  expect(m && iec_model_load_memory(m, ok_scl, strlen(ok_scl)) == IEC_OK, "scl cb opts load");
  expect(m && iec_goose_info(m, 0, &gi) == IEC_OK && gi.min_ms == 4 && gi.max_ms == 2000 && gi.fixed_offs == 1,
         "scl goose times");
  expect(m && iec_report_count(m) == 1 && iec_report_item(m, 0, item, sizeof(item)) == IEC_OK &&
             strcmp(item, "LLN0$BR$br") == 0,
         "scl rcb indexed false");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, bad_time, strlen(bad_time)) == IEC_ERR_PARSE, "scl goose min gt max");
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, bad_idx, strlen(bad_idx)) == IEC_ERR_PARSE, "scl rcb indexed max");
  iec_model_destroy(m);
}

/* DA 必须带合法 fc；SettingControl resvTms 在选编辑组时生效。 */
static void test_scl_fc_sg(void) {
  static const char nofc[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"F\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badfc[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"F\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ZZ\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char sg_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"F\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<SettingControl numOfSGs=\"2\" actSG=\"1\" resvTms=\"30\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  expect(m && iec_model_load_memory(m, nofc, strlen(nofc)) == IEC_ERR_PARSE, "scl da no fc");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badfc, strlen(badfc)) == IEC_ERR_PARSE, "scl da bad fc");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, sg_scl, strlen(sg_scl)) == IEC_OK, "scl sg resv load");
  expect(m && iec_sg_select_edit(m, 1) == IEC_OK && iec_sg_resv_tms(m) >= 29, "scl sg resv tms");
  expect(m && iec_sg_select_edit(m, 0) == IEC_OK && iec_sg_resv_tms(m) == 0, "scl sg resv release");
  iec_model_destroy(m);
  m = iec_model_create();
  {
    static const char badresv[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"F\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<SettingControl numOfSGs=\"2\" actSG=\"1\" resvTms=\"4294968\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(m && iec_model_load_memory(m, badresv, strlen(badresv)) == IEC_ERR_PARSE, "scl sg resv range");
  }
  iec_model_destroy(m);
}

/* 控制块必须带 confRev；嵌套 SDO 的 ctlModel 也登记；DAI sAddr 装入。 */
static void test_scl_conf_sdo(void) {
  static const char noconf[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"N\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\">"
      "<TrgOps dchg=\"true\"/><OptFields seqNum=\"true\"/><RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char sdo_scl[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"N\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DOI name=\"Mod\"><SDI name=\"sub\">"
      "<DAI name=\"ctlModel\"><Val>1</Val></DAI>"
      "<DAI name=\"stVal\" sAddr=\"io.1\"/>"
      "</SDI></DOI>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"PARENT_T\"/></LNodeType>"
      "<DOType id=\"PARENT_T\" cdc=\"SPC\"><SDO name=\"sub\" type=\"SPC_T\" fc=\"ST\"/></DOType>"
      "<DOType id=\"SPC_T\" cdc=\"SPC\">"
      "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
      "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
      "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
      "</DOType>"
      "<DAType id=\"OperBool\">"
      "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
      "<BDA name=\"origin\" bType=\"Struct\" type=\"Originator\"/>"
      "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
      "<BDA name=\"T\" bType=\"Timestamp\"/>"
      "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
      "<BDA name=\"Check\" bType=\"Check\"/>"
      "</DAType>"
      "<DAType id=\"Originator\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  IecNode *st;
  IecCtlCmd cmd;
  expect(m && iec_model_load_memory(m, noconf, strlen(noconf)) == IEC_ERR_PARSE, "scl rcb no confrev");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, sdo_scl, strlen(sdo_scl)) == IEC_OK, "scl sdo load");
  st = m ? iec_model_find(m, "XLD0/LLN0.Mod.sub.stVal") : NULL;
  expect(st && strcmp(iec_node_saddr(st), "io.1") == 0, "scl saddr");
  {
    int cm = 0;
    expect(m && iec_control_model(m, "XLD0/LLN0.Mod.sub", &cm) == IEC_OK && cm == IEC_CTL_DIRECT_NORMAL,
           "scl sdo ctlModel");
  }
  memset(&cmd, 0, sizeof(cmd));
  cmd.service = IEC_CTL_OPERATE;
  cmd.bool_valid = 1;
  cmd.bool_value = 1;
  expect(m && iec_control_operate(m, "XLD0/LLN0.Mod.sub", &cmd, NULL) == IEC_OK, "scl sdo operate");
  {
    int bv = 0;
    expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 1, "sdo st after operate");
  }
  iec_model_destroy(m);
}

/* LN 要有 class/inst，数据集不能重名；SmvOpts 按 SCL 装入。 */
static void test_scl_ln_svopt(void) {
  static const char dupln[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"L\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\">"
      "<LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
      "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\"/>"
      "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\"/>"
      "</LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates>"
      "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Ind1\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char noinst[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"L\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
      "<LN lnClass=\"GGIO\" lnType=\"GGIO_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates>"
      "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Ind1\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char svopt[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"L\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
      "<SmvOpts refreshTime=\"false\" sampleSynchronized=\"true\" sampleRate=\"false\" dataSet=\"true\" sampleMode=\"false\"/>"
      "</SampledValueControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  IecSvCbInfo si;
  expect(m && iec_model_load_memory(m, dupln, strlen(dupln)) == IEC_ERR_PARSE, "scl dup ln");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, noinst, strlen(noinst)) == IEC_ERR_PARSE, "scl ln no inst");
  iec_model_destroy(m);
  m = iec_model_create();
  memset(&si, 0, sizeof(si));
  expect(m && iec_model_load_memory(m, svopt, strlen(svopt)) == IEC_OK, "scl smvopts load");
  expect(m && iec_sv_info(m, 0, &si) == IEC_OK && si.optflds == (IEC_SVOPT_SMPSYN | IEC_SVOPT_DATSET),
         "scl smvopts");
  iec_model_destroy(m);
  {
    static const char svempty[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"L\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts/>"
        "</SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char svsec[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"L\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts security=\"true\"/>"
        "</SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char svgmid[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"L\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts synchSourceId=\"true\" timestamp=\"true\"/>"
        "</SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char svfalse[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"L\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts sampleSynchronized=\"false\"/>"
        "</SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    memset(&si, 0, sizeof(si));
    expect(m && iec_model_load_memory(m, svempty, strlen(svempty)) == IEC_OK, "scl smvopts empty");
    expect(m && iec_sv_info(m, 0, &si) == IEC_OK && si.optflds == IEC_SVOPT_SMPSYN, "scl smvopts sync default");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, svsec, strlen(svsec)) == IEC_ERR_PARSE, "scl smvopts security");
    iec_model_destroy(m);
    m = iec_model_create();
    memset(&si, 0, sizeof(si));
    expect(m && iec_model_load_memory(m, svgmid, strlen(svgmid)) == IEC_OK, "scl smvopts gmid");
    expect(m && iec_sv_info(m, 0, &si) == IEC_OK &&
               si.optflds == (IEC_SVOPT_SMPSYN | IEC_SVOPT_REFRTM | IEC_SVOPT_GMID),
           "scl smvopts synchSourceId");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, svfalse, strlen(svfalse)) == IEC_ERR_PARSE, "scl smvopts sync false");
    iec_model_destroy(m);
  }
}

/* 类型 id、控制块名不能重复。 */
static void test_scl_dup_ids(void) {
  static const char dupid[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"D\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates>"
      "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char dupcb[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"D\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/><RptEnabled max=\"1\"/></ReportControl>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/><RptEnabled max=\"1\"/></ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  expect(m && iec_model_load_memory(m, dupid, strlen(dupid)) == IEC_ERR_PARSE, "scl dup dotype");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, dupcb, strlen(dupcb)) == IEC_ERR_PARSE, "scl dup rcb");
  iec_model_destroy(m);
  {
    static const char dupfcda[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"D\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\">"
        "<FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/>"
        "<FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/>"
        "</DataSet></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupfcda, strlen(dupfcda)) == IEC_ERR_PARSE, "scl dup fcda");
    iec_model_destroy(m);
  }
  {
    static const char dupmac[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"D\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
        "<GSEControl name=\"gcb2\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb2\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
        "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
        "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
        "</Address></GSE>"
        "<GSE ldInst=\"LD0\" cbName=\"gcb2\"><Address>"
        "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0002</P>"
        "</Address></GSE>"
        "</ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupmac, strlen(dupmac)) == IEC_ERR_PARSE, "scl dup dest mac");
    iec_model_destroy(m);
  }
}

/* Communication 的 IP、QinQ、非法布尔和同名 LDevice。 */
static void test_scl_comm(void) {
  static const char ok[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"false\" password=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"ur\" datSet=\"ds\" buffered=\"false\" confRev=\"1\">"
      "<TrgOps dchg=\"true\" gi=\"false\"/><OptFields seqNum=\"true\" bufOvfl=\"false\"/><RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<Address><P type=\"IP\">10.0.0.8</P><P type=\"IP-TCP-PORT\">8102</P></Address>"
      "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
      "<P type=\"VLAN-ID\">00A</P><P type=\"VLAN-OUTER\">064</P><P type=\"VLAN-PRIORITY\">4</P>"
      "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badip[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<Address><P type=\"IP\">10.0.0.999</P></Address>"
      "</ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char dupld[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badtrg[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"C\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"ur\" datSet=\"ds\" confRev=\"1\">"
      "<TrgOps dchg=\"yes\"/><OptFields/><RptEnabled max=\"1\"/>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  IecRcbInfo ri;
  char ip[16];
  uint16_t outer = 0;
  memset(&ri, 0, sizeof(ri));
  expect(m && iec_model_load_memory(m, ok, strlen(ok)) == IEC_OK, "scl comm load");
  expect(m && iec_model_ip(m, ip, sizeof(ip)) == IEC_OK && strcmp(ip, "10.0.0.8") == 0, "scl comm ip");
  expect(m && iec_model_mms_port(m) == 8102, "scl comm port");
  expect(m && (iec_model_auth(m) & IEC_AUTH_PASSWORD) != 0, "scl comm auth");
  expect(m && iec_goose_qinq(m, 0, &outer) == IEC_OK && outer == 0x64, "scl comm qinq");
  expect(m && iec_report_info(m, 0, &ri) == IEC_OK && ri.trgops == 0x02u && (ri.optflds & IEC_RPT_SEQ) &&
             (ri.optflds & IEC_RPT_BUFOVFL) == 0,
         "scl comm trg opt");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badip, strlen(badip)) == IEC_ERR_PARSE, "scl comm bad ip");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, dupld, strlen(dupld)) == IEC_ERR_PARSE, "scl dup ld");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badtrg, strlen(badtrg)) == IEC_ERR_PARSE, "scl bad trg");
  iec_model_destroy(m);
}

/* GSE/SV 必填属性、每个 LDevice 恰好一个 LN0、拒绝 R-GOOSE。 */
static void test_scl_cb_required(void) {
  static const char noapp[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"R\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char rgoose[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"R\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\">"
      "<Protocol mustUnderstand=\"true\">R-GOOSE</Protocol>"
      "</GSEControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char noln0[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"R\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN lnClass=\"GGIO\" inst=\"1\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char nosv[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"R\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" confRev=\"1\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  expect(m && iec_model_load_memory(m, noapp, strlen(noapp)) == IEC_ERR_PARSE, "scl gse no appID");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, rgoose, strlen(rgoose)) == IEC_ERR_PARSE, "scl r-goose");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, noln0, strlen(noln0)) == IEC_ERR_PARSE, "scl no ln0");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, nosv, strlen(nosv)) == IEC_ERR_PARSE, "scl sv no nofASDU");
  iec_model_destroy(m);
}

/* Services / PhysConn / ClientLN / IEDName / 必填 logName。 */
static void test_scl_svc(const char *path) {
  static const char ok[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><Services><GOOSE max=\"1\"/><ConfReportControl max=\"1\"/><FileHandling/>"
      "<DynDataSet max=\"4\" maxAttributes=\"8\"/></Services>"
      "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\">"
      "<TrgOps dchg=\"true\"/><OptFields seqNum=\"true\"/>"
      "<RptEnabled max=\"1\"><ClientLN iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/></RptEnabled>"
      "</ReportControl>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\">"
      "<IEDName>SUB1</IEDName><IEDName apRef=\"S1\">SUB2</IEDName>"
      "</GSEControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<Address><P type=\"IP\">10.0.0.1</P></Address>"
      "<PhysConn type=\"Connection\"><P type=\"Type\">FOC</P><P type=\"Plug\">ST</P>"
      "<P type=\"Cable\">FO</P><P type=\"Port\">1</P><P type=\"EVendor\">x</P></PhysConn>"
      "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
      "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char nosvcgse[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><Services><FileHandling/></Services>"
      "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badphys[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<PhysConn type=\"Connection\"><P type=\"Port\">1</P><P type=\"Port\">2</P></PhysConn>"
      "</ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badcli[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\">"
      "<TrgOps dchg=\"true\"/><OptFields seqNum=\"true\"/>"
      "<RptEnabled max=\"1\"><ClientLN iedName=\"CLI\" lnClass=\"IHMI\" lnInst=\"1\"/></RptEnabled>"
      "</ReportControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char dupidn[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><Services><GOOSE max=\"1\"/></Services>"
      "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\">"
      "<IEDName>SUB1</IEDName><IEDName>SUB1</IEDName>"
      "</GSEControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char gseapp[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">4001</P>"
      "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char svapp[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
      "<SmvOpts sampleRate=\"true\"/>"
      "</SampledValueControl>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<SMV ldInst=\"LD0\" cbName=\"svcb\"><Address>"
      "<P type=\"MAC-Address\">01-0C-CD-04-00-01</P><P type=\"APPID\">1001</P>"
      "</Address></SMV></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char nolog[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<LogControl name=\"lcb\" datSet=\"ds\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char duplexg[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"S\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
      "<SettingControl numOfSGs=\"3\" actSG=\"1\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = NULL;
  char type[16], plug[32], cable[64], port[32], buf[256];
  uint32_t svc;
  if (load(path, &m) == IEC_OK) {
    expect(iec_model_services(m) == IEC_SVC_ALL, "demo services all");
    expect(iec_model_physconn(m, type, sizeof(type), plug, sizeof(plug), cable, sizeof(cable), port, sizeof(port)) ==
               IEC_OK &&
               type[0] == 0,
           "demo phys empty");
    expect(iec_report_count(m) > 0 && iec_report_clients(m, 0, buf, sizeof(buf)) == IEC_OK && buf[0] == 0,
           "demo clients empty");
    iec_model_destroy(m);
    m = NULL;
  }
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, ok, strlen(ok)) == IEC_OK, "scl svc ok");
  svc = m ? iec_model_services(m) : 0;
  expect(svc == (IEC_SVC_GOOSE | IEC_SVC_REPORT | IEC_SVC_FILE | IEC_SVC_DYNSET), "scl svc bits");
  expect(m && iec_model_physconn(m, type, sizeof(type), plug, sizeof(plug), cable, sizeof(cable), port, sizeof(port)) ==
                  IEC_OK &&
              strcmp(type, "Connection") == 0 && strcmp(plug, "ST") == 0 && strcmp(cable, "FO") == 0 &&
              strcmp(port, "1") == 0,
         "scl phys");
  expect(m && iec_report_clients(m, 0, buf, sizeof(buf)) == IEC_OK && strcmp(buf, "CLI/LD0/IHMI1") == 0, "scl clientln");
  expect(m && iec_report_client_count(m, 0) == 1 && iec_report_client_at(m, 0, 0, buf, sizeof(buf)) == IEC_OK &&
             strcmp(buf, "CLI/LD0/IHMI1") == 0,
         "scl client at");
  expect(m && iec_goose_ied_names(m, 0, buf, sizeof(buf)) == IEC_OK && strstr(buf, "SUB1") && strstr(buf, "SUB2"),
         "scl iedname");
  expect(m && iec_goose_sub_count(m, 0) == 2 && iec_goose_sub_at(m, 0, 1, buf, sizeof(buf)) == IEC_OK &&
             strcmp(buf, "SUB2") == 0,
         "scl goose sub at");
  expect(m && iec_goose_enable(m, 0, 1) == IEC_OK, "goose svc on");
  expect(m && iec_report_enable(m, 0, 1, 1) == IEC_OK, "report svc on");
  expect(m && iec_sg_select_active(m, 1) == IEC_ERR_STATE, "sg svc off");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, nosvcgse, strlen(nosvcgse)) == IEC_ERR_PARSE, "scl gse without GOOSE");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badphys, strlen(badphys)) == IEC_ERR_PARSE, "scl phys dup port");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badcli, strlen(badcli)) == IEC_ERR_PARSE, "scl clientln no ldInst");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, nolog, strlen(nolog)) == IEC_ERR_PARSE, "scl lcb no logName");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, duplexg, strlen(duplexg)) == IEC_ERR_PARSE, "scl dup setting");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, dupidn, strlen(dupidn)) == IEC_ERR_PARSE, "scl dup IEDName");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, gseapp, strlen(gseapp)) == IEC_ERR_PARSE, "scl goose appid range");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, svapp, strlen(svapp)) == IEC_ERR_PARSE, "scl sv appid range");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_services(m) == IEC_SVC_ALL, "empty model services");
  expect(m && iec_model_conf_ds_max(m) == 0xffffffffu && iec_model_dyn_ds_max(m) == 0xffffffffu, "empty ds caps");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, ok, strlen(ok)) == IEC_OK, "scl svc reload");
  expect(m && iec_model_dyn_ds_max(m) == 4 && iec_model_dyn_ds_attr(m) == 8, "dyn ds caps");
  expect(m && iec_model_conf_ds_max(m) == 0xffffffffu, "conf ds undeclared");
  {
    const char *mems[] = {"LLN0$ST$Mod$stVal"};
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d1", mems, 1) == IEC_OK, "dyn ds 1");
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d2", mems, 1) == IEC_OK, "dyn ds 2");
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d3", mems, 1) == IEC_OK, "dyn ds 3");
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d4", mems, 1) == IEC_OK, "dyn ds 4");
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d5", mems, 1) == IEC_ERR_STATE, "dyn ds over max");
    expect(m && iec_model_dataset_delete(m, "XLD0", "LLN0$d4") == IEC_OK, "dyn ds del");
    expect(m && iec_model_dataset_create(m, "XLD0", "LLN0$d5", mems, 1) == IEC_OK, "dyn ds reuse");
  }
  iec_model_destroy(m);
  {
    static const char nomax[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GOOSE/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dsmax[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfDataSet max=\"1\" maxAttributes=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds1\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<DataSet name=\"ds2\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char rptmax[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br1\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "<ReportControl name=\"br2\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char svied[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SMVsc max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<IEDName>SUBA</IEDName><IEDName>SUBB</IEDName>"
        "<SmvOpts/>"
        "</SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nomax, strlen(nomax)) == IEC_ERR_PARSE, "scl goose no max");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dsmax, strlen(dsmax)) == IEC_ERR_PARSE, "scl conf dataset over max");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, rptmax, strlen(rptmax)) == IEC_ERR_PARSE, "scl report over max");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, svied, strlen(svied)) == IEC_OK, "scl sv iedname");
    expect(m && iec_sv_sub_count(m, 0) == 2 && iec_sv_sub_at(m, 0, 1, buf, sizeof(buf)) == IEC_OK &&
               strcmp(buf, "SUBB") == 0,
           "sv sub at");
    iec_model_destroy(m);
  }
  {
    static const char setok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/><ReportSettings rptID=\"Dyn\" datSet=\"Conf\" "
        "optFields=\"Fix\" bufTime=\"Dyn\" trgOps=\"Conf\" intgPd=\"Fix\" resvTms=\"true\" owner=\"true\"/>"
        "<ConfLogControl max=\"1\"/><LogSettings logEna=\"Conf\" datSet=\"Dyn\" trgOps=\"Fix\" intgPd=\"Conf\"/>"
        "<GOOSE max=\"1\"/><GSESettings appID=\"Dyn\" datSet=\"Conf\" dataLabel=\"Fix\"/>"
        "<SMVsc max=\"1\"/><SMVSettings svID=\"Dyn\" datSet=\"Conf\" optFields=\"Fix\" smpRate=\"Dyn\" nofASDU=\"Conf\">"
        "<SmpRate>80</SmpRate></SMVSettings></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts/></SampledValueControl>"
        "<Log name=\"LLN0\"/>"
        "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char setbad[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/><ReportSettings rptID=\"Bad\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char setdyn[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/><ReportSettings cbName=\"Dyn\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char fixmax[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"2\"/><ReportSettings optFields=\"Fix\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_cb_setting(m, IEC_CBSET_RPT_DS) == -1, "empty cb setting");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, setok, strlen(setok)) == IEC_OK, "scl settings ok");
    expect(m && iec_model_cb_setting(m, IEC_CBSET_RPT_ID) == IEC_CBSET_DYN &&
               iec_model_cb_setting(m, IEC_CBSET_RPT_DS) == IEC_CBSET_CONF &&
               iec_model_cb_setting(m, IEC_CBSET_RPT_OPT) == IEC_CBSET_FIX &&
               iec_model_cb_setting(m, IEC_CBSET_LOG_ENA) == IEC_CBSET_CONF &&
               iec_model_cb_setting(m, IEC_CBSET_GO_ID) == IEC_CBSET_DYN &&
               iec_model_cb_setting(m, IEC_CBSET_SV_ASDU) == IEC_CBSET_CONF,
           "scl settings kinds");
    expect(m && iec_goose_enable(m, 0, 0) == IEC_OK && iec_sv_enable(m, 0, 0) == IEC_OK &&
               iec_lcb_enable(m, 0, 0) == IEC_OK,
           "settings cb off");
    expect(m && iec_report_set_optflds(m, 0, IEC_RPT_SEQ) == IEC_ERR_STATE, "rpt opt fix");
    expect(m && iec_report_set_intgpd(m, 0, 1000) == IEC_ERR_STATE, "rpt intg fix");
    expect(m && iec_report_set_rptid(m, 0, "ridDyn") == IEC_OK, "rpt id dyn");
    expect(m && iec_report_set_datset(m, 0, "ds") == IEC_OK, "rpt ds conf");
    expect(m && iec_lcb_set_trgops(m, 0, 0x02) == IEC_ERR_STATE, "lcb trg fix");
    expect(m && iec_lcb_set_datset(m, 0, "ds") == IEC_OK, "lcb ds dyn");
    expect(m && iec_goose_set_id(m, 0, "gidDyn") == IEC_OK, "goose id dyn");
    expect(m && iec_goose_set_datset(m, 0, "ds") == IEC_OK, "goose ds conf");
    expect(m && iec_sv_set_opt(m, 0, 0) == IEC_ERR_STATE, "sv opt fix");
    expect(m && iec_sv_set_id(m, 0, "sidDyn") == IEC_OK, "sv id dyn");
    expect(m && iec_sv_set_datset(m, 0, "ds") == IEC_OK, "sv ds conf");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, setbad, strlen(setbad)) == IEC_ERR_PARSE, "scl settings bad enum");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, fixmax, strlen(fixmax)) == IEC_ERR_PARSE, "scl settings fix max mismatch");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, setdyn, strlen(setdyn)) == IEC_ERR_PARSE, "scl cbName dyn");
    iec_model_destroy(m);
    {
      static const char logfix[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetCBValues/><ConfLogControl max=\"1\"/><LogSettings logEna=\"Fix\"/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<Log name=\"LLN0\"/>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, logfix, strlen(logfix)) == IEC_OK, "scl logEna fix");
      expect(m && iec_lcb_enabled(m, 0) == 1, "logEna fix on");
      expect(m && iec_lcb_enable(m, 0, 0) == IEC_ERR_STATE, "logEna fix lock");
      expect(m && iec_lcb_enabled(m, 0) == 1, "logEna fix keep");
      iec_model_destroy(m);
    }
  }
  {
    static const char capok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"64\"><ConfDataSet max=\"2\" modify=\"false\"/>"
        "<ConfReportControl max=\"3\"/><ConfLogControl max=\"1\"/><GOOSE max=\"1\"/><SMVsc max=\"1\"/>"
        "<ConfLNs fixPrefix=\"true\" fixLnInst=\"true\"/>"
        "<SMVSettings samplesPerSec=\"true\" pdcTimeStamp=\"true\" synchSrcId=\"true\">"
        "<SmpRate>80</SmpRate><SamplesPerSec>4000</SamplesPerSec></SMVSettings></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts synchSourceId=\"true\"/></SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badsps[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SMVsc max=\"1\"/><SMVSettings>"
        "<SamplesPerSec>4000</SamplesPerSec></SMVSettings></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badgmid[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SMVsc max=\"1\"/><SMVSettings><SmpRate>80</SmpRate></SMVSettings></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
        "<SmvOpts synchSourceId=\"true\"/></SampledValueControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    uint32_t rate = 0;
    int kind = -1;
    m = iec_model_create();
    expect(m && iec_model_name_length(m) == 0 && iec_model_sv_rate_count(m) == 0, "empty svc caps");
    expect(m && iec_model_conf_ds_modify(m) == 0, "empty modify");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, capok, strlen(capok)) == IEC_OK, "scl svc caps");
    expect(m && iec_model_name_length(m) == 64 && iec_model_conf_ds_modify(m) == 0, "nameLength modify");
    {
      const char *one[] = {"LLN0$ST$Mod$stVal"};
      expect(m && iec_sv_enable(m, 0, 0) == IEC_OK, "sv off modify false");
      expect(m && iec_model_dataset_modify(m, "XLD0", "LLN0$ds", one, 1) == IEC_ERR_STATE, "ds modify false");
    }
    expect(m && iec_model_rpt_max(m) == 3 && iec_model_log_max(m) == 1 && iec_model_goose_max(m) == 1 &&
               iec_model_sv_max(m) == 1,
           "cb max");
    expect(m && iec_model_conf_ln_fix_prefix(m) && iec_model_conf_ln_fix_inst(m), "ConfLNs");
    expect(m && iec_model_sv_samples_per_sec(m) && iec_model_sv_pdc_timestamp(m) && iec_model_sv_synch_src_id(m),
           "SMVSettings flags");
    expect(m && iec_model_sv_rate_count(m) == 2 && iec_model_sv_rate_at(m, 0, &rate, &kind) == IEC_OK && rate == 80 &&
               kind == 0,
           "sv rate 0");
    expect(m && iec_model_sv_rate_at(m, 1, &rate, &kind) == IEC_OK && rate == 4000 && kind == 1, "sv rate 1");
    iec_model_destroy(m);
    {
      static const char nods[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetDirectory/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      const char *one[] = {"LLN0$ST$Mod$stVal"};
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, nods, strlen(nods)) == IEC_OK, "scl no ConfDataSet");
      expect(m && iec_model_conf_ds_modify(m) == 0, "no ConfDataSet modify");
      expect(m && iec_model_dataset_modify(m, "XLD0", "LLN0$ds", one, 1) == IEC_ERR_STATE, "ds modify no ConfDataSet");
      {
        char nbuf[256], kbuf[32], tbuf[128];
        uint8_t rbuf[64];
        size_t rn = 0;
        expect(m && iec_model_names(m, "XLD0", IEC_NAME_VAR, nbuf, sizeof(nbuf)) == IEC_OK, "svc dir names");
        expect(m && iec_model_data_read(m, "XLD0", "LLN0$ST$Mod$stVal", rbuf, sizeof(rbuf), &rn) == IEC_ERR_STATE,
               "svc dir no read");
        expect(m && iec_model_data_dir(m, "XLD0", "LLN0$ST$Mod", nbuf, sizeof(nbuf)) == IEC_ERR_STATE, "svc dir no dodir");
        expect(m && iec_model_data_def(m, "XLD0", "LLN0$ST$Mod$stVal", kbuf, sizeof(kbuf)) == IEC_ERR_STATE,
               "svc dir no getdef");
        expect(m && iec_model_data_def_text(m, "XLD0", "LLN0$ST$Mod$stVal", tbuf, sizeof(tbuf)) == IEC_ERR_STATE,
               "svc dir no getdef text");
        expect(m && iec_model_dataset_dir(m, "XLD0", "LLN0$ds", nbuf, sizeof(nbuf)) == IEC_ERR_STATE, "svc dir no dsdir");
        expect(m && iec_model_dataset_read(m, "XLD0", "LLN0$ds", rbuf, sizeof(rbuf), &rn) == IEC_ERR_STATE,
               "svc dir no getds");
        expect(m && iec_model_dataset_count(m, "XLD0") == 1, "svc dir ds count");
        expect(m && iec_model_dataset_member_count(m, "XLD0", "LLN0$ds") == 0, "svc dir no dsdir mem");
      }
      iec_model_destroy(m);
    }
    {
      static const char svcall[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetDirectory/><GetDataObjectDefinition/><DataObjectDirectory/>"
          "<ReadWrite/><GetDataSetValue/><SetDataSetValue/><DataSetDirectory/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      char nbuf[256], kbuf[32];
      uint8_t rbuf[64];
      size_t rn = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, svcall, strlen(svcall)) == IEC_OK, "scl svc data");
      expect(m && iec_model_data_dir(m, "XLD0", "LLN0$ST$Mod", nbuf, sizeof(nbuf)) == IEC_OK && strstr(nbuf, "stVal"),
             "svc dodir");
      expect(m && iec_model_data_def(m, "XLD0", "LLN0$ST$Mod$stVal", kbuf, sizeof(kbuf)) == IEC_OK &&
                 strcmp(kbuf, "bool") == 0,
             "svc getdef");
      expect(m && iec_model_data_read(m, "XLD0", "LLN0$ST$Mod$stVal", rbuf, sizeof(rbuf), &rn) == IEC_OK && rn > 0,
             "svc read");
      expect(m && iec_model_dataset_dir(m, "XLD0", "LLN0$ds", nbuf, sizeof(nbuf)) == IEC_OK && nbuf[0], "svc dsdir");
      expect(m && iec_model_dataset_read(m, "XLD0", "LLN0$ds", rbuf, sizeof(rbuf), &rn) == IEC_OK && rn > 0, "svc getds");
      expect(m && iec_model_dataset_count(m, "XLD0") == 1 && iec_model_dataset_member_count(m, "XLD0", "LLN0$ds") == 1,
             "svc ds list");
      iec_model_destroy(m);
    }
    {
      static const char nofile[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetDirectory/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char fileok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><FileHandling/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char logok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><ConfLogControl max=\"1\"/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<Log name=\"LLN0\"/>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      char lbuf[64];
      uint32_t nent = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, nofile, strlen(nofile)) == IEC_OK, "scl no file log");
      expect(m && iec_file_add(m, "a.cfg", "x", 1) == IEC_ERR_STATE, "svc no file");
      expect(m && iec_log_status(m, "LLN0", &nent) == IEC_ERR_STATE, "svc no log");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, fileok, strlen(fileok)) == IEC_OK, "scl filehandling");
      expect(m && iec_file_add(m, "a.cfg", "x", 1) == IEC_OK, "svc file add");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, logok, strlen(logok)) == IEC_OK, "scl conflog");
      expect(m && iec_log_write(m, "LLN0", "trip") == IEC_OK, "svc log write");
      expect(m && iec_log_status(m, "LLN0", &nent) == IEC_OK && nent == 1, "svc log status");
      expect(m && iec_log_read(m, "LLN0", lbuf, sizeof(lbuf)) == IEC_OK && strstr(lbuf, "trip"), "svc log read");
      expect(m && iec_log_names(m, lbuf, sizeof(lbuf)) == IEC_ERR_STATE, "svc log names no dir");
      expect(m && iec_lcb_enable(m, 0, 0) == IEC_OK && iec_lcb_set_buftm(m, 0, 10) == IEC_OK, "svc lcb set");
      iec_model_destroy(m);
    }
    {
      static const char norw[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetDirectory/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"ctlModel\"><Val>1</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "</DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Originator\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "<DAType id=\"Originator\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      static const char rwok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetDirectory/><ReadWrite/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"ctlModel\"><Val>1</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "</DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Originator\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "<DAType id=\"Originator\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, norw, strlen(norw)) == IEC_OK, "scl no readwrite");
      expect(m && iec_control_operate(m, "XLD0/LLN0.Mod", &cmd, NULL) == IEC_ERR_STATE, "svc no operate");
      {
        int sel = 1, cm = 0, pending = 1;
        uint8_t otm[8];
        expect(m && iec_control_selected(m, "XLD0/LLN0.Mod", &sel, NULL) == IEC_ERR_STATE, "svc no ctl selected");
        expect(m && iec_control_remain_ms(m, "XLD0/LLN0.Mod") == IEC_ERR_STATE, "svc no ctl remain");
        expect(m && iec_control_timed(m, "XLD0/LLN0.Mod", &pending) == IEC_ERR_STATE, "svc no ctl timed");
        expect(m && iec_control_oper_tm(m, "XLD0/LLN0.Mod", otm) == IEC_ERR_STATE, "svc no ctl opertm");
        expect(m && iec_control_timed_remain_s(m, "XLD0/LLN0.Mod") == IEC_ERR_STATE, "svc no ctl timed remain");
        expect(m && iec_control_model(m, "XLD0/LLN0.Mod", &cm) == IEC_ERR_STATE, "svc no ctl model");
      }
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, rwok, strlen(rwok)) == IEC_OK, "scl readwrite");
      expect(m && iec_control_operate(m, "XLD0/LLN0.Mod", &cmd, NULL) == IEC_OK, "svc operate");
      {
        int sel = 1, cm = 0;
        expect(m && iec_control_selected(m, "XLD0/LLN0.Mod", &sel, NULL) == IEC_OK && sel == 0, "svc ctl selected");
        expect(m && iec_control_model(m, "XLD0/LLN0.Mod", &cm) == IEC_OK && cm == IEC_CTL_DIRECT_NORMAL, "svc ctl model");
      }
      iec_model_destroy(m);
    }
    {
      static const char nocb[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/><GOOSE max=\"1\"/><SMVsc max=\"1\"/>"
          "<ConfLogControl max=\"1\"/><SettingGroups/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
          "<SmvOpts/></SampledValueControl>"
          "<Log name=\"LLN0\"/>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
          "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char cbok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GetCBValues/><ConfReportControl max=\"1\"/><GOOSE max=\"1\"/><SMVsc max=\"1\"/>"
          "<ConfLogControl max=\"1\"/><SettingGroups/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
          "<SmvOpts/></SampledValueControl>"
          "<Log name=\"LLN0\"/>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
          "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char gsedir[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><GSEDir/><GOOSE max=\"1\"/><SMVsc max=\"1\"/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
          "<SmvOpts/></SampledValueControl>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char confsg[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><SettingGroups><ConfSG/></SettingGroups><ReadWrite/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
          "<DOI name=\"SetI\"><DAI name=\"setVal\"><Val sGroup=\"1\">7</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"SetI\" type=\"ING_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "<DOType id=\"ING_T\" cdc=\"ING\"><DA name=\"setVal\" fc=\"SG\" bType=\"INT32\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char sgedit[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><SettingGroups><SGEdit/></SettingGroups><ReadWrite/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
          "<DOI name=\"SetI\"><DAI name=\"setVal\"><Val sGroup=\"1\">7</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"SetI\" type=\"ING_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "<DOType id=\"ING_T\" cdc=\"ING\"><DA name=\"setVal\" fc=\"SG\" bType=\"INT32\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecRcbInfo ri;
      IecGoCbInfo gi;
      IecSvCbInfo si;
      IecLcbInfo lb;
      IecSgCbInfo sg;
      memset(&ri, 0, sizeof(ri));
      memset(&gi, 0, sizeof(gi));
      memset(&si, 0, sizeof(si));
      memset(&lb, 0, sizeof(lb));
      memset(&sg, 0, sizeof(sg));
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, nocb, strlen(nocb)) == IEC_OK, "scl no getcb");
      expect(m && iec_report_info(m, 0, &ri) == IEC_ERR_STATE, "svc no rcb info");
      expect(m && iec_goose_info(m, 0, &gi) == IEC_ERR_STATE, "svc no gocb info");
      expect(m && iec_sv_info(m, 0, &si) == IEC_ERR_STATE, "svc no svcb info");
      expect(m && iec_lcb_info(m, 0, &lb) == IEC_ERR_STATE, "svc no lcb info");
      expect(m && iec_sgcb_info(m, &sg) == IEC_ERR_STATE, "svc no sgcb info");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, cbok, strlen(cbok)) == IEC_OK, "scl getcb");
      expect(m && iec_report_info(m, 0, &ri) == IEC_OK, "svc rcb info");
      expect(m && iec_goose_info(m, 0, &gi) == IEC_OK, "svc gocb info");
      expect(m && iec_sv_info(m, 0, &si) == IEC_OK, "svc svcb info");
      expect(m && iec_lcb_info(m, 0, &lb) == IEC_OK, "svc lcb info");
      expect(m && iec_sgcb_info(m, &sg) == IEC_OK && sg.num == 2, "svc sgcb info");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, gsedir, strlen(gsedir)) == IEC_OK, "scl gsedir");
      expect(m && iec_goose_info(m, 0, &gi) == IEC_OK, "svc gsedir goose");
      expect(m && iec_sv_info(m, 0, &si) == IEC_OK, "svc gsedir sv");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, confsg, strlen(confsg)) == IEC_OK, "scl confsg only");
      expect(m && iec_sg_select_edit(m, 1) == IEC_ERR_STATE, "svc no sgedit");
      expect(m && iec_sg_set_int(m, "XLD0/LLN0.SetI.setVal", 8) == IEC_ERR_STATE, "svc no se set");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, sgedit, strlen(sgedit)) == IEC_OK, "scl sgedit");
      expect(m && iec_sg_select_edit(m, 1) == IEC_OK && iec_sg_set_int(m, "XLD0/LLN0.SetI.setVal", 8) == IEC_OK,
             "svc sgedit set");
      iec_model_destroy(m);
      {
        static const char sgnowr[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"S\"/>"
            "<IED name=\"X\"><Services><SettingGroups/></Services>"
            "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
            "<DOI name=\"SetI\"><DAI name=\"setVal\"><Val sGroup=\"1\">7</Val></DAI></DOI>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"SetI\" type=\"ING_T\"/></LNodeType>"
            "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
            "<DOType id=\"ING_T\" cdc=\"ING\"><DA name=\"setVal\" fc=\"SG\" bType=\"INT32\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        int iv = 0;
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, sgnowr, strlen(sgnowr)) == IEC_OK, "scl sg no readwrite");
        expect(m && iec_sg_get_int(m, "XLD0/LLN0.SetI.setVal", &iv) == IEC_ERR_STATE, "svc no sg get");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, confsg, strlen(confsg)) == IEC_OK, "scl sg readwrite");
        expect(m && iec_sg_get_int(m, "XLD0/LLN0.SetI.setVal", &iv) == IEC_OK && iv == 7, "svc sg get");
        iec_model_destroy(m);
      }
      {
        static const char dsonly[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"S\"/>"
            "<IED name=\"X\"><Services><GetDirectory/></Services>"
            "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
            "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        static const char dsdir[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"S\"/>"
            "<IED name=\"X\"><Services><DataSetDirectory/></Services>"
            "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
            "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        static const char dsboth[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"S\"/>"
            "<IED name=\"X\"><Services><GetDirectory/><DataSetDirectory/></Services>"
            "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
            "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        char item[64], mem[64];
        int32_t rv = 0;
        memset(item, 0, sizeof(item));
        memset(mem, 0, sizeof(mem));
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, nocb, strlen(nocb)) == IEC_OK, "scl no getcb read");
        expect(m && iec_report_enabled(m, 0) == 0 && iec_report_conf_rev(m, 0) == 0 && iec_report_buf_cap(m, 0) == 0,
               "svc no rcb read");
        expect(m && iec_report_reserved(m, 0, &rv) == IEC_ERR_STATE, "svc no rcb resv");
        expect(m && iec_goose_enabled(m, 0) == 0 && iec_goose_conf_rev(m, 0) == 0, "svc no gocb read");
        expect(m && iec_sv_enabled(m, 0) == 0 && iec_sv_smp_rate(m, 0) == 0, "svc no svcb read");
        expect(m && iec_lcb_enabled(m, 0) == 0, "svc no lcb read");
        expect(m && iec_sg_count(m) == 0 && iec_sg_active(m) == 0, "svc no sgcb read");
        expect(m && iec_model_ds_ref(m, "XLD0", "LLN0$BR$br", 0, mem, sizeof(mem)) == IEC_ERR_STATE, "svc no rcb ds ref");
        expect(m && iec_goose_ref(m, "XLD0", "LLN0$GO$gcb", 0, mem, sizeof(mem)) == IEC_ERR_STATE, "svc no goose ref");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, cbok, strlen(cbok)) == IEC_OK, "scl getcb read");
        expect(m && iec_report_conf_rev(m, 0) == 1 && iec_report_buf_cap(m, 0) == 256, "svc rcb read");
        expect(m && iec_report_reserved(m, 0, &rv) == IEC_OK, "svc rcb resv");
        expect(m && iec_goose_conf_rev(m, 0) == 1 && iec_sv_smp_rate(m, 0) == 80, "svc gse sv read");
        expect(m && iec_lcb_enabled(m, 0) == 1 && iec_sg_count(m) == 2, "svc lcb sg read");
        expect(m && iec_model_ds_ref(m, "XLD0", "LLN0$BR$br", 0, mem, sizeof(mem)) == IEC_OK && strstr(mem, "stVal"),
               "svc rcb ds ref");
        expect(m && iec_goose_ref(m, "XLD0", "LLN0$GO$gcb", 0, mem, sizeof(mem)) == IEC_OK && strstr(mem, "stVal"),
               "svc goose ref");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, gsedir, strlen(gsedir)) == IEC_OK, "scl gsedir read");
        expect(m && iec_goose_conf_rev(m, 0) == 1 && iec_sv_smp_rate(m, 0) == 80, "svc gsedir cb read");
        expect(m && iec_goose_ref(m, "XLD0", "LLN0$GO$gcb", 0, mem, sizeof(mem)) == IEC_OK, "svc gsedir goose ref");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, dsonly, strlen(dsonly)) == IEC_OK, "scl ds getdir");
        expect(m && iec_model_dataset_count(m, "XLD0") == 1, "svc ds count");
        expect(m && iec_model_dataset_item(m, "XLD0", 0, item, sizeof(item)) == IEC_OK && strcmp(item, "LLN0$ds") == 0,
               "svc ds item");
        expect(m && iec_model_dataset_member_count(m, "XLD0", "LLN0$ds") == 0, "svc no dsdir mem");
        expect(m && iec_model_dataset_member_at(m, "XLD0", "LLN0$ds", 0) == NULL, "svc no dsdir at");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, dsdir, strlen(dsdir)) == IEC_OK, "scl dsdir only");
        expect(m && iec_model_dataset_count(m, "XLD0") == 0, "svc no getdir count");
        expect(m && iec_model_dataset_item(m, "XLD0", 0, item, sizeof(item)) == IEC_ERR_STATE, "svc no getdir item");
        expect(m && iec_model_dataset_member_count(m, "XLD0", "LLN0$ds") == 1, "svc dsdir mem");
        expect(m && iec_model_dataset_member_at(m, "XLD0", "LLN0$ds", 0) != NULL, "svc dsdir at");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, dsboth, strlen(dsboth)) == IEC_OK, "scl ds both");
        expect(m && iec_model_dataset_count(m, "XLD0") == 1 &&
                   iec_model_dataset_member_count(m, "XLD0", "LLN0$ds") == 1,
               "svc ds list");
        iec_model_destroy(m);
      }
      {
        static const char dironly[] =
            "<?xml version=\"1.0\"?>"
            "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
            "<Header id=\"S\"/>"
            "<IED name=\"X\"><Services><GetDirectory/><ConfReportControl max=\"1\"/><GOOSE max=\"1\"/><SMVsc max=\"1\"/>"
            "<ConfLogControl max=\"1\"/></Services>"
            "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
            "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
            "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
            "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
            "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
            "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\">"
            "<SmvOpts/></SampledValueControl>"
            "<Log name=\"LLN0\"/>"
            "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
            "</LN0></LDevice></Server></AccessPoint></IED>"
            "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
            "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
            "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
            "</DataTypeTemplates></SCL>";
        char item[64];
        memset(item, 0, sizeof(item));
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, nocb, strlen(nocb)) == IEC_OK, "scl no getdir list");
        expect(m && iec_model_domain_count(m) == 0 && iec_model_ln_count(m, "XLD0") == 0, "svc no dir ld");
        expect(m && iec_model_domain_name(m, 0) == NULL && iec_model_ln_at(m, "XLD0", 0) == NULL, "svc no dir name");
        expect(m && iec_report_count(m) == 0 && iec_goose_count(m) == 0 && iec_sv_count(m) == 0 && iec_lcb_count(m) == 0,
               "svc no dir cb count");
        expect(m && iec_report_item(m, 0, item, sizeof(item)) == IEC_ERR_STATE, "svc no dir rcb item");
        expect(m && iec_goose_item(m, 0, item, sizeof(item)) == IEC_ERR_STATE, "svc no dir gocb item");
        expect(m && iec_sv_item(m, 0, item, sizeof(item)) == IEC_ERR_STATE, "svc no dir sv item");
        expect(m && iec_lcb_item(m, 0, item, sizeof(item)) == IEC_ERR_STATE, "svc no dir lcb item");
        expect(m && iec_report_id(m, 0) == NULL && iec_report_datset(m, 0) == NULL, "svc no getcb rcb id");
        expect(m && iec_goose_id(m, 0) == NULL && iec_goose_datset(m, 0) == NULL, "svc no getcb gocb id");
        expect(m && iec_sv_id(m, 0) == NULL && iec_sv_datset(m, 0) == NULL, "svc no getcb sv id");
        expect(m && iec_lcb_id(m, 0) == NULL && iec_lcb_datset(m, 0) == NULL, "svc no getcb lcb id");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, dironly, strlen(dironly)) == IEC_OK, "scl getdir list");
        expect(m && iec_model_domain_count(m) == 1 && iec_model_ln_count(m, "XLD0") == 1, "svc dir ld");
        expect(m && iec_model_domain_name(m, 0) && strcmp(iec_model_domain_name(m, 0), "XLD0") == 0, "svc dir domain");
        expect(m && iec_report_count(m) == 1 && iec_goose_count(m) == 1 && iec_sv_count(m) == 1 && iec_lcb_count(m) == 1,
               "svc dir cb count");
        expect(m && iec_report_item(m, 0, item, sizeof(item)) == IEC_OK && strcmp(item, "LLN0$BR$br") == 0,
               "svc dir rcb item");
        expect(m && iec_goose_item(m, 0, item, sizeof(item)) == IEC_OK && strcmp(item, "LLN0$GO$gcb") == 0,
               "svc dir gocb item");
        expect(m && iec_report_id(m, 0) == NULL && iec_goose_id(m, 0) == NULL, "svc dir no getcb id");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, cbok, strlen(cbok)) == IEC_OK, "scl getcb id");
        expect(m && iec_report_id(m, 0) && iec_report_datset(m, 0) && strcmp(iec_report_datset(m, 0), "ds") == 0,
               "svc getcb rcb id");
        expect(m && iec_goose_id(m, 0) && iec_goose_datset(m, 0) && strcmp(iec_goose_datset(m, 0), "ds") == 0,
               "svc getcb gocb id");
        expect(m && iec_sv_id(m, 0) && iec_sv_datset(m, 0) && strcmp(iec_sv_datset(m, 0), "ds") == 0, "svc getcb sv id");
        expect(m && iec_lcb_id(m, 0) && strcmp(iec_lcb_id(m, 0), "LLN0") == 0 && iec_lcb_datset(m, 0) &&
                   strcmp(iec_lcb_datset(m, 0), "ds") == 0,
               "svc getcb lcb id");
        iec_model_destroy(m);
        m = iec_model_create();
        expect(m && iec_model_load_memory(m, gsedir, strlen(gsedir)) == IEC_OK, "scl gsedir id");
        expect(m && iec_goose_id(m, 0) && iec_sv_id(m, 0), "svc gsedir cb id");
        iec_model_destroy(m);
        {
          static const char ctlnodir[] =
              "<?xml version=\"1.0\"?>"
              "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
              "<Header id=\"S\"/>"
              "<IED name=\"X\"><Services><ReadWrite/></Services>"
              "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
              "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
              "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
              "<DO name=\"Mod\" type=\"SPC_T\"/></LNodeType>"
              "<DOType id=\"SPC_T\" cdc=\"SPC\">"
              "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
              "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
              "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
              "</DOType>"
              "<DAType id=\"OperBool\">"
              "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
              "<BDA name=\"origin\" bType=\"Struct\" type=\"Originator\"/>"
              "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
              "<BDA name=\"T\" bType=\"Timestamp\"/>"
              "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
              "<BDA name=\"Check\" bType=\"Check\"/>"
              "</DAType>"
              "<DAType id=\"Originator\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
              "</DataTypeTemplates></SCL>";
          static const char ctldir[] =
              "<?xml version=\"1.0\"?>"
              "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
              "<Header id=\"S\"/>"
              "<IED name=\"X\"><Services><GetDirectory/><ReadWrite/></Services>"
              "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
              "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
              "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
              "<DO name=\"Mod\" type=\"SPC_T\"/></LNodeType>"
              "<DOType id=\"SPC_T\" cdc=\"SPC\">"
              "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
              "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
              "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
              "</DOType>"
              "<DAType id=\"OperBool\">"
              "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
              "<BDA name=\"origin\" bType=\"Struct\" type=\"Originator\"/>"
              "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
              "<BDA name=\"T\" bType=\"Timestamp\"/>"
              "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
              "<BDA name=\"Check\" bType=\"Check\"/>"
              "</DAType>"
              "<DAType id=\"Originator\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
              "</DataTypeTemplates></SCL>";
          char cref[64];
          memset(cref, 0, sizeof(cref));
          m = iec_model_create();
          expect(m && iec_model_load_memory(m, ctlnodir, strlen(ctlnodir)) == IEC_OK, "scl ctl no dir");
          expect(m && iec_control_count(m) == 0, "svc no dir ctl count");
          expect(m && iec_control_ref(m, 0, cref, sizeof(cref)) == IEC_ERR_STATE, "svc no dir ctl ref");
          iec_model_destroy(m);
          m = iec_model_create();
          expect(m && iec_model_load_memory(m, ctldir, strlen(ctldir)) == IEC_OK, "scl ctl dir");
          expect(m && iec_control_count(m) >= 1, "svc dir ctl count");
          expect(m && iec_control_ref(m, 0, cref, sizeof(cref)) == IEC_OK && strstr(cref, "LLN0.Mod"),
                 "svc dir ctl ref");
          iec_model_destroy(m);
        }
      }
    }
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badsps, strlen(badsps)) == IEC_ERR_PARSE, "scl SamplesPerSec undeclared");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badgmid, strlen(badgmid)) == IEC_ERR_PARSE, "scl gmIdentity undeclared");
    iec_model_destroy(m);
  }
  {
    static const char bufok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GetCBValues/><ConfReportControl max=\"2\" bufConf=\"true\" maxBuf=\"1\"/>"
        "<SMVsc max=\"1\" deliveryConf=\"true\"/>"
        "<SettingGroups><ConfSG resvTms=\"true\"/></SettingGroups></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "<ReportControl name=\"ur\" datSet=\"ds\" buffered=\"false\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badbuf[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\" maxBuf=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char maxbufgt[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"2\" maxBuf=\"8\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char rptinst[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/><RptEnabled max=\"2\"/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bufok, strlen(bufok)) == IEC_OK, "scl maxBuf");
    expect(m && iec_model_rpt_max_buf(m) == 1 && iec_model_rpt_buf_conf(m) && iec_model_sv_delivery_conf(m) &&
               iec_model_sg_conf_resv(m),
           "bufConf deliveryConf ConfSG");
    expect(m && iec_report_buf_cap(m, 0) == 256 && iec_report_buf_cap(m, 1) == 1, "brcb urcb buf cap");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badbuf, strlen(badbuf)) == IEC_ERR_PARSE, "scl maxBuf 0 with brcb");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, maxbufgt, strlen(maxbufgt)) == IEC_ERR_PARSE, "scl maxBuf over max");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, rptinst, strlen(rptinst)) == IEC_ERR_PARSE, "scl rpt instances over max");
    iec_model_destroy(m);
  }
  {
    static const char v6ok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><CommProt ipv6=\"true\"/>"
        "<ClientServices goose=\"true\" bufReport=\"true\" unbufReport=\"true\" readLog=\"true\" sv=\"true\" "
        "supportsLdName=\"true\" maxReports=\"4\" maxGOOSE=\"2\" maxSMV=\"1\" maxAttributes=\"16\"/>"
        "<SupSubscription maxGo=\"3\" maxSv=\"2\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\"><Address>"
        "<P type=\"IPv6\">2001:0db8:0000:0000:0000:0000:0000:0001</P>"
        "</Address></ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char v6bad[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GetDirectory/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\"><Address>"
        "<P type=\"IPv6\">2001:0db8:0000:0000:0000:0000:0000:0001</P>"
        "</Address></ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char ftponly[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><FileHandling mms=\"false\" ftp=\"true\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char cligsse[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices gsse=\"true\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, v6ok, strlen(v6ok)) == IEC_OK, "scl comm ipv6");
    expect(m && iec_model_comm_ipv6(m) &&
               iec_model_client_services(m) == (IEC_CLI_GOOSE | IEC_CLI_BUF_RPT | IEC_CLI_UNBUF_RPT | IEC_CLI_READ_LOG |
                                                IEC_CLI_SV | IEC_CLI_LDNAME) &&
               iec_model_client_max_reports(m) == 4 && iec_model_client_max_goose(m) == 2 &&
               iec_model_client_max_smv(m) == 1 && iec_model_client_max_attr(m) == 16 &&
               iec_model_sub_goose_max(m) == 3 && iec_model_sub_sv_max(m) == 2,
           "client services");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, v6bad, strlen(v6bad)) == IEC_ERR_PARSE, "scl ipv6 no CommProt");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, ftponly, strlen(ftponly)) == IEC_ERR_PARSE, "scl ftp only");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, cligsse, strlen(cligsse)) == IEC_ERR_PARSE, "scl client gsse");
    iec_model_destroy(m);
  }
  {
    static const char nogoose[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"false\" sv=\"true\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char maxgo0[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"true\" maxGOOSE=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\" "
        "serviceType=\"GOOSE\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char maxattr0[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"true\" maxAttributes=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nosvref[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"true\" sv=\"false\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\" "
        "serviceType=\"SMV\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char applyoff[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"false\" sv=\"false\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char applyok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices goose=\"true\" sv=\"true\" maxGOOSE=\"1\" maxSMV=\"1\" maxAttributes=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    uint8_t dummy[8];
    memset(dummy, 0, sizeof(dummy));
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nogoose, strlen(nogoose)) == IEC_ERR_PARSE, "scl client no goose extref");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, maxgo0, strlen(maxgo0)) == IEC_ERR_PARSE, "scl client maxGOOSE 0");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, maxattr0, strlen(maxattr0)) == IEC_ERR_PARSE, "scl client maxAttributes 0");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nosvref, strlen(nosvref)) == IEC_ERR_PARSE, "scl client no sv extref");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, applyok, strlen(applyok)) == IEC_OK, "scl client goose cap ok");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, applyoff, strlen(applyoff)) == IEC_OK, "scl client apply off load");
    expect(m && iec_goose_apply(m, dummy, sizeof(dummy)) == IEC_ERR_STATE, "goose apply client off");
    expect(m && iec_sv_apply(m, dummy, sizeof(dummy)) == IEC_ERR_STATE, "sv apply client off");
    iec_model_destroy(m);
  }
  {
    static const char extraok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"64\">"
        "<ConfSigRef max=\"4\"/>"
        "<RedProt hsr=\"true\" prp=\"true\"/>"
        "<TimeSyncProt iec61850_9_3=\"true\" c37_238=\"true\"/>"
        "<GSESettings kdaParticipant=\"true\"/>"
        "<SMVSettings kdaParticipant=\"true\"><SmpRate>80</SmpRate></SMVSettings>"
        "</Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nl40[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"40\"/>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nl32[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"32\"/>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char tsonly[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><TimeSyncProt sntp=\"false\" other=\"true\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char sig0[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfSigRef max=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_sigref_max(m) == 0xffffffffu && iec_model_red_prot(m) == 0 &&
               iec_model_time_sync(m) == 0 && iec_model_goose_kda(m) == 0 && iec_model_sv_kda(m) == 0,
           "empty sigref");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, extraok, strlen(extraok)) == IEC_OK, "scl confsig red time");
    expect(m && iec_model_sigref_max(m) == 4 &&
               iec_model_red_prot(m) == (IEC_RED_HSR | IEC_RED_PRP) &&
               iec_model_time_sync(m) == (IEC_TSYNC_SNTP | IEC_TSYNC_PTP | IEC_TSYNC_C37) &&
               iec_model_goose_kda(m) && iec_model_sv_kda(m),
           "sigref red time kda");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nl40, strlen(nl40)) == IEC_ERR_PARSE, "scl nameLength 40");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nl32, strlen(nl32)) == IEC_OK && iec_model_name_length(m) == 32,
           "scl nameLength 32");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, tsonly, strlen(tsonly)) == IEC_OK &&
               iec_model_time_sync(m) == IEC_TSYNC_OTHER,
           "scl TimeSyncProt other");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, sig0, strlen(sig0)) == IEC_ERR_PARSE, "scl ConfSigRef max 0");
    iec_model_destroy(m);
  }
  {
    static const char nameok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ValueHandling setToRO=\"true\"/><DynAssociation max=\"2\"/>"
        "<ConfSigRef max=\"2\"/><SupSubscription maxGo=\"2\" maxSv=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
        "<DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/><DA name=\"T\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_do[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_ied[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"None\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_da[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"StVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_sdo[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"PARENT_T\"/></LNodeType>"
        "<DOType id=\"PARENT_T\" cdc=\"SPC\"><SDO name=\"Sub\" type=\"SPC_T\" fc=\"ST\"/></DOType>"
        "<DOType id=\"SPC_T\" cdc=\"SPC\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_ds[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"1ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_sig[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfSigRef max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_set_to_ro(m) == 0 && iec_model_assoc_max(m) == 0xffffffffu, "empty setToRO assoc");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nameok, strlen(nameok)) == IEC_OK, "scl charset ok");
    expect(m && iec_model_set_to_ro(m) && iec_model_assoc_max(m) == 2 && iec_model_sigref_max(m) == 2,
           "setToRO assoc sigref");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_do, strlen(bad_do)) == IEC_ERR_PARSE, "scl DO charset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_ied, strlen(bad_ied)) == IEC_ERR_PARSE, "scl IED None");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_da, strlen(bad_da)) == IEC_ERR_PARSE, "scl DA charset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_sdo, strlen(bad_sdo)) == IEC_ERR_PARSE, "scl SDO charset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_ds, strlen(bad_ds)) == IEC_ERR_PARSE, "scl DS charset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_sig, strlen(bad_sig)) == IEC_ERR_PARSE, "scl ConfSigRef over");
    iec_model_destroy(m);
  }
  {
    static const char phyok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"OSG\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
        "<DA name=\"addr\" fc=\"SP\" bType=\"PhyComAddr\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_fc[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"BR\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_cdc[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS1\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_sub[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SupSubscription maxGo=\"1\" maxSv=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\" serviceType=\"GOOSE\"/>"
        "<ExtRef iedName=\"X\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" intAddr=\"XLD0/LLN0.Mod.stVal\" serviceType=\"GOOSE\"/>"
        "</Inputs></LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    IecNode *phy;
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, phyok, strlen(phyok)) == IEC_OK, "scl PhyComAddr OSG");
    phy = m ? iec_model_find(m, "XLD0/LLN0.Mod.addr.Addr") : NULL;
    expect(phy && iec_node_kind(phy) == IEC_KIND_OCTET, "PhyComAddr Addr");
    {
      const uint8_t shorta[] = {0x89, 0x05, 0x01, 0x0C, 0xCD, 0x01, 0x00};
      const uint8_t ok6[] = {0x89, 0x06, 0x01, 0x0C, 0xCD, 0x01, 0x00, 0x01};
      expect(iec_model_data_write(m, "XLD0", "LLN0$SP$Mod$addr$Addr", shorta, sizeof(shorta)) != IEC_OK,
             "octet6 short write");
      expect(iec_model_data_write(m, "XLD0", "LLN0$SP$Mod$addr$Addr", ok6, sizeof(ok6)) == IEC_OK, "octet6 exact write");
      expect(phy && iec_node_set_octet(phy, shorta + 2, 5) == IEC_OK, "local octet6 stays ungated");
    }
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_fc, strlen(bad_fc)) == IEC_ERR_PARSE, "scl DA fc BR");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_cdc, strlen(bad_cdc)) == IEC_ERR_PARSE, "scl cdc digit");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_sub, strlen(bad_sub)) == IEC_ERR_PARSE, "scl SupSubscription over");
    iec_model_destroy(m);
  }
  {
    static const char bad_fcda[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"BR\"/></DataSet>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_cln[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"urcb\" datSet=\"ds\" confRev=\"1\">"
        "<OptFields/><RptEnabled max=\"1\">"
        "<ClientLN iedName=\"None\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "</RptEnabled></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_fcda, strlen(bad_fcda)) == IEC_ERR_PARSE, "scl FCDA fc BR");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_cln, strlen(bad_cln)) == IEC_ERR_PARSE, "scl ClientLN None");
    iec_model_destroy(m);
  }
  {
    static const char fullok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"FULL\" nameStructure=\"IEDName\"/>"
        "<IED name=\"X\"><Services><FileHandling ftp=\"true\" ftps=\"true\"/><GOOSE max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"mag.f\" fc=\"MX\"/></DataSet>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"><IEDName>SUB1</IEDName></GSEControl>"
        "</LN0></LDevice>"
        "<Association kind=\"predefined\" associationID=\"A1\" iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"MV_T\"/></LNodeType>"
        "<DOType id=\"MV_T\" cdc=\"MV\"><DA name=\"mag\" fc=\"MX\" bType=\"Struct\" type=\"AV_T\"/></DOType>"
        "<DAType id=\"AV_T\"><BDA name=\"f\" bType=\"FLOAT32\"/></DAType>"
        "</DataTypeTemplates></SCL>";
    static const char nohdr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_don[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bad_iedn[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"><IEDName>None</IEDName></GSEControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char gosec[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint>"
        "<GOOSESecurity serialNumber=\"1\"><Subject commonName=\"none\" idHierarchy=\"1\"/>"
        "<IssuerName commonName=\"none\" idHierarchy=\"1\"/></GOOSESecurity></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char associd[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "<Association kind=\"predefined\" associationID=\"A-1\" iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(strcmp(iec_model_header_id(NULL), "") == 0 && iec_model_file_ftp(NULL) == 0 && iec_model_file_ftps(NULL) == 0,
           "empty header ftp");
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, fullok, strlen(fullok)) == IEC_OK, "scl full names ok");
    expect(m && strcmp(iec_model_header_id(m), "FULL") == 0 && iec_model_file_ftp(m) && iec_model_file_ftps(m),
           "header id ftp");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nohdr, strlen(nohdr)) == IEC_ERR_PARSE, "scl no Header");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_don, strlen(bad_don)) == IEC_ERR_PARSE, "scl FCDA doName");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bad_iedn, strlen(bad_iedn)) == IEC_ERR_PARSE, "scl IEDName None");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, gosec, strlen(gosec)) == IEC_ERR_PARSE, "scl GOOSESecurity");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, associd, strlen(associd)) == IEC_ERR_PARSE, "scl associationID");
    iec_model_destroy(m);
  }
  {
    static const char dupdoi[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>true</Val></DAI></DOI>"
        "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>false</Val></DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char baddoi[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DOI name=\"mod\"><DAI name=\"stVal\"><Val>true</Val></DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupdai[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>true</Val></DAI>"
        "<DAI name=\"stVal\"><Val>false</Val></DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupsg[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
        "<DOI name=\"SetI\"><DAI name=\"setVal\">"
        "<Val sGroup=\"1\">7</Val><Val sGroup=\"1\">8</Val>"
        "</DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"SetI\" type=\"ING_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "<DOType id=\"ING_T\" cdc=\"ING\"><DA name=\"setVal\" fc=\"SG\" bType=\"INT32\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupsub[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"/><SubNetwork name=\"S\"/></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupcap[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\">"
        "<ConnectedAP iedName=\"X\" apName=\"S1\"/><ConnectedAP iedName=\"X\" apName=\"S1\"/>"
        "</SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupord[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"ENUM\" type=\"ModE\"/></DOType>"
        "<EnumType id=\"ModE\"><EnumVal ord=\"1\">on</EnumVal><EnumVal ord=\"1\">off</EnumVal></EnumType>"
        "</DataTypeTemplates></SCL>";
    static const char bigord[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"ENUM\" type=\"ModE\"/></DOType>"
        "<EnumType id=\"ModE\"><EnumVal ord=\"2147483648\">on</EnumVal></EnumType>"
        "</DataTypeTemplates></SCL>";
    static const char badhist[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"><History/></Header>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupdoi, strlen(dupdoi)) == IEC_ERR_PARSE, "scl duplicate DOI");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, baddoi, strlen(baddoi)) == IEC_ERR_PARSE, "scl DOI charset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupdai, strlen(dupdai)) == IEC_ERR_PARSE, "scl duplicate DAI");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupsg, strlen(dupsg)) == IEC_ERR_PARSE, "scl duplicate sGroup");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupsub, strlen(dupsub)) == IEC_ERR_PARSE, "scl duplicate SubNetwork");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupcap, strlen(dupcap)) == IEC_ERR_PARSE, "scl duplicate ConnectedAP");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupord, strlen(dupord)) == IEC_ERR_PARSE, "scl duplicate EnumVal ord");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bigord, strlen(bigord)) == IEC_ERR_PARSE, "scl EnumVal ord range");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badhist, strlen(badhist)) == IEC_ERR_PARSE, "scl History no Hitem");
    iec_model_destroy(m);
  }
  {
    static const char dupdo[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char emptyln[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"/></DataTypeTemplates></SCL>";
    static const char dupda[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
        "<DA name=\"stVal\" fc=\"ST\" bType=\"Quality\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char emptydt[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "<DAType id=\"Unused\"/></DataTypeTemplates></SCL>";
    static const char emptyen[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "<EnumType id=\"Empty\"/></DataTypeTemplates></SCL>";
    static const char badright[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\" engRight=\"bogus\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badrouter[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\" router=\"maybe\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char noservat[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint>"
        "<AccessPoint name=\"S2\"><ServerAt/></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupdo, strlen(dupdo)) == IEC_ERR_PARSE, "scl duplicate DO");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptyln, strlen(emptyln)) == IEC_ERR_PARSE, "scl empty LNodeType");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupda, strlen(dupda)) == IEC_ERR_PARSE, "scl duplicate DA");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptydt, strlen(emptydt)) == IEC_ERR_PARSE, "scl empty DAType");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptyen, strlen(emptyen)) == IEC_ERR_PARSE, "scl empty EnumType");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badright, strlen(badright)) == IEC_ERR_PARSE, "scl engRight");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badrouter, strlen(badrouter)) == IEC_ERR_PARSE, "scl AP router");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, noservat, strlen(noservat)) == IEC_ERR_PARSE, "scl ServerAt apName");
    iec_model_destroy(m);
  }
  {
    static const char dupsvc[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GetDirectory/><GetDirectory/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char attr0[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfDataSet max=\"1\" maxAttributes=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char missat[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint>"
        "<AccessPoint name=\"S2\"><ServerAt apName=\"NOPE\"/></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badid[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0 T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badkdc[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint><KDC iedName=\"X\"/></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char noap[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"/>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char satok[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint>"
        "<AccessPoint name=\"S2\"><ServerAt apName=\"S1\"/></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupsvc, strlen(dupsvc)) == IEC_ERR_PARSE, "scl duplicate Services");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, attr0, strlen(attr0)) == IEC_ERR_PARSE, "scl maxAttributes 0");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, missat, strlen(missat)) == IEC_ERR_PARSE, "scl ServerAt miss AP");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badid, strlen(badid)) == IEC_ERR_PARSE, "scl tID space");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badkdc, strlen(badkdc)) == IEC_ERR_PARSE, "scl KDC apName");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, noap, strlen(noap)) == IEC_ERR_PARSE, "scl IED no AccessPoint");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, satok, strlen(satok)) == IEC_OK, "scl ServerAt ok");
    iec_model_destroy(m);
  }
  {
    static const char badict[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices noIctBinding=\"maybe\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badts[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices>"
        "<TimeSyncProt sntp=\"maybe\"/></ClientServices></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dyn0[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><DynDataSet max=\"1\" maxAttributes=\"0\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badict, strlen(badict)) == IEC_ERR_PARSE, "scl noIctBinding");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badts, strlen(badts)) == IEC_ERR_PARSE, "scl ClientServices TimeSyncProt");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dyn0, strlen(dyn0)) == IEC_ERR_PARSE, "scl DynDataSet maxAttributes 0");
    iec_model_destroy(m);
  }
  {
    static const char bothch[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server><ServerAt apName=\"S1\"/></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupsg[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SettingGroups><SGEdit/><SGEdit/></SettingGroups></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupts[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ClientServices>"
        "<TimeSyncProt/><TimeSyncProt/></ClientServices></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char otheried[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<IED name=\"1bad\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupiedsvc[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GetDirectory/></Services><Services><GetCBValues/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bothch, strlen(bothch)) == IEC_ERR_PARSE, "scl Server and ServerAt");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupsg, strlen(dupsg)) == IEC_ERR_PARSE, "scl duplicate SGEdit");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupts, strlen(dupts)) == IEC_ERR_PARSE, "scl duplicate TimeSyncProt");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, otheried, strlen(otheried)) == IEC_ERR_PARSE, "scl other IED name");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupiedsvc, strlen(dupiedsvc)) == IEC_ERR_PARSE, "scl two IED Services");
    iec_model_destroy(m);
  }
  {
    static const char duphdr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/><Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupauth[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server>"
        "<Authentication none=\"true\"/><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badcap[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"NOPE\" apName=\"S1\"/></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badorig[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\" originalSclVersion=\"1999\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, duphdr, strlen(duphdr)) == IEC_ERR_PARSE, "scl duplicate Header");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupauth, strlen(dupauth)) == IEC_ERR_PARSE, "scl duplicate Authentication");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badcap, strlen(badcap)) == IEC_ERR_PARSE, "scl ConnectedAP keyref");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badorig, strlen(badorig)) == IEC_ERR_PARSE, "scl originalSclVersion");
    iec_model_destroy(m);
  }
  {
    static const char dupen[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<ReportControl name=\"r1\" confRev=\"1\"><OptFields/><RptEnabled max=\"1\"/><RptEnabled max=\"1\"/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupbr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><BitRate>10</BitRate><BitRate>100</BitRate>"
        "<ConnectedAP iedName=\"X\" apName=\"S1\"/></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nosgcb[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<SettingControl numOfSGs=\"2\" actSG=\"1\"/></LN0></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    char names[1024];
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupen, strlen(dupen)) == IEC_ERR_PARSE, "scl duplicate RptEnabled");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupbr, strlen(dupbr)) == IEC_ERR_PARSE, "scl duplicate BitRate");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nosgcb, strlen(nosgcb)) == IEC_OK, "scl sg on LD1");
    names[0] = 0;
    expect(m && iec_model_ln_objects(m, "XLD0", "LLN0", IEC_LN_SGCB, names, sizeof(names)) == IEC_OK && !names[0],
           "LD0 no SGCB");
    names[0] = 0;
    expect(m && iec_model_ln_objects(m, "XLD1", "LLN0", IEC_LN_SGCB, names, sizeof(names)) == IEC_OK &&
               strstr(names, "LLN0$SP$SGCB"),
           "LD1 has SGCB");
    iec_model_destroy(m);
    {
      static const char nosg[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char sgfirst[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<SettingControl numOfSGs=\"2\" actSG=\"1\"/></LN0></LDevice>"
          "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, nosg, strlen(nosg)) == IEC_OK, "scl no SettingControl");
      names[0] = 0;
      expect(m && iec_model_ln_objects(m, "XLD0", "LLN0", IEC_LN_SGCB, names, sizeof(names)) == IEC_OK && !names[0],
             "no SettingControl no SGCB");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, sgfirst, strlen(sgfirst)) == IEC_OK, "scl sg on LD0");
      names[0] = 0;
      expect(m && iec_model_ln_objects(m, "XLD0", "LLN0", IEC_LN_SGCB, names, sizeof(names)) == IEC_OK &&
                 strstr(names, "LLN0$SP$SGCB"),
             "LD0 keeps SGCB after LD1");
      names[0] = 0;
      expect(m && iec_model_ln_objects(m, "XLD1", "LLN0", IEC_LN_SGCB, names, sizeof(names)) == IEC_OK && !names[0],
             "LD1 still no SGCB");
      iec_model_destroy(m);
    }
    {
      static const char ln0pre[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" prefix=\"A\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char okld[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, ln0pre, strlen(ln0pre)) == IEC_ERR_PARSE, "scl LN0 prefix");
      expect(m && iec_model_ied_name(m) && !iec_model_ied_name(m)[0], "failed load empty");
      expect(m && iec_model_load_memory(m, okld, strlen(okld)) == IEC_OK, "load after failed");
      expect(m && iec_model_load_memory(m, okld, strlen(okld)) == IEC_ERR_STATE, "reload rejected");
      iec_model_destroy(m);
    }
    {
      static const char dur_ms[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"C\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
          "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
          "</Address>"
          "<MinTime>4</MinTime>"
          "<MaxTime unit=\"s\">2000</MaxTime>"
          "</GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char dur_k[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"C\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
          "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
          "</Address>"
          "<MinTime unit=\"s\" multiplier=\"k\">4</MinTime>"
          "<MaxTime unit=\"s\" multiplier=\"m\">2000</MaxTime>"
          "</GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char ed2b[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char norev[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char badver[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"1999\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecGoCbInfo gi;
      memset(&gi, 0, sizeof(gi));
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, dur_ms, strlen(dur_ms)) == IEC_OK, "scl duration ms load");
      expect(m && iec_goose_info(m, 0, &gi) == IEC_OK && gi.min_ms == 4 && gi.max_ms == 2000, "duration already ms");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, dur_k, strlen(dur_k)) == IEC_ERR_PARSE, "scl duration k");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, ed2b, strlen(ed2b)) == IEC_OK && iec_model_scl_edition(m) == IEC_EDITION_2,
             "scl 2007B no release");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, norev, strlen(norev)) == IEC_ERR_PARSE, "scl 2007 no revision");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, badver, strlen(badver)) == IEC_ERR_PARSE, "scl bad version");
      iec_model_destroy(m);
    }
    {
      static const char twold[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<Log/>"
          "</LN0></LDevice>"
          "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<Log/>"
          "</LN0></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      char logs[128];
      IecNode *st;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, twold, strlen(twold)) == IEC_OK, "scl two LD logs");
      st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
      expect(st != NULL, "LD0 node after LD1");
      logs[0] = 0;
      expect(m && iec_log_names(m, logs, sizeof(logs)) == IEC_OK && strstr(logs, "XLD0/LLN0") && strstr(logs, "XLD1/LLN0"),
             "two LD log names");
      expect(m && iec_log_read(m, "LLN0", logs, sizeof(logs)) == IEC_ERR_NOT_FOUND, "ambiguous log name");
      expect(m && iec_log_write(m, "XLD0/LLN0", "trip0") == IEC_OK, "write LD0 log");
      expect(m && iec_log_count(m, "XLD0/LLN0") == 1 && iec_log_count(m, "XLD1/LLN0") == 0, "LD logs stay apart");
      iec_model_destroy(m);
    }
    {
      static const char pvlan[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"C\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
          "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
          "<P type=\"VLAN-ID\">1</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char pcolon[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"C\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
          "<P type=\"MAC-Address\">01:0C:CD:01:00:01</P><P type=\"APPID\">0001</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char papp[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"C\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
          "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">1</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char ptype[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"C\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<Address><P type=\"ip\">10.0.0.8</P></Address>"
          "</ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char pok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"C\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
          "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<Address><P type=\"IP\">10.0.0.8</P><P type=\"DNSName\">ied.example</P></Address>"
          "<GSE ldInst=\"LD0\" cbName=\"gcb\"><Address>"
          "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
          "<P type=\"VLAN-ID\">001</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, pvlan, strlen(pvlan)) == IEC_ERR_PARSE, "vlan id schema");
      expect(m && iec_model_load_memory(m, pcolon, strlen(pcolon)) == IEC_ERR_PARSE, "mac colon schema");
      expect(m && iec_model_load_memory(m, papp, strlen(papp)) == IEC_ERR_PARSE, "appid schema");
      expect(m && iec_model_load_memory(m, ptype, strlen(ptype)) == IEC_ERR_PARSE, "p type charset");
      expect(m && iec_model_load_memory(m, pok, strlen(pok)) == IEC_OK, "p type schema ok");
      iec_model_destroy(m);
    }
    {
      static const char optb[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SVO_T\"/></LNodeType>"
          "<DOType id=\"SVO_T\" cdc=\"ORG\">"
          "<DA name=\"svOpt\" fc=\"CF\" bType=\"SvOptFlds\"/>"
          "<DA name=\"logOpt\" fc=\"SR\" bType=\"LogOptFlds\"/>"
          "<DA name=\"specV\" fc=\"ST\" bType=\"INT32\" valKind=\"Spec\"/>"
          "</DOType></DataTypeTemplates></SCL>";
      const uint8_t iv[] = {0x85, 0x01, 0x02};
      IecNode *sv, *lg, *sp;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, optb, strlen(optb)) == IEC_OK, "sv log optflds load");
      sv = m ? iec_model_find(m, "XLD0/LLN0.Mod.svOpt") : NULL;
      lg = m ? iec_model_find(m, "XLD0/LLN0.Mod.logOpt") : NULL;
      sp = m ? iec_model_find(m, "XLD0/LLN0.Mod.specV") : NULL;
      expect(sv && iec_node_bit_len(sv) == 8, "SvOptFlds 8 bit");
      expect(lg && iec_node_bit_len(lg) == 8, "LogOptFlds 8 bit");
      expect(m && iec_model_data_write(m, "XLD0", "LLN0$ST$Mod$specV", iv, sizeof(iv)) != IEC_OK, "valkind spec deny");
      expect(sp && iec_node_set_int(sp, 7) == IEC_OK, "valkind spec local");
      iec_model_destroy(m);
    }
    {
      static const char sdiok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"AnIn\"><SDI name=\"mag\" sAddr=\"io.sdi\"><DAI name=\"f\"/></SDI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"AnIn\" type=\"MV_T\"/></LNodeType>"
          "<DOType id=\"MV_T\" cdc=\"MV\"><DA name=\"mag\" fc=\"MX\" bType=\"Struct\" type=\"AV_T\" sAddr=\"io.tpl\"/></DOType>"
          "<DAType id=\"AV_T\"><BDA name=\"f\" bType=\"FLOAT32\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      static const char daok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\" sAddr=\"io.dai\"/></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" sAddr=\"io.tpl\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char bits0[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BitString\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char bitsn[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"ORG_T\"/></LNodeType>"
          "<DOType id=\"ORG_T\" cdc=\"ORG\">"
          "<DA name=\"nBits\" fc=\"CF\" bType=\"INT32\"><Val>16</Val></DA>"
          "<DA name=\"bits\" fc=\"ST\" bType=\"BitString\" count=\"nBits\"/>"
          "</DOType></DataTypeTemplates></SCL>";
      static const char noneext[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<Inputs><ExtRef iedName=\"None\" ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" "
          "intAddr=\"XLD0/LLN0.Mod.stVal\"/></Inputs>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *sd, *st, *bs;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, sdiok, strlen(sdiok)) == IEC_OK, "sdi saddr load");
      sd = m ? iec_model_find(m, "XLD0/LLN0.AnIn.mag") : NULL;
      expect(sd && strcmp(iec_node_saddr(sd), "io.sdi") == 0, "sdi saddr");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, daok, strlen(daok)) == IEC_OK, "dai override saddr");
      st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
      expect(st && strcmp(iec_node_saddr(st), "io.dai") == 0, "dai saddr override");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, bits0, strlen(bits0)) == IEC_ERR_PARSE, "bitstring no count");
      expect(m && iec_model_load_memory(m, bitsn, strlen(bitsn)) == IEC_OK, "bitstring named count");
      bs = m ? iec_model_find(m, "XLD0/LLN0.Mod.bits") : NULL;
      expect(bs && iec_node_bit_len(bs) == 16, "bitstring named width");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, noneext, strlen(noneext)) == IEC_ERR_PARSE, "extref none");
      iec_model_destroy(m);
    }
    {
      static const char tsiso[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"t\"><Val>1970-01-02T00:00:00.5Z</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char tsbad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"t\"><Val>1970-13-01T00:00:00Z</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"t\" fc=\"ST\" bType=\"Timestamp\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char pempty[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
          "<PhysConn type=\"Connection\"><P type=\"Port\"></P></PhysConn>"
          "</ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char gsenocb[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<IED name=\"Y\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<Communication><SubNetwork name=\"S\">"
          "<ConnectedAP iedName=\"X\" apName=\"S1\"><Address><P type=\"IP\">10.0.0.1</P></Address></ConnectedAP>"
          "<ConnectedAP iedName=\"Y\" apName=\"S1\"><GSE ldInst=\"LD0\"><Address>"
          "<P type=\"MAC-Address\">01-0C-CD-01-00-01</P><P type=\"APPID\">0001</P>"
          "</Address></GSE></ConnectedAP></SubNetwork></Communication>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *tn;
      uint8_t utc[8];
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, tsiso, strlen(tsiso)) == IEC_OK, "timestamp iso load");
      tn = m ? iec_model_find(m, "XLD0/LLN0.Mod.t") : NULL;
      memset(utc, 0, sizeof(utc));
      expect(tn && iec_node_get_utc(tn, utc) == IEC_OK && iec_time_to_unix(utc) == 86400u, "timestamp iso unix");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, tsbad, strlen(tsbad)) == IEC_ERR_PARSE, "timestamp iso bad");
      expect(m && iec_model_load_memory(m, pempty, strlen(pempty)) == IEC_ERR_PARSE, "physconn empty p");
      expect(m && iec_model_load_memory(m, gsenocb, strlen(gsenocb)) == IEC_ERR_PARSE, "gse missing cbName");
      iec_model_destroy(m);
    }
    {
      static const char i8ok[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>12</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"INS_T\"/></LNodeType>"
          "<DOType id=\"INS_T\" cdc=\"INS\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT8\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char i8bad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>200</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"INS_T\"/></LNodeType>"
          "<DOType id=\"INS_T\" cdc=\"INS\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT8\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char u8bad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>300</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"INS_T\"/></LNodeType>"
          "<DOType id=\"INS_T\" cdc=\"INS\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT8U\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *iv;
      int32_t got = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, i8ok, strlen(i8ok)) == IEC_OK, "int8 val load");
      iv = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
      expect(iv && iec_node_get_int(iv, &got) == IEC_OK && got == 12, "int8 val");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, i8bad, strlen(i8bad)) == IEC_ERR_PARSE, "int8 val range");
      expect(m && iec_model_load_memory(m, u8bad, strlen(u8bad)) == IEC_ERR_PARSE, "int8u val range");
      iec_model_destroy(m);
    }
    {
      static const char i128[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"stVal\"><Val>1180591620717411303424</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"INS_T\"/></LNodeType>"
          "<DOType id=\"INS_T\" cdc=\"INS\"><DA name=\"stVal\" fc=\"ST\" bType=\"INT128\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char f32bad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"AnIn\"><DAI name=\"mag\"><Val>1e40</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"AnIn\" type=\"MV_T\"/></LNodeType>"
          "<DOType id=\"MV_T\" cdc=\"MV\"><DA name=\"mag\" fc=\"MX\" bType=\"FLOAT32\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *n128;
      uint8_t be[16];
      int i, hi = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, i128, strlen(i128)) == IEC_OK, "int128 dec load");
      n128 = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
      memset(be, 0, sizeof(be));
      expect(n128 && iec_node_get_int128(n128, be) == IEC_OK && be[7] == 0x40, "int128 2^70");
      for (i = 0; i < 16; i++)
        if (i != 7 && be[i]) hi = 1;
      expect(hi == 0, "int128 2^70 rest");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, f32bad, strlen(f32bad)) == IEC_ERR_PARSE, "float32 overflow");
      iec_model_destroy(m);
    }
    {
      static const char privbad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Private>x</Private><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char etiso[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Mod\"><DAI name=\"t\"><Val>1970-01-02T00:00:00Z</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"t\" fc=\"ST\" bType=\"EntryTime\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *et;
      uint8_t utc[8];
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, privbad, strlen(privbad)) == IEC_ERR_PARSE, "private missing type");
      expect(m && iec_model_load_memory(m, etiso, strlen(etiso)) == IEC_OK, "entrytime iso load");
      et = m ? iec_model_find(m, "XLD0/LLN0.Mod.t") : NULL;
      memset(utc, 0, sizeof(utc));
      expect(et && iec_node_get_utc(et, utc) == IEC_OK && iec_time_to_unix(utc) == 86400u, "entrytime iso unix");
      iec_model_destroy(m);
    }
    {
      static const char sbomany[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>2</Val></DAI>"
          "<DAI name=\"sboClass\"><Val>1</Val></DAI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"sboClass\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"SBO\" fc=\"CO\" bType=\"VisString129\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "</DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      int cause = 0, sel = 0;
      uint32_t owner = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, sbomany, strlen(sbomany)) == IEC_OK, "sboClass load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 3;
      expect(iec_control_select(m, "XLD0/CSWI1.Pos", 3, 0, &cause) == IEC_OK, "sboClass select");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "sboClass operate");
      expect(iec_control_selected(m, "XLD0/CSWI1.Pos", &sel, &owner) == IEC_OK && sel && owner == 3, "operate-many stays");
      cmd.bool_value = 0;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "operate-many again");
      iec_model_destroy(m);
    }
    {
      static const char pulse[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>1</Val></DAI>"
          "<SDI name=\"pulseConfig\"><DAI name=\"cmdQual\"><Val>0</Val></DAI>"
          "<DAI name=\"onDur\"><Val>50</Val></DAI>"
          "<DAI name=\"offDur\"><Val>10</Val></DAI>"
          "<DAI name=\"numPls\"><Val>1</Val></DAI></SDI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"pulseConfig\" fc=\"CF\" bType=\"Struct\" type=\"Pulse_T\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "</DOType>"
          "<DAType id=\"Pulse_T\">"
          "<BDA name=\"cmdQual\" bType=\"INT32\"/>"
          "<BDA name=\"onDur\" bType=\"INT32U\"/>"
          "<BDA name=\"offDur\" bType=\"INT32U\"/>"
          "<BDA name=\"numPls\" bType=\"INT32U\"/>"
          "</DAType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      IecNode *st;
      int cause = 0, bv = -1;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, pulse, strlen(pulse)) == IEC_OK, "pulseConfig load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "pulse operate");
      st = m ? iec_model_find(m, "XLD0/CSWI1.Pos.stVal") : NULL;
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 1, "pulse on");
      iec_control_tick(m, iec_mono_ms() + 60);
      bv = -1;
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "pulse off");
      iec_model_destroy(m);
    }
    {
      uint32_t nent = 99;
      m = iec_model_create();
      expect(m && iec_log_write(m, "LLN0", "one") == IEC_OK, "log write");
      expect(m && iec_log_status(m, "LLN0", &nent) == IEC_OK && nent == 1, "log status 1");
      expect(m && iec_log_clear(m, "LLN0") == IEC_OK, "log clear");
      nent = 99;
      expect(m && iec_log_status(m, "LLN0", &nent) == IEC_OK && nent == 0, "log status 0");
      iec_model_destroy(m);
    }
    {
      static const char tmo[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>3</Val></DAI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "</DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Origin_T\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "<BDA name=\"operTm\" bType=\"Timestamp\"/>"
          "</DAType>"
          "<DAType id=\"Origin_T\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      IecNode *st;
      int pending = 0, bv = 1, cause = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, tmo, strlen(tmo)) == IEC_OK, "time operate load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      cmd.oper_tm_valid = 1;
      iec_time_from_unix(0x7fffffffu, 0, 0, cmd.oper_tm);
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "time operate queue");
      expect(iec_control_timed(m, "XLD0/CSWI1.Pos", &pending) == IEC_OK && pending == 1, "time operate pending");
      st = m ? iec_model_find(m, "XLD0/CSWI1.Pos.stVal") : NULL;
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "time operate not yet");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_COMMAND_IN_EXECUTION,
             "time operate busy");
      expect(iec_control_cancel(m, "XLD0/CSWI1.Pos", 1, &cause) == IEC_OK, "time operate cancel");
      expect(iec_control_timed(m, "XLD0/CSWI1.Pos", &pending) == IEC_OK && pending == 0, "time operate aborted");
      iec_model_destroy(m);
    }
    {
      static const char notimer[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><Services><ReadWrite/></Services>"
          "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>1</Val></DAI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "</DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Origin_T\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "<BDA name=\"operTm\" bType=\"Timestamp\"/>"
          "</DAType>"
          "<DAType id=\"Origin_T\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      int cause = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, notimer, strlen(notimer)) == IEC_OK, "no timer load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      cmd.oper_tm_valid = 1;
      iec_time_from_unix(0x7fffffffu, 0, 0, cmd.oper_tm);
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK && cause == IEC_CAUSE_NOT_SUPPORTED,
             "no TimerActivatedControl");
      iec_model_destroy(m);
    }
    {
      static const char vimp[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DOI name=\"Ind\"><DAI name=\"stVal\" valImport=\"true\"><Val>true</Val></DAI></DOI>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Ind\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" valImport=\"true\">"
          "<Val>true</Val></DA></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char vimpbad[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Ind\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" valImport=\"maybe\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      IecNode *st;
      int bv = 1;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, vimp, strlen(vimp)) == IEC_OK, "valImport load");
      st = m ? iec_model_find(m, "XLD0/LLN0.Ind.stVal") : NULL;
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "valImport ignores Val");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, vimpbad, strlen(vimpbad)) == IEC_ERR_PARSE, "valImport bad");
      iec_model_destroy(m);
    }
    {
      static const char opto[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\">"
          "<DAI name=\"ctlModel\"><Val>3</Val></DAI>"
          "<DAI name=\"operTimeout\"><Val>50</Val></DAI>"
          "</DOI></LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"operTimeout\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "</DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Origin_T\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "<DAType id=\"Origin_T\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      IecNode *st;
      int bv = 9;
      int cause = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, opto, strlen(opto)) == IEC_OK, "operTimeout load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "operTimeout operate");
      st = m ? iec_model_find(m, "XLD0/CSWI1.Pos.stVal") : NULL;
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 0, "operTimeout stVal stays");
      expect(st && iec_node_set_bool(st, 1) == IEC_OK, "operTimeout process follows");
      iec_control_tick(m, iec_mono_ms() + 1); /* 过程值跟上后结束等待 */
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 0;
      cmd.client_id = 1;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "operTimeout operate again");
      expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 1, "operTimeout wait still");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_COMMAND_IN_EXECUTION,
             "operTimeout busy");
      expect(iec_control_cancel(m, "XLD0/CSWI1.Pos", 1, &cause) == IEC_OK, "operTimeout cancel");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "operTimeout after cancel");
      iec_control_tick(m, iec_mono_ms() + 60); /* 超时发 LastApplError */
      iec_model_destroy(m);
    }
    {
      static const char lcbld[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" fc=\"ST\"/></DataSet>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"Hist\" ldInst=\"LD1\" lnClass=\"LLN0\"/>"
          "</LN0></LDevice>"
          "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<Log name=\"Hist\"/>"
          "</LN0></LDevice>"
          "</Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      static const char lcbmiss[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" fc=\"ST\"/></DataSet>"
          "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"Hist\" ldInst=\"LD9\" lnClass=\"LLN0\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      uint32_t nent = 9;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, lcbld, strlen(lcbld)) == IEC_OK, "lcb ldInst load");
      expect(m && iec_log_status(m, "XLD1/Hist", &nent) == IEC_OK && nent == 0, "lcb log on LD1");
      expect(m && iec_log_status(m, "XLD0/Hist", &nent) != IEC_OK, "lcb log not on LD0");
      iec_model_destroy(m);
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, lcbmiss, strlen(lcbmiss)) == IEC_ERR_PARSE, "lcb ldInst missing");
      iec_model_destroy(m);
    }
    {
      static const char blk[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>1</Val></DAI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\">"
          "<DO name=\"Pos\" type=\"SPC_T\"/>"
          "<DO name=\"CmdBlk\" type=\"SPCST_T\"/>"
          "<DO name=\"BlkOpn\" type=\"SPCST_T\"/>"
          "<DO name=\"BlkCls\" type=\"SPCST_T\"/>"
          "</LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "<DOType id=\"SPCST_T\" cdc=\"SPC\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"blkEna\" fc=\"BL\" bType=\"BOOLEAN\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "</DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Origin_T\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "<DAType id=\"Origin_T\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      IecNode *n;
      int cause = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, blk, strlen(blk)) == IEC_OK, "ctl block load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_OPERATE;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      n = m ? iec_model_find(m, "XLD0/CSWI1.CmdBlk.stVal") : NULL;
      expect(n && iec_node_set_bool(n, 1) == IEC_OK, "CmdBlk on");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_BLOCKED_BY_COMMAND,
             "CmdBlk operate");
      expect(n && iec_node_set_bool(n, 0) == IEC_OK, "CmdBlk off");
      n = m ? iec_model_find(m, "XLD0/CSWI1.BlkCls.stVal") : NULL;
      expect(n && iec_node_set_bool(n, 1) == IEC_OK, "BlkCls on");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_BLOCKED_BY_INTERLOCKING,
             "BlkCls close");
      n = m ? iec_model_find(m, "XLD0/CSWI1.Pos.stVal") : NULL;
      expect(n && iec_node_set_bool(n, 1) == IEC_OK, "pos closed before open");
      cmd.bool_value = 0;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "BlkCls still opens");
      n = m ? iec_model_find(m, "XLD0/CSWI1.BlkOpn.stVal") : NULL;
      expect(n && iec_node_set_bool(n, 1) == IEC_OK, "BlkOpn on");
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_BLOCKED_BY_INTERLOCKING,
             "BlkOpn open");
      expect(n && iec_node_set_bool(n, 0) == IEC_OK, "BlkOpn off");
      n = m ? iec_model_find(m, "XLD0/CSWI1.Pos.blkEna") : NULL;
      expect(n && iec_node_set_bool(n, 1) == IEC_OK, "blkEna on");
      cmd.bool_value = 1;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_BLOCKED_BY_COMMAND,
             "blkEna operate");
      iec_model_destroy(m);
    }
    {
      static const char sbow[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
          "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI_T\">"
          "<DOI name=\"Pos\"><DAI name=\"ctlModel\"><Val>4</Val></DAI></DOI>"
          "</LN></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates>"
          "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<LNodeType id=\"CSWI_T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"SPC_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "<DOType id=\"SPC_T\" cdc=\"SPC\">"
          "<DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/>"
          "<DA name=\"ctlModel\" fc=\"CF\" bType=\"INT32\"/>"
          "<DA name=\"SBOw\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Oper\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "<DA name=\"Cancel\" fc=\"CO\" bType=\"Struct\" type=\"OperBool\"/>"
          "</DOType>"
          "<DAType id=\"OperBool\">"
          "<BDA name=\"ctlVal\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"origin\" bType=\"Struct\" type=\"Origin_T\"/>"
          "<BDA name=\"ctlNum\" bType=\"INT8U\"/>"
          "<BDA name=\"T\" bType=\"Timestamp\"/>"
          "<BDA name=\"Test\" bType=\"BOOLEAN\"/>"
          "<BDA name=\"Check\" bType=\"Check\"/>"
          "</DAType>"
          "<DAType id=\"Origin_T\"><BDA name=\"orCat\" bType=\"INT8\"/><BDA name=\"orIdent\" bType=\"Octet64\"/></DAType>"
          "</DataTypeTemplates></SCL>";
      IecCtlCmd cmd;
      int cause = 0;
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, sbow, strlen(sbow)) == IEC_OK, "ctlNum load");
      memset(&cmd, 0, sizeof(cmd));
      cmd.service = IEC_CTL_SELECT;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      cmd.client_id = 1;
      cmd.ctl_num = 7;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "ctlNum select");
      cmd.service = IEC_CTL_OPERATE;
      cmd.ctl_num = 8;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_INCONSISTENT_PARAMETERS,
             "ctlNum mismatch");
      cmd.ctl_num = 7;
      cmd.test = 1;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_BLOCKED_BY_MODE,
             "ctlNum test mismatch");
      cmd.test = 0;
      cmd.or_cat = 2;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_INCONSISTENT_PARAMETERS,
             "origin mismatch");
      cmd.or_cat = 0;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "ctlNum operate");
      cmd.service = IEC_CTL_SELECT;
      cmd.ctl_num = 7;
      cmd.test = 0;
      cmd.or_cat = 0;
      cmd.bool_valid = 1;
      cmd.bool_value = 1;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "cancel select");
      cmd.service = IEC_CTL_CANCEL;
      cmd.ctl_num = 9;
      expect(iec_control_cancel_cmd(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_INCONSISTENT_PARAMETERS,
             "cancel ctlNum mismatch");
      cmd.ctl_num = 7;
      cmd.bool_value = 0;
      expect(iec_control_cancel_cmd(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_INCONSISTENT_PARAMETERS,
             "cancel ctlVal mismatch");
      cmd.bool_value = 1;
      expect(iec_control_cancel_cmd(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "cancel match");
      cmd.service = IEC_CTL_SELECT;
      cmd.or_cat = 9;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK, "orCat range");
      cmd.or_cat = 0;
      cmd.or_len = 65;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK, "orIdent cap");
      cmd.or_len = 0;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "origin ok");
      cmd.service = IEC_CTL_CANCEL;
      expect(iec_control_cancel_cmd(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "origin cancel");
      cmd.service = IEC_CTL_SELECT;
      cmd.ctl_num = 7;
      expect(iec_control_select_value(m, "XLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "sboTimeout select");
      iec_control_tick(m, iec_mono_ms());
      iec_control_tick(m, iec_mono_ms() + 40000);
      {
        int sel = 1;
        expect(iec_control_selected(m, "XLD0/CSWI1.Pos", &sel, NULL) == IEC_OK && sel == 0, "sboTimeout deselect");
      }
      cmd.service = IEC_CTL_OPERATE;
      expect(iec_control_operate(m, "XLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_OBJECT_NOT_SELECTED,
             "sboTimeout operate");
      iec_model_destroy(m);
    }
    {
      static const char nods[] =
          "<?xml version=\"1.0\"?>"
          "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
          "<Header id=\"S\"/>"
          "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
          "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
          "<GSEControl name=\"gcb\" confRev=\"1\" appID=\"X/LLN0.gcb\"/>"
          "</LN0></LDevice></Server></AccessPoint></IED>"
          "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
          "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
          "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
          "</DataTypeTemplates></SCL>";
      m = iec_model_create();
      expect(m && iec_model_load_memory(m, nods, strlen(nods)) == IEC_OK, "gse no datSet load");
      expect(m && iec_goose_enabled(m, 0) == 0, "gse no datSet off");
      expect(m && iec_goose_enable(m, 0, 1) == IEC_ERR_STATE, "gse no datSet enable");
      iec_model_destroy(m);
    }
  }
  {
    static const char emptyds[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupip[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
        "<Address><P type=\"IP\">10.0.0.1</P><P type=\"IP\">10.0.0.2</P></Address>"
        "</ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char emptyaddr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
        "<Address/></ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char dupcli[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"ur\" datSet=\"ds\" confRev=\"1\"><OptFields/>"
        "<RptEnabled max=\"1\">"
        "<ClientLN iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "<ClientLN iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "</RptEnabled></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char twoin[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs/><Inputs/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badred[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\" redProt=\"bogus\"/>"
        "</SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badpct[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
        "<PhysConn type=\"connection\"/>"
        "</ConnectedAP></SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char otherds[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<ReportControl name=\"ur\" datSet=\"ds\" confRev=\"1\"><OptFields/><RptEnabled max=\"1\"/></ReportControl>"
        "</LN0>"
        "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"GGIO\" lnInst=\"1\" doName=\"Ind1\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Ind1\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char sameds[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN0>"
        "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"GGIO\" lnInst=\"1\" doName=\"Ind1\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Ind1\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptyds, strlen(emptyds)) == IEC_ERR_PARSE, "scl empty DataSet");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupip, strlen(dupip)) == IEC_ERR_PARSE, "scl duplicate Address P");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptyaddr, strlen(emptyaddr)) == IEC_ERR_PARSE, "scl empty Address");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, dupcli, strlen(dupcli)) == IEC_ERR_PARSE, "scl duplicate ClientLN");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, twoin, strlen(twoin)) == IEC_ERR_PARSE, "scl two Inputs");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badred, strlen(badred)) == IEC_ERR_PARSE, "scl redProt");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badpct, strlen(badpct)) == IEC_ERR_PARSE, "scl PhysConn type");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, otherds, strlen(otherds)) == IEC_ERR_PARSE, "scl datSet other LN");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, sameds, strlen(sameds)) == IEC_OK, "scl same ds two LN");
    iec_model_destroy(m);
  }
  {
    static const char nosmv[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" confRev=\"1\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char emptyin[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Inputs/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char longid[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" "
        "appID=\"XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badiedn[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/LLN0.gcb\">"
        "<IEDName ldInst=\"bad-ld\">SUB1</IEDName></GSEControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char lcbdef[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<Log name=\"LLN0\"/>"
        "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char lcboff[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<Log name=\"LLN0\"/>"
        "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\" reasonCode=\"false\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badlcb[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<Log name=\"LLN0\"/>"
        "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"LLN0\" lnClass=\"lln0\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    IecLcbInfo lb;
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nosmv, strlen(nosmv)) == IEC_ERR_PARSE, "scl sv no SmvOpts");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, emptyin, strlen(emptyin)) == IEC_ERR_PARSE, "scl empty Inputs");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, longid, strlen(longid)) == IEC_ERR_PARSE, "scl appID long");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badiedn, strlen(badiedn)) == IEC_ERR_PARSE, "scl IEDName ldInst");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, lcbdef, strlen(lcbdef)) == IEC_OK &&
               iec_lcb_info(m, 0, &lb) == IEC_OK && lb.optflds == 1u,
           "scl lcb reasonCode default");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, lcboff, strlen(lcboff)) == IEC_OK &&
               iec_lcb_info(m, 0, &lb) == IEC_OK && lb.optflds == 0u,
           "scl lcb reasonCode off");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badlcb, strlen(badlcb)) == IEC_ERR_PARSE, "scl lcb lnClass");
    iec_model_destroy(m);
  }
  {
    static const char nosg[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<SettingControl actSG=\"1\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nocl[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char noinst[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nold[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nocomm[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication/>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nocap[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"/></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char nodot[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nosg, strlen(nosg)) == IEC_ERR_PARSE, "scl SettingControl no numOfSGs");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nocl, strlen(nocl)) == IEC_ERR_PARSE, "scl LN0 no lnClass");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, noinst, strlen(noinst)) == IEC_ERR_PARSE, "scl LN0 no inst");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nold, strlen(nold)) == IEC_ERR_PARSE, "scl Server no LDevice");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nocomm, strlen(nocomm)) == IEC_ERR_PARSE, "scl Communication empty");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nocap, strlen(nocap)) == IEC_ERR_PARSE, "scl SubNetwork no ConnectedAP");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, nodot, strlen(nodot)) == IEC_ERR_PARSE, "scl templates no DOType");
    iec_model_destroy(m);
  }
  {
    static const char gsse[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GSSE max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char yesno[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><GetDirectory/><ReadWrite/><GetCBValues/><ConfReportControl max=\"1\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"ur\" datSet=\"ds\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char bufbad[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><ConfReportControl max=\"1\" bufMode=\"unbuffered\"/></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"br\" datSet=\"ds\" buffered=\"true\" confRev=\"1\"><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, gsse, strlen(gsse)) == IEC_ERR_PARSE, "scl gsse");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, yesno, strlen(yesno)) == IEC_OK, "scl yesno");
    expect(m && (iec_model_services(m) & IEC_SVC_GETDIR) && (iec_model_services(m) & IEC_SVC_RW) &&
               (iec_model_services(m) & IEC_SVC_GETCB) && !(iec_model_services(m) & IEC_SVC_TIMER),
           "scl yesno bits");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, bufbad, strlen(bufbad)) == IEC_ERR_PARSE, "scl bufMode unbuffered");
    iec_model_destroy(m);
  }
  {
    static const char longln[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"32\"/>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
        "<LN lnClass=\"GGIO\" inst=\"123456789012345678901234567890\" lnType=\"GGIO_T\" prefix=\"ABCDEFGHIJ\"/>"
        "</LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badrate[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services><SMVsc max=\"1\"/><SMVSettings><SmpRate>80</SmpRate></SMVSettings></Services>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"96\" nofASDU=\"1\" confRev=\"1\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char longdo[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><Services nameLength=\"32\"/>"
        "<AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod012345678901234567890123456789\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, longln, strlen(longln)) == IEC_ERR_PARSE, "scl nameLength");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, longdo, strlen(longdo)) == IEC_ERR_PARSE, "scl nameLength do");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badrate, strlen(badrate)) == IEC_ERR_PARSE, "scl smpRate not listed");
    iec_model_destroy(m);
  }
  {
    static const char okdo[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod012345678\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char schemado[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod0123456789\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char schemads[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds0123456789012345678901234567890\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char schemacb[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"rcb012345678901234567890123456789\" datSet=\"ds\" confRev=\"1\" buffered=\"false\">"
        "<TrgOps dchg=\"true\"/><OptFields/></ReportControl>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char schemalog[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Log name=\"log012345678901234567890123456789\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char schemaap[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S01234567890123456789012345678901\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, okdo, strlen(okdo)) == IEC_OK, "scl schema do 12");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, schemado, strlen(schemado)) == IEC_ERR_PARSE, "scl schema do 13");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, schemads, strlen(schemads)) == IEC_ERR_PARSE, "scl schema dataset");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, schemacb, strlen(schemacb)) == IEC_ERR_PARSE, "scl schema cb");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, schemalog, strlen(schemalog)) == IEC_ERR_PARSE, "scl schema log");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, schemaap, strlen(schemaap)) == IEC_ERR_PARSE, "scl schema ap");
    iec_model_destroy(m);
  }
  {
    static const char badass[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "<Association kind=\"other\" iedName=\"CLI\" ldInst=\"LD0\" lnClass=\"IHMI\" lnInst=\"1\"/>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badbr[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"S\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<Communication><SubNetwork name=\"S\"><BitRate>0</BitRate>"
        "<ConnectedAP iedName=\"X\" apName=\"S1\"><Address><P type=\"IP\">10.0.0.1</P></Address></ConnectedAP>"
        "</SubNetwork></Communication>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badass, strlen(badass)) == IEC_ERR_PARSE, "scl association kind");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badbr, strlen(badbr)) == IEC_ERR_PARSE, "scl bitrate 0");
    iec_model_destroy(m);
  }
}

/* FCDA ix/ldInst、DAI ix、IPv6、smpMod 枚举、LN0 约束。 */
static void test_scl_ix(void) {
  static const char ok[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"I\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\">"
      "<FCDA ldInst=\"LD1\" lnClass=\"GGIO\" lnInst=\"1\" doName=\"Arr\" daName=\"stVal\" fc=\"ST\" ix=\"1\"/>"
      "</DataSet>"
      "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" "
      "confRev=\"1\" smpMod=\"SmpPerSec\"><SmvOpts/></SampledValueControl>"
      "</LN0></LDevice>"
      "<LDevice inst=\"LD1\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
      "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\">"
      "<DOI name=\"Arr\"><DAI name=\"stVal\" ix=\"1\"><Val>true</Val></DAI></DOI>"
      "</LN></LDevice>"
      "</Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<Address>"
      "<P type=\"IPv6\">2001:0db8:0000:0000:0000:0000:0000:0001</P>"
      "<P type=\"IPv6-SUBNET\">/64</P>"
      "<P type=\"IPv6-GATEWAY\">2001:0db8:0000:0000:0000:0000:0000:00fe</P>"
      "</Address></ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates>"
      "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Arr\" type=\"SPSA_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "<DOType id=\"SPSA_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\" count=\"2\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char ln0inst[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"I\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"1\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char gse_ln[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"I\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
      "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"GGIO\" lnInst=\"1\" doName=\"Arr\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<GSEControl name=\"gcb\" datSet=\"ds\" confRev=\"1\" appID=\"X/GGIO1.gcb\"/>"
      "</LN></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates>"
      "<LNodeType id=\"LLN0_T\" lnClass=\"LLN0\"><DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<LNodeType id=\"GGIO_T\" lnClass=\"GGIO\"><DO name=\"Arr\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char bad6[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"I\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<Communication><SubNetwork name=\"S\"><ConnectedAP iedName=\"X\" apName=\"S1\">"
      "<Address><P type=\"IPv6\">2001:db8::1</P></Address>"
      "</ConnectedAP></SubNetwork></Communication>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badmod[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"I\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
      "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
      "<SampledValueControl name=\"svcb\" datSet=\"ds\" smvID=\"X/LLN0.svcb\" smpRate=\"80\" nofASDU=\"1\" "
      "confRev=\"1\" smpMod=\"1\"/>"
      "</LN0></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m;
  IecNode *n;
  char v6[48], sub[8], gw[48];
  int b = 0;
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, ok, strlen(ok)) == IEC_OK, "scl ix ok");
  n = m ? iec_model_find(m, "XLD1/GGIO1.Arr.stVal(1)") : NULL;
  expect(n && iec_node_get_bool(n, &b) == IEC_OK && b == 1, "dai ix val");
  expect(m && iec_sv_smp_mod(m, 0) == 1, "smpMod SmpPerSec");
  expect(m && iec_model_ipv6(m, v6, sizeof(v6)) == IEC_OK && strstr(v6, "2001:0db8") &&
             iec_model_ipv6_subnet(m, sub, sizeof(sub)) == IEC_OK && strcmp(sub, "/64") == 0 &&
             iec_model_ipv6_gateway(m, gw, sizeof(gw)) == IEC_OK && strstr(gw, "00fe"),
         "scl ipv6");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, ln0inst, strlen(ln0inst)) == IEC_ERR_PARSE, "ln0 inst");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, gse_ln, strlen(gse_ln)) == IEC_ERR_PARSE, "gse on ln");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, bad6, strlen(bad6)) == IEC_ERR_PARSE, "ipv6 compressed");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badmod, strlen(badmod)) == IEC_ERR_PARSE, "smpMod numeric");
  iec_model_destroy(m);
}

/* LNodeType lnClass、DOType cdc、SDO 无 fc、SDO 数组。 */
static void test_scl_type(void) {
  static const char ok[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"PARENT_T\"/></LNodeType>"
      "<DOType id=\"PARENT_T\" cdc=\"WYE\"><SDO name=\"phsA\" type=\"CMV_T\" count=\"2\"/></DOType>"
      "<DOType id=\"CMV_T\" cdc=\"CMV\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char badcls[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"GGIO_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"GGIO_T\" lnClass=\"GGIO\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char nocdc[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"T\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
      "</Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m = iec_model_create();
  expect(m && iec_model_load_memory(m, ok, strlen(ok)) == IEC_OK, "scl sdo array");
  expect(m && iec_model_find(m, "XLD0/LLN0.Mod.phsA(1).stVal") != NULL, "sdo count ix");
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, badcls, strlen(badcls)) == IEC_ERR_PARSE, "lntype lnClass");
  iec_model_destroy(m);
  m = iec_model_create();
  {
    static const char badlncls[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/>"
        "<LN lnClass=\"LLN1\" inst=\"1\" lnType=\"GGIO_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<LNodeType id=\"GGIO_T\" lnClass=\"LLN1\">"
        "<DO name=\"Ind1\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    expect(m && iec_model_load_memory(m, badlncls, strlen(badlncls)) == IEC_ERR_PARSE, "lnClass LLN1");
  }
  iec_model_destroy(m);
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, nocdc, strlen(nocdc)) == IEC_ERR_PARSE, "dotype no cdc");
  iec_model_destroy(m);
  {
    static const char named[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<DOI name=\"Hst\"><DAI name=\"hstCnt\"><Val>3</Val></DAI></DOI>"
        "<DOI name=\"Wye\"><DAI name=\"nphs\"><Val>2</Val></DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Hst\" type=\"HST_T\"/><DO name=\"Wye\" type=\"WYE_T\"/></LNodeType>"
        "<DOType id=\"HST_T\" cdc=\"HST\">"
        "<DA name=\"hstCnt\" fc=\"CF\" bType=\"INT16U\"/>"
        "<DA name=\"hist\" fc=\"MX\" bType=\"FLOAT32\" count=\"hstCnt\"/>"
        "</DOType>"
        "<DOType id=\"WYE_T\" cdc=\"WYE\">"
        "<DA name=\"nphs\" fc=\"CF\" bType=\"INT16U\"/>"
        "<SDO name=\"phsA\" type=\"CMV_T\" count=\"nphs\"/>"
        "</DOType>"
        "<DOType id=\"CMV_T\" cdc=\"CMV\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char badnm[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice>"
        "</Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Hst\" type=\"HST_T\"/></LNodeType>"
        "<DOType id=\"HST_T\" cdc=\"HST\">"
        "<DA name=\"hist\" fc=\"MX\" bType=\"FLOAT32\" count=\"missing\"/>"
        "</DOType>"
        "</DataTypeTemplates></SCL>";
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, named, strlen(named)) == IEC_OK, "scl count name");
    expect(m && iec_model_find(m, "XLD0/LLN0.Hst.hist(2)") != NULL, "da count from dai");
    expect(m && iec_model_find(m, "XLD0/LLN0.Hst.hist(3)") == NULL, "da count cap");
    expect(m && iec_model_find(m, "XLD0/LLN0.Wye.phsA(1).stVal") != NULL, "sdo count from dai");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, badnm, strlen(badnm)) == IEC_ERR_PARSE, "scl count name missing");
    iec_model_destroy(m);
  }
  {
    static const char tval[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<SettingControl numOfSGs=\"2\" actSG=\"1\"/>"
        "<Log name=\"Hist\"/>"
        "<LogControl name=\"lcb\" datSet=\"ds\" logName=\"Hist\"/>"
        "<DataSet name=\"ds\"><FCDA ldInst=\"LD0\" lnClass=\"LLN0\" doName=\"Mod\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<DOI name=\"SetI\"><DAI name=\"setVal\">"
        "<Val sGroup=\"1\">7</Val><Val sGroup=\"2\">9</Val>"
        "</DAI></DOI>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/><DO name=\"SetI\" type=\"ING_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"><Val>true</Val></DA></DOType>"
        "<DOType id=\"ING_T\" cdc=\"ING\"><DA name=\"setVal\" fc=\"SG\" bType=\"INT32\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    static const char duplog[] =
        "<?xml version=\"1.0\"?>"
        "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
        "<Header id=\"T\"/>"
        "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"true\"/>"
        "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\">"
        "<Log name=\"A\"/><Log name=\"A\"/>"
        "</LN0></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
        "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
        "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
        "</DataTypeTemplates></SCL>";
    IecNode *st, *sg;
    int bv = 0, iv = 0;
    char logs[64];
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, tval, strlen(tval)) == IEC_OK, "scl template val");
    st = m ? iec_model_find(m, "XLD0/LLN0.Mod.stVal") : NULL;
    expect(st && iec_node_get_bool(st, &bv) == IEC_OK && bv == 1, "template val true");
    sg = m ? iec_model_find(m, "XLD0/LLN0.SetI.setVal") : NULL;
    expect(sg && iec_node_get_int(sg, &iv) == IEC_OK && iv == 7, "sgroup 1");
    expect(m && iec_log_names(m, logs, sizeof(logs)) == IEC_OK && strstr(logs, "Hist") != NULL, "scl log element");
    iec_model_destroy(m);
    m = iec_model_create();
    expect(m && iec_model_load_memory(m, duplog, strlen(duplog)) == IEC_ERR_PARSE, "scl dup log");
    iec_model_destroy(m);
  }
}

/* BRCB 停用时仍缓冲，URCB 不停用则不缓冲，总召唤只占一条。 */
static void test_report_buffer(const char *path) {
  IecModel *m = NULL;
  IecNode *n;
  int i, br = -1, ur = -1;
  uint8_t buf[1024];
  size_t len = 0;
  if (load(path, &m) != IEC_OK) return;
  for (i = 0; i < iec_report_count(m); i++) {
    if (iec_report_buffered(m, i) && br < 0) br = i;
    if (!iec_report_buffered(m, i) && ur < 0) ur = i;
  }
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  iec_node_set_bool(n, 1);
  expect(iec_report_buffered_count(m, br) >= 1, "brcb keeps history while disabled");
  expect(iec_report_buffered_count(m, ur) == 0, "urcb does not buffer while disabled");
  expect(iec_report_gi(m, br) != IEC_OK, "gi disabled");
  expect(iec_report_enable(m, br, 1, 1) == IEC_OK, "enable");
  {
    int before = iec_report_buffered_count(m, br);
    expect(iec_report_gi(m, br) == IEC_OK, "gi");
    expect(iec_report_buffered_count(m, br) == before + 1, "gi is one report");
  }
  {
    char item[80], giitem[96];
    const uint8_t gfalse[] = {0x83, 0x01, 0x00};
    const uint8_t gtrue[] = {0x83, 0x01, 0x01};
    const uint8_t gbad[] = {0x85, 0x01, 0x01};
    int before;
    expect(iec_report_item(m, br, item, sizeof(item)) == IEC_OK, "gi item");
    snprintf(giitem, sizeof(giitem), "%s$GI", item);
    before = iec_report_buffered_count(m, br);
    expect(iec_model_data_write(m, "DEMOLD0", giitem, gfalse, sizeof(gfalse)) == IEC_OK, "gi write false");
    expect(iec_report_buffered_count(m, br) == before, "gi false keeps");
    expect(iec_model_data_write(m, "DEMOLD0", giitem, gbad, sizeof(gbad)) != IEC_OK, "gi write type");
    expect(iec_model_data_write(m, "DEMOLD0", giitem, gtrue, sizeof(gtrue)) == IEC_OK, "gi write true");
    expect(iec_report_buffered_count(m, br) == before + 1, "gi true one report");
  }
  expect(iec_report_encode(m, br, buf, sizeof(buf), &len) == IEC_OK, "encode");
  expect(len > 10, "report pdu");
  expect(memmem_id(buf, len, iec_report_id(m, br)), "pdu contains rpt id");
  {
    IecRptPdu rp;
    uint8_t mms[1200];
    size_t mn = 0, dn = 0;
    uint8_t data[256];
    expect(iec_report_parse(buf, len, &rp, data, sizeof(data), &dn) == IEC_OK, "parse report");
    {
      uint8_t extra[1026];
      memcpy(extra, buf, len);
      extra[len] = 0x00;
      expect(iec_report_parse(extra, len + 1, &rp, data, sizeof(data), &dn) == IEC_ERR_PARSE, "report leftover");
    }
    {
      uint8_t bad[1024];
      size_t i;
      memcpy(bad, buf, len);
      for (i = 0; i + 2 < len; i++) {
        if (bad[i] == 0x84 && bad[i + 1] >= 1) {
          bad[i + 2] = 0x08; /* unused bits 不能大于 7 */
          break;
        }
      }
      expect(i + 2 < len && iec_report_parse(bad, len, &rp, data, sizeof(data), &dn) == IEC_ERR_PARSE,
             "report unused bits");
    }
    {
      uint8_t bad[1024];
      size_t i;
      expect(iec_report_parse(buf, len, &rp, data, sizeof(data), &dn) == IEC_OK, "parse report again");
      memcpy(bad, buf, len);
      for (i = 0; dn && i + dn <= len; i++) {
        if (memcmp(bad + i, data, dn) == 0) {
          bad[i] = 0x81; /* 成员必须是 MMS Data */
          break;
        }
      }
      expect(dn > 0 && i + dn <= len && iec_report_parse(bad, len, &rp, data, sizeof(data), &dn) == IEC_ERR_PARSE,
             "report member data tag");
    }
    expect(iec_report_parse(buf, len, &rp, data, sizeof(data), &dn) == IEC_OK, "parse report after member tag");
    expect(strcmp(rp.rpt_id, iec_report_id(m, br)) == 0, "parsed rpt id");
    expect(rp.optflds & IEC_RPT_SEQ, "parsed seq opt");
    if (rp.optflds & IEC_RPT_DATASET)
      expect(strcmp(rp.datset, "DEMOLD0/LLN0$dsMeas") == 0, "parsed report datset mms");
    {
      uint8_t inclb[16];
      uint8_t rsn[64];
      int nb = 0, nm = 0;
      expect(iec_report_inclusion(buf, len, inclb, sizeof(inclb), &nb) == IEC_OK && nb == rp.nmem, "report inclusion");
      expect(iec_report_reason(buf, len, rsn, sizeof(rsn), &nm) == IEC_OK && nm == rp.nmem, "report reason");
    }
    expect(iec_report_encode_mms(m, br, mms, sizeof(mms), &mn) == IEC_OK || mn == 0, "mms maybe empty after pop");
    (void)mn;
  }
  {
    IecRcbInfo ri;
    uint32_t old_opt;
    uint8_t rbuf[1024];
    size_t rlen = 0;
    const char *r0 = "DEMOLD0/GGIO1$ST$Ind1$stVal";
    const char *r1 = "DEMOLD0/GGIO1$MX$AnIn1$mag$f";
    expect(iec_report_enabled(m, ur) == 0, "urcb idle for dataref");
    expect(iec_report_info(m, ur, &ri) == IEC_OK, "urcb info for dataref");
    old_opt = ri.optflds;
    expect(iec_report_set_optflds(m, ur, old_opt | IEC_RPT_DATAREF) == IEC_OK, "urcb dataref opt");
    expect(iec_report_enable(m, ur, 1, 1) == IEC_OK, "enable urcb dataref");
    expect(iec_report_gi(m, ur) == IEC_OK, "gi dataref");
    expect(iec_report_encode(m, ur, rbuf, sizeof(rbuf), &rlen) == IEC_OK, "encode dataref");
    expect(find_pat(rbuf, rlen, (const uint8_t *)r0, strlen(r0)), "report dataRef mms");
    expect(find_pat(rbuf, rlen, (const uint8_t *)r1, strlen(r1)), "report dataRef mx mms");
    expect(!find_pat(rbuf, rlen, (const uint8_t *)"DEMOLD0/GGIO1.Ind1.stVal", 24), "report dataRef not dotted");
    {
      IecRptPdu rp;
      uint8_t data[256];
      size_t dn = 0;
      expect(iec_report_parse(rbuf, rlen, &rp, data, sizeof(data), &dn) == IEC_OK && (rp.optflds & IEC_RPT_DATAREF),
             "parse dataref");
    }
    expect(iec_report_enable(m, ur, 0, 1) == IEC_OK, "disable urcb dataref");
    expect(iec_report_set_optflds(m, ur, old_opt) == IEC_OK, "restore urcb opt");
  }
  check_brcb_pdu(buf, len);
  expect(iec_report_enable(m, ur, 1, 1) == IEC_OK, "enable urcb");
  iec_node_set_bool(n, 0);
  expect(iec_report_encode(m, ur, buf, sizeof(buf), &len) == IEC_OK, "urcb first");
  {
    const uint8_t offv[] = {0x83, 0x82, 0x00, 0x01, 0x00};
    const uint8_t onv[] = {0x83, 0x82, 0x00, 0x01, 0x01};
    expect(find_pat(buf, len, offv, sizeof(offv)), "urcb value 0");
    iec_node_set_bool(n, 1);
    expect(iec_report_encode(m, ur, buf, sizeof(buf), &len) == IEC_OK, "urcb second");
    expect(find_pat(buf, len, onv, sizeof(onv)), "urcb value 1");
    expect(!find_pat(buf, len, offv, sizeof(offv)), "old value not kept");
  }
  iec_model_destroy(m);
}

static int g_frames;
static uint8_t *g_frame;
static size_t g_fcap;
static size_t g_flen;

static void on_assoc(void *user, uint32_t client_id, int connected) {
  (void)user;
  (void)client_id;
  if (connected) g_assoc++;
}

/* 应用侧同期：Check 位置位则拒绝。通讯栈本身不判同期。 */
static int on_ctl_synchro(void *user, const IecCtlCmd *cmd, int *add_cause) {
  (void)user;
  if (cmd && cmd->check_valid && (cmd->check_bits & IEC_CHK_SYNCHRO)) {
    if (add_cause) *add_cause = IEC_CAUSE_BLOCKED_BY_SYNCHROCHECK;
    return -1;
  }
  return 0;
}

/* 测试用的 GOOSE 和采样值接收钩子。 */
static void on_frame(void *user, const uint8_t *frame, size_t len) {
  (void)user;
  g_frames++;
  if (len > g_fcap) {
    uint8_t *p = (uint8_t *)realloc(g_frame, len);
    if (!p) return;
    g_frame = p;
    g_fcap = len;
  }
  if (g_frame && len) {
    memcpy(g_frame, frame, len);
    g_flen = len;
  }
}

/* 检查 GOOSE 重传间隔和采样值往返。 */
static void test_goose_sv(const char *path) {
  IecModel *m = NULL;
  IecNode *n;
  char id[128];
  uint32_t st = 0, sq = 0;
  int val = 0, has = 0;
  uint16_t smp = 99;
  const uint8_t *sample = NULL;
  size_t sl = 0;
  if (load(path, &m) != IEC_OK) return;
  expect(iec_model_scl_edition(m) == IEC_EDITION_2_1, "scl edition 2007B4");
  expect(strcmp(iec_model_edition_name(m), "Ed2.1") == 0, "edition name Ed2.1");
  expect(strcmp(iec_edition_ns(IEC_EDITION_2_1), "IEC 61850-6:2007B4") == 0, "edition ns");
  expect(iec_edition_from_name("Ed2.1") == IEC_EDITION_2_1, "from name Ed2.1");
  expect(iec_edition_from_name("2007B4") == IEC_EDITION_2_1, "from name 2007B4");
  expect(iec_edition_from_scl("2007", "B", "4") == IEC_EDITION_2_1, "from scl 2007B4");
  expect(iec_edition_from_scl("2007", "B", NULL) == IEC_EDITION_2, "from scl 2007B");
  expect(iec_edition_from_scl("2003", "A", NULL) == IEC_EDITION_1, "from scl 2003");
  expect(strcmp(iec_model_scl_ns_version(m), "2007") == 0, "scl ns version");
  expect(strcmp(iec_model_scl_ns_release(m), "4") == 0, "scl ns release");
  expect(strcmp(iec_model_scl_version(m), "1") == 0, "scl header version");
  expect(strcmp(iec_model_header_id(m), "DEMO") == 0, "scl header id");
  expect(strcmp(iec_model_scl_revision(m), "A") == 0, "scl header revision");
  expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK && iec_model_edition(m) == IEC_EDITION_1, "set Ed1");
  expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK && iec_model_edition(m) == IEC_EDITION_2_1, "restore Ed2.1");
  expect(iec_edition_allows(IEC_EDITION_2, IEC_EDITION_2_1) == 0, "Ed2 no SGCB ResvTms");
  expect(iec_edition_allows(IEC_EDITION_2_1, IEC_EDITION_2) != 0, "Ed2.1 has Owner");
  expect(iec_edition_has(IEC_EDITION_1, IEC_FEAT_SIM) == 0, "Ed1 no Sim");
  expect(iec_edition_has(IEC_EDITION_2, IEC_FEAT_SUBMON) != 0, "Ed2 SubMon");
  expect(iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SGCB_RESVTMS) != 0, "Ed2.1 SgcbResvTms");
  expect(strstr(iec_edition_features(IEC_EDITION_2_1), "SgcbResvTms") != NULL, "features list");
  expect(strcmp(iec_edition_feat_name(IEC_FEAT_SIM), "Sim") == 0, "feat name Sim");
  expect(iec_edition_has(IEC_EDITION_2, IEC_FEAT_TEST_MODE) != 0, "Ed2 TestMode");
  expect(iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_GOOSE_FIXED) != 0, "Ed2.1 GooseFixed");
  expect(iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SV_FIXED) != 0, "Ed2.1 SvFixed");
  expect(iec_edition_has(IEC_EDITION_2, IEC_FEAT_GOOSE_FIXED) == 0, "Ed2 no GooseFixed");
  expect(iec_model_edition_has(m, IEC_FEAT_GOOSE_FIXED) != 0, "model has GooseFixed");
  expect(iec_comm_ready() == IEC_OK, "comm ready");
  expect(iec_edition_latest() == IEC_EDITION_2_2, "latest Ed2.2");
  expect(iec_edition_from_name("latest") == IEC_EDITION_LATEST, "from name latest");
  expect(iec_edition_count() == 4, "four named editions");
  expect(iec_edition_at(0) == IEC_EDITION_1 && iec_edition_at(3) == IEC_EDITION_2_2, "edition at");
  expect(strcmp(iec_edition_names(), "Ed1,Ed2,Ed2.1,Ed2.2") == 0, "edition names");
  expect(strcmp(iec_edition_name(iec_edition_at(1)), "Ed2") == 0, "name of Ed2");
  expect(iec_edition_backward_ok() == 0, "not backward compatible");
  expect(iec_edition_mms_superset(IEC_EDITION_2_2, IEC_EDITION_2) != 0, "mms superset");
  expect(iec_edition_wire_compat(IEC_EDITION_2_1, IEC_EDITION_2_2) != 0, "wire 2.1=2.2");
  expect(iec_edition_wire_compat(IEC_EDITION_1, IEC_EDITION_2_1) == 0, "wire ed1!=ed2.1");
  {
    char longv[80], got[80], too[260];
    memset(longv, 'V', 70);
    longv[70] = 0;
    memset(too, 'X', 256);
    too[256] = 0;
    expect(iec_model_set_identify(m, longv, "libiec61850", "1.0") == IEC_OK, "identify vendor 70");
    expect(iec_model_identify(m, got, sizeof(got), NULL, 0, NULL, 0) == IEC_OK && strcmp(got, longv) == 0,
           "identify keeps vendor 70");
    expect(iec_model_set_identify(m, too, NULL, NULL) != IEC_OK, "identify vendor too long");
    expect(iec_model_set_identify(m, "iec61850", "libiec61850", NULL) == IEC_OK, "restore identify");
  }
  {
    char longr[100], gotr[128], toor[260];
    memset(longr, 'R', 90);
    longr[90] = 0;
    memset(toor, 'Y', 256);
    toor[256] = 0;
    expect(iec_model_set_identify(m, NULL, NULL, longr) == IEC_OK, "identify revision 90");
    expect(iec_model_identify(m, NULL, 0, NULL, 0, gotr, sizeof(gotr)) == IEC_OK && strstr(gotr, longr) != NULL,
           "identify keeps revision 90");
    expect(iec_model_set_identify(m, NULL, NULL, toor) != IEC_OK, "identify revision too long");
    expect(iec_model_set_identify(m, NULL, NULL, "1") == IEC_OK, "restore revision");
  }
  {
    char tiny[4];
    expect(iec_model_ln_objects(m, "DEMOLD0", "GGIO1", IEC_LN_DATA, tiny, sizeof(tiny)) != IEC_OK,
           "ln objects dest too small");
    expect(iec_model_dataset_dir(m, "DEMOLD0", "LLN0$dsMeas", tiny, sizeof(tiny)) != IEC_OK,
           "dataset dir dest too small");
  }
  {
    IecServer *srv = iec_server_create(m);
    IecClient *cli = iec_client_create();
    char pw70[80], pwtoo[260];
    memset(pw70, 'P', 70);
    pw70[70] = 0;
    memset(pwtoo, 'Q', 256);
    pwtoo[256] = 0;
    expect(srv && iec_server_set_password(srv, pw70) == IEC_OK, "password 70");
    expect(srv && iec_server_set_password(srv, pwtoo) != IEC_OK, "server password too long");
    expect(cli && iec_client_set_password(cli, pw70) == IEC_OK, "client password 70");
    expect(cli && iec_client_set_password(cli, pwtoo) != IEC_OK, "client password too long");
    {
      char badpw[4];
      badpw[0] = 's';
      badpw[1] = 0x01;
      badpw[2] = 0;
      expect(srv && iec_server_set_password(srv, badpw) != IEC_OK, "server password control");
      expect(cli && iec_client_set_password(cli, badpw) != IEC_OK, "client password control");
    }
    expect(srv && iec_server_set_password(srv, "secret") == IEC_OK, "restore password");
#ifdef _WIN32
    {
      char p300[320], ptoo[IEC_PATH_MAX + 8];
      memset(p300, 'a', 300);
      p300[300] = 0;
      memset(ptoo, 'b', IEC_PATH_MAX);
      ptoo[IEC_PATH_MAX] = 0;
      expect(srv && iec_server_set_tls(srv, p300, p300) == IEC_OK, "tls path 300");
      expect(srv && iec_server_set_tls(srv, ptoo, "k.pem") != IEC_OK, "tls path too long");
    }
#endif
    iec_server_destroy(srv);
    iec_client_destroy(cli);
  }
  {
    IecClient *tmp = iec_client_create();
    IecModel *empty = iec_model_create();
    expect(tmp && iec_client_edition(tmp) == IEC_EDITION_LATEST, "client default latest");
    expect(tmp && strcmp(iec_client_edition_name(tmp), "Ed2.2") == 0, "client default name");
    expect(empty && iec_model_edition(empty) == IEC_EDITION_LATEST, "empty model latest");
    iec_client_destroy(tmp);
    iec_model_destroy(empty);
  }
  expect(iec_edition_has(IEC_EDITION_2, IEC_FEAT_SV_SMPMOD) != 0, "Ed2 SmpMod");
  expect(iec_edition_has(IEC_EDITION_1, IEC_FEAT_SV_SMPMOD) == 0, "Ed1 no SmpMod");
  expect(iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SV_GMID) != 0, "Ed2.1 gmId");
  {
    uint8_t tq[8];
    iec_time_from_unix(1, 0, 0, tq);
    expect(iec_time_accuracy(tq) == 10, "utc acc default");
    expect(iec_time_not_sync(tq) == 0, "utc sync");
    iec_time_set_quality(tq, 1, 0, 1, 24);
    expect(iec_time_accuracy(tq) == 24, "utc acc 24");
    expect(iec_time_not_sync(tq) == 1, "utc unsync");
    expect(iec_time_to_unix(tq) == 1, "utc to unix");
    expect(iec_time_to_unix(NULL) == 0, "utc null");
  }
  expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "tmp Ed1");
  iec_model_set_sim(m, 1);
  expect(iec_model_sim(m) == 1 && iec_model_sim_active(m) == 0, "Ed1 sim not active");
  iec_model_set_sim(m, 0);
  expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "back Ed2.1");
  expect(IEC_ETH_VLAN == 0x8100, "vlan ethertype");
  {
    uint8_t mac[6];
    expect(iec_parse_mac("01-0C-CD-01-00-01", mac) == 0 && mac[0] == 0x01 && mac[5] == 1, "parse mac");
  }
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  iec_goose_set_hook(m, on_frame, NULL);
  expect(IEC_ASN_VISIBLE == 0x1A && IEC_ASN_GRAPHIC == 0x19, "asn string tags");
  expect(IEC_ETH_GOOSE == 0x88B8 && IEC_ETH_SV == 0x88BA, "eth types");
  expect(iec_goose_count(m) == 1, "goose count");
  expect(iec_goose_id(NULL, 0) == NULL, "goose id null");
  expect(iec_goose_id(m, -1) == NULL, "goose id neg");
  expect(iec_goose_id(m, 1) == NULL, "goose id oob");
  expect(iec_goose_id(m, 0) && strcmp(iec_goose_id(m, 0), "DEMO/LLN0.gcb") == 0, "goose id");
  {
    char gitem[64];
    char tiny[4];
    expect(iec_goose_item(NULL, 0, gitem, sizeof(gitem)) == IEC_ERR_ARG, "goose item null");
    expect(iec_goose_item(m, 0, NULL, sizeof(gitem)) == IEC_ERR_ARG, "goose item dst");
    expect(iec_goose_item(m, 0, tiny, sizeof(tiny)) == IEC_ERR_ARG, "goose item tiny");
    expect(iec_goose_item(m, -1, gitem, sizeof(gitem)) == IEC_ERR_ARG, "goose item neg");
    expect(iec_goose_item(m, 1, gitem, sizeof(gitem)) == IEC_ERR_NOT_FOUND, "goose item oob");
    expect(iec_goose_item(m, 0, gitem, sizeof(gitem)) == IEC_OK && strcmp(gitem, "LLN0$GO$gcb") == 0, "goose item");
  }
  expect(iec_goose_datset(NULL, 0) == NULL, "goose datset null");
  expect(iec_goose_datset(m, -1) == NULL, "goose datset neg");
  expect(iec_goose_datset(m, 1) == NULL, "goose datset oob");
  expect(iec_goose_datset(m, 0) && strcmp(iec_goose_datset(m, 0), "dsMeas") == 0, "goose datset");
  expect(iec_goose_conf_rev(NULL, 0) == 0, "goose conf_rev null");
  expect(iec_goose_conf_rev(m, -1) == 0, "goose conf_rev neg");
  expect(iec_goose_conf_rev(m, 1) == 0, "goose conf_rev oob");
  expect(iec_goose_conf_rev(m, 0) == 1, "goose conf_rev");
  expect(iec_goose_enabled(NULL, 0) == 0, "goose enabled null");
  expect(iec_goose_enabled(m, -1) == 0, "goose enabled neg");
  expect(iec_goose_enabled(m, 1) == 0, "goose enabled oob");
  expect(iec_goose_enabled(m, 0) == 1, "goose enabled");
  expect(iec_goose_st_num(NULL, 0) == 0, "goose st null");
  expect(iec_goose_st_num(m, -1) == 0, "goose st neg");
  expect(iec_goose_st_num(m, 1) == 0, "goose st oob");
  expect(iec_goose_sq_num(NULL, 0) == 0, "goose sq null");
  expect(iec_goose_sq_num(m, -1) == 0, "goose sq neg");
  expect(iec_goose_sq_num(m, 1) == 0, "goose sq oob");
  expect(iec_sv_count(m) == 2, "sv count");
  expect(iec_sv_id(NULL, 0) == NULL, "sv id null");
  expect(iec_sv_id(m, -1) == NULL, "sv id neg");
  expect(iec_sv_id(m, 2) == NULL, "sv id oob");
  expect(iec_sv_id(m, 0) && strcmp(iec_sv_id(m, 0), "DEMO/LLN0.svcb") == 0, "sv id 0");
  expect(iec_sv_id(m, 1) && strcmp(iec_sv_id(m, 1), "DEMO/LLN0.usvcb") == 0, "sv id 1");
  {
    char sitem[64];
    char tiny[4];
    expect(iec_sv_item(NULL, 0, sitem, sizeof(sitem)) == IEC_ERR_ARG, "sv item null");
    expect(iec_sv_item(m, 0, NULL, sizeof(sitem)) == IEC_ERR_ARG, "sv item dst");
    expect(iec_sv_item(m, 0, tiny, sizeof(tiny)) == IEC_ERR_ARG, "sv item tiny");
    expect(iec_sv_item(m, -1, sitem, sizeof(sitem)) == IEC_ERR_ARG, "sv item neg");
    expect(iec_sv_item(m, 2, sitem, sizeof(sitem)) == IEC_ERR_NOT_FOUND, "sv item oob");
    expect(iec_sv_item(m, 0, sitem, sizeof(sitem)) == IEC_OK && strcmp(sitem, "LLN0$MS$svcb") == 0, "sv item ms");
    expect(iec_sv_item(m, 1, sitem, sizeof(sitem)) == IEC_OK && strcmp(sitem, "LLN0$US$usvcb") == 0, "sv item us");
  }
  expect(iec_sv_datset(NULL, 0) == NULL, "sv datset null");
  expect(iec_sv_datset(m, -1) == NULL, "sv datset neg");
  expect(iec_sv_datset(m, 2) == NULL, "sv datset oob");
  expect(iec_sv_datset(m, 0) && strcmp(iec_sv_datset(m, 0), "dsMeas") == 0, "sv datset 0");
  expect(iec_sv_datset(m, 1) && strcmp(iec_sv_datset(m, 1), "dsMeas") == 0, "sv datset 1");
  expect(iec_sv_conf_rev(NULL, 0) == 0, "sv conf_rev null");
  expect(iec_sv_conf_rev(m, -1) == 0, "sv conf_rev neg");
  expect(iec_sv_conf_rev(m, 2) == 0, "sv conf_rev oob");
  expect(iec_sv_conf_rev(m, 0) == 1, "sv conf_rev 0");
  expect(iec_sv_conf_rev(m, 1) == 1, "sv conf_rev 1");
  expect(iec_sv_enabled(NULL, 0) == 0, "sv enabled null");
  expect(iec_sv_enabled(m, -1) == 0, "sv enabled neg");
  expect(iec_sv_enabled(m, 2) == 0, "sv enabled oob");
  expect(iec_sv_enabled(m, 0) == 1, "sv enabled 0");
  expect(iec_sv_enabled(m, 1) == 1, "sv enabled 1");
  expect(iec_sv_smp_cnt(NULL, 0) == 0, "sv smp_cnt null");
  expect(iec_sv_smp_cnt(m, -1) == 0, "sv smp_cnt neg");
  expect(iec_sv_smp_cnt(m, 2) == 0, "sv smp_cnt oob");
  expect(iec_sv_smp_cnt(m, 0) == 0, "sv smp_cnt idle");
  expect(iec_sv_smp_rate(NULL, 0) == 0, "sv smp_rate null");
  expect(iec_sv_smp_rate(m, -1) == 0, "sv smp_rate neg");
  expect(iec_sv_smp_rate(m, 2) == 0, "sv smp_rate oob");
  expect(iec_sv_smp_rate(m, 0) == 80, "sv smp_rate 0");
  expect(iec_sv_smp_rate(m, 1) == 80, "sv smp_rate 1");
  expect(iec_sv_smp_mod(NULL, 0) == 0, "sv smp_mod null");
  expect(iec_sv_smp_mod(m, -1) == 0, "sv smp_mod neg");
  expect(iec_sv_smp_mod(m, 2) == 0, "sv smp_mod oob");
  expect(iec_sv_smp_mod(m, 0) == 0, "sv smp_mod 0");
  expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "ed1 for smpmod");
  expect(iec_sv_smp_mod(m, 0) == 0, "ed1 smp_mod absent");
  expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "back ed2.1 smpmod");
  expect(iec_sv_noasdu(NULL, 0) == 0, "sv noasdu null");
  expect(iec_sv_noasdu(m, -1) == 0, "sv noasdu neg");
  expect(iec_sv_noasdu(m, 2) == 0, "sv noasdu oob");
  expect(iec_sv_noasdu(m, 0) == 1, "sv noasdu 0");
  expect(iec_sv_set_92le(m, 0, 1) == IEC_ERR_STATE, "sv 92le locked");
  expect(iec_sv_set_noasdu(m, 0, 2) == IEC_ERR_STATE, "sv noasdu locked");
  expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop 92le");
  {
    uint32_t cr = iec_sv_conf_rev(m, 0);
    expect(iec_sv_set_92le(m, 0, 1) == IEC_OK, "sv 92le set");
    expect(iec_sv_conf_rev(m, 0) == cr + 1, "sv 92le confrev");
    expect(iec_sv_set_92le(m, 0, 0) == IEC_OK, "sv 92le restore");
    expect(iec_sv_conf_rev(m, 0) == cr + 2, "sv 92le confrev restore");
  }
  expect(iec_sv_set_noasdu(m, 0, 2) == IEC_OK, "sv set noasdu");
  expect(iec_sv_noasdu(m, 0) == 2, "sv noasdu 2");
  expect(iec_sv_set_noasdu(m, 0, 1) == IEC_OK, "sv noasdu restore");
  expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena noasdu");
  expect(iec_lcb_count(NULL) == 0, "lcb count null");
  expect(iec_lcb_count(m) == 1, "lcb count");
  expect(iec_lcb_id(NULL, 0) == NULL, "lcb id null");
  expect(iec_lcb_id(m, -1) == NULL, "lcb id neg");
  expect(iec_lcb_id(m, 1) == NULL, "lcb id oob");
  expect(iec_lcb_id(m, 0) && strcmp(iec_lcb_id(m, 0), "LLN0") == 0, "lcb id");
  {
    char litem[64];
    char tiny[4];
    expect(iec_lcb_item(NULL, 0, litem, sizeof(litem)) == IEC_ERR_ARG, "lcb item null");
    expect(iec_lcb_item(m, 0, NULL, sizeof(litem)) == IEC_ERR_ARG, "lcb item dst");
    expect(iec_lcb_item(m, 0, tiny, sizeof(tiny)) == IEC_ERR_ARG, "lcb item tiny");
    expect(iec_lcb_item(m, -1, litem, sizeof(litem)) == IEC_ERR_ARG, "lcb item neg");
    expect(iec_lcb_item(m, 1, litem, sizeof(litem)) == IEC_ERR_NOT_FOUND, "lcb item oob");
    expect(iec_lcb_item(m, 0, litem, sizeof(litem)) == IEC_OK && strcmp(litem, "LLN0$LG$lcb") == 0, "lcb item");
  }
  expect(iec_lcb_datset(NULL, 0) == NULL, "lcb datset null");
  expect(iec_lcb_datset(m, -1) == NULL, "lcb datset neg");
  expect(iec_lcb_datset(m, 1) == NULL, "lcb datset oob");
  expect(iec_lcb_datset(m, 0) && strcmp(iec_lcb_datset(m, 0), "dsMeas") == 0, "lcb datset");
  expect(iec_lcb_enabled(NULL, 0) == 0, "lcb enabled null");
  expect(iec_lcb_enabled(m, -1) == 0, "lcb enabled neg");
  expect(iec_lcb_enabled(m, 1) == 0, "lcb enabled oob");
  expect(iec_lcb_enabled(m, 0) == 1, "lcb enabled");
  expect(iec_lcb_enable(NULL, 0, 0) == IEC_ERR_ARG, "lcb enable null");
  expect(iec_lcb_enable(m, -1, 0) == IEC_ERR_ARG, "lcb enable neg");
  expect(iec_lcb_enable(m, 1, 0) == IEC_ERR_ARG, "lcb enable oob");
  expect(iec_lcb_enable(m, 0, 0) == IEC_OK, "lcb enable off");
  expect(iec_lcb_enabled(m, 0) == 0, "lcb enabled off");
  expect(iec_lcb_id(m, 0) && iec_lcb_id(m, 0)[0], "lcb logref present");
  expect(iec_lcb_enable(m, 0, 1) == IEC_OK, "lcb enable on"); /* 没有 LogRef 时不能打开 */
  expect(iec_lcb_enabled(m, 0) == 1, "lcb enabled on");
  {
    char ritem[64];
    char tiny[4];
    expect(iec_report_item(NULL, 0, ritem, sizeof(ritem)) == IEC_ERR_ARG, "rpt item null");
    expect(iec_report_item(m, 0, NULL, sizeof(ritem)) == IEC_ERR_ARG, "rpt item dst");
    expect(iec_report_item(m, 0, tiny, sizeof(tiny)) == IEC_ERR_ARG, "rpt item tiny");
    expect(iec_report_item(m, -1, ritem, sizeof(ritem)) == IEC_ERR_ARG, "rpt item neg");
    expect(iec_report_item(m, 5, ritem, sizeof(ritem)) == IEC_ERR_NOT_FOUND, "rpt item oob");
    expect(iec_report_item(m, 0, ritem, sizeof(ritem)) == IEC_OK && strcmp(ritem, "LLN0$RP$urcb01") == 0, "rpt item ur");
    expect(iec_report_item(m, 2, ritem, sizeof(ritem)) == IEC_OK && strcmp(ritem, "LLN0$BR$brcb01") == 0, "rpt item br");
    expect(iec_report_item(m, 4, ritem, sizeof(ritem)) == IEC_OK && strcmp(ritem, "LLN0$RP$seg") == 0, "rpt item seg");
  }
  expect(iec_report_datset(NULL, 0) == NULL, "rpt datset null");
  expect(iec_report_datset(m, -1) == NULL, "rpt datset neg");
  expect(iec_report_datset(m, 5) == NULL, "rpt datset oob");
  expect(iec_report_datset(m, 0) && strcmp(iec_report_datset(m, 0), "dsMeas") == 0, "rpt datset");
  expect(iec_report_conf_rev(NULL, 0) == 0, "rpt conf_rev null");
  expect(iec_report_conf_rev(m, -1) == 0, "rpt conf_rev neg");
  expect(iec_report_conf_rev(m, 5) == 0, "rpt conf_rev oob");
  expect(iec_report_conf_rev(m, 0) == 1, "rpt conf_rev 0");
  expect(iec_report_conf_rev(m, 2) == 1, "rpt conf_rev br");
  expect(iec_report_conf_rev(m, 4) == 1, "rpt conf_rev seg");
  expect(iec_report_enabled(NULL, 0) == 0, "rpt enabled null");
  expect(iec_report_enabled(m, -1) == 0, "rpt enabled neg");
  expect(iec_report_enabled(m, 5) == 0, "rpt enabled oob");
  expect(iec_report_enabled(m, 0) == 0, "rpt enabled off");
  expect(iec_report_enable(m, 0, 1, 1) == IEC_OK, "rpt enable on");
  expect(iec_report_enabled(m, 0) == 1, "rpt enabled on");
  expect(iec_report_enable(m, 0, 0, 1) == IEC_OK, "rpt enable off");
  expect(iec_report_enabled(m, 0) == 0, "rpt enabled off2");
  {
    uint32_t cr = iec_report_conf_rev(m, 2);
    int32_t rs = 0;
    expect(iec_report_set_resv_excl(m, 0, 1) == IEC_ERR_STATE, "urcb no excl");
    expect(iec_report_enable(m, 2, 1, 1) == IEC_OK, "br ena excl");
    expect(iec_report_set_resv_excl(m, 2, 1) == IEC_ERR_STATE, "excl locked");
    expect(iec_report_enable(m, 2, 0, 1) == IEC_OK, "br stop excl");
    expect(iec_report_set_resv_excl(m, 2, 1) == IEC_OK, "excl on");
    expect(iec_report_reserved(m, 2, &rs) == IEC_OK && rs == -1, "excl reserved");
    expect(iec_report_conf_rev(m, 2) == cr + 1, "excl confrev");
    expect(iec_report_set_resv_excl(m, 2, 0) == IEC_OK, "excl off");
    expect(iec_report_reserved(m, 2, &rs) == IEC_OK && rs == 0, "excl reserved off");
    expect(iec_report_conf_rev(m, 2) == cr + 2, "excl confrev off");
  }
  {
    IecRcbInfo ri;
    IecGoCbInfo gi;
    IecSvCbInfo si;
    IecLcbInfo lb;
    IecSgCbInfo sg;
    memset(&ri, 0, sizeof(ri));
    memset(&gi, 0, sizeof(gi));
    memset(&si, 0, sizeof(si));
    memset(&lb, 0, sizeof(lb));
    memset(&sg, 0, sizeof(sg));
    expect(iec_report_info(NULL, 0, &ri) == IEC_ERR_ARG, "rpt info null");
    expect(iec_report_info(m, 0, NULL) == IEC_ERR_ARG, "rpt info out");
    expect(iec_report_info(m, -1, &ri) == IEC_ERR_ARG, "rpt info neg");
    expect(iec_report_info(m, 5, &ri) == IEC_ERR_ARG, "rpt info oob");
    expect(iec_report_info(m, 0, &ri) == IEC_OK && !ri.buffered && ri.conf_rev == 1, "rpt info ur");
    expect(ri.trgops == 0x26u, "rpt info trg");
    expect(strstr(ri.datset, "dsMeas") != NULL, "rpt info datset");
    expect(iec_report_info(m, 2, &ri) == IEC_OK && ri.buffered && (ri.optflds & IEC_RPT_ENTRYID), "rpt info br");
    expect(iec_goose_info(NULL, 0, &gi) == IEC_ERR_ARG, "goose info null");
    expect(iec_goose_info(m, 1, &gi) == IEC_ERR_ARG, "goose info oob");
    expect(iec_goose_info(m, 0, &gi) == IEC_OK && gi.enabled && gi.min_ms == 10 && gi.max_ms == 1000, "goose info");
    expect(gi.fixed_offs != 0 && strstr(gi.go_cb_ref, "$GO$") != NULL, "goose info ref");
    expect(strcmp(gi.datset, "DEMOLD0/LLN0$dsMeas") == 0, "goose info datset mms");
    expect(sizeof(gi.go_cb_ref) == IEC_OBJREF_MAX && sizeof(ri.datset) == IEC_OBJREF_MAX, "cb ref width");
    expect(gi.mac[0] == 0x01 && gi.mac[1] == 0x0c && gi.mac[2] == 0xcd && gi.mac[3] == 0x01, "goose info mac");
    expect(iec_sv_info(NULL, 0, &si) == IEC_ERR_ARG, "sv info null");
    expect(iec_sv_info(m, 2, &si) == IEC_ERR_ARG, "sv info oob");
    expect(iec_sv_info(m, 0, &si) == IEC_OK && si.enabled && si.smp_rate == 80 && si.noasdu == 1, "sv info");
    expect(si.smp_mod == 0 && si.resv == 0 && si.fixed_offs != 0, "sv info msvcb");
    expect(strcmp(si.datset, "DEMOLD0/LLN0$dsMeas") == 0, "sv info datset mms");
    expect(strstr(si.sv_cb_ref, "$MS$") != NULL, "sv info ref");
    expect(si.mac[0] == 0x01 && si.mac[1] == 0x0c && si.mac[2] == 0xcd && si.mac[3] == 0x04, "sv info mac");
    expect(iec_sv_info(m, 1, &si) == IEC_OK && strstr(si.sv_id, "usvcb") != NULL && si.resv == 0, "sv info us");
    expect(iec_lcb_info(NULL, 0, &lb) == IEC_ERR_ARG, "lcb info null");
    expect(iec_lcb_info(m, 1, &lb) == IEC_ERR_ARG, "lcb info oob");
    expect(iec_lcb_info(m, 0, &lb) == IEC_OK && lb.enabled && lb.trgops == 0x26u && lb.optflds == 1u,
           "lcb info");
    expect(strcmp(lb.datset, "DEMOLD0/LLN0$dsMeas") == 0 && strcmp(lb.log_ref, "DEMOLD0/LLN0") == 0, "lcb info names");
    expect(iec_sgcb_info(NULL, &sg) == IEC_ERR_ARG, "sgcb info null");
    expect(iec_sgcb_info(m, NULL) == IEC_ERR_ARG, "sgcb info out");
    expect(iec_sgcb_info(m, &sg) == IEC_OK && sg.num == 2 && sg.act == 1, "sgcb info");
    expect(sg.cnf_edit == 0, "sgcb cnf");
    expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "ed1 for cb info");
    expect(iec_goose_info(m, 0, &gi) == IEC_OK && gi.nds_com == 0 && gi.go_cb_ref[0] == 0 && gi.fixed_offs == 0,
           "ed1 goose info");
    expect(iec_sv_info(m, 0, &si) == IEC_OK && si.smp_mod == 0 && si.fixed_offs == 0 && si.sv_cb_ref[0] == 0, "ed1 sv info");
    expect(iec_report_info(m, 2, &ri) == IEC_OK && ri.resv_tms == 0 && ri.owner_n == 0, "ed1 rcb info");
    expect(iec_sgcb_info(m, &sg) == IEC_OK && sg.resv_tms == 0, "ed1 sgcb info");
    expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "back ed2.1 cb info");
  }
  {
    IecRcbInfo ri;
    IecGoCbInfo gi;
    IecSvCbInfo si;
    IecLcbInfo lb;
    int32_t rv = 0;
    int on = 0;
    char old_id[160];
    uint32_t old_opt, old_trg, old_buf, old_intg, old_min, old_max, old_rate;
    uint16_t old_mod;
    uint8_t old_syn;
    memset(&ri, 0, sizeof(ri));
    memset(&gi, 0, sizeof(gi));
    memset(&si, 0, sizeof(si));
    memset(&lb, 0, sizeof(lb));
    expect(iec_report_info(m, 0, &ri) == IEC_OK, "rpt set prep");
    old_opt = ri.optflds;
    old_trg = ri.trgops;
    old_buf = ri.buf_tm;
    old_intg = ri.intg_pd;
    snprintf(old_id, sizeof(old_id), "%s", iec_report_id(m, 0) ? iec_report_id(m, 0) : "");
    expect(iec_report_set_optflds(NULL, 0, old_opt) == IEC_ERR_ARG, "rpt opt null");
    expect(iec_report_set_optflds(m, 5, old_opt) == IEC_ERR_ARG, "rpt opt oob");
    expect(iec_report_set_optflds(m, 0, old_opt | IEC_RPT_SEQ) == IEC_OK, "rpt set opt");
    expect(iec_report_info(m, 0, &ri) == IEC_OK && (ri.optflds & IEC_RPT_SEQ), "rpt opt after");
    expect(iec_report_set_trgops(m, 0, 0x16u) == IEC_OK, "rpt set trg");
    expect(iec_report_set_trgops(m, 0, 0x06u) == IEC_OK, "rpt trg no gi");
    expect(iec_report_enable(m, 0, 1, 1) == IEC_OK, "rpt ena gi test");
    expect(iec_report_gi(m, 0) != IEC_OK, "gi without trg");
    expect(iec_report_enable(m, 0, 0, 1) == IEC_OK, "rpt dis gi trg");
    expect(iec_report_set_trgops(m, 0, 0x26u) == IEC_OK, "rpt trg gi on");
    expect(iec_report_enable(m, 0, 1, 1) == IEC_OK, "rpt ena gi on");
    expect(iec_report_gi(m, 0) == IEC_OK, "gi with trg");
    expect(iec_report_enable(m, 0, 0, 1) == IEC_OK, "rpt dis after gi");
    expect(iec_report_set_trgops(m, 0, 0x16u) == IEC_OK, "rpt trg restore gi test");
    expect(iec_report_info(m, 0, &ri) == IEC_OK && ri.trgops == 0x16u, "rpt trg after");
    expect(iec_report_set_buftm(m, 0, 50) == IEC_OK, "rpt set buftm");
    expect(iec_report_set_intgpd(m, 0, 2000) == IEC_OK, "rpt set intgpd");
    expect(iec_report_info(m, 0, &ri) == IEC_OK && ri.buf_tm == 50 && ri.intg_pd == 2000, "rpt tm after");
    expect(iec_report_set_rptid(m, 0, "") == IEC_ERR_ARG, "rpt id empty");
    expect(iec_report_set_rptid(m, 0, "urcbSet") == IEC_OK, "rpt set id");
    expect(iec_report_id(m, 0) && strcmp(iec_report_id(m, 0), "urcbSet") == 0, "rpt id after");
    expect(iec_report_set_datset(m, 0, "nope") == IEC_ERR_NOT_FOUND, "rpt ds miss");
    expect(iec_report_set_datset(m, 0, "dsMeas") == IEC_OK, "rpt set ds");
    expect(iec_report_enable(m, 0, 1, 1) == IEC_OK, "rpt lock on");
    expect(iec_report_set_buftm(m, 0, 1) == IEC_ERR_STATE, "rpt tm locked");
    expect(iec_report_enable(m, 0, 0, 1) == IEC_OK, "rpt lock off");
    expect(iec_report_set_optflds(m, 0, 0x01u) == IEC_ERR_ARG, "rpt opt reserved");
    expect(iec_report_set_trgops(m, 0, 0x01u) == IEC_ERR_ARG, "rpt trg reserved");
    expect(iec_report_set_rptid(m, 0, "\x01id") == IEC_ERR_ARG, "rpt id charset");
    {
      char id130[131];
      memset(id130, 'R', 130);
      id130[130] = 0;
      expect(iec_report_set_rptid(m, 0, id130) == IEC_ERR_ARG, "rpt id 130");
    }
    expect(iec_report_id(m, 1) && iec_report_set_rptid(m, 0, iec_report_id(m, 1)) == IEC_ERR_ARG, "rpt id dup");
    expect(iec_report_set_optflds(m, 0, old_opt) == IEC_OK, "rpt opt restore");
    expect(iec_report_set_trgops(m, 0, old_trg) == IEC_OK, "rpt trg restore");
    expect(iec_report_set_buftm(m, 0, old_buf) == IEC_OK, "rpt buftm restore");
    expect(iec_report_set_intgpd(m, 0, old_intg) == IEC_OK, "rpt intgpd restore");
    expect(old_id[0] && iec_report_set_rptid(m, 0, old_id) == IEC_OK, "rpt id restore");
    expect(iec_report_reserved(NULL, 0, &rv) == IEC_ERR_ARG, "rpt resv null");
    expect(iec_report_reserve(m, 0, 1, 7) == IEC_OK, "rpt ur resv");
    expect(iec_report_reserved(m, 0, &rv) == IEC_OK && rv == 1, "rpt ur reserved");
    expect(iec_report_reserve(m, 0, 0, 7) == IEC_OK, "rpt ur release");
    expect(iec_report_reserved(m, 0, &rv) == IEC_OK && rv == 0, "rpt ur released");
    expect(iec_report_reserve(m, 2, 5, 7) == IEC_OK, "rpt br resv");
    expect(iec_report_reserve(m, 2, 4294968, 7) == IEC_ERR_ARG, "rpt br resv range");
    expect(iec_report_reserved(m, 2, &rv) == IEC_OK && rv >= 1, "rpt br reserved");
    expect(iec_report_enable(m, 2, 1, 7) == IEC_OK, "rpt br ena while resv");
    expect(iec_report_enable(m, 2, 0, 7) == IEC_OK, "rpt br dis keep resv");
    expect(iec_report_reserved(m, 2, &rv) == IEC_OK && rv >= 1, "rpt br reserved after dis");
    expect(iec_report_reserve(m, 2, 0, 7) == IEC_OK, "rpt br release");
    expect(iec_goose_info(m, 0, &gi) == IEC_OK, "goose set prep");
    old_min = gi.min_ms;
    old_max = gi.max_ms;
    snprintf(old_id, sizeof(old_id), "%s", iec_goose_id(m, 0) ? iec_goose_id(m, 0) : "");
    expect(iec_goose_set_min_ms(m, 0, 20) == IEC_ERR_STATE, "goose min locked");
    expect(iec_goose_enable(m, 0, 0) == IEC_OK, "goose stop set");
    expect(iec_goose_set_min_ms(m, 0, 20) == IEC_OK, "goose set min");
    expect(iec_goose_set_max_ms(m, 0, 2000) == IEC_OK, "goose set max");
    expect(iec_goose_info(m, 0, &gi) == IEC_OK && gi.min_ms == 20 && gi.max_ms == 2000, "goose tm after");
    expect(iec_goose_set_id(m, 0, "") == IEC_ERR_ARG, "goose id empty");
    expect(iec_goose_set_id(m, 0, "\x01go") == IEC_ERR_ARG, "goose id charset");
    expect(iec_goose_set_id(m, 0, "goidSet") == IEC_OK, "goose set id");
    expect(iec_goose_id(m, 0) && strcmp(iec_goose_id(m, 0), "goidSet") == 0, "goose id after");
    expect(iec_goose_set_datset(m, 0, "nope") == IEC_ERR_NOT_FOUND, "goose ds miss");
    expect(iec_goose_set_datset(m, 0, "dsMeas") == IEC_OK, "goose set ds");
    expect(iec_goose_set_min_ms(m, 0, old_min) == IEC_OK, "goose min restore");
    expect(iec_goose_set_max_ms(m, 0, old_max) == IEC_OK, "goose max restore");
    expect(old_id[0] && iec_goose_set_id(m, 0, old_id) == IEC_OK, "goose id restore");
    expect(iec_goose_enable(m, 0, 1) == IEC_OK, "goose enable restore");
    expect(iec_sv_info(m, 0, &si) == IEC_OK, "sv set prep");
    old_rate = si.smp_rate;
    old_mod = si.smp_mod;
    old_syn = si.smp_synch;
    snprintf(old_id, sizeof(old_id), "%s", iec_sv_id(m, 0) ? iec_sv_id(m, 0) : "");
    expect(iec_sv_set_smp_rate(m, 0, 4000) == IEC_ERR_STATE, "sv rate locked");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop set");
    expect(iec_sv_set_smp_rate(m, 0, 4000) == IEC_OK, "sv set rate");
    expect(iec_sv_set_smp_rate(m, 0, 65536u) != IEC_OK, "sv rate range");
    expect(iec_sv_smp_rate(m, 0) == 4000, "sv rate after");
    expect(iec_sv_set_smp_mod(m, 0, 1) == IEC_OK, "sv set mod");
    expect(iec_sv_smp_mod(m, 0) == 1, "sv mod after");
    expect(iec_sv_set_smp_synch(m, 0, 2) == IEC_OK, "sv set syn");
    expect(iec_sv_info(m, 0, &si) == IEC_OK && si.smp_synch == 2, "sv syn after");
    expect(iec_sv_set_smp_synch(m, 0, 3) != IEC_OK, "sv syn range");
    expect(iec_sv_set_smp_mod(m, 0, 3) != IEC_OK, "sv mod range");
    expect(iec_sv_set_id(m, 0, "") == IEC_ERR_ARG, "sv id empty");
    expect(iec_sv_set_id(m, 0, "\x01sv") == IEC_ERR_ARG, "sv id charset");
    expect(iec_sv_set_id(m, 0, "svidSet") == IEC_OK, "sv set id");
    expect(iec_sv_id(m, 1) && iec_sv_set_id(m, 0, iec_sv_id(m, 1)) == IEC_ERR_ARG, "sv id dup");
    expect(iec_sv_id(m, 0) && strcmp(iec_sv_id(m, 0), "svidSet") == 0, "sv id after");
    expect(iec_sv_set_datset(m, 0, "nope") == IEC_ERR_NOT_FOUND, "sv ds miss");
    expect(iec_sv_set_datset(m, 0, "dsMeas") == IEC_OK, "sv set ds");
    expect(iec_sv_set_smp_rate(m, 0, old_rate) == IEC_OK, "sv rate restore");
    expect(iec_sv_set_smp_mod(m, 0, old_mod) == IEC_OK, "sv mod restore");
    expect(iec_sv_set_smp_synch(m, 0, old_syn) == IEC_OK, "sv syn restore");
    expect(old_id[0] && iec_sv_set_id(m, 0, old_id) == IEC_OK, "sv id restore");
    expect(iec_sv_reserve(m, 0, 1, 3) == IEC_ERR_STATE, "sv msvcb resv");
    expect(iec_sv_reserved(m, 0, &on) == IEC_OK && on == 0, "sv msvcb reserved");
    expect(iec_sv_reserve(m, 1, 1, 3) == IEC_OK, "sv us resv");
    expect(iec_sv_reserved(m, 1, &on) == IEC_OK && on == 1, "sv us reserved");
    expect(iec_sv_enable(m, 1, 0) == IEC_OK, "sv us stop");
    expect(iec_sv_reserve(m, 1, 0, 3) == IEC_OK, "sv us release");
    expect(iec_sv_enable(m, 1, 1) == IEC_OK, "sv us enable");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv enable restore");
    expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "ed1 for sv mod");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop ed1");
    expect(iec_sv_set_smp_mod(m, 0, 1) == IEC_ERR_STATE, "ed1 sv mod");
    expect(iec_report_reserve(m, 2, 5, 1) == IEC_ERR_STATE, "ed1 br resv");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ed1 restore");
    expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "back ed2.1 cb set");
    expect(iec_lcb_info(m, 0, &lb) == IEC_OK, "lcb set prep");
    old_trg = lb.trgops;
    old_intg = lb.intg_pd;
    old_buf = lb.buf_tm;
    old_opt = lb.optflds;
    snprintf(old_id, sizeof(old_id), "%s", iec_lcb_id(m, 0) ? iec_lcb_id(m, 0) : "");
    expect(iec_lcb_set_intgpd(m, 0, 3000) == IEC_ERR_STATE, "lcb intg locked");
    expect(iec_lcb_enable(m, 0, 0) == IEC_OK, "lcb stop set");
    expect(iec_lcb_set_trgops(m, 0, 0x06u) == IEC_OK, "lcb trg no period");
    expect(iec_lcb_set_intgpd(m, 0, 3000) == IEC_OK, "lcb set intg");
    expect(iec_lcb_enable(m, 0, 1) == IEC_OK, "lcb ena intg");
    {
      int before = iec_log_count(m, "LLN0");
      iec_runtime_tick(m, 1000);
      iec_runtime_tick(m, 1000 + 4000);
      expect(iec_log_count(m, "LLN0") == before, "lcb intg without period");
      expect(iec_lcb_enable(m, 0, 0) == IEC_OK, "lcb stop period");
      expect(iec_lcb_set_trgops(m, 0, 0x16u) == IEC_OK, "lcb set trg");
      expect(iec_lcb_enable(m, 0, 1) == IEC_OK, "lcb ena period");
      iec_runtime_tick(m, 20000);
      iec_runtime_tick(m, 20000 + 4000);
      expect(iec_log_count(m, "LLN0") > before, "lcb intg with period");
      expect(iec_lcb_enable(m, 0, 0) == IEC_OK, "lcb stop after intg");
    }
    expect(iec_lcb_set_buftm(m, 0, 40) == IEC_OK, "lcb set buftm");
    expect(iec_lcb_set_optflds(m, 0, 0x0fu) == IEC_OK, "lcb set opt");
    expect(iec_lcb_set_logref(m, 0, "") == IEC_ERR_ARG, "lcb ref empty");
    expect(iec_lcb_set_logref(m, 0, "\x01lg") == IEC_ERR_ARG, "lcb ref charset");
    expect(iec_lcb_set_trgops(m, 0, 0x01u) == IEC_ERR_ARG, "lcb trg reserved");
    expect(iec_lcb_set_optflds(m, 0, 0x100u) == IEC_ERR_ARG, "lcb opt 9 bits");
    expect(iec_lcb_set_logref(m, 0, "LLN0$LG$x") == IEC_OK, "lcb set ref");
    expect(iec_lcb_set_datset(m, 0, "nope") == IEC_ERR_NOT_FOUND, "lcb ds miss");
    expect(iec_lcb_set_datset(m, 0, "dsMeas") == IEC_OK, "lcb set ds");
    expect(iec_lcb_info(m, 0, &lb) == IEC_OK && lb.trgops == 0x16u && lb.intg_pd == 3000, "lcb after");
    expect(iec_lcb_set_trgops(m, 0, old_trg) == IEC_OK, "lcb trg restore");
    expect(iec_lcb_set_intgpd(m, 0, old_intg) == IEC_OK, "lcb intg restore");
    expect(iec_lcb_set_buftm(m, 0, old_buf) == IEC_OK, "lcb buftm restore");
    expect(iec_lcb_set_optflds(m, 0, old_opt) == IEC_OK, "lcb opt restore");
    expect(old_id[0] && iec_lcb_set_logref(m, 0, old_id) == IEC_OK, "lcb ref restore");
    expect(iec_lcb_enable(m, 0, 1) == IEC_OK, "lcb enable restore");
  }
  {
    uint8_t mac[6];
    uint8_t prio = 0;
    uint16_t vlan = 0, appid = 0;
    expect(iec_goose_phyaddr(NULL, 0, mac, NULL, NULL, NULL) == IEC_ERR_ARG, "goose phy null");
    expect(iec_goose_phyaddr(m, 0, mac, &prio, &vlan, &appid) == IEC_OK, "goose phy get");
    expect(mac[0] == 0x01 && mac[5] == 0x10 && prio == 4 && vlan == 1 && appid == 0x1001, "goose phy scl");
    expect(iec_goose_set_phyaddr(m, 0, mac, 8, vlan, appid) == IEC_ERR_ARG, "goose phy prio");
    expect(iec_goose_set_phyaddr(m, 0, mac, prio, 4096, appid) == IEC_ERR_ARG, "goose phy vlan");
    expect(iec_goose_set_phyaddr(m, 0, mac, prio, vlan, 0x1002) == IEC_ERR_STATE, "goose phy locked");
    expect(iec_goose_enable(m, 0, 0) == IEC_OK, "goose stop phy");
    {
      uint32_t cr = iec_goose_conf_rev(m, 0);
      uint16_t outer = 0;
      expect(iec_goose_set_qinq(m, 0, 4096) == IEC_ERR_ARG, "goose qinq range");
      expect(iec_goose_set_qinq(m, 0, 100) == IEC_OK, "goose qinq set");
      expect(iec_goose_qinq(m, 0, &outer) == IEC_OK && outer == 100, "goose qinq 100");
      expect(iec_goose_conf_rev(m, 0) == cr + 1, "goose qinq confrev");
      expect(iec_goose_set_qinq(m, 0, 0) == IEC_OK, "goose qinq restore");
      expect(iec_goose_conf_rev(m, 0) == cr + 2, "goose qinq confrev restore");
    }
    expect(iec_goose_set_phyaddr(m, 0, mac, prio, vlan, 0x4001) == IEC_ERR_ARG, "goose appid dup sv");
    expect(iec_goose_set_phyaddr(m, 0, mac, prio, vlan, 0x4000) == IEC_ERR_ARG, "goose appid range");
    expect(iec_goose_set_phyaddr(m, 0, mac, prio, vlan, 0x8000) == IEC_ERR_ARG, "goose appid high");
    {
      uint8_t svmac[6];
      uint8_t sp = 0;
      uint16_t svlan = 0, sapp = 0;
      expect(iec_sv_phyaddr(m, 0, svmac, &sp, &svlan, &sapp) == IEC_OK, "sv phy for goose dup mac");
      expect(iec_goose_set_phyaddr(m, 0, svmac, prio, vlan, appid) == IEC_ERR_ARG, "goose dest mac dup sv");
    }
    expect(iec_goose_set_phyaddr(m, 0, mac, 7, 4095, 0x1002) == IEC_OK, "goose phy set");
    expect(iec_goose_phyaddr(m, 0, mac, &prio, &vlan, &appid) == IEC_OK && appid == 0x1002 && prio == 7 && vlan == 4095,
           "goose phy after");
    expect(iec_goose_set_phyaddr(m, 0, mac, 4, 1, 0x1001) == IEC_OK, "goose phy restore");
    expect(iec_sv_phyaddr(NULL, 0, mac, NULL, NULL, NULL) == IEC_ERR_ARG, "sv phy null");
    expect(iec_sv_phyaddr(m, 0, mac, &prio, &vlan, &appid) == IEC_OK, "sv phy get");
    expect(mac[0] == 0x01 && mac[5] == 0x10 && prio == 4 && vlan == 1 && appid == 0x4001, "sv phy scl");
    expect(iec_sv_set_phyaddr(m, 0, mac, 8, vlan, appid) == IEC_ERR_ARG, "sv phy prio");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, 4096, appid) == IEC_ERR_ARG, "sv phy vlan");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, vlan, 0x4002) == IEC_ERR_STATE, "sv phy locked");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop phy");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, vlan, 0x1001) == IEC_ERR_ARG, "sv appid dup goose");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, vlan, 0x3FFF) == IEC_ERR_ARG, "sv appid range");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, vlan, 0x8000) == IEC_ERR_ARG, "sv appid high");
    expect(iec_sv_set_phyaddr(m, 0, mac, prio, vlan, 0x4000) == IEC_ERR_ARG, "sv appid dup usv");
    expect(iec_sv_set_phyaddr(m, 0, mac, 7, 4095, 0x4002) == IEC_OK, "sv phy set");
    expect(iec_sv_phyaddr(m, 0, mac, &prio, &vlan, &appid) == IEC_OK && appid == 0x4002 && prio == 7 && vlan == 4095,
           "sv phy after");
    expect(iec_sv_set_phyaddr(m, 0, mac, 4, 1, 0x4001) == IEC_OK, "sv phy restore");
  }
  expect(iec_goose_enable(m, 0, 1) == IEC_OK, "goose enable");
  expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv enable");
  g_frames = 0;
  iec_node_set_bool(n, 1);
  iec_goose_tick(m, 24000); /* 前面 runtime_tick 已到 24000，单调时间不能回退 */
  expect(g_frames == 1, "goose sent on change");
  expect(iec_goose_decode(g_frame, g_flen, id, sizeof(id), &st, &sq, &val, &has) == IEC_OK, "goose decode");
  expect(has == 1 && val == 1, "goose bool");
  expect(find_pat(g_frame, g_flen, (const uint8_t *)"DEMOLD0/LLN0$dsMeas", 19), "goose datSet mms");
  expect(g_flen > 1 && iec_goose_decode(g_frame, g_flen - 1, id, sizeof(id), &st, &sq, &val, &has) == IEC_ERR_PARSE,
         "goose truncated");
  {
    uint8_t extra[2048];
    size_t el = 0;
    expect(frame_append_empty(g_frame, g_flen, 0x88, 0xB8, 0x61, 0x8D, extra, sizeof(extra), &el) == 0 &&
               iec_goose_decode(extra, el, id, sizeof(id), &st, &sq, &val, &has) != IEC_OK,
           "goose unknown tag");
  }
  {
    uint8_t extra[2048];
    size_t i;
    int hit = 0;
    expect(g_flen > 2 && g_flen <= sizeof(extra), "goose frame cap");
    memcpy(extra, g_frame, g_flen);
    for (i = 0; i + 2 < g_flen; i++) {
      if (extra[i] == IEC_GOOSE_GOCBREF && extra[i + 1] > 0 && extra[i + 1] < 128 && extra[i + 2] >= 0x20) {
        extra[i + 2] = 0x01;
        hit = 1;
        break;
      }
    }
    expect(hit && iec_goose_decode(extra, g_flen, id, sizeof(id), &st, &sq, &val, &has) != IEC_OK,
           "goose gocbref control");
  }
  expect(iec_goose_fixed(m, 0) != 0, "Ed2.1 goose fixed");
  {
    const uint8_t st4[] = {0x85, 0x82, 0x00, 0x04};
    expect(find_pat(g_frame, g_flen, st4, sizeof(st4)), "stNum 4-byte");
  }
  expect(iec_goose_set_fixed(m, 0, 0) == IEC_ERR_STATE, "goose fixed locked");
  expect(iec_goose_enable(m, 0, 0) == IEC_OK, "goose stop fixed");
  expect(iec_goose_set_fixed(m, 0, 0) == IEC_OK && iec_goose_fixed(m, 0) == 0, "force compact");
  expect(iec_goose_set_fixed(m, 0, -1) == IEC_OK && iec_goose_fixed(m, 0) != 0, "auto fixed");
  expect(iec_goose_enable(m, 0, 1) == IEC_OK, "goose ena fixed");
  {
    IecNode *dst = iec_model_find(m, "DEMOLD0/GGIO1.Ind2.stVal");
    int v2 = 1;
    expect(g_flen > 0, "goose frame after re-enable"); /* 定长切换后 ConfRev 已变，要用新帧 */
    expect(dst && iec_node_set_bool(dst, 0) == IEC_OK, "clear Ind2");
    expect(iec_goose_apply(m, g_frame, g_flen) == IEC_OK, "goose apply");
    expect(iec_node_get_bool(dst, &v2) == IEC_OK && v2 == 1, "extref from goose");
    expect(iec_goose_live(m, 0) == 1, "goose live after apply");
    {
      IecNode *gref = iec_model_find(m, "DEMOLD0/LGOS1.GoCBRef.setSrcRef");
      IecNode *stn = iec_model_find(m, "DEMOLD0/LGOS1.St.stVal");
      int live = 0;
      expect(gref && iec_node_set_vis(gref, "DEMOLD0/LLN0$GO$gcb") == IEC_OK, "lgos gocbref");
      iec_watch_refresh(m);
      expect(stn && iec_node_get_bool(stn, &live) == IEC_OK && live == 1, "lgos St after goose");
    }
  }
  expect(memmem_id(g_frame, g_flen, "$GO$"), "gocbRef");
  {
    uint8_t ad[256];
    size_t an = 0;
    const uint8_t onv[] = {0x83, 0x82, 0x00, 0x01, 0x01};
    expect(iec_goose_alldata(g_frame, g_flen, ad, sizeof(ad), &an) == IEC_OK && an > 0, "goose alldata");
    expect(find_pat(ad, an, onv, sizeof(onv)), "alldata bool");
    {
      uint8_t badg[2048];
      size_t i;
      int hit = 0;
      expect(g_flen > 0 && g_flen <= sizeof(badg), "goose frame cap");
      memcpy(badg, g_frame, g_flen);
      for (i = 0; i + sizeof(onv) <= g_flen; i++) {
        if (memcmp(badg + i, onv, sizeof(onv)) == 0) {
          badg[i] = 0x81; /* allData 成员必须是 MMS Data */
          hit = 1;
          break;
        }
      }
      expect(hit && iec_goose_decode(badg, g_flen, id, sizeof(id), &st, &sq, &val, &has) != IEC_OK,
             "goose alldata data tag");
    }
  }
  expect(st == 2 && sq == 0, "stNum sqNum"); /* GoEna 先发 stNum=1，变位后再加一 */
  expect(iec_goose_st_num(m, 0) == st, "goose st_num");
  expect(iec_goose_sq_num(m, 0) == sq, "goose sq_num");
  expect(g_flen >= 4 && g_frame[0] == 0x01 && g_frame[1] == 0x0c && g_frame[2] == 0xcd && g_frame[3] == 0x01,
         "goose mac");
  {
    int before = g_frames;
    iec_goose_tick(m, 24001);
    expect(g_frames == before, "no retransmit before interval");
    iec_goose_tick(m, 24020);
    expect(g_frames == before + 1, "retransmit");
  }
  iec_model_set_sim(m, 1);
  {
    IecNode *simn = iec_model_find(m, "DEMOLD0/LLN0.Sim.stVal");
    int sv = 0;
    expect(iec_model_sim_active(m) == 1, "sim active Ed2.1");
    expect(simn && iec_node_get_bool(simn, &sv) == IEC_OK && sv == 1, "Sim leaf");
  }
  iec_goose_tick(m, 25000);
  expect(g_frames >= 3 && g_flen > 22 && (g_frame[22] & 0x01), "goose sim");
  {
    IecNode *dst = iec_model_find(m, "DEMOLD0/GGIO1.Ind2.stVal");
    int v2 = 1;
    expect(dst && iec_node_set_bool(dst, 0) == IEC_OK, "clear Ind2 before sim drop");
    iec_model_set_sim(m, 0);
    expect(iec_goose_apply(m, g_frame, g_flen) == IEC_OK, "apply sim frame while not sim");
    expect(iec_node_get_bool(dst, &v2) == IEC_OK && v2 == 0, "goose sim filtered");
  }
  iec_model_set_sim(m, 0);
  iec_sv_set_hook(m, on_frame, NULL);
  g_frames = 0;
  n = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
  iec_node_set_float(n, 1.0f);
  expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish");
  expect(iec_sv_decode(g_frame, g_flen, id, sizeof(id), &smp, &sample, &sl) == IEC_OK, "sv decode");
  expect(g_flen > 1 && iec_sv_decode(g_frame, g_flen - 1, id, sizeof(id), &smp, &sample, &sl) == IEC_ERR_PARSE,
         "sv truncated");
  {
    uint8_t extra[2048];
    size_t el = 0;
    expect(frame_append_empty(g_frame, g_flen, 0x88, 0xBA, 0x60, 0xA3, extra, sizeof(extra), &el) == 0 &&
               iec_sv_decode(extra, el, id, sizeof(id), &smp, &sample, &sl) != IEC_OK,
           "sv unknown tag");
  }
  {
    uint8_t extra[2048];
    size_t i;
    int hit = 0;
    expect(g_flen > 2 && g_flen <= sizeof(extra), "sv frame cap");
    memcpy(extra, g_frame, g_flen);
    for (i = 0; i + 2 < g_flen; i++) {
      if (extra[i] == IEC_SV_SVID && extra[i + 1] > 0 && extra[i + 1] < 128 && extra[i + 2] >= 0x20) {
        extra[i + 2] = 0x01;
        hit = 1;
        break;
      }
    }
    expect(hit && iec_sv_decode(extra, g_flen, id, sizeof(id), &smp, &sample, &sl) != IEC_OK, "sv svid control");
  }
  expect(iec_sv_smp_cnt(m, 0) == (int)smp + iec_sv_noasdu(m, 0), "sv smp_cnt after publish");
  expect(iec_sv_fixed(m, 0) != 0, "Ed2.1 sv fixed");
  expect(iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SV_FIXED) != 0, "feat SvFixed");
  {
    const uint8_t cnt2[] = {0x82, 0x82, 0x00, 0x02};
    expect(find_pat(g_frame, g_flen, cnt2, sizeof(cnt2)), "smpCnt 2-byte");
  }
  {
    IecSvAsdu as[4];
    int na = 0;
    expect(iec_sv_decode_n(g_frame, g_flen, as, 4, &na) == IEC_OK && na == 1, "sv one asdu");
    expect(as[0].has_rate && as[0].smp_rate == 80, "sv asdu smpRate");
    expect(as[0].has_mod, "sv asdu smpMod");
    {
      const uint8_t gm[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
      uint8_t got[8];
      IecSvAsdu asg[4];
      int ng = 0;
      expect(iec_sv_set_gmid(m, 0, gm) == IEC_ERR_STATE, "sv gmid locked");
      expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop gmid");
      expect(iec_sv_set_gmid(m, 0, gm) == IEC_OK, "sv set gmid");
      expect(iec_sv_gmid(m, 0, got) == IEC_OK && memcmp(got, gm, 8) == 0, "sv get gmid");
      expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena gmid");
      expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish gmid");
      expect(iec_sv_decode_n(g_frame, g_flen, asg, 4, &ng) == IEC_OK && ng == 1, "sv gmid asdu");
      expect(asg[0].has_gm && memcmp(asg[0].gm_id, gm, 8) == 0, "sv asdu gmIdentity");
      expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop gmid clear");
      expect(iec_sv_set_gmid(m, 0, NULL) == IEC_OK, "sv clear gmid");
      expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena gmid clear");
      expect(iec_sv_gmid(m, 0, got) != IEC_OK, "sv gmid empty");
    }
    {
      IecSvAsdu as1[4];
      int n1 = 0;
      const uint8_t gm[8] = {0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x11, 0x22};
      expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "sv ed1");
      expect(iec_sv_set_gmid(m, 0, gm) != IEC_OK, "ed1 no gmid");
      expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish ed1");
      expect(iec_sv_decode_n(g_frame, g_flen, as1, 4, &n1) == IEC_OK && n1 == 1, "sv ed1 asdu");
      expect(as1[0].has_mod == 0, "ed1 no smpMod");
      expect(as1[0].has_gm == 0, "ed1 no gmIdentity");
      expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "sv back ed2.1");
    }
    expect(as[0].has_refr, "sv asdu refrTm");
    expect(strcmp(as[0].datset, "DEMOLD0/LLN0$dsMeas") == 0, "sv asdu datSet mms");
  }
  expect(strcmp(id, "DEMO/LLN0.svcb") == 0, "svid");
  expect(g_flen >= 4 && g_frame[0] == 0x01 && g_frame[1] == 0x0c && g_frame[2] == 0xcd && g_frame[3] == 0x04, "sv mac");
  expect(smp == 0 && sl >= 5, "sample packed");
  {
    uint8_t svf[1500];
    size_t svl = g_flen;
    IecNode *an = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
    IecNode *dst = iec_model_find(m, "DEMOLD0/GGIO1.Ind2.stVal");
    int v2 = 1;
    float f = 0;
    memcpy(svf, g_frame, g_flen);
    expect(an && iec_node_set_float(an, 0.0f) == IEC_OK, "clear analog before sv apply");
    expect(dst && iec_node_set_bool(dst, 0) == IEC_OK, "clear Ind2 before sv apply");
    expect(iec_sv_apply(m, svf, svl) == IEC_OK, "sv apply");
    expect(iec_node_get_float(an, &f) == IEC_OK && f == 1.0f, "sv apply dataset");
    {
      uint8_t cut[1500];
      size_t i, hit = 0;
      memcpy(cut, svf, svl);
      for (i = 0; i + 3 < svl; i++) {
        if (cut[i] == 0x87 && cut[i + 1] == 0x82 && cut[i + 2] == 0x00 && sl < 256 &&
            cut[i + 3] == (uint8_t)sl) {
          cut[i + 3] = (uint8_t)(sl - 1); /* seqData 少一字节，成员对不齐 */
          hit++;
        }
      }
      expect(hit == 1, "sv seqData tag");
      expect(an && iec_node_set_float(an, 0.0f) == IEC_OK, "clear analog before sv short");
      expect(iec_sv_apply(m, cut, svl) != IEC_OK, "sv short sample");
      expect(iec_node_get_float(an, &f) == IEC_OK && f == 0.0f, "sv short does not apply");
    }
    expect(iec_node_get_bool(dst, &v2) == IEC_OK && v2 == 0, "sv apply skips goose extref");
    expect(iec_sv_live(m, 0) == 1, "sv live after apply");
    iec_runtime_tick(m, 26000);
    expect(iec_sv_live(m, 0) == 0, "sv live expire");
    expect(an && iec_node_set_float(an, 0.0f) == IEC_OK, "clear analog before sv sim");
    iec_model_set_sim(m, 1);
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish sim");
    iec_model_set_sim(m, 0);
    expect(iec_sv_apply(m, g_frame, g_flen) == IEC_OK, "sv apply sim drop");
    expect(iec_node_get_float(an, &f) == IEC_OK && f == 0.0f, "sv sim filtered");
  }
  {
    uint8_t sad[256];
    size_t san = 0;
    expect(iec_sv_alldata(g_frame, g_flen, sad, sizeof(sad), &san) == IEC_OK && san == sl, "sv alldata");
  }
  {
    uint8_t umac0;
    expect(iec_sv_publish(m, 1) == IEC_OK, "usv publish");
    umac0 = g_frame[0];
    expect((umac0 & 0x01) == 0, "usv unicast dest");
  }
  expect(iec_sv_publish(m, 0) == IEC_OK, "sv second");
  {
    int32_t amp[2] = {1000, -20};
    uint32_t q[2] = {0, 0x0400};
    uint8_t raw[32];
    size_t nle = 0;
    int32_t a = 0;
    uint32_t qq = 0;
    expect(iec_sv_92le_pack(amp, q, 2, raw, sizeof(raw), &nle) == IEC_OK && nle == 16, "92le pack");
    expect(iec_sv_92le_get(raw, nle, 0, &a, &qq) == IEC_OK && a == 1000 && qq == 0, "92le ch0");
    expect(iec_sv_92le_get(raw, nle, 1, &a, &qq) == IEC_OK && a == -20 && qq == 0x0400, "92le ch1");
  }
  {
    IecSvAsdu as[8];
    int na = 0;
    uint8_t qinq[1600];
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop noasdu two");
    expect(iec_sv_set_noasdu(m, 0, 2) == IEC_OK, "sv noasdu");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena noasdu two");
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv two asdu");
    expect(iec_sv_decode_n(g_frame, g_flen, as, 8, &na) == IEC_OK && na == 2, "sv two decoded");
    expect(as[1].smp_cnt == (uint16_t)(as[0].smp_cnt + 1), "sv asdu smpCnt step");
    memcpy(qinq, g_frame, 12);
    qinq[12] = 0x81;
    qinq[13] = 0x00;
    qinq[14] = 0x00;
    qinq[15] = 0x00;
    memcpy(qinq + 16, g_frame + 12, g_flen - 12);
    expect(iec_sv_decode(qinq, g_flen + 4, id, sizeof(id), &smp, &sample, &sl) == IEC_OK, "sv qinq");
  }
  {
    IecSvAsdu as[8];
    int na = 0;
    IecNode *an = iec_model_find(m, "DEMOLD0/GGIO1.AnIn1.mag.f");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop noasdu cap");
    expect(iec_sv_set_noasdu(m, 0, 2) == IEC_OK, "sv noasdu cap");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena noasdu cap");
    expect(an && iec_node_set_float(an, 1.0f) == IEC_OK, "sv cap 1");
    expect(iec_sv_capture(m, 0) == IEC_OK, "sv capture 1");
    expect(an && iec_node_set_float(an, 2.0f) == IEC_OK, "sv cap 2");
    expect(iec_sv_capture(m, 0) == IEC_OK, "sv capture 2");
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish captured");
    expect(iec_sv_decode_n(g_frame, g_flen, as, 8, &na) == IEC_OK && na == 2, "sv captured n");
    expect(as[0].sample_len == as[1].sample_len && as[0].sample_len >= 4, "sv captured len");
    expect(memcmp(as[0].sample, as[1].sample, as[0].sample_len) != 0, "sv consecutive samples");
  }
  {
    IecSvAsdu as9[16];
    int na = 0;
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop noasdu 9");
    expect(iec_sv_set_noasdu(m, 0, 9) == IEC_OK, "sv noasdu 9");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena noasdu 9");
    expect(iec_sv_noasdu(m, 0) == 9, "sv noasdu read 9");
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv nine asdu");
    expect(iec_sv_decode_n(g_frame, g_flen, as9, 16, &na) == IEC_OK && na == 9, "sv nine decoded");
    expect(as9[8].smp_cnt == (uint16_t)(as9[0].smp_cnt + 8), "sv asdu9 smpCnt");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop noasdu back");
    expect(iec_sv_set_noasdu(m, 0, 1) == IEC_OK, "sv noasdu back 1");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena noasdu back");
  }
  {
    expect(iec_sv_set_qinq(m, 0, 100) == IEC_ERR_STATE, "sv qinq locked");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop qinq");
    expect(iec_sv_set_qinq(m, 0, 4096) == IEC_ERR_ARG, "sv qinq range");
    {
      uint32_t cr = iec_sv_conf_rev(m, 0);
      expect(iec_sv_set_qinq(m, 0, 100) == IEC_OK, "sv qinq set");
      expect(iec_sv_conf_rev(m, 0) == cr + 1, "sv qinq confrev");
    }
    expect(iec_sv_set_noasdu(m, 0, 1) == IEC_OK, "sv noasdu 1");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena qinq");
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv qinq send");
    expect(g_frame[12] == 0x81 && g_frame[13] == 0x00, "sv qinq outer");
    expect(g_frame[16] == 0x81 && g_frame[17] == 0x00, "sv qinq inner");
    {
      uint16_t vo = 0, vi = 0, ot = 0, it = 0, app = 0;
      uint8_t pr = 0, dstm[6], srcm[6];
      expect(iec_eth_vlans(g_frame, g_flen, &vo, &vi, &pr) == 2 && vo == 100, "eth vlans qinq");
      expect(iec_eth_tci(g_frame, g_flen, &ot, &it) == 2 && (ot & 0x0fffu) == 100, "eth tci qinq");
      expect(iec_eth_macs(g_frame, g_flen, dstm, srcm) == 0, "eth macs");
      expect(iec_parse_appid("0x4000", &app) == 0 && app == 0x4000, "parse appid");
      expect(iec_parse_appid("4001", &app) == 0 && app == 0x4001, "parse appid 4001");
    }
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop qinq off");
    expect(iec_sv_set_qinq(m, 0, 0) == IEC_OK, "sv qinq off");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena qinq off");
  }
  {
    IecSvAsdu as[2];
    int na = 0;
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop opt");
    expect(iec_sv_set_opt(m, 0, IEC_SVOPT_REFRTM | IEC_SVOPT_SMPSYN | IEC_SVOPT_SMPRATE | IEC_SVOPT_SMPMOD) == IEC_OK,
           "sv opt");
    expect(iec_sv_set_noasdu(m, 0, 1) == IEC_OK, "sv noasdu one");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena opt");
    expect(iec_sv_publish(m, 0) == IEC_OK, "sv publish no datset");
    expect(iec_sv_decode_n(g_frame, g_flen, as, 2, &na) == IEC_OK && na == 1, "sv opt n");
    expect(as[0].datset[0] == 0, "sv opt omits datSet");
    expect(iec_sv_enable(m, 0, 0) == IEC_OK, "sv stop opt default");
    expect(iec_sv_set_opt(m, 0, 0) == IEC_OK, "sv opt default");
    expect(iec_sv_enable(m, 0, 1) == IEC_OK, "sv ena opt default");
  }
  iec_goose_tick(m, 28000);
  expect(iec_goose_live(m, 0) == 0, "goose tal expire");
  iec_model_destroy(m);
}

/* 检查选择执行、超时、定值组、日志和文件。 */
static void test_control_sg(const char *path) {
  IecModel *m = NULL;
  IecNode *cm, *st, *n;
  IecCtlCmd cmd;
  int cause = -1;
  uint32_t bits = 0;
  int bl = 0;
  int v = 0;
  int32_t cmv = 0;
  if (load(path, &m) != IEC_OK) return;
  cm = iec_model_find(m, "DEMOLD0/CSWI1.Pos.ctlModel");
  expect(cm && iec_node_get_int(cm, &cmv) == IEC_OK && cmv >= 0 && cmv <= 4, "ctlModel range");
  {
    int got = -1;
    expect(iec_control_model(m, "DEMOLD0/CSWI1.Pos", &got) == IEC_OK && got == cmv, "control model");
  }
  iec_node_set_int(cm, IEC_CTL_SBO_ENHANCED);
  memset(&cmd, 0, sizeof(cmd));
  cmd.service = IEC_CTL_OPERATE;
  cmd.bool_valid = 1;
  cmd.bool_value = 1;
  cmd.client_id = 2;
  expect(iec_control_operate(m, "DEMOLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK, "operate without select");
  expect(cause == IEC_CAUSE_OBJECT_NOT_SELECTED, "not selected");
  expect(iec_control_select(m, "DEMOLD0/CSWI1.Pos", 1, 0, &cause) == IEC_OK, "select");
  {
    int sel = 0;
    uint32_t owner = 0;
    char cref[160];
    expect(iec_control_count(NULL) == 0, "ctl count null");
    expect(iec_control_count(m) >= 1, "ctl count");
    expect(iec_control_ref(m, 0, cref, sizeof(cref)) == IEC_OK && cref[0] != 0, "ctl ref");
    expect(iec_control_selected(m, "DEMOLD0/CSWI1.Pos", &sel, &owner) == IEC_OK && sel == 1 && owner == 1, "ctl selected");
    expect(iec_control_remain_ms(m, "DEMOLD0/CSWI1.Pos") > 0, "ctl remain");
  }
  expect(iec_control_select(m, "DEMOLD0/CSWI1.Pos", 2, 0, &cause) != IEC_OK, "second client");
  cmd.client_id = 1;
  cmd.or_len = 2;
  cmd.or_ident[0] = 0xA1;
  cmd.or_ident[1] = 0xB2;
  cmd.or_cat = IEC_ORCAT_STATION_CONTROL;
  cmd.test = 0;
  cmd.check_valid = 1;
  cmd.check_bits = 4;
  expect(iec_control_operate(m, "DEMOLD0/CSWI1.Pos", &cmd, &cause) == IEC_ERR_ARG, "check bits range");
  cmd.check_bits = IEC_CHK_INTERLOCK;
  expect(iec_control_operate(m, "DEMOLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "operate owner");
  {
    IecTrk trk;
    const char *oref;
    expect(iec_trk_last(m, &trk) == IEC_OK && trk.service == IEC_TRK_OPERATE && trk.error == 0, "trk operate");
    expect(trk.or_len == 2 && trk.or_ident[0] == 0xA1, "trk orIdent");
    expect(strstr(trk.obj_ref, "CSWI1.Pos") != NULL, "trk ref");
    oref = iec_node_vis(iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.objRef"));
    expect(oref && strstr(oref, "CSWI1.Pos"), "sr objRef");
    {
      int tb = 0, oc = 0, cv = 0, cbl = 0;
      uint32_t chk = 0;
      expect(iec_node_get_bool(iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.Test"), &tb) == IEC_OK && tb == 0, "sr Test");
      expect(iec_node_get_int(iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.orCat"), &oc) == IEC_OK && oc == IEC_ORCAT_STATION_CONTROL,
             "sr orCat");
      expect(iec_node_get_bool(iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.ctlVal"), &cv) == IEC_OK && cv == 1, "sr ctlVal");
      expect(iec_node_get_bitstr(iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.Check"), &chk, &cbl) == IEC_OK &&
                 (chk & IEC_CHK_INTERLOCK) != 0,
             "sr Check");
      expect(trk.test == 0 && trk.or_cat == IEC_ORCAT_STATION_CONTROL, "trk orCat");
    }
    {
      IecNode *oid = iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.orIdent");
      IecNode *tm = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.t");
      uint8_t o[8], u[8];
      size_t on = 0;
      expect(oid && iec_node_get_octet(oid, o, sizeof(o), &on) == IEC_OK && on >= 2 && o[0] == 0xA1, "node octet");
      iec_time_now(u);
      expect(tm && iec_node_set_utc(tm, u) == IEC_OK && iec_node_get_utc(tm, o) == IEC_OK, "node utc");
      {
        uint8_t su[8];
        memcpy(su, u, 8);
        su[3] ^= 0xff;
        expect(iec_node_substitute_utc(tm, 1, su, 0) == IEC_OK, "sub utc on");
        expect(iec_node_get_utc(tm, o) == IEC_OK && memcmp(o, su, 8) == 0, "get sub utc");
        expect(iec_node_substitute_utc(tm, 0, NULL, 0) == IEC_OK, "sub utc off");
        expect(iec_node_get_utc(tm, o) == IEC_OK && memcmp(o, u, 8) == 0, "utc restored");
      }
    }
  }
  st = iec_model_find(m, "DEMOLD0/CSWI1.Pos.stVal");
  expect(iec_node_get_bitstr(st, &bits, &bl) == IEC_OK && bits == 2, "dbpos on");
  expect(iec_node_substitute_bitstr(st, 1, 1, 2, 0) == IEC_OK, "sub bitstr on");
  expect(iec_node_get_bitstr(st, &bits, &bl) == IEC_OK && bits == 1, "get sub bitstr");
  expect(iec_node_substitute_bitstr(st, 0, 0, 2, 0) == IEC_OK, "sub bitstr off");
  expect(iec_node_get_bitstr(st, &bits, &bl) == IEC_OK && bits == 2, "bitstr restored");
  expect(iec_node_substitute_bitstr(st, 1, 1, 13, 0) != IEC_OK, "sub bitstr width");
  iec_control_tick(m, 1000);
  expect(iec_control_select(m, "DEMOLD0/CSWI1.Pos", 1, 0, &cause) == IEC_OK, "select again");
  iec_control_tick(m, 1000 + 40000);
  cmd.client_id = 1;
  expect(iec_control_operate(m, "DEMOLD0/CSWI1.Pos", &cmd, &cause) != IEC_OK, "sbo timeout");
  expect(iec_sg_edit(NULL) == 0, "edit null");
  expect(iec_sg_count(NULL) == 0, "count null");
  expect(iec_sg_count(m) == 2, "num of sg");
  expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg");
  expect(iec_sg_edit(m) == 2, "edit sg num");
  expect(iec_sg_select_edit(m, 0) == IEC_OK, "clear edit sg");
  expect(iec_sg_edit(m) == 0, "edit sg zero");
  expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg again");
  expect(iec_sg_set_bool(m, "DEMOLD0/LLN0.SetA.setVal", 1) == IEC_OK, "set se");
  expect(iec_sg_select_active(m, 2) == IEC_OK, "active before confirm");
  expect(iec_sg_get_bool(m, "DEMOLD0/LLN0.SetA.setVal", &v) == IEC_OK && v == 0, "edit not in group yet");
  expect(iec_sg_select_active(m, 1) == IEC_OK, "back to group 1");
  expect(iec_sg_confirm(m) == IEC_OK, "confirm");
  expect(iec_sg_get_bool(m, "DEMOLD0/LLN0.SetA.setVal", &v) == IEC_OK && v == 0, "active group unchanged");
  expect(iec_sg_select_active(m, 2) == IEC_OK, "active sg");
  {
    uint8_t lt[8];
    memset(lt, 0, sizeof(lt));
    expect(iec_sg_last_act(NULL, lt) == IEC_ERR_ARG, "lact null");
    expect(iec_sg_last_act(m, NULL) == IEC_ERR_ARG, "lact utc null");
    expect(iec_sg_last_act(m, lt) == IEC_OK, "lact ok");
    expect(lt[0] || lt[1] || lt[2] || lt[3], "lact tm");
  }
  expect(iec_sg_resv_tms(NULL) == 0, "resv null");
  expect(iec_sg_resv_tms(m) == 0, "resv idle");
  expect(iec_sg_resv_owner(NULL) == 0, "owner null");
  expect(iec_sg_resv_owner(m) == 0, "owner idle");
  expect(iec_sg_reserve(NULL, 5, 1) == IEC_ERR_ARG, "reserve null");
  expect(iec_sg_reserve(m, 4294968, 7) == IEC_ERR_ARG, "sg reserve range");
  expect(iec_sg_reserve(m, 5, 7) == IEC_OK, "sg reserve");
  expect(iec_sg_resv_tms(m) >= 1 && iec_sg_resv_tms(m) <= 5, "sg resv left");
  expect(iec_sg_resv_owner(m) == 7, "sg resv owner");
  expect(iec_sg_reserve(m, 0, 1) == IEC_OK, "sg release");
  expect(iec_sg_resv_tms(m) == 0, "sg resv cleared");
  expect(iec_sg_resv_owner(m) == 0, "sg owner cleared");
  {
    IecTrk sgtrk;
    expect(iec_trk_last(m, &sgtrk) == IEC_OK && sgtrk.service == IEC_TRK_SG_ACT, "trk sg");
    expect(strstr(sgtrk.obj_ref, "SGCB") != NULL, "trk sgcb ref");
  }
  expect(iec_sg_get_bool(m, "DEMOLD0/LLN0.SetA.setVal", &v) == IEC_OK && v == 1, "group 2 value");
  {
    int32_t iv = 0;
    float fv = 0;
    char sv[32];
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg types");
    expect(iec_sg_set_int(m, "DEMOLD0/LLN0.SetI.setVal", 42) == IEC_OK, "set se int");
    expect(iec_sg_set_float(m, "DEMOLD0/LLN0.SetF.setVal", 3.5f) == IEC_OK, "set se float");
    expect(iec_sg_set_vis(m, "DEMOLD0/LLN0.SetS.setVal", "grp2") == IEC_OK, "set se vis");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm types");
    expect(iec_sg_get_int(m, "DEMOLD0/LLN0.SetI.setVal", &iv) == IEC_OK && iv == 42, "group 2 int");
    expect(iec_sg_get_float(m, "DEMOLD0/LLN0.SetF.setVal", &fv) == IEC_OK && fv > 3.4f && fv < 3.6f, "group 2 float");
    expect(iec_sg_get_vis(m, "DEMOLD0/LLN0.SetS.setVal", sv, sizeof(sv)) == IEC_OK && strcmp(sv, "grp2") == 0,
           "group 2 vis");
    {
      char tiny[2];
      expect(iec_sg_get_vis(m, "DEMOLD0/LLN0.SetS.setVal", tiny, sizeof(tiny)) == IEC_ERR_ARG, "sg vis dest");
    }
  }
  {
    int32_t iv = 0;
    float fv = 0;
    char sv[32];
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg typed");
    expect(iec_sg_set_int(m, "DEMOLD0/LLN0.SetI.setVal", 42) == IEC_OK, "set se int");
    expect(iec_sg_set_float(m, "DEMOLD0/LLN0.SetF.setVal", 3.5f) == IEC_OK, "set se float");
    expect(iec_sg_set_vis(m, "DEMOLD0/LLN0.SetS.setVal", "grp2") == IEC_OK, "set se vis");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm typed");
    expect(iec_sg_get_int(m, "DEMOLD0/LLN0.SetI.setVal", &iv) == IEC_OK && iv == 42, "group 2 int");
    expect(iec_sg_get_float(m, "DEMOLD0/LLN0.SetF.setVal", &fv) == IEC_OK && fv > 3.4f && fv < 3.6f, "group 2 float");
    expect(iec_sg_get_vis(m, "DEMOLD0/LLN0.SetS.setVal", sv, sizeof(sv)) == IEC_OK && strcmp(sv, "grp2") == 0,
           "group 2 vis");
  }
  {
    uint32_t uv = 0;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg uint");
    expect(iec_sg_set_uint(m, "DEMOLD0/LLN0.SetU.setVal", 7) == IEC_OK, "set se uint");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm uint");
    expect(iec_sg_get_uint(m, "DEMOLD0/LLN0.SetU.setVal", &uv) == IEC_OK && uv == 7, "group 2 uint");
  }
  {
    int64_t z = 0;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg int64");
    expect(iec_sg_set_int64(m, "DEMOLD0/LLN0.SetI64.setVal", ((int64_t)1) << 40) == IEC_OK, "set se int64");
    expect(iec_sg_set_int64(m, "DEMOLD0/LLN0.SetS.setVal", 1) != IEC_OK, "int64 not vis");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm int64");
    expect(iec_sg_get_int64(m, "DEMOLD0/LLN0.SetI64.setVal", &z) == IEC_OK && z == (((int64_t)1) << 40),
           "group 2 int64");
    {
      IecNode *n64 = iec_model_find(m, "DEMOLD0/LLN0.SetI64.setVal");
      int64_t z2 = 0;
      expect(n64 && iec_node_get_int64(n64, &z2) == IEC_OK && z2 == (((int64_t)1) << 40), "node get sg int64");
    }
  }
  {
    uint64_t z = 0;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg uint64");
    expect(iec_sg_set_uint64(m, "DEMOLD0/LLN0.SetU64.setVal", ((uint64_t)1) << 40) == IEC_OK, "set se uint64");
    expect(iec_sg_set_uint64(m, "DEMOLD0/LLN0.SetS.setVal", 1) != IEC_OK, "uint64 not vis");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm uint64");
    expect(iec_sg_get_uint64(m, "DEMOLD0/LLN0.SetU64.setVal", &z) == IEC_OK && z == (((uint64_t)1) << 40),
           "group 2 uint64");
    {
      IecNode *n64 = iec_model_find(m, "DEMOLD0/LLN0.SetU64.setVal");
      uint64_t z2 = 0;
      expect(n64 && iec_node_get_uint64(n64, &z2) == IEC_OK && z2 == (((uint64_t)1) << 40), "node get sg uint64");
    }
  }
  {
    double z = 0;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg double");
    expect(iec_sg_set_double(m, "DEMOLD0/LLN0.SetF64.setVal", 2.718281828) == IEC_OK, "set se double");
    expect(iec_sg_set_double(m, "DEMOLD0/LLN0.SetS.setVal", 1) != IEC_OK, "double not vis");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm double");
    expect(iec_sg_get_double(m, "DEMOLD0/LLN0.SetF64.setVal", &z) == IEC_OK && z > 2.718 && z < 2.719,
           "group 2 double");
    {
      IecNode *n64 = iec_model_find(m, "DEMOLD0/LLN0.SetF64.setVal");
      double z2 = 0;
      expect(n64 && iec_node_get_double(n64, &z2) == IEC_OK && z2 > 2.718 && z2 < 2.719, "node get sg double");
    }
  }
  {
    char u[16];
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg utf8");
    expect(iec_sg_set_utf8(m, "DEMOLD0/LLN0.SetUs.setVal", "\xCE\xB1") == IEC_OK, "set se utf8");
    expect(iec_sg_set_utf8(m, "DEMOLD0/LLN0.SetS.setVal", "x") != IEC_OK, "utf8 not vis sg");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm utf8");
    expect(iec_sg_get_utf8(m, "DEMOLD0/LLN0.SetUs.setVal", u, sizeof(u)) == IEC_OK && strcmp(u, "\xCE\xB1") == 0,
           "group 2 utf8");
    expect(iec_sg_get_utf8(m, "DEMOLD0/LLN0.SetS.setVal", u, sizeof(u)) != IEC_OK, "get utf8 not vis");
    {
      char tiny[2];
      expect(iec_sg_get_utf8(m, "DEMOLD0/LLN0.SetUs.setVal", tiny, sizeof(tiny)) == IEC_ERR_ARG, "sg utf8 dest");
    }
  }
  {
    uint8_t tu[8], to[8];
    memset(tu, 0, 8);
    tu[3] = 9;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg utc");
    expect(iec_sg_set_utc(m, "DEMOLD0/LLN0.SetT.setVal", tu) == IEC_OK, "set se utc");
    expect(iec_sg_set_utc(m, "DEMOLD0/LLN0.SetS.setVal", tu) != IEC_OK, "utc not vis sg");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm utc");
    memset(to, 0, 8);
    expect(iec_sg_get_utc(m, "DEMOLD0/LLN0.SetT.setVal", to) == IEC_OK && to[3] == 9, "group 2 utc");
  }
  {
    uint8_t ob[8], og[8];
    size_t on = 0;
    memset(ob, 0xab, 8);
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg octet");
    expect(iec_sg_set_octet(m, "DEMOLD0/LLN0.SetB.setVal", ob, 8) == IEC_OK, "set se octet");
    expect(iec_sg_set_octet(m, "DEMOLD0/LLN0.SetS.setVal", ob, 8) != IEC_OK, "octet not vis sg");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm octet");
    memset(og, 0, 8);
    expect(iec_sg_get_octet(m, "DEMOLD0/LLN0.SetB.setVal", og, sizeof(og), &on) == IEC_OK && on == 8 && og[0] == 0xab,
           "group 2 octet");
  }
  {
    uint8_t be[16], got[16];
    memset(be, 0, 16);
    be[0] = 0x12;
    be[15] = 0x34;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg int128");
    expect(iec_sg_set_int128(m, "DEMOLD0/LLN0.SetI128.setVal", be) == IEC_OK, "set se int128");
    expect(iec_sg_set_int128(m, "DEMOLD0/LLN0.SetS.setVal", be) != IEC_OK, "int128 not vis");
    expect(iec_sg_set_int128(m, "DEMOLD0/LLN0.SetI128.setVal", NULL) == IEC_ERR_ARG, "int128 null");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm int128");
    memset(got, 0, 16);
    expect(iec_sg_get_int128(m, "DEMOLD0/LLN0.SetI128.setVal", got) == IEC_OK && memcmp(got, be, 16) == 0,
           "group 2 int128");
    expect(iec_sg_get_int128(m, "DEMOLD0/LLN0.SetI64.setVal", got) != IEC_OK, "get int128 not 64");
    {
      IecNode *n128 = iec_model_find(m, "DEMOLD0/LLN0.SetI128.setVal");
      uint8_t g2[16];
      memset(g2, 0, 16);
      expect(n128 && iec_node_get_int128(n128, g2) == IEC_OK && memcmp(g2, be, 16) == 0, "node get sg int128");
    }
  }
  {
    uint8_t be[16], got[16];
    memset(be, 0, 16);
    be[0] = 0x80;
    be[15] = 0x56;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg uint128");
    expect(iec_sg_set_uint128(m, "DEMOLD0/LLN0.SetU128.setVal", be) == IEC_OK, "set se uint128");
    expect(iec_sg_set_uint128(m, "DEMOLD0/LLN0.SetS.setVal", be) != IEC_OK, "uint128 not vis");
    expect(iec_sg_set_uint128(m, "DEMOLD0/LLN0.SetU128.setVal", NULL) == IEC_ERR_ARG, "uint128 null");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm uint128");
    memset(got, 0, 16);
    expect(iec_sg_get_uint128(m, "DEMOLD0/LLN0.SetU128.setVal", got) == IEC_OK && memcmp(got, be, 16) == 0,
           "group 2 uint128");
    expect(iec_sg_get_uint128(m, "DEMOLD0/LLN0.SetU64.setVal", got) != IEC_OK, "get uint128 not 64");
    {
      IecNode *n128 = iec_model_find(m, "DEMOLD0/LLN0.SetU128.setVal");
      uint8_t g2[16];
      memset(g2, 0, 16);
      expect(n128 && iec_node_get_uint128(n128, g2) == IEC_OK && memcmp(g2, be, 16) == 0, "node get sg uint128");
    }
  }
  {
    uint32_t bits = 0;
    int bl = 0;
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg bitstr");
    expect(iec_sg_set_bitstr(m, "DEMOLD0/LLN0.SetChk.setVal", 3, 2) == IEC_OK, "set se bitstr");
    expect(iec_sg_set_bitstr(m, "DEMOLD0/LLN0.SetS.setVal", 3, 2) != IEC_OK, "bitstr not vis");
    expect(iec_sg_set_bitstr(m, "DEMOLD0/LLN0.SetChk.setVal", 3, 13) != IEC_OK, "bitstr width");
    expect(iec_sg_confirm(m) == IEC_OK, "confirm bitstr");
    expect(iec_sg_get_bitstr(m, "DEMOLD0/LLN0.SetChk.setVal", &bits, &bl) == IEC_OK && bits == 3 && bl == 2,
           "group 2 bitstr");
    {
      uint8_t wr[5] = {0x40, 0, 0, 0, 0x02};
      uint8_t rd[8];
      int nbit = 0;
      memset(rd, 0, sizeof(rd));
      expect(iec_sg_select_edit(m, 2) == IEC_OK, "edit sg long bitstr");
      expect(iec_sg_set_bitstr_bytes(m, "DEMOLD0/LLN0.SetBits.setVal", wr, 40) == IEC_OK, "set se bitstr 40");
      expect(iec_sg_confirm(m) == IEC_OK, "confirm bitstr 40");
      expect(iec_sg_get_bitstr_bytes(m, "DEMOLD0/LLN0.SetBits.setVal", rd, sizeof(rd), &nbit) == IEC_OK &&
                 nbit == 40 && rd[0] == 0x40 && rd[4] == 0x02,
             "group 2 bitstr 40");
    }
    expect(iec_sg_get_bitstr(m, "DEMOLD0/LLN0.SetI.setVal", &bits, &bl) != IEC_OK, "get bitstr not int");
    {
      IecNode *nchk = iec_model_find(m, "DEMOLD0/LLN0.SetChk.setVal");
      uint32_t b2 = 0;
      int l2 = 0;
      expect(nchk && iec_node_get_bitstr(nchk, &b2, &l2) == IEC_OK && b2 == 3 && l2 == 2, "node get sg bitstr");
    }
    {
      IecNode *un = iec_model_find(m, "DEMOLD0/LLN0.SetU.setVal");
      uint32_t u2 = 0;
      expect(un && iec_node_set_uint(un, 9) == IEC_OK, "node set uint");
      expect(iec_node_get_uint(un, &u2) == IEC_OK && u2 == 9, "node get uint");
    }
  }
  {
    IecNode *f64 = iec_model_find(m, "DEMOLD0/GGIO1.AnIn3.mag");
    double d = 0;
    expect(f64 && iec_node_set_double(f64, 3.1415926535) == IEC_OK, "set float64");
    expect(iec_node_get_double(f64, &d) == IEC_OK && d > 3.14 && d < 3.15, "get float64");
    expect(iec_node_substitute_double(f64, 1, 2.718281828, 0) == IEC_OK, "sub double on");
    expect(iec_node_get_double(f64, &d) == IEC_OK && d > 2.718 && d < 2.719, "get sub double");
    expect(iec_node_substitute_double(f64, 0, 0, 0) == IEC_OK, "sub double off");
    expect(iec_node_get_double(f64, &d) == IEC_OK && d > 3.14 && d < 3.15, "double restored");
  }
  {
    IecNode *u8 = iec_model_find(m, "DEMOLD0/GGIO1.NamU.setVal");
    expect(u8 && iec_node_set_vis(u8, "\xCE\xB1") == IEC_OK, "set unicode");
    expect(iec_node_vis(u8) && strcmp(iec_node_vis(u8), "\xCE\xB1") == 0, "get unicode");
    expect(iec_node_substitute_utf8(u8, 1, "\xCE\xB2", 0) == IEC_OK, "sub utf8 on");
    expect(iec_node_vis(u8) && strcmp(iec_node_vis(u8), "\xCE\xB2") == 0, "get sub utf8");
    expect(iec_node_substitute_utf8(u8, 0, NULL, 0) == IEC_OK, "sub utf8 off");
    expect(iec_node_vis(u8) && strcmp(iec_node_vis(u8), "\xCE\xB1") == 0, "utf8 restored");
    expect(iec_node_substitute_utf8(iec_model_find(m, "DEMOLD0/GGIO1.Nam32.setVal"), 1, "x", 0) != IEC_OK,
           "utf8 not vis");
    {
      char u[32];
      uint8_t bt[6], utc[8], utc2[8];
      IecNode *ent = iec_model_find(m, "DEMOLD0/GGIO1.Ent.setVal");
      expect(iec_node_set_utf8(NULL, "x") == IEC_ERR_TYPE, "utf8 null");
      expect(iec_node_set_utf8(iec_model_find(m, "DEMOLD0/GGIO1.Nam32.setVal"), "x") == IEC_ERR_TYPE, "utf8 not vis set");
      expect(u8 && iec_node_set_utf8(u8, "\xCE\xB3") == IEC_OK, "set utf8");
      expect(iec_node_get_utf8(u8, u, sizeof(u)) == IEC_OK && strcmp(u, "\xCE\xB3") == 0, "get utf8");
      expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$SP$NamU$setVal",
                                 (const uint8_t *)"\x90\x82\x00\x01\xff", 5) != IEC_OK,
             "utf8 bad byte");
      expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$SP$NamU$setVal",
                                 (const uint8_t *)"\x90\x82\x00\x02\xce\xb1", 6) == IEC_OK,
             "utf8 good write");
      expect(ent && iec_node_kind(ent) == IEC_KIND_BTIME, "ent btime");
      iec_time_from_unix(441763200u + 100, 0, 0, utc);
      expect(iec_node_set_utc(ent, utc) == IEC_OK, "ent utc");
      expect(iec_node_get_btime(ent, bt) == IEC_OK, "get btime");
      expect(iec_node_set_btime(ent, bt) == IEC_OK, "set btime");
      expect(iec_node_get_utc(ent, utc2) == IEC_OK && iec_time_to_unix(utc2) == 441763200u + 100, "btime roundtrip");
      expect(iec_node_set_btime(iec_model_find(m, "DEMOLD0/GGIO1.Ind1.t"), bt) == IEC_ERR_TYPE, "btime not utc");
  expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$ST$Ind1$t",
                             (const uint8_t *)"\x91\x82\x00\x09\x00\x00\x00\x00\x00\x00\x00\x00\x00", 13) != IEC_OK,
         "utc extra byte");
    }
  }
  {
    IecNode *i64 = iec_model_find(m, "DEMOLD0/GGIO1.Int64.setVal");
    int64_t v = 0;
    expect(i64 && iec_node_set_int64(i64, ((int64_t)1) << 40) == IEC_OK, "set int64");
    expect(iec_node_get_int64(i64, &v) == IEC_OK && v == (((int64_t)1) << 40), "get int64");
    expect(iec_node_substitute_int64(i64, 1, ((int64_t)1) << 41, 0) == IEC_OK, "sub int64 on");
    expect(iec_node_get_int64(i64, &v) == IEC_OK && v == (((int64_t)1) << 41), "get sub int64");
    expect(iec_node_substitute_int64(i64, 0, 0, 0) == IEC_OK, "sub int64 off");
    expect(iec_node_get_int64(i64, &v) == IEC_OK && v == (((int64_t)1) << 40), "int64 restored");
  }
  {
    IecNode *i128 = iec_model_find(m, "DEMOLD0/GGIO1.Int128.setVal");
    uint8_t w[16], r[16];
    int64_t v64 = 0;
    memset(w, 0, sizeof(w));
    w[5] = 1;
    expect(i128 && iec_node_bit_len(i128) == 128, "int128 width");
    expect(iec_node_set_int128(i128, w) == IEC_OK, "set int128");
    expect(iec_node_get_int128(i128, r) == IEC_OK && memcmp(r, w, 16) == 0, "get int128");
    expect(iec_node_get_int64(i128, &v64) != IEC_OK, "int128 not int64");
    expect(iec_node_set_int64(i128, ((int64_t)1) << 40) == IEC_OK, "set int128 from i64");
    expect(iec_node_get_int64(i128, &v64) == IEC_OK && v64 == (((int64_t)1) << 40), "get int128 as i64");
    expect(iec_node_set_int128(iec_model_find(m, "DEMOLD0/GGIO1.Int64.setVal"), w) != IEC_OK, "int128 not int64 leaf");
    {
      uint8_t sub[16], g[16], orig[16];
      memset(orig, 0, 16);
      expect(iec_node_get_int128(i128, orig) == IEC_OK, "int128 orig");
      memset(sub, 0, 16);
      sub[0] = 0x11;
      sub[15] = 0x22;
      expect(iec_node_substitute_int128(i128, 1, sub, 0) == IEC_OK, "sub int128 on");
      expect(iec_node_get_int128(i128, g) == IEC_OK && memcmp(g, sub, 16) == 0, "get sub int128");
      expect(iec_node_substitute_int128(i128, 1, NULL, 0) == IEC_ERR_ARG, "sub int128 null");
      expect(iec_node_substitute_int128(iec_model_find(m, "DEMOLD0/GGIO1.Int64.setVal"), 1, sub, 0) != IEC_OK,
             "sub int128 not 64");
      expect(iec_node_substitute_int128(i128, 0, NULL, 0) == IEC_OK, "sub int128 off");
      expect(iec_node_get_int128(i128, g) == IEC_OK && memcmp(g, orig, 16) == 0, "int128 restored");
    }
  }
  {
    IecNode *u64 = iec_model_find(m, "DEMOLD0/GGIO1.UInt64.setVal");
    uint64_t v = 0;
    expect(u64 && iec_node_set_uint64(u64, ((uint64_t)1) << 40) == IEC_OK, "set uint64");
    expect(iec_node_get_uint64(u64, &v) == IEC_OK && v == (((uint64_t)1) << 40), "get uint64");
    expect(iec_node_substitute_uint64(u64, 1, ((uint64_t)1) << 41, 0) == IEC_OK, "sub uint64 on");
    expect(iec_node_get_uint64(u64, &v) == IEC_OK && v == (((uint64_t)1) << 41), "get sub uint64");
    expect(iec_node_substitute_uint64(u64, 0, 0, 0) == IEC_OK, "sub uint64 off");
    expect(iec_node_get_uint64(u64, &v) == IEC_OK && v == (((uint64_t)1) << 40), "uint64 restored");
  }
  {
    IecNode *u128 = iec_model_find(m, "DEMOLD0/GGIO1.UInt128.setVal");
    uint8_t w[16], r[16];
    uint64_t v64 = 0;
    memset(w, 0, sizeof(w));
    w[5] = 1;
    expect(u128 && iec_node_bit_len(u128) == 128, "uint128 width");
    expect(iec_node_set_uint128(u128, w) == IEC_OK, "set uint128");
    expect(iec_node_get_uint128(u128, r) == IEC_OK && memcmp(r, w, 16) == 0, "get uint128");
    expect(iec_node_get_uint64(u128, &v64) != IEC_OK, "uint128 not uint64");
    expect(iec_node_set_uint64(u128, ((uint64_t)1) << 40) == IEC_OK, "set uint128 from u64");
    expect(iec_node_get_uint64(u128, &v64) == IEC_OK && v64 == (((uint64_t)1) << 40), "get uint128 as u64");
    expect(iec_node_set_uint128(iec_model_find(m, "DEMOLD0/GGIO1.UInt64.setVal"), w) != IEC_OK,
           "uint128 not uint64 leaf");
    {
      uint8_t sub[16], g[16], orig[16];
      memset(orig, 0, 16);
      expect(iec_node_get_uint128(u128, orig) == IEC_OK, "uint128 orig");
      memset(sub, 0, 16);
      sub[0] = 0x80;
      sub[15] = 0x22;
      expect(iec_node_substitute_uint128(u128, 1, sub, 0) == IEC_OK, "sub uint128 on");
      expect(iec_node_get_uint128(u128, g) == IEC_OK && memcmp(g, sub, 16) == 0, "get sub uint128");
      expect(iec_node_substitute_uint128(u128, 1, NULL, 0) == IEC_ERR_ARG, "sub uint128 null");
      expect(iec_node_substitute_uint128(iec_model_find(m, "DEMOLD0/GGIO1.UInt64.setVal"), 1, sub, 0) != IEC_OK,
             "sub uint128 not 64");
      expect(iec_node_substitute_uint128(u128, 0, NULL, 0) == IEC_OK, "sub uint128 off");
      expect(iec_node_get_uint128(u128, g) == IEC_OK && memcmp(g, orig, 16) == 0, "uint128 restored");
    }
  }
  {
    IecNode *i8 = iec_model_find(m, "DEMOLD0/GGIO1.Int8.setVal");
    IecNode *u8 = iec_model_find(m, "DEMOLD0/GGIO1.UInt8.setVal");
    int32_t iv = 0;
    uint32_t uv = 0;
    expect(i8 && iec_node_bit_len(i8) == 8, "int8 width");
    expect(u8 && iec_node_bit_len(u8) == 8, "uint8 width");
    expect(iec_node_set_int(i8, 127) == IEC_OK, "set int8 max");
    expect(iec_node_set_int(i8, 128) != IEC_OK, "int8 overflow");
    expect(iec_node_get_int(i8, &iv) == IEC_OK && iv == 127, "get int8");
    expect(iec_node_set_uint(u8, 255) == IEC_OK, "set uint8 max");
    expect(iec_node_set_uint(u8, 256) != IEC_OK, "uint8 overflow");
    expect(iec_node_get_uint(u8, &uv) == IEC_OK && uv == 255, "get uint8");
  }
  {
    IecNode *i24 = iec_model_find(m, "DEMOLD0/GGIO1.Int24.setVal");
    IecNode *u24 = iec_model_find(m, "DEMOLD0/GGIO1.UInt24.setVal");
    int32_t iv = 0;
    uint32_t uv = 0;
    expect(i24 && iec_node_bit_len(i24) == 24, "int24 width");
    expect(u24 && iec_node_bit_len(u24) == 24, "uint24 width");
    expect(iec_node_set_int(i24, 8388607) == IEC_OK, "set int24 max");
    expect(iec_node_set_int(i24, 8388608) != IEC_OK, "int24 overflow");
    expect(iec_node_set_int(i24, -8388608) == IEC_OK, "set int24 min");
    expect(iec_node_set_int(i24, -8388609) != IEC_OK, "int24 underflow");
    expect(iec_node_get_int(i24, &iv) == IEC_OK && iv == -8388608, "get int24");
    expect(iec_node_set_uint(u24, 16777215u) == IEC_OK, "set uint24 max");
    expect(iec_node_set_uint(u24, 16777216u) != IEC_OK, "uint24 overflow");
    expect(iec_node_get_uint(u24, &uv) == IEC_OK && uv == 16777215u, "get uint24");
  }
  {
    IecNode *i16 = iec_model_find(m, "DEMOLD0/GGIO1.Int16.setVal");
    IecNode *u16 = iec_model_find(m, "DEMOLD0/GGIO1.UInt16.setVal");
    int32_t iv = 0;
    uint32_t uv = 0;
    expect(i16 && iec_node_bit_len(i16) == 16, "int16 width");
    expect(u16 && iec_node_bit_len(u16) == 16, "uint16 width");
    expect(iec_node_set_int(i16, 32767) == IEC_OK, "set int16 max");
    expect(iec_node_set_int(i16, 32768) != IEC_OK, "int16 overflow");
    expect(iec_node_set_int(i16, -32768) == IEC_OK, "set int16 min");
    expect(iec_node_set_int(i16, -32769) != IEC_OK, "int16 underflow");
    expect(iec_node_get_int(i16, &iv) == IEC_OK && iv == -32768, "get int16");
    expect(iec_node_set_uint(u16, 65535u) == IEC_OK, "set uint16 max");
    expect(iec_node_set_uint(u16, 65536u) != IEC_OK, "uint16 overflow");
    expect(iec_node_get_uint(u16, &uv) == IEC_OK && uv == 65535u, "get uint16");
  }
  {
    IecNode *tc = iec_model_find(m, "DEMOLD0/GGIO1.Tap.setVal");
    uint32_t bits = 0;
    int bl = 0;
    expect(tc && iec_node_kind(tc) == IEC_KIND_BITSTR, "tcmd kind");
    expect(iec_node_bit_len(tc) == 2, "tcmd width");
    expect(iec_node_set_bitstr(tc, 0, 2) == IEC_OK, "tcmd stop");
    expect(iec_node_set_bitstr(tc, 1, 2) == IEC_OK, "tcmd higher");
    expect(iec_node_set_bitstr(tc, 2, 2) == IEC_OK, "tcmd lower");
    expect(iec_node_set_bitstr(tc, 3, 2) == IEC_OK, "tcmd reserved");
    expect(iec_node_get_bitstr(tc, &bits, &bl) == IEC_OK && bits == 3 && bl == 2, "get tcmd");
    expect(iec_node_set_bitstr(tc, 1, 13) != IEC_OK, "tcmd width");
    expect(iec_node_substitute_bitstr(tc, 1, 1, 2, 0) == IEC_OK, "sub tcmd on");
    expect(iec_node_get_bitstr(tc, &bits, &bl) == IEC_OK && bits == 1, "get sub tcmd");
    expect(iec_node_substitute_bitstr(tc, 0, 0, 2, 0) == IEC_OK, "sub tcmd off");
    expect(iec_node_get_bitstr(tc, &bits, &bl) == IEC_OK && bits == 3, "tcmd restored");
  }
  {
    IecNode *bs = iec_model_find(m, "DEMOLD0/GGIO1.Bits.stVal");
    uint8_t wr[5] = {0x80, 0x00, 0x00, 0x00, 0x01};
    uint8_t rd[8];
    int bl = 0;
    memset(rd, 0, sizeof(rd));
    expect(bs && iec_node_kind(bs) == IEC_KIND_BITSTR, "bitstr kind");
    expect(iec_node_bit_len(bs) == 40, "bitstr width 40");
    expect(iec_node_set_bitstr(bs, 1, 40) != IEC_OK, "uint32 bitstr over 32");
    expect(iec_node_set_bitstr_bytes(bs, wr, 40) == IEC_OK, "set bitstr 40");
    expect(iec_node_get_bitstr_bytes(bs, rd, sizeof(rd), &bl) == IEC_OK && bl == 40 &&
               rd[0] == 0x80 && rd[4] == 0x01,
           "get bitstr 40");
    expect(iec_node_set_bitstr_bytes(bs, wr, 39) != IEC_OK, "bitstr width mismatch");
    expect(iec_node_substitute_bitstr_bytes(bs, 1, wr, 40, 0) == IEC_OK, "sub bitstr 40");
    memset(rd, 0, sizeof(rd));
    expect(iec_node_get_bitstr_bytes(bs, rd, sizeof(rd), &bl) == IEC_OK && rd[0] == 0x80, "get sub bitstr 40");
    expect(iec_node_substitute_bitstr_bytes(bs, 0, NULL, 0, 0) == IEC_OK, "sub bitstr 40 off");
  }
  {
    IecNode *vs = iec_model_find(m, "DEMOLD0/LLN0.SetS.setVal");
    IecNode *u8 = iec_model_find(m, "DEMOLD0/GGIO1.NamU.setVal");
    char stack[8];
    memcpy(stack, "copied", 7);
    stack[7] = 0;
    expect(vs && iec_node_vis_max(vs) == 64, "vis64 max");
    expect(u8 && iec_node_vis_max(u8) == 255, "unicode255 max");
    expect(vs && iec_node_set_vis(vs, stack) == IEC_OK, "set vis copy");
    stack[0] = 'X';
    expect(iec_node_vis(vs) && strcmp(iec_node_vis(vs), "copied") == 0, "vis arena");
  }
  {
    IecNode *v32 = iec_model_find(m, "DEMOLD0/GGIO1.Nam32.setVal");
    IecNode *cur = iec_model_find(m, "DEMOLD0/GGIO1.Cur.setVal");
    char long32[34];
    memset(long32, 'a', 32);
    long32[32] = 0;
    expect(v32 && iec_node_vis_max(v32) == 32, "vis32 max");
    expect(iec_node_set_vis(v32, long32) == IEC_OK, "set vis32");
    long32[32] = 'x';
    long32[33] = 0;
    expect(iec_node_set_vis(v32, long32) != IEC_OK, "vis32 overflow");
    expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$SP$Nam32$setVal",
                               (const uint8_t *)"\x8a\x82\x00\x01\x01", 5) != IEC_OK,
           "vis control byte");
    expect(iec_model_data_write(m, "DEMOLD0", "GGIO1$SP$Nam32$setVal",
                               (const uint8_t *)"\x8a\x82\x00\x01n", 5) == IEC_OK,
           "vis good write");
    expect(iec_model_data_write(m, "DEMOLD0", "LLN0$BR$brcb01$RptID",
                               (const uint8_t *)"\x8a\x82\x00\x01\x01", 5) != IEC_OK,
           "rptid control byte");
    expect(cur && iec_node_vis_max(cur) == 3, "currency max");
    expect(iec_node_set_vis(cur, "CNY") == IEC_OK, "set currency");
    expect(iec_node_set_vis(cur, "CNYX") != IEC_OK, "currency overflow");
  }
  {
    IecNode *obj = iec_model_find(m, "DEMOLD0/GGIO1.Obj.setSrcRef");
    char r129[131];
    memset(r129, 'A', 129);
    r129[129] = 0;
    expect(obj && iec_node_kind(obj) == IEC_KIND_VIS, "objref kind");
    expect(iec_node_vis_max(obj) == 129, "objref max");
    expect(iec_node_set_vis(obj, r129) == IEC_OK, "set objref 129");
    r129[129] = 'B';
    r129[130] = 0;
    expect(iec_node_set_vis(obj, r129) != IEC_OK, "objref overflow");
    expect(iec_node_set_vis(obj, "DEMOLD0/LLN0.SetA") == IEC_OK, "set objref");
    expect(iec_node_vis(obj) && strcmp(iec_node_vis(obj), "DEMOLD0/LLN0.SetA") == 0, "get objref");
  }
  {
    IecNode *ent = iec_model_find(m, "DEMOLD0/GGIO1.Ent.setVal");
    IecNode *bin = iec_model_find(m, "DEMOLD0/GGIO1.Bin.setVal");
    uint8_t utc[8];
    uint8_t oct[8];
    size_t on = 0;
    memset(utc, 0, 8);
    utc[3] = 42;
    expect(ent && iec_node_kind(ent) == IEC_KIND_BTIME, "entrytime kind");
    expect(iec_node_set_utc(ent, utc) == IEC_OK, "set entrytime");
    expect(iec_node_get_utc(ent, utc) == IEC_OK && utc[3] == 42, "get entrytime");
    expect(bin && iec_node_set_octet(bin, utc, 8) == IEC_OK, "set octet8");
    expect(iec_node_get_octet(bin, oct, sizeof(oct), &on) == IEC_OK && on == 8 && oct[3] == 42, "get octet8");
    expect(iec_node_octet_max(NULL) == 0, "octet max null");
    expect(iec_node_octet_max(bin) == 8, "octet8 max");
    {
      uint8_t over[9];
      memset(over, 1, 9);
      expect(iec_node_set_octet(bin, over, 9) != IEC_OK, "octet8 overflow");
    }
    {
      IecNode *oid = iec_model_find(m, "DEMOLD0/LLN0.SpcTrk.orIdent");
      uint8_t b64[65];
      memset(b64, 0x5A, 65);
      expect(oid && iec_node_octet_max(oid) == 64, "octet64 max");
      expect(iec_node_set_octet(oid, b64, 64) == IEC_OK, "set octet64");
      expect(iec_node_set_octet(oid, b64, 65) != IEC_OK, "octet64 overflow");
    }
    {
      uint8_t su[8];
      memset(su, 7, 8);
      expect(iec_node_substitute_octet(bin, 1, su, 8, 0) == IEC_OK, "sub octet on");
      expect(iec_node_get_octet(bin, oct, sizeof(oct), &on) == IEC_OK && on == 8 && oct[0] == 7, "get sub octet");
      expect(iec_node_substitute_octet(bin, 0, NULL, 0, 0) == IEC_OK, "sub octet off");
      expect(iec_node_get_octet(bin, oct, sizeof(oct), &on) == IEC_OK && on == 8 && oct[3] == 42, "octet restored");
      expect(iec_node_substitute_octet(bin, 1, su, 9, 0) != IEC_OK, "sub octet overflow");
    }
  }
  {
    IecNode *cm_mod = iec_model_find(m, "DEMOLD0/LLN0.Mod.ctlModel");
    IecNode *st = iec_model_find(m, "DEMOLD0/LLN0.Mod.stVal");
    IecCtlCmd ic;
    int32_t iv = 0;
    memset(&ic, 0, sizeof(ic));
    ic.int_valid = 1;
    ic.int_value = 3;
    ic.client_id = 1;
    ic.or_cat = 3;
    ic.or_ident[0] = 9;
    ic.or_len = 1;
    expect(cm_mod && iec_node_set_int(cm_mod, IEC_CTL_DIRECT_NORMAL) == IEC_OK, "mod direct");
    expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) == IEC_OK, "operate int");
    expect(st && iec_node_get_int(st, &iv) == IEC_OK && iv == 3, "inc stVal");
    {
      IecNode *beh = iec_model_find(m, "DEMOLD0/LLN0.Beh.stVal");
      expect(beh && iec_node_set_int(beh, IEC_BEH_OFF) == IEC_OK, "beh off");
      expect(iec_model_ld_beh(m, "DEMOLD0") == IEC_BEH_OFF, "ld beh off");
      cause = 0;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK, "off blocks");
      expect(cause == IEC_CAUSE_BLOCKED_BY_MODE, "cause mode");
      expect(iec_node_set_int(beh, IEC_BEH_TEST) == IEC_OK, "beh test");
      ic.test = 0;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK, "test needs Test");
      ic.test = 1;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) == IEC_OK, "test operate");
      expect(iec_node_set_int(beh, IEC_BEH_ON) == IEC_OK, "beh on");
      ic.test = 1;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK, "on rejects Test");
      ic.test = 0;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK &&
                 cause == IEC_CAUSE_POSITION_REACHED,
             "position reached");
      ic.int_value = 4;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) == IEC_OK, "on operate");
      expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "ed1 no testmode");
      expect(iec_node_set_int(beh, IEC_BEH_OFF) == IEC_OK, "ed1 beh off");
      ic.int_value = 5;
      expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) == IEC_OK, "ed1 ignore beh");
      expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "back ed2.1");
      expect(iec_node_set_int(beh, IEC_BEH_ON) == IEC_OK, "beh restore on");
      {
        IecNode *loc = iec_model_find(m, "DEMOLD0/LLN0.Loc.stVal");
        IecNode *hl = iec_model_find(m, "DEMOLD0/LLN0.Health.stVal");
        expect(loc && hl, "loc health leaves");
        expect(iec_model_ld_loc(m, "DEMOLD0") == 0, "ld loc remote");
        expect(iec_model_ld_health(m, "DEMOLD0") == IEC_HEALTH_OK, "ld health ok");
        expect(iec_node_set_bool(loc, 1) == IEC_OK, "loc local");
        cause = 0;
        expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK, "loc blocks");
        expect(cause == IEC_CAUSE_BLOCKED_BY_SWITCHING, "cause loc");
        expect(iec_node_set_bool(loc, 0) == IEC_OK, "loc remote");
        expect(iec_node_set_int(hl, IEC_HEALTH_ALARM) == IEC_OK, "health alarm");
        cause = 0;
        expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) != IEC_OK, "health blocks");
        expect(cause == IEC_CAUSE_BLOCKED_BY_HEALTH, "cause health");
        expect(iec_node_set_int(hl, IEC_HEALTH_OK) == IEC_OK, "health ok");
        ic.int_value = 1;
        expect(iec_control_operate(m, "DEMOLD0/LLN0.Mod", &ic, &cause) == IEC_OK, "after loc health");
      }
    }
  }
  expect(iec_log_write(m, "LLN0", "trip") == IEC_OK && iec_log_count(m, "LLN0") == 1, "log");
  {
    char logbuf[256];
    char names[128];
    uint8_t after0[4] = {0, 0, 0, 0};
    expect(iec_log_read(NULL, "LLN0", logbuf, sizeof(logbuf)) == IEC_ERR_ARG, "log read null");
    expect(iec_log_read(m, "NOLOG", logbuf, sizeof(logbuf)) == IEC_ERR_NOT_FOUND, "log read missing");
    expect(iec_log_read(m, "LLN0", logbuf, sizeof(logbuf)) == IEC_OK && strstr(logbuf, "trip") != NULL, "log read");
    expect(iec_log_after(m, "LLN0", after0, 4, logbuf, sizeof(logbuf)) == IEC_OK && logbuf[0] == 0, "log after first");
    expect(iec_log_after(m, "LLN0", after0, 3, logbuf, sizeof(logbuf)) == IEC_ERR_ARG, "log after bad id");
    expect(iec_log_names(m, names, sizeof(names)) == IEC_OK && strstr(names, "LLN0") != NULL, "log names");
    expect(iec_log_by_time(m, "LLN0", 0, 0xffffffffu, logbuf, sizeof(logbuf)) == IEC_OK && strstr(logbuf, "trip") != NULL,
           "log by time");
    {
      uint8_t vars[1024];
      size_t vn = 99;
      IecNode *ind = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
      int bv = 0;
      expect(iec_log_vars(NULL, "LLN0", vars, sizeof(vars), &vn) == IEC_ERR_ARG, "log vars null");
      expect(iec_log_vars(m, "LLN0", vars, sizeof(vars), &vn) == IEC_OK && vn == 0, "log vars empty write");
      expect(ind && iec_node_get_bool(ind, &bv) == IEC_OK, "ind before log vars");
      expect(iec_node_set_bool(ind, bv ? 0 : 1) == IEC_OK, "ind change logs");
      expect(iec_log_vars(m, "LLN0", vars, sizeof(vars), &vn) == IEC_OK && vn > 0, "log vars after change");
      expect(iec_node_set_bool(ind, bv) == IEC_OK, "ind restore after log vars");
    }
  }
  expect(iec_file_add(m, "wave.cfg", "abc", 3) == IEC_OK, "file");
  {
    char badn[8];
    badn[0] = 'w';
    badn[1] = 0x01;
    badn[2] = 0;
    expect(iec_file_add(m, badn, "abc", 3) != IEC_OK, "file name control");
    expect(iec_file_add(m, "", "abc", 3) != IEC_OK, "file empty name");
  }
  expect(iec_file_rename(m, "wave.cfg", "wave2.cfg") == IEC_OK, "rename");
  {
    const uint8_t *p = NULL;
    size_t ln = 0;
    char fname[64];
    char fdir[128];
    uint32_t sz = 0, mt = 0;
    expect(iec_file_get(m, "wave2.cfg", &p, &ln) == IEC_OK && ln == 3, "renamed");
    expect(iec_file_count(NULL) == 0, "file count null");
    expect(iec_file_count(m) >= 1, "file count");
    expect(iec_file_name(m, 0, fname, sizeof(fname)) == IEC_OK && fname[0] != 0, "file name");
    expect(iec_file_dir(m, fdir, sizeof(fdir)) == IEC_OK && strstr(fdir, "wave2.cfg") != NULL, "file dir");
    expect(iec_file_attr(m, "wave2.cfg", &sz, &mt) == IEC_OK && sz == 3, "file attr");
    expect(iec_file_obtain(NULL, "wave2.cfg", "wave3.cfg") == IEC_ERR_ARG, "file obtain null");
    expect(iec_file_obtain(m, "missing.cfg", "wave3.cfg") == IEC_ERR_NOT_FOUND, "file obtain missing");
    expect(iec_file_obtain(m, "wave2.cfg", "wave2.cfg") == IEC_ERR_ARG, "file obtain same");
    expect(iec_file_obtain(m, "wave2.cfg", "wave3.cfg") == IEC_OK, "file obtain");
    expect(iec_file_obtain(m, "wave2.cfg", "wave3.cfg") == IEC_ERR_STATE, "file obtain dest exists");
    expect(iec_file_get(m, "wave3.cfg", &p, &ln) == IEC_OK && ln == 3, "file obtain copy");
  }
  iec_node_set_int(cm, IEC_CTL_DIRECT_NORMAL);
  memset(&cmd, 0, sizeof(cmd));
  cmd.bool_valid = 1;
  cmd.bool_value = 0;
  cmd.client_id = 1;
  cmd.oper_tm_valid = 1;
  iec_time_from_unix(0x7fffffffu, 0, 0, cmd.oper_tm);
  expect(iec_control_operate(m, "DEMOLD0/CSWI1.Pos", &cmd, &cause) == IEC_OK, "time activate");
  {
    int pending = 0;
    uint8_t otm[8];
    expect(iec_control_timed(m, "DEMOLD0/CSWI1.Pos", &pending) == IEC_OK && pending == 1, "ctl timed");
    expect(iec_control_oper_tm(m, "DEMOLD0/CSWI1.Pos", otm) == IEC_OK && memcmp(otm, cmd.oper_tm, 8) == 0, "ctl oper tm");
    expect(iec_control_timed_remain_s(m, "DEMOLD0/CSWI1.Pos") > 0, "ctl timed remain");
  }
  expect(iec_node_get_bitstr(st, &bits, &bl) == IEC_OK && bits == 2, "not yet applied");
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  expect(n && iec_node_set_bool(n, 1) == IEC_OK, "lcb trigger");
  expect(iec_log_count(m, "LLN0") >= 2, "lcb logged");
  iec_model_destroy(m);
}

/* NumOfSG 大于 8 时，第 9 组仍能编辑、确认和激活。 */
static void test_sg_many(const char *path) {
  FILE *fp;
  char *xml;
  char *hit;
  long sz;
  IecModel *m;
  IecNode *n;
  int v = -1;
  fp = fopen(path, "rb");
  expect(fp != NULL, "sg many open");
  if (!fp) return;
  if (fseek(fp, 0, SEEK_END) != 0) {
    fclose(fp);
    expect(0, "sg many seek");
    return;
  }
  sz = ftell(fp);
  rewind(fp);
  xml = (char *)malloc((size_t)sz + 1);
  expect(xml != NULL && sz > 0, "sg many buf");
  if (!xml || sz <= 0) {
    free(xml);
    fclose(fp);
    return;
  }
  if (fread(xml, 1, (size_t)sz, fp) != (size_t)sz) {
    free(xml);
    fclose(fp);
    expect(0, "sg many read");
    return;
  }
  xml[sz] = 0;
  fclose(fp);
  hit = strstr(xml, "numOfSGs=\"2\"");
  expect(hit != NULL, "sg many attr");
  if (hit) hit[10] = '9';
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, xml, strlen(xml)) == IEC_OK, "load 9 sg");
  free(xml);
  if (!m) return;
  expect(iec_sg_count(m) == 9, "nine groups");
  expect(iec_sg_select_edit(m, 9) == IEC_OK, "edit group 9");
  expect(iec_sg_set_bool(m, "DEMOLD0/LLN0.SetA.setVal", 1) == IEC_OK, "set se group 9");
  expect(iec_sg_confirm(m) == IEC_OK, "confirm group 9");
  expect(iec_sg_select_active(m, 9) == IEC_OK, "active group 9");
  expect(iec_sg_get_bool(m, "DEMOLD0/LLN0.SetA.setVal", &v) == IEC_OK && v == 1, "group 9 value");
  n = iec_model_find(m, "DEMOLD0/LLN0.SetA.setVal");
  expect(n && iec_node_get_bool(n, &v) == IEC_OK && v == 1, "node group 9");
  expect(iec_sg_select_active(m, 1) == IEC_OK, "back group 1");
  expect(iec_sg_get_bool(m, "DEMOLD0/LLN0.SetA.setVal", &v) == IEC_OK && v == 0, "group 1 unchanged");
  expect(iec_sg_select_active(m, 10) != IEC_OK, "group 10 rejected");
  iec_model_destroy(m);
}

#ifdef _WIN32
/* 服务端线程，循环 poll，直到 request_stop。 */
static unsigned __stdcall serve(void *p) {
  IecServer *s = (IecServer *)p;
  while (iec_server_running(s)) iec_server_poll(s, 30);
  return 0;
}
#else
/* 服务端线程，循环 poll，直到 request_stop。 */
static void *serve(void *p) {
  IecServer *s = (IecServer *)p;
  while (iec_server_running(s)) iec_server_poll(s, 30);
  return NULL;
}
#endif

/* 两条缓冲里，同步到最旧的 EntryID 后只剩一条，清空后没有。 */
static void test_report_sync(const char *path) {
  IecModel *m = NULL;
  IecNode *n;
  int i, br = -1;
  uint8_t id[8];
  if (load(path, &m) != IEC_OK) return;
  for (i = 0; i < iec_report_count(m); i++)
    if (iec_report_buffered(m, i)) { br = i; break; }
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  iec_node_set_bool(n, 1);
  iec_node_set_bool(n, 0);
  expect(iec_report_buffered_count(m, br) == 2, "two entries");
  expect(iec_report_head_entry(m, br, id) == IEC_OK, "head entry");
  expect(iec_report_sync(m, br, id) == IEC_OK, "sync");
  expect(iec_report_buffered_count(m, br) == 1, "older entry dropped");
  expect(iec_report_purge(m, br) == IEC_OK, "purge");
  expect(iec_report_buffered_count(m, br) == 0, "buffer empty");
  iec_model_destroy(m);
}

/* 分段报告：两个成员分成两段，第一段不把整条从缓冲里拿掉。 */
static void test_report_segment(const char *path) {
  IecModel *m = NULL;
  int i, seg = -1;
  uint8_t buf[1024];
  size_t len = 0;
  if (load(path, &m) != IEC_OK) return;
  for (i = 0; i < iec_report_count(m); i++) {
    const char *id = iec_report_id(m, i);
    if (id && strstr(id, "$RP$seg")) seg = i;
  }
  expect(seg >= 0, "seg report");
  expect(iec_report_enable(m, seg, 1, 1) == IEC_OK, "enable seg");
  expect(iec_report_set_segment_max(m, seg, 1) == IEC_OK, "tiny segment");
  expect(iec_report_gi(m, seg) == IEC_OK, "gi seg");
  expect(iec_report_buffered_count(m, seg) == 1, "one entry");
  expect(iec_report_encode(m, seg, buf, sizeof(buf), &len) == IEC_OK, "first segment");
  {
    IecRptPdu rp;
    uint8_t data[256];
    size_t dn = 0;
    memset(&rp, 0, sizeof(rp));
    expect(iec_report_parse(buf, len, &rp, data, sizeof(data), &dn) == IEC_OK, "parse seg0");
    expect((rp.optflds & IEC_RPT_SEGMENT) != 0 && rp.sub_sq == 0 && rp.more_seg, "subseq 0 more");
  }
  expect(iec_report_buffered_count(m, seg) == 1, "rest stays");
  expect(iec_report_encode(m, seg, buf, sizeof(buf), &len) == IEC_OK, "second segment");
  {
    IecRptPdu rp;
    uint8_t data[256];
    size_t dn = 0;
    memset(&rp, 0, sizeof(rp));
    expect(iec_report_parse(buf, len, &rp, data, sizeof(data), &dn) == IEC_OK, "parse seg1");
    expect((rp.optflds & IEC_RPT_SEGMENT) != 0 && rp.sub_sq == 1 && !rp.more_seg, "subseq 1 last");
  }
  expect(iec_report_buffered_count(m, seg) == 0, "entry done");
  expect(iec_report_set_segment_max(m, seg, 0) == IEC_OK, "default segment");
  expect(iec_report_gi(m, seg) == IEC_OK, "gi fits");
  expect(iec_report_encode(m, seg, buf, sizeof(buf), &len) == IEC_OK, "one segment");
  expect(iec_report_buffered_count(m, seg) == 0, "no remainder");
  iec_model_destroy(m);
}

/* 服务端把使能后的报告放进 MMS 信息报告。使能、EntryID 和清空走写请求。 */
static void test_report_wire(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  IecNode *n;
  int i, br = -1;
  uint8_t buf[2048];
  uint8_t id[8];
  size_t len = 0;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  for (i = 0; i < iec_report_count(m); i++)
    if (iec_report_buffered(m, i)) { br = i; break; }
  n = iec_model_find(m, "DEMOLD0/GGIO1.Ind1.stVal");
  iec_node_set_bool(n, 1);
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "report listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "report thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "report thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_set_osi(c, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "report client osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "report associate");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 1) == IEC_OK, "mms rptena");
  {
    uint8_t own[64];
    size_t on = 0;
    memset(own, 0, sizeof(own));
    expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$BR$brcb01$Owner", own, sizeof(own), &on) == IEC_OK &&
               (on == 4 || on == 16),
           "mms owner ipv4/ipv6");
  }
  expect(iec_client_read_report(c, buf, sizeof(buf), &len) == IEC_OK, "information report");
  if (c && iec_client_last_error(c)[0] && len == 0) fprintf(stderr, "report: %s\n", iec_client_last_error(c));
  expect(len > 4 && buf[0] == 0xA3, "unconfirmed tag");
  expect(memmem_id(buf, len, "RPT"), "list name RPT");
  expect(memmem_id(buf, len, iec_report_id(m, br)), "rpt id on wire");
  expect(iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01", 0xdeu) == IEC_ERR_REJECT, "optflds locked");
  expect(iec_client_report_purge(c, "DEMOLD0", "LLN0$BR$brcb01") != IEC_OK, "purge locked");
  {
    uint8_t zid[8];
    memset(zid, 0, sizeof(zid));
    expect(iec_client_report_sync(c, "DEMOLD0", "LLN0$BR$brcb01", zid) != IEC_OK, "entry locked");
  }
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 0) == IEC_OK, "mms disable");
  expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", 0) == IEC_OK, "mms set 0");
  expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", 1) == IEC_OK, "mms set 1");
  expect(iec_report_buffered_count(m, br) == 2, "two while disabled");
  expect(iec_report_head_entry(m, br, id) == IEC_OK, "head entry");
  expect(iec_client_report_sync(c, "DEMOLD0", "LLN0$BR$brcb01", id) == IEC_OK, "mms entry");
  expect(iec_report_buffered_count(m, br) == 1, "synced over mms");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$PurgeBuf", 1) == IEC_OK, "mms purge");
  expect(iec_report_buffered_count(m, br) == 0, "purged over mms");
  {
    uint32_t u = 0, bits = 0;
    int rv = 0;
    char text[160];
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$BR$brcb01$ConfRev", &u) == IEC_OK && u == 1, "conf rev");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$BR$brcb01$OptFlds", &bits) == IEC_OK && bits == 0xdeu, "optflds");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$BR$brcb01$TrgOps", &bits) == IEC_OK && bits == 0x26u, "trgops");
    expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$BR$brcb01$DatSet", text, sizeof(text)) == IEC_OK &&
               strstr(text, "dsMeas") != NULL,
           "datset");
    expect(iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01", 0x8eu) == IEC_OK, "write opt");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$BR$brcb01$OptFlds", &bits) == IEC_OK && bits == 0x8eu, "opt stored");
    expect(iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01$OptFlds", 0xdeu) == IEC_OK, "restore opt");
    expect(iec_client_report_buftm(c, "DEMOLD0", "LLN0$BR$brcb01", 60000) == IEC_OK, "write buftm");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$BR$brcb01$BufTm", &u) == IEC_OK && u == 60000u, "buftm");
    expect(iec_client_report_rptid(c, "DEMOLD0", "LLN0$BR$brcb01", "BR1") == IEC_OK, "write rptid");
    expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$BR$brcb01$RptID", text, sizeof(text)) == IEC_OK &&
               strcmp(text, "BR1") == 0,
           "rptid");
    {
      char long_id[130];
      IecRcbInfo ri;
      memset(long_id, 'R', 129);
      long_id[129] = 0;
      memset(&ri, 0, sizeof(ri));
      expect(iec_client_report_rptid(c, "DEMOLD0", "LLN0$BR$brcb01", long_id) == IEC_OK, "write rptid 129");
      expect(iec_client_get_rcb(c, "DEMOLD0", "LLN0$BR$brcb01", &ri) == IEC_OK && strcmp(ri.rpt_id, long_id) == 0,
             "get rcb rptid 129");
      expect(iec_client_report_rptid(c, "DEMOLD0", "LLN0$BR$brcb01", "BR1") == IEC_OK, "restore rptid");
    }
    {
      char id130[131];
      memset(id130, 'R', 130);
      id130[130] = 0;
      expect(iec_client_report_rptid(c, "DEMOLD0", "LLN0$BR$brcb01", id130) == IEC_ERR_ARG, "rptid 130");
    }
    expect(iec_client_report_datset(c, "DEMOLD0", "LLN0$BR$brcb01", "none") != IEC_OK, "bad datset");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$RP$urcb01$Resv", 1) == IEC_OK, "reserve");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$RP$urcb01$Resv", &rv) == IEC_OK && rv == 1, "reserved");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$RP$urcb01$Resv", 0) == IEC_OK, "release");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 1) == IEC_OK, "enable again");
    expect(iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01", 0xdeu) != IEC_OK, "opt locked");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 0) == IEC_OK, "disable again");
    expect(iec_client_report_trgops(c, "DEMOLD0", "LLN0$BR$brcb01", 0x16u) == IEC_OK, "write trg");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$BR$brcb01$TrgOps", &bits) == IEC_OK && bits == 0x16u, "trg stored");
    expect(iec_client_report_trgops(c, "DEMOLD0", "LLN0$GO$gcb", 0x16u) != IEC_OK, "trg not goose");
    expect(iec_client_report_buftm(c, "DEMOLD0", "LLN0$GO$gcb", 1) != IEC_OK, "buftm not goose");
    expect(iec_client_report_intgpd(c, "DEMOLD0", "LLN0$BR$brcb01", 20) == IEC_OK, "write intg");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$BR$brcb01$IntgPd", &u) == IEC_OK && u == 20u, "intg");
    expect(iec_client_report_intgpd(c, "DEMOLD0", "LLN0$BR$brcb01$IntgPd", 20) == IEC_OK, "intg path");
  }
  iec_client_destroy(c);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_node_set_bool(n, 0);
  iec_node_set_bool(n, 1);
  expect(iec_report_buffered_count(m, br) == 1, "buftm merges");
  expect(iec_report_purge(m, br) == IEC_OK, "purge merged");
  expect(iec_report_enable(m, br, 1, 1) == IEC_OK, "enable for integrity");
  iec_report_tick(m, 0);
  iec_report_tick(m, 50);
  expect(iec_report_buffered_count(m, br) == 1, "integrity report");
  expect(iec_report_encode(m, br, buf, sizeof(buf), &len) == IEC_OK, "encode integrity");
  {
    const uint8_t reason[] = {0x84, 0x82, 0x00, 0x02, 0x02, 0x08};
    expect(find_pat(buf, len, reason, sizeof(reason)), "integrity reason");
  }
  iec_model_destroy(m);
}

/* 一份 Journal 满 4096 条后丢掉最旧一条，剩下的 EntryID 不变。 */
static void test_log_wrap(void) {
  IecModel *m;
  char t[16];
  char *buf;
  int i;
  uint8_t after2[4] = {0, 0, 0, 2};
  m = iec_model_create();
  expect(m != NULL, "wrap model");
  if (!m) return;
  buf = (char *)malloc(65536);
  expect(buf != NULL, "wrap buf");
  if (!buf) {
    iec_model_destroy(m);
    return;
  }
  for (i = 0; i < 4098; i++) {
    snprintf(t, sizeof(t), "e%d", i);
    if (iec_log_write(m, "WRAP", t) != IEC_OK) {
      expect(0, "wrap write");
      break;
    }
  }
  expect(iec_log_count(m, "WRAP") == 4096, "wrap cap");
  expect(iec_log_read(m, "WRAP", buf, 65536) == IEC_OK, "wrap read");
  expect(strncmp(buf, "e2\n", 3) == 0, "wrap drop first");
  expect(strstr(buf, "e4097") != NULL, "wrap last");
  expect(iec_log_after(m, "WRAP", after2, 4, buf, 65536) == IEC_OK && strncmp(buf, "e3\n", 3) == 0,
         "wrap after eid 2");
  expect(iec_log_clear(m, "WRAP") == IEC_OK && iec_log_count(m, "WRAP") == 0, "wrap clear");
  expect(iec_log_write(m, "WRAP", "again") == IEC_OK, "wrap again");
  expect(iec_log_after(m, "WRAP", after2, 4, buf, 65536) == IEC_OK && buf[0] == 0, "wrap after clear");
  free(buf);
  iec_model_destroy(m);
}

/* 文件和 Journal 份数到上限后，新名字失败；同名文件仍可覆盖。 */
static void test_store_cap(void) {
  IecModel *m;
  char nm[16];
  int i;
  m = iec_model_create();
  expect(m != NULL, "cap model");
  if (!m) return;
  for (i = 0; i < 256; i++) {
    snprintf(nm, sizeof(nm), "f%d", i);
    if (iec_file_add(m, nm, "x", 1) != IEC_OK) {
      expect(0, "cap file fill");
      break;
    }
  }
  expect(iec_file_count(m) == 256, "cap file count");
  expect(iec_file_add(m, "f256", "x", 1) == IEC_ERR_NOMEM, "cap file full");
  expect(iec_file_add(m, "f0", "yy", 2) == IEC_OK, "cap file overwrite");
  for (i = 0; i < 256; i++) {
    snprintf(nm, sizeof(nm), "L%d", i);
    if (iec_log_write(m, nm, "a") != IEC_OK) {
      expect(0, "cap log fill");
      break;
    }
  }
  expect(iec_log_write(m, "L256", "a") == IEC_ERR_STATE, "cap log full");
  expect(iec_log_write(m, "L0", "b") == IEC_OK, "cap log append");
  iec_model_destroy(m);
}

/* 关联断开后放开 URCB、选择、USVCB 和编辑组；BRCB 预留仍保留。 */
static void test_assoc_lost(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  int ur = -1, br = -1, i, n, sel = 0, on = 0;
  int32_t left = 0;
  char item[160];
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  for (i = 0; i < iec_report_count(m); i++) {
    item[0] = 0;
    if (iec_report_item(m, i, item, sizeof(item)) != IEC_OK) continue;
    if (strcmp(item, "LLN0$RP$urcb01") == 0) ur = i;
    if (strcmp(item, "LLN0$BR$brcb01") == 0) br = i;
  }
  expect(ur >= 0 && br >= 0, "assoc lost rcb index");
  expect(iec_node_set_int(iec_model_find(m, "DEMOLD0/CSWI1.Pos.ctlModel"), 2) == IEC_OK, "assoc lost sbo");
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "assoc lost listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "assoc lost thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "assoc lost thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "assoc lost osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "assoc lost connect");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$RP$urcb01$RptEna", 1) == IEC_OK, "assoc lost urcb ena");
  expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$BR$brcb01", 5) == IEC_OK, "assoc lost brcb resv");
  expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 1) == IEC_OK, "assoc lost brcb ena");
  expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 2) == IEC_OK, "assoc lost ctl sbo");
  {
    char sbo[160];
    sbo[0] = 0;
    expect(iec_client_select(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", sbo, sizeof(sbo)) == IEC_OK, "assoc lost select");
  }
  expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$US$usvcb", 0) == IEC_OK, "assoc lost usvcb stop");
  expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$US$usvcb", 1) == IEC_OK, "assoc lost usvcb resv");
  expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$US$usvcb", 1) == IEC_OK, "assoc lost usvcb start");
  expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$SP$SGCB", 8) == IEC_OK, "assoc lost sg resv");
  expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "assoc lost edit sg");
  expect(iec_client_release(c) == IEC_OK, "assoc lost conclude");
  iec_client_destroy(c);
  for (n = 0; n < 100; n++) {
    if (ur >= 0 && !iec_report_enabled(m, ur) && br >= 0 && !iec_report_enabled(m, br)) break;
#ifdef _WIN32
    Sleep(20);
#else
    usleep(20000);
#endif
  }
  expect(ur >= 0 && iec_report_enabled(m, ur) == 0, "assoc lost urcb off");
  expect(ur >= 0 && iec_report_reserved(m, ur, &left) == IEC_OK && left == 0, "assoc lost urcb free");
  expect(br >= 0 && iec_report_enabled(m, br) == 0, "assoc lost brcb off");
  expect(br >= 0 && iec_report_reserved(m, br, &left) == IEC_OK && left >= 1, "assoc lost brcb keep");
  expect(iec_control_selected(m, "DEMOLD0/CSWI1.Pos", &sel, NULL) == IEC_OK && sel == 0, "assoc lost deselect");
  expect(iec_sv_enabled(m, 1) == 0, "assoc lost usvcb off");
  expect(iec_sv_reserved(m, 1, &on) == IEC_OK && on == 0, "assoc lost usvcb free");
  expect(iec_sv_enabled(m, 0) == 1, "assoc lost msvcb keep");
  expect(iec_sg_edit(m) == 0, "assoc lost edit clear");
  expect(iec_sg_resv_tms(m) == 0, "assoc lost sg free");
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);
}

/* SCL 关掉 none 且只要求证书或强认证时，本库关联失败。 */
static void test_auth_unsup(void) {
  static const char certonly[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"A\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"false\" certificate=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  static const char strongonly[] =
      "<?xml version=\"1.0\"?>"
      "<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\" version=\"2007\" revision=\"B\" release=\"4\">"
      "<Header id=\"A\"/>"
      "<IED name=\"X\"><AccessPoint name=\"S1\"><Server><Authentication none=\"false\" strong=\"true\"/>"
      "<LDevice inst=\"LD0\"><LN0 lnClass=\"LLN0\" inst=\"\" lnType=\"LLN0_T\"/></LDevice></Server></AccessPoint></IED>"
      "<DataTypeTemplates><LNodeType id=\"LLN0_T\" lnClass=\"LLN0\">"
      "<DO name=\"Mod\" type=\"SPS_T\"/></LNodeType>"
      "<DOType id=\"SPS_T\" cdc=\"SPS\"><DA name=\"stVal\" fc=\"ST\" bType=\"BOOLEAN\"/></DOType>"
      "</DataTypeTemplates></SCL>";
  IecModel *m;
  IecServer *s;
  IecClient *c;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  m = iec_model_create();
  expect(m && iec_model_load_memory(m, certonly, strlen(certonly)) == IEC_OK, "scl cert only");
  expect(m && (iec_model_auth(m) & IEC_AUTH_CERT) != 0 && (iec_model_auth(m) & IEC_AUTH_NONE) == 0, "auth cert bits");
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "cert listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "cert thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "cert thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "cert associate");
  iec_client_destroy(c);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);

  m = iec_model_create();
  expect(m && iec_model_load_memory(m, strongonly, strlen(strongonly)) == IEC_OK, "scl strong only");
  expect(m && (iec_model_auth(m) & IEC_AUTH_STRONG) != 0 && (iec_model_auth(m) & IEC_AUTH_NONE) == 0, "auth strong bits");
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "strong listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "strong thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "strong thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "strong associate");
  iec_client_destroy(c);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);
}

/* 本库客户端连接本库服务端，读写布尔、浮点并取名字。 */
static void test_mms(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  int v = 0;
  float f = 0;
  char names[16384];
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  if (load(path, &m) != IEC_OK) return;
  expect(iec_file_add(m, "wave.cfg", "abc", 3) == IEC_OK, "add file");
  expect(iec_log_write(m, "LLN0", "trip") == IEC_OK, "add log");
  expect(iec_log_write(m, "LLN0", "alarm") == IEC_OK, "add log2");
  expect(iec_log_write(m, "LLN0", "") != IEC_OK, "log empty annotation");
  expect(iec_log_write(m, "LLN0", "bad\n") != IEC_OK, "log annotation charset");
  s = iec_server_create(m);
  g_assoc = 0;
  iec_server_set_assoc_hook(s, on_assoc, NULL);
  expect(iec_server_set_keepalive(s, IEC_KA_IDLE, IEC_KA_INTVL, IEC_KA_CNT) == IEC_OK, "keepalive");
  expect(iec_server_set_password(s, "secret") == IEC_OK, "server password");
  expect(iec_server_set_osi(s, "0001", "0001", "00000001", NULL, 12) == IEC_OK, "server osi");
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "listen");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_set_keepalive(c, IEC_KA_IDLE, IEC_KA_INTVL, IEC_KA_CNT) == IEC_OK, "client keepalive");
  expect(c && iec_client_set_password(c, "secret") == IEC_OK, "client password");
  expect(iec_client_set_osi(c, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "client osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "associate");
  expect(g_assoc >= 1, "assoc hook");
  expect(iec_server_conn_count(s) >= 1, "conn count");
  if (c && iec_client_last_error(c)[0]) fprintf(stderr, "client: %s\n", iec_client_last_error(c));
  expect(iec_client_max_pdu(c) >= 1024, "negotiated pdu");
  expect(iec_client_outstanding(c) >= 1, "negotiated outstanding");
  expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", 1) == IEC_OK, "mms write");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK && v == 1, "mms read");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1", &v) != IEC_OK, "bool not struct");
  {
    char badd[8], badi[8];
    badd[0] = 'D';
    badd[1] = 0x01;
    badd[2] = 0;
    badi[0] = 'G';
    badi[1] = 0x01;
    badi[2] = 0;
    expect(iec_client_read_bool(c, badd, "GGIO1$ST$Ind1$stVal", &v) != IEC_OK, "mms domain control");
    expect(iec_client_read_bool(c, "DEMOLD0", badi, &v) != IEC_OK, "mms item control");
    expect(iec_client_write_bool(c, "DEMOLD0", badi, 1) != IEC_OK, "mms write item control");
    expect(iec_client_read_bool(c, "", "GGIO1$ST$Ind1$stVal", &v) != IEC_OK, "mms empty domain");
    expect(iec_client_read_bool(c, "DEMOLD0", "", &v) != IEC_OK, "mms empty item");
    {
      int32_t fr0 = 0;
      uint32_t sz0 = 0;
      expect(iec_client_file_open(c, "", &fr0, &sz0) != IEC_OK, "file empty name");
    }
  }
  {
    const char *its[2] = {"GGIO1$ST$Ind1$stVal", "GGIO1$ST$Ind1$stVal"};
    uint8_t raw[64];
    size_t rn = 0;
    const uint8_t onv[] = {0x83, 0x82, 0x00, 0x01, 0x01};
    const uint8_t onv2[] = {0x83, 0x01, 0x01};
    const uint8_t two[] = {0x83, 0x01, 0x01, 0x83, 0x01, 0x01};
    expect(iec_client_read_n(c, "DEMOLD0", its, 2, raw, sizeof(raw), &rn) == IEC_OK && rn >= 6, "read n");
    expect(find_pat(raw, rn, onv, sizeof(onv)) || find_pat(raw, rn, onv2, sizeof(onv2)), "read n bool");
    expect(iec_client_write_n(c, "DEMOLD0", its, 2, two, sizeof(two)) == IEC_OK, "write n");
  }
  expect(iec_client_write_float(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", 12.5f) == IEC_OK, "mms write float");
  expect(iec_client_read_float(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", &f) == IEC_OK && f > 12.0f && f < 13.0f, "mms read float");
  {
    double d = 0;
    expect(iec_client_write_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", 2.718281828) == IEC_OK, "mms write double");
    expect(iec_client_read_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", &d) == IEC_OK && d > 2.718 && d < 2.719,
           "mms read double");
    expect(iec_client_read_double(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", &d) == IEC_OK && d > 12.0 && d < 13.0,
           "read double from float32");
    expect(iec_client_write_double(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", 1.0) != IEC_OK, "double not float32");
  }
  {
    char u[32];
    char kind[16];
    expect(iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", "\xCE\xB1") == IEC_OK, "mms write utf8");
    expect(iec_client_read_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", u, sizeof(u)) == IEC_OK &&
               strcmp(u, "\xCE\xB1") == 0,
           "mms read utf8");
    expect(iec_client_read_utf8(c, "DEMOLD0", "GGIO1$SV$Ind1$subID", u, sizeof(u)) == IEC_OK, "utf8 from vis");
    expect(iec_client_read_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", u, 2) != IEC_OK, "utf8 dest too small");
    expect(iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SV$Ind1$subID", "x") != IEC_OK, "utf8 not vis");
    expect(iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", "\xff") != IEC_OK, "mms utf8 bad");
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", "x") != IEC_OK, "vis not utf8");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$NamU$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "utf8") == 0,
           "data def utf8");
  }
  {
    int64_t z = 0;
    char kind[16];
    expect(iec_client_write_int64(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", ((int64_t)1) << 40) == IEC_OK,
           "mms write int64");
    expect(iec_client_read_int64(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", &z) == IEC_OK && z == (((int64_t)1) << 40),
           "mms read int64");
    expect(iec_client_read_int64(c, "DEMOLD0", "LLN0$ST$Beh$stVal", &z) == IEC_OK, "int64 from int32");
    expect(iec_client_write_int64(c, "DEMOLD0", "LLN0$ST$Beh$stVal", ((int64_t)1) << 40) != IEC_OK, "int64 not int32");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "int") == 0,
           "data def int64");
  }
  {
    uint8_t w[16], r[16];
    char kind[16];
    char text[32];
    memset(w, 0, sizeof(w));
    w[5] = 1;
    expect(iec_client_write_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", w) == IEC_OK, "mms write int128");
    expect(iec_client_read_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", r) == IEC_OK && memcmp(r, w, 16) == 0,
           "mms read int128");
    {
      IecNode *n = iec_model_find(m, "DEMOLD0/GGIO1.Int128.setVal");
      uint8_t sub[16], got[16];
      memset(sub, 0, 16);
      sub[0] = 0x33;
      sub[15] = 0x44;
      expect(n && iec_node_substitute_int128(n, 1, sub, 0) == IEC_OK, "mms sub int128 on");
      memset(got, 0, 16);
      expect(iec_client_read_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", got) == IEC_OK &&
                 memcmp(got, sub, 16) == 0,
             "mms read sub int128");
      expect(iec_node_substitute_int128(n, 0, NULL, 0) == IEC_OK, "mms sub int128 off");
      memset(got, 0, 16);
      expect(iec_client_read_int128(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", got) == IEC_OK &&
                 memcmp(got, w, 16) == 0,
             "mms int128 restored");
    }
    expect(iec_client_write_int64(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", ((int64_t)1) << 40) == IEC_OK,
           "int64 to int128");
    expect(iec_client_read_int64(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", NULL) != IEC_OK, "int128 read needs buf");
    {
      int64_t z = 0;
      expect(iec_client_read_int64(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", &z) == IEC_OK && z == (((int64_t)1) << 40),
             "int128 as int64");
    }
    expect(iec_client_write_int128(c, "DEMOLD0", "GGIO1$SP$Int64$setVal", w) != IEC_OK, "int128 not int64 mms");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "int") == 0,
           "data def int128");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Int128$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "int128") != NULL,
           "type int128");
  }
  {
    uint64_t z = 0;
    char kind[16];
    expect(iec_client_write_uint64(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", ((uint64_t)1) << 40) == IEC_OK,
           "mms write uint64");
    expect(iec_client_read_uint64(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", &z) == IEC_OK && z == (((uint64_t)1) << 40),
           "mms read uint64");
    expect(iec_client_read_uint64(c, "DEMOLD0", "LLN0$SG$SetU$setVal", &z) == IEC_OK, "uint64 from uint32");
    expect(iec_client_write_uint64(c, "DEMOLD0", "GGIO1$SP$UInt32$setVal", ((uint64_t)1) << 40) != IEC_OK,
           "uint64 not uint32");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "uint") == 0,
           "data def uint64");
  }
  {
    uint8_t w[16], r[16];
    char kind[16];
    char text[32];
    memset(w, 0, sizeof(w));
    w[5] = 1;
    expect(iec_client_write_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", w) == IEC_OK, "mms write uint128");
    expect(iec_client_read_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", r) == IEC_OK && memcmp(r, w, 16) == 0,
           "mms read uint128");
    {
      IecNode *n = iec_model_find(m, "DEMOLD0/GGIO1.UInt128.setVal");
      uint8_t sub[16], got[16];
      memset(sub, 0, 16);
      sub[0] = 0x80;
      sub[15] = 0x44;
      expect(n && iec_node_substitute_uint128(n, 1, sub, 0) == IEC_OK, "mms sub uint128 on");
      memset(got, 0, 16);
      expect(iec_client_read_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", got) == IEC_OK &&
                 memcmp(got, sub, 16) == 0,
             "mms read sub uint128");
      expect(iec_node_substitute_uint128(n, 0, NULL, 0) == IEC_OK, "mms sub uint128 off");
      memset(got, 0, 16);
      expect(iec_client_read_uint128(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", got) == IEC_OK &&
                 memcmp(got, w, 16) == 0,
             "mms uint128 restored");
    }
    expect(iec_client_write_uint64(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", ((uint64_t)1) << 40) == IEC_OK,
           "uint64 to uint128");
    {
      uint64_t z = 0;
      expect(iec_client_read_uint64(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", &z) == IEC_OK &&
                 z == (((uint64_t)1) << 40),
             "uint128 as uint64");
    }
    expect(iec_client_write_uint128(c, "DEMOLD0", "GGIO1$SP$UInt64$setVal", w) != IEC_OK, "uint128 not uint64 mms");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "uint") == 0,
           "data def uint128");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$UInt128$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "uint128") != NULL,
           "type uint128");
  }
  {
    int32_t z = 0;
    uint32_t u = 0;
    char text[32];
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int8$setVal", 100) == IEC_OK, "mms write int8");
    expect(iec_client_read_int(c, "DEMOLD0", "GGIO1$SP$Int8$setVal", &z) == IEC_OK && z == 100, "mms read int8");
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int8$setVal", 128) != IEC_OK, "int8 not int32");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt8$setVal", 200) == IEC_OK, "mms write uint8");
    expect(iec_client_read_uint(c, "DEMOLD0", "GGIO1$SP$UInt8$setVal", &u) == IEC_OK && u == 200, "mms read uint8");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt8$setVal", 256) != IEC_OK, "uint8 not uint32");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Int8$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "int8") != NULL,
           "type int8");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$UInt8$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "uint8") != NULL,
           "type uint8");
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int24$setVal", 1000000) == IEC_OK, "mms write int24");
    expect(iec_client_read_int(c, "DEMOLD0", "GGIO1$SP$Int24$setVal", &z) == IEC_OK && z == 1000000, "mms read int24");
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int24$setVal", 8388608) != IEC_OK, "int24 not int32");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt24$setVal", 2000000u) == IEC_OK, "mms write uint24");
    expect(iec_client_read_uint(c, "DEMOLD0", "GGIO1$SP$UInt24$setVal", &u) == IEC_OK && u == 2000000u, "mms read uint24");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt24$setVal", 16777216u) != IEC_OK, "uint24 not uint32");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Int24$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "int24") != NULL,
           "type int24");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$UInt24$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "uint24") != NULL,
           "type uint24");
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int16$setVal", 20000) == IEC_OK, "mms write int16");
    expect(iec_client_read_int(c, "DEMOLD0", "GGIO1$SP$Int16$setVal", &z) == IEC_OK && z == 20000, "mms read int16");
    expect(iec_client_write_int(c, "DEMOLD0", "GGIO1$SP$Int16$setVal", 32768) != IEC_OK, "int16 not int32");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt16$setVal", 40000u) == IEC_OK, "mms write uint16");
    expect(iec_client_read_uint(c, "DEMOLD0", "GGIO1$SP$UInt16$setVal", &u) == IEC_OK && u == 40000u, "mms read uint16");
    expect(iec_client_write_uint(c, "DEMOLD0", "GGIO1$SP$UInt16$setVal", 65536u) != IEC_OK, "uint16 not uint32");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Int16$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "int16") != NULL,
           "type int16");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$UInt16$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "uint16") != NULL,
           "type uint16");
  }
  {
    char v[40];
    char text[32];
    memset(v, 'b', 32);
    v[32] = 0;
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", v) == IEC_OK, "mms write vis32");
    expect(iec_client_read_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", v, sizeof(v)) == IEC_OK && v[0] == 'b',
           "mms read vis32");
    expect(iec_client_read_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", v, 8) != IEC_OK, "vis dest too small");
    memset(v, 'c', 33);
    v[33] = 0;
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", v) != IEC_OK, "vis32 too long");
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", "\x01") != IEC_OK, "mms vis control");
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Cur$setVal", "EUR") == IEC_OK, "mms write currency");
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Cur$setVal", "EURO") != IEC_OK, "currency too long");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Nam32$setVal", text, sizeof(text)) == IEC_OK &&
               strstr(text, "vis32") != NULL,
           "type vis32");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Cur$setVal", text, sizeof(text)) == IEC_OK &&
               strcmp(text, "vis3") == 0,
           "type currency");
    {
      char ref[140];
      memset(ref, 'A', 129);
      ref[129] = 0;
      expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Obj$setSrcRef", ref) == IEC_OK, "mms write objref 129");
      expect(iec_client_read_vis(c, "DEMOLD0", "GGIO1$SP$Obj$setSrcRef", ref, sizeof(ref)) == IEC_OK &&
                 strlen(ref) == 129,
             "mms read objref 129");
      memset(ref, 'B', 130);
      ref[130] = 0;
      expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Obj$setSrcRef", ref) != IEC_OK, "objref too long");
      expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SP$Obj$setSrcRef", "DEMOLD0/LLN0.SetA") == IEC_OK,
             "mms write objref");
      expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$SP$Obj$setSrcRef", text, sizeof(text)) == IEC_OK &&
                 strstr(text, "vis129") != NULL,
             "type objref");
    }
  }
  {
    uint8_t utc[8], utc2[8];
    uint8_t oct[8];
    size_t on = 0;
    char kind[16];
    char text[32];
    uint32_t bits = 0;
    memset(utc, 0, 8);
    utc[3] = 7;
    expect(iec_client_write_utc(c, "DEMOLD0", "GGIO1$ST$Ind1$t", utc) == IEC_OK, "mms write utc");
    expect(iec_client_read_utc(c, "DEMOLD0", "GGIO1$ST$Ind1$t", utc2) == IEC_OK && utc2[3] == 7, "mms read utc");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$ST$Ind1$t", kind, sizeof(kind)) == IEC_OK && strcmp(kind, "utc") == 0,
           "data def utc");
    iec_time_from_unix(441763200u + 100, 0, 0, utc);
    expect(iec_client_write_utc(c, "DEMOLD0", "GGIO1$SP$Ent$setVal", utc) == IEC_OK, "mms write entrytime");
    expect(iec_client_read_utc(c, "DEMOLD0", "GGIO1$SP$Ent$setVal", utc2) == IEC_OK && iec_time_to_unix(utc2) == 441763200u + 100,
           "mms read entrytime");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$Ent$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "btime") == 0,
           "data def btime");
    expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", utc, 8) == IEC_OK, "mms write octet");
    {
      uint8_t over[9];
      memset(over, 1, 9);
      expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", over, 9) != IEC_OK, "mms octet overflow");
    }
    expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", utc, 2) == IEC_OK, "octet8 short still ok");
    expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", utc, 8) == IEC_OK, "mms write octet restore");
    expect(iec_client_read_octets(c, "DEMOLD0", "GGIO1$SP$Bin$setVal", oct, sizeof(oct), &on) == IEC_OK && on == 8,
           "mms read octet");
    expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$ST$Ind1$q", 5, 13) == IEC_OK, "mms write q");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "GGIO1$ST$Ind1$q", &bits) == IEC_OK && bits == 5, "mms read q");
    expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", 2, 2) == IEC_OK, "mms write tcmd");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", &bits) == IEC_OK && bits == 2, "mms read tcmd");
    expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", 1, 13) != IEC_OK, "tcmd not quality");
    expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", 4, 2) != IEC_OK, "bitstr bits overflow");
    {
      uint8_t wr[5] = {0x20, 0x00, 0x00, 0x00, 0x04};
      uint8_t rd[8];
      int nbit = 0;
      memset(rd, 0, sizeof(rd));
      expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$ST$Bits$stVal", 1, 40) != IEC_OK, "mms uint32 bitstr over 32");
      expect(iec_client_write_bitstr_bytes(c, "DEMOLD0", "GGIO1$ST$Bits$stVal", wr, 40) == IEC_OK, "mms write bitstr 40");
      expect(iec_client_read_bitstr_bytes(c, "DEMOLD0", "GGIO1$ST$Bits$stVal", rd, sizeof(rd), &nbit) == IEC_OK &&
                 nbit == 40 && rd[0] == 0x20 && rd[4] == 0x04,
             "mms read bitstr 40");
    }
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$SP$Tap$setVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "bitstr") == 0,
           "data def tcmd");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$ST$Bits$stVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "bitstr") == 0,
           "data def bitstr");
    expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", text, sizeof(text)) == IEC_OK &&
               strstr(text, "float11") != NULL,
           "type float64");
    expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$ST$Ind1$t", utc, 8) != IEC_OK, "octet not utc");
  }
  expect(iec_client_names(c, "DEMOLD0", names, sizeof(names)) == IEC_OK, "names");
  expect(strstr(names, "GGIO1$ST$Ind1") != NULL, "name list has Ind1");
  expect(strstr(names, "LLN0$GO$gcb$GoEna") != NULL, "name list has gocb attr");
  expect(strstr(names, "LLN0$MS$svcb$SvCBRef") != NULL, "name list has svcb ref");
  {
    char dir[512];
    expect(iec_client_directory(c, IEC_DIR_LD, dir, sizeof(dir)) == IEC_OK && strstr(dir, "DEMOLD0"), "dir ld");
    expect(iec_client_names_of(c, "DEMOLD0", IEC_NAME_DATASET, dir, sizeof(dir)) == IEC_OK &&
               strstr(dir, "dsMeas"),
           "names of dataset");
  }
  {
    char lnd[4096];
    char kind[16];
    expect(iec_client_ln_dir(c, "DEMOLD0", lnd, sizeof(lnd)) == IEC_OK, "ln dir");
    {
      char tiny[2];
      expect(iec_client_ln_dir(c, "DEMOLD0", tiny, sizeof(tiny)) == IEC_ERR_ARG, "ln dir tiny");
    }
    expect(strstr(lnd, "LLN0") != NULL, "ln LLN0");
    expect(strstr(lnd, "GGIO1") != NULL, "ln GGIO1");
    expect(strstr(lnd, "CSWI1") != NULL, "ln CSWI1");
    expect(iec_client_ln_objects(c, "DEMOLD0", "GGIO1", IEC_LN_DATA, lnd, sizeof(lnd)) == IEC_OK, "ln data");
    expect(strstr(lnd, "GGIO1$ST$Ind1") != NULL, "ln data Ind1");
    expect(strstr(lnd, "GGIO1$SV$Ind1") != NULL, "ln data sub");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_DATA, lnd, sizeof(lnd)) == IEC_OK, "ln0 data");
    expect(strstr(lnd, "LLN0$SR$SpcTrk") != NULL, "ln data sr");
    expect(strstr(lnd, "$BR$") == NULL && strstr(lnd, "$GO$") == NULL, "ln data no cb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_BRCB, lnd, sizeof(lnd)) == IEC_OK, "ln brcb");
    expect(strstr(lnd, "LLN0$BR$") != NULL, "ln has brcb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_GOCB, lnd, sizeof(lnd)) == IEC_OK, "ln gocb");
    expect(strstr(lnd, "LLN0$GO$gcb") != NULL, "ln has gocb");
    expect(strstr(lnd, "GoEna") == NULL, "ln gocb no attr");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_DATASET, lnd, sizeof(lnd)) == IEC_OK, "ln dataset");
    expect(strstr(lnd, "LLN0$dsMeas") != NULL, "ln has dsMeas");
    expect(iec_client_data_dir(c, "DEMOLD0", "GGIO1$ST$Ind1", lnd, sizeof(lnd)) == IEC_OK, "data dir");
    expect(strstr(lnd, "stVal") != NULL && strstr(lnd, "q") != NULL, "data dir attrs");
    expect(iec_client_data_dir(c, "DEMOLD0", "LLN0$GO$gcb", lnd, sizeof(lnd)) == IEC_OK && strstr(lnd, "GoEna") != NULL,
           "client gocb dir");
    expect(iec_client_data_dir(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress", lnd, sizeof(lnd)) == IEC_OK &&
               strstr(lnd, "PRIORITY") != NULL,
           "client gocb phy dir");
    expect(iec_client_data_dir(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", lnd, sizeof(lnd)) == IEC_OK && lnd[0] == 0,
           "client leaf dir empty");
    expect(iec_client_data_dir(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$Addr", lnd, sizeof(lnd)) == IEC_OK && lnd[0] == 0,
           "client phy addr dir empty");
    expect(iec_client_data_def(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$APPID", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "uint") == 0,
           "client gocb phy appid def");
    expect(iec_client_data_def(c, "DEMOLD0", "LLN0$MS$svcb", kind, sizeof(kind)) == IEC_OK && strcmp(kind, "struct") == 0,
           "client svcb def");
    expect(iec_client_data_dir(c, "DEMOLD0", "GGIO1", lnd, sizeof(lnd)) == IEC_OK, "all data def");
    expect(strstr(lnd, "GGIO1$ST$Ind1") != NULL, "all data def Ind1");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_USVCB, lnd, sizeof(lnd)) == IEC_OK, "ln usvcb");
    expect(strstr(lnd, "LLN0$US$usvcb") != NULL, "ln has usvcb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_URCB, lnd, sizeof(lnd)) == IEC_OK, "ln urcb");
    expect(strstr(lnd, "LLN0$RP$urcb01") != NULL, "ln has urcb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_LCB, lnd, sizeof(lnd)) == IEC_OK, "ln lcb");
    expect(strstr(lnd, "LLN0$LG$lcb") != NULL, "ln has lcb");
    {
      char badln[8];
      badln[0] = 'L';
      badln[1] = 0x01;
      badln[2] = 0;
      expect(iec_client_ln_objects(c, "DEMOLD0", badln, IEC_LN_LCB, lnd, sizeof(lnd)) != IEC_OK, "ln objects control");
    }
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_SGCB, lnd, sizeof(lnd)) == IEC_OK, "ln sgcb");
    expect(strstr(lnd, "LLN0$SP$SGCB") != NULL, "ln has sgcb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_MSVCB, lnd, sizeof(lnd)) == IEC_OK, "ln msvcb");
    expect(strstr(lnd, "LLN0$MS$svcb") != NULL, "ln has msvcb");
    expect(iec_client_ln_objects(c, "DEMOLD0", "LLN0", IEC_LN_LOG, lnd, sizeof(lnd)) == IEC_OK, "ln log");
    expect(strstr(lnd, "LLN0") != NULL, "ln has log");
    {
      char cbs[512];
      expect(iec_client_all_cb(c, "DEMOLD0", "LLN0", cbs, sizeof(cbs)) == IEC_OK, "all cb");
      expect(strstr(cbs, "LLN0$BR$") && strstr(cbs, "LLN0$GO$gcb") && strstr(cbs, "LLN0$MS$svcb") &&
                 strstr(cbs, "LLN0$US$usvcb") && strstr(cbs, "LLN0$LG$lcb") && strstr(cbs, "LLN0$SP$SGCB"),
             "all cb kinds");
      {
        uint8_t vals[512];
        size_t vn = 0;
        expect(iec_client_all_cb_values(c, "DEMOLD0", "LLN0", vals, sizeof(vals), &vn) == IEC_OK && vn > 0,
               "all cb values");
      }
    }
    {
      uint8_t all[4096];
      size_t an = 0;
      const uint8_t onv[] = {0x83, 0x82, 0x00, 0x01, 0x01};
      uint8_t utc[8];
      expect(iec_client_read_all(c, "DEMOLD0", "GGIO1", all, sizeof(all), &an) == IEC_OK && an > 0, "get all");
      expect(find_pat(all, an, onv, sizeof(onv)), "all has bool 1");
      expect(iec_client_read_utc(c, "DEMOLD0", "GGIO1$ST$Ind1$t", utc) == IEC_OK, "read utc");
    }
    {
      char ref[160];
      int gi = -1;
      expect(iec_client_goose_ref(c, "DEMOLD0", "LLN0$GO$gcb", 0, ref, sizeof(ref)) == IEC_OK, "goose ref");
      expect(strstr(ref, "Ind1") != NULL, "goose first member");
      expect(iec_client_goose_element(c, "DEMOLD0", "LLN0$GO$gcb", ref, &gi) == IEC_OK && gi == 0, "goose element");
      expect(iec_client_sv_ref(c, "DEMOLD0", "LLN0$MS$svcb", 0, ref, sizeof(ref)) == IEC_OK, "sv ref");
      expect(iec_client_sv_element(c, "DEMOLD0", "LLN0$MS$svcb", ref, &gi) == IEC_OK && gi == 0, "sv element");
    }
  }
  expect(strstr(names, "LLN0$SP$SGCB") != NULL, "name list has SGCB");
  expect(strstr(names, "GGIO1$SV$Ind1") != NULL, "name list has substitution");
  expect(strstr(names, "LLN0$LG$lcb") != NULL, "name list has LCB");
  {
    char dir[512];
    char logb[256];
    uint8_t chunk[16];
    int32_t frsm = 0;
    uint32_t sz = 0;
    size_t rn = 0;
    int more = 1;
    expect(iec_client_file_dir(c, dir, sizeof(dir)) == IEC_OK && strstr(dir, "wave.cfg"), "file dir");
    {
      char badf[8];
      int32_t badid = 0;
      badf[0] = 'w';
      badf[1] = 0x01;
      badf[2] = 0;
      expect(iec_client_file_open(c, badf, &badid, &sz) != IEC_OK, "file open control");
    }
    {
      uint32_t mt = 0;
      expect(iec_client_file_attr(c, "wave.cfg", &sz, &mt) == IEC_OK && sz == 3 && mt != 0, "file attr");
    }
    {
      uint8_t got[16];
      size_t gn = 0;
      expect(iec_client_file_get(c, "wave.cfg", got, sizeof(got), &gn) == IEC_OK && gn == 3, "get file");
      expect(memcmp(got, "abc", 3) == 0, "get file bytes");
    }
    expect(iec_client_file_obtain(c, "wave.cfg", "copy.cfg") == IEC_OK, "obtain file");
    expect(iec_client_file_add(c, "ied.cid", "CID", 3) == IEC_OK, "client file");
    expect(iec_client_file_obtain(c, "no-client.cfg", "miss.cid") != IEC_OK, "setfile missing");
    {
      char vendor[64], mdl[64], rev[32];
      expect(iec_client_identify(c, vendor, sizeof(vendor), mdl, sizeof(mdl), rev, sizeof(rev)) == IEC_OK,
             "setfile missing keeps assoc");
    }
    expect(iec_client_file_obtain(c, "ied.cid", "down.cid") == IEC_OK, "setfile pull");
    {
      const uint8_t *blob = NULL;
      size_t bl = 0;
      expect(iec_file_get(m, "down.cid", &blob, &bl) == IEC_OK && bl == 3 && blob && memcmp(blob, "CID", 3) == 0,
             "pulled cid");
    }
    {
      int32_t a = 0, b = 0;
      uint32_t sa = 0, sb = 0;
      expect(iec_client_file_open(c, "wave.cfg", &a, &sa) == IEC_OK, "open a");
      expect(iec_client_file_open(c, "copy.cfg", &b, &sb) == IEC_OK && a != b, "open b");
      expect(iec_client_file_close(c, a) == IEC_OK && iec_client_file_close(c, b) == IEC_OK, "close two");
    }
    {
      int32_t ids[5];
      uint32_t szs[5];
      int i, j;
      char nm[16];
      for (i = 0; i < 5; i++) {
        snprintf(nm, sizeof(nm), "slot%d.cfg", i);
        expect(iec_file_add(m, nm, "x", 1) == IEC_OK, "add slot file");
        expect(iec_client_file_open(c, nm, &ids[i], &szs[i]) == IEC_OK && szs[i] == 1, "open five");
        for (j = 0; j < i; j++) expect(ids[i] != ids[j], "frsm distinct");
      }
      for (i = 0; i < 5; i++) expect(iec_client_file_close(c, ids[i]) == IEC_OK, "close five");
      for (i = 0; i < 5; i++) {
        snprintf(nm, sizeof(nm), "slot%d.cfg", i);
        expect(iec_client_file_delete(c, nm) == IEC_OK, "delete slot file");
      }
    }
    expect(iec_client_file_attr(c, "copy.cfg", &sz, NULL) == IEC_OK && sz == 3, "obtained attr");
    expect(iec_client_file_open(c, "no-such.cfg", &frsm, &sz) == IEC_ERR_NOT_FOUND, "file open missing");
    expect(iec_client_file_open(c, "wave.cfg", &frsm, &sz) == IEC_OK && sz == 3, "file open");
    expect(iec_client_file_read(c, frsm, chunk, sizeof(chunk), &rn, &more) == IEC_OK && rn == 3 && more == 0,
           "file read"); /* 本库 moreFollows 是 1 字节 BOOLEAN */
    expect(memcmp(chunk, "abc", 3) == 0, "file bytes");
    expect(iec_client_file_close(c, frsm) == IEC_OK, "file close");
    expect(iec_client_file_rename(c, "wave.cfg", "wave2.cfg") == IEC_OK, "file rename");
    expect(iec_client_file_dir(c, dir, sizeof(dir)) == IEC_OK && strstr(dir, "wave2.cfg"), "renamed dir");
    expect(iec_client_log_read(c, "LLN0", logb, sizeof(logb)) == IEC_OK && strstr(logb, "trip"), "log read");
    expect(strstr(logb, "alarm") != NULL, "log has second");
    expect(iec_log_write(m, "LLN0", "x") == IEC_OK, "log one char");
    expect(iec_client_log_read(c, "LLN0", logb, sizeof(logb)) == IEC_OK && strstr(logb, "x") != NULL, "log one char read");
    {
      uint8_t jv[2048];
      size_t jn = 0;
      expect(iec_client_log_vars(c, "LLN0", jv, sizeof(jv), &jn) == IEC_OK, "client log vars");
    }
    {
      uint8_t eid[4] = {0, 0, 0, 0};
      char after[256];
      expect(iec_client_log_names(c, dir, sizeof(dir)) == IEC_OK && strstr(dir, "LLN0"), "log names");
      expect(iec_client_log_after(c, "LLN0", eid, sizeof(eid), after, sizeof(after)) == IEC_OK, "log after");
      expect(strstr(after, "alarm") != NULL, "after has later");
      expect(strstr(after, "trip") == NULL, "after skips first");
      {
        uint8_t eid8[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        expect(iec_client_log_after(c, "LLN0", eid8, sizeof(eid8), after, sizeof(after)) == IEC_OK, "log after 8");
        expect(strstr(after, "alarm") != NULL, "after 8 has later");
      }
      expect(iec_client_log_by_time(c, "LLN0", 0, 0xffffffffu, after, sizeof(after)) == IEC_OK,
             "log by time"); /* 起止是成对的 6 字节 BinaryTime */
      expect(strstr(after, "alarm") != NULL, "time window has alarm");
      expect(strstr(after, "trip") != NULL, "time window has trip");
      expect(iec_client_log_by_time(c, "LLN0", 1, 2, after, sizeof(after)) == IEC_OK, "log by time empty");
      expect(after[0] == 0, "time window skips both");
    }
    expect(iec_client_log_clear(c, "LLN0") == IEC_OK, "log clear");
    expect(iec_client_file_delete(c, "wave2.cfg") == IEC_OK, "file delete");
    expect(iec_client_file_delete(c, "copy.cfg") == IEC_OK, "delete copy");
    expect(iec_client_file_open(c, "wave2.cfg", &frsm, &sz) != IEC_OK, "file gone");
  }
  {
    char vendor[64], mdl[64], rev[32], sdir[512], text[160], kind[16];
    int ena = 0;
    uint32_t logi = 1, phy = 1, nent = 0, bits = 0;
    expect(iec_client_identify(c, vendor, sizeof(vendor), mdl, sizeof(mdl), rev, sizeof(rev)) == IEC_OK, "identify");
    expect(strstr(vendor, "iec61850") != NULL, "vendor");
    expect(strstr(rev, "Ed2.1") != NULL, "identify edition");
    {
      char tiny[4];
      expect(iec_client_identify(c, tiny, sizeof(tiny), mdl, sizeof(mdl), rev, sizeof(rev)) != IEC_OK,
             "identify dest too small");
    }
    {
      char tiny[8];
      expect(iec_client_names(c, "DEMOLD0", tiny, sizeof(tiny)) != IEC_OK, "names dest too small");
    }
    expect(iec_client_server_dir(c, sdir, sizeof(sdir)) == IEC_OK && strstr(sdir, "DEMOLD0"), "server dir");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$LG$lcb$LogEna", &ena) == IEC_OK && ena == 1, "lcb ena");
    expect(iec_client_cb_enabled(c, "DEMOLD0", "LLN0$LG$lcb", &ena) == IEC_OK && ena == 1, "cb enabled lcb");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$SP$SGCB", 1) != IEC_OK, "sgcb no ena");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$LG$lcb", 0) == IEC_OK, "lcb stop");
    expect(iec_client_lcb_intgpd(c, "DEMOLD0", "LLN0$LG$lcb", 50) == IEC_OK, "lcb intg");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$LG$lcb$IntgPd", &nent) == IEC_OK && nent == 50, "lcb intg 50");
    expect(iec_client_lcb_intgpd(c, "DEMOLD0", "LLN0$LG$lcb$IntgPd", 0) == IEC_OK, "lcb intg restore");
    expect(iec_client_lcb_buftm(c, "DEMOLD0", "LLN0$LG$lcb", 10) == IEC_OK, "lcb buftm");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$LG$lcb$BufTm", &nent) == IEC_OK && nent == 10, "lcb buftm 10");
    expect(iec_client_lcb_buftm(c, "DEMOLD0", "LLN0$LG$lcb$BufTm", 0) == IEC_OK, "lcb buftm restore");
    expect(iec_client_lcb_trgops(c, "DEMOLD0", "LLN0$LG$lcb", 0x16u) == IEC_OK, "lcb trg");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$LG$lcb$TrgOps", &bits) == IEC_OK && bits == 0x16u, "lcb trg stored");
    expect(iec_client_lcb_optflds(c, "DEMOLD0", "LLN0$LG$lcb", 0x0eu) == IEC_OK, "lcb opt");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$LG$lcb$OptFlds", &bits) == IEC_OK && bits == 0x0eu, "lcb opt stored");
    expect(iec_client_lcb_optflds(c, "DEMOLD0", "LLN0$LG$lcb$OptFlds", 0) == IEC_OK, "lcb opt restore");
    expect(iec_client_lcb_datset(c, "DEMOLD0", "LLN0$LG$lcb", "dsMeas") == IEC_OK, "lcb datset write");
    {
      char oldref[160];
      oldref[0] = 0;
      expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$LG$lcb$LogRef", oldref, sizeof(oldref)) == IEC_OK &&
                 strcmp(oldref, "DEMOLD0/LLN0") == 0,
             "lcb logref read"); /* MMS LogRef 写成 domain/日志名 */
      expect(strstr(oldref, "LLN0") != NULL && strchr(oldref, '/') != NULL, "lcb logref mms");
      expect(iec_client_lcb_logref(c, "DEMOLD0", "LLN0$LG$lcb", "altLog") == IEC_OK, "lcb logref write");
      expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$LG$lcb$LogRef", text, sizeof(text)) == IEC_OK &&
                 strcmp(text, "DEMOLD0/altLog") == 0,
             "lcb logref alt");
      expect(strcmp(text, "altLog") != 0, "lcb logref not short");
      expect(iec_client_lcb_logref(c, "DEMOLD0", "LLN0$LG$lcb$LogRef", oldref) == IEC_OK, "lcb logref restore");
      expect(iec_client_lcb_logref(c, "DEMOLD0", "LLN0$LG$lcb", "") != IEC_OK, "lcb logref empty");
    }
    expect(iec_client_lcb_intgpd(c, "DEMOLD0", "LLN0$GO$gcb", 50) != IEC_OK, "lcb not goose");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$LG$lcb$LogEna", 1) == IEC_OK, "lcb start");
    expect(iec_client_lcb_intgpd(c, "DEMOLD0", "LLN0$LG$lcb", 50) != IEC_OK, "lcb locked");
    expect(iec_client_lcb_optflds(c, "DEMOLD0", "LLN0$LG$lcb", 0x0eu) != IEC_OK, "lcb opt locked");
    expect(iec_client_lcb_logref(c, "DEMOLD0", "LLN0$LG$lcb", "altLog") != IEC_OK, "lcb logref locked");
    expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$LG$lcb$DatSet", text, sizeof(text)) == IEC_OK &&
               strstr(text, "dsMeas") != NULL,
           "lcb datset");
    expect(iec_client_status(c, &logi, &phy) == IEC_OK && logi == 0 && phy == 0, "status");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "bool") == 0,
           "data def");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "array") == 0,
           "array def");
    expect(iec_client_data_def(c, "DEMOLD0", "GGIO1$ST$AnIn2$mod", kind, sizeof(kind)) == IEC_OK &&
               strcmp(kind, "int") == 0,
           "enum def int");
    {
      char et[64];
      expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$ST$AnIn2$mod", et, sizeof(et)) == IEC_OK &&
                 strstr(et, "int8") != NULL,
             "enum type int8");
    }
    {
      char text[160];
      expect(iec_client_data_def_text(c, "DEMOLD0", "GGIO1$ST$Ind1", text, sizeof(text)) == IEC_OK &&
                 strstr(text, "stVal:bool") && strstr(text, "q:bitstr"),
             "nested def");
      expect(iec_client_read_float(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal(0)", &f) == IEC_OK, "array mms index");
      {
        uint8_t alt[64];
        uint8_t wr[7];
        size_t an = 0;
        uint32_t bits = 0;
        float wv = 2.5f;
        memcpy(&bits, &wv, 4);
        wr[0] = 0x87;
        wr[1] = 5;
        wr[2] = 8;
        wr[3] = (uint8_t)(bits >> 24);
        wr[4] = (uint8_t)(bits >> 16);
        wr[5] = (uint8_t)(bits >> 8);
        wr[6] = (uint8_t)bits;
        expect(iec_client_read_alt(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal", 0, NULL, alt, sizeof(alt), &an) == IEC_OK &&
                   an > 0,
               "alt client read");
        expect(iec_client_read_alt(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal", 9, NULL, alt, sizeof(alt), &an) != IEC_OK,
               "alt client oob");
        expect(iec_client_write_alt(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal", 1, NULL, wr, sizeof(wr)) == IEC_OK,
               "alt client write");
        {
          uint8_t two[14];
          memcpy(two, wr, sizeof(wr));
          memcpy(two + sizeof(wr), wr, sizeof(wr));
          expect(iec_client_write_alt(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal", 1, NULL, two, sizeof(two)) == IEC_ERR_PARSE,
                 "alt client write two data");
        }
        expect(iec_client_read_float(c, "DEMOLD0", "GGIO1$MX$AnIn2$cVal$1", &f) == IEC_OK && f > 2.4f && f < 2.6f,
               "alt client write readback");
      }
    }
    expect(iec_client_log_status(c, "LLN0", &nent) == IEC_OK, "log status");
    expect(iec_client_log_status(c, "NOLOG", &nent) == IEC_ERR_NOT_FOUND, "log status missing mms");
    expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$MS$svcb$DatSet", text, sizeof(text)) == IEC_OK &&
               strstr(text, "dsMeas") != NULL,
           "sv datset");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$GO$gcb$NdsCom", &ena) == IEC_OK && ena == 0, "ndscom");
  }
  {
    char dsn[1024];
    char dir[1024];
    uint8_t vals[512];
    size_t vn = 0;
    const char *tmp_mem[] = {"GGIO1$ST$Ind1$stVal"};
    const uint8_t onv[] = {0x83, 0x82, 0x00, 0x01, 0x01};
    expect(iec_client_dataset_names(c, "DEMOLD0", dsn, sizeof(dsn)) == IEC_OK, "dataset names");
    expect(strstr(dsn, "LLN0$dsMeas") != NULL, "has dsMeas");
    expect(iec_client_dataset_dir(c, "DEMOLD0", "LLN0$dsMeas", dir, sizeof(dir)) == IEC_OK, "dataset dir");
    expect(iec_client_dataset_dir(c, "DEMOLD0", "LLN0$noSuchDs", dir, sizeof(dir)) == IEC_ERR_NOT_FOUND, "missing dataset");
    {
      int miss = 0;
      expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$NoSuch$stVal", &miss) == IEC_ERR_NOT_FOUND, "read missing");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$NoSuch$stVal", 1) == IEC_ERR_NOT_FOUND, "write missing");
    }
    expect(strstr(dir, "GGIO1$ST$Ind1$stVal") != NULL, "dir stVal");
    expect(strstr(dir, "GGIO1$MX$AnIn1$mag$f") != NULL, "dir mag");
    expect(iec_client_read_dataset(c, "DEMOLD0", "LLN0$dsMeas", vals, sizeof(vals), &vn) == IEC_OK && vn > 0,
           "get dataset");
    expect(find_pat(vals, vn, onv, sizeof(onv)), "dataset has bool 1");
    expect(iec_client_delete_dataset(c, "DEMOLD0", "LLN0$dsMeas") != IEC_OK, "scl dataset stays");
    {
      const char *badm[1];
      char badn[8];
      badn[0] = 'G';
      badn[1] = 0x01;
      badn[2] = 0;
      badm[0] = badn;
      expect(iec_client_create_dataset(c, "DEMOLD0", "LLN0$dsBad", badm, 1) != IEC_OK, "create dataset control");
    }
    expect(iec_client_create_dataset(c, "DEMOLD0", "LLN0$dsEmpty", tmp_mem, 0) == IEC_ERR_ARG, "create dataset empty");
    {
      const char *dupm[] = {"GGIO1$ST$Ind1$stVal", "GGIO1$ST$Ind1$stVal"};
      expect(iec_client_create_dataset(c, "DEMOLD0", "LLN0$dsDupM", dupm, 2) != IEC_OK, "create dataset dup mem");
    }
    expect(iec_client_create_dataset(c, "DEMOLD0", "LLN0$dsTmp", tmp_mem, 1) == IEC_OK, "create dataset");
    expect(iec_client_create_dataset(c, "DEMOLD0", "LLN0$dsTmp", tmp_mem, 1) == IEC_ERR_STATE, "create dataset dup");
    expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$dsTmp") == 1, "ds dyn created");
    {
      const uint8_t offv[] = {0x83, 0x82, 0x00, 0x01, 0x00};
      expect(iec_client_write_dataset(c, "DEMOLD0", "LLN0$dsTmp", offv, sizeof(offv)) == IEC_OK, "set dataset");
      expect(iec_client_read_dataset(c, "DEMOLD0", "LLN0$dsTmp", vals, sizeof(vals), &vn) == IEC_OK, "read after set");
      expect(find_pat(vals, vn, offv, sizeof(offv)), "dataset wrote 0");
      expect(iec_client_write_dataset(c, "DEMOLD0", "LLN0$dsTmp", onv, sizeof(onv)) == IEC_OK, "restore dataset");
    }
    expect(iec_client_read_dataset(c, "DEMOLD0", "LLN0$dsTmp", vals, sizeof(vals), &vn) == IEC_OK, "read created");
    expect(find_pat(vals, vn, onv, sizeof(onv)), "created has bool 1");
    expect(iec_client_delete_dataset(c, "DEMOLD0", "LLN0$dsTmp") == IEC_OK, "delete created");
    expect(iec_model_dataset_dynamic(m, "DEMOLD0", "LLN0$dsTmp") == 0, "ds dyn gone");
    expect(iec_client_read_dataset(c, "DEMOLD0", "LLN0$dsTmp", vals, sizeof(vals), &vn) != IEC_OK, "gone");
  }
  {
    uint32_t u = 0;
    uint32_t bits = 0;
    int bv = 0;
    int32_t sec = -1;
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$SP$SGCB$NumOfSG", &u) == IEC_OK && u == 2, "num of sg");
    expect(iec_sg_count(m) == 2, "device num of sg");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$SP$SGCB$ActSG", &u) == IEC_OK && u == 1, "act sg");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$SG$SetA$setVal", 1) != IEC_OK, "sg not writable");
    expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg");
    expect(iec_sg_edit(m) == 2, "device edit after mms");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$SE$SetA$setVal", 1) == IEC_OK, "write se");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$SG$SetA$setVal", &bv) == IEC_OK && bv == 0, "active unchanged");
    expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm edit");
    expect(iec_client_sg_select_active(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "switch sg");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$SG$SetA$setVal", &bv) == IEC_OK && bv == 1, "group 2 visible");
    expect(iec_sg_reserve(m, 8, 7) == IEC_OK, "sg hold other");
    expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) != IEC_OK, "sg resv edit");
    expect(iec_client_sg_select_active(c, "DEMOLD0", "LLN0$SP$SGCB", 1) != IEC_OK, "sg resv act");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$SP$SGCB", 5) != IEC_OK, "sg resv steal");
    expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) != IEC_OK, "sg resv edit again");
    expect(iec_sg_select_edit(m, 2) == IEC_OK, "sg local edit");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$SE$SetA$setVal", 0) != IEC_OK, "sg resv se");
    expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") != IEC_OK, "sg resv confirm");
    expect(iec_sg_reserve(m, 0, 0) == IEC_OK, "sg hold release");
    expect(iec_sg_select_edit(m, 0) == IEC_OK, "sg local unedit");
    {
      int64_t z = 0;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg int64 mms");
      expect(iec_client_write_int64(c, "DEMOLD0", "LLN0$SG$SetI64$setVal", ((int64_t)1) << 40) != IEC_OK,
             "sg int64 not writable");
      expect(iec_client_write_int64(c, "DEMOLD0", "LLN0$SE$SetI64$setVal", ((int64_t)1) << 40) == IEC_OK,
             "write se int64");
      expect(iec_client_read_int64(c, "DEMOLD0", "LLN0$SG$SetI64$setVal", &z) == IEC_OK && z == 0,
             "int64 active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm int64 mms");
      expect(iec_client_read_int64(c, "DEMOLD0", "LLN0$SG$SetI64$setVal", &z) == IEC_OK && z == (((int64_t)1) << 40),
             "group 2 int64 mms");
    }
    {
      uint8_t be[16], got[16];
      memset(be, 0, 16);
      be[0] = 0x7f;
      be[15] = 0xaa;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg int128 mms");
      expect(iec_client_write_int128(c, "DEMOLD0", "LLN0$SG$SetI128$setVal", be) != IEC_OK,
             "sg int128 not writable");
      expect(iec_client_write_int128(c, "DEMOLD0", "LLN0$SE$SetI128$setVal", be) == IEC_OK,
             "write se int128");
      memset(got, 0xff, 16);
      expect(iec_client_read_int128(c, "DEMOLD0", "LLN0$SG$SetI128$setVal", got) == IEC_OK &&
                 memcmp(got, be, 16) != 0,
             "int128 active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm int128 mms");
      memset(got, 0, 16);
      expect(iec_client_read_int128(c, "DEMOLD0", "LLN0$SG$SetI128$setVal", got) == IEC_OK &&
                 memcmp(got, be, 16) == 0,
             "group 2 int128 mms");
    }
    {
      uint8_t be[16], got[16];
      memset(be, 0, 16);
      be[0] = 0x80;
      be[15] = 0xbb;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg uint128 mms");
      expect(iec_client_write_uint128(c, "DEMOLD0", "LLN0$SG$SetU128$setVal", be) != IEC_OK,
             "sg uint128 not writable");
      expect(iec_client_write_uint128(c, "DEMOLD0", "LLN0$SE$SetU128$setVal", be) == IEC_OK,
             "write se uint128");
      memset(got, 0xff, 16);
      expect(iec_client_read_uint128(c, "DEMOLD0", "LLN0$SG$SetU128$setVal", got) == IEC_OK &&
                 memcmp(got, be, 16) != 0,
             "uint128 active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm uint128 mms");
      memset(got, 0, 16);
      expect(iec_client_read_uint128(c, "DEMOLD0", "LLN0$SG$SetU128$setVal", got) == IEC_OK &&
                 memcmp(got, be, 16) == 0,
             "group 2 uint128 mms");
    }
    {
      uint32_t orig = 0, bits = 0;
      uint32_t nw;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg bitstr mms");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$SG$SetChk$setVal", &orig) == IEC_OK, "bitstr sg orig");
      nw = orig == 1u ? 2u : 1u;
      expect(iec_client_write_bitstr(c, "DEMOLD0", "LLN0$SG$SetChk$setVal", nw, 2) != IEC_OK,
             "sg bitstr not writable");
      expect(iec_client_write_bitstr(c, "DEMOLD0", "LLN0$SE$SetChk$setVal", nw, 2) == IEC_OK,
             "write se bitstr");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$SG$SetChk$setVal", &bits) == IEC_OK && bits == orig,
             "bitstr active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm bitstr mms");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "LLN0$SG$SetChk$setVal", &bits) == IEC_OK && bits == nw,
             "group 2 bitstr mms");
    }
    {
      uint64_t z = 0;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg uint64 mms");
      expect(iec_client_write_uint64(c, "DEMOLD0", "LLN0$SG$SetU64$setVal", ((uint64_t)1) << 40) != IEC_OK,
             "sg uint64 not writable");
      expect(iec_client_write_uint64(c, "DEMOLD0", "LLN0$SE$SetU64$setVal", ((uint64_t)1) << 40) == IEC_OK,
             "write se uint64");
      expect(iec_client_read_uint64(c, "DEMOLD0", "LLN0$SG$SetU64$setVal", &z) == IEC_OK && z == 0,
             "uint64 active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm uint64 mms");
      expect(iec_client_read_uint64(c, "DEMOLD0", "LLN0$SG$SetU64$setVal", &z) == IEC_OK && z == (((uint64_t)1) << 40),
             "group 2 uint64 mms");
    }
    {
      double z = 0;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg double mms");
      expect(iec_client_write_double(c, "DEMOLD0", "LLN0$SG$SetF64$setVal", 2.718281828) != IEC_OK,
             "sg double not writable");
      expect(iec_client_write_double(c, "DEMOLD0", "LLN0$SE$SetF64$setVal", 2.718281828) == IEC_OK, "write se double");
      expect(iec_client_read_double(c, "DEMOLD0", "LLN0$SG$SetF64$setVal", &z) == IEC_OK && z > -0.01 && z < 0.01,
             "double active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm double mms");
      expect(iec_client_read_double(c, "DEMOLD0", "LLN0$SG$SetF64$setVal", &z) == IEC_OK && z > 2.718 && z < 2.719,
             "group 2 double mms");
    }
    {
      char u[16];
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg utf8 mms");
      expect(iec_client_write_utf8(c, "DEMOLD0", "LLN0$SG$SetUs$setVal", "\xCE\xB1") != IEC_OK, "sg utf8 not writable");
      expect(iec_client_write_utf8(c, "DEMOLD0", "LLN0$SE$SetUs$setVal", "\xCE\xB1") == IEC_OK, "write se utf8");
      expect(iec_client_read_utf8(c, "DEMOLD0", "LLN0$SG$SetUs$setVal", u, sizeof(u)) == IEC_OK && u[0] == 0,
             "utf8 active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm utf8 mms");
      expect(iec_client_read_utf8(c, "DEMOLD0", "LLN0$SG$SetUs$setVal", u, sizeof(u)) == IEC_OK &&
                 strcmp(u, "\xCE\xB1") == 0,
             "group 2 utf8 mms");
    }
    {
      uint8_t tu[8], to[8];
      memset(tu, 0, 8);
      tu[3] = 9;
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg utc mms");
      expect(iec_client_write_utc(c, "DEMOLD0", "LLN0$SG$SetT$setVal", tu) != IEC_OK, "sg utc not writable");
      expect(iec_client_write_utc(c, "DEMOLD0", "LLN0$SE$SetT$setVal", tu) == IEC_OK, "write se utc");
      memset(to, 0xff, 8);
      expect(iec_client_read_utc(c, "DEMOLD0", "LLN0$SG$SetT$setVal", to) == IEC_OK && to[3] == 0, "utc active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm utc mms");
      expect(iec_client_read_utc(c, "DEMOLD0", "LLN0$SG$SetT$setVal", to) == IEC_OK && to[3] == 9, "group 2 utc mms");
    }
    {
      uint8_t ob[8], og[8];
      size_t on = 0;
      memset(ob, 0xab, 8);
      expect(iec_client_sg_select_edit(c, "DEMOLD0", "LLN0$SP$SGCB", 2) == IEC_OK, "edit sg octet mms");
      expect(iec_client_write_octets(c, "DEMOLD0", "LLN0$SG$SetB$setVal", ob, 8) != IEC_OK, "sg octet not writable");
      expect(iec_client_write_octets(c, "DEMOLD0", "LLN0$SE$SetB$setVal", ob, 8) == IEC_OK, "write se octet");
      memset(og, 0, 8);
      expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$SG$SetB$setVal", og, sizeof(og), &on) == IEC_OK && on == 0,
             "octet active unchanged");
      expect(iec_client_sg_confirm(c, "DEMOLD0", "LLN0$SP$SGCB") == IEC_OK, "confirm octet mms");
      expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$SG$SetB$setVal", og, sizeof(og), &on) == IEC_OK && on == 8 &&
                 og[0] == 0xab,
             "group 2 octet mms");
    }
    expect(iec_client_write_int(c, "DEMOLD0", "LLN0$ST$Beh$stVal", IEC_BEH_TEST) == IEC_OK, "beh test mms");
    expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 7, 1, 0) == IEC_OK, "operate test");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 0, "test does not move");
    expect(iec_client_write_int(c, "DEMOLD0", "LLN0$ST$Beh$stVal", IEC_BEH_ON) == IEC_OK, "beh on mms");
    expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 8, 0, 0) == IEC_OK, "operate");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 2, "dbpos on");
    expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 9, 0, IEC_CHK_SYNCHRO) != IEC_OK,
           "position reached mms");
    expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 0, 9, 0, IEC_CHK_SYNCHRO) == IEC_OK,
           "check without handler");
    iec_control_set_handler(m, on_ctl_synchro, NULL);
    expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 9, 0, IEC_CHK_SYNCHRO) != IEC_OK,
           "synchro by app");
    iec_control_set_handler(m, NULL, NULL);
    {
      uint8_t note[1024];
      size_t nlen = 0;
      const uint8_t cause11[] = {0x85, 0x82, 0x00, 0x01, 0x0b};
      const uint8_t cause18[] = {0x85, 0x82, 0x00, 0x01, 0x12};
      expect(iec_client_control_note(c, note, sizeof(note), &nlen) == IEC_OK, "last appl");
      expect(memmem_id(note, nlen, "DEMOLD0/CSWI1$CO$Pos"), "control object mms");
      expect(!memmem_id(note, nlen, "CSWI1.Pos"), "control object not dotted");
      expect(find_pat(note, nlen, cause11, sizeof(cause11)), "addcause synchro");
      {
        IecCtlNote cn;
        memset(&cn, 0, sizeof(cn));
        expect(iec_parse_control_note(note, nlen, &cn) == IEC_OK, "parse last appl pdu");
        expect(iec_client_parse_control_note(c, &cn) == IEC_OK, "parse last appl");
        expect(cn.last_appl && cn.add_cause == IEC_CAUSE_BLOCKED_BY_SYNCHROCHECK, "parsed synchro");
        expect(strstr(cn.item, "LastApplError") != NULL && strcmp(cn.obj_ref, "DEMOLD0/CSWI1$CO$Pos") == 0, "parsed obj mms");
        if (nlen > 4) {
          uint8_t *tail = (uint8_t *)malloc(nlen + 1);
          expect(tail != NULL, "ctl note tail alloc");
          if (tail) {
            memcpy(tail, note, nlen);
            tail[nlen] = 0xff;
            expect(iec_parse_control_note(tail, nlen + 1, &cn) != IEC_OK, "ctl note leftover");
            expect(iec_parse_control_note(note, nlen > 8 ? nlen - 4 : 1, &cn) != IEC_OK, "ctl note truncated");
            free(tail);
          }
        }
      }
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 14, 0, 0) == IEC_OK,
             "pos on before sbo"); /* 前面已分到 off，再 operate 0 会 POSITION_REACHED */
      expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 4) == IEC_OK, "set sbo");
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 0, 10, 0, 0) != IEC_OK, "operate without select");
      nlen = 0;
      expect(iec_client_control_note(c, note, sizeof(note), &nlen) == IEC_OK, "last appl select");
      expect(find_pat(note, nlen, cause18, sizeof(cause18)), "addcause not selected");
      expect(iec_client_select_with_value(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 0, 11, 0, 0) == IEC_OK, "select");
      expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 1) != IEC_OK, "ctlModel locked");
      {
        const uint8_t cause26[] = {0x85, 0x82, 0x00, 0x01, 0x1a};
        expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 11, 0, 0) != IEC_OK, "select value mismatch");
        nlen = 0;
        expect(iec_client_control_note(c, note, sizeof(note), &nlen) == IEC_OK, "mismatch note");
        expect(find_pat(note, nlen, cause26, sizeof(cause26)), "addcause inconsistent");
      }
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$SBOw", 0, 11, 0, 0) == IEC_OK, "select again value");
      expect(iec_client_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 0, 256, 0, 0) == IEC_ERR_ARG, "ctlnum range");
      expect(iec_client_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 0, 11, 0, 4) == IEC_ERR_ARG, "check range");
      expect(iec_client_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 0, 11, 0, 0) == IEC_OK, "operate after select");
      nlen = 0;
      expect(iec_client_control_note(c, note, sizeof(note), &nlen) == IEC_OK, "cmd term");
      expect(memmem_id(note, nlen, "CSWI1$CO$Pos$Oper"), "term oper");
      {
        IecCtlNote cn;
        memset(&cn, 0, sizeof(cn));
        expect(iec_client_parse_control_note(c, &cn) == IEC_OK && !cn.last_appl, "parse term");
        expect(strstr(cn.item, "$Oper") != NULL && cn.error == 0, "term item");
      }
      expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 1, "dbpos off");
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$SBOw", 1, 12, 0, 0) == IEC_OK, "select again");
      expect(iec_client_control_cancel(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 12, 0, 0) == IEC_OK, "cancel");
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 12, 0, 0) != IEC_OK, "operate after cancel");
      expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 2) == IEC_OK, "set sbo normal");
      {
        char sbo[160];
        sbo[0] = 0;
        expect(iec_client_select(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", sbo, sizeof(sbo)) == IEC_OK, "select sbo");
        expect(strcmp(sbo, "DEMOLD0/CSWI1$CO$Pos") == 0, "sbo returns mms object");
      }
      expect(iec_client_write_control(c, "DEMOLD0", "CSWI1$CO$Pos$Oper", 1, 13, 0, 0) == IEC_OK, "operate after sbo");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 2, "dbpos on again");
      expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 1) == IEC_OK, "pos direct for time");
      {
        char sbo[160];
        sbo[0] = 0;
        expect(iec_client_select(c, "DEMOLD0", "CSWI1$CO$Pos", sbo, sizeof(sbo)) != IEC_OK, "select not sbo");
      }
      {
        uint8_t tm[8];
        uint32_t t0;
        iec_time_now(tm);
        iec_time_from_unix(iec_time_to_unix(tm) + 2, 0, 0, tm);
        expect(iec_client_time_operate(c, "DEMOLD0", "CSWI1$CO$Pos", 0, 21, 0, 0, tm) == IEC_OK, "time operate hang");
        expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 2,
               "time not yet");
        t0 = iec_mono_ms();
        bits = 2;
        while (bits == 2 && (uint32_t)(iec_mono_ms() - t0) < 3000u) {
#ifdef _WIN32
          Sleep(50);
#else
          usleep(50000);
#endif
          if (iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) != IEC_OK) bits = 2;
        }
        expect(bits == 1, "time operate applied");
        iec_time_from_unix(1, 0, 0, tm);
        expect(iec_client_time_operate(c, "DEMOLD0", "CSWI1$CO$Pos$SBOw", 1, 22, 0, 0, tm) == IEC_OK,
               "time operate past");
        expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &bits) == IEC_OK && bits == 2,
               "time operate past on");
      }
      expect(iec_client_write_int(c, "DEMOLD0", "CSWI1$CF$Pos$ctlModel", 2) == IEC_OK, "pos sbo restore");
    }
    expect(iec_client_set_edition_name(c, "Ed2.1") == IEC_OK, "client Ed2.1");
    expect(strcmp(iec_client_edition_name(c), "Ed2.1") == 0, "client edition name");
    expect(iec_client_edition_has(c, IEC_FEAT_TEST_MODE) != 0, "client has TestMode");
    expect(iec_client_set_edition_name(c, "Ed1") == IEC_OK, "client Ed1");
    expect(iec_client_edition_has(c, IEC_FEAT_TEST_MODE) == 0, "Ed1 no TestMode");
    expect(iec_client_set_edition_name(c, "Ed2.1") == IEC_OK, "client Ed2.1 again");
    {
      int i;
      int32_t excl = 0;
      for (i = 0; i < iec_report_count(m); i++)
        if (iec_report_buffered(m, i)) expect(iec_report_set_resv_excl(m, i, 1) == IEC_OK, "resv excl on");
      expect(iec_client_read_int(c, "DEMOLD0", "LLN0$BR$brcb01$ResvTms", &excl) == IEC_OK && excl == -1,
             "ResvTms -1");
      expect(iec_client_write_int(c, "DEMOLD0", "LLN0$BR$brcb01$ResvTms", 3) != IEC_OK, "excl deny");
      expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 1) != IEC_OK, "excl rptena");
      expect(iec_client_report_optflds(c, "DEMOLD0", "LLN0$BR$brcb01", 0xdeu) != IEC_OK, "excl opt");
      expect(iec_client_report_gi(c, "DEMOLD0", "LLN0$BR$brcb01") != IEC_OK, "excl gi");
      expect(iec_client_report_purge(c, "DEMOLD0", "LLN0$BR$brcb01") != IEC_OK, "excl purge");
      {
        uint8_t zid[8];
        memset(zid, 0, sizeof(zid));
        expect(iec_client_report_sync(c, "DEMOLD0", "LLN0$BR$brcb01", zid) != IEC_OK, "excl entry");
      }
      for (i = 0; i < iec_report_count(m); i++)
        if (iec_report_buffered(m, i)) expect(iec_report_set_resv_excl(m, i, 0) == IEC_OK, "resv excl off");
    }
    expect(iec_model_set_edition_name(m, "Ed1") == IEC_OK, "server Ed1");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$BR$brcb01", 3) != IEC_OK, "Ed1 no ResvTms");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$GO$gcb$FixedOffs", &bv) != IEC_OK, "Ed1 no FixedOffs");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$MS$svcb$FixedOffs", &bv) != IEC_OK, "Ed1 no Sv FixedOffs");
    expect(iec_model_set_edition_name(m, "Ed2.1") == IEC_OK, "server Ed2.1");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$BR$brcb01", 3) == IEC_OK, "reserve brcb");
    expect(iec_client_cb_reserved(c, "DEMOLD0", "LLN0$BR$brcb01", &sec) == IEC_OK && sec >= 1 && sec <= 3, "resv left");
    {
      uint8_t own[64];
      size_t on = 0;
      memset(own, 0, sizeof(own));
      expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$BR$brcb01$Owner", own, sizeof(own), &on) == IEC_OK && on > 0,
             "resv owner");
    }
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$BR$brcb01$ResvTms", 0) == IEC_OK, "release brcb");
    expect(iec_client_cb_reserved(c, "DEMOLD0", "LLN0$BR$brcb01", &sec) == IEC_OK && sec == 0, "resv cleared");
    {
      uint8_t own[64];
      size_t on = 0;
      memset(own, 0, sizeof(own));
      expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$BR$brcb01$Owner", own, sizeof(own), &on) == IEC_OK && on == 0,
             "resv owner cleared");
    }
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$RP$urcb01", 1) == IEC_OK, "urcb resv");
    expect(iec_client_cb_reserved(c, "DEMOLD0", "LLN0$RP$urcb01", &sec) == IEC_OK && sec == 1, "urcb reserved");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$RP$urcb01$Resv", 0) == IEC_OK, "urcb release");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$MS$svcb", 1) != IEC_OK, "msvcb no resv");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$US$usvcb", 1) == IEC_OK, "usvcb resv");
    expect(iec_client_cb_reserved(c, "DEMOLD0", "LLN0$US$usvcb", &sec) == IEC_OK && sec == 1, "usvcb reserved");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$US$usvcb", 0) != IEC_OK, "usvcb locked while ena");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$US$usvcb", 0) == IEC_OK, "usvcb stop");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$US$usvcb$Resv", 0) == IEC_OK, "usvcb release");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$US$usvcb", 1) == IEC_OK, "usvcb start");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$SP$SGCB", 5) == IEC_OK, "sg resv");
    expect(iec_client_cb_reserved(c, "DEMOLD0", "LLN0$SP$SGCB", &sec) == IEC_OK && sec >= 1, "sg reserved");
    expect(iec_sg_resv_tms(m) >= 1, "device sg resv tms");
    expect(iec_sg_resv_owner(m) != 0, "device sg resv owner");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$SP$SGCB", 0) == IEC_OK, "sg release");
    expect(iec_sg_resv_tms(m) == 0, "device sg resv cleared");
    expect(iec_sg_resv_owner(m) == 0, "device sg owner cleared");
    expect(iec_client_cb_reserve(c, "DEMOLD0", "LLN0$GO$gcb", 1) != IEC_OK, "gocb no resv");
    {
      IecRcbInfo ri;
      IecGoCbInfo gi;
      IecSvCbInfo si;
      memset(&ri, 0, sizeof(ri));
      memset(&gi, 0, sizeof(gi));
      memset(&si, 0, sizeof(si));
      expect(iec_client_get_rcb(c, "DEMOLD0", "LLN0$BR$brcb01", &ri) == IEC_OK, "get rcb");
      expect(ri.buffered && strstr(ri.datset, "dsMeas"), "rcb datset");
      expect(ri.gi == 0 && ri.purge_buf == 0, "rcb gi purge");
      expect(ri.owner_n == 0 || ri.owner_n == 4 || ri.owner_n == 16, "rcb owner len");
      expect(iec_client_get_gocb(c, "DEMOLD0", "LLN0$GO$gcb", &gi) == IEC_OK, "get gocb");
      expect(strcmp(gi.datset, "DEMOLD0/LLN0$dsMeas") == 0, "gocb datset mms");
      expect(gi.enabled && gi.min_ms == 10 && gi.max_ms == 1000, "gocb times");
      expect(gi.fixed_offs != 0, "gocb fixed offs");
      expect(strstr(gi.go_cb_ref, "$GO$") != NULL, "gocb ref");
      expect(gi.mac[0] == 0x01 && gi.mac[1] == 0x0c && gi.mac[2] == 0xcd && gi.mac[3] == 0x01, "gocb mac");
      expect(iec_client_get_svcb(c, "DEMOLD0", "LLN0$MS$svcb", &si) == IEC_OK, "get svcb");
      expect(si.enabled && si.smp_rate == 80, "svcb rate");
      expect(si.noasdu == 1, "svcb noasdu");
      expect(si.smp_mod == 0, "svcb smpmod");
      expect(si.mac[0] == 0x01 && si.mac[1] == 0x0c && si.mac[2] == 0xcd && si.mac[3] == 0x04, "svcb mac");
      expect(strstr(si.sv_cb_ref, "$MS$") != NULL, "svcb ref");
      expect(iec_client_get_svcb(c, "DEMOLD0", "LLN0$US$usvcb", &si) == IEC_OK, "get usvcb");
      expect(si.enabled && strstr(si.sv_id, "usvcb") != NULL && si.resv == 0, "usvcb id");
      {
        IecSgCbInfo sg;
        IecLcbInfo lb;
        uint8_t zid[8];
        memset(&sg, 0, sizeof(sg));
        memset(&lb, 0, sizeof(lb));
        memset(zid, 0, sizeof(zid));
        expect(iec_client_get_sgcb(c, "DEMOLD0", "LLN0$SP$SGCB", &sg) == IEC_OK && sg.num == 2 && sg.act == 2, "get sgcb");
        expect(sg.edit == 2, "sgcb edit");
        expect(sg.cnf_edit == 0, "cnf edit read");
        expect(sg.lact_tm[0] || sg.lact_tm[1] || sg.lact_tm[2] || sg.lact_tm[3], "lact tm");
        {
          uint8_t lt[8];
          expect(iec_sg_last_act(m, lt) == IEC_OK, "device lact");
          expect(memcmp(lt, sg.lact_tm, 8) == 0, "lact match");
        }
        expect(iec_client_get_lcb(c, "DEMOLD0", "LLN0$LG$lcb", &lb) == IEC_OK && lb.enabled, "get lcb");
        expect(strstr(lb.datset, "dsMeas") != NULL, "lcb datset");
        expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$RP$urcb01$RptEna", 1) == IEC_OK, "urcb ena");
        expect(iec_client_report_gi(c, "DEMOLD0", "LLN0$RP$urcb01") == IEC_OK, "report gi");
        expect(iec_client_report_purge(c, "DEMOLD0", "LLN0$BR$brcb01") == IEC_OK, "report purge");
        expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$BR$brcb01$RptEna", 1) == IEC_OK, "brcb ena");
        expect(iec_client_report_purge(c, "DEMOLD0", "LLN0$BR$brcb01") != IEC_OK, "purge locked");
        expect(iec_client_report_sync(c, "DEMOLD0", "LLN0$BR$brcb01", zid) != IEC_OK, "entry locked");
        expect(iec_client_report_purge(c, "DEMOLD0", "LLN0$RP$urcb01") != IEC_OK, "urcb no purge");
        expect(iec_client_report_sync(c, "DEMOLD0", "LLN0$RP$urcb01", zid) != IEC_OK, "urcb no entry");
      }
    }
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$MinTime", &u) == IEC_OK && u == 10, "goose min time");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$MaxTime", &u) == IEC_OK && u == 1000, "goose max time");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$GO$gcb$GoEna", &bv) == IEC_OK && bv == 1, "goose enabled");
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$GO$gcb", 0) == IEC_OK, "goose stop");
    expect(iec_client_cb_enabled(c, "DEMOLD0", "LLN0$GO$gcb$GoEna", &bv) == IEC_OK && bv == 0, "goose stopped");
    {
      uint8_t mac[6], prio = 0;
      uint16_t vlan = 0, appid = 0, old_app = 0;
      expect(iec_client_read_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, &prio, &vlan, &appid) == IEC_OK, "read phy");
      expect(mac[0] == 0x01 && mac[5] == 0x10 && appid == 0x1001 && prio == 4 && vlan == 1, "phy orig");
      old_app = appid;
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, 8, vlan, appid) == IEC_ERR_ARG, "phy prio");
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, prio, vlan, 0x4000) == IEC_ERR_ARG, "phy appid range");
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, prio, 4096, appid) == IEC_ERR_ARG, "phy vlan");
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", NULL, prio, vlan, appid) == IEC_ERR_ARG, "phy mac");
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, 7, 4095, 0x1002) == IEC_OK, "write phy max");
      {
        uint8_t amac[8];
        size_t an = 0;
        uint32_t ap = 0;
        expect(iec_client_read_octets(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$Addr", amac, sizeof(amac), &an) == IEC_OK &&
                   an == 6 && amac[0] == 0x01 && amac[5] == 0x10,
               "phy addr leaf");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$PRIORITY", &ap) == IEC_OK && ap == 7,
               "phy prio leaf");
        expect(iec_client_write_uint(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$APPID", 0x1002) == IEC_OK, "phy appid leaf");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress$APPID", &ap) == IEC_OK && ap == 0x1002,
               "phy appid 1002");
      }
      expect(iec_client_read_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb$DstAddress", mac, &prio, &vlan, &appid) == IEC_OK &&
                 appid == 0x1002 && prio == 7 && vlan == 4095,
             "phy 1002");
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, 4, 1, old_app) == IEC_OK, "phy restore");
    }
    expect(iec_client_gocb_mintime(c, "DEMOLD0", "LLN0$GO$gcb", 20) == IEC_OK, "mintime write");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$MinTime", &u) == IEC_OK && u == 20, "mintime 20");
    expect(iec_client_gocb_mintime(c, "DEMOLD0", "LLN0$GO$gcb$MinTime", 10) == IEC_OK, "mintime restore");
    expect(iec_client_gocb_maxtime(c, "DEMOLD0", "LLN0$GO$gcb", 2000) == IEC_OK, "maxtime write");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$MaxTime", &u) == IEC_OK && u == 2000, "maxtime 2000");
    expect(iec_client_gocb_maxtime(c, "DEMOLD0", "LLN0$GO$gcb", 1000) == IEC_OK, "maxtime restore");
    expect(iec_client_gocb_datset(c, "DEMOLD0", "LLN0$GO$gcb", "dsMeas") == IEC_OK, "gocb datset write");
    expect(iec_client_gocb_goid(c, "DEMOLD0", "LLN0$GO$gcb", "g1") == IEC_OK, "goid while stopped");
    expect(iec_client_gocb_mintime(c, "DEMOLD0", "LLN0$BR$brcb01", 20) != IEC_OK, "mintime not rcb");
    {
      uint32_t cr0 = 0, cr1 = 0;
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$ConfRev", &cr0) == IEC_OK, "gocb confrev");
      expect(iec_client_gocb_fixed(c, "DEMOLD0", "LLN0$GO$gcb", 0) == IEC_OK, "fixed offs compact");
      expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$GO$gcb$FixedOffs", &bv) == IEC_OK && bv == 0, "fixed offs 0");
      expect(iec_goose_fixed(m, 0) == 0, "device compact");
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$GO$gcb$ConfRev", &cr1) == IEC_OK && cr1 > cr0, "fixed offs confrev");
      expect(iec_client_gocb_fixed(c, "DEMOLD0", "LLN0$GO$gcb$FixedOffs", 1) == IEC_OK, "fixed offs restore");
      expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$GO$gcb$FixedOffs", &bv) == IEC_OK && bv == 1, "fixed offs 1");
      expect(iec_goose_fixed(m, 0) != 0, "device fixed");
    }
    expect(iec_client_cb_enable(c, "DEMOLD0", "LLN0$GO$gcb", 1) == IEC_OK, "goose start");
    {
      uint8_t mac[6] = {1, 12, 205, 1, 0, 16};
      expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$GO$gcb", mac, 4, 1, 0x03E9) != IEC_OK, "phy locked");
    }
    expect(iec_client_gocb_mintime(c, "DEMOLD0", "LLN0$GO$gcb", 20) != IEC_OK, "mintime locked");
    expect(iec_client_gocb_goid(c, "DEMOLD0", "LLN0$GO$gcb", "g2") != IEC_OK, "goid locked");
    expect(iec_client_gocb_fixed(c, "DEMOLD0", "LLN0$GO$gcb", 0) != IEC_OK, "fixed offs locked");
    expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$MS$svcb$SvEna", &bv) == IEC_OK && bv == 1, "sv enabled");
    expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$SmpRate", &u) == IEC_OK && u == 80, "smp rate");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$MS$svcb$SvEna", 0) == IEC_OK, "sv stop");
    {
      uint32_t cr0 = 0, cr1 = 0;
      char svid[160];
      svid[0] = 0;
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr0) == IEC_OK, "sv confrev");
      expect(iec_client_svcb_smprate(c, "DEMOLD0", "LLN0$MS$svcb", 100) == IEC_OK, "smprate write");
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$SmpRate", &u) == IEC_OK && u == 100, "smprate 100");
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr1) == IEC_OK && cr1 > cr0, "smprate confrev");
      expect(iec_client_svcb_smprate(c, "DEMOLD0", "LLN0$MS$svcb$SmpRate", 80) == IEC_OK, "smprate restore");
      expect(iec_client_read_vis(c, "DEMOLD0", "LLN0$MS$svcb$MsvID", svid, sizeof(svid)) == IEC_OK && svid[0], "msvid");
      expect(iec_client_svcb_svid(c, "DEMOLD0", "LLN0$MS$svcb", svid) == IEC_OK, "msvid rewrite");
      expect(iec_client_svcb_smpmod(c, "DEMOLD0", "LLN0$MS$svcb", 1) == IEC_OK, "smpmod write");
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$SmpMod", &u) == IEC_OK && u == 1, "smpmod 1");
      expect(iec_client_svcb_smpmod(c, "DEMOLD0", "LLN0$MS$svcb$SmpMod", 0) == IEC_OK, "smpmod restore");
      {
        uint32_t syn0 = 0, cr0 = 0, cr1 = 0;
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$SmpSynch", &syn0) == IEC_OK, "smpsynch read");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr0) == IEC_OK, "smpsynch confrev");
        expect(iec_client_svcb_smpsynch(c, "DEMOLD0", "LLN0$MS$svcb", 2) == IEC_OK, "smpsynch write");
        expect(iec_client_svcb_smpsynch(c, "DEMOLD0", "LLN0$MS$svcb", 3) != IEC_OK, "smpsynch range");
        expect(iec_client_svcb_smpmod(c, "DEMOLD0", "LLN0$MS$svcb", 3) != IEC_OK, "smpmod range");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$SmpSynch", &u) == IEC_OK && u == 2, "smpsynch 2");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr1) == IEC_OK && cr1 > cr0,
               "smpsynch confrev++");
        expect(iec_client_svcb_smpsynch(c, "DEMOLD0", "LLN0$MS$svcb$SmpSynch", syn0) == IEC_OK, "smpsynch restore");
      }
      expect(iec_client_svcb_noasdu(c, "DEMOLD0", "LLN0$MS$svcb", 2) == IEC_OK, "noasdu write");
      expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$noASDU", &u) == IEC_OK && u == 2, "noasdu 2");
      expect(iec_client_svcb_noasdu(c, "DEMOLD0", "LLN0$MS$svcb$noASDU", 1) == IEC_OK, "noasdu restore");
      expect(iec_client_svcb_optflds(c, "DEMOLD0", "LLN0$MS$svcb", IEC_SVOPT_DEFAULT) == IEC_OK, "sv opt");
      {
        uint32_t cr0 = 0, cr1 = 0;
        IecSvCbInfo si;
        memset(&si, 0, sizeof(si));
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr0) == IEC_OK, "sv fixed confrev");
        expect(iec_client_svcb_fixed(c, "DEMOLD0", "LLN0$MS$svcb", 0) == IEC_OK, "sv fixed compact");
        expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$MS$svcb$FixedOffs", &bv) == IEC_OK && bv == 0, "sv fixed 0");
        expect(iec_sv_fixed(m, 0) == 0, "sv device compact");
        expect(iec_client_read_uint(c, "DEMOLD0", "LLN0$MS$svcb$ConfRev", &cr1) == IEC_OK && cr1 > cr0,
               "sv fixed confrev++");
        expect(iec_client_svcb_fixed(c, "DEMOLD0", "LLN0$MS$svcb$FixedOffs", 1) == IEC_OK, "sv fixed restore");
        expect(iec_client_read_bool(c, "DEMOLD0", "LLN0$MS$svcb$FixedOffs", &bv) == IEC_OK && bv == 1, "sv fixed 1");
        expect(iec_sv_fixed(m, 0) != 0, "sv device fixed");
        expect(iec_client_get_svcb(c, "DEMOLD0", "LLN0$MS$svcb", &si) == IEC_OK && si.fixed_offs != 0, "get svcb fixed");
      }
      expect(iec_client_svcb_smprate(c, "DEMOLD0", "LLN0$GO$gcb", 80) != IEC_OK, "smprate not goose");
      {
        uint8_t mac[6], prio = 0;
        uint16_t vlan = 0, appid = 0, old_app = 0;
        expect(iec_client_read_phyaddr(c, "DEMOLD0", "LLN0$MS$svcb", mac, &prio, &vlan, &appid) == IEC_OK, "sv phy");
        old_app = appid;
        expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$MS$svcb", mac, prio, vlan, 0x1001) == IEC_ERR_ARG,
               "sv phy appid range");
        expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$MS$svcb", mac, prio, vlan, 0x4002) == IEC_OK, "sv phy write");
        expect(iec_client_read_phyaddr(c, "DEMOLD0", "LLN0$MS$svcb$DstAddress", mac, &prio, &vlan, &appid) == IEC_OK &&
                   appid == 0x4002,
               "sv phy 4002");
        expect(iec_client_write_phyaddr(c, "DEMOLD0", "LLN0$MS$svcb", mac, prio, vlan, old_app) == IEC_OK, "sv phy restore");
      }
    }
    expect(iec_client_svcb_datset(c, "DEMOLD0", "LLN0$MS$svcb", "dsMeas") == IEC_OK, "svcb datset write");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$MS$svcb$SvEna", 1) == IEC_OK, "sv start");
    expect(iec_client_svcb_datset(c, "DEMOLD0", "LLN0$MS$svcb", "dsMeas") != IEC_OK, "svcb datset locked");
    expect(iec_client_svcb_smprate(c, "DEMOLD0", "LLN0$MS$svcb", 100) != IEC_OK, "smprate locked");
    expect(iec_client_svcb_smpsynch(c, "DEMOLD0", "LLN0$MS$svcb", 1) != IEC_OK, "smpsynch locked");
    expect(iec_client_svcb_fixed(c, "DEMOLD0", "LLN0$MS$svcb", 0) != IEC_OK, "sv fixed locked");
    expect(iec_client_write_bool(c, "DEMOLD0", "LLN0$MS$svcb$SvEna", 0) == IEC_OK, "sv stop again");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Ind1$subVal", 0) == IEC_OK, "sub val");
    expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK && bv == 1, "process kept");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Ind1$subEna", 1) == IEC_OK, "sub on");
    expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK && bv == 0, "substituted");
    expect(iec_client_read_bitstr(c, "DEMOLD0", "GGIO1$ST$Ind1$q", &bits) == IEC_OK && (bits & 0x0400u) != 0, "sub quality");
    expect(iec_client_write_vis(c, "DEMOLD0", "GGIO1$SV$Ind1$subID", "op1") == IEC_OK, "sub id");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Ind1$subEna", 0) == IEC_OK, "sub off");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$BL$Ind2$blkEna", 1) == IEC_OK, "blk on");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$ST$Ind2$stVal", 1) != IEC_OK, "blk denies");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$BL$Ind2$blkEna", 0) == IEC_OK, "blk off");
    {
      IecCtlCmd wc;
      int32_t mv = 0;
      memset(&wc, 0, sizeof(wc));
      wc.int_valid = 1;
      wc.int_value = 4;
      wc.ctl_num = 1;
      wc.or_cat = 2;
      wc.or_len = 1;
      wc.or_ident[0] = 1;
      wc.or_len = 65;
      expect(iec_client_write_control_cmd(c, "DEMOLD0", "LLN0$CO$Mod$Oper", &wc) == IEC_ERR_ARG, "orident len");
      wc.or_len = 1;
      wc.or_cat = 9;
      expect(iec_client_write_control_cmd(c, "DEMOLD0", "LLN0$CO$Mod$Oper", &wc) == IEC_ERR_ARG, "orcat range");
      wc.or_cat = 2;
      expect(iec_client_write_int(c, "DEMOLD0", "LLN0$CF$Mod$ctlModel", 1) == IEC_OK, "mod direct mms");
      expect(iec_client_write_control_cmd(c, "DEMOLD0", "LLN0$CO$Mod$Oper", &wc) == IEC_OK, "write ctl cmd");
      expect(iec_client_read_int(c, "DEMOLD0", "LLN0$ST$Mod$stVal", &mv) == IEC_OK && mv == 4, "mod st after cmd");
    }
    expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK && bv == 1, "process back");
    expect(iec_client_write_float(c, "DEMOLD0", "GGIO1$SV$AnIn1$subVal", 1.25f) == IEC_OK, "sub float");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$AnIn1$subEna", 1) == IEC_OK, "sub float on");
    expect(iec_client_read_float(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", &f) == IEC_OK && f > 1.2f && f < 1.3f, "float substituted");
    expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$AnIn1$subEna", 0) == IEC_OK, "sub float off");
    expect(iec_client_read_float(c, "DEMOLD0", "GGIO1$MX$AnIn1$mag$f", &f) == IEC_OK && f > 12.0f && f < 13.0f, "float restored");
    {
      uint8_t tu[8], su[8];
      memset(tu, 0, 8);
      iec_time_from_unix(441763200u + 50u, 0, 0, tu);
      expect(iec_client_write_utc(c, "DEMOLD0", "GGIO1$SV$Ts$subVal", tu) == IEC_OK, "sub utc val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Ts$subEna", 1) == IEC_OK, "sub utc mms on");
      expect(iec_client_read_utc(c, "DEMOLD0", "GGIO1$ST$Ts$stVal", su) == IEC_OK && memcmp(su, tu, 8) == 0,
             "utc substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Ts$subEna", 0) == IEC_OK, "sub utc mms off");
    }
    {
      int64_t z = 0;
      uint64_t uz = 0;
      expect(iec_client_write_int64(c, "DEMOLD0", "GGIO1$SV$Cnt64$subVal", ((int64_t)1) << 40) == IEC_OK,
             "sub int64 val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Cnt64$subEna", 1) == IEC_OK, "sub int64 mms on");
      expect(iec_client_read_int64(c, "DEMOLD0", "GGIO1$ST$Cnt64$stVal", &z) == IEC_OK && z == (((int64_t)1) << 40),
             "int64 substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Cnt64$subEna", 0) == IEC_OK, "sub int64 mms off");
      expect(iec_client_write_uint64(c, "DEMOLD0", "GGIO1$SV$CntU64$subVal", ((uint64_t)1) << 40) == IEC_OK,
             "sub uint64 val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$CntU64$subEna", 1) == IEC_OK, "sub uint64 mms on");
      expect(iec_client_read_uint64(c, "DEMOLD0", "GGIO1$ST$CntU64$stVal", &uz) == IEC_OK && uz == (((uint64_t)1) << 40),
             "uint64 substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$CntU64$subEna", 0) == IEC_OK, "sub uint64 mms off");
    }
    {
      double d = 0;
      expect(iec_client_write_double(c, "DEMOLD0", "GGIO1$SV$AnIn3$subVal", 1.23456789) == IEC_OK, "sub double val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$AnIn3$subEna", 1) == IEC_OK, "sub double mms on");
      expect(iec_client_read_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", &d) == IEC_OK && d > 1.234 && d < 1.235,
             "double substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$AnIn3$subEna", 0) == IEC_OK, "sub double mms off");
      expect(iec_client_read_double(c, "DEMOLD0", "GGIO1$MX$AnIn3$mag", &d) == IEC_OK && d > 2.718 && d < 2.719,
             "double restored mms");
    }
    {
      uint8_t a[8], b[8];
      size_t n = 0;
      memset(a, 0xAB, 8);
      expect(iec_client_write_octets(c, "DEMOLD0", "GGIO1$SV$Oid$subVal", a, 8) == IEC_OK, "sub octet val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Oid$subEna", 1) == IEC_OK, "sub octet mms on");
      expect(iec_client_read_octets(c, "DEMOLD0", "GGIO1$ST$Oid$stVal", b, sizeof(b), &n) == IEC_OK && n == 8 &&
                 b[0] == 0xAB,
             "octet substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$Oid$subEna", 0) == IEC_OK, "sub octet mms off");
    }
    {
      uint32_t db = 0, orig = 0;
      expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &orig) == IEC_OK, "bitstr orig");
      expect(iec_client_write_bitstr(c, "DEMOLD0", "GGIO1$SV$Pos$subVal", 1, 2) != IEC_OK, "sub bitstr not ggio");
      expect(iec_client_write_bitstr(c, "DEMOLD0", "CSWI1$SV$Pos$subVal", orig == 1 ? 2u : 1u, 2) == IEC_OK,
             "sub bitstr val");
      expect(iec_client_write_bool(c, "DEMOLD0", "CSWI1$SV$Pos$subEna", 1) == IEC_OK, "sub bitstr mms on");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &db) == IEC_OK && db != orig, "bitstr substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "CSWI1$SV$Pos$subEna", 0) == IEC_OK, "sub bitstr mms off");
      expect(iec_client_read_bitstr(c, "DEMOLD0", "CSWI1$ST$Pos$stVal", &db) == IEC_OK && db == orig, "bitstr restored mms");
    }
    {
      char u[32];
      expect(iec_client_write_utf8(c, "DEMOLD0", "GGIO1$SV$NamUs$subVal", "\xCE\xB1") == IEC_OK, "sub utf8 val");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$NamUs$subEna", 1) == IEC_OK, "sub utf8 mms on");
      expect(iec_client_read_utf8(c, "DEMOLD0", "GGIO1$ST$NamUs$stVal", u, sizeof(u)) == IEC_OK &&
                 strcmp(u, "\xCE\xB1") == 0,
             "utf8 substituted");
      expect(iec_client_write_bool(c, "DEMOLD0", "GGIO1$SV$NamUs$subEna", 0) == IEC_OK, "sub utf8 mms off");
    }
  }
  {
    IecClient *c2 = iec_client_create();
    IecClient *bad = iec_client_create();
    int bv = 0;
    expect(bad && iec_client_set_password(bad, "wrong") == IEC_OK, "wrong pw set");
    expect(iec_client_connect(bad, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "wrong password");
    iec_client_destroy(bad);
    expect(c2 && iec_client_set_password(c2, "secret") == IEC_OK, "c2 password");
    expect(iec_client_set_osi(c2, "0001", "0001", "0001", NULL, -1) == IEC_OK, "c2 psel wrong");
    expect(iec_client_connect(c2, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "psel mismatch");
    expect(iec_client_set_osi(c2, "0001", "0001", "00000001", "1,3,9999,23", -1) == IEC_OK, "c2 psel");
    expect(iec_client_connect(c2, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "ap title missing ae");
    expect(iec_client_set_osi(c2, "0001", "0001", "00000001", "1,3,9999,24", 12) == IEC_OK, "c2 ap wrong");
    expect(iec_client_connect(c2, "127.0.0.1", iec_server_port(s), 400) != IEC_OK, "ap title mismatch");
    expect(iec_client_set_osi(c2, "0001", "0001", "00000001", "1,3,9999,23", 12) == IEC_OK, "c2 osi");
    expect(iec_client_connect(c2, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "second associate");
    expect(iec_client_cancel(c2) != IEC_OK, "cancel idle");
    expect(iec_client_outstanding(c2) >= 1, "outstanding nego");
    expect(iec_client_read_bool(c2, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK, "after cancel");
    expect(iec_client_post_read(c2, "DEMOLD0", "GGIO1$ST$Ind1$stVal") == IEC_OK, "pipe a");
    expect(iec_client_post_read(c2, "DEMOLD0", "LLN0$SR$SpcTrk$serviceType") == IEC_OK, "pipe b");
    {
      uint8_t ra[512], rb[512];
      size_t na = 0, nb = 0;
      expect(iec_client_wait_mms(c2, ra, sizeof(ra), &na) == IEC_OK && na > 0 && ra[0] == IEC_MMS_PDU_CONFIRMED_RESP,
             "pipe wait a");
      expect(iec_client_wait_mms(c2, rb, sizeof(rb), &nb) == IEC_OK && nb > 0 && rb[0] == IEC_MMS_PDU_CONFIRMED_RESP,
             "pipe wait b");
    }
    expect(iec_client_abort(c2) == IEC_OK, "abort");
    expect(iec_client_read_bool(c2, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) != IEC_OK, "aborted");
    iec_client_destroy(c2);
  }
  expect(iec_client_release(c) == IEC_OK, "conclude");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) != IEC_OK, "released");
  iec_client_destroy(c);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);
  iec_model_destroy(m);
}

/* 62351-3 入口。不在 test_mms 里握手，避免和 Schannel 叠在同一深栈。 */
static void test_tls(const char *path) {
  IecClient *c;
  IecServer *st;
  IecModel *m;
  int tls = iec_tls_supported();
  expect(tls == 0 || tls == 1, "tls flag");
  expect(iec_server_set_tls(NULL, "a.pem", "b.pem") == IEC_ERR_ARG, "tls null server");
  m = iec_model_create();
  st = iec_server_create(m);
  {
    int rc = st ? iec_server_set_tls(st, "a.pem", "b.pem") : IEC_ERR;
    expect(rc == IEC_OK || rc == IEC_ERR_STATE, "set tls pem or unsupported");
  }
  iec_server_destroy(st);
  iec_model_destroy(m);
  m = NULL;
  if (tls) {
    c = iec_client_create();
    expect(c != NULL, "tls client");
    expect(iec_client_connect_tls(c, "127.0.0.1", 1, 200, NULL) != IEC_OK, "tls no listener");
    iec_client_destroy(c);
  }
#ifdef _WIN32
  if (tls && path) {
    IecServer *sv;
    IecClient *cl;
    uintptr_t th = 0;
    int bv = 0;
    if (load(path, &m) != IEC_OK) return;
    sv = iec_server_create(m);
    expect(sv && iec_server_set_tls(sv, "a.pem", "b.pem") == IEC_OK, "win server tls");
    expect(iec_server_listen(sv, "127.0.0.1", 0) == IEC_OK, "tls listen");
    th = _beginthreadex(NULL, 0, serve, sv, 0, NULL);
    expect(th != 0, "tls thread");
    cl = iec_client_create();
    expect(cl && iec_client_set_osi(cl, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "tls client osi");
    expect(cl && iec_client_connect_tls(cl, "127.0.0.1", iec_server_port(sv), 3000, NULL) == IEC_OK, "tls associate");
    expect(iec_client_read_bool(cl, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &bv) == IEC_OK, "tls read");
    iec_client_destroy(cl);
    iec_server_request_stop(sv);
    WaitForSingleObject((HANDLE)th, 4000);
    CloseHandle((HANDLE)th);
    iec_server_destroy(sv);
    iec_model_destroy(m);
    m = NULL;
  }
#endif
  if (m) iec_model_destroy(m);
}

/* IPv4 环回仍可用；本机有 IPv6 时再测 ::1 与 [::1]。 */
static void test_ip(const char *path) {
  IecModel *m = NULL;
  IecServer *s;
  IecClient *c;
  int v = 0;
#ifdef _WIN32
  uintptr_t th = 0;
#else
  pthread_t th;
#endif
  expect(strstr(iec_comm_profiles(), "IPv6") != NULL, "profiles ipv6");
  expect(strstr(iec_comm_profiles(), "0x88B8") != NULL, "profiles goose");
  expect(strstr(iec_comm_profiles(), "62351-3") != NULL, "profiles tls");
  if (load(path, &m) != IEC_OK) return;
  s = iec_server_create(m);
  expect(s && iec_server_listen(s, "127.0.0.1", 0) == IEC_OK, "listen v4");
#ifdef _WIN32
  th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
  expect(th != 0, "ip v4 thread");
#else
  expect(pthread_create(&th, NULL, serve, s) == 0, "ip v4 thread");
#endif
  c = iec_client_create();
  expect(c && iec_client_set_osi(c, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "v4 client osi");
  expect(c && iec_client_connect(c, "127.0.0.1", iec_server_port(s), 1000) == IEC_OK, "connect v4");
  expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "read v4");
  iec_client_destroy(c);
  iec_server_request_stop(s);
#ifdef _WIN32
  WaitForSingleObject((HANDLE)th, 2000);
  CloseHandle((HANDLE)th);
#else
  pthread_join(th, NULL);
#endif
  iec_server_destroy(s);

  s = iec_server_create(m);
  if (s && iec_server_listen(s, "::1", 0) == IEC_OK) {
#ifdef _WIN32
    th = _beginthreadex(NULL, 0, serve, s, 0, NULL);
#else
    expect(pthread_create(&th, NULL, serve, s) == 0, "ip v6 thread");
#endif
    c = iec_client_create();
    expect(c && iec_client_set_osi(c, NULL, NULL, NULL, "1,3,9999,23", 12) == IEC_OK, "v6 client osi");
    expect(c && iec_client_connect(c, "::1", iec_server_port(s), 1000) == IEC_OK, "connect v6");
    expect(iec_client_read_bool(c, "DEMOLD0", "GGIO1$ST$Ind1$stVal", &v) == IEC_OK, "read v6");
    iec_client_close(c);
    expect(iec_client_connect(c, "[::1]", iec_server_port(s), 1000) == IEC_OK, "connect v6 bracket");
    iec_client_destroy(c);
    iec_server_request_stop(s);
#ifdef _WIN32
    WaitForSingleObject((HANDLE)th, 2000);
    CloseHandle((HANDLE)th);
#else
    pthread_join(th, NULL);
#endif
  } else {
    iec_server_request_stop(s);
  }
  iec_server_destroy(s);
  iec_model_destroy(m);
}

/* 挂钩必须带上接口名、源文件和行号；库不自己写文件。 */
static void test_log_hook(void) {
  IecModel *m = iec_model_create();
  iec_set_log_hook(on_log, NULL);
  iec_set_log_level(IEC_LOG_INFO);
  g_logs = 0;
  g_log_api[0] = 0;
  expect(iec_model_load_file(NULL, "x") == IEC_ERR_ARG, "log null model");
  expect(g_logs >= 1, "log emitted");
  expect(strstr(g_log_api, "iec_model_load_file") != NULL, "log api name");
  expect(g_log_line > 0 && g_log_file[0] != 0, "log file:line");
  expect(g_log_level == IEC_LOG_ERROR, "log error level");
  expect(strstr(g_log_msg, "null") != NULL || strstr(g_log_msg, "bad argument") != NULL, "log detail");
  g_logs = 0;
  expect(iec_model_load_file(m, "no_such_file.icd") == IEC_ERR_IO, "missing icd");
  expect(g_logs >= 1 && strstr(g_log_msg, "no_such_file") != NULL, "log path");
  expect(iec_client_connect(NULL, "127.0.0.1", 1, 10) == IEC_ERR_ARG, "log null client");
  expect(strstr(g_log_api, "iec_client_connect") != NULL, "connect api");
  iec_set_log_hook(NULL, NULL);
  g_logs = 0;
  expect(iec_model_load_file(NULL, "x") == IEC_ERR_ARG, "no hook still returns");
  expect(g_logs == 0, "no hook no callback");
  iec_set_log_hook(on_log, NULL);
  iec_model_destroy(m);
}

/* 依次跑模型、报告、GOOSE、采样值、控制和 MMS。 */
int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "tests/demo.icd";
  printf("iec61850 %s\n", iec_version());
  iec_set_log_hook(on_log, NULL);
  iec_set_log_level(IEC_LOG_INFO);
  test_tls(path);
  test_ip(path);
  test_log_hook();
  test_model(path);
  test_da_trg();
  test_valkind();
  test_scl_cb_opts();
  test_scl_fc_sg();
  test_scl_conf_sdo();
  test_scl_ln_svopt();
  test_scl_dup_ids();
  test_scl_comm();
  test_scl_cb_required();
  test_scl_svc(path);
  test_scl_ix();
  test_scl_type();
  test_report_buffer(path);
  test_report_sync(path);
  test_report_segment(path);
  test_goose_sv(path);
  test_control_sg(path);
  test_sg_many(path);
  test_log_wrap();
  test_store_cap();
  test_assoc_lost(path);
  test_auth_unsup();
  test_mms(path);
  test_report_wire(path);
  if (g_fail) {
    fprintf(stderr, "%d failed\n", g_fail);
    return 1;
  }
  printf("all checks passed\n");
  return 0;
}
