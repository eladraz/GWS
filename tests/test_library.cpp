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
 * test_library.cpp
 *
 * Runtime tests of the library mode on the X11 backend: the window
 * system is driven through a second X connection, which injects input with
 * XSendEvent / XWarpPointer and reads nothing back. Run under an X server
 * (xvfb-run, or the DISPLAY of a running Xvfb): ctest does it for the tests of
 * this project. Compiled only for the X11 backend.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

// Xlib first (see GWS/UnixOS/x11Internal.h)
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <string.h>

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/stream/ioStream.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "xStl/os/thread.h"
#include "xStl/os/os.h"
#include "xStl/except/exception.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/exception.h"
#include "GWS/application.h"
#include "GWS/wnd.h"
#include "GWS/dc.h"
#include "GWS/color.h"
#include "GWS/skin.h"
#include "GWS/MotifStyle/skin.h"
#include "tests.h"

namespace
{

// A clock that moves only when the test says so (and never blocks)
class cManualClock : public cGwsClock
{
public:
    cManualClock() : m_now(1000) {}
    virtual uint64 nowMs() { return m_now; }
    virtual uint32 maxBlockMs(uint32) { return 0; }
    uint64 m_now;
};

// The second connection of the tests (set by the test object)
Display* g_helper = NULL;

// Initialize the library for one test and shut it down at its end
class cLibraryScope
{
public:
    cLibraryScope() { cGwsLibrary::init(); }
    ~cLibraryScope() { cGwsLibrary::shutdown(); }
};

// The X11 button numbers of the wheel and the side buttons (not in Xlib.h)
#define Button6  6
#define Button7  7
#define Button8  8
#define Button9  9

// Zero an XEvent (the fields the test does not set)
void zeroEvent(XEvent& event)
{
    unsigned char* bytes = (unsigned char*)&event;
    for (uint32 i = 0; i < sizeof(XEvent); i++)
        bytes[i] = 0;
}

// Send an event to a window of the library's connection and flush it
void sendEvent(XEvent& event, Window window, long mask)
{
    XSendEvent(g_helper, window, False, mask, &event);
    XSync(g_helper, False);
}

void injectMotion(Window w, int x, int y, int rootX, int rootY, unsigned int state)
{
    XEvent e;
    zeroEvent(e);
    e.type = MotionNotify;
    e.xmotion.window = w;
    e.xmotion.x = x;
    e.xmotion.y = y;
    e.xmotion.x_root = rootX;
    e.xmotion.y_root = rootY;
    e.xmotion.state = state;
    sendEvent(e, w, PointerMotionMask);
}

void injectButton(Window w, bool pressed, unsigned int button, int x, int y,
                  unsigned int state)
{
    XEvent e;
    zeroEvent(e);
    e.type = pressed ? ButtonPress : ButtonRelease;
    e.xbutton.window = w;
    e.xbutton.button = button;
    e.xbutton.x = x;
    e.xbutton.y = y;
    e.xbutton.x_root = x + 100;
    e.xbutton.y_root = y + 200;
    e.xbutton.state = state;
    e.xbutton.time = CurrentTime;
    sendEvent(e, w, pressed ? ButtonPressMask : ButtonReleaseMask);
}

void injectKey(Window w, bool pressed, KeyCode code, unsigned int state,
               Time time = CurrentTime)
{
    XEvent e;
    zeroEvent(e);
    e.type = pressed ? KeyPress : KeyRelease;
    e.xkey.window = w;
    e.xkey.keycode = code;
    e.xkey.state = state;
    e.xkey.x = 1;
    e.xkey.y = 2;
    e.xkey.x_root = 3;
    e.xkey.y_root = 4;
    e.xkey.time = time;
    sendEvent(e, w, pressed ? KeyPressMask : KeyReleaseMask);
}

void injectCrossing(Window w, bool enter, int x, int y, int mode, int detail)
{
    XEvent e;
    zeroEvent(e);
    e.type = enter ? EnterNotify : LeaveNotify;
    e.xcrossing.window = w;
    e.xcrossing.x = x;
    e.xcrossing.y = y;
    e.xcrossing.x_root = x + 100;
    e.xcrossing.y_root = y + 200;
    e.xcrossing.mode = mode;
    e.xcrossing.detail = detail;
    sendEvent(e, w, enter ? EnterWindowMask : LeaveWindowMask);
}

void injectFocus(Window w, bool in, int mode, int detail)
{
    XEvent e;
    zeroEvent(e);
    e.type = in ? FocusIn : FocusOut;
    e.xfocus.window = w;
    e.xfocus.mode = mode;
    e.xfocus.detail = detail;
    sendEvent(e, w, FocusChangeMask);
}

// A synthetic ConfigureNotify (root coordinates, as a window manager sends it)
void injectConfigure(Window w, int x, int y, int width, int height)
{
    XEvent e;
    zeroEvent(e);
    e.type = ConfigureNotify;
    e.xconfigure.event = w;
    e.xconfigure.window = w;
    e.xconfigure.x = x;
    e.xconfigure.y = y;
    e.xconfigure.width = width;
    e.xconfigure.height = height;
    e.xconfigure.border_width = 0;
    e.xconfigure.above = None;
    e.xconfigure.override_redirect = False;
    sendEvent(e, w, StructureNotifyMask);
}

// An Expose event of a series ('count' more follow)
void injectExpose(Window w, int x, int y, int width, int height, int count)
{
    XEvent e;
    zeroEvent(e);
    e.type = Expose;
    e.xexpose.window = w;
    e.xexpose.x = x;
    e.xexpose.y = y;
    e.xexpose.width = width;
    e.xexpose.height = height;
    e.xexpose.count = count;
    sendEvent(e, w, ExposureMask);
}

// WM_DELETE_WINDOW as a client message (the event mask is empty: the creator gets it)
void injectClose(Window w)
{
    XEvent e;
    zeroEvent(e);
    e.type = ClientMessage;
    e.xclient.window = w;
    e.xclient.message_type = XInternAtom(g_helper, "WM_PROTOCOLS", False);
    e.xclient.format = 32;
    e.xclient.data.l[0] = (long)XInternAtom(g_helper, "WM_DELETE_WINDOW", False);
    sendEvent(e, w, NoEventMask);
}

// Pump until nothing is left in the window system
void pumpAll()
{
    while (cGwsLibrary::pumpEvents(false) > 0)
    {
    }
}

// The top-level X window of this process with the WM_NAME 'name' (None if none)
Window findWindowNamed(const char* name)
{
    Window root = XDefaultRootWindow(g_helper);
    Window rootOut = None;
    Window parent = None;
    Window* children = NULL;
    unsigned int count = 0;
    Window result = None;
    if (!XQueryTree(g_helper, root, &rootOut, &parent, &children, &count))
        return None;
    for (unsigned int i = 0; i < count; i++)
    {
        char* title = NULL;
        if (XFetchName(g_helper, children[i], &title))
        {
            if ((title != NULL) && (strcmp(title, name) == 0))
                result = children[i];
            if (title != NULL)
                XFree(title);
        }
    }
    if (children != NULL)
        XFree(children);
    return result;
}

// Remove every queued event
void drain()
{
    pumpAll();
    cGwsLibrary::clearEvents();
}

// After the injection: the next event (exactly one must be queued)
void next(cGwsEvent& event)
{
    pumpAll();
    TESTS_ASSERT(cGwsLibrary::getQueuedCount() >= 1);
    TESTS_ASSERT(cGwsLibrary::getEvent(event));
}

// After the injection: nothing is queued
void none()
{
    pumpAll();
    TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)0);
}

