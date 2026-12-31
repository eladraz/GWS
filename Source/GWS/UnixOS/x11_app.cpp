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
 * x11_app.cpp
 *
 * X11 application loop: the counterpart of mac_app.mm (and of WinMain in the
 * Windows backend). It opens the display, creates the skin, calls
 * initInstance() and runs the X event loop until the main window is closed
 * or the application is stopped. Also translates the X events into the cWnd
 * callbacks (the same mapping as mac_wnd.mm and app_win_os_msg.cpp).
 *
 * Environment:
 *   GWS_AUTO_QUIT_MS - if set to a positive number, the application quits
 *                      cleanly after that many milliseconds of running.
 *   GWS_SCREENSHOT   - if set together with GWS_AUTO_QUIT_MS, the content of
 *                      every visible top-level window is saved into this file
 *                      right before the automatic quit. The windows are
 *                      stacked vertically. The file is a 24 bpp BMP.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/UnixOS/x11Internal.h"
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/data/utf16.h"
#include "xStl/except/trace.h"
#include "xStl/except/exception.h"
#include "xStl/stream/fileStream.h"
#include "GWS/application.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/imageBackend.h"
#include "GWS/wnd.h"
#include "GWS/keycode.h"
#include "Vision/image/image.h"
#include "Vision/image/imageBmp.h"

#include <stdlib.h>
#include <sys/select.h>

/* The global and only application object (application.cpp) */
extern cApplication* g_gwsMain;

// Set by x11StopApplication, the event loop ends after the current event
static bool g_x11Quit = false;

// The window which is under the pointer (XID, resolved on use)
static Window g_x11OverWindow = None;

// The last button press, for the double-click detection
static bool g_x11PressValid = false;
static Window g_x11PressWindow = None;
static Time g_x11PressTime = 0;
static int g_x11PressX = 0;
static int g_x11PressY = 0;

// Xdnd supports one active pointer drag in this connection. Keep XIDs rather
// than cX11Window pointers here: callbacks can destroy their target window.
struct x11DndState
{
    Window target;
    Window source;
    Window requestor;
    uint version;
    bool hasUriList;
    bool positionAccepted;
    bool transferPending;
    bool incremental;
    Atom uriList;
    Atom selection;
    Atom property;
    Atom incr;
    Time time;
    uint64 due;
    cArray<uint8> bytes;

    x11DndState() : target(None), source(None), requestor(None), version(0),
                    hasUriList(false),
                    positionAccepted(false), transferPending(false),
                    incremental(false), uriList(None), selection(None),
                    property(None), incr(None), time(CurrentTime), due(0)
    {
    }
};

static x11DndState& x11GetDndState()
{
    // Like the window registry, this state can be used by late static
    // destructors after ordinary function-local statics would be destroyed.
    static x11DndState* state = new x11DndState();
    return *state;
}

/////////////////////////////////////////////////////////////////////////////
// Helpers

/*
 * Run 'body' and report any GWS exception instead of letting it unwind
 * through the X event loop (same as macGuard in mac_wnd.mm).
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

/*
 * The live window of an X window id, or NULL when it is not a GWS window or
 * its cWnd was closed. The callbacks are dispatched only to these windows.
 */
static cX11Window* x11EventWindow(Window xwin)
{
    cX11Window* w = x11FindWindow(xwin);
    if ((w == NULL) || (w->m_object == NULL))
        return NULL;
    return w;
}

/*
 * Convert the X modifier state into the cWnd flags (mac macMouseFlags). Alt is
 * Mod1 and the Windows key is Mod4.
 */
static uint32 x11MouseFlags(unsigned int state)
{
    uint32 flags = 0;
    if (state & ControlMask)
        flags |= cWnd::ControlDown;
    if (state & ShiftMask)
        flags |= cWnd::ShiftDown;
    if (state & Mod1Mask)
        flags |= cWnd::AltDown;
    if (state & Mod4Mask)
        flags |= cWnd::WinDown;
    return flags;
}

/*
 * The keyboard modifiers kept by the window (mac macKeyFlags) and the Alt and
 * Windows keys of the state of the key event (before the key)
 */
static uint32 x11KeyFlags(const H_EXTRA_DATA& extra, unsigned int state)
{
    uint32 flags = 0;
    if (extra.m_isControlDown)
        flags |= cWnd::ControlDown;
    if (extra.m_isShiftDown)
        flags |= cWnd::ShiftDown;
    if (extra.m_isAltDown)
        flags |= cWnd::AltDown;
    if (state & Mod4Mask)
        flags |= cWnd::WinDown;
    return flags;
}

/*
 * Dispatch a character (or special key) to the window 'xwin'. The window is
 * looked up again, since the previous callback may have destroyed it.
 */
static void x11DispatchChar(Window xwin, uint32 flags, gchar key)
{
    cX11Window* w = x11EventWindow(xwin);
    if (w == NULL)
        return;
    cWnd* object = w->m_object;
    x11Guard([=] { object->onChar(flags, key); });
}

/*
 * Map the keys which Win32 reports through WM_KEYDOWN (and not WM_CHAR) to
 * GWS codes, same set as macSpecialKey in mac_wnd.mm. Other keys are
 * translated from their characters.
 */
static bool x11SpecialKey(KeySym keysym, gchar& key)
{
    switch (keysym)
    {
    case XK_Left:
    case XK_KP_Left:       key = GWS_VK_LEFT;     return true;
    case XK_Right:
    case XK_KP_Right:      key = GWS_VK_RIGHT;    return true;
    case XK_Down:
    case XK_KP_Down:       key = GWS_VK_DOWN;     return true;
    case XK_Up:
    case XK_KP_Up:         key = GWS_VK_UP;       return true;
    case XK_Delete:
    case XK_KP_Delete:     key = GWS_VK_DELETE;   return true;
    case XK_Home:
    case XK_KP_Home:       key = GWS_VK_HOME;     return true;
    case XK_End:
    case XK_KP_End:        key = GWS_VK_END;      return true;
    case XK_Page_Up:
    case XK_KP_Page_Up:    key = GWS_VK_PAGEUP;   return true;
    case XK_Page_Down:
    case XK_KP_Page_Down:  key = GWS_VK_PAGEDOWN; return true;
    case XK_F11:           key = GWS_VK_F11;      return true;
    case XK_BackSpace:     key = GWS_VK_BACK;     return true;
    case XK_Return:
    case XK_KP_Enter:      key = GWS_VK_RETURN;   return true;
    case XK_Tab:
    case XK_ISO_Left_Tab:  key = GWS_VK_TAB;      return true;
    case XK_Escape:        key = GWS_VK_ESCAPE;   return true;
    default:               return false;
    }
}

