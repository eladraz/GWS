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

#include "GWS/UnixOS/x11Internal.h"
#include "GWS/gwsPrecompiled.h"
/*
 * x11_dc.cpp
 *
 * X11 (Xlib core protocol) implementation of the DC functions, the cX11DC
 * object behind H_DC and the font helpers.
 *
 * Coordinates: every drawing goes to the window back-buffer (see
 * x11Internal.h). Pixel semantics follow the macOS backend (MacOS/mac_dc.mm),
 * which follows Win32 GDI:
 *   - fillRect() excludes the right and bottom edges.
 *   - drawRect() draws the 1 pixel frame inside the rectangle.
 *   - line() excludes the end point on horizontal and vertical lines.
 *   - textOut() fills the text box (ascent + descent) with the background
 *     color. (x,y) is the top-left corner of the text box.
 *
 * When PangoCairo and cairo-xlib are available, text uses Pango shaping and
 * system font fallback. Otherwise the backend keeps its X core-font path,
 * which is limited to Latin-1.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "xStl/except/assert.h"
#include "xStl/data/sarray.h"
#include "xStl/data/string.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/font.h"
#include "GWS/rect.h"
#include "GWS/point.h"
#include "GWS/color.h"
#include "GWS/pixmap.h"
#include "GWS/dcOs.h"

#ifdef GWS_X11_PANGOCAIRO
// xStl exposes `uint` as a macro and GWS typedefs `gchar` as UTF-16. Keep
// both names out of GLib's declarations; GLib's renamed gchar remains char.
#ifdef uint
#pragma push_macro("uint")
#undef uint
#define GWS_X11_RESTORE_UINT
#endif
#define gchar gws_glib_gchar
#include <cairo/cairo.h>
#include <cairo/cairo-xlib.h>
#include <pango/pangocairo.h>
#undef gchar
#ifdef GWS_X11_RESTORE_UINT
#pragma pop_macro("uint")
#undef GWS_X11_RESTORE_UINT
#endif
#endif

////////////////////////////////////////////////////////////////////////////
// Private helpers

/*
 * The X connection of the process.
 */
static Display* x11Display()
{
    return x11GetDisplay().m_display;
}

/*
 * Converts GWS text into Latin-1 bytes for the core fonts. Code points 0..255
 * are copied, every other character becomes '?'. GWS text is UTF-16 code
 * units when XSTL_UNICODE is defined, or single-byte text otherwise.
 */
static void x11ConvertText(const character* text,
                           uint length,
                           cSArray<char>& out)
{
    if (text == NULL)
        return;

    for (uint i = 0; i < length; i++)
    {
        long value;
        if (sizeof(character) == 1)
            value = (long)(unsigned char)text[i];
        else
            value = (long)text[i];
        if ((value < 0) || (value > 255))
            value = '?';
        out.append((char)value);
    }
}

#ifdef GWS_X11_PANGOCAIRO
/*
 * Encode one Unicode scalar value as UTF-8. Input to the GWS API is UTF-16
 * when XSTL_UNICODE is enabled; malformed surrogate values become U+FFFD.
 */
static void x11AppendUtf8(cSArray<char>& out, uint32 value)
{
    if (value <= 0x7f)
        out.append((char)value);
    else if (value <= 0x7ff)
    {
        out.append((char)(0xc0 | (value >> 6)));
        out.append((char)(0x80 | (value & 0x3f)));
    }
    else if (value <= 0xffff)
    {
        out.append((char)(0xe0 | (value >> 12)));
        out.append((char)(0x80 | ((value >> 6) & 0x3f)));
        out.append((char)(0x80 | (value & 0x3f)));
    }
    else
    {
        out.append((char)(0xf0 | (value >> 18)));
        out.append((char)(0x80 | ((value >> 12) & 0x3f)));
        out.append((char)(0x80 | ((value >> 6) & 0x3f)));
        out.append((char)(0x80 | (value & 0x3f)));
    }
}

static void x11ConvertTextUtf8(const character* text,
                               uint length,
                               cSArray<char>& out)
{
    if (text == NULL)
        return;

    for (uint i = 0; i < length; i++)
    {
        uint32 value;
        if (sizeof(character) == 1)
        {
            value = (uint32)(unsigned char)text[i];
        }
        else
        {
            value = (uint32)text[i];
            if ((value >= 0xd800) && (value <= 0xdbff))
            {
                if ((i + 1 < length) &&
                    ((uint32)text[i + 1] >= 0xdc00) &&
                    ((uint32)text[i + 1] <= 0xdfff))
                {
                    value = 0x10000 + ((value - 0xd800) << 10) +
                            ((uint32)text[++i] - 0xdc00);
                }
                else
                {
                    value = 0xfffd;
                }
            }
            else if ((value >= 0xdc00) && (value <= 0xdfff))
            {
                value = 0xfffd;
            }
        }
        if ((value == 0) || (value == '\r') || (value == '\n') ||
            (value == 0x000b) || (value == 0x000c) ||
            (value == 0x2028) || (value == 0x2029))
            value = ' ';
        x11AppendUtf8(out, value);
    }
}

