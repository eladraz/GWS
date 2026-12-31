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

/*
 * x11_wnd.cpp
 *
 * X11 (Xlib) implementation of cWndOs and of the window part of cX11Window:
 * top-level and child windows, the back-buffer painting, and the window
 * state queries. See x11Internal.h for the design, and mac_wnd.mm for the
 * reference semantics.
 *
 * Coordinates: GWS uses an upper-left origin in pixels. Top-level windows are
 * positioned in screen coordinates, child windows relative to their parent.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/UnixOS/x11Internal.h"
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/except/trace.h"
#include "xStl/except/exception.h"
#include "GWS/application.h"
#include "GWS/dc.h"
#include "GWS/wnd.h"
#include "GWS/wndOs.h"

// The X events every GWS window receives (see the event loop in x11_app.cpp)
#define X11_WINDOW_EVENT_MASK (ExposureMask | StructureNotifyMask | \
                               ButtonPressMask | ButtonReleaseMask | \
                               PointerMotionMask | EnterWindowMask | \
                               LeaveWindowMask | KeyPressMask | \
                               KeyReleaseMask | FocusChangeMask)

// The Motif window manager hint which removes the decorations
#define X11_MWM_HINTS_DECORATIONS (1L << 1)

/////////////////////////////////////////////////////////////////////////////
// Global state

// The desktop pseudo-window (created on demand)
static cX11Window* g_x11Desktop = NULL;
// The window holding the pointer grab (cWndOs::setCapture), or NULL
static cX11Window* g_x11Capture = NULL;
// GC used by x11CopyWindow (created on the root window)
static GC g_x11CopyGC = NULL;

// The XContext which maps an X window to its cX11Window
static XContext x11WindowContext()
{
    static XContext context = XUniqueContext();
    return context;
}

/*
 * Every live window (the desktop is not in the list).
 *
 * The containers below are allocated once and never destroyed: windows are
 * also closed from destructors of global objects (the cApplication instance,
 * the static desktop cWnd) which run after function-local statics constructed
 * later were already destroyed.
 */
static cArray<cX11Window*>& x11Registry()
{
    static cArray<cX11Window*>* registry = new cArray<cX11Window*>();
    return *registry;
}

/*
 * The parent picture of a child window (GWS_WNDFLAGS_PARENT_IMAGE). It is a
 * snapshot of the parent back-buffer taken when the child is created, the
 * same as macSnapshotParent in mac_wnd.mm.
 */
struct x11ParentImage
{
    cX11Window* m_owner;
    Pixmap m_pixmap;
    uint32 m_width;
    uint32 m_height;
};

static cArray<x11ParentImage>& x11ParentImages()
{
    // Never destroyed, see x11Registry()
    static cArray<x11ParentImage>* images = new cArray<x11ParentImage>();
    return *images;
}

/////////////////////////////////////////////////////////////////////////////
// Helpers

/*
 * Run 'body' and report any GWS exception instead of letting it unwind
 * through the Xlib event loop (same as macGuard in mac_wnd.mm).
 */
template <typename F>
static void x11Guard(F body)
{
    XSTL_TRY
    {
        body();
    }
    XSTL_CATCH(cException& e)
    {
        e.print();
    }
    XSTL_CATCH(...)
    {
        TRACE(GWS_TRACE_LEVEL, XSTL_STRING("Unknown exception in a window callback\n"));
    }
}

/* Append the UTF-8 encoding of the code point 'cp' */
static void x11AppendUtf8(cArray<char>& out, uint32 cp)
{
    if (cp < 0x80)
    {
        out.append((char)cp);
    }
    else if (cp < 0x800)
    {
        out.append((char)(0xC0 | (cp >> 6)));
        out.append((char)(0x80 | (cp & 0x3F)));
    }
    else if (cp < 0x10000)
    {
        out.append((char)(0xE0 | (cp >> 12)));
        out.append((char)(0x80 | ((cp >> 6) & 0x3F)));
        out.append((char)(0x80 | (cp & 0x3F)));
    }
    else
    {
        out.append((char)(0xF0 | ((cp >> 18) & 0x07)));
        out.append((char)(0x80 | ((cp >> 12) & 0x3F)));
        out.append((char)(0x80 | ((cp >> 6) & 0x3F)));
        out.append((char)(0x80 | (cp & 0x3F)));
    }
}

/*
 * Convert a GWS string into a NUL-terminated UTF-8 buffer (the terminator is
 * included in the size of the returned array).
 */
