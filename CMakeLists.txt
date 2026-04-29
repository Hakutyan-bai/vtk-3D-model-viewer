cmake_minimum_required(VERSION 3.21)

project(ModelScope3D LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC_SEARCH_PATHS
    ${CMAKE_CURRENT_SOURCE_DIR}/ui)

set(_workspace_vtk_dir "F:/VTK-Project/vtk-build-msvc-1441-full/lib/cmake/vtk-9.4")
set(_legacy_vtk_dir "F:/VTK-9.4/VTK-build/lib/cmake/vtk-9.4")

if (EXISTS "${_workspace_vtk_dir}")
  set(_default_vtk_dir "${_workspace_vtk_dir}")
else ()
  set(_default_vtk_dir "${_legacy_vtk_dir}")
endif ()

set(VTK_DIR "${_default_vtk_dir}" CACHE PATH "Path to the VTK package directory")

find_package(VTK REQUIRED
  COMPONENTS
    CommonColor
    CommonCore
    CommonDataModel
    FiltersCore
    FiltersGeometry
    FiltersGeneral
    FiltersModeling
    FiltersSources
    GUISupportQt
    IOGeometry
    IOImport
    IOLegacy
    IOXML
    InteractionStyle
    InteractionWidgets
    RenderingAnnotation
    RenderingCore
    RenderingOpenGL2)

if (NOT DEFINED VTK_QT_VERSION)
  message(FATAL_ERROR "VTK_QT_VERSION is not available. Verify that VTK_DIR points to a valid VTK Qt-enabled package.")
endif ()

find_package(Qt${VTK_QT_VERSION} REQUIRED COMPONENTS OpenGLWidgets Widgets)

set(PROJECT_SOURCES
  src/main.cpp
  src/MainWindow.cpp
  src/MainWindow.h
  ui/MainWindow.ui
  resources/resources.qrc)

add_executable(${PROJECT_NAME} WIN32 ${PROJECT_SOURCES})

target_include_directories(${PROJECT_NAME}
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(${PROJECT_NAME}
  PRIVATE
    ${VTK_LIBRARIES}
    Qt${VTK_QT_VERSION}::OpenGLWidgets
    Qt${VTK_QT_VERSION}::Widgets)

vtk_module_autoinit(
  TARGETS ${PROJECT_NAME}
  MODULES ${VTK_LIBRARIES})
