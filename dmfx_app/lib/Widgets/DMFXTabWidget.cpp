//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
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
