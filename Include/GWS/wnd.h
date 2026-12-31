/*
 * Copyright (c) 2000-2026, Elad Raz. All rights reserved.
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

#ifndef __TBA_STL_GWS_WND_H
#define __TBA_STL_GWS_WND_H

/**
 * @file wnd.h
 * @brief Native windows, drawing and input callbacks.
 * @author Elad Raz
 */

/** @brief GWS provides full screen, drop registration and close notifications. */
#define GWS_NATIVE_WINDOW_ACTIONS 1

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "GWS/hwnd.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/dc.h"
#include "GWS/color.h"
#include "GWS/rect.h"
#include "GWS/point.h"
#include "GWS/keycode.h"

// The GWS library mode record (GWS/event.h), used by cWnd::onRawEvent
struct cGwsEvent;

/**
 * @brief Wrap a native window and dispatch its events to virtual handlers.
 * @details Create and operate the window on the thread that pumps GWS events.
 */
class cWnd
{
public:
    /*
     * Constructor. Creates window class which pointed to non-exist window.
     */
    cWnd();

    /*
     * Virtual destructor.
     * NOTE: In the subclass constructor you shouldn't touch the m_parent
     *       pointer. It's invalid!
     */
    virtual ~cWnd();

    // Windowing function
    /*
     * Window-class flags
     *
     * Mode of the new created window. Used with the function "cWnd::create"
     */
    typedef enum
    {
        // Is the window has border?
        GWS_WNDFLAGS_WINDOW_BORDER  = (1 << 0),
        // Is the window connected to the window-manager
        GWS_WNDFLAGS_APPLICATION    = (1 << 1),
        // Is it a child window?
        GWS_WNDFLAGS_CHILD          = (1 << 2),
        // Should we use background for the window?
        GWS_WNDFLAGS_USEBACKGROUND  = (1 << 3),

        // Animation window flag.
        // Creates double buffering window. The drawing prepared over a back-
        // surface, and fast output on the screen.
        // This flag is optional and depends on the
        // Windows-Manager abilities.
        //
        // Should draw the window at back-picture and then pass it to the device?
        GWS_WNDFLAGS_BACK_PAINT     = (1 << 29),

        /*
         * Transparent flags
         *
         * Optional flags. Depends on the operation system.
         * If the Windows-Manager allow the operation the
         * GWS system use it.
         *
         * GWS_WNDFLAGS_PARENT_IMAGE - Try to copy a pixmap of the parent, and
         *                             draw it at each painting of the window.
         *                             [Windows/Linux]
         *
         * GWS_WNDFLAGS_TRANSPARENT  - Use real transparently. Your drawing is
         *                             over the parent drawing.
         *                             [Windows]
         */
        // Save the current parent picture and draw it every drawing as
        // background.
        GWS_WNDFLAGS_PARENT_IMAGE   = (1 << 30),
        // Optional flag, depend on the windows-system.
        GWS_WNDFLAGS_TRANSPARENT    = (1U << 31)
    } flags;
    typedef uint32 WindowFlags;

    /*
     * Create a OS-window and attach the message loop into this class. All the
     * events are dispatched into the classes virtual function handlers.
     *
     * display - The display for the created window.
     * parent  - The parent window. If this variable is NULL then the parent
     *           window will be the default 'getDesktop()' pointer for the
     *           'display'
     *           NOTE: This parameter is a simple pointer (and not a smart-
     *                 pointer) since if the parent dead, killed or whatever
     *                 most graphic system will automatic kill the children,
     *                 This is the reason why the m_parent shouldn't be touch
     *                 when 'onDestroy' or the destructor are called!
     * windowName - The name for the window. This is often the title of the GUI
     *              window itself.
     * region  - The region of the window. This is the coordinate for the
     *           window. For advanced window, which have a shape mask use
     *           the 'setShapeMask' function. These functions, however doesn't
     *           apply for all graphic system.
     * background - The background color to be used for the window. The color
     *              is in used only is the GWS_WNDFLAGS_USEBACKGROUND is on.
     *
     * Throws exception (FAILED) if the window creation is failed.
     */
    virtual void create(const cDisplay& display,
                        const cWnd*     parent,
                        const cString&  windowName,
                        const cRect&    region,
                        const cColor&   background,
                        WindowFlags     flags);

