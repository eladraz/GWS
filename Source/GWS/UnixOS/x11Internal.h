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
#ifndef __TBA_STL_GWS_UNIXOS_X11INTERNAL_H
#define __TBA_STL_GWS_UNIXOS_X11INTERNAL_H

/*
 * x11Internal.h
 *
 * Private declarations shared between the X11 backend sources. Only include
 * this file from the X11 backend sources, and include it FIRST: the Xlib
 * headers must be parsed before xStl/types.h turns 'uint' into a macro.
 *
 * Design (same model as the macOS backend, see Source/GWS/MacOS):
 *   - One X server connection per process (cX11Display, x11GetDisplay()).
 *   - Every cWnd owns one cX11Window, behind H_WND. Top-level windows are
 *     children of the root window with WM_DELETE_WINDOW and a title; child
 *     controls are X subwindows of their parent.
 *   - Every cX11Window owns a back-buffer: an X Pixmap of the window size.
 *     All drawing (cDcOs) goes to the back-buffer through an X GC.
 *   - Painting: cWndOs::invalidate() sets 'm_isDirty' and queues the window.
 *     When the event queue is empty, or on Expose, the event loop paints each
 *     dirty window (clear to the background if m_useBackground, dispatch
 *     cWnd::onPaint into the back-buffer) and then copies the back-buffer to
 *     the window (XCopyArea). Drawing through cDcOs::getDC() outside of
 *     onPaint also goes to the back-buffer; cDcOs::release() calls
 *     x11WindowNeedsDisplay() (copy only, no onPaint).
 *   - Everything runs on the main thread; the event loop waits with select()
 *     on ConnectionNumber() so timers (GWS_AUTO_QUIT_MS, caret blink) work.
 *
 * Ownership:
 *   - x11_wnd.cpp, x11_app.cpp, x11_main.cpp, x11_display.cpp:
 *       cX11Window, cX11Display, event loop, entry point
 *   - x11_dc.cpp, x11_color.cpp, x11_pixmap.cpp, x11_shapedc.cpp:
 *       cX11DC, fonts, colors, pixmaps, polygons
 *
 * Author: Elad Raz <e@eladraz.com>
 */

// Xlib first, see above
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/Xresource.h>
#include <X11/keysym.h>

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/gwsdef.h"
#include "GWS/clipboard.h"
#include "GWS/color.h"
#include "GWS/rect.h"
#include "GWS/font.h"
#include "GWS/hwnd.h"
#include "GWS/hdc.h"

class cWnd;

/*
 * class cX11Display
 *
 * The process-wide X server connection. Implemented in x11_display.cpp.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cX11Display
{
public:
    // The connection (NULL until opened)
    Display* m_display;
    // The default screen, root window, visual, depth and colormap
    int m_screen;
    Window m_root;
    Visual* m_visual;
    int m_depth;
    Colormap m_colormap;
    // WM_PROTOCOLS and WM_DELETE_WINDOW atoms
    Atom m_wmProtocols;
    Atom m_wmDeleteWindow;
};

/*
 * Returns the process-wide connection, opening it on the first call (DISPLAY
 * environment variable). Throws cException if no X server is reachable.
 * Implemented in x11_display.cpp.
 */
cX11Display& x11GetDisplay();

/*
 * class cX11Window
 *
 * The object behind H_WND. Implemented in x11_wnd.cpp.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cX11Window
{
public:
    // The GWS object this window belongs to (NULL for the desktop)
    cWnd* m_object;
    // The parent window (NULL for top-level windows and the desktop)
    cX11Window* m_parent;
    // The X window (the root window for the desktop pseudo-window)
    Window m_window;
    // true for the desktop pseudo-window returned by getDesktopWindow()
    bool m_isDesktop;
    // true for windows which are direct children of the root window
    bool m_isTopLevel;
    /** @brief True after cWndOs::enableDrops() registers this Xdnd target. */
    bool m_acceptDrops;
    // The window caption
    cString m_name;
    // The background color and whether it should be painted
    pixelFormat m_background;
    bool m_useBackground;
    // The window rectangle in parent client coordinates (screen for top-level)
    cRect m_rect;
    // The back-buffer pixmap and its size (the desktop gets a 1x1 scratch
    // buffer, so text can be measured with a desktop DC)
    Pixmap m_backBuffer;
    uint32 m_backWidth;
    uint32 m_backHeight;
    // Set when onPaint must be dispatched before the next copy to the screen
    bool m_isDirty;
    // The keyboard modifiers state (cWnd::hHandleExtra is not reachable)
    H_EXTRA_DATA m_extra;
    // Destruction state, see the cWndOs::destroyWindow contract in wndOs.h
    bool m_isDestroying;
    bool m_destroyReentered;

    /*
     * Make sure 'm_backBuffer' matches the current window size. Re-creates the
     * pixmap (and marks the window dirty) when it changed.
     */
    void ensureBackBuffer();
};

