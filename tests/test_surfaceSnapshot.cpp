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
 * test_surfaceSnapshot.cpp
 *
 * The per-surface snapshot of the image backend (cGwsLibrary::snapshotSurface): the composed pixels of one
 * surface, its client area alone or with its frame (see the frame extents of cGwsLibrary). A window above it does not show.
 * Deterministic: the pixels are written with putSurfacePixels() and read back from the raster.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/array.h"
#include "GWS/event.h"
#include "GWS/exception.h"
#include "GWS/library.h"
#include "GWS/imageBackend.h"
#include "Vision/raster/rasterSurface.h"
#include "tests.h"

namespace
{

// The pixel of a BGRX raster as 0x00RRGGBB
uint32 pixelAt(const cRasterSurface& raster, uint32 x, uint32 y)
{
    const uint8* p = raster.rowPtr(y) + 4 * x;
    return ((uint32)p[2] << 16) | ((uint32)p[1] << 8) | (uint32)p[0];
}

// The pattern of the client pixel (x, y) of the test surface: 0x00RRGGBB with R = 7, G = x, B = y
uint32 patternAt(uint32 x, uint32 y)
{
    return (7u << 16) | ((x & 0xFF) << 8) | (y & 0xFF);
}

// Write the pattern into the client area of 'surface'
void fillPattern(GwsSurfaceId surface, uint32 width, uint32 height)
{
    cArray<uint8> bits;
    bits.changeSize(width * height * 4);
    for (uint32 y = 0; y < height; y++)
    {
        for (uint32 x = 0; x < width; x++)
        {
            uint32 value = patternAt(x, y);
            uint8* p = &bits[(y * width + x) * 4];
            p[0] = (uint8)(value & 0xFF);
            p[1] = (uint8)((value >> 8) & 0xFF);
            p[2] = (uint8)((value >> 16) & 0xFF);
            p[3] = 0;
        }
    }
    cGwsLibrary::putSurfacePixels(surface, &bits[0], width * 4, 0, 0, width, height);
}

}

class cTestSurfaceSnapshot : public cTestObject
{
public:
    void test_clientAndFrame()
    {
        cGwsLibrary::init(cString(XSTL_STRING("image:200x150")));
        const uint32 width = 40;
        const uint32 height = 30;
        cGwsSurfaceParams params;
        params.x = 10;
        params.y = 10;
        params.width = width;
        params.height = height;
        params.flags = GWS_SURFACE_VISIBLE | GWS_SURFACE_RESIZABLE;
        params.title = cString(XSTL_STRING("Back"));
        GwsSurfaceId back = cGwsLibrary::createSurface(params);
        fillPattern(back, width, height);

        // A window on top of the back one covers its lower right corner on the screen
        params.x = 30;
        params.y = 20;
        params.title = cString(XSTL_STRING("Front"));
        GwsSurfaceId front = cGwsLibrary::createSurface(params);
        cArray<uint8> red;
        red.changeSize(width * height * 4);
        for (uint32 i = 0; i < red.getSize(); i += 4)
        {
            red[i] = 0;
            red[i + 1] = 0;
            red[i + 2] = 0xFF;
            red[i + 3] = 0;
        }
        cGwsLibrary::putSurfacePixels(front, &red[0], width * 4, 0, 0, width, height);

        // The client area alone: the surface's own pixels, not the covering window
        cRasterSurface client;
        cGwsLibrary::snapshotSurface(back, client, true);
        TESTS_ASSERT_EQUAL(client.getWidth(), width);
        TESTS_ASSERT_EQUAL(client.getHeight(), height);
        TESTS_ASSERT_EQUAL(pixelAt(client, 0, 0), patternAt(0, 0));
        TESTS_ASSERT_EQUAL(pixelAt(client, 39, 29), patternAt(39, 29));
        TESTS_ASSERT_EQUAL(pixelAt(client, 12, 7), patternAt(12, 7));

        // With the frame: the frame extents surround the client area; the frame holds the desktop color (black)
        cGwsFrameExtents extents;
        cGwsLibrary::getSurfaceFrameExtents(back, extents);
        cRasterSurface framed;
        cGwsLibrary::snapshotSurface(back, framed, false);
        TESTS_ASSERT_EQUAL(framed.getWidth(), width + extents.left + extents.right);
        TESTS_ASSERT_EQUAL(framed.getHeight(), height + extents.top + extents.bottom);
        TESTS_ASSERT(extents.top > 0);
        TESTS_ASSERT_EQUAL(pixelAt(framed, 0, 0), (uint32)0);
        TESTS_ASSERT_EQUAL(pixelAt(framed, extents.left, extents.top), patternAt(0, 0));
        TESTS_ASSERT_EQUAL(pixelAt(framed, extents.left + 39, extents.top + 29), patternAt(39, 29));
        TESTS_ASSERT_EQUAL(pixelAt(framed, extents.left + 12, extents.top + 7), patternAt(12, 7));

        // The front window is a different surface: its own pixels
        cRasterSurface frontClient;
        cGwsLibrary::snapshotSurface(front, frontClient, true);
        TESTS_ASSERT_EQUAL(pixelAt(frontClient, 5, 5), (uint32)0xFF0000);

        cGwsLibrary::shutdown();
    }

    void test_errors()
    {
        cGwsLibrary::init(cString(XSTL_STRING("image")));
        cGwsSurfaceParams params;
        GwsSurfaceId surface = cGwsLibrary::createSurface(params);
        cRasterSurface out;
        bool thrown = false;
        try
        {
            cGwsLibrary::snapshotSurface(surface + 1000, out, true);
        }
        catch (cGwsException& e)
        {
            thrown = (e.getID() == (uint32)GWS_ERROR_BAD_SURFACE);
        }
        TESTS_ASSERT(thrown);
        cGwsLibrary::shutdown();
    }

    virtual void test()
    {
        test_clientAndFrame();
        test_errors();
    }

    virtual cString getName() { return __FILE__; }
};

cTestSurfaceSnapshot g_globalTestSurfaceSnapshot;
