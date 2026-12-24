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
 * test_imageKeycode.cpp
 *
 * The raw hardware key code of the key events of the image backend: every KEY_DOWN and KEY_UP
 * carries the keysym and the keycode of its key in the evdev-based US keymap (evdev + 8), as the
 * X11 backend reports the server's keycode. Deterministic: the keys are injected through the input
 * sink of the image backend and read back from the library queue.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/imageBackend.h"
#include "tests.h"

namespace
{

// The next key event of the library queue (other events are dropped); false when there is none
bool nextKeyEvent(cGwsEvent& event)
{
    while (cGwsLibrary::getEvent(event))
    {
        if ((event.type == GWS_EVENT_KEY_DOWN) || (event.type == GWS_EVENT_KEY_UP))
            return true;
    }
    return false;
}

}

class cTestImageKeycode : public cTestObject
{
public:
    void test_keycodes()
    {
        cGwsLibrary::init("image");
        cGwsSurfaceParams params;
        params.flags = GWS_SURFACE_VISIBLE;
        GwsSurfaceId surface = cGwsLibrary::createSurface(params);
        cGwsLibrary::clearEvents();
        cGwsInputSink& input = cGwsImageBackend::getInput();

        // Letters: keysym follows the case, keycode is the physical key (A = 38, Q = 24, Z = 52)
        cGwsEvent event;
        input.key(0x41, true, "a");
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT(event.type == GWS_EVENT_KEY_DOWN);
        TESTS_ASSERT(event.surface == surface);
        TESTS_ASSERT_EQUAL(event.keysym, (uint32)'a');
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)38);
        input.key(0x41, false, "");
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT(event.type == GWS_EVENT_KEY_UP);
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)38);

        input.key(0x51, true, "q");
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)24);
        input.key(0x5A, true, "z");
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)52);

        // Digits, Return, Escape, F1, the arrows and the modifiers
        input.key(0x31, true, "1");
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)10);
        input.key(0x30, true, "0");
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)19);
        input.key(0x0D, true, "\r");
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT_EQUAL(event.keysym, (uint32)0xFF0D);
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)36);
        input.key(0x70, true, "");
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)67);
        input.key(0x25, true, "");
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)113);
        input.key(0x10, true, "");
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)50);

        // A key without a hardware code of the keymap: keycode 0, the keysym is unchanged
        input.key(0xFF, true, "");
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)0);

        // A posted record keeps the keycode it was given
        cGwsEvent posted;
        posted.clear();
        posted.type = GWS_EVENT_KEY_DOWN;
        posted.surface = surface;
        posted.keycode = 65;
        cGwsLibrary::postEvent(posted);
        TESTS_ASSERT(nextKeyEvent(event));
        TESTS_ASSERT_EQUAL(event.keycode, (uint32)65);
        cGwsLibrary::shutdown();
    }

    virtual void test()
    {
        test_keycodes();
    }

    virtual cString getName() { return __FILE__; }
};

cTestImageKeycode g_globalTestImageKeycode;
