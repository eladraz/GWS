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
 * imageBackendSurfaces.cpp
 *
 * The surfaces of the image backend: the table, the creation and the window state, the stacking,
 * the pixels and the queued records (MOVE, RESIZE, EXPOSE, FOCUS on show/hide).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/os/os.h"
#include "GWS/exception.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/imageBackend.h"
#include "GWS/imageBackendState.h"
#include "Vision/raster/rasterSurface.h"

/////////////////////////////////////////////////////////////////////////////
// Helpers

cGwsImageSurface* imageFind(GwsSurfaceId id)
{
    if (id == GWS_NO_SURFACE)
        return NULL;
    cArray<cGwsImageSurface*>& stack = imageStack();
    for (uint32 i = 0; i < stack.getSize(); i++)
    {
        if (stack[i]->id == id)
            return stack[i];
    }
    return NULL;
}

cGwsImageSurface* imageRequire(GwsSurfaceId id)
{
    cGwsImageSurface* surface = imageFind(id);
    if (surface == NULL)
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    return surface;
}

void imageQueue(uint32 type, GwsSurfaceId surface, int32 x, int32 y, int32 width, int32 height)
{
    cGwsEvent event;
    event.clear();
    event.type = type;
    event.surface = surface;
    event.timeMs = cGwsLibrary::nowMs();
    event.x = x;
    event.y = y;
    event.width = width;
    event.height = height;
    cGwsLibraryOs::queueNative(event);
}

// Delete the surface and its raster; the caller removed it from the stack
static void deleteSurface(cGwsImageSurface* surface)
{
    delete surface->raster;
    delete surface;
}

void imageDropSurfaces()
{
    cArray<cGwsImageSurface*>& stack = imageStack();
    for (uint32 i = 0; i < stack.getSize(); i++)
        deleteSurface(stack[i]);
    stack.changeSize(0);
    imageFocus() = GWS_NO_SURFACE;
    imageInputReset();
}

// Remove 'surface' from the stack (no-op if absent)
static void removeFromStack(GwsSurfaceId id)
{
    cArray<cGwsImageSurface*>& stack = imageStack();
    for (uint32 i = 0; i < stack.getSize(); i++)
    {
        if (stack[i]->id == id)
        {
            stack.remove(i);
            return;
        }
    }
}

// Move the surface to the top (or bottom) of the stack
static void restack(GwsSurfaceId id, bool top)
{
    cGwsImageSurface* surface = imageRequire(id);
    removeFromStack(id);
    cArray<cGwsImageSurface*>& stack = imageStack();
    if (top)
        stack.append(surface);
    else
        stack.insert(0, surface);
}

/////////////////////////////////////////////////////////////////////////////
// cGwsImageBackend: surfaces

void cGwsImageBackend::createSurface(GwsSurfaceId surface, const cGwsSurfaceParams& params)
{
    cGwsImageSurface* created = new cGwsImageSurface();
    try
    {
        created->raster = new cRasterSurface();
        created->raster->createOwned(params.width, params.height, cRasterFormat::makeBgrx32(), false, 4);
        created->raster->fillAll(0);
    }
    catch (...)
    {
        deleteSurface(created);
        throw;
    }
    created->id = surface;
    created->x = params.x;
    created->y = params.y;
    created->popup = ((params.flags & GWS_SURFACE_POPUP) != 0);
    created->title = params.title;
    created->transientFor = params.transientFor;
    imageStack().append(created);

    if ((params.flags & GWS_SURFACE_VISIBLE) != 0)
        showSurface(surface, true);
    imageStackChanged();
}

void cGwsImageBackend::destroySurface(GwsSurfaceId surface)
{
    cGwsImageSurface* target = imageRequire(surface);
    imageSurfaceDestroyed(surface);
    removeFromStack(surface);
    if (imageFocus() == surface)
        imageFocus() = GWS_NO_SURFACE;
    deleteSurface(target);
    imageStackChanged();
}

