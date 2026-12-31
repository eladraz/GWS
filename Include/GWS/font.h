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

#ifndef __TBA_STL_GWS_FONT_H
#define __TBA_STL_GWS_FONT_H

/*
 * font.h
 *
 * Declare the class wrapped the 'font' concept.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/gwsdef.h"
#include "GWS/fontFace.h"


/*
 * class cFont
 *
 * Characteristic of the font for all displays. There are all kinds of fonts
 * each graphic system can describe the font by a name, the height of the font
 * is the font bold, is the font italic?
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cFont
{
public:
    /*
     * Copy constructor and operator = will be constructed by the compiler as
     * the default members copy.
     */

    /*
     * Default constructor.
     *
     * height - The height of the font (in pixels)
     * bold   - Is the font bold
     * italic - Is the font italic
     * fontName - The name of the font
     */
    cFont(guint height,
          bool  bold,
          bool  italic,
          const cString& fontName);

    /*
     * Compares operator. Returns true if all members are equals.
     */
    bool operator == (const cFont& other) const;
    bool operator != (const cFont& other) const;

    // The height of the font (in pixels)
    guint tmHeight;

    // Is the font bold
    bool tmBold;

    // Is the font italic
    bool tmItalic;

    // The name of the font
    cString tmFontName;

    // Faces and families which serve the text before the named font does
    // (see fontFace.h). Empty: the named font alone. The Cocoa backend only.
    cSmartPtr<cFontStack> tmStack;
};

#endif // __TBA_STL_GWS_FONT_H
