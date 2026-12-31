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
#include "GWS/skin.h"
#include "GWS/dc.h"
#include "GWS/splitView.h"
#include "GWS/statusBar.h"

#include "GWS/ModernStyle/modernSkin.h"
#include "GWS/ModernStyle/style.h"
// My application include files
#include "notepad.h"

/*
 * notepad.cpp
 *
 * The notepad application. The text of the file "notepad.txt" (next to the
 * executable) is shown beside an independent, session-only scratch editor.
 * When the file is missing, a built-in welcome text is shown instead.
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
static const guint NOTEPAD_WIDTH  = 940;
static const guint NOTEPAD_HEIGHT = 550;
static const guint NOTEPAD_STATUS_HEIGHT = 28;
static const guint NOTEPAD_PADDING = 8;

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

static const character NOTEPAD_SCRATCH[] = XSTL_STRING(
    "Scratch pad\n"
    "-----------\n"
    "Keep notes here while\n"
    "editing notepad.txt.\n"
    "\n"
    "Notes are not saved.\n");

/*
 * Main-window sizing for the editor split and status strip.
 */
class cNotepadMainWindow : public cWnd
{
public:
    cNotepadMainWindow() : m_splitView(NULL), m_statusBar(NULL) {}

    void setLayoutChildren(cWnd* splitView, cWnd* statusBar)
    {
        m_splitView = splitView;
        m_statusBar = statusBar;
    }

    void layoutChildren()
    {
        if (m_splitView == NULL || m_statusBar == NULL)
            return;

        const cModernStyle& style = cModernStyle::current();
        const cRect client = getClientRect();
        const gint padding = style.px(NOTEPAD_PADDING);
        const gint statusHeight = style.px(NOTEPAD_STATUS_HEIGHT);
        const gint left = client.getUpperLeftX() + padding;
        const gint top = client.getUpperLeftY() + padding;

        gint right = client.getBottomRightX() - padding;
        if (right < left) right = left;
        gint statusBottom = client.getBottomRightY() - padding;
        if (statusBottom < top) statusBottom = top;
        gint statusTop = statusBottom - statusHeight;
        if (statusTop < top) statusTop = top;
        const gint statusAreaHeight = statusBottom > statusTop ? statusBottom - statusTop : 0;
        gint splitBottom = statusTop - padding;
        if (splitBottom < top) splitBottom = top;

        m_splitView->setWindowRect(cRect(left, top, right, splitBottom));
        m_statusBar->setWindowRect(cRect(left, statusTop, right,
                                         statusTop + statusAreaHeight));
    }

    virtual void onSize(guint width, guint height)
    {
        cWnd::onSize(width, height);
        layoutChildren();
    }

    virtual void onDestroy()
    {
        m_splitView = NULL;
        m_statusBar = NULL;
        cWnd::onDestroy();
    }

private:
    cWnd* m_splitView;
    cWnd* m_statusBar;
};

cNotepadApp::cNotepadApp() :
    m_splitView(NULL),
    m_editBox(NULL),
    m_scratchEdit(NULL),
    m_statusBar(NULL),
    m_font(14, false, false, XSTL_STRING("Courier New"))
{
}

cNotepadApp::~cNotepadApp()
{
    cNotepadMainWindow* mainWnd =
        static_cast<cNotepadMainWindow*>(m_mainWindow.getPointer());
    if (mainWnd != NULL)
        mainWnd->setLayoutChildren(NULL, NULL);

    cSplitView* splitView = static_cast<cSplitView*>(m_splitView.getPointer());
    if (splitView != NULL && splitView->getHandle() != H_WND_NULL)
        splitView->setPanes(NULL, NULL);

    // Release child windows before the main window, while their parent is valid.
    m_statusBar = cSmartPtr<cWnd>();
    m_scratchEdit = cSmartPtr<cWnd>();
    m_editBox = cSmartPtr<cWnd>();
    m_splitView = cSmartPtr<cWnd>();
}

void cNotepadApp::createSkin()
{
    cModernStyle::configure(false);
    m_skin = cSmartPtr<cSkin>((cSkin*)(new cModernSkin()));
}

bool cNotepadApp::initInstance()
{
    ASSERT(m_skin.getPointer() != NULL);

    /* Create main window */
    cNotepadMainWindow* mainWnd = new cNotepadMainWindow();
    m_mainWindow = cSmartPtr<cWnd>(mainWnd);
    mainWnd->create(m_display,
                    NULL,
                    NOTEPAD_TITLE,
                    cWnd::getCenterLocation(m_display, NOTEPAD_WIDTH, NOTEPAD_HEIGHT),
                    cModernStyle::current().background,
                    cWnd::GWS_WNDFLAGS_APPLICATION |
                    cWnd::GWS_WNDFLAGS_WINDOW_BORDER |
                    cWnd::GWS_WNDFLAGS_USEBACKGROUND |
                    cWnd::GWS_WNDFLAGS_BACK_PAINT);

    const cRect mainClient = m_mainWindow->getClientRect();
    const cRect initialRect(0, 0, static_cast<gint>(mainClient.getWidth()),
                            static_cast<gint>(mainClient.getHeight()));

    /* Create the live-resizable document and scratch panes. */
    cSplitView* splitView = new cSplitView();
    m_splitView = cSmartPtr<cWnd>(splitView);
    splitView->create(m_display, m_mainWindow, initialRect, cSplitView::Vertical);
    splitView->setMinimumSizes(420, 180);
    splitView->setRatio(720);
    splitView->setDividerSize(6);

    const cRect paneRect(0, 0,
                         static_cast<gint>(splitView->getClientRect().getWidth()),
                         static_cast<gint>(splitView->getClientRect().getHeight()));

    cEdit* editBox = m_skin->createNewEditbox();
    m_editBox = cSmartPtr<cWnd>(editBox);
    editBox->create(m_display,    // Display
                    splitView,    // Parent
                    m_skin,       // Skin
                    paneRect,     // Rectangle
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

    cEdit* scratchEdit = m_skin->createNewEditbox();
    m_scratchEdit = cSmartPtr<cWnd>(scratchEdit);
    scratchEdit->create(m_display, splitView, m_skin, paneRect,
                        cWnd::GWS_WNDFLAGS_CHILD |
                        cWnd::GWS_WNDFLAGS_WINDOW_BORDER |
                        cWnd::GWS_WNDFLAGS_USEBACKGROUND |
                        cWnd::GWS_WNDFLAGS_BACK_PAINT,
                        cView::HorizontalScroller | cView::AutomaticHorizontalScroller |
                        cView::VerticalScroller   | cView::AutomaticVerticalScroller,
                        cEdit::EditBoxMultiline);
    scratchEdit->setFont(m_font);
    scratchEdit->setText(cString(NOTEPAD_SCRATCH));

    cStatusBar* statusBar = new cStatusBar();
    m_statusBar = cSmartPtr<cWnd>(statusBar);
    statusBar->create(m_display, m_mainWindow, initialRect);
    statusBar->addSection(XSTL_STRING("Document: notepad.txt"), 250);
    statusBar->addSection(XSTL_STRING("Scratch pad: session only"));

    splitView->setPanes(editBox, scratchEdit);
    mainWnd->setLayoutChildren(splitView, statusBar);
    mainWnd->layoutChildren();
    editBox->setFocus();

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
