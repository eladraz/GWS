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
 * test_motifPaintBasic.cpp
 *
 * The basic Motif painters (bevel, frame, arrow, focus rectangle, separator,
 * label, glyph) with hand-checked pixels on image surfaces.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/utf16.h"
#include "Vision/font/fontCatalog.h"
#include "GWS/skinDC.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "tests.h"

namespace {

const uint32 MAGENTA = 0x00FF00FF;   // untouched pixels
const uint32 TS = 0x00DADADA;        // default palette top shadow
const uint32 BS = 0x00818181;        // default palette bottom shadow
const uint32 BASE = 0x00C0C0C0;
const uint32 SEL = 0x00A4A4A4;
const uint32 FG = 0x00000000;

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

bool touched(const cRasterSurface& surface, int32 x, int32 y)
{
    return rgbAt(surface, x, y) != MAGENTA;
}

int32 countTouched(const cRasterSurface& surface)
{
    int32 count = 0;
    for (int32 y = 0; y < (int32)surface.getHeight(); y++)
        for (int32 x = 0; x < (int32)surface.getWidth(); x++)
            if (touched(surface, x, y))
                count++;
    return count;
}

// A picture row: 'T' = top shadow, 'B' = bottom shadow, '.' = untouched, 'F' = foreground.
void expectPicture(const cRasterSurface& surface, const char* const rows[], int32 height,
                   bool swapShadows)
{
    for (int32 y = 0; y < height; y++)
    {
        const char* row = rows[y];
        for (int32 x = 0; row[x] != 0; x++)
        {
            char c = row[x];
            uint32 want = MAGENTA;
            if (c == 'T') want = swapShadows ? BS : TS;
            if (c == 'B') want = swapShadows ? TS : BS;
            if (c == 'F') want = FG;
            if (c == 'S') want = SEL;
            if (c == 'b') want = BASE;
            TESTS_ASSERT_EQUAL(rgbAt(surface, x, y), want);
        }
    }
}

} // namespace

