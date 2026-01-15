# Don't Fall Guy

A C++ game project using SDL3, EnTT, and CPM.

## Dependencies

This project uses CPM (CMake Package Manager) to automatically fetch all dependencies:
- **SDL3**: Cross-platform multimedia library
- **SDL3_image**: Image loading library for SDL3
- **SDL3_ttf**: TrueType font rendering library for SDL3
- **EnTT**: Fast and reliable entity component system

## Building

### Prerequisites
- CMake 3.14 or higher
- C++20 compatible compiler
- Internet connection (for first build to download dependencies)

### Build Instructions

```bash
# Create build directory
mkdir build
cd build

# Configure
cmake ..

# Build
cmake --build .

# Run
./DontFallGuy
```

### Alternative build with specific generator

```bash
# For Unix Makefiles
cmake -G "Unix Makefiles" -B build
cmake --build build

# For Ninja
cmake -G "Ninja" -B build
cmake --build build
```

## Project Structure

```
dont-fall-guy/
├── CMakeLists.txt      # CMake configuration
├── src/
│   └── main.cpp        # Main application entry point
└── README.md           # This file
```

## Features

- CPM automatically downloads and manages all dependencies
- SDL3 for windowing, rendering, and input handling
- SDL3_image for loading various image formats
- SDL3_ttf for text rendering with TrueType fonts
- EnTT for efficient entity component system architecture

## Notes

- On first build, CPM will download all dependencies which may take a few minutes
- CPM caches dependencies to speed up subsequent builds
- Set `CPM_SOURCE_CACHE` environment variable to share dependency cache between projects