enum x11ModifierKind
{
    x11ModifierShift,
    x11ModifierControl,
    x11ModifierAlt
};

/*
 * The modifier keys are reported as key presses with their own codes, like
 * WM_KEYDOWN of VK_SHIFT / VK_CONTROL / VK_MENU on Win32.
 */
static bool x11ModifierKey(KeySym keysym, x11ModifierKind& kind, gchar& code)
{
    switch (keysym)
    {
    case XK_Shift_L:
    case XK_Shift_R:
        kind = x11ModifierShift;
        code = GWS_VK_SHIFT;
        return true;
    case XK_Control_L:
    case XK_Control_R:
        kind = x11ModifierControl;
        code = GWS_VK_CONTROL;
        return true;
    case XK_Alt_L:
    case XK_Alt_R:
        kind = x11ModifierAlt;
        code = GWS_VK_ALT;
        return true;
    default:
        return false;
    }
}

/////////////////////////////////////////////////////////////////////////////
// Native Xdnd (text/uri-list only)

#define X11_DND_MAX_BYTES (1024u * 1024u)
#define X11_DND_MAX_TYPES 256L

static Atom x11DndAtom(Display* display, const char* name)
{
    return XInternAtom(display, name, False);
}

static void x11DndSendFinished(Display* display, Window target, Window source,
                               uint version, bool success);

static void x11DndReset()
{
    x11DndState& state = x11GetDndState();
    if (state.requestor != None)
    {
        cX11Display& d = x11GetDisplay();
        XDeleteProperty(d.m_display, state.requestor, state.property);
        XDestroyWindow(d.m_display, state.requestor);
    }
    state.target = None;
    state.source = None;
    state.requestor = None;
    state.version = 0;
    state.hasUriList = false;
    state.positionAccepted = false;
    state.transferPending = false;
    state.incremental = false;
    state.time = CurrentTime;
    state.due = 0;
    state.bytes.changeSize(0);
}

static void x11DndAbort()
{
    x11DndState& state = x11GetDndState();
    if (state.transferPending)
    {
        cX11Display& d = x11GetDisplay();
        x11DndSendFinished(d.m_display, state.target, state.source,
                           state.version, false);
    }
    x11DndReset();
}

static bool x11DndSendMessage(Display* display, Window destination,
                              Atom messageType, long d0, long d1, long d2,
                              long d3, long d4)
{
    if (destination == None)
        return false;
    XEvent event;
    event.xclient.type = ClientMessage;
    event.xclient.serial = 0;
    event.xclient.send_event = True;
    event.xclient.display = display;
    event.xclient.window = destination;
    event.xclient.message_type = messageType;
    event.xclient.format = 32;
    event.xclient.data.l[0] = d0;
    event.xclient.data.l[1] = d1;
    event.xclient.data.l[2] = d2;
    event.xclient.data.l[3] = d3;
    event.xclient.data.l[4] = d4;
    bool sent = XSendEvent(display, destination, False, NoEventMask, &event) != 0;
    XFlush(display);
    return sent;
}

static void x11DndSendStatus(Display* display, Window target, Window source,
                             bool accepted)
{
    Atom status = x11DndAtom(display, "XdndStatus");
    Atom copy = x11DndAtom(display, "XdndActionCopy");
    x11DndSendMessage(display, source, status, (long)target,
                      accepted ? 1 : 0, 0, 0,
                      accepted ? (long)copy : (long)None);
}

static void x11DndSendFinished(Display* display, Window target, Window source,
                               uint version, bool success)
{
    Atom finished = x11DndAtom(display, "XdndFinished");
    Atom copy = x11DndAtom(display, "XdndActionCopy");
    bool hasResult = version >= 5;
    x11DndSendMessage(display, source, finished, (long)target,
                      (hasResult && success) ? 1 : 0,
                      (hasResult && success) ? (long)copy : (long)None, 0, 0);
}

static bool x11DndAlpha(uint8 c)
{
    return ((c >= 'A') && (c <= 'Z')) || ((c >= 'a') && (c <= 'z'));
}

static int x11DndHex(uint8 c)
{
    if ((c >= '0') && (c <= '9')) return c - '0';
    if ((c >= 'a') && (c <= 'f')) return c - 'a' + 10;
    if ((c >= 'A') && (c <= 'F')) return c - 'A' + 10;
    return -1;
}

static bool x11DndUri(const uint8* uri, uint length)
{
    uint colon = 0;
    while ((colon < length) && (uri[colon] != ':'))
    {
        uint8 c = uri[colon];
        if (!((colon == 0) ? x11DndAlpha(c) :
              (x11DndAlpha(c) || ((c >= '0') && (c <= '9')) ||
               (c == '+') || (c == '-') || (c == '.'))))
            return false;
        colon++;
    }
    if ((colon == 0) || (colon >= length) || (colon + 1 == length))
        return false;

    for (uint i = colon + 1; i < length; i++)
    {
        uint8 c = uri[i];
        if (c == '%')
        {
            if (i + 2 >= length)
                return false;
            int hi = x11DndHex(uri[i + 1]);
            int lo = x11DndHex(uri[i + 2]);
            if ((hi < 0) || (lo < 0))
                return false;
            uint8 decoded = (uint8)((hi << 4) | lo);
            if ((decoded < 0x20) || (decoded == 0x7F) ||
                ((decoded == 0xC2) && (i + 5 < length) &&
                 (uri[i + 3] == '%') &&
                 ((x11DndHex(uri[i + 4]) == 8) ||
                  (x11DndHex(uri[i + 4]) == 9)) &&
                 (x11DndHex(uri[i + 5]) >= 0)))
                return false;
            i += 2;
        }
        else if (c >= 0x80)
        {
            continue; // UTF-8 was validated for the complete property.
        }
        else if (!(x11DndAlpha(c) || ((c >= '0') && (c <= '9')) ||
                   (c == '-') || (c == '.') || (c == '_') || (c == '~') ||
                   (c == ':') || (c == '/') || (c == '?') || (c == '#') ||
                   (c == '[') || (c == ']') || (c == '@') || (c == '!') ||
                   (c == '$') || (c == '&') || (c == '\'') || (c == '(') ||
                   (c == ')') || (c == '*') || (c == '+') || (c == ',') ||
                   (c == ';') || (c == '=')))
        {
            return false;
        }
    }
    return true;
}

