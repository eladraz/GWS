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
 * motifPaintInternal.h
 *
 * Private helpers of the Motif painters: the colors of one painter call and the small
 * geometry and text helpers shared by motifPaintBasic.cpp, motifPaintButtons.cpp, ...
 * Not installed: nothing here is part of the GWS API.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#ifndef __TBA_STL_GWS_MOTIF_PAINT_INTERNAL_H
#define __TBA_STL_GWS_MOTIF_PAINT_INTERNAL_H

#include "xStl/types.h"
#include "xStl/data/utf16.h"
#include "Vision/raster/rasterTypes.h"
#include "GWS/skinDC.h"
#include "GWS/MotifStyle/motifPalette.h"

// The five palette colors of one painter call (read once per call, never per pixel).
struct cMotifInk
{
    explicit cMotifInk(const cMotifPalette& palette) :
        ts(palette.topShadow()), bs(palette.bottomShadow()), base(palette.base()),
        sel(palette.select()), fg(palette.foreground()) {}

    uint32 ts, bs, base, sel, fg;
};

// rect shrunk by n on every side (negative n grows it).
inline cRasterRect motifInflate(const cRasterRect& rect, int32 n)
{
    return cRasterRect(rect.left + n, rect.top + n, rect.right - n, rect.bottom - n);
}

// A one pixel frame of rect (the perimeter, inside rect) in rgb. Empty rect: nothing.
void motifFrame(cSkinDC& dc, const cRasterRect& rect, uint32 rgb);

// Text with the '&' markers removed ('&&' gives one '&', a single '&' is dropped).
void motifStripMnemonic(const char16* text, uint32 count, cString16& out);

// 0x00RRGGBB of a pixel of a surface.
uint32 motifRgbOf(const cRasterSurface& surface, pixelFormat pixel);

#endif // __TBA_STL_GWS_MOTIF_PAINT_INTERNAL_H
