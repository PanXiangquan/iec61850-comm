package iec61850

/* Go 调用示例（go test）：装入 tests/demo.icd，确认域名、布尔叶子和报告/GOOSE/SV 个数。
   不启用 cgo，purego 按 C ABI 调 libiec61850。 */

import "testing"

func TestLoad(t *testing.T) {
	m, err := NewModel() /* 对应 iec_model_create */
	if err != nil {
		t.Fatal(err)
	}
	defer m.Destroy() /* 对应 iec_model_destroy */
	if err := m.LoadFile("../../tests/demo.icd"); err != nil {
		t.Fatal(err)
	}
	if m.DomainCount() != 1 || m.DomainName(0) != "DEMOLD0" {
		t.Fatalf("domain %d %s", m.DomainCount(), m.DomainName(0))
	}
	/* 引用是 LD/LN.DO.DA，不是 MMS 对象名。 */
	n := m.Find("DEMOLD0/GGIO1.Ind1.stVal")
	if n == nil {
		t.Fatal("find")
	}
	if err := n.SetBool(true); err != nil { /* iec_node_set_bool */
		t.Fatal(err)
	}
	v, err := n.Bool() /* iec_node_get_bool */
	if err != nil || !v {
		t.Fatalf("bool %v %v", v, err)
	}
	if m.ReportCount() != 4 || m.GooseCount() != 1 || m.SvCount() != 1 {
		t.Fatalf("reports %d goose %d sv %d", m.ReportCount(), m.GooseCount(), m.SvCount())
	}
}
