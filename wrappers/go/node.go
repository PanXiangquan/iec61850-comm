package iec61850

/* 数据叶子上的整数、字符串和取代接口。布尔/浮点仍在 iec61850.go。 */

import "unsafe"

/* 写有符号整数叶子。 */
func (n *Node) SetInt(v int32) error {
	return goErr(IecNodeSetInt(n.h, v))
}

/* 读有符号整数叶子。 */
func (n *Node) Int() (int32, error) {
	var v int32
	rc := IecNodeGetInt(n.h, unsafe.Pointer(&v))
	return v, goErr(rc)
}

/* 写无符号整数叶子。 */
func (n *Node) SetUint(v uint32) error {
	return goErr(IecNodeSetUint(n.h, v))
}

/* 读无符号整数叶子。 */
func (n *Node) Uint() (uint32, error) {
	var v uint32
	rc := IecNodeGetUint(n.h, unsafe.Pointer(&v))
	return v, goErr(rc)
}

/* 写浮点叶子。 */
func (n *Node) SetFloat(v float32) error {
	return goErr(IecNodeSetFloat(n.h, v))
}

/* 读浮点叶子。 */
func (n *Node) Float() (float32, error) {
	var v float32
	rc := IecNodeGetFloat(n.h, unsafe.Pointer(&v))
	return v, goErr(rc)
}

/* 写可见字符串叶子。 */
func (n *Node) SetVis(text string) error {
	return goErr(IecNodeSetVis(n.h, text))
}

/* 读可见字符串叶子。 */
func (n *Node) Vis() string { return IecNodeVis(n.h) }

/* 写 Unicode255 叶子。 */
func (n *Node) SetUtf8(text string) error {
	return goErr(fnSetUtf8(n.h, text))
}

/* 读 Unicode255 叶子。 */
func (n *Node) Utf8() (string, error) {
	buf := make([]byte, 256)
	rc := fnGetUtf8(n.h, &buf[0], uintptr(len(buf)))
	return cstrBuf(buf), goErr(rc)
}

/* 取代布尔过程值。 */
func (n *Node) SubstituteBool(enabled, value bool, quality uint16) error {
	e, v := int32(0), int32(0)
	if enabled {
		e = 1
	}
	if value {
		v = 1
	}
	return goErr(IecNodeSubstituteBool(n.h, e, v, quality))
}

/* 打开或关闭第 index 个报告实例。 */
func (m *Model) ReportEnable(index int, enabled bool, clientID uint32) error {
	v := int32(0)
	if enabled {
		v = 1
	}
	return goErr(IecReportEnable(m.h, int32(index), v, clientID))
}

/* 触发第 index 个报告实例总召。 */
func (m *Model) ReportGi(index int) error {
	return goErr(IecReportGi(m.h, int32(index)))
}

/* 打开或关闭第 index 个 GoCB。 */
func (m *Model) GooseEnable(index int, enabled bool) error {
	v := int32(0)
	if enabled {
		v = 1
	}
	return goErr(IecGooseEnable(m.h, int32(index), v))
}

/* 打开或关闭第 index 个 SvCB。 */
func (m *Model) SvEnable(index int, enabled bool) error {
	v := int32(0)
	if enabled {
		v = 1
	}
	return goErr(IecSvEnable(m.h, int32(index), v))
}

/* 按调用方节拍发一帧采样值。 */
func (m *Model) SvPublish(index int) error {
	return goErr(IecSvPublish(m.h, int32(index)))
}

/* 推进报告、GOOSE、SV 和日志节拍。 */
func (m *Model) RuntimeTick(nowMs uint32) {
	IecRuntimeTick(m.h, nowMs)
}
