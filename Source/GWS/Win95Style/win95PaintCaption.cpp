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
#include "GWS/skinFrame.h"

/*
 * win95PaintCaption.cpp
 *
 * The Win95 caption bar: the layout of the parts, the paint in the design's
 * order, the system box (the caller's glyph, or ours) and the caption buttons with their pixel glyphs.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

namespace {

// The pixel of a glyph, drawn in rgb
void dot(cSkinDC& dc, int32 x, int32 y, uint32 rgb) { dc.setPixel(x, y, rgb); }

// A horizontal run [x0, x1) on row y
void run(cSkinDC& dc, int32 x0, int32 x1, int32 y, uint32 rgb)
{
    dc.fillRect(cRasterRect(x0, y, x1, y + 1), rgb);
}

// A vertical run [y0, y1) on column x
void column(cSkinDC& dc, int32 x, int32 y0, int32 y1, uint32 rgb)
{
    dc.fillRect(cRasterRect(x, y0, x + 1, y1), rgb);
}

// Draws one caption glyph: the pixel set of the glyph, relative to (gx, gy) = origin.
// smallCaption: the 11x11 cell of the tool window caption (only CLOSE is drawn there).
void paintCaptionGlyph(cSkinDC& dc, eMotifCaptionPart part, int32 gx, int32 gy, uint32 rgb,
                       bool smallCaption, bool maximized)
{
    switch (part)
    {
    case MOTIF_CAP_CLOSE:
        if (smallCaption)
        {
            for (int32 r = 0; r <= 4; r++)
            {
                dot(dc, gx + 2 + r, gy + 3 + r, rgb);
                dot(dc, gx + 3 + r, gy + 3 + r, rgb);
                dot(dc, gx + 6 - r, gy + 3 + r, rgb);
                dot(dc, gx + 7 - r, gy + 3 + r, rgb);
            }
        }
        else
        {
            for (int32 r = 0; r <= 6; r++)
            {
                dot(dc, gx + 4 + r, gy + 3 + r, rgb);
                dot(dc, gx + 5 + r, gy + 3 + r, rgb);
                dot(dc, gx + 10 - r, gy + 3 + r, rgb);
                dot(dc, gx + 11 - r, gy + 3 + r, rgb);
            }
        }
        break;
    case MOTIF_CAP_MINIMIZE:
        dc.fillRect(cRasterRect(gx + 4, gy + 9, gx + 10, gy + 11), rgb);
        break;
    case MOTIF_CAP_MAXIMIZE:
        if (!maximized)
        {
            run(dc, gx + 3, gx + 12, gy + 2, rgb);
            run(dc, gx + 3, gx + 12, gy + 3, rgb);
            run(dc, gx + 3, gx + 12, gy + 9, rgb);
            column(dc, gx + 3, gy + 4, gy + 9, rgb);
            column(dc, gx + 11, gy + 4, gy + 9, rgb);
        }
        else
        {
            // The back window, the front window over a FACE fill
            run(dc, gx + 5, gx + 11, gy + 2, rgb);
            run(dc, gx + 5, gx + 11, gy + 3, rgb);
            run(dc, gx + 5, gx + 11, gy + 7, rgb);
            column(dc, gx + 5, gy + 4, gy + 7, rgb);
            column(dc, gx + 10, gy + 4, gy + 7, rgb);
            dc.fillRect(cRasterRect(gx + 3, gy + 5, gx + 9, gy + 11), 0x00C0C0C0);
            run(dc, gx + 3, gx + 9, gy + 5, rgb);
            run(dc, gx + 3, gx + 9, gy + 6, rgb);
            run(dc, gx + 3, gx + 9, gy + 10, rgb);
            column(dc, gx + 3, gy + 7, gy + 10, rgb);
            column(dc, gx + 8, gy + 7, gy + 10, rgb);
        }
        break;
    default:
        break;
    }
}

// The caption cell (16x14 normal, 11x11 small) and the rule rows of the metrics
void captionCell(const cMotifMetrics& m, bool smallCaption, int32& cw, int32& ch)
{
    if (smallCaption)
    {
        cw = m.smallCellWidth - 2;
        ch = m.smallCellHeight - 4;
    }
    else
    {
        cw = m.captionCellWidth - 2;
        ch = m.captionCellHeight - 4;
    }
}

} // namespace

void cWin95Painter::layoutCaption(const cRasterRect& rect, const cMotifCaption& info,
                                  cMotifCaptionLayout& layout) const
{
    const int32 L = rect.left, T = rect.top, R = rect.right, B = rect.bottom;
    const int32 rule = m_metrics.captionRuleRows;
    const bool smallCaption = info.smallCaption;
    int32 cw = 0, ch = 0;
    captionCell(m_metrics, smallCaption, cw, ch);
    const int32 y0 = T + 2;
    const int32 gap = m_metrics.captionButtonGap;

    layout = cMotifCaptionLayout();
    layout.bar = rect;
    if (info.hasSysMenu && !smallCaption)
        layout.sysMenu = cRasterRect(L + 2, T + 1, L + 18, T + 17);

    int32 c = R - 2;
    if (info.hasClose)
    {
        layout.close = cRasterRect(c - cw, y0, c, y0 + ch);
        c = layout.close.left - gap;
    }
    if (info.hasMaximize)
    {
        layout.maximize = cRasterRect(c - cw, y0, c, y0 + ch);
        c = layout.maximize.left;
    }
    if (info.hasMinimize)
    {
        layout.minimize = cRasterRect(c - cw, y0, c, y0 + ch);
        c = layout.minimize.left;
    }

    // The title runs to the leftmost button (or the bar's end) and clears the system box
    int32 leftmost = R;
    if (info.hasClose) leftmost = layout.close.left;
    if (info.hasMaximize && layout.maximize.left < leftmost) leftmost = layout.maximize.left;
    if (info.hasMinimize && layout.minimize.left < leftmost) leftmost = layout.minimize.left;
    const int32 titleLeft = info.hasSysMenu && !smallCaption ? layout.sysMenu.right + 2 : L + 2;
    const int32 titleRight = leftmost < R ? leftmost - 2 : R - 2;
    if (titleRight > titleLeft)
        layout.title = cRasterRect(titleLeft, T, titleRight, B - rule);
}

void cWin95Painter::paintCaption(cSkinDC& dc, const cRasterRect& rect, const cMotifCaption& info) const
{
    cWin95Ink ink(m_palette);
    cMotifCaptionLayout layout;
    layoutCaption(rect, info, layout);
    const bool smallCaption = info.smallCaption;
    const int32 rule = m_metrics.captionRuleRows;

    // 1. The bar and the rule rows
    cRasterRect bar(rect.left, rect.top, rect.right, rect.bottom - rule);
    if (info.inButton)
    {
        // FACE, or the checker of hilight and face when active
        if (info.active)
            skinChecker(dc, bar, ink.hilight, ink.face);
        else
            dc.fillRect(bar, ink.face);
    }
    else
        dc.fillRect(bar, info.active ? ink.activeCaption : ink.inactiveCaption);
    if (rule > 0)
        dc.fillRect(cRasterRect(rect.left, rect.bottom - rule, rect.right, rect.bottom), ink.face);

    // 2. The system box: the caller's glyph, or ours
    if (info.hasSysMenu && !smallCaption)
    {
        const cRasterRect& sm = layout.sysMenu;
        if (info.icon != NULL)
            paintGlyph(dc, sm.left, sm.top, *info.icon, false);
        else
        {
            const int32 sx = sm.left, sy = sm.top;
            dc.fillRect(cRasterRect(sx + 1, sy + 2, sx + 15, sy + 14), ink.window);
            win95FrameRing(dc, cRasterRect(sx + 1, sy + 2, sx + 15, sy + 14), ink.text);
            dc.fillRect(cRasterRect(sx + 2, sy + 3, sx + 14, sy + 5),
                        info.active ? ink.activeCaption : ink.inactiveCaption);
        }
    }

    // 3. The title, in the caption text colour
    if (info.title != NULL && info.titleCount > 0 && !layout.title.isEmpty())
    {
        // The title of a button is BTNTEXT, active or not
        dc.setTextColor(info.inButton ? ink.text : (info.active ? ink.activeCaptionText : ink.inactiveCaptionText));
        cRasterRect title = layout.title;
        dc.drawText(info.title, info.titleCount, title,
                    RASTER_DT_LEFT | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE |
                    RASTER_DT_END_ELLIPSIS | RASTER_DT_NOPREFIX);
    }

    // 4. The caption buttons: face, a bevel (sunken when held), the glyph in text (etched when disabled)
    struct cButton { eMotifCaptionPart part; cRasterRect rect; bool present; bool disabled; };
    cButton buttons[3] = {
        { MOTIF_CAP_MINIMIZE, layout.minimize, info.hasMinimize, info.disabledMinimize },
        { MOTIF_CAP_MAXIMIZE, layout.maximize, info.hasMaximize, info.disabledMaximize },
        { MOTIF_CAP_CLOSE, layout.close, info.hasClose, info.disabledClose } };
    for (int32 i = 0; i < 3; i++)
    {
        const cButton& b = buttons[i];
        if (!b.present || b.rect.isEmpty())
            continue;
        dc.fillRect(b.rect, ink.face);
        const bool pressed = (info.pressed == b.part) && !b.disabled;
        if (pressed)
            paintEdge(dc, b.rect, WIN95_EDGE_SUNKEN, true);
        else
            paintEdge(dc, b.rect, WIN95_EDGE_RAISED, true);
        const int32 gx = pressed ? b.rect.left + 1 : b.rect.left;
        const int32 gy = pressed ? b.rect.top + 1 : b.rect.top;
        const bool maximized = (b.part == MOTIF_CAP_MAXIMIZE) && info.maximized;
        if (b.disabled)
        {
            // Etched: the highlight one pixel down and right, then the shadow
            paintCaptionGlyph(dc, b.part, gx + 1, gy + 1, ink.hilight, smallCaption, maximized);
            paintCaptionGlyph(dc, b.part, gx, gy, ink.shadow, smallCaption, maximized);
        }
        else
            paintCaptionGlyph(dc, b.part, gx, gy, ink.text, smallCaption, maximized);
    }
}
