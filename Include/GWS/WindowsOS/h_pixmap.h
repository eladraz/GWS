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

#ifndef __TBA_STL_GWS_PIXMAP_H_WINDOWSOS
#define __TBA_STL_GWS_PIXMAP_H_WINDOWSOS

/*
 * h_pixmap.h
 *
 * OS implementation of the PixmapImplementation. The PixmapImplementation will
 * be a reference count into the BITMAPINFO* member.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

/* Include files */
#include <windows.h>
#include <windef.h>
#include <wingdi.h>

#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "xStl/data/sarray.h"
#include "xStl/except/exception.h"
#include "xStl/data/string.h"
#include "xStl/os/mutex.h"

/*
 * Declare the PixmapImplementation class
 */
class PixmapImplementation
{
public:
    PixmapImplementation() :
        info(NULL)
    {
    }

    /*
     * Destructor. Free up the allocated pixmap data.
     */
    ~PixmapImplementation()
    {
        if (info != NULL)
        {
            // 'info' was allocated as a raw byte array (see w_pixmap.cpp)
            delete[] reinterpret_cast<BYTE*>(info);
        }
    }

private:
    /*
     * Deny copy-constructor and operator =
     */
    const PixmapImplementation & operator = (const PixmapImplementation &other);
    PixmapImplementation(const PixmapImplementation &other);

public:
    // The header and the colormap
    BITMAPINFO *info;
    // The content of the bitmap bits
    cBuffer biBits;
};

// The reference-count
typedef cSmartPtr<PixmapImplementation> PIXMAP;

// The empty pixmap handler.
#define PIXMAP_NULL NULL

#endif // __TBA_STL_GWS_PIXMAP_H_WINDOWSOS
