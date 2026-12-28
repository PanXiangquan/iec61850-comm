/* goose.c：订阅应用与存活。 */
/* goose.c：应用、监视与控制块设置。 */

/* 按 APPID / goID / confRev 对上控制块，丢掉检修/仿真帧，再按匹配的 ExtRef 写入。
   model 模型句柄；frame 以太网帧；len 字节长度。 */
int iec_goose_apply(IecModel *model, const uint8_t *frame, size_t len) {
  iec_model_lock(model);

  char goid[IEC_VISID_MAX];
  uint8_t *ad = NULL;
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
  int i, ei = 0;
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
  if (iec_sec_l2_on(model, 0) && iec_sec_l2_check(frame, len, IEC_ETH_GOOSE) == 0) {
    iec_model_unlock(model);
    return IEC_ERR_PARSE; /* 本端已开 62351-6 时，无签名帧不收 */
  }
 /* apply 与 decode 同一套必选字段和一次性检查 */
  if (iec_eth_92hdr(frame, len, IEC_ETH_GOOSE, &appid, &sim_hdr) != 0) {
   iec_model_unlock(model);
   return IEC_ERR_PARSE;
 }

  if (goose_pdu_rd(frame, len, &pdu) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_PARSE;
 }

  while (iec_rd_tlv(&pdu, &tag, &val, &n) == 0) {
    if (tag == IEC_GOOSE_GOCBREF) {
      if (got_ref) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      if (n == 0 || !iec_vis_charset_ok(val, n)) { iec_model_unlock(model); return IEC_ERR_PARSE; } /* GoCBRef 只能 ISO 646 可打印 */
      got_ref = 1;
    } else if (tag == IEC_GOOSE_TAL) {
      if (got_tal) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      if (iec_rd_uint(val, n, &tal) != 0 || !tal) { iec_model_unlock(model); return IEC_ERR_PARSE; } /* TAL 不能是 0 */
      got_tal = 1;
    } else if (tag == IEC_GOOSE_DATSET) {
      if (got_ds) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      if (!n || !iec_vis_charset_ok(val, n)) { iec_model_unlock(model); return IEC_ERR_PARSE; } /* DatSet 不能空，且只能 ISO 646 可打印 */
      got_ds = 1;
    } else if (tag == IEC_GOOSE_GOID) {
      if (got_id) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      if (!n || !iec_vis_charset_ok(val, n) || iec_copy_vis_fit(val, n, goid, sizeof(goid)) != 0)
        { iec_model_unlock(model); return IEC_ERR_PARSE; } /* GoID 不能空，且只能 ISO 646 可打印 */
      got_id = 1;
    } else if (tag == IEC_GOOSE_T) {
      if (got_t) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      if (n != 8) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      got_t = 1;
    } else if (tag == IEC_GOOSE_STNUM) {
      if (got_st) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      if (iec_rd_uint(val, n, &st_num) != 0 || !st_num) { iec_model_unlock(model); return IEC_ERR_PARSE; } /* stNum 从 1 起，不能是 0 */
      got_st = 1;
    } else if (tag == IEC_GOOSE_SQNUM) {
      if (got_sq) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      if (iec_rd_uint(val, n, &sq_num) != 0) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      got_sq = 1;
    } else if (tag == IEC_GOOSE_CONFREV) {
      if (got_conf) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      if (iec_rd_uint(val, n, &conf_rev) != 0 || !conf_rev) { iec_model_unlock(model); return IEC_ERR_PARSE; } /* confRev 不能是 0 */
      got_conf = 1;
    } else if (tag == IEC_GOOSE_SIMULATION) {
      if (got_sim) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      if (n != 1) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      sim_apdu = val[0] ? 1 : 0;
      got_sim = 1;
    } else if (tag == IEC_GOOSE_NDSCOM) {
      if (got_nds) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      if (n != 1) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      nds_com = val[0] ? 1 : 0;
      got_nds = 1;
    } else if (tag == IEC_GOOSE_NUMDAT) {
      if (has_num) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      if (iec_rd_uint(val, n, &numdat) != 0 || !numdat) { iec_model_unlock(model); return IEC_ERR_PARSE; } /* numDatSetEntries 不能是 0 */
      has_num = 1;
    } else if (tag == IEC_GOOSE_ALLDATA) {
      if (got_data) { iec_model_unlock(model); return IEC_ERR_PARSE; }
      got_data = 1; /* apply 从整帧再取 allData */
    } else if (tag == 0x8C || tag == 0xAC) {
      if (got_sec) { iec_model_unlock(model); return IEC_ERR_PARSE; } /* security [12] 只能出现一次 */
      got_sec = 1;
    } else if (!goose_tag_ok(tag)) {
      { iec_model_unlock(model); return IEC_ERR_PARSE; } /* 不认识的 GOOSE 标签失败 */
    }
  }
  if (pdu.off != pdu.n) {
   iec_model_unlock(model);
   return IEC_ERR_PARSE;
 }

  /* goID 可选，ndsCom 缺省 FALSE。 */
  if (!got_ref || !got_tal || !got_ds || !got_t || !got_st || !got_sq || !got_conf || !has_num || !got_data)
    {
      iec_model_unlock(model);
      return IEC_ERR_PARSE;
    }

  if (nds_com) {
   iec_model_unlock(model);
   return IEC_OK;
 }
 /* 需要对端组态，订阅侧不用这帧 */
  /* Ed2：仿真位置位且本装置未进仿真，整帧丢掉。Ed1 不接收仿真帧。 */
  if ((sim_apdu || sim_hdr) && !iec_model_sim_active(model)) {
   iec_model_unlock(model);
   return IEC_OK;
 }

  for (i = 0; i < model->ngse; i++) {
    IecGse *g = &model->gses[i];
    if (goid[0] && g->go_id[0] && strcmp(g->go_id, goid) != 0) continue;
    if (g->appid && appid && g->appid != appid) continue;
    if (g->conf_rev && conf_rev && g->conf_rev != conf_rev) continue;
    gse = g;
    if (g->rx_seen && g->rx_st == st_num && g->rx_sq == sq_num) dup = 1;
    else if (g->rx_seen) {
      /* 同一状态下只收序号前进的重传；sqNum 从很大回到很小视为回绕。 */
      if (st_num == g->rx_st) {
        uint32_t d = sq_num - g->rx_sq;
        if (d == 0 || d > 0x80000000u) {
          iec_model_unlock(model);
          return IEC_OK; /* 迟到或乱序重传丢掉 */
        }
      } else if (st_num < g->rx_st) {
        /* 发布端重启常见 stNum 回到 1；TAL 已超时也允许重新跟上。 */
        if (!(st_num == 1 || !g->rx_live)) {
          iec_model_unlock(model);
          return IEC_OK;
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
  if (dup) {
    iec_watch_refresh(model);
    { iec_model_unlock(model); return IEC_OK; } /* 同一 stNum+sqNum 只刷新存活，不重写 ExtRef */
  }
  if (iec_goose_alldata(frame, len, NULL, 0, &an) != IEC_OK) {
   iec_model_unlock(model);
   return IEC_ERR_PARSE;
 }

  ad = (uint8_t *)malloc(an ? an : 1);
  if (!ad) {
   iec_model_unlock(model);
   return IEC_ERR_NOMEM;
 }

  if (iec_goose_alldata(frame, len, ad, an, &an) != IEC_OK) {
    free(ad);
    { iec_model_unlock(model); return IEC_ERR_PARSE; }
  }
  rd.p = ad;
  rd.n = an;
  rd.off = 0;
  if (goose_alldata_n(ad, an, &ndata) != 0) {
    free(ad);
    { iec_model_unlock(model); return IEC_ERR_PARSE; }
  }
  if (has_num && ndata != (int)numdat) {
    free(ad);
    { iec_model_unlock(model); return IEC_ERR_PARSE; } /* numDatSetEntries 必须等于 allData 个数 */
  }
  if (gse && gse->ds && ndata != gse->ds->nmem) {
    free(ad);
    { iec_model_unlock(model); return IEC_ERR_PARSE; } /* 对上本地数据集时成员个数必须一致 */
  }
  while (rd.off < rd.n) {
    size_t start = rd.off;
    IecExtRef *e = NULL;
    if (iec_rd_tlv(&rd, &tag, &val, &n) != 0) {
      free(ad);
      { iec_model_unlock(model); return IEC_ERR_PARSE; } /* allData 半截 TLV 不能当成功 */
    }
    while (ei < model->nref) {
      if (ext_match(&model->ext[ei], goid, appid, conf_rev, gse)) {
        e = &model->ext[ei++];
        break;
      }
      ei++;
    }
    if (e && e->dst) {
      if (iec_data_apply(model, e->dst, rd.p + start, rd.off - start) != IEC_OK) {
        free(ad);
        { iec_model_unlock(model); return IEC_ERR; }
      }
      e->last_ms = model->now_ms;
      e->tal_ms = tal;
      e->live = 1;
    }
  }
  free(ad);
  iec_watch_refresh(model);
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

/* 问这一路最近收到的 GOOSE 是否仍在存活时间内。 */
int iec_goose_live(const IecModel *model, int index) {
  if (!model || index < 0 || index >= model->ngse) return 0;
  return model->gses[index].rx_live ? 1 : 0;
}

