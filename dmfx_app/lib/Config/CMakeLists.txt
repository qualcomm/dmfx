set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

add_library(DMFXConfig
  MapConfig.cpp
  MapOptions.cpp
  DMFXContext.cpp
  DMFXState.cpp
)

target_include_directories(DMFXConfig PUBLIC
  ${DMFX_SOURCE_ROOT}
  ${CMAKE_CURRENT_BINARY_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/../..
)

target_link_libraries(DMFXConfig PUBLIC Qt6::Core Qt6::Widgets)
