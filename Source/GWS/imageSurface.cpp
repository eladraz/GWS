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
 * imageSurface.cpp
 *
 * cImageSurfaceWindow: a native top-level surface with a Vision raster backing store.
 * Portable; the window system is reached only through cGwsLibrary.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/except/exception.h"
#include "GWS/exception.h"
#include "GWS/event.h"
#include "GWS/library.h"
#include "GWS/imageSurface.h"
#include "Vision/raster/rasterSurface.h"

// The backing store format: 32 bpp BGRX, top row first, 4 byte aligned rows
static cRasterFormat imageSurfaceFormat()
{
    return cRasterFormat::makeBgrx32();
}

cImageSurfaceWindow::cImageSurfaceWindow() :
    m_surface(GWS_NO_SURFACE), m_popup(false), m_backing(NULL)
{
}

cImageSurfaceWindow::~cImageSurfaceWindow()
{
    destroy();
}

void cImageSurfaceWindow::create(const cGwsSurfaceParams& params)
{
    if ((m_surface != GWS_NO_SURFACE) || (m_backing != NULL))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    if ((params.width == 0) || (params.height == 0))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);

    cRasterSurface* backing = new cRasterSurface();
    try
    {
        backing->createOwned(params.width, params.height, imageSurfaceFormat(), false, 4);
        m_surface = cGwsLibrary::createSurface(params);
        m_popup = (params.flags & GWS_SURFACE_POPUP) != 0;
        m_backing = backing;
    }
    catch (...)
    {
        delete backing;
        throw;
    }
}

void cImageSurfaceWindow::destroy()
{
    if (m_surface != GWS_NO_SURFACE)
    {
        if (cGwsLibrary::isInitialized() && cGwsLibrary::isSurface(m_surface))
            cGwsLibrary::destroySurface(m_surface);
        m_surface = GWS_NO_SURFACE;
    }
    m_popup = false;
    delete m_backing;
    m_backing = NULL;
}

bool cImageSurfaceWindow::isCreated() const
{
    return (m_surface != GWS_NO_SURFACE) && (m_backing != NULL);
}

bool cImageSurfaceWindow::isPopup() const
{
    return m_popup && isCreated();
}

GwsSurfaceId cImageSurfaceWindow::getSurface() const
{
    return m_surface;
}

cRasterSurface& cImageSurfaceWindow::getRaster()
{
    if (!isCreated())
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    return *m_backing;
}

void cImageSurfaceWindow::present(const cRasterRect& rect)
{
    if (!isCreated())
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    cRasterRect area = rect;
    area.intersect(m_backing->getBounds());
    if (area.isEmpty())
        return;

    const uint8* first = m_backing->rowPtr((uint32)area.top) + (uint32)area.left * 4;
    cGwsLibrary::putSurfacePixels(m_surface, first, m_backing->getBytesPerLine(),
                                  area.left, area.top,
                                  (uint32)area.width(), (uint32)area.height());
}

void cImageSurfaceWindow::presentDirty()
{
    if (!isCreated())
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    present(m_backing->getDirty());
    m_backing->clearDirty();
}

void cImageSurfaceWindow::setTitle(const cString& title)
{
    if (!isCreated())
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    cGwsLibrary::setSurfaceTitle(m_surface, title);
}

void cImageSurfaceWindow::setSizeLimits(uint32 minWidth, uint32 minHeight,
                                        uint32 maxWidth, uint32 maxHeight)
{
    if (!isCreated())
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    cGwsLibrary::setSurfaceSizeLimits(m_surface, minWidth, minHeight, maxWidth, maxHeight);
}

void cImageSurfaceWindow::setIcon(const cRasterSurface& icon)
{
    if (!isCreated())
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
    uint32 width = icon.getWidth();
    uint32 height = icon.getHeight();
    if ((width == 0) || (height == 0))
        XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);

    cArray<uint32> argb;
    argb.changeSize(width * height);
    cArray<pixelFormat> row;
    row.changeSize(width);
    bool hasAlpha = (icon.getFormat().alphaMask != 0);
    for (uint32 y = 0; y < height; y++)
    {
        if (!icon.readSpan(0, (int32)y, width, &row[0]))
            XSTL_THROW(cGwsException, GWS_ERROR_BAD_SURFACE);
        for (uint32 x = 0; x < width; x++)
        {
            color rgba;
            icon.rgbFromPixel(row[x], rgba);
            uint32 alpha = hasAlpha ? (uint32)rgba.alpha : 0xFF;
            argb[y * width + x] = (alpha << 24) | ((uint32)rgba.red << 16) |
                                  ((uint32)rgba.green << 8) | (uint32)rgba.blue;
        }
    }
    cGwsLibrary::setSurfaceIcon(m_surface, &argb[0], width, height);
}

bool cImageSurfaceWindow::handleEvent(const cGwsEvent& event)
{
    if (!isCreated() || (event.surface != m_surface))
        return false;

    if (event.type == GWS_EVENT_RESIZE)
    {
        uint32 width = event.width;
        uint32 height = event.height;
        if ((width == 0) || (height == 0))
            return true;
        if ((width != m_backing->getWidth()) || (height != m_backing->getHeight()))
        {
            cRasterSurface* next = new cRasterSurface();
            try
            {
                next->createOwned(width, height, imageSurfaceFormat(), false, 4);
                // The overlapping part keeps its pixels
                uint32 keepWidth = (width < m_backing->getWidth()) ? width : m_backing->getWidth();
                uint32 keepHeight = (height < m_backing->getHeight()) ? height : m_backing->getHeight();
                next->bitBlt(0, 0, (int32)keepWidth, (int32)keepHeight, *m_backing, 0, 0);
            }
            catch (...)
            {
                delete next;
                throw;
            }
            delete m_backing;
            m_backing = next;
        }
        cGwsLibrary::invalidateSurface(m_surface, 0, 0, 0, 0);
        return true;
    }

    if (event.type == GWS_EVENT_EXPOSE)
    {
        present(cRasterRect(event.x, event.y,
                            event.x + (int32)event.width, event.y + (int32)event.height));
        return true;
    }

    return true;
}
