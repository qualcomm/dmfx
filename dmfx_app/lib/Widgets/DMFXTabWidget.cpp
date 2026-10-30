//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#include <dm/Widgets/DMFXTabWidget.h>

using namespace DMFX;

DMFXTabWidget::DMFXTabWidget() : MapTabWidget() {}

void DMFXTabWidget::disableAllTabsExceptCurrent() {
  MapTabWidget::disableAllTabsExceptCurrent();
}

void DMFXTabWidget::enableAllTabs() { MapTabWidget::enableAllTabs(); }

DMFXTabWidget::~DMFXTabWidget() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying DMFXTabWidget"
            << "\n";
#endif
}
