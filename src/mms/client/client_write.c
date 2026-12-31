/* client.c：写接口与可见字符串遍历。 */
/* 写浮点。value 是要写入的值。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_write_float(IecClient *client, const char *domain, const char *item, float value) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_float_request(&req, client->invoke++, domain, item, value);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 写 FLOAT64 叶子。按 64 位 MMS 浮点编码。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值。 */
int iec_client_write_double(IecClient *client, const char *domain, const char *item, double value) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_float64_request(&req, client->invoke++, domain, item, value);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 写八位组。data/len 是内容，EntryID 是 8 字节。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；data 字节内容；len 字节长度。 */
int iec_client_write_octets(IecClient *client, const char *domain, const char *item, const uint8_t *data, size_t len) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !data) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_octets_request(&req, client->invoke++, domain, item, data, len);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 读八位组。dst/cap 装内容；out_len 写长度，可空。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_read_octets(IecClient *client, const char *domain, const char *item, uint8_t *dst, size_t cap,
                           size_t *out_len) {
  cli_lock((IecClient *)client);

  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (iec_mms_read_octets(resp, n, dst, cap, out_len) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 读 8 字节 UTC。utc 写出时间戳。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；utc 8 字节 UTC。 */
int iec_client_read_utc(IecClient *client, const char *domain, const char *item, uint8_t utc[8]) {
  cli_lock((IecClient *)client);

  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!utc) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (iec_mms_read_utc(resp, n, utc) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 写 8 字节 UTC。utc 是要写入的时间戳。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；utc 8 字节 UTC。 */
int iec_client_write_utc(IecClient *client, const char *domain, const char *item, const uint8_t utc[8]) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !utc) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_utc_request(&req, client->invoke++, domain, item, utc);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 写无符号整数。value 是要写入的值。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_write_uint(IecClient *client, const char *domain, const char *item, uint32_t value) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_uint_request(&req, client->invoke++, domain, item, value);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 读 INT64U。较短 Unsigned 会提升成 uint64。 */
int iec_client_read_uint64(IecClient *client, const char *domain, const char *item, uint64_t *value) {
  cli_lock((IecClient *)client);

  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (iec_mms_read_uint64(resp, n, value) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 写 INT64U。超出 uint32 的值写到 INT32U 叶子会被装置拒绝。 */
int iec_client_write_uint64(IecClient *client, const char *domain, const char *item, uint64_t value) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_uint64_request(&req, client->invoke++, domain, item, value);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 读 INT128U。较短 Unsigned 会零扩展成 16 字节大端。 */
int iec_client_read_uint128(IecClient *client, const char *domain, const char *item, uint8_t be[16]) {
  cli_lock((IecClient *)client);

  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!be) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (iec_mms_read_uint128(resp, n, be) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 写 INT128U。超过目标叶子宽度的编码会被装置拒绝。 */
int iec_client_write_uint128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !be) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_uint128_request(&req, client->invoke++, domain, item, be);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 读有符号整数。value 写出结果。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_read_int(IecClient *client, const char *domain, const char *item, int32_t *value) {
  cli_lock((IecClient *)client);

  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (iec_mms_read_int(resp, n, value) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 写有符号整数。value 是要写入的值。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；value 写入值或读出地址。 */
int iec_client_write_int(IecClient *client, const char *domain, const char *item, int32_t value) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_int_request(&req, client->invoke++, domain, item, value);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 读 INT64。较短 INTEGER 会提升成 int64。 */
int iec_client_read_int64(IecClient *client, const char *domain, const char *item, int64_t *value) {
  cli_lock((IecClient *)client);

  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!value) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (iec_mms_read_int64(resp, n, value) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 写 INT64。超出 int32 的值写到 INT32 叶子会被装置拒绝。 */
int iec_client_write_int64(IecClient *client, const char *domain, const char *item, int64_t value) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_int64_request(&req, client->invoke++, domain, item, value);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 读 INT128。较短 INTEGER 会符号扩展成 16 字节大端。 */
int iec_client_read_int128(IecClient *client, const char *domain, const char *item, uint8_t be[16]) {
  cli_lock((IecClient *)client);

  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!be) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (iec_mms_read_int128(resp, n, be) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 写 INT128。超过目标叶子宽度的编码会被装置拒绝。 */
int iec_client_write_int128(IecClient *client, const char *domain, const char *item, const uint8_t be[16]) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !be) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_int128_request(&req, client->invoke++, domain, item, be);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 写控制结构。ctl_val 是控制值，ctl_num 是序号，test 非 0 为测试，check 是同期/联锁位。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；ctl_val 控制值；ctl_num 控制序号；test 非 0 测试；check 同期/联锁位。 */
int iec_client_write_control(IecClient *client, const char *domain, const char *item,
                             int ctl_val, uint32_t ctl_num, int test, int check) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (ctl_num > 255u) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* ctlNum 是 INT8U */
  if (check < 0 || check > 3) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* Check 只有同期和联锁两位 */
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_control_request(&req, client->invoke++, domain, item, ctl_val, ctl_num, test, check);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 按 IecCtlCmd 写 Oper/SBOw/Cancel。ctlVal 可以是布尔、双点、整数、浮点。
   client 客户端；domain MMS 域名；item MMS 对象名；cmd 控制命令。 */
int iec_client_write_control_cmd(IecClient *client, const char *domain, const char *item, const IecCtlCmd *cmd) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !cmd) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (cmd->or_len < 0 || cmd->or_len > 64) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* orIdent 最长 64，不截断 */
  if (cmd->or_cat < 0 || cmd->or_cat > IEC_ORCAT_PROCESS) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* orCat 只能 0～8 */
  if (cmd->check_valid && cmd->check_bits > 3u) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* Check 只有两位 */
  if (cmd->dbpos_valid && (cmd->dbpos < 0 || cmd->dbpos > 3)) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* 双点 ctlVal 是 2 位 */
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_control_cmd(&req, client->invoke++, domain, item, cmd);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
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
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  int rc;
  if (!item || !dst || cap < 2) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (ctl_item(item, "SBO", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  rc = iec_client_read_vis(client, domain, a, dst, cap);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (!dst[0]) { cli_unlock((IecClient *)client); return IEC_ERR_STATE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* SelectWithValue：把 item 改成 SBOw 再写控制结构。
   client 客户端；domain MMS 域名；item Oper/SBOw/Cancel/数据对象名；ctl_val 布尔 ctlVal。 */
int iec_client_select_with_value(IecClient *client, const char *domain, const char *item,
                                 int ctl_val, uint32_t ctl_num, int test, int check) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (ctl_item(item, "SBOw", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_control(client, domain, a, ctl_val, ctl_num, test, check); }
}

/* Operate：把 item 改成 Oper 再写控制结构。
   client 客户端；domain MMS 域名；item Oper/SBOw/Cancel/数据对象名；ctl_val 布尔 ctlVal。 */
int iec_client_operate(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num,
                       int test, int check) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (ctl_item(item, "Oper", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_control(client, domain, a, ctl_val, ctl_num, test, check); }
}

/* Cancel：把 item 改成 Cancel 再写控制结构，解除选择。
   client 客户端；domain MMS 域名；item Oper/SBOw/Cancel/数据对象名；ctl_val 布尔 ctlVal。 */
int iec_client_control_cancel(IecClient *client, const char *domain, const char *item, int ctl_val, uint32_t ctl_num,
                              int test, int check) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!item) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (ctl_item(item, "Cancel", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_control(client, domain, a, ctl_val, ctl_num, test, check); }
}

/* TimeActivatedOperate。oper_tm 是 8 字节 UTC。domain/item 是 Oper 引用。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；ctl_val 控制值；ctl_num 控制序号；test 非 0 测试；check 同期/联锁位；oper_tm 激活时刻 UTC。 */
int iec_client_write_control_tm(IecClient *client, const char *domain, const char *item, int ctl_val,
                                uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !oper_tm) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (ctl_num > 255u) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* ctlNum 是 INT8U */
  if (check < 0 || check > 3) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* Check 只有同期和联锁两位 */
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_control_tm_request(&req, client->invoke++, domain, item, ctl_val, ctl_num, test, check, oper_tm);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* TimeActivatedOperate：把 item 改成 Oper，写带 operTm 的控制结构。到点才改过程状态。
   client 客户端；domain MMS 域名；item Oper/SBOw/Cancel/数据对象名；oper_tm 8 字节 UTC。 */
int iec_client_time_operate(IecClient *client, const char *domain, const char *item, int ctl_val,
                            uint32_t ctl_num, int test, int check, const uint8_t oper_tm[8]) {
  cli_lock((IecClient *)client);

  char a[IEC_MMS_ITEM_MAX + 24];
  if (!item || !oper_tm) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (ctl_item(item, "Oper", a, sizeof(a)) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  { cli_unlock((IecClient *)client); return iec_client_write_control_tm(client, domain, a, ctl_val, ctl_num, test, check, oper_tm); }
}

/* 取出写请求前收到的信息报告。dst/cap 是缓冲区，out_len 写长度，可空。
   client 客户端句柄；dst 调用方缓冲；cap 缓冲容量；out_len 实际长度，可空。 */
int iec_client_control_note(const IecClient *client, uint8_t *dst, size_t cap, size_t *out_len) {
  cli_lock((IecClient *)client);

  if (!client || !dst || client->note_len == 0) { cli_unlock((IecClient *)client); return IEC_ERR_STATE; }
  if (client->note_len > cap) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  memcpy(dst, client->note, client->note_len);
  if (out_len) *out_len = client->note_len;
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 解开本客户端最近一次捎带的 LastApplError / CommandTermination。
   client 客户端句柄；out 写出。无报告时 IEC_ERR_STATE。 */
int iec_client_parse_control_note(const IecClient *client, IecCtlNote *out) {
  cli_lock((IecClient *)client);

  if (!client || !out || client->note_len == 0) { cli_unlock((IecClient *)client); return IEC_ERR_STATE; }
  { cli_unlock((IecClient *)client); return iec_parse_control_note(client->note, client->note_len, out); }
}

/* 写位串。bits 是位值，bit_len 是位数。OptFlds 传 10，TrgOps 传 6。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；bits 位串；bit_len 位数。 */
int iec_client_write_bitstr(IecClient *client, const char *domain, const char *item, uint32_t bits, int bit_len) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (bit_len < 1 || bit_len > 32) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; }
  if (bit_len < 32 && (bits >> bit_len) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; } /* 位值不能超出声明位数 */
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_bitstr_request(&req, client->invoke++, domain, item, bits, bit_len);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 写任意长度 MMS 位串。bytes 的 bit0 在第一字节最高位。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；bytes 位内容；bit_len 位数。 */
int iec_client_write_bitstr_bytes(IecClient *client, const char *domain, const char *item, const uint8_t *bytes,
                                  int bit_len) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!bytes || bit_len < 1 || bit_len > IEC_BITSTR_MAX) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; }
  {
    int nbytes = (bit_len + 7) / 8;
    int unused = nbytes * 8 - bit_len;
    if (unused && (bytes[nbytes - 1] & (uint8_t)((1u << unused) - 1u)))
  { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  }
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  iec_mms_write_bitstr_bytes_request(&req, client->invoke++, domain, item, bytes, bit_len);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 写可见字符串。text 是要写入的文本。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；text 可见字符串。 */
int iec_client_write_vis(IecClient *client, const char *domain, const char *item, const char *text) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !text) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!iec_vis_charset_ok((const uint8_t *)text, strlen(text))) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* VisibleString 只能 ISO 646 可打印 */
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  if (vis_write_ok(client, domain, item, text) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 超过 vis_max 或 255 先失败 */
  iec_mms_write_vis_request(&req, client->invoke++, domain, item, text);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 读 Unicode255。VisibleString 叶子会按 UTF-8 文本收下。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；dst 调用方缓冲；cap 缓冲容量。 */
int iec_client_read_utf8(IecClient *client, const char *domain, const char *item, char *dst, size_t cap) {
  cli_lock((IecClient *)client);

  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  if (!dst || cap == 0) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  rc = submit_read(client, domain, item, resp, sizeof(resp), &n);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (iec_mms_read_utf8(resp, n, dst, cap) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 写 Unicode255。按 MMSString（0x90）编码。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；text UTF-8 文本。 */
int iec_client_write_utf8(IecClient *client, const char *domain, const char *item, const char *text) {
  cli_lock((IecClient *)client);

  IecBuf req;
  memset(&req, 0, sizeof(req));
  if (!client || !text) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (!iec_utf8_ok((const uint8_t *)text, strlen(text))) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* Unicode 必须是合法 UTF-8 */
  if (!cli_obj_ok(domain, item)) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 域名和对象名只能 ISO 646 可打印 */
  if (vis_write_ok(client, domain, item, text) != IEC_OK) { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; } /* 超过 vis_max 或 255 先失败 */
  iec_mms_write_utf8_request(&req, client->invoke++, domain, item, text);
  { cli_unlock((IecClient *)client); return submit_write(client, &req); }
}

/* 记下该叶子的可见字符串上限。未 data_def 时写前按这个上限预检。cap 为 0 清掉，写回按 255。
   client 客户端句柄；domain MMS 域名；item MMS 对象名；cap 上限，1～255。 */
int iec_client_set_vis_cap(IecClient *client, const char *domain, const char *item, int cap) {
  cli_lock((IecClient *)client);

  int rc;
  if (!client) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  rc = iec_cli_vis_set(client, domain, item, cap);
  { cli_unlock((IecClient *)client); return rc; }
}

/* 已记下的可见字符串上限。没有则返回 0，写前仍按 255。
   client 客户端句柄；domain MMS 域名；item MMS 对象名。 */
int iec_client_vis_cap(IecClient *client, const char *domain, const char *item) {
  cli_lock((IecClient *)client);

  int cap;
  if (!client) { cli_unlock((IecClient *)client); return 0; }
  cap = iec_cli_vis_get(client, domain, item);
  { cli_unlock((IecClient *)client); return cap; }
}

/* GetNameList。name_class 见 IEC_NAME_*。
   client 客户端句柄；domain MMS 域名；name_class IEC_NAME_*；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_names_of(IecClient *client, const char *domain, int name_class, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  int rc, ncount = 0;
  if (!client || !client->open) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (name_class != IEC_NAME_VAR && name_class != IEC_NAME_DATASET && name_class != IEC_NAME_LOG &&
      name_class != IEC_NAME_LD)
  { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (domain && (!domain[0] || !iec_vis_charset_ok((const uint8_t *)domain, strlen(domain))))
  { cli_unlock((IecClient *)client); return IEC_ERR_TYPE; }
  rc = pull_names(client, domain, name_class, buf, cap, &ncount);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  if (name_class == IEC_NAME_VAR) {
    client->name_count = ncount;
    if (buf && cap) {
      size_t n = strlen(buf);
      if (n >= sizeof(client->names)) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
      memcpy(client->names, buf, n);
      client->names[n] = 0;
    }
  }
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 取命名变量列表。
   client 客户端句柄；domain MMS 域名；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_names(IecClient *client, const char *domain, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  { cli_unlock((IecClient *)client); return iec_client_names_of(client, domain, IEC_NAME_VAR, buf, cap); }
}

/* 收集可见字符串。every_other 为 1 时只收下每对里的条目名。
   p 当前缓冲；n 长度或个数；buf 多行名字缓冲；cap 缓冲容量；used 已用字节；idx 序号；every_other 非 0 隔项取名。 */
static int walk_vis(const uint8_t *p, size_t n, char *buf, size_t cap, size_t *used, int *idx, int every_other);
/* GetServerDirectory。buf 每行一个逻辑设备域名。
   client 客户端句柄；buf 多行名字缓冲；cap 缓冲容量。 */
int iec_client_server_dir(IecClient *client, char *buf, size_t cap) {
  cli_lock((IecClient *)client);

  { cli_unlock((IecClient *)client); return iec_client_directory(client, IEC_DIR_LD, buf, cap); }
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
  cli_lock((IecClient *)client);

  IecBuf req;
  uint8_t resp[IEC_MMS_RX_CAP];
  size_t n = 0;
  int rc;
  memset(&req, 0, sizeof(req));
  if (!client || !client->open) { cli_unlock((IecClient *)client); return IEC_ERR_ARG; }
  if (vendor && vcap) vendor[0] = 0;
  if (mdl && mcap) mdl[0] = 0;
  if (rev && rcap) rev[0] = 0;
  iec_mms_identify_request(&req, client->invoke++);
  rc = roundtrip(client, req.data, req.len, resp, sizeof(resp), &n);
  iec_buf_free(&req);
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  {
    int er = mms_resp_err(resp, n);
    if (er != IEC_OK) { cli_unlock((IecClient *)client); return er; }
  }
  if (!ber_complete(resp, n)) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (confirmed_has_svc(resp, n, IEC_MMS_IDENTIFY) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* Identify 应答服务号必须对上 */
  if (take_identify(resp, n, vendor, vcap, mdl, mcap, rev, rcap) != 0) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; }
  if (!vendor || !vendor[0] || !mdl || !mdl[0] || !rev || !rev[0]) { cli_unlock((IecClient *)client); return IEC_ERR_PARSE; } /* Identify 三段都不能空 */
  { cli_unlock((IecClient *)client); return IEC_OK; }
}

/* 名字个数。会先拉一次 GetNameList。
   client 客户端句柄；domain MMS 域名。 */
int iec_client_name_count(IecClient *client, const char *domain) {
  cli_lock((IecClient *)client);

  char tmp[IEC_MMS_RX_CAP];
  int rc = iec_client_names(client, domain, tmp, sizeof(tmp));
  if (rc != IEC_OK) { cli_unlock((IecClient *)client); return rc; }
  { cli_unlock((IecClient *)client); return client->name_count; }
}

typedef struct {
  char *buf; /* 缓冲。 */
  size_t cap; /* 容量。 */
  size_t *used; /* 已用字节。 */
  int *idx; /* files 下标。 */
  int every_other; /* 非 0：隔一条处理。 */
  char *last; /* 上一份缓冲。 */
  size_t last_cap; /* 上一份缓冲容量。 */
  int overflow; /* 非 0：有一条装不进缓冲，调用方应失败 */
} WalkVis;

/* 遍历可见字符串形式的控制块名。 */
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

