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
#include "GWS/skinPainter.h"
#include "GWS/Win95Style/win95Paint.h"
#include "tests.h"

/*
 * test_win95Palette.cpp
 *
 * The Win95 palette: the 31 COLOR_* entries of the Win95 palette,
 * setTable, the painter accessors, and the palette of the Win95 painter.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

// The table, in the COLOR_* order, 0x00RRGGBB
const uint32 kExpected[MOTIF_SYSCOLOR_COUNT] = {
    0xC0C0C0, 0x008080, 0x000080, 0x808080, 0xC0C0C0, 0xFFFFFF, 0x000000, 0x000000,
    0x000000, 0xFFFFFF, 0xC0C0C0, 0xC0C0C0, 0x808080, 0x000080, 0xFFFFFF, 0xC0C0C0,
    0x808080, 0x808080, 0x000000, 0xC0C0C0, 0xFFFFFF, 0x000000, 0xC0C0C0, 0x000000,
    0xFFFFE1, 0x000000, 0x000080, 0x000080, 0x808080, 0x000080, 0xC0C0C0 };

} // namespace

class cTestWin95Palette : public cTestObject
{
public:
    void test_table()
    {
        cMotifPalette palette;
        cMotifMetrics metrics;
        gwsSkinDefaults(GWS_SKIN_WIN95, palette, metrics);
        for (uint32 i = 0; i < MOTIF_SYSCOLOR_COUNT; i++)
            TESTS_ASSERT_EQUAL(palette.getSysColor(i), kExpected[i]);
        // Beyond the table: 0, as GetSysColor
        TESTS_ASSERT_EQUAL(palette.getSysColor(31), (uint32)0);
        // COLORREF of a few entries (0x00BBGGRR)
        TESTS_ASSERT_EQUAL(motifRgbToColorRef(palette.getSysColor(2)), (uint32)0x00800000);
        TESTS_ASSERT_EQUAL(motifRgbToColorRef(palette.getSysColor(24)), (uint32)0x00E1FFFF);
    }

    void test_accessors()
    {
        cMotifPalette palette;
        cMotifMetrics metrics;
        gwsSkinDefaults(GWS_SKIN_WIN95, palette, metrics);
        TESTS_ASSERT_EQUAL(palette.base(), (uint32)0x00C0C0C0);
        TESTS_ASSERT_EQUAL(palette.topShadow(), (uint32)0x00FFFFFF);
        TESTS_ASSERT_EQUAL(palette.bottomShadow(), (uint32)0x00808080);
        TESTS_ASSERT_EQUAL(palette.foreground(), (uint32)0x00000000);
        TESTS_ASSERT_EQUAL(palette.select(), (uint32)0x00000080);
        TESTS_ASSERT_EQUAL(palette.trough(), (uint32)0x00C0C0C0);
    }

    void test_setTable()
    {
        cMotifPalette palette;
        cMotifMetrics metrics;
        gwsSkinDefaults(GWS_SKIN_WIN95, palette, metrics);
        const uint32 five[5] = { 0x010101, 0x020202, 0x030303, 0x040404, 0x050505 };
        palette.setTable(five, 5);
        for (uint32 i = 0; i < 5; i++)
            TESTS_ASSERT_EQUAL(palette.getSysColor(i), five[i]);
        for (uint32 i = 5; i < MOTIF_SYSCOLOR_COUNT; i++)
            TESTS_ASSERT_EQUAL(palette.getSysColor(i), kExpected[i]);
        // A count beyond the table is clipped to it
        const uint32 many[40] = { 0 };
        palette.setTable(many, 40);
        for (uint32 i = 0; i < MOTIF_SYSCOLOR_COUNT; i++)
            TESTS_ASSERT_EQUAL(palette.getSysColor(i), (uint32)0);
    }

    void test_painterPalette()
    {
        cMotifPalette expected;
        cMotifMetrics metrics;
        gwsSkinDefaults(GWS_SKIN_WIN95, expected, metrics);
        cWin95Painter painter;
        TESTS_ASSERT(painter.kind() == GWS_SKIN_WIN95);
        for (uint32 i = 0; i < MOTIF_SYSCOLOR_COUNT; i++)
            TESTS_ASSERT_EQUAL(painter.palette().getSysColor(i), expected.getSysColor(i));
        // The Win95 palette differs from the Motif one (the base color is the same)
        cMotifPalette motif;
        TESTS_ASSERT(motif.topShadow() != painter.palette().topShadow());
    }

    virtual void test()
    {
        test_table();
        test_accessors();
        test_setTable();
        test_painterPalette();
    }
    virtual cString getName() { return __FILE__; }
};

cTestWin95Palette g_globalTestWin95Palette;
