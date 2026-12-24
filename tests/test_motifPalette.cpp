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
 * test_motifPalette.cpp
 *
 * The Motif palette (computeThreeD table, GetSysColor defaults, setSysColor,
 * setBase).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/MotifStyle/motifPalette.h"
#include "tests.h"

class cTestMotifPalette : public cTestObject
{
public:
    void test_computeThreeD()
    {
        struct cRow { uint32 base, ts, bs, sel, fg; };
        const cRow rows[] = {
            { 0xC0C0C0, 0xDADADA, 0x818181, 0xA4A4A4, 0x000000 },
            { 0x000000, 0x7F7F7F, 0x4C4C4C, 0x262626, 0xFFFFFF },
            { 0xFFFFFF, 0xCCCCCC, 0x999999, 0xD9D9D9, 0x000000 },
            { 0x808080, 0xACACAC, 0x545454, 0x6D6D6D, 0xFFFFFF },
        };
        for (uint32 i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        {
            uint32 ts = 0, bs = 0, sel = 0, fg = 0;
            cMotifPalette::computeThreeD(rows[i].base, ts, bs, sel, fg);
            TESTS_ASSERT_EQUAL(ts, rows[i].ts);
            TESTS_ASSERT_EQUAL(bs, rows[i].bs);
            TESTS_ASSERT_EQUAL(sel, rows[i].sel);
            TESTS_ASSERT_EQUAL(fg, rows[i].fg);
        }
    }

    void test_defaultTable()
    {
        cMotifPalette palette;
        // The default base C0C0C0
        const uint32 expected[31] = {
            0xA4A4A4, 0x818181, 0x818181, 0xC0C0C0, 0xC0C0C0, 0xFFFFFF, 0x000000, 0x000000,
            0x000000, 0xFFFFFF, 0xC0C0C0, 0xC0C0C0, 0x818181, 0x000000, 0xFFFFFF, 0xC0C0C0,
            0x818181, 0x818181, 0x000000, 0x000000, 0xDADADA, 0x404040, 0xDADADA, 0x000000,
            0xFFFFE1, 0xC0C0C0, 0x0000FF, 0x818181, 0xC0C0C0, 0xA4A4A4, 0xC0C0C0 };
        for (uint32 i = 0; i < 31; i++)
            TESTS_ASSERT_EQUAL(palette.getSysColor(i), expected[i]);
        TESTS_ASSERT_EQUAL(palette.getSysColor(31), (uint32)0);
        TESTS_ASSERT_EQUAL(palette.getSysColor(1000), (uint32)0);
        TESTS_ASSERT_EQUAL(palette.base(), (uint32)0xC0C0C0);
        TESTS_ASSERT_EQUAL(palette.topShadow(), (uint32)0xDADADA);
        TESTS_ASSERT_EQUAL(palette.bottomShadow(), (uint32)0x818181);
        TESTS_ASSERT_EQUAL(palette.select(), (uint32)0xA4A4A4);
        TESTS_ASSERT_EQUAL(palette.foreground(), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(palette.trough(), (uint32)0xA4A4A4);
        TESTS_ASSERT_EQUAL(palette.troughPressed(), (uint32)0x818181);
    }

    void test_setSysColor()
    {
        cMotifPalette palette;
        palette.setSysColor(15, 0x112233);
        TESTS_ASSERT_EQUAL(palette.base(), (uint32)0x112233);
        TESTS_ASSERT_EQUAL(palette.getBase(), (uint32)0x112233);
        TESTS_ASSERT_EQUAL(palette.getSysColor(16), (uint32)0x818181);
        palette.setSysColor(31, 0x445566);
        TESTS_ASSERT_EQUAL(palette.getSysColor(31), (uint32)0);
    }

    void test_setBase()
    {
        cMotifPalette palette;
        palette.setSysColor(15, 0x112233);
        palette.setBase(0x808080);
        TESTS_ASSERT_EQUAL(palette.getSysColor(16), (uint32)0x545454);
        TESTS_ASSERT_EQUAL(palette.getSysColor(15), (uint32)0x808080);
        TESTS_ASSERT_EQUAL(palette.getSysColor(18), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(palette.getSysColor(5), (uint32)0xFFFFFF);
        TESTS_ASSERT_EQUAL(palette.getSysColor(8), (uint32)0x000000);
        TESTS_ASSERT_EQUAL(palette.select(), (uint32)0x6D6D6D);
        TESTS_ASSERT_EQUAL(palette.topShadow(), (uint32)0xACACAC);
    }

    void test_colorRef()
    {
        TESTS_ASSERT_EQUAL(motifRgbToColorRef(0x00112233), (uint32)0x00332211);
        TESTS_ASSERT_EQUAL(motifColorRefToRgb(0x00332211), (uint32)0x00112233);
    }

    virtual void test()
    {
        test_computeThreeD();
        test_defaultTable();
        test_setSysColor();
        test_setBase();
        test_colorRef();
    }

    virtual cString getName() { return __FILE__; }
};

cTestMotifPalette g_globalTestMotifPalette;
