find_package(Threads REQUIRED)

add_library(server_lib STATIC src/server.cpp src/session.cpp)
target_include_directories(server_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(server_lib PUBLIC common_lib Threads::Threads)

add_executable(server main.cpp)
target_link_libraries(server PRIVATE server_lib)
