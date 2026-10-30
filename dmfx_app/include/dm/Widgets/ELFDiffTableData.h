//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_ELFDIFFTABLEDATA_H
#define DM_WIDGETS_ELFDIFFTABLEDATA_H

#include <dm/Charts/MapViewData.h>

#include <cstdint>
#include <string>
#include <vector>

namespace DMFX {

class MapData;

class ELFDiffTableData : public MapViewData {
public:
  enum class Category { OutputSections, ProgramHeaders, Symbols };

  struct Entry {
    std::string record;
    std::string field;
    std::string oldValue;
    std::string newValue;
    bool changed = false;
    bool sizeReduction = false;
    bool sizeField = false;
    bool hasOldNumericValue = false;
    bool hasNewNumericValue = false;
    uint64_t oldNumericValue = 0;
    uint64_t newNumericValue = 0;
    uint64_t sortSize = 0;
    uint64_t recordGroup = 0;
  };

  ELFDiffTableData(const DMFX::MapData *oldMapData,
                   const DMFX::MapData *newMapData);
  virtual ~ELFDiffTableData();

  bool prepareELFDiffData();
  const std::vector<Entry> &getEntries(Category category) const;
  bool hasData() const override;

private:
  const DMFX::MapData *OldMapData = nullptr;
  const DMFX::MapData *NewMapData = nullptr;
  std::vector<Entry> OutputSectionEntries;
  std::vector<Entry> ProgramHeaderEntries;
  std::vector<Entry> SymbolEntries;
};

} // Namespace DMFX

#endif // DM_WIDGETS_ELFDIFFTABLEDATA_H
