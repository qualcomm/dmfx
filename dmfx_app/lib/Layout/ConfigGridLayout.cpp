//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Layout/ConfigGUIVBoxLayout.h>
#include <dm/Layout/ConfigGridLayout.h>
#include <dm/Widgets/ConfigGUITabWidget.h>
#include <dm/Widgets/ConfigWidget.h>

using namespace DMFX;

ConfigGridLayout::ConfigGridLayout(const MapConfig *config, DMFXInfo *DInfo,
                                   MapOptions *options, const MapData *mapData)
    : QGridLayout() {
  configWidget = new ConfigWidget();
  // prepare preference
  configGUIVBoxLayout =
      new ConfigGUIVBoxLayout(config, DInfo, options, configWidget);
  configTabWidget = new ConfigGUITabWidget();
}

ConfigGridLayout::~ConfigGridLayout() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying ConfigGridLayout"
            << "\n";
#endif
}

ConfigWidget *ConfigGridLayout::getConfigWidget() const { return configWidget; }

bool ConfigGridLayout::hasConfigWidget() const {
  return configWidget != nullptr;
}

bool ConfigGridLayout::hasConfigGUIVBoxLayout() const {
  return configGUIVBoxLayout->hasConfigLayout();
}

ConfigVBoxLayout *ConfigGridLayout::getConfigGUIVBoxLayout() const {
  return configGUIVBoxLayout->getConfigLayout();
}

bool ConfigGridLayout::hasConfigTabWidget() const {
  return (configTabWidget != nullptr);
}

#include <dm/Layout/moc_ConfigGridLayout.cpp>
