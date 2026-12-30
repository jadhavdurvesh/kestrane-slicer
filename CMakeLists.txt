cmake_minimum_required(VERSION 3.24)
project(KestraneSlicer VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 CONFIG REQUIRED COMPONENTS Widgets OpenGLWidgets)

find_package(VTK CONFIG REQUIRED COMPONENTS
    CommonCore
    CommonDataModel
    FiltersSources
    GUISupportQt
    InteractionStyle
    IOGeometry
    RenderingCore
    RenderingOpenGL2
)

qt_add_executable(KestraneSlicer
    src/main.cpp
    src/app/MainWindow.cpp
    src/app/MainWindow.h
    src/app/Theme.h
    src/viewport/ModelViewport.cpp
    src/viewport/ModelViewport.h
)

target_include_directories(KestraneSlicer PRIVATE src)

target_link_libraries(KestraneSlicer PRIVATE
    Qt6::Widgets
    Qt6::OpenGLWidgets
    VTK::CommonCore
    VTK::CommonDataModel
    VTK::FiltersSources
    VTK::GUISupportQt
    VTK::InteractionStyle
    VTK::IOGeometry
    VTK::RenderingCore
    VTK::RenderingOpenGL2
)

vtk_module_autoinit(
    TARGETS KestraneSlicer
    MODULES
        VTK::CommonCore
        VTK::CommonDataModel
        VTK::FiltersSources
        VTK::GUISupportQt
        VTK::InteractionStyle
        VTK::IOGeometry
        VTK::RenderingCore
        VTK::RenderingOpenGL2
)

if(MSVC)
    target_compile_options(KestraneSlicer PRIVATE /W4 /permissive-)
else()
    target_compile_options(KestraneSlicer PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS KestraneSlicer RUNTIME DESTINATION bin)
