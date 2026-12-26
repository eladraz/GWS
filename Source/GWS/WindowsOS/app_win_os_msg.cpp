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
 * app_win_os_msg.cpp
 *
 * Translate the windows WM messages into the GWS callbacks of the cWnd class.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/os/mutex.h"
#include "xStl/os/lock.h"
#include "xStl/except/trace.h"
#include "GWS/dc.h"
#include "GWS/wnd.h"
#include "GWS/keycode.h"
#include "GWS/wndOs.h"
#include "GWS/WindowsOS/app_win_os_msg.h"

#include <winuser.h>
#include <commctrl.h>
#include <windowsx.h>


/* The window which is currently under the mouse (protected by the lock) */
static cMutex gws_lastOverLock;
static cWnd *gws_lastOver = NULL;


/*
 * Restore the stock font of the device context and free the font which was
 * selected by cDC::setFont. The paint device context is not released through
 * cDcOs::release, so the font must be freed here.
 */
static void gwsReleaseSelectedFont(HDC dc)
{
    HGDIOBJ stockFont = GetStockObject(SYSTEM_FONT);
    HGDIOBJ oldFont = SelectObject(dc, stockFont);
    if ((oldFont != NULL) && (oldFont != stockFont))
    {
        DeleteObject(oldFont);
    }
}

/*
 * This function translate the WM_PAINT message into the virtual onPaint function
 * and handle the back-paint buffer.
 */
void GWSdrawMethod(cWnd* mWnd, HDC hdc, const RECT& rcPaint)
{
    ASSERT(hdc != NULL);

    if (!mWnd->m_backPaint)
    {
        // Draw inside the display normally
        cDC dc(mWnd->hDisplay, mWnd->getHandle(), hdc, mWnd->m_scrollX, mWnd->m_scrollY);
        mWnd->onPaint(dc);
        gwsReleaseSelectedFont(hdc);
    } else
    {
        // Draw into the back-dc
        HGDIOBJ old = SelectObject(mWnd->hHandleExtra.m_back_dc, mWnd->hHandleExtra.m_back_bitmap);
        cDC dc(mWnd->hDisplay, mWnd->getHandle(),
               mWnd->hHandleExtra.m_back_dc,
               mWnd->m_scrollX, mWnd->m_scrollY);
        mWnd->onPaint(dc);
        gwsReleaseSelectedFont(mWnd->hHandleExtra.m_back_dc);

        // Copy the back-dc into our dc
        BitBlt(hdc, rcPaint.left, rcPaint.top,
               rcPaint.right - rcPaint.left,
               rcPaint.bottom - rcPaint.top,
               mWnd->hHandleExtra.m_back_dc, rcPaint.left, rcPaint.top, SRCCOPY);

        // Restore the back-dc, the bitmap is still owned by the window
        SelectObject(mWnd->hHandleExtra.m_back_dc, old);
    }
}

/*
 * void GWSWindowsDispatch(mWnd, message, wParam, lParam)
 *
 * This function is the main entry for the Windows message
 */
