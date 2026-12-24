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
 * motifPaintCaption.cpp
 *
 * The caption bar and the menus: caption layout, paint, glyphs and hit test;
 * menu bar, popup, item and its measure.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/utf16.h"
#include "GWS/skinDC.h"
#include "GWS/skinFrame.h"
#include "GWS/MotifStyle/motifPaint.h"
#include "GWS/MotifStyle/motifPaintInternal.h"

namespace {

// The 14 pixel tick of a check, its 9x9 interior at (ox, oy)
void drawTick(cSkinDC& dc, int32 ox, int32 oy, uint32 rgb)
{
    static const int32 tick[7][2] = { {1, 3}, {2, 4}, {3, 5}, {4, 4}, {5, 3}, {6, 2}, {7, 1} };
    for (int32 k = 0; k < 7; k++)
    {
        dc.setPixel(ox + tick[k][0], oy + tick[k][1], rgb);
        dc.setPixel(ox + tick[k][0], oy + tick[k][1] + 1, rgb);
    }
}

// A caption button glyph, relative to the top-left (bx, by) of its 16x16 button.
void drawCaptionGlyph(cSkinDC& dc, eMotifCaptionPart part, int32 bx, int32 by, bool maximized,
                      uint32 rgb, uint32 face)
{
    switch (part)
    {
    case MOTIF_CAP_SYSMENU:
        dc.fillRect(cRasterRect(bx + 4, by + 7, bx + 12, by + 10), rgb);
        break;
    case MOTIF_CAP_MINIMIZE:
        dc.fillRect(cRasterRect(bx + 6, by + 6, bx + 10, by + 10), rgb);
        break;
    case MOTIF_CAP_MAXIMIZE:
        if (!maximized)
        {
            motifFrame(dc, cRasterRect(bx + 3, by + 3, bx + 13, by + 13), rgb);
            dc.fillRect(cRasterRect(bx + 3, by + 3, bx + 13, by + 5), rgb);
        }
        else
        {
            // back window, then the front window over it
            motifFrame(dc, cRasterRect(bx + 5, by + 3, bx + 13, by + 11), rgb);
            dc.fillRect(cRasterRect(bx + 5, by + 3, bx + 13, by + 5), rgb);
            dc.fillRect(cRasterRect(bx + 3, by + 5, bx + 11, by + 13), face);
            motifFrame(dc, cRasterRect(bx + 3, by + 5, bx + 11, by + 13), rgb);
            dc.fillRect(cRasterRect(bx + 3, by + 5, bx + 11, by + 7), rgb);
        }
        break;
    case MOTIF_CAP_CLOSE:
        for (int32 i = 0; i < 8; i++)
        {
            dc.setPixel(bx + 4 + i, by + 4 + i, rgb);
            dc.setPixel(bx + 5 + i, by + 4 + i, rgb);
            dc.setPixel(bx + 11 - i, by + 4 + i, rgb);
            dc.setPixel(bx + 12 - i, by + 4 + i, rgb);
        }
        break;
    default:
        break;
    }
}

// The arrow of a menu item or a submenu, in rgb, or the etched pair when disabled
void drawMenuArrow(const cMotifPainter& painter, cSkinDC& dc, const cRasterRect& rect,
                   eMotifArrow dir, bool disabled, const cMotifInk& ink)
{
    if (disabled)
    {
        cRasterRect shadow = rect;
        shadow.offset(1, 1);
        painter.paintArrow(dc, shadow, dir, 4, ink.ts);
        painter.paintArrow(dc, rect, dir, 4, ink.bs);
    }
    else
    {
        painter.paintArrow(dc, rect, dir, 4, ink.fg);
    }
}

} // namespace

eMotifCaptionPart cMotifCaptionLayout::hitTest(int32 x, int32 y) const
{
    if (sysMenu.contains(x, y))
        return MOTIF_CAP_SYSMENU;
    if (minimize.contains(x, y))
        return MOTIF_CAP_MINIMIZE;
    if (maximize.contains(x, y))
        return MOTIF_CAP_MAXIMIZE;
    if (close.contains(x, y))
        return MOTIF_CAP_CLOSE;
    if (bar.contains(x, y))
        return MOTIF_CAP_TITLE;
    return MOTIF_CAP_NONE;
}

