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



#ifndef __TBA_STL_GWS_LIBRARY_H
#define __TBA_STL_GWS_LIBRARY_H

/**
 * @file library.h
 * @brief Library-mode window system and event-loop API.
 * @details The application owns main() and its message loop, using cGwsLibrary
 * as a window-system service. It initializes the library, creates native
 * top-level surfaces and runs a pumpEvents()/waitEvent() loop; results arrive
 * as cGwsEvent records. A library-mode window server uses raw surfaces, raw
 * input and the library clock rather than cWnd, cSkin or cApplication to build
 * its windows.
 *
 * Classic mode remains unchanged: without an application-defined main(), GWS
 * supplies the entry point and event loop. cApplication::initialize() bridges
 * cApplication into library mode, and the modes may be mixed: cWnd windows and
 * surfaces share the connection, the pump dispatches cWnd callbacks and timers,
 * paints cWnd windows, and queues surface events.
 *
 * Everything runs on the thread that called init(), except wakeUp() and
 * requestQuit(), which may be called from any thread. Functions throw
 * cGwsException for documented error conditions except where a bool result is
 * documented.
 * @author Elad Raz
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "GWS/event.h"
#include "GWS/cursor.h"
#include "GWS/clipboard.h"
#include "GWS/skinPainter.h"

class cRasterSurface;

/*
 * The value of the timeout argument of the pump that means "no limit".
 */
#define GWS_WAIT_FOREVER  ((uint32)0xFFFFFFFFu)

/*
 * class cGwsClock
 *
 * The time source of the library. The default clock is the host monotonic
 * clock. The headless image backend and the tests install a virtual clock that
 * only advances when the test says so (deterministic goldens): then the pump
 * must not really sleep.
 */
class cGwsClock
{
public:
    // Virtual destructor.
    virtual ~cGwsClock() {}

    /*
     * Milliseconds since an arbitrary start; monotonic, never decreasing. Used
     * for the event time stamps, the library timers, the cWnd timers and the
     * timeouts of the pump.
     */
    virtual uint64 nowMs() = 0;

    /*
     * How long the pump may really block waiting for the window system when it
     * wants to wait 'wantedMs' milliseconds of this clock. The real clock returns
     * 'wantedMs'. A virtual clock returns 0 (the pump returns immediately and
     * the caller advances the clock) or advances itself and returns 0.
     */
    virtual uint32 maxBlockMs(uint32 wantedMs) { return wantedMs; }
};

/*
 * Flags of cGwsSurfaceParams::flags.
 */
enum GwsSurfaceFlag
{
    // The user can resize the surface (default). Without it the surface keeps
    // its creation size (min size = max size hints).
    GWS_SURFACE_RESIZABLE = 0x01,
    // Show the surface when it is created.
    GWS_SURFACE_VISIBLE   = 0x02,
    // No window manager decoration (no frame/caption). The program draws its own
    // caption (with no X window manager under the headless server the caption is
    // drawn by us anyway); this is the Motif "no decorations" hint.
    GWS_SURFACE_BORDERLESS = 0x04,
    // An override-redirect popup (menu, combobox list, tooltip): no window
    // manager decoration, no WM placement, not focused by the window manager.
    // Its position is the screen position given at creation or by setSurfaceRect().
    // Used with cGwsLibrary::grabInput() for a menu that owns the input.
    GWS_SURFACE_POPUP      = 0x08
};

/*
 * class cGwsSurfaceParams
 *
 * The creation parameters of a native top-level surface.
 */
class cGwsSurfaceParams
{
public:
    // Constructor: 0,0 position, 640x480, resizable, not visible, no title.
    cGwsSurfaceParams() :
        x(0), y(0), width(640), height(480),
        flags(GWS_SURFACE_RESIZABLE), transientFor(GWS_NO_SURFACE) {}

