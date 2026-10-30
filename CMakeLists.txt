cmake_minimum_required(VERSION 3.25)

project(DMFX)

set(CMAKE_CXX_STANDARD 17)

get_filename_component(DMFX_LLVM_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
get_filename_component(DMFX_LLVM_ROOT "${DMFX_LLVM_BIN_DIR}" DIRECTORY)
find_package(LLVM REQUIRED CONFIG
             HINTS "${DMFX_LLVM_ROOT}/lib/cmake/llvm")

add_library(DMFXLLVM INTERFACE)
target_include_directories(DMFXLLVM SYSTEM INTERFACE ${LLVM_INCLUDE_DIRS})
target_link_libraries(DMFXLLVM INTERFACE LLVMObject)

option(DMFX_ENABLE_LLVM_COV
       "Build DMFX with Clang source-based llvm-cov instrumentation" OFF)
message(VERBOSE "DMFX: DMFX_ENABLE_LLVM_COV=${DMFX_ENABLE_LLVM_COV}")

set(DMFX_LLVM_COV_FLAGS -fprofile-instr-generate -fcoverage-mapping)

if(DMFX_ENABLE_LLVM_COV)
  message(VERBOSE
          "DMFX: checking Clang requirement for llvm-cov: ${CMAKE_CXX_COMPILER_ID} (${CMAKE_CXX_COMPILER})")
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "DMFX_ENABLE_LLVM_COV requires Clang/LLVM")
  endif()

  get_filename_component(LLVM_TOOLS_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
  message(VERBOSE "DMFX: searching for LLVM coverage tools in ${LLVM_TOOLS_DIR}")
  find_program(LLVM_PROFDATA_EXECUTABLE NAMES llvm-profdata
               HINTS "${LLVM_TOOLS_DIR}" REQUIRED)
  find_program(LLVM_COV_EXECUTABLE NAMES llvm-cov HINTS "${LLVM_TOOLS_DIR}"
               REQUIRED)
  message(VERBOSE "DMFX: llvm-profdata=${LLVM_PROFDATA_EXECUTABLE}")
  message(VERBOSE "DMFX: llvm-cov=${LLVM_COV_EXECUTABLE}")

  message(VERBOSE
          "DMFX: adding llvm-cov compile/link flags: ${DMFX_LLVM_COV_FLAGS}")
  add_compile_options(${DMFX_LLVM_COV_FLAGS})
  add_link_options(${DMFX_LLVM_COV_FLAGS})
else()
  message(VERBOSE
          "DMFX: llvm-cov instrumentation disabled; no coverage flags added")
endif()

if(WIN32)
  set(BITSERY_INCLUDE_DIR "C:/bitsery/include")
else()
  set(BITSERY_INCLUDE_DIR "/opt/bitsery/include")
endif()

add_subdirectory(dmfx_plugin)
add_subdirectory(dmfx_app)
add_subdirectory(test)
