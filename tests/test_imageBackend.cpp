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
 * test_imageBackend.cpp
 *
 * Runtime tests of the headless image backend. They need no window system: run them
 * with DISPLAY unset (XSTL_TEST_FILTER=test_imageBackend.cpp)
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/os/os.h"
#include "xStl/except/exception.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/exception.h"
#include "GWS/imageBackend.h"
#include "GWS/script.h"
#include "GWS/imageSurface.h"
#include "GWS/application.h"
#include "xStl/os/file.h"
#include "xStl/stream/fileStream.h"
#include "Vision/image/imageBmp.h"
#include "tests.h"

namespace
{

// Expect the library error 'code' from 'command'
#define TESTS_GWS_THROWS(code, command)                    \
    {                                                      \
        bool thrown_ = false;                              \
        try { command; }                                   \
        catch (cGwsException& e_) {                        \
            thrown_ = (e_.getID() == (uint32)(code));      \
        }                                                  \
        TESTS_ASSERT(thrown_);                             \
    }

// Parse 'text' and expect a GWS_ERROR_SCRIPT whose message starts with 'prefix' (e.g. "line 2")
bool parseFails(const char* text, const char* prefix)
{
    cString message;
    bool thrown = false;
    try
    {
        cGwsScript script;
        script.parse(cString(text));
    }
    catch (cGwsException& e)
    {
        thrown = (e.getID() == (uint32)GWS_ERROR_SCRIPT);
        message = cString(e.getMessage());
    }
    cString head(prefix);
    return thrown && (message.left((int)head.length()) == head);
}

// The environment and the selection are back to the defaults (native, no size)
void resetSelection()
{
    cOS::setEnvironmentVariable("GWS_BACKEND", "", true);
    cOS::setEnvironmentVariable("GWS_IMAGE_SIZE", "", true);
    cGwsBackendSelect::clear();
}

// The kind and options that cGwsBackendSelect::resolve gives for 'name'
void resolveFor(const char* name, GwsBackendKind& kind, cGwsImageOptions& options)
{
    cGwsBackendSelect::resolve(cString(name), kind, options);
}


// Drain the queue into 'events'
void drainEvents(cArray<cGwsEvent>& events)
{
    cGwsEvent event;
    events.changeSize(0);
    while (cGwsLibrary::getEvent(event))
        events.append(event);
}

// The type of the i-th drained event
uint32 typeAt(const cArray<cGwsEvent>& events, uint32 i)
{
    return (i < events.getSize()) ? events[i].type : (uint32)GWS_EVENT_NONE;
}

// The red byte (B,G,R order) of the pixel (x,y) of a surface
uint8 redAt(GwsSurfaceId surface, uint32 x, uint32 y)
{
    cRasterSurface& raster = cGwsImageBackend::getSurfaceRaster(surface);
    return raster.rowPtr(y)[x * 4 + 2];
}

// Fill the whole client area of a surface with 0x00RRGGBB (defined below)
void fillSurface(GwsSurfaceId surface, uint32 color);

// The scene of the pointer tests: an 8x6 screen, desktop 0x00202020, A (1,1) 4x3 red below
// B (3,2) 4x3 green (created after A, so above it)
void startScene(GwsSurfaceId& a, GwsSurfaceId& b)
{
    cGwsImageOptions options;
    options.screenWidth = 8;
    options.screenHeight = 6;
    options.desktopColor = 0x00202020;
    cGwsBackendSelect::setImageOptions(options);
    cGwsLibrary::init("image");
    cGwsSurfaceParams params;
    params.x = 1;
    params.y = 1;
    params.width = 4;
    params.height = 3;
    params.flags = GWS_SURFACE_VISIBLE;
    a = cGwsLibrary::createSurface(params);
    params.x = 3;
    params.y = 2;
    b = cGwsLibrary::createSurface(params);
    fillSurface(a, 0x00FF0000);
    fillSurface(b, 0x0000FF00);
}

// Fill the whole client area of 'surface' with 0x00RRGGBB
void fillSurface(GwsSurfaceId surface, uint32 color)
{
    uint32 width = cGwsImageBackend::getSurfaceRaster(surface).getWidth();
    uint32 height = cGwsImageBackend::getSurfaceRaster(surface).getHeight();
    cArray<uint8> bits;
    bits.changeSize(width * height * 4);
    for (uint32 i = 0; i < width * height; i++)
    {
        bits[i * 4] = (uint8)(color & 0xFF);
        bits[i * 4 + 1] = (uint8)((color >> 8) & 0xFF);
        bits[i * 4 + 2] = (uint8)((color >> 16) & 0xFF);
        bits[i * 4 + 3] = 0;
    }
    cGwsLibrary::putSurfacePixels(surface, &bits[0], width * 4, 0, 0, width, height);
}

// The color (0x00RRGGBB) of the pixel (x,y) of a composed screen
uint32 colorAt(cRasterSurface& screen, uint32 x, uint32 y)
{
    const uint8* p = screen.rowPtr(y) + x * 4;
    return ((uint32)p[2] << 16) | ((uint32)p[1] << 8) | (uint32)p[0];
}

// The number of pixels of 'screen' with 'color'
uint32 countColor(cRasterSurface& screen, uint32 color)
{
    uint32 count = 0;
    for (uint32 y = 0; y < screen.getHeight(); y++)
    {
        for (uint32 x = 0; x < screen.getWidth(); x++)
        {
            if (colorAt(screen, x, y) == color)
                count++;
        }
    }
    return count;
}

// The i-th drained event is a pointer or key record of 'type' for 'surface' at client (x,y)
void expectEvent(const cArray<cGwsEvent>& events, uint32 i, uint32 type, GwsSurfaceId surface,
                 int32 x, int32 y)
{
    TESTS_ASSERT(i < events.getSize());
    if (i >= events.getSize())
        return;
    TESTS_ASSERT_EQUAL(events[i].type, type);
    TESTS_ASSERT_EQUAL(events[i].surface, surface);
    TESTS_ASSERT_EQUAL(events[i].x, x);
    TESTS_ASSERT_EQUAL(events[i].y, y);
}

// Run 'text' to the end on the image sink; 'handler' may be NULL
void runScript(const char* text, cGwsScriptHandler* handler)
{
    cGwsScript script;
    script.parse(cString(text));
    cGwsScriptRunner runner;
    runner.setHandler(handler);
    runner.load(script);
    runner.run();
}

// Run 'text' and expect a GWS_ERROR_SCRIPT whose message equals 'message'
bool scriptFails(const char* text, const char* message)
{
    cString got;
    bool thrown = false;
    try
    {
        runScript(text, NULL);
    }
    catch (cGwsException& e)
    {
        thrown = (e.getID() == (uint32)GWS_ERROR_SCRIPT);
        got = cString(e.getMessage());
    }
    return thrown && (got == cString(message));
}

// A handler that answers 'retry' for the first 'retries' commands named 'move' and never is idle when 'busy'
class cScriptTestHandler : public cGwsScriptHandler
{
public:
    cScriptTestHandler() : retries(0), snapshots(0), busy(false) {}
    virtual GwsScriptResult onCommand(const cGwsScriptCommand& command)
    {
        if (command.name == cString(XSTL_STRING("move")) && (retries > 0))
        {
            retries--;
            return GWS_SCRIPT_RETRY;
        }
        if (command.name == cString(XSTL_STRING("snapshot")))
        {
            snapshots++;
            return GWS_SCRIPT_HANDLED;
        }
        return GWS_SCRIPT_NOT_HANDLED;
    }
    virtual bool isIdle() { return !busy; }
    uint32 retries;
    uint32 snapshots;
    bool busy;
};

// Expected snapshot bytes of the 8x6 screen (desktop 0x00202020) with 'color' over x 1..4, y 1..3
void expectedSnapshot(uint32 color, uint8* bytes)
{
    const uint8 header[38] = { 0x42, 0x4D, 0xC6, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                               0x36, 0x00, 0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x08, 0x00,
                               0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x01, 0x00, 0x18, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x90, 0x00, 0x00, 0x00 };
    for (uint32 i = 0; i < 54; i++)
        bytes[i] = (i < 38) ? header[i] : 0;
    for (uint32 r = 0; r < 6; r++)
    {
        uint32 y = 5 - r;
        for (uint32 x = 0; x < 8; x++)
        {
            uint32 pixel = 0x00202020;
            if ((x >= 1) && (x <= 4) && (y >= 1) && (y <= 3))
                pixel = color;
            uint8* p = bytes + 54 + r * 24 + x * 3;
            p[0] = (uint8)(pixel & 0xFF);
            p[1] = (uint8)((pixel >> 8) & 0xFF);
            p[2] = (uint8)((pixel >> 16) & 0xFF);
        }
    }
}
}

