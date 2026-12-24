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
#include "GWS/MotifStyle/motifPaintInternal.h"   // motifStripMnemonic (the "&" mnemonic rule, shared)

/*
 * win95PaintMenu.cpp
 *
 * The Win95 menu bar, popup border and items. The separator and the
 * measures are the Motif rules, reached through the palette; the bar, the popup and the items are ours.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

// The 7x7 check mark: column c covers rows kTick7[c] .. kTick7[c] + 2 of the box
const int32 kTick7[7] = { 2, 3, 4, 3, 2, 1, 0 };

// The 4x4 radio dot: row i spans dotSpan[i][0] .. dotSpan[i][1]
const int32 kDot4[4][2] = { {1, 2}, {0, 3}, {0, 3}, {1, 2} };

// The mark of a popup item drawn in ink at offset (dx, dy) from its box
void paintMark(cSkinDC& dc, const cRasterRect& rect, const cMotifMenuItem& item, int32 cw, uint32 ink,
               int32 dx, int32 dy)
{
    const int32 H = rect.bottom - rect.top;
    if (item.radioCheck)
    {
        const int32 bx = rect.left + dx + (cw - 4) / 2;
        const int32 by = rect.top + dy + (H - 4) / 2;
        for (int32 i = 0; i < 4; i++)
            for (int32 x = kDot4[i][0]; x <= kDot4[i][1]; x++)
                dc.setPixel(bx + x, by + i, ink);
    }
    else
    {
        const int32 bx = rect.left + dx + (cw - 7) / 2;
        const int32 by = rect.top + dy + (H - 7) / 2;
        for (int32 c = 0; c < 7; c++)
            for (int32 r = 0; r < 3; r++)
                dc.setPixel(bx + c, by + kTick7[c] + r, ink);
    }
}

} // namespace

void cWin95Painter::paintMenuBar(cSkinDC& dc, const cRasterRect& rect) const
{
    cWin95Ink ink(m_palette);
    dc.fillRect(rect, ink.menu);
    const int32 rule = m_metrics.menuBarRuleRows;
    if (rule > 0)
        dc.fillRect(cRasterRect(rect.left, rect.bottom - rule, rect.right, rect.bottom), ink.face);
}

void cWin95Painter::paintMenuPopup(cSkinDC& dc, const cRasterRect& rect) const
{
    cWin95Ink ink(m_palette);
    dc.fillRect(rect, ink.menu);
    paintEdge(dc, rect, WIN95_EDGE_RAISED, false);
    // The outer top and left pixels are the menu's own colour (the bevel's dark bottom and right stay)
    dc.fillRect(cRasterRect(rect.left, rect.top, rect.right - 1, rect.top + 1), ink.menu);
    dc.fillRect(cRasterRect(rect.left, rect.top, rect.left + 1, rect.bottom - 1), ink.menu);
}

void cWin95Painter::paintMenuItem(cSkinDC& dc, const cRasterRect& rect, const cMotifMenuItem& item) const
{
    cWin95Ink ink(m_palette);
    const bool disabled = (item.state & MOTIF_ST_DISABLED) != 0;
    const bool hot = (item.state & MOTIF_ST_HOT) != 0;
    const bool hidePrefix = (item.state & MOTIF_ST_HIDEPREFIX) != 0;
    const bool checked = (item.state & MOTIF_ST_CHECKED) != 0;
    const int32 L = rect.left, T = rect.top, R = rect.right, B = rect.bottom;
    const int32 checkW = m_metrics.menuCheckWidth;
    const int32 arrowW = m_metrics.menuArrowWidth;
    // The label: "&A" draws an underlined A. With MOTIF_ST_HIDEPREFIX the '&' is removed and no underline is
    // drawn, so the stripped text is drawn as it is (NOPREFIX keeps a literal "&&" pair as one '&').
    cString16 stripped;
    const char16* label = item.text;
    uint32 labelCount = item.textCount;
    if (hidePrefix)
    {
        motifStripMnemonic(item.text, item.textCount, stripped);
        label = stripped.getBuffer();
        labelCount = stripped.length();
    }
    const uint32 prefix = hidePrefix ? RASTER_DT_NOPREFIX : 0;

    // Bar item: a HOT item is a HIGHLIGHT box; the text is centred
    if (item.inBar)
    {
        cRasterRect box(L, T, R, B - m_metrics.menuBarRuleRows);
        uint32 text = ink.menuText;
        if (hot)
        {
            dc.fillRect(box, ink.highlight);
            text = ink.highlightText;
        }
        if (label == NULL || labelCount == 0)
            return;
        cRasterRect tr = rect;
        if (disabled && !hot)
        {
            dc.setTextColor(ink.hilight);
            cRasterRect shifted = tr;
            shifted.offset(1, 1);
            dc.drawText(label, labelCount, shifted, RASTER_DT_CENTER | RASTER_DT_VCENTER |
                        RASTER_DT_SINGLELINE | prefix);
            dc.setTextColor(ink.shadow);
        }
        else
            dc.setTextColor(disabled ? ink.grayText : text);
        dc.drawText(label, labelCount, tr, RASTER_DT_CENTER | RASTER_DT_VCENTER |
                    RASTER_DT_SINGLELINE | prefix);
        return;
    }

    // Popup item: the highlight or the menu colour, the check column, the text, the accelerator, the arrow
    uint32 text = ink.menuText;
    if (hot)
    {
        dc.fillRect(rect, ink.highlight);
        text = ink.highlightText;
    }
    else
        dc.fillRect(rect, ink.menu);

    const bool etched = disabled && !hot;
    const uint32 mark = disabled && hot ? ink.grayText : text;
    if (etched)
    {
        // Etched: highlight one pixel down and right, then shadow
        cRasterRect textRect(L + checkW, T, R - arrowW, B);
        if (label != NULL && labelCount > 0)
        {
            cRasterRect hi = textRect;
            hi.offset(1, 1);
            dc.setTextColor(ink.hilight);
            dc.drawText(label, labelCount, hi, RASTER_DT_LEFT | RASTER_DT_VCENTER |
                        RASTER_DT_SINGLELINE | RASTER_DT_END_ELLIPSIS | prefix);
            dc.setTextColor(ink.shadow);
            cRasterRect t = textRect;
            dc.drawText(label, labelCount, t, RASTER_DT_LEFT | RASTER_DT_VCENTER |
                        RASTER_DT_SINGLELINE | RASTER_DT_END_ELLIPSIS | prefix);
        }
    }
    else
    {
        if (label != NULL && labelCount > 0)
        {
            cRasterRect textRect(L + checkW, T, R - arrowW, B);
            dc.setTextColor(mark);
            dc.drawText(label, labelCount, textRect, RASTER_DT_LEFT | RASTER_DT_VCENTER |
                        RASTER_DT_SINGLELINE | RASTER_DT_END_ELLIPSIS | prefix);
        }
    }

    if (item.accel != NULL && item.accelCount > 0)
    {
        cRasterRect accelRect(L + checkW, T, R - arrowW - 8, B);
        if (etched)
        {
            cRasterRect hi = accelRect;
            hi.offset(1, 1);
            dc.setTextColor(ink.hilight);
            dc.drawText(item.accel, item.accelCount, hi, RASTER_DT_RIGHT | RASTER_DT_VCENTER |
                        RASTER_DT_SINGLELINE | RASTER_DT_NOPREFIX);
            dc.setTextColor(ink.shadow);
        }
        else
            dc.setTextColor(mark);
        dc.drawText(item.accel, item.accelCount, accelRect, RASTER_DT_RIGHT | RASTER_DT_VCENTER |
                    RASTER_DT_SINGLELINE | RASTER_DT_NOPREFIX);
    }

    // The check column: a bitmap, the tick or the dot, in the ink (etched when disabled and not hot)
    if (item.bitmap != NULL)
    {
        const int32 cx = item.bitmap->cx;
        paintGlyph(dc, L + (checkW - cx) / 2, T + (B - T - cx) / 2, *item.bitmap, disabled && !hot);
    }
    else if (checked)
    {
        if (etched)
        {
            paintMark(dc, rect, item, checkW, ink.hilight, 1, 1);
            paintMark(dc, rect, item, checkW, ink.shadow, 0, 0);
        }
        else
            paintMark(dc, rect, item, checkW, mark, 0, 0);
    }

    // The submenu arrow: right, size 4, centred in the right column
    if (item.subMenu)
    {
        cRasterRect arrow(R - arrowW, T, R, B);
        if (etched)
        {
            cRasterRect hi = arrow;
            hi.offset(1, 1);
            paintArrow(dc, hi, MOTIF_ARROW_RIGHT, 4, ink.hilight);
            paintArrow(dc, arrow, MOTIF_ARROW_RIGHT, 4, ink.shadow);
        }
        else
            paintArrow(dc, arrow, MOTIF_ARROW_RIGHT, 4, mark);
    }
}
