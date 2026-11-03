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
 * test_font.cpp
 *
 * Test the cFont class: construction, copying and the equality operators.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/font.h"
#include "tests.h"

class cTestFont : public cTestObject
{
public:
    void test_constructor()
    {
        cFont font(12, true, false, XSTL_STRING("Arial"));
        TESTS_ASSERT_EQUAL(font.tmHeight, 12u);
        TESTS_ASSERT(font.tmBold);
        TESTS_ASSERT(!font.tmItalic);
        TESTS_ASSERT_EQUAL(font.tmFontName, XSTL_STRING("Arial"));
    }

    void test_equal()
    {
        cFont a(12, true, false, XSTL_STRING("Arial"));
        cFont b(12, true, false, XSTL_STRING("Arial"));
        TESTS_ASSERT(a == b);
        TESTS_ASSERT(!(a != b));

        // Copy construction and assignment
        cFont copy(a);
        TESTS_ASSERT(copy == a);
        cFont assigned(1, false, false, XSTL_STRING("Other"));
        TESTS_ASSERT(assigned != a);
        assigned = a;
        TESTS_ASSERT(assigned == a);

        // Empty names are equal too
        cFont emptyA(8, false, false, XSTL_STRING(""));
        cFont emptyB(8, false, false, XSTL_STRING(""));
        TESTS_ASSERT(emptyA == emptyB);
        TESTS_ASSERT(emptyA != a);
    }

    void test_not_equal_per_member()
    {
        cFont base(12, true, false, XSTL_STRING("Arial"));

        // Each member alone makes the fonts different
        TESTS_ASSERT(base != cFont(13, true, false, XSTL_STRING("Arial")));
        TESTS_ASSERT(base != cFont(12, false, false, XSTL_STRING("Arial")));
        TESTS_ASSERT(base != cFont(12, true, true, XSTL_STRING("Arial")));
        TESTS_ASSERT(base != cFont(12, true, false, XSTL_STRING("Courier")));
        TESTS_ASSERT(base != cFont(12, true, false, XSTL_STRING("Arial ")));
        TESTS_ASSERT(base != cFont(12, true, false, XSTL_STRING("")));
        TESTS_ASSERT(!(base == cFont(0, false, true, XSTL_STRING("Courier"))));
    }

    // Perform the test
    virtual void test()
    {
        test_constructor();
        test_equal();
        test_not_equal_per_member();
    }

    // Return the name of the module
    virtual cString getName() { return __FILE__; }
};


// Instance test object
cTestFont g_globalTestFont;
