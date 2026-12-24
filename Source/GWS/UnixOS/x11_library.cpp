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
 * x11_library.cpp
 *
 * X11 backend of the GWS library mode: the native top-level surfaces,
 * the translation of their X events into cGwsEvent records, the wake up pipe,
 * the screen and pointer queries. The loop itself (cGwsLibraryOs::pump) is in
 * x11_app.cpp, next to the cWnd loop it shares.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/UnixOS/x11Internal.h"
#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/except/exception.h"
#include "GWS/exception.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"

#include <unistd.h>
#include <fcntl.h>

/*
 * One native surface: the X window, and its client rectangle in root
 * coordinates as last confirmed by ConfigureNotify.
 */
struct x11Surface
{
    GwsSurfaceId m_id;
    Window       m_window;
    int32        m_x;
    int32        m_y;
    uint32       m_width;
    uint32       m_height;
    // The union of the Expose events of the current series (count > 0 means
    // more follow); m_exposeValid is false between series
    bool         m_exposeValid;
    int32        m_exposeLeft;
    int32        m_exposeTop;
    int32        m_exposeRight;
    int32        m_exposeBottom;
};

// Never freed, like the other registries of the backend
static cArray<x11Surface>* g_x11Surfaces = NULL;

// true when open() opened the X connection itself: only then close() closes it
static bool g_x11OwnsDisplay = false;

// The wake up pipe (-1 while the library is closed)
static int g_x11PipeRead = -1;
static int g_x11PipeWrite = -1;

static cArray<x11Surface>& x11SurfaceTable()
{
    if (g_x11Surfaces == NULL)
        g_x11Surfaces = new cArray<x11Surface>();
    return *g_x11Surfaces;
}

/* The table entry of a surface id, NULL when it is not live */
static x11Surface* x11FindSurface(GwsSurfaceId id)
{
    if (g_x11Surfaces == NULL)
        return NULL;
    cArray<x11Surface>& table = *g_x11Surfaces;
    for (uint32 i = 0; i < table.getSize(); i++)
    {
        if (table[i].m_id == id)
            return &table[i];
    }
    return NULL;
}

/* The table entry of an X window, NULL when it is not a surface */
static x11Surface* x11FindSurfaceByWindow(Window window)
{
    if ((g_x11Surfaces == NULL) || (window == None))
        return NULL;
    cArray<x11Surface>& table = *g_x11Surfaces;
    for (uint32 i = 0; i < table.getSize(); i++)
    {
        if (table[i].m_window == window)
            return &table[i];
    }
    return NULL;
}

static void x11SetNonBlocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags >= 0)
        fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

/* The GwsMouseButton bits of an X state mask (buttons 1 to 3 only) */
static uint32 x11ButtonBits(unsigned int state)
{
    uint32 buttons = GWS_BUTTON_NONE;
    if (state & Button1Mask)
        buttons |= GWS_BUTTON_LEFT;
    if (state & Button2Mask)
        buttons |= GWS_BUTTON_MIDDLE;
    if (state & Button3Mask)
        buttons |= GWS_BUTTON_RIGHT;
    return buttons;
}

/* The GwsModifier bits of an X state mask */
static uint32 x11ModifierBits(unsigned int state)
{
    uint32 modifiers = 0;
    if (state & ShiftMask)
        modifiers |= GWS_MOD_SHIFT;
    if (state & ControlMask)
        modifiers |= GWS_MOD_CONTROL;
    if (state & Mod1Mask)
        modifiers |= GWS_MOD_ALT;
    if (state & Mod4Mask)
        modifiers |= GWS_MOD_WIN;
    if (state & LockMask)
        modifiers |= GWS_MOD_CAPS;
    if (state & Mod2Mask)
        modifiers |= GWS_MOD_NUM;
    return modifiers;
}

/* The GwsMouseButton of an X button number, GWS_BUTTON_NONE for the others */
static uint32 x11ButtonOf(unsigned int button)
{
    switch (button)
    {
    case Button1: return GWS_BUTTON_LEFT;
    case Button2: return GWS_BUTTON_MIDDLE;
    case Button3: return GWS_BUTTON_RIGHT;
    default:      return GWS_BUTTON_NONE;
    }
}

/*
 * The characters of a key press as UTF-8. XLookupString gives Latin-1 bytes
 * (no input method); bytes from 0x80 become two UTF-8 bytes. A
 * character that does not fit is dropped whole.
 */
