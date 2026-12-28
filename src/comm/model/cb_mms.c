/* 控制块的 MMS 结构读写、类型和目录。8-1 把 GoCB/SvCB/RCB/LCB/SGCB 编成命名结构。 */
#include "comm/model.h"

#include <stdio.h>
#include <string.h>

enum {
  CB_GO = 1,  /* GOOSE 控制块。 */
  CB_MS = 2,  /* 组播采样值控制块。 */
  CB_US = 3,  /* 单播采样值控制块。 */
  CB_BR = 4,  /* 缓冲报告控制块。 */
  CB_RP = 5,  /* 非缓冲报告控制块。 */
  CB_LG = 6,  /* 日志控制块。 */
  CB_SG = 7  /* 定值组控制块。 */
};

enum {
  TY_BOOL = 1,  /* 控制块属性：布尔。 */
  TY_UINT,  /* 控制块属性：无符号整数。 */
  TY_INT,  /* 控制块属性：有符号整数。 */
  TY_VIS,  /* 控制块属性：可见字符串。 */
  TY_BIT,  /* 控制块属性：位串。 */
  TY_OCT,  /* 控制块属性：八位组。 */
  TY_UTC,  /* 控制块属性：UTC 时间。 */
  TY_BTIME,  /* 控制块属性：BinaryTime。 */
  TY_PHY  /* 控制块属性：PHYCOMADDR。 */
};

typedef struct {
  const char *name; /* 名字。 */
  int ty; /* 属性类型，见 TY_*。 */
  uint32_t width; /* vis/octet 上限，bit 位数，uint/int 位宽 */
} CbAttr;

/* 拆 LN$FC$名，可再带 $属性 或 $DstAddress$分量。不是控制块引用时返回 0。
   attr/phy 写出到调用方缓冲；没有该段时写成空串。 */
static int cb_parts(const char *item, char *ln, size_t ln_cap, int *kind, char *name, size_t name_cap, char *attr,
                    size_t attr_cap, char *phy, size_t phy_cap) {
  char buf[IEC_MMS_ITEM_MAX];
  char *p[6];
  int n;
  if (!item || !strchr(item, '$') || !attr || attr_cap == 0 || !phy || phy_cap == 0) return 0;
  attr[0] = 0;
  phy[0] = 0;
  if (iec_copy_str_fit(buf, sizeof(buf), item) != 0) return 0;
  n = iec_split_dollar(buf, p, 6);
  if (n < 3 || n > 5) return 0;
  if (n >= 4 && (!p[3] || !p[3][0])) return 0;
  if (n == 5 && (!p[4] || !p[4][0])) return 0;
  if (strcmp(p[1], "GO") == 0) *kind = CB_GO;
  else if (strcmp(p[1], "MS") == 0) *kind = CB_MS;
  else if (strcmp(p[1], "US") == 0) *kind = CB_US;
  else if (strcmp(p[1], "BR") == 0) *kind = CB_BR;
  else if (strcmp(p[1], "RP") == 0) *kind = CB_RP;
  else if (strcmp(p[1], "LG") == 0) *kind = CB_LG;
  else if (strcmp(p[1], "SP") == 0 && strcmp(p[2], "SGCB") == 0) *kind = CB_SG;
  else return 0;
  if (iec_copy_str_fit(ln, ln_cap, p[0]) != 0) return 0;
  if (iec_copy_str_fit(name, name_cap, p[2]) != 0) return 0;
  if (n >= 4 && iec_copy_str_fit(attr, attr_cap, p[3]) != 0) return 0;
  if (n == 5 && iec_copy_str_fit(phy, phy_cap, p[4]) != 0) return 0;
  return 1;
}

/* PHYCOMADDR 分量名是否合法。 */
static int phy_ok(const char *phy) {
  return phy && (strcmp(phy, "Addr") == 0 || strcmp(phy, "PRIORITY") == 0 || strcmp(phy, "VID") == 0 ||
                 strcmp(phy, "APPID") == 0);
}

