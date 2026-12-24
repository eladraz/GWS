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

/*
 * imageBackendClipboard.cpp
 *
 * The clipboard of the headless image backend (seam of the clipboard API): the same API as the X11
 * backend with no window system. The owned data is the portable state of clipboard.cpp; a
 * request is queued by cGwsImageBackend::clipboardRequest and answered by the next pump(),
 * exactly as an asynchronous X11 answer. loseClipboard() plays the part of another client
 * taking the selection (SelectionClear).
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "GWS/event.h"
#include "GWS/clipboard.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/imageBackend.h"
#include "GWS/imageBackendState.h"

// A request waiting for the next pump
struct cGwsImageClipRequest
{
    uint32 id;
    GwsClipboardSelection selection;
    cString target;
};

static cArray<cGwsImageClipRequest>* g_imageClipRequests = NULL;

static cArray<cGwsImageClipRequest>& imageClipRequests()
{
    if (g_imageClipRequests == NULL)
        g_imageClipRequests = new cArray<cGwsImageClipRequest>();
    return *g_imageClipRequests;
}

void imageClipboardReset()
{
    if (g_imageClipRequests != NULL)
        g_imageClipRequests->changeSize(0);
}

uint32 imageClipboardAnswer()
{
    if ((g_imageClipRequests == NULL) || g_imageClipRequests->isEmpty())
        return 0;

    // Take the queue first: a reply may not run a request of its own
    cArray<cGwsImageClipRequest> pending = *g_imageClipRequests;
    g_imageClipRequests->changeSize(0);

    for (uint32 i = 0; i < pending.getSize(); i++)
    {
        cGwsClipboardReply reply;
        reply.requestId = pending[i].id;
        reply.selection = (uint32)pending[i].selection;
        reply.mime = pending[i].target;
        if (pending[i].target == cString(GWS_CLIPBOARD_TARGETS))
        {
            cArray<cString> targets;
            cGwsLibraryOs::clipboardOwnedTargets(pending[i].selection, targets);
            reply.ok = (targets.getSize() > 0);
            reply.targets = targets;
        }
        else
        {
            reply.ok = cGwsLibraryOs::clipboardOwnedBytes(pending[i].selection, pending[i].target,
                                                          reply.bytes);
        }
        cGwsLibraryOs::clipboardReply(reply);
    }
    return pending.getSize();
}

void cGwsImageBackend::clipboardOwn(GwsClipboardSelection)
{
    // The data is already in the portable state: nothing else to claim in process
}

void cGwsImageBackend::clipboardRelease(GwsClipboardSelection)
{
}

void cGwsImageBackend::clipboardRequest(uint32 requestId, GwsClipboardSelection selection, const cString& target)
{
    cGwsImageClipRequest request;
    request.id = requestId;
    request.selection = selection;
    request.target = target;
    imageClipRequests().append(request);
}

void cGwsImageBackend::loseClipboard(GwsClipboardSelection selection)
{
    cGwsLibraryOs::clipboardLost(selection);
}
