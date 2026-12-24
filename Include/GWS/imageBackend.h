/*
 * Copyright (c) 2000-2026, Elad Raz. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * Neither the name of the copyright holder nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE
 */


#ifndef __TBA_STL_GWS_IMAGEBACKEND_H
#define __TBA_STL_GWS_IMAGEBACKEND_H

/*
 * imageBackend.h
 *
 * The headless image backend of the library mode, selected at
 * RUN time: no window system connection is opened. Every surface is an in-memory
 * Vision cRasterSurface (32 bpp BGRX); a virtual screen composes the visible surfaces in
 * stacking order; the input comes from the API (cGwsImageBackend::inject*, or
 * cGwsLibrary::postEvent) and from a script (GWS/script.h); the clock is virtual and
 * never sleeps; snapshot() writes the composed screen as a BMP.
 *
 * Seam: the per backend functions of cGwsLibraryOs (GWS/libraryOs.h) are compiled for
 * the native backend only; each of them starts with GWS_IMAGE_FORWARD(), which calls the
 * function of the same name of cGwsImageBackend when the image backend is active. The image backend
 * itself is portable (Source/GWS/imageBackend.cpp, built on every host, no X headers).
 * It reports its events through cGwsLibraryOs::queueNative like a native backend.
 *
 * Limits: the classic cApplication/cWnd/cDisplay mode needs the native backend
 * (cApplication::initialize() throws GWS_ERROR_UNSUPPORTED while the image backend is active).
 *
 * Threading: the one of cGwsLibrary (only wakeUp()/requestQuit() from other threads).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "Vision/raster/rasterSurface.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/cursor.h"

// The initial value of the virtual clock (ms): never 0 because an event with timeMs 0 means "unset".
#define GWS_IMAGE_CLOCK_START  (1000)

/*
 * Which backend cGwsLibrary::init() opens.
 */
enum GwsBackendKind
{
    // The window system of the platform (X11 here). The default.
    GWS_BACKEND_KIND_NATIVE = 0,
    // The headless image backend.
    GWS_BACKEND_KIND_IMAGE  = 1
};

/*
 * class cGwsImageOptions
 *
 * The options of the image backend. Defaults: 1024x768 screen, black desktop, virtual clock on.
 */
class cGwsImageOptions
{
public:
    cGwsImageOptions() :
        screenWidth(1024), screenHeight(768), desktopColor(0x00000000),
        virtualClock(true) {}

    // Size of the virtual screen (>= 1 and <= 16384 each).
    uint32 screenWidth;
    uint32 screenHeight;
    // The color of the uncovered desktop, 0x00RRGGBB.
    uint32 desktopColor;
    // Install cGwsImageClock as the library clock in open() unless the program installed one with
    // cGwsLibrary::setClock() before init(). false selects the REAL clock: the host monotonic
    // clock, and pumpEvents(true, ms) really sleeps (woken by wakeUp()) instead of returning at once.
    bool virtualClock;
};

/*
 * class cGwsBackendSelect
 *
 * The run time choice. Order (first match wins) in cGwsLibrary::init(displayName):
 *  1. setKind() / setImageOptions() of the program;
 *  2. a displayName "image" or "image:WIDTHxHEIGHT" (the init option of a program that owns its loop);
 *  3. the environment: GWS_BACKEND = "image" (anything else, "x11", "native" or unset: native),
 *     GWS_IMAGE_SIZE = "WIDTHxHEIGHT" (default 1024x768);
 *  4. native.
 * A bad size string throws GWS_ERROR_UNSUPPORTED. The choice is read at init() only and is
 * dropped by shutdown() (setKind() persists until clearKind()).
 */
class cGwsBackendSelect
{
public:
    // Force a backend for the following init() calls.
    static void setKind(GwsBackendKind kind);
    // Options for the image backend (only used when it is selected).
    static void setImageOptions(const cGwsImageOptions& options);
    // Forget setKind() and setImageOptions().
    static void clear();

    /*
     * Apply the rules above for 'displayName' (and read the environment). 'kind' is the choice, 'options'
     * the image options (defaults when native). Pure function except for the environment: used
     * by cGwsLibraryOs::open() and by the tests.
     */
    static void resolve(const cString& displayName, GwsBackendKind& kind,
                        cGwsImageOptions& options);

    // Parse "WIDTHxHEIGHT" (decimal, no spaces). Returns false when malformed or out of range.
    static bool parseSize(const cString& text, uint32& width, uint32& height);
};

