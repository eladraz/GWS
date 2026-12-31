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
 * test_fontFace.cpp
 *
 * Test fonts of the program and font stacks (fontFace.h). The measures need
 * the Cocoa backend and the fonts which every macOS has.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/stream/fileStream.h"
#include "GWS/font.h"
#include "GWS/fontFace.h"
#include "tests.h"
#if defined(__APPLE__) && !defined(GWS_BACKEND_X11)
#include "GWS/dcOs.h"
#include "GWS/display.h"
#endif

class cTestFontFace : public cTestObject
{
public:
    void test_ranges()
    {
        cFontChoice choice;
        TESTS_ASSERT(choice.covers(0));
        TESTS_ASSERT(choice.covers(0x10ffff));
        choice.ranges.append(cFontRange(0x41, 0x5a));
        choice.ranges.append(cFontRange(0x590, 0x5ff));
        TESTS_ASSERT(choice.covers(0x41));
        TESTS_ASSERT(choice.covers(0x5ff));
        TESTS_ASSERT(!choice.covers(0x40));
        TESTS_ASSERT(!choice.covers(0x600));
    }

    void test_stack_identity()
    {
        cFont a(16, false, false, XSTL_STRING("Arial"));
        cFont b(a);
        TESTS_ASSERT(a == b);
        b.tmStack = cSmartPtr<cFontStack>(new cFontStack());
        TESTS_ASSERT(a != b);
        cFont copy(b);
        TESTS_ASSERT(copy == b);
    }

    void test_bad_data()
    {
        const uint8 junk[64] = { 0, 1, 0, 0, 0xff, 0xff };
        TESTS_ASSERT(cFontFace::fromMemory(junk, sizeof(junk)).isEmpty());
        TESTS_ASSERT(cFontFace::fromMemory(junk, 0).isEmpty());
        TESTS_ASSERT(cFontFace::fromMemory(NULL, 16).isEmpty());
    }

#if defined(__APPLE__) && !defined(GWS_BACKEND_X11)
    static guint width(const cString& text, const cFont& font)
    {
        cDisplay display;
        H_WND window = H_WND();
        H_DC dc = H_DC();
        return cDcOs::getTextWidth(display, window, dc, text.getBuffer(), text.length(), font);
    }

    void test_installed()
    {
        TESTS_ASSERT(cFontFace::supported());
        TESTS_ASSERT(cFontFace::installed(XSTL_STRING("Arial")));
        TESTS_ASSERT(cFontFace::installed(XSTL_STRING("courier new")));
        TESTS_ASSERT(!cFontFace::installed(XSTL_STRING("No Such Family Anywhere")));
        TESTS_ASSERT(!cFontFace::local(XSTL_STRING("Arial Bold")).isEmpty());
        TESTS_ASSERT(!cFontFace::local(XSTL_STRING("Arial-BoldMT")).isEmpty());
        TESTS_ASSERT(cFontFace::local(XSTL_STRING("No Such Face Anywhere")).isEmpty());
    }

    // A monospaced face from memory gives its own advances, only to the code
    // points of its choice.
    void test_memory()
    {
        cFileStream file(XSTL_STRING("/System/Library/Fonts/Supplemental/Courier New.ttf"),
                         cFile::READ | cFile::SHARE_READ);
        cArray<uint8> bytes(file.length());
        TESTS_ASSERT_EQUAL(file.read(bytes.getBuffer(), bytes.getSize()), bytes.getSize());
        cSmartPtr<cFontFace> face = cFontFace::fromMemory(bytes.getBuffer(), bytes.getSize());
        TESTS_ASSERT(!face.isEmpty());

        const cString narrow(XSTL_STRING("iiiiiiiiii"));
        const cString wide(XSTL_STRING("WWWWWWWWWW"));
        cFont arial(100, false, false, XSTL_STRING("Arial"));
        cFont stacked(arial);
        stacked.tmStack = cSmartPtr<cFontStack>(new cFontStack());
        cFontChoice choice;
        choice.face = face;
        stacked.tmStack->choices.append(choice);

        TESTS_ASSERT(width(narrow, arial) * 2 < width(wide, arial));
        TESTS_ASSERT_EQUAL(width(narrow, stacked), width(wide, stacked));
        // An em of 100: ten advances of 0.6 em
        TESTS_ASSERT_EQUAL(width(wide, stacked), (guint)601);

        // Outside its range the named font draws, at the same em.
        stacked.tmStack->choices[0].ranges.append(cFontRange('i', 'i'));
        cFont fresh(arial);
        fresh.tmStack = stacked.tmStack;
        TESTS_ASSERT_EQUAL(width(narrow, fresh), (guint)601);
        TESTS_ASSERT(width(wide, fresh) > 900);
    }

