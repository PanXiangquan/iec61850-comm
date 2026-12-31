package iec61850;

/* MMS 客户端。connect 完成关联后才能读写。 */

import jdk.incubator.foreign.MemoryAddress;

public final class Client implements AutoCloseable {
    private MemoryAddress handle;

    /** 创建 MMS 客户端。失败抛异常。 */
    public Client() {
        handle = Native.clientCreate();
        if (handle == null || handle.equals(MemoryAddress.NULL)) {
            throw new IecException("iec_client_create");
        }
    }

    /** 未封装的 iec_client_* 绑定后，第一个句柄参数用这个地址。 */
    public MemoryAddress handle() {
        return handle;
    }

    /** 把认证口令写入关联请求。 */
    public void setPassword(String password) {
        Native.check(Native.clientSetPassword(handle, password));
    }

    /** 8-1 OSI 选择子。 */
    public void setOsi(String tsel, String ssel, String psel, String apTitle, int aeQual) {
        Native.check(Native.clientSetOsi(handle, tsel, ssel, psel, apTitle, aeQual));
    }

    /** 对端装置的 61850 版本档。 */
    public void setEdition(int edition) {
        Native.check(Native.clientSetEdition(handle, edition));
    }

    /** 主站按短名指定对端档。 */
    public void setEditionName(String name) {
        Native.check(Native.clientSetEditionName(handle, name));
    }

    /** 当前客户端会话的通讯档数值。 */
    public int edition() {
        return Native.clientEdition(handle);
    }

    /** 当前客户端会话的通讯档短名。 */
    public String editionName() {
        return Native.clientEditionName(handle);
    }

    /** 客户端证书。随后 connectTls 送给对端。 */
    public void setTls(String certFile, String keyFile) {
        Native.check(Native.clientSetTls(handle, certFile, keyFile));
    }

    /** MMS 关联。host 可写 127.0.0.1 或 ::1。 */
    public void connect(String host, int port, int timeoutMs) {
        Native.check(Native.clientConnect(handle, host, (short) port, timeoutMs));
    }

    /** 先 TLS 再 COTP/MMS。 */
    public void connectTls(String host, int port, int timeoutMs, String caFile) {
        Native.check(Native.clientConnectTls(handle, host, (short) port, timeoutMs, caFile));
    }

    /** 拆除关联，对应 iec_client_close。 */
    public void disconnect() {
        Native.clientClose(handle);
    }

    /** 发出读请求但不收响应。 */
    public void postRead(String domain, String item) {
        Native.check(Native.clientPostRead(handle, domain, item));
    }

    /** 发出写请求但不收响应。val 是一条 MMS Data。 */
    public void postWrite(String domain, String item, byte[] val) {
        Native.check(Native.clientPostWrite(handle, domain, item, val));
    }

    /** 收取一条 MMS PDU。 */
    public byte[] waitMms() {
        return Native.clientWaitMms(handle);
    }

    /** 打开或关闭非阻塞收包。缺省关闭。 */
    public void setNonblock(int on) {
        Native.check(Native.clientSetNonblock(handle, on));
    }

    /** 是否按非阻塞收包。 */
    public int nonblock() {
        return Native.clientNonblock(handle);
    }

    /** 非阻塞时扫一次套接字。 */
    public void poll(int timeoutMs) {
        Native.check(Native.clientPoll(handle, timeoutMs));
    }

    /** 写布尔 MMS 对象，item 如 GGIO1$ST$Ind1$stVal。 */
    public void writeBool(String domain, String item, boolean value) {
        Native.check(Native.clientWriteBool(handle, domain, item, value ? 1 : 0));
    }

    /** 读布尔 MMS 对象。 */
    public boolean readBool(String domain, String item) {
        return Native.clientReadBool(handle, domain, item) != 0;
    }

    /** 写浮点 MMS 对象。 */
    public void writeFloat(String domain, String item, float value) {
        Native.check(Native.clientWriteFloat(handle, domain, item, value));
    }

    /** 读浮点 MMS 对象。 */
    public float readFloat(String domain, String item) {
        return Native.clientReadFloat(handle, domain, item);
    }

    /** 写 FLOAT64 MMS 对象。 */
    public void writeDouble(String domain, String item, double value) {
        Native.check(Native.clientWriteDouble(handle, domain, item, value));
    }

    /** 读 FLOAT64 MMS 对象；32 位浮点会提升成 double。 */
    public double readDouble(String domain, String item) {
        return Native.clientReadDouble(handle, domain, item);
    }

