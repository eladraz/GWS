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

/*
 * library.cpp
 *
 * The portable part of the GWS library mode: the event queue, the
 * surface ids, the library timers, the clock and the mouse-move coalescing.
 * The window system itself is behind cGwsLibraryOs (libraryOs.h).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/except/exception.h"
#include "xStl/except/trace.h"
#include "xStl/os/os.h"
#include "GWS/gwsdef.h"
#include "GWS/exception.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/skinPainter.h"
#include "GWS/imageBackend.h"

/////////////////////////////////////////////////////////////////////////////
// State. Allocated on first use and never freed (like the backend registries),
// so no static destructor runs while a late event is still being posted.

// A library timer (cGwsLibrary::setTimer)
struct cGwsLibraryTimer
{
    uint32 m_id;
    uint32 m_interval;
    uint64 m_due;
};

static bool                          g_initialized = false;
static bool                          g_applicationMode = false;
// Written by requestQuit() from any thread
static volatile bool                 g_quitRequested = false;
static bool                          g_quitQueued = false;
static uint32                        g_nextSurfaceId = 1;
static bool                          g_rawEvents = false;
static cGwsClock*                    g_clock = NULL;

static cArray<cGwsEvent>*            g_queue = NULL;
// Index of the oldest unread event (events before it are consumed)
static uint32                        g_queueHead = 0;
static cArray<cGwsLibraryTimer>*     g_timers = NULL;
static cArray<GwsSurfaceId>*         g_surfaces = NULL;
// The surfaces whose input is disabled (cGwsLibrary::setSurfaceEnabled(false))
static cArray<GwsSurfaceId>*         g_disabled = NULL;
// The surface that holds the pointer and keyboard grab (GWS_NO_SURFACE if none)
static GwsSurfaceId                  g_inputCapture = GWS_NO_SURFACE;

static cArray<cGwsEvent>& queueArray()
{
    if (g_queue == NULL)
        g_queue = new cArray<cGwsEvent>();
    return *g_queue;
}

static cArray<cGwsLibraryTimer>& timerArray()
{
    if (g_timers == NULL)
        g_timers = new cArray<cGwsLibraryTimer>();
    return *g_timers;
}

static cArray<GwsSurfaceId>& surfaceArray()
{
    if (g_surfaces == NULL)
        g_surfaces = new cArray<GwsSurfaceId>();
    return *g_surfaces;
}

// The live cursor handles, created by cGwsLibrary and freed by destroyCursor() or shutdown()
static cArray<GwsCursor>*            g_cursors = NULL;

static cArray<GwsCursor>& cursorArray()
{
    if (g_cursors == NULL)
        g_cursors = new cArray<GwsCursor>();
    return *g_cursors;
}

static bool isLiveCursor(GwsCursor cursor)
{
    if ((g_cursors == NULL) || (cursor == GWS_NO_CURSOR))
        return false;
    for (uint32 i = 0; i < g_cursors->getSize(); i++)
    {
        if ((*g_cursors)[i] == cursor)
            return true;
    }
    return false;
}

static cArray<GwsSurfaceId>& disabledArray()
{
    if (g_disabled == NULL)
        g_disabled = new cArray<GwsSurfaceId>();
    return *g_disabled;
}

/* Remove 'surface' from a list of ids (no effect when absent) */
static void removeId(cArray<GwsSurfaceId>& ids, GwsSurfaceId surface)
{
    for (uint32 i = 0; i < ids.getSize(); i++)
    {
        if (ids[i] == surface)
        {
            ids[i] = ids[ids.getSize() - 1];
            ids.changeSize(ids.getSize() - 1);
            return;
        }
    }
}

static bool isDisabledSurface(GwsSurfaceId surface)
{
    if (g_disabled == NULL)
        return false;
    for (uint32 i = 0; i < g_disabled->getSize(); i++)
    {
        if ((*g_disabled)[i] == surface)
            return true;
    }
    return false;
}

/* The pointer and keyboard input records, which a disabled surface does not get */
static bool isInputRecord(uint32 type)
{
    switch (type)
    {
    case GWS_EVENT_MOUSE_MOVE:
    case GWS_EVENT_BUTTON_DOWN:
    case GWS_EVENT_BUTTON_UP:
    case GWS_EVENT_WHEEL:
    case GWS_EVENT_KEY_DOWN:
    case GWS_EVENT_KEY_UP:
        return true;
    default:
        return false;
    }
}

/* The monotonic host clock in milliseconds: the default clock of the library, the same on every backend */
uint64 cGwsLibraryOs::hostNowMs()
{
    return cOS::getMonotonicNanoseconds() / 1000000;
}

/* The time of the library clock */
static uint64 libraryNowMs()
{
    if (g_clock != NULL)
        return g_clock->nowMs();
    return cGwsLibraryOs::hostNowMs();
}

