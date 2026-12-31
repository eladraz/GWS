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
#include "xStl/data/hash.h"
#include "GWS/dc.h"
#include "GWS/wnd.h"
#include "GWS/keycode.h"
#include "GWS/wndOs.h"
#include "GWS/WindowsOS/app_win_os_msg.h"

#include "xStl/data/array.h"

#include <winuser.h>
#include <commctrl.h>
#include <windowsx.h>
#include <shellapi.h>

#ifdef _MSC_VER
#pragma comment(lib, "shell32.lib")
#endif


/* The window which is currently under the mouse (protected by the lock) */
static cMutex gws_lastOverLock;
static cWnd *gws_lastOver = NULL;

extern cMutex             gwsWindowsOsWindowListLock;
extern cHash<HWND, cWnd*> gwsWindowsOsWindowList;

struct cWindowsSizeFrame;
static cWindowsSizeFrame* gws_activeSizeFrame = NULL;

struct cWindowsSizeFrame
{
    explicit cWindowsSizeFrame(HWND window) :
        m_window(window), m_hasPending(false), m_pendingWidth(0), m_pendingHeight(0),
        m_previous(gws_activeSizeFrame) { gws_activeSizeFrame = this; }
    ~cWindowsSizeFrame() { gws_activeSizeFrame = m_previous; }

    HWND m_window;
    bool m_hasPending;
    guint m_pendingWidth;
    guint m_pendingHeight;
    cWindowsSizeFrame* m_previous;
};

static bool gwsIsRegisteredWindow(HWND window, cWnd* object)
{
    cLock lock(gwsWindowsOsWindowListLock);
    return gwsWindowsOsWindowList.hasKey(window) &&
           (gwsWindowsOsWindowList[window] == object);
}

static void gwsDispatchSize(HWND window, cWnd* object,
                            guint width, guint height)
{
    for (cWindowsSizeFrame* frame = gws_activeSizeFrame;
         frame != NULL;
         frame = frame->m_previous)
    {
        if (frame->m_window == window)
        {
            frame->m_hasPending = true;
            frame->m_pendingWidth = width;
            frame->m_pendingHeight = height;
            return;
        }
    }

    cWindowsSizeFrame frame(window);

    do
    {
        frame.m_hasPending = false;
        if (!gwsIsRegisteredWindow(window, object))
            break;

        // onSize may synchronously resize or destroy this window. Never use
        // the cWnd pointer after dispatch; nested WM_SIZE messages are queued
        // in the stack frame above and replayed only if it is still registered.
        object->onSize(width, height);

        if (!frame.m_hasPending ||
            ((frame.m_pendingWidth == width) &&
             (frame.m_pendingHeight == height)))
        {
            break;
        }
        width = frame.m_pendingWidth;
        height = frame.m_pendingHeight;
    }
    while (true);
}


/*
 * Convert one UTF-16 Windows filename into an ASCII file URI. URI path bytes
 * outside the unreserved set are escaped, so spaces, '%' and UTF-8 bytes are
 * represented without depending on the current Windows code page.
 */
static cString gwsFilePathToUri(const unichar* path)
{
    int utf8Length = WideCharToMultiByte(CP_UTF8, 0, path, -1, NULL, 0, NULL, NULL);
    if (utf8Length <= 1)
        return cString();

    cArray<char> utf8;
    utf8.changeSize(static_cast<uint>(utf8Length));
    if (WideCharToMultiByte(CP_UTF8, 0, path, -1, utf8.getBuffer(), utf8Length,
                            NULL, NULL) == 0)
    {
        return cString();
    }

    bool isUncPath = (utf8.getBuffer()[0] == '\\') &&
                     (utf8.getBuffer()[1] == '\\');
    cString uri(isUncPath ? "file:" : "file:///");
    static const char hex[] = "0123456789ABCDEF";

    for (int i = 0; utf8.getBuffer()[i] != '\0'; ++i)
    {
        unsigned char value = static_cast<unsigned char>(utf8.getBuffer()[i]);
        if (value == '\\')
        {
            uri += '/';
        }
        else if (((value >= 'A') && (value <= 'Z')) ||
                 ((value >= 'a') && (value <= 'z')) ||
                 ((value >= '0') && (value <= '9')) ||
                 (value == '-') || (value == '.') || (value == '_') ||
                 (value == '~') || (value == '/') || (value == ':'))
        {
            uri += static_cast<char>(value);
        }
        else
        {
            uri += '%';
            uri += hex[value >> 4];
            uri += hex[value & 0x0f];
        }
    }

    return uri;
}

