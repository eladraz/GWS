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
 * test_motifPaintApi.cpp
 *
 * Compile and inline-logic test of the Motif painter headers (GWS/skinDC.h, GWS/MotifStyle/motifPalette.h,
 * motifMetrics.h, motifPaint.h): enum values, structure defaults, the inline palette accessors
 * and the COLORREF helpers. It calls nothing that lives in the library (the runtime tests are
 * test_motifPaint*.cpp); the CMake test target links the library anyway.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/skinDC.h"
#include "GWS/MotifStyle/motifPalette.h"
#include "GWS/MotifStyle/motifMetrics.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "tests.h"

class cTestMotifPaintApi : public cTestObject
{
public:
    void test_palette_constants()
    {
        TESTS_ASSERT_EQUAL((int)MOTIF_COLOR_BTNFACE, 15);
        TESTS_ASSERT_EQUAL((int)MOTIF_COLOR_BTNSHADOW, 16);
        TESTS_ASSERT_EQUAL((int)MOTIF_COLOR_BTNHIGHLIGHT, 20);
        TESTS_ASSERT_EQUAL((int)MOTIF_COLOR_MENUBAR, 30);
        TESTS_ASSERT_EQUAL((int)MOTIF_SYSCOLOR_COUNT, 31);
        TESTS_ASSERT_EQUAL((uint32)MOTIF_DEFAULT_BASE, (uint32)0x00C0C0C0);
        TESTS_ASSERT_EQUAL(motifRgbToColorRef(0x00112233), (uint32)0x00332211);
        TESTS_ASSERT_EQUAL(motifColorRefToRgb(0x00332211), (uint32)0x00112233);
    }

    void test_flags()
    {
        // All state bits are distinct single bits
        uint32 all[] = { MOTIF_ST_PRESSED, MOTIF_ST_DISABLED, MOTIF_ST_FOCUSED, MOTIF_ST_DEFAULT,
                         MOTIF_ST_CHECKED, MOTIF_ST_INDETERMINATE, MOTIF_ST_HOT, MOTIF_ST_SELECTED,
                         MOTIF_ST_ACTIVE, MOTIF_ST_FLAT, MOTIF_ST_HIDEPREFIX, MOTIF_ST_XOR,
                         MOTIF_ST_POPOUT, MOTIF_ST_NOBORDER, MOTIF_ST_LEFTTEXT };
        uint32 seen = 0;
        for (uint i = 0; i < sizeof(all) / sizeof(all[0]); i++)
        {
            TESTS_ASSERT_EQUAL(all[i] & (all[i] - 1), (uint32)0);
            TESTS_ASSERT_EQUAL(seen & all[i], (uint32)0);
            seen |= all[i];
        }
        TESTS_ASSERT_EQUAL((int)MOTIF_ST_NORMAL, 0);
    }

    void test_defaults()
    {
        cMotifCaption cap;
        TESTS_ASSERT(cap.active && cap.hasSysMenu && cap.hasMinimize && cap.hasMaximize && cap.hasClose);
        TESTS_ASSERT(!cap.maximized);
        TESTS_ASSERT_EQUAL((int)cap.pressed, (int)MOTIF_CAP_NONE);
        TESTS_ASSERT(cap.title == NULL);

        cMotifScrollInfo sb;
        TESTS_ASSERT(sb.vertical && !sb.disabled);
        TESTS_ASSERT_EQUAL((int)sb.pressed, (int)MOTIF_SB_NONE);
        TESTS_ASSERT_EQUAL(sb.page, (int32)0);

        cMotifTrackbar tb;
        TESTS_ASSERT(!tb.vertical);
        TESTS_ASSERT_EQUAL(tb.maxPos, (int32)100);
        TESTS_ASSERT_EQUAL(tb.tickFreq, (int32)0);

        cMotifMenuItem item;
        TESTS_ASSERT(!item.inBar && !item.subMenu && item.text == NULL);

        cMotifGlyph glyph;
        TESTS_ASSERT(glyph.image == NULL && glyph.mask == NULL && !glyph.useKey);
    }

    void test_surfaceUse()
    {
        // The DC and the painters compile; the signatures exist (nothing is called: the
        // behaviour is tested by the other test_motifPaint*.cpp files)
        TESTS_ASSERT_EQUAL((int)cSkinDC::LINE_NULL, 5);
        TESTS_ASSERT_EQUAL((int)cSkinDC::LINE_DASH, 1);
        void (cSkinDC::*w)(uint32) = &cSkinDC::setLineWidth;
        TESTS_ASSERT(w != NULL);
        void (cMotifPainter::*p1)(cSkinDC&, const cRasterRect&, uint32, const char16*, uint32) const =
            &cMotifPainter::paintPushButton;
        TESTS_ASSERT(p1 != NULL);
        void (cMotifPainter::*p2)(cSkinDC&, const cRasterRect&, const cMotifScrollInfo&) const =
            &cMotifPainter::paintScrollBar;
        TESTS_ASSERT(p2 != NULL);
    }

    virtual void test()
    {
        test_palette_constants();
        test_flags();
        test_defaults();
        test_surfaceUse();
    }

    virtual cString getName() { return __FILE__; }
};

cTestMotifPaintApi g_globalTestMotifPaintApi;