/* 读写 DstAddress 的一个分量。不是 GO/MS/US 时返回 1。 */
static int phy_mms(IecModel *model, const char *ln, int kind, const char *name, const char *phy, int is_write,
                   const uint8_t *data, size_t data_n, IecBuf *encoded, int *mms_err, uint32_t client_id) {
  uint8_t mac[6];
  uint8_t prio = 0;
  uint16_t vlan = 0, appid = 0;
  int idx = -1, i, ena = 0;
  IecRd rd;
  uint8_t tag;
  const uint8_t *v;
  size_t l;
  uint32_t u = 0;
  if (kind != CB_GO && kind != CB_MS && kind != CB_US) {
    if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
    return -1;
  }
  if (!phy_ok(phy)) {
    if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
    return -1;
  }
  if (kind == CB_GO) {
    IecGse *g = iec_gse_find(model, ln, name);
    if (!g) {
      if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
      return -1;
    }
    memcpy(mac, g->mac, 6);
    prio = g->prio;
    vlan = g->vlan;
    appid = g->appid;
    ena = g->go_ena;
    for (i = 0; i < model->ngse; i++)
      if (&model->gses[i] == g) idx = i;
  } else {
    IecSvCb *s = iec_sv_find(model, ln, name);
    if (!s || (kind == CB_US) != s->uni) {
      if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
      return -1;
    }
    memcpy(mac, s->mac, 6);
    prio = s->prio;
    vlan = s->vlan;
    appid = s->appid;
    ena = s->sv_ena;
    if (is_write && s->uni && s->resv && s->resv_owner && client_id && s->resv_owner != client_id) {
      if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
      return -1;
    }
    for (i = 0; i < model->nsv; i++)
      if (&model->svs[i] == s) idx = i;
  }
  if (!is_write) {
    if (!encoded) return 0;
    if (strcmp(phy, "Addr") == 0) iec_buf_tlv(encoded, IEC_MMS_DATA_OCTET, mac, 6);
    else if (strcmp(phy, "PRIORITY") == 0) iec_buf_uint(encoded, IEC_MMS_DATA_UINT, prio);
    else if (strcmp(phy, "VID") == 0) iec_buf_uint(encoded, IEC_MMS_DATA_UINT, vlan);
    else iec_buf_uint(encoded, IEC_MMS_DATA_UINT, appid);
    return 0;
  }
  if (ena) {
    if (mms_err) *mms_err = IEC_MMS_DA_DENIED;
    return -1;
  }
  rd.p = data;
  rd.n = data_n;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || rd.off != rd.n) {
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return -1;
  }
  if (strcmp(phy, "Addr") == 0) {
    if (tag != IEC_MMS_DATA_OCTET || l != 6) {
      if (mms_err) *mms_err = IEC_MMS_DA_TYPE;
      return -1;
    }
    memcpy(mac, v, 6);
  } else {
    if ((tag != 0x85 && tag != 0x86) || iec_rd_uint(v, l, &u) != 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_TYPE;
      return -1;
    }
    if (strcmp(phy, "PRIORITY") == 0) {
      if (u > 7) {
        if (mms_err) *mms_err = IEC_MMS_DA_VALUE;
        return -1;
      }
      prio = (uint8_t)u;
    } else if (strcmp(phy, "VID") == 0) {
      if (u > 4095) {
        if (mms_err) *mms_err = IEC_MMS_DA_VALUE;
        return -1;
      }
      vlan = (uint16_t)u;
    } else {
      if (u > 0xffffu) {
        if (mms_err) *mms_err = IEC_MMS_DA_VALUE;
        return -1;
      }
      appid = (uint16_t)u;
    }
  }
  if (idx < 0) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  if (kind == CB_GO) {
    if (iec_goose_set_phyaddr(model, idx, mac, prio, vlan, appid) != IEC_OK) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
  } else if (iec_sv_set_phyaddr(model, idx, mac, prio, vlan, appid) != IEC_OK) {
    if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
    return -1;
  }
  return 0;
}

/* 该域名下是否有这个控制块。 */
static int cb_exists(IecModel *model, const char *domain, const char *ln, int kind, const char *name) {
  const IecLd *ld;
  int i;
  if (!model || !ln || !name) return 0;
  ld = iec_ld_of_domain(model, domain);
  if (!ld) return 0;
  if (kind == CB_GO) {
    for (i = 0; i < model->ngse; i++) {
      IecGse *g = &model->gses[i];
      if (g->ld == ld && g->ln && g->name && strcmp(g->ln->name, ln) == 0 && strcmp(g->name, name) == 0) return 1;
    }
    return 0;
  }
  if (kind == CB_MS || kind == CB_US) {
    int uni = kind == CB_US;
    for (i = 0; i < model->nsv; i++) {
      IecSvCb *s = &model->svs[i];
      if (s->ld == ld && s->uni == uni && s->ln && s->name && strcmp(s->ln->name, ln) == 0 && strcmp(s->name, name) == 0)
        return 1;
    }
    return 0;
  }
  if (kind == CB_BR || kind == CB_RP) {
    int br = kind == CB_BR;
    IecNode *node = iec_ld_find_ln((IecLd *)ld, ln);
    if (!node) return 0;
    for (i = 0; i < model->nrcb; i++) {
      IecRcb *r = &model->rcbs[i];
      if (r->buffered == br && r->ln == node && r->name && strcmp(r->name, name) == 0) return 1;
    }
    return 0;
  }
  if (kind == CB_LG) {
    for (i = 0; i < model->nlcb; i++) {
      IecLcb *l = &model->lcbs[i];
      if (l->ld == ld && l->ln && l->name && strcmp(l->ln->name, ln) == 0 && strcmp(l->name, name) == 0) return 1;
    }
    return 0;
  }
  if (kind == CB_SG) {
    if (strcmp(name, "SGCB") != 0 || strcmp(ln, "LLN0") != 0) return 0;
    return iec_ld_has_sgcb(model, ld);
  }
  return 0;
}