    /*
     * Destroy the window. Close the OS window and delete the message loop.
     */
    virtual void close();

    /**
     * @brief Request a transition into or out of full screen.
     * @return True if the backend submitted the request for this top-level
     *    window. The window manager may complete it asynchronously or ignore it.
     */
    bool toggleFullscreen();

    /**
     * @brief Show the native print dialog and print the visible client area.
     * @details Windows and macOS only. Nothing is printed on cancellation.
     * @return True if the area was printed; false on cancellation, failure or
     *    a backend without a print dialog.
     */
    bool print();

    /**
     * @brief Ask the user for a file path with the native save dialog.
     * @details Windows and macOS only. The dialog confirms overwriting an
     *    existing file. No file is created.
     * @param path Holds the suggested file name; receives the chosen path.
     *    Unchanged when the call returns false.
     * @return True if a path was chosen; false on cancellation, failure or a
     *    backend without a save dialog.
     */
    bool saveFileDialog(cString& path);

    /**
     * @brief Register the current native window to receive onDrop() callbacks.
     * @details Call after creation. A call without a native handle has no effect.
     *    Windows accepts shell file drops, including Internet shortcuts.
     *    Cocoa and X11 also accept URL drops.
     */
    void enableDrops();

    /**
     * @brief Notify the application before the system closes this window.
     * @details To keep other windows open, select a new main window before
     *    returning. This callback cannot veto the close. Do not destroy the
     *    window here. The default implementation does nothing.
     */
    virtual void onCloseRequest();

    /**
     * @brief Handle a native drop after enableDrops().
     * @param uriList Newline-separated URIs with percent-encoded file names.
     *    The reference is valid only during the callback. Validate each URI
     *    before opening it or reading a local file.
     * @return True if the application accepted the drop. The default is false.
     */
    virtual bool onDrop(const cString& uriList);

    /*
     * Copy constructor, operator =
     * Implement by the compiler with the normal implementation.
     */


    // Get window attributes

    /*
     * Return the name of the window (Often used as the title.)
     */
    virtual cString getWindowName();

    /*
     * Returns the window rectangle relative to screen.
     */
    virtual cRect getWindowRect();

    /*
     * Returns the window rectangle relative to the client (this cWnd),
     * This function return the rectangle where the first pointer is the
     * start of drawing function (without the title or the scrolling).
     *
     * This function is virtual since driven classes can implement their own
     * window style and enable to driven-driven classes to write to only a
     * portion of this window.
     */
    cRect getClientRect();

    /*
     * Return the window rect relative to parent. This window is the
     * rect pass to the 'create' function.
     */
    cRect getRect() const;


    // Change window attributes

    /*
     * Change the window operation system name (Often used as the title.)
     *
     * name - The new window name
     */
    virtual void setWindowName(const cString& name);

    /*
     * Change the window size and location (Move window).
     *
     * rect - The new window rect.
     */
    virtual void setWindowRect(const cRect& rect);

    /*
     * Change the keyboard focus (grabbing) to this window. After a call to
     * this function all keyboard messages will be passed to this window.
     */
    void setFocus();


    // Device-content function

    /*
     * Return a construct DC object that can be used for drawing over
     * the window.
     * The function is const because the class member is not change.
     */
    cDC getDC() const;

    /*
     * Request to refresh the window. After a call to this function the
     * window message queue should contain a message telling the window
     * to draw itself (The hole window).
     *
     * erase - Should the operation system erase the older content of
     *         the window. This flag is often ignore.
     */
    void invalidate(bool erase = false) const;

