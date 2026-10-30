//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_OUTPUTSECTIONWINDOW_H
#define DM_LAYOUT_OUTPUTSECTIONWINDOW_H

#include <QtWidgets/QApplication>
#include <dm/Config/MapOptions.h>
#include <dm/Layout/DMFXWindow.h>
#include <dm/Layout/OutputSectionGridLayout.h>
#include <string>

class QHBoxLayout;
class QLineEdit;
class QPushButton;

namespace DMFX {

class ConfigGUIWindow;
class OutputSectionToolBar;
class OutputSectionWidget;
class OutputSectionHelp;
class MapLabel;
class TableViewConfigGUIWidget;
class SummaryWindow;
class SymbolsWindow;
class InputAnalysisWindow;
class InputSectionWindow;
class SearchWindow;

class OutputSectionWindow : public DMFXWindow {
  Q_OBJECT

public:
  OutputSectionWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                      const DMFX::MapData *mapData, QWidget *parent = nullptr);
  virtual ~OutputSectionWindow();
  void prepareWindow() override;
  void showWindow() override;
  bool hasWindow() override;
  bool validateWindow() override;
  bool hasPaddingTableView() const override;
  DMFX::SummaryWindow *showSummaryView();
  DMFX::SymbolsWindow *showSymbolsView();
  DMFX::InputAnalysisWindow *showInputAnalysisView();
  DMFX::InputSectionWindow *showInputSectionsView();
  DMFX::SearchWindow *showSearchView(const QString &searchText, bool useRegex);
  bool showSummarySliceOutputSections(const std::string &sectionTypeName);
  bool showOutputSectionsForSegment(MapDataTypes::SegmentIDType segmentID);
  DMFX::SummaryWindow *getSummaryWindowForTesting() const;
  DMFX::SymbolsWindow *getSymbolsWindowForTesting() const;
  DMFX::InputAnalysisWindow *getInputAnalysisWindowForTesting() const;
  DMFX::InputSectionWindow *getInputSectionWindowForTesting() const;
  DMFX::SearchWindow *getSearchWindowForTesting() const;

private:
  void configure(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                 const DMFX::MapData *mapData);
  void openOutputSectionSymbols(const uint64_t sectionID);
  OutputSectionWidget *outputSectionWidget = nullptr;
  DMFX::ConfigGUIWindow *ConfigGUIWindow = nullptr;
  OutputSectionToolBar *tools = nullptr;
  std::unique_ptr<MapOptions> options = nullptr;
  QHBoxLayout *FilterBox = nullptr;
  QLineEdit *FilterInputText = nullptr;
  QPushButton *ResetFilter = nullptr;
  MapLabel *FilterLabel = nullptr;
  DMFX::TableViewConfigGUIWidget *TableViewConfigGUIWidget = nullptr;
  OutputSectionHelp *Help = nullptr;
  DMFX::SummaryWindow *SummaryWindow = nullptr;
  DMFX::SymbolsWindow *SymbolsWindow = nullptr;
  DMFX::InputAnalysisWindow *InputAnalysisWindow = nullptr;
  DMFX::InputSectionWindow *InputSectionWindow = nullptr;
  DMFX::SearchWindow *SearchWindow = nullptr;
  bool OutputSectionWindowInit = false;

public Q_SLOTS:
  bool save() override { return false; }
  bool toSheets() override { return false; }
  void toggleInferenceBox() override {}
  void openPreferences() override;
  bool doFilter() override;
  void showHelp() override;
  void resetFilterItems();
  bool showCheckBoxes() override;
  bool showUpdatedView() override;
  void showPaddingTableView() override;
  void clearExcludeList() override;
  void clearSelection() override;

protected:
  std::unique_ptr<OutputSectionGridLayout> outputSectionGridLayout = nullptr;
};

} // Namespace DMFX

#endif // DM_LAYOUT_OUTPUTSECTIONWINDOW_H
