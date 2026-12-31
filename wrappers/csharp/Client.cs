using System.Runtime.InteropServices;
using System.Text;

namespace Iec61850;

/* MMS 客户端。Connect 完成关联后才能读写。 */
sealed class Client : IDisposable
{
    IntPtr handle;

    /* 创建 MMS 客户端。失败抛异常。 */
    public Client()
    {
        handle = Native.iec_client_create();
        if (handle == IntPtr.Zero) throw new InvalidOperationException("iec_client_create");
    }

    /* 交给未封装的 iec_client_* 时用这个句柄。 */
    public IntPtr Handle => handle;

    static void Check(int rc)
    {
        if (rc != 0) throw new InvalidOperationException(Native.Text(Native.iec_strerror(rc)));
    }

    static string ReadCString(Func<IntPtr, UIntPtr, int> call, int cap = 4096)
    {
        IntPtr buf = Marshal.AllocHGlobal(cap);
        try
        {
            Check(call(buf, (UIntPtr)cap));
            return Marshal.PtrToStringAnsi(buf) ?? "";
        }
        finally { Marshal.FreeHGlobal(buf); }
    }

    /* 把认证口令写入关联请求。 */
    public void SetPassword(string password) => Check(Native.iec_client_set_password(handle, password));

    /* 8-1 OSI 选择子。 */
    public void SetOsi(string tsel, string ssel, string psel, string apTitle, int aeQual) =>
        Check(Native.iec_client_set_osi(handle, tsel, ssel, psel, apTitle, aeQual));

    /* 对端装置的 61850 版本档。 */
    public void SetEdition(int edition) => Check(Native.iec_client_set_edition(handle, edition));

    /* 主站按短名指定对端档。 */
    public void SetEditionName(string name) => Check(Native.iec_client_set_edition_name(handle, name));

    /* 当前客户端会话的通讯档数值。 */
    public int Edition => Native.iec_client_edition(handle);

    /* 当前客户端会话的通讯档短名。 */
    public string EditionName => Native.Text(Native.iec_client_edition_name(handle));

    /* 客户端证书。随后 ConnectTls 送给对端。 */
    public void SetTls(string certFile, string keyFile) => Check(Native.iec_client_set_tls(handle, certFile, keyFile));

    /* MMS 关联。host 可写 127.0.0.1 或 ::1。 */
    public void Connect(string host, int port, int timeoutMs) =>
        Check(Native.iec_client_connect(handle, host, (ushort)port, timeoutMs));

    /* 先 TLS 再 COTP/MMS。 */
    public void ConnectTls(string host, int port, int timeoutMs, string caFile) =>
        Check(Native.iec_client_connect_tls(handle, host, (ushort)port, timeoutMs, caFile));

    /* 拆除关联，对应 iec_client_close。 */
    public void Disconnect() => Native.iec_client_close(handle);

    /* 读布尔 MMS 对象。 */
    public bool ReadBool(string domain, string item)
    {
        Check(Native.iec_client_read_bool(handle, domain, item, out int value));
        return value != 0;
    }

    /* 写布尔 MMS 对象。 */
    public void WriteBool(string domain, string item, bool value) =>
        Check(Native.iec_client_write_bool(handle, domain, item, value ? 1 : 0));

    /* 读浮点 MMS 对象。 */
    public float ReadFloat(string domain, string item)
    {
        Check(Native.iec_client_read_float(handle, domain, item, out float value));
        return value;
    }

    /* 写浮点 MMS 对象。 */
    public void WriteFloat(string domain, string item, float value) =>
        Check(Native.iec_client_write_float(handle, domain, item, value));

    /* 读 FLOAT64 MMS 对象。 */
    public double ReadDouble(string domain, string item)
    {
        Check(Native.iec_client_read_double(handle, domain, item, out double value));
        return value;
    }

    /* 写 FLOAT64 MMS 对象。 */
    public void WriteDouble(string domain, string item, double value) =>
        Check(Native.iec_client_write_double(handle, domain, item, value));

    /* 读有符号整数 MMS 对象。 */
    public int ReadInt(string domain, string item)
    {
        IntPtr box = Marshal.AllocHGlobal(4);
        try
        {
            Check(Native.iec_client_read_int(handle, domain, item, box));
            return Marshal.ReadInt32(box);
        }
        finally { Marshal.FreeHGlobal(box); }
    }

    /* 写有符号整数 MMS 对象。 */
    public void WriteInt(string domain, string item, int value) =>
        Check(Native.iec_client_write_int(handle, domain, item, value));

