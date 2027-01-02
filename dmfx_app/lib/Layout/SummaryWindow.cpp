//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <QApplication>
#include <QHeaderView>
#include <QMessageBox>
#include <QTableWidget>
#include <QWidget>
#include <dm/Charts/DMFXStatusBar.h>
#include <dm/Charts/SizeSummaryPieChartControl.h>
#include <dm/Charts/SizeSummaryPieChartView.h>
#include <dm/Charts/SummaryToolBar.h>
#include <dm/Config/MapConfig.h>
#include <dm/Config/MapOptions.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/EmptyViewNotice.h>
#include <dm/Layout/InputAnalysisWindow.h>
#include <dm/Layout/InputSectionWindow.h>
#include <dm/Layout/LinkerScriptFileWindow.h>
#include <dm/Layout/OutputSectionWindow.h>
#include <dm/Layout/RulesWindow.h>
#include <dm/Layout/SearchWindow.h>
#include <dm/Layout/SegmentsWindow.h>
#include <dm/Layout/SummaryGridLayout.h>
#include <dm/Layout/SummaryWindow.h>
#include <dm/Layout/SymbolsWindow.h>
#include <dm/Layout/ViewLoadingOverlay.h>
#include <dm/Plugin/DMFXAppPlugin.h>
#include <dm/Widgets/MapIcon.h>
#include <dm/Widgets/MapInfoTableView.h>
#include <dm/Widgets/TableColumnVisibility.h>

#include <algorithm>

using namespace DMFX;

