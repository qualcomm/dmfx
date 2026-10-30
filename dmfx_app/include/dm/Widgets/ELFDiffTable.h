//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_ELFDIFFTABLE_H
#define DM_WIDGETS_ELFDIFFTABLE_H

#include <QWidget>

#include <dm/Widgets/ELFDiffTableData.h>

#include <memory>

class QTabWidget;

namespace DMFX {

class MapData;
class MapTableView;

class ELFDiffTable : public QWidget {
public:
  ELFDiffTable(const DMFX::MapData *oldMapData, const DMFX::MapData *newMapData,
               QWidget *parent = nullptr);
  virtual ~ELFDiffTable();

  void refresh();
  bool hasData() const;

private:
  void refreshCurrentTab();
  void refreshTable(MapTableView *table, ELFDiffTableData::Category category);

  std::unique_ptr<ELFDiffTableData> TableData = nullptr;
  QTabWidget *TabWidget = nullptr;
  MapTableView *OutputSectionsTable = nullptr;
  MapTableView *ProgramHeadersTable = nullptr;
  MapTableView *SymbolsTable = nullptr;
  bool OutputSectionsTableNeedsRefresh = true;
  bool ProgramHeadersTableNeedsRefresh = true;
  bool SymbolsTableNeedsRefresh = true;
};

} // Namespace DMFX

#endif // DM_WIDGETS_ELFDIFFTABLE_H
