//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QGraphicsLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QtWidgets/QApplication>
#include <dm/Charts/OutputSectionToolBar.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/ConfigGUIWindow.h>
#include <dm/Layout/EmptyViewNotice.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/OutputSectionHelp.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Layout/ViewHelp.h>
#include <dm/Layout/ViewLoadingOverlay.h>
#include <dm/Support/MsgHandler.h>
#include <dm/Widgets/MapIcon.h>
#include <dm/Widgets/MapLabel.h>
#include <dm/Widgets/OutputSectionTableControl.h>
#include <dm/Widgets/OutputSectionTableView.h>
#include <dm/Widgets/OutputSectionWidget.h>
#include <dm/Widgets/PaddingTableView.h>
#include <dm/Widgets/TableViewConfigGUIWidget.h>
#include <memory>

using namespace DMFX;

DMFX::OutputSectionWindow::OutputSectionWindow(const MapConfig *config,
                                               DMFX::DMFXInfo *DInfo,
                                               const DMFX::MapData *mapData,
                                               QWidget *parent)
    : DMFXWindow(parent, config, DInfo, mapData) {
  options = std::make_unique<MapOptions>();
  outputSectionGridLayout = std::make_unique<OutputSectionGridLayout>(
      config, DInfo, options.get(), mapData);
  tools = new OutputSectionToolBar(
      outputSectionGridLayout->getOutputSectionWidget(), this);
  tools->prepareToolbar();
  addToolBar(tools);
  prepareWindow();
  configure(config, DInfo, mapData);
}

bool DMFX::OutputSectionWindow::hasPaddingTableView() const {
  return outputSectionGridLayout->hasPaddingTableView();
}

