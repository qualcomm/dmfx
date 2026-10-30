cmake_minimum_required(VERSION 3.25)

set(CMAKE_CXX_STANDARD 17)

project("dmfx_plugin")

include(CheckLinkerFlag)
check_linker_flag(CXX "-Wl,--undefined-version" LINKER_HAS_UNDEFINED_VERSION_OPTION)

option(ENABLE_ELD_PLUGIN_SUPPORT
       "Restrict DMFXPlugin's exported symbols to the ELD universal-plugin ABI"
       ON)

if(UNIX)
  if(ENABLE_ELD_PLUGIN_SUPPORT)
    set(LLVM_EXPORTED_SYMBOL_FILE
        ${CMAKE_CURRENT_SOURCE_DIR}/MCLinkerPlugin.exports)
  endif()
endif()

if(NOT MSVC)
  execute_process(COMMAND ${CMAKE_CXX_COMPILER} --version
                  OUTPUT_VARIABLE clang_full_version_string)
  string(REGEX REPLACE ".*clang version ([0-9]+\\.[0-9]+).*" "\\1"
                       CLANG_VERSION_STRING ${clang_full_version_string})
  # Fix for a LLVM compilation error when compiling with clang > 3.6
  if(CLANG_VERSION_STRING VERSION_GREATER 3.6)
    set(CMAKE_CXX_FLAGS
        "${CMAKE_CXX_FLAGS} -Wall -Wno-pedantic -Wno-pessimizing-move -Werror")
  else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wno-pedantic -Werror")
  endif()
endif()

set(ELD_PLUGINS_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR} CACHE STRING "")
set(ELD_PLUGINS_BINARY_DIR ${CMAKE_CURRENT_BINARY_DIR} CACHE STRING "")
set(TOOLCHAIN_PATH "" CACHE PATH
    "Path to the ELD/LLVM toolchain root used to build DMFXPlugin")
set(DMFX_PLUGIN_FLAVOR "" CACHE STRING
    "Optional DMFXPlugin flavor name used as plugin/lib/<flavor>")
set(DMFX_PLUGIN_COMPILE_OPTIONS "" CACHE STRING
    "Optional compile flags for the DMFXPlugin C++ standard library")
set(DMFX_PLUGIN_LINK_OPTIONS "" CACHE STRING
    "Optional link flags for the DMFXPlugin C++ standard library")
set(DMFX_PLUGIN_STDLIB_LIBRARY "" CACHE FILEPATH
    "Optional C++ standard library for DMFXPlugin")

if(NOT TOOLCHAIN_PATH)
  message(FATAL_ERROR
          "TOOLCHAIN_PATH must be set to the ELD/LLVM toolchain root when building DMFXPlugin")
endif()

set(DMFX_PLUGIN_TOOLCHAIN_INCLUDE_DIR
    "${TOOLCHAIN_PATH}/include/ELD/PluginAPI")
set(DMFX_PLUGIN_TOOLCHAIN_LIBRARY_DIR "${TOOLCHAIN_PATH}/lib")

set(DMFX_PLUGIN_RUNTIME_LIBRARY_DIRS "")
if(DEFINED LLVM_LIBRARY_DIRS)
  list(APPEND DMFX_PLUGIN_RUNTIME_LIBRARY_DIRS ${LLVM_LIBRARY_DIRS})
endif()
if(DEFINED DMFX_LLVM_ROOT AND DMFX_LLVM_ROOT)
  list(APPEND DMFX_PLUGIN_RUNTIME_LIBRARY_DIRS "${DMFX_LLVM_ROOT}/lib")
endif()
list(APPEND DMFX_PLUGIN_RUNTIME_LIBRARY_DIRS
     "${DMFX_PLUGIN_TOOLCHAIN_LIBRARY_DIR}")
list(REMOVE_DUPLICATES DMFX_PLUGIN_RUNTIME_LIBRARY_DIRS)

if(NOT IS_DIRECTORY "${DMFX_PLUGIN_TOOLCHAIN_INCLUDE_DIR}")
  message(FATAL_ERROR
          "TOOLCHAIN_PATH does not contain ${DMFX_PLUGIN_TOOLCHAIN_INCLUDE_DIR}")
endif()

if(NOT IS_DIRECTORY "${DMFX_PLUGIN_TOOLCHAIN_LIBRARY_DIR}")
  message(FATAL_ERROR
          "TOOLCHAIN_PATH does not contain ${DMFX_PLUGIN_TOOLCHAIN_LIBRARY_DIR}")
endif()

