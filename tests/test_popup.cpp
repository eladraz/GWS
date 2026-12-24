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
 * test_popup.cpp
 *
 * Popups and window control of the GWS library mode: override-redirect
 * image popups, transient (owned) windows, the pointer and keyboard grab of an open menu
 * (owner_events: a click outside the popup is reported to it), the input disable flag and the
 * stacking order. The X server is driven through a second connection; clicks are injected
 * with XTEST (libXtst is loaded at run time: this tree has no XTest headers). They need an
 * X server (run under with_xvfb). Only compiled for GWS_BACKEND_X11.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

// Xlib first (see GWS/UnixOS/x11Internal.h)
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/stream/ioStream.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/except/exception.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/imageSurface.h"
#include "GWS/exception.h"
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

// The second connection of the tests (opened by the test object)
Display* g_popupHelper = NULL;

// XTEST entry points, loaded from libXtst.so.6
typedef Bool (*xtestMotionFn)(Display*, int, int, int, unsigned long);
typedef Bool (*xtestButtonFn)(Display*, unsigned int, Bool, unsigned long);
xtestMotionFn g_xtestMotion = NULL;
xtestButtonFn g_xtestButton = NULL;

bool loadXTest()
{
    void* library = dlopen("libXtst.so.6", RTLD_NOW);
    if (library == NULL)
        return false;
    g_xtestMotion = (xtestMotionFn)dlsym(library, "XTestFakeMotionEvent");
    g_xtestButton = (xtestButtonFn)dlsym(library, "XTestFakeButtonEvent");
    return (g_xtestMotion != NULL) && (g_xtestButton != NULL);
}

// The X window of a surface on the server
Window nativeOf(GwsSurfaceId surface)
{
    return (Window)cGwsLibrary::getSurfaceNativeHandle(surface);
}

// Read events until one of 'type' for 'surface' arrives (others are skipped); false on timeout
bool waitFor(uint32 type, GwsSurfaceId surface, cGwsEvent& out, uint32 timeoutMs = 2000)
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
        if ((event.type == type) && (event.surface == surface))
        {
            out = event;
            return true;
        }
    }
}

// Create a surface with 'flags' and wait for its first EXPOSE (the window is mapped)
GwsSurfaceId makeSurface(int32 x, int32 y, uint32 width, uint32 height,
                         uint32 flags, GwsSurfaceId owner = GWS_NO_SURFACE)
{
    cGwsSurfaceParams params;
    params.x = x;
    params.y = y;
    params.width = width;
    params.height = height;
    params.flags = flags;
    params.transientFor = owner;
    params.title = cString("popup");
    GwsSurfaceId surface = cGwsLibrary::createSurface(params);
    cGwsEvent event;
    TESTS_ASSERT(waitFor(GWS_EVENT_EXPOSE, surface, event));
    return surface;
}

// The position of 'window' in the stacking order of the root (0 = bottom), -1 if absent
int stackIndex(Window window)
{
    Window root = None;
    Window parent = None;
    Window* children = NULL;
    unsigned int count = 0;
    int index = -1;
    if (XQueryTree(g_popupHelper, DefaultRootWindow(g_popupHelper), &root, &parent,
                   &children, &count))
    {
        for (unsigned int i = 0; i < count; i++)
        {
            if (children[i] == window)
                index = (int)i;
        }
        if (children != NULL)
            XFree(children);
    }
    return index;
}

// Send a synthetic (SendEvent) button press or release to 'window' from the helper
void sendButton(Window window, bool pressed, int x, int y)
{
    XEvent event;
    memset(&event, 0, sizeof(event));
    event.type = pressed ? ButtonPress : ButtonRelease;
    event.xbutton.window = window;
    event.xbutton.root = DefaultRootWindow(g_popupHelper);
    event.xbutton.subwindow = None;
    event.xbutton.time = CurrentTime;
    event.xbutton.x = x;
    event.xbutton.y = y;
    event.xbutton.x_root = x;
    event.xbutton.y_root = y;
    event.xbutton.state = 0;
    event.xbutton.button = Button1;
    event.xbutton.same_screen = True;
    XSendEvent(g_popupHelper, window, False,
               pressed ? ButtonPressMask : ButtonReleaseMask, &event);
}

