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
 * wnd_os.cpp
 *
 * Implement the cWndOs functions which are used by the windows
 * operating system.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/hash.h"
#include "xStl/data/array.h"
#include "xStl/os/lock.h"
#include "xStl/os/mutex.h"
#include "xStl/utils/algorithm.h"

#include "GWS/gwsdef.h"
#include "GWS/dc.h"
#include "GWS/wnd.h"
#include "GWS/rect.h"
#include "GWS/point.h"
#include "GWS/wndOs.h"

#include "GWS/WindowsOS/HashWindowFunc.h"
#include "GWS/WindowsOS/h_wnd.h"

// Include files
#include <windows.h>
#include <windef.h>
#include <winuser.h>
#include <shellapi.h>
#include <commdlg.h>

#ifdef _MSC_VER
#pragma comment(lib, "comdlg32.lib")
#endif

/* State saved while a window is in fullscreen mode. */
struct cWindowsFullscreenState
{
    LONG_PTR m_style;
    LONG_PTR m_extendedStyle;
    WINDOWPLACEMENT m_placement;
};

static const TCHAR gwsWindowsFullscreenProperty[] = TEXT("GWS_FULLSCREEN_STATE");

static bool gwsSetWindowLongPtr(HWND window, int index, LONG_PTR value)
{
    SetLastError(ERROR_SUCCESS);
    LONG_PTR previous = SetWindowLongPtr(window, index, value);
    return (previous != 0) || (GetLastError() == ERROR_SUCCESS);
}

static bool gwsHasFullscreenState(HWND window, HANDLE state)
{
    return IsWindow(window) &&
           (GetProp(window, gwsWindowsFullscreenProperty) == state);
}

static void gwsReleaseFullscreenState(HWND window, HANDLE expectedState)
{
    if (gwsHasFullscreenState(window, expectedState))
    {
        HANDLE removedState = RemoveProp(window, gwsWindowsFullscreenProperty);
        if (removedState != NULL)
            GlobalFree((HGLOBAL)removedState);
    }
}

// TODO! Move to singleton objects
// extern variables, see GWS-Window engine.
extern const character*   GWS_WINDOW_CLASSNAME;
extern cMutex             gwsWindowsOsWindowListLock;
extern cHash<HWND, cWnd*> gwsWindowsOsWindowList;
extern cMutex             gws_WindowsOsMultiProtectWM_CREATE;
extern cList<H_WND>       gwsWindowsOsOnWM_CREATE;

H_WND cWndOs::createWindow(const cDisplay&   display,
                           const cWnd*       parentObject,
                           const cString&    windowName,
                           const cRect&      region,
                           const cColor&     background,
                           cWnd::WindowFlags flags,
                           cWnd*             thisWindow)
{
    H_WND parent = parentObject->getHandle();
    DWORD fl = WS_VISIBLE;

    /* Case the window modes */
    if (flags & cWnd::GWS_WNDFLAGS_APPLICATION)
    {
        fl |= WS_OVERLAPPEDWINDOW;
    } else
    {
        if (flags & cWnd::GWS_WNDFLAGS_CHILD)
            fl |= WS_CHILD;

        if (flags & cWnd::GWS_WNDFLAGS_WINDOW_BORDER)
            fl |= WS_BORDER;
        else if (!(flags & cWnd::GWS_WNDFLAGS_CHILD))
            fl |= WS_POPUP;
    }

    // Cannot create transparent and back-painting.
    if (thisWindow->m_isTransparent && thisWindow->m_backPaint)
        thisWindow->m_backPaint = false;

    thisWindow->hHandleExtra.m_isShiftDown = false;
    thisWindow->hHandleExtra.m_isAltDown = false;
    thisWindow->hHandleExtra.m_isControlDown = false;

    if (thisWindow->m_isParentPicture)
    {
        /* Copy the background pixmap */
        HDC parentDC = GetDC(parent);
        thisWindow->hHandleExtra.m_parent_dc = CreateCompatibleDC(parentDC);
        thisWindow->hHandleExtra.m_parent_bitmap =
            CreateCompatibleBitmap(parentDC, region.getWidth(), region.getHeight());
        SelectObject(thisWindow->hHandleExtra.m_parent_dc,
                     thisWindow->hHandleExtra.m_parent_bitmap);

        /* Copy parent image */
        BitBlt(thisWindow->hHandleExtra.m_parent_dc,
               0, 0, region.getWidth(), region.getHeight(),
               parentDC, region.getUpperLeft().getX(), region.getUpperLeft().getY(),
               SRCCOPY);

        ReleaseDC(parent, parentDC);
    }

    HWND window = CreateWindowEx(0,
                                 GWS_WINDOW_CLASSNAME,
                                 windowName.getBuffer(), fl,
                                 region.getUpperLeft().getX(), region.getUpperLeft().getY(),
                                 region.getWidth(), region.getHeight(),
                                 parent, NULL, NULL, NULL);
    if (window == NULL)
    {
        // The window doesn't exist, release the parent image memory
        if (thisWindow->m_isParentPicture)
        {
            DeleteObject(thisWindow->hHandleExtra.m_parent_bitmap);
            DeleteDC(thisWindow->hHandleExtra.m_parent_dc);
            thisWindow->hHandleExtra.m_parent_bitmap = NULL;
            thisWindow->hHandleExtra.m_parent_dc = NULL;
        }
        return window;
    }

    /* Show the window and paint it at once */
    ShowWindow(window, SW_SHOWNORMAL);
    UpdateWindow(window);
    BringWindowToTop(window);

    return window;
}

