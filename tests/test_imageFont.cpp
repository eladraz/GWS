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
 * test_imageFont.cpp
 *
 * Unit tests of cGwsImageFont: the shared Vision catalog, the fonts with
 * and without VISION_FONT_PATH, metrics against Vision's own, and drawing on a
 * raster surface against a direct Vision call (same pixels).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/utf16.h"
#include "xStl/os/os.h"
#include "Vision/font/fontCatalog.h"
#include "Vision/font/fontText.h"
#include "Vision/raster/rasterSurface.h"
#include "GWS/color.h"
#include "GWS/imageFont.h"
#include "tests.h"

namespace {

// ASCII text as UTF-16
cString16 asciiText(const char* text)
{
    cString16 out;
    for (const char* p = text; *p != 0; p++)
        out.append((char16)(uint8)*p);
    return out;
}

// The text state Vision needs for the same drawing as a cGwsTextStyle
cRasterTextState directState(const cRasterSurface& dst, const cSmartPtr<cRasterFont>& font,
                             uint32 textColor, uint32 bkColor, bool opaque)
{
    cRasterTextState state;
    state.font = font;
    state.textPixel = dst.pixelFromRGB(GWS_GET_RED(textColor), GWS_GET_GREEN(textColor),
                                       GWS_GET_BLUE(textColor));
    state.bkPixel = dst.pixelFromRGB(GWS_GET_RED(bkColor), GWS_GET_GREEN(bkColor),
                                     GWS_GET_BLUE(bkColor));
    state.bkMode = opaque ? RASTER_TEXT_OPAQUE : RASTER_TEXT_TRANSPARENT;
    return state;
}

// Every pixel of two surfaces of the same size is equal
bool samePixels(const cRasterSurface& a, const cRasterSurface& b)
{
    if ((a.getWidth() != b.getWidth()) || (a.getHeight() != b.getHeight()))
        return false;
    for (int32 y = 0; y < (int32)a.getHeight(); y++)
    {
        for (int32 x = 0; x < (int32)a.getWidth(); x++)
        {
            pixelFormat pa = 0;
            pixelFormat pb = 0;
            a.peekPixel(x, y, pa);
            b.peekPixel(x, y, pb);
            if (pa != pb)
                return false;
        }
    }
    return true;
}

// The Vision metrics of a request, from a catalog of its own (same path as the shared one)
cFontMetrics visionMetrics(const cString& path, const cFontLogFont& request)
{
    cFontCatalog catalog;
    if (path.length() > 0)
        catalog.addSearchPath(path);
    catalog.addBuiltin();
    cSmartPtr<cRasterFont> font = catalog.createFont(request);
    return font->getMetrics();
}

void checkSameMetrics(const cFontMetrics& a, const cFontMetrics& b)
{
    TESTS_ASSERT_EQUAL(a.tmHeight, b.tmHeight);
    TESTS_ASSERT_EQUAL(a.tmAscent, b.tmAscent);
    TESTS_ASSERT_EQUAL(a.tmDescent, b.tmDescent);
    TESTS_ASSERT_EQUAL(a.tmInternalLeading, b.tmInternalLeading);
    TESTS_ASSERT_EQUAL(a.tmAveCharWidth, b.tmAveCharWidth);
    TESTS_ASSERT_EQUAL(a.tmMaxCharWidth, b.tmMaxCharWidth);
    TESTS_ASSERT_EQUAL(a.tmWeight, b.tmWeight);
    TESTS_ASSERT_EQUAL(a.tmItalic, b.tmItalic);
    TESTS_ASSERT_EQUAL(a.tmOverhang, b.tmOverhang);
}

} // namespace

