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
#include "GWS/MotifStyle/motifPalette.h"
#include "GWS/MotifStyle/motifMetrics.h"

// State bits of the painters (combine with |).
enum eMotifState
{
    MOTIF_ST_NORMAL        = 0x0000,
    MOTIF_ST_PRESSED       = 0x0001,   // pointer down on it (also: combo "dropped")
    MOTIF_ST_DISABLED      = 0x0002,   // grayed
    MOTIF_ST_FOCUSED       = 0x0004,   // draw the focus rectangle
    MOTIF_ST_DEFAULT       = 0x0008,   // default push button
    MOTIF_ST_CHECKED       = 0x0010,   // check/radio/toolbar on; menu item with check mark
    MOTIF_ST_INDETERMINATE = 0x0020,   // 3-state check
    MOTIF_ST_HOT           = 0x0040,   // pointer over it / menu item armed
    MOTIF_ST_SELECTED      = 0x0080,   // menu item selected (keyboard)
    MOTIF_ST_ACTIVE        = 0x0100,   // active window caption
    MOTIF_ST_FLAT          = 0x0200,   // flat toolbar button (border only when hot/down)
    MOTIF_ST_HIDEPREFIX    = 0x0400,   // '&' is removed, no underline
    MOTIF_ST_XOR           = 0x0800,   // focus rect: invert pixels (DrawFocusRect), not paint
    MOTIF_ST_POPOUT        = 0x1000,   // status pane raised instead of sunken
    MOTIF_ST_NOBORDER      = 0x2000,   // status pane without border
    MOTIF_ST_LEFTTEXT      = 0x4000    // check/radio: indicator on the right
};

// Bevel family of paintFrame3D.
enum eMotifFrame
{
    MOTIF_FRAME_RAISED     = 0,   // top/left lighter, bottom/right darker
    MOTIF_FRAME_SUNKEN     = 1,
    MOTIF_FRAME_ETCHED_IN  = 2,   // outer half sunken, inner half raised (a groove)
    MOTIF_FRAME_ETCHED_OUT = 3,   // outer half raised, inner half sunken (a ridge)
    MOTIF_FRAME_WINDOW     = 4,   // NC frame: raised bevel (thinShadow*2) then base up to 'width'
    MOTIF_FRAME_BLACK      = 5    // flat frame in the foreground color (WS_BORDER, default button)
};

// Arrow directions.
enum eMotifArrow { MOTIF_ARROW_UP = 0, MOTIF_ARROW_DOWN = 1, MOTIF_ARROW_LEFT = 2, MOTIF_ARROW_RIGHT = 3 };

/*
 * An image-list glyph: one cell of a strip. 'image' is any surface; the cell is
 * [index*cx, index*cx + cx) x [0, image.height). Transparency: a 1 bpp 'mask' surface of the
 * same size as the strip (1 = transparent, 0 = opaque, the ICO AND-mask convention) or, when
 * mask is NULL and useKey, the pixels whose RGB equals 'key'. Neither: every pixel is opaque.
 */
struct cMotifGlyph
{
    cMotifGlyph() : image(NULL), mask(NULL), cx(0), index(0), useKey(false), key(0) {}
    const cRasterSurface* image;
    const cRasterSurface* mask;
    int32  cx;          // cell width
    int32  index;       // cell number
    bool   useKey;
    uint32 key;         // 0x00RRGGBB
};

// ---- caption --------------------------------------------------------------------------

enum eMotifCaptionPart
{
    MOTIF_CAP_NONE = 0, MOTIF_CAP_TITLE, MOTIF_CAP_SYSMENU, MOTIF_CAP_MINIMIZE,
    MOTIF_CAP_MAXIMIZE, MOTIF_CAP_CLOSE
};

/*
 * What a caption shows. title may be NULL. maximized selects the restore glyph on the
 * maximize button. A button whose has* is false is not drawn and takes no space; disabled*
 * draws it with the grayed (embossed) glyph and ignores PRESSED.
 */
