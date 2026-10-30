//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <dm/Config/MapConfig.h>
#include <dm/Widgets/DockWidget.h>

using namespace DMFX;

DockWidget::DockWidget() : QDockWidget() {}

DockWidget::~DockWidget() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying DockWidget"
            << "\n";
#endif
}

#include <dm/Widgets/moc_DockWidget.cpp>
