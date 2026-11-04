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

#include "GWS/UnixOS/x11Internal.h"
#include "GWS/gwsPrecompiled.h"
/*
 * x11_color.cpp
 *
 * X11 implementation of the cColor class, of the pixel packing for the
 * default visual and of the GWS color to X pixel conversion.
 *
 * Colors are packed as 0x00BBGGRR (see GWS_RGB). An X pixel is computed from
 * the RGB masks of the default visual (TrueColor or DirectColor), so the
 * byte order of the server does not matter. The default colors mirror the
 * Win32 system colors and the macOS backend (white background, black text).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "GWS/gwsdef.h"
#include "GWS/color.h"

cColor::cColor(bool isBackground /* = false */)
{
    if (isBackground)
    {
        // Same as COLOR_WINDOW on Win32
        m_color = GWS_RGB(255, 255, 255);
    } else
    {
        // Same as COLOR_WINDOWTEXT on Win32
        m_color = GWS_RGB(0, 0, 0);
    }
}

cColor::cColor(channelFormat r, channelFormat g, channelFormat b)
{
    m_color = GWS_RGB(r, g, b);
}

channelFormat cColor::getRedChannel() const
{
    return GWS_GET_RED(m_color);
}

channelFormat cColor::getBlueChannel() const
{
    return GWS_GET_BLUE(m_color);
}

channelFormat cColor::getGreenChannel() const
{
    return GWS_GET_GREEN(m_color);
}

////////////////////////////////////////////////////////////////////////////
// cX11PixelPacker

cX11PixelPacker::cX11PixelPacker()
{
    Visual* visual = x11GetDisplay().m_visual;

    unsigned long masks[3];
    masks[0] = visual->red_mask;
    masks[1] = visual->green_mask;
    masks[2] = visual->blue_mask;

    for (int i = 0; i < 3; i++)
    {
        m_mask[i]  = masks[i];
        m_shift[i] = 0;
        m_bits[i]  = 0;
        if (masks[i] == 0)
            continue;

        // The lowest set bit of the mask is the shift of the channel
        while (((masks[i] >> m_shift[i]) & 1) == 0)
            m_shift[i]++;
        // The number of consecutive set bits is the channel depth
        unsigned long shifted = masks[i] >> m_shift[i];
        while ((shifted & 1) != 0)
        {
            m_bits[i]++;
            shifted >>= 1;
        }
    }
}

unsigned long cX11PixelPacker::pack(channelFormat r,
                                    channelFormat g,
                                    channelFormat b) const
{
    const channelFormat values[3] = { r, g, b };
    unsigned long pixel = 0;

    for (int i = 0; i < 3; i++)
    {
        if (m_bits[i] == 0)
            continue;

        // Scale 0..255 to the channel depth (rounded)
        unsigned long maxValue = (1UL << m_bits[i]) - 1;
        unsigned long scaled   = ((unsigned long)values[i] * maxValue + 127)
                                 / 255;
        pixel |= (scaled << m_shift[i]) & m_mask[i];
    }
    return pixel;
}

////////////////////////////////////////////////////////////////////////////
// Conversion helper

unsigned long x11ColorToPixel(pixelFormat color)
{
    cX11PixelPacker packer;
    return packer.pack(GWS_GET_RED(color),
                       GWS_GET_GREEN(color),
                       GWS_GET_BLUE(color));
}
