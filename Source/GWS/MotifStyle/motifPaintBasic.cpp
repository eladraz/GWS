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
 * motifPaintBasic.cpp
 *
 * The basic Motif painters: bevels, 3D frames, arrows, labels, glyphs, the
 * focus rectangle and separators.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/utf16.h"
#include "GWS/skinDC.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "GWS/MotifStyle/motifPaintInternal.h"

void motifFrame(cSkinDC& dc, const cRasterRect& rect, uint32 rgb)
{
    if (rect.isEmpty())
        return;
    dc.hline(rect.left, rect.right, rect.top, rgb);
    dc.hline(rect.left, rect.right, rect.bottom - 1, rgb);
    if (rect.bottom - 1 > rect.top + 1)
    {
        dc.vline(rect.left, rect.top + 1, rect.bottom - 1, rgb);
        dc.vline(rect.right - 1, rect.top + 1, rect.bottom - 1, rgb);
    }
}

void motifStripMnemonic(const char16* text, uint32 count, cString16& out)
{
    out = cString16();
    for (uint32 i = 0; i < count; i++)
    {
        if (text[i] != '&')
        {
            out.append(text[i]);
        }
        else if ((i + 1 < count) && (text[i + 1] == '&'))
        {
            out.append((char16)'&');
            i++;
        }
    }
}

uint32 motifRgbOf(const cRasterSurface& surface, pixelFormat pixel)
{
    color rgba;
    surface.rgbFromPixel(pixel, rgba);
    return ((uint32)rgba.red << 16) | ((uint32)rgba.green << 8) | (uint32)rgba.blue;
}

void cMotifPainter::paintBevel(cSkinDC& dc, const cRasterRect& rect, int32 width, bool raised) const
{
    cMotifInk ink(m_palette);
    uint32 light = raised ? ink.ts : ink.bs;
    uint32 dark = raised ? ink.bs : ink.ts;
    for (int32 i = 0; i < width; i++)
    {
        int32 l = rect.left + i, t = rect.top + i;
        int32 r = rect.right - i, b = rect.bottom - i;
        if ((r - l < 1) || (b - t < 1))
            break;
        dc.hline(l, r - 1, t, light);
        dc.vline(l, t, b - 1, light);
        dc.hline(l, r, b - 1, dark);
        dc.vline(r - 1, t, b, dark);
    }
}

cRasterRect cMotifPainter::paintFrame3D(cSkinDC& dc, const cRasterRect& rect, eMotifFrame style,
                                        int32 width, bool fillInside) const
{
    cMotifInk ink(m_palette);
    if (width < 1)
        width = 1;
    if ((style == MOTIF_FRAME_ETCHED_IN) || (style == MOTIF_FRAME_ETCHED_OUT))
    {
        if (width < 2)
            width = 2;
    }
    if (fillInside)
        dc.fillRect(rect, ink.base);

    switch (style)
    {
    case MOTIF_FRAME_RAISED:
    case MOTIF_FRAME_SUNKEN:
        paintBevel(dc, rect, width, style == MOTIF_FRAME_RAISED);
        break;
    case MOTIF_FRAME_ETCHED_IN:
    case MOTIF_FRAME_ETCHED_OUT:
    {
        bool outerRaised = (style == MOTIF_FRAME_ETCHED_OUT);
        int32 h = width / 2;
        paintBevel(dc, rect, h, outerRaised);
        paintBevel(dc, motifInflate(rect, h), width - h, !outerRaised);
        break;
    }
    case MOTIF_FRAME_WINDOW:
        paintBevel(dc, rect, (width < 2) ? width : 2, true);
        for (int32 i = 2; i < width; i++)
            motifFrame(dc, motifInflate(rect, i), ink.base);
        break;
    case MOTIF_FRAME_BLACK:
    default:
        for (int32 i = 0; i < width; i++)
            motifFrame(dc, motifInflate(rect, i), ink.fg);
        break;
    }
    return motifInflate(rect, width);
}

void cMotifPainter::paintArrow(cSkinDC& dc, const cRasterRect& rect, eMotifArrow dir, int32 size,
                               uint32 rgb) const
{
    if (size < 1)
        return;
    int32 cx = rect.left + rect.width() / 2;
    int32 cy = rect.top + rect.height() / 2;
    if (dir == MOTIF_ARROW_DOWN)
    {
        int32 x0 = cx - (size - 1), y0 = cy - size / 2;
        for (int32 r = 0; r < size; r++)
            dc.hline(x0 + r, x0 + 2 * size - 2 - r + 1, y0 + r, rgb);
    }
    else if (dir == MOTIF_ARROW_UP)
    {
        int32 x0 = cx - (size - 1), y0 = cy - size / 2;
        for (int32 r = 0; r < size; r++)
            dc.hline(x0 + (size - 1 - r), x0 + (size - 1 + r) + 1, y0 + r, rgb);
    }
    else if (dir == MOTIF_ARROW_RIGHT)
    {
        int32 x0 = cx - size / 2, y0 = cy - (size - 1);
        for (int32 c = 0; c < size; c++)
            dc.vline(x0 + c, y0 + c, y0 + 2 * size - 2 - c + 1, rgb);
    }
    else
    {
        int32 x0 = cx - size / 2, y0 = cy - (size - 1);
        for (int32 c = 0; c < size; c++)
            dc.vline(x0 + c, y0 + (size - 1 - c), y0 + (size - 1 + c) + 1, rgb);
    }
}

