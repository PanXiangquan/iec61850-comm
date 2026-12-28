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

    /** MMS 关联。host 可写 127.0.0.1 或 ::1。 */
    public void connect(String host, int port, int timeoutMs) {
        Native.check(Native.clientConnect(handle, host, (short) port, timeoutMs));
    }

    /** 拆除关联，对应 iec_client_close。 */
    public void disconnect() {
        Native.clientClose(handle);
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

    /** 关闭连接并释放客户端。 */
    @Override
    public void close() {
        if (handle != null && !handle.equals(MemoryAddress.NULL)) {
            Native.clientDestroy(handle);
            handle = MemoryAddress.NULL;
        }
    }
}
