cmake_minimum_required(VERSION 3.28)
project(server LANGUAGES CXX)

find_package(Threads REQUIRED)

# Library for server core
add_library(server_lib STATIC
    src/server.cpp
    src/session.cpp
)

target_include_directories(server_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROTO_INCLUDE_DIR}
    ${PROTO_SOURCE_DIR}
)

target_link_libraries(server_lib PUBLIC
    Threads::Threads
    ${PROTO_LIB}
)

# Server executable
add_executable(server
    main.cpp
)

target_include_directories(server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROTO_INCLUDE_DIR}
    ${PROTO_SOURCE_DIR}
)

target_link_libraries(server PRIVATE
    server_lib
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
