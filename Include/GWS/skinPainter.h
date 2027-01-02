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
#ifndef __TBA_STL_GWS_SKIN_PAINTER_H
#define __TBA_STL_GWS_SKIN_PAINTER_H

/*
 * skinPainter.h
 *
 * The skin interface of the painters. Every skin (the Motif look,
 * the Windows 95 classic look) is a cSkinPainter: the same painter and layout calls with
 * the same arguments, the same struct vocabulary (skinPaintTypes.h), and its own palette and
 * metrics. A window server holds one painter per context and calls it through this interface.
 * The pixel rules of each skin are in its painters and its tests.
 *
 * The palette and metrics containers are shared by every skin (cMotifPalette, cMotifMetrics);
 * gwsSkinDefaults() fills them for a skin. The painters are const: all state is in the palette,
 * the metrics and the arguments.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/utf16.h"
#include "Vision/raster/rasterTypes.h"
#include "Vision/raster/rasterSurface.h"
#include "GWS/skinDC.h"
#include "GWS/skinPaintTypes.h"
#include "GWS/skinFrame.h"
#include "GWS/MotifStyle/motifPalette.h"
#include "GWS/MotifStyle/motifMetrics.h"

// The skins. The values are stable (gwsSkinName() gives their names).
enum eGwsSkinKind
{
    GWS_SKIN_MOTIF = 0,
    GWS_SKIN_WIN95 = 1,
    GWS_SKIN_BORLAND = 2,
    GWS_SKIN_COUNT = 3
};

// The containers are shared by every skin.
typedef cMotifMetrics cSkinMetrics;
typedef cMotifPalette cSkinPalette;

// "motif", "win95" or "borland". Returns NULL for any other value.
const char* gwsSkinName(eGwsSkinKind kind);

// ASCII case-insensitive, exact match of gwsSkinName() values; false otherwise (kind untouched).
bool gwsSkinFromName(const char* name, eGwsSkinKind& kind);

// Fills the palette and the metrics with the defaults of a skin. A kind that is not a skin leaves
// both untouched.
void gwsSkinDefaults(eGwsSkinKind kind, cMotifPalette& palette, cMotifMetrics& metrics);

// A new painter of a skin (the caller owns it), NULL for a value that is not a skin.
class cSkinPainter;
cSkinPainter* gwsCreateSkinPainter(eGwsSkinKind kind);

/*
 * class cSkinPainter
 *
 * The painters and layouts, pure virtual, with the signatures and the comments of
 * cMotifPainter (motifPaint.h), which is the Motif implementation.
 */
class cSkinPainter
{
public:
    cSkinPainter() {}
    virtual ~cSkinPainter() {}

    virtual eGwsSkinKind kind() const = 0;

    cMotifPalette& palette() { return m_palette; }
    const cMotifPalette& palette() const { return m_palette; }
    cMotifMetrics& metrics() { return m_metrics; }
    const cMotifMetrics& metrics() const { return m_metrics; }

    // DrawEdge, shared by every skin. Returns false for an
    // invalid combination (both bits of a pair, unless BF_FLAT or BF_MONO); 'adjusted' (may be NULL) receives
    // the rect inside the rings. Virtual: a skin may replace the rule.
    virtual bool drawEdge(cSkinDC& dc, const cRasterRect& rect, uint32 edge, uint32 flags,
                          cRasterRect* adjusted = NULL) const;

    // DrawFrameControl, shared by every skin. False for an unknown type or
    // subtype (nothing drawn). 'adjusted' (may be NULL) gets the face rect inset by 2 (the other parts: the rect).
    bool drawFrameControl(cSkinDC& dc, const cRasterRect& rect, uint32 type, uint32 state,
                          cRasterRect* adjusted = NULL) const;

