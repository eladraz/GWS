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
 * x11_display.cpp
 *
 * X11 implementation of cDisplayOs and of the process-wide X server
 * connection (x11GetDisplay). GWS keeps one connection per process: the
 * handle returned by openDisplay is only a token.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/UnixOS/x11Internal.h"
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/except/trace.h"
#include "xStl/except/exception.h"
#include "GWS/exception.h"
#include "GWS/display.h"
#include "GWS/displayOs.h"

// The connection, zero (closed) until the first x11GetDisplay() call
static cX11Display g_x11Display;

/*
 * Error handler of Xlib. A request which failed (for example a window that
 * was destroyed while a request was on its way) must not end the process, so
 * the error is only traced.
 */
static int x11ErrorHandler(Display* display, XErrorEvent* event)
{
    char text[256];
    text[0] = 0;
    XGetErrorText(display, event->error_code, text, sizeof(text));
    TRACE(GWS_TRACE_LEVEL, cString(text));
    return 0;
}

/* Open the connection if it isn't open yet. Returns false if there is no X */
static bool x11OpenDisplay()
{
    if (g_x11Display.m_display != NULL)
        return true;

    Display* display = XOpenDisplay(NULL);
    if (display == NULL)
        return false;

    g_x11Display.m_display = display;
    g_x11Display.m_screen = DefaultScreen(display);
    g_x11Display.m_root = RootWindow(display, g_x11Display.m_screen);
    g_x11Display.m_visual = DefaultVisual(display, g_x11Display.m_screen);
    g_x11Display.m_depth = DefaultDepth(display, g_x11Display.m_screen);
    g_x11Display.m_colormap = DefaultColormap(display, g_x11Display.m_screen);
    g_x11Display.m_wmProtocols = XInternAtom(display, "WM_PROTOCOLS", False);
    g_x11Display.m_wmDeleteWindow = XInternAtom(display, "WM_DELETE_WINDOW", False);

    XSetErrorHandler(x11ErrorHandler);
    return true;
}

bool x11IsDisplayOpen()
{
    return g_x11Display.m_display != NULL;
}

void x11CloseDisplay()
{
    if (g_x11Display.m_display != NULL)
    {
        XCloseDisplay(g_x11Display.m_display);
        g_x11Display.m_display = NULL;
    }
}

cX11Display& x11GetDisplay()
{
    if (!x11OpenDisplay())
    {
        TRACE(GWS_TRACE_LEVEL, XSTL_STRING("Cannot open the X display (is DISPLAY set and an X server running?)\n"));
        XSTL_THROW(cGwsException, GWS_ERROR_DISPLAY);
    }
    return g_x11Display;
}

/////////////////////////////////////////////////////////////////////////////
// cDisplayOs

H_DISPLAY cDisplayOs::openDisplay(const cDisplayName* displayName)
{
    // The display name is not used: the default display (DISPLAY) is opened.
    // The handle is only a token, so a missing X server is not an error here
    // (cDisplay::open throws on DISPLAY_NULL, and this runs in the constructor
    // of the global application object). x11GetDisplay() reports the failure
    // when the window system is first used, see x11RunApplication.
    if (!x11OpenDisplay())
    {
        TRACE(GWS_TRACE_LEVEL, XSTL_STRING("cDisplayOs::openDisplay - cannot open the X display yet\n"));
    }
    return 1;
}

void cDisplayOs::closeDisplay(H_DISPLAY hDisp)
{
    // The connection is shared by the whole process, it stays open
}

guint cDisplayOs::getDisplayWidth(H_DISPLAY hDisp)
{
    if (!x11OpenDisplay())
        return 0;
    return (guint)XDisplayWidth(g_x11Display.m_display, g_x11Display.m_screen);
}

guint cDisplayOs::getDisplayHeight(H_DISPLAY hDisp)
{
    if (!x11OpenDisplay())
        return 0;
    return (guint)XDisplayHeight(g_x11Display.m_display, g_x11Display.m_screen);
}

/* Xlib is only used from the main thread, nothing to lock. */
void cDisplayOs::lockDisplay(H_DISPLAY hDisp)
{
}

void cDisplayOs::unlockDisplay(H_DISPLAY hDisp)
{
}
