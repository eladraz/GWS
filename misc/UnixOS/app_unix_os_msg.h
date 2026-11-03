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
 *   U    U  N    N  IIIII X     X
 *   U    U  NN   N    I    X   X
 *   U    U  N N  N    I     X X
 *   U    U  N  N N    I      X
 *   U    U  N   NN    I     X X
 *    UUUU   N    N  IIIII  X   X     XLib terminals
 *
 * (C) Elad Raz
 * T.B.A.
 */


#ifndef __TBA_XSTL_GWS_UNIX_APP_MESSAGES_H
#define __TBA_XSTL_GWS_WINDOWS_APP_MESSAGES_H


/*
 * app_win_os_msg_h
 *
 * This utily is a big case file which dispatch and
 * translate from Windows message into GWS windows
 * messages callback.
 */


#include <xStl/GWS/dcdef.h>
#include <xStl/GWS/wnddef.h>
#include <xStl/GWS/keycode.h>


#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/keysymdef.h>

/*
 * GWSUnixDispatch
 *
 * This function is the main entry for the Windows message
 */
void GWSUnixDispatch(cWnd *mWnd, XEvent &report)
{
    /* Keyboard variables */
    char           buffer;
    int            count;
    KeySym         keysym;
    XComposeStatus compose;


    switch (report.type)
    {
    case MapNotify:
        if (!mWnd->m_isCreated)
        {
            mWnd->OnCreate();
            mWnd->m_isCreated = TRUE;
        }
        break;
    case DestroyNotify:
        mWnd->OnDestroy();
        break;
    case MotionNotify:
        /* Should add translation to the state!!! */
        mWnd->OnMouseMove(report.xmotion.state, cPoint(report.xmotion.x, report.xmotion.y));
        break;
    case Expose:
        /* Unless this is the last contiguous expose, */
        /* don't draw the window                      */
        if (report.xexpose.count == 0)
        {
            /* Does we need to render into backgound image? */
            if (mWnd->m_backPaint)
            {
                cDC dc(mWnd->hDisplay, mWnd->hHandleExtra.m_back_paint, mWnd->m_scrollX, mWnd->m_scrollY);
                mWnd->OnPaint(dc);
                XFlush(mWnd->hDisplay.get_handle()->display);

                /* Flush the back-image */
                XCopyArea(mWnd->hDisplay.get_handle()->display,
                          mWnd->hHandleExtra.m_back_paint, mWnd->hHandle,
                          dc.get_handle(),
                          0,0,
                          mWnd->m_saveRect.get_width(), mWnd->m_saveRect.get_height(),
                          0,0);
            } else
            {
                /* Create the cDC device */
                cDC dc = mWnd->get_dc();
    		    mWnd->OnPaint(dc);
            }
            /* Flush the paint */
            XFlush(mWnd->hDisplay.get_handle()->display);
        }
        break;

    case ButtonPress:
        switch (report.xbutton.button)
        {
        case Button1:
            mWnd->OnLButtonDown(report.xbutton.state, cPoint(report.xbutton.x, report.xbutton.y));
            break;
        }
        break;

    case ButtonRelease:
        switch (report.xbutton.button)
        {
        case Button1:
            mWnd->OnLButtonUp(report.xbutton.state, cPoint(report.xbutton.x, report.xbutton.y));
            break;
        }
        break;


    case EnterNotify:
        mWnd->OnEnter();
        break;

    case LeaveNotify:
        mWnd->OnLeave();
        break;

    case KeyPress:
        /* Translate the virtual key code */
        count = XLookupString(&report.xkey,
                              &buffer,
                              1,
                              &keysym,
                              &compose);

        switch (keysym)
        {
        case XK_Return:    mWnd->OnChar(GWS_VK_RETURN);    break;
        case XK_BackSpace: mWnd->OnChar(GWS_VK_BACK);      break;
        case XK_Left:      mWnd->OnChar(GWS_VK_LEFT);      break;
        case XK_Right:     mWnd->OnChar(GWS_VK_RIGHT);     break;
        case XK_Up:        mWnd->OnChar(GWS_VK_UP);        break;
        case XK_Down:      mWnd->OnChar(GWS_VK_DOWN);      break;
    	case XK_Delete:    mWnd->OnChar(GWS_VK_DELETE);    break;
        case XK_Home:      mWnd->OnChar(GWS_VK_HOME);      break;
		case XK_End:       mWnd->OnChar(GWS_VK_END);       break;
        case XK_Page_Up:   mWnd->OnChar(GWS_VK_PAGEUP);    break;
        case XK_Page_Down: mWnd->OnChar(GWS_VK_PAGEDOWN);  break;
        case XK_Tab:       mWnd->OnChar(GWS_VK_TAB);       break;
		default:
            /* Test for printable character */
            if ((keysym >= 0x20) && (keysym < 0x80))
            {
                mWnd->OnChar(buffer);
            }
        }

        /* Dispatch the virtual key code to the device */
        break;

    case FocusIn:
        mWnd->OnFocusIn();
        break;

    case FocusOut:
        mWnd->OnFocusOut();
        break;
    }
};


#endif
