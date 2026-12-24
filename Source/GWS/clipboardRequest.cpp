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
 * clipboardRequest.cpp
 *
 * The requestor side of the portable clipboard: the asynchronous requests, the replies they
 * get from the backends (cGwsLibraryOs::clipboardReply), and the blocking helpers that pump the library
 * until a reply comes.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/array.h"
#include "xStl/except/exception.h"
#include "GWS/exception.h"
#include "GWS/event.h"
#include "GWS/clipboard.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"

/////////////////////////////////////////////////////////////////////////////
// State (requests and replies). Allocated on first use and never freed.

static cArray<cGwsClipboardReply>* g_clipReplies = NULL;
static cArray<uint32>*            g_clipAbandoned = NULL;
static uint32                     g_clipNextId = 1;

static cArray<cGwsClipboardReply>& replyArray()
{
    if (g_clipReplies == NULL)
        g_clipReplies = new cArray<cGwsClipboardReply>();
    return *g_clipReplies;
}

static cArray<uint32>& abandonedArray()
{
    if (g_clipAbandoned == NULL)
        g_clipAbandoned = new cArray<uint32>();
    return *g_clipAbandoned;
}


// Throws GWS_ERROR_UNSUPPORTED for a value that is not a selection
static void requireSelection(GwsClipboardSelection selection)
{
    if (((uint32)selection) > (uint32)GWS_SELECTION_PRIMARY)
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
}

// Throws GWS_ERROR_NOT_INITIALIZED unless the library is initialized
static void requireLibrary()
{
    if (!cGwsLibrary::isInitialized())
        XSTL_THROW(cGwsException, GWS_ERROR_NOT_INITIALIZED);
}

/////////////////////////////////////////////////////////////////////////////
// Requestor side (portable helpers)

void cGwsLibraryOs::clipboardReply(const cGwsClipboardReply& reply)
{
    // A reply nobody waits for any more (waitClipboardReply timed out) is dropped
    cArray<uint32>& abandoned = abandonedArray();
    for (uint32 i = 0; i < abandoned.getSize(); i++)
    {
        if (abandoned[i] == reply.requestId)
        {
            abandoned[i] = abandoned[abandoned.getSize() - 1];
            abandoned.changeSize(abandoned.getSize() - 1);
            return;
        }
    }
    if (!cGwsLibrary::isInitialized())
        return;

    replyArray().append(reply);
    cGwsEvent event;
    event.clear();
    event.type = GWS_EVENT_CLIPBOARD_DATA;
    event.timeMs = cGwsLibrary::nowMs();
    event.requestId = reply.requestId;
    event.selection = reply.selection;
    cGwsLibraryOs::queueNative(event);
}

void cGwsLibraryOs::clipboardRequestReset()
{
    if (g_clipReplies != NULL)
        g_clipReplies->changeSize(0);
    if (g_clipAbandoned != NULL)
        g_clipAbandoned->changeSize(0);
}

/////////////////////////////////////////////////////////////////////////////
// cGwsLibrary: clipboard requests

uint32 cGwsLibrary::requestClipboardTargets(GwsClipboardSelection selection)
{
    requireLibrary();
    requireSelection(selection);
    uint32 id = g_clipNextId++;
    cGwsLibraryOs::clipboardRequest(id, selection, cString(GWS_CLIPBOARD_TARGETS));
    return id;
}

uint32 cGwsLibrary::requestClipboardData(GwsClipboardSelection selection, const cString& target)
{
    requireLibrary();
    requireSelection(selection);
    uint32 id = g_clipNextId++;
    cGwsLibraryOs::clipboardRequest(id, selection, target);
    return id;
}

bool cGwsLibrary::takeClipboardReply(uint32 requestId, cGwsClipboardReply& reply)
{
    requireLibrary();
    cArray<cGwsClipboardReply>& replies = replyArray();
    for (uint32 i = 0; i < replies.getSize(); i++)
    {
        if (replies[i].requestId == requestId)
        {
            reply = replies[i];
            replies[i] = replies[replies.getSize() - 1];
            replies.changeSize(replies.getSize() - 1);
            cGwsLibraryOs::dropClipboardEvent(requestId);
            return true;
        }
    }
    return false;
}

bool cGwsLibrary::waitClipboardReply(uint32 requestId, cGwsClipboardReply& reply, uint32 timeoutMs)
{
    requireLibrary();
    uint64 start = cGwsLibrary::nowMs();
    for (;;)
    {
        if (takeClipboardReply(requestId, reply))
            return true;

        uint64 elapsed = cGwsLibrary::nowMs() - start;
        if ((timeoutMs != GWS_WAIT_FOREVER) && (elapsed >= timeoutMs))
            break;
        uint32 left = (timeoutMs == GWS_WAIT_FOREVER) ? GWS_WAIT_FOREVER : (uint32)(timeoutMs - elapsed);
        pumpEvents(true, left);
    }

    // The answer, when it comes, is dropped
    abandonedArray().append(requestId);
    return false;
}

bool cGwsLibrary::getClipboardTargets(GwsClipboardSelection selection, cGwsClipboardReply& reply,
                                      uint32 timeoutMs)
{
    return waitClipboardReply(requestClipboardTargets(selection), reply, timeoutMs);
}

bool cGwsLibrary::getClipboardData(GwsClipboardSelection selection, const cString& target,
                                   cGwsClipboardReply& reply, uint32 timeoutMs)
{
    return waitClipboardReply(requestClipboardData(selection, target), reply, timeoutMs);
}