    /* 读无符号整数 MMS 对象。 */
    public uint ReadUint(string domain, string item)
    {
        IntPtr box = Marshal.AllocHGlobal(4);
        try
        {
            Check(Native.iec_client_read_uint(handle, domain, item, box));
            return unchecked((uint)Marshal.ReadInt32(box));
        }
        finally { Marshal.FreeHGlobal(box); }
    }

    /* 写无符号整数 MMS 对象。 */
    public void WriteUint(string domain, string item, uint value) =>
        Check(Native.iec_client_write_uint(handle, domain, item, value));

    /* 读 INT64 MMS 对象。 */
    public long ReadInt64(string domain, string item)
    {
        Check(Native.iec_client_read_int64(handle, domain, item, out long value));
        return value;
    }

    /* 写 INT64 MMS 对象。 */
    public void WriteInt64(string domain, string item, long value) =>
        Check(Native.iec_client_write_int64(handle, domain, item, value));

    /* 读可见字符串 MMS 对象。 */
    public string ReadVis(string domain, string item) =>
        ReadCString((buf, cap) => Native.iec_client_read_vis(handle, domain, item, buf, cap), 256);

    /* 写可见字符串 MMS 对象。 */
    public void WriteVis(string domain, string item, string text) =>
        Check(Native.iec_client_write_vis(handle, domain, item, text));

    /* 记下可见字符串上限。cap 为 0 清掉。 */
    public void SetVisCap(string domain, string item, int cap) =>
        Check(Native.iec_client_set_vis_cap(handle, domain, item, cap));

    /* 已记下的可见字符串上限。没有则返回 0。 */
    public int VisCap(string domain, string item) => Native.iec_client_vis_cap(handle, domain, item);

    /* 读 Unicode255 MMS 对象。 */
    public string ReadUtf8(string domain, string item)
    {
        byte[] dst = new byte[256];
        Check(Native.iec_client_read_utf8(handle, domain, item, dst, (UIntPtr)dst.Length));
        int n = Array.IndexOf(dst, (byte)0);
        if (n < 0) n = dst.Length;
        return Encoding.UTF8.GetString(dst, 0, n);
    }

    /* 写 Unicode255 MMS 对象。 */
    public void WriteUtf8(string domain, string item, string text) =>
        Check(Native.iec_client_write_utf8(handle, domain, item, text));

    /* Select：读 SBO。 */
    public string Select(string domain, string item) =>
        ReadCString((buf, cap) => Native.iec_client_select(handle, domain, item, buf, cap), 160);

    /* SelectWithValue：写 SBOw。 */
    public void SelectWithValue(string domain, string item, int ctlVal, uint ctlNum, int test, int check) =>
        Check(Native.iec_client_select_with_value(handle, domain, item, ctlVal, ctlNum, test, check));

    /* Operate：写 Oper。 */
    public void Operate(string domain, string item, int ctlVal, uint ctlNum, int test, int check) =>
        Check(Native.iec_client_operate(handle, domain, item, ctlVal, ctlNum, test, check));

    /* Cancel：写 Cancel。 */
    public void Cancel(string domain, string item, int ctlVal, uint ctlNum, int test, int check) =>
        Check(Native.iec_client_control_cancel(handle, domain, item, ctlVal, ctlNum, test, check));

    /* 取服务器里的逻辑设备目录。 */
    public string ServerDir() =>
        ReadCString((buf, cap) => Native.iec_client_server_dir(handle, buf, cap));

    /* 列出命名变量。 */
    public string Names(string domain) =>
        ReadCString((buf, cap) => Native.iec_client_names(handle, domain, buf, cap));

    /* MMS Identify。 */
    public (string Vendor, string Model, string Rev) Identify()
    {
        const int cap = 128;
        IntPtr vendor = Marshal.AllocHGlobal(cap);
        IntPtr model = Marshal.AllocHGlobal(cap);
        IntPtr rev = Marshal.AllocHGlobal(cap);
        try
        {
            Check(Native.iec_client_identify(handle, vendor, (UIntPtr)cap, model, (UIntPtr)cap, rev, (UIntPtr)cap));
            return (Marshal.PtrToStringAnsi(vendor) ?? "", Marshal.PtrToStringAnsi(model) ?? "", Marshal.PtrToStringAnsi(rev) ?? "");
        }
        finally
        {
            Marshal.FreeHGlobal(vendor);
            Marshal.FreeHGlobal(model);
            Marshal.FreeHGlobal(rev);
        }
    }

