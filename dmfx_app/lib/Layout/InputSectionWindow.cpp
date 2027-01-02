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
#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/EmptyViewNotice.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/ScratchPad.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Layout/ViewHelp.h>
#include <dm/Layout/ViewLoadingOverlay.h>
#include <dm/Widgets/InputSectionsTableControl.h>
#include <dm/Widgets/InputSectionsTableView.h>
#include <dm/Widgets/MapIcon.h>
#include <dm/Widgets/TableColumnVisibility.h>

using namespace DMFX;

DMFX::InputSectionWindow::InputSectionWindow(const MapConfig *config,
                                             DMFX::DMFXInfo *DInfo,
                                             const DMFX::MapData *mapData,
                                             QWidget *parent)
    : QMainWindow(parent), Config(config), DMFXInfo(DInfo), MapData(mapData) {
  DMFXStatusBar::enable(this, Config);
  Options = std::make_unique<MapOptions>();
  InputSectionGridLayout = std::make_unique<DMFX::InputSectionGridLayout>(
      config, DInfo, Options.get(), mapData);
  prepareWindow();
  configure();
}

DMFX::InputSectionWindow::~InputSectionWindow() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying InputSectionWindow\n";
#endif
  delete SummaryWindow;
  delete OutputSectionWindow;
  delete SymbolsWindow;
  delete InputAnalysisWindow;
  delete SearchWindow;
}

void DMFX::InputSectionWindow::prepareWindow() {
  if (InputSectionWindowInit)
    return;
  InputSectionWindowInit = true;

  QWidget *inputSectionWidget = InputSectionGridLayout->getInputSectionWidget();
  if (inputSectionWidget)
    inputSectionWidget->setWindowTitle("Input Sections");
  setCentralWidget(inputSectionWidget);

  DMFX::InputSectionsTableView *tableView = getInputSectionsTableView();
  if (!tableView)
    return;

  auto *control =
      dynamic_cast<InputSectionsTableControl *>(tableView->getControl());
  if (!control)
    return;

  connect(control, &InputSectionsTableControl::showInputSectionDetails, this,
          &DMFX::InputSectionWindow::openInputSectionSymbols,
          Qt::UniqueConnection);
}

void DMFX::InputSectionWindow::configure() {
  std::string buildName;
  if (MapData && Config)
    buildName = MapData->getBuildString(Config->getMapFileName());
  setWindowTitle(QString::fromStdString(buildName) + "  -  Input Sections");
  setWindowIcon(MapIcon(":/Icons/dmfx_icon.png"));
  buildToolBar();
}

void DMFX::InputSectionWindow::buildToolBar() {
  if (Toolbar)
    return;

  Toolbar = new QToolBar("InputSectionToolBar", this);
  QAction *home = Toolbar->addAction(tr("&Home"));
  home->setObjectName("InputSectionsHomeAction");
  connect(home, &QAction::triggered, this,
          &DMFX::InputSectionWindow::showSummaryView, Qt::UniqueConnection);

  QAction *outputSections = Toolbar->addAction(tr("&Output Sections"));
  outputSections->setObjectName("InputSectionsOutputSectionsAction");
  connect(outputSections, &QAction::triggered, this,
          &DMFX::InputSectionWindow::showOutputSectionsView,
          Qt::UniqueConnection);

  QAction *symbols = Toolbar->addAction(tr("&Symbols"));
  symbols->setObjectName("InputSectionsSymbolsAction");
  connect(symbols, &QAction::triggered, this,
          &DMFX::InputSectionWindow::showSymbolsView, Qt::UniqueConnection);

  QAction *inputAnalysis = Toolbar->addAction(tr("&Input Analysis"));
  inputAnalysis->setObjectName("InputSectionsInputAnalysisAction");
  connect(inputAnalysis, &QAction::triggered, this,
          &DMFX::InputSectionWindow::showInputAnalysisView,
          Qt::UniqueConnection);

  addScratchPadToolbarAction(Toolbar, this);
  addTableColumnVisibilityMenu(Toolbar, centralWidget());

  auto *spacer = new QWidget(this);
  spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  Toolbar->addWidget(spacer);

  auto *searchInput = new QLineEdit(Toolbar);
  searchInput->setObjectName("InputSectionsSearchInput");
  searchInput->setPlaceholderText(tr("Enter search text"));
  Toolbar->addWidget(searchInput);

  auto *regexCheckBox = new QCheckBox(tr("Wildcard"), Toolbar);
  regexCheckBox->setObjectName("InputSectionsRegexCheckbox");
  Toolbar->addWidget(regexCheckBox);

  auto *searchButton = new QPushButton(tr("Search"), Toolbar);
  searchButton->setObjectName("InputSectionsSearchButton");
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
  addViewHelpAction(Toolbar, this, ViewHelpKind::InputSections);
  addToolBar(Toolbar);
}

void DMFX::InputSectionWindow::showWindow() {
  show();
  showMaximized();
  raise();
  setFocus();
}

bool DMFX::InputSectionWindow::hasWindow() const { return true; }

bool DMFX::InputSectionWindow::validateWindow() const {
  return InputSectionGridLayout && InputSectionGridLayout->hasData();
}

