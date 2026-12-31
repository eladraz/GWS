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
#include "GWS/imageBackend.h"
#include "GWS/keysym.h"
#include <X11/cursorfont.h>

#include <unistd.h>
#include <fcntl.h>

#define GWS_CLIPBOARD_TEXT_MAX_BYTES  (16u * 1024u * 1024u)

// Implemented by the owner side; checks the server's current owner, not just the
// cached SelectionClear state (which is updated only while events are pumped).
bool x11ClipboardVerifyOwner(GwsClipboardSelection selection);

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
    // The cursor set with setSurfaceCursor; None: the default cursor
    Cursor       m_cursor;
};

// Never freed, like the other registries of the backend
static cArray<x11Surface>* g_x11Surfaces = NULL;

// true when open() opened the X connection itself: only then close() closes it
static bool g_x11OwnsDisplay = false;

// The raw state of the cWnd windows while the raw event hook is on: the
// same state as a surface has, with surface id GWS_NO_SURFACE
static cArray<x11Surface>* g_x11RawWindows = NULL;

// The X1 and X2 side buttons (GWS_BUTTON_X1/X2) that are down: X does not carry
// them in the state masks, so they are tracked from their press and release
static uint32 g_x11SideButtons = 0;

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

// The X button numbers of the side buttons (not in Xlib.h)
#define X11_BUTTON_X1  8
#define X11_BUTTON_X2  9

