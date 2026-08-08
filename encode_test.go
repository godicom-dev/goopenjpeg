package goopenjpeg_test

import (
	"bytes"
	"testing"

	"github.com/godicom-dev/goopenjpeg"
)

func TestEncodeDecode_roundtrip_gray8(t *testing.T) {
	rows, cols := 8, 8
	src := make([]byte, rows*cols)
	for i := range src {
		src[i] = byte(i)
	}
	enc, err := goopenjpeg.Encode(src, goopenjpeg.EncodeOptions{
		Columns:         cols,
		Rows:            rows,
		SamplesPerPixel: 1,
		BitsStored:      8,
		ColourSpace:     goopenjpeg.ColourGray,
		Codec:           goopenjpeg.CodecJ2K,
	})
	if err != nil {
		t.Fatal(err)
	}
	if len(enc) < 4 || enc[0] != 0xFF || enc[1] != 0x4F {
		t.Fatalf("not a J2K codestream: %x", enc[:min(8, len(enc))])
	}
	img, err := goopenjpeg.Decode(enc)
	if err != nil {
		t.Fatal(err)
	}
	if img.Width != cols || img.Height != rows || img.Components != 1 {
		t.Fatalf("params %dx%d c=%d", img.Width, img.Height, img.Components)
	}
	if !bytes.Equal(img.Pixels, src) {
		t.Fatalf("pixel mismatch")
	}
}

func TestEncodeDecode_roundtrip_gray16(t *testing.T) {
	rows, cols := 4, 4
	src := make([]byte, rows*cols*2)
	for i := 0; i < rows*cols; i++ {
		v := uint16(1000 + i)
		src[i*2] = byte(v)
		src[i*2+1] = byte(v >> 8)
	}
	enc, err := goopenjpeg.Encode(src, goopenjpeg.EncodeOptions{
		Columns:         cols,
		Rows:            rows,
		SamplesPerPixel: 1,
		BitsStored:      16,
		IsSigned:        false,
		ColourSpace:     goopenjpeg.ColourGray,
		Codec:           goopenjpeg.CodecJ2K,
	})
	if err != nil {
		t.Fatal(err)
	}
	img, err := goopenjpeg.Decode(enc)
	if err != nil {
		t.Fatal(err)
	}
	if !bytes.Equal(img.Pixels, src) {
		t.Fatalf("16-bit pixel mismatch")
	}
}

func TestEncodeDecode_roundtrip_htj2k_gray8(t *testing.T) {
	rows, cols := 16, 16
	src := make([]byte, rows*cols)
	for i := range src {
		src[i] = byte(i * 3)
	}
	for _, prog := range []struct {
		name string
		po   goopenjpeg.ProgressionOrder
	}{
		{"LRCP", goopenjpeg.ProgressionLRCP},
		{"RPCL", goopenjpeg.ProgressionRPCL},
	} {
		t.Run(prog.name, func(t *testing.T) {
			enc, err := goopenjpeg.Encode(src, goopenjpeg.EncodeOptions{
				Columns:          cols,
				Rows:             rows,
				SamplesPerPixel:  1,
				BitsStored:       8,
				ColourSpace:      goopenjpeg.ColourGray,
				Codec:            goopenjpeg.CodecHTJ2K,
				ProgressionOrder: prog.po,
			})
			if err != nil {
				t.Fatal(err)
			}
			if len(enc) < 4 || enc[0] != 0xFF || enc[1] != 0x4F {
				t.Fatalf("not a J2K codestream: %x", enc[:min(8, len(enc))])
			}
			img, err := goopenjpeg.Decode(enc)
			if err != nil {
				t.Fatal(err)
			}
			if !bytes.Equal(img.Pixels, src) {
				t.Fatalf("pixel mismatch")
			}
		})
	}
}

func min(a, b int) int {
	if a < b {
		return a
	}
	return b
}
