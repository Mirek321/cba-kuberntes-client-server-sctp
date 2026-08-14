cmake_minimum_required(VERSION 3.28)
project(CallSim)

# Global C++ Standard Settings
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep compile commands for IDE support
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Set output directory for executables
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Fetch GoogleTest once for all tests
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Enable testing
enable_testing()

# Add subdirectories
# Existing folders in this repo are 'client' and 'server' (lowercase).
# If you have directories named 'proto', 'Client', 'Server', or 'test', add them or rename accordingly.
add_subdirectory(proto)
add_subdirectory(client)
add_subdirectory(server)
#add_subdirectory(test)
