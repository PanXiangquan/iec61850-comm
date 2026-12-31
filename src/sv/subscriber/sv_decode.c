/* sv.c：解码、解包与订阅应用。 */
/* 把一个 ASDU 的标签填进 out。未知可选标签跳过。缺 svID/smpCnt/confRev/smpSynch/seqData 或半截失败。
   p/n ASDU 内容；out 输出。 */
static int fill_asdu(const uint8_t *p, size_t n, IecSvAsdu *out) {
  IecRd rd;
  uint8_t tag;
  const uint8_t *val;
  size_t l;
  uint32_t u;
  int got_id = 0, got_cnt = 0, got_seq = 0, got_conf = 0;
  int got_ds = 0, got_refr = 0, got_syn = 0, got_rate = 0, got_mod = 0, got_gm = 0;
  memset(out, 0, sizeof(*out));
  rd.p = p;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &val, &l) == 0) {
    if (tag == IEC_SV_SVID) {
      if (got_id) return -1; /* 同一字段只能出现一次 */
      if (!iec_vis_charset_ok(val, l) || iec_copy_vis_fit(val, l, out->svid, sizeof(out->svid)) != 0)
        return -1; /* svID 只能 ISO 646 可打印 */
      got_id = out->svid[0] ? 1 : 0;
      if (!got_id) return -1;
    } else if (tag == IEC_SV_DATSET) {
      if (got_ds) return -1;
      if (!l || !iec_vis_charset_ok(val, l) || iec_copy_vis_fit(val, l, out->datset, sizeof(out->datset)) != 0)
        return -1; /* DatSet 若出现则不能空，且只能 ISO 646 可打印 */
      got_ds = 1;
    } else if (tag == IEC_SV_SMPCNT) {
      if (got_cnt) return -1;
      if (iec_rd_uint(val, l, &u) != 0 || u > 65535u) return -1; /* smpCnt 是 16 位 */
      out->smp_cnt = (uint16_t)u;
      got_cnt = 1;
    } else if (tag == IEC_SV_CONFREV) {
      if (got_conf) return -1;
      if (iec_rd_uint(val, l, &out->conf_rev) != 0 || !out->conf_rev) return -1; /* confRev 不能是 0 */
      got_conf = 1; /* 9-2 ASDU 必选 confRev */
    } else if (tag == IEC_SV_REFRTM) {
      if (got_refr) return -1;
      if (l != 8) return -1; /* RefrTm 是 8 字节 UtcTime */
      memcpy(out->refr_tm, val, 8);
      out->has_refr = 1;
      got_refr = 1;
    } else if (tag == IEC_SV_SMPSYNCH) {
      if (got_syn) return -1;
      if (iec_rd_uint(val, l, &u) != 0 || u > 2) return -1; /* SmpSynch 只能 0/1/2 */
      out->smp_synch = (uint8_t)u;
      got_syn = 1;
    } else if (tag == IEC_SV_SMPRATE) {
      if (got_rate) return -1;
      if (iec_rd_uint(val, l, &u) != 0 || !u || u > 65535u) return -1; /* SmpRate 是 16 位且不能是 0 */
      out->smp_rate = (uint16_t)u;
      out->has_rate = 1;
      got_rate = 1;
    } else if (tag == IEC_SV_SEQDATA) {
      if (got_seq) return -1;
      if (!l) return -1; /* seqData 不能空 */
      out->sample = val;
      out->sample_len = l;
      got_seq = 1;
    } else if (tag == IEC_SV_SMPMOD) {
      if (got_mod) return -1;
      if (iec_rd_uint(val, l, &u) != 0 || u > 2) return -1; /* SmpMod 只能 0/1/2 */
      out->smp_mod = (uint16_t)u;
      out->has_mod = 1;
      got_mod = 1;
    } else if (tag == IEC_SV_GMID) {
      if (got_gm) return -1;
      if (l != 8) return -1; /* gmIdentity 是 8 字节 */
      memcpy(out->gm_id, val, 8);
      out->has_gm = 1;
      got_gm = 1;
    } else {
      (void)tag; /* 未知可选标签跳过，便于以后扩展 */
    }
  }
  if (rd.off != rd.n) return -1; /* ASDU 里半截 TLV */
  if (!got_id || !got_cnt || !got_seq || !got_conf || !got_syn) return -1; /* svID/smpCnt/confRev/smpSynch/seqData 缺一不可 */
  return 0;
}

