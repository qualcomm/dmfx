//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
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
