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
 * test_borlandSkin.cpp
 *
 * Verify the actual GWS skin factory and its raster painter offscreen.
 * Author: F9 contributors
 */
#include "GWS/gwsPrecompiled.h"
#include "GWS/BorlandStyle/borlandSkin.h"
#include "GWS/button.h"
#include "GWS/imageFont.h"
#include "tests.h"

namespace {
uint32 rgbAt(const cRasterSurface& surface, int x, int y)
{
    pixelFormat pixel = 0;
    if (!surface.peekPixel(x, y, pixel))
        return 0xffffffff;
    color rgb;
    surface.rgbFromPixel(pixel, rgb);
    return ((uint32)rgb.red << 16) | ((uint32)rgb.green << 8) | rgb.blue;
}

class cTestBorlandSkin : public cTestObject {
public:
    virtual cString getName() { return __FILE__; }
    virtual void test()
    {
        cBorlandSkin skin;
        cSkin* factory = &skin;
        TESTS_ASSERT(factory->getSkinValue() == cSkin::BorlandSkin);
        cButton* button = factory->createNewButton();
        TESTS_ASSERT(button != NULL);
        delete button;
        TESTS_ASSERT(factory->m_colorButtonFace.getGreenChannel() == 0xa8);
        TESTS_ASSERT(factory->m_colorEditBackground.getBlueChannel() == 0xaf);
        eGwsSkinKind kind = GWS_SKIN_MOTIF;
        TESTS_ASSERT(gwsSkinFromName("Borland", kind) && kind == GWS_SKIN_BORLAND);
        TESTS_ASSERT(cString(gwsSkinName(kind)) == "borland");
        cSmartPtr<cSkinPainter> registered(gwsCreateSkinPainter(kind));
        TESTS_ASSERT(registered.getPointer() && registered->kind() == kind);
        cMotifSkin& base = skin;
        TESTS_ASSERT(base.getPainter().kind() == kind);
        TESTS_ASSERT(cBorlandPainter::color(17) == 0x0000af);
        cSkinPalette palette;
        cSkinMetrics metrics;
        gwsSkinDefaults(kind, palette, metrics);
        TESTS_ASSERT(metrics.captionHeight == 16 && metrics.scrollWidth == 9);
        TESTS_ASSERT(registered->metrics().menuBarHeight == 16);
        for (uint i = 0; i < MOTIF_SYSCOLOR_COUNT; ++i)
            TESTS_ASSERT(registered->palette().getSysColor(i) == palette.getSysColor(i));
        for (uint i = 0; i < MOTIF_SYSCOLOR_COUNT; ++i)
        {
            bool found = false;
            for (uint j = 0; j < 16; ++j)
                if (skin.getPainter().palette().getSysColor(i) == cBorlandPainter::color(j))
                    found = true;
            TESTS_ASSERT(found);
        }
        cSkinPainter& painter = *registered;
        cRasterSurface surface;
        surface.createOwned(120, 100, cRasterFormat::makeBgrx32());
        surface.fillAll(surface.pixelFromRGB(0x12, 0x34, 0x56));
        cSkinDC dc(surface);
        painter.paintMenuBar(dc, cRasterRect(2, 2, 42, 12));
        TESTS_ASSERT(rgbAt(surface, 3, 3) == cBorlandPainter::color(7));
        TESTS_ASSERT(rgbAt(surface, 1, 3) == 0x123456);
        cMotifMenuItem item;
        item.state = MOTIF_ST_SELECTED;
        painter.paintMenuItem(dc, cRasterRect(2, 14, 42, 24), item);
        TESTS_ASSERT(rgbAt(surface, 20, 18) == cBorlandPainter::color(2));
        item.state = 0;
        painter.paintMenuItem(dc, cRasterRect(2, 26, 42, 36), item);
        TESTS_ASSERT(rgbAt(surface, 20, 30) == cBorlandPainter::color(7));
        painter.paintPushButton(dc, cRasterRect(44, 2, 64, 12), MOTIF_ST_FOCUSED, NULL, 0);
        TESTS_ASSERT(rgbAt(surface, 44, 2) == cBorlandPainter::color(14));
        TESTS_ASSERT(rgbAt(surface, 50, 6) == cBorlandPainter::color(2));
        painter.paintPushButton(dc, cRasterRect(44, 14, 64, 24), MOTIF_ST_PRESSED, NULL, 0);
        TESTS_ASSERT(rgbAt(surface, 50, 18) == cBorlandPainter::color(10));
        painter.paintPushButton(dc, cRasterRect(44, 26, 64, 36), MOTIF_ST_DISABLED, NULL, 0);
        TESTS_ASSERT(rgbAt(surface, 50, 30) == cBorlandPainter::color(7));
        skin.getPainter().paintEditFace(dc, cRasterRect(66, 2, 76, 12));
        skin.getPainter().paintListFace(dc, cRasterRect(78, 2, 88, 12));
        skin.getPainter().paintListFace(dc, cRasterRect(90, 2, 100, 12), true);
        TESTS_ASSERT(rgbAt(surface, 70, 6) == cBorlandPainter::color(1));
        TESTS_ASSERT(rgbAt(surface, 82, 6) == cBorlandPainter::color(3));
        TESTS_ASSERT(rgbAt(surface, 94, 6) == cBorlandPainter::color(2));
        painter.paintCheck(dc, cRasterRect(2, 40, 15, 53), MOTIF_ST_CHECKED, NULL, 0);
        TESTS_ASSERT(rgbAt(surface, 8, 46) == cBorlandPainter::color(0));
        painter.paintRadio(dc, cRasterRect(18, 40, 31, 53), MOTIF_ST_CHECKED, NULL, 0);
        TESTS_ASSERT(rgbAt(surface, 24, 46) == cBorlandPainter::color(0));
        cMotifScrollInfo scroll;
        scroll.minPos = 0;
        scroll.maxPos = 100;
        scroll.page = 10;
        scroll.pos = 50;
        cRasterRect scrollRect(34, 38, 43, 98);
        cMotifScrollLayout scrollLayout;
        painter.layoutScrollBar(scrollRect, scroll, scrollLayout);
        painter.paintScrollBar(dc, scrollRect, scroll);
        TESTS_ASSERT(!scrollLayout.thumb.isEmpty());
        TESTS_ASSERT(rgbAt(surface, scrollLayout.thumb.left, scrollLayout.thumb.top) ==
                     cBorlandPainter::color(2));
        cRasterRect frameRect(46, 40, 62, 54);
        cRasterRect inner = painter.paintFrame3D(dc, frameRect, MOTIF_FRAME_RAISED, 1, true);
        TESTS_ASSERT(inner.left == 47 && inner.top == 41 && inner.right == 61 &&
                     inner.bottom == 53);
        TESTS_ASSERT(rgbAt(surface, 46, 40) == cBorlandPainter::color(15));
        TESTS_ASSERT(rgbAt(surface, 61, 53) == cBorlandPainter::color(0));
        TESTS_ASSERT(rgbAt(surface, 50, 45) == cBorlandPainter::color(7));
        cGwsImageFont::setFontPath("");
        cGwsImageFont font;
        TESTS_ASSERT(font.create("vision-builtin", 9, false, false));
        cRasterSurface labelA, labelB;
        labelA.createOwned(70, 16, cRasterFormat::makeBgrx32());
        labelB.createOwned(70, 16, cRasterFormat::makeBgrx32());
        cSkinDC dcA(labelA), dcB(labelB);
        dcA.setFont(font.getRasterFont());
        dcB.setFont(font.getRasterFont());
        const char16 mnemonic[] = {'&', 'F', 'i', 'l', 'e'};
        const char16 plain[] = {'F', 'i', 'l', 'e'};
        cMotifMenuItem hidden;
        hidden.inBar = true;
        hidden.state = MOTIF_ST_HIDEPREFIX;
        hidden.text = mnemonic;
        hidden.textCount = 5;
        painter.paintMenuItem(dcA, cRasterRect(0, 0, 70, 16), hidden);
        hidden.state = 0;
        hidden.text = plain;
        hidden.textCount = 4;
        painter.paintMenuItem(dcB, cRasterRect(0, 0, 70, 16), hidden);
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 70; ++x)
                TESTS_ASSERT(rgbAt(labelA, x, y) == rgbAt(labelB, x, y));
        const char16 accelerator[] = {'F', '2'};
        hidden.inBar = false;
        hidden.accel = accelerator;
        hidden.accelCount = 2;
        hidden.subMenu = true;
        painter.paintMenuItem(dcB, cRasterRect(0, 0, 70, 16), hidden);
        bool arrowInk = false, accelInk = false;
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 70; ++x)
            {
                if (x >= 63 && rgbAt(labelB, x, y) == cBorlandPainter::color(0))
                    arrowInk = true;
                if (x >= 48 && x < 63 && rgbAt(labelB, x, y) == cBorlandPainter::color(0))
                    accelInk = true;
            }
        TESTS_ASSERT(arrowInk && accelInk);

