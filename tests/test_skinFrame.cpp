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
#include "xStl/os/os.h"
#include "GWS/skinDC.h"
#include "GWS/skinFrame.h"
#include "GWS/skinPainter.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "GWS/Win95Style/win95Paint.h"
#include "tests.h"

/*
 * test_skinFrame.cpp
 *
 * The DrawFrameControl dispatcher, the shared faces, arrows and menu glyphs, the masters and the
 * square. cMotifPainter here is the bare painter;
 * its skin hooks are the Motif look (motifPaintFrame.cpp), and cBarePainter below forwards them to the
 * cSkinPainter defaults (they draw nothing) for test_default_hooks.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

const uint32 MAGENTA = 0x00FF00FF;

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

bool sameSurface(const cRasterSurface& a, const cRasterSurface& b)
{
    for (int32 y = 0; y < (int32)a.getHeight(); y++)
        for (int32 x = 0; x < (int32)a.getWidth(); x++)
            if (rgbAt(a, x, y) != rgbAt(b, x, y))
                return false;
    return true;
}

int32 countTouched(const cRasterSurface& surface)
{
    int32 count = 0;
    for (int32 y = 0; y < (int32)surface.getHeight(); y++)
        for (int32 x = 0; x < (int32)surface.getWidth(); x++)
            if (rgbAt(surface, x, y) != MAGENTA)
                count++;
    return count;
}

} // namespace

namespace {

// A Motif painter whose skin hooks are the cSkinPainter defaults
class cBarePainter : public cMotifPainter
{
protected:
    virtual void frameFace(cSkinDC& dc, const cRasterRect& rect, uint32 state, bool scroll) const
    { cSkinPainter::frameFace(dc, rect, state, scroll); }
    virtual void frameCheck(cSkinDC& dc, const cRasterRect& square, uint32 state) const
    { cSkinPainter::frameCheck(dc, square, state); }
    virtual void frameRadio(cSkinDC& dc, const cRasterRect& square, uint32 state) const
    { cSkinPainter::frameRadio(dc, square, state); }
    virtual bool frameGlyph(uint32 type, uint32 sub, int32 side, cSkinGlyphMaster& master) const
    { return cSkinPainter::frameGlyph(type, sub, side, master); }
    virtual void frameSizeGrip(cSkinDC& dc, const cRasterRect& rect, bool right) const
    { cSkinPainter::frameSizeGrip(dc, rect, right); }
};

} // namespace

class cTestSkinFrame : public cTestObject
{
public:
    // Every unknown type and subtype: false, nothing drawn.
    void test_dispatch_unknown()
    {
        cMotifPainter painter;
        const uint32 bad[][2] = { { 0, 0 }, { 5, 0 }, { 6, 0 }, { 4, 3 }, { 4, 5 }, { 4, 0x20 }, { 1, 5 }, { 1, 0x10 },
                                  { 2, 3 }, { 2, 5 }, { 3, 4 }, { 3, 6 }, { 3, 7 }, { 3, 9 }, { 3, 0x11 } };
        for (uint32 i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
        {
            cRasterSurface surface;
            makeSurface(surface, 20, 20);
            cSkinDC dc(surface);
            cRasterRect adj(1, 2, 3, 4);
            TESTS_ASSERT(!painter.drawFrameControl(dc, cRasterRect(0, 0, 16, 16), bad[i][0], bad[i][1], &adj));
            TESTS_ASSERT_EQUAL(countTouched(surface), 0);
        }
    }

    // The adjusted rect: faces (PUSH, CAPTION, the arrows) inset by 2, the rest unchanged.
    void test_adjusted()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 40, 40);
        cSkinDC dc(surface);
        cRasterRect rect(4, 4, 24, 20), adj;
        TESTS_ASSERT(painter.drawFrameControl(dc, rect, SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONPUSH, &adj));
        TESTS_ASSERT_EQUAL(adj, cRasterRect(6, 6, 22, 18));
        TESTS_ASSERT(painter.drawFrameControl(dc, rect, SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONCHECK, &adj));
        TESTS_ASSERT_EQUAL(adj, rect);
        TESTS_ASSERT(painter.drawFrameControl(dc, rect, SKIN_DFC_CAPTION, SKIN_DFCS_CAPTIONCLOSE, &adj));
        TESTS_ASSERT_EQUAL(adj, cRasterRect(6, 6, 22, 18));
        TESTS_ASSERT(painter.drawFrameControl(dc, rect, SKIN_DFC_SCROLL, SKIN_DFCS_SCROLLUP, &adj));
        TESTS_ASSERT_EQUAL(adj, cRasterRect(6, 6, 22, 18));
        TESTS_ASSERT(painter.drawFrameControl(dc, rect, SKIN_DFC_SCROLL, SKIN_DFCS_SCROLLSIZEGRIP, &adj));
        TESTS_ASSERT_EQUAL(adj, rect);
        TESTS_ASSERT(painter.drawFrameControl(dc, rect, SKIN_DFC_MENU, SKIN_DFCS_MENUCHECK, &adj));
        TESTS_ASSERT_EQUAL(adj, rect);
        // empty rects: nothing drawn, true, adjusted as above
        makeSurface(surface, 40, 40);
        cSkinDC empty(surface);
        TESTS_ASSERT(painter.drawFrameControl(empty, cRasterRect(5, 5, 5, 9), SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONPUSH, &adj));
        TESTS_ASSERT_EQUAL(adj, cRasterRect(7, 7, 3, 7));
        TESTS_ASSERT(painter.drawFrameControl(empty, cRasterRect(5, 5, 4, 9), SKIN_DFC_MENU, SKIN_DFCS_MENUCHECK, NULL));
        TESTS_ASSERT(painter.drawFrameControl(empty, cRasterRect(5, 5, 4, 9), SKIN_DFC_SCROLL, SKIN_DFCS_SCROLLDOWN | SKIN_DFCS_FLAT, NULL));
        TESTS_ASSERT_EQUAL(countTouched(surface), 0);
    }

    // The square rule and its extent on the long side.
    void test_square()
    {
        TESTS_ASSERT_EQUAL(skinSquare(cRasterRect(0, 0, 20, 13)), cRasterRect(3, 0, 16, 13));
        TESTS_ASSERT_EQUAL(skinSquare(cRasterRect(0, 0, 13, 20)), cRasterRect(0, 3, 13, 16));
        TESTS_ASSERT_EQUAL(skinSquare(cRasterRect(4, 4, 17, 17)), cRasterRect(4, 4, 17, 17));
        TESTS_ASSERT_EQUAL(skinSquare(cRasterRect(1, 1, 22, 6)), cRasterRect(9, 1, 14, 6));
    }

    // skinPaintMaster: identity at g = size, 2x scale, 14 -> 11 (nearest neighbour), and the clip.
    void test_masters()
    {
        cSkinGlyphMaster master;
        master.size = 9;
        for (int32 v = 0; v < 16; v++)
            master.rows[v] = 0;
        // a diagonal and a bar
        for (int32 i = 0; i < 9; i++)
            master.rows[i] |= (uint16)(1 << i);
        master.rows[8] |= (uint16)0x1FF;
        cRasterSurface surface;
        makeSurface(surface, 40, 40);
        cSkinDC dc(surface);
        skinPaintMaster(dc, master, 2, 3, 9, 0x000000);
        for (int32 v = 0; v < 9; v++)
            for (int32 u = 0; u < 9; u++)
                TESTS_ASSERT_EQUAL(rgbAt(surface, 2 + u, 3 + v) == 0x000000, ((master.rows[v] >> u) & 1) != 0);
        // 2x: each master pixel covers a 2x2 block; the box is 18 wide
        makeSurface(surface, 40, 40);
        cSkinDC dc2(surface);
        skinPaintMaster(dc2, master, 0, 0, 18, 0x0000FF);
        for (int32 y = 0; y < 18; y++)
            for (int32 x = 0; x < 18; x++)
                TESTS_ASSERT_EQUAL(rgbAt(surface, x, y) == 0x0000FF, ((master.rows[y / 2] >> (x / 2)) & 1) != 0);
        // 14 -> 11: pixel (u, v) of the box is master ((u * 9) / 14, (v * 9) / 14)
        makeSurface(surface, 40, 40);
        cSkinDC dc3(surface);
        skinPaintMaster(dc3, master, 0, 0, 14, 0x00FF00);
        for (int32 y = 0; y < 14; y++)
            for (int32 x = 0; x < 14; x++)
                TESTS_ASSERT_EQUAL(rgbAt(surface, x, y) == 0x00FF00, ((master.rows[(y * 9) / 14] >> ((x * 9) / 14)) & 1) != 0);
        // clip: only the clip changes
        makeSurface(surface, 40, 40);
        cSkinDC dc4(surface);
        dc4.setClipRect(cRasterRect(1, 1, 4, 4));
        skinPaintMaster(dc4, master, 0, 0, 14, 0x00FF00);
        TESTS_ASSERT_EQUAL(countTouched(surface) <= 9, true);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), MAGENTA);
        // the 2^27 square is bounded by the clip
        makeSurface(surface, 16, 16);
        cSkinDC dc5(surface);
        uint64 t0 = cOS::getMonotonicNanoseconds();
        skinPaintMaster(dc5, master, 0, 0, 1 << 27, 0x00FF00);
        TESTS_ASSERT((cOS::getMonotonicNanoseconds() - t0) <= (uint64)50000000);
    }

    // FLAT and MONO push faces of the bare painter, the inside FACE, the edges of DrawEdge; no skin hook.
    void test_flat_mono_faces()
    {
        cMotifPainter painter;
        uint32 face = painter.palette().getSysColor(15), shadow = painter.palette().getSysColor(16);
        cRasterSurface a, b;
        makeSurface(a, 20, 14);
        makeSurface(b, 20, 14);
        cSkinDC dca(a), dcb(b);
        TESTS_ASSERT(painter.drawFrameControl(dca, cRasterRect(0, 0, 20, 14), SKIN_DFC_BUTTON,
                                              SKIN_DFCS_BUTTONPUSH | SKIN_DFCS_FLAT, NULL));
        // the same by the rules: DrawEdge(SUNKEN, FLAT) then the inside FACE
        TESTS_ASSERT(painter.drawEdge(dcb, cRasterRect(0, 0, 20, 14), 0xA, SKIN_BF_RECT | SKIN_BF_FLAT, NULL));
        dcb.fillRect(cRasterRect(2, 2, 18, 12), face);
        TESTS_ASSERT(sameSurface(a, b));
        TESTS_ASSERT_EQUAL(rgbAt(a, 0, 0), shadow);
        TESTS_ASSERT_EQUAL(rgbAt(a, 10, 7), face);
        // MONO: raised edge when released, sunken when pushed, FRAME and WINDOW
        makeSurface(a, 20, 14);
        cSkinDC dcc(a);
        TESTS_ASSERT(painter.drawFrameControl(dcc, cRasterRect(0, 0, 20, 14), SKIN_DFC_BUTTON,
                                              SKIN_DFCS_BUTTONPUSH | SKIN_DFCS_MONO, NULL));
        // ring 0 is FRAME (black) and ring 1 WINDOW (white), the inside FACE
        TESTS_ASSERT_EQUAL(rgbAt(a, 0, 0), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(a, 19, 13), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(a, 1, 1), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(a, 10, 7), face);
        makeSurface(b, 20, 14);
        cSkinDC dcd(b);
        TESTS_ASSERT(painter.drawFrameControl(dcd, cRasterRect(0, 0, 20, 14), SKIN_DFC_BUTTON,
                                              SKIN_DFCS_BUTTONPUSH | SKIN_DFCS_MONO | SKIN_DFCS_PUSHED, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(b, 0, 0), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(b, 19, 13), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(b, 1, 1), (uint32)0xFFFFFF);
        // the same FLAT face, the other painter (Win95 palette): the shadow of its own palette
        cWin95Painter win95;
        cRasterSurface c;
        makeSurface(c, 20, 14);
        cSkinDC dce(c);
        TESTS_ASSERT(win95.drawFrameControl(dce, cRasterRect(0, 0, 20, 14), SKIN_DFC_BUTTON,
                                            SKIN_DFCS_BUTTONPUSH | SKIN_DFCS_FLAT, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(c, 0, 0), win95.palette().getSysColor(16));
        TESTS_ASSERT_EQUAL(rgbAt(c, 10, 7), win95.palette().getSysColor(15));
    }

    // The menu glyphs: white background, black ink; SetSysColors(COLOR_MENU) changes nothing.
    void test_menu()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 13, 13);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 13, 13), SKIN_DFC_MENU, SKIN_DFCS_MENUARROW, NULL));
        int32 black = 0, white = 0;
        for (int32 y = 0; y < 13; y++)
            for (int32 x = 0; x < 13; x++)
            {
                uint32 c = rgbAt(surface, x, y);
                if (c == 0x000000) black++;
                else if (c == 0xFFFFFF) white++;
                else TESTS_ASSERT(false);
            }
        TESTS_ASSERT(black > 0);
        TESTS_ASSERT_EQUAL(black + white, 169);
        // SetSysColors(COLOR_MENU, red): the same pixels
        cMotifPainter painter2;
        painter2.palette().setSysColor(4, 0xFF0000);
        cRasterSurface other;
        makeSurface(other, 13, 13);
        cSkinDC dc2(other);
        TESTS_ASSERT(painter2.drawFrameControl(dc2, cRasterRect(0, 0, 13, 13), SKIN_DFC_MENU, SKIN_DFCS_MENUARROW, NULL));
        TESTS_ASSERT(sameSurface(surface, other));
        // the ARROW is paintArrow RIGHT of size (13 * 4 + 6) / 13 = 4 in black
        cRasterSurface ref;
        makeSurface(ref, 13, 13);
        cSkinDC dc3(ref);
        ref.fillAll(ref.pixelFromRGB(0xFF, 0xFF, 0xFF));
        painter.paintArrow(dc3, cRasterRect(0, 0, 13, 13), MOTIF_ARROW_RIGHT, 4, 0x000000);
        TESTS_ASSERT(sameSurface(surface, ref));
    }

    // A scroll arrow of the bare painter: the FLAT face, then paintArrow of size m / 4 in BTNTEXT.
    void test_scroll_arrow_size()
    {
        cMotifPainter painter;
        cRasterSurface a, b;
        makeSurface(a, 16, 16);
        makeSurface(b, 16, 16);
        cSkinDC dca(a), dcb(b);
        TESTS_ASSERT(painter.drawFrameControl(dca, cRasterRect(0, 0, 16, 16), SKIN_DFC_SCROLL, SKIN_DFCS_SCROLLUP | SKIN_DFCS_FLAT, NULL));
        TESTS_ASSERT(painter.drawEdge(dcb, cRasterRect(0, 0, 16, 16), 0xA, SKIN_BF_RECT | SKIN_BF_FLAT, NULL));
        dcb.fillRect(cRasterRect(2, 2, 14, 14), painter.palette().getSysColor(15));
        painter.paintArrow(dcb, cRasterRect(0, 0, 16, 16), MOTIF_ARROW_UP, 4, painter.palette().getSysColor(18));
        TESTS_ASSERT(sameSurface(a, b));
    }

    // Hooks at their defaults: the shared parts only (no push face without FLAT/MONO, no check, no radio, no grip).
    void test_default_hooks()
    {
        cBarePainter painter;
        const uint32 parts[][2] = { { SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONPUSH }, { SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONCHECK },
                                    { SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONRADIO }, { SKIN_DFC_CAPTION, SKIN_DFCS_CAPTIONCLOSE },
                                    { SKIN_DFC_SCROLL, SKIN_DFCS_SCROLLSIZEGRIP } };
        for (uint32 i = 0; i < sizeof(parts) / sizeof(parts[0]); i++)
        {
            cRasterSurface surface;
            makeSurface(surface, 20, 20);
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 16, 16), parts[i][0], parts[i][1], NULL));
            TESTS_ASSERT_EQUAL(countTouched(surface), 0);
        }
    }

    // DC state untouched; a 2^27 square of every type completes in 50 ms.
    void test_huge_and_state()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 16, 16);
        cSkinDC dc(surface);
        dc.setOrigin(3, 2);
        dc.setForegroundColor(0x123456);
        uint64 t0 = cOS::getMonotonicNanoseconds();
        const uint32 types[] = { SKIN_DFC_BUTTON, SKIN_DFC_BUTTON, SKIN_DFC_BUTTON, SKIN_DFC_CAPTION, SKIN_DFC_SCROLL, SKIN_DFC_MENU };
        const uint32 subs[] = { SKIN_DFCS_BUTTONPUSH | SKIN_DFCS_FLAT, SKIN_DFCS_BUTTONCHECK, SKIN_DFCS_BUTTONRADIO,
                                SKIN_DFCS_CAPTIONCLOSE, SKIN_DFCS_SCROLLUP | SKIN_DFCS_MONO, SKIN_DFCS_MENUARROW };
        for (uint32 i = 0; i < 6; i++)
        {
            cRasterRect adj;
            TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 1 << 27, 1 << 27), types[i], subs[i], &adj));
        }
        TESTS_ASSERT((cOS::getMonotonicNanoseconds() - t0) <= (uint64)50000000);
        TESTS_ASSERT_EQUAL(dc.getOriginX(), (int32)3);
        TESTS_ASSERT_EQUAL(dc.getForegroundColor(), (uint32)0x123456);
    }

    virtual void test()
    {
        test_dispatch_unknown();
        test_adjusted();
        test_square();
        test_masters();
        test_flat_mono_faces();
        test_menu();
        test_scroll_arrow_size();
        test_default_hooks();
        test_huge_and_state();
    }

    virtual cString getName() { return __FILE__; }
};

cTestSkinFrame g_globalTestSkinFrame;