/* 按当前版本填该控制块可见属性。缺的版本属性不列入。 */
static int cb_attrs(const IecModel *model, int kind, CbAttr *a, int cap) {
  int n = 0, ed;
  if (!model || !a || cap < 8) return -1;
  ed = iec_model_edition(model);
#define ADD(nm, t, w)                                                                                                  \
  do {                                                                                                                 \
    if (n >= cap) return -1;                                                                                           \
    a[n].name = (nm);                                                                                                  \
    a[n].ty = (t);                                                                                                     \
    a[n].width = (w);                                                                                                  \
    n++;                                                                                                               \
  } while (0)
  if (kind == CB_GO) {
    ADD("GoEna", TY_BOOL, 0);
    ADD("GoID", TY_VIS, IEC_VISID_MAX - 1);
    ADD("DatSet", TY_VIS, IEC_OBJREF_MAX - 1);
    ADD("ConfRev", TY_UINT, 32);
    if (iec_edition_has(ed, IEC_FEAT_GOCB_NDSCOM)) ADD("NdsCom", TY_BOOL, 0);
    ADD("DstAddress", TY_PHY, 0);
    ADD("MinTime", TY_UINT, 32);
    ADD("MaxTime", TY_UINT, 32);
    if (iec_edition_has(ed, IEC_FEAT_GOOSE_FIXED)) ADD("FixedOffs", TY_BOOL, 0);
    if (iec_edition_has(ed, IEC_FEAT_GOCB_REF)) ADD("GoCBRef", TY_VIS, IEC_OBJREF_MAX - 1);
  } else if (kind == CB_MS || kind == CB_US) {
    ADD("SvEna", TY_BOOL, 0);
    ADD(kind == CB_US ? "UsvID" : "MsvID", TY_VIS, IEC_VISID_MAX - 1);
    ADD("DatSet", TY_VIS, IEC_OBJREF_MAX - 1);
    ADD("ConfRev", TY_UINT, 32);
    ADD("SmpRate", TY_UINT, 16);
    ADD("noASDU", TY_UINT, 16);
    ADD("OptFlds", TY_BIT, 8);
    if (iec_edition_has(ed, IEC_FEAT_SV_SMPMOD)) ADD("SmpMod", TY_UINT, 8);
    ADD("SmpSynch", TY_UINT, 8);
    ADD("DstAddress", TY_PHY, 0);
    if (kind == CB_US) ADD("Resv", TY_BOOL, 0);
    if (iec_edition_has(ed, IEC_FEAT_SV_FIXED)) ADD("FixedOffs", TY_BOOL, 0);
    if (iec_edition_has(ed, IEC_FEAT_SVCB_REF)) ADD("SvCBRef", TY_VIS, IEC_OBJREF_MAX - 1);
  } else if (kind == CB_BR || kind == CB_RP) {
    ADD("RptID", TY_VIS, IEC_OBJREF_MAX - 1);
    ADD("RptEna", TY_BOOL, 0);
    if (kind == CB_RP) ADD("Resv", TY_BOOL, 0);
    ADD("DatSet", TY_VIS, IEC_OBJREF_MAX - 1);
    ADD("ConfRev", TY_UINT, 32);
    ADD("OptFlds", TY_BIT, iec_edition_has(ed, IEC_FEAT_RPT_CONFREV) ? 10u : 9u);
    ADD("BufTm", TY_UINT, 32);
    ADD("SqNum", TY_UINT, kind == CB_RP ? 8u : 16u);
    ADD("TrgOps", TY_BIT, 6);
    ADD("IntgPd", TY_UINT, 32);
    ADD("GI", TY_BOOL, 0);
    if (kind == CB_BR) {
      ADD("PurgeBuf", TY_BOOL, 0);
      ADD("EntryID", TY_OCT, 8);
      ADD("TimeOfEntry", TY_BTIME, 6);
      if (iec_edition_has(ed, IEC_FEAT_RCB_RESVTMS)) ADD("ResvTms", TY_INT, 16);
    }
    if (iec_edition_has(ed, IEC_FEAT_RCB_OWNER) && !(model->set_rpt_seen && !model->set_rpt_owner))
      ADD("Owner", TY_OCT, 64);
  } else if (kind == CB_LG) {
    ADD("LogEna", TY_BOOL, 0);
    ADD("DatSet", TY_VIS, IEC_OBJREF_MAX - 1);
    ADD("TrgOps", TY_BIT, 6);
    ADD("IntgPd", TY_UINT, 32);
    ADD("LogRef", TY_VIS, IEC_OBJREF_MAX - 1);
    ADD("OldEntrTm", TY_UTC, 8);
    ADD("NewEntrTm", TY_UTC, 8);
    ADD("OldEntr", TY_OCT, 8);
    ADD("NewEntr", TY_OCT, 8);
    ADD("BufTm", TY_UINT, 32);
    ADD("OptFlds", TY_BIT, 8);
  } else if (kind == CB_SG) {
    ADD("NumOfSG", TY_UINT, 8);
    ADD("ActSG", TY_UINT, 8);
    ADD("EditSG", TY_UINT, 8);
    ADD("CnfEdit", TY_BOOL, 0);
    ADD("LActTm", TY_UTC, 8);
    if (iec_edition_has(ed, IEC_FEAT_SGCB_RESVTMS)) ADD("ResvTms", TY_INT, 16);
  } else
    return -1;
#undef ADD
  return n;
}