    // Initial position of the client area in root coordinates. A window manager
    // may move the window; the final place is reported by a MOVE event.
    int32 x;
    int32 y;
    // Initial client size in pixels (at least 1x1).
    uint32 width;
    uint32 height;
    // GwsSurfaceFlag bits.
    uint32 flags;
    // The title (the caption of the window manager). UTF-8 on the wire
    // (_NET_WM_NAME) and Latin-1 in WM_NAME.
    cString title;
    // If not GWS_NO_SURFACE: the surface is a transient (dialog) window of this
    // one: it stays above it and is minimized with it. Used for owned windows.
    GwsSurfaceId transientFor;
};

/*
 * The decorations around the client area of a surface (cGwsLibrary::getSurfaceFrameExtents), in pixels.
 */
struct cGwsFrameExtents
{
    cGwsFrameExtents() : left(0), right(0), top(0), bottom(0) {}
    uint32 left;
    uint32 right;
    uint32 top;
    uint32 bottom;
};

/*
 * A damaged rectangle of a surface's client area (client coordinates).
 */
struct cGwsDamageRect
{
    cGwsDamageRect() : x(0), y(0), width(0), height(0) {}
    int32 x;
    int32 y;
    int32 width;
    int32 height;
};

// The most damage rectangles a surface keeps: more are merged into their bounding box.
#define GWS_DAMAGE_MAX_RECTS  (8)

/**
 * @brief Static library-mode API for GWS window system services.
 * @details There is one library per process. The application owns its main
 * function and event loop, and uses the API to manage surfaces, events and
 * related services.
 *
 * Implemented in Source/GWS/library.cpp (portable: event queue, id table, library
 * timers, clock, mouse-move coalescing) on top of the per backend functions of
 * GWS/libraryOs.h.
 */
class cGwsLibrary
{
public:
    ////////////////////////////////////////////////////////////////////////
    // Life cycle

    /*
     * Open the window system connection.
     *
     * displayName - The display to open ("" = the default: $DISPLAY on X11).
     *
     * Throws GWS_ERROR_DISPLAY when there is no reachable window system and
     * GWS_ERROR_APPLICATION_INIT when the library is already initialized.
     * Does nothing but return true if a cApplication already opened the
     * connection of the same process (mixed mode; init() then does not close it
     * in shutdown()). Returns true on success.
     */
    static bool init(const cString& displayName = cString());

    /*
     * Destroy every surface that is still open (no events are generated), drop
     * the queue, the library timers and the injected clock, and close the
     * connection (unless init() joined the connection of a cApplication).
     * Safe to call twice and when not initialized.
     */
    static void shutdown();

    // true between a successful init() (or cApplication::initialize()) and shutdown().
    static bool isInitialized();

    ////////////////////////////////////////////////////////////////////////
    // The pump

    /*
     * Process the window system: translate every pending native event (surface
     * events are appended to the queue, cWnd events call their callbacks), fire
     * the due library timers (TIMER events) and cWnd timers (onTimer), paint the
     * dirty cWnd windows. If nothing at all happened and 'wait' is true, block
     * until a native event arrives, a timer is due, wakeUp() is called or
     * 'timeoutMs' (of the library clock) elapsed, then process once more.
     * Never blocks if 'wait' is false (poll). With a virtual clock it never
     * really blocks, see cGwsClock::maxBlockMs().
     *
     * wait      - true to block, false to poll.
     * timeoutMs - The longest wait in milliseconds, GWS_WAIT_FOREVER for no
     *             limit, 0 for the same as polling.
     *
     * Returns the number of activities handled (native events, fired timers,
     * wake ups); 0 means it timed out or had nothing to do. The result is the
     * count of work done, it says nothing about the queue: call getEvent().
     * Throws GWS_ERROR_NOT_INITIALIZED. Exceptions of cWnd callbacks are caught
     * and printed (as in the application loop), never propagate through the pump.
     */
    static uint32 pumpEvents(bool wait, uint32 timeoutMs = GWS_WAIT_FOREVER);

    /*
     * True if the next pumpEvents(false) would find work: the queue is not empty,
     * the window system has unread events, or a timer is due.
     */
    static bool hasPendingEvents();

