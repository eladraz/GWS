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

#ifndef __TBA_GWSTEST_H
#define __TBA_GWSTEST_H

/*
 * GWStest.h
 *
 * Header of the GWS test application.
 * The test application is a set of controls with all kinds of skins.
 * The user must manually (I haven't found a way to test all options)
 * play with the application and fix up bugs.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/skin.h"
#include "GWS/application.h"
#include "GWS/editbox.h"
#include "GWS/button.h"
#include "GWS/scrollbar.h"
#include "GWS/pixmap.h"
#include "GWS/listbox.h"
#include "GWS/textControl.h"
#include "GWS/pixmapControl.h"
#include "GWS/mainwnd.h"

/*
 * class cTestApp
 *
 * The GWS test application
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cTestApp : public cApplication
{
public:
    /*
     * Constructor. Init the application.
     */
    cTestApp();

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
     * The function create a simple main-window application which contains
     * menu and edit-box.
     *
     * Returns 'true'  if the application succeeded with the initialize and message
     *                 loop should be created.
     * Returns 'false' if the application failed and the application should terminate
     *                 the function 'exitInstance()' will still be called.
     */
    virtual bool initInstance();

    /*
     * Utility function. The function tries to load an image from a filename. The
     * function tries to match the file-format into cImage object. The function
     * translates the image into a pixmap and loads it into the display where
     * the cPixmap has constructed.
     *
     * filename - The name of the image file
     * pixmap   - Will be filled with the pixmap object.
     *
     * The function returns the success status
     */
    bool loadImage(const cString& filename,
                   cPixmap&       pixmap);

private:
    // The edit box component.
    cSmartPtr<cWnd> m_editBox;

    // The exit button component. TODO!
    cSmartPtr<cWnd> m_exitButton;

    // The message-box test button. TODO!
    cSmartPtr<cWnd> m_msgboxButton;

    // The text-control component.
    cSmartPtr<cWnd> m_textControl;

    // The pixmap-control component
    cSmartPtr<cWnd> m_pixmapControl;

    // The pixmap-control component
    cSmartPtr<cWnd> m_pixmapScale;

    // The list-box control
    cSmartPtr<cWnd> m_listBox;
};

#endif // __TBA_GWSTEST_H
