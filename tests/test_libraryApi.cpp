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
 * test_libraryApi.cpp
 *
 * Compile and inline-logic test of the library mode headers
 * (GWS/event.h, GWS/library.h, GWS/libraryOs.h): the event record, the constants
 * and an implementation of the clock interface. It needs no window system. The
 * runtime tests of the library mode (surfaces, pump, timers) are examples-style
 * runtime tests under Xvfb in test_library.cpp.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/keysym.h"
#include "GWS/exception.h"
#include "tests.h"

namespace
{

// A clock that never moves unless told so (what the image backend installs)
class cManualClock : public cGwsClock
{
public:
    cManualClock() : m_now(1000) {}
    virtual uint64 nowMs() { return m_now; }
    virtual uint32 maxBlockMs(uint32) { return 0; }
    uint64 m_now;
};

// A clock which keeps the default maxBlockMs
class cPlainClock : public cGwsClock
{
public:
    virtual uint64 nowMs() { return 5; }
};

}

class cTestLibraryApi : public cTestObject
{
public:
    void test_eventRecord()
    {
        cGwsEvent e;
        e.clear();
        TESTS_ASSERT_EQUAL(e.type, (uint32)GWS_EVENT_NONE);
        TESTS_ASSERT_EQUAL(e.surface, GWS_NO_SURFACE);
        TESTS_ASSERT_EQUAL(e.timeMs, (uint64)0);
        TESTS_ASSERT_EQUAL(e.textLength, (uint32)0);
        for (uint32 i = 0; i < GWS_EVENT_TEXT_SIZE; i++)
            TESTS_ASSERT_EQUAL(e.text[i], 0);

        e.type = GWS_EVENT_WHEEL;
        e.wheelDelta = -GWS_WHEEL_DELTA;
        e.modifiers = GWS_MOD_SHIFT | GWS_MOD_CONTROL;
        cGwsEvent copy = e;
        TESTS_ASSERT_EQUAL(copy.wheelDelta, -120);
        TESTS_ASSERT_EQUAL(copy.modifiers, (uint32)3);
        copy.clear();
        TESTS_ASSERT_EQUAL(copy.wheelDelta, 0);
        TESTS_ASSERT_EQUAL(copy.modifiers, (uint32)0);
        TESTS_ASSERT_EQUAL(e.wheelDelta, -120);
    }

    void test_constants()
    {
        // The event types are consecutive from 1 and distinct
        TESTS_ASSERT_EQUAL((int)GWS_EVENT_MOUSE_MOVE, 1);
        TESTS_ASSERT_EQUAL((int)GWS_EVENT_QUIT, 17);
        TESTS_ASSERT_EQUAL((int)GWS_EVENT_SELECTION, 19);
        // Buttons and modifiers are single distinct bits
        uint32 all = 0;
        uint32 buttons[] = { GWS_BUTTON_LEFT, GWS_BUTTON_MIDDLE, GWS_BUTTON_RIGHT,
                             GWS_BUTTON_X1, GWS_BUTTON_X2 };
        for (uint32 i = 0; i < 5; i++)
        {
            TESTS_ASSERT_EQUAL(buttons[i] & (buttons[i] - 1), (uint32)0);
            TESTS_ASSERT_EQUAL(all & buttons[i], (uint32)0);
            all |= buttons[i];
        }
        all = 0;
        uint32 mods[] = { GWS_MOD_SHIFT, GWS_MOD_CONTROL, GWS_MOD_ALT,
                          GWS_MOD_WIN, GWS_MOD_CAPS, GWS_MOD_NUM };
        for (uint32 i = 0; i < 6; i++)
        {
            TESTS_ASSERT_EQUAL(mods[i] & (mods[i] - 1), (uint32)0);
            TESTS_ASSERT_EQUAL(all & mods[i], (uint32)0);
            all |= mods[i];
        }
        TESTS_ASSERT_EQUAL(GWS_WAIT_FOREVER, (uint32)0xFFFFFFFFu);
        // The new error codes follow the old ones
        TESTS_ASSERT_EQUAL(GWS_ERROR_NOT_INITIALIZED, GWS_EXCEPTION_BASE + 4);
        TESTS_ASSERT_EQUAL(GWS_ERROR_BAD_SURFACE, GWS_EXCEPTION_BASE + 5);
        TESTS_ASSERT_EQUAL(GWS_ERROR_UNSUPPORTED, GWS_EXCEPTION_BASE + 6);
    }

    void test_surfaceParams()
    {
        cGwsSurfaceParams p;
        TESTS_ASSERT_EQUAL(p.width, (uint32)640);
        TESTS_ASSERT_EQUAL(p.height, (uint32)480);
        TESTS_ASSERT_EQUAL(p.flags, (uint32)GWS_SURFACE_RESIZABLE);
        TESTS_ASSERT_EQUAL(p.transientFor, GWS_NO_SURFACE);
        TESTS_ASSERT_EQUAL(p.title.length(), (uint)0);
    }

