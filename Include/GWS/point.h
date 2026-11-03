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

#ifndef __TBA_STL_GWS_POINT_H
#define __TBA_STL_GWS_POINT_H

/*
 * point.h
 *
 * Defines the 'point' in the GWS system. The point is a placeholder
 * for the GWS world. It can be negative or positive. The coordinate
 * length describe by the 'gint' defines in the gwsdef.h file.
 * The world can be (0,0) for the left-top point or (width,height) for
 * the top-left point. The cPoint class will be working as proper for
 * both platform.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/operators.h"
#include "GWS/gwsdef.h"

/*
 * class cPoint
 *
 * Define a class which describe point. You can commit "normal" operation
 * over cPoint such as add (+) or substruct (-) or compare (==) without
 * varies for the coordinate world.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cPoint
{
public:
    /*
     * Constructor. Init the point object to be placeholder for (x,y) point.
     * The default setting is for the upper-left corner.
     *
     * x - The x axis coordinate
     * y - The y axis coordinate
     */
    cPoint(gint x = UPPER_LEFT_X, gint y = UPPER_LEFT_Y);

    /*
     * Copy-constructor and operator = will be implement by the compiler as the
     * default copy of all members.
     */

    /*
     * Returns the x axis coordinate
     */
    gint getX() const;

    /*
     * Returns the y axis coordinate
     */
    gint getY() const;

    /*
     * Changes the x axis coordinate
     *
     * x - The new x axis coordinate
     */
    void setX(gint x);

    /*
     * Changes the y axis coordinate
     *
     * y - The new y axis coordinate
     */
    void setY(gint y);

    // Operators

    /*
     * Append other point to this point.
     */
    cPoint& operator+=(const cPoint& other);

    /*
     * Subtract other point from this point.
     */
    cPoint& operator-=(const cPoint& other);

    /*
     * Appends point to other. The new point will be the adding of the
     * two points.
     */
    cPoint operator + (const cPoint& other) const;

    /*
     * Subtract operator. The new point will be the subtract of the
     * this point from 'other'
     */
    cPoint operator - (const cPoint& other) const;

    /*
     * Compare between two points. Return true if the two points pointed
     * to the same location. Notice that the point can be equal although
     * they defined in a different plain (reference-point).
     */
    bool operator == (const cPoint& other) const;

    /*
     * Return true if this point has lower coordinate (in the GWS dimensions
     * world) than other.
     * For coordinate world which the upper-left corner is (0,0) this operator
     * will be the normal operator <. For the other case this operator will be
     * the operator >.
     *
     * Notice that the a pointer is lower than the other if the y's coordinate
     * is lower AND the x's coordinate is lower. The following 'X' are points
     * which lower than Z:
     *
     * (0,0)
     *   XXXXXXXXX
     *   XXXXXXXXX
     *   XXXXXXXXZ (8,3)
     */
    bool operator < (const cPoint& other) const;

    /*
     * Implement operator !=, >, >=, <=. operator < is a PARTIAL order (two
     * cPoints can be incomparable), so the operators are derived from it
     * directly instead of using xStl's MAKE_SIMPLE_OPERATORS, which assumes a
     * total order (it makes both 'a > b' and 'b > a' true for incomparable
     * objects).
     */
    bool operator != (const cPoint& other) const { return !(*this == other); }
    bool operator >  (const cPoint& other) const { return other < *this; }
    bool operator >= (const cPoint& other) const { return (other < *this) || (*this == other); }
    bool operator <= (const cPoint& other) const { return (*this < other) || (*this == other); }

    /*
     * Calculate the distance between two points 'a' and 'b'.
     * The function perform a simple Pythagoras (sqrt(disX^2 + disY^2))
     *
     * a,b - The points for the calculation
     *
     * Returns the distance
     */
    static double getDistance(const cPoint& a, const cPoint& b);

private:
    // For writing short-cuts.
    friend class cRect;

    // The x axis coordinate.
    gint m_x;
    // The y axis coordinate.
    gint m_y;
};

#endif // __TBA_STL_GWS_POINT_H
