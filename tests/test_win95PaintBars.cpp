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
#include "Vision/font/fontCatalog.h"
#include "GWS/skinDC.h"
#include "GWS/Win95Style/win95Paint.h"
#include "tests.h"

/*
 * test_win95PaintBars.cpp
 *
 * The Win95 scroll bar, combo arrow and size
 * grip contracts, pixel for pixel where the design gives them. The canvas starts as FF00FF so that an untouched pixel is visible.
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

cMotifScrollInfo vertical(int32 pos)
{
    cMotifScrollInfo info;
    info.vertical = true;
    info.minPos = 0;
    info.maxPos = 99;
    info.page = 10;
    info.pos = pos;
    return info;
}

bool isRect(const cRasterRect& a, int32 l, int32 t, int32 r, int32 b)
{
    return a.left == l && a.top == t && a.right == r && a.bottom == b;
}

} // namespace

class cTestWin95PaintBars : public cTestObject
{
public:
    void test_scrollLayout()
    {
        cWin95Painter p;
        cMotifScrollLayout l;
        p.layoutScrollBar(cRasterRect(0, 0, 16, 100), vertical(0), l);
        TESTS_ASSERT(isRect(l.lineLo, 0, 0, 16, 16));
        TESTS_ASSERT(isRect(l.lineHi, 0, 84, 16, 100));
        TESTS_ASSERT(isRect(l.track, 0, 16, 16, 84));
        TESTS_ASSERT(isRect(l.thumb, 0, 16, 16, 24));
        p.layoutScrollBar(cRasterRect(0, 0, 16, 100), vertical(45), l);
        TESTS_ASSERT(isRect(l.thumb, 0, 46, 16, 54));
        p.layoutScrollBar(cRasterRect(0, 0, 16, 100), vertical(90), l);
        TESTS_ASSERT(isRect(l.thumb, 0, 76, 16, 84));
        TESTS_ASSERT_EQUAL(p.scrollPosFromThumb(cRasterRect(0, 0, 16, 100), vertical(0), 46), 45);
    }

    void test_scrollPaint()
    {
        cWin95Painter p;
        cRasterSurface s;
        canvas(s, 16, 100, MARK);
        cSkinDC dc(s);
        p.paintScrollBar(dc, cRasterRect(0, 0, 16, 100), vertical(0));
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 15, 15), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 14, 14), SHADOW);
        // the UP arrow: apex (8,6), rows 7..9 of widths 3, 5, 7
        TESTS_ASSERT_EQUAL(rgbAt(s, 8, 6), DKSHADOW);
        for (int32 x = 7; x <= 9; x++) TESTS_ASSERT_EQUAL(rgbAt(s, x, 7), DKSHADOW);
        for (int32 x = 6; x <= 10; x++) TESTS_ASSERT_EQUAL(rgbAt(s, x, 8), DKSHADOW);
        for (int32 x = 5; x <= 11; x++) TESTS_ASSERT_EQUAL(rgbAt(s, x, 9), DKSHADOW);
        // the track (checker) and the thumb
        TESTS_ASSERT_EQUAL(rgbAt(s, 5, 31), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 6, 31), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 16), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 17), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 15, 23), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 8, 20), FACE);
    }

    void test_scrollPressed()
    {
        cWin95Painter p;
        cRasterSurface s;
        cMotifScrollInfo info = vertical(0);
        info.pressed = MOTIF_SB_LINELO;
        canvas(s, 16, 100, MARK);
        cSkinDC dc(s);
        p.paintScrollBar(dc, cRasterRect(0, 0, 16, 100), info);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 15, 15), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 9, 7), DKSHADOW);
        // the page part below the thumb, pressed: inverted (5,31) and (6,31)
        info = vertical(0);
        info.pressed = MOTIF_SB_PAGEHI;
        canvas(s, 16, 100, MARK);
        cSkinDC dc2(s);
        p.paintScrollBar(dc2, cRasterRect(0, 0, 16, 100), info);
        TESTS_ASSERT_EQUAL(rgbAt(s, 5, 31), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 6, 31), (uint32)0x003F3F3F);
    }

    void test_scrollSolidTrough()
    {
        cWin95Painter p;
        p.palette().setSysColor(0, 0x00FF00);
        cRasterSurface s;
        canvas(s, 16, 100, MARK);
        cSkinDC dc(s);
        p.paintScrollBar(dc, cRasterRect(0, 0, 16, 100), vertical(0));
        TESTS_ASSERT_EQUAL(rgbAt(s, 5, 31), (uint32)0x0000FF00);
        TESTS_ASSERT_EQUAL(rgbAt(s, 6, 31), (uint32)0x0000FF00);
    }

    void test_scrollDisabled()
    {
        cWin95Painter p;
        cRasterSurface s;
        cMotifScrollInfo info = vertical(0);
        info.disabled = true;
        canvas(s, 16, 100, MARK);
        cSkinDC dc(s);
        p.paintScrollBar(dc, cRasterRect(0, 0, 16, 100), info);
        // no thumb: the track runs through (8,20)
        TESTS_ASSERT_EQUAL(rgbAt(s, 8, 20), HILIGHT);
        // the etched arrow: only highlight and shadow pixels
        for (int32 y = 0; y < 16; y++)
            for (int32 x = 0; x < 16; x++)
            {
                uint32 c = rgbAt(s, x, y);
                if (x >= 5 && x <= 11 && y >= 5 && y <= 10)
                    TESTS_ASSERT(c == HILIGHT || c == SHADOW || c == FACE || c == DKSHADOW);
            }
        TESTS_ASSERT_EQUAL(rgbAt(s, 8, 6), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 9, 10), HILIGHT);   // the etched highlight shows below the shadow arrow
    }

    void test_combo()
    {
        cWin95Painter p;
        cRasterSurface s;
        canvas(s, 16, 18, MARK);
        cSkinDC dc(s);
        p.paintComboArrow(dc, cRasterRect(0, 0, 16, 18), 0);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 15, 17), DKSHADOW);
        for (int32 x = 5; x <= 11; x++) TESTS_ASSERT_EQUAL(rgbAt(s, x, 7), DKSHADOW);
        for (int32 x = 6; x <= 10; x++) TESTS_ASSERT_EQUAL(rgbAt(s, x, 8), DKSHADOW);
        for (int32 x = 7; x <= 9; x++) TESTS_ASSERT_EQUAL(rgbAt(s, x, 9), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 8, 10), DKSHADOW);
        // dropped
        canvas(s, 16, 18, MARK);
        cSkinDC dc2(s);
        p.paintComboArrow(dc2, cRasterRect(0, 0, 16, 18), MOTIF_ST_PRESSED);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), SHADOW);
        for (int32 x = 6; x <= 12; x++) TESTS_ASSERT_EQUAL(rgbAt(s, x, 8), DKSHADOW);
    }

    void test_grip()
    {
        cWin95Painter p;
        cRasterSurface s;
        canvas(s, 15, 15, MARK);
        cSkinDC dc(s);
        p.paintSizeGrip(dc, cRasterRect(0, 0, 15, 15));
        int32 shadow = 0, highlight = 0, face = 0;
        for (int32 y = 0; y < 15; y++)
            for (int32 x = 0; x < 15; x++)
            {
                uint32 c = rgbAt(s, x, y);
                if (c == SHADOW) shadow++;
                else if (c == HILIGHT) highlight++;
                else if (c == FACE) face++;
            }
        TESTS_ASSERT_EQUAL(shadow, 39);
        TESTS_ASSERT_EQUAL(highlight, 24);
        TESTS_ASSERT_EQUAL(shadow + highlight + face, 225);
        // row 14: F S S H F S S H F S S H F F F (x = 0..14 reversed: 14 F, 13 S, 12 S, 11 H, ...)
        const uint32 row[15] = { FACE, FACE, FACE, HILIGHT, SHADOW, SHADOW, FACE, HILIGHT,
                                 SHADOW, SHADOW, FACE, HILIGHT, SHADOW, SHADOW, FACE };
        for (int32 x = 0; x < 15; x++)
            TESTS_ASSERT_EQUAL(rgbAt(s, x, 14), row[x]);
    }

    void test_captionLayout()
    {
        cWin95Painter p;
        cMotifCaption info;
        cMotifCaptionLayout l;
        p.layoutCaption(cRasterRect(0, 0, 200, 19), info, l);
        TESTS_ASSERT(isRect(l.sysMenu, 2, 1, 18, 17));
        TESTS_ASSERT(isRect(l.close, 182, 2, 198, 16));
        TESTS_ASSERT(isRect(l.maximize, 164, 2, 180, 16));
        TESTS_ASSERT(isRect(l.minimize, 148, 2, 164, 16));
        TESTS_ASSERT(isRect(l.title, 20, 0, 146, 18));
        cMotifCaption smallCap;
        smallCap.smallCaption = true;
        smallCap.hasSysMenu = false;
        smallCap.hasMinimize = false;
        smallCap.hasMaximize = false;
        p.layoutCaption(cRasterRect(0, 0, 200, 16), smallCap, l);
        TESTS_ASSERT(isRect(l.close, 187, 2, 198, 13));
        TESTS_ASSERT(isRect(l.title, 2, 0, 185, 15));
    }

    void test_captionPaint()
    {
        cWin95Painter p;
        cRasterSurface s;
        cMotifCaption info;
        canvas(s, 200, 19, MARK);
        cSkinDC dc(s);
        p.paintCaption(dc, cRasterRect(0, 0, 200, 19), info);
        TESTS_ASSERT_EQUAL(rgbAt(s, 60, 9), (uint32)0x00000080);
        TESTS_ASSERT_EQUAL(rgbAt(s, 60, 18), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), (uint32)0x00000080);
        // close: raised bevel, the X glyph at (186,5), (193,5), (189,8), (190,8), (186,11), (193,11)
        TESTS_ASSERT_EQUAL(rgbAt(s, 182, 2), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 183, 3), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 197, 15), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 196, 14), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 186, 5), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 193, 5), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 189, 8), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 190, 8), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 186, 11), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 193, 11), DKSHADOW);
        // maximize: frame rows 4 and 5 over 167..175, the corner (167,8); minimize: rows 11 and 12
        TESTS_ASSERT_EQUAL(rgbAt(s, 167, 4), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 175, 5), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 167, 8), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 170, 7), FACE);
        for (int32 x = 152; x <= 157; x++)
        {
            TESTS_ASSERT_EQUAL(rgbAt(s, x, 11), DKSHADOW);
            TESTS_ASSERT_EQUAL(rgbAt(s, x, 12), DKSHADOW);
        }
        // the system box fallback: ring, window and the navy stripe
        TESTS_ASSERT_EQUAL(rgbAt(s, 3, 3), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 8, 4), (uint32)0x00000080);
        TESTS_ASSERT_EQUAL(rgbAt(s, 8, 8), HILIGHT);
    }

    void test_captionStates()
    {
        cWin95Painter p;
        cRasterSurface s;
        cMotifCaption info;
        info.active = false;
        canvas(s, 200, 19, MARK);
        cSkinDC dc(s);
        p.paintCaption(dc, cRasterRect(0, 0, 200, 19), info);
        TESTS_ASSERT_EQUAL(rgbAt(s, 60, 9), SHADOW);
        // pressed close: a sunken bevel and the glyph shifted by one
        cMotifCaption pressed;
        pressed.pressed = MOTIF_CAP_CLOSE;
        canvas(s, 200, 19, MARK);
        cSkinDC dc2(s);
        p.paintCaption(dc2, cRasterRect(0, 0, 200, 19), pressed);
        TESTS_ASSERT_EQUAL(rgbAt(s, 182, 2), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 183, 3), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 187, 6), DKSHADOW);
        // disabled minimize: etched glyph, no black pixel in the minimize cell
        cMotifCaption dis;
        dis.disabledMinimize = true;
        canvas(s, 200, 19, MARK);
        cSkinDC dc3(s);
        p.paintCaption(dc3, cRasterRect(0, 0, 200, 19), dis);
        TESTS_ASSERT_EQUAL(rgbAt(s, 152, 11), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 158, 13), HILIGHT);   // the etched highlight, one pixel down and right
        // inside the bevel only (the bevel's outer ring is black by design)
        for (int32 y = 8; y < 14; y++)
            for (int32 x = 150; x < 161; x++)
                TESTS_ASSERT(rgbAt(s, x, y) != DKSHADOW);
    }

    void test_menu()
    {
        cWin95Painter p;
        cRasterSurface s;
        // the menu bar: MENU, and the rule row in FACE
        canvas(s, 100, 19, MARK);
        cSkinDC dc(s);
        p.paintMenuBar(dc, cRasterRect(0, 0, 100, 19));
        TESTS_ASSERT_EQUAL(rgbAt(s, 50, 10), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 50, 18), FACE);
        p.palette().setSysColor(15, 0x00112233);
        canvas(s, 100, 19, MARK);
        cSkinDC dc2(s);
        p.paintMenuBar(dc2, cRasterRect(0, 0, 100, 19));
        TESTS_ASSERT_EQUAL(rgbAt(s, 50, 18), (uint32)0x00112233);
        TESTS_ASSERT_EQUAL(rgbAt(s, 50, 10), FACE);
        p.palette().setSysColor(15, FACE);
        // a bar item, hot: the navy box and the text in the highlight text colour
        cMotifMenuItem bar;
        bar.inBar = true;
        bar.state = MOTIF_ST_HOT;
        canvas(s, 100, 19, MARK);
        cSkinDC dc3(s);
        p.paintMenuBar(dc3, cRasterRect(0, 0, 100, 19));
        p.paintMenuItem(dc3, cRasterRect(10, 0, 40, 19), bar);
        TESTS_ASSERT_EQUAL(rgbAt(s, 20, 5), (uint32)0x00000080);
        TESTS_ASSERT_EQUAL(rgbAt(s, 20, 18), FACE);
        // the popup border: the outer ring in MENU, the raised bevel inside, the dark edge at the far corner
        canvas(s, 100, 60, MARK);
        cSkinDC dc4(s);
        p.paintMenuPopup(dc4, cRasterRect(0, 0, 100, 60));
        TESTS_ASSERT_EQUAL(rgbAt(s, 0, 0), FACE);
        TESTS_ASSERT_EQUAL(rgbAt(s, 1, 1), HILIGHT);
        TESTS_ASSERT_EQUAL(rgbAt(s, 99, 59), DKSHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 98, 58), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 2, 2), FACE);
        // a hot popup item: a navy box
        cMotifMenuItem hot;
        hot.state = MOTIF_ST_HOT;
        canvas(s, 100, 60, MARK);
        cSkinDC dc5(s);
        p.paintMenuItem(dc5, cRasterRect(3, 3, 97, 21), hot);
        TESTS_ASSERT_EQUAL(rgbAt(s, 50, 12), (uint32)0x00000080);
        // a checked item: the 7x7 tick at (8,8) in the text colour
        cMotifMenuItem checked;
        checked.state = MOTIF_ST_CHECKED;
        canvas(s, 100, 60, MARK);
        cSkinDC dc6(s);
        p.paintMenuItem(dc6, cRasterRect(3, 3, 97, 21), checked);
        const int32 tick[6][2] = { {8, 10}, {8, 11}, {8, 12}, {14, 8}, {14, 9}, {14, 10} };
        for (int32 i = 0; i < 6; i++)
            TESTS_ASSERT_EQUAL(rgbAt(s, tick[i][0], tick[i][1]), DKSHADOW);
        // the separator of a popup: a shadow row then a highlight row, in the middle of the 8 rows
        canvas(s, 100, 8, MARK);
        cSkinDC dc7(s);
        p.paintSeparator(dc7, cRasterRect(0, 0, 100, 8), false);
        TESTS_ASSERT_EQUAL(rgbAt(s, 50, 3), SHADOW);
        TESTS_ASSERT_EQUAL(rgbAt(s, 50, 4), HILIGHT);
    }

    // The label of a popup item honours the '&' mnemonic marker: "&A" is the glyph of "A" with an underline (one row
    // differs).
    void test_menuMnemonic()
    {
        cWin95Painter p;
        const char16 marked[] = { '&', 'A' };
        const char16 plain[] = { 'A' };
        cFontCatalog catalog;
        catalog.addBuiltin();
        cSmartPtr<cRasterFont> font = catalog.createFont(cFontLogFont());
        cRasterSurface a, b;
        cMotifMenuItem item;
        item.text = plain;
        item.textCount = 1;
        canvas(a, 100, 20, MARK);
        cSkinDC dca(a);
        dca.setFont(font);
        p.paintMenuItem(dca, cRasterRect(0, 0, 100, 20), item);
        item.text = marked;
        item.textCount = 2;
        canvas(b, 100, 20, MARK);
        cSkinDC dcb(b);
        dcb.setFont(font);
        p.paintMenuItem(dcb, cRasterRect(0, 0, 100, 20), item);
        int32 diffRow = -1;
        uint32 diffs = 0;
        for (int32 y = 0; y < 20; y++)
            for (int32 x = 0; x < 100; x++)
            {
                if (rgbAt(b, x, y) == rgbAt(a, x, y)) continue;
                diffs++;
                if (diffRow < 0) diffRow = y;
                TESTS_ASSERT_EQUAL(y, diffRow);
            }
        TESTS_ASSERT(diffs > 0);
    }

    // MOTIF_ST_HIDEPREFIX removes the '&' and draws no underline: "&A" renders as "A", in the bar and in a popup,
    // enabled and disabled.
    void test_menuHidePrefix()
    {
        cWin95Painter p;
        const char16 marked[] = { '&', 'A' };
        const char16 plain[] = { 'A' };
        cFontCatalog catalog;
        catalog.addBuiltin();
        cSmartPtr<cRasterFont> font = catalog.createFont(cFontLogFont());
        for (uint32 variant = 0; variant < 4; variant++)
        {
            cRasterSurface a, b;
            cMotifMenuItem item;
            item.inBar = ((variant & 1) != 0);
            item.state = MOTIF_ST_HIDEPREFIX | (((variant & 2) != 0) ? MOTIF_ST_DISABLED : 0);
            item.text = plain;
            item.textCount = 1;
            canvas(a, 100, 20, MARK);
            cSkinDC dca(a);
            dca.setFont(font);
            p.paintMenuItem(dca, cRasterRect(0, 0, 100, 20), item);
            item.text = marked;
            item.textCount = 2;
            canvas(b, 100, 20, MARK);
            cSkinDC dcb(b);
            dcb.setFont(font);
            p.paintMenuItem(dcb, cRasterRect(0, 0, 100, 20), item);
            uint32 diffs = 0;
            for (int32 y = 0; y < 20; y++)
                for (int32 x = 0; x < 100; x++)
                    if (rgbAt(b, x, y) != rgbAt(a, x, y))
                        diffs++;
            TESTS_ASSERT_EQUAL(diffs, (uint32)0);
        }
    }

    virtual void test()
    {
        test_scrollLayout();
        test_scrollPaint();
        test_scrollPressed();
        test_scrollSolidTrough();
        test_scrollDisabled();
        test_combo();
        test_grip();
        test_captionLayout();
        test_captionPaint();
        test_captionStates();
        test_menu();
        test_menuMnemonic();
        test_menuHidePrefix();
    }
    virtual cString getName() { return __FILE__; }
};

cTestWin95PaintBars g_globalTestWin95PaintBars;
