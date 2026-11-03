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

#ifndef __TBA_STL_GWS_DISPLAYOS_H
#define __TBA_STL_GWS_DISPLAYOS_H

/*
 * displayOs.h
 *
 * Declare a standard function for the windowing system for displaying abilities.
 * Any OS that wishes to use the GWS library should implement OS depended code.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "GWS/display.h"
#include "GWS/hdisplay.h"

/*
 * class cDisplayOs
 *
 * A set of global display function used in cDisplay class.
 * Each Operation system should implement their code in here.
 *
 * This function are not C++ functions (although they wrapped as one), they
 * don't throw exception and cannot be accessed except by cDisplay functions.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cDisplayOs
{
protected:
    // Only cDisplay can access this functions.
    friend class cDisplay;

    /*
     * Open link to a display describes by 'displayName'.
     *
     * displayName - OS implementation class which describes the display
     *               If this variable is NULL the default display is opened.
     *
     * The function return NULL in case of failure.
     */
    static H_DISPLAY openDisplay(const cDisplayName* displayName);

    /*
     * Destroy the link to the display.
     */
    static void closeDisplay(H_DISPLAY hDisp);

    /*
     * Returns the display width
     *
     * hDisp - The display handle.
     */
    static guint getDisplayWidth(H_DISPLAY hDisp);

    /*
     * Returns the display height
     *
     * hDisp - The display handle.
     */
    static guint getDisplayHeight(H_DISPLAY hDisp);

    /*
     * Every thread how wants to use GWS system must locks the other threads from
     * accessing the GWS functions.
     *
     * hDisp - The display handle.
     */
    static void lockDisplay(H_DISPLAY hDisp);

    /*
     * Unlock the thread-safe mutex.
     *
     * hDisp - The display handle.
     */
    static void unlockDisplay(H_DISPLAY hDisp);
};

#endif // __TBA_STL_GWS_DISPLAYOS_H
