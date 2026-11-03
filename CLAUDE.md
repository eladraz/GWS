# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

GWS is a cross-platform C++ GUI toolkit from 2000-2007, modernized in 2026. It depends on two sibling repositories,
and like them it does **not** use the C++ standard library or libc (use xStl's `cString`, `cArray`, `cList`,
`cSmartPtr`, `cOS::memcpy`, streams, ...). OS APIs are allowed only inside the backend directories.

```
xStl (../xStl) <- Vision (../Vision) <- GWS
```

Read `../xStl/CLAUDE.md` for the shared conventions. Vision provides `cImage` (`Vision/image/image.h`),
`cBMPImage`, `cGIFImage`, layers and filters; `cPixmap::init(const cImage&)` converts an image for drawing.

## Build

Three build systems must stay in sync when a source file is added or removed: the root `CMakeLists.txt`
(`GWS_LIB_FILES`, per platform block), `GWS.vcxproj` + `GWS.vcxproj.filters`, and for examples/tests their own
`CMakeLists.txt` + `.vcxproj`. GWS has no autotools build.

```sh
# xStl and Vision first (each writes its own out/lib)
cmake -S ../xStl -B ../xStl/build && cmake --build ../xStl/build -j
cmake -S ../Vision -B ../Vision/build && cmake --build ../Vision/build -j
# GWS library -> out/lib/libGWScm_static.a (+ libGWScm.dylib)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j
# Unit tests -> tests/out/bin/gws_tests (run from tests/)
cmake -S tests -B tests/build && cmake --build tests/build -j && (cd tests && ./out/bin/gws_tests)
# Examples -> Examples/out/bin (<Name>.app bundles on Cocoa), resources also copied to Examples/out/run/<Name>
cmake -S Examples -B Examples/build && cmake --build Examples/build -j && (cd Examples/build && ctest)
```

- The examples and tests are separate CMake projects that link the prebuilt `out/lib` (link order GWS, Vision, xStl).
  Rebuild the library before re-running them; they link statically.
- Output always goes to the **source** tree (`out/`), as in xStl. Two build directories of the same tree (e.g. a
  native and a MinGW cross build) overwrite each other's `out/lib`.
- Linux: the root CMakeLists stops with "The X11 backend is not ported yet".
- Windows backend compile check from macOS: `x86_64-w64-mingw32-g++ -std=c++11 -fsyntax-only -DWIN32 -DUNICODE
  -D_UNICODE -DXSTL_UNICODE -I../xStl/Include -I../Vision/Include -IInclude -ISource <file>` (needs xStl with
  the `list.h` GCC fix).

## Tests

`tests/` uses xStl's harness (`tests.h`/`tests.cpp`: a global `cTestObject` instance per `test_*.cpp`,
`TESTS_ASSERT*`). Pass/fail is the final `OK!` line plus the exit code; `Trace: CHECK FAILED` lines are expected
noise from negative tests. Image/BMP/GIF tests live in Vision's test-suite, not here.

The examples are the GUI tests: each one is a CTest test run with `GWS_AUTO_QUIT_MS=1500`. On macOS
`GWS_SCREENSHOT=<png>` (with `GWS_AUTO_QUIT_MS`) renders all visible windows off-screen into a PNG before
quitting; use it to check rendering:
`GWS_AUTO_QUIT_MS=2500 GWS_SCREENSHOT=/tmp/n.png Examples/out/bin/Notepad.app/Contents/MacOS/Notepad`.

## Architecture

- `Include/GWS/` public headers, `Source/GWS/` portable implementation: `cApplication` (singleton; GWS owns the
  entry point), `cDisplay`, `cWnd` (every control is a window), `cDC` (drawing), `cPixmap`, `cColor` (packed
  0x00BBGGRR, `GWS_RGB`), `cFont`, `cRect`/`cPoint` (partial order: `<` means both coordinates are smaller),
  `cView` (scrollable viewport), `cSkin` (factory for all controls).
- `ControlsImpl/` (`cM*` classes): skin-independent control behavior. `MotifStyle/`: the Motif skin, which
  draws the controls.
- OS abstraction: static-method interfaces `cWndOs` (`wndOs.h`), `cDcOs` (`dcOs.h`), `cDisplayOs`, `cPixmapOs`,
  plus `cColor`/`cShapeDC` implementations and the handle types `H_WND`, `H_DC`, `H_DISPLAY`, `PIXMAP`
  (`hwnd.h`, `hdc.h`, ... dispatch on `XSTL_WINDOWS` / `XSTL_MACOSX` / `XSTL_LINUX`; test `XSTL_MACOSX` before
  `XSTL_LINUX`, since macOS defines both).
  - `Source/GWS/WindowsOS/`: Win32/GDI. `WinMain` is in `app_win_os.cpp`.
  - `Source/GWS/MacOS/` (Objective-C++, ARC): every `cWnd` owns a `cMacWindow` (`H_WND`) with a flipped `GWSView`
    and a CGBitmapContext back-buffer; `invalidate()` marks it dirty and `drawRect:` dispatches `onPaint` into the
    back-buffer and blits it. `main()` is alone in `mac_main.mm`, so a program with its own `main` (the tests)
    can link the static library. Design notes: `Source/GWS/MacOS/macInternal.h`.
  - **Every `.mm` file must include `GWS/MacOS/macInternal.h` (or `macSystem.h`) first**: xStl's `types.h`
    defines `uint` as a macro and a Windows-style `BOOL`, which break the Apple SDK headers if parsed after it.
  - `misc/` holds unbuilt leftovers from the 2003 Unix/X11 port and an old skin, kept as reference for a Linux
    backend.
- Timers: `cWnd::setTimer(id, ms)`/`killTimer(id)` call `onTimer(id)` on the GUI thread (Win32 `SetTimer`, Cocoa
  `NSTimer`); destroying a window stops its timers. GUI code must not run on other threads: the caret blinks with a
  timer of its edit box (`cCaret::getBlinkTime`/`blink`).
- `cWndOs::destroyWindow` contract (see `wndOs.h`): `onDestroy()` may delete the `cWnd`, so backends must not touch
  the object after dispatching it, and must accept a re-entrant call (`close()`/`~cWnd()` from `onDestroy()`).

## Conventions

Same as xStl: `c` class prefix, camelCase methods, `m_` members, 4-space indentation, LF, BSD license block at the
top of every file followed by a description block with `Author: Elad Raz <e@eladraz.com>`; every `.cpp` includes
`GWS/gwsPrecompiled.h` first; `XSTL_TRY`/`XSTL_CATCH`/`XSTL_THROW`, `CHECK`/`ASSERT`, `TRACE`, `XSTL_STRING("...")`.
Examples open resources through `cApplication::getResourcePath(name)` (the executable's directory, then the macOS
bundle's `Contents/Resources`, then the working directory; built on xStl's `cFilename::getApplicationDirectory()`)
and fall back gracefully when they're missing. On Cocoa the examples are `.app` bundles (`MACOSX_BUNDLE`, Info.plist
from `Examples/MacOSXBundleInfo.plist.in`) and their resources go into the bundle; with the other backends the
resources are copied flat into `Examples/out/bin`, so resources of different examples with the same name must be
identical files.
