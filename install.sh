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

# 4. Linux OS Integration (File Icons & MIME Types)
if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    echo "Registering Lumen MIME type and icons (Linux)..."
    xdg-mime install --mode user ../assets/lumen.xml || true
    
    # Install icons to hicolor theme
    ICON_DIR="$HOME/.local/share/icons/hicolor"
    mkdir -p "$ICON_DIR/scalable/mimetypes"
    cp ../assets/icons/lumen-master.svg "$ICON_DIR/scalable/mimetypes/text-x-lumen.svg"
    
    # Update icon cache
    gtk-update-icon-cache "$HOME/.local/share/icons/hicolor" || true
    update-desktop-database "$HOME/.local/share/applications" || true
fi

# 5. Finalize
echo "----------------------------------------"
echo "Lumen installation successful!"
echo "Main executable: $(pwd)/lumen"
echo "You can run it with: ./lumen"
echo "VS Code Extension: Visual Identity integrated. Icons activated."
echo "--- Build artifacts are in the build/ directory ---"

