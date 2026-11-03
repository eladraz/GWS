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
 * test_point.cpp
 *
 * Test the cPoint class: construction, arithmetic, comparison operators and
 * the distance function.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/gwsdef.h"
#include "GWS/point.h"
#include "tests.h"

/*
 * Returns true if 'a' and 'b' are equal up to a relative error of 1e-9.
 */
static bool isNear(double a, double b)
{
    double diff = a - b;
    if (diff < 0)
    {
        diff = -diff;
    }
    double scale = (b < 0) ? -b : b;
    return diff <= (1e-9 * scale) + 1e-12;
}

class cTestPoint : public cTestObject
{
public:
    void test_constructor()
    {
        cPoint defaultPoint;
        TESTS_ASSERT_EQUAL(defaultPoint.getX(), 0);
        TESTS_ASSERT_EQUAL(defaultPoint.getY(), 0);

        cPoint point(-7, 12);
        TESTS_ASSERT_EQUAL(point.getX(), -7);
        TESTS_ASSERT_EQUAL(point.getY(), 12);

        cPoint copy(point);
        TESTS_ASSERT(copy == point);
        TESTS_ASSERT_EQUAL(copy.getX(), -7);
        TESTS_ASSERT_EQUAL(copy.getY(), 12);
    }

    void test_setters()
    {
        cPoint point;
        point.setX(3);
        point.setY(-3);
        TESTS_ASSERT_EQUAL(point.getX(), 3);
        TESTS_ASSERT_EQUAL(point.getY(), -3);
        TESTS_ASSERT(point == cPoint(3, -3));
    }

    void test_arithmetic()
    {
        cPoint a(1, 2);
        cPoint b(3, 4);

        cPoint sum = a + b;
        TESTS_ASSERT(sum == cPoint(4, 6));
        TESTS_ASSERT(b - a == cPoint(2, 2));
        TESTS_ASSERT(a - b == cPoint(-2, -2));
        TESTS_ASSERT(cPoint(5, 7) + cPoint(-2, 3) == cPoint(3, 10));

        // Compound operators modify the left-hand side only
        a += b;
        TESTS_ASSERT(a == cPoint(4, 6));
        TESTS_ASSERT(b == cPoint(3, 4));
        a -= b;
        TESTS_ASSERT(a == cPoint(1, 2));
        TESTS_ASSERT(b == cPoint(3, 4));

        // Adding zero is the identity
        TESTS_ASSERT(a + cPoint() == a);
    }

    void test_equality()
    {
        TESTS_ASSERT(cPoint(1, 2) == cPoint(1, 2));
        TESTS_ASSERT(cPoint(1, 2) != cPoint(2, 1));
        TESTS_ASSERT(cPoint(1, 2) != cPoint(1, 3));
        TESTS_ASSERT(cPoint(1, 2) != cPoint(0, 2));
        TESTS_ASSERT(!(cPoint(1, 2) == cPoint(2, 1)));
    }

    void test_less_than()
    {
        // Strictly lower in both coordinates
        TESTS_ASSERT(cPoint(1, 1) < cPoint(2, 2));
        TESTS_ASSERT(!(cPoint(2, 2) < cPoint(1, 1)));
        // Equal in one coordinate is still lower
        TESTS_ASSERT(cPoint(1, 1) < cPoint(1, 2));
        TESTS_ASSERT(cPoint(1, 1) < cPoint(2, 1));
        // A point is not lower than itself
        TESTS_ASSERT(!(cPoint(1, 1) < cPoint(1, 1)));
        // Points which are lower in one coordinate and higher in the other
        // are not comparable
        TESTS_ASSERT(!(cPoint(2, 1) < cPoint(1, 2)));
        TESTS_ASSERT(!(cPoint(1, 2) < cPoint(2, 1)));
        // Negative coordinates
        TESTS_ASSERT(cPoint(-5, -5) < cPoint(0, 0));
        // The example from point.h: every point up to (8,3) is lower
        TESTS_ASSERT(cPoint(0, 0) < cPoint(8, 3));
        TESTS_ASSERT(cPoint(8, 2) < cPoint(8, 3));
        TESTS_ASSERT(!(cPoint(9, 1) < cPoint(8, 3)));
        TESTS_ASSERT(!(cPoint(8, 4) < cPoint(8, 3)));
    }

