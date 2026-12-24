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
#include "GWS/Win95Style/win95Paint.h"
#include "tests.h"

/*
 * test_skinEdgeDiag.cpp
 *
 * The diagonal rule of DrawEdge. The hand pixels
 * are listed on the test palette (roles: F FACE, L LIGHT, H HILIGHT, S SHADOW, K DKSHADOW,
 * W WINDOW, X FRAME, all distinct). The reference is brute force: every pixel is tested against the table
 * (lines, the closed polygon by sign tests, the edges by the line rule) and each row is filled from its leftmost
 * to its rightmost pixel.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

const uint32 MAGENTA = 0x00FF00FF;   // untouched pixels

// The test palette roles (0x00RRGGBB)
const uint32 cF = 0x0000FF, cL = 0x00FF00, cH = 0xFFFF00, cS = 0x800080, cK = 0x008080, cW = 0xFFFFFF, cX = 0x000000;

const uint32 T_EDGE_RAISED = 0x5;
const uint32 T_BDR_RAISEDINNER = 0x4;
const uint32 T_BF_LEFT = 0x1, T_BF_TOP = 0x2, T_BF_RIGHT = 0x4, T_BF_BOTTOM = 0x8, T_BF_RECT = 0xF, T_BF_DIAGONAL = 0x10;
const uint32 T_BF_MIDDLE = 0x800, T_BF_SOFT = 0x1000, T_BF_ADJUST = 0x2000, T_BF_FLAT = 0x4000, T_BF_MONO = 0x8000;
const uint32 ENDTOPLEFT = 0x13, ENDTOPRIGHT = 0x16, ENDBOTTOMLEFT = 0x19, ENDBOTTOMRIGHT = 0x1C;

void makeSurface(cRasterSurface& surface, uint32 width, uint32 height)
{
    surface.createOwned(width, height, cRasterFormat::makeBgrx32(), false, 4);
    surface.fillAll(surface.pixelFromRGB(0xFF, 0x00, 0xFF));
}

uint32 rgbAt(const cRasterSurface& surface, int32 x, int32 y)
{
    pixelFormat pixel = 0;
    if (!surface.peekPixel(x, y, pixel))
        return 0xFFFFFFFF;
    color rgba;
    surface.rgbFromPixel(pixel, rgba);
    return ((uint32)rgba.red << 16) | ((uint32)rgba.green << 8) | (uint32)rgba.blue;
}

// The test palette: the seven roles on a Win95 painter
void setTestPalette(cSkinPainter& p)
{
    p.palette().setSysColor(15, cF);
    p.palette().setSysColor(22, cL);
    p.palette().setSysColor(20, cH);
    p.palette().setSysColor(16, cS);
    p.palette().setSysColor(21, cK);
    p.palette().setSysColor(5, cW);
    p.palette().setSysColor(6, cX);
}

// ---- the reference (brute force, the rule written out again) -------------------------------------------

// Integer round(p / q), q > 0, halves away from zero
int64 refRound(int64 p, int64 q)
{
    if (p >= 0)
        return (2 * p + q) / (2 * q);
    return -((-2 * p + q) / (2 * q));
}

struct cRefPoint { int64 x, y; };

// Pixel j (0..m) of the segment a -> b, the line rule
bool refOnSegment(const cRefPoint& a, const cRefPoint& b, int64 x, int64 y)
{
    int64 dx = b.x - a.x, dy = b.y - a.y;
    int64 m = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
    if (m == 0)
        return a.x == x && a.y == y;
    for (int64 j = 0; j <= m; j++)
        if (a.x + refRound(j * dx, m) == x && a.y + refRound(j * dy, m) == y)
            return true;
    return false;
}

// Inside or on the closed polygon: all cross products >= 0 or all <= 0
bool refInside(const cRefPoint* v, int64 x, int64 y)
{
    bool pos = true, neg = true;
    for (int32 i = 0; i < 4; i++)
    {
        const cRefPoint& p = v[i];
        const cRefPoint& q = v[(i + 1) & 3];
        int64 cross = (q.x - p.x) * (y - p.y) - (q.y - p.y) * (x - p.x);
        if (cross < 0) pos = false;
        if (cross > 0) neg = false;
    }
    return pos || neg;
}

// Reference of drawEdge with T_BF_DIAGONAL on a W x H rect at (0,0) of an S x S surface: fills 'expect'
// (row-major, stride S, MAGENTA where untouched) and returns the validity; 'adjusted' gets the rect inside rings.
bool refDiagonal(const cSkinPainter& painter, int32 W, int32 H, uint32 edge, uint32 flags, int32 S,
                 uint32* expect, cRasterRect& adjusted)
{
    uint32 sides = flags & T_BF_RECT;
    uint32 outer = edge & 3, inner = edge & 0xC;
    bool mono = (flags & T_BF_MONO) != 0, flat = (flags & T_BF_FLAT) != 0, soft = (flags & T_BF_SOFT) != 0;
    bool valid = mono || flat || (outer != 3 && inner != 0xC);
    uint32 bits[2] = { 0, 0 };
    int32 n = 0;
    if (outer) bits[n++] = outer;
    if (inner) bits[n++] = inner;
    int32 drawn = valid ? n : ((outer != 0 && outer != 3) ? 1 : 0);
    int32 nl = (sides & T_BF_LEFT) ? n : 0, nt = (sides & T_BF_TOP) ? n : 0;
    int32 nr = (sides & T_BF_RIGHT) ? n : 0, nb = (sides & T_BF_BOTTOM) ? n : 0;
    adjusted = cRasterRect(nl, nt, W - nr, H - nb);

    int64 D = (W < H) ? W : H;
    if (D <= 0)
        return valid;
    int64 a = n;
    const cSkinPainter& p = painter;
    // ring colours of the two lines, then the BR column when the sides include BOTTOM
    uint32 lineColour[2] = { 0, 0 };
    for (int32 i = 0; i < drawn; i++)
    {
        uint32 tl, br;
        if (mono)
            tl = br = (i == 0 && outer) ? p.palette().getSysColor(6) : p.palette().getSysColor(5);
        else if (flat)
            tl = br = (i == 0 && outer) ? p.palette().getSysColor(16) : p.palette().getSysColor(15);
        else
        {
            uint32 hi = p.palette().getSysColor(20), lo = p.palette().getSysColor(22);
            uint32 sh = p.palette().getSysColor(16), dk = p.palette().getSysColor(21);
            uint32 bit = bits[i];
            if (bit == 1) { tl = soft ? hi : lo; br = dk; }
            else if (bit == 2) { tl = soft ? dk : sh; br = hi; }
            else if (bit == 4) { tl = soft ? lo : hi; br = sh; }
            else { tl = soft ? sh : dk; br = lo; }
        }
        lineColour[i] = (sides & T_BF_BOTTOM) ? br : tl;
    }
    // the line geometry of the row of the table (written as the table lists it)
    struct { int64 x, y, sx, sy, count; } lines[2] = { { 0, 0, 1, 1, D }, { 0, 0, 1, 1, D - 1 } };
    cRefPoint P[4];
    int64 L = 0, T = 0, R = W, B = H;
    bool s_in_1 = (sides == 0 || sides == 1 || sides == 8 || sides == 9);
    bool s_in_3 = (sides == 6 || sides == 7 || sides == 14 || sides == 15);
    bool s_in_5 = (sides == 2 || sides == 10 || sides == 11);
    bool s_in_6 = (sides == 4 || sides == 5 || sides == 13);
    if (s_in_1)
    {
        lines[0] = { L, B - 1, 1, -1, D };
        lines[1] = { L + D - 2, B - D, -1, 1, D - 1 };
        P[0] = { L + D - 1 - a, B - D }; P[1] = { L, T }; P[2] = { L, B - 1 - a }; P[3] = P[2];
    }
    else if (sides == 12)
    {
        lines[0] = { L, T, 1, 1, D };
        lines[1] = { L + D - 2, T + D - 1, -1, -1, D - 1 };
        P[0] = { L + D - 1 - a, T + D - 1 }; P[1] = { L, B - 1 }; P[2] = { L, T + a }; P[3] = P[2];
    }
    else if (s_in_3)
    {
        lines[0] = { L, B - 1, 1, -1, D };
        lines[1] = { L + 1, B - 1, 1, -1, D - 1 };
        P[0] = { L + D - 1, B - D + a }; P[1] = { R - 1, T + a }; P[2] = { R - 1, B - 1 }; P[3] = { L + a, B - 1 };
    }
    else if (sides == 3)
    {
        lines[0] = { L, T, 1, 1, D };
        lines[1] = { L + D - 1, T + D - 2, -1, -1, D - 1 };
        P[0] = { L + a, T }; P[1] = { R - 1, T }; P[2] = { R - 1, B - 1 - a }; P[3] = { L + D - 1, T + D - 1 - a };
    }
    else if (s_in_5)
    {
        lines[0] = { L, B - 1, 1, -1, D };
        lines[1] = { L + 1, B - 2, 1, -1, D - 1 };
        P[0] = { L + D - 1, B - D }; P[1] = { R - 1, T }; P[2] = { R - 1, B - 1 - a }; P[3] = { L + a, B - 1 - a };
    }
    else if (s_in_6)
    {
        lines[0] = { L, B - 1, 1, -1, D };
        lines[1] = { L, B - 1, 1, -1, D - 1 };
        P[0] = { L, B - 1 }; P[1] = { L, T + a }; P[2] = { L + D - 1 - a, B - D + a }; P[3] = P[2];
    }
    else
        return valid;   // all sixteen side sets are covered above; kept for the compiler

    for (int32 l = 0; l < 2; l++)
    {
        if (l >= drawn)
            break;
        for (int64 k = 0; k < lines[l].count; k++)
        {
            int64 x = lines[l].x + lines[l].sx * k, y = lines[l].y + lines[l].sy * k;
            if (x >= 0 && y >= 0 && x < W && y < H)
                expect[y * S + x] = lineColour[l];
        }
    }
    if (valid && (flags & T_BF_MIDDLE) && D > a)
    {
        uint32 fill = mono ? p.palette().getSysColor(5) : p.palette().getSysColor(15);
        for (int64 y = 0; y < H; y++)
        {
            int64 lo = 0, hi = -1;
            for (int64 x = 0; x < W; x++)
                if (refInside(P, x, y) || refOnSegment(P[0], P[1], x, y) || refOnSegment(P[1], P[2], x, y) ||
                    refOnSegment(P[2], P[3], x, y) || refOnSegment(P[3], P[0], x, y))
                {
                    if (hi < lo) lo = x;
                    hi = x;
                }
            for (int64 x = lo; hi >= lo && x <= hi; x++)
                expect[y * S + x] = fill;
        }
    }
    return valid;
}

} // namespace

class cTestSkinEdgeDiag : public cTestObject
{
public:
    void expectAt(const cRasterSurface& surface, int32 x, int32 y, uint32 rgb)
    {
        TESTS_ASSERT_EQUAL(rgbAt(surface, x, y), rgb);
    }

    // The hand pixels: rect (0,0,W,H) on a surface of the same size.
    void test_hand_pixels()
    {
        cWin95Painter painter;
        setTestPalette(painter);
        cRasterSurface surface;
        cRasterRect A;
        // ENDTOPRIGHT, T_BF_ADJUST
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, ENDTOPRIGHT | T_BF_MIDDLE | T_BF_ADJUST, &A));
        }
        TESTS_ASSERT_EQUAL(A, cRasterRect(0, 2, 6, 8));
        expectAt(surface, 0, 7, cL); expectAt(surface, 7, 0, cL); expectAt(surface, 1, 7, cH); expectAt(surface, 4, 4, cH);
        expectAt(surface, 7, 1, cH); expectAt(surface, 2, 7, cF); expectAt(surface, 7, 7, cF);
        expectAt(surface, 3, 3, MAGENTA); expectAt(surface, 0, 0, MAGENTA);
        // ENDBOTTOMLEFT
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, ENDBOTTOMLEFT | T_BF_MIDDLE | T_BF_ADJUST, &A));
        }
        TESTS_ASSERT_EQUAL(A, cRasterRect(2, 0, 8, 6));
        expectAt(surface, 7, 0, cK); expectAt(surface, 0, 7, cK); expectAt(surface, 6, 0, cS); expectAt(surface, 0, 6, cS);
        expectAt(surface, 0, 0, cF); expectAt(surface, 5, 0, cF); expectAt(surface, 4, 4, MAGENTA); expectAt(surface, 7, 7, MAGENTA);
        // ENDBOTTOMRIGHT
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, ENDBOTTOMRIGHT | T_BF_MIDDLE | T_BF_ADJUST, &A));
        }
        TESTS_ASSERT_EQUAL(A, cRasterRect(0, 0, 6, 6));
        expectAt(surface, 0, 0, cK); expectAt(surface, 7, 7, cK); expectAt(surface, 0, 1, cS); expectAt(surface, 6, 7, cS);
        expectAt(surface, 0, 2, cF); expectAt(surface, 0, 7, cF); expectAt(surface, 5, 7, cF);
        expectAt(surface, 1, 0, MAGENTA); expectAt(surface, 7, 0, MAGENTA);
        // ENDTOPLEFT
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, ENDTOPLEFT | T_BF_MIDDLE | T_BF_ADJUST, &A));
        }
        TESTS_ASSERT_EQUAL(A, cRasterRect(2, 2, 8, 8));
        expectAt(surface, 0, 0, cL); expectAt(surface, 7, 7, cL); expectAt(surface, 1, 0, cH); expectAt(surface, 7, 6, cH);
        expectAt(surface, 2, 0, cF); expectAt(surface, 7, 0, cF); expectAt(surface, 7, 5, cF);
        expectAt(surface, 0, 1, MAGENTA); expectAt(surface, 0, 7, MAGENTA);
        // T_BF_DIAGONAL alone, T_BF_DIAGONAL|T_BF_RECT
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, T_BF_DIAGONAL | T_BF_MIDDLE, NULL));
        }
        expectAt(surface, 7, 0, cL); expectAt(surface, 0, 7, cL); expectAt(surface, 6, 0, cH); expectAt(surface, 0, 6, cH);
        expectAt(surface, 0, 0, cF); expectAt(surface, 7, 7, MAGENTA);
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, T_BF_DIAGONAL | T_BF_RECT | T_BF_MIDDLE | T_BF_ADJUST, &A));
        }
        TESTS_ASSERT_EQUAL(A, cRasterRect(2, 2, 6, 6));
        expectAt(surface, 7, 0, cK); expectAt(surface, 1, 7, cS); expectAt(surface, 7, 7, cF); expectAt(surface, 0, 0, MAGENTA);
        // DIAGONAL|TOP, DIAGONAL|RIGHT
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, T_BF_DIAGONAL | T_BF_TOP | T_BF_MIDDLE, NULL));
        }
        expectAt(surface, 0, 7, cL); expectAt(surface, 1, 6, cH); expectAt(surface, 2, 5, cF); expectAt(surface, 7, 0, cF);
        expectAt(surface, 7, 5, cF); expectAt(surface, 0, 0, MAGENTA); expectAt(surface, 7, 7, MAGENTA);
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, T_BF_DIAGONAL | T_BF_RIGHT | T_BF_MIDDLE, NULL));
        }
        expectAt(surface, 7, 0, cL); expectAt(surface, 6, 1, cH); expectAt(surface, 5, 2, cF); expectAt(surface, 0, 2, cF);
        expectAt(surface, 0, 7, cF); expectAt(surface, 0, 0, MAGENTA); expectAt(surface, 7, 7, MAGENTA);
        // without T_BF_MIDDLE the lower right stays; T_BF_SOFT and T_BF_FLAT / T_BF_MONO colours
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, ENDTOPRIGHT, NULL);
        }
        expectAt(surface, 7, 7, MAGENTA);
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, ENDTOPRIGHT | T_BF_SOFT, NULL);
        }
        expectAt(surface, 0, 7, cH); expectAt(surface, 1, 7, cL);
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, ENDBOTTOMLEFT | T_BF_SOFT, NULL);
        }
        expectAt(surface, 7, 0, cK);
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, ENDTOPRIGHT | T_BF_FLAT | T_BF_MIDDLE, NULL);
        }
        expectAt(surface, 0, 7, cS); expectAt(surface, 1, 7, cF); expectAt(surface, 7, 7, cF);
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_EDGE_RAISED, ENDTOPRIGHT | T_BF_MONO | T_BF_MIDDLE, NULL);
        }
        expectAt(surface, 0, 7, cX); expectAt(surface, 1, 7, cW); expectAt(surface, 7, 7, cW);
        // T_BDR_RAISEDINNER alone, ENDTOPRIGHT: the outer line is H at x + y = 7 and the middle x + y >= 8
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), T_BDR_RAISEDINNER, ENDTOPRIGHT | T_BF_MIDDLE | T_BF_ADJUST, &A));
        }
        TESTS_ASSERT_EQUAL(A, cRasterRect(0, 1, 7, 8));
        expectAt(surface, 0, 7, cH); expectAt(surface, 7, 0, cH); expectAt(surface, 4, 3, cH);
        expectAt(surface, 1, 6, cH); expectAt(surface, 2, 5, cH); expectAt(surface, 6, 2, cF); expectAt(surface, 7, 1, cF);
        // invalid: edge 3 draws nothing; edge 0xD draws the outer line only
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(!painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), 3, ENDTOPRIGHT | T_BF_MIDDLE | T_BF_ADJUST, &A));
        }
        TESTS_ASSERT_EQUAL(A, cRasterRect(0, 1, 7, 8));
        TESTS_ASSERT_EQUAL(rgbAt(surface, 0, 7), MAGENTA);
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(!painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), 0xD, ENDTOPRIGHT | T_BF_MIDDLE | T_BF_ADJUST, &A));
        }
        TESTS_ASSERT_EQUAL(A, cRasterRect(0, 2, 6, 8));
        expectAt(surface, 0, 7, cL); expectAt(surface, 3, 3, MAGENTA); expectAt(surface, 7, 7, MAGENTA);
        // edge 0 | MIDDLE: the middle x + y >= 7
        makeSurface(surface, 8, 8);
        {
            cSkinDC dc(surface);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 8, 8), 0, ENDTOPRIGHT | T_BF_MIDDLE, NULL));
        }
        expectAt(surface, 0, 6, MAGENTA); expectAt(surface, 0, 7, cF); expectAt(surface, 1, 6, cF); expectAt(surface, 6, 0, MAGENTA);
        // wide and tall rects
        cRasterSurface wide;
        makeSurface(wide, 12, 6);
        {
            cSkinDC dc(wide);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 12, 6), T_EDGE_RAISED, ENDTOPRIGHT | T_BF_MIDDLE, NULL));
        }
        expectAt(wide, 0, 5, cL); expectAt(wide, 5, 0, cL); expectAt(wide, 1, 5, cH); expectAt(wide, 5, 1, cH);
        expectAt(wide, 5, 2, cF); expectAt(wide, 11, 2, cF); expectAt(wide, 11, 5, cF); expectAt(wide, 2, 5, cF);
        expectAt(wide, 6, 0, MAGENTA); expectAt(wide, 6, 1, MAGENTA); expectAt(wide, 11, 1, MAGENTA);
        cRasterSurface tall;
        makeSurface(tall, 6, 12);
        {
            cSkinDC dc(tall);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 6, 12), T_EDGE_RAISED, ENDTOPRIGHT | T_BF_MIDDLE, NULL));
        }
        expectAt(tall, 0, 11, cL); expectAt(tall, 4, 7, cL); expectAt(tall, 1, 11, cH); expectAt(tall, 4, 8, cH);
        expectAt(tall, 3, 10, cF); expectAt(tall, 5, 11, cF); expectAt(tall, 5, 2, cF); expectAt(tall, 5, 6, cF);
        expectAt(tall, 5, 7, cF); expectAt(tall, 5, 1, MAGENTA); expectAt(tall, 4, 6, MAGENTA); expectAt(tall, 0, 0, MAGENTA);
        cRasterSurface tallTL;
        makeSurface(tallTL, 6, 12);
        {
            cSkinDC dc(tallTL);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 6, 12), T_EDGE_RAISED, ENDTOPLEFT | T_BF_MIDDLE, NULL));
        }
        expectAt(tallTL, 0, 0, cL); expectAt(tallTL, 4, 4, cL); expectAt(tallTL, 1, 0, cH); expectAt(tallTL, 4, 3, cH);
        expectAt(tallTL, 2, 0, cF); expectAt(tallTL, 5, 3, cF); expectAt(tallTL, 5, 4, cF); expectAt(tallTL, 5, 5, cF);
        expectAt(tallTL, 5, 9, cF); expectAt(tallTL, 5, 10, MAGENTA); expectAt(tallTL, 0, 1, MAGENTA);
        cRasterSurface tallBR;
        makeSurface(tallBR, 6, 12);
        {
            cSkinDC dc(tallBR);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 6, 12), T_EDGE_RAISED, ENDBOTTOMRIGHT | T_BF_MIDDLE, NULL));
        }
        expectAt(tallBR, 0, 0, cK); expectAt(tallBR, 5, 5, cK); expectAt(tallBR, 0, 1, cS); expectAt(tallBR, 4, 5, cS);
        expectAt(tallBR, 3, 5, cF); expectAt(tallBR, 2, 6, cF); expectAt(tallBR, 2, 7, cF); expectAt(tallBR, 1, 8, cF);
        expectAt(tallBR, 0, 11, cF); expectAt(tallBR, 3, 6, MAGENTA); expectAt(tallBR, 1, 11, MAGENTA);
        // tiny rects: rings of the diagonal and no middle when D <= a
        cRasterSurface tiny;
        makeSurface(tiny, 3, 3);
        {
            cSkinDC dc(tiny);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 3, 3), T_EDGE_RAISED, ENDTOPRIGHT | T_BF_MIDDLE, NULL));
        }
        expectAt(tiny, 0, 2, cL); expectAt(tiny, 1, 1, cL); expectAt(tiny, 2, 0, cL); expectAt(tiny, 1, 2, cH);
        expectAt(tiny, 2, 1, cH); expectAt(tiny, 2, 2, cF); expectAt(tiny, 0, 0, MAGENTA);
        makeSurface(tiny, 2, 2);
        {
            cSkinDC dc(tiny);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 2, 2), T_EDGE_RAISED, ENDTOPRIGHT | T_BF_MIDDLE, NULL));
        }
        expectAt(tiny, 0, 1, cL); expectAt(tiny, 1, 0, cL); expectAt(tiny, 1, 1, cH);
        makeSurface(tiny, 1, 1);
        {
            cSkinDC dc(tiny);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 1, 1), T_EDGE_RAISED, ENDTOPRIGHT | T_BF_MIDDLE, NULL));
        }
        expectAt(tiny, 0, 0, cL);
        makeSurface(tiny, 5, 5);
        {
            cSkinDC dc(tiny);
            TESTS_ASSERT(painter.drawEdge(dc, cRasterRect(0, 0, 0, 5), T_EDGE_RAISED, ENDTOPRIGHT | T_BF_MIDDLE | T_BF_ADJUST, &A));
        }
        TESTS_ASSERT_EQUAL(countTouched(tiny), 0);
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

    // Every edge x side set x mode x middle, on 8x8, 12x6 and 6x12, against the reference; and the result and
    // the adjusted rect.
    void test_reference()
    {
        cWin95Painter painter;
        setTestPalette(painter);
        const int32 sizes[3][2] = { { 8, 8 }, { 12, 6 }, { 6, 12 } };
        const uint32 modes[4] = { 0, T_BF_SOFT, T_BF_FLAT, T_BF_MONO };
        for (int32 si = 0; si < 3; si++)
        {
            int32 W = sizes[si][0], H = sizes[si][1];
            const int32 S = 14;
            for (uint32 edge = 0; edge < 16; edge++)
                for (uint32 mi = 0; mi < 4; mi++)
                    for (uint32 sides = 0; sides < 16; sides++)
                        for (uint32 middle = 0; middle < 2; middle++)
                        {
                            uint32 flags = T_BF_DIAGONAL | sides | modes[mi] | (middle ? T_BF_MIDDLE : 0);
                            cRasterSurface surface;
                            makeSurface(surface, S, S);
                            cSkinDC dc(surface);
                            cRasterRect A;
                            bool result = painter.drawEdge(dc, cRasterRect(0, 0, W, H), edge, flags, &A);
                            uint32 expect[14 * 14];
                            for (int32 i = 0; i < S * S; i++)
                                expect[i] = MAGENTA;
                            cRasterRect refA;
                            bool refResult = refDiagonal(painter, W, H, edge, flags, S, expect, refA);
                            TESTS_ASSERT_EQUAL(result, refResult);
                            TESTS_ASSERT_EQUAL(A, refA);
                            for (int32 y = 0; y < S; y++)
                                for (int32 x = 0; x < S; x++)
                                    if (rgbAt(surface, x, y) != expect[y * S + x])
                                    {
                                        // a mismatch: the test fails here, on the first differing pixel
                                        TESTS_ASSERT_EQUAL(rgbAt(surface, x, y), expect[y * S + x]);
                                    }
                        }
        }
    }

    // No pixel outside the rect for sizes 0..9 x 0..9 with every flag set; and the square-of-2^27 in a clip
    void test_bounds_and_huge()
    {
        cWin95Painter painter;
        setTestPalette(painter);
        for (int32 w = 0; w <= 9; w++)
            for (int32 h = 0; h <= 9; h++)
                for (uint32 edge = 0; edge < 16; edge++)
                    for (uint32 sides = 0; sides < 16; sides++)
                    {
                        cRasterSurface surface;
                        makeSurface(surface, 14, 14);
                        cSkinDC dc(surface);
                        cRasterRect rect(2, 2, 2 + w, 2 + h);
                        painter.drawEdge(dc, rect, edge, T_BF_DIAGONAL | sides | T_BF_MIDDLE | T_BF_SOFT, NULL);
                        for (int32 y = 0; y < 14; y++)
                            for (int32 x = 0; x < 14; x++)
                                if (!rect.contains(x, y))
                                    TESTS_ASSERT_EQUAL(rgbAt(surface, x, y), MAGENTA);
                    }
        // A 2^27 square on a 16x16 surface: the clip (4,4,12,12) is the only part that changes, and the middle
        // (x + y >= 0 side of the polygon) fills it
        cRasterSurface surface;
        makeSurface(surface, 16, 16);
        cSkinDC dc(surface);
        dc.setClipRect(cRasterRect(4, 4, 12, 12));
        uint64 t0 = cOS::getMonotonicNanoseconds();
        painter.drawEdge(dc, cRasterRect(0, 0, 1 << 27, 1 << 27), T_EDGE_RAISED, ENDBOTTOMLEFT | T_BF_MIDDLE, NULL);
        uint64 t1 = cOS::getMonotonicNanoseconds();
        TESTS_ASSERT((t1 - t0) <= (uint64)50000000);
        for (int32 y = 0; y < 16; y++)
            for (int32 x = 0; x < 16; x++)
                if (!(x >= 4 && x < 12 && y >= 4 && y < 12))
                    TESTS_ASSERT_EQUAL(rgbAt(surface, x, y), MAGENTA);
        // inside the clip the table gives the middle (FACE) everywhere (P0..P3 span x + y <= 2^27 - 3)
        TESTS_ASSERT_EQUAL(rgbAt(surface, 4, 4), cF);
        TESTS_ASSERT_EQUAL(rgbAt(surface, 11, 11), cF);
    }

    virtual void test()
    {
        test_hand_pixels();
        test_reference();
        test_bounds_and_huge();
    }

    virtual cString getName() { return __FILE__; }
};

cTestSkinEdgeDiag g_globalTestSkinEdgeDiag;