void cWndOs::makeExtraData(cWnd *window)
{
    /* Make back display */
    if (window->m_backPaint)
    {
        cDC lDC = window->getDC();
        window->hHandleExtra.m_back_dc     = CreateCompatibleDC(lDC.getHandle());
        window->hHandleExtra.m_back_bitmap = CreateCompatibleBitmap(lDC.getHandle(),
                                                                    window->m_saveRect.getWidth(),
                                                                    window->m_saveRect.getHeight());
    }
}

void cWndOs::registerWindowCallback(const cDisplay & display,
                                    H_WND window,
                                    cWnd *object)
{
    /* The GWS system is thread-safe protected by the */
    /* MUTEX of the Window-List                       */
    {
        cLock lock(gwsWindowsOsWindowListLock);

        // Append the window
        gwsWindowsOsWindowList.append(window, object);
    }

    /* Test whether the window already created */
    /* resend the WM_CREATE message */
    bool toSend = false;
    {
        cLock lock(gws_WindowsOsMultiProtectWM_CREATE);
        cList<H_WND>::iterator i = find(gwsWindowsOsOnWM_CREATE.begin(),
                                        gwsWindowsOsOnWM_CREATE.end(),
                                        window);
        if (i != gwsWindowsOsOnWM_CREATE.end())
        {
            /* Message about to be send */
            toSend = true;

            /* Remove from queue */
            gwsWindowsOsOnWM_CREATE.remove(i);
        }
    }

    if (toSend)
    {
        object->onCreate();
        object->m_isCreated = true;
    }
}

void cWndOs::unregisterWindowCallback(const cDisplay & display,
                                      H_WND window)
{
    XSTL_TRY
    {
        // The GWS system is thread-safe protected by the
        // MUTEX of the Window-List
        cLock lock(gwsWindowsOsWindowListLock);

        // Unregister the window. The window may already be unregistered
        // (or never registered), in that case there is nothing to do.
        if (gwsWindowsOsWindowList.hasKey(window))
            gwsWindowsOsWindowList.remove(window);
    }
    XSTL_CATCH_ALL
    {
        // Can be called when the order of the global destructor is changed
    }
}

/*
 * The destroyWindow() calls which are dispatching WM_DESTROY right now, newest
 * first. Used to detect a re-entrant call for the same window (cWnd::close()
 * or ~cWnd() called from onDestroy()). GWS windows live on one UI thread.
 */
struct cWindowsDestroyFrame
{
    cWnd* m_window;
    bool m_reentered;
    cWindowsDestroyFrame* m_previous;
};
static cWindowsDestroyFrame* gwsWindowsOsDestroying = NULL;

