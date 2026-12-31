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

#ifndef __TBA_NOTEPAD_H
#define __TBA_NOTEPAD_H

/*
 * notepad.h
 *
 * Header of the notepad application. The notepad shows a file editor beside
 * a scratch pane in a resizable split view.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/skin.h"
#include "GWS/application.h"
#include "GWS/editbox.h"

/*
 * class cNotepadApp
 *
 * The notepad application
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cNotepadApp : public cApplication
{
public:
    /*
     * Constructor. Init the application.
     */
    cNotepadApp();
    virtual ~cNotepadApp();

    // Virtual functions

    /*
     * Callback function. Called to init the m_skin member for the application
     * requested skin.
     */
    virtual void createSkin();

    /*
     * Callback function. Called when the application is start to be loading
     * an instance. The programmer should overload this function and init
     * the application.
     *
     * The function creates a main-window application with a file editor,
     * resizable scratch pane and status bar.
     *
     * Returns 'true'  if the application succeeded with the initialize and message
     *                 loop should be created.
     * Returns 'false' if the application failed and the application should terminate
     *                 the function 'exitInstance()' will still be called.
     */
    virtual bool initInstance();

protected:
    /*
     * Called when new file is required to be loaded. The file translate the file
     * from a binary format (Maybe unicode format, or half text-half binary file)
     * into the editbox
     *
     * filename - The file to be loaded
     * editBox  - Will be changed with the new file context
     */
    void loadFile(const cString& filename, cEdit* editBox);


private:
    // The split view and its caller-owned child controls.
    cSmartPtr<cWnd> m_splitView;
    cSmartPtr<cWnd> m_editBox;
    cSmartPtr<cWnd> m_scratchEdit;
    cSmartPtr<cWnd> m_statusBar;

    // Shared font for the document and scratch editors.
    cFont m_font;
};

#endif // __TBA_NOTEPAD_H
