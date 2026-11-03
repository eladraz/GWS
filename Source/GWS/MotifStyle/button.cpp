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
 * button.cpp
 *
 * MotifStyle implementation
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/MotifStyle/button.h"

cMotifStyleButton::cMotifStyleButton() :
    m_skin(NULL)
{
}

void cMotifStyleButton::create(const cDisplay&     display,
                               const cWnd*         parent,
                               cSmartPtr<cSkin>    skin,
                               const cString&      buttonName,
                               const cRect&        region,
                               cWnd::WindowFlags   flags,
                               commandType         command /* = cButton::NoCommand */,
                               cSmartPtr<cPackage> extra   /* = cSmartPtr<cPackage>(NULL)*/)

{
    m_skin = skin;
    cMButton::create(display,
                     parent,
                     skin,
                     buttonName,
                     region,
                     cWnd::GWS_WNDFLAGS_CHILD | cWnd::GWS_WNDFLAGS_WINDOW_BORDER,
                     command,
                     extra);
}

void cMotifStyleButton::onPaint(cDC &dc)
{
    ASSERT(m_skin.getPointer() != NULL);
    cRect windowRect = getClientRect();

    /* Select to MOTIF-STYLE skin preference font and colors */
    guint width  = windowRect.getWidth();
    guint height = windowRect.getHeight();

    /* Draw a rectangle of the window */
    switch (m_internalState)
    {
    case cButton::ButtonStateFocus:
    case cButton::ButtonStateNormal:
        dc.setBackgroundColor(m_skin->m_colorButtonFace);
        dc.setForegroundColor(m_skin->m_colorButtonFace);
        dc.fillRect(0, 0, width, height);
        dc.setForegroundColor(m_skin->m_colorButtonText);
        break;
    case cButton::ButtonStateUp:
        dc.setForegroundColor(m_skin->m_colorButtonFace);
        dc.fillRect(0, 0, width, height);
        dc.setBackgroundColor(m_skin->m_colorButtonFace);
        dc.setForegroundColor(m_skin->m_colorButtonText);

        /* Extend rectangle */
        dc.fillRect(0,         0,          width,      2);
        dc.fillRect(0,         height - 2, width, height);
        dc.fillRect(0,         0,          2,     height);
        dc.fillRect(width - 2, 0,          width, height);
        break;
    case cButton::ButtonStateDown:
        dc.setBackgroundColor(m_skin->m_colorButtonText);
        dc.setForegroundColor(m_skin->m_colorButtonText);
        dc.fillRect(0, 0, windowRect.getWidth(), windowRect.getHeight());
        dc.setForegroundColor(m_skin->m_colorButtonFace);
        break;
    }

    dc.setFont(m_skin->m_fontButtonText);

    /* Compute the position of the string and its location */

    if (m_buttonName.length() > 0)
    {
        guint cx = dc.getTextWidth (m_buttonName, m_skin->m_fontButtonText);
        guint cy = dc.getTextHeight(m_buttonName, m_skin->m_fontButtonText);
        guint x = (width  >> 1) - (cx >> 1);
        guint y = (height >> 1) - (cy >> 1);
        /* Draw the text of the button */
        dc.transparentTextout(x ,y, m_buttonName.getBuffer(), m_buttonName.length());
    }
}

void cMotifStyleButton::onCreate()
{
    invalidate();
}
