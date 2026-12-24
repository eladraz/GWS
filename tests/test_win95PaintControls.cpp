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
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "Vision/raster/rasterSurface.h"
#include "GWS/skinDC.h"
#include "GWS/Win95Style/win95Paint.h"
#include "tests.h"

/*
 * test_win95PaintControls.cpp
 *
 * The Win95 controls: the push button, check box and radio
 * button contracts, pixel for pixel where the design gives the picture. The canvas starts as FF00FF so
 * that an untouched pixel is visible. There is no font in these tests: the labels draw nothing.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

const uint32 FACE = 0x00C0C0C0;
const uint32 HILIGHT = 0x00FFFFFF;
const uint32 SHADOW = 0x00808080;
const uint32 DKSHADOW = 0x00000000;
const uint32 MARK = 0x00FF00FF;

uint32 rgbAt(const cRasterSurface& s, int32 x, int32 y)
{
    pixelFormat p = 0;
    if (!s.peekPixel(x, y, p))
        return 0xFFFFFFFF;
    color c;
    s.rgbFromPixel(p, c);
    return ((uint32)c.red << 16) | ((uint32)c.green << 8) | (uint32)c.blue;
}

void canvas(cRasterSurface& s, uint32 width, uint32 height, uint32 rgb)
{
    s.createOwned(width, height, cRasterFormat::makeBgrx32(), false, 4);
    s.fillAll(s.pixelFromRGB((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF));
}

// The radio art: S shadow, H highlight, K dark shadow, L light, '.' window,
// X window text (the dot), ' ' untouched (MARK)
const char* kRadioArt[12] = {
    "    SSSS    ",
    "  SSKKKKSS  ",
    " SKK....KLH ",
    " SK......LH ",
    "SK...XX...LH",
    "SK..XXXX..LH",
    "SK..XXXX..LH",
    "SK...XX...LH",
    " SK......LH ",
    " SLL....LLH ",
    "  HHLLLLHH  ",
    "    HHHH    " };

// The radio art of an unchecked button: the dot's pixels are window
uint32 artColor(char c, bool checkedDot)
{
    switch (c)
    {
    case 'S': return SHADOW;
    case 'H': return HILIGHT;
    case 'K': return DKSHADOW;
    case 'L': return FACE;
    case 'X': return checkedDot ? DKSHADOW : HILIGHT;
    case '.': return HILIGHT;
    default:  return MARK;
    }
}

} // namespace

class cTestWin95Controls : public cTestObject
{
public:
    void test_push()
    {
        cWin95Painter p;
        cRasterSurface s;
        // normal: the raised bevel of EDGE_RAISED soft, the face inside
        canvas(s, 40, 20, MARK);
        cSkinDC dc(s);
        p.paintPushButton(dc, cRasterRect(0, 0, 40, 20), 0, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 38, 0), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 39, 0), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 19), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 38, 18), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 18), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 20, 10), FACE);
        // default: a black frame, then the bevel inside it
        canvas(s, 40, 20, MARK);
        cSkinDC dc2(s);
        p.paintPushButton(dc2, cRasterRect(0, 0, 40, 20), MOTIF_ST_DEFAULT, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 39, 19), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 2), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 37, 17), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 38, 18), DKSHADOW);
        // pressed: a black frame and a shadow ring; the face stays
        canvas(s, 40, 20, MARK);
        cSkinDC dc3(s);
        p.paintPushButton(dc3, cRasterRect(0, 0, 40, 20), MOTIF_ST_PRESSED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 38, 18), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 2), FACE);
        // focused: the XOR dots of the rect inset by four
        canvas(s, 40, 20, MARK);
        cSkinDC dc4(s);
        p.paintPushButton(dc4, cRasterRect(0, 0, 40, 20), MOTIF_ST_FOCUSED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 4, 4), (uint32)0x003F3F3F);
        TESTS_ASSERT_EQUAL(rgbAt(s, 5, 4), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 6, 4), (uint32)0x003F3F3F);
    }

    void test_check()
    {
        cWin95Painter p;
        cRasterSurface s;
        canvas(s, 13, 13, MARK);
        cSkinDC dc(s);
        p.paintCheck(dc, cRasterRect(0, 0, 13, 13), 0, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 11, 0), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 12, 0), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 12), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 11, 1), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 11), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 6, 6), HILIGHT);
        // checked: the tick, and the window inside
        canvas(s, 13, 13, MARK);
        cSkinDC dc2(s);
        p.paintCheck(dc2, cRasterRect(0, 0, 13, 13), MOTIF_ST_CHECKED, NULL, 0);
        const int32 tick[5][2] = { {3, 5}, {3, 7}, {9, 3}, {9, 5}, {6, 7} };
        for (int32 i = 0; i < 5; i++)
            TESTS_ASSERT_EQUAL(rgbAt(s, tick[i][0], tick[i][1]), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 4, 4), HILIGHT);
        // pressed and unchecked: the face in the interior
        canvas(s, 13, 13, MARK);
        cSkinDC dc3(s);
        p.paintCheck(dc3, cRasterRect(0, 0, 13, 13), MOTIF_ST_PRESSED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 6, 6), FACE);
        // disabled and checked: the face inside, the tick in shadow
        canvas(s, 13, 13, MARK);
        cSkinDC dc4(s);
        p.paintCheck(dc4, cRasterRect(0, 0, 13, 13), MOTIF_ST_CHECKED | MOTIF_ST_DISABLED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 4, 4), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 5), SHADOW);
        // indeterminate: a checker of highlight and face, the tick in shadow
        canvas(s, 13, 13, MARK);
        cSkinDC dc5(s);
        p.paintCheck(dc5, cRasterRect(0, 0, 13, 13), MOTIF_ST_INDETERMINATE, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 2), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 2), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 5), SHADOW);
    }

    void test_radioArt()
    {
        cWin95Painter p;
        for (int32 variant = 0; variant < 2; variant++)
        {
            uint32 state = variant ? MOTIF_ST_CHECKED : 0;
            cRasterSurface s;
            canvas(s, 13, 13, MARK);
            cSkinDC dc(s);
            p.paintRadio(dc, cRasterRect(0, 0, 13, 13), state, NULL, 0);
            for (int32 y = 0; y < 12; y++)
                for (int32 x = 0; x < 13; x++)
                {
                    char c = (x < 12) ? kRadioArt[y][x] : ' ';
                    // the art's dot is the 'X' pixels; unchecked they are the window colour
                    uint32 want = artColor(c, variant != 0);
                    if (c == 'X' && variant == 0)
                        want = HILIGHT;
                    TESTS_ASSERT_EQUAL(rgbAt(s, x, y), want);
                }
            // row 12 is outside the disc
            TESTS_ASSERT_EQUAL(rgbAt(s, 0, 12), MARK);
        }
        // disabled and checked: the dot in shadow, the interior in the face
        cRasterSurface s;
        canvas(s, 13, 13, MARK);
        cSkinDC dc(s);
        p.paintRadio(dc, cRasterRect(0, 0, 13, 13), MOTIF_ST_CHECKED | MOTIF_ST_DISABLED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 5, 4), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 4), FACE);
    }

    virtual void test()
    {
        test_push();
        test_check();
        test_radioArt();
    }
    virtual cString getName() { return __FILE__; }
};

cTestWin95Controls g_globalTestWin95Controls;
