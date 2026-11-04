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
 * Fonts are X core fonts (XLFD). Core fonts are Latin-1 (ISO 8859-1): code
 * points 0..255 are drawn as is, any other character is drawn as '?'.
 * There is no Unicode text on this backend; use a Xft/Unicode backend for it.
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
 * are copied, every other character becomes '?'. 'character' is 32 bits on
 * Unix (wchar_t), or 8 bits when XSTL_UNICODE is not defined.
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

    Display* display = x11Display();
    XSetFont(display, dc->m_gc, dc->m_font->fid);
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

    dc->m_font = x11LoadFont(dc->m_fontDesc);
    XSetFont(display, dc->m_gc, dc->m_font->fid);
    return dc;
}

void cX11DC::destroy(cX11DC* dc)
{
    if (dc == NULL)
        return;

    if (dc->m_gc != NULL)
        XFreeGC(x11Display(), dc->m_gc);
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
    const XFontStruct* xfont = x11LoadFont(font);
    return (guint)xfont->ascent + (guint)xfont->descent;
}

guint cDcOs::getTextAscent(const cDisplay& display,
                           H_WND           window,
                           H_DC            dc,
                           const cFont&    font)
{
    return (guint)x11LoadFont(font)->ascent;
}

guint cDcOs::getTextDescent(const cDisplay& display,
                            H_WND           window,
                            H_DC            dc,
                            const cFont&    font)
{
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

    x11PixmapCopyScaled(impl, dc->m_drawable, dc->m_gc, region);
}

void cDcOs::setFont(const cDisplay& display,
                    H_WND window,
                    H_DC dc,
                    const cFont& font)
{
    XFontStruct* xfont = x11LoadFont(font);
    CHECK_MSG(xfont != NULL, "X11DC: Cannot load new font");

    dc->m_font = xfont;
    dc->m_fontDesc = font;
    XSetFont(x11Display(), dc->m_gc, xfont->fid);
}