void cGwsImageBackend::showSurface(GwsSurfaceId surface, bool show)
{
    cGwsImageSurface* target = imageRequire(surface);
    if (target->visible == show)
        return;

    if (show)
    {
        target->visible = true;
        imageQueue(GWS_EVENT_EXPOSE, surface, 0, 0,
                   (int32)target->raster->getWidth(), (int32)target->raster->getHeight());
        // The first visible normal surface gets the keyboard when nothing has it
        if (!target->popup && (imageFocus() == GWS_NO_SURFACE))
        {
            imageFocus() = surface;
            imageQueue(GWS_EVENT_FOCUS_IN, surface, 0, 0, 0, 0);
        }
    }
    else
    {
        target->visible = false;
        if (imageFocus() == surface)
        {
            imageFocus() = GWS_NO_SURFACE;
            imageQueue(GWS_EVENT_FOCUS_OUT, surface, 0, 0, 0, 0);
        }
    }
    imageStackChanged();
}

void cGwsImageBackend::setSurfaceTitle(GwsSurfaceId surface, const cString& title)
{
    imageRequire(surface)->title = title;
}

void cGwsImageBackend::setSurfaceRect(GwsSurfaceId surface,
                                      int32 x, int32 y, uint32 width, uint32 height)
{
    cGwsImageSurface* target = imageRequire(surface);
    cRasterSurface* old = target->raster;
    bool moved = (x != target->x) || (y != target->y);
    bool resized = (width != old->getWidth()) || (height != old->getHeight());
    target->x = x;
    target->y = y;

    if (moved)
        imageQueue(GWS_EVENT_MOVE, surface, x, y, 0, 0);
    if (moved || resized)
        imageStackChanged();
    if (resized)
    {
        cRasterSurface* next = new cRasterSurface();
        try
        {
            next->createOwned(width, height, cRasterFormat::makeBgrx32(), false, 4);
            next->fillAll(0);
            // The overlapping part keeps its pixels
            uint32 keepWidth = (width < old->getWidth()) ? width : old->getWidth();
            uint32 keepHeight = (height < old->getHeight()) ? height : old->getHeight();
            next->bitBlt(0, 0, (int32)keepWidth, (int32)keepHeight, *old, 0, 0);
        }
        catch (...)
        {
            delete next;
            throw;
        }
        delete old;
        target->raster = next;
        imageQueue(GWS_EVENT_RESIZE, surface, 0, 0, (int32)width, (int32)height);
        imageQueue(GWS_EVENT_EXPOSE, surface, 0, 0, (int32)width, (int32)height);
    }
}

void cGwsImageBackend::getSurfaceRect(GwsSurfaceId surface,
                                      int32& x, int32& y, uint32& width, uint32& height)
{
    cGwsImageSurface* target = imageRequire(surface);
    x = target->x;
    y = target->y;
    width = target->raster->getWidth();
    height = target->raster->getHeight();
}

void cGwsImageBackend::raiseSurface(GwsSurfaceId surface)
{
    restack(surface, true);
    imageStackChanged();
}

void cGwsImageBackend::lowerSurface(GwsSurfaceId surface)
{
    restack(surface, false);
    imageStackChanged();
}

void cGwsImageBackend::setSurfaceTransientFor(GwsSurfaceId surface, GwsSurfaceId owner)
{
    imageRequire(surface)->transientFor = owner;
}

uint64 cGwsImageBackend::getSurfaceNativeHandle(GwsSurfaceId surface)
{
    imageRequire(surface);
    return (uint64)surface;
}

void cGwsImageBackend::putSurfacePixels(GwsSurfaceId surface, const uint8* bits, uint32 bytesPerLine,
                                        int32 x, int32 y, uint32 width, uint32 height)
{
    cGwsImageSurface* target = imageRequire(surface);
    // Only the part inside the backing store is copied; nothing is queued
    cRasterRect area(x, y, x + (int32)width, y + (int32)height);
    area.intersect(target->raster->getBounds());
    if (area.isEmpty())
        return;
    uint32 copyBytes = (uint32)area.width() * 4;
    for (int32 row = area.top; row < area.bottom; row++)
    {
        const uint8* from = bits + (uint32)(row - y) * bytesPerLine + (uint32)(area.left - x) * 4;
        uint8* to = target->raster->rowPtr((uint32)row) + (uint32)area.left * 4;
        cOS::memcpy(to, from, copyBytes);
    }
}

