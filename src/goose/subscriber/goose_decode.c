/* goose.c：解码、allData 与 ExtRef 匹配。 */
/* 解开一帧 GOOSE。goid、st_num、sq_num、第一个布尔均可空。
   frame 以太网帧；len 字节长度；goid 写出 goID，可空；goid_cap goid 容量；st_num stNum，可空；sq_num sqNum，可空；bool_value 首个布尔，可空；has_bool 是否有布尔，可空。 */
int iec_goose_decode(const uint8_t *frame, size_t len, char *goid, size_t goid_cap, uint32_t *st_num,
                     uint32_t *sq_num, int *bool_value, int *has_bool) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t n;
  uint32_t st = 0, sq = 0, tal = 0, conf = 0, numdat = 0;
  char idbuf[IEC_VISID_MAX];
  int got_ref = 0, got_tal = 0, got_ds = 0, got_id = 0, got_t = 0, got_st = 0, got_sq = 0;
  int got_conf = 0, got_nds = 0, got_num = 0, got_data = 0, got_sim = 0, got_sec = 0;
  uint8_t *hold = NULL;
  const uint8_t *use = frame;
  size_t use_n = len;
  int rc = IEC_ERR_PARSE;
  if (has_bool) *has_bool = 0;
  idbuf[0] = 0;
  if (iec_sec_l2_check(frame, len, IEC_ETH_GOOSE) < 0) return IEC_ERR_PARSE; /* 62351-6 扩展必须验过 */
  if (goose_open(frame, len, &hold, &use, &use_n) != IEC_OK) {
    free(hold);
    return IEC_ERR_PARSE;
  }
  frame = use;
  len = use_n;
  if (goose_pdu_rd(frame, len, &rd) != IEC_OK) {
    free(hold);
    return IEC_ERR_PARSE;
  }
  while (iec_rd_tlv(&rd, &tag, &val, &n) == 0) {
    if (tag == IEC_GOOSE_GOCBREF) {
      if (got_ref) goto done; /* 同一字段只能出现一次 */
      if (n == 0 || !iec_vis_charset_ok(val, n)) goto done; /* GoCBRef 只能 ISO 646 可打印 */
      got_ref = 1;
    } else if (tag == IEC_GOOSE_TAL) {
      if (got_tal) goto done;
      if (iec_rd_uint(val, n, &tal) != 0 || !tal) goto done; /* TAL 不能是 0 */
      got_tal = 1;
    } else if (tag == IEC_GOOSE_DATSET) {
      if (got_ds) goto done;
      if (!n || !iec_vis_charset_ok(val, n)) goto done; /* DatSet 不能空，且只能 ISO 646 可打印 */
      got_ds = 1;
    } else if (tag == IEC_GOOSE_GOID) {
      if (got_id) goto done;
      if (!n || !iec_vis_charset_ok(val, n) || iec_copy_vis_fit(val, n, idbuf, sizeof(idbuf)) != 0)
        goto done; /* GoID 不能空，且只能 ISO 646 可打印 */
      got_id = 1;
      if (goid && goid_cap) {
        if (iec_copy_vis_fit(val, n, goid, goid_cap) != 0) {
          rc = IEC_ERR_ARG;
          goto done;
        }
      }
    } else if (tag == IEC_GOOSE_T) {
      if (got_t) goto done;
      if (n != 8) goto done;
      got_t = 1;
    } else if (tag == IEC_GOOSE_STNUM) {
      if (got_st) goto done;
      if (iec_rd_uint(val, n, &st) != 0 || !st) goto done; /* stNum 从 1 起，不能是 0 */
      got_st = 1;
    } else if (tag == IEC_GOOSE_SQNUM) {
      if (got_sq) goto done;
      if (iec_rd_uint(val, n, &sq) != 0) goto done;
      got_sq = 1;
    } else if (tag == IEC_GOOSE_SIMULATION) {
      if (got_sim) goto done;
      if (n != 1) goto done;
      got_sim = 1;
    } else if (tag == IEC_GOOSE_CONFREV) {
      if (got_conf) goto done;
      if (iec_rd_uint(val, n, &conf) != 0) goto done; /* confRev 允许为 0 */
      got_conf = 1;
    } else if (tag == IEC_GOOSE_NDSCOM) {
      if (got_nds) goto done;
      if (n != 1) goto done;
      got_nds = 1;
    } else if (tag == IEC_GOOSE_NUMDAT) {
      if (got_num) goto done;
      if (iec_rd_uint(val, n, &numdat) != 0 || !numdat) goto done; /* numDatSetEntries 不能是 0 */
      got_num = 1;
    } else if (tag == IEC_GOOSE_ALLDATA) {
      IecRd inner;
      uint8_t t2;
      const uint8_t *v2;
      size_t n2;
      int nd = 0;
      if (got_data) goto done;
      inner.p = val;
      inner.n = n;
      inner.off = 0;
      while (iec_rd_tlv(&inner, &t2, &v2, &n2) == 0) {
        if (!goose_data_tag(t2)) goto done; /* allData 成员必须是 MMS Data */
        nd++;
        if (bool_value && has_bool && !*has_bool && t2 == IEC_MMS_DATA_BOOL && n2 == 1) {
          *bool_value = v2[0] ? 1 : 0;
          *has_bool = 1;
        }
      }
      if (inner.off != inner.n) goto done;
      got_data = 1;
      if (got_num && nd != (int)numdat) goto done;
    } else if (tag == 0x8C || tag == 0xAC) {
      if (got_sec) goto done; /* security [12] 只能出现一次 */
      got_sec = 1;
    } else {
      (void)tag; /* 未知可选标签跳过，便于以后扩展 */
    }
  }
  if (rd.off != rd.n) goto done; /* PDU 内容必须刚好走完 */
  /* goID 可选，ndsCom 缺省 FALSE。其余 8-1 必选字段缺一不可。 */
  if (!got_ref || !got_tal || !got_ds || !got_t || !got_st || !got_sq || !got_conf || !got_num || !got_data)
    goto done;
  if (st_num) *st_num = st;
  if (sq_num) *sq_num = sq;
  if (goid && goid_cap && !got_id) goid[0] = 0;
  (void)tal;
  (void)conf;
  (void)got_nds;
  rc = IEC_OK;