/* Filter URI-list comments and blank lines, then decode each URI from UTF-8. */
static bool x11DndMakeUriList(const cArray<uint8>& bytes, cString& result)
{
    if (bytes.getSize() > X11_DND_MAX_BYTES)
        return false;

    bool invalidUtf8 = false;
    cString16 validated = cString16::fromUtf8((const char*)bytes.getBuffer(),
                                               bytes.getSize(), &invalidUtf8);
    if (invalidUtf8)
        return false;
    for (uint j = 0; j < bytes.getSize(); j++)
    {
        if ((bytes[j] == '\r') &&
            ((j + 1 >= bytes.getSize()) || (bytes[j + 1] != '\n')))
            return false;
    }
    for (uint j = 0; j < validated.length(); j++)
    {
        uint32 cp = validated[j];
        if ((cp < 0x20 && cp != '\r' && cp != '\n') ||
            (cp >= 0x7F && cp <= 0x9F))
            return false;
    }

    cArray<uint8> lines;
    uint i = 0;
    uint uriCount = 0;
    while (i < bytes.getSize())
    {
        uint start = i;
        while ((i < bytes.getSize()) && (bytes[i] != '\n'))
            i++;
        uint end = i;
        if ((end > start) && (bytes[end - 1] == '\r'))
            end--;
        if ((end > start) && (bytes[start] != '#'))
        {
            if (!x11DndUri(bytes.getBuffer() + start, end - start))
                return false;
            for (uint j = start; j < end; j++)
                lines.append(bytes[j]);
            lines.append((uint8)'\n');
            uriCount++;
        }
        if (i < bytes.getSize())
            i++;
    }
    if (uriCount == 0)
        return false;

    cString16 decoded = cString16::fromUtf8((const char*)lines.getBuffer(),
                                             lines.getSize());
    cArray<character> native;
    for (uint j = 0; j < decoded.length(); j++)
    {
        uint32 cp = decoded[j];
        if ((cp >= 0xD800) && (cp <= 0xDBFF) && (j + 1 < decoded.length()))
        {
            uint32 low = decoded[j + 1];
            if ((low >= 0xDC00) && (low <= 0xDFFF))
            {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                j++;
            }
        }
        if (sizeof(character) == 2)
        {
            if (cp > 0xFFFF)
            {
                cp -= 0x10000;
                native.append((character)(0xD800 + (cp >> 10)));
                native.append((character)(0xDC00 + (cp & 0x3FF)));
            }
            else
            {
                native.append((character)cp);
            }
        }
        else
        {
            native.append((character)cp);
        }
    }
    native.append((character)0);
    result = cString(native.getBuffer());
    return true;
}

static void x11DndComplete(bool gotData)
{
    x11DndState& state = x11GetDndState();
    Window target = state.target;
    Window source = state.source;
    uint version = state.version;
    cString uriList;
    bool valid = gotData && x11DndMakeUriList(state.bytes, uriList);
    x11DndReset();

    bool success = false;
    cX11Window* w = x11EventWindow(target);
    if (valid && (w != NULL) && w->m_acceptDrops)
    {
        cWnd* object = w->m_object;
        x11Guard([&] { success = object->onDrop(uriList); });
    }

    cX11Display& d = x11GetDisplay();
    x11DndSendFinished(d.m_display, target, source, version, success);
}

/* Get a bounded property value for XdndSelection or one INCR chunk. */
static bool x11DndReadDataProperty(Display* display, Window target,
                                   Atom property, bool deleteProperty,
                                   Atom& type, int& format,
                                   unsigned long& items,
                                   unsigned long& bytesAfter,
                                   unsigned char*& data)
{
    data = NULL;
    type = None;
    format = 0;
    items = 0;
    bytesAfter = 0;
    long units = (long)((X11_DND_MAX_BYTES + 3u) / 4u) + 1;
    int status = XGetWindowProperty(display, target, property, 0, units,
                                    deleteProperty ? True : False,
                                    AnyPropertyType, &type, &format,
                                    &items, &bytesAfter, &data);
    return status == Success;
}

static void x11DndSelectionNotify(const XSelectionEvent& event)
{
    x11DndState& state = x11GetDndState();
    if (!state.transferPending || (event.requestor != state.requestor))
        return;
    cX11Display& d = x11GetDisplay();
    if ((event.selection != state.selection) || (event.target != state.uriList) ||
        (event.time != state.time) ||
        (XGetSelectionOwner(d.m_display, state.selection) != state.source))
    {
        x11DndAbort();
        return;
    }

    if (event.property != state.property)
    {
        x11DndAbort();
        return;
    }

    Atom type = None;
    int format = 0;
    unsigned long items = 0;
    unsigned long after = 0;
    unsigned char* data = NULL;
    bool read = x11DndReadDataProperty(d.m_display, state.requestor,
                                       state.property, false, type, format,
                                       items, after, data);
    if (!read)
    {
        x11DndComplete(false);
        return;
    }

    if ((type == state.incr) && (format == 32) && (items == 1) &&
        (after == 0) && (data != NULL))
    {
        unsigned long advertised = ((unsigned long*)data)[0];
        XFree(data);
        if (advertised > X11_DND_MAX_BYTES)
        {
            XDeleteProperty(d.m_display, state.requestor, state.property);
            x11DndComplete(false);
            return;
        }
        state.incremental = true;
        state.bytes.changeSize(0);
        // Deleting the INCR marker signals that the requestor is ready for
        // the first chunk.
        XDeleteProperty(d.m_display, state.requestor, state.property);
        return;
    }

    bool valid = (type == state.uriList) && (format == 8) &&
                 (after == 0) && (items <= X11_DND_MAX_BYTES);
    if (valid)
    {
        for (unsigned long i = 0; i < items; i++)
            state.bytes.append((uint8)data[i]);
    }
    if (data != NULL)
        XFree(data);
    XDeleteProperty(d.m_display, state.requestor, state.property);
    x11DndComplete(valid);
}

static void x11DndPropertyNotify(const XPropertyEvent& event)
{
    x11DndState& state = x11GetDndState();
    if (!state.transferPending || !state.incremental ||
        (event.window != state.requestor) || (event.atom != state.property) ||
        (event.state != PropertyNewValue))
    {
        return;
    }

    cX11Display& d = x11GetDisplay();
    if (XGetSelectionOwner(d.m_display, state.selection) != state.source)
    {
        x11DndAbort();
        return;
    }
    Atom type = None;
    int format = 0;
    unsigned long items = 0;
    unsigned long after = 0;
    unsigned char* data = NULL;
    bool read = x11DndReadDataProperty(d.m_display, state.requestor,
                                       state.property, true, type, format,
                                       items, after, data);
    if (!read || (after != 0) || (type != state.uriList) || (format != 8) ||
        (items > X11_DND_MAX_BYTES - state.bytes.getSize()))
    {
        if (data != NULL)
            XFree(data);
        XDeleteProperty(d.m_display, state.requestor, state.property);
        x11DndComplete(false);
        return;
    }

    if (items == 0)
    {
        if (data != NULL)
            XFree(data);
        x11DndComplete(true);
        return;
    }
    for (unsigned long i = 0; i < items; i++)
        state.bytes.append((uint8)data[i]);
    if (data != NULL)
        XFree(data);
}

