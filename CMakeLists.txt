cmake_minimum_required (VERSION 3.16...3.31)
project (GWS)
set (GWS_VERSION_MAJOR 1)
set (GWS_VERSION_MINOR 0)

# OBJCXX (Objective-C++ for the macOS backend) needs CMake 3.16 or later.
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Window-system backend: Win32 (Source/GWS/WindowsOS), Cocoa (Source/GWS/MacOS) or X11
# (Source/GWS/UnixOS, Xlib only). The default is the native backend of the host.
# -DGWS_BACKEND=X11 on macOS builds the X11 backend against Homebrew's libX11 (testing only).
if(WIN32)
	set(GWS_BACKEND_DEFAULT Win32)
elseif(APPLE)
	set(GWS_BACKEND_DEFAULT Cocoa)
else()
	set(GWS_BACKEND_DEFAULT X11)
endif()
set(GWS_BACKEND ${GWS_BACKEND_DEFAULT} CACHE STRING "Window-system backend: Win32, Cocoa or X11")
set_property(CACHE GWS_BACKEND PROPERTY STRINGS Win32 Cocoa X11)
set(GWS_PANGOCAIRO_FOUND FALSE)
if(NOT GWS_BACKEND MATCHES "^(Win32|Cocoa|X11)$")
	message(FATAL_ERROR "GWS_BACKEND must be Win32, Cocoa or X11 (got '${GWS_BACKEND}')")
elseif(GWS_BACKEND STREQUAL "Win32" AND NOT WIN32)
	message(FATAL_ERROR "The Win32 backend can only be built on Windows")
elseif(GWS_BACKEND STREQUAL "Cocoa" AND NOT APPLE)
	message(FATAL_ERROR "The Cocoa backend can only be built on macOS")
elseif(GWS_BACKEND STREQUAL "X11" AND WIN32)
	message(FATAL_ERROR "The X11 backend cannot be built on Windows")
endif()

# GWS_BACKEND_X11 selects the X11 headers (Include/GWS/gwsdef.h). It is PUBLIC on the library
# targets, and the Examples and tests projects get it from out/lib/GWSConfig.cmake.
set(GWS_BACKEND_DEFINE "")
if(GWS_BACKEND STREQUAL "X11")
	set(GWS_BACKEND_DEFINE GWS_BACKEND_X11)
endif()

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/out/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/out/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/out/bin)
# Multi-config generators (Visual Studio, Xcode) append the configuration name to
# the directories above. Keep the flat out/lib and out/bin layout for every
# configuration, so the examples and tests find the library in one place.
foreach(_config ${CMAKE_CONFIGURATION_TYPES})
	string(TOUPPER ${_config} _config)
	set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${_config} ${CMAKE_ARCHIVE_OUTPUT_DIRECTORY})
	set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${_config} ${CMAKE_LIBRARY_OUTPUT_DIRECTORY})
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${_config} ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
endforeach()

# Multi-config generators (Visual Studio) select the configuration at build time.
if(CMAKE_CONFIGURATION_TYPES)
	# Nothing to do
elseif(NOT CMAKE_BUILD_TYPE)
	message(WARNING "cmake was executed without specifying a build type, run cmake -DCMAKE_BUILD_TYPE=Release for release build")
	set(CMAKE_BUILD_TYPE Debug)
endif()

# Warnings and debug flags. MSVC does not understand the GCC/Clang switches.
if(MSVC)
	set(GWS_WARN_FLAGS "/W3")
	set(GWS_DEBUG_FLAGS "")
else()
	set(GWS_WARN_FLAGS "-Wall -Wno-write-strings")
	if(NOT WIN32)
		set(GWS_WARN_FLAGS "${GWS_WARN_FLAGS} -fPIC")
	endif()
	set(GWS_DEBUG_FLAGS "")
	if(CMAKE_BUILD_TYPE MATCHES Debug)
		set(GWS_DEBUG_FLAGS "-ggdb -DDEBUG")
	endif()
	if(CMAKE_BUILD_TYPE MATCHES RelWithDebInfo)
		set(GWS_DEBUG_FLAGS "-g")
	endif()
