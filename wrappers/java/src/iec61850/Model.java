package iec61850;

/* 模型。close 对应 iec_model_destroy。节点指针在模型关闭后失效。 */

import jdk.incubator.foreign.MemoryAddress;

public final class Model implements AutoCloseable {
    private MemoryAddress handle;

    /** 创建空模型。失败抛异常。 */
    public Model() {
        handle = Native.modelCreate();
        if (handle == null || handle.equals(MemoryAddress.NULL)) {
            throw new IecException("iec_model_create");
        }
    }

    /** 未封装的 iec_* 绑定后，第一个句柄参数用这个地址。 */
    public MemoryAddress handle() {
        return handle;
    }

    /** 从 SCL 文件装入。 */
    public void loadFile(String path) {
        Native.check(Native.loadFile(handle, path));
    }

    /** 从 SCL 文件装入指定 IED 和 AccessPoint。ied/ap 空表示第一个。 */
    public void loadFileIed(String path, String ied, String ap) {
        Native.check(Native.loadFileIed(handle, path, ied, ap));
    }

    /** 改 GetServerStatus。logical/physical 只能是 0～3。 */
    public void setStatus(int logical, int physical) {
        Native.check(Native.setStatus(handle, logical, physical));
    }

    /** 逻辑设备 / MMS 域名个数。 */
    public int domainCount() {
        return Native.domainCount(handle);
    }

    /** 第 index 个域名，从 0 起。 */
    public String domainName(int index) {
        return Native.domainName(handle, index);
    }

    /** 指定逻辑设备下的逻辑节点个数。domain 可空表示第一个 LD。 */
    public int lnCount(String domain) {
        return Native.lnCount(handle, domain);
    }

    /** 第 index 个逻辑节点。找不到返回 null。 */
    public Node lnAt(String domain, int index) {
        MemoryAddress node = Native.lnAt(handle, domain, index);
        if (node == null || node.equals(MemoryAddress.NULL)) {
            return null;
        }
        return new Node(node);
    }

    /** 指定逻辑设备下的数据集个数。domain 可空表示第一个 LD。 */
    public int datasetCount(String domain) {
        return Native.datasetCount(handle, domain);
    }

    /** 第 index 个数据集 MMS 名 LN$name。 */
    public String datasetItem(String domain, int index) {
        return Native.datasetItem(handle, domain, index);
    }

    /** 数据集成员个数。item 形如 LN$name。 */
    public int datasetMemberCount(String domain, String item) {
        return Native.datasetMemberCount(handle, domain, item);
    }

    /** 第 index 个数据集成员。找不到返回 null。 */
    public Node datasetMemberAt(String domain, String item, int index) {
        MemoryAddress node = Native.datasetMemberAt(handle, domain, item, index);
        if (node == null || node.equals(MemoryAddress.NULL)) {
            return null;
        }
        return new Node(node);
    }

    /** 非 0 表示 CreateDataSet 建的可删数据集。 */
    public int datasetDynamic(String domain, String item) {
        return Native.datasetDynamic(handle, domain, item);
    }

    /** 装置侧 CreateDataSet。members 是 MMS 成员名。 */
    public int datasetCreate(String domain, String item, String[] members) {
        return Native.datasetCreate(handle, domain, item, members);
    }

    /** 装置侧 DeleteDataSet。只能删动态数据集。 */
    public int datasetDelete(String domain, String item) {
        return Native.datasetDelete(handle, domain, item);
    }

    /** 装置侧改预配置数据集的成员。members 是 MMS 成员名。 */
    public int datasetModify(String domain, String item, String[] members) {
        return Native.datasetModify(handle, domain, item, members);
    }

    /** 装置侧 GetDataSetValues。成功时返回写出字节数。 */
    public int datasetRead(String domain, String item, byte[] dst) {
        return Native.datasetRead(handle, domain, item, dst);
    }

    /** 装置侧 SetDataSetValues。 */
    public int datasetWrite(String domain, String item, byte[] values) {
        return Native.datasetWrite(handle, domain, item, values);
    }

    /** 装置侧 GetNameList。 */
    public String names(String domain, int nameClass) {
        return Native.names(handle, domain, nameClass);
    }

    /** 装置侧 GetServerDirectory。 */
    public String serverDir() {
        return Native.serverDir(handle);
    }

