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
 * imageBackendInput.cpp
 *
 * The input of the image backend: the pointer (position, buttons, modifiers), the hit test, the
 * crossing (ENTER/LEAVE), the implicit grab of a button press, the explicit grab (grabInput), the
 * keyboard focus (focus on click), the keys with their modifier state and the wheel. The events go through
 * cGwsLibraryOs::queueNative, so the disable flag applies.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/os/os.h"
#include "GWS/event.h"
#include "GWS/keysym.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/imageBackend.h"
#include "GWS/imageBackendState.h"

/////////////////////////////////////////////////////////////////////////////
// Pointer and input state

static int32            g_pointerX = 0;
static int32            g_pointerY = 0;
// GwsMouseButton bits that are down
static uint32           g_buttons = 0;
// GwsModifier bits (CAPS and NUM are toggles)
static uint32           g_modifiers = 0;
// The surface under the pointer that received the last ENTER (GWS_NO_SURFACE: none)
static GwsSurfaceId     g_under = GWS_NO_SURFACE;
// The implicit grab of a button press, and the explicit grab of cGwsLibrary::grabInput()
static GwsSurfaceId     g_grab = GWS_NO_SURFACE;
static GwsSurfaceId     g_capture = GWS_NO_SURFACE;
// The vk of the last key press that needed shift only because of its text (0: none)
static uint32           g_shiftedVk = 0;

// The modifier bit a key with virtual key 'vk' sets while it is down (0 for other keys)
static uint32 modifierOfVk(uint32 vk)
{
    switch (vk)
    {
    case 0x10: case 0xA0: case 0xA1: return GWS_MOD_SHIFT;
    case 0x11: case 0xA2: case 0xA3: return GWS_MOD_CONTROL;
    case 0x12: case 0xA4: case 0xA5: return GWS_MOD_ALT;
    case 0x5B: case 0x5C:            return GWS_MOD_WIN;
    default:                         return 0;
    }
}

// The surface that receives the pointer at (x,y): popups first (topmost first), then normal surfaces
static GwsSurfaceId hitTest(int32 x, int32 y)
{
    cArray<cGwsImageSurface*>& stack = imageStack();
    for (int pass = 0; pass < 2; pass++)
    {
        bool popupPass = (pass == 0);
        for (uint32 i = stack.getSize(); i > 0; i--)
        {
            cGwsImageSurface* surface = stack[i - 1];
            if ((surface->popup != popupPass) || !surface->visible)
                continue;
            uint32 width = surface->raster->getWidth();
            uint32 height = surface->raster->getHeight();
            if ((x >= surface->x) && (x < surface->x + (int32)width) &&
                (y >= surface->y) && (y < surface->y + (int32)height))
            {
                return surface->id;
            }
        }
    }
    return GWS_NO_SURFACE;
}

// The surface that gets the pointer events now: the grab, else the surface under the pointer
static GwsSurfaceId pointerTarget()
{
    if (g_capture != GWS_NO_SURFACE)
        return g_capture;
    if (g_grab != GWS_NO_SURFACE)
        return g_grab;
    return hitTest(g_pointerX, g_pointerY);
}

// A pointer record for 'target' (client coordinates of the target, the root position of the pointer)
static void queuePointer(uint32 type, cGwsImageSurface* target)
{
    cGwsEvent event;
    event.clear();
    event.type = type;
    event.surface = target->id;
    event.timeMs = cGwsLibrary::nowMs();
    event.x = g_pointerX - target->x;
    event.y = g_pointerY - target->y;
    event.rootX = g_pointerX;
    event.rootY = g_pointerY;
    event.buttons = g_buttons;
    event.modifiers = g_modifiers;
    cGwsLibraryOs::queueNative(event);
}

// The surface under the pointer changed: LEAVE the old one, ENTER the new one (none while grabbed)
static void recross()
{
    if ((g_grab != GWS_NO_SURFACE) || (g_capture != GWS_NO_SURFACE))
        return;
    GwsSurfaceId hit = hitTest(g_pointerX, g_pointerY);
    if (hit == g_under)
        return;
    if (g_under != GWS_NO_SURFACE)
    {
        cGwsImageSurface* old = imageFind(g_under);
        if (old != NULL)
            queuePointer(GWS_EVENT_LEAVE, old);
    }
    g_under = hit;
    if (hit != GWS_NO_SURFACE)
        queuePointer(GWS_EVENT_ENTER, imageRequire(hit));
}

