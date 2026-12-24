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

#ifndef __TBA_STL_GWS_APPLICATION_H
#define __TBA_STL_GWS_APPLICATION_H

/*
 * application.h
 *
 * Defines the 'application' concept. The application are the initialize and
 * termination function of the system. By overloading this function and imp-
 * lement application code, your application can be load to the system.
 * All you need to do is to construct a driven-implemented class of the
 * cApplication object and your code will be running at any platform!
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/wnd.h"
#include "GWS/display.h"
#include "GWS/skin.h"
#include "GWS/library.h"



/*
 * class cApplication
 *
 * This class is a singleton and should be declare only one during
 * the life-time of the application
 * TODO:
 *   Create a list of window created, and enable on-the-fly skin replacement.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cApplication
{
public:
    /*
     * Default constructor.
     */
    cApplication();

    /*
     * Virtual destructor. Free all resources.
     */
    virtual ~cApplication();

    /*
     * This function opens the default display of the system. Overwrite this
     * function if you wish to open other display.
     * The default implementation is empty, which means that the default
     * display will be used in the system.
     * The function will be called after the constructor.
     */
    virtual void openDisplay();

    /*
     * Callback function. Called to init the m_skin member for the application
     * requested skin.
     */
    virtual void createSkin() = 0;

    /*
     * Returns the skin use in the application.
     */
    virtual cSkin* getSkin();

    /*
     * Callback function. Called when the application is start to be loading
     * an instance. The programmer should overload this function and init
     * the application.
     *
     * Returns 'true'  if the application succeed with the initialize and message
     *                 loop should be created.
     * Returns 'false' if the application failed and the application should terminate
     *                 the function 'exitInstance()' will still be called.
     */
    virtual bool initInstance() = 0;

    /*
     * Called right before the application is about to be terminate.
     */
    virtual void exitInstance();


    /*
     * Output messages from the different to the user. Can be overload
     * and implement according to a different GUI (like status bar...)
     * The default implementation is to create message box according to
     * the current skin.
     *
     * caption - The caption of the message-box.
     * message - The message to show
     * flags   - The flags of the message-box. TODO!
     */
    virtual void messageBox(const cString& caption,
                            const cString& message,
                            uint32         flags);

    /*
     * Library mode: use this application object without letting GWS own
     * main() and the event loop. The caller's main() constructs the cApplication
     * subclass, then calls initialize() instead of letting GWS' main run:
     * openDisplay(), createSkin() and initInstance() are called in that order,
     * exactly as the classic start does, and the window system connection is
     * opened for cGwsLibrary (GWS/library.h; init() of the library afterwards is a
     * no-op that joins it). The caller then runs its own loop with pumpEvents().
     * Programs that need no skin or cWnd widgets use cGwsLibrary
     * directly and never create a cApplication.
     *
     * argc, argv - The command line (reserved, as in the classic start).
     *
     * Returns true if initInstance() returned true. On false (or an exception,
     * which is printed and also gives false) the application is already shut
     * down (exitInstance() was called). Throws GWS_ERROR_APPLICATION_INIT if the
     * library mode is already active.
     */
    bool initialize(int argc, const char** argv);

    /*
     * Leave the library mode: exitInstance(), release the main window and the
     * connection (cGwsLibrary::shutdown()). The destructor does it when the
     * program forgot. Safe to call twice.
     */
    void shutdown();

    /*
     * One iteration of the window system loop: the same as
     * cGwsLibrary::pumpEvents(wait, timeoutMs) (cWnd callbacks, cWnd timers,
     * painting; surface events are queued for cGwsLibrary::getEvent()). Returns
     * the number of activities handled; sets the quit state (isQuitRequested())
     * when the main window was closed.
     */
    uint32 pumpEvents(bool wait, uint32 timeoutMs = GWS_WAIT_FOREVER);

    /*
     * Same as cGwsLibrary::hasPendingEvents().
     */
    bool hasPendingEvents();

    /*
     * The descriptor to poll() for window system activity (the X11 connection,
     * -1 if none) and the wake up descriptor: same as cGwsLibrary::getPollFd() and
     * getWakeupFd().
     */
    int getPollFd();
    int getWakeupFd();

    /*
     * true once the main window was closed or cGwsLibrary::requestQuit() was
     * called, the condition that ends the classic loop. The library-mode loop
     * should end when it becomes true.
     */
    bool isQuitRequested() const;

    /*
     * true between initialize() and shutdown().
     */
    bool isLibraryMode() const;

    /*
     * Returns pointer to the one and only (singleton) application
     */
    static cApplication* getApp();

    /*
     * Returns the path of a file installed with the program, such as a
     * picture. 'name' is relative to the directory of the executable (it may
     * contain directories, e.g. "Pictures/main.bmp"). On macOS, the Resources
     * directory of the application bundle (<exe>/../Resources/) is tried next.
     * If the file is in neither, 'name' is returned unchanged, so it is opened
     * relative to the current directory.
     */
    static cString getResourcePath(const cString& name);

public:
    // Public members

    // The skin use to create the windows in the system
    cSmartPtr<cSkin> m_skin;

    // This is the pointer to the main window. When this window destroyed
    // the message loop ended and the application terminate.
    cSmartPtr<cWnd> m_mainWindow;

    // The display for the application. Created when the 'openDisplay' function
    // called.
    cDisplay m_display;

private:
    // true between initialize() and shutdown()
    bool m_libraryMode;
};

#endif // __TBA_STL_GWS_APPLICATION_H
