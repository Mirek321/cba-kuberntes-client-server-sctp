add_library(client_lib STATIC src/client.cpp)
target_include_directories(client_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(client_lib PUBLIC common_lib)

add_executable(client main.cpp)
target_link_libraries(client PRIVATE client_lib)
