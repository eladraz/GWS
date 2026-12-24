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
#include "GWS/skinPainter.h"
#include "GWS/skinEdgeInternal.h"

/*
 * skinEdge.cpp
 *
 * DrawEdge, the rule shared by every skin: the rings,
 * the colours of the BDR bits (the same table for both skins), BF_SOFT, BF_FLAT,
 * BF_MONO, BF_MIDDLE, the invalid combinations and the adjusted rect. The diagonal rule
 * BF_DIAGONAL is skinEdgeDiag.cpp; this file gives it the same colours, validity and rect.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

// The palette indices of the roles (COLOR_* of GetSysColor): FACE 15,
// LIGHT 22, HILIGHT 20, SHADOW 16, DKSHADOW 21, WINDOW 5, FRAME 6. Read once per call.
struct cEdgeInk
{
    explicit cEdgeInk(const cMotifPalette& p) :
        face(p.getSysColor(15)), light(p.getSysColor(22)), hilight(p.getSysColor(20)),
        shadow(p.getSysColor(16)), dkshadow(p.getSysColor(21)), window(p.getSysColor(5)),
        frame(p.getSysColor(6)) {}

    uint32 face, light, hilight, shadow, dkshadow, window, frame;
};

// The rect inside n rings, on the sides in 'sides' only (R_i, and the adjusted rect A = R_n).
cRasterRect edgeInset(const cRasterRect& rect, int32 n, uint32 sides)
{
    return cRasterRect(rect.left + ((sides & SKIN_BF_LEFT) ? n : 0),
                       rect.top + ((sides & SKIN_BF_TOP) ? n : 0),
                       rect.right - ((sides & SKIN_BF_RIGHT) ? n : 0),
                       rect.bottom - ((sides & SKIN_BF_BOTTOM) ? n : 0));
}

// The top-left and bottom-right colours of one BDR bit; soft = BF_SOFT.
void edgeBitColors(const cEdgeInk& ink, uint32 bit, bool soft, uint32& tl, uint32& br)
{
    switch (bit)
    {
    case SKIN_BDR_RAISEDOUTER: tl = soft ? ink.hilight : ink.light; br = ink.dkshadow; break;
    case SKIN_BDR_SUNKENOUTER: tl = soft ? ink.dkshadow : ink.shadow; br = ink.hilight; break;
    case SKIN_BDR_RAISEDINNER: tl = soft ? ink.light : ink.hilight; br = ink.shadow; break;
    default:                   tl = soft ? ink.shadow : ink.dkshadow; br = ink.light; break;   // SUNKENINNER
    }
}

// The colours of ring i (0 = outer line, 1 = inner line) of a drawn edge, whose BDR bits are 'bit': the
// normal table, or the FLAT / MONO colours (ring 0 by the outer pair).
void edgeRingColours(const cEdgeInk& ink, int32 i, uint32 outer, uint32 bit, uint32 flags,
                     uint32& tl, uint32& br)
{
    if (flags & SKIN_BF_MONO)
    {
        tl = br = (i == 0 && outer) ? ink.frame : ink.window;
    }
    else if (flags & SKIN_BF_FLAT)
    {
        tl = br = (i == 0 && outer) ? ink.shadow : ink.face;
    }
    else
        edgeBitColors(ink, bit, (flags & SKIN_BF_SOFT) != 0, tl, br);
}

// One ring: the TOP row and the LEFT column in tl, then the BOTTOM row and the RIGHT column in br, so the
// top-right and bottom-left corners are br (as in the Motif frames).
void edgePaintRing(cSkinDC& dc, const cRasterRect& ring, uint32 sides, uint32 tl, uint32 br)
{
    if (sides & SKIN_BF_TOP)
        dc.hline(ring.left, ring.right, ring.top, tl);
    if (sides & SKIN_BF_LEFT)
        dc.vline(ring.left, ring.top, ring.bottom, tl);
    if (sides & SKIN_BF_BOTTOM)
        dc.hline(ring.left, ring.right, ring.bottom - 1, br);
    if (sides & SKIN_BF_RIGHT)
        dc.vline(ring.right - 1, ring.top, ring.bottom, br);
}

} // namespace

bool cSkinPainter::drawEdge(cSkinDC& dc, const cRasterRect& rect, uint32 edge, uint32 flags,
                            cRasterRect* adjusted) const
{
    uint32 sides = flags & SKIN_BF_RECT;
    uint32 outer = edge & 3;
    uint32 inner = edge & 0xC;
    bool mono = (flags & SKIN_BF_MONO) != 0;
    bool flatOrMono = mono || (flags & SKIN_BF_FLAT) != 0;
    bool diagonal = (flags & SKIN_BF_DIAGONAL) != 0;
    // Both bits of a pair set are invalid unless FLAT or MONO (then every non-zero pair is a ring).
    bool valid = flatOrMono || (outer != 3 && inner != 0xC);

    // The rings present, invalid pairs included: ringBits[k] is the BDR bits of ring k (outer first).
    uint32 ringBits[2] = { 0, 0 };
    int32 n = 0;
    if (outer)
        ringBits[n++] = outer;
    if (inner)
        ringBits[n++] = inner;
    cRasterRect area = edgeInset(rect, n, sides);
    if (adjusted)
        *adjusted = area;

    // Invalid: nothing for the outer pair; an invalid inner pair leaves only the outer ring.
    int32 drawn = n;
    if (!valid)
        drawn = (outer != 0 && outer != 3) ? 1 : 0;

    cEdgeInk ink(m_palette);
    if (!diagonal)
    {
        for (int32 i = 0; i < drawn; i++)
        {
            cRasterRect ring = edgeInset(rect, i, sides);
            if (ring.isEmpty())
                break;
            uint32 tl = 0, br = 0;
            edgeRingColours(ink, i, outer, ringBits[i], flags, tl, br);
            edgePaintRing(dc, ring, sides, tl, br);
        }

        if (valid && (flags & SKIN_BF_MIDDLE) && !area.isEmpty())
            dc.fillRect(area, mono ? ink.window : ink.face);
    }
    else
    {
        // The line colour is the BR column when the sides include BOTTOM, else the TL column.
        cSkinEdgeDiagonal d;
        d.rect = rect;
        d.sides = sides;
        d.rings = n;
        d.drawn = drawn;
        d.outerColour = d.innerColour = 0;
        for (int32 i = 0; i < drawn && i < 2; i++)
        {
            uint32 tl = 0, br = 0;
            edgeRingColours(ink, i, outer, ringBits[i], flags, tl, br);
            uint32 colour = (sides & SKIN_BF_BOTTOM) ? br : tl;
            if (i == 0)
                d.outerColour = colour;
            else
                d.innerColour = colour;
        }
        d.middle = valid && (flags & SKIN_BF_MIDDLE) != 0;
        d.middleColour = mono ? ink.window : ink.face;
        skinEdgeDiagonal(dc, d);
    }

    return valid;
}
