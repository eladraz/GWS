/*
 * Copyright (c) 2026, Elad Raz. All rights reserved.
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

#ifndef __TBA_STL_GWS_FONTFACE_H
#define __TBA_STL_GWS_FONTFACE_H

/*
 * fontFace.h
 *
 * Fonts which the program brings itself, and lists of fonts which share one
 * line of text.
 *
 * A cFontFace is a font made of bytes in memory (or found among the installed
 * fonts by its own name). A cFontStack is an ordered list of faces and
 * installed families, each limited to some code points; a cFont which holds a
 * stack draws every character with the first choice which has it.
 *
 * Only the Cocoa backend implements them. The X11 and Win32 backends answer
 * supported() with false, load nothing, and draw a cFont by its name.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/array.h"
#include "xStl/data/string.h"
#include "xStl/data/smartptr.h"

/*
 * class cFontFace
 *
 * One loaded font. The system's font engine reads the bytes: they are trusted
 * as far as the program which hands them over has checked them.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cFontFace
{
public:
    // Largest font which fromMemory() takes
    static const uint32 MAX_BYTES = 64 * 1024 * 1024;

    // true when this backend can load and draw faces
    static bool supported();

    /*
     * Load a TrueType or OpenType font (the first of a collection).
     *
     * data - The font file. It is copied.
     * size - Its length in bytes, up to MAX_BYTES
     *
     * Returns an empty pointer when the system cannot read the bytes or the
     * backend does not support memory fonts.
     */
    static cSmartPtr<cFontFace> fromMemory(const uint8* data, uint32 size);

    /*
     * Find an installed font by its full or PostScript name ("Arial Bold",
     * "Arial-BoldMT"). Returns an empty pointer when there is none.
     */
    static cSmartPtr<cFontFace> local(const cString& name);

    // true when a family of this name is installed
    static bool installed(const cString& family);

    ~cFontFace();

    // The backend's handle of the face
    void* handle() const { return m_handle; }

private:
    // Takes ownership of the backend's handle
    explicit cFontFace(void* handle) : m_handle(handle) {}
    cFontFace(const cFontFace&);
    cFontFace& operator = (const cFontFace&);

    void* m_handle;
};

/*
 * A range of code points, both ends included.
 */
class cFontRange
{
public:
    cFontRange() : first(0), last(0) {}
    cFontRange(uint32 from, uint32 to) : first(from), last(to) {}

    uint32 first;
    uint32 last;
};

/*
 * class cFontChoice
 *
 * One entry of a cFontStack.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cFontChoice
{
public:
    cFontChoice() : weight(400), faceWeightLow(400), faceWeightHigh(400),
        italic(false), faceItalic(false) {}

    // true when 'character' may be drawn with this choice
    bool covers(uint32 character) const;

    // The loaded face. Empty: the installed family 'family'.
    cSmartPtr<cFontFace> face;
    // The installed family, when there is no face. Empty: the system UI font.
    cString family;
    // The code points which this choice serves. Empty: all of them.
    cArray<cFontRange> ranges;
    // The weight asked for, 1 to 1000. A variable face is set to it, and a
    // face which is not bold is emboldened for 600 and above.
    uint weight;
    // The weights which the face serves. Both zero: the face declares none,
    // and a variable face is set to the weight asked for.
    uint faceWeightLow;
    uint faceWeightHigh;
    // Slanted text is asked for
    bool italic;
    // The face is itself slanted. Otherwise italic text is skewed.
    bool faceItalic;
};

/*
 * class cFontStack
 *
 * The choices of a font, the preferred one first. Characters which no choice
 * serves are drawn with the font name of the cFont which holds the stack.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cFontStack
{
public:
    cFontStack() : emSize(true) {}

    cArray<cFontChoice> choices;
    // true: the height of the cFont is the size of the em square, as CSS sizes
    // fonts. false: it is the height of the character cell, as cFont alone.
    bool emSize;
};

#endif // __TBA_STL_GWS_FONTFACE_H
