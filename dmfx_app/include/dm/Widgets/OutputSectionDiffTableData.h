//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#ifndef DM_WIDGETS_OUTPUTSECTIONDIFFTABLEDATA_H
#define DM_WIDGETS_OUTPUTSECTIONDIFFTABLEDATA_H

#include <dm/Charts/MapViewData.h>
#include <dm/Core/MapData.h>

#include <cstdint>
#include <vector>

namespace DMFX {

class OutputSectionDiffTableData : public MapViewData {
public:
  struct SectionEntry {
    size_t index = 0;
    std::string section_name;
    bool has_old_section = false;
    bool has_new_section = false;
    uint64_t old_section_size = 0;
    uint64_t new_section_size = 0;
    uint32_t added_symbol_count = 0;
    uint32_t removed_symbol_count = 0;
    uint32_t modified_symbol_count = 0;
  };

  using SymbolEntry = DMFX::MapData::OutputSectionSymbolDiffSymbol;

  OutputSectionDiffTableData(const DMFX::MapData *oldMapData,
                             const DMFX::MapData *newMapData);
  virtual ~OutputSectionDiffTableData();

  bool prepareOutputSectionDiffData();
  const std::vector<SectionEntry> &getSectionEntries() const;
  std::vector<SymbolEntry> getSymbolsForSection(size_t sectionIndex) const;
  bool hasData() const override;

private:
  const DMFX::MapData *OldMapData = nullptr;
  const DMFX::MapData *NewMapData = nullptr;
  std::vector<DMFX::MapData::OutputSectionSymbolDiff> SectionDiffs;
  std::vector<SectionEntry> SectionEntries;
};

} // Namespace DMFX

#endif // DM_WIDGETS_OUTPUTSECTIONDIFFTABLEDATA_H
