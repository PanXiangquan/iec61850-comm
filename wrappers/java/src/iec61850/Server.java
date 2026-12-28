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

    /** 监听 MMS。ip 写 0.0.0.0 或 ::。port 0 表示系统分配。 */
    public void listen(String ip, int port) {
        Native.check(Native.serverListen(handle, ip, (short) port));
    }

    /** 实际监听端口。 */
    public int port() {
        return Native.serverPort(handle);
    }

    /** 处理一次套接字事件。timeoutMs 为等待毫秒。 */
    public int poll(int timeoutMs) {
        return Native.serverPoll(handle, timeoutMs);
    }

    /** 请求停止 poll 循环。 */
    public void requestStop() {
        Native.serverStop(handle);
    }

    /** 服务端是否仍在运行。 */
    public boolean running() {
        return Native.serverRunning(handle) != 0;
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
