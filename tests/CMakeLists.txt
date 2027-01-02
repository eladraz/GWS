cmake_minimum_required (VERSION 3.16...3.31)
project (gws_tests)
set (gws_tests_VERSION_MAJOR 1)
set (gws_tests_VERSION_MINOR 0)

# The unit tests are a separate CMake project, like the xStl tests and the GWS
# examples. Build the GWS library first (the root CMakeLists.txt), then run this
# project. The sample files are read from ../Examples, so the test binary runs
# with this directory as its working directory (ctest does that).

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/out/bin)
# Keep the flat out/bin layout with multi-config generators (Visual Studio)
foreach(_config ${CMAKE_CONFIGURATION_TYPES})
	string(TOUPPER ${_config} _config)
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${_config} ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
endforeach()

if(CMAKE_CONFIGURATION_TYPES)
	# Nothing to do
elseif(NOT CMAKE_BUILD_TYPE)
	message(WARNING "cmake was executed without specifying a build type, run cmake -DCMAKE_BUILD_TYPE=Release for release build")
	set(CMAKE_BUILD_TYPE Debug)
endif()

if(MSVC)
	set(GWS_WARN_FLAGS "/W3")
	set(GWS_DEBUG_FLAGS "")
else()
	set(GWS_WARN_FLAGS "-Wall -Wno-write-strings")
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

# GWS_PATH: -DGWS_PATH=..., else the GWS_PATH environment variable, else the GWS root (..).
if(NOT GWS_PATH)
	if(NOT "$ENV{GWS_PATH}" STREQUAL "")
		set(GWS_PATH "$ENV{GWS_PATH}")
	else()
		set(GWS_PATH "${CMAKE_SOURCE_DIR}/..")
	endif()
endif()
get_filename_component(GWS_PATH "${GWS_PATH}" ABSOLUTE)

# XSTL_PATH: -DXSTL_PATH=..., else the XSTL_PATH environment variable, else ../xStl next to GWS.
if(NOT XSTL_PATH)
	if(NOT "$ENV{XSTL_PATH}" STREQUAL "")
		set(XSTL_PATH "$ENV{XSTL_PATH}")
	else()
		set(XSTL_PATH "${GWS_PATH}/../xStl")
	endif()
endif()
get_filename_component(XSTL_PATH "${XSTL_PATH}" ABSOLUTE)

# VISION_PATH: -DVISION_PATH=..., else the VISION_PATH environment variable, else ../Vision next to GWS.
if(NOT VISION_PATH)
	if(NOT "$ENV{VISION_PATH}" STREQUAL "")
		set(VISION_PATH "$ENV{VISION_PATH}")
	else()
		set(VISION_PATH "${GWS_PATH}/../Vision")
	endif()
endif()
get_filename_component(VISION_PATH "${VISION_PATH}" ABSOLUTE)

# The GWS library records its backend (and the X11 libraries) in out/lib/GWSConfig.cmake, written by
# the root project at configure time. Read it, so the examples are compiled and linked for the same
# backend as the library, whatever -DGWS_BACKEND this project was configured with.
if(NOT EXISTS "${GWS_PATH}/out/lib/GWSConfig.cmake")
	message(FATAL_ERROR "${GWS_PATH}/out/lib/GWSConfig.cmake not found. Build GWS first "
		"(cmake -S ${GWS_PATH} -B ${GWS_PATH}/build && cmake --build ${GWS_PATH}/build), or pass -DGWS_PATH=<GWS root>.")
endif()
include("${GWS_PATH}/out/lib/GWSConfig.cmake")
message(STATUS "GWS backend: ${GWS_BACKEND}")

# Platform libraries, same as the GWS root project and the examples.
if(GWS_BACKEND STREQUAL "X11")
	# Xlib is found by the GWS root project; GWS_BACKEND_LIBS and GWS_BACKEND_INCLUDE_DIRS are its paths.
	# The X11 backend needs an X server to run: CI wraps the test in xvfb-run (see README.md).
	set(GWS_PLATFORM_LIBS ${GWS_BACKEND_LIBS})
	include_directories(${GWS_BACKEND_INCLUDE_DIRS})
	add_definitions(-DGWS_BACKEND_X11)
elseif(APPLE)
	set(GWS_PLATFORM_LIBS "-framework Cocoa" "-framework CoreText" "-framework CoreGraphics")
elseif(WIN32)
	set(GWS_PLATFORM_LIBS user32 gdi32 comctl32 comdlg32)
else()
	set(GWS_PLATFORM_LIBS "")
endif()

