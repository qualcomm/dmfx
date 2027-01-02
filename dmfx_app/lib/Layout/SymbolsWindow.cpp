// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QToolBar>
#include <QWidget>
#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Config/DMFXContext.h>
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
#include <dm/Widgets/MapIcon.h>
#include <dm/Widgets/SymbolsTableView.h>
#include <dm/Widgets/TableColumnVisibility.h>

using namespace DMFX;

DMFX::SymbolsWindow::SymbolsWindow(const MapConfig *config,
                                   DMFX::DMFXInfo *DInfo,
                                   const DMFX::MapData *mapData,
                                   QWidget *parent)
    : SymbolsWindow(config, DInfo, mapData, parent, std::nullopt) {}

DMFX::SymbolsWindow::SymbolsWindow(const MapConfig *config,
                                   DMFX::DMFXInfo *DInfo,
                                   const DMFX::MapData *mapData,
                                   QWidget *parent,
                                   std::optional<uint64_t> outputSectionID)
    : QMainWindow(parent), Config(config), DMFXInfo(DInfo), MapData(mapData) {
  DMFXStatusBar::enable(this, Config);
  Options = std::make_unique<MapOptions>();
  SymbolsGridLayout = std::make_unique<DMFX::SymbolsGridLayout>(
      config, DInfo, Options.get(), mapData, outputSectionID);
  prepareWindow();
  configure();
}

DMFX::SymbolsWindow::~SymbolsWindow() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SymbolsWindow\n";
#endif
  delete SummaryWindow;
  delete OutputSectionWindow;
  delete InputSectionWindow;
  delete InputAnalysisWindow;
  delete SearchWindow;
}

void DMFX::SymbolsWindow::prepareWindow() {
  if (SymbolsWindowInit)
    return;
  SymbolsWindowInit = true;

  QWidget *symbolsWidget = SymbolsGridLayout->getSymbolsWidget();
  if (symbolsWidget)
    symbolsWidget->setWindowTitle("Symbols");
  setCentralWidget(symbolsWidget);
}

void DMFX::SymbolsWindow::configure() {
  updateWindowTitle();
  setWindowIcon(MapIcon(":/Icons/dmfx_icon.png"));
  buildToolBar();
}

void DMFX::SymbolsWindow::updateWindowTitle() {
  std::string buildName;
  if (MapData && Config)
    buildName = MapData->getBuildString(Config->getMapFileName());
  QString title = QString::fromStdString(buildName) + "  -  Symbols";
  if (!InputSectionTitleContext.isEmpty())
    title += QString(" [Input Section: %1]").arg(InputSectionTitleContext);
  setWindowTitle(title);
}

void DMFX::SymbolsWindow::buildToolBar() {
  if (Toolbar)
    return;

  Toolbar = new QToolBar("SymbolsToolBar", this);
  QAction *home = Toolbar->addAction(tr("&Home"));
  home->setObjectName("SymbolsHomeAction");
  connect(home, &QAction::triggered, this,
          &DMFX::SymbolsWindow::showSummaryView, Qt::UniqueConnection);

  QAction *outputSections = Toolbar->addAction(tr("&Output Sections"));
  outputSections->setObjectName("SymbolsOutputSectionsAction");
  connect(outputSections, &QAction::triggered, this,
          &DMFX::SymbolsWindow::showOutputSectionsView, Qt::UniqueConnection);
  QAction *inputSections = Toolbar->addAction(tr("&Input Sections"));
  inputSections->setObjectName("SymbolsInputSectionsAction");
  connect(inputSections, &QAction::triggered, this,
          &DMFX::SymbolsWindow::showInputSectionsView, Qt::UniqueConnection);

  QAction *inputAnalysis = Toolbar->addAction(tr("&Input Analysis"));
  inputAnalysis->setObjectName("SymbolsInputAnalysisAction");
  connect(inputAnalysis, &QAction::triggered, this,
          &DMFX::SymbolsWindow::showInputAnalysisView, Qt::UniqueConnection);

  addScratchPadToolbarAction(Toolbar, this);
  addTableColumnVisibilityMenu(Toolbar, centralWidget());

  auto *spacer = new QWidget(this);
  spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  Toolbar->addWidget(spacer);

  auto *searchInput = new QLineEdit(Toolbar);
  searchInput->setObjectName("SymbolsSearchInput");
  searchInput->setPlaceholderText(tr("Enter search text"));
  Toolbar->addWidget(searchInput);

  auto *regexCheckBox = new QCheckBox(tr("Wildcard"), Toolbar);
  regexCheckBox->setObjectName("SymbolsRegexCheckbox");
  Toolbar->addWidget(regexCheckBox);

  auto *searchButton = new QPushButton(tr("Search"), Toolbar);
  searchButton->setObjectName("SymbolsSearchButton");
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

  addViewHelpAction(Toolbar, this, ViewHelpKind::Symbols);
  addToolBar(Toolbar);
}

