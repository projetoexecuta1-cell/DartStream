cmake_minimum_required(VERSION 3.21)
project(DartStream VERSION 0.1.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(DartStream WIN32 src/main.cpp)
target_compile_definitions(DartStream PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(DartStream PRIVATE d3d11 dxgi)

if(MSVC)
  target_compile_options(DartStream PRIVATE /W4 /permissive- /O2)
  target_link_options(DartStream PRIVATE /SUBSYSTEM:WINDOWS)
endif()

install(TARGETS DartStream RUNTIME DESTINATION .)
