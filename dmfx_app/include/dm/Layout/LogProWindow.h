//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_LOGPROWINDOW_H
#define DM_LAYOUT_LOGPROWINDOW_H

#include <QMainWindow>
#include <dm/Charts/DMFXStatusBar.h>

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;

class LogProWindow : public QMainWindow {
public:
  LogProWindow(const MapConfig *config, DMFXInfo *, const MapData *,
               QWidget *parent = nullptr)
      : QMainWindow(parent) {
    DMFXStatusBar::enable(this, config);
  }

  void showWindow() { show(); }
};

} // Namespace DMFX

#endif // DM_LAYOUT_LOGPROWINDOW_H
