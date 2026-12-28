package iec61850;

/* 数据节点。生命周期跟所属模型走，不要单独释放。 */

import jdk.incubator.foreign.MemoryAddress;

public final class Node {
    private final MemoryAddress handle;

    Node(MemoryAddress handle) {
        this.handle = handle;
    }

    /** 写布尔叶子，对应 iec_node_set_bool。 */
    public void setBool(boolean value) {
        Native.check(Native.setBool(handle, value ? 1 : 0));
    }

    /** 读布尔叶子。 */
    public boolean getBool() {
        return Native.getBool(handle) != 0;
    }

    /** 写浮点叶子。 */
    public void setFloat(float value) {
        Native.check(Native.setFloat(handle, value));
    }

    /** 读浮点叶子。 */
    public float getFloat() {
        return Native.getFloat(handle);
    }

    /** 取代是否生效。 */
    public boolean subOn() {
        return Native.nodeSubOn(handle) != 0;
    }

    /** 读取代品质。 */
    public int subQuality() {
        return Native.nodeSubQuality(handle);
    }
}
