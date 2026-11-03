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
 * point.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/gwsdef.h"
#include "GWS/point.h"


cPoint::cPoint(gint x, gint y) :
    m_x(x),
    m_y(y)
{
}

gint cPoint::getX() const
{
    return m_x;
}

gint cPoint::getY() const
{
    return m_y;
}

void cPoint::setX(gint x)
{
    m_x = x;
}

void cPoint::setY(gint y)
{
    m_y = y;
}

cPoint& cPoint::operator+=(const cPoint& other)
{
    m_x+= other.m_x;
    m_y+= other.m_y;
    return *this;
}

cPoint& cPoint::operator-=(const cPoint& other)
{
    m_x-= other.m_x;
    m_y-= other.m_y;
    return *this;
}

cPoint cPoint::operator + (const cPoint& other) const
{
    cPoint ret(other.m_x + m_x, other.m_y + m_y);
    return ret;
}

cPoint cPoint::operator - (const cPoint& other) const
{
    cPoint ret(m_x - other.m_x, m_y - other.m_y);
    return ret;
}

bool cPoint::operator == (const cPoint& other) const
{
    return ((m_x == other.m_x) && (m_y == other.m_y));
}

bool cPoint::operator < (const cPoint& other) const
{
    if (UPPER_LEFT_SMALLER)
    {
        // The first point is (0,0) which means that normal operator < should
        // be invoke here.
        return (m_y <= other.m_y) && (m_x <= other.m_x) &&
               (!((m_x == other.m_x) && (m_y == other.m_y)));
    } else
    {
        return (m_y > other.m_y) && (m_x > other.m_x) &&
               (!((m_x == other.m_x) && (m_y == other.m_y)));
    }
}

double cPoint::getDistance(const cPoint& a, const cPoint& b)
{
    // Compute in double: 'dx*dx' overflows gint for far apart points
    double dx = (double)a.m_x - (double)b.m_x;
    double dy = (double)a.m_y - (double)b.m_y;
    double square = dx*dx + dy*dy;
    if (square <= 0.0)
        return 0.0;

    // Newton-Raphson square root, so GWS doesn't depend on libm. Starting
    // from a value above the root the iteration decreases monotonically,
    // stop once it no longer does.
    double root = (square > 1.0) ? square : 1.0;
    for (;;)
    {
        double next = 0.5 * (root + square / root);
        if (next >= root)
            break;
        root = next;
    }
    return root;
}
