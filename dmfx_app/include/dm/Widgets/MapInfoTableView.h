//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_MAPINFOTABLEVIEW_H
#define DM_WIDGETS_MAPINFOTABLEVIEW_H

#include <dm/Widgets/MapInfoTableControl.h>
#include <dm/Widgets/MapInfoTableData.h>
#include <dm/Widgets/MapTableView.h>
#include <memory>

namespace DMFX {

class MapData;

// Two-column table (Field | Value) showing MapHeader metadata
class MapInfoTableView : public MapTableView {
  Q_OBJECT

public:
  explicit MapInfoTableView(QWidget *parent, const DMFX::MapData *mapData);
  virtual ~MapInfoTableView();

  bool prepareView(DMFXContext &ctx) override;
  QTableWidget *getView() const override;
  bool verifyView() const override;
  bool hasView() const override;
  void configure() override;

public Q_SLOTS:
  bool refreshView(std::string type) override;

private:
  std::unique_ptr<MapInfoTableData> TableData;
  std::unique_ptr<MapInfoTableControl> TableControl;
};

} // namespace DMFX

#endif // DM_WIDGETS_MAPINFOTABLEVIEW_H
