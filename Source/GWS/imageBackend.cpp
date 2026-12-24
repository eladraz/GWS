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
 * imageBackend.cpp
 *
 * The headless image backend, core part: the run time selection (cGwsBackendSelect), the
 * virtual clock (cGwsImageClock), the activation (open/close) and the pump. The surfaces, the
 * composition and the input are in imageBackendSurfaces.cpp, imageBackendCompose.cpp and
 * imageBackendInput.cpp (shared state: imageBackendState.h).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/os/os.h"
#include "GWS/exception.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/imageBackend.h"
#include "GWS/imageBackendState.h"

// The largest size of the virtual screen and of a surface in each direction
#define GWS_IMAGE_MAX_DIMENSION  (16384)
// The longest sleep of the real-clock pump between two looks at the wake up flag (ms)
#define GWS_IMAGE_SLEEP_SLICE_MS (5)

/////////////////////////////////////////////////////////////////////////////
// State (one per process; the backend is never freed)

static bool                 g_kindSet = false;
static GwsBackendKind       g_kind = GWS_BACKEND_KIND_NATIVE;
static bool                 g_optionsSet = false;
static cGwsImageOptions     g_options;
static bool                 g_active = false;
// Written by wakeUp() (any thread) and read by the real-clock sleep of pump()
static volatile bool        g_wakeRequested = false;
static cGwsImageClock       g_clock;
static cArray<cGwsImageSurface*>* g_stack = NULL;
static GwsSurfaceId         g_focus = GWS_NO_SURFACE;

cArray<cGwsImageSurface*>& imageStack()
{
    if (g_stack == NULL)
        g_stack = new cArray<cGwsImageSurface*>();
    return *g_stack;
}

GwsSurfaceId& imageFocus()
{
    return g_focus;
}

cGwsImageOptions& imageOptions()
{
    return g_options;
}

/////////////////////////////////////////////////////////////////////////////
// cGwsBackendSelect

void cGwsBackendSelect::setKind(GwsBackendKind kind)
{
    g_kindSet = true;
    g_kind = kind;
}

void cGwsBackendSelect::setImageOptions(const cGwsImageOptions& options)
{
    g_optionsSet = true;
    g_options = options;
}

void cGwsBackendSelect::clear()
{
    g_kindSet = false;
    g_kind = GWS_BACKEND_KIND_NATIVE;
    g_optionsSet = false;
    g_options = cGwsImageOptions();
}

bool cGwsBackendSelect::parseSize(const cString& text, uint32& width, uint32& height)
{
    // WIDTHxHEIGHT: two decimal numbers around one 'x'
    uint32 values[2] = { 0, 0 };
    uint32 part = 0;
    uint32 digits = 0;
    for (uint32 i = 0; i < text.length(); i++)
    {
        character ch = text[i];
        if ((ch >= XSTL_CHAR('0')) && (ch <= XSTL_CHAR('9')))
        {
            if (values[part] > GWS_IMAGE_MAX_DIMENSION)
                return false;
            values[part] = values[part] * 10 + (uint32)(ch - XSTL_CHAR('0'));
            digits++;
        }
        else if (((ch == XSTL_CHAR('x')) || (ch == XSTL_CHAR('X'))) && (part == 0) && (digits > 0))
        {
            part = 1;
            digits = 0;
        }
        else
        {
            return false;
        }
    }
    if ((part != 1) || (digits == 0))
        return false;
    for (uint32 i = 0; i < 2; i++)
    {
        if ((values[i] < 1) || (values[i] > GWS_IMAGE_MAX_DIMENSION))
            return false;
    }
    width = values[0];
    height = values[1];
    return true;
}

