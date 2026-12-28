//go:build windows

package iec61850

import "syscall"

/* Windows 用 UTF-16 加载 DLL，路径里可以有中文。 */
func openLibrary(path string) (uintptr, error) {
	handle, err := syscall.LoadLibrary(path)
	return uintptr(handle), err
}
