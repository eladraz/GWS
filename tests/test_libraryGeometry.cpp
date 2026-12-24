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
 * test_libraryGeometry.cpp
 *
 * GWS library mode for an X server, image backend, deterministic: the frame extents of the
 * skins, the size hints and the owner of a surface, the owner-above stacking of transient surfaces,
 * and the accumulation, coalescing and presentation of damage rectangles (pixels are checked in
 * the surface raster).
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/array.h"
#include "GWS/exception.h"
#include "GWS/library.h"
#include "GWS/imageBackend.h"
#include "GWS/skinPainter.h"
#include "Vision/raster/rasterSurface.h"
#include "tests.h"

namespace
{

// A 32 bpp BGRX client buffer of 'width' x 'height' whose pixel (x, y) is 0x00RRGGBB = (x, y, x ^ y)
class cPatternBuffer
{
public:
    cPatternBuffer(uint32 width, uint32 height) : m_width(width), m_height(height), m_pixels(width * height * 4)
    {
        for (uint32 y = 0; y < height; y++)
        {
            for (uint32 x = 0; x < width; x++)
            {
                uint8* p = &m_pixels[(y * width + x) * 4];
                p[0] = (uint8)(x ^ y);   // B
                p[1] = (uint8)y;         // G
                p[2] = (uint8)x;         // R
                p[3] = 0;
            }
        }
    }
    const uint8* data() const { return &m_pixels[0]; }
    uint32 stride() const { return m_width * 4; }
private:
    uint32 m_width;
    uint32 m_height;
    cArray<uint8> m_pixels;
};

uint32 rasterByte(GwsSurfaceId surface, uint32 x, uint32 y, uint32 channel)
{
    return cGwsImageBackend::getSurfaceRaster(surface).rowPtr(y)[x * 4 + channel];
}

// true when cGwsLibrary::getSurfaceFrameExtents throws GWS_ERROR_BAD_SURFACE for 'surface'
bool frameQueryFails(GwsSurfaceId surface)
{
    cGwsFrameExtents extents;
    try
    {
        cGwsLibrary::getSurfaceFrameExtents(surface, extents);
    }
    catch (cGwsException& e)
    {
        return e.getID() == (uint32)GWS_ERROR_BAD_SURFACE;
    }
    return false;
}

// The expected extents of a skin, from its own metrics (the rule of cGwsLibrary::getSurfaceFrameExtents)
void expectedExtents(eGwsSkinKind kind, bool resizable, bool dialog, cGwsFrameExtents& out)
{
    cMotifPalette palette;
    cMotifMetrics metrics;
    gwsSkinDefaults(kind, palette, metrics);
    uint32 border = (resizable && !dialog) ? (uint32)metrics.frameWidth : (uint32)metrics.dlgFrameWidth;
    uint32 caption = dialog ? (uint32)metrics.smallCaptionHeight : (uint32)metrics.captionHeight;
    out.left = out.right = out.bottom = border;
    out.top = border + caption;
}

}