/*
 * One reusable Pango layout and Cairo target per recently used DC. A fixed
 * process-wide slot count bounds native objects even when applications
 * create and destroy many device contexts.
 */
class cX11PangoDCEntry
{
public:
    cX11PangoDCEntry() :
        m_dc(NULL),
        m_drawable(None),
        m_width(0),
        m_height(0),
        m_surface(NULL),
        m_cairo(NULL),
        m_layout(NULL)
    {
    }

    cX11DC* m_dc;
    Drawable m_drawable;
    uint32 m_width;
    uint32 m_height;
    cairo_surface_t* m_surface;
    cairo_t* m_cairo;
    PangoLayout* m_layout;
};

static const uint32 X11_PANGO_DC_CACHE_SIZE = 16;
static cX11PangoDCEntry* g_x11PangoDcCache[X11_PANGO_DC_CACHE_SIZE] = { NULL };
static uint32 g_x11PangoDcNextSlot = 0;

static void x11PangoDestroyEntry(cX11PangoDCEntry* entry)
{
    if (entry->m_surface != NULL)
        cairo_surface_flush(entry->m_surface);
    if (entry->m_layout != NULL)
        g_object_unref(entry->m_layout);
    if (entry->m_cairo != NULL)
        cairo_destroy(entry->m_cairo);
    if (entry->m_surface != NULL)
        cairo_surface_destroy(entry->m_surface);
    entry->m_dc = NULL;
    entry->m_drawable = None;
    entry->m_width = 0;
    entry->m_height = 0;
    entry->m_surface = NULL;
    entry->m_cairo = NULL;
    entry->m_layout = NULL;
}

static bool x11PangoAttach(cX11DC* dc, cX11PangoDCEntry* entry)
{
    cX11Display& connection = x11GetDisplay();
    entry->m_surface = cairo_xlib_surface_create(connection.m_display,
                                                  dc->m_drawable,
                                                  connection.m_visual,
                                                  (int)dc->m_window->m_backWidth,
                                                  (int)dc->m_window->m_backHeight);
    if (cairo_surface_status(entry->m_surface) != CAIRO_STATUS_SUCCESS)
    {
        x11PangoDestroyEntry(entry);
        return false;
    }

    entry->m_cairo = cairo_create(entry->m_surface);
    if (cairo_status(entry->m_cairo) != CAIRO_STATUS_SUCCESS)
    {
        x11PangoDestroyEntry(entry);
        return false;
    }

    entry->m_layout = pango_cairo_create_layout(entry->m_cairo);
    if (entry->m_layout == NULL)
    {
        x11PangoDestroyEntry(entry);
        return false;
    }

    entry->m_dc = dc;
    entry->m_drawable = dc->m_drawable;
    entry->m_width = dc->m_window->m_backWidth;
    entry->m_height = dc->m_window->m_backHeight;
    return true;
}

static cX11PangoDCEntry* x11PangoGetEntry(cX11DC* dc, bool create)
{
    if ((dc->m_window != NULL) &&
        (dc->m_drawable != dc->m_window->m_backBuffer))
        dc->m_drawable = dc->m_window->m_backBuffer;

    for (uint32 i = 0; i < X11_PANGO_DC_CACHE_SIZE; i++)
    {
        cX11PangoDCEntry* entry = g_x11PangoDcCache[i];
        if ((entry != NULL) && (entry->m_dc == dc))
        {
            if ((entry->m_drawable == dc->m_drawable) &&
                (entry->m_width == dc->m_window->m_backWidth) &&
                (entry->m_height == dc->m_window->m_backHeight))
                return entry;

            x11PangoDestroyEntry(entry);
            if (!create || !x11PangoAttach(dc, entry))
                return NULL;
            return entry;
        }
    }

    if (!create)
        return NULL;

    uint32 slot = g_x11PangoDcNextSlot++ % X11_PANGO_DC_CACHE_SIZE;
    cX11PangoDCEntry* entry = g_x11PangoDcCache[slot];
    if (entry == NULL)
    {
        entry = new cX11PangoDCEntry();
        g_x11PangoDcCache[slot] = entry;
    }
    else
    {
        x11PangoDestroyEntry(entry);
    }

    if (!x11PangoAttach(dc, entry))
        return NULL;
    return entry;
}