    /** 装置侧 GetLogicalDeviceDirectory。 */
    public String lnDir(String domain) {
        return Native.lnDir(handle, domain);
    }

    /** 装置侧 GetDataDefinition 种类短名。 */
    public String dataDef(String domain, String item) {
        return Native.dataDef(handle, domain, item);
    }

    /** 装置侧 GetDataValues。成功时返回写出字节数。 */
    public int dataRead(String domain, String item, byte[] dst) {
        return Native.dataRead(handle, domain, item, dst);
    }

    /** 装置侧 SetDataValues。 */
    public int dataWrite(String domain, String item, byte[] values) {
        return Native.dataWrite(handle, domain, item, values);
    }

    /** 装置侧 GetAllDataValues。成功时返回写出字节数。 */
    public int readAll(String domain, String ln, byte[] dst) {
        return Native.readAll(handle, domain, ln, dst);
    }

    /** 可控对象个数。没开 GetDirectory 返回 0。 */
    public int controlCount() {
        return Native.controlCount(handle);
    }

    /** 选择剩余毫秒。 */
    public int controlRemainMs(String ref) {
        return Native.controlRemainMs(handle, ref);
    }

    /** TimeActivatedOperate 是否还在等 operTm。 */
    public int controlTimed(String ref) {
        return Native.controlTimed(handle, ref);
    }

    /** TimeActivatedOperate 剩余秒。 */
    public int controlTimedRemainS(String ref) {
        return Native.controlTimedRemainS(handle, ref);
    }

    /** 读 ctlModel。 */
    public int controlModel(String ref) {
        return Native.controlModel(handle, ref);
    }

    /** 装置侧 Identify。 */
    public String identify() {
        return Native.identify(handle);
    }

    /** 装置侧 GetServerStatus。 */
    public int status() {
        return Native.status(handle);
    }

    /** GetGoReference。 */
    public String gooseRef(String domain, String gocb, int index) {
        return Native.gooseRef(handle, domain, gocb, index);
    }

    /** GetMSVReference / GetUSVReference。 */
    public String svRef(String domain, String svcb, int index) {
        return Native.svRef(handle, domain, svcb, index);
    }

    /** 装置侧 Journal 状态，返回条目数。 */
    public int logStatus(String name) {
        return Native.logStatus(handle, name);
    }

    /** 按 LD/LN.DO.DA 查找叶子。找不到返回 null。 */
    public Node find(String ref) {
        MemoryAddress node = Native.find(handle, ref);
        if (node == null || node.equals(MemoryAddress.NULL)) {
            return null;
        }
        return new Node(node);
    }

    /** 模型里报告控制块实例个数。 */
    public int reportCount() {
        return Native.reportCount(handle);
    }

    /** 第 index 个报告实例的 RptID。 */
    public String reportId(int index) {
        return Native.reportId(handle, index);
    }

    /** 第 index 个报告实例的 MMS 名 LN$BR$name 或 LN$RP$name。 */
    public String reportItem(int index) {
        return Native.reportItem(handle, index);
    }

    /** 第 index 个报告实例的 DatSet（SCL datSet 名）。 */
    public String reportDatset(int index) {
        return Native.reportDatset(handle, index);
    }

    /** 第 index 个报告实例的 ConfRev。 */
    public int reportConfRev(int index) {
        return Native.reportConfRev(handle, index);
    }

    /** 第 index 个报告实例是否已使能。 */
    public int reportEnabled(int index) {
        return Native.reportEnabled(handle, index);
    }

    /** 装置侧读第 index 个报告实例当前各属性。info 指向 IecRcbInfo。 */
    public int reportInfo(int index, jdk.incubator.foreign.MemoryAddress info) {
        return Native.reportInfo(handle, index, info);
    }

    public int reportSetOptflds(int index, int bits) {
        return Native.reportSetOptflds(handle, index, bits);
    }

    public int reportSetTrgops(int index, int bits) {
        return Native.reportSetTrgops(handle, index, bits);
    }

    public int reportSetBuftm(int index, int ms) {
        return Native.reportSetBuftm(handle, index, ms);
    }

    public int reportSetIntgpd(int index, int ms) {
        return Native.reportSetIntgpd(handle, index, ms);
    }

    public int reportSetRptid(int index, String rptid) {
        return Native.reportSetRptid(handle, index, rptid);
    }

