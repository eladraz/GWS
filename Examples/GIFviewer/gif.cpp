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

/*
 * gif.cpp
 *
 * GIF viewer for graphics systems
 *
 * Shows the first frame of sample.gif in a window sized to the picture.
 *
 * (C) Elad Raz, T.B.A.
 * September 2002
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/gwsPrecompiled.h"

/* xStl include */
#include "xStl/types.h"
#include "xStl/except/exception.h"
#include "xStl/data/smartptr.h"
#include "xStl/stream/fileStream.h"

/* GWS include files */
#include "GWS/display.h"
#include "GWS/application.h"
#include "GWS/wnd.h"
#include "GWS/mainwnd.h"
#include "GWS/skin.h"
#include "GWS/pixmap.h"
#include "GWS/pixmapControl.h"

/* Picture handlers */
#include "Vision/image/image.h"
#include "Vision/image/imageGif.h"

/* The skin to be used */
#include "GWS/MotifStyle/skin.h"

/* My application include files */
#include "gif.h"

// The GIF file, next to the executable (see cApplication::getResourcePath).
static const character GIFVIEWER_FILENAME[] = XSTL_STRING("sample.gif");
static const character GIFVIEWER_TITLE[]    = XSTL_STRING("GIFviewer");
static const character GIFVIEWER_ERROR[]    = XSTL_STRING("Cannot load sample.gif");

// The space between the picture and the window border.
static const gint GIFVIEWER_MARGIN = 5;




/*
 * The One and only global
 * cApplication virtual instance.
 *
 * Create the application.
 */
cMyApp theapp;




/*
 * Constructor and destructor of the cMyApp application.
 * The display is handled by the GWS system (the default display).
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
 * cMyApp::initInstance
 *
 * Load the picture, create the main-window with the size of the picture
 * plus a margin, and show the picture in a pixmap-control.
 */
bool cMyApp::initInstance()
{
    /* Load the first frame of the GIF file */
    cGIFImage image;
    cPixmap   pixmap(m_display);
    XSTL_TRY
    {
        cString name(GIFVIEWER_FILENAME);
        cFileStream stream(cApplication::getResourcePath(name));
        image.loadGif(stream);
        pixmap.init(image);
    }
    XSTL_CATCH(...)
    {
        messageBox(GIFVIEWER_TITLE, GIFVIEWER_ERROR, 0);
        return false;
    }

    const gint width  = (gint)image.imageWidth;
    const gint height = (gint)image.imageHeight;

    /* Create main window, sized to the picture */
    cMainWindow* mainWnd = m_skin->createMainWindow();
    m_mainWindow = cSmartPtr<cWnd>(mainWnd);
    mainWnd->create(m_display,     // The display to be use
                    NULL,          // There isn't any parent
                    m_skin,
                    GIFVIEWER_TITLE,
                    cWnd::getCenterLocation(m_display,
                                            width  + 2 * GIFVIEWER_MARGIN,
                                            height + 2 * GIFVIEWER_MARGIN));

    /* Show the picture inside the window */
    cPixmapControl* pixmapControl = m_skin->createNewPixmapControl();
    m_pixmapControl = cSmartPtr<cWnd>(pixmapControl);
    pixmapControl->create(m_display,
                          mainWnd,
                          m_skin,
                          pixmap,
                          cRect(GIFVIEWER_MARGIN,
                                GIFVIEWER_MARGIN,
                                GIFVIEWER_MARGIN + width,
                                GIFVIEWER_MARGIN + height),
                          0);

    return true;
}
