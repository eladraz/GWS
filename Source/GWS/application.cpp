/*
 * Copyright (c) 2000-2026, Elad Raz. All rights reserved.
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
 * application.cpp
 *
 * Implementation file.
 *
 * Author: Elad Raz <e@eladraz.com>
 */

#include "GWS/gwsPrecompiled.h"

#include "xStl/types.h"
#include "xStl/except/trace.h"
#include "xStl/except/exception.h"
#include "xStl/os/file.h"
#include "xStl/os/filename.h"
#include "xStl/data/smartptr.h"
#include "GWS/exception.h"
#include "GWS/wnd.h"
#include "GWS/display.h"
#include "GWS/application.h"
#include "GWS/library.h"
#include "GWS/libraryOs.h"
#include "GWS/imageBackend.h"

/*
 * The singleton of the application class. Used at the message loop and the main
 * overload for the different operation systems
 */
cApplication* g_gwsMain = NULL;

/*
 * cApplication default constructor
 *
 * Register the *this as the main application.
 * All the GWS function will address this class.
 */
cApplication::cApplication() :
    m_skin(NULL),
    m_mainWindow(NULL),
    m_libraryMode(false)
{
    if (g_gwsMain != NULL)
    {
        XSTL_THROW(cGwsException, GWS_ERROR_APPLICATION_INIT);
    }
    g_gwsMain = this;
}

cApplication::~cApplication()
{
    // A library mode application that forgot shutdown()
    if (m_libraryMode)
        shutdown();
    g_gwsMain = NULL;
}

bool cApplication::initialize(int argc, const char** argv)
{
    (void)argc;
    (void)argv;

    if (m_libraryMode)
        XSTL_THROW(cGwsException, GWS_ERROR_APPLICATION_INIT);

    // Opens the connection (or joins the one of this process). The application
    // owns it from now on: cGwsLibrary::shutdown() keeps it open.
    cGwsLibrary::init();
    // The classic mode draws through the window system: the image backend cannot host it
    if (cGwsImageBackend::isActive())
    {
        cGwsLibrary::shutdown();
        XSTL_THROW(cGwsException, GWS_ERROR_UNSUPPORTED);
    }
    cGwsLibraryOs::setApplicationMode(true);
    m_libraryMode = true;

    bool started = false;
    XSTL_TRY
    {
        openDisplay();
        createSkin();
        started = initInstance();
    }
    XSTL_CATCH(cException& e)
    {
        e.print();
        started = false;
    }
    XSTL_CATCH(...)
    {
        TRACE(GWS_TRACE_LEVEL, XSTL_STRING("cApplication::initialize: unknown exception"));
        started = false;
    }

    if (!started)
    {
        shutdown();
        return false;
    }
    return true;
}

void cApplication::shutdown()
{
    if (!m_libraryMode)
        return;
    m_libraryMode = false;

    XSTL_TRY
    {
        exitInstance();
    }
    XSTL_CATCH(cException& e)
    {
        e.print();
    }
    XSTL_CATCH(...)
    {
        TRACE(GWS_TRACE_LEVEL, XSTL_STRING("cApplication::shutdown: unknown exception"));
    }

    // The windows go first, while the connection is still open
    m_mainWindow = cSmartPtr<cWnd>();
    cGwsLibrary::shutdown();
    cGwsLibraryOs::setApplicationMode(false);
}

uint32 cApplication::pumpEvents(bool wait, uint32 timeoutMs)
{
    return cGwsLibrary::pumpEvents(wait, timeoutMs);
}

bool cApplication::hasPendingEvents()
{
    return cGwsLibrary::hasPendingEvents();
}

int cApplication::getPollFd()
{
    return cGwsLibrary::getPollFd();
}

int cApplication::getWakeupFd()
{
    return cGwsLibrary::getWakeupFd();
}

bool cApplication::isQuitRequested() const
{
    return cGwsLibraryOs::quitRequested();
}

bool cApplication::isLibraryMode() const
{
    return m_libraryMode;
}

void cApplication::messageBox(const cString& caption,
                              const cString& message,
                              uint32         flags)
{
    if (m_skin == NULL)
    {
        XSTL_THROW(cGwsException, GWS_ERROR_NO_SKINS);
    }
    m_skin->messageBox(m_display, caption, message, flags);
}

void cApplication::openDisplay()
{
    // In the constructor the display setup to the default display for
    // the system.
}

cSkin* cApplication::getSkin()
{
    return m_skin;
}

void cApplication::exitInstance()
{
}

cApplication* cApplication::getApp()
{
    return g_gwsMain;
}

cString cApplication::getResourcePath(const cString& name)
{
    XSTL_TRY
    {
        cFilename directory(cFilename::getApplicationDirectory());
        cFilename file(directory, name);
        if (cFile::isFileExist(file.getFullPath()))
            return file.getFullPath();

        #ifdef XSTL_MACOSX
        // The executable of an application bundle is <name>.app/Contents/MacOS/<name>
        // and its resources are in <name>.app/Contents/Resources/.
        cFilename bundleFile(directory, cString(XSTL_STRING("../Resources/")) + name);
        if (cFile::isFileExist(bundleFile.getFullPath()))
            return bundleFile.getFullPath();
        #endif
    }
    XSTL_CATCH_ALL
    {
        // The executable directory is unknown or the name is invalid
        TRACE(GWS_TRACE_LEVEL, XSTL_STRING("cApplication::getResourcePath: using the current directory"));
    }
    return name;
}