static cArray<char> x11ToUtf8(const cString& text)
{
    cArray<char> out;
    uint length = text.length();
    const character* buffer = text.getBuffer();
    for (uint i = 0; (i < length) && (buffer != NULL); i++)
    {
        uint32 cp = (sizeof(character) == 1) ? (uint32)(uint8)buffer[i] :
                                                (uint32)buffer[i];
        x11AppendUtf8(out, cp);
    }
    out.append('\0');
    return out;
}

/* Store the caption of a top-level window (WM_NAME and _NET_WM_NAME) */
void x11StoreName(Display* display, Window window, const cString& name)
{
    cArray<char> utf8 = x11ToUtf8(name);
    Atom netName = XInternAtom(display, "_NET_WM_NAME", False);
    Atom utf8Type = XInternAtom(display, "UTF8_STRING", False);
    XChangeProperty(display, window, netName, utf8Type, 8, PropModeReplace,
                    (const unsigned char*)utf8.getBuffer(),
                    (int)utf8.getSize());
    XChangeProperty(display, window, XA_WM_NAME, XA_STRING, 8, PropModeReplace,
                    (const unsigned char*)utf8.getBuffer(),
                    (int)utf8.getSize());
}

/* Ask the window manager to draw no decorations (the borderless windows) */
void x11SetBorderless(Display* display, Window window)
{
    long hints[5] = { X11_MWM_HINTS_DECORATIONS, 0, 0, 0, 0};
    Atom motif = XInternAtom(display, "_MOTIF_WM_HINTS", False);
    XChangeProperty(display, window, motif, motif, 32, PropModeReplace,
                    (const unsigned char*)hints, 5);
}

/*
 * Copy the part of 'source' which is under the rectangle (left, top, size of
 * 'targetWidth' x 'targetHeight') into 'target' at (0,0). Parts outside of
 * the source are left untouched.
 */
static void x11CopyClipped(Display* display,
                           Pixmap source, int sourceWidth, int sourceHeight,
                           Drawable target, GC gc,
                           int targetWidth, int targetHeight,
                           int left, int top)
{
    int x0 = (left < 0) ? 0 : left;
    int y0 = (top < 0) ? 0 : top;
    int x1 = left + targetWidth;
    if (x1 > sourceWidth)
        x1 = sourceWidth;
    int y1 = top + targetHeight;
    if (y1 > sourceHeight)
        y1 = sourceHeight;
    if ((x1 <= x0) || (y1 <= y0))
        return;
    XCopyArea(display, source, target, gc,
              x0, y0, x1 - x0, y1 - y0, x0 - left, y0 - top);
}

/* The geometry of 'w' relative to its parent (false if it has no X window) */
static bool x11GetGeometry(cX11Window* w, int& x, int& y,
                           uint32& width, uint32& height)
{
    if (w->m_window == None)
        return false;
    cX11Display& d = x11GetDisplay();
    Window root = None;
    unsigned int wd = 0;
    unsigned int ht = 0;
    unsigned int border = 0;
    unsigned int depth = 0;
    int px = 0;
    int py = 0;
    if (!XGetGeometry(d.m_display, w->m_window, &root, &px, &py,
                      &wd, &ht, &border, &depth))
    {
        return false;
    }
    x = px;
    y = py;
    width = wd;
    height = ht;
    return true;
}

/*
 * The rectangle of 'w' on the screen (GWS coordinates). Same as
 * macScreenRect in mac_wnd.mm.
 */
static cRect x11ScreenRect(cX11Window* w)
{
    cX11Display& d = x11GetDisplay();
    if (w->m_isDesktop)
        return cRect(0, 0,
                     XDisplayWidth(d.m_display, d.m_screen),
                     XDisplayHeight(d.m_display, d.m_screen));
    int x = 0;
    int y = 0;
    uint32 width = 0;
    uint32 height = 0;
    if (!x11GetGeometry(w, x, y, width, height))
        return cRect(0, 0, 0, 0);

    int rootX = 0;
    int rootY = 0;
    Window child = None;
    XTranslateCoordinates(d.m_display, w->m_window, d.m_root, 0, 0,
                          &rootX, &rootY, &child);
    return cRect(rootX, rootY, rootX + (gint)width, rootY + (gint)height);
}

/*
 * The rectangle of 'w' relative to its parent (screen for the top-level
 * windows). Same as macParentRect in mac_wnd.mm.
 */
static cRect x11ParentRect(cX11Window* w)
{
    if (w->m_isTopLevel || w->m_isDesktop)
        return x11ScreenRect(w);

    int x = 0;
    int y = 0;
    uint32 width = 0;
    uint32 height = 0;
    if (!x11GetGeometry(w, x, y, width, height))
        return cRect(0, 0, 0, 0);
    return cRect(x, y, x + (gint)width, y + (gint)height);
}

