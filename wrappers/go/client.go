package iec61850

/* MMS 客户端。Connect 完成关联后才能读写。 */

import (
	"fmt"
	"unsafe"
)

/* 客户端句柄。Destroy 对应 iec_client_destroy。 */
type Client struct{ h unsafe.Pointer }

func cstrBuf(buf []byte) string {
	n := 0
	for n < len(buf) && buf[n] != 0 {
		n++
	}
	return string(buf[:n])
}

func bufPtr(buf []byte) unsafe.Pointer {
	if len(buf) == 0 {
		return nil
	}
	return unsafe.Pointer(&buf[0])
}

/* 创建 MMS 客户端。失败返回错误。 */
func NewClient() (*Client, error) {
	if err := lib(); err != nil {
		return nil, err
	}
	h := IecClientCreate()
	if h == nil {
		return nil, fmt.Errorf("iec_client_create")
	}
	return &Client{h: h}, nil
}

/* 交给未封装的 IecClient* 时用这个句柄。 */
func (c *Client) Handle() unsafe.Pointer { return c.h }

/* 把认证口令写入关联请求。 */
func (c *Client) SetPassword(password string) error {
	return goErr(IecClientSetPassword(c.h, password))
}

/* 8-1 OSI 选择子。 */
func (c *Client) SetOsi(tsel, ssel, psel, apTitle string, aeQual int) error {
	return goErr(IecClientSetOsi(c.h, tsel, ssel, psel, apTitle, int32(aeQual)))
}

/* 对端装置的 61850 版本档。 */
func (c *Client) SetEdition(edition int) error {
	return goErr(IecClientSetEdition(c.h, int32(edition)))
}

/* 主站按短名指定对端档。 */
func (c *Client) SetEditionName(name string) error {
	return goErr(IecClientSetEditionName(c.h, name))
}

/* 当前客户端会话的通讯档数值。 */
func (c *Client) Edition() int { return int(IecClientEdition(c.h)) }

/* 当前客户端会话的通讯档短名。 */
func (c *Client) EditionName() string { return IecClientEditionName(c.h) }

/* 客户端证书。随后 ConnectTls 送给对端。 */
func (c *Client) SetTls(certFile, keyFile string) error {
	return goErr(IecClientSetTls(c.h, certFile, keyFile))
}

/* MMS 关联。host 可写 127.0.0.1 或 ::1。 */
func (c *Client) Connect(host string, port uint16, timeoutMs int) error {
	return goErr(IecClientConnect(c.h, host, port, int32(timeoutMs)))
}

/* 先 TLS 再 COTP/MMS。 */
func (c *Client) ConnectTls(host string, port uint16, timeoutMs int, caFile string) error {
	return goErr(IecClientConnectTls(c.h, host, port, int32(timeoutMs), caFile))
}

/* 拆除关联，对应 iec_client_close。 */
func (c *Client) Disconnect() { IecClientClose(c.h) }

/* 读布尔 MMS 对象。 */
func (c *Client) ReadBool(domain, item string) (bool, error) {
	var v int32
	rc := IecClientReadBool(c.h, domain, item, unsafe.Pointer(&v))
	return v != 0, goErr(rc)
}

/* 写布尔 MMS 对象。 */
func (c *Client) WriteBool(domain, item string, value bool) error {
	b := int32(0)
	if value {
		b = 1
	}
	return goErr(IecClientWriteBool(c.h, domain, item, b))
}

/* 读浮点 MMS 对象。 */
func (c *Client) ReadFloat(domain, item string) (float32, error) {
	var v float32
	rc := IecClientReadFloat(c.h, domain, item, unsafe.Pointer(&v))
	return v, goErr(rc)
}

/* 写浮点 MMS 对象。 */
func (c *Client) WriteFloat(domain, item string, value float32) error {
	return goErr(IecClientWriteFloat(c.h, domain, item, value))
}

/* 读 FLOAT64 MMS 对象。 */
func (c *Client) ReadDouble(domain, item string) (float64, error) {
	var v float64
	rc := IecClientReadDouble(c.h, domain, item, unsafe.Pointer(&v))
	return v, goErr(rc)
}

/* 写 FLOAT64 MMS 对象。 */
func (c *Client) WriteDouble(domain, item string, value float64) error {
	return goErr(IecClientWriteDouble(c.h, domain, item, value))
}

