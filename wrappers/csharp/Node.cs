using System.Runtime.InteropServices;
using System.Text;

namespace Iec61850;

/* 数据节点。生命周期跟所属模型走，不要单独释放。 */
sealed class Node
{
    readonly IntPtr handle;

    internal Node(IntPtr handle) => this.handle = handle;

    /* 交给未封装的 iec_node_* 时用这个句柄。 */
    public IntPtr Handle => handle;

    static void Check(int rc)
    {
        if (rc != 0) throw new InvalidOperationException(Native.Text(Native.iec_strerror(rc)));
    }

    /* 写布尔叶子，对应 iec_node_set_bool。 */
    public void SetBool(bool value) => Check(Native.iec_node_set_bool(handle, value ? 1 : 0));

    /* 读布尔叶子。 */
    public bool GetBool()
    {
        Check(Native.iec_node_get_bool(handle, out int value));
        return value != 0;
    }

    /* 写浮点叶子。 */
    public void SetFloat(float value) => Check(Native.iec_node_set_float(handle, value));

    /* 读浮点叶子。 */
    public float GetFloat()
    {
        Check(Native.iec_node_get_float(handle, out float value));
        return value;
    }

    /* 写有符号整数叶子。 */
    public void SetInt(int value) => Check(Native.iec_node_set_int(handle, value));

    /* 读有符号整数叶子。 */
    public int GetInt()
    {
        IntPtr box = Marshal.AllocHGlobal(4);
        try
        {
            Check(Native.iec_node_get_int(handle, box));
            return Marshal.ReadInt32(box);
        }
        finally { Marshal.FreeHGlobal(box); }
    }

    /* 写无符号整数叶子。 */
    public void SetUint(uint value) => Check(Native.iec_node_set_uint(handle, value));

    /* 读无符号整数叶子。 */
    public uint GetUint()
    {
        IntPtr box = Marshal.AllocHGlobal(4);
        try
        {
            Check(Native.iec_node_get_uint(handle, box));
            return unchecked((uint)Marshal.ReadInt32(box));
        }
        finally { Marshal.FreeHGlobal(box); }
    }

    /* 写可见字符串叶子。 */
    public void SetVis(string text) => Check(Native.iec_node_set_vis(handle, text));

    /* 读可见字符串叶子。 */
    public string GetVis() => Native.Text(Native.iec_node_vis(handle));

    /* 写 Unicode255 叶子。 */
    public void SetUtf8(string text) => Check(Native.iec_node_set_utf8(handle, text));

    /* 读 Unicode255 叶子。 */
    public string GetUtf8()
    {
        var sb = new StringBuilder(256);
        Check(Native.iec_node_get_utf8(handle, sb, (UIntPtr)sb.Capacity));
        return sb.ToString();
    }

    /* 取代是否生效。 */
    public bool SubOn => Native.iec_node_sub_on(handle) != 0;

    /* 读取代品质。 */
    public ushort SubQuality()
    {
        Check(Native.iec_node_sub_quality(handle, out ushort quality));
        return quality;
    }

    /* 取代布尔过程值。 */
    public void SubstituteBool(bool enabled, bool value, ushort quality) =>
        Check(Native.iec_node_substitute_bool(handle, enabled ? 1 : 0, value ? 1 : 0, quality));
}
