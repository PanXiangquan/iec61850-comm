// Go 调用层。用 purego 按 C ABI 调 libiec61850，不启用 cgo。
// Windows 加载 libiec61850.dll，Linux 加载 libiec61850.so，macOS 加载 libiec61850.dylib。
// 同一套声明用于 x86_64 和 arm64。C 的 int 在这里写成 int32。
package iec61850

import (
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"unsafe"

	"github.com/ebitengine/purego"
)

var (
	loaded  bool
	loadErr error

	fnVersion      func() string
	fnStrerror     func(int32) string
	fnModelCreate  func() unsafe.Pointer
	fnModelDestroy func(unsafe.Pointer)
	fnLoadFile     func(unsafe.Pointer, string) int32
	fnLoadFileIed  func(unsafe.Pointer, string, string, string) int32
	fnSetStatus    func(unsafe.Pointer, uint32, uint32) int32
	fnDomainCount  func(unsafe.Pointer) int32
	fnDomainName   func(unsafe.Pointer, int32) string
	fnLnCount       func(unsafe.Pointer, string) int32
	fnLnAt          func(unsafe.Pointer, string, int32) unsafe.Pointer
	fnDatasetCount        func(unsafe.Pointer, string) int32
	fnDatasetItem         func(unsafe.Pointer, string, int32, *byte, uintptr) int32
	fnDatasetMemberCount  func(unsafe.Pointer, string, string) int32
	fnDatasetMemberAt     func(unsafe.Pointer, string, string, int32) unsafe.Pointer
	fnDatasetDynamic      func(unsafe.Pointer, string, string) int32
	fnDatasetCreate       func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
	fnDatasetDelete       func(unsafe.Pointer, string, string) int32
	fnDatasetModify       func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
	fnDatasetRead         func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
	fnDatasetWrite        func(unsafe.Pointer, string, string, *byte, uintptr) int32
	fnModelNames          func(unsafe.Pointer, string, int32, *byte, uintptr) int32
	fnServerDir           func(unsafe.Pointer, *byte, uintptr) int32
	fnLnDir               func(unsafe.Pointer, string, *byte, uintptr) int32
	fnLnObjects           func(unsafe.Pointer, string, string, int32, *byte, uintptr) int32
	fnDatasetDir          func(unsafe.Pointer, string, string, *byte, uintptr) int32
	fnDataDir             func(unsafe.Pointer, string, string, *byte, uintptr) int32
	fnDataDef             func(unsafe.Pointer, string, string, *byte, uintptr) int32
	fnDataDefText         func(unsafe.Pointer, string, string, *byte, uintptr) int32
	fnDataRead            func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
	fnDataWrite           func(unsafe.Pointer, string, string, *byte, uintptr) int32
	fnReadAll             func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
	fnAllCb               func(unsafe.Pointer, string, string, *byte, uintptr) int32
	fnAllCbValues         func(unsafe.Pointer, string, string, *byte, uintptr, *uintptr) int32
	fnControlCount        func(unsafe.Pointer) int32
	fnControlRef          func(unsafe.Pointer, int32, *byte, uintptr) int32
	fnControlSelected     func(unsafe.Pointer, string, *int32, *uint32) int32
	fnControlRemainMs     func(unsafe.Pointer, string) int32
	fnControlTimed        func(unsafe.Pointer, string, *int32) int32
	fnControlOperTm       func(unsafe.Pointer, string, *byte) int32
	fnControlTimedRemainS func(unsafe.Pointer, string) int32
	fnControlModel        func(unsafe.Pointer, string, *int32) int32
	fnNodeSubOn           func(unsafe.Pointer) int32
	fnNodeSubQuality      func(unsafe.Pointer, *uint16) int32
	fnSetUtf8             func(unsafe.Pointer, string) int32
	fnGetUtf8             func(unsafe.Pointer, *byte, uintptr) int32
	fnSetBtime            func(unsafe.Pointer, *byte) int32
	fnGetBtime            func(unsafe.Pointer, *byte) int32
	fnIdentify            func(unsafe.Pointer, *byte, uintptr, *byte, uintptr, *byte, uintptr) int32
	fnStatus              func(unsafe.Pointer, *uint32, *uint32) int32
	fnDsRef               func(unsafe.Pointer, string, string, int32, *byte, uintptr) int32
	fnDsElement           func(unsafe.Pointer, string, string, string, *int32) int32
	fnGooseRef            func(unsafe.Pointer, string, string, int32, *byte, uintptr) int32
	fnGooseElement        func(unsafe.Pointer, string, string, string, *int32) int32
	fnSvRef               func(unsafe.Pointer, string, string, int32, *byte, uintptr) int32
	fnSvElement           func(unsafe.Pointer, string, string, string, *int32) int32
	fnLogStatus           func(unsafe.Pointer, string, *uint32) int32
	fnFind                func(unsafe.Pointer, string) unsafe.Pointer
	fnSetBool      func(unsafe.Pointer, int32) int32
	fnGetBool      func(unsafe.Pointer, *int32) int32
	fnReportCount  func(unsafe.Pointer) int32
	fnReportItem   func(unsafe.Pointer, int32, *byte, uintptr) int32
	fnReportDatset func(unsafe.Pointer, int32) string
	fnReportConfRev func(unsafe.Pointer, int32) uint32
	fnReportEnabled func(unsafe.Pointer, int32) int32
	fnReportInfo    func(unsafe.Pointer, int32, unsafe.Pointer) int32
	fnReportSetOptflds func(unsafe.Pointer, int32, uint32) int32
	fnReportSetTrgops  func(unsafe.Pointer, int32, uint32) int32
	fnReportSetBuftm   func(unsafe.Pointer, int32, uint32) int32
	fnReportSetIntgpd  func(unsafe.Pointer, int32, uint32) int32
	fnReportSetRptid   func(unsafe.Pointer, int32, string) int32
	fnReportSetDatset  func(unsafe.Pointer, int32, string) int32
	fnReportReserve    func(unsafe.Pointer, int32, int32, uint32) int32
	fnReportReserved   func(unsafe.Pointer, int32, *int32) int32
	fnGooseCount   func(unsafe.Pointer) int32
	fnGooseId      func(unsafe.Pointer, int32) string
	fnGooseItem    func(unsafe.Pointer, int32, *byte, uintptr) int32
	fnGooseDatset  func(unsafe.Pointer, int32) string
	fnGooseConfRev func(unsafe.Pointer, int32) uint32
	fnGooseEnabled func(unsafe.Pointer, int32) int32
	fnGooseStNum   func(unsafe.Pointer, int32) uint32
	fnGooseSqNum   func(unsafe.Pointer, int32) uint32
	fnGooseInfo    func(unsafe.Pointer, int32, unsafe.Pointer) int32
	fnGooseSetMinMs  func(unsafe.Pointer, int32, uint32) int32
	fnGooseSetMaxMs  func(unsafe.Pointer, int32, uint32) int32
	fnGooseSetId     func(unsafe.Pointer, int32, string) int32
	fnGooseSetDatset func(unsafe.Pointer, int32, string) int32
	fnSvCount      func(unsafe.Pointer) int32
	fnSvId         func(unsafe.Pointer, int32) string
	fnSvItem       func(unsafe.Pointer, int32, *byte, uintptr) int32
	fnSvDatset     func(unsafe.Pointer, int32) string
	fnSvConfRev    func(unsafe.Pointer, int32) uint32
	fnSvEnabled    func(unsafe.Pointer, int32) int32
	fnSvSmpCnt     func(unsafe.Pointer, int32) int32
	fnSvSmpRate    func(unsafe.Pointer, int32) int32
	fnSvSmpMod     func(unsafe.Pointer, int32) int32
	fnSvNoasdu     func(unsafe.Pointer, int32) int32
	fnSvInfo       func(unsafe.Pointer, int32, unsafe.Pointer) int32
	fnSvSetSmpRate   func(unsafe.Pointer, int32, uint32) int32
	fnSvSetId        func(unsafe.Pointer, int32, string) int32
	fnSvSetSmpMod    func(unsafe.Pointer, int32, uint32) int32
	fnSvSetSmpSynch  func(unsafe.Pointer, int32, uint32) int32
	fnSvSetDatset    func(unsafe.Pointer, int32, string) int32
	fnSvReserve      func(unsafe.Pointer, int32, int32, uint32) int32
	fnSvReserved     func(unsafe.Pointer, int32, *int32) int32
	fnLcbCount     func(unsafe.Pointer) int32
	fnLcbId        func(unsafe.Pointer, int32) string
	fnLcbItem      func(unsafe.Pointer, int32, *byte, uintptr) int32
	fnLcbDatset    func(unsafe.Pointer, int32) string
	fnLcbEnabled   func(unsafe.Pointer, int32) int32
	fnLcbEnable    func(unsafe.Pointer, int32, int32) int32
	fnLcbInfo      func(unsafe.Pointer, int32, unsafe.Pointer) int32
	fnLcbSetTrgops  func(unsafe.Pointer, int32, uint32) int32
	fnLcbSetIntgpd  func(unsafe.Pointer, int32, uint32) int32
	fnLcbSetBuftm   func(unsafe.Pointer, int32, uint32) int32
	fnLcbSetDatset  func(unsafe.Pointer, int32, string) int32
	fnLcbSetLogref  func(unsafe.Pointer, int32, string) int32
	fnLcbSetOptflds func(unsafe.Pointer, int32, uint32) int32
	fnLogWrite     func(unsafe.Pointer, string, string) int32
	fnLogCount     func(unsafe.Pointer, string) int32
	fnLogRead      func(unsafe.Pointer, string, *byte, uintptr) int32
	fnLogAfter     func(unsafe.Pointer, string, *byte, uintptr, *byte, uintptr) int32
	fnLogByTime    func(unsafe.Pointer, string, uint32, uint32, *byte, uintptr) int32
	fnLogClear     func(unsafe.Pointer, string) int32
	fnLogNames     func(unsafe.Pointer, *byte, uintptr) int32
	fnFileCount    func(unsafe.Pointer) int32
	fnFileName     func(unsafe.Pointer, int32, *byte, uintptr) int32
	fnFileDir      func(unsafe.Pointer, *byte, uintptr) int32
	fnFileAttr     func(unsafe.Pointer, string, *uint32, *uint32) int32
	fnFileObtain   func(unsafe.Pointer, string, string) int32
	fnSetFileChunk func(unsafe.Pointer, uintptr) int32
	fnFileChunk    func(unsafe.Pointer) uintptr
	fnSetObtainQueue func(unsafe.Pointer, int32) int32
	fnObtainQueue  func(unsafe.Pointer) int32
	fnSgcbInfo     func(unsafe.Pointer, unsafe.Pointer) int32

	// 其余公开 C 接口，名字与 iec_* 对应。先调 Load。
	IecSetLogHook func(unsafe.Pointer, unsafe.Pointer)
	IecSetLogLevel func(int32)
	IecLogLevel func() int32
	IecLogLevelName func(int32) string
	IecCommProfiles func() string
	IecFcName func(int32) string
	IecKindName func(int32) string
	IecCommReady func() int32
	IecTimeNow func(unsafe.Pointer)
	IecTimeFromUnix func(uint32, uint32, int32, unsafe.Pointer)
	IecTimeToUnix func(unsafe.Pointer) uint32
	IecTimeSetQuality func(unsafe.Pointer, int32, int32, int32, int32)
	IecTimeAccuracy func(unsafe.Pointer) int32
	IecTimeNotSync func(unsafe.Pointer) int32
	IecMonoMs func() uint32
	IecModelLoadMemory func(unsafe.Pointer, string, uintptr) int32
	IecModelLoadMemoryIed func(unsafe.Pointer, string, uintptr, string, string) int32
	IecSclIedNames func(string, uintptr, unsafe.Pointer, uintptr) int32
	IecSclApNames func(string, uintptr, string, unsafe.Pointer, uintptr) int32
	IecSclIedNamesFile func(string, unsafe.Pointer, uintptr) int32
	IecSclApNamesFile func(string, string, unsafe.Pointer, uintptr) int32
	IecModelLookupMms func(unsafe.Pointer, string, string, unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecModelIedName func(unsafe.Pointer) string
	IecModelApName func(unsafe.Pointer) string
	IecModelIp func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecModelIpSubnet func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecModelIpGateway func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecModelIpv6 func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecModelIpv6Subnet func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecModelIpv6Gateway func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecModelMmsPort func(unsafe.Pointer) uint16
	IecModelServerTimeout func(unsafe.Pointer) uint32
	IecModelAuth func(unsafe.Pointer) int32
	IecModelServices func(unsafe.Pointer) uint32
	IecModelSetToRo func(unsafe.Pointer) int32
	IecModelAssocMax func(unsafe.Pointer) uint32
	IecModelConfDsMax func(unsafe.Pointer) uint32
	IecModelConfDsAttr func(unsafe.Pointer) uint32
	IecModelDynDsMax func(unsafe.Pointer) uint32
	IecModelDynDsAttr func(unsafe.Pointer) uint32
	IecModelConfDsModify func(unsafe.Pointer) int32
	IecModelRptMax func(unsafe.Pointer) uint32
	IecModelRptMaxBuf func(unsafe.Pointer) uint32
	IecModelRptBufConf func(unsafe.Pointer) int32
	IecModelSvDeliveryConf func(unsafe.Pointer) int32
	IecModelSgConfResv func(unsafe.Pointer) int32
	IecModelCommIpv6 func(unsafe.Pointer) int32
	IecModelFileFtp func(unsafe.Pointer) int32
	IecModelFileFtps func(unsafe.Pointer) int32
	IecModelClientServices func(unsafe.Pointer) uint32
	IecModelClientMaxAttr func(unsafe.Pointer) uint32
	IecModelClientMaxReports func(unsafe.Pointer) uint32
	IecModelClientMaxGoose func(unsafe.Pointer) uint32
	IecModelClientMaxSmv func(unsafe.Pointer) uint32
	IecModelSubGooseMax func(unsafe.Pointer) uint32
	IecModelSubSvMax func(unsafe.Pointer) uint32
	IecModelSigrefMax func(unsafe.Pointer) uint32
	IecModelRedProt func(unsafe.Pointer) uint32
	IecModelTimeSync func(unsafe.Pointer) uint32
	IecModelGooseKda func(unsafe.Pointer) int32
	IecModelSvKda func(unsafe.Pointer) int32
	IecModelLogMax func(unsafe.Pointer) uint32
	IecModelGooseMax func(unsafe.Pointer) uint32
	IecModelSvMax func(unsafe.Pointer) uint32
	IecModelNameLength func(unsafe.Pointer) uint16
	IecModelConfLnFixPrefix func(unsafe.Pointer) int32
	IecModelConfLnFixInst func(unsafe.Pointer) int32
	IecModelSvSamplesPerSec func(unsafe.Pointer) int32
	IecModelSvPdcTimestamp func(unsafe.Pointer) int32
	IecModelSvSynchSrcId func(unsafe.Pointer) int32
	IecModelSvRateCount func(unsafe.Pointer) int32
	IecModelSvRateAt func(unsafe.Pointer, int32, unsafe.Pointer, unsafe.Pointer) int32
	IecModelCbSetting func(unsafe.Pointer, int32) int32
	IecModelPhysconn func(unsafe.Pointer, unsafe.Pointer, uintptr, unsafe.Pointer, uintptr, unsafe.Pointer, uintptr, unsafe.Pointer, uintptr) int32
	IecReportClients func(unsafe.Pointer, int32, unsafe.Pointer, uintptr) int32
	IecGooseIedNames func(unsafe.Pointer, int32, unsafe.Pointer, uintptr) int32
	IecSvIedNames func(unsafe.Pointer, int32, unsafe.Pointer, uintptr) int32
	IecSvSubCount func(unsafe.Pointer, int32) int32
	IecSvSubAt func(unsafe.Pointer, int32, int32, unsafe.Pointer, uintptr) int32
	IecModelSclEdition func(unsafe.Pointer) int32
	IecModelEdition func(unsafe.Pointer) int32
	IecModelEditionName func(unsafe.Pointer) string
	IecModelSetEdition func(unsafe.Pointer, int32) int32
	IecModelSetEditionName func(unsafe.Pointer, string) int32
	IecModelEditionHas func(unsafe.Pointer, int32) int32
	IecModelSclNsVersion func(unsafe.Pointer) string
	IecModelSclNsRevision func(unsafe.Pointer) string
	IecModelSclNsRelease func(unsafe.Pointer) string
	IecModelSclVersion func(unsafe.Pointer) string
	IecModelSclRevision func(unsafe.Pointer) string
	IecModelSclRelease func(unsafe.Pointer) string
	IecModelHeaderId func(unsafe.Pointer) string
	IecModelSetIdentify func(unsafe.Pointer, string, string, string) int32
	IecModelSetDataHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
	IecNodeName func(unsafe.Pointer) string
	IecNodeKind func(unsafe.Pointer) int32
	IecNodeBitLen func(unsafe.Pointer) int32
	IecNodeVisMax func(unsafe.Pointer) int32
	IecNodeOctetMax func(unsafe.Pointer) int32
	IecNodeFc func(unsafe.Pointer) string
	IecNodeChild func(unsafe.Pointer) unsafe.Pointer
	IecNodeChildCount func(unsafe.Pointer) int32
	IecNodeChildAt func(unsafe.Pointer, int32) unsafe.Pointer
	IecNodeChildNamed func(unsafe.Pointer, string) unsafe.Pointer
	IecNodeNext func(unsafe.Pointer) unsafe.Pointer
	IecNodeParent func(unsafe.Pointer) unsafe.Pointer
	IecNodeObjRef func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecNodeMmsItem func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecNodeSetInt func(unsafe.Pointer, int32) int32
	IecNodeGetInt func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeSetInt64 func(unsafe.Pointer, int64) int32
	IecNodeGetInt64 func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeSetInt128 func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeGetInt128 func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeSetUint func(unsafe.Pointer, uint32) int32
	IecNodeGetUint func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeSetUint64 func(unsafe.Pointer, uint64) int32
	IecNodeGetUint64 func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeSetUint128 func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeGetUint128 func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeSetFloat func(unsafe.Pointer, float32) int32
	IecNodeGetFloat func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeSetDouble func(unsafe.Pointer, float64) int32
	IecNodeGetDouble func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeSetBitstr func(unsafe.Pointer, uint32, int32) int32
	IecNodeGetBitstr func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer) int32
	IecNodeSetBitstrBytes func(unsafe.Pointer, unsafe.Pointer, int32) int32
	IecNodeGetBitstrBytes func(unsafe.Pointer, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecNodeSetVis func(unsafe.Pointer, string) int32
	IecNodeVis func(unsafe.Pointer) string
	IecNodeSetOctet func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecNodeGetOctet func(unsafe.Pointer, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecNodeSetUtc func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeGetUtc func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeSetQuality func(unsafe.Pointer, uint16) int32
	IecNodeGetQuality func(unsafe.Pointer, unsafe.Pointer) int32
	IecNodeSetQbit func(unsafe.Pointer, uint16, int32) int32
	IecNodeSubstituteBool func(unsafe.Pointer, int32, int32, uint16) int32
	IecNodeSubstituteInt func(unsafe.Pointer, int32, int32, uint16) int32
	IecNodeSubstituteFloat func(unsafe.Pointer, int32, float32, uint16) int32
	IecNodeSubstituteVis func(unsafe.Pointer, int32, string, uint16) int32
	IecNodeSubstituteUint func(unsafe.Pointer, int32, uint32, uint16) int32
	IecNodeSubstituteUtc func(unsafe.Pointer, int32, unsafe.Pointer, uint16) int32
	IecNodeSubstituteInt64 func(unsafe.Pointer, int32, int64, uint16) int32
	IecNodeSubstituteInt128 func(unsafe.Pointer, int32, unsafe.Pointer, uint16) int32
	IecNodeSubstituteUint64 func(unsafe.Pointer, int32, uint64, uint16) int32
	IecNodeSubstituteUint128 func(unsafe.Pointer, int32, unsafe.Pointer, uint16) int32
	IecNodeSubstituteDouble func(unsafe.Pointer, int32, float64, uint16) int32
	IecNodeSubstituteOctet func(unsafe.Pointer, int32, unsafe.Pointer, uintptr, uint16) int32
	IecNodeSubstituteBitstr func(unsafe.Pointer, int32, uint32, int32, uint16) int32
	IecNodeSubstituteBitstrBytes func(unsafe.Pointer, int32, unsafe.Pointer, int32, uint16) int32
	IecNodeSubstituteUtf8 func(unsafe.Pointer, int32, string, uint16) int32
	IecNodeSaddr func(unsafe.Pointer) string
	IecNodeTransient func(unsafe.Pointer) int32
	IecModelSetSim func(unsafe.Pointer, int32)
	IecModelSim func(unsafe.Pointer) int32
	IecModelSimActive func(unsafe.Pointer) int32
	IecWatchRefresh func(unsafe.Pointer)
	IecControlSetHandler func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
	IecControlSelect func(unsafe.Pointer, string, uint32, int32, unsafe.Pointer) int32
	IecControlSelectValue func(unsafe.Pointer, string, unsafe.Pointer, unsafe.Pointer) int32
	IecControlOperate func(unsafe.Pointer, string, unsafe.Pointer, unsafe.Pointer) int32
	IecControlCancel func(unsafe.Pointer, string, uint32, unsafe.Pointer) int32
	IecControlCancelCmd func(unsafe.Pointer, string, unsafe.Pointer, unsafe.Pointer) int32
	IecControlTick func(unsafe.Pointer, uint32)
	IecTrkLast func(unsafe.Pointer, unsafe.Pointer) int32
	IecModelLdBeh func(unsafe.Pointer, string) int32
	IecModelLdMod func(unsafe.Pointer, string) int32
	IecModelLdLoc func(unsafe.Pointer, string) int32
	IecModelLdHealth func(unsafe.Pointer, string) int32
	IecSgSelectActive func(unsafe.Pointer, int32) int32
	IecSgSelectEdit func(unsafe.Pointer, int32) int32
	IecSgSetBool func(unsafe.Pointer, string, int32) int32
	IecSgSetInt func(unsafe.Pointer, string, int32) int32
	IecSgSetFloat func(unsafe.Pointer, string, float32) int32
	IecSgSetVis func(unsafe.Pointer, string, string) int32
	IecSgSetUint func(unsafe.Pointer, string, uint32) int32
	IecSgSetInt64 func(unsafe.Pointer, string, int64) int32
	IecSgSetUint64 func(unsafe.Pointer, string, uint64) int32
	IecSgSetDouble func(unsafe.Pointer, string, float64) int32
	IecSgSetUtf8 func(unsafe.Pointer, string, string) int32
	IecSgSetUtc func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgSetOctet func(unsafe.Pointer, string, unsafe.Pointer, uintptr) int32
	IecSgSetInt128 func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgSetUint128 func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgSetBitstr func(unsafe.Pointer, string, uint32, int32) int32
	IecSgSetBitstrBytes func(unsafe.Pointer, string, unsafe.Pointer, int32) int32
	IecSgConfirm func(unsafe.Pointer) int32
	IecSgGetBool func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgGetInt func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgGetFloat func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgGetVis func(unsafe.Pointer, string, unsafe.Pointer, uintptr) int32
	IecSgGetUint func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgGetInt64 func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgGetUint64 func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgGetDouble func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgGetUtf8 func(unsafe.Pointer, string, unsafe.Pointer, uintptr) int32
	IecSgGetUtc func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgGetOctet func(unsafe.Pointer, string, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecSgGetInt128 func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgGetUint128 func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecSgGetBitstr func(unsafe.Pointer, string, unsafe.Pointer, unsafe.Pointer) int32
	IecSgGetBitstrBytes func(unsafe.Pointer, string, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecSgActive func(unsafe.Pointer) int32
	IecSgEdit func(unsafe.Pointer) int32
	IecSgCount func(unsafe.Pointer) int32
	IecSgLastAct func(unsafe.Pointer, unsafe.Pointer) int32
	IecSgReserve func(unsafe.Pointer, int32, uint32) int32
	IecSgResvTms func(unsafe.Pointer) int32
	IecSgResvOwner func(unsafe.Pointer) int32
	IecReportId func(unsafe.Pointer, int32) string
	IecReportBuffered func(unsafe.Pointer, int32) int32
	IecReportEnable func(unsafe.Pointer, int32, int32, uint32) int32
	IecReportClientCount func(unsafe.Pointer, int32) int32
	IecReportClientAt func(unsafe.Pointer, int32, int32, unsafe.Pointer, uintptr) int32
	IecReportSetResvExcl func(unsafe.Pointer, int32, int32) int32
	IecReportSetSegmentMax func(unsafe.Pointer, int32, int32) int32
	IecReportGi func(unsafe.Pointer, int32) int32
	IecReportBufferedCount func(unsafe.Pointer, int32) int32
	IecReportBufCap func(unsafe.Pointer, int32) int32
	IecReportTick func(unsafe.Pointer, uint32)
	IecReportEncode func(unsafe.Pointer, int32, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecReportEncodeMms func(unsafe.Pointer, int32, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecReportHeadEntry func(unsafe.Pointer, int32, unsafe.Pointer) int32
	IecReportSync func(unsafe.Pointer, int32, unsafe.Pointer) int32
	IecReportPurge func(unsafe.Pointer, int32) int32
	IecReportParse func(unsafe.Pointer, uintptr, unsafe.Pointer, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecReportInclusion func(unsafe.Pointer, uintptr, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecReportReason func(unsafe.Pointer, uintptr, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecReportReasm  func(unsafe.Pointer, unsafe.Pointer, uintptr, unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecGooseSetHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
	IecGooseTick func(unsafe.Pointer, uint32)
	IecGooseEnable func(unsafe.Pointer, int32, int32) int32
	IecGooseSubCount func(unsafe.Pointer, int32) int32
	IecGooseSubAt func(unsafe.Pointer, int32, int32, unsafe.Pointer, uintptr) int32
	IecGooseSetSec func(unsafe.Pointer, int32, unsafe.Pointer, uintptr, uint32) int32
	IecGooseSetSecNext func(unsafe.Pointer, int32, unsafe.Pointer, uintptr, uint32) int32
	IecGooseDecode func(unsafe.Pointer, uintptr, unsafe.Pointer, uintptr, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer) int32
	IecGooseAlldata func(unsafe.Pointer, uintptr, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecGooseApply func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecGooseLive func(unsafe.Pointer, int32) int32
	IecGoosePhyaddr func(unsafe.Pointer, int32, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer) int32
	IecGooseSetPhyaddr func(unsafe.Pointer, int32, unsafe.Pointer, uint8, uint16, uint16) int32
	IecSvAlldata func(unsafe.Pointer, uintptr, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecSvSetHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
	IecSvSet92le func(unsafe.Pointer, int32, int32) int32
	IecSv92lePack func(unsafe.Pointer, unsafe.Pointer, int32, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecSv92leGet func(unsafe.Pointer, uintptr, int32, unsafe.Pointer, unsafe.Pointer) int32
	IecSvPublish func(unsafe.Pointer, int32) int32
	IecSvSetSec func(unsafe.Pointer, int32, unsafe.Pointer, uintptr, uint32) int32
	IecSvSetSecNext func(unsafe.Pointer, int32, unsafe.Pointer, uintptr, uint32) int32
	IecSvEnable func(unsafe.Pointer, int32, int32) int32
	IecSvPhyaddr func(unsafe.Pointer, int32, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer) int32
	IecSvSetPhyaddr func(unsafe.Pointer, int32, unsafe.Pointer, uint8, uint16, uint16) int32
	IecSvDecode func(unsafe.Pointer, uintptr, unsafe.Pointer, uintptr, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer) int32
	IecSvDecodeN func(unsafe.Pointer, uintptr, unsafe.Pointer, int32, unsafe.Pointer) int32
	IecSvSetNoasdu func(unsafe.Pointer, int32, int32) int32
	IecSvSetOpt func(unsafe.Pointer, int32, uint32) int32
	IecSvSetGmid func(unsafe.Pointer, int32, unsafe.Pointer) int32
	IecSvGmid func(unsafe.Pointer, int32, unsafe.Pointer) int32
	IecSvCapture func(unsafe.Pointer, int32) int32
	IecSvSetQinq func(unsafe.Pointer, int32, uint16) int32
	IecGooseSetQinq func(unsafe.Pointer, int32, uint16) int32
	IecSvQinq func(unsafe.Pointer, int32, unsafe.Pointer) int32
	IecGooseQinq func(unsafe.Pointer, int32, unsafe.Pointer) int32
	IecGooseSetFixed func(unsafe.Pointer, int32, int32) int32
	IecGooseFixed func(unsafe.Pointer, int32) int32
	IecSvSetFixed func(unsafe.Pointer, int32, int32) int32
	IecSvFixed func(unsafe.Pointer, int32) int32
	IecSvApply func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecSvLive func(unsafe.Pointer, int32) int32
	IecLogVars func(unsafe.Pointer, string, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecFileAdd func(unsafe.Pointer, string, unsafe.Pointer, uintptr) int32
	IecFileGet func(unsafe.Pointer, string, unsafe.Pointer, unsafe.Pointer) int32
	IecFileDelete func(unsafe.Pointer, string) int32
	IecFileRename func(unsafe.Pointer, string, string) int32
	IecRuntimeTick func(unsafe.Pointer, uint32)
	IecServerCreate func(unsafe.Pointer) unsafe.Pointer
	IecServerDestroy func(unsafe.Pointer)
	IecServerListen func(unsafe.Pointer, string, uint16) int32
	IecServerPort func(unsafe.Pointer) uint16
	IecServerConnCount func(unsafe.Pointer) int32
	IecServerSetMaxConn func(unsafe.Pointer, int32) int32
	IecServerSetAssocHook func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer)
	IecServerSetKeepalive func(unsafe.Pointer, int32, int32, int32) int32
	IecClientSetKeepalive func(unsafe.Pointer, int32, int32, int32) int32
	IecServerSetTls func(unsafe.Pointer, string, string) int32
	IecServerSetTlsCa func(unsafe.Pointer, string) int32
	IecServerSetPassword func(unsafe.Pointer, string) int32
	IecServerSetAcseCert func(unsafe.Pointer, string, string, string) int32
	IecClientSetPassword func(unsafe.Pointer, string) int32
	IecClientSetOsi func(unsafe.Pointer, string, string, string, string, int32) int32
	IecServerSetOsi func(unsafe.Pointer, string, string, string, string, int32) int32
	IecTlsSupported func() int32
	IecServerPoll func(unsafe.Pointer, int32) int32
	IecServerSetNonblock func(unsafe.Pointer, int32) int32
	IecServerNonblock func(unsafe.Pointer) int32
	IecServerAbort func(unsafe.Pointer, uint32) int32
	IecServerRequestStop func(unsafe.Pointer)
	IecServerRunning func(unsafe.Pointer) int32
	IecClientCreate func() unsafe.Pointer
	IecClientSetEdition func(unsafe.Pointer, int32) int32
	IecClientSetEditionName func(unsafe.Pointer, string) int32
	IecClientEdition func(unsafe.Pointer) int32
	IecClientEditionName func(unsafe.Pointer) string
	IecClientEditionHas func(unsafe.Pointer, int32) int32
	IecClientDestroy func(unsafe.Pointer)
	IecClientConnect func(unsafe.Pointer, string, uint16, int32) int32
	IecClientConnectTls func(unsafe.Pointer, string, uint16, int32, string) int32
	IecClientSetTls func(unsafe.Pointer, string, string) int32
	IecClientSetAcseCert func(unsafe.Pointer, string, string, string) int32
	IecClientMaxPdu func(unsafe.Pointer) uint32
	IecClientOutstanding func(unsafe.Pointer) uint32
	IecClientLastInvoke func(unsafe.Pointer) uint32
	IecClientPostRead func(unsafe.Pointer, string, string) int32
	IecClientPostWrite func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr) int32
	IecClientWaitMms func(unsafe.Pointer, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientSetNonblock func(unsafe.Pointer, int32) int32
	IecClientNonblock func(unsafe.Pointer) int32
	IecClientPoll func(unsafe.Pointer, int32) int32
	IecClientCancelInvoke func(unsafe.Pointer, uint32) int32
	IecClientReadN func(unsafe.Pointer, string, unsafe.Pointer, int32, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientWriteN func(unsafe.Pointer, string, unsafe.Pointer, int32, unsafe.Pointer, uintptr) int32
	IecClientReadAlt func(unsafe.Pointer, string, string, int32, string, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientWriteAlt func(unsafe.Pointer, string, string, int32, string, unsafe.Pointer, uintptr) int32
	IecClientReadReport func(unsafe.Pointer, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientParseReport func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientClose func(unsafe.Pointer)
	IecClientReadBool func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteBool func(unsafe.Pointer, string, string, int32) int32
	IecClientReadFloat func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteFloat func(unsafe.Pointer, string, string, float32) int32
	IecClientReadDouble func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteDouble func(unsafe.Pointer, string, string, float64) int32
	IecClientReadUint func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteUint func(unsafe.Pointer, string, string, uint32) int32
	IecClientReadUint64 func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteUint64 func(unsafe.Pointer, string, string, uint64) int32
	IecClientReadUint128 func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteUint128 func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientReadInt func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteInt func(unsafe.Pointer, string, string, int32) int32
	IecClientReadInt64 func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteInt64 func(unsafe.Pointer, string, string, int64) int32
	IecClientReadInt128 func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteInt128 func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteControl func(unsafe.Pointer, string, string, int32, uint32, int32, int32) int32
	IecClientSelect func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr) int32
	IecClientSelectWithValue func(unsafe.Pointer, string, string, int32, uint32, int32, int32) int32
	IecClientOperate func(unsafe.Pointer, string, string, int32, uint32, int32, int32) int32
	IecClientControlCancel func(unsafe.Pointer, string, string, int32, uint32, int32, int32) int32
	IecClientWriteControlCmd func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteControlTm func(unsafe.Pointer, string, string, int32, uint32, int32, int32, unsafe.Pointer) int32
	IecClientTimeOperate func(unsafe.Pointer, string, string, int32, uint32, int32, int32, unsafe.Pointer) int32
	IecClientControlNote func(unsafe.Pointer, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecParseControlNote func(unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientParseControlNote func(unsafe.Pointer, unsafe.Pointer) int32
	IecClientReadBitstr func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteBitstr func(unsafe.Pointer, string, string, uint32, int32) int32
	IecClientReadBitstrBytes func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientWriteBitstrBytes func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
	IecClientReadVis func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr) int32
	IecClientWriteVis func(unsafe.Pointer, string, string, string) int32
	IecClientSetVisCap func(unsafe.Pointer, string, string, int32) int32
	IecClientVisCap func(unsafe.Pointer, string, string) int32
	IecClientReadUtf8 func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr) int32
	IecClientWriteUtf8 func(unsafe.Pointer, string, string, string) int32
	IecClientWriteOctets func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr) int32
	IecClientReadOctets func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientReadUtc func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientWriteUtc func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientNameCount func(unsafe.Pointer, string) int32
	IecClientNames func(unsafe.Pointer, string, unsafe.Pointer, uintptr) int32
	IecClientNamesOf func(unsafe.Pointer, string, int32, unsafe.Pointer, uintptr) int32
	IecClientDirectory func(unsafe.Pointer, int32, unsafe.Pointer, uintptr) int32
	IecClientServerDir func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecClientIdentify func(unsafe.Pointer, unsafe.Pointer, uintptr, unsafe.Pointer, uintptr, unsafe.Pointer, uintptr) int32
	IecClientStatus func(unsafe.Pointer, unsafe.Pointer, unsafe.Pointer) int32
	IecClientDataDef func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr) int32
	IecClientDataDefText func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr) int32
	IecClientDatasetNames func(unsafe.Pointer, string, unsafe.Pointer, uintptr) int32
	IecClientReadDataset func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientDatasetDir func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr) int32
	IecClientCreateDataset func(unsafe.Pointer, string, string, unsafe.Pointer, int32) int32
	IecClientWriteDataset func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr) int32
	IecClientDeleteDataset func(unsafe.Pointer, string, string) int32
	IecClientFileOpen func(unsafe.Pointer, string, unsafe.Pointer, unsafe.Pointer) int32
	IecClientFileRead func(unsafe.Pointer, int32, unsafe.Pointer, uintptr, unsafe.Pointer, unsafe.Pointer) int32
	IecClientFileClose func(unsafe.Pointer, int32) int32
	IecClientFileDelete func(unsafe.Pointer, string) int32
	IecClientFileRename func(unsafe.Pointer, string, string) int32
	IecClientFileDir func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecClientFileAttr func(unsafe.Pointer, string, unsafe.Pointer, unsafe.Pointer) int32
	IecClientFileObtain func(unsafe.Pointer, string, string) int32
	IecClientFileAdd func(unsafe.Pointer, string, unsafe.Pointer, uintptr) int32
	IecClientSetFileChunk func(unsafe.Pointer, uintptr) int32
	IecClientFileChunk    func(unsafe.Pointer) uintptr
	IecClientFileGet func(unsafe.Pointer, string, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientGetRcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientGetGocb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientGetSvcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientGetSgcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientSgSelectActive func(unsafe.Pointer, string, string, uint32) int32
	IecClientSgSelectEdit func(unsafe.Pointer, string, string, uint32) int32
	IecClientSgConfirm func(unsafe.Pointer, string, string) int32
	IecClientGetLcb func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientCbEnable func(unsafe.Pointer, string, string, int32) int32
	IecClientCbEnabled func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientReportGi func(unsafe.Pointer, string, string) int32
	IecClientReportPurge func(unsafe.Pointer, string, string) int32
	IecClientReportSync func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientReportOptflds func(unsafe.Pointer, string, string, uint32) int32
	IecClientReportTrgops func(unsafe.Pointer, string, string, uint32) int32
	IecClientReportBuftm func(unsafe.Pointer, string, string, uint32) int32
	IecClientReportIntgpd func(unsafe.Pointer, string, string, uint32) int32
	IecClientReportRptid func(unsafe.Pointer, string, string, string) int32
	IecClientReportDatset func(unsafe.Pointer, string, string, string) int32
	IecClientGocbMintime func(unsafe.Pointer, string, string, uint32) int32
	IecClientGocbMaxtime func(unsafe.Pointer, string, string, uint32) int32
	IecClientGocbGoid func(unsafe.Pointer, string, string, string) int32
	IecClientGocbDatset func(unsafe.Pointer, string, string, string) int32
	IecClientGocbFixed func(unsafe.Pointer, string, string, int32) int32
	IecClientSvcbSmprate func(unsafe.Pointer, string, string, uint32) int32
	IecClientSvcbSvid func(unsafe.Pointer, string, string, string) int32
	IecClientSvcbSmpmod func(unsafe.Pointer, string, string, uint32) int32
	IecClientSvcbSmpsynch func(unsafe.Pointer, string, string, uint32) int32
	IecClientSvcbNoasdu func(unsafe.Pointer, string, string, uint32) int32
	IecClientSvcbOptflds func(unsafe.Pointer, string, string, uint32) int32
	IecClientSvcbFixed func(unsafe.Pointer, string, string, int32) int32
	IecClientSvcbDatset func(unsafe.Pointer, string, string, string) int32
	IecClientLcbTrgops func(unsafe.Pointer, string, string, uint32) int32
	IecClientLcbIntgpd func(unsafe.Pointer, string, string, uint32) int32
	IecClientLcbBuftm func(unsafe.Pointer, string, string, uint32) int32
	IecClientLcbDatset func(unsafe.Pointer, string, string, string) int32
	IecClientLcbLogref func(unsafe.Pointer, string, string, string) int32
	IecClientLcbOptflds func(unsafe.Pointer, string, string, uint32) int32
	IecClientCbReserve func(unsafe.Pointer, string, string, int32) int32
	IecClientCbReserved func(unsafe.Pointer, string, string, unsafe.Pointer) int32
	IecClientReadPhyaddr func(unsafe.Pointer, string, string, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer) int32
	IecClientWritePhyaddr func(unsafe.Pointer, string, string, unsafe.Pointer, uint8, uint16, uint16) int32
	IecClientLogRead func(unsafe.Pointer, string, unsafe.Pointer, uintptr) int32
	IecClientLogVars func(unsafe.Pointer, string, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientLogAfter func(unsafe.Pointer, string, unsafe.Pointer, uintptr, unsafe.Pointer, uintptr) int32
	IecClientLogClear func(unsafe.Pointer, string) int32
	IecClientLogStatus func(unsafe.Pointer, string, unsafe.Pointer) int32
	IecClientLogNames func(unsafe.Pointer, unsafe.Pointer, uintptr) int32
	IecClientLnDir func(unsafe.Pointer, string, unsafe.Pointer, uintptr) int32
	IecClientLnObjects func(unsafe.Pointer, string, string, int32, unsafe.Pointer, uintptr) int32
	IecClientDataDir func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr) int32
	IecClientReadAll func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientAllCb func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr) int32
	IecClientAllCbValues func(unsafe.Pointer, string, string, unsafe.Pointer, uintptr, unsafe.Pointer) int32
	IecClientLogByTime func(unsafe.Pointer, string, uint32, uint32, unsafe.Pointer, uintptr) int32
	IecClientDsRef func(unsafe.Pointer, string, string, int32, unsafe.Pointer, uintptr) int32
	IecClientDsElement func(unsafe.Pointer, string, string, string, unsafe.Pointer) int32
	IecClientGooseRef func(unsafe.Pointer, string, string, int32, unsafe.Pointer, uintptr) int32
	IecClientGooseElement func(unsafe.Pointer, string, string, string, unsafe.Pointer) int32
	IecClientSvRef func(unsafe.Pointer, string, string, int32, unsafe.Pointer, uintptr) int32
	IecClientSvElement func(unsafe.Pointer, string, string, string, unsafe.Pointer) int32
	IecClientCancel func(unsafe.Pointer) int32
	IecClientAbort func(unsafe.Pointer) int32
	IecClientRelease func(unsafe.Pointer) int32
	IecClientLastError func(unsafe.Pointer) string
	IecEthApdu func(unsafe.Pointer, uintptr, unsafe.Pointer, unsafe.Pointer, int32, uint8, uint16, uint16, uint16, unsafe.Pointer, uintptr, int32) uintptr
	IecEthApduQinq func(unsafe.Pointer, uintptr, unsafe.Pointer, unsafe.Pointer, int32, uint8, uint16, uint16, uint16, uint16, unsafe.Pointer, uintptr, int32) uintptr
	IecEthFind func(unsafe.Pointer, uintptr, uint16, unsafe.Pointer) int32
	IecEthApduBody func(unsafe.Pointer, uintptr, uint16, unsafe.Pointer, unsafe.Pointer) int32
	IecEth92hdr func(unsafe.Pointer, uintptr, uint16, unsafe.Pointer, unsafe.Pointer) int32
	IecEthVlans func(unsafe.Pointer, uintptr, unsafe.Pointer, unsafe.Pointer, unsafe.Pointer) int32
	IecEthTci func(unsafe.Pointer, uintptr, unsafe.Pointer, unsafe.Pointer) int32
	IecEthMacs func(unsafe.Pointer, uintptr, unsafe.Pointer, unsafe.Pointer) int32
	IecParseMac func(string, unsafe.Pointer) int32
	IecParseAppid func(string, unsafe.Pointer) int32
	IecEditionName func(int32) string
	IecEditionNs func(int32) string
	IecEditionFromName func(string) int32
	IecEditionFromScl func(string, string, string) int32
	IecEditionAllows func(int32, int32) int32
	IecEditionHas func(int32, int32) int32
	IecEditionFeatName func(int32) string
	IecEditionFeatures func(int32) string
	IecEditionLatest func() int32
	IecEditionCount func() int32
	IecEditionAt func(int32) int32
	IecEditionNames func() string
	IecEditionBackwardOk func() int32
	IecEditionMmsSuperset func(int32, int32) int32
	IecEditionWireCompat func(int32, int32) int32
)

func sharedName() string {
	switch runtime.GOOS {
	case "windows":
		return "libiec61850.dll"
	case "darwin":
		return "libiec61850.dylib"
	default:
		return "libiec61850.so"
	}
}

/* 加载动态库并绑定全部公开接口。 */
func Load() error {
	return lib()
}

func lib() error {
	if loaded || loadErr != nil {
		return loadErr
	}
	name := sharedName()
	candidates := []string{}
	if env := os.Getenv("IEC61850_LIB"); env != "" {
		candidates = append(candidates, env)
	}
	if _, file, _, ok := runtime.Caller(0); ok {
		candidates = append(candidates, filepath.Join(filepath.Dir(file), "..", "..", "build", "bin", name))
	}
	candidates = append(candidates, name)
	var handle uintptr
	var err error
	for _, path := range candidates {
		handle, err = openLibrary(path)
		if err == nil {
			break
		}
	}
	if err != nil {
		loadErr = err
		return err
	}
	// 返回库版本静态字符串，不要释放
	purego.RegisterLibFunc(&fnVersion, handle, "iec_version")
	// 把 IEC_ERR_* 译成短句
	purego.RegisterLibFunc(&fnStrerror, handle, "iec_strerror")
	// 创建空模型，失败返回空
	purego.RegisterLibFunc(&fnModelCreate, handle, "iec_model_create")
	// 释放模型以及它拥有的报告缓冲、日志和文件副本
	purego.RegisterLibFunc(&fnModelDestroy, handle, "iec_model_destroy")
	// 从 SCL 文件装入模型
	purego.RegisterLibFunc(&fnLoadFile, handle, "iec_model_load_file")
	purego.RegisterLibFunc(&fnLoadFileIed, handle, "iec_model_load_file_ied")
	purego.RegisterLibFunc(&fnSetStatus, handle, "iec_model_set_status")
	// 逻辑设备个数（MMS 域名个数）
	purego.RegisterLibFunc(&fnDomainCount, handle, "iec_model_domain_count")
	// 第 index 个 MMS 域名，从 0 起
	purego.RegisterLibFunc(&fnDomainName, handle, "iec_model_domain_name")
	// 指定逻辑设备下的逻辑节点个数
	purego.RegisterLibFunc(&fnLnCount, handle, "iec_model_ln_count")
	// 第 index 个逻辑节点，从 0 起
	purego.RegisterLibFunc(&fnLnAt, handle, "iec_model_ln_at")
	// 指定逻辑设备下的数据集个数
	purego.RegisterLibFunc(&fnDatasetCount, handle, "iec_model_dataset_count")
	// 第 index 个数据集 MMS 名 LN$name
	purego.RegisterLibFunc(&fnDatasetItem, handle, "iec_model_dataset_item")
	// 数据集成员个数
	purego.RegisterLibFunc(&fnDatasetMemberCount, handle, "iec_model_dataset_member_count")
	// 第 index 个数据集成员节点
	purego.RegisterLibFunc(&fnDatasetMemberAt, handle, "iec_model_dataset_member_at")
	// 非 0 表示 CreateDataSet 建的可删数据集
	purego.RegisterLibFunc(&fnDatasetDynamic, handle, "iec_model_dataset_dynamic")
	purego.RegisterLibFunc(&fnDatasetCreate, handle, "iec_model_dataset_create")
	purego.RegisterLibFunc(&fnDatasetDelete, handle, "iec_model_dataset_delete")
	purego.RegisterLibFunc(&fnDatasetModify, handle, "iec_model_dataset_modify")
	purego.RegisterLibFunc(&fnDatasetRead, handle, "iec_model_dataset_read")
	purego.RegisterLibFunc(&fnDatasetWrite, handle, "iec_model_dataset_write")
	purego.RegisterLibFunc(&fnModelNames, handle, "iec_model_names")
	purego.RegisterLibFunc(&fnServerDir, handle, "iec_model_server_dir")
	purego.RegisterLibFunc(&fnLnDir, handle, "iec_model_ln_dir")
	purego.RegisterLibFunc(&fnLnObjects, handle, "iec_model_ln_objects")
	purego.RegisterLibFunc(&fnDatasetDir, handle, "iec_model_dataset_dir")
	purego.RegisterLibFunc(&fnDataDir, handle, "iec_model_data_dir")
	purego.RegisterLibFunc(&fnDataDef, handle, "iec_model_data_def")
	purego.RegisterLibFunc(&fnDataDefText, handle, "iec_model_data_def_text")
	purego.RegisterLibFunc(&fnDataRead, handle, "iec_model_data_read")
	purego.RegisterLibFunc(&fnDataWrite, handle, "iec_model_data_write")
	purego.RegisterLibFunc(&fnReadAll, handle, "iec_model_read_all")
	purego.RegisterLibFunc(&fnAllCb, handle, "iec_model_all_cb")
	purego.RegisterLibFunc(&fnAllCbValues, handle, "iec_model_all_cb_values")
	purego.RegisterLibFunc(&fnControlCount, handle, "iec_control_count")
	purego.RegisterLibFunc(&fnControlRef, handle, "iec_control_ref")
	purego.RegisterLibFunc(&fnControlSelected, handle, "iec_control_selected")
	purego.RegisterLibFunc(&fnControlRemainMs, handle, "iec_control_remain_ms")
	purego.RegisterLibFunc(&fnControlTimed, handle, "iec_control_timed")
	purego.RegisterLibFunc(&fnControlOperTm, handle, "iec_control_oper_tm")
	purego.RegisterLibFunc(&fnControlTimedRemainS, handle, "iec_control_timed_remain_s")
	purego.RegisterLibFunc(&fnControlModel, handle, "iec_control_model")
	purego.RegisterLibFunc(&fnNodeSubOn, handle, "iec_node_sub_on")
	purego.RegisterLibFunc(&fnNodeSubQuality, handle, "iec_node_sub_quality")
	purego.RegisterLibFunc(&fnSetUtf8, handle, "iec_node_set_utf8")
	purego.RegisterLibFunc(&fnGetUtf8, handle, "iec_node_get_utf8")
	purego.RegisterLibFunc(&fnSetBtime, handle, "iec_node_set_btime")
	purego.RegisterLibFunc(&fnGetBtime, handle, "iec_node_get_btime")
	purego.RegisterLibFunc(&fnIdentify, handle, "iec_model_identify")
	purego.RegisterLibFunc(&fnStatus, handle, "iec_model_status")
	purego.RegisterLibFunc(&fnDsRef, handle, "iec_model_ds_ref")
	purego.RegisterLibFunc(&fnDsElement, handle, "iec_model_ds_element")
	purego.RegisterLibFunc(&fnGooseRef, handle, "iec_goose_ref")
	purego.RegisterLibFunc(&fnGooseElement, handle, "iec_goose_element")
	purego.RegisterLibFunc(&fnSvRef, handle, "iec_sv_ref")
	purego.RegisterLibFunc(&fnSvElement, handle, "iec_sv_element")
	purego.RegisterLibFunc(&fnLogStatus, handle, "iec_log_status")
	// 按 ref（domain/LN.DO.DA）查找节点
	purego.RegisterLibFunc(&fnFind, handle, "iec_model_find")
	// 写布尔叶子；种类不符返回 IEC_ERR_TYPE
	purego.RegisterLibFunc(&fnSetBool, handle, "iec_node_set_bool")
	// 读布尔叶子到 value
	purego.RegisterLibFunc(&fnGetBool, handle, "iec_node_get_bool")
	// 模型里报告控制块实例个数
	purego.RegisterLibFunc(&fnReportCount, handle, "iec_report_count")
	// 第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name
	purego.RegisterLibFunc(&fnReportItem, handle, "iec_report_item")
	// 第 index 个报告实例的 DatSet
	purego.RegisterLibFunc(&fnReportDatset, handle, "iec_report_datset")
	// 第 index 个报告实例的 ConfRev
	purego.RegisterLibFunc(&fnReportConfRev, handle, "iec_report_conf_rev")
	// 第 index 个报告实例是否已使能
	purego.RegisterLibFunc(&fnReportEnabled, handle, "iec_report_enabled")
	purego.RegisterLibFunc(&fnReportInfo, handle, "iec_report_info")
	purego.RegisterLibFunc(&fnReportSetOptflds, handle, "iec_report_set_optflds")
	purego.RegisterLibFunc(&fnReportSetTrgops, handle, "iec_report_set_trgops")
	purego.RegisterLibFunc(&fnReportSetBuftm, handle, "iec_report_set_buftm")
	purego.RegisterLibFunc(&fnReportSetIntgpd, handle, "iec_report_set_intgpd")
	purego.RegisterLibFunc(&fnReportSetRptid, handle, "iec_report_set_rptid")
	purego.RegisterLibFunc(&fnReportSetDatset, handle, "iec_report_set_datset")
	purego.RegisterLibFunc(&fnReportReserve, handle, "iec_report_reserve")
	purego.RegisterLibFunc(&fnReportReserved, handle, "iec_report_reserved")
	// 模型里 GOOSE 控制块个数
	purego.RegisterLibFunc(&fnGooseCount, handle, "iec_goose_count")
	// 第 index 个 GoCB 的 GoID
	purego.RegisterLibFunc(&fnGooseId, handle, "iec_goose_id")
	// 第 index 个 GoCB 的 MMS 名 LN$GO$name
	purego.RegisterLibFunc(&fnGooseItem, handle, "iec_goose_item")
	// 第 index 个 GoCB 的 DatSet
	purego.RegisterLibFunc(&fnGooseDatset, handle, "iec_goose_datset")
	// 第 index 个 GoCB 的 ConfRev
	purego.RegisterLibFunc(&fnGooseConfRev, handle, "iec_goose_conf_rev")
	// 第 index 个 GoCB 是否正在发布
	purego.RegisterLibFunc(&fnGooseEnabled, handle, "iec_goose_enabled")
	purego.RegisterLibFunc(&fnGooseStNum, handle, "iec_goose_st_num")
	purego.RegisterLibFunc(&fnGooseSqNum, handle, "iec_goose_sq_num")
	purego.RegisterLibFunc(&fnGooseInfo, handle, "iec_goose_info")
	purego.RegisterLibFunc(&fnGooseSetMinMs, handle, "iec_goose_set_min_ms")
	purego.RegisterLibFunc(&fnGooseSetMaxMs, handle, "iec_goose_set_max_ms")
	purego.RegisterLibFunc(&fnGooseSetId, handle, "iec_goose_set_id")
	purego.RegisterLibFunc(&fnGooseSetDatset, handle, "iec_goose_set_datset")
	// 模型里采样值控制块个数
	purego.RegisterLibFunc(&fnSvCount, handle, "iec_sv_count")
	// 第 index 个 SvCB 的 svID
	purego.RegisterLibFunc(&fnSvId, handle, "iec_sv_id")
	// 第 index 个 SvCB 的 MMS 名
	purego.RegisterLibFunc(&fnSvItem, handle, "iec_sv_item")
	// 第 index 个 SvCB 的 DatSet
	purego.RegisterLibFunc(&fnSvDatset, handle, "iec_sv_datset")
	// 第 index 个 SvCB 的 ConfRev
	purego.RegisterLibFunc(&fnSvConfRev, handle, "iec_sv_conf_rev")
	// 第 index 个 SvCB 是否正在发布
	purego.RegisterLibFunc(&fnSvEnabled, handle, "iec_sv_enabled")
	purego.RegisterLibFunc(&fnSvSmpCnt, handle, "iec_sv_smp_cnt")
	// 第 index 个 SvCB 的 SmpRate
	purego.RegisterLibFunc(&fnSvSmpRate, handle, "iec_sv_smp_rate")
	// 第 index 个 SvCB 的 SmpMod
	purego.RegisterLibFunc(&fnSvSmpMod, handle, "iec_sv_smp_mod")
	// 第 index 个 SvCB 的 noASDU
	purego.RegisterLibFunc(&fnSvNoasdu, handle, "iec_sv_noasdu")
	purego.RegisterLibFunc(&fnSvInfo, handle, "iec_sv_info")
	purego.RegisterLibFunc(&fnSvSetSmpRate, handle, "iec_sv_set_smp_rate")
	purego.RegisterLibFunc(&fnSvSetId, handle, "iec_sv_set_id")
	purego.RegisterLibFunc(&fnSvSetSmpMod, handle, "iec_sv_set_smp_mod")
	purego.RegisterLibFunc(&fnSvSetSmpSynch, handle, "iec_sv_set_smp_synch")
	purego.RegisterLibFunc(&fnSvSetDatset, handle, "iec_sv_set_datset")
	purego.RegisterLibFunc(&fnSvReserve, handle, "iec_sv_reserve")
	purego.RegisterLibFunc(&fnSvReserved, handle, "iec_sv_reserved")
	// 模型里日志控制块个数
	purego.RegisterLibFunc(&fnLcbCount, handle, "iec_lcb_count")
	// 第 index 个 LCB 的 LogRef（SCL logName）
	purego.RegisterLibFunc(&fnLcbId, handle, "iec_lcb_id")
	// 第 index 个 LCB 的 MMS 名 LN$LG$name
	purego.RegisterLibFunc(&fnLcbItem, handle, "iec_lcb_item")
	// 第 index 个 LCB 的 DatSet
	purego.RegisterLibFunc(&fnLcbDatset, handle, "iec_lcb_datset")
	// 第 index 个 LCB 是否记日志
	purego.RegisterLibFunc(&fnLcbEnabled, handle, "iec_lcb_enabled")
	// 装置侧打开或关闭日志记录
	purego.RegisterLibFunc(&fnLcbEnable, handle, "iec_lcb_enable")
	purego.RegisterLibFunc(&fnLcbInfo, handle, "iec_lcb_info")
	purego.RegisterLibFunc(&fnLcbSetTrgops, handle, "iec_lcb_set_trgops")
	purego.RegisterLibFunc(&fnLcbSetIntgpd, handle, "iec_lcb_set_intgpd")
	purego.RegisterLibFunc(&fnLcbSetBuftm, handle, "iec_lcb_set_buftm")
	purego.RegisterLibFunc(&fnLcbSetDatset, handle, "iec_lcb_set_datset")
	purego.RegisterLibFunc(&fnLcbSetLogref, handle, "iec_lcb_set_logref")
	purego.RegisterLibFunc(&fnLcbSetOptflds, handle, "iec_lcb_set_optflds")
	purego.RegisterLibFunc(&fnLogWrite, handle, "iec_log_write")
	purego.RegisterLibFunc(&fnLogCount, handle, "iec_log_count")
	purego.RegisterLibFunc(&fnLogRead, handle, "iec_log_read")
	purego.RegisterLibFunc(&fnLogAfter, handle, "iec_log_after")
	purego.RegisterLibFunc(&fnLogByTime, handle, "iec_log_by_time")
	purego.RegisterLibFunc(&fnLogClear, handle, "iec_log_clear")
	purego.RegisterLibFunc(&fnLogNames, handle, "iec_log_names")
	purego.RegisterLibFunc(&fnFileCount, handle, "iec_file_count")
	purego.RegisterLibFunc(&fnFileName, handle, "iec_file_name")
	purego.RegisterLibFunc(&fnFileDir, handle, "iec_file_dir")
	purego.RegisterLibFunc(&fnFileAttr, handle, "iec_file_attr")
	purego.RegisterLibFunc(&fnFileObtain, handle, "iec_file_obtain")
	purego.RegisterLibFunc(&fnSetFileChunk, handle, "iec_model_set_file_chunk")
	purego.RegisterLibFunc(&fnFileChunk, handle, "iec_model_file_chunk")
	purego.RegisterLibFunc(&fnSetObtainQueue, handle, "iec_model_set_obtain_queue")
	purego.RegisterLibFunc(&fnObtainQueue, handle, "iec_model_obtain_queue")
	purego.RegisterLibFunc(&fnSgcbInfo, handle, "iec_sgcb_info")
	// 绑定其余公开 C 接口。
	// 安装日志挂钩。fn 为 NULL 表示库不再上报。user 原样传给 fn。
	purego.RegisterLibFunc(&IecSetLogHook, handle, "iec_set_log_hook")
	// 只上报 level 小于等于该值的记录。缺省 IEC_LOG_INFO。GOOSE/SV 热路径只用 ERROR。
	purego.RegisterLibFunc(&IecSetLogLevel, handle, "iec_set_log_level")
	// 当前日志上报上限。
	purego.RegisterLibFunc(&IecLogLevel, handle, "iec_log_level")
	// 把日志级别数值译成短名。
	purego.RegisterLibFunc(&IecLogLevelName, handle, "iec_log_level_name")
	// 本库实现的 8-1 通讯剖面（IPv4/IPv6 MMS、TLS、GOOSE、SV）。静态串，不要释放。
	purego.RegisterLibFunc(&IecCommProfiles, handle, "iec_comm_profiles")
	// 功能约束两字母名，如 ST。未知返回空串。
	purego.RegisterLibFunc(&IecFcName, handle, "iec_fc_name")
	// 数据种类短名，如 bool。未知返回空串。
	purego.RegisterLibFunc(&IecKindName, handle, "iec_kind_name")
	// 上线自检：版本表、短名解析、关键能力位。失败返回负数。
	purego.RegisterLibFunc(&IecCommReady, handle, "iec_comm_ready")
	// 把当前 UTC 写入 utc[8]。布局见 iec_time_from_unix。
	purego.RegisterLibFunc(&IecTimeNow, handle, "iec_time_now")
	// 由 Unix 秒 seconds、微秒 usec 组装 8 字节 UTC。not_sync 非 0 时置时钟未同步位。
	purego.RegisterLibFunc(&IecTimeFromUnix, handle, "iec_time_from_unix")
	// 从 8 字节 UTC 取出 Unix 秒。utc 可空，返回 0。分数和品质忽略。
	purego.RegisterLibFunc(&IecTimeToUnix, handle, "iec_time_to_unix")
	// 写 UTC 第 8 字节时间品质：闰秒已知、时钟故障、未同步、精度（0–24 有效位，31 未规定）。
	purego.RegisterLibFunc(&IecTimeSetQuality, handle, "iec_time_set_quality")
	// 读时间精度（低 5 位）。utc 可空，返回 31。
	purego.RegisterLibFunc(&IecTimeAccuracy, handle, "iec_time_accuracy")
	// 时钟未同步位。
	purego.RegisterLibFunc(&IecTimeNotSync, handle, "iec_time_not_sync")
	// 单调毫秒，用于超时和重传，会回绕。
	purego.RegisterLibFunc(&IecMonoMs, handle, "iec_mono_ms")
	// 从内存中的 SCL 文本装入模型。
	purego.RegisterLibFunc(&IecModelLoadMemory, handle, "iec_model_load_memory")
	// 从内存 SCL 装入指定 IED 和 AccessPoint。ied/ap 空表示第一个。 同一模型已经装过返回 IEC_ERR_STATE。装入失败时模型恢复为空。
	purego.RegisterLibFunc(&IecModelLoadMemoryIed, handle, "iec_model_load_memory_ied")
	// 列出 SCL 文本里全部 IED 名，每行一个。buf 装不下返回 IEC_ERR_ARG。SCL 正文必须是合法 UTF-8，且不能夹 0。
	purego.RegisterLibFunc(&IecSclIedNames, handle, "iec_scl_ied_names")
	// 列出某个 IED 的 AccessPoint 名。ied 空表示第一个 IED。找不到 IED 返回 IEC_ERR_NOT_FOUND。
	purego.RegisterLibFunc(&IecSclApNames, handle, "iec_scl_ap_names")
	// 从 SCL 文件列出 IED 名。
	purego.RegisterLibFunc(&IecSclIedNamesFile, handle, "iec_scl_ied_names_file")
	// 从 SCL 文件列出 AccessPoint 名。
	purego.RegisterLibFunc(&IecSclApNamesFile, handle, "iec_scl_ap_names_file")
	// 按 MMS 对象名查找。item 形如 LN$FC$DO$DA；fc 写出功能约束，可空。找不到 IEC_ERR_NOT_FOUND。
	purego.RegisterLibFunc(&IecModelLookupMms, handle, "iec_model_lookup_mms")
	// SCL 的 IED 名、AccessPoint 名。没装模型时为空串。
	purego.RegisterLibFunc(&IecModelIedName, handle, "iec_model_ied_name")
	// 读 SCL AccessPoint 名。
	purego.RegisterLibFunc(&IecModelApName, handle, "iec_model_ap_name")
	// ConnectedAP Address 的 IPv4。没写过则 dst 为空串。缓冲不够返回 IEC_ERR_ARG，不截断。
	purego.RegisterLibFunc(&IecModelIp, handle, "iec_model_ip")
	// 读 ConnectedAP 的 IP-SUBNET。
	purego.RegisterLibFunc(&IecModelIpSubnet, handle, "iec_model_ip_subnet")
	// 读 ConnectedAP 的 IP-GATEWAY。
	purego.RegisterLibFunc(&IecModelIpGateway, handle, "iec_model_ip_gateway")
	// ConnectedAP Address 的 IPv6。schema 要求 8 组十六进制。没写过则空串。缓冲不够失败。
	purego.RegisterLibFunc(&IecModelIpv6, handle, "iec_model_ipv6")
	// 读 ConnectedAP 的 IPv6-SUBNET。
	purego.RegisterLibFunc(&IecModelIpv6Subnet, handle, "iec_model_ipv6_subnet")
	// 读 ConnectedAP 的 IPv6-GATEWAY。
	purego.RegisterLibFunc(&IecModelIpv6Gateway, handle, "iec_model_ipv6_gateway")
	// SCL 的 MMS-Port 或 IP-TCP-PORT。没写过返回 102。
	purego.RegisterLibFunc(&IecModelMmsPort, handle, "iec_model_mms_port")
	// Server timeout 秒。没装 Server 时返回 0，表示不按 SCL 断开空闲关联。
	purego.RegisterLibFunc(&IecModelServerTimeout, handle, "iec_model_server_timeout")
	// Server Authentication 位，见 IEC_AUTH_*。没装 Authentication 时为 0。
	purego.RegisterLibFunc(&IecModelAuth, handle, "iec_model_auth")
	// SCL Services 能力位，见 IEC_SVC_*。文件没写 Services 时返回 IEC_SVC_ALL。
	purego.RegisterLibFunc(&IecModelServices, handle, "iec_model_services")
	// ValueHandling setToRO。没写时返回 0。为 true 时允许写 valKind=RO。
	purego.RegisterLibFunc(&IecModelSetToRo, handle, "iec_model_set_to_ro")
	// DynAssociation max。没写时返回 0xffffffff。
	purego.RegisterLibFunc(&IecModelAssocMax, handle, "iec_model_assoc_max")
	// ConfDataSet max。没写 Services 或没写 ConfDataSet 时返回 0xffffffff。
	purego.RegisterLibFunc(&IecModelConfDsMax, handle, "iec_model_conf_ds_max")
	// ConfDataSet maxAttributes。没写该属性时返回 0xffffffff。
	purego.RegisterLibFunc(&IecModelConfDsAttr, handle, "iec_model_conf_ds_attr")
	// DynDataSet max。没写 DynDataSet 时返回 0xffffffff；CreateDataSet 仍按 256 封顶。
	purego.RegisterLibFunc(&IecModelDynDsMax, handle, "iec_model_dyn_ds_max")
	// DynDataSet maxAttributes。没写该属性时返回 0xffffffff；CreateDataSet 仍按 256 封顶。
	purego.RegisterLibFunc(&IecModelDynDsAttr, handle, "iec_model_dyn_ds_attr")
	// 读 ConfDataSet modify。没写 Services 时为 1。
	purego.RegisterLibFunc(&IecModelConfDsModify, handle, "iec_model_conf_ds_modify")
	// ConfReportControl / ConfLogControl / GOOSE / SMVsc 的 max。未声明时为 0xffffffff。
	purego.RegisterLibFunc(&IecModelRptMax, handle, "iec_model_rpt_max")
	// ConfReportControl maxBuf：BRCB 实例上限。没写时返回 0xffffffff。缓冲槽按 1024 条分配。
	purego.RegisterLibFunc(&IecModelRptMaxBuf, handle, "iec_model_rpt_max_buf")
	// ConfReportControl bufConf。没写时返回 0。
	purego.RegisterLibFunc(&IecModelRptBufConf, handle, "iec_model_rpt_buf_conf")
	// SMVsc deliveryConf。没写时返回 0。
	purego.RegisterLibFunc(&IecModelSvDeliveryConf, handle, "iec_model_sv_delivery_conf")
	// ConfSG resvTms。没写时返回 0。
	purego.RegisterLibFunc(&IecModelSgConfResv, handle, "iec_model_sg_conf_resv")
	// CommProt ipv6。没写 CommProt 时返回 0。
	purego.RegisterLibFunc(&IecModelCommIpv6, handle, "iec_model_comm_ipv6")
	// FileHandling ftp / ftps。没写时返回 0。本库不实现 FTP，只记下声明。
	purego.RegisterLibFunc(&IecModelFileFtp, handle, "iec_model_file_ftp")
	// 读 FileHandling ftps。
	purego.RegisterLibFunc(&IecModelFileFtps, handle, "iec_model_file_ftps")
	// 读 ClientServices 能力位。
	purego.RegisterLibFunc(&IecModelClientServices, handle, "iec_model_client_services")
	// ClientServices maxAttributes / maxReports / maxGOOSE / maxSMV。没写时返回 0xffffffff。
	purego.RegisterLibFunc(&IecModelClientMaxAttr, handle, "iec_model_client_max_attr")
	// 读 ClientServices maxReports。
	purego.RegisterLibFunc(&IecModelClientMaxReports, handle, "iec_model_client_max_reports")
	// 读 ClientServices maxGOOSE。
	purego.RegisterLibFunc(&IecModelClientMaxGoose, handle, "iec_model_client_max_goose")
	// 读 ClientServices maxSMV。
	purego.RegisterLibFunc(&IecModelClientMaxSmv, handle, "iec_model_client_max_smv")
	// SupSubscription maxGo / maxSv。没写时返回 0xffffffff。
	purego.RegisterLibFunc(&IecModelSubGooseMax, handle, "iec_model_sub_goose_max")
	// 读 SupSubscription maxSv。
	purego.RegisterLibFunc(&IecModelSubSvMax, handle, "iec_model_sub_sv_max")
	// ConfSigRef max。没写时返回 0xffffffff。
	purego.RegisterLibFunc(&IecModelSigrefMax, handle, "iec_model_sigref_max")
	// RedProt 位，见 IEC_RED_*。没写时返回 0。
	purego.RegisterLibFunc(&IecModelRedProt, handle, "iec_model_red_prot")
	// TimeSyncProt 位，见 IEC_TSYNC_*。没写时返回 0。本库不做 SNTP，只记下声明。
	purego.RegisterLibFunc(&IecModelTimeSync, handle, "iec_model_time_sync")
	// GSESettings / SMVSettings kdaParticipant。没写时返回 0。
	purego.RegisterLibFunc(&IecModelGooseKda, handle, "iec_model_goose_kda")
	// 读 SMVSettings kdaParticipant。
	purego.RegisterLibFunc(&IecModelSvKda, handle, "iec_model_sv_kda")
	// 读 ConfLogControl max。未声明时为 0xffffffff。
	purego.RegisterLibFunc(&IecModelLogMax, handle, "iec_model_log_max")
	// 读 GOOSE max。未声明时为 0xffffffff。
	purego.RegisterLibFunc(&IecModelGooseMax, handle, "iec_model_goose_max")
	// 读 SMVsc max。未声明时为 0xffffffff。
	purego.RegisterLibFunc(&IecModelSvMax, handle, "iec_model_sv_max")
	// Services nameLength。没写 Services 时返回 0，表示不按 nameLength 限制。
	purego.RegisterLibFunc(&IecModelNameLength, handle, "iec_model_name_length")
	// ConfLNs fixPrefix / fixLnInst。没写 ConfLNs 时返回 0。
	purego.RegisterLibFunc(&IecModelConfLnFixPrefix, handle, "iec_model_conf_ln_fix_prefix")
	// 读 ConfLNs fixLnInst。
	purego.RegisterLibFunc(&IecModelConfLnFixInst, handle, "iec_model_conf_ln_fix_inst")
	// SMVSettings samplesPerSec / pdcTimeStamp / synchSrcId。没写 SMVSettings 时返回 0。
	purego.RegisterLibFunc(&IecModelSvSamplesPerSec, handle, "iec_model_sv_samples_per_sec")
	// 读 SMVSettings pdcTimeStamp。
	purego.RegisterLibFunc(&IecModelSvPdcTimestamp, handle, "iec_model_sv_pdc_timestamp")
	// 读 SMVSettings synchSrcId。
	purego.RegisterLibFunc(&IecModelSvSynchSrcId, handle, "iec_model_sv_synch_src_id")
	// SMVSettings 采样率条数。没写时返回 0。
	purego.RegisterLibFunc(&IecModelSvRateCount, handle, "iec_model_sv_rate_count")
	// 第 index 条采样率。kind 写出 0 SmpRate、1 SamplesPerSec、2 SecPerSamples，可空。越界失败。
	purego.RegisterLibFunc(&IecModelSvRateAt, handle, "iec_model_sv_rate_at")
	// SCL *Settings。kind 见 IEC_CBSET_*。返回 IEC_CBSET_DYN/CONF/FIX。 没写对应 Settings 返回 -1，此时 MMS 仍按使能锁定。空模型或 kind 非法返回 -1。
	purego.RegisterLibFunc(&IecModelCbSetting, handle, "iec_model_cb_setting")
	// ConnectedAP 第一条 PhysConn。各缓冲可空；没写过则写出空串。缓冲不够失败，不截断。
	purego.RegisterLibFunc(&IecModelPhysconn, handle, "iec_model_physconn")
	// 第 index 个报告实例的 ClientLN，每行 iedName/ldInst/LN。没写则空串。缓冲不够失败。
	purego.RegisterLibFunc(&IecReportClients, handle, "iec_report_clients")
	// 第 index 个 GoCB / SvCB 的 IEDName，每行一个订阅 IED。没写则空串。同一控制块里名字和 apRef 不能重复。
	purego.RegisterLibFunc(&IecGooseIedNames, handle, "iec_goose_ied_names")
	// 读该 SvCB 的 IEDName，每行一个订阅 IED。
	purego.RegisterLibFunc(&IecSvIedNames, handle, "iec_sv_ied_names")
	// SampledValueControl/IEDName 订阅方个数。
	purego.RegisterLibFunc(&IecSvSubCount, handle, "iec_sv_sub_count")
	// 第 i 个订阅 IED 名。缓冲不够失败，不截断。
	purego.RegisterLibFunc(&IecSvSubAt, handle, "iec_sv_sub_at")
	// 生效的通讯版本，见 IEC_EDITION_*（1=Ed1，2=Ed2，21=Ed2.1，22=Ed2.2=最新）。 装 SCL 时由根元素 version/revision/release 推断；缺 schema 默认最新档；也可事后覆盖。
	purego.RegisterLibFunc(&IecModelSclEdition, handle, "iec_model_scl_edition")
	// 读当前模型通讯档数值。
	purego.RegisterLibFunc(&IecModelEdition, handle, "iec_model_edition")
	// 短名 Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat。不要释放。
	purego.RegisterLibFunc(&IecModelEditionName, handle, "iec_model_edition_name")
	// 按 IEC_EDITION_* 或短名覆盖通讯行为。装模型后仍可改。
	purego.RegisterLibFunc(&IecModelSetEdition, handle, "iec_model_set_edition")
	// 给空模型指定通讯档；装 SCL 后以 SCL 为准。
	purego.RegisterLibFunc(&IecModelSetEditionName, handle, "iec_model_set_edition_name")
	// 当前模型版本档是否具备 feat。compat 视为全开。
	purego.RegisterLibFunc(&IecModelEditionHas, handle, "iec_model_edition_has")
	// SCL 根上的 schema：如 2007 / B / 4。与 Header 文档版本不是一回事。可空串。
	purego.RegisterLibFunc(&IecModelSclNsVersion, handle, "iec_model_scl_ns_version")
	// 读 SCL 根元素 revision。
	purego.RegisterLibFunc(&IecModelSclNsRevision, handle, "iec_model_scl_ns_revision")
	// 读 SCL 根元素 release。
	purego.RegisterLibFunc(&IecModelSclNsRelease, handle, "iec_model_scl_ns_release")
	// Header 文档标识（工程文件版本），不是 SCL schema。可空串。
	purego.RegisterLibFunc(&IecModelSclVersion, handle, "iec_model_scl_version")
	// 读 Header revision。
	purego.RegisterLibFunc(&IecModelSclRevision, handle, "iec_model_scl_revision")
	// 读 Header release。
	purego.RegisterLibFunc(&IecModelSclRelease, handle, "iec_model_scl_release")
	// Header@id。没装 SCL 时为空串。
	purego.RegisterLibFunc(&IecModelHeaderId, handle, "iec_model_header_id")
	// MMS Identify 三字符串。空指针这一项不改。未设置时用 iec61850 / libiec61850 / 库版本。 vendor/mdl/revision 最长 255；超长返回 IEC_ERR_ARG，不截断。
	purego.RegisterLibFunc(&IecModelSetIdentify, handle, "iec_model_set_identify")
	// 数据变化时回调。fn 为 NULL 表示取消；user 原样传给回调。
	purego.RegisterLibFunc(&IecModelSetDataHook, handle, "iec_model_set_data_hook")
	// 读节点短名。
	purego.RegisterLibFunc(&IecNodeName, handle, "iec_node_name")
	// 读节点数据种类。
	purego.RegisterLibFunc(&IecNodeKind, handle, "iec_node_kind")
	// 叶子宽度：整数/无符号为 SCL 位数（8/16/24/32/64），FLOAT64 为 64，位串为位数。空节点 0。
	purego.RegisterLibFunc(&IecNodeBitLen, handle, "iec_node_bit_len")
	// 可见字符串/Unicode 最大字节数（VisString64 为 64，Currency 为 3）。空节点 0。
	purego.RegisterLibFunc(&IecNodeVisMax, handle, "iec_node_vis_max")
	// 八位组最大字节数（Octet64 为 64）。不是八位组或空节点 0。 MAC、EntryID、Octet6 的 MMS 写入必须刚好这个长度。
	purego.RegisterLibFunc(&IecNodeOctetMax, handle, "iec_node_octet_max")
	// 读节点功能约束。
	purego.RegisterLibFunc(&IecNodeFc, handle, "iec_node_fc")
	// 第一个子节点。
	purego.RegisterLibFunc(&IecNodeChild, handle, "iec_node_child")
	// 直接子节点个数。结构、数组、逻辑节点都适用；空节点 0。
	purego.RegisterLibFunc(&IecNodeChildCount, handle, "iec_node_child_count")
	// 第 index 个直接子节点，从 0 起。越界或空返回 NULL。数组元素名为 "0"、"1"…
	purego.RegisterLibFunc(&IecNodeChildAt, handle, "iec_node_child_at")
	// 按短名找直接子节点。只比这一层，不走路经。找不到或参数空返回 NULL。
	purego.RegisterLibFunc(&IecNodeChildNamed, handle, "iec_node_child_named")
	// 下一个兄弟节点。
	purego.RegisterLibFunc(&IecNodeNext, handle, "iec_node_next")
	// 父节点。
	purego.RegisterLibFunc(&IecNodeParent, handle, "iec_node_parent")
	// 拼出 domain/LN.DO.DA，与 iec_model_find 互逆。dst 写出引用；缓冲不够返回 IEC_ERR_ARG。
	purego.RegisterLibFunc(&IecNodeObjRef, handle, "iec_node_obj_ref")
	// 拼出 LN$FC$DO$DA，给 MMS 对象名。缓冲不够或没有功能约束返回 IEC_ERR_ARG。
	purego.RegisterLibFunc(&IecNodeMmsItem, handle, "iec_node_mms_item")
	// 写有符号整数叶子。
	purego.RegisterLibFunc(&IecNodeSetInt, handle, "iec_node_set_int")
	// 读有符号整数叶子。
	purego.RegisterLibFunc(&IecNodeGetInt, handle, "iec_node_get_int")
	// INT64。非 64 位叶子时，值必须落在 int32 范围内。
	purego.RegisterLibFunc(&IecNodeSetInt64, handle, "iec_node_set_int64")
	// 读 64 位有符号整数叶子。
	purego.RegisterLibFunc(&IecNodeGetInt64, handle, "iec_node_get_int64")
	// INT128。be 为 16 字节大端二进制补码。非 128 位叶子返回 IEC_ERR_TYPE。
	purego.RegisterLibFunc(&IecNodeSetInt128, handle, "iec_node_set_int128")
	// 读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE。
	purego.RegisterLibFunc(&IecNodeGetInt128, handle, "iec_node_get_int128")
	// 无符号整数。定值写进当前激活组。
	purego.RegisterLibFunc(&IecNodeSetUint, handle, "iec_node_set_uint")
	// 读无符号整数叶子。
	purego.RegisterLibFunc(&IecNodeGetUint, handle, "iec_node_get_uint")
	// INT64U。非 64 位叶子时，值必须落在 uint32 范围内。
	purego.RegisterLibFunc(&IecNodeSetUint64, handle, "iec_node_set_uint64")
	// 读 64 位无符号整数叶子。
	purego.RegisterLibFunc(&IecNodeGetUint64, handle, "iec_node_get_uint64")
	// INT128U。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。
	purego.RegisterLibFunc(&IecNodeSetUint128, handle, "iec_node_set_uint128")
	// 读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE。
	purego.RegisterLibFunc(&IecNodeGetUint128, handle, "iec_node_get_uint128")
	// 写浮点叶子。
	purego.RegisterLibFunc(&IecNodeSetFloat, handle, "iec_node_set_float")
	// 读浮点叶子。
	purego.RegisterLibFunc(&IecNodeGetFloat, handle, "iec_node_get_float")
	// FLOAT64。非 64 位叶子时按 float 存。
	purego.RegisterLibFunc(&IecNodeSetDouble, handle, "iec_node_set_double")
	// 读 FLOAT64 叶子。
	purego.RegisterLibFunc(&IecNodeGetDouble, handle, "iec_node_get_double")
	// 位串。bit 0 是第一个发出去的位。品质和双点位置用这个接口。
	purego.RegisterLibFunc(&IecNodeSetBitstr, handle, "iec_node_set_bitstr")
	// 读位串叶子。
	purego.RegisterLibFunc(&IecNodeGetBitstr, handle, "iec_node_get_bitstr")
	// 任意长度位串。bytes 的 bit0 在第一字节最高位。最长 8192 位。超过 32 位须用这对接口。
	purego.RegisterLibFunc(&IecNodeSetBitstrBytes, handle, "iec_node_set_bitstr_bytes")
	// 读任意长度位串到字节缓冲。
	purego.RegisterLibFunc(&IecNodeGetBitstrBytes, handle, "iec_node_get_bitstr_bytes")
	// 可见字符串或 Unicode255。text 复制进模型 arena。
	purego.RegisterLibFunc(&IecNodeSetVis, handle, "iec_node_set_vis")
	// 读可见字符串叶子。
	purego.RegisterLibFunc(&IecNodeVis, handle, "iec_node_vis")
	// 八位组叶子（OctetN、orIdent、Owner）。n 是写入字节数；读时 out_n 可空。本地写入不强制 MAC/EntryID/Octet6 定长。
	purego.RegisterLibFunc(&IecNodeSetOctet, handle, "iec_node_set_octet")
	// 读八位组叶子。
	purego.RegisterLibFunc(&IecNodeGetOctet, handle, "iec_node_get_octet")
	// UTC 时间叶子（Timestamp / EntryTime）。内部 8 字节布局同 iec_time_from_unix；EntryTime 上 MMS 用 BinaryTime。
	purego.RegisterLibFunc(&IecNodeSetUtc, handle, "iec_node_set_utc")
	// 读 UTC 或 BinaryTime 叶子。
	purego.RegisterLibFunc(&IecNodeGetUtc, handle, "iec_node_get_utc")
	// 写/读品质。quality 是 13 位；会同步同级名为 q 的位串。
	purego.RegisterLibFunc(&IecNodeSetQuality, handle, "iec_node_set_quality")
	// 读 13 位品质。
	purego.RegisterLibFunc(&IecNodeGetQuality, handle, "iec_node_get_quality")
	// 置或清品质位。mask 如 IEC_Q_TEST；on 非 0 置位，0 清位。
	purego.RegisterLibFunc(&IecNodeSetQbit, handle, "iec_node_set_qbit")
	// 取代。enabled 非 0 时 get_* 返回取代值；quality 写入取代品质。
	purego.RegisterLibFunc(&IecNodeSubstituteBool, handle, "iec_node_substitute_bool")
	// 打开或关闭整数取代。
	purego.RegisterLibFunc(&IecNodeSubstituteInt, handle, "iec_node_substitute_int")
	// 打开或关闭浮点取代。
	purego.RegisterLibFunc(&IecNodeSubstituteFloat, handle, "iec_node_substitute_float")
	// 打开或关闭可见字符串取代。
	purego.RegisterLibFunc(&IecNodeSubstituteVis, handle, "iec_node_substitute_vis")
	// 打开或关闭无符号取代。
	purego.RegisterLibFunc(&IecNodeSubstituteUint, handle, "iec_node_substitute_uint")
	// 用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值。
	purego.RegisterLibFunc(&IecNodeSubstituteUtc, handle, "iec_node_substitute_utc")
	// 用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值。
	purego.RegisterLibFunc(&IecNodeSubstituteInt64, handle, "iec_node_substitute_int64")
	// INT128 取代。be 为 16 字节大端补码。非 128 位叶子返回 IEC_ERR_TYPE。
	purego.RegisterLibFunc(&IecNodeSubstituteInt128, handle, "iec_node_substitute_int128")
	// 用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值。
	purego.RegisterLibFunc(&IecNodeSubstituteUint64, handle, "iec_node_substitute_uint64")
	// INT128U 取代。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。
	purego.RegisterLibFunc(&IecNodeSubstituteUint128, handle, "iec_node_substitute_uint128")
	// 用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值。
	purego.RegisterLibFunc(&IecNodeSubstituteDouble, handle, "iec_node_substitute_double")
	// 用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值。
	purego.RegisterLibFunc(&IecNodeSubstituteOctet, handle, "iec_node_substitute_octet")
	// 用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值。
	purego.RegisterLibFunc(&IecNodeSubstituteBitstr, handle, "iec_node_substitute_bitstr")
	// 任意长度位串取代。bytes 排法同 iec_node_set_bitstr_bytes。
	purego.RegisterLibFunc(&IecNodeSubstituteBitstrBytes, handle, "iec_node_substitute_bitstr_bytes")
	// 用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值。
	purego.RegisterLibFunc(&IecNodeSubstituteUtf8, handle, "iec_node_substitute_utf8")
	// DAI、SDI 或模板 DA/BDA 的 sAddr。没写过返回空串。不要释放。
	purego.RegisterLibFunc(&IecNodeSaddr, handle, "iec_node_saddr")
	// 该节点或其祖先数据对象是否标了 SCL transient。空节点返回 0。
	purego.RegisterLibFunc(&IecNodeTransient, handle, "iec_node_transient")
	// GOOSE/SV 仿真。enable 非 0 后以太网 reserved1 最低位和 GOOSE simulation 为真。
	purego.RegisterLibFunc(&IecModelSetSim, handle, "iec_model_set_sim")
	// 读当前仿真开关（未考虑版本是否允许）。
	purego.RegisterLibFunc(&IecModelSim, handle, "iec_model_sim")
	// Ed2 仿真是否真正生效（版本允许且已打开）。Ed1 恒为 0。
	purego.RegisterLibFunc(&IecModelSimActive, handle, "iec_model_sim_active")
	// Ed2 订阅监视：按 SCL 里已有的 GoCBRef/SvCBRef 填写 St/SimSt/LastStNum/ConfRevNum。
	purego.RegisterLibFunc(&IecWatchRefresh, handle, "iec_watch_refresh")
	// 安装控制挂钩；真正 Operate 时回调 fn。
	purego.RegisterLibFunc(&IecControlSetHandler, handle, "iec_control_set_handler")
	// Select。对象带 stSeld 时置真；取消、超时或 operate-once 执行成功后清假。 SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。
	purego.RegisterLibFunc(&IecControlSelect, handle, "iec_control_select")
	// SelectWithValue：先选择再记下 ctlVal、ctlNum、Test 和 origin。随后 Operate 这些参数必须一致。 orCat 须为 0～8；orIdent 最长 64，超出失败。SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。
	purego.RegisterLibFunc(&IecControlSelectValue, handle, "iec_control_select_value")
	// Operate：执行控制命令并改过程状态。
	purego.RegisterLibFunc(&IecControlOperate, handle, "iec_control_operate")
	// Cancel。SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。
	purego.RegisterLibFunc(&IecControlCancel, handle, "iec_control_cancel")
	// 带完整控制参数的 Cancel。SBOw 或挂起的 Operate 之后，ctlVal/ctlNum/Test/origin 必须一致。 SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。
	purego.RegisterLibFunc(&IecControlCancelCmd, handle, "iec_control_cancel_cmd")
	// 清过期选择、脉冲和 operTimeout。sboTimeout 到点后解除选择并记下 LastApplError Time-limit-over。
	purego.RegisterLibFunc(&IecControlTick, handle, "iec_control_tick")
	// 读出最近一次服务跟踪。没有记过时 service 为 IEC_TRK_NONE。
	purego.RegisterLibFunc(&IecTrkLast, handle, "iec_trk_last")
	// 逻辑设备 LLN0.Beh.stVal，见 IEC_BEH_*。domain 可空（用第一个 LD）。缺省 1（on）。
	purego.RegisterLibFunc(&IecModelLdBeh, handle, "iec_model_ld_beh")
	// 逻辑设备 LLN0.Mod.stVal。缺省与 Beh 相同规则，找不到返回 1。
	purego.RegisterLibFunc(&IecModelLdMod, handle, "iec_model_ld_mod")
	// LLN0.Loc.stVal：1 就地，0 远方。缺省 0。就地时拒绝远方控制。
	purego.RegisterLibFunc(&IecModelLdLoc, handle, "iec_model_ld_loc")
	// LLN0.Health.stVal，见 IEC_HEALTH_*。缺省 Ok。Alarm 拒绝控制。
	purego.RegisterLibFunc(&IecModelLdHealth, handle, "iec_model_ld_health")
	// 切换激活定值组，sg 从 1 起。
	purego.RegisterLibFunc(&IecSgSelectActive, handle, "iec_sg_select_active")
	// 选择编辑定值组。
	purego.RegisterLibFunc(&IecSgSelectEdit, handle, "iec_sg_select_edit")
	// 写编辑组布尔定值。
	purego.RegisterLibFunc(&IecSgSetBool, handle, "iec_sg_set_bool")
	// 写编辑组整数定值。
	purego.RegisterLibFunc(&IecSgSetInt, handle, "iec_sg_set_int")
	// 写编辑组浮点定值。
	purego.RegisterLibFunc(&IecSgSetFloat, handle, "iec_sg_set_float")
	// 写编辑组可见字符串定值。
	purego.RegisterLibFunc(&IecSgSetVis, handle, "iec_sg_set_vis")
	// 写编辑组无符号定值。
	purego.RegisterLibFunc(&IecSgSetUint, handle, "iec_sg_set_uint")
	// 写编辑组 INT64 定值。
	purego.RegisterLibFunc(&IecSgSetInt64, handle, "iec_sg_set_int64")
	// 写编辑组 INT64U 定值。
	purego.RegisterLibFunc(&IecSgSetUint64, handle, "iec_sg_set_uint64")
	// 写编辑组 FLOAT64 定值。
	purego.RegisterLibFunc(&IecSgSetDouble, handle, "iec_sg_set_double")
	// 写编辑组 Unicode 定值。
	purego.RegisterLibFunc(&IecSgSetUtf8, handle, "iec_sg_set_utf8")
	// 写编辑组时间定值。
	purego.RegisterLibFunc(&IecSgSetUtc, handle, "iec_sg_set_utc")
	// 写编辑组八位组定值。
	purego.RegisterLibFunc(&IecSgSetOctet, handle, "iec_sg_set_octet")
	// INT128 定值。be 为 16 字节大端补码。非 128 位叶子返回 IEC_ERR_TYPE。
	purego.RegisterLibFunc(&IecSgSetInt128, handle, "iec_sg_set_int128")
	// INT128U 定值。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。
	purego.RegisterLibFunc(&IecSgSetUint128, handle, "iec_sg_set_uint128")
	// 位串定值（Check、Dbpos 等）。bit_len 须与 SCL 宽度一致。
	purego.RegisterLibFunc(&IecSgSetBitstr, handle, "iec_sg_set_bitstr")
	// 任意长度位串定值。
	purego.RegisterLibFunc(&IecSgSetBitstrBytes, handle, "iec_sg_set_bitstr_bytes")
	// 确认编辑组，写入各定值。
	purego.RegisterLibFunc(&IecSgConfirm, handle, "iec_sg_confirm")
	// 读激活组布尔定值。
	purego.RegisterLibFunc(&IecSgGetBool, handle, "iec_sg_get_bool")
	// 读激活组整数定值。
	purego.RegisterLibFunc(&IecSgGetInt, handle, "iec_sg_get_int")
	// 读激活组浮点定值。
	purego.RegisterLibFunc(&IecSgGetFloat, handle, "iec_sg_get_float")
	// 读激活组可见字符串定值。
	purego.RegisterLibFunc(&IecSgGetVis, handle, "iec_sg_get_vis")
	// 读激活组无符号定值。
	purego.RegisterLibFunc(&IecSgGetUint, handle, "iec_sg_get_uint")
	// 读激活组 INT64 定值。
	purego.RegisterLibFunc(&IecSgGetInt64, handle, "iec_sg_get_int64")
	// 读激活组 INT64U 定值。
	purego.RegisterLibFunc(&IecSgGetUint64, handle, "iec_sg_get_uint64")
	// 读激活组 FLOAT64 定值。
	purego.RegisterLibFunc(&IecSgGetDouble, handle, "iec_sg_get_double")
	// 读激活组 Unicode 定值。
	purego.RegisterLibFunc(&IecSgGetUtf8, handle, "iec_sg_get_utf8")
	// 读激活组时间定值。
	purego.RegisterLibFunc(&IecSgGetUtc, handle, "iec_sg_get_utc")
	// 读激活组八位组定值。
	purego.RegisterLibFunc(&IecSgGetOctet, handle, "iec_sg_get_octet")
	// 读激活组 INT128 定值。
	purego.RegisterLibFunc(&IecSgGetInt128, handle, "iec_sg_get_int128")
	// 读激活组 INT128U 定值。
	purego.RegisterLibFunc(&IecSgGetUint128, handle, "iec_sg_get_uint128")
	// 读激活组位串定值。
	purego.RegisterLibFunc(&IecSgGetBitstr, handle, "iec_sg_get_bitstr")
	// 读当前激活组的任意长度位串定值。
	purego.RegisterLibFunc(&IecSgGetBitstrBytes, handle, "iec_sg_get_bitstr_bytes")
	// 当前激活组号 ActSG。没开 GetCBValues 返回 0。没写 Services 时开放。
	purego.RegisterLibFunc(&IecSgActive, handle, "iec_sg_active")
	// 当前编辑组号 EditSG。0 表示没有选择编辑组。没开 GetCBValues 返回 0。
	purego.RegisterLibFunc(&IecSgEdit, handle, "iec_sg_edit")
	// 读定值组个数 NumOfSG。
	purego.RegisterLibFunc(&IecSgCount, handle, "iec_sg_count")
	// 最近一次切换激活组的时刻 LActTm。没开 GetCBValues 返回 IEC_ERR_STATE。
	purego.RegisterLibFunc(&IecSgLastAct, handle, "iec_sg_last_act")
	// Ed2.1：预留 SGCB。seconds>0 为秒数，<=0 释放。秒数换成毫秒不能超过 32 位无符号。
	purego.RegisterLibFunc(&IecSgReserve, handle, "iec_sg_reserve")
	// SGCB.ResvTms 剩余秒。未预留或没有该属性时为 0。没开 GetCBValues 返回 0。
	purego.RegisterLibFunc(&IecSgResvTms, handle, "iec_sg_resv_tms")
	// 预留 SGCB 的客户端编号。未预留为 0。没开 GetCBValues 返回 0。
	purego.RegisterLibFunc(&IecSgResvOwner, handle, "iec_sg_resv_owner")
	// 报告标识 RptID。SCL 没写时缺省为 domain/LN$BR$name 或 domain/LN$RP$name。没开 GetCBValues 返回 NULL。
	purego.RegisterLibFunc(&IecReportId, handle, "iec_report_id")
	// 非 0 表示 BRCB。没开 GetCBValues 返回 0。
	purego.RegisterLibFunc(&IecReportBuffered, handle, "iec_report_buffered")
	// enabled 非 0 使能；client_id 记下是谁使能的。URCB 停用后放开预留。BRCB 停用后若 ResvTms 或组态独占仍有效，预留保留。
	purego.RegisterLibFunc(&IecReportEnable, handle, "iec_report_enable")
	// RptEnabled/ClientLN 个数。没有预配置客户端时为 0。
	purego.RegisterLibFunc(&IecReportClientCount, handle, "iec_report_client_count")
	// 第 i 个 ClientLN，写成 ied/ld/ln。缓冲不够失败，不截断。
	purego.RegisterLibFunc(&IecReportClientAt, handle, "iec_report_client_at")
	// Ed2：组态独占预留。exclusive 非 0 时 ResvTms 读为 -1，主站不能改预留、RptEna、组态、总召唤、PurgeBuf 或 EntryID。报告使能中不能改；改了 ConfRev 加一。关掉独占时清预留。
	purego.RegisterLibFunc(&IecReportSetResvExcl, handle, "iec_report_set_resv_excl")
	// max_bytes 是一条分段报告的内容上限。0 用缺省 900。一个成员超上限时仍整段发出。
	purego.RegisterLibFunc(&IecReportSetSegmentMax, handle, "iec_report_set_segment_max")
	// 总召唤。没使能或 TrgOps 没开 GI 时返回 IEC_ERR_STATE。SCL Services 没开报告时同样失败。
	purego.RegisterLibFunc(&IecReportGi, handle, "iec_report_gi")
	// 缓冲里还没取走的条数。没开 GetCBValues 返回 0。
	purego.RegisterLibFunc(&IecReportBufferedCount, handle, "iec_report_buffered_count")
	// 该报告实例的缓冲槽数。BRCB 为 1024；URCB 为 1。越界返回 0。没开 GetCBValues 返回 0。
	purego.RegisterLibFunc(&IecReportBufCap, handle, "iec_report_buf_cap")
	// 关掉报告缓冲等待窗口，并按完整性周期发出全数据报告。now_ms 是单调毫秒。
	purego.RegisterLibFunc(&IecReportTick, handle, "iec_report_tick")
	// 取出一条报告编码。dst/cap 是调用方缓冲区；out_len 写实际长度，可空。
	purego.RegisterLibFunc(&IecReportEncode, handle, "iec_report_encode")
	// 同上，再套进 MMS 信息报告。变量表名是 RPT。
	purego.RegisterLibFunc(&IecReportEncodeMms, handle, "iec_report_encode_mms")
	// 最旧一条的 8 字节 EntryID 写入 id，不取出缓冲。
	purego.RegisterLibFunc(&IecReportHeadEntry, handle, "iec_report_head_entry")
	// 丢掉条目标识不大于 id 的已缓存报告。MMS 写 EntryID 时报告必须已停用。
	purego.RegisterLibFunc(&IecReportSync, handle, "iec_report_sync")
	// 清空这个报告实例的缓冲。MMS 写 PurgeBuf 时报告必须已停用。
	purego.RegisterLibFunc(&IecReportPurge, handle, "iec_report_purge")
	// 解开收到的报告报文（可带 MMS 外壳或仅报告结构）。写出报告标识、可选字段、分段序号等；data 写成员数据。
	purego.RegisterLibFunc(&IecReportParse, handle, "iec_report_parse")
	// 报告包含位，bit0 是数据集第 0 个成员。IecRptPdu.inclusion 只保留前 32 位，成员更多时用本函数。 bits 写出打包位；cap 字节容量；nbits 写出位数，可空。
	purego.RegisterLibFunc(&IecReportInclusion, handle, "iec_report_inclusion")
	// 各成员 ReasonCode（IEC_TRG_*）。IecRptPdu.reason 只保留前 64 个成员。 reason 每成员 1 字节；cap 容量；nmem 写出成员数，可空。
	purego.RegisterLibFunc(&IecReportReason, handle, "iec_report_reason")
	purego.RegisterLibFunc(&IecReportReasm, handle, "iec_report_reasm")
	// GOOSE，以太网类型 IEC_ETH_GOOSE（0x88B8）。钩子收到的是完整以太网帧。
	purego.RegisterLibFunc(&IecGooseSetHook, handle, "iec_goose_set_hook")
	// 按心跳间隔推进 GOOSE 重传。
	purego.RegisterLibFunc(&IecGooseTick, handle, "iec_goose_tick")
	// 装置侧打开或关闭 GOOSE 发布（与主站写该控制块使能同一套状态）。
	purego.RegisterLibFunc(&IecGooseEnable, handle, "iec_goose_enable")
	// GSEControl/IEDName 订阅方个数。
	purego.RegisterLibFunc(&IecGooseSubCount, handle, "iec_goose_sub_count")
	// 第 i 个订阅 IED 名。缓冲不够失败，不截断。
	purego.RegisterLibFunc(&IecGooseSubAt, handle, "iec_goose_sub_at")
	// 设置 GOOSE 62351-6 密钥。alg 见 IEC_SEC_*；alg 为 0 关闭。key_id 不能是 0。 打开后发布帧带扩展，decode/apply 校验 MAC。IEC_SEC_AES_GCM_128 同时加密 APDU。 未设置时无签名帧行为不变。
	purego.RegisterLibFunc(&IecGooseSetSec, handle, "iec_goose_set_sec")
	// 登记 GOOSE 62351-6 下一把密钥。参数与 iec_goose_set_sec 相同。alg 为 0 清除下一把。
	purego.RegisterLibFunc(&IecGooseSetSecNext, handle, "iec_goose_set_sec_next")
	// 解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员。
	purego.RegisterLibFunc(&IecGooseDecode, handle, "iec_goose_decode")
	// 取出 GOOSE allData（IEC_GOOSE_ALLDATA）。dst/cap 装成员 MMS Data；out_len 写长度，可空。 必选字段和 DatSet/goID 与 iec_goose_decode 同一套。allData 里每个成员必须是一条 MMS Data。
	purego.RegisterLibFunc(&IecGooseAlldata, handle, "iec_goose_alldata")
	// 把 GOOSE allData 写进模型：按 goID 对数据集成员，再按 SCL Inputs/ExtRef 写本地节点。 DatSet 和 goID 不能空。写了 ClientServices 且没开 goose 时返回 IEC_ERR_STATE。
	purego.RegisterLibFunc(&IecGooseApply, handle, "iec_goose_apply")
	// 订阅侧：该 GoCB 最近一帧仍在 timeAllowedtoLive 内。index 从 0 起，越界返回 0。
	purego.RegisterLibFunc(&IecGooseLive, handle, "iec_goose_live")
	// 读 GoCB.DstAddress（PHYCOMADDR）。mac 必填；prio/vlan/appid 可空。
	purego.RegisterLibFunc(&IecGoosePhyaddr, handle, "iec_goose_phyaddr")
	// 写 GoCB.DstAddress。目的 MAC 必须是组播；PRIORITY 0–7，VLAN-ID 0–4095；APPID 只能 0000–3FFF；正在发布时返回 IEC_ERR_STATE。APPID 和目的 MAC 都不能和其他 GOOSE/SV 控制块重复。
	purego.RegisterLibFunc(&IecGooseSetPhyaddr, handle, "iec_goose_set_phyaddr")
	// 取出采样值 ASDU 的 seqData（IEC_SV_SEQDATA）。dst/cap 装采样块；out_len 写长度，可空。
	purego.RegisterLibFunc(&IecSvAlldata, handle, "iec_sv_alldata")
	// 安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）。
	purego.RegisterLibFunc(&IecSvSetHook, handle, "iec_sv_set_hook")
	// enable 非 0 按 9-2LE 打包整数通道。正在发布时返回 IEC_ERR_STATE。改了配置版本加一。
	purego.RegisterLibFunc(&IecSvSet92le, handle, "iec_sv_set_92le")
	// amp/q 各 nch 个通道；dst/cap 装采样 ASDU；out_len 写长度。
	purego.RegisterLibFunc(&IecSv92lePack, handle, "iec_sv_92le_pack")
	// sample/n 是采样块；ch 从 0 起；amp/q 输出该通道。
	purego.RegisterLibFunc(&IecSv92leGet, handle, "iec_sv_92le_get")
	// 发布该 SvCB 当前采样队列为一帧以太网。
	purego.RegisterLibFunc(&IecSvPublish, handle, "iec_sv_publish")
	// 设置采样值 62351-6 密钥。参数与 iec_goose_set_sec 相同。
	purego.RegisterLibFunc(&IecSvSetSec, handle, "iec_sv_set_sec")
	// 登记采样值 62351-6 下一把密钥。参数与 iec_sv_set_sec 相同。alg 为 0 清除下一把。
	purego.RegisterLibFunc(&IecSvSetSecNext, handle, "iec_sv_set_sec_next")
	// 装置侧打开或关闭采样值发布（与主站写该控制块使能同一套状态）。
	purego.RegisterLibFunc(&IecSvEnable, handle, "iec_sv_enable")
	// 读 SvCB.DstAddress（PHYCOMADDR）。mac 必填；prio/vlan/appid 可空。
	purego.RegisterLibFunc(&IecSvPhyaddr, handle, "iec_sv_phyaddr")
	// 写 SvCB.DstAddress。MSVCB 目的必须是组播，USVCB 必须是单播；PRIORITY 0–7，VLAN-ID 0–4095；APPID 只能 4000–7FFF；正在发布时返回 IEC_ERR_STATE。APPID 和目的 MAC 都不能和其他 GOOSE/SV 控制块重复。
	purego.RegisterLibFunc(&IecSvSetPhyaddr, handle, "iec_sv_set_phyaddr")
	// 解开采样值以太网帧：采样标识、采样计数、采样内容。
	purego.RegisterLibFunc(&IecSvDecode, handle, "iec_sv_decode")
	// 解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate/smpMod/gmIdentity）。max 为 asdu 数组容量。
	purego.RegisterLibFunc(&IecSvDecodeN, handle, "iec_sv_decode_n")
	// 一帧发布的 ASDU 个数 noASDU，夹在 1～255。正在发布时返回 IEC_ERR_STATE。组态改了 ConfRev 加一。 SMVSettings nofASDU 为 Fix 时同样失败。
	purego.RegisterLibFunc(&IecSvSetNoasdu, handle, "iec_sv_set_noasdu")
	// 9-2 ASDU 可选字段位，见 IEC_SVOPT_*。0 表示用缺省（全开常用项）。保留位失败。正在发布时返回 IEC_ERR_STATE。 SMVSettings optFields 为 Fix 时同样失败。
	purego.RegisterLibFunc(&IecSvSetOpt, handle, "iec_sv_set_opt")
	// Ed2.1 起：写入 ASDU 的 gmIdentity（8 字节 PTP 时钟标识）。gm_id 为空则去掉该字段。 第 1、2 版没有这项，返回 IEC_ERR_STATE。正在发布时返回 IEC_ERR_STATE。写入后发布时 OptFlds 会带 IEC_SVOPT_GMID。
	purego.RegisterLibFunc(&IecSvSetGmid, handle, "iec_sv_set_gmid")
	// 读出当前 SvCB 的 gmIdentity。尚未写入则 IEC_ERR_STATE。
	purego.RegisterLibFunc(&IecSvGmid, handle, "iec_sv_gmid")
	// 把当前数据集打进采样队列。noASDU>1 时先多次 capture 再 publish，各 ASDU seqData 不同。
	purego.RegisterLibFunc(&IecSvCapture, handle, "iec_sv_capture")
	// 外层 VLAN（QinQ）。outer 为 0 表示只打一层。outer 超过 4095 失败。正在发布时返回 IEC_ERR_STATE。改了配置版本加一。
	purego.RegisterLibFunc(&IecSvSetQinq, handle, "iec_sv_set_qinq")
	// 开关该 GOOSE 控制块的 QinQ 双层 VLAN。
	purego.RegisterLibFunc(&IecGooseSetQinq, handle, "iec_goose_set_qinq")
	// 读 QinQ 外层 VLAN-ID。没装或只打一层时 *outer 为 0。
	purego.RegisterLibFunc(&IecSvQinq, handle, "iec_sv_qinq")
	// 读 GOOSE QinQ 外层 VLAN-ID。只打一层时为 0。
	purego.RegisterLibFunc(&IecGooseQinq, handle, "iec_goose_qinq")
	// GOOSE INTEGER 定长。enable>0 强制 4 字节；0 压缩；<0 跟随版本（Ed2.1 起定长）。正在发布时返回 IEC_ERR_STATE。
	purego.RegisterLibFunc(&IecGooseSetFixed, handle, "iec_goose_set_fixed")
	// 当前是否按定长编码。
	purego.RegisterLibFunc(&IecGooseFixed, handle, "iec_goose_fixed")
	// SV INTEGER 定长。enable 含义同 iec_goose_set_fixed。Ed2.1 起按 9-2 宽度。正在发布时返回 IEC_ERR_STATE。
	purego.RegisterLibFunc(&IecSvSetFixed, handle, "iec_sv_set_fixed")
	// 该采样值控制块是否按 Ed2.1 定长编码。
	purego.RegisterLibFunc(&IecSvFixed, handle, "iec_sv_fixed")
	// 按 svID/APPID/confRev 写入匹配的 SvCB 数据集；仿真帧在未进仿真时丢掉。 ExtRef 仅 serviceType=SMV 或 srcCBName 对上 SvCB，避免把 GOOSE 虚端子写成 seqData。 seqData 里 Unicode 必须是合法 UTF-8；VisibleString 只能是 ISO 646 可打印字符
	purego.RegisterLibFunc(&IecSvApply, handle, "iec_sv_apply")
	// 订阅侧：该 SvCB 最近一帧未超时（缺省 1 秒）。index 从 0 起，越界返回 0。
	purego.RegisterLibFunc(&IecSvLive, handle, "iec_sv_live")
	// 装置侧日志条目的 Journal 变量。dst 依次排出各条里的 MMS Data；out_len 可空。没有变量时长度为 0。 每条 Journal-Variable 名字后面只能有一条 Data。名字写成 domain/LN$FC$数据名。
	purego.RegisterLibFunc(&IecLogVars, handle, "iec_log_vars")
	// name 不能空，且只能是 ISO 646 可打印字符。同名覆盖。最多 256 份，单份最多 64MiB。 SCL Services 没开 FileHandling 时返回 IEC_ERR_STATE。
	purego.RegisterLibFunc(&IecFileAdd, handle, "iec_file_add")
	// 按文件名取出进程内文件内容和长度。
	purego.RegisterLibFunc(&IecFileGet, handle, "iec_file_get")
	// 删除进程内文件。
	purego.RegisterLibFunc(&IecFileDelete, handle, "iec_file_delete")
	// from 旧名，to 新名。文件名不能空，且只能是 ISO 646 可打印字符。
	purego.RegisterLibFunc(&IecFileRename, handle, "iec_file_rename")
	// 推进控制超时、报告周期和 GOOSE 重传。now_ms 是单调毫秒。采样值要显式 publish。
	purego.RegisterLibFunc(&IecRuntimeTick, handle, "iec_runtime_tick")
	// 按模型创建 MMS 服务端，失败返回空。
	purego.RegisterLibFunc(&IecServerCreate, handle, "iec_server_create")
	// 关闭监听并释放服务端。
	purego.RegisterLibFunc(&IecServerDestroy, handle, "iec_server_destroy")
	// 在指定地址和端口监听 MMS。
	purego.RegisterLibFunc(&IecServerListen, handle, "iec_server_listen")
	// 当前监听端口。
	purego.RegisterLibFunc(&IecServerPort, handle, "iec_server_port")
	// 已接受的 MMS 连接数（含尚未关联）。
	purego.RegisterLibFunc(&IecServerConnCount, handle, "iec_server_conn_count")
	// 同时接受的 MMS 连接上限。n 夹在 1～IEC_MMS_ASSOC_MAX。已占用槽位不受影响。
	purego.RegisterLibFunc(&IecServerSetMaxConn, handle, "iec_server_set_max_conn")
	// 关联建立/拆除通知。fn 为 NULL 取消。
	purego.RegisterLibFunc(&IecServerSetAssocHook, handle, "iec_server_set_assoc_hook")
	// TCP 保活。idle_s 为 0 关闭。缺省 IEC_KA_IDLE/INTVL/CNT，装置与主站同一套。
	purego.RegisterLibFunc(&IecServerSetKeepalive, handle, "iec_server_set_keepalive")
	// 设置客户端 TCP 保活，与服务端同一套参数。
	purego.RegisterLibFunc(&IecClientSetKeepalive, handle, "iec_client_set_keepalive")
	// 服务端在报文传输前先做加密握手。
	purego.RegisterLibFunc(&IecServerSetTls, handle, "iec_server_set_tls")
	// 双向 TLS：握手时要客户端证书。ca_file 可空。须先 set_tls。 SCL 关掉 none 且只开证书或强认证时，即使没调本函数也会要客户端证书。
	purego.RegisterLibFunc(&IecServerSetTlsCa, handle, "iec_server_set_tls_ca")
	// 设置服务端 ACSE 口令；空串表示不要求认证。
	purego.RegisterLibFunc(&IecServerSetPassword, handle, "iec_server_set_password")
	// IEC 62351-4：服务端 ACSE 证书。cert/key 为 PEM；路径不存在时实验室自签。 打开后 AARQ 必须带对端证书，AARE 回本端证书。ca_file 可空。
	purego.RegisterLibFunc(&IecServerSetAcseCert, handle, "iec_server_set_acse_cert")
	// 把认证口令写入关联请求。
	purego.RegisterLibFunc(&IecClientSetPassword, handle, "iec_client_set_password")
	// 8-1 OSI 选择子。tsel/ssel/psel 为十六进制如 0001；ap_title 如 1,3,9999,23；ae_qual 小于 0 表示不发。
	purego.RegisterLibFunc(&IecClientSetOsi, handle, "iec_client_set_osi")
	// 服务端 COTP CC / AARE 用的选择子，写在模型 osi 上。SCL 已填则不必再调。 关联时被叫 PSEL 必须与模型选择子一致。模型配置了 AP-title 或 AE-qualifier 时，AARQ 必须对上。
	purego.RegisterLibFunc(&IecServerSetOsi, handle, "iec_server_set_osi")
	// 非 0 表示本构建能做 TLS 客户端握手。
	purego.RegisterLibFunc(&IecTlsSupported, handle, "iec_tls_supported")
	// timeout_ms 是 select 等待毫秒，0 表示只扫一遍。
	purego.RegisterLibFunc(&IecServerPoll, handle, "iec_server_poll")
	purego.RegisterLibFunc(&IecServerSetNonblock, handle, "iec_server_set_nonblock")
	purego.RegisterLibFunc(&IecServerNonblock, handle, "iec_server_nonblock")
	// 服务端主动 Abort。conn_id 为 0 表示全部已关联连接。
	purego.RegisterLibFunc(&IecServerAbort, handle, "iec_server_abort")
	// 请求停止 poll 循环。
	purego.RegisterLibFunc(&IecServerRequestStop, handle, "iec_server_request_stop")
	// 服务端是否仍在运行。
	purego.RegisterLibFunc(&IecServerRunning, handle, "iec_server_running")
	// 创建 MMS 客户端，失败返回空。
	purego.RegisterLibFunc(&IecClientCreate, handle, "iec_client_create")
	// 对端装置的 61850 版本档。缺省最新档 Ed2.2（IEC_EDITION_LATEST）。 整套 8-1/9-2 不向下兼容，Ed1 装置须 set_ed。
	purego.RegisterLibFunc(&IecClientSetEdition, handle, "iec_client_set_edition")
	// 主站按短名指定对端档；连 Ed1 装置必须调这个。
	purego.RegisterLibFunc(&IecClientSetEditionName, handle, "iec_client_set_edition_name")
	// 读当前客户端会话的通讯档数值。
	purego.RegisterLibFunc(&IecClientEdition, handle, "iec_client_edition")
	// 读当前客户端会话的通讯档短名。
	purego.RegisterLibFunc(&IecClientEditionName, handle, "iec_client_edition_name")
	// 对端版本档是否具备 feat。compat 视为全开。
	purego.RegisterLibFunc(&IecClientEditionHas, handle, "iec_client_edition_has")
	// 关闭连接并释放客户端。传入 NULL 无效果。
	purego.RegisterLibFunc(&IecClientDestroy, handle, "iec_client_destroy")
	// 连上 MMS。确认应答必须是 0xA1，且服务号对上本次请求。 ConfirmedError 后面不能剩半截；serviceError 必须带错误类。
	purego.RegisterLibFunc(&IecClientConnect, handle, "iec_client_connect")
	// 先 TLS 再 COTP/MMS。ca_file 为 PEM 信任锚，空则走系统信任库。端口常见 3782。
	purego.RegisterLibFunc(&IecClientConnectTls, handle, "iec_client_connect_tls")
	// 客户端证书。随后 connect_tls 送给对端。Windows 上路径不存在时自签。路径超长返回 IEC_ERR_ARG。
	purego.RegisterLibFunc(&IecClientSetTls, handle, "iec_client_set_tls")
	// IEC 62351-4：客户端 ACSE 证书。随后关联请求带证书，并校验 AARE 里的服务端证书。
	purego.RegisterLibFunc(&IecClientSetAcseCert, handle, "iec_client_set_acse_cert")
	// 关联协商结果。max_pdu 是 MMS PDU 上限；outstanding 是未完成确认请求上限。
	purego.RegisterLibFunc(&IecClientMaxPdu, handle, "iec_client_max_pdu")
	// 关联协商的未完成确认请求上限。
	purego.RegisterLibFunc(&IecClientOutstanding, handle, "iec_client_outstanding")
	// 最近一次已发出确认请求的 invokeID。尚未发过确认请求时为 0。确认响应必须带回同一 invokeID。
	purego.RegisterLibFunc(&IecClientLastInvoke, handle, "iec_client_last_invoke")
	// 发出读请求但不收响应，占用一条 outstanding。
	purego.RegisterLibFunc(&IecClientPostRead, handle, "iec_client_post_read")
	// 发出写请求但不收响应，占用一条 outstanding。val 必须刚好是一条 MMS Data。
	purego.RegisterLibFunc(&IecClientPostWrite, handle, "iec_client_post_write")
	// 收取一条 MMS PDU（配合 post_read / post_write）。应答必须是 Read 或 Write，invokeID 对上尚未完成的请求。
	purego.RegisterLibFunc(&IecClientWaitMms, handle, "iec_client_wait_mms")
	// 客户端套接字非阻塞。缺省关闭。
	purego.RegisterLibFunc(&IecClientSetNonblock, handle, "iec_client_set_nonblock")
	purego.RegisterLibFunc(&IecClientNonblock, handle, "iec_client_nonblock")
	purego.RegisterLibFunc(&IecClientPoll, handle, "iec_client_poll")
	// 取消指定 invoke 的未完成确认请求。已完成或不存在则失败。Cancel-Response / Cancel-Error 必须带回同一 invoke。
	purego.RegisterLibFunc(&IecClientCancelInvoke, handle, "iec_client_cancel_invoke")
	// 一次读多个 MMS 变量，各成员 Data 依次排在 dst；任一条失败则整次失败。
	purego.RegisterLibFunc(&IecClientReadN, handle, "iec_client_read_n")
	// 一次写多个 MMS 变量。
	purego.RegisterLibFunc(&IecClientWriteN, handle, "iec_client_write_n")
	// 8-1 AlternateAccess：读数组元素或结构成员。index<0 不选下标；comp 空不选成员。dst 是一条 MMS Data。
	purego.RegisterLibFunc(&IecClientReadAlt, handle, "iec_client_read_alt")
	// 8-1 AlternateAccess：写数组元素或结构成员。val 必须刚好是一条 MMS Data。
	purego.RegisterLibFunc(&IecClientWriteAlt, handle, "iec_client_write_alt")
	// 读一条服务端主动送来的信息报告。
	purego.RegisterLibFunc(&IecClientReadReport, handle, "iec_client_read_report")
	// 读一条已收到的报告，并按可选字段拆开。out/data 均可空。
	purego.RegisterLibFunc(&IecClientParseReport, handle, "iec_client_parse_report")
	// 关闭连接，不释放客户端对象。
	purego.RegisterLibFunc(&IecClientClose, handle, "iec_client_close")
	// domain/item 不能空，且只能是 ISO 646 可打印字符。读应答服务体只能带访问结果列表。 成功 AccessResult 必须是 MMS Data 标签；包在 0xA0 里时里面也只能是 Data 或失败码。
	purego.RegisterLibFunc(&IecClientReadBool, handle, "iec_client_read_bool")
	// 写成功时响应必须带 Write-Response 成功项，不能只靠“没有错误标签”。写应答服务体只能带写结果。
	purego.RegisterLibFunc(&IecClientWriteBool, handle, "iec_client_write_bool")
	// 读 MMS 浮点叶子。
	purego.RegisterLibFunc(&IecClientReadFloat, handle, "iec_client_read_float")
	// 写 MMS 浮点叶子。
	purego.RegisterLibFunc(&IecClientWriteFloat, handle, "iec_client_write_float")
	// FLOAT64 叶子。读时 32 位浮点会提升成 double；写时按 64 位编码。
	purego.RegisterLibFunc(&IecClientReadDouble, handle, "iec_client_read_double")
	// 写 MMS FLOAT64 叶子。
	purego.RegisterLibFunc(&IecClientWriteDouble, handle, "iec_client_write_double")
	// 读 MMS 无符号整数叶子。
	purego.RegisterLibFunc(&IecClientReadUint, handle, "iec_client_read_uint")
	// 写 MMS 无符号整数叶子。
	purego.RegisterLibFunc(&IecClientWriteUint, handle, "iec_client_write_uint")
	// INT64U 叶子。读时 32 位无符号会提升成 uint64；写超出 uint32 的值到 INT32U 叶子会被拒绝。
	purego.RegisterLibFunc(&IecClientReadUint64, handle, "iec_client_read_uint64")
	// 写 INT64U；超出 uint32 的值写到 INT32U 叶子会被拒绝。
	purego.RegisterLibFunc(&IecClientWriteUint64, handle, "iec_client_write_uint64")
	// INT128U。be 为 16 字节无符号大端。较短 Unsigned 会零扩展；超过目标叶子宽度会被拒绝。
	purego.RegisterLibFunc(&IecClientReadUint128, handle, "iec_client_read_uint128")
	// 写 INT128U；超过目标叶子宽度会被拒绝。
	purego.RegisterLibFunc(&IecClientWriteUint128, handle, "iec_client_write_uint128")
	// 读 MMS 有符号整数叶子。
	purego.RegisterLibFunc(&IecClientReadInt, handle, "iec_client_read_int")
	// 写 MMS 有符号整数叶子。
	purego.RegisterLibFunc(&IecClientWriteInt, handle, "iec_client_write_int")
	// INT64 叶子。读时 32 位整数会提升成 int64；写超出 int32 的值到 INT32 叶子会被拒绝。
	purego.RegisterLibFunc(&IecClientReadInt64, handle, "iec_client_read_int64")
	// 写 INT64；超出 int32 的值写到 INT32 叶子会被拒绝。
	purego.RegisterLibFunc(&IecClientWriteInt64, handle, "iec_client_write_int64")
	// INT128。be 为 16 字节大端二进制补码。较短 INTEGER 会符号扩展；超过 8 字节的值写到较窄叶子会被拒绝。
	purego.RegisterLibFunc(&IecClientReadInt128, handle, "iec_client_read_int128")
	// 写 INT128；超过目标叶子宽度会被拒绝。
	purego.RegisterLibFunc(&IecClientWriteInt128, handle, "iec_client_write_int128")
	// 写控制结构。顺序是 ctlVal、origin、ctlNum、T、Test、Check。 ctl_val 是布尔控制值；ctl_num 是序号 0～255；test 非 0 为测试；check 只能是 bit0 同期和 bit1 联锁。
	purego.RegisterLibFunc(&IecClientWriteControl, handle, "iec_client_write_control")
	// Select：读 SBO。item 可以是 …$SBO、…$SBOw、…$Oper、…$Cancel 或数据对象名（自动加 $SBO）。 普通选择成功时 dst 写出对象引用 domain/LN$CO$DO；非 SBO 或已被他人选中时失败（空引用）。
	purego.RegisterLibFunc(&IecClientSelect, handle, "iec_client_select")
	// SelectWithValue：写 SBOw。item 可以是 …$SBOw、…$Oper、…$Cancel 或数据对象名（自动加 $SBOw）。
	purego.RegisterLibFunc(&IecClientSelectWithValue, handle, "iec_client_select_with_value")
	// Operate：写 Oper。item 规则同 select_with_value，换成 $Oper。
	purego.RegisterLibFunc(&IecClientOperate, handle, "iec_client_operate")
	// Cancel：写 Cancel，解除选择。item 规则同 select_with_value，换成 $Cancel。
	purego.RegisterLibFunc(&IecClientControlCancel, handle, "iec_client_control_cancel")
	// 按 IecCtlCmd 写 Oper/SBOw/Cancel：ctlVal 可以是布尔、双点、整数、浮点；带 origin。 orCat 只能 0～8；orIdent 最长 64；Check 只能两位；双点 ctlVal 只能 0～3。
	purego.RegisterLibFunc(&IecClientWriteControlCmd, handle, "iec_client_write_control_cmd")
	// TimeActivatedOperate。oper_tm 为 8 字节 UTC，到点才改状态。其它入参同 write_control。
	purego.RegisterLibFunc(&IecClientWriteControlTm, handle, "iec_client_write_control_tm")
	// TimeActivatedOperate：把 item 改成 Oper 再写带 operTm 的控制结构。到点才改过程状态。
	purego.RegisterLibFunc(&IecClientTimeOperate, handle, "iec_client_time_operate")
	// 最近一次写请求前面捎带的信息报告：失败是 LastApplError，增强安全成功是 CommandTermination。 dst/cap 是缓冲区；out_len 写长度，可空。
	purego.RegisterLibFunc(&IecClientControlNote, handle, "iec_client_control_note")
	// 解开控制信息报告：失败原因或成功结束通知。
	purego.RegisterLibFunc(&IecParseControlNote, handle, "iec_parse_control_note")
	// 解开本客户端最近一次捎带的控制信息报告。无报告时 IEC_ERR_STATE。
	purego.RegisterLibFunc(&IecClientParseControlNote, handle, "iec_client_parse_control_note")
	// 位串。bit0 是报文里的第一位。OptFlds 为 10 位，TrgOps 为 6 位。
	purego.RegisterLibFunc(&IecClientReadBitstr, handle, "iec_client_read_bitstr")
	// bits 不能超出 bit_len 位。
	purego.RegisterLibFunc(&IecClientWriteBitstr, handle, "iec_client_write_bitstr")
	// 任意长度 MMS 位串。bytes/dst 的 bit0 在第一字节最高位。
	purego.RegisterLibFunc(&IecClientReadBitstrBytes, handle, "iec_client_read_bitstr_bytes")
	// 最后一字节未用位必须为 0。
	purego.RegisterLibFunc(&IecClientWriteBitstrBytes, handle, "iec_client_write_bitstr_bytes")
	// dst/cap 装可见字符串。目标缓冲装不下时失败，不截断。内容须为 ISO 646 可打印字符。
	purego.RegisterLibFunc(&IecClientReadVis, handle, "iec_client_read_vis")
	// text 须为 ISO 646 可打印字符。
	purego.RegisterLibFunc(&IecClientWriteVis, handle, "iec_client_write_vis")
	// 记下可见字符串上限。未 data_def 时写前按这个上限预检。cap 为 0 清掉，写回按 255。
	purego.RegisterLibFunc(&IecClientSetVisCap, handle, "iec_client_set_vis_cap")
	// 已记下的可见字符串上限。没有则返回 0。
	purego.RegisterLibFunc(&IecClientVisCap, handle, "iec_client_vis_cap")
	// Unicode255 叶子。读时 VisibleString 会按 UTF-8 文本收下；写时按 MMSString（0x90）编码。 目标缓冲装不下时失败，不截断。内容须为合法 UTF-8 且不能夹 0。
	purego.RegisterLibFunc(&IecClientReadUtf8, handle, "iec_client_read_utf8")
	// 写 Unicode255，按 MMSString（0x90）编码。
	purego.RegisterLibFunc(&IecClientWriteUtf8, handle, "iec_client_write_utf8")
	// 写八位组，用于报告控制块的 EntryID。data/len 是内容。
	purego.RegisterLibFunc(&IecClientWriteOctets, handle, "iec_client_write_octets")
	// 读八位组。dst/cap 装内容；out_len 写长度，可空。
	purego.RegisterLibFunc(&IecClientReadOctets, handle, "iec_client_read_octets")
	// 读 8 字节 UTC。utc 写出时间戳。
	purego.RegisterLibFunc(&IecClientReadUtc, handle, "iec_client_read_utc")
	// 写 8 字节 UTC。utc 是要写入的时间戳。
	purego.RegisterLibFunc(&IecClientWriteUtc, handle, "iec_client_write_utc")
	// 名字列表。buf 里每行一个 LN$FC$DO。name_class 见 IEC_NAME_*。目标缓冲装不下时失败，不截断。 domain 若给出则不能空，且只能是 ISO 646 可打印字符。列逻辑设备时 domain 可空。
	purego.RegisterLibFunc(&IecClientNameCount, handle, "iec_client_name_count")
	// 列出命名变量。GetNameList 的 moreFollows 若出现必须是 1 字节 BOOLEAN；没带时按 ISO 缺省 TRUE。名字不能空。 名单后面不能剩半截。moreFollows 只能出现一次。应答服务体只能带名单和 moreFollows。名单里只能是名字，且不能空。
	purego.RegisterLibFunc(&IecClientNames, handle, "iec_client_names")
	// 按对象类列出名字。
	purego.RegisterLibFunc(&IecClientNamesOf, handle, "iec_client_names_of")
	// GetServerDirectory。kind 见 IEC_DIR_*。
	purego.RegisterLibFunc(&IecClientDirectory, handle, "iec_client_directory")
	// 取服务器里的逻辑设备目录（GetServerDirectory，LOGICAL-DEVICE）。
	purego.RegisterLibFunc(&IecClientServerDir, handle, "iec_client_server_dir")
	// MMS Identify。vendor/model/revision 都是可见字符串，vcap/mcap/rcap 是各自缓冲区长度。目标缓冲装不下时失败，不截断。 三段内容须为 ISO 646 可打印字符，且都不能空。厂家、型号、版本和可选语法表各只能出现一次。其余标签失败。
	purego.RegisterLibFunc(&IecClientIdentify, handle, "iec_client_identify")
	// 读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行。
	purego.RegisterLibFunc(&IecClientStatus, handle, "iec_client_status")
	// GetDataDefinition。kind 里写 bool/int/uint/float/bitstr/vis/utc/octet/struct。类型描述后面不能剩半截。整数/位串/字符串/八位组/浮点必须带宽度。结构分量必须带名字和类型；数组必须带个数和元素类型。应答必须带且只能带一次 1 字节 mmsDeletable 和一份类型描述。
	purego.RegisterLibFunc(&IecClientDataDef, handle, "iec_client_data_def")
	// GetDataDefinition 嵌套文本，如 struct{stVal:bool,q:bitstr} 或 array[4]:float。类型描述后面不能剩半截。 结构分量必须带名字和类型；数组必须带个数和元素类型。
	purego.RegisterLibFunc(&IecClientDataDefText, handle, "iec_client_data_def_text")
	// 数据集。名字是 LN$数据集。读回各成员的 MMS Data 依次排在缓冲区里。
	purego.RegisterLibFunc(&IecClientDatasetNames, handle, "iec_client_dataset_names")
	// 先拉目录，访问结果条数必须等于成员数。成功结果必须是 MMS Data 标签。
	purego.RegisterLibFunc(&IecClientReadDataset, handle, "iec_client_read_dataset")
	// GetDataSetDirectory。应答里域名和成员名必须成对，且必须带且只能带一次 1 字节 mmsDeletable。名单后面不能剩半截。 应答服务体只能带 mmsDeletable 和成员表。成员表里只能是 SEQUENCE，且每条必须带 ObjectName。
	purego.RegisterLibFunc(&IecClientDatasetDir, handle, "iec_client_dataset_dir")
	// members 是 nmem 个 MMS 成员名。至少要有一个成员。domain/item/成员名只能是 ISO 646 可打印字符。 应答必须是 DefineNamedVariableList 空响应。
	purego.RegisterLibFunc(&IecClientCreateDataset, handle, "iec_client_create_dataset")
	// SetDataSetValues。values/len 是各成员 MMS Data 依次拼接。写入 Data 必须刚好是若干条 TLV，且每条必须是 MMS Data 标签。 写结果条数必须等于写入的 Data 条数。
	purego.RegisterLibFunc(&IecClientWriteDataset, handle, "iec_client_write_dataset")
	// 应答必须带且只能各带一次 numberMatched 和 numberDeleted；两者都非 0 才算删掉。 应答服务体只能带这两个计数。
	purego.RegisterLibFunc(&IecClientDeleteDataset, handle, "iec_client_delete_dataset")
	// 打开远端文件，写出句柄和长度。
	purego.RegisterLibFunc(&IecClientFileOpen, handle, "iec_client_file_open")
	// 按句柄读一块远端文件内容。
	purego.RegisterLibFunc(&IecClientFileRead, handle, "iec_client_file_read")
	// FileClose 必须带 frsmID。应答应为空。
	purego.RegisterLibFunc(&IecClientFileClose, handle, "iec_client_file_close")
	// FileDelete 应答应为空。
	purego.RegisterLibFunc(&IecClientFileDelete, handle, "iec_client_file_delete")
	// FileRename 应答应为空。
	purego.RegisterLibFunc(&IecClientFileRename, handle, "iec_client_file_rename")
	// 文件目录应答服务体只能带条目表和 moreFollows。条目必须是 SEQUENCE，且必须带 FileName 和 FileAttributes。 FileName 不能空；FileAttributes 必须带 sizeOfFile。
	purego.RegisterLibFunc(&IecClientFileDir, handle, "iec_client_file_dir")
	// 读远端文件长度和最近修改时间。
	purego.RegisterLibFunc(&IecClientFileAttr, handle, "iec_client_file_attr")
	// 把源文件拉到服务端目标名（对端来取或进程内复制）。
	purego.RegisterLibFunc(&IecClientFileObtain, handle, "iec_client_file_obtain")
	// 在客户端侧准备文件，供对端来拉。
	purego.RegisterLibFunc(&IecClientFileAdd, handle, "iec_client_file_add")
	purego.RegisterLibFunc(&IecClientSetFileChunk, handle, "iec_client_set_file_chunk")
	purego.RegisterLibFunc(&IecClientFileChunk, handle, "iec_client_file_chunk")
	// GetFile：连续 FileOpen/FileRead/FileClose，把内容写入 dst。out_len 写长度，可空。
	purego.RegisterLibFunc(&IecClientFileGet, handle, "iec_client_file_get")
	// 读出缓冲或非缓冲报告控制块当前各属性。item 是 LN$BR$实例 或 LN$RP$实例。
	purego.RegisterLibFunc(&IecClientGetRcb, handle, "iec_client_get_rcb")
	// 读出 GOOSE 控制块当前各属性。item 是 LN$GO$控制块。
	purego.RegisterLibFunc(&IecClientGetGocb, handle, "iec_client_get_gocb")
	// 读出组播或单播采样值控制块当前各属性。item 是 LN$MS$ 或 LN$US$ 控制块。
	purego.RegisterLibFunc(&IecClientGetSvcb, handle, "iec_client_get_svcb")
	// 读出定值组控制块当前各属性。item 如 LLN0$SP$SGCB。
	purego.RegisterLibFunc(&IecClientGetSgcb, handle, "iec_client_get_sgcb")
	// 切换当前生效的定值组 / 选定要编辑的定值组 / 确认编辑组。sg 从 1 起。item 是 LN$SP$SGCB。SGCB 已被别的客户端预留时失败。
	purego.RegisterLibFunc(&IecClientSgSelectActive, handle, "iec_client_sg_select_active")
	// 选定要编辑的定值组，组号从 1 起。
	purego.RegisterLibFunc(&IecClientSgSelectEdit, handle, "iec_client_sg_select_edit")
	// 确认编辑组，新定值要等切换到激活组后才读到。
	purego.RegisterLibFunc(&IecClientSgConfirm, handle, "iec_client_sg_confirm")
	// 读出日志控制块当前各属性。item 是 LN$LG$控制块。
	purego.RegisterLibFunc(&IecClientGetLcb, handle, "iec_client_get_lcb")
	// 打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志。定值组没有这项。
	purego.RegisterLibFunc(&IecClientCbEnable, handle, "iec_client_cb_enable")
	// 读控制块当前是否已打开。enabled 写出 0 关、1 开。
	purego.RegisterLibFunc(&IecClientCbEnabled, handle, "iec_client_cb_enabled")
	// 对该报告发总召唤，立刻上送当前数据集。item 是 LN$BR$或 LN$RP$实例。
	purego.RegisterLibFunc(&IecClientReportGi, handle, "iec_client_report_gi")
	// 清空缓冲报告里已缓存的条目。非缓冲报告没有这项。item 是 LN$BR$实例。RptEna 为真时失败。
	purego.RegisterLibFunc(&IecClientReportPurge, handle, "iec_client_report_purge")
	// 按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告。非缓冲报告没有这项。id 为 8 字节。RptEna 为真时失败。
	purego.RegisterLibFunc(&IecClientReportSync, handle, "iec_client_report_sync")
	// 设置报告可选字段（是否带序号、时标、数据集名等，10 位，见 IEC_RPT_*）。报告已打开时不能改。 服务端只接受 9 或 10 位；bit0 不能置。
	purego.RegisterLibFunc(&IecClientReportOptflds, handle, "iec_client_report_optflds")
	// 设置报告触发条件（数据变化、品质变化、总召唤等，6 位）。报告已打开时不能改。
	purego.RegisterLibFunc(&IecClientReportTrgops, handle, "iec_client_report_trgops")
	// 设置报告缓冲等待时间（毫秒，到期再发）。报告已打开时不能改。
	purego.RegisterLibFunc(&IecClientReportBuftm, handle, "iec_client_report_buftm")
	// 设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）。报告已打开时不能改。
	purego.RegisterLibFunc(&IecClientReportIntgpd, handle, "iec_client_report_intgpd")
	// 设置报告标识字符串。报告已打开时不能改。rptid 只能是 ISO 646 可打印字符。
	purego.RegisterLibFunc(&IecClientReportRptid, handle, "iec_client_report_rptid")
	// 设置报告关联的数据集。找不到数据集则失败。报告已打开时不能改。
	purego.RegisterLibFunc(&IecClientReportDatset, handle, "iec_client_report_datset")
	// 设置 GOOSE 事件后最短重传间隔（毫秒）。正在发布时不能改。
	purego.RegisterLibFunc(&IecClientGocbMintime, handle, "iec_client_gocb_mintime")
	// 设置 GOOSE 稳定后心跳重传间隔（毫秒）。正在发布时不能改。
	purego.RegisterLibFunc(&IecClientGocbMaxtime, handle, "iec_client_gocb_maxtime")
	// 设置 GOOSE 应用标识。正在发布时不能改。组态改了配置版本加一。
	purego.RegisterLibFunc(&IecClientGocbGoid, handle, "iec_client_gocb_goid")
	// 设置 GOOSE 关联的数据集。找不到数据集则失败。正在发布时不能改。
	purego.RegisterLibFunc(&IecClientGocbDatset, handle, "iec_client_gocb_datset")
	// 设置 GOOSE 报文里整数是否定长编码。第 2.1 版起才有；正在发布时不能改。组态改了配置版本加一。
	purego.RegisterLibFunc(&IecClientGocbFixed, handle, "iec_client_gocb_fixed")
	// 设置采样率。超过 65535 失败。正在发布时不能改。组态改了配置版本加一。
	purego.RegisterLibFunc(&IecClientSvcbSmprate, handle, "iec_client_svcb_smprate")
	// 设置组播/单播采样标识。正在发布时不能改。组态改了配置版本加一。
	purego.RegisterLibFunc(&IecClientSvcbSvid, handle, "iec_client_svcb_svid")
	// 设置采样模式：只能 0/1/2。第 1 版没有这项。正在发布时不能改。
	purego.RegisterLibFunc(&IecClientSvcbSmpmod, handle, "iec_client_svcb_smpmod")
	// 设置采样同步标识：0 未同步，1 本地，2 全局。正在发布时不能改。组态改了配置版本加一。
	purego.RegisterLibFunc(&IecClientSvcbSmpsynch, handle, "iec_client_svcb_smpsynch")
	// 设置一帧以太网里装几个采样块（1～255）。正在发布时不能改。
	purego.RegisterLibFunc(&IecClientSvcbNoasdu, handle, "iec_client_svcb_noasdu")
	// 设置采样值可选字段（时标、采样率等，8 位，见 IEC_SVOPT_*）。正在发布时不能改。
	purego.RegisterLibFunc(&IecClientSvcbOptflds, handle, "iec_client_svcb_optflds")
	// 设置采样值报文里整数是否定长编码。第 2.1 版起才有；正在发布时不能改。组态改了配置版本加一。
	purego.RegisterLibFunc(&IecClientSvcbFixed, handle, "iec_client_svcb_fixed")
	// 设置采样值关联的数据集。找不到数据集则失败。正在发布时不能改。
	purego.RegisterLibFunc(&IecClientSvcbDatset, handle, "iec_client_svcb_datset")
	// 设置日志触发条件（数据变化等，6 位）。正在记日志时不能改。
	purego.RegisterLibFunc(&IecClientLcbTrgops, handle, "iec_client_lcb_trgops")
	// 设置日志完整性周期（毫秒；0 表示不按周期记）。正在记日志时不能改。
	purego.RegisterLibFunc(&IecClientLcbIntgpd, handle, "iec_client_lcb_intgpd")
	// 设置日志缓冲等待时间（毫秒）。正在记日志时不能改。
	purego.RegisterLibFunc(&IecClientLcbBuftm, handle, "iec_client_lcb_buftm")
	// 设置日志关联的数据集。找不到数据集则失败。正在记日志时不能改。
	purego.RegisterLibFunc(&IecClientLcbDatset, handle, "iec_client_lcb_datset")
	// 设置日志引用（记到哪本日志）。空串失败。正在记日志时不能改。
	purego.RegisterLibFunc(&IecClientLcbLogref, handle, "iec_client_lcb_logref")
	// 设置日志条目要带哪些可选字段（序号、时标等，8 位）。正在记日志时不能改。
	purego.RegisterLibFunc(&IecClientLcbOptflds, handle, "iec_client_lcb_optflds")
	// 预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放。
	purego.RegisterLibFunc(&IecClientCbReserve, handle, "iec_client_cb_reserve")
	// 读预留状态。非缓冲报告/单播采样值写出 0 或 1；缓冲报告/定值组写出剩余秒，独占为 -1。
	purego.RegisterLibFunc(&IecClientCbReserved, handle, "iec_client_cb_reserved")
	// 读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）。item 是控制块名或已带 $DstAddress。
	purego.RegisterLibFunc(&IecClientReadPhyaddr, handle, "iec_client_read_phyaddr")
	// 写 GOOSE/采样值目的地址。PRIORITY 0–7，VLAN-ID 0–4095；GOOSE APPID 只能 0000–3FFF，采样值只能 4000–7FFF；越界返回 IEC_ERR_ARG。正在发布时不能改。组态改了配置版本加一。
	purego.RegisterLibFunc(&IecClientWritePhyaddr, handle, "iec_client_write_phyaddr")
	// 读指定日志的全部条目到 buf。
	purego.RegisterLibFunc(&IecClientLogRead, handle, "iec_client_log_read")
	// 读日志条目的 Journal 变量 MMS Data。
	purego.RegisterLibFunc(&IecClientLogVars, handle, "iec_client_log_vars")
	// 只读指定条目标识之后的日志条目。
	purego.RegisterLibFunc(&IecClientLogAfter, handle, "iec_client_log_after")
	// initializeJournal。应答必须带且只能带一个删除条数。应答服务体只能带这个条数。
	purego.RegisterLibFunc(&IecClientLogClear, handle, "iec_client_log_clear")
	// reportJournalStatus。应答必须带且只能带一个 currentEntries 和一次 1 字节 mmsDeletable。 条数和 mmsDeletable 要穿过确认 PDU 和高位服务标签。应答服务体只能带这两项。
	purego.RegisterLibFunc(&IecClientLogStatus, handle, "iec_client_log_status")
	// GetServerDirectory(LOG)：MMS GetNameList 对象类 8。buf 每行一个日志名。
	purego.RegisterLibFunc(&IecClientLogNames, handle, "iec_client_log_names")
	// GetLogicalDeviceDirectory：从命名变量列表抽出逻辑节点名。
	purego.RegisterLibFunc(&IecClientLnDir, handle, "iec_client_ln_dir")
	// GetLogicalNodeDirectory。ln 是逻辑节点名；acsi 见 IEC_LN_*；buf 每行一个 MMS 名。ln 只能是 ISO 646 可打印字符。
	purego.RegisterLibFunc(&IecClientLnObjects, handle, "iec_client_ln_objects")
	// 列出数据对象下的数据属性名。
	purego.RegisterLibFunc(&IecClientDataDir, handle, "iec_client_data_dir")
	// GetAllDataValues：读该 LN 下各数据对象 MMS Data（不含报告/GOOSE/SVCB），依次排在 dst。 每个数据对象一条 AccessResult；成功结果必须是 MMS Data 标签。
	purego.RegisterLibFunc(&IecClientReadAll, handle, "iec_client_read_all")
	// 列出该 LN 下各类控制块 MMS 名（GetLogicalNodeDirectory 的汇总）。 7-2 GetAllCBValues 要当前值，用 iec_client_all_cb_values。
	purego.RegisterLibFunc(&IecClientAllCb, handle, "iec_client_all_cb")
	// GetAllCBValues：按控制块读出当前 MMS Data（RptEna/GoEna/SvEna 等），依次排在 dst。
	purego.RegisterLibFunc(&IecClientAllCbValues, handle, "iec_client_all_cb_values")
	// QueryLogByTime。start_ms/stop_ms 是 Unix 秒，与条目时间转成的秒比较。 线上 rangeStart/rangeStop 必须是成对的 6 字节 BinaryTime。
	purego.RegisterLibFunc(&IecClientLogByTime, handle, "iec_client_log_by_time")
	// 控制块 DatSet 第 index 个成员。GoCB / MSVCB / LCB 共用。
	purego.RegisterLibFunc(&IecClientDsRef, handle, "iec_client_ds_ref")
	// 成员在 DatSet 里的序号，从 0 起。
	purego.RegisterLibFunc(&IecClientDsElement, handle, "iec_client_ds_element")
	// GetGoReference：gocb 是 LN$GO$控制块，index 从 0 起，buf 写出数据集成员 MMS 名。
	purego.RegisterLibFunc(&IecClientGooseRef, handle, "iec_client_goose_ref")
	// GetGOOSEElementNumber：member 是数据集成员 MMS 名，index 写出从 0 起的序号。
	purego.RegisterLibFunc(&IecClientGooseElement, handle, "iec_client_goose_element")
	// GetMSVReference / GetUSVReference。svcb 是 LN$MS$ 或 LN$US$ 控制块。
	purego.RegisterLibFunc(&IecClientSvRef, handle, "iec_client_sv_ref")
	// 取采样值数据集成员序号（GetMSVElementNumber / GetUSVElementNumber）。
	purego.RegisterLibFunc(&IecClientSvElement, handle, "iec_client_sv_element")
	// MMS Cancel：取消最近一次确认请求的 invoke。连接仍可用。无未完成请求时失败。
	purego.RegisterLibFunc(&IecClientCancel, handle, "iec_client_cancel")
	// MMS Abort，对应 ACSI Abort。成功后连接不再发请求。
	purego.RegisterLibFunc(&IecClientAbort, handle, "iec_client_abort")
	// MMS Conclude，对应 ACSI Release。成功后连接不再发请求。Conclude-Response 应为空。
	purego.RegisterLibFunc(&IecClientRelease, handle, "iec_client_release")
	// 最近一次客户端错误文本。没有错误时是空串。
	purego.RegisterLibFunc(&IecClientLastError, handle, "iec_client_last_error")
	// 组以太网帧：目的/源 MAC、可选 VLAN、EtherType、9-2 头（APPID、长度、reserved1 仿真位）。 装不下返回 0。frame 输出。
	purego.RegisterLibFunc(&IecEthApdu, handle, "iec_eth_apdu")
	// 同上，vlan_outer 非 0 时先打外层 802.1Q 再打内层（QinQ）。
	purego.RegisterLibFunc(&IecEthApduQinq, handle, "iec_eth_apdu_qinq")
	// 跳过 MAC 和一层或两层 802.1Q（QinQ），核对以太网类型。*off 指向 9-2 头的 APPID。 对不上类型返回 -1。
	purego.RegisterLibFunc(&IecEthFind, handle, "iec_eth_find")
	// 跳过以太网头和 8 字节 9-2 头，得到 APDU。etype 为 IEC_ETH_GOOSE 或 IEC_ETH_SV。 9-2 长度必须覆盖 APDU。无签名时 Reserved1 只能是 0 或仿真位，Reserved2 必须是 0。 62351-6 扩展时 Reserved1 低 12 位是扩展长度，Reserved2 是头 CRC。
	purego.RegisterLibFunc(&IecEthApduBody, handle, "iec_eth_apdu_body")
	// 读 9-2 头的 APPID 和 reserved1 仿真位。源 MAC 组播、长度不对则失败。 无签名时 Reserved1/Reserved2 仍按原规则；带 62351-6 扩展时核 CRC。仿真位认 0x0100 与 0x8000。
	purego.RegisterLibFunc(&IecEth92hdr, handle, "iec_eth_92hdr")
	// 解析一层或两层 802.1Q。返回标签个数 0～2，失败 -1。 outer 第一层 VLAN-ID（QinQ 外层）；inner 第二层，只有一层时 inne。
	purego.RegisterLibFunc(&IecEthVlans, handle, "iec_eth_vlans")
	// 解析最多两层 802.1Q 的完整 TCI（PCP 3 位 + DEI 1 位 + VID 12 位）。 没有该层则对应输出为 0。返回标签个数 0～2，失败 -1。outer/inner 可空。
	purego.RegisterLibFunc(&IecEthTci, handle, "iec_eth_tci")
	// 取出目的/源 MAC（帧前 12 字节）。dst/src 可空。帧短于 12 字节返回 -1。
	purego.RegisterLibFunc(&IecEthMacs, handle, "iec_eth_macs")
	// SCL 的 MAC-Address：AA-BB-… 或冒号分隔。失败返回 -1。
	purego.RegisterLibFunc(&IecParseMac, handle, "iec_parse_mac")
	// SCL 的 APPID：四位十六进制，可带 0x 前缀。失败返回 -1。
	purego.RegisterLibFunc(&IecParseAppid, handle, "iec_parse_appid")
	// 短名：Ed1、Ed2、Ed2.1、Ed2.2；未知返回空串。不要释放。
	purego.RegisterLibFunc(&IecEditionName, handle, "iec_edition_name")
	// SCL 命名空间标签，如 IEC 61850-6:2007B4。未知返回空串。不要释放。
	purego.RegisterLibFunc(&IecEditionNs, handle, "iec_edition_ns")
	// 由短名、数字或 2007B4 这类标签解析。不认识返回 -1。 接受 Ed1 / 1 / 2003 / Ed2.1 / 2.1 / 2007B4 / compat（compat 为 0）。
	purego.RegisterLibFunc(&IecEditionFromName, handle, "iec_edition_from_name")
	// 由 SCL 根元素 version/revision/release 推断（Header 文档版本不要传这里）。 version/revision/release 均可空。无法判断返回 0。
	purego.RegisterLibFunc(&IecEditionFromScl, handle, "iec_edition_from_scl")
	// edition 为 0（兼容）或大于等于 need 时返回非 0。need 用 IEC_EDITION_2 / 2_1 等。
	purego.RegisterLibFunc(&IecEditionAllows, handle, "iec_edition_allows")
	// 该版本是否具备 feat（IEC_FEAT_*）。compat(0) 视为具备已实现的全部能力。
	purego.RegisterLibFunc(&IecEditionHas, handle, "iec_edition_has")
	// 功能短名，如 ResvTms。未知返回空串。
	purego.RegisterLibFunc(&IecEditionFeatName, handle, "iec_edition_feat_name")
	// 该版本已实现能力清单，逗号分隔。静态串，不要释放。
	purego.RegisterLibFunc(&IecEditionFeatures, handle, "iec_edition_features")
	// 本库当前最新通讯档，等于 IEC_EDITION_LATEST（Ed2.2）。
	purego.RegisterLibFunc(&IecEditionLatest, handle, "iec_edition_latest")
	// 支持的通讯大版本个数：Ed1、Ed2、Ed2.1、Ed2.2（不含 compat）。
	purego.RegisterLibFunc(&IecEditionCount, handle, "iec_edition_count")
	// 第 index 个大版本的数值。0=Ed1，1=Ed2，2=Ed2.1，3=Ed2.2。越界返回 -1。
	purego.RegisterLibFunc(&IecEditionAt, handle, "iec_edition_at")
	// 短名清单，逗号分隔：Ed1,Ed2,Ed2.1,Ed2.2。静态串，不要释放。
	purego.RegisterLibFunc(&IecEditionNames, handle, "iec_edition_names")
	// 整套 8-1/9-2 是否向下兼容。61850 各大版不是，固定返回 0。 因此不能靠“填最新就能连旧装置”；空模型/新客户端仍默认最新档，对 Ed1 必须显式设短名。
	purego.RegisterLibFunc(&IecEditionBackwardOk, handle, "iec_edition_backward_ok")
	// newer 的 MMS 可选属性是否覆盖 older（Ed2.1 与 Ed2.2 视为同一档）。
	purego.RegisterLibFunc(&IecEditionMmsSuperset, handle, "iec_edition_mms_superset")
	// GOOSE/SV 编码是否同一档：仅自身相等，或 Ed2.1↔Ed2.2。compat 视为可试。
	purego.RegisterLibFunc(&IecEditionWireCompat, handle, "iec_edition_wire_compat")
	loaded = true
	return nil
}

/* 库版本串，对应 iec_version。 */
func Version() (string, error) {
	if err := lib(); err != nil {
		return "", err
	}
	return fnVersion(), nil
}

/* 模型句柄。Destroy 对应 iec_model_destroy。 */
type Model struct{ h unsafe.Pointer }

/* 创建空模型，随后 LoadFile 装 SCL。 */
func NewModel() (*Model, error) {
	if err := lib(); err != nil {
		return nil, err
	}
	h := fnModelCreate()
	if h == nil {
		return nil, fmt.Errorf("iec_model_create")
	}
	return &Model{h: h}, nil
}

/* 释放模型及报告缓冲、日志副本。 */
func (m *Model) Destroy() {
	if m != nil && m.h != nil {
		fnModelDestroy(m.h)
		m.h = nil
	}
}

/* 交给未封装的 iec_*：purego 绑定后第一个参数用这个指针。 */
func (m *Model) Handle() unsafe.Pointer {
	if m == nil {
		return nil
	}
	return m.h
}

/* 从 SCL 文件建 LN$FC$DO 树。path 用操作系统本地编码。 */
func (m *Model) LoadFile(path string) error {
	if err := lib(); err != nil {
		return err
	}
	rc := fnLoadFile(m.h, path)
	if rc != 0 {
		return fmt.Errorf("%s", fnStrerror(rc))
	}
	return nil
}

/* 从 SCL 文件装入指定 IED 和 AccessPoint。ied/ap 空表示第一个。 */
func (m *Model) LoadFileIed(path, ied, ap string) error {
	if err := lib(); err != nil {
		return err
	}
	rc := fnLoadFileIed(m.h, path, ied, ap)
	if rc != 0 {
		return fmt.Errorf("%s", fnStrerror(rc))
	}
	return nil
}

/* 改 GetServerStatus。logical/physical 只能是 0～3。 */
func (m *Model) SetStatus(logical, physical uint32) error {
	if err := lib(); err != nil {
		return err
	}
	rc := fnSetStatus(m.h, logical, physical)
	if rc != 0 {
		return fmt.Errorf("%s", fnStrerror(rc))
	}
	return nil
}

/* 逻辑设备个数，对应 MMS 域名个数。 */
func (m *Model) DomainCount() int {
	return int(fnDomainCount(m.h))
}

/* 第 index 个域名，从 0 起。 */
func (m *Model) DomainName(index int) string {
	return fnDomainName(m.h, int32(index))
}

/* 指定逻辑设备下的逻辑节点个数。domain 空串表示第一个 LD。 */
func (m *Model) LnCount(domain string) int {
	return int(fnLnCount(m.h, domain))
}

/* 第 index 个逻辑节点。找不到返回 nil。 */
func (m *Model) LnAt(domain string, index int) *Node {
	h := fnLnAt(m.h, domain, int32(index))
	if h == nil {
		return nil
	}
	return &Node{h: h}
}

/* 指定逻辑设备下的数据集个数。domain 空串表示第一个 LD。 */
func (m *Model) DatasetCount(domain string) int {
	return int(fnDatasetCount(m.h, domain))
}

/* 第 index 个数据集 MMS 名 LN$name。 */
func (m *Model) DatasetItem(domain string, index int) (string, error) {
	buf := make([]byte, 160)
	rc := fnDatasetItem(m.h, domain, int32(index), &buf[0], uintptr(len(buf)))
	if rc != 0 {
		return "", fmt.Errorf("%s", fnStrerror(rc))
	}
	n := 0
	for n < len(buf) && buf[n] != 0 {
		n++
	}
	return string(buf[:n]), nil
}

/* 数据集成员个数。item 形如 LN$name。 */
func (m *Model) DatasetMemberCount(domain, item string) int {
	return int(fnDatasetMemberCount(m.h, domain, item))
}

/* 第 index 个数据集成员。找不到返回 nil。 */
func (m *Model) DatasetMemberAt(domain, item string, index int) *Node {
	h := fnDatasetMemberAt(m.h, domain, item, int32(index))
	if h == nil {
		return nil
	}
	return &Node{h: h}
}

/* 非 0 表示 CreateDataSet 建的可删数据集。 */
func (m *Model) DatasetDynamic(domain, item string) int {
	return int(fnDatasetDynamic(m.h, domain, item))
}

/* 装置侧 CreateDataSet。members 是 MMS 成员名。 */
func (m *Model) DatasetCreate(domain, item string, members []string) error {
	var arr unsafe.Pointer
	bufs := make([][]byte, len(members))
	ptrs := make([]unsafe.Pointer, len(members))
	for i, s := range members {
		bufs[i] = append([]byte(s), 0)
		ptrs[i] = unsafe.Pointer(&bufs[i][0])
	}
	if len(ptrs) > 0 {
		arr = unsafe.Pointer(&ptrs[0])
	}
	rc := fnDatasetCreate(m.h, domain, item, arr, int32(len(members)))
	runtime.KeepAlive(bufs)
	runtime.KeepAlive(ptrs)
	return goErr(rc)
}

/* 装置侧 DeleteDataSet。只能删动态数据集。 */
func (m *Model) DatasetDelete(domain, item string) error {
	return goErr(fnDatasetDelete(m.h, domain, item))
}

/* 装置侧改预配置数据集的成员。members 是 MMS 成员名。 */
func (m *Model) DatasetModify(domain, item string, members []string) error {
	var arr unsafe.Pointer
	bufs := make([][]byte, len(members))
	ptrs := make([]unsafe.Pointer, len(members))
	for i, s := range members {
		bufs[i] = append([]byte(s), 0)
		ptrs[i] = unsafe.Pointer(&bufs[i][0])
	}
	if len(ptrs) > 0 {
		arr = unsafe.Pointer(&ptrs[0])
	}
	rc := fnDatasetModify(m.h, domain, item, arr, int32(len(members)))
	runtime.KeepAlive(bufs)
	runtime.KeepAlive(ptrs)
	return goErr(rc)
}

/* 装置侧 GetDataSetValues。返回写入 dst 的字节数。 */
func (m *Model) DatasetRead(domain, item string, dst []byte) (int, error) {
	var n uintptr
	var p *byte
	if len(dst) > 0 {
		p = &dst[0]
	}
	rc := fnDatasetRead(m.h, domain, item, p, uintptr(len(dst)), &n)
	return int(n), goErr(rc)
}

/* 把多行名字读进 Go 字符串。 */
func modelBuf(fn func(*byte, uintptr) int32, cap int) (string, error) {
	buf := make([]byte, cap)
	rc := fn(&buf[0], uintptr(cap))
	if rc != 0 {
		return "", goErr(rc)
	}
	n := 0
	for n < cap && buf[n] != 0 {
		n++
	}
	return string(buf[:n]), nil
}

/* 装置侧 GetNameList。 */
func (m *Model) Names(domain string, nameClass int) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnModelNames(m.h, domain, int32(nameClass), p, cap) }, 8192)
}

/* 装置侧 GetServerDirectory。 */
func (m *Model) ServerDir() (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnServerDir(m.h, p, cap) }, 4096)
}

/* 装置侧 GetLogicalDeviceDirectory。 */
func (m *Model) LnDir(domain string) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnLnDir(m.h, domain, p, cap) }, 4096)
}

/* 装置侧 GetLogicalNodeDirectory。 */
func (m *Model) LnObjects(domain, ln string, acsi int) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnLnObjects(m.h, domain, ln, int32(acsi), p, cap) }, 8192)
}

