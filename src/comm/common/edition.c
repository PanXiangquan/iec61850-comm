/* IEC 61850 大版本短名与 SCL 命名空间对照。 */
#include "iec61850/iec61850.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 忽略大小写比较。a、b 均可空，空与空相等。 */
static int ieq(const char *a, const char *b) {
  if (!a || !b) return a == b;
  for (; *a && *b; a++, b++) {
    char ca = *a, cb = *b;
    if (ca >= 'A' && ca <= 'Z') ca = (char)(ca + 32);
    if (cb >= 'A' && cb <= 'Z') cb = (char)(cb + 32);
    if (ca != cb) return 0;
  }
  return *a == *b;
}

/* 把数值译成短名 Ed1/Ed2/Ed2.1/Ed2.2。 */
const char *iec_edition_name(int edition) {
  switch (edition) {
    case IEC_EDITION_1:
      return "Ed1";
    case IEC_EDITION_2:
      return "Ed2";
    case IEC_EDITION_2_1:
      return "Ed2.1";
    case IEC_EDITION_2_2:
      return "Ed2.2";
    case IEC_EDITION_UNKNOWN:
      return "compat";
    default:
      return "";
  }
}

/* SCL 命名空间标签，如 IEC 61850-6:2007B4。未知返回空串。不要释放。 */
const char *iec_edition_ns(int edition) {
  switch (edition) {
    case IEC_EDITION_1:
      return "IEC 61850-6:2003";
    case IEC_EDITION_2:
      return "IEC 61850-6:2007B";
    case IEC_EDITION_2_1:
      return "IEC 61850-6:2007B4";
    case IEC_EDITION_2_2:
      return "IEC 61850-6:2007C5";
    default:
      return "";
  }
}

/* 把短名（Ed1、Ed2、Ed2.1、Ed2.2、latest）解析成数值。 */
int iec_edition_from_name(const char *name) {
  if (!name || !name[0]) return -1;
  if (ieq(name, "compat") || ieq(name, "auto") || ieq(name, "0")) return IEC_EDITION_UNKNOWN;
  if (ieq(name, "latest") || ieq(name, "newest") || ieq(name, "max")) return IEC_EDITION_LATEST;
  if (ieq(name, "Ed1") || ieq(name, "1") || ieq(name, "1.0") || ieq(name, "2003") || ieq(name, "IEC 61850-6:2003"))
    return IEC_EDITION_1;
  if (ieq(name, "Ed2.1") || ieq(name, "2.1") || ieq(name, "2007B4") || ieq(name, "IEC 61850-6:2007B4"))
    return IEC_EDITION_2_1;
  if (ieq(name, "Ed2.2") || ieq(name, "2.2") || ieq(name, "2007B5") || ieq(name, "IEC 61850-6:2007B5") ||
      ieq(name, "2007C5") || ieq(name, "IEC 61850-6:2007C5"))
    return IEC_EDITION_2_2;
  if (ieq(name, "Ed2") || ieq(name, "2") || ieq(name, "2.0") || ieq(name, "2007") || ieq(name, "2007B") ||
      ieq(name, "IEC 61850-6:2007B"))
    return IEC_EDITION_2;
  return -1;
}

/* 由 SCL 根元素 version/revision/release 推断（Header 文档版本不要传这里）。 version/revision/releas。 */
int iec_edition_from_scl(const char *version, const char *revision, const char *release) {
  int rel = 0;
  (void)revision;
  if (!version || !version[0]) return IEC_EDITION_UNKNOWN;
  if (strcmp(version, "2003") == 0) return IEC_EDITION_1;
  if (strcmp(version, "2007") == 0) {
    if (release && release[0]) rel = atoi(release);
    if (rel >= 5) return IEC_EDITION_2_2;
    if (rel >= 4) return IEC_EDITION_2_1;
    return IEC_EDITION_2;
  }
  return IEC_EDITION_UNKNOWN;
}

/* edition 为 0（兼容）或大于等于 need 时返回非 0。need 用 IEC_EDITION_2 / 2_1 等。 */
int iec_edition_allows(int edition, int need) {
  if (need <= 0) return 1;
  if (edition == IEC_EDITION_UNKNOWN) return 1;
  return edition >= need;
}

