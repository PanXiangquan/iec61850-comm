package iec61850;

/* 读 SCL 失败或底层返回负数时抛出。消息来自 iec_strerror。 */

public final class IecException extends RuntimeException {
    public IecException(String message) {
        super(message);
    }
}