static bool gwsIsUrlShortcut(const unichar* path)
{
    uint length = 0;
    uint filenameStart = 0;
    while (path[length] != 0)
    {
        if ((path[length] == '\\') || (path[length] == '/'))
            filenameStart = length + 1;
        ++length;
    }

    if (length - filenameStart < 4)
        return false;

    uint extension = length - 4;
    unichar first = path[extension + 1];
    unichar second = path[extension + 2];
    unichar third = path[extension + 3];
    if (first >= 'A' && first <= 'Z') first += 'a' - 'A';
    if (second >= 'A' && second <= 'Z') second += 'a' - 'A';
    if (third >= 'A' && third <= 'Z') third += 'a' - 'A';

    return (path[extension] == '.') && (first == 'u') &&
           (second == 'r') && (third == 'l');
}

static bool gwsIsHexDigit(char value)
{
    return ((value >= '0') && (value <= '9')) ||
           ((value >= 'A') && (value <= 'F')) ||
           ((value >= 'a') && (value <= 'f'));
}

static cString gwsInternetUrlToUri(const unichar* url)
{
    // Only accept values with a syntactically valid URI scheme before the ':'.
    if (!(((url[0] >= 'A') && (url[0] <= 'Z')) ||
          ((url[0] >= 'a') && (url[0] <= 'z'))))
    {
        return cString();
    }

    uint schemeEnd = 1;
    while (url[schemeEnd] != 0)
    {
        unichar value = url[schemeEnd];
        if (value == ':')
            break;
        if (!(((value >= 'A') && (value <= 'Z')) ||
              ((value >= 'a') && (value <= 'z')) ||
              ((value >= '0') && (value <= '9')) ||
              (value == '+') || (value == '-') || (value == '.')))
        {
            return cString();
        }
        ++schemeEnd;
    }
    if (url[schemeEnd] != ':')
        return cString();

    int utf8Length = WideCharToMultiByte(CP_UTF8, 0, url, -1, NULL, 0, NULL, NULL);
    if (utf8Length <= 1)
        return cString();

    cArray<char> utf8;
    utf8.changeSize(static_cast<uint>(utf8Length));
    if (WideCharToMultiByte(CP_UTF8, 0, url, -1, utf8.getBuffer(), utf8Length,
                            NULL, NULL) == 0)
    {
        return cString();
    }

    cString uri;
    static const char hex[] = "0123456789ABCDEF";
    for (int i = 0; utf8.getBuffer()[i] != '\0'; ++i)
    {
        unsigned char value = static_cast<unsigned char>(utf8.getBuffer()[i]);
        if (((value >= 'A') && (value <= 'Z')) ||
            ((value >= 'a') && (value <= 'z')) ||
            ((value >= '0') && (value <= '9')) ||
            (value == '-') || (value == '.') || (value == '_') || (value == '~') ||
            (value == ':') || (value == '/') || (value == '?') || (value == '#') ||
            (value == '[') || (value == ']') || (value == '@') || (value == '!') ||
            (value == '$') || (value == '&') || (value == '\'') || (value == '(') ||
            (value == ')') || (value == '*') || (value == '+') || (value == ',') ||
            (value == ';') || (value == '='))
        {
            uri += static_cast<char>(value);
        }
        else if ((value == '%') && (utf8.getBuffer()[i + 1] != '\0') &&
                 (utf8.getBuffer()[i + 2] != '\0') &&
                 gwsIsHexDigit(utf8.getBuffer()[i + 1]) &&
                 gwsIsHexDigit(utf8.getBuffer()[i + 2]))
        {
            uri += '%';
            uri += utf8.getBuffer()[i + 1];
            uri += utf8.getBuffer()[i + 2];
            i += 2;
        }
        else
        {
            uri += '%';
            uri += hex[value >> 4];
            uri += hex[value & 0x0f];
        }
    }

    return uri;
}