void cWndOs::destroyWindow(cWnd* window)
{
    H_WND hWnd = window->getHandle();

    // The desktop window belongs to the system and must never be destroyed.
    if ((hWnd == H_WND_NULL) || (hWnd == GetDesktopWindow()))
        return;

    // Re-entered from onDestroy(): the outer call owns the destruction. The
    // window is still alive here, so only clear its handle.
    for (cWindowsDestroyFrame* frame = gwsWindowsOsDestroying;
         frame != NULL;
         frame = frame->m_previous)
    {
        if (frame->m_window == window)
        {
            frame->m_reentered = true;
            window->hHandle = H_WND_NULL;
            return;
        }
    }

    // Take the OS resources out of 'window' while it is certainly alive:
    // onDestroy() (dispatched synchronously by DestroyWindow) may delete it.
    H_EXTRA_DATA extra = window->hHandleExtra;
    bool backPaint = window->m_backPaint;
    bool parentPicture = window->m_isParentPicture;
    window->hHandleExtra.m_back_bitmap = NULL;
    window->hHandleExtra.m_back_dc = NULL;
    window->hHandleExtra.m_parent_bitmap = NULL;
    window->hHandleExtra.m_parent_dc = NULL;

    // The WM_DESTROY message is dispatched synchronously to the cWnd here
    cWindowsDestroyFrame frame;
    frame.m_window = window;
    frame.m_reentered = false;
    frame.m_previous = gwsWindowsOsDestroying;
    gwsWindowsOsDestroying = &frame;
    DestroyWindow(hWnd);
    gwsWindowsOsDestroying = frame.m_previous;

    // From here on 'window' may be a deleted object. Use the local copies.
    if (backPaint)
    {
        // Free the back-paint memory
        DeleteObject(extra.m_back_bitmap);
        DeleteDC    (extra.m_back_dc);
    }
    if (parentPicture)
    {
        // Free the parent image memory
        DeleteObject(extra.m_parent_bitmap);
        DeleteDC    (extra.m_parent_dc);
    }

    // Unregister the window (the display argument isn't used on Windows)
    XSTL_TRY
    {
        cLock lock(gwsWindowsOsWindowListLock);
        if (gwsWindowsOsWindowList.hasKey(hWnd))
            gwsWindowsOsWindowList.remove(hWnd);
    }
    XSTL_CATCH_ALL
    {
        TRACE(TRACE_VERY_HIGH, XSTL_STRING("cWndOs::destroyWindow: cannot unregister the window"));
    }

    // A re-entrant call means the object was closed (and maybe deleted) from
    // its onDestroy(). Otherwise the object is alive: clear its handle.
    if (!frame.m_reentered)
        window->hHandle = H_WND_NULL;
}

void cWndOs::invalidate(const cDisplay & display,
                        H_WND window,
                        bool erase)
{
    InvalidateRect(window, NULL, erase);
}

void cWndOs::invalidateRect(const cDisplay& display,
                            H_WND window,
                            guint x1, guint y1,
                            guint x2, guint y2,
                            bool erase)
{
    RECT wndrect;
    GetClientRect(window, &wndrect);

    /*
     * The coordinates are relative to the client area and may be negative
     * (scrolled outside of the window). They arrive as unsigned values, so
     * convert them back to signed before clipping them to the client area.
     */
    LONG left   = static_cast<LONG>(static_cast<int>(x1));
    LONG top    = static_cast<LONG>(static_cast<int>(y1));
    LONG right  = static_cast<LONG>(static_cast<int>(x2));
    LONG bottom = static_cast<LONG>(static_cast<int>(y2));

    /* Clip the visual */
    if (left < wndrect.left)     left = wndrect.left;
    if (top < wndrect.top)       top = wndrect.top;
    if (right > wndrect.right)   right = wndrect.right;
    if (bottom > wndrect.bottom) bottom = wndrect.bottom;

    RECT rect;
    rect.left   = left;
    rect.top    = top;
    rect.right  = right;
    rect.bottom = bottom;
    InvalidateRect(window, &rect, erase);
}

H_WND cWndOs::getDesktopWindow(const cDisplay &disp)
{
    return GetDesktopWindow();
}

cString cWndOs::getWindowName(const cDisplay & display,
                              H_WND window)
{
    // GetWindowText returns the length without the terminating character
    int length = GetWindowText(window, NULL, 0);
    if (length <= 0)
        return cString();

    cArray<character> buffer;
    buffer.changeSize(static_cast<uint>(length) + 1);
    GetWindowText(window, buffer.getBuffer(), length + 1);
    return cString(buffer.getBuffer());
}

