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
 * mac_library.mm
 *
 * Cocoa backend of the GWS library mode. Compile-only stub: every
 * function throws GWS_ERROR_UNSUPPORTED until this backend
 * is needed.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/MacOS/macInternal.h"
#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/os/clipboard.h"
#include "GWS/exception.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/imageBackend.h"

void cGwsLibraryOs::open(const cString& displayName, bool& shared)
{
    GwsBackendKind kind = GWS_BACKEND_KIND_NATIVE;
    cGwsImageOptions imageOptions;
    cGwsBackendSelect::resolve(displayName, kind, imageOptions);
    if (kind == GWS_BACKEND_KIND_IMAGE)
    {
        cGwsImageBackend::open(imageOptions, shared);
        return;
    }
    shared = false;
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::close()
{
    GWS_IMAGE_FORWARD(close());
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

uint32 cGwsLibraryOs::pump(uint32 blockMs)
{
    GWS_IMAGE_FORWARD(pump(blockMs));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

bool cGwsLibraryOs::hasPending()
{
    GWS_IMAGE_FORWARD(hasPending());
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

int cGwsLibraryOs::getPollFd()
{
    GWS_IMAGE_FORWARD(getPollFd());
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

int cGwsLibraryOs::getWakeupFd()
{
    GWS_IMAGE_FORWARD(getWakeupFd());
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::wakeUp()
{
    GWS_IMAGE_FORWARD(wakeUp());
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

bool cGwsLibraryOs::getNextTimerDue(uint64& dueMs)
{
    GWS_IMAGE_FORWARD(getNextTimerDue(dueMs));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::createSurface(GwsSurfaceId surface, const cGwsSurfaceParams& params)
{
    GWS_IMAGE_FORWARD(createSurface(surface, params));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::destroySurface(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(destroySurface(surface));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::showSurface(GwsSurfaceId surface, bool show)
{
    GWS_IMAGE_FORWARD(showSurface(surface, show));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::setSurfaceTitle(GwsSurfaceId surface, const cString& title)
{
    GWS_IMAGE_FORWARD(setSurfaceTitle(surface, title));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::setSurfaceRect(GwsSurfaceId surface, int32 x, int32 y, uint32 width, uint32 height)
{
    GWS_IMAGE_FORWARD(setSurfaceRect(surface, x, y, width, height));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::getSurfaceRect(GwsSurfaceId surface, int32& x, int32& y, uint32& width, uint32& height)
{
    GWS_IMAGE_FORWARD(getSurfaceRect(surface, x, y, width, height));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::raiseSurface(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(raiseSurface(surface));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::focusSurface(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(focusSurface(surface));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

uint64 cGwsLibraryOs::getSurfaceNativeHandle(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(getSurfaceNativeHandle(surface));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::getScreenSize(uint32& width, uint32& height)
{
    GWS_IMAGE_FORWARD(getScreenSize(width, height));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::queryPointer(int32& rootX, int32& rootY, uint32& buttons, uint32& modifiers)
{
    GWS_IMAGE_FORWARD(queryPointer(rootX, rootY, buttons, modifiers));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

GwsCursor cGwsLibraryOs::createStandardCursor(GwsStandardCursor kind)
{
    GWS_IMAGE_FORWARD(createStandardCursor(kind));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

GwsCursor cGwsLibraryOs::createCursorFromBits(const cGwsCursorBits& bits)
{
    GWS_IMAGE_FORWARD(createCursorFromBits(bits));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::destroyCursor(GwsCursor cursor)
{
    GWS_IMAGE_FORWARD(destroyCursor(cursor));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::setSurfaceCursor(GwsSurfaceId surface, GwsCursor cursor)
{
    GWS_IMAGE_FORWARD(setSurfaceCursor(surface, cursor));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

GwsCursor cGwsLibraryOs::getSurfaceCursor(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(getSurfaceCursor(surface));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::putSurfacePixels(GwsSurfaceId surface, const uint8* bits, uint32 bytesPerLine, int32 x, int32 y, uint32 width, uint32 height)
{
    GWS_IMAGE_FORWARD(putSurfacePixels(surface, bits, bytesPerLine, x, y, width, height));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::setSurfaceSizeLimits(GwsSurfaceId surface, uint32 minWidth, uint32 minHeight, uint32 maxWidth, uint32 maxHeight)
{
    GWS_IMAGE_FORWARD(setSurfaceSizeLimits(surface, minWidth, minHeight, maxWidth, maxHeight));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::setSurfaceIcon(GwsSurfaceId surface, const uint32* argb, uint32 width, uint32 height)
{
    GWS_IMAGE_FORWARD(setSurfaceIcon(surface, argb, width, height));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::lowerSurface(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(lowerSurface(surface));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::setSurfaceTransientFor(GwsSurfaceId surface, GwsSurfaceId owner)
{
    GWS_IMAGE_FORWARD(setSurfaceTransientFor(surface, owner));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

bool cGwsLibraryOs::grabInput(GwsSurfaceId surface)
{
    GWS_IMAGE_FORWARD(grabInput(surface));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::ungrabInput()
{
    GWS_IMAGE_FORWARD(ungrabInput());
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

/////////////////////////////////////////////////////////////////////////////
// Clipboard: compile-only stubs, the portable state is in clipboard.cpp

void cGwsLibraryOs::clipboardOwn(GwsClipboardSelection selection)
{
    GWS_IMAGE_FORWARD(clipboardOwn(selection));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::clipboardRelease(GwsClipboardSelection selection)
{
    GWS_IMAGE_FORWARD(clipboardRelease(selection));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

void cGwsLibraryOs::clipboardRequest(uint32 requestId, GwsClipboardSelection selection, const cString& target)
{
    GWS_IMAGE_FORWARD(clipboardRequest(requestId, selection, target));
    XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

bool cGwsLibrary::setClipboardText(const cArray<uint8>& bytes)
{
    return cClipboard::setText(bytes);
}

bool cGwsLibrary::getClipboardText(cArray<uint8>& bytes)
{
    return cClipboard::getText(bytes);
}