class cTestImageFont : public cTestObject
{
public:
    // Helvetica 8/10/12, regular, bold and italic, from VISION_FONT_PATH
    void test_fonts_from_path()
    {
        // Without VISION_FONT_PATH there are no X fonts to check: test_builtin_fallback covers that case
        cString path;
        if (!cOS::getEnvironmentVariable("VISION_FONT_PATH", path))
            return;
        cGwsImageFont::setFontPath(path);

        const int32 sizes[3] = { 8, 10, 12 };
        for (uint32 i = 0; i < 3; i++)
        {
            for (uint32 style = 0; style < 4; style++)
            {
                bool bold = (style & 1) != 0;
                bool italic = (style & 2) != 0;
                cGwsImageFont font;
                TESTS_ASSERT(font.create(XSTL_STRING("Helvetica"), sizes[i], bold, italic));
                TESTS_ASSERT(font.isValid());
                TESTS_ASSERT(font.getMetrics().tmHeight > 0);
                TESTS_ASSERT_EQUAL(font.getMetrics().tmItalic, italic);
                TESTS_ASSERT_EQUAL(font.getMetrics().tmWeight, bold ? 700 : 400);

                cFontLogFont request;
                request.lfHeight = sizes[i];
                request.lfWeight = bold ? RASTER_FW_BOLD : RASTER_FW_NORMAL;
                request.lfItalic = italic;
                request.lfFaceName = XSTL_STRING("Helvetica");
                checkSameMetrics(font.getMetrics(), visionMetrics(path, request));
            }
        }

        // The fonts use the Vision catalog: a helvetica 12 bold of the file is not the fallback
        cGwsImageFont sans;
        TESTS_ASSERT(sans.create(XSTL_STRING("Helvetica"), 12, true, false));
        TESTS_ASSERT(cGwsImageFont::getCatalog().getCount() > 1);
    }

    // No path: the built-in fallback font is the only one, and it still works
    void test_builtin_fallback()
    {
        cGwsImageFont::setFontPath(XSTL_STRING(""));
        TESTS_ASSERT_EQUAL(cGwsImageFont::getCatalog().getCount(), 1u);

        cGwsImageFont font;
        TESTS_ASSERT(font.create(XSTL_STRING("Helvetica"), 12, false, false));
        TESTS_ASSERT(font.getMetrics().tmHeight > 0);
        int32 width = 0;
        int32 height = 0;
        TESTS_ASSERT(font.getTextExtent(asciiText("Vision").getBuffer(), 6, width, height));
        TESTS_ASSERT(width > 0);
        TESTS_ASSERT_EQUAL(height, font.getMetrics().tmHeight);
        TESTS_ASSERT(font.getCharWidth('V') > 0);

        // An empty object measures and draws nothing
        cGwsImageFont empty;
        TESTS_ASSERT(!empty.isValid());
        TESTS_ASSERT_EQUAL(empty.getMetrics().tmHeight, 0);
        TESTS_ASSERT(!empty.getTextExtent(asciiText("x").getBuffer(), 1, width, height));
        TESTS_ASSERT_EQUAL(empty.getCharWidth('x'), 0);
    }

    // The catalog is one object per process, and fonts share the strikes of it
    void test_shared_catalog()
    {
        cString path;
        if (cOS::getEnvironmentVariable("VISION_FONT_PATH", path))
            cGwsImageFont::setFontPath(path);
        else
            cGwsImageFont::resetFontPath();

        cFontCatalog* a = &cGwsImageFont::getCatalog();
        cFontCatalog* b = &cGwsImageFont::getCatalog();
        TESTS_ASSERT(a == b);

        cGwsImageFont first;
        cGwsImageFont second;
        TESTS_ASSERT(first.create(XSTL_STRING("Helvetica"), 12, false, false));
        TESTS_ASSERT(second.create(XSTL_STRING("Helvetica"), 12, false, false));
        TESTS_ASSERT(first.getRasterFont()->getStrike().getPointer() ==
                     second.getRasterFont()->getStrike().getPointer());

        // A copy of a font refers to the same realized font
        cGwsImageFont copy = first;
        TESTS_ASSERT(copy.getRasterFont().getPointer() == first.getRasterFont().getPointer());

        // Destroying a font keeps the others alive
        first.destroy();
        TESTS_ASSERT(!first.isValid());
        TESTS_ASSERT(second.isValid());
    }

