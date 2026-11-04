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
#ifndef __TBA_STL_GWS_UNIXOS_H_WND_H
#define __TBA_STL_GWS_UNIXOS_H_WND_H

/*
 * h_wnd.h
 *
 * Declare the handle H_WND for the X11 platform.
 *
 * H_WND is an opaque pointer to a cX11Window object. The object owns the X
 * window and its back-buffer pixmap. The full definition lives in
 * Source/GWS/UnixOS/x11Internal.h and is only visible to the X11 backend,
 * so this header (and every portable GWS header) never includes Xlib.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"

class cX11Window;

/* Typedef */
typedef cX11Window* H_WND;

/*
 * Per window extra data kept inside cWnd (cWnd::hHandleExtra).
 */
typedef struct
{
    /* The keyboard special buttons state */
    bool m_isShiftDown;
    bool m_isAltDown;
    bool m_isControlDown;
} H_EXTRA_DATA;

/* Define */
#define H_WND_NULL (NULL)

#endif // __TBA_STL_GWS_UNIXOS_H_WND_H
