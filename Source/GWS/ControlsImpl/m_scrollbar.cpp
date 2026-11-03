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
 * m_scrollbar.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/commands.h"
#include "GWS/scrollbar.h"
#include "GWS/shape.h"
#include "GWS/point.h"
#include "GWS/wnd.h"
#include "GWS/button.h"
#include "GWS/ControlsImpl/m_scrollbar.h"

cMScrollBar::cMScrollBar() :
    m_flags(cScrollBar::ScrollbarHorizontal),
    m_maxPosition(0),
    m_position(0),
    m_horizontalAddition(0),
    m_horizontalAdditionPage(0),
    m_verticalAddition(0),
    m_verticalAdditionPage(0),
    m_isDrag(false),
    m_msgWnd(NULL)
{
}

void cMScrollBar::init(cScrollBar::ScrollBarType flags,
                       gint                      horizontalAddition,
                       gint                      verticalAddition,
                       gint                      horizontalAdditionPage,
                       gint                      verticalAdditionPage)
{
    m_flags  = flags;
    m_horizontalAddition     = horizontalAddition;
    m_horizontalAdditionPage = horizontalAdditionPage;
    m_verticalAddition        = verticalAddition;
    m_verticalAdditionPage    = verticalAdditionPage;
}

void cMScrollBar::setDragPoint(const cPoint& interval)
{
    m_lastDrag+= interval;
}

void cMScrollBar::onCreate()
{
    if (m_flags & cScrollBar::ScrollbarVertical)
    {
        /* Vertical scroll bar */
        createUpButton();
        createDownButton();
    } else
    {
        /* Horizontal scroll bar */
        createLeftButton();
        createRightButton();
    }
}

void cMScrollBar::onCommand(commandType command, cSmartPtr<cPackage> extra)
{
    switch (command)
    {
    // Down-up scrolling
    case GWS_COMMANDS_SCROLLBAR_COMMAND_ONDOWN:
        /* Down button has pressed */
        setScrollPos((gint)m_position + m_verticalAddition);
        break;
    case GWS_COMMANDS_SCROLLBAR_COMMAND_ONUP:
        /* Up button has pressed */
        setScrollPos((gint)m_position - m_verticalAddition);
        break;

    // Left-right scrolling
    case GWS_COMMANDS_SCROLLBAR_COMMAND_ONLEFT:
        /* Left button has pressed */
        setScrollPos((gint)m_position - m_horizontalAddition);
        break;
    case GWS_COMMANDS_SCROLLBAR_COMMAND_ONRIGHT:
        /* Right button has pressed */
        setScrollPos((gint)m_position + m_horizontalAddition);
        break;

    default:
        /* call cWnd for normal handler */
        cWnd::onCommand(command, extra);
    }
}

void cMScrollBar::onLButtonDown(uint32 flags, const cPoint& point)
{
    cSmartPtr<cShape> scrollButton = getScrollButtonShape();

    if (m_isDrag)
    {
        /* ERROR!!, this section show a problem at grabbing the mouse!!! */
        m_isDrag = false;
    }

    /* Test whether the point is in the scroll_button */
    if (scrollButton->isPtInShape(point))
    {
        m_isDrag = true;
        m_lastDrag = point;
        grabMouse();
    } else
    {
        // TODO:
        //   Page jump!
    }
}

void cMScrollBar::onLButtonUp(uint32 flags, const cPoint& point)
{
    if (m_isDrag)
    {
        m_isDrag = false;
        releaseGrab();
    }
}

void cMScrollBar::onMouseMove(uint32 flags, const cPoint& point)
{
    if (m_isDrag)
    {
        cPoint pt(point);
        pt-= m_lastDrag;

        /*
        int x = point.get_x();
        int y = point.get_y();
        int diffx = -(m_lastDrag.get_x()-x);  = pt-lastdrag
        int diffy = -(m_lastDrag.get_y()-y);
        */
        updateScroll(pt);
    }
}

void cMScrollBar::linkParent(const cWnd* parent)
{
    m_msgWnd = parent;
}

guint cMScrollBar::getScrollPos() const
{
    return m_position;
}

guint cMScrollBar::getScrollMax() const
{
    return m_maxPosition;
}

void cMScrollBar::setScrollPos(gint newValue, bool shouldUpdate)
{
    // Truncate value
    if (newValue < 0)
        newValue = 0;
    if (newValue > (gint)m_maxPosition)
        newValue = m_maxPosition;

    // Change the position
    m_position = (guint)newValue;

    if (shouldUpdate && (m_msgWnd != NULL))
    {
        (const_cast<cWnd*>(m_msgWnd))->onCommand(GWS_COMMANDS_SCROLLBAR_NOTIFY,
                                                 cSmartPtr<cPackage>(NULL));
    }
    invalidate();
}

void cMScrollBar::setScrollMax(guint newMax)
{
    m_maxPosition = newMax;
    if (m_position > m_maxPosition)
        m_position = m_maxPosition;

    if (m_msgWnd != NULL)
    {
        (const_cast<cWnd*>(m_msgWnd))->onCommand(GWS_COMMANDS_SCROLLBAR_NOTIFY,
                                                 cSmartPtr<cPackage>(NULL));
    }
    invalidate();
}