void x11PangoInvalidateDrawable(Drawable drawable)
{
    for (uint32 i = 0; i < X11_PANGO_DC_CACHE_SIZE; i++)
    {
        cX11PangoDCEntry* entry = g_x11PangoDcCache[i];
        if ((entry != NULL) && (entry->m_drawable == drawable))
            x11PangoDestroyEntry(entry);
    }
}

static void x11PangoReleaseDC(cX11DC* dc)
{
    for (uint32 i = 0; i < X11_PANGO_DC_CACHE_SIZE; i++)
    {
        cX11PangoDCEntry* entry = g_x11PangoDcCache[i];
        if ((entry != NULL) && (entry->m_dc == dc))
        {
            x11PangoDestroyEntry(entry);
            return;
        }
    }
}

static void x11PangoFlushForXlib(cX11DC* dc)
{
    cX11PangoDCEntry* entry = x11PangoGetEntry(dc, false);
    if ((entry != NULL) && (entry->m_surface != NULL))
        cairo_surface_flush(entry->m_surface);
}

static XFontStruct* x11EnsureCoreFont(cX11DC* dc)
{
    if (dc->m_font == NULL)
    {
        dc->m_font = x11LoadFont(dc->m_fontDesc);
        XSetFont(x11Display(), dc->m_gc, dc->m_font->fid);
    }
    return dc->m_font;
}

/*
 * Font descriptions are immutable after insertion. Pango owns its own glyph
 * cache; this small ring only avoids rebuilding the requested font settings.
 */
class cX11PangoFontEntry
{
public:
    cX11PangoFontEntry(const cFont& font,
                       PangoFontDescription* description,
                       guint ascent,
                       guint descent) :
        m_font(font),
        m_description(description),
        m_ascent(ascent),
        m_descent(descent)
    {
    }

    cFont m_font;
    PangoFontDescription* m_description;
    guint m_ascent;
    guint m_descent;
};

static const uint32 X11_PANGO_FONT_CACHE_SIZE = 32;
static cX11PangoFontEntry* g_x11PangoFontCache[X11_PANGO_FONT_CACHE_SIZE] = { NULL };
static uint32 g_x11PangoFontNextSlot = 0;

static guint x11PangoRoundUp(guint value)
{
    return (value + PANGO_SCALE - 1) / PANGO_SCALE;
}

static cX11PangoFontEntry* x11PangoGetFont(cX11PangoDCEntry* entry,
                                            const cFont& font)
{
    for (uint32 i = 0; i < X11_PANGO_FONT_CACHE_SIZE; i++)
    {
        cX11PangoFontEntry* cached = g_x11PangoFontCache[i];
        if ((cached != NULL) && (cached->m_font == font))
            return cached;
    }

    PangoFontDescription* description = pango_font_description_new();
    cSArray<char> family;
    x11ConvertTextUtf8(font.tmFontName.getBuffer(), font.tmFontName.length(), family);
    if (family.getSize() == 0)
    {
        x11AppendUtf8(family, 'S');
        x11AppendUtf8(family, 'a');
        x11AppendUtf8(family, 'n');
        x11AppendUtf8(family, 's');
    }
    family.append((char)0);

    pango_font_description_set_family(description, family.getBuffer());
    pango_font_description_set_weight(description,
        font.tmBold ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_NORMAL);
    pango_font_description_set_style(description,
        font.tmItalic ? PANGO_STYLE_ITALIC : PANGO_STYLE_NORMAL);

    guint height = (font.tmHeight > 0) ? font.tmHeight : 13;
    if (height > 4096)
        height = 4096;
    pango_font_description_set_absolute_size(description,
                                             (double)height * PANGO_SCALE);

    PangoContext* context = pango_layout_get_context(entry->m_layout);
    PangoFontMetrics* metrics = pango_context_get_metrics(
        context, description, pango_language_get_default());
    gint64 cell = (gint64)pango_font_metrics_get_ascent(metrics) +
                  (gint64)pango_font_metrics_get_descent(metrics);
    pango_font_metrics_unref(metrics);
    if (cell > 0)
    {
        gint64 scaled = ((gint64)height * PANGO_SCALE *
                         (gint64)height * PANGO_SCALE) / cell;
        if (scaled < 1)
            scaled = 1;
        if (scaled > 0x7fffffff)
            scaled = 0x7fffffff;
        pango_font_description_set_absolute_size(description, (double)scaled);
    }

    PangoFontMetrics* resolved = pango_context_get_metrics(
        context, description, pango_language_get_default());
    guint ascent = x11PangoRoundUp((guint)pango_font_metrics_get_ascent(resolved));
    guint descent = x11PangoRoundUp((guint)pango_font_metrics_get_descent(resolved));
    pango_font_metrics_unref(resolved);

    uint32 slot = g_x11PangoFontNextSlot++ % X11_PANGO_FONT_CACHE_SIZE;
    cX11PangoFontEntry* old = g_x11PangoFontCache[slot];
    if (old != NULL)
    {
        pango_font_description_free(old->m_description);
        delete old;
    }
    g_x11PangoFontCache[slot] =
        new cX11PangoFontEntry(font, description, ascent, descent);
    return g_x11PangoFontCache[slot];
}

