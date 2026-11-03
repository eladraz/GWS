/*
 * Copyright (c) 2000-2007, Elad Raz. All rights reserved.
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
 * skin.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/skin.h"

cSkin::~cSkin()
{
}

cSkin::cSkin( // The colors for the button
              const cColor& colorButtonFace,
              const cColor& colorButtonText,
              const cColor& colorButtonShadow,

              // The colors for the scrollbar
              const cColor& colorScrollBackground,

              // The colors for the editbox
              const cColor& colorCaret,
              const cColor& colorEditText,
              const cColor& colorEditBackground,
              const cColor& colorEditSelectionBackground,
              const cColor& colorEditSelectionForeground,

              // The color for the listbox
              const cColor& colorListboxBackground,
              const cColor& colorListboxText,
              const cColor& colorListboxSelectedText,
              const cColor& colorListboxSelectedBackground,
              const cColor& colorListboxSelectedFocus,
              const cColor& colorListboxFocus,

              // The colors for the main-window
              const cColor& colorWindowBackground,
              const cColor& colorWindowText,
              const cColor& colorWindowInactiveCaption,
              const cColor& colorWindowActiveCaption,

              // Scrolling
              guint hscrollDefaultHeight,
              guint vscrollDefaultWidth,

              // Fonts
              const cFont& fontButtonText,
              const cFont& fontEditText,
              const cFont& fontListbox,
              const cFont& fontWindowText,
              const cFont& fontWindowTitleText) :

    // The initialization order follows the declaration order in skin.h.

    // The editbox
    m_fontEditText(fontEditText),
    m_colorCaret(colorCaret),
    m_colorEditText(colorEditText),
    m_colorEditBackground(colorEditBackground),
    m_colorEditSelectionBackground(colorEditSelectionBackground),
    m_colorEditSelectionForeground(colorEditSelectionForeground),
    // The listbox
    m_fontListbox(fontListbox),
    m_colorListboxBackground(colorListboxBackground),
    m_colorListboxText(colorListboxText),
    m_colorListboxSelectedText(colorListboxSelectedText),
    m_colorListboxSelectedBackground(colorListboxSelectedBackground),
    m_colorListboxSelectedFocus(colorListboxSelectedFocus),
    m_colorListboxFocus(colorListboxFocus),
    // The button
    m_fontButtonText(fontButtonText),
    m_colorButtonFace(colorButtonFace),
    m_colorButtonShadow(colorButtonShadow),
    m_colorButtonText(colorButtonText),
    // The scrollbar
    m_colorScrollBackground(colorScrollBackground),
    m_hscrollDefaultHeight(hscrollDefaultHeight),
    m_vscrollDefaultWidth(vscrollDefaultWidth),
    // The main-window
    m_fontWindowText(fontWindowText),
    m_fontWindowTitleText(fontWindowTitleText),
    m_colorWindowBackground(colorWindowBackground),
    m_colorWindowText(colorWindowText),
    m_colorWindowInactiveCaption(colorWindowInactiveCaption),
    m_colorWindowActiveCaption(colorWindowActiveCaption)
{
}
