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
 * test_skinFrameWin95.cpp
 *
 * The Win95 push face, check box and radio button of DrawFrameControl. At 13 pixels the check box and the
 * radio button equal paintCheck and paintRadio.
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

// The 13 x 13 box of a check or radio: DrawFrameControl (square at the origin) equals the paintCheck or paintRadio indicator
bool sameBox(const cRasterSurface& a, const cRasterSurface& b, int32 w, int32 h)
{
    for (int32 y = 0; y < h; y++)
        for (int32 x = 0; x < w; x++)
            if (rgbAt(a, x, y) != rgbAt(b, x, y))
                return false;
    return true;
}

} // namespace

class cTestSkinFrameWin95 : public cTestObject
{
public:
    // The push face (hand values, 20 x 14)
    void test_push_face()
    {
        cWin95Painter painter;
        cRasterSurface surface;
        makeSurface(surface, 20, 14);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 20, 14), SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONPUSH, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 19, 0), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), (uint32)0xC0C0C0);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 18, 12), (uint32)0x808080);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 10, 7), (uint32)0xC0C0C0);

        makeSurface(surface, 20, 14);
        cSkinDC dc2(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc2, cRasterRect(0, 0, 20, 14), SKIN_DFC_BUTTON,
                                              SKIN_DFCS_BUTTONPUSH | SKIN_DFCS_PUSHED, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 19, 13), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 1, 1), (uint32)0x808080);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 18, 12), (uint32)0xC0C0C0);

        // checked: the edges as pushed, the checker of hilight and face at an even origin
        makeSurface(surface, 20, 14);
        cSkinDC dc3(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc3, cRasterRect(0, 0, 20, 14), SKIN_DFC_BUTTON,
                                              SKIN_DFCS_BUTTONPUSH | SKIN_DFCS_CHECKED, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 2, 2), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 2), (uint32)0xC0C0C0);
    }

    // The check box equals paintCheck at 13 for the states of the mapping
    void test_check_identity()
    {
        cWin95Painter painter;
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
            TESTS_ASSERT(sameBox(ours, theirs, 13, 13));
        }
    }

    // The radio button equals paintRadio at 13 for the states of the mapping
    void test_radio_identity()
    {
        cWin95Painter painter;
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
            TESTS_ASSERT(sameBox(ours, theirs, 13, 13));
        }
    }

    // The radio mask: white square, the black disc; the corner outside the disc is white
    void test_radio_mask()
    {
        cWin95Painter painter;
        cRasterSurface surface;
        makeSurface(surface, 13, 13);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 13, 13), SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONRADIOMASK, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 12, 12), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 6, 0), (uint32)0x000000);
    }

    // A non-square check (20 x 13): the box at (3, 0) with its shadow edge; the pixels outside the square untouched
    void test_check_non_square()
    {
        cWin95Painter painter;
        cRasterSurface surface;
        makeSurface(surface, 20, 13);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawFrameControl(dc, cRasterRect(0, 0, 20, 13), SKIN_DFC_BUTTON, SKIN_DFCS_BUTTONCHECK, NULL));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 3, 0), (uint32)0x808080);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xFF00FF);
    }

    virtual void test()
    {
        test_push_face();
        test_check_identity();
        test_radio_identity();
        test_radio_mask();
        test_check_non_square();
    }

    virtual cString getName() { return __FILE__; }
};

cTestSkinFrameWin95 g_globalTestSkinFrameWin95;
