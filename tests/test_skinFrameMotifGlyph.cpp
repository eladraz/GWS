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
#include "GWS/MotifStyle/motifPaint.h"
#include "GWS/skinPaintTypes.h"
#include "tests.h"

/*
 * test_skinFrameMotifGlyph.cpp
 *
 * The Motif caption glyphs, menu glyphs and size grip of DrawFrameControl. A caption button drawn by
 * DrawFrameControl at 16 x 16 equals the pixels of the same button in paintCaption; the size grip equals paintSizeGrip at 15 x 15.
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

// The caption bar (200 x 20) with one button, drawn by paintCaption; the button is at (182, 2) to (198, 18)
void paintBarButton(cMotifPainter& painter, cRasterSurface& surface, const cMotifCaption& info)
{
    makeSurface(surface, 200, 20);
    cSkinDC dc(surface);
    painter.paintCaption(dc, cRasterRect(0, 0, 200, 20), info);
}

// The 16 x 16 button cell of DrawFrameControl equals the paintCaption button at (182, 2) of the bar
bool sameButton(cMotifPainter& painter, const cMotifCaption& info, uint32 sub, uint32 state)
{
    cRasterSurface bar, cell;
    paintBarButton(painter, bar, info);
    makeSurface(cell, 16, 16);
    cSkinDC dc(cell);
    if (!painter.drawFrameControl(dc, cRasterRect(0, 0, 16, 16), SKIN_DFC_CAPTION, sub | state, NULL))
        return false;
    for (int32 y = 0; y < 16; y++)
        for (int32 x = 0; x < 16; x++)
            if (rgbAt(bar, 182 + x, 2 + y) != rgbAt(cell, x, y))
                return false;
    return true;
}

} // namespace

class cTestSkinFrameMotifGlyph : public cTestObject
{
public:
    // Each caption button: active, pressed, disabled, minimize, maximize and the restore glyph
    void test_caption_identity()
    {
        cMotifPainter painter;
        cMotifCaption close;
        close.hasSysMenu = false; close.hasMinimize = false; close.hasMaximize = false;
        TESTS_ASSERT(sameButton(painter, close, SKIN_DFCS_CAPTIONCLOSE, 0));

        cMotifCaption pressed = close;
        pressed.pressed = MOTIF_CAP_CLOSE;
        TESTS_ASSERT(sameButton(painter, pressed, SKIN_DFCS_CAPTIONCLOSE, SKIN_DFCS_PUSHED));

        cMotifCaption disabled = close;
        disabled.disabledClose = true;
        TESTS_ASSERT(sameButton(painter, disabled, SKIN_DFCS_CAPTIONCLOSE, SKIN_DFCS_INACTIVE));

        cMotifCaption minimize = close;
        minimize.hasClose = false;
        minimize.hasMinimize = true;
        TESTS_ASSERT(sameButton(painter, minimize, SKIN_DFCS_CAPTIONMIN, 0));

        cMotifCaption maximize = close;
        maximize.hasClose = false;
        maximize.hasMaximize = true;
        TESTS_ASSERT(sameButton(painter, maximize, SKIN_DFCS_CAPTIONMAX, 0));

        cMotifCaption restore = maximize;
        restore.maximized = true;
        TESTS_ASSERT(sameButton(painter, restore, SKIN_DFCS_CAPTIONRESTORE, 0));
    }

    // The close glyph in fg, and the four pixels of each diagonal at i = 0 (hand values)
    void test_caption_hand()
    {
        cMotifPainter painter;
        cRasterSurface cell;
        makeSurface(cell, 16, 16);
        cSkinDC dc(cell);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 16, 16), SKIN_DFC_CAPTION, SKIN_DFCS_CAPTIONCLOSE, NULL));
        uint32 fg = painter.palette().getSysColor(18);
        TESTS_ASSERT_EQUAL(rgbAt(cell, 4, 4), fg);
        TESTS_ASSERT_EQUAL(rgbAt(cell, 5, 4), fg);
        TESTS_ASSERT_EQUAL(rgbAt(cell, 11, 4), fg);
        TESTS_ASSERT_EQUAL(rgbAt(cell, 12, 4), fg);
        TESTS_ASSERT_EQUAL(rgbAt(cell, 4, 11), fg);
        TESTS_ASSERT_EQUAL(rgbAt(cell, 12, 11), fg);
        TESTS_ASSERT_EQUAL(rgbAt(cell, 7, 7), fg);
    }

    // The size grip equals paintSizeGrip at 15 x 15; the right grip is its mirror
    void test_grip_identity()
    {
        cMotifPainter painter;
        cRasterSurface ours, theirs;
        makeSurface(ours, 15, 15);
        makeSurface(theirs, 15, 15);
        cSkinDC dcOurs(ours), dcTheirs(theirs);
        TESTS_ASSERT(painter.drawFrameControl(dcOurs, cRasterRect(0, 0, 15, 15), SKIN_DFC_SCROLL, SKIN_DFCS_SCROLLSIZEGRIP, NULL));
        painter.paintSizeGrip(dcTheirs, cRasterRect(0, 0, 15, 15));
        for (int32 y = 0; y < 15; y++)
            for (int32 x = 0; x < 15; x++)
                TESTS_ASSERT_EQUAL(rgbAt(ours, x, y), rgbAt(theirs, x, y));

        cRasterSurface right;
        makeSurface(right, 15, 15);
        cSkinDC dcRight(right);
        TESTS_ASSERT(painter.drawFrameControl(dcRight, cRasterRect(0, 0, 15, 15), SKIN_DFC_SCROLL, SKIN_DFCS_SCROLLSIZEGRIPRIGHT, NULL));
        for (int32 y = 0; y < 15; y++)
            for (int32 x = 0; x < 15; x++)
                TESTS_ASSERT_EQUAL(rgbAt(right, x, y), rgbAt(ours, 14 - x, y));
    }

    // The menu glyphs on white: the Motif tick (size 9 at (2, 2)) and the bullet (size 5 at (4, 4))
    void test_menu_glyphs()
    {
        cMotifPainter painter;
        cRasterSurface cell;
        makeSurface(cell, 13, 13);
        cSkinDC dc(cell);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 13, 13), SKIN_DFC_MENU, SKIN_DFCS_MENUCHECK, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(cell, 0, 0), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(cell, 3, 5), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(cell, 2, 2), (uint32)0xFFFFFF);

        makeSurface(cell, 13, 13);
        cSkinDC dc2(cell);
        TESTS_ASSERT(painter.drawFrameControl(dc2, cRasterRect(0, 0, 13, 13), SKIN_DFC_MENU, SKIN_DFCS_MENUBULLET, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(cell, 6, 6), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(cell, 6, 4), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(cell, 4, 4), (uint32)0xFFFFFF);
    }

    virtual void test()
    {
        test_caption_identity();
        test_caption_hand();
        test_grip_identity();
        test_menu_glyphs();
    }

    virtual cString getName() { return __FILE__; }
};

cTestSkinFrameMotifGlyph g_globalTestSkinFrameMotifGlyph;
