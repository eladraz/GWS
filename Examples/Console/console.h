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

#ifndef __TBA_CONSOLE_H
#define __TBA_CONSOLE_H

/*
 * console.h
 *
 * Include file of the xConsole example. The console is a skinned main-window
 * whose background is a picture, with a picture exit button and a transparent
 * multi-line editbox over the background.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/application.h"
#include "GWS/wnd.h"
#include "GWS/dc.h"
#include "GWS/pixmap.h"
#include "GWS/ControlsImpl/m_dragable.h"

/*
 * class cConsoleMainWindow
 *
 * The main window of the console. The window is a borderless window with the
 * size of the background picture. The exit button is made of three pictures
 * (normal, hover and pressed). Clicking the exit button closes the window,
 * which ends the application. Dragging the window is done by any part of it
 * which is not the exit button (and not covered by the editbox).
 *
 * If the pictures cannot be loaded, the window is a plain window with a
 * message and a system border, so the application can still be closed.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cConsoleMainWindow : public cWnd, public cDragable
{
public:
    /*
     * Constructor. The display is needed to create the pixmaps.
     *
     * display - The display where the pictures are located.
     */
    cConsoleMainWindow(const cDisplay& display);

    /*
     * Load the background and the exit button pictures from the working
     * directory. Returns false if one of the pictures cannot be loaded.
     * Must be called before 'create()'.
     */
    bool loadPictures();

    /*
     * Returns true if the pictures were loaded by 'loadPictures()'.
     */
    bool hasPictures() const;

    // Message handlers
    virtual void onPaint(cDC& dc);
    virtual void onLButtonDown(uint32 flags, const cPoint& point);
    virtual void onLButtonUp(uint32 flags, const cPoint& point);
    virtual void onMouseMove(uint32 flags, const cPoint& point);

private:
    // The picture which is used for the exit button
    enum ExitState
    {
        ExitNormal,
        ExitUp,
        ExitDown
    };

    // Returns true if 'point' (client coordinates) is over the exit button
    bool hitExit(const cPoint& point) const;

    // Change the picture of the exit button and repaint it
    void setExitState(ExitState state);

    // The pictures of the window
    cPixmap m_background;
    cPixmap m_exitNormal;
    cPixmap m_exitUp;
    cPixmap m_exitDown;

    // The area of the exit button (empty if the pictures are missing)
    cRect m_exitRect;

    // The current picture of the exit button
    ExitState m_exitState;

    // True while the left button is pressed over the exit button
    bool m_exitPressed;

    // True if the pictures were loaded
    bool m_hasPictures;
};


/*
 * class cMyApp
 *
 * The xConsole application. Creates the console main-window and the editbox.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMyApp : public cApplication
{
public:
    cMyApp();
    ~cMyApp();

    /*
     * Callback function. Called to init the m_skin member (the Motif skin).
     */
    virtual void createSkin();

    /*
     * Callback function. Creates the main-window and the editbox.
     */
    virtual bool initInstance();

private:
    // The editbox over the background
    cSmartPtr<cWnd> m_editBox;
};


#endif
