using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;

namespace Iec61850;

/* C# 调用层。按操作系统加载 libiec61850.dll、libiec61850.so 或 libiec61850.dylib。
   调用约定是 Cdecl，x86 与 ARM 都由运行时处理。 */
static class Native
{
    const string Lib = "iec61850";

    static Native()
    {
        NativeLibrary.SetDllImportResolver(typeof(Native).Assembly, Resolve);
    }

    /* 先看 IEC61850_LIB，再看程序旁边和仓库的 build/bin。 */
    static IntPtr Resolve(string libraryName, Assembly assembly, DllImportSearchPath? searchPath)
    {
        if (libraryName != Lib) return IntPtr.Zero;
        foreach (string path in Candidates())
        {
            if (NativeLibrary.TryLoad(path, out IntPtr handle)) return handle;
        }
        return IntPtr.Zero;
    }

    static IEnumerable<string> Candidates()
    {
        string file = OperatingSystem.IsWindows() ? "libiec61850.dll"
            : OperatingSystem.IsMacOS() ? "libiec61850.dylib"
            : "libiec61850.so";
        string? env = Environment.GetEnvironmentVariable("IEC61850_LIB");
        if (!string.IsNullOrEmpty(env)) yield return env;
        yield return Path.Combine(AppContext.BaseDirectory, file);
        yield return Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "..", "..", "..", "..", "..", "build", "bin", file));
    }

    /* 返回库版本静态字符串，不要释放 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_version();

    /* 把 IEC_ERR_* 译成短句 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_strerror(int err);

    /* 创建空模型，失败返回空 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_create();

    /* 释放模型以及它拥有的报告缓冲、日志和文件副本 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_model_destroy(IntPtr model);

    /* 从 SCL 文件装入模型 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_load_file(IntPtr model, string path);

    /* 从 SCL 文件装入指定 IED 和 AccessPoint */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_load_file_ied(IntPtr model, string path, string ied, string ap);

    /* 装置侧改 GetServerStatus */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_set_status(IntPtr model, uint logical, uint physical);

    /* 逻辑设备个数（MMS 域名个数） */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_domain_count(IntPtr model);

    /* 第 index 个 MMS 域名，从 0 起 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_domain_name(IntPtr model, int index);

    /* 指定逻辑设备下的逻辑节点个数 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_ln_count(IntPtr model, string domain);

    /* 第 index 个逻辑节点，从 0 起 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern IntPtr iec_model_ln_at(IntPtr model, string domain, int index);

    /* 指定逻辑设备下的数据集个数 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_dataset_count(IntPtr model, string domain);

    /* 第 index 个数据集 MMS 名 LN$name */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_dataset_item(IntPtr model, string domain, int index, StringBuilder item, UIntPtr cap);

    /* 数据集成员个数 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_dataset_member_count(IntPtr model, string domain, string item);

    /* 第 index 个数据集成员节点 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern IntPtr iec_model_dataset_member_at(IntPtr model, string domain, string item, int index);

    /* 非 0 表示 CreateDataSet 建的可删数据集 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_dataset_dynamic(IntPtr model, string domain, string item);

    /* 装置侧 CreateDataSet。members 是 nmem 个 C 字符串指针。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_dataset_create(IntPtr model, string domain, string item, IntPtr members, int nmem);

    /* 装置侧 DeleteDataSet。只能删动态数据集。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_dataset_delete(IntPtr model, string domain, string item);

    /* 装置侧改预配置数据集的成员。members 是 nmem 个 C 字符串指针。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_dataset_modify(IntPtr model, string domain, string item, IntPtr members, int nmem);

    /* 装置侧 GetDataSetValues */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_dataset_read(IntPtr model, string domain, string item, byte[] dst, UIntPtr cap, out UIntPtr out_len);

    /* 装置侧 SetDataSetValues */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_dataset_write(IntPtr model, string domain, string item, byte[] values, UIntPtr len);

    /* 装置侧 GetNameList */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_names(IntPtr model, string domain, int name_class, StringBuilder buf, UIntPtr cap);

    /* 装置侧 GetServerDirectory */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_server_dir(IntPtr model, StringBuilder buf, UIntPtr cap);

    /* 装置侧 GetLogicalDeviceDirectory */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_ln_dir(IntPtr model, string domain, StringBuilder buf, UIntPtr cap);

    /* 装置侧 GetLogicalNodeDirectory */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_ln_objects(IntPtr model, string domain, string ln, int acsi, StringBuilder buf, UIntPtr cap);

    /* 装置侧 GetDataSetDirectory */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_dataset_dir(IntPtr model, string domain, string item, StringBuilder buf, UIntPtr cap);

    /* 装置侧 GetDataDirectory */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_data_dir(IntPtr model, string domain, string item, StringBuilder buf, UIntPtr cap);

    /* 装置侧 GetDataDefinition */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_data_def(IntPtr model, string domain, string item, StringBuilder kind, UIntPtr cap);

    /* 装置侧 GetDataDefinition 文本 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_data_def_text(IntPtr model, string domain, string item, StringBuilder text, UIntPtr cap);

    /* 装置侧 GetDataValues */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_data_read(IntPtr model, string domain, string item, byte[] dst, UIntPtr cap, out UIntPtr out_len);

    /* 装置侧 SetDataValues */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_data_write(IntPtr model, string domain, string item, byte[] values, UIntPtr len);

    /* 装置侧 GetAllDataValues */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_read_all(IntPtr model, string domain, string ln, byte[] dst, UIntPtr cap, out UIntPtr out_len);

    /* 列出该 LN 下各类控制块 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_all_cb(IntPtr model, string domain, string ln, StringBuilder buf, UIntPtr cap);

    /* 装置侧 GetAllCBValues */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_all_cb_values(IntPtr model, string domain, string ln, byte[] dst, UIntPtr cap, out UIntPtr out_len);

    /* 可控对象个数。没开 GetDirectory 返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_control_count(IntPtr model);

    /* 第 index 个可控对象引用 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_ref(IntPtr model, int index, StringBuilder ref, UIntPtr cap);

    /* 读选择状态 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_selected(IntPtr model, string obj, out int selected, out uint owner);

    /* 选择剩余毫秒 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_remain_ms(IntPtr model, string obj);

    /* TimeActivatedOperate 是否还在等 operTm */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_timed(IntPtr model, string obj, out int pending);

    /* 读出挂起的 operTm */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_oper_tm(IntPtr model, string obj, byte[] oper_tm);

    /* TimeActivatedOperate 剩余秒 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_timed_remain_s(IntPtr model, string obj);

    /* 读 ctlModel */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_model(IntPtr model, string obj, out int ctl_model);

    /* 取代是否生效 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_sub_on(IntPtr node);

    /* 读取代品质 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_sub_quality(IntPtr node, out ushort quality);

    /* 装置侧 Identify */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_identify(IntPtr model, StringBuilder vendor, UIntPtr vcap, StringBuilder mdl, UIntPtr mcap, StringBuilder rev, UIntPtr rcap);

    /* 装置侧 GetServerStatus */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_status(IntPtr model, out uint logical, out uint physical);

    /* 控制块 DatSet 第 index 个成员 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_ds_ref(IntPtr model, string domain, string cb, int index, StringBuilder buf, UIntPtr cap);

    /* 成员在控制块 DatSet 里的序号 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_ds_element(IntPtr model, string domain, string cb, string member, out int index);

    /* GetGoReference */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_goose_ref(IntPtr model, string domain, string gocb, int index, StringBuilder buf, UIntPtr cap);

    /* GetGOOSEElementNumber */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_goose_element(IntPtr model, string domain, string gocb, string member, out int index);

    /* GetMSVReference / GetUSVReference */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sv_ref(IntPtr model, string domain, string svcb, int index, StringBuilder buf, UIntPtr cap);

    /* GetMSVElementNumber / GetUSVElementNumber */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sv_element(IntPtr model, string domain, string svcb, string member, out int index);

    /* 装置侧 Journal 状态 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_log_status(IntPtr model, string name, out uint entries);

    /* 写 Unicode255 叶子 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_node_set_utf8(IntPtr node, string text);

    /* 读 Unicode255 叶子 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_node_get_utf8(IntPtr node, StringBuilder dst, UIntPtr cap);

    /* 写 EntryTime BinaryTime */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_btime(IntPtr node, byte[] btime);

    /* 读 EntryTime BinaryTime */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_btime(IntPtr node, byte[] btime);

    /* 把 string[] 编成 char** 再调 CreateDataSet。 */
    public static int DatasetCreate(IntPtr model, string domain, string item, string[] members)
    {
        int nmem = members == null ? 0 : members.Length;
        if (nmem == 0) return iec_model_dataset_create(model, domain, item, IntPtr.Zero, 0);
        IntPtr arr = Marshal.AllocHGlobal(IntPtr.Size * nmem);
        IntPtr[] ptrs = new IntPtr[nmem];
        try
        {
            for (int i = 0; i < nmem; i++)
            {
                ptrs[i] = Marshal.StringToHGlobalAnsi(members[i] ?? "");
                Marshal.WriteIntPtr(arr, i * IntPtr.Size, ptrs[i]);
            }
            return iec_model_dataset_create(model, domain, item, arr, nmem);
        }
        finally
        {
            for (int i = 0; i < nmem; i++)
                if (ptrs[i] != IntPtr.Zero) Marshal.FreeHGlobal(ptrs[i]);
            Marshal.FreeHGlobal(arr);
        }
    }

    /* 把 string[] 编成 char** 再调改预配置数据集。 */
    public static int DatasetModify(IntPtr model, string domain, string item, string[] members)
    {
        int nmem = members == null ? 0 : members.Length;
        if (nmem == 0) return iec_model_dataset_modify(model, domain, item, IntPtr.Zero, 0);
        IntPtr arr = Marshal.AllocHGlobal(IntPtr.Size * nmem);
        IntPtr[] ptrs = new IntPtr[nmem];
        try
        {
            for (int i = 0; i < nmem; i++)
            {
                ptrs[i] = Marshal.StringToHGlobalAnsi(members[i] ?? "");
                Marshal.WriteIntPtr(arr, i * IntPtr.Size, ptrs[i]);
            }
            return iec_model_dataset_modify(model, domain, item, arr, nmem);
        }
        finally
        {
            for (int i = 0; i < nmem; i++)
                if (ptrs[i] != IntPtr.Zero) Marshal.FreeHGlobal(ptrs[i]);
            Marshal.FreeHGlobal(arr);
        }
    }

    /* 按 ref（domain/LN.DO.DA）查找节点 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern IntPtr iec_model_find(IntPtr model, string reference);

    /* 写布尔叶子；种类不符返回 IEC_ERR_TYPE */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_bool(IntPtr node, int value);

    /* 读布尔叶子到 value */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_bool(IntPtr node, out int value);

    /* 写浮点叶子 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_float(IntPtr node, float value);

    /* 读浮点叶子 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_float(IntPtr node, out float value);

    /* 模型里报告控制块实例个数 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_count(IntPtr model);

    /* 第 index 个报告实例的 RptID */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_report_id(IntPtr model, int index);

    /* 第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_report_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);

    /* 第 index 个报告实例的 DatSet（SCL datSet 名） */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_report_datset(IntPtr model, int index);

    /* 第 index 个报告实例的 ConfRev */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_report_conf_rev(IntPtr model, int index);

    /* 第 index 个报告实例是否已使能 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_enabled(IntPtr model, int index);

    /* 装置侧读第 index 个报告实例当前各属性 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_info(IntPtr model, int index, IntPtr info);

    /* 写报告可选字段。已使能时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_set_optflds(IntPtr model, int index, uint bits);

    /* 写报告触发条件。已使能时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_set_trgops(IntPtr model, int index, uint bits);

    /* 写报告缓冲等待时间。已使能时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_set_buftm(IntPtr model, int index, uint ms);

    /* 写报告完整性周期。已使能时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_set_intgpd(IntPtr model, int index, uint ms);

    /* 写报告标识。已使能时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_report_set_rptid(IntPtr model, int index, string rptid);

    /* 改报告数据集。已使能时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_report_set_datset(IntPtr model, int index, string datset);

    /* 预留报告实例 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_reserve(IntPtr model, int index, int resv_tms, uint client_id);

    /* 读报告预留 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_reserved(IntPtr model, int index, out int resv_tms);

    /* 模型里 GOOSE 控制块个数 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_count(IntPtr model);

    /* 第 index 个 GoCB 的 GoID */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_goose_id(IntPtr model, int index);

    /* 第 index 个 GoCB 的 MMS 名 LN$GO$name */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_goose_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);

    /* 第 index 个 GoCB 的 DatSet（SCL datSet 名） */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_goose_datset(IntPtr model, int index);

    /* 第 index 个 GoCB 的 ConfRev */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_goose_conf_rev(IntPtr model, int index);

    /* 第 index 个 GoCB 是否正在发布 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_enabled(IntPtr model, int index);

    /* 第 index 个 GoCB 当前 stNum */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_goose_st_num(IntPtr model, int index);

    /* 第 index 个 GoCB 当前 sqNum */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_goose_sq_num(IntPtr model, int index);

    /* 装置侧读第 index 个 GoCB 当前各属性 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_info(IntPtr model, int index, IntPtr info);

    /* 写 GOOSE 最短重传间隔。正在发布时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_set_min_ms(IntPtr model, int index, uint ms);

    /* 写 GOOSE 心跳间隔。正在发布时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_set_max_ms(IntPtr model, int index, uint ms);

    /* 写 GoID。正在发布时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_goose_set_id(IntPtr model, int index, string goid);

    /* 改 GOOSE 数据集。正在发布时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_goose_set_datset(IntPtr model, int index, string datset);

    /* 模型里采样值控制块个数 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_count(IntPtr model);

    /* 第 index 个 SvCB 的 svID */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_sv_id(IntPtr model, int index);

    /* 第 index 个 SvCB 的 MMS 名 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sv_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);

    /* 第 index 个 SvCB 的 DatSet（SCL datSet 名） */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_sv_datset(IntPtr model, int index);

    /* 第 index 个 SvCB 的 ConfRev */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_sv_conf_rev(IntPtr model, int index);

    /* 第 index 个 SvCB 是否正在发布 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_enabled(IntPtr model, int index);

    /* 第 index 个 SvCB 当前 smpCnt */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_smp_cnt(IntPtr model, int index);

    /* 第 index 个 SvCB 的 SmpRate */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_smp_rate(IntPtr model, int index);

    /* 第 index 个 SvCB 的 SmpMod */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_smp_mod(IntPtr model, int index);

    /* 第 index 个 SvCB 的 noASDU */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_noasdu(IntPtr model, int index);

    /* 装置侧读第 index 个 SvCB 当前各属性 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_info(IntPtr model, int index, IntPtr info);

    /* 写采样率。正在发布时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_smp_rate(IntPtr model, int index, uint rate);

    /* 写 svID。正在发布时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sv_set_id(IntPtr model, int index, string svid);

    /* 写采样模式。Ed1 失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_smp_mod(IntPtr model, int index, uint mod);

    /* 写采样同步标识。正在发布时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_smp_synch(IntPtr model, int index, uint synch);

    /* 改采样值数据集。正在发布时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sv_set_datset(IntPtr model, int index, string datset);

    /* 预留单播采样值。MSVCB 失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_reserve(IntPtr model, int index, int on, uint client_id);

    /* 读单播采样值预留 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_reserved(IntPtr model, int index, out int on);

    /* 日志控制块个数 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_lcb_count(IntPtr model);

    /* 第 index 个 LCB 的 LogRef（SCL logName） */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_lcb_id(IntPtr model, int index);

    /* 第 index 个 LCB 的 MMS 名 LN$LG$name */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_lcb_item(IntPtr model, int index, StringBuilder item, UIntPtr cap);

    /* 第 index 个 LCB 的 DatSet（SCL datSet 名） */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_lcb_datset(IntPtr model, int index);

    /* 第 index 个 LCB 是否记日志 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_lcb_enabled(IntPtr model, int index);

    /* 装置侧打开或关闭日志记录 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_lcb_enable(IntPtr model, int index, int enabled);

    /* 装置侧读第 index 个 LCB 当前各属性 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_lcb_info(IntPtr model, int index, IntPtr info);

    /* 写日志触发条件。正在记日志时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_lcb_set_trgops(IntPtr model, int index, uint bits);

    /* 写日志完整性周期。正在记日志时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_lcb_set_intgpd(IntPtr model, int index, uint ms);

    /* 写日志缓冲等待时间。正在记日志时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_lcb_set_buftm(IntPtr model, int index, uint ms);

    /* 改日志数据集。正在记日志时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_lcb_set_datset(IntPtr model, int index, string datset);

    /* 写日志引用。正在记日志时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_lcb_set_logref(IntPtr model, int index, string logref);

    /* 写日志可选字段。正在记日志时失败 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_lcb_set_optflds(IntPtr model, int index, uint bits);

    /* 向指定进程内日志追加一条文本 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_log_write(IntPtr model, string name, string text);

    /* 读指定进程内日志当前条数 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_log_count(IntPtr model, string name);

    /* 装置侧读全部日志注解 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_log_read(IntPtr model, string name, StringBuilder buf, UIntPtr cap);

    /* 装置侧 QueryLogAfter */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_log_after(IntPtr model, string name, byte[] entry, UIntPtr n, StringBuilder buf, UIntPtr cap);

    /* 装置侧 QueryLogByTime */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_log_by_time(IntPtr model, string name, uint start_ms, uint stop_ms, StringBuilder buf, UIntPtr cap);

    /* 装置侧 initializeJournal */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_log_clear(IntPtr model, string name);

    /* 进程内日志名，每行一个 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_log_names(IntPtr model, StringBuilder buf, UIntPtr cap);

    /* 进程内文件个数 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_file_count(IntPtr model);

    /* 第 index 个进程内文件名 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_file_name(IntPtr model, int index, StringBuilder name, UIntPtr cap);

    /* 进程内文件目录 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_file_dir(IntPtr model, StringBuilder buf, UIntPtr cap);

    /* 读文件长度和 lastModified */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_file_attr(IntPtr model, string name, out uint size, out uint mtime);

    /* 装置侧 ObtainFile */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_file_obtain(IntPtr model, string source, string dest);

    /* 装置侧读定值组控制块当前各属性 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sgcb_info(IntPtr model, IntPtr info);

    /* 按模型创建 MMS 服务端，失败返回空 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_server_create(IntPtr model);

    /* 关闭监听并释放服务端 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_server_destroy(IntPtr server);

    /* 绑定 IP/端口开始监听；port 为 0 由系统分配 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_server_listen(IntPtr server, string bindIp, ushort port);

    /* 读实际监听端口 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern ushort iec_server_port(IntPtr server);

    /* 在调用线程处理一次套接字事件 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_server_poll(IntPtr server, int timeoutMs);

    /* 请求停止 poll 循环 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_server_request_stop(IntPtr server);

    /* 服务端是否仍在运行 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_server_running(IntPtr server);

    /* 创建 MMS 客户端，失败返回空 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_client_create();

    /* 关闭连接并释放客户端 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_client_destroy(IntPtr client);

    /* 完成 COTP 和 MMS 关联 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_connect(IntPtr client, string host, ushort port, int timeoutMs);

    /* 关闭连接，不释放客户端对象 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_client_close(IntPtr client);

    /* 读 MMS 布尔叶子 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_bool(IntPtr client, string domain, string item, out int value);

    /* 写 MMS 布尔叶子 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_bool(IntPtr client, string domain, string item, int value);

    /* 用 AlternateAccess 读数组元素或结构成员 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_alt(IntPtr client, string domain, string item, int index, string comp,
        byte[] dst, UIntPtr cap, out UIntPtr out_len);

    /* 用 AlternateAccess 写数组元素或结构成员 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_alt(IntPtr client, string domain, string item, int index, string comp,
        byte[] val, UIntPtr n);

    /* 读 MMS 浮点叶子 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_float(IntPtr client, string domain, string item, out float value);

    /* 写 MMS 浮点叶子 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_float(IntPtr client, string domain, string item, float value);

    /* 读 MMS FLOAT64 叶子；32 位浮点会提升成 double */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_double(IntPtr client, string domain, string item, out double value);

    /* 写 MMS FLOAT64 叶子 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_double(IntPtr client, string domain, string item, double value);

    /* 读 Unicode255；VisibleString 会按 UTF-8 文本收下 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_utf8(IntPtr client, string domain, string item, byte[] dst, UIntPtr cap);

    /* 写 Unicode255，按 MMSString 编码 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_utf8(IntPtr client, string domain, string item, string text);

    /* 读 INT64；较短 INTEGER 会提升成 int64 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_int64(IntPtr client, string domain, string item, out long value);

    /* 写 INT64 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_int64(IntPtr client, string domain, string item, long value);

    /* 读 INT128；较短 INTEGER 会符号扩展成 16 字节 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_int128(IntPtr client, string domain, string item, byte[] be);

    /* 写 INT128 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_int128(IntPtr client, string domain, string item, byte[] be);

    /* 读 INT64U；较短 Unsigned 会提升成 uint64 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_uint64(IntPtr client, string domain, string item, out ulong value);

    /* 写 INT64U */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_uint64(IntPtr client, string domain, string item, ulong value);

    /* 读 INT128U；较短 Unsigned 会零扩展成 16 字节 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_uint128(IntPtr client, string domain, string item, byte[] be);

    /* 写 INT128U */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_uint128(IntPtr client, string domain, string item, byte[] be);

    /* Ed2.1 起写入 ASDU gmIdentity；gm_id 为空则去掉该字段 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_gmid(IntPtr model, int index, byte[] gm_id);

    /* 读出当前 SvCB 的 gmIdentity */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_gmid(IntPtr model, int index, byte[] gm_id);

    /* 把 C 返回的静态或库内字符串指针转成 .NET 字符串。 */
    public static string Text(IntPtr p) => p == IntPtr.Zero ? "" : Marshal.PtrToStringAnsi(p) ?? "";
}

