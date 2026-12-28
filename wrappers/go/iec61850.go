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
	fnSgcbInfo     func(unsafe.Pointer, unsafe.Pointer) int32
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
	purego.RegisterLibFunc(&fnSgcbInfo, handle, "iec_sgcb_info")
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
