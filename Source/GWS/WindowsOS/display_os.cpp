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
 * display_os.cpp
 *
 * Implementation of the DISPLAY on Windows operating system.
 *
 * This code will compile over all the Windows operating systems:
 *   95,98,NT, 2000,XP.
 *
 * IN THE NEAR FUTURE THERE WILL BE ADDED A FEATURE TO THIS CLASS WHICH WILL ALLOW
 * TO USE THE EXTENDED WINDOWS 2000 "DESKTOP" ENVIRONMENTS
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include <windows.h>
#include "GWS/displayOs.h"
#include "GWS/WindowsOS/h_display.h"

H_DISPLAY cDisplayOs::openDisplay(const cDisplayName* displayName)
{
    return 1;
}

void cDisplayOs::closeDisplay(H_DISPLAY hDisp)
{
}

guint cDisplayOs::getDisplayWidth(H_DISPLAY hDisp)
{
    RECT rect;
    GetWindowRect(GetDesktopWindow(), &rect);
    return static_cast<guint>(rect.right - rect.left);
}

guint cDisplayOs::getDisplayHeight(H_DISPLAY hDisp)
{
    RECT rect;
    GetWindowRect(GetDesktopWindow(), &rect);
    return static_cast<guint>(rect.bottom - rect.top);
}

/* Windows handle the threads internal */
/* Windows_score++ !!                  */
void cDisplayOs::lockDisplay(H_DISPLAY hDisp)
{
}

void cDisplayOs::unlockDisplay(H_DISPLAY hDisp)
{
}