static void x11PangoGetMetrics(cX11PangoDCEntry* entry,
                               const cFont& font,
                               guint& ascent,
                               guint& descent)
{
    cX11PangoFontEntry* resolved = x11PangoGetFont(entry, font);
    ascent = resolved->m_ascent;
    descent = resolved->m_descent;
}

static bool x11PangoSetText(cX11PangoDCEntry* entry,
                            const character* text,
                            uint length,
                            const cFont& font,
                            cSArray<char>& utf8)
{
    x11ConvertTextUtf8(text, length, utf8);
    if (utf8.getSize() > 0x7fffffff)
        return false;
    pango_layout_set_font_description(entry->m_layout,
        x11PangoGetFont(entry, font)->m_description);
    if (utf8.getSize() == 0)
    {
        pango_layout_set_text(entry->m_layout, "", 0);
        return true;
    }
    pango_layout_set_text(entry->m_layout, utf8.getBuffer(),
                          (gint)utf8.getSize());
    return true;
}

static bool x11PangoTextOut(cX11DC* dc,
                            gint x,
                            gint y,
                            const character* message,
                            uint length,
                            const cFont& font,
                            bool opaque)
{
    cX11PangoDCEntry* entry = x11PangoGetEntry(dc, true);
    if (entry == NULL)
        return false;

    cSArray<char> text;
    if (!x11PangoSetText(entry, message, length, font, text))
        return false;
    if (text.getSize() == 0)
        return true;

    gint width = 0;
    pango_layout_get_pixel_size(entry->m_layout, &width, NULL);
    guint ascent = 0;
    guint descent = 0;
    x11PangoGetMetrics(entry, font, ascent, descent);
    gint cellHeight = (gint)(ascent + descent);
    gint baseline = (gint)((pango_layout_get_baseline(entry->m_layout) +
                             PANGO_SCALE - 1) / PANGO_SCALE);
    gint originY = y + (gint)ascent - baseline;

    // Cairo clips to the drawable; the font cell only defines opaque fill.
    cairo_surface_mark_dirty(entry->m_surface);
    cairo_t* context = entry->m_cairo;
    cairo_save(context);
    if (opaque && (width > 0) && (cellHeight > 0))
    {
        cairo_set_source_rgb(context,
            (double)(dc->m_background & 0xff) / 255.0,
            (double)((dc->m_background >> 8) & 0xff) / 255.0,
            (double)((dc->m_background >> 16) & 0xff) / 255.0);
        cairo_rectangle(context, x, y, width, cellHeight);
        cairo_fill(context);
    }
    cairo_set_source_rgb(context,
        (double)(dc->m_foreground & 0xff) / 255.0,
        (double)((dc->m_foreground >> 8) & 0xff) / 255.0,
        (double)((dc->m_foreground >> 16) & 0xff) / 255.0);
    cairo_move_to(context, x, originY);
    pango_cairo_show_layout(context, entry->m_layout);
    cairo_restore(context);
    cairo_surface_flush(entry->m_surface);
    if ((cairo_status(context) != CAIRO_STATUS_SUCCESS) ||
        (cairo_surface_status(entry->m_surface) != CAIRO_STATUS_SUCCESS))
    {
        x11PangoDestroyEntry(entry);
        return false;
    }
    return true;
}
#endif

/*
 * Fills the rectangle (x,y,width,height) with 'color' on the DC drawable.
 */
static void x11FillBox(cX11DC* dc,
                       gint x,
                       gint y,
                       guint width,
                       guint height,
                       pixelFormat color)
{
#ifdef GWS_X11_PANGOCAIRO
    x11PangoFlushForXlib(dc);
#endif
    XSetForeground(x11Display(), dc->m_gc, x11ColorToPixel(color));
    XFillRectangle(x11Display(), dc->m_drawable, dc->m_gc,
                   x, y, width, height);
}

/*
 * Draws the Latin-1 text with its baseline at 'y' and the first glyph at 'x'.
 * Transparent: only the glyph pixels are written.
 */
static void x11DrawText(cX11DC* dc,
                        gint x,
                        gint y,
                        const cSArray<char>& text)
{
    if (text.getSize() == 0)
        return;

#ifdef GWS_X11_PANGOCAIRO
    x11PangoFlushForXlib(dc);
#endif
    Display* display = x11Display();
#ifdef GWS_X11_PANGOCAIRO
    XSetFont(display, dc->m_gc, x11EnsureCoreFont(dc)->fid);
#else
    XSetFont(display, dc->m_gc, dc->m_font->fid);
#endif
    XSetForeground(display, dc->m_gc, x11ColorToPixel(dc->m_foreground));
    XDrawString(display, dc->m_drawable, dc->m_gc, x, y,
                text.getBuffer(), (int)text.getSize());
}

