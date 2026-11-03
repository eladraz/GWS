/*
 * Copyright (c) 2000-2007, Elad Raz. All rights reserved.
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

#include "GWS/gwsPrecompiled.h"
/*
 * mainwnd.cpp
 *
 * MotifStyle implementation
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/wnd.h"
#include "GWS/dockable.h"
#include "GWS/mainwnd.h"
#include "GWS/MotifStyle/mainwnd.h"
#include "GWS/ControlsImpl/m_dragable.h"

cMotifMainWindow::cMotifMainWindow() :
    cDragable(),
    m_skin(NULL),
    m_titleHeight(0)
{
    setParent(this);
}

void cMotifMainWindow::create(const cDisplay&              display,
                              const cWnd*                  parent,
                              cSmartPtr<cSkin>             skin,
                              const cString&               windowName,
                              const cRect&                 region,
                              cMainWindow::MainWindowFlags flags)
{
    ASSERT(hHandle == H_WND_NULL);

    // Setup the selected skin
    m_skin = skin;

    // Setup the title
    m_title = windowName;

    // The old position of the rectangle
    m_oldRect = region;

    // Make sure that the skin is valid
    ASSERT(!m_skin.isEmpty());

    // The flags for the new window
    cWnd::WindowFlags fl =
             // cWnd::GWS_WNDFLAGS_USEBACKGROUND | The main-wnd will draw its own background
             cWnd::GWS_WNDFLAGS_BACK_PAINT;

    if (parent != NULL)
    {
        fl|= cWnd::GWS_WNDFLAGS_CHILD;
    }

    // Setup members
    cDC dc(cWnd::getDesktop(display)->getDC());
    m_titleHeight = dc.getTextAscent(m_skin->m_fontWindowTitleText) +
                    dc.getTextDescent(m_skin->m_fontWindowTitleText) +
                    4;

    // Recalculate region, it should be too short...
    cRect newRegion(region.getUpperLeft(),
                    region.getBottomRight() +
                        cPoint(2, // The border
                               // Title + bottom border
                               m_titleHeight + 1));

    // Setup the client-rect
    cRect clientRect(1, m_titleHeight, region.getWidth(), region.getHeight());
    setClientRect(clientRect);

    m_mainWndRect = cRect(0,0, region.getWidth() + 2,
                          region.getHeight() + m_titleHeight + 1);

    // Create this window
    cWnd::create(display, parent,
                 windowName, // The operating system will get this name.
                 newRegion,
                 skin->m_colorWindowBackground,
                 fl);

    // Create the exit, minimized, maximized buttons for the window
}

void cMotifMainWindow::onPaint(cDC& dc)
{
    // Call to the default drawing method.
    // Fill the background color.
    cMainWindow::onPaint(dc);

    // Draw the background of the window.
    dc.setForegroundColor(m_skin->m_colorWindowBackground);
    dc.fillRect(m_mainWndRect);

    // Choose active or inactive color mode
    if (isActive())
    {
        dc.setForegroundColor(m_skin->m_colorWindowActiveCaption);
    } else
    {
        dc.setForegroundColor(m_skin->m_colorWindowInactiveCaption);
    }
    dc.fillRect(0,0, m_mainWndRect.getWidth(), m_titleHeight);

    // Draw the border of the window
    dc.setForegroundColor(m_skin->m_colorWindowText);
    dc.drawRect(m_mainWndRect);

    // Calculate title position
    guint titlePosition = m_mainWndRect.getWidth() -
                          dc.getTextWidth(m_title, m_skin->m_fontWindowTitleText) -
                          10; // A const value.

    // Draw the title
    dc.setFont(m_skin->m_fontWindowTitleText);
    dc.transparentTextout(titlePosition,2, m_title);

    // Draw some other decoration
    dc.line(0, m_titleHeight, m_mainWndRect.getWidth(), m_titleHeight);

    // The button will receive a PAINT notification as a result from their
    // windowing attribute.
}

cString cMotifMainWindow::getWindowName()
{
    return m_title;
}

void cMotifMainWindow::setWindowName(const cString& name)
{
    m_title = name;
    invalidate();
}

cRect cMotifMainWindow::getWindowRect()
{
    return m_oldRect;
}

void cMotifMainWindow::setWindowRect(const cRect& rect)
{
    m_oldRect = rect;

    // Change the size of the window
    m_mainWndRect = cRect(0,0, rect.getWidth() + 2,
                               rect.getHeight() + m_titleHeight + 1);

    // The new window position
    cRect newRegion(rect.getUpperLeft(),
                    rect.getBottomRight() +
                        cPoint(2, // The border
                               // Title + bottom border
                               m_titleHeight + 1));

    // Setup the client-rect
    cRect clientRect(1, m_titleHeight, rect.getWidth(), rect.getHeight());
    setClientRect(clientRect);

    // Move the window
    cMainWindow::setWindowRect(newRegion);
}

void cMotifMainWindow::onLButtonDown(uint32 flags, const cPoint& point)
{
    if (point.getY() <= (gint)m_titleHeight)
    {
        handleLeftButtonDown(point);
    }
}

void cMotifMainWindow::onLButtonUp(uint32 flags, const cPoint& point)
{
    handleLeftButtonUp(point);
}

void cMotifMainWindow::onMouseMove(uint32 flags, const cPoint& point)
{
    handleMouseMove(point);
}