/* 装置侧 GetDataSetDirectory。 */
func (m *Model) DatasetDir(domain, item string) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnDatasetDir(m.h, domain, item, p, cap) }, 4096)
}

/* 装置侧 GetDataDirectory。 */
func (m *Model) DataDir(domain, item string) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnDataDir(m.h, domain, item, p, cap) }, 4096)
}

/* 装置侧 GetDataDefinition 种类短名。 */
func (m *Model) DataDef(domain, item string) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnDataDef(m.h, domain, item, p, cap) }, 64)
}

/* 装置侧 GetDataDefinition 文本。 */
func (m *Model) DataDefText(domain, item string) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnDataDefText(m.h, domain, item, p, cap) }, 4096)
}

/* 装置侧 GetDataValues。 */
func (m *Model) DataRead(domain, item string, dst []byte) (int, error) {
	var n uintptr
	var p *byte
	if len(dst) > 0 {
		p = &dst[0]
	}
	rc := fnDataRead(m.h, domain, item, p, uintptr(len(dst)), &n)
	return int(n), goErr(rc)
}

/* 装置侧 SetDataValues。 */
func (m *Model) DataWrite(domain, item string, values []byte) error {
	var p *byte
	if len(values) > 0 {
		p = &values[0]
	}
	return goErr(fnDataWrite(m.h, domain, item, p, uintptr(len(values))))
}

