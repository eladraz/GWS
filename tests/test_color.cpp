/*
 * Copyright (c) 2000-2007, Elad Raz. All rights reserved.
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
 * test_color.cpp
 *
 * Test the cColor class and the GWS_RGB macros. A color is packed as
 * 0x00BBGGRR, the same layout as the Win32 COLORREF.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/color.h"
#include "tests.h"

class cTestColor : public cTestObject
{
public:
    void test_rgb_macro_packing()
    {
        TESTS_ASSERT_EQUAL(GWS_RGB(0x11, 0x22, 0x33), (pixelFormat)0x332211);
        TESTS_ASSERT_EQUAL(GWS_RGB(0, 0, 0), (pixelFormat)0x000000);
        TESTS_ASSERT_EQUAL(GWS_RGB(255, 255, 255), (pixelFormat)0xFFFFFF);
        TESTS_ASSERT_EQUAL(GWS_RGB(255, 0, 0), (pixelFormat)0x0000FF);
        TESTS_ASSERT_EQUAL(GWS_RGB(0, 255, 0), (pixelFormat)0x00FF00);
        TESTS_ASSERT_EQUAL(GWS_RGB(0, 0, 255), (pixelFormat)0xFF0000);
    }

    void test_rgb_macro_getters()
    {
        pixelFormat color = GWS_RGB(0xAB, 0xCD, 0xEF);
        TESTS_ASSERT_EQUAL(GWS_GET_RED(color), 0xAB);
        TESTS_ASSERT_EQUAL(GWS_GET_GREEN(color), 0xCD);
        TESTS_ASSERT_EQUAL(GWS_GET_BLUE(color), 0xEF);

        // Getters ignore the unused high byte
        pixelFormat withHigh = (pixelFormat)0xFF123456;
        TESTS_ASSERT_EQUAL(GWS_GET_RED(withHigh), 0x56);
        TESTS_ASSERT_EQUAL(GWS_GET_GREEN(withHigh), 0x34);
        TESTS_ASSERT_EQUAL(GWS_GET_BLUE(withHigh), 0x12);
    }

    void test_rgb_macro_masks_channels()
    {
        // Every channel is reduced to its low 8 bits
        TESTS_ASSERT_EQUAL(GWS_RGB(0x1FF, 0x100, 0x101), (pixelFormat)0x0100FF);
        TESTS_ASSERT_EQUAL(GWS_GET_RED(GWS_RGB(0x1FF, 0x100, 0x101)), 0xFF);
        TESTS_ASSERT_EQUAL(GWS_GET_GREEN(GWS_RGB(0x1FF, 0x100, 0x101)), 0x00);
        TESTS_ASSERT_EQUAL(GWS_GET_BLUE(GWS_RGB(0x1FF, 0x100, 0x101)), 0x01);
    }

    void test_channel_round_trip()
    {
        static const channelFormat values[] = {0, 1, 2, 63, 64, 127, 128, 129, 254, 255};
        const uint32 count = sizeof(values) / sizeof(values[0]);

        for (uint32 r = 0; r < count; r++)
        {
            for (uint32 g = 0; g < count; g++)
            {
                for (uint32 b = 0; b < count; b++)
                {
                    cColor color(values[r], values[g], values[b]);
                    TESTS_ASSERT_EQUAL(color.getRedChannel(), values[r]);
                    TESTS_ASSERT_EQUAL(color.getGreenChannel(), values[g]);
                    TESTS_ASSERT_EQUAL(color.getBlueChannel(), values[b]);
                }
            }
        }
    }

    void test_default_colors()
    {
        // Same as COLOR_WINDOWTEXT on Win32: black text
        cColor text;
        TESTS_ASSERT_EQUAL(text.getRedChannel(), 0);
        TESTS_ASSERT_EQUAL(text.getGreenChannel(), 0);
        TESTS_ASSERT_EQUAL(text.getBlueChannel(), 0);

        cColor textExplicit(false);
        TESTS_ASSERT_EQUAL(textExplicit.getRedChannel(), 0);

        // Same as COLOR_WINDOW on Win32: white background
        cColor background(true);
        TESTS_ASSERT_EQUAL(background.getRedChannel(), 255);
        TESTS_ASSERT_EQUAL(background.getGreenChannel(), 255);
        TESTS_ASSERT_EQUAL(background.getBlueChannel(), 255);
    }

    // Perform the test
    virtual void test()
    {
        test_rgb_macro_packing();
        test_rgb_macro_getters();
        test_rgb_macro_masks_channels();
        test_channel_round_trip();
        test_default_colors();
    }

    // Return the name of the module
    virtual cString getName() { return __FILE__; }
};


// Instance test object
cTestColor g_globalTestColor;
