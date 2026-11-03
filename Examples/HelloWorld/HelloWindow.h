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

#ifndef __HELLO_WINDOW_H
#define __HELLO_WINDOW_H

/*
 * HelloWindow.h
 *
 * Declare the main window of the HelloWorld example: a window with an
 * edit-box, an exit button and a picture.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/wnd.h"
#include "GWS/dc.h"
#include "GWS/font.h"
#include "GWS/pixmap.h"

// Command sent to the window when the exit button is pressed
#define CLICK_EXIT (0x100)

/*
 * class cHelloWindow
 *
 * The main window of the example. The window owns its controls, so they are
 * destroyed together with it.
 */
class cHelloWindow : public cWnd
{
public:
    /*
     * Constructor. Loads the picture. Called before the window is created,
     * so the skin and the display must already be initialized.
     */
    cHelloWindow();

    /*
     * Callback. Called after the window is created, creates the controls.
     */
    virtual void onCreate();

    /*
     * Callback. Draws the text and the picture.
     */
    virtual void onPaint(cDC& dc);

    /*
     * Callback. Receives the commands of the child controls.
     */
    virtual void onCommand(commandType command, cSmartPtr<cPackage> extra);

private:
    // The font of the text
    cFont m_font;

    // The picture drawn inside the window
    cPixmap m_pixDoggy;

    // The child controls
    cSmartPtr<cWnd> m_exitButton;
    cSmartPtr<cWnd> m_editBox;
};

#endif // __HELLO_WINDOW_H
