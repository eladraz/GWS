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
 * GWStest.cpp
 *
 * The test application is a set of controls with all kinds of skins.
 * The user must manually (I haven't found a way to test all options)
 * play with the application and fix up bugs.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "xStl/except/exception.h"
#include "xStl/except/assert.h"
#include "xStl/data/string.h"
#include "xStl/stream/fileStream.h"
#include "GWS/display.h"
#include "GWS/application.h"
#include "GWS/wnd.h"
#include "GWS/view.h"
#include "GWS/skin.h"
#include "GWS/dc.h"
#include "GWS/pixmap.h"
#include "Vision/image/image.h"
#include "Vision/image/imageBmp.h"

// The skin to be used.
#include "GWS/MotifStyle/skin.h"

// My application include files
#include "GWStest.h"

// The picture shown in the pixmap controls, next to the executable.
static const character GWSTEST_PICTURE[] = XSTL_STRING("test.bmp");

/*
 * The One and only global cApplication virtual instance.
 * Creates the application when the message-loop starts to run.
 */
cTestApp theapp;

/*
 * The properties of the test window.
 */
static const character TEST_TITLE[] = XSTL_STRING("Test");
static const guint TEST_WIDTH  = 625;
static const guint TEST_HEIGHT = 320;

cTestApp::cTestApp() :
    m_editBox(NULL),
    m_exitButton(NULL),
    m_msgboxButton(NULL),
    m_textControl(NULL),
    m_pixmapControl(NULL),
    m_pixmapScale(NULL),
    m_listBox(NULL)
{
}

void cTestApp::createSkin()
{
    m_skin = cSmartPtr<cSkin>((cSkin*)(new cMotifSkin()));
}

bool cTestApp::initInstance()
{
    ASSERT(m_skin.getPointer() != NULL);

    /* Create main window */
    cMainWindow* mainWindow = m_skin->createMainWindow();
    m_mainWindow = cSmartPtr<cWnd>(mainWindow);
    mainWindow->create(m_display,     // The display to be use
                       NULL,          // There isn't any parent
                       m_skin,        // The skin to be used.
                       TEST_TITLE,    // Title
                       cWnd::getCenterLocation(m_display, TEST_WIDTH, TEST_HEIGHT));

    /* Create the exit-button */
    cRect exitRect(570, 20, 610, 40);
    cButton* exitButton = m_skin->createNewButton();
    m_exitButton = cSmartPtr<cWnd>(exitButton);
    exitButton->create(m_display,
                       m_mainWindow,
                       m_skin,
                       "Exit",
                       exitRect,
                       0
                       /*exitCommand*/);

    /* Create a single line edit box */
    cRect editboxRect(455, 20, 560, 40);
    cEdit* editBox = m_skin->createNewEditbox();
    m_editBox = cSmartPtr<cWnd>(editBox);
    editBox->create(m_display,    // Display
                    m_mainWindow, // Parent
                    m_skin,       // Skin
                    editboxRect,  // Rectangle
                    // Flags
                    // Window flags
                    cWnd::GWS_WNDFLAGS_CHILD |
                    cWnd::GWS_WNDFLAGS_WINDOW_BORDER |
                    cWnd::GWS_WNDFLAGS_USEBACKGROUND |
                    cWnd::GWS_WNDFLAGS_BACK_PAINT,
                    // Viewport flags
                    0,
                    // Editbox flags,
                    0);

    /* Create the label of the edit box */
    cRect textRect(410, 20, 470, 40);
    cTextControl* textControl = m_skin->createNewTextControl();
    m_textControl = cSmartPtr<cWnd>(textControl);
    textControl->create(m_display,
                        m_mainWindow,
                        m_skin,
                        "Editbox:",
                        textRect,
                        cWnd::GWS_WNDFLAGS_CHILD,
                        cTextControl::AlignLeft);

    // Create the listbox
    cRect listRect(410, 50, 610, 150);
    cListbox* listbox = m_skin->createNewListbox();
    m_listBox = cSmartPtr<cWnd>(listbox);
    listbox->create(m_display,
                    m_mainWindow,
                    m_skin,
                    "Listbox",
                    listRect,
                    0,
                    cView::VerticalScroller |
                    cView::AutomaticVerticalScroller);

    listbox->appendString("Elad");
    listbox->appendString("Raz");
    listbox->appendString("T.B.A.");
    listbox->appendString("RAZtech");
    listbox->appendString("FirstWord");
    listbox->appendString("SecondWord");
    listbox->appendString("ThirdWord");
    listbox->appendString("FourthWord");

    cRect pixmapRect(5, 10, 405, 310);
    cRect pixmapScaleRect(410, 160, 610, 310);
    cPixmap npx(m_display);
    if (loadImage(GWSTEST_PICTURE, npx))
    {
        cPixmapControl* pixmapControl = m_skin->createNewPixmapControl();
        m_pixmapControl = cSmartPtr<cWnd>(pixmapControl);
        pixmapControl->create(m_display,
                              m_mainWindow,
                              m_skin,
                              npx,
                              pixmapRect,
                              cPixmapControl::PixmapEnlarge);

        cPixmapControl* pixmapScale = m_skin->createNewPixmapControl();
        m_pixmapScale = cSmartPtr<cWnd>(pixmapScale);
        pixmapScale->create(m_display,
                            m_mainWindow,
                            m_skin,
                            npx,
                            pixmapScaleRect,
                            cPixmapControl::PixmapScale);
    }

    return true;
}

bool cTestApp::loadImage(const cString& filename,
                         cPixmap&       pixmap)
{
    // For now the function loads only BMP files
    XSTL_TRY
    {
        // Open the file as a stream
        cFileStream bmpFile(cApplication::getResourcePath(filename));
        // Decode the BMP file into a device independent image
        cBMPImage image;
        image.loadBMP(bmpFile);
        // Translate into pixmap
        pixmap.init(image);
        return true;
    }
    XSTL_CATCH(...)
    {
        TRACE(TRACE_MEDIUM, XSTL_STRING("Cannot load BMP file"));
        return false;
    }
}
