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
#ifndef __TBA_STL_GWS_WIN95_PAINT_H
#define __TBA_STL_GWS_WIN95_PAINT_H

/*
 * win95Paint.h
 *
 * cWin95Painter: the Windows 95 classic look of the built-in controls, menus,
 * caption and scroll bars, drawn procedurally with the Vision raster engine into a cSkinDC. The
 * pixel rules are in the painters and their tests. Every pixel comes from this code; no artwork is
 * copied.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/utf16.h"
#include "Vision/raster/rasterTypes.h"
#include "GWS/skinDC.h"
#include "GWS/skinPainter.h"
#include "GWS/MotifStyle/motifPaint.h"

// The Win95 palette and metrics of gwsSkinDefaults(GWS_SKIN_WIN95, ...) (win95Defaults.cpp).
void win95SkinDefaults(cMotifPalette& palette, cMotifMetrics& metrics);

// DrawEdge-style border bits (the values of the Win32 BDR_* constants; GWS needs no Win32 header).
enum eWin95Edge
{
    WIN95_BDR_RAISEDOUTER = 0x1, WIN95_BDR_SUNKENOUTER = 0x2, WIN95_BDR_RAISEDINNER = 0x4, WIN95_BDR_SUNKENINNER = 0x8,
    WIN95_EDGE_RAISED = 0x5, WIN95_EDGE_SUNKEN = 0xA, WIN95_EDGE_ETCHED = 0x6, WIN95_EDGE_BUMP = 0x9
};

class cWin95Painter : public cMotifPainter
{
public:
    cWin95Painter();                                    // gwsSkinDefaults(GWS_SKIN_WIN95, m_palette, m_metrics)
    virtual eGwsSkinKind kind() const { return GWS_SKIN_WIN95; }

    // The DrawEdge primitive. soft = BF_SOFT. Returns the rect inside the drawn
    // rings; nothing inside the rings is painted.
    cRasterRect paintEdge(cSkinDC& dc, const cRasterRect& rect, uint32 edge, bool soft) const;

    // Overrides of the cSkinPainter interface
    virtual cRasterRect paintFrame3D(cSkinDC& dc, const cRasterRect& rect, eMotifFrame style,
                                     int32 width = 2, bool fillInside = false) const;
    virtual void paintFocusRect(cSkinDC& dc, const cRasterRect& rect, uint32 state) const;
    virtual void paintPushButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                 const char16* text, uint32 count) const;
    virtual void paintCheck(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                            const char16* text, uint32 count) const;
    virtual void paintRadio(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                            const char16* text, uint32 count) const;
    virtual void paintComboArrow(cSkinDC& dc, const cRasterRect& rect, uint32 state) const;
    virtual void paintScrollBar(cSkinDC& dc, const cRasterRect& rect, const cMotifScrollInfo& info) const;
    virtual void paintSizeGrip(cSkinDC& dc, const cRasterRect& rect) const;
    virtual void paintToolbarButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                                    const cMotifGlyph* glyph, const char16* text, uint32 count) const;
    virtual void paintTrackbar(cSkinDC& dc, const cRasterRect& rect, const cMotifTrackbar& bar) const;
    virtual void paintMenuBar(cSkinDC& dc, const cRasterRect& rect) const;
    virtual void paintMenuPopup(cSkinDC& dc, const cRasterRect& rect) const;
    virtual void paintMenuItem(cSkinDC& dc, const cRasterRect& rect, const cMotifMenuItem& item) const;
    virtual void paintCaption(cSkinDC& dc, const cRasterRect& rect, const cMotifCaption& info) const;
    virtual void layoutCaption(const cRasterRect& rect, const cMotifCaption& info,
                               cMotifCaptionLayout& layout) const;

protected:
    ////////////////////////////////////////////////////////////////////////
    // DrawFrameControl hooks: the Win95 look of the parts
    // (win95PaintFrame.cpp). The shared parts are in skinFrame.cpp.
    virtual void frameFace(cSkinDC& dc, const cRasterRect& rect, uint32 state, bool scroll) const;
    virtual void frameCheck(cSkinDC& dc, const cRasterRect& square, uint32 state) const;
    virtual void frameRadio(cSkinDC& dc, const cRasterRect& square, uint32 state) const;
    virtual bool frameGlyph(uint32 type, uint32 sub, int32 side, cSkinGlyphMaster& master) const;
    virtual void frameSizeGrip(cSkinDC& dc, const cRasterRect& rect, bool right) const;
};

#endif // __TBA_STL_GWS_WIN95_PAINT_H