    void test_clock()
    {
        cManualClock manual;
        cGwsClock* clock = &manual;
        TESTS_ASSERT_EQUAL(clock->nowMs(), (uint64)1000);
        TESTS_ASSERT_EQUAL(clock->maxBlockMs(50), (uint32)0);
        cPlainClock plain;
        TESTS_ASSERT_EQUAL(((cGwsClock&)plain).maxBlockMs(50), (uint32)50);
    }

    // The keysym tables (no window system needed)
    void test_keysyms()
    {
        // Table driven: every row maps its keysym to its VK, the keysyms are distinct
        uint32 rows = gwsKeysymVkRowCount();
        TESTS_ASSERT(rows >= 150);
        for (uint32 i = 0; i < rows; i++)
        {
            uint32 keysym = 0;
            uint32 vk = 0;
            gwsKeysymVkRow(i, keysym, vk);
            TESTS_ASSERT(vk != 0);
            TESTS_ASSERT_EQUAL(gwsKeysymToVk(keysym), vk);
            for (uint32 j = 0; j < i; j++)
            {
                uint32 other = 0;
                uint32 otherVk = 0;
                gwsKeysymVkRow(j, other, otherVk);
                TESTS_ASSERT(other != keysym);
            }
        }
        uint32 keysym = 1;
        uint32 vk = 1;
        gwsKeysymVkRow(rows, keysym, vk);
        TESTS_ASSERT_EQUAL(keysym, (uint32)0);
        TESTS_ASSERT_EQUAL(vk, (uint32)0);

        // Letters, digits, function keys
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x61), (uint32)0x41);
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x41), (uint32)0x41);
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x39), (uint32)0x39);
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x21), (uint32)0x31);     // '!' is Shift+1
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFBE), (uint32)0x70);   // F1
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFD5), (uint32)0x87);   // F24
        // Keypad: the keysym carries the NumLock state (KP_0 with NumLock, KP_Insert without)
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFB0), (uint32)0x60);   // VK_NUMPAD0
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFF9E), (uint32)0x2D);   // VK_INSERT
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFAF), (uint32)0x6F);   // VK_DIVIDE
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFAE), (uint32)0x6E);   // VK_DECIMAL
        // Modifiers, left and right
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFE1), (uint32)0x10);   // VK_SHIFT
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFE2), (uint32)0x10);
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFE3), (uint32)0x11);   // VK_CONTROL
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFE4), (uint32)0x11);
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFE9), (uint32)0x12);   // VK_MENU
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFEA), (uint32)0x12);
        TESTS_ASSERT_EQUAL(gwsKeysymToVkSided(0xFFE1), (uint32)0xA0);   // VK_LSHIFT
        TESTS_ASSERT_EQUAL(gwsKeysymToVkSided(0xFFE2), (uint32)0xA1);   // VK_RSHIFT
        TESTS_ASSERT_EQUAL(gwsKeysymToVkSided(0xFFE3), (uint32)0xA2);   // VK_LCONTROL
        TESTS_ASSERT_EQUAL(gwsKeysymToVkSided(0xFFE4), (uint32)0xA3);   // VK_RCONTROL
        TESTS_ASSERT_EQUAL(gwsKeysymToVkSided(0xFFE9), (uint32)0xA4);   // VK_LMENU
        TESTS_ASSERT_EQUAL(gwsKeysymToVkSided(0xFFEA), (uint32)0xA5);   // VK_RMENU
        TESTS_ASSERT_EQUAL(gwsKeysymToVkSided(0x61), (uint32)0x41);
        TESTS_ASSERT(gwsKeysymIsExtended(0xFFE4));
        TESTS_ASSERT(gwsKeysymIsExtended(0xFF8D));
        TESTS_ASSERT(gwsKeysymIsExtended(0xFF51));
        TESTS_ASSERT(!gwsKeysymIsExtended(0xFFE3));
        TESTS_ASSERT(!gwsKeysymIsExtended(0xFF95));   // KP_Home is the keypad key
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFEB), (uint32)0x5B);   // VK_LWIN
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFEC), (uint32)0x5C);   // VK_RWIN
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFF67), (uint32)0x5D);   // VK_APPS
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFE5), (uint32)0x14);   // VK_CAPITAL
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFF14), (uint32)0x91);   // VK_SCROLL
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFF7F), (uint32)0x90);   // VK_NUMLOCK
        // OEM keys (US layout)
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x3D), (uint32)0xBB);     // VK_OEM_PLUS
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x2C), (uint32)0xBC);     // VK_OEM_COMMA
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x2D), (uint32)0xBD);     // VK_OEM_MINUS
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x2E), (uint32)0xBE);     // VK_OEM_PERIOD
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x3B), (uint32)0xBA);     // VK_OEM_1
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x2F), (uint32)0xBF);     // VK_OEM_2
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x60), (uint32)0xC0);     // VK_OEM_3
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x5B), (uint32)0xDB);     // VK_OEM_4
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x5C), (uint32)0xDC);     // VK_OEM_5
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x5D), (uint32)0xDD);     // VK_OEM_6
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x27), (uint32)0xDE);     // VK_OEM_7
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xA7), (uint32)0xDF);     // VK_OEM_8
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xA6), (uint32)0xE2);     // VK_OEM_102
        // No virtual key
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0x0406), (uint32)0);      // Cyrillic
        TESTS_ASSERT_EQUAL(gwsKeysymToVk(0xFFFFFF), (uint32)0);

        // Keypad test
        TESTS_ASSERT(gwsKeysymIsKeypad(0xFFB0));
        TESTS_ASSERT(gwsKeysymIsKeypad(0xFF8D));
        TESTS_ASSERT(!gwsKeysymIsKeypad(0xFF0D));
        TESTS_ASSERT(!gwsKeysymIsKeypad(0x61));

        // Unicode of the keysyms without Latin-1 text
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0x6C1), (uint32)0x430);  // Cyrillic_a
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0x6E1), (uint32)0x410);  // Cyrillic_A
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0x6FF), (uint32)0x42A);  // Cyrillic_HARDSIGN
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0x7C1), (uint32)0x391);  // Greek_ALPHA
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0x7D2), (uint32)0x3A3);  // Greek_SIGMA
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0x7E1), (uint32)0x3B1);  // Greek_alpha
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0x7F3), (uint32)0x3C2);  // Greek_finalsmallsigma
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0x7F9), (uint32)0x3C9);  // Greek_omega
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0xCE0), (uint32)0x5D0);  // Hebrew_aleph
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0xCFA), (uint32)0x5EA);  // Hebrew_taf
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0x20AC), (uint32)0x20AC); // EuroSign
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0xE9), (uint32)0xE9);     // Latin-1
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0x100263A), (uint32)0x263A); // Unicode keysym
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0xFF51), (uint32)0);       // Left: no text
        TESTS_ASSERT_EQUAL(gwsKeysymToUcs(0x7D3), (uint32)0);        // unassigned

        // UTF-8 encoding
        char utf8[4];
        TESTS_ASSERT_EQUAL(gwsUtf8Encode(0x41, utf8), (uint32)1);
        TESTS_ASSERT_EQUAL(gwsUtf8Encode(0xE9, utf8), (uint32)2);
        TESTS_ASSERT_EQUAL((unsigned char)utf8[0], (unsigned char)0xC3);
        TESTS_ASSERT_EQUAL((unsigned char)utf8[1], (unsigned char)0xA9);
        TESTS_ASSERT_EQUAL(gwsUtf8Encode(0x430, utf8), (uint32)2);
        TESTS_ASSERT_EQUAL((unsigned char)utf8[0], (unsigned char)0xD0);
        TESTS_ASSERT_EQUAL((unsigned char)utf8[1], (unsigned char)0xB0);
        TESTS_ASSERT_EQUAL(gwsUtf8Encode(0x20AC, utf8), (uint32)3);
        TESTS_ASSERT_EQUAL((unsigned char)utf8[0], (unsigned char)0xE2);
        TESTS_ASSERT_EQUAL((unsigned char)utf8[1], (unsigned char)0x82);
        TESTS_ASSERT_EQUAL((unsigned char)utf8[2], (unsigned char)0xAC);
        TESTS_ASSERT_EQUAL(gwsUtf8Encode(0x1F600, utf8), (uint32)4);
        TESTS_ASSERT_EQUAL(gwsUtf8Encode(0xD800, utf8), (uint32)0);
        TESTS_ASSERT_EQUAL(gwsUtf8Encode(0, utf8), (uint32)0);
    }

    virtual void test()
    {
        test_eventRecord();
        test_constants();
        test_surfaceParams();
        test_clock();
        test_keysyms();
    }

    // Return the name of the module
    virtual cString getName() { return __FILE__; }
};

// Instance test object
cTestLibraryApi g_globalTestLibraryApi;

// Classic input is opt-in. A window that does not handle an equivalent
// must leave the application's native menu shortcuts available.
#include "GWS/wnd.h"

class cTestClassicInput : public cTestObject
{
    class cWindow : public cWnd
    {
    public:
        cWindow() : position(0) {}
        virtual bool onShortcut(gchar ch) { return ch == 'l'; }
        virtual void onMouseWheel(gint pixels) { position += pixels; }
        gint position;
    };
public:
    virtual void test()
    {
        cWnd ordinary;
        TESTS_ASSERT(!ordinary.onShortcut('l'));
        cWindow window;
        cWnd& target = window;
        TESTS_ASSERT(target.onShortcut('l'));
        TESTS_ASSERT(!target.onShortcut('q'));
        target.onMouseWheel(72);
        target.onMouseWheel(-12);
        TESTS_ASSERT(window.position == 60);
    }
    virtual cString getName() { return __FILE__; }
};

cTestClassicInput g_globalTestClassicInput;
