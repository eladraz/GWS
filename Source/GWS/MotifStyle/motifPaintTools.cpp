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
 * motifPaintTools.cpp
 *
 * The toolbar button and the trackbar painters. The trackbar is laid out along an axis (the
 * vertical bar is the horizontal one transposed) and painted from its rectangles.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/utf16.h"
#include "GWS/skinDC.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "GWS/MotifStyle/motifPaintInternal.h"

namespace {

// round(n / d) for n >= 0 and d > 0, as the trackbar rounds its positions
int32 roundScale(int64 n, int64 d)
{
    return (int32)((n + d / 2) / d);
}

// A rectangle from its extents along the axis [a0, a1) and across it [c0, c1)
cRasterRect axisRect(bool vertical, int32 a0, int32 a1, int32 c0, int32 c1)
{
    if (vertical)
        return cRasterRect(c0, a0, c1, a1);
    return cRasterRect(a0, c0, a1, c1);
}

} // namespace

void cMotifPainter::paintToolbarButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                       const cMotifGlyph* glyph, const char16* text, uint32 count) const
{
    cMotifInk ink(m_palette);
    bool disabled = (state & MOTIF_ST_DISABLED) != 0;
    bool flat = (state & MOTIF_ST_FLAT) != 0;
    // The disabled look ignores the pointer and the check state
    bool down = !disabled && ((state & MOTIF_ST_PRESSED) != 0);
    bool on = !disabled && ((state & MOTIF_ST_CHECKED) != 0);
    bool hot = !disabled && ((state & MOTIF_ST_HOT) != 0);
    bool offset = down || on;

    dc.fillRect(rect, ink.base);
    if (down)
    {
        dc.fillRect(rect, ink.sel);
        paintBevel(dc, rect, 1, false);
    }
    else if (on)
    {
        paintBevel(dc, rect, 1, false);
        cRasterRect face = motifInflate(rect, 1);
        for (int32 y = face.top; y < face.bottom; y++)
            for (int32 x = face.left; x < face.right; x++)
                if ((((x + dc.getOriginX()) + (y + dc.getOriginY())) & 1) == 0)
                    dc.setPixel(x, y, ink.ts);
    }
    else if (hot || !flat)
    {
        paintBevel(dc, rect, 1, true);
    }

    int32 off = offset ? 1 : 0;
    if (glyph != NULL && glyph->image != NULL)
    {
        int32 h = (int32)glyph->image->getHeight();
        int32 x = rect.left + (rect.width() - glyph->cx) / 2 + off;
        int32 y = rect.top + (rect.height() - h) / 2 + off;
        paintGlyph(dc, x, y, *glyph, disabled);
    }
    else if ((count > 0) && (text != NULL))
    {
        cRasterRect face = motifInflate(rect, 2);
        face.offset(off, off);
        paintLabel(dc, face, state & (MOTIF_ST_DISABLED | MOTIF_ST_HIDEPREFIX), text, count,
                   RASTER_DT_CENTER | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE | RASTER_DT_END_ELLIPSIS);
    }
}

void cMotifPainter::layoutTrackbar(const cRasterRect& rect, const cMotifTrackbar& bar,
                                   cMotifTrackLayout& layout) const
{
    bool vertical = bar.vertical;
    int32 along = vertical ? rect.height() : rect.width();
    int32 across = vertical ? rect.width() : rect.height();
    int32 alongStart = vertical ? rect.top : rect.left;
    int32 acrossStart = vertical ? rect.left : rect.top;
    int32 thickness = m_metrics.trackThumbShort;
    int32 longLen = m_metrics.trackThumbLong;
    int32 bandStart = acrossStart + (across - thickness) / 2;
    int32 travel = along - longLen;
    if (travel < 0)
        travel = 0;

    int64 range = (int64)bar.maxPos - bar.minPos;
    int32 pos = bar.pos;
    if (pos < bar.minPos)
        pos = bar.minPos;
    if (pos > bar.maxPos)
        pos = bar.maxPos;
    int32 offset = 0;
    if ((range > 0) && (travel > 0))
        offset = roundScale(((int64)pos - bar.minPos) * travel, range);
    int32 tl = alongStart + offset;

    // The groove: channel thickness centered across the band, inset 5 along the axis
    int32 chan = m_metrics.trackChannel;
    int32 chanStart = bandStart + (thickness - chan) / 2;
    layout.channel = axisRect(vertical, alongStart + 5, alongStart + along - 5, chanStart, chanStart + chan);
    layout.tickArea = axisRect(vertical, alongStart, alongStart + along, bandStart + thickness + 2,
                               bandStart + thickness + 2 + m_metrics.trackTickLength);
    if (bar.tickFreq <= 0)
        layout.tickArea = cRasterRect();
    layout.thumb = axisRect(vertical, tl, tl + longLen, bandStart, bandStart + thickness);
    layout.thumbRangeStart = alongStart;
    layout.thumbRangeLength = travel;
}