class cTestLibraryGeometry : public cTestObject
{
public:
    void test_frameExtents()
    {
        cGwsLibrary::init("image");
        TESTS_ASSERT(cGwsLibrary::getFrameSkin() == GWS_SKIN_MOTIF);

        cGwsSurfaceParams params;
        params.width = 40;
        params.height = 30;
        GwsSurfaceId resizable = cGwsLibrary::createSurface(params);
        params.flags = 0;
        GwsSurfaceId fixed = cGwsLibrary::createSurface(params);
        params.flags = GWS_SURFACE_RESIZABLE;
        params.transientFor = resizable;
        GwsSurfaceId dialog = cGwsLibrary::createSurface(params);
        params.transientFor = GWS_NO_SURFACE;
        params.flags = GWS_SURFACE_RESIZABLE | GWS_SURFACE_BORDERLESS;
        GwsSurfaceId borderless = cGwsLibrary::createSurface(params);
        params.flags = GWS_SURFACE_RESIZABLE | GWS_SURFACE_POPUP;
        GwsSurfaceId popup = cGwsLibrary::createSurface(params);

        cGwsFrameExtents extents;
        cGwsLibrary::getSurfaceFrameExtents(resizable, extents);
        TESTS_ASSERT_EQUAL(extents.left, (uint32)4);
        TESTS_ASSERT_EQUAL(extents.right, (uint32)4);
        TESTS_ASSERT_EQUAL(extents.bottom, (uint32)4);
        TESTS_ASSERT_EQUAL(extents.top, (uint32)24);
        cGwsFrameExtents expected;
        expectedExtents(GWS_SKIN_MOTIF, true, false, expected);
        TESTS_ASSERT_EQUAL(extents.top, expected.top);

        cGwsLibrary::getSurfaceFrameExtents(fixed, extents);
        expectedExtents(GWS_SKIN_MOTIF, false, false, expected);
        TESTS_ASSERT_EQUAL(extents.left, expected.left);
        TESTS_ASSERT_EQUAL(extents.top, expected.top);
        TESTS_ASSERT(extents.left < 4);

        // A dialog (transient) takes the dialog frame and the small caption
        cGwsLibrary::getSurfaceFrameExtents(dialog, extents);
        expectedExtents(GWS_SKIN_MOTIF, true, true, expected);
        TESTS_ASSERT_EQUAL(extents.left, expected.left);
        TESTS_ASSERT_EQUAL(extents.top, expected.top);
        TESTS_ASSERT(extents.top < 24);

        // No frame for borderless and override-redirect surfaces
        cGwsLibrary::getSurfaceFrameExtents(borderless, extents);
        TESTS_ASSERT_EQUAL(extents.left + extents.right + extents.top + extents.bottom, (uint32)0);
        cGwsLibrary::getSurfaceFrameExtents(popup, extents);
        TESTS_ASSERT_EQUAL(extents.left + extents.right + extents.top + extents.bottom, (uint32)0);

        // The Win95 skin has its own metrics
        cGwsLibrary::setFrameSkin(GWS_SKIN_WIN95);
        TESTS_ASSERT(cGwsLibrary::getFrameSkin() == GWS_SKIN_WIN95);
        cGwsLibrary::getSurfaceFrameExtents(resizable, extents);
        expectedExtents(GWS_SKIN_WIN95, true, false, expected);
        TESTS_ASSERT_EQUAL(extents.left, expected.left);
        TESTS_ASSERT_EQUAL(extents.top, expected.top);
        cGwsLibrary::setFrameSkin(GWS_SKIN_MOTIF);

        cGwsLibrary::destroySurface(popup);
        TESTS_ASSERT(frameQueryFails(popup));
        TESTS_ASSERT(!frameQueryFails(resizable));
        cGwsLibrary::shutdown();
    }

    void test_hintsAndOwner()
    {
        cGwsLibrary::init("image");
        cGwsSurfaceParams params;
        GwsSurfaceId owner = cGwsLibrary::createSurface(params);
        GwsSurfaceId other = cGwsLibrary::createSurface(params);
        uint32 minW = 1, minH = 1, maxW = 1, maxH = 1;
        cGwsLibrary::getSurfaceSizeLimits(owner, minW, minH, maxW, maxH);
        TESTS_ASSERT_EQUAL(minW + minH + maxW + maxH, (uint32)0);
        TESTS_ASSERT(cGwsLibrary::getSurfaceTransientFor(owner) == GWS_NO_SURFACE);

        cGwsLibrary::setSurfaceSizeLimits(owner, 100, 80, 400, 300);
        cGwsLibrary::getSurfaceSizeLimits(owner, minW, minH, maxW, maxH);
        TESTS_ASSERT_EQUAL(minW, (uint32)100);
        TESTS_ASSERT_EQUAL(minH, (uint32)80);
        TESTS_ASSERT_EQUAL(maxW, (uint32)400);
        TESTS_ASSERT_EQUAL(maxH, (uint32)300);
        cGwsLibrary::getSurfaceSizeLimits(other, minW, minH, maxW, maxH);
        TESTS_ASSERT_EQUAL(maxW, (uint32)0);

        cGwsLibrary::setSurfaceTransientFor(other, owner);
        TESTS_ASSERT(cGwsLibrary::getSurfaceTransientFor(other) == owner);
        cGwsLibrary::setSurfaceTransientFor(other, GWS_NO_SURFACE);
        TESTS_ASSERT(cGwsLibrary::getSurfaceTransientFor(other) == GWS_NO_SURFACE);

        // A transient created with its owner reports it too
        params.transientFor = owner;
        GwsSurfaceId child = cGwsLibrary::createSurface(params);
        TESTS_ASSERT(cGwsLibrary::getSurfaceTransientFor(child) == owner);
        cGwsLibrary::destroySurface(owner);
        cGwsLibrary::shutdown();
    }