bool DMFX::InputSectionWindow::showSummarySliceInputSections(
    const std::string &sectionTypeName) {
  DMFX::InputSectionsTableView *inputSectionsView = getInputSectionsTableView();
  if (!inputSectionsView)
    return false;

  inputSectionsView->resetFilterItems();
  inputSectionsView->clearSelection();
  return inputSectionsView->showInputSectionsByType(sectionTypeName);
}

DMFX::SummaryWindow *DMFX::InputSectionWindow::showSummaryView() {
  if (SummaryWindow) {
    SummaryWindow->show();
    SummaryWindow->showMaximized();
    SummaryWindow->raise();
    SummaryWindow->setFocus();
    return SummaryWindow;
  }

  return withViewLoadingOverlay(
      this, Config, tr("Loading Summary view..."),
      [&]() -> DMFX::SummaryWindow * {
        if (!SummaryWindow) {
          SummaryWindow =
              new DMFX::SummaryWindow(Config, DMFXInfo, MapData, {}, nullptr);
          connect(SummaryWindow, &QObject::destroyed, this,
                  [this]() { SummaryWindow = nullptr; });
        }
        SummaryWindow->show();
        SummaryWindow->showMaximized();
        SummaryWindow->raise();
        SummaryWindow->setFocus();
        return SummaryWindow;
      });
}

DMFX::OutputSectionWindow *DMFX::InputSectionWindow::showOutputSectionsView() {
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

DMFX::SymbolsWindow *DMFX::InputSectionWindow::showSymbolsView() {
  if (SymbolsWindow) {
    SymbolsWindow->showAllSymbols();
    return SymbolsWindow;
  }

  return withViewLoadingOverlay(
      this, Config, tr("Loading Symbols view..."),
      [&]() -> DMFX::SymbolsWindow * {
        if (!SymbolsWindow) {
          SymbolsWindow =
              new DMFX::SymbolsWindow(Config, DMFXInfo, MapData, nullptr);
          connect(SymbolsWindow, &QObject::destroyed, this,
                  [this]() { SymbolsWindow = nullptr; });
          if (closeEmptyView(this, SymbolsWindow, tr("Symbols")))
            return nullptr;
        }
        SymbolsWindow->showAllSymbols();
        return SymbolsWindow;
      });
}

DMFX::InputAnalysisWindow *DMFX::InputSectionWindow::showInputAnalysisView() {
  if (InputAnalysisWindow) {
    InputAnalysisWindow->showWindow();
    return InputAnalysisWindow;
  }

  return withViewLoadingOverlay(
      this, Config, tr("Loading Input Analysis view..."),
      [&]() -> DMFX::InputAnalysisWindow * {
        if (!InputAnalysisWindow) {
          InputAnalysisWindow =
              new DMFX::InputAnalysisWindow(Config, DMFXInfo, MapData, nullptr);
          connect(InputAnalysisWindow, &QObject::destroyed, this,
                  [this]() { InputAnalysisWindow = nullptr; });
          if (closeEmptyView(this, InputAnalysisWindow, tr("Input Analysis")))
            return nullptr;
        }
        InputAnalysisWindow->showWindow();
        return InputAnalysisWindow;
      });
}

DMFX::SearchWindow *
DMFX::InputSectionWindow::showSearchView(const QString &searchText,
                                         bool useRegex) {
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

DMFX::InputSectionsTableView *
DMFX::InputSectionWindow::getInputSectionsTableView() const {
  return InputSectionGridLayout
             ? InputSectionGridLayout->getInputSectionsTableView()
             : nullptr;
}

DMFX::SummaryWindow *
DMFX::InputSectionWindow::getSummaryWindowForTesting() const {
  return SummaryWindow;
}

DMFX::OutputSectionWindow *
DMFX::InputSectionWindow::getOutputSectionWindowForTesting() const {
  return OutputSectionWindow;
}

DMFX::SymbolsWindow *
DMFX::InputSectionWindow::getSymbolsWindowForTesting() const {
  return SymbolsWindow;
}

DMFX::InputAnalysisWindow *
DMFX::InputSectionWindow::getInputAnalysisWindowForTesting() const {
  return InputAnalysisWindow;
}

DMFX::SearchWindow *
DMFX::InputSectionWindow::getSearchWindowForTesting() const {
  return SearchWindow;
}

void DMFX::InputSectionWindow::openInputSectionSymbols(
    uint64_t inputSectionID) {
  if (!SymbolsWindow) {
    SymbolsWindow = withViewLoadingOverlay(
        this, Config, tr("Loading Symbols view..."),
        [&]() -> DMFX::SymbolsWindow * {
          auto *symbolsWindow =
              new DMFX::SymbolsWindow(Config, DMFXInfo, MapData, nullptr);
          connect(symbolsWindow, &QObject::destroyed, this,
                  [this]() { SymbolsWindow = nullptr; });
          if (closeEmptyView(this, symbolsWindow, tr("Symbols")))
            return nullptr;
          return symbolsWindow;
        });
  }

  DMFX::SymbolsWindow *symbolsWindow = SymbolsWindow;
  if (!symbolsWindow)
    return;
  symbolsWindow->showSymbolsForInputSection(
      static_cast<MapDataTypes::InputSectionIDType>(inputSectionID));
}

#include <dm/Layout/moc_InputSectionWindow.cpp>
