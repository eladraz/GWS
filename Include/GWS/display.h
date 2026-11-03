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

#ifndef __TBA_STL_GWS_DISPLAY_H
#define __TBA_STL_GWS_DISPLAY_H

/*
 * display.h
 *
 * Bridge for the "display" setting of the graphic system. The 'DISPLAY'
 * area is where the application window will be opened. The 'DISPLAY' can
 * be implement as the different computer or the different screen inside
 * the computer.
 *
 * This file uses the proxy stub of the Operation-System graphic system.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "GWS/gwsdef.h"
#include "GWS/exception.h"
#include "GWS/hdisplay.h"

/*
 * class cDisplayName
 *
 * This class encodes the hardware data for the display.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cDisplayName
{
    /*
     * Verify for downcast operator, some kind of safety for the OS creators.
     * Returns the number of the class.
     */
    virtual uint32 getType() = 0;

    /*
     * Virtual destructor. The display names are deleted through this base class.
     */
    virtual ~cDisplayName() {}
};

/*
 * class cDisplay
 *
 * Create and open an instance to display. The display can be describe as a
 * subclass of cDisplayName which encode which hardware device to be connected
 * to.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cDisplay
{
public:
    /*
     * Constructor according to a string describing the display
     *
     * displayName - OS implementation class which describes the display
     *               If this variable is NULL the default display is opened.
     *
     * Throws exception in case the display doesn't response.
     */
    cDisplay(const cDisplayName* displayName = NULL);

    /*
     * Copy constructor, operator =
     * Default implementation of compiler (copy all members)
     */

    /*
     * Destructor. Free the connection if establish.
     */
    ~cDisplay();

    // Members

    /*
     * Open link to a display describes by 'displayName'.
     *
     * displayName - OS implementation class which describes the display
     *               If this variable is NULL the default display is opened.
     *
     * Throws exception in case the display doesn't response.
     */
    void open(const cDisplayName* displayName);

    /*
     * Destroy the link to the display.
     */
    void close();

    /* Display attributes */

    /*
     * Returns the display width
     */
    guint getDisplayWidth();

    /*
     * Returns the display height
     */
    guint getDisplayHeight();

    // Threads safe-routines

    /*
     * Every thread how wants to use GWS system must locks the other threads from
     * accessing the GWS functions.
     */
    void lock();

    /*
     * Unlock the thread-safe mutex.
     */
    void unlock();

    /*
     * Return the handle for the display.
     */
    H_DISPLAY getHandle() const;

private:
    /*
     * The display handle. This variable compiles to the different operation
     * system struct.
     */
    H_DISPLAY hDisp;

    /*
     * Store the connection status
     */
    bool m_isInit;
};

#endif // __TBA_STL_GWS_DISPLAY_H
