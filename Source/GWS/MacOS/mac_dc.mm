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

// The first include must be macInternal.h (it includes macSystem.h, which
// loads the Apple SDK before xStl/types.h).
#include "GWS/MacOS/macInternal.h"
#include "GWS/gwsPrecompiled.h"
/*
 * mac_dc.mm
 *
 * macOS (CoreGraphics + CoreText) implementation of the DC functions, the
 * cMacDC object behind H_DC and the font helpers.
 *
 * Coordinates: every drawing goes to the window back-buffer (see
 * macInternal.h). Its CTM is upper-left origin, so the GWS coordinates are
 * used as-is. Because the CTM is flipped, text and images are flipped
 * locally before being drawn.
 *
 * Pixel semantics follow the Win32 GDI implementation (WindowsOS/dc_os.cpp):
 *   - fillRect() excludes the right and bottom edges (FillRect).
 *   - drawRect() draws the 1 pixel frame inside the rectangle (FrameRect).
 *   - line() excludes the end point (LineTo) for horizontal/vertical lines.
 *   - textOut() fills the text box with the background color.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "xStl/except/assert.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/font.h"
#include "GWS/rect.h"
#include "GWS/point.h"
#include "GWS/color.h"
#include "GWS/pixmap.h"
#include "GWS/dcOs.h"
#include "GWS/MacOS/macInternal.h"

////////////////////////////////////////////////////////////////////////////
// Private helpers

/*
 * Round a non-negative value up to a whole number of pixels.
 */
static guint macRoundUp(CGFloat value)
{
    guint result = (guint)value;
    if ((CGFloat)result < value)
        result++;
    return result;
}

/*
 * Convert a GWS string into a CFString. The caller owns the result.
 * 'character' is wchar_t (4 bytes) on macOS, but the other widths are
 * handled too.
 */
static CFStringRef macCreateString(const character* text, uint length)
{
    if ((text == NULL) || (length == 0))
        return CFStringCreateWithCString(kCFAllocatorDefault, "",
                                         kCFStringEncodingUTF8);

    CFStringEncoding encoding;
    // macOS is little endian (arm64 and x86_64): wchar_t is UTF-32LE
    if (sizeof(character) == 4)
        encoding = kCFStringEncodingUTF32LE;
    else if (sizeof(character) == 2)
        encoding = kCFStringEncodingUTF16LE;
    else
        encoding = kCFStringEncodingWindowsLatin1;

    CFStringRef result = CFStringCreateWithBytes(kCFAllocatorDefault,
                                                 (const UInt8*)text,
                                                 length * sizeof(character),
                                                 encoding,
                                                 false);
    CHECK_MSG(result != NULL, "Cannot convert the text into a CFString");
    return result;
}

////////////////////////////////////////////////////////////////////////////
// The named font

/*
 * Create a CoreText font named 'name' (or the system UI font when the name
 * is empty or unknown) with the given point size.
 */
static CTFontRef macCreateBaseFont(const cString& name, CGFloat size)
{
    CTFontRef font = NULL;
    if (name.length() > 0)
    {
        CFStringRef fontName = macCreateString(name.getBuffer(), name.length());
        font = CTFontCreateWithName(fontName, size, NULL);
        CFRelease(fontName);
    }
    if (font == NULL)
        font = CTFontCreateUIFontForLanguage(kCTFontUIFontSystem, size, NULL);
    return font;
}

/*
 * Create a single line of text with 'font', which is the CoreText font of
 * 'description'. The caller owns the result.
 */