void cGwsImageBackend::setSurfaceSizeLimits(GwsSurfaceId surface,
                                            uint32 minWidth, uint32 minHeight,
                                            uint32 maxWidth, uint32 maxHeight)
{
    cGwsImageSurface* target = imageRequire(surface);
    target->minWidth = minWidth;
    target->minHeight = minHeight;
    target->maxWidth = maxWidth;
    target->maxHeight = maxHeight;
}

void cGwsImageBackend::setSurfaceIcon(GwsSurfaceId surface, const uint32* argb,
                                      uint32 width, uint32 height)
{
    (void)argb;
    cGwsImageSurface* target = imageRequire(surface);
    // The icon is kept as its size only (the image backend has no window manager to show it)
    target->iconWidth = width;
    target->iconHeight = height;
}

void cGwsImageBackend::getScreenSize(uint32& width, uint32& height)
{
    width = imageOptions().screenWidth;
    height = imageOptions().screenHeight;
}

/////////////////////////////////////////////////////////////////////////////
// cGwsImageBackend: inspection

cRasterSurface& cGwsImageBackend::getSurfaceRaster(GwsSurfaceId surface)
{
    return *imageRequire(surface)->raster;
}

cString cGwsImageBackend::getSurfaceTitle(GwsSurfaceId surface)
{
    return imageRequire(surface)->title;
}

bool cGwsImageBackend::isSurfaceVisible(GwsSurfaceId surface)
{
    return imageRequire(surface)->visible;
}

bool cGwsImageBackend::isSurfaceOverride(GwsSurfaceId surface)
{
    return imageRequire(surface)->popup;
}

uint32 cGwsImageBackend::getStackingOrder(GwsSurfaceId* ids, uint32 capacity, bool visibleOnly)
{
    // Normal surfaces first, then the popups; each layer in stacking order
    cArray<cGwsImageSurface*>& stack = imageStack();
    uint32 count = 0;
    for (int pass = 0; pass < 2; pass++)
    {
        bool popupPass = (pass == 1);
        for (uint32 i = 0; i < stack.getSize(); i++)
        {
            cGwsImageSurface* surface = stack[i];
            if ((surface->popup != popupPass) || (visibleOnly && !surface->visible))
                continue;
            if (count < capacity)
                ids[count] = surface->id;
            count++;
        }
    }
    return count;
}

/////////////////////////////////////////////////////////////////////////////
// cGwsImageBackend: cursors. Nothing is drawn: a surface stores its cursor handle, which
// queries return. Handles are counted from 1 for the life of the process (never reused).

static GwsCursor g_imageLastCursor = GWS_NO_CURSOR;

GwsCursor cGwsImageBackend::createStandardCursor(GwsStandardCursor kind)
{
    if ((uint32)kind > (uint32)GWS_CURSOR_HIDDEN)
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
    return ++g_imageLastCursor;
}

GwsCursor cGwsImageBackend::createCursorFromBits(const cGwsCursorBits& bits)
{
    if ((bits.width == 0) || (bits.height == 0))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_CURSOR);
    return ++g_imageLastCursor;
}

void cGwsImageBackend::destroyCursor(GwsCursor cursor)
{
    // A surface that shows the cursor goes back to the default one
    cArray<cGwsImageSurface*>& stack = imageStack();
    for (uint32 i = 0; i < stack.getSize(); i++)
    {
        if (stack[i]->cursor == cursor)
            stack[i]->cursor = GWS_NO_CURSOR;
    }
}

void cGwsImageBackend::setSurfaceCursor(GwsSurfaceId surface, GwsCursor cursor)
{
    imageRequire(surface)->cursor = cursor;
}

GwsCursor cGwsImageBackend::getSurfaceCursor(GwsSurfaceId surface)
{
    return imageRequire(surface)->cursor;
}
