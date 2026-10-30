//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/MapConfig.h>
#include <dm/Config/MapOptions.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/ScratchPad.h>
#include <dm/Layout/SearchGridLayout.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/ViewHelp.h>
#include <dm/Widgets/MapIcon.h>
#include <dm/Widgets/TableColumnVisibility.h>

#include <QToolBar>
#include <iostream>

using namespace DMFX;

DMFX::SearchWindow::SearchWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                                 const DMFX::MapData *mapData, QWidget *parent)
    : QMainWindow(parent), Config(config), MapData(mapData) {
  DMFXStatusBar::enable(this, Config);
  Options = std::make_unique<MapOptions>();
  SearchGridLayout =
      new DMFX::SearchGridLayout(config, DInfo, Options.get(), mapData);
  prepareWindow();
  configure();
}

DMFX::SearchWindow::~SearchWindow() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SearchWindow\n";
#endif
  delete SearchGridLayout;
}

void DMFX::SearchWindow::prepareWindow() {
  if (SearchWindowInit)
    return;
  SearchWindowInit = true;
  if (SearchGridLayout)
    setCentralWidget(SearchGridLayout->getSearchWidget());
}

void DMFX::SearchWindow::configure() {
  std::string buildName;
  if (MapData && Config)
    buildName = MapData->getBuildString(Config->getMapFileName());
  setWindowTitle(QString::fromStdString(buildName) + "  -  Search");
  setWindowIcon(MapIcon(":/Icons/dmfx_icon.png"));

  if (!findChild<QToolBar *>("SearchToolBar")) {
    auto *toolbar = new QToolBar("SearchToolBar", this);
    toolbar->setObjectName("SearchToolBar");
    addScratchPadToolbarAction(toolbar, this);
    addTableColumnVisibilityMenu(toolbar, centralWidget());
    addViewHelpAction(toolbar, this, ViewHelpKind::Search);
    addToolBar(toolbar);
  }
}

void DMFX::SearchWindow::showWindow() {
  show();
  showMaximized();
  raise();
  setFocus();
}

bool DMFX::SearchWindow::validateWindow() const {
  return SearchGridLayout && SearchGridLayout->hasData();
}

void DMFX::SearchWindow::applySearch(const QString &pattern, bool useRegex) {
  if (!SearchGridLayout)
    return;
  SearchGridLayout->applySearch(pattern, useRegex);
}

DMFX::SearchGridLayout *
DMFX::SearchWindow::getSearchGridLayoutForTesting() const {
  return SearchGridLayout;
}
