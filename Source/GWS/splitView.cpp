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

#include "GWS/gwsPrecompiled.h"
/*
 * splitView.cpp
 *
 * Owner-drawn two-pane container and splitter input handling.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/ModernStyle/style.h"
#include "GWS/splitView.h"

cSplitView::cSplitView() :
    m_firstPane(NULL),
    m_secondPane(NULL),
    m_orientation(Vertical),
    m_ratio(500),
    m_minimumFirst((guint)cModernStyle::current().px(48)),
    m_minimumSecond((guint)cModernStyle::current().px(48)),
    m_dividerSize((guint)cModernStyle::current().px(6)),
    m_dragOffset(0),
    m_dragging(false),
    m_hasFocus(false)
{
}

void cSplitView::create(const cDisplay& display, const cWnd* parent,
                        const cRect& region, Orientation orientation,
                        cWnd::WindowFlags flags)
{
    m_orientation = orientation;
    const cModernStyle& style = cModernStyle::current();
    cWnd::create(display, parent, XSTL_STRING("Split View"), region,
                 style.background, flags);
    updatePanes();
}

void cSplitView::setPanes(cWnd* first, cWnd* second)
{
    m_firstPane = first;
    m_secondPane = second;
    updatePanes();
}

cWnd* cSplitView::getFirstPane() const
{
    return m_firstPane;
}

cWnd* cSplitView::getSecondPane() const
{
    return m_secondPane;
}

void cSplitView::setRatio(uint ratioPermille)
{
    m_ratio = ratioPermille > 1000 ? 1000 : ratioPermille;
    updatePanes();
    if (hHandle != H_WND_NULL)
        invalidate(false);
}

uint cSplitView::getRatio() const
{
    return m_ratio;
}

void cSplitView::setMinimumSizes(guint first, guint second)
{
    const cModernStyle& style = cModernStyle::current();
    m_minimumFirst = (guint)style.px((gint)first);
    m_minimumSecond = (guint)style.px((gint)second);
    updatePanes();
}

void cSplitView::setDividerSize(guint size)
{
    m_dividerSize = (guint)cModernStyle::current().px((gint)size);
    updatePanes();
    if (hHandle != H_WND_NULL)
        invalidate(false);
}

gint cSplitView::axisLength()
{
    const cRect rect = getClientRect();
    const gint length = m_orientation == Vertical ? (gint)rect.getWidth() : (gint)rect.getHeight();
    return length > 0 ? length : 0;
}

gint cSplitView::dividerThickness()
{
    const gint length = axisLength();
    const gint requested = (gint)m_dividerSize;
    return requested < length ? requested : length;
}

gint cSplitView::dividerPosition()
{
    const gint length = axisLength() - dividerThickness();
    gint position = length * (gint)m_ratio / 1000;
    const gint minimumFirst = (gint)m_minimumFirst;
    const gint maximumFirst = length - (gint)m_minimumSecond;
    if (maximumFirst >= minimumFirst)
    {
        if (position < minimumFirst) position = minimumFirst;
        if (position > maximumFirst) position = maximumFirst;
    }
    else if (position > length)
        position = length;
    return position;
}

gint cSplitView::dividerStart()
{
    return dividerPosition();
}

cRect cSplitView::dividerRect()
{
    const cRect rect = getClientRect();
    const gint start = dividerStart();
    const gint size = dividerThickness();
    const gint width = (gint)rect.getWidth();
    const gint height = (gint)rect.getHeight();
    if (m_orientation == Vertical)
        return cRect(start, 0, start + size, height > 0 ? height : 0);
    return cRect(0, start, width > 0 ? width : 0, start + size);
}

void cSplitView::updatePanes()
{
    if (hHandle == H_WND_NULL)
        return;
    const cRect client = getClientRect();
    const gint width = (gint)client.getWidth();
    const gint height = (gint)client.getHeight();
    const gint position = dividerPosition();
    const gint size = dividerThickness();
    const cRect hiddenPane(width, height, width + 1, height + 1);
    if (width <= 0 || height <= 0)
    {
        if (m_firstPane != NULL)
            m_firstPane->setWindowRect(hiddenPane);
        if (m_secondPane != NULL)
            m_secondPane->setWindowRect(hiddenPane);
        return;
    }
    if (m_firstPane != NULL)
    {
        if (m_orientation == Vertical)
        {
            if (position > 0)
                m_firstPane->setWindowRect(cRect(0, 0, position, height));
            else
                m_firstPane->setWindowRect(hiddenPane);
        }
        else
        {
            if (position > 0)
                m_firstPane->setWindowRect(cRect(0, 0, width, position));
            else
                m_firstPane->setWindowRect(hiddenPane);
        }
    }
    if (m_secondPane != NULL)
    {
        if (m_orientation == Vertical)
        {
            if (position + size < width)
                m_secondPane->setWindowRect(cRect(position + size, 0, width, height));
            else
                m_secondPane->setWindowRect(hiddenPane);
        }
        else
        {
            if (position + size < height)
                m_secondPane->setWindowRect(cRect(0, position + size, width, height));
            else
                m_secondPane->setWindowRect(hiddenPane);
        }
    }
}

void cSplitView::setDividerPosition(gint position)
{
    const gint length = axisLength() - dividerThickness();
    if (length <= 0) return;
    gint low = (gint)m_minimumFirst;
    gint high = length - (gint)m_minimumSecond;
    if (high < low)
    {
        low = 0;
        high = length;
    }
    if (position < low) position = low;
    if (position > high) position = high;
    m_ratio = (uint)(position * 1000 / length);
    updatePanes();
    invalidate(false);
}

void cSplitView::onPaint(cDC& dc)
{
    const cRect client = getClientRect();
    const gint axis = axisLength();
    const gint cross = m_orientation == Vertical ? (gint)client.getHeight() : (gint)client.getWidth();
    if (axis <= 0 || cross <= 0 || dividerThickness() <= 0)
        return;
    cWnd::onPaint(dc);
    const cModernStyle& style = cModernStyle::current();
    const cRect divider = dividerRect();
    style.rounded(dc, divider.getUpperLeftX(), divider.getUpperLeftY(),
                  divider.getBottomRightX(), divider.getBottomRightY(),
                  style.px(3), m_hasFocus ? style.accent : style.border);
    if (m_hasFocus && cross >= style.px(20) && dividerThickness() >= style.px(2))
    {
        if (m_orientation == Vertical)
        {
            const gint middle = divider.getUpperLeftX() + dividerThickness() / 2;
            dc.setForegroundColor(style.onAccent);
            dc.fillRect(middle - style.px(1), style.px(5), middle + style.px(1), style.px(8));
            dc.fillRect(middle - style.px(1), style.px(11), middle + style.px(1), style.px(14));
            dc.fillRect(middle - style.px(1), style.px(17), middle + style.px(1), style.px(20));
        }
        else
        {
            const gint middle = divider.getUpperLeftY() + dividerThickness() / 2;
            dc.setForegroundColor(style.onAccent);
            dc.fillRect(style.px(5), middle - style.px(1), style.px(8), middle + style.px(1));
            dc.fillRect(style.px(11), middle - style.px(1), style.px(14), middle + style.px(1));
            dc.fillRect(style.px(17), middle - style.px(1), style.px(20), middle + style.px(1));
        }
    }
}

void cSplitView::onSize(guint width, guint height)
{
    cWnd::onSize(width, height);
    updatePanes();
    invalidate(false);
}

void cSplitView::onMouseMove(uint32 flags, const cPoint& point)
{
    if (m_dragging)
        setDividerPosition((m_orientation == Vertical ? point.getX() : point.getY()) - m_dragOffset);
    else
        cWnd::onMouseMove(flags, point);
}

void cSplitView::onLButtonDown(uint32 flags, const cPoint& point)
{
    const cRect client = getClientRect();
    const gint cross = m_orientation == Vertical ? (gint)client.getHeight() : (gint)client.getWidth();
    if (axisLength() > 0 && cross > 0 && dividerThickness() > 0 &&
        dividerRect().isPtInShape(point))
    {
        const gint axisPoint = m_orientation == Vertical ? point.getX() : point.getY();
        m_dragOffset = axisPoint - dividerStart();
        m_dragging = true;
        grabMouse();
        setFocus();
        m_hasFocus = true;
        invalidate(false);
    }
    else
        cWnd::onLButtonDown(flags, point);
}

void cSplitView::onLButtonUp(uint32 flags, const cPoint& point)
{
    if (m_dragging)
    {
        m_dragging = false;
        releaseGrab();
        invalidate(false);
    }
    else
        cWnd::onLButtonUp(flags, point);
}

void cSplitView::onChar(uint32 flags, gchar character)
{
    gint direction = 0;
    if (m_orientation == Vertical)
    {
        if (character == GWS_VK_LEFT) direction = -1;
        if (character == GWS_VK_RIGHT) direction = 1;
    }
    else
    {
        if (character == GWS_VK_UP) direction = -1;
        if (character == GWS_VK_DOWN) direction = 1;
    }
    if (direction)
    {
        const gint step = cModernStyle::current().px((flags & ShiftDown) ? 24 : 8);
        setDividerPosition(dividerPosition() + direction * step);
    }
    else
        cWnd::onChar(flags, character);
}

void cSplitView::onFocusIn()
{
    m_hasFocus = true;
    invalidate(false);
    cWnd::onFocusIn();
}

void cSplitView::onFocusOut()
{
    m_hasFocus = false;
    invalidate(false);
    cWnd::onFocusOut();
}
