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
 * skinDC.cpp
 *
 * cSkinDC: the drawing context of the skin painters over a Vision surface.
 * Every primitive adds the origin, then calls the Vision raster engine (rasterLineTo for the
 * pen, rasterDrawText/rasterTextOut for text).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/skinDC.h"

cSkinDC::cSkinDC(cRasterSurface& surface) :
    m_surface(surface),
    m_originX(0),
    m_originY(0),
    m_foreground(0),
    m_textColor(0),
    m_lineWidth(1),
    m_lineStyle(LINE_SOLID),
    m_text(),
    m_lineState()
{
    m_text.bkMode = RASTER_TEXT_TRANSPARENT;
    m_lineState.setBackground(RASTER_TRANSPARENT, 0);
}

void cSkinDC::setClipRect(const cRasterRect& logical)
{
    cRasterRect rect = logical;
    rect.offset(m_originX, m_originY);
    m_surface.setClipRects(&rect, 1);
}

void cSkinDC::clearClip()
{
    m_surface.clearClip();
}

pixelFormat cSkinDC::pixelOf(uint32 rgb) const
{
    return m_surface.pixelFromRGB((channelFormat)((rgb >> 16) & 0xFF),
                                  (channelFormat)((rgb >> 8) & 0xFF),
                                  (channelFormat)(rgb & 0xFF));
}

void cSkinDC::setLineWidth(uint32 width)
{
    m_lineWidth = (width == 0) ? 1 : width;
}

void cSkinDC::fillRect(const cRasterRect& rect, uint32 rgb)
{
    cRasterRect r = rect;
    r.offset(m_originX, m_originY);
    m_surface.fillRect(r, pixelOf(rgb));
}

void cSkinDC::hline(int32 x0, int32 x1, int32 y, uint32 rgb)
{
    m_surface.hline(x0 + m_originX, x1 + m_originX, y + m_originY, pixelOf(rgb));
}

void cSkinDC::vline(int32 x, int32 y0, int32 y1, uint32 rgb)
{
    m_surface.vline(x + m_originX, y0 + m_originY, y1 + m_originY, pixelOf(rgb));
}

void cSkinDC::setPixel(int32 x, int32 y, uint32 rgb)
{
    m_surface.setPixel(x + m_originX, y + m_originY, pixelOf(rgb));
}

void cSkinDC::invertPixel(int32 x, int32 y)
{
    m_surface.setPixel(x + m_originX, y + m_originY, 0, RASTER_R2_NOT);
}

// The Vision pen of the current width and style (cosmetic for width 1, geometric flat-cap otherwise).
static cRasterPen makePen(uint32 width, uint32 style, pixelFormat pixel)
{
    cRasterPen pen;
    if (width <= 1)
    {
        pen = cRasterPen::makeCosmetic(style, pixel);
    }
    else
    {
        pen.style = style | RASTER_PS_GEOMETRIC | RASTER_PS_ENDCAP_FLAT;
        pen.width = width;
        pen.color = pixel;
    }
    return pen;
}

// Whether a cosmetic pattern is 'on' at step n from the start (the Vision patterns, period 24 or 6).
static bool patternOn(uint32 style, int32 n)
{
    int32 m = n % 24;
    switch (style)
    {
    case 1: return m < 18;                                  // DASH: 18 on, 6 off
    case 2: return (n % 6) < 3;                             // DOT: 3 on, 3 off
    case 3: return (m < 9) || ((m >= 15) && (m < 18));      // DASHDOT: 9 on, 6 off, 3 on, 6 off
    case 4: return (m < 9) || ((m >= 12) && (m < 15)) || ((m >= 18) && (m < 21)); // DASHDOTDOT
    default: return true;
    }
}

