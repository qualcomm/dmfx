//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/OutputSectionGridLayout.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/OutputSectionWidget.h>
#include <dm/Widgets/PaddingTableView.h>

using namespace DMFX;

OutputSectionGridLayout::OutputSectionGridLayout(const MapConfig *config,
                                                 DMFX::DMFXInfo *DInfo,
                                                 MapOptions *options,
                                                 const DMFX::MapData *mapData)
    : QGridLayout() {
  // Output Section Widget.
  outputSectionWidget = new OutputSectionWidget();
  outputSectionWidget->setLayout(this);

  // Output Section View
  outputSectionTableView = new OutputSectionTableView(
      outputSectionWidget, config, DInfo, options, mapData);
  outputSectionTableView->prepareView(DMFXContext::defaultContext());

  // Padding View
  PaddingTableView = new DMFX::PaddingTableView(outputSectionWidget, config,
                                                DInfo, options, mapData);
}

void OutputSectionGridLayout::prepareOutputSectionGridViewsMap() {
  if (hasOutputSectionView())
    OutputSectionGridViewsMap.insert(
        {getOutputSectionView(), "Output Sections"});
}

std::unordered_map<MapTableView *, QString> &
OutputSectionGridLayout::getOutputSectionGridViewsMap() {
  return OutputSectionGridViewsMap;
}

OutputSectionGridLayout::~OutputSectionGridLayout() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying OutputSectionGridLayout"
            << "\n";
#endif
  delete outputSectionTableView;
  delete PaddingTableView;
}

OutputSectionWidget *OutputSectionGridLayout::getOutputSectionWidget() const {
  return outputSectionWidget;
}

bool OutputSectionGridLayout::hasOutputSectionView() const {
  return outputSectionTableView->hasView();
}

OutputSectionTableView *OutputSectionGridLayout::getOutputSectionView() const {
  return outputSectionTableView->getView();
}

bool OutputSectionGridLayout::hasPaddingTableView() const {
  return PaddingTableView->hasView();
}

DMFX::PaddingTableView *OutputSectionGridLayout::getPaddingTableView() const {
  return PaddingTableView->getView();
}

#include <dm/Layout/moc_OutputSectionGridLayout.cpp>
