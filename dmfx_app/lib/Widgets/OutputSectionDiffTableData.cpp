//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Widgets/OutputSectionDiffTableData.h>

#include <algorithm>

using namespace DMFX;

OutputSectionDiffTableData::OutputSectionDiffTableData(
    const DMFX::MapData *oldMapData, const DMFX::MapData *newMapData)
    : MapViewData(), OldMapData(oldMapData), NewMapData(newMapData) {}

OutputSectionDiffTableData::~OutputSectionDiffTableData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying OutputSectionDiffTableData\n";
#endif
}

bool OutputSectionDiffTableData::prepareOutputSectionDiffData() {
  SectionEntries.clear();
  SectionDiffs =
      DMFX::MapData::buildOutputSectionSymbolDiff(OldMapData, NewMapData);

  SectionEntries.reserve(SectionDiffs.size());
  for (size_t index = 0; index < SectionDiffs.size(); ++index) {
    const auto &sectionDiff = SectionDiffs[index];
    SectionEntry entry;
    entry.index = index;
    entry.section_name = sectionDiff.section_name;
    entry.has_old_section = sectionDiff.has_old_section;
    entry.has_new_section = sectionDiff.has_new_section;
    entry.old_section_size = sectionDiff.old_section_size;
    entry.new_section_size = sectionDiff.new_section_size;
    entry.added_symbol_count =
        static_cast<uint32_t>(sectionDiff.added_symbols.size());
    entry.removed_symbol_count =
        static_cast<uint32_t>(sectionDiff.removed_symbols.size());
    entry.modified_symbol_count =
        static_cast<uint32_t>(sectionDiff.modified_symbols.size());
    SectionEntries.push_back(std::move(entry));
  }

  std::sort(SectionEntries.begin(), SectionEntries.end(),
            [](const SectionEntry &lhs, const SectionEntry &rhs) {
              if (lhs.section_name != rhs.section_name)
                return lhs.section_name < rhs.section_name;
              return lhs.index < rhs.index;
            });

  return hasData();
}

const std::vector<OutputSectionDiffTableData::SectionEntry> &
OutputSectionDiffTableData::getSectionEntries() const {
  return SectionEntries;
}

std::vector<OutputSectionDiffTableData::SymbolEntry>
OutputSectionDiffTableData::getSymbolsForSection(size_t sectionIndex) const {
  std::vector<SymbolEntry> symbols;
  if (sectionIndex >= SectionDiffs.size())
    return symbols;

  const auto &sectionDiff = SectionDiffs[sectionIndex];
  symbols.reserve(sectionDiff.added_symbols.size() +
                  sectionDiff.removed_symbols.size() +
                  sectionDiff.modified_symbols.size());

  symbols.insert(symbols.end(), sectionDiff.added_symbols.begin(),
                 sectionDiff.added_symbols.end());
  symbols.insert(symbols.end(), sectionDiff.removed_symbols.begin(),
                 sectionDiff.removed_symbols.end());
  symbols.insert(symbols.end(), sectionDiff.modified_symbols.begin(),
                 sectionDiff.modified_symbols.end());

  return symbols;
}

bool OutputSectionDiffTableData::hasData() const {
  return !SectionEntries.empty();
}
