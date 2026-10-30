//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <dm/Config/MapConfig.h>
#include <dm/Widgets/ConfigGUITabWidget.h>

using namespace DMFX;

ConfigGUITabWidget::ConfigGUITabWidget() : MapTabWidget() {}

ConfigGUITabWidget::~ConfigGUITabWidget() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying ConfigGUITabWidget"
            << "\n";
#endif
}

#include <dm/Widgets/moc_ConfigGUITabWidget.cpp>
