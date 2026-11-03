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

#ifndef __TBA_STL_GWS_MAIN_WND_H
#define __TBA_STL_GWS_MAIN_WND_H

/*
 * mainwnd.h
 *
 * The abstract class for level-1 main window.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/wnd.h"
#include "GWS/skin.h"
#include "GWS/dockable.h"


/*
 * class cMainWindow
 *
 * The main-window are window with operation-system decoration. The OS
 * decoration may include exit-button, minimize, resize button etc...
 * The feature for the main-window:
 *   - Menu-bars. This window have a build in support for managing the
 *     menu-bars and dispatch the commands into internal functions.
 *   - Status-bars. The status-bar contains information about the
 *     window.
 *   - Tool-bar. A set of commands with icons.
 *   - Any other 'dockable' window.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMainWindow : public cWnd // TODO: public cContainer!
{
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    /*
     * The creation style use for the main-window.
     */
    enum MainWindowFlags {
        // The window can change it's size (otherwise the window is fixed)
        WindowResizable  = 1,
        // This flag ensure that the window will be "normal" for the rest of
        // the operation system windowing. This flag pops up other flags from
        // this enum according to the class implementation.
        // For example, this flag can be equal (For windows) to the following
        // flags:
        //     WindowResizable | WindowExitButton | WindowsMinimizeButton |
        //     WindowMaximizeButton | WindowTitle
        WindowDefault    = 2,
        // The window should contain the skin full decoration. Otherwise the
        // window is painted with MINIMUM decoration as possible
        WindowDecoration = 4,
        // The generated window will contain an exit button which terminate the
        // application.
        WindowExitButton = 8,
        // The generated window will contain a maximized button that will resize
        // the window to the maximum size that the display approves.
        WindowMaximizeButton = 16,
        // The generated window will contain a minimized window which hides the
        // window into the operation-system task scheduler.
        WindowsMinimizeButton = 32,
        // The generated window will be draw with the window-name as a title for
        // the window.
        WindowTitle    = 64,
        // If this flag is on then the user can 'drag' the window into a
        // different location
        WindowMoveable = 128
    };

    /*
     * Create a 'main-window' window. The window arrange the controls which can
     * be menus, toolbars, other main-window, buttons etc... inside it and gets
     * commands from them.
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
     * windowName - The display window title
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
                        MainWindowFlags     flags = WindowDefault) = 0;

    /*
     * TODO: Create cContainer class.
     *
     * The function append a dockable window into the main-window. When a
     * dockable linked to a main-window. The window can decide how to
     * locate the lockable, draw the decoration for the lockable etc..
     *
     * dockableWindow - A constructed (and generate) dockable object. The
     *                  dockable will receive commands from the main-window
     *                  only.
     */
    //virtual void appendDockable(cSmartPtr<cDockableWindow> dockableWindow);
};

#endif // __TBA_STL_GWS_MAIN_WND_H
