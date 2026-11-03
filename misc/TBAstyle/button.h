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

#ifndef __TBA_STL_GWS_TBAstyle_BUTTON_H
#define __TBA_STL_GWS_TBAstyle_BUTTON_H


/*
 * button.h
 *
 * Create a TBA button.
 * TBA button is a button where the
 * pixmap are replcaing when the user
 * move the curssor over them.
 */

#include "xStl/types.h"
#include "xStl/string.h"
#include "xStl/GWS/wnd.h"
#include "xStl/GWS/dc.h"
#include "xStl/GWS/font.h"
#include "xStl/GWS/pixmap.h"
#include "xStl/GWS/ControlsImpl/m_button.h"

/*
 * cTBAButton
 *
 * Draw the motif button handle the communication.
 */
class cTBAButton : public cMButton
{
public:
	cTBAButton(cPixmap & pixN,
               cPixmap & pixU,
               cPixmap & pixD);
	~cTBAButton() {};

    virtual void create(cDisplay & display, cWnd * parent,
                        cSkin *skin,
                        cString button_name, cRect region,
	                    DWORD flags,
	                    DWORD command = NO_COMMAND, void *extra = NULL);


	/* Message cracking */
	virtual void OnPaint(cDC & dc);
	virtual void OnCreate() { invalidate(); }

private:
    cPixmap m_pixN, m_pixU, m_pixD;
};



/*
 * IMPLEMENTATION OF THE BUTTON
 *
 * Draw the button window, handle the incomming and the
 * outgoing function dispatch.
 */

cTBAButton::cTBAButton(cPixmap & pixN, cPixmap & pixU, cPixmap & pixD) :
    m_pixN(pixN),
    m_pixU(pixU),
    m_pixD(pixD)
{
}



void cTBAButton::create(cDisplay & display, cWnd * parent,
                        cSkin *skin,
                        cString button_name, cRect region,
	                    DWORD flags,
	                    DWORD command /* = NO_COMMAND*/, void *extra /* = NULL*/)
{
    cMButton::create(display, parent, skin, button_name, region, GWS_WNDFLAGS_CHILD, command, extra);
}


/*
 * cTBAButton::OnPaint()
 *
 * Draw the button of the screen
 */
void cTBAButton::OnPaint(cDC &dc)
{
    /* Put the right image */
	switch (m_internal_state)
	{
	case BUTTON_STATE_FOCUS:
	case BUTTON_STATE_NORMAL:
		dc.draw(0,0, m_pixN);
		break;
	case BUTTON_STATE_UP:
		dc.draw(0,0, m_pixU);
		break;
	case BUTTON_STATE_DOWN:
		dc.draw(0,0, m_pixD);
		break;
	}
}


#endif
