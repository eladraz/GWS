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
 * test_imageBackendApi.cpp
 *
 * Compile and inline-logic test of the image backend headers (GWS/imageBackend.h, GWS/script.h):
 * constants, defaults, the signatures of the backend functions (they must match cGwsLibraryOs
 * one to one) and the interfaces. Needs no window system and does not call anything that is
 * implemented in the library (the runtime tests are test_imageBackend.cpp).
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/imageBackend.h"
#include "GWS/script.h"
#include "GWS/exception.h"
#include "tests.h"

namespace
{

template <typename A, typename B> struct sameType { enum { value = 0 }; };
template <typename A> struct sameType<A, A> { enum { value = 1 }; };

// The image backend functions have the type of the cGwsLibraryOs ones (checked at compile time)
#define SAME_SIGNATURE(name) \
    typedef char sig_##name[sameType<decltype(&cGwsImageBackend::name), decltype(&cGwsLibraryOs::name)>::value ? 1 : -1]

SAME_SIGNATURE(pump);
SAME_SIGNATURE(hasPending);
SAME_SIGNATURE(getPollFd);
SAME_SIGNATURE(getWakeupFd);
SAME_SIGNATURE(wakeUp);
SAME_SIGNATURE(getNextTimerDue);
SAME_SIGNATURE(createSurface);
SAME_SIGNATURE(destroySurface);
SAME_SIGNATURE(showSurface);
SAME_SIGNATURE(setSurfaceTitle);
SAME_SIGNATURE(setSurfaceRect);
SAME_SIGNATURE(getSurfaceRect);
SAME_SIGNATURE(raiseSurface);
SAME_SIGNATURE(lowerSurface);
SAME_SIGNATURE(setSurfaceTransientFor);
SAME_SIGNATURE(grabInput);
SAME_SIGNATURE(ungrabInput);
SAME_SIGNATURE(focusSurface);
SAME_SIGNATURE(getSurfaceNativeHandle);
SAME_SIGNATURE(putSurfacePixels);
SAME_SIGNATURE(setSurfaceSizeLimits);
SAME_SIGNATURE(setSurfaceIcon);
SAME_SIGNATURE(getScreenSize);
SAME_SIGNATURE(queryPointer);

// A sink that records the calls (what the runner talks to)
class cRecordingSink : public cGwsInputSink
{
public:
    cRecordingSink() : moves(0), buttons(0), keys(0), wheels(0), advanced(0) {}
    virtual void movePointer(int32, int32) { moves++; }
    virtual void button(uint32, bool) { buttons++; }
    virtual void wheel(int32, bool) { wheels++; }
    virtual void key(uint32, bool, const char*) { keys++; }
    virtual void advanceMs(uint32 ms) { advanced += ms; }
    uint32 moves, buttons, keys, wheels, advanced;
};

class cCountingHandler : public cGwsScriptHandler
{
public:
    cCountingHandler() : calls(0) {}
    virtual GwsScriptResult onCommand(const cGwsScriptCommand&)
    {
        calls++;
        return GWS_SCRIPT_NOT_HANDLED;
    }
    uint32 calls;
};

}

class cTestImageBackendApi : public cTestObject
{
public:
    void test_options()
    {
        cGwsImageOptions o;
        TESTS_ASSERT_EQUAL(o.screenWidth, (uint32)1024);
        TESTS_ASSERT_EQUAL(o.screenHeight, (uint32)768);
        TESTS_ASSERT_EQUAL(o.desktopColor, (uint32)0);
        TESTS_ASSERT(o.virtualClock);
        TESTS_ASSERT_EQUAL((int)GWS_BACKEND_KIND_NATIVE, 0);
        TESTS_ASSERT_EQUAL((int)GWS_BACKEND_KIND_IMAGE, 1);
    }

    void test_constants()
    {
        TESTS_ASSERT_EQUAL(GWS_SURFACE_POPUP, 0x08);
        // The popup flag does not collide with the library mode flags
        TESTS_ASSERT_EQUAL(GWS_SURFACE_POPUP & (GWS_SURFACE_RESIZABLE | GWS_SURFACE_VISIBLE | GWS_SURFACE_BORDERLESS), 0);
        TESTS_ASSERT_EQUAL(GWS_IMAGE_CLOCK_START, 1000);
        TESTS_ASSERT_EQUAL(GWS_ERROR_SCRIPT, GWS_EXCEPTION_BASE + 7);
        TESTS_ASSERT_EQUAL(GWS_ERROR_IMAGE_IDLE, GWS_EXCEPTION_BASE + 8);
        TESTS_ASSERT_EQUAL((int)GWS_STEP_DONE, 0);
        TESTS_ASSERT_EQUAL((int)GWS_STEP_BLOCKED, 1);
        TESTS_ASSERT_EQUAL((int)GWS_STEP_FINISHED, 2);
        TESTS_ASSERT_EQUAL((int)GWS_SCRIPT_NOT_HANDLED, 0);
        TESTS_ASSERT_EQUAL((int)GWS_SCRIPT_HANDLED, 1);
        TESTS_ASSERT_EQUAL((int)GWS_SCRIPT_RETRY, 2);
    }

    void test_interfaces()
    {
        cRecordingSink sink;
        cGwsInputSink& s = sink;
        s.movePointer(1, 2);
        s.button(GWS_BUTTON_LEFT, true);
        s.key(0x41, true, "a");
        s.wheel(GWS_WHEEL_DELTA, false);
        s.advanceMs(25);
        TESTS_ASSERT_EQUAL(sink.moves, (uint32)1);
        TESTS_ASSERT_EQUAL(sink.buttons, (uint32)1);
        TESTS_ASSERT_EQUAL(sink.keys, (uint32)1);
        TESTS_ASSERT_EQUAL(sink.wheels, (uint32)1);
        TESTS_ASSERT_EQUAL(sink.advanced, (uint32)25);

        cCountingHandler handler;
        cGwsScriptCommand command;
        command.line = 3;
        command.name = cString(XSTL_STRING("snapshot"));
        TESTS_ASSERT_EQUAL((int)handler.onCommand(command), (int)GWS_SCRIPT_NOT_HANDLED);
        TESTS_ASSERT_EQUAL(handler.calls, (uint32)1);
        TESTS_ASSERT_EQUAL(command.args.getSize(), (uint32)0);

        cGwsScript script;
        TESTS_ASSERT_EQUAL(script.getCommandCount(), (uint32)0);
    }

    virtual void test()
    {
        test_options();
        test_constants();
        test_interfaces();
    }

    virtual cString getName() { return __FILE__; }
};

cTestImageBackendApi g_globalTestImageBackendApi;
