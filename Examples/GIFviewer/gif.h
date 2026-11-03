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

#ifndef __TBA_GIFVIEWER_GIF_H
#define __TBA_GIFVIEWER_GIF_H

/*
 * gif.h
 *
 * Include file of the GIF viewer example. The viewer shows the first frame of
 * a GIF file (sample.gif) in a skinned main-window sized to the picture.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/smartptr.h"
#include "GWS/gwsdef.h"
#include "GWS/skin.h"
#include "GWS/application.h"
#include "GWS/wnd.h"


/*
 * class cMyApp
 *
 * The GIF viewer application. The main-window is created from the skin and
 * contains a pixmap-control which shows the picture.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMyApp : public cApplication
{
public:
    /*
     * Constructor and destructor.
     */
    cMyApp();
    ~cMyApp();

    /*
     * Callback function. Called to init the m_skin member (the Motif skin).
     */
    virtual void createSkin();

    /*
     * Callback function. Load the GIF file and create the main-window.
     */
    virtual bool initInstance();

private:
    // The pixmap-control which shows the picture
    cSmartPtr<cWnd> m_pixmapControl;
};


#endif
