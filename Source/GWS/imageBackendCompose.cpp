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
 * imageBackendCompose.cpp
 *
 * The composition and the snapshot of the image backend: the virtual screen is the desktop
 * color with every visible surface blitted at its origin, bottom to top (normal surfaces, then the
 * popups). snapshot() writes it as an uncompressed 24 bpp BMP through Vision.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/os/file.h"
#include "xStl/stream/fileStream.h"
#include "GWS/exception.h"
#include "GWS/library.h"
#include "GWS/imageBackend.h"
#include "GWS/imageBackendState.h"
#include "Vision/raster/rasterSurface.h"
#include "Vision/image/imageBmp.h"

void cGwsImageBackend::composeScreen(cRasterSurface& screen)
{
    cGwsImageOptions& options = imageOptions();
    screen.createOwned(options.screenWidth, options.screenHeight, cRasterFormat::makeBgrx32(), false, 4);
    screen.fillAll(options.desktopColor);

    // Bottom to top: the visible surfaces in compose order
    uint32 count = getStackingOrder(NULL, 0, true);
    if (count == 0)
        return;
    cArray<GwsSurfaceId> ids;
    ids.changeSize(count);
    getStackingOrder(&ids[0], count, true);
    for (uint32 i = 0; i < count; i++)
    {
        cGwsImageSurface* surface = imageRequire(ids[i]);
        // bitBlt clips to the screen: a surface may hang over an edge
        screen.bitBlt((int32)surface->x, (int32)surface->y,
                      (int32)surface->raster->getWidth(), (int32)surface->raster->getHeight(),
                      *surface->raster, 0, 0);
    }
}

void cGwsImageBackend::snapshotSurface(GwsSurfaceId surface, cRasterSurface& out, bool clientAreaOnly)
{
    cGwsImageSurface* image = imageRequire(surface);
    cGwsFrameExtents extents;
    if (!clientAreaOnly)
        cGwsLibrary::getSurfaceFrameExtents(surface, extents);
    uint32 clientWidth = image->raster->getWidth();
    uint32 clientHeight = image->raster->getHeight();
    uint32 width = clientWidth + extents.left + extents.right;
    uint32 height = clientHeight + extents.top + extents.bottom;
    out.createOwned(width, height, cRasterFormat::makeBgrx32(), false, 4);
    // The frame area (none when clientAreaOnly) is the desktop color: the backend paints no decorations
    out.fillAll(imageOptions().desktopColor);
    out.bitBlt((int32)extents.left, (int32)extents.top, (int32)clientWidth, (int32)clientHeight,
               *image->raster, 0, 0);
}

void cGwsImageBackend::snapshot(const cString& path)
{
    cRasterSurface screen;
    composeScreen(screen);
    uint32 width = screen.getWidth();
    uint32 height = screen.getHeight();

    // A 24 bpp bottom-up BMP whose pixel rows are 4 byte aligned; the screen is converted into it
    cBMPImage bmp;
    bmp.createNewImage(width, height, 24, 4, true);
    cRasterSurface view;
    view.attachImage(bmp);
    view.bitBlt(0, 0, (int32)width, (int32)height, screen, 0, 0);

    cFileStream file(path, cFile::WRITE | cFile::CREATE);
    bmp.saveBMP(file);
}
