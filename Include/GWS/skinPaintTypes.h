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

#ifndef __TBA_STL_GWS_SKIN_PAINT_TYPES_H
#define __TBA_STL_GWS_SKIN_PAINT_TYPES_H

/*
 * skinPaintTypes.h
 *
 * The vocabulary shared by every skin painter: the state bits, the frame, arrow,
 * glyph, caption, menu, scroll bar and trackbar structs of the Motif painters, which keep their names.
 * cSkinPainter (skinPainter.h) and cMotifPainter both use them, so the
 * types live apart from both.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "Vision/raster/rasterTypes.h"
#include "Vision/raster/rasterSurface.h"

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
        disabledMaximize(false), disabledClose(false), pressed(MOTIF_CAP_NONE), icon(NULL),
        smallCaption(false), inButton(false) {}
    const char16* title;
    uint32 titleCount;
    bool active;
    bool hasSysMenu, hasMinimize, hasMaximize, hasClose;
    bool maximized;
    bool disabledMinimize, disabledMaximize, disabledClose;
    eMotifCaptionPart pressed;      // the button held down (NONE, SYSMENU, MINIMIZE, MAXIMIZE, CLOSE)
    // Used by the Win95 skin; the Motif painter ignores both. icon: a 16x16 glyph of the system
    // box (NULL: the painter's own); smallCaption: a tool-window caption (no system box, small cells).
    const cMotifGlyph* icon;
    bool smallCaption;
    // The caption of a button (DrawCaption DC_INBUTTON). Only the bar background
    // and the title colour change (see the painters); the default false is every existing caller.
    bool inButton;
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


#endif // __TBA_STL_GWS_SKIN_PAINT_TYPES_H
