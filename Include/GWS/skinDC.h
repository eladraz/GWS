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

#ifndef __TBA_STL_GWS_SKINDC_H
#define __TBA_STL_GWS_SKINDC_H

/*
 * skinDC.h
 *
 * cSkinDC: the small drawing context of the skin painters. It wraps a
 * Vision cRasterSurface (any pixel format, any orientation: a window back buffer, a memory
 * bitmap, a test image), so painters work on every surface and need no window system and no
 * cDC. It carries what a painter needs and nothing more: an origin offset, the pen (width and
 * style, the setLineWidth/setLineStyle of the GWS DC API), the text state (font) and colors
 * given as 0x00RRGGBB (converted with the surface's pixelFromRGB at each call, so they are
 * right for 1/4/8/16/24/32 bpp).
 *
 * All coordinates passed to the cSkinDC functions are logical: the origin offset is added,
 * then Vision clips against the surface bounds and the clip list. Right and bottom edges of
 * rectangles are exclusive (Win32 RECT convention). Nothing throws on coordinates.
 *
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "xStl/data/utf16.h"
#include "Vision/raster/rasterTypes.h"
#include "Vision/raster/rasterSurface.h"
#include "Vision/raster/rasterLine.h"
#include "Vision/font/fontInstance.h"
#include "Vision/font/fontText.h"

class cSkinDC
{
public:
    // Pen styles (the cosmetic subset of RASTER_PS_*: same values as the Win32 PS_*)
    enum eLineStyle
    {
        LINE_SOLID      = 0,
        LINE_DASH       = 1,    // 18 on, 6 off (Vision pattern)
        LINE_DOT        = 2,    // 3 on, 3 off
        LINE_DASHDOT    = 3,
        LINE_DASHDOTDOT = 4,
        LINE_NULL       = 5     // draws nothing
    };

    /*
     * Wrap a surface. The surface must outlive the DC. Defaults: origin (0,0), pen solid
     * width 1, foreground 0x000000, text color 0x000000, transparent text background, no
     * font (text calls draw nothing and measure 0).
     */
    explicit cSkinDC(cRasterSurface& surface);

    cRasterSurface& surface() { return m_surface; }
    const cRasterSurface& surface() const { return m_surface; }

    ////////////////////////////////////////////////////////////////////////
    // Origin and clip

    // Logical (0,0) is the surface pixel (x, y). Painters of one control pass rects relative
    // to the control and the caller sets the control origin here.
    void setOrigin(int32 x, int32 y) { m_originX = x; m_originY = y; }
    int32 getOriginX() const { return m_originX; }
    int32 getOriginY() const { return m_originY; }

    // Replace the surface clip by one logical rectangle (offset by the origin, cut to the
    // surface). clearClip() removes the clip. Painters never change the clip themselves.
    void setClipRect(const cRasterRect& logical);
    void clearClip();

    ////////////////////////////////////////////////////////////////////////
    // Colors, pen, font

    // A 0x00RRGGBB color as a pixel of the surface (surface().pixelFromRGB).
    pixelFormat pixelOf(uint32 rgb) const;

    // The color of line(), drawRect() and frame primitives.
    void setForegroundColor(uint32 rgb) { m_foreground = rgb; }
    uint32 getForegroundColor() const { return m_foreground; }

    /*
     * Pen width in pixels (>= 1; 0 is stored as 1) and style. Used by line() and
     * drawRect(): width 1 = cosmetic pen of rasterLineTo; width > 1 = geometric pen with flat
     * caps for line(), and for drawRect() the frame grows INSIDE the rectangle (PS_INSIDEFRAME,
     * width pixels on each side). A styled (dashed) pen draws on top of nothing (transparent
     * gaps). The painters themselves only call fillRect/hline/vline/setPixel and so are
     * independent of the pen.
     */
    void setLineWidth(uint32 width);
    uint32 getLineWidth() const { return m_lineWidth; }
    void setLineStyle(eLineStyle style) { m_lineStyle = style; }
    eLineStyle getLineStyle() const { return m_lineStyle; }

    // Font and text color. The font is shared (cSmartPtr), may be NULL.
    void setFont(const cSmartPtr<cRasterFont>& font) { m_text.font = font; }
    const cSmartPtr<cRasterFont>& getFont() const { return m_text.font; }
    void setTextColor(uint32 rgb) { m_textColor = rgb; }
    uint32 getTextColor() const { return m_textColor; }

    ////////////////////////////////////////////////////////////////////////
    // Primitives (ROP2 COPYPEN unless a parameter says otherwise)

    void fillRect(const cRasterRect& rect, uint32 rgb);
    // Horizontal run [x0, x1) at y, vertical run [y0, y1) at x, one pixel.
    void hline(int32 x0, int32 x1, int32 y, uint32 rgb);
    void vline(int32 x, int32 y0, int32 y1, uint32 rgb);
    void setPixel(int32 x, int32 y, uint32 rgb);
    // Invert the destination pixel (R2_NOT). Used by the XOR focus rectangle.
    void invertPixel(int32 x, int32 y);

    /*
     * Line from (x1,y1) to (x2,y2) with the pen and the foreground color, BOTH end pixels
     * included (unlike rasterLineTo, which excludes the last one: line() draws the end pixel
     * afterwards when the pen is cosmetic).
     */
    void line(int32 x1, int32 y1, int32 x2, int32 y2);

    // Frame of the rectangle with the pen (see setLineWidth), color = foreground color.
    void drawRect(const cRasterRect& rect);

    ////////////////////////////////////////////////////////////////////////
    // Text (transparent background, color = text color)

    /*
     * Draw 'count' UTF-16 units with the top-left of the text box at (x, y). Returns the
     * width drawn. No prefix processing (use drawText for '&').
     */
    int32 textOut(int32 x, int32 y, const char16* text, uint32 count);

    /*
     * DrawText into 'rect' (logical coordinates, updated by RASTER_DT_CALCRECT) with the
     * RASTER_DT_* flags of Vision; the DT_PREFIX underline of '&' comes from there. Returns
     * the text height in pixels (0 without font).
     */
    int32 drawText(const char16* text, uint32 count, cRasterRect& rect, uint32 flags);

    // Extent of the text (no prefix processing); both 0 without a font.
    void getTextExtent(const char16* text, uint32 count, int32& width, int32& height);

    // tmHeight of the font, 0 without a font.
    int32 getTextHeight() const;

private:
    cSkinDC(const cSkinDC&);
    cSkinDC& operator = (const cSkinDC&);

    cRasterSurface& m_surface;
    int32 m_originX;
    int32 m_originY;
    uint32 m_foreground;
    uint32 m_textColor;
    uint32 m_lineWidth;
    eLineStyle m_lineStyle;
    cRasterTextState m_text;
    cRasterLineState m_lineState;
};

#endif // __TBA_STL_GWS_SKINDC_H
