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
 * app_win_os.cpp
 *
 * Define the standard handler of the windows loop.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include <windows.h>
#include <windef.h>

#include "xStl/types.h"
#include "xStl/data/char.h"
#include "xStl/data/string.h"
#include "xStl/except/trace.h"
#include "xStl/except/exception.h"
#include "xStl/data/hash.h"
#include "xStl/data/list.h"
#include "xStl/os/lock.h"
#include "xStl/os/mutex.h"

#include "GWS/wnd.h"
#include "GWS/wndOs.h"
#include "GWS/dc.h"
#include "GWS/application.h"
#include "GWS/WindowsOS/HashWindowFunc.h"
#include "GWS/WindowsOS/app_win_os_msg.h"


/* Static const */
const character* GWS_WINDOW_CLASSNAME = XSTL_STRING("GWSdefaultWindow");

cMutex             gwsWindowsOsWindowListLock;
cHash<HWND, cWnd*> gwsWindowsOsWindowList;


/* Handle the main window destruction */
cMutex gwsWindowsOsMultiProtectMainWindow;
bool gwsWindowsOsEndPipe = false;


/* Handle the WM_CREATE message */
cMutex gws_WindowsOsMultiProtectWM_CREATE;
cList<H_WND> gwsWindowsOsOnWM_CREATE;


/*
 * The global and only application object
 */
extern cApplication* g_gwsMain;

/*
 * wndos_GWSWndProc
 *
 * Define a default handler for the GWS function
 * return all the function call back to the cWnd
 * class how generated them.
 */
LRESULT CALLBACK wndos_GWSWndProc(HWND hWnd,
                                  UINT message,
                                  WPARAM wParam,
                                  LPARAM lParam)
{
    /* Translate the message into the cWnd class */
    cWnd* mWnd = NULL;
    {
        /*
         * Scan the windows. The lock is released before the message is
         * dispatched, the callbacks may send messages to other threads.
         */
        cLock lockWindowList(gwsWindowsOsWindowListLock);
        if (gwsWindowsOsWindowList.hasKey(hWnd))
        {
            mWnd = gwsWindowsOsWindowList[hWnd];
        }
        else if (message == WM_CREATE)
        {
            /*
             * The window isn't registered yet (it is still inside
             * cWndOs::createWindow). Remember it, registerWindowCallback
             * will send the WM_CREATE later.
             */
            cLock lock(gws_WindowsOsMultiProtectWM_CREATE);
            gwsWindowsOsOnWM_CREATE.append(hWnd);
        }
    }

    /* Dispatch the message */
    if (mWnd != NULL)
    {
        GWSWindowsDispatch(mWnd, message, wParam, lParam);
    }

    /* Let the window choose/promote the application's main window before
     * destroying it. Use the backend's managed path, not DefWindowProc's
     * direct destruction, so callbacks and OS resources are cleaned up. */
    if ((message == WM_CLOSE) && (mWnd != NULL))
    {
        mWnd->onCloseRequest();

        // The callback may already have closed/deleted the object. Only use
        // the pointer again if this handle is still registered to that object.
        cWnd* registeredWindow = NULL;
        {
            cLock lockWindowList(gwsWindowsOsWindowListLock);
            if (gwsWindowsOsWindowList.hasKey(hWnd) &&
                (gwsWindowsOsWindowList[hWnd] == mWnd))
            {
                registeredWindow = mWnd;
            }
        }

        if ((registeredWindow != NULL) && IsWindow(hWnd))
            cWndOs::destroyWindow(registeredWindow);

        // WM_CLOSE was handled here, including the already-destroyed case.
        return 0;
    }

    /* Test whether the application should terminated */
    if ((message == WM_CLOSE) || (message == WM_DESTROY))
    {
        /* Test whether the main window is destroy */
        if ((g_gwsMain != NULL) && (g_gwsMain->m_mainWindow != NULL))
        {
            if (g_gwsMain->m_mainWindow->getHandle() == hWnd)
            {
                cLock lock(gwsWindowsOsMultiProtectMainWindow);
                gwsWindowsOsEndPipe = true;          // Terminate application
            }
        }
    }

    // Call to the default handler
    return DefWindowProc(hWnd, message, wParam, lParam);
}


/*
 * WinMain
 *
 * The GWS implementation of the WinMain function
 */
int WINAPI WinMain(HINSTANCE hInstance,      // handle to current instance
                   HINSTANCE hPrevInstance,  // handle to previous instance
                   LPSTR lpCmdLine,          // command line
                   int nCmdShow)             // show state
{
    XSTL_TRY
    {
        /* GWS main code */
        WNDCLASS wc;
        MSG      msg;
        int      bRet;

        if (!hPrevInstance)
        {
            wc.style         = CS_HREDRAW | CS_VREDRAW | CS_PARENTDC | CS_DBLCLKS;
            wc.lpfnWndProc   = wndos_GWSWndProc;
            wc.cbClsExtra    = 0;
            wc.cbWndExtra    = 0;
            wc.hInstance     = hInstance;
            wc.hIcon         = NULL;
            wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
            wc.hbrBackground = NULL;
            wc.lpszMenuName  = NULL;
            wc.lpszClassName = GWS_WINDOW_CLASSNAME;

            /* Register the window */
            if (RegisterClass(&wc) == 0)
            {
                // Cannot register window
                TRACE(TRACE_VERY_HIGH, "Cannot register window");
                return RC_ERROR;
            }
        }

        /* Check whether the cApplication object initiated */
        if (g_gwsMain == NULL)
        {
            TRACE(TRACE_VERY_HIGH, "cApplication object, doesn't exist or don't declare as global variable");
            return RC_ERROR;
        }

        /* Create the skin for the system    */
        /* and open the Display (if exist!) */
        g_gwsMain->openDisplay();
        g_gwsMain->createSkin();

        /* Initiate the singleton "cApplication" */
        bool initialized = g_gwsMain->initInstance();

        /* Start message loop */
        if (initialized)
        {
            // Only if the "InitInstance" work then
            while (true)
            {
                bRet = GetMessage(&msg, NULL, 0, 0);
                if (bRet == 0)      // WM_QUIT received
                {
                    break;
                }
                if (bRet == -1)     // GetMessage failed, cannot continue
                {
                    TRACE(TRACE_VERY_HIGH, "GetMessage failed");
                    break;
                }

                TranslateMessage(&msg);
                DispatchMessage(&msg);

                /* Test whether the main window is dead */
                cLock lock(gwsWindowsOsMultiProtectMainWindow);
                if (gwsWindowsOsEndPipe)
                {
                    break;
                }
            }
        }

        g_gwsMain->exitInstance();

        /* Unregister the windows class */
        UnregisterClass(GWS_WINDOW_CLASSNAME, hInstance);

        return RC_OK;
    }
    XSTL_CATCH(cException& e)
    {
        // Trace the failure for the debugger and show it to the user
        e.print();
        ::MessageBox(NULL,
                     e.getMessage(),
                     XSTL_STRING("GWS Main code exception capture"),
                     MB_ICONSTOP | MB_OK);
        return RC_ERROR;
    }
    XSTL_CATCH_ALL
    {
        ::MessageBox(NULL,
                     XSTL_STRING("GWS Main code exception capture"),
                     XSTL_STRING("UNKNOWN EXCEPTION!!!"),
                     MB_ICONSTOP | MB_OK);
        return RC_ERROR;
    }
}
