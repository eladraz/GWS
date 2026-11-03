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
 * CircleWnd.cpp
 *
 * The viewport which draws two big triangles, used by the TestViewport
 * application.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/skin.h"
#include "GWS/wnd.h"
#include "GWS/dc.h"
#include "GWS/view.h"
#include "GWS/color.h"
#include "GWS/shapedc.h"

#include "CircleWnd.h"

void cCircleWnd::onCreate()
{
    // Change the viewport size to 1200x1200
    changeViewportSize(1200, 1200);
}

void cCircleWnd::onPaint(cDC& dc)
{
    // Invoke the previous paint method
    cView::onPaint(dc);

    cShapeDC filledTriangle(cShapeDC::FilledPolygon);
    cShapeDC nonFilledTriangle(cShapeDC::SimplePolygon);

    // Setup the points
    filledTriangle.shapeNewPoint(cPoint(600,200));
    filledTriangle.shapeNewPoint(cPoint(1000,1000));
    filledTriangle.shapeNewPoint(cPoint(200,1000));
    filledTriangle.shapeNewPoint(cPoint(600,200));

    nonFilledTriangle.shapeNewPoint(cPoint(600,200));
    nonFilledTriangle.shapeNewPoint(cPoint(1000,1000));
    nonFilledTriangle.shapeNewPoint(cPoint(200,1000));
    nonFilledTriangle.shapeNewPoint(cPoint(600,200));

    // Invoke a simple paint method.
    dc.setForegroundColor(cColor(255,0,0)); // Red
    dc.drawShape(filledTriangle);
    dc.setForegroundColor(cColor(0,0,0)); // Black
    dc.drawShape(nonFilledTriangle);
}

guint cCircleWnd::getScrollWidth() const
{
    return ScrollWidth;
}

guint cCircleWnd::getScrollPageWidth() const
{
    return ScrollPageWidth;
}

guint cCircleWnd::getScrollHeight() const
{
    return ScrollHeight;
}

guint cCircleWnd::getScrollPageHeight() const
{
    return ScrollPageHeight;
}
