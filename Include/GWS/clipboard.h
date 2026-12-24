/*
 * Copyright (c) 2000-2026, Elad Raz. All rights reserved.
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



#ifndef __TBA_STL_GWS_CLIPBOARD_H
#define __TBA_STL_GWS_CLIPBOARD_H

/*
 * clipboard.h
 *
 * Clipboard and primary selection: the data types of the
 * cGwsLibrary clipboard API (library.h). The X11 backend implements the ICCCM
 * selections CLIPBOARD and PRIMARY; the headless image backend keeps the
 * same data in process.
 *
 * Targets are named with the X atom names: "TARGETS", "UTF8_STRING", "STRING"
 * (Latin-1), "TEXT" and any other name such as "image/bmp". The library converts
 * between UTF8_STRING and STRING when it owns the data.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"

// The target that lists the targets of a selection (a reply of requestClipboardTargets).
#define GWS_CLIPBOARD_TARGETS      "TARGETS"
// UTF-8 text.
#define GWS_CLIPBOARD_UTF8         "UTF8_STRING"
// Latin-1 text (characters above U+00FF are sent as '?').
#define GWS_CLIPBOARD_STRING       "STRING"
// Text in the owner's choice of encoding (served as UTF-8 by GWS).
#define GWS_CLIPBOARD_TEXT         "TEXT"
// A device independent bitmap file (BMP bytes, the CF_DIB data).
#define GWS_CLIPBOARD_BMP          "image/bmp"

/*
 * Which selection (cGwsLibrary::setClipboardData and friends).
 */
enum GwsClipboardSelection
{
    // The CLIPBOARD selection (Ctrl+C / Ctrl+V).
    GWS_SELECTION_CLIPBOARD = 0,
    // The PRIMARY selection (select to copy, middle click to paste).
    GWS_SELECTION_PRIMARY   = 1
};

/*
 * class cGwsClipboardItem
 *
 * One piece of data offered by a selection: the target name ('mime') and its bytes.
 */
class cGwsClipboardItem
{
public:
    cGwsClipboardItem() {}
    cGwsClipboardItem(const cString& targetName, const cArray<uint8>& data) :
        mime(targetName), bytes(data) {}

    // The target name, for example "UTF8_STRING" or "image/bmp".
    cString mime;
    // The data in the format of the target.
    cArray<uint8> bytes;
};

/*
 * class cGwsClipboardReply
 *
 * The answer to a request (cGwsLibrary::requestClipboardTargets/requestClipboardData).
 * 'ok' is false when the request failed (no owner, the owner refused the target, the
 * transfer broke or timed out). For a TARGETS request 'targets' holds the target names
 * and 'mime' is "TARGETS"; otherwise 'bytes' holds the data of 'mime'.
 */
class cGwsClipboardReply
{
public:
    cGwsClipboardReply() :
        requestId(0), selection(GWS_SELECTION_CLIPBOARD), ok(false) {}

    // The id returned by the request.
    uint32 requestId;
    // GwsClipboardSelection of the request.
    uint32 selection;
    // false: the request failed (bytes and targets are empty).
    bool ok;
    // The requested target name.
    cString mime;
    // The data (ok and a data request).
    cArray<uint8> bytes;
    // The target names (ok and a TARGETS request).
    cArray<cString> targets;
};

#endif // __TBA_STL_GWS_CLIPBOARD_H