/* Throws GWS_ERROR_NOT_INITIALIZED unless the library is initialized */
static void requireInitialized()
{
    if (!g_initialized)
        XSTL_THROW(cGwsException, GWS_ERROR_NOT_INITIALIZED);
}

static bool isLiveSurface(GwsSurfaceId surface)
{
    if (!g_initialized || (surface == GWS_NO_SURFACE))
        return false;
    if (g_surfaces == NULL)
        return false;
    for (uint32 i = 0; i < g_surfaces->getSize(); i++)
    {
        if ((*g_surfaces)[i] == surface)
            return true;
    }
    return false;
}

/* Throws GWS_ERROR_BAD_SURFACE unless 'surface' is live */
static void requireSurface(GwsSurfaceId surface)
{
    requireInitialized();
    if (!isLiveSurface(surface))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
}

/////////////////////////////////////////////////////////////////////////////
// The per surface record of the portable state: the creation flags, the owner, the size
// hints and the damage. Created with the surface, freed with it and by shutdown().

struct cGwsSurfaceInfo
{
    cGwsSurfaceInfo() : id(GWS_NO_SURFACE), flags(0), transientFor(GWS_NO_SURFACE),
                        minWidth(0), minHeight(0), maxWidth(0), maxHeight(0) {}

    GwsSurfaceId id;
    uint32 flags;
    GwsSurfaceId transientFor;
    uint32 minWidth;
    uint32 minHeight;
    uint32 maxWidth;
    uint32 maxHeight;
    cArray<cGwsDamageRect> damage;
};

static cArray<cGwsSurfaceInfo*>*     g_surfaceInfo = NULL;

static cArray<cGwsSurfaceInfo*>& surfaceInfoArray()
{
    if (g_surfaceInfo == NULL)
        g_surfaceInfo = new cArray<cGwsSurfaceInfo*>();
    return *g_surfaceInfo;
}

static cGwsSurfaceInfo* findSurfaceInfo(GwsSurfaceId surface)
{
    if (g_surfaceInfo == NULL)
        return NULL;
    for (uint32 i = 0; i < g_surfaceInfo->getSize(); i++)
    {
        if ((*g_surfaceInfo)[i]->id == surface)
            return (*g_surfaceInfo)[i];
    }
    return NULL;
}

// The record of a live surface (requireSurface must have passed)
static cGwsSurfaceInfo& requireSurfaceInfo(GwsSurfaceId surface)
{
    cGwsSurfaceInfo* info = findSurfaceInfo(surface);
    if (info == NULL)
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    return *info;
}

static void freeSurfaceInfo(GwsSurfaceId surface)
{
    if (g_surfaceInfo == NULL)
        return;
    cArray<cGwsSurfaceInfo*>& infos = *g_surfaceInfo;
    for (uint32 i = 0; i < infos.getSize(); i++)
    {
        if (infos[i]->id == surface)
        {
            delete infos[i];
            infos[i] = infos[infos.getSize() - 1];
            infos.changeSize(infos.getSize() - 1);
            return;
        }
    }
}

static void freeAllSurfaceInfo()
{
    if (g_surfaceInfo == NULL)
        return;
    for (uint32 i = 0; i < g_surfaceInfo->getSize(); i++)
        delete (*g_surfaceInfo)[i];
    g_surfaceInfo->changeSize(0);
}

// true when the rectangles touch or overlap (a shared edge counts)
static bool damageTouches(const cGwsDamageRect& a, const cGwsDamageRect& b)
{
    return (a.x <= b.x + b.width) && (b.x <= a.x + a.width) &&
           (a.y <= b.y + b.height) && (b.y <= a.y + a.height);
}

static cGwsDamageRect damageUnion(const cGwsDamageRect& a, const cGwsDamageRect& b)
{
    cGwsDamageRect r;
    int32 left = (a.x < b.x) ? a.x : b.x;
    int32 top = (a.y < b.y) ? a.y : b.y;
    int32 right = ((a.x + a.width) > (b.x + b.width)) ? (a.x + a.width) : (b.x + b.width);
    int32 bottom = ((a.y + a.height) > (b.y + b.height)) ? (a.y + a.height) : (b.y + b.height);
    r.x = left;
    r.y = top;
    r.width = right - left;
    r.height = bottom - top;
    return r;
}

// Add 'rect' to the kept list: merge with every touching rectangle (repeatedly, the union may touch others)
static void damageAdd(cArray<cGwsDamageRect>& list, cGwsDamageRect rect)
{
    if ((rect.width <= 0) || (rect.height <= 0))
        return;
    bool merged = true;
    while (merged)
    {
        merged = false;
        for (uint32 i = 0; i < list.getSize(); i++)
        {
            if (damageTouches(list[i], rect))
            {
                rect = damageUnion(list[i], rect);
                list.remove(i);
                merged = true;
                break;
            }
        }
    }
    list.append(rect);
    if (list.getSize() > GWS_DAMAGE_MAX_RECTS)
    {
        cGwsDamageRect all = list[0];
        for (uint32 i = 1; i < list.getSize(); i++)
            all = damageUnion(all, list[i]);
        list.changeSize(1);
        list[0] = all;
    }
}

