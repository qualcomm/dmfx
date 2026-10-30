//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QWidget>
#include <dm/Config/DMFXContext.h>
#include <dm/Layout/InputSectionGridLayout.h>
#include <dm/Widgets/InputSectionsTableView.h>

using namespace DMFX;

DMFX::InputSectionGridLayout::InputSectionGridLayout(
    const MapConfig *config, DMFX::DMFXInfo *DInfo, MapOptions *options,
    const DMFX::MapData *mapData)
    : QGridLayout() {
  InputSectionWidget = new QWidget();
  InputSectionWidget->setLayout(this);

  InputSectionsView = new DMFX::InputSectionsTableView(
      InputSectionWidget, config, DInfo, options, mapData);
  InputSectionsView->prepareView(DMFXContext::defaultContext());
  addWidget(InputSectionsView, 0, 0);
  setContentsMargins(0, 0, 0, 0);
}

DMFX::InputSectionGridLayout::~InputSectionGridLayout() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying InputSectionGridLayout\n";
#endif
  delete InputSectionsView;
}

DMFX::InputSectionsTableView *
DMFX::InputSectionGridLayout::getInputSectionsTableView() const {
  return InputSectionsView ? InputSectionsView->getView() : nullptr;
}

QWidget *DMFX::InputSectionGridLayout::getInputSectionWidget() const {
  return InputSectionWidget;
}

bool DMFX::InputSectionGridLayout::hasInputSectionsTableView() const {
  return InputSectionsView && InputSectionsView->hasView();
}

bool DMFX::InputSectionGridLayout::hasData() const {
  return hasInputSectionsTableView();
}

#include <dm/Layout/moc_InputSectionGridLayout.cpp>