static bool x11DndClientMessage(const XClientMessageEvent& event)
{
    cX11Display& d = x11GetDisplay();
    Atom enter = x11DndAtom(d.m_display, "XdndEnter");
    Atom position = x11DndAtom(d.m_display, "XdndPosition");
    Atom leave = x11DndAtom(d.m_display, "XdndLeave");
    Atom drop = x11DndAtom(d.m_display, "XdndDrop");
    if ((event.message_type != enter) && (event.message_type != position) &&
        (event.message_type != leave) && (event.message_type != drop))
    {
        return false;
    }
    if (event.format != 32)
        return true;

    x11DndState& state = x11GetDndState();
    Window source = (Window)event.data.l[0];
    cX11Window* target = x11FindWindow(event.window);
    if (event.message_type == enter)
    {
        x11DndAbort();
        if ((target == NULL) || !target->m_acceptDrops ||
            (source == None) || (source == event.window))
        {
            return true;
        }

        XWindowAttributes sourceAttributes;
        if (!XGetWindowAttributes(d.m_display, source, &sourceAttributes))
            return true;

        uint sourceVersion = ((unsigned long)event.data.l[1] >> 24) & 0xFF;
        if (sourceVersion < 3)
            return true;

        Atom uriList = x11DndAtom(d.m_display, "text/uri-list");
        bool supportsUriList = false;
        if (((unsigned long)event.data.l[1] & 1) != 0)
        {
            Atom typeList = x11DndAtom(d.m_display, "XdndTypeList");
            Atom actualType = None;
            int actualFormat = 0;
            unsigned long count = 0;
            unsigned long after = 0;
            unsigned char* data = NULL;
            int status = XGetWindowProperty(d.m_display, source, typeList,
                                            0, X11_DND_MAX_TYPES, False,
                                            XA_ATOM, &actualType, &actualFormat,
                                            &count, &after, &data);
            if ((status == Success) && (actualType == XA_ATOM) &&
                (actualFormat == 32) && (after == 0) && (data != NULL))
            {
                unsigned long* atoms = (unsigned long*)data;
                for (unsigned long i = 0; i < count; i++)
                {
                    if ((Atom)atoms[i] == uriList)
                        supportsUriList = true;
                }
            }
            if (data != NULL)
                XFree(data);
        }
        else
        {
            for (int i = 2; i <= 4; i++)
            {
                if ((Atom)event.data.l[i] == uriList)
                    supportsUriList = true;
            }
        }

        state.target = event.window;
        state.source = source;
        state.version = (sourceVersion > 5) ? 5 : sourceVersion;
        state.hasUriList = supportsUriList;
        state.uriList = uriList;
        state.selection = x11DndAtom(d.m_display, "XdndSelection");
        state.property = x11DndAtom(d.m_display, "_GWS_XDND_DATA");
        state.incr = x11DndAtom(d.m_display, "INCR");
        return true;
    }

    if ((event.window != state.target) || (source != state.source) ||
        (target == NULL) || !target->m_acceptDrops)
    {
        return true;
    }

    if (event.message_type == position)
    {
        XWindowAttributes sourceAttributes;
        bool sourceExists = XGetWindowAttributes(d.m_display, source,
                                                  &sourceAttributes) != 0;
        Atom copy = x11DndAtom(d.m_display, "XdndActionCopy");
        bool accepted = sourceExists && state.hasUriList &&
                        ((Atom)event.data.l[4] == copy);
        state.positionAccepted = accepted;
        state.time = (Time)event.data.l[3];
        x11DndSendStatus(d.m_display, state.target, state.source, accepted);
        return true;
    }

    if (event.message_type == leave)
    {
        if (!state.transferPending)
            x11DndReset();
        return true;
    }

    // XdndDrop is accepted only after a matching Position was answered with
    // XdndStatus(copy). The source and target are checked above.
    if (!state.positionAccepted || !state.hasUriList || state.transferPending)
    {
        x11DndSendFinished(d.m_display, state.target, state.source,
                           state.version, false);
        x11DndReset();
        return true;
    }

    if (XGetSelectionOwner(d.m_display, state.selection) != state.source)
    {
        x11DndAbort();
        return true;
    }
    state.requestor = XCreateSimpleWindow(d.m_display, d.m_root,
                                          -1, -1, 1, 1, 0, 0, 0);
    if (state.requestor == None)
    {
        x11DndAbort();
        return true;
    }
    XSelectInput(d.m_display, state.requestor, PropertyChangeMask);
    state.transferPending = true;
    state.incremental = false;
    state.time = (Time)event.data.l[2];
    state.due = cGwsLibrary::nowMs() + 10000;
    state.bytes.changeSize(0);
    XDeleteProperty(d.m_display, state.requestor, state.property);
    XConvertSelection(d.m_display, state.selection, state.uriList,
                      state.property, state.requestor, state.time);
    XFlush(d.m_display);
    return true;
}

static bool x11DndNextDue(uint64& due)
{
    x11DndState& state = x11GetDndState();
    if (!state.transferPending)
        return false;
    due = state.due;
    return true;
}

static uint32 x11DndTick()
{
    uint64 due = 0;
    if (!x11DndNextDue(due) || (due > cGwsLibrary::nowMs()))
        return 0;
    x11DndAbort();
    return 1;
}

void x11CancelDropForWindow(Window window)
{
    if (x11GetDndState().target == window)
        x11DndAbort();
}

/////////////////////////////////////////////////////////////////////////////
// Event translation

/*
 * Button 1 presses. A second press within 400 ms and 4 pixels of the first
 * one (on the same window) is a double click, like WM_LBUTTONDBLCLK. Returns
 * true for the double click.
 */
