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



#ifndef __TBA_STL_GWS_EVENT_H
#define __TBA_STL_GWS_EVENT_H

/*
 * event.h
 *
 * The raw event record of the GWS library mode: what the
 * window system tells an application that owns the main loop, as
 * opposed to the cWnd::onXxx callbacks of the cApplication mode. The record
 * is a plain struct without constructors or destructors, so it can be copied,
 * queued and scripted (the headless image backend builds the same
 * records from a script).
 *
 * Which fields are filled by which part of the library is listed per field. A field
 * that its package does not fill yet is zero.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"

/*
 * Identifier of a native top-level surface created with
 * cGwsLibrary::createSurface(). Zero is never a valid id. Ids are never
 * reused while the library is initialized (a counter), so a stale id in a late
 * event is detectable.
 */
typedef uint32 GwsSurfaceId;

#define GWS_NO_SURFACE  ((GwsSurfaceId)0)

/*
 * The type of an event (cGwsEvent::type).
 */
enum GwsEventType
{
    // No event (the value of a cleared record, never returned by the queue)
    GWS_EVENT_NONE = 0,

    // The pointer moved over a surface. x,y client coordinates.
    GWS_EVENT_MOUSE_MOVE = 1,
    // A mouse button went down / up. 'button' says which one.
    GWS_EVENT_BUTTON_DOWN = 2,
    GWS_EVENT_BUTTON_UP = 3,
    // The wheel turned: wheelDelta (vertical) or wheelHDelta (horizontal).
    GWS_EVENT_WHEEL = 4,

    // A key went down / up: keysym, scanCode, text (key down only).
    GWS_EVENT_KEY_DOWN = 5,
    GWS_EVENT_KEY_UP = 6,

    // Part of the surface must be painted again: x,y,width,height.
    GWS_EVENT_EXPOSE = 7,
    // The client size changed: width,height (the new size).
    GWS_EVENT_RESIZE = 8,
    // The client origin moved: x,y (root coordinates).
    GWS_EVENT_MOVE = 9,

    // The keyboard focus entered / left the surface.
    GWS_EVENT_FOCUS_IN = 10,
    GWS_EVENT_FOCUS_OUT = 11,
    // The pointer entered / left the surface (with x,y of the crossing).
    GWS_EVENT_ENTER = 12,
    GWS_EVENT_LEAVE = 13,

    // The user asked to close the surface (WM_DELETE_WINDOW). The surface is
    // NOT destroyed: the application decides (destroySurface).
    GWS_EVENT_CLOSE = 14,

    // A cGwsLibrary::setTimer() timer expired: timerId. surface is zero.
    GWS_EVENT_TIMER = 15,
    // cGwsLibrary::wakeUp() was called (from any thread). surface is zero.
    GWS_EVENT_WAKEUP = 16,
    // The quit was requested: cGwsLibrary::requestQuit(), or the main window
    // of a cApplication closed. surface is zero.
    GWS_EVENT_QUIT = 17,

    // Reserved for later additions (never produced by the core):
    // Image surfaces: the surface was minimized / maximized / restored (state in 'flags').
    GWS_EVENT_STATE = 18,
    // Clipboard: a selection request or notification.
    GWS_EVENT_SELECTION = 19,

    // Clipboard: a request was answered. requestId names the request; the
    // reply (data, targets or failure) is taken with cGwsLibrary::takeClipboardReply().
    GWS_EVENT_CLIPBOARD_DATA = 20,
    // Clipboard: another client took the CLIPBOARD or PRIMARY selection that this process
    // owned (the data was dropped). selection is the GwsClipboardSelection.
    GWS_EVENT_CLIPBOARD_LOST = 21
};

/*
 * Mouse buttons, as single values of cGwsEvent::button and as bits of
 * cGwsEvent::buttons (the buttons that are down AFTER the event).
 * X11 button numbers: 1 left, 2 middle, 3 right. 4..7 are the wheel (reported
 * as GWS_EVENT_WHEEL, never as buttons). 8 and 9 are the X1/X2 side buttons.
 */
enum GwsMouseButton
{
    GWS_BUTTON_NONE   = 0,
    GWS_BUTTON_LEFT   = 0x01,
    GWS_BUTTON_MIDDLE = 0x02,
    GWS_BUTTON_RIGHT  = 0x04,
    // X buttons 8 and 9 (ignored by the core event translation).
    GWS_BUTTON_X1     = 0x08,
    GWS_BUTTON_X2     = 0x10
};

/*
 * Keyboard modifier bits (cGwsEvent::modifiers) in force when the event was
 * generated: for a key event the state BEFORE the key took effect (the same
 * as the X11 'state' field and as the state a Windows application sees at
 * WM_KEYDOWN time), so the press of Shift itself has GWS_MOD_SHIFT clear.
 */
enum GwsModifier
{
    GWS_MOD_SHIFT   = 0x01,
    GWS_MOD_CONTROL = 0x02,
    // Alt (Mod1 on X11)
    GWS_MOD_ALT     = 0x04,
    // The Windows / Super key (Mod4 on X11)
    GWS_MOD_WIN     = 0x08,
    // Caps Lock and Num Lock are on (toggle state)
    GWS_MOD_CAPS    = 0x10,
    GWS_MOD_NUM     = 0x20
};

/*
 * Bits of cGwsEvent::flags.
 */