static int x11ParentImageIndex(cX11Window* w)
{
    cArray<x11ParentImage>& images = x11ParentImages();
    for (uint i = 0; i < images.getSize(); i++)
    {
        if (images[i].m_owner == w)
            return (int)i;
    }
    return -1;
}

static void x11ParentImageRemove(cX11Window* w)
{
    int index = x11ParentImageIndex(w);
    if (index < 0)
        return;

    cX11Display& d = x11GetDisplay();
    cArray<x11ParentImage>& images = x11ParentImages();
    XFreePixmap(d.m_display, images[(uint)index].m_pixmap);
    uint last = images.getSize() - 1;
    images[(uint)index] = images[last];
    images.changeSize(last);
}

static void x11RegistryRemove(cX11Window* w)
{
    cArray<cX11Window*>& registry = x11Registry();
    for (uint i = 0; i < registry.getSize(); i++)
    {
        if (registry[i] == w)
        {
            uint last = registry.getSize() - 1;
            registry[i] = registry[last];
            registry.changeSize(last);
            return;
        }
    }
}

/* Release the pointer grab of the window 'g_x11Capture' */
static void x11ReleaseCapture()
{
    g_x11Capture = NULL;
    cX11Display& d = x11GetDisplay();
    XUngrabPointer(d.m_display, CurrentTime);
}

/* Scoped destruction of the DC used for painting */
struct x11DcScope
{
    cX11DC* m_dc;

    x11DcScope(cX11DC* dc) : m_dc(dc)
    {
    }

    ~x11DcScope()
    {
        if (m_dc != NULL)
            cX11DC::destroy(m_dc);
    }
};

/*
 * Paint the back-buffer of 'w' (macPaint in mac_wnd.mm): a window with a
 * background starts from the background color, a child without background is
 * transparent and starts from the picture of its parent, then onPaint is
 * dispatched into the back-buffer.
 */
static void x11PaintBackBuffer(cX11Window* w)
{
    cWnd* object = w->m_object;
    x11Guard([&] {
        cX11Display& d = x11GetDisplay();
        if (w->m_backBuffer == None)
            return;

        if (w->m_useBackground)
        {
            GC gc = XCreateGC(d.m_display, w->m_backBuffer, 0, NULL);
            XSetForeground(d.m_display, gc, x11ColorToPixel(w->m_background));
            XFillRectangle(d.m_display, w->m_backBuffer, gc,
                           0, 0, w->m_backWidth, w->m_backHeight);
            XFreeGC(d.m_display, gc);
        }
        else if ((w->m_parent != NULL) && (w->m_parent->m_backBuffer != None))
        {
            GC gc = XCreateGC(d.m_display, w->m_backBuffer, 0, NULL);
            x11CopyClipped(d.m_display,
                           w->m_parent->m_backBuffer,
                           (int)w->m_parent->m_backWidth,
                           (int)w->m_parent->m_backHeight,
                           w->m_backBuffer, gc,
                           (int)w->m_backWidth, (int)w->m_backHeight,
                           w->m_rect.getUpperLeftX(), w->m_rect.getUpperLeftY());
            XFreeGC(d.m_display, gc);
        }

        cX11DC* handle = cX11DC::create(w);
        x11DcScope scope(handle);
        if (handle == NULL)
            return;

        cDC dc(object->getDisplay(), w, handle,
               object->getScrollX(), object->getScrollY());
        object->onPaint(dc);
    });
}

/* The copy of the GC for x11CopyWindow (any drawable of the same depth) */
static GC x11CopyGC()
{
    if (g_x11CopyGC == NULL)
    {
        cX11Display& d = x11GetDisplay();
        g_x11CopyGC = XCreateGC(d.m_display, d.m_root, 0, NULL);
    }
    return g_x11CopyGC;
}

/*
 * Snapshot the picture of 'parent' under 'region' for the child 'child'
 * (GWS_WNDFLAGS_PARENT_IMAGE), same as macSnapshotParent in mac_wnd.mm.
 */
static void x11SnapshotParent(cX11Window* parent, const cRect& region,
                              cX11Window* child)
{
    if (parent->m_backBuffer == None)
        return;

    cX11Display& d = x11GetDisplay();
    uint32 width = region.getWidth();
    uint32 height = region.getHeight();
    if ((width == 0) || (height == 0))
        return;

    Pixmap snapshot = XCreatePixmap(d.m_display, d.m_root, width, height,
                                    d.m_depth);
    GC gc = XCreateGC(d.m_display, snapshot, 0, NULL);
    XSetForeground(d.m_display, gc, WhitePixel(d.m_display, d.m_screen));
    XFillRectangle(d.m_display, snapshot, gc, 0, 0, width, height);
    x11CopyClipped(d.m_display,
                   parent->m_backBuffer,
                   (int)parent->m_backWidth, (int)parent->m_backHeight,
                   snapshot, gc,
                   (int)width, (int)height,
                   region.getUpperLeftX(), region.getUpperLeftY());
    XFreeGC(d.m_display, gc);

    x11ParentImage image;
    image.m_owner = child;
    image.m_pixmap = snapshot;
    image.m_width = width;
    image.m_height = height;
    x11ParentImages().append(image);
}

