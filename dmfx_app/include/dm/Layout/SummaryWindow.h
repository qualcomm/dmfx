//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_SUMMARYWINDOW_H
#define DM_LAYOUT_SUMMARYWINDOW_H

#include <QAction>
#include <QMainWindow>
#include <memory>
#include <vector>

class QWidget;
class QString;

namespace DMFX {

class MapConfig;
class DMFXInfo;
class MapData;
class MapOptions;
class SummaryGridLayout;
class SummaryToolBar;
class DMFXAppPlugin;
class SymbolsWindow;
class SegmentsWindow;
class OutputSectionWindow;
class InputAnalysisWindow;
class InputSectionWindow;
class SizeSummaryPieChartView;
class SearchWindow;
class LinkerScriptFileWindow;
class RulesWindow;

// Summary window showing size breakdown pie chart
class SummaryWindow : public QMainWindow {
  Q_OBJECT

public:
  SummaryWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                const DMFX::MapData *mapData,
                const std::vector<DMFXAppPlugin *> &customPlugins = {},
                QWidget *parent = nullptr);
  virtual ~SummaryWindow();
  bool validateWindow();
  DMFX::OutputSectionWindow *showOutputSectionsView();
  DMFX::RulesWindow *showRulesView();
  DMFX::InputSectionWindow *showInputSectionsView();
  DMFX::SymbolsWindow *showSymbolsView();
  DMFX::SegmentsWindow *showSegmentsView();
  DMFX::InputAnalysisWindow *showInputAnalysisView();
  DMFX::SearchWindow *showSearchView(const QString &searchText, bool useRegex);
  DMFX::LinkerScriptFileWindow *showLinkerScriptFileView();
  bool hasArchiveInput() const;
  bool hasOutputSections() const;
  DMFX::OutputSectionWindow *getOutputSectionWindowForTesting() const;
  DMFX::RulesWindow *getRulesWindowForTesting() const;
  DMFX::InputSectionWindow *getInputSectionWindowForTesting() const;
  DMFX::SymbolsWindow *getSymbolsWindowForTesting() const;
  DMFX::SegmentsWindow *getSegmentsWindowForTesting() const;
  DMFX::InputAnalysisWindow *getInputAnalysisWindowForTesting() const;
  DMFX::SearchWindow *getSearchWindowForTesting() const;
  DMFX::LinkerScriptFileWindow *getLinkerScriptFileWindowForTesting() const;
  SizeSummaryPieChartView *getSizeSummaryPieChartViewForTesting() const;
  QWidget *showPluginView(DMFXAppPlugin *plugin);

public Q_SLOTS:
  void quitDMFX();

private:
  void prepareWindow();
  void configure();
  void onSummarySectionTypeClicked(const QString &sectionTypeName);

  const MapConfig *Config = nullptr;
  DMFX::DMFXInfo *DMFXInfo = nullptr;
  const DMFX::MapData *MapData = nullptr;
  std::unique_ptr<MapOptions> options;
  std::unique_ptr<SummaryGridLayout> summaryGridLayout;
  std::vector<DMFXAppPlugin *> customPlugins;
  std::vector<QWidget *> customPluginWindows;
  DMFX::OutputSectionWindow *OutputSectionWindow = nullptr;
  DMFX::RulesWindow *RulesWindow = nullptr;
  DMFX::InputSectionWindow *InputSectionWindow = nullptr;
  DMFX::SymbolsWindow *SymbolsWindow = nullptr;
  DMFX::SegmentsWindow *SegmentsWindow = nullptr;
  DMFX::InputAnalysisWindow *InputAnalysisWindow = nullptr;
  DMFX::SearchWindow *SearchWindow = nullptr;
  DMFX::LinkerScriptFileWindow *LinkerScriptFileWindow = nullptr;
  QAction *ToggleInfoAction = nullptr;
  SummaryToolBar *Toolbar = nullptr;
};

} // namespace DMFX

#endif // DM_LAYOUT_SUMMARYWINDOW_H
