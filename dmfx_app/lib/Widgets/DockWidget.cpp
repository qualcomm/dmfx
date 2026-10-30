//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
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
