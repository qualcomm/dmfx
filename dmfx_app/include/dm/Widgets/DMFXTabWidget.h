//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_DMFXTABWIDGET_H
#define DM_WIDGETS_DMFXTABWIDGET_H

#include <dm/Widgets/MapTabWidget.h>

namespace DMFX {

class DMFXTabWidget : public MapTabWidget {
public:
  DMFXTabWidget();
  void disableAllTabsExceptCurrent();
  void enableAllTabs();
  virtual ~DMFXTabWidget();
};

} // Namespace DMFX

#endif // DM_WIDGETS_DMFXTABWIDGET_H
