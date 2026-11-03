[![CI](https://github.com/eladraz/GWS/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/eladraz/GWS/actions/workflows/ci.yml)

GWS
===
GWS is a small cross-platform C++ GUI toolkit: windows, buttons, edit boxes, list boxes, scroll bars, viewports,
text and picture controls, drawn by a replaceable skin (the bundled one is a black-and-white "Motif" style).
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
| Linux    | X11                                       | Not ported yet                          |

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
CMake (macOS, Windows)
----------------------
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
`Examples/out/bin/<Name>.app/Contents/Resources`. On Windows the resources are copied next to the
binaries in `Examples/out/bin`. They are also copied into `Examples/out/run/<Name>`, the working directory of the
CTest tests.

```
open Examples/out/bin/GWSTest.app                        # macOS (Cocoa)
Examples/out/bin/GWSTest.app/Contents/MacOS/GWSTest      # the same, from a terminal
Examples\out\bin\GWSTest.exe                            # Windows
```

| Example      | Shows                                                                  |
|--------------|------------------------------------------------------------------------|
| HelloWorld   | A window with text, a button, an edit box and a picture                |
| Notepad      | A multi-line edit box with scroll bars, loads `notepad.txt`            |
| GWSTest      | Edit box, button, list box, scroll bar, text and picture controls      |
| TestViewport | A scrolling viewport with polygons                                     |
| Console      | A skinned, draggable window with a picture background and exit button  |
| GIFviewer    | Decodes and shows a GIF image                                          |
| JPGviewer    | JPEG-style 8x8 DCT compression next to the original                    |
| Dithering    | Floyd-Steinberg dithering                                              |
| VISION       | Vision layers: gradient-mask merge, with and without a Gaussian blur   |

On macOS two environment variables help automation (CI uses both):

* `GWS_AUTO_QUIT_MS=<ms>`: the application quits by itself after that many milliseconds.
* `GWS_SCREENSHOT=<file.png>`: together with `GWS_AUTO_QUIT_MS`, renders every visible window into a PNG right
  before quitting. The windows are drawn off-screen, so no screen-recording permission is needed.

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

License
=======
BSD 3-clause, see [LICENSE](LICENSE).