    virtual void paintBevel(cSkinDC& dc, const cRasterRect& rect, int32 width, bool raised) const = 0;
    virtual cRasterRect paintFrame3D(cSkinDC& dc, const cRasterRect& rect, eMotifFrame style,
                                     int32 width = 2, bool fillInside = false) const = 0;
    virtual void paintArrow(cSkinDC& dc, const cRasterRect& rect, eMotifArrow dir, int32 size,
                            uint32 rgb) const = 0;
    virtual void paintLabel(cSkinDC& dc, const cRasterRect& rect, uint32 state, const char16* text,
                            uint32 count, uint32 dtFlags) const = 0;
    virtual void paintGlyph(cSkinDC& dc, int32 x, int32 y, const cMotifGlyph& glyph, bool disabled) const = 0;
    virtual void paintPushButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                 const char16* text, uint32 count) const = 0;
    virtual void paintCheck(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                            const char16* text, uint32 count) const = 0;
    virtual void paintRadio(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                            const char16* text, uint32 count) const = 0;
    virtual void paintGroupBox(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                               const char16* text, uint32 count) const = 0;
    virtual void paintFocusRect(cSkinDC& dc, const cRasterRect& rect, uint32 state) const = 0;
    virtual void paintComboArrow(cSkinDC& dc, const cRasterRect& rect, uint32 state) const = 0;
    virtual void paintScrollBar(cSkinDC& dc, const cRasterRect& rect, const cMotifScrollInfo& info) const = 0;
    virtual void layoutScrollBar(const cRasterRect& rect, const cMotifScrollInfo& info,
                                 cMotifScrollLayout& layout) const = 0;
    virtual int32 scrollPosFromThumb(const cRasterRect& rect, const cMotifScrollInfo& info,
                                     int32 thumbEdge) const = 0;
    virtual void paintStatusPane(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                 const char16* text, uint32 count) const = 0;
    virtual void paintSizeGrip(cSkinDC& dc, const cRasterRect& rect) const = 0;
    virtual void paintToolbarButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                    const cMotifGlyph* glyph, const char16* text, uint32 count) const = 0;
    virtual void paintTrackbar(cSkinDC& dc, const cRasterRect& rect, const cMotifTrackbar& bar) const = 0;
    virtual void layoutTrackbar(const cRasterRect& rect, const cMotifTrackbar& bar,
                                cMotifTrackLayout& layout) const = 0;
    virtual int32 trackPosFromPixel(const cRasterRect& rect, const cMotifTrackbar& bar, int32 pixel) const = 0;
    virtual void paintMenuBar(cSkinDC& dc, const cRasterRect& rect) const = 0;
    virtual void paintMenuPopup(cSkinDC& dc, const cRasterRect& rect) const = 0;
    virtual void paintMenuItem(cSkinDC& dc, const cRasterRect& rect, const cMotifMenuItem& item) const = 0;
    virtual void paintSeparator(cSkinDC& dc, const cRasterRect& rect, bool vertical) const = 0;
    virtual int32 measureMenuItem(cSkinDC& dc, const cMotifMenuItem& item) const = 0;
    virtual void paintCaption(cSkinDC& dc, const cRasterRect& rect, const cMotifCaption& info) const = 0;
    virtual void layoutCaption(const cRasterRect& rect, const cMotifCaption& info,
                               cMotifCaptionLayout& layout) const = 0;

protected:
    // Hooks: the skin's look of its parts. The defaults draw nothing and
    // frameGlyph returns false (so a skin that overrides none draws the shared parts only).
    virtual void frameFace(cSkinDC& dc, const cRasterRect& rect, uint32 state, bool scroll) const;
    virtual void frameCheck(cSkinDC& dc, const cRasterRect& square, uint32 state) const;
    virtual void frameRadio(cSkinDC& dc, const cRasterRect& square, uint32 state) const;
    virtual bool frameGlyph(uint32 type, uint32 sub, int32 side, cSkinGlyphMaster& master) const;
    virtual void frameSizeGrip(cSkinDC& dc, const cRasterRect& rect, bool right) const;

    cMotifPalette m_palette;
    cMotifMetrics m_metrics;
};

#endif // __TBA_STL_GWS_SKIN_PAINTER_H
