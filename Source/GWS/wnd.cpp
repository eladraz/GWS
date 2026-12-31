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
 * wnd.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/except/trace.h"
#include "xStl/except/exception.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/dc.h"
#include "GWS/wnd.h"
#include "GWS/wndOs.h"

// The initialization order follows the declaration order in wnd.h.
cWnd::cWnd() :
    hHandle(H_WND_NULL),
    m_isBackground(false),
    m_isTransparent(false),
    m_isParentPicture(false),
    m_parent(NULL),
    m_isClientRect(false),
    m_isOver(false),
    m_isGrab(false),
    m_isCreated(false),
    m_backPaint(false),
    m_scrollX(0),
    m_scrollY(0)
{
}

cWnd::~cWnd()
{
    // Make sure that the window is closed
    close();
}

void cWnd::create(const cDisplay& display,
                  const cWnd*     parent,
                  const cString&  windowName,
                  const cRect&    region,
                  const cColor&   background,
                  WindowFlags     flags)
{
    // Test that the window isn't already constructed.
    CHECK(hHandle == H_WND_NULL);

    /* Take care to the flags. */
    if (flags & GWS_WNDFLAGS_BACK_PAINT)
        m_backPaint = true;
    else
        m_backPaint = false;

    if (flags & GWS_WNDFLAGS_TRANSPARENT)
        m_isTransparent = true;
    else
        m_isTransparent = false;

    if (flags & GWS_WNDFLAGS_PARENT_IMAGE)
    {
        m_isParentPicture = true;
        m_isTransparent   = false; // There is no need at transparency.
    }
    else
        m_isParentPicture = false;

    if (flags & GWS_WNDFLAGS_USEBACKGROUND)
    {
        m_isBackground     = true;
        m_isTransparent   = false; // There no need at transparency
        m_isParentPicture = false; // Or parent background.
        m_background       = background;
    } else
    {
        // m_backPaint = false; // Remove the backPaint!!
        m_isBackground = false;
    }

    if (parent != NULL)
    {
        m_parent = parent;
    } else
    {
        m_parent = cWnd::getDesktop(display);
    }

    // Fix up the window position...
    cRect newRegion(region);
    if (m_parent->m_isClientRect)
    {
        newRegion = newRegion + m_parent->m_clientRect.getUpperLeft();
    }

    // Save the members
    m_saveRect = newRegion;
    hDisplay = display;

    hHandle = cWndOs::createWindow(display,
                                   m_parent,
                                   windowName,
                                   newRegion,
                                   background,
                                   flags,
                                   this);
    if (hHandle == H_WND_NULL)
    {
        TRACE(GWS_TRACE_LEVEL, "cWnd::create - Cannot create window");
        XSTL_THROW(cException, EXCEPTION_FAILED);
    }

    /* Create extra data */
    cWndOs::makeExtraData(this);

    /* Register the window to its message loop. */
    /* Now the class is ready to receive events. */
    cWndOs::registerWindowCallback(display, hHandle, this);

    // Sends the first paint message to the created window.
    invalidate(false);
}

void cWnd::close()
{
    if (hHandle == H_WND_NULL)
    {
        // Trace-bug.
        TRACE(GWS_TRACE_LEVEL, XSTL_STRING("cWnd::close() called to empty handle window"));
        return;
    }

    // destroyWindow() dispatches onDestroy(), unregisters the window and
    // clears 'hHandle' (see wndOs.h). onDestroy() may delete this object, so
    // 'this' must not be touched after the call.
    cWndOs::destroyWindow(this);
}

bool cWnd::toggleFullscreen()
{
    return hHandle != H_WND_NULL && cWndOs::toggleFullscreen(this);
}

bool cWnd::print()
{
    return hHandle != H_WND_NULL && cWndOs::print(hHandle);
}

bool cWnd::saveFileDialog(cString& path)
{
    return hHandle != H_WND_NULL && cWndOs::saveFileDialog(hHandle, path);
}

void cWnd::enableDrops()
{
    if (hHandle != H_WND_NULL) cWndOs::enableDrops(this);
}

void cWnd::onCloseRequest()
{
}

bool cWnd::onDrop(const cString& uriList)
{
    return false;
}

const cWnd* cWnd::getDesktop(const cDisplay& disp)
{
    static cWnd desktopWindow;

    // Construct the object for the first time.
    if (desktopWindow.hHandle == H_WND_NULL)
    {
        desktopWindow.hHandle = cWndOs::getDesktopWindow(disp);
    }

    return &desktopWindow;
}

const cRect cWnd::getCenterLocation(cDisplay &disp, guint width, guint height)
{
    // An unsigned subtraction would wrap around when the window is bigger
    // than the display, so clamp the location at (0,0) in that case.
    guint y = (disp.getDisplayHeight() > height) ?
              (disp.getDisplayHeight() / 2) - (height / 2) : 0;
    guint x = (disp.getDisplayWidth() > width) ?
              (disp.getDisplayWidth() / 2) - (width / 2) : 0;

    // TODO: Is the left-right corner really (0,0) ?
    return cRect(x, y, x + width, y + height);
}

cDisplay cWnd::getDisplay() const
{
    return hDisplay;
}

H_WND cWnd::getHandle() const
{
    return hHandle;
}

const cWnd* cWnd::getParent() const
{
    return m_parent;
}

bool cWnd::isTransparent() const
{
    return m_isTransparent;
}

gint cWnd::getScrollX() const
{
    return m_scrollX;
}

