![maintained](http://img.shields.io/badge/status-maintained-brightgreen.png)
[![CI](https://github.com/eladraz/GWS/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/eladraz/GWS/actions/workflows/ci.yml)
[![coverity status](https://scan.coverity.com/projects/eladraz-gws/badge.svg)](https://scan.coverity.com/projects/eladraz-gws)

GWS
===
GWS is a small cross-platform C++ GUI toolkit: windows, buttons, edit boxes, list boxes, scroll bars, viewports,
text and picture controls, drawn by a replaceable skin. Applications can choose Motif, ModernStyle or BorlandStyle.
Applications derive from `cApplication` and never touch the native window system directly.

GWS is built on two libraries of the same author, checked out next to it:

```
xStl  <-  Vision  <-  GWS
```

* [xStl](https://github.com/eladraz/xStl): containers, strings, streams, threads and the OS abstraction. GWS uses
  xStl instead of the C++ standard library.
* [Vision](https://github.com/eladraz/Vision): images (`cImage`, BMP and GIF readers), layers and filters.

Platforms
---------
| Platform | Backend                                   | Status                                  |
|----------|-------------------------------------------|-----------------------------------------|
| Windows  | Win32 / GDI (`Source/GWS/WindowsOS`)      | Builds with MSVC and MinGW (CI)         |
| macOS    | Cocoa / CoreGraphics / CoreText (`Source/GWS/MacOS`) | Builds, examples run in CI       |
| Linux    | X11 / Xlib (`Source/GWS/UnixOS`)          | Examples run under Xvfb; CI jobs for x86_64/arm64, gcc/clang |
| macOS    | X11 (optional, `-DGWS_BACKEND=X11`)       | For testing, against Homebrew's libX11 |

Clipboard text
--------------
`cGwsLibrary::setClipboardText()` and `getClipboardText()` exchange UTF-8 bytes
without a trailing NUL. Win32 and Cocoa require xStl built with `XSTL_CLIPBOARD=ON`.
On X11, initialize GWS and keep pumping events while you own the selection.
GWS serves the desktop clipboard over X11, independently of xStl's process-local
Unix storage. Reading text can dispatch callbacks while waiting for the owner.

Right mouse button
------------------
Override `cWnd::onRButtonDown(flags, point)` to open a context menu. The point
uses the same coordinates as a left click.

Printing and saving
-------------------
On Win32 and Cocoa, `cWnd::print()` opens the print dialog for the visible
client area. `cWnd::saveFileDialog(path)` takes a suggested file name and
returns the chosen path after overwrite confirmation; it does not create the
file. Both return false on cancellation, and always on X11.

Setting Up Environment
======================
```
git clone https://github.com/eladraz/xStl
git clone https://github.com/eladraz/Vision
git clone https://github.com/eladraz/GWS
```

The three repositories must be siblings, or point `XSTL_PATH` / `VISION_PATH` (CMake variable or environment
variable) to them.

How to Build
============
CMake (macOS, Windows, Linux)
-----------------------------
Each library writes its output into its own `out/lib` directory, so build them in dependency order.

```
# xStl and Vision
cmake -S xStl -B xStl/build -DCMAKE_BUILD_TYPE=Release && cmake --build xStl/build -j
cmake -S Vision -B Vision/build -DCMAKE_BUILD_TYPE=Release && cmake --build Vision/build -j

# GWS library (out/lib/libGWScm_static.a)
cmake -S GWS -B GWS/build -DCMAKE_BUILD_TYPE=Release && cmake --build GWS/build -j

# Unit tests (prints OK! and exits with 0 when every module passes)
cmake -S GWS/tests -B GWS/tests/build && cmake --build GWS/tests/build -j
cd GWS/tests && ./out/bin/gws_tests

# Examples (binaries in Examples/out/bin, one CTest test per example)
cmake -S GWS/Examples -B GWS/Examples/build && cmake --build GWS/Examples/build -j
cd GWS/Examples/build && ctest --output-on-failure
```

`./build.sh` builds the GWS library and the examples in one go (xStl and Vision must already be built).

### Linux (X11)

Install the X11 development files and, to run the GUI examples and tests without a display, Xvfb with the core
bitmap fonts:

```
sudo apt-get update && sudo apt-get install -y build-essential cmake libx11-dev xvfb xfonts-base xfonts-75dpi xfonts-100dpi
```

Then build exactly as above (xStl, Vision, GWS, then the tests and examples). CMake selects the X11 backend
on Linux by default.

### Backend selection

At run time, the environment variable `GWS_BACKEND=image` (with an optional `GWS_IMAGE_SIZE=WIDTHxHEIGHT`) selects
the headless image backend of library mode (`GWS/imageBackend.h`, `GWS/script.h`): no window system is
needed, the screen is an in-memory raster and `snapshot()` writes it as a BMP. This is unrelated to the build option
of the same name above.

`GWS_BACKEND` chooses the window-system backend: `Win32` (Windows default), `Cocoa` (macOS default) or `X11`
(Linux default). The GWS build writes the chosen backend into `out/lib/GWSConfig.cmake`, and the Examples and
tests projects read it, so they always match the library. On macOS, `-DGWS_BACKEND=X11` builds the X11 backend
against Homebrew's libX11 (`brew install libx11`) for testing; the Xlib prefix is found automatically, or set
`-DX11_ROOT=<prefix>`.

Visual Studio
-------------
Open `GWS.sln` (Visual Studio 2013 project format; with a newer Visual Studio retarget the toolset or build with
`msbuild GWS.sln /p:PlatformToolset=v143`). The solution contains xStl, Vision, GWS, the unit tests and every
example. `XSTL_PATH`, `VISION_PATH` and `GWS_PATH` default to the side-by-side layout.

Running the examples
--------------------
Each example opens its resources (pictures, text) next to its executable, whatever the working directory is
(`cApplication::getResourcePath`). On macOS the examples are application bundles, so they can be started from
Finder with a double-click, without a Terminal window; CMake copies the resources into
`Examples/out/bin/<Name>.app/Contents/Resources`. With the other backends the resources are copied next to the
binaries in `Examples/out/bin`. They are also copied into `Examples/out/run/<Name>`, the working directory of the
CTest tests.

```
open Examples/out/bin/GWSTest.app                        # macOS (Cocoa)
Examples/out/bin/GWSTest.app/Contents/MacOS/GWSTest      # the same, from a terminal
Examples\out\bin\GWSTest.exe                            # Windows
Examples/out/bin/GWSTest                                 # Linux, or the X11 backend on macOS
```

On Linux the examples need an X server. Run them under Xvfb, or wrap the whole CTest run (CI does this):

```
xvfb-run -a -s "-screen 0 1280x1024x24" ctest --output-on-failure      # from Examples/build
xvfb-run -a ./out/bin/gws_tests                                       # from tests/
```

Without `xvfb-run`, set `DISPLAY` to a running X server.

| Example      | Shows                                                                  |
|--------------|------------------------------------------------------------------------|
| HelloWorld   | A window with text, a button, an edit box and a picture                |
| Notepad      | Two resizable editors, a session-only scratch pad and a status bar     |
| GWSTest      | Edit box, button, list box, scroll bar, text and picture controls      |
| TestViewport | A scrolling viewport with polygons                                     |
| Console      | A skinned, draggable window with a picture background and exit button  |
| GIFviewer    | Decodes and shows a GIF image                                          |
| JPGviewer    | JPEG-style 8x8 DCT compression next to the original                    |
| Dithering    | Floyd-Steinberg dithering                                              |
| VISION       | Vision layers: gradient-mask merge, with and without a Gaussian blur   |

Two environment variables help automation (CI uses both, on macOS and Linux):

* `GWS_AUTO_QUIT_MS=<ms>`: the application quits by itself after that many milliseconds.
* `GWS_SCREENSHOT=<file>`: together with `GWS_AUTO_QUIT_MS`, saves every visible window right before quitting.
  On macOS the windows are drawn off-screen into a PNG, so no screen-recording permission is needed. On X11 the
  file is a BMP (24 bpp) whatever its extension is: the windows are read with `XGetImage` and stacked vertically.

### X11 fonts

The X11 backend draws text with core X fonts (`XLoadQueryFont`), not Xft or fontconfig, so only the glyphs of the
installed core fonts are available: in practice Latin-1 text. The `xfonts-*` packages above provide the standard
bitmap font sets that CI uses.

Writing an application
======================
```cpp
#include "GWS/application.h"
#include "GWS/mainwnd.h"
#include "GWS/MotifStyle/skin.h"

class cMyApp : public cApplication
{
public:
    virtual void createSkin()
    {
        m_skin = cSmartPtr<cSkin>(new cMotifSkin());
    }

    virtual bool initInstance()
    {
        cMainWindow* mainWnd = m_skin->createMainWindow();
        m_mainWindow = cSmartPtr<cWnd>(mainWnd);
        mainWnd->create(m_display, NULL, m_skin, XSTL_STRING("Hello"),
                        cWnd::getCenterLocation(m_display, 400, 300));
        return true;
    }
};

// The one and only application object. GWS provides main()/WinMain().
cMyApp theApp;
```

See `Examples/Notepad` and `Examples/GWSTest` for complete programs.

BorlandStyle
------------
Include `GWS/BorlandStyle/borlandSkin.h` and return a `cBorlandSkin` from
`createSkin()` for the classic 16-color desktop palette. Legacy controls
reuse Motif implementations. For image surfaces, use `skin.getPainter()`
to draw flat buttons, menus, captions, scrollbars, fields and lists.
The painter uses 16-pixel rows and 9-pixel scrollbar widths.

The raster API also accepts the name `borland` and the identifier
`GWS_SKIN_BORLAND` with `gwsSkinDefaults` and `gwsCreateSkinPainter`.
The caller owns the painter returned by the factory.

ModernStyle
-----------
Include `GWS/ModernStyle/style.h` and `GWS/ModernStyle/modernSkin.h`. In
`createSkin()`, call `cModernStyle::configure(dark, dpi)` before constructing
`cModernSkin`. The palette is shared by the UI thread. Use 96 for unscaled
coordinates. ModernStyle supplies button and edit frames and reuses Motif
implementations for the other traditional controls.

* `cTabStrip` paints visible items and reports gestures. The application owns
  its documents. Call `recordDragMove` after applying a live move so release
  does not repeat it. `cTabView` associates tabs with borrowed child windows;
  override `onActiveViewChanged` to switch which child is shown.
* `cToolBar` lays out actions around a field. It can draw inside an existing
  window or own a child window. `cIconButton` and `cToolTip` share its styling.
* `cSearchBox` handles text, selection and suggestions. `cPopupMenu` draws
  and navigates application-owned rows, including submenu indicators. The
  application supplies child rows and handles commands. `cDialog` draws alert,
  confirmation and prompt overlays and handles prompt editing.
* `cSplitView` lays out two borrowed panes. `cStatusBar`, `cProgressBar` and
  `cToast` show status, progress and temporary actions. Notepad demonstrates
  resizing two independently scrollable editors above a status bar.

License
=======
BSD 3-clause, see [LICENSE](LICENSE).
