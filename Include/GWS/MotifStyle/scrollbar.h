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

#ifndef __TBA_STL_GWS_MOTIF_SCROLLBAR_H
#define __TBA_STL_GWS_MOTIF_SCROLLBAR_H


/*
 * scrollbar.h
 *
 * Motif scroll bar implementation. The complete set for the scroll bar
 * implementation.
 *
 * Author: Elad Raz <e@eladraz.com>
 */


#include "xStl/types.h"
#include "xStl/data/array.h"
#include "GWS/gwsdef.h"
#include "GWS/scrollbar.h"
#include "GWS/shape.h"
#include "GWS/point.h"
#include "GWS/ControlsImpl/m_scrollbar.h"
#include "GWS/MotifStyle/scrollbarButtons.h"


/*
 * class cMotifScrollBar
 *
 * Implementation of the Motif graphic system. Implement the drawing and the
 * creation of the buttons of the scrollbar.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMotifScrollBar : public cMScrollBar
{
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    /*
     * Constructor.
     */
    cMotifScrollBar();

    /*
     * Virtual destructor. Frees the buttons memory
     */
    virtual ~cMotifScrollBar();

    /*
     * Creates a scrollbar control inside the parent. The parent will not receive
     * any notification from the scrolling until the 'linkParent()' will be called.
     *
     * display - The display to be use.
     * parent  - The parent window where the scroll will be created. Although
     *           some graphic system will allow to create a scroll by itself
     *           (without a parent), we strongly recommend to pass a non-NULL
     *           value.
     * skin    - The skin of the scroll. Used to determine variable for the
     *           scroll. Notice that the skin type must be working with the
     *           scroll type.
     * region  - The region where the scroll will be created at.
     * flags   - The scrollbar flags, This is one (or more) of the flags in
     *           the 'ScrollBarType' typedef.
     * addition - How to increase the scrolling when the buttons are pressed.
     */
    virtual void create(const cDisplay&  display,
                        const cWnd*      parent,
                        cSmartPtr<cSkin> skin,
                        const cRect&     region,
                        cScrollBar::ScrollBarType flags,
                        gint horizontalAddition = cScrollBar::ScrollbarDefaultIncreaseHorizontal,
                        gint verticalAddition    = cScrollBar::ScrollbarDefaultIncreaseVertical,
                        gint horizontalAdditionPage = cScrollBar::ScrollbarDefaultIncreaseHorizontalPage,
                        gint verticalAdditionPage    = cScrollBar::ScrollbarDefaultIncreaseVerticalPage);

    /*
     * In order to create your own scrollbar style you should overload this
     * function and create your own drawing implementation.
     * Use the 'm_position' to determine the position of the scroll bar.
     * See other variables to be use.
     * Draw the scroll-bar background and the middle scroller
     *
     * dc - The device context to be use for the drawing.
     */
    virtual void onPaint(cDC &dc);

    /*
     * Returns a shape object describing the scroll button.
     */
    virtual cSmartPtr<cShape> getScrollButtonShape();

    /*
     * Updates the position of the main scroll button by interval relative
     * position mouse movement.
     * For rectangle buttons the movement will be by this val.
     * For circular scrollers, more advance calculation should take place
     *
     * Update the scroll bar, when the user drag the scrolling.
     */
    virtual void updateScroll(const cPoint& interval);

    /*
     * Overload this function in order to initialize the 'm_up' button.
     * This function will be called after the main scroll ('this') will
     * be created. The function construct the object and create it as a
     * child to this window.
     * This interface doesn't determine how and where the button will be
     * constructed.
     * The destructor of the class must destroy any memory allocation.
     */
    virtual void createUpButton();

    /*
     * Overload this function in order to initialize the 'm_down' button.
     * This function will be called after the main scroll ('this') will
     * be created. The function construct the object and create it as a
     * child to this window.
     * This interface doesn't determine how and where the button will be
     * constructed.
     * The destructor of the class must destroy any memory allocation.
     */
    virtual void createDownButton();

    /*
     * Overload this function in order to initialize the 'm_left' button.
     * This function will be called after the main scroll ('this') will
     * be created. The function construct the object and create it as a
     * child to this window.
     * This interface doesn't determine how and where the button will be
     * constructed.
     * The destructor of the class must destroy any memory allocation.
     */
    virtual void createLeftButton();

    /*
     * Overload this function in order to initialize the 'm_right' button.
     * This function will be called after the main scroll ('this') will
     * be created. The function construct the object and create it as a
     * child to this window.
     * This interface doesn't determine how and where the button will be
     * constructed.
     * The destructor of the class must destroy any memory allocation.
     */
    virtual void createRightButton();

    /*
     * Change the scrolling position. Exception will be sent if the position
     * is bigger than 'max'
     */
    virtual void setScrollPos(gint newValue, bool shouldUpdate = true);

    /*
     * Change the maximum position length. If the current position is bigger
     * than 'newMax', the position will be truncate.
     */
    virtual void setScrollMax(guint newMax);

private:
    /*
     * Returns the rectangle for the middle button.
     */
    cRect getScrollButtonRect();

    /*
     * Returns the client rect for the scroll-bar - without the buttons.
     */
    cRect getScrollRegion();

    /*
     * Return the drawable length of the scroll-bar.
     * This function should be improved so the log of the input will be in used.
     *
     * drawMax - The height/width of the scroll
     * addition - The steps of the scroll bar
     */
    guint getScrollWidth(guint drawMax, guint addition);

    // The skin to be used.
    cSmartPtr<cSkin> m_skin;

    // The left button
    cMotifStyleScrollBarButton *m_leftButton;

    // The right button
    cMotifStyleScrollBarButton *m_rightButton;

    // The up button
    cMotifStyleScrollBarButton *m_upButton;

    // The down button
    cMotifStyleScrollBarButton *m_downButton;

    // The relative diff position for the scroll.
    gint m_dx;
    gint m_dy;
};

#endif // __TBA_STL_GWS_MOTIF_SCROLLBAR_H
