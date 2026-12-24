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
 * test_cursor.cpp
 *
 * Cursors: the Win32 AND/XOR rule and the 1 bpp conversion (no window system), the
 * standard and custom cursors of the image backend (stored per surface, freed with destroyCursor).
 * The X11 half is in test_cursorX11.cpp.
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

class cTestCursorRules : public cTestObject
{
public:
    // The Win32 AND/XOR table of GWS/cursor.h
    void test_classify()
    {
        bool drawn = false;
        bool white = false;
        cGwsCursorBits::classify(true, false, drawn, white);
        TESTS_ASSERT(!drawn);
        cGwsCursorBits::classify(true, true, drawn, white);
        TESTS_ASSERT(drawn && !white);
        cGwsCursorBits::classify(false, false, drawn, white);
        TESTS_ASSERT(drawn && !white);
        cGwsCursorBits::classify(false, true, drawn, white);
        TESTS_ASSERT(drawn && white);
    }

    // A hand made 32x32 pair: the bits sent to X (mask, source) and the hotspot
    void test_hand_made_pair()
    {
        cRasterSurface andMask;
        cRasterSurface xorImage;
        makeTestPair(andMask, xorImage);
        cGwsCursorBits bits;
        cGwsCursorBits::fromImage(andMask, xorImage, 5, 7, bits);
        TESTS_ASSERT_EQUAL(bits.width, 32);
        TESTS_ASSERT_EQUAL(bits.height, 32);
        TESTS_ASSERT_EQUAL(bits.hotX, 5);
        TESTS_ASSERT_EQUAL(bits.hotY, 7);
        TESTS_ASSERT_EQUAL(bits.source.getSize(), 4 * 32);
        TESTS_ASSERT_EQUAL(bits.mask.getSize(), 4 * 32);
        // Row 0: x=0 black (drawn, not white), x=1 white, x=2 drawn black, x=3 and up transparent
        TESTS_ASSERT_EQUAL((uint32)bits.mask[0], 0x07);
        TESTS_ASSERT_EQUAL((uint32)bits.source[0], 0x02);
        for (uint32 i = 1; i < 4 * 32; i++)
        {
            if (i >= 4)
            {
                TESTS_ASSERT_EQUAL((uint32)bits.mask[i], 0);
                TESTS_ASSERT_EQUAL((uint32)bits.source[i], 0);
            }
        }
        TESTS_ASSERT_EQUAL((uint32)bits.mask[1], 0);
        TESTS_ASSERT_EQUAL((uint32)bits.mask[2], 0);
        TESTS_ASSERT_EQUAL((uint32)bits.mask[3], 0);
    }

    // A colour XOR image (32 bpp): a non-zero colour is white; the AND mask is 1 bpp
    void test_colour_xor()
    {
        cRasterSurface andMask;
        cRasterSurface xorImage;
        makeMono(andMask, 0);
        xorImage.createOwned(32, 32, cRasterFormat::makeBgrx32(), false, 4);
        xorImage.fillAll(0);
        xorImage.pokePixel(1, 0, 0x00FF0000);
        cGwsCursorBits bits;
        cGwsCursorBits::fromImage(andMask, xorImage, 0, 0, bits);
        // x=0 black, x=1 red -> white; both drawn (AND 0)
        TESTS_ASSERT_EQUAL((uint32)bits.mask[0] & 0x03, 0x03);
        TESTS_ASSERT_EQUAL((uint32)bits.source[0] & 0x03, 0x02);
    }

    // The 1 bpp bit layout: x=9 is bit 1 of byte 1 of row 0; the second row starts at stride 4
    void test_bit_layout()
    {
        cRasterSurface andMask;
        cRasterSurface xorImage;
        makeMono(andMask, 0);
        makeMono(xorImage, 0);
        xorImage.pokePixel(9, 0, 1);
        xorImage.pokePixel(0, 1, 1);
        cGwsCursorBits bits;
        cGwsCursorBits::fromImage(andMask, xorImage, 0, 0, bits);
        TESTS_ASSERT_EQUAL((uint32)bits.source[1], 0x02);
        TESTS_ASSERT_EQUAL((uint32)bits.source[4], 0x01);
        TESTS_ASSERT_EQUAL((uint32)bits.mask[1], 0xFF);
        TESTS_ASSERT_EQUAL((uint32)bits.mask[4], 0xFF);
    }

    // Empty or mismatched pairs and a hotspot outside the image are refused
    void test_bad_images()
    {
        cRasterSurface andMask;
        cRasterSurface xorImage;
        cRasterSurface smallSurface;
        makeMono(andMask, 0);
        makeMono(xorImage, 0);
        smallSurface.createOwned(16, 16, cRasterFormat::makePalette(1), false, 4);
        cGwsCursorBits bits;
        TESTS_GWS_THROWS(GWS_ERROR_BAD_CURSOR,
                         cGwsCursorBits::fromImage(andMask, smallSurface, 0, 0, bits));
        TESTS_GWS_THROWS(GWS_ERROR_BAD_CURSOR,
                         cGwsCursorBits::fromImage(andMask, xorImage, 32, 0, bits));
        TESTS_GWS_THROWS(GWS_ERROR_BAD_CURSOR,
                         cGwsCursorBits::fromImage(andMask, xorImage, 0, 32, bits));
        cRasterSurface empty;
        TESTS_GWS_THROWS(GWS_ERROR_BAD_CURSOR,
                         cGwsCursorBits::fromImage(empty, empty, 0, 0, bits));
    }

    void test()
    {
        test_classify();
        test_hand_made_pair();
        test_colour_xor();
        test_bit_layout();
        test_bad_images();
    }

    virtual cString getName() { return __FILE__; }

};

cTestCursorRules g_globalTestCursorRules;

} // namespace