// Send a synthetic key press of the letter 'a' to 'window' from the helper
void sendKeyA(Window window)
{
    XEvent event;
    memset(&event, 0, sizeof(event));
    event.type = KeyPress;
    event.xkey.window = window;
    event.xkey.root = DefaultRootWindow(g_popupHelper);
    event.xkey.subwindow = None;
    event.xkey.time = CurrentTime;
    event.xkey.x = 1;
    event.xkey.y = 1;
    event.xkey.x_root = 1;
    event.xkey.y_root = 1;
    event.xkey.state = 0;
    event.xkey.keycode = XKeysymToKeycode(g_popupHelper, XK_a);
    event.xkey.same_screen = True;
    XSendEvent(g_popupHelper, window, False, KeyPressMask, &event);
}

// Popups: override-redirect, the position on the screen, and the image kind
class cTestPopupFlags
{
public:
    void run()
    {
        cGwsLibrary::init();
        {
            GwsSurfaceId popup = makeSurface(300, 200, 100, 80,
                                             GWS_SURFACE_POPUP | GWS_SURFACE_VISIBLE);
            XWindowAttributes attributes;
            TESTS_ASSERT(XGetWindowAttributes(g_popupHelper, nativeOf(popup), &attributes));
            TESTS_ASSERT(attributes.override_redirect == True);

            int32 x = 0, y = 0;
            uint32 width = 0, height = 0;
            cGwsLibrary::getSurfaceRect(popup, x, y, width, height);
            TESTS_ASSERT_EQUAL(x, (int32)300);
            TESTS_ASSERT_EQUAL(y, (int32)200);
            TESTS_ASSERT_EQUAL(width, (uint32)100);
            TESTS_ASSERT_EQUAL(height, (uint32)80);

            // A moved popup keeps the flag and follows the screen coordinates
            cGwsLibrary::setSurfaceRect(popup, 40, 50, 120, 90);
            cGwsEvent event;
            TESTS_ASSERT(waitFor(GWS_EVENT_RESIZE, popup, event));
            cGwsLibrary::getSurfaceRect(popup, x, y, width, height);
            TESTS_ASSERT_EQUAL(x, (int32)40);
            TESTS_ASSERT_EQUAL(y, (int32)50);
            TESTS_ASSERT_EQUAL(width, (uint32)120);

            // A normal surface is managed (not override-redirect)
            GwsSurfaceId normal = makeSurface(10, 10, 200, 100, GWS_SURFACE_VISIBLE);
            TESTS_ASSERT(XGetWindowAttributes(g_popupHelper, nativeOf(normal), &attributes));
            TESTS_ASSERT(attributes.override_redirect == False);
            cGwsLibrary::destroySurface(normal);

            // The image-backed popup kind
            cImageSurfaceWindow image;
            cGwsSurfaceParams params;
            params.x = 300;
            params.y = 200;
            params.width = 64;
            params.height = 48;
            params.flags = GWS_SURFACE_POPUP | GWS_SURFACE_VISIBLE;
            image.create(params);
            TESTS_ASSERT(image.isPopup());
            cGwsEvent expose;
            TESTS_ASSERT(waitFor(GWS_EVENT_EXPOSE, image.getSurface(), expose));
            TESTS_ASSERT(XGetWindowAttributes(g_popupHelper, nativeOf(image.getSurface()), &attributes));
            TESTS_ASSERT(attributes.override_redirect == True);
            image.destroy();
            TESTS_ASSERT(!image.isPopup());
        }
        cGwsLibrary::shutdown();
    }
};

