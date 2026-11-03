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

#ifndef __TBA_STL_GWS_SHAPE_DC_H
#define __TBA_STL_GWS_SHAPE_DC_H

/*
 * shapedc.h
 *
 * Defines the cShapeDC class which is an helper class for DC objects in order
 * to draw complex shapes.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/point.h"
#include "GWS/color.h"

/*
 * Defines the shape class. This class is not thread-safe. After constructing
 * this class a serious calls to the shape functions must be invoke in order
 * to describe the shape. When the class is ready to be draw a call to
 * cDC::drawShape() is in order.
 *
 * NOTE:
 *   This class is not thread-safe and must be locked if a multiple thread uses
 *   the same shape-dc. (If so, you got a problem dode...)
 *
 * Usage:
 *
 *  class myWindow : public cView { ... cShapeDC m_circle; };
 *
 *  myWindow::myWindow() :
 *      m_circle(cShapeDC::SimplePolygon)
 *  {
 *      for (uint i = 0; i < 360; i++)
 *      {
 *         m_circle.shapeNewPoint(cPoint(cos(pieAngle(i)) * radius + startX,
 *                                       sin(pieAngle(i)) * radius + startY));
 *      }
 *  }
 *
 *  void myWindow::onPaint(cDC& dc)
 *  {
 *      dc.drawShape(m_circle);
 *  }
 *
 *
 * NOTE:
 *   This interface is implemented by the graphics-specific code since its depends
 *   over the cDcOS in order to store the internal shape information.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cShapeDC
{
public:
    /*
     * The different shapes which the GWS device-context system supported
     */
    enum shapeStyle {
        // A simple polygon (not filled)
        SimplePolygon = 0,
        // A filled polygon
        FilledPolygon = 1,
        // A bezier curve
        //BezierPolygon = 2,
        // A gradient-polygon
        //GradientPolygon = 3
    };

    /*
     * Constructor. Init the shape to be one of the shapes for the GWS system.
     * See cShapeDC::shapeStyle.
     *
     * shape - The shape for this object
     */
    cShapeDC(shapeStyle shape);

    /*
     * Append a point to the shape. Applies for all shapes.
     *
     * point - The new marker for the shape.
     */
    void shapeNewPoint(const cPoint& point);

    /*
     * Change the current point - the point which given at the last call for
     * shapeNewPoint() function, color.
     * This function works only for 'GradientPolygon' polygon.
     *
     * color - The new color for the polygon point.
     */
    //void shapePointColor(const cColor& color);

    /*
     * Change the attribute of the point.
     */
    // TODO: void shapeChangeAttribute();

private:
    /*
     * Deny copy-constructor and operator =
     */
    cShapeDC(const cShapeDC& other);
    cShapeDC& operator = (const cShapeDC& other);

    // Only the implementation of cShapeDC and cDcOS can access the private
    // members of the shape
    friend class cDcOs;

    // The shape of the object
    shapeStyle m_shape;
    // The package for the implementation class
    cSmartPtr<cPackage> m_context;
};

#endif // __TBA_STL_GWS_SHAPE_DC_H
