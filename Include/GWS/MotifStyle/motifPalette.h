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

#ifndef __TBA_STL_GWS_MOTIF_PALETTE_H
#define __TBA_STL_GWS_MOTIF_PALETTE_H

/*
 * motifPalette.h
 *
 * The Motif color set of the skin painters: five colors derived from one
 * base color as Motif's XmeGetDefaultThreeDColors does, plus the Win32 GetSysColor table
 * (COLOR_SCROLLBAR 0 .. COLOR_MENUBAR 30) so that a caller asking for COLOR_BTNFACE gets the
 * color the painters really use. Pure data and integer arithmetic: portable, no surface.
 *
 * A color is a uint32 0x00RRGGBB. motifRgbToColorRef() converts to COLORREF.
 * The formulas are those of computeThreeD() and the GetSysColor table of setDefaults().
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"

// The Win32 COLOR_* indices (GetSysColor), numeric so that this header needs no Win32 header.
enum eMotifSysColor
{
    MOTIF_COLOR_SCROLLBAR               = 0,
    MOTIF_COLOR_BACKGROUND              = 1,
    MOTIF_COLOR_ACTIVECAPTION           = 2,
    MOTIF_COLOR_INACTIVECAPTION         = 3,
    MOTIF_COLOR_MENU                    = 4,
    MOTIF_COLOR_WINDOW                  = 5,
    MOTIF_COLOR_WINDOWFRAME             = 6,
    MOTIF_COLOR_MENUTEXT                = 7,
    MOTIF_COLOR_WINDOWTEXT              = 8,
    MOTIF_COLOR_CAPTIONTEXT             = 9,
    MOTIF_COLOR_ACTIVEBORDER            = 10,
    MOTIF_COLOR_INACTIVEBORDER          = 11,
    MOTIF_COLOR_APPWORKSPACE            = 12,
    MOTIF_COLOR_HIGHLIGHT               = 13,
    MOTIF_COLOR_HIGHLIGHTTEXT           = 14,
    MOTIF_COLOR_BTNFACE                 = 15,   // = COLOR_3DFACE
    MOTIF_COLOR_BTNSHADOW               = 16,   // = COLOR_3DSHADOW
    MOTIF_COLOR_GRAYTEXT                = 17,
    MOTIF_COLOR_BTNTEXT                 = 18,
    MOTIF_COLOR_INACTIVECAPTIONTEXT     = 19,
    MOTIF_COLOR_BTNHIGHLIGHT            = 20,   // = COLOR_3DHILIGHT
    MOTIF_COLOR_3DDKSHADOW              = 21,
    MOTIF_COLOR_3DLIGHT                 = 22,
    MOTIF_COLOR_INFOTEXT                = 23,
    MOTIF_COLOR_INFOBK                  = 24,
    MOTIF_COLOR_25_UNUSED               = 25,
    MOTIF_COLOR_HOTLIGHT                = 26,
    MOTIF_COLOR_GRADIENTACTIVECAPTION   = 27,
    MOTIF_COLOR_GRADIENTINACTIVECAPTION = 28,
    MOTIF_COLOR_MENUHILIGHT             = 29,
    MOTIF_COLOR_MENUBAR                 = 30,
    MOTIF_SYSCOLOR_COUNT                = 31
};

// The default base color: 0xC0C0C0, the classic COLOR_BTNFACE.
enum { MOTIF_DEFAULT_BASE = 0x00C0C0C0 };

// 0x00RRGGBB -> COLORREF 0x00BBGGRR and back.
inline uint32 motifRgbToColorRef(uint32 rgb)
{
    return ((rgb & 0xFF) << 16) | (rgb & 0xFF00) | ((rgb >> 16) & 0xFF);
}
inline uint32 motifColorRefToRgb(uint32 ref) { return motifRgbToColorRef(ref); }

/*
 * class cMotifPalette
 *
 * Value type (copyable). Constructed with MOTIF_DEFAULT_BASE. The painters read their colors
 * only through the accessors below, so setSysColor() (SetSysColors) changes the look.
 */
class cMotifPalette
{
public:
    // Default palette: setBase(MOTIF_DEFAULT_BASE).
    cMotifPalette();

    /*
     * The five Motif colors of one base (XmeGetDefaultThreeDColors with
     * integer arithmetic). Static and pure so the tests can check it without a palette.
     */
    static void computeThreeD(uint32 base, uint32& topShadow, uint32& bottomShadow,
                              uint32& select, uint32& foreground);

    /*
     * New base color: recomputes top/bottom shadow, select and foreground and the whole
     * GetSysColor table, discarding every setSysColor() override.
     */
    void setBase(uint32 rgb);
    uint32 getBase() const { return m_sys[MOTIF_COLOR_BTNFACE]; }

    /*
     * GetSysColor: the color of a MOTIF_COLOR_* index. An index >= MOTIF_SYSCOLOR_COUNT
     * returns 0 (as GetSysColor does, with no error).
     */
    uint32 getSysColor(uint32 index) const;

    /*
     * SetSysColors: stores rgb at index (>= MOTIF_SYSCOLOR_COUNT is ignored). The painter
     * accessors follow it: index 15 -> base(), 20 -> topShadow(), 16 -> bottomShadow(),
     * 18 -> foreground(), 29 -> select(), 0 -> trough(). Indices 21, 22 only change their
     * own entry (they are not used by the painters).
     */
    void setSysColor(uint32 index, uint32 rgb);

    /*
     * Replaces the entries [0, min(count, MOTIF_SYSCOLOR_COUNT)) with rgb[0..], the rest untouched.
     * No derivation from a base: the Win95 table is given entry by entry.
     */
    void setTable(const uint32* rgb, uint32 count);

    // The colors the painters use (all 0x00RRGGBB).
    uint32 base() const            { return m_sys[MOTIF_COLOR_BTNFACE]; }
    uint32 topShadow() const       { return m_sys[MOTIF_COLOR_BTNHIGHLIGHT]; }
    uint32 bottomShadow() const    { return m_sys[MOTIF_COLOR_BTNSHADOW]; }
    uint32 foreground() const      { return m_sys[MOTIF_COLOR_BTNTEXT]; }
    uint32 select() const          { return m_sys[MOTIF_COLOR_MENUHILIGHT]; }  // armed fill
    uint32 trough() const          { return m_sys[MOTIF_COLOR_SCROLLBAR]; }
    uint32 troughPressed() const   { return m_sys[MOTIF_COLOR_BTNSHADOW]; }   // page-click part
    uint32 activeCaption() const   { return m_sys[MOTIF_COLOR_ACTIVECAPTION]; }
    uint32 inactiveCaption() const { return m_sys[MOTIF_COLOR_INACTIVECAPTION]; }
    uint32 activeCaptionText() const   { return m_sys[MOTIF_COLOR_CAPTIONTEXT]; }
    uint32 inactiveCaptionText() const { return m_sys[MOTIF_COLOR_INACTIVECAPTIONTEXT]; }
    uint32 window() const          { return m_sys[MOTIF_COLOR_WINDOW]; }
    uint32 windowText() const      { return m_sys[MOTIF_COLOR_WINDOWTEXT]; }
    uint32 highlight() const       { return m_sys[MOTIF_COLOR_HIGHLIGHT]; }
    uint32 highlightText() const   { return m_sys[MOTIF_COLOR_HIGHLIGHTTEXT]; }

private:
    uint32 m_sys[MOTIF_SYSCOLOR_COUNT];
};

#endif // __TBA_STL_GWS_MOTIF_PALETTE_H
