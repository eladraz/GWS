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
 * test_skinDC.cpp
 *
 * cSkinDC over image surfaces (no window system). Pixel expectations are
 * hand-computed values.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/skinDC.h"
#include "Vision/font/fontCatalog.h"
#include "tests.h"

namespace {

const uint32 MAGENTA = 0x00FF00FF;   // untouched pixels of every test surface

// A 32 bpp BGRX surface filled with magenta.
void makeSurface(cRasterSurface& surface, uint32 width, uint32 height)
{
    surface.createOwned(width, height, cRasterFormat::makeBgrx32(), false, 4);
    surface.fillAll(surface.pixelFromRGB(0xFF, 0x00, 0xFF));
}

// The 0x00RRGGBB value of a pixel, or 0xFFFFFFFF outside the surface.
uint32 rgbAt(const cRasterSurface& surface, int32 x, int32 y)
{
    pixelFormat pixel = 0;
    if (!surface.peekPixel(x, y, pixel))
        return 0xFFFFFFFF;
    color rgba;
    surface.rgbFromPixel(pixel, rgba);
    return ((uint32)rgba.red << 16) | ((uint32)rgba.green << 8) | (uint32)rgba.blue;
}

// Number of pixels of the surface that were changed from magenta.
int32 countTouched(const cRasterSurface& surface)
{
    int32 count = 0;
    for (int32 y = 0; y < (int32)surface.getHeight(); y++)
        for (int32 x = 0; x < (int32)surface.getWidth(); x++)
            if (rgbAt(surface, x, y) != MAGENTA)
                count++;
    return count;
}

// Whether the pixel (x, y) was painted (any color other than magenta).
bool touched(const cRasterSurface& surface, int32 x, int32 y)
{
    return rgbAt(surface, x, y) != MAGENTA;
}

} // namespace

class cTestSkinDC : public cTestObject
{
public:
    void test_defaults()
    {
        cRasterSurface surface;
        makeSurface(surface, 10, 4);
        cSkinDC dc(surface);
        TESTS_ASSERT_EQUAL(dc.getOriginX(), (int32)0);
        TESTS_ASSERT_EQUAL(dc.getOriginY(), (int32)0);
        TESTS_ASSERT_EQUAL(dc.getLineWidth(), (uint32)1);
        TESTS_ASSERT_EQUAL((int)dc.getLineStyle(), (int)cSkinDC::LINE_SOLID);
        TESTS_ASSERT(dc.getFont().getPointer() == NULL);
        TESTS_ASSERT_EQUAL(dc.getTextHeight(), (int32)0);
        dc.setLineWidth(0);
        TESTS_ASSERT_EQUAL(dc.getLineWidth(), (uint32)1);
        dc.setLineWidth(3);
        TESTS_ASSERT_EQUAL(dc.getLineWidth(), (uint32)3);
    }

