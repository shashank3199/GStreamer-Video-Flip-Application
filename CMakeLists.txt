cmake_minimum_required(VERSION 3.16)
project(GStreamerVideoFlip)

# Set C++ standard
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)

# Find GStreamer packages using pkg-config
pkg_check_modules(GSTREAMER REQUIRED
    gstreamer-1.0
    gstreamer-video-1.0
)

# Find Threads package for std::thread support
find_package(Threads REQUIRED)

# Add executable
add_executable(gstreamer_app main.cpp)

# Include directories
target_include_directories(gstreamer_app PRIVATE
    ${GSTREAMER_INCLUDE_DIRS}
)

# Compiler flags (remove the problematic target_compile_definitions line)
target_compile_options(gstreamer_app PRIVATE
    -Wall
    -Wextra
    ${GSTREAMER_CFLAGS_OTHER}
)

# Link directories
target_link_directories(gstreamer_app PRIVATE
    ${GSTREAMER_LIBRARY_DIRS}
)

# Link libraries
target_link_libraries(gstreamer_app
    ${GSTREAMER_LIBRARIES}
    Threads::Threads
)

# Custom target to install dependencies on Ubuntu/Debian
add_custom_target(install-deps
    COMMAND sudo apt update
    COMMAND sudo apt install -y
        build-essential
        pkg-config
        cmake
        libgstreamer1.0-dev
        libgstreamer-plugins-base1.0-dev
        libgstreamer-plugins-bad1.0-dev
        libgstreamer-plugins-good1.0-dev
        # libgstreamer-plugins-ugly1.0-dev
        gstreamer1.0-plugins-base
        gstreamer1.0-plugins-good
        gstreamer1.0-plugins-bad
        # gstreamer1.0-plugins-ugly
        gstreamer1.0-libav
        gstreamer1.0-tools
        gstreamer1.0-x
        gstreamer1.0-alsa
        gstreamer1.0-gl
        gstreamer1.0-gtk3
        gstreamer1.0-qt5
        gstreamer1.0-pulseaudio
    COMMENT "Installing GStreamer dependencies for Ubuntu/Debian"
)

# Custom target to run the application
add_custom_target(run
    COMMAND ./gstreamer_app
    DEPENDS gstreamer_app
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Running the GStreamer application"
)

# Set output directory for better organization
set_target_properties(gstreamer_app PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

# Print some useful information
message(STATUS "GStreamer version: ${GSTREAMER_VERSION}")
message(STATUS "GStreamer include dirs: ${GSTREAMER_INCLUDE_DIRS}")
message(STATUS "GStreamer libraries: ${GSTREAMER_LIBRARIES}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

# Add convenience target to show available targets
add_custom_target(list-targets
    COMMAND ${CMAKE_COMMAND} --build . --target help
    COMMENT "Listing available build targets"
)

# Installation rules (optional)
install(TARGETS gstreamer_app
    RUNTIME DESTINATION bin
)