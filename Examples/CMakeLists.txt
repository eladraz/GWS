cmake_minimum_required (VERSION 3.16...3.31)
project (gws_examples)
set (gws_examples_VERSION_MAJOR 1)
set (gws_examples_VERSION_MINOR 0)

# The examples are a separate CMake project, like the xStl tests. Build the GWS
# library first (the root CMakeLists.txt), then run this project.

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

# Examples to build. Remove names from the list (or pass -DGWS_EXAMPLES=A;B) to skip them.
set(GWS_EXAMPLES "HelloWorld;Notepad;Console;GIFviewer;JPGviewer;Dithering;VISION;GWSTest;TestViewport;LibraryDemo;ImageSurfaceDemo;FontDemo" CACHE STRING
	"Examples to build: HelloWorld;Notepad;Console;GIFviewer;JPGviewer;Dithering;VISION;GWSTest;TestViewport;LibraryDemo;ImageSurfaceDemo;FontDemo")

# The GWS library records its backend (and the X11 libraries) in out/lib/GWSConfig.cmake, written by
# the root project at configure time. Read it, so the examples are compiled and linked for the same
# backend as the library, whatever -DGWS_BACKEND this project was configured with.
if(NOT EXISTS "${GWS_PATH}/out/lib/GWSConfig.cmake")
	message(FATAL_ERROR "${GWS_PATH}/out/lib/GWSConfig.cmake not found. Build GWS first "
		"(cmake -S ${GWS_PATH} -B ${GWS_PATH}/build && cmake --build ${GWS_PATH}/build), or pass -DGWS_PATH=<GWS root>.")
endif()
include("${GWS_PATH}/out/lib/GWSConfig.cmake")
message(STATUS "GWS backend: ${GWS_BACKEND}")

# Platform libraries, same as the GWS root project.
if(GWS_BACKEND STREQUAL "X11")
	# Xlib is found by the GWS root project; GWS_BACKEND_LIBS and GWS_BACKEND_INCLUDE_DIRS are its paths.
	# The X11 backend needs an X server to run: CI wraps ctest in xvfb-run (see README.md).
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

# The Cocoa examples are application bundles (out/bin/<name>.app), so Finder starts them
# without a Terminal window. The other backends build plain executables (WIN32 marks them as
# GUI programs on Windows, so no console is opened there either).
if(GWS_BACKEND STREQUAL "Cocoa")
	set(GWS_EXAMPLES_BUNDLE ON)
else()
	set(GWS_EXAMPLES_BUNDLE OFF)
endif()

