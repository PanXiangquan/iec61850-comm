package iec61850;

/* MMS 服务端。poll 要在调用线程里循环。 */

import jdk.incubator.foreign.MemoryAddress;

public final class Server implements AutoCloseable {
    private MemoryAddress handle;

    /** 按模型创建 MMS 服务端。失败抛异常。 */
    public Server(Model model) {
        handle = Native.serverCreate(model.handle());
        if (handle == null || handle.equals(MemoryAddress.NULL)) {
            throw new IecException("iec_server_create");
        }
    }

    /** 未封装的 iec_server_* 绑定后，第一个句柄参数用这个地址。 */
    public MemoryAddress handle() {
        return handle;
    }

    /** 监听 MMS。ip 写 0.0.0.0 或 ::。port 0 表示系统分配。 */
    public void listen(String ip, int port) {
        Native.check(Native.serverListen(handle, ip, (short) port));
    }

    /** 实际监听端口。 */
    public int port() {
        return Native.serverPort(handle);
    }

    /** 当前已关联连接数。 */
    public int connCount() {
        return Native.serverConnCount(handle);
    }

    /** 最大连接数。 */
    public void setMaxConn(int n) {
        Native.check(Native.serverSetMaxConn(handle, n));
    }

    /** 处理一次套接字事件。timeoutMs 为等待毫秒。 */
    public int poll(int timeoutMs) {
        return Native.serverPoll(handle, timeoutMs);
    }

    /** 明文连接非阻塞收包。缺省关闭。 */
    public void setNonblock(int on) {
        Native.check(Native.serverSetNonblock(handle, on));
    }

    /** 是否按非阻塞收包。 */
    public int nonblock() {
        return Native.serverNonblock(handle);
    }

    /** 服务端主动 Abort。connId 为 0 表示全部已关联连接。 */
    public void abort(int connId) {
        Native.check(Native.serverAbort(handle, connId));
    }

    /** 请求停止 poll 循环。 */
    public void requestStop() {
        Native.serverStop(handle);
    }

    /** 服务端是否仍在运行。 */
    public boolean running() {
        return Native.serverRunning(handle) != 0;
    }

    /** 关联口令。 */
    public void setPassword(String password) {
        Native.check(Native.serverSetPassword(handle, password));
    }

    /** 8-1 OSI 选择子。 */
    public void setOsi(String tsel, String ssel, String psel, String apTitle, int aeQual) {
        Native.check(Native.serverSetOsi(handle, tsel, ssel, psel, apTitle, aeQual));
    }

    /** 服务端 TLS 证书。 */
    public void setTls(String certFile, String keyFile) {
        Native.check(Native.serverSetTls(handle, certFile, keyFile));
    }

    /** TLS 信任锚。 */
    public void setTlsCa(String caFile) {
        Native.check(Native.serverSetTlsCa(handle, caFile));
    }

    /** IEC 62351-4 服务端 ACSE 证书。 */
    public void setAcseCert(String certFile, String keyFile, String caFile) {
        Native.check(Native.serverSetAcseCert(handle, certFile, keyFile, caFile));
    }

    /** 关闭监听并释放服务端。 */
    @Override
    public void close() {
        if (handle != null && !handle.equals(MemoryAddress.NULL)) {
            Native.serverDestroy(handle);
            handle = MemoryAddress.NULL;
        }
    }
}