/* 装置侧 GetAllDataValues。 */
func (m *Model) ReadAll(domain, ln string, dst []byte) (int, error) {
	var n uintptr
	var p *byte
	if len(dst) > 0 {
		p = &dst[0]
	}
	rc := fnReadAll(m.h, domain, ln, p, uintptr(len(dst)), &n)
	return int(n), goErr(rc)
}

/* 列出该 LN 下各类控制块 MMS 名。 */
func (m *Model) AllCb(domain, ln string) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnAllCb(m.h, domain, ln, p, cap) }, 4096)
}

/* 装置侧 GetAllCBValues。 */
func (m *Model) AllCbValues(domain, ln string, dst []byte) (int, error) {
	var n uintptr
	var p *byte
	if len(dst) > 0 {
		p = &dst[0]
	}
	rc := fnAllCbValues(m.h, domain, ln, p, uintptr(len(dst)), &n)
	return int(n), goErr(rc)
}

/* 可控对象个数。没开 GetDirectory 返回 0。 */
func (m *Model) ControlCount() int { return int(fnControlCount(m.h)) }

/* 第 index 个可控对象引用。 */
func (m *Model) ControlRef(index int) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnControlRef(m.h, int32(index), p, cap) }, 160)
}

/* 读选择状态。 */
func (m *Model) ControlSelected(ref string) (int, uint32, error) {
	var sel int32
	var owner uint32
	rc := fnControlSelected(m.h, ref, &sel, &owner)
	return int(sel), owner, goErr(rc)
}

