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
#include "GWS/skinFrame.h"
#include "GWS/skinEdgeInternal.h"

/*
 * skinEdgeDiag.cpp
 *
 * The diagonal rule of DrawEdge: two one-pixel 45 degree lines anchored at
 * the square of the rect's left side, and a filled convex polygon (the middle). The table gives the
 * lines, the polygon and the line rule for the sixteen side sets (six rows). Everything is integer: the polygon
 * covers the lattice points inside or on it (exact sign tests) and the pixels of its edges (the line rule, round
 * half away from zero). Each row of the fill is one span, computed per row with no per-pixel loop over the rect:
 * the work is bounded by the rows and the columns of the clip bounds.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

// floor(n / d) and ceil(n / d) for d != 0
int64 floorDiv(int64 n, int64 d)
{
    int64 q = n / d;
    int64 r = n % d;
    if (r != 0 && ((r < 0) != (d < 0)))
        q--;
    return q;
}

int64 ceilDiv(int64 n, int64 d)
{
    return -floorDiv(-n, d);
}

// round(p / q) for q > 0, halves away from zero
int64 roundDiv(int64 p, int64 q)
{
    if (p >= 0)
        return floorDiv(2 * p + q, 2 * q);
    return -floorDiv(-2 * p + q, 2 * q);
}

int64 absValue(int64 v)
{
    return (v < 0) ? -v : v;
}

struct cDiagPoint
{
    int64 x;
    int64 y;
};

// The first j in [0, m + 1] with g(j) >= v, where g(j) = round(j delta / m) for delta > 0 and -round(j delta / m)
// for delta < 0 (both non-decreasing in j); m + 1 when there is none. m > 0.
int64 firstAtLeast(int64 delta, int64 m, int64 v)
{
    int64 lo = 0, hi = m + 1;
    while (lo < hi)
    {
        int64 mid = (lo + hi) / 2;
        int64 g = roundDiv(mid * delta, m);
        if (delta < 0)
            g = -g;
        if (g >= v)
            hi = mid;
        else
            lo = mid + 1;
    }
    return lo;
}

// The x range (inclusive) of the line-rule pixels of the segment a -> b that lie on row y; false when none.
// Pixel j of the segment is (a.x + round(j dx / m), a.y + round(j dy / m)), m = max(|dx|, |dy|), j in [0, m].
// Both coordinates are monotone in j, so the pixels on one row are a contiguous j range.
bool segmentRowSpan(const cDiagPoint& a, const cDiagPoint& b, int64 y, int64& xlo, int64& xhi)
{
    int64 dx = b.x - a.x;
    int64 dy = b.y - a.y;
    int64 m = (absValue(dx) > absValue(dy)) ? absValue(dx) : absValue(dy);
    if (m == 0)
    {
        if (a.y != y)
            return false;
        xlo = xhi = a.x;
        return true;
    }
    int64 t = y - a.y;
    int64 jlo = 0, jhi = m;
    if (dy != 0)
    {
        // round(j dy / m) == t  <=>  g(j) == u, g nondecreasing (u = -t when dy < 0)
        int64 u = (dy > 0) ? t : -t;
        jlo = firstAtLeast(dy, m, u);
        jhi = firstAtLeast(dy, m, u + 1) - 1;
    }
    else if (t != 0)
        return false;
    if (jlo > jhi)
        return false;
    int64 x1 = a.x + roundDiv(jlo * dx, m);
    int64 x2 = a.x + roundDiv(jhi * dx, m);
    xlo = (x1 < x2) ? x1 : x2;
    xhi = (x1 < x2) ? x2 : x1;
    return true;
}

// The lattice points inside or on the closed convex polygon v[0..3] (edges v[i] -> v[i+1 mod 4]) on row y, as
// the span [xlo, xhi]. A point is inside or on when all four cross products are >= 0, or all are <= 0 (a
// degenerate polygon keeps its segments). Bounded by [minX, maxX], the x range of the vertices.
bool polygonRowSpan(const cDiagPoint* v, int64 y, int64 minX, int64 maxX, int64& xlo, int64& xhi)
{
    bool found = false;
    for (int32 side = -1; side <= 1; side += 2)
    {
        int64 lo = minX, hi = maxX;
        bool empty = false;
        for (int32 i = 0; i < 4 && !empty; i++)
        {
            const cDiagPoint& p = v[i];
            const cDiagPoint& q = v[(i + 1) & 3];
            int64 dx = q.x - p.x;
            int64 dy = q.y - p.y;
            // cross(d, (x, y) - p) = c - dy x
            int64 c = dx * (y - p.y) + dy * p.x;
            int64 n = side * c;
            int64 d = side * dy;
            if (d == 0)
                empty = (n < 0);
            else if (d > 0)
            {
                int64 bound = floorDiv(n, d);
                if (bound < hi)
                    hi = bound;
            }
            else
            {
                int64 bound = ceilDiv(n, d);
                if (bound > lo)
                    lo = bound;
            }
        }
        if (!empty && lo <= hi)
        {
            if (!found || lo < xlo) xlo = lo;
            if (!found || hi > xhi) xhi = hi;
            found = true;
        }
    }
    return found;
}

// One line of the table: pixel k is (x0 + sx k, y0 + sy k) for k in [0, count), sx and sy are +1 or -1.
struct cDiagLine
{
    int64 x0;
    int64 y0;
    int64 sx;
    int64 sy;
    int64 count;
    uint32 colour;
};

// Draws the line, visiting only the k whose pixel is inside the clip bounds box.
void drawDiagLine(cSkinDC& dc, const cRasterRect& box, const cDiagLine& line)
{
    int64 klo = 0, khi = line.count;
    // x = x0 + sx k in [box.left, box.right)
    if (line.sx > 0)
    {
        klo = (klo > box.left - line.x0) ? klo : box.left - line.x0;
        khi = (khi < box.right - line.x0) ? khi : box.right - line.x0;
    }
    else
    {
        klo = (klo > line.x0 - box.right + 1) ? klo : line.x0 - box.right + 1;
        khi = (khi < line.x0 - box.left + 1) ? khi : line.x0 - box.left + 1;
    }
    // y = y0 + sy k in [box.top, box.bottom)
    if (line.sy > 0)
    {
        klo = (klo > box.top - line.y0) ? klo : box.top - line.y0;
        khi = (khi < box.bottom - line.y0) ? khi : box.bottom - line.y0;
    }
    else
    {
        klo = (klo > line.y0 - box.bottom + 1) ? klo : line.y0 - box.bottom + 1;
        khi = (khi < line.y0 - box.top + 1) ? khi : line.y0 - box.top + 1;
    }
    for (int64 k = klo; k < khi; k++)
        dc.setPixel((int32)(line.x0 + line.sx * k), (int32)(line.y0 + line.sy * k), line.colour);
}

} // namespace

void skinEdgeDiagonal(cSkinDC& dc, const cSkinEdgeDiagonal& e)
{
    int64 L = e.rect.left, T = e.rect.top, R = e.rect.right, B = e.rect.bottom;
    int64 D = ((R - L) < (B - T)) ? (R - L) : (B - T);
    if (D <= 0)
        return;
    int64 a = e.rings;
    uint32 s = e.sides;

    // The six rows of the table, by the side set s
    int32 row = 6;
    if (s == 0 || s == 1 || s == 8 || s == 9)
        row = 1;
    else if (s == 12)
        row = 2;
    else if (s == 6 || s == 7 || s == 14 || s == 15)
        row = 3;
    else if (s == 3)
        row = 4;
    else if (s == 2 || s == 10 || s == 11)
        row = 5;

    cDiagLine outer = { 0, 0, 0, 0, 0, e.outerColour };
    cDiagLine inner = { 0, 0, 0, 0, 0, e.innerColour };
    cDiagPoint P[4];
    switch (row)
    {
    case 1:
        outer.x0 = L;         outer.y0 = B - 1;     outer.sx = 1;  outer.sy = -1; outer.count = D;
        inner.x0 = L + D - 2; inner.y0 = B - D;     inner.sx = -1; inner.sy = 1;  inner.count = D - 1;
        P[0] = cDiagPoint{ L + D - 1 - a, B - D };
        P[1] = cDiagPoint{ L, T };
        P[2] = cDiagPoint{ L, B - 1 - a };
        P[3] = P[2];
        break;
    case 2:
        outer.x0 = L;         outer.y0 = T;         outer.sx = 1;  outer.sy = 1;  outer.count = D;
        inner.x0 = L + D - 2; inner.y0 = T + D - 1; inner.sx = -1; inner.sy = -1; inner.count = D - 1;
        P[0] = cDiagPoint{ L + D - 1 - a, T + D - 1 };
        P[1] = cDiagPoint{ L, B - 1 };
        P[2] = cDiagPoint{ L, T + a };
        P[3] = P[2];
        break;
    case 3:
        outer.x0 = L;         outer.y0 = B - 1;     outer.sx = 1;  outer.sy = -1; outer.count = D;
        inner.x0 = L + 1;     inner.y0 = B - 1;     inner.sx = 1;  inner.sy = -1; inner.count = D - 1;
        P[0] = cDiagPoint{ L + D - 1, B - D + a };
        P[1] = cDiagPoint{ R - 1, T + a };
        P[2] = cDiagPoint{ R - 1, B - 1 };
        P[3] = cDiagPoint{ L + a, B - 1 };
        break;
    case 4:
        outer.x0 = L;         outer.y0 = T;         outer.sx = 1;  outer.sy = 1;  outer.count = D;
        inner.x0 = L + D - 1; inner.y0 = T + D - 2; inner.sx = -1; inner.sy = -1; inner.count = D - 1;
        P[0] = cDiagPoint{ L + a, T };
        P[1] = cDiagPoint{ R - 1, T };
        P[2] = cDiagPoint{ R - 1, B - 1 - a };
        P[3] = cDiagPoint{ L + D - 1, T + D - 1 - a };
        break;
    case 5:
        outer.x0 = L;         outer.y0 = B - 1;     outer.sx = 1;  outer.sy = -1; outer.count = D;
        inner.x0 = L + 1;     inner.y0 = B - 2;     inner.sx = 1;  inner.sy = -1; inner.count = D - 1;
        P[0] = cDiagPoint{ L + D - 1, B - D };
        P[1] = cDiagPoint{ R - 1, T };
        P[2] = cDiagPoint{ R - 1, B - 1 - a };
        P[3] = cDiagPoint{ L + a, B - 1 - a };
        break;
    default:
        outer.x0 = L;         outer.y0 = B - 1;     outer.sx = 1;  outer.sy = -1; outer.count = D;
        inner.x0 = L;         inner.y0 = B - 1;     inner.sx = 1;  inner.sy = -1; inner.count = D - 1;
        P[0] = cDiagPoint{ L, B - 1 };
        P[1] = cDiagPoint{ L, T + a };
        P[2] = cDiagPoint{ L + D - 1 - a, B - D + a };
        P[3] = P[2];
        break;
    }

    cRasterRect box = skinClipBounds(dc);
    if (e.drawn >= 1)
        drawDiagLine(dc, box, outer);
    if (e.drawn >= 2)
        drawDiagLine(dc, box, inner);

    if (!e.middle || D <= a)
        return;

    // The middle: row by row over the clip bounds, each row one span of the polygon and of its edges
    int64 minX = P[0].x, maxX = P[0].x, minY = P[0].y, maxY = P[0].y;
    for (int32 i = 1; i < 4; i++)
    {
        if (P[i].x < minX) minX = P[i].x;
        if (P[i].x > maxX) maxX = P[i].x;
        if (P[i].y < minY) minY = P[i].y;
        if (P[i].y > maxY) maxY = P[i].y;
    }
    int64 yFrom = (box.top > minY) ? box.top : minY;
    int64 yTo = (box.bottom < maxY + 1) ? box.bottom : maxY + 1;
    for (int64 y = yFrom; y < yTo; y++)
    {
        bool any = false;
        int64 lo = 0, hi = 0, xa = 0, xb = 0;
        if (polygonRowSpan(P, y, minX, maxX, xa, xb))
        {
            lo = xa;
            hi = xb;
            any = true;
        }
        for (int32 i = 0; i < 4; i++)
        {
            int64 ea = 0, eb = 0;
            if (segmentRowSpan(P[i], P[(i + 1) & 3], y, ea, eb))
            {
                if (!any || ea < lo) lo = ea;
                if (!any || eb > hi) hi = eb;
                any = true;
            }
        }
        if (!any)
            continue;
        int64 x0 = (lo > box.left) ? lo : box.left;
        int64 x1 = (hi + 1 < box.right) ? hi + 1 : box.right;
        if (x0 < x1)
            dc.hline((int32)x0, (int32)x1, (int32)y, e.middleColour);
    }
}
