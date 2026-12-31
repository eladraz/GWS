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

#ifndef __TBA_STL_GWS_KEYCODE_H
#define __TBA_STL_GWS_KEYCODE_H


/**
 * @file keycode.h
 * @brief Keyboard input codes and text classification.
 *
 * This file describes the GWS - 'Character' data-struct. The character
 * is the data-type for describing character that was entered via the
 * keyboard. The character can be english letter, hebrew letter, arab
 * letter (or whatever, depending in the operation system).
 * It can be also special character pressed in the keyboard, such as
 * left, right, backspace, delete, F1, F2.. keys, 'NewEmail' etc.
 * The application should identify the different characters.
 *
 * The class doesn't specify the language keys, but it's specify function
 * to isolate the normal text characters.
 *
 * The keys however must support the ANSI standard for American code.
 *
 * TODO: Convert this file to fully support in Unicode...
 *
 * @author Elad Raz
 */
#include "xStl/types.h"
#include "xStl/data/char.h"

/*
 * The data-type for the 'character'
 *
 * Author: Elad Raz <e@eladraz.com>
 */
typedef uint16 gchar;

/*
 * class cKeyCode
 *
 * Public function for keys identify.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cKeyCode
{
public:
    /*
     * Returns true if the character is any language character and not
     * function keys (such as TAB, Enter, left,right, FX-keys).
     * Space, however, is a character.
     */
    static bool isCharacter(gchar ch);

    /*
     * Translate between graphic character into cString character.
     * For non-unicode system and character will be return as '?'
     */
    static character translate(gchar ch);
};


/*
 * Special characters.
 */
#define GWS_VK_BACK           0x0008
#define GWS_VK_TAB            0x0009
#define GWS_VK_RETURN         0x000D
#define GWS_VK_ESCAPE         0x001B
#define GWS_VK_SPACE          0x0020


/*
#define GWS_VK_PAUSE          0x13
#define GWS_VK_CAPITAL        0x14
*/

/*
 * Special key codes
 */
#define GWS_VK_SHIFT          0xFF10
#define GWS_VK_CONTROL        0xFF11
#define GWS_VK_ALT            0xFF12  // Also called menu
#define GWS_VK_LEFT           0xFF25
#define GWS_VK_UP             0xFF26
#define GWS_VK_RIGHT          0xFF27
#define GWS_VK_DOWN           0xFF28
#define GWS_VK_DELETE         0xFF2E
#define GWS_VK_PAGEUP         0xFF21
#define GWS_VK_PAGEDOWN       0xFF22
#define GWS_VK_END            0xFF23
#define GWS_VK_HOME           0xFF24
/** @brief F11 function key, distinct from a printable character. */
#define GWS_VK_F11            0xFF7A

/*
#define GWS_VK_SELECT         0x29
#define GWS_VK_PRINT          0x2A
#define GWS_VK_EXECUTE        0x2B
#define GWS_VK_SNAPSHOT       0x2C
#define GWS_VK_INSERT         0x2D
#define GWS_VK_HELP           0x2F
*/


/* VK_0 thru VK_9 are the same as ASCII '0' thru '9' (0x30 - 0x39) */
/* VK_A thru VK_Z are the same as ASCII 'A' thru 'Z' (0x41 - 0x5A) */
/* a..z, additional ASCII code (0x60 - 0x80) */

/*
#define VK_NUMPAD0        0x60
#define VK_NUMPAD1        0x61
#define VK_NUMPAD2        0x62
#define VK_NUMPAD3        0x63
#define VK_NUMPAD4        0x64
#define VK_NUMPAD5        0x65
#define VK_NUMPAD6        0x66
#define VK_NUMPAD7        0x67
#define VK_NUMPAD8        0x68
#define VK_NUMPAD9        0x69
#define VK_MULTIPLY       0x6A
#define VK_ADD            0x6B
#define VK_SEPARATOR      0x6C
#define VK_SUBTRACT       0x6D
#define VK_DECIMAL        0x6E
#define VK_DIVIDE         0x6F
#define VK_F1             0x70
#define VK_F2             0x71
#define VK_F3             0x72
#define VK_F4             0x73
#define VK_F5             0x74
#define VK_F6             0x75
#define VK_F7             0x76
#define VK_F8             0x77
#define VK_F9             0x78
#define VK_F10            0x79
#define VK_F11            0x7A
#define VK_F12            0x7B
#define VK_F13            0x7C
#define VK_F14            0x7D
#define VK_F15            0x7E
#define VK_F16            0x7F
#define VK_F17            0x80
#define VK_F18            0x81
#define VK_F19            0x82
#define VK_F20            0x83
#define VK_F21            0x84
#define VK_F22            0x85
#define VK_F23            0x86
#define VK_F24            0x87
*/

#endif // __TBA_STL_GWS_KEYCODE_H
