//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QWidget>
#include <dm/Config/DMFXContext.h>
#include <dm/Layout/SegmentsGridLayout.h>
#include <dm/Widgets/SegmentsTableView.h>
#include <iostream>

using namespace DMFX;

DMFX::SegmentsGridLayout::SegmentsGridLayout(const MapConfig *config,
                                             DMFX::DMFXInfo *DInfo,
                                             MapOptions *options,
                                             const DMFX::MapData *mapData)
    : QGridLayout() {
  SegmentsWidget = new QWidget();
  SegmentsWidget->setLayout(this);

  SegmentsView = new DMFX::SegmentsTableView(SegmentsWidget, config, DInfo,
                                             options, mapData);
  SegmentsView->prepareView(DMFXContext::defaultContext());
  addWidget(SegmentsView, 0, 0);
  setContentsMargins(0, 0, 0, 0);
}

DMFX::SegmentsGridLayout::~SegmentsGridLayout() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SegmentsGridLayout\n";
#endif
  delete SegmentsView;
}

DMFX::SegmentsTableView *
DMFX::SegmentsGridLayout::getSegmentsTableView() const {
  return SegmentsView ? SegmentsView->getView() : nullptr;
}

QWidget *DMFX::SegmentsGridLayout::getSegmentsWidget() const {
  return SegmentsWidget;
}

bool DMFX::SegmentsGridLayout::hasSegmentsTableView() const {
  return SegmentsView && SegmentsView->hasView();
}

bool DMFX::SegmentsGridLayout::hasData() const {
  return hasSegmentsTableView();
}

#include <dm/Layout/moc_SegmentsGridLayout.cpp>
