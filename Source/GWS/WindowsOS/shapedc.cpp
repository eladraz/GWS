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

/*
 * shapedc.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include <windows.h>
#include <windef.h>

#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "xStl/except/assert.h"
#include "GWS/display.h"
#include "GWS/point.h"
#include "GWS/dcOs.h"
#include "GWS/color.h"
#include "GWS/shapedc.h"
#include "GWS/WindowsOS/h_wnd.h"
#include "GWS/WindowsOS/h_dc.h"
#include "GWS/WindowsOS/shapes.h"

////////////////////////////
// cShapeDC implementation

cShapeDC::cShapeDC(cShapeDC::shapeStyle shape) :
    m_shape(shape),
    m_context(NULL)
{
    // For now, the windows OS supports only the simple and the filled polygons.
    ASSERT((shape == cShapeDC::SimplePolygon) ||
           (shape == cShapeDC::FilledPolygon));
    m_context = cSmartPtr<cPackage>(new cWindowsSimplePolygon());
}

void cShapeDC::shapeNewPoint(const cPoint& point)
{
    ASSERT(m_context->getType() == PACKAGE_SHAPE_WIN32_SIMPLEPOLYGON);
    cWindowsSimplePolygon* context = static_cast<cWindowsSimplePolygon*>(m_context.getPointer());
    POINT pt;
    pt.x = point.getX();
    pt.y = point.getY();
    // Append the points to the array of vertices
    context->m_polygonPoints.append(pt);
}
