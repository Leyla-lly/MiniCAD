cmake_minimum_required(VERSION 3.20)

project(MiniCAD LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTORCC ON)

set(Qt6_DIR
    "D:/programfiles/Qt/6.8.3/msvc2022_64/lib/cmake/Qt6"
    CACHE PATH "Qt6 CMake directory"
)

set(VTK_DIR
    "D:/CAD/Env/VTK/VTK-9.4.1-install-debug/lib/cmake/vtk-9.4"
    CACHE PATH "VTK CMake directory"
)

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Widgets
    OpenGLWidgets
    Svg
)

find_package(VTK 9.4 REQUIRED COMPONENTS
    CommonCore
    CommonDataModel
    FiltersSources
    GUISupportQt
    InteractionStyle
    RenderingCore
    RenderingOpenGL2
)

set(OpenCASCADE_DIR
    "D:/CAD/Env/OCCT/OCCT-8_0_2-debug-install/cmake"
    CACHE PATH "OCCT Debug CMake directory"
)

find_package(OpenCASCADE CONFIG REQUIRED)

add_executable(MiniCAD
    src/main.cpp
    src/MiniCadToolbar.h
    src/MiniCadToolbar.cpp
    resources/minicad_icons.qrc
)

if(MSVC)
    target_compile_options(MiniCAD PRIVATE /utf-8)
endif()

target_include_directories(MiniCAD PRIVATE
    ${OpenCASCADE_INCLUDE_DIR}
)

target_link_directories(MiniCAD PRIVATE
    ${OpenCASCADE_LIBRARY_DIR}
)

target_link_libraries(MiniCAD PRIVATE
    Qt6::Widgets
    Qt6::Svg
    Qt6::OpenGLWidgets
    ${VTK_LIBRARIES}
    ${OpenCASCADE_LIBRARIES}
    TKIVtk
)

vtk_module_autoinit(
    TARGETS MiniCAD
    MODULES ${VTK_LIBRARIES}
)