void cMotifPainter::layoutCaption(const cRasterRect& rect, const cMotifCaption& info,
                                  cMotifCaptionLayout& layout) const
{
    layout = cMotifCaptionLayout();
    layout.bar = rect;
    cRasterRect inner = motifInflate(rect, 1);
    int32 btn = m_metrics.captionButton;
    int32 y0 = inner.top + (inner.height() - btn) / 2;
    if (info.hasSysMenu)
        layout.sysMenu = cRasterRect(inner.left + 1, y0, inner.left + 1 + btn, y0 + btn);

    int32 cursor = inner.right - 1;
    if (info.hasClose)
    {
        layout.close = cRasterRect(cursor - btn, y0, cursor, y0 + btn);
        cursor -= btn + m_metrics.captionButtonGap;
    }
    if (info.hasMaximize)
    {
        layout.maximize = cRasterRect(cursor - btn, y0, cursor, y0 + btn);
        cursor -= btn + m_metrics.captionButtonGap;
    }
    if (info.hasMinimize)
    {
        layout.minimize = cRasterRect(cursor - btn, y0, cursor, y0 + btn);
        cursor -= btn + m_metrics.captionButtonGap;
    }
    int32 titleLeft = info.hasSysMenu ? (layout.sysMenu.right + 2) : (inner.left + 1);
    layout.title = cRasterRect(titleLeft, inner.top, cursor, inner.bottom);
}

void cMotifPainter::paintCaption(cSkinDC& dc, const cRasterRect& rect, const cMotifCaption& info) const
{
    cMotifCaptionLayout layout;
    layoutCaption(rect, info, layout);
    cMotifInk ink(m_palette);

    paintBevel(dc, rect, 1, true);
    cRasterRect inner = motifInflate(rect, 1);
    if (info.inButton)
    {
        // Base, or the checker of ts and base when active
        cMotifInk ink(m_palette);
        if (info.active)
            skinChecker(dc, inner, ink.ts, ink.base);
        else
            dc.fillRect(inner, ink.base);
    }
    else
        dc.fillRect(inner, info.active ? m_palette.activeCaption() : m_palette.inactiveCaption());

    if ((info.title != NULL) && (info.titleCount > 0) && !layout.title.isEmpty())
    {
        // The title of a button is the foreground colour
        dc.setTextColor(info.inButton ? m_palette.foreground()
                                      : (info.active ? m_palette.activeCaptionText() : m_palette.inactiveCaptionText()));
        cRasterRect title = layout.title;
        dc.drawText(info.title, info.titleCount, title,
                    RASTER_DT_CENTER | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE |
                    RASTER_DT_END_ELLIPSIS | RASTER_DT_NOPREFIX);
    }

    struct cButton { eMotifCaptionPart part; cRasterRect rect; bool disabled; };
    cButton buttons[4] = {
        { MOTIF_CAP_SYSMENU, layout.sysMenu, false },
        { MOTIF_CAP_MINIMIZE, layout.minimize, info.disabledMinimize },
        { MOTIF_CAP_MAXIMIZE, layout.maximize, info.disabledMaximize },
        { MOTIF_CAP_CLOSE, layout.close, info.disabledClose } };
    for (int32 i = 0; i < 4; i++)
    {
        const cRasterRect& btn = buttons[i].rect;
        if (btn.isEmpty())
            continue;
        bool pressed = (info.pressed == buttons[i].part) && !buttons[i].disabled;
        dc.fillRect(btn, pressed ? ink.sel : ink.base);
        paintBevel(dc, btn, 2, !pressed);
        int32 off = pressed ? 1 : 0;
        if (buttons[i].disabled)
        {
            drawCaptionGlyph(dc, buttons[i].part, btn.left + 1, btn.top + 1, info.maximized, ink.ts, ink.base);
            drawCaptionGlyph(dc, buttons[i].part, btn.left, btn.top, info.maximized, ink.bs, ink.base);
        }
        else
        {
            drawCaptionGlyph(dc, buttons[i].part, btn.left + off, btn.top + off, info.maximized,
                             ink.fg, ink.base);
        }
    }
}

