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

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/except/exception.h"
#include "xStl/except/trace.h"
#include "xStl/utils/algorithm.h"
#include "xStl/stream/basicIO.h"
#include "xStl/stream/fileStream.h"
#include "GWS/display.h"
#include "GWS/application.h"
#include "GWS/wnd.h"
#include "GWS/editbox.h"
#include "GWS/mainwnd.h"
#include "GWS/skin.h"
#include "GWS/dc.h"

// The skin to be used.
#include "GWS/MotifStyle/skin.h"
// My application include files
#include "notepad.h"

/*
 * notepad.cpp
 *
 * The notepad application. The text of the file "notepad.txt" (next to the
 * executable) is shown inside an edit-box. When the file is missing,
 * a built-in welcome text is shown instead.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

/*
 * The One and only global cApplication virtual instance.
 * Creates the application when the message-loop starts to run.
 */
cNotepadApp theapp;

/*
 * The properties for the notepad window.
 */
static const character NOTEPAD_TITLE[] = XSTL_STRING("Notepad");
static const guint NOTEPAD_WIDTH  = 700;
static const guint NOTEPAD_HEIGHT = 550;

// The file to be shown, next to the executable
static const character NOTEPAD_FILE[] = XSTL_STRING("notepad.txt");

// The text shown when NOTEPAD_FILE cannot be loaded
static const character NOTEPAD_WELCOME[] = XSTL_STRING(
    "Welcome to the GWS Notepad!\n"
    "\n"
    "GWS is a small C++ GUI toolkit. Its windows, buttons, edit-boxes,\n"
    "lists and pictures are built on top of the xStl library, and they\n"
    "run on the native window system (Win32 and macOS).\n"
    "\n"
    "This text is loaded from the file notepad.txt, installed next to\n"
    "the program. Edit that file and start the example again to see the\n"
    "changes.\n");

cNotepadApp::cNotepadApp() :
    m_editBox(NULL),
    m_font(18, true, false, "Courier New")
{
}

void cNotepadApp::createSkin()
{
    m_skin = cSmartPtr<cSkin>((cSkin*)(new cMotifSkin()));
}

bool cNotepadApp::initInstance()
{
    ASSERT(m_skin.getPointer() != NULL);

    /* Create main window */
    cMainWindow* mainWnd = m_skin->createMainWindow();
    m_mainWindow = cSmartPtr<cWnd>(mainWnd);
    mainWnd->create(m_display,     // The display to be use
                    NULL,          // There isn't any parent
                    m_skin,
                    NOTEPAD_TITLE,
                    cWnd::getCenterLocation(m_display, NOTEPAD_WIDTH, NOTEPAD_HEIGHT));

    /* Create the edit box */
    // The edit box will take all the client rectangle without the
    // 5,5 leftovers edge.
    cRect editboxRect = m_mainWindow->getClientRect();
    editboxRect = cRect(editboxRect.getUpperLeft() + cPoint(5,5),
                        editboxRect.getBottomRight() - cPoint(5,5));

    cEdit* editBox = m_skin->createNewEditbox();
    m_editBox = cSmartPtr<cWnd>(editBox);
    editBox->create(m_display,    // Display
                    m_mainWindow, // Parent
                    m_skin,       // Skin
                    editboxRect,  // Rectangle
                    // Window flags
                    cWnd::GWS_WNDFLAGS_CHILD |
                    cWnd::GWS_WNDFLAGS_WINDOW_BORDER |
                    cWnd::GWS_WNDFLAGS_USEBACKGROUND |
                    cWnd::GWS_WNDFLAGS_BACK_PAINT ,
                    // Viewport flags
                    cView::HorizontalScroller | cView::AutomaticHorizontalScroller |
                    cView::VerticalScroller   | cView::AutomaticVerticalScroller,
                    // Editbox flags,
                    cEdit::EditBoxMultiline);
    // Set the edit-box font.
    editBox->setFont(m_font);

    loadFile(NOTEPAD_FILE, editBox);

    return true;
}

void cNotepadApp::loadFile(const cString& filename, cEdit* editBox)
{
    /* Put initialize text inside the text-box */
    /* FOR NOW THE FILE CONTEXT IS A SIMPLE ASCII CHARACTER SET */
    cBuffer data;
    bool loaded = false;
    XSTL_TRY
    {
        cFileStream textFile(cApplication::getResourcePath(filename));
        textFile.readAllStream(data);
        loaded = true;
    }
    XSTL_CATCH(cException&)
    {
        TRACE(TRACE_MEDIUM, "Cannot open the notepad file, the built-in text is used");
    }

    if (!loaded)
    {
        editBox->setText(cString(NOTEPAD_WELCOME));
        return;
    }

    /* A 0x1A (Ctrl-Z) byte marks the end of a DOS text file */
    uint length = data.getSize();
    cBuffer::iterator end = find(data.begin(), data.end(), 0x1A);
    if (end != data.end())
    {
        length = end.getLocation();
    }

    /* Zero-terminate the text. An empty file leaves only the terminator */
    data.changeSize(length + 1);
    data[length] = 0;

    cString temporaryStorage((const char*)data.getBuffer());
    editBox->setText(temporaryStorage);
}
