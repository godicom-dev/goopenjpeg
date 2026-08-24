//go:build windows && arm64

package native

import _ "embed"

//go:embed libs/goopenjpeg_arm64.dll
var libData []byte