/*
 * class cGwsImageClock
 *
 * The virtual clock: nowMs() returns a counter that only moves with advance(). maxBlockMs() never
 * sleeps: for a finite wait it advances the clock by 'wantedMs' (the pump then finds the due
 * timers) and returns 0; for GWS_WAIT_FOREVER it throws GWS_ERROR_IMAGE_IDLE (nothing can ever wake the pump:
 * a program that blocks forever in image mode fails instead of hanging).
 */
class cGwsImageClock : public cGwsClock
{
public:
    cGwsImageClock() : m_now(GWS_IMAGE_CLOCK_START) {}
    virtual uint64 nowMs() { return m_now; }
    virtual uint32 maxBlockMs(uint32 wantedMs);
    // Move the time forward by 'ms' (virtual time only moves forward).
    void advance(uint64 ms) { m_now += ms; }
private:
    uint64 m_now;
};

/*
 * The input of the emulated devices: implemented by cGwsImageBackend (default sink of the script
 * runner). The pointer, grab and focus rules are those of the library mode.
 */
class cGwsInputSink
{
public:
    virtual ~cGwsInputSink() {}
    // Move the pointer to root coordinates (clamped to the screen).
    virtual void movePointer(int32 x, int32 y) = 0;
    // Press / release a GwsMouseButton (single value).
    virtual void button(uint32 button, bool down) = 0;
    // Wheel notches (multiples of GWS_WHEEL_DELTA, + away from the user), horizontal when 'horizontal'.
    virtual void wheel(int32 delta, bool horizontal) = 0;
    // Press / release the key with Windows VK 'vk'. 'text' (UTF-8, may be empty) is the character of a
    // press. Modifier keys (VK_SHIFT/CONTROL/MENU and the sided ones, the Windows keys) update the modifier state.
    virtual void key(uint32 vk, bool down, const char* text) = 0;
    // Advance the virtual clock by 'ms' and pump the library once (timers fire).
    virtual void advanceMs(uint32 ms) = 0;
};

/*
 * class cGwsImageBackend
 *
 * The state and functions of the image backend. Static, like cGwsLibraryOs: one per process.
 */
class cGwsImageBackend
{
public:
    ////////////////////////////////////////////////////////////////////////
    // The seam: same names and signatures as cGwsLibraryOs, called through GWS_IMAGE_FORWARD

    // true between open() and close(): the image backend is the active one.
    static bool isActive();

    // No connection: builds the screen, installs the virtual clock, 'shared' is false.
    static void open(const cGwsImageOptions& options, bool& shared);
    // Destroys all surfaces and the screen; restores no clock (cGwsLibrary::shutdown does).
    static void close();

    // No native events exist: only runs the posted WAKEUP; returns the number of events it queued.
    static uint32 pump(uint32 blockMs);
    static bool hasPending();
    // -1 (no descriptors).
    static int getPollFd();
    static int getWakeupFd();
    static void wakeUp();
    // No cWnd timers: false.
    static bool getNextTimerDue(uint64& dueMs);

