//go:build !windows

package iec61850

import "github.com/ebitengine/purego"

/* Linux、macOS 以及麒麟、统信 UOS、openEuler 走 dlopen。x86_64 和 arm64 由 purego 处理调用约定。 */
func openLibrary(path string) (uintptr, error) {
	return purego.Dlopen(path, purego.RTLD_NOW)
}
