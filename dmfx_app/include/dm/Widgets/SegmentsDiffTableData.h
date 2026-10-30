//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_SEGMENTSDIFFTABLEDATA_H
#define DM_WIDGETS_SEGMENTSDIFFTABLEDATA_H

#include <dm/Charts/MapViewData.h>

#include <cstdint>
#include <string>
#include <vector>

namespace DMFX {

class MapData;

class SegmentsDiffTableData : public MapViewData {
public:
  struct StringField {
    std::string oldValue;
    std::string newValue;
    std::string diffValue;
  };

  struct NumericField {
    uint64_t oldValue = 0;
    uint64_t newValue = 0;
  };

  struct SegmentEntry {
    bool hasOld = false;
    bool hasNew = false;
    uint64_t oldIndex = 0;
    uint64_t newIndex = 0;
    StringField name;
    StringField type;
    NumericField virtualAddress;
    NumericField physicalAddress;
    NumericField segmentOffset;
    StringField permissions;
    NumericField fileSize;
    NumericField memorySize;
    NumericField alignment;
    StringField outputSections;
  };

  SegmentsDiffTableData(const DMFX::MapData *oldMapData,
                        const DMFX::MapData *newMapData);
  virtual ~SegmentsDiffTableData();

  bool prepareSegmentsDiffData();
  const std::vector<SegmentEntry> &getEntries() const;
  bool hasData() const override;

private:
  const DMFX::MapData *OldMapData = nullptr;
  const DMFX::MapData *NewMapData = nullptr;
  std::vector<SegmentEntry> Entries;
};

} // Namespace DMFX

#endif // DM_WIDGETS_SEGMENTSDIFFTABLEDATA_H
