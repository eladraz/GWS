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

// The first include must be macInternal.h (it includes macSystem.h, which
// loads the Apple SDK before xStl/types.h).
#include "GWS/MacOS/macInternal.h"
#include "GWS/gwsPrecompiled.h"
/*
 * mac_color.mm
 *
 * macOS (CoreGraphics) implementation of the cColor class and of the color
 * conversion helper used by the other macOS drawing sources.
 *
 * The default colors mirror the Win32 system colors (COLOR_WINDOW is white,
 * COLOR_WINDOWTEXT is black) and are fixed RGB values, so drawing is the
 * same in light and dark mode.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "GWS/gwsdef.h"
#include "Vision/image/imageSpec.h"
#include "GWS/color.h"
#include "GWS/MacOS/macInternal.h"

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

void macColorToRGB(pixelFormat color,
                   CGFloat& red,
                   CGFloat& green,
                   CGFloat& blue)
{
    red   = (CGFloat)GWS_GET_RED(color)   / 255.0;
    green = (CGFloat)GWS_GET_GREEN(color) / 255.0;
    blue  = (CGFloat)GWS_GET_BLUE(color)  / 255.0;
}