/* 读有符号整数 MMS 对象。 */
func (c *Client) ReadInt(domain, item string) (int32, error) {
	var v int32
	rc := IecClientReadInt(c.h, domain, item, unsafe.Pointer(&v))
	return v, goErr(rc)
}

/* 写有符号整数 MMS 对象。 */
func (c *Client) WriteInt(domain, item string, value int32) error {
	return goErr(IecClientWriteInt(c.h, domain, item, value))
}

/* 读无符号整数 MMS 对象。 */
func (c *Client) ReadUint(domain, item string) (uint32, error) {
	var v uint32
	rc := IecClientReadUint(c.h, domain, item, unsafe.Pointer(&v))
	return v, goErr(rc)
}

/* 写无符号整数 MMS 对象。 */
func (c *Client) WriteUint(domain, item string, value uint32) error {
	return goErr(IecClientWriteUint(c.h, domain, item, value))
}

/* 读 INT64 MMS 对象。 */
func (c *Client) ReadInt64(domain, item string) (int64, error) {
	var v int64
	rc := IecClientReadInt64(c.h, domain, item, unsafe.Pointer(&v))
	return v, goErr(rc)
}

/* 写 INT64 MMS 对象。 */
func (c *Client) WriteInt64(domain, item string, value int64) error {
	return goErr(IecClientWriteInt64(c.h, domain, item, value))
}

/* 读可见字符串 MMS 对象。 */
func (c *Client) ReadVis(domain, item string) (string, error) {
	buf := make([]byte, 256)
	rc := IecClientReadVis(c.h, domain, item, bufPtr(buf), uintptr(len(buf)))
	return cstrBuf(buf), goErr(rc)
}

/* 写可见字符串 MMS 对象。 */
func (c *Client) WriteVis(domain, item, text string) error {
	return goErr(IecClientWriteVis(c.h, domain, item, text))
}

/* 记下可见字符串上限。cap 为 0 清掉。 */
func (c *Client) SetVisCap(domain, item string, cap int) error {
	return goErr(IecClientSetVisCap(c.h, domain, item, int32(cap)))
}

/* 已记下的可见字符串上限。没有则返回 0。 */
func (c *Client) VisCap(domain, item string) int {
	return int(IecClientVisCap(c.h, domain, item))
}

/* 读 Unicode255 MMS 对象。 */
func (c *Client) ReadUtf8(domain, item string) (string, error) {
	buf := make([]byte, 256)
	rc := IecClientReadUtf8(c.h, domain, item, bufPtr(buf), uintptr(len(buf)))
	return cstrBuf(buf), goErr(rc)
}

/* 写 Unicode255 MMS 对象。 */
func (c *Client) WriteUtf8(domain, item, text string) error {
	return goErr(IecClientWriteUtf8(c.h, domain, item, text))
}

/* Select：读 SBO。 */
func (c *Client) Select(domain, item string) (string, error) {
	buf := make([]byte, 160)
	rc := IecClientSelect(c.h, domain, item, bufPtr(buf), uintptr(len(buf)))
	return cstrBuf(buf), goErr(rc)
}

/* SelectWithValue：写 SBOw。 */
func (c *Client) SelectWithValue(domain, item string, ctlVal int, ctlNum uint32, test, check int) error {
	return goErr(IecClientSelectWithValue(c.h, domain, item, int32(ctlVal), ctlNum, int32(test), int32(check)))
}

/* Operate：写 Oper。 */
func (c *Client) Operate(domain, item string, ctlVal int, ctlNum uint32, test, check int) error {
	return goErr(IecClientOperate(c.h, domain, item, int32(ctlVal), ctlNum, int32(test), int32(check)))
}

/* Cancel：写 Cancel。 */
func (c *Client) Cancel(domain, item string, ctlVal int, ctlNum uint32, test, check int) error {
	return goErr(IecClientControlCancel(c.h, domain, item, int32(ctlVal), ctlNum, int32(test), int32(check)))
}

/* 取服务器里的逻辑设备目录。 */
func (c *Client) ServerDir() (string, error) {
	buf := make([]byte, 4096)
	rc := IecClientServerDir(c.h, bufPtr(buf), uintptr(len(buf)))
	return cstrBuf(buf), goErr(rc)
}

/* 列出命名变量。 */
func (c *Client) Names(domain string) (string, error) {
	buf := make([]byte, 4096)
	rc := IecClientNames(c.h, domain, bufPtr(buf), uintptr(len(buf)))
	return cstrBuf(buf), goErr(rc)
}

