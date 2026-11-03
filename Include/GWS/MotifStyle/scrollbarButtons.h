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

#ifndef __TBA_STL_GWS_MOTIF_SCROLLBAR_BUTTON_H
#define __TBA_STL_GWS_MOTIF_SCROLLBAR_BUTTON_H


/*
 * scrollbarButtons.h
 *
 * Create the buttons for the scroll bar. These button has a draw of an arrow
 * (Or whatever you draw) upon them.
 * Yes I know I can't draw. What do you want from me? I can program...!
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "GWS/wnd.h"
#include "GWS/dc.h"
#include "GWS/font.h"
#include "GWS/skin.h"
#include "GWS/rect.h"
#include "GWS/point.h"
#include "GWS/ControlsImpl/m_button.h"
#include "GWS/MotifStyle/button.h"


/*
 * cMotifStyleButton
 *
 * A button with a simple drawing of an arrow.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMotifStyleScrollBarButton : public cMotifStyleButton
{
public:
    // cMotifStyleScrollBarButton(cSkin *skin);

    /*
     * The different button drawing styles.
     */
    typedef enum
    {
        // The draw will be up arrow
        ArrowUp,
        // The draw will be down arrow
        ArrowDown,
        // The draw will be left arrow
        ArrowLeft,
        // The draw will be right arrow
        ArrowRight
    } MotifScrollsArrows;

    /*
     * Create a button on a parent window. Creates a simple cWnd object.
     *
     * display - The display to be use.
     * parent  - The parent window where the button will be created. Although
     *           some graphic system will allow to create a button by itself
     *           (without a parent), we strongly recommend to pass a non-NULL
     *           value.
     * skin    - The skin of the button. Used to determine variable for the
     *           button. Notice that the skin type must be working with the
     *           button type.
     * buttonName - The name that will be shown over the button. Some skins
     *              can take advantage the name as unique identifier to the
     *              button attributes (Like putting images)...
     * region   - The region where the button will be created at.
     * flags    - This is button flags, for now the value is equal to zero.
     * command  - The message to be passed to the 'parent' window inside the
     *            'onCommand()' function when the button is pressed.
     *            NoCommand means that the parent will not gets the
     *            notification about the button.
     * extra    - Data that will be sent back to the parent.
     */
    // Expose the base class create() overload which is hidden by this one
    using cMotifStyleButton::create;

    virtual void create(const cDisplay&     display,
                        const cWnd*         parent,
                        cSmartPtr<cSkin>    skin,
                        MotifScrollsArrows  type,
                        const cRect&        region,
                        cWnd::WindowFlags   flags,
                        commandType         command = INVALID_COMMAND,
                        cSmartPtr<cPackage> extra   = cSmartPtr<cPackage>(NULL));

    // Message cracking

    /*
     * Draw the button text, which is a stupid arrow.
     * Don't blame me! You can improve this drawing.
     * I never will learn how to draw.
     */
    virtual void onPaint(cDC & dc);

private:
    // The type of the button.
    MotifScrollsArrows m_type;
};

#endif // __TBA_STL_GWS_MOTIF_SCROLLBAR_BUTTON_H
