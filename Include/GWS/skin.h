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

#ifndef __TBA_STL_GWS_SKIN_H
#define __TBA_STL_GWS_SKIN_H

/*
 * skin.h
 *
 * Defines the 'skin' concept. The skin is a set of colors and factory for all
 * controls in the system.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "xStl/data/string.h"
#include "GWS/gwsdef.h"
#include "GWS/color.h"
#include "GWS/display.h"
#include "GWS/font.h"

/*
 * Forward controls declarations.
 */
class cScrollBar;
class cButton;
class cCaret;
class cEdit;
class cTextControl;
class cPixmapControl;
class cMainWindow;
class cListbox;

/*
 * class cSkin
 *
 * Interface for the skin creator. The skin is a factory for control creation.
 * The developed GWS application should use the cButton interface. In order to
 * get a pointer to the interface, the application uses the skin to create the
 * control.
 * IMPORTANT NOTE:
 *    All the function here instance objects using the 'new()' operator. The
 *    resource should be destroy by the application. In order to accomplish
 *    that, the application should wrap the constructed object with a smart-
 *    pointer object.
 *    Our suggestion is that the type of the smart-pointer will be:
 *        cButton* pButton = cSkin::createButton();
 *        cSmartPtr<cWnd> variable(pButton);
 *        pButton->create(...)
 *
 *    The conversion to cWnd saves a lot of compiled space, because the virtual
 *    table of the cWnd is not doubled or tripled...
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cSkin
{
public:
    /*
     * Virtual destructor
     */
    virtual ~cSkin();

    /** @brief Stable identifiers returned by each skin's getSkinValue(). */
    enum
    {
        // The MotifStyle directory and code. (C) Elad raz
        MotifSkin = 0,
        /** @brief The rounded, palette-driven modern skin. */
        ModernSkin = 1,
        /** @brief The flat, 16-color Borland skin. */
        BorlandSkin = 2,
    };

    // Functions

    /*
     * Return the down-cast object. This is a safety function used to avoid
     * using different skin platform.
     */
    virtual uint32 getSkinValue() = 0;

    /*
     * These are set of factories functions which instance the buttons/scroll/
     * editbox for the skin...
     */

    /*
     * Return a new construct object which implement the button interface
     * according to this skin.
     */
    virtual cButton* createNewButton() = 0;

    /*
     * Return a new construct object which implement the scroll-bar interface
     * according to this skin.
     */
    virtual cScrollBar* createNewScrollBar() = 0;

    /*
     * Return a new construct object which implement the caret interface
     * according to this skin.
     */
    virtual cCaret* createNewCaret() = 0;

    /*
     * Return a new construct object which implement the caret interface
     * according to this skin.
     */
    virtual cEdit* createNewEditbox() = 0;

    /*
     * Return a new construct object which implement the text-control object
     */
    virtual cTextControl* createNewTextControl() = 0;

    /*
     * Return a new construct object which implement the list-box object
     */
    virtual cListbox* createNewListbox() = 0;

    /*
     * Return a new construct object which implement the pixmap-control object
     */
    virtual cPixmapControl* createNewPixmapControl() = 0;

    /*
     * Return a new construct object which implement the main-window object
     */
    virtual cMainWindow* createMainWindow() = 0;

    // Simple GUI functions

    /*
     * Output messages from the application to the user. Can be overload
     * and implement according to a different GUI (like status bar...)
     * The default implementation is to create message box according to
     * the current skin.
     *
     * caption - The caption of the message-box.
     * message - The message to show
     * flags   - The flags of the message-box. TODO!
     */
    virtual void messageBox(const cDisplay& display,
                            const cString&  caption,
                            const cString&  message,
                            uint32          messageFlags) = 0;


    /* Editbox attributes */
    cFont  m_fontEditText;
    cColor m_colorCaret;
    cColor m_colorEditText;
    cColor m_colorEditBackground;
    cColor m_colorEditSelectionBackground;
    cColor m_colorEditSelectionForeground;

    /* Listbox attributes */
    cFont  m_fontListbox;
    cColor m_colorListboxBackground;
    cColor m_colorListboxText;
    cColor m_colorListboxSelectedText;
    cColor m_colorListboxSelectedBackground;
    cColor m_colorListboxSelectedFocus;
    cColor m_colorListboxFocus;

    /* Button attributes */
    cFont  m_fontButtonText;
    cColor m_colorButtonFace;
    cColor m_colorButtonShadow;
    cColor m_colorButtonText;

    /* Scroll-bar */
    cColor m_colorScrollBackground; // The buttons of the scroll are buttons...
    guint  m_hscrollDefaultHeight;
    guint  m_vscrollDefaultWidth;

    /* Main-window attributes */
    cFont  m_fontWindowText;             // The font for the window control.
    cFont  m_fontWindowTitleText;        // The font for the window title.
    cColor m_colorWindowBackground;      // The color for the window background
    cColor m_colorWindowText;            // The color for the text inside the window
    cColor m_colorWindowInactiveCaption; // The color of the caption when the window is not active
    cColor m_colorWindowActiveCaption;   // The color of the caption when the window is active


    /*cColor m_color_ActiveBorder;
      cColor m_color_ActiveCaption;*/

protected:
    cSkin(// The colors for the button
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

          // The colors for the listbox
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
          const cFont& fontWindowTitleText);
};

#endif // __TBA_STL_GWS_SKIN_H
