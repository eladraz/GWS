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
/*
 * TestViewport.cpp
 *
 * The viewport tester application. Shows a scrollable viewport (see
 * cCircleWnd) inside the main window.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "xStl/except/trace.h"
#include "xStl/except/exception.h"
#include "xStl/except/assert.h"
#include "xStl/data/string.h"
#include "GWS/display.h"
#include "GWS/application.h"
#include "GWS/wnd.h"
#include "GWS/skin.h"
#include "GWS/dc.h"
#include "GWS/color.h"

// The skin to be used.
#include "GWS/MotifStyle/skin.h"

// My application include files
#include "TestViewport.h"
#include "CircleWnd.h"

/*
 * The One and only global cApplication virtual instance.
 * Creates the application when the message-loop starts to run.
 */
cTestViewportApp theapp;

void cTestViewportApp::createSkin()
{
    m_skin = cSmartPtr<cSkin>((cSkin*)(new cMotifSkin()));
}

bool cTestViewportApp::initInstance()
{
    ASSERT(!m_skin.isEmpty());

    // Wrap the object as stack object
    m_mainWindow = cSmartPtr<cWnd>(&m_circleWnd, SMARTPTR_DESTRUCT_NONE);

    /* Create main window */
    m_circleWnd.create(m_display,
                       NULL,
                       "Circle window",
                       cWnd::getCenterLocation(m_display, 300, 300),
                       cColor(196, 196, 196),
                       cWnd::GWS_WNDFLAGS_USEBACKGROUND |
                       cWnd::GWS_WNDFLAGS_BACK_PAINT,
                       m_skin,
                       cView::AutomaticHorizontalScroller |
                       cView::HorizontalScroller |
                       cView::AutomaticVerticalScroller |
                       cView::VerticalScroller);

    return true;
}
