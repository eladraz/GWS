/*
 * Copyright (c) 2026, Elad Raz. All rights reserved.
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
 * test_modernPopupToolbar.cpp
 *
 * Test popup row hit/navigation rules, script-dialog button and prompt edge
 * cases, toolbar priority overflow and field geometry, and public DPI scaling.
 * Assertions use public behavior rather than renderer-private state.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/array.h"
#include "GWS/keycode.h"
#include "GWS/popupMenu.h"
#include "GWS/toolBar.h"
#include "GWS/ModernStyle/style.h"
#include "tests.h"

class cTestModernPopupToolbar : public cTestObject
{
public:
    void test_popupNavigationAndDialogs()
    {
        cArray<cPopupMenu::cItem> items;
        items.append(cPopupMenu::cItem(XSTL_STRING("Open"), XSTL_STRING("Ctrl+O")));
        items.append(cPopupMenu::cItem(XSTL_STRING("Unavailable"), cString(), false));
        items.append(cPopupMenu::cItem(XSTL_STRING("Save"), XSTL_STRING("Ctrl+S"), true, true));
        items.append(cPopupMenu::cItem(XSTL_STRING("Close")));

        const gint row = cPopupMenu::rowHeight();
        uint index = 99;
        TESTS_ASSERT(cPopupMenu::hitTest(items, 0, 3, 10, 20, 180, 10, 20, index));
        TESTS_ASSERT_EQUAL(index, (uint)0);
        TESTS_ASSERT(cPopupMenu::hitTest(items, 1, 3, 10, 20, 180, 12, 20 + row, index));
        TESTS_ASSERT_EQUAL(index, (uint)2);
        TESTS_ASSERT(!cPopupMenu::hitTest(items, 1, 3, 10, 20, 180, 9, 20 + row, index));
        TESTS_ASSERT(cPopupMenu::hitTest(items, 1, 3, 10, 20, 180, 189, 20, index));
        TESTS_ASSERT(!cPopupMenu::hitTest(items, 1, 3, 10, 20, 180, 190, 20, index));

        uint selected = (uint)-1;
        uint first = 0;
        cPopupMenu::move(items, 1, selected, first, 2);
        TESTS_ASSERT_EQUAL(selected, (uint)0);
        cPopupMenu::move(items, 1, selected, first, 2);
        TESTS_ASSERT_EQUAL(selected, (uint)2);
        TESTS_ASSERT_EQUAL(first, (uint)1);
        cPopupMenu::move(items, -1, selected, first, 2);
        TESTS_ASSERT_EQUAL(selected, (uint)0);
        TESTS_ASSERT_EQUAL(first, (uint)0);

        const gint width = 400;
        const cModernStyle& style = cModernStyle::current();
        TESTS_ASSERT(cDialog::hitButton(width / 2 + style.px(20), style.px(120), width, true)
                     == cDialog::ACCEPT_BUTTON);
        TESTS_ASSERT(cDialog::hitButton(width / 2 - style.px(40), style.px(120), width, true)
                     == cDialog::CANCEL_BUTTON);
        TESTS_ASSERT(cDialog::hitButton(width / 2 - style.px(40), style.px(120), width, false)
                     == cDialog::NO_BUTTON);
        TESTS_ASSERT(cDialog::hitButton(width / 2 + style.px(20), style.px(142), width, true)
                     == cDialog::NO_BUTTON);

        cString answer(XSTL_STRING("initial"));
        bool replace = true;
        TESTS_ASSERT(cDialog::editPrompt('x', answer, replace, 3));
        TESTS_ASSERT(answer == XSTL_STRING("x"));
        TESTS_ASSERT(!replace);
        TESTS_ASSERT(cDialog::editPrompt(0xd83d, answer, replace, 3));
        TESTS_ASSERT(cDialog::editPrompt(0xde00, answer, replace, 3));
        TESTS_ASSERT_EQUAL(answer.length(), (uint)3);
        TESTS_ASSERT(!cDialog::editPrompt('y', answer, replace, 3));
        TESTS_ASSERT_EQUAL(answer.length(), (uint)3);
        TESTS_ASSERT(cDialog::editPrompt(GWS_VK_BACK, answer, replace, 3));
        TESTS_ASSERT(answer == XSTL_STRING("x"));
    }

    void test_toolbarOverflowAndDpi()
    {
        cModernStyle lowDensity(false, 72);
        cModernStyle highDensity(false, 384);
        TESTS_ASSERT_EQUAL(lowDensity.px(100), (gint)75);
        TESTS_ASSERT_EQUAL(highDensity.px(100), (gint)400);
        TESTS_ASSERT_EQUAL(cModernStyle(false, 24).px(96), (gint)72);
        TESTS_ASSERT_EQUAL(cModernStyle(false, 500).px(96), (gint)384);

        cModernStyle::configure(false, 96);
        TESTS_ASSERT_EQUAL(cPopupMenu::rowHeight(), (gint)32);
        cToolBar toolbar;
        toolbar.setFieldMinimum(20);
        toolbar.addAction(101, GWS_TOOLBAR_GLYPH_BACK, XSTL_STRING("Back"), NULL,
                          NULL, GWS_TOOLBAR_LEADING, 0, 0);
        toolbar.addAction(202, GWS_TOOLBAR_GLYPH_RELOAD, XSTL_STRING("Reload"), NULL,
                          NULL, GWS_TOOLBAR_LEADING, 0, 10);
        toolbar.addAction(303, GWS_TOOLBAR_GLYPH_HOME, XSTL_STRING("Home"), NULL,
                          NULL, GWS_TOOLBAR_TRAILING, 0, 5);

        const cRect narrow(10, 20, 140, 60);
        const cRect field = toolbar.getFieldRect(narrow);
        TESTS_ASSERT(toolbar.isActionOverflowed(0));
        TESTS_ASSERT(!toolbar.isActionOverflowed(1));
        TESTS_ASSERT(toolbar.isActionOverflowed(2));
        TESTS_ASSERT(field.getBottomRightX() > field.getUpperLeftX());
        TESTS_ASSERT(field.getUpperLeftY() >= narrow.getUpperLeftY());
        TESTS_ASSERT_EQUAL(toolbar.commandAt(narrow, cPoint(20, 30)), (gint)202);
        TESTS_ASSERT_EQUAL(toolbar.commandAt(narrow, cPoint(122, 30)), (gint)0);
        TESTS_ASSERT_EQUAL(toolbar.commandAt(narrow, cPoint(140, 30)), (gint)-1);
        TESTS_ASSERT(toolbar.toolTipForCommand(101) == XSTL_STRING("Back"));
        TESTS_ASSERT(toolbar.toolTipForCommand(999).length() == 0);

        cModernStyle::configure(true, 144);
        TESTS_ASSERT_EQUAL(cPopupMenu::rowHeight(), (gint)48);
        const cRect scaledField = toolbar.getFieldRect(narrow);
        TESTS_ASSERT(scaledField.getBottomRightX() > scaledField.getUpperLeftX());
        cModernStyle::configure(false, 96);
    }

    virtual void test()
    {
        test_popupNavigationAndDialogs();
        test_toolbarOverflowAndDpi();
    }

    virtual cString getName() { return __FILE__; }
};

cTestModernPopupToolbar g_globalTestModernPopupToolbar;