/* The GwsMouseButton of an X button number, GWS_BUTTON_NONE for the others */
static uint32 x11ButtonOf(unsigned int button)
{
    switch (button)
    {
    case Button1:        return GWS_BUTTON_LEFT;
    case Button2:        return GWS_BUTTON_MIDDLE;
    case Button3:        return GWS_BUTTON_RIGHT;
    case X11_BUTTON_X1:  return GWS_BUTTON_X1;
    case X11_BUTTON_X2:  return GWS_BUTTON_X2;
    default:             return GWS_BUTTON_NONE;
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

/*
 * A key press or release: keysym (as XLookupString maps it), keycode, the
 * Windows virtual key, the keypad flag and the text. XLookupString gives only
 * Latin-1 text, so a keysym it gives no text for (Cyrillic, Greek, Hebrew, the
 * Euro sign, Unicode keysyms) takes its character from the keysym table.
 */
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
    event.keycode = key.keycode;
    event.vk = gwsKeysymToVk((uint32)keysym);
    if (gwsKeysymIsKeypad((uint32)keysym))
        event.flags |= GWS_EVENT_KEYPAD;
    if (gwsKeysymIsExtended((uint32)keysym))
        event.flags |= GWS_EVENT_EXTENDED;
    if (!pressed)
        return;

    if (count > 0)
    {
        x11KeyText(buffer, count, event);
        return;
    }
    char utf8[4];
    uint32 length = gwsUtf8Encode(gwsKeysymToUcs((uint32)keysym), utf8);
    for (uint32 i = 0; i < length; i++)
        event.text[i] = utf8[i];
    event.text[length] = 0;
    event.textLength = length;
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

/*
 * Translate one X event of 'surface' into the records it produces (at most two:
 * a ConfigureNotify gives RESIZE and MOVE). 'repeat' is true for the KeyPress
 * of an auto-repeat pair. Updates the surface state (the Expose series, the last
 * size and origin). Returns the number of records written to 'out'.
 */
static uint32 x11TranslateRecords(const XEvent& event, x11Surface* surface,
                                  bool repeat, cGwsEvent* out)
{
    Window window = surface->m_window;

    cGwsEvent rec;
    rec.clear();
    rec.surface = surface->m_id;
    rec.timeMs = cGwsLibrary::nowMs();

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
                return 0;
            surface->m_exposeValid = false;
            rec.type = GWS_EVENT_EXPOSE;
            rec.x = surface->m_exposeLeft;
            rec.y = surface->m_exposeTop;
            rec.width = (uint32)(surface->m_exposeRight - surface->m_exposeLeft);
            rec.height = (uint32)(surface->m_exposeBottom - surface->m_exposeTop);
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
                    return 0;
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

            uint32 count = 0;
            if (resized)
            {
                out[count] = rec;
                out[count].type = GWS_EVENT_RESIZE;
                out[count].width = width;
                out[count].height = height;
                count++;
            }
            if (moved)
            {
                out[count] = rec;
                out[count].type = GWS_EVENT_MOVE;
                out[count].x = rootX;
                out[count].y = rootY;
                count++;
            }
            return count;
        }

    case ButtonPress:
    case ButtonRelease:
        {
            const XButtonEvent& button = event.xbutton;
            bool pressed = (event.type == ButtonPress);
            uint32 buttons = x11ButtonBits(button.state);
            rec.x = button.x;
            rec.y = button.y;
            rec.rootX = button.x_root;
            rec.rootY = button.y_root;
            rec.modifiers = x11ModifierBits(button.state);

            // The wheel: one WHEEL event per press, no button event
            if ((button.button >= Button4) && (button.button <= 7))
            {
                if (!pressed)
                    return 0;
                rec.type = GWS_EVENT_WHEEL;
                rec.buttons = buttons;
                if (button.button == Button4)
                    rec.wheelDelta = GWS_WHEEL_DELTA;
                else if (button.button == Button5)
                    rec.wheelDelta = -GWS_WHEEL_DELTA;
                else if (button.button == 6)
                    rec.wheelHDelta = -GWS_WHEEL_DELTA;
                else
                    rec.wheelHDelta = GWS_WHEEL_DELTA;
                break;
            }

            // Buttons 1 to 3, and the X1 and X2 side buttons (8 and 9)
            uint32 changed = x11ButtonOf(button.button);
            if (changed == GWS_BUTTON_NONE)
                return 0;
            if (pressed)
                g_x11SideButtons |= (changed & (GWS_BUTTON_X1 | GWS_BUTTON_X2));
            else
                g_x11SideButtons &= ~(changed & (GWS_BUTTON_X1 | GWS_BUTTON_X2));
            rec.button = changed;
            if (pressed)
            {
                rec.type = GWS_EVENT_BUTTON_DOWN;
                rec.buttons = buttons | changed;
            }
            else
            {
                rec.type = GWS_EVENT_BUTTON_UP;
                rec.buttons = buttons & ~changed;
            }
        }
        break;

    case MotionNotify:
        rec.type = GWS_EVENT_MOUSE_MOVE;
        rec.x = event.xmotion.x;
        rec.y = event.xmotion.y;
        rec.rootX = event.xmotion.x_root;
        rec.rootY = event.xmotion.y_root;
        rec.buttons = x11ButtonBits(event.xmotion.state);
        rec.modifiers = x11ModifierBits(event.xmotion.state);
        break;

    case EnterNotify:
    case LeaveNotify:
        {
            // Only the crossings of the pointer itself: not a grab, not into a child
            const XCrossingEvent& crossing = event.xcrossing;
            if ((crossing.mode != NotifyNormal) || (crossing.detail == NotifyInferior))
                return 0;
            rec.type = (event.type == EnterNotify) ? GWS_EVENT_ENTER : GWS_EVENT_LEAVE;
            rec.x = crossing.x;
            rec.y = crossing.y;
            rec.rootX = crossing.x_root;
            rec.rootY = crossing.y_root;
            rec.buttons = x11ButtonBits(crossing.state);
            rec.modifiers = x11ModifierBits(crossing.state);
        }
        break;

    case FocusIn:
    case FocusOut:
        {
            const XFocusChangeEvent& focus = event.xfocus;
            if (focus.mode != NotifyNormal)
                return 0;
            switch (focus.detail)
            {
            case NotifyPointer:
            case NotifyPointerRoot:
            case NotifyDetailNone:
            case NotifyVirtual:
            case NotifyNonlinearVirtual:
                return 0;
            default:
                break;
            }
            rec.type = (event.type == FocusIn) ? GWS_EVENT_FOCUS_IN : GWS_EVENT_FOCUS_OUT;
        }
        break;

    case KeyPress:
    case KeyRelease:
        {
            XKeyEvent key = event.xkey;
            x11TranslateKey(key, event.type == KeyPress, rec);
            if (repeat && (event.type == KeyPress))
                rec.flags |= GWS_EVENT_REPEAT;
        }
        break;

    case ClientMessage:
        {
            cX11Display& d = x11GetDisplay();
            if ((event.xclient.message_type != d.m_wmProtocols) ||
                ((Atom)event.xclient.data.l[0] != d.m_wmDeleteWindow))
            {
                return 0;
            }
            // The surface is not destroyed: the application decides
            rec.type = GWS_EVENT_CLOSE;
        }
        break;

    default:
        return 0;
    }

    // The side buttons are part of the button state of the pointer and keys
    switch (rec.type)
    {
    case GWS_EVENT_MOUSE_MOVE:
    case GWS_EVENT_BUTTON_DOWN:
    case GWS_EVENT_BUTTON_UP:
    case GWS_EVENT_KEY_DOWN:
    case GWS_EVENT_KEY_UP:
    case GWS_EVENT_ENTER:
    case GWS_EVENT_LEAVE:
        rec.buttons |= g_x11SideButtons;
        break;
    default:
        break;
    }

    out[0] = rec;
    return 1;
}

