cmake_minimum_required(VERSION 3.24)
project(KestraneSlicer VERSION 0.3.0 LANGUAGES CXX)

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

find_package(lib3mf CONFIG REQUIRED)

qt_add_executable(KestraneSlicer
    src/main.cpp
    src/app/MainWindow.cpp
    src/app/MainWindow.h
    src/app/Theme.h
    src/viewport/ModelViewport.cpp
    src/viewport/ModelViewport.h
    src/import/ThreeMfImporter.cpp
    src/import/ThreeMfImporter.h
)

target_include_directories(KestraneSlicer PRIVATE src)

target_link_libraries(KestraneSlicer PRIVATE
    Qt6::Widgets
    Qt6::OpenGLWidgets
    lib3mf::lib3mf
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

if(WIN32)
    # Keep runtime dependencies beside the executable for local smoke testing
    # and the CI artifact. Qt platform plugins are handled by packaging later.
    add_custom_command(TARGET KestraneSlicer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_RUNTIME_DLLS:KestraneSlicer>
            $<TARGET_FILE_DIR:KestraneSlicer>
        COMMAND_EXPAND_LISTS
        COMMENT "Copying runtime DLL dependencies"
    )
endif()

if(MSVC)
    target_compile_options(KestraneSlicer PRIVATE /W4 /permissive-)
else()
    target_compile_options(KestraneSlicer PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS KestraneSlicer RUNTIME DESTINATION bin)