// Make 'surface' the keyboard focus: FOCUS_OUT of the old one, FOCUS_IN of the new one
static void transferFocus(GwsSurfaceId surface)
{
    GwsSurfaceId old = imageFocus();
    if (old == surface)
        return;
    if (old != GWS_NO_SURFACE)
        imageQueue(GWS_EVENT_FOCUS_OUT, old, 0, 0, 0, 0);
    imageFocus() = surface;
    if (surface != GWS_NO_SURFACE)
        imageQueue(GWS_EVENT_FOCUS_IN, surface, 0, 0, 0, 0);
}

// Hooks of the surface functions (imageBackendSurfaces.cpp)
void imageInputReset()
{
    g_pointerX = 0;
    g_pointerY = 0;
    g_buttons = 0;
    g_modifiers = 0;
    g_under = GWS_NO_SURFACE;
    g_grab = GWS_NO_SURFACE;
    g_capture = GWS_NO_SURFACE;
    g_shiftedVk = 0;
}

void imageStackChanged()
{
    recross();
}

void imageSurfaceDestroyed(GwsSurfaceId surface)
{
    // Destroyed: its grab ends and it gets no LEAVE
    if (g_under == surface)
        g_under = GWS_NO_SURFACE;
    if (g_grab == surface)
        g_grab = GWS_NO_SURFACE;
    if (g_capture == surface)
        g_capture = GWS_NO_SURFACE;
}

/////////////////////////////////////////////////////////////////////////////
// Keys

// The keysym of 'vk' with the modifier state 'mods': letters follow shift and caps lock; other keys use the table
static uint32 keysymOf(uint32 vk, uint32 mods)
{
    if ((vk >= 0x41) && (vk <= 0x5A))
    {
        bool upper = (((mods & GWS_MOD_SHIFT) != 0) != ((mods & GWS_MOD_CAPS) != 0));
        return upper ? vk : vk + 0x20;
    }
    if ((vk >= 0x30) && (vk <= 0x39))
        return vk;
    uint32 count = gwsKeysymVkRowCount();
    for (uint32 i = 0; i < count; i++)
    {
        uint32 keysym = 0;
        uint32 rowVk = 0;
        gwsKeysymVkRow(i, keysym, rowVk);
        if (rowVk == vk)
            return keysym;
    }
    return 0;
}

// A text of one character that needs shift on the US layout (typed by cGwsScriptRunner's 'type')
static bool needsShift(const char* text)
{
    if ((text == NULL) || (text[0] == '\0') || (text[1] != '\0'))
        return false;
    char ch = text[0];
    if ((ch >= 'A') && (ch <= 'Z'))
        return true;
    const char* shifted = "!@#$%^&*()_+{}|:\"<>?~";
    for (uint32 i = 0; shifted[i] != '\0'; i++)
    {
        if (shifted[i] == ch)
            return true;
    }
    return false;
}

// The raw hardware key code of a Windows VK in the evdev-based US keymap of the X servers (evdev + 8):
// the keycodes of the physical keys, shared by the image backend and by window servers. 0 for a VK without a key.
static uint32 keycodeOfVk(uint32 vk)
{
    static const uint8 letters[26] = {
        38, 56, 54, 40, 26, 41, 42, 43, 31, 44, 45, 46, 58,   // A..M
        57, 32, 33, 24, 27, 39, 28, 30, 55, 25, 53, 29, 52    // N..Z
    };
    if ((vk >= 0x41) && (vk <= 0x5A))
        return letters[vk - 0x41];
    if ((vk >= 0x31) && (vk <= 0x39))
        return vk - 0x31 + 10;
    if (vk == 0x30)
        return 19;
    if ((vk >= 0x70) && (vk <= 0x79))   // F1..F10
        return vk - 0x70 + 67;
    switch (vk)
    {
    case 0x08: return 22;    // BackSpace
    case 0x09: return 23;    // Tab
    case 0x0D: return 36;    // Return
    case 0x10: case 0xA0: return 50;    // Shift_L
    case 0x11: case 0xA2: return 37;    // Control_L
    case 0x12: case 0xA4: return 64;    // Alt_L
    case 0xA1: return 62;    // Shift_R
    case 0xA3: return 105;   // Control_R
    case 0xA5: return 108;   // Alt_R
    case 0x1B: return 9;     // Escape
    case 0x20: return 65;    // space
    case 0x21: return 112;   // Prior
    case 0x22: return 117;   // Next
    case 0x23: return 115;   // End
    case 0x24: return 110;   // Home
    case 0x25: return 113;   // Left
    case 0x26: return 111;   // Up
    case 0x27: return 114;   // Right
    case 0x28: return 116;   // Down
    case 0x2D: return 118;   // Insert
    case 0x2E: return 119;   // Delete
    case 0x5B: return 133;   // Super_L
    case 0x5C: return 134;   // Super_R
    case 0x7A: return 95;    // F11
    case 0x7B: return 96;    // F12
    default: return 0;
    }
}