struct cMotifCaption
{
    cMotifCaption() : title(NULL), titleCount(0), active(true), hasSysMenu(true), hasMinimize(true),
        hasMaximize(true), hasClose(true), maximized(false), disabledMinimize(false),
        disabledMaximize(false), disabledClose(false), pressed(MOTIF_CAP_NONE) {}
    const char16* title;
    uint32 titleCount;
    bool active;
    bool hasSysMenu, hasMinimize, hasMaximize, hasClose;
    bool maximized;
    bool disabledMinimize, disabledMaximize, disabledClose;
    eMotifCaptionPart pressed;      // the button held down (NONE, SYSMENU, MINIMIZE, MAXIMIZE, CLOSE)
};

// Where the parts of a caption are (absent parts: empty rect). Also the hit test table.
struct cMotifCaptionLayout
{
    cRasterRect bar;                // the whole caption (set by layoutCaption, for hitTest)
    cRasterRect sysMenu, minimize, maximize, close, title;
    // The part under (x, y) (same coordinates as the rect), MOTIF_CAP_NONE outside the bar.
    eMotifCaptionPart hitTest(int32 x, int32 y) const;
};

// ---- menus ----------------------------------------------------------------------------

/*
 * One menu entry. text/accel are UTF-16 ('&' mnemonic in text; accel is the text after '\t',
 * drawn right aligned). state bits read: DISABLED, HOT (armed), CHECKED, HIDEPREFIX.
 * inBar: a top level item of the menu bar (no check column, no accelerator, no arrow);
 * radioCheck: the check mark is a bullet instead of a tick; subMenu: draw the cascade arrow;
 * bitmap: an optional 13x13 or smaller glyph drawn in the check column instead of the mark.
 */
struct cMotifMenuItem
{
    cMotifMenuItem() : text(NULL), textCount(0), accel(NULL), accelCount(0), state(0),
        inBar(false), radioCheck(false), subMenu(false), bitmap(NULL) {}
    const char16* text;   uint32 textCount;
    const char16* accel;  uint32 accelCount;
    uint32 state;
    bool inBar, radioCheck, subMenu;
    const cMotifGlyph* bitmap;
};

// ---- scroll bar -----------------------------------------------------------------------

enum eMotifScrollPart
{
    MOTIF_SB_NONE = 0, MOTIF_SB_LINELO, MOTIF_SB_PAGELO, MOTIF_SB_THUMB, MOTIF_SB_PAGEHI,
    MOTIF_SB_LINEHI
};

/*
 * SCROLLINFO-like description. The range of positions is [minPos, maxPos] and the thumb
 * covers 'page' units of it: the largest position is maxPos - page + 1 (page 0: a fixed
 * size thumb of scrollArrow pixels, largest position maxPos). With 'disabled' set,
 * or when the range does not exceed the page (maxPos - minPos + 1 <= page), the bar has no
 * thumb and grayed arrows (doc 4.10).
 * pressed/hot: the part held / under the pointer (NONE). disableLo/disableHi gray one arrow
 * only (ESB_DISABLE_LTUP / RTDN).
 */
struct cMotifScrollInfo
{
    cMotifScrollInfo() : vertical(true), minPos(0), maxPos(0), page(0), pos(0), disabled(false),
        disableLo(false), disableHi(false), pressed(MOTIF_SB_NONE), hot(MOTIF_SB_NONE) {}
    bool vertical;
    int32 minPos, maxPos, page, pos;
    bool disabled, disableLo, disableHi;
    eMotifScrollPart pressed, hot;
};

// Rectangles of the parts (empty when absent) and the conversions needed to drag the thumb.
struct cMotifScrollLayout
{
    cRasterRect lineLo, lineHi;     // the arrow buttons (top/left, bottom/right)
    cRasterRect track;              // between the arrows (empty when the bar is too short)
    cRasterRect thumb;              // empty when disabled or no room
    cRasterRect pageLo, pageHi;     // track before / after the thumb
    // The part under (x, y), MOTIF_SB_NONE outside the bar.
    eMotifScrollPart hitTest(int32 x, int32 y) const;
};

// ---- trackbar -------------------------------------------------------------------------