static bool x11IsDoubleClick(const XButtonEvent& event)
{
    bool isDouble = false;
    if (g_x11PressValid && (g_x11PressWindow == event.window))
    {
        Time delta = event.time - g_x11PressTime;
        int dx = event.x - g_x11PressX;
        int dy = event.y - g_x11PressY;
        if (dx < 0)
            dx = -dx;
        if (dy < 0)
            dy = -dy;
        isDouble = (delta <= 400) && (dx <= 4) && (dy <= 4);
    }

    // A double click ends the sequence, so a third press is a single press
    if (isDouble)
    {
        g_x11PressValid = false;
    }
    else
    {
        g_x11PressValid = true;
        g_x11PressWindow = event.window;
        g_x11PressTime = event.time;
        g_x11PressX = event.x;
        g_x11PressY = event.y;
    }
    return isDouble;
}

static void x11ButtonEvent(const XButtonEvent& event, bool pressed)
{
    if (event.button != Button1 && event.button != Button3 &&
        event.button != Button4 && event.button != Button5)
        return;

    cX11Window* w = x11EventWindow(event.window);
    if (w == NULL)
        return;

    cWnd* object = w->m_object;
    if (event.button == Button4 || event.button == Button5)
    {
        gint pixels = event.button == Button4 ? -48 : 48;
        if (pressed) x11Guard([=] { object->onMouseWheel(pixels); });
        return;
    }
    uint32 flags = x11MouseFlags(event.state);
    cPoint point(event.x + object->getScrollX(),
                 event.y + object->getScrollY());

    if (event.button == Button3)
    {
        if (pressed) x11Guard([=] { object->onRButtonDown(flags, point); });
    }
    else if (!pressed)
    {
        x11Guard([=] { object->onLButtonUp(flags, point); });
    }
    else if (x11IsDoubleClick(event))
    {
        x11Guard([=] { object->onLButtonDoubleDown(flags, point); });
    }
    else
    {
        x11Guard([=] { object->onLButtonDown(flags, point); });
    }
}

static void x11MotionEvent(const XMotionEvent& event)
{
    cX11Window* w = x11EventWindow(event.window);
    if (w == NULL)
        return;

    cWnd* object = w->m_object;
    uint32 flags = x11MouseFlags(event.state);
    cPoint point(event.x + object->getScrollX(),
                 event.y + object->getScrollY());
    x11Guard([=] { object->onMouseMove(flags, point); });
}

/*
 * The pointer entered 'xwin'. The window which was under the pointer gets
 * onLeave first (like the gws_lastOver handling of the Win32 backend).
 */
static void x11EnterWindow(Window xwin)
{
    if (x11EventWindow(xwin) == NULL)
        return;
    if (g_x11OverWindow == xwin)
        return;

    Window previous = g_x11OverWindow;
    g_x11OverWindow = xwin;
    if (previous != None)
    {
        cX11Window* old = x11EventWindow(previous);
        if (old != NULL)
        {
            cWnd* object = old->m_object;
            x11Guard([=] { object->onLeave(); });
        }
    }

    cX11Window* now = x11EventWindow(xwin);
    if (now != NULL)
    {
        cWnd* object = now->m_object;
        x11Guard([=] { object->onEnter(); });
    }
}

static void x11LeaveWindow(Window xwin)
{
    if (g_x11OverWindow != xwin)
        return;
    g_x11OverWindow = None;

    cX11Window* w = x11EventWindow(xwin);
    if (w != NULL)
    {
        cWnd* object = w->m_object;
        x11Guard([=] { object->onLeave(); });
    }
}

static void x11FocusEvent(const XFocusChangeEvent& event, bool focusIn)
{
    // Only the focus change of the window itself (not the pointer based and
    // the virtual ones of the window hierarchy)
    switch (event.detail)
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

    cX11Window* w = x11EventWindow(event.window);
    if (w == NULL)
        return;

    cWnd* object = w->m_object;
    if (focusIn)
        x11Guard([=] { object->onFocusIn(); });
    else
        x11Guard([=] { object->onFocusOut(); });
}

/*
 * A key press or release. The modifiers are tracked into the window (as the
 * mac keyDown and the WM_KEYDOWN of the Win32 backend do), then the printable
 * characters and the special keys are dispatched as onChar.
 */
static void x11KeyEvent(XKeyEvent& event, bool pressed)
{
    Window xwin = event.window;
    cX11Window* w = x11EventWindow(xwin);
    if (w == NULL)
        return;

    char buffer[64];
    KeySym keysym = NoSymbol;
    int count = XLookupString(&event, buffer, sizeof(buffer), &keysym, NULL);

    x11ModifierKind kind = x11ModifierShift;
    gchar modifierCode = 0;
    if (x11ModifierKey(keysym, kind, modifierCode))
    {
        bool* flag = &w->m_extra.m_isShiftDown;
        if (kind == x11ModifierControl)
            flag = &w->m_extra.m_isControlDown;
        else if (kind == x11ModifierAlt)
            flag = &w->m_extra.m_isAltDown;

        if (!pressed)
        {
            *flag = false;
            return;
        }

        bool wasDown = *flag;
        *flag = true;
        if (!wasDown)
            x11DispatchChar(xwin, x11KeyFlags(w->m_extra, event.state), modifierCode);
        return;
    }

    if (!pressed)
        return;

    // Keep the modifiers in sync with the event (the mac keyDown does this)
    w->m_extra.m_isShiftDown = (event.state & ShiftMask) != 0;
    w->m_extra.m_isControlDown = (event.state & ControlMask) != 0;
    w->m_extra.m_isAltDown = (event.state & Mod1Mask) != 0;
    uint32 flags = x11KeyFlags(w->m_extra, event.state);

    gchar special = 0;
    if (x11SpecialKey(keysym, special))
    {
        x11DispatchChar(xwin, flags, special);
        return;
    }

    // Each character is dispatched on its own, the window may be closed by
    // the previous callback
    for (int i = 0; i < count; i++)
    {
        gchar key = (gchar)(unsigned char)buffer[i];
        x11DispatchChar(xwin, flags, key);
    }
}

/* The WM_DELETE_WINDOW of a top-level window: the user closed it */
static void x11ClientMessage(const XClientMessageEvent& event)
{
    if (x11DndClientMessage(event))
        return;

    cX11Display& d = x11GetDisplay();
    if ((event.message_type != d.m_wmProtocols) ||
        ((Atom)event.data.l[0] != d.m_wmDeleteWindow))
    {
        return;
    }

    cX11Window* window = x11EventWindow(event.window);
    if (window == NULL)
        return;
    cWnd* object = window->m_object;
    x11Guard([=] { object->onCloseRequest(); });

    // onCloseRequest may close or delete its cWnd. Resolve the XID again
    // before continuing the native close path.
    cX11Window* current = x11EventWindow(event.window);
    if ((current != NULL) && (current->m_object == object))
        x11WindowClosed(current);
}

