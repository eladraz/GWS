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
 * test_skinFrameMotif.cpp
 *
 * The Motif push face, check box and radio button of DrawFrameControl. At 13 pixels the check box and the
 * radio button equal the paintCheck and paintRadio indicators.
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

// The pixels of the box (x0, y0, x0 + w, y0 + h) of two surfaces are equal
bool sameBox(const cRasterSurface& a, const cRasterSurface& b, int32 x0, int32 y0, int32 w, int32 h)
{
    for (int32 y = y0; y < y0 + h; y++)
        for (int32 x = x0; x < x0 + w; x++)
            if (rgbAt(a, x, y) != rgbAt(b, x, y))
                return false;
    return true;
}

} // namespace

class cTestSkinFrameMotif : public cTestObject
{
public:
    // The push face: raised, pushed and checked, the hand pixels.
    void test_push_face()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 20, 14);
        cSkinDC dc(surface);
        makeSurface(surface, 20, 14);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 20, 14), SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONPUSH, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xDADADA);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 19, 0), (uint32)0x818181);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), (uint32)0xDADADA);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 18, 12), (uint32)0x818181);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 10, 7), (uint32)0xC0C0C0);

        makeSurface(surface, 20, 14);
        cSkinDC dc2(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc2, cRasterRect(0, 0, 20, 14), SKIN_DFC_BUTTON,
                                              SKIN_DFCS_BUTTONPUSH | SKIN_DFCS_PUSHED, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0x818181);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 19, 13), (uint32)0xDADADA);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 10, 7), (uint32)0xA4A4A4);

        // checked push face: the checker of ts and base inside (the parity of the surface)
        makeSurface(surface, 20, 14);
        cSkinDC dc3(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc3, cRasterRect(0, 0, 20, 14), SKIN_DFC_BUTTON,
                                              SKIN_DFCS_BUTTONPUSH | SKIN_DFCS_CHECKED, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0x818181);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), (uint32)0xDADADA);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 2), (uint32)0xC0C0C0);

        // a scroll face ignores CHECKED: raised, base inside
        makeSurface(surface, 16, 16);
        cSkinDC dc4(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc4, cRasterRect(0, 0, 16, 16), SKIN_DFC_SCROLL,
                                              SKIN_DFCS_SCROLLLEFT | SKIN_DFCS_CHECKED, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), (uint32)0xC0C0C0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xDADADA);
    }

    // The check box at 13 (hand values).
    void test_check_hand()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 13, 13);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 13, 13), SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONCHECK, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xDADADA);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 0), (uint32)0x818181);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 6), (uint32)0xC0C0C0);

        makeSurface(surface, 13, 13);
        cSkinDC dc2(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc2, cRasterRect(0, 0, 13, 13), SKIN_DFC_BUTTON,
                                              SKIN_DFCS_BUTTONCHECK | SKIN_DFCS_CHECKED, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0x818181);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), (uint32)0xA4A4A4);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 5), (uint32)0x000000);
    }

    // The radio button at 13 (hand values), and the mask.
    void test_radio_hand()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        makeSurface(surface, 13, 13);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 13, 13), SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONRADIO, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 0), (uint32)0xDADADA);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 6), (uint32)0x818181);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 6), (uint32)0xC0C0C0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), MAGENTA);

        makeSurface(surface, 13, 13);
        cSkinDC dc2(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc2, cRasterRect(0, 0, 13, 13), SKIN_DFC_BUTTON,
                                              SKIN_DFCS_BUTTONRADIO | SKIN_DFCS_CHECKED, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 0), (uint32)0x818181);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 6), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 3), (uint32)0xA4A4A4);

        // RADIOMASK: white square, the 85 pixels of the diamond of radius 6 black
        makeSurface(surface, 13, 13);
        cSkinDC dc3(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc3, cRasterRect(0, 0, 13, 13), SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONRADIOMASK, NULL));
        int32 black = 0;
        for (int32 y = 0; y < 13; y++)
            for (int32 x = 0; x < 13; x++)
            {
                uint32 c = rgbAt(surface, x, y);
                TESTS_ASSERT(c == 0x000000 || c == 0xFFFFFF);
                if (c == 0x000000)
                    black++;
            }
        TESTS_ASSERT_EQUAL(black, 85);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 0), (uint32)0x000000);
    }

    // At 13 the check box equals paintCheck's indicator, for every state of the mapping.
    void test_check_identity()
    {
        cMotifPainter painter;
        struct cCase { uint32 dfc; uint32 motif; };
        const cCase cases[] = {
            { SKIN_DFCS_BUTTONCHECK, MOTIF_ST_NORMAL },
            { SKIN_DFCS_BUTTONCHECK | SKIN_DFCS_CHECKED, MOTIF_ST_CHECKED },
            { SKIN_DFCS_BUTTON3STATE | SKIN_DFCS_CHECKED, MOTIF_ST_INDETERMINATE },
            { SKIN_DFCS_BUTTONCHECK | SKIN_DFCS_PUSHED, MOTIF_ST_PRESSED },
            { SKIN_DFCS_BUTTONCHECK | SKIN_DFCS_INACTIVE, MOTIF_ST_DISABLED },
            { SKIN_DFCS_BUTTONCHECK | SKIN_DFCS_CHECKED | SKIN_DFCS_INACTIVE, MOTIF_ST_CHECKED | MOTIF_ST_DISABLED },
            { SKIN_DFCS_BUTTONCHECK | SKIN_DFCS_PUSHED | SKIN_DFCS_CHECKED, MOTIF_ST_PRESSED | MOTIF_ST_CHECKED },
        };
        for (uint32 i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
        {
            cRasterSurface ours, theirs;
            makeSurface(ours, 13, 13);
            makeSurface(theirs, 13, 13);
            cSkinDC dcOurs(ours), dcTheirs(theirs);
            TESTS_ASSERT(painter.drawFrameControl(dcOurs, cRasterRect(0, 0, 13, 13), SKIN_DFC_BUTTON, cases[i].dfc, NULL));
            painter.paintCheck(dcTheirs, cRasterRect(0, 0, 13, 13), cases[i].motif, NULL, 0);
            TESTS_ASSERT(sameBox(ours, theirs, 0, 0, 13, 13));
        }
    }

    // At 13 the radio button equals paintRadio's indicator.
    void test_radio_identity()
    {
        cMotifPainter painter;
        struct cCase { uint32 dfc; uint32 motif; };
        const cCase cases[] = {
            { SKIN_DFCS_BUTTONRADIO, MOTIF_ST_NORMAL },
            { SKIN_DFCS_BUTTONRADIO | SKIN_DFCS_CHECKED, MOTIF_ST_CHECKED },
            { SKIN_DFCS_BUTTONRADIO | SKIN_DFCS_PUSHED, MOTIF_ST_PRESSED },
            { SKIN_DFCS_BUTTONRADIO | SKIN_DFCS_INACTIVE, MOTIF_ST_DISABLED },
            { SKIN_DFCS_BUTTONRADIO | SKIN_DFCS_CHECKED | SKIN_DFCS_INACTIVE, MOTIF_ST_CHECKED | MOTIF_ST_DISABLED },
        };
        for (uint32 i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
        {
            cRasterSurface ours, theirs;
            makeSurface(ours, 13, 13);
            makeSurface(theirs, 13, 13);
            cSkinDC dcOurs(ours), dcTheirs(theirs);
            TESTS_ASSERT(painter.drawFrameControl(dcOurs, cRasterRect(0, 0, 13, 13), SKIN_DFC_BUTTON, cases[i].dfc, NULL));
            painter.paintRadio(dcTheirs, cRasterRect(0, 0, 13, 13), cases[i].motif, NULL, 0);
            TESTS_ASSERT(sameBox(ours, theirs, 0, 0, 13, 13));
        }
    }

    // FLAT check box: DrawEdge(SUNKEN, FLAT) over the base or the select colour, the glyph as the Motif rule.
    void test_flat_check()
    {
        cMotifPainter painter;
        cRasterSurface ours, theirs;
        makeSurface(ours, 13, 13);
        makeSurface(theirs, 13, 13);
        cSkinDC dcOurs(ours), dcTheirs(theirs);
        TESTS_ASSERT(painter.drawFrameControl(dcOurs, cRasterRect(0, 0, 13, 13), SKIN_DFC_BUTTON,
                                              SKIN_DFCS_BUTTONCHECK | SKIN_DFCS_FLAT, NULL));
        theirs.fillAll(theirs.pixelFromRGB(0xC0, 0xC0, 0xC0));
        TESTS_ASSERT(painter.drawEdge(dcTheirs, cRasterRect(0, 0, 13, 13), 0xA, SKIN_BF_RECT | SKIN_BF_FLAT, NULL));
        TESTS_ASSERT(sameBox(ours, theirs, 0, 0, 13, 13));
    }

    virtual void test()
    {
        test_push_face();
        test_check_hand();
        test_radio_hand();
        test_check_identity();
        test_radio_identity();
        test_flat_check();
    }

    virtual cString getName() { return __FILE__; }
};

cTestSkinFrameMotif g_globalTestSkinFrameMotif;
