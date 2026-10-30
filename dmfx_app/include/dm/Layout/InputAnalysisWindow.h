// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DM_LAYOUT_INPUTANALYSISWINDOW_H
#define DM_LAYOUT_INPUTANALYSISWINDOW_H

#include <QStringList>
#include <QToolBar>
#include <dm/Config/MapOptions.h>
#include <dm/Layout/DMFXWindow.h>
#include <dm/Layout/InputAnalysisGridLayout.h>
#include <memory>

class QHBoxLayout;
class QLineEdit;
class QPushButton;
class QString;

namespace DMFX {

class MapLabel;
class SummaryWindow;
class OutputSectionWindow;
class SearchWindow;
class SymbolsWindow;
class InputSectionWindow;

class InputAnalysisWindow : public DMFXWindow {
  Q_OBJECT

public:
  InputAnalysisWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                      const DMFX::MapData *mapData, QWidget *parent = nullptr);
  ~InputAnalysisWindow() override;

  void prepareWindow() override;
  void showWindow() override;
  bool hasWindow() override;
  bool validateWindow() override;
  QString dumpInputTreeForTesting() const;
  bool clickInputTreePathForTesting(const QString &path);
  bool selectInputTreePathsForTesting(const QStringList &paths);
  QString dumpSelectedInputIDsForTesting() const;
  DMFX::SummaryWindow *showSummaryView();
  DMFX::OutputSectionWindow *showOutputSectionsView();
  DMFX::InputSectionWindow *showInputSectionsView();
  DMFX::SymbolsWindow *showSymbolsView();
  DMFX::SearchWindow *showSearchView(const QString &searchText, bool useRegex);
  DMFX::SummaryWindow *getSummaryWindowForTesting() const;
  DMFX::OutputSectionWindow *getOutputSectionWindowForTesting() const;
  DMFX::InputSectionWindow *getInputSectionWindowForTesting() const;
  DMFX::SymbolsWindow *getSymbolsWindowForTesting() const;
  DMFX::SearchWindow *getSearchWindowForTesting() const;

public slots:
  bool save() override { return false; }
  bool toSheets() override { return false; }
  void toggleInferenceBox() override {}
  void openPreferences() override {}
  bool doFilter() override;
  void resetFilterItems();
  void updateViewForSelectedInputs();

private:
  void configure();
  void buildToolBar();

  QWidget *InputAnalysisWidget = nullptr;
  std::unique_ptr<MapOptions> Options = nullptr;
  std::unique_ptr<DMFX::InputAnalysisGridLayout> InputAnalysisGridLayout =
      nullptr;
  DMFX::SummaryWindow *SummaryWindow = nullptr;
  DMFX::OutputSectionWindow *OutputSectionWindow = nullptr;
  DMFX::InputSectionWindow *InputSectionWindow = nullptr;
  DMFX::SymbolsWindow *SymbolsWindow = nullptr;
  DMFX::SearchWindow *SearchWindow = nullptr;
  QToolBar *Toolbar = nullptr;
  QHBoxLayout *FilterBox = nullptr;
  MapLabel *FilterLabel = nullptr;
  QLineEdit *FilterInputText = nullptr;
  QPushButton *ResetFilter = nullptr;
  QPushButton *UpdateView = nullptr;
  bool InputAnalysisWindowInit = false;
};

} // namespace DMFX

#endif // DM_LAYOUT_INPUTANALYSISWINDOW_H
