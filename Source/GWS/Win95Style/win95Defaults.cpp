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
#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/skinPainter.h"
#include "GWS/Win95Style/win95Paint.h"

/*
 * win95Defaults.cpp
 *
 * The Windows 95 "Windows Standard" palette and
 * metrics (96 dpi), the colours of the COLOR_* roles as documented for that
 * scheme. Entries 25 to 30 did not exist in Windows 95; they get Win95-consistent values.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

// 0x00RRGGBB, indexed by the COLOR_* value (eMotifSysColor)
static const uint32 kWin95Palette[MOTIF_SYSCOLOR_COUNT] = {
    0xC0C0C0,   //  0 SCROLLBAR
    0x008080,   //  1 BACKGROUND
    0x000080,   //  2 ACTIVECAPTION
    0x808080,   //  3 INACTIVECAPTION
    0xC0C0C0,   //  4 MENU
    0xFFFFFF,   //  5 WINDOW
    0x000000,   //  6 WINDOWFRAME
    0x000000,   //  7 MENUTEXT
    0x000000,   //  8 WINDOWTEXT
    0xFFFFFF,   //  9 CAPTIONTEXT
    0xC0C0C0,   // 10 ACTIVEBORDER
    0xC0C0C0,   // 11 INACTIVEBORDER
    0x808080,   // 12 APPWORKSPACE
    0x000080,   // 13 HIGHLIGHT
    0xFFFFFF,   // 14 HIGHLIGHTTEXT
    0xC0C0C0,   // 15 BTNFACE
    0x808080,   // 16 BTNSHADOW
    0x808080,   // 17 GRAYTEXT
    0x000000,   // 18 BTNTEXT
    0xC0C0C0,   // 19 INACTIVECAPTIONTEXT
    0xFFFFFF,   // 20 BTNHIGHLIGHT
    0x000000,   // 21 3DDKSHADOW
    0xC0C0C0,   // 22 3DLIGHT
    0x000000,   // 23 INFOTEXT
    0xFFFFE1,   // 24 INFOBK
    0x000000,   // 25 (unused in Windows 95)
    0x000080,   // 26 HOTLIGHT
    0x000080,   // 27 GRADIENTACTIVECAPTION (= ACTIVECAPTION: flat)
    0x808080,   // 28 GRADIENTINACTIVECAPTION (= INACTIVECAPTION)
    0x000080,   // 29 MENUHILIGHT
    0xC0C0C0    // 30 MENUBAR
};

void win95SkinDefaults(cMotifPalette& palette, cMotifMetrics& metrics)
{
    palette.setTable(kWin95Palette, MOTIF_SYSCOLOR_COUNT);

    metrics = cMotifMetrics();
    metrics.frameWidth = 4;
    metrics.dlgFrameWidth = 3;
    metrics.borderWidth = 1;
    metrics.edgeWidth = 2;
    metrics.captionHeight = 19;         // 18-row bar + 1 rule row (SM_CYCAPTION)
    metrics.captionRuleRows = 1;
    metrics.captionButton = 16;
    metrics.captionButtonGap = 2;
    metrics.captionCellWidth = 18;
    metrics.captionCellHeight = 18;
    metrics.smallCaptionHeight = 16;    // 15-row bar + 1 rule row
    metrics.smallCellWidth = 13;
    metrics.smallCellHeight = 15;
    metrics.menuBarHeight = 19;         // 18-row items + 1 rule row (SM_CYMENU)
    metrics.menuBarRuleRows = 1;
    metrics.menuCellSize = 18;
    metrics.menuItemHeight = 18;
    metrics.menuSeparatorHeight = 8;
    metrics.menuTextPadX = 6;
    metrics.menuCheckWidth = 18;
    metrics.menuArrowWidth = 16;
    metrics.menuCheckSize = 13;
    metrics.popupBorder = 3;            // EDGE_RAISED + 1 menu ring
    metrics.scrollWidth = 16;
    metrics.scrollArrow = 16;
    metrics.scrollMinThumb = 8;
    metrics.thumbMetric = 16;
    metrics.minTrackWidth = 112;
    metrics.minTrackHeight = 27;
    metrics.shadowThickness = 2;
    metrics.thinShadow = 1;
    metrics.checkBoxSize = 13;
    metrics.checkTextGap = 4;
    metrics.pressedTextOffset = 1;
    metrics.defaultFrame = 1;
    metrics.focusInset = 4;
    metrics.focusLabelPad = 1;
    metrics.groupBoxTitleX = 8;
    metrics.comboArrowWidth = 16;
    metrics.statusPaneHeight = 20;
    metrics.statusTextPad = 3;
    metrics.sizeGripSize = 15;
    metrics.toolbarButtonPad = 3;
    metrics.toolbarSepWidth = 8;
    metrics.trackChannel = 4;
    metrics.trackThumbLong = 11;
    metrics.trackThumbShort = 20;
    metrics.trackTickLength = 3;
    // iconSize 32, smallIconSize 16, cursorSize 32, dragSize 4, doubleClickSize 4: as Motif
}

// The Win95 skin's painter: its palette and metrics are the Win95 defaults.
cWin95Painter::cWin95Painter()
{
    gwsSkinDefaults(GWS_SKIN_WIN95, m_palette, m_metrics);
}