cRect cWndOs::getWindowRect(const cDisplay & display,
                            H_WND window)
{
    RECT rect;
    GetWindowRect(window, &rect);
    return cRect(rect.left, rect.top, rect.right, rect.bottom);
}

cRect cWndOs::getClientRect(const cDisplay & display,
                            H_WND window)
{
    RECT rect;
    GetClientRect(window, &rect);
    return cRect(rect.left, rect.top, rect.right, rect.bottom);
}

void cWndOs::setWindowName(const cDisplay& display,
                           H_WND window,
                           const cString& name)
{
    SetWindowText(window, name.getBuffer());
}

void cWndOs::changeBackPaintWindow(cWnd *object)
{
    if (object->m_backPaint)
    {
        // Free the old back-paint memory
        DeleteObject(object->hHandleExtra.m_back_bitmap);
        DeleteDC    (object->hHandleExtra.m_back_dc);

        cDC lDC = object->getDC();
        object->hHandleExtra.m_back_dc     = CreateCompatibleDC(lDC.getHandle());
        object->hHandleExtra.m_back_bitmap = CreateCompatibleBitmap(lDC.getHandle(),
                                                                    object->m_saveRect.getWidth(),
                                                                    object->m_saveRect.getHeight());
    }
}

void cWndOs::setWindowRect(const cDisplay& display,
                           H_WND window,
                           const cRect& rect)
{
    // cWnd::setWindowRect has already cached the requested rectangle. Restore
    // the current native size before MoveWindow so WM_SIZE can detect the
    // transition and suppress notifications for position-only/no-op updates.
    RECT oldWindowRect;
    GetWindowRect(window, &oldWindowRect);
    {
        cLock lock(gwsWindowsOsWindowListLock);
        if (gwsWindowsOsWindowList.hasKey(window))
        {
            cWnd* object = gwsWindowsOsWindowList[window];
            cPoint upperLeft = object->m_saveRect.getUpperLeft();
            object->m_saveRect = cRect(
                upperLeft,
                cPoint(upperLeft.getX() + (oldWindowRect.right - oldWindowRect.left),
                       upperLeft.getY() + (oldWindowRect.bottom - oldWindowRect.top)));
        }
    }

    MoveWindow(window, rect.getUpperLeft().getX(),
                       rect.getUpperLeft().getY(),
                       rect.getWidth(),
                       rect.getHeight(), TRUE);

    /* Fix up back-painting */
    cLock lock(gwsWindowsOsWindowListLock);
    if (gwsWindowsOsWindowList.hasKey(window))
        cWndOs::changeBackPaintWindow(gwsWindowsOsWindowList[window]);
}

void cWndOs::defaultPaint(cDC& dc, cWnd* object)
{
    /* Draw background-color, if needed */
    if (object->m_isBackground)
    {
        cRect wRect = object->getClientRect();
        dc.setForegroundColor(object->m_background);
        dc.fillRect(wRect + cPoint(object->getScrollX(), object->getScrollY()));
    }

    /* Draw parent image, if needed */
    if (object->m_isParentPicture)
    {
        /* Copy parent image */
        BitBlt(dc.getHandle(),
               0, 0, object->m_saveRect.getWidth(), object->m_saveRect.getHeight(),
               object->hHandleExtra.m_parent_dc, 0, 0,
               SRCCOPY);
    }
}

void cWndOs::setTimer(const cDisplay& display,
                      H_WND window,
                      guint id,
                      guint milliseconds)
{
    // WM_TIMER calls cWnd::onTimer. DestroyWindow stops the timers.
    if (SetTimer(window, (UINT_PTR)id, milliseconds, NULL) == 0)
    {
        TRACE(TRACE_VERY_HIGH, "cWndOs::setTimer: SetTimer failed");
    }
}

void cWndOs::killTimer(const cDisplay& display,
                       H_WND window,
                       guint id)
{
    KillTimer(window, (UINT_PTR)id);
}

void cWndOs::setFocus(const cDisplay& display,
                      H_WND window)
{
    SetFocus(window);
}

void cWndOs::setCapture(const cDisplay& display,
                        H_WND window)
{
    SetCapture(window);
}

void cWndOs::releaseCapture(const cDisplay& display,
                            H_WND window)
{
    ReleaseCapture();
}

bool cWndOs::isActive(const cDisplay& display, H_WND window)
{
    return (GetForegroundWindow() == window);
}

