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

#ifndef __TBA_STL_GWS_MDRAGABLE_H
#define __TBA_STL_GWS_MDRAGABLE_H

/*
 * m_dragable.h
 *
 * Declare the first level implementation of control which are in some part
 * draggable. Draggable control are control which part (or all) of them can be
 * clicked and while the mouse is pressed move with the mouse position.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "GWS/wnd.h"
#include "GWS/gwsdef.h"
#include "GWS/point.h"

/*
 * class cDragable
 *
 * The implementation of the draggable should be divided into the following
 * window handling function. The draggable control implementation should
 * call these functions according to the control style.
 *   Left-button-down: Should be called when the user receive onLButtonDown
 *                     over the part of the control which is draggable.
 *                     The function 'handleLeftButtonDown' should be called
 *                     as the first handler. In case the function returns
 *                     'true' the control handler should stop handling.
 *   Left-button-up:   Should always be called.
 *                     The function 'handleLeftButtonUp' should be called
 *                     as the first handler. In case the function returns
 *                     'true' the control handler should stop handling.
 *   Mouse-move:       Should always be called.
 *                     The function 'handleMouseMove' should be called
 *                     as the first handler. In case the function returns
 *                     'true' the control handler should stop handling.
 *
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cDragable
{
public:
    /*
     * Default constructor.
     */
    cDragable();

    /*
     * The constructor of the draggable. Change the window object of the
     * draggable control. Should be called within the component construct
     * object with the '(cWnd*)this'
     *
     * parent - The object to be monitored.
     */
    void setParent(cWnd* parent);

protected:
    /*
     * Handles the left button down message. This command is the logical
     * command of 'start-dragging'. It's should be called after some
     * filtering by the window-control handler do decided whether the
     * location of the mouse is a draggable area.
     *
     * The function 'handleLeftButtonDown' should be called as the first
     * handler. In case the function returns 'true' the control handler
     * should stop handling.
     *
     * position - The mouse position when the left-button was pressed.
     *
     * Return the handling status. True means that the draggable operation
     *  was handled. False means that the message is not for the draggable
     *  component.
     */
    bool handleLeftButtonDown(const cPoint& position);

    /*
     * Handles the left button up message. When the control is in drag mode
     * this action means that the dragging should be end.
     *
     * The function 'handleLeftButtonUp' should be called as the first
     * handler. In case the function returns 'true' the control handler
     * should stop handling.
     *
     * position - The mouse position when the left-button was pressed.
     *
     * Return the handling status. True means that the draggable operation
     *  was handled. False means that the message is not for the draggable
     *  component.
     */
    bool handleLeftButtonUp(const cPoint& position);

    /*
     * Handles the mouse-move message. When the control is in drag mode
     * this action means that the window (or control) should be move
     * according to the relative changes of the mouse position.
     *
     * The function 'handleLeftButtonUp' should be called as the first
     * handler. In case the function returns 'true' the control handler
     * should stop handling.
     *
     * position - The mouse position when the left-button was pressed.
     *
     * Return the handling status. True means that the draggable operation
     *  was handled. False means that the message is not for the draggable
     *  component.
     */
    bool handleMouseMove(const cPoint& position);

private:
    /*
     * Deny operator = and copy-constructor.
     */
    cDragable(const cDragable& other);
    cDragable& operator = (const cDragable& other);

    // The state of the drag
    bool m_isDrag;

    // The position of the drag point
    cPoint m_lastPosition;

    // The window object
    cWnd* m_parent;
};

#endif // __TBA_STL_GWS_MDRAGABLE_H