    /*
     * Remove the oldest event from the queue. Returns false (and leaves 'event')
     * if the queue is empty. Does not touch the window system (see pollEvent).
     */
    static bool getEvent(cGwsEvent& event);

    /*
     * Look at the oldest event without removing it. Returns false if the queue
     * is empty.
     */
    static bool peekEvent(cGwsEvent& event);

    /*
     * pumpEvents(false) when the queue is empty, then getEvent(): the usual
     * "peek message" call. Returns false if there is no event.
     */
    static bool pollEvent(cGwsEvent& event);

    /*
     * Wait for an event, the usual "get message" call: returns the oldest queued
     * event, pumping (and blocking) until one is available or 'timeoutMs'
     * elapsed. Returns false on timeout. A GWS_EVENT_QUIT event is returned like
     * any other event, then the call keeps working.
     */
    static bool waitEvent(cGwsEvent& event, uint32 timeoutMs = GWS_WAIT_FOREVER);

    /*
     * Number of queued events.
     */
    static uint32 getQueuedCount();

    /*
     * Drop every queued event (the classic application loop does it after each
     * pump, since nobody reads them).
     */
    static void clearEvents();

    /*
     * Append an event to the queue as if the window system had produced it,
     * with GWS_EVENT_SYNTHETIC set in 'flags' and timeMs filled from the clock
     * when it is zero. For tests, the scripted input of the image backend
     * and for the program's own messages. The event is subject to the same
     * mouse-move coalescing as native events. The surface is not validated.
     */
    static void postEvent(const cGwsEvent& event);

    /*
     * Make a blocked pumpEvents()/waitEvent() return and queue a GWS_EVENT_WAKEUP
     * event (several wake ups before the next pump may collapse into one).
     * Thread safe: the only function (with requestQuit) that other threads may call.
     */
    static void wakeUp();

    /*
     * Queue a GWS_EVENT_QUIT event and wake the pump. Thread safe. In the classic
     * application mode the loop ends after the current iteration.
     */
    static void requestQuit();

    /*
     * The descriptor of the window system connection (the X11 socket), -1 if the
     * backend has none. An application that waits on other descriptors itself can
     * poll() it for readability and then call pumpEvents(false). Do not read or
     * close it.
     */
    static int getPollFd();

    /*
     * The read end of the wake up pipe, -1 if the backend has none. It becomes
     * readable when wakeUp()/requestQuit() was called and stays readable until the
     * next pumpEvents(), which drains it. For a poll() loop together with getPollFd().
     */
    static int getWakeupFd();

    ////////////////////////////////////////////////////////////////////////
    // Time

    /*
     * Install the time source. NULL (the default) restores the host monotonic
     * clock. The clock object is not owned and must outlive its use. May be called
     * before init(); shutdown() restores the default.
     */
    static void setClock(cGwsClock* clock);

    /*
     * The current time of the library clock in milliseconds.
     */
    static uint64 nowMs();

    /*
     * Start (or restart, with the new interval) a library timer: a TIMER event with
     * 'timerId' is queued every 'intervalMs' (>= 1) of the library clock, starting
     * one interval from now. A late timer queues one event, it does not catch up. The id space
     * is independent of the cWnd::setTimer ids and of any surface. Throws if
     * not initialized.
     */
    static void setTimer(uint32 timerId, uint32 intervalMs);

    /*
     * The time left until the next library timer is due, in milliseconds of the library clock (0 when
     * it is already due). Returns false when no library timer runs. An external poll loop blocks for at most
     * this long (and for its own timeout) and then calls pumpEvents(false): with the real clock this is the
     * host time to sleep; with the virtual clock it only says when the timer would fire.
     */
    static bool getNextTimerDelayMs(uint32& delayMs);

    /*
     * Stop a library timer (no effect if it does not run). Events of that timer
     * that are already in the queue are removed.
     */
    static void killTimer(uint32 timerId);

    ////////////////////////////////////////////////////////////////////////
    // Native top-level surfaces

