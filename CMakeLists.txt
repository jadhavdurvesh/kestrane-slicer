cmake_minimum_required(VERSION 3.24)
project(KestraneSlicer VERSION 0.6.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

include(CTest)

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
    src/import/ImportedModel.h
    src/import/ThreeMfImporter.cpp
    src/import/ThreeMfImporter.h
    src/model/SceneDocument.cpp
    src/model/SceneDocument.h
    src/profiles/ProfileTypes.h
    src/profiles/ProfileCatalog.cpp
    src/profiles/ProfileCatalog.h
    src/profiles/BuildVolumeValidator.cpp
    src/profiles/BuildVolumeValidator.h
    src/slicing/SlicingEngineRunner.cpp
    src/slicing/SlicingEngineRunner.h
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

if(BUILD_TESTING)
    add_executable(SceneDocumentTests
        tests/SceneDocumentTests.cpp
        src/model/SceneDocument.cpp
        src/model/SceneDocument.h
    )
    target_include_directories(SceneDocumentTests PRIVATE src)
    target_link_libraries(SceneDocumentTests PRIVATE
        Qt6::Core
        VTK::CommonCore
        VTK::CommonDataModel
    )
    add_test(NAME SceneDocumentTests COMMAND SceneDocumentTests)

    add_executable(ProfileAndVolumeTests
        tests/ProfileAndVolumeTests.cpp
        src/model/SceneDocument.cpp
        src/profiles/ProfileCatalog.cpp
        src/profiles/BuildVolumeValidator.cpp
    )
    target_include_directories(ProfileAndVolumeTests PRIVATE src)
    target_link_libraries(ProfileAndVolumeTests PRIVATE
        Qt6::Core
        VTK::CommonCore
        VTK::CommonDataModel
    )
    add_test(NAME ProfileAndVolumeTests COMMAND ProfileAndVolumeTests)

    add_executable(FakeSlicerProcess tests/FakeSlicerProcess.cpp)
    target_link_libraries(FakeSlicerProcess PRIVATE Qt6::Core)

    add_executable(SlicingEngineRunnerTests
        tests/SlicingEngineRunnerTests.cpp
        src/slicing/SlicingEngineRunner.cpp
        src/slicing/SlicingEngineRunner.h
    )
    target_include_directories(SlicingEngineRunnerTests PRIVATE src)
    target_link_libraries(SlicingEngineRunnerTests PRIVATE Qt6::Core)
    add_test(
        NAME SlicingEngineRunnerTests
        COMMAND SlicingEngineRunnerTests $<TARGET_FILE:FakeSlicerProcess>
    )

    if(WIN32)
        foreach(testTarget SceneDocumentTests ProfileAndVolumeTests FakeSlicerProcess SlicingEngineRunnerTests)
            add_custom_command(TARGET ${testTarget} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                    $<TARGET_RUNTIME_DLLS:${testTarget}>
                    $<TARGET_FILE_DIR:${testTarget}>
                COMMAND_EXPAND_LISTS
                COMMENT "Copying test runtime DLL dependencies for ${testTarget}"
            )
        endforeach()
    endif()
endif()

if(WIN32)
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
    foreach(testTarget SceneDocumentTests ProfileAndVolumeTests FakeSlicerProcess SlicingEngineRunnerTests)
        if(TARGET ${testTarget})
            target_compile_options(${testTarget} PRIVATE /W4 /permissive-)
        endif()
    endforeach()
else()
    target_compile_options(KestraneSlicer PRIVATE -Wall -Wextra -Wpedantic)
    foreach(testTarget SceneDocumentTests ProfileAndVolumeTests FakeSlicerProcess SlicingEngineRunnerTests)
        if(TARGET ${testTarget})
            target_compile_options(${testTarget} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    endforeach()
endif()

install(TARGETS KestraneSlicer RUNTIME DESTINATION bin)
