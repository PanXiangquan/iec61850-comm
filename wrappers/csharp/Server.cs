namespace Iec61850;

/* MMS 服务端。Poll 要在调用线程里循环。 */
sealed class Server : IDisposable
{
    IntPtr handle;

    /* 按模型创建 MMS 服务端。失败抛异常。 */
    public Server(Model model)
    {
        handle = Native.iec_server_create(model.Handle);
        if (handle == IntPtr.Zero) throw new InvalidOperationException("iec_server_create");
    }

    /* 交给未封装的 iec_server_* 时用这个句柄。 */
    public IntPtr Handle => handle;

    static void Check(int rc)
    {
        if (rc != 0) throw new InvalidOperationException(Native.Text(Native.iec_strerror(rc)));
    }

    /* 监听 MMS。ip 写 0.0.0.0 或 ::。port 0 表示系统分配。 */
    public void Listen(string ip, int port) => Check(Native.iec_server_listen(handle, ip, (ushort)port));

    /* 实际监听端口。 */
    public int Port => Native.iec_server_port(handle);

    /* 当前已关联连接数。 */
    public int ConnCount => Native.iec_server_conn_count(handle);

    /* 最大连接数。 */
    public void SetMaxConn(int n) => Check(Native.iec_server_set_max_conn(handle, n));

    /* 处理一次套接字事件。timeoutMs 为等待毫秒。 */
    public int Poll(int timeoutMs) => Native.iec_server_poll(handle, timeoutMs);
    /* 明文连接非阻塞收包。缺省关闭。 */
    public void SetNonblock(int on) => Check(Native.iec_server_set_nonblock(handle, on));
    /* 是否按非阻塞收包。 */
    public int Nonblock() => Native.iec_server_nonblock(handle);

    /* 服务端主动 Abort。connId 为 0 表示全部已关联连接。 */
    public void Abort(uint connId) => Check(Native.iec_server_abort(handle, connId));

    /* 请求停止 poll 循环。 */
    public void RequestStop() => Native.iec_server_request_stop(handle);

    /* 服务端是否仍在运行。 */
    public bool Running => Native.iec_server_running(handle) != 0;

    /* 关联口令。 */
    public void SetPassword(string password) => Check(Native.iec_server_set_password(handle, password));

    /* 8-1 OSI 选择子。 */
    public void SetOsi(string tsel, string ssel, string psel, string apTitle, int aeQual) =>
        Check(Native.iec_server_set_osi(handle, tsel, ssel, psel, apTitle, aeQual));

    /* 服务端 TLS 证书。 */
    public void SetTls(string certFile, string keyFile) => Check(Native.iec_server_set_tls(handle, certFile, keyFile));

    /* TLS 信任锚。 */
    public void SetTlsCa(string caFile) => Check(Native.iec_server_set_tls_ca(handle, caFile));

    /* IEC 62351-4 服务端 ACSE 证书。 */
    public void SetAcseCert(string certFile, string keyFile, string caFile) =>
        Check(Native.iec_server_set_acse_cert(handle, certFile, keyFile, caFile));

    /* 关闭监听并释放服务端。 */
    public void Dispose()
    {
        if (handle != IntPtr.Zero)
        {
            Native.iec_server_destroy(handle);
            handle = IntPtr.Zero;
        }
    }
}
