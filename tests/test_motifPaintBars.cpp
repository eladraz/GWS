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
 * test_motifPaintBars.cpp
 *
 * The scroll bar (layout, hit test, thumb conversion, paint), the caption and
 * the menus.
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
const uint32 CAPTION_TEXT = 0x00FFFFFF;

const char16 kDoc[] = { 'D', 'o', 'c' };
const char16 kFile[] = { 'F', 'i', 'l', 'e' };
const char16 kSave[] = { 'S', 'a', 'v', 'e' };
const char16 kCtrlS[] = { 'C', 't', 'r', 'l', '+', 'S' };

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

cSmartPtr<cRasterFont> builtinFont()
{
    cFontCatalog catalog;
    catalog.addBuiltin();
    return catalog.createFont(cFontLogFont());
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

// The vertical scroll bar (16x100, range 0..99, page 10, position 0)
cMotifScrollInfo verticalInfo(int32 pos, int32 page)
{
    cMotifScrollInfo info;
    info.vertical = true;
    info.minPos = 0;
    info.maxPos = 99;
    info.page = page;
    info.pos = pos;
    return info;
}

cMotifScrollInfo horizontalInfo(int32 pos, int32 page)
{
    cMotifScrollInfo info = verticalInfo(pos, page);
    info.vertical = false;
    return info;
}

} // namespace

class cTestMotifPaintBars : public cTestObject
{
public:
    void test_scrollGeometry()
    {
        cMotifPainter painter;
        cMotifScrollLayout layout;
        cRasterRect bar(0, 0, 16, 100);

        painter.layoutScrollBar(bar, verticalInfo(0, 10), layout);
        TESTS_ASSERT(layout.lineLo == cRasterRect(0, 0, 16, 16));
        TESTS_ASSERT(layout.lineHi == cRasterRect(0, 84, 16, 100));
        TESTS_ASSERT(layout.track == cRasterRect(0, 16, 16, 84));
        TESTS_ASSERT(layout.thumb == cRasterRect(0, 16, 16, 28));
        TESTS_ASSERT(layout.pageLo.isEmpty());
        TESTS_ASSERT(layout.pageHi == cRasterRect(0, 28, 16, 84));

        painter.layoutScrollBar(bar, verticalInfo(45, 10), layout);
        TESTS_ASSERT(layout.thumb == cRasterRect(0, 44, 16, 56));
        painter.layoutScrollBar(bar, verticalInfo(90, 10), layout);
        TESTS_ASSERT(layout.thumb == cRasterRect(0, 72, 16, 84));

        // No page: a fixed thumb of scrollArrow pixels
        painter.layoutScrollBar(bar, verticalInfo(0, 0), layout);
        TESTS_ASSERT(layout.thumb == cRasterRect(0, 16, 16, 32));
        painter.layoutScrollBar(bar, verticalInfo(99, 0), layout);
        TESTS_ASSERT(layout.thumb == cRasterRect(0, 68, 16, 84));

        // Position conversion back to the position
        painter.layoutScrollBar(bar, verticalInfo(0, 10), layout);
        TESTS_ASSERT_EQUAL(painter.scrollPosFromThumb(bar, verticalInfo(0, 10), 44), (int32)45);
        TESTS_ASSERT_EQUAL(painter.scrollPosFromThumb(bar, verticalInfo(0, 10), 16), (int32)0);
        TESTS_ASSERT_EQUAL(painter.scrollPosFromThumb(bar, verticalInfo(0, 10), 72), (int32)90);
        TESTS_ASSERT_EQUAL(painter.scrollPosFromThumb(bar, verticalInfo(0, 10), 1000), (int32)90);
        TESTS_ASSERT_EQUAL(painter.scrollPosFromThumb(bar, verticalInfo(0, 10), -5), (int32)0);

        // Disabled, or the range fits the page: no thumb, the whole track is the page
        cMotifScrollInfo disabled = verticalInfo(0, 10);
        disabled.disabled = true;
        painter.layoutScrollBar(bar, disabled, layout);
        TESTS_ASSERT(layout.thumb.isEmpty());
        TESTS_ASSERT(layout.pageLo == layout.track);
        cMotifScrollInfo fits = verticalInfo(0, 100);
        painter.layoutScrollBar(bar, fits, layout);
        TESTS_ASSERT(layout.thumb.isEmpty());
        TESTS_ASSERT(layout.pageLo == layout.track);

        // Too short for two arrows: the arrows share the height, no track or thumb
        cRasterRect shortBar(0, 0, 16, 20);
        painter.layoutScrollBar(shortBar, verticalInfo(0, 10), layout);
        TESTS_ASSERT(layout.lineLo == cRasterRect(0, 0, 16, 10));
        TESTS_ASSERT(layout.lineHi == cRasterRect(0, 10, 16, 20));
        TESTS_ASSERT(layout.track.isEmpty());
        TESTS_ASSERT(layout.thumb.isEmpty());

        // Horizontal: the transposed numbers
        cRasterRect hbar(0, 0, 100, 16);
        painter.layoutScrollBar(hbar, horizontalInfo(0, 10), layout);
        TESTS_ASSERT(layout.lineLo == cRasterRect(0, 0, 16, 16));
        TESTS_ASSERT(layout.lineHi == cRasterRect(84, 0, 100, 16));
        TESTS_ASSERT(layout.track == cRasterRect(16, 0, 84, 16));
        TESTS_ASSERT(layout.thumb == cRasterRect(16, 0, 28, 16));
    }