/* 解开 savPdu 里全部 ASDU。asdu/max 可只取前几个；out_n 写实际个数。 */
int iec_sv_decode_n(const uint8_t *frame, size_t len, IecSvAsdu *asdu, int max, int *out_n) {
  const uint8_t *apdu;
  size_t apdu_len;
  IecRd rd, seq;
  uint8_t tag;
  const uint8_t *val;
  size_t n;
  int got = 0, noasdu = -1, saw_seq = 0, saw_no = 0, saw_sec = 0;
  IecSvAsdu tmp;
  if (out_n) *out_n = 0;
  if (iec_sec_l2_check(frame, len, IEC_ETH_SV) < 0) return IEC_ERR_PARSE; /* 62351-6 扩展必须验过 */
  if (iec_sec_l2_sv_view(frame, len, &frame, &len) < 0) return IEC_ERR_PARSE; /* 加密 APDU 先解开 */
  if (iec_eth_apdu_body(frame, len, IEC_ETH_SV, &apdu, &apdu_len) != 0) return IEC_ERR_PARSE;
  rd.p = apdu;
  rd.n = apdu_len;
  rd.off = 0;
  if (iec_rd_tlv(&rd, &tag, &val, &n) != 0 || tag != IEC_SV_PDU) return IEC_ERR_PARSE;
  if (rd.off != rd.n) return IEC_ERR_PARSE; /* savPdu 后面不能剩半截 */
  rd.p = val;
  rd.n = n;
  rd.off = 0;
  while (iec_rd_tlv(&rd, &tag, &val, &n) == 0) {
    if (tag == IEC_SV_NOASDU) {
      uint32_t u = 0;
      if (saw_no) return IEC_ERR_PARSE; /* noASDU 只能出现一次 */
      if (iec_rd_uint(val, n, &u) != 0 || u < 1 || u > 255) return IEC_ERR_PARSE;
      noasdu = (int)u;
      saw_no = 1;
      continue;
    }
    if (tag == 0x81 || tag == 0xA1) {
      if (saw_sec) return IEC_ERR_PARSE; /* security [1] 只能出现一次 */
      saw_sec = 1;
      continue; /* security [1] 本库不解析 */
    }
    if (tag != IEC_SV_SEQASDU) continue; /* savPdu 未知可选标签跳过 */
    if (saw_seq) return IEC_ERR_PARSE; /* sequence-of-ASDU 只能出现一次 */
    seq.p = val;
    seq.n = n;
    seq.off = 0;
    while (iec_rd_tlv(&seq, &tag, &val, &n) == 0) {
      if (asdu && got >= max) {
        if (out_n) *out_n = got + 1;
        return IEC_ERR_ARG; /* 调用方缓冲装不下全部 ASDU */
      }
      if (fill_asdu(val, n, asdu ? &asdu[got] : &tmp) != 0) return IEC_ERR_PARSE;
      got++;
    }
    if (seq.off != seq.n) return IEC_ERR_PARSE; /* sequence-of-ASDU 半截 */
    saw_seq = 1;
  }
  if (rd.off != rd.n) return IEC_ERR_PARSE;
  if (!saw_seq || got < 1) return IEC_ERR_PARSE;
  if (noasdu < 1) return IEC_ERR_PARSE; /* savPdu 必须带 noASDU */
  if (noasdu != got) return IEC_ERR_PARSE; /* noASDU 必须等于实际 ASDU 数 */
  if (out_n) *out_n = got;
  return IEC_OK;
}