endif()

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${GWS_WARN_FLAGS} ${GWS_DEBUG_FLAGS}")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${GWS_WARN_FLAGS} ${GWS_DEBUG_FLAGS}")

if(GWS_BACKEND STREQUAL "Cocoa")
	enable_language(OBJCXX)
	set(CMAKE_OBJCXX_STANDARD 11)
	set(CMAKE_OBJCXX_FLAGS "${CMAKE_OBJCXX_FLAGS} ${GWS_WARN_FLAGS} ${GWS_DEBUG_FLAGS} -fobjc-arc")
endif()

# Locate xStl: -DXSTL_PATH=..., else the XSTL_PATH environment variable, else ../xStl.
if(NOT XSTL_PATH)
	if(NOT "$ENV{XSTL_PATH}" STREQUAL "")
		set(XSTL_PATH "$ENV{XSTL_PATH}")
	else()
		set(XSTL_PATH "${CMAKE_SOURCE_DIR}/../xStl")
	endif()
endif()
get_filename_component(XSTL_PATH "${XSTL_PATH}" ABSOLUTE)

# Locate Vision: -DVISION_PATH=..., else the VISION_PATH environment variable, else ../Vision.
if(NOT VISION_PATH)
	if(NOT "$ENV{VISION_PATH}" STREQUAL "")
		set(VISION_PATH "$ENV{VISION_PATH}")
	else()
		set(VISION_PATH "${CMAKE_SOURCE_DIR}/../Vision")
	endif()
endif()
get_filename_component(VISION_PATH "${VISION_PATH}" ABSOLUTE)

option(XSTL_BUILD_FROM_SOURCE "Build xStl from XSTL_PATH when its prebuilt library is missing" OFF)
option(VISION_BUILD_FROM_SOURCE "Build Vision from VISION_PATH when its prebuilt library is missing" OFF)
option(GWS_BUILD_SHARED "Also build the shared library GWScm (not available on Windows)" ON)

list(APPEND GWS_LIB_FILES
	Source/GWS/application.cpp
	Source/GWS/dc.cpp
	Source/GWS/display.cpp
	Source/GWS/editbox.cpp
	Source/GWS/exception.cpp
	Source/GWS/font.cpp
	Source/GWS/fontFace.cpp
	Source/GWS/gwsdef.cpp
	Source/GWS/keycode.cpp
	Source/GWS/keysym.cpp
	Source/GWS/imageBackend.cpp
	Source/GWS/imageBackendSurfaces.cpp
	Source/GWS/imageBackendCompose.cpp
	Source/GWS/imageBackendClipboard.cpp
	Source/GWS/clipboard.cpp
	Source/GWS/clipboardRequest.cpp
	Source/GWS/imageBackendInput.cpp
	Source/GWS/script.cpp
	Source/GWS/scriptRunner.cpp
	Source/GWS/imageSurface.cpp
	Source/GWS/imageFont.cpp
	Source/GWS/library.cpp
	Source/GWS/cursor.cpp
	Source/GWS/listbox.cpp
	Source/GWS/pixmap.cpp
	Source/GWS/point.cpp
	Source/GWS/rect.cpp
	Source/GWS/skin.cpp
	Source/GWS/skinDC.cpp
	Source/GWS/skinEdge.cpp
	Source/GWS/skinEdgeDiag.cpp
	Source/GWS/skinFrame.cpp
	Source/GWS/skinPainter.cpp
	Source/GWS/ModernStyle/modernSkin.cpp
	Source/GWS/BorlandStyle/borlandSkin.cpp
	Source/GWS/tabStrip.cpp
	Source/GWS/toolBar.cpp
	Source/GWS/popupMenu.cpp
	Source/GWS/searchBox.cpp
	Source/GWS/statusBar.cpp
	Source/GWS/splitView.cpp
	Source/GWS/view.cpp
	Source/GWS/wnd.cpp
)

# Source/GWS/gwsPrecompiled.cpp is not built: it only exists for the precompiled header.
# Source/GWS/menu.cpp is not built: the menu implementation is unfinished.

list(APPEND GWS_LIB_FILES
	Source/GWS/ControlsImpl/m_button.cpp
	Source/GWS/ControlsImpl/m_dragable.cpp
	Source/GWS/ControlsImpl/m_editbox.cpp
	Source/GWS/ControlsImpl/m_listbox.cpp
	Source/GWS/ControlsImpl/m_scrollbar.cpp
	Source/GWS/ControlsImpl/m_viewport.cpp
)

