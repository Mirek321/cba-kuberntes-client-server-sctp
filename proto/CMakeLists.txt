cmake_minimum_required(VERSION 3.28)
project(proto LANGUAGES CXX)

find_package(Protobuf REQUIRED CONFIG)

add_library(proto_lib STATIC
    proto_helper.cpp
)

target_link_libraries(proto_lib PUBLIC protobuf::libprotobuf)

target_include_directories(proto_lib
    PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
    $<INSTALL_INTERFACE:include>
)

protobuf_generate(
    TARGET      proto_lib
    PROTOS      Message.proto
    LANGUAGE    cpp
)

set(PROTO_INCLUDE_DIR ${CMAKE_CURRENT_BINARY_DIR} PARENT_SCOPE)
set(PROTO_LIB proto_lib PARENT_SCOPE)
set(PROTO_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR} PARENT_SCOPE)