    // Edge cases: huge ranges (no int32 overflow), an inverted range, page >= range
    void test_scrollHuge()
    {
        cMotifPainter painter;
        cRasterRect rect(0, 0, 16, 100);
        cMotifScrollLayout layout;
        cMotifScrollInfo info;
        info.vertical = true;
        info.minPos = (int32)0x80000000;
        info.maxPos = 0x7FFFFFFF;
        info.page = 0;
        info.pos = 0x7FFFFFFF;
        painter.layoutScrollBar(rect, info, layout);
        TESTS_ASSERT_EQUAL(layout.thumb.bottom, layout.track.bottom);
        TESTS_ASSERT_EQUAL(layout.thumb.height(), 16);
        TESTS_ASSERT_EQUAL(painter.scrollPosFromThumb(rect, info, 10000), 0x7FFFFFFF);
        TESTS_ASSERT_EQUAL(painter.scrollPosFromThumb(rect, info, -10000), (int32)0x80000000);
        info.pos = (int32)0x80000000;
        painter.layoutScrollBar(rect, info, layout);
        TESTS_ASSERT_EQUAL(layout.thumb.top, layout.track.top);
        // A page: the thumb is proportional and the largest position is max - page + 1
        info.page = 0x40000000;
        info.pos = 0x7FFFFFFF;
        painter.layoutScrollBar(rect, info, layout);
        TESTS_ASSERT_EQUAL(layout.thumb.bottom, layout.track.bottom);
        TESTS_ASSERT_EQUAL(painter.scrollPosFromThumb(rect, info, 10000), 0x7FFFFFFF - 0x40000000 + 1);
        // page >= range: no thumb
        info.page = 0x7FFFFFFF;
        info.minPos = 0;
        info.maxPos = 0x7FFFFFFE;
        painter.layoutScrollBar(rect, info, layout);
        TESTS_ASSERT(layout.thumb.isEmpty());
        // Inverted range or range 0 (max < min): no thumb, no crash
        info.page = 0;
        info.minPos = 5;
        info.maxPos = 3;
        painter.layoutScrollBar(rect, info, layout);
        TESTS_ASSERT(layout.thumb.isEmpty());
        TESTS_ASSERT_EQUAL(painter.scrollPosFromThumb(rect, info, 50), 5);
        // min == max with page 0: a thumb at the start, position min
        info.minPos = 7;
        info.maxPos = 7;
        info.pos = 7;
        painter.layoutScrollBar(rect, info, layout);
        TESTS_ASSERT_EQUAL(layout.thumb.top, layout.track.top);
        TESTS_ASSERT_EQUAL(painter.scrollPosFromThumb(rect, info, 50), 7);
    }

