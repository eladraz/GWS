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
#include "GWS/MotifStyle/motifPaint.h"
#include "GWS/Win95Style/win95Paint.h"
#include "GWS/skinPaintTypes.h"
#include "Vision/font/fontCatalog.h"
#include "tests.h"

/*
 * test_skinCaptionButton.cpp
 *
 * The caption in a button (cMotifCaption::inButton; DrawCaption DC_INBUTTON).
 * Hand values for rect (0, 0, 200, 19) with no system box and no buttons, even surface origin.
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

cSmartPtr<cRasterFont> builtinFont()
{
    cFontCatalog catalog;
    catalog.addBuiltin();
    return catalog.createFont(cFontLogFont());
}

// The caption: no system box, no buttons, one title "I" (the title colour is black)
cMotifCaption buttonCaption(bool active, const char16* title)
{
    cMotifCaption info;
    info.hasSysMenu = false;
    info.hasMinimize = false;
    info.hasMaximize = false;
    info.hasClose = false;
    info.active = active;
    info.inButton = true;
    info.title = title;
    info.titleCount = title ? 1 : 0;
    return info;
}

} // namespace

class cTestSkinCaptionButton : public cTestObject
{
public:
    // Win95: FACE, or the checker of hilight and face when active; the rule row (the bottom 1 row) is FACE
    void test_win95()
    {
        cWin95Painter painter;
        const char16 title[] = { 'I', 0 };
        cRasterSurface surface;
        makeSurface(surface, 200, 19);
        cSkinDC dc(surface);
        painter.paintCaption(dc, cRasterRect(0, 0, 200, 19), buttonCaption(false, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xC0C0C0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 199, 17), (uint32)0xC0C0C0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 18), (uint32)0xC0C0C0);

        makeSurface(surface, 200, 19);
        cSkinDC adc(surface);
        painter.paintCaption(adc, cRasterRect(0, 0, 200, 19), buttonCaption(true, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 0), (uint32)0xC0C0C0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), (uint32)0xFFFFFF);

        // the title is BTNTEXT (black here), active or not
        makeSurface(surface, 200, 19);
        cSkinDC tdc(surface);
        tdc.setFont(builtinFont());
        painter.paintCaption(tdc, cRasterRect(0, 0, 200, 19), buttonCaption(false, title));
        int32 black = 0;
        for (int32 y = 0; y < 19; y++)
            for (int32 x = 0; x < 200; x++)
                if (rgbAt(surface, x, y) == 0x000000)
                    black++;
        TESTS_ASSERT(black > 0);
    }

    // Motif: base inside the raised bevel, or the checker of ts and base when active; the title is fg
    void test_motif()
    {
        cMotifPainter painter;
        const char16 title[] = { 'I', 0 };
        cRasterSurface surface;
        makeSurface(surface, 200, 19);
        cSkinDC dc(surface);
        painter.paintCaption(dc, cRasterRect(0, 0, 200, 19), buttonCaption(false, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xDADADA);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), (uint32)0xC0C0C0);

        makeSurface(surface, 200, 19);
        cSkinDC adc(surface);
        painter.paintCaption(adc, cRasterRect(0, 0, 200, 19), buttonCaption(true, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), (uint32)0xDADADA);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 1), (uint32)0xC0C0C0);

        makeSurface(surface, 200, 19);
        cSkinDC tdc(surface);
        tdc.setFont(builtinFont());
        painter.paintCaption(tdc, cRasterRect(0, 0, 200, 19), buttonCaption(false, title));
        int32 black = 0;
        for (int32 y = 0; y < 19; y++)
            for (int32 x = 0; x < 200; x++)
                if (rgbAt(surface, x, y) == 0x000000)
                    black++;
        TESTS_ASSERT(black > 0);
    }

    virtual void test()
    {
        test_win95();
        test_motif();
    }

    virtual cString getName() { return __FILE__; }
};

cTestSkinCaptionButton g_globalTestSkinCaptionButton;
