//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <dm/Charts/MapChartView.h>

using namespace DMFX;

MapChartView::MapChartView(QChart *chart, QWidget *parent)
    : QChartView(chart, parent) {}

MapChartView::~MapChartView() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapChartView\n";
#endif
}

#include <dm/Charts/moc_MapChartView.cpp>