struct cMotifTrackbar
{
    cMotifTrackbar() : vertical(false), minPos(0), maxPos(100), pos(0), tickFreq(0), state(0) {}
    bool vertical;
    int32 minPos, maxPos, pos;
    int32 tickFreq;         // 0: no ticks; else a tick at minPos + k * tickFreq and at maxPos
    uint32 state;           // DISABLED, FOCUSED, PRESSED (thumb held)
};

struct cMotifTrackLayout
{
    cRasterRect channel;    // the sunken groove
    cRasterRect thumb;
    cRasterRect tickArea;   // empty without ticks
    int32 thumbRangeStart, thumbRangeLength;   // thumb origin runs over [start, start + length] along the axis
};

/*
 * class cMotifPainter
 */
class cMotifPainter
{
public:
    cMotifPainter() {}

    cMotifPalette& palette() { return m_palette; }
    const cMotifPalette& palette() const { return m_palette; }
    cMotifMetrics& metrics() { return m_metrics; }
    const cMotifMetrics& metrics() const { return m_metrics; }

    ////////////////////////////////////////////////////////////////////////
    // Primitives (public: DrawEdge/DrawFrameControl and owner code use them)

    /*
     * 'width' concentric rings, doc 4.1: ring i (0 = outermost) has its top row and left
     * column in the light color and its bottom row and right column in the dark color; the
     * top-right and bottom-left corner pixels belong to the dark color. 'raised' false swaps
     * the two colors. Draws only the rings; the inside is untouched.
     */
    void paintBevel(cSkinDC& dc, const cRasterRect& rect, int32 width, bool raised) const;

    /*
     * Frame3D of the given family and ring width (1..4). Returns the rectangle inside the
     * frame. fillInside: fill the inside with the base color first (a sunken edit/list
     * client edge usually does not: the control paints its own face). WINDOW: raised bevel
     * of 2 rings and base colored rings up to 'width' (the NC frame; width 4 by default).
     */
    cRasterRect paintFrame3D(cSkinDC& dc, const cRasterRect& rect, eMotifFrame style,
                             int32 width = 2, bool fillInside = false) const;

    // A filled triangle arrow centered in rect; size = rows of the triangle (the base is
    // 2 * size - 1 wide). color: 0x00RRGGBB. Used by scroll bars, combo, menus.
    void paintArrow(cSkinDC& dc, const cRasterRect& rect, eMotifArrow dir, int32 size,
                    uint32 rgb) const;

    // Text of a label with the Motif disabled look: normal = foreground color; DISABLED =
    // the etched pair (topShadow at +1,+1 then bottomShadow at 0,0). 'flags' are RASTER_DT_*;
    // HIDEPREFIX in state strips the '&' markers. Transparent.
    void paintLabel(cSkinDC& dc, const cRasterRect& rect, uint32 state, const char16* text,
                    uint32 count, uint32 dtFlags) const;

    // A glyph of an image list at (x, y): normal, or DISABLED = embossed silhouette
    // (topShadow at +1,+1 then bottomShadow). Does nothing for an empty glyph.
    void paintGlyph(cSkinDC& dc, int32 x, int32 y, const cMotifGlyph& glyph, bool disabled) const;

    ////////////////////////////////////////////////////////////////////////
    // Built-in controls

