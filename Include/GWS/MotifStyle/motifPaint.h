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

#ifndef __TBA_STL_GWS_MOTIF_PAINT_H
#define __TBA_STL_GWS_MOTIF_PAINT_H

/*
 * motifPaint.h
 *
 * cMotifPainter: the Motif look of the built-in controls, menus, window
 * frame and status/tool/track bars, drawn with the Vision raster engine into a cSkinDC, so it
 * works on every surface and needs no window system. A window server calls these
 * painters; the legacy GWS widgets (MotifStyle/button.h ...) keep their own drawing and may
 * adopt the painters later. The painters are const: all state is in the palette, the metrics
 * and the arguments. The pixel rules are in the comment of each painter and in the tests; the state flags
 * a painter reads are listed in its comment.
 *
 * Conventions: rect = the control rectangle, right/bottom exclusive, logical coordinates of
 * the DC (origin offset applied by the DC). A painter fills the WHOLE rect with its background
 * (it never relies on the caller's erase) except where its comment says "transparent". Text
 * is UTF-16 (char16 pointer + count, '&' marks the mnemonic: the next character is underlined,
 * "&&" is one '&'). A text draws nothing when the DC has no font. Nothing throws on
 * coordinates; rectangles smaller than the minimum of a part are clipped, never asserted.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/utf16.h"
#include "Vision/raster/rasterTypes.h"
#include "Vision/raster/rasterSurface.h"
#include "GWS/skinDC.h"
#include "GWS/skinPainter.h"
#include "GWS/skinPaintTypes.h"
#include "GWS/MotifStyle/motifPalette.h"
#include "GWS/MotifStyle/motifMetrics.h"

/*
 * class cMotifPainter
 */
class cMotifPainter : public cSkinPainter
{
public:
    cMotifPainter() {}

    virtual eGwsSkinKind kind() const { return GWS_SKIN_MOTIF; }

    ////////////////////////////////////////////////////////////////////////
    // Primitives (public: DrawEdge/DrawFrameControl and owner code use them)

    /*
     * 'width' concentric rings, doc 4.1: ring i (0 = outermost) has its top row and left
     * column in the light color and its bottom row and right column in the dark color; the
     * top-right and bottom-left corner pixels belong to the dark color. 'raised' false swaps
     * the two colors. Draws only the rings; the inside is untouched.
     */
    virtual void paintBevel(cSkinDC& dc, const cRasterRect& rect, int32 width, bool raised) const;

    /*
     * Frame3D of the given family and ring width (1..4). Returns the rectangle inside the
     * frame. fillInside: fill the inside with the base color first (a sunken edit/list
     * client edge usually does not: the control paints its own face). WINDOW: raised bevel
     * of 2 rings and base colored rings up to 'width' (the NC frame; width 4 by default).
     */
    virtual cRasterRect paintFrame3D(cSkinDC& dc, const cRasterRect& rect, eMotifFrame style,
                             int32 width = 2, bool fillInside = false) const;

    // A filled triangle arrow centered in rect; size = rows of the triangle (the base is
    // 2 * size - 1 wide). color: 0x00RRGGBB. Used by scroll bars, combo, menus.
    virtual void paintArrow(cSkinDC& dc, const cRasterRect& rect, eMotifArrow dir, int32 size,
                    uint32 rgb) const;

    // Text of a label with the Motif disabled look: normal = foreground color; DISABLED =
    // the etched pair (topShadow at +1,+1 then bottomShadow at 0,0). 'flags' are RASTER_DT_*;
    // HIDEPREFIX in state strips the '&' markers. Transparent.
    virtual void paintLabel(cSkinDC& dc, const cRasterRect& rect, uint32 state, const char16* text,
                    uint32 count, uint32 dtFlags) const;

    // A glyph of an image list at (x, y): normal, or DISABLED = embossed silhouette
    // (topShadow at +1,+1 then bottomShadow). Does nothing for an empty glyph.
    virtual void paintGlyph(cSkinDC& dc, int32 x, int32 y, const cMotifGlyph& glyph, bool disabled) const;

    ////////////////////////////////////////////////////////////////////////
    // Built-in controls