/* 结构写时跳过只读属性：Get*Values 结构里带着它们，Set*Values 不能改。 */
static int attr_readonly(int kind, const char *name) {
  if (!name) return 0;
  if (strcmp(name, "ConfRev") == 0 || strcmp(name, "NdsCom") == 0 || strcmp(name, "GoCBRef") == 0 ||
      strcmp(name, "SvCBRef") == 0 || strcmp(name, "SqNum") == 0 || strcmp(name, "Owner") == 0 ||
      strcmp(name, "TimeOfEntry") == 0 || strcmp(name, "OldEntr") == 0 || strcmp(name, "NewEntr") == 0 ||
      strcmp(name, "OldEntrTm") == 0 || strcmp(name, "NewEntrTm") == 0 || strcmp(name, "NumOfSG") == 0 ||
      strcmp(name, "LActTm") == 0)
    return 1;
  (void)kind;
  return 0;
}

/* 控制块属性名对应的下标。 */
static int attr_index(const CbAttr *a, int n, const char *name) {
  int i;
  if (!name) return -1;
  for (i = 0; i < n; i++)
    if (strcmp(a[i].name, name) == 0) return i;
  return -1;
}

/* 把一种属性编成 TypeDescription。 */
static void encode_attr_type(IecBuf *b, const CbAttr *at) {
  size_t st, comp;
  if (at->ty == TY_BOOL) iec_buf_tlv(b, IEC_MMS_DATA_BOOL, NULL, 0);
  else if (at->ty == TY_UINT) iec_buf_uint(b, IEC_MMS_DATA_UINT, at->width ? at->width : 32);
  else if (at->ty == TY_INT) iec_buf_uint(b, IEC_MMS_DATA_INT, at->width ? at->width : 32);
  else if (at->ty == TY_VIS) iec_buf_uint(b, IEC_MMS_DATA_VIS, at->width ? at->width : 255);
  else if (at->ty == TY_BIT) iec_buf_uint(b, IEC_MMS_DATA_BITSTR, at->width ? at->width : 8);
  else if (at->ty == TY_OCT) iec_buf_uint(b, IEC_MMS_DATA_OCTET, at->width ? at->width : 8);
  else if (at->ty == TY_UTC) iec_buf_tlv(b, IEC_MMS_DATA_UTC, NULL, 0);
  else if (at->ty == TY_BTIME) iec_buf_tlv(b, IEC_MMS_DATA_BTIME, NULL, 0);
  else if (at->ty == TY_PHY) {
    st = iec_buf_open(b, IEC_MMS_DATA_STRUCT);
    comp = iec_buf_open(b, IEC_ASN_SEQUENCE);
    iec_buf_vis(b, 0x80, "Addr");
    iec_buf_uint(b, IEC_MMS_DATA_OCTET, 6);
    iec_buf_close(b, comp);
    comp = iec_buf_open(b, IEC_ASN_SEQUENCE);
    iec_buf_vis(b, 0x80, "PRIORITY");
    iec_buf_uint(b, IEC_MMS_DATA_UINT, 8);
    iec_buf_close(b, comp);
    comp = iec_buf_open(b, IEC_ASN_SEQUENCE);
    iec_buf_vis(b, 0x80, "VID");
    iec_buf_uint(b, IEC_MMS_DATA_UINT, 16);
    iec_buf_close(b, comp);
    comp = iec_buf_open(b, IEC_ASN_SEQUENCE);
    iec_buf_vis(b, 0x80, "APPID");
    iec_buf_uint(b, IEC_MMS_DATA_UINT, 16);
    iec_buf_close(b, comp);
    iec_buf_close(b, st);
  }
}