sealed class Model : IDisposable
{
    IntPtr handle;
    /* 创建空模型。失败抛异常。 */
    public Model()
    {
        handle = Native.iec_model_create();
        if (handle == IntPtr.Zero) throw new InvalidOperationException("iec_model_create");
    }
    /* 交给未封装的 iec_* 时用这个句柄。 */
    public IntPtr Handle => handle;
    /* 从 SCL 文件装入。失败抛 iec_strerror 文本。 */
    public void LoadFile(string path)
    {
        int rc = Native.iec_model_load_file(handle, path);
        if (rc != 0) throw new InvalidOperationException(Native.Text(Native.iec_strerror(rc)));
    }
    /* 从 SCL 文件装入指定 IED 和 AccessPoint。ied/ap 空表示第一个。 */
    public void LoadFileIed(string path, string ied, string ap)
    {
        int rc = Native.iec_model_load_file_ied(handle, path, ied, ap);
        if (rc != 0) throw new InvalidOperationException(Native.Text(Native.iec_strerror(rc)));
    }
    /* 改 GetServerStatus。logical/physical 只能是 0～3。 */
    public void SetStatus(uint logical, uint physical)
    {
        int rc = Native.iec_model_set_status(handle, logical, physical);
        if (rc != 0) throw new InvalidOperationException(Native.Text(Native.iec_strerror(rc)));
    }
    /* 逻辑设备 / MMS 域名个数。 */
    public int DomainCount => Native.iec_model_domain_count(handle);
    /* 第 index 个域名，从 0 起。 */
    public string DomainName(int index) => Native.Text(Native.iec_model_domain_name(handle, index));
    /* 指定逻辑设备下的逻辑节点个数。domain 可空表示第一个 LD。 */
    public int LnCount(string domain) => Native.iec_model_ln_count(handle, domain);
    /* 第 index 个逻辑节点。 */
    public IntPtr LnAt(string domain, int index) => Native.iec_model_ln_at(handle, domain, index);
    /* 指定逻辑设备下的数据集个数。domain 可空表示第一个 LD。 */
    public int DatasetCount(string domain) => Native.iec_model_dataset_count(handle, domain);
    /* 第 index 个数据集 MMS 名。 */
    public string DatasetItem(string domain, int index)
    {
        var sb = new StringBuilder(160);
        int rc = Native.iec_model_dataset_item(handle, domain, index, sb, (UIntPtr)sb.Capacity);
        if (rc != 0) throw new InvalidOperationException(Native.Text(Native.iec_strerror(rc)));
        return sb.ToString();
    }
    /* 数据集成员个数。item 形如 LN$name。 */
    public int DatasetMemberCount(string domain, string item) =>
        Native.iec_model_dataset_member_count(handle, domain, item);
    /* 第 index 个数据集成员节点。 */
    public IntPtr DatasetMemberAt(string domain, string item, int index) =>
        Native.iec_model_dataset_member_at(handle, domain, item, index);
    /* 非 0 表示 CreateDataSet 建的可删数据集。 */
    public int DatasetDynamic(string domain, string item) =>
        Native.iec_model_dataset_dynamic(handle, domain, item);
    /* 装置侧 CreateDataSet。 */
    public int DatasetCreate(string domain, string item, string[] members) =>
        Native.DatasetCreate(handle, domain, item, members);
    /* 装置侧 DeleteDataSet。 */
    public int DatasetDelete(string domain, string item) =>
        Native.iec_model_dataset_delete(handle, domain, item);
    /* 装置侧改预配置数据集的成员。 */
    public int DatasetModify(string domain, string item, string[] members) =>
        Native.DatasetModify(handle, domain, item, members);
    /* 装置侧 GetDataSetValues。 */
    public int DatasetRead(string domain, string item, byte[] dst, out UIntPtr outLen) =>
        Native.iec_model_dataset_read(handle, domain, item, dst, (UIntPtr)(dst == null ? 0 : dst.Length), out outLen);
    /* 装置侧 SetDataSetValues。 */
    public int DatasetWrite(string domain, string item, byte[] values) =>
        Native.iec_model_dataset_write(handle, domain, item, values, (UIntPtr)(values == null ? 0 : values.Length));
    /* 装置侧 GetNameList。 */
    public int Names(string domain, int nameClass, StringBuilder buf) =>
        Native.iec_model_names(handle, domain, nameClass, buf, (UIntPtr)buf.Capacity);
    /* 装置侧 GetServerDirectory。 */
    public int ServerDir(StringBuilder buf) => Native.iec_model_server_dir(handle, buf, (UIntPtr)buf.Capacity);
    /* 装置侧 GetLogicalDeviceDirectory。 */
    public int LnDir(string domain, StringBuilder buf) => Native.iec_model_ln_dir(handle, domain, buf, (UIntPtr)buf.Capacity);
    /* 装置侧 GetLogicalNodeDirectory。 */
    public int LnObjects(string domain, string ln, int acsi, StringBuilder buf) =>
        Native.iec_model_ln_objects(handle, domain, ln, acsi, buf, (UIntPtr)buf.Capacity);
    /* 装置侧 GetDataDirectory。 */
    public int DataDir(string domain, string item, StringBuilder buf) =>
        Native.iec_model_data_dir(handle, domain, item, buf, (UIntPtr)buf.Capacity);
    /* 装置侧 GetDataDefinition。 */
    public int DataDef(string domain, string item, StringBuilder kind) =>
        Native.iec_model_data_def(handle, domain, item, kind, (UIntPtr)kind.Capacity);
    /* 装置侧 GetDataValues。 */
    public int DataRead(string domain, string item, byte[] dst, out UIntPtr outLen) =>
        Native.iec_model_data_read(handle, domain, item, dst, (UIntPtr)(dst == null ? 0 : dst.Length), out outLen);
    /* 装置侧 SetDataValues。 */
    public int DataWrite(string domain, string item, byte[] values) =>
        Native.iec_model_data_write(handle, domain, item, values, (UIntPtr)(values == null ? 0 : values.Length));
    /* 装置侧 GetAllDataValues。 */
    public int ReadAll(string domain, string ln, byte[] dst, out UIntPtr outLen) =>
        Native.iec_model_read_all(handle, domain, ln, dst, (UIntPtr)(dst == null ? 0 : dst.Length), out outLen);
    /* 可控对象个数。没开 GetDirectory 返回 0。 */
    public int ControlCount() => Native.iec_control_count(handle);
    /* 读选择状态。 */
    public int ControlSelected(string obj, out int selected, out uint owner) =>
        Native.iec_control_selected(handle, obj, out selected, out owner);
    /* 选择剩余毫秒。 */
    public int ControlRemainMs(string obj) => Native.iec_control_remain_ms(handle, obj);
    /* TimeActivatedOperate 是否还在等 operTm。 */
    public int ControlTimed(string obj, out int pending) => Native.iec_control_timed(handle, obj, out pending);
    /* TimeActivatedOperate 剩余秒。 */
    public int ControlTimedRemainS(string obj) => Native.iec_control_timed_remain_s(handle, obj);
    /* 读 ctlModel。 */
    public int ControlModel(string obj, out int ctlModel) => Native.iec_control_model(handle, obj, out ctlModel);
    /* 装置侧 ObtainFile。 */
    public int FileObtain(string source, string dest) => Native.iec_file_obtain(handle, source, dest);
    /* 装置侧 Identify。 */
    public int Identify(StringBuilder vendor, StringBuilder mdl, StringBuilder rev) =>
        Native.iec_model_identify(handle, vendor, (UIntPtr)vendor.Capacity, mdl, (UIntPtr)mdl.Capacity, rev, (UIntPtr)rev.Capacity);
    /* 装置侧 GetServerStatus。 */
    public int Status(out uint logical, out uint physical) => Native.iec_model_status(handle, out logical, out physical);
    /* GetGoReference。 */
    public int GooseRef(string domain, string gocb, int index, StringBuilder buf) =>
        Native.iec_goose_ref(handle, domain, gocb, index, buf, (UIntPtr)buf.Capacity);
    /* GetMSVReference / GetUSVReference。 */
    public int SvRef(string domain, string svcb, int index, StringBuilder buf) =>
        Native.iec_sv_ref(handle, domain, svcb, index, buf, (UIntPtr)buf.Capacity);
    /* 装置侧 Journal 状态。 */
    public int LogStatus(string name, out uint entries) => Native.iec_log_status(handle, name, out entries);
    /* 按 LD/LN.DO.DA 查找叶子。 */
    public IntPtr Find(string reference) => Native.iec_model_find(handle, reference);
    /* 释放模型以及报告缓冲、日志和文件副本。 */
    public void Dispose()
    {
        if (handle != IntPtr.Zero)
        {
            Native.iec_model_destroy(handle);
            handle = IntPtr.Zero;
        }
    }
}

