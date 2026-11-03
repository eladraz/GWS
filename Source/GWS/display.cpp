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

/*
 * display.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "GWS/display.h"
#include "GWS/displayOs.h"

cDisplay::cDisplay(const cDisplayName* displayName /* = NULL*/) :
    hDisp(DISPLAY_NULL),
    m_isInit(false)
{
    open(displayName);
}

cDisplay::~cDisplay()
{
    if (m_isInit)
    {
        close();
    }
}

void cDisplay::open(const cDisplayName* displayName)
{
    hDisp = cDisplayOs::openDisplay(displayName);
    if (hDisp == DISPLAY_NULL)
    {
        XSTL_THROW(cGwsException, GWS_ERROR_DISPLAY);
    }
    // Only a successfully opened display is closed by the destructor.
    m_isInit = true;
}

void cDisplay::close()
{
    if (hDisp != DISPLAY_NULL)
    {
        cDisplayOs::closeDisplay(hDisp);
    }
    hDisp = DISPLAY_NULL;
    m_isInit = false;
}

guint cDisplay::getDisplayWidth()
{
    return cDisplayOs::getDisplayWidth(hDisp);
}

guint cDisplay::getDisplayHeight()
{
    return cDisplayOs::getDisplayHeight(hDisp);
}

void cDisplay::lock()
{
    cDisplayOs::lockDisplay(hDisp);
}

void cDisplay::unlock()
{
    cDisplayOs::unlockDisplay(hDisp);
}

H_DISPLAY cDisplay::getHandle() const
{
    return hDisp;
}
