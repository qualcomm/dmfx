//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_BUILDSIZEDIFFTABLE_H
#define DM_WIDGETS_BUILDSIZEDIFFTABLE_H

#include <QWidget>

#include <dm/Widgets/BuildSizeDiffTableData.h>
#include <dm/Widgets/MapTableView.h>

#include <memory>

namespace DMFX {

class MapData;

class BuildSizeDiffTable : public QWidget {
public:
  BuildSizeDiffTable(const DMFX::MapData *oldMapData,
                     const DMFX::MapData *newMapData,
                     QWidget *parent = nullptr);
  virtual ~BuildSizeDiffTable();

  void refresh();

private:
  std::unique_ptr<BuildSizeDiffTableData> TableData = nullptr;
  MapTableView *Table = nullptr;
};

} // Namespace DMFX

#endif // DM_WIDGETS_BUILDSIZEDIFFTABLE_H
