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
 * test_skinPainterApi.cpp
 *
 * The skin API: the skin names, the name
 * parser, the factory, and cMotifPainter used through the cSkinPainter interface.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "Vision/raster/rasterSurface.h"
#include "GWS/skinDC.h"
#include "GWS/skinPainter.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "tests.h"

namespace {

const char16 kOK[] = { 'O', 'K' };

uint32 rgbAt(const cRasterSurface& s, int32 x, int32 y)
{
    pixelFormat p = 0;
    if (!s.peekPixel(x, y, p))
        return 0xFFFFFFFF;
    color c;
    s.rgbFromPixel(p, c);
    return ((uint32)c.red << 16) | ((uint32)c.green << 8) | (uint32)c.blue;
}

// Paints the push button contract on a fresh 40x20 surface with the painter
void paintPush(const cSkinPainter& painter, cRasterSurface& s)
{
    s.createOwned(40, 20, cRasterFormat::makeBgrx32(), false, 4);
    s.fillAll(s.pixelFromRGB(0xC0, 0xC0, 0xC0));
    cSkinDC dc(s);
    painter.paintPushButton(dc, cRasterRect(0, 0, 40, 20), 0, kOK, 2);
}

} // namespace

class cTestSkinPainterApi : public cTestObject
{
public:
    void test_names()
    {
        TESTS_ASSERT(gwsSkinName(GWS_SKIN_MOTIF) != NULL);
        TESTS_ASSERT(cString(gwsSkinName(GWS_SKIN_MOTIF)) == cString("motif"));
        TESTS_ASSERT(cString(gwsSkinName(GWS_SKIN_WIN95)) == cString("win95"));
        TESTS_ASSERT(gwsSkinName((eGwsSkinKind)GWS_SKIN_COUNT) == NULL);
        TESTS_ASSERT(gwsSkinName((eGwsSkinKind)77) == NULL);
    }

    void test_fromName()
    {
        eGwsSkinKind kind = GWS_SKIN_MOTIF;
        TESTS_ASSERT(gwsSkinFromName("motif", kind) && kind == GWS_SKIN_MOTIF);
        kind = GWS_SKIN_MOTIF;
        TESTS_ASSERT(gwsSkinFromName("WIN95", kind) && kind == GWS_SKIN_WIN95);
        kind = GWS_SKIN_MOTIF;
        TESTS_ASSERT(gwsSkinFromName("Win95", kind) && kind == GWS_SKIN_WIN95);
        // Rejected: kind untouched
        kind = GWS_SKIN_WIN95;
        TESTS_ASSERT(!gwsSkinFromName("win98", kind));
        TESTS_ASSERT(!gwsSkinFromName("", kind));
        TESTS_ASSERT(!gwsSkinFromName("motif ", kind));
        TESTS_ASSERT(!gwsSkinFromName(" motif", kind));
        TESTS_ASSERT(!gwsSkinFromName("mot", kind));
        TESTS_ASSERT(!gwsSkinFromName(NULL, kind));
        TESTS_ASSERT(kind == GWS_SKIN_WIN95);
    }

    void test_factory()
    {
        cSmartPtr<cSkinPainter> painter(gwsCreateSkinPainter(GWS_SKIN_MOTIF));
        TESTS_ASSERT(painter.getPointer() != NULL);
        TESTS_ASSERT(painter->kind() == GWS_SKIN_MOTIF);
        TESTS_ASSERT(gwsCreateSkinPainter((eGwsSkinKind)GWS_SKIN_COUNT) == NULL);
    }

    // The Motif painter through the interface paints exactly what the concrete painter paints
    void test_interfacePaints()
    {
        cMotifPainter concrete;
        cSmartPtr<cSkinPainter> painter(gwsCreateSkinPainter(GWS_SKIN_MOTIF));
        TESTS_ASSERT(painter.getPointer() != NULL);

        cRasterSurface a, b;
        paintPush(concrete, a);
        paintPush(*painter, b);
        for (int32 y = 0; y < 20; y++)
            for (int32 x = 0; x < 40; x++)
                TESTS_ASSERT_EQUAL(rgbAt(a, x, y), rgbAt(b, x, y));
        // The contract: the raised top-left pixel is the top shadow of the palette
        TESTS_ASSERT_EQUAL(rgbAt(b, 0, 0), painter->palette().topShadow());
    }

    void test_defaults()
    {
        cMotifPalette palette;
        cMotifMetrics metrics;
        gwsSkinDefaults(GWS_SKIN_MOTIF, palette, metrics);
        TESTS_ASSERT_EQUAL(palette.base(), (uint32)0x00C0C0C0);
        TESTS_ASSERT_EQUAL(metrics.captionHeight, 20);
    }

    virtual void test()
    {
        test_names();
        test_fromName();
        test_factory();
        test_interfacePaints();
        test_defaults();
    }
    virtual cString getName() { return __FILE__; }
};

cTestSkinPainterApi g_globalTestSkinPainterApi;
