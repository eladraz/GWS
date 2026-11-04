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
#ifndef __TBA_STL_GWS_UNIXOS_H_PIXMAP_H
#define __TBA_STL_GWS_UNIXOS_H_PIXMAP_H

/*
 * h_pixmap.h
 *
 * Declare the PIXMAP handle for the X11 platform.
 *
 * The pixmap keeps its pixels as a 32 bit top-down buffer (B,G,R,X byte
 * order, the layout of a 24/32 bit TrueColor XImage on little endian) and a
 * lazily created server-side X Pixmap. The X resources are stored as plain
 * numbers so this header stays free of Xlib; they are released by the
 * destructor implemented in Source/GWS/UnixOS/x11_pixmap.cpp.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "xStl/data/sarray.h"

/*
 * class PixmapImplementation
 *
 * The OS dependent pixmap storage.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class PixmapImplementation
{
public:
    // Constructor. Creates an empty pixmap
    PixmapImplementation();
    // Destructor. Frees the server-side pixmap (XFreePixmap)
    ~PixmapImplementation();

    // The dimensions of the pixmap in pixels
    uint32 m_width;
    uint32 m_height;
    // The pixels, top-down, 4 bytes per pixel in B,G,R,X order
    cBuffer m_pixels;
    // The server-side X Pixmap (an XID, 0 until first drawn)
    unsigned long m_xPixmap;

private:
    // Deny copy
    PixmapImplementation(const PixmapImplementation& other);
    PixmapImplementation& operator = (const PixmapImplementation& other);
};

// The reference-count
typedef cSmartPtr<PixmapImplementation> PIXMAP;

// The empty pixmap handler.
#define PIXMAP_NULL NULL

#endif // __TBA_STL_GWS_UNIXOS_H_PIXMAP_H
