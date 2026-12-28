package iec61850;

/* Java 调用示例：装入示例 ICD，确认域名 DEMOLD0，并读写 GGIO1.Ind1.stVal。
   走 Panama/incubator foreign，协议仍在 C 动态库。try-with-resources 对应 iec_model_destroy。 */

public final class Demo {
    public static void main(String[] args) {
        /* 未传路径时相对当前工作目录找示例 ICD。 */
        String path = args.length > 0 ? args[0] : "tests/demo.icd";
        try (Model model = new Model()) {
            System.out.println(model.version());
            model.loadFile(path); /* 按 SCL 建树 */
            if (model.domainCount() != 1 || !"DEMOLD0".equals(model.domainName(0))) {
                System.err.println("domain mismatch");
                System.exit(1);
            }
            /* 引用写法是 LD/LN.DO.DA，不是 MMS 的 LN$FC$DO。 */
            Node node = model.find("DEMOLD0/GGIO1.Ind1.stVal");
            if (node == null) {
                System.err.println("find failed");
                System.exit(1);
            }
            node.setBool(true); /* 写过程值，会触发报告/GOOSE 侧变化 */
            if (!node.getBool()) {
                System.err.println("bool mismatch");
                System.exit(1);
            }
            System.out.println("domain " + model.domainName(0)
                    + " reports " + model.reportCount()
                    + " goose " + model.gooseCount()
                    + " sv " + model.svCount());
            System.out.println("java ok");
        }
    }
}