enum GwsEventFlag
{
    // Key down generated by the keyboard auto-repeat (the X server sends an
    // auto-repeat as an unflagged KEY_UP/KEY_DOWN pair; flagged when the pair is recognized).
    GWS_EVENT_REPEAT    = 0x01,
    // The event was injected by cGwsLibrary::postEvent() (not by the window system).
    GWS_EVENT_SYNTHETIC = 0x02,
    // The key is on the numeric keypad
    GWS_EVENT_KEYPAD    = 0x04,
    // The key has the Windows "extended" bit (right Ctrl/Alt, KP_Enter, arrows...)
    GWS_EVENT_EXTENDED  = 0x08
};

// One wheel notch, the Win32 WHEEL_DELTA.
#define GWS_WHEEL_DELTA  (120)

// Size of cGwsEvent::text: up to 4 UTF-8 bytes of one character plus the NUL
// and some slack for a dead/compose result.
#define GWS_EVENT_TEXT_SIZE  (8)

/*
 * struct cGwsEvent
 *
 * One event. Every field has a documented meaning per event type; fields that
 * are not mentioned for a type are zero. The structure is a plain value.
 */
struct cGwsEvent
{
    // GwsEventType.
    uint32 type;

    // The surface the event belongs to (0 for the timer, wakeup and quit events).
    GwsSurfaceId surface;

    // Time of the event in milliseconds of the library clock
    // (cGwsLibrary::nowMs(), real or virtual) when the event was translated.
    uint64 timeMs;

    // Mouse move / button / wheel / enter / leave: the pointer position in
    // client coordinates of the surface (can be negative or beyond the size
    // while a button is held, the pointer is captured by the surface).
    // Key events: the pointer position in client coordinates as well.
    // Expose: the left/top of the exposed rectangle. Move: the client origin
    // in root (screen) coordinates.
    int32 x;
    int32 y;

    // Expose: the size of the exposed rectangle. Resize: the new client size.
    int32 width;
    int32 height;

    // Mouse, wheel, key, enter/leave: the pointer position in root (screen)
    // coordinates.
    int32 rootX;
    int32 rootY;

    // BUTTON_DOWN / BUTTON_UP: the GwsMouseButton that changed (a single value).
    uint32 button;

    // Mouse, wheel, key, enter/leave: the GwsMouseButton bits that are down
    // after the event (BUTTON_DOWN includes the new button, BUTTON_UP excludes it).
    uint32 buttons;

    // Mouse, wheel, key, enter/leave: the GwsModifier bits (see there).
    uint32 modifiers;

    // WHEEL: the vertical movement in multiples of GWS_WHEEL_DELTA: positive
    // when the wheel is rotated away from the user (X11 button 4), negative
    // towards the user (button 5). The horizontal one: positive to the right
    // (button 7), negative to the left (button 6). One notch is one event.
    int32 wheelDelta;
    int32 wheelHDelta;

    // KEY_DOWN / KEY_UP: the X11 keysym of the key as the server maps it with
    // the current modifiers (0x20..0x7E ASCII, 0xFFxx function/cursor keys, the
    // values of X11/keysymdef.h; this numbering is the portable one of GWS,
    // other backends translate to it), without the keysym of a dead key.
    uint32 keysym;

    // KEY_DOWN / KEY_UP: the hardware keycode (X11 keycode, 8..255). Stable per
    // physical key and layout independent.
    uint32 scanCode;

    // KEY_DOWN / KEY_UP: the Windows virtual-key code (VK_*) of the key, or 0
    // when it has none. The table of include/GWS/keysym.h (US layout).
    uint32 vk;

    // GwsEventFlag bits.
    uint32 flags;

    // TIMER: the id given to cGwsLibrary::setTimer().
    uint32 timerId;

    // KEY_DOWN: the characters the key press produces, as a NUL terminated UTF-8
    // string (for example "a", "A", "\xC3\xA9", "\r" for Return, "\x08" for
    // BackSpace; empty for keys without text: arrows, F-keys, modifiers, Ctrl+key
    // gives the control character as the X server does). XLookupString gives the
    // text (Latin-1 converted to UTF-8); a keysym it gives none for (Cyrillic,
    // Greek, Hebrew, the Euro sign) takes its character from keysym.h. A real
    // input method is not used.
    // Always empty for KEY_UP.
    uint32 textLength;
    char text[GWS_EVENT_TEXT_SIZE];

    // CLIPBOARD_DATA: the id of the request. CLIPBOARD_LOST: zero.
    uint32 requestId;
    // CLIPBOARD_DATA and CLIPBOARD_LOST: the GwsClipboardSelection.
    uint32 selection;
    // KEY_DOWN / KEY_UP: the raw hardware key code, next to keysym. The native X11 backend gives the
    // keycode of the server (8..255, the same value as scanCode); the image backend gives the evdev-based
    // code of its keymap (evdev + 8, see imageBackendInput.cpp). Zero when the key has none.
    uint32 keycode;

    /*
     * Zero every field.
     */
    void clear()
    {
        type = GWS_EVENT_NONE;
        surface = GWS_NO_SURFACE;
        timeMs = 0;
        x = y = width = height = 0;
        rootX = rootY = 0;
        button = buttons = modifiers = 0;
        wheelDelta = wheelHDelta = 0;
        keysym = scanCode = vk = flags = timerId = 0;
        textLength = 0;
        for (uint32 i = 0; i < GWS_EVENT_TEXT_SIZE; i++)
            text[i] = 0;
        requestId = selection = 0;
        keycode = 0;
    }
};

#endif // __TBA_STL_GWS_EVENT_H