void cGwsBackendSelect::resolve(const cString& displayName, GwsBackendKind& kind,
                                cGwsImageOptions& options)
{
    options = g_optionsSet ? g_options : cGwsImageOptions();
    kind = GWS_BACKEND_KIND_NATIVE;

    // 1. The program's choice
    if (g_kindSet)
    {
        kind = g_kind;
        return;
    }

    // 2. The display name: "image" or "image:WIDTHxHEIGHT"
    if (displayName.compare(XSTL_STRING("image")) == 0)
    {
        kind = GWS_BACKEND_KIND_IMAGE;
        return;
    }
    cString prefix(XSTL_STRING("image:"));
    if (displayName.length() > prefix.length() &&
        displayName.left((int)prefix.length()).compare(prefix) == 0)
    {
        uint32 width = 0;
        uint32 height = 0;
        if (!parseSize(displayName.mid(prefix.length(), displayName.length() - prefix.length()),
                       width, height))
            XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
        options.screenWidth = width;
        options.screenHeight = height;
        kind = GWS_BACKEND_KIND_IMAGE;
        return;
    }

    // 3. The environment
    cString backend;
    if (cOS::getEnvironmentVariable("GWS_BACKEND", backend) &&
        (backend.compare(XSTL_STRING("image")) == 0))
    {
        cString size;
        if (cOS::getEnvironmentVariable("GWS_IMAGE_SIZE", size) && (size.length() > 0))
        {
            uint32 width = 0;
            uint32 height = 0;
            if (!parseSize(size, width, height))
                XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
            options.screenWidth = width;
            options.screenHeight = height;
        }
        kind = GWS_BACKEND_KIND_IMAGE;
    }
    // 4. Otherwise the native backend (kind stays NATIVE)
}

/////////////////////////////////////////////////////////////////////////////
// cGwsImageClock

uint32 cGwsImageClock::maxBlockMs(uint32 wantedMs)
{
    // A wakeUp()/requestQuit() is already pending: the pump delivers it now and no time passes
    if (g_wakeRequested)
        return 0;
    // Nothing can wake a pump with no timer: failing is better than hanging forever
    if (wantedMs == GWS_WAIT_FOREVER)
        XSTL_THROW(cGwsException, GWS_ERROR_IMAGE_IDLE);
    advance(wantedMs);
    return 0;
}

/////////////////////////////////////////////////////////////////////////////
// cGwsImageBackend: activation and pump

bool cGwsImageBackend::isActive()
{
    return g_active;
}

void cGwsImageBackend::open(const cGwsImageOptions& options, bool& shared)
{
    if ((options.screenWidth < 1) || (options.screenWidth > GWS_IMAGE_MAX_DIMENSION) ||
        (options.screenHeight < 1) || (options.screenHeight > GWS_IMAGE_MAX_DIMENSION))
    {
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
    }
    shared = false;
    g_options = options;
    g_wakeRequested = false;
    g_clock = cGwsImageClock();
    // A clock the program installed before init() wins over the virtual one
    if (options.virtualClock && (cGwsLibraryOs::getClock() == NULL))
        cGwsLibrary::setClock(&g_clock);
    g_active = true;
}

void cGwsImageBackend::close()
{
    imageClipboardReset();
    imageDropSurfaces();
    g_active = false;
    g_wakeRequested = false;
}

uint32 cGwsImageBackend::pump(uint32 blockMs)
{
    if (!g_active)
        return 0;
    // The real clock: block for the wanted time, in slices, unless a wake up arrives first
    if ((cGwsLibraryOs::getClock() == NULL) && (blockMs > 0))
    {
        uint32 left = blockMs;
        while (!g_wakeRequested && (left > 0))
        {
            uint32 slice = (left < GWS_IMAGE_SLEEP_SLICE_MS) ? left : GWS_IMAGE_SLEEP_SLICE_MS;
            cOS::sleepMillisecond(slice);
            if (left != GWS_WAIT_FOREVER)
                left -= slice;
        }
    }
    // The clipboard requests are answered first
    uint32 handled = imageClipboardAnswer();
    if (!g_wakeRequested)
        return handled;
    g_wakeRequested = false;
    cGwsEvent event;
    event.clear();
    event.type = GWS_EVENT_WAKEUP;
    event.timeMs = cGwsLibrary::nowMs();
    cGwsLibraryOs::queueNative(event);
    return handled + 1;
}

bool cGwsImageBackend::hasPending()
{
    return g_active && g_wakeRequested;
}

int cGwsImageBackend::getPollFd()
{
    return -1;
}

int cGwsImageBackend::getWakeupFd()
{
    return -1;
}

void cGwsImageBackend::wakeUp()
{
    g_wakeRequested = true;
}

bool cGwsImageBackend::getNextTimerDue(uint64&)
{
    return false;
}

cGwsImageClock& cGwsImageBackend::getClock()
{
    return g_clock;
}