    /*
     * Create a native top-level window with its own background-free client area
     * (the application paints it; this API only gives the window and its
     * events). The surface is shown only with GWS_SURFACE_VISIBLE or
     * showSurface(). EXPOSE events arrive after it is mapped.
     * Returns the new id (never 0). Throws GWS_ERROR_BAD_SURFACE for a size of
     * zero or a bad transientFor.
     */
    static GwsSurfaceId createSurface(const cGwsSurfaceParams& params);

    /*
     * Destroy a surface. The pending events of the surface are removed from the queue
     * and no event is generated for the destruction. Throws GWS_ERROR_BAD_SURFACE for an unknown id.
     */
    static void destroySurface(GwsSurfaceId surface);

    // true if 'surface' is a live surface.
    static bool isSurface(GwsSurfaceId surface);

    // Map (true) or unmap (false) the surface.
    static void showSurface(GwsSurfaceId surface, bool show);

    // Change the title.
    static void setSurfaceTitle(GwsSurfaceId surface, const cString& title);

    /*
     * Move and resize the client area (root coordinates). The change is applied
     * synchronously as far as the server allows; the MOVE/RESIZE events follow when
     * the server confirms.
     */
    static void setSurfaceRect(GwsSurfaceId surface,
                               int32 x, int32 y, uint32 width, uint32 height);

    /*
     * The current client rectangle in root coordinates as last confirmed by the
     * server (so right after setSurfaceRect() it may still be the old one until
     * the next pump).
     */
    static void getSurfaceRect(GwsSurfaceId surface,
                               int32& x, int32& y, uint32& width, uint32& height);

    // Raise the surface to the top of the stacking order.
    static void raiseSurface(GwsSurfaceId surface);

    // Lower the surface to the bottom of the stacking order.
    static void lowerSurface(GwsSurfaceId surface);

    /*
     * Make 'surface' a transient (owned) window of 'owner': the window manager
     * keeps it above its owner (XSetTransientForHint, WM_TRANSIENT_FOR). GWS_NO_SURFACE
     * removes the relation. Throws GWS_ERROR_BAD_SURFACE for an unknown surface or owner.
     */
    static void setSurfaceTransientFor(GwsSurfaceId surface, GwsSurfaceId owner);

    /*
     * Enable (true, the default) or disable (false) the input of a surface, as
     * EnableWindow() does for a window. While disabled, the pump drops its pointer
     * and key input (MOUSE_MOVE, BUTTON_DOWN/UP, WHEEL, KEY_DOWN/UP) before it is
     * queued; EXPOSE, RESIZE, MOVE, FOCUS, ENTER/LEAVE and CLOSE still arrive. Throws
     * GWS_ERROR_BAD_SURFACE for an unknown surface.
     */
    static void setSurfaceEnabled(GwsSurfaceId surface, bool enabled);
    static bool isSurfaceEnabled(GwsSurfaceId surface);

    /*
     * Grab the pointer and the keyboard for 'surface' (a menu that is open):
     * XGrabPointer and XGrabKeyboard with owner_events set, so a click outside the
     * surface is reported with the surface id and coordinates relative to it (negative
     * or beyond its size), and a click on another surface of this connection still goes
     * to that surface. The surface must be mapped (viewable). A grab replaces the grab
     * this library already holds. Returns false when the server refuses the grab (another
     * client holds it, or the surface is not viewable); nothing is held then.
     * Throws GWS_ERROR_BAD_SURFACE for an unknown surface.
     */
    static bool grabInput(GwsSurfaceId surface);

    // Release the grab of grabInput(). Safe when nothing is grabbed. Also released by
    // destroySurface() of the grabbing surface and by shutdown().
    static void releaseInput();

    // The surface that holds the grab of grabInput(), GWS_NO_SURFACE if none.
    static GwsSurfaceId getInputCapture();

    // Give the keyboard focus to the surface (a request, the window manager or
    // the missing one decides; FOCUS_IN tells).
    static void focusSurface(GwsSurfaceId surface);

