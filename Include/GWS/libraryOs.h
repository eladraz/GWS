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



#ifndef __TBA_STL_GWS_LIBRARYOS_H
#define __TBA_STL_GWS_LIBRARYOS_H

/*
 * libraryOs.h
 *
 * The operating system interface of the library mode, same pattern as
 * wndOs.h/displayOs.h: static functions implemented once per backend
 * (Source/GWS/UnixOS/x11_library.cpp for X11; the Windows and Cocoa backends get
 * a stub that throws GWS_ERROR_UNSUPPORTED until somebody needs them). Only
 * cGwsLibrary (and the classic application loop of the backend itself) call them.
 * The portable part (library.cpp) owns the event queue, the ids, the library
 * timers and the clock; these functions only talk to the window system.
 *
 * The backend reports native events by calling cGwsLibrary::postEvent() with
 * the translated record (the portable code adds the time stamp). They throw
 * cGwsException; errors are never silent.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/event.h"
#include "GWS/library.h"

/*
 * class cGwsLibraryOs
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cGwsLibraryOs
{
public:
    // Internal seam: the public members are called by library.cpp, by the
    // cApplication bridge and by the backend's free functions (x11_app.cpp); application
    // code must use cGwsLibrary.
    friend class cGwsLibrary;

    /*
     * Portable helpers implemented in Source/GWS/library.cpp (not per backend):
     *   queueNative  - append a backend event to the queue (no SYNTHETIC flag, no
     *                  time stamp; MOUSE_MOVE coalescing). The backend calls this.
     *   quitRequested- true once cGwsLibrary::requestQuit() was called.
     *   setApplicationMode - cApplication::initialize()/shutdown() mark the
     *                  connection as owned by the application (kept open by
     *                  cGwsLibrary::shutdown()); false closes it when the library is
     *                  not initialized.
     */
    static void queueNative(const cGwsEvent& event);
    static bool quitRequested();
    static void setApplicationMode(bool on);

    // The clock installed with cGwsLibrary::setClock() (NULL: the host clock). The image backend
    // installs its virtual clock in open() only when the program did not install one.
    static cGwsClock* getClock();

    /*
     * Clipboard. Portable helpers, implemented in Source/GWS/clipboard.cpp (the state of
     * the owned selections and of the replies lives there, for every backend):
     *   clipboardReply        - a backend's answer to a request: stored for takeClipboardReply and
     *                           announced with GWS_EVENT_CLIPBOARD_DATA (dropped when abandoned).
     *   clipboardLost         - another client took a selection this process owned: forget the data
     *                           and queue GWS_EVENT_CLIPBOARD_LOST.
     *   clipboardOwnedBytes   - the bytes this process serves for a target of an owned selection
     *                           (exact item or UTF8_STRING <-> STRING conversion); false if none.
     *   clipboardOwnedTargets - the targets of an owned selection, "TARGETS" included; empty if none.
     *   clipboardReset        - forget the owned selections and the replies (shutdown); calls
     *                           clipboardRequestReset for the replies.
     *   clipboardRequestReset - forget the replies and the abandoned requests (clipboardRequest.cpp).
     *   dropClipboardEvent    - remove the queued CLIPBOARD_DATA event of a request (library.cpp).
     */
    static void clipboardReply(const cGwsClipboardReply& reply);
    static void clipboardLost(GwsClipboardSelection selection);
    static bool clipboardOwnedBytes(GwsClipboardSelection selection, const cString& target,
                                    cArray<uint8>& bytes);
    static void clipboardOwnedTargets(GwsClipboardSelection selection, cArray<cString>& targets);
    static void clipboardReset();
    static void clipboardRequestReset();
    static void dropClipboardEvent(uint32 requestId);

    /*
     * Clipboard seam: the per backend part. clipboardOwn is called after the items of a
     * selection were stored (the backend claims the selection), clipboardRelease when the owner
     * gives it up. clipboardRequest asks the window system for a target; the answer arrives later
     * through clipboardReply (an asynchronous request, answered in a pump). Throws
     * GWS_ERROR_UNSUPPORTED on a backend without a clipboard.
     */
    static void clipboardOwn(GwsClipboardSelection selection);
    static void clipboardRelease(GwsClipboardSelection selection);
    static void clipboardRequest(uint32 requestId, GwsClipboardSelection selection, const cString& target);

    // Monotonic host clock in milliseconds (implemented once in library.cpp, the default
    // clock of cGwsLibrary::nowMs()).
    static uint64 hostNowMs();

    /*
     * Open the connection (X11: XOpenDisplay of 'displayName', "" = $DISPLAY;
     * the same cX11Display as the application mode uses, so a connection that is
     * already open is shared). Creates the wake up pipe, interns the atoms, installs
     * the X error handler. 'shared' is set to true if the connection was already
     * open (opened by a cApplication): shutdown() must then not close it. Throws
     * GWS_ERROR_DISPLAY.
     */
    static void open(const cString& displayName, bool& shared);

    // Close the wake up pipe and the surface table, and the connection only when
    // open() opened it itself (a connection that was already open stays open).
    static void close();

    /*
     * One step of the window system loop, shared by the library pump and the
     * classic application loop (x11RunLoop calls the same function):
     *   1. translate and dispatch all pending native events (surface events are
     *      reported with cGwsLibrary::postEvent, cWnd events call their callbacks);
     *   2. run the due cWnd timers (onTimer);
     *   3. paint the dirty cWnd windows;
     *   4. if nothing was handled and 'blockMs' > 0: flush and select() on the
     *      connection and the wake up pipe for at most 'blockMs' milliseconds
     *      (also never past the next cWnd timer), then do steps 1 to 3 once more.
     * 'blockMs' is already bounded by the library timers and the clock
     * (maxBlockMs) by the portable code; 0 means do not block.
     * Returns the number of native events + cWnd timers + wake ups handled.
     */
    static uint32 pump(uint32 blockMs);

    // true if the connection has unread events or a cWnd timer is due.
    static bool hasPending();

    // The connection descriptor and the wake up pipe read end, -1 when absent.
    static int getPollFd();
    static int getWakeupFd();

    /*
     * Write a byte to the wake up pipe (async-signal and thread safe); the pump
     * drains the pipe and posts GWS_EVENT_WAKEUP.
     */
    static void wakeUp();

    // The next due time of the cWnd timers in the library clock, false if none
    // runs (so the portable code can bound its own sleep; the clock used is
    // cGwsLibrary::nowMs()).
    static bool getNextTimerDue(uint64& dueMs);

    // Surfaces. 'surface' is the id allocated by the portable code, the backend
    // keeps its own table id -> native window, and tags every native event with it.
    static void createSurface(GwsSurfaceId surface, const cGwsSurfaceParams& params);
    static void destroySurface(GwsSurfaceId surface);
    static void showSurface(GwsSurfaceId surface, bool show);
    static void setSurfaceTitle(GwsSurfaceId surface, const cString& title);
    static void setSurfaceRect(GwsSurfaceId surface,
                               int32 x, int32 y, uint32 width, uint32 height);
    static void getSurfaceRect(GwsSurfaceId surface,
                               int32& x, int32& y, uint32& width, uint32& height);
    static void raiseSurface(GwsSurfaceId surface);
    static void lowerSurface(GwsSurfaceId surface);
    static void setSurfaceTransientFor(GwsSurfaceId surface, GwsSurfaceId owner);
    static void focusSurface(GwsSurfaceId surface);
    // Pointer (owner_events) and keyboard grab of 'surface'; false when the server refuses it.
    static bool grabInput(GwsSurfaceId surface);
    // Release the pointer and keyboard grab of this connection.
    static void ungrabInput();
    static uint64 getSurfaceNativeHandle(GwsSurfaceId surface);
    static void putSurfacePixels(GwsSurfaceId surface, const uint8* bits, uint32 bytesPerLine,
                                 int32 x, int32 y, uint32 width, uint32 height);
    static void setSurfaceSizeLimits(GwsSurfaceId surface,
                                     uint32 minWidth, uint32 minHeight,
                                     uint32 maxWidth, uint32 maxHeight);
    static void setSurfaceIcon(GwsSurfaceId surface, const uint32* argb,
                               uint32 width, uint32 height);

    // Cursors. 'cursor' handles are the backend's own ids; the portable code validates
    // them and tracks which are live. destroyCursor() also resets the surfaces that show the cursor.
    static GwsCursor createStandardCursor(GwsStandardCursor kind);
    static GwsCursor createCursorFromBits(const cGwsCursorBits& bits);
    static void destroyCursor(GwsCursor cursor);
    static void setSurfaceCursor(GwsSurfaceId surface, GwsCursor cursor);
    static GwsCursor getSurfaceCursor(GwsSurfaceId surface);

    // Screen and pointer.
    static void getScreenSize(uint32& width, uint32& height);
    static void queryPointer(int32& rootX, int32& rootY,
                             uint32& buttons, uint32& modifiers);
};

#endif // __TBA_STL_GWS_LIBRARYOS_H
