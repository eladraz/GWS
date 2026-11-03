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
 * m_dragable.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/except/assert.h"
#include "GWS/wnd.h"
#include "GWS/gwsdef.h"
#include "GWS/point.h"
#include "GWS/ControlsImpl/m_dragable.h"

cDragable::cDragable() :
    m_isDrag(false),
    m_parent(NULL)
{
}

void cDragable::setParent(cWnd* parent)
{
    m_parent = parent;
    ASSERT(m_parent != NULL);
}


bool cDragable::handleLeftButtonDown(const cPoint& position)
{
    ASSERT(m_parent != NULL);
    ASSERT_MSG(!m_isDrag, XSTL_STRING("There is an error with the window manager!"));

    // Setup the drag point
    m_isDrag = true;
    m_lastPosition = position;

    // Start grabbing the mouse messages
    m_parent->grabMouse();

    // The message is handled.
    return true;
}

bool cDragable::handleLeftButtonUp(const cPoint& position)
{
    ASSERT(m_parent != NULL);

    if (!m_isDrag)
        return false;

    // Stop the grabbing
    m_isDrag = false;
    m_parent->releaseGrab();
    return true;
}

bool cDragable::handleMouseMove(const cPoint& position)
{
    ASSERT(m_parent != NULL);

    if (!m_isDrag)
        return false;

    cRect rect = m_parent->getWindowRect();

    cPoint pos = rect.getUpperLeft() - (m_lastPosition - position);

    m_parent->setWindowRect(cRect(pos,
                                  pos + cPoint(rect.getWidth(),
                                               rect.getHeight())));

    // Move the anchor, otherwise the window keeps accumulating the distance
    // from the initial click point on every mouse move.
    m_lastPosition = position;

    // The function is handled
    return true;
}
