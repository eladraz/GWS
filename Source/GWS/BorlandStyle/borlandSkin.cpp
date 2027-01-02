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
 * borlandSkin.cpp
 *
 * Borland-style controls and raster painter, contributed by F9.
 * Author: F9 contributors
 */
#include "GWS/gwsPrecompiled.h"
#include "GWS/BorlandStyle/borlandSkin.h"

namespace {
cColor legacyColor(uint32 rgb)
{
    return cColor((channelFormat)((rgb >> 16) & 255), (channelFormat)((rgb >> 8) & 255),
                  (channelFormat)(rgb & 255));
}

void label(cSkinDC& dc, const cRasterRect& rect, const char16* text, uint32 count, uint32 rgb,
           uint32 flags)
{
    if (!text || !count || rect.isEmpty())
        return;
    uint32 previous = dc.getTextColor();
    dc.setTextColor(rgb);
    cRasterRect area = rect;
    dc.drawText(text, count, area, flags);
    dc.setTextColor(previous);
}
cRasterRect clipped(cSkinDC& dc, const cRasterRect& rect)
{
    cRasterRect bounds = dc.surface().getClipBounds();
    bounds.left -= dc.getOriginX();
    bounds.right -= dc.getOriginX();
    bounds.top -= dc.getOriginY();
    bounds.bottom -= dc.getOriginY();
    cRasterRect result(rect.left > bounds.left ? rect.left : bounds.left,
                       rect.top > bounds.top ? rect.top : bounds.top,
                       rect.right < bounds.right ? rect.right : bounds.right,
                       rect.bottom < bounds.bottom ? rect.bottom : bounds.bottom);
    return result;
}
void arrow(cSkinDC& dc, const cRasterRect& rect, eMotifArrow direction, uint32 ink)
{
    if (rect.isEmpty())
        return;
    int32 side = rect.width() < rect.height() ? rect.width() : rect.height();
    if (side > 7)
        side = 7;
    if (side % 2 == 0)
        --side;
    if (side < 1)
        return;
    int32 left = rect.left + (rect.width() - side) / 2;
    int32 top = rect.top + (rect.height() - side) / 2;
    int32 mid = side / 2;
    for (int32 y = 0; y < side; ++y)
        for (int32 x = 0; x < side; ++x)
        {
            bool mark =
                direction == MOTIF_ARROW_UP     ? y >= (x > mid ? x - mid : mid - x)
                : direction == MOTIF_ARROW_DOWN ? side - 1 - y >= (x > mid ? x - mid : mid - x)
                : direction == MOTIF_ARROW_LEFT ? x >= (y > mid ? y - mid : mid - y)
                                                : side - 1 - x >= (y > mid ? y - mid : mid - y);
            if (mark)
                dc.setPixel(left + x, top + y, ink);
        }
}
void captionPart(cSkinDC& dc, const cRasterRect& rect, eMotifCaptionPart part, bool disabled,
                 bool pressed)
{
    if (rect.isEmpty())
        return;
    dc.fillRect(rect, cBorlandPainter::color(pressed && !disabled ? 2 : 7));
    uint32 ink = cBorlandPainter::color(disabled ? 8 : 0);
    int32 w = rect.width(), h = rect.height();
    int32 left = rect.left + w / 4, right = rect.right - w / 4;
    int32 top = rect.top + h / 4, bottom = rect.bottom - h / 4;
    if (right <= left || bottom <= top)
        return;
    if (part == MOTIF_CAP_CLOSE)
    {
        int32 n = right - left < bottom - top ? right - left : bottom - top;
        for (int32 i = 0; i < n; ++i)
        {
            dc.setPixel(left + i, top + i, ink);
            dc.setPixel(right - i - 1, top + i, ink);
        }
    }
    else if (part == MOTIF_CAP_MINIMIZE)
        dc.hline(left, right, bottom - 1, ink);
    else if (part == MOTIF_CAP_MAXIMIZE)
    {
        dc.hline(left, right, top, ink);
        dc.hline(left, right, bottom - 1, ink);
        dc.vline(left, top, bottom, ink);
        dc.vline(right - 1, top, bottom, ink);
    }
    else
        dc.fillRect(cRasterRect(left, top, right, bottom), ink);
}
} // namespace

