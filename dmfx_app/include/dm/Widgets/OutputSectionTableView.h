//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_OUTPUTSECTIONTABLEVIEW_H
#define DM_WIDGETS_OUTPUTSECTIONTABLEVIEW_H

#include <dm/Widgets/MapTableWidgetItem.h>
#include <dm/Widgets/OutputSectionTableControl.h>
#include <dm/Widgets/OutputSectionTableData.h>
#include <dm/Widgets/SearchableTableView.h>

#include <dm/Core/MapData.h>
#include <dm/Support/Util.h>

#include <unordered_map>
#include <unordered_set>
#include <vector>

class QWidget;

namespace DMFX {

class MapOptions;
class MapData;
class MapTableWidgetRadixItem;
class DMTimer;
class DMFXInfo;
class MapConfig;
class OutputSectionTableView : public SearchableTableView {
  Q_OBJECT

public:
  OutputSectionTableView(QWidget *parent, const MapConfig *config,
                         DMFX::DMFXInfo *DInfo, MapOptions *options,
                         const DMFX::MapData *mapData, int rows = 0,
                         int columns = 0, bool isInputAnalysisView = false);
  bool prepareView(DMFXContext &) override;
  OutputSectionTableView *getView() const override;
  bool verifyView() const override;
  std::unordered_map<std::string, uint64_t> getOutputSectionViewData();
  std::vector<uint64_t> getRenderedSectionSizes() const;
  MapTableControl *getControl() const { return tableControl.get(); }
  void addRadixItem(int x, int y, const uint64_t item, const uint64_t id,
                    const uint64_t tableDataID);
  void addIntItem(int x, int y, const uint64_t item, const uint64_t id,
                  const uint64_t tableDataID);
  void addItem(int x, int y, const std::string item, const uint64_t id,
               const uint64_t tableDataID);
  virtual ~OutputSectionTableView();
  bool hasView() const override;
  void configure() override;
  // Prepare the IDs that need to be propagated to input section view
  void prepareIDsForInputSectionView();
  // Prepare the IDs that need to be propagated to rules used table view
  void prepareIDsForRulesUsedTableView();
  // Prepare the IDs that need to be propagated to padding table view
  void prepareIDsForPaddingTableView();

  void StartOutputSectionTableViewTimer(DMFXContext &DContext);

  void StopOutputSectionTableViewTimer();
  void refreshData();
  void addSizeItem(int x, int y, const uint64_t size, const uint64_t item,
                   const uint64_t id, uint64_t tableDataID);
  // Set CREF Mode.
  void setCREF(const bool isCREF) { IsCREF = isCREF; }
  // Handle pair selection for CREF.
  void handleCREFPair();
  // Prepare reduced column table for CREF View.
  bool prepareCREFView(DMFXContext &);

Q_SIGNALS:
  // Signal to update InputSectionView
  void updateInputSectionView(std::unordered_set<uint64_t> appendIDs);
  // Signal to update RulesUsedTableView
  void updateRulesUsedTableView(std::unordered_set<uint64_t> appendIDs);
  // Signal to update PaddingTableView
  void updatePaddingTableView(
      std::unordered_set<MapDataTypes::PaddingIDType> appendIDs);
  // Get selected output section table data IDs
  void getSelectedOutputSectionTableIDs(
      const std::unordered_set<MapDataTypes::OutputSectionIDType>
          &outputSectionTableDataIDs);
  // Signal to set clear selection icon visibilty
  void setClearSelectionVisibility(bool visibility);

protected:
  MapTableWidgetItem *tabItem = nullptr;
  OutputSectionTableView *outputSectionTableView = nullptr;
  std::unique_ptr<OutputSectionTableData> tableData = nullptr;
  std::unique_ptr<OutputSectionTableControl> tableControl = nullptr;
  std::vector<const DMFX::OutputSection *> outputSectionVector;
  std::vector<uint64_t> outputSectionTableDataIDs;
  std::vector<uint64_t> renderedSectionSizes;
  MapOptions *options = nullptr;
  DMFX::DMFXInfo *DMFXInfo = nullptr;
  const MapConfig *Config = nullptr;
  DMTimer *OutputSectionTimer = nullptr;
  const DMFX::MapData *MapData = nullptr;
  bool ShowPadding = false;
  DMFXContext *Context = nullptr;
  bool IsInputAnalysisView = false;
  bool IsCREF = false;
  Util::SizeUnit SizeUnit = Util::SizeUnit::Bytes;
  std::unordered_set<MapTableWidgetItem *> HighlightedCells;

public Q_SLOTS:
  bool refreshView(std::string type) override { return false; }
  void handleOutputSectionCellClick(const int x, const int y);
  // Perform search. As multiple search targets can be selected, pass a list of
  // params.
  bool doSearch(std::vector<SearchDesc> &list) override;
  // Show search results
  void displaySearchResults() override;
  // Show owning output sections for the input sections passed.
  void showSectionsFromSizeSummary(
      std::vector<const DMFX::InputSection *> &sections);
  // Show only output sections that match the requested section type.
  bool showOutputSectionsByType(const std::string &sectionTypeName);
  // Show only output sections mapped to the requested segment.
  bool showOutputSectionsForSegment(MapDataTypes::SegmentIDType segmentID);
  // Filter table contents.
  bool filterItems(const DMFX::MapData::FilterDesc &filter);
  // Reset filter.
  void resetFilterItems();
  // Highlight related output section for passed linker script ids
  void highlightOutputSectionsForLinkerScriptIDs(
      const std::unordered_set<MapDataTypes::ScriptFileIDType> &scriptFileIDs);
  // Process selected items to get output section table data IDs
  void processSelectedItems();
  // Clear highlighted rows
  void clearHighlight();
};

} // Namespace DMFX

#endif // DM_WIDGETS_OUTPUTSECTIONTABLEVIEW_H