static void x11KeyText(const char* buffer, int count, cGwsEvent& event)
{
    uint32 length = 0;
    for (int i = 0; i < count; i++)
    {
        unsigned char c = (unsigned char)buffer[i];
        uint32 need = (c < 0x80) ? 1 : 2;
        if (length + need > (uint32)(GWS_EVENT_TEXT_SIZE - 1))
            break;
        if (need == 1)
        {
            event.text[length] = (char)c;
            length++;
        }
        else
        {
            event.text[length] = (char)(0xC0 | (c >> 6));
            event.text[length + 1] = (char)(0x80 | (c & 0x3F));
            length += 2;
        }
    }
    event.text[length] = 0;
    event.textLength = length;
}

/* A key press or release: keysym (as XLookupString maps it), keycode, text */
static void x11TranslateKey(XKeyEvent& key, bool pressed, cGwsEvent& event)
{
    char buffer[64];
    KeySym keysym = NoSymbol;
    int count = XLookupString(&key, buffer, sizeof(buffer), &keysym, NULL);

    event.type = pressed ? GWS_EVENT_KEY_DOWN : GWS_EVENT_KEY_UP;
    event.x = key.x;
    event.y = key.y;
    event.rootX = key.x_root;
    event.rootY = key.y_root;
    event.buttons = x11ButtonBits(key.state);
    event.modifiers = x11ModifierBits(key.state);
    event.keysym = (uint32)keysym;
    event.scanCode = key.keycode;
    if (pressed)
        x11KeyText(buffer, count, event);
}

/////////////////////////////////////////////////////////////////////////////
// Event translation

/* The X window an event is addressed to (None for the events without one) */
static Window x11EventWindow(const XEvent& event)
{
    switch (event.type)
    {
    case Expose:          return event.xexpose.window;
    case ConfigureNotify: return event.xconfigure.window;
    case ButtonPress:
    case ButtonRelease:   return event.xbutton.window;
    case MotionNotify:    return event.xmotion.window;
    case EnterNotify:
    case LeaveNotify:     return event.xcrossing.window;
    case FocusIn:
    case FocusOut:        return event.xfocus.window;
    case KeyPress:
    case KeyRelease:      return event.xkey.window;
    case ClientMessage:   return event.xclient.window;
    default:              return None;
    }
}

