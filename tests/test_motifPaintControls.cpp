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
 * test_motifPaintControls.cpp
 *
 * The Motif button painters (push, check, radio, group box, combo arrow,
 * status pane, size grip) with hand-checked pixels on image surfaces.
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

const uint32 MAGENTA = 0x00FF00FF;
const uint32 TS = 0x00DADADA;
const uint32 BS = 0x00818181;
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

bool touched(const cRasterSurface& surface, int32 x, int32 y) { return rgbAt(surface, x, y) != MAGENTA; }

int32 countColor(const cRasterSurface& surface, const cRasterRect& rect, uint32 rgb)
{
    int32 count = 0;
    for (int32 y = rect.top; y < rect.bottom; y++)
        for (int32 x = rect.left; x < rect.right; x++)
            if (rgbAt(surface, x, y) == rgb)
                count++;
    return count;
}

cSmartPtr<cRasterFont> builtinFont()
{
    cFontCatalog catalog;
    catalog.addBuiltin();
    return catalog.createFont(cFontLogFont());
}

const char16 kOK[] = { 'O', 'K' };
const char16 kAb[] = { 'A', 'b' };
const char16 kGrp[] = { 'G', 'r', 'p' };
const char16 kReady[] = { 'R', 'e', 'a', 'd', 'y' };

} // namespace

