set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Charts)

add_library(DMFXCharts
  MapPieSeries.cpp
  MapChartView.cpp
  MapPieView.cpp
  MapPieControl.cpp
  MapLayoutPieChartView.cpp
  ChartSupport.cpp
  SizeSummaryPieChartData.cpp
  SizeSummaryPieChartControl.cpp
  SizeSummaryPieChartView.cpp
  DMFXStatusBar.cpp
  MapToolBar.cpp
  OutputSectionToolBar.cpp
  SummaryToolBar.cpp
)

target_link_libraries(DMFXCharts PUBLIC Qt6::Core Qt6::Widgets Qt6::Charts DMFXCore DMFXSupport)
