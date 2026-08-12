cmake_minimum_required(VERSION 3.10)
project(cba-kuberntes-client-server-sctp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add subprojects
add_subdirectory(client)
add_subdirectory(server)