static CTLineRef macCreateLine(const cFont& description,
                               CTFontRef font,
                               const character* text,
                               uint length)
{
    CFStringRef string = macCreateString(text, length);

    const cFontStack* stack = description.tmStack.getPointer();
    if (stack != NULL)
    {
        // The stack's characters which no choice serves use the named font.
        cFont named(description);
        named.tmStack = cSmartPtr<cFontStack>();
        CTFontRef fallback = macCreateBaseFont(named.tmFontName, CTFontGetSize(font));
        CTLineRef line = macCreateStackLine(*stack, fallback, string);
        CFRelease(fallback);
        CFRelease(string);
        return line;
    }

    const void* keys[]   = { kCTFontAttributeName, kCTForegroundColorFromContextAttributeName };
    const void* values[] = { font, kCFBooleanTrue };
    CFDictionaryRef attributes =
        CFDictionaryCreate(kCFAllocatorDefault, keys, values, 2,
                           &kCFTypeDictionaryKeyCallBacks,
                           &kCFTypeDictionaryValueCallBacks);

    CFAttributedStringRef attributed =
        CFAttributedStringCreate(kCFAllocatorDefault, string, attributes);
    CTLineRef line = CTLineCreateWithAttributedString(attributed);

    CFRelease(attributed);
    CFRelease(attributes);
    CFRelease(string);
    return line;
}

/*
 * Width in pixels of a line (rounded up).
 */
static guint macLineWidth(CTLineRef line)
{
    CGFloat width = CTLineGetTypographicBounds(line, NULL, NULL, NULL);
    return macRoundUp(width);
}

/*
 * Ascent and descent of 'font' in whole pixels (like TEXTMETRIC on Win32).
 */
static guint macFontAscent(CTFontRef font)
{
    return macRoundUp(CTFontGetAscent(font));
}

static guint macFontDescent(CTFontRef font)
{
    return macRoundUp(CTFontGetDescent(font));
}

/*
 * Set both the fill and the stroke color of the context.
 */
static void macSetColor(CGContextRef context, pixelFormat color)
{
    CGFloat red, green, blue;
    macColorToRGB(color, red, green, blue);
    CGContextSetRGBFillColor(context, red, green, blue, 1.0);
    CGContextSetRGBStrokeColor(context, red, green, blue, 1.0);
}

/*
 * Draw 'line' with its origin at (x, baselineY). The context CTM is flipped
 * (upper-left origin), so the text matrix is flipped back to get upright
 * glyphs. The graphics state is preserved.
 */
static void macDrawLine(cMacDC* dc, CTLineRef line, gint x, gint baselineY)
{
    CGContextRef context = dc->m_context;

    CGContextSaveGState(context);
    macSetColor(context, dc->m_foreground);
    CGContextSetShouldAntialias(context, true);
    CGContextSetTextMatrix(context, CGAffineTransformMakeScale(1.0, -1.0));
    CGContextSetTextPosition(context, x, baselineY);
    CTLineDraw(line, context);
    CGContextRestoreGState(context);
}

/*
 * Draw a CGImage of 'width' x 'height' GWS units at (x, y). The CTM is
 * flipped (upper-left origin), so the image is flipped back to be upright.
 */
static void macDrawImage(CGContextRef context,
                         CGImageRef image,
                         gint x, gint y,
                         CGFloat width, CGFloat height)
{
    CGContextSaveGState(context);
    CGContextTranslateCTM(context, x, y + height);
    CGContextScaleCTM(context, 1.0, -1.0);
    CGContextSetInterpolationQuality(context, kCGInterpolationNone);
    CGContextDrawImage(context, CGRectMake(0, 0, width, height), image);
    CGContextRestoreGState(context);
}

////////////////////////////////////////////////////////////////////////////
// Fonts

cFont macGetDefaultFont()
{
    // The system UI font, 13 pixels high
    return cFont(13, false, false, XSTL_STRING(""));
}

