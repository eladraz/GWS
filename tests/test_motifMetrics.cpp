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
 * test_motifMetrics.cpp
 *
 * The Motif metrics (defaults, getSystemMetric mapping, ncBorder).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/MotifStyle/motifMetrics.h"
#include "tests.h"

class cTestMotifMetrics : public cTestObject
{
public:
    void test_defaults()
    {
        cMotifMetrics m;
        TESTS_ASSERT_EQUAL(m.shadowThickness, 2);
        TESTS_ASSERT_EQUAL(m.thinShadow, 1);
        TESTS_ASSERT_EQUAL(m.edgeWidth, 2);
        TESTS_ASSERT_EQUAL(m.frameWidth, 4);
        TESTS_ASSERT_EQUAL(m.dlgFrameWidth, 3);
        TESTS_ASSERT_EQUAL(m.borderWidth, 1);
        TESTS_ASSERT_EQUAL(m.captionHeight, 20);
        TESTS_ASSERT_EQUAL(m.captionButton, 16);
        TESTS_ASSERT_EQUAL(m.captionButtonGap, 2);
        TESTS_ASSERT_EQUAL(m.smallCaptionHeight, 16);
        TESTS_ASSERT_EQUAL(m.minTrackWidth, 112);
        TESTS_ASSERT_EQUAL(m.minTrackHeight, 28);
        TESTS_ASSERT_EQUAL(m.menuBarHeight, 20);
        TESTS_ASSERT_EQUAL(m.menuItemHeight, 20);
        TESTS_ASSERT_EQUAL(m.menuSeparatorHeight, 6);
        TESTS_ASSERT_EQUAL(m.menuTextPadX, 8);
        TESTS_ASSERT_EQUAL(m.menuCheckWidth, 20);
        TESTS_ASSERT_EQUAL(m.menuArrowWidth, 16);
        TESTS_ASSERT_EQUAL(m.menuCheckSize, 13);
        TESTS_ASSERT_EQUAL(m.popupBorder, 2);
        TESTS_ASSERT_EQUAL(m.scrollWidth, 16);
        TESTS_ASSERT_EQUAL(m.scrollArrow, 16);
        TESTS_ASSERT_EQUAL(m.scrollMinThumb, 12);
        TESTS_ASSERT_EQUAL(m.checkBoxSize, 13);
        TESTS_ASSERT_EQUAL(m.checkTextGap, 6);
        TESTS_ASSERT_EQUAL(m.pressedTextOffset, 1);
        TESTS_ASSERT_EQUAL(m.defaultFrame, 1);
        TESTS_ASSERT_EQUAL(m.focusInset, 3);
        TESTS_ASSERT_EQUAL(m.focusLabelPad, 1);
        TESTS_ASSERT_EQUAL(m.groupBoxTitleX, 8);
        TESTS_ASSERT_EQUAL(m.comboArrowWidth, 16);
        TESTS_ASSERT_EQUAL(m.statusPaneHeight, 20);
        TESTS_ASSERT_EQUAL(m.statusTextPad, 3);
        TESTS_ASSERT_EQUAL(m.sizeGripSize, 15);
        TESTS_ASSERT_EQUAL(m.toolbarButtonPad, 3);
        TESTS_ASSERT_EQUAL(m.toolbarSepWidth, 8);
        TESTS_ASSERT_EQUAL(m.trackChannel, 4);
        TESTS_ASSERT_EQUAL(m.trackThumbLong, 11);
        TESTS_ASSERT_EQUAL(m.trackThumbShort, 20);
        TESTS_ASSERT_EQUAL(m.trackTickLength, 3);
        TESTS_ASSERT_EQUAL(m.iconSize, 32);
        TESTS_ASSERT_EQUAL(m.smallIconSize, 16);
        TESTS_ASSERT_EQUAL(m.cursorSize, 32);
        TESTS_ASSERT_EQUAL(m.dragSize, 4);
        TESTS_ASSERT_EQUAL(m.doubleClickSize, 4);
        // The cell and rule fields: the Motif values
        TESTS_ASSERT_EQUAL(m.captionCellWidth, 16);
        TESTS_ASSERT_EQUAL(m.captionCellHeight, 16);
        TESTS_ASSERT_EQUAL(m.captionRuleRows, 0);
        TESTS_ASSERT_EQUAL(m.smallCellWidth, 14);
        TESTS_ASSERT_EQUAL(m.smallCellHeight, 14);
        TESTS_ASSERT_EQUAL(m.menuCellSize, 16);
        TESTS_ASSERT_EQUAL(m.menuBarRuleRows, 0);
        TESTS_ASSERT_EQUAL(m.thumbMetric, 12);
    }

    void test_systemMetric()
    {
        cMotifMetrics m;
        struct cRow { uint32 index; int32 value; };
        const cRow rows[] = {
            { 2, 16 }, { 3, 16 }, { 4, 20 }, { 5, 1 }, { 7, 3 }, { 9, 12 }, { 15, 20 }, { 30, 16 },
            { 32, 4 }, { 45, 2 }, { 49, 16 }, { 51, 16 }, { 52, 14 }, { 71, 13 }, { 36, 4 }, { 68, 4 },
            { 20, 16 }, { 21, 16 }, { 10, 12 }, { 53, 14 }, { 34, 112 }, { 35, 28 }, { 55, 16 },
            { 31, 16 }, { 54, 16 }, { 28, 112 }, { 29, 28 }, { 51, 16 } };
        for (uint32 i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        {
            int32 value = 0;
            TESTS_ASSERT(m.getSystemMetric(rows[i].index, value));
            TESTS_ASSERT_EQUAL(value, rows[i].value);
        }
        // Not skin metrics: false, value untouched
        const uint32 unknown[] = { 0, 1, 16, 19, 999 };
        for (uint32 i = 0; i < sizeof(unknown) / sizeof(unknown[0]); i++)
        {
            int32 value = 12345;
            TESTS_ASSERT(!m.getSystemMetric(unknown[i], value));
            TESTS_ASSERT_EQUAL(value, (int32)12345);
        }
    }

    void test_ncBorder()
    {
        cMotifMetrics m;
        TESTS_ASSERT_EQUAL(m.ncBorder(true, false, false, false), 4);
        TESTS_ASSERT_EQUAL(m.ncBorder(false, true, false, false), 3);
        TESTS_ASSERT_EQUAL(m.ncBorder(false, false, true, false), 1);
        TESTS_ASSERT_EQUAL(m.ncBorder(false, false, false, true), 2);
        TESTS_ASSERT_EQUAL(m.ncBorder(true, false, false, true), 6);
        TESTS_ASSERT_EQUAL(m.ncBorder(false, false, false, false), 0);
    }

    virtual void test()
    {
        test_defaults();
        test_systemMetric();
        test_ncBorder();
    }

    virtual cString getName() { return __FILE__; }
};

cTestMotifMetrics g_globalTestMotifMetrics;
