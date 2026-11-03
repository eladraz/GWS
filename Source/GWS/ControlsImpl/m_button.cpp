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
 * m_button.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "GWS/wnd.h"
#include "GWS/button.h"
#include "GWS/dc.h"
#include "GWS/skin.h"
#include "GWS/ControlsImpl/m_button.h"

// The name of the button control name
static const char GWS_MBUTTON_CONTROLNAME[] = "Button";

cMButton::cMButton() :
    m_windowExtra(NULL),
    m_internalState(cButton::ButtonStateNormal)
{
}

void cMButton::create(const cDisplay&     display,
                      const cWnd*         parent,
                      cSmartPtr<cSkin>    skin,
                      const cString&      buttonName,
                      const cRect&        region,
                      cWnd::WindowFlags   flags,
                      commandType         command /* = cButton::NoCommand */,
                      cSmartPtr<cPackage> extra   /* = NULL */)
{
    // Create a normal window with "button" name.
    cWnd::create(display, parent, GWS_MBUTTON_CONTROLNAME, region, cColor(), flags);

    // Save the title for the button
    m_buttonName    = buttonName;

    // Save the command and the extra data to be sent.
    m_windowCommand = command;
    m_windowExtra   = extra;
}

void cMButton::onClick()
{
    if (m_windowCommand != INVALID_COMMAND)
    {
        (const_cast<cWnd*>(m_parent))->onCommand(m_windowCommand, m_windowExtra);
    }
}

void cMButton::onDblClick()
{
    onClick();
}

void cMButton::onEnter()
{
    m_internalState = cButton::ButtonStateUp;
    invalidate(false);
}

void cMButton::onLeave()
{
    m_internalState = cButton::ButtonStateNormal;
    invalidate(false);
}

void cMButton::onLButtonDown(uint32 nFlags, const cPoint& point)
{
    m_internalState = cButton::ButtonStateDown;
    invalidate(false);
}

void cMButton::onLButtonUp(uint32 nFlags, const cPoint& point)
{
    if (m_internalState == cButton::ButtonStateDown)
    {
        /* Generate click event */
        onClick();
    }

    m_internalState = cButton::ButtonStateUp;
    invalidate(false);
}

void cMButton::onLButtonDoubleDown(uint32 flags, const cPoint& point)
{
    onDblClick();
}