// Transient (owned) windows: XSetTransientForHint at creation and later
class cTestPopupTransient
{
public:
    void run()
    {
        cGwsLibrary::init();
        {
            GwsSurfaceId main = makeSurface(10, 10, 200, 100, GWS_SURFACE_VISIBLE);
            GwsSurfaceId dialog = makeSurface(50, 50, 120, 90, GWS_SURFACE_VISIBLE, main);
            Window owner = None;
            TESTS_ASSERT(XGetTransientForHint(g_popupHelper, nativeOf(dialog), &owner) != 0);
            TESTS_ASSERT(owner == nativeOf(main));

            // Removing the relation deletes the hint; setting it again restores it
            cGwsLibrary::setSurfaceTransientFor(dialog, GWS_NO_SURFACE);
            cGwsLibrary::pumpEvents(false);
            owner = None;
            TESTS_ASSERT(XGetTransientForHint(g_popupHelper, nativeOf(dialog), &owner) == 0);
            cGwsLibrary::setSurfaceTransientFor(dialog, main);
            cGwsLibrary::pumpEvents(false);
            owner = None;
            TESTS_ASSERT(XGetTransientForHint(g_popupHelper, nativeOf(dialog), &owner) != 0);
            TESTS_ASSERT(owner == nativeOf(main));

            // Unknown surfaces are refused
            TESTS_GWS_THROWS(GWS_ERROR_BAD_SURFACE, cGwsLibrary::setSurfaceTransientFor(dialog, 999999));
            TESTS_GWS_THROWS(GWS_ERROR_BAD_SURFACE, cGwsLibrary::setSurfaceTransientFor(999999, main));
        }
        cGwsLibrary::shutdown();
    }
};

// The pointer and keyboard grab of an open menu
class cTestPopupGrab
{
public:
    void run()
    {
        cGwsLibrary::init();
        {
            // An unmapped popup cannot take the grab (the server says GrabNotViewable)
            cGwsSurfaceParams hidden;
            hidden.x = 300;
            hidden.y = 200;
            hidden.width = 100;
            hidden.height = 80;
            hidden.flags = GWS_SURFACE_POPUP;
            GwsSurfaceId popup = cGwsLibrary::createSurface(hidden);
            TESTS_ASSERT(!cGwsLibrary::grabInput(popup));
            TESTS_ASSERT_EQUAL(cGwsLibrary::getInputCapture(), GWS_NO_SURFACE);
            cGwsLibrary::showSurface(popup, true);
            cGwsEvent event;
            TESTS_ASSERT(waitFor(GWS_EVENT_EXPOSE, popup, event));

            // While the menu is open, other clients cannot grab the pointer or the keyboard
            TESTS_ASSERT(cGwsLibrary::grabInput(popup));
            TESTS_ASSERT_EQUAL(cGwsLibrary::getInputCapture(), popup);
            Window root = DefaultRootWindow(g_popupHelper);
            TESTS_ASSERT_EQUAL(XGrabPointer(g_popupHelper, root, False, ButtonPressMask,
                                            GrabModeAsync, GrabModeAsync, None, None, CurrentTime),
                               (int)AlreadyGrabbed);
            TESTS_ASSERT_EQUAL(XGrabKeyboard(g_popupHelper, root, False,
                                             GrabModeAsync, GrabModeAsync, CurrentTime),
                               (int)AlreadyGrabbed);

            // Released on close: the other client gets both grabs
            cGwsLibrary::releaseInput();
            TESTS_ASSERT_EQUAL(cGwsLibrary::getInputCapture(), GWS_NO_SURFACE);
            TESTS_ASSERT_EQUAL(XGrabPointer(g_popupHelper, root, False, ButtonPressMask,
                                            GrabModeAsync, GrabModeAsync, None, None, CurrentTime),
                               (int)GrabSuccess);
            XUngrabPointer(g_popupHelper, CurrentTime);
            TESTS_ASSERT_EQUAL(XGrabKeyboard(g_popupHelper, root, False,
                                             GrabModeAsync, GrabModeAsync, CurrentTime),
                               (int)GrabSuccess);
            XUngrabKeyboard(g_popupHelper, CurrentTime);
            XSync(g_popupHelper, False);

            // Destroying the grabbing surface releases the grab
            TESTS_ASSERT(cGwsLibrary::grabInput(popup));
            cGwsLibrary::destroySurface(popup);
            TESTS_ASSERT_EQUAL(cGwsLibrary::getInputCapture(), GWS_NO_SURFACE);
            TESTS_ASSERT_EQUAL(XGrabPointer(g_popupHelper, root, False, ButtonPressMask,
                                            GrabModeAsync, GrabModeAsync, None, None, CurrentTime),
                               (int)GrabSuccess);
            XUngrabPointer(g_popupHelper, CurrentTime);
            XSync(g_popupHelper, False);

            // Shutdown releases a grab still held
            GwsSurfaceId again = makeSurface(300, 200, 100, 80, GWS_SURFACE_POPUP | GWS_SURFACE_VISIBLE);
            TESTS_ASSERT(cGwsLibrary::grabInput(again));
        }
        cGwsLibrary::shutdown();
        TESTS_ASSERT_EQUAL(XGrabPointer(g_popupHelper, DefaultRootWindow(g_popupHelper), False,
                                        ButtonPressMask, GrabModeAsync, GrabModeAsync,
                                        None, None, CurrentTime), (int)GrabSuccess);
        XUngrabPointer(g_popupHelper, CurrentTime);
        XSync(g_popupHelper, False);
    }
};

