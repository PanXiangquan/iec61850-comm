package iec61850;

/* Java 调用层，使用 JDK 17 的 incubator foreign。
   Windows 加载 dll，Linux（含麒麟、统信 UOS、openEuler）加载 so，macOS 加载 dylib。
   这套声明不区分 x86 和 ARM，由 JDK 按本机 ABI 调用。 */

import jdk.incubator.foreign.CLinker;
import jdk.incubator.foreign.FunctionDescriptor;
import jdk.incubator.foreign.MemoryAccess;
import jdk.incubator.foreign.MemoryAddress;
import jdk.incubator.foreign.MemorySegment;
import jdk.incubator.foreign.ResourceScope;
import jdk.incubator.foreign.SymbolLookup;

import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodType;
import java.nio.file.Files;
import java.nio.file.Path;

final class Native {
    private static final MethodHandle version;
    private static final MethodHandle strerror;
    private static final MethodHandle modelCreate;
    private static final MethodHandle modelDestroy;
    private static final MethodHandle loadFile;
    private static final MethodHandle loadFileIed;
    private static final MethodHandle setStatus;
    private static final MethodHandle domainCount;
    private static final MethodHandle domainName;
    private static final MethodHandle lnCount;
    private static final MethodHandle lnAt;
    private static final MethodHandle datasetCount;
    private static final MethodHandle datasetItem;
    private static final MethodHandle datasetMemberCount;
    private static final MethodHandle datasetMemberAt;
    private static final MethodHandle datasetDynamic;
    private static final MethodHandle datasetCreate;
    private static final MethodHandle datasetDelete;
    private static final MethodHandle datasetModify;
    private static final MethodHandle datasetRead;
    private static final MethodHandle datasetWrite;
    private static final MethodHandle modelNames;
    private static final MethodHandle serverDir;
    private static final MethodHandle lnDir;
    private static final MethodHandle lnObjects;
    private static final MethodHandle datasetDir;
    private static final MethodHandle dataDir;
    private static final MethodHandle dataDef;
    private static final MethodHandle dataDefText;
    private static final MethodHandle dataRead;
    private static final MethodHandle dataWrite;
    private static final MethodHandle readAll;
    private static final MethodHandle allCb;
    private static final MethodHandle allCbValues;
    private static final MethodHandle controlCount;
    private static final MethodHandle controlRef;
    private static final MethodHandle controlSelected;
    private static final MethodHandle controlRemainMs;
    private static final MethodHandle controlTimed;
    private static final MethodHandle controlOperTm;
    private static final MethodHandle controlTimedRemainS;
    private static final MethodHandle controlModel;
    private static final MethodHandle nodeSubOn;
    private static final MethodHandle nodeSubQuality;
    private static final MethodHandle setUtf8;
    private static final MethodHandle getUtf8;
    private static final MethodHandle setBtime;
    private static final MethodHandle getBtime;
    private static final MethodHandle identify;
    private static final MethodHandle status;
    private static final MethodHandle dsRef;
    private static final MethodHandle dsElement;
    private static final MethodHandle gooseRef;
    private static final MethodHandle gooseElement;
    private static final MethodHandle svRef;
    private static final MethodHandle svElement;
    private static final MethodHandle logStatus;
    private static final MethodHandle find;
    private static final MethodHandle setBool;
    private static final MethodHandle getBool;
    private static final MethodHandle setFloat;
    private static final MethodHandle getFloat;
    private static final MethodHandle reportCount;
    private static final MethodHandle reportId;
    private static final MethodHandle reportItem;
    private static final MethodHandle reportDatset;
    private static final MethodHandle reportConfRev;
    private static final MethodHandle reportEnabled;
    private static final MethodHandle reportInfo;
    private static final MethodHandle reportSetOptflds;
    private static final MethodHandle reportSetTrgops;
    private static final MethodHandle reportSetBuftm;
    private static final MethodHandle reportSetIntgpd;
    private static final MethodHandle reportSetRptid;
    private static final MethodHandle reportSetDatset;
    private static final MethodHandle reportReserve;
    private static final MethodHandle reportReserved;
    private static final MethodHandle gooseCount;
    private static final MethodHandle gooseId;
    private static final MethodHandle gooseItem;
    private static final MethodHandle gooseDatset;
    private static final MethodHandle gooseConfRev;
    private static final MethodHandle gooseEnabled;
    private static final MethodHandle gooseStNum;
    private static final MethodHandle gooseSqNum;
    private static final MethodHandle gooseInfo;
    private static final MethodHandle gooseSetMinMs;
    private static final MethodHandle gooseSetMaxMs;
    private static final MethodHandle gooseSetId;
    private static final MethodHandle gooseSetDatset;
    private static final MethodHandle svCount;
    private static final MethodHandle svId;
    private static final MethodHandle svItem;
    private static final MethodHandle svDatset;
    private static final MethodHandle svConfRev;
    private static final MethodHandle svEnabled;
    private static final MethodHandle svSmpCnt;
    private static final MethodHandle svSmpRate;
    private static final MethodHandle svSmpMod;
    private static final MethodHandle svNoasdu;
    private static final MethodHandle svInfo;
    private static final MethodHandle svSetSmpRate;
    private static final MethodHandle svSetId;
    private static final MethodHandle svSetSmpMod;
    private static final MethodHandle svSetSmpSynch;
    private static final MethodHandle svSetDatset;
    private static final MethodHandle svReserve;
    private static final MethodHandle svReserved;
    private static final MethodHandle lcbCount;
    private static final MethodHandle lcbId;
    private static final MethodHandle lcbItem;
    private static final MethodHandle lcbDatset;
    private static final MethodHandle lcbEnabled;
    private static final MethodHandle lcbEnable;
    private static final MethodHandle lcbInfo;
    private static final MethodHandle lcbSetTrgops;
    private static final MethodHandle lcbSetIntgpd;
    private static final MethodHandle lcbSetBuftm;
    private static final MethodHandle lcbSetDatset;
    private static final MethodHandle lcbSetLogref;
    private static final MethodHandle lcbSetOptflds;
    private static final MethodHandle logWrite;
    private static final MethodHandle logCount;
    private static final MethodHandle logRead;
    private static final MethodHandle logAfter;
    private static final MethodHandle logByTime;
    private static final MethodHandle logClear;
    private static final MethodHandle logNames;
    private static final MethodHandle fileCount;
    private static final MethodHandle fileName;
    private static final MethodHandle fileDir;
    private static final MethodHandle fileAttr;
    private static final MethodHandle fileObtain;
    private static final MethodHandle sgcbInfo;
    private static final MethodHandle serverCreate;
    private static final MethodHandle serverDestroy;
    private static final MethodHandle serverListen;
    private static final MethodHandle serverPort;
    private static final MethodHandle serverPoll;
    private static final MethodHandle serverStop;
    private static final MethodHandle serverRunning;
    private static final MethodHandle clientCreate;
    private static final MethodHandle clientDestroy;
    private static final MethodHandle clientConnect;
    private static final MethodHandle clientClose;
    private static final MethodHandle clientReadBool;
    private static final MethodHandle clientWriteBool;
    private static final MethodHandle clientReadFloat;
    private static final MethodHandle clientWriteFloat;
    private static final MethodHandle clientReadDouble;
    private static final MethodHandle clientWriteDouble;