class cTestMotifPaintControls : public cTestObject
{
public:
    void test_pushButton()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 40, 20);
        cSkinDC dc(surface);
        painter.paintPushButton(dc, cRasterRect(0, 0, 40, 20), 0, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 38, 0), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 39, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 19), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 20, 10), BASE);

        makeSurface(surface, 40, 20);
        cSkinDC pressed(surface);
        painter.paintPushButton(pressed, cRasterRect(0, 0, 40, 20), MOTIF_ST_PRESSED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 39, 19), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 20, 10), SEL);

        makeSurface(surface, 40, 20);
        cSkinDC def(surface);
        painter.paintPushButton(def, cRasterRect(0, 0, 40, 20), MOTIF_ST_DEFAULT, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 39, 19), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 3), BASE);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 38, 18), BS);

        // Focus: inset 3 from the rectangle, pixel (3,3) drawn and (4,3) not
        makeSurface(surface, 40, 20);
        cSkinDC focus(surface);
        painter.paintPushButton(focus, cRasterRect(0, 0, 40, 20), MOTIF_ST_FOCUSED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 3), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 4, 3), BASE);

        // Disabled label: etched, never black
        cSmartPtr<cRasterFont> font = builtinFont();
        makeSurface(surface, 100, 40);
        cSkinDC disabled(surface);
        disabled.setFont(font);
        painter.paintPushButton(disabled, cRasterRect(0, 0, 40, 20), MOTIF_ST_DISABLED, kOK, 2);
        TESTS_ASSERT_EQUAL(countColor(surface, cRasterRect(0, 0, 100, 40), FG), 0);
        TESTS_ASSERT(countColor(surface, cRasterRect(2, 2, 38, 18), BS) > 0);

        // Centered label, and the pressed label moves by exactly (1,1)
        makeSurface(surface, 100, 40);
        cSkinDC label(surface);
        label.setFont(font);
        painter.paintPushButton(label, cRasterRect(0, 0, 40, 20), 0, kOK, 2);
        int32 minX = 1000, minY = 1000, maxX = -1, maxY = -1;
        for (int32 y = 0; y < 20; y++)
            for (int32 x = 0; x < 40; x++)
                if (rgbAt(surface, x, y) == FG)
                {
                    if (x < minX) minX = x;
                    if (x > maxX) maxX = x;
                    if (y < minY) minY = y;
                    if (y > maxY) maxY = y;
                }
        TESTS_ASSERT(maxX >= 0);
        int32 cx = (minX + maxX + 1) / 2, cy = (minY + maxY + 1) / 2;
        TESTS_ASSERT((cx >= 19) && (cx <= 21));
        // Horizontally the ink is centered within 1 pixel. Vertically DT_VCENTER centers the
        // text cell (tmHeight), so the ink lies inside that cell.
        int32 cellTop = 2 + (16 - font->getMetrics().tmHeight) / 2;
        TESTS_ASSERT((minY >= cellTop) && (maxY < cellTop + font->getMetrics().tmHeight));
        (void)cy;

        makeSurface(surface, 100, 40);
        cSkinDC moved(surface);
        moved.setFont(font);
        painter.paintPushButton(moved, cRasterRect(0, 0, 40, 20), MOTIF_ST_PRESSED, kOK, 2);
        int32 minX2 = 1000, minY2 = 1000;
        for (int32 y = 0; y < 20; y++)
            for (int32 x = 0; x < 40; x++)
                if (rgbAt(surface, x, y) == FG)
                {
                    if (x < minX2) minX2 = x;
                    if (y < minY2) minY2 = y;
                }
        TESTS_ASSERT_EQUAL(minX2, minX + 1);
        TESTS_ASSERT_EQUAL(minY2, minY + 1);
    }

    void test_check()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 100, 40);
        cSkinDC dc(surface);
        cRasterRect box(0, 0, 13, 13);

        painter.paintCheck(dc, box, 0, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 12), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 6), BASE);

        makeSurface(surface, 100, 40);
        cSkinDC checked(surface);
        painter.paintCheck(checked, box, MOTIF_ST_CHECKED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 12), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), SEL);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 5), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 6), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 9, 3), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 9, 4), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 6), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 4, 4), SEL);
        TESTS_ASSERT_EQUAL(countColor(surface, box, FG), 14);

        makeSurface(surface, 100, 40);
        cSkinDC indet(surface);
        painter.paintCheck(indet, box, MOTIF_ST_INDETERMINATE, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 5), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 9, 6), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 10, 5), SEL);
        TESTS_ASSERT_EQUAL(countColor(surface, box, FG), 0);

        makeSurface(surface, 100, 40);
        cSkinDC disabledChecked(surface);
        painter.paintCheck(disabledChecked, box, MOTIF_ST_CHECKED | MOTIF_ST_DISABLED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 5), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 6), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), BASE);
        TESTS_ASSERT_EQUAL(countColor(surface, box, SEL), 0);

        makeSurface(surface, 100, 40);
        cSkinDC pressed(surface);
        painter.paintCheck(pressed, box, MOTIF_ST_PRESSED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), SEL);
        TESTS_ASSERT_EQUAL(countColor(surface, box, FG), 0);

        makeSurface(surface, 100, 40);
        cSkinDC leftText(surface);
        painter.paintCheck(leftText, cRasterRect(0, 0, 40, 13), MOTIF_ST_LEFTTEXT, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 27, 0), TS);
        TESTS_ASSERT(!touched(surface, 0, 0));

        // Label to the right, starting at 13 + 6; the focus rectangle outlines the text box
        cSmartPtr<cRasterFont> font = builtinFont();
        makeSurface(surface, 100, 40);
        cSkinDC text(surface);
        text.setFont(font);
        cRasterRect full(0, 0, 100, 13);
        painter.paintCheck(text, full, 0, kAb, 2);
        for (int32 y = 0; y < 13; y++)
            for (int32 x = 13; x < 19; x++)
                TESTS_ASSERT(!touched(surface, x, y));
        TESTS_ASSERT(countColor(surface, full, FG) > 0);

        makeSurface(surface, 100, 40);
        cSkinDC focused(surface);
        focused.setFont(font);
        painter.paintCheck(focused, full, MOTIF_ST_FOCUSED, kAb, 2);
        int32 th = font->getMetrics().tmHeight;
        int32 ty = (13 - th) / 2;
        if (ty - 1 >= 0)
        {
            bool even = ((18 + ty - 1) & 1) == 0;
            TESTS_ASSERT_EQUAL(rgbAt(surface, 18, ty - 1) == FG, even);
        }
    }

    void test_radio()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        cRasterRect box(0, 0, 13, 13);

        makeSurface(surface, 13, 13);
        cSkinDC dc(surface);
        painter.paintRadio(dc, box, 0, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 0), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 6), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 12), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 6), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 6), BASE);
        TESTS_ASSERT(!touched(surface, 0, 0));
        TESTS_ASSERT_EQUAL(countColor(surface, box, MAGENTA), 84);

        makeSurface(surface, 13, 13);
        cSkinDC checked(surface);
        painter.paintRadio(checked, box, MOTIF_ST_CHECKED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 12), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 6), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 2), SEL);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 3), SEL);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 4), FG);
        TESTS_ASSERT_EQUAL(countColor(surface, box, FG), 13);
        TESTS_ASSERT_EQUAL(countColor(surface, box, SEL), 28);

        makeSurface(surface, 13, 13);
        cSkinDC disabled(surface);
        painter.paintRadio(disabled, box, MOTIF_ST_CHECKED | MOTIF_ST_DISABLED, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 6), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 2), BASE);
        TESTS_ASSERT_EQUAL(countColor(surface, box, SEL), 0);
    }

    void test_groupBox()
    {
        cMotifPainter painter;
        cSmartPtr<cRasterFont> font = builtinFont();
        cRasterSurface surface;
        makeSurface(surface, 60, 30);
        cSkinDC dc(surface);
        dc.setFont(font);
        cRasterRect box(0, 0, 60, 30);
        painter.paintGroupBox(dc, box, 0, kGrp, 3);

        int32 h = font->getMetrics().tmHeight;
        int32 tw = 0, th = 0;
        dc.getTextExtent(kGrp, 3, tw, th);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, h / 2), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, h / 2 + 1), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, h / 2 + 1), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 59, 29), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, h / 2 + 2), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 58, 28), BS);
        TESTS_ASSERT(!touched(surface, 30, 20));
        // The gap of the title: base or text only
        for (int32 y = 0; y < h; y++)
            for (int32 x = 6; x < 10 + tw; x++)
            {
                uint32 p = rgbAt(surface, x, y);
                TESTS_ASSERT((p == BASE) || (p == FG));
            }

        makeSurface(surface, 60, 30);
        cSkinDC plain(surface);
        painter.paintGroupBox(plain, box, 0, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), BS);

        // A title wider than the box is cut at the right edge: nothing outside the rect
        const char16 longTitle[] = { 'A', 'v', 'e', 'r', 'y', ' ', 'l', 'o', 'n', 'g', ' ', 't', 'i', 't', 'l', 'e' };
        makeSurface(surface, 100, 40);
        cSkinDC cut(surface);
        cut.setFont(font);
        painter.paintGroupBox(cut, cRasterRect(0, 0, 40, 30), 0, longTitle, 16);
        for (int32 y = 0; y < 40; y++)
            for (int32 x = 40; x < 100; x++)
                TESTS_ASSERT(!touched(surface, x, y));
    }

    void test_comboArrow()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 16, 18);
        cSkinDC dc(surface);
        painter.paintComboArrow(dc, cRasterRect(0, 0, 16, 18), 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), TS);
        for (int32 x = 5; x <= 11; x++) TESTS_ASSERT_EQUAL(rgbAt(surface, x, 7), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 10), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 12), BASE);

        makeSurface(surface, 16, 18);
        cSkinDC pressed(surface);
        painter.paintComboArrow(pressed, cRasterRect(0, 0, 16, 18), MOTIF_ST_PRESSED);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 12), SEL);
        for (int32 x = 6; x <= 12; x++) TESTS_ASSERT_EQUAL(rgbAt(surface, x, 8), FG);

        makeSurface(surface, 16, 18);
        cSkinDC disabled(surface);
        painter.paintComboArrow(disabled, cRasterRect(0, 0, 16, 18), MOTIF_ST_DISABLED);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 5, 7), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 8), TS);
        TESTS_ASSERT_EQUAL(countColor(surface, cRasterRect(0, 0, 16, 18), FG), 0);
    }

    void test_statusPane()
    {
        cMotifPainter painter;
        cSmartPtr<cRasterFont> font = builtinFont();
        cRasterSurface surface;
        makeSurface(surface, 80, 20);
        cSkinDC dc(surface);
        painter.paintStatusPane(dc, cRasterRect(0, 0, 80, 20), 0, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 79, 19), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), BASE);

        makeSurface(surface, 80, 20);
        cSkinDC popout(surface);
        painter.paintStatusPane(popout, cRasterRect(0, 0, 80, 20), MOTIF_ST_POPOUT, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), TS);

        makeSurface(surface, 80, 20);
        cSkinDC none(surface);
        painter.paintStatusPane(none, cRasterRect(0, 0, 80, 20), MOTIF_ST_NOBORDER, NULL, 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), BASE);

        makeSurface(surface, 80, 20);
        cSkinDC text(surface);
        text.setFont(font);
        painter.paintStatusPane(text, cRasterRect(0, 0, 80, 20), 0, kReady, 5);
        int32 minX = 1000;
        for (int32 y = 1; y < 19; y++)
            for (int32 x = 1; x < 79; x++)
                if ((rgbAt(surface, x, y) != BASE) && (x < minX))
                    minX = x;
        TESTS_ASSERT(minX >= 3);
        TESTS_ASSERT(minX < 79);
    }

    void test_sizeGrip()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 15, 15);
        cSkinDC dc(surface);
        painter.paintSizeGrip(dc, cRasterRect(0, 0, 15, 15));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 14, 14), BASE);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 14), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 11, 14), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 14, 12), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 14), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 14, 8), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 4, 14), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 14), BASE);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), BASE);
        TESTS_ASSERT_EQUAL(countColor(surface, cRasterRect(0, 0, 15, 15), BS), 21);
    }

    virtual void test()
    {
        test_pushButton();
        test_check();
        test_radio();
        test_groupBox();
        test_comboArrow();
        test_statusPane();
        test_sizeGrip();
    }

    virtual cString getName() { return __FILE__; }
};

cTestMotifPaintControls g_globalTestMotifPaintControls;