    /* 读服务器状态。 */
    public (uint Logical, uint Physical) Status()
    {
        IntPtr logical = Marshal.AllocHGlobal(4);
        IntPtr physical = Marshal.AllocHGlobal(4);
        try
        {
            Check(Native.iec_client_status(handle, logical, physical));
            return (unchecked((uint)Marshal.ReadInt32(logical)), unchecked((uint)Marshal.ReadInt32(physical)));
        }
        finally
        {
            Marshal.FreeHGlobal(logical);
            Marshal.FreeHGlobal(physical);
        }
    }

    /* GetDataDefinition 种类短名。 */
    public string DataDef(string domain, string item) =>
        ReadCString((buf, cap) => Native.iec_client_data_def(handle, domain, item, buf, cap), 256);

    /* 文件目录。 */
    public string FileDir() =>
        ReadCString((buf, cap) => Native.iec_client_file_dir(handle, buf, cap));

    /* 客户端作为文件服务时的 FileRead 块长。n 为 0 恢复 4096。 */
    public int SetFileChunk(UIntPtr n) => Native.iec_client_set_file_chunk(handle, n);

    /* 读客户端作为文件服务时的 FileRead 块长。 */
    public UIntPtr FileChunk() => Native.iec_client_file_chunk(handle);

    /* GetFile：连续打开、读、关闭。 */
    public byte[] FileGet(string name, int cap = 65536)
    {
        IntPtr dst = Marshal.AllocHGlobal(cap);
        IntPtr outLen = Marshal.AllocHGlobal(UIntPtr.Size);
        try
        {
            Check(Native.iec_client_file_get(handle, name, dst, (UIntPtr)cap, outLen));
            int n = UIntPtr.Size == 8 ? (int)Marshal.ReadInt64(outLen) : Marshal.ReadInt32(outLen);
            byte[] data = new byte[n];
            if (n > 0) Marshal.Copy(dst, data, 0, n);
            return data;
        }
        finally
        {
            Marshal.FreeHGlobal(dst);
            Marshal.FreeHGlobal(outLen);
        }
    }

    /* 发出读请求但不收响应。 */
    public void PostRead(string domain, string item) =>
        Check(Native.iec_client_post_read(handle, domain, item));

    /* 发出写请求但不收响应。val 是一条 MMS Data。 */
    public void PostWrite(string domain, string item, byte[] val)
    {
        if (val == null) throw new ArgumentNullException(nameof(val));
        IntPtr p = Marshal.AllocHGlobal(val.Length);
        try
        {
            Marshal.Copy(val, 0, p, val.Length);
            Check(Native.iec_client_post_write(handle, domain, item, p, (UIntPtr)val.Length));
        }
        finally { Marshal.FreeHGlobal(p); }
    }

    /* 收取一条 MMS PDU。 */
    public byte[] WaitMms()
    {
        IntPtr resp = Marshal.AllocHGlobal(65536);
        IntPtr outLen = Marshal.AllocHGlobal(UIntPtr.Size);
        try
        {
            Check(Native.iec_client_wait_mms(handle, resp, (UIntPtr)65536, outLen));
            int n = UIntPtr.Size == 8 ? (int)Marshal.ReadInt64(outLen) : Marshal.ReadInt32(outLen);
            byte[] data = new byte[n];
            if (n > 0) Marshal.Copy(resp, data, 0, n);
            return data;
        }
        finally
        {
            Marshal.FreeHGlobal(resp);
            Marshal.FreeHGlobal(outLen);
        }
    }

    /* 打开或关闭非阻塞收包。缺省关闭。 */
    public void SetNonblock(int on) => Check(Native.iec_client_set_nonblock(handle, on));

    /* 是否按非阻塞收包。 */
    public int Nonblock => Native.iec_client_nonblock(handle);

    /* 非阻塞时扫一次套接字。 */
    public void Poll(int timeoutMs) => Check(Native.iec_client_poll(handle, timeoutMs));

    /* 打开或关闭报告/GOOSE/SV/日志控制块。 */
    public void CbEnable(string domain, string item, bool enabled) =>
        Check(Native.iec_client_cb_enable(handle, domain, item, enabled ? 1 : 0));

    /* 触发一次总召。 */
    public void ReportGi(string domain, string item) =>
        Check(Native.iec_client_report_gi(handle, domain, item));

    /* 关闭连接并释放客户端。 */
    public void Dispose()
    {
        if (handle != IntPtr.Zero)
        {
            Native.iec_client_destroy(handle);
            handle = IntPtr.Zero;
        }
    }
}
