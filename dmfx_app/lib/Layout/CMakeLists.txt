find_package(
  Qt6
  COMPONENTS Widgets Charts
  REQUIRED)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

include_directories(${CMAKE_CURRENT_BINARY_DIR}/DMFXLayout_autogen)

add_library(
  DMFXLayout
  ConfigGridLayout.cpp
  DMFXWindow.cpp
  DiffGridLayout.cpp
  DiffWindow.cpp
  ELFDiffWindow.cpp
  EmptyViewNotice.cpp
  InputSectionGridLayout.cpp
  InputSectionWindow.cpp
  InputAnalysisWindow.cpp
  InputAnalysisGridLayout.cpp
  LinkerScriptFileGridLayout.cpp
  LinkerScriptFileWindow.cpp
  OutputSectionWindow.cpp
  OutputSectionGridLayout.cpp
  OutputSectionHelp.cpp
  RulesGridLayout.cpp
  RulesWindow.cpp
  SegmentsGridLayout.cpp
  SegmentsWindow.cpp
  SearchGridLayout.cpp
  SearchWindow.cpp
  ScratchPad.cpp
  SymbolsGridLayout.cpp
  SymbolsWindow.cpp
  SummaryGridLayout.cpp
  SummaryWindow.cpp
  ViewHelp.cpp
  ViewLoadingOverlay.cpp)

target_link_libraries(
  DMFXLayout PUBLIC Qt6::Widgets Qt6::Charts DMFXCharts DMFXWidgets
                       DMFXSupport)
