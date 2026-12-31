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


#ifndef __TBA_STL_GWS_WNDOS_H
#define __TBA_STL_GWS_WNDOS_H

/**
 * @file wndOs.h
 * @brief Platform operations used by cWnd.
 * @author Elad Raz
 */

/* Include files */
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/hwnd.h"
#include "GWS/wnd.h"
#include "GWS/rect.h"

/** @brief Dispatch window operations to the selected native backend. */
class cWndOs
{
public:
    /*
     * Creates a valid window with a message queue and connect it to the cWnd
     * class. After a call to this function the window should be visible.
     *
     * For some operation system, the message loop is in different thread what
     * makes the 'CREATE' message to be send. The cWndOS should save this class
     * and dispatch it only after the call for 'registerWindowCallback' other
     * wise the window will not receive this notification.
     *
     * For parameter list see cWnd::create function.
     */
    static H_WND createWindow(const cDisplay&   display,
                              const cWnd*       parentObject,
                              const cString&    windowName,
                              const cRect&      region,
                              const cColor&     background,
                              cWnd::WindowFlags flags,
                              cWnd*             thisWindow);


    /*
     * This function prepare the message-loop for the window, or any other
     * data the GWS engine should
     *
     * Before the registration you must call this function.
     */
    static void makeExtraData(cWnd *window);


    /*
     * Register the Callback messages from the window through the GWS internal
     * system, into the cWnd window.
     *
     * display - The display were the window is located
     * window  - The handle to the window
     * object  - The callback class. There isn't a reference counter. cWnd
     *           must terminate with the dtor! Otherwise page-fault should
     *           be generated.
     */
    static void registerWindowCallback(const cDisplay & display,
                                       H_WND window,
                                       cWnd *object);


    /*
     * Detach the window messages callback from the cWnd object.
     *
     * display - The display were the window is located
     * window  - The handle to the window
     */
    static void unregisterWindowCallback(const cDisplay & display,
                                         H_WND window);

    /*
     * Destroy the window.
     *
     * For non-threaded message loop window, be-aware that the 'DESTROY'
     * message should be send to the client window.
     *
     * The implementation must:
     *   - dispatch onDestroy() exactly once;
     *   - unregister the window (see unregisterWindowCallback) and free all
     *     OS resources of the window;
     *   - clear 'window->hHandle' to H_WND_NULL;
     *   - never touch 'window' after onDestroy() was dispatched, because
     *     onDestroy() may delete the cWnd object;
     *   - accept a re-entrant call for the same window while onDestroy() runs
     *     (cWnd::close() or ~cWnd() called from onDestroy()): such a call
     *     only clears 'window->hHandle' and returns.
     *   - do nothing for the desktop window.
     *
     * window  - The class for the window.
     */
    static void destroyWindow(cWnd* window);

    /**
     * @brief Submit a native full-screen toggle request.
     * @param window Top-level window owned by the caller.
     * @return True if the request was submitted, not necessarily completed.
     */
    static bool toggleFullscreen(cWnd* window);

    /**
     * @brief Print the visible client area through the native print dialog.
     * @param window Live window owned by the caller.
     * @return True if the area was printed.
     */
    static bool print(H_WND window);

    /**
     * @brief Ask for a file path with the native save dialog.
     * @param window Live window which owns the dialog.
     * @param path Suggested file name; receives the chosen path on success.
     * @return True if a path was chosen.
     */
    static bool saveFileDialog(H_WND window, cString& path);

    /**
     * @brief Register a window as a native drop target.
     * @param window Live window that will receive cWnd::onDrop() callbacks.
     */
    static void enableDrops(cWnd* window);

    /*
     * Request to refresh the window. After a call to this function the
     * window message queue should contain a message telling the window
     * to draw itself (The hole window).
     *
     * display - The display were the window is located
     * window  - The handle to the window
     * erase - Should the operation system erase the older content of
     *         the window. This flag is often ignore.
     */
    static void invalidate(const cDisplay & display,
                           H_WND window,
                           bool erase);

    /*
     * Request to refresh a part from the window. After a call to this
     * function the window message queue should contain a message telling
     * the window to draw a part of itself.
     *
     * display - The display were the window is located
     * window  - The handle to the window
     * x1,y1 - The left right corner
     * x2,y2 - The right bottom corner.
     * erase - Should the operation system erase the older content of
     *         the window. This flag is often ignore.
     */
    static void invalidateRect(const cDisplay & display,
                               H_WND window,
                               guint x1, guint y1,
                               guint x2, guint y2,
                               bool erase);

    /*
     * Returns handle to the desktop window of a display.
     *
     * display - The display were the window is located
     */
    static H_WND getDesktopWindow(const cDisplay& disp);

    /*
     * Return the name of the window (Often used as the title.)
     *
     * display - The display were the window is located
     * window  - The handle to the window
     */
    static cString getWindowName(const cDisplay& display,
                                 H_WND window);

    /*
     * Returns the window rectangle relative to screen.
     *
     * display - The display were the window is located
     * window  - The handle to the window
     */
    static cRect getWindowRect(const cDisplay& display,
                               H_WND window);

    /*
     * Returns the window rectangle relative to the client (this cWnd),
     * This function return the rectangle where the first pointer is the
     * start of drawing function (without the title or the scrolling).
     *
     * display - The display were the window is located
     * window  - The handle to the window
     */
    static cRect getClientRect(const cDisplay& display,
                               H_WND window);

    /*
     * Change the window operation system name (Often used as the title.)
     *
     * display - The display were the window is located
     * window  - The handle to the window
     * name - The new window name
     */
    static void setWindowName(const cDisplay& display,
                              H_WND window,
                              const cString& name);

    /*
     * Change the back paint buffer if exists.
     */
    static void changeBackPaintWindow(cWnd *object);

    /*
     * Change the window size and location (Move window)
     *
     * display - The display were the window is located
     * window  - The handle to the window
     * rect    - The new window position relative to it's parent.
     */
    static void setWindowRect(const cDisplay & display,
                              H_WND window,
                              const cRect& rect);

    /*
     * The default painting of a standard window usually implement the
     * background painting (or special window drawing) or background
     * picture.
     */
    static void defaultPaint(cDC &dc, cWnd *object);

    /*
     * Start (or restart) a timer of the window. The backend calls
     * cWnd::onTimer(id) on the GUI thread every 'milliseconds' until
     * killTimer() is called. Destroying the window stops all its timers.
     */
    static void setTimer(const cDisplay& display,
                         H_WND window,
                         guint id,
                         guint milliseconds);

    /*
     * Stop a timer started by setTimer(). Unknown ids are ignored.
     */
    static void killTimer(const cDisplay& display,
                          H_WND window,
                          guint id);

    /*
     * Change the keyboard focus (grabbing) to this window. After a call to
     * this function all keyboard messages will be passed to this window.
     */
    static void setFocus(const cDisplay& display,
                         H_WND window);

    /*
     * Take over the mouse motions. All mouse operation will be send to the
     * window after a call for this function even when the mouse is not pointed
     * to the window.
     * This function is good when the window wants to change it's location
     * according to the mouse position. Even when the mouse it's outside
     * the position of the window.
     */
    static void setCapture(const cDisplay& display, H_WND window);

    /*
     * Release the mouse grab taken from 'setCapture'
     */
    static void releaseCapture(const cDisplay& display, H_WND window);

    /*
     * Return whether the window 'window' is the active/foreground window
     * in the system. The foreground window should be drawn with some
     * different way to signal the user that this is the active window.
     */
    static bool isActive(const cDisplay& display, H_WND window);
};

#endif // __TBA_STL_GWS_WNDOS_H
