//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Charts/SizeSummaryPieChartData.h>

using namespace DMFX;

SizeSummaryPieChartData::SizeSummaryPieChartData(const MapConfig *config,
                                                 DMFX::DMFXInfo *DInfo,
                                                 const DMFX::MapData *mapData)
    : MapViewData(), MapData(mapData) {
  prepareSizeSummaryData();
}

bool SizeSummaryPieChartData::prepareSizeSummaryData() {
  sizeSummaryMap.clear();
  if (!MapData)
    return false;
  DMFX::MapData::OutputSectionSizeTotals totals =
      MapData->getOutputSectionSizeTotalsByType();
  for (const auto &kv : totals) {
    if (kv.second == 0)
      continue;
    std::string name = sectionTypeToString(kv.first);
    if (name.empty())
      continue;
    sizeSummaryMap[name] += kv.second;
  }
  return !sizeSummaryMap.empty();
}

std::string
SizeSummaryPieChartData::sectionTypeToString(DMFX::MapData::SectionType type) {
  switch (type) {
  case DMFX::MapData::Code:
    return "Code";
  case DMFX::MapData::Data:
    return "Data";
  case DMFX::MapData::ReadOnly:
    return "Read Only";
  case DMFX::MapData::BSS:
    return "BSS";
  case DMFX::MapData::Debug:
    return "Debug";
  case DMFX::MapData::NoAlloc:
    return "No Alloc";
  default:
    return "";
  }
}

bool SizeSummaryPieChartData::hasData() const {
  return !sizeSummaryMap.empty();
}

SizeSummaryPieChartData::~SizeSummaryPieChartData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SizeSummaryPieChartData\n";
#endif
}
