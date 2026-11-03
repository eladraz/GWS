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

// The first include must be macInternal.h (it includes macSystem.h, which
// loads the Apple SDK before xStl/types.h).
#include "GWS/MacOS/macInternal.h"
#include "GWS/gwsPrecompiled.h"
/*
 * mac_shapedc.mm
 *
 * macOS (CoreGraphics) implementation of cShapeDC and of the shape drawing.
 *
 * Shapes are stored as points in a cMacSimplePolygon package and drawn
 * with the CoreGraphics path API. Like Win32 Polyline()/Polygon(), the
 * polygons are drawn 1 pixel wide without anti-aliasing.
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
#include "GWS/MacOS/macInternal.h"

// The package type of cMacSimplePolygon. It has the same value as the
// Win32 polygon package, but only one OS backend is ever built.
#define PACKAGE_SHAPE_MACOS_SIMPLEPOLYGON 0x50

/*
 * The package which stores the vertices of a SimplePolygon or a
 * FilledPolygon shape (the macOS counterpart of cWindowsSimplePolygon).
 */
class cMacSimplePolygon : public cPackage
{
public:
    cMacSimplePolygon()
    {
        m_polygonPoints.setPageSize(NumberOfPagedPoints);
    }

    virtual uint32 getType() const
    {
        return PACKAGE_SHAPE_MACOS_SIMPLEPOLYGON;
    }

    // The vertices of the polygon in GWS coordinates
    cSArray<CGPoint> m_polygonPoints;

private:
    enum { NumberOfPagedPoints = 20 };
};

////////////////////////////
// cShapeDC implementation

cShapeDC::cShapeDC(cShapeDC::shapeStyle shape) :
    m_shape(shape),
    m_context(NULL)
{
    // For now, the macOS backend supports only the simple and the filled
    // polygons (like Win32).
    ASSERT((shape == cShapeDC::SimplePolygon) ||
           (shape == cShapeDC::FilledPolygon));
    m_context = cSmartPtr<cPackage>(new cMacSimplePolygon());
}

void cShapeDC::shapeNewPoint(const cPoint& point)
{
    ASSERT(m_context->getType() == PACKAGE_SHAPE_MACOS_SIMPLEPOLYGON);
    cMacSimplePolygon* context =
        (cMacSimplePolygon*)m_context.getPointer();

    CGPoint pt;
    pt.x = point.getX();
    pt.y = point.getY();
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
    ASSERT(shape.m_context->getType() == PACKAGE_SHAPE_MACOS_SIMPLEPOLYGON);
    const cMacSimplePolygon* context =
        static_cast<const cMacSimplePolygon*>(shape.m_context.getPointer());

    uint len = context->m_polygonPoints.getSize();
    if (len < 2)
        return;

    const CGPoint* points = context->m_polygonPoints.getBuffer();
    CGContextRef ctx = dc->m_context;

    CGContextSaveGState(ctx);
    CGFloat red, green, blue;
    macColorToRGB(dc->m_foreground, red, green, blue);
    CGContextSetRGBFillColor(ctx, red, green, blue, 1.0);
    CGContextSetRGBStrokeColor(ctx, red, green, blue, 1.0);
    CGContextSetLineWidth(ctx, 1.0);
    CGContextSetLineJoin(ctx, kCGLineJoinMiter);

    // Like Win32, the shape is drawn at (point - orig)
    CGContextBeginPath(ctx);
    for (uint i = 0; i < len; i++)
    {
        CGFloat x = points[i].x - origX;
        CGFloat y = points[i].y - origY;
        // Stroke through pixel centers
        if (shape.m_shape == cShapeDC::SimplePolygon)
        {
            x += 0.5;
            y += 0.5;
        }

        if (i == 0)
            CGContextMoveToPoint(ctx, x, y);
        else
            CGContextAddLineToPoint(ctx, x, y);
    }

    switch (shape.m_shape)
    {
    case cShapeDC::SimplePolygon:
        CGContextStrokePath(ctx);
        break;
    case cShapeDC::FilledPolygon:
        // Even-odd fill rule, like the ALTERNATE mode of Win32 Polygon()
        CGContextClosePath(ctx);
        CGContextEOFillPath(ctx);
        break;
    default:
        // Not ready yet!
        ASSERT(false);
    }

    CGContextRestoreGState(ctx);
}
