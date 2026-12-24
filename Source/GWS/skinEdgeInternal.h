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
#ifndef __TBA_STL_GWS_SKIN_EDGE_INTERNAL_H
#define __TBA_STL_GWS_SKIN_EDGE_INTERNAL_H

/*
 * skinEdgeInternal.h
 *
 * Private interface between skinEdge.cpp (DrawEdge) and skinEdgeDiag.cpp (the diagonal rule). Not installed.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "Vision/raster/rasterTypes.h"
#include "GWS/skinDC.h"

// What drawEdge hands over for BF_DIAGONAL: the rect, its sides, the rings present (a) and drawn, and the
// colours of the two lines (ring 0 = outer line, ring 1 = inner line) and of the middle polygon.
struct cSkinEdgeDiagonal
{
    cRasterRect rect;
    uint32 sides;          // BF_RECT bits (s)
    int32 rings;           // a: the rings present, invalid pairs included
    int32 drawn;           // rings drawn: 0, 1 (outer line only) or 2 (both lines)
    uint32 outerColour;    // ring 0 line
    uint32 innerColour;    // ring 1 line
    bool middle;           // BF_MIDDLE on a valid combination
    uint32 middleColour;   // FACE, or WINDOW under BF_MONO
};

// Draws the diagonal into dc (lines, then the middle polygon). Nothing outside the rect and
// nothing outside the clip bounds of dc.
void skinEdgeDiagonal(cSkinDC& dc, const cSkinEdgeDiagonal& edge);

#endif // __TBA_STL_GWS_SKIN_EDGE_INTERNAL_H
