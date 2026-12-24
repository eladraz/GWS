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



#ifndef __TBA_STL_GWS_CURSOR_H
#define __TBA_STL_GWS_CURSOR_H

/*
 * cursor.h
 *
 * Cursors. A cursor is an opaque handle (GwsCursor) created by
 * cGwsLibrary and attached to a surface with cGwsLibrary::setSurfaceCursor(). Two kinds:
 *
 *  - standard cursors, the Win32 IDC_* set, mapped to the X11 core cursor font
 *    (some glyphs are approximations);
 *  - custom cursors built from a Win32 style 1 bpp AND/XOR pair and a hotspot
 *    (cGwsCursorBits::fromImage), converted to a 2 colour X11 pixmap cursor.
 *
 * The Win32 AND/XOR rule for each pixel (screen = (dest AND mask) XOR xor) and what X11
 * can show of it:
 *   AND=1 XOR=0  transparent      (X11: mask bit 0)
 *   AND=0 XOR=0  black            (X11: black)
 *   AND=0 XOR=1  white            (X11: white)
 *   AND=1 XOR=1  inverted screen  (X11 has no invert: drawn black, a documented approximation)
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/array.h"

class cRasterSurface;

// An opaque cursor handle. GWS_NO_CURSOR (0) is never a live cursor: as an argument of
// setSurfaceCursor() it selects the default cursor of the surface.
typedef uint64 GwsCursor;
#define GWS_NO_CURSOR  ((GwsCursor)0)

// The standard cursors (Win32 IDC_* names in comments)
enum GwsStandardCursor
{
    GWS_CURSOR_ARROW       = 0,   // IDC_ARROW
    GWS_CURSOR_IBEAM       = 1,   // IDC_IBEAM
    GWS_CURSOR_WAIT        = 2,   // IDC_WAIT
    GWS_CURSOR_CROSS       = 3,   // IDC_CROSS
    GWS_CURSOR_UPARROW     = 4,   // IDC_UPARROW
    GWS_CURSOR_SIZENWSE    = 5,   // IDC_SIZENWSE
    GWS_CURSOR_SIZENESW    = 6,   // IDC_SIZENESW
    GWS_CURSOR_SIZEWE      = 7,   // IDC_SIZEWE
    GWS_CURSOR_SIZENS      = 8,   // IDC_SIZENS
    GWS_CURSOR_SIZEALL     = 9,   // IDC_SIZEALL
    GWS_CURSOR_NO          = 10,  // IDC_NO
    GWS_CURSOR_HAND        = 11,  // IDC_HAND
    GWS_CURSOR_APPSTARTING = 12,  // IDC_APPSTARTING
    GWS_CURSOR_HELP        = 13,  // IDC_HELP
    // Invisible: a 1x1 transparent cursor (not a font glyph)
    GWS_CURSOR_HIDDEN      = 14
};

/*
 * class cGwsCursorBits
 *
 * The 1 bpp X11 form of a custom cursor, built from a Win32 AND/XOR pair. Pure code: no X
 * connection, so the conversion is unit tested on every host. Rows are padded to whole bytes
 * (bytesPerLine(width) bytes), bit 0 of a byte is the leftmost pixel (the XCreateBitmapFromData
 * layout). 'source' bit 1 means white, 0 black; 'mask' bit 1 means drawn, 0 transparent.
 */
class cGwsCursorBits
{
public:
    cGwsCursorBits() : width(0), height(0), hotX(0), hotY(0) {}

    static uint32 bytesPerLine(uint32 width) { return (width + 7) / 8; }

    /*
     * The AND/XOR rule of one pixel. 'andOn' / 'xorOn' are the 1 bits of the two masks.
     * Sets 'drawn' (the mask bit) and 'white' (the source bit).
     */
    static void classify(bool andOn, bool xorOn, bool& drawn, bool& white);

    /*
     * Convert an AND/XOR pair (same size) with the hotspot to the X11 form. A pixel of a 1 bpp
     * raster is "on" when its palette index is 1; a pixel of a deeper raster is "on" when its
     * RGB is not zero (a colour pixel is therefore white or transparent: the reduction to two
     * colours). Throws GWS_ERROR_BAD_CURSOR for an empty or mismatched pair, or a hotspot
     * outside the image.
     */
    static void fromImage(const cRasterSurface& andMask, const cRasterSurface& xorImage,
                          uint32 hotX, uint32 hotY, cGwsCursorBits& out);

    uint32 width;
    uint32 height;
    uint32 hotX;
    uint32 hotY;
    // width-based rows of bytesPerLine(width) bytes, height rows
    cArray<uint8> source;
    cArray<uint8> mask;
};

#endif // __TBA_STL_GWS_CURSOR_H
