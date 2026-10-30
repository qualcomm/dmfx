set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
include(CMakePackageConfigHelpers)

add_library(DMFXW SHARED
  DMFXAppPlugin.cpp
  DMFXAppPluginLoader.cpp
)

add_library(DMFX::DMFXW ALIAS DMFXW)

target_compile_definitions(DMFXW
  PRIVATE DMFX_CUSTOMVIEWGENERATOR_LIBRARY)

target_include_directories(DMFXW
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../include>
    $<INSTALL_INTERFACE:app/include>)

target_link_libraries(DMFXW
  PUBLIC Qt6::Core
  PRIVATE Qt6::Widgets DMFXCharts)

set_target_properties(DMFXW PROPERTIES
  OUTPUT_NAME DMFXW)

configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/DMFXWConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/DMFXWConfig.cmake
  INSTALL_DESTINATION app/lib/cmake/DMFXW)

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/DMFXWConfigVersion.cmake
  VERSION 1.0.0
  COMPATIBILITY SameMajorVersion)

install(TARGETS DMFXW
  EXPORT DMFXWTargets
  LIBRARY DESTINATION app/lib
  ARCHIVE DESTINATION app/lib
  RUNTIME DESTINATION app/bin)

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../../include/dm/Plugin
  DESTINATION app/include/dm
  FILES_MATCHING PATTERN "*.h")

install(EXPORT DMFXWTargets
  NAMESPACE DMFX::
  DESTINATION app/lib/cmake/DMFXW)

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/DMFXWConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/DMFXWConfigVersion.cmake
  DESTINATION app/lib/cmake/DMFXW)