static void queueKey(uint32 type, GwsSurfaceId focus, uint32 vk, const char* text, uint32 mods)
{
    cGwsImageSurface* target = imageRequire(focus);
    cGwsEvent event;
    event.clear();
    event.type = type;
    event.surface = focus;
    event.timeMs = cGwsLibrary::nowMs();
    event.x = g_pointerX - target->x;
    event.y = g_pointerY - target->y;
    event.rootX = g_pointerX;
    event.rootY = g_pointerY;
    event.buttons = g_buttons;
    event.modifiers = mods;
    event.vk = vk;
    event.keysym = keysymOf(vk, mods);
    event.scanCode = 0;
    event.keycode = keycodeOfVk(vk);
    if (gwsKeysymIsExtended(event.keysym))
        event.flags |= GWS_EVENT_EXTENDED;
    if (gwsKeysymIsKeypad(event.keysym))
        event.flags |= GWS_EVENT_KEYPAD;
    if ((type == GWS_EVENT_KEY_DOWN) && (text != NULL))
    {
        uint32 length = 0;
        while ((text[length] != '\0') && (length + 1 < GWS_EVENT_TEXT_SIZE))
        {
            event.text[length] = text[length];
            length++;
        }
        event.textLength = length;
    }
    cGwsLibraryOs::queueNative(event);
}

/////////////////////////////////////////////////////////////////////////////
// cGwsInputSink of the image backend

class cGwsImageInput : public cGwsInputSink
{
public:
    virtual void movePointer(int32 x, int32 y)
    {
        cGwsImageOptions& options = imageOptions();
        g_pointerX = (x < 0) ? 0 : ((x >= (int32)options.screenWidth) ? (int32)options.screenWidth - 1 : x);
        g_pointerY = (y < 0) ? 0 : ((y >= (int32)options.screenHeight) ? (int32)options.screenHeight - 1 : y);
        if ((g_grab != GWS_NO_SURFACE) || (g_capture != GWS_NO_SURFACE))
        {
            cGwsImageSurface* target = imageFind(pointerTarget());
            if (target != NULL)
                queuePointer(GWS_EVENT_MOUSE_MOVE, target);
            return;
        }
        recross();
        if (g_under != GWS_NO_SURFACE)
            queuePointer(GWS_EVENT_MOUSE_MOVE, imageRequire(g_under));
    }

    virtual void button(uint32 button, bool down)
    {
        // Releasing a button that is not down is not an event
        if (!down && ((g_buttons & button) == 0))
            return;
        // A press with no button down starts the implicit grab on the surface under the pointer
        if (down && (g_buttons == 0) && (g_capture == GWS_NO_SURFACE))
            g_grab = hitTest(g_pointerX, g_pointerY);
        GwsSurfaceId target = pointerTarget();

        if (down)
            g_buttons |= button;
        else
            g_buttons &= ~button;

        if (target != GWS_NO_SURFACE)
        {
            cGwsImageSurface* surface = imageRequire(target);
            if (down)
            {
                // Focus on click: a normal surface takes the keyboard; popups never do
                if (!surface->popup)
                    transferFocus(target);
            }
            cGwsEvent event;
            event.clear();
            event.type = down ? GWS_EVENT_BUTTON_DOWN : GWS_EVENT_BUTTON_UP;
            event.surface = target;
            event.timeMs = cGwsLibrary::nowMs();
            event.x = g_pointerX - surface->x;
            event.y = g_pointerY - surface->y;
            event.rootX = g_pointerX;
            event.rootY = g_pointerY;
            event.button = button;
            event.buttons = g_buttons;
            event.modifiers = g_modifiers;
            cGwsLibraryOs::queueNative(event);
        }

        // The implicit grab ends with the last button; the crossing is then re-evaluated
        if (!down && (g_buttons == 0) && (g_capture == GWS_NO_SURFACE))
        {
            g_grab = GWS_NO_SURFACE;
            recross();
        }
    }

