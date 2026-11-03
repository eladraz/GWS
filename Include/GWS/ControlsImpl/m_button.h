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

#ifndef __TBA_STL_GWS_MBUTTON_H
#define __TBA_STL_GWS_MBUTTON_H


/*
 * m_button.h
 *
 * Declare level-1 of button implementation. This class implement the button
 * using cWnd class and it's message events.
 * The class saves developing and code time from new control writers.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "GWS/wnd.h"
#include "GWS/button.h"
#include "GWS/dc.h"
#include "GWS/skin.h"

/*
 * cMButton
 *
 * Implement the communication of the button with the operation system.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMButton : public cButton
{
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    /*
     * Create a button on a parent window.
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
    virtual void create(const cDisplay&     display,
                        const cWnd*         parent,
                        cSmartPtr<cSkin>    skin,
                        const cString&      buttonName,
                        const cRect&        region,
                        cWnd::WindowFlags   flags,
                        commandType         command = INVALID_COMMAND,
                        cSmartPtr<cPackage> extra   = cSmartPtr<cPackage>(NULL)) = 0;

    // Additional class messages

    /*
     * Will be called if the button was clicked. The default implementation
     * sends events to the client window
     */
    virtual void onClick();

    /*
     * Will be called if the button was double-clicked. The default
     * implementation sends another click command
     */
    virtual void onDblClick();


    // Message cracking

    /*
     * Called to notify that the mouse was enter for the first time to the
     * window. This function is good for telling the button to light them-
     * self or changing the keyboard focus (Linux kind application)
     *
     * The button state will be change after this notification
     */
    virtual void onEnter();

    /*
     * Called when the mouse was left the area of the window. Used to taken
     * the focus from the window.
     *
     * The button state will be change after this notification
     */
    virtual void onLeave();

    /*
     * Handle the left button release. A click is generated if the button was
     * pressed.
     */
    virtual void onLButtonUp(uint32 nFlags, const cPoint& point);
    virtual void onLButtonDown(uint32 flags, const cPoint& point);
    virtual void onLButtonDoubleDown(uint32 flags, const cPoint& point);

    /*
     * In order to create your own button style you should overload this
     * function and create your own drawing implementation.
     *
     * Use the 'm_internalState' to determine the drawing type.
     *
     * virtual void onPaint(cDC & dc);
     */

protected:
    /*
     * Default constructor. Init the members of cMButton
     */
    cMButton();


    // Protected members

    // The name of the button
    cString m_buttonName;

    // The command to be send to the window
    commandType m_windowCommand;

    // The data to be transfer to the window
    cSmartPtr<cPackage> m_windowExtra;

    // The button internal state.
    cButton::ButtonStatus m_internalState;
};

#endif // __TBA_STL_GWS_MBUTTON_H