// A click outside the grabbing popup is reported to the popup, with coordinates relative to it
class cTestPopupClickOutside
{
public:
    void run()
    {
        if (!loadXTest())
        {
            // Without libXtst there is no way to inject a real pointer click
            fprintf(stderr, "SKIP: libXtst.so.6 not available, click outside not tested\n");
            return;
        }

        cGwsLibrary::init();
        {
            GwsSurfaceId popup = makeSurface(300, 200, 100, 80, GWS_SURFACE_POPUP | GWS_SURFACE_VISIBLE);
            TESTS_ASSERT(cGwsLibrary::grabInput(popup));

            // Outside: root (50, 50) is 250, 150 left and above the popup
            g_xtestMotion(g_popupHelper, -1, 50, 50, 0);
            g_xtestButton(g_popupHelper, 1, True, 0);
            XFlush(g_popupHelper);
            cGwsEvent down;
            TESTS_ASSERT(waitFor(GWS_EVENT_BUTTON_DOWN, popup, down));
            TESTS_ASSERT_EQUAL(down.surface, popup);
            TESTS_ASSERT_EQUAL(down.x, (int32)-250);
            TESTS_ASSERT_EQUAL(down.y, (int32)-150);
            TESTS_ASSERT_EQUAL(down.rootX, (int32)50);
            TESTS_ASSERT_EQUAL(down.rootY, (int32)50);
            TESTS_ASSERT_EQUAL(down.button, (uint32)GWS_BUTTON_LEFT);
            g_xtestButton(g_popupHelper, 1, False, 0);
            XFlush(g_popupHelper);
            cGwsEvent up;
            TESTS_ASSERT(waitFor(GWS_EVENT_BUTTON_UP, popup, up));
            TESTS_ASSERT_EQUAL(up.x, (int32)-250);

            // Inside: the popup's own coordinates
            g_xtestMotion(g_popupHelper, -1, 320, 220, 0);
            g_xtestButton(g_popupHelper, 1, True, 0);
            XFlush(g_popupHelper);
            cGwsEvent inside;
            TESTS_ASSERT(waitFor(GWS_EVENT_BUTTON_DOWN, popup, inside));
            TESTS_ASSERT_EQUAL(inside.x, (int32)20);
            TESTS_ASSERT_EQUAL(inside.y, (int32)20);
            g_xtestButton(g_popupHelper, 1, False, 0);
            XFlush(g_popupHelper);
            TESTS_ASSERT(waitFor(GWS_EVENT_BUTTON_UP, popup, up));

            cGwsLibrary::releaseInput();
        }
        cGwsLibrary::shutdown();
    }
};