static uint32 queuedCount()
{
    if (g_queue == NULL)
        return 0;
    return g_queue->getSize() - g_queueHead;
}

/* Remove the oldest event; false when the queue is empty */
static bool popEvent(cGwsEvent& event)
{
    cArray<cGwsEvent>& queue = queueArray();
    if (g_queueHead >= queue.getSize())
        return false;

    event = queue[g_queueHead];
    g_queueHead++;
    if (g_queueHead >= queue.getSize())
    {
        queue.changeSize(0);
        g_queueHead = 0;
    }
    return true;
}

/*
 * Remove the queued events of a surface (byTimer false) or of a library timer
 * (byTimer true), keeping the order of the others.
 */
static void dropQueued(bool byTimer, GwsSurfaceId surface, uint32 timerId)
{
    if (g_queue == NULL)
        return;

    cArray<cGwsEvent>& queue = *g_queue;
    uint32 out = g_queueHead;
    for (uint32 in = g_queueHead; in < queue.getSize(); in++)
    {
        const cGwsEvent& event = queue[in];
        bool drop = byTimer ?
            ((event.type == GWS_EVENT_TIMER) && (event.timerId == timerId)) :
            ((event.surface != GWS_NO_SURFACE) && (event.surface == surface));
        if (!drop)
        {
            if (out != in)
                queue[out] = queue[in];
            out++;
        }
    }

    if (out == g_queueHead)
    {
        queue.changeSize(0);
        g_queueHead = 0;
    }
    else
    {
        queue.changeSize(out);
    }
}

/* The index of the timer, or -1 */
static int findTimer(uint32 timerId)
{
    if (g_timers == NULL)
        return -1;
    for (uint32 i = 0; i < g_timers->getSize(); i++)
    {
        if ((*g_timers)[i].m_id == timerId)
            return (int)i;
    }
    return -1;
}

/*
 * Queue a TIMER event for every timer that is due, the earliest first. A late
 * timer queues one event and its next tick is one interval from now (no catch
 * up). Returns the number of events queued.
 */
static uint32 fireTimers()
{
    if (g_timers == NULL)
        return 0;

    uint64 now = libraryNowMs();
    uint32 count = 0;
    for (;;)
    {
        cArray<cGwsLibraryTimer>& timers = *g_timers;
        int best = -1;
        for (uint32 i = 0; i < timers.getSize(); i++)
        {
            if ((timers[i].m_due <= now) &&
                ((best < 0) || (timers[i].m_due < timers[best].m_due)))
            {
                best = (int)i;
            }
        }
        if (best < 0)
            break;

        cGwsLibraryTimer& timer = timers[best];
        cGwsEvent event;
        event.clear();
        event.type = GWS_EVENT_TIMER;
        event.timerId = timer.m_id;
        event.timeMs = now;
        timer.m_due = now + timer.m_interval;
        cGwsLibraryOs::queueNative(event);
        count++;
    }
    return count;
}

