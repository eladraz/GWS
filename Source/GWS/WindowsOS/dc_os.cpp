/*
 * Copyright (c) 2000-2007, Elad Raz. All rights reserved.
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
 * dc_os.cpp
 *
 * Windows OS implementation of the DC functions.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include <windows.h>
#include <windef.h>

#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "xStl/data/array.h"
#include "GWS/gwsdef.h"
#include "GWS/package.h"
#include "GWS/display.h"
#include "GWS/font.h"
#include "GWS/rect.h"
#include "GWS/pixmap.h"
#include "GWS/dcOs.h"
#include "GWS/color.h"
#include "GWS/WindowsOS/h_wnd.h"
#include "GWS/WindowsOS/h_dc.h"
#include "GWS/WindowsOS/shapes.h"

// Private function for windows DC-OS.
static HFONT loadFont(const cFont& font)
{
    HFONT hfnt = CreateFont(font.tmHeight, 0, 0, 0,
                            (font.tmBold) ? FW_BOLD : FW_NORMAL,
                            font.tmItalic, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                            CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, // ANTIALIASED_QUALITY,
                            FF_DONTCARE,
                            font.tmFontName.getBuffer());
    return hfnt;
}

H_DC cDcOs::getDC(const cDisplay& display,
                  H_WND window)
{
    H_DC ret = GetDC(window);

    // Check the return type.
    CHECK_MSG(ret != NULL, "Cannot create device context for a window");

    return ret;
}

void cDcOs::release(const cDisplay& display,
                    H_WND window,
                    H_DC dc)
{
    // The font of setFont is still selected into the device context, the
    // device context is about to be released so replace it with the stock
    // font and free the font which was created for this device context.
    HGDIOBJ stockFont = GetStockObject(SYSTEM_FONT);
    HGDIOBJ oldFont = SelectObject(dc, stockFont);
    if ((oldFont != NULL) && (oldFont != stockFont))
    {
        DeleteObject(oldFont);
    }

    ReleaseDC(window, dc);
}

void cDcOs::fillRect(const cDisplay& display,
                     H_WND window,
                     H_DC dc,
                     gint x1, gint y1,
                     gint x2, gint y2)
{
    RECT rect = {x1, y1, x2, y2};

    HBRUSH hbr = CreateSolidBrush(GetTextColor(dc));
    FillRect(dc, &rect, hbr);
    DeleteObject(hbr);
}

void cDcOs::drawRect(const cDisplay& display,
                     H_WND window,
                     H_DC dc,
                     gint x1, gint y1,
                     gint x2, gint y2)
{
    RECT rect = {x1, y1, x2, y2};

    HBRUSH hbr = CreateSolidBrush(GetTextColor(dc));
    FrameRect(dc, &rect, hbr);
    DeleteObject(hbr);
}

void cDcOs::line(const cDisplay& display,
                 H_WND window,
                 H_DC dc,
                 gint x1, gint y1,
                 gint x2, gint y2)
{
    // Setup the line attributes
    HPEN pen = CreatePen(PS_SOLID, 1, GetTextColor(dc));
    HGDIOBJ oldPen = SelectObject(dc, pen);

    // Draw the line
    MoveToEx(dc, x1, y1, NULL);
    LineTo(dc, x2, y2);

    // Select the old object back, and free the pen which is no longer used
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

void cDcOs::textOut(const cDisplay& display,
                    H_WND window,
                    H_DC dc,
                    gint x,
                    gint y,
                    const character* message,
                    uint len)
{
    SetBkMode(dc, OPAQUE);
    RECT wndRect;
    GetClientRect(window, &wndRect);
    RECT rect = {x, y, wndRect.right, wndRect.bottom};
    SIZE size;
    GetTextExtentPoint(dc, message, len, &size);

    if (y >= -size.cy)
        DrawText(dc, message, len, &rect, DT_LEFT | DT_TOP | DT_NOPREFIX | DT_NOCLIP);
}

void cDcOs::transTextOut(const cDisplay& display,
                         H_WND window,
                         H_DC dc,
                         gint x, gint y,
                         const character* message,
                         uint len)
{
    SetBkMode(dc, TRANSPARENT);
    RECT wndRect;
    GetClientRect(window, &wndRect);
    RECT rect = {x, y, wndRect.right, wndRect.bottom};
    SIZE size;
    GetTextExtentPoint(dc, message, len, &size);

    if (y >= -size.cy)
        DrawText(dc, message, len, &rect, DT_LEFT | DT_TOP | DT_NOPREFIX | DT_NOCLIP);
}

void cDcOs::drawShape(const cDisplay& display,
                      H_WND window,
                      H_DC dc,
                      const cShapeDC& shape,
                      gint  origX,
                      gint  origY)
{
    // Test for downcast
    ASSERT(shape.m_context->getType() == PACKAGE_SHAPE_WIN32_SIMPLEPOLYGON);

    // Get the list of vertices
    const cWindowsSimplePolygon* context =
        static_cast<const cWindowsSimplePolygon*>(shape.m_context.getPointer());

    // Setup color
    HBRUSH brush = CreateSolidBrush(GetTextColor(dc));
    HPEN pen = CreatePen(PS_SOLID, 1, GetTextColor(dc));
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);

    // Copy the vertices and move them to the origin. The shape itself is
    // shared, so it must not be modified.
    uint len = context->m_polygonPoints.getSize();
    const POINT* src = context->m_polygonPoints.getBuffer();
    cArray<POINT> points;
    points.changeSize(len);
    POINT* buf = points.getBuffer();
    for (uint i = 0; i < len; i++)
    {
        buf[i].x = src[i].x - origX;
        buf[i].y = src[i].y - origY;
    }

    switch (shape.m_shape)
    {
    case cShapeDC::SimplePolygon:
        Polyline(dc, buf, static_cast<int>(len));
        break;
    case cShapeDC::FilledPolygon:
        Polygon(dc, buf, static_cast<int>(len));
        break;
    default:
        // Not ready yet!
        ASSERT(false);
    }

    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void cDcOs::setForegroundColor(const cDisplay& display,
                               H_WND window,
                               H_DC dc,
                               const cColor& color)
{
    SetTextColor(dc, color.m_color);
}

void cDcOs::setBackgroundColor(const cDisplay& display,
                               H_WND window,
                               H_DC dc,
                               const cColor& color)
{
    SetBkColor(dc, color.m_color);
}

guint cDcOs::getTextWidth(const cDisplay&  display,
                          H_WND            window,
                          H_DC             dc,
                          const character* text,
                          uint             length,
                          const cFont&     font)
{
    SIZE size;

    HFONT hfnt = loadFont(font);
    HGDIOBJ old = SelectObject(dc, hfnt);
    GetTextExtentPoint(dc, text, length, &size);
    SelectObject(dc, old);
    DeleteObject(hfnt);

    return static_cast<guint>(size.cx);
}

guint cDcOs::getTextHeight(const cDisplay&  display,
                           H_WND            window,
                           H_DC             dc,
                           const character* text,
                           uint             length,
                           const cFont&     font)
{
    SIZE size;

    HFONT hfnt = loadFont(font);
    HGDIOBJ old = SelectObject(dc, hfnt);
    GetTextExtentPoint(dc, text, length, &size);
    SelectObject(dc, old);
    DeleteObject(hfnt);

    return static_cast<guint>(size.cy);
}

guint cDcOs::getTextAscent(const cDisplay& display,
                           H_WND           window,
                           H_DC            dc,
                           const cFont&    font)
{
    TEXTMETRIC textMetric;

    HFONT hfnt = loadFont(font);
    HGDIOBJ old = SelectObject(dc, hfnt);
    GetTextMetrics(dc, &textMetric);
    SelectObject(dc, old);
    DeleteObject(hfnt);

    return static_cast<guint>(textMetric.tmAscent);
}

guint cDcOs::getTextDescent(const cDisplay& display,
                            H_WND           window,
                            H_DC            dc,
                            const cFont&    font)
{
    TEXTMETRIC textMetric;

    HFONT hfnt = loadFont(font);
    HGDIOBJ old = SelectObject(dc, hfnt);
    GetTextMetrics(dc, &textMetric);
    SelectObject(dc, old);
    DeleteObject(hfnt);

    return static_cast<guint>(textMetric.tmDescent);
}

void cDcOs::draw(const cDisplay& display,
                 H_WND window,
                 H_DC dc,
                 gint x,
                 gint y,
                 cPixmap& id)
{
    SetDIBitsToDevice(dc, x, y,
                      id.m_id->info->bmiHeader.biWidth,
                      id.m_id->info->bmiHeader.biHeight,
                      0, 0,
                      // first scan line in array, number of scan lines
                      0, id.m_id->info->bmiHeader.biHeight,
                      id.m_id->biBits.getBuffer(),
                      id.m_id->info,
                      DIB_RGB_COLORS);
}

void cDcOs::draw(const cDisplay& display,
                 H_WND window,
                 H_DC dc,
                 const cRect& region,
                 cPixmap& id)
{
    StretchDIBits(dc,
                  // Destination region
                  region.getUpperLeftX(), region.getUpperLeftY(),
                  region.getWidth(), region.getHeight(),
                  // Source region
                  0, 0,
                  id.m_id->info->bmiHeader.biWidth,
                  id.m_id->info->bmiHeader.biHeight,
                  id.m_id->biBits.getBuffer(),
                  id.m_id->info,
                  DIB_RGB_COLORS,
                  SRCCOPY);
}

void cDcOs::setFont(const cDisplay& display,
                    H_WND window,
                    H_DC dc,
                    const cFont& font)
{
    HFONT hfnt = loadFont(font);

    CHECK_MSG(hfnt != NULL, "WdcOS: Cannot load new font");

    // Free the previous font, the stock font is never freed
    HGDIOBJ stockFont = GetStockObject(SYSTEM_FONT);
    HGDIOBJ oldFont = SelectObject(dc, hfnt);
    if ((oldFont != NULL) && (oldFont != stockFont))
    {
        DeleteObject(oldFont);
    }
}