// A cApplication that only records that it was started (the image backend must refuse it)
class cEdgeApp : public cApplication
{
public:
    cEdgeApp() : started(false) {}
    virtual void createSkin() {}
    virtual bool initInstance() { started = true; return true; }
    virtual void exitInstance() {}
    bool started;
};

class cTestImageBackend : public cTestObject
{
public:
    // Test 1: the selection rules and their order
    void test_select()
    {
        GwsBackendKind kind = GWS_BACKEND_KIND_IMAGE;
        cGwsImageOptions options;

        resetSelection();
        resolveFor("", kind, options);
        TESTS_ASSERT_EQUAL((int)kind, (int)GWS_BACKEND_KIND_NATIVE);

        resolveFor("image", kind, options);
        TESTS_ASSERT_EQUAL((int)kind, (int)GWS_BACKEND_KIND_IMAGE);
        TESTS_ASSERT_EQUAL(options.screenWidth, (uint32)1024);
        TESTS_ASSERT_EQUAL(options.screenHeight, (uint32)768);

        // Environment: GWS_BACKEND=image, GWS_IMAGE_SIZE=640x480
        cOS::setEnvironmentVariable("GWS_BACKEND", "image", true);
        cOS::setEnvironmentVariable("GWS_IMAGE_SIZE", "640x480", true);
        resolveFor("", kind, options);
        TESTS_ASSERT_EQUAL((int)kind, (int)GWS_BACKEND_KIND_IMAGE);
        TESTS_ASSERT_EQUAL(options.screenWidth, (uint32)640);
        TESTS_ASSERT_EQUAL(options.screenHeight, (uint32)480);

        // The display name beats the environment
        resolveFor("image:800x600", kind, options);
        TESTS_ASSERT_EQUAL((int)kind, (int)GWS_BACKEND_KIND_IMAGE);
        TESTS_ASSERT_EQUAL(options.screenWidth, (uint32)800);
        TESTS_ASSERT_EQUAL(options.screenHeight, (uint32)600);

        // The program's choice beats the display name
        cGwsBackendSelect::setKind(GWS_BACKEND_KIND_NATIVE);
        resolveFor("image", kind, options);
        TESTS_ASSERT_EQUAL((int)kind, (int)GWS_BACKEND_KIND_NATIVE);
        cGwsBackendSelect::clear();

        // Malformed sizes
        TESTS_GWS_THROWS(GWS_ERROR_UNSUPPORTED, resolveFor("image:0x5", kind, options));
        TESTS_GWS_THROWS(GWS_ERROR_UNSUPPORTED, resolveFor("image:abc", kind, options));
        TESTS_GWS_THROWS(GWS_ERROR_UNSUPPORTED, resolveFor("image:16385x5", kind, options));
        resetSelection();
    }