CTFontRef macCreateFont(const cFont& font)
{
    CGFloat height = (font.tmHeight > 0) ? (CGFloat)font.tmHeight : 13.0;

    // A stack's metrics are those of its first font. Its size is the em when
    // it says so.
    const cFontStack* stack = font.tmStack.getPointer();
    if ((stack != NULL) && stack->emSize)
    {
        CTFontRef primary = macCreatePrimaryFont(*stack, height);
        if (primary != NULL)
            return primary;
    }

    // The GWS height is the cell height (ascent + descent) like Win32. Scale
    // the point size so the cell of the font is 'height' pixels.
    CTFontRef measure = macCreateBaseFont(font.tmFontName, height);
    guint cell = macFontAscent(measure) + macFontDescent(measure);
    CFRelease(measure);

    CGFloat size = height;
    if (cell > 0)
        size = height * height / (CGFloat)cell;

    if (stack != NULL)
    {
        CTFontRef primary = macCreatePrimaryFont(*stack, stack->emSize ? height : size);
        if (primary != NULL)
            return primary;
        if (stack->emSize)
            size = height;
    }

    CTFontRef result = macCreateBaseFont(font.tmFontName, size);

    // Bold and italic traits
    CTFontSymbolicTraits traits = 0;
    if (font.tmBold)
        traits |= kCTFontBoldTrait;
    if (font.tmItalic)
        traits |= kCTFontItalicTrait;
    if (traits != 0)
    {
        CTFontRef styled =
            CTFontCreateCopyWithSymbolicTraits(result, size, NULL,
                                               traits, traits);
        if (styled != NULL)
        {
            CFRelease(result);
            result = styled;
        }
    }
    return result;
}

////////////////////////////////////////////////////////////////////////////
// cMacDC

cMacDC::cMacDC() :
    m_window(NULL),
    m_context(NULL),
    m_foreground(GWS_RGB(0, 0, 0)),
    m_background(GWS_RGB(255, 255, 255)),
    m_font(NULL),
    m_fontDesc(macGetDefaultFont())
{
}

cMacDC* cMacDC::create(cMacWindow* window)
{
    CHECK_MSG(window != NULL, "Cannot create a DC for a NULL window");
    window->ensureBackBuffer();
    CHECK_MSG(window->m_backBuffer != NULL, "Window has no back-buffer");

    cMacDC* dc = new cMacDC();
    dc->m_window  = window;
    // Retained: the window replaces its back-buffer when the view is resized,
    // which must not invalidate a DC that is still in use (see destroy()).
    dc->m_context = CGContextRetain(window->m_backBuffer);
    CGContextSaveGState(dc->m_context);

    // Win32 GDI draws shapes without anti-aliasing; text keeps it.
    CGContextSetShouldAntialias(dc->m_context, false);

    dc->m_font = macCreateFont(dc->m_fontDesc);
    return dc;
}

void cMacDC::destroy(cMacDC* dc)
{
    if (dc == NULL)
        return;

    // Only the retained context is used here: the window may be gone already
    if (dc->m_context != NULL)
    {
        CGContextRestoreGState(dc->m_context);
        CGContextRelease(dc->m_context);
        dc->m_context = NULL;
    }
    if (dc->m_font != NULL)
        CFRelease(dc->m_font);
    dc->m_font = NULL;
    delete dc;
}

////////////////////////////////////////////////////////////////////////////
// cDcOs

H_DC cDcOs::getDC(const cDisplay& display,
                  H_WND window)
{
    return cMacDC::create(window);
}

void cDcOs::release(const cDisplay& display,
                    H_WND window,
                    H_DC dc)
{
    if (dc == NULL)
        return;

    cMacWindow* owner = dc->m_window;
    cMacDC::destroy(dc);

    // The back-buffer changed; the view must be blitted again.
    if (owner != NULL)
        macWindowNeedsDisplay(owner);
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

    macSetColor(dc->m_context, dc->m_foreground);
    CGContextFillRect(dc->m_context,
                      CGRectMake(x1, y1, x2 - x1, y2 - y1));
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

    // Diagonal lines: 1 pixel wide, pixel centers, no anti-aliasing
    CGContextRef context = dc->m_context;
    macSetColor(context, dc->m_foreground);
    CGContextSetLineWidth(context, 1.0);
    CGContextSetLineCap(context, kCGLineCapButt);
    CGContextBeginPath(context);
    CGContextMoveToPoint(context, x1 + 0.5, y1 + 0.5);
    CGContextAddLineToPoint(context, x2 + 0.5, y2 + 0.5);
    CGContextStrokePath(context);
}

