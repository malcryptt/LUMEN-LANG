#!/bin/bash

# Lumen One-Line Installation Script
# This script handles the build process and sets up the Lumen environment.

set -e

echo "--- Initializing Lumen Build Process ---"

# 1. Create and enter build directory
mkdir -p build
cd build

# 2. Configure with CMake
echo "Configuring project..."
cmake ..

# 3. Compile the project
echo "Compiling Lumen (using up to $(nproc) threads)..."
make -j$(nproc)

# 4. Finalize
echo "----------------------------------------"
echo "Lumen installation successful!"
echo "Main executable: $(pwd)/lumen"
echo "You can run it with: ./lumen"
echo "--- Build artifacts are in the build/ directory ---"
