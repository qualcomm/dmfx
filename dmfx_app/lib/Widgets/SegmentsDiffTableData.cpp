//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Core/MapData.h>
#include <dm/Widgets/SegmentsDiffTableData.h>

#include <limits>
#include <unordered_map>

using namespace DMFX;

namespace {

std::string createDiffString(const std::string &oldValue, bool hasOld,
                             const std::string &newValue, bool hasNew) {
  if (!hasOld && hasNew)
    return "Added";
  if (hasOld && !hasNew)
    return "Removed";
  if (oldValue == newValue)
    return "Same";
  return "Changed";
}

std::string getSegmentName(const DMFX::MapData *mapData,
                           const DMFX::MapData::Segment &segment) {
  return mapData ? mapData->getSegmentName(segment) : std::string();
}

std::string getSegmentType(const DMFX::MapData *mapData,
                           const DMFX::MapData::Segment &segment) {
  return mapData ? mapData->getELFSegmentTypeString(segment.segment_type)
                 : std::string();
}

std::string getSegmentPermissions(const DMFX::MapData *mapData,
                                  const DMFX::MapData::Segment &segment) {
  return mapData ? mapData->getElfSegmentFlagString(segment.segment_permissions)
                 : std::string();
}

std::string getSegmentOutputSections(const DMFX::MapData *mapData,
                                     const DMFX::MapData::Segment &segment) {
  if (!mapData)
    return {};

  std::string outputSections;
  bool first = true;
  for (auto outputSectionID : segment.output_section_id) {
    std::string outputSectionName;
    if (const auto *outputSection =
            mapData->getOutputSectionFromID(outputSectionID))
      outputSectionName =
          mapData->getStringFromId(outputSection->output_section_name_id);
    else
      outputSectionName = "#" + std::to_string(outputSectionID);

    if (!first)
      outputSections += ", ";
    outputSections += outputSectionName;
    first = false;
  }

  return outputSections;
}

std::string getSegmentMatchKey(const DMFX::MapData *mapData,
                               const DMFX::MapData::Segment &segment) {
  return getSegmentName(mapData, segment) + "\n" +
         getSegmentType(mapData, segment);
}

uint64_t getAbsoluteDiff(uint64_t lhs, uint64_t rhs) {
  return lhs >= rhs ? lhs - rhs : rhs - lhs;
}

struct SegmentMatchScore {
  uint32_t exactMatches = 0;
  uint64_t totalNumericDelta = 0;
  uint64_t indexDelta = 0;

  bool isBetterThan(const SegmentMatchScore &other) const {
    if (exactMatches != other.exactMatches)
      return exactMatches > other.exactMatches;
    if (totalNumericDelta != other.totalNumericDelta)
      return totalNumericDelta < other.totalNumericDelta;
    return indexDelta < other.indexDelta;
  }
};

SegmentMatchScore scoreSegmentMatch(const DMFX::MapData::Segment &oldSegment,
                                    size_t oldIndex,
                                    const DMFX::MapData::Segment &newSegment,
                                    size_t newIndex) {
  SegmentMatchScore score;

  if (oldSegment.virtual_address == newSegment.virtual_address)
    ++score.exactMatches;
  score.totalNumericDelta +=
      getAbsoluteDiff(oldSegment.virtual_address, newSegment.virtual_address);

  if (oldSegment.physical_address == newSegment.physical_address)
    ++score.exactMatches;
  score.totalNumericDelta +=
      getAbsoluteDiff(oldSegment.physical_address, newSegment.physical_address);

  if (oldSegment.segment_offset == newSegment.segment_offset)
    ++score.exactMatches;
  score.totalNumericDelta +=
      getAbsoluteDiff(oldSegment.segment_offset, newSegment.segment_offset);

  if (oldSegment.segment_permissions == newSegment.segment_permissions)
    ++score.exactMatches;

  if (oldSegment.segment_file_size == newSegment.segment_file_size)
    ++score.exactMatches;
  score.totalNumericDelta += getAbsoluteDiff(oldSegment.segment_file_size,
                                             newSegment.segment_file_size);

  if (oldSegment.segment_memory_size == newSegment.segment_memory_size)
    ++score.exactMatches;
  score.totalNumericDelta += getAbsoluteDiff(oldSegment.segment_memory_size,
                                             newSegment.segment_memory_size);

  if (oldSegment.segment_alignment == newSegment.segment_alignment)
    ++score.exactMatches;
  score.totalNumericDelta += getAbsoluteDiff(oldSegment.segment_alignment,
                                             newSegment.segment_alignment);

  if (oldSegment.output_section_id == newSegment.output_section_id)
    ++score.exactMatches;

  score.indexDelta = getAbsoluteDiff(oldIndex, newIndex);
  return score;
}

size_t findBestMatchingNewIndex(
    const std::vector<size_t> &candidateIndices,
    const std::vector<bool> &newMatched,
    const DMFX::MapData::Segment &oldSegment, size_t oldIndex,
    const std::vector<DMFX::MapData::Segment> &newSegments) {
  size_t bestNewIndex = std::numeric_limits<size_t>::max();
  SegmentMatchScore bestScore;
  bool hasBest = false;

  for (size_t candidateIndex : candidateIndices) {
    if (candidateIndex >= newSegments.size() ||
        candidateIndex >= newMatched.size())
      continue;
    if (newMatched.at(candidateIndex))
      continue;

    const SegmentMatchScore score = scoreSegmentMatch(
        oldSegment, oldIndex, newSegments.at(candidateIndex), candidateIndex);
    if (!hasBest || score.isBetterThan(bestScore) ||
        (!(bestScore.isBetterThan(score)) && candidateIndex < bestNewIndex)) {
      bestNewIndex = candidateIndex;
      bestScore = score;
      hasBest = true;
    }
  }

  return bestNewIndex;
}

void populateOldSegmentEntry(SegmentsDiffTableData::SegmentEntry &entry,
                             const DMFX::MapData *mapData,
                             const DMFX::MapData::Segment &segment,
                             size_t index) {
  entry.hasOld = true;
  entry.oldIndex = index;
  entry.name.oldValue = getSegmentName(mapData, segment);
  entry.type.oldValue = getSegmentType(mapData, segment);
  entry.virtualAddress.oldValue = segment.virtual_address;
  entry.physicalAddress.oldValue = segment.physical_address;
  entry.segmentOffset.oldValue = segment.segment_offset;
  entry.permissions.oldValue = getSegmentPermissions(mapData, segment);
  entry.fileSize.oldValue = segment.segment_file_size;
  entry.memorySize.oldValue = segment.segment_memory_size;
  entry.alignment.oldValue = segment.segment_alignment;
  entry.outputSections.oldValue = getSegmentOutputSections(mapData, segment);
}

void populateNewSegmentEntry(SegmentsDiffTableData::SegmentEntry &entry,
                             const DMFX::MapData *mapData,
                             const DMFX::MapData::Segment &segment,
                             size_t index) {
  entry.hasNew = true;
  entry.newIndex = index;
  entry.name.newValue = getSegmentName(mapData, segment);
  entry.type.newValue = getSegmentType(mapData, segment);
  entry.virtualAddress.newValue = segment.virtual_address;
  entry.physicalAddress.newValue = segment.physical_address;
  entry.segmentOffset.newValue = segment.segment_offset;
  entry.permissions.newValue = getSegmentPermissions(mapData, segment);
  entry.fileSize.newValue = segment.segment_file_size;
  entry.memorySize.newValue = segment.segment_memory_size;
  entry.alignment.newValue = segment.segment_alignment;
  entry.outputSections.newValue = getSegmentOutputSections(mapData, segment);
}

void finalizeSegmentEntryDiffs(SegmentsDiffTableData::SegmentEntry &entry) {
  entry.name.diffValue = createDiffString(entry.name.oldValue, entry.hasOld,
                                          entry.name.newValue, entry.hasNew);
  entry.type.diffValue = createDiffString(entry.type.oldValue, entry.hasOld,
                                          entry.type.newValue, entry.hasNew);
  entry.permissions.diffValue =
      createDiffString(entry.permissions.oldValue, entry.hasOld,
                       entry.permissions.newValue, entry.hasNew);
  entry.outputSections.diffValue =
      createDiffString(entry.outputSections.oldValue, entry.hasOld,
                       entry.outputSections.newValue, entry.hasNew);
}

} // namespace

