//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QWidget>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/DiffGridLayout.h>
#include <dm/Widgets/BuildSizeDiffTable.h>
#include <dm/Widgets/DMFXTabWidget.h>
#include <dm/Widgets/OutputSectionDiffTable.h>
#include <dm/Widgets/SegmentsDiffTable.h>

using namespace DMFX;

DMFX::DiffGridLayout::DiffGridLayout(const DMFX::MapData *oldMapData,
                                     const DMFX::MapData *newMapData)
    : QGridLayout() {
  DiffWidget = new QWidget();
  DiffWidget->setLayout(this);

  TabWidget = new DMFXTabWidget();
  BuildSizeDiffTable =
      new DMFX::BuildSizeDiffTable(oldMapData, newMapData, DiffWidget);
  TabWidget->addTab(BuildSizeDiffTable, "Build Size Diff");
  SegmentsDiffTable =
      new DMFX::SegmentsDiffTable(oldMapData, newMapData, DiffWidget);
  TabWidget->addTab(SegmentsDiffTable, "Segments Diff");
  auto *outputSectionDiffTable =
      new OutputSectionDiffTable(oldMapData, newMapData, DiffWidget);
  TabWidget->addTab(outputSectionDiffTable, "Output Section Diff");

  addWidget(TabWidget, 0, 0);
  setContentsMargins(0, 0, 0, 0);
}

QWidget *DMFX::DiffGridLayout::getDiffWidget() const { return DiffWidget; }

DMFXTabWidget *DMFX::DiffGridLayout::getTabWidget() const { return TabWidget; }

DMFX::BuildSizeDiffTable *DMFX::DiffGridLayout::getBuildSizeDiffTable() const {
  return BuildSizeDiffTable;
}

DMFX::SegmentsDiffTable *DMFX::DiffGridLayout::getSegmentsDiffTable() const {
  return SegmentsDiffTable;
}

DMFX::DiffGridLayout::~DiffGridLayout() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying DiffGridLayout"
            << "\n";
#endif
  delete TabWidget;
}