////////////////////////////////////////////////////////////////////////////
// Fonts

/*
 * One entry of the font cache (lives for the whole process).
 */
class cX11FontEntry
{
public:
    cX11FontEntry(const cFont& font, XFontStruct* xfont) :
        m_font(font),
        m_xfont(xfont)
    {
    }

    // The description this font was loaded for
    cFont m_font;
    // The loaded X font (never freed, the cache owns it)
    XFontStruct* m_xfont;
};

static void x11AppendString(cSArray<char>& out, const char* text)
{
    for (const char* p = text; *p != 0; p++)
        out.append(*p);
}

static void x11AppendArray(cSArray<char>& out, const cSArray<char>& text)
{
    for (uint32 i = 0; i < text.getSize(); i++)
        out.append(text.getBuffer()[i]);
}

static char x11ToLower(char c)
{
    return ((c >= 'A') && (c <= 'Z')) ? (char)(c - 'A' + 'a') : c;
}

/*
 * Copies the font name into ASCII. Other characters become '?'.
 */
static void x11CopyAscii(const cString& name, cSArray<char>& out)
{
    const character* text = name.getBuffer();
    for (uint32 i = 0; i < name.length(); i++)
    {
        long value = (long)text[i];
        out.append(((value >= 0) && (value < 128)) ? (char)value : '?');
    }
}

/*
 * Case-insensitive comparison of 'name' with the ASCII 'candidate'.
 */
static bool x11IsName(const cSArray<char>& name, const char* candidate)
{
    uint32 i = 0;
    for (const char* p = candidate; *p != 0; p++, i++)
    {
        if (i >= name.getSize())
            return false;
        if (x11ToLower(name.getBuffer()[i]) != x11ToLower(*p))
            return false;
    }
    return i == name.getSize();
}

/*
 * Case-insensitive test whether 'name' starts with the ASCII 'prefix'.
 */
static bool x11StartsWithName(const cSArray<char>& name, const char* prefix)
{
    uint32 i = 0;
    for (const char* p = prefix; *p != 0; p++, i++)
    {
        if (i >= name.getSize())
            return false;
        if (x11ToLower(name.getBuffer()[i]) != x11ToLower(*p))
            return false;
    }
    return true;
}

/*
 * Maps a GWS font name to an X core font family:
 *   ""                                  -> helvetica
 *   Arial, Helvetica, Arial MT Black    -> helvetica
 *   Courier New, Courier                -> courier
 *   Times*                              -> times
 *   anything else                       -> the name as is
 */
static void x11MapFamily(const cString& fontName, cSArray<char>& family)
{
    cSArray<char> name;
    x11CopyAscii(fontName, name);

    if (name.getSize() == 0)
        x11AppendString(family, "helvetica");
    else if (x11IsName(name, "arial") || x11IsName(name, "helvetica") ||
             x11IsName(name, "arial mt black"))
        x11AppendString(family, "helvetica");
    else if (x11IsName(name, "courier new") || x11IsName(name, "courier"))
        x11AppendString(family, "courier");
    else if (x11StartsWithName(name, "times"))
        x11AppendString(family, "times");
    else
        x11AppendArray(family, name);
}

/*
 * Builds the XLFD pattern:
 *   -*-<family>-<bold|medium>-<slant>-normal--*-*-*-*-*-*-iso8859-1
 * The pixel size is left open: the size is chosen by the cell height.
 * The result is zero terminated.
 */
static void x11BuildPattern(const cSArray<char>& family,
                            bool bold,
                            char slant,
                            cSArray<char>& pattern)
{
    x11AppendString(pattern, "-*-");
    x11AppendArray(pattern, family);
    x11AppendString(pattern, bold ? "-bold-" : "-medium-");
    pattern.append(slant);
    x11AppendString(pattern, "-normal--*-*-*-*-*-*-iso8859-1");
    pattern.append((char)0);
}

/*
 * Loads the installed font matching 'pattern' whose cell (ascent + descent)
 * is closest to 'height', like the macOS backend which rescales the font so
 * that its cell is the requested height. Returns NULL if nothing matches.
 */