list(APPEND GWS_LIB_FILES
	Source/GWS/MotifStyle/button.cpp
	Source/GWS/MotifStyle/caret.cpp
	Source/GWS/MotifStyle/editbox.cpp
	Source/GWS/MotifStyle/listbox.cpp
	Source/GWS/MotifStyle/mainwnd.cpp
	Source/GWS/MotifStyle/motifMetrics.cpp
	Source/GWS/MotifStyle/motifPalette.cpp
	Source/GWS/MotifStyle/motifPaintBasic.cpp
	Source/GWS/MotifStyle/motifPaintFrame.cpp
	Source/GWS/MotifStyle/motifPaintButtons.cpp
	Source/GWS/MotifStyle/motifPaintCaption.cpp
	Source/GWS/MotifStyle/motifPaintScroll.cpp
	Source/GWS/MotifStyle/motifPaintTools.cpp
	Source/GWS/MotifStyle/pixmapControl.cpp
	Source/GWS/MotifStyle/scrollbar.cpp
	Source/GWS/MotifStyle/scrollbarButtons.cpp
	Source/GWS/MotifStyle/skin.cpp
	Source/GWS/MotifStyle/textControl.cpp
)

list(APPEND GWS_LIB_FILES
	Source/GWS/Win95Style/win95Defaults.cpp
	Source/GWS/Win95Style/win95PaintBasic.cpp
	Source/GWS/Win95Style/win95PaintFrame.cpp
	Source/GWS/Win95Style/win95PaintButtons.cpp
	Source/GWS/Win95Style/win95PaintScroll.cpp
	Source/GWS/Win95Style/win95PaintCaption.cpp
	Source/GWS/Win95Style/win95PaintMenu.cpp
	Source/GWS/Win95Style/win95PaintTools.cpp
)

# Platform backends. Each one adds its sources and the system libraries it needs.
if(GWS_BACKEND STREQUAL "Cocoa")
	list(APPEND GWS_LIB_FILES
		Source/GWS/MacOS/mac_wnd.mm
		Source/GWS/MacOS/mac_app.mm
		Source/GWS/MacOS/mac_main.mm
		Source/GWS/MacOS/mac_display.mm
		Source/GWS/MacOS/mac_dc.mm
		Source/GWS/MacOS/mac_font.mm
		Source/GWS/MacOS/mac_color.mm
		Source/GWS/MacOS/mac_pixmap.mm
		Source/GWS/MacOS/mac_shapedc.mm
		Source/GWS/MacOS/mac_library.mm
	)
	set(GWS_PLATFORM_LIBS "-framework Cocoa" "-framework CoreText" "-framework CoreGraphics")
elseif(GWS_BACKEND STREQUAL "Win32")
	list(APPEND GWS_LIB_FILES
		Source/GWS/WindowsOS/app_win_os.cpp
		Source/GWS/WindowsOS/app_win_os_msg.cpp
		Source/GWS/WindowsOS/color.cpp
		Source/GWS/WindowsOS/dc_os.cpp
		Source/GWS/WindowsOS/font_os.cpp
		Source/GWS/WindowsOS/display_os.cpp
		Source/GWS/WindowsOS/HashWindowFunc.cpp
		Source/GWS/WindowsOS/library_os.cpp
		Source/GWS/WindowsOS/shapedc.cpp
		Source/GWS/WindowsOS/shapes.cpp
		Source/GWS/WindowsOS/w_pixmap.cpp
		Source/GWS/WindowsOS/wnd_os.cpp
	)
	set(GWS_PLATFORM_LIBS user32 gdi32 comctl32 comdlg32 shell32)
