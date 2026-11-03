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
 * console.cpp
 *
 * The first full-application written for
 * GWS system.
 * Improved graphic console workstation.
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
#include "GWS/skin.h"
#include "GWS/dc.h"
#include "GWS/color.h"
#include "GWS/font.h"
#include "GWS/editbox.h"
#include "GWS/pixmap.h"

/* Picture handlers */
#include "Vision/image/image.h"
#include "Vision/image/imageBmp.h"

/* The skin to be used */
#include "GWS/MotifStyle/skin.h"

/* My application include files */
#include "console.h"

// The size of the console, which is the size of the background picture.
static const guint CONSOLE_WIDTH  = 800;
static const guint CONSOLE_HEIGHT = 600;

// The location of the exit button inside the console.
static const gint CONSOLE_EXIT_X = 0;
static const gint CONSOLE_EXIT_Y = 0;

// The location of the editbox inside the console (below the title bar).
static const gint CONSOLE_EDIT_LEFT   = 0;
static const gint CONSOLE_EDIT_TOP    = 55;
static const gint CONSOLE_EDIT_RIGHT  = 800;
static const gint CONSOLE_EDIT_BOTTOM = 550;

// The window title and the resources (next to the executable, see
// cApplication::getResourcePath).
static const character CONSOLE_TITLE[]         = XSTL_STRING("xConsole");
static const character CONSOLE_BACKGROUND[]    = XSTL_STRING("Pictures/main.bmp");
static const character CONSOLE_EXIT_NORMAL[]   = XSTL_STRING("Pictures/exit_normal.bmp");
static const character CONSOLE_EXIT_UP[]       = XSTL_STRING("Pictures/exit_up.bmp");
static const character CONSOLE_EXIT_DOWN[]     = XSTL_STRING("Pictures/exit_down.bmp");
static const character CONSOLE_FALLBACK_TEXT[] =
    XSTL_STRING("Cannot load the pictures from the Pictures directory");

/*
 * loadBmpPixmap
 *
 * Load a BMP file installed with the program into 'pixmap'.
 * Returns false if the file is missing or cannot be decoded.
 */
static bool loadBmpPixmap(const character* filename, cPixmap& pixmap)
{
    XSTL_TRY
    {
        cString name(filename);
        cFileStream stream(cApplication::getResourcePath(name));
        cBMPImage image;
        image.loadBMP(stream);
        pixmap.init(image);
        return true;
    }
    XSTL_CATCH(...)
    {
        return false;
    }
}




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
cMyApp::cMyApp() :
    m_editBox(NULL)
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
 * Called when the application is executed. Creates the console window
 * and the editbox over it.
 */
bool cMyApp::initInstance()
{
    /* Create main window. Without the pictures, use a system border. */
    cConsoleMainWindow* mainWnd = new cConsoleMainWindow(m_display);
    m_mainWindow = cSmartPtr<cWnd>(mainWnd);
    mainWnd->loadPictures();

    cWnd::WindowFlags flags = cWnd::GWS_WNDFLAGS_BACK_PAINT;
    if (!mainWnd->hasPictures())
    {
        flags |= cWnd::GWS_WNDFLAGS_WINDOW_BORDER | cWnd::GWS_WNDFLAGS_APPLICATION;
    }

    mainWnd->create(m_display,
                    NULL,               // There isn't any parent
                    CONSOLE_TITLE,
                    cWnd::getCenterLocation(m_display, CONSOLE_WIDTH, CONSOLE_HEIGHT),
                    cColor(192, 192, 192),
                    flags);

    /* Create the edit box, transparent over the background */
    cRect editboxRect(CONSOLE_EDIT_LEFT,  CONSOLE_EDIT_TOP,
                      CONSOLE_EDIT_RIGHT, CONSOLE_EDIT_BOTTOM);

    cEdit* editBox = m_skin->createNewEditbox();
    m_editBox = cSmartPtr<cWnd>(editBox);
    editBox->create(m_display,     // Display
                    mainWnd,       // Parent
                    m_skin,        // Skin
                    editboxRect,   // Rectangle
                    // Window flags
                    cWnd::GWS_WNDFLAGS_CHILD |
                    cWnd::GWS_WNDFLAGS_TRANSPARENT,
                    // Viewport flags
                    0,
                    // Editbox flags
                    cEdit::EditBoxMultiline);

    /* Change the font of the editbox */
    editBox->setFont(cFont(20, true, false, "Courier New"));

    return true;
}