        cMotifCaption caption;
        cRasterRect captionRect(2, 58, 118, 76);
        cMotifCaptionLayout captionLayout;
        painter.layoutCaption(captionRect, caption, captionLayout);
        painter.paintCaption(dc, captionRect, caption);
        TESTS_ASSERT(rgbAt(surface, 3, 58) == cBorlandPainter::color(1));
        TESTS_ASSERT(!captionLayout.close.isEmpty());
        TESTS_ASSERT(rgbAt(surface, captionLayout.close.left, captionLayout.close.top) ==
                     cBorlandPainter::color(7));
        caption.disabledClose = true;
        painter.paintCaption(dc, captionRect, caption);
        TESTS_ASSERT(rgbAt(surface, captionLayout.close.left + captionLayout.close.width() / 4,
                           captionLayout.close.top + captionLayout.close.height() / 4) ==
                     cBorlandPainter::color(8));
        caption.active = false;
        painter.paintCaption(dc, cRasterRect(2, 78, 118, 96), caption);
        TESTS_ASSERT(rgbAt(surface, 3, 78) == cBorlandPainter::color(7));

        cRasterSurface tiny;
        tiny.createOwned(40, 40, cRasterFormat::makeBgrx32());
        tiny.fillAll(tiny.pixelFromRGB(0x12, 0x34, 0x56));
        cSkinDC tinyDc(tiny);
        painter.paintCaption(tinyDc, cRasterRect(20, 20, 22, 22), caption);
        for (int y = 0; y < 40; ++y)
            for (int x = 0; x < 40; ++x)
                if (x < 20 || x >= 22 || y < 20 || y >= 22)
                    TESTS_ASSERT(rgbAt(tiny, x, y) == 0x123456);
        cGwsImageFont::resetFontPath();

        cRasterSurface clip;
        clip.createOwned(12, 12, cRasterFormat::makeBgrx32());
        clip.fillAll(clip.pixelFromRGB(0x12, 0x34, 0x56));
        cSkinDC clipped(clip);
        clipped.setOrigin(2, 3);
        clipped.setClipRect(cRasterRect(1, 1, 4, 4));
        skin.getPainter().paintEditFace(clipped, cRasterRect(-100, -100, 100, 100));
        TESTS_ASSERT(rgbAt(clip, 3, 4) == cBorlandPainter::color(1));
        TESTS_ASSERT(rgbAt(clip, 2, 4) == 0x123456);
        TESTS_ASSERT(rgbAt(clip, 6, 4) == 0x123456);
        clipped.clearClip();
        skin.getPainter().paintDesktop(clipped, cRasterRect(-1000000, -1000000, 1000000, 1000000));
        TESTS_ASSERT(rgbAt(clip, 0, 0) == cBorlandPainter::color(7) ||
                     rgbAt(clip, 0, 0) == cBorlandPainter::color(1));
    }
};
cTestBorlandSkin g_testBorlandSkin;
} // namespace