/* 读写一个已拼好的控制块属性。不是该块时返回 1。 */
static int cb_one(IecModel *model, const char *item, int is_write, const uint8_t *data, size_t data_n, IecBuf *encoded,
                  int *mms_err, uint32_t client_id) {
  int hit = 1;
  hit = iec_rcb_mms(model, item, is_write, data, data_n, client_id, encoded, mms_err);
  if (hit != 1) return hit;
  hit = iec_sg_mms(model, item, is_write, data, data_n, encoded, mms_err, client_id);
  if (hit != 1) return hit;
  hit = iec_goose_mms(model, item, is_write, data, data_n, encoded, mms_err);
  if (hit != 1) return hit;
  hit = iec_sv_mms(model, item, is_write, data, data_n, client_id, encoded, mms_err);
  if (hit != 1) return hit;
  return iec_lcb_mms(model, item, is_write, data, data_n, encoded, mms_err);
}

/* 拼出控制块属性的 MMS 名。 */
static int join_attr(char *dst, size_t cap, const char *ln, int kind, const char *name, const char *attr) {
  const char *fc = "GO";
  int w;
  if (kind == CB_MS) fc = "MS";
  else if (kind == CB_US) fc = "US";
  else if (kind == CB_BR) fc = "BR";
  else if (kind == CB_RP) fc = "RP";
  else if (kind == CB_LG) fc = "LG";
  else if (kind == CB_SG) fc = "SP";
  w = snprintf(dst, cap, "%s$%s$%s$%s", ln, fc, name, attr);
  return (w < 0 || (size_t)w >= cap) ? -1 : 0;
}

