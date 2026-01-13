#!/bin/bash
set -e

# Check if CMake is installed
if ! command -v cmake &> /dev/null; then
    echo "CMake is not installed. Please wait for the brew install command to complete."
    exit 1
fi

# Create build directory
if [ ! -d "build" ]; then
    mkdir build
fi

cd build

# Configure project with compile commands exported for LSP
cmake -DCMAKE_EXPORT_COMPILE_COMMANDS=1 ..

# Build
make

echo "Build configuration complete. 'compile_commands.json' should now be available for your editor."
