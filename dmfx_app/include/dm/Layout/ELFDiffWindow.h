//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_ELFDIFFWINDOW_H
#define DM_LAYOUT_ELFDIFFWINDOW_H

#include <QMainWindow>

namespace DMFX {

class DMFXInfo;
class ELFDiffTable;
class MapConfig;
class MapData;

class ELFDiffWindow : public QMainWindow {
public:
  ELFDiffWindow(const MapConfig *oldConfig, const MapConfig *newConfig,
                DMFX::DMFXInfo *, const DMFX::MapData *oldMapData,
                const DMFX::MapData *newMapData, QWidget *parent = nullptr);
  ~ELFDiffWindow();

  void prepareWindow();
  void showWindow();
  bool validateWindow() const;

private:
  void configure();

  const MapConfig *OldConfig = nullptr;
  const MapConfig *NewConfig = nullptr;
  DMFX::ELFDiffTable *ELFDiffTable = nullptr;
  bool ELFDiffWindowInit = false;
};

} // Namespace DMFX

#endif // DM_LAYOUT_ELFDIFFWINDOW_H