/*
 * X autorepeat sends KeyRelease and KeyPress back to back with the same keycode,
 * time and window (the release is not a real release). True for such a pair.
 */
static bool x11IsAutoRepeat(const XKeyEvent& release, const XEvent& next)
{
    return (next.type == KeyPress) &&
           (next.xkey.keycode == release.keycode) &&
           (next.xkey.time == release.time) &&
           (next.xkey.window == release.window);
}

/*
 * The raw event hook (GWS library mode): the X event of a cWnd window is
 * translated and each record is passed to cWnd::onRawEvent, before the callback
 * of the event (the window may be closed by a record's callback: checked again).
 */
static void x11RawWindowEvent(XEvent& event, bool repeat)
{
    cX11Window* w = x11FindWindow(event.xany.window);
    if ((w == NULL) || (w->m_object == NULL))
        return;

    cGwsEvent records[2];
    uint32 count = x11TranslateRawEvent(event, repeat, records);
    for (uint32 i = 0; i < count; i++)
    {
        cX11Window* now = x11FindWindow(event.xany.window);
        if ((now == NULL) || (now->m_object == NULL))
            break;
        cWnd* object = now->m_object;
        cGwsEvent record = records[i];
        x11Guard([=] { object->onRawEvent(record); });
    }
}

/*
 * Dispatch one X event to the GWS windows. 'repeat' is true for the KeyPress of
 * an auto-repeat pair (see x11PumpEvents).
 */
static void x11DispatchEvent(XEvent& event, bool repeat)
{
    // The clipboard: selection events of the library's hidden window
    if (x11ClipboardEvent(event))
        return;
    // Native surfaces (library mode) are queued, not dispatched to a cWnd
    if (x11TranslateSurfaceEvent(event, repeat))
        return;
    if (cGwsLibrary::getRawEvents())
        x11RawWindowEvent(event, repeat);

    switch (event.type)
    {
    case Expose:
        {
            cX11Window* w = x11FindWindow(event.xexpose.window);
            if (w == NULL)
                break;
            // A dirty window is painted now, otherwise only the exposed part
            // of the back-buffer is copied
            if (w->m_isDirty)
                x11PaintWindow(w);
            else
                x11CopyWindow(w, event.xexpose.x, event.xexpose.y,
                              event.xexpose.width, event.xexpose.height);
        }
        break;

    case ConfigureNotify:
        x11WindowConfigured(x11FindWindow(event.xconfigure.window));
        break;

    case ButtonPress:
        x11ButtonEvent(event.xbutton, true);
        break;

    case ButtonRelease:
        x11ButtonEvent(event.xbutton, false);
        break;

    case MotionNotify:
        x11MotionEvent(event.xmotion);
        break;

    case EnterNotify:
        // While the pointer is grabbed the window gets no enter/leave events
        if (!x11IsPointerCaptured())
            x11EnterWindow(event.xcrossing.window);
        break;

    case LeaveNotify:
        // The pointer moved into a child window: the child reports the enter
        if (x11IsPointerCaptured() || (event.xcrossing.detail == NotifyInferior))
            break;
        x11LeaveWindow(event.xcrossing.window);
        break;

    case FocusIn:
        x11FocusEvent(event.xfocus, true);
        break;

    case FocusOut:
        x11FocusEvent(event.xfocus, false);
        break;

    case KeyPress:
        x11KeyEvent(event.xkey, true);
        break;

    case KeyRelease:
        x11KeyEvent(event.xkey, false);
        break;

    case ClientMessage:
        x11ClientMessage(event.xclient);
        break;

    case SelectionNotify:
        x11DndSelectionNotify(event.xselection);
        break;

    case PropertyNotify:
        x11DndPropertyNotify(event.xproperty);
        break;

    default:
        break;
    }
}

/////////////////////////////////////////////////////////////////////////////
// Painting

/*
 * Paint every dirty window (once per call). Returns true while some window
 * still needs a paint, so the loop does not block.
 */
static bool x11PaintDirtyWindows()
{
    uint count = x11GetWindowCount();
    for (uint i = 0; (i < count) && !g_x11Quit; i++)
    {
        cX11Window* w = x11GetWindowAt(i);
        if ((w != NULL) && w->m_isDirty && (w->m_object != NULL))
            x11PaintWindow(w);
    }

    count = x11GetWindowCount();
    for (uint i = 0; i < count; i++)
    {
        cX11Window* w = x11GetWindowAt(i);
        if ((w != NULL) && w->m_isDirty && (w->m_object != NULL))
            return true;
    }
    return false;
}

/////////////////////////////////////////////////////////////////////////////
// Screenshot (GWS_SCREENSHOT)

/* One channel of an X pixel, scaled to 0..255 */
static channelFormat x11Channel(unsigned long pixel, unsigned long mask)
{
    if (mask == 0)
        return 0;
    int shift = 0;
    while (((mask >> shift) & 1) == 0)
        shift++;
    unsigned long max = mask >> shift;
    unsigned long value = (pixel & mask) >> shift;
    return (channelFormat)((value * 255 + max / 2) / max);
}

/*
 * Render all the visible top-level windows into the BMP file named by
 * GWS_SCREENSHOT (the windows are stacked vertically, the first one on top).
 * The window contents are read from the X server (XGetImage).
 */
