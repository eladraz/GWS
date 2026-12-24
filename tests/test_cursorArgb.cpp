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

/*
 * test_cursorArgb.cpp
 *
 * ARGB cursor images of the image backend: creation from a width x height 0xAARRGGBB pixmap and a
 * hotspot, the per surface cursor, the query of its size, hotspot and pixels, and the argument checks.
 * Deterministic: no window system is needed.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/array.h"
#include "GWS/exception.h"
#include "GWS/library.h"
#include "GWS/imageBackend.h"
#include "tests.h"

namespace
{

// true when 'call' throws cGwsException with 'error'
#define GWS_THROWS(error, call) \
    ([&]() { try { call; } catch (cGwsException& e) { return e.getID() == (uint32)(error); } return false; }())

}

class cTestCursorArgb : public cTestObject
{
public:
    void test_argbCursor()
    {
        cGwsLibrary::init("image");
        cGwsSurfaceParams params;
        params.flags = GWS_SURFACE_VISIBLE;
        GwsSurfaceId surface = cGwsLibrary::createSurface(params);

        // A 3x2 image: 0xFF112233 at (0,0), 0x80445566 at (2,1), 0 elsewhere
        uint32 pixels[6] = { 0xFF112233, 0, 0, 0, 0, 0x80445566 };
        GwsCursor cursor = cGwsLibrary::createCursorFromArgb(3, 2, pixels, 1, 1);
        TESTS_ASSERT(cursor != GWS_NO_CURSOR);

        uint32 width = 0, height = 0, hotX = 0, hotY = 0;
        cArray<uint32> argb;
        TESTS_ASSERT(cGwsImageBackend::getCursorArgb(cursor, width, height, hotX, hotY, argb));
        TESTS_ASSERT_EQUAL(width, (uint32)3);
        TESTS_ASSERT_EQUAL(height, (uint32)2);
        TESTS_ASSERT_EQUAL(hotX, (uint32)1);
        TESTS_ASSERT_EQUAL(hotY, (uint32)1);
        TESTS_ASSERT_EQUAL(argb.getSize(), (uint32)6);
        TESTS_ASSERT_EQUAL(argb[0], (uint32)0xFF112233);
        TESTS_ASSERT_EQUAL(argb[5], (uint32)0x80445566);
        TESTS_ASSERT_EQUAL(argb[3], (uint32)0);

        // The cursor is set per surface like any other
        cGwsLibrary::setSurfaceCursor(surface, cursor);
        TESTS_ASSERT(cGwsLibrary::getSurfaceCursor(surface) == cursor);

        // The pixels are copied: the caller's buffer may change afterwards
        pixels[0] = 0;
        cGwsImageBackend::getCursorArgb(cursor, width, height, hotX, hotY, argb);
        TESTS_ASSERT_EQUAL(argb[0], (uint32)0xFF112233);

        // Argument checks: zero size, NULL pixmap, hotspot outside the image
        TESTS_ASSERT(GWS_THROWS(GWS_ERROR_BAD_CURSOR, cGwsLibrary::createCursorFromArgb(0, 2, pixels, 0, 0)));
        TESTS_ASSERT(GWS_THROWS(GWS_ERROR_BAD_CURSOR, cGwsLibrary::createCursorFromArgb(3, 2, NULL, 0, 0)));
        TESTS_ASSERT(GWS_THROWS(GWS_ERROR_BAD_CURSOR, cGwsLibrary::createCursorFromArgb(3, 2, pixels, 3, 0)));
        TESTS_ASSERT(GWS_THROWS(GWS_ERROR_BAD_CURSOR, cGwsLibrary::createCursorFromArgb(3, 2, pixels, 0, 2)));

        // Destroying the cursor forgets its pixels; a surface that showed it returns to the default
        cGwsLibrary::destroyCursor(cursor);
        TESTS_ASSERT(!cGwsImageBackend::getCursorArgb(cursor, width, height, hotX, hotY, argb));
        TESTS_ASSERT(cGwsLibrary::getSurfaceCursor(surface) == GWS_NO_CURSOR);

        // A standard cursor is not an ARGB one
        GwsCursor arrow = cGwsLibrary::createStandardCursor(GWS_CURSOR_ARROW);
        TESTS_ASSERT(!cGwsImageBackend::getCursorArgb(arrow, width, height, hotX, hotY, argb));
        cGwsLibrary::shutdown();
    }

    virtual void test()
    {
        test_argbCursor();
    }

    virtual cString getName() { return __FILE__; }
};

cTestCursorArgb g_globalTestCursorArgb;
