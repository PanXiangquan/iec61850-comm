/* client.c：报告/GOOSE/SV/定值组控制块。 */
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
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  size_t on = 0;
  if (!client || !item || !info) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  memset(info, 0, sizeof(*info));
  info->buffered = iec_item_has_fc(item, IEC_FC_BR);
  if (fill_cb(client, domain, item, info, kRcbF, (int)(sizeof(kRcbF) / sizeof(kRcbF[0]))) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  cb_attr(a, sizeof(a), item, "SqNum");
  if (iec_client_read_uint(client, domain, a, &info->sq_num) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  if (iec_edition_allows(client->edition, IEC_EDITION_2)) {
    cb_attr(a, sizeof(a), item, "ResvTms");
    if (iec_client_read_int(client, domain, a, &info->resv_tms) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    cb_attr(a, sizeof(a), item, "Owner");
    on = 0;
    if (iec_client_read_octets(client, domain, a, info->owner, sizeof(info->owner), &on) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    info->owner_n = (uint8_t)(on > sizeof(info->owner) ? sizeof(info->owner) : on);
  }
  cb_attr(a, sizeof(a), item, "EntryID");
  on = 0;
  if (info->buffered &&
      iec_client_read_octets(client, domain, a, info->entry_id, sizeof(info->entry_id), &on) != IEC_OK)
  { cli_unlock((IecClient *)client); return IEC_ERR; }
  cb_attr(a, sizeof(a), item, "GI");
  if (iec_client_read_bool(client, domain, a, &info->gi) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  cb_attr(a, sizeof(a), item, "PurgeBuf");
  if (info->buffered && iec_client_read_bool(client, domain, a, &info->purge_buf) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  cb_attr(a, sizeof(a), item, "Resv");
  if (!info->buffered && iec_client_read_bool(client, domain, a, &info->resv) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  cb_attr(a, sizeof(a), item, "TimeOfEntry");
  if (info->buffered && iec_client_read_utc(client, domain, a, info->entry_time) != IEC_OK)
  { cli_unlock((IecClient *)client); return IEC_ERR; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* GetGoCBValues。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；info 控制块取值。 */
int iec_client_get_gocb(IecClient *client, const char *domain, const char *item, IecGoCbInfo *info) {
  cli_lock((IecClient *)client);

  if (!client || !item || !info) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  memset(info, 0, sizeof(*info));
  if (fill_cb(client, domain, item, info, kGoCbF, (int)(sizeof(kGoCbF) / sizeof(kGoCbF[0]))) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  {
    char a[IEC_MMS_ITEM_MAX + 24];
    if (iec_edition_allows(client->edition, IEC_EDITION_2)) {
      cb_attr(a, sizeof(a), item, "NdsCom");
      if (iec_client_read_bool(client, domain, a, &info->nds_com) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    }
    if (iec_edition_allows(client->edition, IEC_EDITION_2)) {
      cb_attr(a, sizeof(a), item, "GoCBRef");
      if (iec_client_read_vis(client, domain, a, info->go_cb_ref, sizeof(info->go_cb_ref)) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    }
    if (iec_edition_allows(client->edition, IEC_EDITION_2_1)) {
      cb_attr(a, sizeof(a), item, "FixedOffs");
      if (iec_client_read_bool(client, domain, a, &info->fixed_offs) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    }
  }
  { cli_unlock((IecClient *)client); return read_phyaddr(client, domain, item, info->mac, &info->prio, &info->vlan, &info->appid); }
}

/* GetMSVCBValues / GetUSVCBValues。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；info 控制块取值。 */
int iec_client_get_svcb(IecClient *client, const char *domain, const char *item, IecSvCbInfo *info) {
  cli_lock((IecClient *)client);

  IecCbFld idf;
  if (!client || !item || !info) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  memset(info, 0, sizeof(*info));
  idf.attr = iec_item_has_fc(item, IEC_FC_US) ? "UsvID" : "MsvID";
  idf.off = offsetof(IecSvCbInfo, sv_id);
  idf.kind = CB_VIS;
  idf.cap = IEC_VISID_MAX;
  if (fill_cb(client, domain, item, info, &idf, 1) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  if (fill_cb(client, domain, item, info, kSvCbBase, (int)(sizeof(kSvCbBase) / sizeof(kSvCbBase[0]))) != IEC_OK)
  { cli_unlock((IecClient *)client); return IEC_ERR; }
  {
    char a[IEC_MMS_ITEM_MAX + 24];
    cb_attr(a, sizeof(a), item, "noASDU");
    if (iec_client_read_uint(client, domain, a, &info->noasdu) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    cb_attr(a, sizeof(a), item, "OptFlds");
    if (iec_client_read_bitstr(client, domain, a, &info->optflds) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    /* Ed1 无 SmpMod：读失败不让整个 GetMSVCBValues 失败。 */
    cb_attr(a, sizeof(a), item, "SmpMod");
    if (iec_edition_allows(client->edition, IEC_EDITION_2)) {
      if (iec_client_read_uint(client, domain, a, &info->smp_mod) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    } else
      (void)iec_client_read_uint(client, domain, a, &info->smp_mod);
    if (iec_item_has_fc(item, IEC_FC_US)) {
      cb_attr(a, sizeof(a), item, "Resv");
      if (iec_client_read_bool(client, domain, a, &info->resv) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    }
    if (iec_edition_allows(client->edition, IEC_EDITION_2_1)) {
      cb_attr(a, sizeof(a), item, "FixedOffs");
      if (iec_client_read_bool(client, domain, a, &info->fixed_offs) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    }
    if (iec_edition_allows(client->edition, IEC_EDITION_2)) {
      cb_attr(a, sizeof(a), item, "SvCBRef");
      if (iec_client_read_vis(client, domain, a, info->sv_cb_ref, sizeof(info->sv_cb_ref)) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    }
  }
  { cli_unlock((IecClient *)client); return read_phyaddr(client, domain, item, info->mac, &info->prio, &info->vlan, &info->appid); }
}

/* GetSGCBValues。item 如 LLN0$SP$SGCB。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；info 控制块取值。 */
int iec_client_get_sgcb(IecClient *client, const char *domain, const char *item, IecSgCbInfo *info) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !info) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  memset(info, 0, sizeof(*info));
  if (fill_cb(client, domain, item, info, kSgCbF, (int)(sizeof(kSgCbF) / sizeof(kSgCbF[0]))) != IEC_OK)
  { cli_unlock((IecClient *)client); return IEC_ERR; }
  cb_attr(a, sizeof(a), item, "LActTm");
  if (iec_client_read_utc(client, domain, a, info->lact_tm) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  cb_attr(a, sizeof(a), item, "CnfEdit");
  if (iec_client_read_bool(client, domain, a, &info->cnf_edit) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  if (iec_edition_allows(client->edition, IEC_EDITION_2_1)) {
    cb_attr(a, sizeof(a), item, "ResvTms");
    if (iec_client_read_int(client, domain, a, &info->resv_tms) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* SelectActiveSG。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；sg 定值组号，从 1 起。 */
int iec_client_sg_select_active(IecClient *client, const char *domain, const char *item, uint32_t sg) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || sg < 1) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  cb_attr(a, sizeof(a), item, "ActSG");
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, sg); }
}

/* SelectEditSG。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；sg 定值组号，从 1 起。 */
int iec_client_sg_select_edit(IecClient *client, const char *domain, const char *item, uint32_t sg) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || sg < 1) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  cb_attr(a, sizeof(a), item, "EditSG");
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, sg); }
}

/* ConfirmEditSGValues。
   client 客户端句柄；domain MMS 域名；item MMS 对象名。 */
int iec_client_sg_confirm(IecClient *client, const char *domain, const char *item) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  cb_attr(a, sizeof(a), item, "CnfEdit");
  { cli_unlock((IecClient *)client); return iec_client_write_bool(client, domain, a, 1); }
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
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (cb_ena_item(item, a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_bool(client, domain, a, enabled ? 1 : 0); }
}

/* 读 *Ena。enabled 写出 0/1。
   client 客户端；domain MMS 域名；item 控制块或 *$Ena；enabled 出参。 */
int iec_client_cb_enabled(IecClient *client, const char *domain, const char *item, int *enabled) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !enabled) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (cb_ena_item(item, a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_read_bool(client, domain, a, enabled); }
}

/* GetLCBValues。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；info 控制块取值。 */
int iec_client_get_lcb(IecClient *client, const char *domain, const char *item, IecLcbInfo *info) {
  cli_lock((IecClient *)client);

  if (!client || !item || !info) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  memset(info, 0, sizeof(*info));
  if (fill_cb(client, domain, item, info, kLcbF, (int)(sizeof(kLcbF) / sizeof(kLcbF[0]))) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  {
    char a[IEC_MMS_ITEM_MAX + 24];
    size_t n = 0;
    cb_attr(a, sizeof(a), item, "OldEntr");
    if (iec_client_read_octets(client, domain, a, info->old_entr, sizeof(info->old_entr), &n) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    n = 0;
    cb_attr(a, sizeof(a), item, "NewEntr");
    if (iec_client_read_octets(client, domain, a, info->new_entr, sizeof(info->new_entr), &n) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    cb_attr(a, sizeof(a), item, "OldEntrTm");
    if (iec_client_read_utc(client, domain, a, info->old_tm) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    cb_attr(a, sizeof(a), item, "NewEntrTm");
    if (iec_client_read_utc(client, domain, a, info->new_tm) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    cb_attr(a, sizeof(a), item, "OptFlds");
    if (iec_client_read_bitstr(client, domain, a, &info->optflds) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
  }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 写 GI=1。
   client 客户端句柄；domain MMS 域名；item MMS 对象名。 */
int iec_client_report_gi(IecClient *client, const char *domain, const char *item) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  cb_attr(a, sizeof(a), item, "GI");
  { cli_unlock((IecClient *)client); return iec_client_write_bool(client, domain, a, 1); }
}

/* 清空缓冲报告里已缓存的条目；非缓冲报告没有这项。RptEna 为真时失败。 */
int iec_client_report_purge(IecClient *client, const char *domain, const char *item) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  cb_attr(a, sizeof(a), item, "PurgeBuf");
  { cli_unlock((IecClient *)client); return iec_client_write_bool(client, domain, a, 1); }
}

/* SetBRCBValues.EntryID：丢掉不大于 id 的缓冲。URCB 无 EntryID。
   client 客户端；domain MMS 域名；item LN$BR$实例或已带 $EntryID；id 8 字节 EntryID。 */
int iec_client_report_sync(IecClient *client, const char *domain, const char *item, const uint8_t id[8]) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !id) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (iec_item_has_fc(item, IEC_FC_RP)) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (strstr(item, "$EntryID")) {
    if (iec_copy_str_fit(a, sizeof(a), item) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  } else if (cb_attr(a, sizeof(a), item, "EntryID") != 0)
  { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_octets(client, domain, a, id, 8); }
}

/* SetBRCBValues / SetURCBValues.OptFlds。bits 为 10 位。RptEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$BR$或 LN$RP$实例或已带 $OptFlds。 */
int iec_client_report_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (bits & ~0x3FEu) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* OptFlds bit0 保留，第 10 位以后未定义 */
  if (!iec_item_has_fc(item, IEC_FC_BR) && !iec_item_has_fc(item, IEC_FC_RP)) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (strstr(item, "$OptFlds")) {
    if (iec_copy_str_fit(a, sizeof(a), item) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  } else if (cb_attr(a, sizeof(a), item, "OptFlds") != 0)
  { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_bitstr(client, domain, a, bits, 10); }
}

/* SetBRCBValues / SetURCBValues.TrgOps。bits 为 6 位。RptEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$BR$或 LN$RP$实例或已带 $TrgOps。 */
int iec_client_report_trgops(IecClient *client, const char *domain, const char *item, uint32_t bits) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (bits & ~0x3Eu) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* TrgOps 必须 6 位，bit0 保留 */
  if (!iec_item_has_fc(item, IEC_FC_BR) && !iec_item_has_fc(item, IEC_FC_RP)) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (strstr(item, "$TrgOps")) {
    if (iec_copy_str_fit(a, sizeof(a), item) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  } else if (cb_attr(a, sizeof(a), item, "TrgOps") != 0)
  { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_bitstr(client, domain, a, bits, 6); }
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
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (rcb_attr_item(item, "BufTm", "$BufTm", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, ms); }
}

/* SetBRCBValues / SetURCBValues.IntgPd。ms 毫秒，0 表示无完整性周期。RptEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$BR$或 LN$RP$实例或已带 $IntgPd。 */
int iec_client_report_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (rcb_attr_item(item, "IntgPd", "$IntgPd", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, ms); }
}

/* SetBRCBValues / SetURCBValues.RptID。RptEna=1 时服务端拒绝。rptid 只能 ISO 646 可打印。
   client 客户端；domain MMS 域名；item LN$BR$或 LN$RP$实例或已带 $RptID；rptid 可见字符串。 */
int iec_client_report_rptid(IecClient *client, const char *domain, const char *item, const char *rptid) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !rptid || !rptid[0] || strlen(rptid) > 129) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* tMessageID */
  if (rcb_attr_item(item, "RptID", "$RptID", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_vis(client, domain, a, rptid); }
}

/* SetBRCBValues / SetURCBValues.DatSet。找不到数据集则失败。RptEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$BR$或 LN$RP$实例或已带 $DatSet；datset 数据集名。 */
int iec_client_report_datset(IecClient *client, const char *domain, const char *item, const char *datset) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !datset) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (rcb_attr_item(item, "DatSet", "$DatSet", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_vis(client, domain, a, datset); }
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
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (gocb_attr_item(item, "MinTime", "$MinTime", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, ms); }
}

/* SetGoCBValues.MaxTime。ms 毫秒。GoEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$GO$实例或已带 $MaxTime。 */
int iec_client_gocb_maxtime(IecClient *client, const char *domain, const char *item, uint32_t ms) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (gocb_attr_item(item, "MaxTime", "$MaxTime", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, ms); }
}

/* SetGoCBValues.GoID。GoEna=1 时服务端拒绝。组态改了 ConfRev++。
   client 客户端；domain MMS 域名；item LN$GO$实例或已带 $GoID；goid 可见字符串。 */
int iec_client_gocb_goid(IecClient *client, const char *domain, const char *item, const char *goid) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !goid || !goid[0] || strlen(goid) > 129) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* tMessageID */
  if (gocb_attr_item(item, "GoID", "$GoID", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_vis(client, domain, a, goid); }
}

/* SetGoCBValues.DatSet。找不到数据集则失败。GoEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$GO$实例或已带 $DatSet；datset 数据集名。 */
int iec_client_gocb_datset(IecClient *client, const char *domain, const char *item, const char *datset) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !datset) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (gocb_attr_item(item, "DatSet", "$DatSet", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_vis(client, domain, a, datset); }
}

/* 设置 GOOSE 报文整数是否定长编码。第 2.1 版起才有。正在发布时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$GO$实例或已带 $FixedOffs；enable 非 0 定长。 */
int iec_client_gocb_fixed(IecClient *client, const char *domain, const char *item, int enable) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (gocb_attr_item(item, "FixedOffs", "$FixedOffs", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_bool(client, domain, a, enable ? 1 : 0); }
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
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (rate > 65535u) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* SmpRate 是 16 位 */
  if (svcb_attr_item(item, "SmpRate", "$SmpRate", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, rate); }
}

/* SetMSVCBValues.MsvID / SetUSVCBValues.UsvID。SvEna=1 时服务端拒绝。组态改了 ConfRev++。
   client 客户端；domain MMS 域名；item 控制块或已带 $MsvID/$UsvID；svid 可见字符串。 */
int iec_client_svcb_svid(IecClient *client, const char *domain, const char *item, const char *svid) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !svid || !svid[0] || strlen(svid) > 129) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* tMessageID */
  if (svcb_id_item(item, a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_vis(client, domain, a, svid); }
}

/* SetMSVCBValues / SetUSVCBValues.SmpMod。Ed1 无此属性。SvEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $SmpMod。 */
int iec_client_svcb_smpmod(IecClient *client, const char *domain, const char *item, uint32_t mod) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (mod > 2u) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* SmpMod 只能 0/1/2 */
  if (svcb_attr_item(item, "SmpMod", "$SmpMod", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, mod); }
}

/* SetMSVCBValues / SetUSVCBValues.SmpSynch。0 未同步，1 本地，2 全局。SvEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $SmpSynch。 */
int iec_client_svcb_smpsynch(IecClient *client, const char *domain, const char *item, uint32_t synch) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (synch > 2u) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* SmpSynch 只能 0/1/2 */
  if (svcb_attr_item(item, "SmpSynch", "$SmpSynch", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, synch); }
}

/* SetMSVCBValues / SetUSVCBValues.noASDU。取值 1..255。SvEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $noASDU。 */
int iec_client_svcb_noasdu(IecClient *client, const char *domain, const char *item, uint32_t n) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || n < 1 || n > 255) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (svcb_attr_item(item, "noASDU", "$noASDU", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, n); }
}

/* SetMSVCBValues / SetUSVCBValues.OptFlds。bits 为 8 位。SvEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $OptFlds。 */
int iec_client_svcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (svcb_attr_item(item, "OptFlds", "$OptFlds", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_bitstr(client, domain, a, bits, 8); }
}

/* 设置采样值报文整数是否定长编码。第 2.1 版起才有。正在发布时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $FixedOffs；enable 非 0 定长。 */
int iec_client_svcb_fixed(IecClient *client, const char *domain, const char *item, int enable) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (svcb_attr_item(item, "FixedOffs", "$FixedOffs", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_bool(client, domain, a, enable ? 1 : 0); }
}

/* SetMSVCBValues / SetUSVCBValues.DatSet。找不到数据集则失败。SvEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$MS$或 LN$US$实例或已带 $DatSet；datset 数据集名。 */
int iec_client_svcb_datset(IecClient *client, const char *domain, const char *item, const char *datset) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !datset) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (svcb_attr_item(item, "DatSet", "$DatSet", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_vis(client, domain, a, datset); }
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
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (bits & ~0x3Eu) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* LCB TrgOps 必须 6 位，bit0 保留 */
  if (lcb_attr_item(item, "TrgOps", "$TrgOps", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_bitstr(client, domain, a, bits, 6); }
}

/* SetLCBValues.IntgPd。ms 毫秒，0 表示无完整性周期。LogEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$LG$实例或已带 $IntgPd。 */
int iec_client_lcb_intgpd(IecClient *client, const char *domain, const char *item, uint32_t ms) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (lcb_attr_item(item, "IntgPd", "$IntgPd", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, ms); }
}

/* SetLCBValues.BufTm。ms 毫秒。LogEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$LG$实例或已带 $BufTm。 */
int iec_client_lcb_buftm(IecClient *client, const char *domain, const char *item, uint32_t ms) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (lcb_attr_item(item, "BufTm", "$BufTm", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_uint(client, domain, a, ms); }
}

/* SetLCBValues.DatSet。找不到数据集则失败。LogEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$LG$实例或已带 $DatSet；datset 数据集名。 */
int iec_client_lcb_datset(IecClient *client, const char *domain, const char *item, const char *datset) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !datset) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (lcb_attr_item(item, "DatSet", "$DatSet", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_vis(client, domain, a, datset); }
}

/* SetLCBValues.LogRef。空串失败。LogEna=1 时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$LG$实例或已带 $LogRef；logref 日志名或对象引用。 */
int iec_client_lcb_logref(IecClient *client, const char *domain, const char *item, const char *logref) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item || !logref || !logref[0]) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (lcb_attr_item(item, "LogRef", "$LogRef", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_vis(client, domain, a, logref); }
}

/* 设置日志条目可选字段（8 位）。正在记日志时服务端拒绝。
   client 客户端；domain MMS 域名；item LN$LG$实例或已带 $OptFlds；bits 位串。 */
int iec_client_lcb_optflds(IecClient *client, const char *domain, const char *item, uint32_t bits) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (lcb_attr_item(item, "OptFlds", "$OptFlds", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_bitstr(client, domain, a, bits, 8); }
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
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  int is_bool = 0;
  if (!client || !item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (cb_resv_item(item, a, sizeof(a), &is_bool) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (is_bool) { cli_unlock((IecClient *)client); return iec_client_write_bool(client, domain, a, resv_tms ? 1 : 0); }
  if (resv_tms < 0 || resv_tms > (int32_t)(0xFFFFFFFFu / 1000u)) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* ResvTms 秒数不能溢出毫秒 */
  { cli_unlock((IecClient *)client); return iec_client_write_int(client, domain, a, resv_tms); }
}

/* 读 Resv / ResvTms。URCB/USVCB 写出 0/1，BRCB/SGCB 写出剩余秒。
   client 客户端；domain MMS 域名；item 控制块；resv_tms 出参。 */
int iec_client_cb_reserved(IecClient *client, const char *domain, const char *item, int32_t *resv_tms) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  int is_bool = 0;
  int bv = 0;
  if (!client || !item || !resv_tms) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (cb_resv_item(item, a, sizeof(a), &is_bool) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (is_bool) {
    if (iec_client_read_bool(client, domain, a, &bv) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR; }
    *resv_tms = bv ? 1 : 0;
  { cli_unlock((IecClient *)client); return IEC_OK; }
  }
  { cli_unlock((IecClient *)client); return iec_client_read_int(client, domain, a, resv_tms); }
}

/* 日志响应里最后一个 EntryID。本库 8 字节；也收下对端仍发的 4 字节。
   p 当前缓冲；n 长度或个数；id 写出；idn 写出长度。 */
static int last_journal_id(const uint8_t *p, size_t n, uint8_t id[8], size_t *idn);
/* 从 JournalEntry SEQUENCE 取第一条 0x80，当作 EntryID。 */
static int journal_entry_id(const uint8_t *v, size_t l, uint8_t id[8], size_t *idn);

/* JournalEntry 内容：必须有 occurrenceTime，以及 data 或 annotation。
   p/n 是 [2] 内容。 */