uint32 cBorlandPainter::color(uint index)
{
    static const uint32 colors[] = {0x000000, 0x0000af, 0x00a800, 0x00a8af, 0xaf0000, 0xaf00af,
                                    0xaf5700, 0xafa8af, 0x505750, 0x5057ff, 0x50ff50, 0x50ffff,
                                    0xff5750, 0xff57ff, 0xffff50, 0xffffff};
    return colors[index & 15];
}

cBorlandPainter::cBorlandPainter()
{
    borlandSkinDefaults(palette(), metrics());
}

void borlandSkinDefaults(cMotifPalette& palette, cMotifMetrics& metrics)
{
    palette = cMotifPalette();
    metrics = cMotifMetrics();
    // Each GWS system color comes from the same 16-entry desktop palette.
    static const uint8 indices[] = {
        3, 1, 1, 7, 7, 1, 15, 0, 15, 15, 15, 7, 1, 2, 15, 2,
        0, 8, 0, 0, 15, 0, 7, 0, 7, 0, 14, 1, 7, 2, 7};
    static_assert(sizeof(indices) == MOTIF_SYSCOLOR_COUNT, "Missing Borland system color");
    uint32 table[MOTIF_SYSCOLOR_COUNT];
    for (uint i = 0; i < MOTIF_SYSCOLOR_COUNT; ++i)
        table[i] = cBorlandPainter::color(indices[i]);
    palette.setTable(table, MOTIF_SYSCOLOR_COUNT);
    metrics.captionHeight = 16;
    metrics.menuBarHeight = 16;
    metrics.menuItemHeight = 16;
    metrics.statusPaneHeight = 16;
    metrics.scrollWidth = 9;
    metrics.scrollArrow = 16;
    metrics.thinShadow = 1;
    metrics.shadowThickness = 1;
}

