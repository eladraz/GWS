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
#include "GWS/Win95Style/win95Paint.h"
#include "GWS/Win95Style/win95PaintInternal.h"

/*
 * win95PaintBasic.cpp
 *
 * The Win95 edges, the frames and the XOR focus rectangle.
 * paintEdge is the DrawEdge rule; paintFrame3D maps the Motif frame families onto it.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

void win95Checker(cSkinDC& dc, const cRasterRect& rect, uint32 a, uint32 b)
{
    if (rect.right - rect.left < 1 || rect.bottom - rect.top < 1)
        return;
    dc.fillRect(rect, b);
    int32 ox = dc.getOriginX();
    int32 oy = dc.getOriginY();
    for (int32 y = rect.top; y < rect.bottom; y++)
        for (int32 x = rect.left; x < rect.right; x++)
            if (((x + ox + y + oy) & 1) == 0)
                dc.setPixel(x, y, a);
}

void win95FrameRing(cSkinDC& dc, const cRasterRect& ring, uint32 rgb)
{
    if (ring.right - ring.left < 1 || ring.bottom - ring.top < 1)
        return;
    dc.fillRect(cRasterRect(ring.left, ring.top, ring.right, ring.top + 1), rgb);
    dc.fillRect(cRasterRect(ring.left, ring.bottom - 1, ring.right, ring.bottom), rgb);
    if (ring.bottom - ring.top > 2)
    {
        dc.fillRect(cRasterRect(ring.left, ring.top + 1, ring.left + 1, ring.bottom - 1), rgb);
        dc.fillRect(cRasterRect(ring.right - 1, ring.top + 1, ring.right, ring.bottom - 1), rgb);
    }
}

namespace {

// The ring styles of paintEdge (the four WIN95_BDR_* bits of one ring)
enum eRingStyle { RING_RAISEDOUTER, RING_SUNKENOUTER, RING_RAISEDINNER, RING_SUNKENINNER };

// Top-left and bottom-right colours of a ring; soft = BF_SOFT
void ringColors(const cWin95Ink& ink, eRingStyle style, bool soft, uint32& tl, uint32& br)
{
    switch (style)
    {
    case RING_RAISEDOUTER: tl = soft ? ink.hilight : ink.light;   br = ink.dkshadow; break;
    case RING_SUNKENOUTER: tl = soft ? ink.dkshadow : ink.shadow; br = ink.hilight;  break;
    case RING_RAISEDINNER: tl = soft ? ink.light : ink.hilight;   br = ink.shadow;   break;
    default:               tl = soft ? ink.shadow : ink.dkshadow; br = ink.light;    break;
    }
}

// One ring: top row [l, r-1) and left column [t, b-1) in tl; bottom row [l, r) and right column
// [t, b) in br (so the top-right and bottom-left corners are br).
void paintRing(cSkinDC& dc, const cRasterRect& ring, uint32 tl, uint32 br)
{
    dc.fillRect(cRasterRect(ring.left, ring.top, ring.right - 1, ring.top + 1), tl);
    dc.fillRect(cRasterRect(ring.left, ring.top, ring.left + 1, ring.bottom - 1), tl);
    dc.fillRect(cRasterRect(ring.left, ring.bottom - 1, ring.right, ring.bottom), br);
    dc.fillRect(cRasterRect(ring.right - 1, ring.top, ring.right, ring.bottom), br);
}

// Rings from..to-1 of rect, each a 1-pixel frame in rgb (the Win95 frame rings beyond the bevel)
void frameRings(cSkinDC& dc, const cRasterRect& rect, int32 from, int32 to, uint32 rgb)
{
    for (int32 i = from; i < to; i++)
        win95FrameRing(dc, win95Inflate(rect, -i), rgb);
}

} // namespace

cRasterRect cWin95Painter::paintEdge(cSkinDC& dc, const cRasterRect& rect, uint32 edge, bool soft) const
{
    cWin95Ink ink(m_palette);
    // An outer bit draws ring 0; an inner bit draws the next ring. Both outer bits (or both inner bits)
    // set: the RAISED one wins. A ring that is no longer than 1 pixel in a direction is not drawn and
    // ends the rings.
    bool raisedOuter = (edge & WIN95_BDR_RAISEDOUTER) != 0;
    bool sunkenOuter = (edge & WIN95_BDR_SUNKENOUTER) != 0 && !raisedOuter;
    bool raisedInner = (edge & WIN95_BDR_RAISEDINNER) != 0;
    bool sunkenInner = (edge & WIN95_BDR_SUNKENINNER) != 0 && !raisedInner;
    int32 rings = 0;
    uint32 tl = 0, br = 0;
    if (raisedOuter || sunkenOuter)
    {
        cRasterRect ring = win95Inflate(rect, -rings);
        if (ring.right - ring.left < 1 || ring.bottom - ring.top < 1)
            return win95Inflate(rect, -rings);
        ringColors(ink, raisedOuter ? RING_RAISEDOUTER : RING_SUNKENOUTER, soft, tl, br);
        paintRing(dc, ring, tl, br);
        rings++;
    }
    if (raisedInner || sunkenInner)
    {
        cRasterRect ring = win95Inflate(rect, -rings);
        if (ring.right - ring.left < 1 || ring.bottom - ring.top < 1)
            return win95Inflate(rect, -rings);
        ringColors(ink, raisedInner ? RING_RAISEDINNER : RING_SUNKENINNER, soft, tl, br);
        paintRing(dc, ring, tl, br);
        rings++;
    }
    return win95Inflate(rect, -rings);
}

cRasterRect cWin95Painter::paintFrame3D(cSkinDC& dc, const cRasterRect& rect, eMotifFrame style,
                                        int32 width, bool fillInside) const
{
    cWin95Ink ink(m_palette);
    if (width < 1)
        width = 1;
    if (fillInside)
        dc.fillRect(rect, ink.face);
    switch (style)
    {
    case MOTIF_FRAME_RAISED:
        if (width == 1)
            paintEdge(dc, rect, WIN95_BDR_RAISEDINNER, false);
        else
        {
            paintEdge(dc, rect, WIN95_EDGE_RAISED, false);
            frameRings(dc, rect, 2, width, ink.face);
        }
        break;
    case MOTIF_FRAME_SUNKEN:
        if (width == 1)
            paintEdge(dc, rect, WIN95_BDR_SUNKENOUTER, false);
        else
        {
            paintEdge(dc, rect, WIN95_EDGE_SUNKEN, false);
            frameRings(dc, rect, 2, width, ink.face);
        }
        break;
    case MOTIF_FRAME_ETCHED_IN:
        width = 2;
        paintEdge(dc, rect, WIN95_EDGE_ETCHED, false);
        break;
    case MOTIF_FRAME_ETCHED_OUT:
        width = 2;
        paintEdge(dc, rect, WIN95_EDGE_BUMP, false);
        break;
    case MOTIF_FRAME_WINDOW:
        // The NC skin paints its own border colour; this is the generic form.
        if (width == 1)
            paintEdge(dc, rect, WIN95_BDR_RAISEDOUTER, false);
        else
        {
            paintEdge(dc, rect, WIN95_EDGE_RAISED, false);
            frameRings(dc, rect, 2, width, ink.face);
        }
        break;
    case MOTIF_FRAME_BLACK:
    default:
        frameRings(dc, rect, 0, width, ink.frame);
        break;
    }
    return win95Inflate(rect, -width);
}

void cWin95Painter::paintFocusRect(cSkinDC& dc, const cRasterRect& rect, uint32 state) const
{
    // Always the XOR focus: the dotted pixels (absolute x + y even) are inverted,
    // so a second call restores the surface. The state bits do not change it.
    (void)state;
    if (rect.right - rect.left < 1 || rect.bottom - rect.top < 1)
        return;
    int32 ox = dc.getOriginX();
    int32 oy = dc.getOriginY();
    // Each pixel of the outline once (a 1-pixel wide or high rect has no second row or column).
    int32 bottom = rect.bottom - 1;
    int32 right = rect.right - 1;
    for (int32 x = rect.left; x <= right; x++)
    {
        if (((x + ox + rect.top + oy) & 1) == 0) dc.invertPixel(x, rect.top);
        if (bottom > rect.top && ((x + ox + bottom + oy) & 1) == 0) dc.invertPixel(x, bottom);
    }
    for (int32 y = rect.top + 1; y < bottom; y++)
    {
        if (((rect.left + ox + y + oy) & 1) == 0) dc.invertPixel(rect.left, y);
        if (right > rect.left && ((right + ox + y + oy) & 1) == 0) dc.invertPixel(right, y);
    }
}