    /*
     * Queue an EXPOSE event for a rectangle of the client area (clipped to it; a
     * rectangle with width or height <= 0 means the whole client area): the
     * "invalidate" of an application that paints on EXPOSE. Does not talk to the server.
     */
    static void invalidateSurface(GwsSurfaceId surface,
                                  int32 x, int32 y, int32 width, int32 height);

    /*
     * The raw event hook of the cWnd windows: when on, every X event of a
     * cWnd window is also translated into a cGwsEvent record and passed to
     * cWnd::onRawEvent() before its callback. Surfaces are not affected (they
     * always queue their records). Off by default.
     */
    static void setRawEvents(bool on);
    static bool getRawEvents();

    /*
     * The native handle of a surface, for diagnostics and for the image presentation: the X11 Window id
     * (as a number), 0 if the backend has none.
     */
    static uint64 getSurfaceNativeHandle(GwsSurfaceId surface);

    ////////////////////////////////////////////////////////////////////////
    // Image presentation and window hints

    /*
     * Copy a rectangle of 32 bpp BGRX pixels to the client area of a surface at
     * (x, y): the image-backed surfaces (cImageSurfaceWindow) present their dirty
     * rectangles this way. 'bits' is the first pixel of the source rectangle, 'bytesPerLine'
     * the distance between two rows (>= 4 * width); the byte order of a pixel is
     * B, G, R, unused (little endian 0x00RRGGBB). Only the rectangle is sent to the server
     * (XPutImage); nothing else of the window changes. Throws GWS_ERROR_BAD_SURFACE for an
     * unknown surface and GWS_ERROR_UNSUPPORTED when the display is not a 24 or 32 bit
     * little endian one. Flushes the connection.
     */
    static void putSurfacePixels(GwsSurfaceId surface, const uint8* bits, uint32 bytesPerLine,
                                 int32 x, int32 y, uint32 width, uint32 height);

    /*
     * Minimum and maximum client size of a surface (the WM_NORMAL_HINTS size limits).
     * A minimum of 0 means no lower limit, a maximum of 0 means no upper limit. The
     * window manager (if any) enforces them; the surface may still be resized by
     * setSurfaceRect().
     */
    static void setSurfaceSizeLimits(GwsSurfaceId surface,
                                     uint32 minWidth, uint32 minHeight,
                                     uint32 maxWidth, uint32 maxHeight);

    /*
     * The icon of a surface (_NET_WM_ICON): 'argb' holds width * height pixels
     * 0xAARRGGBB, top row first; each call replaces the previous icon. Requires
     * width >= 1 and height >= 1. Throws GWS_ERROR_BAD_SURFACE
     * for an unknown surface and GWS_ERROR_UNSUPPORTED on a backend without icons.
     */
    static void setSurfaceIcon(GwsSurfaceId surface, const uint32* argb,
                               uint32 width, uint32 height);

    ////////////////////////////////////////////////////////////////////////
    // Window geometry, hints and damage for an X server

    /*
     * The skin whose metrics give the frame of the surfaces (getSurfaceFrameExtents). Default GWS_SKIN_MOTIF.
     */
    static void setFrameSkin(eGwsSkinKind kind);
    static eGwsSkinKind getFrameSkin();

    /*
     * The decorations the skin puts around the client area of a surface: left, right and bottom are the
     * frame width (frameWidth for a GWS_SURFACE_RESIZABLE surface, dlgFrameWidth otherwise); top is the frame
     * width plus captionHeight. A transient surface (setSurfaceTransientFor) is a dialog: dlgFrameWidth on every
     * side and smallCaptionHeight on top. GWS_SURFACE_BORDERLESS and GWS_SURFACE_POPUP have no frame (all zero).
     * Throws GWS_ERROR_BAD_SURFACE. Computed from the skin metrics on every backend, so it is the frame a window server draws.
     */
    static void getSurfaceFrameExtents(GwsSurfaceId surface, cGwsFrameExtents& extents);

