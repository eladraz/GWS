#!/bin/sh
# Builds the GWS library and then the examples. xStl and Vision must be built first, see CLAUDE.md.
# Set BUILD_TYPE=Release for a release build (default Debug).
cd "`dirname "$0"`" && \
cmake -S . -B build -DCMAKE_BUILD_TYPE=${BUILD_TYPE:-Debug} && \
cmake --build build -j `nproc 2>/dev/null || sysctl -n hw.ncpu` && \
cmake -S Examples -B Examples/build -DCMAKE_BUILD_TYPE=${BUILD_TYPE:-Debug} && \
cmake --build Examples/build -j `nproc 2>/dev/null || sysctl -n hw.ncpu`