add_definitions(-DXSTL_UNICODE)
add_definitions(-D_UNICODE)
if(UNIX)
	add_definitions(-DLINUX)
endif()
if(WIN32)
	add_definitions(-DWIN32)
	add_definitions(-DUNICODE)
endif()

include_directories(${GWS_PATH}/Include)
include_directories(${VISION_PATH}/Include)
include_directories(${XSTL_PATH}/Include)

find_package(Threads)

find_library(GWS_LIB GWScm_static PATHS "${GWS_PATH}/out/lib" NO_DEFAULT_PATH)
if(NOT GWS_LIB)
	message(FATAL_ERROR "GWScm_static not found in ${GWS_PATH}/out/lib. Build GWS first "
		"(cmake -S ${GWS_PATH} -B ${GWS_PATH}/build && cmake --build ${GWS_PATH}/build), or pass -DGWS_PATH=<GWS root>.")
endif()

find_library(VISION_LIB Visioncm_static PATHS "${VISION_PATH}/out/lib" NO_DEFAULT_PATH)
if(NOT VISION_LIB)
	message(FATAL_ERROR "Visioncm_static not found in ${VISION_PATH}/out/lib. Build Vision first "
		"(cmake -S ${VISION_PATH} -B ${VISION_PATH}/build && cmake --build ${VISION_PATH}/build), "
		"or pass -DVISION_PATH=<Vision root>.")
endif()

find_library(XSTL_LIB xStlcm_static PATHS "${XSTL_PATH}/out/lib" NO_DEFAULT_PATH)
if(NOT XSTL_LIB)
	message(FATAL_ERROR "xStlcm_static not found in ${XSTL_PATH}/out/lib. Build xStl first, or pass -DXSTL_PATH=<xStl root>.")
endif()

enable_testing()

set(GWS_TEST_SOURCES
	tests.cpp
	test_color.cpp
	test_cursor.cpp
	test_cursorImage.cpp
	test_font.cpp
	test_fontFace.cpp
	test_imageFont.cpp
	test_imageBackend.cpp
	test_imageBackendApi.cpp
	test_clipboardImage.cpp
	test_libraryApi.cpp
	test_libraryGeometry.cpp
	test_imageKeycode.cpp
	test_cursorArgb.cpp
	test_scriptRelative.cpp
	test_realClock.cpp
	test_surfaceSnapshot.cpp
	test_scriptCommands.cpp
	test_modernTabs.cpp
	test_modernSearchBox.cpp
	test_modernPopupToolbar.cpp
	test_motifMetrics.cpp
	test_motifPaintApi.cpp
	test_motifPaintBars.cpp
	test_motifPaintBasic.cpp
	test_motifPaintControls.cpp
	test_motifPaintGolden.cpp
	test_motifPaintTools.cpp
	test_motifPalette.cpp
	test_point.cpp
	test_rect.cpp
	test_skinDC.cpp
	test_skinEdge.cpp
	test_skinEdgeDiag.cpp
	test_skinFrame.cpp
	test_skinFrameMotif.cpp
	test_skinFrameMotifGlyph.cpp
	test_skinFrameWin95.cpp
	test_skinFrameWin95Glyph.cpp
	test_skinCaptionButton.cpp
	test_skinPainterApi.cpp
	test_borlandSkin.cpp
	test_win95Metrics.cpp
	test_win95PaintBasic.cpp
	test_win95PaintBars.cpp
	test_win95PaintControls.cpp
	test_win95PaintGolden.cpp
	test_win95PaintTools.cpp
	test_win95Palette.cpp)
# The library runtime tests drive an X server through a second connection (X11 only)
if(GWS_BACKEND STREQUAL "X11")
	list(APPEND GWS_TEST_SOURCES test_library.cpp)
	list(APPEND GWS_TEST_SOURCES test_imageSurface.cpp)
	list(APPEND GWS_TEST_SOURCES test_popup.cpp)
	list(APPEND GWS_TEST_SOURCES test_cursorX11.cpp)
	list(APPEND GWS_TEST_SOURCES test_clipboardX11.cpp)
	list(APPEND GWS_TEST_SOURCES test_clipboardX11Owner.cpp)
endif()
add_executable(gws_tests ${GWS_TEST_SOURCES})
target_link_libraries(gws_tests ${GWS_LIB} ${VISION_LIB} ${XSTL_LIB} ${CMAKE_THREAD_LIBS_INIT} ${GWS_PLATFORM_LIBS})

# The tests read ../Examples/... relative to this directory.
add_test(NAME gws_tests
	COMMAND gws_tests
	WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
set_tests_properties(gws_tests PROPERTIES TIMEOUT 300)
