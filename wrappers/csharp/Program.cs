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
    public static extern int iec_control_ref(IntPtr model, int index, StringBuilder @ref, UIntPtr cap);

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

    /* FileRead 一块上限；n 为 0 恢复 4096 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_set_file_chunk(IntPtr model, UIntPtr n);

    /* 当前 FileRead 块长 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern UIntPtr iec_model_file_chunk(IntPtr model);

    /* ObtainFile 忙时排队；缺省关闭 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_set_obtain_queue(IntPtr model, int on);

    /* ObtainFile 排队是否打开 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_obtain_queue(IntPtr model);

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

    /* 服务端非阻塞收包；缺省关闭 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_server_set_nonblock(IntPtr server, int on);

    /* 服务端是否非阻塞收包 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_server_nonblock(IntPtr server);

    /* 服务端主动 Abort；conn_id 为 0 表示全部已关联连接 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_server_abort(IntPtr server, uint connId);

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

    /* 安装日志挂钩。fn 为 NULL 表示库不再上报。user 原样传给 fn。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_set_log_hook(IntPtr fn, IntPtr user);

    /* 只上报 level 小于等于该值的记录。缺省 IEC_LOG_INFO。GOOSE/SV 热路径只用 ERROR。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_set_log_level(int level);

    /* 当前日志上报上限。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_log_level();

    /* 把日志级别数值译成短名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_log_level_name(int level);

    /* 本库实现的 8-1 通讯剖面（IPv4/IPv6 MMS、TLS、GOOSE、SV）。静态串，不要释放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_comm_profiles();

    /* 功能约束两字母名，如 ST。未知返回空串。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_fc_name(int fc);

    /* 数据种类短名，如 bool。未知返回空串。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_kind_name(int kind);

    /* 上线自检：版本表、短名解析、关键能力位。失败返回负数。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_comm_ready();

    /* 把当前 UTC 写入 utc[8]。布局见 iec_time_from_unix。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_time_now(IntPtr utc);

    /* 由 Unix 秒 seconds、微秒 usec 组装 8 字节 UTC。not_sync 非 0 时置时钟未同步位。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_time_from_unix(uint seconds, uint usec, int not_sync, IntPtr utc);

    /* 从 8 字节 UTC 取出 Unix 秒。utc 可空，返回 0。分数和品质忽略。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_time_to_unix(IntPtr utc);

    /* 写 UTC 第 8 字节时间品质：闰秒已知、时钟故障、未同步、精度（0–24 有效位，31 未规定）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_time_set_quality(IntPtr utc, int leap_known, int clock_fail, int not_sync, int accuracy);

    /* 读时间精度（低 5 位）。utc 可空，返回 31。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_time_accuracy(IntPtr utc);

    /* 时钟未同步位。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_time_not_sync(IntPtr utc);

    /* 单调毫秒，用于超时和重传，会回绕。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_mono_ms();

    /* 从内存中的 SCL 文本装入模型。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_load_memory(IntPtr model, string xml, UIntPtr len);

    /* 从内存 SCL 装入指定 IED 和 AccessPoint。ied/ap 空表示第一个。 同一模型已经装过返回 IEC_ERR_STATE。装入失败时模型恢复为空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_load_memory_ied(IntPtr model, string xml, UIntPtr len, string ied, string ap);

    /* 列出 SCL 文本里全部 IED 名，每行一个。buf 装不下返回 IEC_ERR_ARG。SCL 正文必须是合法 UTF-8，且不能夹 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_scl_ied_names(string xml, UIntPtr len, IntPtr buf, UIntPtr cap);

    /* 列出某个 IED 的 AccessPoint 名。ied 空表示第一个 IED。找不到 IED 返回 IEC_ERR_NOT_FOUND。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_scl_ap_names(string xml, UIntPtr len, string ied, IntPtr buf, UIntPtr cap);

    /* 从 SCL 文件列出 IED 名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_scl_ied_names_file(string path, IntPtr buf, UIntPtr cap);

    /* 从 SCL 文件列出 AccessPoint 名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_scl_ap_names_file(string path, string ied, IntPtr buf, UIntPtr cap);

    /* 按 MMS 对象名查找。item 形如 LN$FC$DO$DA；fc 写出功能约束，可空。找不到 IEC_ERR_NOT_FOUND。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_lookup_mms(IntPtr model, string domain, string item, IntPtr @out, IntPtr fc, UIntPtr fc_cap);

    /* SCL 的 IED 名、AccessPoint 名。没装模型时为空串。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_ied_name(IntPtr model);

    /* 读 SCL AccessPoint 名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_ap_name(IntPtr model);

    /* ConnectedAP Address 的 IPv4。没写过则 dst 为空串。缓冲不够返回 IEC_ERR_ARG，不截断。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_ip(IntPtr model, IntPtr dst, UIntPtr cap);

    /* 读 ConnectedAP 的 IP-SUBNET。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_ip_subnet(IntPtr model, IntPtr dst, UIntPtr cap);

    /* 读 ConnectedAP 的 IP-GATEWAY。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_ip_gateway(IntPtr model, IntPtr dst, UIntPtr cap);

    /* ConnectedAP Address 的 IPv6。schema 要求 8 组十六进制。没写过则空串。缓冲不够失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_ipv6(IntPtr model, IntPtr dst, UIntPtr cap);

    /* 读 ConnectedAP 的 IPv6-SUBNET。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_ipv6_subnet(IntPtr model, IntPtr dst, UIntPtr cap);

    /* 读 ConnectedAP 的 IPv6-GATEWAY。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_ipv6_gateway(IntPtr model, IntPtr dst, UIntPtr cap);

    /* SCL 的 MMS-Port 或 IP-TCP-PORT。没写过返回 102。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern ushort iec_model_mms_port(IntPtr model);

    /* Server timeout 秒。没装 Server 时返回 0，表示不按 SCL 断开空闲关联。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_server_timeout(IntPtr model);

    /* Server Authentication 位，见 IEC_AUTH_*。没装 Authentication 时为 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_auth(IntPtr model);

    /* SCL Services 能力位，见 IEC_SVC_*。文件没写 Services 时返回 IEC_SVC_ALL。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_services(IntPtr model);

    /* ValueHandling setToRO。没写时返回 0。为 true 时允许写 valKind=RO。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_set_to_ro(IntPtr model);

    /* DynAssociation max。没写时返回 0xffffffff。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_assoc_max(IntPtr model);

    /* ConfDataSet max。没写 Services 或没写 ConfDataSet 时返回 0xffffffff。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_conf_ds_max(IntPtr model);

    /* ConfDataSet maxAttributes。没写该属性时返回 0xffffffff。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_conf_ds_attr(IntPtr model);

    /* DynDataSet max。没写 DynDataSet 时返回 0xffffffff；CreateDataSet 仍按 256 封顶。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_dyn_ds_max(IntPtr model);

    /* DynDataSet maxAttributes。没写该属性时返回 0xffffffff；CreateDataSet 仍按 256 封顶。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_dyn_ds_attr(IntPtr model);

    /* 读 ConfDataSet modify。没写 Services 时为 1。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_conf_ds_modify(IntPtr model);

    /* ConfReportControl / ConfLogControl / GOOSE / SMVsc 的 max。未声明时为 0xffffffff。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_rpt_max(IntPtr model);

    /* ConfReportControl maxBuf：BRCB 实例上限。没写时返回 0xffffffff。缓冲槽按 1024 条分配。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_rpt_max_buf(IntPtr model);

    /* ConfReportControl bufConf。没写时返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_rpt_buf_conf(IntPtr model);

    /* SMVsc deliveryConf。没写时返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_sv_delivery_conf(IntPtr model);

    /* ConfSG resvTms。没写时返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_sg_conf_resv(IntPtr model);

    /* CommProt ipv6。没写 CommProt 时返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_comm_ipv6(IntPtr model);

    /* FileHandling ftp / ftps。没写时返回 0。本库不实现 FTP，只记下声明。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_file_ftp(IntPtr model);

    /* 读 FileHandling ftps。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_file_ftps(IntPtr model);

    /* 读 ClientServices 能力位。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_client_services(IntPtr model);

    /* ClientServices maxAttributes / maxReports / maxGOOSE / maxSMV。没写时返回 0xffffffff。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_client_max_attr(IntPtr model);

    /* 读 ClientServices maxReports。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_client_max_reports(IntPtr model);

    /* 读 ClientServices maxGOOSE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_client_max_goose(IntPtr model);

    /* 读 ClientServices maxSMV。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_client_max_smv(IntPtr model);

    /* SupSubscription maxGo / maxSv。没写时返回 0xffffffff。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_sub_goose_max(IntPtr model);

    /* 读 SupSubscription maxSv。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_sub_sv_max(IntPtr model);

    /* ConfSigRef max。没写时返回 0xffffffff。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_sigref_max(IntPtr model);

    /* RedProt 位，见 IEC_RED_*。没写时返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_red_prot(IntPtr model);

    /* TimeSyncProt 位，见 IEC_TSYNC_*。没写时返回 0。本库不做 SNTP，只记下声明。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_time_sync(IntPtr model);

    /* GSESettings / SMVSettings kdaParticipant。没写时返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_goose_kda(IntPtr model);

    /* 读 SMVSettings kdaParticipant。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_sv_kda(IntPtr model);

    /* 读 ConfLogControl max。未声明时为 0xffffffff。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_log_max(IntPtr model);

    /* 读 GOOSE max。未声明时为 0xffffffff。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_goose_max(IntPtr model);

    /* 读 SMVsc max。未声明时为 0xffffffff。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_model_sv_max(IntPtr model);

    /* Services nameLength。没写 Services 时返回 0，表示不按 nameLength 限制。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern ushort iec_model_name_length(IntPtr model);

    /* ConfLNs fixPrefix / fixLnInst。没写 ConfLNs 时返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_conf_ln_fix_prefix(IntPtr model);

    /* 读 ConfLNs fixLnInst。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_conf_ln_fix_inst(IntPtr model);

    /* SMVSettings samplesPerSec / pdcTimeStamp / synchSrcId。没写 SMVSettings 时返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_sv_samples_per_sec(IntPtr model);

    /* 读 SMVSettings pdcTimeStamp。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_sv_pdc_timestamp(IntPtr model);

    /* 读 SMVSettings synchSrcId。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_sv_synch_src_id(IntPtr model);

    /* SMVSettings 采样率条数。没写时返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_sv_rate_count(IntPtr model);

    /* 第 index 条采样率。kind 写出 0 SmpRate、1 SamplesPerSec、2 SecPerSamples，可空。越界失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_sv_rate_at(IntPtr model, int index, IntPtr rate, IntPtr kind);

    /* SCL *Settings。kind 见 IEC_CBSET_*。返回 IEC_CBSET_DYN/CONF/FIX。 没写对应 Settings 返回 -1，此时 MMS 仍按使能锁定。空模型或 kind 非法返回 -1。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_cb_setting(IntPtr model, int kind);

    /* ConnectedAP 第一条 PhysConn。各缓冲可空；没写过则写出空串。缓冲不够失败，不截断。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_physconn(IntPtr model, IntPtr type, UIntPtr tcap, IntPtr plug, UIntPtr pcap, IntPtr cable, UIntPtr ccap, IntPtr port, UIntPtr ocap);

    /* 第 index 个报告实例的 ClientLN，每行 iedName/ldInst/LN。没写则空串。缓冲不够失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_clients(IntPtr model, int index, IntPtr buf, UIntPtr cap);

    /* 第 index 个 GoCB / SvCB 的 IEDName，每行一个订阅 IED。没写则空串。同一控制块里名字和 apRef 不能重复。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_ied_names(IntPtr model, int index, IntPtr buf, UIntPtr cap);

    /* 读该 SvCB 的 IEDName，每行一个订阅 IED。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_ied_names(IntPtr model, int index, IntPtr buf, UIntPtr cap);

    /* SampledValueControl/IEDName 订阅方个数。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_sub_count(IntPtr model, int index);

    /* 第 i 个订阅 IED 名。缓冲不够失败，不截断。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_sub_at(IntPtr model, int index, int i, IntPtr buf, UIntPtr cap);

    /* 生效的通讯版本，见 IEC_EDITION_*（1=Ed1，2=Ed2，21=Ed2.1，22=Ed2.2=最新）。 装 SCL 时由根元素 version/revision/release 推断；缺 schema 默认最新档；也可事后覆盖。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_scl_edition(IntPtr model);

    /* 读当前模型通讯档数值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_edition(IntPtr model);

    /* 短名 Ed1 / Ed2 / Ed2.1 / Ed2.2 / compat。不要释放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_edition_name(IntPtr model);

    /* 按 IEC_EDITION_* 或短名覆盖通讯行为。装模型后仍可改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_set_edition(IntPtr model, int edition);

    /* 给空模型指定通讯档；装 SCL 后以 SCL 为准。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_set_edition_name(IntPtr model, string name);

    /* 当前模型版本档是否具备 feat。compat 视为全开。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_edition_has(IntPtr model, int feat);

    /* SCL 根上的 schema：如 2007 / B / 4。与 Header 文档版本不是一回事。可空串。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_scl_ns_version(IntPtr model);

    /* 读 SCL 根元素 revision。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_scl_ns_revision(IntPtr model);

    /* 读 SCL 根元素 release。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_scl_ns_release(IntPtr model);

    /* Header 文档标识（工程文件版本），不是 SCL schema。可空串。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_scl_version(IntPtr model);

    /* 读 Header revision。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_scl_revision(IntPtr model);

    /* 读 Header release。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_scl_release(IntPtr model);

    /* Header@id。没装 SCL 时为空串。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_model_header_id(IntPtr model);

    /* MMS Identify 三字符串。空指针这一项不改。未设置时用 iec61850 / libiec61850 / 库版本。 vendor/mdl/revision 最长 255；超长返回 IEC_ERR_ARG，不截断。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_set_identify(IntPtr model, string vendor, string mdl, string revision);

    /* 数据变化时回调。fn 为 NULL 表示取消；user 原样传给回调。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_model_set_data_hook(IntPtr model, IntPtr fn, IntPtr user);

    /* 读节点短名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_node_name(IntPtr node);

    /* 读节点数据种类。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_kind(IntPtr node);

    /* 叶子宽度：整数/无符号为 SCL 位数（8/16/24/32/64），FLOAT64 为 64，位串为位数。空节点 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_bit_len(IntPtr node);

    /* 可见字符串/Unicode 最大字节数（VisString64 为 64，Currency 为 3）。空节点 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_vis_max(IntPtr node);

    /* 八位组最大字节数（Octet64 为 64）。不是八位组或空节点 0。 MAC、EntryID、Octet6 的 MMS 写入必须刚好这个长度。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_octet_max(IntPtr node);

    /* 读节点功能约束。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_node_fc(IntPtr node);

    /* 第一个子节点。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_node_child(IntPtr node);

    /* 直接子节点个数。结构、数组、逻辑节点都适用；空节点 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_child_count(IntPtr node);

    /* 第 index 个直接子节点，从 0 起。越界或空返回 NULL。数组元素名为 "0"、"1"… */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_node_child_at(IntPtr node, int index);

    /* 按短名找直接子节点。只比这一层，不走路经。找不到或参数空返回 NULL。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern IntPtr iec_node_child_named(IntPtr parent, string name);

    /* 下一个兄弟节点。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_node_next(IntPtr node);

    /* 父节点。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_node_parent(IntPtr node);

    /* 拼出 domain/LN.DO.DA，与 iec_model_find 互逆。dst 写出引用；缓冲不够返回 IEC_ERR_ARG。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_obj_ref(IntPtr node, IntPtr dst, UIntPtr cap);

    /* 拼出 LN$FC$DO$DA，给 MMS 对象名。缓冲不够或没有功能约束返回 IEC_ERR_ARG。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_mms_item(IntPtr node, IntPtr item, UIntPtr cap);

    /* 写有符号整数叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_int(IntPtr node, int value);

    /* 读有符号整数叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_int(IntPtr node, IntPtr value);

    /* INT64。非 64 位叶子时，值必须落在 int32 范围内。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_int64(IntPtr node, long value);

    /* 读 64 位有符号整数叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_int64(IntPtr node, IntPtr value);

    /* INT128。be 为 16 字节大端二进制补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_int128(IntPtr node, IntPtr be);

    /* 读 INT128 叶子；非 128 位返回 IEC_ERR_TYPE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_int128(IntPtr node, IntPtr be);

    /* 无符号整数。定值写进当前激活组。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_uint(IntPtr node, uint value);

    /* 读无符号整数叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_uint(IntPtr node, IntPtr value);

    /* INT64U。非 64 位叶子时，值必须落在 uint32 范围内。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_uint64(IntPtr node, ulong value);

    /* 读 64 位无符号整数叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_uint64(IntPtr node, IntPtr value);

    /* INT128U。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_uint128(IntPtr node, IntPtr be);

    /* 读 INT128U 叶子；非 128 位返回 IEC_ERR_TYPE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_uint128(IntPtr node, IntPtr be);

    /* FLOAT64。非 64 位叶子时按 float 存。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_double(IntPtr node, double value);

    /* 读 FLOAT64 叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_double(IntPtr node, IntPtr value);

    /* 位串。bit 0 是第一个发出去的位。品质和双点位置用这个接口。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_bitstr(IntPtr node, uint bits, int bit_len);

    /* 读位串叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_bitstr(IntPtr node, IntPtr bits, IntPtr bit_len);

    /* 任意长度位串。bytes 的 bit0 在第一字节最高位。最长 8192 位。超过 32 位须用这对接口。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_bitstr_bytes(IntPtr node, IntPtr bytes, int bit_len);

    /* 读任意长度位串到字节缓冲。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_bitstr_bytes(IntPtr node, IntPtr dst, UIntPtr cap, IntPtr bit_len);

    /* 可见字符串或 Unicode255。text 复制进模型 arena。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_node_set_vis(IntPtr node, string text);

    /* 读可见字符串叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_node_vis(IntPtr node);

    /* 八位组叶子（OctetN、orIdent、Owner）。n 是写入字节数；读时 out_n 可空。本地写入不强制 MAC/EntryID/Octet6 定长。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_octet(IntPtr node, IntPtr data, UIntPtr n);

    /* 读八位组叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_octet(IntPtr node, IntPtr dst, UIntPtr cap, IntPtr out_n);

    /* UTC 时间叶子（Timestamp / EntryTime）。内部 8 字节布局同 iec_time_from_unix；EntryTime 上 MMS 用 BinaryTime。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_utc(IntPtr node, IntPtr utc);

    /* 读 UTC 或 BinaryTime 叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_utc(IntPtr node, IntPtr utc);

    /* 写/读品质。quality 是 13 位；会同步同级名为 q 的位串。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_quality(IntPtr node, ushort quality);

    /* 读 13 位品质。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_get_quality(IntPtr node, IntPtr quality);

    /* 置或清品质位。mask 如 IEC_Q_TEST；on 非 0 置位，0 清位。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_set_qbit(IntPtr node, ushort mask, int on);

    /* 取代。enabled 非 0 时 get_* 返回取代值；quality 写入取代品质。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_bool(IntPtr node, int enabled, int value, ushort quality);

    /* 打开或关闭整数取代。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_int(IntPtr node, int enabled, int value, ushort quality);

    /* 打开或关闭浮点取代。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_float(IntPtr node, int enabled, float value, ushort quality);

    /* 打开或关闭可见字符串取代。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_node_substitute_vis(IntPtr node, int enabled, string text, ushort quality);

    /* 打开或关闭无符号取代。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_uint(IntPtr node, int enabled, uint value, ushort quality);

    /* 用 Timestamp/EntryTime 取代时间叶子；get_utc 与 MMS 读走取代值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_utc(IntPtr node, int enabled, IntPtr utc, ushort quality);

    /* 用 INT64 取代整数叶子；get_int64 与 MMS 读走取代值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_int64(IntPtr node, int enabled, long value, ushort quality);

    /* INT128 取代。be 为 16 字节大端补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_int128(IntPtr node, int enabled, IntPtr be, ushort quality);

    /* 用 INT64U 取代无符号叶子；get_uint64 与 MMS 读走取代值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_uint64(IntPtr node, int enabled, ulong value, ushort quality);

    /* INT128U 取代。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_uint128(IntPtr node, int enabled, IntPtr be, ushort quality);

    /* 用 FLOAT64 取代浮点叶子；get_double 与 MMS 读走取代值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_double(IntPtr node, int enabled, double value, ushort quality);

    /* 用八位组取代 OctetN 叶子；get_octet 与 MMS 读走取代值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_octet(IntPtr node, int enabled, IntPtr data, UIntPtr n, ushort quality);

    /* 用位串取代 Dbpos/Check/品质叶子；get_bitstr 与 MMS 读走取代值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_bitstr(IntPtr node, int enabled, uint bits, int bit_len, ushort quality);

    /* 任意长度位串取代。bytes 排法同 iec_node_set_bitstr_bytes。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_substitute_bitstr_bytes(IntPtr node, int enabled, IntPtr bytes, int bit_len, ushort quality);

    /* 用 Unicode 取代 UTF-8 叶子；get vis 与 MMS 读走取代值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_node_substitute_utf8(IntPtr node, int enabled, string text, ushort quality);

    /* DAI、SDI 或模板 DA/BDA 的 sAddr。没写过返回空串。不要释放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_node_saddr(IntPtr node);

    /* 该节点或其祖先数据对象是否标了 SCL transient。空节点返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_node_transient(IntPtr node);

    /* GOOSE/SV 仿真。enable 非 0 后以太网 reserved1 最低位和 GOOSE simulation 为真。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_model_set_sim(IntPtr model, int enable);

    /* 读当前仿真开关（未考虑版本是否允许）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_sim(IntPtr model);

    /* Ed2 仿真是否真正生效（版本允许且已打开）。Ed1 恒为 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_model_sim_active(IntPtr model);

    /* Ed2 订阅监视：按 SCL 里已有的 GoCBRef/SvCBRef 填写 St/SimSt/LastStNum/ConfRevNum。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_watch_refresh(IntPtr model);

    /* 安装控制挂钩；真正 Operate 时回调 fn。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_control_set_handler(IntPtr model, IntPtr fn, IntPtr user);

    /* Select。对象带 stSeld 时置真；取消、超时或 operate-once 执行成功后清假。 SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_select(IntPtr model, string @ref, uint client_id, int test, IntPtr add_cause);

    /* SelectWithValue：先选择再记下 ctlVal、ctlNum、Test 和 origin。随后 Operate 这些参数必须一致。 orCat 须为 0～8；orIdent 最长 64，超出失败。SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_select_value(IntPtr model, string @ref, IntPtr cmd, IntPtr add_cause);

    /* Operate：执行控制命令并改过程状态。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_operate(IntPtr model, string @ref, IntPtr cmd, IntPtr add_cause);

    /* Cancel。SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_cancel(IntPtr model, string @ref, uint client_id, IntPtr add_cause);

    /* 带完整控制参数的 Cancel。SBOw 或挂起的 Operate 之后，ctlVal/ctlNum/Test/origin 必须一致。 SCL Services 没开 ReadWrite 时返回 IEC_ERR_STATE。没写 Services 时开放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_control_cancel_cmd(IntPtr model, string @ref, IntPtr cmd, IntPtr add_cause);

    /* 清过期选择、脉冲和 operTimeout。sboTimeout 到点后解除选择并记下 LastApplError Time-limit-over。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_control_tick(IntPtr model, uint now_ms);

    /* 读出最近一次服务跟踪。没有记过时 service 为 IEC_TRK_NONE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_trk_last(IntPtr model, IntPtr @out);

    /* 逻辑设备 LLN0.Beh.stVal，见 IEC_BEH_*。domain 可空（用第一个 LD）。缺省 1（on）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_ld_beh(IntPtr model, string domain);

    /* 逻辑设备 LLN0.Mod.stVal。缺省与 Beh 相同规则，找不到返回 1。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_ld_mod(IntPtr model, string domain);

    /* LLN0.Loc.stVal：1 就地，0 远方。缺省 0。就地时拒绝远方控制。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_ld_loc(IntPtr model, string domain);

    /* LLN0.Health.stVal，见 IEC_HEALTH_*。缺省 Ok。Alarm 拒绝控制。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_model_ld_health(IntPtr model, string domain);

    /* 切换激活定值组，sg 从 1 起。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sg_select_active(IntPtr model, int sg);

    /* 选择编辑定值组。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sg_select_edit(IntPtr model, int sg);

    /* 写编辑组布尔定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_bool(IntPtr model, string @ref, int value);

    /* 写编辑组整数定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_int(IntPtr model, string @ref, int value);

    /* 写编辑组浮点定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_float(IntPtr model, string @ref, float value);

    /* 写编辑组可见字符串定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_vis(IntPtr model, string @ref, string text);

    /* 写编辑组无符号定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_uint(IntPtr model, string @ref, uint value);

    /* 写编辑组 INT64 定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_int64(IntPtr model, string @ref, long value);

    /* 写编辑组 INT64U 定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_uint64(IntPtr model, string @ref, ulong value);

    /* 写编辑组 FLOAT64 定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_double(IntPtr model, string @ref, double value);

    /* 写编辑组 Unicode 定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_utf8(IntPtr model, string @ref, string text);

    /* 写编辑组时间定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_utc(IntPtr model, string @ref, IntPtr utc);

    /* 写编辑组八位组定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_octet(IntPtr model, string @ref, IntPtr data, UIntPtr n);

    /* INT128 定值。be 为 16 字节大端补码。非 128 位叶子返回 IEC_ERR_TYPE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_int128(IntPtr model, string @ref, IntPtr be);

    /* INT128U 定值。be 为 16 字节无符号大端。非 128 位叶子返回 IEC_ERR_TYPE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_uint128(IntPtr model, string @ref, IntPtr be);

    /* 位串定值（Check、Dbpos 等）。bit_len 须与 SCL 宽度一致。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_bitstr(IntPtr model, string @ref, uint bits, int bit_len);

    /* 任意长度位串定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_set_bitstr_bytes(IntPtr model, string @ref, IntPtr bytes, int bit_len);

    /* 确认编辑组，写入各定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sg_confirm(IntPtr model);

    /* 读激活组布尔定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_bool(IntPtr model, string @ref, IntPtr value);

    /* 读激活组整数定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_int(IntPtr model, string @ref, IntPtr value);

    /* 读激活组浮点定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_float(IntPtr model, string @ref, IntPtr value);

    /* 读激活组可见字符串定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_vis(IntPtr model, string @ref, IntPtr dst, UIntPtr cap);

    /* 读激活组无符号定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_uint(IntPtr model, string @ref, IntPtr value);

    /* 读激活组 INT64 定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_int64(IntPtr model, string @ref, IntPtr value);

    /* 读激活组 INT64U 定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_uint64(IntPtr model, string @ref, IntPtr value);

    /* 读激活组 FLOAT64 定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_double(IntPtr model, string @ref, IntPtr value);

    /* 读激活组 Unicode 定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_utf8(IntPtr model, string @ref, IntPtr dst, UIntPtr cap);

    /* 读激活组时间定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_utc(IntPtr model, string @ref, IntPtr utc);

    /* 读激活组八位组定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_octet(IntPtr model, string @ref, IntPtr dst, UIntPtr cap, IntPtr out_n);

    /* 读激活组 INT128 定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_int128(IntPtr model, string @ref, IntPtr be);

    /* 读激活组 INT128U 定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_uint128(IntPtr model, string @ref, IntPtr be);

    /* 读激活组位串定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_bitstr(IntPtr model, string @ref, IntPtr bits, IntPtr bit_len);

    /* 读当前激活组的任意长度位串定值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_sg_get_bitstr_bytes(IntPtr model, string @ref, IntPtr dst, UIntPtr cap, IntPtr bit_len);

    /* 当前激活组号 ActSG。没开 GetCBValues 返回 0。没写 Services 时开放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sg_active(IntPtr model);

    /* 当前编辑组号 EditSG。0 表示没有选择编辑组。没开 GetCBValues 返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sg_edit(IntPtr model);

    /* 读定值组个数 NumOfSG。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sg_count(IntPtr model);

    /* 最近一次切换激活组的时刻 LActTm。没开 GetCBValues 返回 IEC_ERR_STATE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sg_last_act(IntPtr model, IntPtr utc);

    /* Ed2.1：预留 SGCB。seconds>0 为秒数，<=0 释放。秒数换成毫秒不能超过 32 位无符号。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sg_reserve(IntPtr model, int seconds, uint client_id);

    /* SGCB.ResvTms 剩余秒。未预留或没有该属性时为 0。没开 GetCBValues 返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sg_resv_tms(IntPtr model);

    /* 预留 SGCB 的客户端编号。未预留为 0。没开 GetCBValues 返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sg_resv_owner(IntPtr model);

    /* 非 0 表示 BRCB。没开 GetCBValues 返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_buffered(IntPtr model, int index);

    /* enabled 非 0 使能；client_id 记下是谁使能的。URCB 停用后放开预留。BRCB 停用后若 ResvTms 或组态独占仍有效，预留保留。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_enable(IntPtr model, int index, int enabled, uint client_id);

    /* RptEnabled/ClientLN 个数。没有预配置客户端时为 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_client_count(IntPtr model, int index);

    /* 第 i 个 ClientLN，写成 ied/ld/ln。缓冲不够失败，不截断。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_client_at(IntPtr model, int index, int i, IntPtr buf, UIntPtr cap);

    /* Ed2：组态独占预留。exclusive 非 0 时 ResvTms 读为 -1，主站不能改预留、RptEna、组态、总召唤、PurgeBuf 或 EntryID。报告使能中不能改；改了 ConfRev 加一。关掉独占时清预留。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_set_resv_excl(IntPtr model, int index, int exclusive);

    /* max_bytes 是一条分段报告的内容上限。0 用缺省 900。一个成员超上限时仍整段发出。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_set_segment_max(IntPtr model, int index, int max_bytes);

    /* 总召唤。没使能或 TrgOps 没开 GI 时返回 IEC_ERR_STATE。SCL Services 没开报告时同样失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_gi(IntPtr model, int index);

    /* 缓冲里还没取走的条数。没开 GetCBValues 返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_buffered_count(IntPtr model, int index);

    /* 该报告实例的缓冲槽数。BRCB 为 1024；URCB 为 1。越界返回 0。没开 GetCBValues 返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_buf_cap(IntPtr model, int index);

    /* 关掉报告缓冲等待窗口，并按完整性周期发出全数据报告。now_ms 是单调毫秒。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_report_tick(IntPtr model, uint now_ms);

    /* 取出一条报告编码。dst/cap 是调用方缓冲区；out_len 写实际长度，可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_encode(IntPtr model, int index, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* 同上，再套进 MMS 信息报告。变量表名是 RPT。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_encode_mms(IntPtr model, int index, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* 最旧一条的 8 字节 EntryID 写入 id，不取出缓冲。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_head_entry(IntPtr model, int index, IntPtr id);

    /* 丢掉条目标识不大于 id 的已缓存报告。MMS 写 EntryID 时报告必须已停用。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_sync(IntPtr model, int index, IntPtr id);

    /* 清空这个报告实例的缓冲。MMS 写 PurgeBuf 时报告必须已停用。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_purge(IntPtr model, int index);

    /* 解开收到的报告报文（可带 MMS 外壳或仅报告结构）。写出报告标识、可选字段、分段序号等；data 写成员数据。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_parse(IntPtr pdu, UIntPtr len, IntPtr @out, IntPtr data, UIntPtr cap, IntPtr data_len);

    /* 报告包含位，bit0 是数据集第 0 个成员。IecRptPdu.inclusion 只保留前 32 位，成员更多时用本函数。 bits 写出打包位；cap 字节容量；nbits 写出位数，可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_inclusion(IntPtr pdu, UIntPtr len, IntPtr bits, UIntPtr cap, IntPtr nbits);

    /* 各成员 ReasonCode（IEC_TRG_*）。IecRptPdu.reason 只保留前 64 个成员。 reason 每成员 1 字节；cap 容量；nmem 写出成员数，可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_reason(IntPtr pdu, UIntPtr len, IntPtr reason, UIntPtr cap, IntPtr nmem);

    /* 把分段报告拼进调用方缓冲。第一段前把 acc 清零。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_report_reasm(IntPtr acc, IntPtr data, UIntPtr cap, IntPtr data_len, IntPtr pdu, UIntPtr len);

    /* GOOSE，以太网类型 IEC_ETH_GOOSE（0x88B8）。钩子收到的是完整以太网帧。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_goose_set_hook(IntPtr model, IntPtr fn, IntPtr user);

    /* 按心跳间隔推进 GOOSE 重传。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_goose_tick(IntPtr model, uint now_ms);

    /* 装置侧打开或关闭 GOOSE 发布（与主站写该控制块使能同一套状态）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_enable(IntPtr model, int index, int enabled);

    /* GSEControl/IEDName 订阅方个数。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_sub_count(IntPtr model, int index);

    /* 第 i 个订阅 IED 名。缓冲不够失败，不截断。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_sub_at(IntPtr model, int index, int i, IntPtr buf, UIntPtr cap);

    /* 设置 GOOSE 62351-6 密钥。alg 见 IEC_SEC_*；alg 为 0 关闭。key_id 不能是 0。 打开后发布帧带扩展，decode/apply 校验 MAC。IEC_SEC_AES_GCM_128 同时加密 APDU。 未设置时无签名帧行为不变。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_set_sec(IntPtr model, int alg, IntPtr key, UIntPtr key_n, uint key_id);

    /* 登记 GOOSE 62351-6 下一把密钥。参数与 iec_goose_set_sec 相同。alg 为 0 清除下一把。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_set_sec_next(IntPtr model, int alg, IntPtr key, UIntPtr key_n, uint key_id);

    /* 解开 GOOSE 以太网帧：应用标识、状态序号、重传序号、首个布尔成员。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_decode(IntPtr frame, UIntPtr len, IntPtr goid, UIntPtr goid_cap, IntPtr st_num, IntPtr sq_num, IntPtr bool_value, IntPtr has_bool);

    /* 取出 GOOSE allData（IEC_GOOSE_ALLDATA）。dst/cap 装成员 MMS Data；out_len 写长度，可空。 必选字段和 DatSet/goID 与 iec_goose_decode 同一套。allData 里每个成员必须是一条 MMS Data。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_alldata(IntPtr frame, UIntPtr len, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* 把 GOOSE allData 写进模型：按 goID 对数据集成员，再按 SCL Inputs/ExtRef 写本地节点。 DatSet 和 goID 不能空。写了 ClientServices 且没开 goose 时返回 IEC_ERR_STATE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_apply(IntPtr model, IntPtr frame, UIntPtr len);

    /* 订阅侧：该 GoCB 最近一帧仍在 timeAllowedtoLive 内。index 从 0 起，越界返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_live(IntPtr model, int index);

    /* 读 GoCB.DstAddress（PHYCOMADDR）。mac 必填；prio/vlan/appid 可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_phyaddr(IntPtr model, int index, IntPtr mac, IntPtr prio, IntPtr vlan, IntPtr appid);

    /* 写 GoCB.DstAddress。目的 MAC 必须是组播；PRIORITY 0–7，VLAN-ID 0–4095；APPID 只能 0000–3FFF；正在发布时返回 IEC_ERR_STATE。APPID 和目的 MAC 都不能和其他 GOOSE/SV 控制块重复。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_set_phyaddr(IntPtr model, int index, IntPtr mac, byte prio, ushort vlan, ushort appid);

    /* 取出采样值 ASDU 的 seqData（IEC_SV_SEQDATA）。dst/cap 装采样块；out_len 写长度，可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_alldata(IntPtr frame, UIntPtr len, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* 安装采样值发帧挂钩；钩子收到完整以太网帧（0x88BA）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_sv_set_hook(IntPtr model, IntPtr fn, IntPtr user);

    /* enable 非 0 按 9-2LE 打包整数通道。正在发布时返回 IEC_ERR_STATE。改了配置版本加一。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_92le(IntPtr model, int index, int enable);

    /* amp/q 各 nch 个通道；dst/cap 装采样 ASDU；out_len 写长度。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_92le_pack(IntPtr amp, IntPtr q, int nch, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* sample/n 是采样块；ch 从 0 起；amp/q 输出该通道。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_92le_get(IntPtr sample, UIntPtr n, int ch, IntPtr amp, IntPtr q);

    /* 发布该 SvCB 当前采样队列为一帧以太网。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_publish(IntPtr model, int index);

    /* 设置采样值 62351-6 密钥。参数与 iec_goose_set_sec 相同。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_sec(IntPtr model, int alg, IntPtr key, UIntPtr key_n, uint key_id);

    /* 登记采样值 62351-6 下一把密钥。参数与 iec_sv_set_sec 相同。alg 为 0 清除下一把。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_sec_next(IntPtr model, int alg, IntPtr key, UIntPtr key_n, uint key_id);

    /* 装置侧打开或关闭采样值发布（与主站写该控制块使能同一套状态）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_enable(IntPtr model, int index, int enabled);

    /* 读 SvCB.DstAddress（PHYCOMADDR）。mac 必填；prio/vlan/appid 可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_phyaddr(IntPtr model, int index, IntPtr mac, IntPtr prio, IntPtr vlan, IntPtr appid);

    /* 写 SvCB.DstAddress。MSVCB 目的必须是组播，USVCB 必须是单播；PRIORITY 0–7，VLAN-ID 0–4095；APPID 只能 4000–7FFF；正在发布时返回 IEC_ERR_STATE。APPID 和目的 MAC 都不能和其他 GOOSE/SV 控制块重复。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_phyaddr(IntPtr model, int index, IntPtr mac, byte prio, ushort vlan, ushort appid);

    /* 解开采样值以太网帧：采样标识、采样计数、采样内容。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_decode(IntPtr frame, UIntPtr len, IntPtr svid, UIntPtr svid_cap, IntPtr smp_cnt, IntPtr sample, IntPtr sample_len);

    /* 解开 savPdu 里全部 ASDU（含可选 datSet/refrTm/smpRate/smpMod/gmIdentity）。max 为 asdu 数组容量。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_decode_n(IntPtr frame, UIntPtr len, IntPtr asdu, int max, IntPtr out_n);

    /* 一帧发布的 ASDU 个数 noASDU，夹在 1～255。正在发布时返回 IEC_ERR_STATE。组态改了 ConfRev 加一。 SMVSettings nofASDU 为 Fix 时同样失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_noasdu(IntPtr model, int index, int n);

    /* 9-2 ASDU 可选字段位，见 IEC_SVOPT_*。0 表示用缺省（全开常用项）。保留位失败。正在发布时返回 IEC_ERR_STATE。 SMVSettings optFields 为 Fix 时同样失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_opt(IntPtr model, int index, uint opt);

    /* 把当前数据集打进采样队列。noASDU>1 时先多次 capture 再 publish，各 ASDU seqData 不同。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_capture(IntPtr model, int index);

    /* 外层 VLAN（QinQ）。outer 为 0 表示只打一层。outer 超过 4095 失败。正在发布时返回 IEC_ERR_STATE。改了配置版本加一。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_qinq(IntPtr model, int index, ushort outer);

    /* 开关该 GOOSE 控制块的 QinQ 双层 VLAN。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_set_qinq(IntPtr model, int index, ushort outer);

    /* 读 QinQ 外层 VLAN-ID。没装或只打一层时 *outer 为 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_qinq(IntPtr model, int index, IntPtr outer);

    /* 读 GOOSE QinQ 外层 VLAN-ID。只打一层时为 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_qinq(IntPtr model, int index, IntPtr outer);

    /* GOOSE INTEGER 定长。enable>0 强制 4 字节；0 压缩；<0 跟随版本（Ed2.1 起定长）。正在发布时返回 IEC_ERR_STATE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_set_fixed(IntPtr model, int index, int enable);

    /* 当前是否按定长编码。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_goose_fixed(IntPtr model, int index);

    /* SV INTEGER 定长。enable 含义同 iec_goose_set_fixed。Ed2.1 起按 9-2 宽度。正在发布时返回 IEC_ERR_STATE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_set_fixed(IntPtr model, int index, int enable);

    /* 该采样值控制块是否按 Ed2.1 定长编码。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_fixed(IntPtr model, int index);

    /* 按 svID/APPID/confRev 写入匹配的 SvCB 数据集；仿真帧在未进仿真时丢掉。 ExtRef 仅 serviceType=SMV 或 srcCBName 对上 SvCB，避免把 GOOSE 虚端子写成 seqData。 seqData 里 Unicode 必须是合法 UTF-8；VisibleString 只能是 ISO 646 可打印字符 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_apply(IntPtr model, IntPtr frame, UIntPtr len);

    /* 订阅侧：该 SvCB 最近一帧未超时（缺省 1 秒）。index 从 0 起，越界返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_sv_live(IntPtr model, int index);

    /* 装置侧日志条目的 Journal 变量。dst 依次排出各条里的 MMS Data；out_len 可空。没有变量时长度为 0。 每条 Journal-Variable 名字后面只能有一条 Data。名字写成 domain/LN$FC$数据名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_log_vars(IntPtr model, string name, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* name 不能空，且只能是 ISO 646 可打印字符。同名覆盖。最多 256 份，单份最多 64MiB。 SCL Services 没开 FileHandling 时返回 IEC_ERR_STATE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_file_add(IntPtr model, string name, IntPtr data, UIntPtr len);

    /* 按文件名取出进程内文件内容和长度。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_file_get(IntPtr model, string name, IntPtr data, IntPtr len);

    /* 删除进程内文件。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_file_delete(IntPtr model, string name);

    /* from 旧名，to 新名。文件名不能空，且只能是 ISO 646 可打印字符。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_file_rename(IntPtr model, string from, string to);

    /* 推进控制超时、报告周期和 GOOSE 重传。now_ms 是单调毫秒。采样值要显式 publish。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_runtime_tick(IntPtr model, uint now_ms);

    /* 已接受的 MMS 连接数（含尚未关联）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_server_conn_count(IntPtr server);

    /* 同时接受的 MMS 连接上限。n 夹在 1～IEC_MMS_ASSOC_MAX。已占用槽位不受影响。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_server_set_max_conn(IntPtr server, int n);

    /* 关联建立/拆除通知。fn 为 NULL 取消。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern void iec_server_set_assoc_hook(IntPtr server, IntPtr fn, IntPtr user);

    /* TCP 保活。idle_s 为 0 关闭。缺省 IEC_KA_IDLE/INTVL/CNT，装置与主站同一套。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_server_set_keepalive(IntPtr server, int idle_s, int interval_s, int cnt);

    /* 设置客户端 TCP 保活，与服务端同一套参数。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_set_keepalive(IntPtr client, int idle_s, int interval_s, int cnt);

    /* 服务端在报文传输前先做加密握手。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_server_set_tls(IntPtr server, string cert_file, string key_file);

    /* 双向 TLS：握手时要客户端证书。ca_file 可空。须先 set_tls。 SCL 关掉 none 且只开证书或强认证时，即使没调本函数也会要客户端证书。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_server_set_tls_ca(IntPtr server, string ca_file);

    /* 设置服务端 ACSE 口令；空串表示不要求认证。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_server_set_password(IntPtr server, string password);

    /* IEC 62351-4：服务端 ACSE 证书。cert/key 为 PEM；路径不存在时实验室自签。 打开后 AARQ 必须带对端证书，AARE 回本端证书。ca_file 可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_server_set_acse_cert(IntPtr server, string cert_file, string key_file, string ca_file);

    /* 把认证口令写入关联请求。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_set_password(IntPtr client, string password);

    /* 8-1 OSI 选择子。tsel/ssel/psel 为十六进制如 0001；ap_title 如 1,3,9999,23；ae_qual 小于 0 表示不发。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_set_osi(IntPtr client, string tsel, string ssel, string psel, string ap_title, int ae_qual);

    /* 服务端 COTP CC / AARE 用的选择子，写在模型 osi 上。SCL 已填则不必再调。 关联时被叫 PSEL 必须与模型选择子一致。模型配置了 AP-title 或 AE-qualifier 时，AARQ 必须对上。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_server_set_osi(IntPtr server, string tsel, string ssel, string psel, string ap_title, int ae_qual);

    /* 非 0 表示本构建能做 TLS 客户端握手。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_tls_supported();

    /* 对端装置的 61850 版本档。缺省最新档 Ed2.2（IEC_EDITION_LATEST）。 整套 8-1/9-2 不向下兼容，Ed1 装置须 set_ed。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_set_edition(IntPtr client, int edition);

    /* 主站按短名指定对端档；连 Ed1 装置必须调这个。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_set_edition_name(IntPtr client, string name);

    /* 读当前客户端会话的通讯档数值。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_edition(IntPtr client);

    /* 读当前客户端会话的通讯档短名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_client_edition_name(IntPtr client);

    /* 对端版本档是否具备 feat。compat 视为全开。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_edition_has(IntPtr client, int feat);

    /* 先 TLS 再 COTP/MMS。ca_file 为 PEM 信任锚，空则走系统信任库。端口常见 3782。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_connect_tls(IntPtr client, string host, ushort port, int timeout_ms, string ca_file);

    /* 客户端证书。随后 connect_tls 送给对端。Windows 上路径不存在时自签。路径超长返回 IEC_ERR_ARG。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_set_tls(IntPtr client, string cert_file, string key_file);

    /* IEC 62351-4：客户端 ACSE 证书。随后关联请求带证书，并校验 AARE 里的服务端证书。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_set_acse_cert(IntPtr client, string cert_file, string key_file, string ca_file);

    /* 关联协商结果。max_pdu 是 MMS PDU 上限；outstanding 是未完成确认请求上限。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_client_max_pdu(IntPtr client);

    /* 关联协商的未完成确认请求上限。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_client_outstanding(IntPtr client);

    /* 最近一次已发出确认请求的 invokeID。尚未发过确认请求时为 0。确认响应必须带回同一 invokeID。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint iec_client_last_invoke(IntPtr client);

    /* 发出读请求但不收响应，占用一条 outstanding。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_post_read(IntPtr client, string domain, string item);

    /* 发出写请求但不收响应，占用一条 outstanding。val 必须刚好是一条 MMS Data。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_post_write(IntPtr client, string domain, string item, IntPtr val, UIntPtr n);

    /* 收取一条 MMS PDU（配合 post_read / post_write）。应答必须是 Read 或 Write，invokeID 对上尚未完成的请求。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_wait_mms(IntPtr client, IntPtr resp, UIntPtr cap, IntPtr out_len);

    /* 客户端套接字非阻塞。on 非 0 打开；缺省 0 仍阻塞收满 TPKT。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_set_nonblock(IntPtr client, int on);

    /* 客户端是否按非阻塞收包。空句柄返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_nonblock(IntPtr client);

    /* 非阻塞时扫一次套接字。timeout_ms 为 0 只扫一遍。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_poll(IntPtr client, int timeout_ms);

    /* 取消指定 invoke 的未完成确认请求。已完成或不存在则失败。Cancel-Response / Cancel-Error 必须带回同一 invoke。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_cancel_invoke(IntPtr client, uint invoke);

    /* 一次读多个 MMS 变量，各成员 Data 依次排在 dst；任一条失败则整次失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_n(IntPtr client, string domain, IntPtr items, int nitem, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* 一次写多个 MMS 变量。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_n(IntPtr client, string domain, IntPtr items, int nitem, IntPtr values, UIntPtr len);

    /* 读一条服务端主动送来的信息报告。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_read_report(IntPtr client, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* 读一条已收到的报告，并按可选字段拆开。out/data 均可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_parse_report(IntPtr client, IntPtr @out, IntPtr data, UIntPtr cap, IntPtr data_len);

    /* 读 MMS 无符号整数叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_uint(IntPtr client, string domain, string item, IntPtr value);

    /* 写 MMS 无符号整数叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_uint(IntPtr client, string domain, string item, uint value);

    /* 读 MMS 有符号整数叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_int(IntPtr client, string domain, string item, IntPtr value);

    /* 写 MMS 有符号整数叶子。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_int(IntPtr client, string domain, string item, int value);

    /* 写控制结构。顺序是 ctlVal、origin、ctlNum、T、Test、Check。 ctl_val 是布尔控制值；ctl_num 是序号 0～255；test 非 0 为测试；check 只能是 bit0 同期和 bit1 联锁。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_control(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);

    /* Select：读 SBO。item 可以是 …$SBO、…$SBOw、…$Oper、…$Cancel 或数据对象名（自动加 $SBO）。 普通选择成功时 dst 写出对象引用 domain/LN$CO$DO；非 SBO 或已被他人选中时失败（空引用）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_select(IntPtr client, string domain, string item, IntPtr dst, UIntPtr cap);

    /* SelectWithValue：写 SBOw。item 可以是 …$SBOw、…$Oper、…$Cancel 或数据对象名（自动加 $SBOw）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_select_with_value(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);

    /* Operate：写 Oper。item 规则同 select_with_value，换成 $Oper。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_operate(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);

    /* Cancel：写 Cancel，解除选择。item 规则同 select_with_value，换成 $Cancel。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_control_cancel(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check);

    /* 按 IecCtlCmd 写 Oper/SBOw/Cancel：ctlVal 可以是布尔、双点、整数、浮点；带 origin。 orCat 只能 0～8；orIdent 最长 64；Check 只能两位；双点 ctlVal 只能 0～3。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_control_cmd(IntPtr client, string domain, string item, IntPtr cmd);

    /* TimeActivatedOperate。oper_tm 为 8 字节 UTC，到点才改状态。其它入参同 write_control。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_control_tm(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check, IntPtr oper_tm);

    /* TimeActivatedOperate：把 item 改成 Oper 再写带 operTm 的控制结构。到点才改过程状态。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_time_operate(IntPtr client, string domain, string item, int ctl_val, uint ctl_num, int test, int check, IntPtr oper_tm);

    /* 最近一次写请求前面捎带的信息报告：失败是 LastApplError，增强安全成功是 CommandTermination。 dst/cap 是缓冲区；out_len 写长度，可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_control_note(IntPtr client, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* 解开控制信息报告：失败原因或成功结束通知。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_parse_control_note(IntPtr pdu, UIntPtr len, IntPtr @out);

    /* 解开本客户端最近一次捎带的控制信息报告。无报告时 IEC_ERR_STATE。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_parse_control_note(IntPtr client, IntPtr @out);

    /* 位串。bit0 是报文里的第一位。OptFlds 为 10 位，TrgOps 为 6 位。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_bitstr(IntPtr client, string domain, string item, IntPtr bits);

    /* bits 不能超出 bit_len 位。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_bitstr(IntPtr client, string domain, string item, uint bits, int bit_len);

    /* 任意长度 MMS 位串。bytes/dst 的 bit0 在第一字节最高位。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_bitstr_bytes(IntPtr client, string domain, string item, IntPtr dst, UIntPtr cap, IntPtr bit_len);

    /* 最后一字节未用位必须为 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_bitstr_bytes(IntPtr client, string domain, string item, IntPtr bytes, int bit_len);

    /* dst/cap 装可见字符串。目标缓冲装不下时失败，不截断。内容须为 ISO 646 可打印字符。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_vis(IntPtr client, string domain, string item, IntPtr dst, UIntPtr cap);

    /* text 须为 ISO 646 可打印字符。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_vis(IntPtr client, string domain, string item, string text);

    /* 记下可见字符串上限。未 data_def 时写前按这个上限预检。cap 为 0 清掉，写回按 255。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_set_vis_cap(IntPtr client, string domain, string item, int cap);

    /* 已记下的可见字符串上限。没有则返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_vis_cap(IntPtr client, string domain, string item);

    /* 写八位组，用于报告控制块的 EntryID。data/len 是内容。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_octets(IntPtr client, string domain, string item, IntPtr data, UIntPtr len);

    /* 读八位组。dst/cap 装内容；out_len 写长度，可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_octets(IntPtr client, string domain, string item, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* 读 8 字节 UTC。utc 写出时间戳。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_utc(IntPtr client, string domain, string item, IntPtr utc);

    /* 写 8 字节 UTC。utc 是要写入的时间戳。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_utc(IntPtr client, string domain, string item, IntPtr utc);

    /* 名字列表。buf 里每行一个 LN$FC$DO。name_class 见 IEC_NAME_*。目标缓冲装不下时失败，不截断。 domain 若给出则不能空，且只能是 ISO 646 可打印字符。列逻辑设备时 domain 可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_name_count(IntPtr client, string domain);

    /* 列出命名变量。GetNameList 的 moreFollows 若出现必须是 1 字节 BOOLEAN；没带时按 ISO 缺省 TRUE。名字不能空。 名单后面不能剩半截。moreFollows 只能出现一次。应答服务体只能带名单和 moreFollows。名单里只能是名字，且不能空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_names(IntPtr client, string domain, IntPtr buf, UIntPtr cap);

    /* 按对象类列出名字。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_names_of(IntPtr client, string domain, int name_class, IntPtr buf, UIntPtr cap);

    /* GetServerDirectory。kind 见 IEC_DIR_*。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_directory(IntPtr client, int kind, IntPtr buf, UIntPtr cap);

    /* 取服务器里的逻辑设备目录（GetServerDirectory，LOGICAL-DEVICE）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_server_dir(IntPtr client, IntPtr buf, UIntPtr cap);

    /* MMS Identify。vendor/model/revision 都是可见字符串，vcap/mcap/rcap 是各自缓冲区长度。目标缓冲装不下时失败，不截断。 三段内容须为 ISO 646 可打印字符，且都不能空。厂家、型号、版本和可选语法表各只能出现一次。其余标签失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_identify(IntPtr client, IntPtr vendor, UIntPtr vcap, IntPtr model, UIntPtr mcap, IntPtr rev, UIntPtr rcap);

    /* 读服务器状态：逻辑状态 0 允许改，物理状态 0 表示运行。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_status(IntPtr client, IntPtr logical, IntPtr physical);

    /* GetDataDefinition。kind 里写 bool/int/uint/float/bitstr/vis/utc/octet/struct。类型描述后面不能剩半截。整数/位串/字符串/八位组/浮点必须带宽度。结构分量必须带名字和类型；数组必须带个数和元素类型。应答必须带且只能带一次 1 字节 mmsDeletable 和一份类型描述。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_data_def(IntPtr client, string domain, string item, IntPtr kind, UIntPtr cap);

    /* GetDataDefinition 嵌套文本，如 struct{stVal:bool,q:bitstr} 或 array[4]:float。类型描述后面不能剩半截。 结构分量必须带名字和类型；数组必须带个数和元素类型。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_data_def_text(IntPtr client, string domain, string item, IntPtr text, UIntPtr cap);

    /* 数据集。名字是 LN$数据集。读回各成员的 MMS Data 依次排在缓冲区里。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_dataset_names(IntPtr client, string domain, IntPtr buf, UIntPtr cap);

    /* 先拉目录，访问结果条数必须等于成员数。成功结果必须是 MMS Data 标签。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_dataset(IntPtr client, string domain, string item, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* GetDataSetDirectory。应答里域名和成员名必须成对，且必须带且只能带一次 1 字节 mmsDeletable。名单后面不能剩半截。 应答服务体只能带 mmsDeletable 和成员表。成员表里只能是 SEQUENCE，且每条必须带 ObjectName。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_dataset_dir(IntPtr client, string domain, string item, IntPtr buf, UIntPtr cap);

    /* members 是 nmem 个 MMS 成员名。至少要有一个成员。domain/item/成员名只能是 ISO 646 可打印字符。 应答必须是 DefineNamedVariableList 空响应。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_create_dataset(IntPtr client, string domain, string item, IntPtr members, int nmem);

    /* SetDataSetValues。values/len 是各成员 MMS Data 依次拼接。写入 Data 必须刚好是若干条 TLV，且每条必须是 MMS Data 标签。 写结果条数必须等于写入的 Data 条数。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_dataset(IntPtr client, string domain, string item, IntPtr values, UIntPtr len);

    /* 应答必须带且只能各带一次 numberMatched 和 numberDeleted；两者都非 0 才算删掉。 应答服务体只能带这两个计数。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_delete_dataset(IntPtr client, string domain, string item);

    /* 打开远端文件，写出句柄和长度。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_file_open(IntPtr client, string name, IntPtr frsm, IntPtr size);

    /* 按句柄读一块远端文件内容。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_file_read(IntPtr client, int frsm, IntPtr dst, UIntPtr cap, IntPtr out_len, IntPtr more);

    /* FileClose 必须带 frsmID。应答应为空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_file_close(IntPtr client, int frsm);

    /* FileDelete 应答应为空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_file_delete(IntPtr client, string name);

    /* FileRename 应答应为空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_file_rename(IntPtr client, string from, string to);

    /* 文件目录应答服务体只能带条目表和 moreFollows。条目必须是 SEQUENCE，且必须带 FileName 和 FileAttributes。 FileName 不能空；FileAttributes 必须带 sizeOfFile。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_file_dir(IntPtr client, IntPtr buf, UIntPtr cap);

    /* 读远端文件长度和最近修改时间。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_file_attr(IntPtr client, string name, IntPtr size, IntPtr mtime);

    /* 把源文件拉到服务端目标名（对端来取或进程内复制）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_file_obtain(IntPtr client, string source, string dest);

    /* 在客户端侧准备文件，供对端来拉。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_file_add(IntPtr client, string name, IntPtr data, UIntPtr len);

    /* 客户端作为文件服务时的 FileRead 块长。n 为 0 恢复 4096。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_set_file_chunk(IntPtr client, UIntPtr n);

    /* 读客户端作为文件服务时的 FileRead 块长。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern UIntPtr iec_client_file_chunk(IntPtr client);

    /* GetFile：连续 FileOpen/FileRead/FileClose，把内容写入 dst。out_len 写长度，可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_file_get(IntPtr client, string name, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* 读出缓冲或非缓冲报告控制块当前各属性。item 是 LN$BR$实例 或 LN$RP$实例。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_get_rcb(IntPtr client, string domain, string item, IntPtr info);

    /* 读出 GOOSE 控制块当前各属性。item 是 LN$GO$控制块。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_get_gocb(IntPtr client, string domain, string item, IntPtr info);

    /* 读出组播或单播采样值控制块当前各属性。item 是 LN$MS$ 或 LN$US$ 控制块。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_get_svcb(IntPtr client, string domain, string item, IntPtr info);

    /* 读出定值组控制块当前各属性。item 如 LLN0$SP$SGCB。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_get_sgcb(IntPtr client, string domain, string item, IntPtr info);

    /* 切换当前生效的定值组 / 选定要编辑的定值组 / 确认编辑组。sg 从 1 起。item 是 LN$SP$SGCB。SGCB 已被别的客户端预留时失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_sg_select_active(IntPtr client, string domain, string item, uint sg);

    /* 选定要编辑的定值组，组号从 1 起。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_sg_select_edit(IntPtr client, string domain, string item, uint sg);

    /* 确认编辑组，新定值要等切换到激活组后才读到。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_sg_confirm(IntPtr client, string domain, string item);

    /* 读出日志控制块当前各属性。item 是 LN$LG$控制块。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_get_lcb(IntPtr client, string domain, string item, IntPtr info);

    /* 打开或关闭控制块：报告上送、GOOSE 发布、采样值发布、记日志。定值组没有这项。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_cb_enable(IntPtr client, string domain, string item, int enabled);

    /* 读控制块当前是否已打开。enabled 写出 0 关、1 开。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_cb_enabled(IntPtr client, string domain, string item, IntPtr enabled);

    /* 对该报告发总召唤，立刻上送当前数据集。item 是 LN$BR$或 LN$RP$实例。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_report_gi(IntPtr client, string domain, string item);

    /* 清空缓冲报告里已缓存的条目。非缓冲报告没有这项。item 是 LN$BR$实例。RptEna 为真时失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_report_purge(IntPtr client, string domain, string item);

    /* 按条目标识对齐缓冲：丢掉编号不大于 id 的已缓存报告。非缓冲报告没有这项。id 为 8 字节。RptEna 为真时失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_report_sync(IntPtr client, string domain, string item, IntPtr id);

    /* 设置报告可选字段（是否带序号、时标、数据集名等，10 位，见 IEC_RPT_*）。报告已打开时不能改。 服务端只接受 9 或 10 位；bit0 不能置。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_report_optflds(IntPtr client, string domain, string item, uint bits);

    /* 设置报告触发条件（数据变化、品质变化、总召唤等，6 位）。报告已打开时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_report_trgops(IntPtr client, string domain, string item, uint bits);

    /* 设置报告缓冲等待时间（毫秒，到期再发）。报告已打开时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_report_buftm(IntPtr client, string domain, string item, uint ms);

    /* 设置报告完整性周期（毫秒，到期发全数据；0 表示不按周期发）。报告已打开时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_report_intgpd(IntPtr client, string domain, string item, uint ms);

    /* 设置报告标识字符串。报告已打开时不能改。rptid 只能是 ISO 646 可打印字符。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_report_rptid(IntPtr client, string domain, string item, string rptid);

    /* 设置报告关联的数据集。找不到数据集则失败。报告已打开时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_report_datset(IntPtr client, string domain, string item, string datset);

    /* 设置 GOOSE 事件后最短重传间隔（毫秒）。正在发布时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_gocb_mintime(IntPtr client, string domain, string item, uint ms);

    /* 设置 GOOSE 稳定后心跳重传间隔（毫秒）。正在发布时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_gocb_maxtime(IntPtr client, string domain, string item, uint ms);

    /* 设置 GOOSE 应用标识。正在发布时不能改。组态改了配置版本加一。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_gocb_goid(IntPtr client, string domain, string item, string goid);

    /* 设置 GOOSE 关联的数据集。找不到数据集则失败。正在发布时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_gocb_datset(IntPtr client, string domain, string item, string datset);

    /* 设置 GOOSE 报文里整数是否定长编码。第 2.1 版起才有；正在发布时不能改。组态改了配置版本加一。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_gocb_fixed(IntPtr client, string domain, string item, int enable);

    /* 设置采样率。超过 65535 失败。正在发布时不能改。组态改了配置版本加一。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_svcb_smprate(IntPtr client, string domain, string item, uint rate);

    /* 设置组播/单播采样标识。正在发布时不能改。组态改了配置版本加一。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_svcb_svid(IntPtr client, string domain, string item, string svid);

    /* 设置采样模式：只能 0/1/2。第 1 版没有这项。正在发布时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_svcb_smpmod(IntPtr client, string domain, string item, uint mod);

    /* 设置采样同步标识：0 未同步，1 本地，2 全局。正在发布时不能改。组态改了配置版本加一。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_svcb_smpsynch(IntPtr client, string domain, string item, uint synch);

    /* 设置一帧以太网里装几个采样块（1～255）。正在发布时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_svcb_noasdu(IntPtr client, string domain, string item, uint n);

    /* 设置采样值可选字段（时标、采样率等，8 位，见 IEC_SVOPT_*）。正在发布时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_svcb_optflds(IntPtr client, string domain, string item, uint bits);

    /* 设置采样值报文里整数是否定长编码。第 2.1 版起才有；正在发布时不能改。组态改了配置版本加一。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_svcb_fixed(IntPtr client, string domain, string item, int enable);

    /* 设置采样值关联的数据集。找不到数据集则失败。正在发布时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_svcb_datset(IntPtr client, string domain, string item, string datset);

    /* 设置日志触发条件（数据变化等，6 位）。正在记日志时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_lcb_trgops(IntPtr client, string domain, string item, uint bits);

    /* 设置日志完整性周期（毫秒；0 表示不按周期记）。正在记日志时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_lcb_intgpd(IntPtr client, string domain, string item, uint ms);

    /* 设置日志缓冲等待时间（毫秒）。正在记日志时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_lcb_buftm(IntPtr client, string domain, string item, uint ms);

    /* 设置日志关联的数据集。找不到数据集则失败。正在记日志时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_lcb_datset(IntPtr client, string domain, string item, string datset);

    /* 设置日志引用（记到哪本日志）。空串失败。正在记日志时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_lcb_logref(IntPtr client, string domain, string item, string logref);

    /* 设置日志条目要带哪些可选字段（序号、时标等，8 位）。正在记日志时不能改。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_lcb_optflds(IntPtr client, string domain, string item, uint bits);

    /* 预留控制块：非缓冲报告/单播采样值写 0 或 1；缓冲报告/定值组写剩余秒，0 表示释放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_cb_reserve(IntPtr client, string domain, string item, int resv_tms);

    /* 读预留状态。非缓冲报告/单播采样值写出 0 或 1；缓冲报告/定值组写出剩余秒，独占为 -1。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_cb_reserved(IntPtr client, string domain, string item, IntPtr resv_tms);

    /* 读 GOOSE/采样值目的地址（网卡地址、优先级、虚拟局域网、应用标识）。item 是控制块名或已带 $DstAddress。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_phyaddr(IntPtr client, string domain, string item, IntPtr mac, IntPtr prio, IntPtr vlan, IntPtr appid);

    /* 写 GOOSE/采样值目的地址。PRIORITY 0–7，VLAN-ID 0–4095；GOOSE APPID 只能 0000–3FFF，采样值只能 4000–7FFF；越界返回 IEC_ERR_ARG。正在发布时不能改。组态改了配置版本加一。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_write_phyaddr(IntPtr client, string domain, string item, IntPtr mac, byte prio, ushort vlan, ushort appid);

    /* 读指定日志的全部条目到 buf。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_log_read(IntPtr client, string journal, IntPtr buf, UIntPtr cap);

    /* 读日志条目的 Journal 变量 MMS Data。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_log_vars(IntPtr client, string journal, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* 只读指定条目标识之后的日志条目。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_log_after(IntPtr client, string journal, IntPtr entry, UIntPtr n, IntPtr buf, UIntPtr cap);

    /* initializeJournal。应答必须带且只能带一个删除条数。应答服务体只能带这个条数。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_log_clear(IntPtr client, string journal);

    /* reportJournalStatus。应答必须带且只能带一个 currentEntries 和一次 1 字节 mmsDeletable。 条数和 mmsDeletable 要穿过确认 PDU 和高位服务标签。应答服务体只能带这两项。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_log_status(IntPtr client, string journal, IntPtr entries);

    /* GetServerDirectory(LOG)：MMS GetNameList 对象类 8。buf 每行一个日志名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_log_names(IntPtr client, IntPtr buf, UIntPtr cap);

    /* GetLogicalDeviceDirectory：从命名变量列表抽出逻辑节点名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_ln_dir(IntPtr client, string domain, IntPtr buf, UIntPtr cap);

    /* GetLogicalNodeDirectory。ln 是逻辑节点名；acsi 见 IEC_LN_*；buf 每行一个 MMS 名。ln 只能是 ISO 646 可打印字符。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_ln_objects(IntPtr client, string domain, string ln, int acsi, IntPtr buf, UIntPtr cap);

    /* 列出数据对象下的数据属性名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_data_dir(IntPtr client, string domain, string item, IntPtr buf, UIntPtr cap);

    /* GetAllDataValues：读该 LN 下各数据对象 MMS Data（不含报告/GOOSE/SVCB），依次排在 dst。 每个数据对象一条 AccessResult；成功结果必须是 MMS Data 标签。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_read_all(IntPtr client, string domain, string ln, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* 列出该 LN 下各类控制块 MMS 名（GetLogicalNodeDirectory 的汇总）。 7-2 GetAllCBValues 要当前值，用 iec_client_all_cb_values。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_all_cb(IntPtr client, string domain, string ln, IntPtr buf, UIntPtr cap);

    /* GetAllCBValues：按控制块读出当前 MMS Data（RptEna/GoEna/SvEna 等），依次排在 dst。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_all_cb_values(IntPtr client, string domain, string ln, IntPtr dst, UIntPtr cap, IntPtr out_len);

    /* QueryLogByTime。start_ms/stop_ms 是 Unix 秒，与条目时间转成的秒比较。 线上 rangeStart/rangeStop 必须是成对的 6 字节 BinaryTime。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_log_by_time(IntPtr client, string journal, uint start_ms, uint stop_ms, IntPtr buf, UIntPtr cap);

    /* 控制块 DatSet 第 index 个成员。GoCB / MSVCB / LCB 共用。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_ds_ref(IntPtr client, string domain, string cb, int index, IntPtr buf, UIntPtr cap);

    /* 成员在 DatSet 里的序号，从 0 起。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_ds_element(IntPtr client, string domain, string cb, string member, IntPtr index);

    /* GetGoReference：gocb 是 LN$GO$控制块，index 从 0 起，buf 写出数据集成员 MMS 名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_goose_ref(IntPtr client, string domain, string gocb, int index, IntPtr buf, UIntPtr cap);

    /* GetGOOSEElementNumber：member 是数据集成员 MMS 名，index 写出从 0 起的序号。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_goose_element(IntPtr client, string domain, string gocb, string member, IntPtr index);

    /* GetMSVReference / GetUSVReference。svcb 是 LN$MS$ 或 LN$US$ 控制块。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_sv_ref(IntPtr client, string domain, string svcb, int index, IntPtr buf, UIntPtr cap);

    /* 取采样值数据集成员序号（GetMSVElementNumber / GetUSVElementNumber）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_client_sv_element(IntPtr client, string domain, string svcb, string member, IntPtr index);

    /* MMS Cancel：取消最近一次确认请求的 invoke。连接仍可用。无未完成请求时失败。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_cancel(IntPtr client);

    /* MMS Abort，对应 ACSI Abort。成功后连接不再发请求。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_abort(IntPtr client);

    /* MMS Conclude，对应 ACSI Release。成功后连接不再发请求。Conclude-Response 应为空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_client_release(IntPtr client);

    /* 最近一次客户端错误文本。没有错误时是空串。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_client_last_error(IntPtr client);

    /* 组以太网帧：目的/源 MAC、可选 VLAN、EtherType、9-2 头（APPID、长度、reserved1 仿真位）。 装不下返回 0。frame 输出。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern UIntPtr iec_eth_apdu(IntPtr frame, UIntPtr cap, IntPtr dst, IntPtr src, int vlan, byte prio, ushort vlan_id, ushort etype, ushort appid, IntPtr apdu, UIntPtr apdu_len, int sim);

    /* 同上，vlan_outer 非 0 时先打外层 802.1Q 再打内层（QinQ）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern UIntPtr iec_eth_apdu_qinq(IntPtr frame, UIntPtr cap, IntPtr dst, IntPtr src, int vlan, byte prio, ushort vlan_id, ushort vlan_outer, ushort etype, ushort appid, IntPtr apdu, UIntPtr apdu_len, int sim);

    /* 跳过 MAC 和一层或两层 802.1Q（QinQ），核对以太网类型。*off 指向 9-2 头的 APPID。 对不上类型返回 -1。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_eth_find(IntPtr frame, UIntPtr len, ushort etype, IntPtr off);

    /* 跳过以太网头和 8 字节 9-2 头，得到 APDU。etype 为 IEC_ETH_GOOSE 或 IEC_ETH_SV。 9-2 长度必须覆盖 APDU。无签名时 Reserved1 只能是 0 或仿真位，Reserved2 必须是 0。 62351-6 扩展时 Reserved1 低 12 位是扩展长度，Reserved2 是头 CRC。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_eth_apdu_body(IntPtr frame, UIntPtr len, ushort etype, IntPtr apdu, IntPtr apdu_n);

    /* 读 9-2 头的 APPID 和 reserved1 仿真位。源 MAC 组播、长度不对则失败。 无签名时 Reserved1/Reserved2 仍按原规则；带 62351-6 扩展时核 CRC。仿真位认 0x0100 与 0x8000。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_eth_92hdr(IntPtr frame, UIntPtr len, ushort etype, IntPtr appid, IntPtr sim);

    /* 解析一层或两层 802.1Q。返回标签个数 0～2，失败 -1。 outer 第一层 VLAN-ID（QinQ 外层）；inner 第二层，只有一层时 inne。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_eth_vlans(IntPtr frame, UIntPtr len, IntPtr outer, IntPtr inner, IntPtr prio);

    /* 解析最多两层 802.1Q 的完整 TCI（PCP 3 位 + DEI 1 位 + VID 12 位）。 没有该层则对应输出为 0。返回标签个数 0～2，失败 -1。outer/inner 可空。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_eth_tci(IntPtr frame, UIntPtr len, IntPtr outer, IntPtr inner);

    /* 取出目的/源 MAC（帧前 12 字节）。dst/src 可空。帧短于 12 字节返回 -1。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_eth_macs(IntPtr frame, UIntPtr len, IntPtr dst, IntPtr src);

    /* SCL 的 MAC-Address：AA-BB-… 或冒号分隔。失败返回 -1。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_parse_mac(string s, IntPtr mac);

    /* SCL 的 APPID：四位十六进制，可带 0x 前缀。失败返回 -1。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_parse_appid(string s, IntPtr appid);

    /* 短名：Ed1、Ed2、Ed2.1、Ed2.2；未知返回空串。不要释放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_edition_name(int edition);

    /* SCL 命名空间标签，如 IEC 61850-6:2007B4。未知返回空串。不要释放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_edition_ns(int edition);

    /* 由短名、数字或 2007B4 这类标签解析。不认识返回 -1。 接受 Ed1 / 1 / 2003 / Ed2.1 / 2.1 / 2007B4 / compat（compat 为 0）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_edition_from_name(string name);

    /* 由 SCL 根元素 version/revision/release 推断（Header 文档版本不要传这里）。 version/revision/release 均可空。无法判断返回 0。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
    public static extern int iec_edition_from_scl(string version, string revision, string release);

    /* edition 为 0（兼容）或大于等于 need 时返回非 0。need 用 IEC_EDITION_2 / 2_1 等。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_edition_allows(int edition, int need);

    /* 该版本是否具备 feat（IEC_FEAT_*）。compat(0) 视为具备已实现的全部能力。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_edition_has(int edition, int feat);

    /* 功能短名，如 ResvTms。未知返回空串。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_edition_feat_name(int feat);

    /* 该版本已实现能力清单，逗号分隔。静态串，不要释放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_edition_features(int edition);

    /* 本库当前最新通讯档，等于 IEC_EDITION_LATEST（Ed2.2）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_edition_latest();

    /* 支持的通讯大版本个数：Ed1、Ed2、Ed2.1、Ed2.2（不含 compat）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_edition_count();

    /* 第 index 个大版本的数值。0=Ed1，1=Ed2，2=Ed2.1，3=Ed2.2。越界返回 -1。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_edition_at(int index);

    /* 短名清单，逗号分隔：Ed1,Ed2,Ed2.1,Ed2.2。静态串，不要释放。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr iec_edition_names();

    /* 整套 8-1/9-2 是否向下兼容。61850 各大版不是，固定返回 0。 因此不能靠“填最新就能连旧装置”；空模型/新客户端仍默认最新档，对 Ed1 必须显式设短名。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_edition_backward_ok();

    /* newer 的 MMS 可选属性是否覆盖 older（Ed2.1 与 Ed2.2 视为同一档）。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_edition_mms_superset(int newer, int older);

    /* GOOSE/SV 编码是否同一档：仅自身相等，或 Ed2.1↔Ed2.2。compat 视为可试。 */
    [DllImport(Lib, CallingConvention = CallingConvention.Cdecl)]
    public static extern int iec_edition_wire_compat(int a, int b);

    /* 把 C 返回的静态或库内字符串指针转成 .NET 字符串。 */
    public static string Text(IntPtr p) => p == IntPtr.Zero ? "" : Marshal.PtrToStringAnsi(p) ?? "";
}

sealed partial class Model : IDisposable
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
    /* FileRead 一块上限。n 为 0 恢复 4096。 */
    public int SetFileChunk(UIntPtr n) => Native.iec_model_set_file_chunk(handle, n);
    /* 当前 FileRead 块长。 */
    public UIntPtr FileChunk() => Native.iec_model_file_chunk(handle);
    /* ObtainFile 忙时排队。缺省关闭。 */
    public int SetObtainQueue(int on) => Native.iec_model_set_obtain_queue(handle, on);
    /* ObtainFile 排队是否打开。 */
    public int ObtainQueue() => Native.iec_model_obtain_queue(handle);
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