void cBorlandPainter::paintDesktop(cSkinDC& dc, const cRasterRect& rect) const
{
    dc.fillRect(rect, color(7));
    cRasterRect visible = clipped(dc, rect);
    for (int32 y = visible.top; y < visible.bottom; ++y)
        for (int32 x = visible.left; x < visible.right; ++x)
            if (((x + y) & 1) == 0)
                dc.setPixel(x, y, color(1));
}
void cBorlandPainter::paintDialogFace(cSkinDC& dc, const cRasterRect& rect) const
{
    dc.fillRect(rect, color(7));
}
void cBorlandPainter::paintEditFace(cSkinDC& dc, const cRasterRect& rect) const
{
    dc.fillRect(rect, color(1));
}
void cBorlandPainter::paintListFace(cSkinDC& dc, const cRasterRect& rect, bool selected) const
{
    dc.fillRect(rect, color(selected ? 2 : 3));
}
void cBorlandPainter::paintBevel(cSkinDC& dc, const cRasterRect& rect, int32 width,
                                   bool raised) const
{
    for (int32 i = 0; i < width && rect.left + i < rect.right - i && rect.top + i < rect.bottom - i;
         ++i)
    {
        uint32 first = color(raised ? 15 : 0), second = color(raised ? 0 : 15);
        dc.hline(rect.left + i, rect.right - i, rect.top + i, first);
        dc.vline(rect.left + i, rect.top + i, rect.bottom - i, first);
        dc.hline(rect.left + i, rect.right - i, rect.bottom - i - 1, second);
        dc.vline(rect.right - i - 1, rect.top + i, rect.bottom - i, second);
    }
}
cRasterRect cBorlandPainter::paintFrame3D(cSkinDC& dc, const cRasterRect& rect, eMotifFrame style,
                                            int32 width, bool fillInside) const
{
    if (rect.isEmpty())
        return rect;
    if (width < 0)
        width = 0;
    int32 maxWidth = rect.width() < rect.height() ? rect.width() / 2 : rect.height() / 2;
    if (width > maxWidth)
        width = maxWidth;
    cRasterRect inner(rect.left + width, rect.top + width, rect.right - width, rect.bottom - width);
    if (fillInside)
        dc.fillRect(inner, color(7));
    if (style == MOTIF_FRAME_BLACK)
    {
        for (int32 i = 0; i < width; ++i)
        {
            dc.hline(rect.left + i, rect.right - i, rect.top + i, color(0));
            dc.hline(rect.left + i, rect.right - i, rect.bottom - i - 1, color(0));
            dc.vline(rect.left + i, rect.top + i, rect.bottom - i, color(0));
            dc.vline(rect.right - i - 1, rect.top + i, rect.bottom - i, color(0));
        }
    }
    else
        paintBevel(dc, rect, width, style != MOTIF_FRAME_SUNKEN && style != MOTIF_FRAME_ETCHED_IN);
    return inner;
}
void cBorlandPainter::paintPushButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                        const char16* text, uint32 count) const
{
    dc.fillRect(rect, color((state & MOTIF_ST_DISABLED) ? 7 : (state & MOTIF_ST_PRESSED) ? 10 : 2));
    if ((state & (MOTIF_ST_FOCUSED | MOTIF_ST_DEFAULT)) && !rect.isEmpty())
    {
        uint32 ink = color((state & MOTIF_ST_FOCUSED) ? 14 : 15);
        dc.hline(rect.left, rect.right, rect.top, ink);
        dc.hline(rect.left, rect.right, rect.bottom - 1, ink);
        dc.vline(rect.left, rect.top, rect.bottom, ink);
        dc.vline(rect.right - 1, rect.top, rect.bottom, ink);
    }
    label(dc, rect, text, count, color((state & MOTIF_ST_DISABLED) ? 8 : 0),
          RASTER_DT_CENTER | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE);
}
void cBorlandPainter::paintCheck(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                   const char16* text, uint32 count) const
{
    if (rect.isEmpty())
        return;
    int32 side = rect.width() < rect.height() ? rect.width() : rect.height();
    if (side > 13)
        side = 13;
    int32 x = (state & MOTIF_ST_LEFTTEXT) ? rect.right - side : rect.left;
    int32 y = rect.top + (rect.height() - side) / 2;
    cRasterRect mark(x, y, x + side, y + side);
    dc.fillRect(mark, color(7));
    paintBevel(dc, mark, 1, false);
    uint32 ink = color((state & MOTIF_ST_DISABLED) ? 8 : 0);
    if ((state & (MOTIF_ST_CHECKED | MOTIF_ST_INDETERMINATE)) && side > 2)
    {
        if (state & MOTIF_ST_INDETERMINATE)
            dc.hline(x + 1, x + side - 1, y + side / 2, ink);
        else
            for (int32 i = 1; i < side - 1; ++i)
            {
                dc.setPixel(x + i, y + i, ink);
                dc.setPixel(x + side - i - 1, y + i, ink);
            }
    }
    cRasterRect area = rect;
    if (state & MOTIF_ST_LEFTTEXT)
        area.right = x;
    else
        area.left = x + side;
    label(dc, area, text, count, ink, RASTER_DT_LEFT | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE);
}
void cBorlandPainter::paintRadio(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                   const char16* text, uint32 count) const
{
    if (rect.isEmpty())
        return;
    int32 side = rect.width() < rect.height() ? rect.width() : rect.height();
    if (side > 13)
        side = 13;
    int32 x = (state & MOTIF_ST_LEFTTEXT) ? rect.right - side : rect.left;
    int32 y = rect.top + (rect.height() - side) / 2;
    int32 mid = side / 2;
    uint32 ink = color((state & MOTIF_ST_DISABLED) ? 8 : 0);
    for (int32 dy = 0; dy < side; ++dy)
        for (int32 dx = 0; dx < side; ++dx)
        {
            int32 distance = (dx > mid ? dx - mid : mid - dx) + (dy > mid ? dy - mid : mid - dy);
            if (distance == mid || ((state & MOTIF_ST_CHECKED) && distance <= mid / 2))
                dc.setPixel(x + dx, y + dy, ink);
        }
    cRasterRect area = rect;
    if (state & MOTIF_ST_LEFTTEXT)
        area.right = x;
    else
        area.left = x + side;
    label(dc, area, text, count, ink, RASTER_DT_LEFT | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE);
}
void cBorlandPainter::paintScrollBar(cSkinDC& dc, const cRasterRect& rect,
                                       const cMotifScrollInfo& info) const
{
    if (rect.isEmpty())
        return;
    cMotifScrollLayout layout;
    layoutScrollBar(rect, info, layout);
    dc.fillRect(rect, color(3));
    dc.fillRect(layout.thumb, color(info.pressed == MOTIF_SB_THUMB ? 10 : 2));
    dc.fillRect(layout.lineLo, color(7));
    dc.fillRect(layout.lineHi, color(7));
    arrow(dc, layout.lineLo, info.vertical ? MOTIF_ARROW_UP : MOTIF_ARROW_LEFT,
          color(info.disabled || info.disableLo ? 8 : 0));
    arrow(dc, layout.lineHi, info.vertical ? MOTIF_ARROW_DOWN : MOTIF_ARROW_RIGHT,
          color(info.disabled || info.disableHi ? 8 : 0));
}
void cBorlandPainter::paintMenuBar(cSkinDC& dc, const cRasterRect& rect) const
{
    dc.fillRect(rect, color(7));
}
void cBorlandPainter::paintMenuPopup(cSkinDC& dc, const cRasterRect& rect) const
{
    dc.fillRect(rect, color(7));
    paintBevel(dc, rect, 1, true);
}
void cBorlandPainter::paintMenuItem(cSkinDC& dc, const cRasterRect& rect,
                                      const cMotifMenuItem& item) const
{
    bool selected = (item.state & (MOTIF_ST_HOT | MOTIF_ST_SELECTED)) != 0;
    dc.fillRect(rect, color(selected ? 2 : 7));
    uint32 ink = color((item.state & MOTIF_ST_DISABLED) ? 8 : selected ? 15 : 0);
    if (rect.isEmpty())
        return;
    int32 left = rect.left + (rect.width() > 4 ? 2 : 0);
    int32 right = rect.right;
    if (!item.inBar && (item.state & MOTIF_ST_CHECKED) && rect.width() >= 5 && rect.height() >= 5)
    {
        int32 cy = rect.top + rect.height() / 2;
        dc.setPixel(rect.left + 1, cy, ink);
        dc.setPixel(rect.left + 2, cy + (cy + 1 < rect.bottom ? 1 : 0), ink);
        dc.setPixel(rect.left + 3, cy, ink);
        left = rect.left + 5;
    }
    if (!item.inBar && item.subMenu && rect.width() >= 7)
    {
        cRasterRect arrowArea(rect.right - 7, rect.top, rect.right, rect.bottom);
        arrow(dc, arrowArea, MOTIF_ARROW_RIGHT, ink);
        right -= 7;
    }
    if (item.accel && item.accelCount && right > left)
    {
        int32 width = 0, height = 0;
        dc.getTextExtent(item.accel, item.accelCount, width, height);
        if (width > right - left)
            width = right - left;
        cRasterRect accel(right - width, rect.top, right, rect.bottom);
        label(dc, accel, item.accel, item.accelCount, ink,
              RASTER_DT_RIGHT | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE);
        right -= width;
    }
    cRasterRect area(left, rect.top, right, rect.bottom);
    const char16* text = item.text;
    uint32 count = item.textCount;
    cArray<char16> stripped;
    if (text && (item.state & MOTIF_ST_HIDEPREFIX))
    {
        for (uint32 i = 0; i < count; ++i)
        {
            if (text[i] == '&' && i + 1 < count)
            {
                if (text[i + 1] == '&')
                    stripped.append(text[++i]);
            }
            else
                stripped.append(text[i]);
        }
        text = stripped.getBuffer();
        count = stripped.getSize();
    }
    label(dc, area, text, count, ink,
          RASTER_DT_LEFT | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE |
              ((item.state & MOTIF_ST_HIDEPREFIX) ? RASTER_DT_NOPREFIX : 0));
}
void cBorlandPainter::paintStatusPane(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                        const char16* text, uint32 count) const
{
    dc.fillRect(rect, color(7));
    label(dc, rect, text, count, color((state & MOTIF_ST_DISABLED) ? 8 : 0),
          RASTER_DT_LEFT | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE);
}
void cBorlandPainter::paintCaption(cSkinDC& dc, const cRasterRect& rect,
                                     const cMotifCaption& info) const
{
    dc.fillRect(rect, color(info.active ? 1 : 7));
    cMotifCaptionLayout layout;
    layoutCaption(rect, info, layout);
    // GWS caption layout keeps fixed button metrics even for tiny rectangles.
    // Restrict every part to the caller's rectangle before painting.
    layout.title.intersect(rect);
    layout.sysMenu.intersect(rect);
    layout.minimize.intersect(rect);
    layout.maximize.intersect(rect);
    layout.close.intersect(rect);
    label(dc, layout.title, info.title, info.titleCount, color(info.active ? 15 : 0),
          RASTER_DT_CENTER | RASTER_DT_VCENTER | RASTER_DT_SINGLELINE | RASTER_DT_NOPREFIX);
    captionPart(dc, layout.sysMenu, MOTIF_CAP_SYSMENU, false, info.pressed == MOTIF_CAP_SYSMENU);
    captionPart(dc, layout.minimize, MOTIF_CAP_MINIMIZE, info.disabledMinimize,
                info.pressed == MOTIF_CAP_MINIMIZE);
    captionPart(dc, layout.maximize, MOTIF_CAP_MAXIMIZE, info.disabledMaximize,
                info.pressed == MOTIF_CAP_MAXIMIZE);
    captionPart(dc, layout.close, MOTIF_CAP_CLOSE, info.disabledClose,
                info.pressed == MOTIF_CAP_CLOSE);
}

