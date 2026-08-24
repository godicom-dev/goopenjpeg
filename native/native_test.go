package native

import (
	"errors"
	"runtime"
	"strings"
	"sync"
	"testing"
)

// TestVersionLoadsTheEmbeddedLibrary covers the lazy load itself: nothing runs
// in init() any more, so the first call has to be the one that extracts and
// binds the library.
func TestVersionLoadsTheEmbeddedLibrary(t *testing.T) {
	v, err := Version()
	if err != nil {
		t.Fatalf("Version() on %s/%s: %v", runtime.GOOS, runtime.GOARCH, err)
	}
	if v == "" {
		t.Error("Version() returned an empty string")
	}
}

// simulateUnsupported empties libData and resets the loader, which is what a
// GOOS/GOARCH with no prebuilt library looks like from loadNative's side. Tests
// cannot run on such a platform — CI only cross-builds for those — so this is
// the only way to exercise the behaviour.
func simulateUnsupported(t *testing.T) {
	t.Helper()
	saved := libData
	libData = nil
	ensureLoaded = sync.OnceValue(loadNative)
	t.Cleanup(func() {
		libData = saved
		ensureLoaded = sync.OnceValue(loadNative)
	})
}

// Reaching the end of this test at all is half the point: before the lazy load
// an unloadable library was a panic, and a panic here would fail the test.
func TestUnsupportedPlatformIsAnErrorFromEveryEntryPoint(t *testing.T) {
	simulateUnsupported(t)

	j2k := []byte{0xFF, 0x4F, 0xFF, 0x51}

	if _, err := Decode(j2k, 0); !errors.Is(err, ErrUnsupportedPlatform) {
		t.Errorf("Decode: got %v, want ErrUnsupportedPlatform", err)
	}
	if _, err := GetParameters(j2k, 0); !errors.Is(err, ErrUnsupportedPlatform) {
		t.Errorf("GetParameters: got %v, want ErrUnsupportedPlatform", err)
	}
	if _, err := Version(); !errors.Is(err, ErrUnsupportedPlatform) {
		t.Errorf("Version: got %v, want ErrUnsupportedPlatform", err)
	}
	opts := EncodeOptions{Columns: 4, Rows: 4, SamplesPerPixel: 1, BitsStored: 8}
	if _, err := Encode(make([]byte, 16), opts); !errors.Is(err, ErrUnsupportedPlatform) {
		t.Errorf("Encode: got %v, want ErrUnsupportedPlatform", err)
	}
}

// The platform belongs in the message; "unsupported platform" alone leaves the
// reader guessing which one the build was for.
func TestUnsupportedPlatformErrorNamesThePlatform(t *testing.T) {
	simulateUnsupported(t)

	_, err := Version()
	if err == nil {
		t.Fatal("Version() succeeded with no embedded library")
	}
	for _, want := range []string{runtime.GOOS, runtime.GOARCH} {
		if !strings.Contains(err.Error(), want) {
			t.Errorf("error %q does not mention %q", err, want)
		}
	}
}

// A failed load must stay failed. Retrying per call would risk binding a
// half-initialised library, and would repeat the extraction on every call.
func TestLoadResultIsCached(t *testing.T) {
	simulateUnsupported(t)

	first, second := ensureLoaded(), ensureLoaded()
	if first == nil {
		t.Fatal("ensureLoaded() succeeded with no embedded library")
	}
	if first != second {
		t.Errorf("ensureLoaded() returned a new error value on the second call: %v then %v", first, second)
	}
}