namespace {

void configureTablePresentation(QWidget *view) {
  if (!view)
    return;

  QList<QTableWidget *> tables = view->findChildren<QTableWidget *>();
  if (auto *table = qobject_cast<QTableWidget *>(view))
    tables.prepend(table);

  for (QTableWidget *table : tables) {
    table->setWordWrap(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->horizontalHeader()->setStretchLastSection(false);
    table->verticalHeader()->setSectionResizeMode(
        QHeaderView::ResizeToContents);
  }
}

} // namespace

DMFX::SummaryWindow::SummaryWindow(const MapConfig *config,
                                   DMFX::DMFXInfo *DInfo,
                                   const DMFX::MapData *mapData,
                                   const std::vector<DMFXAppPlugin *> &plugins,
                                   QWidget *parent)
    : QMainWindow(parent), Config(config), DMFXInfo(DInfo), MapData(mapData),
      customPlugins(plugins) {
  options = std::make_unique<MapOptions>();
  DMFXStatusBar::enable(this, Config);
  summaryGridLayout = std::make_unique<SummaryGridLayout>(
      config, DInfo, options.get(), mapData);
  prepareWindow();
  configure();
}

DMFX::OutputSectionWindow *DMFX::SummaryWindow::showOutputSectionsView() {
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

DMFX::RulesWindow *DMFX::SummaryWindow::showRulesView() {
  if (RulesWindow) {
    RulesWindow->showWindow();
    return RulesWindow;
  }

  return withViewLoadingOverlay(
      this, Config, tr("Loading Rules view..."), [&]() -> DMFX::RulesWindow * {
        if (!RulesWindow) {
          RulesWindow =
              new DMFX::RulesWindow(Config, DMFXInfo, MapData, nullptr);
          connect(RulesWindow, &QObject::destroyed, this,
                  [this]() { RulesWindow = nullptr; });
          if (closeEmptyView(this, RulesWindow, tr("Rules")))
            return nullptr;
        }

        RulesWindow->showWindow();
        return RulesWindow;
      });
}

DMFX::InputSectionWindow *DMFX::SummaryWindow::showInputSectionsView() {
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

DMFX::SymbolsWindow *DMFX::SummaryWindow::showSymbolsView() {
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

DMFX::SegmentsWindow *DMFX::SummaryWindow::showSegmentsView() {
  if (SegmentsWindow) {
    SegmentsWindow->showWindow();
    return SegmentsWindow;
  }

  return withViewLoadingOverlay(
      this, Config, tr("Loading Segments view..."),
      [&]() -> DMFX::SegmentsWindow * {
        if (!SegmentsWindow) {
          SegmentsWindow =
              new DMFX::SegmentsWindow(Config, DMFXInfo, MapData, nullptr);
          connect(SegmentsWindow, &QObject::destroyed, this,
                  [this]() { SegmentsWindow = nullptr; });
          if (closeEmptyView(this, SegmentsWindow, tr("Segments")))
            return nullptr;
        }

        SegmentsWindow->showWindow();
        return SegmentsWindow;
      });
}

DMFX::InputAnalysisWindow *DMFX::SummaryWindow::showInputAnalysisView() {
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
DMFX::SummaryWindow::showSearchView(const QString &searchText, bool useRegex) {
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

DMFX::LinkerScriptFileWindow *DMFX::SummaryWindow::showLinkerScriptFileView() {
  if (LinkerScriptFileWindow) {
    LinkerScriptFileWindow->showWindow();
    return LinkerScriptFileWindow;
  }

  return withViewLoadingOverlay(
      this, Config, tr("Loading Linker Script File view..."),
      [&]() -> DMFX::LinkerScriptFileWindow * {
        if (!LinkerScriptFileWindow) {
          LinkerScriptFileWindow = new DMFX::LinkerScriptFileWindow(
              Config, DMFXInfo, MapData, nullptr);
          connect(LinkerScriptFileWindow, &QObject::destroyed, this,
                  [this]() { LinkerScriptFileWindow = nullptr; });
          if (closeEmptyView(this, LinkerScriptFileWindow,
                             tr("Linker Scripts")))
            return nullptr;
        }
        LinkerScriptFileWindow->showWindow();
        return LinkerScriptFileWindow;
      });
}

bool DMFX::SummaryWindow::hasArchiveInput() const {
  return Config && Config->hasArchiveFile();
}

bool DMFX::SummaryWindow::hasOutputSections() const {
  return MapData && MapData->hasOutputSections();
}

DMFX::OutputSectionWindow *
DMFX::SummaryWindow::getOutputSectionWindowForTesting() const {
  return OutputSectionWindow;
}

DMFX::RulesWindow *DMFX::SummaryWindow::getRulesWindowForTesting() const {
  return RulesWindow;
}

DMFX::InputSectionWindow *
DMFX::SummaryWindow::getInputSectionWindowForTesting() const {
  return InputSectionWindow;
}

DMFX::SymbolsWindow *DMFX::SummaryWindow::getSymbolsWindowForTesting() const {
  return SymbolsWindow;
}

DMFX::SegmentsWindow *DMFX::SummaryWindow::getSegmentsWindowForTesting() const {
  return SegmentsWindow;
}

DMFX::InputAnalysisWindow *
DMFX::SummaryWindow::getInputAnalysisWindowForTesting() const {
  return InputAnalysisWindow;
}

DMFX::SearchWindow *DMFX::SummaryWindow::getSearchWindowForTesting() const {
  return SearchWindow;
}

DMFX::LinkerScriptFileWindow *
DMFX::SummaryWindow::getLinkerScriptFileWindowForTesting() const {
  return LinkerScriptFileWindow;
}

SizeSummaryPieChartView *
DMFX::SummaryWindow::getSizeSummaryPieChartViewForTesting() const {
  return summaryGridLayout ? summaryGridLayout->getSizeSummaryPieChartView()
                           : nullptr;
}

void DMFX::SummaryWindow::prepareWindow() {
  setCentralWidget(summaryGridLayout->getCentralWidget());
}

void DMFX::SummaryWindow::configure() {
  setWindowTitle("Summary");
  setWindowIcon(MapIcon(":/Icons/dmfx_icon.png"));
  ToggleInfoAction = new QAction("Info Table", this);
  ToggleInfoAction->setCheckable(true);
  ToggleInfoAction->setChecked(true);
  connect(ToggleInfoAction, &QAction::toggled, this, [this](bool checked) {
    if (MapInfoTableView *infoView = summaryGridLayout->getMapInfoTableView())
      infoView->setVisible(checked);
  });
  Toolbar = new SummaryToolBar(this, this);
  Toolbar->prepareToolbar(ToggleInfoAction, customPlugins);
  addTableColumnVisibilityMenu(Toolbar, centralWidget());
  addToolBar(Toolbar);

  SizeSummaryPieChartView *pieChartView =
      summaryGridLayout ? summaryGridLayout->getSizeSummaryPieChartView()
                        : nullptr;
  auto *pieControl = pieChartView ? static_cast<SizeSummaryPieChartControl *>(
                                        pieChartView->getControl())
                                  : nullptr;
  if (pieControl) {
    connect(pieControl, &SizeSummaryPieChartControl::sectionTypeClicked, this,
            &DMFX::SummaryWindow::onSummarySectionTypeClicked,
            Qt::UniqueConnection);
  }
}

void DMFX::SummaryWindow::onSummarySectionTypeClicked(
    const QString &sectionTypeName) {
  if (sectionTypeName.trimmed().isEmpty())
    return;

  if (!hasOutputSections()) {
    DMFX::InputSectionWindow *inputSectionWindow = showInputSectionsView();
    if (inputSectionWindow) {
      inputSectionWindow->showSummarySliceInputSections(
          sectionTypeName.toStdString());
    }
    return;
  }

  DMFX::OutputSectionWindow *outputSectionWindow = showOutputSectionsView();
  if (!outputSectionWindow)
    return;
  outputSectionWindow->showSummarySliceOutputSections(
      sectionTypeName.toStdString());
}

QWidget *DMFX::SummaryWindow::showPluginView(DMFXAppPlugin *plugin) {
  return withViewLoadingOverlay(
      this, Config, tr("Loading plugin view..."), [&]() -> QWidget * {
        if (!plugin)
          return nullptr;

        QWidget *view = plugin->CreateView(Config, nullptr);
        if (!view)
          return nullptr;
        if (view->windowTitle().isEmpty())
          view->setWindowTitle(plugin->GetTitle());
        configureTablePresentation(view);
        customPluginWindows.push_back(view);
        view->setAttribute(Qt::WA_DeleteOnClose, true);
        connect(view, &QObject::destroyed, this, [this, view]() {
          customPluginWindows.erase(std::remove(customPluginWindows.begin(),
                                                customPluginWindows.end(),
                                                view),
                                    customPluginWindows.end());
        });
        view->show();
        view->raise();
        view->activateWindow();
        return view;
      });
}

bool DMFX::SummaryWindow::validateWindow() {
  return summaryGridLayout && summaryGridLayout->getSizeSummaryPieChartView();
}

void DMFX::SummaryWindow::quitDMFX() {
  const QMessageBox::StandardButton result = QMessageBox::question(
      this, tr("DMFX"), tr("Exit DMFX?\n"), QMessageBox::No | QMessageBox::Yes,
      QMessageBox::Yes);
  if (result == QMessageBox::Yes)
    QMetaObject::invokeMethod(qApp, &QApplication::closeAllWindows,
                              Qt::QueuedConnection);
}

DMFX::SummaryWindow::~SummaryWindow() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SummaryWindow\n";
#endif
  std::vector<QWidget *> windows = customPluginWindows;
  customPluginWindows.clear();
  for (QWidget *window : windows)
    delete window;
  delete OutputSectionWindow;
  delete RulesWindow;
  delete InputSectionWindow;
  delete SymbolsWindow;
  delete SegmentsWindow;
  delete InputAnalysisWindow;
  delete SearchWindow;
  delete LinkerScriptFileWindow;
}

#include <dm/Layout/moc_SummaryWindow.cpp>
