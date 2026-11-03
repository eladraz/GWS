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
 * scrollbarButtons.cpp
 *
 * MotifStyle implementation
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "GWS/dc.h"
#include "GWS/shapedc.h"
#include "GWS/MotifStyle/scrollbarButtons.h"

static const char GWS_MOTIF_SCROLLBUTTON_NAME[] = "";


void cMotifStyleScrollBarButton::create(const cDisplay&     display,
                                        const cWnd*         parent,
                                        cSmartPtr<cSkin>    skin,
                                        MotifScrollsArrows  type,
                                        const cRect&        region,
                                        cWnd::WindowFlags   flags,
                                        commandType         command,
                                        cSmartPtr<cPackage> extra)
{
    m_type = type;
    cMotifStyleButton::create(display,
                              parent,
                              skin,
                              GWS_MOTIF_SCROLLBUTTON_NAME,
                              region,
                              GWS_WNDFLAGS_CHILD | GWS_WNDFLAGS_WINDOW_BORDER,
                              command,
                              extra);
}

void cMotifStyleScrollBarButton::onPaint(cDC &dc)
{
    cMotifStyleButton::onPaint(dc);

    cRect windowRect = getClientRect();

    /* Select to MOTIF-STYLE skin preference font and colors */
    guint width  = windowRect.getWidth();
    guint height = windowRect.getHeight();

    /* Compute the position of triangle*/
    guint smallPortion;
    guint leftPortion;
    guint bigPortion;

    bigPortion = smallPortion = leftPortion = 0;
    if ((m_type == ArrowUp) || (m_type == ArrowDown))
    {
        bigPortion = height >> 2;
        //smallPortion = bigPortion >> 1;
          smallPortion = bigPortion;
        leftPortion = width >> 2;
    }
    if ((m_type == ArrowLeft) || (m_type == ArrowRight))
    {
        bigPortion = width >> 2;
        //smallPortion = bigPortion >> 1;
          smallPortion = bigPortion;
        leftPortion = height >> 2;
    }

    // Calculate the center position
    guint x = width  >> 1;
    guint y = height >> 1;

    cShapeDC arrow(cShapeDC::SimplePolygon);

    /* Draw the text of the button */
    switch (m_type)
    {
    case ArrowUp:
            arrow.shapeNewPoint(cPoint(x, y - bigPortion));
            arrow.shapeNewPoint(cPoint(x - leftPortion, y + smallPortion));
            arrow.shapeNewPoint(cPoint(x + leftPortion, y + smallPortion));
            arrow.shapeNewPoint(cPoint(x, y - bigPortion));
        break;
    case ArrowDown:
            arrow.shapeNewPoint(cPoint(x, y + bigPortion));
            arrow.shapeNewPoint(cPoint(x - leftPortion, y - smallPortion));
            arrow.shapeNewPoint(cPoint(x + leftPortion, y - smallPortion));
            arrow.shapeNewPoint(cPoint(x, y + bigPortion));
        break;
    case ArrowLeft:
            arrow.shapeNewPoint(cPoint(x - bigPortion, y));
            arrow.shapeNewPoint(cPoint(x + smallPortion, y - leftPortion));
            arrow.shapeNewPoint(cPoint(x + smallPortion, y + leftPortion));
            arrow.shapeNewPoint(cPoint(x - bigPortion, y));
        break;
    case ArrowRight:
            arrow.shapeNewPoint(cPoint(x + bigPortion, y));
            arrow.shapeNewPoint(cPoint(x - smallPortion, y - leftPortion));
            arrow.shapeNewPoint(cPoint(x - smallPortion, y + leftPortion));
            arrow.shapeNewPoint(cPoint(x + bigPortion, y));
        break;
    }

    dc.drawShape(arrow);
}
