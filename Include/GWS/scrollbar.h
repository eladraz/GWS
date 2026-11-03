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

#ifndef __TBA_STL_GWS_SCROLLBAR_H
#define __TBA_STL_GWS_SCROLLBAR_H

/*
 * scrollbar.h
 *
 * Define the abstract class for scrollbar's. Scrollbar can be either horizontal
 * scrollbar or vertical scroll.
 * The implementation of the scroll-bar defines it's type.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/display.h"
#include "GWS/skin.h"
#include "GWS/wnd.h"

/*
 * class cScrollBar
 *
 * The interface of the scroll bar. The scrollbar is a position inside a variable
 * length of 0..max.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cScrollBar : public cWnd
{
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    /*
     * The type of the scroll bar. So far the scroll bar can be either horizontal
     * or vertical.
     */
    typedef enum {
        // The scroll bar is horizontal
        ScrollbarHorizontal = 0,
        // The scroll bar is vertical
        ScrollbarVertical   = 1
    } ScrollBarType;

    /*
     * The default scroll increasement by clicking the button or clicking the
     * 'page' increasement.
     */
    enum {
        // The vertical increment by clicking the button
        ScrollbarDefaultIncreaseVertical       = 1,
        // The horizontal increment by clicking the button
        ScrollbarDefaultIncreaseHorizontal     = 1,
        // The vertical increment by clicking page
        ScrollbarDefaultIncreaseVerticalPage   = 5,
        // The horizontal increment by clicking page
        ScrollbarDefaultIncreaseHorizontalPage = 5
    };

    // This is the scroll-box flags, now it's equal to zero (HORIZONTAL)!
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
                        ScrollBarType    flags,
                        gint horizontalAddition = ScrollbarDefaultIncreaseHorizontal,
                        gint verticalAddition    = ScrollbarDefaultIncreaseVertical,
                        gint horizontalAdditionPage = ScrollbarDefaultIncreaseHorizontalPage,
                        gint verticalAdditionPage    = ScrollbarDefaultIncreaseVerticalPage) = 0;

    /*
     * After a call to this function, the scrolling command will be start to send
     * to the 'parent'.
     */
    virtual void linkParent(const cWnd* parent) = 0;

    // Functions to be done

    /*
     * Returns the current scrolling position
     */
    virtual guint getScrollPos() const = 0;

    /*
     * Returns the maximum scrolling value
     */
    virtual guint getScrollMax() const = 0;

    /*
     * Change the scrolling position.
     *
     * newValue - the new position for the scrollbar
     * shouldUpdate - should the new position be sends as an event.
     *                if the value is true then a new event will be triggered
     *                and be send to the window, otherwise no event will be
     *                generated.
     *
     * In case the newValue is lower than 0 or the newValue is bigger than
     * maximum allowed value the position will be truncate.
     * The function sends PAINT message to the window
     */
    virtual void setScrollPos(gint newValue, bool shouldUpdate = true) = 0;

    /*
     * Change the maximum position length. If the current position is bigger
     * than 'newMax', the position will be truncate.
     */
    virtual void setScrollMax(guint newMax) = 0;
};

#endif // __TBA_STL_GWS_SCROLLBAR_H
