/* goose.c：订阅应用与存活。 */
/* goose.c：应用、监视与控制块设置。 */

/* 按 APPID / goID / confRev 对上控制块，丢掉检修/仿真帧，再按匹配的 ExtRef 写入。
   model 模型句柄；frame 以太网帧；len 字节长度。 */
int iec_goose_apply(IecModel *model, const uint8_t *frame, size_t len) {
  iec_model_lock(model);

  char goid[IEC_VISID_MAX];
  uint8_t *ad = NULL;
  const uint8_t *ad_src = NULL;
  size_t an = 0;
  IecRd rd, pdu;
  uint8_t tag;
  const uint8_t *val;
  size_t n;
  uint16_t appid = 0;
  uint32_t conf_rev = 0, tal = 0, st_num = 0, sq_num = 0, numdat = 0;
  int sim_apdu = 0, sim_hdr = 0, has_num = 0, ndata = 0, nds_com = 0, dup = 0;
  int got_ref = 0, got_tal = 0, got_ds = 0, got_id = 0, got_t = 0, got_st = 0, got_sq = 0;
  int got_conf = 0, got_nds = 0, got_sim = 0, got_data = 0, got_sec = 0;
  IecGse *gse = NULL;
  IecSubCb *sub = NULL;
  int i, ei = 0;
  uint8_t *hold = NULL;
  const uint8_t *use = frame;
  size_t use_n = len;
  int rc = IEC_ERR_PARSE;
  if (!model || !frame) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  if (model->cli_svc_seen && !(model->cli_svc & IEC_CLI_GOOSE))
    {
      iec_model_unlock(model);
      return IEC_ERR_STATE;
    }
 /* ClientServices 没开 goose，不能订阅 */
  goid[0] = 0;
  if (iec_goose_decode(frame, len, goid, sizeof(goid), &st_num, &sq_num, NULL, NULL) != IEC_OK)
    {
      iec_model_unlock(model);
      return IEC_ERR_PARSE;
    }
  if (iec_l2_need_ok(model, 0) != IEC_OK) {
    iec_model_unlock(model);
    return IEC_ERR_STATE; /* SCL 要求签名/加密，但还没设密钥 */
  }
  if (iec_sec_l2_on(model, 0) && iec_sec_l2_check(frame, len, IEC_ETH_GOOSE) == 0) {
    iec_model_unlock(model);
    return IEC_ERR_PARSE; /* 本端已开 62351-6 时，无签名帧不收 */
  }
 /* apply 与 decode 同一套必选字段和一次性检查 */
  if (iec_eth_92hdr(frame, len, IEC_ETH_GOOSE, &appid, &sim_hdr) != 0) {
   iec_model_unlock(model);
   return IEC_ERR_PARSE;
 }

  if (goose_open(frame, len, &hold, &use, &use_n) != IEC_OK) {
    iec_model_unlock(model);
    return IEC_ERR_PARSE;
  }
  if (goose_pdu_rd(use, use_n, &pdu) != IEC_OK) {
    free(hold);
    iec_model_unlock(model);
    return IEC_ERR_PARSE;
  }

  while (iec_rd_tlv(&pdu, &tag, &val, &n) == 0) {
    if (tag == IEC_GOOSE_GOCBREF) {
      if (got_ref) goto done;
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
      if (!n || !iec_vis_charset_ok(val, n) || iec_copy_vis_fit(val, n, goid, sizeof(goid)) != 0)
        goto done; /* GoID 不能空，且只能 ISO 646 可打印 */
      got_id = 1;
    } else if (tag == IEC_GOOSE_T) {
      if (got_t) goto done;
      if (n != 8) goto done;
      got_t = 1;
    } else if (tag == IEC_GOOSE_STNUM) {
      if (got_st) goto done;
      if (iec_rd_uint(val, n, &st_num) != 0 || !st_num) goto done; /* stNum 从 1 起，不能是 0 */
      got_st = 1;
    } else if (tag == IEC_GOOSE_SQNUM) {
      if (got_sq) goto done;
      if (iec_rd_uint(val, n, &sq_num) != 0) goto done;
      got_sq = 1;
    } else if (tag == IEC_GOOSE_CONFREV) {
      if (got_conf) goto done;
      if (iec_rd_uint(val, n, &conf_rev) != 0) goto done; /* confRev 允许为 0 */
      got_conf = 1;
    } else if (tag == IEC_GOOSE_SIMULATION) {
      if (got_sim) goto done;
      if (n != 1) goto done;
      sim_apdu = val[0] ? 1 : 0;
      got_sim = 1;
    } else if (tag == IEC_GOOSE_NDSCOM) {
      if (got_nds) goto done;
      if (n != 1) goto done;
      nds_com = val[0] ? 1 : 0;
      got_nds = 1;
    } else if (tag == IEC_GOOSE_NUMDAT) {
      if (has_num) goto done;
      if (iec_rd_uint(val, n, &numdat) != 0 || !numdat) goto done; /* numDatSetEntries 不能是 0 */
      has_num = 1;
    } else if (tag == IEC_GOOSE_ALLDATA) {
      if (got_data) goto done;
      ad_src = val;
      an = n;
      got_data = 1;
    } else if (tag == 0x8C || tag == 0xAC) {
      if (got_sec) goto done; /* security [12] 只能出现一次 */
      got_sec = 1;
    } else {
      (void)tag; /* 未知可选标签跳过，便于以后扩展 */
    }
  }
  if (pdu.off != pdu.n) goto done;

  /* goID 可选，ndsCom 缺省 FALSE。 */
  if (!got_ref || !got_tal || !got_ds || !got_t || !got_st || !got_sq || !got_conf || !has_num || !got_data)
    goto done;

  if (nds_com) {
    rc = IEC_OK;
    goto done;
  }
 /* 需要对端组态，订阅侧不用这帧 */
  /* Ed2：仿真位置位且本装置未进仿真，整帧丢掉。Ed1 不接收仿真帧。 */
  if ((sim_apdu || sim_hdr) && !iec_model_sim_active(model)) {
    rc = IEC_OK;
    goto done;
  }

  for (i = 0; i < model->ngse; i++) {
    IecGse *g = &model->gses[i];
    if (goid[0] && g->go_id[0] && strcmp(g->go_id, goid) != 0) continue;
    if (g->appid && appid && g->appid != appid) continue;
    if (g->conf_rev && g->conf_rev != conf_rev) continue; /* confRev 为 0 也要按值比较 */
    gse = g;
    if (g->rx_seen && g->rx_st == st_num && g->rx_sq == sq_num) dup = 1;
    else if (g->rx_seen) {
      /* 同一状态下只收序号前进的重传；sqNum 从很大回到很小视为回绕。 */
      if (st_num == g->rx_st) {
        uint32_t d = sq_num - g->rx_sq;
        if (d == 0 || d > 0x80000000u) {
          rc = IEC_OK;
          goto done; /* 迟到或乱序重传丢掉 */
        }
      } else if (st_num < g->rx_st) {
        /* 发布端重启常见 stNum 回到 1；TAL 已超时也允许重新跟上。 */
        if (!(st_num == 1 || !g->rx_live)) {
          rc = IEC_OK;
          goto done;
        }
      }
      /* stNum 向前跳变：中间状态丢失，仍收下这一帧。 */
    }
    g->rx_ms = model->now_ms;
    g->rx_tal = tal;
    g->rx_live = 1;
    g->rx_sim = (sim_apdu || sim_hdr) ? 1 : 0;
    g->rx_st = st_num;
    g->rx_sq = sq_num;
    g->rx_conf_rev = conf_rev;
    g->rx_seen = 1;
    break;
  }
  if (!gse) {
    sub = iec_sub_find(model, 0, goid, appid, conf_rev);
    if (sub) {
      if (sub->rx_seen && sub->rx_st == st_num && sub->rx_sq == sq_num) dup = 1;
      else if (sub->rx_seen) {
        if (st_num == sub->rx_st) {
          uint32_t d = sq_num - sub->rx_sq;
          if (d == 0 || d > 0x80000000u) {
            rc = IEC_OK;
            goto done;
          }
        } else if (st_num < sub->rx_st) {
          if (!(st_num == 1 || !sub->rx_live)) {
            rc = IEC_OK;
            goto done;
          }
        }
      }
      sub->rx_ms = model->now_ms;
      sub->rx_tal = tal;
      sub->rx_live = 1;
      sub->rx_sim = (sim_apdu || sim_hdr) ? 1 : 0;
      sub->rx_st = st_num;
      sub->rx_sq = sq_num;
      sub->rx_conf_rev = conf_rev;
      sub->rx_seen = 1;
    }
  }
  if (dup) {
    iec_watch_refresh(model);
    rc = IEC_OK;
    goto done; /* 同一 stNum+sqNum 只刷新存活，不重写 ExtRef */
  }
  if (!ad_src) goto done;
  {
    static _Thread_local uint8_t *g_ad;
    static _Thread_local size_t g_ad_cap;
    size_t need = an ? an : 1;
    if (need > g_ad_cap || !g_ad) {
      uint8_t *p = (uint8_t *)realloc(g_ad, need);
      if (!p) {
        rc = IEC_ERR_NOMEM;
        goto done;
      }
      g_ad = p;
      g_ad_cap = need;
    }
    ad = g_ad;
  }
  if (an) memcpy(ad, ad_src, an); /* 只复制本帧已扫到的 allData，不再整帧重解 */
  rd.p = ad;
  rd.n = an;
  rd.off = 0;
  if (goose_alldata_n(ad, an, &ndata) != 0) goto done;
  if (has_num && ndata != (int)numdat) goto done; /* numDatSetEntries 必须等于 allData 个数 */
  if (gse && gse->ds && ndata != gse->ds->nmem) goto done; /* 对上本地数据集时成员个数必须一致 */
  if (!gse && sub && sub->nmem && ndata != sub->nmem) goto done; /* 对上对端数据集时成员个数必须一致 */
  {
    static _Thread_local size_t *g_starts;
    static _Thread_local size_t *g_lens;
    static _Thread_local int g_nmem;
    size_t *starts = NULL, *lens = NULL;
    int mi, seq = 0;
    if (ndata > g_nmem || !g_starts || !g_lens) {
      size_t *ps = (size_t *)realloc(g_starts, (size_t)(ndata ? ndata : 1) * sizeof(size_t));
      size_t *pl = (size_t *)realloc(g_lens, (size_t)(ndata ? ndata : 1) * sizeof(size_t));
      if (!ps || !pl) {
        if (ps) g_starts = ps;
        if (pl) g_lens = pl;
        rc = IEC_ERR_NOMEM;
        goto done;
      }
      g_starts = ps;
      g_lens = pl;
      g_nmem = ndata;
    }
    starts = g_starts;
    lens = g_lens;
    rd.off = 0;
    for (mi = 0; mi < ndata; mi++) {
      starts[mi] = rd.off;
      if (iec_rd_tlv(&rd, &tag, &val, &n) != 0) {
        goto done; /* allData 半截 TLV 不能当成功 */
      }
      lens[mi] = rd.off - starts[mi];
    }
    /* 按 goID 对上的本地数据集：allData 按成员顺序写入。正在发布的 GoCB 不覆盖本装置过程值。 */
    if (gse && gse->ds && !gse->go_ena) {
      for (mi = 0; mi < gse->ds->nmem; mi++) {
        if (!gse->ds->mem[mi]) continue;
        if (iec_data_apply(model, gse->ds->mem[mi], rd.p + starts[mi], lens[mi]) != IEC_OK) {
          rc = IEC_ERR;
          goto done;
        }
      }
    }
    for (ei = 0; ei < model->nref; ei++) {
      IecExtRef *e = &model->ext[ei];
      int hit = -1;
      if (!ext_match(e, goid, appid, conf_rev, gse, sub ? sub->cb : NULL) || !e->dst) continue;
      if (gse && gse->ds && (e->don[0] || e->dan[0])) {
        for (mi = 0; mi < gse->ds->nmem && mi < ndata; mi++) {
          if (goose_ext_src(e, gse->ds->mem[mi])) {
            hit = mi;
            break;
          }
        }
      } else if (!gse && sub && sub->nmem && (e->don[0] || e->dan[0])) {
        for (mi = 0; mi < sub->nmem && mi < ndata; mi++) {
          if (iec_sub_mem_hits(e, &sub->mem[mi])) {
            hit = mi;
            break;
          }
        }
      } else if (seq < ndata) {
        hit = seq++; /* 没有 doName/daName 时仍按出现顺序配对 */
      }
      if (hit < 0) continue;
      if (iec_data_apply(model, e->dst, rd.p + starts[hit], lens[hit]) != IEC_OK) {
        rc = IEC_ERR;
        goto done;
      }
      e->last_ms = model->now_ms;
      e->tal_ms = tal;
      e->live = 1;
    }
  }
  iec_watch_refresh(model);
  rc = IEC_OK;
done:
  free(hold);
  iec_model_unlock(model);
  return rc;
}

/* 问这一路最近收到的 GOOSE 是否仍在存活时间内。 */
int iec_goose_live(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return 0;
  return model->gses[index].rx_live ? 1 : 0;
}