    static {
        loadLibrary();
        CLinker linker = CLinker.getInstance();
        /* 返回库版本静态字符串，不要释放 */
        version = down(linker, "iec_version", MethodType.methodType(MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_POINTER));
        /* 把 IEC_ERR_* 译成短句 */
        strerror = down(linker, "iec_strerror", MethodType.methodType(MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_INT));
        /* 创建空模型，失败返回空 */
        modelCreate = down(linker, "iec_model_create", MethodType.methodType(MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_POINTER));
        /* 释放模型以及它拥有的报告缓冲、日志和文件副本 */
        modelDestroy = down(linker, "iec_model_destroy", MethodType.methodType(void.class, MemoryAddress.class),
                FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 从 SCL 文件装入模型 */
        loadFile = down(linker, "iec_model_load_file",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 从 SCL 文件装入指定 IED 和 AccessPoint */
        loadFileIed = down(linker, "iec_model_load_file_ied",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class,
                        MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER,
                        CLinker.C_POINTER));
        /* 装置侧改 GetServerStatus */
        setStatus = down(linker, "iec_model_set_status",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 逻辑设备个数（MMS 域名个数） */
        domainCount = down(linker, "iec_model_domain_count", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 个 MMS 域名，从 0 起 */
        domainName = down(linker, "iec_model_domain_name",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 指定逻辑设备下的逻辑节点个数 */
        lnCount = down(linker, "iec_model_ln_count",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 第 index 个逻辑节点，从 0 起 */
        lnAt = down(linker, "iec_model_ln_at",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 指定逻辑设备下的数据集个数 */
        datasetCount = down(linker, "iec_model_dataset_count",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 第 index 个数据集 MMS 名 LN$name */
        datasetItem = down(linker, "iec_model_dataset_item",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER,
                        CLinker.C_LONG_LONG));
        /* 数据集成员个数 */
        datasetMemberCount = down(linker, "iec_model_dataset_member_count",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 第 index 个数据集成员节点 */
        datasetMemberAt = down(linker, "iec_model_dataset_member_at",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 非 0 表示 CreateDataSet 建的可删数据集 */
        datasetDynamic = down(linker, "iec_model_dataset_dynamic",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 装置侧 CreateDataSet。members 是 char**。 */
        datasetCreate = down(linker, "iec_model_dataset_create",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧 DeleteDataSet。只能删动态数据集。 */
        datasetDelete = down(linker, "iec_model_dataset_delete",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 装置侧改预配置数据集的成员。members 是 char**。 */
        datasetModify = down(linker, "iec_model_dataset_modify",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧 GetDataSetValues。 */
        datasetRead = down(linker, "iec_model_dataset_read",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        /* 装置侧 SetDataSetValues。 */
        datasetWrite = down(linker, "iec_model_dataset_write",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        modelNames = down(linker, "iec_model_names",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        serverDir = down(linker, "iec_model_server_dir",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        lnDir = down(linker, "iec_model_ln_dir",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        lnObjects = down(linker, "iec_model_ln_objects",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        datasetDir = down(linker, "iec_model_dataset_dir",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        dataDir = down(linker, "iec_model_data_dir",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        dataDef = down(linker, "iec_model_data_def",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        dataDefText = down(linker, "iec_model_data_def_text",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        dataRead = down(linker, "iec_model_data_read",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        dataWrite = down(linker, "iec_model_data_write",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        readAll = down(linker, "iec_model_read_all",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        allCb = down(linker, "iec_model_all_cb",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        allCbValues = down(linker, "iec_model_all_cb_values",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER));
        controlCount = down(linker, "iec_control_count",
                MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        controlRef = down(linker, "iec_control_ref",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        controlSelected = down(linker, "iec_control_selected",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        controlRemainMs = down(linker, "iec_control_remain_ms",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        controlTimed = down(linker, "iec_control_timed",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        controlOperTm = down(linker, "iec_control_oper_tm",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        controlTimedRemainS = down(linker, "iec_control_timed_remain_s",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        controlModel = down(linker, "iec_control_model",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        nodeSubOn = down(linker, "iec_node_sub_on",
                MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        nodeSubQuality = down(linker, "iec_node_sub_quality",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        setUtf8 = down(linker, "iec_node_set_utf8",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        getUtf8 = down(linker, "iec_node_get_utf8",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        setBtime = down(linker, "iec_node_set_btime",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        getBtime = down(linker, "iec_node_get_btime",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        identify = down(linker, "iec_model_identify",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        status = down(linker, "iec_model_status",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        dsRef = down(linker, "iec_model_ds_ref",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        dsElement = down(linker, "iec_model_ds_element",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        gooseRef = down(linker, "iec_goose_ref",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        gooseElement = down(linker, "iec_goose_element",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        svRef = down(linker, "iec_sv_ref",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        svElement = down(linker, "iec_sv_element",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        logStatus = down(linker, "iec_log_status",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 按 ref（domain/LN.DO.DA）查找节点 */
        find = down(linker, "iec_model_find",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写布尔叶子；种类不符返回 IEC_ERR_TYPE */
        setBool = down(linker, "iec_node_set_bool", MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 读布尔叶子到 value */
        getBool = down(linker, "iec_node_get_bool",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写浮点叶子 */
        setFloat = down(linker, "iec_node_set_float",
                MethodType.methodType(int.class, MemoryAddress.class, float.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_FLOAT));
        /* 读浮点叶子 */
        getFloat = down(linker, "iec_node_get_float",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 模型里报告控制块实例个数 */
        reportCount = down(linker, "iec_report_count", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 个报告实例的 RptID */
        reportId = down(linker, "iec_report_id",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name */
        reportItem = down(linker, "iec_report_item",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 第 index 个报告实例的 DatSet */
        reportDatset = down(linker, "iec_report_datset",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个报告实例的 ConfRev */
        reportConfRev = down(linker, "iec_report_conf_rev",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个报告实例是否已使能 */
        reportEnabled = down(linker, "iec_report_enabled",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧读第 index 个报告实例当前各属性 */
        reportInfo = down(linker, "iec_report_info",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        reportSetOptflds = down(linker, "iec_report_set_optflds",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        reportSetTrgops = down(linker, "iec_report_set_trgops",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        reportSetBuftm = down(linker, "iec_report_set_buftm",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        reportSetIntgpd = down(linker, "iec_report_set_intgpd",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        reportSetRptid = down(linker, "iec_report_set_rptid",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        reportSetDatset = down(linker, "iec_report_set_datset",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        reportReserve = down(linker, "iec_report_reserve",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        reportReserved = down(linker, "iec_report_reserved",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 模型里 GOOSE 控制块个数 */
        gooseCount = down(linker, "iec_goose_count", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 个 GoCB 的 GoID */
        gooseId = down(linker, "iec_goose_id",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 GoCB 的 MMS 名 LN$GO$name */
        gooseItem = down(linker, "iec_goose_item",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 第 index 个 GoCB 的 DatSet */
        gooseDatset = down(linker, "iec_goose_datset",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 GoCB 的 ConfRev */
        gooseConfRev = down(linker, "iec_goose_conf_rev",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 GoCB 是否正在发布 */
        gooseEnabled = down(linker, "iec_goose_enabled",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 GoCB 当前 stNum */
        gooseStNum = down(linker, "iec_goose_st_num",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 GoCB 当前 sqNum */
        gooseSqNum = down(linker, "iec_goose_sq_num",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧读第 index 个 GoCB 当前各属性 */
        gooseInfo = down(linker, "iec_goose_info",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        gooseSetMinMs = down(linker, "iec_goose_set_min_ms",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        gooseSetMaxMs = down(linker, "iec_goose_set_max_ms",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        gooseSetId = down(linker, "iec_goose_set_id",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        gooseSetDatset = down(linker, "iec_goose_set_datset",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 模型里采样值控制块个数 */
        svCount = down(linker, "iec_sv_count", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 个 SvCB 的 svID */
        svId = down(linker, "iec_sv_id",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 的 MMS 名 */
        svItem = down(linker, "iec_sv_item",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 第 index 个 SvCB 的 DatSet */
        svDatset = down(linker, "iec_sv_datset",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 的 ConfRev */
        svConfRev = down(linker, "iec_sv_conf_rev",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 是否正在发布 */
        svEnabled = down(linker, "iec_sv_enabled",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 当前 smpCnt */
        svSmpCnt = down(linker, "iec_sv_smp_cnt",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 的 SmpRate */
        svSmpRate = down(linker, "iec_sv_smp_rate",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 的 SmpMod */
        svSmpMod = down(linker, "iec_sv_smp_mod",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 SvCB 的 noASDU */
        svNoasdu = down(linker, "iec_sv_noasdu",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧读第 index 个 SvCB 当前各属性 */
        svInfo = down(linker, "iec_sv_info",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        svSetSmpRate = down(linker, "iec_sv_set_smp_rate",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        svSetId = down(linker, "iec_sv_set_id",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        svSetSmpMod = down(linker, "iec_sv_set_smp_mod",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        svSetSmpSynch = down(linker, "iec_sv_set_smp_synch",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        svSetDatset = down(linker, "iec_sv_set_datset",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        svReserve = down(linker, "iec_sv_reserve",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_INT));
        svReserved = down(linker, "iec_sv_reserved",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        /* 模型里日志控制块个数 */
        lcbCount = down(linker, "iec_lcb_count", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 第 index 个 LCB 的 LogRef（SCL logName） */
        lcbId = down(linker, "iec_lcb_id",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 LCB 的 MMS 名 LN$LG$name */
        lcbItem = down(linker, "iec_lcb_item",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        /* 第 index 个 LCB 的 DatSet */
        lcbDatset = down(linker, "iec_lcb_datset",
                MethodType.methodType(MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 第 index 个 LCB 是否记日志 */
        lcbEnabled = down(linker, "iec_lcb_enabled",
                MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 装置侧打开或关闭日志记录 */
        lcbEnable = down(linker, "iec_lcb_enable",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        /* 装置侧读第 index 个 LCB 当前各属性 */
        lcbInfo = down(linker, "iec_lcb_info",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        lcbSetTrgops = down(linker, "iec_lcb_set_trgops",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        lcbSetIntgpd = down(linker, "iec_lcb_set_intgpd",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        lcbSetBuftm = down(linker, "iec_lcb_set_buftm",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        lcbSetDatset = down(linker, "iec_lcb_set_datset",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        lcbSetLogref = down(linker, "iec_lcb_set_logref",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER));
        lcbSetOptflds = down(linker, "iec_lcb_set_optflds",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT));
        logWrite = down(linker, "iec_log_write",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        logCount = down(linker, "iec_log_count",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        logRead = down(linker, "iec_log_read",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        logAfter = down(linker, "iec_log_after",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, long.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        logByTime = down(linker, "iec_log_by_time",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, int.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        logClear = down(linker, "iec_log_clear",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        logNames = down(linker, "iec_log_names",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        fileCount = down(linker, "iec_file_count",
                MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        fileName = down(linker, "iec_file_name",
                MethodType.methodType(int.class, MemoryAddress.class, int.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        fileDir = down(linker, "iec_file_dir",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, long.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_LONG_LONG));
        fileAttr = down(linker, "iec_file_attr",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        fileObtain = down(linker, "iec_file_obtain",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 装置侧读定值组控制块当前各属性 */
        sgcbInfo = down(linker, "iec_sgcb_info",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 按模型创建 MMS 服务端，失败返回空 */
        serverCreate = down(linker, "iec_server_create", MethodType.methodType(MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_POINTER, CLinker.C_POINTER));
        /* 关闭监听并释放服务端 */
        serverDestroy = down(linker, "iec_server_destroy", MethodType.methodType(void.class, MemoryAddress.class),
                FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 绑定 IP/端口开始监听；port 为 0 由系统分配 */
        serverListen = down(linker, "iec_server_listen",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, short.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_SHORT));
        /* 读实际监听端口 */
        serverPort = down(linker, "iec_server_port", MethodType.methodType(short.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_SHORT, CLinker.C_POINTER));
        /* 在调用线程处理一次套接字事件 */
        serverPoll = down(linker, "iec_server_poll", MethodType.methodType(int.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_INT));
        /* 请求停止 poll 循环 */
        serverStop = down(linker, "iec_server_request_stop", MethodType.methodType(void.class, MemoryAddress.class),
                FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 服务端是否仍在运行 */
        serverRunning = down(linker, "iec_server_running", MethodType.methodType(int.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER));
        /* 创建 MMS 客户端，失败返回空 */
        clientCreate = down(linker, "iec_client_create", MethodType.methodType(MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_POINTER));
        /* 关闭连接并释放客户端 */
        clientDestroy = down(linker, "iec_client_destroy", MethodType.methodType(void.class, MemoryAddress.class),
                FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 完成 COTP 和 MMS 关联 */
        clientConnect = down(linker, "iec_client_connect",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, short.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_SHORT, CLinker.C_INT));
        /* 关闭连接，不释放客户端对象 */
        clientClose = down(linker, "iec_client_close", MethodType.methodType(void.class, MemoryAddress.class),
                FunctionDescriptor.ofVoid(CLinker.C_POINTER));
        /* 读 MMS 布尔叶子 */
        clientReadBool = down(linker, "iec_client_read_bool",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 MMS 布尔叶子 */
        clientWriteBool = down(linker, "iec_client_write_bool",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, int.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_INT));
        /* 读 MMS 浮点叶子 */
        clientReadFloat = down(linker, "iec_client_read_float",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 MMS 浮点叶子 */
        clientWriteFloat = down(linker, "iec_client_write_float",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, float.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_FLOAT));
        /* 读 MMS FLOAT64 叶子；32 位浮点会提升成 double */
        clientReadDouble = down(linker, "iec_client_read_double",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER));
        /* 写 MMS FLOAT64 叶子 */
        clientWriteDouble = down(linker, "iec_client_write_double",
                MethodType.methodType(int.class, MemoryAddress.class, MemoryAddress.class, MemoryAddress.class, double.class),
                FunctionDescriptor.of(CLinker.C_INT, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_POINTER, CLinker.C_DOUBLE));
    }

    private Native() {}

    /* 按操作系统选择库文件名，并用绝对路径加载，避免依赖进程的库搜索路径。 */
    private static void loadLibrary() {
        String env = System.getenv("IEC61850_LIB");
        String os = System.getProperty("os.name", "").toLowerCase();
        String file = os.contains("win") ? "libiec61850.dll"
                : os.contains("mac") ? "libiec61850.dylib"
                : "libiec61850.so";
        Path[] candidates = new Path[] {
                env == null || env.isEmpty() ? null : Path.of(env),
                Path.of("build", "bin", file).toAbsolutePath(),
                Path.of("..", "..", "build", "bin", file).toAbsolutePath()
        };
        for (Path path : candidates) {
            if (path != null && Files.isRegularFile(path)) {
                System.load(path.toString());
                return;
            }
        }
        throw new UnsatisfiedLinkError("找不到 " + file + "，先编译 C 库或设置 IEC61850_LIB");
    }

    private static MethodHandle down(CLinker linker, String name, MethodType type, FunctionDescriptor desc) {
        MemoryAddress symbol = SymbolLookup.loaderLookup().lookup(name)
                .orElseThrow(() -> new UnsatisfiedLinkError(name));
        return linker.downcallHandle(symbol, type, desc);
    }

    static void check(int rc) {
        if (rc != 0) {
            throw new IecException(text(strerror(rc)));
        }
    }

    static String text(MemoryAddress address) {
        if (address == null || address.equals(MemoryAddress.NULL)) {
            return "";
        }
        return CLinker.toJavaString(address);
    }

    /* 返回库版本静态字符串。 */
    static String version() {
        try {
            return text((MemoryAddress) version.invokeExact());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 把 IEC_ERR_* 译成短句（C 字符串指针）。 */
    static MemoryAddress strerror(int rc) {
        try {
            return (MemoryAddress) strerror.invokeExact(rc);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 创建空模型。 */
    static MemoryAddress modelCreate() {
        try {
            return (MemoryAddress) modelCreate.invokeExact();
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 释放模型以及报告缓冲、日志和文件副本。 */
    static void modelDestroy(MemoryAddress model) {
        try {
            modelDestroy.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 从 SCL 文件装入模型。 */
    static int loadFile(MemoryAddress model, String path) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cpath = CLinker.toCString(path, scope).address();
            return (int) loadFile.invokeExact(model, cpath);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 从 SCL 文件装入指定 IED 和 AccessPoint。ied/ap 可空表示第一个。 */
    static int loadFileIed(MemoryAddress model, String path, String ied, String ap) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cpath = CLinker.toCString(path, scope).address();
            MemoryAddress cied = ied == null ? MemoryAddress.NULL : CLinker.toCString(ied, scope).address();
            MemoryAddress cap = ap == null ? MemoryAddress.NULL : CLinker.toCString(ap, scope).address();
            return (int) loadFileIed.invokeExact(model, cpath, cied, cap);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧改 GetServerStatus。 */
    static int setStatus(MemoryAddress model, int logical, int physical) {
        try {
            return (int) setStatus.invokeExact(model, logical, physical);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 逻辑设备个数（MMS 域名个数）。 */
    static int domainCount(MemoryAddress model) {
        try {
            return (int) domainCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 MMS 域名，从 0 起。 */
    static String domainName(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) domainName.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 指定逻辑设备下的逻辑节点个数。domain 可空表示第一个 LD。 */
    static int lnCount(MemoryAddress model, String domain) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            return (int) lnCount.invokeExact(model, cdom);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个逻辑节点。 */
    static MemoryAddress lnAt(MemoryAddress model, String domain, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            return (MemoryAddress) lnAt.invokeExact(model, cdom, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 指定逻辑设备下的数据集个数。domain 可空表示第一个 LD。 */
    static int datasetCount(MemoryAddress model, String domain) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            return (int) datasetCount.invokeExact(model, cdom);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个数据集 MMS 名。 */
    static String datasetItem(MemoryAddress model, String domain, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            check((int) datasetItem.invokeExact(model, cdom, index, buf.address(), 160L));
            return text(buf.address());
        } catch (Throwable e) {
            if (e instanceof IecException) throw (IecException) e;
            throw new IecException(e.getMessage());
        }
    }

    /* 数据集成员个数。item 形如 LN$name。 */
    static int datasetMemberCount(MemoryAddress model, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            return (int) datasetMemberCount.invokeExact(model, cdom, citem);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个数据集成员节点。 */
    static MemoryAddress datasetMemberAt(MemoryAddress model, String domain, String item, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            return (MemoryAddress) datasetMemberAt.invokeExact(model, cdom, citem, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 非 0 表示 CreateDataSet 建的可删数据集。 */
    static int datasetDynamic(MemoryAddress model, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            return (int) datasetDynamic.invokeExact(model, cdom, citem);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧 CreateDataSet。members 是 MMS 成员名。 */
    static int datasetCreate(MemoryAddress model, String domain, String item, String[] members) {
        int nmem = members == null ? 0 : members.length;
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            MemoryAddress arr = MemoryAddress.NULL;
            if (nmem > 0) {
                long psz = CLinker.C_POINTER.byteSize();
                MemorySegment ptrs = MemorySegment.allocateNative(nmem * psz, scope);
                for (int i = 0; i < nmem; i++) {
                    MemoryAddress s = members[i] == null ? MemoryAddress.NULL : CLinker.toCString(members[i], scope).address();
                    MemoryAccess.setAddressAtIndex(ptrs, i, s);
                }
                arr = ptrs.address();
            }
            return (int) datasetCreate.invokeExact(model, cdom, citem, arr, nmem);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧 DeleteDataSet。只能删动态数据集。 */
    static int datasetDelete(MemoryAddress model, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            return (int) datasetDelete.invokeExact(model, cdom, citem);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧改预配置数据集的成员。 */
    static int datasetModify(MemoryAddress model, String domain, String item, String[] members) {
        int nmem = members == null ? 0 : members.length;
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            MemoryAddress arr = MemoryAddress.NULL;
            if (nmem > 0) {
                long psz = CLinker.C_POINTER.byteSize();
                MemorySegment ptrs = MemorySegment.allocateNative(nmem * psz, scope);
                for (int i = 0; i < nmem; i++) {
                    MemoryAddress s = members[i] == null ? MemoryAddress.NULL : CLinker.toCString(members[i], scope).address();
                    MemoryAccess.setAddressAtIndex(ptrs, i, s);
                }
                arr = ptrs.address();
            }
            return (int) datasetModify.invokeExact(model, cdom, citem, arr, nmem);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧 GetDataSetValues。返回写出长度。 */
    static int datasetRead(MemoryAddress model, String domain, String item, byte[] dst) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            int cap = dst == null ? 0 : dst.length;
            MemorySegment buf = MemorySegment.allocateNative(cap < 1 ? 1 : cap, scope);
            MemorySegment out = MemorySegment.allocateNative(8, scope);
            int rc = (int) datasetRead.invokeExact(model, cdom, citem, buf.address(), (long) cap, out.address());
            if (rc == 0 && dst != null) {
                int n = (int) MemoryAccess.getLongAtOffset(out, 0);
                if (n > cap) n = cap;
                for (int i = 0; i < n; i++) dst[i] = MemoryAccess.getByteAtOffset(buf, i);
                return n;
            }
            return rc;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧 SetDataSetValues。 */
    static int datasetWrite(MemoryAddress model, String domain, String item, byte[] values) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            int n = values == null ? 0 : values.length;
            MemoryAddress p = MemoryAddress.NULL;
            if (n > 0) {
                MemorySegment buf = MemorySegment.allocateNative(n, scope);
                for (int i = 0; i < n; i++) MemoryAccess.setByteAtOffset(buf, i, values[i]);
                p = buf.address();
            }
            return (int) datasetWrite.invokeExact(model, cdom, citem, p, (long) n);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String names(MemoryAddress model, String domain, int nameClass) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(8192, scope);
            int rc = (int) modelNames.invokeExact(model, cdom, nameClass, buf.address(), 8192L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String serverDir(MemoryAddress model) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            int rc = (int) serverDir.invokeExact(model, buf.address(), 4096L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String lnDir(MemoryAddress model, String domain) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            int rc = (int) lnDir.invokeExact(model, cdom, buf.address(), 4096L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String dataDef(MemoryAddress model, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(64, scope);
            int rc = (int) dataDef.invokeExact(model, cdom, citem, buf.address(), 64L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int dataRead(MemoryAddress model, String domain, String item, byte[] dst) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            int cap = dst == null ? 0 : dst.length;
            MemorySegment buf = MemorySegment.allocateNative(cap == 0 ? 1 : cap, scope);
            MemorySegment out = MemorySegment.allocateNative(8, scope);
            int rc = (int) dataRead.invokeExact(model, cdom, citem, buf.address(), (long) cap, out.address());
            if (rc == 0 && dst != null) {
                int n = (int) MemoryAccess.getLongAtOffset(out, 0);
                if (n > cap) n = cap;
                for (int i = 0; i < n; i++) dst[i] = MemoryAccess.getByteAtOffset(buf, i);
                return n;
            }
            return rc;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int dataWrite(MemoryAddress model, String domain, String item, byte[] values) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress citem = item == null ? MemoryAddress.NULL : CLinker.toCString(item, scope).address();
            int n = values == null ? 0 : values.length;
            MemoryAddress p = MemoryAddress.NULL;
            if (n > 0) {
                MemorySegment buf = MemorySegment.allocateNative(n, scope);
                for (int i = 0; i < n; i++) MemoryAccess.setByteAtOffset(buf, i, values[i]);
                p = buf.address();
            }
            return (int) dataWrite.invokeExact(model, cdom, citem, p, (long) n);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int readAll(MemoryAddress model, String domain, String ln, byte[] dst) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress cln = ln == null ? MemoryAddress.NULL : CLinker.toCString(ln, scope).address();
            int cap = dst == null ? 0 : dst.length;
            MemorySegment buf = MemorySegment.allocateNative(cap == 0 ? 1 : cap, scope);
            MemorySegment out = MemorySegment.allocateNative(8, scope);
            int rc = (int) readAll.invokeExact(model, cdom, cln, buf.address(), (long) cap, out.address());
            if (rc == 0 && dst != null) {
                int n = (int) MemoryAccess.getLongAtOffset(out, 0);
                if (n > cap) n = cap;
                for (int i = 0; i < n; i++) dst[i] = MemoryAccess.getByteAtOffset(buf, i);
                return n;
            }
            return rc;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int controlCount(MemoryAddress model) {
        try {
            return (int) controlCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int controlRemainMs(MemoryAddress model, String ref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cref = ref == null ? MemoryAddress.NULL : CLinker.toCString(ref, scope).address();
            return (int) controlRemainMs.invokeExact(model, cref);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int controlTimed(MemoryAddress model, String ref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cref = ref == null ? MemoryAddress.NULL : CLinker.toCString(ref, scope).address();
            MemorySegment pending = MemorySegment.allocateNative(4, scope);
            int rc = (int) controlTimed.invokeExact(model, cref, pending.address());
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return MemoryAccess.getIntAtOffset(pending, 0);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int controlTimedRemainS(MemoryAddress model, String ref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cref = ref == null ? MemoryAddress.NULL : CLinker.toCString(ref, scope).address();
            return (int) controlTimedRemainS.invokeExact(model, cref);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int controlModel(MemoryAddress model, String ref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cref = ref == null ? MemoryAddress.NULL : CLinker.toCString(ref, scope).address();
            MemorySegment cm = MemorySegment.allocateNative(4, scope);
            int rc = (int) controlModel.invokeExact(model, cref, cm.address());
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return MemoryAccess.getIntAtOffset(cm, 0);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int nodeSubOn(MemoryAddress node) {
        try {
            return (int) nodeSubOn.invokeExact(node);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int nodeSubQuality(MemoryAddress node) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment q = MemorySegment.allocateNative(2, scope);
            int rc = (int) nodeSubQuality.invokeExact(node, q.address());
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return Short.toUnsignedInt(MemoryAccess.getShortAtOffset(q, 0));
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int fileObtain(MemoryAddress model, String source, String dest) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cs = source == null ? MemoryAddress.NULL : CLinker.toCString(source, scope).address();
            MemoryAddress cd = dest == null ? MemoryAddress.NULL : CLinker.toCString(dest, scope).address();
            return (int) fileObtain.invokeExact(model, cs, cd);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String identify(MemoryAddress model) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment vendor = MemorySegment.allocateNative(64, scope);
            MemorySegment mdl = MemorySegment.allocateNative(64, scope);
            MemorySegment rev = MemorySegment.allocateNative(80, scope);
            int rc = (int) identify.invokeExact(model, vendor.address(), 64L, mdl.address(), 64L, rev.address(), 80L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(vendor.address()) + "/" + CLinker.toJavaString(mdl.address()) + "/" + CLinker.toJavaString(rev.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int status(MemoryAddress model) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment logical = MemorySegment.allocateNative(4, scope);
            MemorySegment physical = MemorySegment.allocateNative(4, scope);
            return (int) status.invokeExact(model, logical.address(), physical.address());
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String gooseRef(MemoryAddress model, String domain, String gocb, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress cg = gocb == null ? MemoryAddress.NULL : CLinker.toCString(gocb, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            int rc = (int) gooseRef.invokeExact(model, cdom, cg, index, buf.address(), 160L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String svRef(MemoryAddress model, String domain, String svcb, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdom = domain == null ? MemoryAddress.NULL : CLinker.toCString(domain, scope).address();
            MemoryAddress cs = svcb == null ? MemoryAddress.NULL : CLinker.toCString(svcb, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            int rc = (int) svRef.invokeExact(model, cdom, cs, index, buf.address(), 160L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int logStatus(MemoryAddress model, String name) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cname = name == null ? MemoryAddress.NULL : CLinker.toCString(name, scope).address();
            MemorySegment n = MemorySegment.allocateNative(4, scope);
            int rc = (int) logStatus.invokeExact(model, cname, n.address());
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return MemoryAccess.getIntAtOffset(n, 0);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String logRead(MemoryAddress model, String name) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cname = name == null ? MemoryAddress.NULL : CLinker.toCString(name, scope).address();
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            int rc = (int) logRead.invokeExact(model, cname, buf.address(), 4096L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String logNames(MemoryAddress model) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            int rc = (int) logNames.invokeExact(model, buf.address(), 4096L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int logClear(MemoryAddress model, String name) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cname = name == null ? MemoryAddress.NULL : CLinker.toCString(name, scope).address();
            return (int) logClear.invokeExact(model, cname);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int fileCount(MemoryAddress model) {
        try {
            return (int) fileCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static String fileDir(MemoryAddress model) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(4096, scope);
            int rc = (int) fileDir.invokeExact(model, buf.address(), 4096L);
            if (rc != 0) throw new IecException(text(strerror(rc)));
            return CLinker.toJavaString(buf.address());
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 按 ref（domain/LN.DO.DA）查找节点。 */
    static MemoryAddress find(MemoryAddress model, String ref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cref = CLinker.toCString(ref, scope).address();
            return (MemoryAddress) find.invokeExact(model, cref);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写布尔叶子。 */
    static int setBool(MemoryAddress node, int value) {
        try {
            return (int) setBool.invokeExact(node, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读布尔叶子，返回 0/1。 */
    static int getBool(MemoryAddress node) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) getBool.invokeExact(node, box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写浮点叶子。 */
    static int setFloat(MemoryAddress node, float value) {
        try {
            return (int) setFloat.invokeExact(node, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读浮点叶子。 */
    static float getFloat(MemoryAddress node) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) getFloat.invokeExact(node, box.address()));
            return MemoryAccess.getFloat(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 模型里报告控制块实例个数。 */
    static int reportCount(MemoryAddress model) {
        try {
            return (int) reportCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个报告实例的 RptID。 */
    static String reportId(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) reportId.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个报告实例的 MMS 名。 */
    static String reportItem(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            check((int) reportItem.invokeExact(model, index, buf.address(), 160L));
            return text(buf.address());
        } catch (Throwable e) {
            if (e instanceof IecException) throw (IecException) e;
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个报告实例的 DatSet。 */
    static String reportDatset(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) reportDatset.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个报告实例的 ConfRev。 */
    static int reportConfRev(MemoryAddress model, int index) {
        try {
            return (int) reportConfRev.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个报告实例是否已使能。 */
    static int reportEnabled(MemoryAddress model, int index) {
        try {
            return (int) reportEnabled.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧读第 index 个报告实例当前各属性。info 指向 IecRcbInfo。 */
    static int reportInfo(MemoryAddress model, int index, MemoryAddress info) {
        try {
            return (int) reportInfo.invokeExact(model, index, info);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetOptflds(MemoryAddress model, int index, int bits) {
        try {
            return (int) reportSetOptflds.invokeExact(model, index, bits);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetTrgops(MemoryAddress model, int index, int bits) {
        try {
            return (int) reportSetTrgops.invokeExact(model, index, bits);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetBuftm(MemoryAddress model, int index, int ms) {
        try {
            return (int) reportSetBuftm.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetIntgpd(MemoryAddress model, int index, int ms) {
        try {
            return (int) reportSetIntgpd.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetRptid(MemoryAddress model, int index, String rptid) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = CLinker.toCString(rptid, scope).address();
            return (int) reportSetRptid.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportSetDatset(MemoryAddress model, int index, String datset) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = datset == null ? MemoryAddress.NULL : CLinker.toCString(datset, scope).address();
            return (int) reportSetDatset.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportReserve(MemoryAddress model, int index, int resvTms, int clientId) {
        try {
            return (int) reportReserve.invokeExact(model, index, resvTms, clientId);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int reportReserved(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) reportReserved.invokeExact(model, index, box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 模型里 GOOSE 控制块个数。 */
    static int gooseCount(MemoryAddress model) {
        try {
            return (int) gooseCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 的 GoID。 */
    static String gooseId(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) gooseId.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 的 MMS 名。 */
    static String gooseItem(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            check((int) gooseItem.invokeExact(model, index, buf.address(), 160L));
            return text(buf.address());
        } catch (Throwable e) {
            if (e instanceof IecException) throw (IecException) e;
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 的 DatSet。 */
    static String gooseDatset(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) gooseDatset.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 的 ConfRev。 */
    static int gooseConfRev(MemoryAddress model, int index) {
        try {
            return (int) gooseConfRev.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 是否正在发布。 */
    static int gooseEnabled(MemoryAddress model, int index) {
        try {
            return (int) gooseEnabled.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 当前 stNum。 */
    static int gooseStNum(MemoryAddress model, int index) {
        try {
            return (int) gooseStNum.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 GoCB 当前 sqNum。 */
    static int gooseSqNum(MemoryAddress model, int index) {
        try {
            return (int) gooseSqNum.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧读第 index 个 GoCB 当前各属性。info 指向 IecGoCbInfo。 */
    static int gooseInfo(MemoryAddress model, int index, MemoryAddress info) {
        try {
            return (int) gooseInfo.invokeExact(model, index, info);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int gooseSetMinMs(MemoryAddress model, int index, int ms) {
        try {
            return (int) gooseSetMinMs.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int gooseSetMaxMs(MemoryAddress model, int index, int ms) {
        try {
            return (int) gooseSetMaxMs.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int gooseSetId(MemoryAddress model, int index, String goid) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = CLinker.toCString(goid, scope).address();
            return (int) gooseSetId.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int gooseSetDatset(MemoryAddress model, int index, String datset) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = datset == null ? MemoryAddress.NULL : CLinker.toCString(datset, scope).address();
            return (int) gooseSetDatset.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 模型里采样值控制块个数。 */
    static int svCount(MemoryAddress model) {
        try {
            return (int) svCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 svID。 */
    static String svId(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) svId.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 MMS 名。 */
    static String svItem(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            check((int) svItem.invokeExact(model, index, buf.address(), 160L));
            return text(buf.address());
        } catch (Throwable e) {
            if (e instanceof IecException) throw (IecException) e;
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 DatSet。 */
    static String svDatset(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) svDatset.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 ConfRev。 */
    static int svConfRev(MemoryAddress model, int index) {
        try {
            return (int) svConfRev.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 是否正在发布。 */
    static int svEnabled(MemoryAddress model, int index) {
        try {
            return (int) svEnabled.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 当前 smpCnt。 */
    static int svSmpCnt(MemoryAddress model, int index) {
        try {
            return (int) svSmpCnt.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 SmpRate。 */
    static int svSmpRate(MemoryAddress model, int index) {
        try {
            return (int) svSmpRate.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 SmpMod。 */
    static int svSmpMod(MemoryAddress model, int index) {
        try {
            return (int) svSmpMod.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 SvCB 的 noASDU。 */
    static int svNoasdu(MemoryAddress model, int index) {
        try {
            return (int) svNoasdu.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧读第 index 个 SvCB 当前各属性。info 指向 IecSvCbInfo。 */
    static int svInfo(MemoryAddress model, int index, MemoryAddress info) {
        try {
            return (int) svInfo.invokeExact(model, index, info);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svSetSmpRate(MemoryAddress model, int index, int rate) {
        try {
            return (int) svSetSmpRate.invokeExact(model, index, rate);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svSetId(MemoryAddress model, int index, String svid) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = CLinker.toCString(svid, scope).address();
            return (int) svSetId.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svSetSmpMod(MemoryAddress model, int index, int mod) {
        try {
            return (int) svSetSmpMod.invokeExact(model, index, mod);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svSetSmpSynch(MemoryAddress model, int index, int synch) {
        try {
            return (int) svSetSmpSynch.invokeExact(model, index, synch);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svSetDatset(MemoryAddress model, int index, String datset) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = datset == null ? MemoryAddress.NULL : CLinker.toCString(datset, scope).address();
            return (int) svSetDatset.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svReserve(MemoryAddress model, int index, int on, int clientId) {
        try {
            return (int) svReserve.invokeExact(model, index, on, clientId);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int svReserved(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) svReserved.invokeExact(model, index, box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 模型里日志控制块个数。 */
    static int lcbCount(MemoryAddress model) {
        try {
            return (int) lcbCount.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 LCB 的 LogRef。 */
    static String lcbId(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) lcbId.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 LCB 的 MMS 名。 */
    static String lcbItem(MemoryAddress model, int index) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemorySegment buf = MemorySegment.allocateNative(160, scope);
            check((int) lcbItem.invokeExact(model, index, buf.address(), 160L));
            return text(buf.address());
        } catch (Throwable e) {
            if (e instanceof IecException) throw (IecException) e;
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 LCB 的 DatSet。 */
    static String lcbDatset(MemoryAddress model, int index) {
        try {
            return text((MemoryAddress) lcbDatset.invokeExact(model, index));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 第 index 个 LCB 是否记日志。 */
    static int lcbEnabled(MemoryAddress model, int index) {
        try {
            return (int) lcbEnabled.invokeExact(model, index);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧打开或关闭日志记录。 */
    static int lcbEnable(MemoryAddress model, int index, int enabled) {
        try {
            return (int) lcbEnable.invokeExact(model, index, enabled);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧读第 index 个 LCB 当前各属性。info 指向 IecLcbInfo。 */
    static int lcbInfo(MemoryAddress model, int index, MemoryAddress info) {
        try {
            return (int) lcbInfo.invokeExact(model, index, info);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetTrgops(MemoryAddress model, int index, int bits) {
        try {
            return (int) lcbSetTrgops.invokeExact(model, index, bits);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetIntgpd(MemoryAddress model, int index, int ms) {
        try {
            return (int) lcbSetIntgpd.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetBuftm(MemoryAddress model, int index, int ms) {
        try {
            return (int) lcbSetBuftm.invokeExact(model, index, ms);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetDatset(MemoryAddress model, int index, String datset) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = datset == null ? MemoryAddress.NULL : CLinker.toCString(datset, scope).address();
            return (int) lcbSetDatset.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetLogref(MemoryAddress model, int index, String logref) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress c = CLinker.toCString(logref, scope).address();
            return (int) lcbSetLogref.invokeExact(model, index, c);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    static int lcbSetOptflds(MemoryAddress model, int index, int bits) {
        try {
            return (int) lcbSetOptflds.invokeExact(model, index, bits);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 装置侧读定值组控制块当前各属性。info 指向 IecSgCbInfo。 */
    static int sgcbInfo(MemoryAddress model, MemoryAddress info) {
        try {
            return (int) sgcbInfo.invokeExact(model, info);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 按模型创建 MMS 服务端。 */
    static MemoryAddress serverCreate(MemoryAddress model) {
        try {
            return (MemoryAddress) serverCreate.invokeExact(model);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 关闭监听并释放服务端。 */
    static void serverDestroy(MemoryAddress server) {
        try {
            serverDestroy.invokeExact(server);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 绑定 IP/端口开始监听。 */
    static int serverListen(MemoryAddress server, String ip, short port) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cip = CLinker.toCString(ip, scope).address();
            return (int) serverListen.invokeExact(server, cip, port);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读实际监听端口。 */
    static int serverPort(MemoryAddress server) {
        try {
            return Short.toUnsignedInt((short) serverPort.invokeExact(server));
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 在调用线程处理一次套接字事件。 */
    static int serverPoll(MemoryAddress server, int timeoutMs) {
        try {
            return (int) serverPoll.invokeExact(server, timeoutMs);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 请求停止 poll 循环。 */
    static void serverStop(MemoryAddress server) {
        try {
            serverStop.invokeExact(server);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 服务端是否仍在运行。 */
    static int serverRunning(MemoryAddress server) {
        try {
            return (int) serverRunning.invokeExact(server);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 创建 MMS 客户端。 */
    static MemoryAddress clientCreate() {
        try {
            return (MemoryAddress) clientCreate.invokeExact();
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 关闭连接并释放客户端。 */
    static void clientDestroy(MemoryAddress client) {
        try {
            clientDestroy.invokeExact(client);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 完成 COTP 和 MMS 关联。 */
    static int clientConnect(MemoryAddress client, String host, short port, int timeoutMs) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress chost = CLinker.toCString(host, scope).address();
            return (int) clientConnect.invokeExact(client, chost, port, timeoutMs);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 关闭连接，不释放客户端对象。 */
    static void clientClose(MemoryAddress client) {
        try {
            clientClose.invokeExact(client);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读 MMS 布尔叶子，返回 0/1。 */
    static int clientReadBool(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) clientReadBool.invokeExact(client, cdomain, citem, box.address()));
            return MemoryAccess.getInt(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写 MMS 布尔叶子。 */
    static int clientWriteBool(MemoryAddress client, String domain, String item, int value) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            return (int) clientWriteBool.invokeExact(client, cdomain, citem, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读 MMS 浮点叶子。 */
    static float clientReadFloat(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            MemorySegment box = MemorySegment.allocateNative(4, scope);
            check((int) clientReadFloat.invokeExact(client, cdomain, citem, box.address()));
            return MemoryAccess.getFloat(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写 MMS 浮点叶子。 */
    static int clientWriteFloat(MemoryAddress client, String domain, String item, float value) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            return (int) clientWriteFloat.invokeExact(client, cdomain, citem, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 读 MMS FLOAT64 叶子；32 位浮点会提升成 double。 */
    static double clientReadDouble(MemoryAddress client, String domain, String item) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            MemorySegment box = MemorySegment.allocateNative(8, scope);
            check((int) clientReadDouble.invokeExact(client, cdomain, citem, box.address()));
            return MemoryAccess.getDouble(box);
        } catch (IecException e) {
            throw e;
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }

    /* 写 MMS FLOAT64 叶子。 */
    static int clientWriteDouble(MemoryAddress client, String domain, String item, double value) {
        try (ResourceScope scope = ResourceScope.newConfinedScope()) {
            MemoryAddress cdomain = CLinker.toCString(domain, scope).address();
            MemoryAddress citem = CLinker.toCString(item, scope).address();
            return (int) clientWriteDouble.invokeExact(client, cdomain, citem, value);
        } catch (Throwable e) {
            throw new IecException(e.getMessage());
        }
    }
}
