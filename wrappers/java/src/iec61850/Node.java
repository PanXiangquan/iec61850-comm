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

    /** 写有符号整数叶子。 */
    public void setInt(int value) {
        Native.check(Native.nodeSetInt(handle, value));
    }

    /** 读有符号整数叶子。 */
    public int getInt() {
        return Native.nodeGetInt(handle);
    }

    /** 写无符号整数叶子。 */
    public void setUint(int value) {
        Native.check(Native.nodeSetUint(handle, value));
    }

    /** 读无符号整数叶子。 */
    public int getUint() {
        return Native.nodeGetUint(handle);
    }

    /** 写可见字符串叶子。 */
    public void setVis(String text) {
        Native.check(Native.nodeSetVis(handle, text));
    }

    /** 读可见字符串叶子。 */
    public String getVis() {
        return Native.nodeVis(handle);
    }

    /** 写 Unicode255 叶子。 */
    public void setUtf8(String text) {
        Native.check(Native.setUtf8(handle, text));
    }

    /** 读 Unicode255 叶子。 */
    public String getUtf8() {
        return Native.getUtf8(handle);
    }

    /** 取代是否生效。 */
    public boolean subOn() {
        return Native.nodeSubOn(handle) != 0;
    }

    /** 读取代品质。 */
    public int subQuality() {
        return Native.nodeSubQuality(handle);
    }

    /** 取代布尔过程值。 */
    public void substituteBool(boolean enabled, boolean value, int quality) {
        Native.check(Native.nodeSubstituteBool(handle, enabled ? 1 : 0, value ? 1 : 0, (short) quality));
    }
}
