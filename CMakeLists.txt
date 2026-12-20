cmake_minimum_required(VERSION 3.21)
project(DartStream VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)

qt_add_executable(DartStream WIN32
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
)

target_link_libraries(DartStream PRIVATE Qt6::Widgets)

target_compile_definitions(DartStream PRIVATE
    DARTSTREAM_VERSION="${PROJECT_VERSION}"
)

if(MSVC)
    target_compile_options(DartStream PRIVATE /W4 /permissive- /O2)
    target_compile_definitions(DartStream PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )
else()
    target_compile_options(DartStream PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS DartStream RUNTIME DESTINATION .)