/* 选择剩余毫秒。 */
func (m *Model) ControlRemainMs(ref string) (int, error) {
	rc := fnControlRemainMs(m.h, ref)
	if rc < 0 {
		return 0, goErr(rc)
	}
	return int(rc), nil
}

/* TimeActivatedOperate 是否还在等 operTm。 */
func (m *Model) ControlTimed(ref string) (int, error) {
	var pending int32
	rc := fnControlTimed(m.h, ref, &pending)
	return int(pending), goErr(rc)
}

/* 读出挂起的 operTm。 */
func (m *Model) ControlOperTm(ref string) ([8]byte, error) {
	var tm [8]byte
	rc := fnControlOperTm(m.h, ref, &tm[0])
	return tm, goErr(rc)
}

/* TimeActivatedOperate 剩余秒。 */
func (m *Model) ControlTimedRemainS(ref string) (int, error) {
	rc := fnControlTimedRemainS(m.h, ref)
	if rc < 0 {
		return 0, goErr(rc)
	}
	return int(rc), nil
}

/* 读 ctlModel。 */
func (m *Model) ControlModel(ref string) (int, error) {
	var cm int32
	rc := fnControlModel(m.h, ref, &cm)
	return int(cm), goErr(rc)
}

/* 取代是否生效。 */
func (n *Node) SubOn() bool {
	if n == nil || n.h == nil {
		return false
	}
	return fnNodeSubOn(n.h) != 0
}