static cString gwsReadUrlShortcut(const unichar* path)
{
    const DWORD bufferSize = 32768;
    cArray<unichar> url;
    url.changeSize(static_cast<uint>(bufferSize));
    DWORD length = GetPrivateProfileStringW(L"InternetShortcut", L"URL", L"",
                                             url.getBuffer(), bufferSize, path);
    if ((length == 0) || (length >= bufferSize - 1))
        return cString();

    return gwsInternetUrlToUri(url.getBuffer());
}

static void gwsDispatchFileDrop(cWnd* window, HDROP drop)
{
    cString uriList;
    UINT count = DragQueryFileW(drop, 0xffffffff, NULL, 0);
    for (UINT i = 0; i < count; ++i)
    {
        UINT pathLength = DragQueryFileW(drop, i, NULL, 0);
        if (pathLength == 0)
            continue;

        cArray<unichar> path;
        path.changeSize(static_cast<uint>(pathLength) + 1);
        if (DragQueryFileW(drop, i, path.getBuffer(), pathLength + 1) == 0)
            continue;

        cString uri;
        if (gwsIsUrlShortcut(path.getBuffer()))
            uri = gwsReadUrlShortcut(path.getBuffer());
        if (uri.length() == 0)
            uri = gwsFilePathToUri(path.getBuffer());
        if (uri.length() != 0)
        {
            uriList += uri;
            uriList += '\n';
        }
    }

    // The HDROP handle belongs to the system and must be released before the
    // application callback, which may close or delete this cWnd.
    DragFinish(drop);
    if (uriList.length() != 0)
        window->onDrop(uriList);
}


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
            // Free fullscreen state if the window is closed before the caller
            // toggles fullscreen off. Windows removes properties at destruction
            // but does not own the value stored in one.
            HANDLE fullscreenState = RemoveProp(
                mWnd->getHandle(), TEXT("GWS_FULLSCREEN_STATE"));
            if (fullscreenState != NULL)
                GlobalFree((HGLOBAL)fullscreenState);

            // The window is going away, it can't stay the window under the mouse
            cLock lock(gws_lastOverLock);
            if (gws_lastOver == mWnd)
            {
                gws_lastOver = NULL;
            }
        }
        mWnd->onDestroy();
        break;

    case WM_DROPFILES:
        gwsDispatchFileDrop(mWnd, (HDROP)wParam);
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

    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
        x = GET_X_LPARAM(lParam) + mWnd->m_scrollX;
        y = GET_Y_LPARAM(lParam) + mWnd->m_scrollY;

        // Setup the cWnd flags
        if (wParam & MK_CONTROL) flags |= cWnd::ControlDown;
        if (wParam & MK_SHIFT) flags |= cWnd::ShiftDown;

        if (message == WM_LBUTTONDOWN)
            mWnd->onLButtonDown(flags, cPoint(x, y));
        else
            mWnd->onRButtonDown(flags, cPoint(x, y));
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

        // Ignore auto-repeat WM_KEYDOWN messages for F11.
        if ((wParam == VK_F11) && (lParam & (1L << 30)))
            break;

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
        case VK_F11:     mWnd->onChar(flags, GWS_VK_F11);        break;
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
            HWND window = mWnd->getHandle();
            RECT windowRect;
            GetWindowRect(window, &windowRect);
            cPoint upperLeft = mWnd->m_saveRect.getUpperLeft();
            bool resized = (mWnd->m_saveRect.getWidth() !=
                            (guint)(windowRect.right - windowRect.left)) ||
                           (mWnd->m_saveRect.getHeight() !=
                            (guint)(windowRect.bottom - windowRect.top));
            mWnd->m_saveRect = cRect(upperLeft,
                                     cPoint(upperLeft.getX() + (windowRect.right - windowRect.left),
                                            upperLeft.getY() + (windowRect.bottom - windowRect.top)));
            cWndOs::changeBackPaintWindow(mWnd);

            if (resized)
            {
                RECT clientRect;
                GetClientRect(window, &clientRect);
                gwsDispatchSize(window, mWnd,
                                (guint)(clientRect.right - clientRect.left),
                                (guint)(clientRect.bottom - clientRect.top));
            }
        }
        break;
    }
}
