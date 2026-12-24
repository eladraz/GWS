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

    virtual void test()
    {
        test_eventRecord();
        test_constants();
        test_surfaceParams();
        test_clock();
    }

    // Return the name of the module
    virtual cString getName() { return __FILE__; }
};

// Instance test object
cTestLibraryApi g_globalTestLibraryApi;
