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

/*
 * rect.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "GWS/gwsdef.h"
#include "GWS/rect.h"
#include "GWS/point.h"
#include "GWS/shape.h"

cRect::cRect(const cPoint& upperLeft,
             const cPoint& bottomRight) :
    m_upperLeft(upperLeft),
    m_bottomRight(bottomRight)
{
    checkCorners();
}

cRect::cRect(gint x1, gint y1, gint x2, gint y2) :
    m_upperLeft(x1, y1),
    m_bottomRight(x2, y2)
{
    checkCorners();
}

void cRect::checkCorners() const
{
    #ifdef DEBUG
    // Test each axis: the partial order of cPoint can't detect a rectangle
    // which is inverted only on one axis.
    if ((m_bottomRight.getX() < m_upperLeft.getX()) ||
        (m_bottomRight.getY() < m_upperLeft.getY()))
    {
        TRACE(GWS_TRACE_LEVEL, XSTL_STRING("Upper-left point is not really upper-left!"));
    }
    #endif
}

const cPoint& cRect::getUpperLeft() const
{
    return m_upperLeft;
}

const cPoint& cRect::getBottomRight() const
{
    return m_bottomRight;
}

void cRect::setUpperLeft(const cPoint& upperLeft)
{
    m_upperLeft   = upperLeft;
}

void cRect::setBottomRight(const cPoint& bottomRight)
{
    m_bottomRight = bottomRight;
}

void cRect::setUpperLeft(gint x, gint y)
{
    m_upperLeft = cPoint(x,y);
}

void cRect::setBottomRight(gint x, gint y)
{
    m_bottomRight = cPoint(x,y);
}

guint cRect::getWidth() const
{
    if (UPPER_LEFT_SMALLER)
    {
        ASSERT(m_bottomRight.m_x >= m_upperLeft.m_x);
        return (guint)(m_bottomRight.m_x - m_upperLeft.m_x);
    } else
    {
        ASSERT(m_upperLeft.m_x >= m_bottomRight.m_x);
        return (guint)(m_upperLeft.m_x - m_bottomRight.m_x);
    }
}

guint cRect::getHeight() const
{
    if (UPPER_LEFT_SMALLER)
    {
        ASSERT(m_bottomRight.m_y >= m_upperLeft.m_y);
        return (guint)(m_bottomRight.m_y - m_upperLeft.m_y);
    } else
    {
        ASSERT(m_upperLeft.m_y >= m_bottomRight.m_y);
        return (guint)(m_upperLeft.m_y - m_bottomRight.m_y);
    }
}

gint cRect::getUpperLeftX() const
{
    return m_upperLeft.m_x;
}

gint cRect::getUpperLeftY() const
{
    return m_upperLeft.m_y;
}

gint cRect::getBottomRightX() const
{
    return m_bottomRight.m_x;
}

gint cRect::getBottomRightY() const
{
    return m_bottomRight.m_y;
}

bool cRect::isPtInShape(const cPoint& pt) const
{
    // Test each axis separately. The partial order of cPoint (operator <) can
    // not tell that a point which is left of the rectangle is outside of it.
    gint left   = m_upperLeft.getX();
    gint right  = m_bottomRight.getX();
    gint top    = m_upperLeft.getY();
    gint bottom = m_bottomRight.getY();
    if (left > right)
    {
        gint tmp = left;
        left = right;
        right = tmp;
    }
    if (top > bottom)
    {
        gint tmp = top;
        top = bottom;
        bottom = tmp;
    }
    // The border of the rectangle is inside the shape.
    return ((pt.getX() >= left) && (pt.getX() <= right) &&
            (pt.getY() >= top)  && (pt.getY() <= bottom));
}

void cRect::normalizeRect()
{
    guint width = getWidth();
    guint height = getHeight();

    // TODO! Coordinate system selection!
    *this = cRect(0,0,width,height);
}

cRect cRect::operator + (const cPoint& pt) const
{
    return cRect(m_upperLeft + pt, m_bottomRight + pt);
}

bool cRect::operator == (const cRect& other) const
{
    return ((m_upperLeft == other.m_upperLeft) &&
            (m_bottomRight == other.m_bottomRight));
}

bool cRect::operator < (const cRect& other) const
{
    return ((m_upperLeft < other.m_upperLeft) &&
            (m_bottomRight < other.m_bottomRight)) &&
            ((*this != other));
}
