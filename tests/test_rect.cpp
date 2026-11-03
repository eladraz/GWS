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
 * test_rect.cpp
 *
 * Test the cRect class: corners and sizes, the point-in-shape test, the
 * operators and normalization.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/gwsdef.h"
#include "GWS/point.h"
#include "GWS/shape.h"
#include "GWS/rect.h"
#include "tests.h"

class cTestRect : public cTestObject
{
public:
    void test_constructor()
    {
        cRect rect(10, 20, 30, 50);
        TESTS_ASSERT_EQUAL(rect.getUpperLeftX(), 10);
        TESTS_ASSERT_EQUAL(rect.getUpperLeftY(), 20);
        TESTS_ASSERT_EQUAL(rect.getBottomRightX(), 30);
        TESTS_ASSERT_EQUAL(rect.getBottomRightY(), 50);
        TESTS_ASSERT_EQUAL(rect.getWidth(), 20u);
        TESTS_ASSERT_EQUAL(rect.getHeight(), 30u);

        // Corner point constructor
        cRect fromPoints(cPoint(-5, -5), cPoint(5, 5));
        TESTS_ASSERT(fromPoints.getUpperLeft() == cPoint(-5, -5));
        TESTS_ASSERT(fromPoints.getBottomRight() == cPoint(5, 5));
        TESTS_ASSERT_EQUAL(fromPoints.getWidth(), 10u);
        TESTS_ASSERT_EQUAL(fromPoints.getHeight(), 10u);

        // Default constructor is the empty rectangle at the origin
        cRect empty;
        TESTS_ASSERT(empty.getUpperLeft() == cPoint(0, 0));
        TESTS_ASSERT(empty.getBottomRight() == cPoint(0, 0));
        TESTS_ASSERT_EQUAL(empty.getWidth(), 0u);
        TESTS_ASSERT_EQUAL(empty.getHeight(), 0u);

        // Degenerate (single point) rectangle
        cRect degenerate(5, 5, 5, 5);
        TESTS_ASSERT_EQUAL(degenerate.getWidth(), 0u);
        TESTS_ASSERT_EQUAL(degenerate.getHeight(), 0u);
    }

    void test_setters()
    {
        cRect rect;
        rect.setUpperLeft(1, 2);
        rect.setBottomRight(cPoint(11, 12));
        TESTS_ASSERT(rect.getUpperLeft() == cPoint(1, 2));
        TESTS_ASSERT(rect.getBottomRight() == cPoint(11, 12));
        TESTS_ASSERT_EQUAL(rect.getWidth(), 10u);
        TESTS_ASSERT_EQUAL(rect.getHeight(), 10u);

        rect.setBottomRight(21, 22);
        rect.setUpperLeft(cPoint(0, 0));
        TESTS_ASSERT(rect == cRect(0, 0, 21, 22));
    }

    void test_is_point_inside()
    {
        cRect rect(10, 20, 30, 40);

        // Interior
        TESTS_ASSERT(rect.isPtInShape(cPoint(20, 30)));

        // The border belongs to the shape: corners and edges
        TESTS_ASSERT(rect.isPtInShape(cPoint(10, 20)));
        TESTS_ASSERT(rect.isPtInShape(cPoint(30, 40)));
        TESTS_ASSERT(rect.isPtInShape(cPoint(10, 40)));
        TESTS_ASSERT(rect.isPtInShape(cPoint(30, 20)));
        TESTS_ASSERT(rect.isPtInShape(cPoint(10, 30)));
        TESTS_ASSERT(rect.isPtInShape(cPoint(30, 30)));
        TESTS_ASSERT(rect.isPtInShape(cPoint(20, 20)));
        TESTS_ASSERT(rect.isPtInShape(cPoint(20, 40)));

        // Outside on exactly one axis
        TESTS_ASSERT(!rect.isPtInShape(cPoint(9, 30)));
        TESTS_ASSERT(!rect.isPtInShape(cPoint(31, 30)));
        TESTS_ASSERT(!rect.isPtInShape(cPoint(20, 19)));
        TESTS_ASSERT(!rect.isPtInShape(cPoint(20, 41)));

        // Outside on one axis but still lower than the bottom-right corner in
        // the partial order of cPoint, so the per-axis test must reject it
        TESTS_ASSERT(!rect.isPtInShape(cPoint(5, 25)));
        TESTS_ASSERT(!rect.isPtInShape(cPoint(0, 40)));
        TESTS_ASSERT(!rect.isPtInShape(cPoint(25, 0)));
        // Outside on one axis and higher than the bottom-right corner
        TESTS_ASSERT(!rect.isPtInShape(cPoint(35, 35)));
        TESTS_ASSERT(!rect.isPtInShape(cPoint(25, 45)));

        // Outside on both axes
        TESTS_ASSERT(!rect.isPtInShape(cPoint(0, 0)));
        TESTS_ASSERT(!rect.isPtInShape(cPoint(40, 50)));
        TESTS_ASSERT(!rect.isPtInShape(cPoint(9, 19)));

        // Degenerate rectangle is a single point
        cRect point(5, 5, 5, 5);
        TESTS_ASSERT(point.isPtInShape(cPoint(5, 5)));
        TESTS_ASSERT(!point.isPtInShape(cPoint(5, 6)));
        TESTS_ASSERT(!point.isPtInShape(cPoint(6, 5)));

        // Negative coordinates
        cRect negative(-10, -10, -5, -5);
        TESTS_ASSERT(negative.isPtInShape(cPoint(-7, -7)));
        TESTS_ASSERT(!negative.isPtInShape(cPoint(-4, -7)));
        TESTS_ASSERT(!negative.isPtInShape(cPoint(-7, 0)));

        // Upside-down corners are normalized by isPtInShape
        cRect inverted(30, 40, 10, 20);
        TESTS_ASSERT(inverted.isPtInShape(cPoint(20, 30)));
        TESTS_ASSERT(!inverted.isPtInShape(cPoint(9, 30)));
        TESTS_ASSERT(!inverted.isPtInShape(cPoint(20, 41)));

        // Through the cShape interface
        const cShape& shape = rect;
        TESTS_ASSERT(shape.isPtInShape(cPoint(15, 25)));
        TESTS_ASSERT(!shape.isPtInShape(cPoint(15, 45)));
    }