/* 读取代品质。 */
func (n *Node) SubQuality() (uint16, error) {
	var q uint16
	if n == nil || n.h == nil {
		return 0, fmt.Errorf("node is null")
	}
	rc := fnNodeSubQuality(n.h, &q)
	return q, goErr(rc)
}

func goCString(buf []byte) string {
	n := 0
	for n < len(buf) && buf[n] != 0 {
		n++
	}
	return string(buf[:n])
}

/* 装置侧 Identify。 */
func (m *Model) Identify() (string, string, string, error) {
	vendor := make([]byte, 64)
	mdl := make([]byte, 64)
	rev := make([]byte, 80)
	rc := fnIdentify(m.h, &vendor[0], uintptr(len(vendor)), &mdl[0], uintptr(len(mdl)), &rev[0], uintptr(len(rev)))
	return goCString(vendor), goCString(mdl), goCString(rev), goErr(rc)
}

/* 装置侧 GetServerStatus。 */
func (m *Model) Status() (uint32, uint32, error) {
	var logical, physical uint32
	rc := fnStatus(m.h, &logical, &physical)
	return logical, physical, goErr(rc)
}

/* 控制块 DatSet 第 index 个成员。 */
func (m *Model) DsRef(domain, cb string, index int) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnDsRef(m.h, domain, cb, int32(index), p, cap) }, 160)
}