    void test_runs()
    {
        cRasterSurface surface;
        makeSurface(surface, 10, 4);
        cSkinDC dc(surface);
        dc.hline(2, 6, 1, 0xFF0000);
        for (int32 x = 0; x < 10; x++)
            TESTS_ASSERT_EQUAL(touched(surface, x, 1), (x >= 2) && (x < 6));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 1), (uint32)0xFF0000);
        TESTS_ASSERT_EQUAL(countTouched(surface), 4);

        makeSurface(surface, 10, 4);
        dc.vline(3, 0, 4, 0x00FF00);
        TESTS_ASSERT_EQUAL(countTouched(surface), 4);
        for (int32 y = 0; y < 4; y++)
            TESTS_ASSERT_EQUAL(rgbAt(surface, 3, y), (uint32)0x00FF00);

        makeSurface(surface, 10, 4);
        dc.fillRect(cRasterRect(1, 1, 4, 4), 0x0000FF);
        TESTS_ASSERT_EQUAL(countTouched(surface), 9);
        dc.setPixel(9, 3, 0x123456);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 9, 3), (uint32)0x123456);
    }

    void test_origin_and_clip()
    {
        cRasterSurface surface;
        makeSurface(surface, 10, 4);
        cSkinDC dc(surface);
        dc.setOrigin(2, 1);
        TESTS_ASSERT_EQUAL(dc.getOriginX(), (int32)2);
        dc.setForegroundColor(0x010203);
        dc.setPixel(0, 0, 0x010203);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 1), (uint32)0x010203);
        TESTS_ASSERT_EQUAL(countTouched(surface), 1);

        dc.setOrigin(0, 0);
        makeSurface(surface, 10, 4);
        cSkinDC clipped(surface);
        clipped.setClipRect(cRasterRect(0, 0, 3, 3));
        clipped.fillRect(cRasterRect(0, 0, 10, 4), 0x00FF00);
        TESTS_ASSERT_EQUAL(countTouched(surface), 9);
        clipped.clearClip();
        clipped.fillRect(cRasterRect(0, 0, 10, 4), 0x00FF00);
        TESTS_ASSERT_EQUAL(countTouched(surface), 40);
    }

    void test_color_565()
    {
        cRasterSurface surface;
        surface.createOwned(4, 4, cRasterFormat::makeRgb565(), false, 4);
        surface.fillAll(0);
        cSkinDC dc(surface);
        dc.fillRect(cRasterRect(0, 0, 4, 4), 0x336699);
        pixelFormat expected = surface.pixelFromRGB(0x33, 0x66, 0x99);
        pixelFormat pixel = 0;
        TESTS_ASSERT(surface.peekPixel(1, 2, pixel));
        TESTS_ASSERT_EQUAL(pixel, expected);
        TESTS_ASSERT_EQUAL(dc.pixelOf(0x336699), expected);
    }

    void test_lines()
    {
        cRasterSurface surface;
        makeSurface(surface, 32, 32);
        cSkinDC dc(surface);
        dc.setForegroundColor(0xFF0000);

        dc.line(0, 0, 5, 0);                       // solid: both ends
        TESTS_ASSERT_EQUAL(countTouched(surface), 6);
        for (int32 x = 0; x <= 5; x++)
            TESTS_ASSERT(touched(surface, x, 0));

        makeSurface(surface, 32, 32);
        dc.line(0, 0, 3, 3);
        TESTS_ASSERT_EQUAL(countTouched(surface), 4);
        for (int32 k = 0; k <= 3; k++)
            TESTS_ASSERT(touched(surface, k, k));

        makeSurface(surface, 32, 32);
        dc.setLineStyle(cSkinDC::LINE_DOT);
        dc.line(0, 0, 11, 0);                      // 0-2 on, 3-5 off, 6-8 on, 9-11 off
        for (int32 x = 0; x < 12; x++)
            TESTS_ASSERT_EQUAL(touched(surface, x, 0), (x <= 2) || ((x >= 6) && (x <= 8)));

        makeSurface(surface, 32, 32);
        dc.setLineStyle(cSkinDC::LINE_DASH);
        dc.line(0, 0, 29, 0);                      // 0-17 on, 18-23 off, 24-29 on
        for (int32 x = 0; x < 30; x++)
            TESTS_ASSERT_EQUAL(touched(surface, x, 0), (x < 18) || (x >= 24));

        makeSurface(surface, 32, 32);
        dc.setLineStyle(cSkinDC::LINE_NULL);
        dc.line(0, 0, 9, 9);
        TESTS_ASSERT_EQUAL(countTouched(surface), 0);
    }

    void test_drawRect()
    {
        cRasterSurface surface;
        makeSurface(surface, 10, 8);
        cSkinDC dc(surface);
        dc.setForegroundColor(0x00FF00);
        dc.setLineWidth(1);
        dc.drawRect(cRasterRect(1, 1, 7, 6));
        TESTS_ASSERT_EQUAL(countTouched(surface), 18);
        TESTS_ASSERT(!touched(surface, 3, 3));

        makeSurface(surface, 10, 8);
        cSkinDC wide(surface);
        wide.setForegroundColor(0x00FF00);
        wide.setLineWidth(2);
        wide.drawRect(cRasterRect(1, 1, 7, 6));
        TESTS_ASSERT_EQUAL(countTouched(surface), 28);
        TESTS_ASSERT(!touched(surface, 3, 3));
    }

    void test_text()
    {
        cRasterSurface surface;
        makeSurface(surface, 120, 40);
        cSkinDC dc(surface);
        const char16 text[] = { 'A', 'b' };

        // No font: nothing is drawn and nothing is measured
        int32 width = 99, height = 99;
        dc.getTextExtent(text, 2, width, height);
        TESTS_ASSERT_EQUAL(width, (int32)0);
        TESTS_ASSERT_EQUAL(height, (int32)0);
        TESTS_ASSERT_EQUAL(dc.textOut(0, 0, text, 2), (int32)0);
        TESTS_ASSERT_EQUAL(countTouched(surface), 0);

        cFontCatalog catalog;
        catalog.addBuiltin();
        cSmartPtr<cRasterFont> font = catalog.createFont(cFontLogFont());
        dc.setFont(font);
        dc.setTextColor(0x000000);
        TESTS_ASSERT_EQUAL(dc.getTextHeight(), font->getMetrics().tmHeight);

        dc.getTextExtent(text, 2, width, height);
        TESTS_ASSERT(width > 0);
        TESTS_ASSERT_EQUAL(height, font->getMetrics().tmHeight);

        cRasterRect rect(0, 0, 100, 30);
        int32 drawnHeight = dc.drawText(text, 2, rect, RASTER_DT_SINGLELINE | RASTER_DT_CALCRECT);
        TESTS_ASSERT_EQUAL(drawnHeight, font->getMetrics().tmHeight);
        TESTS_ASSERT_EQUAL(rect.width(), width);
        TESTS_ASSERT_EQUAL(countTouched(surface), 0);

        TESTS_ASSERT_EQUAL(dc.textOut(0, 0, text, 2), width);
        TESTS_ASSERT(countTouched(surface) > 0);
    }

    virtual void test()
    {
        test_defaults();
        test_runs();
        test_origin_and_clip();
        test_color_565();
        test_lines();
        test_drawRect();
        test_text();
    }

    virtual cString getName() { return __FILE__; }
};

cTestSkinDC g_globalTestSkinDC;
