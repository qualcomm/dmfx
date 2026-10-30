//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_INPUTSECTIONSTABLEVIEW_H
#define DM_WIDGETS_INPUTSECTIONSTABLEVIEW_H

#include <dm/Support/Util.h>
#include <dm/Widgets/InputSectionsTableControl.h>
#include <dm/Widgets/InputSectionsTableData.h>
#include <dm/Widgets/SearchableTableView.h>

#include <memory>
#include <string>

class QString;
class QWidget;

namespace DMFX {

class DMFXInfo;
class MapConfig;
class MapOptions;

class InputSectionsTableView : public SearchableTableView {
  Q_OBJECT

public:
  InputSectionsTableView(QWidget *parent, const MapConfig *config,
                         DMFX::DMFXInfo *DInfo, MapOptions *options,
                         const DMFX::MapData *mapData, int rows = 0,
                         int columns = 0);
  virtual ~InputSectionsTableView();

  bool prepareView(DMFXContext &DContext) override;
  InputSectionsTableView *getView() const override;
  bool verifyView() const override;
  bool hasView() const override;
  void configure() override;
  MapTableControl *getControl() const { return TableControl.get(); }

public Q_SLOTS:
  bool refreshView(std::string type) override;
  bool doSearch(std::vector<SearchDesc> &list) override;
  void displaySearchResults() override;
  bool filterItems(const DMFX::MapData::FilterDesc &filter);
  void resetFilterItems();
  bool showInputSectionsByType(const std::string &sectionTypeName);
  void handleInputSectionCellClick(const int row, const int column);

private:
  void addStringItem(int row, int column, const std::string &value,
                     uint64_t tableDataID);
  void addSizeItem(int row, int column, uint64_t value, uint64_t tableDataID);
  void addRadixItem(int row, int column, uint64_t value, uint64_t tableDataID);

  InputSectionsTableView *InputSectionsView = nullptr;
  std::unique_ptr<InputSectionsTableData> TableData = nullptr;
  std::unique_ptr<InputSectionsTableControl> TableControl = nullptr;
  MapOptions *Options = nullptr;
  const DMFX::MapData *MapData = nullptr;
  Util::SizeUnit SizeUnit = Util::SizeUnit::Bytes;
};

} // namespace DMFX

#endif // DM_WIDGETS_INPUTSECTIONSTABLEVIEW_H
