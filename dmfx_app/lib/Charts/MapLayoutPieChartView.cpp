//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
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