    void test_transientStacking()
    {
        cGwsLibrary::init("image");
        cGwsSurfaceParams params;
        params.width = 8;
        params.height = 8;
        params.flags = GWS_SURFACE_VISIBLE;
        GwsSurfaceId s1 = cGwsLibrary::createSurface(params);
        GwsSurfaceId s2 = cGwsLibrary::createSurface(params);
        params.transientFor = s1;
        GwsSurfaceId dialog = cGwsLibrary::createSurface(params);
        params.transientFor = GWS_NO_SURFACE;
        GwsSurfaceId s3 = cGwsLibrary::createSurface(params);

        // Bottom to top: the dialog is composed right above its owner s1
        GwsSurfaceId ids[8];
        uint32 count = cGwsImageBackend::getStackingOrder(ids, 8, true);
        TESTS_ASSERT_EQUAL(count, (uint32)4);
        TESTS_ASSERT(ids[0] == s1 && ids[1] == dialog && ids[2] == s2 && ids[3] == s3);

        // Raising the owner brings the dialog with it
        cGwsLibrary::raiseSurface(s1);
        count = cGwsImageBackend::getStackingOrder(ids, 8, true);
        TESTS_ASSERT(ids[0] == s2 && ids[1] == s3 && ids[2] == s1 && ids[3] == dialog);

        // A hidden owner: the visible dialog keeps its stacking place (s2, dialog, s3 below the owner)
        cGwsLibrary::showSurface(s1, false);
        count = cGwsImageBackend::getStackingOrder(ids, 8, true);
        TESTS_ASSERT_EQUAL(count, (uint32)3);
        TESTS_ASSERT(ids[0] == s2 && ids[1] == dialog && ids[2] == s3);
        cGwsLibrary::shutdown();
    }

