set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Charts Core5Compat)

add_library(DMFXSupport
  DMFXCapture.cpp
  Timer.cpp
  Logger.cpp
  LoggingCategories.cpp
  Util.cpp
)

target_link_libraries(DMFXSupport PUBLIC Qt6::Core Qt6::Widgets Qt6::Charts Qt6::Core5Compat)
target_compile_definitions(DMFXSupport PUBLIC DMFX_RELEASE_BUILD=$<CONFIG:Release>)
