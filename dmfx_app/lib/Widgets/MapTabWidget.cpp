//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <dm/Config/MapConfig.h>
#include <dm/Widgets/MapTabWidget.h>

using namespace DMFX;

MapTabWidget::MapTabWidget() : QTabWidget() {}

void MapTabWidget::disableAllTabsExceptCurrent() {
  for (int i = 0; i < count(); i++) {
    if (i == currentIndex())
      continue;
    setTabEnabled(i, false);
  }
}

void MapTabWidget::enableAllTabs() {
  for (int i = 0; i < count(); i++)
    setTabEnabled(i, true);
}

MapTabWidget::~MapTabWidget() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying MapTabWidget"
            << "\n";
#endif
}

#include <dm/Widgets/moc_MapTabWidget.cpp>