/*
 * Free the window and its X resources. Must be called only after the cWnd
 * was closed (see cWndOs::destroyWindow).
 */
static void x11FreeWindow(cX11Window* w)
{
    cX11Display& d = x11GetDisplay();
    x11CancelDropForWindow(w->m_window);
    if (g_x11Capture == w)
        x11ReleaseCapture();

    x11RegistryRemove(w);
    x11ParentImageRemove(w);
    x11KillWindowTimers(w);

    // The children are destroyed by the server together with the window, so
    // they must not refer to 'w' any more
    cArray<cX11Window*>& registry = x11Registry();
    for (uint i = 0; i < registry.getSize(); i++)
    {
        if (registry[i]->m_parent == w)
            registry[i]->m_parent = NULL;
    }

    if (w->m_window != None)
    {
        XDeleteContext(d.m_display, w->m_window, x11WindowContext());
        XDestroyWindow(d.m_display, w->m_window);
        w->m_window = None;
    }
    if (w->m_backBuffer != None)
    {
        XFreePixmap(d.m_display, w->m_backBuffer);
        w->m_backBuffer = None;
    }
    delete w;
}

/////////////////////////////////////////////////////////////////////////////
// cX11Window

void cX11Window::ensureBackBuffer()
{
    cX11Display& d = x11GetDisplay();

    // The desktop (and a window without a geometry) gets a 1x1 scratch
    // buffer, so a DC on it can measure text like the mac backend does.
    uint32 width = 1;
    uint32 height = 1;
    if (!m_isDesktop)
    {
        int x = 0;
        int y = 0;
        uint32 w = 0;
        uint32 h = 0;
        if (x11GetGeometry(this, x, y, w, h) && (w > 0) && (h > 0))
        {
            width = w;
            height = h;
        }
    }
    if ((m_backBuffer != None) && (m_backWidth == width) &&
        (m_backHeight == height))
    {
        return;
    }

    if (m_backBuffer != None)
    {
#ifdef GWS_X11_PANGOCAIRO
        x11PangoInvalidateDrawable(m_backBuffer);
#endif
        XFreePixmap(d.m_display, m_backBuffer);
        m_backBuffer = None;
    }

    Drawable base = (m_window != None) ? (Drawable)m_window : (Drawable)d.m_root;
    m_backBuffer = XCreatePixmap(d.m_display, base, width, height, d.m_depth);
    m_backWidth = width;
    m_backHeight = height;
    // The new pixmap has no content, so the window must be painted again
    m_isDirty = true;

    // A pixmap starts with undefined content, so clear it to white
    GC gc = XCreateGC(d.m_display, m_backBuffer, 0, NULL);
    XSetForeground(d.m_display, gc, WhitePixel(d.m_display, d.m_screen));
    XFillRectangle(d.m_display, m_backBuffer, gc, 0, 0, width, height);
    XFreeGC(d.m_display, gc);
}

cX11Window* x11FindWindow(Window window)
{
    if (window == None)
        return NULL;

    cX11Display& d = x11GetDisplay();
    XPointer data = NULL;
    if (XFindContext(d.m_display, window, x11WindowContext(), &data) != 0)
        return NULL;
    return (cX11Window*)data;
}

uint x11GetWindowCount()
{
    return x11Registry().getSize();
}

cX11Window* x11GetWindowAt(uint index)
{
    cArray<cX11Window*>& registry = x11Registry();
    if (index >= registry.getSize())
        return NULL;
    return registry[index];
}

bool x11IsPointerCaptured()
{
    return g_x11Capture != NULL;
}

void x11PaintWindow(cX11Window* window)
{
    if ((window == NULL) || window->m_isDesktop)
        return;

    if (window->m_isDirty && (window->m_object != NULL))
    {
        Window xwin = window->m_window;

        // Size first: a new back-buffer marks the window dirty again
        window->ensureBackBuffer();
        window->m_isDirty = false;
        x11PaintBackBuffer(window);

        // onPaint may have destroyed the window
        if (x11FindWindow(xwin) != window)
            return;
    }
    x11CopyWindow(window, 0, 0,
                  (int)window->m_backWidth, (int)window->m_backHeight);
}