done:
  free(hold);
  return rc;
}

/* 取出 GOOSE APDU 里 allData 的原始 MMS Data。
   frame 以太网帧；len 字节长度；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_goose_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t n;
  int found = 0;
  uint8_t *hold = NULL;
  const uint8_t *use = frame;
  size_t use_n = len;
  int rc = IEC_ERR_PARSE;
  if (out_len) *out_len = 0;
  if (iec_goose_decode(frame, len, NULL, 0, NULL, NULL, NULL, NULL) != IEC_OK)
    return IEC_ERR_PARSE; /* 必选字段和 DatSet/goID 与 decode 同一套 */
  if (goose_open(frame, len, &hold, &use, &use_n) != IEC_OK) {
    free(hold);
    return IEC_ERR_PARSE;
  }
  if (goose_pdu_rd(use, use_n, &rd) != IEC_OK) {
    free(hold);
    return IEC_ERR_PARSE;
  }
  while (iec_rd_tlv(&rd, &tag, &val, &n) == 0) {
    if (tag == IEC_GOOSE_ALLDATA) {
      if (dst && n > cap) {
        rc = IEC_ERR_ARG;
        goto done;
      }
      if (dst && n) memcpy(dst, val, n);
      if (out_len) *out_len = n;
      found = 1;
    }
  }
  if (rd.off != rd.n) goto done; /* PDU 内容必须刚好走完 */
  rc = found ? IEC_OK : IEC_ERR_PARSE;
done:
  free(hold);
  return rc;
}

/* 本条 ExtRef 是否对上这一帧：srcCBName / APPID / confRev，没有过滤条件时跟已匹配的 GoCB。
   e ExtRef；goid goID；appid APPID；conf_rev ConfRev；gse 已匹配的本地控制块，可空。 */
static int ext_match(const IecExtRef *e, const char *goid, uint16_t appid, uint32_t conf_rev, const IecGse *gse,
                     const char *peer_cb) {
  if (!e) return 0;
  /* serviceType 标明 SMV 的虚端子不吃 GOOSE。空则按 GOOSE 处理（老 SCD 常见）。 */
  if (e->svc[0] && strcmp(e->svc, "GOOSE") != 0) return 0;
  if (e->cb[0]) {
    if (!goid || (!strstr(goid, e->cb) && strcmp(goid, e->cb) != 0)) {
      if ((!gse || !gse->name || strcmp(gse->name, e->cb) != 0) && (!peer_cb || strcmp(peer_cb, e->cb) != 0)) return 0;
    }
  }
  if (e->appid && e->appid != appid) return 0;
  if (e->conf_rev && e->conf_rev != conf_rev) return 0;
  if (!e->cb[0] && !e->appid && !e->conf_rev && !gse && !peer_cb) return 0;
  return 1;
}

/* dst 是否就是该成员或落在该成员下面。 */
static int goose_node_hits(const IecNode *dst, const IecNode *mem) {
  const IecNode *p;
  if (!dst || !mem) return 0;
  for (p = dst; p; p = p->parent) {
    if (p == mem) return 1;
  }
  return 0;
}

/* ExtRef 的 doName/daName 是否对上这个数据集成员。 */
static int goose_ext_src(const IecExtRef *e, IecNode *mem) {
  char ref[IEC_OBJREF_MAX];
  const IecNode *p;
  const char *tail;
  if (!e || !mem) return 0;
  if (goose_node_hits(e->dst, mem)) return 1;
  if (!e->don[0] && !e->dan[0]) return 0;
  for (p = mem; p; p = p->parent) {
    if (e->don[0] && p->name && strcmp(p->name, e->don) == 0) break;
  }
  if (e->don[0] && !p) return 0;
  if (!e->dan[0]) return 1;
  tail = strrchr(e->dan, '.');
  tail = tail ? tail + 1 : e->dan;
  if (mem->name && strcmp(mem->name, tail) == 0) return 1;
  if (iec_node_obj_ref(mem, ref, sizeof(ref)) == IEC_OK && strstr(ref, e->dan)) return 1;
  return 0;
}