    // A variable face which declares no weight is set to the one asked for.
    void test_undeclared_weight()
    {
        cFileStream file(XSTL_STRING("/System/Library/Fonts/NewYork.ttf"),
                         cFile::READ | cFile::SHARE_READ);
        cArray<uint8> bytes(file.length());
        TESTS_ASSERT_EQUAL(file.read(bytes.getBuffer(), bytes.getSize()), bytes.getSize());
        cFontChoice choice;
        choice.face = cFontFace::fromMemory(bytes.getBuffer(), bytes.getSize());
        TESTS_ASSERT(!choice.face.isEmpty());
        const cString text(XSTL_STRING("Heavier letters are wider letters"));
        guint widths[4];
        for (uint i = 0; i < 4; ++i)
        {
            choice.weight = (i & 1) ? 700 : 400;
            choice.faceWeightLow = choice.faceWeightHigh = (i & 2) ? 0 : 400;
            cFont font(40, choice.weight == 700, false, XSTL_STRING("Arial"));
            font.tmStack = cSmartPtr<cFontStack>(new cFontStack());
            font.tmStack->choices.append(choice);
            widths[i] = width(text, font);
        }
        // Declared regular, the face stays regular; undeclared, it gets bold.
        TESTS_ASSERT_EQUAL(widths[0], widths[1]);
        TESTS_ASSERT_EQUAL(widths[2], widths[0]);
        TESTS_ASSERT(widths[3] > widths[2]);
    }

    // A stack of many faces costs the text no more than the faces it uses.
    void test_many_faces()
    {
        cFileStream file(XSTL_STRING("/System/Library/Fonts/NewYork.ttf"),
                         cFile::READ | cFile::SHARE_READ);
        cArray<uint8> bytes(file.length());
        TESTS_ASSERT_EQUAL(file.read(bytes.getBuffer(), bytes.getSize()), bytes.getSize());
        cFontChoice choice;
        choice.face = cFontFace::fromMemory(bytes.getBuffer(), bytes.getSize());
        TESTS_ASSERT(!choice.face.isEmpty());
        choice.faceWeightLow = choice.faceWeightHigh = 0;
        choice.ranges.append(cFontRange(0x4e00, 0x4e00));
        cFont font(16, false, false, XSTL_STRING("Arial"));
        font.tmStack = cSmartPtr<cFontStack>(new cFontStack());
        for (uint i = 0; i < 400; ++i)
        {
            choice.weight = 400 + i;
            font.tmStack->choices.append(choice);
        }
        const time_t start = time(NULL);
        for (uint i = 0; i < 2000; ++i)
            TESTS_ASSERT(width(XSTL_STRING("Latin text"), font) > 0);
        TESTS_ASSERT(time(NULL) - start <= 10);
    }

    // Text of two faces keeps one bidirectional line.
    void test_mixed_line()
    {
        cFont font(40, false, false, XSTL_STRING("Arial"));
        font.tmStack = cSmartPtr<cFontStack>(new cFontStack());
        cFontChoice hebrew;
        hebrew.family = XSTL_STRING("Times New Roman");
        hebrew.ranges.append(cFontRange(0x590, 0x5ff));
        font.tmStack->choices.append(hebrew);
        cFontChoice other;
        other.family = XSTL_STRING("Courier New");
        font.tmStack->choices.append(other);
        const cString mixed(XSTL_STRING("\x5d0\x5d1 ab \x5d2"));
        const guint whole = width(mixed, font);
        const guint parts = width(XSTL_STRING("\x5d0\x5d1"), font) + width(XSTL_STRING(" ab "), font) +
                            width(XSTL_STRING("\x5d2"), font);
        TESTS_ASSERT(whole <= parts + 2);
        TESTS_ASSERT(whole + 2 >= parts);
    }
#endif

    // Perform the test
    virtual void test()
    {
        test_ranges();
        test_stack_identity();
        test_bad_data();
#if defined(__APPLE__) && !defined(GWS_BACKEND_X11)
        test_installed();
        test_memory();
        test_undeclared_weight();
        test_many_faces();
        test_mixed_line();
#endif
    }

    // Return the name of the module
    virtual cString getName() { return __FILE__; }
};


// Instance test object
cTestFontFace g_globalTestFontFace;