    // The size limits set by setSurfaceSizeLimits() (0 = no limit). Throws GWS_ERROR_BAD_SURFACE.
    static void getSurfaceSizeLimits(GwsSurfaceId surface,
                                     uint32& minWidth, uint32& minHeight,
                                     uint32& maxWidth, uint32& maxHeight);

    // The owner set by createSurface() or setSurfaceTransientFor() (GWS_NO_SURFACE: none). Throws GWS_ERROR_BAD_SURFACE.
    static GwsSurfaceId getSurfaceTransientFor(GwsSurfaceId surface);

    /*
     * Accumulate a damaged rectangle of the client area. Empty rectangles are ignored. A rectangle that
     * touches or overlaps a kept one is merged into the bounding box of both, and at most GWS_DAMAGE_MAX_RECTS
     * rectangles are kept (more are merged into one). Nothing is sent to the server: presentSurfaceDamage() does it.
     * Throws GWS_ERROR_BAD_SURFACE.
     */
    static void addSurfaceDamage(GwsSurfaceId surface, int32 x, int32 y, int32 width, int32 height);

    // The accumulated rectangles of a surface, in the order they were kept. Throws GWS_ERROR_BAD_SURFACE.
    static void getSurfaceDamage(GwsSurfaceId surface, cArray<cGwsDamageRect>& rects);

    // Forget the accumulated rectangles without presenting them. Throws GWS_ERROR_BAD_SURFACE.
    static void clearSurfaceDamage(GwsSurfaceId surface);

    /*
     * Present the accumulated rectangles and clear them. 'bits' is the client raster of the surface
     * (32 bpp BGRX, row 0 is the top of the client area, 'bytesPerLine' the row stride); each rectangle is
     * copied with putSurfacePixels() (only that rectangle reaches the server or the image surface). Rectangles
     * that leave the client area on the left or top are clipped to it. Returns the number of rectangles presented.
     * A NULL 'bits' presents nothing and keeps the damage. Throws GWS_ERROR_BAD_SURFACE.
     */
    static uint32 presentSurfaceDamage(GwsSurfaceId surface, const uint8* bits, uint32 bytesPerLine);

    /*
     * The composed pixels of one surface (image backend only; the native backend throws GWS_ERROR_UNSUPPORTED).
     * 'out' becomes a new owned 32 bpp BGRX raster. With clientAreaOnly the client area alone (the size of the
     * surface's client). Otherwise the frame of the surface (getSurfaceFrameExtents) is added around it; the image
     * backend paints no decorations, so the frame area holds the desktop color. Only this surface is composed:
     * windows above it do not show. Throws GWS_ERROR_BAD_SURFACE.
     */
    static void snapshotSurface(GwsSurfaceId surface, cRasterSurface& out, bool clientAreaOnly);

    ////////////////////////////////////////////////////////////////////////
    // Screen and pointer

    /*
     * The size of the (root) screen in pixels.
     */
    static void getScreenSize(uint32& width, uint32& height);

    /*
     * Ask the window system for the pointer: root coordinates, the GwsMouseButton bits that are down and
     * the GwsModifier bits (for GetCursorPos/GetAsyncKeyState/GetKeyState).
     */
    static void queryPointer(int32& rootX, int32& rootY,
                             uint32& buttons, uint32& modifiers);

    ////////////////////////////////////////////////////////////////////////
    // Cursors (see GWS/cursor.h)

    /*
     * A standard cursor (GwsStandardCursor). GWS_CURSOR_HIDDEN is invisible. Throws GWS_ERROR_UNSUPPORTED
     * for a kind the backend does not know. The cursor lives until destroyCursor() or shutdown().
     */
    static GwsCursor createStandardCursor(GwsStandardCursor kind);

    /*
     * A custom cursor from a Win32 style AND/XOR pair (same size, see cGwsCursorBits::fromImage for the
     * pixel rules) and a hotspot inside the image. Throws GWS_ERROR_BAD_CURSOR for a bad pair and
     * GWS_ERROR_UNSUPPORTED when the image is larger than the server's largest cursor.
     */
    static GwsCursor createCursorFromImage(const cRasterSurface& andMask, const cRasterSurface& xorImage,
                                           uint32 hotX, uint32 hotY);