// Wait for an event of 'type' (of 'surface' when not zero), false on timeout
bool waitFor(uint32 type, GwsSurfaceId surface, cGwsEvent& out, uint32 timeoutMs)
{
    uint64 start = cGwsLibrary::nowMs();
    for (;;)
    {
        uint64 elapsed = cGwsLibrary::nowMs() - start;
        if (elapsed >= timeoutMs)
            return false;
        cGwsEvent event;
        if (!cGwsLibrary::waitEvent(event, (uint32)(timeoutMs - elapsed)))
            return false;
        if ((event.type == type) &&
            ((surface == GWS_NO_SURFACE) || (event.surface == surface)))
        {
            out = event;
            return true;
        }
    }
}

GwsSurfaceId makeSurface(uint32 width, uint32 height, const char* title)
{
    cGwsSurfaceParams params;
    params.width = width;
    params.height = height;
    params.flags = GWS_SURFACE_RESIZABLE | GWS_SURFACE_VISIBLE;
    params.title = cString(title);
    return cGwsLibrary::createSurface(params);
}

// The first EXPOSE of a surface, so it is mapped and painted once
void waitMapped(GwsSurfaceId surface)
{
    cGwsEvent event;
    TESTS_ASSERT(waitFor(GWS_EVENT_EXPOSE, surface, event, 2000));
    drain();
}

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

// The thread of the wake up test: wakes the library after 50 ms
void* wakeLater(void*)
{
    cOS::sleepMillisecond(50);
    cGwsLibrary::wakeUp();
    return NULL;
}

// A window of the cApplication test: counts its paints
class cTestPaintWnd : public cWnd
{
public:
    cTestPaintWnd() : m_paints(0), m_sizes(0), m_width(0), m_height(0),
                      m_moves(0), m_x(0), m_y(0), m_raws(0), m_rawType(0),
                      m_rawButton(0), m_rawModifiers(0) {}
    virtual void onPaint(cDC& dc)
    {
        (void)dc;
        m_paints++;
    }
    // Size and origin changes, and the raw event hook
    virtual void onSize(guint width, guint height)
    {
        m_sizes++;
        m_width = width;
        m_height = height;
    }
    virtual void onMove(gint x, gint y)
    {
        m_moves++;
        m_x = x;
        m_y = y;
    }
    virtual void onRawEvent(const cGwsEvent& event)
    {
        m_raws++;
        m_rawType = event.type;
        m_rawButton = event.button;
        m_rawModifiers = event.modifiers;
    }
    uint32 m_paints;
    uint32 m_sizes;
    uint32 m_width;
    uint32 m_height;
    uint32 m_moves;
    gint   m_x;
    gint   m_y;
    uint32 m_raws;
    uint32 m_rawType;
    uint32 m_rawButton;
    uint32 m_rawModifiers;
};

// A cApplication in library mode: its own loop, counts exitInstance calls
class cTestApp : public cApplication
{
public:
    cTestApp() : m_exits(0), m_failInit(false), m_window(NULL) {}

    virtual void createSkin()
    {
        m_skin = cSmartPtr<cSkin>((cSkin*)(new cMotifSkin()));
    }

    virtual bool initInstance()
    {
        if (m_failInit)
            return false;
        cTestPaintWnd* window = new cTestPaintWnd();
        m_mainWindow = cSmartPtr<cWnd>(window);
        window->create(m_display, NULL, cString("library"),
                       cWnd::getCenterLocation(m_display, 200, 100),
                       cColor(255, 255, 255),
                       cWnd::GWS_WNDFLAGS_APPLICATION |
                       cWnd::GWS_WNDFLAGS_USEBACKGROUND);
        m_window = window;
        return true;
    }

    virtual void exitInstance()
    {
        m_exits++;
    }

    uint32 m_exits;
    bool m_failInit;
    cTestPaintWnd* m_window;
};

}

class cTestLibrary : public cTestObject
{
public:
    // 1. Life cycle
    void test_lifeCycle()
    {
        TESTS_ASSERT(!cGwsLibrary::isInitialized());
        TESTS_ASSERT(cGwsLibrary::init());
        TESTS_ASSERT(cGwsLibrary::isInitialized());
        TESTS_GWS_THROWS(GWS_ERROR_APPLICATION_INIT, cGwsLibrary::init());
        cGwsLibrary::shutdown();
        TESTS_ASSERT(!cGwsLibrary::isInitialized());
        cGwsLibrary::shutdown();
        TESTS_GWS_THROWS(GWS_ERROR_NOT_INITIALIZED, cGwsLibrary::pumpEvents(false));
        TESTS_ASSERT(cGwsLibrary::init());
        TESTS_ASSERT(cGwsLibrary::isInitialized());
        cGwsLibrary::shutdown();
    }

    // 2. Clock
    void test_clock()
    {
        cManualClock manual;
        manual.m_now = 1000;
        cGwsLibrary::setClock(&manual);
        TESTS_ASSERT_EQUAL(cGwsLibrary::nowMs(), (uint64)1000);
        manual.m_now = 1500;
        TESTS_ASSERT_EQUAL(cGwsLibrary::nowMs(), (uint64)1500);

        cGwsLibrary::setClock(NULL);
        cLibraryScope scope;
        cGwsEvent event;
        uint64 a = cGwsLibrary::nowMs();
        cGwsLibrary::waitEvent(event, 20);
        uint64 b = cGwsLibrary::nowMs();
        TESTS_ASSERT(b >= a + 15);
        TESTS_ASSERT(b < a + 500);

        // shutdown() restores the host clock
        cGwsLibrary::setClock(&manual);
        cGwsLibrary::shutdown();
        TESTS_ASSERT(cGwsLibrary::nowMs() != (uint64)1500);
    }

