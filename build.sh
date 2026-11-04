#!/bin/sh
# Builds the GWS library and then the examples. xStl and Vision must be built first, see CLAUDE.md.
# Set BUILD_TYPE=Release for a release build (default Debug).
# Set GWS_BACKEND=X11 to build the X11 backend (default: Cocoa on macOS, X11 on Linux, Win32 on Windows).
cd "`dirname "$0"`" && \
cmake -S . -B build -DCMAKE_BUILD_TYPE=${BUILD_TYPE:-Debug} ${GWS_BACKEND:+-DGWS_BACKEND=$GWS_BACKEND} && \
cmake --build build -j `nproc 2>/dev/null || sysctl -n hw.ncpu` && \
cmake -S Examples -B Examples/build -DCMAKE_BUILD_TYPE=${BUILD_TYPE:-Debug} && \
cmake --build Examples/build -j `nproc 2>/dev/null || sysctl -n hw.ncpu`
