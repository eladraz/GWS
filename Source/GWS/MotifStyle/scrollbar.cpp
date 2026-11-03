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
 * scrollbar.cpp
 *
 * MotifStyle implementation
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "GWS/gwsdef.h"
#include "GWS/commands.h"
#include "GWS/point.h"
#include "GWS/shape.h"
#include "GWS/rect.h"
#include "GWS/wnd.h"
#include "GWS/dc.h"
#include "GWS/MotifStyle/scrollbar.h"

// The name of the control
static const char GWS_MOTIFSCROLLBAR_CONTROLNAME[] = "Motif Scroll Bar";

cMotifScrollBar::cMotifScrollBar() :
    m_skin(NULL),
    m_dx(0),
    m_dy(0)
{
    m_leftButton = m_rightButton = m_upButton = m_downButton = NULL;
}

cMotifScrollBar::~cMotifScrollBar()
{
    if (m_upButton != NULL) delete m_upButton;
    if (m_leftButton != NULL) delete m_leftButton;
    if (m_downButton != NULL) delete m_downButton;
    if (m_rightButton != NULL) delete m_rightButton;
}

void cMotifScrollBar::create(const cDisplay&  display,
                             const cWnd*      parent,
                             cSmartPtr<cSkin> skin,
                             const cRect&     region,
                             cScrollBar::ScrollBarType flags,
                             gint horizontalAddition /* = cScrollBar::ScrollbarDefaultIncreaseHorizontal*/,
                             gint verticalAddition    /* = cScrollBar::ScrollbarDefaultIncreaseVertical*/,
                             gint horizontalAdditionPage /* = cScrollBar::ScrollbarDefaultIncreaseHorizontalPage*/,
                             gint verticalAdditionPage    /* = cScrollBar::ScrollbarDefaultIncreaseVerticalPage*/)
{
    // Save th skin
    m_skin = skin;

    // Init the flags
    init(flags,
         horizontalAddition,
         verticalAddition,
         horizontalAdditionPage,
         verticalAdditionPage);

    /* Creates the scroll bar */
    cWnd::create(display, parent, GWS_MOTIFSCROLLBAR_CONTROLNAME, region,
                 skin->m_colorScrollBackground,
                 GWS_WNDFLAGS_USEBACKGROUND | GWS_WNDFLAGS_WINDOW_BORDER |
                 GWS_WNDFLAGS_CHILD | GWS_WNDFLAGS_BACK_PAINT);
}

void cMotifScrollBar::onPaint(cDC &dc)
{
    /* Default painting of the window */
    cWnd::onPaint(dc);

    dc.setForegroundColor(m_skin->m_colorEditText);
    dc.fillRect(getScrollButtonRect());
}

cRect cMotifScrollBar::getScrollButtonRect()
{
    cRect ret;

    // Get the scroll area.
    cRect clientRect = getScrollRegion();

    // If there aren't any scroll, returns the entire area
    if (m_maxPosition == 0)
    {
        return clientRect;
    }

    if (m_flags & cScrollBar::ScrollbarVertical)
    {
        /* Draw a vertical scroll-bar */
        guint y1,y2;
        guint max = clientRect.getHeight();
        guint scrollHeight = getScrollWidth(max, m_verticalAddition);

        y1 = (m_position * (max - scrollHeight)) / m_maxPosition;
        y2 = y1 + scrollHeight;

        if (((m_position >= 0)             && (m_dy > 0)) ||
            ((m_position <= m_maxPosition) && (m_dy < 0)))
        {
            y1+=m_dy;
            y2+=m_dy;
        }

        y1+=clientRect.getUpperLeft().getY();
        y2+=clientRect.getUpperLeft().getY();

        ret = cRect(0, y1, clientRect.getWidth(),y2);
    }
    else
    {
        /* Draw a horizontal scroll-bar */
        guint x1,x2;
        guint max = clientRect.getWidth();
        guint scrollWidth = getScrollWidth(max, m_horizontalAddition);

        x1 = (m_position * (max - scrollWidth)) / m_maxPosition;
        x2 = x1 + scrollWidth;

        if ((m_position > 0) && (m_position < m_maxPosition))
        {
            x1+=m_dx;
            x2+=m_dx;
        }

        x1+=clientRect.getUpperLeft().getX();
        x2+=clientRect.getUpperLeft().getX();

        ret = cRect(x1,0, x2,clientRect.getHeight());
    }

    return ret;
}

cSmartPtr<cShape> cMotifScrollBar::getScrollButtonShape()
{
    return cSmartPtr<cShape>((cShape*)(new cRect(getScrollButtonRect())));
}


void cMotifScrollBar::createUpButton()
{
    cRect region(0,0, m_saveRect.getWidth(), m_saveRect.getWidth());
    m_upButton = new cMotifStyleScrollBarButton();
    m_upButton->create(hDisplay,
                       this,
                       m_skin,
                       cMotifStyleScrollBarButton::ArrowUp,
                       region,
                       0,
                       GWS_COMMANDS_SCROLLBAR_COMMAND_ONUP,
                       cSmartPtr<cPackage>(NULL));
}

