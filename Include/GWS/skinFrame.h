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
#ifndef __TBA_STL_GWS_SKIN_FRAME_H
#define __TBA_STL_GWS_SKIN_FRAME_H

/*
 * skinFrame.h
 *
 * The shared vocabulary and helpers of the frame controls and the DrawEdge rule. The Win32 values are named here so that GWS needs no Win32
 * header: the BF_* flags of DrawEdge and the DFC_* / DFCS_* values of DrawFrameControl. Every helper bounds its per-pixel work by the clip of the surface.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "Vision/raster/rasterTypes.h"
#include "GWS/skinDC.h"

// The BF_* flags of DrawEdge (the values of the Win32 BF_* constants).
enum eSkinEdgeFlag
{
    SKIN_BF_LEFT = 0x1, SKIN_BF_TOP = 0x2, SKIN_BF_RIGHT = 0x4, SKIN_BF_BOTTOM = 0x8,
    SKIN_BF_RECT = 0xF, SKIN_BF_DIAGONAL = 0x10, SKIN_BF_MIDDLE = 0x800, SKIN_BF_SOFT = 0x1000,
    SKIN_BF_ADJUST = 0x2000, SKIN_BF_FLAT = 0x4000, SKIN_BF_MONO = 0x8000
};

// The BDR_* border bits of DrawEdge (edge & 3 is the outer pair, edge & 0xC the inner pair).
enum eSkinEdgeBits
{
    SKIN_BDR_RAISEDOUTER = 0x1, SKIN_BDR_SUNKENOUTER = 0x2, SKIN_BDR_RAISEDINNER = 0x4, SKIN_BDR_SUNKENINNER = 0x8
};

// The logical box of what can be drawn: the surface clip bounds minus the DC origin (possibly empty).
cRasterRect skinClipBounds(const cSkinDC& dc);

// The DFC_* types and DFCS_* values of DrawFrameControl (the Win32 values).
enum eSkinFrameType
{
    SKIN_DFC_CAPTION = 1, SKIN_DFC_MENU = 2, SKIN_DFC_SCROLL = 3, SKIN_DFC_BUTTON = 4
};

enum eSkinFrameState
{
    SKIN_DFCS_CAPTIONCLOSE = 0, SKIN_DFCS_CAPTIONMIN = 1, SKIN_DFCS_CAPTIONMAX = 2, SKIN_DFCS_CAPTIONRESTORE = 3,
    SKIN_DFCS_CAPTIONHELP = 4, SKIN_DFCS_MENUARROW = 0, SKIN_DFCS_MENUCHECK = 1, SKIN_DFCS_MENUBULLET = 2,
    SKIN_DFCS_MENUARROWRIGHT = 4, SKIN_DFCS_SCROLLUP = 0, SKIN_DFCS_SCROLLDOWN = 1, SKIN_DFCS_SCROLLLEFT = 2,
    SKIN_DFCS_SCROLLRIGHT = 3, SKIN_DFCS_SCROLLCOMBOBOX = 5, SKIN_DFCS_SCROLLSIZEGRIP = 8,
    SKIN_DFCS_SCROLLSIZEGRIPRIGHT = 0x10, SKIN_DFCS_BUTTONCHECK = 0, SKIN_DFCS_BUTTONRADIOIMAGE = 1,
    SKIN_DFCS_BUTTONRADIOMASK = 2, SKIN_DFCS_BUTTONRADIO = 4, SKIN_DFCS_BUTTON3STATE = 8, SKIN_DFCS_BUTTONPUSH = 0x10,
    SKIN_DFCS_INACTIVE = 0x100, SKIN_DFCS_PUSHED = 0x200, SKIN_DFCS_CHECKED = 0x400, SKIN_DFCS_ADJUSTRECT = 0x2000,
    SKIN_DFCS_FLAT = 0x4000, SKIN_DFCS_MONO = 0x8000
};

// A glyph master: a square bit table, bit u of rows[v] is the pixel (u, v); size <= 16.
struct cSkinGlyphMaster
{
    int32 size;
    uint16 rows[16];
};

// The centred square of a rect: min(W, H) on the long side's centre.
cRasterRect skinSquare(const cRasterRect& rect);

// A master drawn into the g x g box at (x, y) in rgb, nearest neighbour; only the pixels inside skinClipBounds
// are visited. g = size is the identity.
void skinPaintMaster(cSkinDC& dc, const cSkinGlyphMaster& master, int32 x, int32 y, int32 g, uint32 rgb);

// A checker pattern over rect clipped to the clip bounds: the pixels whose absolute x + y is even are a,
// the others b (surface parity, not aligned to the DC origin). The shared form of
// win95Checker, pixel-identical to it.
void skinChecker(cSkinDC& dc, const cRasterRect& rect, uint32 a, uint32 b);

#endif // __TBA_STL_GWS_SKIN_FRAME_H
