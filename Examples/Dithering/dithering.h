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

#ifndef __MYAPP_T_DITHERING_H
#define __MYAPP_T_DITHERING_H

/*
 * dithering.h
 *
 * Include file of the main application
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/application.h"
#include "GWS/wnd.h"
#include "GWS/dc.h"
#include "GWS/pixmap.h"
#include "GWS/skin.h"
#include "Vision/image/image.h"

/*
 * The source picture. The CMake build copies the file next to the executable,
 * where cApplication::getResourcePath finds it.
 */
#define IMAGE_FILENAME XSTL_STRING("katie.bmp")


/*
 * class cMyApp
 *
 * The cMyApp header file.
 */
class cMyApp : public cApplication
{
public:
    cMyApp();
    virtual ~cMyApp();

    /* Virtual functions */
    virtual void createSkin();
    virtual bool initInstance();

    /*
     * DEPRECATED: block based dithering, kept for reference only.
     * Returns immediately, use the error diffusion in dithering.cpp.
     */
    void createDithering(const cImage& source, cImage& target);

private:
    /* Load IMAGE_FILENAME, or a generated image if the file is missing */
    void loadSource(cImage& image);
};


/*
 * class cMyWnd
 *
 * The main window of the application
 */
class cMyWnd : public cWnd
{
public:
    cMyWnd()  {}
    virtual ~cMyWnd() {}

    virtual void onPaint(cDC& dc);

    // The dithered picture
    cSmartPtr<cPixmap> m_show;
};


#endif
