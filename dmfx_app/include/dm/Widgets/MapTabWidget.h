//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_WIDGETS_MAPTABWIDGET_H
#define DM_WIDGETS_MAPTABWIDGET_H

#include <QTabWidget>

namespace DMFX {

class MapTabWidget : public QTabWidget {
  Q_OBJECT

public:
  MapTabWidget();
  // Disable tabs in the tab widget for except the current tab
  void disableAllTabsExceptCurrent();
  // Enable all tabs in the tab widget
  void enableAllTabs();
  virtual ~MapTabWidget();
};

} // Namespace DMFX

#endif // DM_WIDGETS_MAPTABWIDGET_H