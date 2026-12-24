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

#ifndef __TBA_STL_GWS_IMAGESURFACE_H
#define __TBA_STL_GWS_IMAGESURFACE_H

/*
 * imageSurface.h
 *
 * Image-backed top-level windows. A cImageSurfaceWindow is a
 * native top-level surface of the library mode whose content is a Vision raster
 * surface (cRasterSurface, 32 bpp BGRX, top row first). The program draws into
 * getRaster() and presents rectangles of it: the window system only receives the
 * presented pixels (XPutImage of the dirty rectangles on X11). Nothing is painted
 * behind the program's back.
 *
 * Event flow, through the library pump: the program reads the events of the pump (waitEvent /
 * pollEvent) and passes every event of this surface to handleEvent(). A RESIZE reallocates
 * the backing store (the overlapping part keeps its pixels, the new part is black)
 * and queues an EXPOSE of the whole client area; an EXPOSE presents the exposed
 * rectangle of the backing store. The program then paints its changes and presents them.
 *
 * Threading: the same as cGwsLibrary (one thread).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "Vision/raster/rasterSurface.h"
#include "GWS/event.h"
#include "GWS/library.h"

/*
 * class cImageSurfaceWindow
 *
 * Implemented in Source/GWS/imageSurface.cpp (portable; the window system calls are
 * cGwsLibrary's).
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cImageSurfaceWindow
{
public:
    // Constructor: no window yet.
    cImageSurfaceWindow();

    // Destructor: destroys the surface (if still created).
    ~cImageSurfaceWindow();

    /*
     * Create the native top-level surface (params as cGwsLibrary::createSurface) and its
     * backing store: params.width x params.height, 32 bpp BGRX, zero filled, top row first.
     * The library must be initialized. Throws GWS_ERROR_BAD_SURFACE when already created,
     * for a zero size, and on any error of cGwsLibrary::createSurface.
     */
    void create(const cGwsSurfaceParams& params);

    // Destroy the surface and the backing store. Safe when not created.
    void destroy();

    // true between create() and destroy().
    bool isCreated() const;

    // true when the surface was created as a popup (GWS_SURFACE_POPUP).
    bool isPopup() const;


    // The surface id of the window (GWS_NO_SURFACE when not created).
    GwsSurfaceId getSurface() const;

    /*
     * The backing store. Draw into it and then present() the changed area. Throws
     * GWS_ERROR_BAD_SURFACE when not created.
     */
    cRasterSurface& getRaster();

    /*
     * Send the pixels of 'rect' (surface coordinates, clipped to the backing store) to the
     * window. Nothing else is sent or changed. Empty rectangles do nothing.
     */
    void present(const cRasterRect& rect);

    /*
     * Present the dirty rectangle of the backing store (cRasterSurface::getDirty) and clear it.
     */
    void presentDirty();

    /*
     * The caption, UTF-8 (_NET_WM_NAME) with a Latin-1 WM_NAME fallback. Throws
     * GWS_ERROR_BAD_SURFACE when not created.
     */
    void setTitle(const cString& title);

    /*
     * The minimum and maximum client size (0 = no limit), see cGwsLibrary::setSurfaceSizeLimits.
     */
    void setSizeLimits(uint32 minWidth, uint32 minHeight, uint32 maxWidth, uint32 maxHeight);

    /*
     * The icon (_NET_WM_ICON) from a raster surface of any format: each pixel is converted
     * through its RGB value. Formats without an alpha channel give an opaque icon.
     */
    void setIcon(const cRasterSurface& icon);

    /*
     * Handle one event read from the pump. Returns false (and does nothing) when the event
     * is not an event of this window. RESIZE: reallocates the backing store to the new client
     * size, keeping the overlapping pixels, and queues an EXPOSE of the whole client area
     * (cGwsLibrary::invalidateSurface). EXPOSE: presents the exposed rectangle.
     */
    bool handleEvent(const cGwsEvent& event);

private:
    // Not copyable.
    cImageSurfaceWindow(const cImageSurfaceWindow&);
    cImageSurfaceWindow& operator = (const cImageSurfaceWindow&);

    // Members
    GwsSurfaceId m_surface;
    // The surface was created with GWS_SURFACE_POPUP
    bool m_popup;
    // The backing store, owned (NULL when not created)
    cRasterSurface* m_backing;
};

#endif // __TBA_STL_GWS_IMAGESURFACE_H