if(DMFX_PLUGIN_FLAVOR)
  set(DMFX_PLUGIN_INSTALL_DIR "plugin/lib/${DMFX_PLUGIN_FLAVOR}")
else()
  set(DMFX_PLUGIN_INSTALL_DIR "plugin/lib")
endif()

message(STATUS "DMFXPlugin toolchain: ${TOOLCHAIN_PATH}")
message(STATUS "DMFXPlugin install directory: ${DMFX_PLUGIN_INSTALL_DIR}")
message(STATUS
        "DMFXPlugin runtime library directories: ${DMFX_PLUGIN_RUNTIME_LIBRARY_DIRS}")

include_directories("${DMFX_PLUGIN_TOOLCHAIN_INCLUDE_DIR}")

if(UNIX)
  set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
  set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)
endif()

set(PLUGINS_DMFXPLUGIN_DIR ${CMAKE_CURRENT_SOURCE_DIR})

include_directories(${CMAKE_CURRENT_BINARY_DIR})
include_directories(SYSTEM ${BITSERY_INCLUDE_DIR})

set(SOURCES DMFXPlugin.cpp)

set(SHARED_LIB_SOURCES ${SOURCES})

set(bsl ${BUILD_SHARED_LIBS})

set(BUILD_SHARED_LIBS ON)

set(Python3_FIND_STRATEGY LOCATION)

find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter Development)
message(STATUS "DMFXPy Python: ${Python3_EXECUTABLE} (${Python3_VERSION})")

if(NOT pybind11_DIR)
  find_program(DMFX_PYBIND11_CONFIG_EXECUTABLE NAMES pybind11-config NO_CACHE)