/* 解开一帧采样值（第一 ASDU）。svid、smp_cnt、sample 均可空。 */
int iec_sv_decode(const uint8_t *frame, size_t len, char *svid, size_t svid_cap, uint16_t *smp_cnt,
                  const uint8_t **sample, size_t *sample_len) {
  IecSvAsdu *as = NULL;
  int n = 0;
  IecSvAsdu a;
  as = (IecSvAsdu *)calloc(255, sizeof(IecSvAsdu));
  if (!as) return IEC_ERR_NOMEM;
  if (iec_sv_decode_n(frame, len, as, 255, &n) != IEC_OK || n < 1) {
    free(as);
    return IEC_ERR_PARSE;
  }
  a = as[0];
  free(as);
  if (svid && svid_cap && iec_copy_str_fit(svid, svid_cap, a.svid) != 0) return IEC_ERR_ARG;
  if (smp_cnt) *smp_cnt = a.smp_cnt;
  if (sample) *sample = a.sample;
  if (sample_len) *sample_len = a.sample_len;
  return IEC_OK;
}

/* 从 seqData 按位串排法还原 bit0 在最高位。
   p 字节；bit_len 位数。 */
static uint32_t unpack_bits(const uint8_t *p, int bit_len) {
  uint32_t bits = 0;
  int b;
  if (!p || bit_len < 0) return 0;
  if (bit_len > 32) bit_len = 32;
  for (b = 0; b < bit_len; b++) {
    if (p[b / 8] & (uint8_t)(0x80 >> (b % 8))) bits |= (1u << b);
  }
  return bits;
}

