cmake_minimum_required(VERSION 3.28)
project(client LANGUAGES CXX)

# Client library (used by both client executable and tests)
add_library(client_lib
    src/client.cpp
)

target_include_directories(client_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(client_lib PUBLIC
    sctp
)

# Client executable
add_executable(client main.cpp)
target_link_libraries(client PRIVATE client_lib)
