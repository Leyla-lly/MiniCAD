cmake_minimum_required(VERSION 3.21)
project(MiniCAD LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Widgets
    Svg
    OpenGLWidgets
)

set(VTK_DIR
    "D:/CAD/Env/VTK/VTK-9.4.1-install-debug/lib/cmake/vtk-9.4"
)

find_package(VTK 9.4 REQUIRED COMPONENTS
    CommonCore
    CommonDataModel
    FiltersSources
    InteractionStyle
    RenderingCore
    RenderingOpenGL2
    GUISupportQt
)

# 确认 VTK 使用的 Qt 主版本与 MiniCAD 一致
if(DEFINED VTK_QT_VERSION)
    if(NOT VTK_QT_VERSION STREQUAL "6")
        message(FATAL_ERROR
            "This VTK was built with Qt ${VTK_QT_VERSION}; MiniCAD requires Qt 6."
        )
    endif()
endif()

message(STATUS "MiniCAD VTK version: ${VTK_VERSION}")
message(STATUS "MiniCAD VTK directory: ${VTK_DIR}")
message(STATUS "MiniCAD VTK Qt version: ${VTK_QT_VERSION}")
# OCCT Debug 安装目录中的 CMake 配置
set(OpenCASCADE_DIR
    "D:/CAD/Env/OCCT/OCCT-8_0_2-debug-install/cmake"
)

# 本次只使用基础、几何和建模算法模块
find_package(OpenCASCADE CONFIG REQUIRED COMPONENTS
    FoundationClasses
    ModelingData
    ModelingAlgorithms
)

message(STATUS "MiniCAD OCCT version: ${OpenCASCADE_VERSION}")
message(STATUS "MiniCAD OCCT include: ${OpenCASCADE_INCLUDE_DIR}")

set(MINICAD_UI_SOURCES
    src/app/CommandCard.cpp src/app/CommandCard.h
    src/app/BoxDialog.cpp src/app/BoxDialog.h
    src/app/SidebarPanel.cpp src/app/SidebarPanel.h
    src/app/MiniCadWindow.cpp src/app/MiniCadWindow.h
    src/app/MainToolbar.cpp src/app/MainToolbar.h
    src/app/ToolbarModel.cpp src/app/ToolbarModel.h
    src/app/ToolbarCommands.h
    src/app/Icons.cpp src/app/Icons.h
    src/app/ThemeManager.cpp src/app/ThemeManager.h
    src/theme/Tokens.cpp src/theme/Tokens.h
    src/theme/QssTemplate.cpp src/theme/QssTemplate.h
    src/app/MiniCadSidebar.h
    src/app/MiniCadModelTree.h
    src/viewer/CadViewport.h src/viewer/CadViewport.cpp
)
add_library(minicad_ui STATIC ${MINICAD_UI_SOURCES})
target_include_directories(minicad_ui PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${OpenCASCADE_INCLUDE_DIR}"
)
target_link_libraries(minicad_ui PUBLIC
    Qt6::Widgets
    Qt6::Svg
    Qt6::OpenGLWidgets

    ${VTK_LIBRARIES}

    TKernel
    TKMath
    TKG2d
    TKG3d
    TKGeomBase
    TKBRep
    TKGeomAlgo
    TKTopAlgo
    TKPrim
    TKMesh
)

if(MSVC)
    target_compile_options(minicad_ui PUBLIC /utf-8)
endif()

add_executable(MiniCAD WIN32 src/main.cpp resources/fabricad.qrc)
target_link_libraries(MiniCAD PRIVATE minicad_ui)
vtk_module_autoinit(
    TARGETS minicad_ui MiniCAD
    MODULES ${VTK_LIBRARIES}
)

# Deploy Qt DLLs and plugins for running outside Visual Studio.
if(WIN32)
    # 将已链接的动态库复制到程序目录
    add_custom_command(TARGET MiniCAD POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            $<TARGET_RUNTIME_DLLS:MiniCAD>
            "$<TARGET_FILE_DIR:MiniCAD>"
        COMMAND_EXPAND_LISTS
        VERBATIM
    )
    get_target_property(_qt_qmake Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin "${_qt_qmake}" DIRECTORY)
    find_program(MINICAD_WINDEPLOYQT windeployqt HINTS "${_qt_bin}")
    if(MINICAD_WINDEPLOYQT)
        add_custom_command(TARGET MiniCAD POST_BUILD
            COMMAND "${MINICAD_WINDEPLOYQT}" --no-translations
                "$<IF:$<CONFIG:Debug>,--debug,--release>" "$<TARGET_FILE:MiniCAD>"
            VERBATIM)
    endif()
endif()

option(MINICAD_BUILD_TESTS "Build toolbar integration tests" OFF)
if(MINICAD_BUILD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(toolbar_integration tests/ToolbarIntegration.cpp resources/fabricad.qrc)
    target_link_libraries(toolbar_integration PRIVATE minicad_ui Qt6::Test)
    add_test(NAME toolbar_integration COMMAND toolbar_integration)
    set_tests_properties(toolbar_integration PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
endif()
