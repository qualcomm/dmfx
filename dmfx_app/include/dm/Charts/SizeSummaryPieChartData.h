//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_CHARTS_SIZESUMMARYPIECHARTDATA_H
#define DM_CHARTS_SIZESUMMARYPIECHARTDATA_H

#include <dm/Charts/MapViewData.h>
#include <dm/Core/MapData.h>
#include <string>
#include <unordered_map>

namespace DMFX {

class MapConfig;
class DMFXInfo;

// Data model for Size Summary pie chart using output section size totals
class SizeSummaryPieChartData : public MapViewData {
public:
  SizeSummaryPieChartData(const MapConfig *config, DMFX::DMFXInfo *DInfo,
                          const DMFX::MapData *mapData);
  virtual ~SizeSummaryPieChartData();
  bool prepareSizeSummaryData();
  std::unordered_map<std::string, uint64_t> getSizeSummaryData() const {
    return sizeSummaryMap;
  }
  bool hasData() const override;

private:
  static std::string sectionTypeToString(DMFX::MapData::SectionType type);
  std::unordered_map<std::string, uint64_t> sizeSummaryMap;
  const DMFX::MapData *MapData = nullptr;
};

} // namespace DMFX

#endif // DM_CHARTS_SIZESUMMARYPIECHARTDATA_H