    /*
     * Request to refresh a part from the window. After a call to this
     * function the window message queue should contain a message telling
     * the window to draw a part of itself.
     *
     * rect  - cRect object describes the section of the window
     *         for the refresh. This value relative to the beginning
     *         of the window. Which is (0,0) for the left-right corner
     *         or (width, height) for the left-right corner.
     * erase - Should the operation system erase the older content of
     *         the window. This flag is often ignore.
     */
    void invalidate(const cRect& rect,
                    bool erase = false) const;

    /*
     * Request to refresh a part from the window. After a call to this
     * function the window message queue should contain a message telling
     * the window to draw a part of itself.
     *
     * x1,y1 - The left right corner
     * x2,y2 - The right bottom corner.
     * erase - Should the operation system erase the older content of
     *         the window. This flag is often ignore.
     */
    void invalidate(guint x1, guint y1,
                    guint x2, guint y2,
                    bool erase = false) const;

    // Callback functions

    /*
     * Called to notify that the mouse was enter for the first time to the
     * window. This function is good for telling the button to light them-
     * self or changing the keyboard focus (Linux kind application)
     */
    virtual void onEnter();

    /*
     * Called when the mouse was left the area of the window. Used to taken
     * the focus from the window.
     */
    virtual void onLeave();

    /*
     * Called when the window should draw itself. The update region save in
     * the 'dc' as the clipping area.
     * When overload this function, remember to call to it's base-class handler
     * for the default painting of the control.
     *
     * dc - The device content of the drawing window. This object constructed
     *      by the operation system and it's should be used for right clipping.
     */
    virtual void onPaint(cDC &dc);

    /*
     * The flags for the mouse events and keyboard events
     */
    enum KeyboardState {
        // The control key is down
        ControlDown = 1,
        // The shift key is down
        ShiftDown = 2,
        // The alt key is down
        AltDown = 4,
        // The Windows (Super) key is down (X11 only for now)
        WinDown = 8
    };

    /*
     * Called when the mouse change it's location inside the window.
     *
     * flags - The flags for the mouse. Should contains the mouse keys
     *         entries (Is ALT,CTRL, LBUTTON etc. pressed?)
     *         A combination of zero, one or more of the enum values of
     *         MouseButtons
     *
     * point - The current point of the mouse.
     */
    virtual void onMouseMove(uint32 flags, const cPoint& point);

    // Positive distances scroll down, in client pixels.
    virtual void onMouseWheel(gint pixels) {}

    // Cocoa key equivalents. Return false to leave the native menu in charge.
    virtual bool onShortcut(gchar key) { return false; }

    /*
     * Called when the mouse left button first pressed.
     *
     * flags - The flags for the mouse. Should contains the mouse keys
     *         entries (Is ALT,CTRL, LBUTTON etc. pressed?)
     *         A combination of zero, one or more of the enum values of
     *         MouseButtons
     *
     * point - The current point of the mouse.
     */
    virtual void onLButtonDown(uint32 flags, const cPoint& point);

    /*
     * Called when the mouse left button was clicked and right away down
     * again (What is called double-click)
     *
     * flags - The flags for the mouse. Should contains the mouse keys
     *         entries (Is ALT,CTRL, LBUTTON etc. pressed?)
     *         A combination of zero, one or more of the enum values of
     *         MouseButtons
     *
     * point - The current point of the mouse.
     */
    virtual void onLButtonDoubleDown(uint32 flags, const cPoint& point);

    /*
     * Called when the mouse left button released.
     *
     * flags - The flags for the mouse. Should contains the mouse keys
     *         entries (Is ALT,CTRL, LBUTTON etc. pressed).
     *         A combination of zero, one or more of the enum values of
     *         MouseButtons
     *
     * point - The current point of the mouse.
     */
    virtual void onLButtonUp(uint32 nFlags, const cPoint& point);

