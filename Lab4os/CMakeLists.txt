cmake_minimum_required(VERSION 3.10)
project(OS_Lab4 C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

add_library(impl1 SHARED impl1.c)
target_link_libraries(impl1 m)

add_library(impl2 SHARED impl2.c)
target_link_libraries(impl2 m)

add_executable(prog1 prog1.c)
target_link_libraries(prog1 impl1 m)
set_target_properties(prog1 PROPERTIES 
    BUILD_RPATH "$ORIGIN" 
    INSTALL_RPATH "$ORIGIN"
)

add_executable(prog2 prog2.c)
target_link_libraries(prog2 ${CMAKE_DL_LIBS})