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
 * win95PaintTools.cpp
 *
 * The Win95 toolbar button and trackbar (the comctl32 4.0 look). The
 * trackbar layout is the Motif one; the ticks are the Motif ones, drawn in TEXT; the thumb has no groove.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

// The Motif painter's rounded division of the tick positions
int32 roundScale(int64 n, int64 d)
{
    return (int32)((n + d / 2) / d);
}

} // namespace

void cWin95Painter::paintToolbarButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                       const cMotifGlyph* glyph, const char16* text, uint32 count) const
{
    cWin95Ink ink(m_palette);
    const bool disabled = (state & MOTIF_ST_DISABLED) != 0;
    const bool flat = (state & MOTIF_ST_FLAT) != 0;
    // The disabled look ignores the pointer and the check state
    const bool down = !disabled && ((state & MOTIF_ST_PRESSED) != 0);
    const bool on = !disabled && ((state & MOTIF_ST_CHECKED) != 0);
    const bool hot = !disabled && ((state & MOTIF_ST_HOT) != 0);
    const bool offset = down || on;

    dc.fillRect(rect, ink.face);
    if (!flat)
    {
        if (down || on)
            paintEdge(dc, rect, WIN95_EDGE_SUNKEN, false);
        else
            paintEdge(dc, rect, WIN95_EDGE_RAISED, true);
    }
    else
    {
        if (down || on)
            paintEdge(dc, rect, WIN95_BDR_SUNKENOUTER, false);
        else if (hot)
            paintEdge(dc, rect, WIN95_BDR_RAISEDINNER, false);
    }
    // Checked and not pressed: the inside of the border is a checker of highlight and face
    if (on && !down)
        win95Checker(dc, win95Inflate(rect, -2), ink.hilight, ink.face);

    const int32 off = offset ? 1 : 0;
    if (glyph != NULL && glyph->image != NULL)
    {
        const int32 h = (int32)glyph->image->getHeight();
        const int32 x = rect.left + (rect.width() - glyph->cx) / 2 + off;
        const int32 y = rect.top + (rect.height() - h) / 2 + off;
        paintGlyph(dc, x, y, *glyph, disabled);
    }
    else if (count > 0 && text != NULL)
    {
        cRasterRect face = win95Inflate(rect, 2);
        face.offset(off, off);
        paintLabel(dc, face, state & (MOTIF_ST_DISABLED | MOTIF_ST_HIDEPREFIX), text, count,
                   RASTER_DT_CENTER | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE | RASTER_DT_END_ELLIPSIS);
    }
}

void cWin95Painter::paintTrackbar(cSkinDC& dc, const cRasterRect& rect, const cMotifTrackbar& bar) const
{
    cWin95Ink ink(m_palette);
    cMotifTrackLayout layout;
    layoutTrackbar(rect, bar, layout);
    const bool vertical = bar.vertical;
    // A disabled bar keeps its thumb unpressed
    const bool pressed = ((bar.state & MOTIF_ST_PRESSED) != 0) && ((bar.state & MOTIF_ST_DISABLED) == 0);

    dc.fillRect(rect, ink.face);
    paintEdge(dc, layout.channel, WIN95_EDGE_SUNKEN, false);

    // Ticks at minPos + k * tickFreq and at maxPos: one pixel column (row) of the tick area, in TEXT
    const int64 range = (int64)bar.maxPos - bar.minPos;
    const int32 travel = layout.thumbRangeLength;
    if (bar.tickFreq > 0 && range > 0)
    {
        const int32 alongStart = layout.thumbRangeStart;
        // Ticks closer than one pixel would repaint the same column: the step is at least range / (travel + 1)
        int64 step = bar.tickFreq;
        const int64 minStep = range / ((int64)travel + 1);
        if (step < minStep)
            step = minStep;
        for (int64 k = 0; ; k++)
        {
            const int64 t0 = (int64)bar.minPos + k * step;
            const bool last = (t0 >= bar.maxPos);
            const int64 t = last ? (int64)bar.maxPos : t0;
            const int32 at = alongStart + 5 + roundScale((t - bar.minPos) * travel, range);
            if (vertical)
                dc.fillRect(cRasterRect(layout.tickArea.left, at, layout.tickArea.right, at + 1), ink.text);
            else
                dc.fillRect(cRasterRect(at, layout.tickArea.top, at + 1, layout.tickArea.bottom), ink.text);
            if (last)
                break;
        }
    }

    // The thumb: face (a checker when pressed), a raised bevel, no groove
    if (pressed)
    {
        dc.fillRect(layout.thumb, ink.face);
        win95Checker(dc, win95Inflate(layout.thumb, -2), ink.hilight, ink.face);
    }
    else
        dc.fillRect(layout.thumb, ink.face);
    paintEdge(dc, layout.thumb, WIN95_EDGE_RAISED, false);

    if (bar.state & MOTIF_ST_FOCUSED)
        paintFocusRect(dc, rect, 0);
}