void x11CopyWindow(cX11Window* window, int x, int y, int width, int height)
{
    if ((window == NULL) || window->m_isDesktop ||
        (window->m_window == None) || (window->m_backBuffer == None))
    {
        return;
    }

    // Clip the rectangle to the back-buffer
    int x0 = (x < 0) ? 0 : x;
    int y0 = (y < 0) ? 0 : y;
    int x1 = x + width;
    if (x1 > (int)window->m_backWidth)
        x1 = (int)window->m_backWidth;
    int y1 = y + height;
    if (y1 > (int)window->m_backHeight)
        y1 = (int)window->m_backHeight;
    if ((x1 <= x0) || (y1 <= y0))
        return;

    cX11Display& d = x11GetDisplay();
    XCopyArea(d.m_display, window->m_backBuffer, window->m_window,
              x11CopyGC(), x0, y0, x1 - x0, y1 - y0, x0, y0);
}

void x11WindowNeedsDisplay(cX11Window* window)
{
    if ((window == NULL) || window->m_isDesktop)
        return;
    x11CopyWindow(window, 0, 0,
                  (int)window->m_backWidth, (int)window->m_backHeight);
}

void x11WindowConfigured(cX11Window* window)
{
    if ((window == NULL) || window->m_isDesktop)
        return;

    // Same as WM_SIZE / setFrameSize: the back-buffer follows the size
    cRect oldRect = window->m_rect;
    window->m_rect = x11ParentRect(window);
    window->ensureBackBuffer();
    if (window->m_object != NULL)
        cWndOs::changeBackPaintWindow(window->m_object);

    // onMove and onSize, when the origin and the size changed
    cWnd* object = window->m_object;
    if (object == NULL)
        return;
    bool moved = (oldRect.getUpperLeftX() != window->m_rect.getUpperLeftX()) ||
                 (oldRect.getUpperLeftY() != window->m_rect.getUpperLeftY());
    bool resized = (oldRect.getWidth() != window->m_rect.getWidth()) ||
                   (oldRect.getHeight() != window->m_rect.getHeight());
    // The callbacks may close the window: it is looked up again before onSize
    Window xwin = window->m_window;
    if (moved)
    {
        gint x = window->m_rect.getUpperLeftX();
        gint y = window->m_rect.getUpperLeftY();
        x11Guard([=] { object->onMove(x, y); });
    }
    cX11Window* now = x11FindWindow(xwin);
    if (resized && (now != NULL) && (now->m_object == object))
    {
        guint width = now->m_rect.getWidth();
        guint height = now->m_rect.getHeight();
        x11Guard([=] { object->onSize(width, height); });
    }
}

void x11WindowClosed(cX11Window* window)
{
    // Already closed (or never registered): nothing to dispatch
    if (window == NULL)
        return;
    x11CancelDropForWindow(window->m_window);
    if (window->m_object == NULL)
        return;

    if (g_x11Capture == window)
        x11ReleaseCapture();

    cApplication* app = cApplication::getApp();
    bool isMain = (app != NULL) && (app->m_mainWindow != NULL) &&
                  (app->m_mainWindow->getHandle() == window);

    // Stop the callbacks of the window (events and painting) before onDestroy,
    // which may delete the cWnd
    cWnd* object = window->m_object;
    window->m_object = NULL;
    window->m_isDirty = false;
    x11ForgetRawWindow(window->m_window);
    if (!window->m_isDesktop && (window->m_window != None))
    {
        cX11Display& d = x11GetDisplay();
        XUnmapWindow(d.m_display, window->m_window);
    }

    x11Guard([=] { object->onDestroy(); });

    if (isMain)
        x11StopApplication();
}

/////////////////////////////////////////////////////////////////////////////
// cWndOs

