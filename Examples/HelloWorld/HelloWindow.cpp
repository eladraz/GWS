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
#include "xStl/except/exception.h"
#include "xStl/except/trace.h"
#include "xStl/stream/fileStream.h"
#include "GWS/application.h"
#include "GWS/button.h"
#include "GWS/color.h"
#include "GWS/dc.h"
#include "GWS/display.h"
#include "GWS/editbox.h"
#include "GWS/skin.h"
#include "GWS/wnd.h"
#include "Vision/image/image.h"
#include "Vision/image/imageBmp.h"

#include "HelloWindow.h"

/*
 * HelloWindow.cpp
 *
 * Implementation of the class cHelloWindow. The build copies katie.bmp next
 * to the executable, where cApplication::getResourcePath finds it.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

// The picture to show, next to the executable (see cApplication::getResourcePath)
#define PICTURE_FILE "katie.bmp"

/*
 * static bool loadPicture(cBMPImage& image)
 *
 * Load the PICTURE_FILE bitmap into 'image'. Returns false if the file is
 * missing or cannot be decoded.
 */
static bool loadPicture(cBMPImage& image)
{
    bool loaded = false;
    XSTL_TRY
    {
        cFileStream file(cApplication::getResourcePath(PICTURE_FILE));
        image.loadBMP(file);
        loaded = true;
    }
    XSTL_CATCH(cException&)
    {
        TRACE(TRACE_MEDIUM, "Cannot load the picture, a generated one is used");
    }
    return loaded;
}

/*
 * static void generateImage(cImage& image)
 *
 * Fallback picture: a 128x96 color gradient.
 */
static void generateImage(cImage& image)
{
    const uint32 width  = 128;
    const uint32 height = 96;
    image.createNewImage(width, height, 24, 4);
    for (uint32 y = 0; y < height; y++)
    {
        for (uint32 x = 0; x < width; x++)
        {
            color rgba;
            rgba.red   = (channelFormat)(x * 2);
            rgba.green = 0;
            rgba.blue  = (channelFormat)(y * 2);
            rgba.alpha = 0;
            image.putPixel(x, y, rgba);
        }
    }
}

/*
 * cHelloWindow::cHelloWindow()
 *
 * The constructor. Creates the font from the skin and the pixmap of the
 * picture. This constructor is called before the window is created.
 */
cHelloWindow::cHelloWindow() :
    m_font(cApplication::getApp()->getSkin()->m_fontWindowText),
    m_pixDoggy(cApplication::getApp()->m_display)
{
    cBMPImage image;
    if (!loadPicture(image))
    {
        generateImage(image);
    }
    m_pixDoggy.init(image);
}

/*
 * void cHelloWindow::onCreate()
 *
 * Callback. Called after the window is created at the system.
 * Creates the exit button and the edit-box.
 */
void cHelloWindow::onCreate()
{
    const cDisplay& display = cApplication::getApp()->m_display;
    cSmartPtr<cSkin> skin = cApplication::getApp()->m_skin;

    /* Create the exit button */
    cButton* exitButton = skin->createNewButton();
    m_exitButton = cSmartPtr<cWnd>(exitButton);
    exitButton->create(display,
                       this,
                       skin,
                       "Exit",
                       cRect(225, 92, 285, 118),
                       0,
                       CLICK_EXIT);

    /* Create the edit-box */
    cEdit* editBox = skin->createNewEditbox();
    m_editBox = cSmartPtr<cWnd>(editBox);
    editBox->create(display,
                    this,
                    skin,
                    cRect(100, 50, 400, 70),
                    cWnd::GWS_WNDFLAGS_CHILD |
                    cWnd::GWS_WNDFLAGS_WINDOW_BORDER |
                    cWnd::GWS_WNDFLAGS_USEBACKGROUND |
                    cWnd::GWS_WNDFLAGS_BACK_PAINT,
                    0,
                    0);
}

/*
 * void cHelloWindow::onPaint(cDC& dc)
 *
 * Callback. Called any-time that the window needs to be refreshed.
 */
void cHelloWindow::onPaint(cDC& dc)
{
    cString message("Hello, I love this world!!!");

    /* Callback to the standard window drawing */
    cWnd::onPaint(dc);

    dc.setFont(m_font);
    dc.setBackgroundColor(cColor(255, 255, 255));
    dc.setForegroundColor(cColor(0, 0, 0));

    guint textWidth = dc.getTextWidth(message, m_font);
    guint windowWidth = getWindowRect().getWidth();
    dc.textout((gint)(windowWidth >> 1) - (gint)(textWidth >> 1), 10, message);

    dc.draw(45, 130, m_pixDoggy);
}

/*
 * void cHelloWindow::onCommand(commandType command, cSmartPtr<cPackage> extra)
 *
 * Callback. Any command sent from the child controls is dispatched here.
 */
void cHelloWindow::onCommand(commandType command, cSmartPtr<cPackage> extra)
{
    switch (command)
    {
    case CLICK_EXIT:
        // The user pressed the EXIT button
        close();
        break;
    default:
        break;
    }
}
