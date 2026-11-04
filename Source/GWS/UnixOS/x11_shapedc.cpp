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

#include "GWS/UnixOS/x11Internal.h"
#include "GWS/gwsPrecompiled.h"
/*
 * x11_shapedc.cpp
 *
 * X11 (Xlib core protocol) implementation of cShapeDC and of the shape
 * drawing. Shapes are stored as XPoint vertices. Like the macOS backend
 * (MacOS/mac_shapedc.mm) and Win32 Polyline()/Polygon(), a SimplePolygon is
 * an open 1 pixel polyline, and a FilledPolygon is filled with the even-odd
 * rule (the ALTERNATE mode of Polygon()). Points are drawn at (point - orig).
 *
 * X core coordinates are 16 bit: points outside of that range are clamped.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "xStl/except/assert.h"
#include "xStl/data/sarray.h"
#include "GWS/gwsdef.h"
#include "GWS/package.h"
#include "GWS/display.h"
#include "GWS/point.h"
#include "GWS/color.h"
#include "GWS/dcOs.h"
#include "GWS/shapedc.h"

// The package type of cX11SimplePolygon. It has the same value as the
// Win32 and macOS polygon packages, but only one OS backend is ever built.
#define PACKAGE_SHAPE_X11_SIMPLEPOLYGON 0x50

/*
 * Clamps a coordinate to the 16 bit range of X core coordinates.
 */
static short x11ClampCoordinate(long value)
{
    if (value < -32768)
        return -32768;
    if (value > 32767)
        return 32767;
    return (short)value;
}

/*
 * The package which stores the vertices of a SimplePolygon or a
 * FilledPolygon shape (the X11 counterpart of cMacSimplePolygon).
 */
class cX11SimplePolygon : public cPackage
{
public:
    cX11SimplePolygon()
    {
        m_polygonPoints.setPageSize(NumberOfPagedPoints);
    }

    virtual uint32 getType() const
    {
        return PACKAGE_SHAPE_X11_SIMPLEPOLYGON;
    }

    // The vertices of the polygon in GWS coordinates
    cSArray<XPoint> m_polygonPoints;

private:
    enum { NumberOfPagedPoints = 20 };
};

////////////////////////////
// cShapeDC implementation

cShapeDC::cShapeDC(cShapeDC::shapeStyle shape) :
    m_shape(shape),
    m_context(NULL)
{
    // For now, the X11 backend supports only the simple and the filled
    // polygons (like Win32 and macOS).
    ASSERT((shape == cShapeDC::SimplePolygon) ||
           (shape == cShapeDC::FilledPolygon));
    m_context = cSmartPtr<cPackage>(new cX11SimplePolygon());
}

void cShapeDC::shapeNewPoint(const cPoint& point)
{
    ASSERT(m_context->getType() == PACKAGE_SHAPE_X11_SIMPLEPOLYGON);
    cX11SimplePolygon* context =
        (cX11SimplePolygon*)m_context.getPointer();

    XPoint pt;
    pt.x = x11ClampCoordinate(point.getX());
    pt.y = x11ClampCoordinate(point.getY());
    // Append the point to the array of vertices
    context->m_polygonPoints.append(pt);
}

////////////////////////////
// cDcOs::drawShape

void cDcOs::drawShape(const cDisplay& display,
                      H_WND window,
                      H_DC  dc,
                      const cShapeDC& shape,
                      gint  origX,
                      gint  origY)
{
    // Test for downcast
    ASSERT(shape.m_context->getType() == PACKAGE_SHAPE_X11_SIMPLEPOLYGON);
    const cX11SimplePolygon* context =
        static_cast<const cX11SimplePolygon*>(shape.m_context.getPointer());

    uint len = context->m_polygonPoints.getSize();
    if (len < 2)
        return;

    // Like Win32, the shape is drawn at (point - orig)
    const XPoint* source = context->m_polygonPoints.getBuffer();
    cSArray<XPoint> points;
    for (uint i = 0; i < len; i++)
    {
        XPoint pt;
        pt.x = x11ClampCoordinate((long)source[i].x - origX);
        pt.y = x11ClampCoordinate((long)source[i].y - origY);
        points.append(pt);
    }

    Display* x11 = x11GetDisplay().m_display;
    XSetForeground(x11, dc->m_gc, x11ColorToPixel(dc->m_foreground));

    switch (shape.m_shape)
    {
    case cShapeDC::SimplePolygon:
        XDrawLines(x11, dc->m_drawable, dc->m_gc,
                   points.getBuffer(), (int)len, CoordModeOrigin);
        break;
    case cShapeDC::FilledPolygon:
        // Even-odd fill rule, like the ALTERNATE mode of Win32 Polygon()
        XSetFillRule(x11, dc->m_gc, EvenOddRule);
        XFillPolygon(x11, dc->m_drawable, dc->m_gc,
                     points.getBuffer(), (int)len, Complex, CoordModeOrigin);
        break;
    default:
        // Not ready yet!
        ASSERT(false);
    }
}
