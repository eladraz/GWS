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

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "xStl/except/assert.h"
#include "GWS/display.h"
#include "GWS/application.h"
#include "GWS/wnd.h"
#include "GWS/skin.h"
#include "GWS/color.h"

// The skin to be used
#include "GWS/MotifStyle/skin.h"

// My application include files
#include "t_gws.h"
#include "HelloWindow.h"

/*
 * t_gws.cpp
 *
 * Demo for the GWS capabilities. This file is basic struct and will be
 * expanded with a "Wizard".
 *
 * Author: Elad Raz <e@eladraz.com>
 */

/*
 * The One and only global cApplication virtual instance.
 * The GWS library creates the application when it starts.
 */
cMyApp theapp;

/*
 * Constructor and destructor of the cMyApp application.
 * The display is opened by the application, see cApplication::openDisplay().
 */
cMyApp::cMyApp()
{
}

cMyApp::~cMyApp()
{
}

void cMyApp::createSkin()
{
    m_skin = cSmartPtr<cSkin>((cSkin*)(new cMotifSkin()));
}

/*
 * bool cMyApp::initInstance()
 *
 * Called when the application is executed. Creates the main window.
 */
bool cMyApp::initInstance()
{
    ASSERT(m_skin.getPointer() != NULL);

    /* Create main window */
    cHelloWindow* mainWnd = new cHelloWindow();
    m_mainWindow = cSmartPtr<cWnd>(mainWnd);
    mainWnd->create(m_display,
                    NULL,
                    "T.B.A. Hello World, first application",
                    cWnd::getCenterLocation(m_display, 500, 490),
                    cColor(255, 255, 255),
                    cWnd::GWS_WNDFLAGS_APPLICATION |
                    cWnd::GWS_WNDFLAGS_USEBACKGROUND);

    return true;
}
