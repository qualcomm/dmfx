//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_TABLEVIEWCONFIGGUIWIDGET_H
#define DM_WIDGETS_TABLEVIEWCONFIGGUIWIDGET_H

#include <QCheckBox>
#include <QGridLayout>
#include <QWidget>
#include <dm/Widgets/MapTableView.h>
#include <unordered_map>

namespace DMFX {

// Widget base class for Archive Members
class TableViewConfigGUIWidget : public QWidget {
  Q_OBJECT

public:
  TableViewConfigGUIWidget(const MapConfig *config, DMFXInfo *DInfo,
                           MapOptions *options, const MapData *mapData,
                           QWidget *parent = nullptr);
  // Function to prepare the widget
  // passing the same table view multiple times doesn't affect the widget
  // multiple times since its already processed once
  void prepareWidget(
      const std::unordered_map<MapTableView *, QString> &tableViewsMap);
  virtual ~TableViewConfigGUIWidget();

private:
  QGridLayout *mainLayout = nullptr;
  // Stores a true for the proccessed table views
  std::unordered_map<MapTableView *, bool> processedTableView;
  // Map to link the checkbox to the table column
  std::unordered_map<QCheckBox *, std::pair<MapTableView *, int>>
      checkBoxToColumnMap;

public Q_SLOTS:
  void handleCheckBoxToggle(int state);
};

} // Namespace DMFX

#endif // DM_WIDGETS_TABLEVIEWCONFIGGUIWIDGET_H
