//
// (c) 2026 Qualcomm Innovation Center, Inc. All rights reserved.
//

#ifndef DM_WIDGETS_MAPINFOTABLEDATA_H
#define DM_WIDGETS_MAPINFOTABLEDATA_H

#include <dm/Charts/MapViewData.h>
#include <string>
#include <vector>

namespace DMFX {

class MapData;

// Data model for the Info table — exposes MapHeader fields as key/value rows
class MapInfoTableData : public MapViewData {
public:
  explicit MapInfoTableData(const DMFX::MapData *mapData);
  virtual ~MapInfoTableData();

  struct Row {
    std::string field;
    std::string value;
  };

  const std::vector<Row> &getRows() const { return Rows; }
  bool hasData() const override;

private:
  void prepare();
  std::vector<Row> Rows;
  const DMFX::MapData *MapData = nullptr;
};

} // namespace DMFX

#endif // DM_WIDGETS_MAPINFOTABLEDATA_H