bool cWndOs::toggleFullscreen(cWnd* window)
{
    if ((window == NULL) || !IsWindow(window->getHandle()))
        return false;

    HWND hWnd = window->getHandle();
    cWindowsFullscreenState* state =
        (cWindowsFullscreenState*)GetProp(hWnd, gwsWindowsFullscreenProperty);

    if (state != NULL)
    {
        // Window APIs can synchronously dispatch messages that destroy the
        // window and free its property. Work only from a local copy thereafter.
        cWindowsFullscreenState savedState = *state;
        if (!gwsSetWindowLongPtr(hWnd, GWL_STYLE, savedState.m_style) ||
            !gwsHasFullscreenState(hWnd, (HANDLE)state))
        {
            return false;
        }
        if (!gwsSetWindowLongPtr(hWnd, GWL_EXSTYLE, savedState.m_extendedStyle) ||
            !gwsHasFullscreenState(hWnd, (HANDLE)state))
        {
            return false;
        }
        if (!SetWindowPlacement(hWnd, &savedState.m_placement) ||
            !gwsHasFullscreenState(hWnd, (HANDLE)state))
        {
            return false;
        }

        if (!SetWindowPos(hWnd, NULL, 0, 0, 0, 0,
                          SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE |
                          SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE) ||
            !gwsHasFullscreenState(hWnd, (HANDLE)state))
        {
            return false;
        }

        HANDLE removedState = RemoveProp(hWnd, gwsWindowsFullscreenProperty);
        if (removedState != NULL)
            GlobalFree((HGLOBAL)removedState);
        return removedState != NULL;
    }

    cWindowsFullscreenState* newState =
        (cWindowsFullscreenState*)GlobalAlloc(GPTR, sizeof(cWindowsFullscreenState));
    if (newState == NULL)
        return false;

    newState->m_style = GetWindowLongPtr(hWnd, GWL_STYLE);
    newState->m_extendedStyle = GetWindowLongPtr(hWnd, GWL_EXSTYLE);
    newState->m_placement.length = sizeof(WINDOWPLACEMENT);
    if (!GetWindowPlacement(hWnd, &newState->m_placement))
    {
        GlobalFree((HGLOBAL)newState);
        return false;
    }

    HMONITOR monitor = MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO monitorInfo;
    monitorInfo.cbSize = sizeof(monitorInfo);
    if ((monitor == NULL) || !GetMonitorInfo(monitor, &monitorInfo))
    {
        GlobalFree((HGLOBAL)newState);
        return false;
    }

    if (!SetProp(hWnd, gwsWindowsFullscreenProperty, (HANDLE)newState))
    {
        GlobalFree((HGLOBAL)newState);
        return false;
    }

    // SetWindowLongPtr/SetWindowPos can synchronously destroy this window,
    // causing WM_DESTROY to remove and free the property value.
    cWindowsFullscreenState savedState = *newState;
    if (!gwsHasFullscreenState(hWnd, (HANDLE)newState))
        return false;

    bool changedStyle = gwsSetWindowLongPtr(
        hWnd, GWL_STYLE,
        savedState.m_style & ~((LONG_PTR)WS_OVERLAPPEDWINDOW));
    if (!changedStyle || !gwsHasFullscreenState(hWnd, (HANDLE)newState))
    {
        if (gwsHasFullscreenState(hWnd, (HANDLE)newState))
            gwsReleaseFullscreenState(hWnd, (HANDLE)newState);
        return false;
    }

    bool resized = SetWindowPos(hWnd, HWND_TOP,
                                monitorInfo.rcMonitor.left, monitorInfo.rcMonitor.top,
                                monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
                                monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top,
                                SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_NOACTIVATE) != 0;
    if (resized && gwsHasFullscreenState(hWnd, (HANDLE)newState))
        return true;

    // Roll back only while this state is still owned by the live HWND. If any
    // rollback call re-enters destruction or a nested fullscreen toggle, leave
    // the current owner to release its property value.
    if (!gwsHasFullscreenState(hWnd, (HANDLE)newState))
        return false;
    if (!gwsSetWindowLongPtr(hWnd, GWL_STYLE, savedState.m_style) ||
        !gwsHasFullscreenState(hWnd, (HANDLE)newState))
    {
        return false;
    }
    if (!SetWindowPlacement(hWnd, &savedState.m_placement) ||
        !gwsHasFullscreenState(hWnd, (HANDLE)newState))
    {
        return false;
    }
    if (!SetWindowPos(hWnd, NULL, 0, 0, 0, 0,
                      SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE |
                      SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE) ||
        !gwsHasFullscreenState(hWnd, (HANDLE)newState))
    {
        return false;
    }

    gwsReleaseFullscreenState(hWnd, (HANDLE)newState);
    return false;
}

