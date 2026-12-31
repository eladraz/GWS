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

#ifndef __TBA_STL_GWS_MODERN_SKIN_H
#define __TBA_STL_GWS_MODERN_SKIN_H

/**
 * @file modernSkin.h
 * @brief Factory for the palette-driven modern GWS controls.
 * @author Elad Raz
 */

#include "GWS/skin.h"

/**
 * @brief Creates controls using the modern GWS palette and rounded controls.
 * @details Buttons and edit boxes use the modern rounded appearance. Other
 * controls are supplied by the existing Motif implementations, using this
 * skin's palette attributes.
 */
class cModernSkin : public cSkin
{
public:
    /** @brief Initialize the skin from cModernStyle::current(). */
    cModernSkin();

    /** @brief Return the stable cSkin::ModernSkin identifier. */
    virtual uint32 getSkinValue();

    /** @brief Create a button with the modern rounded appearance. */
    virtual cButton* createNewButton();

    /** @brief Create the Motif-compatible scroll bar control. */
    virtual cScrollBar* createNewScrollBar();

    /** @brief Create a caret using this skin's accent color. */
    virtual cCaret* createNewCaret();

    /** @brief Create an edit box with a modern rounded frame. */
    virtual cEdit* createNewEditbox();

    /** @brief Create the Motif-compatible text control. */
    virtual cTextControl* createNewTextControl();

    /** @brief Create the Motif-compatible list box. */
    virtual cListbox* createNewListbox();

    /** @brief Create the Motif-compatible pixmap control. */
    virtual cPixmapControl* createNewPixmapControl();

    /** @brief Create the Motif-compatible main window. */
    virtual cMainWindow* createMainWindow();

    /** @brief Display a message box (not implemented by this backend). */
    virtual void messageBox(const cDisplay& display,
                            const cString& caption,
                            const cString& message,
                            uint32 messageFlags);
};

#endif // __TBA_STL_GWS_MODERN_SKIN_H