/* 该版本是否具备 feat（IEC_FEAT_*）。compat(0) 视为具备已实现的全部能力。 */
int iec_edition_has(int edition, int feat) {
  int need = IEC_EDITION_2;
  switch (feat) {
    case IEC_FEAT_RCB_RESV:
      return 1;
    case IEC_FEAT_SGCB_RESVTMS:
      need = IEC_EDITION_2_1;
      break;
    case IEC_FEAT_RCB_RESVTMS:
    case IEC_FEAT_RCB_RESVTMS_EXCL:
    case IEC_FEAT_RCB_OWNER:
    case IEC_FEAT_SERVICE_TRK:
    case IEC_FEAT_GOCB_NDSCOM:
    case IEC_FEAT_GOCB_REF:
    case IEC_FEAT_SIM:
    case IEC_FEAT_SUBMON:
    case IEC_FEAT_RPT_CONFREV:
    case IEC_FEAT_RPT_SEGMENT:
    case IEC_FEAT_TEST_MODE:
    case IEC_FEAT_SV_SMPMOD:
    case IEC_FEAT_SVCB_REF:
      need = IEC_EDITION_2;
      break;
    case IEC_FEAT_GOOSE_FIXED:
    case IEC_FEAT_SV_FIXED:
    case IEC_FEAT_SV_GMID:
      need = IEC_EDITION_2_1;
      break;
    default:
      return 0;
  }
  return iec_edition_allows(edition, need);
}

/* 功能短名，如 ResvTms。未知返回空串。 */
const char *iec_edition_feat_name(int feat) {
  switch (feat) {
    case IEC_FEAT_RCB_RESV:
      return "Resv";
    case IEC_FEAT_RCB_RESVTMS:
      return "ResvTms";
    case IEC_FEAT_RCB_RESVTMS_EXCL:
      return "ResvTmsExcl";
    case IEC_FEAT_RCB_OWNER:
      return "Owner";
    case IEC_FEAT_SGCB_RESVTMS:
      return "SgcbResvTms";
    case IEC_FEAT_SERVICE_TRK:
      return "ServiceTrk";
    case IEC_FEAT_GOCB_NDSCOM:
      return "NdsCom";
    case IEC_FEAT_GOCB_REF:
      return "GoCBRef";
    case IEC_FEAT_SIM:
      return "Sim";
    case IEC_FEAT_SUBMON:
      return "SubMon";
    case IEC_FEAT_RPT_CONFREV:
      return "RptConfRev";
    case IEC_FEAT_RPT_SEGMENT:
      return "RptSegment";
    case IEC_FEAT_TEST_MODE:
      return "TestMode";
    case IEC_FEAT_GOOSE_FIXED:
      return "GooseFixed";
    case IEC_FEAT_SV_FIXED:
      return "SvFixed";
    case IEC_FEAT_SV_SMPMOD:
      return "SvSmpMod";
    case IEC_FEAT_SV_GMID:
      return "SvGmId";
    case IEC_FEAT_SVCB_REF:
      return "SvCBRef";
    default:
      return "";
  }
}

/* 返回本库最新档数值（Ed2.2）。 */
int iec_edition_latest(void) { return IEC_EDITION_LATEST; }

/* 返回本库实现的大版个数（固定 4）。 */
int iec_edition_count(void) { return 4; }

/* 按序号取大版数值：0=Ed1 … 3=Ed2.2。 */
int iec_edition_at(int index) {
  static const int kEds[] = {IEC_EDITION_1, IEC_EDITION_2, IEC_EDITION_2_1, IEC_EDITION_2_2};
  if (index < 0 || index >= 4) return -1;
  return kEds[index];
}

/* 返回短名列表 `Ed1,Ed2,Ed2.1,Ed2.2`。 */
const char *iec_edition_names(void) { return "Ed1,Ed2,Ed2.1,Ed2.2"; }

/* 是否可用最新档连旧装置；本库固定返回 0。 */
int iec_edition_backward_ok(void) { return 0; }

/* 版本档的高低次序。 */
static int ed_rank(int edition) {
  if (edition == IEC_EDITION_UNKNOWN) return 99;
  if (edition == IEC_EDITION_2_2) return IEC_EDITION_2_1;
  return edition;
}

/* 判断较新档的 MMS 可选属性是否覆盖较旧档。 */
int iec_edition_mms_superset(int newer, int older) {
  if (older <= 0) return 1;
  if (newer == IEC_EDITION_UNKNOWN) return 1;
  return ed_rank(newer) >= ed_rank(older);
}

/* 判断两档报文能否互通（仅同档或 2.1↔2.2）。 */
int iec_edition_wire_compat(int a, int b) {
  if (a == IEC_EDITION_UNKNOWN || b == IEC_EDITION_UNKNOWN) return 1;
  if (a == b) return 1;
  if ((a == IEC_EDITION_2_1 || a == IEC_EDITION_2_2) && (b == IEC_EDITION_2_1 || b == IEC_EDITION_2_2)) return 1;
  return 0;
}

