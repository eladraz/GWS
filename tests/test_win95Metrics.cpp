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
#include "GWS/MotifStyle/motifMetrics.h"
#include "tests.h"

/*
 * test_win95Metrics.cpp
 *
 * The Win95 metrics: every field of the Win95 metrics
 * and the GetSystemMetrics rows the skin answers, through gwsSkinDefaults(GWS_SKIN_WIN95).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

class cTestWin95Metrics : public cTestObject
{
public:
    static void win95(cMotifMetrics& m)
    {
        cMotifPalette palette;
        gwsSkinDefaults(GWS_SKIN_WIN95, palette, m);
    }

    void test_fields()
    {
        cMotifMetrics m;
        win95(m);
        TESTS_ASSERT_EQUAL(m.frameWidth, 4);
        TESTS_ASSERT_EQUAL(m.dlgFrameWidth, 3);
        TESTS_ASSERT_EQUAL(m.borderWidth, 1);
        TESTS_ASSERT_EQUAL(m.edgeWidth, 2);
        TESTS_ASSERT_EQUAL(m.captionHeight, 19);
        TESTS_ASSERT_EQUAL(m.captionRuleRows, 1);
        TESTS_ASSERT_EQUAL(m.captionButton, 16);
        TESTS_ASSERT_EQUAL(m.captionButtonGap, 2);
        TESTS_ASSERT_EQUAL(m.captionCellWidth, 18);
        TESTS_ASSERT_EQUAL(m.captionCellHeight, 18);
        TESTS_ASSERT_EQUAL(m.smallCaptionHeight, 16);
        TESTS_ASSERT_EQUAL(m.smallCellWidth, 13);
        TESTS_ASSERT_EQUAL(m.smallCellHeight, 15);
        TESTS_ASSERT_EQUAL(m.menuBarHeight, 19);
        TESTS_ASSERT_EQUAL(m.menuBarRuleRows, 1);
        TESTS_ASSERT_EQUAL(m.menuCellSize, 18);
        TESTS_ASSERT_EQUAL(m.menuItemHeight, 18);
        TESTS_ASSERT_EQUAL(m.menuSeparatorHeight, 8);
        TESTS_ASSERT_EQUAL(m.menuTextPadX, 6);
        TESTS_ASSERT_EQUAL(m.menuCheckWidth, 18);
        TESTS_ASSERT_EQUAL(m.menuArrowWidth, 16);
        TESTS_ASSERT_EQUAL(m.menuCheckSize, 13);
        TESTS_ASSERT_EQUAL(m.popupBorder, 3);
        TESTS_ASSERT_EQUAL(m.scrollWidth, 16);
        TESTS_ASSERT_EQUAL(m.scrollArrow, 16);
        TESTS_ASSERT_EQUAL(m.scrollMinThumb, 8);
        TESTS_ASSERT_EQUAL(m.thumbMetric, 16);
        TESTS_ASSERT_EQUAL(m.minTrackWidth, 112);
        TESTS_ASSERT_EQUAL(m.minTrackHeight, 27);
        TESTS_ASSERT_EQUAL(m.shadowThickness, 2);
        TESTS_ASSERT_EQUAL(m.thinShadow, 1);
        TESTS_ASSERT_EQUAL(m.checkBoxSize, 13);
        TESTS_ASSERT_EQUAL(m.checkTextGap, 4);
        TESTS_ASSERT_EQUAL(m.focusInset, 4);
        TESTS_ASSERT_EQUAL(m.iconSize, 32);
        TESTS_ASSERT_EQUAL(m.doubleClickSize, 4);
    }

    void test_systemMetric()
    {
        cMotifMetrics m;
        win95(m);
        struct cRow { uint32 index; int32 value; };
        const cRow rows[] = {
            { 4, 19 }, { 30, 18 }, { 31, 18 }, { 52, 13 }, { 53, 15 }, { 9, 16 }, { 10, 16 }, { 15, 19 },
            { 28, 112 }, { 29, 27 }, { 34, 112 }, { 35, 27 }, { 54, 18 }, { 51, 16 }, { 2, 16 }, { 20, 16 },
            { 32, 4 }, { 7, 3 }, { 5, 1 }, { 45, 2 }, { 71, 13 } };
        for (uint32 i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        {
            int32 value = 0;
            TESTS_ASSERT(m.getSystemMetric(rows[i].index, value));
            TESTS_ASSERT_EQUAL(value, rows[i].value);
        }
    }

    void test_ncBorder()
    {
        cMotifMetrics m;
        win95(m);
        TESTS_ASSERT_EQUAL(m.ncBorder(true, false, false, false), 4);
        TESTS_ASSERT_EQUAL(m.ncBorder(false, true, false, false), 3);
        TESTS_ASSERT_EQUAL(m.ncBorder(false, false, true, false), 1);
        TESTS_ASSERT_EQUAL(m.ncBorder(false, false, false, true), 2);
        TESTS_ASSERT_EQUAL(m.ncBorder(true, false, false, true), 6);
    }

    virtual void test()
    {
        test_fields();
        test_systemMetric();
        test_ncBorder();
    }
    virtual cString getName() { return __FILE__; }
};

cTestWin95Metrics g_globalTestWin95Metrics;