/* GetGoReference。 */
func (m *Model) GooseRef(domain, gocb string, index int) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnGooseRef(m.h, domain, gocb, int32(index), p, cap) }, 160)
}

/* GetMSVReference / GetUSVReference。 */
func (m *Model) SvRef(domain, svcb string, index int) (string, error) {
	return modelBuf(func(p *byte, cap uintptr) int32 { return fnSvRef(m.h, domain, svcb, int32(index), p, cap) }, 160)
}

/* 装置侧 Journal 状态。 */
func (m *Model) LogStatus(name string) (uint32, error) {
	var n uint32
	rc := fnLogStatus(m.h, name, &n)
	return n, goErr(rc)
}

/* 装置侧 SetDataSetValues。 */
func (m *Model) DatasetWrite(domain, item string, values []byte) error {
	var p *byte
	if len(values) > 0 {
		p = &values[0]
	}
	return goErr(fnDatasetWrite(m.h, domain, item, p, uintptr(len(values))))
}

/* 数据叶子。生命周期跟模型走，不要单独释放。 */
type Node struct{ h unsafe.Pointer }

/* 按 LD/LN.DO.DA 查找叶子。找不到返回 nil。 */
func (m *Model) Find(ref string) *Node {
	h := fnFind(m.h, ref)
	if h == nil {
		return nil
	}
	return &Node{h: h}
}