    // Drawing equals the direct Vision call, with the colors, background and clip of the style
    void test_draw_matches_vision()
    {
        cString path;
        if (cOS::getEnvironmentVariable("VISION_FONT_PATH", path))
            cGwsImageFont::setFontPath(path);
        else
            cGwsImageFont::resetFontPath();

        cGwsImageFont font;
        TESTS_ASSERT(font.create(XSTL_STRING("Helvetica"), 12, true, true));
        cString16 text = asciiText("Vision 123 gws");

        // Opaque, colored, plain
        {
            cRasterSurface gws;
            cRasterSurface direct;
            gws.createOwned(180, 40, cRasterFormat::makeBgrx32(), false, 4);
            direct.createOwned(180, 40, cRasterFormat::makeBgrx32(), false, 4);
            gws.fillAll(0x00FFFFFF);
            direct.fillAll(0x00FFFFFF);

            cGwsTextStyle style;
            style.textColor = GWS_RGB(200, 20, 30);
            style.bkColor = GWS_RGB(240, 240, 200);
            style.opaque = true;
            TESTS_ASSERT(font.drawText(gws, 3, 4, text, style));

            cRasterTextState state = directState(direct, font.getRasterFont(),
                                                 style.textColor, style.bkColor, true);
            TESTS_ASSERT(rasterExtTextOut(direct, state, 3, 4, 0, NULL,
                                          text.getBuffer(), text.length()));
            TESTS_ASSERT(samePixels(gws, direct));

            // The glyphs really changed the surface (not two empty draws)
            cRasterSurface blank;
            blank.createOwned(180, 40, cRasterFormat::makeBgrx32(), false, 4);
            blank.fillAll(style.bkColor);
            TESTS_ASSERT(!samePixels(gws, blank));
        }

        // Transparent over a pattern, with a clip rectangle
        {
            cRasterSurface gws;
            cRasterSurface direct;
            gws.createOwned(180, 40, cRasterFormat::makeBgrx32(), false, 4);
            direct.createOwned(180, 40, cRasterFormat::makeBgrx32(), false, 4);
            for (int32 y = 0; y < 40; y++)
                for (int32 x = 0; x < 180; x++)
                {
                    pixelFormat p = (pixelFormat)(((x * 3) << 16) | (y * 5));
                    gws.pokePixel(x, y, p);
                    direct.pokePixel(x, y, p);
                }

            cGwsTextStyle style;
            style.textColor = GWS_RGB(0, 0, 255);
            style.hasClip = true;
            style.clip = cRasterRect(10, 6, 90, 30);
            TESTS_ASSERT(font.drawText(gws, 3, 4, text, style));

            cRasterTextState state = directState(direct, font.getRasterFont(),
                                                 style.textColor, 0, false);
            TESTS_ASSERT(rasterExtTextOut(direct, state, 3, 4, RASTER_ETO_CLIPPED,
                                          &style.clip, text.getBuffer(), text.length()));
            TESTS_ASSERT(samePixels(gws, direct));
        }

        // A transparent draw leaves the background pixel of a corner untouched
        {
            cRasterSurface gws;
            gws.createOwned(180, 40, cRasterFormat::makeBgrx32(), false, 4);
            gws.fillAll(0x00123456);
            cGwsTextStyle style;
            style.textColor = GWS_RGB(255, 255, 255);
            TESTS_ASSERT(font.drawText(gws, 3, 4, text, style));
            pixelFormat corner = 0;
            gws.peekPixel(179, 39, corner);
            TESTS_ASSERT_EQUAL(corner, (pixelFormat)0x00123456);
        }
    }