/* 该版本已实现能力清单，逗号分隔。静态串，不要释放。 */
const char *iec_edition_features(int edition) {
  if (edition == IEC_EDITION_1) return "Resv";
  if (edition == IEC_EDITION_2)
    return "Resv,ResvTms,ResvTmsExcl,Owner,NdsCom,GoCBRef,SvCBRef,Sim,SubMon,ServiceTrk,RptConfRev,RptSegment,TestMode,SvSmpMod";
  if (edition == IEC_EDITION_2_1 || edition == IEC_EDITION_2_2)
    return "Resv,ResvTms,ResvTmsExcl,Owner,SgcbResvTms,NdsCom,GoCBRef,SvCBRef,Sim,SubMon,ServiceTrk,RptConfRev,RptSegment,TestMode,GooseFixed,SvFixed,SvSmpMod,SvGmId";
  return "Resv,ResvTms,ResvTmsExcl,Owner,SgcbResvTms,NdsCom,GoCBRef,SvCBRef,Sim,SubMon,ServiceTrk,RptConfRev,RptSegment,TestMode,GooseFixed,SvFixed,SvSmpMod,SvGmId";
}

/* 上线自检：短名、SCL 档、能力位、通讯剖面。失败返回负数。 */
int iec_comm_ready(void) {
  if (strcmp(iec_edition_name(IEC_EDITION_1), "Ed1") != 0) return IEC_ERR;
  if (strcmp(iec_edition_name(IEC_EDITION_2_1), "Ed2.1") != 0) return IEC_ERR;
  if (iec_edition_from_name("Ed2.1") != IEC_EDITION_2_1) return IEC_ERR;
  if (iec_edition_from_name("2007B4") != IEC_EDITION_2_1) return IEC_ERR;
  if (iec_edition_from_scl("2007", "B", "4") != IEC_EDITION_2_1) return IEC_ERR;
  if (iec_edition_from_name("2007C5") != IEC_EDITION_2_2) return IEC_ERR;
  if (strcmp(iec_edition_ns(IEC_EDITION_2_2), "IEC 61850-6:2007C5") != 0) return IEC_ERR;
  if (!iec_edition_has(IEC_EDITION_2, IEC_FEAT_TEST_MODE)) return IEC_ERR;
  if (iec_edition_has(IEC_EDITION_1, IEC_FEAT_TEST_MODE)) return IEC_ERR;
  if (!iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_GOOSE_FIXED)) return IEC_ERR;
  if (iec_edition_has(IEC_EDITION_2, IEC_FEAT_GOOSE_FIXED)) return IEC_ERR;
  if (!iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SV_FIXED)) return IEC_ERR;
  if (iec_edition_has(IEC_EDITION_2, IEC_FEAT_SV_FIXED)) return IEC_ERR;
  if (!iec_edition_has(IEC_EDITION_2, IEC_FEAT_SV_SMPMOD)) return IEC_ERR;
  if (iec_edition_has(IEC_EDITION_1, IEC_FEAT_SV_SMPMOD)) return IEC_ERR;
  if (!iec_edition_has(IEC_EDITION_2_1, IEC_FEAT_SV_GMID)) return IEC_ERR;
  if (!iec_edition_has(IEC_EDITION_2, IEC_FEAT_SVCB_REF)) return IEC_ERR;
  if (iec_edition_has(IEC_EDITION_1, IEC_FEAT_SVCB_REF)) return IEC_ERR;
  if (iec_edition_latest() != IEC_EDITION_2_2) return IEC_ERR;
  if (iec_edition_from_name("latest") != IEC_EDITION_LATEST) return IEC_ERR;
  if (iec_edition_count() != 4) return IEC_ERR;
  if (iec_edition_at(0) != IEC_EDITION_1 || iec_edition_at(3) != IEC_EDITION_2_2) return IEC_ERR;
  if (iec_edition_at(-1) != -1 || iec_edition_at(4) != -1) return IEC_ERR;
  if (strcmp(iec_edition_names(), "Ed1,Ed2,Ed2.1,Ed2.2") != 0) return IEC_ERR;
  if (strcmp(iec_edition_name(iec_edition_at(2)), "Ed2.1") != 0) return IEC_ERR;
  if (iec_edition_backward_ok() != 0) return IEC_ERR;
  if (!iec_edition_mms_superset(IEC_EDITION_2_2, IEC_EDITION_2)) return IEC_ERR;
  if (iec_edition_mms_superset(IEC_EDITION_1, IEC_EDITION_2)) return IEC_ERR;
  if (!iec_edition_wire_compat(IEC_EDITION_2_1, IEC_EDITION_2_2)) return IEC_ERR;
  if (iec_edition_wire_compat(IEC_EDITION_2, IEC_EDITION_2_1)) return IEC_ERR;
  if (!iec_version() || !iec_version()[0]) return IEC_ERR;
  if (!iec_comm_profiles() || !strstr(iec_comm_profiles(), "0x88B8")) return IEC_ERR;
  return IEC_OK;
}