    static void createSurface(GwsSurfaceId surface, const cGwsSurfaceParams& params);
    static void destroySurface(GwsSurfaceId surface);
    static void showSurface(GwsSurfaceId surface, bool show);
    static void setSurfaceTitle(GwsSurfaceId surface, const cString& title);
    static void setSurfaceRect(GwsSurfaceId surface,
                               int32 x, int32 y, uint32 width, uint32 height);
    static void getSurfaceRect(GwsSurfaceId surface,
                               int32& x, int32& y, uint32& width, uint32& height);
    static void raiseSurface(GwsSurfaceId surface);
    static void lowerSurface(GwsSurfaceId surface);
    static void setSurfaceTransientFor(GwsSurfaceId surface, GwsSurfaceId owner);
    static void focusSurface(GwsSurfaceId surface);
    // Pointer and keyboard grab: false when the surface is not visible.
    static bool grabInput(GwsSurfaceId surface);
    static void ungrabInput();
    static uint64 getSurfaceNativeHandle(GwsSurfaceId surface);
    static void putSurfacePixels(GwsSurfaceId surface, const uint8* bits, uint32 bytesPerLine,
                                 int32 x, int32 y, uint32 width, uint32 height);
    static void setSurfaceSizeLimits(GwsSurfaceId surface,
                                     uint32 minWidth, uint32 minHeight,
                                     uint32 maxWidth, uint32 maxHeight);
    static void setSurfaceIcon(GwsSurfaceId surface, const uint32* argb,
                               uint32 width, uint32 height);
    static void getScreenSize(uint32& width, uint32& height);
    static void queryPointer(int32& rootX, int32& rootY,
                             uint32& buttons, uint32& modifiers);
    // Cursors: the handles are counted here; the cursor of a surface is only stored (no drawing)
    static GwsCursor createStandardCursor(GwsStandardCursor kind);
    static GwsCursor createCursorFromBits(const cGwsCursorBits& bits);
    // ARGB cursor: 'argb' holds width * height pixels 0xAARRGGBB, top row first. Throws GWS_ERROR_BAD_CURSOR
    // for a zero size, a NULL pixmap or a hotspot outside the image. getCursorArgb() answers for such a cursor
    // (false for any other handle); its pixels are the ones given.
    static GwsCursor createCursorArgb(uint32 width, uint32 height, const uint32* argb, uint32 hotX, uint32 hotY);
    static bool getCursorArgb(GwsCursor cursor, uint32& width, uint32& height, uint32& hotX, uint32& hotY,
                              cArray<uint32>& argb);
    static void destroyCursor(GwsCursor cursor);
    static void setSurfaceCursor(GwsSurfaceId surface, GwsCursor cursor);
    static GwsCursor getSurfaceCursor(GwsSurfaceId surface);
    // Clipboard: the data lives in the portable state; a request is queued and answered by pump().
    static void clipboardOwn(GwsClipboardSelection selection);
    static void clipboardRelease(GwsClipboardSelection selection);
    static void clipboardRequest(uint32 requestId, GwsClipboardSelection selection, const cString& target);
    // Test hook: another client took the selection, as the X11 SelectionClear does (GWS_EVENT_CLIPBOARD_LOST).
    static void loseClipboard(GwsClipboardSelection selection);

    ////////////////////////////////////////////////////////////////////////
    // Inspection and composition (all throw GWS_ERROR_NOT_INITIALIZED when the backend is not active)

    // The backing store of a surface (what putSurfacePixels filled). Throws GWS_ERROR_BAD_SURFACE.
    static cRasterSurface& getSurfaceRaster(GwsSurfaceId surface);
    static cString getSurfaceTitle(GwsSurfaceId surface);
    static bool isSurfaceVisible(GwsSurfaceId surface);
    static bool isSurfaceOverride(GwsSurfaceId surface);  // GWS_SURFACE_POPUP set

    // The surfaces from bottom to top in compose order: normal surfaces in stacking order first, then
    // the popups (GWS_SURFACE_POPUP of GWS/library.h, the override-redirect flag).
    // Invisible surfaces are included only when 'visibleOnly' is false.
    // Returns the count; 'ids' receives min(count, capacity) ids.
    static uint32 getStackingOrder(GwsSurfaceId* ids, uint32 capacity, bool visibleOnly);

    // The visible surface under the root point (topmost), GWS_NO_SURFACE if the desktop.
    static GwsSurfaceId surfaceAt(int32 rootX, int32 rootY);
    // The surface that owns the keyboard (GWS_NO_SURFACE: none) and the pointer grab (none outside a button press).
    static GwsSurfaceId getFocusSurface();
    static GwsSurfaceId getGrabSurface();

    // Compose the virtual screen into a new owned 32 bpp BGRX surface of the screen size.
    static void composeScreen(cRasterSurface& screen);

    /*
     * Write the composed screen to 'path' as an uncompressed 24 bpp BMP (bottom-up rows, 4 byte
     * padded; BITMAPINFOHEADER, biXPelsPerMeter/biYPelsPerMeter 0, no palette: the bytes only depend
     * on the pixels). Written through Vision (cBMPImage::saveBMP). Throws on a file error.
     */
    static void snapshot(const cString& path);

    // The composed pixels of one surface (semantics in cGwsLibrary::snapshotSurface). Throws GWS_ERROR_BAD_SURFACE.
    static void snapshotSurface(GwsSurfaceId surface, cRasterSurface& out, bool clientAreaOnly);

    // The virtual clock of the backend (valid while active), for tests that advance time directly.
    static cGwsImageClock& getClock();

    // The input sink of the backend (valid while active).
    static cGwsInputSink& getInput();
};

/*
 * Put as the first statement of every function of the native cGwsLibraryOs implementation: runs the
 * function of the same name of cGwsImageBackend and returns its result when the image backend is active.
 * Example:  GWS_IMAGE_FORWARD(createSurface(surface, params));
 */
#define GWS_IMAGE_FORWARD(call) \
    do { if (cGwsImageBackend::isActive()) return cGwsImageBackend::call; } while (0)

#endif // __TBA_STL_GWS_IMAGEBACKEND_H