    // BUTTON push: DEFAULT, PRESSED, DISABLED, FOCUSED; label centered (DT_CENTER|VCENTER|SINGLELINE).
    virtual void paintPushButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                         const char16* text, uint32 count) const;

    // BUTTON check / 3-state. rect = whole control; the indicator is checkBoxSize square, vertically
    // centered at the left (LEFTTEXT: right); CHECKED, INDETERMINATE, PRESSED, DISABLED, FOCUSED.
    // The background of the rect is NOT painted (transparent: the parent erased it).
    virtual void paintCheck(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                    const char16* text, uint32 count) const;

    // BUTTON radio: a diamond indicator, same arguments and transparency.
    virtual void paintRadio(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                    const char16* text, uint32 count) const;

    // BUTTON group box: etched frame with the title interrupting the top line. Transparent
    // inside (children draw over it); DISABLED grays the title.
    virtual void paintGroupBox(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                       const char16* text, uint32 count) const;

    // Dotted focus rectangle, 1 pixel, pixel (x, y) drawn iff (x + y) is even (absolute surface
    // coordinates). With XOR the pixels are inverted instead (DrawFocusRect toggles).
    virtual void paintFocusRect(cSkinDC& dc, const cRasterRect& rect, uint32 state) const;

    // Combo box drop-down button: PRESSED = dropped, DISABLED.
    virtual void paintComboArrow(cSkinDC& dc, const cRasterRect& rect, uint32 state) const;

    // Scroll bar, whole bar (the layout computed from rect and info, see layoutScrollBar).
    virtual void paintScrollBar(cSkinDC& dc, const cRasterRect& rect, const cMotifScrollInfo& info) const;
    virtual void layoutScrollBar(const cRasterRect& rect, const cMotifScrollInfo& info,
                         cMotifScrollLayout& layout) const;
    // Position for a thumb whose leading edge is at pixel 'thumbEdge' (rect.left or rect.top
    // coordinate of the thumb): the inverse of the thumb placement, clamped to the range.
    virtual int32 scrollPosFromThumb(const cRasterRect& rect, const cMotifScrollInfo& info,
                             int32 thumbEdge) const;

    // Status bar pane: sunken (POPOUT: raised, NOBORDER: none) with the text left aligned.
    virtual void paintStatusPane(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                         const char16* text, uint32 count) const;

    // Size grip: the diagonal grooves of the bottom-right corner (rect = sizeGripSize square).
    virtual void paintSizeGrip(cSkinDC& dc, const cRasterRect& rect) const;

    // Toolbar button: rect = the whole button. PRESSED, CHECKED, HOT, DISABLED, FLAT, FOCUSED.
    // glyph and/or text may be NULL/0; the glyph is centered, a text only (no glyph) is
    // centered like a push button label.
    virtual void paintToolbarButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                            const cMotifGlyph* glyph, const char16* text, uint32 count) const;

    // Trackbar ("msctls_trackbar32").
    virtual void paintTrackbar(cSkinDC& dc, const cRasterRect& rect, const cMotifTrackbar& bar) const;
    virtual void layoutTrackbar(const cRasterRect& rect, const cMotifTrackbar& bar,
                        cMotifTrackLayout& layout) const;
    // Position of the trackbar for a pointer coordinate along the axis (clamped, rounded).
    virtual int32 trackPosFromPixel(const cRasterRect& rect, const cMotifTrackbar& bar, int32 pixel) const;

    ////////////////////////////////////////////////////////////////////////
    // Menus and the window frame

    // The menu bar background of a window; the caller then paints the items.
    virtual void paintMenuBar(cSkinDC& dc, const cRasterRect& rect) const;
    // The popup menu background and frame (raised, popupBorder rings); items go inside.
    virtual void paintMenuPopup(cSkinDC& dc, const cRasterRect& rect) const;
    // One item (bar or popup). HOT: select color with a thin raised bevel.
    virtual void paintMenuItem(cSkinDC& dc, const cRasterRect& rect, const cMotifMenuItem& item) const;
    // Separator line centered in rect: horizontal (menus) or vertical (toolbars), etched.
    virtual void paintSeparator(cSkinDC& dc, const cRasterRect& rect, bool vertical) const;
    // Width of a menu item's text-based minimum: left/right padding included. Needs the font.
    virtual int32 measureMenuItem(cSkinDC& dc, const cMotifMenuItem& item) const;

    // The caption bar (rect = the bar, captionHeight tall): fill, bevel, system menu box,
    // title, buttons. ACTIVE comes from info.active.
    virtual void paintCaption(cSkinDC& dc, const cRasterRect& rect, const cMotifCaption& info) const;
    virtual void layoutCaption(const cRasterRect& rect, const cMotifCaption& info,
                       cMotifCaptionLayout& layout) const;

protected:
    ////////////////////////////////////////////////////////////////////////
    // DrawFrameControl hooks: the Motif look of the parts
    // (motifPaintFrame.cpp). The shared parts are in skinFrame.cpp.
    virtual void frameFace(cSkinDC& dc, const cRasterRect& rect, uint32 state, bool scroll) const;
    virtual void frameCheck(cSkinDC& dc, const cRasterRect& square, uint32 state) const;
    virtual void frameRadio(cSkinDC& dc, const cRasterRect& square, uint32 state) const;
    virtual bool frameGlyph(uint32 type, uint32 sub, int32 side, cSkinGlyphMaster& master) const;
    virtual void frameSizeGrip(cSkinDC& dc, const cRasterRect& rect, bool right) const;
};

#endif // __TBA_STL_GWS_MOTIF_PAINT_H
