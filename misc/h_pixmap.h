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
 * W       W  IIIII   N     N
 *  W     W     I     NN    N
 *  W  W  W     I     N N   N
 *  W  W  W     I     N  N  N
 *  W  W  W     I     N   N N
 *   WW WW    IIIII   N     N  dows version (95,98,NT,2000,XP)
 *
 * (C) T.B.A.
 */
#ifndef __TBA_STL_GWS_PIXMAP_H_WINDOWSOS
#define __TBA_STL_GWS_PIXMAP_H_WINDOWSOS

/*
 * h_pixamp.h
 *
 * OS implementation of the PIXMAP. The PIXMAP will be a reference count
 * into the BITMAPINFO* member.
 */



/* Include files */
#include <windows.h>
#include <windef.h>
#include <wingdi.h>

#include "xStl/types.h"
#include "xStl/except/exception.h"
#include "xStl/data/string.h"
#include "xStl/os/mutex.h"

//#include "Vision/image/image.h"


/*
 * Declare the pixmap class
 *
 * All the fields are necessary for the drawing
 * This class is implemented as a PROTECTED refrence counter,
 * so many class will be using the same PIXMAP
 */
class PIXMAP
{
public:
    PIXMAP() :
      mutex(cMutex::createNewMutex())
    {
        /* Create the refrence counter */
        refcount = new unsigned int(1);
        info   = new (BITMAPINFO *);
        *info  = NULL;
        biBits = new cStream;
    };
    ~PIXMAP()
    {
        mutex.lock();
        (*refcount)--;
        if (*refcount == 0)
        {
            /* Garbage collection */
            delete biBits;
            if (*info != NULL)
                delete[] (*info);
            delete info;
            delete refcount;
        }
        mutex.unlock();
    };

    PIXMAP(const PIXMAP &other) :
        mutex(cMutex::createNewMutex()) // Temporary empty mutex
    {
        *this = other;
    }

    const PIXMAP & operator = (const PIXMAP &other)
    {
        if (this != &other)
        {
            this->mutex.copy(other.mutex);
            this->mutex.lock();
            this->refcount = other.refcount;
            this->info     = other.info;
            this->biBits   = other.biBits;
            (*this->refcount)++;
            this->mutex.unlock();
        }

        return *this;
    }

public:
    /* Members */
    unsigned int *refcount;
    BITMAPINFO   **info;
    cStream      *biBits;
    cMutex        mutex;
};

#endif // __TBA_STL_GWS_PIXMAP_H_WINDOWSOS
