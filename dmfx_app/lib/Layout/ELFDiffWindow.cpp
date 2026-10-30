//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/ELFDiffWindow.h>
#include <dm/Layout/ScratchPad.h>
#include <dm/Layout/ViewHelp.h>
#include <dm/Widgets/ELFDiffTable.h>
#include <dm/Widgets/MapIcon.h>
#include <dm/Widgets/TableColumnVisibility.h>

#include <QSizePolicy>
#include <QToolBar>
#include <QWidget>

using namespace DMFX;

ELFDiffWindow::ELFDiffWindow(const MapConfig *oldConfig,
                             const MapConfig *newConfig, DMFX::DMFXInfo *,
                             const DMFX::MapData *oldMapData,
                             const DMFX::MapData *newMapData, QWidget *parent)
    : QMainWindow(parent), OldConfig(oldConfig), NewConfig(newConfig) {
  DMFXStatusBar::enable(this, OldConfig);
  ELFDiffTable = new DMFX::ELFDiffTable(oldMapData, newMapData, this);
  prepareWindow();
  configure();
}

ELFDiffWindow::~ELFDiffWindow() = default;

void ELFDiffWindow::configure() {
  const std::string oldBuild =
      OldConfig ? OldConfig->getELFFileName() : std::string("Old ELF");
  const std::string newBuild =
      NewConfig ? NewConfig->getELFFileName() : std::string("New ELF");
  setWindowTitle(
      QString::fromStdString(oldBuild + "  vs  " + newBuild + "  -  ELF Diff"));
  setWindowIcon(MapIcon(":/Icons/dmfx_icon.png"));

  if (!findChild<QToolBar *>("ELFDiffToolBar")) {
    auto *toolbar = new QToolBar("ELFDiffToolBar", this);
    toolbar->setObjectName("ELFDiffToolBar");
    addScratchPadToolbarAction(toolbar, this);
    addTableColumnVisibilityMenu(toolbar, centralWidget());
    auto *spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolbar->addWidget(spacer);
    addViewHelpAction(toolbar, this, ViewHelpKind::ELFDiff);
    addToolBar(toolbar);
  }
}

void ELFDiffWindow::prepareWindow() {
  if (ELFDiffWindowInit)
    return;
  ELFDiffWindowInit = true;
  setCentralWidget(ELFDiffTable);
}

void ELFDiffWindow::showWindow() {
  prepareWindow();
  show();
  showMaximized();
  raise();
  setFocus();
}

bool ELFDiffWindow::validateWindow() const {
  return ELFDiffTable && ELFDiffTable->hasData();
}