void cMotifScrollBar::createDownButton()
{
    cRect region(0,
                 m_saveRect.getHeight() - m_saveRect.getWidth() ,
                 m_saveRect.getWidth(),
                 m_saveRect.getHeight());
    m_downButton = new cMotifStyleScrollBarButton();
    m_downButton->create(hDisplay,
                         this,
                         m_skin,
                         cMotifStyleScrollBarButton::ArrowDown,
                         region,
                         0,
                         GWS_COMMANDS_SCROLLBAR_COMMAND_ONDOWN,
                         cSmartPtr<cPackage>(NULL));
}

void cMotifScrollBar::createLeftButton()
{
    cRect region(0,0, m_saveRect.getHeight(), m_saveRect.getHeight());
    m_leftButton = new cMotifStyleScrollBarButton();
    m_leftButton->create(hDisplay,
                         this,
                         m_skin,
                         cMotifStyleScrollBarButton::ArrowLeft,
                         region,
                         0,
                         GWS_COMMANDS_SCROLLBAR_COMMAND_ONLEFT,
                         cSmartPtr<cPackage>(NULL));
}

void cMotifScrollBar::createRightButton()
{
    cRect region(m_saveRect.getWidth() - m_saveRect.getHeight(), 0,
                 m_saveRect.getWidth(), m_saveRect.getHeight());
    m_rightButton = new cMotifStyleScrollBarButton();
    m_rightButton->create(hDisplay,
                          this,
                          m_skin,
                          cMotifStyleScrollBarButton::ArrowRight,
                          region,
                          0,
                          GWS_COMMANDS_SCROLLBAR_COMMAND_ONRIGHT,
                          cSmartPtr<cPackage>(NULL));
}

void cMotifScrollBar::updateScroll(const cPoint& interval)
{
    cRect clientRect = getScrollRegion();
    bool refresh = false;
    gint dx = interval.getX();
    gint dy = interval.getY();

    if (m_flags & cScrollBar::ScrollbarVertical)
    {
        /* Vertical scroll bar */
        guint max = clientRect.getHeight();
        guint scrollHeight = getScrollWidth(max, m_verticalAddition);
        // No pixels per step when there is nothing to scroll
        double tolerance = (m_maxPosition == 0) ? 0.0 :
                           (double)(max - scrollHeight) / (double)m_maxPosition;
        gint add = 0;

        if ((m_dy - dy) != 0)
            refresh = true;

        if (tolerance > 0)
            add = (gint)(dy / tolerance);
        if ((add > 0) || (add < 0))
        {
            setScrollPos((gint)m_position + add);
            setDragPoint(cPoint(0, (gint)(tolerance*add)));
        } else
            m_dy = dy;

    } else
    {
        /* Horizontal scroll bar */
        guint max = clientRect.getWidth();
        guint scrollWidth = getScrollWidth(max, m_horizontalAddition);
        // No pixels per step when there is nothing to scroll
        double tolerance = (m_maxPosition == 0) ? 0.0 :
                           (double)(max - scrollWidth) / (double)m_maxPosition;
        gint add = 0;

        if ((m_dx - dx) != 0)
            refresh = true;

        if (tolerance > 0)
            add = (gint)(dx / tolerance);
        if ((add > 0) || (add < 0))
        {
            setScrollPos((gint)m_position + add);
            setDragPoint(cPoint((gint)(tolerance*add), 0));
        } else
            m_dx = dx;
    }

    if (refresh)
        invalidate();
}

void cMotifScrollBar::setScrollPos(gint newValue, bool shouldUpdate)
{
    m_dx = m_dy = 0;
    cMScrollBar::setScrollPos(newValue, shouldUpdate);
}

void cMotifScrollBar::setScrollMax(guint newMax)
{
    m_dx = m_dy = 0;
    cMScrollBar::setScrollMax(newMax);
}

cRect cMotifScrollBar::getScrollRegion()
{
    cRect ret;

    // Gets the client rect.
    ret = m_saveRect;
    ret.normalizeRect();

    /* Reduce the size of the window, so the buttons will be created ok */
    cPoint bsize;
    if (m_flags & cScrollBar::ScrollbarVertical)
    {
        // Vertical scroll bar
        bsize = cPoint(0, m_saveRect.getWidth());
    } else
    {
        // Horizontal scroll bar
        bsize = cPoint(m_saveRect.getHeight(), 0);
    }
    ret.setUpperLeft(ret.getUpperLeft() + bsize);
    ret.setBottomRight(ret.getBottomRight() - bsize);

    return ret;
}

guint cMotifScrollBar::getScrollWidth(guint drawMax, guint addition)
{
    // Avoid dividing by zero for a scroll bar without a step size
    guint beeps = (addition == 0) ? 0 : (m_maxPosition / addition);
    if (beeps == 0)
    {
        // Disable scrolling
        return drawMax;
    }

    guint least = drawMax / 20;

    return ((drawMax - least) / beeps) + least;
}
