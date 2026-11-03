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

#include "GWS/gwsPrecompiled.h"
/*
 * textControl.cpp
 *
 * MotifStyle implementation
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/gwsdef.h"
#include "GWS/rect.h"
#include "GWS/wnd.h"
#include "GWS/textControl.h"
#include "GWS/MotifStyle/textControl.h"


// The name of the control
static const char GWS_MOTIF_TEXT_CONTROLNAME[] = "Motif Text Box";

cMotifText::cMotifText() :
    m_alignment(0),
    m_skin(NULL)
{
}

void cMotifText::create(const cDisplay&   display,
                        const cWnd*       parent,
                        cSmartPtr<cSkin>  skin,
                        const cString&    text,
                        const cRect&      region,
                        cWnd::WindowFlags flags,
                        TextControlFlags  tflags)
{
    ASSERT(skin.getPointer() != NULL);

    m_alignment = tflags;
    m_skin = skin;
    m_text = text;

    cWnd::create(display,
                 parent,
                 GWS_MOTIF_TEXT_CONTROLNAME,
                 region,
                 m_skin->m_colorWindowBackground,
                 cWnd::GWS_WNDFLAGS_CHILD |
                 cWnd::GWS_WNDFLAGS_USEBACKGROUND);
}

void cMotifText::setText(const cString& text)
{
    // Put the new text and draw
    m_text = text;
    invalidate(true);
}

void cMotifText::onPaint(cDC &dc)
{
    // Draws the text-control base class
    cTextControl::onPaint(dc);

    // Draw the text in the beginning of the control
    dc.setFont(m_skin->m_fontWindowText);
    dc.setBackgroundColor(m_skin->m_colorWindowBackground);
    dc.setForegroundColor(m_skin->m_colorWindowText);
    uint width = dc.getTextWidth(m_text, m_skin->m_fontWindowText);
    uint rectSize = getRect().getWidth();
    // Text which is wider than the control is drawn at the beginning
    uint x = 0;
    if (width >= rectSize)
        x = 0;
    else if (m_alignment == cTextControl::AlignRight)
        x = rectSize - width;
    else if (m_alignment == cTextControl::AlignCenter)
        x = rectSize/2 - width/2;
    dc.textout(x, 0, m_text);
}
