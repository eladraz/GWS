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

#ifndef __TBA_STL_GWS_MOTIF_MAIN_WND_H
#define __TBA_STL_GWS_MOTIF_MAIN_WND_H

/*
 * mainwnd.h
 *
 * Create the class of a Motif style looking main-window.  This class is base
 * on the DC drawing of the GWS system in order to create and draw the main-
 * window.
 * The drawing is not so pretty, because the Motif implementation is only a
 * template to the real thing.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/wnd.h"
#include "GWS/dockable.h"
#include "GWS/mainwnd.h"
#include "GWS/ControlsImpl/m_dragable.h"


/*
 * class cMotifMainWindow
 *
 * Draws the motif main-window decoration.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMotifMainWindow : public cMainWindow,
                         public cDragable
{
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    /*
     * Default constructor
     */
    cMotifMainWindow();

    /*
     * Create a 'main-window' window. The window arrange the controls which can
     * be menus, toolbars, other main-window, buttons etc... inside it and gets
     * commands from them.
     * The function create a normal window in the operation system without any
     * decoration. The function draw a simple title, create minimize/maximize
     * and exit buttons.
     * TODO: Creates the main-window window manager factory.
     *
     * display - The display for the created window.
     * parent  - The parent window. If this variable is NULL then the parent
     *           window will be the default 'getDesktop()' pointer for the
     *           'display'
     *           NOTE: This parameter is a simple pointer (and not a smart-
     *                 pointer) since if the parent dead, killed or whatever
     *                 most graphic system will automatic kill the children,
     *                 This is the reason why the m_parent shouldn't be touch
     *                 when 'onDestroy' or the destructor are called!
     * windowName - The display window title.
     * region  - The region of the window. This is the coordinate for the
     *           window. For advanced window, which have a shape mask use
     *           the 'setShapeMask' function. These functions, however doesn't
     *           apply for all graphic system.
     *
     * Throws exception (FAILED) if the window creation is failed.
     */
    virtual void create(const cDisplay&     display,
                        const cWnd*         parent,
                        cSmartPtr<cSkin>    skin,
                        const cString&      windowName,
                        const cRect&        region,
                        cMainWindow::MainWindowFlags flags =
                                cMainWindow::WindowDefault);

    /*
     * The window painting method. Called when the main-window should be draw.
     */
    virtual void onPaint(cDC& dc);

    /*
     * Return the title of the window.
     */
    virtual cString getWindowName();

    /*
     * Change the window displayed title.
     *
     * name - The new window name
     */
    virtual void setWindowName(const cString& name);

    /*
     * Return the rectangle without the added decoration.
     */
    virtual cRect getWindowRect();

    /*
     * Change the position of the rectangle. Increase/decrease the client
     * rectangle.
     */
    virtual void setWindowRect(const cRect& rect);

    /*
     * Called when the mouse left button first pressed. The function drag
     * the window if the point is over the title, or changes the window
     * size if the point is over the edges.
     *
     * flags - The flags for the mouse.
     * point - The current point of the mouse.
     */
    virtual void onLButtonDown(uint32 flags, const cPoint& point);

    /*
     * Called when the mouse left button released. Stop the dragging or
     * the window resizing.
     *
     * flags - The flags for the mouse.
     * point - The current point of the mouse.
     */
    virtual void onLButtonUp(uint32 nFlags, const cPoint& point);

    /*
     * Called when the mouse change its location inside the window. Resizing
     * or moving the window position if the drag operation started
     *
     * flags - The flags for the mouse.
     * point - The current point of the mouse.
     */
    virtual void onMouseMove(uint32 flags, const cPoint& point);

private:
    // The skin for the main-window
    cSmartPtr<cSkin> m_skin;

    // The title of the window
    cString m_title;

    // The height of the title.
    guint m_titleHeight;

    // The space for the window
    cRect m_mainWndRect;

    // The old call rectangle.
    cRect m_oldRect;
};

#endif // __TBA_STL_GWS_MOTIF_MAIN_WND_H