    /*
     * An ARGB cursor: width x height pixels 0xAARRGGBB, top row first, and a hotspot inside the image.
     * Only the image backend has ARGB cursors: on the native backend this throws GWS_ERROR_UNSUPPORTED (no
     * fallback is drawn). Throws GWS_ERROR_BAD_CURSOR for a zero size, a NULL pixmap or a hotspot outside it.
     * The cursor is set on a surface with setSurfaceCursor() like any other.
     */
    static GwsCursor createCursorFromArgb(uint32 width, uint32 height, const uint32* argb,
                                          uint32 hotX, uint32 hotY);

    // Free a cursor. A surface that shows it returns to its default cursor. Throws GWS_ERROR_BAD_CURSOR.
    static void destroyCursor(GwsCursor cursor);

    /*
     * The cursor a surface shows while the pointer is over its client area; GWS_NO_CURSOR selects the
     * default. Throws GWS_ERROR_BAD_SURFACE or GWS_ERROR_BAD_CURSOR.
     */
    static void setSurfaceCursor(GwsSurfaceId surface, GwsCursor cursor);

    // The cursor set on a surface (GWS_NO_CURSOR: the default). Throws GWS_ERROR_BAD_SURFACE.
    static GwsCursor getSurfaceCursor(GwsSurfaceId surface);

    ////////////////////////////////////////////////////////////////////////
    // Clipboard and primary selection (see GWS/clipboard.h)

    /**
     * @brief Own a selection and offer the supplied target data.
     * @details The library copies items and serves them until another client
     * takes the selection (reported by GWS_EVENT_CLIPBOARD_LOST) or
     * releaseClipboard() is called. UTF8_STRING and STRING text targets are
     * converted on demand. X11 supports these selections; the image backend
     * keeps them in process. Native Windows and macOS backends do not implement
     * this selection API; their text convenience calls use the native clipboard.
     * @param selection Selection to own.
     * @param items Data items, one per offered target name.
     * @throws cGwsException If GWS is not initialized or the backend or selection is unsupported.
     */
    static void setClipboardData(GwsClipboardSelection selection, const cArray<cGwsClipboardItem>& items);

    /**
     * @brief Release a selection owned by this process.
     * @details Has no effect when this process does not own the selection.
     * Native Windows and macOS backends do not implement this selection API.
     * @param selection Selection to release.
     * @throws cGwsException If GWS is not initialized or the backend or selection is unsupported.
     */
    static void releaseClipboard(GwsClipboardSelection selection);

    /**
     * @brief Check the last known selection owner without querying the server.
     * @param selection Selection to check.
     * @return True if GWS records ownership. Pump events to process pending losses.
     * @throws cGwsException If GWS is not initialized or the selection is invalid.
     */
    static bool ownsClipboard(GwsClipboardSelection selection);

    /**
     * @brief Request the target names offered by a selection asynchronously.
     * @details A pump (pumpEvents() or waitEvent()) processes the request and
     * queues a GWS_EVENT_CLIPBOARD_DATA event with the returned id. Retrieve the
     * reply with takeClipboardReply(); its targets member contains the names.
     * Native Windows and macOS backends do not implement this selection API.
     * @param selection Selection to query.
     * @return Identifier used to match the later event and reply.
     * @throws cGwsException If GWS is not initialized or the backend or selection is unsupported.
     */
    static uint32 requestClipboardTargets(GwsClipboardSelection selection);

    /**
     * @brief Request data for one target asynchronously.
     * @details A pump (pumpEvents() or waitEvent()) processes the request and
     * queues a GWS_EVENT_CLIPBOARD_DATA event with the returned id. Retrieve the
     * reply with takeClipboardReply(); its bytes member contains the data.
     * Native Windows and macOS backends do not implement this selection API.
     * @param selection Selection to query.
     * @param target Requested target name, such as GWS_CLIPBOARD_UTF8.
     * @return Identifier used to match the later event and reply.
     * @throws cGwsException If GWS is not initialized or the backend or selection is unsupported.
     */
    static uint32 requestClipboardData(GwsClipboardSelection selection, const cString& target);