    /**
     * @brief Handle a press of the right mouse button.
     * @details A second press of a double click arrives here too. The default
     *    implementation does nothing.
     * @param flags Modifier keys, a combination of KeyboardState values.
     * @param point Pointer position, in the coordinates of onLButtonDown().
     */
    virtual void onRButtonDown(uint32 flags, const cPoint& point);

    /*
     * Called when the window receives a command. The command are messages
     * sending from other window and they describe some kind of notification
     * with parameters. See 'Standard windows commands' for commands list.
     * The command is a number limited in the 'gwsdef.h' file.
     *
     * command - The command for the notification
     * extra - Pointer to private memory area. See cPackage
     *
     * CONST NOTE:
     *   This function can be called from const cWnd pointers. I know that
     *   there isn't any 'const' suffix in the function declaration, this
     *   is meant to prevent code implementation for 'onCommand'.
     */
    virtual void onCommand(commandType command, cSmartPtr<cPackage> extra);

    /*
     * Called when a new character was entered.
     *
     * flags     - The keyboard special keys. see KeyboardState
     * character - The character that was pressed.
     */
    virtual void onChar(uint32 flags, gchar character);


    /*
     * Called upon notification of a change in the input keyboard
     */
    virtual void onKeyboardLayoutChange();

    /*
     * Called when the window is destroy and not shown on the screen.
     * Called after a call to 'close()' function.
     *
     * NOTE: In the subclass constructor you shouldn't touch the m_parent
     *       pointer. It's invalid!
     */
    virtual void onDestroy();

    /*
     * Called when the window is created on the screen.
     */
    virtual void onCreate();

    /*
     * Called when the window receive a focus from the keyboard.
     */
    virtual void onFocusIn();

    /*
     * Called when the window's keyboard focus was taken away.
     */
    virtual void onFocusOut();

    /*
     * Called when the scrolling change it's location.
     */
    virtual void onScroll();

    /*
     * Called on the GUI thread when a timer started by setTimer() expires.
     *
     * id - The identifier given to setTimer().
     */
    virtual void onTimer(guint id);

    /*
     * Called when the size of the window changed (the X11 ConfigureNotify).
     *
     * width, height - The new client size in pixels.
     */
    virtual void onSize(guint width, guint height);

    /*
     * Called when the window moved (the X11 ConfigureNotify). The origin
     * is in the coordinates of the parent window, as getWindowRect() gives it.
     *
     * x, y - The new upper left corner.
     */
    virtual void onMove(gint x, gint y);

    /*
     * The raw event hook. When cGwsLibrary::setRawEvents(true) is set, the
     * X events of the window are also translated into cGwsEvent records (the
     * records of the library mode, surface 0) and passed here one by one, before
     * the matching onXxx callback. Off by default; the window still gets its
     * callbacks in either case.
     *
     * event - The record (valid only during the call).
     */
    virtual void onRawEvent(const cGwsEvent& event);

    /*
     * Start a timer: onTimer(id) is called every 'milliseconds' until
     * killTimer(id) is called or the window is destroyed. Calling it again
     * with the same id restarts the timer with the new interval.
     *
     * id           - An identifier of the timer, unique within the window.
     * milliseconds - The interval, must be greater than 0.
     */
    void setTimer(guint id, guint milliseconds);

    /*
     * Stop a timer started by setTimer(). Stopping a timer which isn't
     * running is allowed.
     */
    void killTimer(guint id);

    /*
     * Take over the mouse motions. All mouse operation will be send to the
     * window after a call for this function even when the mouse is not pointed
     * to the window.
     * This function is good when the window wants to change it's location
     * according to the mouse position. Even when the mouse it's outside
     * the position of the window.
     */
    void grabMouse();

    /*
     * Release the mouse grab taken from 'granMouse'
     */
    void releaseGrab();

    /*
     * Return true if this window is the active (foreground) main window in the system.
     */
    bool isActive();


    // Window-manager communicator functions

    /*
     * Returns cWnd object pointed to the desktop window of a display.
     *
     * disp - The display for the desktop window.
     *
     * Usually this is the window manager main window.
     */
    static const cWnd* getDesktop(const cDisplay& disp);

