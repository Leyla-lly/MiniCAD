cmake_minimum_required(VERSION 3.21)
project(MiniCAD LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Svg)

set(MINICAD_UI_SOURCES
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
)
add_library(minicad_ui STATIC ${MINICAD_UI_SOURCES})
target_include_directories(minicad_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(minicad_ui PUBLIC Qt6::Widgets Qt6::Svg)
if(MSVC)
    target_compile_options(minicad_ui PUBLIC /utf-8)
endif()

add_executable(MiniCAD WIN32 src/main.cpp resources/fabricad.qrc)
target_link_libraries(MiniCAD PRIVATE minicad_ui)

# Deploy Qt DLLs and plugins for running outside Visual Studio.
if(WIN32)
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
