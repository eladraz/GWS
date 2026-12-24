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
 * test_win95PaintTools.cpp
 *
 * The Win95 tools: the toolbar button border states and the
 * trackbar channel and thumb, pixel for pixel where the design gives them. The canvas starts as FF00FF so
 * that an untouched pixel is visible.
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

} // namespace

class cTestWin95PaintTools : public cTestObject
{
public:
    void test_toolbarButton()
    {
        cWin95Painter p;
        cRasterSurface s;
        // normal: the raised soft bevel
        canvas(s, 22, 22, MARK);
        cSkinDC dc(s);
        p.paintToolbarButton(dc, cRasterRect(0, 0, 22, 22), 0, NULL, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 21, 21), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 20, 20), SHADOW);
        // pressed: the sunken bevel
        canvas(s, 22, 22, MARK);
        cSkinDC dc2(s);
        p.paintToolbarButton(dc2, cRasterRect(0, 0, 22, 22), MOTIF_ST_PRESSED, NULL, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 21, 21), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 20, 20), FACE);
        // checked and not pressed: the sunken edge and the checker inside it
        canvas(s, 22, 22, MARK);
        cSkinDC dc3(s);
        p.paintToolbarButton(dc3, cRasterRect(0, 0, 22, 22), MOTIF_ST_CHECKED, NULL, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 2), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 2), FACE);
        // flat, idle: no border at all
        canvas(s, 22, 22, MARK);
        cSkinDC dc4(s);
        p.paintToolbarButton(dc4, cRasterRect(0, 0, 22, 22), MOTIF_ST_FLAT, NULL, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), FACE);
        // flat and hot: the inner raised edge; flat and pressed: the outer sunken edge
        canvas(s, 22, 22, MARK);
        cSkinDC dc5(s);
        p.paintToolbarButton(dc5, cRasterRect(0, 0, 22, 22), MOTIF_ST_FLAT | MOTIF_ST_HOT, NULL, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 21, 21), SHADOW);
        canvas(s, 22, 22, MARK);
        cSkinDC dc6(s);
        p.paintToolbarButton(dc6, cRasterRect(0, 0, 22, 22), MOTIF_ST_FLAT | MOTIF_ST_PRESSED, NULL, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 21, 21), HILIGHT);
    }

    void test_trackbar()
    {
        cWin95Painter p;
        cRasterSurface s;
        cMotifTrackbar bar;
        bar.minPos = 0;
        bar.maxPos = 10;
        bar.pos = 0;
        canvas(s, 100, 30, MARK);
        cSkinDC dc(s);
        p.paintTrackbar(dc, cRasterRect(0, 0, 100, 30), bar);
        // the channel: sunken
        // (5,13) and (6,14) of the design lie under the thumb at pos 0 (drawn after the channel), so the
        // channel's top-left ring is sampled where the thumb is not
        TESTS_ASSERT_EQUAL(rgbAt(s, 50, 13), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 50, 14), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 94, 13), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 93, 15), FACE);
        // the thumb: raised, no groove
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 5), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 6), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 10, 24), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 9, 23), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 5, 15), FACE);
    }

    virtual void test()
    {
        test_toolbarButton();
        test_trackbar();
    }
    virtual cString getName() { return __FILE__; }
};

cTestWin95PaintTools g_globalTestWin95PaintTools;
