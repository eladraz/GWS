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

/*
 * motifPalette.cpp
 *
 * cMotifPalette: the five Motif colors of one base (XmeGetDefaultThreeDColors with
 * 8 bit integer arithmetic) and the GetSysColor table. Plain integer code, no surface and no window system.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "GWS/MotifStyle/motifPalette.h"

namespace {

// The shadow/select values of one channel c for brightness b.
void computeChannel(int32 c, int32 b, int32& ts, int32& bs, int32& sel)
{
    if (b < 51)
    {
        sel = c + (255 - c) * 15 / 100;
        bs  = c + (255 - c) * 30 / 100;
        ts  = c + (255 - c) * 50 / 100;
    }
    else if (b > 237)
    {
        sel = c - c * 15 / 100;
        bs  = c - c * 40 / 100;
        ts  = c - c * 20 / 100;
    }
    else
    {
        int32 fb = 40 + (-10 * b) / 255;
        int32 ft = 20 + (30 * b) / 255;
        sel = c - c * 15 / 100;
        bs  = c - c * fb / 100;
        ts  = c + (255 - c) * ft / 100;
    }
}

uint32 packChannels(int32 r, int32 g, int32 b)
{
    return ((uint32)r << 16) | ((uint32)g << 8) | (uint32)b;
}

} // namespace

void cMotifPalette::computeThreeD(uint32 base, uint32& topShadow, uint32& bottomShadow,
                                  uint32& select, uint32& foreground)
{
    int32 r = (int32)((base >> 16) & 0xFF);
    int32 g = (int32)((base >> 8) & 0xFF);
    int32 bl = (int32)(base & 0xFF);
    int32 brightness = (30 * r + 59 * g + 11 * bl) / 100;

    int32 tsR, tsG, tsB, bsR, bsG, bsB, selR, selG, selB;
    computeChannel(r, brightness, tsR, bsR, selR);
    computeChannel(g, brightness, tsG, bsG, selG);
    computeChannel(bl, brightness, tsB, bsB, selB);

    topShadow = packChannels(tsR, tsG, tsB);
    bottomShadow = packChannels(bsR, bsG, bsB);
    select = packChannels(selR, selG, selB);
    foreground = (brightness > 178) ? 0x000000 : 0xFFFFFF;
}

cMotifPalette::cMotifPalette()
{
    setBase(MOTIF_DEFAULT_BASE);
}

void cMotifPalette::setBase(uint32 rgb)
{
    uint32 base = rgb & 0x00FFFFFF;
    uint32 ts = 0, bs = 0, sel = 0, fg = 0;
    computeThreeD(base, ts, bs, sel, fg);

    m_sys[MOTIF_COLOR_SCROLLBAR]               = sel;
    m_sys[MOTIF_COLOR_BACKGROUND]              = bs;
    m_sys[MOTIF_COLOR_ACTIVECAPTION]           = bs;
    m_sys[MOTIF_COLOR_INACTIVECAPTION]         = base;
    m_sys[MOTIF_COLOR_MENU]                    = base;
    m_sys[MOTIF_COLOR_WINDOW]                  = 0xFFFFFF;
    m_sys[MOTIF_COLOR_WINDOWFRAME]             = fg;
    m_sys[MOTIF_COLOR_MENUTEXT]                = fg;
    m_sys[MOTIF_COLOR_WINDOWTEXT]              = 0x000000;
    m_sys[MOTIF_COLOR_CAPTIONTEXT]             = 0xFFFFFF;
    m_sys[MOTIF_COLOR_ACTIVEBORDER]            = base;
    m_sys[MOTIF_COLOR_INACTIVEBORDER]          = base;
    m_sys[MOTIF_COLOR_APPWORKSPACE]            = bs;
    m_sys[MOTIF_COLOR_HIGHLIGHT]               = 0x000000;
    m_sys[MOTIF_COLOR_HIGHLIGHTTEXT]           = 0xFFFFFF;
    m_sys[MOTIF_COLOR_BTNFACE]                 = base;
    m_sys[MOTIF_COLOR_BTNSHADOW]               = bs;
    m_sys[MOTIF_COLOR_GRAYTEXT]                = bs;
    m_sys[MOTIF_COLOR_BTNTEXT]                 = fg;
    m_sys[MOTIF_COLOR_INACTIVECAPTIONTEXT]     = fg;
    m_sys[MOTIF_COLOR_BTNHIGHLIGHT]            = ts;
    m_sys[MOTIF_COLOR_3DDKSHADOW]              = (bs >> 1) & 0x7F7F7F;
    m_sys[MOTIF_COLOR_3DLIGHT]                 = ts;
    m_sys[MOTIF_COLOR_INFOTEXT]                = 0x000000;
    m_sys[MOTIF_COLOR_INFOBK]                  = 0xFFFFE1;
    m_sys[MOTIF_COLOR_25_UNUSED]               = base;
    m_sys[MOTIF_COLOR_HOTLIGHT]                = 0x0000FF;
    m_sys[MOTIF_COLOR_GRADIENTACTIVECAPTION]   = bs;
    m_sys[MOTIF_COLOR_GRADIENTINACTIVECAPTION] = base;
    m_sys[MOTIF_COLOR_MENUHILIGHT]             = sel;
    m_sys[MOTIF_COLOR_MENUBAR]                 = base;
}

uint32 cMotifPalette::getSysColor(uint32 index) const
{
    if (index >= MOTIF_SYSCOLOR_COUNT)
        return 0;
    return m_sys[index];
}

void cMotifPalette::setTable(const uint32* rgb, uint32 count)
{
    uint32 n = count < (uint32)MOTIF_SYSCOLOR_COUNT ? count : (uint32)MOTIF_SYSCOLOR_COUNT;
    for (uint32 i = 0; i < n; i++)
        m_sys[i] = rgb[i];
}

void cMotifPalette::setSysColor(uint32 index, uint32 rgb)
{
    if (index >= MOTIF_SYSCOLOR_COUNT)
        return;
    m_sys[index] = rgb & 0x00FFFFFF;
}
