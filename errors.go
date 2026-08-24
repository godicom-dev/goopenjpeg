package goopenjpeg

import "github.com/godicom-dev/goopenjpeg/native"

// ErrUnsupportedPlatform reports that this GOOS/GOARCH has no prebuilt native
// library, so JPEG 2000 data can be neither decoded nor encoded here. Every
// function in this package returns an error wrapping it rather than panicking,
// which keeps the module importable everywhere Go builds. Test for it with
// errors.Is. The README lists the platforms that do have a library.
var ErrUnsupportedPlatform = native.ErrUnsupportedPlatform
