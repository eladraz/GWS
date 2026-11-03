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

#ifndef __TBA_STL_GWS_PIXMAP_H
#define __TBA_STL_GWS_PIXMAP_H

/*
 * pixmap.h
 *
 * Pixmap is a dependence bitmap located at the server memory. Pixmap drawing
 * ARE very fast because the only thing that goes to the server is index of
 * the picture.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "GWS/display.h"
#include "GWS/hpixmap.h"
#include "GWS/hdc.h"
#include "GWS/hwnd.h"
#include "Vision/image/image.h"


/*
 * cPixmap
 *
 * Most of this class is implement by platform.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cPixmap
{
public:
    /*
     * Init the pixmap to be located over a display
     */
    cPixmap(const cDisplay& display);

    /*
     * Copy constructor and operator = will be constructed by the compiler as
     * the default members copy.
     */

    /*
     * Convert an image into pixmap
     *
     * image - The pixmap to be convert.
     *
     * Throws exception in case of failure.
     */
    void init(const cImage& image);

    /*
     * Return the width of the pixmap
     */
    guint getWidth();

    /*
     * Return the height of the pixmap
     */
    guint getHeight();

private:
    // For the pixmap drawing
    friend class cDcOs;
    friend class cDC;

    // The pixmap index
    PIXMAP m_id;

    // The display where the pixmap is located.
    cDisplay m_display;


    // The dimensions of the pixmap.
    guint m_height;
    guint m_width;

    // Is the pixmap valid
    bool m_isValid;
};

#endif // __TBA_STL_GWS_PIXMAP_H