    /*
     * Return the rect for new window which located at the center of a display
     *
     * disp - The display for the center calculation
     * width - The width of the new window
     * height - The height for the new window.
     */
    static const cRect getCenterLocation(cDisplay &disp,
                                         guint width,
                                         guint height);

    // Handle device

    /*
     * Return the display object where the window is constructed to.
     */
    cDisplay getDisplay() const;

    /*
     * Return OS handle to the window
     */
    H_WND getHandle() const;

    /*
     * Return the parent window pointer. NULL means that there isn't any parent
     * window, or the window doesn't construct in the normal 'cWnd::create' ways
     */
    const cWnd* getParent() const;

    /*
     * Return true if the window is transparent (The below window is also draw
     * itself).
     */
    bool isTransparent() const;

    /*
     * Returns the x's scrolling position.
     */
    gint getScrollX() const;

    /*
     * Returns the y's scrolling position.
     */
    gint getScrollY() const;

    /*
     * Scroll up the window into new position, redraw the window if needed.
     * The scrolling are relative points to the window location. Meaning
     * that scrolling (5,5) draws the (5,5) point as it was (0,0) and point
     * (100,0) as point (95, -5) [Not drawn].
     *
     * x - The new x scroll location.
     * y - The new y scroll location.
     */
    virtual void scrollTo(gint x, gint y);

    /*
     * Return true if the window handle is valid and the object constructed.
     */
    bool isValid();

protected:
    /*
     * Change the client rect position
     */
    void setClientRect(const cRect& rect);

    /*
     * Handle to the operation-system window. Contains handle to the
     * window and extra-data need for the GWS system.
     */
    H_WND          hHandle;
    H_EXTRA_DATA   hHandleExtra;

    /*
     * Handle to the display where the window is constructed at.
     */
    cDisplay hDisplay;

    /*
     * The background color of the window.
     */
    cColor m_background;
    bool m_isBackground;

    /*
     * True if the window is transparent: window hiding by it draw themself
     * before this window. See GWS_WNDFLAGS_TRANSPARENT for information.
     */
    bool m_isTransparent;

    /*
     * True if the window is base over an image copy of lower window. See
     * GWS_WNDFLAGS_PARENT_IMAGE for more information.
     */
    bool m_isParentPicture;

    /*
     * Pointer to the parent window.
     */
    const cWnd* m_parent;

    /*
     * The cache coordinates of the window.
     */
    cRect m_saveRect;

    /*
     * Stores the client-rect members.
     */
    bool  m_isClientRect;
    cRect m_clientRect;

private:
    // Friends
    friend class cWndOs;

    /*
     * Deny copy-constructor and operator = for all window children.
     */
    cWnd(const cWnd& other);
    cWnd& operator = (const cWnd& other);

    /* Members */

    // Is the mouse is over the window ('onEnter;)
    bool m_isOver;

    // Is the mouse movement are grabbed?
    bool m_isGrab;

    // Is the window created?
    bool m_isCreated;

    // Is there is a back-painting?
    bool m_backPaint;

    // Scrolling independent-os support. Each pixel and child-windows add these values
    // The x location of the (0,0) pixel
    int m_scrollX;
    // The y location of the (0,0) pixel
    int m_scrollY;

    /*
     * These friends are the GWS base engine functions. The macOS and X11
     * backends only use the cWndOs friendship above.
     * TODO: Convert all these function to a class
     */
    #ifdef GWS_WIN32
        // Window engine function.
        friend void GWSWindowsDispatch(cWnd *mWnd, UINT message, WPARAM wParam, LPARAM lParam);
        friend void GWSdrawMethod(cWnd* mWnd, HDC dc, const RECT& rcPaint);
        friend void WINDOWSwndos_ChangeBackPaintWindow(cWnd *object);
    #endif
};

#endif // __TBA_STL_GWS_WND_H