    public int reportSetDatset(int index, String datset) {
        return Native.reportSetDatset(handle, index, datset);
    }

    public int reportReserve(int index, int resvTms, int clientId) {
        return Native.reportReserve(handle, index, resvTms, clientId);
    }

    public int reportReserved(int index) {
        return Native.reportReserved(handle, index);
    }

    /** 模型里 GOOSE 控制块个数。 */
    public int gooseCount() {
        return Native.gooseCount(handle);
    }

    /** 第 index 个 GoCB 的 GoID。 */
    public String gooseId(int index) {
        return Native.gooseId(handle, index);
    }

    /** 第 index 个 GoCB 的 MMS 名 LN$GO$name。 */
    public String gooseItem(int index) {
        return Native.gooseItem(handle, index);
    }

    /** 第 index 个 GoCB 的 DatSet（SCL datSet 名）。 */
    public String gooseDatset(int index) {
        return Native.gooseDatset(handle, index);
    }

    /** 第 index 个 GoCB 的 ConfRev。 */
    public int gooseConfRev(int index) {
        return Native.gooseConfRev(handle, index);
    }

    /** 第 index 个 GoCB 是否正在发布。 */
    public int gooseEnabled(int index) {
        return Native.gooseEnabled(handle, index);
    }

    /** 第 index 个 GoCB 当前 stNum。 */
    public int gooseStNum(int index) {
        return Native.gooseStNum(handle, index);
    }

    /** 第 index 个 GoCB 当前 sqNum。 */
    public int gooseSqNum(int index) {
        return Native.gooseSqNum(handle, index);
    }

    /** 装置侧读第 index 个 GoCB 当前各属性。info 指向 IecGoCbInfo。 */
    public int gooseInfo(int index, jdk.incubator.foreign.MemoryAddress info) {
        return Native.gooseInfo(handle, index, info);
    }

    public int gooseSetMinMs(int index, int ms) {
        return Native.gooseSetMinMs(handle, index, ms);
    }

    public int gooseSetMaxMs(int index, int ms) {
        return Native.gooseSetMaxMs(handle, index, ms);
    }

    public int gooseSetId(int index, String goid) {
        return Native.gooseSetId(handle, index, goid);
    }

    public int gooseSetDatset(int index, String datset) {
        return Native.gooseSetDatset(handle, index, datset);
    }

    /** 模型里采样值控制块个数。 */
    public int svCount() {
        return Native.svCount(handle);
    }

    /** 第 index 个 SvCB 的 svID。 */
    public String svId(int index) {
        return Native.svId(handle, index);
    }

    /** 第 index 个 SvCB 的 MMS 名 LN$MS$name 或 LN$US$name。 */
    public String svItem(int index) {
        return Native.svItem(handle, index);
    }

    /** 第 index 个 SvCB 的 DatSet（SCL datSet 名）。 */
    public String svDatset(int index) {
        return Native.svDatset(handle, index);
    }

    /** 第 index 个 SvCB 的 ConfRev。 */
    public int svConfRev(int index) {
        return Native.svConfRev(handle, index);
    }

    /** 第 index 个 SvCB 是否正在发布。 */
    public int svEnabled(int index) {
        return Native.svEnabled(handle, index);
    }

    /** 第 index 个 SvCB 当前 smpCnt。 */
    public int svSmpCnt(int index) {
        return Native.svSmpCnt(handle, index);
    }

    /** 第 index 个 SvCB 的 SmpRate。 */
    public int svSmpRate(int index) {
        return Native.svSmpRate(handle, index);
    }

    /** 第 index 个 SvCB 的 SmpMod。Ed1 返回 0。 */
    public int svSmpMod(int index) {
        return Native.svSmpMod(handle, index);
    }

    /** 第 index 个 SvCB 的 noASDU。 */
    public int svNoasdu(int index) {
        return Native.svNoasdu(handle, index);
    }

    /** 装置侧读第 index 个 SvCB 当前各属性。info 指向 IecSvCbInfo。 */
    public int svInfo(int index, jdk.incubator.foreign.MemoryAddress info) {
        return Native.svInfo(handle, index, info);
    }

    public int svSetSmpRate(int index, int rate) {
        return Native.svSetSmpRate(handle, index, rate);
    }

    public int svSetId(int index, String svid) {
        return Native.svSetId(handle, index, svid);
    }

    public int svSetSmpMod(int index, int mod) {
        return Native.svSetSmpMod(handle, index, mod);
    }