/* The next due time of the library timers */
static bool nextTimerDue(uint64& due)
{
    if (g_timers == NULL)
        return false;
    bool any = false;
    for (uint32 i = 0; i < g_timers->getSize(); i++)
    {
        if (!any || ((*g_timers)[i].m_due < due))
            due = (*g_timers)[i].m_due;
        any = true;
    }
    return any;
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibraryOs portable helpers

void cGwsLibraryOs::queueNative(const cGwsEvent& event)
{
    // The input of a disabled surface is dropped here (the pump and postEvent use this path)
    if ((event.surface != GWS_NO_SURFACE) && isInputRecord(event.type) &&
        isDisabledSurface(event.surface))
    {
        return;
    }

    cArray<cGwsEvent>& queue = queueArray();

    // A mouse move directly behind another move of the same surface replaces it
    if ((event.type == GWS_EVENT_MOUSE_MOVE) && (queuedCount() > 0))
    {
        cGwsEvent& last = queue[queue.getSize() - 1];
        if ((last.type == GWS_EVENT_MOUSE_MOVE) && (last.surface == event.surface))
        {
            last = event;
            return;
        }
    }
    queue.append(event);
}

bool cGwsLibraryOs::quitRequested()
{
    return g_quitRequested;
}

cGwsClock* cGwsLibraryOs::getClock()
{
    return g_clock;
}

void cGwsLibraryOs::setApplicationMode(bool on)
{
    g_applicationMode = on;
    // The application gives the library back: release what the backend holds
    // unless the library is still initialized. The backend closes the
    // connection only when the library itself opened it (not when a cDisplay or
    // a cWnd did): that one may still be in use.
    if (!on && !g_initialized)
        cGwsLibraryOs::close();
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibrary: life cycle

bool cGwsLibrary::init(const cString& displayName)
{
    if (g_initialized)
    {
        // The cApplication of library mode already owns the library
        if (g_applicationMode)
            return true;
        XSTL_THROW(cGwsException, GWS_ERROR_APPLICATION_INIT);
    }

    bool shared = false;
    cGwsLibraryOs::open(displayName, shared);
    g_initialized = true;
    g_nextSurfaceId = 1;
    g_quitRequested = false;
    g_quitQueued = false;
    return true;
}

/*
 * Remove the queued CLIPBOARD_DATA events of a request, keeping the order of the others.
 */
void cGwsLibraryOs::dropClipboardEvent(uint32 requestId)
{
    if (g_queue == NULL)
        return;

    cArray<cGwsEvent>& queue = *g_queue;
    uint32 out = g_queueHead;
    for (uint32 in = g_queueHead; in < queue.getSize(); in++)
    {
        const cGwsEvent& event = queue[in];
        bool drop = (event.type == GWS_EVENT_CLIPBOARD_DATA) && (event.requestId == requestId);
        if (!drop)
        {
            if (out != in)
                queue[out] = queue[in];
            out++;
        }
    }

    if (out == g_queueHead)
    {
        queue.changeSize(0);
        g_queueHead = 0;
    }
    else
    {
        queue.changeSize(out);
    }
}

bool cGwsLibrary::getNextTimerDelayMs(uint32& delayMs)
{
    requireInitialized();
    uint64 due = 0;
    if (!nextTimerDue(due))
        return false;
    uint64 now = libraryNowMs();
    uint64 delay = (due > now) ? (due - now) : 0;
    delayMs = (delay > GWS_WAIT_FOREVER) ? (uint32)GWS_WAIT_FOREVER : (uint32)delay;
    return true;
}

void cGwsLibrary::snapshotSurface(GwsSurfaceId surface, cRasterSurface& out, bool clientAreaOnly)
{
    if (!cGwsImageBackend::isActive())
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
    cGwsImageBackend::snapshotSurface(surface, out, clientAreaOnly);
}

void cGwsLibrary::shutdown()
{
    if (g_initialized)
    {
        // The grab is released first, while its window still exists
        if (g_inputCapture != GWS_NO_SURFACE)
        {
            g_inputCapture = GWS_NO_SURFACE;
            XSTL_TRY
            {
                cGwsLibraryOs::ungrabInput();
            }
            XSTL_CATCH_ALL
            {
                TRACE(GWS_TRACE_LEVEL, XSTL_STRING("cGwsLibrary::shutdown: ungrabInput failed"));
            }
        }
        // Surfaces are destroyed silently: no event for the destruction
        cArray<GwsSurfaceId>& surfaces = surfaceArray();
        for (uint32 i = 0; i < surfaces.getSize(); i++)
        {
            XSTL_TRY
            {
                cGwsLibraryOs::destroySurface(surfaces[i]);
            }
            XSTL_CATCH_ALL
            {
                TRACE(GWS_TRACE_LEVEL, XSTL_STRING("cGwsLibrary::shutdown: destroySurface failed"));
            }
        }
        surfaces.changeSize(0);
        freeAllSurfaceInfo();
        if (g_disabled != NULL)
            g_disabled->changeSize(0);
        timerArray().changeSize(0);
        queueArray().changeSize(0);
        g_queueHead = 0;
        // Cursors are freed while the connection is still open (a surface reset to its default cursor)
        if (g_cursors != NULL)
        {
            for (uint32 i = 0; i < g_cursors->getSize(); i++)
            {
                XSTL_TRY
                {
                    cGwsLibraryOs::destroyCursor((*g_cursors)[i]);
                }
                XSTL_CATCH_ALL
                {
                    TRACE(GWS_TRACE_LEVEL, XSTL_STRING("cGwsLibrary::shutdown: destroyCursor failed"));
                }
            }
            g_cursors->changeSize(0);
        }

        // The owned selections and the replies of the clipboard are forgotten
        cGwsLibraryOs::clipboardReset();

        g_initialized = false;
        // The backend state of a cApplication stays until cApplication::shutdown()
        if (!g_applicationMode)
            cGwsLibraryOs::close();
    }

    g_clock = NULL;
    g_quitRequested = false;
    g_quitQueued = false;
}

bool cGwsLibrary::isInitialized()
{
    return g_initialized;
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibrary: the pump

uint32 cGwsLibrary::pumpEvents(bool wait, uint32 timeoutMs)
{
    requireInitialized();
    uint32 count = fireTimers();

    // How long the window system may block: the caller's timeout, bounded by
    // the next library timer, converted by the clock
    uint32 blockMs = 0;
    if (wait && (queuedCount() == 0))
    {
        uint64 now = libraryNowMs();
        bool bounded = (timeoutMs != GWS_WAIT_FOREVER);
        uint64 wanted = timeoutMs;
        uint64 due = 0;
        if (nextTimerDue(due))
        {
            uint64 untilTimer = (due > now) ? (due - now) : 0;
            if (!bounded || (untilTimer < wanted))
            {
                wanted = untilTimer;
                bounded = true;
            }
        }
        uint32 wantedMs = bounded ? (uint32)wanted : GWS_WAIT_FOREVER;
        blockMs = (g_clock != NULL) ? g_clock->maxBlockMs(wantedMs) : wantedMs;
    }

    count += cGwsLibraryOs::pump(blockMs);

    if (g_quitRequested && !g_quitQueued)
    {
        g_quitQueued = true;
        cGwsEvent event;
        event.clear();
        event.type = GWS_EVENT_QUIT;
        event.timeMs = libraryNowMs();
        cGwsLibraryOs::queueNative(event);
        count++;
    }

    count += fireTimers();
    return count;
}

bool cGwsLibrary::hasPendingEvents()
{
    if (queuedCount() > 0)
        return true;
    if (!g_initialized)
        return false;
    if (cGwsLibraryOs::hasPending())
        return true;
    uint64 due = 0;
    return nextTimerDue(due) && (due <= libraryNowMs());
}

bool cGwsLibrary::getEvent(cGwsEvent& event)
{
    return popEvent(event);
}

bool cGwsLibrary::peekEvent(cGwsEvent& event)
{
    if (queuedCount() == 0)
        return false;
    event = queueArray()[g_queueHead];
    return true;
}

bool cGwsLibrary::pollEvent(cGwsEvent& event)
{
    if (queuedCount() == 0)
        pumpEvents(false);
    return popEvent(event);
}

bool cGwsLibrary::waitEvent(cGwsEvent& event, uint32 timeoutMs)
{
    requireInitialized();
    bool bounded = (timeoutMs != GWS_WAIT_FOREVER);
    uint64 deadline = libraryNowMs() + timeoutMs;
    for (;;)
    {
        uint32 remaining = GWS_WAIT_FOREVER;
        if (bounded)
        {
            uint64 now = libraryNowMs();
            remaining = (now < deadline) ? (uint32)(deadline - now) : 0;
        }
        pumpEvents(true, remaining);

        if (popEvent(event))
            return true;
        if (bounded && (libraryNowMs() >= deadline))
            return false;
    }
}

uint32 cGwsLibrary::getQueuedCount()
{
    return queuedCount();
}

void cGwsLibrary::clearEvents()
{
    if (g_queue != NULL)
        g_queue->changeSize(0);
    g_queueHead = 0;
}

void cGwsLibrary::postEvent(const cGwsEvent& event)
{
    cGwsEvent copy = event;
    copy.flags |= GWS_EVENT_SYNTHETIC;
    if (copy.timeMs == 0)
        copy.timeMs = libraryNowMs();
    cGwsLibraryOs::queueNative(copy);
}

void cGwsLibrary::wakeUp()
{
    cGwsLibraryOs::wakeUp();
}

void cGwsLibrary::requestQuit()
{
    g_quitRequested = true;
    cGwsLibraryOs::wakeUp();
}

int cGwsLibrary::getPollFd()
{
    if (!g_initialized)
        return -1;
    return cGwsLibraryOs::getPollFd();
}

int cGwsLibrary::getWakeupFd()
{
    if (!g_initialized)
        return -1;
    return cGwsLibraryOs::getWakeupFd();
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibrary: time

void cGwsLibrary::setRawEvents(bool on)
{
    g_rawEvents = on;
}

bool cGwsLibrary::getRawEvents()
{
    return g_rawEvents;
}

void cGwsLibrary::setClock(cGwsClock* clock)
{
    g_clock = clock;
}

uint64 cGwsLibrary::nowMs()
{
    return libraryNowMs();
}

void cGwsLibrary::setTimer(uint32 timerId, uint32 intervalMs)
{
    requireInitialized();
    cGwsLibraryTimer timer;
    timer.m_id = timerId;
    timer.m_interval = (intervalMs > 0) ? intervalMs : 1;
    timer.m_due = libraryNowMs() + timer.m_interval;

    int index = findTimer(timerId);
    if (index >= 0)
        timerArray()[(uint32)index] = timer;
    else
        timerArray().append(timer);
}

void cGwsLibrary::killTimer(uint32 timerId)
{
    int index = findTimer(timerId);
    if (index >= 0)
    {
        cArray<cGwsLibraryTimer>& timers = timerArray();
        uint32 last = timers.getSize() - 1;
        if ((uint32)index != last)
            timers[(uint32)index] = timers[last];
        timers.changeSize(last);
    }
    dropQueued(true, GWS_NO_SURFACE, timerId);
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibrary: surfaces

GwsSurfaceId cGwsLibrary::createSurface(const cGwsSurfaceParams& params)
{
    requireInitialized();
    if ((params.width == 0) || (params.height == 0))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    if ((params.transientFor != GWS_NO_SURFACE) && !isLiveSurface(params.transientFor))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);

    GwsSurfaceId id = g_nextSurfaceId;
    g_nextSurfaceId++;
    cGwsLibraryOs::createSurface(id, params);
    surfaceArray().append(id);
    cGwsSurfaceInfo* info = new cGwsSurfaceInfo();
    info->id = id;
    info->flags = params.flags;
    info->transientFor = params.transientFor;
    surfaceInfoArray().append(info);
    return id;
}

void cGwsLibrary::destroySurface(GwsSurfaceId surface)
{
    requireSurface(surface);
    if (g_inputCapture == surface)
    {
        cGwsLibraryOs::ungrabInput();
        g_inputCapture = GWS_NO_SURFACE;
    }
    if (g_disabled != NULL)
        removeId(*g_disabled, surface);
    freeSurfaceInfo(surface);
    cGwsLibraryOs::destroySurface(surface);

    cArray<GwsSurfaceId>& surfaces = surfaceArray();
    for (uint32 i = 0; i < surfaces.getSize(); i++)
    {
        if (surfaces[i] == surface)
        {
            surfaces[i] = surfaces[surfaces.getSize() - 1];
            surfaces.changeSize(surfaces.getSize() - 1);
            break;
        }
    }
    dropQueued(false, surface, 0);
}

bool cGwsLibrary::isSurface(GwsSurfaceId surface)
{
    return isLiveSurface(surface);
}

void cGwsLibrary::showSurface(GwsSurfaceId surface, bool show)
{
    requireSurface(surface);
    cGwsLibraryOs::showSurface(surface, show);
}

void cGwsLibrary::setSurfaceTitle(GwsSurfaceId surface, const cString& title)
{
    requireSurface(surface);
    cGwsLibraryOs::setSurfaceTitle(surface, title);
}

void cGwsLibrary::setSurfaceRect(GwsSurfaceId surface,
                                 int32 x, int32 y, uint32 width, uint32 height)
{
    requireSurface(surface);
    cGwsLibraryOs::setSurfaceRect(surface, x, y, width, height);
}

void cGwsLibrary::getSurfaceRect(GwsSurfaceId surface,
                                 int32& x, int32& y, uint32& width, uint32& height)
{
    requireSurface(surface);
    cGwsLibraryOs::getSurfaceRect(surface, x, y, width, height);
}

void cGwsLibrary::raiseSurface(GwsSurfaceId surface)
{
    requireSurface(surface);
    cGwsLibraryOs::raiseSurface(surface);
}

void cGwsLibrary::lowerSurface(GwsSurfaceId surface)
{
    requireSurface(surface);
    cGwsLibraryOs::lowerSurface(surface);
}

void cGwsLibrary::setSurfaceTransientFor(GwsSurfaceId surface, GwsSurfaceId owner)
{
    requireSurface(surface);
    if ((owner != GWS_NO_SURFACE) && !isLiveSurface(owner))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    cGwsLibraryOs::setSurfaceTransientFor(surface, owner);
    requireSurfaceInfo(surface).transientFor = owner;
}

void cGwsLibrary::setSurfaceEnabled(GwsSurfaceId surface, bool enabled)
{
    requireSurface(surface);
    if (enabled)
    {
        if (g_disabled != NULL)
            removeId(*g_disabled, surface);
    }
    else if (!isDisabledSurface(surface))
    {
        disabledArray().append(surface);
    }
}

bool cGwsLibrary::isSurfaceEnabled(GwsSurfaceId surface)
{
    requireSurface(surface);
    return !isDisabledSurface(surface);
}

bool cGwsLibrary::grabInput(GwsSurfaceId surface)
{
    requireSurface(surface);
    // Release the previous grab first: a failed grab must not leave an old one behind
    if (g_inputCapture != GWS_NO_SURFACE)
    {
        g_inputCapture = GWS_NO_SURFACE;
        cGwsLibraryOs::ungrabInput();
    }
    if (!cGwsLibraryOs::grabInput(surface))
        return false;
    g_inputCapture = surface;
    return true;
}

void cGwsLibrary::releaseInput()
{
    if (g_inputCapture == GWS_NO_SURFACE)
        return;
    g_inputCapture = GWS_NO_SURFACE;
    cGwsLibraryOs::ungrabInput();
}

GwsSurfaceId cGwsLibrary::getInputCapture()
{
    return g_inputCapture;
}

void cGwsLibrary::focusSurface(GwsSurfaceId surface)
{
    requireSurface(surface);
    cGwsLibraryOs::focusSurface(surface);
}

void cGwsLibrary::invalidateSurface(GwsSurfaceId surface,
                                    int32 x, int32 y, int32 width, int32 height)
{
    requireSurface(surface);
    int32 left = 0;
    int32 top = 0;
    uint32 clientWidth = 0;
    uint32 clientHeight = 0;
    cGwsLibraryOs::getSurfaceRect(surface, left, top, clientWidth, clientHeight);

    // A rectangle without a size means the whole client area
    if ((width <= 0) || (height <= 0))
    {
        x = 0;
        y = 0;
        width = (int32)clientWidth;
        height = (int32)clientHeight;
    }

    // Clip to the client area
    int32 x0 = (x < 0) ? 0 : x;
    int32 y0 = (y < 0) ? 0 : y;
    int32 x1 = (x + width > (int32)clientWidth) ? (int32)clientWidth : x + width;
    int32 y1 = (y + height > (int32)clientHeight) ? (int32)clientHeight : y + height;
    if ((x1 <= x0) || (y1 <= y0))
        return;

    cGwsEvent event;
    event.clear();
    event.type = GWS_EVENT_EXPOSE;
    event.surface = surface;
    event.timeMs = libraryNowMs();
    event.x = x0;
    event.y = y0;
    event.width = x1 - x0;
    event.height = y1 - y0;
    cGwsLibraryOs::queueNative(event);
}

uint64 cGwsLibrary::getSurfaceNativeHandle(GwsSurfaceId surface)
{
    requireSurface(surface);
    return cGwsLibraryOs::getSurfaceNativeHandle(surface);
}

void cGwsLibrary::putSurfacePixels(GwsSurfaceId surface, const uint8* bits, uint32 bytesPerLine,
                                   int32 x, int32 y, uint32 width, uint32 height)
{
    requireSurface(surface);
    if ((bits == NULL) || (width == 0) || (height == 0))
        return;
    if (bytesPerLine < width * 4)
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
    cGwsLibraryOs::putSurfacePixels(surface, bits, bytesPerLine, x, y, width, height);
}

void cGwsLibrary::setSurfaceSizeLimits(GwsSurfaceId surface,
                                       uint32 minWidth, uint32 minHeight,
                                       uint32 maxWidth, uint32 maxHeight)
{
    requireSurface(surface);
    cGwsSurfaceInfo& info = requireSurfaceInfo(surface);
    info.minWidth = minWidth;
    info.minHeight = minHeight;
    info.maxWidth = maxWidth;
    info.maxHeight = maxHeight;
    cGwsLibraryOs::setSurfaceSizeLimits(surface, minWidth, minHeight, maxWidth, maxHeight);
}

void cGwsLibrary::setSurfaceIcon(GwsSurfaceId surface, const uint32* argb,
                                 uint32 width, uint32 height)
{
    requireSurface(surface);
    if ((argb == NULL) || (width == 0) || (height == 0))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    cGwsLibraryOs::setSurfaceIcon(surface, argb, width, height);
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibrary: screen and pointer

void cGwsLibrary::getScreenSize(uint32& width, uint32& height)
{
    requireInitialized();
    cGwsLibraryOs::getScreenSize(width, height);
}

void cGwsLibrary::queryPointer(int32& rootX, int32& rootY,
                               uint32& buttons, uint32& modifiers)
{
    requireInitialized();
    cGwsLibraryOs::queryPointer(rootX, rootY, buttons, modifiers);
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibrary: cursors

GwsCursor cGwsLibrary::createStandardCursor(GwsStandardCursor kind)
{
    requireInitialized();
    GwsCursor cursor = GWS_NO_CURSOR;
    if (kind == GWS_CURSOR_HIDDEN)
    {
        // A 1x1 cursor with an empty mask: invisible on every backend
        cGwsCursorBits bits;
        bits.width = 1;
        bits.height = 1;
        bits.source.changeSize(1);
        bits.source[0] = 0;
        bits.mask.changeSize(1);
        bits.mask[0] = 0;
        cursor = cGwsLibraryOs::createCursorFromBits(bits);
    }
    else
    {
        cursor = cGwsLibraryOs::createStandardCursor(kind);
    }
    cursorArray().append(cursor);
    return cursor;
}

GwsCursor cGwsLibrary::createCursorFromImage(const cRasterSurface& andMask, const cRasterSurface& xorImage,
                                             uint32 hotX, uint32 hotY)
{
    requireInitialized();
    cGwsCursorBits bits;
    cGwsCursorBits::fromImage(andMask, xorImage, hotX, hotY, bits);
    GwsCursor cursor = cGwsLibraryOs::createCursorFromBits(bits);
    cursorArray().append(cursor);
    return cursor;
}

GwsCursor cGwsLibrary::createCursorFromArgb(uint32 width, uint32 height, const uint32* argb,
                                            uint32 hotX, uint32 hotY)
{
    requireInitialized();
    if (!cGwsImageBackend::isActive())
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
    GwsCursor cursor = cGwsImageBackend::createCursorArgb(width, height, argb, hotX, hotY);
    cursorArray().append(cursor);
    return cursor;
}

void cGwsLibrary::destroyCursor(GwsCursor cursor)
{
    requireInitialized();
    if (!isLiveCursor(cursor))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_CURSOR);
    cGwsLibraryOs::destroyCursor(cursor);
    cArray<GwsCursor>& cursors = cursorArray();
    for (uint32 i = 0; i < cursors.getSize(); i++)
    {
        if (cursors[i] == cursor)
        {
            cursors[i] = cursors[cursors.getSize() - 1];
            cursors.changeSize(cursors.getSize() - 1);
            break;
        }
    }
}

void cGwsLibrary::setSurfaceCursor(GwsSurfaceId surface, GwsCursor cursor)
{
    requireSurface(surface);
    if ((cursor != GWS_NO_CURSOR) && !isLiveCursor(cursor))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_CURSOR);
    cGwsLibraryOs::setSurfaceCursor(surface, cursor);
}

GwsCursor cGwsLibrary::getSurfaceCursor(GwsSurfaceId surface)
{
    requireSurface(surface);
    return cGwsLibraryOs::getSurfaceCursor(surface);
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibrary: window geometry, hints and damage for an X server

static eGwsSkinKind g_frameSkin = GWS_SKIN_MOTIF;

void cGwsLibrary::setFrameSkin(eGwsSkinKind kind)
{
    g_frameSkin = kind;
}

eGwsSkinKind cGwsLibrary::getFrameSkin()
{
    return g_frameSkin;
}

void cGwsLibrary::getSurfaceFrameExtents(GwsSurfaceId surface, cGwsFrameExtents& extents)
{
    requireSurface(surface);
    cGwsSurfaceInfo& info = requireSurfaceInfo(surface);
    extents = cGwsFrameExtents();
    if ((info.flags & (GWS_SURFACE_BORDERLESS | GWS_SURFACE_POPUP)) != 0)
        return;
    cMotifPalette palette;
    cMotifMetrics metrics;
    gwsSkinDefaults(g_frameSkin, palette, metrics);
    bool dialog = (info.transientFor != GWS_NO_SURFACE);
    int32 border = ((info.flags & GWS_SURFACE_RESIZABLE) != 0 && !dialog) ? metrics.frameWidth : metrics.dlgFrameWidth;
    int32 caption = dialog ? metrics.smallCaptionHeight : metrics.captionHeight;
    extents.left = (uint32)border;
    extents.right = (uint32)border;
    extents.bottom = (uint32)border;
    extents.top = (uint32)(border + caption);
}

void cGwsLibrary::getSurfaceSizeLimits(GwsSurfaceId surface,
                                       uint32& minWidth, uint32& minHeight,
                                       uint32& maxWidth, uint32& maxHeight)
{
    requireSurface(surface);
    cGwsSurfaceInfo& info = requireSurfaceInfo(surface);
    minWidth = info.minWidth;
    minHeight = info.minHeight;
    maxWidth = info.maxWidth;
    maxHeight = info.maxHeight;
}

GwsSurfaceId cGwsLibrary::getSurfaceTransientFor(GwsSurfaceId surface)
{
    requireSurface(surface);
    return requireSurfaceInfo(surface).transientFor;
}

void cGwsLibrary::addSurfaceDamage(GwsSurfaceId surface, int32 x, int32 y, int32 width, int32 height)
{
    requireSurface(surface);
    cGwsDamageRect rect;
    rect.x = x;
    rect.y = y;
    rect.width = width;
    rect.height = height;
    damageAdd(requireSurfaceInfo(surface).damage, rect);
}

void cGwsLibrary::getSurfaceDamage(GwsSurfaceId surface, cArray<cGwsDamageRect>& rects)
{
    requireSurface(surface);
    rects = requireSurfaceInfo(surface).damage;
}

void cGwsLibrary::clearSurfaceDamage(GwsSurfaceId surface)
{
    requireSurface(surface);
    requireSurfaceInfo(surface).damage.changeSize(0);
}

uint32 cGwsLibrary::presentSurfaceDamage(GwsSurfaceId surface, const uint8* bits, uint32 bytesPerLine)
{
    requireSurface(surface);
    if (bits == NULL)
        return 0;
    // The rectangles are kept until they are all presented (a failing present keeps the rest)
    cArray<cGwsDamageRect> rects;
    rects = requireSurfaceInfo(surface).damage;
    uint32 presented = 0;
    for (uint32 i = 0; i < rects.getSize(); i++)
    {
        cGwsDamageRect rect = rects[i];
        if (rect.x < 0)
        {
            rect.width += rect.x;
            rect.x = 0;
        }
        if (rect.y < 0)
        {
            rect.height += rect.y;
            rect.y = 0;
        }
        if ((rect.width <= 0) || (rect.height <= 0))
            continue;
        const uint8* source = bits + (uint32)rect.y * bytesPerLine + (uint32)rect.x * 4;
        putSurfacePixels(surface, source, bytesPerLine, rect.x, rect.y, (uint32)rect.width, (uint32)rect.height);
        presented++;
    }
    requireSurfaceInfo(surface).damage.changeSize(0);
    return presented;
}
