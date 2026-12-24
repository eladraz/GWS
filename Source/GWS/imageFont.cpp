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
 * imageFont.cpp
 *
 * Implementation of cGwsImageFont: the process-wide Vision
 * font catalog and the drawing/measuring calls of the Vision text engine.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/utf16.h"
#include "xStl/data/smartptr.h"
#include "Vision/font/fontTypes.h"
#include "Vision/font/fontInstance.h"
#include "Vision/font/fontCatalog.h"
#include "Vision/font/fontText.h"
#include "Vision/raster/rasterSurface.h"
#include "GWS/color.h"
#include "GWS/imageFont.h"

// The shared catalog and the configured path. Both are zero (NULL) before the
// first use: no global constructor runs and no file is read at load time.
static cFontCatalog* g_fontCatalog = NULL;
static cString* g_fontPath = NULL;

// Drop the shared catalog; the next getCatalog() builds a new one.
static void dropCatalog()
{
    delete g_fontCatalog;
    g_fontCatalog = NULL;
}

void cGwsImageFont::setFontPath(const cString& path)
{
    if (g_fontPath == NULL)
        g_fontPath = new cString(path);
    else
        *g_fontPath = path;
    dropCatalog();
}

void cGwsImageFont::resetFontPath()
{
    delete g_fontPath;
    g_fontPath = NULL;
    dropCatalog();
}

cFontCatalog& cGwsImageFont::getCatalog()
{
    if (g_fontCatalog == NULL)
    {
        cFontCatalog* catalog = new cFontCatalog();
        try
        {
            if (g_fontPath != NULL)
            {
                catalog->addSearchPath(*g_fontPath);
                catalog->addBuiltin();
            }
            else
            {
                catalog->addDefaults();
            }
        }
        catch (...)
        {
            // A malformed font file or directory: fall back to the built-in font
            // alone, so that creating a font never fails (the catalog is never empty).
            delete catalog;
            catalog = new cFontCatalog();
            try
            {
                catalog->addBuiltin();
            }
            catch (...)
            {
                delete catalog;
                throw;
            }
        }
        g_fontCatalog = catalog;
    }
    return *g_fontCatalog;
}

cGwsImageFont::cGwsImageFont()
{
}

bool cGwsImageFont::createFromLogFont(const cFontLogFont& logFont)
{
    cSmartPtr<cRasterFont> font = getCatalog().createFont(logFont);
    m_font = font;
    return !m_font.isEmpty();
}

bool cGwsImageFont::create(const cString& face, int32 height, bool bold, bool italic)
{
    cFontLogFont logFont;
    logFont.lfHeight = height;
    logFont.lfWeight = bold ? RASTER_FW_BOLD : RASTER_FW_NORMAL;
    logFont.lfItalic = italic;
    logFont.lfFaceName = face;
    return createFromLogFont(logFont);
}

void cGwsImageFont::destroy()
{
    m_font = cSmartPtr<cRasterFont>();
}

cFontMetrics cGwsImageFont::getMetrics() const
{
    if (m_font.isEmpty())
        return cFontMetrics();
    return m_font->getMetrics();
}

cString cGwsImageFont::getFaceName() const
{
    if (m_font.isEmpty())
        return cString();
    return m_font->getFaceName();
}

bool cGwsImageFont::getTextExtent(const char16* text, uint32 count,
                                  int32& width, int32& height) const
{
    cRasterTextState state;
    state.font = m_font;
    return rasterGetTextExtent(state, text, count, width, height);
}

int32 cGwsImageFont::getCharWidth(uint32 unicode) const
{
    if (m_font.isEmpty())
        return 0;
    int32 width = 0;
    if (!rasterGetCharWidths(*m_font, unicode, unicode, &width))
        return 0;
    return width;
}

cRasterTextState cGwsImageFont::makeState(const cRasterSurface& dst,
                                          const cGwsTextStyle& style) const
{
    cRasterTextState state;
    state.font = m_font;
    state.textPixel = dst.pixelFromRGB(GWS_GET_RED(style.textColor),
                                       GWS_GET_GREEN(style.textColor),
                                       GWS_GET_BLUE(style.textColor));
    state.bkPixel = dst.pixelFromRGB(GWS_GET_RED(style.bkColor),
                                     GWS_GET_GREEN(style.bkColor),
                                     GWS_GET_BLUE(style.bkColor));
    state.bkMode = style.opaque ? RASTER_TEXT_OPAQUE : RASTER_TEXT_TRANSPARENT;
    state.align = style.align;
    return state;
}

bool cGwsImageFont::drawText(cRasterSurface& dst, int32 x, int32 y,
                             const char16* text, uint32 count,
                             const cGwsTextStyle& style) const
{
    if (m_font.isEmpty())
        return false;
    cRasterTextState state = makeState(dst, style);
    uint32 options = 0;
    const cRasterRect* clip = NULL;
    if (style.hasClip)
    {
        options |= RASTER_ETO_CLIPPED;
        clip = &style.clip;
    }
    return rasterExtTextOut(dst, state, x, y, options, clip, text, count);
}

bool cGwsImageFont::drawText(cRasterSurface& dst, int32 x, int32 y,
                             const cString16& text, const cGwsTextStyle& style) const
{
    return drawText(dst, x, y, text.getBuffer(), text.length(), style);
}