gint cWnd::getScrollY() const
{
    return m_scrollY;
}


cDC cWnd::getDC() const
{
    CHECK(hHandle != H_WND_NULL);
    return cDC(hDisplay, hHandle, m_scrollX, m_scrollY);
}


void cWnd::invalidate(bool erase) const
{
    CHECK(hHandle != H_WND_NULL);
    cWndOs::invalidate(hDisplay, hHandle, erase);
}

void cWnd::invalidate(const cRect& rect, bool erase) const
{
    CHECK(hHandle != H_WND_NULL);
    cWndOs::invalidateRect(hDisplay, hHandle,
                           rect.getUpperLeft().getX() - m_scrollX,
                           rect.getUpperLeft().getY() - m_scrollY,
                           rect.getBottomRight().getX() - m_scrollX,
                           rect.getBottomRight().getY() - m_scrollY,
                           erase);
}

void cWnd::invalidate(guint x1, guint y1,
                      guint x2, guint y2, bool erase) const
{
    CHECK(hHandle != H_WND_NULL);
    cWndOs::invalidateRect(hDisplay, hHandle,
                           x1 - m_scrollX,
                           y1 - m_scrollY,
                           x2 - m_scrollX,
                           y2 - m_scrollY,
                           erase);
}

cString cWnd::getWindowName()
{
    CHECK(hHandle != H_WND_NULL);
    return cWndOs::getWindowName(hDisplay, hHandle);
}

cRect cWnd::getWindowRect()
{
    CHECK(hHandle != H_WND_NULL);
    return cWndOs::getWindowRect(hDisplay, hHandle);
}

cRect cWnd::getClientRect()
{
    CHECK(hHandle != H_WND_NULL);
    if (m_isClientRect)
    {
        return m_clientRect;
    }
    return cWndOs::getClientRect(hDisplay, hHandle);
}

void cWnd::setClientRect(const cRect& rect)
{
    m_isClientRect = true;
    m_clientRect = rect;
}

cRect cWnd::getRect() const
{
    CHECK(hHandle != H_WND_NULL);
    // This value is cached.
    return m_saveRect;
}


void cWnd::setWindowName(const cString& name)
{
    CHECK(hHandle != H_WND_NULL);
    cWndOs::setWindowName(hDisplay, hHandle, name);
}

void cWnd::setWindowRect(const cRect& rect)
{
    CHECK(hHandle != H_WND_NULL);
    m_saveRect = rect;
    cWndOs::setWindowRect(hDisplay, hHandle, rect);
}

void cWnd::onPaint(cDC &dc)
{
    CHECK(hHandle != H_WND_NULL);
    cWndOs::defaultPaint(dc, this);
}

void cWnd::setFocus()
{
    CHECK(hHandle != H_WND_NULL);
    cWndOs::setFocus(hDisplay, hHandle);
}

void cWnd::scrollTo(gint x, gint y)
{
    CHECK(hHandle != H_WND_NULL);
    if ((x != m_scrollX) || (y != m_scrollY))
    {
        m_scrollX = x;
        m_scrollY = y;
        if (isTransparent())
            m_parent->invalidate(m_saveRect);
        invalidate();
    }
}

void cWnd::grabMouse()
{
    CHECK(hHandle != H_WND_NULL);
    if (!m_isGrab)
    {
        m_isGrab = true;
        cWndOs::setCapture(hDisplay, hHandle);
    }
}

void cWnd::releaseGrab()
{
    CHECK(hHandle != H_WND_NULL);
    if (m_isGrab)
    {
        m_isGrab = false;
        cWndOs::releaseCapture(hDisplay, hHandle);
    }
}

void cWnd::setTimer(guint id, guint milliseconds)
{
    CHECK(hHandle != H_WND_NULL);
    CHECK(milliseconds > 0);
    cWndOs::setTimer(hDisplay, hHandle, id, milliseconds);
}

void cWnd::killTimer(guint id)
{
    if (hHandle == H_WND_NULL)
    {
        return;
    }
    cWndOs::killTimer(hDisplay, hHandle, id);
}

bool cWnd::isActive()
{
    return cWndOs::isActive(hDisplay, hHandle);
}

void cWnd::onEnter()
{
}

void cWnd::onLeave()
{
}

void cWnd::onMouseMove(uint32 nFlags, const cPoint& point)
{
}

void cWnd::onLButtonDown(uint32 nFlags, const cPoint& point)
{
}

void cWnd::onLButtonDoubleDown(uint32 flags, const cPoint& point)
{
}

void cWnd::onRButtonDown(uint32 flags, const cPoint& point)
{
}

void cWnd::onLButtonUp(uint32 nFlags, const cPoint& point)
{
}

void cWnd::onCommand(commandType command, cSmartPtr<cPackage> extra)
{
}

void cWnd::onChar(uint32 flags, gchar character)
{
}

void cWnd::onDestroy()
{
}

void cWnd::onCreate()
{
}

void cWnd::onFocusIn()
{
}

void cWnd::onFocusOut()
{
}

void cWnd::onScroll()
{
}

void cWnd::onTimer(guint id)
{
}

void cWnd::onSize(guint width, guint height)
{
}

void cWnd::onMove(gint x, gint y)
{
}

void cWnd::onRawEvent(const cGwsEvent& event)
{
}

void cWnd::onKeyboardLayoutChange()
{}

bool cWnd::isValid()
{
    return (hHandle != H_WND_NULL);
}
