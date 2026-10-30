//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_CONFIGGUITABWIDGET_H
#define DM_WIDGETS_CONFIGGUITABWIDGET_H

#include <dm/Widgets/MapTabWidget.h>

namespace DMFX {

// Tabbed Widget base in Config Windows
class ConfigGUITabWidget : public MapTabWidget {
  Q_OBJECT

public:
  ConfigGUITabWidget();
  virtual ~ConfigGUITabWidget();
};

} // Namespace DMFX

#endif // DM_WIDGETS_CONFIGGUITABWIDGET_H