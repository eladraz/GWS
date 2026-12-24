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
#include "xStl/os/os.h"
#include "GWS/skinDC.h"
#include "GWS/skinFrame.h"
#include "GWS/skinPainter.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "GWS/Win95Style/win95Paint.h"
#include "tests.h"

/*
 * test_skinEdge.cpp
 *
 * cSkinPainter::drawEdge without diagonals.
 * The hand pixels are listed per case; the reference is a per-pixel evaluation of the rule.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

const uint32 MAGENTA = 0x00FF00FF;

// Win95 and Motif colours used by the hand pixels (0x00RRGGBB)
const uint32 WIN95_FACE = 0xC0C0C0, WIN95_WHITE = 0xFFFFFF, WIN95_SHADOW = 0x808080, WIN95_BLACK = 0x000000;
const uint32 MOTIF_LIGHT = 0xDADADA, MOTIF_SHADOW = 0x818181, MOTIF_DARK = 0x404040;

// Edge and flag values
const uint32 T_EDGE_RAISED = 0x5, T_EDGE_SUNKEN = 0xA, T_EDGE_ETCHED = 0x6, T_EDGE_BUMP = 0x9;
const uint32 T_BDR_RAISEDOUTER = 0x1, T_BDR_SUNKENOUTER = 0x2, T_BDR_RAISEDINNER = 0x4;
const uint32 T_BF_LEFT = 0x1, T_BF_TOP = 0x2, T_BF_RIGHT = 0x4, T_BF_BOTTOM = 0x8, T_BF_RECT = 0xF;
const uint32 T_BF_MIDDLE = 0x800, T_BF_SOFT = 0x1000, T_BF_ADJUST = 0x2000, T_BF_FLAT = 0x4000, T_BF_MONO = 0x8000;

void makeSurface(cRasterSurface& surface, uint32 width, uint32 height)
{
    surface.createOwned(width, height, cRasterFormat::makeBgrx32(), false, 4);
    surface.fillAll(surface.pixelFromRGB(0xFF, 0x00, 0xFF));
}

// The 0x00RRGGBB value of a pixel (0xFFFFFFFF outside the surface).
uint32 rgbAt(const cRasterSurface& surface, int32 x, int32 y)
{
    pixelFormat pixel = 0;
    if (!surface.peekPixel(x, y, pixel))
        return 0xFFFFFFFF;
    color rgba;
    surface.rgbFromPixel(pixel, rgba);
    return ((uint32)rgba.red << 16) | ((uint32)rgba.green << 8) | (uint32)rgba.blue;
}

bool sameSurface(const cRasterSurface& a, const cRasterSurface& b)
{
    if (a.getWidth() != b.getWidth() || a.getHeight() != b.getHeight())
        return false;
    for (int32 y = 0; y < (int32)a.getHeight(); y++)
        for (int32 x = 0; x < (int32)a.getWidth(); x++)
            if (rgbAt(a, x, y) != rgbAt(b, x, y))
                return false;
    return true;
}

int32 countTouched(const cRasterSurface& surface)
{
    int32 count = 0;
    for (int32 y = 0; y < (int32)surface.getHeight(); y++)
        for (int32 x = 0; x < (int32)surface.getWidth(); x++)
            if (rgbAt(surface, x, y) != MAGENTA)
                count++;
    return count;
}

// Rect inside n rings on the sides of 'sides' (the reference copy).
cRasterRect refInset(const cRasterRect& r, int32 n, uint32 sides)
{
    return cRasterRect(r.left + ((sides & T_BF_LEFT) ? n : 0), r.top + ((sides & T_BF_TOP) ? n : 0),
                       r.right - ((sides & T_BF_RIGHT) ? n : 0), r.bottom - ((sides & T_BF_BOTTOM) ? n : 0));
}

// Reference of one pixel: returns true and its colour when the pixel is painted.
// The palette index of each role is the one of the edge rule.
bool refPixel(const cMotifPalette& p, const cRasterRect& rect, uint32 edge, uint32 flags,
              int32 x, int32 y, uint32& out)
{
    uint32 sides = flags & T_BF_RECT;
    uint32 outer = edge & 3, inner = edge & 0xC;
    bool mono = (flags & T_BF_MONO) != 0, flat = (flags & T_BF_FLAT) != 0, soft = (flags & T_BF_SOFT) != 0;
    bool valid = mono || flat || (outer != 3 && inner != 0xC);
    uint32 bits[2];
    int32 n = 0;
    if (outer) bits[n++] = outer;
    if (inner) bits[n++] = inner;
    int32 drawn = valid ? n : ((outer != 0 && outer != 3) ? 1 : 0);
    bool painted = false;
    for (int32 i = 0; i < drawn; i++)
    {
        cRasterRect r = refInset(rect, i, sides);
        if (r.isEmpty())
            break;
        if (!r.contains(x, y))
            continue;
        bool top = (sides & T_BF_TOP) && y == r.top;
        bool left = (sides & T_BF_LEFT) && x == r.left;
        bool bottom = (sides & T_BF_BOTTOM) && y == r.bottom - 1;
        bool right = (sides & T_BF_RIGHT) && x == r.right - 1;
        if (!(top || left || bottom || right))
            continue;
        uint32 tl = 0, br = 0;
        if (mono)
            tl = br = (i == 0 && outer) ? p.getSysColor(6) : p.getSysColor(5);
        else if (flat)
            tl = br = (i == 0 && outer) ? p.getSysColor(16) : p.getSysColor(15);
        else
        {
            uint32 hi = p.getSysColor(20), lo = p.getSysColor(22), sh = p.getSysColor(16), dk = p.getSysColor(21);
            switch (bits[i])
            {
            case T_BDR_RAISEDOUTER: tl = soft ? hi : lo; br = dk; break;
            case T_BDR_SUNKENOUTER: tl = soft ? dk : sh; br = hi; break;
            case T_BDR_RAISEDINNER: tl = soft ? lo : hi; br = sh; break;
            default:              tl = soft ? sh : dk; br = lo; break;
            }
        }
        out = (bottom || right) ? br : tl;
        painted = true;
    }
    cRasterRect area = refInset(rect, n, sides);
    if (valid && (flags & T_BF_MIDDLE) && !area.isEmpty() && area.contains(x, y) && !painted)
    {
        out = mono ? p.getSysColor(5) : p.getSysColor(15);
        painted = true;
    }
    return painted;
}

} // namespace

class cTestSkinEdge : public cTestObject
{
public:
    // The hand pixels: one surface (8x6, magenta), a list of (x, y, rgb) and the result/adjusted.
    struct cCase
    {
        uint32 edge, flags;
        bool result;
        cRasterRect adjusted;
    };

    void expectPixels(const cRasterSurface& surface, const int32* xy, uint32 count, const uint32* colours)
    {
        for (uint32 i = 0; i < count; i++)
            TESTS_ASSERT_EQUAL(rgbAt(surface, xy[2 * i], xy[2 * i + 1]), colours[i]);
    }

    void test_hand_win95()
    {
        cWin95Painter painter;
        cRasterSurface surface;
        cRasterRect A;
        cRasterRect rect(0, 0, 8, 6);
        // T_EDGE_RAISED
        makeSurface(surface, 8, 6);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawEdge(dc, rect, T_EDGE_RAISED, T_BF_RECT, &A));
        TESTS_ASSERT_EQUAL(A, cRasterRect(2, 2, 6, 4));
        int32 p1[] = { 0,0, 6,0, 7,0, 0,5, 1,1, 6,1, 1,4, 2,2 };
        uint32 c1[] = { WIN95_FACE, WIN95_FACE, WIN95_BLACK, WIN95_BLACK, WIN95_WHITE, WIN95_SHADOW, WIN95_SHADOW, MAGENTA };
        expectPixels(surface, p1, 8, c1);
        // T_EDGE_RAISED soft
        makeSurface(surface, 8, 6);
        TESTS_ASSERT(painter.drawEdge(dc, rect, T_EDGE_RAISED, T_BF_RECT | T_BF_SOFT, &A));
        int32 p2[] = { 0,0, 1,1 };
        uint32 c2[] = { WIN95_WHITE, WIN95_FACE };
        expectPixels(surface, p2, 2, c2);
        // T_EDGE_SUNKEN | T_BF_MIDDLE
        makeSurface(surface, 8, 6);
        TESTS_ASSERT(painter.drawEdge(dc, rect, T_EDGE_SUNKEN, T_BF_RECT | T_BF_MIDDLE, &A));
        int32 p3[] = { 0,0, 7,0, 1,1, 6,1, 2,2 };
        uint32 c3[] = { WIN95_SHADOW, WIN95_WHITE, WIN95_BLACK, WIN95_FACE, WIN95_FACE };
        expectPixels(surface, p3, 5, c3);
        // ETCHED and BUMP
        makeSurface(surface, 8, 6);
        painter.drawEdge(dc, rect, T_EDGE_ETCHED, T_BF_RECT, NULL);
        int32 p4[] = { 0,0, 7,5, 1,1, 6,4 };
        uint32 c4[] = { WIN95_SHADOW, WIN95_WHITE, WIN95_WHITE, WIN95_SHADOW };
        expectPixels(surface, p4, 4, c4);
        makeSurface(surface, 8, 6);
        painter.drawEdge(dc, rect, T_EDGE_BUMP, T_BF_RECT, NULL);
        uint32 c5[] = { WIN95_FACE, WIN95_BLACK, WIN95_BLACK, WIN95_FACE };
        expectPixels(surface, p4, 4, c5);
        // T_EDGE_RAISED | T_BF_TOPLEFT
        makeSurface(surface, 8, 6);
        TESTS_ASSERT(painter.drawEdge(dc, rect, T_EDGE_RAISED, T_BF_TOP | T_BF_LEFT, &A));
        TESTS_ASSERT_EQUAL(A, cRasterRect(2, 2, 8, 6));
        int32 p6[] = { 7,0, 0,5, 7,1, 1,5, 7,5 };
        uint32 c6[] = { WIN95_FACE, WIN95_FACE, WIN95_WHITE, WIN95_WHITE, MAGENTA };
        expectPixels(surface, p6, 5, c6);
        // T_EDGE_SUNKEN | T_BF_BOTTOMRIGHT
        makeSurface(surface, 8, 6);
        TESTS_ASSERT(painter.drawEdge(dc, rect, T_EDGE_SUNKEN, T_BF_BOTTOM | T_BF_RIGHT, &A));
        TESTS_ASSERT_EQUAL(A, cRasterRect(0, 0, 6, 4));
        int32 p7[] = { 0,5, 7,0, 0,4, 6,0, 0,0 };
        uint32 c7[] = { WIN95_WHITE, WIN95_WHITE, WIN95_FACE, WIN95_FACE, MAGENTA };
        expectPixels(surface, p7, 5, c7);
        // T_EDGE_SUNKEN | FLAT | MIDDLE
        makeSurface(surface, 8, 6);
        TESTS_ASSERT(painter.drawEdge(dc, rect, T_EDGE_SUNKEN, T_BF_RECT | T_BF_FLAT | T_BF_MIDDLE, &A));
        int32 p8[] = { 0,0, 7,0, 0,5, 7,5, 1,1, 3,3 };
        uint32 c8[] = { WIN95_SHADOW, WIN95_SHADOW, WIN95_SHADOW, WIN95_SHADOW, WIN95_FACE, WIN95_FACE };
        expectPixels(surface, p8, 6, c8);
        // T_EDGE_RAISED | MONO | MIDDLE
        makeSurface(surface, 8, 6);
        painter.drawEdge(dc, rect, T_EDGE_RAISED, T_BF_RECT | T_BF_MONO | T_BF_MIDDLE, NULL);
        int32 p9[] = { 0,0, 7,5, 1,1, 3,3 };
        uint32 c9[] = { WIN95_BLACK, WIN95_BLACK, WIN95_WHITE, WIN95_WHITE };
        expectPixels(surface, p9, 4, c9);
        // T_BDR_RAISEDINNER alone, soft
        makeSurface(surface, 8, 6);
        TESTS_ASSERT(painter.drawEdge(dc, rect, T_BDR_RAISEDINNER, T_BF_RECT | T_BF_SOFT, &A));
        TESTS_ASSERT_EQUAL(A, cRasterRect(1, 1, 7, 5));
        int32 p10[] = { 0,0, 7,5, 1,1 };
        uint32 c10[] = { WIN95_FACE, WIN95_SHADOW, MAGENTA };
        expectPixels(surface, p10, 3, c10);
        // invalid: edge 3 | MIDDLE | ADJUST (nothing), edge 0xD (outer ring only)
        makeSurface(surface, 8, 6);
        TESTS_ASSERT(!painter.drawEdge(dc, rect, 3, T_BF_RECT | T_BF_MIDDLE | T_BF_ADJUST, &A));
        TESTS_ASSERT_EQUAL(A, cRasterRect(1, 1, 7, 5));
        TESTS_ASSERT_EQUAL(countTouched(surface), 0);
        makeSurface(surface, 8, 6);
        TESTS_ASSERT(!painter.drawEdge(dc, rect, 0xD, T_BF_RECT | T_BF_MIDDLE | T_BF_ADJUST, &A));
        TESTS_ASSERT_EQUAL(A, cRasterRect(2, 2, 6, 4));
        int32 p11[] = { 0,0, 7,5, 1,1 };
        uint32 c11[] = { WIN95_FACE, WIN95_BLACK, MAGENTA };
        expectPixels(surface, p11, 3, c11);
        // edge 0 | MIDDLE fills the whole rect
        makeSurface(surface, 8, 6);
        TESTS_ASSERT(painter.drawEdge(dc, rect, 0, T_BF_RECT | T_BF_MIDDLE, &A));
        TESTS_ASSERT_EQUAL(A, rect);
        TESTS_ASSERT_EQUAL(countTouched(surface), 48);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 7, 5), WIN95_FACE);
    }

    void test_hand_motif()
    {
        cMotifPainter painter;
        cRasterSurface surface;
        cRasterRect rect(0, 0, 8, 6);
        makeSurface(surface, 8, 6);
        cSkinDC dc(surface);
        TESTS_ASSERT(painter.drawEdge(dc, rect, T_EDGE_RAISED, T_BF_RECT, NULL));
        int32 p1[] = { 0,0, 7,0, 1,1, 6,1 };
        uint32 c1[] = { MOTIF_LIGHT, MOTIF_DARK, MOTIF_LIGHT, MOTIF_SHADOW };
        expectPixels(surface, p1, 4, c1);
        makeSurface(surface, 8, 6);
        painter.drawEdge(dc, rect, T_EDGE_SUNKEN, T_BF_RECT, NULL);
        int32 p2[] = { 0,0, 7,0, 1,1, 6,1 };
        uint32 c2[] = { MOTIF_SHADOW, MOTIF_LIGHT, MOTIF_DARK, MOTIF_LIGHT };
        expectPixels(surface, p2, 4, c2);
        makeSurface(surface, 8, 6);
        painter.drawEdge(dc, rect, T_EDGE_ETCHED, T_BF_RECT, NULL);
        int32 p3[] = { 0,0, 1,1 };
        uint32 c3[] = { MOTIF_SHADOW, MOTIF_LIGHT };
        expectPixels(surface, p3, 2, c3);
        // SetSysColors(COLOR_3DSHADOW, red): the sunken top-left is the shadow
        painter.palette().setSysColor(16, 0xFF0000);
        makeSurface(surface, 8, 6);
        painter.drawEdge(dc, rect, T_EDGE_SUNKEN, T_BF_RECT, NULL);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 0), (uint32)0xFF0000);
    }

    // Every edge x mode x side set x middle on an 8x6 surface against the per-pixel reference, both skins.
    void test_reference()
    {
        cWin95Painter win95;
        cMotifPainter motif;
        const cSkinPainter* painters[2] = { &win95, &motif };
        const uint32 modes[4] = { 0, T_BF_SOFT, T_BF_FLAT, T_BF_MONO };
        cRasterRect rect(0, 0, 8, 6);
        for (int pi = 0; pi < 2; pi++)
        {
            const cSkinPainter& painter = *painters[pi];
            for (uint32 edge = 0; edge < 16; edge++)
                for (uint32 mi = 0; mi < 4; mi++)
                    for (uint32 sides = 0; sides < 16; sides++)
                        for (uint32 middle = 0; middle < 2; middle++)
                        {
                            uint32 flags = sides | modes[mi] | (middle ? T_BF_MIDDLE : 0);
                            cRasterSurface surface;
                            makeSurface(surface, 8, 6);
                            cSkinDC dc(surface);
                            cRasterRect A;
                            bool result = painter.drawEdge(dc, rect, edge, flags, &A);
                            bool validRef = (modes[mi] == T_BF_FLAT) || (modes[mi] == T_BF_MONO) || (((edge & 3) != 3) && ((edge & 0xC) != 0xC));
                            TESTS_ASSERT_EQUAL(result, validRef);
                            cRasterSurface expected;
                            makeSurface(expected, 8, 6);
                            cSkinDC edc(expected);
                            int32 n = ((edge & 3) ? 1 : 0) + ((edge & 0xC) ? 1 : 0);
                            TESTS_ASSERT_EQUAL(A, refInset(rect, n, sides));
                            for (int32 y = 0; y < 6; y++)
                                for (int32 x = 0; x < 8; x++)
                                {
                                    uint32 colour = 0;
                                    if (refPixel(painter.palette(), rect, edge, flags, x, y, colour))
                                        edc.setPixel(x, y, colour);
                                }
                            TESTS_ASSERT(sameSurface(surface, expected));
                        }
        }
    }

    // T_BF_RECT and valid edges are the Win95 paintEdge, on every size 1..8 x 1..8 (normal and soft).
    void test_paintEdge_identity()
    {
        cWin95Painter painter;
        for (int32 w = 1; w <= 8; w++)
            for (int32 h = 1; h <= 8; h++)
                for (uint32 edge = 0; edge < 16; edge++)
                    for (int soft = 0; soft < 2; soft++)
                    {
                        if (((edge & 3) == 3) || ((edge & 0xC) == 0xC))
                            continue;
                        cRasterRect rect(0, 0, w, h);
                        cRasterSurface a, b;
                        makeSurface(a, 8, 8);
                        makeSurface(b, 8, 8);
                        cSkinDC dca(a), dcb(b);
                        painter.paintEdge(dca, rect, edge, soft != 0);
                        TESTS_ASSERT(painter.drawEdge(dcb, rect, edge, T_BF_RECT | (soft ? T_BF_SOFT : 0), NULL));
                        TESTS_ASSERT(sameSurface(a, b));
                    }
    }

    void test_empty_and_clip()
    {
        cWin95Painter painter;
        const cRasterRect empties[] = { cRasterRect(0, 0, 0, 5), cRasterRect(3, 3, 1, 1), cRasterRect(0, 0, 5, 0), cRasterRect(5, 5, 2, 2) };
        for (uint32 i = 0; i < 4; i++)
        {
            cRasterSurface surface;
            makeSurface(surface, 8, 8);
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawEdge(dc, empties[i], T_EDGE_RAISED, T_BF_RECT | T_BF_MIDDLE, NULL));
            TESTS_ASSERT_EQUAL(countTouched(surface), 0);
        }
        // A clip (4,4,8,8): nothing outside it changes, and the inside equals the unclipped render
        cRasterSurface clipped, full;
        makeSurface(clipped, 16, 16);
        makeSurface(full, 16, 16);
        cSkinDC dcClip(clipped);
        dcClip.setClipRect(cRasterRect(4, 4, 8, 8));
        cSkinDC dcFull(full);
        painter.drawEdge(dcClip, cRasterRect(0, 0, 16, 16), T_EDGE_RAISED, T_BF_RECT | T_BF_MIDDLE, NULL);
        painter.drawEdge(dcFull, cRasterRect(0, 0, 16, 16), T_EDGE_RAISED, T_BF_RECT | T_BF_MIDDLE, NULL);
        for (int32 y = 0; y < 16; y++)
            for (int32 x = 0; x < 16; x++)
            {
                if (x >= 4 && x < 8 && y >= 4 && y < 8) {
                    TESTS_ASSERT_EQUAL(rgbAt(clipped, x, y), rgbAt(full, x, y));
                } else {
                    TESTS_ASSERT_EQUAL(rgbAt(clipped, x, y), MAGENTA);
                }
            }
        // A 2^27 square on a 16x16 surface: the rings are the surface corner and the middle fills the rest.
        cRasterSurface huge;
        makeSurface(huge, 16, 16);
        cSkinDC dcHuge(huge);
        uint64 t0 = cOS::getMonotonicNanoseconds();
        painter.drawEdge(dcHuge, cRasterRect(0, 0, 1 << 27, 1 << 27), T_EDGE_RAISED, T_BF_RECT | T_BF_MIDDLE, NULL);
        uint64 t1 = cOS::getMonotonicNanoseconds();
        TESTS_ASSERT((t1 - t0) <= (uint64)50000000);
        TESTS_ASSERT_EQUAL(rgbAt(huge, 0, 0), WIN95_FACE);
        TESTS_ASSERT_EQUAL(rgbAt(huge, 15, 15), WIN95_FACE);
    }

    virtual void test()
    {
        test_hand_win95();
        test_hand_motif();
        test_reference();
        test_paintEdge_identity();
        test_empty_and_clip();
    }

    virtual cString getName() { return __FILE__; }
};

cTestSkinEdge g_globalTestSkinEdge;