H_WND cWndOs::createWindow(const cDisplay&   display,
                           const cWnd*       parentObject,
                           const cString&    windowName,
                           const cRect&      region,
                           const cColor&     background,
                           cWnd::WindowFlags flags,
                           cWnd*             thisWindow)
{
    cX11Window* parent = parentObject->getHandle();
    if (parent == NULL)
        return H_WND_NULL;
    cX11Display& d = x11GetDisplay();

    // Like the mac backend: application windows and the children of the
    // desktop are top-level windows, anything else is a child of the parent.
    bool isApplication = (flags & cWnd::GWS_WNDFLAGS_APPLICATION) != 0;
    bool isTopLevel = parent->m_isDesktop || isApplication;
    if (!isTopLevel && (parent->m_window == None))
        return H_WND_NULL;

    cX11Window* w = new cX11Window();
    w->m_object = thisWindow;
    w->m_parent = isTopLevel ? NULL : parent;
    w->m_window = None;
    w->m_isDesktop = false;
    w->m_isTopLevel = isTopLevel;
    w->m_acceptDrops = false;
    w->m_name = windowName;
    w->m_useBackground = (flags & cWnd::GWS_WNDFLAGS_USEBACKGROUND) != 0;
    w->m_background = GWS_RGB(background.getRedChannel(),
                              background.getGreenChannel(),
                              background.getBlueChannel());
    w->m_rect = region;
    w->m_backBuffer = None;
    w->m_backWidth = 0;
    w->m_backHeight = 0;
    w->m_isDirty = false;
    w->m_extra.m_isShiftDown = false;
    w->m_extra.m_isAltDown = false;
    w->m_extra.m_isControlDown = false;
    w->m_isDestroying = false;
    w->m_destroyReentered = false;

    int x = region.getUpperLeftX();
    int y = region.getUpperLeftY();
    uint32 width = region.getWidth();
    uint32 height = region.getHeight();
    if (width == 0)
        width = 1;
    if (height == 0)
        height = 1;

    XSetWindowAttributes attributes;
    attributes.background_pixmap = None;
    attributes.border_pixel = 0;
    attributes.colormap = d.m_colormap;
    attributes.event_mask = X11_WINDOW_EVENT_MASK;
    Window xparent = isTopLevel ? d.m_root : parent->m_window;
    Window xwin = XCreateWindow(d.m_display, xparent,
                                x, y, width, height, 0,
                                d.m_depth, InputOutput, d.m_visual,
                                CWBackPixmap | CWBorderPixel | CWColormap |
                                CWEventMask,
                                &attributes);
    if (xwin == None)
    {
        delete w;
        return H_WND_NULL;
    }
    w->m_window = xwin;
    XSaveContext(d.m_display, xwin, x11WindowContext(), (XPointer)w);
    x11Registry().append(w);

    if (isTopLevel)
    {
        x11StoreName(d.m_display, xwin, windowName);
        Atom protocols[1] = { d.m_wmDeleteWindow };
        XSetWMProtocols(d.m_display, xwin, protocols, 1);

        XSizeHints hints;
        hints.flags = USPosition | USSize;
        hints.x = x;
        hints.y = y;
        hints.width = (int)width;
        hints.height = (int)height;
        XSetWMNormalHints(d.m_display, xwin, &hints);

        // Only application windows have a frame (the mac backend uses a
        // borderless window for everything else)
        if (!isApplication)
            x11SetBorderless(d.m_display, xwin);

        // A window owned by a window moves with it
        if (!parent->m_isDesktop)
            XSetTransientForHint(d.m_display, xwin, parent->m_window);

        XMapRaised(d.m_display, xwin);
        // Like makeKeyAndOrderFront: the new window gets the keyboard
        XSetInputFocus(d.m_display, xwin, RevertToParent, CurrentTime);
    }
    else
    {
        XMapWindow(d.m_display, xwin);
        if (flags & cWnd::GWS_WNDFLAGS_PARENT_IMAGE)
            x11SnapshotParent(parent, region, w);
    }

    return w;
}

void cWndOs::makeExtraData(cWnd *window)
{
    cX11Window* w = window->getHandle();
    if (w != NULL)
        w->ensureBackBuffer();
}

bool cWndOs::toggleFullscreen(cWnd* window)
{
    if (window == NULL)
        return false;
    cX11Window* w = window->getHandle();
    if ((w == NULL) || !w->m_isTopLevel || (w->m_window == None))
        return false;

    cX11Display& d = x11GetDisplay();
    Atom state = XInternAtom(d.m_display, "_NET_WM_STATE", False);
    Atom fullscreen = XInternAtom(d.m_display, "_NET_WM_STATE_FULLSCREEN", False);
    XEvent event;
    event.xclient.type = ClientMessage;
    event.xclient.serial = 0;
    event.xclient.send_event = True;
    event.xclient.display = d.m_display;
    event.xclient.window = w->m_window;
    event.xclient.message_type = state;
    event.xclient.format = 32;
    event.xclient.data.l[0] = 2; // _NET_WM_STATE_TOGGLE
    event.xclient.data.l[1] = (long)fullscreen;
    event.xclient.data.l[2] = 0;
    event.xclient.data.l[3] = 1; // normal application request
    event.xclient.data.l[4] = 0;

    bool sent = XSendEvent(d.m_display, d.m_root, False,
                           SubstructureRedirectMask | SubstructureNotifyMask,
                           &event) != 0;
    XFlush(d.m_display);
    return sent;
}

// Xlib does not provide a native print or save dialog.
bool cWndOs::print(H_WND)
{
    return false;
}

bool cWndOs::saveFileDialog(H_WND, cString&)
{
    return false;
}

