set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core)

set(DMFX_LLVMELFREADER_COMPILE_OPTIONS "")
if(DEFINED LLVM_ENABLE_RTTI AND NOT LLVM_ENABLE_RTTI)
  list(APPEND DMFX_LLVMELFREADER_COMPILE_OPTIONS -fno-rtti)
endif()
if(DEFINED LLVM_ENABLE_EH AND NOT LLVM_ENABLE_EH)
  list(APPEND DMFX_LLVMELFREADER_COMPILE_OPTIONS -fno-exceptions)
endif()
if(DMFX_LLVMELFREADER_COMPILE_OPTIONS)
  set_source_files_properties(
    LLVMELFReader.cpp
    PROPERTIES COMPILE_OPTIONS "${DMFX_LLVMELFREADER_COMPILE_OPTIONS}")
  set_source_files_properties(
    LLVMArchiveReader.cpp
    PROPERTIES COMPILE_OPTIONS "${DMFX_LLVMELFREADER_COMPILE_OPTIONS}")
endif()

add_library(DMFXCore
  MapData.cpp
  MemoryReportData.cpp
  TextMapToBinaryConverter.cpp
  LLVMELFReader.cpp
  LLVMArchiveReader.cpp
  JSONData.cpp
  DMFXInfo.cpp
)

target_include_directories(DMFXCore PRIVATE ${BITSERY_INCLUDE_DIR})

target_include_directories(DMFXCore PUBLIC
  ${DMFX_SOURCE_ROOT}
  ${CMAKE_CURRENT_BINARY_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

# Qt core
target_link_libraries(DMFXCore
  PUBLIC Qt6::Core Qt6::Widgets DMFXConfig
  PRIVATE DMFXLLVM
)