    void test_comparison_macros()
    {
        TESTS_ASSERT(cPoint(2, 2) > cPoint(1, 1));
        TESTS_ASSERT(!(cPoint(1, 1) > cPoint(1, 1)));
        TESTS_ASSERT(cPoint(1, 1) >= cPoint(1, 1));
        TESTS_ASSERT(cPoint(1, 1) <= cPoint(1, 1));
        TESTS_ASSERT(cPoint(1, 1) <= cPoint(1, 2));
        TESTS_ASSERT(!(cPoint(1, 2) <= cPoint(1, 1)));
        TESTS_ASSERT(cPoint(1, 1) != cPoint(1, 2));

        // Incomparable objects (partial order): neither is greater
        TESTS_ASSERT(!(cPoint(2, 1) > cPoint(1, 2)));
        TESTS_ASSERT(!(cPoint(1, 2) > cPoint(2, 1)));
    }

    void test_distance()
    {
        TESTS_ASSERT(cPoint::getDistance(cPoint(0, 0), cPoint(0, 0)) == 0.0);
        TESTS_ASSERT(cPoint::getDistance(cPoint(-4, 9), cPoint(-4, 9)) == 0.0);

        // Pythagoras: 3-4-5 triangle
        TESTS_ASSERT(isNear(cPoint::getDistance(cPoint(0, 0), cPoint(3, 4)), 5.0));
        TESTS_ASSERT(isNear(cPoint::getDistance(cPoint(-3, -4), cPoint(0, 0)), 5.0));

        // Diagonal of a unit square
        TESTS_ASSERT(isNear(cPoint::getDistance(cPoint(1, 1), cPoint(2, 2)),
                            1.4142135623730951));

        // Axis aligned distances
        TESTS_ASSERT(isNear(cPoint::getDistance(cPoint(0, 0), cPoint(0, 1)), 1.0));
        TESTS_ASSERT(isNear(cPoint::getDistance(cPoint(-3, 0), cPoint(4, 0)), 7.0));

        // Symmetry
        cPoint a(12, -5);
        cPoint b(-30, 77);
        TESTS_ASSERT(isNear(cPoint::getDistance(a, b),
                            cPoint::getDistance(b, a)));
    }

    void test_distance_large_coordinates()
    {
        // dx*dx does not fit into gint (46341^2 > 2^31-1), the distance must
        // still be exact.
        TESTS_ASSERT(isNear(cPoint::getDistance(cPoint(0, 0), cPoint(46341, 0)),
                            46341.0));
        TESTS_ASSERT(isNear(cPoint::getDistance(cPoint(0, 0), cPoint(70000, 70000)),
                            70000.0 * 1.4142135623730951));

        // Extreme gint values: the difference is 2^32-1 and must not wrap.
        cPoint maxPoint(2147483647, 0);
        cPoint minPoint(-2147483648, 0);
        TESTS_ASSERT(isNear(cPoint::getDistance(maxPoint, minPoint), 4294967295.0));

        cPoint maxCorner(2147483647, 2147483647);
        cPoint minCorner(-2147483648, -2147483648);
        TESTS_ASSERT(isNear(cPoint::getDistance(maxCorner, minCorner),
                            4294967295.0 * 1.4142135623730951));
    }

    // Perform the test
    virtual void test()
    {
        test_constructor();
        test_setters();
        test_arithmetic();
        test_equality();
        test_less_than();
        test_comparison_macros();
        test_distance();
        test_distance_large_coordinates();
    }

    // Return the name of the module
    virtual cString getName() { return __FILE__; }
};


// Instance test object
cTestPoint g_globalTestPoint;
