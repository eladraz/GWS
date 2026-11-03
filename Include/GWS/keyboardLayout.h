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

#ifndef __TBA_STL_GWS_KEYBOARD_LAYOUT_H
#define __TBA_STL_GWS_KEYBOARD_LAYOUT_H

/*
 * keyboardLayout.h
 *
 * Handle keyboard layout
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"

/*
 *
 *
 * Author: Elad Raz <e@eladraz.com>
 *            2008
 */
class cKeyboardLayout
{
public:
    typedef enum
    {
        GWS_LANG_ENGLISH = 0,
        GWS_LANG_HEBREW = 0,
    } langauges;

    /*
     *
     */
    cKeyboardLayout();

    /*
     * Return the code name of this language
     */
    langauges getLanguageCode() const;

    /*
     * Return true if this keyboard is left to right keyboard.
     * Return false if this keyboard is right to left keyboard.
     */
    bool isLeftToRightKeyboard();

    /*
     * Return the current keyboard layout of the operating system
     */
    static cKeyboardLayout getCurrentLayout();

    /*
     * Set the current OS layout into new 'keyboard'.
     *
     * Return true if the function succeeded
     */
    static bool setCurrentLayout(const cKeyboardLayout& keyboard);
};

#endif // __TBA_STL_GWS_KEYBOARD_LAYOUT_H