static XFontStruct* x11LoadClosestCell(Display* display,
                                       const cSArray<char>& pattern,
                                       uint32 height)
{
    int count = 0;
    char** names = XListFonts(display, pattern.getBuffer(), 1000, &count);
    if (names == NULL)
        return NULL;

    XFontStruct* best = NULL;
    uint32 bestDelta = 0;
    for (int i = 0; i < count; i++)
    {
        XFontStruct* font = XLoadQueryFont(display, names[i]);
        if (font == NULL)
            continue;

        uint32 cell = (uint32)font->ascent + (uint32)font->descent;
        uint32 delta = (cell > height) ? (cell - height) : (height - cell);
        if ((best == NULL) || (delta < bestDelta))
        {
            if (best != NULL)
                XFreeFont(display, best);
            best = font;
            bestDelta = delta;
        }
        else
        {
            XFreeFont(display, font);
        }
    }
    XFreeFontNames(names);
    return best;
}

/*
 * Loads the font for the family/style with the requested cell height.
 * Italic tries the 'i' slant and then the 'o' slant. Returns NULL if no
 * installed font of this family matches.
 */
static XFontStruct* x11FindFont(Display* display,
                                const cSArray<char>& family,
                                bool bold,
                                bool italic,
                                uint32 height)
{
    const char* slants = italic ? "io" : "r";
    for (const char* s = slants; *s != 0; s++)
    {
        cSArray<char> pattern;
        x11BuildPattern(family, bold, *s, pattern);
        XFontStruct* font = x11LoadClosestCell(display, pattern, height);
        if (font != NULL)
            return font;
    }
    return NULL;
}

XFontStruct* x11LoadFont(const cFont& font)
{
    // One entry per distinct description, never freed. The cache itself is
    // never destroyed either: text can still be measured while global
    // objects are destroyed at exit.
    static cSArray<cX11FontEntry*>& cache = *new cSArray<cX11FontEntry*>();
    for (uint32 i = 0; i < cache.getSize(); i++)
    {
        cX11FontEntry* entry = cache.getBuffer()[i];
        if (entry->m_font == font)
            return entry->m_xfont;
    }

    Display* display = x11Display();
    // The GWS height is the cell height (ascent + descent), see textOut
    uint32 height = (font.tmHeight > 0) ? font.tmHeight : 13;

    cSArray<char> family;
    x11MapFamily(font.tmFontName, family);

    XFontStruct* xfont = x11FindFont(display, family, font.tmBold,
                                     font.tmItalic, height);
    if (xfont == NULL)
    {
        // The family is not installed: use any installed 'fixed' font
        // (every X server has them), closest to the cell height.
        cSArray<char> fixed;
        x11AppendString(fixed, "-*-fixed");
        for (int i = 0; i < 12; i++)
            x11AppendString(fixed, "-*");
        fixed.append((char)0);
        xfont = x11LoadClosestCell(display, fixed, height);
    }
    if (xfont == NULL)
        xfont = XLoadQueryFont(display, "fixed");
    CHECK_MSG(xfont != NULL, "X11Font: Cannot load the 'fixed' font");

    cache.append(new cX11FontEntry(font, xfont));
    return xfont;
}

cFont x11GetDefaultFont()
{
    // Same as the macOS backend: 13 pixels, the default family
    return cFont(13, false, false, XSTL_STRING(""));
}

////////////////////////////////////////////////////////////////////////////
// cX11DC

cX11DC::cX11DC() :
    m_window(NULL),
    m_drawable(None),
    m_gc(NULL),
    m_foreground(GWS_RGB(0, 0, 0)),
    m_background(GWS_RGB(255, 255, 255)),
    m_font(NULL),
    m_fontDesc(x11GetDefaultFont())
{
}

cX11DC* cX11DC::create(cX11Window* window)
{
    CHECK_MSG(window != NULL, "Cannot create a DC for a NULL window");
    window->ensureBackBuffer();
    CHECK_MSG(window->m_backBuffer != None, "Window has no back-buffer");

    cX11DC* dc = new cX11DC();
    dc->m_window   = window;
    dc->m_drawable = window->m_backBuffer;

    Display* display = x11Display();
    dc->m_gc = XCreateGC(display, dc->m_drawable, 0, NULL);
    if (dc->m_gc == NULL)
    {
        delete dc;
        CHECK_MSG(false, "X11DC: Cannot create the graphics context");
    }

#ifdef GWS_X11_PANGOCAIRO
    dc->m_font = NULL;
#else
    dc->m_font = x11LoadFont(dc->m_fontDesc);
    XSetFont(display, dc->m_gc, dc->m_font->fid);
#endif
    return dc;
}

void cX11DC::destroy(cX11DC* dc)
{
    if (dc == NULL)
        return;

    if (dc->m_gc != NULL)
        XFreeGC(x11Display(), dc->m_gc);
#ifdef GWS_X11_PANGOCAIRO
    x11PangoReleaseDC(dc);
#endif
    dc->m_gc = NULL;
    dc->m_font = NULL;
    delete dc;
}

////////////////////////////////////////////////////////////////////////////
// cDcOs

H_DC cDcOs::getDC(const cDisplay& display,
                  H_WND window)
{
    return cX11DC::create(window);
}

