package goopenjpeg

// Codec selects the JPEG 2000 container format (pylibjpeg-openjpeg codec argument).
type Codec int

const (
	CodecJ2K   Codec = 0 // codestream (.j2k, .jpc, .j2c)
	CodecJPT   Codec = 1 // JPT-stream
	CodecJP2   Codec = 2 // JP2 file format (.jp2)
	CodecHTJ2K Codec = 3 // HTJ2K codestream (encode only; decode uses CodecJ2K)
)

// ProgressionOrder selects HTJ2K packet progression (DICOM .201 vs .202).
type ProgressionOrder int

const (
	ProgressionLRCP ProgressionOrder = 0 // HTJ2K Lossless (.201)
	ProgressionRPCL ProgressionOrder = 1 // HTJ2K Lossless RPCL (.202)
)