int32 cMotifPainter::measureMenuItem(cSkinDC& dc, const cMotifMenuItem& item) const
{
    cString16 text;
    motifStripMnemonic(item.text, item.textCount, text);
    int32 tw = 0, th = 0;
    dc.getTextExtent(text.getBuffer(), text.length(), tw, th);
    if (item.inBar)
        return tw + 2 * m_metrics.menuTextPadX;
    int32 aw = 0;
    if (item.accelCount > 0)
        dc.getTextExtent(item.accel, item.accelCount, aw, th);
    return m_metrics.menuCheckWidth + tw + ((item.accelCount > 0) ? (m_metrics.menuArrowWidth + aw) : 0) +
           m_metrics.menuArrowWidth;
}

void cMotifPainter::paintMenuBar(cSkinDC& dc, const cRasterRect& rect) const
{
    cMotifInk ink(m_palette);
    dc.fillRect(rect, ink.base);
    paintBevel(dc, rect, 1, true);
}

void cMotifPainter::paintMenuPopup(cSkinDC& dc, const cRasterRect& rect) const
{
    cMotifInk ink(m_palette);
    dc.fillRect(rect, ink.base);
    paintBevel(dc, rect, m_metrics.popupBorder, true);
}

void cMotifPainter::paintMenuItem(cSkinDC& dc, const cRasterRect& rect, const cMotifMenuItem& item) const
{
    cMotifInk ink(m_palette);
    bool disabled = (item.state & MOTIF_ST_DISABLED) != 0;
    bool armed = (item.state & (MOTIF_ST_HOT | MOTIF_ST_SELECTED)) != 0;
    uint32 flags = item.state & (MOTIF_ST_DISABLED | MOTIF_ST_HIDEPREFIX);

    if (item.inBar)
    {
        if (armed)
        {
            dc.fillRect(rect, ink.sel);
            paintBevel(dc, rect, 1, true);
        }
        paintLabel(dc, rect, flags, item.text, item.textCount,
                   RASTER_DT_CENTER | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE);
        return;
    }

    dc.fillRect(rect, ink.base);
    if (armed)
    {
        dc.fillRect(rect, ink.sel);
        paintBevel(dc, rect, 1, true);
    }

    // The check column: a bitmap, a tick or a bullet
    int32 left = rect.left, top = rect.top, right = rect.right, bottom = rect.bottom;
    int32 height = rect.height();
    uint32 mark = disabled ? ink.bs : ink.fg;
    if (item.bitmap != NULL && item.bitmap->image != NULL)
    {
        int32 h = (int32)item.bitmap->image->getHeight();
        paintGlyph(dc, left + (m_metrics.menuCheckWidth - item.bitmap->cx) / 2,
                   top + (height - h) / 2, *item.bitmap, disabled);
    }
    else if (item.state & MOTIF_ST_CHECKED)
    {
        if (item.radioCheck)
        {
            int32 cx = left + 10, cy = top + height / 2;
            for (int32 dy = -2; dy <= 2; dy++)
                for (int32 dx = -2; dx <= 2; dx++)
                    if ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) <= 2)
                        dc.setPixel(cx + dx, cy + dy, mark);
        }
        else
        {
            drawTick(dc, left + 5, top + (height - 9) / 2, mark);
        }
    }

    // The text, the accelerator (right aligned) and the cascade arrow
    cRasterRect text(left + m_metrics.menuCheckWidth, top, right - m_metrics.menuArrowWidth, bottom);
    paintLabel(dc, text, flags, item.text, item.textCount,
               RASTER_DT_VCENTER | RASTER_DT_SINGLELINE | RASTER_DT_END_ELLIPSIS);
    if (item.accelCount > 0)
    {
        cRasterRect accel(left + m_metrics.menuCheckWidth, top,
                          right - m_metrics.menuArrowWidth - 8, bottom);
        paintLabel(dc, accel, flags & MOTIF_ST_DISABLED, item.accel, item.accelCount,
                   RASTER_DT_RIGHT | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE | RASTER_DT_NOPREFIX);
    }
    if (item.subMenu)
    {
        cRasterRect arrow(right - m_metrics.menuArrowWidth, top, right, bottom);
        drawMenuArrow(*this, dc, arrow, MOTIF_ARROW_RIGHT, disabled, ink);
    }
}