bool x11IsSurfaceWindow(Window window)
{
    return x11FindSurfaceByWindow(window) != NULL;
}

bool x11TranslateSurfaceEvent(const XEvent& event, bool repeat)
{
    x11Surface* surface = x11FindSurfaceByWindow(x11EventWindow(event));
    if (surface == NULL)
        return false;

    cGwsEvent records[2];
    uint32 count = x11TranslateRecords(event, surface, repeat, records);
    for (uint32 i = 0; i < count; i++)
        cGwsLibraryOs::queueNative(records[i]);
    return true;
}

/* The raw state of a cWnd window, created on first use from its geometry */
static x11Surface* x11RawState(Window window)
{
    if (g_x11RawWindows == NULL)
        g_x11RawWindows = new cArray<x11Surface>();
    cArray<x11Surface>& table = *g_x11RawWindows;
    for (uint32 i = 0; i < table.getSize(); i++)
    {
        if (table[i].m_window == window)
            return &table[i];
    }

    x11Surface entry;
    entry.m_id = GWS_NO_SURFACE;
    entry.m_window = window;
    entry.m_x = 0;
    entry.m_y = 0;
    entry.m_width = 0;
    entry.m_height = 0;
    entry.m_exposeValid = false;
    entry.m_exposeLeft = 0;
    entry.m_exposeTop = 0;
    entry.m_exposeRight = 0;
    entry.m_exposeBottom = 0;
    entry.m_cursor = None;
    XWindowAttributes attributes;
    cX11Display& d = x11GetDisplay();
    if (XGetWindowAttributes(d.m_display, window, &attributes))
    {
        entry.m_width = (uint32)attributes.width;
        entry.m_height = (uint32)attributes.height;
        int tx = 0;
        int ty = 0;
        Window child = None;
        if (XTranslateCoordinates(d.m_display, window, d.m_root, 0, 0, &tx, &ty, &child))
        {
            entry.m_x = tx;
            entry.m_y = ty;
        }
    }
    table.append(entry);
    return &table[table.getSize() - 1];
}

void x11ForgetRawWindow(Window window)
{
    if (g_x11RawWindows == NULL)
        return;
    cArray<x11Surface>& table = *g_x11RawWindows;
    for (uint32 i = 0; i < table.getSize(); i++)
    {
        if (table[i].m_window == window)
        {
            table[i] = table[table.getSize() - 1];
            table.changeSize(table.getSize() - 1);
            return;
        }
    }
}