else()
	# X11: find_package(X11) searches the standard prefixes. On macOS, Homebrew's libX11
	# lives under /opt/homebrew (Apple Silicon) or /usr/local (Intel), which it does not search
	# by default, so add that prefix. -DX11_ROOT=<prefix> also works.
	if(APPLE)
		if(EXISTS "/opt/homebrew/include/X11/Xlib.h")
			list(APPEND CMAKE_PREFIX_PATH /opt/homebrew)
		elseif(EXISTS "/usr/local/include/X11/Xlib.h")
			list(APPEND CMAKE_PREFIX_PATH /usr/local)
		endif()
	endif()
	find_package(X11 REQUIRED)
	# PangoCairo supplies Unicode shaping and glyph fallback for X11. Keep it
	# optional so systems with only Xlib retain the legacy core-font backend.
	if(UNIX AND NOT APPLE)
		find_package(PkgConfig QUIET)
		if(PkgConfig_FOUND)
			pkg_check_modules(GWS_PANGOCAIRO QUIET IMPORTED_TARGET pangocairo cairo-xlib)
		endif()
	endif()
	list(APPEND GWS_LIB_FILES
		Source/GWS/UnixOS/x11_app.cpp
		Source/GWS/UnixOS/x11_main.cpp
		Source/GWS/UnixOS/x11_wnd.cpp
		Source/GWS/UnixOS/x11_display.cpp
		Source/GWS/UnixOS/x11_dc.cpp
		Source/GWS/UnixOS/x11_font.cpp
		Source/GWS/UnixOS/x11_color.cpp
		Source/GWS/UnixOS/x11_pixmap.cpp
		Source/GWS/UnixOS/x11_shapedc.cpp
		Source/GWS/UnixOS/x11_library.cpp
		Source/GWS/UnixOS/x11_clipboard.cpp
		Source/GWS/UnixOS/x11_clipboardOwner.cpp
	)
	set(GWS_PLATFORM_LIBS X11::X11)
	if(GWS_PANGOCAIRO_FOUND)
		list(APPEND GWS_PLATFORM_LIBS PkgConfig::GWS_PANGOCAIRO)
	endif()
endif()

if(UNIX)
	set(CMAKE_MACOSX_RPATH 1)
	add_definitions(-DLINUX)
endif()
if(WIN32)
	add_definitions(-DWIN32)
	add_definitions(-DUNICODE)
endif()

add_definitions(-DXSTL_UNICODE)
add_definitions(-D_UNICODE)

include_directories(${XSTL_PATH}/Include)
include_directories(${VISION_PATH}/Include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/Include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/Source)

find_package(Threads)

# Link against the prebuilt xStl library (build xStl first, see build.sh).
find_library(GWS_XSTL_LIB xStlcm_static PATHS "${XSTL_PATH}/out/lib" NO_DEFAULT_PATH)
if(NOT GWS_XSTL_LIB)
	find_library(GWS_XSTL_LIB xStlcm PATHS "${XSTL_PATH}/out/lib" NO_DEFAULT_PATH)
endif()

if(GWS_XSTL_LIB)
	set(GWS_XSTL_DEP "${GWS_XSTL_LIB}")
elseif(XSTL_BUILD_FROM_SOURCE)
	# The xStl CMakeLists writes to ${CMAKE_SOURCE_DIR}/out, which is this project's out directory.
	add_subdirectory(${XSTL_PATH} xstl)
	set(GWS_XSTL_DEP xStlcm_static)
else()
	message(FATAL_ERROR "xStl library not found in ${XSTL_PATH}/out/lib. Build xStl first "
		"(cmake -S ${XSTL_PATH} -B ${XSTL_PATH}/build && cmake --build ${XSTL_PATH}/build), "
		"or pass -DXSTL_PATH=<xStl root>, or -DXSTL_BUILD_FROM_SOURCE=ON.")
endif()

if(NOT GWS_BACKEND STREQUAL "X11")
	if(NOT EXISTS "${XSTL_PATH}/Include/xStl/os/clipboard.h" OR
	   (DEFINED XSTL_CLIPBOARD AND NOT XSTL_CLIPBOARD))
		message(FATAL_ERROR "${GWS_BACKEND} requires cClipboard. Rebuild xStl with -DXSTL_CLIPBOARD=ON.")
	endif()
endif()

# Link against the prebuilt Vision library (build Vision first, see MIGRATION.md).
# Vision depends on xStl, so the link order is GWS, Vision, xStl. PUBLIC makes
# the dependents (examples, tests) link the same chain.
find_library(GWS_VISION_LIB Visioncm_static PATHS "${VISION_PATH}/out/lib" NO_DEFAULT_PATH)

