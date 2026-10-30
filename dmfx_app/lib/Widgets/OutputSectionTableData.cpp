//
// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//

#include <dm/Core/MapData.h>
#include <dm/Support/elf.h>
#include <dm/Widgets/OutputSectionTableData.h>

#include <algorithm>

using namespace DMFX;

OutputSectionTableData::OutputSectionTableData(const MapConfig *config,
                                               DMFX::DMFXInfo *DInfo,
                                               const DMFX::MapData *mapData)
    : MapViewData(), mapData(mapData) {}

bool OutputSectionTableData::prepareOutputSectionData() {
  outputSections = mapData->getOutputSectionVector();
  outputSectionTableDataIDs.clear();
  for (uint64_t i = 0; i < outputSections.size(); i++)
    outputSectionTableDataIDs.push_back(i);
  updatePaddingSizeMap();
  return !outputSections.empty();
}

bool OutputSectionTableData::prepareOutputSectionData(
    std::vector<const DMFX::InputSection *> &sections) {
  outputSections.clear();
  SizeMap.clear();
  inputSectionsFromInputAnalysis.clear();
  outputSectionTableDataIDs.clear();
  if (!sections.size())
    return false;
  // group input sections into output sections
  std::unordered_map<const DMFX::OutputSection *,
                     std::vector<const DMFX::InputSection *>>
      sectionsMap;
  const std::vector<const DMFX::OutputSection *> &outputSectionsV =
      mapData->getOutputSectionVector();
  for (auto in : sections) {
    auto outSecID = in->output_section_id;
    inputSectionsFromInputAnalysis.insert(in);
    if (outSecID < outputSectionsV.size()) {
      auto outSection = outputSectionsV[static_cast<size_t>(outSecID)];
      // First-seen insertion preserves display order without rescanning
      // the growing output list for every input section.
      auto entry = sectionsMap.try_emplace(outSection);
      entry.first->second.push_back(in);
      if (entry.second) {
        outputSections.push_back(outSection);
        outputSectionTableDataIDs.push_back(outSecID);
      }
    }
  }
  // update size map.
  updateSizeMap(sectionsMap);
  updatePaddingSizeMap();
  return true;
}

void OutputSectionTableData::updatePaddingSizeMap() {
  PaddingSizeByOutputSectionID.clear();

  const auto &paddings = mapData->getOutputSectionPaddingVector();
  for (const auto &padding : paddings) {
    if (padding.end_offset < padding.start_offset)
      continue;

    const uint64_t paddingSize = padding.end_offset - padding.start_offset;
    PaddingSizeByOutputSectionID[padding.output_section_id] += paddingSize;
  }
}

void OutputSectionTableData::updateSizeMap(
    const std::unordered_map<const DMFX::OutputSection *,
                             std::vector<const DMFX::InputSection *>>
        &sectionsMap) {
  for (const auto &entry : sectionsMap) {
    uint64_t size = 0;
    for (auto *in : entry.second)
      size += in->section_size;
    SizeMap.insert({entry.first, size});
  }
}

std::string OutputSectionTableData::getFromIndex(const uint32_t id) const {
  return mapData->getStringFromId(id);
}

std::vector<const DMFX::OutputSection *>
OutputSectionTableData::getOutputSections() const {
  return outputSections;
}

bool OutputSectionTableData::hasData() const {
  if (outputSections.size())
    return true;
  return false;
}

const std::vector<uint64_t> &
OutputSectionTableData::getInputSectionIDsForOutputSectionID(
    const uint64_t id) const {
  static const std::vector<uint64_t> empty{};
  (void)id;
  return empty;
}

const std::vector<MapDataTypes::PaddingIDType> &
OutputSectionTableData::getPaddingIDsForOutputSectionID(
    const MapDataTypes::OutputSectionIDType id) const {
  static const std::vector<MapDataTypes::PaddingIDType> empty{};
  (void)id;
  return empty;
}

uint64_t OutputSectionTableData::getPaddingSizeForOutputSectionID(
    const MapDataTypes::OutputSectionIDType id) const {
  auto it = PaddingSizeByOutputSectionID.find(id);
  if (it == PaddingSizeByOutputSectionID.end())
    return 0;
  return it->second;
}

const std::unordered_set<MapDataTypes::OutputSectionIDType> &
OutputSectionTableData::getOutputSectionIDsForScriptFileID(
    MapDataTypes::ScriptFileIDType id) const {
  static const std::unordered_set<MapDataTypes::OutputSectionIDType> empty{};
  (void)id;
  return empty;
}

std::vector<const DMFX::InputSection *> &
OutputSectionTableData::getInputSectionsForOutputSectionID(const uint64_t id) {
  inputSecs.clear();
  for (const DMFX::InputSection *section : inputSectionsFromInputAnalysis) {
    if (section && section->output_section_id == id)
      inputSecs.push_back(section);
  }
  return inputSecs;
}

const std::vector<uint32_t> &
OutputSectionTableData::getRulesForOutputSectionID(const uint64_t id) const {
  static const std::vector<uint32_t> empty{};
  (void)id;
  return empty;
}

std::vector<uint64_t>
OutputSectionTableData::getOutputSectionTableDataIDs() const {
  return outputSectionTableDataIDs;
}

std::string OutputSectionTableData::getELFTypeString(uint32_t type) const {
  return mapData->getELFTypeString(type);
}

std::string OutputSectionTableData::getFlagString(uint32_t flag) const {
  return mapData->getFlagString(flag);
}

std::string
OutputSectionTableData::getInputSectionName(const uint32_t id) const {
  (void)id;
  return {};
}

OutputSectionTableData::~OutputSectionTableData() {
#ifdef DEBUG_DMFX
  std::cerr << "Destroying OutputSectionTableData\n";
#endif
}
