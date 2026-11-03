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

#ifndef __TBA_STL_GWS_GWSDEF_H
#define __TBA_STL_GWS_GWSDEF_H

/*
 * gwsdef.h
 *
 * Globals definitions for the GWS system.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"

/*
 * The window-system backend. Exactly one of these is defined:
 *   GWS_WIN32 - Windows, Win32/GDI    (Source/GWS/WindowsOS)
 *   GWS_COCOA - macOS, Cocoa          (Source/GWS/MacOS)
 *   GWS_X11   - Linux/Unix, X11/Xlib  (Source/GWS/UnixOS)
 *
 * X11 is the default on Linux. Defining GWS_BACKEND_X11 selects it on macOS
 * as well (CMake: -DGWS_BACKEND=X11), which is useful for testing the X11
 * backend against XQuartz/Homebrew Xlib. Note that macOS defines both
 * XSTL_MACOSX and XSTL_LINUX.
 */
#if defined(XSTL_WINDOWS)
    #define GWS_WIN32
#elif defined(GWS_BACKEND_X11) || (defined(XSTL_LINUX) && !defined(XSTL_MACOSX))
    #define GWS_X11
#elif defined(XSTL_MACOSX)
    #define GWS_COCOA
#else
    #error "Unsupported platform!"
#endif

/*
 * The screen position and pixel format can be different from graphic system
 * to other. It can be 16 bit and it can be 32 bit.
 */
typedef int32  gint;
typedef uint32 guint;

/*
 * The command messages data-type. Define as a 32bit identifier.
 * The command used in the cWnd::command notification and in the button
 * internal command system, which connected to this typedef.
 */
typedef uint32 commandType;

/*
 * The trace-level for the GWS messages
 */
#define GWS_TRACE_LEVEL (TRACE_VERY_LOW)


/*
 * Upper-left corner. This is the initialize for the upper-left corner.
 * This value stand on (0,0) for monolic coordinate or (width,height)
 * for other.
 */
extern const guint UPPER_LEFT_X;
extern const guint UPPER_LEFT_Y;

/*
 * True when the upper-left corner is smaller in values from the right-bottom
 * corner.
 * False for windowing system which (width,height) is the upper-left corner and
 * (0,0) is the right-bottom corner.
 *
 * TODO:
 *  Enable the two other coordinate worlds where (0,height) is the first point
 *  or the (width,0) is the first point.
 *  This methods weren't implement since the are rarely used...
 */
extern const bool UPPER_LEFT_SMALLER;


/*
 * class cPackage
 *
 * Interface for all message delivery and data to be sends between the
 * window. The class supports some kind of protection.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cPackage {
public:
    /*
     * Virtual destructor.
     */
    virtual ~cPackage() {};

    /*
     * Returns the downcast class.
     * This function is for safety only.
     * The system suggest to manage the 'types' of the class inside a file
     * called 'package.h'
     */
    virtual uint32 getType() const = 0;
};

#endif // __TBA_STL_GWS_GWSDEF_H
