/*
 * Copyright (c) 2000-2007, Elad Raz. All rights reserved.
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
#ifndef __TBA_STL_GWS_MACOS_MACINTERNAL_H
#define __TBA_STL_GWS_MACOS_MACINTERNAL_H

/*
 * macInternal.h
 *
 * Private declarations shared between the macOS (Cocoa) backend sources.
 * Only include this file from the .mm files of Source/GWS/MacOS.
 *
 * Design:
 *   - Every cWnd (top-level windows and controls alike) owns one cMacWindow.
 *     A cMacWindow owns a GWSView (NSView subclass, isFlipped == YES, so the
 *     origin is the upper left corner like GWS). Top-level windows also own
 *     an NSWindow whose contentView is the GWSView. Child windows are added
 *     as subviews of their parent's GWSView.
 *   - Every cMacWindow owns a back-buffer: a CGBitmapContext of the view's
 *     size in pixels (points * backingScaleFactor). The context CTM is set up
 *     so drawing uses GWS (upper-left origin, point) coordinates.
 *   - Painting: cWndOs::invalidate() sets 'm_isDirty' and calls
 *     setNeedsDisplay:. In -[GWSView drawRect:], if 'm_isDirty' is set, the
 *     back-buffer is cleared to the background color, a cDC is created on it
 *     and cWnd::onPaint is dispatched; then the back-buffer is blitted into
 *     the view. Drawing through cDcOs::getDC() outside of onPaint also goes to
 *     the back-buffer; cDcOs::release() calls setNeedsDisplay: (only blit).
 *   - Everything runs on the main thread inside [NSApp run].
 *
 * Ownership:
 *   - mac_wnd.mm, mac_app.mm, mac_display.mm : cMacWindow, GWSView, NSApp
 *   - mac_dc.mm, mac_color.mm, mac_pixmap.mm : cMacDC, fonts, pixmaps
 *
 * Author: Elad Raz <e@eladraz.com>
 */
// Must come first, see macSystem.h
#include "GWS/MacOS/macSystem.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/gwsdef.h"
#include "Vision/image/imageSpec.h"
#include "GWS/rect.h"
#include "GWS/font.h"
#include "GWS/hwnd.h"
#include "GWS/hdc.h"


class cWnd;

#ifdef __OBJC__
@class GWSView;
@class NSWindow;
#else
typedef struct objc_object GWSView;
typedef struct objc_object NSWindow;
#endif

/*
 * class cMacWindow
 *
 * The object behind H_WND.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMacWindow
{
public:
    // The GWS object this window belongs to (NULL for the desktop)
    cWnd* m_object;
    // The parent window (NULL for top-level windows and the desktop)
    cMacWindow* m_parent;
    // The Cocoa view (retained). NULL for the desktop pseudo-window.
    GWSView* m_view;
    // The Cocoa window for top-level windows (retained), NULL otherwise
    NSWindow* m_window;
    // true for the desktop pseudo-window returned by getDesktopWindow()
    bool m_isDesktop;
    // The window caption
    cString m_name;
    // The background color and whether it should be painted
    pixelFormat m_background;
    bool m_useBackground;
    // The back-buffer bitmap context (see above) and its size in pixels
    CGContextRef m_backBuffer;
    uint32 m_backWidth;
    uint32 m_backHeight;
    // The scale between points and pixels of the back-buffer
    CGFloat m_scale;
    // Set when onPaint must be dispatched on the next drawRect:
    bool m_isDirty;
    // true once the window was destroyed (closed by the user or destroyWindow)
    bool m_isDestroyed;
    // true while destroyWindow() runs onDestroy (which may re-enter, e.g. the
    // destructor of the cWnd calls close() again)
    bool m_isDestroying;
    // Current and in-flight size callback state. The in-flight pointer refers
    // to a stack frame and is cleared before this cMacWindow is freed.
    guint m_lastSizeWidth;
    guint m_lastSizeHeight;
    void* m_sizeDispatch;
    // set when destroyWindow() was re-entered during onDestroy; the outer
    // call then frees the window and must not touch the cWnd any more
    bool m_destroyReentered;
    // Keyboard modifier state (Win32 keeps it in cWnd::hHandleExtra, which
    // is protected; the macOS backend keeps it here instead)
    H_EXTRA_DATA m_extra;
    // Snapshot of the parent picture (GWS_WNDFLAGS_PARENT_IMAGE), owned or NULL
    CGImageRef m_parentImage;
#ifdef __OBJC__
    // The NSWindowDelegate of a top-level window (retained), nil otherwise
    id m_delegate;
    // The running timers of cWndOs::setTimer (NSMutableDictionary of NSTimer
    // by NSNumber id), nil when none was started
    id m_timers;
#endif

    /*
     * Make sure 'm_backBuffer' matches the current view size and scale.
     * Re-creates the bitmap (and marks the window dirty) when it changed.
     * Implemented in mac_wnd.mm.
     */
    void ensureBackBuffer();
};

