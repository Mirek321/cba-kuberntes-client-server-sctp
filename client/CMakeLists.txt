cmake_minimum_required(VERSION 3.28)
project(client LANGUAGES CXX)

# Client library (used by both client executable and tests)
add_library(client_lib
    src/client.cpp
)

target_include_directories(client_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROTO_INCLUDE_DIR}
    ${PROTO_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/external/sml/include
)

target_link_libraries(client_lib PUBLIC ${PROTO_LIB})

# Client executable
add_executable(client main.cpp)
target_link_libraries(client PRIVATE client_lib)