/* Translate one event of 'surface' into the queue (see x11TranslateSurfaceEvent) */
static void x11TranslateToQueue(const XEvent& event, x11Surface* surface)
{
    Window window = surface->m_window;

    cGwsEvent out;
    out.clear();
    out.surface = surface->m_id;
    out.timeMs = cGwsLibrary::nowMs();

    switch (event.type)
    {
    case Expose:
        {
            // A series of Expose events (count down to 0) is one EXPOSE with
            // the bounding rectangle
            const XExposeEvent& expose = event.xexpose;
            int32 right = expose.x + expose.width;
            int32 bottom = expose.y + expose.height;
            if (!surface->m_exposeValid)
            {
                surface->m_exposeValid = true;
                surface->m_exposeLeft = expose.x;
                surface->m_exposeTop = expose.y;
                surface->m_exposeRight = right;
                surface->m_exposeBottom = bottom;
            }
            else
            {
                if (expose.x < surface->m_exposeLeft)
                    surface->m_exposeLeft = expose.x;
                if (expose.y < surface->m_exposeTop)
                    surface->m_exposeTop = expose.y;
                if (right > surface->m_exposeRight)
                    surface->m_exposeRight = right;
                if (bottom > surface->m_exposeBottom)
                    surface->m_exposeBottom = bottom;
            }
            if (expose.count > 0)
                return;
            surface->m_exposeValid = false;
            out.type = GWS_EVENT_EXPOSE;
            out.x = surface->m_exposeLeft;
            out.y = surface->m_exposeTop;
            out.width = (uint32)(surface->m_exposeRight - surface->m_exposeLeft);
            out.height = (uint32)(surface->m_exposeBottom - surface->m_exposeTop);
        }
        break;

    case ConfigureNotify:
        {
            // A synthetic event carries root coordinates; a real one is relative
            // to the parent (the root, or the frame of a window manager)
            int32 rootX = event.xconfigure.x;
            int32 rootY = event.xconfigure.y;
            if (!event.xconfigure.send_event)
            {
                cX11Display& d = x11GetDisplay();
                int tx = 0;
                int ty = 0;
                Window child = None;
                if (!XTranslateCoordinates(d.m_display, window, d.m_root, 0, 0,
                                           &tx, &ty, &child))
                {
                    return;
                }
                rootX = tx;
                rootY = ty;
            }

            uint32 width = (uint32)event.xconfigure.width;
            uint32 height = (uint32)event.xconfigure.height;
            bool resized = (width != surface->m_width) || (height != surface->m_height);
            bool moved = (rootX != surface->m_x) || (rootY != surface->m_y);
            surface->m_x = rootX;
            surface->m_y = rootY;
            surface->m_width = width;
            surface->m_height = height;

            if (resized)
            {
                cGwsEvent resize = out;
                resize.type = GWS_EVENT_RESIZE;
                resize.width = width;
                resize.height = height;
                cGwsLibraryOs::queueNative(resize);
            }
            if (moved)
            {
                cGwsEvent move = out;
                move.type = GWS_EVENT_MOVE;
                move.x = rootX;
                move.y = rootY;
                cGwsLibraryOs::queueNative(move);
            }
        }
        return;

    case ButtonPress:
    case ButtonRelease:
        {
            const XButtonEvent& button = event.xbutton;
            bool pressed = (event.type == ButtonPress);
            uint32 buttons = x11ButtonBits(button.state);
            out.x = button.x;
            out.y = button.y;
            out.rootX = button.x_root;
            out.rootY = button.y_root;
            out.modifiers = x11ModifierBits(button.state);

            // The wheel: one WHEEL event per press, no button event
            if ((button.button >= Button4) && (button.button <= 7))
            {
                if (!pressed)
                    return;
                out.type = GWS_EVENT_WHEEL;
                out.buttons = buttons;
                if (button.button == Button4)
                    out.wheelDelta = GWS_WHEEL_DELTA;
                else if (button.button == Button5)
                    out.wheelDelta = -GWS_WHEEL_DELTA;
                else if (button.button == 6)
                    out.wheelHDelta = -GWS_WHEEL_DELTA;
                else
                    out.wheelHDelta = GWS_WHEEL_DELTA;
                break;
            }

            // Buttons 8 and 9 (X1, X2) are ignored
            uint32 changed = x11ButtonOf(button.button);
            if (changed == GWS_BUTTON_NONE)
                return;
            out.button = changed;
            if (pressed)
            {
                out.type = GWS_EVENT_BUTTON_DOWN;
                out.buttons = buttons | changed;
            }
            else
            {
                out.type = GWS_EVENT_BUTTON_UP;
                out.buttons = buttons & ~changed;
            }
        }
        break;

    case MotionNotify:
        out.type = GWS_EVENT_MOUSE_MOVE;
        out.x = event.xmotion.x;
        out.y = event.xmotion.y;
        out.rootX = event.xmotion.x_root;
        out.rootY = event.xmotion.y_root;
        out.buttons = x11ButtonBits(event.xmotion.state);
        out.modifiers = x11ModifierBits(event.xmotion.state);
        break;

    case EnterNotify:
    case LeaveNotify:
        {
            // Only the crossings of the pointer itself: not a grab, not into a child
            const XCrossingEvent& crossing = event.xcrossing;
            if ((crossing.mode != NotifyNormal) || (crossing.detail == NotifyInferior))
                return;
            out.type = (event.type == EnterNotify) ? GWS_EVENT_ENTER : GWS_EVENT_LEAVE;
            out.x = crossing.x;
            out.y = crossing.y;
            out.rootX = crossing.x_root;
            out.rootY = crossing.y_root;
            out.buttons = x11ButtonBits(crossing.state);
            out.modifiers = x11ModifierBits(crossing.state);
        }
        break;

    case FocusIn:
    case FocusOut:
        {
            const XFocusChangeEvent& focus = event.xfocus;
            if (focus.mode != NotifyNormal)
                return;
            switch (focus.detail)
            {
            case NotifyPointer:
            case NotifyPointerRoot:
            case NotifyDetailNone:
            case NotifyVirtual:
            case NotifyNonlinearVirtual:
                return;
            default:
                break;
            }
            out.type = (event.type == FocusIn) ? GWS_EVENT_FOCUS_IN : GWS_EVENT_FOCUS_OUT;
        }
        break;

    case KeyPress:
    case KeyRelease:
        {
            XKeyEvent key = event.xkey;
            x11TranslateKey(key, event.type == KeyPress, out);
        }
        break;

    case ClientMessage:
        {
            cX11Display& d = x11GetDisplay();
            if ((event.xclient.message_type != d.m_wmProtocols) ||
                ((Atom)event.xclient.data.l[0] != d.m_wmDeleteWindow))
            {
                return;
            }
            // The surface is not destroyed: the application decides
            out.type = GWS_EVENT_CLOSE;
        }
        break;

    default:
        return;
    }

    cGwsLibraryOs::queueNative(out);
}

