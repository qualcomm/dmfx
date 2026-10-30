//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Widgets/BuildSizeDiffTableData.h>

#include <array>

using namespace DMFX;

namespace {

constexpr std::array<DMFX::MapData::SectionType, 7> SectionTypes{
    DMFX::MapData::Code,   DMFX::MapData::Data, DMFX::MapData::ReadOnly,
    DMFX::MapData::Debug,  DMFX::MapData::BSS,  DMFX::MapData::Ignore,
    DMFX::MapData::NoAlloc};

DMFX::MapData::OutputSectionSizeTotals createEmptyTotals() {
  return {{DMFX::MapData::Code, 0},     {DMFX::MapData::Data, 0},
          {DMFX::MapData::ReadOnly, 0}, {DMFX::MapData::Debug, 0},
          {DMFX::MapData::BSS, 0},      {DMFX::MapData::Ignore, 0},
          {DMFX::MapData::NoAlloc, 0}};
}

std::string getDefaultSectionTypeString(DMFX::MapData::SectionType type) {
  switch (type) {
  case DMFX::MapData::Code:
    return "Code";
  case DMFX::MapData::Data:
    return "Data";
  case DMFX::MapData::ReadOnly:
    return "Read Only";
  case DMFX::MapData::Debug:
    return "Debug";
  case DMFX::MapData::BSS:
    return "BSS";
  case DMFX::MapData::NoAlloc:
    return "No Alloc";
  default:
    return "Ignore";
  }
}

} // namespace

BuildSizeDiffTableData::BuildSizeDiffTableData(const DMFX::MapData *oldMapData,
                                               const DMFX::MapData *newMapData)
    : MapViewData(), OldMapData(oldMapData), NewMapData(newMapData) {}

BuildSizeDiffTableData::~BuildSizeDiffTableData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying BuildSizeDiffTableData\n";
#endif
}

bool BuildSizeDiffTableData::prepareBuildSizeDiffData() {
  Entries.clear();

  const auto emptyTotals = createEmptyTotals();
  const auto oldTotals =
      OldMapData ? OldMapData->getOutputSectionSizeTotalsByType() : emptyTotals;
  const auto newTotals =
      NewMapData ? NewMapData->getOutputSectionSizeTotalsByType() : emptyTotals;
  const DMFX::MapData *labelSource = OldMapData ? OldMapData : NewMapData;

  for (auto type : SectionTypes) {
    auto oldIt = oldTotals.find(type);
    auto newIt = newTotals.find(type);

    Entry entry;
    entry.type = type;
    entry.label = labelSource ? labelSource->getSectionTypeString(type)
                              : getDefaultSectionTypeString(type);
    entry.oldValue = oldIt != oldTotals.end() ? oldIt->second : 0;
    entry.newValue = newIt != newTotals.end() ? newIt->second : 0;
    Entries.push_back(entry);
  }

  return hasData();
}

const std::vector<BuildSizeDiffTableData::Entry> &
BuildSizeDiffTableData::getEntries() const {
  return Entries;
}

bool BuildSizeDiffTableData::hasData() const { return !Entries.empty(); }
