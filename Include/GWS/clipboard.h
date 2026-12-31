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

/**
 * @addtogroup gws_clipboard
 * @{
 */

/**
 * @file clipboard.h
 * @brief Clipboard data types and targets used by cGwsLibrary.
 *
 * @details Targets use names such as "TARGETS", "UTF8_STRING", "STRING",
 * "TEXT" or a MIME type such as "image/bmp". The owner-side library converts
 * between UTF8_STRING and STRING when it owns the data. X11 implements the
 * CLIPBOARD and PRIMARY selections; the image backend keeps selections in
 * process. Native Windows and macOS backends provide the text convenience
 * methods through the system clipboard, but do not implement these other
 * selection APIs natively.
 *
 * @author Elad Raz
 */

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"

/** @brief Target name that requests the list of available selection targets. */
#define GWS_CLIPBOARD_TARGETS      "TARGETS"
/** @brief Target name for UTF-8 text. */
#define GWS_CLIPBOARD_UTF8         "UTF8_STRING"
/** @brief Target name for Latin-1 text; unrepresentable UTF-8 characters become '?'. */
#define GWS_CLIPBOARD_STRING       "STRING"
/** @brief Target name for text in the owner's encoding, served as UTF-8 by GWS. */
#define GWS_CLIPBOARD_TEXT         "TEXT"
/** @brief Target name for BMP image data. */
#define GWS_CLIPBOARD_BMP          "image/bmp"

/**
 * @brief A selection supported by the clipboard and selection API.
 *
 * @details X11 supports both selections. The image backend provides in-process
 * selection data. Native Windows and macOS backends do not provide these
 * selection APIs; their text convenience methods use the native clipboard.
 */
enum GwsClipboardSelection
{
    /** @brief The standard clipboard selection (copy and paste). */
    GWS_SELECTION_CLIPBOARD = 0,
    /** @brief The X11 PRIMARY selection (selection-copy and middle-click paste). */
    GWS_SELECTION_PRIMARY   = 1
};

/**
 * @brief One target and its bytes offered by a clipboard selection.
 * @details The target name is stored in mime; bytes contains data encoded for that target.
 */
class cGwsClipboardItem
{
public:
    /** @brief Construct an empty clipboard item. */
    cGwsClipboardItem() {}

    /**
     * @brief Construct an item with a target name and its data.
     * @param targetName Target name, such as GWS_CLIPBOARD_UTF8 or "image/bmp".
     * @param data Bytes encoded for targetName.
     */
    cGwsClipboardItem(const cString& targetName, const cArray<uint8>& data) :
        mime(targetName), bytes(data) {}

    /** @brief Target name that identifies the encoding or format of bytes. */
    cString mime;

    /** @brief Data encoded according to mime. */
    cArray<uint8> bytes;
};

/**
 * @brief The result of a clipboard target or data request.
 * @details A failed backend reply has ok set to false. For a target-list reply,
 * mime is GWS_CLIPBOARD_TARGETS and targets contains the names. For a data
 * reply, mime identifies the requested target and bytes contains its data.
 */
class cGwsClipboardReply
{
public:
    /** @brief Construct a failed reply for the CLIPBOARD selection with request id zero. */
    cGwsClipboardReply() :
        requestId(0), selection(GWS_SELECTION_CLIPBOARD), ok(false) {}

    /** @brief Identifier assigned to the request that produced this reply. */
    uint32 requestId;

    /** @brief GwsClipboardSelection value to which the request was sent. */
    uint32 selection;

    /** @brief True when the requested data or target list was obtained. */
    bool ok;

    /** @brief Requested target name, or GWS_CLIPBOARD_TARGETS for a target-list request. */
    cString mime;

    /** @brief Returned data for a successful data request. */
    cArray<uint8> bytes;

    /** @brief Available target names for a successful target-list request. */
    cArray<cString> targets;
};

/** @} */

#endif // __TBA_STL_GWS_CLIPBOARD_H