/* 读写控制块或其中一个属性。不是控制块引用时返回 1。 */
int iec_cb_mms(IecModel *model, const char *domain, const char *item, int is_write, const uint8_t *data, size_t data_n,
               IecBuf *encoded, int *mms_err, uint32_t client_id) {
  char ln[IEC_LN_NAME_MAX], name[IEC_MMS_ITEM_MAX], attr[64], phy[32];
  int kind = 0, n, i, hit;
  CbAttr a[32];
  if (!cb_parts(item, ln, sizeof(ln), &kind, name, sizeof(name), attr, sizeof(attr), phy, sizeof(phy))) return 1;
  if (!cb_exists(model, domain, ln, kind, name)) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  n = cb_attrs(model, kind, a, 32);
  if (n < 1) {
    if (mms_err) *mms_err = IEC_MMS_DA_NONEXIST;
    return -1;
  }
  if (phy[0]) {
    if (strcmp(attr, "DstAddress") != 0 || attr_index(a, n, attr) < 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    return phy_mms(model, ln, kind, name, phy, is_write, data, data_n, encoded, mms_err, client_id);
  }
  if (attr[0]) {
    if (attr_index(a, n, attr) < 0) {
      if (mms_err) *mms_err = IEC_MMS_DA_MISSING;
      return -1;
    }
    hit = cb_one(model, item, is_write, data, data_n, encoded, mms_err, client_id);
    return hit == 1 ? -1 : hit;
  }
  if (!is_write) {
    size_t st;
    if (!encoded) return 0;
    st = iec_buf_open(encoded, IEC_MMS_DATA_STRUCT);
    for (i = 0; i < n; i++) {
      char one[IEC_MMS_ITEM_MAX];
      IecBuf part;
      memset(&part, 0, sizeof(part));
      if (join_attr(one, sizeof(one), ln, kind, name, a[i].name) != 0) {
        iec_buf_free(&part);
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      hit = cb_one(model, one, 0, NULL, 0, &part, mms_err, client_id);
      if (hit != 0) {
        iec_buf_free(&part);
        return -1;
      }
      if (part.len) iec_buf_bytes(encoded, part.data, part.len);
      iec_buf_free(&part);
    }
    iec_buf_close(encoded, st);
    return 0;
  }
  {
    IecRd rd;
    uint8_t tag;
    const uint8_t *v;
    size_t l;
    rd.p = data;
    rd.n = data_n;
    rd.off = 0;
    if (iec_rd_tlv(&rd, &tag, &v, &l) != 0 || tag != IEC_MMS_DATA_STRUCT || rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_TYPE;
      return -1;
    }
    rd.p = v;
    rd.n = l;
    rd.off = 0;
    for (i = 0; i < n; i++) {
      size_t start = rd.off;
      char one[IEC_MMS_ITEM_MAX];
      if (iec_rd_tlv(&rd, &tag, &v, &l) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (join_attr(one, sizeof(one), ln, kind, name, a[i].name) != 0) {
        if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
        return -1;
      }
      if (attr_readonly(kind, a[i].name)) continue; /* 只读分量只消费，不改值 */
      hit = cb_one(model, one, 1, rd.p + start, rd.off - start, NULL, mms_err, client_id);
      if (hit != 0) return -1;
    }
    if (rd.off != rd.n) {
      if (mms_err) *mms_err = IEC_MMS_DA_INCONSISTENT;
      return -1;
    }
    return 0;
  }
}

/* GetVariableAccessAttributes：控制块或属性的 TypeDescription。不是控制块返回 1。 */
int iec_cb_type(IecModel *model, const char *domain, const char *item, IecBuf *out) {
  char ln[IEC_LN_NAME_MAX], name[IEC_MMS_ITEM_MAX], attr[64], phy[32];
  int kind = 0, n, i, ix;
  CbAttr a[32];
  size_t st, comp;
  if (!out || !cb_parts(item, ln, sizeof(ln), &kind, name, sizeof(name), attr, sizeof(attr), phy, sizeof(phy)))
    return 1;
  if (!cb_exists(model, domain, ln, kind, name)) return -1;
  n = cb_attrs(model, kind, a, 32);
  if (n < 1) return -1;
  if (phy[0]) {
    if (strcmp(attr, "DstAddress") != 0 || attr_index(a, n, attr) < 0 || !phy_ok(phy)) return -1;
    if (strcmp(phy, "Addr") == 0) iec_buf_uint(out, IEC_MMS_DATA_OCTET, 6);
    else if (strcmp(phy, "PRIORITY") == 0) iec_buf_uint(out, IEC_MMS_DATA_UINT, 8);
    else iec_buf_uint(out, IEC_MMS_DATA_UINT, 16);
    return 0;
  }
  if (attr[0]) {
    ix = attr_index(a, n, attr);
    if (ix < 0) return -1;
    encode_attr_type(out, &a[ix]);
    return 0;
  }
  st = iec_buf_open(out, IEC_MMS_DATA_STRUCT);
  for (i = 0; i < n; i++) {
    comp = iec_buf_open(out, IEC_ASN_SEQUENCE);
    iec_buf_vis(out, 0x80, a[i].name);
    encode_attr_type(out, &a[i]);
    iec_buf_close(out, comp);
  }
  iec_buf_close(out, st);
  return 0;
}

/* GetDataDirectory：列出控制块属性名。DstAddress 下列 PHYCOMADDR 分量。 */
int iec_cb_dir(IecModel *model, const char *domain, const char *item, char *buf, size_t cap) {
  char ln[IEC_LN_NAME_MAX], name[IEC_MMS_ITEM_MAX], attr[64], phy[32];
  int kind = 0, n, i, ix;
  CbAttr a[32];
  size_t used = 0;
  if (!cb_parts(item, ln, sizeof(ln), &kind, name, sizeof(name), attr, sizeof(attr), phy, sizeof(phy))) return 1;
  if (buf && cap) buf[0] = 0;
  if (!cb_exists(model, domain, ln, kind, name)) return IEC_ERR_NOT_FOUND;
  n = cb_attrs(model, kind, a, 32);
  if (n < 1) return IEC_ERR_NOT_FOUND;
  if (phy[0]) {
    if (strcmp(attr, "DstAddress") != 0 || attr_index(a, n, attr) < 0 || !phy_ok(phy)) return IEC_ERR_NOT_FOUND;
    return IEC_OK; /* PHY 分量是叶子 */
  }
  if (attr[0]) {
    ix = attr_index(a, n, attr);
    if (ix < 0) return IEC_ERR_NOT_FOUND;
    if (a[ix].ty != TY_PHY) return IEC_OK;
    {
      static const char *const phy[] = {"Addr", "PRIORITY", "VID", "APPID"};
      for (i = 0; i < 4; i++) {
        size_t w = strlen(phy[i]);
        if (!buf || cap == 0) continue;
        if (used + w + 2 > cap) return IEC_ERR_ARG;
        memcpy(buf + used, phy[i], w);
        used += w;
        buf[used++] = '\n';
        buf[used] = 0;
      }
    }
    return IEC_OK;
  }
  for (i = 0; i < n; i++) {
    size_t w = strlen(a[i].name);
    if (!buf || cap == 0) continue;
    if (used + w + 2 > cap) return IEC_ERR_ARG;
    memcpy(buf + used, a[i].name, w);
    used += w;
    buf[used++] = '\n';
    buf[used] = 0;
  }
  return IEC_OK;
}

/* 控制块属性类型短名。 */
static const char *ty_name(int ty) {
  if (ty == TY_BOOL) return "bool";
  if (ty == TY_UINT) return "uint";
  if (ty == TY_INT) return "int";
  if (ty == TY_VIS) return "vis";
  if (ty == TY_BIT) return "bitstr";
  if (ty == TY_OCT) return "octet";
  if (ty == TY_UTC) return "utc";
  if (ty == TY_BTIME) return "btime";
  return "struct";
}

/* GetDataDefinition 种类短名。不是控制块返回 1。 */
int iec_cb_kind(IecModel *model, const char *domain, const char *item, char *kind, size_t cap) {
  char ln[IEC_LN_NAME_MAX], name[IEC_MMS_ITEM_MAX], attr[64], phy[32];
  int k = 0, n, ix;
  CbAttr a[32];
  const char *nm;
  if (!cb_parts(item, ln, sizeof(ln), &k, name, sizeof(name), attr, sizeof(attr), phy, sizeof(phy))) return 1;
  if (!kind || cap == 0) return IEC_ERR_ARG;
  kind[0] = 0;
  if (!cb_exists(model, domain, ln, k, name)) return IEC_ERR_NOT_FOUND;
  n = cb_attrs(model, k, a, 32);
  if (n < 1) return IEC_ERR_NOT_FOUND;
  if (phy[0]) {
    if (strcmp(attr, "DstAddress") != 0 || attr_index(a, n, attr) < 0 || !phy_ok(phy)) return IEC_ERR_NOT_FOUND;
    nm = strcmp(phy, "Addr") == 0 ? "octet" : "uint";
  } else if (!attr[0])
    nm = "struct";
  else {
    ix = attr_index(a, n, attr);
    if (ix < 0) return IEC_ERR_NOT_FOUND;
    nm = ty_name(a[ix].ty);
  }
  if (strlen(nm) >= cap) return IEC_ERR_ARG;
  memcpy(kind, nm, strlen(nm) + 1);
  return IEC_OK;
}

/* GetDataDefinition 文本。不是控制块返回 1。 */
int iec_cb_def_text(IecModel *model, const char *domain, const char *item, char *text, size_t cap) {
  char ln[IEC_LN_NAME_MAX], name[IEC_MMS_ITEM_MAX], attr[64], phy[32];
  int k = 0, n, i, ix, first = 1;
  CbAttr a[32];
  size_t used = 0;
  if (!cb_parts(item, ln, sizeof(ln), &k, name, sizeof(name), attr, sizeof(attr), phy, sizeof(phy))) return 1;
  if (!text || cap == 0) return IEC_ERR_ARG;
  text[0] = 0;
  if (!cb_exists(model, domain, ln, k, name)) return IEC_ERR_NOT_FOUND;
  n = cb_attrs(model, k, a, 32);
  if (n < 1) return IEC_ERR_NOT_FOUND;
  if (phy[0]) {
    const char *s;
    if (strcmp(attr, "DstAddress") != 0 || attr_index(a, n, attr) < 0 || !phy_ok(phy)) return IEC_ERR_NOT_FOUND;
    s = strcmp(phy, "Addr") == 0 ? "octet" : "uint";
    if (strlen(s) >= cap) return IEC_ERR_ARG;
    memcpy(text, s, strlen(s) + 1);
    return IEC_OK;
  }
  if (attr[0]) {
    ix = attr_index(a, n, attr);
    if (ix < 0) return IEC_ERR_NOT_FOUND;
    if (a[ix].ty == TY_PHY) {
      const char *s = "struct{Addr:octet,PRIORITY:uint,VID:uint,APPID:uint}";
      if (strlen(s) >= cap) return IEC_ERR_ARG;
      memcpy(text, s, strlen(s) + 1);
      return IEC_OK;
    }
    {
      const char *nm = ty_name(a[ix].ty);
      if (strlen(nm) >= cap) return IEC_ERR_ARG;
      memcpy(text, nm, strlen(nm) + 1);
    }
    return IEC_OK;
  }
  if (used + 8 >= cap) return IEC_ERR_ARG;
  memcpy(text, "struct{", 7);
  used = 7;
  text[used] = 0;
  for (i = 0; i < n; i++) {
    char one[64];
    int w;
    if (!first) {
      if (used + 2 >= cap) return IEC_ERR_ARG;
      text[used++] = ',';
      text[used] = 0;
    }
    first = 0;
    w = snprintf(one, sizeof(one), "%s:%s", a[i].name, ty_name(a[i].ty));
    if (w < 0 || (size_t)w >= sizeof(one) || used + (size_t)w >= cap) return IEC_ERR_ARG;
    memcpy(text + used, one, (size_t)w);
    used += (size_t)w;
    text[used] = 0;
  }
  if (used + 2 > cap) return IEC_ERR_ARG;
  text[used++] = '}';
  text[used] = 0;
  return IEC_OK;
}

/* 由控制块种类得到功能约束。 */
static const char *kind_fc(int kind) {
  if (kind == CB_MS) return "MS";
  if (kind == CB_US) return "US";
  if (kind == CB_BR) return "BR";
  if (kind == CB_RP) return "RP";
  if (kind == CB_LG) return "LG";
  if (kind == CB_SG) return "SP";
  return "GO";
}

/* 写出一块控制块名及其当前版本可见属性名。put 返回非 0 表示失败。 */
static int emit_cb(const IecModel *model, const char *ln, int kind, const char *name,
                   int (*put)(void *u, const char *item), void *u) {
  char item[IEC_MMS_ITEM_MAX];
  CbAttr a[32];
  int n, i, w;
  w = snprintf(item, sizeof(item), "%s$%s$%s", ln, kind_fc(kind), name);
  if (w < 0 || (size_t)w >= sizeof(item)) return -1;
  if (put(u, item) != 0) return -1;
  n = cb_attrs(model, kind, a, 32);
  if (n < 1) return -1;
  for (i = 0; i < n; i++) {
    if (join_attr(item, sizeof(item), ln, kind, name, a[i].name) != 0) return -1;
    if (put(u, item) != 0) return -1;
  }
  return 0;
}

/* GetNameList：该域下控制块及属性。put 返回非 0 则整次失败。 */
int iec_cb_list_vars(const IecModel *model, const char *domain, int (*put)(void *u, const char *item), void *u) {
  const IecLd *ld;
  int i;
  if (!model || !put) return -1;
  ld = iec_ld_of_domain(model, domain);
  if (!ld) return 0;
  for (i = 0; i < model->nrcb; i++) {
    const IecRcb *r = &model->rcbs[i];
    /* 未绑数据集的报告控制块仍要进名字表，按逻辑节点所在域匹配。 */
    if (!r->ln || !r->ln->name || !r->name) continue;
    if (iec_ld_find_ln((IecLd *)ld, r->ln->name) != r->ln) continue;
    if (emit_cb(model, r->ln->name, r->buffered ? CB_BR : CB_RP, r->name, put, u) != 0) return -1;
  }
  if (iec_ld_has_sgcb(model, ld)) {
    if (emit_cb(model, "LLN0", CB_SG, "SGCB", put, u) != 0) return -1;
  }
  for (i = 0; i < model->ngse; i++) {
    const IecGse *g = &model->gses[i];
    if (!g->ln || !g->ln->name || !g->name || g->ld != ld) continue;
    if (emit_cb(model, g->ln->name, CB_GO, g->name, put, u) != 0) return -1;
  }
  for (i = 0; i < model->nsv; i++) {
    const IecSvCb *s = &model->svs[i];
    if (!s->ln || !s->ln->name || !s->name || s->ld != ld) continue;
    if (emit_cb(model, s->ln->name, s->uni ? CB_US : CB_MS, s->name, put, u) != 0) return -1;
  }
  for (i = 0; i < model->nlcb; i++) {
    const IecLcb *l = &model->lcbs[i];
    if (!l->ln || !l->ln->name || !l->name || l->ld != ld) continue;
    if (emit_cb(model, l->ln->name, CB_LG, l->name, put, u) != 0) return -1;
  }
  return 0;
}
