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
 * imageBackendState.h
 *
 * Internal to the image backend: the state shared by imageBackend.cpp (selection, clock,
 * activation), imageBackendSurfaces.cpp, imageBackendCompose.cpp and imageBackendInput.cpp. Not a
 * public header: applications use GWS/imageBackend.h and GWS/library.h.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#ifndef __TBA_STL_GWS_IMAGEBACKENDSTATE_H
#define __TBA_STL_GWS_IMAGEBACKENDSTATE_H

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "Vision/raster/rasterSurface.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/imageBackend.h"

/*
 * One surface of the image backend: the backing store is the client area (owned raster, 32 bpp BGRX,
 * black at creation), the rest is the window state the API can ask for.
 */
struct cGwsImageSurface
{
    cGwsImageSurface() :
        id(GWS_NO_SURFACE), raster(NULL), x(0), y(0), visible(false), popup(false),
        transientFor(GWS_NO_SURFACE), minWidth(0), minHeight(0), maxWidth(0), maxHeight(0),
        iconWidth(0), iconHeight(0), cursor(GWS_NO_CURSOR) {}

    GwsSurfaceId id;
    // Owned; its size is the client size
    cRasterSurface* raster;
    // Client origin in screen coordinates
    int32 x;
    int32 y;
    bool visible;
    // GWS_SURFACE_POPUP (override-redirect): composed above the normal surfaces, never focused
    bool popup;
    cString title;
    GwsSurfaceId transientFor;
    uint32 minWidth;
    uint32 minHeight;
    uint32 maxWidth;
    uint32 maxHeight;
    uint32 iconWidth;
    uint32 iconHeight;
    // The cursor shown over the surface, GWS_NO_CURSOR: the default. Stored only, never drawn.
    GwsCursor cursor;
};

// All live surfaces, bottom to top within each layer (normal surfaces, then popups are told apart by 'popup')
cArray<cGwsImageSurface*>& imageStack();
// The surface with the keyboard focus (GWS_NO_SURFACE: none)
GwsSurfaceId& imageFocus();
// The options of the active backend
cGwsImageOptions& imageOptions();
// The surface, or NULL when 'id' is not a live surface
cGwsImageSurface* imageFind(GwsSurfaceId id);
// The surface, or throws GWS_ERROR_BAD_SURFACE
cGwsImageSurface* imageRequire(GwsSurfaceId id);
// Queue a record with the given type, surface and rectangle (time = the virtual clock)
void imageQueue(uint32 type, GwsSurfaceId surface, int32 x, int32 y, int32 width, int32 height);
// Delete every surface (close) and reset the input state (pointer at 0,0, no buttons, no grab)
void imageDropSurfaces();
// The stacking or the visibility changed: the surface under the pointer may have changed (ENTER/LEAVE)
void imageStackChanged();
// A surface is being destroyed: it is forgotten by the pointer and the grabs, silently
void imageSurfaceDestroyed(GwsSurfaceId surface);
// Reset the input state (called by imageDropSurfaces)
void imageInputReset();
// Answer the queued clipboard requests; returns how many were answered
uint32 imageClipboardAnswer();
// Forget the queued clipboard requests (close)
void imageClipboardReset();

#endif // __TBA_STL_GWS_IMAGEBACKENDSTATE_H
