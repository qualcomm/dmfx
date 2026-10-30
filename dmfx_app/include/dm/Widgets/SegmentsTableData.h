//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_SEGMENTSTABLEDATA_H
#define DM_WIDGETS_SEGMENTSTABLEDATA_H

#include <dm/Charts/MapViewData.h>
#include <dm/Core/MapData.h>

#include <cstdint>
#include <string>
#include <vector>

namespace DMFX {

class DMFXInfo;
class MapConfig;

class SegmentsTableData : public MapViewData {
public:
  struct Row {
    uint64_t id = 0;
    std::string name;
    std::string type;
    std::string permissions;
    uint64_t virtualAddress = 0;
    uint64_t physicalAddress = 0;
    uint64_t offset = 0;
    uint64_t fileSize = 0;
    uint64_t memorySize = 0;
    uint64_t alignment = 0;
    std::string outputSections;
  };

  SegmentsTableData(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                    const DMFX::MapData *mapData);
  virtual ~SegmentsTableData();

  bool prepareSegmentsData();
  const std::vector<Row> &getRows() const;
  bool hasData() const override;

private:
  void sortRowsByMemorySize();

  const DMFX::MapData *MapData = nullptr;
  std::vector<Row> Rows;
  bool Prepared = false;
};

} // namespace DMFX

#endif // DM_WIDGETS_SEGMENTSTABLEDATA_H
