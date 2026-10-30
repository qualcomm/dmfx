//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_WIDGETS_OUTPUTSECTIONDIFFTABLE_H
#define DM_WIDGETS_OUTPUTSECTIONDIFFTABLE_H

#include <QWidget>

#include <dm/Widgets/MapTableView.h>
#include <dm/Widgets/OutputSectionDiffTableData.h>

#include <memory>

class QComboBox;
class QLabel;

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
  void refreshSymbolTableForCurrentFilter();
  int getSectionDataIndexForRow(int row) const;

  std::unique_ptr<OutputSectionDiffTableData> TableData = nullptr;
  QComboBox *SymbolStatusFilter = nullptr;
  QLabel *SymbolCountLabel = nullptr;
  MapTableView *SectionsTable = nullptr;
  MapTableView *SymbolsTable = nullptr;
  std::vector<size_t> SectionRowToDataIndex;
  int CurrentSectionDataIndex = -1;
  std::vector<OutputSectionDiffTableData::SymbolEntry> CurrentSymbols;
};

} // Namespace DMFX

#endif // DM_WIDGETS_OUTPUTSECTIONDIFFTABLE_H