void GWSWindowsDispatch(cWnd *mWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    HDC hdc;
    int x, y;
    uint32 flags = 0;

    if (mWnd == NULL)
    {
        return;
    }

    switch (message)
    {
    case WM_ACTIVATE:
        // Redraw the window when the active mode changes
        mWnd->invalidate();
        break;

    case WM_NCPAINT:
        // wParam is the update region, or 1 when the whole window needs to be
        // painted. The client content is painted by WM_PAINT, so only a real
        // region is drawn here (1 is not a valid HRGN).
        if (wParam > 1)
        {
            // Create client rect display
            hdc = GetDCEx(mWnd->getHandle(), (HRGN)wParam, DCX_WINDOW|DCX_INTERSECTRGN);
            if (hdc != NULL)
            {
                // Draw
                RECT rect;
                GetRgnBox((HRGN)wParam, &rect);
                GWSdrawMethod(mWnd, hdc, rect);
                // End drawing
                ReleaseDC(mWnd->getHandle(), hdc);
            }
        }
        break;

    case WM_ERASEBKGND:
    case WM_PAINT:
        /* Create the cDC device */
        hdc = BeginPaint(mWnd->getHandle(), &ps);
        if (hdc != NULL)
        {
            // Draw
            GWSdrawMethod(mWnd, hdc, ps.rcPaint);
        }
        // Every BeginPaint is paired with EndPaint, even when it failed
        EndPaint(mWnd->getHandle(), &ps);
        break;

    case WM_DESTROY:
        {
            // The window is going away, it can't stay the window under the mouse
            cLock lock(gws_lastOverLock);
            if (gws_lastOver == mWnd)
            {
                gws_lastOver = NULL;
            }
        }
        mWnd->onDestroy();
        break;

    case WM_MOUSEWHEEL:
        mWnd->onMouseWheel(-((short)HIWORD(wParam)) * 48 / WHEEL_DELTA);
        break;

    case WM_MOUSEMOVE:
        /* Get the position of the cursor */
        x = GET_X_LPARAM(lParam) + mWnd->m_scrollX;
        y = GET_Y_LPARAM(lParam) + mWnd->m_scrollY;
        if (!mWnd->m_isOver)
        {
            /* Check for grabbing */
            cLock lock(gws_lastOverLock);
            if (gws_lastOver != NULL)
            {
                if (gws_lastOver->m_isGrab)
                {
                    // The movement is grab!
                    break;
                }
            }

            mWnd->m_isOver = true;
            mWnd->onEnter();
            if (gws_lastOver != NULL)
            {
                gws_lastOver->m_isOver = false;
                gws_lastOver->onLeave();
            }
            gws_lastOver = mWnd;
        }

        // Setup the cWnd flags
        if (wParam & MK_CONTROL) flags |= cWnd::ControlDown;
        if (wParam & MK_SHIFT) flags |= cWnd::ShiftDown;

        mWnd->onMouseMove(flags, cPoint(x, y));
        break;

    case WM_LBUTTONDOWN:
        x = GET_X_LPARAM(lParam) + mWnd->m_scrollX;
        y = GET_Y_LPARAM(lParam) + mWnd->m_scrollY;

        // Setup the cWnd flags
        if (wParam & MK_CONTROL) flags |= cWnd::ControlDown;
        if (wParam & MK_SHIFT) flags |= cWnd::ShiftDown;

        mWnd->onLButtonDown(flags, cPoint(x, y));
        break;

    case WM_LBUTTONDBLCLK:
        x = GET_X_LPARAM(lParam) + mWnd->m_scrollX;
        y = GET_Y_LPARAM(lParam) + mWnd->m_scrollY;

        // Setup the cWnd flags
        if (wParam & MK_CONTROL) flags |= cWnd::ControlDown;
        if (wParam & MK_SHIFT) flags |= cWnd::ShiftDown;
        mWnd->onLButtonDoubleDown(flags, cPoint(x, y));
        break;

    case WM_LBUTTONUP:
        x = GET_X_LPARAM(lParam) + mWnd->m_scrollX;
        y = GET_Y_LPARAM(lParam) + mWnd->m_scrollY;

        // Setup the cWnd flags
        if (wParam & MK_CONTROL) flags |= cWnd::ControlDown;
        if (wParam & MK_SHIFT) flags |= cWnd::ShiftDown;

        mWnd->onLButtonUp(flags, cPoint(x, y));
        break;

    case WM_CHAR:
        if (mWnd->hHandleExtra.m_isControlDown) flags |= cWnd::ControlDown;
        if (mWnd->hHandleExtra.m_isShiftDown) flags |= cWnd::ShiftDown;
        mWnd->onChar(flags, (gchar)wParam);
        break;

    case WM_KEYDOWN:
        /* Scan the virtual key code */
        if (mWnd->hHandleExtra.m_isControlDown) flags |= cWnd::ControlDown;
        if (mWnd->hHandleExtra.m_isShiftDown) flags |= cWnd::ShiftDown;

        switch (wParam)
        {
        case VK_SHIFT:   mWnd->hHandleExtra.m_isShiftDown = true;
                         mWnd->onChar(flags, GWS_VK_SHIFT);      break;
        case VK_CONTROL: mWnd->hHandleExtra.m_isControlDown = true;
                         mWnd->onChar(flags, GWS_VK_CONTROL);    break;
        case VK_MENU:    mWnd->hHandleExtra.m_isAltDown = true;
                         mWnd->onChar(flags, GWS_VK_ALT);        break;

        case VK_LEFT:    mWnd->onChar(flags, GWS_VK_LEFT);       break;
        case VK_RIGHT:   mWnd->onChar(flags, GWS_VK_RIGHT);      break;
        case VK_DOWN:    mWnd->onChar(flags, GWS_VK_DOWN);       break;
        case VK_UP:      mWnd->onChar(flags, GWS_VK_UP);         break;
        case VK_DELETE:  mWnd->onChar(flags, GWS_VK_DELETE);     break;
        case VK_END:     mWnd->onChar(flags, GWS_VK_END);        break;
        case VK_HOME:    mWnd->onChar(flags, GWS_VK_HOME);       break;
        case VK_PRIOR:   mWnd->onChar(flags, GWS_VK_PAGEUP);     break;
        case VK_NEXT:    mWnd->onChar(flags, GWS_VK_PAGEDOWN);   break;
        }
        break;

    case WM_KEYUP:
        switch (wParam)
        {
        case VK_SHIFT:   mWnd->hHandleExtra.m_isShiftDown = false;   break;
        case VK_CONTROL: mWnd->hHandleExtra.m_isControlDown = false; break;
        case VK_MENU:    mWnd->hHandleExtra.m_isAltDown = false;     break;
        }
        break;

    case WM_SYSKEYDOWN:
        // The Alt key arrives as a system key, track it for the keyboard state
        if (wParam == VK_MENU) mWnd->hHandleExtra.m_isAltDown = true;
        break;

    case WM_SYSKEYUP:
        if (wParam == VK_MENU) mWnd->hHandleExtra.m_isAltDown = false;
        break;

    case WM_TIMER:
        mWnd->onTimer((guint)wParam);
        break;

    case WM_SETFOCUS:
        mWnd->onFocusIn();
        break;

    case WM_KILLFOCUS:
        mWnd->onFocusOut();
        break;

    case WM_SIZE:
        {
            /*
             * m_saveRect is relative to the parent, GetWindowRect is relative
             * to the screen. Keep the position and take only the new size.
             */
            RECT windowRect;
            GetWindowRect(mWnd->getHandle(), &windowRect);
            cPoint upperLeft = mWnd->m_saveRect.getUpperLeft();
            mWnd->m_saveRect = cRect(upperLeft,
                                     cPoint(upperLeft.getX() + (windowRect.right - windowRect.left),
                                            upperLeft.getY() + (windowRect.bottom - windowRect.top)));
            cWndOs::changeBackPaintWindow(mWnd);
        }
        break;
    }
}