class cTestMotifPaintBasic : public cTestObject
{
public:
    void test_bevel()
    {
        cRasterSurface surface;
        makeSurface(surface, 40, 30);
        cSkinDC dc(surface);
        cMotifPainter painter;

        painter.paintBevel(dc, cRasterRect(0, 0, 8, 6), 2, true);
        const char* const raised[] = {
            "TTTTTTTB", "TTTTTTBB", "TT....BB", "TT....BB", "TBBBBBBB", "BBBBBBBB" };
        expectPicture(surface, raised, 6, false);
        TESTS_ASSERT_EQUAL(countTouched(surface), 48 - 8);

        makeSurface(surface, 40, 30);
        painter.paintBevel(dc, cRasterRect(0, 0, 8, 6), 2, false);
        expectPicture(surface, raised, 6, true);

        // Three rings on a 3x3: ring 1 is one pixel, then the bevel stops without a crash
        makeSurface(surface, 40, 30);
        painter.paintBevel(dc, cRasterRect(0, 0, 3, 3), 3, true);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), BS);
    }

    void test_frames()
    {
        cRasterSurface surface;
        cMotifPainter painter;

        makeSurface(surface, 40, 30);
        cSkinDC dc(surface);
        painter.paintFrame3D(dc, cRasterRect(0, 0, 6, 6), MOTIF_FRAME_SUNKEN, 2, false);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 5, 5), TS);

        makeSurface(surface, 40, 30);
        cSkinDC etched(surface);
        cRasterRect inner = painter.paintFrame3D(etched, cRasterRect(0, 0, 10, 10),
                                                 MOTIF_FRAME_ETCHED_IN, 2, false);
        TESTS_ASSERT(inner == cRasterRect(2, 2, 8, 8));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 9, 0), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 9), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 1), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 8), BS);

        makeSurface(surface, 40, 30);
        cSkinDC window(surface);
        inner = painter.paintFrame3D(window, cRasterRect(0, 0, 12, 12), MOTIF_FRAME_WINDOW, 4, false);
        TESTS_ASSERT(inner == cRasterRect(4, 4, 8, 8));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 11, 11), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), BASE);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 3), BASE);
        TESTS_ASSERT(!touched(surface, 4, 4));

        makeSurface(surface, 40, 30);
        cSkinDC black(surface);
        inner = painter.paintFrame3D(black, cRasterRect(0, 0, 6, 6), MOTIF_FRAME_BLACK, 1, false);
        TESTS_ASSERT(inner == cRasterRect(1, 1, 5, 5));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 5, 0), FG);
        TESTS_ASSERT(!touched(surface, 1, 1));

        makeSurface(surface, 40, 30);
        cSkinDC filled(surface);
        painter.paintFrame3D(filled, cRasterRect(0, 0, 10, 10), MOTIF_FRAME_SUNKEN, 1, true);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 5, 5), BASE);
    }

    void test_arrows()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        cRasterRect rect(0, 0, 16, 16);

        makeSurface(surface, 16, 16);
        cSkinDC dc(surface);
        painter.paintArrow(dc, rect, MOTIF_ARROW_DOWN, 4, FG);
        TESTS_ASSERT_EQUAL(countTouched(surface), 16);
        for (int32 x = 5; x <= 11; x++) TESTS_ASSERT(touched(surface, x, 6));
        for (int32 x = 6; x <= 10; x++) TESTS_ASSERT(touched(surface, x, 7));
        for (int32 x = 7; x <= 9; x++) TESTS_ASSERT(touched(surface, x, 8));
        TESTS_ASSERT(touched(surface, 8, 9));

        makeSurface(surface, 16, 16);
        cSkinDC up(surface);
        painter.paintArrow(up, rect, MOTIF_ARROW_UP, 4, FG);
        TESTS_ASSERT_EQUAL(countTouched(surface), 16);
        TESTS_ASSERT(touched(surface, 8, 6));
        for (int32 x = 7; x <= 9; x++) TESTS_ASSERT(touched(surface, x, 7));
        for (int32 x = 6; x <= 10; x++) TESTS_ASSERT(touched(surface, x, 8));
        for (int32 x = 5; x <= 11; x++) TESTS_ASSERT(touched(surface, x, 9));

        makeSurface(surface, 16, 16);
        cSkinDC right(surface);
        painter.paintArrow(right, rect, MOTIF_ARROW_RIGHT, 4, FG);
        TESTS_ASSERT_EQUAL(countTouched(surface), 16);
        for (int32 y = 5; y <= 11; y++) TESTS_ASSERT(touched(surface, 6, y));
        for (int32 y = 6; y <= 10; y++) TESTS_ASSERT(touched(surface, 7, y));
        for (int32 y = 7; y <= 9; y++) TESTS_ASSERT(touched(surface, 8, y));
        TESTS_ASSERT(touched(surface, 9, 8));

        makeSurface(surface, 16, 16);
        cSkinDC left(surface);
        painter.paintArrow(left, rect, MOTIF_ARROW_LEFT, 4, FG);
        TESTS_ASSERT_EQUAL(countTouched(surface), 16);
        TESTS_ASSERT(touched(surface, 6, 8));
        for (int32 y = 7; y <= 9; y++) TESTS_ASSERT(touched(surface, 7, y));
        for (int32 y = 6; y <= 10; y++) TESTS_ASSERT(touched(surface, 8, y));
        for (int32 y = 5; y <= 11; y++) TESTS_ASSERT(touched(surface, 9, y));
    }

    void test_focusRect()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 40, 30);
        cSkinDC dc(surface);
        painter.paintFocusRect(dc, cRasterRect(1, 1, 6, 4), 0);
        TESTS_ASSERT_EQUAL(countTouched(surface), 6);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 1), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 5, 1), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 3), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 3), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 5, 3), FG);

        // Origin parity: logical (2,1) is drawn instead of (1,1)
        makeSurface(surface, 40, 30);
        cSkinDC shifted(surface);
        shifted.setOrigin(1, 0);
        painter.paintFocusRect(shifted, cRasterRect(1, 1, 6, 4), 0);
        TESTS_ASSERT(!touched(surface, 2, 1));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 1), FG);

        // XOR: twice restores the surface; once on white gives black
        makeSurface(surface, 40, 30);
        surface.fillAll(surface.pixelFromRGB(0xFF, 0xFF, 0xFF));
        cSkinDC xorDc(surface);
        painter.paintFocusRect(xorDc, cRasterRect(1, 1, 6, 4), MOTIF_ST_XOR);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), FG);
        painter.paintFocusRect(xorDc, cRasterRect(1, 1, 6, 4), MOTIF_ST_XOR);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), (uint32)0x00FFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 1), (uint32)0x00FFFFFF);
    }

    void test_separators()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 10, 8);
        cSkinDC dc(surface);
        painter.paintSeparator(dc, cRasterRect(0, 0, 10, 6), false);
        for (int32 x = 0; x < 10; x++)
        {
            TESTS_ASSERT_EQUAL(rgbAt(surface, x, 2), BS);
            TESTS_ASSERT_EQUAL(rgbAt(surface, x, 3), TS);
        }
        TESTS_ASSERT(!touched(surface, 0, 4));

        makeSurface(surface, 10, 12);
        cSkinDC vdc(surface);
        painter.paintSeparator(vdc, cRasterRect(0, 0, 6, 10), true);
        for (int32 y = 0; y < 10; y++)
        {
            TESTS_ASSERT_EQUAL(rgbAt(surface, 2, y), BS);
            TESTS_ASSERT_EQUAL(rgbAt(surface, 3, y), TS);
        }
        TESTS_ASSERT(!touched(surface, 4, 0));
    }

    // Renders a label into a fresh surface; returns nothing, the caller reads the surface
    void renderLabel(cRasterSurface& surface, uint32 state, const char16* text, uint32 count,
                     const cSmartPtr<cRasterFont>& font)
    {
        makeSurface(surface, 40, 20);
        cSkinDC dc(surface);
        dc.setFont(font);
        cMotifPainter painter;
        painter.paintLabel(dc, cRasterRect(0, 0, 20, 14), state, text, count,
                           RASTER_DT_LEFT | RASTER_DT_TOP | RASTER_DT_SINGLELINE);
    }

    void test_label()
    {
        cFontCatalog catalog;
        catalog.addBuiltin();
        cSmartPtr<cRasterFont> font = catalog.createFont(cFontLogFont());
        const char16 a[] = { 'A' };
        const char16 ampA[] = { '&', 'A' };

        cRasterSurface normal;
        renderLabel(normal, 0, a, 1, font);
        cRasterSurface disabled;
        renderLabel(disabled, MOTIF_ST_DISABLED, a, 1, font);

        // bs pixels are exactly the glyph pixels; ts pixels are the glyph shifted by (+1,+1)
        for (int32 y = 0; y < 20; y++)
        {
            for (int32 x = 0; x < 40; x++)
            {
                bool glyph = touched(normal, x, y);
                bool shadowed = (x > 0) && (y > 0) && touched(normal, x - 1, y - 1);
                TESTS_ASSERT_EQUAL(rgbAt(disabled, x, y) == BS, glyph);
                TESTS_ASSERT_EQUAL(rgbAt(disabled, x, y) == TS, !glyph && shadowed);
            }
        }
        TESTS_ASSERT(countTouched(normal) > 0);

        // HIDEPREFIX: "&A" renders as "A"; without it the underline adds pixels
        cRasterSurface hidden;
        renderLabel(hidden, MOTIF_ST_HIDEPREFIX, ampA, 2, font);
        for (int32 y = 0; y < 20; y++)
            for (int32 x = 0; x < 40; x++)
                TESTS_ASSERT_EQUAL(rgbAt(hidden, x, y), rgbAt(normal, x, y));
        cRasterSurface underlined;
        renderLabel(underlined, 0, ampA, 2, font);
        TESTS_ASSERT(countTouched(underlined) > countTouched(normal));
    }

    void test_glyph()
    {
        cMotifPainter painter;
        cRasterSurface strip;
        strip.createOwned(4, 4, cRasterFormat::makeBgrx32(), false, 4);
        strip.fillAll(strip.pixelFromRGB(0xFF, 0x00, 0xFF));
        strip.pokePixel(1, 1, strip.pixelFromRGB(0xFF, 0x00, 0x00));
        strip.pokePixel(2, 1, strip.pixelFromRGB(0x00, 0xFF, 0x00));

        cMotifGlyph glyph;
        glyph.image = &strip;
        glyph.cx = 4;
        glyph.index = 0;
        glyph.useKey = true;
        glyph.key = 0x00FF00FF;

        cRasterSurface target;
        makeSurface(target, 30, 30);
        cSkinDC dc(target);
        painter.paintGlyph(dc, 10, 10, glyph, false);
        TESTS_ASSERT_EQUAL(countTouched(target), 2);
        TESTS_ASSERT_EQUAL(rgbAt(target, 11, 11), (uint32)0x00FF0000);
        TESTS_ASSERT_EQUAL(rgbAt(target, 12, 11), (uint32)0x0000FF00);

        makeSurface(target, 30, 30);
        cSkinDC disabledDc(target);
        painter.paintGlyph(disabledDc, 10, 10, glyph, true);
        TESTS_ASSERT_EQUAL(countTouched(target), 4);
        TESTS_ASSERT_EQUAL(rgbAt(target, 11, 11), BS);
        TESTS_ASSERT_EQUAL(rgbAt(target, 12, 11), BS);
        TESTS_ASSERT_EQUAL(rgbAt(target, 12, 12), TS);
        TESTS_ASSERT_EQUAL(rgbAt(target, 13, 12), TS);

        // A 1 bpp mask (1 = transparent) gives the same opaque pixels
        cRasterSurface mask;
        mask.createOwned(4, 4, cRasterFormat::makePalette(1), false, 4);
        mask.fillAll(1);
        mask.pokePixel(1, 1, 0);
        mask.pokePixel(2, 1, 0);
        cMotifGlyph masked = glyph;
        masked.mask = &mask;
        masked.useKey = false;
        makeSurface(target, 30, 30);
        cSkinDC maskDc(target);
        painter.paintGlyph(maskDc, 10, 10, masked, false);
        TESTS_ASSERT_EQUAL(countTouched(target), 2);
        TESTS_ASSERT_EQUAL(rgbAt(target, 11, 11), (uint32)0x00FF0000);

        // An empty glyph draws nothing
        cMotifGlyph empty;
        makeSurface(target, 30, 30);
        cSkinDC emptyDc(target);
        painter.paintGlyph(emptyDc, 10, 10, empty, false);
        TESTS_ASSERT_EQUAL(countTouched(target), 0);
    }

    virtual void test()
    {
        test_bevel();
        test_frames();
        test_arrows();
        test_focusRect();
        test_separators();
        test_label();
        test_glyph();
    }

    virtual cString getName() { return __FILE__; }
};

cTestMotifPaintBasic g_globalTestMotifPaintBasic;