    // Measuring equals the Vision extent of the same font
    void test_extent_matches_vision()
    {
        cString path;
        if (cOS::getEnvironmentVariable("VISION_FONT_PATH", path))
            cGwsImageFont::setFontPath(path);
        else
            cGwsImageFont::resetFontPath();

        cGwsImageFont font;
        TESTS_ASSERT(font.create(XSTL_STRING("Helvetica"), 10, false, true));
        cString16 text = asciiText("Extent check");

        int32 width = 0;
        int32 height = 0;
        TESTS_ASSERT(font.getTextExtent(text.getBuffer(), text.length(), width, height));

        cRasterTextState state;
        state.font = font.getRasterFont();
        int32 visionWidth = 0;
        int32 visionHeight = 0;
        TESTS_ASSERT(rasterGetTextExtent(state, text.getBuffer(), text.length(),
                                         visionWidth, visionHeight));
        TESTS_ASSERT_EQUAL(width, visionWidth);
        TESTS_ASSERT_EQUAL(height, visionHeight);
    }


    // Count the pixels of a surface that differ from 'background'; the box of them in 'bounds'
    static uint32 inkBox(const cRasterSurface& s, pixelFormat background, cRasterRect& bounds)
    {
        uint32 count = 0;
        bounds = cRasterRect(0x7FFFFFFF, 0x7FFFFFFF, -1, -1);
        for (int32 y = 0; y < (int32)s.getHeight(); y++)
            for (int32 x = 0; x < (int32)s.getWidth(); x++)
            {
                pixelFormat p = 0;
                s.peekPixel(x, y, p);
                if (p == background)
                    continue;
                count++;
                if (x < bounds.left) bounds.left = x;
                if (y < bounds.top) bounds.top = y;
                if (x + 1 > bounds.right) bounds.right = x + 1;
                if (y + 1 > bounds.bottom) bounds.bottom = y + 1;
            }
        return count;
    }

