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
 * exception.cpp
 *
 * Basic exception for the GWS system.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"
#include "xStl/types.h"
#include "xStl/data/char.h"
#include "xStl/except/exception.h"
#include "GWS/exception.h"


/*
 * The messages of the GWS error codes. The index is the error code minus
 * GWS_EXCEPTION_BASE.
 */
static const character* const GWS_ERROR[] = {
    XSTL_STRING("GWS Undefined exception"),
    XSTL_STRING("Display error"),
    XSTL_STRING("cApplication object already exist in the system"),
    XSTL_STRING("No skin defined in the system")
};

static const character* const GWS_UNKNOWN_EXCEPTION = XSTL_STRING("GWS unknown error");

cGwsException::cGwsException(char* file, uint32 line, const character* msg, uint32 msgId /* = 0*/) :
    cException(file, line, msg, msgId)
{
}

cGwsException::cGwsException(char* file, uint32 line, uint32 msgId /* = 0*/) :
    cException(file, line, msgId)
{
    // The base class does not know the GWS messages, so look them up here.
    uint32 index = msgId - GWS_EXCEPTION_BASE;
    if ((msgId >= GWS_EXCEPTION_BASE) &&
        (index < sizeof(GWS_ERROR) / sizeof(GWS_ERROR[0])))
    {
        changeMessageString(GWS_ERROR[index]);
    } else
    {
        changeMessageString(GWS_UNKNOWN_EXCEPTION);
    }
}

cGwsException::~cGwsException()
{
}
