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
 *   U    U  N    N  IIIII X     X
 *   U    U  NN   N    I    X   X
 *   U    U  N N  N    I     X X
 *   U    U  N  N N    I      X
 *   U    U  N   NN    I     X X
 *    UUUU   N    N  IIIII  X   X     XLib terminals
 *
 * (C) Elad Raz
 * T.B.A.
 */

#ifndef __TBA_STL_GWS_UINX_DISPLAYOS_H
#define __TBA_STL_GWS_UNIX_DISPLAYOS_H

/*
 * display_os.h
 *
 * Implementation of the DISPLAY
 * on Unix enviroment system
 *
 * This code will compile over the
 * XLib supported machine.
 *
 * Compile withe the -lX11
 */


/* Xlib include files */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xos.h>
#include <X11/Xatom.h>



/* The Display settings and access token */
struct DISPLAY_ENV
{
	Display *display;
	Screen  *screen;
	unsigned int screen_num;
};

typedef struct DISPLAY_ENV * H_DISPLAY;


#define DISPLAY_NULL   (NULL)
#define DEFAULT_SCREEN (-1)



/*
 * Display functions
 *
 * These are the function needed for the cDisplay
 * class.
 */
H_DISPLAY displayos_OpenDisplay(const char * display_name, int screen_num)
{
	H_DISPLAY ret = new DISPLAY_ENV;

	/* Try to connect to the XLib server */
	ret->display = NULL;
	ret->display = XOpenDisplay(display_name);
	if (ret->display == NULL)
	{
		/* Display open error */
		delete ret;
		return NULL;
	}

	if (screen_num == DEFAULT_SCREEN)
	{
		ret->screen_num = DefaultScreen(ret->display);
		ret->screen     = DefaultScreenOfDisplay(ret->display);
	} else
	{
		ret->screen_num = screen_num;
		ret->screen     = ScreenOfDisplay(ret->display, screen_num);

	}
	return ret;
};


void displayos_CloseDisplay(H_DISPLAY hDisp)
{
	XCloseDisplay(hDisp->display);
	delete hDisp;
};



/* Multi-threads routines */
void displayos_LockDisplay(H_DISPLAY hDisp)
{
    XLockDisplay(hDisp->display);
}

void displayos_UnlockDisplay(H_DISPLAY hDisp)
{
    XUnlockDisplay(hDisp->display);
}



unsigned int displayos_GetDisplayWidth(H_DISPLAY hDisp)
{
	return DisplayWidth(hDisp->display, hDisp->screen_num);
}

unsigned int displayos_GetDisplayHeight(H_DISPLAY hDisp)
{
	return DisplayHeight(hDisp->display, hDisp->screen_num);
}


#endif