/* 模型里报告控制块实例个数。 */
func (m *Model) ReportCount() int { return int(fnReportCount(m.h)) }

/* 第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name。 */
func (m *Model) ReportItem(index int) (string, error) {
	buf := make([]byte, 160)
	rc := fnReportItem(m.h, int32(index), &buf[0], uintptr(len(buf)))
	if rc != 0 {
		return "", fmt.Errorf("%s", fnStrerror(rc))
	}
	n := 0
	for n < len(buf) && buf[n] != 0 {
		n++
	}
	return string(buf[:n]), nil
}

/* 第 index 个报告实例的 DatSet（SCL datSet 名）。 */
func (m *Model) ReportDatset(index int) string {
	return fnReportDatset(m.h, int32(index))
}

/* 第 index 个报告实例的 ConfRev。 */
func (m *Model) ReportConfRev(index int) uint32 {
	return fnReportConfRev(m.h, int32(index))
}

/* 第 index 个报告实例是否已使能。 */
func (m *Model) ReportEnabled(index int) int {
	return int(fnReportEnabled(m.h, int32(index)))
}

/* 装置侧读第 index 个报告实例当前各属性。info 指向 IecRcbInfo 布局的缓冲。 */
func (m *Model) ReportInfo(index int, info unsafe.Pointer) error {
	rc := fnReportInfo(m.h, int32(index), info)
	if rc != 0 {
		return fmt.Errorf("%s", fnStrerror(rc))
	}
	return nil
}

