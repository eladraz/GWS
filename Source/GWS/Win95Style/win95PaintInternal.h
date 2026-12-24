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
#ifndef __TBA_STL_GWS_WIN95_PAINT_INTERNAL_H
#define __TBA_STL_GWS_WIN95_PAINT_INTERNAL_H

/*
 * win95PaintInternal.h
 *
 * Private helpers of the Win95 painters: the colours of one painter call and the geometry
 * helpers shared by win95PaintBasic.cpp, win95PaintButtons.cpp, ... Not installed.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "Vision/raster/rasterTypes.h"
#include "GWS/skinDC.h"
#include "GWS/MotifStyle/motifPalette.h"

// The COLOR_* roles of the Win95 painters (the palette indices), read once per call.
struct cWin95Ink
{
    explicit cWin95Ink(const cMotifPalette& p) :
        face(p.getSysColor(15)), light(p.getSysColor(22)), hilight(p.getSysColor(20)),
        shadow(p.getSysColor(16)), dkshadow(p.getSysColor(21)), text(p.getSysColor(18)),
        window(p.getSysColor(5)), windowText(p.getSysColor(8)), highlight(p.getSysColor(13)),
        highlightText(p.getSysColor(14)), grayText(p.getSysColor(17)), menu(p.getSysColor(4)),
        menuText(p.getSysColor(7)), activeCaption(p.getSysColor(2)), inactiveCaption(p.getSysColor(3)),
        activeCaptionText(p.getSysColor(9)), inactiveCaptionText(p.getSysColor(19)),
        scrollBar(p.getSysColor(0)), frame(p.getSysColor(6)) {}

    uint32 face, light, hilight, shadow, dkshadow, text, window, windowText, highlight, highlightText;
    uint32 grayText, menu, menuText, activeCaption, inactiveCaption, activeCaptionText, inactiveCaptionText;
    uint32 scrollBar, frame;
};

// A 1-pixel frame inside ring (its top row, bottom row, and the columns between), in rgb. Empty: nothing.
void win95FrameRing(cSkinDC& dc, const cRasterRect& ring, uint32 rgb);

// A checker pattern over rect: the pixels whose absolute x + y is even are a, the others b (surface
// parity: the pattern is not aligned to the DC origin).
void win95Checker(cSkinDC& dc, const cRasterRect& rect, uint32 a, uint32 b);

// Win32 InflateRect: grows the rect by n on every side (negative n shrinks it): inflate(rect, -1) is
// the rect inside a one-pixel ring.
inline cRasterRect win95Inflate(const cRasterRect& rect, int32 n)
{
    return cRasterRect(rect.left - n, rect.top - n, rect.right + n, rect.bottom + n);
}

#endif // __TBA_STL_GWS_WIN95_PAINT_INTERNAL_H