void cWndOs::enableDrops(cWnd* window)
{
    if (window == NULL)
        return;
    cX11Window* w = window->getHandle();
    if ((w == NULL) || (w->m_window == None) || (w->m_object != window))
        return;

    cX11Display& d = x11GetDisplay();
    Atom aware = XInternAtom(d.m_display, "XdndAware", False);
    unsigned long version = 5;
    XChangeProperty(d.m_display, w->m_window, aware, XA_ATOM, 32,
                    PropModeReplace, (const unsigned char*)&version, 1);
    XSelectInput(d.m_display, w->m_window,
                 X11_WINDOW_EVENT_MASK | PropertyChangeMask);
    w->m_acceptDrops = true;
    XFlush(d.m_display);
}

void cWndOs::registerWindowCallback(const cDisplay & display,
                                    H_WND window,
                                    cWnd *object)
{
    if (window == NULL)
        return;

    // The events can flow from now on, the onCreate comes after registration
    window->m_object = object;
    object->onCreate();
    object->m_isCreated = true;
}

void cWndOs::unregisterWindowCallback(const cDisplay & display,
                                      H_WND window)
{
    // cWnd::close calls destroyWindow first, so 'window' is usually NULL here
    if (window != NULL)
        window->m_object = NULL;
}

void cWndOs::destroyWindow(cWnd* window)
{
    cX11Window* w = window->getHandle();
    if ((w == NULL) || w->m_isDesktop)
        return;

    if (w->m_isDestroying)
    {
        // Re-entered from onDestroy (cWnd::close() or ~cWnd() called again).
        // The outer call still uses 'w', so only mark it here.
        // 'window' is alive here (it is the cWnd executing close()).
        w->m_destroyReentered = true;
        w->m_object = NULL;
        window->hHandle = H_WND_NULL;
        return;
    }

    w->m_isDestroying = true;
    x11WindowClosed(w);

    // onDestroy may have deleted 'window'. From here on only 'w' is used; the
    // cWnd itself is touched only when it was not re-entered (then it is alive).
    bool reentered = w->m_destroyReentered;
    x11FreeWindow(w);
    if (!reentered)
        window->hHandle = H_WND_NULL;
}

/* Mark the window dirty; the event loop paints it (see x11_app.cpp) */
static void x11Invalidate(cX11Window* w)
{
    if ((w == NULL) || w->m_isDesktop)
        return;
    // Only the whole window is repainted, partial invalidation is not tracked
    w->m_isDirty = true;
}

void cWndOs::invalidate(const cDisplay & display,
                        H_WND window,
                        bool erase)
{
    x11Invalidate(window);
}

void cWndOs::invalidateRect(const cDisplay& display,
                            H_WND window,
                            guint x1, guint y1,
                            guint x2, guint y2,
                            bool erase)
{
    x11Invalidate(window);
}

void cWndOs::setTimer(const cDisplay& display,
                      H_WND window,
                      guint id,
                      guint milliseconds)
{
    if ((window == NULL) || window->m_isDesktop)
        return;
    x11SetTimer(window, id, milliseconds);
}

void cWndOs::killTimer(const cDisplay& display,
                       H_WND window,
                       guint id)
{
    if (window == NULL)
        return;
    x11KillTimer(window, id);
}

H_WND cWndOs::getDesktopWindow(const cDisplay &disp)
{
    if (g_x11Desktop == NULL)
    {
        cX11Display& d = x11GetDisplay();
        g_x11Desktop = new cX11Window();
        g_x11Desktop->m_object = NULL;
        g_x11Desktop->m_parent = NULL;
        g_x11Desktop->m_window = d.m_root;
        g_x11Desktop->m_isDesktop = true;
        g_x11Desktop->m_isTopLevel = false;
        g_x11Desktop->m_acceptDrops = false;
        g_x11Desktop->m_useBackground = false;
        g_x11Desktop->m_background = 0;
        g_x11Desktop->m_backBuffer = None;
        g_x11Desktop->m_backWidth = 0;
        g_x11Desktop->m_backHeight = 0;
        g_x11Desktop->m_isDirty = false;
        g_x11Desktop->m_extra.m_isShiftDown = false;
        g_x11Desktop->m_extra.m_isAltDown = false;
        g_x11Desktop->m_extra.m_isControlDown = false;
        g_x11Desktop->m_isDestroying = false;
        g_x11Desktop->m_destroyReentered = false;
    }
    return g_x11Desktop;
}

cString cWndOs::getWindowName(const cDisplay & display,
                              H_WND window)
{
    if (window == NULL)
        return cString();
    return window->m_name;
}

cRect cWndOs::getWindowRect(const cDisplay & display,
                            H_WND window)
{
    if (window == NULL)
        return cRect(0, 0, 0, 0);
    return x11ScreenRect(window);
}

