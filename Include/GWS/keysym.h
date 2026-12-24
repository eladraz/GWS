/*
 * Copyright (c) 2000-2026, Elad Raz. All rights reserved.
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


#ifndef __TBA_STL_GWS_KEYSYM_H
#define __TBA_STL_GWS_KEYSYM_H

/*
 * keysym.h
 *
 * Keyboard tables of the GWS library mode: the X11 keysym numbering used
 * by cGwsEvent::keysym, the Windows virtual-key code (cGwsEvent::vk) of each
 * keysym, and the Unicode text of the keysyms that XLookupString does not turn
 * into text (Cyrillic, Greek, Hebrew, the Euro sign, Unicode keysyms).
 *
 * The keysym numbers are the X11 ones (X11/keysymdef.h, the portable numbering
 * of GWS); a backend other than X11 translates its own keys to them.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"

/*
 * The number of rows of the keysym to virtual-key table (for the table driven tests).
 */
uint32 gwsKeysymVkRowCount();

/*
 * The row 'index' of the table: its keysym and its VK (both zero for an index out
 * of range).
 */
void gwsKeysymVkRow(uint32 index, uint32& keysym, uint32& vk);

/*
 * The Windows virtual-key code (VK_*) of an X11 keysym for the US layout
 * (letters, digits, F1 to F24, the keypad with NumLock on and off, arrows and
 * navigation, OEM keys, Shift/Control/Alt as the generic VK_SHIFT/VK_CONTROL/VK_MENU, Super, Menu, the locks).
 * Returns 0 for a keysym without a virtual key.
 */
uint32 gwsKeysymToVk(uint32 keysym);

/*
 * The key of a Windows WM_KEYDOWN reports VK_SHIFT, VK_CONTROL and VK_MENU for
 * either side. gwsKeysymToVk gives those; this gives the sided codes of
 * GetKeyState (VK_LSHIFT 0xA0 ... VK_RMENU 0xA5) for the modifier keysyms and
 * the same as gwsKeysymToVk for every other keysym.
 */
uint32 gwsKeysymToVkSided(uint32 keysym);

/*
 * true for the keys of the Windows "extended" bit (lParam bit 24): right Control
 * and Alt, KP_Enter, KP_Divide, the navigation block, arrows, Num_Lock, Print,
 * Break, the Windows keys and Menu. cGwsEvent flag GWS_EVENT_EXTENDED.
 */
bool gwsKeysymIsExtended(uint32 keysym);

// true for the keypad keysyms (XK_KP_Space to XK_KP_Equal): cGwsEvent flag GWS_EVENT_KEYPAD.
bool gwsKeysymIsKeypad(uint32 keysym);

/*
 * The Unicode code point of a keysym that has a character (Latin-1, the Euro
 * sign, Cyrillic, Greek, Hebrew, the Unicode keysyms 0x01000000 + code point).
 * Returns 0 when the keysym has no character in this table.
 */
uint32 gwsKeysymToUcs(uint32 keysym);

/*
 * UTF-8 encode a code point into 'out' (at least 4 bytes, no NUL is written).
 * Returns the number of bytes, 0 for an invalid code point.
 */
uint32 gwsUtf8Encode(uint32 ucs, char* out);

#endif // __TBA_STL_GWS_KEYSYM_H
