//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QToolBar>
#include <QWidget>
#include <dm/Layout/LinkerScriptFileGridLayout.h>
#include <dm/Layout/LinkerScriptFileWindow.h>
#include <dm/Layout/ScratchPad.h>
#include <dm/Layout/ViewHelp.h>
#include <dm/Widgets/MapIcon.h>

using namespace DMFX;

DMFX::LinkerScriptFileWindow::LinkerScriptFileWindow(
    const MapConfig *config, DMFX::DMFXInfo *DInfo,
    const DMFX::MapData *mapData, QWidget *parent)
    : DMFXWindow(parent, config, DInfo, mapData),
      GridLayout(std::make_unique<LinkerScriptFileGridLayout>(config, DInfo,
                                                              mapData)) {
  prepareWindow();
  configure();
}

DMFX::LinkerScriptFileWindow::~LinkerScriptFileWindow() = default;

void DMFX::LinkerScriptFileWindow::prepareWindow() {
  if (WindowInitialized)
    return;
  WindowInitialized = true;
  setCentralWidget(GridLayout->getLinkerScriptFileWidget());
}

void DMFX::LinkerScriptFileWindow::showWindow() {
  show();
  showMaximized();
  raise();
  setFocus();
}

bool DMFX::LinkerScriptFileWindow::hasWindow() { return true; }

bool DMFX::LinkerScriptFileWindow::validateWindow() {
  return GridLayout && GridLayout->hasData();
}

QString DMFX::LinkerScriptFileWindow::dumpTreeForTesting() const {
  return GridLayout ? GridLayout->dumpTreeForTesting() : QString();
}

bool DMFX::LinkerScriptFileWindow::clickTreePathForTesting(
    const QString &path) {
  return GridLayout && GridLayout->clickTreePathForTesting(path);
}

QString DMFX::LinkerScriptFileWindow::displayedContentsForTesting() const {
  return GridLayout ? GridLayout->displayedContentsForTesting() : QString();
}

bool DMFX::LinkerScriptFileWindow::contentsViewIsReadOnlyForTesting() const {
  return GridLayout && GridLayout->contentsViewIsReadOnlyForTesting();
}

void DMFX::LinkerScriptFileWindow::configure() {
  const QString buildImageName =
      QString::fromStdString(MapData->getBuildString(Config->getMapFileName()));
  setWindowTitle(buildImageName + "  -  Linker Script File");
  setWindowIcon(MapIcon(":/Icons/dmfx_icon.png"));

  if (Toolbar)
    return;

  Toolbar = new QToolBar("LinkerScriptFileToolBar", this);
  Toolbar->setObjectName("LinkerScriptFileToolBar");
  addScratchPadToolbarAction(Toolbar, this);

  auto *spacer = new QWidget(this);
  spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  Toolbar->addWidget(spacer);

  SearchInput = new QLineEdit(Toolbar);
  SearchInput->setObjectName("LinkerScriptSearchInput");
  SearchInput->setPlaceholderText(tr("Enter search text"));
  Toolbar->addWidget(SearchInput);

  RegexCheckbox = new QCheckBox(tr("Wildcard"), Toolbar);
  RegexCheckbox->setObjectName("LinkerScriptRegexCheckbox");
  Toolbar->addWidget(RegexCheckbox);

  SearchButton = new QPushButton(tr("Search"), Toolbar);
  SearchButton->setObjectName("LinkerScriptSearchButton");
  Toolbar->addWidget(SearchButton);

  ResetButton = new QPushButton(tr("Reset"), Toolbar);
  ResetButton->setObjectName("LinkerScriptResetButton");
  Toolbar->addWidget(ResetButton);

  connect(SearchButton, &QPushButton::clicked, this,
          &DMFX::LinkerScriptFileWindow::searchContents);
  connect(ResetButton, &QPushButton::clicked, this,
          &DMFX::LinkerScriptFileWindow::resetSearchHighlights);
  connect(SearchInput, &QLineEdit::returnPressed, this,
          &DMFX::LinkerScriptFileWindow::searchContents);

  addViewHelpAction(Toolbar, this, ViewHelpKind::LinkerScripts);
  addToolBar(Toolbar);
}

void DMFX::LinkerScriptFileWindow::searchContents() {
  if (!GridLayout || !SearchInput || !RegexCheckbox)
    return;
  GridLayout->highlightMatches(SearchInput->text(), RegexCheckbox->isChecked());
}

void DMFX::LinkerScriptFileWindow::resetSearchHighlights() {
  if (GridLayout)
    GridLayout->clearContentHighlights();
}

#include <dm/Layout/moc_LinkerScriptFileWindow.cpp>