uint32 x11TranslateRawEvent(const XEvent& event, bool repeat, cGwsEvent* out)
{
    Window window = x11EventWindow(event);
    if ((window == None) || (x11FindSurfaceByWindow(window) != NULL))
        return 0;
    return x11TranslateRecords(event, x11RawState(window), repeat, out);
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

void cGwsLibraryOs::open(const cString& displayName, bool& shared)
{
    GwsBackendKind kind = GWS_BACKEND_KIND_NATIVE;
    cGwsImageOptions imageOptions;
    cGwsBackendSelect::resolve(displayName, kind, imageOptions);
    if (kind == GWS_BACKEND_KIND_IMAGE)
    {
        cGwsImageBackend::open(imageOptions, shared);
        return;
    }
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
    GWS_IMAGE_FORWARD(close());
    // The selections are given up while the connection is still open
    x11ClipboardClose();
    g_x11SideButtons = 0;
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
    GWS_IMAGE_FORWARD(wakeUp());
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
    GWS_IMAGE_FORWARD(getPollFd());
    if (!x11IsDisplayOpen())
        return -1;
    return ConnectionNumber(x11GetDisplay().m_display);
}

int cGwsLibraryOs::getWakeupFd()
{
    GWS_IMAGE_FORWARD(getWakeupFd());
    return g_x11PipeRead;
}

/////////////////////////////////////////////////////////////////////////////
// Captions: UTF-8 in _NET_WM_NAME, Latin-1 in WM_NAME

/* Append the UTF-8 encoding of a code point */
static void x11AppendUtf8Code(cArray<char>& out, uint32 cp)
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
 * Store the caption of a library surface: _NET_WM_NAME (UTF-8, UTF8_STRING) and
 * WM_NAME (Latin-1; characters past U+00FF become '?'). Neither has a terminating NUL.
 */
static void x11StoreSurfaceTitle(Display* display, Window window, const cString& title)
{
    cArray<char> utf8;
    cArray<char> latin1;
    uint32 length = title.length();
    const character* buffer = title.getBuffer();
    for (uint32 i = 0; (i < length) && (buffer != NULL); i++)
    {
        uint32 cp = (sizeof(character) == 1) ? (uint32)(uint8)buffer[i] : (uint32)buffer[i];
        // Surrogates and values past U+10FFFF are not characters
        if ((cp > 0x10FFFF) || ((cp >= 0xD800) && (cp < 0xE000)))
            cp = 0xFFFD;
        x11AppendUtf8Code(utf8, cp);
        latin1.append((cp < 0x100) ? (char)cp : '?');
    }

    Atom netName = XInternAtom(display, "_NET_WM_NAME", False);
    Atom utf8Type = XInternAtom(display, "UTF8_STRING", False);
    XChangeProperty(display, window, netName, utf8Type, 8, PropModeReplace,
                    (const unsigned char*)utf8.getBuffer(), (int)utf8.getSize());
    XChangeProperty(display, window, XA_WM_NAME, XA_STRING, 8, PropModeReplace,
                    (const unsigned char*)latin1.getBuffer(), (int)latin1.getSize());
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibraryOs: surfaces

void cGwsLibraryOs::createSurface(GwsSurfaceId surface, const cGwsSurfaceParams& params)
{
    GWS_IMAGE_FORWARD(createSurface(surface, params));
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
    // A popup bypasses the window manager (menus, combobox lists, tooltips)
    attributes.override_redirect = (params.flags & GWS_SURFACE_POPUP) ? True : False;
    Window window = XCreateWindow(d.m_display, d.m_root,
                                  params.x, params.y,
                                  params.width, params.height, 0,
                                  d.m_depth, InputOutput, d.m_visual,
                                  CWEventMask | CWBackPixel | CWOverrideRedirect, &attributes);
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
        x11StoreSurfaceTitle(d.m_display, window, params.title);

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
    entry.m_cursor = None;
    x11SurfaceTable().append(entry);

    if (params.flags & GWS_SURFACE_VISIBLE)
        XMapWindow(d.m_display, window);
}

void cGwsLibraryOs::destroySurface(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(destroySurface(surface));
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
    GWS_IMAGE_FORWARD(showSurface(surface, show));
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
    GWS_IMAGE_FORWARD(setSurfaceTitle(surface, title));
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        return;
    cX11Display& d = x11GetDisplay();
    x11StoreSurfaceTitle(d.m_display, entry->m_window, title);
    XFlush(d.m_display);
}

void cGwsLibraryOs::setSurfaceRect(GwsSurfaceId surface,
                                   int32 x, int32 y, uint32 width, uint32 height)
{
    GWS_IMAGE_FORWARD(setSurfaceRect(surface, x, y, width, height));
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
    GWS_IMAGE_FORWARD(getSurfaceRect(surface, x, y, width, height));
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
    GWS_IMAGE_FORWARD(raiseSurface(surface));
    x11Surface* entry = x11FindSurface(surface);
    if (entry != NULL)
        XRaiseWindow(x11GetDisplay().m_display, entry->m_window);
}

void cGwsLibraryOs::lowerSurface(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(lowerSurface(surface));
    x11Surface* entry = x11FindSurface(surface);
    if (entry != NULL)
        XLowerWindow(x11GetDisplay().m_display, entry->m_window);
}

void cGwsLibraryOs::setSurfaceTransientFor(GwsSurfaceId surface, GwsSurfaceId owner)
{
    GWS_IMAGE_FORWARD(setSurfaceTransientFor(surface, owner));
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        return;
    cX11Display& d = x11GetDisplay();
    if (owner == GWS_NO_SURFACE)
    {
        XDeleteProperty(d.m_display, entry->m_window, XA_WM_TRANSIENT_FOR);
    }
    else
    {
        x11Surface* ownerEntry = x11FindSurface(owner);
        if (ownerEntry == NULL)
            XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
        XSetTransientForHint(d.m_display, entry->m_window, ownerEntry->m_window);
    }
    XFlush(d.m_display);
}

bool cGwsLibraryOs::grabInput(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(grabInput(surface));
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    cX11Display& d = x11GetDisplay();
    // owner_events: the events of this connection's own windows keep going to them;
    // the events outside all of them (a click outside the menu) are reported to the
    // surface, with coordinates relative to it
    int pointer = XGrabPointer(d.m_display, entry->m_window, True,
                               ButtonPressMask | ButtonReleaseMask | PointerMotionMask |
                               EnterWindowMask | LeaveWindowMask,
                               GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
    if (pointer != GrabSuccess)
    {
        XFlush(d.m_display);
        return false;
    }
    int keyboard = XGrabKeyboard(d.m_display, entry->m_window, True,
                                 GrabModeAsync, GrabModeAsync, CurrentTime);
    if (keyboard != GrabSuccess)
    {
        XUngrabPointer(d.m_display, CurrentTime);
        XFlush(d.m_display);
        return false;
    }
    XFlush(d.m_display);
    return true;
}

void cGwsLibraryOs::ungrabInput()
{
    GWS_IMAGE_FORWARD(ungrabInput());
    cX11Display& d = x11GetDisplay();
    XUngrabPointer(d.m_display, CurrentTime);
    XUngrabKeyboard(d.m_display, CurrentTime);
    XFlush(d.m_display);
}

void cGwsLibraryOs::focusSurface(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(focusSurface(surface));
    x11Surface* entry = x11FindSurface(surface);
    if (entry != NULL)
        XSetInputFocus(x11GetDisplay().m_display, entry->m_window,
                       RevertToParent, CurrentTime);
}

uint64 cGwsLibraryOs::getSurfaceNativeHandle(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(getSurfaceNativeHandle(surface));
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        return 0;
    return (uint64)entry->m_window;
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibraryOs: screen and pointer

void cGwsLibraryOs::getScreenSize(uint32& width, uint32& height)
{
    GWS_IMAGE_FORWARD(getScreenSize(width, height));
    cX11Display& d = x11GetDisplay();
    width = (uint32)XDisplayWidth(d.m_display, d.m_screen);
    height = (uint32)XDisplayHeight(d.m_display, d.m_screen);
}

void cGwsLibraryOs::queryPointer(int32& rootX, int32& rootY,
                                 uint32& buttons, uint32& modifiers)
{
    GWS_IMAGE_FORWARD(queryPointer(rootX, rootY, buttons, modifiers));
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

/////////////////////////////////////////////////////////////////////////////
// cGwsLibraryOs: image presentation, size limits and icon

void cGwsLibraryOs::putSurfacePixels(GwsSurfaceId surface, const uint8* bits, uint32 bytesPerLine,
                                     int32 x, int32 y, uint32 width, uint32 height)
{
    GWS_IMAGE_FORWARD(putSurfacePixels(surface, bits, bytesPerLine, x, y, width, height));
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    cX11Display& d = x11GetDisplay();
    // The pixels are 0x00RRGGBB dwords in little endian memory: a 24 or 32 bit
    // ZPixmap on a little endian server only
    if (((d.m_depth != 24) && (d.m_depth != 32)) ||
        (ImageByteOrder(d.m_display) != LSBFirst))
    {
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
    }

    // XPutImage copies the request synchronously: the caller's memory is only
    // read during this call. XCreateImage does not copy, and the image must not
    // free the caller's pixels when it is destroyed.
    XImage* image = XCreateImage(d.m_display, d.m_visual, (unsigned int)d.m_depth,
                                 ZPixmap, 0, (char*)bits, width, height, 32,
                                 (int)bytesPerLine);
    if (image == NULL)
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
    // The pixels are sent as they are: the visual must be BGRX (0x00RRGGBB dwords)
    // and the server must store the depth in 32 bits per pixel
    if ((image->bits_per_pixel != 32) || (image->byte_order != LSBFirst) ||
        (image->red_mask != 0x00FF0000UL) || (image->green_mask != 0x0000FF00UL) ||
        (image->blue_mask != 0x000000FFUL))
    {
        image->data = NULL;
        XDestroyImage(image);
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
    }
    GC gc = XCreateGC(d.m_display, entry->m_window, 0, NULL);
    XPutImage(d.m_display, entry->m_window, gc, image, 0, 0, x, y, width, height);
    XFreeGC(d.m_display, gc);
    image->data = NULL;
    XDestroyImage(image);
    XFlush(d.m_display);
}

void cGwsLibraryOs::setSurfaceSizeLimits(GwsSurfaceId surface,
                                         uint32 minWidth, uint32 minHeight,
                                         uint32 maxWidth, uint32 maxHeight)
{
    GWS_IMAGE_FORWARD(setSurfaceSizeLimits(surface, minWidth, minHeight, maxWidth, maxHeight));
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        return;
    cX11Display& d = x11GetDisplay();

    // Keep the position and size hints, replace only the limits
    XSizeHints hints;
    long supplied = 0;
    if (!XGetWMNormalHints(d.m_display, entry->m_window, &hints, &supplied))
        hints.flags = 0;
    hints.flags &= ~(PMinSize | PMaxSize);
    if ((minWidth > 0) || (minHeight > 0))
    {
        hints.flags |= PMinSize;
        hints.min_width = (int)minWidth;
        hints.min_height = (int)minHeight;
    }
    // A missing maximum is stored as a value no screen reaches
    if ((maxWidth > 0) || (maxHeight > 0))
    {
        hints.flags |= PMaxSize;
        hints.max_width = (maxWidth > 0) ? (int)maxWidth : 32767;
        hints.max_height = (maxHeight > 0) ? (int)maxHeight : 32767;
    }
    XSetWMNormalHints(d.m_display, entry->m_window, &hints);
    XFlush(d.m_display);
}

void cGwsLibraryOs::setSurfaceIcon(GwsSurfaceId surface, const uint32* argb,
                                   uint32 width, uint32 height)
{
    GWS_IMAGE_FORWARD(setSurfaceIcon(surface, argb, width, height));
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    cX11Display& d = x11GetDisplay();

    // _NET_WM_ICON: CARDINAL data, width, height, then width*height ARGB values
    // (each one a 32 bit item, which Xlib passes as a long)
    uint32 count = width * height;
    cArray<long> data;
    data.changeSize(count + 2);
    data[0] = (long)width;
    data[1] = (long)height;
    for (uint32 i = 0; i < count; i++)
        data[i + 2] = (long)(uint32)argb[i];

    Atom iconAtom = XInternAtom(d.m_display, "_NET_WM_ICON", False);
    XChangeProperty(d.m_display, entry->m_window, iconAtom, XA_CARDINAL, 32,
                    PropModeReplace, (const unsigned char*)data.getBuffer(),
                    (int)(count + 2));
    XFlush(d.m_display);
}

/////////////////////////////////////////////////////////////////////////////
// Cursors. Standard cursors are glyphs of the X11 core cursor font; custom cursors are
// 2 colour pixmap cursors (black and white) made from cGwsCursorBits.

GwsCursor cGwsLibraryOs::createStandardCursor(GwsStandardCursor kind)
{
    GWS_IMAGE_FORWARD(createStandardCursor(kind));
    // Approximations where the core font has no glyph: NO is XC_X_cursor, APPSTARTING is XC_watch
    unsigned int glyph = 0;
    switch (kind)
    {
    case GWS_CURSOR_ARROW:       glyph = XC_left_ptr; break;
    case GWS_CURSOR_IBEAM:       glyph = XC_xterm; break;
    case GWS_CURSOR_WAIT:        glyph = XC_watch; break;
    case GWS_CURSOR_CROSS:       glyph = XC_crosshair; break;
    case GWS_CURSOR_UPARROW:     glyph = XC_center_ptr; break;
    case GWS_CURSOR_SIZENWSE:    glyph = XC_bottom_right_corner; break;
    case GWS_CURSOR_SIZENESW:    glyph = XC_bottom_left_corner; break;
    case GWS_CURSOR_SIZEWE:      glyph = XC_sb_h_double_arrow; break;
    case GWS_CURSOR_SIZENS:      glyph = XC_sb_v_double_arrow; break;
    case GWS_CURSOR_SIZEALL:     glyph = XC_fleur; break;
    case GWS_CURSOR_NO:          glyph = XC_X_cursor; break;
    case GWS_CURSOR_HAND:        glyph = XC_hand2; break;
    case GWS_CURSOR_APPSTARTING: glyph = XC_watch; break;
    case GWS_CURSOR_HELP:        glyph = XC_question_arrow; break;
    default:
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
    }
    cX11Display& d = x11GetDisplay();
    Cursor cursor = XCreateFontCursor(d.m_display, glyph);
    if (cursor == None)
        XSTL_THROW(cGwsException, GWS_ERROR_DISPLAY);
    return (GwsCursor)cursor;
}

GwsCursor cGwsLibraryOs::createCursorFromBits(const cGwsCursorBits& bits)
{
    GWS_IMAGE_FORWARD(createCursorFromBits(bits));
    cX11Display& d = x11GetDisplay();

    // The server limits the cursor size (32x32 is always accepted, larger ones may not be)
    unsigned int bestWidth = 0;
    unsigned int bestHeight = 0;
    XQueryBestCursor(d.m_display, d.m_root, bits.width, bits.height, &bestWidth, &bestHeight);
    if ((bits.width > bestWidth) || (bits.height > bestHeight))
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);

    // XCreateBitmapFromData reads the rows LSB first, which is the layout of cGwsCursorBits
    Pixmap source = XCreateBitmapFromData(d.m_display, d.m_root,
                                          (const char*)bits.source.getBuffer(),
                                          bits.width, bits.height);
    Pixmap mask = XCreateBitmapFromData(d.m_display, d.m_root,
                                        (const char*)bits.mask.getBuffer(),
                                        bits.width, bits.height);
    if ((source == None) || (mask == None))
    {
        if (source != None)
            XFreePixmap(d.m_display, source);
        if (mask != None)
            XFreePixmap(d.m_display, mask);
        XSTL_THROW(cGwsException, GWS_ERROR_DISPLAY);
    }

    // Source bit 1 is the foreground (white), bit 0 the background (black)
    XColor white;
    XColor black;
    white.pixel = 0;
    black.pixel = 0;
    black.red = black.green = black.blue = 0;
    white.red = white.green = white.blue = 0xFFFF;
    white.flags = DoRed | DoGreen | DoBlue;
    black.flags = DoRed | DoGreen | DoBlue;
    Cursor cursor = XCreatePixmapCursor(d.m_display, source, mask, &white, &black,
                                        bits.hotX, bits.hotY);
    XFreePixmap(d.m_display, source);
    XFreePixmap(d.m_display, mask);
    if (cursor == None)
        XSTL_THROW(cGwsException, GWS_ERROR_DISPLAY);
    return (GwsCursor)cursor;
}

void cGwsLibraryOs::destroyCursor(GwsCursor cursor)
{
    GWS_IMAGE_FORWARD(destroyCursor(cursor));
    cX11Display& d = x11GetDisplay();
    // A window that shows the cursor goes back to its default one (the server does the same)
    if (g_x11Surfaces != NULL)
    {
        cArray<x11Surface>& table = *g_x11Surfaces;
        for (uint32 i = 0; i < table.getSize(); i++)
        {
            if (table[i].m_cursor == (Cursor)cursor)
            {
                XUndefineCursor(d.m_display, table[i].m_window);
                table[i].m_cursor = None;
            }
        }
    }
    XFreeCursor(d.m_display, (Cursor)cursor);
    XFlush(d.m_display);
}

void cGwsLibraryOs::setSurfaceCursor(GwsSurfaceId surface, GwsCursor cursor)
{
    GWS_IMAGE_FORWARD(setSurfaceCursor(surface, cursor));
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    cX11Display& d = x11GetDisplay();
    if (cursor == GWS_NO_CURSOR)
        XUndefineCursor(d.m_display, entry->m_window);
    else
        XDefineCursor(d.m_display, entry->m_window, (Cursor)cursor);
    entry->m_cursor = (Cursor)cursor;
    XFlush(d.m_display);
}

GwsCursor cGwsLibraryOs::getSurfaceCursor(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(getSurfaceCursor(surface));
    x11Surface* entry = x11FindSurface(surface);
    if (entry == NULL)
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    return (GwsCursor)entry->m_cursor;
}

static bool x11ClipboardIsUtf8(const cArray<uint8>& bytes)
{
    uint32 i = 0;
    while (i < bytes.getSize())
    {
        uint8 first = bytes[i++];
        if ((first > 0) && (first <= 0x7F))
            continue;

        uint32 value = 0;
        uint32 minimum = 0;
        uint32 continuation = 0;
        if ((first >= 0xC2) && (first <= 0xDF))
        {
            value = first & 0x1F;
            minimum = 0x80;
            continuation = 1;
        }
        else if ((first >= 0xE0) && (first <= 0xEF))
        {
            value = first & 0x0F;
            minimum = 0x800;
            continuation = 2;
        }
        else if ((first >= 0xF0) && (first <= 0xF4))
        {
            value = first & 0x07;
            minimum = 0x10000;
            continuation = 3;
        }
        else
            return false;

        if (continuation > bytes.getSize() - i)
            return false;
        for (uint32 j = 0; j < continuation; j++)
        {
            uint8 next = bytes[i++];
            if ((next & 0xC0) != 0x80)
                return false;
            value = (value << 6) | (next & 0x3F);
        }
        if ((value < minimum) || (value > 0x10FFFF) ||
            ((value >= 0xD800) && (value <= 0xDFFF)))
            return false;
    }
    return true;
}

bool cGwsLibrary::setClipboardText(const cArray<uint8>& bytes)
{
    if (!cGwsLibrary::isInitialized() || (bytes.getSize() > GWS_CLIPBOARD_TEXT_MAX_BYTES))
        return false;
    if (!x11ClipboardIsUtf8(bytes))
        return false;

    cArray<cGwsClipboardItem> items;
    items.append(cGwsClipboardItem(cString(GWS_CLIPBOARD_UTF8), bytes));
    cGwsLibrary::setClipboardData(GWS_SELECTION_CLIPBOARD, items);
    if (cGwsImageBackend::isActive())
        return cGwsLibrary::ownsClipboard(GWS_SELECTION_CLIPBOARD);
    return x11ClipboardVerifyOwner(GWS_SELECTION_CLIPBOARD);
}

bool cGwsLibrary::getClipboardText(cArray<uint8>& bytes)
{
    bytes.changeSize(0);
    if (!cGwsLibrary::isInitialized())
        return false;

    cGwsClipboardReply reply;
    if (cGwsLibrary::getClipboardData(GWS_SELECTION_CLIPBOARD, cString(GWS_CLIPBOARD_UTF8),
                                      reply, 10000) && reply.ok &&
        (reply.bytes.getSize() <= GWS_CLIPBOARD_TEXT_MAX_BYTES) && x11ClipboardIsUtf8(reply.bytes))
    {
        bytes = reply.bytes;
        return true;
    }

    // Some clients publish the UTF-8 MIME target without the X11 UTF8_STRING alias.
    if (cGwsLibrary::getClipboardData(GWS_SELECTION_CLIPBOARD,
                                      cString("text/plain;charset=utf-8"), reply, 10000) &&
        reply.ok && (reply.bytes.getSize() <= GWS_CLIPBOARD_TEXT_MAX_BYTES) &&
        x11ClipboardIsUtf8(reply.bytes))
    {
        bytes = reply.bytes;
        return true;
    }

    // Older X11 clients may publish only STRING (Latin-1). Convert it to UTF-8
    // without assuming that the external owner uses the UTF8_STRING target.
    if (!cGwsLibrary::getClipboardData(GWS_SELECTION_CLIPBOARD, cString(GWS_CLIPBOARD_STRING),
                                       reply, 10000) || !reply.ok ||
        (reply.bytes.getSize() > GWS_CLIPBOARD_TEXT_MAX_BYTES))
        return false;
    for (uint32 i = 0; i < reply.bytes.getSize(); i++)
    {
        if (reply.bytes[i] == 0)
        {
            bytes.changeSize(0);
            return false;
        }
        char encoded[4];
        uint32 count = gwsUtf8Encode((uint32)reply.bytes[i], encoded);
        if (bytes.getSize() > GWS_CLIPBOARD_TEXT_MAX_BYTES - count)
        {
            bytes.changeSize(0);
            return false;
        }
        for (uint32 j = 0; j < count; j++)
            bytes.append((uint8)encoded[j]);
    }
    return true;
}
