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
 * test_scriptRelative.cpp
 *
 * The window-relative script commands of the image backend: move-rel, click-rel and dblclick-rel take
 * the client coordinates of the topmost visible window with the given title. Deterministic: the script
 * drives the image input, and the test reads the pointer and the queued button events back.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/event.h"
#include "GWS/exception.h"
#include "GWS/library.h"
#include "GWS/imageBackend.h"
#include "GWS/script.h"
#include "tests.h"

namespace
{

// Run the script step by step (the queue keeps the events) and return the last error text or ""
cString runSteps(const char* text, bool& failed)
{
    cGwsScript script;
    script.parse(cString(text));
    cGwsScriptRunner runner;
    runner.load(script);
    failed = false;
    try
    {
        while (runner.step() == GWS_STEP_DONE)
        {
        }
    }
    catch (cGwsException& e)
    {
        failed = true;
        return cString(e.getMessage());
    }
    return cString();
}

// The first BUTTON_DOWN in the queue (false when none)
bool firstButtonDown(cGwsEvent& out)
{
    cGwsEvent event;
    while (cGwsLibrary::getEvent(event))
    {
        if (event.type == GWS_EVENT_BUTTON_DOWN)
        {
            out = event;
            return true;
        }
    }
    return false;
}

}

class cTestScriptRelative : public cTestObject
{
public:
    void test_relative()
    {
        cGwsLibrary::init("image");
        cGwsSurfaceParams params;
        params.title = cString(XSTL_STRING("Editor"));
        params.flags = GWS_SURFACE_VISIBLE;
        GwsSurfaceId editor = cGwsLibrary::createSurface(params);
        cGwsLibrary::setSurfaceRect(editor, 100, 50, 64, 48);
        cGwsLibrary::clearEvents();

        // move-rel: the pointer goes to the client origin plus (x, y)
        bool failed = false;
        cString error = runSteps("move-rel \"Editor\" 5 6\n", failed);
        TESTS_ASSERT(!failed);
        int32 rootX = 0, rootY = 0;
        uint32 buttons = 0, modifiers = 0;
        cGwsLibrary::queryPointer(rootX, rootY, buttons, modifiers);
        TESTS_ASSERT_EQUAL(rootX, 105);
        TESTS_ASSERT_EQUAL(rootY, 56);

        // click-rel: a left click at the client point (7, 8); the event is client relative
        error = runSteps("click-rel \"Editor\" 7 8\n", failed);
        TESTS_ASSERT(!failed);
        cGwsEvent down;
        TESTS_ASSERT(firstButtonDown(down));
        TESTS_ASSERT(down.surface == editor);
        TESTS_ASSERT_EQUAL(down.x, 7);
        TESTS_ASSERT_EQUAL(down.y, 8);
        TESTS_ASSERT_EQUAL(down.rootX, 107);
        TESTS_ASSERT_EQUAL(down.rootY, 58);
        TESTS_ASSERT_EQUAL(down.button, (uint32)GWS_BUTTON_LEFT);

        // dblclick-rel: two presses; the origin follows the window when it moves
        cGwsLibrary::setSurfaceRect(editor, 200, 10, 64, 48);
        cGwsLibrary::clearEvents();
        error = runSteps("dblclick-rel \"Editor\" 1 2\n", failed);
        TESTS_ASSERT(!failed);
        cGwsEvent event;
        uint32 downs = 0;
        while (cGwsLibrary::getEvent(event))
        {
            if (event.type == GWS_EVENT_BUTTON_DOWN)
            {
                downs++;
                TESTS_ASSERT_EQUAL(event.rootX, 201);
                TESTS_ASSERT_EQUAL(event.rootY, 12);
            }
        }
        TESTS_ASSERT_EQUAL(downs, (uint32)2);

        // A right click on a numbered button: click-rel "title" x y right
        cGwsLibrary::clearEvents();
        error = runSteps("click-rel \"Editor\" 0 0 right\n", failed);
        TESTS_ASSERT(!failed);
        TESTS_ASSERT(firstButtonDown(down));
        TESTS_ASSERT_EQUAL(down.button, (uint32)GWS_BUTTON_RIGHT);
        cGwsLibrary::shutdown();
    }

    void test_errors()
    {
        cGwsLibrary::init("image");
        cGwsSurfaceParams params;
        params.title = cString(XSTL_STRING("Hidden"));
        GwsSurfaceId hidden = cGwsLibrary::createSurface(params);
        (void)hidden;
        bool failed = false;
        // No such title, and a hidden window is not a target
        cString error = runSteps("move-rel \"Nope\" 1 2\n", failed);
        TESTS_ASSERT(failed);
        TESTS_ASSERT(error == cString(XSTL_STRING("line 1: no visible window titled \"Nope\"")));
        error = runSteps("click-rel \"Hidden\" 1 2\n", failed);
        TESTS_ASSERT(failed);
        TESTS_ASSERT(error == cString(XSTL_STRING("line 1: no visible window titled \"Hidden\"")));
        // Bad arguments: missing coordinates, bad number, bad button, a button for move-rel
        error = runSteps("move-rel \"Hidden\" 1\n", failed);
        TESTS_ASSERT(failed);
        error = runSteps("move-rel \"Hidden\" x 2\n", failed);
        TESTS_ASSERT(failed);
        error = runSteps("move-rel \"Hidden\" 1 2 left\n", failed);
        TESTS_ASSERT(failed);
        error = runSteps("click-rel \"Hidden\" 1 2 nothing\n", failed);
        TESTS_ASSERT(failed);
        cGwsLibrary::shutdown();
    }

    virtual void test()
    {
        test_relative();
        test_errors();
    }

    virtual cString getName() { return __FILE__; }
};

cTestScriptRelative g_globalTestScriptRelative;
