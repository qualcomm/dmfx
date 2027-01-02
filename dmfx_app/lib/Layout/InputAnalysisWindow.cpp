// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QToolBar>
#include <QWidget>
#include <dm/Core/MapData.h>
#include <dm/Layout/EmptyViewNotice.h>
#include <dm/Layout/InputAnalysisGridLayout.h>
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
#include <dm/Widgets/MapLabel.h>
#include <dm/Widgets/TableColumnVisibility.h>

using namespace DMFX;

DMFX::InputAnalysisWindow::InputAnalysisWindow(const MapConfig *config,
                                               DMFX::DMFXInfo *DInfo,
                                               const DMFX::MapData *mapData,
                                               QWidget *parent)
    : DMFXWindow(parent, config, DInfo, mapData) {
  Options = std::make_unique<MapOptions>();
  InputAnalysisGridLayout = std::make_unique<DMFX::InputAnalysisGridLayout>(
      config, DInfo, Options.get(), mapData);
  prepareWindow();
  configure();
}

DMFX::InputAnalysisWindow::~InputAnalysisWindow() {
  delete SummaryWindow;
  delete OutputSectionWindow;
  delete InputSectionWindow;
  delete SymbolsWindow;
  delete SearchWindow;
  delete FilterLabel;
  delete ResetFilter;
  delete UpdateView;
  delete FilterInputText;
}

void DMFX::InputAnalysisWindow::configure() {
  const QString buildImageName =
      QString::fromStdString(MapData->getBuildString(Config->getMapFileName()));
  setWindowTitle(buildImageName + "  -  Input Analysis");
  setWindowIcon(MapIcon(":/Icons/dmfx_icon.png"));
  buildToolBar();
}

void DMFX::InputAnalysisWindow::prepareWindow() {
  if (InputAnalysisWindowInit)
    return;
  InputAnalysisWindowInit = true;

  InputAnalysisWidget = InputAnalysisGridLayout->getInputAnalysisWidget();
  if (InputAnalysisWidget)
    InputAnalysisWidget->setWindowTitle("Input Analysis");

  FilterLabel = new MapLabel(this);
  FilterLabel->setText("Filter Input Analysis: ");
  FilterLabel->setObjectName("FilterInputAnalysisLabel");

  FilterInputText = new QLineEdit();
  FilterInputText->setPlaceholderText("Filter Pattern (case insensitive)");

  ResetFilter = new QPushButton();
  ResetFilter->setText("Reset");

  UpdateView = new QPushButton();
  UpdateView->setText("Update View");

  FilterBox = new QHBoxLayout();
  FilterBox->addWidget(FilterLabel);
  FilterBox->addWidget(FilterInputText);
  FilterBox->addWidget(ResetFilter);
  FilterBox->addWidget(UpdateView);
  InputAnalysisGridLayout->addLayout(FilterBox, 0, 0, 1, 2);

  connect(FilterInputText, SIGNAL(textChanged(const QString &)), this,
          SLOT(doFilter()), Qt::UniqueConnection);
  connect(ResetFilter, SIGNAL(released()), this, SLOT(resetFilterItems()),
          Qt::UniqueConnection);
  connect(ResetFilter, SIGNAL(released()), FilterInputText, SLOT(clear()),
          Qt::UniqueConnection);
  connect(UpdateView, SIGNAL(released()), this,
          SLOT(updateViewForSelectedInputs()), Qt::UniqueConnection);

  setCentralWidget(InputAnalysisWidget);
}

void DMFX::InputAnalysisWindow::buildToolBar() {
  if (Toolbar)
    return;

  Toolbar = new QToolBar("InputAnalysisToolBar", this);
  QAction *home = Toolbar->addAction(tr("&Home"));
  home->setObjectName("InputAnalysisHomeAction");
  connect(home, &QAction::triggered, this,
          &DMFX::InputAnalysisWindow::showSummaryView, Qt::UniqueConnection);

  QAction *outputSections = Toolbar->addAction(tr("&Output Sections"));
  outputSections->setObjectName("InputAnalysisOutputSectionsAction");
  connect(outputSections, &QAction::triggered, this,
          &DMFX::InputAnalysisWindow::showOutputSectionsView,
          Qt::UniqueConnection);
  QAction *inputSections = Toolbar->addAction(tr("&Input Sections"));
  inputSections->setObjectName("InputAnalysisInputSectionsAction");
  connect(inputSections, &QAction::triggered, this,
          &DMFX::InputAnalysisWindow::showInputSectionsView,
          Qt::UniqueConnection);

  QAction *symbols = Toolbar->addAction(tr("&Symbols"));
  symbols->setObjectName("InputAnalysisSymbolsAction");
  connect(symbols, &QAction::triggered, this,
          &DMFX::InputAnalysisWindow::showSymbolsView, Qt::UniqueConnection);

  addScratchPadToolbarAction(Toolbar, this);
  addTableColumnVisibilityMenu(Toolbar, centralWidget());

  auto *spacer = new QWidget(this);
  spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  Toolbar->addWidget(spacer);

  auto *searchInput = new QLineEdit(Toolbar);
  searchInput->setObjectName("InputAnalysisSearchInput");
  searchInput->setPlaceholderText(tr("Enter search text"));
  Toolbar->addWidget(searchInput);

  auto *regexCheckBox = new QCheckBox(tr("Wildcard"), Toolbar);
  regexCheckBox->setObjectName("InputAnalysisRegexCheckbox");
  Toolbar->addWidget(regexCheckBox);

  auto *searchButton = new QPushButton(tr("Search"), Toolbar);
  searchButton->setObjectName("InputAnalysisSearchButton");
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

  addViewHelpAction(Toolbar, this, ViewHelpKind::InputAnalysis);
  addToolBar(Toolbar);
}

