cmake_minimum_required(VERSION 3.25)

project(dmfx_app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Keep compile flags similar to dmfx
if(UNIX)
  add_compile_options(-Wall -Wno-pedantic -Wno-pessimizing-move -Werror -Qunused-arguments)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules")
get_filename_component(DMFX_SOURCE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

include_directories(${CMAKE_CURRENT_BINARY_DIR})
include_directories(${BITSERY_INCLUDE_DIR})

if(NOT TARGET DMFXLLVM)
  find_package(LLVM REQUIRED CONFIG)

  add_library(DMFXLLVM INTERFACE)
  target_include_directories(DMFXLLVM SYSTEM INTERFACE ${LLVM_INCLUDE_DIRS})
  target_link_libraries(DMFXLLVM INTERFACE LLVMObject)
endif()

# Match dmfx expectations
set(DMFX_RESOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include/dm/Resources/")

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Charts Core5Compat)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_BINARY_DIR}/include)
include_directories(${DMFX_SOURCE_ROOT})

add_subdirectory(lib)

add_subdirectory(tools)

option(DMFX_APP_ENABLE_SPHINX_DOCS "Build DMFX app Sphinx documentation" OFF)
if(DMFX_APP_ENABLE_SPHINX_DOCS)
  add_subdirectory(docs)
endif()