    void test_damage()
    {
        cGwsLibrary::init("image");
        cGwsSurfaceParams params;
        params.width = 32;
        params.height = 32;
        params.flags = GWS_SURFACE_VISIBLE;
        GwsSurfaceId surface = cGwsLibrary::createSurface(params);
        cPatternBuffer buffer(32, 32);

        // Empty rectangles are ignored; touching rectangles merge into one box
        cGwsLibrary::addSurfaceDamage(surface, 0, 0, 0, 5);
        cGwsLibrary::addSurfaceDamage(surface, 0, 0, 4, 4);
        cGwsLibrary::addSurfaceDamage(surface, 4, 0, 4, 4);
        cArray<cGwsDamageRect> rects;
        cGwsLibrary::getSurfaceDamage(surface, rects);
        TESTS_ASSERT_EQUAL(rects.getSize(), (uint32)1);
        TESTS_ASSERT_EQUAL(rects[0].x, 0);
        TESTS_ASSERT_EQUAL(rects[0].width, 8);
        TESTS_ASSERT_EQUAL(rects[0].height, 4);

        // A rectangle that bridges two kept ones merges them all: (0,0,8,4) and (10,0,12,22) are
        // apart until (8,2,2,2) joins them; (20,20,2,2) is merged into (10,0,12,22) first
        cGwsLibrary::addSurfaceDamage(surface, 20, 20, 2, 2);
        cGwsLibrary::addSurfaceDamage(surface, 10, 0, 10, 22);
        cGwsLibrary::getSurfaceDamage(surface, rects);
        TESTS_ASSERT_EQUAL(rects.getSize(), (uint32)2);
        cGwsLibrary::addSurfaceDamage(surface, 8, 2, 2, 2);
        cGwsLibrary::getSurfaceDamage(surface, rects);
        TESTS_ASSERT_EQUAL(rects.getSize(), (uint32)1);
        TESTS_ASSERT_EQUAL(rects[0].x, 0);
        TESTS_ASSERT_EQUAL(rects[0].width, 22);
        TESTS_ASSERT_EQUAL(rects[0].height, 22);
        cGwsLibrary::clearSurfaceDamage(surface);

        // Present two disjoint rectangles: only their pixels reach the surface raster
        cGwsLibrary::addSurfaceDamage(surface, 2, 3, 3, 2);
        cGwsLibrary::addSurfaceDamage(surface, 20, 25, 4, 4);
        TESTS_ASSERT_EQUAL(cGwsLibrary::presentSurfaceDamage(surface, NULL, 0), (uint32)0);
        cGwsLibrary::getSurfaceDamage(surface, rects);
        TESTS_ASSERT_EQUAL(rects.getSize(), (uint32)2);
        TESTS_ASSERT_EQUAL(cGwsLibrary::presentSurfaceDamage(surface, buffer.data(), buffer.stride()), (uint32)2);
        cGwsLibrary::getSurfaceDamage(surface, rects);
        TESTS_ASSERT_EQUAL(rects.getSize(), (uint32)0);
        // Inside the first rectangle: the pattern (x, y)
        TESTS_ASSERT_EQUAL(rasterByte(surface, 2, 3, 2), (uint32)2);
        TESTS_ASSERT_EQUAL(rasterByte(surface, 4, 4, 1), (uint32)4);
        TESTS_ASSERT_EQUAL(rasterByte(surface, 4, 4, 0), (uint32)(4 ^ 4));
        // Outside both rectangles: still the black of the new surface
        TESTS_ASSERT_EQUAL(rasterByte(surface, 1, 3, 2), (uint32)0);
        TESTS_ASSERT_EQUAL(rasterByte(surface, 5, 3, 2), (uint32)0);
        TESTS_ASSERT_EQUAL(rasterByte(surface, 22, 26, 1), (uint32)26);
        TESTS_ASSERT_EQUAL(rasterByte(surface, 24, 26, 1), (uint32)0);

        // A rectangle that leaves the top-left is clipped to the client area
        cGwsLibrary::addSurfaceDamage(surface, -2, -2, 4, 4);
        TESTS_ASSERT_EQUAL(cGwsLibrary::presentSurfaceDamage(surface, buffer.data(), buffer.stride()), (uint32)1);
        TESTS_ASSERT_EQUAL(rasterByte(surface, 1, 1, 2), (uint32)1);
        TESTS_ASSERT_EQUAL(rasterByte(surface, 2, 2, 2), (uint32)0);

        // Overflow: more than GWS_DAMAGE_MAX_RECTS disjoint rectangles collapse into one bounding box
        cGwsLibrary::clearSurfaceDamage(surface);
        for (int32 i = 0; i < 9; i++)
            cGwsLibrary::addSurfaceDamage(surface, i * 3, 28, 1, 1);
        cGwsLibrary::getSurfaceDamage(surface, rects);
        TESTS_ASSERT_EQUAL(rects.getSize(), (uint32)1);
        TESTS_ASSERT_EQUAL(rects[0].x, 0);
        TESTS_ASSERT_EQUAL(rects[0].width, 25);
        TESTS_ASSERT_EQUAL((uint32)GWS_DAMAGE_MAX_RECTS, (uint32)8);
        cGwsLibrary::clearSurfaceDamage(surface);

        // A destroyed surface has no damage record
        cGwsLibrary::destroySurface(surface);
        bool thrown = false;
        try
        {
            cGwsLibrary::addSurfaceDamage(surface, 0, 0, 1, 1);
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
        test_frameExtents();
        test_hintsAndOwner();
        test_transientStacking();
        test_damage();
    }

    virtual cString getName() { return __FILE__; }
};

cTestLibraryGeometry g_globalTestLibraryGeometry;
