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

#ifndef __TBA_STL_GWS_PIXMAP_CONTROL_H
#define __TBA_STL_GWS_PIXMAP_CONTROL_H

/*
 * pixmapControl.h
 *
 * Defines level-1 abstraction of the pixmap-control.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/rect.h"
#include "GWS/wnd.h"
#include "GWS/skin.h"
#include "GWS/pixmap.h"

/*
 * class cPixmapControl
 *
 * This is a simple component design to view a pixmap. The control
 * implementation can add a decoration with the skin information for
 * the pixmap.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cPixmapControl : public cWnd
{
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    /*
     * The pixmap-control flags.
     */
    enum  {
        // Scale the pixmap to fit the region
        PixmapScale = 1,
        // The control will grow to fit into the pixmap size
        PixmapEnlarge = 2
    };

    /*
     * Create a pixmap-control on a parent window.
     *
     * display - The display to be use.
     * parent  - The parent window where the text will be display.
     * skin    - The skin for the text. Used to determine variable for the
     *           control. Notice that the skin type must be working with the
     *           control type.
     * pixmap  - The image to be displayed.
     * region  - The region where the button will be created at.
     * flags   - This is text flags. Each skin can defines it own flags.
     */
    virtual void create(const cDisplay&   display,
                        const cWnd*       parent,
                        cSmartPtr<cSkin>  skin,
                        const cPixmap&    pixmap,
                        const cRect&      region,
                        uint32            flags) = 0;
};

#endif // __TBA_STL_GWS_PIXMAP_CONTROL_H