# gws_add_example(<name> <main source> [<source>...] [CONSOLE] [RESOURCES <path>...])
#
# CONSOLE marks a program that defines its own main() and no window loop of the classic mode
# (the library mode demos): a plain executable on every platform, no WIN32 subsystem and no
# application bundle, because the Win32 entry point of GWS would run the classic loop instead of main().
# Where the window-system backend is not X11, its test runs on the headless image backend
# (GWS_BACKEND=image), since the Win32 and Cocoa backends do not implement the library mode.
#
# Sources and resources are relative to this directory. The examples open their resources
# with cApplication::getResourcePath, which looks next to the executable (and in the bundle's
# Resources directory on macOS). The build copies the resource files and directories (under
# their base names) there: into out/bin, or into <name>.app/Contents/Resources for a bundle.
# Resources of different examples copied flat into out/bin must be identical when they share
# a name. They are also copied into out/run/<name>/, the working directory of the CTest test.
#
# The example is skipped unless its name is in GWS_EXAMPLES and every source exists.
# The test runs the example with GWS_AUTO_QUIT_MS, which makes the macOS backend exit after that delay.
function(gws_add_example NAME)
	cmake_parse_arguments(ARG "CONSOLE" "" "RESOURCES" ${ARGN})

	list(FIND GWS_EXAMPLES ${NAME} _index)
	if(_index EQUAL -1)
		message(STATUS "Example ${NAME} is not in GWS_EXAMPLES, skipping")
		return()
	endif()

	set(_sources "")
	foreach(_src ${ARG_UNPARSED_ARGUMENTS})
		if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_src}")
			message(WARNING "Example ${NAME} skipped: ${_src} does not exist")
			return()
		endif()
		list(APPEND _sources "${CMAKE_CURRENT_SOURCE_DIR}/${_src}")
	endforeach()

	if(ARG_CONSOLE)
		add_executable(${NAME} ${_sources})
		set(_resources "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
	elseif(GWS_EXAMPLES_BUNDLE)
		add_executable(${NAME} MACOSX_BUNDLE ${_sources})
		set_target_properties(${NAME} PROPERTIES
			MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/MacOSXBundleInfo.plist.in"
			MACOSX_BUNDLE_BUNDLE_NAME "${NAME}"
			MACOSX_BUNDLE_GUI_IDENTIFIER "com.eladraz.gws.${NAME}"
			MACOSX_BUNDLE_BUNDLE_VERSION "${gws_examples_VERSION_MAJOR}.${gws_examples_VERSION_MINOR}"
			MACOSX_BUNDLE_SHORT_VERSION_STRING "${gws_examples_VERSION_MAJOR}.${gws_examples_VERSION_MINOR}")
		set(_resources "$<TARGET_BUNDLE_CONTENT_DIR:${NAME}>/Resources")
	else()
		add_executable(${NAME} WIN32 ${_sources})
		set(_resources "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
	endif()
	target_link_libraries(${NAME} ${GWS_LIB} ${VISION_LIB} ${XSTL_LIB} ${CMAKE_THREAD_LIBS_INIT} ${GWS_PLATFORM_LIBS})

	set(_run "${CMAKE_SOURCE_DIR}/out/run/${NAME}")
	add_custom_command(TARGET ${NAME} POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory "${_run}" "${_resources}")
	foreach(_res ${ARG_RESOURCES})
		get_filename_component(_base "${_res}" NAME)
		foreach(_dest "${_run}" "${_resources}")
			if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${_res}")
				add_custom_command(TARGET ${NAME} POST_BUILD
					COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/${_res}" "${_dest}/${_base}")
			else()
				add_custom_command(TARGET ${NAME} POST_BUILD
					COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/${_res}" "${_dest}/${_base}")
			endif()
		endforeach()
	endforeach()

	set(_environment "GWS_AUTO_QUIT_MS=1500")
	if(ARG_CONSOLE AND NOT GWS_BACKEND STREQUAL "X11")
		list(APPEND _environment "GWS_BACKEND=image")
	endif()
	add_test(NAME ${NAME} COMMAND ${NAME})
	set_tests_properties(${NAME} PROPERTIES
		ENVIRONMENT "${_environment}"
		WORKING_DIRECTORY "${_run}"
		TIMEOUT 60)
endfunction()

gws_add_example(HelloWorld HelloWorld/t_gws.cpp HelloWorld/HelloWindow.cpp RESOURCES HelloWorld/katie.bmp)
gws_add_example(Notepad Notepad/notepad.cpp RESOURCES Notepad/notepad.txt)
gws_add_example(Console Console/console.cpp RESOURCES Console/Pictures)
gws_add_example(GIFviewer GIFviewer/gif.cpp RESOURCES GIFviewer/sample.gif)
gws_add_example(JPGviewer JPGviewer/jpg.cpp RESOURCES JPGviewer/sample.gif)
gws_add_example(Dithering Dithering/dithering.cpp
	RESOURCES Dithering/anderson.bmp Dithering/2solder.bmp Dithering/brom.bmp Dithering/katie.bmp)
gws_add_example(VISION VISION/visio.cpp RESOURCES VISION/katie.bmp VISION/main.gif)
gws_add_example(GWSTest GWSTest/GWStest.cpp RESOURCES GWSTest/test.bmp)
gws_add_example(TestViewport TestViewport/TestViewport.cpp TestViewport/CircleWnd.cpp)
# Library mode: the program owns main() and the loop, see GWS/library.h
gws_add_example(LibraryDemo LibraryDemo/LibraryDemo.cpp CONSOLE)
# Image-backed top-level window: a Vision raster surface presented by dirty rectangles
gws_add_example(ImageSurfaceDemo ImageSurfaceDemo/ImageSurfaceDemo.cpp CONSOLE)
# Image fonts: BMP sample of the Vision bitmap fonts, no window
gws_add_example(FontDemo FontDemo/FontDemo.cpp CONSOLE)
