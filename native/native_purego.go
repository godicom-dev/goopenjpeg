//go:build !wasm

package native

import "github.com/ebitengine/purego"

// bindSymbols resolves the C entry points in a library loaded by loadLibrary.
// It panics on a missing symbol; loadNative recovers and reports an error.
func bindSymbols(handle uintptr) {
	purego.RegisterLibFunc(&decodeFn, handle, "goopenjpeg_decode")
	purego.RegisterLibFunc(&encodeFn, handle, "goopenjpeg_encode")
	purego.RegisterLibFunc(&getParamsFn, handle, "goopenjpeg_get_parameters")
	purego.RegisterLibFunc(&versionFn, handle, "goopenjpeg_version")
	purego.RegisterLibFunc(&freeFn, handle, "goopenjpeg_free")
}