/* 按节点种类从 seqData 吃掉若干字节。write 非 0 才写入叶子。used 写出消耗长度。 */
static void unpack_node(const IecSvCb *s, IecNode *n, const uint8_t *p, size_t nleft, size_t *used, int write,
                        const char *fc) {
  IecNode *c;
  size_t o = 0, u;
  int le92 = s && s->le92;
  if (used) *used = 0;
  if (!n || !p) return;
  if (n->kind == IEC_KIND_STRUCT || n->kind == IEC_KIND_ARRAY) {
    for (c = n->child; c && o < nleft; c = c->next) {
      u = 0;
      if (fc && fc[0] && c->fc[0] && strcmp(c->fc, fc) != 0) continue;
      unpack_node(s, c, p + o, nleft - o, &u, write, fc);
      if (!u && c->kind != IEC_KIND_STRUCT && c->kind != IEC_KIND_ARRAY && !(le92 && c->kind == IEC_KIND_BITSTR)) break;
      o += u;
    }
    if (used) *used = o;
    return;
  }
  if (le92 && n->kind == IEC_KIND_BITSTR) return;
  if (n->kind == IEC_KIND_BOOL && nleft >= 1) {
    if (write) iec_node_set_bool(n, p[0] ? 1 : 0);
    if (used) *used = 1;
    return;
  }
  if (n->kind == IEC_KIND_FLOAT && n->bit_len == 64 && nleft >= 8) {
    uint64_t u64 = get64(p);
    double d;
    memcpy(&d, &u64, 8);
    if (write) iec_node_set_double(n, d);
    if (used) *used = 8;
    return;
  }
  if (n->kind == IEC_KIND_FLOAT && nleft >= 4) {
    uint32_t u32 = get32(p);
    float f;
    memcpy(&f, &u32, 4);
    if (write) iec_node_set_float(n, f);
    if (used) *used = 4;
    return;
  }
  if (n->kind == IEC_KIND_INT && le92 && nleft >= 8) {
    IecNode *q = n->parent ? iec_node_child_named(n->parent, "q") : NULL;
    if (write) {
      iec_node_set_int(n, (int32_t)get32(p));
      if (q) iec_node_set_bitstr(q, unpack_bits(p + 4, 13), 13);
    }
    if (used) *used = 8;
    return;
  }
  if ((n->kind == IEC_KIND_INT || n->kind == IEC_KIND_ENUM) && n->bit_len == 128 && nleft >= 16) {
    if (write) iec_node_set_int128(n, p);
    if (used) *used = 16;
    return;
  }
  if ((n->kind == IEC_KIND_INT || n->kind == IEC_KIND_ENUM) && n->bit_len == 64 && nleft >= 8) {
    if (write) iec_node_set_int64(n, (int64_t)get64(p));
    if (used) *used = 8;
    return;
  }
  if ((n->kind == IEC_KIND_INT || n->kind == IEC_KIND_ENUM) && nleft >= 4) {
    if (write) iec_node_set_int(n, (int32_t)get32(p));
    if (used) *used = 4;
    return;
  }
  if (n->kind == IEC_KIND_UINT && n->bit_len == 128 && nleft >= 16) {
    if (write) iec_node_set_uint128(n, p);
    if (used) *used = 16;
    return;
  }
  if (n->kind == IEC_KIND_UINT && n->bit_len == 64 && nleft >= 8) {
    if (write) iec_node_set_uint64(n, get64(p));
    if (used) *used = 8;
    return;
  }
  if (n->kind == IEC_KIND_UINT && nleft >= 4) {
    if (write) iec_node_set_uint(n, get32(p));
    if (used) *used = 4;
    return;
  }
  if (n->kind == IEC_KIND_BITSTR) {
    int bl = n->bit_len > 0 ? n->bit_len : 0;
    int nbytes = (bl + 7) / 8;
    if (nbytes < 1) nbytes = 1;
    if ((size_t)nbytes <= nleft) {
      if (write && bl > 32) iec_node_set_bitstr_bytes(n, p, bl);
      else if (write && bl > 0) iec_node_set_bitstr(n, unpack_bits(p, bl), bl);
      if (used) *used = (size_t)nbytes;
    }
    return;
  }
  if (n->kind == IEC_KIND_UTC && nleft >= 8) {
    if (write) iec_node_set_utc(n, p);
    if (used) *used = 8;
    return;
  }
  if (n->kind == IEC_KIND_BTIME && nleft >= 6) {
    if (write) iec_node_set_btime(n, p);
    if (used) *used = 6;
    return;
  }
  if (n->kind == IEC_KIND_OCTET && nleft >= 2) {
    size_t on = ((size_t)p[0] << 8) | p[1];
    if (2 + on <= nleft) {
      if (write) iec_node_set_octet(n, p + 2, on);
      if (used) *used = 2 + on;
    }
    return;
  }
  if ((n->kind == IEC_KIND_VIS || n->kind == IEC_KIND_UTF8) && nleft >= 2) {
    size_t tn = ((size_t)p[0] << 8) | p[1];
    if (2 + tn <= nleft) {
      if (n->kind == IEC_KIND_UTF8) {
        if (!iec_utf8_ok(p + 2, tn)) return; /* 非法 UTF-8 整段采样失败 */
      } else if (!iec_vis_charset_ok(p + 2, tn))
        return; /* VisibleString 只能 ISO 646 可打印 */
      if (write) {
        char *tmp = (char *)malloc(tn + 1);
        if (!tmp) return;
        if (tn) memcpy(tmp, p + 2, tn);
        tmp[tn] = 0;
        if (n->kind == IEC_KIND_UTF8) iec_node_set_utf8(n, tmp);
        else iec_node_set_vis(n, tmp);
        free(tmp);
      }
      if (used) *used = 2 + tn;
    }
  }
}

/* dst 是否就是该成员或落在该成员下面。
   dst 本地叶子；mem 数据集成员。 */
static int sv_node_hits(const IecNode *dst, const IecNode *mem) {
  const IecNode *p;
  if (!dst || !mem) return 0;
  for (p = dst; p; p = p->parent) {
    if (p == mem) return 1;
  }
  return 0;
}

/* ExtRef 的 doName/daName 是否对上这个数据集成员。
   e 虚端子；mem 成员。 */
