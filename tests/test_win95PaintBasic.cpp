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
 * test_win95PaintBasic.cpp
 *
 * The Win95 basic painters: the DrawEdge rule with its hand pixels,
 * every single-bit ring, the both-bits rule, the stop on tiny rects; the frame families; the XOR focus.
 * The colours are the Win95 palette (win95Defaults.cpp): C0C0C0 face, FFFFFF highlight, 808080 shadow,
 * 000000 dark shadow. The canvas starts as FF00FF so that an untouched pixel is visible.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

const uint32 FACE = 0x00C0C0C0;
const uint32 LIGHT = 0x00C0C0C0;
const uint32 HILIGHT = 0x00FFFFFF;
const uint32 SHADOW = 0x00808080;
const uint32 DKSHADOW = 0x00000000;
const uint32 MARK = 0x00FF00FF;
const uint32 WINDOWC = 0x00FFFFFF;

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

// A canvas of MARK with the Win95 palette painter and a DC over it
void fresh(cRasterSurface& s, uint32 width, uint32 height)
{
    canvas(s, width, height, MARK);
}

bool isRect(const cRasterRect& a, int32 l, int32 t, int32 r, int32 b)
{
    return a.left == l && a.top == t && a.right == r && a.bottom == b;
}

} // namespace

class cTestWin95PaintBasic : public cTestObject
{
public:
    void test_edgeHand()
    {
        cWin95Painter p;
        cRasterSurface s;
        fresh(s, 8, 6);
        cSkinDC dc(s);
        cRasterRect r = p.paintEdge(dc, cRasterRect(0, 0, 8, 6), WIN95_EDGE_RAISED, false);
        TESTS_ASSERT(isRect(r, 2, 2, 6, 4));
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), LIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 6, 0), LIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 7, 0), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 5), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 6, 1), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 4), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 2), MARK);

        fresh(s, 8, 6);
        cSkinDC dc2(s);
        p.paintEdge(dc2, cRasterRect(0, 0, 8, 6), WIN95_EDGE_RAISED, true);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), LIGHT);
    }

    void test_singleRings()
    {
        cWin95Painter p;
        cRasterSurface s;
        // RAISEDOUTER alone: one ring, the inside untouched
        fresh(s, 8, 6);
        cSkinDC dc(s);
        TESTS_ASSERT(isRect(p.paintEdge(dc, cRasterRect(0, 0, 8, 6), WIN95_BDR_RAISEDOUTER, false), 1, 1, 7, 5));
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), LIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), MARK);
        // SUNKENOUTER alone
        fresh(s, 8, 6);
        cSkinDC dc2(s);
        p.paintEdge(dc2, cRasterRect(0, 0, 8, 6), WIN95_BDR_SUNKENOUTER, false);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 7, 0), HILIGHT);
        // RAISEDINNER alone: the inner ring is ring 0
        fresh(s, 8, 6);
        cSkinDC dc3(s);
        TESTS_ASSERT(isRect(p.paintEdge(dc3, cRasterRect(0, 0, 8, 6), WIN95_BDR_RAISEDINNER, false), 1, 1, 7, 5));
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 7, 5), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), MARK);
        // SUNKENINNER alone
        fresh(s, 8, 6);
        cSkinDC dc4(s);
        p.paintEdge(dc4, cRasterRect(0, 0, 8, 6), WIN95_BDR_SUNKENINNER, false);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 7, 0), LIGHT);
    }

    void test_combinations()
    {
        cWin95Painter p;
        cRasterSurface s;
        // ETCHED: SUNKENOUTER then RAISEDINNER
        fresh(s, 8, 6);
        cSkinDC dc(s);
        TESTS_ASSERT(isRect(p.paintEdge(dc, cRasterRect(0, 0, 8, 6), WIN95_EDGE_ETCHED, false), 2, 2, 6, 4));
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), HILIGHT);
        // BUMP: RAISEDOUTER then SUNKENINNER
        fresh(s, 8, 6);
        cSkinDC dc2(s);
        p.paintEdge(dc2, cRasterRect(0, 0, 8, 6), WIN95_EDGE_BUMP, false);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), LIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), DKSHADOW);
        // Both outer bits: RAISED wins
        fresh(s, 8, 6);
        cSkinDC dc3(s);
        p.paintEdge(dc3, cRasterRect(0, 0, 8, 6), WIN95_BDR_RAISEDOUTER | WIN95_BDR_SUNKENOUTER, false);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), LIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), MARK);
        // Both inner bits: RAISED wins
        fresh(s, 8, 6);
        cSkinDC dc4(s);
        p.paintEdge(dc4, cRasterRect(0, 0, 8, 6), WIN95_BDR_RAISEDINNER | WIN95_BDR_SUNKENINNER, false);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), HILIGHT);
        // No bits: nothing painted, the rect returned
        fresh(s, 8, 6);
        cSkinDC dc5(s);
        TESTS_ASSERT(isRect(p.paintEdge(dc5, cRasterRect(0, 0, 8, 6), 0, false), 0, 0, 8, 6));
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), MARK);
    }

    void test_tinyRects()
    {
        cWin95Painter p;
        cRasterSurface s;
        // 3x3: ring 0 and ring 1 (a single pixel at (1,1)); ring 2 is empty and not painted
        fresh(s, 3, 3);
        cSkinDC dc(s);
        TESTS_ASSERT(isRect(p.paintEdge(dc, cRasterRect(0, 0, 3, 3), WIN95_EDGE_RAISED, false), 2, 2, 1, 1));
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 2), DKSHADOW);   // ring 0's bottom-right corner
        // Empty rect: nothing
        fresh(s, 3, 3);
        cSkinDC dc2(s);
        p.paintEdge(dc2, cRasterRect(1, 1, 1, 1), WIN95_EDGE_RAISED, false);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), MARK);
    }

    void test_frames()
    {
        cWin95Painter p;
        cRasterSurface s;
        // RAISED width 1
        fresh(s, 8, 6);
        cSkinDC dc(s);
        TESTS_ASSERT(isRect(p.paintFrame3D(dc, cRasterRect(0, 0, 8, 6), MOTIF_FRAME_RAISED, 1, false), 1, 1, 7, 5));
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 7, 5), SHADOW);
        // RAISED width 3: EDGE_RAISED rings then a face ring at 2
        fresh(s, 10, 8);
        cSkinDC dc2(s);
        TESTS_ASSERT(isRect(p.paintFrame3D(dc2, cRasterRect(0, 0, 10, 8), MOTIF_FRAME_RAISED, 3, false), 3, 3, 7, 5));
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 2), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 3), MARK);
        // SUNKEN width 4: EDGE_SUNKEN, then face rings 2 and 3
        fresh(s, 12, 10);
        cSkinDC dc3(s);
        TESTS_ASSERT(isRect(p.paintFrame3D(dc3, cRasterRect(0, 0, 12, 10), MOTIF_FRAME_SUNKEN, 4, false), 4, 4, 8, 6));
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 3), FACE);
        // WINDOW width 4: raised rings then face
        fresh(s, 12, 10);
        cSkinDC dc4(s);
        p.paintFrame3D(dc4, cRasterRect(0, 0, 12, 10), MOTIF_FRAME_WINDOW, 4, false);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), LIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 3), FACE);
        // BLACK width 2
        fresh(s, 8, 6);
        cSkinDC dc5(s);
        TESTS_ASSERT(isRect(p.paintFrame3D(dc5, cRasterRect(0, 0, 8, 6), MOTIF_FRAME_BLACK, 2, false), 2, 2, 6, 4));
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 2), MARK);
        // ETCHED_IN and ETCHED_OUT force a width of 2
        fresh(s, 8, 6);
        cSkinDC dc6(s);
        TESTS_ASSERT(isRect(p.paintFrame3D(dc6, cRasterRect(0, 0, 8, 6), MOTIF_FRAME_ETCHED_IN, 5, false), 2, 2, 6, 4));
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), SHADOW);
        // fillInside: the inside is the face
        fresh(s, 8, 6);
        cSkinDC dc7(s);
        p.paintFrame3D(dc7, cRasterRect(0, 0, 8, 6), MOTIF_FRAME_RAISED, 1, true);
        TESTS_ASSERT_EQUAL(rgbAt(s, 4, 3), FACE);
        // width 0 is a width of 1
        fresh(s, 8, 6);
        cSkinDC dc8(s);
        TESTS_ASSERT(isRect(p.paintFrame3D(dc8, cRasterRect(0, 0, 8, 6), MOTIF_FRAME_SUNKEN, 0, false), 1, 1, 7, 5));
    }

    void test_focus()
    {
        cWin95Painter p;
        cRasterSurface s;
        canvas(s, 8, 6, FACE);
        cSkinDC dc(s);
        p.paintFocusRect(dc, cRasterRect(0, 0, 8, 6), 0);
        // (0,0) has x+y even: inverted C0C0C0 is 3F3F3F; (1,0) is untouched
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), (uint32)0x003F3F3F);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 0), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 0), (uint32)0x003F3F3F);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 2), FACE);       // inside: not on the outline
        // A second draw restores the surface
        p.paintFocusRect(dc, cRasterRect(0, 0, 8, 6), 0);
        for (int32 y = 0; y < 6; y++)
            for (int32 x = 0; x < 8; x++)
                TESTS_ASSERT_EQUAL(rgbAt(s, x, y), FACE);
        // On WINDOW the dots are black
        canvas(s, 8, 6, WINDOWC);
        cSkinDC dc2(s);
        p.paintFocusRect(dc2, cRasterRect(0, 0, 8, 6), 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), (uint32)0x00000000);
        // A one pixel high rect: each pixel toggled once
        canvas(s, 8, 6, FACE);
        cSkinDC dc3(s);
        p.paintFocusRect(dc3, cRasterRect(0, 2, 8, 3), 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 2), (uint32)0x003F3F3F);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 2), FACE);
    }

    virtual void test()
    {
        test_edgeHand();
        test_singleRings();
        test_combinations();
        test_tinyRects();
        test_frames();
        test_focus();
    }
    virtual cString getName() { return __FILE__; }
};

cTestWin95PaintBasic g_globalTestWin95PaintBasic;
