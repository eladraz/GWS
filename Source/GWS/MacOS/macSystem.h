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
#ifndef __TBA_STL_GWS_MACOS_MACSYSTEM_H
#define __TBA_STL_GWS_MACOS_MACSYSTEM_H

/*
 * macSystem.h
 *
 * Include the Apple SDK headers and xStl in an order that compiles.
 *
 * xStl/types.h defines 'uint' as a macro and Windows-style BOOL/TRUE/FALSE.
 * Both clash with the SDK headers (sys/types.h 'typedef unsigned int uint'
 * and objc/objc.h 'typedef bool BOOL'). Therefore every macOS backend file
 * must include THIS header first, before any other GWS or xStl header:
 *   - the SDK headers are parsed before 'uint' becomes a macro;
 *   - xStl's 'typedef int BOOL' is renamed to a private name, so 'BOOL'
 *     keeps meaning the Objective-C type, and the SDK TRUE/FALSE are kept.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

/*
 * CoreServices (AERegistry.h, pulled in by Cocoa) declares an enumerator
 * named 'cApplication' which hides the GWS cApplication class. Rename the
 * Apple enumerator while the SDK headers are parsed.
 */
#define cApplication gwsAppleEventCApplication
#ifdef __OBJC__
    #import <Cocoa/Cocoa.h>
#endif
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <ImageIO/ImageIO.h>
#undef cApplication

#pragma push_macro("TRUE")
#pragma push_macro("FALSE")
#undef TRUE
#undef FALSE
#define BOOL XSTL_WINDOWS_BOOL
#include "xStl/types.h"
#undef BOOL
#undef TRUE
#undef FALSE
#pragma pop_macro("TRUE")
#pragma pop_macro("FALSE")

#endif // __TBA_STL_GWS_MACOS_MACSYSTEM_H