cBorlandSkin::cBorlandSkin()
{
    // Legacy GWS controls read cSkin colors directly. Raster clients use getPainter().
    m_colorButtonFace = legacyColor(cBorlandPainter::color(2));
    m_colorButtonText = legacyColor(cBorlandPainter::color(0));
    m_colorButtonShadow = legacyColor(cBorlandPainter::color(0));
    m_colorScrollBackground = legacyColor(cBorlandPainter::color(3));
    m_colorCaret = legacyColor(cBorlandPainter::color(15));
    m_colorEditText = legacyColor(cBorlandPainter::color(15));
    m_colorEditBackground = legacyColor(cBorlandPainter::color(1));
    m_colorEditSelectionBackground = legacyColor(cBorlandPainter::color(2));
    m_colorEditSelectionForeground = legacyColor(cBorlandPainter::color(15));
    m_colorListboxBackground = legacyColor(cBorlandPainter::color(3));
    m_colorListboxText = legacyColor(cBorlandPainter::color(0));
    m_colorListboxSelectedText = legacyColor(cBorlandPainter::color(15));
    m_colorListboxSelectedBackground = legacyColor(cBorlandPainter::color(2));
    m_colorListboxSelectedFocus = legacyColor(cBorlandPainter::color(15));
    m_colorListboxFocus = legacyColor(cBorlandPainter::color(15));
    m_colorWindowBackground = legacyColor(cBorlandPainter::color(1));
    m_colorWindowText = legacyColor(cBorlandPainter::color(15));
    m_colorWindowInactiveCaption = legacyColor(cBorlandPainter::color(7));
    m_colorWindowActiveCaption = legacyColor(cBorlandPainter::color(1));
}