cRect cWndOs::getClientRect(const cDisplay & display,
                            H_WND window)
{
    if (window == NULL)
        return cRect(0, 0, 0, 0);
    if (window->m_isDesktop)
        return x11ScreenRect(window);

    // The client rectangle is the window, starting at (0,0)
    int x = 0;
    int y = 0;
    uint32 width = 0;
    uint32 height = 0;
    if (!x11GetGeometry(window, x, y, width, height))
        return cRect(0, 0, 0, 0);
    return cRect(0, 0, (gint)width, (gint)height);
}

void cWndOs::setWindowName(const cDisplay& display,
                           H_WND window,
                           const cString& name)
{
    if (window == NULL)
        return;
    window->m_name = name;
    if (window->m_isTopLevel && (window->m_window != None))
    {
        cX11Display& d = x11GetDisplay();
        x11StoreName(d.m_display, window->m_window, name);
    }
}

void cWndOs::changeBackPaintWindow(cWnd *object)
{
    // Called after a resize or move. Also refreshes the cached rectangle.
    cX11Window* w = object->getHandle();
    if (w == NULL)
        return;
    object->m_saveRect = x11ParentRect(w);
    w->ensureBackBuffer();
}

void cWndOs::setWindowRect(const cDisplay& display,
                           H_WND window,
                           const cRect& rect)
{
    if ((window == NULL) || window->m_isDesktop || (window->m_window == None))
        return;

    cX11Display& d = x11GetDisplay();
    uint32 width = rect.getWidth();
    uint32 height = rect.getHeight();
    if (width == 0)
        width = 1;
    if (height == 0)
        height = 1;
    XMoveResizeWindow(d.m_display, window->m_window,
                      rect.getUpperLeftX(), rect.getUpperLeftY(),
                      width, height);

    if (window->m_object != NULL)
        cWndOs::changeBackPaintWindow(window->m_object);
}

void cWndOs::defaultPaint(cDC &dc, cWnd *object)
{
    /* Draw background-color, if needed */
    if (object->m_isBackground)
    {
        cRect wRect = object->getClientRect();
        dc.setForegroundColor(object->m_background);
        dc.fillRect(wRect + cPoint(object->getScrollX(), object->getScrollY()));
    }

    /* Draw the parent picture, if needed (at the upper-left corner) */
    cX11Window* w = object->getHandle();
    if (!object->m_isParentPicture || (w == NULL))
        return;
    int index = x11ParentImageIndex(w);
    cX11DC* handle = dc.getHandle();
    if ((index < 0) || (handle == NULL))
        return;

    x11ParentImage image = x11ParentImages()[(uint)index];
    cX11Display& d = x11GetDisplay();
    XCopyArea(d.m_display, image.m_pixmap, handle->m_drawable, handle->m_gc,
              0, 0, image.m_width, image.m_height, 0, 0);
}

void cWndOs::setFocus(const cDisplay& display,
                      H_WND window)
{
    if ((window == NULL) || window->m_isDesktop || (window->m_window == None))
        return;

    cX11Display& d = x11GetDisplay();
    XSetInputFocus(d.m_display, window->m_window, RevertToParent, CurrentTime);
}

void cWndOs::setCapture(const cDisplay& display, H_WND window)
{
    if ((window == NULL) || window->m_isDesktop || (window->m_window == None))
        return;

    // The pointer events go to 'window' (with coordinates relative to it),
    // whatever the pointer position is, until the grab is released
    cX11Display& d = x11GetDisplay();
    g_x11Capture = window;
    XGrabPointer(d.m_display, window->m_window, False,
                 ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                 GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
}

void cWndOs::releaseCapture(const cDisplay& display, H_WND window)
{
    x11ReleaseCapture();
}

bool cWndOs::isActive(const cDisplay& display, H_WND window)
{
    // Only top-level windows can be the active (foreground) window
    if ((window == NULL) || !window->m_isTopLevel || (window->m_window == None))
        return false;

    // The focus may be on a child of the window (a control) which is also
    // active, like the key window of the mac backend
    cX11Display& d = x11GetDisplay();
    Window focus = None;
    int revert = 0;
    XGetInputFocus(d.m_display, &focus, &revert);
    for (int depth = 0; depth < 64; depth++)
    {
        if ((focus == None) || (focus == PointerRoot) || (focus == d.m_root))
            return false;
        if (focus == window->m_window)
            return true;

        Window root = None;
        Window parent = None;
        Window* children = NULL;
        unsigned int count = 0;
        if (!XQueryTree(d.m_display, focus, &root, &parent, &children, &count))
            return false;
        if (children != NULL)
            XFree(children);
        focus = parent;
    }
    return false;
}