void DMFX::SymbolsWindow::showWindow() {
  show();
  showMaximized();
  raise();
  setFocus();
}

void DMFX::SymbolsWindow::showAllSymbols() {
  withViewLoadingOverlay(this, Config, tr("Loading Symbols view..."), [&]() {
    InputSectionTitleContext.clear();
    updateWindowTitle();
    if (DMFX::SymbolsTableView *symbolsTableView = getSymbolsTableView())
      symbolsTableView->prepareAllSymbols(DMFXContext::defaultContext());
    showWindow();
  });
}

bool DMFX::SymbolsWindow::hasWindow() const { return true; }

bool DMFX::SymbolsWindow::validateWindow() const {
  return SymbolsGridLayout && SymbolsGridLayout->hasData();
}

DMFX::SummaryWindow *DMFX::SymbolsWindow::showSummaryView() {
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

DMFX::OutputSectionWindow *DMFX::SymbolsWindow::showOutputSectionsView() {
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

DMFX::InputSectionWindow *DMFX::SymbolsWindow::showInputSectionsView() {
  if (InputSectionWindow) {
    InputSectionWindow->showWindow();
    return InputSectionWindow;
  }

  return withViewLoadingOverlay(
      this, Config, tr("Loading Input Sections view..."),
      [&]() -> DMFX::InputSectionWindow * {
        if (!InputSectionWindow) {
          InputSectionWindow =
              new DMFX::InputSectionWindow(Config, DMFXInfo, MapData, nullptr);
          connect(InputSectionWindow, &QObject::destroyed, this,
                  [this]() { InputSectionWindow = nullptr; });
          if (closeEmptyView(this, InputSectionWindow, tr("Input Sections")))
            return nullptr;
        }
        InputSectionWindow->showWindow();
        return InputSectionWindow;
      });
}

DMFX::InputAnalysisWindow *DMFX::SymbolsWindow::showInputAnalysisView() {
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
DMFX::SymbolsWindow::showSearchView(const QString &searchText, bool useRegex) {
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

bool DMFX::SymbolsWindow::showSymbolsForOutputSection(
    MapDataTypes::OutputSectionIDType outputSectionID) {
  return withViewLoadingOverlay(
      this, Config, tr("Loading Symbols view..."), [&]() {
        DMFX::SymbolsTableView *symbolsTableView = getSymbolsTableView();
        if (!symbolsTableView)
          return false;
        InputSectionTitleContext.clear();
        updateWindowTitle();
        const bool hasMatch =
            symbolsTableView->showSymbolsForOutputSection(outputSectionID);
        showWindow();
        return hasMatch;
      });
}

bool DMFX::SymbolsWindow::showSymbolsForInputSection(
    MapDataTypes::InputSectionIDType inputSectionID) {
  return withViewLoadingOverlay(
      this, Config, tr("Loading Symbols view..."), [&]() {
        DMFX::SymbolsTableView *symbolsTableView = getSymbolsTableView();
        if (!symbolsTableView)
          return false;
        InputSectionTitleContext.clear();
        if (MapData) {
          InputSectionTitleContext = QString::fromStdString(
              MapData->getInputSectionNameFromID(inputSectionID));
          if (InputSectionTitleContext.isEmpty())
            InputSectionTitleContext = QString::number(inputSectionID);
        }
        updateWindowTitle();
        const bool hasMatch =
            symbolsTableView->showSymbolsForInputSection(inputSectionID);
        showWindow();
        return hasMatch;
      });
}

DMFX::SymbolsTableView *DMFX::SymbolsWindow::getSymbolsTableView() const {
  return SymbolsGridLayout ? SymbolsGridLayout->getSymbolsTableView() : nullptr;
}

QString DMFX::SymbolsWindow::dumpSymbolsForTesting() const {
  if (!SymbolsGridLayout)
    return QString();
  return SymbolsGridLayout->dumpSymbolsForTesting();
}

DMFX::SummaryWindow *DMFX::SymbolsWindow::getSummaryWindowForTesting() const {
  return SummaryWindow;
}

DMFX::OutputSectionWindow *
DMFX::SymbolsWindow::getOutputSectionWindowForTesting() const {
  return OutputSectionWindow;
}

DMFX::InputSectionWindow *
DMFX::SymbolsWindow::getInputSectionWindowForTesting() const {
  return InputSectionWindow;
}

DMFX::InputAnalysisWindow *
DMFX::SymbolsWindow::getInputAnalysisWindowForTesting() const {
  return InputAnalysisWindow;
}

DMFX::SearchWindow *DMFX::SymbolsWindow::getSearchWindowForTesting() const {
  return SearchWindow;
}

#include <dm/Layout/moc_SymbolsWindow.cpp>
