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

#ifndef __TBA_STL_GWS_EXCEPTION_H
#define __TBA_STL_GWS_EXCEPTION_H

/*
 * exception.h
 *
 * Define the exception group for the GWS.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/except/exception.h"


#define GWS_EXCEPTION_BASE  (4096)

#define GWS_ERROR_UNKNOWN          (0 + GWS_EXCEPTION_BASE)
#define GWS_ERROR_DISPLAY          (1 + GWS_EXCEPTION_BASE)
#define GWS_ERROR_APPLICATION_INIT (2 + GWS_EXCEPTION_BASE)
#define GWS_ERROR_NO_SKINS         (3 + GWS_EXCEPTION_BASE)
// Library mode (see GWS/library.h)
#define GWS_ERROR_NOT_INITIALIZED  (4 + GWS_EXCEPTION_BASE)
#define GWS_ERROR_BAD_SURFACE      (5 + GWS_EXCEPTION_BASE)
#define GWS_ERROR_UNSUPPORTED      (6 + GWS_EXCEPTION_BASE)
// Image backend and input scripts
#define GWS_ERROR_SCRIPT           (7 + GWS_EXCEPTION_BASE)
#define GWS_ERROR_IMAGE_IDLE       (8 + GWS_EXCEPTION_BASE)
// Cursors: an unknown cursor handle, or an image that cannot be a cursor
#define GWS_ERROR_BAD_CURSOR       (9 + GWS_EXCEPTION_BASE)

/*
 * class cGwsException
 *
 * Basic exception for the GWS system.
 *
 * Like every xStl exception, the first two constructor arguments are the
 * source file and line where the exception was thrown. Use it through
 * XSTL_THROW(cGwsException, msgId).
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cGwsException : public cException
{
public:
    /*
     * Normal constructor. See cException.
     */
    cGwsException(char* file, uint32 line, const character* msg, uint32 msgId = 0);

    /*
     * Construct GWS exception according to GWS error code.
     */
    cGwsException(char* file, uint32 line, uint32 msgId = 0);

    /*
     * Virtual destructor.
     */
    virtual ~cGwsException();
};

#endif // __TBA_STL_GWS_EXCEPTION_H