static void x11SaveScreenshot()
{
    const char* path = getenv("GWS_SCREENSHOT");
    if ((path == NULL) || (path[0] == 0))
        return;

    x11Guard([&] {
        cX11Display& d = x11GetDisplay();
        cArray<XImage*> images;
        uint32 canvasWidth = 0;
        uint32 canvasHeight = 0;

        uint count = x11GetWindowCount();
        for (uint i = 0; i < count; i++)
        {
            cX11Window* w = x11GetWindowAt(i);
            if ((w == NULL) || !w->m_isTopLevel || (w->m_object == NULL) ||
                (w->m_window == None))
            {
                continue;
            }

            XWindowAttributes attributes;
            if (!XGetWindowAttributes(d.m_display, w->m_window, &attributes))
                continue;
            if ((attributes.map_state != IsViewable) ||
                (attributes.width <= 0) || (attributes.height <= 0))
            {
                continue;
            }

            XImage* image = XGetImage(d.m_display, w->m_window, 0, 0,
                                      attributes.width, attributes.height,
                                      AllPlanes, ZPixmap);
            if (image == NULL)
                continue;
            images.append(image);
            canvasWidth = ((uint32)attributes.width > canvasWidth) ?
                          (uint32)attributes.width : canvasWidth;
            canvasHeight += (uint32)attributes.height;
        }

        if (images.getSize() == 0)
        {
            TRACE(TRACE_VERY_HIGH, XSTL_STRING("GWS_SCREENSHOT: no visible window"));
            return;
        }

        cBMPImage canvas;
        canvas.createNewImage(canvasWidth, canvasHeight, 24, 4);

        uint32 top = 0;
        for (uint i = 0; i < images.getSize(); i++)
        {
            XImage* image = images[i];
            // 24 bpp rows are stored as the BMP file stores them (B, G, R),
            // and saveBMP writes the rows of the canvas as they are
            for (int y = 0; y < image->height; y++)
            {
                uint8* line = canvas.getLine(top + (uint32)y);
                for (int x = 0; x < image->width; x++)
                {
                    unsigned long pixel = XGetPixel(image, x, y);
                    line[x * 3 + 0] = x11Channel(pixel, image->blue_mask);
                    line[x * 3 + 1] = x11Channel(pixel, image->green_mask);
                    line[x * 3 + 2] = x11Channel(pixel, image->red_mask);
                }
            }
            top += (uint32)image->height;
            XDestroyImage(image);
        }

        cFileStream stream(cString(path), cFile::WRITE | cFile::CREATE);
        canvas.saveBMP(stream);
    });
}

/////////////////////////////////////////////////////////////////////////////
// Event loop

/* The value of GWS_AUTO_QUIT_MS, false when it isn't a positive number */
static bool x11GetAutoQuitMs(uint64& milliseconds)
{
    const char* text = getenv("GWS_AUTO_QUIT_MS");
    if (text == NULL)
        return false;

    uint64 value = 0;
    bool any = false;
    for (const char* p = text; (*p >= '0') && (*p <= '9'); p++)
    {
        value = value * 10 + (uint64)(*p - '0');
        any = true;
    }
    if (!any || (value == 0))
        return false;
    milliseconds = value;
    return true;
}

/////////////////////////////////////////////////////////////////////////////
// Timers (cWndOs::setTimer)

/* A running timer: the window, its id, the interval and the next tick */
struct x11Timer
{
    cX11Window* m_window;
    guint m_id;
    guint m_interval;
    uint64 m_due;
};

/* Never destroyed, like x11Registry() in x11_wnd.cpp */
static cArray<x11Timer>& x11Timers()
{
    static cArray<x11Timer>* timers = new cArray<x11Timer>();
    return *timers;
}

/* The index of the timer (window, id), or -1 */
static int x11FindTimer(cX11Window* window, guint id)
{
    cArray<x11Timer>& timers = x11Timers();
    for (uint i = 0; i < timers.getSize(); i++)
    {
        if ((timers[i].m_window == window) && (timers[i].m_id == id))
            return (int)i;
    }
    return -1;
}

/* Remove the timer at 'index' (the order of the timers doesn't matter) */
static void x11RemoveTimerAt(uint index)
{
    cArray<x11Timer>& timers = x11Timers();
    uint last = timers.getSize() - 1;
    if (index != last)
        timers[index] = timers[last];
    timers.changeSize(last);
}

void x11SetTimer(cX11Window* window, guint id, guint milliseconds)
{
    x11Timer timer;
    timer.m_window = window;
    timer.m_id = id;
    timer.m_interval = (milliseconds > 0) ? milliseconds : 1;
    timer.m_due = cGwsLibrary::nowMs() + timer.m_interval;

    int index = x11FindTimer(window, id);
    if (index >= 0)
        x11Timers()[index] = timer;
    else
        x11Timers().append(timer);
}

void x11KillTimer(cX11Window* window, guint id)
{
    int index = x11FindTimer(window, id);
    if (index >= 0)
        x11RemoveTimerAt((uint)index);
}

void x11KillWindowTimers(cX11Window* window)
{
    cArray<x11Timer>& timers = x11Timers();
    uint i = 0;
    while (i < timers.getSize())
    {
        if (timers[i].m_window == window)
            x11RemoveTimerAt(i);
        else
            i++;
    }
}

/* The time of the next tick, false when no timer runs */
static bool x11NextTimerDue(uint64& due)
{
    cArray<x11Timer>& timers = x11Timers();
    bool any = false;
    for (uint i = 0; i < timers.getSize(); i++)
    {
        if (!any || (timers[i].m_due < due))
            due = timers[i].m_due;
        any = true;
    }
    uint64 dndDue = 0;
    if (x11DndNextDue(dndDue) && (!any || (dndDue < due)))
    {
        due = dndDue;
        any = true;
    }
    return any;
}

/*
 * Call onTimer of every timer which is due. onTimer may start, kill or
 * destroy anything, so the due timers are collected first and each one is
 * looked up again before it's dispatched.
 */
static uint32 x11DispatchTimers()
{
    uint32 fired = 0;
    uint64 now = cGwsLibrary::nowMs();
    cArray<x11Timer>& timers = x11Timers();
    cArray<x11Timer> due;
    for (uint i = 0; i < timers.getSize(); i++)
    {
        if (timers[i].m_due <= now)
        {
            // The next tick; a late timer doesn't try to catch up
            timers[i].m_due = now + timers[i].m_interval;
            due.append(timers[i]);
        }
    }

    for (uint i = 0; (i < due.getSize()) && !g_x11Quit; i++)
    {
        if (x11FindTimer(due[i].m_window, due[i].m_id) < 0)
            continue;
        cWnd* object = due[i].m_window->m_object;
        if (object == NULL)
            continue;
        guint id = due[i].m_id;
        x11Guard([=] { object->onTimer(id); });
        fired++;
    }
    return fired;
}

/*
 * Dispatch every queued event, returns how many. An auto-repeat pair of a
 * surface is one KEY_DOWN with the REPEAT flag (the release is dropped); for a
 * cWnd window the pair is dispatched as always, and its press is marked as a
 * repeat for the raw event hook.
 */
static uint32 x11PumpEvents(Display* display)
{
    uint32 count = 0;
    bool repeatNext = false;
    while (!g_x11Quit && (XPending(display) > 0))
    {
        XEvent event;
        XNextEvent(display, &event);
        bool repeat = repeatNext;
        repeatNext = false;

        if ((event.type == KeyRelease) && (XPending(display) > 0))
        {
            XEvent next;
            XPeekEvent(display, &next);
            if (x11IsAutoRepeat(event.xkey, next))
            {
                if (x11IsSurfaceWindow(event.xkey.window))
                {
                    XNextEvent(display, &next);
                    x11DispatchEvent(next, true);
                    count++;
                    continue;
                }
                repeatNext = true;
            }
        }

        x11DispatchEvent(event, repeat);
        count++;
    }
    return count;
}

