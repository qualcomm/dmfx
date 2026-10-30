//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/DiffGridLayout.h>
#include <dm/Layout/DiffWindow.h>
#include <dm/Layout/ScratchPad.h>
#include <dm/Layout/ViewHelp.h>
#include <dm/Widgets/MapIcon.h>
#include <dm/Widgets/TableColumnVisibility.h>

#include <QSizePolicy>
#include <QToolBar>
#include <QWidget>

using namespace DMFX;

DiffWindow::DiffWindow(const MapConfig *oldConfig, const MapConfig *newConfig,
                       DMFX::DMFXInfo *, const DMFX::MapData *oldMapData,
                       const DMFX::MapData *newMapData, QWidget *parent)
    : QMainWindow(parent), OldConfig(oldConfig), NewConfig(newConfig),
      OldMapData(oldMapData), NewMapData(newMapData) {
  DMFXStatusBar::enable(this, OldConfig);
  DiffGridLayout =
      std::make_unique<DMFX::DiffGridLayout>(OldMapData, NewMapData);
  prepareWindow();
  configure();
}

DiffWindow::~DiffWindow() = default;

void DiffWindow::configure() {
  const std::string oldBuild =
      OldMapData->getBuildString(OldConfig->getMapFileName());
  const std::string newBuild =
      NewMapData->getBuildString(NewConfig->getMapFileName());
  setWindowTitle(
      QString::fromStdString(oldBuild + "  vs  " + newBuild + "  -  Diff"));
  setWindowIcon(MapIcon(":/Icons/dmfx_icon.png"));

  if (!findChild<QToolBar *>("DiffToolBar")) {
    auto *toolbar = new QToolBar("DiffToolBar", this);
    toolbar->setObjectName("DiffToolBar");
    addScratchPadToolbarAction(toolbar, this);
    addTableColumnVisibilityMenu(toolbar, centralWidget());
    auto *spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolbar->addWidget(spacer);
    addViewHelpAction(toolbar, this, ViewHelpKind::Diff);
    addToolBar(toolbar);
  }
}

void DiffWindow::prepareWindow() {
  if (DiffWindowInit)
    return;
  DiffWindowInit = true;
  setCentralWidget(DiffGridLayout->getDiffWidget());
}

void DiffWindow::showWindow() {
  prepareWindow();
  show();
  showMaximized();
  raise();
  setFocus();
}

bool DiffWindow::validateWindow() const {
  return DiffGridLayout && DiffGridLayout->getDiffWidget() &&
         DiffGridLayout->getTabWidget() &&
         DiffGridLayout->getBuildSizeDiffTable() &&
         DiffGridLayout->getSegmentsDiffTable();
}
