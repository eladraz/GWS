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
 * test_cursorImage.cpp
 *
 * Cursors on the image backend: every standard kind, custom cursors, the surface query,
 * destroyCursor while set. No window system needed.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/except/exception.h"
#include "Vision/raster/rasterSurface.h"
#include "GWS/exception.h"
#include "GWS/cursor.h"
#include "GWS/library.h"
#include "GWS/imageBackend.h"
#include "tests.h"

namespace
{

// Expect the library error 'code' from 'command'
#define TESTS_GWS_THROWS(code, command)                    \
    {                                                      \
        bool thrown_ = false;                              \
        try { command; }                                   \
        catch (cGwsException& e_) {                        \
            thrown_ = (e_.getID() == (uint32)(code));      \
        }                                                  \
        TESTS_ASSERT(thrown_);                             \
    }

// A 32x32 1 bpp surface: index 0 is black, index 1 white (the default palette). 'fill' is the index.
void makeMono(cRasterSurface& raster, uint32 fill)
{
    raster.createOwned(32, 32, cRasterFormat::makePalette(1), false, 4);
    raster.fillAll(fill);
}

// The custom test pair of the cursor tests: row 0 holds the four Win32 rules (x = 0..3), the rest is
// transparent. AND: (0,0)=0 (1,0)=0 (2,0)=1 (3,0)=1, else 1.  XOR: (1,0)=1 (2,0)=1, else 0.
// Expected X11 rows: row 0 mask 0x07 source 0x02 (black, white, inverted-as-black), row 1+ empty.
void makeTestPair(cRasterSurface& andMask, cRasterSurface& xorImage)
{
    makeMono(andMask, 1);
    makeMono(xorImage, 0);
    andMask.pokePixel(0, 0, 0);
    andMask.pokePixel(1, 0, 0);
    xorImage.pokePixel(1, 0, 1);
    xorImage.pokePixel(2, 0, 1);
}

class cTestCursorImage : public cTestObject
{
public:
    void test()
    {
        test_image_cursors();
    }

    virtual cString getName() { return __FILE__; }

    void test_image_cursors()
    {
        cGwsBackendSelect::clear();
        cGwsLibrary::init("image");
        cGwsSurfaceParams params;
        params.width = 8;
        params.height = 8;
        params.flags = GWS_SURFACE_VISIBLE;
        GwsSurfaceId surface = cGwsLibrary::createSurface(params);

        for (uint32 kind = GWS_CURSOR_ARROW; kind <= GWS_CURSOR_HIDDEN; kind++)
        {
            GwsCursor cursor = cGwsLibrary::createStandardCursor((GwsStandardCursor)kind);
            TESTS_ASSERT(cursor != GWS_NO_CURSOR);
            cGwsLibrary::destroyCursor(cursor);
        }

        TESTS_ASSERT(cGwsLibrary::getSurfaceCursor(surface) == GWS_NO_CURSOR);
        GwsCursor arrow = cGwsLibrary::createStandardCursor(GWS_CURSOR_ARROW);
        cGwsLibrary::setSurfaceCursor(surface, arrow);
        TESTS_ASSERT(cGwsLibrary::getSurfaceCursor(surface) == arrow);

        cRasterSurface andMask;
        cRasterSurface xorImage;
        makeTestPair(andMask, xorImage);
        GwsCursor custom = cGwsLibrary::createCursorFromImage(andMask, xorImage, 5, 7);
        TESTS_ASSERT(custom != GWS_NO_CURSOR);
        cGwsLibrary::setSurfaceCursor(surface, custom);
        TESTS_ASSERT(cGwsLibrary::getSurfaceCursor(surface) == custom);

        // Destroyed while set: the surface is back on its default cursor and the handle is dead
        cGwsLibrary::destroyCursor(custom);
        TESTS_ASSERT(cGwsLibrary::getSurfaceCursor(surface) == GWS_NO_CURSOR);
        TESTS_GWS_THROWS(GWS_ERROR_BAD_CURSOR, cGwsLibrary::destroyCursor(custom));
        TESTS_GWS_THROWS(GWS_ERROR_BAD_CURSOR, cGwsLibrary::setSurfaceCursor(surface, custom));
        TESTS_GWS_THROWS(GWS_ERROR_BAD_SURFACE, cGwsLibrary::setSurfaceCursor(surface + 1000, arrow));

        // The default cursor, then a surface destroyed while it shows the arrow (shutdown frees arrow)
        cGwsLibrary::setSurfaceCursor(surface, GWS_NO_CURSOR);
        TESTS_ASSERT(cGwsLibrary::getSurfaceCursor(surface) == GWS_NO_CURSOR);
        cGwsLibrary::setSurfaceCursor(surface, arrow);
        cGwsLibrary::destroySurface(surface);
        cGwsLibrary::shutdown();
    }
};

cTestCursorImage g_globalTestCursorImage;

} // namespace
