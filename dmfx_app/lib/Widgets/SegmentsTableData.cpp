//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Widgets/SegmentsTableData.h>

#include <algorithm>
#include <utility>

using namespace DMFX;

namespace {
std::string stripSegmentTypePrefix(const std::string &typeName) {
  constexpr char prefix[] = "PT_";
  constexpr size_t prefixLength = sizeof(prefix) - 1;
  if (typeName.compare(0, prefixLength, prefix) == 0)
    return typeName.substr(prefixLength);
  return typeName;
}

std::string getOutputSectionNamesForSegment(const DMFX::MapData *mapData,
                                            const Segment &segment) {
  if (!mapData)
    return {};

  std::string outputSections;
  for (auto outputSectionID : segment.output_section_id) {
    const std::string name = mapData->getOutputSectionNameFromID(
        static_cast<MapDataTypes::OutputSectionIDType>(outputSectionID));
    if (name.empty())
      continue;
    if (!outputSections.empty())
      outputSections += ",";
    outputSections += name;
  }
  return outputSections;
}
} // namespace

SegmentsTableData::SegmentsTableData(const MapConfig *, DMFX::DMFXInfo *,
                                     const DMFX::MapData *mapData)
    : MapViewData(), MapData(mapData) {}

bool SegmentsTableData::prepareSegmentsData() {
  // Reuse loaded records, leaving size-unit and address formatting to views.
  if (Prepared)
    return hasData();
  Rows.clear();
  if (!MapData)
    return false;

  const auto &segments = MapData->getSegmentVector();
  Rows.reserve(segments.size());

  for (size_t index = 0; index < segments.size(); ++index) {
    const auto &segment = segments[index];
    Row row;
    row.id = static_cast<uint64_t>(index);
    row.name = MapData->getSegmentName(segment);
    if (row.name.empty())
      row.name = "Segment " + std::to_string(index + 1);
    row.type = stripSegmentTypePrefix(
        MapData->getELFSegmentTypeString(segment.segment_type));
    row.permissions =
        MapData->getElfSegmentFlagString(segment.segment_permissions);
    row.virtualAddress = segment.virtual_address;
    row.physicalAddress = segment.physical_address;
    row.offset = segment.segment_offset;
    row.fileSize = segment.segment_file_size;
    row.memorySize = segment.segment_memory_size;
    row.alignment = segment.segment_alignment;
    row.outputSections = getOutputSectionNamesForSegment(MapData, segment);
    Rows.push_back(std::move(row));
  }

  sortRowsByMemorySize();
  Prepared = true;
  return hasData();
}

void SegmentsTableData::sortRowsByMemorySize() {
  std::stable_sort(Rows.begin(), Rows.end(),
                   [](const Row &lhs, const Row &rhs) {
                     if (lhs.memorySize != rhs.memorySize)
                       return lhs.memorySize > rhs.memorySize;
                     if (lhs.name != rhs.name)
                       return lhs.name < rhs.name;
                     return lhs.id < rhs.id;
                   });
}

const std::vector<SegmentsTableData::Row> &SegmentsTableData::getRows() const {
  return Rows;
}

bool SegmentsTableData::hasData() const { return !Rows.empty(); }

SegmentsTableData::~SegmentsTableData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SegmentsTableData\n";
#endif
}