// The disable flag: the pump drops the input of a disabled surface, but not its EXPOSE
class cTestPopupDisabled
{
public:
    void run()
    {
        cGwsLibrary::init();
        {
            GwsSurfaceId surface = makeSurface(10, 10, 200, 100, GWS_SURFACE_VISIBLE);
            Window window = nativeOf(surface);
            TESTS_ASSERT(cGwsLibrary::isSurfaceEnabled(surface));
            cGwsLibrary::setSurfaceEnabled(surface, false);
            TESTS_ASSERT(!cGwsLibrary::isSurfaceEnabled(surface));

            // Input sent by the server (button, key, motion) and posted input are dropped
            sendButton(window, true, 5, 6);
            sendButton(window, false, 5, 6);
            sendKeyA(window);
            XSync(g_popupHelper, False);
            cGwsEvent posted;
            posted.clear();
            posted.type = GWS_EVENT_KEY_DOWN;
            posted.surface = surface;
            cGwsLibrary::postEvent(posted);

            // Expose still arrives, and nothing else of the input
            cGwsLibrary::invalidateSurface(surface, 0, 0, 0, 0);
            uint32 exposes = 0;
            uint32 inputs = 0;
            uint64 start = cGwsLibrary::nowMs();
            for (;;)
            {
                cGwsEvent event;
                uint64 elapsed = cGwsLibrary::nowMs() - start;
                if ((elapsed >= 300) || !cGwsLibrary::waitEvent(event, (uint32)(300 - elapsed)))
                    break;
                if (event.surface != surface)
                    continue;
                if (event.type == GWS_EVENT_EXPOSE)
                    exposes++;
                if ((event.type == GWS_EVENT_BUTTON_DOWN) || (event.type == GWS_EVENT_BUTTON_UP) ||
                    (event.type == GWS_EVENT_KEY_DOWN) || (event.type == GWS_EVENT_KEY_UP) ||
                    (event.type == GWS_EVENT_MOUSE_MOVE))
                {
                    inputs++;
                }
            }
            TESTS_ASSERT(exposes >= 1);
            TESTS_ASSERT_EQUAL(inputs, (uint32)0);

            // Enabled again: the same input is delivered
            cGwsLibrary::setSurfaceEnabled(surface, true);
            TESTS_ASSERT(cGwsLibrary::isSurfaceEnabled(surface));
            sendButton(window, true, 5, 6);
            XSync(g_popupHelper, False);
            cGwsEvent down;
            TESTS_ASSERT(waitFor(GWS_EVENT_BUTTON_DOWN, surface, down));
            TESTS_ASSERT_EQUAL(down.x, (int32)5);

            TESTS_GWS_THROWS(GWS_ERROR_BAD_SURFACE, cGwsLibrary::setSurfaceEnabled(999999, false));
        }
        cGwsLibrary::shutdown();
    }
};

// Stacking: raise and lower, as the server's stacking order of the root children
class cTestPopupStacking
{
public:
    void run()
    {
        cGwsLibrary::init();
        {
            GwsSurfaceId a = makeSurface(10, 10, 100, 100, GWS_SURFACE_VISIBLE);
            GwsSurfaceId b = makeSurface(20, 20, 100, 100, GWS_SURFACE_VISIBLE);
            GwsSurfaceId c = makeSurface(30, 30, 100, 100, GWS_SURFACE_VISIBLE);
            Window wa = nativeOf(a);
            Window wb = nativeOf(b);
            Window wc = nativeOf(c);
            TESTS_ASSERT(stackIndex(wa) < stackIndex(wb));
            TESTS_ASSERT(stackIndex(wb) < stackIndex(wc));

            cGwsLibrary::raiseSurface(a);
            cGwsLibrary::pumpEvents(false);
            TESTS_ASSERT(stackIndex(wa) > stackIndex(wb));
            TESTS_ASSERT(stackIndex(wa) > stackIndex(wc));

            cGwsLibrary::lowerSurface(a);
            cGwsLibrary::pumpEvents(false);
            TESTS_ASSERT(stackIndex(wa) < stackIndex(wb));
            TESTS_ASSERT(stackIndex(wa) < stackIndex(wc));

            cGwsLibrary::lowerSurface(c);
            cGwsLibrary::pumpEvents(false);
            TESTS_ASSERT(stackIndex(wc) < stackIndex(wa));
            TESTS_ASSERT(stackIndex(wc) < stackIndex(wb));
        }
        cGwsLibrary::shutdown();
    }
};

class cTestPopup : public cTestObject
{
public:
    virtual void test()
    {
        g_popupHelper = XOpenDisplay(NULL);
        if (g_popupHelper == NULL)
        {
            cout << "SKIP: test_popup: no X display" << endl;
            return;
        }

        cTestPopupFlags flags;
        flags.run();
        cTestPopupTransient transient;
        transient.run();
        cTestPopupGrab grab;
        grab.run();
        cTestPopupClickOutside clickOutside;
        clickOutside.run();
        cTestPopupDisabled disabled;
        disabled.run();
        cTestPopupStacking stacking;
        stacking.run();

        XCloseDisplay(g_popupHelper);
        g_popupHelper = NULL;
    }

    // Return the name of the module
    virtual cString getName() { return __FILE__; }
};

} // namespace

// Instance test object
cTestPopup g_globalTestPopup;