if(GWS_VISION_LIB AND EXISTS "${VISION_PATH}/Include/Vision/image/image.h")
	set(GWS_VISION_DEP "${GWS_VISION_LIB}")
elseif(VISION_BUILD_FROM_SOURCE AND EXISTS "${VISION_PATH}/Include/Vision/image/image.h")
	# The Vision CMakeLists writes to ${VISION_PATH}/out, the same place the prebuilt library is looked up.
	add_subdirectory(${VISION_PATH} vision)
	set(GWS_VISION_DEP Visioncm_static)
else()
	message(FATAL_ERROR "Vision library not found in ${VISION_PATH}/out/lib (or its headers in "
		"${VISION_PATH}/Include are missing). Build Vision first "
		"(cmake -S ${VISION_PATH} -B ${VISION_PATH}/build && cmake --build ${VISION_PATH}/build), "
		"or pass -DVISION_PATH=<Vision root>, or -DVISION_BUILD_FROM_SOURCE=ON.")
endif()

# out/lib/GWSConfig.cmake describes this build for the separate Examples and tests projects, which
# link the library but are configured on their own: the backend name, its compile definition, and the
# system libraries and include directories it needs. It is rewritten on every configure of this project.
set(GWS_CONFIG_LIBS "${GWS_PLATFORM_LIBS}")
set(GWS_CONFIG_INCLUDE_DIRS "")
if(GWS_BACKEND STREQUAL "X11")
	# The imported target is only usable inside this project, so the paths are written out.
	set(GWS_CONFIG_LIBS "${X11_X11_LIB}")
	set(GWS_CONFIG_INCLUDE_DIRS "${X11_X11_INCLUDE_PATH}")
	if(GWS_PANGOCAIRO_FOUND)
		list(APPEND GWS_CONFIG_LIBS ${GWS_PANGOCAIRO_LINK_LIBRARIES}
			${GWS_PANGOCAIRO_LDFLAGS_OTHER})
		list(APPEND GWS_CONFIG_INCLUDE_DIRS ${GWS_PANGOCAIRO_INCLUDE_DIRS})
	endif()
endif()
file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/out/lib")
file(WRITE "${CMAKE_SOURCE_DIR}/out/lib/GWSConfig.cmake"
"# Generated by GWS/CMakeLists.txt. Do not edit: it is rewritten on every configure of the GWS library.
set(GWS_BACKEND \"${GWS_BACKEND}\")
set(GWS_BACKEND_DEFINITIONS \"${GWS_BACKEND_DEFINE}\")
set(GWS_BACKEND_INCLUDE_DIRS \"${GWS_CONFIG_INCLUDE_DIRS}\")
set(GWS_BACKEND_LIBS \"${GWS_CONFIG_LIBS}\")
")

add_library(GWScm_static STATIC ${GWS_LIB_FILES})
target_link_libraries(GWScm_static PUBLIC ${GWS_VISION_DEP} ${GWS_XSTL_DEP} ${CMAKE_THREAD_LIBS_INIT} ${GWS_PLATFORM_LIBS})
if(GWS_BACKEND_DEFINE)
	target_compile_definitions(GWScm_static PUBLIC ${GWS_BACKEND_DEFINE})
endif()
if(GWS_PANGOCAIRO_FOUND)
	target_compile_definitions(GWScm_static PRIVATE GWS_X11_PANGOCAIRO)
endif()

if(GWS_BUILD_SHARED AND NOT WIN32)
	add_library(GWScm SHARED ${GWS_LIB_FILES})
	target_link_libraries(GWScm PUBLIC ${GWS_VISION_DEP} ${GWS_XSTL_DEP} ${CMAKE_THREAD_LIBS_INIT} ${GWS_PLATFORM_LIBS})
	if(GWS_BACKEND_DEFINE)
		target_compile_definitions(GWScm PUBLIC ${GWS_BACKEND_DEFINE})
	endif()
	if(GWS_PANGOCAIRO_FOUND)
		target_compile_definitions(GWScm PRIVATE GWS_X11_PANGOCAIRO)
	endif()
endif()