#ifdef GWS_X11_PANGOCAIRO
/**
 * @brief Release cached drawing resources before freeing a back buffer.
 * @param drawable X pixmap about to be replaced.
 */
void x11PangoInvalidateDrawable(Drawable drawable);
#endif

/*
 * Copy the back-buffer of 'window' to the screen soon, without dispatching
 * onPaint. Implemented in x11_wnd.cpp.
 */
void x11WindowNeedsDisplay(cX11Window* window);

/*
 * class cX11DC
 *
 * The object behind H_DC. Implemented in x11_dc.cpp.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cX11DC
{
public:
    // Constructor: an unattached DC with the default font description
    cX11DC();

    // The window the DC belongs to
    cX11Window* m_window;
    // The drawing target (the window back-buffer, not owned)
    Drawable m_drawable;
    // The graphics context (owned)
    GC m_gc;
    // Current colors
    pixelFormat m_foreground;
    pixelFormat m_background;
    // Current font (cached by x11LoadFont, not owned) and its description
    XFontStruct* m_font;
    cFont m_fontDesc;

    /*
     * Create a DC on the back-buffer of 'window': calls ensureBackBuffer(),
     * creates a GC and selects the default font and colors.
     */
    static cX11DC* create(cX11Window* window);

    /*
     * Free the GC and the DC.
     */
    static void destroy(cX11DC* dc);
};

/*
 * Returns an X core font for a cFont, loaded once and cached for the life of
 * the process. Maps common family names ("Arial" -> helvetica, "Courier New"
 * -> courier, "Times New Roman" -> times) to XLFD patterns, and falls back to
 * the "fixed" font which every X server has. Never returns NULL.
 * Implemented in x11_dc.cpp.
 */
XFontStruct* x11LoadFont(const cFont& font);

/*
 * Returns the default GUI font description used by new DCs.
 * Implemented in x11_dc.cpp.
 */
cFont x11GetDefaultFont();

/*
 * Convert a GWS packed color (0x00BBGGRR, see GWS_RGB) into a pixel value of
 * the default visual (TrueColor masks). Implemented in x11_color.cpp.
 */
unsigned long x11ColorToPixel(pixelFormat color);

/*
 * Stop the event loop (main window destroyed, quit requested).
 * Implemented in x11_app.cpp.
 */
void x11StopApplication();

/* Re-arm the event loop after x11StopApplication (a new library mode session) */
void x11ClearQuit();

/*
 * true when the process-wide connection is open (x11_display.cpp), and the
 * close of it for the library mode (only for a connection the library owns).
 */
bool x11IsDisplayOpen();
void x11CloseDisplay();

/*
 * Clipboard, implemented in UnixOS/x11_clipboard.cpp: the event hook of the dispatcher
 * (true when the event was a selection event of the library's hidden window), the request timeout
 * (called by the pump) and the release of the selections (library close, before the connection closes).
 */
bool x11ClipboardEvent(const XEvent& event);
void x11ClipboardTick();
void x11ClipboardClose();
// The earliest deadline of a clipboard request or transfer (false if none)
bool x11ClipboardNextDue(uint64& dueMs);
void x11ClipOwnerTick();
bool x11ClipOwnerNextDue(uint64& dueMs);

// The clipboard state shared by x11_clipboard.cpp (requestor) and x11_clipboardOwner.cpp (owner)
struct x11ClipAtoms
{
    Atom clipboard;
    Atom targets;
    Atom incr;
    Atom timestamp;
    Atom multiple;
};
// The hidden window (None until the first clipboard use) and the selections this process claims
extern Window g_clipWindow;
extern bool   g_clipClaimed[2];
x11ClipAtoms& x11ClipAtomsOf(Display* display);
Atom x11ClipSelectionAtom(Display* display, GwsClipboardSelection selection);
bool x11ClipSelectionOf(Display* display, Atom atom, GwsClipboardSelection& selection);
Atom x11ClipAtomOf(Display* display, const cString& name);
cString x11ClipNameOf(Display* display, Atom atom);
Window x11ClipEnsureWindow();
void x11ClipOnSelectionNotify(const XSelectionEvent& event);
bool x11ClipOnIncrChunk(const XPropertyEvent& event);
void x11ClipForgetRequests();

/*
 * The caption helpers of top-level windows (x11_wnd.cpp): WM_NAME and
 * _NET_WM_NAME, and the MWM hint that removes the decorations.
 */
void x11StoreName(Display* display, Window window, const cString& name);
void x11SetBorderless(Display* display, Window window);

/*
 * Runs the GWS application: opens the display, creates the skin, calls
 * initInstance() and runs the X event loop. Returns the process exit code.
 * Implemented in x11_app.cpp, called by main() in x11_main.cpp.
 */
int x11RunApplication(int argc, const char** argv);

/*
 * Declarations used only by the drawing sources (x11_color.cpp,
 * x11_pixmap.cpp, x11_dc.cpp, x11_shapedc.cpp).
 */