bool cWndOs::saveFileDialog(H_WND window, cString& path)
{
    if (!IsWindow(window))
        return false;

    wchar_t filename[32768] = {};
    if (path.length() >= sizeof(filename) / sizeof(filename[0]))
        return false;
    for (uint i = 0; i < path.length(); ++i)
        filename[i] = path[i];

    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = window;
    dialog.lpstrFile = filename;
    dialog.nMaxFile = sizeof(filename) / sizeof(filename[0]);
    dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&dialog))
        return false;
    path = cString(filename);
    return true;
}

bool cWndOs::print(H_WND window)
{
    RECT bounds;
    if (!GetClientRect(window, &bounds) || (bounds.right <= 0) || (bounds.bottom <= 0))
        return false;

    PRINTDLGW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = window;
    dialog.Flags = PD_RETURNDC | PD_NOSELECTION | PD_NOPAGENUMS | PD_USEDEVMODECOPIESANDCOLLATE;
    bool accepted = PrintDlgW(&dialog) != 0;
    if (dialog.hDevMode != NULL)
        GlobalFree(dialog.hDevMode);
    if (dialog.hDevNames != NULL)
        GlobalFree(dialog.hDevNames);
    if (!accepted || (dialog.hDC == NULL))
        return false;

    // Capture the client area into a bitmap and stretch it over one page
    HDC printer = dialog.hDC;
    HDC source = GetDC(window);
    const int width = bounds.right;
    const int height = bounds.bottom;
    HDC capture = (source != NULL) ? CreateCompatibleDC(source) : NULL;
    HBITMAP image = (capture != NULL) ? CreateCompatibleBitmap(source, width, height) : NULL;
    HGDIOBJ old = (image != NULL) ? SelectObject(capture, image) : NULL;
    bool success = false;
    if ((old != NULL) && BitBlt(capture, 0, 0, width, height, source, 0, 0, SRCCOPY))
    {
        SelectObject(capture, old);
        old = NULL;
        BITMAPINFO format = {};
        format.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        format.bmiHeader.biWidth = width;
        format.bmiHeader.biHeight = -height;
        format.bmiHeader.biPlanes = 1;
        format.bmiHeader.biBitCount = 32;
        cArray<uint32> pixels((uint)width * height);
        if (GetDIBits(capture, image, 0, height, pixels.getBuffer(), &format, DIB_RGB_COLORS) == height)
        {
            DOCINFOW job = {};
            job.cbSize = sizeof(job);
            job.lpszDocName = L"GWS window";
            if (StartDocW(printer, &job) > 0)
            {
                int pageWidth = GetDeviceCaps(printer, HORZRES);
                int pageHeight = GetDeviceCaps(printer, VERTRES);
                double scale = (double)pageWidth / width;
                if (height * scale > pageHeight)
                    scale = (double)pageHeight / height;
                success = (StartPage(printer) > 0) &&
                    (StretchDIBits(printer, 0, 0, (int)(width * scale), (int)(height * scale),
                                   0, 0, width, height, pixels.getBuffer(), &format,
                                   DIB_RGB_COLORS, SRCCOPY) > 0) &&
                    (EndPage(printer) > 0);
                if (success)
                    success = EndDoc(printer) > 0;
                else
                    AbortDoc(printer);
            }
        }
    }
    if (old != NULL)
        SelectObject(capture, old);
    if (image != NULL)
        DeleteObject(image);
    if (capture != NULL)
        DeleteDC(capture);
    if (source != NULL)
        ReleaseDC(window, source);
    DeleteDC(printer);
    return success;
}

void cWndOs::enableDrops(cWnd* window)
{
    if ((window != NULL) && IsWindow(window->getHandle()))
        DragAcceptFiles(window->getHandle(), TRUE);
}
