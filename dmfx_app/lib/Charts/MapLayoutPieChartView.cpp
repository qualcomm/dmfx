//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <QMouseEvent>
#include <dm/Charts/MapLayoutPieChartView.h>

using namespace DMFX;

MapLayoutPieChartView::MapLayoutPieChartView(QChart *chart, QWidget *parent)
    : MapChartView(chart, parent) {}

MapLayoutPieChartView::~MapLayoutPieChartView() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapLayoutPieChartView\n";
#endif
}

void MapLayoutPieChartView::mouseDoubleClickEvent(QMouseEvent *E) {}

#include <dm/Charts/moc_MapLayoutPieChartView.cpp>
