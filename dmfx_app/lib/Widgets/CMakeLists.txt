set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Charts Core5Compat)

add_library(DMFXWidgets
  BuildSizeDiffTable.cpp
  BuildSizeDiffTableData.cpp
  ClosableHeaderView.cpp
  ConfigGUITabWidget.cpp
  DMFXTabWidget.cpp
  DockWidget.cpp
  ELFDiffTable.cpp
  ELFDiffTableData.cpp
  MapTableControl.cpp
  MapTableView.cpp
  MapInfoTableControl.cpp
  MapInfoTableData.cpp
  MapInfoTableView.cpp
  SearchableTableView.cpp
  MapTableWidgetItem.cpp
  MapTableWidgetRadixItem.cpp
  MapTableWidgetLocaleItem.cpp
  File.cpp
  MapTabWidget.cpp
  OutputSectionTableControl.cpp
  OutputSectionDiffTable.cpp
  OutputSectionDiffTableData.cpp
  OutputSectionTableData.cpp
  OutputSectionTableView.cpp
  PaddingTableView.cpp
  RulesTableView.cpp
  RulesTableData.cpp
  MatchedInputSectionsTableView.cpp
  RuleSymbolsTableView.cpp
  InputSectionsTableControl.cpp
  InputSectionsTableData.cpp
  InputSectionsTableView.cpp
  LinkerScriptHierarchyTreeView.cpp
  SegmentsTableControl.cpp
  SegmentsTableData.cpp
  SegmentsTableView.cpp
  SegmentsDiffTable.cpp
  SegmentsDiffTableData.cpp
  SymbolsTableControl.cpp
  SymbolsTableData.cpp
  SymbolsTableView.cpp
  TableViewConfigGUIWidget.cpp
  TableColumnVisibility.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../../include/dm/Resources/resources.qrc
)

target_link_libraries(DMFXWidgets PUBLIC DMFXCore DMFXCharts DMFXSupport Qt6::Widgets Qt6::Charts Qt6::Core5Compat)