endif()
if(NOT pybind11_DIR AND DMFX_PYBIND11_CONFIG_EXECUTABLE)
  execute_process(
    COMMAND ${DMFX_PYBIND11_CONFIG_EXECUTABLE} --cmakedir
    OUTPUT_VARIABLE DMFX_PYBIND11_CMAKE_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
  if(EXISTS "${DMFX_PYBIND11_CMAKE_DIR}/pybind11Config.cmake")
    set(pybind11_DIR "${DMFX_PYBIND11_CMAKE_DIR}" CACHE PATH
        "pybind11 CMake package directory" FORCE)
  endif()
endif()
set(PYBIND11_FINDPYTHON ON)

find_package(pybind11 REQUIRED CONFIG)
if(pybind11_VERSION VERSION_GREATER_EQUAL "3.0.0" AND
   pybind11_VERSION VERSION_LESS "3.0.3")
  message(FATAL_ERROR
          "pybind11 ${pybind11_VERSION} leaks Python binding objects. Use pybind11 3.0.3 or newer, or a compatible 2.x release; select it with -Dpybind11_DIR=<package>/share/cmake/pybind11.")
endif()

# Build the Python Module
if(DMFX_ENABLE_LLVM_COV)
  message(VERBOSE
          "DMFX: building DMFXPy with pybind11 NO_EXTRAS for llvm-cov")
  pybind11_add_module(DMFXPy NO_EXTRAS DMFXPythonAPI.cpp)
else()
  message(VERBOSE "DMFX: building DMFXPy with default pybind11 flags")
  pybind11_add_module(DMFXPy DMFXPythonAPI.cpp)
endif()
target_include_directories(DMFXPy PRIVATE
  ${CMAKE_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/dmfx_app/include)
set(DMFX_LLVMELFREADER_SOURCE
    ${CMAKE_SOURCE_DIR}/dmfx_app/lib/Core/LLVMELFReader.cpp)
target_sources(DMFXPy PRIVATE ${DMFX_LLVMELFREADER_SOURCE})
set(DMFX_LLVMELFREADER_COMPILE_OPTIONS "")
if(DEFINED LLVM_ENABLE_RTTI AND NOT LLVM_ENABLE_RTTI)
  list(APPEND DMFX_LLVMELFREADER_COMPILE_OPTIONS -fno-rtti)
endif()
if(DEFINED LLVM_ENABLE_EH AND NOT LLVM_ENABLE_EH)
  list(APPEND DMFX_LLVMELFREADER_COMPILE_OPTIONS -fno-exceptions)
endif()
if(DMFX_LLVMELFREADER_COMPILE_OPTIONS)
  set_source_files_properties(
    ${DMFX_LLVMELFREADER_SOURCE}
    PROPERTIES COMPILE_OPTIONS "${DMFX_LLVMELFREADER_COMPILE_OPTIONS}")
endif()
target_link_directories(DMFXPy PRIVATE
  "${DMFX_PLUGIN_TOOLCHAIN_LIBRARY_DIR}")
target_link_libraries(DMFXPy PRIVATE DMFXLLVM LW)
if(WIN32)
  add_custom_command(TARGET DMFXPy POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${TOOLCHAIN_PATH}/bin/LW.dll" "$<TARGET_FILE_DIR:DMFXPy>")
endif()
if(UNIX)
  set_target_properties(
    DMFXPy PROPERTIES BUILD_RPATH "${DMFX_PLUGIN_RUNTIME_LIBRARY_DIRS}"
                         INSTALL_RPATH "${DMFX_PLUGIN_RUNTIME_LIBRARY_DIRS}")
endif()

add_library(DMFXPlugin ${SHARED_LIB_SOURCES})
target_include_directories(DMFXPlugin PRIVATE ${CMAKE_SOURCE_DIR})
target_link_directories(DMFXPlugin PRIVATE
  "${DMFX_PLUGIN_TOOLCHAIN_LIBRARY_DIR}")
target_link_libraries(DMFXPlugin PRIVATE LW)
if(UNIX)
  set_target_properties(
    DMFXPlugin PROPERTIES BUILD_RPATH "${DMFX_PLUGIN_RUNTIME_LIBRARY_DIRS}"
                             INSTALL_RPATH "${DMFX_PLUGIN_RUNTIME_LIBRARY_DIRS}")
endif()

if(DMFX_PLUGIN_COMPILE_OPTIONS)
  target_compile_options(DMFXPlugin PRIVATE
    ${DMFX_PLUGIN_COMPILE_OPTIONS})
endif()

if(DMFX_PLUGIN_LINK_OPTIONS)
  target_link_options(DMFXPlugin PRIVATE ${DMFX_PLUGIN_LINK_OPTIONS})
endif()

if(DMFX_PLUGIN_STDLIB_LIBRARY)
  target_link_libraries(DMFXPlugin PRIVATE
    "${DMFX_PLUGIN_STDLIB_LIBRARY}")
endif()

if(LINKER_HAS_UNDEFINED_VERSION_OPTION)
  target_link_options(DMFXPlugin PRIVATE "-Wl,--undefined-version")
endif()

if(UNIX AND LLVM_EXPORTED_SYMBOL_FILE)
  set(dmfx_plugin_version_script
      ${CMAKE_CURRENT_BINARY_DIR}/DMFXPlugin.version_script)
  add_custom_command(OUTPUT ${dmfx_plugin_version_script}
    COMMAND "${Python3_EXECUTABLE}" "-c"
    "import sys; \
     lines = ['    ' + l.rstrip() + ';' for l in sys.stdin if l.strip()]; \
     print('{'); \
     print('  global:'); \
     print('\\n'.join(lines)); \
     print('  local: *;'); \
     print('};')"
    < ${LLVM_EXPORTED_SYMBOL_FILE} > ${dmfx_plugin_version_script}
    DEPENDS ${LLVM_EXPORTED_SYMBOL_FILE}
    VERBATIM
    COMMENT "Generating version script for DMFXPlugin")
  add_custom_target(DMFXPlugin_exports DEPENDS ${dmfx_plugin_version_script})
  add_dependencies(DMFXPlugin DMFXPlugin_exports)
  target_link_options(DMFXPlugin PRIVATE
    "-Wl,--version-script=${dmfx_plugin_version_script}")
endif()

if(WIN32)
  install(TARGETS DMFXPlugin RUNTIME DESTINATION plugin/bin
    ARCHIVE DESTINATION plugin/lib
    PUBLIC_HEADER DESTINATION include/DMFXPlugin)
  install(TARGETS DMFXPy LIBRARY DESTINATION plugin/bin
    RUNTIME DESTINATION plugin/bin)
  install(FILES "${TOOLCHAIN_PATH}/bin/LW.dll" DESTINATION plugin/bin)
  install(PROGRAMS "${CMAKE_CURRENT_SOURCE_DIR}/dmfx.py"
    DESTINATION plugin/bin)
else()
  install(TARGETS DMFXPlugin LIBRARY DESTINATION "${DMFX_PLUGIN_INSTALL_DIR}"
    PUBLIC_HEADER DESTINATION include/DMFXPlugin)

  install(
    DIRECTORY "${CMAKE_BINARY_DIR}/dmfx_plugin/" # Source directory
    DESTINATION "${DMFX_PLUGIN_INSTALL_DIR}"
    FILES_MATCHING
    PATTERN "DMFXPy*.so"
    PATTERN "CMakeFiles" EXCLUDE
  )

endif()

set(BUILD_SHARED_LIBS ${bsl})
