using System.Text;

namespace Iec61850;

/* 模型上的报告、GOOSE、SV、日志和文件高层接口。 */
sealed partial class Model
{
    static void Check(int rc)
    {
        if (rc != 0) throw new InvalidOperationException(Native.Text(Native.iec_strerror(rc)));
    }

    /* 按 LD/LN.DO.DA 查找叶子。找不到返回 null。 */
    public Node? FindNode(string reference)
    {
        IntPtr node = Find(reference);
        return node == IntPtr.Zero ? null : new Node(node);
    }

    /* 第 index 个逻辑节点。 */
    public Node? LnAtNode(string domain, int index)
    {
        IntPtr node = LnAt(domain, index);
        return node == IntPtr.Zero ? null : new Node(node);
    }

    /* 模型里报告控制块实例个数。 */
    public int ReportCount => Native.iec_report_count(handle);

    /* 第 index 个报告实例的 RptID。 */
    public string ReportId(int index) => Native.Text(Native.iec_report_id(handle, index));

    /* 第 index 个报告实例是否已使能。 */
    public int ReportEnabled(int index) => Native.iec_report_enabled(handle, index);

    /* 打开或关闭第 index 个报告实例。 */
    public void ReportEnable(int index, bool enabled, uint clientId) =>
        Check(Native.iec_report_enable(handle, index, enabled ? 1 : 0, clientId));

    /* 触发第 index 个报告实例总召。 */
    public void ReportGi(int index) => Check(Native.iec_report_gi(handle, index));

    /* 模型里 GOOSE 控制块个数。 */
    public int GooseCount => Native.iec_goose_count(handle);

    /* 第 index 个 GoCB 的 GoID。 */
    public string GooseId(int index) => Native.Text(Native.iec_goose_id(handle, index));

    /* 打开或关闭第 index 个 GoCB。 */
    public void GooseEnable(int index, bool enabled) =>
        Check(Native.iec_goose_enable(handle, index, enabled ? 1 : 0));

    /* 模型里采样值控制块个数。 */
    public int SvCount => Native.iec_sv_count(handle);

    /* 第 index 个 SvCB 的 svID。 */
    public string SvId(int index) => Native.Text(Native.iec_sv_id(handle, index));

    /* 打开或关闭第 index 个 SvCB。 */
    public void SvEnable(int index, bool enabled) =>
        Check(Native.iec_sv_enable(handle, index, enabled ? 1 : 0));

    /* 按调用方节拍发一帧采样值。 */
    public void SvPublish(int index) => Check(Native.iec_sv_publish(handle, index));

    /* 模型里日志控制块个数。 */
    public int LcbCount => Native.iec_lcb_count(handle);

    /* 装置侧打开或关闭日志记录。 */
    public void LcbEnable(int index, bool enabled) =>
        Check(Native.iec_lcb_enable(handle, index, enabled ? 1 : 0));

    /* 装置侧读全部日志注解。 */
    public string LogRead(string name)
    {
        var sb = new StringBuilder(4096);
        Check(Native.iec_log_read(handle, name, sb, (UIntPtr)sb.Capacity));
        return sb.ToString();
    }

    /* 进程内文件个数。 */
    public int FileCount => Native.iec_file_count(handle);

    /* 进程内文件目录。 */
    public string FileDir()
    {
        var sb = new StringBuilder(4096);
        Check(Native.iec_file_dir(handle, sb, (UIntPtr)sb.Capacity));
        return sb.ToString();
    }

    /* 推进报告、GOOSE、SV 和日志节拍。 */
    public void RuntimeTick(uint nowMs) => Native.iec_runtime_tick(handle, nowMs);
}
