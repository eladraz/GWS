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

#ifndef __TBA_STL_GWS_MOTIF_METRICS_H
#define __TBA_STL_GWS_MOTIF_METRICS_H

/*
 * motifMetrics.h
 *
 * The sizes of the Motif look: the numbers the window manager and the
 * built-in controls of a window server need, analogous to GetSystemMetrics but for the Motif skin.
 * Fixed pixel values for a 96 dpi display and a UI font of 12 to 14 pixels cell height (the
 * helvetica bitmap fonts of Vision); painters center text vertically, so another height
 * only changes spacing. Plain data, no code beyond the SM_* mapping.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"

/*
 * class cMotifMetrics
 * All fields are public pixels; the defaults are the Motif look. Copyable.
 */
class cMotifMetrics
{
public:
    // Fills every field with the default of the Motif look (see setDefaults).
    cMotifMetrics();

    // Bevels
    int32 shadowThickness;      // 2: push buttons, frames, scroll bar parts, caption buttons
    int32 thinShadow;           // 1: menu bar, status pane, toolbar button, etched lines
    int32 edgeWidth;            // 2: client edge (sunken edit/list frame)

    // Window frame (non-client)
    int32 frameWidth;           // 4: sizing border, all four sides
    int32 dlgFrameWidth;        // 3: fixed border (dialogs)
    int32 borderWidth;          // 1: plain border (WS_BORDER)
    int32 captionHeight;        // 20: caption bar, bevel included
    int32 captionButton;        // 16: square caption button (system menu, min, max, close)
    int32 captionButtonGap;     // 2: between caption buttons and to the bar's inner edge minus 1
    int32 smallCaptionHeight;   // 16: tool window caption
    // Cell sizes (GetSystemMetrics SM_CXSIZE ... and NONCLIENTMETRICS) and the rule rows that
    // a skin adds under a bar. Motif: the values below; the rule rows are 0.
    int32 captionCellWidth;     // 16: SM_CXSIZE (iCaptionWidth)
    int32 captionCellHeight;    // 16: SM_CYSIZE
    int32 captionRuleRows;      // 0: rows of the caption bar that are a rule, not caption (iCaptionHeight = captionHeight - this)
    int32 smallCellWidth;       // 14: SM_CXSMSIZE (iSmCaptionWidth)
    int32 smallCellHeight;      // 14: SM_CYSMSIZE
    int32 menuCellSize;         // 16: SM_CXMENUSIZE / SM_CYMENUSIZE (iMenuWidth)
    int32 menuBarRuleRows;      // 0: rows of the menu bar that are a rule (iMenuHeight = menuBarHeight - this)
    int32 thumbMetric;          // 12: SM_CYVTHUMB / SM_CXHTHUMB
    int32 minTrackWidth;        // 112
    int32 minTrackHeight;       // 28 (caption + frames)

    // Menus
    int32 menuBarHeight;        // 20
    int32 menuItemHeight;       // 20 popup menu item
    int32 menuSeparatorHeight;  // 6
    int32 menuTextPadX;         // 8: left/right padding in a menu bar item
    int32 menuCheckWidth;       // 20: left column of a popup item (check mark / bitmap)
    int32 menuArrowWidth;       // 16: right column (submenu arrow)
    int32 menuCheckSize;        // 13: size of the check mark box (SM_CXMENUCHECK)
    int32 popupBorder;          // 2: popup menu frame (raised bevel)

    // Scroll bars
    int32 scrollWidth;          // 16: width of a vertical / height of a horizontal bar
    int32 scrollArrow;          // 16: arrow button length along the bar
    int32 scrollMinThumb;       // 12

    // Buttons
    int32 checkBoxSize;         // 13: check and radio indicator
    int32 checkTextGap;         // 6: indicator to label
    int32 pressedTextOffset;    // 1: label/glyph offset of a pressed button (x and y)
    int32 defaultFrame;         // 1: black frame of the default push button (inside rect)
    int32 focusInset;           // 3: focus rectangle inset from a push button rect
    int32 focusLabelPad;        // 1: focus rectangle outset around a check/radio label
    int32 groupBoxTitleX;       // 8: group title offset from the left edge
    int32 comboArrowWidth;      // 16: drop-down button width

    // Status bar, toolbar, trackbar
    int32 statusPaneHeight;     // 20
    int32 statusTextPad;        // 3
    int32 sizeGripSize;         // 15
    int32 toolbarButtonPad;     // 3: button size = glyph size + 2 * pad (16 -> 22)
    int32 toolbarSepWidth;      // 8
    int32 trackChannel;         // 4: trackbar channel thickness
    int32 trackThumbLong;       // 11: thumb size along the axis
    int32 trackThumbShort;      // 20: thumb size across the axis
    int32 trackTickLength;      // 3

    // Miscellaneous
    int32 iconSize;             // 32
    int32 smallIconSize;        // 16
    int32 cursorSize;           // 32
    int32 dragSize;             // 4
    int32 doubleClickSize;      // 4

    /*
     * GetSystemMetrics for the indices that belong to the skin; the mapping is in
     * getSystemMetric() (SM_CXVSCROLL 2 ... SM_CYMENUCHECK 72). Returns false
     * (value untouched) for any other index: the screen size, mouse buttons, work area ...
     * belong to the window server.
     */
    bool getSystemMetric(uint32 smIndex, int32& value) const;

    /*
     * Client edge widths of a frame style, so that the window manager does not repeat the
     * rules: the NC area size of a window is
     *   left = right = border;  top = border + captionIfAny; bottom = border
     * with border = frameWidth (WS_THICKFRAME), dlgFrameWidth (WS_DLGFRAME, WS_CAPTION without
     * thick frame), borderWidth (WS_BORDER) or 0, plus edgeWidth with WS_EX_CLIENTEDGE.
     */
    int32 ncBorder(bool thickFrame, bool dlgFrame, bool border, bool clientEdge) const;
};

#endif // __TBA_STL_GWS_MOTIF_METRICS_H