void cMotifPainter::paintLabel(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                               const char16* text, uint32 count, uint32 dtFlags) const
{
    cMotifInk ink(m_palette);
    cString16 stripped;
    const char16* src = text;
    uint32 n = count;
    if (state & MOTIF_ST_HIDEPREFIX)
    {
        motifStripMnemonic(text, count, stripped);
        src = stripped.getBuffer();
        n = stripped.length();
    }
    if (n == 0)
        return;

    if (state & MOTIF_ST_DISABLED)
    {
        cRasterRect shadow = rect;
        shadow.offset(1, 1);
        dc.setTextColor(ink.ts);
        dc.drawText(src, n, shadow, dtFlags);
        cRasterRect face = rect;
        dc.setTextColor(ink.bs);
        dc.drawText(src, n, face, dtFlags);
    }
    else
    {
        cRasterRect face = rect;
        dc.setTextColor(ink.fg);
        dc.drawText(src, n, face, dtFlags);
    }
}

void cMotifPainter::paintGlyph(cSkinDC& dc, int32 x, int32 y, const cMotifGlyph& glyph,
                               bool disabled) const
{
    if ((glyph.image == NULL) || (glyph.cx <= 0))
        return;
    cMotifInk ink(m_palette);
    const cRasterSurface& image = *glyph.image;
    int32 rows = (int32)image.getHeight();
    int32 srcX = glyph.index * glyph.cx;

    // The opaque test of the source pixel (sx, j) and its color
    for (int32 pass = 0; pass < (disabled ? 2 : 1); pass++)
    {
        for (int32 j = 0; j < rows; j++)
        {
            for (int32 i = 0; i < glyph.cx; i++)
            {
                int32 sx = srcX + i;
                pixelFormat pixel = 0;
                if (!image.peekPixel(sx, j, pixel))
                    continue;
                uint32 rgb = motifRgbOf(image, pixel);
                bool opaque = true;
                if (glyph.mask != NULL)
                {
                    pixelFormat mask = 0;
                    if (glyph.mask->peekPixel(sx, j, mask) && (mask != 0))
                        opaque = false;
                }
                else if (glyph.useKey)
                {
                    opaque = (rgb != glyph.key);
                }
                if (!opaque)
                    continue;
                if (!disabled)
                    dc.setPixel(x + i, y + j, rgb);
                else if (pass == 0)
                    dc.setPixel(x + i + 1, y + j + 1, ink.ts);
                else
                    dc.setPixel(x + i, y + j, ink.bs);
            }
        }
    }
}

void cMotifPainter::paintFocusRect(cSkinDC& dc, const cRasterRect& rect, uint32 state) const
{
    if (rect.isEmpty())
        return;
    cMotifInk ink(m_palette);
    bool xorMode = (state & MOTIF_ST_XOR) != 0;
    int32 ox = dc.getOriginX(), oy = dc.getOriginY();
    for (int32 pass = 0; pass < 4; pass++)
    {
        // pass 0: top row, 1: bottom row, 2: left column, 3: right column
        int32 fixed = 0, from = 0, to = 0;
        bool horizontal = (pass < 2);
        if (horizontal)
        {
            fixed = (pass == 0) ? rect.top : rect.bottom - 1;
            from = rect.left;
            to = rect.right;
        }
        else
        {
            fixed = (pass == 2) ? rect.left : rect.right - 1;
            from = rect.top + 1;
            to = rect.bottom - 1;
        }
        for (int32 k = from; k < to; k++)
        {
            int32 x = horizontal ? k : fixed;
            int32 y = horizontal ? fixed : k;
            if ((((x + ox) + (y + oy)) & 1) != 0)
                continue;
            if (xorMode)
                dc.invertPixel(x, y);
            else
                dc.setPixel(x, y, ink.fg);
        }
    }
}

void cMotifPainter::paintSeparator(cSkinDC& dc, const cRasterRect& rect, bool vertical) const
{
    cMotifInk ink(m_palette);
    if (!vertical)
    {
        int32 y = rect.top + rect.height() / 2 - 1;
        dc.hline(rect.left, rect.right, y, ink.bs);
        dc.hline(rect.left, rect.right, y + 1, ink.ts);
    }
    else
    {
        int32 x = rect.left + rect.width() / 2 - 1;
        dc.vline(x, rect.top, rect.bottom, ink.bs);
        dc.vline(x + 1, rect.top, rect.bottom, ink.ts);
    }
}