void cDcOs::release(const cDisplay& display,
                    H_WND window,
                    H_DC dc)
{
    if (dc == NULL)
        return;

    cX11Window* owner = dc->m_window;
    cX11DC::destroy(dc);

    // The back-buffer changed; the view must be copied to the screen again.
    if (owner != NULL)
        x11WindowNeedsDisplay(owner);
}

void cDcOs::fillRect(const cDisplay& display,
                     H_WND window,
                     H_DC dc,
                     gint x1, gint y1,
                     gint x2, gint y2)
{
    // Like Win32 FillRect: the right and bottom edges are exclusive
    if ((x2 <= x1) || (y2 <= y1))
        return;

#ifdef GWS_X11_PANGOCAIRO
    x11PangoFlushForXlib(dc);
#endif
    XSetForeground(x11Display(), dc->m_gc,
                   x11ColorToPixel(dc->m_foreground));
    XFillRectangle(x11Display(), dc->m_drawable, dc->m_gc,
                   x1, y1, (unsigned int)(x2 - x1), (unsigned int)(y2 - y1));
}

void cDcOs::drawRect(const cDisplay& display,
                     H_WND window,
                     H_DC dc,
                     gint x1, gint y1,
                     gint x2, gint y2)
{
    // Like Win32 FrameRect: a 1 pixel frame drawn inside the rectangle.
    // Built from four filled strips so the pixels are exact.
    if ((x2 <= x1) || (y2 <= y1))
        return;

    cDcOs::fillRect(display, window, dc, x1, y1, x2, y1 + 1);      // top
    cDcOs::fillRect(display, window, dc, x1, y2 - 1, x2, y2);      // bottom
    cDcOs::fillRect(display, window, dc, x1, y1, x1 + 1, y2);      // left
    cDcOs::fillRect(display, window, dc, x2 - 1, y1, x2, y2);      // right
}

void cDcOs::line(const cDisplay& display,
                 H_WND window,
                 H_DC dc,
                 gint x1, gint y1,
                 gint x2, gint y2)
{
    // Horizontal and vertical lines are exact pixel runs. Like Win32 LineTo()
    // the end point is not drawn.
    if (y1 == y2)
    {
        if (x1 < x2)
            cDcOs::fillRect(display, window, dc, x1, y1, x2, y1 + 1);
        else if (x1 > x2)
            cDcOs::fillRect(display, window, dc, x2 + 1, y1, x1 + 1, y1 + 1);
        return;
    }
    if (x1 == x2)
    {
        if (y1 < y2)
            cDcOs::fillRect(display, window, dc, x1, y1, x1 + 1, y2);
        else
            cDcOs::fillRect(display, window, dc, x1, y2 + 1, x1 + 1, y1 + 1);
        return;
    }

    // Diagonal lines: 1 pixel wide (line width 0), both end points drawn
#ifdef GWS_X11_PANGOCAIRO
    x11PangoFlushForXlib(dc);
#endif
    XSetForeground(x11Display(), dc->m_gc,
                   x11ColorToPixel(dc->m_foreground));
    XDrawLine(x11Display(), dc->m_drawable, dc->m_gc, x1, y1, x2, y2);
}

void cDcOs::textOut(const cDisplay& display,
                    H_WND window,
                    H_DC dc,
                    gint x,
                    gint y,
                    const character* message,
                    uint len)
{
#ifdef GWS_X11_PANGOCAIRO
    if (x11PangoTextOut(dc, x, y, message, len, dc->m_fontDesc, true))
        return;
    x11EnsureCoreFont(dc);
#endif
    cSArray<char> text;
    x11ConvertText(message, len, text);
    if (text.getSize() == 0)
        return;

    const XFontStruct* font = dc->m_font;
    const guint ascent = (guint)font->ascent;
    const guint height = ascent + (guint)font->descent;
    const int width = XTextWidth(dc->m_font, text.getBuffer(),
                                 (int)text.getSize());

    // The background is painted behind the text box (OPAQUE mode)
    if (width > 0)
        x11FillBox(dc, x, y, (guint)width, height, dc->m_background);
    x11DrawText(dc, x, y + (gint)ascent, text);
}

void cDcOs::transTextOut(const cDisplay&  display,
                         H_WND            window,
                         H_DC             dc,
                         gint             x,
                         gint             y,
                         const character* message,
                         uint             len)
{
#ifdef GWS_X11_PANGOCAIRO
    if (x11PangoTextOut(dc, x, y, message, len, dc->m_fontDesc, false))
        return;
    x11EnsureCoreFont(dc);
#endif
    cSArray<char> text;
    x11ConvertText(message, len, text);
    if (text.getSize() == 0)
        return;

    x11DrawText(dc, x, y + (gint)dc->m_font->ascent, text);
}