bool x11TranslateSurfaceEvent(const XEvent& event)
{
    x11Surface* surface = x11FindSurfaceByWindow(x11EventWindow(event));
    if (surface == NULL)
        return false;
    x11TranslateToQueue(event, surface);
    return true;
}

uint32 x11ProcessWakeUp()
{
    if (g_x11PipeRead < 0)
        return 0;

    bool any = false;
    char buffer[64];
    for (;;)
    {
        ssize_t count = read(g_x11PipeRead, buffer, sizeof(buffer));
        if (count <= 0)
            break;
        any = true;
    }
    if (!any)
        return 0;

    // Several wake ups collapse into one event
    cGwsEvent event;
    event.clear();
    event.type = GWS_EVENT_WAKEUP;
    event.timeMs = cGwsLibrary::nowMs();
    cGwsLibraryOs::queueNative(event);
    return 1;
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibraryOs: connection

void cGwsLibraryOs::open(const cString&, bool& shared)
{
    // A cApplication (or a cWnd created earlier) may have opened the connection
    shared = x11IsDisplayOpen();
    x11GetDisplay();
    if (g_x11PipeRead < 0)
        g_x11OwnsDisplay = !shared;
    // A new library session starts with a running loop (x11StopApplication of
    // the previous main window must not stop this one)
    x11ClearQuit();

    if (g_x11PipeRead < 0)
    {
        int fds[2];
        if (pipe(fds) != 0)
            XSTL_THROW(cGwsException, GWS_ERROR_DISPLAY);
        g_x11PipeRead = fds[0];
        g_x11PipeWrite = fds[1];
        x11SetNonBlocking(g_x11PipeRead);
        x11SetNonBlocking(g_x11PipeWrite);
    }
}

void cGwsLibraryOs::close()
{
    if (g_x11PipeRead >= 0)
        ::close(g_x11PipeRead);
    if (g_x11PipeWrite >= 0)
        ::close(g_x11PipeWrite);
    g_x11PipeRead = -1;
    g_x11PipeWrite = -1;

    if (g_x11Surfaces != NULL)
        g_x11Surfaces->changeSize(0);

    // A connection that somebody else opened (the cDisplay of the application,
    // a cWnd) may still be in use: leave it open
    if (g_x11OwnsDisplay)
    {
        g_x11OwnsDisplay = false;
        x11CloseDisplay();
    }
}

void cGwsLibraryOs::wakeUp()
{
    // Async-signal and thread safe: one byte, a full pipe is fine
    if (g_x11PipeWrite >= 0)
    {
        char byte = 1;
        ssize_t written = write(g_x11PipeWrite, &byte, 1);
        (void)written;
    }
}

int cGwsLibraryOs::getPollFd()
{
    if (!x11IsDisplayOpen())
        return -1;
    return ConnectionNumber(x11GetDisplay().m_display);
}

int cGwsLibraryOs::getWakeupFd()
{
    return g_x11PipeRead;
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibraryOs: surfaces

void cGwsLibraryOs::createSurface(GwsSurfaceId surface, const cGwsSurfaceParams& params)
{
    cX11Display& d = x11GetDisplay();

    Window transient = None;
    if (params.transientFor != GWS_NO_SURFACE)
    {
        x11Surface* owner = x11FindSurface(params.transientFor);
        if (owner != NULL)
            transient = owner->m_window;
    }

    XSetWindowAttributes attributes;
    attributes.event_mask = ExposureMask | StructureNotifyMask |
                            KeyPressMask | KeyReleaseMask |
                            ButtonPressMask | ButtonReleaseMask |
                            PointerMotionMask | EnterWindowMask | LeaveWindowMask |
                            FocusChangeMask;
    attributes.background_pixel = WhitePixel(d.m_display, d.m_screen);
    Window window = XCreateWindow(d.m_display, d.m_root,
                                  params.x, params.y,
                                  params.width, params.height, 0,
                                  d.m_depth, InputOutput, d.m_visual,
                                  CWEventMask | CWBackPixel, &attributes);
    if (window == None)
        XSTL_THROW(cGwsException, GWS_ERROR_DISPLAY);

    XSetWMProtocols(d.m_display, window, &d.m_wmDeleteWindow, 1);

    XSizeHints hints;
    hints.flags = PPosition | PSize;
    hints.x = params.x;
    hints.y = params.y;
    hints.width = (int)params.width;
    hints.height = (int)params.height;
    if (!(params.flags & GWS_SURFACE_RESIZABLE))
    {
        hints.flags |= PMinSize | PMaxSize;
        hints.min_width = (int)params.width;
        hints.min_height = (int)params.height;
        hints.max_width = (int)params.width;
        hints.max_height = (int)params.height;
    }
    XSetWMNormalHints(d.m_display, window, &hints);

    if (params.flags & GWS_SURFACE_BORDERLESS)
        x11SetBorderless(d.m_display, window);
    if (transient != None)
        XSetTransientForHint(d.m_display, window, transient);
    if (params.title.length() > 0)
        x11StoreName(d.m_display, window, params.title);

    x11Surface entry;
    entry.m_id = surface;
    entry.m_window = window;
    entry.m_x = params.x;
    entry.m_y = params.y;
    entry.m_width = params.width;
    entry.m_height = params.height;
    entry.m_exposeValid = false;
    entry.m_exposeLeft = 0;
    entry.m_exposeTop = 0;
    entry.m_exposeRight = 0;
    entry.m_exposeBottom = 0;
    x11SurfaceTable().append(entry);

    if (params.flags & GWS_SURFACE_VISIBLE)
        XMapWindow(d.m_display, window);
}

void cGwsLibraryOs::destroySurface(GwsSurfaceId surface)
{
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        return;

    XDestroyWindow(x11GetDisplay().m_display, entry->m_window);

    cArray<x11Surface>& table = x11SurfaceTable();
    uint32 index = (uint32)(entry - &table[0]);
    uint32 last = table.getSize() - 1;
    if (index != last)
        table[index] = table[last];
    table.changeSize(last);
}

void cGwsLibraryOs::showSurface(GwsSurfaceId surface, bool show)
{
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        return;
    cX11Display& d = x11GetDisplay();
    if (show)
        XMapWindow(d.m_display, entry->m_window);
    else
        XUnmapWindow(d.m_display, entry->m_window);
}

void cGwsLibraryOs::setSurfaceTitle(GwsSurfaceId surface, const cString& title)
{
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        return;
    x11StoreName(x11GetDisplay().m_display, entry->m_window, title);
}

void cGwsLibraryOs::setSurfaceRect(GwsSurfaceId surface,
                                   int32 x, int32 y, uint32 width, uint32 height)
{
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        return;
    // The table follows the ConfigureNotify of the server
    XMoveResizeWindow(x11GetDisplay().m_display, entry->m_window,
                      x, y, width, height);
}

void cGwsLibraryOs::getSurfaceRect(GwsSurfaceId surface,
                                   int32& x, int32& y, uint32& width, uint32& height)
{
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        return;
    x = entry->m_x;
    y = entry->m_y;
    width = entry->m_width;
    height = entry->m_height;
}

void cGwsLibraryOs::raiseSurface(GwsSurfaceId surface)
{
    x11Surface* entry = x11FindSurface(surface);
    if (entry != NULL)
        XRaiseWindow(x11GetDisplay().m_display, entry->m_window);
}

void cGwsLibraryOs::focusSurface(GwsSurfaceId surface)
{
    x11Surface* entry = x11FindSurface(surface);
    if (entry != NULL)
        XSetInputFocus(x11GetDisplay().m_display, entry->m_window,
                       RevertToParent, CurrentTime);
}

uint64 cGwsLibraryOs::getSurfaceNativeHandle(GwsSurfaceId surface)
{
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        return 0;
    return (uint64)entry->m_window;
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibraryOs: screen and pointer

void cGwsLibraryOs::getScreenSize(uint32& width, uint32& height)
{
    cX11Display& d = x11GetDisplay();
    width = (uint32)XDisplayWidth(d.m_display, d.m_screen);
    height = (uint32)XDisplayHeight(d.m_display, d.m_screen);
}

void cGwsLibraryOs::queryPointer(int32& rootX, int32& rootY,
                                 uint32& buttons, uint32& modifiers)
{
    cX11Display& d = x11GetDisplay();
    Window root = None;
    Window child = None;
    int x = 0;
    int y = 0;
    int winX = 0;
    int winY = 0;
    unsigned int mask = 0;
    rootX = 0;
    rootY = 0;
    buttons = 0;
    modifiers = 0;
    if (XQueryPointer(d.m_display, d.m_root, &root, &child,
                      &x, &y, &winX, &winY, &mask))
    {
        rootX = x;
        rootY = y;
        buttons = x11ButtonBits(mask);
        modifiers = x11ModifierBits(mask);
    }
}