void cSkinDC::line(int32 x1, int32 y1, int32 x2, int32 y2)
{
    if (m_lineStyle == LINE_NULL)
        return;
    pixelFormat pixel = pixelOf(m_foreground);
    cRasterPen pen = makePen(m_lineWidth, (uint32)m_lineStyle, pixel);
    int32 sx = x1 + m_originX, sy = y1 + m_originY;
    int32 ex = x2 + m_originX, ey = y2 + m_originY;
    if ((sx == ex) && (sy == ey))
    {
        m_surface.setPixel(sx, sy, pixel);
        return;
    }
    m_lineState.moveTo(sx, sy);
    rasterLineTo(m_surface, m_lineState, pen, ex, ey);
    // rasterLineTo excludes the end pixel of a cosmetic pen: draw it too, when the pattern is on
    // at its distance from the start (both ends included, the dash pattern counts the last step)
    if (m_lineWidth <= 1)
    {
        int32 dx = (ex > sx) ? (ex - sx) : (sx - ex);
        int32 dy = (ey > sy) ? (ey - sy) : (sy - ey);
        int32 steps = (dx > dy) ? dx : dy;
        if (patternOn(m_lineStyle, steps))
            m_surface.setPixel(ex, ey, pixel);
    }
}

void cSkinDC::drawRect(const cRasterRect& rect)
{
    if (rect.isEmpty() || (m_lineStyle == LINE_NULL))
        return;
    pixelFormat pixel = pixelOf(m_foreground);
    if (m_lineStyle == LINE_SOLID)
    {
        // PS_INSIDEFRAME: ring i (0 = outermost) of m_lineWidth rings, stops when the rect is used up
        for (int32 i = 0; i < (int32)m_lineWidth; i++)
        {
            int32 l = rect.left + i, t = rect.top + i;
            int32 r = rect.right - i, b = rect.bottom - i;
            if ((r <= l) || (b <= t))
                break;
            m_surface.hline(l + m_originX, r + m_originX, t + m_originY, pixel);
            m_surface.hline(l + m_originX, r + m_originX, b - 1 + m_originY, pixel);
            if (b - 1 > t + 1)
            {
                m_surface.vline(l + m_originX, t + 1 + m_originY, b - 1 + m_originY, pixel);
                m_surface.vline(r - 1 + m_originX, t + 1 + m_originY, b - 1 + m_originY, pixel);
            }
        }
        return;
    }
    // Styled pen: the closed outline through rasterPolyline
    cRasterPoint pts[5];
    pts[0] = cRasterPoint(rect.left + m_originX, rect.top + m_originY);
    pts[1] = cRasterPoint(rect.right - 1 + m_originX, rect.top + m_originY);
    pts[2] = cRasterPoint(rect.right - 1 + m_originX, rect.bottom - 1 + m_originY);
    pts[3] = cRasterPoint(rect.left + m_originX, rect.bottom - 1 + m_originY);
    pts[4] = pts[0];
    cRasterPen pen = makePen(m_lineWidth, (uint32)m_lineStyle, pixel);
    if (m_lineWidth > 1)
        pen.style |= RASTER_PS_INSIDEFRAME;
    rasterPolyline(m_surface, m_lineState, pen, pts, 5);
}

int32 cSkinDC::textOut(int32 x, int32 y, const char16* text, uint32 count)
{
    if (m_text.font.getPointer() == NULL)
        return 0;
    m_text.textPixel = pixelOf(m_textColor);
    int32 width = 0, height = 0;
    rasterGetTextExtent(m_text, text, count, width, height);
    rasterTextOut(m_surface, m_text, x + m_originX, y + m_originY, text, count);
    return width;
}

int32 cSkinDC::drawText(const char16* text, uint32 count, cRasterRect& rect, uint32 flags)
{
    if (m_text.font.getPointer() == NULL)
        return 0;
    m_text.textPixel = pixelOf(m_textColor);
    cRasterRect r = rect;
    r.offset(m_originX, m_originY);
    int32 height = rasterDrawText(m_surface, m_text, text, count, r, flags);
    r.offset(-m_originX, -m_originY);
    rect = r;
    return height;
}

void cSkinDC::getTextExtent(const char16* text, uint32 count, int32& width, int32& height)
{
    width = 0;
    height = 0;
    rasterGetTextExtent(m_text, text, count, width, height);
}

int32 cSkinDC::getTextHeight() const
{
    if (m_text.font.getPointer() == NULL)
        return 0;
    return m_text.font->getMetrics().tmHeight;
}