void cDcOs::setForegroundColor(const cDisplay& display,
                               H_WND           window,
                               H_DC            dc,
                               const cColor&   color)
{
    dc->m_foreground = color.m_color;
}

void cDcOs::setBackgroundColor(const cDisplay& display,
                               H_WND           window,
                               H_DC            dc,
                               const cColor&   color)
{
    dc->m_background = color.m_color;
}

guint cDcOs::getTextWidth(const cDisplay&  display,
                          H_WND            window,
                          H_DC             dc,
                          const character* text,
                          uint             length,
                          const cFont&     font)
{
#ifdef GWS_X11_PANGOCAIRO
    cX11PangoDCEntry* entry = x11PangoGetEntry(dc, true);
    if (entry != NULL)
    {
        cSArray<char> utf8;
        if (x11PangoSetText(entry, text, length, font, utf8))
        {
            if (utf8.getSize() == 0)
                return 0;
            gint width = 0;
            gint layoutHeight = 0;
            pango_layout_get_pixel_size(entry->m_layout, &width, &layoutHeight);
            (void)layoutHeight;
            return (width > 0) ? (guint)width : 0;
        }
    }
#endif
    XFontStruct* xfont = x11LoadFont(font);
    cSArray<char> bytes;
    x11ConvertText(text, length, bytes);
    if (bytes.getSize() == 0)
        return 0;

    return (guint)XTextWidth(xfont, bytes.getBuffer(), (int)bytes.getSize());
}

guint cDcOs::getTextHeight(const cDisplay&  display,
                           H_WND            window,
                           H_DC             dc,
                           const character* text,
                           uint             length,
                           const cFont&     font)
{
#ifdef GWS_X11_PANGOCAIRO
    cX11PangoDCEntry* entry = x11PangoGetEntry(dc, true);
    if (entry != NULL)
    {
        guint ascent = 0;
        guint descent = 0;
        x11PangoGetMetrics(entry, font, ascent, descent);
        return ascent + descent;
    }
#endif
    const XFontStruct* xfont = x11LoadFont(font);
    return (guint)xfont->ascent + (guint)xfont->descent;
}

guint cDcOs::getTextAscent(const cDisplay& display,
                           H_WND           window,
                           H_DC            dc,
                           const cFont&    font)
{
#ifdef GWS_X11_PANGOCAIRO
    cX11PangoDCEntry* entry = x11PangoGetEntry(dc, true);
    if (entry != NULL)
    {
        guint ascent = 0;
        guint descent = 0;
        x11PangoGetMetrics(entry, font, ascent, descent);
        return ascent;
    }
#endif
    return (guint)x11LoadFont(font)->ascent;
}

guint cDcOs::getTextDescent(const cDisplay& display,
                            H_WND           window,
                            H_DC            dc,
                            const cFont&    font)
{
#ifdef GWS_X11_PANGOCAIRO
    cX11PangoDCEntry* entry = x11PangoGetEntry(dc, true);
    if (entry != NULL)
    {
        guint ascent = 0;
        guint descent = 0;
        x11PangoGetMetrics(entry, font, ascent, descent);
        return descent;
    }
#endif
    return (guint)x11LoadFont(font)->descent;
}

void cDcOs::draw(const cDisplay& display,
                 H_WND window,
                 H_DC dc,
                 gint x,
                 gint y,
                 cPixmap& pixmap)
{
    PixmapImplementation* impl = pixmap.m_id.getPointer();
    if (impl == NULL)
        return;

#ifdef GWS_X11_PANGOCAIRO
    x11PangoFlushForXlib(dc);
#endif
    x11PixmapCopy(impl, dc->m_drawable, dc->m_gc, x, y);
}

void cDcOs::draw(const cDisplay& display,
                 H_WND window,
                 H_DC dc,
                 const cRect& region,
                 cPixmap& pixmap)
{
    PixmapImplementation* impl = pixmap.m_id.getPointer();
    if (impl == NULL)
        return;

#ifdef GWS_X11_PANGOCAIRO
    x11PangoFlushForXlib(dc);
#endif
    x11PixmapCopyScaled(impl, dc->m_drawable, dc->m_gc, region);
}

void cDcOs::setFont(const cDisplay& display,
                    H_WND window,
                    H_DC dc,
                    const cFont& font)
{
#ifdef GWS_X11_PANGOCAIRO
    dc->m_fontDesc = font;
    dc->m_font = NULL;
    if (x11PangoGetEntry(dc, true) != NULL)
        return;
#endif
    XFontStruct* xfont = x11LoadFont(font);
    CHECK_MSG(xfont != NULL, "X11DC: Cannot load new font");

    dc->m_font = xfont;
    dc->m_fontDesc = font;
    XSetFont(x11Display(), dc->m_gc, xfont->fid);
}
