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
 * test_cursorX11.cpp
 *
 * Cursors on the X11 server: every standard cursor glyph, a custom cursor from the
 * hand made AND/XOR pair, setSurfaceCursor (queried back; a round trip on the connection
 * (queryPointer) makes sure the server has processed the request), destroy while set.
 * Needs an X server (with_xvfb).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/stream/ioStream.h"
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

// The same hand made 32x32 pair as test_cursor.cpp: AND row 0 = 0 0 1 1, XOR row 0 = 0 1 1 0
void makeTestPair(cRasterSurface& andMask, cRasterSurface& xorImage)
{
    andMask.createOwned(32, 32, cRasterFormat::makePalette(1), false, 4);
    andMask.fillAll(1);
    xorImage.createOwned(32, 32, cRasterFormat::makePalette(1), false, 4);
    xorImage.fillAll(0);
    andMask.pokePixel(0, 0, 0);
    andMask.pokePixel(1, 0, 0);
    xorImage.pokePixel(1, 0, 1);
    xorImage.pokePixel(2, 0, 1);
}

class cTestCursorX11 : public cTestObject
{
public:
    void test()
    {
        cGwsBackendSelect::setKind(GWS_BACKEND_KIND_NATIVE);
        // Without an X server there is nothing to test
        try
        {
            cGwsLibrary::init();
        }
        catch (cException&)
        {
            cout << "SKIP: test_cursorX11: no X display" << endl;
            return;
        }

        // Every standard glyph and the hidden cursor
        for (uint32 kind = GWS_CURSOR_ARROW; kind <= GWS_CURSOR_HIDDEN; kind++)
        {
            GwsCursor cursor = cGwsLibrary::createStandardCursor((GwsStandardCursor)kind);
            TESTS_ASSERT(cursor != GWS_NO_CURSOR);
            cGwsLibrary::destroyCursor(cursor);
        }

        cGwsSurfaceParams params;
        params.width = 16;
        params.height = 16;
        params.flags = GWS_SURFACE_VISIBLE;
        GwsSurfaceId surface = cGwsLibrary::createSurface(params);
        uint32 buttons = 0;
        uint32 modifiers = 0;
        int32 px = 0;
        int32 py = 0;

        // Standard cursor on the surface, then the default again
        GwsCursor ibeam = cGwsLibrary::createStandardCursor(GWS_CURSOR_IBEAM);
        cGwsLibrary::setSurfaceCursor(surface, ibeam);
        cGwsLibrary::queryPointer(px, py, buttons, modifiers);
        TESTS_ASSERT(cGwsLibrary::getSurfaceCursor(surface) == ibeam);
        cGwsLibrary::setSurfaceCursor(surface, GWS_NO_CURSOR);
        TESTS_ASSERT(cGwsLibrary::getSurfaceCursor(surface) == GWS_NO_CURSOR);

        // Custom cursor from the AND/XOR pair, set and then destroyed while it is shown
        cRasterSurface andMask;
        cRasterSurface xorImage;
        makeTestPair(andMask, xorImage);
        GwsCursor custom = cGwsLibrary::createCursorFromImage(andMask, xorImage, 5, 7);
        cGwsLibrary::setSurfaceCursor(surface, custom);
        cGwsLibrary::queryPointer(px, py, buttons, modifiers);
        TESTS_ASSERT(cGwsLibrary::getSurfaceCursor(surface) == custom);
        cGwsLibrary::destroyCursor(custom);
        cGwsLibrary::queryPointer(px, py, buttons, modifiers);
        TESTS_ASSERT(cGwsLibrary::getSurfaceCursor(surface) == GWS_NO_CURSOR);
        TESTS_GWS_THROWS(GWS_ERROR_BAD_CURSOR, cGwsLibrary::setSurfaceCursor(surface, custom));

        // A hotspot outside the image is refused before X sees the cursor
        cRasterSurface hotBad;
        makeTestPair(andMask, hotBad);
        TESTS_GWS_THROWS(GWS_ERROR_BAD_CURSOR, cGwsLibrary::createCursorFromImage(andMask, hotBad, 40, 0));

        cGwsLibrary::destroyCursor(ibeam);
        cGwsLibrary::destroySurface(surface);
        cGwsLibrary::shutdown();
        cGwsBackendSelect::clear();
    }

    virtual cString getName() { return __FILE__; }
};

cTestCursorX11 g_globalTestCursorX11;

} // namespace
