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

#ifndef __TBA_VISIO_H
#define __TBA_VISIO_H

/*
 * visio.h
 *
 * Header of the VISION example. The application loads a BMP background and a
 * GIF overlay, splits them into RGB layers, merges the layers with the Vision
 * merge filter and shows the result in the main window.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/skin.h"
#include "GWS/application.h"
#include "GWS/wnd.h"
#include "GWS/dc.h"
#include "GWS/pixmap.h"
#include "Vision/image/image.h"

/*
 * class cMyApp
 *
 * The VISION application. Builds the merged image and creates the main window.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMyApp : public cApplication
{
public:
    /*
     * Constructor. Init the application.
     */
    cMyApp();

    // Virtual functions

    /*
     * Callback function. Called to init the m_skin member for the application
     * requested skin.
     */
    virtual void createSkin();

    /*
     * Callback function. Loads the layers, merges them and creates the main
     * window which shows the result.
     *
     * Returns 'true' if the application succeeded with the initialize.
     */
    virtual bool initInstance();
};

/*
 * class cMyWnd
 *
 * The main window of the application. Draws the merged image and the merged
 * image with a blurred overlay.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMyWnd : public cWnd
{
public:
    /*
     * Constructor. The pixmaps are located over 'display'.
     */
    cMyWnd(const cDisplay& display);

    /*
     * Convert the images into the pixmaps which are drawn by onPaint.
     *
     * Throws exception in case of failure.
     */
    void setImages(const cImage& merged, const cImage& blurred);

    // Callback functions
    virtual void onPaint(cDC& dc);

private:
    // The merged image, as a device dependent pixmap
    cPixmap m_merged;

    // The merged image with a blurred overlay, as a device dependent pixmap
    cPixmap m_blurred;
};

#endif // __TBA_VISIO_H
