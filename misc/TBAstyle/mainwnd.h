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

#ifndef __TBA_STL_GWS_TBASTYLE_MAIN_WND_H
#define __TBA_STL_GWS_TBASTYLE_MAIN_WND_H


/*
 * mainwnd.h
 *
 * Class-1 window of T.B.A. stl.
 * The window background is an image.
 */


#include <xStl/types.h>
#include <xStl/string.h>
#include <xStl/GWS/gwsdef.h>
#include <xStl/GWS/mainwnd.h>
#include <xStl/GWS/pixmap.h>
#include <xStl/GWS/dc.h>

#include "button.h"


#define GWSCOMMAND_TBAstyle_MAINWINDOW_EXIT (0xFF00)


/*
 * cTBAMainWindow
 *
 * Declaration and implementation of
 * level-1 windows.
 */
class cTBAMainWindow : public cMainWindow
{
public:
    cTBAMainWindow(cPixmap & background,
                   cPixmap & exitNormal,
                   cPixmap & exitUp,
                   cPixmap & exitDown,
                   cPoint  exitLocation = cPoint(0,0));
    ~cTBAMainWindow() {};

    virtual void create (cDisplay & display, cWnd *parent, cString window_name, cPoint location);
    virtual void OnPaint(cDC &dc);

    virtual void OnLButtonDown(DWORD nFlags, cPoint point);
    virtual void OnLButtonUp  (DWORD nFlags, cPoint point);
    virtual void OnMouseMove  (DWORD nFlags, cPoint point);

    virtual void OnCommand(DWORD command, void *extra);

private:
    /* Private members */
    cPixmap m_wndBackground;
    cPixmap m_exitDown, m_exitNormal, m_exitUp;
    cPoint  m_exitLocation;

    cTBAButton * m_exit;

    /* Draging */
    BOOL    m_isDrag;
    cPoint  m_lastPosition;

};



/*
 * Constructors
 *
 * Copy the pixmap and save window-attributes
 */
cTBAMainWindow::cTBAMainWindow(cPixmap & background,
                               cPixmap & exitNormal,
                               cPixmap & exitUp,
                               cPixmap & exitDown,
                               cPoint  exitLocation /* = cPoint(0,0)*/) :
    m_wndBackground(background),
    m_exitNormal(exitNormal),
    m_exitUp(exitUp),
    m_exitDown(exitDown),
    m_exitLocation(exitLocation)
{
    m_isDrag = FALSE;
}


/*
 * Draging
 *
 * The draging is when the user press over the left-button
 * and move the window.
 */
void cTBAMainWindow::OnLButtonDown(DWORD nFlags, cPoint point)
{
    /* Enter draging */
    m_isDrag       = TRUE;
    m_lastPosition = point;
    grab_mouse();
}
void cTBAMainWindow::OnLButtonUp(DWORD nFlags, cPoint point)
{
    if (m_isDrag)
    {
        m_isDrag = FALSE;
        release_grab();
    }
}
void cTBAMainWindow::OnMouseMove(DWORD nFlags, cPoint point)
{
    if (m_isDrag)
    {
        /* This is a draging move */
        /* The mouse is capture   */
   		cRect rect = get_window_rect();

        int x = rect.get_upper_left().get_x()-(m_lastPosition.get_x()-point.get_x());
        int y = rect.get_upper_left().get_y()-(m_lastPosition.get_y()-point.get_y());

		set_window_rect(cRect(x,y,x + rect.get_width(),y + rect.get_height()));
    }
}





/*
 * Create window
 *
 * The window is a fix size according to the picture.
 */
void cTBAMainWindow::create(cDisplay & display, cWnd *parent, cString window_name, cPoint location)
{
    cColor color;
    cRect  rect = cRect(location,
                        cPoint(m_wndBackground.get_width()  + location.get_x(),
                               m_wndBackground.get_height() + location.get_y()));
    cWnd::create(display, parent, window_name, rect, color, 0);

    /* Create the exit button */
    cRect region(m_exitLocation.get_x(), m_exitLocation.get_y(),
                 m_exitLocation.get_x() + m_exitNormal.get_width(),
                 m_exitLocation.get_y() + m_exitNormal.get_height());

    m_exit = new cTBAButton(m_exitNormal, m_exitUp, m_exitDown);
    m_exit->create(display, this, NULL, cString("exit"), region, 0, GWSCOMMAND_TBAstyle_MAINWINDOW_EXIT);
}



/*
 * Paint function
 *
 * Draw the main window on the screen
 */
void cTBAMainWindow::OnPaint(cDC &dc)
{
    /* Only draw the picture */
    dc.draw(0,0, m_wndBackground);
}



/*
 * Command handler
 *
 * Handle all incomming events
 */
void cTBAMainWindow::OnCommand(DWORD command, void *extra)
{
    if (command == GWSCOMMAND_TBAstyle_MAINWINDOW_EXIT)
    {
        close();
    }
}



#endif
