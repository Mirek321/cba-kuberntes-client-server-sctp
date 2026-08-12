cmake_minimum_required(VERSION 3.10)
project(client LANGUAGES CXX)

file(GLOB_RECURSE CLIENT_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE CLIENT_HDRS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")

if(CLIENT_SRCS)
  add_executable(client ${CLIENT_SRCS})
  target_include_directories(client PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_compile_features(client PRIVATE cxx_std_17)
endif()