func goErr(rc int32) error {
	if rc != 0 {
		return fmt.Errorf("%s", fnStrerror(rc))
	}
	return nil
}

/* 写报告可选字段。已使能时失败。 */
func (m *Model) ReportSetOptflds(index int, bits uint32) error {
	return goErr(fnReportSetOptflds(m.h, int32(index), bits))
}

/* 写报告触发条件。已使能时失败。 */
func (m *Model) ReportSetTrgops(index int, bits uint32) error {
	return goErr(fnReportSetTrgops(m.h, int32(index), bits))
}

/* 写报告缓冲等待时间。已使能时失败。 */
func (m *Model) ReportSetBuftm(index int, ms uint32) error {
	return goErr(fnReportSetBuftm(m.h, int32(index), ms))
}

/* 写报告完整性周期。已使能时失败。 */
func (m *Model) ReportSetIntgpd(index int, ms uint32) error {
	return goErr(fnReportSetIntgpd(m.h, int32(index), ms))
}

/* 写报告标识。已使能时失败。 */
func (m *Model) ReportSetRptid(index int, rptid string) error {
	return goErr(fnReportSetRptid(m.h, int32(index), rptid))
}

/* 改报告数据集。已使能时失败。 */
func (m *Model) ReportSetDatset(index int, datset string) error {
	return goErr(fnReportSetDatset(m.h, int32(index), datset))
}

/* 预留报告实例。 */
func (m *Model) ReportReserve(index int, resvTms int32, clientID uint32) error {
	return goErr(fnReportReserve(m.h, int32(index), resvTms, clientID))
}

/* 读报告预留。 */
func (m *Model) ReportReserved(index int) (int32, error) {
	var v int32
	if err := goErr(fnReportReserved(m.h, int32(index), &v)); err != nil {
		return 0, err
	}
	return v, nil
}

/* 模型里 GOOSE 控制块个数。 */
func (m *Model) GooseCount() int { return int(fnGooseCount(m.h)) }

/* 第 index 个 GoCB 的 GoID。 */
func (m *Model) GooseId(index int) string {
	return fnGooseId(m.h, int32(index))
}

/* 第 index 个 GoCB 的 MMS 名 LN$GO$name。 */
func (m *Model) GooseItem(index int) (string, error) {
	buf := make([]byte, 160)
	rc := fnGooseItem(m.h, int32(index), &buf[0], uintptr(len(buf)))
	if rc != 0 {
		return "", fmt.Errorf("%s", fnStrerror(rc))
	}
	n := 0
	for n < len(buf) && buf[n] != 0 {
		n++
	}
	return string(buf[:n]), nil
}

/* 第 index 个 GoCB 的 DatSet（SCL datSet 名）。 */
func (m *Model) GooseDatset(index int) string {
	return fnGooseDatset(m.h, int32(index))
}

/* 第 index 个 GoCB 的 ConfRev。 */
func (m *Model) GooseConfRev(index int) uint32 {
	return fnGooseConfRev(m.h, int32(index))
}

/* 第 index 个 GoCB 是否正在发布。 */
func (m *Model) GooseEnabled(index int) int {
	return int(fnGooseEnabled(m.h, int32(index)))
}

/* 第 index 个 GoCB 当前 stNum。 */
func (m *Model) GooseStNum(index int) uint32 {
	return fnGooseStNum(m.h, int32(index))
}

/* 第 index 个 GoCB 当前 sqNum。 */
func (m *Model) GooseSqNum(index int) uint32 {
	return fnGooseSqNum(m.h, int32(index))
}

/* 装置侧读第 index 个 GoCB 当前各属性。info 指向 IecGoCbInfo 布局的缓冲。 */
func (m *Model) GooseInfo(index int, info unsafe.Pointer) error {
	rc := fnGooseInfo(m.h, int32(index), info)
	if rc != 0 {
		return fmt.Errorf("%s", fnStrerror(rc))
	}
	return nil
}

/* 写 GOOSE 最短重传间隔。正在发布时失败。 */
func (m *Model) GooseSetMinMs(index int, ms uint32) error {
	return goErr(fnGooseSetMinMs(m.h, int32(index), ms))
}

/* 写 GOOSE 心跳间隔。正在发布时失败。 */
func (m *Model) GooseSetMaxMs(index int, ms uint32) error {
	return goErr(fnGooseSetMaxMs(m.h, int32(index), ms))
}

/* 写 GoID。正在发布时失败。 */
func (m *Model) GooseSetId(index int, goid string) error {
	return goErr(fnGooseSetId(m.h, int32(index), goid))
}

/* 改 GOOSE 数据集。正在发布时失败。 */
func (m *Model) GooseSetDatset(index int, datset string) error {
	return goErr(fnGooseSetDatset(m.h, int32(index), datset))
}

/* 模型里采样值控制块个数（含单播）。 */
func (m *Model) SvCount() int { return int(fnSvCount(m.h)) }

/* 第 index 个 SvCB 的 svID。 */
func (m *Model) SvId(index int) string {
	return fnSvId(m.h, int32(index))
}

/* 第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name。 */
func (m *Model) SvItem(index int) (string, error) {
	buf := make([]byte, 160)
	rc := fnSvItem(m.h, int32(index), &buf[0], uintptr(len(buf)))
	if rc != 0 {
		return "", fmt.Errorf("%s", fnStrerror(rc))
	}
	n := 0
	for n < len(buf) && buf[n] != 0 {
		n++
	}
	return string(buf[:n]), nil
}

/* 第 index 个 SvCB 的 DatSet（SCL datSet 名）。 */
func (m *Model) SvDatset(index int) string {
	return fnSvDatset(m.h, int32(index))
}

/* 第 index 个 SvCB 的 ConfRev。 */
func (m *Model) SvConfRev(index int) uint32 {
	return fnSvConfRev(m.h, int32(index))
}

/* 第 index 个 SvCB 是否正在发布。 */
func (m *Model) SvEnabled(index int) int {
	return int(fnSvEnabled(m.h, int32(index)))
}

/* 第 index 个 SvCB 当前 smpCnt。 */
func (m *Model) SvSmpCnt(index int) int {
	return int(fnSvSmpCnt(m.h, int32(index)))
}

/* 第 index 个 SvCB 的 SmpRate。 */
func (m *Model) SvSmpRate(index int) int {
	return int(fnSvSmpRate(m.h, int32(index)))
}

/* 第 index 个 SvCB 的 SmpMod。 */
func (m *Model) SvSmpMod(index int) int {
	return int(fnSvSmpMod(m.h, int32(index)))
}

/* 第 index 个 SvCB 的 noASDU。 */
func (m *Model) SvNoasdu(index int) int {
	return int(fnSvNoasdu(m.h, int32(index)))
}

/* 装置侧读第 index 个 SvCB 当前各属性。info 指向 IecSvCbInfo 布局的缓冲。 */
func (m *Model) SvInfo(index int, info unsafe.Pointer) error {
	rc := fnSvInfo(m.h, int32(index), info)
	if rc != 0 {
		return fmt.Errorf("%s", fnStrerror(rc))
	}
	return nil
}

/* 写采样率。正在发布时失败。 */
func (m *Model) SvSetSmpRate(index int, rate uint32) error {
	return goErr(fnSvSetSmpRate(m.h, int32(index), rate))
}

/* 写 svID。正在发布时失败。 */
func (m *Model) SvSetId(index int, svid string) error {
	return goErr(fnSvSetId(m.h, int32(index), svid))
}

/* 写采样模式。Ed1 失败。 */
func (m *Model) SvSetSmpMod(index int, mod uint32) error {
	return goErr(fnSvSetSmpMod(m.h, int32(index), mod))
}

/* 写采样同步标识。正在发布时失败。 */
func (m *Model) SvSetSmpSynch(index int, synch uint32) error {
	return goErr(fnSvSetSmpSynch(m.h, int32(index), synch))
}

/* 改采样值数据集。正在发布时失败。 */
func (m *Model) SvSetDatset(index int, datset string) error {
	return goErr(fnSvSetDatset(m.h, int32(index), datset))
}

/* 预留单播采样值。 */
func (m *Model) SvReserve(index int, on int, clientID uint32) error {
	return goErr(fnSvReserve(m.h, int32(index), int32(on), clientID))
}

/* 读单播采样值预留。 */
func (m *Model) SvReserved(index int) (int, error) {
	var v int32
	if err := goErr(fnSvReserved(m.h, int32(index), &v)); err != nil {
		return 0, err
	}
	return int(v), nil
}

/* 模型里日志控制块个数。 */
func (m *Model) LcbCount() int { return int(fnLcbCount(m.h)) }

/* 第 index 个 LCB 的 LogRef（SCL logName）。 */
func (m *Model) LcbId(index int) string {
	return fnLcbId(m.h, int32(index))
}

/* 第 index 个 LCB 的 MMS 名 LN$LG$name。 */
func (m *Model) LcbItem(index int) (string, error) {
	buf := make([]byte, 160)
	rc := fnLcbItem(m.h, int32(index), &buf[0], uintptr(len(buf)))
	if rc != 0 {
		return "", fmt.Errorf("%s", fnStrerror(rc))
	}
	n := 0
	for n < len(buf) && buf[n] != 0 {
		n++
	}
	return string(buf[:n]), nil
}

/* 第 index 个 LCB 的 DatSet（SCL datSet 名）。 */
func (m *Model) LcbDatset(index int) string {
	return fnLcbDatset(m.h, int32(index))
}

/* 第 index 个 LCB 是否记日志。 */
func (m *Model) LcbEnabled(index int) int {
	return int(fnLcbEnabled(m.h, int32(index)))
}

/* 装置侧打开或关闭日志记录。 */
func (m *Model) LcbEnable(index int, enabled int) error {
	rc := fnLcbEnable(m.h, int32(index), int32(enabled))
	if rc != 0 {
		return fmt.Errorf("%s", fnStrerror(rc))
	}
	return nil
}

/* 装置侧读第 index 个 LCB 当前各属性。info 指向 IecLcbInfo 布局的缓冲。 */
func (m *Model) LcbInfo(index int, info unsafe.Pointer) error {
	rc := fnLcbInfo(m.h, int32(index), info)
	if rc != 0 {
		return fmt.Errorf("%s", fnStrerror(rc))
	}
	return nil
}

/* 写日志触发条件。正在记日志时失败。 */
func (m *Model) LcbSetTrgops(index int, bits uint32) error {
	return goErr(fnLcbSetTrgops(m.h, int32(index), bits))
}

/* 写日志完整性周期。正在记日志时失败。 */
func (m *Model) LcbSetIntgpd(index int, ms uint32) error {
	return goErr(fnLcbSetIntgpd(m.h, int32(index), ms))
}

/* 写日志缓冲等待时间。正在记日志时失败。 */
func (m *Model) LcbSetBuftm(index int, ms uint32) error {
	return goErr(fnLcbSetBuftm(m.h, int32(index), ms))
}

/* 改日志数据集。正在记日志时失败。 */
func (m *Model) LcbSetDatset(index int, datset string) error {
	return goErr(fnLcbSetDatset(m.h, int32(index), datset))
}

/* 写日志引用。正在记日志时失败。 */
func (m *Model) LcbSetLogref(index int, logref string) error {
	return goErr(fnLcbSetLogref(m.h, int32(index), logref))
}

/* 写日志可选字段。正在记日志时失败。 */
func (m *Model) LcbSetOptflds(index int, bits uint32) error {
	return goErr(fnLcbSetOptflds(m.h, int32(index), bits))
}

/* 向指定进程内日志追加一条文本。 */
func (m *Model) LogWrite(name, text string) error {
	return goErr(fnLogWrite(m.h, name, text))
}

/* 读指定进程内日志当前条数。 */
func (m *Model) LogCount(name string) int {
	return int(fnLogCount(m.h, name))
}

func logBuf(fn func(*byte, uintptr) int32, cap int) (string, error) {
	if cap < 2 {
		cap = 256
	}
	buf := make([]byte, cap)
	rc := fn(&buf[0], uintptr(cap))
	if rc != 0 {
		return "", goErr(rc)
	}
	n := 0
	for n < len(buf) && buf[n] != 0 {
		n++
	}
	return string(buf[:n]), nil
}

/* 装置侧读全部日志注解。 */
func (m *Model) LogRead(name string) (string, error) {
	return logBuf(func(p *byte, cap uintptr) int32 { return fnLogRead(m.h, name, p, cap) }, 4096)
}

/* 装置侧 QueryLogAfter。 */
func (m *Model) LogAfter(name string, entry []byte) (string, error) {
	return logBuf(func(p *byte, cap uintptr) int32 {
		var e *byte
		if len(entry) > 0 {
			e = &entry[0]
		}
		return fnLogAfter(m.h, name, e, uintptr(len(entry)), p, cap)
	}, 4096)
}

/* 装置侧 QueryLogByTime。 */
func (m *Model) LogByTime(name string, startMs, stopMs uint32) (string, error) {
	return logBuf(func(p *byte, cap uintptr) int32 { return fnLogByTime(m.h, name, startMs, stopMs, p, cap) }, 4096)
}

/* 装置侧 initializeJournal。 */
func (m *Model) LogClear(name string) error {
	return goErr(fnLogClear(m.h, name))
}

/* 进程内日志名，每行一个。 */
func (m *Model) LogNames() (string, error) {
	return logBuf(func(p *byte, cap uintptr) int32 { return fnLogNames(m.h, p, cap) }, 4096)
}

/* 进程内文件个数。 */
func (m *Model) FileCount() int {
	return int(fnFileCount(m.h))
}

/* 装置侧 ObtainFile。源必须已在本进程。 */
func (m *Model) FileObtain(source, dest string) error {
	return goErr(fnFileObtain(m.h, source, dest))
}

/* FileRead 一块上限。n 为 0 恢复 4096。 */
func (m *Model) SetFileChunk(n uintptr) error {
	return goErr(fnSetFileChunk(m.h, n))
}

/* 当前 FileRead 块长。 */
func (m *Model) FileChunk() uintptr {
	return fnFileChunk(m.h)
}

/* ObtainFile 忙时排队。缺省关闭。 */
func (m *Model) SetObtainQueue(on int) error {
	return goErr(fnSetObtainQueue(m.h, int32(on)))
}

/* ObtainFile 排队是否打开。 */
func (m *Model) ObtainQueue() int {
	return int(fnObtainQueue(m.h))
}

/* 第 index 个进程内文件名。 */
func (m *Model) FileName(index int) (string, error) {
	buf := make([]byte, 160)
	rc := fnFileName(m.h, int32(index), &buf[0], uintptr(len(buf)))
	if rc != 0 {
		return "", goErr(rc)
	}
	n := 0
	for n < len(buf) && buf[n] != 0 {
		n++
	}
	return string(buf[:n]), nil
}

/* 进程内文件目录。 */
func (m *Model) FileDir() (string, error) {
	return logBuf(func(p *byte, cap uintptr) int32 { return fnFileDir(m.h, p, cap) }, 4096)
}

/* 读文件长度和 lastModified。 */
func (m *Model) FileAttr(name string) (uint32, uint32, error) {
	var size, mtime uint32
	rc := fnFileAttr(m.h, name, &size, &mtime)
	return size, mtime, goErr(rc)
}

/* 装置侧读定值组控制块当前各属性。info 指向 IecSgCbInfo 布局的缓冲。 */
func (m *Model) SgcbInfo(info unsafe.Pointer) error {
	rc := fnSgcbInfo(m.h, info)
	if rc != 0 {
		return fmt.Errorf("%s", fnStrerror(rc))
	}
	return nil
}

/* 写布尔叶子，对应 iec_node_set_bool。 */
func (n *Node) SetBool(v bool) error {
	b := int32(0)
	if v {
		b = 1
	}
	rc := fnSetBool(n.h, b)
	if rc != 0 {
		return fmt.Errorf("%s", fnStrerror(rc))
	}
	return nil
}

/* 读布尔叶子，对应 iec_node_get_bool。 */
func (n *Node) Bool() (bool, error) {
	var v int32
	rc := fnGetBool(n.h, &v)
	if rc != 0 {
		return false, fmt.Errorf("%s", fnStrerror(rc))
	}
	return v != 0, nil
}
