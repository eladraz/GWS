/*
 * Copyright (c) 2000-2007, Elad Raz. All rights reserved.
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

#include "GWS/gwsPrecompiled.h"
/*
 * pixmapControl.cpp
 *
 * MotifStyle implementation
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/gwsdef.h"
#include "GWS/rect.h"
#include "GWS/wnd.h"
#include "GWS/display.h"
#include "GWS/pixmapControl.h"
#include "GWS/MotifStyle/pixmapControl.h"


// The name of the control
static const char GWS_MOTIF_PIXMAP_CONTROLNAME[] = "Motif Pixmap";

cMotifPixmap::cMotifPixmap() :
    m_pixmap(cDisplay()),
    m_skin(NULL),
    m_shouldScale(false)
{
}

void cMotifPixmap::create(const cDisplay&   display,
                          const cWnd*       parent,
                          cSmartPtr<cSkin>  skin,
                          const cPixmap&    pixmap,
                          const cRect&      region,
                          uint32            flags)
{
    ASSERT(skin.getPointer() != NULL);

    m_skin = skin;
    m_pixmap = pixmap;

    cRect controlRegion = region;

    if ((flags & cPixmapControl::PixmapScale) != 0)
    {
        m_shouldScale = true;
    }

    if ((flags & cPixmapControl::PixmapEnlarge) != 0)
    {
        controlRegion = cRect(controlRegion.getUpperLeft(),
                              controlRegion.getUpperLeft() +
                              cPoint(m_pixmap.getWidth() + 2,
                                     m_pixmap.getHeight() + 2));
        m_shouldScale = false;
    }

    cWnd::create(display,
                 parent,
                 GWS_MOTIF_PIXMAP_CONTROLNAME,
                 controlRegion,
                 m_skin->m_colorWindowBackground,
                 cWnd::GWS_WNDFLAGS_CHILD |
                 cWnd::GWS_WNDFLAGS_WINDOW_BORDER);
}

void cMotifPixmap::onPaint(cDC &dc)
{
    // Draws the text-control base class
    cPixmapControl::onPaint(dc);

    if (!m_shouldScale)
    {
        // Draw the pixmap
        dc.draw(0, 0, m_pixmap);
    } else
    {
        // Scale pixmap.
        dc.draw(getClientRect(), m_pixmap);
    }
}
