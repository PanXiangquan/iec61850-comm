package iec61850

/* MMS 服务端。Poll 要在调用线程里循环。 */

import (
	"fmt"
	"unsafe"
)

/* 服务端句柄。Destroy 对应 iec_server_destroy。 */
type Server struct{ h unsafe.Pointer }

/* 按模型创建 MMS 服务端。失败返回错误。 */
func NewServer(model *Model) (*Server, error) {
	if err := lib(); err != nil {
		return nil, err
	}
	if model == nil || model.h == nil {
		return nil, fmt.Errorf("iec_server_create")
	}
	h := IecServerCreate(model.h)
	if h == nil {
		return nil, fmt.Errorf("iec_server_create")
	}
	return &Server{h: h}, nil
}

/* 交给未封装的 IecServer* 时用这个句柄。 */
func (s *Server) Handle() unsafe.Pointer { return s.h }

/* 监听 MMS。ip 写 0.0.0.0 或 ::。port 0 表示系统分配。 */
func (s *Server) Listen(ip string, port uint16) error {
	return goErr(IecServerListen(s.h, ip, port))
}

/* 实际监听端口。 */
func (s *Server) Port() uint16 { return IecServerPort(s.h) }

/* 当前已关联连接数。 */
func (s *Server) ConnCount() int { return int(IecServerConnCount(s.h)) }

/* 最大连接数。 */
func (s *Server) SetMaxConn(n int) error {
	return goErr(IecServerSetMaxConn(s.h, int32(n)))
}

/* 处理一次套接字事件。timeoutMs 为等待毫秒。 */
func (s *Server) Poll(timeoutMs int) int {
	return int(IecServerPoll(s.h, int32(timeoutMs)))
}

/* 明文连接非阻塞收包。缺省关闭。 */
func (s *Server) SetNonblock(on int) error {
	return goErr(IecServerSetNonblock(s.h, int32(on)))
}

/* 是否按非阻塞收包。 */
func (s *Server) Nonblock() int {
	return int(IecServerNonblock(s.h))
}

/* 服务端主动 Abort。connId 为 0 表示全部已关联连接。 */
func (s *Server) Abort(connId uint32) error {
	return goErr(IecServerAbort(s.h, connId))
}

/* 请求停止 poll 循环。 */
func (s *Server) RequestStop() { IecServerRequestStop(s.h) }

/* 服务端是否仍在运行。 */
func (s *Server) Running() bool { return IecServerRunning(s.h) != 0 }

/* 关联口令。 */
func (s *Server) SetPassword(password string) error {
	return goErr(IecServerSetPassword(s.h, password))
}

/* 8-1 OSI 选择子。 */
func (s *Server) SetOsi(tsel, ssel, psel, apTitle string, aeQual int) error {
	return goErr(IecServerSetOsi(s.h, tsel, ssel, psel, apTitle, int32(aeQual)))
}

/* 服务端 TLS 证书。 */
func (s *Server) SetTls(certFile, keyFile string) error {
	return goErr(IecServerSetTls(s.h, certFile, keyFile))
}

/* TLS 信任锚。 */
func (s *Server) SetTlsCa(caFile string) error {
	return goErr(IecServerSetTlsCa(s.h, caFile))
}

/* IEC 62351-4 服务端 ACSE 证书。 */
func (s *Server) SetAcseCert(certFile, keyFile, caFile string) error {
	return goErr(IecServerSetAcseCert(s.h, certFile, keyFile, caFile))
}

/* 关闭监听并释放服务端。 */
func (s *Server) Destroy() {
	if s != nil && s.h != nil {
		IecServerDestroy(s.h)
		s.h = nil
	}
}
