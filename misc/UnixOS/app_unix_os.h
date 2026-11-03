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


#ifndef __TBA_STL_GWS_APP_UNIX_OS_H
#define __TBA_STL_GWS_APP_UNIX_OS_H

/*
 * app_unix_os.h
 *
 * Define the standart handler of the unix loop.
 */

#include <iostream.h>

#include <xStl/types.h>
#include <xStl/trace.h>
#include <xStl/exception.h>
#include <xStl/hash.h>
#include <xStl/mutex.h>


#include <X11/Xlib.h>

#include "xStl/GWS/wnddef.h"
#include "app_unix_os_msg.h"
#include "h_wnd.h"


/* HWND window list hash */
unsigned int cHash_function(const H_WND  & index, unsigned int range) { return (unsigned int)(index) % range; }


static cMutex              gws_Unix_OS_WND_LIST_MUTEX = cMutex::CREATE_NEW_MUTEX();
static cHash<H_WND, cWnd*> gws_Unix_OS_WND_LIST;


/* Handle the main window destruction */
static cMutex gws_Unix_OS_MPMAINWINDOW = cMutex::CREATE_NEW_MUTEX();
static BOOL   gws_Unix_OS_ENDPIPE      = FALSE;



/*
 * UnixWndProc(report)
 *
 * Handle the event at the UNIX system
 */
void UnixWndProc(XEvent &report)
{
	gws_Unix_OS_WND_LIST_MUTEX.lock();

	/**/
	cWnd *m_pWnd;
	try
	{
		m_pWnd = gws_Unix_OS_WND_LIST[report.xany.window];
		GWSUnixDispatch(m_pWnd, report);

		if (report.type == DestroyNotify)
		{
			if (m_gws_main->m_p_MainWindow != NULL)
				if (m_gws_main->m_p_MainWindow->get_handle() == report.xany.window)
				{
					gws_Unix_OS_MPMAINWINDOW.lock();
					gws_Unix_OS_ENDPIPE = TRUE;
					gws_Unix_OS_MPMAINWINDOW.unlock();
				}
		}
	}
	catch (cException e)
	{
		/* Window doesn't exsist in the system */
		/* Or the message came from the Window-Manager */
	}

	gws_Unix_OS_WND_LIST_MUTEX.unlock();
}



/*
 * main
 *
 * The GWS implementation of the main function
 * The standart entry point for UNIX application
 */
int main(unsigned int argc, char **argv)
{
	try
	{
		/* GWS main code */
		BOOL shouldCloseDisplay = FALSE;
		BOOL bRet;
		XEvent report;

		/* Check whether the cApplication object initiated */
		if (m_gws_main == NULL)
		{
			TRACE(TRACE_VERY_HIGH, "cApplication object, doesn't exsist or don't declare as global variable");
			return RC_ERROR;
		}

        /* GWS system is defentliy a multi-thread safe */
        /* application!!                               */
        XInitThreads();


		/* Start message loop */
		/* Test if we need to create the display */
        m_gws_main->OpenDisplay();
		if (m_gws_main->display.get_handle() == DISPLAY_NULL)
		{
			TRACE(TRACE_VERY_HIGH, "cApplication object unable to create display!!");
			return RC_ERROR;
		}

        /* Create the skin for the system*/
        m_gws_main->CreateSkin();


		/* Initiate the singleton "cApplication" */
		bRet = m_gws_main->InitInstance();

		if (bRet)
		{
			/* Message loop */
			bRet = !bRet;
			while (!bRet)
			{
				XNextEvent(m_gws_main->display.get_handle()->display, &report);
				UnixWndProc(report);
				gws_Unix_OS_MPMAINWINDOW.lock();
				bRet = gws_Unix_OS_ENDPIPE;
				gws_Unix_OS_MPMAINWINDOW.unlock();
			}
		}

		m_gws_main->ExitInstance();

		if (shouldCloseDisplay)
		{
			m_gws_main->display.Close();
		}

		return RC_OK;
	}
	catch(cException e)
	{
		cout << "exception: GWS Main code exception capture: " << e.get_message() << endl;
		return RC_ERROR;
	}
	catch(...)
	{
		cout << "GWS Main code exception capture - UNKNOWN EXCEPTION!!!" << endl;
		return RC_ERROR;
	}
}


#endif