    // BUTTON push: DEFAULT, PRESSED, DISABLED, FOCUSED; label centered (DT_CENTER|VCENTER|SINGLELINE).
    void paintPushButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                         const char16* text, uint32 count) const;

    // BUTTON check / 3-state. rect = whole control; the indicator is checkBoxSize square, vertically
    // centered at the left (LEFTTEXT: right); CHECKED, INDETERMINATE, PRESSED, DISABLED, FOCUSED.
    // The background of the rect is NOT painted (transparent: the parent erased it).
    void paintCheck(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                    const char16* text, uint32 count) const;

    // BUTTON radio: a diamond indicator, same arguments and transparency.
    void paintRadio(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                    const char16* text, uint32 count) const;

    // BUTTON group box: etched frame with the title interrupting the top line. Transparent
    // inside (children draw over it); DISABLED grays the title.
    void paintGroupBox(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                       const char16* text, uint32 count) const;

    // Dotted focus rectangle, 1 pixel, pixel (x, y) drawn iff (x + y) is even (absolute surface
    // coordinates). With XOR the pixels are inverted instead (DrawFocusRect toggles).
    void paintFocusRect(cSkinDC& dc, const cRasterRect& rect, uint32 state) const;

    // Combo box drop-down button: PRESSED = dropped, DISABLED.
    void paintComboArrow(cSkinDC& dc, const cRasterRect& rect, uint32 state) const;

    // Scroll bar, whole bar (the layout computed from rect and info, see layoutScrollBar).
    void paintScrollBar(cSkinDC& dc, const cRasterRect& rect, const cMotifScrollInfo& info) const;
    void layoutScrollBar(const cRasterRect& rect, const cMotifScrollInfo& info,
                         cMotifScrollLayout& layout) const;
    // Position for a thumb whose leading edge is at pixel 'thumbEdge' (rect.left or rect.top
    // coordinate of the thumb): the inverse of the thumb placement, clamped to the range.
    int32 scrollPosFromThumb(const cRasterRect& rect, const cMotifScrollInfo& info,
                             int32 thumbEdge) const;

    // Status bar pane: sunken (POPOUT: raised, NOBORDER: none) with the text left aligned.
    void paintStatusPane(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                         const char16* text, uint32 count) const;

    // Size grip: the diagonal grooves of the bottom-right corner (rect = sizeGripSize square).
    void paintSizeGrip(cSkinDC& dc, const cRasterRect& rect) const;

    // Toolbar button: rect = the whole button. PRESSED, CHECKED, HOT, DISABLED, FLAT, FOCUSED.
    // glyph and/or text may be NULL/0; the glyph is centered, a text only (no glyph) is
    // centered like a push button label.
    void paintToolbarButton(cSkinDC& dc, const cRasterRect& rect, uint32 state,
                            const cMotifGlyph* glyph, const char16* text, uint32 count) const;

    // Trackbar ("msctls_trackbar32").
    void paintTrackbar(cSkinDC& dc, const cRasterRect& rect, const cMotifTrackbar& bar) const;
    void layoutTrackbar(const cRasterRect& rect, const cMotifTrackbar& bar,
                        cMotifTrackLayout& layout) const;
    // Position of the trackbar for a pointer coordinate along the axis (clamped, rounded).
    int32 trackPosFromPixel(const cRasterRect& rect, const cMotifTrackbar& bar, int32 pixel) const;

    ////////////////////////////////////////////////////////////////////////
    // Menus and the window frame

    // The menu bar background of a window; the caller then paints the items.
    void paintMenuBar(cSkinDC& dc, const cRasterRect& rect) const;
    // The popup menu background and frame (raised, popupBorder rings); items go inside.
    void paintMenuPopup(cSkinDC& dc, const cRasterRect& rect) const;
    // One item (bar or popup). HOT: select color with a thin raised bevel.
    void paintMenuItem(cSkinDC& dc, const cRasterRect& rect, const cMotifMenuItem& item) const;
    // Separator line centered in rect: horizontal (menus) or vertical (toolbars), etched.
    void paintSeparator(cSkinDC& dc, const cRasterRect& rect, bool vertical) const;
    // Width of a menu item's text-based minimum: left/right padding included. Needs the font.
    int32 measureMenuItem(cSkinDC& dc, const cMotifMenuItem& item) const;

    // The caption bar (rect = the bar, captionHeight tall): fill, bevel, system menu box,
    // title, buttons. ACTIVE comes from info.active.
    void paintCaption(cSkinDC& dc, const cRasterRect& rect, const cMotifCaption& info) const;
    void layoutCaption(const cRasterRect& rect, const cMotifCaption& info,
                       cMotifCaptionLayout& layout) const;

private:
    cMotifPalette m_palette;
    cMotifMetrics m_metrics;
};

#endif // __TBA_STL_GWS_MOTIF_PAINT_H