/* MMS Identify。 */
func (c *Client) Identify() (string, string, string, error) {
	vendor := make([]byte, 128)
	model := make([]byte, 128)
	rev := make([]byte, 128)
	rc := IecClientIdentify(c.h, bufPtr(vendor), uintptr(len(vendor)), bufPtr(model), uintptr(len(model)), bufPtr(rev), uintptr(len(rev)))
	return cstrBuf(vendor), cstrBuf(model), cstrBuf(rev), goErr(rc)
}

/* 读服务器状态。 */
func (c *Client) Status() (uint32, uint32, error) {
	var logical, physical uint32
	rc := IecClientStatus(c.h, unsafe.Pointer(&logical), unsafe.Pointer(&physical))
	return logical, physical, goErr(rc)
}

/* GetDataDefinition 种类短名。 */
func (c *Client) DataDef(domain, item string) (string, error) {
	buf := make([]byte, 256)
	rc := IecClientDataDef(c.h, domain, item, bufPtr(buf), uintptr(len(buf)))
	return cstrBuf(buf), goErr(rc)
}

/* 文件目录。 */
func (c *Client) FileDir() (string, error) {
	buf := make([]byte, 4096)
	rc := IecClientFileDir(c.h, bufPtr(buf), uintptr(len(buf)))
	return cstrBuf(buf), goErr(rc)
}

/* 客户端作为文件服务时的 FileRead 块长。n 为 0 恢复 4096。 */
func (c *Client) SetFileChunk(n uintptr) error {
	return goErr(IecClientSetFileChunk(c.h, n))
}

/* 读客户端作为文件服务时的 FileRead 块长。 */
func (c *Client) FileChunk() uintptr { return IecClientFileChunk(c.h) }

/* GetFile：连续打开、读、关闭。 */
func (c *Client) FileGet(name string, cap int) ([]byte, error) {
	if cap <= 0 {
		cap = 65536
	}
	buf := make([]byte, cap)
	var n uintptr
	rc := IecClientFileGet(c.h, name, bufPtr(buf), uintptr(len(buf)), unsafe.Pointer(&n))
	if err := goErr(rc); err != nil {
		return nil, err
	}
	if int(n) > len(buf) {
		n = uintptr(len(buf))
	}
	return buf[:n], nil
}

/* 发出读请求但不收响应。 */
func (c *Client) PostRead(domain, item string) error {
	return goErr(IecClientPostRead(c.h, domain, item))
}

/* 发出写请求但不收响应。val 是一条 MMS Data。 */
func (c *Client) PostWrite(domain, item string, val []byte) error {
	return goErr(IecClientPostWrite(c.h, domain, item, bufPtr(val), uintptr(len(val))))
}

/* 收取一条 MMS PDU。 */
func (c *Client) WaitMms() ([]byte, error) {
	buf := make([]byte, 65536)
	var n uintptr
	rc := IecClientWaitMms(c.h, bufPtr(buf), uintptr(len(buf)), unsafe.Pointer(&n))
	if err := goErr(rc); err != nil {
		return nil, err
	}
	if int(n) > len(buf) {
		n = uintptr(len(buf))
	}
	return buf[:n], nil
}

/* 打开或关闭非阻塞收包。缺省关闭。 */
func (c *Client) SetNonblock(on int) error {
	return goErr(IecClientSetNonblock(c.h, int32(on)))
}

/* 是否按非阻塞收包。 */
func (c *Client) Nonblock() int { return int(IecClientNonblock(c.h)) }

/* 非阻塞时扫一次套接字。 */
func (c *Client) Poll(timeoutMs int) error {
	return goErr(IecClientPoll(c.h, int32(timeoutMs)))
}

/* 打开或关闭报告/GOOSE/SV/日志控制块。 */
func (c *Client) CbEnable(domain, item string, enabled bool) error {
	v := int32(0)
	if enabled {
		v = 1
	}
	return goErr(IecClientCbEnable(c.h, domain, item, v))
}

/* 触发一次总召。 */
func (c *Client) ReportGi(domain, item string) error {
	return goErr(IecClientReportGi(c.h, domain, item))
}

/* 关闭连接并释放客户端。 */
func (c *Client) Destroy() {
	if c != nil && c.h != nil {
		IecClientDestroy(c.h)
		c.h = nil
	}
}
