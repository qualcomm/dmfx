//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QString>
#include <QToolBar>
#include <QWidget>
#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/EmptyViewNotice.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/ScratchPad.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Layout/ViewHelp.h>
#include <dm/Layout/ViewLoadingOverlay.h>
#include <dm/Widgets/MapIcon.h>
#include <dm/Widgets/SegmentsTableControl.h>
#include <dm/Widgets/SegmentsTableView.h>
#include <dm/Widgets/TableColumnVisibility.h>
#include <iostream>

using namespace DMFX;

DMFX::SegmentsWindow::SegmentsWindow(const MapConfig *config,
                                     DMFX::DMFXInfo *DInfo,
                                     const DMFX::MapData *mapData,
                                     QWidget *parent)
    : QMainWindow(parent), Config(config), DMFXInfo(DInfo), MapData(mapData) {
  DMFXStatusBar::enable(this, Config);
  Options = std::make_unique<MapOptions>();
  SegmentsGridLayout = std::make_unique<DMFX::SegmentsGridLayout>(
      config, DInfo, Options.get(), mapData);
  prepareWindow();
  configure();
}

DMFX::SegmentsWindow::~SegmentsWindow() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SegmentsWindow\n";
#endif
  delete OutputSectionWindow;
  delete SearchWindow;
}

void DMFX::SegmentsWindow::prepareWindow() {
  if (SegmentsWindowInit)
    return;
  SegmentsWindowInit = true;

  QWidget *segmentsWidget = SegmentsGridLayout->getSegmentsWidget();
  if (segmentsWidget)
    segmentsWidget->setWindowTitle("Segments");
  setCentralWidget(segmentsWidget);

  DMFX::SegmentsTableView *segmentsTableView = getSegmentsTableView();
  if (!segmentsTableView)
    return;

  auto *segmentsControl =
      dynamic_cast<SegmentsTableControl *>(segmentsTableView->getControl());
  if (!segmentsControl)
    return;

  connect(segmentsControl, &SegmentsTableControl::showSegmentDetails, this,
          &DMFX::SegmentsWindow::openSegmentOutputSections,
          Qt::UniqueConnection);
}

void DMFX::SegmentsWindow::configure() {
  std::string buildName;
  if (MapData && Config)
    buildName = MapData->getBuildString(Config->getMapFileName());
  setWindowTitle(QString::fromStdString(buildName) + "  -  Segments");
  setWindowIcon(MapIcon(":/Icons/dmfx_icon.png"));

  if (Toolbar)
    return;

  Toolbar = new QToolBar("SegmentsToolBar", this);
  Toolbar->setObjectName("SegmentsToolBar");
  addScratchPadToolbarAction(Toolbar, this);
  addTableColumnVisibilityMenu(Toolbar, centralWidget());

  auto *spacer = new QWidget(this);
  spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  Toolbar->addWidget(spacer);

  auto *searchInput = new QLineEdit(Toolbar);
  searchInput->setObjectName("SegmentsSearchInput");
  searchInput->setPlaceholderText(tr("Enter search text"));
  Toolbar->addWidget(searchInput);

  auto *regexCheckBox = new QCheckBox(tr("Wildcard"), Toolbar);
  regexCheckBox->setObjectName("SegmentsRegexCheckbox");
  Toolbar->addWidget(regexCheckBox);

  auto *searchButton = new QPushButton(tr("Search"), Toolbar);
  searchButton->setObjectName("SegmentsSearchButton");
  Toolbar->addWidget(searchButton);

  auto launchSearch = [this, searchInput, regexCheckBox]() {
    if (!searchInput || !regexCheckBox)
      return;
    const QString searchText = searchInput->text().trimmed();
    if (searchText.isEmpty())
      return;
    showSearchView(searchText, regexCheckBox->isChecked());
  };
  connect(searchButton, &QPushButton::clicked, this, launchSearch);
  connect(searchInput, &QLineEdit::returnPressed, this, launchSearch);

  addViewHelpAction(Toolbar, this, ViewHelpKind::Segments);
  addToolBar(Toolbar);
}

void DMFX::SegmentsWindow::showWindow() {
  show();
  showMaximized();
  raise();
  setFocus();
}

bool DMFX::SegmentsWindow::hasWindow() const { return true; }

bool DMFX::SegmentsWindow::validateWindow() const {
  return SegmentsGridLayout && SegmentsGridLayout->hasData();
}

DMFX::OutputSectionWindow *DMFX::SegmentsWindow::showOutputSectionsView() {
  if (OutputSectionWindow) {
    OutputSectionWindow->showWindow();
    return OutputSectionWindow;
  }

  return withViewLoadingOverlay(
      this, Config, tr("Loading Output Sections view..."),
      [&]() -> DMFX::OutputSectionWindow * {
        if (!OutputSectionWindow) {
          OutputSectionWindow =
              new DMFX::OutputSectionWindow(Config, DMFXInfo, MapData, nullptr);
          connect(OutputSectionWindow, &QObject::destroyed, this,
                  [this]() { OutputSectionWindow = nullptr; });
          if (closeEmptyView(this, OutputSectionWindow, tr("Output Sections")))
            return nullptr;
        }
        OutputSectionWindow->showWindow();
        return OutputSectionWindow;
      });
}

DMFX::SearchWindow *
DMFX::SegmentsWindow::showSearchView(const QString &searchText, bool useRegex) {
  return withViewLoadingOverlay(
      this, Config, tr("Loading Search view..."),
      [&]() -> DMFX::SearchWindow * {
        if (!SearchWindow) {
          SearchWindow =
              new DMFX::SearchWindow(Config, DMFXInfo, MapData, nullptr);
          connect(SearchWindow, &QObject::destroyed, this,
                  [this]() { SearchWindow = nullptr; });
        }
        SearchWindow->applySearch(searchText, useRegex);
        SearchWindow->showWindow();
        return SearchWindow;
      });
}

DMFX::SegmentsTableView *DMFX::SegmentsWindow::getSegmentsTableView() const {
  return SegmentsGridLayout ? SegmentsGridLayout->getSegmentsTableView()
                            : nullptr;
}

DMFX::OutputSectionWindow *
DMFX::SegmentsWindow::getOutputSectionWindowForTesting() const {
  return OutputSectionWindow;
}

DMFX::SearchWindow *DMFX::SegmentsWindow::getSearchWindowForTesting() const {
  return SearchWindow;
}

void DMFX::SegmentsWindow::openSegmentOutputSections(uint64_t segmentID) {
  const auto typedSegmentID =
      static_cast<MapDataTypes::SegmentIDType>(segmentID);
  const auto *segment =
      MapData ? MapData->getSegmentFromID(typedSegmentID) : nullptr;
  const bool hasMapping = segment && !segment->output_section_id.empty();

  auto *segmentsStatusBar = qobject_cast<DMFXStatusBar *>(statusBar());
  if (!hasMapping) {
    if (segmentsStatusBar)
      segmentsStatusBar->setStatusMessage(tr("Section Mapping Not Available"),
                                          DMFX::StatusMessageSeverity::Warning);
    return;
  }

  if (segmentsStatusBar)
    segmentsStatusBar->clearStatusMessage();

  DMFX::OutputSectionWindow *outputSectionWindow = showOutputSectionsView();
  if (!outputSectionWindow)
    return;
  outputSectionWindow->showOutputSectionsForSegment(typedSegmentID);
}

#include <dm/Layout/moc_SegmentsWindow.cpp>