    // Test 9 (clock part): the virtual clock, the timers and the no-sleep waits
    void test_clock()
    {
        resetSelection();
        cGwsLibrary::init("image");
        TESTS_ASSERT_EQUAL(cGwsLibrary::nowMs(), (uint64)1000);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getPollFd(), -1);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getWakeupFd(), -1);

        cGwsImageBackend::getClock().advance(250);
        TESTS_ASSERT_EQUAL(cGwsLibrary::nowMs(), (uint64)1250);

        // A timer of 100 ms set at 1250 is due at 1350
        cGwsLibrary::setTimer(7, 100);
        cGwsLibrary::pumpEvents(false);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)0);
        cGwsImageBackend::getClock().advance(99);
        cGwsLibrary::pumpEvents(false);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)0);
        cGwsImageBackend::getClock().advance(1);
        cGwsLibrary::pumpEvents(false);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)1);
        cGwsEvent event;
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_TIMER);
        TESTS_ASSERT_EQUAL(event.timerId, (uint32)7);
        TESTS_ASSERT_EQUAL(event.timeMs, (uint64)1350);

        // A late timer queues one event, not one per missed tick
        cGwsImageBackend::getClock().advance(250);
        cGwsLibrary::pumpEvents(false);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)1);
        cGwsLibrary::clearEvents();

        // Without timers a finite wait advances the clock and returns at once
        cGwsLibrary::killTimer(7);
        uint64 before = cGwsLibrary::nowMs();
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(true, 500), (uint32)0);
        TESTS_ASSERT_EQUAL(cGwsLibrary::nowMs(), before + 500);
        // An infinite wait on an empty queue cannot be woken: it fails instead of hanging
        TESTS_GWS_THROWS(GWS_ERROR_IMAGE_IDLE, cGwsLibrary::waitEvent(event, GWS_WAIT_FOREVER));

        cGwsLibrary::shutdown();
        TESTS_ASSERT(!cGwsLibrary::isInitialized());
        resetSelection();
    }

    // Test 3 (stacking part): the order of the surfaces and the popup layer
    void test_stacking()
    {
        resetSelection();
        cGwsLibrary::init("image");
        cGwsSurfaceParams params;
        params.width = 4;
        params.height = 3;
        params.flags = GWS_SURFACE_VISIBLE;
        GwsSurfaceId s1 = cGwsLibrary::createSurface(params);
        GwsSurfaceId s2 = cGwsLibrary::createSurface(params);
        GwsSurfaceId s3 = cGwsLibrary::createSurface(params);
        GwsSurfaceId ids[8];
        uint32 count = cGwsImageBackend::getStackingOrder(ids, 8, false);
        TESTS_ASSERT_EQUAL(count, (uint32)3);
        TESTS_ASSERT(ids[0] == s1 && ids[1] == s2 && ids[2] == s3);

        cGwsLibrary::raiseSurface(s1);
        count = cGwsImageBackend::getStackingOrder(ids, 8, false);
        TESTS_ASSERT(ids[0] == s2 && ids[1] == s3 && ids[2] == s1);

        params.flags = GWS_SURFACE_VISIBLE | GWS_SURFACE_POPUP;
        GwsSurfaceId popup = cGwsLibrary::createSurface(params);
        count = cGwsImageBackend::getStackingOrder(ids, 8, false);
        TESTS_ASSERT_EQUAL(count, (uint32)4);
        TESTS_ASSERT(ids[0] == s2 && ids[1] == s3 && ids[2] == s1 && ids[3] == popup);
        TESTS_ASSERT(cGwsImageBackend::isSurfaceOverride(popup));
        TESTS_ASSERT(!cGwsImageBackend::isSurfaceOverride(s1));

        // Raising the top normal surface changes nothing; raising s2 moves it above s1
        cGwsLibrary::raiseSurface(s1);
        count = cGwsImageBackend::getStackingOrder(ids, 8, false);
        TESTS_ASSERT(ids[0] == s2 && ids[1] == s3 && ids[2] == s1 && ids[3] == popup);
        cGwsLibrary::raiseSurface(s2);
        count = cGwsImageBackend::getStackingOrder(ids, 8, false);
        TESTS_ASSERT(ids[0] == s3 && ids[1] == s1 && ids[2] == s2 && ids[3] == popup);

        // Hiding s3 removes it from the visible list only
        cGwsLibrary::showSurface(s3, false);
        count = cGwsImageBackend::getStackingOrder(ids, 8, true);
        TESTS_ASSERT_EQUAL(count, (uint32)3);
        TESTS_ASSERT(ids[0] == s1 && ids[1] == s2 && ids[2] == popup);
        count = cGwsImageBackend::getStackingOrder(ids, 8, false);
        TESTS_ASSERT_EQUAL(count, (uint32)4);
        TESTS_ASSERT(ids[0] == s3 && ids[1] == s1 && ids[2] == s2 && ids[3] == popup);

        // lowerSurface puts a surface at the bottom of its layer
        cGwsLibrary::lowerSurface(s2);
        count = cGwsImageBackend::getStackingOrder(ids, 8, false);
        TESTS_ASSERT(ids[0] == s2 && ids[1] == s3 && ids[2] == s1 && ids[3] == popup);

        cGwsLibrary::shutdown();
        resetSelection();
    }

    // Test 5: the surface events (EXPOSE, FOCUS, MOVE, RESIZE) and the pixels kept on resize
    void test_surface_events()
    {
        resetSelection();
        cGwsLibrary::init("image");
        // Pointer away from the surfaces: no ENTER is queued by their creation
        cGwsImageBackend::getInput().movePointer(700, 700);
        cGwsSurfaceParams params;
        params.width = 4;
        params.height = 3;
        params.flags = GWS_SURFACE_VISIBLE;
        cArray<cGwsEvent> events;
        GwsSurfaceId s = cGwsLibrary::createSurface(params);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)2);
        TESTS_ASSERT_EQUAL(typeAt(events, 0), (uint32)GWS_EVENT_EXPOSE);
        TESTS_ASSERT_EQUAL(events[0].width, (int32)4);
        TESTS_ASSERT_EQUAL(events[0].height, (int32)3);
        TESTS_ASSERT_EQUAL(typeAt(events, 1), (uint32)GWS_EVENT_FOCUS_IN);

        // Pixels: a red 4x3 surface, then the pattern is written
        uint8 red[4 * 3 * 4];
        for (uint32 i = 0; i < 4 * 3; i++)
        {
            red[i * 4] = 0x00;
            red[i * 4 + 1] = 0x00;
            red[i * 4 + 2] = 0xFF;
            red[i * 4 + 3] = 0x00;
        }
        cGwsLibrary::putSurfacePixels(s, red, 16, 0, 0, 4, 3);
        TESTS_ASSERT_EQUAL((uint32)redAt(s, 0, 0), (uint32)0xFF);

        // A move queues MOVE only, the size stays
        cGwsLibrary::setSurfaceRect(s, 5, 5, 4, 3);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)1);
        TESTS_ASSERT_EQUAL(typeAt(events, 0), (uint32)GWS_EVENT_MOVE);
        TESTS_ASSERT_EQUAL(events[0].x, (int32)5);
        TESTS_ASSERT_EQUAL(events[0].y, (int32)5);

        // A resize queues RESIZE then EXPOSE of the whole client; the overlap keeps its pixels
        cGwsLibrary::setSurfaceRect(s, 5, 5, 6, 4);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)2);
        TESTS_ASSERT_EQUAL(typeAt(events, 0), (uint32)GWS_EVENT_RESIZE);
        TESTS_ASSERT_EQUAL(events[0].width, (int32)6);
        TESTS_ASSERT_EQUAL(events[0].height, (int32)4);
        TESTS_ASSERT_EQUAL(typeAt(events, 1), (uint32)GWS_EVENT_EXPOSE);
        TESTS_ASSERT_EQUAL(events[1].width, (int32)6);
        TESTS_ASSERT_EQUAL(events[1].height, (int32)4);
        TESTS_ASSERT_EQUAL((uint32)redAt(s, 0, 0), (uint32)0xFF);
        TESTS_ASSERT_EQUAL((uint32)redAt(s, 5, 3), (uint32)0x00);

        // Hidden then shown: the focus leaves and comes back with EXPOSE
        cGwsLibrary::showSurface(s, false);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(typeAt(events, 0), (uint32)GWS_EVENT_FOCUS_OUT);
        cGwsLibrary::showSurface(s, true);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(typeAt(events, 0), (uint32)GWS_EVENT_EXPOSE);
        TESTS_ASSERT_EQUAL(typeAt(events, 1), (uint32)GWS_EVENT_FOCUS_IN);

        // Destroy: no event, the id is gone
        cGwsLibrary::destroySurface(s);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)0);
        TESTS_ASSERT(!cGwsLibrary::isSurface(s));

        cGwsLibrary::shutdown();
        resetSelection();
    }

    // Test 2 and the popup part of test 3: the composed pixels, the raise and the popup layer
    void test_compose()
    {
        GwsSurfaceId a = GWS_NO_SURFACE;
        GwsSurfaceId b = GWS_NO_SURFACE;
        startScene(a, b);
        cRasterSurface screen;
        cGwsImageBackend::composeScreen(screen);
        TESTS_ASSERT_EQUAL(colorAt(screen, 0, 0), (uint32)0x00202020);
        TESTS_ASSERT_EQUAL(colorAt(screen, 1, 1), (uint32)0x00FF0000);
        TESTS_ASSERT_EQUAL(colorAt(screen, 2, 2), (uint32)0x00FF0000);
        TESTS_ASSERT_EQUAL(colorAt(screen, 4, 1), (uint32)0x00FF0000);
        TESTS_ASSERT_EQUAL(colorAt(screen, 5, 1), (uint32)0x00202020);
        TESTS_ASSERT_EQUAL(colorAt(screen, 3, 2), (uint32)0x0000FF00);
        TESTS_ASSERT_EQUAL(colorAt(screen, 4, 2), (uint32)0x0000FF00);
        TESTS_ASSERT_EQUAL(colorAt(screen, 6, 4), (uint32)0x0000FF00);
        TESTS_ASSERT_EQUAL(colorAt(screen, 7, 5), (uint32)0x00202020);
        TESTS_ASSERT_EQUAL(countColor(screen, 0x0000FF00), (uint32)12);
        TESTS_ASSERT_EQUAL(countColor(screen, 0x00FF0000), (uint32)8);
        TESTS_ASSERT_EQUAL(countColor(screen, 0x00202020), (uint32)28);

        // Raising A puts its overlap with B on top
        cGwsLibrary::raiseSurface(a);
        cGwsImageBackend::composeScreen(screen);
        TESTS_ASSERT_EQUAL(colorAt(screen, 3, 2), (uint32)0x00FF0000);
        TESTS_ASSERT_EQUAL(countColor(screen, 0x00FF0000), (uint32)12);
        TESTS_ASSERT_EQUAL(countColor(screen, 0x0000FF00), (uint32)8);

        // A popup is composed above both; a hidden surface is not drawn
        cGwsSurfaceParams params;
        params.x = 3;
        params.y = 2;
        params.width = 1;
        params.height = 1;
        params.flags = GWS_SURFACE_VISIBLE | GWS_SURFACE_POPUP;
        GwsSurfaceId popup = cGwsLibrary::createSurface(params);
        fillSurface(popup, 0x000000FF);
        cGwsImageBackend::composeScreen(screen);
        TESTS_ASSERT_EQUAL(colorAt(screen, 3, 2), (uint32)0x000000FF);
        // B is hidden: A (raised above it) shows at (4,2), B is not drawn at all
        cGwsLibrary::showSurface(b, false);
        cGwsImageBackend::composeScreen(screen);
        TESTS_ASSERT_EQUAL(colorAt(screen, 4, 2), (uint32)0x00FF0000);
        TESTS_ASSERT_EQUAL(countColor(screen, 0x0000FF00), (uint32)0);
        TESTS_ASSERT_EQUAL(colorAt(screen, 3, 2), (uint32)0x000000FF);

        cGwsLibrary::shutdown();
        resetSelection();
    }

    // Test 4: the snapshot is a 198 byte 8x6 24 bpp BMP, bottom-up, rows of 24 bytes
    void test_snapshot()
    {
        GwsSurfaceId a = GWS_NO_SURFACE;
        GwsSurfaceId b = GWS_NO_SURFACE;
        startScene(a, b);
        const char* path = "out/imageBackend_t1.bmp";
        cGwsImageBackend::snapshot(cString(path));

        cFileStream file(cString(path), cFile::READ | cFile::SHARE_READ);
        uint8 bytes[256];
        uint32 length = file.read(bytes, sizeof(bytes));
        TESTS_ASSERT_EQUAL(length, (uint32)198);

        // The header: BM, size 198, offset 54, info 40, 8x6, 1 plane, 24 bpp, no compression, image size 144
        const uint8 header[38] = { 0x42, 0x4D, 0xC6, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                   0x36, 0x00, 0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x08, 0x00,
                                   0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x01, 0x00, 0x18, 0x00,
                                   0x00, 0x00, 0x00, 0x00, 0x90, 0x00, 0x00, 0x00 };
        for (uint32 i = 0; i < 38; i++)
            TESTS_ASSERT_EQUAL((uint32)bytes[i], (uint32)header[i]);
        for (uint32 i = 38; i < 54; i++)
            TESTS_ASSERT_EQUAL((uint32)bytes[i], (uint32)0);

        // Stored row r is the screen row y = 5 - r; each pixel is B, G, R
        for (uint32 r = 0; r < 6; r++)
        {
            uint32 y = 5 - r;
            for (uint32 x = 0; x < 8; x++)
            {
                uint32 color = 0x00202020;
                if ((x >= 1) && (x <= 4) && (y >= 1) && (y <= 3))
                    color = 0x00FF0000;
                if ((x >= 3) && (x <= 6) && (y >= 2) && (y <= 4))
                    color = 0x0000FF00;
                const uint8* p = bytes + 54 + r * 24 + x * 3;
                TESTS_ASSERT_EQUAL((uint32)p[0], color & 0xFF);
                TESTS_ASSERT_EQUAL((uint32)p[1], (color >> 8) & 0xFF);
                TESTS_ASSERT_EQUAL((uint32)p[2], (color >> 16) & 0xFF);
            }
        }

        // Vision reads it back with the same size and depth
        cFileStream in(cString(path), cFile::READ | cFile::SHARE_READ);
        cBMPImage image(in);
        TESTS_ASSERT_EQUAL(image.imageWidth, (uint32)8);
        TESTS_ASSERT_EQUAL(image.imageHeight, (uint32)6);
        TESTS_ASSERT_EQUAL((uint32)image.imageBitsPerPixel, (uint32)24);

        cGwsLibrary::shutdown();
        resetSelection();
    }

    // Test 6: pointer routing on the scene (A and B visible, focus A)
    void test_pointer()
    {
        GwsSurfaceId a = GWS_NO_SURFACE;
        GwsSurfaceId b = GWS_NO_SURFACE;
        startScene(a, b);
        cGwsInputSink& input = cGwsImageBackend::getInput();
        cArray<cGwsEvent> events;
        drainEvents(events);

        input.movePointer(4, 2);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)2);
        expectEvent(events, 0, GWS_EVENT_ENTER, b, 1, 0);
        expectEvent(events, 1, GWS_EVENT_MOUSE_MOVE, b, 1, 0);
        TESTS_ASSERT_EQUAL(events[1].rootX, (int32)4);
        TESTS_ASSERT_EQUAL(events[1].rootY, (int32)2);

        input.movePointer(2, 2);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)3);
        expectEvent(events, 0, GWS_EVENT_LEAVE, b, -1, 0);
        expectEvent(events, 1, GWS_EVENT_ENTER, a, 1, 1);
        expectEvent(events, 2, GWS_EVENT_MOUSE_MOVE, a, 1, 1);
        TESTS_ASSERT(cGwsImageBackend::surfaceAt(2, 2) == a);

        // The desktop gets no events, only the LEAVE of A
        input.movePointer(0, 0);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)1);
        expectEvent(events, 0, GWS_EVENT_LEAVE, a, -1, -1);

        // Clamped to the screen (8x6); no surface there
        input.movePointer(20, 20);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)0);
        int32 rootX = 0;
        int32 rootY = 0;
        uint32 buttons = 0;
        uint32 modifiers = 0;
        cGwsLibrary::queryPointer(rootX, rootY, buttons, modifiers);
        TESTS_ASSERT_EQUAL(rootX, (int32)7);
        TESTS_ASSERT_EQUAL(rootY, (int32)5);

        // A wheel over B: one notch away from the user
        input.movePointer(4, 2);
        drainEvents(events);
        input.wheel(-GWS_WHEEL_DELTA, false);
        drainEvents(events);
        expectEvent(events, 0, GWS_EVENT_WHEEL, b, 1, 0);
        TESTS_ASSERT_EQUAL(events[0].wheelDelta, (int32)-GWS_WHEEL_DELTA);

        // A disabled surface gets no pointer input: the move over B is dropped, the
        // crossing records (LEAVE, ENTER) are not input and still arrive
        cGwsLibrary::setSurfaceEnabled(b, false);
        input.movePointer(5, 3);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)0);
        input.movePointer(2, 2);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)3);
        expectEvent(events, 0, GWS_EVENT_LEAVE, b, -1, 0);
        expectEvent(events, 1, GWS_EVENT_ENTER, a, 1, 1);
        expectEvent(events, 2, GWS_EVENT_MOUSE_MOVE, a, 1, 1);
        cGwsLibrary::setSurfaceEnabled(b, true);

        cGwsLibrary::shutdown();
        resetSelection();
    }

    // Test 7: focus on click, the implicit grab and the explicit grab, and the no-focus case
    void test_grab_focus()
    {
        GwsSurfaceId a = GWS_NO_SURFACE;
        GwsSurfaceId b = GWS_NO_SURFACE;
        cGwsInputSink* input = &cGwsImageBackend::getInput();
        cArray<cGwsEvent> events;

        // A click over B: the focus moves to B before the press
        startScene(a, b);
        drainEvents(events);
        input->movePointer(4, 2);
        input->button(GWS_BUTTON_LEFT, true);
        input->button(GWS_BUTTON_LEFT, false);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)6);
        expectEvent(events, 0, GWS_EVENT_ENTER, b, 1, 0);
        expectEvent(events, 1, GWS_EVENT_MOUSE_MOVE, b, 1, 0);
        TESTS_ASSERT_EQUAL(typeAt(events, 2), (uint32)GWS_EVENT_FOCUS_OUT);
        TESTS_ASSERT_EQUAL(events[2].surface, a);
        TESTS_ASSERT_EQUAL(typeAt(events, 3), (uint32)GWS_EVENT_FOCUS_IN);
        TESTS_ASSERT_EQUAL(events[3].surface, b);
        TESTS_ASSERT_EQUAL(typeAt(events, 4), (uint32)GWS_EVENT_BUTTON_DOWN);
        TESTS_ASSERT_EQUAL(events[4].button, (uint32)GWS_BUTTON_LEFT);
        TESTS_ASSERT_EQUAL(events[4].buttons, (uint32)GWS_BUTTON_LEFT);
        expectEvent(events, 4, GWS_EVENT_BUTTON_DOWN, b, 1, 0);
        TESTS_ASSERT_EQUAL(typeAt(events, 5), (uint32)GWS_EVENT_BUTTON_UP);
        TESTS_ASSERT_EQUAL(events[5].buttons, (uint32)0);
        TESTS_ASSERT(cGwsImageBackend::getFocusSurface() == b);
        cGwsLibrary::shutdown();
        resetSelection();

        // A grab: the press on A keeps the focus, moves go to A outside its size, the release crosses
        startScene(a, b);
        drainEvents(events);
        input->movePointer(2, 2);
        input->button(GWS_BUTTON_LEFT, true);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)3);
        expectEvent(events, 0, GWS_EVENT_ENTER, a, 1, 1);
        expectEvent(events, 1, GWS_EVENT_MOUSE_MOVE, a, 1, 1);
        expectEvent(events, 2, GWS_EVENT_BUTTON_DOWN, a, 1, 1);
        TESTS_ASSERT(cGwsImageBackend::getGrabSurface() == a);
        input->movePointer(5, 3);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)1);
        expectEvent(events, 0, GWS_EVENT_MOUSE_MOVE, a, 4, 2);
        TESTS_ASSERT_EQUAL(events[0].rootX, (int32)5);
        TESTS_ASSERT_EQUAL(events[0].rootY, (int32)3);
        input->button(GWS_BUTTON_LEFT, false);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)3);
        expectEvent(events, 0, GWS_EVENT_BUTTON_UP, a, 4, 2);
        expectEvent(events, 1, GWS_EVENT_LEAVE, a, 4, 2);
        expectEvent(events, 2, GWS_EVENT_ENTER, b, 2, 1);
        TESTS_ASSERT(cGwsImageBackend::getGrabSurface() == GWS_NO_SURFACE);
        TESTS_ASSERT(cGwsImageBackend::getFocusSurface() == a);
        cGwsLibrary::shutdown();
        resetSelection();

        // A popup takes the press without taking the focus; keys still go to A
        startScene(a, b);
        cGwsSurfaceParams params;
        params.x = 0;
        params.y = 4;
        params.width = 2;
        params.height = 2;
        params.flags = GWS_SURFACE_VISIBLE | GWS_SURFACE_POPUP;
        GwsSurfaceId popup = cGwsLibrary::createSurface(params);
        drainEvents(events);
        input->movePointer(1, 5);
        input->button(GWS_BUTTON_LEFT, true);
        input->button(GWS_BUTTON_LEFT, false);
        drainEvents(events);
        expectEvent(events, events.getSize() - 2, GWS_EVENT_BUTTON_DOWN, popup, 1, 1);
        TESTS_ASSERT(cGwsImageBackend::getFocusSurface() == a);
        input->key(0x41, true, "a");
        drainEvents(events);
        TESTS_ASSERT_EQUAL(typeAt(events, 0), (uint32)GWS_EVENT_KEY_DOWN);
        TESTS_ASSERT_EQUAL(events[0].surface, a);
        cGwsLibrary::shutdown();
        resetSelection();

        // No focus: a click on the desktop and a key produce no event
        cGwsLibrary::init("image");
        input->movePointer(3, 3);
        input->button(GWS_BUTTON_LEFT, true);
        input->button(GWS_BUTTON_LEFT, false);
        input->key(0x41, true, "a");
        input->key(0x41, false, NULL);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)0);
        cGwsLibrary::shutdown();
        resetSelection();
    }

    // Test 8: the keys, the modifier state before each key, and typed text
    void test_keys()
    {
        GwsSurfaceId a = GWS_NO_SURFACE;
        GwsSurfaceId b = GWS_NO_SURFACE;
        startScene(a, b);
        cGwsInputSink* input = &cGwsImageBackend::getInput();
        cArray<cGwsEvent> events;
        drainEvents(events);

        // key A
        input->key(0x41, true, "a");
        input->key(0x41, false, NULL);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)2);
        // Key records carry the pointer in client coordinates of the focus surface (pointer at 0,0)
        expectEvent(events, 0, GWS_EVENT_KEY_DOWN, a, -1, -1);
        TESTS_ASSERT_EQUAL(events[0].vk, (uint32)0x41);
        TESTS_ASSERT_EQUAL(events[0].keysym, (uint32)0x61);
        TESTS_ASSERT_EQUAL(events[0].textLength, (uint32)1);
        TESTS_ASSERT_EQUAL(events[0].text[0], 'a');
        TESTS_ASSERT_EQUAL(events[0].modifiers, (uint32)0);
        TESTS_ASSERT_EQUAL(events[1].type, (uint32)GWS_EVENT_KEY_UP);
        TESTS_ASSERT_EQUAL(events[1].vk, (uint32)0x41);
        TESTS_ASSERT_EQUAL(events[1].modifiers, (uint32)0);

        // key A +shift+ctrl: the modifiers go down first and up last (reverse order)
        input->key(0x10, true, NULL);
        input->key(0x11, true, NULL);
        input->key(0x41, true, "\x01");
        input->key(0x41, false, NULL);
        input->key(0x11, false, NULL);
        input->key(0x10, false, NULL);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)6);
        TESTS_ASSERT_EQUAL(events[0].vk, (uint32)0x10);
        TESTS_ASSERT_EQUAL(events[0].modifiers, (uint32)0);
        TESTS_ASSERT_EQUAL(events[1].vk, (uint32)0x11);
        TESTS_ASSERT_EQUAL(events[1].modifiers, (uint32)GWS_MOD_SHIFT);
        TESTS_ASSERT_EQUAL(events[2].vk, (uint32)0x41);
        TESTS_ASSERT_EQUAL(events[2].keysym, (uint32)0x41);
        TESTS_ASSERT_EQUAL(events[2].textLength, (uint32)1);
        TESTS_ASSERT_EQUAL(events[2].text[0], (char)0x01);
        TESTS_ASSERT_EQUAL(events[2].modifiers, (uint32)(GWS_MOD_SHIFT | GWS_MOD_CONTROL));
        TESTS_ASSERT_EQUAL(events[3].modifiers, (uint32)(GWS_MOD_SHIFT | GWS_MOD_CONTROL));
        TESTS_ASSERT_EQUAL(events[4].modifiers, (uint32)(GWS_MOD_SHIFT | GWS_MOD_CONTROL));
        TESTS_ASSERT_EQUAL(events[5].modifiers, (uint32)GWS_MOD_SHIFT);
        int32 rootX = 0;
        int32 rootY = 0;
        uint32 buttons = 0;
        uint32 modifiers = 0;
        cGwsLibrary::queryPointer(rootX, rootY, buttons, modifiers);
        TESTS_ASSERT_EQUAL(modifiers, (uint32)0);

        // type "Hi": the upper case H carries shift for its own key only
        input->key(0x48, true, "H");
        input->key(0x48, false, NULL);
        input->key(0x49, true, "i");
        input->key(0x49, false, NULL);
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)4);
        TESTS_ASSERT_EQUAL(events[0].keysym, (uint32)0x48);
        TESTS_ASSERT_EQUAL(events[0].textLength, (uint32)1);
        TESTS_ASSERT_EQUAL(events[0].text[0], 'H');
        TESTS_ASSERT_EQUAL(events[0].modifiers, (uint32)GWS_MOD_SHIFT);
        TESTS_ASSERT_EQUAL(events[2].keysym, (uint32)0x69);
        TESTS_ASSERT_EQUAL(events[2].text[0], 'i');
        TESTS_ASSERT_EQUAL(events[2].modifiers, (uint32)0);

        cGwsLibrary::shutdown();
        resetSelection();
    }

    // Test 9 (sink part): the input sink advances the virtual clock and pumps; timers fire as in the clock test
    void test_sink_clock()
    {
        resetSelection();
        cGwsLibrary::init("image");
        cGwsInputSink& input = cGwsImageBackend::getInput();
        cGwsLibrary::setTimer(7, 100);
        input.advanceMs(99);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)0);
        input.advanceMs(1);
        cGwsEvent event;
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_TIMER);
        TESTS_ASSERT_EQUAL(event.timeMs, (uint64)1100);
        input.advanceMs(250);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)1);
        cGwsLibrary::shutdown();
        resetSelection();
    }

    // Test 10: the script grammar (parse only)
    void test_parser()
    {
        cGwsScript script;
        // Blank lines and comments are skipped, CRLF is accepted, the name is folded to lower case
        script.parse(XSTL_STRING("# c\n\n  \nMove 1 2\r\nclick 3 4 # x\n"));
        TESTS_ASSERT_EQUAL(script.getCommandCount(), (uint32)2);
        TESTS_ASSERT_EQUAL(script.getCommand(0).line, (uint32)4);
        TESTS_ASSERT(script.getCommand(0).name == cString(XSTL_STRING("move")));
        TESTS_ASSERT_EQUAL(script.getCommand(0).args.getSize(), (uint32)2);
        TESTS_ASSERT(script.getCommand(0).args[1] == cString(XSTL_STRING("2")));
        TESTS_ASSERT_EQUAL(script.getCommand(1).line, (uint32)5);
        TESTS_ASSERT(script.getCommand(1).name == cString(XSTL_STRING("click")));
        TESTS_ASSERT_EQUAL(script.getCommand(1).args.getSize(), (uint32)2);

        // Quotes group, escapes are decoded
        script.parse(XSTL_STRING("type \"a \\\"b\\\" \\x41\""));
        TESTS_ASSERT_EQUAL(script.getCommandCount(), (uint32)1);
        TESTS_ASSERT_EQUAL(script.getCommand(0).args.getSize(), (uint32)1);
        TESTS_ASSERT(script.getCommand(0).args[0] == cString(XSTL_STRING("a \"b\" A")));

        // Blanks collapse, '#' inside a token is text, an empty quote is an empty argument
        script.parse(XSTL_STRING("key  F1   +ctrl\nset a#b \"\"  "));
        TESTS_ASSERT_EQUAL(script.getCommandCount(), (uint32)2);
        TESTS_ASSERT_EQUAL(script.getCommand(0).args.getSize(), (uint32)2);
        TESTS_ASSERT(script.getCommand(0).args[0] == cString(XSTL_STRING("F1")));
        TESTS_ASSERT(script.getCommand(0).args[1] == cString(XSTL_STRING("+ctrl")));
        TESTS_ASSERT_EQUAL(script.getCommand(1).args.getSize(), (uint32)2);
        TESTS_ASSERT(script.getCommand(1).args[0] == cString(XSTL_STRING("a#b")));
        TESTS_ASSERT_EQUAL(script.getCommand(1).args[1].length(), (uint32)0);

        // Errors name the line
        TESTS_ASSERT(parseFails("move 1 2\ntype \"abc", "line 2"));
        TESTS_ASSERT(parseFails("type \"\\q\"", "line 1"));
    }

    // Test 11: the runner (steps, errors, handler, retry, wait-idle, quit) and the key names
    void test_runner()
    {
        GwsSurfaceId a = GWS_NO_SURFACE;
        GwsSurfaceId b = GWS_NO_SURFACE;
        startScene(a, b);

        // move / click / advance-ms / snapshot / quit over the scene
        cGwsScript script;
        script.parse(XSTL_STRING("move 4 2\nclick 4 2\nadvance-ms 10\nsnapshot out/imageBackend_runner.bmp\nquit\n"));
        cGwsScriptRunner runner;
        runner.load(script);
        runner.run();
        TESTS_ASSERT(runner.isFinished());
        TESTS_ASSERT_EQUAL(runner.getExecuted(), (uint32)5);
        cArray<cGwsEvent> events;
        drainEvents(events);
        bool quitQueued = false;
        for (uint32 i = 0; i < events.getSize(); i++)
            quitQueued = quitQueued || (events[i].type == GWS_EVENT_QUIT);
        TESTS_ASSERT(quitQueued);
        cGwsLibrary::shutdown();
        resetSelection();

        // The errors: unknown command, argument count
        TESTS_ASSERT(scriptFails("bogus", "line 1: unknown command 'bogus'"));
        TESTS_ASSERT(scriptFails("move 1", "line 1: 'move' needs 2 arguments"));
        TESTS_ASSERT(scriptFails("# c\nexpect-window \"x\"", "line 2: unknown command 'expect-window'"));

        // A handler sees every command first: RETRY blocks and repeats, HANDLED replaces the built-in
        startScene(a, b);
        cScriptTestHandler handler;
        handler.retries = 2;
        cGwsScript retryScript;
        retryScript.parse(XSTL_STRING("move 1 1\nsnapshot out/imageBackend_handled.bmp"));
        cGwsScriptRunner retried;
        retried.setHandler(&handler);
        retried.load(retryScript);
        TESTS_ASSERT_EQUAL((int)retried.step(), (int)GWS_STEP_BLOCKED);
        TESTS_ASSERT_EQUAL((int)retried.step(), (int)GWS_STEP_BLOCKED);
        TESTS_ASSERT_EQUAL((int)retried.step(), (int)GWS_STEP_DONE);
        TESTS_ASSERT_EQUAL(retried.getExecuted(), (uint32)1);
        TESTS_ASSERT_EQUAL((int)retried.step(), (int)GWS_STEP_DONE);
        TESTS_ASSERT_EQUAL(handler.snapshots, (uint32)1);
        TESTS_ASSERT(retried.isFinished());
        cGwsLibrary::shutdown();
        resetSelection();

        // wait-idle with an application that never goes idle: blocked, then run() gives up
        startScene(a, b);
        cScriptTestHandler busy;
        busy.busy = true;
        cGwsScript waitScript;
        waitScript.parse(XSTL_STRING("wait-idle"));
        cGwsScriptRunner waiting;
        waiting.setHandler(&busy);
        waiting.load(waitScript);
        for (uint32 i = 0; i < 10; i++)
            TESTS_ASSERT_EQUAL((int)waiting.step(), (int)GWS_STEP_BLOCKED);
        TESTS_ASSERT_EQUAL(waiting.getExecuted(), (uint32)0);
        bool gaveUp = false;
        try { waiting.run(); }
        catch (cGwsException& e) { gaveUp = (e.getID() == (uint32)GWS_ERROR_SCRIPT); }
        TESTS_ASSERT(gaveUp);
        cGwsLibrary::shutdown();
        resetSelection();

        // type "Hi" through the runner: the shifted H carries shift for its own key
        startScene(a, b);
        cArray<cGwsEvent> typed;
        drainEvents(typed);
        cGwsScript typeScript;
        typeScript.parse(XSTL_STRING("type \"Hi\""));
        cGwsScriptRunner typing;
        typing.load(typeScript);
        typing.run();
        drainEvents(typed);
        TESTS_ASSERT_EQUAL(typed.getSize(), (uint32)4);
        TESTS_ASSERT_EQUAL(typed[0].keysym, (uint32)0x48);
        TESTS_ASSERT_EQUAL(typed[0].modifiers, (uint32)GWS_MOD_SHIFT);
        TESTS_ASSERT_EQUAL(typed[2].keysym, (uint32)0x69);
        cGwsLibrary::shutdown();
        resetSelection();

        // parseVk: numbers, letters, names (case-insensitive), F keys, and rejects
        uint32 vk = 0;
        TESTS_ASSERT(cGwsScriptRunner::parseVk(cString(XSTL_STRING("A")), vk) && (vk == 0x41));
        TESTS_ASSERT(cGwsScriptRunner::parseVk(cString(XSTL_STRING("f12")), vk) && (vk == 0x7B));
        TESTS_ASSERT(cGwsScriptRunner::parseVk(cString(XSTL_STRING("0x1B")), vk) && (vk == 0x1B));
        TESTS_ASSERT(cGwsScriptRunner::parseVk(cString(XSTL_STRING("ctrl")), vk) && (vk == 0x11));
        TESTS_ASSERT(!cGwsScriptRunner::parseVk(cString(XSTL_STRING("VK_A")), vk));
    }

    // Test 12: the image window under GWS_BACKEND=image (environment choice) and, when a display
    // is reachable, the same window on the native backend
    void test_integration()
    {
        cOS::setEnvironmentVariable("GWS_BACKEND", "image", true);
        cGwsImageOptions options;
        options.screenWidth = 8;
        options.screenHeight = 6;
        options.desktopColor = 0x00202020;
        cGwsBackendSelect::setImageOptions(options);
        cGwsLibrary::init("");
        TESTS_ASSERT(cGwsImageBackend::isActive());
        cGwsSurfaceParams params;
        params.x = 1;
        params.y = 1;
        params.width = 4;
        params.height = 3;
        params.flags = GWS_SURFACE_VISIBLE;
        cImageSurfaceWindow window;
        window.create(params);
        window.getRaster().fillAll(0x00FF0000);

        // The EXPOSE queued by create() paints the raster onto the surface
        cArray<cGwsEvent> events;
        drainEvents(events);
        bool exposed = false;
        for (uint32 i = 0; i < events.getSize(); i++)
        {
            if ((events[i].type == GWS_EVENT_EXPOSE) && (events[i].surface == window.getSurface()))
                exposed = window.handleEvent(events[i]);
        }
        TESTS_ASSERT(exposed);

        // The snapshot shows the red rectangle at (1,1) 4x3 on the desktop
        const char* path = "out/imageBackend_integration.bmp";
        cGwsImageBackend::snapshot(cString(path));
        cFileStream file(cString(path), cFile::READ | cFile::SHARE_READ);
        uint8 bytes[256];
        TESTS_ASSERT_EQUAL(file.read(bytes, sizeof(bytes)), (uint32)198);
        uint8 expected[198];
        expectedSnapshot(0x00FF0000, expected);
        bool same = true;
        for (uint32 i = 0; i < 198; i++)
            same = same && (bytes[i] == expected[i]);
        TESTS_ASSERT(same);
        window.destroy();
        cGwsLibrary::shutdown();
        resetSelection();

#ifdef GWS_BACKEND_X11
        // The same window on the native backend (only when a display is reachable). Only the X11
        // backend implements the library mode natively.
        cString display;
        if (cOS::getEnvironmentVariable("DISPLAY", display) && (display.length() > 0))
        {
            cGwsLibrary::init("");
            cImageSurfaceWindow native;
            native.create(params);
            native.getRaster().fillAll(0x00FF0000);
            cGwsEvent event;
            TESTS_ASSERT(cGwsLibrary::waitEvent(event, 2000));
            TESTS_ASSERT(native.handleEvent(event));
            cGwsLibrary::shutdown();
        }
#endif
        resetSelection();
    }


    // Review additions: edges of compose, wake-up, key release, applications and script files
    void test_edges()
    {
        resetSelection();
        // 5x3 screen: BMP rows of 15 bytes are padded to 16 with zeros
        cGwsImageOptions options;
        options.screenWidth = 5;
        options.screenHeight = 3;
        options.desktopColor = 0x00102030;
        cGwsBackendSelect::setImageOptions(options);
        cGwsLibrary::init("image");
        cGwsSurfaceParams params;
        params.width = 4;
        params.height = 4;
        params.x = -2;
        params.y = -3;
        params.flags = GWS_SURFACE_VISIBLE;
        GwsSurfaceId left = cGwsLibrary::createSurface(params);
        fillSurface(left, 0x00FF0000);
        params.x = 3;
        params.y = 2;
        GwsSurfaceId right = cGwsLibrary::createSurface(params);
        fillSurface(right, 0x000000FF);
        cRasterSurface screen;
        cGwsImageBackend::composeScreen(screen);
        TESTS_ASSERT_EQUAL(colorAt(screen, 0, 0), (uint32)0x00FF0000);
        TESTS_ASSERT_EQUAL(colorAt(screen, 1, 0), (uint32)0x00FF0000);
        TESTS_ASSERT_EQUAL(colorAt(screen, 2, 0), (uint32)0x00102030);
        TESTS_ASSERT_EQUAL(colorAt(screen, 0, 1), (uint32)0x00102030);
        TESTS_ASSERT_EQUAL(colorAt(screen, 4, 2), (uint32)0x000000FF);
        TESTS_ASSERT_EQUAL(colorAt(screen, 3, 2), (uint32)0x000000FF);
        TESTS_ASSERT_EQUAL(colorAt(screen, 3, 1), (uint32)0x00102030);
        cGwsLibrary::showSurface(right, false);

        const char* path = "out/imageBackend_edges.bmp";
        cGwsImageBackend::snapshot(cString(path));
        cFileStream file(cString(path), cFile::READ | cFile::SHARE_READ);
        uint8 bytes[128];
        TESTS_ASSERT_EQUAL(file.read(bytes, sizeof(bytes)), (uint32)(54 + 16 * 3));
        // Stored row 0 is y=2 (desktop: B G R = 30 20 10); its pad byte is zero
        TESTS_ASSERT_EQUAL((uint32)bytes[54], (uint32)0x30);
        TESTS_ASSERT_EQUAL((uint32)bytes[54 + 14], (uint32)0x10);
        TESTS_ASSERT_EQUAL((uint32)bytes[54 + 15], (uint32)0);
        // Stored row 2 is y=0: pixel 0 red (00 00 FF)
        TESTS_ASSERT_EQUAL((uint32)bytes[54 + 32 + 2], (uint32)0xFF);
        TESTS_ASSERT_EQUAL((uint32)bytes[54 + 32], (uint32)0);

        // A pending wakeUp() makes an infinite wait return instead of IMAGE_IDLE
        cGwsLibrary::clearEvents();
        cGwsLibrary::wakeUp();
        cGwsEvent event;
        TESTS_ASSERT(cGwsLibrary::waitEvent(event, GWS_WAIT_FOREVER));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_WAKEUP);

        // Timers fire in due order
        cGwsLibrary::clearEvents();
        cGwsLibrary::setTimer(2, 20);
        cGwsLibrary::setTimer(1, 10);
        cGwsLibrary::setTimer(3, 20);
        cGwsImageBackend::getClock().advance(50);
        cGwsLibrary::pumpEvents(false);
        cArray<cGwsEvent> events;
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)3);
        TESTS_ASSERT_EQUAL(events[0].timerId, (uint32)1);
        TESTS_ASSERT_EQUAL(events[1].timerId, (uint32)2);
        TESTS_ASSERT_EQUAL(events[2].timerId, (uint32)3);
        cGwsLibrary::killTimer(1);
        cGwsLibrary::killTimer(2);
        cGwsLibrary::killTimer(3);

        // Typed shifted character: press and release report the same keysym; a stray release is dropped
        cGwsInputSink& input = cGwsImageBackend::getInput();
        cGwsLibrary::clearEvents();
        input.button(GWS_BUTTON_LEFT, false);
        input.key(0x48, true, "H");
        input.key(0x48, false, "");
        drainEvents(events);
        TESTS_ASSERT_EQUAL(events.getSize(), (uint32)2);
        TESTS_ASSERT_EQUAL(events[0].keysym, (uint32)0x48);
        TESTS_ASSERT_EQUAL(events[1].keysym, (uint32)0x48);
        TESTS_ASSERT_EQUAL(events[1].modifiers, (uint32)GWS_MOD_SHIFT);
        cGwsLibrary::shutdown();
        resetSelection();

        // The classic application cannot run on the image backend, and leaves no library behind
        cOS::setEnvironmentVariable("GWS_BACKEND", "image", true);
        {
            cEdgeApp app;
            TESTS_GWS_THROWS(GWS_ERROR_UNSUPPORTED, app.initialize(0, NULL));
            TESTS_ASSERT(!app.started);
            TESTS_ASSERT(!cGwsLibrary::isInitialized());
        }
        resetSelection();

        // parseFile: CRLF, comments, UTF-8
        {
            const char* text = "# c\r\nmove 1 2\r\ntype \"h\xC3\xA9\"  # x\r\n";
            cFileStream out(cString("out/imageBackend_script.gws"), cFile::WRITE | cFile::CREATE);
            out.pipeWrite((const uint8*)text, cString(text).length());
        }
        cGwsScript script;
        script.parseFile(cString("out/imageBackend_script.gws"));
        TESTS_ASSERT_EQUAL(script.getCommandCount(), (uint32)2);
        TESTS_ASSERT_EQUAL(script.getCommand(1).line, (uint32)3);
        TESTS_ASSERT_EQUAL(script.getCommand(1).args[0].length(), (uint32)2);
        TESTS_ASSERT_EQUAL((uint32)script.getCommand(1).args[0][1], (uint32)0xE9);
    }

    virtual void test()
    {
        test_edges();
        test_select();
        test_clock();
        test_stacking();
        test_surface_events();
        test_compose();
        test_snapshot();
        test_pointer();
        test_grab_focus();
        test_keys();
        test_sink_clock();
        test_parser();
        test_runner();
        test_integration();
    }

    virtual cString getName() { return __FILE__; }
};

cTestImageBackend g_globalTestImageBackend;
