// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DM_LAYOUT_SYMBOLSWINDOW_H
#define DM_LAYOUT_SYMBOLSWINDOW_H

#include <QAction>
#include <QMainWindow>
#include <QString>
#include <QToolBar>
#include <dm/Config/MapOptions.h>
#include <dm/Layout/SymbolsGridLayout.h>
#include <memory>
#include <optional>

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class SearchWindow;
class SymbolsTableView;
class SummaryWindow;
class OutputSectionWindow;
class InputAnalysisWindow;
class InputSectionWindow;

class SymbolsWindow : public QMainWindow {
  Q_OBJECT

public:
  SymbolsWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                const DMFX::MapData *mapData, QWidget *parent = nullptr);
  SymbolsWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                const DMFX::MapData *mapData, QWidget *parent,
                std::optional<uint64_t> outputSectionID);
  virtual ~SymbolsWindow();

  void prepareWindow();
  void showWindow();
  void showAllSymbols();
  bool hasWindow() const;
  bool validateWindow() const;
  DMFX::SummaryWindow *showSummaryView();
  DMFX::OutputSectionWindow *showOutputSectionsView();
  DMFX::InputSectionWindow *showInputSectionsView();
  DMFX::InputAnalysisWindow *showInputAnalysisView();
  DMFX::SearchWindow *showSearchView(const QString &searchText, bool useRegex);
  bool showSymbolsForOutputSection(
      MapDataTypes::OutputSectionIDType outputSectionID);
  bool
  showSymbolsForInputSection(MapDataTypes::InputSectionIDType inputSectionID);
  DMFX::SymbolsTableView *getSymbolsTableView() const;
  QString dumpSymbolsForTesting() const;
  DMFX::SummaryWindow *getSummaryWindowForTesting() const;
  DMFX::OutputSectionWindow *getOutputSectionWindowForTesting() const;
  DMFX::InputSectionWindow *getInputSectionWindowForTesting() const;
  DMFX::InputAnalysisWindow *getInputAnalysisWindowForTesting() const;
  DMFX::SearchWindow *getSearchWindowForTesting() const;

private:
  void configure();
  void buildToolBar();
  void updateWindowTitle();

  const MapConfig *Config = nullptr;
  DMFX::DMFXInfo *DMFXInfo = nullptr;
  const DMFX::MapData *MapData = nullptr;
  std::unique_ptr<MapOptions> Options = nullptr;
  std::unique_ptr<DMFX::SymbolsGridLayout> SymbolsGridLayout = nullptr;
  DMFX::SummaryWindow *SummaryWindow = nullptr;
  DMFX::OutputSectionWindow *OutputSectionWindow = nullptr;
  DMFX::InputSectionWindow *InputSectionWindow = nullptr;
  DMFX::InputAnalysisWindow *InputAnalysisWindow = nullptr;
  DMFX::SearchWindow *SearchWindow = nullptr;
  QToolBar *Toolbar = nullptr;
  bool SymbolsWindowInit = false;
  QString InputSectionTitleContext;
};

} // namespace DMFX

#endif // DM_LAYOUT_SYMBOLSWINDOW_H
