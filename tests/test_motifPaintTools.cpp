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
 * test_motifPaintTools.cpp
 *
 * The toolbar button and the trackbar painters with hand-checked pixels on image
 * surfaces.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/skinDC.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "Vision/font/fontCatalog.h"
#include "tests.h"

namespace {

const uint32 TS = 0x00DADADA;
const uint32 BS = 0x00818181;
const uint32 BASE = 0x00C0C0C0;
const uint32 SEL = 0x00A4A4A4;
const uint32 FG = 0x00000000;
const uint32 RED = 0x00FF0000;

void makeSurface(cRasterSurface& surface, uint32 width, uint32 height)
{
    surface.createOwned(width, height, cRasterFormat::makeBgrx32(), false, 4);
    surface.fillAll(surface.pixelFromRGB(0xFF, 0x00, 0xFF));
}

uint32 rgbAt(const cRasterSurface& surface, int32 x, int32 y)
{
    pixelFormat pixel = 0;
    if (!surface.peekPixel(x, y, pixel))
        return 0xFFFFFFFF;
    color rgba;
    surface.rgbFromPixel(pixel, rgba);
    return ((uint32)rgba.red << 16) | ((uint32)rgba.green << 8) | (uint32)rgba.blue;
}

int32 countColor(const cRasterSurface& surface, const cRasterRect& rect, uint32 rgb)
{
    int32 count = 0;
    for (int32 y = rect.top; y < rect.bottom; y++)
        for (int32 x = rect.left; x < rect.right; x++)
            if (rgbAt(surface, x, y) == rgb)
                count++;
    return count;
}

// A 16x16 solid red glyph (no transparency)
void makeGlyph(cRasterSurface& image, cMotifGlyph& glyph)
{
    image.createOwned(16, 16, cRasterFormat::makeBgrx32(), false, 4);
    image.fillAll(image.pixelFromRGB(0xFF, 0x00, 0x00));
    glyph.image = &image;
    glyph.cx = 16;
    glyph.index = 0;
}

// Renders a toolbar button of 22x22 with the state and the glyph into a new surface
void renderButton(cRasterSurface& surface, uint32 state, const cMotifGlyph* glyph)
{
    makeSurface(surface, 22, 22);
    cSkinDC dc(surface);
    cMotifPainter painter;
    painter.paintToolbarButton(dc, cRasterRect(0, 0, 22, 22), state, glyph, NULL, 0);
}

bool sameSurface(const cRasterSurface& a, const cRasterSurface& b, int32 width, int32 height)
{
    for (int32 y = 0; y < height; y++)
        for (int32 x = 0; x < width; x++)
            if (rgbAt(a, x, y) != rgbAt(b, x, y))
                return false;
    return true;
}

} // namespace