    void test_move_operator()
    {
        cRect rect(0, 0, 10, 10);
        cRect moved = rect + cPoint(5, -3);
        TESTS_ASSERT(moved == cRect(5, -3, 15, 7));
        TESTS_ASSERT(rect + cPoint(0, 0) == rect);
        // The original rectangle is not changed
        TESTS_ASSERT(rect == cRect(0, 0, 10, 10));
    }

    void test_equality()
    {
        TESTS_ASSERT(cRect(1, 2, 3, 4) == cRect(1, 2, 3, 4));
        TESTS_ASSERT(cRect(1, 2, 3, 4) != cRect(1, 2, 3, 5));
        TESTS_ASSERT(cRect(1, 2, 3, 4) != cRect(0, 2, 3, 4));
        TESTS_ASSERT(!(cRect(1, 2, 3, 4) == cRect(4, 3, 2, 1)));
    }

    void test_less_than()
    {
        TESTS_ASSERT(cRect(0, 0, 10, 10) < cRect(1, 1, 11, 11));
        TESTS_ASSERT(!(cRect(1, 1, 11, 11) < cRect(0, 0, 10, 10)));
        // Not lower than itself
        TESTS_ASSERT(!(cRect(0, 0, 10, 10) < cRect(0, 0, 10, 10)));
        // The upper-left corner is equal, so the rectangle is not lower
        TESTS_ASSERT(!(cRect(0, 0, 10, 10) < cRect(0, 0, 11, 11)));
        // The bottom-right corners are equal, so the rectangle is not lower
        TESTS_ASSERT(!(cRect(0, 0, 10, 10) < cRect(1, 0, 10, 10)));

        TESTS_ASSERT(cRect(1, 1, 11, 11) > cRect(0, 0, 10, 10));
        TESTS_ASSERT(cRect(0, 0, 10, 10) <= cRect(0, 0, 10, 10));
        TESTS_ASSERT(cRect(0, 0, 10, 10) >= cRect(0, 0, 10, 10));
        TESTS_ASSERT(cRect(0, 0, 10, 10) != cRect(0, 0, 10, 11));

        // Incomparable objects (partial order): neither is greater
        TESTS_ASSERT(!(cRect(0, 5, 10, 10) > cRect(5, 0, 10, 20)));
        TESTS_ASSERT(!(cRect(5, 0, 10, 20) > cRect(0, 5, 10, 10)));
    }

    void test_normalize()
    {
        cRect rect(10, 20, 30, 50);
        rect.normalizeRect();
        TESTS_ASSERT(rect == cRect(0, 0, 20, 30));
        TESTS_ASSERT_EQUAL(rect.getWidth(), 20u);
        TESTS_ASSERT_EQUAL(rect.getHeight(), 30u);
    }

    // Perform the test
    virtual void test()
    {
        test_constructor();
        test_setters();
        test_is_point_inside();
        test_move_operator();
        test_equality();
        test_less_than();
        test_normalize();
    }

    // Return the name of the module
    virtual cString getName() { return __FILE__; }
};


// Instance test object
cTestRect g_globalTestRect;
