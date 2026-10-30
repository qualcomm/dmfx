// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef DM_WIDGETS_SYMBOLSTABLEVIEW_H
#define DM_WIDGETS_SYMBOLSTABLEVIEW_H

#include <dm/Support/Util.h>
#include <dm/Widgets/SearchableTableView.h>
#include <dm/Widgets/SymbolsTableControl.h>
#include <dm/Widgets/SymbolsTableData.h>

#include <memory>
#include <optional>
#include <string>

class QString;
class QWidget;

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapOptions;

class SymbolsTableView : public SearchableTableView {
  Q_OBJECT

public:
  SymbolsTableView(QWidget *parent, const MapConfig *config,
                   DMFX::DMFXInfo *DInfo, MapOptions *options,
                   const DMFX::MapData *mapData, int rows = 0, int columns = 0);
  SymbolsTableView(QWidget *parent, const MapConfig *config,
                   DMFX::DMFXInfo *DInfo, MapOptions *options,
                   const DMFX::MapData *mapData, int rows, int columns,
                   std::optional<uint64_t> outputSectionID);
  virtual ~SymbolsTableView();

  bool prepareView(DMFXContext &DContext) override;
  SymbolsTableView *getView() const override;
  bool verifyView() const override;
  bool hasView() const override;
  void configure() override;
  MapTableControl *getControl() const { return TableControl.get(); }
  QString dumpSymbolsForTesting() const;
  bool prepareAllSymbols(DMFXContext &context);
  bool showSymbolsForOutputSection(
      MapDataTypes::OutputSectionIDType outputSectionID);
  bool
  showSymbolsForInputSection(MapDataTypes::InputSectionIDType inputSectionID);

public Q_SLOTS:
  bool refreshView(std::string type) override;
  bool doSearch(std::vector<SearchDesc> &list) override;
  void displaySearchResults() override;
  bool filterItems(const DMFX::MapData::FilterDesc &filter);
  void resetFilterItems();
  void handleSymbolCellClick(const int row, const int column);

private:
  bool filterBySectionID(uint64_t sectionID, int role);
  bool preparePreservingSort();
  void addStringItem(int row, int column, const std::string &value,
                     uint64_t tableDataID);
  void addSizeItem(int row, int column, uint64_t value, uint64_t tableDataID);
  void addRadixItem(int row, int column, uint64_t value, uint64_t tableDataID);

  SymbolsTableView *SymbolsView = nullptr;
  std::unique_ptr<SymbolsTableData> TableData = nullptr;
  std::unique_ptr<SymbolsTableControl> TableControl = nullptr;
  MapOptions *Options = nullptr;
  Util::SizeUnit SizeUnit = Util::SizeUnit::Bytes;
  std::optional<uint64_t> SelectedOutputSection;
};

} // namespace DMFX

#endif // DM_WIDGETS_SYMBOLSTABLEVIEW_H