void DMFX::InputAnalysisWindow::showWindow() {
  const bool needsInitialLoad = !InputAnalysisWindowInit;
  if (needsInitialLoad) {
    withViewLoadingOverlay(this, Config, tr("Loading Input Analysis view..."),
                           [&]() {
                             show();
                             showMaximized();
                             raise();
                             setFocus();
                           });
    return;
  }

  show();
  showMaximized();
  raise();
  setFocus();
}

bool DMFX::InputAnalysisWindow::hasWindow() { return true; }

bool DMFX::InputAnalysisWindow::validateWindow() {
  return InputAnalysisGridLayout && InputAnalysisGridLayout->hasData();
}

QString DMFX::InputAnalysisWindow::dumpInputTreeForTesting() const {
  if (!InputAnalysisGridLayout)
    return QString();
  return InputAnalysisGridLayout->dumpInputTreeForTesting();
}

bool DMFX::InputAnalysisWindow::clickInputTreePathForTesting(
    const QString &path) {
  if (!InputAnalysisGridLayout)
    return false;
  return InputAnalysisGridLayout->clickInputTreePathForTesting(path);
}

bool DMFX::InputAnalysisWindow::selectInputTreePathsForTesting(
    const QStringList &paths) {
  if (!InputAnalysisGridLayout)
    return false;
  return InputAnalysisGridLayout->selectInputTreePathsForTesting(paths);
}

QString DMFX::InputAnalysisWindow::dumpSelectedInputIDsForTesting() const {
  if (!InputAnalysisGridLayout)
    return QString();
  return InputAnalysisGridLayout->dumpSelectedInputIDsForTesting();
}

DMFX::SummaryWindow *DMFX::InputAnalysisWindow::showSummaryView() {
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

DMFX::OutputSectionWindow *DMFX::InputAnalysisWindow::showOutputSectionsView() {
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

DMFX::InputSectionWindow *DMFX::InputAnalysisWindow::showInputSectionsView() {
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

DMFX::SymbolsWindow *DMFX::InputAnalysisWindow::showSymbolsView() {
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

DMFX::SearchWindow *
DMFX::InputAnalysisWindow::showSearchView(const QString &searchText,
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

DMFX::SummaryWindow *
DMFX::InputAnalysisWindow::getSummaryWindowForTesting() const {
  return SummaryWindow;
}

DMFX::OutputSectionWindow *
DMFX::InputAnalysisWindow::getOutputSectionWindowForTesting() const {
  return OutputSectionWindow;
}

DMFX::InputSectionWindow *
DMFX::InputAnalysisWindow::getInputSectionWindowForTesting() const {
  return InputSectionWindow;
}

DMFX::SymbolsWindow *
DMFX::InputAnalysisWindow::getSymbolsWindowForTesting() const {
  return SymbolsWindow;
}

DMFX::SearchWindow *
DMFX::InputAnalysisWindow::getSearchWindowForTesting() const {
  return SearchWindow;
}

bool DMFX::InputAnalysisWindow::doFilter() {
  if (!InputAnalysisGridLayout || !FilterInputText)
    return false;
  return InputAnalysisGridLayout->filterItems(FilterInputText->text());
}

void DMFX::InputAnalysisWindow::resetFilterItems() {
  if (InputAnalysisGridLayout)
    InputAnalysisGridLayout->resetFilterItems();
}

void DMFX::InputAnalysisWindow::updateViewForSelectedInputs() {
  if (InputAnalysisGridLayout)
    InputAnalysisGridLayout->updateViewForSelectedInputs();
}

#include <dm/Layout/moc_InputAnalysisWindow.cpp>
