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

#ifndef __TBA_STL_GWS_MSCROLLBAR_H
#define __TBA_STL_GWS_MSCROLLBAR_H


/*
 * m_scrollbar.h
 *
 * Second-level of abstract scroll bar. Implement the "BLACK" things of the
 * scroll bar. (Everything but drawing and creating the buttons)
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/shape.h"
#include "GWS/point.h"
#include "GWS/wnd.h"
#include "GWS/scrollbar.h"
#include "GWS/button.h"


/*
 * class cMScrollBar
 *
 * Part of the implementation for the scroll-bar.
 * The scrollbar can be divided into 3 elements:
 *   - The up/down, left/right buttons. This button increase/decrease the scroll
 *     by one position.
 *   - The main scroll button. This is the position of the scroll bar. It doesn't
 *     implement as a button, but as a logic unit (describes by the
 *     getScrollButtonShape())
 *   - The 'dead' area which uses to page increase/decrease the scrolling.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMScrollBar : public cScrollBar
{
public:
    /*
     * create()
     *
     * When overloading this function, you must remember to call to init()
     * BEFORE creating the window!
     */


    /*
     * In order to create your own scrollbar style you should overload this
     * function and create your own drawing implementation.
     *
     * Use the 'm_position' to determine the position of the scroll bar.
     * See other variables to be use.
     *
     * virtual void onPaint(cDC & dc);
     */

    /*
     * Overload this function in order to initialize the 'm_up' button.
     * This function will be called after the main scroll ('this') will
     * be created. The function construct the object and create it as a
     * child to this window.
     * This interface doesn't determine how and where the button will be
     * constructed.
     * The destructor of the class must destroy any memory allocation.
     */
    virtual void createUpButton() = 0;

    /*
     * Overload this function in order to initialize the 'm_down' button.
     * This function will be called after the main scroll ('this') will
     * be created. The function construct the object and create it as a
     * child to this window.
     * This interface doesn't determine how and where the button will be
     * constructed.
     * The destructor of the class must destroy any memory allocation.
     */
    virtual void createDownButton() = 0;

    /*
     * Overload this function in order to initialize the 'm_left' button.
     * This function will be called after the main scroll ('this') will
     * be created. The function construct the object and create it as a
     * child to this window.
     * This interface doesn't determine how and where the button will be
     * constructed.
     * The destructor of the class must destroy any memory allocation.
     */
    virtual void createLeftButton() = 0;

    /*
     * Overload this function in order to initialize the 'm_right' button.
     * This function will be called after the main scroll ('this') will
     * be created. The function construct the object and create it as a
     * child to this window.
     * This interface doesn't determine how and where the button will be
     * constructed.
     * The destructor of the class must destroy any memory allocation.
     */
    virtual void createRightButton() = 0;

    /*
     * Returns a shape object describing the scroll button.
     */
    virtual cSmartPtr<cShape> getScrollButtonShape() = 0;

    /*
     * Update the position of the main scroll button by interval relative
     * position mouse movement.
     * For rectangle buttons the movement will be by this val.
     * For circular scrollers, more advance calculation should take place
     */
    virtual void updateScroll(const cPoint& interval) = 0;


    // Event handler

    /*
     * After the primary window created, its time to create the buttons of the
     * scroll (according to the scroll type: horizontal: left-right, vertical:
     * top-button).
     */
    virtual void onCreate();

    /*
     * Handle the button commands.
     * e.g. Left and Right buttons will scroll horizontal
     *      Up and Down buttons will scroll vertical.
     */
    virtual void onCommand(commandType command, cSmartPtr<cPackage> extra);

    /*
     * Change the scrolling position, if the main button is pressed.
     */
    virtual void onMouseMove(uint32 flags, const cPoint& point);

    /*
     * Test whether the user clicked on the scroll main button, if does the
     * dragging of the shape is entered. Otherwise the scroll is change into
     * page-jump until the position is reached.
     */
    virtual void onLButtonDown(uint32 flags, const cPoint& point);

    /*
     * Release the scroll drag.
     */
    virtual void onLButtonUp(uint32 flags, const cPoint& point);


    /* Enforce functions */

    /*
     * After a call to this function, the scrolling command will be start to send
     * to the 'parent'.
     */
    virtual void linkParent(const cWnd* parent);

    /*
     * Returns the current scrolling position
     */
    virtual guint getScrollPos() const;

    /*
     * Returns the maximum scrolling value
     */
    virtual guint getScrollMax() const;

    /*
     * Change the scrolling position.
     *
     * newValue - the new position for the scrollbar
     * shouldUpdate - should the new position be sends as an event.
     *                if the value is true then a new event will be triggered
     *                and be sent to the window, otherwise no event will be
     *                generated.
     *
     * In case the newValue is lower than 0 or the newValue is bigger than
     * maximum allowed value the position will be truncate.
     * The function sends PAINT message to the window
     */
    virtual void setScrollPos(gint newValue, bool shouldUpdate = true);

    /*
     * Change the maximum position length. If the current position is bigger
     * than 'newMax', the position will be truncate.
     * The function sends PAINT message to the window
     */
    virtual void setScrollMax(guint newMax);


protected:
    /*
     * Constructor, set up all class variables.
     */
    cMScrollBar();

    /*
     * Init the scroll bar medium implementation layer (this object).
     * Should be called in the 'create' function but before the cWnd::create
     * function called.
     *
     * flags   - The scrollbar flags, This is one (or more) of the flags in
     *           the 'ScrollBarType' typedef.
     * addition - How to increase the scrolling when the buttons are pressed.
     */
    void init(cScrollBar::ScrollBarType flags,
              gint                      horizontalAddition,
              gint                      verticalAddition,
              gint                      horizontalAdditionPage,
              gint                      verticalAdditionPage);

    /*
     * Change the drag-point and relative add it the 'interval'
     */
    void setDragPoint(const cPoint& interval);

    /* Scroll bar properties */

    // The type of the scroll bar.
    cScrollBar::ScrollBarType m_flags;

    // The maximum position of the scrollbar
    guint m_maxPosition;

    // The position of the scrollbar
    guint m_position;

    // Addition variables.
    gint m_horizontalAddition;
    gint m_horizontalAdditionPage;
    gint m_verticalAddition;
    gint m_verticalAdditionPage;

    /* Scroll bar button */

    // Is the prime button selected.
    bool m_isDrag;

    // The last position of the drag.
    cPoint m_lastDrag;

    // The window to send the notification to message
    const cWnd* m_msgWnd;
};

#endif // __TBA_STL_GWS_MSCROLLBAR_H
