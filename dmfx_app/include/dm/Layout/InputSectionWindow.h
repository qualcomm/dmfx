//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_INPUTSECTIONWINDOW_H
#define DM_LAYOUT_INPUTSECTIONWINDOW_H

#include <QMainWindow>
#include <QToolBar>
#include <cstdint>
#include <dm/Config/MapOptions.h>
#include <dm/Layout/InputSectionGridLayout.h>
#include <memory>

namespace DMFX {

class DMFXInfo;
class InputAnalysisWindow;
class InputSectionsTableView;
class MapConfig;
class MapData;
class OutputSectionWindow;
class SearchWindow;
class SummaryWindow;
class SymbolsWindow;

class InputSectionWindow : public QMainWindow {
  Q_OBJECT

public:
  InputSectionWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                     const DMFX::MapData *mapData, QWidget *parent = nullptr);
  virtual ~InputSectionWindow();

  void prepareWindow();
  void showWindow();
  bool hasWindow() const;
  bool validateWindow() const;
  bool showSummarySliceInputSections(const std::string &sectionTypeName);
  DMFX::SummaryWindow *showSummaryView();
  DMFX::OutputSectionWindow *showOutputSectionsView();
  DMFX::SymbolsWindow *showSymbolsView();
  DMFX::InputAnalysisWindow *showInputAnalysisView();
  DMFX::SearchWindow *showSearchView(const QString &searchText, bool useRegex);
  DMFX::InputSectionsTableView *getInputSectionsTableView() const;
  DMFX::SummaryWindow *getSummaryWindowForTesting() const;
  DMFX::OutputSectionWindow *getOutputSectionWindowForTesting() const;
  DMFX::SymbolsWindow *getSymbolsWindowForTesting() const;
  DMFX::InputAnalysisWindow *getInputAnalysisWindowForTesting() const;
  DMFX::SearchWindow *getSearchWindowForTesting() const;

private:
  void configure();
  void buildToolBar();
  void openInputSectionSymbols(uint64_t inputSectionID);

  const MapConfig *Config = nullptr;
  DMFX::DMFXInfo *DMFXInfo = nullptr;
  const DMFX::MapData *MapData = nullptr;
  std::unique_ptr<MapOptions> Options = nullptr;
  std::unique_ptr<DMFX::InputSectionGridLayout> InputSectionGridLayout =
      nullptr;
  DMFX::SummaryWindow *SummaryWindow = nullptr;
  DMFX::OutputSectionWindow *OutputSectionWindow = nullptr;
  DMFX::SymbolsWindow *SymbolsWindow = nullptr;
  DMFX::InputAnalysisWindow *InputAnalysisWindow = nullptr;
  DMFX::SearchWindow *SearchWindow = nullptr;
  QToolBar *Toolbar = nullptr;
  bool InputSectionWindowInit = false;
};

} // namespace DMFX

#endif // DM_LAYOUT_INPUTSECTIONWINDOW_H
