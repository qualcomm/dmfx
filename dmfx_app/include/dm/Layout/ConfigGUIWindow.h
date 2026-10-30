//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_LAYOUT_CONFIGGUIWINDOW_H
#define DM_LAYOUT_CONFIGGUIWINDOW_H

#include <QMainWindow>
#include <QString>
#include <dm/Charts/DMFXStatusBar.h>

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapData;
class MapOptions;

class ConfigGUIWindow : public QMainWindow {
public:
  ConfigGUIWindow(const MapConfig *config, DMFXInfo *, MapOptions *,
                  const MapData *, QWidget *parent = nullptr)
      : QMainWindow(parent) {
    DMFXStatusBar::enable(this, config);
  }

  void showWindow() {
    show();
    raise();
    setFocus();
  }

  void addConfigTab(QWidget *, const QString &) {}
};

} // Namespace DMFX

#endif // DM_LAYOUT_CONFIGGUIWINDOW_H