// true while a window still needs a paint (set by the last x11PumpOnce)
static bool g_x11PaintPending = false;

/*
 * One step of the loop: the native events, the wake ups, the cWnd timers and the
 * painting of the dirty windows. Returns the number of activities handled.
 */
static uint32 x11PumpOnce(Display* display)
{
    uint32 handled = x11PumpEvents(display);
    if (g_x11Quit)
        return handled;
    x11ClipboardTick();
    handled += x11DndTick();
    handled += x11ProcessWakeUp();
    handled += x11DispatchTimers();
    if (g_x11Quit)
        return handled;
    g_x11PaintPending = x11PaintDirtyWindows();
    return handled;
}

/*
 * Wait on the connection and the wake up pipe for at most 'blockMs' (never past
 * the next cWnd timer). Returns when either one is readable or the time is up.
 */
static void x11WaitForActivity(Display* display, uint32 blockMs)
{
    fd_set readSet;
    FD_ZERO(&readSet);
    int fd = ConnectionNumber(display);
    FD_SET(fd, &readSet);
    int maxFd = fd;
    int wakeFd = cGwsLibraryOs::getWakeupFd();
    if (wakeFd >= 0)
    {
        FD_SET(wakeFd, &readSet);
        if (wakeFd > maxFd)
            maxFd = wakeFd;
    }

    bool hasTimeout = (blockMs != GWS_WAIT_FOREVER);
    uint64 wait = blockMs;
    uint64 timerDue = 0;
    if (x11NextTimerDue(timerDue))
    {
        uint64 now = cGwsLibrary::nowMs();
        uint64 untilTimer = (timerDue > now) ? (timerDue - now) : 0;
        if (!hasTimeout || (untilTimer < wait))
        {
            wait = untilTimer;
            hasTimeout = true;
        }
    }
    uint64 clipDue = 0;
    if (x11ClipboardNextDue(clipDue))
    {
        uint64 now = cGwsLibrary::nowMs();
        uint64 untilClip = (clipDue > now) ? (clipDue - now) : 0;
        if (!hasTimeout || (untilClip < wait))
        {
            wait = untilClip;
            hasTimeout = true;
        }
    }

    struct timeval timeout;
    struct timeval* pTimeout = NULL;
    if (hasTimeout)
    {
        timeout.tv_sec = (time_t)(wait / 1000);
        timeout.tv_usec = (suseconds_t)((wait % 1000) * 1000);
        pTimeout = &timeout;
    }
    select(maxFd + 1, &readSet, NULL, NULL, pTimeout);
}

uint32 cGwsLibraryOs::pump(uint32 blockMs)
{
    GWS_IMAGE_FORWARD(pump(blockMs));
    cX11Display& d = x11GetDisplay();
    Display* display = d.m_display;

    uint32 handled = x11PumpOnce(display);
    if ((handled == 0) && (blockMs > 0) && !g_x11PaintPending && !g_x11Quit)
    {
        XFlush(display);
        if (XPending(display) > 0)
        {
            handled = x11PumpOnce(display);
        }
        else
        {
            x11WaitForActivity(display, blockMs);
            if (!g_x11Quit)
                handled = x11PumpOnce(display);
        }
    }
    XFlush(display);
    return handled;
}

bool cGwsLibraryOs::hasPending()
{
    GWS_IMAGE_FORWARD(hasPending());
    if (!x11IsDisplayOpen())
        return false;
    if (XPending(x11GetDisplay().m_display) > 0)
        return true;
    uint64 due = 0;
    return x11NextTimerDue(due) && (due <= cGwsLibrary::nowMs());
}

bool cGwsLibraryOs::getNextTimerDue(uint64& dueMs)
{
    GWS_IMAGE_FORWARD(getNextTimerDue(dueMs));
    return x11NextTimerDue(dueMs);
}

/*
 * The classic application loop: the same pump as the library mode, with the
 * auto-quit bound (GWS_AUTO_QUIT_MS) and the queue dropped after each step,
 * since nobody reads the events of a classic application.
 */
static void x11RunLoop()
{
    uint64 autoQuit = 0;
    bool hasAutoQuit = x11GetAutoQuitMs(autoQuit);
    uint64 deadline = cGwsLibrary::nowMs() + autoQuit;

    while (!g_x11Quit)
    {
        uint32 bound = GWS_WAIT_FOREVER;
        if (hasAutoQuit)
        {
            uint64 now = cGwsLibrary::nowMs();
            bound = (deadline > now) ? (uint32)(deadline - now) : 0;
        }
        cGwsLibrary::pumpEvents(true, bound);
        cGwsLibrary::clearEvents();
        if (g_x11Quit)
            break;

        if (hasAutoQuit && (cGwsLibrary::nowMs() >= deadline))
        {
            x11SaveScreenshot();
            x11StopApplication();
            break;
        }
    }
}

/////////////////////////////////////////////////////////////////////////////
// Public functions

void x11StopApplication()
{
    g_x11Quit = true;
    // The library's QUIT event and isQuitRequested() (the flag is shared)
    cGwsLibrary::requestQuit();
}

void x11ClearQuit()
{
    g_x11Quit = false;
}

int x11RunApplication(int argc, const char** argv)
{
    (void)argc;
    (void)argv;

    int result = RC_OK;
    g_x11Quit = false;
    XSTL_TRY
    {
        if (g_gwsMain == NULL)
        {
            TRACE(TRACE_VERY_HIGH, XSTL_STRING("cApplication object doesn't exist or isn't declared as a global variable"));
            return RC_ERROR;
        }

        // Open the display (throws when there is no X server). The connection
        // belongs to the application for the life of the process.
        cGwsLibrary::init();
        cGwsLibraryOs::setApplicationMode(true);

        // Create the skin, and initialize the app.
        g_gwsMain->openDisplay();
        g_gwsMain->createSkin();

        bool initialized = g_gwsMain->initInstance();
        if (initialized)
            x11RunLoop();

        g_gwsMain->exitInstance();
    }
    XSTL_CATCH(cException& e)
    {
        e.print();
        result = RC_ERROR;
    }
    XSTL_CATCH(...)
    {
        TRACE(TRACE_VERY_HIGH, XSTL_STRING("GWS main code: unknown exception"));
        result = RC_ERROR;
    }
    return result;
}
