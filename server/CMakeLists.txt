cmake_minimum_required(VERSION 3.10)
project(server LANGUAGES CXX)

file(GLOB_RECURSE SERVER_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE SERVER_HDRS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")

if(SERVER_SRCS)
  add_executable(server ${SERVER_SRCS})
  target_include_directories(server PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_compile_features(server PRIVATE cxx_std_17)
endif()