    /** 读有符号整数 MMS 对象。 */
    public int readInt(String domain, String item) {
        return Native.clientReadInt(handle, domain, item);
    }

    /** 写有符号整数 MMS 对象。 */
    public void writeInt(String domain, String item, int value) {
        Native.check(Native.clientWriteInt(handle, domain, item, value));
    }

    /** 读无符号整数 MMS 对象。 */
    public int readUint(String domain, String item) {
        return Native.clientReadUint(handle, domain, item);
    }

    /** 写无符号整数 MMS 对象。 */
    public void writeUint(String domain, String item, int value) {
        Native.check(Native.clientWriteUint(handle, domain, item, value));
    }

    /** 读可见字符串 MMS 对象。 */
    public String readVis(String domain, String item) {
        return Native.clientReadVis(handle, domain, item);
    }

    /** 写可见字符串 MMS 对象。 */
    public void writeVis(String domain, String item, String text) {
        Native.check(Native.clientWriteVis(handle, domain, item, text));
    }

    /** 记下可见字符串上限。cap 为 0 清掉。 */
    public void setVisCap(String domain, String item, int cap) {
        Native.check(Native.clientSetVisCap(handle, domain, item, cap));
    }

    /** 已记下的可见字符串上限。没有则返回 0。 */
    public int visCap(String domain, String item) {
        return Native.clientVisCap(handle, domain, item);
    }

    /** 读 Unicode255 MMS 对象。 */
    public String readUtf8(String domain, String item) {
        return Native.clientReadUtf8(handle, domain, item);
    }

    /** 写 Unicode255 MMS 对象。 */
    public void writeUtf8(String domain, String item, String text) {
        Native.check(Native.clientWriteUtf8(handle, domain, item, text));
    }

    /** Select：读 SBO。 */
    public String select(String domain, String item) {
        return Native.clientSelect(handle, domain, item);
    }

    /** SelectWithValue：写 SBOw。 */
    public void selectWithValue(String domain, String item, int ctlVal, int ctlNum, int test, int check) {
        Native.check(Native.clientSelectWithValue(handle, domain, item, ctlVal, ctlNum, test, check));
    }

    /** Operate：写 Oper。 */
    public void operate(String domain, String item, int ctlVal, int ctlNum, int test, int check) {
        Native.check(Native.clientOperate(handle, domain, item, ctlVal, ctlNum, test, check));
    }

    /** Cancel：写 Cancel。 */
    public void cancel(String domain, String item, int ctlVal, int ctlNum, int test, int check) {
        Native.check(Native.clientControlCancel(handle, domain, item, ctlVal, ctlNum, test, check));
    }

    /** 取服务器里的逻辑设备目录。 */
    public String serverDir() {
        return Native.clientServerDir(handle);
    }

    /** 列出命名变量。 */
    public String names(String domain) {
        return Native.clientNames(handle, domain);
    }

    /** MMS Identify。 */
    public String identify() {
        return Native.clientIdentify(handle);
    }

    /** 读服务器逻辑状态。 */
    public int status() {
        return Native.clientStatus(handle);
    }

    /** GetDataDefinition 种类短名。 */
    public String dataDef(String domain, String item) {
        return Native.clientDataDef(handle, domain, item);
    }

    /** 文件目录。 */
    public String fileDir() {
        return Native.clientFileDir(handle);
    }

    /** 客户端作为文件服务时的 FileRead 块长。n 为 0 恢复 4096。 */
    public void setFileChunk(long n) {
        Native.check(Native.clientSetFileChunk(handle, n));
    }

    /** 读客户端作为文件服务时的 FileRead 块长。 */
    public long fileChunk() {
        return Native.clientFileChunk(handle);
    }

    /** GetFile：连续打开、读、关闭。 */
    public byte[] fileGet(String name) {
        return Native.clientFileGet(handle, name, 65536);
    }

    /** 打开或关闭报告/GOOSE/SV/日志控制块。 */
    public void cbEnable(String domain, String item, boolean enabled) {
        Native.check(Native.clientCbEnable(handle, domain, item, enabled ? 1 : 0));
    }

    /** 触发一次总召。 */
    public void reportGi(String domain, String item) {
        Native.check(Native.clientReportGi(handle, domain, item));
    }

    /** 关闭连接并释放客户端。 */
    @Override
    public void close() {
        if (handle != null && !handle.equals(MemoryAddress.NULL)) {
            Native.clientDestroy(handle);
            handle = MemoryAddress.NULL;
        }
    }
}
