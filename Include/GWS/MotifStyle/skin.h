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

#ifndef __TBA_STL_GWS_MOTIF_SKIN_H
#define __TBA_STL_GWS_MOTIF_SKIN_H


/*
 * skin.h
 *
 * Declare on the class cMotifSkin, the class define the attributes of all
 * windows, button, editbox, list.. etc. for the MotifStyle skin.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "GWS/gwsdef.h"
#include "GWS/color.h"
#include "GWS/skin.h"
#include "GWS/display.h"
#include "GWS/font.h"
#include "GWS/listbox.h"
#include "GWS/scrollbar.h"
#include "GWS/button.h"
#include "GWS/caret.h"
#include "GWS/editbox.h"
#include "GWS/textControl.h"
#include "GWS/pixmapControl.h"
#include "GWS/mainwnd.h"
#include "GWS/MotifStyle/motifPaint.h"

/*
 * class cMotifSkin
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMotifSkin : public cSkin
{
public:
    /* Fill up constructor */
    cMotifSkin();

    /*
     * Return the down-cast object. This is a safety function used to avoid
     * using different skin platform.
     */
    virtual uint32 getSkinValue();

    /*
     * These are set of factories functions which instance the buttons/scroll/
     * editbox for the skin...
     */

    /*
     * Return a new construct object which implement the button interface
     * according to this skin.
     */
    virtual cButton* createNewButton();

    /*
     * Return a new construct object which implement the scroll-bar interface
     * according to this skin.
     */
    virtual cScrollBar* createNewScrollBar();

    /*
     * Return a new construct object which implement the caret interface
     * according to this skin.
     */
    virtual cCaret* createNewCaret();

    /*
     * Return a new construct object which implement the caret interface
     * according to this skin.
     */
    virtual cEdit* createNewEditbox();

    /*
     * Return a new construct object which implement the text-control object
     */
    virtual cTextControl* createNewTextControl();

    /*
     * Return a new construct object which implement the pixmap-control object
     */
    virtual cPixmapControl* createNewPixmapControl();

    /*
     * Return a new construct object which implement the list-box object
     */
    virtual cListbox* createNewListbox();

    /*
     * Return a new construct object which implement the main-window object
     */
    virtual cMainWindow* createMainWindow();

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
                            uint32          messageFlags);

public:
    // The Motif painters of this skin: the palette and the metrics the painters draw with.
    virtual cMotifPainter& getPainter() { return m_painter; }
    virtual const cMotifPainter& getPainter() const { return m_painter; }

    // Public members

    /* Caret attributes */
    // The caret relative width
    guint m_caretCX;
    // The caret relative height
    guint m_caretCY;
    // The default blinking of the caret in milliseconds
    guint m_caretBlink;

private:
    // The painters of getPainter()
    cMotifPainter m_painter;
};

// Calculate the width of the scrolling longest character ('m')
extern const cString MotifTextHorizontalLength;

#endif // __TBA_STL_GWS_MOTIF_SKIN_H
