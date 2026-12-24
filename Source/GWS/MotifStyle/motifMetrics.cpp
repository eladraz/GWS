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
 * motifMetrics.cpp
 *
 * cMotifMetrics: the defaults of the Motif look, the
 * GetSystemMetrics mapping and the non-client border rule of ncBorder().
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/MotifStyle/motifMetrics.h"

// Win32 SM_* indices handled by the skin (the values are the Win32 ones)
enum
{
    SM_CXVSCROLL_ = 2, SM_CYHSCROLL_ = 3, SM_CYCAPTION_ = 4, SM_CXBORDER_ = 5, SM_CYBORDER_ = 6,
    SM_CXDLGFRAME_ = 7, SM_CYDLGFRAME_ = 8, SM_CYVTHUMB_ = 9, SM_CXHTHUMB_ = 10,
    SM_CXICON_ = 11, SM_CYICON_ = 12, SM_CXCURSOR_ = 13, SM_CYCURSOR_ = 14, SM_CYMENU_ = 15,
    SM_CXMIN_ = 28, SM_CYMIN_ = 29, SM_CXSIZE_ = 30, SM_CYSIZE_ = 31, SM_CXFRAME_ = 32,
    SM_CYFRAME_ = 33, SM_CXMINTRACK_ = 34, SM_CYMINTRACK_ = 35, SM_CXDOUBLECLK_ = 36,
    SM_CYDOUBLECLK_ = 37, SM_CXEDGE_ = 45, SM_CYEDGE_ = 46, SM_CXSMICON_ = 49, SM_CYSMICON_ = 50,
    SM_CYSMCAPTION_ = 51, SM_CXSMSIZE_ = 52, SM_CYSMSIZE_ = 53, SM_CXMENUSIZE_ = 54,
    SM_CYMENUSIZE_ = 55, SM_CXDRAG_ = 68, SM_CYDRAG_ = 69, SM_CXMENUCHECK_ = 71, SM_CYMENUCHECK_ = 72,
    SM_CYVSCROLL_ = 20, SM_CXHSCROLL_ = 21
};

cMotifMetrics::cMotifMetrics()
{
    shadowThickness = 2;
    thinShadow = 1;
    edgeWidth = 2;
    frameWidth = 4;
    dlgFrameWidth = 3;
    borderWidth = 1;
    captionHeight = 20;
    captionButton = 16;
    captionButtonGap = 2;
    smallCaptionHeight = 16;
    captionCellWidth = 16;
    captionCellHeight = 16;
    captionRuleRows = 0;
    smallCellWidth = 14;
    smallCellHeight = 14;
    menuCellSize = 16;
    menuBarRuleRows = 0;
    thumbMetric = 12;
    minTrackWidth = 112;
    minTrackHeight = 28;
    menuBarHeight = 20;
    menuItemHeight = 20;
    menuSeparatorHeight = 6;
    menuTextPadX = 8;
    menuCheckWidth = 20;
    menuArrowWidth = 16;
    menuCheckSize = 13;
    popupBorder = 2;
    scrollWidth = 16;
    scrollArrow = 16;
    scrollMinThumb = 12;
    checkBoxSize = 13;
    checkTextGap = 6;
    pressedTextOffset = 1;
    defaultFrame = 1;
    focusInset = 3;
    focusLabelPad = 1;
    groupBoxTitleX = 8;
    comboArrowWidth = 16;
    statusPaneHeight = 20;
    statusTextPad = 3;
    sizeGripSize = 15;
    toolbarButtonPad = 3;
    toolbarSepWidth = 8;
    trackChannel = 4;
    trackThumbLong = 11;
    trackThumbShort = 20;
    trackTickLength = 3;
    iconSize = 32;
    smallIconSize = 16;
    cursorSize = 32;
    dragSize = 4;
    doubleClickSize = 4;
}

bool cMotifMetrics::getSystemMetric(uint32 smIndex, int32& value) const
{
    int32 v = 0;
    switch (smIndex)
    {
    case SM_CXVSCROLL_:
    case SM_CYHSCROLL_:     v = scrollWidth; break;
    case SM_CYVSCROLL_:
    case SM_CXHSCROLL_:     v = scrollArrow; break;
    case SM_CYCAPTION_:     v = captionHeight; break;
    case SM_CXBORDER_:
    case SM_CYBORDER_:      v = borderWidth; break;
    case SM_CXDLGFRAME_:
    case SM_CYDLGFRAME_:  v = dlgFrameWidth; break;
    case SM_CYVTHUMB_:
    case SM_CXHTHUMB_:      v = thumbMetric; break;
    case SM_CXICON_:
    case SM_CYICON_:        v = iconSize; break;
    case SM_CXCURSOR_:
    case SM_CYCURSOR_:      v = cursorSize; break;
    case SM_CYMENU_:        v = menuBarHeight; break;
    case SM_CXMIN_:
    case SM_CXMINTRACK_:    v = minTrackWidth; break;
    case SM_CYMIN_:
    case SM_CYMINTRACK_:    v = minTrackHeight; break;
    case SM_CXSIZE_:        v = captionCellWidth; break;
    case SM_CYSIZE_:        v = captionCellHeight; break;
    case SM_CXFRAME_:
    case SM_CYFRAME_:       v = frameWidth; break;
    case SM_CXDOUBLECLK_:
    case SM_CYDOUBLECLK_:   v = doubleClickSize; break;
    case SM_CXEDGE_:
    case SM_CYEDGE_:        v = edgeWidth; break;
    case SM_CXSMICON_:
    case SM_CYSMICON_:      v = smallIconSize; break;
    case SM_CYSMCAPTION_:   v = smallCaptionHeight; break;
    case SM_CXSMSIZE_:      v = smallCellWidth; break;
    case SM_CYSMSIZE_:      v = smallCellHeight; break;
    case SM_CXMENUSIZE_:
    case SM_CYMENUSIZE_:    v = menuCellSize; break;
    case SM_CXDRAG_:
    case SM_CYDRAG_:        v = dragSize; break;
    case SM_CXMENUCHECK_:
    case SM_CYMENUCHECK_:   v = menuCheckSize; break;
    default:
        return false;
    }
    value = v;
    return true;
}

int32 cMotifMetrics::ncBorder(bool thickFrame, bool dlgFrame, bool border, bool clientEdge) const
{
    int32 b = 0;
    if (thickFrame)
        b = frameWidth;
    else if (dlgFrame)
        b = dlgFrameWidth;
    else if (border)
        b = borderWidth;
    if (clientEdge)
        b += edgeWidth;
    return b;
}
