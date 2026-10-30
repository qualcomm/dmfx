//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Charts/SizeSummaryPieChartView.h>
#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Config/MapOptions.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/SummaryGridLayout.h>
#include <dm/Widgets/MapInfoTableView.h>

using namespace DMFX;

SummaryGridLayout::SummaryGridLayout(const MapConfig *config, DMFXInfo *DInfo,
                                     MapOptions *options,
                                     const MapData *mapData)
    : QGridLayout() {
  centralWidget = new QWidget();
  centralWidget->setLayout(this);

  sizeSummaryPieChartView =
      new SizeSummaryPieChartView(config, DInfo, mapData, options);
  DMFXContext ctx;
  sizeSummaryPieChartView->prepareView(ctx);

  // Add the pie chart view widget at grid position (0, 0)
  addWidget(sizeSummaryPieChartView->getView(), 0, 0);

  mapInfoTableView = new MapInfoTableView(centralWidget, mapData);
  addWidget(mapInfoTableView, 0, 1);
}

SizeSummaryPieChartView *SummaryGridLayout::getSizeSummaryPieChartView() const {
  return sizeSummaryPieChartView;
}

MapInfoTableView *SummaryGridLayout::getMapInfoTableView() const {
  return mapInfoTableView;
}

QWidget *SummaryGridLayout::getCentralWidget() const { return centralWidget; }

SummaryGridLayout::~SummaryGridLayout() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SummaryGridLayout\n";
#endif
  delete sizeSummaryPieChartView;
}

#include <dm/Layout/moc_SummaryGridLayout.cpp>
