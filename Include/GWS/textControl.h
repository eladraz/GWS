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

#ifndef __TBA_STL_GWS_TEXT_CONTROL_H
#define __TBA_STL_GWS_TEXT_CONTROL_H

/*
 * textControl.h
 *
 * Defines level-1 abstraction of the text-control.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/rect.h"
#include "GWS/wnd.h"
#include "GWS/skin.h"

/*
 * class cTextControl
 *
 * This is a simple component design to view a string on the string.
 * Text-control class is the simple abstraction class. It's doesn't defines
 * how the text will be display, although the class gives a free flags to
 * transfer.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cTextControl : public cWnd
{
public:
    // Expose the create() overload of cWnd which this class would hide.
    using cWnd::create;

    /*
     * The flags for the editbox
     */
    enum {
        // The editbox contains number of lines
        AlignLeft    = (1),
        AlignRight   = (2),
        AlignCenter  = (3),
    };
    typedef uint32 TextControlFlags;

    /*
     * Create a text-control on a parent window.
     *
     * display - The display to be use.
     * parent  - The parent window where the text will be display.
     * skin    - The skin for the text. Used to determine variable for the
     *           control. Notice that the skin type must be working with the
     *           control type.
     * text    - The name that will be shown over the textControl.
     * region  - The region where the button will be created at.
     * flags   - This is text flags. Each skin can defines it own flags.
     */
    virtual void create(const cDisplay&   display,
                        const cWnd*       parent,
                        cSmartPtr<cSkin>  skin,
                        const cString&    text,
                        const cRect&      region,
                        cWnd::WindowFlags flags,
                        TextControlFlags  tflags) = 0;

    /*
     * Change the text of a window
     *
     * text - The new text for this control
     */
    virtual void setText(const cString& text) = 0;
};

#endif // __TBA_STL_GWS_TEXT_CONTROL_H
