cmake_minimum_required (VERSION 3.16...3.31)
project (GWS)
set (GWS_VERSION_MAJOR 1)
set (GWS_VERSION_MINOR 0)

# OBJCXX (Objective-C++ for the macOS backend) needs CMake 3.16 or later.
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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

if(APPLE)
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
	Source/GWS/gwsdef.cpp
	Source/GWS/keycode.cpp
	Source/GWS/listbox.cpp
	Source/GWS/pixmap.cpp
	Source/GWS/point.cpp
	Source/GWS/rect.cpp
	Source/GWS/skin.cpp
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
	Source/GWS/MotifStyle/pixmapControl.cpp
	Source/GWS/MotifStyle/scrollbar.cpp
	Source/GWS/MotifStyle/scrollbarButtons.cpp
	Source/GWS/MotifStyle/skin.cpp
	Source/GWS/MotifStyle/textControl.cpp
)

# Platform backends. Each one adds its sources and the system libraries it needs.
if(APPLE)
	list(APPEND GWS_LIB_FILES
		Source/GWS/MacOS/mac_wnd.mm
		Source/GWS/MacOS/mac_app.mm
		Source/GWS/MacOS/mac_main.mm
		Source/GWS/MacOS/mac_display.mm
		Source/GWS/MacOS/mac_dc.mm
		Source/GWS/MacOS/mac_color.mm
		Source/GWS/MacOS/mac_pixmap.mm
		Source/GWS/MacOS/mac_shapedc.mm
	)
	set(GWS_PLATFORM_LIBS "-framework Cocoa" "-framework CoreText" "-framework CoreGraphics")
elseif(WIN32)
	list(APPEND GWS_LIB_FILES
		Source/GWS/WindowsOS/app_win_os.cpp
		Source/GWS/WindowsOS/app_win_os_msg.cpp
		Source/GWS/WindowsOS/color.cpp
		Source/GWS/WindowsOS/dc_os.cpp
		Source/GWS/WindowsOS/display_os.cpp
		Source/GWS/WindowsOS/HashWindowFunc.cpp
		Source/GWS/WindowsOS/shapedc.cpp
		Source/GWS/WindowsOS/shapes.cpp
		Source/GWS/WindowsOS/w_pixmap.cpp
		Source/GWS/WindowsOS/wnd_os.cpp
	)
	set(GWS_PLATFORM_LIBS user32 gdi32 comctl32)
else()
	message(FATAL_ERROR "The X11 backend is not ported yet")
	# When the X11 backend lands, add Source/GWS/UnixOS/*.cpp here and set
	# GWS_PLATFORM_LIBS to the X11 libraries.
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

add_library(GWScm_static STATIC ${GWS_LIB_FILES})
target_link_libraries(GWScm_static PUBLIC ${GWS_VISION_DEP} ${GWS_XSTL_DEP} ${CMAKE_THREAD_LIBS_INIT} ${GWS_PLATFORM_LIBS})

if(GWS_BUILD_SHARED AND NOT WIN32)
	add_library(GWScm SHARED ${GWS_LIB_FILES})
	target_link_libraries(GWScm PUBLIC ${GWS_VISION_DEP} ${GWS_XSTL_DEP} ${CMAKE_THREAD_LIBS_INIT} ${GWS_PLATFORM_LIBS})
endif()
