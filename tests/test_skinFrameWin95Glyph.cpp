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
#include "GWS/skinDC.h"
#include "GWS/skinFrame.h"
#include "GWS/skinPainter.h"
#include "GWS/Win95Style/win95Paint.h"
#include "GWS/skinPaintTypes.h"
#include "tests.h"

/*
 * test_skinFrameWin95Glyph.cpp
 *
 * The Win95 caption glyphs, menu glyphs and size grip of DrawFrameControl. The size grip equals
 * paintSizeGrip at 15 x 15 (39 SHADOW and 24 HILIGHT pixels).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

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

} // namespace

class cTestSkinFrameWin95Glyph : public cTestObject
{
public:
    // CLOSE in a 16 x 14 button: the face edges and the glyph at its hand pixels
    void test_caption_close_hand()
    {
        cWin95Painter painter;
        cRasterSurface surface;
        makeSurface(surface, 16, 14);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 16, 14), SKIN_DFC_CAPTION, SKIN_DFCS_CAPTIONCLOSE, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), (uint32)0xC0C0C0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 15, 13), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 14, 12), (uint32)0x808080);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 4, 3), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 11, 3), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 7, 6), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 6), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 4, 9), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 11, 9), (uint32)0x000000);
        // the master has 26 distinct pixels: 7 rows of 4, minus the two that coincide in the middle row (r = 3)
        int32 ink = 0;
        for (int32 y = 2; y < 13; y++)
            for (int32 x = 2; x < 14; x++)
                if (rgbAt(surface, x, y) == 0x000000)
                    ink++;
        TESTS_ASSERT_EQUAL(ink, 26);

        // pushed: the face is sunken and the glyph moves by (+1, +1)
        makeSurface(surface, 16, 14);
        cSkinDC pdc(surface);
        TESTS_ASSERT(painter.drawFrameControl(pdc, cRasterRect(0, 0, 16, 14), SKIN_DFC_CAPTION,
                                              SKIN_DFCS_CAPTIONCLOSE | SKIN_DFCS_PUSHED, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), (uint32)0x808080);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 5, 4), (uint32)0x000000);
    }

    // INACTIVE: the glyph in shadow and the highlight at (+1, +1); no black inside the face
    void test_caption_inactive()
    {
        cWin95Painter painter;
        cRasterSurface surface;
        makeSurface(surface, 16, 14);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 16, 14), SKIN_DFC_CAPTION,
                                              SKIN_DFCS_CAPTIONCLOSE | SKIN_DFCS_INACTIVE, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 4, 3), (uint32)0x808080);
        // the highlight of the etched glyph shows where the shadow glyph does not cover it: (12, 10)
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 10), (uint32)0xFFFFFF);
        for (int32 y = 2; y < 12; y++)
            for (int32 x = 2; x < 14; x++)
                TESTS_ASSERT(rgbAt(surface, x, y) != 0x000000);
    }

    // The small close (11 x 11, the size-11 master): the glyph in the text colour at (2, 3)
    void test_caption_small_close()
    {
        cWin95Painter painter;
        cRasterSurface surface;
        makeSurface(surface, 11, 11);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 11, 11), SKIN_DFC_CAPTION, SKIN_DFCS_CAPTIONCLOSE, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 3), painter.palette().getSysColor(18));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 4, 3), (uint32)0xC0C0C0);
    }

    // The menu glyphs on white (13 x 13): the check and the bullet
    void test_menu_hand()
    {
        cWin95Painter painter;
        cRasterSurface surface;
        makeSurface(surface, 13, 13);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 13, 13), SKIN_DFC_MENU, SKIN_DFCS_MENUCHECK, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 5), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 7), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 9, 3), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 9, 5), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 4), (uint32)0xFFFFFF);

        makeSurface(surface, 13, 13);
        cSkinDC bdc(surface);
        TESTS_ASSERT(painter.drawFrameControl(bdc, cRasterRect(0, 0, 13, 13), SKIN_DFC_MENU, SKIN_DFCS_MENUBULLET, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 5, 4), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 4, 5), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 4, 4), (uint32)0xFFFFFF);
    }

    // The grip at 15 x 15: paintSizeGrip (39 shadow, 24 highlight) and the right grip is its mirror
    void test_grip()
    {
        cWin95Painter painter;
        cRasterSurface ours, theirs;
        makeSurface(ours, 15, 15);
        makeSurface(theirs, 15, 15);
        cSkinDC dcOurs(ours), dcTheirs(theirs);
        TESTS_ASSERT(painter.drawFrameControl(dcOurs, cRasterRect(0, 0, 15, 15), SKIN_DFC_SCROLL, SKIN_DFCS_SCROLLSIZEGRIP, NULL));
        painter.paintSizeGrip(dcTheirs, cRasterRect(0, 0, 15, 15));
        int32 shadow = 0, hilight = 0;
        for (int32 y = 0; y < 15; y++)
            for (int32 x = 0; x < 15; x++)
            {
                TESTS_ASSERT_EQUAL(rgbAt(ours, x, y), rgbAt(theirs, x, y));
                if (rgbAt(ours, x, y) == 0x808080)
                    shadow++;
                else if (rgbAt(ours, x, y) == 0xFFFFFF)
                    hilight++;
            }
        TESTS_ASSERT_EQUAL(shadow, 39);
        TESTS_ASSERT_EQUAL(hilight, 24);

        cRasterSurface right;
        makeSurface(right, 15, 15);
        cSkinDC dcRight(right);
        TESTS_ASSERT(painter.drawFrameControl(dcRight, cRasterRect(0, 0, 15, 15), SKIN_DFC_SCROLL, SKIN_DFCS_SCROLLSIZEGRIPRIGHT, NULL));
        for (int32 y = 0; y < 15; y++)
            for (int32 x = 0; x < 15; x++)
                TESTS_ASSERT_EQUAL(rgbAt(right, x, y), rgbAt(ours, 14 - x, y));
    }

    // SCROLL UP 16 x 16: the raised (not soft) face and the arrow; PUSHED and FLAT variants
    void test_scroll_hand()
    {
        cWin95Painter painter;
        cRasterSurface surface;
        makeSurface(surface, 16, 16);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 16, 16), SKIN_DFC_SCROLL, SKIN_DFCS_SCROLLUP, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xC0C0C0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 15, 15), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 14, 14), (uint32)0x808080);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 6), (uint32)0x000000);
        for (int32 x = 7; x <= 9; x++)
            TESTS_ASSERT_EQUAL(rgbAt(surface, x, 7), (uint32)0x000000);
        for (int32 x = 6; x <= 10; x++)
            TESTS_ASSERT_EQUAL(rgbAt(surface, x, 8), (uint32)0x000000);
        for (int32 x = 5; x <= 11; x++)
            TESTS_ASSERT_EQUAL(rgbAt(surface, x, 9), (uint32)0x000000);

        makeSurface(surface, 16, 16);
        cSkinDC pdc(surface);
        TESTS_ASSERT(painter.drawFrameControl(pdc, cRasterRect(0, 0, 16, 16), SKIN_DFC_SCROLL,
                                              SKIN_DFCS_SCROLLUP | SKIN_DFCS_PUSHED, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0x808080);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 15, 15), (uint32)0x808080);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), (uint32)0xC0C0C0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 9, 7), (uint32)0x000000);

        makeSurface(surface, 16, 16);
        cSkinDC fdc(surface);
        TESTS_ASSERT(painter.drawFrameControl(fdc, cRasterRect(0, 0, 16, 16), SKIN_DFC_SCROLL,
                                              SKIN_DFCS_SCROLLUP | SKIN_DFCS_FLAT, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0x808080);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 8, 6), (uint32)0x000000);
    }

    // The caption buttons equal the paintCaption buttons at their native 16 x 14: face, glyph,
    // pressed, disabled, minimize, maximize and restore, and the small 11 x 11 close of a tool window caption
    static bool sameCaptionButton(const cWin95Painter& painter, const cMotifCaption& info, bool smallCaption, uint32 sub, uint32 state)
    {
        cRasterSurface bar, cell;
        makeSurface(bar, 200, 20);
        cSkinDC bdc(bar);
        cRasterRect rect(0, 0, 200, 20);
        painter.paintCaption(bdc, rect, info);
        cMotifCaptionLayout layout;
        painter.layoutCaption(rect, info, layout);
        const cRasterRect& b = (sub == SKIN_DFCS_CAPTIONCLOSE) ? layout.close :
                               (sub == SKIN_DFCS_CAPTIONMIN) ? layout.minimize : layout.maximize;
        int32 w = b.width(), h = b.height();
        if (w != (smallCaption ? 11 : 16) || h != (smallCaption ? 11 : 14))
            return false;
        makeSurface(cell, w, h);
        cSkinDC dc(cell);
        if (!painter.drawFrameControl(dc, cRasterRect(0, 0, w, h), SKIN_DFC_CAPTION, sub | state, NULL))
            return false;
        for (int32 y = 0; y < h; y++)
            for (int32 x = 0; x < w; x++)
                if (rgbAt(bar, b.left + x, b.top + y) != rgbAt(cell, x, y))
                    return false;
        return true;
    }

    void test_caption_identity()
    {
        cWin95Painter painter;
        cMotifCaption close;
        close.hasSysMenu = false; close.hasMinimize = false; close.hasMaximize = false;
        TESTS_ASSERT(sameCaptionButton(painter, close, false, SKIN_DFCS_CAPTIONCLOSE, 0));

        cMotifCaption pressed = close;
        pressed.pressed = MOTIF_CAP_CLOSE;
        TESTS_ASSERT(sameCaptionButton(painter, pressed, false, SKIN_DFCS_CAPTIONCLOSE, SKIN_DFCS_PUSHED));

        cMotifCaption disabled = close;
        disabled.disabledClose = true;
        TESTS_ASSERT(sameCaptionButton(painter, disabled, false, SKIN_DFCS_CAPTIONCLOSE, SKIN_DFCS_INACTIVE));

        cMotifCaption minimize = close;
        minimize.hasClose = false;
        minimize.hasMinimize = true;
        TESTS_ASSERT(sameCaptionButton(painter, minimize, false, SKIN_DFCS_CAPTIONMIN, 0));

        cMotifCaption maximize = close;
        maximize.hasClose = false;
        maximize.hasMaximize = true;
        TESTS_ASSERT(sameCaptionButton(painter, maximize, false, SKIN_DFCS_CAPTIONMAX, 0));

        cMotifCaption restore = maximize;
        restore.maximized = true;
        TESTS_ASSERT(sameCaptionButton(painter, restore, false, SKIN_DFCS_CAPTIONRESTORE, 0));

        cMotifCaption smallInfo = close;
        smallInfo.smallCaption = true;
        TESTS_ASSERT(sameCaptionButton(painter, smallInfo, true, SKIN_DFCS_CAPTIONCLOSE, 0));
    }

    virtual void test()
    {
        test_caption_close_hand();
        test_caption_inactive();
        test_caption_small_close();
        test_menu_hand();
        test_grip();
        test_scroll_hand();
        test_caption_identity();
    }

    virtual cString getName() { return __FILE__; }
};

cTestSkinFrameWin95Glyph g_globalTestSkinFrameWin95Glyph;
