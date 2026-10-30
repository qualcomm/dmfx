//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_LAYOUT_CONFIGGRIDLAYOUT_H
#define DM_LAYOUT_CONFIGGRIDLAYOUT_H

#include <QGridLayout>
#include <dm/Widgets/ConfigGUITabWidget.h>

namespace DMFX {

class MapData;
class MapConfig;
class DMFXInfo;
class MapOptions;
class ConfigVBoxLayout;
class ConfigGUIVBoxLayout;
class ConfigWidget;
class ConfigGUITabWidget;
class ConfigGridLayout : public QGridLayout {
  Q_OBJECT

public:
  ConfigGridLayout(const MapConfig *config, DMFXInfo *DInfo,
                   MapOptions *options, const MapData *mapData);

  ConfigWidget *getConfigWidget() const;

  bool hasConfigGUIVBoxLayout() const;

  bool hasConfigWidget() const;

  ConfigVBoxLayout *getConfigGUIVBoxLayout() const;

  bool hasConfigTabWidget() const;

  // Get tab widget to be added to the config window.
  ConfigGUITabWidget *getConfigTabWidget() const { return configTabWidget; }

  virtual ~ConfigGridLayout();

private:
  ConfigGUIVBoxLayout *configGUIVBoxLayout = nullptr;
  ConfigWidget *configWidget = nullptr;
  // Container for views to add view specific preference widgets
  ConfigGUITabWidget *configTabWidget = nullptr;
};

} // Namespace DMFX

#endif // DM_LAYOUT_CONFIGGRIDLAYOUT_H