    // The 0x00BBGGRR COLORREF reaches the pixel of every surface format (red, blue, a mid gray)
    void test_color_formats()
    {
        cGwsImageFont::setFontPath(XSTL_STRING(""));
        cGwsImageFont font;
        TESTS_ASSERT(font.create(XSTL_STRING("Helvetica"), 16, true, false));
        cString16 text = asciiText("MMMM");

        cRasterFormat formats[6] = { cRasterFormat::makeBgrx32(), cRasterFormat::makeBgra32(),
                                     cRasterFormat::makeBgr24(), cRasterFormat::makeRgb565(),
                                     cRasterFormat::makeRgb555(), cRasterFormat::makePalette(8) };
        uint32 colors[3] = { GWS_RGB(255, 0, 0), GWS_RGB(0, 0, 255), GWS_RGB(0, 255, 0) };
        for (uint32 f = 0; f < 6; f++)
        {
            for (uint32 c = 0; c < 3; c++)
            {
                cRasterSurface surface;
                surface.createOwned(60, 24, formats[f], false, 4);
                if (formats[f].isPalette())
                {
                    color pal[4];
                    pal[0].red = 0;   pal[0].green = 0;   pal[0].blue = 0;   pal[0].alpha = 0;
                    pal[1].red = 255; pal[1].green = 0;   pal[1].blue = 0;   pal[1].alpha = 0;
                    pal[2].red = 0;   pal[2].green = 0;   pal[2].blue = 255; pal[2].alpha = 0;
                    pal[3].red = 0;   pal[3].green = 255; pal[3].blue = 0;   pal[3].alpha = 0;
                    surface.setPalette(pal, 4);
                }
                surface.fillAll(surface.pixelFromRGB(0, 0, 0));
                pixelFormat background = surface.pixelFromRGB(0, 0, 0);

                cGwsTextStyle style;
                style.textColor = colors[c];
                TESTS_ASSERT(font.drawText(surface, 2, 2, text, style));

                // Every ink pixel is the requested color (as the surface stores it)
                pixelFormat expected = surface.pixelFromRGB(GWS_GET_RED(colors[c]),
                                                            GWS_GET_GREEN(colors[c]),
                                                            GWS_GET_BLUE(colors[c]));
                TESTS_ASSERT(expected != background);
                cRasterRect box;
                TESTS_ASSERT(inkBox(surface, background, box) > 0);
                for (int32 y = box.top; y < box.bottom; y++)
                    for (int32 x = box.left; x < box.right; x++)
                    {
                        pixelFormat p = 0;
                        surface.peekPixel(x, y, p);
                        TESTS_ASSERT(p == background || p == expected);
                    }
                // The channel really is the one asked for (red is not blue)
                color rgb;
                surface.rgbFromPixel(expected, rgb);
                TESTS_ASSERT_EQUAL((uint32)rgb.red, (uint32)GWS_GET_RED(colors[c]));
                TESTS_ASSERT_EQUAL((uint32)rgb.green, (uint32)GWS_GET_GREEN(colors[c]));
                TESTS_ASSERT_EQUAL((uint32)rgb.blue, (uint32)GWS_GET_BLUE(colors[c]));
            }
        }

        // Opaque: the box is filled with the background color, a transparent draw does not
        cRasterSurface surface;
        surface.createOwned(60, 24, cRasterFormat::makeBgrx32(), false, 4);
        surface.fillAll(0);
        cGwsTextStyle style;
        style.textColor = GWS_RGB(255, 255, 255);
        style.bkColor = GWS_RGB(0x11, 0x22, 0x33);   // COLORREF 0x00332211 -> 0x00RRGGBB pixel
        style.opaque = true;
        TESTS_ASSERT(font.drawText(surface, 5, 3, text, style));
        // The box is exactly bkColor / textColor pixels
        int32 boxWidth = 0;
        int32 boxHeight = 0;
        TESTS_ASSERT(font.getTextExtent(text.getBuffer(), text.length(), boxWidth, boxHeight));
        uint32 backgrounds = 0;
        for (int32 y = 0; y < 24; y++)
            for (int32 x = 0; x < 60; x++)
            {
                pixelFormat p = 0;
                surface.peekPixel(x, y, p);
                bool inBox = (x >= 5 && x < 5 + boxWidth && y >= 3 && y < 3 + boxHeight);
                if (inBox)
                {
                    TESTS_ASSERT(p == (pixelFormat)0x00112233 || p == (pixelFormat)0x00FFFFFF);
                }
                else
                {
                    TESTS_ASSERT_EQUAL(p, (pixelFormat)0);
                }
                if (p == (pixelFormat)0x00112233)
                    backgrounds++;
            }
        TESTS_ASSERT(backgrounds > 0);
    }

