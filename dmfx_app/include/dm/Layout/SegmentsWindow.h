//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_SEGMENTSWINDOW_H
#define DM_LAYOUT_SEGMENTSWINDOW_H

#include <QMainWindow>
#include <dm/Config/MapOptions.h>
#include <dm/Layout/SegmentsGridLayout.h>
#include <memory>

class QToolBar;

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class SearchWindow;
class SegmentsTableView;
class OutputSectionWindow;

class SegmentsWindow : public QMainWindow {
  Q_OBJECT

public:
  SegmentsWindow(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                 const DMFX::MapData *mapData, QWidget *parent = nullptr);
  virtual ~SegmentsWindow();

  void prepareWindow();
  void showWindow();
  bool hasWindow() const;
  bool validateWindow() const;
  DMFX::OutputSectionWindow *showOutputSectionsView();
  DMFX::SearchWindow *showSearchView(const QString &searchText, bool useRegex);
  DMFX::SegmentsTableView *getSegmentsTableView() const;
  DMFX::OutputSectionWindow *getOutputSectionWindowForTesting() const;
  DMFX::SearchWindow *getSearchWindowForTesting() const;

private:
  void configure();
  void openSegmentOutputSections(uint64_t segmentID);

  const MapConfig *Config = nullptr;
  DMFX::DMFXInfo *DMFXInfo = nullptr;
  const DMFX::MapData *MapData = nullptr;
  std::unique_ptr<MapOptions> Options = nullptr;
  std::unique_ptr<DMFX::SegmentsGridLayout> SegmentsGridLayout = nullptr;
  DMFX::OutputSectionWindow *OutputSectionWindow = nullptr;
  DMFX::SearchWindow *SearchWindow = nullptr;
  QToolBar *Toolbar = nullptr;
  bool SegmentsWindowInit = false;
};

} // namespace DMFX

#endif // DM_LAYOUT_SEGMENTSWINDOW_H