    // 3. Library timers on a manual clock (now = 1000)
    void test_timers()
    {
        cManualClock clock;
        clock.m_now = 1000;
        cGwsLibrary::setClock(&clock);
        cLibraryScope scope;
        cGwsEvent event;

        cGwsLibrary::setTimer(7, 100);
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(false), (uint32)0);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)0);
        clock.m_now = 1099;
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(false), (uint32)0);

        clock.m_now = 1100;
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(false), (uint32)1);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)1);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_TIMER);
        TESTS_ASSERT_EQUAL(event.timerId, (uint32)7);
        TESTS_ASSERT_EQUAL(event.timeMs, (uint64)1100);
        TESTS_ASSERT_EQUAL(event.surface, GWS_NO_SURFACE);

        // Late: one event, no catch up; the next tick is 1550
        clock.m_now = 1450;
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(false), (uint32)1);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)0);
        clock.m_now = 1549;
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(false), (uint32)0);
        clock.m_now = 1550;
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(false), (uint32)1);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));

        // killTimer removes the event that is queued but not read
        clock.m_now = 1650;
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(false), (uint32)1);
        cGwsLibrary::killTimer(7);
        TESTS_ASSERT(!cGwsLibrary::getEvent(event));

        // Two timers fire in due order
        clock.m_now = 2000;
        cGwsLibrary::setTimer(7, 100);
        cGwsLibrary::setTimer(8, 150);
        clock.m_now = 2200;
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(false), (uint32)2);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.timerId, (uint32)7);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.timerId, (uint32)8);
        cGwsLibrary::killTimer(7);
        cGwsLibrary::killTimer(8);

        // An interval of zero is one millisecond
        cGwsLibrary::setTimer(7, 0);
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(false), (uint32)0);
        clock.m_now = 2201;
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(false), (uint32)1);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.timerId, (uint32)7);
        cGwsLibrary::killTimer(7);
    }

    // 4. Wake up, from the same and from another thread, and quit
    void test_wakeUp()
    {
        cLibraryScope scope;
        cGwsEvent event;

        cGwsLibrary::wakeUp();
        cGwsLibrary::pumpEvents(false);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)1);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_WAKEUP);
        TESTS_ASSERT_EQUAL(event.surface, GWS_NO_SURFACE);

        cGwsLibrary::wakeUp();
        cGwsLibrary::wakeUp();
        cGwsLibrary::pumpEvents(false);
        TESTS_ASSERT(cGwsLibrary::getQueuedCount() >= 1);
        TESTS_ASSERT(cGwsLibrary::getQueuedCount() <= 2);
        cGwsLibrary::clearEvents();

        cThread thread;
        uint64 start = cGwsLibrary::nowMs();
        thread.execute(wakeLater, NULL);
        TESTS_ASSERT(cGwsLibrary::waitEvent(event, 2000));
        uint64 elapsed = cGwsLibrary::nowMs() - start;
        thread.wait();
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_WAKEUP);
        TESTS_ASSERT(elapsed >= 30);
        TESTS_ASSERT(elapsed < 1000);

        cGwsLibrary::requestQuit();
        cGwsLibrary::pumpEvents(false);
        bool sawQuit = false;
        while (cGwsLibrary::getEvent(event))
        {
            if (event.type == GWS_EVENT_QUIT)
                sawQuit = true;
        }
        TESTS_ASSERT(sawQuit);
    }

    // 5. Pump timing on the real clock
    void test_pumpTiming()
    {
        cLibraryScope scope;
        cGwsEvent event;
        drain();

        uint64 start = cGwsLibrary::nowMs();
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(true, 50), (uint32)0);
        uint64 elapsed = cGwsLibrary::nowMs() - start;
        TESTS_ASSERT(elapsed >= 45);
        TESTS_ASSERT(elapsed < 500);

        start = cGwsLibrary::nowMs();
        cGwsLibrary::pumpEvents(false);
        TESTS_ASSERT(cGwsLibrary::nowMs() - start < 20);

        TESTS_ASSERT(!cGwsLibrary::waitEvent(event, 30));

        // A virtual clock never blocks
        cManualClock clock;
        cGwsLibrary::setClock(&clock);
        TESTS_ASSERT_EQUAL(cGwsLibrary::pumpEvents(true, GWS_WAIT_FOREVER), (uint32)0);
        cGwsLibrary::setClock(NULL);
    }

    // 6. Surface life cycle
    void test_surfaces()
    {
        cLibraryScope scope;
        cGwsEvent event;

        GwsSurfaceId surface = makeSurface(200, 100, "library");
        TESTS_ASSERT(surface != GWS_NO_SURFACE);
        TESTS_ASSERT(cGwsLibrary::isSurface(surface));
        TESTS_ASSERT(waitFor(GWS_EVENT_EXPOSE, surface, event, 2000));
        TESTS_ASSERT(event.width > 0);
        TESTS_ASSERT(event.height > 0);
        drain();

        int32 x = 0;
        int32 y = 0;
        uint32 width = 0;
        uint32 height = 0;
        cGwsLibrary::getSurfaceRect(surface, x, y, width, height);
        TESTS_ASSERT_EQUAL(width, (uint32)200);
        TESTS_ASSERT_EQUAL(height, (uint32)100);

        cGwsLibrary::setSurfaceRect(surface, 10, 20, 300, 150);
        TESTS_ASSERT(waitFor(GWS_EVENT_RESIZE, surface, event, 2000));
        TESTS_ASSERT_EQUAL(event.width, (uint32)300);
        TESTS_ASSERT_EQUAL(event.height, (uint32)150);
        cGwsLibrary::getSurfaceRect(surface, x, y, width, height);
        TESTS_ASSERT_EQUAL(x, 10);
        TESTS_ASSERT_EQUAL(y, 20);
        TESTS_ASSERT_EQUAL(width, (uint32)300);
        TESTS_ASSERT_EQUAL(height, (uint32)150);

        uint32 screenWidth = 0;
        uint32 screenHeight = 0;
        cGwsLibrary::getScreenSize(screenWidth, screenHeight);
        TESTS_ASSERT_EQUAL(screenWidth, (uint32)DisplayWidth(g_helper, DefaultScreen(g_helper)));
        TESTS_ASSERT_EQUAL(screenHeight, (uint32)DisplayHeight(g_helper, DefaultScreen(g_helper)));

        // Two surfaces: distinct ids, and each event carries its own
        GwsSurfaceId second = makeSurface(120, 80, "second");
        TESTS_ASSERT(second != surface);
        TESTS_ASSERT(waitFor(GWS_EVENT_EXPOSE, second, event, 2000));
        TESTS_ASSERT_EQUAL(event.surface, second);

        cGwsLibrary::destroySurface(surface);
        TESTS_ASSERT(!cGwsLibrary::isSurface(surface));
        TESTS_GWS_THROWS(GWS_ERROR_BAD_SURFACE, cGwsLibrary::destroySurface(surface));
        cGwsLibrary::destroySurface(second);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)0);

        cGwsSurfaceParams bad;
        bad.width = 0;
        TESTS_GWS_THROWS(GWS_ERROR_BAD_SURFACE, cGwsLibrary::createSurface(bad));
    }

    // 7. Mouse injection
    void test_mouse()
    {
        cLibraryScope scope;
        cGwsEvent event;
        GwsSurfaceId surface = makeSurface(200, 100, "mouse");
        waitMapped(surface);
        Window w = (Window)cGwsLibrary::getSurfaceNativeHandle(surface);

        injectMotion(w, 5, 6, 105, 206, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_MOUSE_MOVE);
        TESTS_ASSERT_EQUAL(event.x, 5);
        TESTS_ASSERT_EQUAL(event.y, 6);
        TESTS_ASSERT_EQUAL(event.surface, surface);

        injectButton(w, true, Button1, 5, 6, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_BUTTON_DOWN);
        TESTS_ASSERT_EQUAL(event.button, (uint32)GWS_BUTTON_LEFT);
        TESTS_ASSERT_EQUAL(event.buttons, (uint32)GWS_BUTTON_LEFT);

        injectButton(w, false, Button1, 5, 6, Button1Mask);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_BUTTON_UP);
        TESTS_ASSERT_EQUAL(event.button, (uint32)GWS_BUTTON_LEFT);
        TESTS_ASSERT_EQUAL(event.buttons, (uint32)0);

        injectButton(w, true, Button2, 5, 6, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.button, (uint32)GWS_BUTTON_MIDDLE);
        TESTS_ASSERT_EQUAL(event.buttons, (uint32)GWS_BUTTON_MIDDLE);
        injectButton(w, false, Button2, 5, 6, Button2Mask);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_BUTTON_UP);

        injectButton(w, true, Button3, 5, 6, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.button, (uint32)GWS_BUTTON_RIGHT);
        TESTS_ASSERT_EQUAL(event.buttons, (uint32)GWS_BUTTON_RIGHT);
        injectButton(w, false, Button3, 5, 6, Button3Mask);
        next(event);

        // Left held, right pressed
        injectButton(w, true, Button1, 5, 6, 0);
        next(event);
        injectButton(w, true, Button3, 5, 6, Button1Mask);
        next(event);
        TESTS_ASSERT_EQUAL(event.buttons, (uint32)(GWS_BUTTON_LEFT | GWS_BUTTON_RIGHT));
        injectButton(w, false, Button3, 5, 6, Button1Mask | Button3Mask);
        next(event);
        injectButton(w, false, Button1, 5, 6, Button1Mask);
        next(event);
        TESTS_ASSERT_EQUAL(event.buttons, (uint32)0);

        // The wheel: a WHEEL event on press only, no button event
        injectButton(w, true, Button4, 5, 6, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_WHEEL);
        TESTS_ASSERT_EQUAL(event.wheelDelta, 120);
        TESTS_ASSERT_EQUAL(event.wheelHDelta, 0);
        injectButton(w, false, Button4, 5, 6, 0);
        none();

        injectButton(w, true, Button5, 5, 6, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.wheelDelta, -120);
        injectButton(w, false, Button5, 5, 6, 0);
        none();

        injectButton(w, true, Button6, 5, 6, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.wheelDelta, 0);
        TESTS_ASSERT_EQUAL(event.wheelHDelta, -120);
        injectButton(w, false, Button6, 5, 6, 0);
        none();

        injectButton(w, true, Button7, 5, 6, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.wheelHDelta, 120);
        injectButton(w, false, Button7, 5, 6, 0);
        none();

        // Buttons 8 and 9 (X1, X2): BUTTON events with their own bits
        injectButton(w, true, Button8, 5, 6, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_BUTTON_DOWN);
        TESTS_ASSERT_EQUAL(event.button, (uint32)GWS_BUTTON_X1);
        TESTS_ASSERT_EQUAL(event.buttons, (uint32)GWS_BUTTON_X1);
        injectButton(w, false, Button8, 5, 6, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_BUTTON_UP);
        TESTS_ASSERT_EQUAL(event.button, (uint32)GWS_BUTTON_X1);
        TESTS_ASSERT_EQUAL(event.buttons, (uint32)0);
        injectButton(w, true, Button9, 5, 6, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.button, (uint32)GWS_BUTTON_X2);
        TESTS_ASSERT_EQUAL(event.buttons, (uint32)GWS_BUTTON_X2);
        injectButton(w, false, Button9, 5, 6, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_BUTTON_UP);
        TESTS_ASSERT_EQUAL(event.buttons, (uint32)0);

        // Modifiers and the root coordinates
        injectMotion(w, 1, 2, 77, 88, ShiftMask | ControlMask | Mod1Mask | Mod4Mask);
        next(event);
        TESTS_ASSERT_EQUAL(event.modifiers, (uint32)0x0F);
        TESTS_ASSERT_EQUAL(event.rootX, 77);
        TESTS_ASSERT_EQUAL(event.rootY, 88);
        injectMotion(w, 1, 2, 77, 88, LockMask | Mod2Mask);
        next(event);
        TESTS_ASSERT_EQUAL(event.modifiers, (uint32)0x30);

        cGwsLibrary::destroySurface(surface);
    }

    // 8. Coalescing of mouse moves
    void test_coalescing()
    {
        cLibraryScope scope;
        cGwsEvent event;
        GwsSurfaceId surface = makeSurface(200, 100, "coalesce");
        waitMapped(surface);
        Window w = (Window)cGwsLibrary::getSurfaceNativeHandle(surface);

        // Three moves before one pump: one event, the last position
        injectMotion(w, 1, 1, 1, 1, 0);
        injectMotion(w, 2, 2, 2, 2, 0);
        injectMotion(w, 3, 3, 3, 3, 0);
        pumpAll();
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)1);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.x, 3);
        TESTS_ASSERT_EQUAL(event.y, 3);

        // A button in between: nothing is merged, the order is kept
        injectMotion(w, 1, 1, 1, 1, 0);
        injectButton(w, true, Button1, 1, 1, 0);
        injectMotion(w, 2, 2, 2, 2, 0);
        pumpAll();
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)3);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_MOUSE_MOVE);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_BUTTON_DOWN);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_MOUSE_MOVE);
        drain();

        // Moves of two surfaces are not merged
        GwsSurfaceId second = makeSurface(100, 100, "other");
        waitMapped(second);
        Window w2 = (Window)cGwsLibrary::getSurfaceNativeHandle(second);
        injectMotion(w, 4, 4, 4, 4, 0);
        injectMotion(w2, 5, 5, 5, 5, 0);
        pumpAll();
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)2);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.surface, surface);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.surface, second);
        drain();

        // The same rule for posted events
        cGwsEvent posted;
        posted.clear();
        posted.type = GWS_EVENT_MOUSE_MOVE;
        posted.surface = surface;
        posted.x = 1;
        cGwsLibrary::postEvent(posted);
        posted.x = 9;
        cGwsLibrary::postEvent(posted);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)1);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.x, 9);

        cGwsLibrary::destroySurface(second);
        cGwsLibrary::destroySurface(surface);
    }

    // 9a. Text and VK of the keysyms that XLookupString gives no text for:
    // a spare keycode is remapped to the keysym for the test, then restored
    void test_keyText()
    {
        cLibraryScope scope;
        cGwsEvent event;
        GwsSurfaceId surface = makeSurface(200, 100, "text");
        waitMapped(surface);
        Window w = (Window)cGwsLibrary::getSurfaceNativeHandle(surface);

        int minKeycode = 0;
        int maxKeycode = 0;
        XDisplayKeycodes(g_helper, &minKeycode, &maxKeycode);
        KeyCode spare = (KeyCode)maxKeycode;
        int perKeycode = 0;
        KeySym* original = XGetKeyboardMapping(g_helper, spare, 1, &perKeycode);
        TESTS_ASSERT(original != NULL);
        KeySym saved = original[0];
        XFree(original);

        struct cTextCase
        {
            KeySym keysym;
            const char* text;   // the expected UTF-8 bytes
            uint32 length;
        };
        cTextCase cases[] = {
            { 0x6C1,  "\xD0\xB0", 2 },        // Cyrillic_a
            { 0xCE0,  "\xD7\x90", 2 },        // Hebrew_aleph
            { 0x7E1,  "\xCE\xB1", 2 },        // Greek_alpha
            { 0x20AC, "\xE2\x82\xAC", 3 },   // EuroSign
        };
        for (uint32 c = 0; c < sizeof(cases) / sizeof(cases[0]); c++)
        {
            KeySym ks = cases[c].keysym;
            XChangeKeyboardMapping(g_helper, spare, 1, &ks, 1);
            XSync(g_helper, False);
            pumpAll();
            injectKey(w, true, spare, 0);
            next(event);
            TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_KEY_DOWN);
            TESTS_ASSERT_EQUAL(event.keysym, (uint32)ks);
            TESTS_ASSERT_EQUAL(event.textLength, cases[c].length);
            for (uint32 i = 0; i < cases[c].length; i++)
                TESTS_ASSERT_EQUAL((unsigned char)event.text[i], (unsigned char)cases[c].text[i]);
            TESTS_ASSERT_EQUAL(event.vk, (uint32)0);
            injectKey(w, false, spare, 0);
            drain();
        }

        // A keypad key: the VK, the KEYPAD flag and the character (XK_KP_Multiply is "*")
        KeySym kpMultiply = 0xFFAA;
        XChangeKeyboardMapping(g_helper, spare, 1, &kpMultiply, 1);
        XSync(g_helper, False);
        pumpAll();
        injectKey(w, true, spare, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.keysym, (uint32)0xFFAA);
        TESTS_ASSERT_EQUAL(event.vk, (uint32)0x6A);             // VK_MULTIPLY
        TESTS_ASSERT_EQUAL(event.flags & GWS_EVENT_KEYPAD, (uint32)GWS_EVENT_KEYPAD);
        // XLookupString gives the keypad character itself
        TESTS_ASSERT_EQUAL(event.textLength, (uint32)1);
        TESTS_ASSERT(event.text[0] == '*');
        injectKey(w, false, spare, 0);
        drain();

        // Restore the spare keycode
        XChangeKeyboardMapping(g_helper, spare, 1, &saved, 1);
        XSync(g_helper, False);
        pumpAll();
        cGwsLibrary::destroySurface(surface);
    }

    // 9b. Auto-repeat: a KeyRelease followed by a KeyPress with the same
    // keycode and time is not a release; the press is a KEY_DOWN with REPEAT
    void test_keyRepeat()
    {
        cLibraryScope scope;
        cGwsEvent event;
        GwsSurfaceId surface = makeSurface(200, 100, "repeat");
        waitMapped(surface);
        Window w = (Window)cGwsLibrary::getSurfaceNativeHandle(surface);
        KeyCode a = XKeysymToKeycode(g_helper, XK_a);

        // The first press is not a repeat
        injectKey(w, true, a, 0, 1000);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_KEY_DOWN);
        TESTS_ASSERT_EQUAL(event.flags & GWS_EVENT_REPEAT, (uint32)0);

        // Autorepeat: release and press with the same time give one REPEAT KEY_DOWN
        injectKey(w, false, a, 0, 1100);
        injectKey(w, true, a, 0, 1100);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_KEY_DOWN);
        TESTS_ASSERT_EQUAL(event.flags & GWS_EVENT_REPEAT, (uint32)GWS_EVENT_REPEAT);
        TESTS_ASSERT_EQUAL(event.keysym, (uint32)0x61);
        TESTS_ASSERT(event.text[0] == 'a');
        none();

        // A second autorepeat pair
        injectKey(w, false, a, 0, 1150);
        injectKey(w, true, a, 0, 1150);
        next(event);
        TESTS_ASSERT_EQUAL(event.flags & GWS_EVENT_REPEAT, (uint32)GWS_EVENT_REPEAT);
        none();

        // The real release: a KEY_UP, no REPEAT
        injectKey(w, false, a, 0, 1200);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_KEY_UP);
        TESTS_ASSERT_EQUAL(event.flags & GWS_EVENT_REPEAT, (uint32)0);

        // A release and a press at different times are two events, the press is not a repeat
        injectKey(w, false, a, 0, 1300);
        injectKey(w, true, a, 0, 1400);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_KEY_UP);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_KEY_DOWN);
        TESTS_ASSERT_EQUAL(event.flags & GWS_EVENT_REPEAT, (uint32)0);
        injectKey(w, false, a, 0, 1500);
        drain();

        // Modifier bits: Alt is Mod1, the Windows key is Mod4 (the state before the key)
        injectKey(w, true, a, Mod1Mask, 1600);
        next(event);
        TESTS_ASSERT_EQUAL(event.modifiers, (uint32)GWS_MOD_ALT);
        injectKey(w, false, a, Mod1Mask, 1601);
        drain();
        injectKey(w, true, a, Mod4Mask, 1602);
        next(event);
        TESTS_ASSERT_EQUAL(event.modifiers, (uint32)GWS_MOD_WIN);
        injectKey(w, false, a, Mod4Mask, 1603);
        drain();
        injectKey(w, true, a, Mod1Mask | Mod4Mask | ShiftMask, 1604);
        next(event);
        TESTS_ASSERT_EQUAL(event.modifiers, (uint32)(GWS_MOD_ALT | GWS_MOD_WIN | GWS_MOD_SHIFT));
        injectKey(w, false, a, 0, 1605);
        drain();

        cGwsLibrary::destroySurface(surface);
    }

    // 9. Keys
    void test_keys()
    {
        cLibraryScope scope;
        cGwsEvent event;
        GwsSurfaceId surface = makeSurface(200, 100, "keys");
        waitMapped(surface);
        Window w = (Window)cGwsLibrary::getSurfaceNativeHandle(surface);

        KeyCode a = XKeysymToKeycode(g_helper, XK_a);
        injectKey(w, true, a, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_KEY_DOWN);
        TESTS_ASSERT_EQUAL(event.keysym, (uint32)0x61);
        TESTS_ASSERT_EQUAL(event.scanCode, (uint32)a);
        TESTS_ASSERT_EQUAL(event.textLength, (uint32)1);
        TESTS_ASSERT(event.text[0] == 'a');
        TESTS_ASSERT(event.text[1] == 0);
        TESTS_ASSERT_EQUAL(event.vk, (uint32)0x41);

        injectKey(w, true, a, ShiftMask);
        next(event);
        TESTS_ASSERT_EQUAL(event.keysym, (uint32)0x41);
        TESTS_ASSERT(event.text[0] == 'A');
        TESTS_ASSERT_EQUAL(event.modifiers, (uint32)GWS_MOD_SHIFT);

        injectKey(w, false, a, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_KEY_UP);
        TESTS_ASSERT_EQUAL(event.keysym, (uint32)0x61);
        TESTS_ASSERT_EQUAL(event.textLength, (uint32)0);

        injectKey(w, true, XKeysymToKeycode(g_helper, XK_Left), 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.keysym, (uint32)0xFF51);
        TESTS_ASSERT_EQUAL(event.textLength, (uint32)0);

        injectKey(w, true, XKeysymToKeycode(g_helper, XK_Return), 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.textLength, (uint32)1);
        TESTS_ASSERT(event.text[0] == '\r');

        injectKey(w, true, a, ControlMask);
        next(event);
        TESTS_ASSERT_EQUAL(event.textLength, (uint32)1);
        TESTS_ASSERT_EQUAL(event.text[0], (char)0x01);

        // A press of Shift itself: the state before the key has no shift
        injectKey(w, true, XKeysymToKeycode(g_helper, XK_Shift_L), 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.keysym, (uint32)0xFFE1);
        TESTS_ASSERT_EQUAL(event.vk, (uint32)0x10);             // VK_SHIFT, not the sided code
        TESTS_ASSERT_EQUAL(event.modifiers, (uint32)0);

        // Latin-1 e-acute: the keymap of the server may not have it, so it is
        // put on a free keycode first
        KeySym eacute = XK_eacute;
        KeyCode eKey = XKeysymToKeycode(g_helper, XK_eacute);
        if (eKey == 0)
        {
            eKey = 250;
            XChangeKeyboardMapping(g_helper, eKey, 1, &eacute, 1);
            XSync(g_helper, False);
            pumpAll();
        }
        injectKey(w, true, eKey, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.keysym, (uint32)0xE9);
        TESTS_ASSERT_EQUAL(event.textLength, (uint32)2);
        TESTS_ASSERT_EQUAL((unsigned char)event.text[0], (unsigned char)0xC3);
        TESTS_ASSERT_EQUAL((unsigned char)event.text[1], (unsigned char)0xA9);

        cGwsLibrary::destroySurface(surface);
    }

    // 10. Window events
    void test_windowEvents()
    {
        cLibraryScope scope;
        cGwsEvent event;
        GwsSurfaceId surface = makeSurface(200, 100, "events");
        waitMapped(surface);
        Window w = (Window)cGwsLibrary::getSurfaceNativeHandle(surface);

        injectFocus(w, true, NotifyNormal, NotifyNonlinear);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_FOCUS_IN);
        injectFocus(w, false, NotifyNormal, NotifyNonlinear);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_FOCUS_OUT);

        injectCrossing(w, true, 3, 4, NotifyNormal, NotifyNonlinear);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_ENTER);
        TESTS_ASSERT_EQUAL(event.x, 3);
        TESTS_ASSERT_EQUAL(event.y, 4);
        injectCrossing(w, false, 3, 4, NotifyNormal, NotifyNonlinear);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_LEAVE);
        TESTS_ASSERT_EQUAL(event.x, 3);
        TESTS_ASSERT_EQUAL(event.y, 4);

        // A crossing caused by a grab is not reported
        injectCrossing(w, true, 3, 4, NotifyGrab, NotifyNonlinear);
        none();

        // An Expose series (count 2, 1, 0) is one EXPOSE with the bounding box
        injectExpose(w, 10, 20, 30, 40, 2);
        injectExpose(w, 100, 5, 10, 10, 1);
        none();
        injectExpose(w, 0, 50, 20, 20, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_EXPOSE);
        TESTS_ASSERT_EQUAL(event.x, 0);
        TESTS_ASSERT_EQUAL(event.y, 5);
        TESTS_ASSERT_EQUAL(event.width, (uint32)110);
        TESTS_ASSERT_EQUAL(event.height, (uint32)65);
        none();
        // The next series starts from scratch
        injectExpose(w, 7, 8, 9, 10, 0);
        next(event);
        TESTS_ASSERT_EQUAL(event.x, 7);
        TESTS_ASSERT_EQUAL(event.width, (uint32)9);

        injectClose(w);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_CLOSE);
        TESTS_ASSERT_EQUAL(event.surface, surface);
        TESTS_ASSERT(cGwsLibrary::isSurface(surface));

        // Synthetic ConfigureNotify: origin only is MOVE, size only is RESIZE
        cGwsSurfaceParams params;
        params.x = 50;
        params.y = 60;
        params.width = 200;
        params.height = 100;
        params.flags = GWS_SURFACE_RESIZABLE | GWS_SURFACE_VISIBLE;
        drain();
        GwsSurfaceId moved = cGwsLibrary::createSurface(params);
        waitMapped(moved);
        Window mw = (Window)cGwsLibrary::getSurfaceNativeHandle(moved);
        injectConfigure(mw, 70, 60, 200, 100);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_MOVE);
        TESTS_ASSERT_EQUAL(event.x, 70);
        TESTS_ASSERT_EQUAL(event.y, 60);
        none();

        injectConfigure(mw, 70, 60, 210, 110);
        next(event);
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_RESIZE);
        TESTS_ASSERT_EQUAL(event.width, (uint32)210);
        TESTS_ASSERT_EQUAL(event.height, (uint32)110);
        none();

        cGwsLibrary::destroySurface(moved);
        cGwsLibrary::destroySurface(surface);
    }

    // 11. postEvent and invalidateSurface
    void test_postAndInvalidate()
    {
        cLibraryScope scope;
        cGwsEvent event;
        GwsSurfaceId surface = makeSurface(200, 100, "post");
        waitMapped(surface);

        cGwsEvent key;
        key.clear();
        key.type = GWS_EVENT_KEY_DOWN;
        key.surface = surface;
        key.keysym = 0x61;
        key.scanCode = 38;
        key.x = 1;
        key.y = 2;
        key.rootX = 3;
        key.rootY = 4;
        key.modifiers = GWS_MOD_SHIFT;
        key.buttons = GWS_BUTTON_LEFT;
        key.textLength = 1;
        key.text[0] = 'a';
        key.flags = 0;
        key.timeMs = 0;
        uint64 before = cGwsLibrary::nowMs();
        cGwsLibrary::postEvent(key);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_KEY_DOWN);
        TESTS_ASSERT_EQUAL(event.surface, surface);
        TESTS_ASSERT_EQUAL(event.keysym, (uint32)0x61);
        TESTS_ASSERT_EQUAL(event.scanCode, (uint32)38);
        TESTS_ASSERT_EQUAL(event.x, 1);
        TESTS_ASSERT_EQUAL(event.y, 2);
        TESTS_ASSERT_EQUAL(event.rootX, 3);
        TESTS_ASSERT_EQUAL(event.rootY, 4);
        TESTS_ASSERT_EQUAL(event.modifiers, (uint32)GWS_MOD_SHIFT);
        TESTS_ASSERT_EQUAL(event.buttons, (uint32)GWS_BUTTON_LEFT);
        TESTS_ASSERT_EQUAL(event.textLength, (uint32)1);
        TESTS_ASSERT(event.text[0] == 'a');
        TESTS_ASSERT_EQUAL(event.flags, (uint32)GWS_EVENT_SYNTHETIC);
        TESTS_ASSERT(event.timeMs >= before);
        TESTS_ASSERT(event.timeMs <= cGwsLibrary::nowMs());

        // A time stamp that is set is kept
        key.timeMs = 12345;
        cGwsLibrary::postEvent(key);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.timeMs, (uint64)12345);

        // FIFO order
        cGwsEvent timer;
        timer.clear();
        timer.type = GWS_EVENT_TIMER;
        for (uint32 i = 0; i < 100; i++)
        {
            timer.timerId = i;
            cGwsLibrary::postEvent(timer);
        }
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)100);
        for (uint32 i = 0; i < 100; i++)
        {
            TESTS_ASSERT(cGwsLibrary::getEvent(event));
            TESTS_ASSERT_EQUAL(event.timerId, i);
        }

        // Invalidate: clipped to the client area; a whole area with no size
        drain();
        cGwsLibrary::invalidateSurface(surface, -10, -10, 50, 50);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.type, (uint32)GWS_EVENT_EXPOSE);
        TESTS_ASSERT_EQUAL(event.surface, surface);
        TESTS_ASSERT_EQUAL(event.x, 0);
        TESTS_ASSERT_EQUAL(event.y, 0);
        TESTS_ASSERT_EQUAL(event.width, (uint32)40);
        TESTS_ASSERT_EQUAL(event.height, (uint32)40);

        cGwsLibrary::invalidateSurface(surface, 0, 0, 0, 0);
        TESTS_ASSERT(cGwsLibrary::getEvent(event));
        TESTS_ASSERT_EQUAL(event.width, (uint32)200);
        TESTS_ASSERT_EQUAL(event.height, (uint32)100);

        // Outside of the client area: nothing
        cGwsLibrary::invalidateSurface(surface, 300, 300, 10, 10);
        TESTS_ASSERT_EQUAL(cGwsLibrary::getQueuedCount(), (uint32)0);

        cGwsLibrary::destroySurface(surface);
    }

    // 12. Pointer
    void test_pointer()
    {
        cLibraryScope scope;
        int32 x = 0;
        int32 y = 0;
        uint32 buttons = 0;
        uint32 modifiers = 0;
        cGwsLibrary::queryPointer(x, y, buttons, modifiers);
        TESTS_ASSERT(x >= 0);
        TESTS_ASSERT(x < DisplayWidth(g_helper, DefaultScreen(g_helper)));
        TESTS_ASSERT(y >= 0);
        TESTS_ASSERT(y < DisplayHeight(g_helper, DefaultScreen(g_helper)));

        XWarpPointer(g_helper, None, DefaultRootWindow(g_helper), 0, 0, 0, 0, 30, 40);
        XSync(g_helper, False);
        cGwsLibrary::queryPointer(x, y, buttons, modifiers);
        TESTS_ASSERT_EQUAL(x, 30);
        TESTS_ASSERT_EQUAL(y, 40);
        TESTS_ASSERT_EQUAL(buttons, (uint32)0);
    }

    // 13. The cApplication bridge
    // onSize, onMove and the raw event hook of a cWnd (in a cApplication)
    void test_wndHooks()
    {
        cTestApp app;
        TESTS_ASSERT(app.initialize(0, NULL));
        for (uint32 i = 0; i < 5; i++)
            app.pumpEvents(true, 20);
        cTestPaintWnd* w = app.m_window;
        Window xw = findWindowNamed("library");
        TESTS_ASSERT(xw != None);

        // onMove and onSize: a move and a resize of the window (no window manager)
        uint32 sizes = w->m_sizes;
        uint32 moves = w->m_moves;
        w->setWindowRect(cRect(10, 20, 310, 170));
        for (uint32 i = 0; i < 5; i++)
            app.pumpEvents(true, 20);
        TESTS_ASSERT(w->m_moves > moves);
        TESTS_ASSERT_EQUAL(w->m_x, 10);
        TESTS_ASSERT_EQUAL(w->m_y, 20);
        TESTS_ASSERT(w->m_sizes > sizes);
        TESTS_ASSERT_EQUAL(w->m_width, (uint32)300);
        TESTS_ASSERT_EQUAL(w->m_height, (uint32)150);

        // The raw hook is off by default: the callbacks still come
        TESTS_ASSERT(!cGwsLibrary::getRawEvents());
        uint32 raws = w->m_raws;
        injectButton(xw, true, Button1, 5, 6, 0);
        for (uint32 i = 0; i < 3; i++)
            app.pumpEvents(false);
        TESTS_ASSERT_EQUAL(w->m_raws, raws);

        // On: the same X event is a BUTTON_DOWN record before its callback
        cGwsLibrary::setRawEvents(true);
        TESTS_ASSERT(cGwsLibrary::getRawEvents());
        injectButton(xw, true, Button1, 5, 6, 0);
        for (uint32 i = 0; i < 3; i++)
            app.pumpEvents(false);
        TESTS_ASSERT_EQUAL(w->m_raws, raws + 1);
        TESTS_ASSERT_EQUAL(w->m_rawType, (uint32)GWS_EVENT_BUTTON_DOWN);
        TESTS_ASSERT_EQUAL(w->m_rawButton, (uint32)GWS_BUTTON_LEFT);
        injectKey(xw, true, XKeysymToKeycode(g_helper, XK_a), Mod4Mask, 2000);
        for (uint32 i = 0; i < 3; i++)
            app.pumpEvents(false);
        TESTS_ASSERT_EQUAL(w->m_rawType, (uint32)GWS_EVENT_KEY_DOWN);
        TESTS_ASSERT_EQUAL(w->m_rawModifiers, (uint32)GWS_MOD_WIN);
        cGwsLibrary::setRawEvents(false);
        app.shutdown();
    }

    void test_application()
    {
        {
            cTestApp app;
            TESTS_ASSERT(app.initialize(0, NULL));
            TESTS_ASSERT(app.isLibraryMode());
            TESTS_ASSERT(cGwsLibrary::isInitialized());
            TESTS_GWS_THROWS(GWS_ERROR_APPLICATION_INIT, app.initialize(0, NULL));

            for (uint32 i = 0; i < 5; i++)
                app.pumpEvents(true, 20);
            TESTS_ASSERT(app.m_window->m_paints > 0);

            // The library joins the application's connection
            TESTS_ASSERT(cGwsLibrary::init());
            cGwsLibrary::shutdown();
            TESTS_ASSERT(!cGwsLibrary::isInitialized());
            TESTS_ASSERT(cGwsLibraryOs::getPollFd() >= 0);

            app.shutdown();
            TESTS_ASSERT_EQUAL(app.m_exits, (uint32)1);
            TESTS_ASSERT(!app.isLibraryMode());
            TESTS_ASSERT(!cGwsLibrary::isInitialized());
            // The connection was opened by the application's cDisplay, not by the
            // library: it stays open, the wake up pipe is closed
            TESTS_ASSERT(cGwsLibraryOs::getPollFd() >= 0);
            TESTS_ASSERT_EQUAL(cGwsLibraryOs::getWakeupFd(), -1);
            app.shutdown();
            TESTS_ASSERT_EQUAL(app.m_exits, (uint32)1);
        }
        {
            // Closing the main window asks for the quit; the next
            // initialize() must not inherit the stopped loop
            cTestApp app;
            TESTS_ASSERT(app.initialize(0, NULL));
            TESTS_ASSERT(!app.isQuitRequested());
            app.m_window->close();
            cGwsEvent ev;
            bool quit = false;
            for (uint32 i = 0; (i < 5) && !quit; i++)
            {
                app.pumpEvents(true, 20);
                while (cGwsLibrary::getEvent(ev))
                    quit = quit || (ev.type == GWS_EVENT_QUIT);
            }
            TESTS_ASSERT(quit);
            TESTS_ASSERT(app.isQuitRequested());
            app.shutdown();
            TESTS_ASSERT(!app.isQuitRequested());

            TESTS_ASSERT(app.initialize(0, NULL));
            for (uint32 i = 0; i < 5; i++)
                app.pumpEvents(true, 20);
            TESTS_ASSERT(app.m_window->m_paints > 0);
            app.shutdown();
        }
        {
            cTestApp app;
            app.m_failInit = true;
            TESTS_ASSERT(!app.initialize(0, NULL));
            TESTS_ASSERT_EQUAL(app.m_exits, (uint32)1);
            TESTS_ASSERT(!app.isLibraryMode());
            TESTS_ASSERT(!cGwsLibrary::isInitialized());
        }
    }

    virtual void test()
    {
        g_helper = XOpenDisplay(NULL);
        if (g_helper == NULL)
        {
            cout << "SKIP: test_library: no X display" << endl;
            return;
        }

        test_lifeCycle();
        test_clock();
        test_timers();
        test_wakeUp();
        test_pumpTiming();
        test_surfaces();
        test_mouse();
        test_coalescing();
        test_keys();
        test_keyRepeat();
        test_keyText();
        test_windowEvents();
        test_postAndInvalidate();
        test_pointer();
        test_wndHooks();
        test_application();

        XCloseDisplay(g_helper);
        g_helper = NULL;
    }

    // Return the name of the module
    virtual cString getName() { return __FILE__; }
};

// Instance test object
cTestLibrary g_globalTestLibrary;
