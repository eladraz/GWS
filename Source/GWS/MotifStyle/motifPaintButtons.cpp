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
 * motifPaintButtons.cpp
 *
 * The Motif button painters: push button, check, radio, group box, combo drop-down
 * arrow, status pane and size grip.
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

// The label and the focus rectangle of a check or radio: the label starts at
// labelLeft and ends at labelRight; the focus rectangle outlines the text box.
void paintIndicatorLabel(const cMotifPainter& painter, cSkinDC& dc, const cRasterRect& rect,
                         uint32 state, const char16* text, uint32 count,
                         int32 labelLeft, int32 labelRight)
{
    if (count == 0)
        return;
    cRasterRect label(labelLeft, rect.top, labelRight, rect.bottom);
    painter.paintLabel(dc, label, state & (MOTIF_ST_DISABLED | MOTIF_ST_HIDEPREFIX), text, count,
                       RASTER_DT_VCENTER | RASTER_DT_SINGLELINE | RASTER_DT_END_ELLIPSIS);
    if (state & MOTIF_ST_FOCUSED)
    {
        cString16 stripped;
        motifStripMnemonic(text, count, stripped);
        int32 tw = 0, th = 0;
        dc.getTextExtent(stripped.getBuffer(), stripped.length(), tw, th);
        int32 pad = painter.metrics().focusLabelPad;
        int32 ty = rect.top + (rect.height() - th) / 2;
        cRasterRect focus(labelLeft - pad, ty - pad, labelLeft + tw + pad, ty + th + pad);
        focus.intersect(rect);
        painter.paintFocusRect(dc, focus, 0);
    }
}

} // namespace

void cMotifPainter::paintPushButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                    const char16* text, uint32 count) const
{
    cMotifInk ink(m_palette);
    dc.fillRect(rect, ink.base);
    cRasterRect inner = rect;
    if (state & MOTIF_ST_DEFAULT)
    {
        paintFrame3D(dc, rect, MOTIF_FRAME_BLACK, m_metrics.defaultFrame, false);
        inner = motifInflate(rect, m_metrics.defaultFrame);
    }
    bool pressed = (state & MOTIF_ST_PRESSED) != 0;
    paintBevel(dc, inner, 2, !pressed);
    cRasterRect face = motifInflate(inner, 2);
    if (pressed)
        dc.fillRect(face, ink.sel);

    cRasterRect label = face;
    if (pressed)
        label.offset(m_metrics.pressedTextOffset, m_metrics.pressedTextOffset);
    paintLabel(dc, label, state & (MOTIF_ST_DISABLED | MOTIF_ST_HIDEPREFIX), text, count,
               RASTER_DT_CENTER | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE | RASTER_DT_END_ELLIPSIS);

    if ((state & MOTIF_ST_FOCUSED) && !(state & MOTIF_ST_DISABLED))
        paintFocusRect(dc, motifInflate(rect, m_metrics.focusInset), 0);
}

void cMotifPainter::paintCheck(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                               const char16* text, uint32 count) const
{
    cMotifInk ink(m_palette);
    int32 s = m_metrics.checkBoxSize;
    bool leftText = (state & MOTIF_ST_LEFTTEXT) != 0;
    bool disabled = (state & MOTIF_ST_DISABLED) != 0;
    int32 bx = leftText ? rect.right - s : rect.left;
    int32 by = rect.top + (rect.height() - s) / 2;
    cRasterRect box(bx, by, bx + s, by + s);
    bool on = (state & (MOTIF_ST_CHECKED | MOTIF_ST_INDETERMINATE)) != 0;
    bool down = (state & MOTIF_ST_PRESSED) != 0;
    dc.fillRect(box, (on || down) && !disabled ? ink.sel : ink.base);
    paintBevel(dc, box, 2, !(on || down));

    // The 9x9 interior, (u, v) from its top-left corner
    int32 ix = bx + 2, iy = by + 2;
    if (state & MOTIF_ST_INDETERMINATE)
    {
        for (int32 v = 3; v < 5; v++)
            dc.hline(ix + 1, ix + 8, iy + v, ink.bs);
    }
    else if (state & MOTIF_ST_CHECKED)
    {
        static const int32 tick[7][2] = { {1, 3}, {2, 4}, {3, 5}, {4, 4}, {5, 3}, {6, 2}, {7, 1} };
        uint32 color = disabled ? ink.bs : ink.fg;
        for (int32 k = 0; k < 7; k++)
        {
            dc.setPixel(ix + tick[k][0], iy + tick[k][1], color);
            dc.setPixel(ix + tick[k][0], iy + tick[k][1] + 1, color);
        }
    }

    int32 gap = m_metrics.checkTextGap;
    if (leftText)
        paintIndicatorLabel(*this, dc, rect, state, text, count, rect.left, bx - gap);
    else
        paintIndicatorLabel(*this, dc, rect, state, text, count, bx + s + gap, rect.right);
}

