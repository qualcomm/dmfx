//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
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