SegmentsDiffTableData::SegmentsDiffTableData(const DMFX::MapData *oldMapData,
                                             const DMFX::MapData *newMapData)
    : MapViewData(), OldMapData(oldMapData), NewMapData(newMapData) {}

SegmentsDiffTableData::~SegmentsDiffTableData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying SegmentsDiffTableData\n";
#endif
}

bool SegmentsDiffTableData::prepareSegmentsDiffData() {
  Entries.clear();

  const auto *oldSegments =
      OldMapData ? &OldMapData->getSegmentVector() : nullptr;
  const auto *newSegments =
      NewMapData ? &NewMapData->getSegmentVector() : nullptr;

  const size_t oldCount = oldSegments ? oldSegments->size() : 0;
  const size_t newCount = newSegments ? newSegments->size() : 0;
  Entries.reserve(oldCount + newCount);

  std::unordered_map<std::string, std::vector<size_t>> newIndicesByKey;
  std::vector<bool> newMatched(newCount, false);

  if (newSegments) {
    for (size_t newIndex = 0; newIndex < newSegments->size(); ++newIndex)
      newIndicesByKey[getSegmentMatchKey(NewMapData, (*newSegments)[newIndex])]
          .push_back(newIndex);
  }

  if (oldSegments) {
    for (size_t oldIndex = 0; oldIndex < oldSegments->size(); ++oldIndex) {
      SegmentEntry entry;
      const auto &oldSegment = (*oldSegments)[oldIndex];
      populateOldSegmentEntry(entry, OldMapData, oldSegment, oldIndex);

      const std::string matchKey = getSegmentMatchKey(OldMapData, oldSegment);
      auto candidatesIt = newIndicesByKey.find(matchKey);
      if (candidatesIt != newIndicesByKey.end()) {
        const size_t newIndex =
            findBestMatchingNewIndex(candidatesIt->second, newMatched,
                                     oldSegment, oldIndex, *newSegments);
        if (newIndex != std::numeric_limits<size_t>::max()) {
          newMatched[newIndex] = true;
          populateNewSegmentEntry(entry, NewMapData, (*newSegments)[newIndex],
                                  newIndex);
        }
      }

      finalizeSegmentEntryDiffs(entry);
      Entries.push_back(entry);
    }
  }

  if (newSegments) {
    for (size_t newIndex = 0; newIndex < newSegments->size(); ++newIndex) {
      if (newMatched[newIndex])
        continue;

      SegmentEntry entry;
      populateNewSegmentEntry(entry, NewMapData, (*newSegments)[newIndex],
                              newIndex);
      finalizeSegmentEntryDiffs(entry);
      Entries.push_back(entry);
    }
  }

  return hasData();
}

const std::vector<SegmentsDiffTableData::SegmentEntry> &
SegmentsDiffTableData::getEntries() const {
  return Entries;
}

bool SegmentsDiffTableData::hasData() const { return !Entries.empty(); }
