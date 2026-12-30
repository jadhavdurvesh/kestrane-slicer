cmake_minimum_required(VERSION 3.24)
project(KestraneSlicer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)

qt_add_executable(KestraneSlicer
    src/main.cpp
    src/app/MainWindow.cpp
    src/app/MainWindow.h
    src/app/Theme.h
)

target_link_libraries(KestraneSlicer PRIVATE Qt6::Widgets)
target_include_directories(KestraneSlicer PRIVATE src)

if(MSVC)
    target_compile_options(KestraneSlicer PRIVATE /W4 /permissive-)
else()
    target_compile_options(KestraneSlicer PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS KestraneSlicer RUNTIME DESTINATION bin)
