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
/*
 * skin.cpp
 *
 * MotifStyle implementation
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "GWS/gwsdef.h"
#include "GWS/color.h"
#include "GWS/display.h"
#include "GWS/font.h"
#include "GWS/scrollbar.h"
#include "GWS/button.h"
#include "GWS/caret.h"
#include "GWS/editbox.h"
#include "GWS/listbox.h"
#include "GWS/mainwnd.h"
#include "GWS/MotifStyle/scrollbar.h"
#include "GWS/MotifStyle/editbox.h"
#include "GWS/MotifStyle/button.h"
#include "GWS/MotifStyle/caret.h"
#include "GWS/MotifStyle/listbox.h"
#include "GWS/MotifStyle/skin.h"
#include "GWS/MotifStyle/textControl.h"
#include "GWS/MotifStyle/pixmapControl.h"
#include "GWS/MotifStyle/mainwnd.h"

// Calculate the width of the scrolling longest character ('m')
const cString MotifTextHorizontalLength('m');

cMotifSkin::cMotifSkin() :
    cSkin(// The colors for the button
          cColor(255,255,255), // m_colorButtonFace
          cColor(  0,  0,  0), // m_colorButtonText
          cColor(196,196,196), // m_colorButtonShadow
          // The colors for the scrollbar
          cColor(205,205,205), // m_colorScrollBackground
          // The colors for the editbox
          cColor(  0,  0,  0), // m_colorCaret
          cColor(  0,  0,  0), // m_colorEditText
          cColor(196,196,196), // m_colorEditBackground
          cColor(  0,  0,  0), // m_colorEditSelectionBackground,
          cColor(255,255,255), // m_colorEditSelectionForeground,
          // The colors for the listbox
          cColor(196,196,196), // m_colorListboxBackground
          cColor(  0,  0,  0), // m_colorListboxText
          cColor(255,255,255), // m_colorListboxSelectedText
          cColor(  0,  0,  0), // m_colorListboxSelectedBackground
          cColor(255,255,255), // m_colorListboxSelectedFocus
          cColor(255,255,255), // m_colorListboxFocus
          // The colors for the main-window
          cColor(255,255,255), // m_colorWindowBackground
          cColor(  0,  0,  0), // m_colorWindowText
          cColor(240,240,240), // colorWindowInActiveCaption
          cColor(220,220,220) ,// colorWindowActiveCaption
          // Scrolling
          15, // m_hscrollDefaultHeight
          15, // m_vscrollDefaultWidth

    // Fonts
    #if defined(GWS_WIN32)
        /* Windows fonts */
        cFont(15, false, false, "Arial MT Black"), // m_fontButtonText
        cFont(15, true, false, "Arial"), // m_fontEditText
        cFont(15, true, false, "Arial"), // m_fontListbox
        cFont(15, true, false, "Arial"), // m_fontWindowText
        cFont(17, true, false, "Arial")  // m_fontWindowTitleText
    #elif defined(GWS_COCOA)
        /* macOS fonts (CoreText font names) */
        cFont(15, true,  false, "Arial"), // m_fontButtonText
        cFont(15, true,  false, "Arial"), // m_fontEditText
        cFont(15, true,  false, "Arial"), // m_fontListbox
        cFont(15, true,  false, "Arial"), // m_fontWindowText
        cFont(17, true,  false, "Arial")  // m_fontWindowTitleText
    #elif defined(GWS_X11)
        /* X11 fonts (XLFD family names) */
        cFont(14, false, false, "adobe-courier"),
        cFont(12, true,  false, "adobe-helvetica"),
        cFont(12, true,  false, "adobe-helvetica"),
        cFont(14, false, false, "adobe-helvetica"),
        cFont(14, false, false, "adobe-helvetica")
    #else
        #error "Unsupported platform!"
    #endif
    ), // cSkin()
    // The caret attributes
    m_caretCX(90),     // divided by 100
    m_caretCY(20),     // divided by 100
    m_caretBlink(350)  // The DOS blinking!
{
}

uint32 cMotifSkin::getSkinValue()
{
    return cSkin::MotifSkin;
}

cButton* cMotifSkin::createNewButton()
{
    return (cButton*)(new cMotifStyleButton());
}

cScrollBar* cMotifSkin::createNewScrollBar()
{
    return (cScrollBar*)(new cMotifScrollBar());
}

cCaret* cMotifSkin::createNewCaret()
{
    return (cCaret*)(new cMotifCaret(m_colorCaret,
                                     m_caretCY,
                                     m_caretCX,
                                     m_caretBlink));
}

cEdit* cMotifSkin::createNewEditbox()
{
    return (cEdit*)(new cMotifEdit());
}

cTextControl* cMotifSkin::createNewTextControl()
{
    return (cTextControl*)(new cMotifText());
}

cPixmapControl* cMotifSkin::createNewPixmapControl()
{
    return (cPixmapControl*)(new cMotifPixmap());
}

cListbox* cMotifSkin::createNewListbox()
{
    return (cListbox*)(new cMotifStyleListbox());
}

cMainWindow* cMotifSkin::createMainWindow()
{
    return (cMainWindow*)(new cMotifMainWindow());
}

void cMotifSkin::messageBox(const cDisplay& display,
                            const cString&  caption,
                            const cString&  message,
                            uint32          messageFlags)
{
    // Not ready yet.
    ASSERT(false);
}