    virtual void wheel(int32 delta, bool horizontal)
    {
        GwsSurfaceId target = pointerTarget();
        if (target == GWS_NO_SURFACE)
            return;
        cGwsImageSurface* surface = imageRequire(target);
        cGwsEvent event;
        event.clear();
        event.type = GWS_EVENT_WHEEL;
        event.surface = target;
        event.timeMs = cGwsLibrary::nowMs();
        event.x = g_pointerX - surface->x;
        event.y = g_pointerY - surface->y;
        event.rootX = g_pointerX;
        event.rootY = g_pointerY;
        event.buttons = g_buttons;
        event.modifiers = g_modifiers;
        if (horizontal)
            event.wheelHDelta = delta;
        else
            event.wheelDelta = delta;
        cGwsLibraryOs::queueNative(event);
    }

    virtual void key(uint32 vk, bool down, const char* text)
    {
        // The state before the key; a shifted character (typed text) adds shift for this key only
        uint32 mods = g_modifiers;
        if (down && needsShift(text))
        {
            mods |= GWS_MOD_SHIFT;
            g_shiftedVk = vk;
        }
        else if (!down && (g_shiftedVk == vk) && (vk != 0))
        {
            // The release of a shifted typed character reports the state of its press
            mods |= GWS_MOD_SHIFT;
            g_shiftedVk = 0;
        }
        GwsSurfaceId focus = imageFocus();
        if (focus != GWS_NO_SURFACE)
            queueKey(down ? GWS_EVENT_KEY_DOWN : GWS_EVENT_KEY_UP, focus, vk, text, mods);

        // Then the state changes: modifier keys, caps lock and num lock toggle on their press
        uint32 modifier = modifierOfVk(vk);
        if (down)
        {
            g_modifiers |= modifier;
            if (vk == 0x14)
                g_modifiers ^= GWS_MOD_CAPS;
            if (vk == 0x90)
                g_modifiers ^= GWS_MOD_NUM;
        }
        else
        {
            g_modifiers &= ~modifier;
        }
    }

    virtual void advanceMs(uint32 ms)
    {
        // The real clock waits the host time; the virtual one moves
        if (cGwsLibraryOs::getClock() == NULL)
            cOS::sleepMillisecond(ms);
        else
            cGwsImageBackend::getClock().advance(ms);
        cGwsLibrary::pumpEvents(false);
    }
};

static cGwsImageInput g_input;

/////////////////////////////////////////////////////////////////////////////
// cGwsImageBackend: input

cGwsInputSink& cGwsImageBackend::getInput()
{
    return g_input;
}

GwsSurfaceId cGwsImageBackend::surfaceAt(int32 rootX, int32 rootY)
{
    return hitTest(rootX, rootY);
}

GwsSurfaceId cGwsImageBackend::getFocusSurface()
{
    return imageFocus();
}

GwsSurfaceId cGwsImageBackend::getGrabSurface()
{
    return (g_grab != GWS_NO_SURFACE) ? g_grab : g_capture;
}

void cGwsImageBackend::queryPointer(int32& rootX, int32& rootY,
                                    uint32& buttons, uint32& modifiers)
{
    rootX = g_pointerX;
    rootY = g_pointerY;
    buttons = g_buttons;
    modifiers = g_modifiers;
}

void cGwsImageBackend::focusSurface(GwsSurfaceId surface)
{
    cGwsImageSurface* target = imageRequire(surface);
    if (!target->popup)
        transferFocus(surface);
}

bool cGwsImageBackend::grabInput(GwsSurfaceId surface)
{
    if (!imageRequire(surface)->visible)
        return false;
    g_capture = surface;
    return true;
}

void cGwsImageBackend::ungrabInput()
{
    if (g_capture == GWS_NO_SURFACE)
        return;
    g_capture = GWS_NO_SURFACE;
    recross();
}