static int sv_ext_src(const IecExtRef *e, IecNode *mem) {
  char ref[IEC_OBJREF_MAX];
  const IecNode *p;
  const char *tail;
  if (!e || !mem) return 0;
  if (sv_node_hits(e->dst, mem)) return 1;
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

/* 在成员 seqData 里定位 dst 叶子并写入。used 写出整段成员长度。 */
static void unpack_dst(const IecSvCb *s, IecNode *n, IecNode *dst, const uint8_t *p, size_t nleft, size_t *used,
                       const char *fc) {
  IecNode *c;
  size_t o = 0, u;
  int le92 = s && s->le92;
  if (used) *used = 0;
  if (!n || !p) return;
  if (!dst || n == dst || !sv_node_hits(dst, n)) {
    unpack_node(s, n == dst && dst ? dst : n, p, nleft, used, (dst && n == dst) ? 1 : 0, fc);
    return;
  }
  for (c = n->child; c && o < nleft; c = c->next) {
    u = 0;
    if (fc && fc[0] && c->fc[0] && strcmp(c->fc, fc) != 0) continue;
    unpack_dst(s, c, dst, p + o, nleft - o, &u, fc);
    o += u;
    if (!u && c->kind != IEC_KIND_STRUCT && c->kind != IEC_KIND_ARRAY && !(le92 && c->kind == IEC_KIND_BITSTR)) break;
  }
  if (used) *used = o;
}

/* 把 seqData 按数据集成员顺序写回。长度必须刚好用完，多出来或少一截都失败。
   s 控制块；p/n 采样块。成功 0，失败 -1。 */
static int unpack_sample(IecSvCb *s, const uint8_t *p, size_t n) {
  size_t o = 0;
  int i;
  if (!s || !s->ds) return -1;
  if (s->ds->nmem > 0 && (!p || n == 0)) return -1;
  if (s->ds->nmem == 0) return n == 0 ? 0 : -1;
  for (i = 0; i < s->ds->nmem; i++) {
    IecNode *node = s->ds->mem[i];
    size_t used = 0;
    if (!node) return -1; /* 空成员对不上长度，整段采样失败 */
    if (o > n) return -1;
    unpack_node(s, node, p + o, n - o, &used, 1, iec_ds_fc_at(s->ds, i));
    if (!used && node->kind != IEC_KIND_STRUCT && node->kind != IEC_KIND_ARRAY &&
        !(s->le92 && node->kind == IEC_KIND_BITSTR))
      return -1;
    o += used;
  }
  if (o != n) return -1; /* 成员吃完后还剩字节，或没用完，都不能当成功 */
  return 0;
}

/* ExtRef 是否按采样值订阅这一帧。无 serviceType 时必须 srcCBName 对上 SvCB，以免 GOOSE 虚端子被写坏。 */
static int ext_sv_match(const IecExtRef *e, const char *svid, uint16_t appid, uint32_t conf_rev, const IecSvCb *sv,
                        const char *peer_cb) {
  if (!e) return 0;
  if (e->svc[0]) {
    if (strcmp(e->svc, "SMV") != 0) return 0;
  } else {
    if (!e->cb[0] || ((!sv || !sv->name || strcmp(sv->name, e->cb) != 0) && (!peer_cb || strcmp(peer_cb, e->cb) != 0)))
      return 0;
  }
  if (e->cb[0]) {
    if (!svid || (!strstr(svid, e->cb) && strcmp(svid, e->cb) != 0)) {
      if ((!sv || !sv->name || strcmp(sv->name, e->cb) != 0) && (!peer_cb || strcmp(peer_cb, e->cb) != 0)) return 0;
    }
  }
  if (e->appid && e->appid != appid) return 0;
  if (e->conf_rev && e->conf_rev != conf_rev) return 0;
  return 1;
}

/* 按对端数据集走完 seqData，并把命中的 ExtRef 叶子写进去。 */
static int unpack_sub_ext(IecSubCb *sub, IecExtRef *e, const uint8_t *p, size_t n) {
  IecSvCb fake;
  size_t o = 0;
  int mi, hit = 0;
  if (!sub || !e || !e->dst || !p) return -1;
  memset(&fake, 0, sizeof(fake));
  fake.le92 = sub->le92;
  for (mi = 0; mi < sub->nmem; mi++) {
    size_t used = iec_sub_pack_len(&sub->mem[mi], sub->le92);
    if (o > n) return -1;
    if (!used) {
      unpack_node(&fake, e->dst, p + o, n - o, &used, 0, e->dst->fc[0] ? e->dst->fc : NULL);
    }
    if (!used) return -1;
    if (!hit && iec_sub_mem_hits(e, &sub->mem[mi])) {
      size_t w = 0;
      unpack_node(&fake, e->dst, p + o, n - o, &w, 1, e->dst->fc[0] ? e->dst->fc : NULL);
      if (!w) return -1;
      hit = 1;
    }
    o += used;
  }
  if (o != n) return -1;
  return hit ? 0 : 1; /* 1 表示这帧对得上数据集，但本条 ExtRef 没有命中成员 */
}

/* 取出采样值帧里的采样数据块。 */
int iec_sv_alldata(const uint8_t *frame, size_t len, uint8_t *dst, size_t cap, size_t *out_len) {
  const uint8_t *sample = NULL;
  size_t sl = 0;
  if (out_len) *out_len = 0;
  if (iec_sv_decode(frame, len, NULL, 0, NULL, &sample, &sl) != IEC_OK) return IEC_ERR_PARSE;
  if (dst && sl > cap) return IEC_ERR_ARG;
  if (dst && sl) memcpy(dst, sample, sl);
  if (out_len) *out_len = sl;
  return IEC_OK;
}

/* 把收到的采样值帧写入订阅模型。 */
int iec_sv_apply(IecModel *model, const uint8_t *frame, size_t len) {
  iec_model_lock(model);

  IecSvAsdu *asdu = NULL;
  int nasdu = 0, ai, i, ei, mi;
  uint16_t appid = 0;
  int sim_hdr = 0;
  IecSvCb *sv = NULL;
  IecSubCb *sub = NULL;
  if (!model || !frame) {
   iec_model_unlock(model);
   return IEC_ERR_ARG;
 }

  if (model->cli_svc_seen && !(model->cli_svc & IEC_CLI_SV))
    {
      iec_model_unlock(model);
      return IEC_ERR_STATE;
    }
 /* ClientServices 没开 sv，不能订阅 */
  if (iec_eth_92hdr(frame, len, IEC_ETH_SV, &appid, &sim_hdr) != 0) {
   iec_model_unlock(model);
   return IEC_ERR_PARSE;
 }

  if (sim_hdr && !iec_model_sim_active(model)) {
   iec_model_unlock(model);
   return IEC_OK;
 }

  if (iec_l2_need_ok(model, 1) != IEC_OK) {
    iec_model_unlock(model);
    return IEC_ERR_STATE; /* SCL 要求签名/加密，但还没设密钥 */
  }
  if (iec_sec_l2_on(model, 1) && iec_sec_l2_check(frame, len, IEC_ETH_SV) == 0) {
    iec_model_unlock(model);
    return IEC_ERR_PARSE; /* 本端已开 62351-6 时，无签名帧不收 */
  }

  asdu = (IecSvAsdu *)calloc(255, sizeof(IecSvAsdu));
  if (!asdu) {
   iec_model_unlock(model);
   return IEC_ERR_NOMEM;
 }

  if (iec_sv_decode_n(frame, len, asdu, 255, &nasdu) != IEC_OK || nasdu < 1) {
    free(asdu);
    { iec_model_unlock(model); return IEC_ERR_PARSE; }
  }
  for (ai = 0; ai < nasdu; ai++) {
    IecSvAsdu *a = &asdu[ai];
    sv = NULL;
    sub = NULL;
    for (i = 0; i < model->nsv; i++) {
      IecSvCb *s = &model->svs[i];
      if (a->svid[0] && s->sv_id[0] && strcmp(s->sv_id, a->svid) != 0) continue;
      if (s->appid && appid && s->appid != appid) continue;
      if (s->conf_rev && a->conf_rev && s->conf_rev != a->conf_rev) continue;
      sv = s;
      if (s->rx_seen) {
        uint16_t expect = (uint16_t)(s->rx_smp + 1u);
        if (a->smp_cnt != expect) s->rx_lost = 1; /* smpCnt 跳号或回绕前丢点 */
      }
      s->rx_smp = a->smp_cnt;
      s->rx_ms = model->now_ms;
      s->rx_live = 1;
      s->rx_sim = sim_hdr ? 1 : 0;
      s->rx_conf_rev = a->conf_rev;
      s->rx_seen = 1;
      if (unpack_sample(s, a->sample, a->sample_len) != 0) {
        free(asdu);
        { iec_model_unlock(model); return IEC_ERR_PARSE; }
      }
      break;
    }
    if (!sv) {
      sub = iec_sub_find(model, 1, a->svid, appid, a->conf_rev);
      if (sub) {
        if (sub->rx_seen) {
          uint16_t expect = (uint16_t)(sub->rx_smp + 1u);
          if (a->smp_cnt != expect) sub->rx_lost = 1;
        }
        sub->rx_smp = a->smp_cnt;
        sub->rx_ms = model->now_ms;
        sub->rx_live = 1;
        sub->rx_sim = sim_hdr ? 1 : 0;
        sub->rx_conf_rev = a->conf_rev;
        sub->rx_seen = 1;
      }
    }
    for (ei = 0; ei < model->nref; ei++) {
      IecExtRef *e = &model->ext[ei];
      if (!ext_sv_match(e, a->svid, appid, a->conf_rev, sv, sub ? sub->cb : NULL) || !e->dst || !a->sample) continue;
      if (sv && sv->ds) {
        size_t o = 0;
        for (mi = 0; mi < sv->ds->nmem; mi++) {
          IecNode *mem = sv->ds->mem[mi];
          size_t used = 0;
          if (!mem || o > a->sample_len) {
            free(asdu);
            { iec_model_unlock(model); return IEC_ERR_PARSE; }
          }
          unpack_node(sv, mem, a->sample + o, a->sample_len - o, &used, 0, iec_ds_fc_at(sv->ds, mi));
          if (sv_ext_src(e, mem)) {
            size_t w = 0;
            unpack_dst(sv, mem, e->dst, a->sample + o, a->sample_len - o, &w, iec_ds_fc_at(sv->ds, mi));
            e->last_ms = model->now_ms;
            e->live = 1;
            break;
          }
          if (!used && mem->kind != IEC_KIND_STRUCT && mem->kind != IEC_KIND_ARRAY &&
              !(sv->le92 && mem->kind == IEC_KIND_BITSTR)) {
            free(asdu);
            { iec_model_unlock(model); return IEC_ERR_PARSE; }
          }
          o += used;
        }
        if (mi >= sv->ds->nmem && o != a->sample_len) {
          free(asdu);
          { iec_model_unlock(model); return IEC_ERR_PARSE; } /* 没对上虚端子时采样块也必须和数据集对齐 */
        }
      } else if (sub && sub->nmem) {
        int ur = unpack_sub_ext(sub, e, a->sample, a->sample_len);
        if (ur < 0) {
          free(asdu);
          { iec_model_unlock(model); return IEC_ERR_PARSE; }
        }
        if (ur == 0) {
          e->last_ms = model->now_ms;
          e->live = 1;
        }
      } else {
        size_t used = 0;
        unpack_node(sv, e->dst, a->sample, a->sample_len, &used, 1, e->dst && e->dst->fc[0] ? e->dst->fc : NULL);
        if (used) {
          e->last_ms = model->now_ms;
          e->live = 1;
        }
      }
    }
  }
  free(asdu);
  iec_watch_refresh(model);
  {
    iec_model_unlock(model);
    return IEC_OK;
  }

}