static class Program
{
    /* C# 调用示例：装入 ICD，确认域名 DEMOLD0，读写 GGIO1.Ind1.stVal。 */
    static int Main(string[] args)
    {
        /* 未传参时从工程目录上溯到 tests/demo.icd。 */
        string path = args.Length > 0 ? args[0] : Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "..", "..", "..", "..", "..", "tests", "demo.icd"));
        Console.WriteLine(Native.Text(Native.iec_version()));
        using var model = new Model(); /* Dispose 时 iec_model_destroy */
        model.LoadFile(path);
        if (model.DomainCount != 1 || model.DomainName(0) != "DEMOLD0")
        {
            Console.Error.WriteLine("domain mismatch");
            return 1;
        }
        /* 引用是 LD/LN.DO.DA，不是 MMS 的 LN$FC$DO。 */
        IntPtr node = model.Find("DEMOLD0/GGIO1.Ind1.stVal");
        if (node == IntPtr.Zero || Native.iec_node_set_bool(node, 1) != 0)
        {
            Console.Error.WriteLine("set bool failed");
            return 1;
        }
        if (Native.iec_node_get_bool(node, out int value) != 0 || value != 1)
        {
            Console.Error.WriteLine("get bool failed");
            return 1;
        }
        Console.WriteLine($"domain {model.DomainName(0)} reports {Native.iec_report_count(model.Handle)} goose {Native.iec_goose_count(model.Handle)} sv {Native.iec_sv_count(model.Handle)}");
        Console.WriteLine("csharp ok");
        return 0;
    }
}
