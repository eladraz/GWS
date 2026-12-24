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
 * cursor.cpp
 *
 * The portable part of the cursors: the Win32 AND/XOR rule and the conversion of
 * an AND/XOR image pair to the 1 bpp X11 form (cGwsCursorBits). No window system here;
 * the X11 pixmaps are made in UnixOS/x11_library.cpp from these bits.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/array.h"
#include "xStl/except/exception.h"
#include "Vision/raster/rasterSurface.h"
#include "GWS/exception.h"
#include "GWS/cursor.h"

void cGwsCursorBits::classify(bool andOn, bool xorOn, bool& drawn, bool& white)
{
    if (andOn)
    {
        // Transparent for XOR 0; the inverted screen (XOR 1) is drawn black (X11 cannot invert)
        drawn = xorOn;
        white = false;
    }
    else
    {
        drawn = true;
        white = xorOn;
    }
}

// The 'on' bit of one pixel of a mask: palette index 1 for 1 bpp, a non-zero RGB otherwise
static bool cursorPixelOn(const cRasterSurface& raster, uint32 x, uint32 y)
{
    pixelFormat pixel = 0;
    if (!raster.peekPixel((int32)x, (int32)y, pixel))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_CURSOR);
    if (raster.getBitsPerPixel() == 1)
        return pixel != 0;
    color rgba;
    raster.rgbFromPixel(pixel, rgba);
    return ((uint32)rgba.red | (uint32)rgba.green | (uint32)rgba.blue) != 0;
}

void cGwsCursorBits::fromImage(const cRasterSurface& andMask, const cRasterSurface& xorImage,
                               uint32 hotX, uint32 hotY, cGwsCursorBits& out)
{
    uint32 width = andMask.getWidth();
    uint32 height = andMask.getHeight();
    if ((width == 0) || (height == 0) ||
        (xorImage.getWidth() != width) || (xorImage.getHeight() != height))
    {
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_CURSOR);
    }
    if ((hotX >= width) || (hotY >= height))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_CURSOR);

    uint32 stride = bytesPerLine(width);
    out.width = width;
    out.height = height;
    out.hotX = hotX;
    out.hotY = hotY;
    out.source.changeSize(stride * height);
    out.mask.changeSize(stride * height);
    for (uint32 i = 0; i < stride * height; i++)
    {
        out.source[i] = 0;
        out.mask[i] = 0;
    }

    for (uint32 y = 0; y < height; y++)
    {
        for (uint32 x = 0; x < width; x++)
        {
            bool drawn = false;
            bool white = false;
            classify(cursorPixelOn(andMask, x, y), cursorPixelOn(xorImage, x, y), drawn, white);
            uint32 index = y * stride + (x >> 3);
            uint8 bit = (uint8)(1 << (x & 7));
            if (drawn)
                out.mask[index] |= bit;
            if (white)
                out.source[index] |= bit;
        }
    }
}