// The full definition is in GWS/UnixOS/h_pixmap.h
class PixmapImplementation;

/*
 * class cX11PixelPacker
 *
 * Packs 8-bit channels into a pixel value of the default visual, using the
 * visual masks (TrueColor and DirectColor visuals). Reads cX11Display only,
 * so it does not talk to the server. Implemented in x11_color.cpp.
 */
class cX11PixelPacker
{
public:
    // Reads the masks of the default visual
    cX11PixelPacker();

    // Returns the pixel value of the color (r, g, b)
    unsigned long pack(channelFormat r, channelFormat g, channelFormat b) const;

private:
    // Red, green and blue: the visual mask, its lowest bit and its bit count
    unsigned long m_mask[3];
    int m_shift[3];
    int m_bits[3];
};

/*
 * Server-side pixmap helpers. Implemented in x11_pixmap.cpp.
 *
 * x11PixmapEnsureServer - Creates impl->m_xPixmap from impl->m_pixels on
 *                         first use (no-op if already created or empty).
 * x11PixmapCopy         - Copies the pixmap to (x,y) of 'drawable' (no scale).
 * x11PixmapCopyScaled   - Nearest-neighbor scaling of the pixmap into
 *                         'region' of 'drawable', through one XPutImage.
 */
void x11PixmapEnsureServer(PixmapImplementation* impl);
void x11PixmapCopy(PixmapImplementation* impl,
                   Drawable drawable,
                   GC gc,
                   gint x,
                   gint y);
void x11PixmapCopyScaled(PixmapImplementation* impl,
                         Drawable drawable,
                         GC gc,
                         const cRect& region);

/*
 * Declarations used only by the window and event loop sources (x11_wnd.cpp,
 * x11_app.cpp).
 */

/*
 * Returns the cX11Window of the X window 'window', or NULL when it is not a
 * live GWS window. Implemented in x11_wnd.cpp.
 */
cX11Window* x11FindWindow(Window window);

/*
 * The live windows (the desktop is not one of them): their number and the
 * window at 'index' (NULL past the end). Implemented in x11_wnd.cpp.
 */
uint x11GetWindowCount();
cX11Window* x11GetWindowAt(uint index);

/*
 * Paint 'window' if it is dirty (onPaint into the back-buffer), then copy the
 * whole back-buffer to the screen. Implemented in x11_wnd.cpp.
 */
void x11PaintWindow(cX11Window* window);

/*
 * Copy the rectangle (x, y, width, height) of the back-buffer to the screen.
 * Implemented in x11_wnd.cpp.
 */
void x11CopyWindow(cX11Window* window, int x, int y, int width, int height);

/*
 * The window was resized or moved (ConfigureNotify). Implemented in
 * x11_wnd.cpp.
 */
void x11WindowConfigured(cX11Window* window);

/*
 * The window was closed by the user (WM_DELETE_WINDOW) or by destroyWindow:
 * dispatches onDestroy once, and stops the application for the main window.
 * Implemented in x11_wnd.cpp.
 */
void x11WindowClosed(cX11Window* window);

/**
 * @brief Cancel an in-flight native drop before destroying its target.
 * @param window X identifier of the closing window.
 */
void x11CancelDropForWindow(Window window);

/*
 * True while the pointer is grabbed (cWndOs::setCapture). Implemented in
 * x11_wnd.cpp.
 */
bool x11IsPointerCaptured();

/*
 * Library mode surfaces (x11_library.cpp). x11TranslateSurfaceEvent turns one X event
 * of a surface into cGwsEvent records (cGwsLibraryOs::queueNative); it returns
 * false, and does nothing, for the events of other windows.
 * x11ProcessWakeUp drains the wake up pipe and queues GWS_EVENT_WAKEUP; it
 * returns the number of wake ups queued.
 */
bool x11TranslateSurfaceEvent(const XEvent& event, bool repeat);
bool x11IsSurfaceWindow(Window window);

/*
 * The raw event hook of the cWnd windows: the records of one X event of a
 * cWnd window (out has room for two), 0 for the surfaces and the other events.
 * x11ForgetRawWindow drops the raw state of a window that was closed.
 */
struct cGwsEvent;
uint32 x11TranslateRawEvent(const XEvent& event, bool repeat, cGwsEvent* out);
void x11ForgetRawWindow(Window window);
uint32 x11ProcessWakeUp();

/*
 * The timers of cWndOs::setTimer, run by the event loop (x11RunLoop): a timer
 * calls cWnd::onTimer(id) of its window on the GUI thread. Freeing a window
 * stops its timers (x11KillWindowTimers). Implemented in x11_app.cpp.
 */
void x11SetTimer(cX11Window* window, guint id, guint milliseconds);
void x11KillTimer(cX11Window* window, guint id);
void x11KillWindowTimers(cX11Window* window);

#endif // __TBA_STL_GWS_UNIXOS_X11INTERNAL_H
