cmake_minimum_required(VERSION 3.28)
project(server LANGUAGES CXX)

find_package(Boost 1.70 REQUIRED)
find_package(Threads REQUIRED)

# Library for server core
add_library(server_lib STATIC
    src/server_router.cpp
    src/fsm_registry.cpp
    src/session.cpp
)

target_include_directories(server_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${Boost_INCLUDE_DIRS}
    ${PROTO_INCLUDE_DIR}
    ${PROTO_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/external/sml/include
)

target_link_libraries(server_lib PUBLIC
    Threads::Threads
    ${PROTO_LIB}
)
target_compile_definitions(server_lib PRIVATE BOOST_ASIO_HEADER_ONLY)

# Server executable
add_executable(server
    main.cpp
)

target_include_directories(server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${Boost_INCLUDE_DIRS}
    ${PROTO_INCLUDE_DIR}
    ${PROTO_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/external/sml/include
)

target_link_libraries(server PRIVATE
    server_lib
)
target_compile_definitions(server PRIVATE BOOST_ASIO_HEADER_ONLY)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
