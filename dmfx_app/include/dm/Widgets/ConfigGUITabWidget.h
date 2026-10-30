//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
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