    public int svSetSmpSynch(int index, int synch) {
        return Native.svSetSmpSynch(handle, index, synch);
    }

    public int svSetDatset(int index, String datset) {
        return Native.svSetDatset(handle, index, datset);
    }

    public int svReserve(int index, int on, int clientId) {
        return Native.svReserve(handle, index, on, clientId);
    }

    public int svReserved(int index) {
        return Native.svReserved(handle, index);
    }

    /** 模型里日志控制块个数。 */
    public int lcbCount() {
        return Native.lcbCount(handle);
    }

    /** 第 index 个 LCB 的 LogRef（SCL logName）。 */
    public String lcbId(int index) {
        return Native.lcbId(handle, index);
    }

    /** 第 index 个 LCB 的 MMS 名 LN$LG$name。 */
    public String lcbItem(int index) {
        return Native.lcbItem(handle, index);
    }

    /** 第 index 个 LCB 的 DatSet（SCL datSet 名）。 */
    public String lcbDatset(int index) {
        return Native.lcbDatset(handle, index);
    }

    /** 第 index 个 LCB 是否记日志。 */
    public int lcbEnabled(int index) {
        return Native.lcbEnabled(handle, index);
    }

    /** 装置侧打开或关闭日志记录。 */
    public void lcbEnable(int index, int enabled) {
        Native.check(Native.lcbEnable(handle, index, enabled));
    }

    /** 装置侧读第 index 个 LCB 当前各属性。info 指向 IecLcbInfo。 */
    public int lcbInfo(int index, jdk.incubator.foreign.MemoryAddress info) {
        return Native.lcbInfo(handle, index, info);
    }

    public int lcbSetTrgops(int index, int bits) {
        return Native.lcbSetTrgops(handle, index, bits);
    }

    public int lcbSetIntgpd(int index, int ms) {
        return Native.lcbSetIntgpd(handle, index, ms);
    }

    public int lcbSetBuftm(int index, int ms) {
        return Native.lcbSetBuftm(handle, index, ms);
    }

    public int lcbSetDatset(int index, String datset) {
        return Native.lcbSetDatset(handle, index, datset);
    }

    public int lcbSetLogref(int index, String logref) {
        return Native.lcbSetLogref(handle, index, logref);
    }

    public int lcbSetOptflds(int index, int bits) {
        return Native.lcbSetOptflds(handle, index, bits);
    }

    /** 装置侧读全部日志注解。 */
    public String logRead(String name) {
        return Native.logRead(handle, name);
    }

    /** 进程内日志名，每行一个。 */
    public String logNames() {
        return Native.logNames(handle);
    }

    /** 装置侧 initializeJournal。 */
    public int logClear(String name) {
        return Native.logClear(handle, name);
    }

    /** 进程内文件个数。 */
    public int fileCount() {
        return Native.fileCount(handle);
    }

    /** 装置侧 ObtainFile。源必须已在本进程。 */
    public int fileObtain(String source, String dest) {
        return Native.fileObtain(handle, source, dest);
    }

    /** FileRead 一块上限。n 为 0 恢复 4096。 */
    public int setFileChunk(long n) {
        return Native.setFileChunk(handle, n);
    }

    /** 当前 FileRead 块长。 */
    public long fileChunk() {
        return Native.fileChunk(handle);
    }

    /** ObtainFile 忙时排队。缺省关闭。 */
    public int setObtainQueue(int on) {
        return Native.setObtainQueue(handle, on);
    }

    /** ObtainFile 排队是否打开。 */
    public int obtainQueue() {
        return Native.obtainQueue(handle);
    }

    /** 进程内文件目录。 */
    public String fileDir() {
        return Native.fileDir(handle);
    }

    /** 装置侧读定值组控制块当前各属性。info 指向 IecSgCbInfo。 */
    public int sgcbInfo(jdk.incubator.foreign.MemoryAddress info) {
        return Native.sgcbInfo(handle, info);
    }

    /** 库版本静态字符串。 */
    public String version() {
        return Native.version();
    }

    /** 释放模型以及报告缓冲、日志和文件副本。 */
    @Override
    public void close() {
        if (handle != null && !handle.equals(MemoryAddress.NULL)) {
            Native.modelDestroy(handle);
            handle = MemoryAddress.NULL;
        }
    }
}