    // TA_RIGHT / TA_CENTER / TA_BOTTOM move the box; the surface clip list restricts the draw
    void test_align_and_surface_clip()
    {
        cGwsImageFont::setFontPath(XSTL_STRING(""));
        cGwsImageFont font;
        TESTS_ASSERT(font.create(XSTL_STRING("Helvetica"), 14, false, false));
        cString16 text = asciiText("Align");
        int32 width = 0;
        int32 height = 0;
        TESTS_ASSERT(font.getTextExtent(text.getBuffer(), text.length(), width, height));

        cGwsTextStyle left;
        left.opaque = true;
        left.bkColor = GWS_RGB(0, 255, 0);
        pixelFormat bk = 0x0000FF00;

        cRasterSurface a;
        a.createOwned(100, 40, cRasterFormat::makeBgrx32(), false, 4);
        a.fillAll(0);
        TESTS_ASSERT(font.drawText(a, 20, 5, text, left));
        cRasterRect box;
        inkBox(a, 0, box);
        TESTS_ASSERT_EQUAL(box.left, 20);
        TESTS_ASSERT_EQUAL(box.right, 20 + width);
        TESTS_ASSERT_EQUAL(box.top, 5);
        TESTS_ASSERT_EQUAL(box.bottom, 5 + height);

        cGwsTextStyle right = left;
        right.align = RASTER_TA_RIGHT | RASTER_TA_BOTTOM;
        cRasterSurface b;
        b.createOwned(100, 40, cRasterFormat::makeBgrx32(), false, 4);
        b.fillAll(0);
        TESTS_ASSERT(font.drawText(b, 70, 30, text, right));
        inkBox(b, 0, box);
        TESTS_ASSERT_EQUAL(box.right, 70);
        TESTS_ASSERT_EQUAL(box.left, 70 - width);
        TESTS_ASSERT_EQUAL(box.bottom, 30);
        TESTS_ASSERT_EQUAL(box.top, 30 - height);

        // The surface clip list (two disjoint rectangles) intersects the text; it is kept
        cRasterSurface c;
        c.createOwned(100, 40, cRasterFormat::makeBgrx32(), false, 4);
        c.fillAll(0);
        cRasterRect clip[2] = { cRasterRect(22, 0, 30, 40), cRasterRect(40, 8, 48, 12) };
        c.setClipRects(clip, 2);
        cGwsTextStyle clipped = left;
        clipped.hasClip = true;
        clipped.clip = cRasterRect(0, 0, 45, 40);        // cuts the second rectangle at x = 45
        TESTS_ASSERT(font.drawText(c, 20, 5, text, clipped));
        TESTS_ASSERT(c.hasClip());
        TESTS_ASSERT_EQUAL(c.getClipCount(), 2u);
        for (int32 y = 0; y < 40; y++)
            for (int32 x = 0; x < 100; x++)
            {
                pixelFormat p = 0;
                c.peekPixel(x, y, p);
                bool inside = (x >= 22 && x < 30) || (x >= 40 && x < 45 && y >= 8 && y < 12);
                if (!inside)
                    TESTS_ASSERT_EQUAL(p, (pixelFormat)0);
            }
        pixelFormat p = 0;
        c.peekPixel(25, 8, p);
        TESTS_ASSERT_EQUAL(p, bk);
    }

    // Fonts made before setFontPath()/resetFontPath() keep drawing (they own their strike)
    void test_path_change_keeps_fonts()
    {
        cGwsImageFont::setFontPath(XSTL_STRING(""));
        cGwsImageFont font;
        TESTS_ASSERT(font.create(XSTL_STRING("Helvetica"), 12, false, false));
        cString16 text = asciiText("Stable");
        cRasterSurface a;
        a.createOwned(80, 20, cRasterFormat::makeBgrx32(), false, 4);
        a.fillAll(0);
        cGwsTextStyle style;
        style.textColor = GWS_RGB(255, 255, 255);
        TESTS_ASSERT(font.drawText(a, 1, 1, text, style));

        cGwsImageFont::setFontPath(XSTL_STRING("/nonexistent/vision/font/dir"));
        cGwsImageFont::resetFontPath();
        cGwsImageFont::setFontPath(XSTL_STRING(""));
        cRasterSurface b;
        b.createOwned(80, 20, cRasterFormat::makeBgrx32(), false, 4);
        b.fillAll(0);
        TESTS_ASSERT(font.drawText(b, 1, 1, text, style));
        TESTS_ASSERT(samePixels(a, b));

        // A path with no fonts still gives a usable (fallback) font
        cGwsImageFont::setFontPath(XSTL_STRING("/nonexistent/vision/font/dir"));
        cGwsImageFont other;
        TESTS_ASSERT(other.create(XSTL_STRING("Courier New"), 12, false, false));
        TESTS_ASSERT(other.isValid());
        cGwsImageFont::resetFontPath();
    }

    // Perform the test
    virtual void test()
    {
        test_fonts_from_path();
        test_builtin_fallback();
        test_shared_catalog();
        test_draw_matches_vision();
        test_extent_matches_vision();
        test_color_formats();
        test_align_and_surface_clip();
        test_path_change_keeps_fonts();
        cGwsImageFont::resetFontPath();
    }

    // Return the name of the module
    virtual cString getName() { return __FILE__; }
};


// Instance test object
cTestImageFont g_globalTestImageFont;
