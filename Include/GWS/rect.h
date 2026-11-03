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

#ifndef __TBA_STL_GWS_RECT_H
#define __TBA_STL_GWS_RECT_H

/*
 * rect.h
 *
 * Defines the 'rect' concept.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/operators.h"
#include "GWS/gwsdef.h"
#include "GWS/point.h"
#include "GWS/shape.h"

/*
 * class cRect
 *
 * Define the rectangle shape, which is two points that creates a box.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cRect : public cShape
{
public:
    /*
     * Constructor. Create a rectangle object with dimension of upperLeft-
     * bottomRight. The upper point should be equal or less than bottomRight.
     * TRACE will be sends when the points are reverts.
     *
     * upperLeft   - The upper left corner
     * bottomRight - The bottom right corner
     */
    cRect(const cPoint& upperLeft,
          const cPoint& bottomRight);

    /*
     * Constructor. Create a rectangle object with dimension of (x1,y1)-(x2,y2)
     * The upper point should be equal or less than bottomRight. TRACE will be
     * sends when the points are reverts.
     *
     * (x1,y1) - The upper left corner
     * (x2,y2) - The bottom right corner
     */
    cRect(gint x1 = UPPER_LEFT_X,
          gint y1 = UPPER_LEFT_Y,
          gint x2 = UPPER_LEFT_X,
          gint y2 = UPPER_LEFT_Y);

    /*
     * Copy constructor and operator = will be implement by the normal compiler's
     * implementation, which is copy all members: "m_upperLeft, m_bottomRight"
     */

    /*
     * Returns the upper-left corner point.
     */
    const cPoint& getUpperLeft() const;

    /*
     * Returns the bottom-right corner point.
     */
    const cPoint& getBottomRight() const;

    /*
     * Changes the upper-left corner. This function doesn't checks the validate
     * of the rectangle. This allows changing the position of the rectangle
     * without worrying about whether the rectangle is upside-down or not.
     *
     * upperLeft - The new upper left corner.
     * (x,y) - The new upper left corner.
     */
    void setUpperLeft(const cPoint& upperLeft);
    void setUpperLeft(gint x, gint y);

    /*
     * Changes the bottom-right corner. This function doesn't checks the validate
     * of the rectangle. This allows changing the position of the rectangle
     * without worrying about whether the rectangle is upside-down or not.
     *
     * bottomRight - The new bottom-right corner.
     * (x,y) - The new bottom-right corner.
     */
    void setBottomRight(const cPoint& bottomRight);
    void setBottomRight(gint x, gint y);

    /*
     * Calculate the width or the height of the rectangle and return it. The
     * function returns a positive number in both different coordinate world.
     * The function throws exception (In debug only) if the points are not
     * located in the right way (upperLeft < bottomRight)
     */
    guint getWidth() const;
    guint getHeight() const;

    /*
     * Returns the 4 coordinate of the rectangle.
     */
    gint getUpperLeftX() const;
    gint getUpperLeftY() const;
    gint getBottomRightX() const;
    gint getBottomRightY() const;

    /*
     * The function change the coordinate of the rectangle to begin with start
     * position of the screen and end with the (width,height) point of the old
     * rectangle.
     *
     * Note: The position of the rectangle is not from the starting (0,0) but
     * depend over the system coordinates.
     */
    void normalizeRect();

    /*
     * Returns true is a point is inside the rectangle.
     */
    virtual bool isPtInShape(const cPoint& pt) const;

    // Operators

    /*
     * Appends to the rectangle a point. The function in fact move a rectangle
     * by (pt.x, pt.y) points. The point of-course can be negative.
     */
    cRect operator + (const cPoint& pt) const;

    /*
     * Return true if two rectangles are equals.
     */
    bool operator == (const cRect& other) const;

    /*
     * Returns true if this rectangle is lower than other rectangle.
     * The rectangle is lower only if the upper coordinate is lower and
     * the bottom-coordinate is lower.
     */
    bool operator < (const cRect& other) const;

    /*
     * Implement operator !=, >, >=, <=. operator < is a PARTIAL order (two
     * cRects can be incomparable), so the operators are derived from it
     * directly instead of using xStl's MAKE_SIMPLE_OPERATORS, which assumes a
     * total order (it makes both 'a > b' and 'b > a' true for incomparable
     * objects).
     */
    bool operator != (const cRect& other) const { return !(*this == other); }
    bool operator >  (const cRect& other) const { return other < *this; }
    bool operator >= (const cRect& other) const { return (other < *this) || (*this == other); }
    bool operator <= (const cRect& other) const { return (*this < other) || (*this == other); }

private:
    /*
     * Debug builds: trace a warning when the corners are inverted.
     */
    void checkCorners() const;

    // The upper-left corner
    cPoint m_upperLeft;
    // The bottom-right corner
    cPoint m_bottomRight;
};

#endif // __TBA_STL_GWS_RECT_H