class cTestMotifPaintTools : public cTestObject
{
public:
    void test_toolbarFaces()
    {
        cRasterSurface s;
        renderButton(s, 0, NULL);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), TS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 21, 21), BS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 10, 10), BASE);

        renderButton(s, MOTIF_ST_FLAT, NULL);
        TESTS_ASSERT_EQUAL(countColor(s, cRasterRect(0, 0, 22, 22), BASE), 22 * 22);

        renderButton(s, MOTIF_ST_FLAT | MOTIF_ST_HOT, NULL);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), TS);

        renderButton(s, MOTIF_ST_PRESSED, NULL);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 21, 21), TS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 10, 10), SEL);

        renderButton(s, MOTIF_ST_CHECKED, NULL);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), TS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 1), BASE);

        cRasterSurface normal;
        renderButton(normal, 0, NULL);
        cRasterSurface disabledPressed;
        renderButton(disabledPressed, MOTIF_ST_DISABLED | MOTIF_ST_PRESSED, NULL);
        TESTS_ASSERT(sameSurface(normal, disabledPressed, 22, 22));
    }

    void test_toolbarGlyph()
    {
        cRasterSurface image;
        cMotifGlyph glyph;
        makeGlyph(image, glyph);

        cRasterSurface s;
        renderButton(s, 0, &glyph);
        TESTS_ASSERT_EQUAL(countColor(s, cRasterRect(0, 0, 22, 22), RED), 256);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 3), RED);
        TESTS_ASSERT_EQUAL(rgbAt(s, 18, 18), RED);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 2), BASE);

        renderButton(s, MOTIF_ST_PRESSED, &glyph);
        TESTS_ASSERT_EQUAL(rgbAt(s, 4, 4), RED);
        TESTS_ASSERT_EQUAL(rgbAt(s, 19, 19), RED);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 3), SEL);

        // Disabled: the glyph is embossed, bs on the glyph and ts on its lower right edge
        renderButton(s, MOTIF_ST_DISABLED, &glyph);
        TESTS_ASSERT_EQUAL(countColor(s, cRasterRect(3, 3, 19, 19), BS), 256);
        TESTS_ASSERT_EQUAL(countColor(s, cRasterRect(4, 4, 20, 20), TS), 31);
        TESTS_ASSERT_EQUAL(rgbAt(s, 19, 10), TS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 10, 19), TS);
        TESTS_ASSERT_EQUAL(countColor(s, cRasterRect(0, 0, 22, 22), RED), 0);
    }

    void test_trackLayout()
    {
        cMotifPainter painter;
        cMotifTrackbar bar;
        bar.minPos = 0;
        bar.maxPos = 10;
        cMotifTrackLayout layout;
        cRasterRect rect(0, 0, 100, 30);

        bar.pos = 0;
        painter.layoutTrackbar(rect, bar, layout);
        TESTS_ASSERT(layout.thumb == cRasterRect(0, 5, 11, 25));
        TESTS_ASSERT(layout.channel == cRasterRect(5, 13, 95, 17));
        bar.pos = 10;
        painter.layoutTrackbar(rect, bar, layout);
        TESTS_ASSERT(layout.thumb == cRasterRect(89, 5, 100, 25));
        bar.pos = 5;
        painter.layoutTrackbar(rect, bar, layout);
        TESTS_ASSERT(layout.thumb == cRasterRect(45, 5, 56, 25));

        bar.tickFreq = 5;
        painter.layoutTrackbar(rect, bar, layout);
        TESTS_ASSERT(layout.tickArea == cRasterRect(0, 27, 100, 30));

        TESTS_ASSERT_EQUAL(painter.trackPosFromPixel(rect, bar, 50), (int32)5);
        TESTS_ASSERT_EQUAL(painter.trackPosFromPixel(rect, bar, -10), (int32)0);
        TESTS_ASSERT_EQUAL(painter.trackPosFromPixel(rect, bar, 500), (int32)10);

        // Vertical: the transposed numbers
        cMotifTrackbar vbar = bar;
        vbar.vertical = true;
        vbar.pos = 0;
        cRasterRect vrect(0, 0, 30, 100);
        painter.layoutTrackbar(vrect, vbar, layout);
        TESTS_ASSERT(layout.thumb == cRasterRect(5, 0, 25, 11));
        TESTS_ASSERT(layout.channel == cRasterRect(13, 5, 17, 95));
        TESTS_ASSERT(layout.tickArea == cRasterRect(27, 0, 30, 100));
    }

    // Huge ranges: no int32 overflow, the tick loop ends (ticks closer than a pixel merge)
    void test_trackHuge()
    {
        cMotifPainter painter;
        cMotifTrackbar bar;
        bar.minPos = (int32)0x80000000;
        bar.maxPos = 0x7FFFFFFF;
        bar.pos = 0x7FFFFFFF;
        bar.tickFreq = 1;
        cRasterRect rect(0, 0, 100, 30);
        cMotifTrackLayout layout;
        painter.layoutTrackbar(rect, bar, layout);
        TESTS_ASSERT(layout.thumb == cRasterRect(89, 5, 100, 25));
        bar.pos = (int32)0x80000000;
        painter.layoutTrackbar(rect, bar, layout);
        TESTS_ASSERT(layout.thumb == cRasterRect(0, 5, 11, 25));
        bar.pos = 0;
        painter.layoutTrackbar(rect, bar, layout);
        TESTS_ASSERT((layout.thumb.left >= 44) && (layout.thumb.left <= 45));
        TESTS_ASSERT_EQUAL(painter.trackPosFromPixel(rect, bar, 500), 0x7FFFFFFF);
        TESTS_ASSERT_EQUAL(painter.trackPosFromPixel(rect, bar, -500), (int32)0x80000000);
        cRasterSurface s;
        makeSurface(s, 100, 30);
        cSkinDC dc(s);
        painter.paintTrackbar(dc, rect, bar);
        // An inverted range: the thumb stays at the start
        bar.minPos = 10;
        bar.maxPos = 0;
        bar.pos = 5;
        painter.layoutTrackbar(rect, bar, layout);
        TESTS_ASSERT_EQUAL(layout.thumb.left, (int32)0);
        TESTS_ASSERT_EQUAL(painter.trackPosFromPixel(rect, bar, 50), (int32)10);
        painter.paintTrackbar(dc, rect, bar);
    }

    void test_trackPaint()
    {
        cMotifPainter painter;
        cMotifTrackbar bar;
        bar.minPos = 0;
        bar.maxPos = 10;
        bar.tickFreq = 5;
        cRasterRect rect(0, 0, 100, 30);
        cRasterSurface s;

        makeSurface(s, 100, 30);
        cSkinDC dc(s);
        painter.paintTrackbar(dc, rect, bar);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 5), TS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 10, 24), BS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 10), BASE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 5, 10), BS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 20, 13), BS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 20, 16), TS);
        TESTS_ASSERT_EQUAL(rgbAt(s, 94, 16), TS);
        TESTS_ASSERT_EQUAL(countColor(s, cRasterRect(0, 27, 100, 30), FG), 3 * 3);
        TESTS_ASSERT_EQUAL(rgbAt(s, 5, 27), FG);
        TESTS_ASSERT_EQUAL(rgbAt(s, 50, 28), FG);
        TESTS_ASSERT_EQUAL(rgbAt(s, 94, 29), FG);

        cMotifTrackbar pressed = bar;
        pressed.state = MOTIF_ST_PRESSED;
        makeSurface(s, 100, 30);
        cSkinDC pdc(s);
        painter.paintTrackbar(pdc, rect, pressed);
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 10), SEL);

        cMotifTrackbar focused = bar;
        focused.state = MOTIF_ST_FOCUSED;
        makeSurface(s, 100, 30);
        cSkinDC fdc(s);
        painter.paintTrackbar(fdc, rect, focused);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), FG);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 0) == FG, false);

        // Vertical: the ticks are in columns 27..29 at y = 5, 50, 94
        cMotifTrackbar vbar = bar;
        vbar.vertical = true;
        cRasterRect vrect(0, 0, 30, 100);
        makeSurface(s, 30, 100);
        cSkinDC vdc(s);
        painter.paintTrackbar(vdc, vrect, vbar);
        TESTS_ASSERT_EQUAL(rgbAt(s, 28, 5), FG);
        TESTS_ASSERT_EQUAL(rgbAt(s, 28, 50), FG);
        TESTS_ASSERT_EQUAL(rgbAt(s, 28, 94), FG);
        TESTS_ASSERT_EQUAL(countColor(s, cRasterRect(27, 0, 30, 100), FG), 9);
    }

    virtual void test()
    {
        test_toolbarFaces();
        test_toolbarGlyph();
        test_trackLayout();
        test_trackPaint();
        test_trackHuge();
    }

    virtual cString getName() { return __FILE__; }
};

cTestMotifPaintTools g_globalTestMotifPaintTools;