/*
 * class cMacDC
 *
 * The object behind H_DC.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMacDC
{
public:
    // The window the DC belongs to
    cMacWindow* m_window;
    // The CoreGraphics target: the window back-buffer, retained by the DC
    CGContextRef m_context;
    // Current colors
    pixelFormat m_foreground;
    pixelFormat m_background;
    // Current font (owned, may be NULL until setFont is called)
    CTFontRef m_font;
    // The GWS description of 'm_font'
    cFont m_fontDesc;

    /*
     * Default constructor. Only initializes the members; the DC is attached
     * to a window by create(). Implemented in mac_dc.mm.
     */
    cMacDC();

    /*
     * Create a DC on the back-buffer of 'window'. Calls
     * window->ensureBackBuffer(), saves the graphics state, and selects the
     * default font and colors. Implemented in mac_dc.mm.
     */
    static cMacDC* create(cMacWindow* window);

    /*
     * Restore the graphics state and free the DC. Implemented in mac_dc.mm.
     */
    static void destroy(cMacDC* dc);
};

/*
 * Returns a CoreText font for a cFont (caller owns the reference).
 * Implemented in mac_dc.mm.
 */
CTFontRef macCreateFont(const cFont& font);

/*
 * The CoreText font of a stack which gives the line its metrics, or NULL when
 * no choice of it can be made (caller owns the reference). mac_font.mm.
 */
CTFontRef macCreatePrimaryFont(const cFontStack& stack, CGFloat size);

/*
 * One line of 'text' whose characters are drawn with the choices of 'stack',
 * and with 'fallback' where none serves (caller owns the line). mac_font.mm.
 */
CTLineRef macCreateStackLine(const cFontStack& stack, CTFontRef fallback, CFStringRef text);

/*
 * Returns the default GUI font description used by new DCs.
 * Implemented in mac_dc.mm.
 */
cFont macGetDefaultFont();

/*
 * Convert a GWS packed color into CoreGraphics components (0..1).
 * Implemented in mac_color.mm.
 */
void macColorToRGB(pixelFormat color, CGFloat& red, CGFloat& green, CGFloat& blue);

/*
 * Ask the Cocoa view of 'window' to repaint (blit the back-buffer) on the
 * next run-loop pass. Called by cDcOs::release() after drawing.
 * Implemented in mac_wnd.mm.
 */
void macWindowNeedsDisplay(cMacWindow* window);

/*
 * Stop the NSApplication run loop, so that main() returns and exitInstance()
 * is called. Used when the main window is destroyed and on quit.
 * Implemented in mac_app.mm.
 */
void macStopApplication();

/*
 * Height of the primary screen in points. Cocoa uses a bottom-left origin
 * anchored to the primary screen, GWS uses an upper-left origin.
 * Implemented in mac_display.mm.
 */
CGFloat macPrimaryScreenHeight();

/*
 * Size in points of the main screen (1024x768 when there is no display).
 * Implemented in mac_display.mm.
 */
CGSize macMainScreenSize();

/*
 * Runs the GWS application: opens the display, creates the skin, calls
 * initInstance() and runs the Cocoa event loop. Returns the process exit
 * code. Implemented in mac_app.mm, called by main() in mac_main.mm.
 */
int macRunApplication(int argc, const char** argv);

#endif // __TBA_STL_GWS_MACOS_MACINTERNAL_H