void cMotifPainter::paintRadio(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                               const char16* text, uint32 count) const
{
    cMotifInk ink(m_palette);
    int32 s = m_metrics.checkBoxSize;
    bool leftText = (state & MOTIF_ST_LEFTTEXT) != 0;
    bool disabled = (state & MOTIF_ST_DISABLED) != 0;
    int32 bx = leftText ? rect.right - s : rect.left;
    int32 by = rect.top + (rect.height() - s) / 2;
    int32 cx = bx + s / 2, cy = by + s / 2;
    int32 radius = s / 2;
    bool lit = (state & (MOTIF_ST_CHECKED | MOTIF_ST_PRESSED)) != 0;
    bool raised = !lit;
    uint32 fill = (lit && !disabled) ? ink.sel : ink.base;

    for (int32 dy = -radius; dy <= radius; dy++)
    {
        for (int32 dx = -radius; dx <= radius; dx++)
        {
            int32 d = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
            int32 x = cx + dx, y = cy + dy;
            if (d <= radius - 2)
            {
                uint32 rgb = fill;
                if ((state & MOTIF_ST_CHECKED) && (d <= 2))
                    rgb = disabled ? ink.bs : ink.fg;
                dc.setPixel(x, y, rgb);
            }
            else if (d <= radius)
            {
                bool light = (dy < 0) || ((dy == 0) && (dx < 0));
                uint32 rgb = (light == raised) ? ink.ts : ink.bs;
                dc.setPixel(x, y, rgb);
            }
        }
    }

    int32 gap = m_metrics.checkTextGap;
    if (leftText)
        paintIndicatorLabel(*this, dc, rect, state, text, count, rect.left, bx - gap);
    else
        paintIndicatorLabel(*this, dc, rect, state, text, count, bx + s + gap, rect.right);
}

void cMotifPainter::paintGroupBox(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                  const char16* text, uint32 count) const
{
    cMotifInk ink(m_palette);
    int32 th = (count > 0) ? dc.getTextHeight() : 0;
    cRasterRect frame(rect.left, rect.top + th / 2, rect.right, rect.bottom);
    paintFrame3D(dc, frame, MOTIF_FRAME_ETCHED_IN, 2, false);
    if (th == 0)
        return;

    cString16 stripped;
    motifStripMnemonic(text, count, stripped);
    int32 tw = 0, h = 0;
    dc.getTextExtent(stripped.getBuffer(), stripped.length(), tw, h);
    int32 titleX = rect.left + m_metrics.groupBoxTitleX;
    // The title breaks the top line of the frame (the parent is base colored behind it)
    // (clipped to rect: a title wider than the box is cut at the right edge, never drawn outside)
    cRasterRect gap(titleX - 2, rect.top, titleX + tw + 2, rect.top + th);
    gap.intersect(rect);
    dc.fillRect(gap, ink.base);
    cRasterRect label(titleX, rect.top, rect.right, rect.top + th);
    label.intersect(rect);
    paintLabel(dc, label, state & (MOTIF_ST_DISABLED | MOTIF_ST_HIDEPREFIX), text, count,
               RASTER_DT_SINGLELINE);
}

void cMotifPainter::paintComboArrow(cSkinDC& dc, const cRasterRect& rect, uint32 state) const
{
    cMotifInk ink(m_palette);
    bool dropped = (state & MOTIF_ST_PRESSED) != 0;
    bool disabled = (state & MOTIF_ST_DISABLED) != 0;
    dc.fillRect(rect, dropped ? ink.sel : ink.base);
    paintBevel(dc, rect, 2, !dropped);
    cRasterRect arrow = rect;
    if (dropped)
        arrow.offset(1, 1);
    if (disabled)
    {
        cRasterRect shadow = arrow;
        shadow.offset(1, 1);
        paintArrow(dc, shadow, MOTIF_ARROW_DOWN, 4, ink.ts);
        paintArrow(dc, arrow, MOTIF_ARROW_DOWN, 4, ink.bs);
    }
    else
    {
        paintArrow(dc, arrow, MOTIF_ARROW_DOWN, 4, ink.fg);
    }
}

void cMotifPainter::paintStatusPane(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                    const char16* text, uint32 count) const
{
    cMotifInk ink(m_palette);
    dc.fillRect(rect, ink.base);
    if (!(state & MOTIF_ST_NOBORDER))
        paintBevel(dc, rect, 1, (state & MOTIF_ST_POPOUT) != 0);
    if (count == 0)
        return;
    int32 pad = m_metrics.statusTextPad;
    cRasterRect text_rect(rect.left + pad, rect.top + 1, rect.right - pad, rect.bottom - 1);
    paintLabel(dc, text_rect, state & MOTIF_ST_DISABLED, text, count,
               RASTER_DT_VCENTER | RASTER_DT_SINGLELINE | RASTER_DT_END_ELLIPSIS | RASTER_DT_NOPREFIX);
}

void cMotifPainter::paintSizeGrip(cSkinDC& dc, const cRasterRect& rect) const
{
    cMotifInk ink(m_palette);
    dc.fillRect(rect, ink.base);
    int32 w = rect.width(), h = rect.height();
    // Three grooves: u + v == s in shadow, u + v == s - 1 in the light color (u, v from the top-left)
    for (int32 i = 0; i < 3; i++)
    {
        int32 s = 26 - 4 * i;
        for (int32 u = 0; u < w; u++)
        {
            int32 v = s - u;
            if ((v >= 0) && (v < h))
                dc.setPixel(rect.left + u, rect.top + v, ink.bs);
            v = s - 1 - u;
            if ((v >= 0) && (v < h))
                dc.setPixel(rect.left + u, rect.top + v, ink.ts);
        }
    }
}