DMFX::SummaryWindow *DMFX::OutputSectionWindow::showSummaryView() {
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

DMFX::SymbolsWindow *DMFX::OutputSectionWindow::showSymbolsView() {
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

DMFX::InputAnalysisWindow *DMFX::OutputSectionWindow::showInputAnalysisView() {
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

DMFX::InputSectionWindow *DMFX::OutputSectionWindow::showInputSectionsView() {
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

DMFX::SearchWindow *
DMFX::OutputSectionWindow::showSearchView(const QString &searchText,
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

bool DMFX::OutputSectionWindow::showSummarySliceOutputSections(
    const std::string &sectionTypeName) {
  if (!outputSectionGridLayout ||
      !outputSectionGridLayout->hasOutputSectionView())
    return false;

  if (FilterInputText)
    FilterInputText->clear();
  OutputSectionTableView *outputSectionView =
      outputSectionGridLayout->getOutputSectionView();
  outputSectionView->resetFilterItems();
  outputSectionView->clearSelection();
  return outputSectionView->showOutputSectionsByType(sectionTypeName);
}

bool DMFX::OutputSectionWindow::showOutputSectionsForSegment(
    MapDataTypes::SegmentIDType segmentID) {
  if (!outputSectionGridLayout ||
      !outputSectionGridLayout->hasOutputSectionView())
    return false;

  if (FilterInputText)
    FilterInputText->clear();
  OutputSectionTableView *outputSectionView =
      outputSectionGridLayout->getOutputSectionView();
  outputSectionView->resetFilterItems();
  outputSectionView->clearSelection();
  return outputSectionView->showOutputSectionsForSegment(segmentID);
}

DMFX::SummaryWindow *
DMFX::OutputSectionWindow::getSummaryWindowForTesting() const {
  return SummaryWindow;
}

DMFX::SymbolsWindow *
DMFX::OutputSectionWindow::getSymbolsWindowForTesting() const {
  return SymbolsWindow;
}

DMFX::InputAnalysisWindow *
DMFX::OutputSectionWindow::getInputAnalysisWindowForTesting() const {
  return InputAnalysisWindow;
}

DMFX::InputSectionWindow *
DMFX::OutputSectionWindow::getInputSectionWindowForTesting() const {
  return InputSectionWindow;
}

DMFX::SearchWindow *
DMFX::OutputSectionWindow::getSearchWindowForTesting() const {
  return SearchWindow;
}

void DMFX::OutputSectionWindow::configure(const MapConfig *config,
                                          DMFX::DMFXInfo *DInfo,
                                          const DMFX::MapData *mapData) {
  QString buildImageName =
      QString::fromStdString(mapData->getBuildString(config->getMapFileName()));
  QString title = QString::fromStdString("Output Sections");
  setWindowTitle(buildImageName + "  -  " + title);
  setWindowIcon(MapIcon(":/Icons/dmfx_icon.png"));
}

DMFX::OutputSectionWindow::~OutputSectionWindow() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying OutputSectionWindow"
            << "\n";
#endif
  delete FilterLabel;
  delete ResetFilter;
  delete FilterInputText;
  delete TableViewConfigGUIWidget;
  delete ConfigGUIWindow;
  delete Help;
  delete SummaryWindow;
  delete SymbolsWindow;
  delete InputAnalysisWindow;
  delete InputSectionWindow;
  delete SearchWindow;
}

void DMFX::OutputSectionWindow::showHelp() {
  if (!Help)
    Help = new OutputSectionHelp();
  showViewHelpDialog(this, tr("Output Sections"),
                     QString::fromStdString(Help->getHelpText()));
}

void DMFX::OutputSectionWindow::showPaddingTableView() {
  if (!outputSectionGridLayout->hasPaddingTableView())
    return;
  if (outputSectionGridLayout->getPaddingTableView()->isVisible())
    outputSectionGridLayout->getPaddingTableView()->hide();
  else {
    if (!outputSectionGridLayout->getPaddingTableView()->isViewPrepared())
      outputSectionGridLayout->getPaddingTableView()->prepareView(
          DMFXContext::defaultContext());
    outputSectionGridLayout->getPaddingTableView()->show();
  }
}

void DMFX::OutputSectionWindow::prepareWindow() {
  if (OutputSectionWindowInit) {
    if (outputSectionGridLayout->hasOutputSectionView())
      outputSectionGridLayout->getOutputSectionView()->refreshData();
    return;
  }
  OutputSectionWindowInit = true;
  outputSectionWidget = outputSectionGridLayout->getOutputSectionWidget();
  if (outputSectionWidget)
    outputSectionWidget->setWindowTitle("Output Sections");

  FilterLabel = new MapLabel(this);
  FilterLabel->setText("Filter Sections: ");
  FilterLabel->setObjectName("FilterSectionsLabel");
  FilterInputText = new QLineEdit();
  FilterInputText->setPlaceholderText(
      "Section Filter Pattern (case sensitive)");

  ResetFilter = new QPushButton();
  ResetFilter->setText("Reset");

  FilterBox = new QHBoxLayout();
  FilterBox->addWidget(FilterLabel);
  FilterBox->addWidget(FilterInputText);
  FilterBox->addWidget(ResetFilter);

  if (tools && outputSectionWidget) {
    for (MapTableView *tableView :
         outputSectionWidget->findChildren<MapTableView *>())
      tools->connectTableView(tableView);
  }

  if (outputSectionGridLayout->hasOutputSectionView())
    outputSectionGridLayout->addWidget(
        outputSectionGridLayout->getOutputSectionView(), 1, 0);
  if (outputSectionGridLayout->hasPaddingTableView()) {
    outputSectionGridLayout->addWidget(
        outputSectionGridLayout->getPaddingTableView(), 2, 0);
    outputSectionGridLayout->getPaddingTableView()->hide();
  }

  if (outputSectionGridLayout->hasOutputSectionView()) {
    auto *outputSectionControl = dynamic_cast<OutputSectionTableControl *>(
        outputSectionGridLayout->getOutputSectionView()->getControl());
    if (outputSectionControl) {
      connect(outputSectionControl,
              &OutputSectionTableControl::showOutputSectionDetails, this,
              &DMFX::OutputSectionWindow::openOutputSectionSymbols,
              Qt::UniqueConnection);
    }
  }

  if (outputSectionGridLayout->hasOutputSectionView() &&
      outputSectionGridLayout->hasPaddingTableView()) {
    connect(outputSectionGridLayout->getOutputSectionView(),
            &OutputSectionTableView::itemSelectionChanged,
            outputSectionGridLayout->getOutputSectionView(),
            &OutputSectionTableView::processSelectedItems,
            Qt::UniqueConnection);
    connect(outputSectionGridLayout->getOutputSectionView(),
            &OutputSectionTableView::getSelectedOutputSectionTableIDs,
            outputSectionGridLayout->getPaddingTableView(),
            &DMFX::PaddingTableView::showPaddingsFromOutputSectionIDs,
            Qt::UniqueConnection);
    connect(outputSectionGridLayout->getOutputSectionView(),
            &OutputSectionTableView::setClearSelectionVisibility, tools,
            &MapToolBar::setClearSelectionVisibility, Qt::UniqueConnection);
  }

  if (FilterBox)
    outputSectionGridLayout->addLayout(FilterBox, 0, 0, 1, 2);

  connect(FilterInputText, &QLineEdit::textChanged, this,
          &DMFX::OutputSectionWindow::doFilter, Qt::UniqueConnection);
  connect(ResetFilter, &QPushButton::released, this,
          &DMFX::OutputSectionWindow::resetFilterItems, Qt::UniqueConnection);
  connect(ResetFilter, &QPushButton::released, FilterInputText,
          &QLineEdit::clear, Qt::UniqueConnection);

  outputSectionGridLayout->setContentsMargins(0, 0, 0, 0);
  setCentralWidget(outputSectionWidget);
}

void DMFX::OutputSectionWindow::openOutputSectionSymbols(
    const uint64_t sectionID) {
  if (!SymbolsWindow) {
    SymbolsWindow = withViewLoadingOverlay(
        this, Config, tr("Loading Symbols view..."),
        [&]() -> DMFX::SymbolsWindow * {
          auto *symbolsWindow = new DMFX::SymbolsWindow(
              Config, DMFXInfo, MapData, nullptr, sectionID);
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
  symbolsWindow->showSymbolsForOutputSection(
      static_cast<MapDataTypes::OutputSectionIDType>(sectionID));
}

void DMFX::OutputSectionWindow::clearSelection() {
  outputSectionGridLayout->getOutputSectionView()->clearSelection();
}

bool DMFX::OutputSectionWindow::doFilter() {
  DMFX::MapData::FilterDesc filter;
  filter.name = FilterInputText->text().toStdString();
  filter.strategy = DMFX::MapData::FilterStrategy::Wildcard;
  return outputSectionGridLayout->getOutputSectionView()->filterItems(filter);
}

void DMFX::OutputSectionWindow::resetFilterItems() {
  outputSectionGridLayout->getOutputSectionView()->resetFilterItems();
  outputSectionGridLayout->getOutputSectionView()->clearHighlight();
  clearSelection();
}

bool DMFX::OutputSectionWindow::showCheckBoxes() {
  if (!outputSectionGridLayout->getOutputSectionView()
           ->addCheckBoxToTableRows())
    ASSERT(0, "Unable to add check boxes\n");
  return true;
}

bool DMFX::OutputSectionWindow::showUpdatedView() {
  if (!outputSectionGridLayout->getOutputSectionView()->restoreTableRows())
    ASSERT(0, "Unable to restore table\n");
  outputSectionGridLayout->getOutputSectionView()->prepareView(
      DMFXContext::defaultContext());
  if (outputSectionGridLayout->getOutputSectionView()
          ->getExcludeTableDataIDs()
          .size()) {
    DMFXInfo->updateOutputSectionExcludes(
        outputSectionGridLayout->getOutputSectionView()
            ->getExcludeTableDataIDs());
    tools->showClearExcludeIdIcon();
  }
  return true;
}

void DMFX::OutputSectionWindow::clearExcludeList() {
  outputSectionGridLayout->getOutputSectionView()->clearExcludeList();
  DMFXInfo->clearOutputSectionExcludes();
  outputSectionGridLayout->getOutputSectionView()->prepareView(
      DMFXContext::defaultContext());
}

void DMFX::OutputSectionWindow::showWindow() {
  const bool needsInitialLoad = !OutputSectionWindowInit;
  if (needsInitialLoad) {
    withViewLoadingOverlay(this, Config, tr("Loading Output Sections view..."),
                           [&]() {
                             prepareWindow();
                             if (FilterInputText)
                               FilterInputText->clear();
                             resetFilterItems();
                             show();
                             showMaximized();
                             raise();
                             setFocus();
                           });
    return;
  }

  prepareWindow();
  if (FilterInputText)
    FilterInputText->clear();
  resetFilterItems();
  show();
  showMaximized();
  raise();
  setFocus();
}

void DMFX::OutputSectionWindow::openPreferences() {
  if (!TableViewConfigGUIWidget)
    TableViewConfigGUIWidget = new DMFX::TableViewConfigGUIWidget(
        Config, DMFXInfo, options.get(), MapData, this);
  outputSectionGridLayout->prepareOutputSectionGridViewsMap();
  TableViewConfigGUIWidget->prepareWidget(
      outputSectionGridLayout->getOutputSectionGridViewsMap());
  if (!ConfigGUIWindow)
    ConfigGUIWindow = new DMFX::ConfigGUIWindow(Config, DMFXInfo, options.get(),
                                                MapData, this);
  ConfigGUIWindow->addConfigTab(TableViewConfigGUIWidget, "&Table Columns");
  ConfigGUIWindow->showWindow();
}

bool DMFX::OutputSectionWindow::hasWindow() { return true; }

bool DMFX::OutputSectionWindow::validateWindow() {
  return tools && outputSectionGridLayout->hasOutputSectionView() &&
         outputSectionGridLayout->getOutputSectionView()->rowCount() > 0;
}

#include <dm/Layout/moc_OutputSectionWindow.cpp>