void cDcOs::textOut(const cDisplay& display,
                    H_WND window,
                    H_DC dc,
                    gint x,
                    gint y,
                    const character* message,
                    uint len)
{
    CTLineRef line = macCreateLine(dc->m_fontDesc, dc->m_font, message, len);
    guint width = macLineWidth(line);
    guint ascent = macFontAscent(dc->m_font);
    guint height = ascent + macFontDescent(dc->m_font);

    // The background is painted behind the text box (OPAQUE mode)
    if (width > 0)
    {
        macSetColor(dc->m_context, dc->m_background);
        CGContextFillRect(dc->m_context,
                          CGRectMake(x, y, width, height));
    }
    macDrawLine(dc, line, x, y + ascent);

    CFRelease(line);
}

void cDcOs::transTextOut(const cDisplay&  display,
                         H_WND            window,
                         H_DC             dc,
                         gint             x,
                         gint             y,
                         const character* message,
                         uint             len)
{
    CTLineRef line = macCreateLine(dc->m_fontDesc, dc->m_font, message, len);
    guint ascent = macFontAscent(dc->m_font);

    macDrawLine(dc, line, x, y + ascent);

    CFRelease(line);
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
    CTFontRef ctFont = macCreateFont(font);
    CTLineRef line = macCreateLine(font, ctFont, text, length);
    guint width = macLineWidth(line);

    CFRelease(line);
    CFRelease(ctFont);
    return width;
}

guint cDcOs::getTextHeight(const cDisplay&  display,
                           H_WND            window,
                           H_DC             dc,
                           const character* text,
                           uint             length,
                           const cFont&     font)
{
    CTFontRef ctFont = macCreateFont(font);
    guint height = macFontAscent(ctFont) + macFontDescent(ctFont);

    CFRelease(ctFont);
    return height;
}

guint cDcOs::getTextAscent(const cDisplay& display,
                           H_WND           window,
                           H_DC            dc,
                           const cFont&    font)
{
    CTFontRef ctFont = macCreateFont(font);
    guint ascent = macFontAscent(ctFont);

    CFRelease(ctFont);
    return ascent;
}

guint cDcOs::getTextDescent(const cDisplay& display,
                            H_WND           window,
                            H_DC            dc,
                            const cFont&    font)
{
    CTFontRef ctFont = macCreateFont(font);
    guint descent = macFontDescent(ctFont);

    CFRelease(ctFont);
    return descent;
}

void cDcOs::draw(const cDisplay& display,
                 H_WND window,
                 H_DC dc,
                 gint x,
                 gint y,
                 cPixmap& pixmap)
{
    PixmapImplementation* impl = pixmap.m_id.getPointer();
    if ((impl == NULL) || (impl->m_cgImage == NULL))
        return;

    macDrawImage(dc->m_context, (CGImageRef)impl->m_cgImage, x, y,
                 impl->m_width, impl->m_height);
}

void cDcOs::draw(const cDisplay& display,
                 H_WND window,
                 H_DC dc,
                 const cRect& region,
                 cPixmap& pixmap)
{
    PixmapImplementation* impl = pixmap.m_id.getPointer();
    if ((impl == NULL) || (impl->m_cgImage == NULL))
        return;

    macDrawImage(dc->m_context, (CGImageRef)impl->m_cgImage,
                 region.getUpperLeftX(), region.getUpperLeftY(),
                 region.getWidth(), region.getHeight());
}

void cDcOs::setFont(const cDisplay& display,
                    H_WND window,
                    H_DC dc,
                    const cFont& font)
{
    CTFontRef ctFont = macCreateFont(font);
    CHECK_MSG(ctFont != NULL, "MacDC: Cannot load new font");

    if (dc->m_font != NULL)
        CFRelease(dc->m_font);
    dc->m_font = ctFont;
    dc->m_fontDesc = font;
}
