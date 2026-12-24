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

#ifndef __TBA_STL_GWS_IMAGEFONT_H
#define __TBA_STL_GWS_IMAGEFONT_H

/*
 * imageFont.h
 *
 * Fonts for image surfaces: cGwsImageFont, a text font
 * realized by the Vision bitmap font engine (Include/Vision/font/).
 *
 * Relation to the other font classes:
 *  - cFont (GWS/font.h) is the X description record of the legacy cWnd widgets
 *    (core X fonts, XLoadQueryFont). It is untouched and stays for them.
 *  - cGwsImageFont is a separate class: a reference to one realized cRasterFont
 *    of the process-wide Vision catalog, used for drawing on a cRasterSurface
 *    (cImageSurfaceWindow::getRaster(), the image backend, any raster).
 *    It is not a subclass of cFont and it does not talk to any window system.
 *
 * The catalog: one cFontCatalog per process, shared by every cGwsImageFont.
 * It is created on the first use, never by a global constructor. Its font path is
 * the one of setFontPath() when the program called it, else VISION_FONT_PATH
 * (cFontCatalog::addDefaults); the built-in fallback font is always present.
 * setFontPath() drops the shared catalog; fonts created before keep working
 * (they hold their own cRasterFont), new ones use the new catalog.
 *
 * Sizes follow LOGFONT: height > 0 is the cell height in pixels, height < 0 the
 * character height, 0 the default size. Colors are 0x00BBGGRR (GWS_RGB).
 * Everything is drawn by the Vision text engine (rasterExtTextOut), so the
 * pixels equal a direct Vision call with the same state.
 *
 * Threading: the same as the rest of GWS (one thread).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "xStl/data/utf16.h"
#include "Vision/font/fontTypes.h"
#include "Vision/font/fontInstance.h"
#include "Vision/font/fontText.h"
#include "Vision/font/fontCatalog.h"
#include "Vision/raster/rasterSurface.h"
#include "Vision/raster/rasterTypes.h"
#include "GWS/color.h"

/*
 * class cGwsTextStyle
 *
 * How text is drawn: the colors (0x00BBGGRR), the background mode, the text
 * alignment (RASTER_TA_* bits, TA_TOP | TA_LEFT by default) and an optional
 * clip rectangle (surface coordinates; the text is drawn only inside it, and
 * the opaque background is limited to it too).
 */
class cGwsTextStyle
{
public:
    cGwsTextStyle() : textColor(GWS_RGB(0, 0, 0)), bkColor(GWS_RGB(255, 255, 255)),
        opaque(false), align(RASTER_TA_LEFT | RASTER_TA_TOP),
        hasClip(false) {}

    // The text color (SetTextColor)
    uint32 textColor;
    // The background color (SetBkColor), used when opaque
    uint32 bkColor;
    // true: OPAQUE background mode (the text box is filled with bkColor)
    bool opaque;
    // RASTER_TA_* bits (SetTextAlign)
    uint32 align;
    // Clip the text to 'clip' (ETO_CLIPPED) when hasClip
    bool hasClip;
    cRasterRect clip;
};

/*
 * class cGwsImageFont
 *
 * Implemented in Source/GWS/imageFont.cpp (portable: no window system, no OS calls).
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cGwsImageFont
{
public:
    // An invalid (empty) font: every measure is 0 and every draw does nothing.
    cGwsImageFont();

    ////////////////////////////////////////////////////////////////////////
    // The process-wide catalog

    /*
     * Set the font search path (entries separated by ':' or ';', as
     * cFontCatalog::addSearchPath) for the shared catalog. The built-in
     * fallback is always added. An empty path gives the built-in font only.
     * Drops the shared catalog; it is rebuilt lazily by the next create().
     */
    static void setFontPath(const cString& path);

    /*
     * Forget the configured path (back to VISION_FONT_PATH or the Xorg
     * defaults) and drop the shared catalog.
     */
    static void resetFontPath();

    /*
     * The shared catalog, created on the first call (reads the font directories
     * then). A malformed font file of the path is not an error: the catalog then
     * holds the built-in font only. Not thread-safe (see Threading above).
     */
    static cFontCatalog& getCatalog();

    ////////////////////////////////////////////////////////////////////////
    // Creation

    /*
     * Select the font of a LOGFONT-like request (CreateFontIndirect rules).
     * Returns false only when the catalog is empty
     * (it never is: the built-in font is always there). A previous font of this
     * object is replaced.
     */
    bool createFromLogFont(const cFontLogFont& logFont);

    /*
     * Select a font by face name, size, weight and slant:
     * face - the face ("Helvetica", "Times New Roman", "Courier New", "Arial", ...)
     * height - LOGFONT lfHeight (cell height > 0, character height < 0, 0 default)
     * bold - weight RASTER_FW_BOLD (700) instead of RASTER_FW_NORMAL (400)
     * italic - slant
     */
    bool create(const cString& face, int32 height, bool bold, bool italic);

    // Drop the font (the object becomes invalid).
    void destroy();

    // true when a font is selected.
    bool isValid() const { return !m_font.isEmpty(); }

    // The realized font (NULL when invalid), shared with the catalog.
    const cSmartPtr<cRasterFont>& getRasterFont() const { return m_font; }

    ////////////////////////////////////////////////////////////////////////
    // Measuring (GetTextMetrics, GetTextExtentPoint32)

    // The TEXTMETRIC of the font (all zero when invalid).
    cFontMetrics getMetrics() const;

    // The face name (GetTextFace); empty when invalid.
    cString getFaceName() const;

    /*
     * The width and height of a UTF-16 string (GetTextExtentPoint32). Returns
     * false (0, 0) for an invalid font.
     */
    bool getTextExtent(const char16* text, uint32 count, int32& width, int32& height) const;

    // The advance of one Unicode character (GetCharWidth32); 0 when invalid.
    int32 getCharWidth(uint32 unicode) const;

    ////////////////////////////////////////////////////////////////////////
    // Drawing

    /*
     * TextOut / ExtTextOut on 'dst' at (x, y) in the style 'style': background
     * (opaque mode), the glyphs in the text color, clipped by the surface clip list
     * and by style.clip. Returns false for an invalid font. The alignment of
     * style.align applies to (x, y).
     */
    bool drawText(cRasterSurface& dst, int32 x, int32 y,
                  const char16* text, uint32 count,
                  const cGwsTextStyle& style) const;

    // The same with a cString16 (UTF-16).
    bool drawText(cRasterSurface& dst, int32 x, int32 y,
                  const cString16& text, const cGwsTextStyle& style) const;

private:
    // Build the Vision text state of this font for the surface 'dst' and the style.
    cRasterTextState makeState(const cRasterSurface& dst, const cGwsTextStyle& style) const;

    cSmartPtr<cRasterFont> m_font;
};

#endif // __TBA_STL_GWS_IMAGEFONT_H
