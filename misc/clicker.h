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

#ifndef __TBA_STL_CLICKER_H
#define __TBA_STL_CLICKER_H

/*
 * clicker.h
 *
 * The clicker header file define the macro MAKE_CLICKER_FUNCTIONS macro,
 * This macro handles the virtual left-button-down, left-button-up and
 * sends 'onClick', 'onDblClick()' messages
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/os/os.h"
#include "xStl/os/osdef.h"
#include "GWS/gwsdef.h"
#include "GWS/point.h"

enum { DefaultClickError = 7 };

/*
 * MAKE_CLICKER_FUNCTIONS(onClick, onDblClick, distance)
 *
 * Transform a cWnd based class into clickable events class.
 *
 * distance - The number of pixel for the user error. The default value
 *            Should be DefaultClickError.
 *
 * Implements the following public functions:
 *      virtual void onLButtonDown(uint32 flags, const cPoint& point);
 *      virtual void onLButtonUp(uint32 flags, const cPoint& point);
 *
 * The macro should be declare within cWnd class.
 * The prototype of the callback functions are:
 *
 *    // Called when the user clicked over a point
 *    void onClick(uint32 flags, const cPoint& point)
 *
 *    // Called when the user double-clicked over a point
 *    void onDblClick(uint32 flags, const cPoint& point)
 *
 * The implementation stores a timeout and a mouse position values which
 * indicate the time and the user actions in order to decied what action
 * to commit.
 *
 * The macro uses the following names within the class namespace:
 *    private class ClickMacroInformationClass;
 *    private ClickMacroInformationClass m_clickMacroInformationClass;
 *    public virtual void onLButtonDown(uint32 flags, const cPoint& point)
 *    public virtual void onLButtonUp(uint32 flags, const cPoint& point)
 *    public virtual void onMouseMove(uint32 flags, const cPoint& point)
 *
 * See cListbox for example.
 *
 * Author: Elad Raz (T.B.A.)
 */
#define MAKE_CLICKER_FUNCTIONS(onClick, onDblClick, distance) \
    CLICKER_MAIN_BODY();                                      \
    CLICKER_LEFT_BUTTON_DOWN({});                             \
    CLICKER_LEFT_BUTTON_UP({}, onClick, distance)             \
    CLICKER_MOUSE_MOVE({}, distance);


/*
 * The same as the previous macro, but its dispatch the onLButtonDown callback
 * into new function
 *
 * Author: Elad Raz (T.B.A.)
 */
#define MAKE_CLICKER_FUNCTIONS_LDCALL(onClick, onDblClick, distance, leftCallback) \
    CLICKER_MAIN_BODY();                                      \
    CLICKER_LEFT_BUTTON_DOWN(leftCallback(flags, point));     \
    CLICKER_LEFT_BUTTON_UP({}, onClick, distance)             \
    CLICKER_MOUSE_MOVE({}, distance);


/*
 * class ClickMacroInformationClass
 *
 * The information for the clicker macro store in this class.
 *
 * The class has two reasons:
 *   1. Sepeare the name space
 *   2. Provide a default constructor.
 *
 * The class contains the following members:
 *   m_lastPosition - The postion which the user lower the left button
 *   m_isDown       - The state of the mouse left button
 *   m_downTime     - Stores the time when the user was first start to commit
 *                    the double click action.
 *
 * Author: Elad Raz (T.B.A.)
 */
#define CLICKER_MAIN_BODY()                                                     \
private:                                                                        \
    class ClickMacroInformationClass {                                          \
    public:                                                                     \
        ClickMacroInformationClass() : m_isDown(false), m_downTime(0) {};       \
        cPoint     m_lastPosition;                                              \
        bool       m_isDown;                                                    \
        systemTime m_downTime;                                                  \
    };                                                                          \
    ClickMacroInformationClass m_clickMacroInformationClass;

/*
 * onLButtonDown
 *
 * Handles the left-button pressed. Store the position and set up the
 * mouse state.
 */
#define CLICKER_LEFT_BUTTON_DOWN(callback)                                      \
public:                                                                         \
    virtual void onLButtonDown(uint32 flags, const cPoint& point)               \
    {                                                                           \
        m_clickMacroInformationClass.m_isDown = true;                           \
        m_clickMacroInformationClass.m_lastPosition = point;                    \
        callback;                                                               \
    }

/*
 * onLButtonUp
 *
 * Handles the left-button un-pressed. Check the position and the mode
 * and generate click or double-clicked event.
 */
#define CLICKER_LEFT_BUTTON_UP(callback, onClick, distance)                     \
public:                                                                         \
    virtual void onLButtonUp(uint32 flags, const cPoint& point)                 \
    {                                                                           \
        if (m_clickMacroInformationClass.m_isDown)                              \
        {                                                                       \
            if (cPoint::getDistance(point,                                      \
                      m_clickMacroInformationClass.m_lastPosition) < distance)  \
            {                                                                   \
                onClick(flags, point);                                          \
                m_clickMacroInformationClass.m_isDown = false;                  \
            }                                                                   \
        }                                                                       \
        callback;                                                               \
    }                                                                           \

/*
 * onMouseMove
 *
 * Handles the mouse-move. Reset the clickable settings according to the
 * allowed error range
 */
#define CLICKER_MOUSE_MOVE(callback, distance)                                  \
public:                                                                         \
    virtual void onMouseMove(uint32 flags, const cPoint& point)                 \
    {                                                                           \
        if (m_clickMacroInformationClass.m_isDown)                              \
        {                                                                       \
            if (cPoint::getDistance(point,                                      \
                      m_clickMacroInformationClass.m_lastPosition) >= distance) \
            {                                                                   \
                m_clickMacroInformationClass.m_isDown = false;                  \
            }                                                                   \
        }                                                                       \
        callback;                                                               \
    }

#endif // __TBA_STL_CLICKER_H
