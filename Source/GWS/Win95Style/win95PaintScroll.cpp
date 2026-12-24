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
 * win95PaintScroll.cpp
 *
 * The Win95 scroll bar, combo arrow and size grip. The layouts are the
 * Motif ones (layoutScrollBar, reused with the Win95 metrics); the arrows, the track, the thumb and the
 * grip are the Win95 rules.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

// Inverts every pixel of rect (the pressed page part: each colour XOR 0xFFFFFF)
void invertRect(cSkinDC& dc, const cRasterRect& rect)
{
    for (int32 y = rect.top; y < rect.bottom; y++)
        for (int32 x = rect.left; x < rect.right; x++)
            dc.invertPixel(x, y);
}

// One arrow button: normal = raised bevel and the arrow in TEXT; pressed (and
// not disabled) = face, a flat shadow ring, the arrow moved by (+1,+1); disabled = raised, the arrow
// etched (highlight at +1,+1, then shadow).
void paintArrowButton(const cWin95Painter& painter, cSkinDC& dc, const cWin95Ink& ink,
                      const cRasterRect& btn, eMotifArrow dir, bool pressed, bool disabled)
{
    if (btn.right - btn.left < 1 || btn.bottom - btn.top < 1)
        return;
    dc.fillRect(btn, ink.face);
    if (pressed && !disabled)
    {
        win95FrameRing(dc, btn, ink.shadow);
        cRasterRect moved = btn;
        moved.offset(1, 1);
        painter.paintArrow(dc, moved, dir, 4, ink.text);
        return;
    }
    painter.paintEdge(dc, btn, WIN95_EDGE_RAISED, false);
    if (disabled)
    {
        cRasterRect moved = btn;
        moved.offset(1, 1);
        painter.paintArrow(dc, moved, dir, 4, ink.hilight);
        painter.paintArrow(dc, btn, dir, 4, ink.shadow);
    }
    else
        painter.paintArrow(dc, btn, dir, 4, ink.text);
}

} // namespace

void cWin95Painter::paintScrollBar(cSkinDC& dc, const cRasterRect& rect, const cMotifScrollInfo& info) const
{
    cWin95Ink ink(m_palette);
    cMotifScrollLayout layout;
    layoutScrollBar(rect, info, layout);

    // The track: a checker of highlight and face in the default scheme, solid COLOR_SCROLLBAR otherwise
    if (!layout.track.isEmpty())
    {
        if (ink.scrollBar == ink.face)
            win95Checker(dc, layout.track, ink.hilight, ink.face);
        else
            dc.fillRect(layout.track, ink.scrollBar);
        // A pressed page part is drawn inverted
        if (info.pressed == MOTIF_SB_PAGELO)
            invertRect(dc, layout.pageLo);
        else if (info.pressed == MOTIF_SB_PAGEHI)
            invertRect(dc, layout.pageHi);
    }

    eMotifArrow loDir = info.vertical ? MOTIF_ARROW_UP : MOTIF_ARROW_LEFT;
    eMotifArrow hiDir = info.vertical ? MOTIF_ARROW_DOWN : MOTIF_ARROW_RIGHT;
    paintArrowButton(*this, dc, ink, layout.lineLo, loDir, info.pressed == MOTIF_SB_LINELO,
                     info.disabled || info.disableLo);
    paintArrowButton(*this, dc, ink, layout.lineHi, hiDir, info.pressed == MOTIF_SB_LINEHI,
                     info.disabled || info.disableHi);

    // The thumb: a raised face; a pressed thumb and a hot one look the same
    if (!layout.thumb.isEmpty())
    {
        dc.fillRect(layout.thumb, ink.face);
        paintEdge(dc, layout.thumb, WIN95_EDGE_RAISED, false);
    }
}

void cWin95Painter::paintComboArrow(cSkinDC& dc, const cRasterRect& rect, uint32 state) const
{
    // The DOWN button of a scroll bar: PRESSED is the dropped state
    cWin95Ink ink(m_palette);
    paintArrowButton(*this, dc, ink, rect, MOTIF_ARROW_DOWN, (state & MOTIF_ST_PRESSED) != 0,
                     (state & MOTIF_ST_DISABLED) != 0);
}

void cWin95Painter::paintSizeGrip(cSkinDC& dc, const cRasterRect& rect) const
{
    // Diagonal grooves: d = distance from the bottom-right corner; 1..12 by d mod 4 (1, 2 shadow; 3 highlight)
    cWin95Ink ink(m_palette);
    dc.fillRect(rect, ink.face);
    for (int32 y = rect.top; y < rect.bottom; y++)
        for (int32 x = rect.left; x < rect.right; x++)
        {
            int32 d = (rect.right - 1 - x) + (rect.bottom - 1 - y);
            if (d < 1 || d > 12)
                continue;
            int32 m = d % 4;
            if (m == 1 || m == 2)
                dc.setPixel(x, y, ink.shadow);
            else if (m == 3)
                dc.setPixel(x, y, ink.hilight);
        }
}
