//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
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
