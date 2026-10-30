//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_OUTPUTSECTIONDIFFTABLE_H
#define DM_WIDGETS_OUTPUTSECTIONDIFFTABLE_H

#include <QWidget>

#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/OutputSectionDiffTableData.h>

#include <memory>

namespace DMFX {

class MapData;

class OutputSectionDiffTable : public QWidget {
public:
  OutputSectionDiffTable(const DMFX::MapData *oldMapData,
                         const DMFX::MapData *newMapData,
                         QWidget *parent = nullptr);
  virtual ~OutputSectionDiffTable();

  void refresh();

private:
  void refreshSymbolTableForSectionRow(int row);
  void refreshSymbolTable();
  int getSectionDataIndexForRow(int row) const;

  std::unique_ptr<OutputSectionDiffTableData> TableData = nullptr;
  MapTableView *SectionsTable = nullptr;
  MapTableView *SymbolsTable = nullptr;
  std::vector<OutputSectionDiffTableData::SymbolEntry> CurrentSymbols;
};

} // Namespace DMFX

#endif // DM_WIDGETS_OUTPUTSECTIONDIFFTABLE_H
