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
#include "xStl/data/utf16.h"
#include "GWS/Win95Style/win95Paint.h"
#include "GWS/Win95Style/win95PaintInternal.h"
#include "GWS/MotifStyle/motifPaintInternal.h"   // motifStripMnemonic (the "&" mnemonic rule, shared)

/*
 * win95PaintButtons.cpp
 *
 * The Win95 push button, check box and radio button. All
 * pixels come from the rules of those sections; the label uses the inherited paintLabel, which has the
 * two-tone etched disabled look of the palette's highlight and shadow.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

// The disc of a radio button in its 13x13 cell: row y spans x0..x1 inclusive
const int32 kDiscSpan[12][2] = {
    {4, 7}, {2, 9}, {1, 10}, {1, 10}, {0, 11}, {0, 11}, {0, 11}, {0, 11}, {1, 10}, {1, 10}, {2, 9}, {4, 7} };

// The check mark of a check box in its 9x9 interior: column u = 1..7 (c = u - 1) covers rows
// kTickTop[c] .. kTickTop[c] + 2
const int32 kTickTop[7] = { 3, 4, 5, 4, 3, 2, 1 };

bool inDisc(int32 x, int32 y)
{
    return y >= 0 && y < 12 && x >= kDiscSpan[y][0] && x <= kDiscSpan[y][1];
}

// Ring 0 of the disc: a disc pixel with a 4-neighbour outside the disc
bool discRing0(int32 x, int32 y)
{
    return inDisc(x, y) && (!inDisc(x - 1, y) || !inDisc(x + 1, y) || !inDisc(x, y - 1) || !inDisc(x, y + 1));
}

// Ring 1: the remaining disc pixels with a 4-neighbour outside the remainder
bool discRing1(int32 x, int32 y)
{
    if (!inDisc(x, y) || discRing0(x, y))
        return false;
    const int32 nx[4] = { x - 1, x + 1, x, x };
    const int32 ny[4] = { y, y, y - 1, y + 1 };
    for (int32 i = 0; i < 4; i++)
        if (!inDisc(nx[i], ny[i]) || discRing0(nx[i], ny[i]))
            return true;
    return false;
}

// The indicator cell (s x s, vertically centred; LEFTTEXT: at the right) and the label span
void indicatorLayout(const cRasterRect& rect, uint32 state, int32 s, int32 gap,
                     cRasterRect& cell, int32& labelLeft, int32& labelRight)
{
    bool leftText = (state & MOTIF_ST_LEFTTEXT) != 0;
    int32 bx = leftText ? rect.right - s : rect.left;
    int32 by = rect.top + (rect.height() - s) / 2;
    cell = cRasterRect(bx, by, bx + s, by + s);
    if (leftText)
    {
        labelLeft = rect.left;
        labelRight = bx - gap;
    }
    else
    {
        labelLeft = bx + s + gap;
        labelRight = rect.right;
    }
}

// The label of a check or radio, and its focus rectangle around the text box (the box of the Motif painter,
// drawn as the Win95 XOR focus)
void indicatorLabel(const cWin95Painter& painter, cSkinDC& dc, const cRasterRect& rect, uint32 state,
                    const char16* text, uint32 count, int32 labelLeft, int32 labelRight)
{
    if (count == 0 || labelRight <= labelLeft)
        return;
    cRasterRect label(labelLeft, rect.top, labelRight, rect.bottom);
    painter.paintLabel(dc, label, state & (MOTIF_ST_DISABLED | MOTIF_ST_HIDEPREFIX), text, count,
                       RASTER_DT_VCENTER | RASTER_DT_SINGLELINE);
    if ((state & MOTIF_ST_FOCUSED) && !(state & MOTIF_ST_DISABLED))
    {
        cString16 stripped;
        motifStripMnemonic(text, count, stripped);
        int32 tw = 0, th = 0;
        dc.getTextExtent(stripped.getBuffer(), stripped.length(), tw, th);
        int32 ty = rect.top + (rect.height() - th) / 2;
        cRasterRect focus(labelLeft - 1, ty - 1, labelLeft + tw + 1, ty + th + 1);
        focus.intersect(rect);
        painter.paintFocusRect(dc, focus, 0);
    }
}

} // namespace

void cWin95Painter::paintPushButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                    const char16* text, uint32 count) const
{
    cWin95Ink ink(m_palette);
    dc.fillRect(rect, ink.face);
    bool pressed = (state & MOTIF_ST_PRESSED) != 0;
    bool isDefault = (state & MOTIF_ST_DEFAULT) != 0;
    // The rect inside the default ring (the label and the bevel start from it)
    cRasterRect base = rect;
    if (pressed)
    {
        // A black ring, then a shadow ring inside it; the face stays
        win95FrameRing(dc, base, ink.frame);
        base = win95Inflate(base, -1);
        win95FrameRing(dc, base, ink.shadow);
    }
    else
    {
        if (isDefault)
        {
            win95FrameRing(dc, base, ink.frame);
            base = win95Inflate(base, -1);
        }
        paintEdge(dc, base, WIN95_EDGE_RAISED, true);
    }
    // The label: the base rect less two pixels on every side, moved by the pressed offset
    cRasterRect label = win95Inflate(base, -2);
    if (pressed)
        label.offset(m_metrics.pressedTextOffset, m_metrics.pressedTextOffset);
    paintLabel(dc, label, state & (MOTIF_ST_DISABLED | MOTIF_ST_HIDEPREFIX), text, count,
               RASTER_DT_CENTER | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE);
    if ((state & MOTIF_ST_FOCUSED) && !(state & MOTIF_ST_DISABLED))
        paintFocusRect(dc, win95Inflate(rect, -m_metrics.focusInset), 0);
}

void cWin95Painter::paintCheck(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                               const char16* text, uint32 count) const
{
    cWin95Ink ink(m_palette);
    cRasterRect box;
    int32 labelLeft = 0, labelRight = 0;
    indicatorLayout(rect, state, m_metrics.checkBoxSize, m_metrics.checkTextGap, box, labelLeft, labelRight);
    indicatorLabel(*this, dc, rect, state, text, count, labelLeft, labelRight);

    bool disabled = (state & MOTIF_ST_DISABLED) != 0;
    bool pressed = (state & MOTIF_ST_PRESSED) != 0;
    bool indeterminate = (state & MOTIF_ST_INDETERMINATE) != 0;
    bool checked = (state & MOTIF_ST_CHECKED) != 0;
    paintEdge(dc, box, WIN95_EDGE_SUNKEN, false);
    cRasterRect inner = win95Inflate(box, -2);
    if (indeterminate)
        win95Checker(dc, inner, ink.hilight, ink.face);
    else
        dc.fillRect(inner, (pressed || disabled) ? ink.face : ink.window);
    if (checked || indeterminate)
    {
        uint32 tick = (indeterminate || disabled) ? ink.shadow : ink.windowText;
        for (int32 c = 0; c < 7; c++)
            for (int32 v = kTickTop[c]; v < kTickTop[c] + 3; v++)
                dc.setPixel(inner.left + c + 1, inner.top + v, tick);
    }
}

void cWin95Painter::paintRadio(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                               const char16* text, uint32 count) const
{
    cWin95Ink ink(m_palette);
    cRasterRect cell;
    int32 labelLeft = 0, labelRight = 0;
    indicatorLayout(rect, state, m_metrics.checkBoxSize, m_metrics.checkTextGap, cell, labelLeft, labelRight);
    indicatorLabel(*this, dc, rect, state, text, count, labelLeft, labelRight);

    bool interiorFace = (state & (MOTIF_ST_PRESSED | MOTIF_ST_DISABLED)) != 0;
    for (int32 y = 0; y < 12; y++)
        for (int32 x = 0; x < 12; x++)
        {
            int32 px = cell.left + x, py = cell.top + y;
            if (discRing0(x, y))
                dc.setPixel(px, py, (x + y <= 10) ? ink.shadow : ink.hilight);
            else if (discRing1(x, y))
                dc.setPixel(px, py, (x + y <= 10) ? ink.dkshadow : ink.light);
            else if (inDisc(x, y))
                dc.setPixel(px, py, interiorFace ? ink.face : ink.window);
        }
    if (state & MOTIF_ST_CHECKED)
    {
        // The dot: row 4: 5..6, rows 5 and 6: 4..7, row 7: 5..6 (disabled: shadow)
        uint32 dot = (state & MOTIF_ST_DISABLED) ? ink.shadow : ink.windowText;
        static const int32 dotSpan[4][3] = { {4, 5, 6}, {5, 4, 7}, {6, 4, 7}, {7, 5, 6} };
        for (int32 i = 0; i < 4; i++)
            for (int32 x = dotSpan[i][1]; x <= dotSpan[i][2]; x++)
                dc.setPixel(cell.left + x, cell.top + dotSpan[i][0], dot);
    }
}
