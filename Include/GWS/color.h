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

#ifndef __TBA_STL_GWS_COLOR_H
#define __TBA_STL_GWS_COLOR_H

/*
 * color.h
 *
 * Define the color concept. The color is a unique number which describes
 * a color. The color is combination of 'pixelFormat' packing struct which
 * is OS depended data-struct. It can be monochrome color of one bit, or it
 * can be a palette table index or it can be TRUE-COLOR format.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "GWS/gwsdef.h"
#include "Vision/image/imageSpec.h"

/*
 * Packing helpers for 'pixelFormat'. A color is packed as 0x00BBGGRR (the
 * same as the Win32 COLORREF), so the value can be passed to GDI unchanged.
 */
#define GWS_RGB(r, g, b) ((pixelFormat)(((uint32)(uint8)(r)) | \
                                        (((uint32)(uint8)(g)) << 8) | \
                                        (((uint32)(uint8)(b)) << 16)))
#define GWS_GET_RED(c)   ((channelFormat)((c) & 0xFF))
#define GWS_GET_GREEN(c) ((channelFormat)(((c) >> 8) & 0xFF))
#define GWS_GET_BLUE(c)  ((channelFormat)(((c) >> 16) & 0xFF))

/*
 * cColor class
 *
 * Represent a color in a class. This class is device-independent and represent
 * the pixelFormat struct. The class has a function which build a color from
 * RGB values. The return color is the closes color from the operation system
 * to the requested color.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cColor
{
public:
    /*
     * Construct the default color entry. The class defines two types of
     * default colors: text color and background color, which should imp-
     * lement for all platforms (Monolic+).
     *
     * isBackground - Set to true if you wish to construct the default
     *                background color.
     */
    cColor(bool isBackground = false);

    /*
     * Construct a true-color color class. The function returns the closest
     * color for the requested RGB color
     */
    cColor(channelFormat r, channelFormat g, channelFormat b);

    /*
     * Returns the channel bits of the color
     */
    channelFormat getRedChannel() const;
    channelFormat getBlueChannel() const;
    channelFormat getGreenChannel() const;

private:
    // How can access the pixel-format
    friend class cDcOs;

    // The color of the class.
    pixelFormat m_color;
};

#endif // __TBA_STL_GWS_COLOR_H