/*
 * cConsoleMainWindow::cConsoleMainWindow
 *
 * The pixmaps are created on the display, and loaded by 'loadPictures'.
 */
cConsoleMainWindow::cConsoleMainWindow(const cDisplay& display) :
    m_background(display),
    m_exitNormal(display),
    m_exitUp(display),
    m_exitDown(display),
    m_exitState(ExitNormal),
    m_exitPressed(false),
    m_hasPictures(false)
{
    // The drag helper moves this window
    setParent(this);
}

bool cConsoleMainWindow::loadPictures()
{
    m_hasPictures = loadBmpPixmap(CONSOLE_BACKGROUND,  m_background) &&
                    loadBmpPixmap(CONSOLE_EXIT_NORMAL, m_exitNormal) &&
                    loadBmpPixmap(CONSOLE_EXIT_UP,     m_exitUp)     &&
                    loadBmpPixmap(CONSOLE_EXIT_DOWN,   m_exitDown);

    if (m_hasPictures)
    {
        m_exitRect = cRect(CONSOLE_EXIT_X, CONSOLE_EXIT_Y,
                           CONSOLE_EXIT_X + (gint)m_exitNormal.getWidth(),
                           CONSOLE_EXIT_Y + (gint)m_exitNormal.getHeight());
    }
    return m_hasPictures;
}

bool cConsoleMainWindow::hasPictures() const
{
    return m_hasPictures;
}

/*
 * cConsoleMainWindow::onPaint
 *
 * Draw the background picture and the exit button picture. Without the
 * pictures draw a plain background with a message.
 */
void cConsoleMainWindow::onPaint(cDC& dc)
{
    if (!m_hasPictures)
    {
        dc.setForegroundColor(cColor(192, 192, 192));
        dc.fillRect(0, 0, CONSOLE_WIDTH, CONSOLE_HEIGHT);
        dc.textout(10, 10, CONSOLE_FALLBACK_TEXT);
        return;
    }

    dc.draw(0, 0, m_background);

    switch (m_exitState)
    {
    case ExitUp:
        dc.draw(m_exitRect.getUpperLeftX(), m_exitRect.getUpperLeftY(), m_exitUp);
        break;
    case ExitDown:
        dc.draw(m_exitRect.getUpperLeftX(), m_exitRect.getUpperLeftY(), m_exitDown);
        break;
    case ExitNormal:
    default:
        dc.draw(m_exitRect.getUpperLeftX(), m_exitRect.getUpperLeftY(), m_exitNormal);
        break;
    }
}

/*
 * Mouse handling
 *
 * A press over the exit button shows the pressed picture and grabs the mouse.
 * Releasing the button over the exit button closes the window, which ends the
 * application. A press anywhere else starts dragging the window.
 */
void cConsoleMainWindow::onLButtonDown(uint32 flags, const cPoint& point)
{
    if (!m_hasPictures)
    {
        return;
    }

    if (hitExit(point))
    {
        m_exitPressed = true;
        grabMouse();
        setExitState(ExitDown);
        return;
    }

    handleLeftButtonDown(point);
}

void cConsoleMainWindow::onLButtonUp(uint32 flags, const cPoint& point)
{
    if (m_exitPressed)
    {
        m_exitPressed = false;
        releaseGrab();

        bool clicked = hitExit(point);
        setExitState(clicked ? ExitUp : ExitNormal);
        if (clicked)
        {
            // Closing the main window ends the application.
            close();
        }
        return;
    }

    handleLeftButtonUp(point);
}

void cConsoleMainWindow::onMouseMove(uint32 flags, const cPoint& point)
{
    if (!m_hasPictures)
    {
        return;
    }

    if (m_exitPressed)
    {
        setExitState(hitExit(point) ? ExitDown : ExitUp);
        return;
    }

    if (handleMouseMove(point))
    {
        return;
    }

    setExitState(hitExit(point) ? ExitUp : ExitNormal);
}

bool cConsoleMainWindow::hitExit(const cPoint& point) const
{
    return (point.getX() >= m_exitRect.getUpperLeftX()) &&
           (point.getX() <  m_exitRect.getBottomRightX()) &&
           (point.getY() >= m_exitRect.getUpperLeftY()) &&
           (point.getY() <  m_exitRect.getBottomRightY());
}

void cConsoleMainWindow::setExitState(ExitState state)
{
    if (state == m_exitState)
    {
        return;
    }
    m_exitState = state;
    invalidate(m_exitRect);
}
