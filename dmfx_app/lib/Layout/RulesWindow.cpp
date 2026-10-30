//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QToolBar>
#include <QWidget>
#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/RulesWindow.h>
#include <dm/Layout/ScratchPad.h>
#include <dm/Layout/ViewHelp.h>
#include <dm/Widgets/MapIcon.h>
#include <dm/Widgets/MatchedInputSectionsTableView.h>
#include <dm/Widgets/RuleSymbolsTableView.h>
#include <dm/Widgets/RulesTableView.h>
#include <dm/Widgets/TableColumnVisibility.h>
#include <iostream>

using namespace DMFX;

DMFX::RulesWindow::RulesWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                               const DMFX::MapData *mapData, QWidget *parent)
    : QMainWindow(parent), Config(config), MapData(mapData) {
  DMFXStatusBar::enable(this, Config);
  Options = std::make_unique<MapOptions>();
  RulesGridLayout = std::make_unique<DMFX::RulesGridLayout>(
      config, DInfo, Options.get(), mapData);

  QWidget *rulesWidget = RulesGridLayout->getRulesWidget();
  if (rulesWidget)
    rulesWidget->setWindowTitle("Linker Script Rules");
  setCentralWidget(rulesWidget);

  std::string buildName;
  if (MapData && Config)
    buildName = MapData->getBuildString(Config->getMapFileName());
  setWindowTitle(QString::fromStdString(buildName) +
                 "  -  Linker Script Rules");
  setWindowIcon(MapIcon(":/Icons/dmfx_icon.png"));

  configure();
}

DMFX::RulesWindow::~RulesWindow() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying RulesWindow\n";
#endif
}

void DMFX::RulesWindow::configure() {
  if (Toolbar)
    return;

  Toolbar = new QToolBar("RulesToolBar", this);
  Toolbar->setObjectName("RulesToolBar");
  addScratchPadToolbarAction(Toolbar, this);
  addTableColumnVisibilityMenu(Toolbar, centralWidget());

  auto *filterLabel = new QLabel(tr("Filter Rules: "), Toolbar);
  filterLabel->setObjectName("RulesFilterLabel");
  Toolbar->addWidget(filterLabel);

  FilterInputText = new QLineEdit(Toolbar);
  FilterInputText->setObjectName("RulesFilterInput");
  FilterInputText->setPlaceholderText(
      tr("Rule Filter Pattern (case sensitive)"));
  Toolbar->addWidget(FilterInputText);

  ResetFilter = new QPushButton(tr("Reset"), Toolbar);
  ResetFilter->setObjectName("RulesResetFilter");
  Toolbar->addWidget(ResetFilter);

  connect(FilterInputText, &QLineEdit::textChanged, this,
          &DMFX::RulesWindow::doFilter, Qt::UniqueConnection);
  connect(ResetFilter, &QPushButton::released, this,
          &DMFX::RulesWindow::resetFilterItems, Qt::UniqueConnection);
  connect(ResetFilter, &QPushButton::released, FilterInputText,
          &QLineEdit::clear, Qt::UniqueConnection);

  addViewHelpAction(Toolbar, this, ViewHelpKind::Rules);
  addToolBar(Toolbar);
}

bool DMFX::RulesWindow::doFilter() {
  if (!RulesGridLayout || !FilterInputText)
    return false;
  DMFX::RulesTableView *rulesTableView = RulesGridLayout->getRulesTableView();
  if (!rulesTableView)
    return false;
  return rulesTableView->filterRules(FilterInputText->text());
}

void DMFX::RulesWindow::resetFilterItems() {
  if (!RulesGridLayout)
    return;
  DMFX::RulesTableView *rulesTableView = RulesGridLayout->getRulesTableView();
  if (rulesTableView)
    rulesTableView->resetRulesFilter();
}

void DMFX::RulesWindow::showWindow() {
  show();
  showMaximized();
  raise();
  setFocus();
}

bool DMFX::RulesWindow::validateWindow() const {
  return RulesGridLayout && RulesGridLayout->hasData();
}

DMFX::RulesTableView *DMFX::RulesWindow::getRulesTableViewForTesting() const {
  return RulesGridLayout ? RulesGridLayout->getRulesTableView() : nullptr;
}

DMFX::MatchedInputSectionsTableView *
DMFX::RulesWindow::getMatchedInputSectionsTableViewForTesting() const {
  return RulesGridLayout ? RulesGridLayout->getMatchedInputSectionsTableView()
                         : nullptr;
}

DMFX::RuleSymbolsTableView *
DMFX::RulesWindow::getRuleSymbolsTableViewForTesting() const {
  return RulesGridLayout ? RulesGridLayout->getRuleSymbolsTableView() : nullptr;
}

#include <dm/Layout/moc_RulesWindow.cpp>
