//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_DIFFWINDOW_H
#define DM_LAYOUT_DIFFWINDOW_H

#include <QMainWindow>
#include <dm/Layout/DiffGridLayout.h>
#include <memory>

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;

class DiffWindow : public QMainWindow {
public:
  DiffWindow(const MapConfig *oldConfig, const MapConfig *newConfig,
             DMFX::DMFXInfo *, const DMFX::MapData *oldMapData,
             const DMFX::MapData *newMapData, QWidget *parent = nullptr);
  ~DiffWindow();

  void prepareWindow();
  void showWindow();
  bool validateWindow() const;

private:
  void configure();

  const MapConfig *OldConfig = nullptr;
  const MapConfig *NewConfig = nullptr;
  const DMFX::MapData *OldMapData = nullptr;
  const DMFX::MapData *NewMapData = nullptr;
  std::unique_ptr<DMFX::DiffGridLayout> DiffGridLayout = nullptr;
  bool DiffWindowInit = false;
};

} // Namespace DMFX

#endif // DM_LAYOUT_DIFFWINDOW_H