    void test_scrollHitTest()
    {
        cMotifPainter painter;
        cMotifScrollLayout layout;
        cRasterRect bar(0, 0, 16, 100);
        painter.layoutScrollBar(bar, verticalInfo(0, 10), layout);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(8, 5), (int)MOTIF_SB_LINELO);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(8, 90), (int)MOTIF_SB_LINEHI);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(8, 20), (int)MOTIF_SB_THUMB);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(8, 60), (int)MOTIF_SB_PAGEHI);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(8, 200), (int)MOTIF_SB_NONE);

        painter.layoutScrollBar(bar, verticalInfo(45, 10), layout);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(8, 30), (int)MOTIF_SB_PAGELO);
    }

    void test_scrollPaint()
    {
        cMotifPainter painter;
        cRasterRect bar(0, 0, 16, 100);
        cRasterSurface surface;

        makeSurface(surface, 16, 100);
        cSkinDC dc(surface);
        painter.paintScrollBar(dc, bar, verticalInfo(0, 10));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 40), SEL);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 22), BASE);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 16), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 15, 27), BS);
        for (int32 x = 5; x <= 11; x++)
            TESTS_ASSERT_EQUAL(rgbAt(surface, x, 90), FG);

        cMotifScrollInfo pageHi = verticalInfo(0, 10);
        pageHi.pressed = MOTIF_SB_PAGEHI;
        makeSurface(surface, 16, 100);
        cSkinDC pressedPage(surface);
        painter.paintScrollBar(pressedPage, bar, pageHi);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 40), BS);

        cMotifScrollInfo lineLo = verticalInfo(0, 10);
        lineLo.pressed = MOTIF_SB_LINELO;
        makeSurface(surface, 16, 100);
        cSkinDC pressedLine(surface);
        painter.paintScrollBar(pressedLine, bar, lineLo);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 8), SEL);

        cMotifScrollInfo disabled = verticalInfo(0, 10);
        disabled.disabled = true;
        makeSurface(surface, 16, 100);
        cSkinDC grey(surface);
        painter.paintScrollBar(grey, bar, disabled);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 22), SEL);
        TESTS_ASSERT_EQUAL(countColor(surface, bar, FG), 0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 5, 90), BS);
    }

    void test_caption()
    {
        cMotifPainter painter;
        cRasterRect bar(0, 0, 200, 20);
        cMotifCaption info;
        cMotifCaptionLayout layout;
        painter.layoutCaption(bar, info, layout);
        TESTS_ASSERT(layout.sysMenu == cRasterRect(2, 2, 18, 18));
        TESTS_ASSERT(layout.close == cRasterRect(182, 2, 198, 18));
        TESTS_ASSERT(layout.maximize == cRasterRect(164, 2, 180, 18));
        TESTS_ASSERT(layout.minimize == cRasterRect(146, 2, 162, 18));
        TESTS_ASSERT(layout.title == cRasterRect(20, 1, 144, 19));

        cMotifCaption noMinMax;
        noMinMax.hasMinimize = false;
        noMinMax.hasMaximize = false;
        painter.layoutCaption(bar, noMinMax, layout);
        TESTS_ASSERT(layout.close == cRasterRect(182, 2, 198, 18));
        TESTS_ASSERT_EQUAL(layout.title.right, (int32)180);

        TESTS_ASSERT_EQUAL((int)layout.hitTest(190, 10), (int)MOTIF_CAP_CLOSE);
        painter.layoutCaption(bar, info, layout);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(190, 10), (int)MOTIF_CAP_CLOSE);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(170, 10), (int)MOTIF_CAP_MAXIMIZE);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(150, 10), (int)MOTIF_CAP_MINIMIZE);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(5, 10), (int)MOTIF_CAP_SYSMENU);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(100, 10), (int)MOTIF_CAP_TITLE);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(0, 0), (int)MOTIF_CAP_TITLE);
        TESTS_ASSERT_EQUAL((int)layout.hitTest(-1, 5), (int)MOTIF_CAP_NONE);

        // Active, no title
        cRasterSurface surface;
        makeSurface(surface, 200, 20);
        cSkinDC dc(surface);
        painter.paintCaption(dc, bar, info);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 199, 19), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 60, 10), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 17, 17), BS);
        for (int32 x = 6; x <= 13; x++)
            for (int32 y = 9; y <= 11; y++)
                TESTS_ASSERT_EQUAL(rgbAt(surface, x, y), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 5, 10), BASE);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 186, 6), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 193, 6), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 190, 10), FG);

        // Pressed close: sunken and filled with select, glyph unchanged here
        cMotifCaption pressed;
        pressed.pressed = MOTIF_CAP_CLOSE;
        makeSurface(surface, 200, 20);
        cSkinDC pdc(surface);
        painter.paintCaption(pdc, bar, pressed);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 182, 2), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 184, 4), SEL);

        // Maximize glyph and the restore glyph of a maximized window
        makeSurface(surface, 200, 20);
        cSkinDC mdc(surface);
        painter.paintCaption(mdc, bar, info);
        for (int32 x = 167; x <= 176; x++)
        {
            TESTS_ASSERT_EQUAL(rgbAt(surface, x, 5), FG);
            TESTS_ASSERT_EQUAL(rgbAt(surface, x, 6), FG);
        }
        TESTS_ASSERT_EQUAL(rgbAt(surface, 167, 7), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 172, 10), BASE);

        cMotifCaption maximized;
        maximized.maximized = true;
        makeSurface(surface, 200, 20);
        cSkinDC rdc(surface);
        painter.paintCaption(rdc, bar, maximized);
        for (int32 x = 167; x <= 174; x++)
        {
            TESTS_ASSERT_EQUAL(rgbAt(surface, x, 7), FG);
            TESTS_ASSERT_EQUAL(rgbAt(surface, x, 8), FG);
        }

        // Disabled minimize: no glyph pixel
        cMotifCaption disabledMin;
        disabledMin.disabledMinimize = true;
        makeSurface(surface, 200, 20);
        cSkinDC ddc(surface);
        painter.paintCaption(ddc, bar, disabledMin);
        TESTS_ASSERT_EQUAL(countColor(surface, cRasterRect(146, 2, 162, 18), FG), 0);

        // Inactive caption: base color; title text stays inside the title rectangle
        cSmartPtr<cRasterFont> font = builtinFont();
        cMotifCaption titled;
        titled.active = false;
        titled.title = kDoc;
        titled.titleCount = 3;
        makeSurface(surface, 200, 20);
        cSkinDC tdc(surface);
        tdc.setFont(font);
        painter.paintCaption(tdc, bar, titled);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 60, 10), BASE);
        for (int32 y = 0; y < 20; y++)
            for (int32 x = 0; x < 200; x++)
                if (rgbAt(surface, x, y) == CAPTION_TEXT)
                    TESTS_ASSERT((x >= 20) && (x < 144));
    }

    void test_menus()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 100, 60);
        cSkinDC dc(surface);
        painter.paintMenuBar(dc, cRasterRect(0, 0, 100, 20));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 99, 19), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 50, 10), BASE);

        makeSurface(surface, 100, 60);
        cSkinDC pdc(surface);
        painter.paintMenuPopup(pdc, cRasterRect(0, 0, 100, 60));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 98, 58), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), BASE);

        cMotifMenuItem hot;
        hot.state = MOTIF_ST_HOT;
        makeSurface(surface, 100, 60);
        cSkinDC hdc(surface);
        painter.paintMenuItem(hdc, cRasterRect(2, 2, 98, 22), hot);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), TS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 97, 21), BS);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 50, 12), SEL);

        cMotifMenuItem plain;
        makeSurface(surface, 100, 60);
        cSkinDC ndc(surface);
        painter.paintMenuItem(ndc, cRasterRect(2, 2, 98, 22), plain);
        TESTS_ASSERT_EQUAL(countColor(surface, cRasterRect(2, 2, 98, 22), BASE), 96 * 20);

        cMotifMenuItem checked;
        checked.state = MOTIF_ST_CHECKED;
        makeSurface(surface, 100, 60);
        cSkinDC cdc(surface);
        painter.paintMenuItem(cdc, cRasterRect(0, 0, 100, 20), checked);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 10), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 11), FG);

        cMotifMenuItem radio;
        radio.state = MOTIF_ST_CHECKED;
        radio.radioCheck = true;
        makeSurface(surface, 100, 60);
        cSkinDC rdc(surface);
        painter.paintMenuItem(rdc, cRasterRect(2, 2, 98, 22), radio);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 12), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 10), FG);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 9), BASE);

        cMotifMenuItem sub;
        sub.subMenu = true;
        makeSurface(surface, 100, 60);
        cSkinDC sdc(surface);
        painter.paintMenuItem(sdc, cRasterRect(82, 2, 98, 22), sub);
        for (int32 y = 9; y <= 15; y++)
            TESTS_ASSERT_EQUAL(rgbAt(surface, 88, y), FG);

        cSmartPtr<cRasterFont> font = builtinFont();
        cMotifMenuItem off;
        off.text = kSave;
        off.textCount = 4;
        off.accel = kCtrlS;
        off.accelCount = 6;
        off.subMenu = true;
        off.state = MOTIF_ST_DISABLED | MOTIF_ST_CHECKED;
        makeSurface(surface, 100, 60);
        cSkinDC xdc(surface);
        xdc.setFont(font);
        painter.paintMenuItem(xdc, cRasterRect(0, 0, 100, 20), off);
        TESTS_ASSERT_EQUAL(countColor(surface, cRasterRect(0, 0, 100, 20), FG), 0);

        dc.setFont(builtinFont());
        // Measures: bar text + 2 * padding; popup check + text + accelerator + arrow
        cMotifMenuItem bar;
        bar.inBar = true;
        bar.text = kFile;
        bar.textCount = 4;
        int32 tw = 0, th = 0;
        dc.getTextExtent(kFile, 4, tw, th);
        TESTS_ASSERT_EQUAL(painter.measureMenuItem(dc, bar), tw + 16);
        cMotifMenuItem save;
        save.text = kSave;
        save.textCount = 4;
        save.accel = kCtrlS;
        save.accelCount = 6;
        int32 sw = 0, aw = 0;
        dc.getTextExtent(kSave, 4, sw, th);
        dc.getTextExtent(kCtrlS, 6, aw, th);
        TESTS_ASSERT_EQUAL(painter.measureMenuItem(dc, save), 20 + sw + 16 + aw + 16);
    }

    virtual void test()
    {
        test_scrollGeometry();
        test_scrollHitTest();
        test_scrollPaint();
        test_scrollHuge();
        test_caption();
        test_menus();
    }

    virtual cString getName() { return __FILE__; }
};

cTestMotifPaintBars g_globalTestMotifPaintBars;
