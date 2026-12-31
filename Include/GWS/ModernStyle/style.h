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

#ifndef GWS_MODERNSTYLE_STYLE_H
#define GWS_MODERNSTYLE_STYLE_H

/**
 * @file style.h
 * @brief ModernStyle colors, measurements and drawing primitives.
 * @author Elad Raz <e@eladraz.com>
 */
#include "GWS/dc.h"

/** @brief Palette shared by native controls and lightweight, owner-drawn controls. */
class cModernStyle
{
public:
    /**
     * @brief Build a palette without changing the application style.
     * @param dark Use light lettering on dark surfaces.
     * @param dpi Logical display density, clamped to 72 through 384.
     */
    explicit cModernStyle(bool dark = false, uint dpi = 96) :
        background(dark ? cColor(21,25,33) : cColor(232,237,246)),
        surface(dark ? cColor(34,40,51) : cColor(255,255,255)),
        hover(dark ? cColor(48,57,73) : cColor(240,244,250)),
        pressed(dark ? cColor(65,80,103) : cColor(211,226,248)),
        border(dark ? cColor(67,78,96) : cColor(211,220,232)),
        text(dark ? cColor(240,244,251) : cColor(34,45,63)),
        muted(dark ? cColor(184,197,217) : cColor(81,98,122)),
        accent(dark ? cColor(136,185,255) : cColor(29,92,198)),
        onAccent(dark ? cColor(12,30,60) : cColor(255,255,255)),
        selection(dark ? cColor(44,71,112) : cColor(220,234,255)),
        disabled(dark ? cColor(125,139,159) : cColor(150,162,180)),
        m_dpi(dpi < 72 ? 72 : dpi > 384 ? 384 : dpi), m_dark(dark) {}

    /** @return True when artwork should use its dark variant. */
    bool isDark() const { return m_dark; }

    /** @return Application palette, valid for the life of the UI thread. */
    static const cModernStyle& current() { return instance(); }

    /**
     * @brief Choose the application palette on the UI thread before creating controls.
     * @param dark Select dark surfaces.
     * @param dpi Logical display density. Use 96 for unscaled window coordinates.
     */
    static void configure(bool dark, uint dpi = 96) { instance() = cModernStyle(dark, dpi); }

    /** @return Logical units converted to the nearest whole pixel. */
    gint px(gint units) const { return (units * m_dpi + (units < 0 ? -48 : 48)) / 96; }

    /** @return A UI font with the requested logical height and weight. */
    cFont font(gint size = 14, bool bold = false) const
    {
        return cFont(px(size), bold, false, XSTL_STRING("Arial"));
    }

    /**
     * @brief Fill a rectangle in device pixels, excluding its right and bottom edges.
     * @param dc Borrowed paint context. Leaves the fill color selected.
     * @param left First column.
     * @param top First row.
     * @param right Column following the last column.
     * @param bottom Row following the last row.
     * @param radius Corner radius, limited to half the shorter side.
     * @param color Interior color.
     */
    void rounded(cDC& dc, gint left, gint top, gint right, gint bottom,
                 gint radius, cColor color) const
    {
        if (right <= left || bottom <= top) return;
        if (radius < 0) radius = 0;
        if (radius > (right - left) / 2) radius = (right - left) / 2;
        if (radius > (bottom - top) / 2) radius = (bottom - top) / 2;
        dc.setForegroundColor(color);
        if (top + radius < bottom - radius)
            dc.fillRect(left, top + radius, right, bottom - radius);
        gint inset = radius;
        for (gint row = 0; row < radius; ++row)
        {
            const gint dy = radius - row - 1;
            while (inset && (radius - inset + 1) * (radius - inset + 1) + dy * dy <= radius * radius)
                --inset;
            dc.fillRect(left + inset, top + row, right - inset, top + row + 1);
            dc.fillRect(left + inset, bottom - row - 1, right - inset, bottom - row);
        }
    }

    /**
     * @brief Paint a rounded control with an inset border in device pixels.
     * @param dc Borrowed paint context.
     * @param bounds Outer bounds, excluding the right and bottom edges.
     * @param radius Outer corner radius.
     * @param fill Interior color.
     * @param outline Border color.
     * @param inset Border thickness, drawn inside the control.
     */
    void framed(cDC& dc, const cRect& bounds, gint radius, cColor fill,
                cColor outline, gint inset) const
    {
        const gint left = bounds.getUpperLeftX(), top = bounds.getUpperLeftY();
        const gint right = bounds.getBottomRightX(), bottom = bounds.getBottomRightY();
        if (inset > 0)
            rounded(dc, left, top, right, bottom, radius, outline);
        else inset = 0;
        rounded(dc, left + inset, top + inset, right - inset, bottom - inset,
                radius - inset, fill);
    }

    /**
     * @brief Fit a single-line label without splitting UTF-16 surrogate pairs.
     * @param dc Context used for measuring text.
     * @param text Unmodified source label.
     * @param font Font used to draw the result.
     * @param width Available width in device pixels.
     * @return The label, a shortened label with an ellipsis, or an empty string.
     */
    static cString fitLabel(cDC& dc, const cString& text, const cFont& font, gint width)
    {
        if (width <= 0) return cString();
        // Probe only as far as the visible prefix, even for long history URLs.
        const uint length = text.length();
        uint limit = length < 32 ? length : 32;
        while (limit < length)
        {
            if (text[limit - 1] >= 0xd800 && text[limit - 1] <= 0xdbff &&
                text[limit] >= 0xdc00 && text[limit] <= 0xdfff)
                ++limit;
            if ((gint)dc.getTextWidth(text.left(limit), font) > width) break;
            limit = limit > length / 2 ? length : limit * 2;
        }
        if (limit == length && (gint)dc.getTextWidth(text, font) <= width) return text;
        const cString dots(XSTL_STRING("..."));
        if ((gint)dc.getTextWidth(dots, font) > width) return cString();
        uint fits = 0;
        while (fits + 1 < limit)
        {
            uint mid = fits + (limit - fits) / 2;
            if (text[mid - 1] >= 0xd800 && text[mid - 1] <= 0xdbff &&
                text[mid] >= 0xdc00 && text[mid] <= 0xdfff)
                ++mid;
            if (mid == limit) break;
            if ((gint)dc.getTextWidth(text.left(mid) + dots, font) <= width)
                fits = mid;
            else limit = mid;
        }
        return text.left(fits) + dots;
    }

    cColor background; ///< Window chrome behind controls.
    cColor surface;    ///< Active tabs, menus and fields.
    cColor hover;      ///< Pointer rollover.
    cColor pressed;    ///< Depressed controls.
    cColor border;     ///< Separators and outlines.
    cColor text;       ///< Primary labels.
    cColor muted;      ///< Secondary labels and hints.
    cColor accent;     ///< Focus and primary actions.
    cColor onAccent;   ///< Text on a solid accent fill.
    cColor selection;  ///< Selection behind primary text.
    cColor disabled;   ///< Unavailable actions.

private:
    static cModernStyle& instance()
    {
        static cModernStyle style;
        return style;
    }
    gint m_dpi;
    bool m_dark;
};

#endif // GWS_MODERNSTYLE_STYLE_H