    /**
     * @brief Remove a completed reply and its data event from the library.
     * @param requestId Identifier returned by a clipboard request.
     * @param reply Receives the completed reply when available.
     * @return True if the reply was found and copied; false if it has not
     * arrived or was already taken.
     * @throws cGwsException If GWS is not initialized.
     */
    static bool takeClipboardReply(uint32 requestId, cGwsClipboardReply& reply);

    /**
     * @brief Pump the library until a request reply arrives or the timeout expires.
     * @details Other events remain in the event queue. If this call times out,
     * a later reply for requestId is dropped. A true return means a reply
     * arrived; inspect reply.ok to determine whether the backend fulfilled it.
     * @param requestId Identifier returned by a clipboard request.
     * @param reply Receives the reply when one arrives.
     * @param timeoutMs Timeout in library-clock milliseconds; GWS_WAIT_FOREVER
     * waits without a time limit.
     * @return True if a reply arrived before timeoutMs elapsed; otherwise false.
     * @throws cGwsException If GWS is not initialized.
     */
    static bool waitClipboardReply(uint32 requestId, cGwsClipboardReply& reply, uint32 timeoutMs);

    /**
     * @brief Request a selection's targets and wait for the reply.
     * @param selection Selection to query.
     * @param reply Receives the reply if it arrives; inspect reply.ok for request success.
     * @param timeoutMs Timeout in library-clock milliseconds; GWS_WAIT_FOREVER
     * waits without a time limit.
     * @return True if a reply arrived before timeoutMs elapsed; otherwise false.
     * @throws cGwsException If GWS is not initialized or the backend or selection is unsupported.
     */
    static bool getClipboardTargets(GwsClipboardSelection selection, cGwsClipboardReply& reply,
                                    uint32 timeoutMs);

    /**
     * @brief Request data for one target and wait for the reply.
     * @param selection Selection to query.
     * @param target Requested target name, such as GWS_CLIPBOARD_UTF8.
     * @param reply Receives the reply if it arrives; inspect reply.ok for request success.
     * @param timeoutMs Timeout in library-clock milliseconds; GWS_WAIT_FOREVER
     * waits without a time limit.
     * @return True if a reply arrived before timeoutMs elapsed; otherwise false.
     * @throws cGwsException If GWS is not initialized or the backend or selection is unsupported.
     */
    static bool getClipboardData(GwsClipboardSelection selection, const cString& target,
                                 cGwsClipboardReply& reply, uint32 timeoutMs);

    /**
     * @brief Copy UTF-8 text to the CLIPBOARD selection or native system clipboard.
     * @details Windows and macOS use xStl's native clipboard. Windows expands
     *    bare LF to CRLF. On X11, initialize GWS first and continue pumping
     *    events to serve other clients while this process owns the selection.
     * @param bytes UTF-8 without NULs, up to 16 MiB after newline conversion.
     *    GWS does not retain a reference to the array.
     * @return True if the write succeeded or GWS acquired the X11 selection.
     */
    static bool setClipboardText(const cArray<uint8>& bytes);

    /**
     * @brief Read UTF-8 text from the CLIPBOARD selection or native system clipboard.
     * @details Windows and macOS use xStl's native clipboard. On X11 initialize
     *    GWS first. Waiting for the owner can dispatch callbacks. Each of the
     *    three target attempts has a ten-second timeout. Text is limited to 16 MiB.
     * @param bytes Receives the UTF-8 text bytes; empty on failure.
     * @return True if readable text was obtained; otherwise false.
     */
    static bool getClipboardText(cArray<uint8>& bytes);

private:
    // Static class only.
    cGwsLibrary();
};

#endif // __TBA_STL_GWS_LIBRARY_H