int32 cMotifPainter::trackPosFromPixel(const cRasterRect& rect, const cMotifTrackbar& bar,
                                       int32 pixel) const
{
    int32 alongStart = bar.vertical ? rect.top : rect.left;
    int32 along = bar.vertical ? rect.height() : rect.width();
    int32 travel = along - m_metrics.trackThumbLong;
    if (travel < 0)
        travel = 0;
    if (travel == 0)
        return bar.minPos;
    int32 tl = pixel - 5 - alongStart;
    if (tl < 0)
        tl = 0;
    if (tl > travel)
        tl = travel;
    int64 range = (int64)bar.maxPos - bar.minPos;
    if (range <= 0)
        return bar.minPos;
    return (int32)((int64)bar.minPos + ((int64)tl * range + travel / 2) / travel);
}

void cMotifPainter::paintTrackbar(cSkinDC& dc, const cRasterRect& rect, const cMotifTrackbar& bar) const
{
    cMotifInk ink(m_palette);
    cMotifTrackLayout layout;
    layoutTrackbar(rect, bar, layout);
    bool vertical = bar.vertical;
    // A disabled bar keeps its thumb unpressed
    bool pressed = ((bar.state & MOTIF_ST_PRESSED) != 0) && ((bar.state & MOTIF_ST_DISABLED) == 0);

    dc.fillRect(rect, ink.base);
    paintBevel(dc, layout.channel, 2, false);

    // Ticks: at minPos + k * tickFreq and at maxPos, one pixel column (row) of the tick area
    int64 range = (int64)bar.maxPos - bar.minPos;
    int32 travel = layout.thumbRangeLength;
    if ((bar.tickFreq > 0) && (range > 0))
    {
        int32 alongStart = layout.thumbRangeStart;
        // 64 bit positions; ticks closer than one pixel would repaint the same column, so the
        // step is at least range / (travel + 1) (bounds the loop for huge ranges)
        int64 step = bar.tickFreq;
        int64 minStep = range / ((int64)travel + 1);
        if (step < minStep)
            step = minStep;
        for (int64 k = 0; ; k++)
        {
            int64 t = (int64)bar.minPos + k * step;
            bool last = (t >= bar.maxPos);
            if (last)
                t = bar.maxPos;
            int32 at = alongStart + 5 + roundScale((t - bar.minPos) * travel, range);
            if (vertical)
                dc.fillRect(cRasterRect(layout.tickArea.left, at, layout.tickArea.right, at + 1), ink.fg);
            else
                dc.fillRect(cRasterRect(at, layout.tickArea.top, at + 1, layout.tickArea.bottom), ink.fg);
            if (last)
                break;
        }
    }

    // Thumb: face, raised bevel, groove in the middle
    dc.fillRect(layout.thumb, pressed ? ink.sel : ink.base);
    paintBevel(dc, layout.thumb, 2, true);
    int32 tl = vertical ? layout.thumb.top : layout.thumb.left;
    int32 bandStart = vertical ? layout.thumb.left : layout.thumb.top;
    dc.fillRect(axisRect(vertical, tl + 5, tl + 6, bandStart + 3, bandStart + 17), ink.bs);

    if (bar.state & MOTIF_ST_FOCUSED)
        paintFocusRect(dc, rect, 0);
}
