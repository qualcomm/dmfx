//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_BUILDSIZEDIFFTABLEDATA_H
#define DM_WIDGETS_BUILDSIZEDIFFTABLEDATA_H

#include <dm/Charts/MapViewData.h>
#include <dm/Core/MapData.h>

#include <cstdint>
#include <string>
#include <vector>

namespace DMFX {

class BuildSizeDiffTableData : public MapViewData {
public:
  struct Entry {
    DMFX::MapData::SectionType type = DMFX::MapData::Code;
    std::string label;
    uint64_t oldValue = 0;
    uint64_t newValue = 0;
  };

  BuildSizeDiffTableData(const DMFX::MapData *oldMapData,
                         const DMFX::MapData *newMapData);
  virtual ~BuildSizeDiffTableData();

  bool prepareBuildSizeDiffData();
  const std::vector<Entry> &getEntries() const;
  bool hasData() const override;

private:
  const DMFX::MapData *OldMapData = nullptr;
  const DMFX::MapData *NewMapData = nullptr;
  std::vector<Entry> Entries;
};

} // Namespace DMFX

#endif // DM_WIDGETS_BUILDSIZEDIFFTABLEDATA_H
