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
 * test_modernSearchBox.cpp
 *
 * Exercise the public search editor model with caret and selection edits,
 * UTF-16 surrogate pairs, the default length boundary, suggestions and
 * submit/cancel key results. No paint context or native window is required.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/keycode.h"
#include "GWS/searchBox.h"
#include "tests.h"

class cTestModernSearchBox : public cTestObject
{
public:
    void test_caretSelectionAndUnicode()
    {
        cSearchBox box;
        TESTS_ASSERT(box.replace(XSTL_STRING("ab")));
        TESTS_ASSERT_EQUAL(box.cursor, (uint)2);
        TESTS_ASSERT(box.handleKey(GWS_VK_LEFT) == cSearchBox::KeyChanged);
        TESTS_ASSERT_EQUAL(box.cursor, (uint)1);
        TESTS_ASSERT(box.handleKey('X') == cSearchBox::KeyChanged);
        TESTS_ASSERT(box.text == XSTL_STRING("aXb"));
        TESTS_ASSERT_EQUAL(box.cursor, (uint)2);

        box.anchor = 1;
        box.cursor = 3;
        box.selected = true;
        TESTS_ASSERT_EQUAL(box.begin(), (uint)1);
        TESTS_ASSERT_EQUAL(box.end(), (uint)3);
        TESTS_ASSERT(box.replace(XSTL_STRING("!")));
        TESTS_ASSERT(box.text == XSTL_STRING("a!"));
        TESTS_ASSERT(!box.selected);

        TESTS_ASSERT(box.handleKey(0xd83d) == cSearchBox::KeyChanged);
        TESTS_ASSERT_EQUAL(box.text.length(), (uint)2);
        TESTS_ASSERT(box.handleKey(0xde00) == cSearchBox::KeyChanged);
        TESTS_ASSERT_EQUAL(box.text.length(), (uint)4);
        TESTS_ASSERT(box.handleKey(GWS_VK_LEFT) == cSearchBox::KeyChanged);
        TESTS_ASSERT_EQUAL(box.cursor, (uint)2);
        TESTS_ASSERT(box.handleKey(GWS_VK_RIGHT) == cSearchBox::KeyChanged);
        TESTS_ASSERT_EQUAL(box.cursor, (uint)4);
        TESTS_ASSERT(box.handleKey(GWS_VK_BACK) == cSearchBox::KeyChanged);
        TESTS_ASSERT_EQUAL(box.text.length(), (uint)2);
        TESTS_ASSERT(box.text == XSTL_STRING("a!"));

        box.selectAll();
        TESTS_ASSERT(box.selected);
        TESTS_ASSERT_EQUAL(box.begin(), (uint)0);
        TESTS_ASSERT_EQUAL(box.end(), (uint)2);
        TESTS_ASSERT(box.handleKey('z') == cSearchBox::KeyChanged);
        TESTS_ASSERT(box.text == XSTL_STRING("z"));
        TESTS_ASSERT(box.handleKey(GWS_VK_RETURN) == cSearchBox::KeySubmit);
        TESTS_ASSERT(box.handleKey(GWS_VK_ESCAPE) == cSearchBox::KeyCanceled);
    }

    void test_lengthLimitAndReplacement()
    {
        cSearchBox box;
        cString maximum;
        for (uint i = 0; i < 16384; ++i) maximum += (character)'x';
        TESTS_ASSERT(box.replace(maximum));
        TESTS_ASSERT_EQUAL(box.text.length(), (uint)16384);
        TESTS_ASSERT(box.handleKey('y') == cSearchBox::KeyIgnored);
        TESTS_ASSERT_EQUAL(box.text.length(), (uint)16384);

        // Replacing a selected unit remains possible at the limit.
        box.anchor = 100;
        box.cursor = 101;
        box.selected = true;
        TESTS_ASSERT(box.replace(XSTL_STRING("q")));
        TESTS_ASSERT_EQUAL(box.text.length(), (uint)16384);
        TESTS_ASSERT_EQUAL(box.text[100], (character)'q');

        cString tooLong = maximum;
        tooLong += (character)'!';
        TESTS_ASSERT(!box.replace(tooLong));
        TESTS_ASSERT_EQUAL(box.text.length(), (uint)16384);
        TESTS_ASSERT_EQUAL(box.text[100], (character)'q');
    }

    void test_suggestions()
    {
        cSearchBox box;
        box.addSuggestion(XSTL_STRING("alpha"));
        box.addSuggestion(XSTL_STRING("beta"));
        box.addSuggestion(XSTL_STRING("gamma"));
        TESTS_ASSERT_EQUAL(box.suggestionCount(), (uint)3);
        TESTS_ASSERT(box.suggestionsVisible());
        TESTS_ASSERT(box.suggestion(1) == XSTL_STRING("beta"));
        box.setSuggestionSelection(1);
        TESTS_ASSERT(box.handleKey(GWS_VK_DOWN) == cSearchBox::KeyChanged);
        TESTS_ASSERT(box.handleKey(GWS_VK_DOWN) == cSearchBox::KeyChanged);
        TESTS_ASSERT(box.handleKey(GWS_VK_DOWN) == cSearchBox::KeyChanged);
        TESTS_ASSERT(box.handleKey(GWS_VK_RETURN) == cSearchBox::KeySuggestionAccepted);
        TESTS_ASSERT(box.text == XSTL_STRING("gamma"));
        TESTS_ASSERT(!box.suggestionsVisible());

        box.addSuggestion(XSTL_STRING("delta"));
        TESTS_ASSERT(box.handleKey(GWS_VK_ESCAPE) == cSearchBox::KeyChanged);
        TESTS_ASSERT(!box.suggestionsVisible());
        box.clearSuggestions();
        TESTS_ASSERT_EQUAL(box.suggestionCount(), (uint)0);
        TESTS_ASSERT(!box.suggestionsVisible());
        TESTS_ASSERT(box.handleKey(GWS_VK_RETURN) == cSearchBox::KeySubmit);
    }

    virtual void test()
    {
        test_caretSelectionAndUnicode();
        test_lengthLimitAndReplacement();
        test_suggestions();
    }

    virtual cString getName() { return __FILE__; }
};

cTestModernSearchBox g_globalTestModernSearchBox;
